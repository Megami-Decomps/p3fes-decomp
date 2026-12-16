#include "Event/mt_evtNode.h"
#include "Event/mt_evtDraw.h"
#include "temporary.h"
#include "include_asm.h"
#include "h_cdvd.h"
#include "h_sfd_async.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Event/mt_evtCustomEvent.h"
#include "Graphics/Model/mdlManager.h"
#include "Scene/mt_scene.h"
#include "comuSasoiData.h"
#include "Scene/mt_sceneFunc.h"
#include "Scene/resrcManager.h"
#include "nmCmdList.h"
#include "h_pad.h"
#include "Main/Battle/Data/datPersona.h"
#include "Main/g_data.h"
#include "Main/datSocialLink.h"
#include "Camp/h_camp.h"
#include "comuData.h"
#include "comuSasoi.h"
#include "itfMesManager.h"
#include "h_snd.h"
#include "g_flags.h"
#include "Kosaka/k_assert.h"
#include "Main/Battle/Data/datCalc.h"
#include "Event/mt_evtMisc.h"
#include "Event/mt_evtMessage.h"
#include "Event/mt_evtMovie.h"
#include "Event/mt_evtMenu.h"
#include "Event/mt_misc.h"
#include "Main/Game/game_support.h"
#include "pcId.h"
#include "GameIds/socialLinkIds.h"
#include "Event/mt_evtIds.h"
#include "itfMesIds.h"
#include "Main/Battle/Data/datPersonaTypes.h"
#include "hsndIds.h"
typedef u32 undefined3;
typedef u32 int3;
#define CONCAT13(a,b) ((((u32)(a) & 0xffu) << 24) | ((u32)(b) & 0x00ffffffu))

extern const char* sParamUpDownStatNames[];
static RwRGBA sMovieBaseColor = {255, 255, 255, 255};
extern u32 gEvtDebugKeysEnabled;
 
/* W419 typed-return probe: evtCustomEventStart nd 736 -> 317, object 1332 -> 1336. */
extern u32 MT_Scene_ChangeResMotionById(u16 resId, u32 slotIdx, u32 animId, u32 blendFrames, u32 loop, s32 startFrame, f32 speed);

/* Retail callers keep the int result, so the u16 parameters of the callee below mask it (the definition returns u16). */
extern int comuDataGetLinkResourceId(int socialLink);
/* Path helpers of the noon invitation walk-in; they take the scene curve that evtBezierPathToCurve fills. */
extern f32 MT_Scene_GetCurvePrefixLength(MtSceneCurve* curve, s32 limit);
extern s32 MT_Scene_GetPathLastSegmentIndex(MtSceneCurve* curve);
/* Old-style on purpose (the one unit that cannot take MT_Scene_GetRes(u16)): evtCustomEventReleaseReservedNpcSlots matches only when the
 * `(u16)resourceId` cast is evaluated once and shared by the lookup and by MT_Scene_DestroyRes; a u16 parameter narrows at each call (nd 4). */
extern u32 FUN_003b5d10();
// Helpers of the custom-event task updates. Declared unprototyped where the value is
// only compared with 0/1, so the call keeps the shape retail has.
u32 Comu_FindHidukeMessage(u32 month, u32 day, u32 eventMajor, u32 eventMinor);
s16 FUN_0016dd40(void);
u32 datIsSocialLinkIdValid(s16 socialLink);
u32 datHeroOwnsItem(s32 id);
void datGiveHeroItem(u16 id);
u32 datCheckItemEquipmentSpace(u16 id);
void datClearSecondComuEvent(void);
void evtWorkSetJumpFrame(EvtEventWork* work, u32 frame);
s32 mtMiscRandomRange(s32 max);
u8* comuGetLinkShortName(s32 socialLink);
const u8* Comu_GetGiftThresholds(void);

#ifndef CONCAT44
#define CONCAT44(hi,lo) ((((u64)(hi)) << 32) | (u32)(lo))
#endif

void* evtCustomEventUpdateHiruSasoiTask(KwlnTask* task);
void* evtCustomEventUpdateParamUdTask(KwlnTask* task);
void* evtCustomEventUpdateUwakiHakkakuTask(KwlnTask* task);
void* evtCustomEventUpdateAgeruPresentTask(KwlnTask* task);
void* evtCustomEventUpdatePerukoeTask(KwlnTask* task);

/* Initial context shared by the custom-event allocations below. */
typedef struct EvtCustomTaskContext
{
    s32 phase;
    EvtEventWork* event;
    EvtChildNode* command;
} EvtCustomTaskContext;

u32 fclMiscCreatePopupWindow(struct BmdHeader* bmd);
u8 fclMiscShowMessage(u32 recordIndex);
u8* comuDataGetBlankText(void);
void datPersonaCollectInnateSkills(u16 personaId, u16* skills, s32* skillCount);
u16* Comu_ListArcanaPersonas(s32 socialLink, s32* count);
s32 Comu_CollectCallLinks(s32* links);
void Comu_MarkLinkCalled(s32 socialLink);
void evtMessageWindowSetLinkTitleArg(EvtMessageWindow* window, u32 slot, s32 socialLink);
void evtMessageWindowSetLinkArcanaNameArg(EvtMessageWindow* window, s32 slot, s32 socialLink);
void evtMessageWindowSetEventPlaceArg(EvtMessageWindow* window, u32 slot, u8 placeId);
u8* comuGetLinkTitle(s32 socialLink);
u8* comuGetEventPlaceName(u8 index);
s16 Comu_GetCancelledPlanPenaltyDays(void);

/* Message strings selected through two retail pointer slots at 007cd6f0 and 007cd6f4. */
static const char* const sPersonaVoiceFinished = "> No further power is available.";
static const char* const sPersonaVoiceMore = "> It seems further power lies hidden...";

/* Region 0x390000-0x3CFFFF recovered prototypes */
int evtCustomEventHiruSasoiMessageIndex(int kind,int index);
extern int evtCustomEventHiruSasoiMessageIndex(int messageSet,int comuId);
void evtCustomEventDestroyHiruSasoiTask(KwlnTask* task);
void* evtCustomEventUpdateBasho2SasoiTask(KwlnTask* task);
void evtCustomEventDestroyBasho2SasoiTask(KwlnTask* task);
void evtCustomEventDestroyParamUdTask(KwlnTask* task);
void* evtCustomEventUpdateHolyHogoTask(KwlnTask* task);
void evtCustomEventDestroyHolyHogoTask(KwlnTask* task);
void* evtCustomEventUpdateHanDenwaTask(KwlnTask* task);
void evtCustomEventDestroyHanDenwaTask(KwlnTask* task);
void evtCustomEventDestroyUwakiHakkakuTask(KwlnTask* task);
void evtCustomEventDestroyMorauPresentTask(KwlnTask* task);
void evtCustomEventDestroyAgeruPresentTask(KwlnTask* task);
void* evtCustomEventUpdateHidukeMessageTask(KwlnTask* task);
void evtCustomEventDestroyHidukeMessageTask(KwlnTask* task);
void* evtCustomEventUpdateCardEffectTask(KwlnTask* task);
void evtCustomEventDestroyCardEffectTask(KwlnTask* task);
void evtCustomEventDrawGameOverChoices(EvtCustomMovieTaskWork* work);
void* evtCustomEventUpdateGameOverTask(KwlnTask* task);
void evtCustomEventDestroyGameOverTask(KwlnTask* task);
void* evtCustomEventUpdateHavePeruTask(KwlnTask* task);
void evtCustomEventDestroyHavePeruTask(KwlnTask* task);
void* evtCustomEventUpdateLvupMesHavePeruTask(KwlnTask* task);
void evtCustomEventDestroyLvupMesHavePeruTask(KwlnTask* task);
void evtCustomEventDestroyPerukoeTask(KwlnTask* task);
void evtCustomEventDetachAllModels(Model* mdl);
void evtCustomEventDetachModel(Model* mdl, int slot);


/* Region call-cast macros */

/* Message record index of a HiruSasoi (daytime invitation) line: 12 records per Social Link (4 message sets x 3
 * link-state variants), starting at record 5. */
// FUN_003983E0
int evtCustomEventHiruSasoiMessageIndex(int messageSet,int comuId)
{
    int variant;
    int slot;
    variant = 0;
    slot = 0;
    if (datIsSocialLinkBroken(comuId) == 1) {
        variant = 2;
    }
    else {
        if (datIsSocialLinkReversedOrPending(comuId) == 1) {
            variant = 1;
        }
    }
    switch (messageSet) {
    case 0:
        slot = variant + comuId * 0xc;
        break;
    case 1:
        slot = variant + ((comuId * 0xc) + 3);
        break;
    case 2:
        slot = variant + ((comuId * 0xc) + 6);
        break;
    case 3:
        slot = variant + ((comuId * 0xc) + 9);
        break;
    }
    if ((slot + 5 >= 0x16d) || (slot + 5 < 0)) {
        K_Assert("mt_evtCustomEvent.c",0x110);
    }
    return slot + 5;
}
/* Counts the frame timer up to its limit; nonzero once the limit is reached. */
static inline u32 evtCustomTimerDone(EvtPMCounter* timer)
{
    if (timer->count >= timer->limit) {
        return 1;
    }
    timer->count = timer->count + 1;
    return 0;
}
/* Chance (percent) that a declined invitation still gets the link's extra line, by link. */
typedef struct EvtCustomLinkChance
{
    u32 comuId;
    u32 percent;
} EvtCustomLinkChance;
static const EvtCustomLinkChance sLinkChances[5] = { { 6, 30 }, { 7, 30 }, { 8, 30 }, { 10, 30 }, { 9, 0 } };
/* Percent chance that a declined invitation still gets the link's extra line: 0 when the link is broken (datIsSocialLinkBroken) or reversed / pending
 * (datIsSocialLinkReversedOrPending: flag tests only), the table rate for the links of sLinkChances (link 9 is 0), 10 otherwise. There is no completed-event or
 * final-rank condition in this helper. */
static inline s32 evtCustomExtraLineChance(u32 comuId)
{
    s32 i;

    if (datIsSocialLinkBroken(comuId) == 1) {
        return 0;
    }
    if (datIsSocialLinkReversedOrPending(comuId) == 1) {
        return 0;
    }
    for (i = 0; i < 5; i++) {
        if (comuId == sLinkChances[i].comuId) {
            return sLinkChances[i].percent;
        }
    }
    return 10;
}
/* measured: opt_loop_invariants on hoists the link-chance table base (124 -> 85 edit
 * instructions); the chance chain is a static inline used by both timings (a `u8 id` chain per case measured 171); `value` is retail's one s1 temp
 * (the link rank in case 0, the message id in cases 11/15/31/35). The answer switches of cases 15 and 35 have no default, so an answer above 2
 * hands `value` on unset: retail passes the incoming $s1 as the message id at 0x39902c and 0x3996d4 (`daddu $a1,$s1,$zero` straight after the
 * switch, no assignment on that path). A separate `level` local measured 9 edits; evtMessageWindowSetHiddenMask(window, 4) is the real two-parameter call
 * (retail forwards $a1 as the hidden-part mask to itfMesMngSetChoiceHiddenMask; both retail callers, 0x398cb0 and 0x399448, load the 4 into $a1 for the
 * `!= 5 && != 4` compare and leave it there for the jal). */
#pragma push
#pragma opt_loop_invariants on
/* Show noon invitations in order. Before the reply set flag 0x9b0 + link ID and, in play mode, 0x990 + link ID.
 * Phase 40 saves a pending event only if accepted is 1. No transition from the initial sequence reaches the phases
 * that set it to 1 (15 and 35). */
// FUN_00398530
void* evtCustomEventUpdateHiruSasoiTask(KwlnTask* task)
{
    EvtCustomWork9830* work;
    EvtMessageWindow* window;
    DatLinkPicks* picks;
    MtSceneCurve curve;
    f32 speed;
    s32 i;
    s32 j;
    s32 count;
    u16 condition;
    s32 value;
    u32 size;

    work = task->workData;
    window = &work->window;
    switch (work->phase) {
    case 0:
        if (!(work->event->flags & EVT_FLAG_PLAY_MODE)) {
            datClearPendingComuEvent();
            datStartSocialLink(SOCIAL_LINK_CHIHIRO);
            datStartSocialLink(SOCIAL_LINK_MITSURU);
            value = datGetSocialLinkLevel(SOCIAL_LINK_CHIHIRO);
            datSetSocialLinkRankReadyFlag(SOCIAL_LINK_CHIHIRO, value + 1, 1);
            datSetSocialLinkRankReadyFlag(SOCIAL_LINK_MITSURU, value + 1, 1);
            picks = datGetLinkPicks();
            count = datGetLinkPicks()->count;
            comuSasoiBuildCandidates(1, picks->links, count);
        }
        for (i = 0; i < 0x1e; i++) {
            datClearFlag(i + 0x9b0);
        }
        work->candidates = comuSasoiGetCandidates();
        work->heroResourceId = work->command->payload.h00398530.resourceId;
        work->accepted = 0;
        work->index = 0;
        work->phase = 1;
        break;
    case 1:
        work->cdvd = H_Cdvd_Request("event/sys/hirusas.pak", 1);
        work->phase = 2;
        break;
    case EVT_HIRU_OPEN_WINDOW:
        if (H_Cdvd_IsFileLoaded(work->cdvd) == 1) {
            work->phase = 3;
            work->messageData = H_Cdvd_CacheFindFile("event/sys/hiruSasoi.bmd", &size);
            evtMessageWindowOpenType0(window, work->messageData);
        }
        break;
    case EVT_HIRU_NEXT_CANDIDATE: {
        ComuSasoiCandidates* candidates;
        s32 index;
        s32 eventNo;

        candidates = work->candidates;
        index = work->index;
        if (index >= candidates->count || work->accepted == 1) {
            work->phase = 0x28;
            break;
        }
        work->record.comuId = candidates->entries[index].comuId;
        if (datIsSocialLinkIdValid(work->record.comuId) == 0) {
            K_Assert("mt_evtCustomEvent.c", 0x18f);
        }
        datSetFlagOn(work->record.comuId + 0x9b0);
        if (work->event->flags & EVT_FLAG_PLAY_MODE) {
            datSetFlagOn(work->record.comuId + 0x990);
        }
        work->rule = comuSasoiFindRule(work->record.comuId);
        work->record.promptCount = work->candidates->entries[index].promptCount;
        work->record.kind = work->candidates->entries[index].kind;
        for (j = 0; j < work->record.promptCount; j++) {
            work->record.prompts[j] = work->candidates->entries[index].prompts[j];
        }
        eventNo = (u8)work->candidates->entries[index].prompts[0].placeId;
        if (eventNo < 0x2a) {
            evtMessageWindowSetTextArg(window, 0, comuGetEventPlaceName(eventNo));
        }
        work->followUp = 0;
        work->phase = 4;
        break;
    }
    case EVT_HIRU_SELECT_APPROACH:
        switch (comuDataGetLinkType(work->record.comuId)) {
        case 0:
            K_Assert("mt_evtCustomEvent.c", 0x1b4);
            break;
        case 1:
            work->phase = 0x16;
            break;
        case 2:
            work->model = mdlCreateAndResolvePath(MODEL_TYPE_NPC, comuDataGetLinkResourceId(work->record.comuId), 0);
            work->phase = 5;
            break;
        }
        break;
    case EVT_HIRU_START_NPC_PATH:
        if (mdlStreamRead(work->model) == 1) {
            work->resourceId = MT_Scene_CreateResModelNpc(0x389, 3, work->model);
            evtBezierPathToCurve(work->command->ownedPath, &curve, 0);
            speed = evtDecodeMoveSpeed(5);
            count = MT_Scene_GetPathLastSegmentIndex(&curve);
            work->pathLength = MT_Scene_GetCurvePrefixLength(&curve, count / 2 + 1);
            printf("fusime kyori = %f\n", work->pathLength);
            if (curve.segmentCount > 0) {
                MT_Scene_SetResFootsteps(work->resourceId, 1, 1, 13, 6);
                MT_Scene_BeginResPathAnimById(work->resourceId, &curve, speed, 0);
                MT_Scene_ChangeResMotionById(work->resourceId, 0, 1, 0, 1, 0, 1.0f);
            } else {
                K_Assert("mt_evtCustomEvent.c", 0x1df);
            }
            MT_Scene_SetResVisibleById(work->resourceId, 1);
            work->phase = 6;
        }
        break;
    case EVT_HIRU_WAIT_PATH_PAUSE:
        if (!(MT_Scene_GetRes(work->resourceId)->moveElapsed.distance < work->pathLength)) {
            printf("fusime over\n");
            MT_Scene_SetResPausedById(work->resourceId, 1);
            work->phase = 7;
            MT_Scene_ChangeResMotionById(work->resourceId, 0, 0, 5, 1, 0, 1.0f);
        }
        break;
    case EVT_HIRU_NPC_INTRO:
        evtMessageWindowRequest(window, work->rule->introLine, work->rule->introSecond, -1);
        work->phase = 8;
        break;
    case EVT_HIRU_NPC_WAIT_ANSWER:
        if (evtMessageWindowIsDone(window) == 1) {
            work->answer = evtMessageWindowGetResult(window);
            work->phase = 9;
        }
        break;
    case EVT_HIRU_NPC_REPLY:
        if (work->answer == 0) {
            evtMessageWindowRequest(window, work->rule->acceptLine, -1, -1);
        } else {
            evtMessageWindowRequest(window, work->rule->declineLine, -1, -1);
        }
        work->phase = 10;
        break;
    case EVT_HIRU_WAIT_RULE_REPLY:
        if (evtMessageWindowIsDone(window) == 1) {
            work->phase = 0x13;
        }
        break;
    case EVT_HIRU_ALT_NPC_LINK_MESSAGE:
        value = evtCustomEventHiruSasoiMessageIndex(0, work->record.comuId);
        evtMessageWindowRequest(window, value, -1, -1);
        MT_Scene_ChangeResMotionById(work->resourceId, 0, 3, 0, 0, 0, 1.0f);
        MT_Scene_QueueResMotionById(work->resourceId, 0, 0, 0, 1, 0, 1.0f);
        work->phase = 12;
        break;
    case EVT_HIRU_ALT_NPC_WAIT_LINK_MESSAGE:
        if (evtMessageWindowIsDone(window) == 1) {
            work->phase = 13;
        }
        break;
    case EVT_HIRU_ALT_NPC_ASK:
        evtMessageWindowRequest(window, 0, 1, -1);
        condition = datGetPhysicalCondition(PC_HERO);
        if (condition != PHYSICAL_CONDITION_SICK && condition != PHYSICAL_CONDITION_SLIGHTLY_SICK) {
            evtMessageWindowSetHiddenMask(window, 4);
        }
        work->phase = 14;
        break;
    case EVT_HIRU_ALT_NPC_WAIT_ANSWER:
        if (evtMessageWindowIsDone(window) == 1) {
            s32 chance;

            chance = evtCustomExtraLineChance(work->record.comuId);
            work->answer = evtMessageWindowGetResult(window);
            switch (work->answer) {
            case 1:
                if (mtMiscRandomPercentBelow(chance) == 1) {
                    work->followUp = 1;
                }
                break;
            }
            work->phase = 15;
        }
        break;
    case EVT_HIRU_ALT_NPC_REPLY:
        switch (work->answer) {
        case 0:
            work->accepted = 1;
            value = evtCustomEventHiruSasoiMessageIndex(1, work->record.comuId);
            MT_Scene_ChangeResMotionById(work->heroResourceId, 0, 7, 0, 0, 0, 1.0f);
            MT_Scene_QueueResMotionById(work->heroResourceId, 0, 0, 0, 1, 0, 1.0f);
            MT_Scene_ChangeResMotionById(work->resourceId, 0, 7, 0, 0, 0, 1.0f);
            MT_Scene_QueueResMotionById(work->resourceId, 0, 0, 0, 1, 0, 1.0f);
            break;
        case 1:
            value = evtCustomEventHiruSasoiMessageIndex(EVT_HIRU_SET_ANSWER_1, work->record.comuId);
            MT_Scene_ChangeResMotionById(work->heroResourceId, 0, 5, 0, 0, 0, 1.0f);
            MT_Scene_QueueResMotionById(work->heroResourceId, 0, 0, 0, 1, 0, 1.0f);
            MT_Scene_ChangeResMotionById(work->resourceId, 0, 6, 0, 0, 0, 1.0f);
            MT_Scene_QueueResMotionById(work->resourceId, 0, 0, 0, 1, 0, 1.0f);
            break;
        case 2:
            value = evtCustomEventHiruSasoiMessageIndex(EVT_HIRU_SET_ANSWER_2, work->record.comuId);
            MT_Scene_ChangeResMotionById(work->heroResourceId, 0, 5, 0, 0, 0, 1.0f);
            MT_Scene_QueueResMotionById(work->heroResourceId, 0, 0, 0, 1, 0, 1.0f);
            MT_Scene_ChangeResMotionById(work->resourceId, 0, 6, 0, 0, 0, 1.0f);
            MT_Scene_QueueResMotionById(work->resourceId, 0, 0, 0, 1, 0, 1.0f);
            break;
        }
        evtMessageWindowRequest(window, value, -1, -1);
        work->phase = 16;
        break;
    case EVT_HIRU_ALT_NPC_WAIT_REPLY:
        if (evtMessageWindowIsDone(window) == 1) {
            if (work->followUp == 1) {
                work->phase = 17;
            } else {
                work->phase = 19;
            }
        }
        break;
    case EVT_HIRU_ALT_NPC_FOLLOW_UP:
        evtMessageWindowRequest(window, 3, -1, -1);
        work->phase = 18;
        break;
    case EVT_HIRU_ALT_NPC_WAIT_FOLLOW_UP:
        if (evtMessageWindowIsDone(window) == 1) {
            work->phase = 19;
        }
        break;
    case EVT_HIRU_RESUME_PATH:
        MT_Scene_SetResPausedById(work->resourceId, 0);
        MT_Scene_ChangeResMotionById(work->resourceId, 0, 1, 0, 1, 0, 1.0f);
        work->phase = 20;
        break;
    case EVT_HIRU_WAIT_PATH_END:
        if (MT_Scene_IsResMoving(work->resourceId) == 0) {
            work->phase = 21;
        }
        break;
    case EVT_HIRU_REMOVE_NPC:
        work->phase = 3;
        MT_Scene_DestroyRes(work->resourceId);
        work->resourceId = 0;
        work->index = work->index + 1;
        break;
    case EVT_HIRU_HERO_ALERT:
        MT_Scene_SetModelIconById(work->heroResourceId, 0x11);
        mtMiscPlayOrStopEventAdx(0, 0x65, HSND_CHANNEL_EVENT_ADX);
        work->phase = 23;
        work->timer.count = 0;
        work->timer.limit = 60;
        break;
    case EVT_HIRU_WAIT_HERO_ALERT:
        if (evtCustomTimerDone(&work->timer) != 0) {
            work->phase = 24;
        }
        break;
    case EVT_HIRU_HERO_INTRO:
        evtMessageWindowRequest(window, work->rule->introLine, work->rule->introSecond, -1);
        work->phase = 25;
        break;
    case EVT_HIRU_HERO_WAIT_ANSWER:
        if (evtMessageWindowIsDone(window) == 1) {
            work->answer = evtMessageWindowGetResult(window);
            work->phase = 26;
        }
        break;
    case EVT_HIRU_HERO_REPLY:
        if (work->answer == 0) {
            evtMessageWindowRequest(window, work->rule->acceptLine, -1, -1);
        } else {
            evtMessageWindowRequest(window, work->rule->declineLine, -1, -1);
        }
        work->phase = 10;
        break;
    case EVT_HIRU_ALT_HERO_ADVANCE:
        work->phase = 28;
        break;
    case EVT_HIRU_ALT_HERO_ALERT:
        work->phase = 29;
        MT_Scene_ChangeResMotionById(work->heroResourceId, 0, 14, 0, 0, 0, 1.0f);
        MT_Scene_QueueResMotionById(work->heroResourceId, 0, 13, 0, 1, 0, 1.0f);
        MT_Scene_SetModelIconById(work->heroResourceId, 0x11);
        mtMiscPlayOrStopEventAdx(0, 0x65, HSND_CHANNEL_EVENT_ADX);
        break;
    case EVT_HIRU_ALT_HERO_REQUEST_POST_ALERT_MESSAGE:
        evtMessageWindowRequest(window, 2, -1, -1);
        work->phase = 30;
        break;
    case EVT_HIRU_ALT_HERO_WAIT_POST_ALERT_MESSAGE:
        if (evtMessageWindowIsDone(window) == 1) {
            work->phase = 31;
        }
        break;
    case EVT_HIRU_ALT_HERO_LINK_MESSAGE:
        evtMessageWindowRequest(window, evtCustomEventHiruSasoiMessageIndex(0, work->record.comuId), -1, -1);
        work->phase = 32;
        break;
    case EVT_HIRU_ALT_HERO_WAIT_LINK_MESSAGE:
        if (evtMessageWindowIsDone(window) == 1) {
            work->phase = 33;
        }
        break;
    case EVT_HIRU_ALT_HERO_ASK:
        evtMessageWindowRequest(window, 0, 1, -1);
        condition = datGetPhysicalCondition(PC_HERO);
        if (condition != PHYSICAL_CONDITION_SICK && condition != PHYSICAL_CONDITION_SLIGHTLY_SICK) {
            evtMessageWindowSetHiddenMask(window, 4);
        }
        work->phase = 34;
        break;
    case EVT_HIRU_ALT_HERO_WAIT_ANSWER:
        if (evtMessageWindowIsDone(window) == 1) {
            s32 chance;

            chance = evtCustomExtraLineChance(work->record.comuId);
            work->answer = evtMessageWindowGetResult(window);
            switch (work->answer) {
            case 1:
                if (mtMiscRandomPercentBelow(chance) == 1) {
                    work->followUp = 1;
                }
                break;
            }
            work->phase = 35;
        }
        break;
    case EVT_HIRU_ALT_HERO_REPLY:
        switch (work->answer) {
        case 0:
            work->accepted = 1;
            value = evtCustomEventHiruSasoiMessageIndex(1, work->record.comuId);
            MT_Scene_ChangeResMotionById(work->heroResourceId, 0, 7, 0, 0, 0, 1.0f);
            MT_Scene_QueueResMotionById(work->heroResourceId, 0, 13, 0, 1, 0, 1.0f);
            break;
        case 1:
            value = evtCustomEventHiruSasoiMessageIndex(EVT_HIRU_SET_ANSWER_1, work->record.comuId);
            MT_Scene_ChangeResMotionById(work->heroResourceId, 0, 5, 0, 0, 0, 1.0f);
            MT_Scene_QueueResMotionById(work->heroResourceId, 0, 13, 0, 1, 0, 1.0f);
            break;
        case 2:
            value = evtCustomEventHiruSasoiMessageIndex(EVT_HIRU_SET_ANSWER_2, work->record.comuId);
            MT_Scene_ChangeResMotionById(work->heroResourceId, 0, 5, 0, 0, 0, 1.0f);
            MT_Scene_QueueResMotionById(work->heroResourceId, 0, 13, 0, 1, 0, 1.0f);
            break;
        }
        evtMessageWindowRequest(window, value, -1, -1);
        work->phase = 36;
        break;
    case EVT_HIRU_ALT_HERO_WAIT_REPLY:
        if (evtMessageWindowIsDone(window) == 1) {
            if (work->followUp != 0) {
                work->phase = 37;
            } else {
                work->phase = 39;
            }
        }
        break;
    case EVT_HIRU_ALT_HERO_FOLLOW_UP:
        evtMessageWindowRequest(window, 3, -1, -1);
        work->phase = 38;
        break;
    case EVT_HIRU_ALT_HERO_WAIT_FOLLOW_UP:
        if (evtMessageWindowIsDone(window) == 1) {
            work->phase = 39;
        }
        break;
    case EVT_HIRU_ALT_HERO_NEXT:
        work->phase = 3;
        work->index = work->index + 1;
        break;
    case EVT_HIRU_STORE_PENDING:
        if (work->accepted == 1) {
            datSetPendingComuEvent(&work->record);
            printf("hiru Sasoi Touroku\n");
        }
        work->phase = 41;
        break;
    case EVT_HIRU_STOP:
        return KWLNTASK_STOP;
    }
    evtMessageWindowUpdate(window);
    return KWLNTASK_CONTINUE;
}
#pragma pop
// FUN_00399830
void evtCustomEventDestroyHiruSasoiTask(KwlnTask* task)
{
    EvtCustomWork9830* work;

    work = task->workData;
    if (work->cdvd != NULL) {
        H_Cdvd_Destroy(work->cdvd);
        work->cdvd = NULL;
    }
    evtMessageWindowClose(&work->window);
    if (work->resourceId != 0) {
        MT_Scene_DestroyRes(work->resourceId);
        work->resourceId = 0;
    }
    evtFreePooled(work, EVT_POOL_CUSTOM_EVENT, 0x9c);
}
/* Update callback of "CustomEvent Basho2Sasoi": loads basho2sa.pak / .bmd and asks whether to go to the pending
 * Social Link event's place (the place name is a message argument), then plays the yes / no reply line. */
// FUN_003998B0
void* evtCustomEventUpdateBasho2SasoiTask(KwlnTask* task)
{
  EvtCustomBasho2SasoiWork* work;
  EvtMessageWindow* window;
  u8* name;
  BmdHeader* bmd;
  s32 result;
  s32 index;
  u32 fileSize;

  work = (EvtCustomBasho2SasoiWork *)task->workData;
  window = &work->window;
  switch (work->phase) {
  case 0:
    if ((work->config[1] & 8) != 0) {
      if (datHasPendingComuEvent() == 0) {
        return KWLNTASK_STOP;
      }
      if ((u8)datGetPendingComuEventStep() != 0) {
        return KWLNTASK_STOP;
      }
      if (datGetPendingComuEventSecondPlaceId(&work->secondPlaceId) == 0) {
        return KWLNTASK_STOP;
      }
    }
    work->archive = H_Cdvd_Request("event/sys/basho2sa.pak", 1);
    work->phase = 1;
    break;
  case 1:
    if (H_Cdvd_IsFileLoaded(work->archive) == 1) {
      bmd = H_Cdvd_CacheFindFile("event/sys/basho2sa.bmd", &fileSize);
      work->messageData = bmd;
      evtMessageWindowOpenType0(window, bmd);
      if (work->secondPlaceId < 0x2a) {
        name = comuGetEventPlaceName(work->secondPlaceId & 0xff);
        evtMessageWindowSetTextArg(window, 0, name);
      }
      work->phase = 2;
    }
    break;
  case EVT_BASHO2_SHOW_INTRO:
    if ((work->config[1] & 8) != 0) {
      evtMessageWindowRequest(window, 1, -1, -1);
    }
    else {
      evtMessageWindowRequest(window, 0, -1, -1);
    }
    work->phase = 3;
    break;
  case EVT_BASHO2_WAIT_INTRO:
    if (evtMessageWindowIsDone(window) == 1) {
      work->phase = 4;
    }
    break;
  case EVT_BASHO2_ASK:
    evtMessageWindowRequest(window, 2, 3, -1);
    work->phase = 5;
    break;
  case EVT_BASHO2_WAIT_CHOICE:
    if (evtMessageWindowIsDone(window) == 1) {
      work->choice = (s32)evtMessageWindowGetResult(window);
      work->phase = 6;
    }
    break;
  case EVT_BASHO2_SET_MODE_REPLY:
    index = FUN_0016dd40();
    if (work->choice == 0) {
      datSetPendingComuEventMode(1);
      evtMessageWindowRequest(window, index * 2 + 5, -1, -1);
    }
    else {
      datSetPendingComuEventMode(0);
      evtMessageWindowRequest(window, index * 2 + 6, -1, -1);
    }
    work->phase = 7;
    break;
  case EVT_BASHO2_WAIT_REPLY:
    if (evtMessageWindowIsDone(window) == 1) {
      work->phase = 8;
    }
    break;
  case EVT_BASHO2_STOP:
    return KWLNTASK_STOP;
  }
  evtMessageWindowUpdate(window);
  return KWLNTASK_CONTINUE;
}
// FUN_00399BE0
void evtCustomEventDestroyBasho2SasoiTask(KwlnTask* task)
{
    EvtCustomWork9BE0* work;

    work = task->workData;
    if (work->cdvd != NULL) {
        H_Cdvd_Destroy(work->cdvd);
        work->cdvd = NULL;
    }
    evtMessageWindowClose(&work->window);
    evtFreePooled(work, EVT_POOL_CUSTOM_EVENT, 0x3c);
}
/* The parameter-up event: rolls 40/30/20/10 % for one of four payload amounts, raises academics, charm, courage or one of the hero Persona's stats and shows the old and new level.
 * measured: the roll bucket and the flag index are two locals (one shared local sits in a saved register, retail keeps the bucket in `$v1`); the `mode == 1` stat test is a switch with a default arm (an `||` chain ends on `bne` and falls into the return); the 999 clamp is `> 999` (`>= 1000` puts the compare in `$v0` instead of `$at`); the empty first arm of the flag chain assigns `index = 0` (retail branches over the chain there). */
// FUN_00399C40
void* evtCustomEventUpdateParamUdTask(KwlnTask* task)
{
    EvtCustomWorkA560* work;
    EvtMessageWindow* window;
    s32 roll;
    s32 bucket;
    s32 index;
    s32 point;
    s16 newPoint;
    s32 stat;
    s16 heroPersona;
    u32 size;

    work = task->workData;
    window = &work->window;
    switch (work->phase) {
    case 0:
        roll = mtMiscRandomRange(100);
        if (roll < 40) {
            bucket = 0;
        } else if (roll < 70) {
            bucket = 1;
        } else if (roll < 90) {
            bucket = 2;
        } else {
            bucket = 3;
        }
        work->rolledAmount = work->command->payload.h00399c40.amounts[bucket];
        if (work->rolledAmount == 0) {
            return KWLNTASK_STOP;
        }
        work->mode = work->command->payload.h00399c40.mode;
        work->stat = work->command->payload.h00399c40.stat;
        work->statName = sParamUpDownStatNames[work->stat];
        work->resourceId = work->command->payload.h00399c40.resourceId;
        if (work->mode == 1) {
            switch (work->stat) {
            case EVT_PARAMUD_STAT_STRENGTH:
            case EVT_PARAMUD_STAT_MAGIC:
            case EVT_PARAMUD_STAT_ENDURANCE:
            case EVT_PARAMUD_STAT_AGILITY:
            case EVT_PARAMUD_STAT_LUCK:
                return KWLNTASK_STOP;
            default:
                break;
            }
        }
        switch (work->stat) {
        case EVT_PARAMUD_STAT_ACADEMICS:
        case EVT_PARAMUD_STAT_CHARM:
        case EVT_PARAMUD_STAT_COURAGE:
            work->amount = work->rolledAmount;
            break;
        case EVT_PARAMUD_STAT_STRENGTH:
        case EVT_PARAMUD_STAT_MAGIC:
        case EVT_PARAMUD_STAT_ENDURANCE:
        case EVT_PARAMUD_STAT_AGILITY:
        case EVT_PARAMUD_STAT_LUCK:
            work->amount = work->rolledAmount;
            break;
        }
        if (work->mode == 0) {
            datGetPhysicalCondition(PC_HERO);
            work->amount = (f32)work->amount;
            if (work->amount <= 0) {
                return KWLNTASK_STOP;
            }
            datSetFlagOn(FLG_PARAM_UD_STAT_GAIN_REQUESTED);
        }
        switch (work->stat) {
        case EVT_PARAMUD_STAT_ACADEMICS:
            point = datGetAcademicPoint(PC_HERO);
            work->levelBefore = datGetAcademicLevel(point);
            work->levelAfter = datGetAcademicLevel(point + work->amount);
            work->levelBeforeName = h_campGetAcademicLevelString(work->levelBefore);
            work->levelAfterName = h_campGetAcademicLevelString(work->levelAfter);
            break;
        case EVT_PARAMUD_STAT_CHARM:
            point = datGetCharmPoint(PC_HERO);
            work->levelBefore = datGetCharmLevel(point);
            work->levelAfter = datGetCharmLevel(point + work->amount);
            work->levelBeforeName = h_campGetCharmLevelString(work->levelBefore);
            work->levelAfterName = h_campGetCharmLevelString(work->levelAfter);
            break;
        case EVT_PARAMUD_STAT_COURAGE:
            point = datGetCouragePoint(PC_HERO);
            work->levelBefore = datGetCourageLevel(point);
            work->levelAfter = datGetCourageLevel(point + work->amount);
            work->levelBeforeName = h_campGetCourageLevelString(work->levelBefore);
            work->levelAfterName = h_campGetCourageLevelString(work->levelAfter);
            break;
        default:
            work->levelBefore = 0;
            work->levelAfter = 0;
            break;
        }
        if ((work->config[1] & 8) != 0) {
            stat = work->stat;
            switch (stat) {
            case EVT_PARAMUD_STAT_ACADEMICS:
                newPoint = work->amount + datGetAcademicPoint(PC_HERO);
                if (newPoint > 999) {
                    newPoint = 999;
                }
                datSetAcademicPoint(PC_HERO, newPoint);
                break;
            case EVT_PARAMUD_STAT_CHARM:
                newPoint = work->amount + datGetCharmPoint(PC_HERO);
                if (newPoint > 999) {
                    newPoint = 999;
                }
                datSetCharmPoint(PC_HERO, newPoint);
                break;
            case EVT_PARAMUD_STAT_COURAGE:
                newPoint = work->amount + datGetCouragePoint(PC_HERO);
                if (newPoint > 999) {
                    newPoint = 999;
                }
                datSetCouragePoint(PC_HERO, newPoint);
                break;
            case EVT_PARAMUD_STAT_STRENGTH:
            case EVT_PARAMUD_STAT_MAGIC:
            case EVT_PARAMUD_STAT_ENDURANCE:
            case EVT_PARAMUD_STAT_AGILITY:
            case EVT_PARAMUD_STAT_LUCK:
                roll = work->amount;
                heroPersona = datPersonaGetEquippedHeroPersonaSlot();
                switch (stat) {
                case EVT_PARAMUD_STAT_STRENGTH:
                    datPersonaAddToNaturalStatHeroPersona(heroPersona, PERSONA_STAT_STRENGTH, roll);
                    break;
                case EVT_PARAMUD_STAT_MAGIC:
                    datPersonaAddToNaturalStatHeroPersona(heroPersona, PERSONA_STAT_MAGIC, roll);
                    break;
                case EVT_PARAMUD_STAT_ENDURANCE:
                    datPersonaAddToNaturalStatHeroPersona(heroPersona, PERSONA_STAT_ENDURANCE, roll);
                    break;
                case EVT_PARAMUD_STAT_AGILITY:
                    datPersonaAddToNaturalStatHeroPersona(heroPersona, PERSONA_STAT_AGILITY, roll);
                    break;
                case EVT_PARAMUD_STAT_LUCK:
                    datPersonaAddToNaturalStatHeroPersona(heroPersona, PERSONA_STAT_LUCK, roll);
                    break;
                }
                break;
            }
        }
        work->cdvd = H_Cdvd_Request("event/sys/paramud.pak", 1);
        work->phase = 1;
        break;
    case 1:
        if (H_Cdvd_IsFileLoaded(work->cdvd) == 1) {
            work->messageData = H_Cdvd_CacheFindFile("event/sys/paramud.bmd", &size);
            evtMessageWindowOpenType0(window, work->messageData);
            evtMessageWindowSetTextArg(window, 0, work->statName);
            evtMessageWindowSetNumberArg(window, 1, work->amount);
            work->phase = 2;
        }
        break;
    case EVT_PARAM_UD_SHOW_CHANGE:
        if (work->mode == 0) {
            evtMessageWindowRequest(window, 0, -1, -1);
        } else {
            evtMessageWindowRequest(window, 1, -1, -1);
        }
        H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, HSND_COMSE_GROUP_LINK_EXP_AND_PARAMUD, HSND_COMSE_PARAMUD_GAIN_MESSAGE);
        MT_Scene_SetModelIconById(work->resourceId, 7);
        work->phase = 3;
        break;
    case EVT_PARAM_UD_WAIT_CHANGE:
        if (evtMessageWindowIsDone(window) == 1) {
            work->phase = 4;
        }
        break;
    case EVT_PARAM_UD_CHECK_LEVEL:
        if (work->levelBefore == work->levelAfter) {
            work->phase = 8;
        } else {
            evtMessageWindowSetTextArg(window, 1, work->levelBeforeName);
            evtMessageWindowSetTextArg(window, 2, work->levelAfterName);
            evtMessageWindowRequest(window, 2, -1, -1);
            work->phase = 5;
        }
        break;
    case EVT_PARAM_UD_WAIT_LEVEL:
        if (evtMessageWindowIsDone(window) == 1) {
            work->phase = 8;
        }
        break;
    case EVT_PARAM_UD_SHOW_STAT_MESSAGE:
        switch (work->stat) {
        case EVT_PARAMUD_STAT_ACADEMICS:
            evtMessageWindowRequest(window, 3, -1, -1);
            break;
        case EVT_PARAMUD_STAT_COURAGE:
            evtMessageWindowRequest(window, 4, -1, -1);
            break;
        case EVT_PARAMUD_STAT_CHARM:
            index = 0;
            if (datIsFlagSet(FLG_TACTIC_CONSERVE_SP) == 1) {
                index = 0;
            } else if (datIsFlagSet(FLG_TACTIC_KNOCK_DOWN) == 1) {
                index = 1;
            } else if (datIsFlagSet(FLG_TACTIC_ATTACK_FALLEN) == 1) {
                index = 2;
            } else if (datIsFlagSet(FLG_TACTIC_FULL_ASSAULT) == 1) {
                index = 3;
            } else if (datIsFlagSet(FLG_TACTIC_SAME_TARGET) == 1) {
                index = 4;
            }
            evtMessageWindowRequest(window, index + 5, -1, -1);
            break;
        }
        work->phase = 7;
        break;
    case EVT_PARAM_UD_WAIT_STAT_MESSAGE:
        if (evtMessageWindowIsDone(window) == 1) {
            work->phase = 8;
        }
        break;
    case EVT_PARAM_UD_STOP:
        return KWLNTASK_STOP;
    }
    evtMessageWindowUpdate(window);
    return KWLNTASK_CONTINUE;
}
// FUN_0039A560
void evtCustomEventDestroyParamUdTask(KwlnTask* task)
{
    EvtCustomWorkA560* work;

    work = task->workData;
    if (work->cdvd != NULL) {
        H_Cdvd_Destroy(work->cdvd);
        work->cdvd = NULL;
    }
    evtMessageWindowClose(&work->window);
    evtFreePooled(work, EVT_POOL_CUSTOM_EVENT, 0x5c);
}
/* Update callback of "CustomEvent HolyHogo": for the active Social Link (not reversed, not ended) shows its model
 * with an effect, loads yakuhog.pak / .bmd and shows the link's line, then datCancelSecondComuEvent finishes the request. */
// FUN_0039A5C0
void* evtCustomEventUpdateHolyHogoTask(KwlnTask* task)
{
    EvtCustomHolyHogoWork* work;
    EvtMessageWindow* window;
    u32* config;
    u16 item;
    BmdHeader* bmd;
    u32 fileSize;

    work = (EvtCustomHolyHogoWork*)task->workData;
    window = &work->window;
    config = work->config;
    switch (work->phase)
    {
    case 0:
        if ((config[1] & 8) != 0)
        {
            if (datGetSecondComuEvent(&work->scheduledLinkId) == 0)
            {
                work->phase = 6;
                break;
            }
            if ((datIsSocialLinkReversedOrPending(work->scheduledLinkId) == 0) && (datIsSocialLinkBroken(work->scheduledLinkId) == 0))
            {
                work->phase = 6;
                break;
            }
        }
        else
        {
            work->scheduledLinkId = 0;
        }
        item = work->record->actorResourceId;
        MT_Scene_ChangeResMotionById(item, 0, 3, 0, 0, 0, 1.0f);
        MT_Scene_SetModelIconById(item, 0x11);
        mtMiscPlayOrStopEventAdx(0, 0x65, HSND_CHANNEL_EVENT_ADX);
        work->archive = H_Cdvd_Request("event/sys/yakuhog.pak", 1);
        work->phase = 1;
        break;
    case 1:
        if (H_Cdvd_IsFileLoaded(work->archive) == 1)
        {
            bmd = H_Cdvd_CacheFindFile("event/sys/yakuhog.bmd", &fileSize);
            work->messageData = bmd;
            evtMessageWindowOpenType0(window, bmd);
            work->phase = 2;
        }
        break;
    case EVT_HOLY_HOGO_SHOW_NOTICE:
        evtMessageWindowRequest(window, 0, -1, -1);
        work->phase = 3;
        break;
    case EVT_HOLY_HOGO_WAIT_NOTICE:
        if (evtMessageWindowIsDone(window) == 1)
        {
            work->phase = 4;
        }
        break;
    case EVT_HOLY_HOGO_SHOW_TEXT:
        evtMessageWindowRequest(window, work->scheduledLinkId + 3, -1, -1);
        work->phase = 5;
        break;
    case EVT_HOLY_HOGO_WAIT_TEXT:
        if (evtMessageWindowIsDone(window) == 1)
        {
            if ((config[1] & 8) != 0)
            {
                datCancelSecondComuEvent();
            }
            work->phase = 6;
        }
        break;
    case EVT_HOLY_HOGO_STOP:
        return KWLNTASK_STOP;
    }
    evtMessageWindowUpdate(window);
    return KWLNTASK_CONTINUE;
}
// FUN_0039A840
void evtCustomEventDestroyHolyHogoTask(KwlnTask* task)
{
    EvtCustomWorkA840* work;

    work = task->workData;
    if (work->cdvd != NULL) {
        H_Cdvd_Destroy(work->cdvd);
        work->cdvd = NULL;
    }
    evtMessageWindowClose(&work->window);
    evtFreePooled(work, EVT_POOL_CUSTOM_EVENT, 0x38);
}
/* measured: evtCustomEventUpdateHanDenwaTask opt_lifetimes on (the per-case `i` loops and `skillCount`s) 36 -> 0 edit instructions. */
#pragma push
#pragma opt_lifetimes on
/* Mark each caller's Social Link before the reply and offer optional Persona details. On acceptance, commit the
 * invitation if still active. Replacing a plan stamps today's date for the old link, cancels its plan and applies
 * any eligible reversal penalty. Stop after the last caller. */
// FUN_0039A8A0
void* evtCustomEventUpdateHanDenwaTask(KwlnTask* task)
{
  EvtCustomWorkB830* work;
  EvtMessageWindow* window;

  work = task->workData;
  window = &work->window;
  switch (work->phase) {
  case 0:
    work->linkCount = Comu_CollectCallLinks(work->links);
    if (work->linkCount == 0) {
      work->phase = 0x21;
    } else {
      work->cdvd = H_Cdvd_Request("event/sys/handen.pak", 1);
      work->phase = 1;
      work->unused0088 = 0;
    }
    break;
  case 1: {
    u32 size;

    if (H_Cdvd_IsFileLoaded(work->cdvd) == 1) {
      work->messageData = H_Cdvd_CacheFindFile("event/sys/handen.bmd", &size);
      evtMessageWindowOpenType0(window, work->messageData);
      fclMiscCreatePopupWindow(H_Cdvd_CacheFindFile("event/sys/tuto.bmd", &size));
      work->pending = 1;
      work->phase = 2;
    }
    break;
  }
  case EVT_HAN_DENWA_ADVANCE:
    work->phase = 3;
    break;
  case EVT_HAN_DENWA_START_CALL: {
    ComuSasoiRequest* request;
    u32 personaId;

    if (work->linkIndex >= work->linkCount) {
      work->phase = 0x21;
    } else if (evtCustomTimerDone(&work->timer) != 0) {
      work->socialLink = work->links[work->linkIndex];
      datSetActiveSocialLink(work->socialLink);
      Comu_MarkLinkCalled(work->socialLink);
      request = comuSasoiMakeInvitation(work->socialLink);
      if (request == NULL) {
        K_Assert("mt_evtCustomEvent.c", 0x6b7);
      }
      evtMessageWindowSetLinkTitleArg(window, 0, work->socialLink);
      evtMessageWindowSetLinkArcanaNameArg(window, 1, work->socialLink);
      evtMessageWindowSetLinkLevelArg(window, 2, work->socialLink);
      evtMessageWindowSetTextArg(window, 3, comuDataGetNextMeetingDayString(request->month, request->day));
      evtMessageWindowSetEventPlaceArg(window, 4, (u8)request->entry.prompts[0].placeId);
      if (datFindHeroPersonaForSocialLink((s16)work->socialLink, &personaId) == 1) {
        evtMessageWindowSetTextArg(window, 5, datPersonaGetName((u16)personaId));
      }
      MT_Scene_SetModelIconById(work->resourceId, 0x11);
      mtMiscPlayOrStopEventAdx(0, 0x65, HSND_CHANNEL_EVENT_ADX);
      work->timer.count = 0;
      work->timer.limit = 0x32;
      work->phase = 4;
    }
    break;
  }
  case EVT_HAN_DENWA_ASK_AVAILABLE:
    if (evtCustomTimerDone(&work->timer) != 0) {
      MT_Scene_ChangeResMotionById(work->resourceId, 0, 0x16, 0, 0, 0, 1.0f);
      MT_Scene_QueueResMotionById(work->resourceId, 0, 0x17, 0, 1, 0, 1.0f);
      evtMessageWindowRequest(window, work->socialLink * 9 + 0xc, work->socialLink * 9 + 0xd, -1);
      work->phase = 5;
    }
    break;
  case EVT_HAN_DENWA_CHECK_AVAILABLE: {
    u32 personaId;

    if (evtMessageWindowIsDone(window) == 1) {
      work->choice = evtMessageWindowGetResult(window);
      if (work->choice == 1) {
        work->phase = 6;
      } else if (datFindHeroPersonaForSocialLink((s16)work->socialLink, &personaId) == 1) {
        work->phase = 10;
      } else {
        work->phase = 8;
      }
    }
    break;
  }
  case EVT_HAN_DENWA_BUSY:
    evtMessageWindowRequest(window, work->socialLink * 9 + 0xe, -1, -1);
    work->phase = 7;
    break;
  case EVT_HAN_DENWA_WAIT_BUSY:
    if (evtMessageWindowIsDone(window) == 1) {
      work->linkIndex = work->linkIndex + 1;
      work->timer.count = 0;
      work->timer.limit = 0x3c;
      work->phase = 3;
      MT_Scene_ChangeResMotionById(work->resourceId, 0, 0x18, 0, 0, 0, 1.0f);
      MT_Scene_QueueResMotionById(work->resourceId, 0, 0, 0, 1, 0, 1.0f);
    }
    break;
  case EVT_HAN_DENWA_OFFER:
    evtMessageWindowRequest(window, work->socialLink * 9 + 0xf, work->socialLink * 9 + 0x10, -1);
    work->phase = 9;
    break;
  case EVT_HAN_DENWA_CHECK_OFFER:
    if (evtMessageWindowIsDone(window) == 1) {
      work->choice = evtMessageWindowGetResult(window);
      switch (work->choice) {
      case 0:
        work->phase = 0xc;
        break;
      case 2:
        work->phase = 0xd;
        break;
      case 1:
        work->phase = 0xf;
        break;
      }
    }
    break;
  case EVT_HAN_DENWA_OFFER_WITH_PERSONA:
    evtMessageWindowRequest(window, work->socialLink * 9 + 0xf, -1, -1);
    work->phase = 0xb;
    break;
  case EVT_HAN_DENWA_ASK_WITH_PERSONA:
    if (evtMessageWindowIsDone(window) == 1) {
      evtMessageWindowRequest(window, 5, work->socialLink * 9 + 0x10, -1);
      work->phase = 9;
    }
    break;
  case EVT_HAN_DENWA_CHECK_CONFLICT:
    if (datGetSecondComuEvent(&work->previouslyScheduledLink) != 0) {
      work->phase = 0x17;
    } else {
      work->phase = 0x1f;
    }
    break;
  case EVT_HAN_DENWA_DECLINE:
    evtMessageWindowRequest(window, work->socialLink * 9 + 0x11, -1, -1);
    work->phase = 0xe;
    break;
  case EVT_HAN_DENWA_WAIT_DECLINE:
    if (evtMessageWindowIsDone(window) == 1) {
      work->linkIndex = work->linkIndex + 1;
      work->timer.count = 0;
      work->timer.limit = 0x3c;
      work->phase = 3;
      MT_Scene_ChangeResMotionById(work->resourceId, 0, 0x18, 0, 0, 0, 1.0f);
      MT_Scene_QueueResMotionById(work->resourceId, 0, 0, 0, 1, 0, 1.0f);
    }
    break;
  case EVT_HAN_DENWA_SHOW_LINK: {
    s8 arcana;
    s8 level;

    evtMessageWindowSetTextArg(window, 0, comuGetLinkTitle(work->socialLink));
    arcana = datGetSocialLinkArcana((s16)work->socialLink);
    evtMessageWindowSetTextArg(window, 1, datCalcGetArcanaName((u8)arcana));
    level = datGetSocialLinkLevel((s16)work->socialLink);
    evtMessageWindowSetNumberArg(window, 2, level);
    evtMessageWindowRequest(window, work->socialLink + 0x11a, -1, -1);
    work->phase = 0x10;
    break;
  }
  case EVT_HAN_DENWA_LIST_PERSONAS:
    if (evtMessageWindowIsDone(window) == 1) {
      work->personaIndex = 0;
      work->personaIds = Comu_ListArcanaPersonas(work->socialLink, &work->personaCount);
      work->phase = 0x13;
    }
    break;
  case EVT_HAN_DENWA_ASK_LIST_PERSONAS: {
    s8 arcana;

    arcana = datGetSocialLinkArcana((s16)work->socialLink);
    evtMessageWindowSetTextArg(window, 0, datCalcGetArcanaName((u8)arcana));
    evtMessageWindowRequest(window, 6, 7, -1);
    work->phase = 0x12;
    break;
  }
  case EVT_HAN_DENWA_CHECK_LIST_PERSONAS:
    if (evtMessageWindowIsDone(window) == 1) {
      if (evtMessageWindowGetResult(window) == 0) {
        work->personaIndex = 0;
        work->personaIds = Comu_ListArcanaPersonas(work->socialLink, &work->personaCount);
        work->phase = 0x13;
      } else {
        work->phase = 8;
      }
    }
    break;
  case EVT_HAN_DENWA_SHOW_PERSONA:
    if (work->personaIndex >= work->personaCount) {
      work->phase = 0x15;
    } else {
      u16 skills[8];
      s32 skillCount;
      s32 i;
      u32 persona;

      persona = work->personaIds[work->personaIndex];
      nmMesWindowSetCurrentValue(0, gPersonaTable[persona].baseLevel, ITF_MES_VAR_NUMBER);
      nmMesWindowSetCurrentString(1, datPersonaGetName((u16)persona));
      for (i = 0; i < 3; i++) {
        nmMesWindowSetCurrentString(i + 2, comuDataGetBlankText());
      }
      datPersonaCollectInnateSkills((u16)persona, skills, &skillCount);
      for (i = 0; i < skillCount; i++) {
        nmMesWindowSetCurrentString(i + 2, datCalcGetSkillName(skills[i]));
      }
      printf("personaid = %d\n", persona);
      fclMiscShowMessage(0);
      work->phase = 0x14;
    }
    break;
  case EVT_HAN_DENWA_WAIT_PERSONA:
    if (!nmMesWindowCurrentOpenState()) {
      nmMesWindowCloseCurrentAndReleaseRowText();
      work->personaIndex = work->personaIndex + 1;
      work->phase = 0x13;
    }
    nmMesWindowUpdateCurrentWithFrameClose();
    break;
  case EVT_HAN_DENWA_END_PERSONAS: {
    const char* text;

    if (datGetSocialLinkLevel((s16)work->socialLink) == SOCIAL_LINK_MAX_LEVEL) {
      text = sPersonaVoiceFinished;
    } else {
      text = sPersonaVoiceMore;
    }
    evtMessageWindowSetTextArg(window, 5, text);
    evtMessageWindowRequest(window, 8, -1, -1);
    work->phase = 0x16;
    break;
  }
  case EVT_HAN_DENWA_WAIT_PERSONAS_END:
    if (evtMessageWindowIsDone(window) == 1) {
      work->phase = 8;
    }
    break;
  case EVT_HAN_DENWA_ASK_REPLACE:
    evtMessageWindowRequest(window, 1, 2, -1);
    work->phase = 0x18;
    break;
  case EVT_HAN_DENWA_CHECK_REPLACE:
    if (evtMessageWindowIsDone(window) == 1) {
      work->choice = evtMessageWindowGetResult(window);
      switch (work->choice) {
      case 0:
        datStampSocialLinkCancellationDate(work->previouslyScheduledLink);
        datCancelSecondComuEvent();
        datSubtractSocialLinkDaysToReverse(work->previouslyScheduledLink, Comu_GetCancelledPlanPenaltyDays());
        work->phase = 0x1f;
        break;
      case 2:
        work->phase = 0xd;
        break;
      case 1:
        work->phase = 0x19;
        break;
      }
    }
    break;
  case EVT_HAN_DENWA_SHOW_ORIGINAL_LINK: {
    s32 link;
    s8 arcana;
    s8 level;

    link = work->previouslyScheduledLink;
    evtMessageWindowSetTextArg(window, 0, comuGetLinkTitle(link));
    arcana = datGetSocialLinkArcana((s16)link);
    evtMessageWindowSetTextArg(window, 1, datCalcGetArcanaName((u8)arcana));
    level = datGetSocialLinkLevel(link);
    evtMessageWindowSetNumberArg(window, 2, level);
    evtMessageWindowRequest(window, link + 0x11a, -1, -1);
    work->phase = 0x1c;
    break;
  }
  case EVT_HAN_DENWA_LIST_ORIGINAL_PERSONAS:
    if (evtMessageWindowIsDone(window) == 1) {
      work->personaIndex = 0;
      work->personaIds = Comu_ListArcanaPersonas(work->previouslyScheduledLink, &work->personaCount);
      work->phase = 0x1a;
    }
    break;
  case EVT_HAN_DENWA_SHOW_ORIGINAL_PERSONA:
    if (work->personaIndex >= work->personaCount) {
      work->phase = 0x1d;
    } else {
      u16 skills[8];
      s32 skillCount;
      s32 i;
      u32 persona;

      persona = work->personaIds[work->personaIndex];
      nmMesWindowSetCurrentValue(0, gPersonaTable[persona].baseLevel, ITF_MES_VAR_NUMBER);
      nmMesWindowSetCurrentString(1, datPersonaGetName((u16)persona));
      for (i = 0; i < 3; i++) {
        nmMesWindowSetCurrentString(i + 2, comuDataGetBlankText());
      }
      datPersonaCollectInnateSkills((u16)persona, skills, &skillCount);
      for (i = 0; i < skillCount; i++) {
        nmMesWindowSetCurrentString(i + 2, datCalcGetSkillName(skills[i]));
      }
      printf("personaid = %d\n", persona);
      fclMiscShowMessage(0);
      work->phase = 0x1b;
    }
    break;
  case EVT_HAN_DENWA_WAIT_ORIGINAL_PERSONA:
    if (!nmMesWindowCurrentOpenState()) {
      nmMesWindowCloseCurrentAndReleaseRowText();
      work->personaIndex = work->personaIndex + 1;
      work->phase = 0x1a;
    }
    nmMesWindowUpdateCurrentWithFrameClose();
    break;
  case EVT_HAN_DENWA_END_ORIGINAL_PERSONAS: {
    const char* text;

    if (datGetSocialLinkLevel(work->previouslyScheduledLink) == SOCIAL_LINK_MAX_LEVEL) {
      text = sPersonaVoiceFinished;
    } else {
      text = sPersonaVoiceMore;
    }
    evtMessageWindowSetTextArg(window, 5, text);
    evtMessageWindowRequest(window, 8, -1, -1);
    work->phase = 0x1e;
    break;
  }
  case EVT_HAN_DENWA_WAIT_ORIGINAL_END:
    if (evtMessageWindowIsDone(window) == 1) {
      work->phase = 0x17;
    }
    break;
  case EVT_HAN_DENWA_COMMIT_INVITATION:
    if (comuSasoiCommitInvitation() == 0) {
      K_Assert("mt_evtCustomEvent.c", 0x896);
    }
    evtMessageWindowRequest(window, work->socialLink * 9 + 0x12, -1, -1);
    work->phase = 0x20;
    break;
  case EVT_HAN_DENWA_WAIT_CONFIRMATION:
    if (evtMessageWindowIsDone(window) == 1) {
      work->linkIndex = work->linkIndex + 1;
      work->timer.count = 0;
      work->timer.limit = 0x3c;
      work->phase = 3;
      MT_Scene_ChangeResMotionById(work->resourceId, 0, 0x18, 0, 0, 0, 1.0f);
      MT_Scene_QueueResMotionById(work->resourceId, 0, 0, 0, 1, 0, 1.0f);
    }
    break;
  case EVT_HAN_DENWA_STOP:
    return KWLNTASK_STOP;
  }
  evtMessageWindowUpdate(window);
  return KWLNTASK_CONTINUE;
}
#pragma pop
// FUN_0039B830
void evtCustomEventDestroyHanDenwaTask(KwlnTask* task)
{
    EvtCustomWorkB830* work;

    work = task->workData;
    if (work->pending != 0) {
        fclDestroyMessage();
        work->pending = 0;
    }
    if (work->cdvd != NULL) {
        H_Cdvd_Destroy(work->cdvd);
        work->cdvd = NULL;
    }
    evtMessageWindowClose(&work->window);
    RwFree(work);
}
// FUN_0039B8B0
KwlnTask* evtCustomEventCreateHanDenwaTask(KwlnTask* parent, u16 resourceId)
{
    EvtCustomWorkB830* work;

    work = RwMalloc(sizeof(EvtCustomWorkB830), 0x40000);
    memset(work, 0, sizeof(EvtCustomWorkB830));
    work->resourceId = resourceId;
    return kwlnTaskCreate(parent, "HanDenwa", KWLN_PRIO_EVENT_VIEWER_PLUS_1, evtCustomEventUpdateHanDenwaTask, evtCustomEventDestroyHanDenwaTask, work);
}
/* measured: opt_loop_invariants on puts the work pointer first in the `links[i]` address adds (2 edits without); the first copy loop and the later call loop use two index locals (one shared local sits in a saved register, retail copies in `$a3`); the message line is a named `line` (`level + roll + prod` as one expression swaps the `addu` operands); `command->payload` is read as an s16 view (`lh`), the work's `resourceId` is a u16 (`lhu` at the calls). */
#pragma push
#pragma opt_loop_invariants on
/* Walk each selected link's NPC in for dialogue and back out along the reversed path. Clear flag 0xa18 before each
 * encounter; test it for the card effect and again on departure to mark the link. Stop after the last NPC. */
// FUN_0039B950
void* evtCustomEventUpdateUwakiHakkakuTask(KwlnTask* task)
{
    EvtCustomWorkC090* work;
    u32* config;
    EvtMessageWindow* window;
    DatLinkPicks* picks;
    MtSceneCurve curve;
    MtSceneCurve returnCurve;
    f32 speed;
    s32 i;
    s32 j;
    s32 count;
    s32 level;
    s32 line;
    u32 size;

    work = task->workData;
    window = &work->window;
    config = work->config;
    switch (work->phase) {
    case 0:
        memset(work->links, 0, sizeof(work->links));
        if ((config[1] & 8) != 0) {
            picks = datGetLinkPicks();
            count = picks->count;
            work->count = count;
            for (j = 0; j < count; j++) {
                work->links[j] = picks->links[j];
            }
            work->secondLink = picks->secondLink;
            work->daysSinceApr5 = picks->daysSinceApr5;
        } else {
            work->count = 3;
            work->links[0] = 6;
            work->links[1] = 7;
            work->links[2] = 11;
            for (i = 0; i < work->count; i++) {
                datStartSocialLink((s16)work->links[i]);
            }
            work->secondLink = 8;
            work->daysSinceApr5 = 40;
        }
        if (work->count == 0) {
            work->phase = 15;
        } else {
            work->index = 0;
            work->resourceId = work->command->payload.h0039b950.resourceId;
            work->cdvd = H_Cdvd_Request("event/sys/uwakiha.pak", 1);
            work->phase = 1;
        }
        break;
    case 1:
        if (H_Cdvd_IsFileLoaded(work->cdvd) == 1) {
            work->messageData = H_Cdvd_CacheFindFile("event/sys/uwakiha.bmd", &size);
            evtMessageWindowOpenType0(window, work->messageData);
            evtMessageWindowSetNumberArg(window, 0, clndGetDayOfMonthFromDaysSinceApr5(work->daysSinceApr5));
            work->phase = 2;
        }
        break;
    case EVT_UWAKI_NEXT_LINK:
        if (work->index < work->count) {
            datClearFlag(FLG_COMU_REVERSAL_SIGNALED);
            work->link = work->links[work->index];
            work->model = mdlCreateAndResolvePath(MODEL_TYPE_NPC, comuDataGetLinkResourceId(work->link), 0);
            work->index++;
            evtMessageWindowSetTextArg(window, 1, comuDataGetLinkPairEntry(work->secondLink, work->link));
            work->phase = 3;
        } else {
            work->phase = 15;
        }
        break;
    case EVT_UWAKI_START_NPC_PATH:
        if (mdlStreamRead(work->model) == 1) {
            work->npc = MT_Scene_CreateResModelNpc(0x38a, 3, work->model);
            evtBezierPathToCurve(work->command->ownedPath, &curve, 0);
            speed = evtDecodeMoveSpeed(5);
            if (curve.segmentCount > 0) {
                MT_Scene_SetResFootsteps(work->npc, 1, 1, 13, 6);
                MT_Scene_BeginResPathAnimById(work->npc, &curve, speed, 0);
                MT_Scene_ChangeResMotionById(work->npc, 0, 1, 0, 1, 0, 1.0f);
            } else {
                K_Assert("mt_evtCustomEvent.c", 0x991);
            }
            MT_Scene_SetResVisibleById(work->npc, 1);
            work->phase = 4;
        }
        break;
    case EVT_UWAKI_WAIT_NPC:
        if (MT_Scene_IsResMoving(work->npc) == 0) {
            work->phase = 11;
            MT_Scene_ChangeResMotionById(work->npc, 0, 0, 5, 1, 0, 1.0f);
            work->phase = 5;
        }
        break;
    case EVT_UWAKI_REQUEST_LINK_MESSAGE:
        evtMessageWindowRequest(window, (work->link - 6) * 20 + mtMiscRandomRange(3) + 3, -1, -1);
        work->phase = 6;
        break;
    case EVT_UWAKI_WAIT_LINK_MESSAGE:
        if (evtMessageWindowIsDone(window) == 1) {
            work->phase = 7;
        }
        break;
    case EVT_UWAKI_REQUEST_CHOICE:
        evtMessageWindowRequest(window, 0, (work->link - 6) * 20 + 6, -1);
        work->phase = 8;
        break;
    case EVT_UWAKI_WAIT_CHOICE:
        if (evtMessageWindowIsDone(window) == 1) {
            MT_Scene_ChangeResMotionById(work->resourceId, 0, 3, 0, 0, 0, 1.0f);
            MT_Scene_QueueResMotionById(work->resourceId, 0, 0, 0, 1, 0, 1.0f);
            work->phase = 9;
        }
        break;
    case EVT_UWAKI_REQUEST_CHOICE_RESULT_MESSAGE:
        level = evtMessageWindowGetResult(window) * 4 + 4;
        line = level + mtMiscRandomRange(4);
        evtMessageWindowRequest(window, line + (work->link - 6) * 20 + 3, -1, -1);
        work->phase = 10;
        break;
    case EVT_UWAKI_CHECK_REVERSE:
        if (evtMessageWindowIsDone(window) == 1) {
            if (datIsFlagSet(FLG_COMU_REVERSAL_SIGNALED) == 1) {
                work->phase = 11;
            } else {
                work->phase = 13;
            }
        }
        break;
    case EVT_UWAKI_START_REVERSE:
        work->messageTask = evtCardEffectCreateTask(task, work->link, 2, work->resourceId);
        work->phase = 12;
        break;
    case EVT_UWAKI_WAIT_REVERSE:
        if (kwlnTaskExists(work->messageTask) == 0) {
            work->phase = 13;
        }
        break;
    case EVT_UWAKI_START_RETURN:
        evtBezierPathToCurve(work->command->ownedPath, &returnCurve, 1);
        speed = evtDecodeMoveSpeed(10);
        MT_Scene_SetResFootsteps(work->npc, 1, 1, 12, 6);
        MT_Scene_BeginResPathAnimById(work->npc, &returnCurve, speed, 0);
        MT_Scene_ChangeResMotionById(work->npc, 0, 1, 0, 1, 0, 1.0f);
        work->phase = 14;
        break;
    case EVT_UWAKI_WAIT_RETURN:
        if (MT_Scene_IsResMoving(work->npc) == 0) {
            if (datIsFlagSet(FLG_COMU_REVERSAL_SIGNALED) == 1) {
                datSetSocialLinkPendingFlag(work->link, 1);
            }
            MT_Scene_DestroyRes(work->npc);
            work->npc = 0;
            work->phase = 2;
        }
        break;
    case EVT_UWAKI_STOP:
        return KWLNTASK_STOP;
    }
    evtMessageWindowUpdate(window);
    return KWLNTASK_CONTINUE;
}
#pragma pop

// FUN_0039C090
void evtCustomEventDestroyUwakiHakkakuTask(KwlnTask* task)
{
    EvtCustomWorkC090* work;

    work = task->workData;
    if (work->cdvd != NULL) {
        H_Cdvd_Destroy(work->cdvd);
        work->cdvd = NULL;
    }
    evtMessageWindowClose(&work->window);
    evtFreePooled(work, EVT_POOL_CUSTOM_EVENT, 0x6c);
}
/* Update callback of "CustomEvent MorauPresent" (receiving a present). The task is created with only the event and the command filled in (calloc'ed
 * work, phase 0) and the first update sets phase 5 and branches past the selection (SLUS 39c150-58). The gift scan below (phase 1: of the five gift
 * candidates of the page it prefers one the hero does not own yet, random among the owned ones when none; loads moraupre.pak / .bmd, shows the item name
 * and the line, then adds the item with datGiveHeroItem; with no candidate it jumps to the command's frame) has no normal transition into it from
 * phase 0; it is kept as alternate code, and an external phase write is not ruled out. */
// FUN_0039C0F0
void* evtCustomEventUpdateMorauPresentTask(KwlnTask* task)
{
    EvtMessageWindow* window;
    EvtCustomWorkC3E0* work;
    u32 size;
    u16 candidateIds[5];
    s32 candidateSlots[5];
    u16 id;
    s32 slot;
    s32 candidateCount;
    s32 preferredSlot;
    u16 preferredId;
    EvtEventWork* event;

    work = task->workData;
    window = &work->window;
    event = work->event;
    switch (work->phase) {
    case 0:
        work->phase = 5;
        break;
    case 1:
        candidateCount = 0;
        preferredSlot = -1;
        preferredId = 0;
        for (slot = 0; slot < 5; slot++) {
            const u16* candidate = &work->choices->ids[slot];
            id = *candidate;
            if (id != 0 && datCheckItemEquipmentSpace(id) != 0) {
                if (datHeroOwnsItem(id) == 1) {
                    candidateIds[candidateCount] = id;
                    candidateSlots[candidateCount] = slot;
                    candidateCount++;
                } else {
                    preferredSlot = slot;
                    preferredId = id;
                    break;
                }
            }
        }
        if (preferredSlot == -1) {
            s32 choice;

            if (candidateCount == 0) {
                work->phase = 5;
                evtWorkSetJumpFrame(event, (s16)work->command->payload.h003687b0.jumpNotAccepted);
                break;
            }
            choice = mtMiscRandomRange(candidateCount);
            work->slot = candidateSlots[choice];
            work->itemId = candidateIds[choice];
        } else {
            work->slot = preferredSlot;
            work->itemId = preferredId;
        }
        work->cdvd = H_Cdvd_Request("event/sys/moraupre.pak", 1);
        work->phase = 2;
        break;
    case EVT_RECEIVE_GIFT_OPEN_WINDOW:
        if (H_Cdvd_IsFileLoaded(work->cdvd) == 1) {
            BmdHeader* bmd = H_Cdvd_CacheFindFile("event/sys/moraupre.bmd", &size);
            work->messageData = bmd;
            evtMessageWindowOpenType0(window, bmd);
            work->phase = 3;
        }
        break;
    case EVT_RECEIVE_GIFT_SHOW_ITEM: {
        s32 row;
        const char* name = datGetBagItemName(work->itemId);

        evtMessageWindowSetTextArg(window, 0, name);
        row = work->page * 5 + 3;
        evtMessageWindowRequest(window, work->slot + row, -1, -1);
        work->phase = 4;
        break;
    }
    case EVT_RECEIVE_GIFT_WAIT_GIVE_ITEM:
        if (evtMessageWindowIsDone(window) == 1) {
            datGiveHeroItem(work->itemId);
            work->phase = 5;
        }
        break;
    case EVT_RECEIVE_GIFT_FINISH:
        if (!(event->flags & EVT_FLAG_PLAY_MODE)) {
            datClearSecondComuEvent();
        }
        return KWLNTASK_STOP;
    }
    evtMessageWindowUpdate(window);
    return KWLNTASK_CONTINUE;
}
/* Destroy callback of "CustomEvent MorauPresent": closes the message window and frees the 0x44-byte work (pool 2). */
// FUN_0039C3E0
void evtCustomEventDestroyMorauPresentTask(KwlnTask* task)
{
    EvtCustomWorkC3E0* work;

    work = task->workData;
    if (work->cdvd != NULL) {
        H_Cdvd_Destroy(work->cdvd);
        work->cdvd = NULL;
    }
    evtMessageWindowClose(&work->window);
    evtFreePooled(work, EVT_POOL_CUSTOM_EVENT, 0x44);
}
#pragma push
#pragma opt_loop_invariants on
static inline s32 evtCustomCollectGifts(EvtCustomWorkCD60* work, s32 row)
{
    u16 (*gifts)[4];
    s32 column;
    s32 count;

    count = 0;
    gifts = Comu_GetTable()->gifts;
    if (row >= 4) {
        K_Assert("mt_evtCustomEvent.c", 0xb1f);
    }
    for (column = 0; column < 4; column++) {
        if (datHeroOwnsItem(gifts[row][column]) == 1) {
            work->items[count] = gifts[row][column];
            work->slots[count] = column + row * 4;
            count++;
        }
    }
    return count;
}

/* Gift points choose the reaction and jump frame, not the EXP award. Both message banks: docs/modder-joins.md#gift-reaction.
 * measured: opt_loop_invariants on hoists `row * 4` out of the gift scan; the scan is a static inline helper (retail inlines it into phases 0 and 6, assert and all); its locals are declared `gifts`, `column`, `count`; `work->points <= thresholds[n]` (the `>=` spelling compares into `$v1`, retail uses `$at`); the gift points are read as `(giftPoints + link * 16)[slot]`; the mask loop has its own index. */
// FUN_0039C440
void* evtCustomEventUpdateAgeruPresentTask(KwlnTask* task)
{
    EvtCustomWorkCD60* work;
    EvtMessageWindow* window;
    EvtEventWork* event;
    EvtChildNode* command;
    s32 row;
    s32 total;
    s32 mask;
    s32 bit;
    s32 i;
    s32 slot;
    u16 gift;
    s32 link;
    const u8* thresholds;
    s32 frame;
    u32 size;

    work = task->workData;
    window = &work->window;
    event = work->event;
    command = work->command;
    switch (work->phase) {
    case 0:
        work->link = datGetActiveSocialLink();
        work->resourceId = command->payload.h0039c440.resourceId;
        if (datIsSocialLinkIdValid(work->link) == 0) {
            K_Assert("mt_evtCustomEvent.c", 0xb69);
        }
        total = 0;
        for (row = 0; row < 4; row++) {
            total += evtCustomCollectGifts(work, row);
        }
        if (total == 0 || datIsRomanceSocialLink(work->link) == 0) {
            work->outcome = 0;
            work->phase = 12;
        } else {
            work->cdvd = H_Cdvd_Request("event/sys/agerupre.pak", 1);
            work->phase = 1;
        }
        break;
    case 1:
        if (H_Cdvd_IsFileLoaded(work->cdvd) == 1) {
            work->messageData = H_Cdvd_CacheFindFile("event/sys/agerupre.bmd", &size);
            evtMessageWindowOpenType0(window, work->messageData);
            evtMessageWindowSetTextArg(window, 0, comuGetLinkShortName(work->link));
            work->phase = 2;
        }
        break;
    case EVT_GIFT_ASK_GIVE:
        evtMessageWindowRequest(window, 0, 1, -1);
        work->phase = 3;
        break;
    case EVT_GIFT_CHECK_GIVE:
        if (evtMessageWindowIsDone(window) == 1) {
            work->choice = evtMessageWindowGetResult(window);
            if (work->choice == 0) {
                work->phase = 4;
            } else {
                work->outcome = 0;
                work->phase = 12;
            }
        }
        break;
    case EVT_GIFT_ASK_CATEGORY:
        evtMessageWindowRequest(window, 2, 3, -1);
        work->phase = 5;
        break;
    case EVT_GIFT_WAIT_CATEGORY:
        if (evtMessageWindowIsDone(window) == 1) {
            work->choice = evtMessageWindowGetResult(window);
            work->phase = 6;
        }
        break;
    case EVT_GIFT_LIST_ITEMS:
        row = work->choice;
        work->count = evtCustomCollectGifts(work, row);
        if (work->count == 0) {
            work->phase = 8;
        } else {
            evtMessageWindowRequest(window, 5, 6, -1);
            work->phase = 7;
            mask = 0;
            for (bit = work->count; bit < 4; bit++) {
                mask |= 1 << bit;
            }
            itfMesMngSetChoiceHiddenMask(window->handle, mask | 0x10);
            for (i = 0; i < work->count; i++) {
                evtMessageWindowSetTextArg(window, i, datGetBagItemName(work->items[i]));
            }
            itfMesMngBindChoiceButton(window->handle, 5, 4);
        }
        break;
    case EVT_GIFT_CHECK_ITEM:
        if (evtMessageWindowIsDone(window) == 1) {
            work->choice = evtMessageWindowGetResult(window);
            if (work->choice == 4) {
                work->phase = 4;
            } else {
                slot = work->slots[work->choice];
                gift = Comu_GetTable()->gifts[slot / 4][slot % 4];
                link = work->link;
                work->points = (Comu_GetTable()->giftPoints + link * 16)[slot];
                datTakeItem(gift);
                thresholds = Comu_GetGiftThresholds();
                if (work->points <= thresholds[0]) {
                    work->outcome = 1;
                } else if (work->points <= thresholds[1]) {
                    work->outcome = 2;
                } else {
                    work->outcome = 3;
                }
                work->phase = 10;
            }
        }
        break;
    case EVT_GIFT_NO_ITEMS:
        evtMessageWindowRequest(window, 4, -1, -1);
        work->phase = 9;
        break;
    case EVT_GIFT_WAIT_NO_ITEMS:
        if (evtMessageWindowIsDone(window) == 1) {
            work->phase = 4;
        }
        break;
    case EVT_GIFT_SHOW_REACTION:
        if (command->payload.h0039c440.lowLines == 0) {
            switch (work->outcome) {
            case 1:
                evtMessageWindowRequest(window, work->link * 3 + 7, -1, -1);
                break;
            case EVT_GIFT_OUTCOME_MIDDLE:
                evtMessageWindowRequest(window, work->link * 3 + 8, -1, -1);
                break;
            case EVT_GIFT_OUTCOME_HIGH:
                evtMessageWindowRequest(window, work->link * 3 + 9, -1, -1);
                break;
            default:
                K_Assert("mt_evtCustomEvent.c", 0xbfe);
                break;
            }
        } else {
            switch (work->outcome) {
            case 1:
                evtMessageWindowRequest(window, work->link * 3 + 0x61, -1, -1);
                break;
            case EVT_GIFT_OUTCOME_MIDDLE:
                evtMessageWindowRequest(window, work->link * 3 + 0x62, -1, -1);
                break;
            case EVT_GIFT_OUTCOME_HIGH:
                evtMessageWindowRequest(window, work->link * 3 + 0x63, -1, -1);
                break;
            default:
                K_Assert("mt_evtCustomEvent.c", 0xc0e);
                break;
            }
        }
        MT_Scene_ChangeResMotionById(work->resourceId, 0, command->payload.h0039c440.speakFrame, 0, 0, 0, 1.0f);
        MT_Scene_QueueResMotionById(work->resourceId, 0, command->payload.h0039c440.reactFrame, 0, 1, 0, 1.0f);
        work->phase = 11;
        break;
    case EVT_GIFT_WAIT_REACTION:
        if (evtMessageWindowIsDone(window) == 1) {
            work->phase = 12;
        }
        break;
    case EVT_GIFT_JUMP_STOP:
        frame = 0;
        switch (work->outcome) {
        case 0:
            frame = command->payload.h0039c440.giftTargetFrames[0];
            break;
        case 1:
            frame = command->payload.h0039c440.giftTargetFrames[1];
            break;
        case EVT_GIFT_OUTCOME_MIDDLE:
            frame = command->payload.h0039c440.giftTargetFrames[2];
            break;
        case EVT_GIFT_OUTCOME_HIGH:
            frame = command->payload.h0039c440.giftTargetFrames[3];
            break;
        default:
            K_Assert("mt_evtCustomEvent.c", 0xc2f);
            break;
        }
        evtWorkSetJumpFrame(event, frame);
        return KWLNTASK_STOP;
    }
    evtMessageWindowUpdate(window);
    return KWLNTASK_CONTINUE;
}
#pragma pop
// FUN_0039CD60
void evtCustomEventDestroyAgeruPresentTask(KwlnTask* task)
{
    EvtCustomWorkCD60* work;

    work = task->workData;
    if (work->cdvd != NULL) {
        H_Cdvd_Destroy(work->cdvd);
        work->cdvd = NULL;
    }
    evtMessageWindowClose(&work->window);
    evtFreePooled(work, EVT_POOL_CUSTOM_EVENT, 0x6c);
}
/* Update callback of "CustomEvent Hiduke Message" (date message): looks up the message for the current month / day
 * and event number (Comu_FindHidukeMessage), loads hidumes.pak / .bmd and shows it. */
// FUN_0039CDC0
void* evtCustomEventUpdateHidukeMessageTask(KwlnTask* task)
{
  EvtCustomDialogTaskWork* state;
  EvtMessageWindow* work;
  EvtEventWork* event;
  s32 fieldNo;
  s32 areaNo;
  s32 resourceNo;
  s32 unitNo;
  s32 dialogId;
  u32 fileSize;

  state = task->workData;
  work = &state->window;
  event = state->event;
  switch (state->phase) {
  case 0:
    fieldNo = clndGetCurrentMonth();
    areaNo = clndGetCurrentDay();
    resourceNo = evtGetMajorNo(event);
    unitNo = evtGetMinorNo(event);
    dialogId = Comu_FindHidukeMessage(fieldNo,areaNo,resourceNo,unitNo);
    state->dialogId = dialogId;
    if (dialogId == -1) {
      state->phase = 4;
    }
    else {
      state->textHandle = H_Cdvd_Request("event/sys/hidumes.pak",1);
      state->phase = 1;
    }
    break;
  case 1:
    if (H_Cdvd_IsFileLoaded(state->textHandle) == 1) {
      state->messageData = H_Cdvd_CacheFindFile("event/sys/hidumes.bmd",&fileSize);
      evtMessageWindowOpenType0(work,state->messageData);
      state->phase = 2;
    }
    break;
  case EVT_HIDUKE_SHOW:
    evtMessageWindowRequest(work,state->dialogId,-1,-1);
    state->phase = 3;
    break;
  case EVT_HIDUKE_WAIT:
    if (evtMessageWindowIsDone(work) == 1) {
      state->phase = 4;
    }
    break;
  case EVT_HIDUKE_STOP:
    return KWLNTASK_STOP;
  }
  evtMessageWindowUpdate(work);
  return KWLNTASK_CONTINUE;
}
// FUN_0039CFB0
void evtCustomEventDestroyHidukeMessageTask(KwlnTask* task)
{
    EvtCustomWorkCFB0* work;

    work = task->workData;
    if (work->cdvd != NULL) {
        H_Cdvd_Destroy(work->cdvd);
        work->cdvd = NULL;
    }
    evtMessageWindowClose(&work->window);
    evtFreePooled(work, EVT_POOL_CUSTOM_EVENT, 0x38);
}
/* Update callback of "CustomEvent Card Effect": the configured card type is kept for kind 0, only kinds 1..3 substitute the active Social Link id
 * (datGetActiveSocialLink). An invalid link asserts and stops in play mode (config[1] bit 3) and falls back to type 0 otherwise. Starts the Card Effect
 * task (evtCardEffectCreateTask) and waits for it. */
// FUN_0039D010
void* evtCustomEventUpdateCardEffectTask(KwlnTask* task)
{
  EvtCustomSetupTaskWork* work;
  u32* config;
  MtEvtCustomEntry* entry;
  s32 kind;
  s32 type;
  u16 value;

  work = task->workData;
  config = work->config;
  entry = work->entry;
  switch (work->phase) {
  case 0:
    kind = entry->kind;
    type = (s8)entry->type;
    value = entry->value;
    switch (kind) {
    case 0:
      break;
    case 1:
    case 2:
    case 3:
      type = FUN_0016dd40();
      break;
    }
    if (datIsSocialLinkIdValid((s16)type) == 0) {
      if ((config[1] & 8) != 0) {
        K_Assert("mt_evtCustomEvent.c",0xd88);
        return KWLNTASK_STOP;
      }
      type = 0;
    }
    work->messageTask = evtCardEffectCreateTask(task, type, kind, value);
    work->phase = 1;
    break;
  case 1:
    if (kwlnTaskExists(work->messageTask) == 0) {
      work->phase = 2;
    }
    break;
  case 2:
    return KWLNTASK_STOP;
  }
  return KWLNTASK_CONTINUE;
}
// FUN_0039D190
void evtCustomEventDestroyCardEffectTask(KwlnTask* task)
{
    evtFreePooled(task->workData, EVT_POOL_CUSTOM_EVENT, 0x10);
}
/* Draws the two-line Game Over choice (continue or not) with the selection bar. */
// FUN_0039D1C0
void evtCustomEventDrawGameOverChoices(EvtCustomMovieTaskWork* work)
{
    f32 position[2];
    f32 size[2];
    f32 uv0[2];
    f32 uv1[2];
    RwRGBA color;

    color = sMovieBaseColor;
    if (0 < work->fade)
    {
        color.a = (u8)work->fade;

        position[0] = 127.0f;
        position[1] = 183.0f;
        if (work->toggle == 1)
        {
            position[1] = position[1] + 30.0f;
        }
        size[0] = 10.0f;
        size[1] = 29.0f;
        uv0[0] = 0.4765625f;
        uv0[1] = 0.4296875f;
        uv1[0] = 0.515625f;
        uv1[1] = 0.65625f;
        evtDrawTexturedRect2D(position, size, uv0, uv1,
                     work->texture, &color, 5.0f, 0.0f, 0);

        position[0] = 137.0f;
        size[0] = 367.0f;
        size[1] = 29.0f;
        uv0[0] = 0.51171875f;
        uv0[1] = 0.4296875f;
        uv1[0] = 0.515625f;
        uv1[1] = 0.65625f;
        evtDrawTexturedRect2D(position, size, uv0, uv1,
                     work->texture, &color, 5.0f, 0.0f, 0);

        position[0] = 504.0f;
        size[0] = 10.0f;
        size[1] = 29.0f;
        uv0[0] = 0.5390625f;
        uv0[1] = 0.4296875f;
        uv1[0] = 0.578125f;
        uv1[1] = 0.65625f;
        evtDrawTexturedRect2D(position, size, uv0, uv1,
                     work->texture, &color, 5.0f, 0.0f, 0);

        if (work->toggle == 0)
        {
            /* retail repeats the placement in this arm before joining the common store below */
            color.g = 0;
            color.b = 0;
            color.r = 0;
            position[0] = 215.0f;
            position[1] = 184.0f;
        }
        else
        {
            color.r = 0xb6;
            color.g = 0xde;
            color.b = 0xff;
        }
        position[0] = 215.0f;
        position[1] = 184.0f;
        size[0] = 216.0f;
        size[1] = 26.0f;
        uv0[0] = 0.00390625f;
        uv0[1] = 0.0078125f;
        uv1[0] = 0.83203125f;
        uv1[1] = 0.2109375f;
        evtDrawTexturedRect2D(position, size, uv0, uv1,
                     work->texture, &color, 4.0f, 0.0f, 0);

        if (work->toggle == 1)
        {
            color.g = 0;
            color.b = 0;
            color.r = 0;
        }
        else
        {
            color.r = 0xb6;
            color.g = 0xde;
            color.b = 0xff;
        }
        position[0] = 184.0f;
        position[1] = 214.0f;
        size[0] = 159.0f;
        size[1] = 26.0f;
        uv0[0] = 0.00390625f;
        uv0[1] = 0.21875f;
        uv1[0] = 0.625f;
        uv1[1] = 0.421875f;
        evtDrawTexturedRect2D(position, size, uv0, uv1,
                     work->texture, &color, 4.0f, 0.0f, 0);

        position[0] = 341.0f;
        position[1] = 214.0f;
        size[0] = 118.0f;
        size[1] = 26.0f;
        uv0[0] = 0.00390625f;
        uv0[1] = 0.4296875f;
        uv1[0] = 0.46484375f;
        uv1[1] = 0.6328125f;
        evtDrawTexturedRect2D(position, size, uv0, uv1,
                     work->texture, &color, 4.0f, 0.0f, 0);
    }
}
/* Update callback of "CustomEvent GameOver": loads gameover.pak / .bmd / .tmx, fades the choice screen in, lets Up /
 * Down toggle the choice and Cross confirm, fades out and stores the answer in flag 0x1413 (set / cleared). */
// FUN_0039D550
void* evtCustomEventUpdateGameOverTask(KwlnTask* task)
{
  EvtCustomMovieTaskWork* work;
  u32* config;
  EvtMessageWindow* window;
  BmdHeader* bmd;
  void* texture;
  u32 fileSize;
  u32 loadState;
  s32 fade;

  work = (EvtCustomMovieTaskWork *)task->workData;
  config = work->config;
  window = &work->window;
  switch (work->phase) {
  case 0:
    if (((config[1] & 8) != 0) && (clndReturnZeroStub() == 0)) {
      datClearFlag(FLG_EVENT_GAMEOVER_CHOICE);
      return KWLNTASK_STOP;
    }
    work->archive = H_Cdvd_Request("event/sys/gameover.pak", 1);
    work->phase = 1;
    break;
  case 1:
    if (H_Cdvd_IsFileLoaded(work->archive) == 1) {
      bmd = H_Cdvd_CacheFindFile("event/sys/gameover.bmd", &fileSize);
      evtMessageWindowOpenType0(window, bmd);
      work->textureRequest = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, "event/sys/gameover.tmx", 0, 0, 0, 0, 0, 0, 0, 0, "mt_evtCustomEvent.c", 0xe90);
      work->phase = 2;
    }
    break;
  case EVT_GAME_OVER_TAKE_TEXTURE:
    texture = hsfdAsyncTakeResult(work->textureRequest, &loadState, 0);
    if (loadState == 1) {
      work->texture = texture;
      work->textureRequest = NULL;
      work->fade = 0;
      work->phase = 3;
    }
    break;
  case EVT_GAME_OVER_FADE_IN:
    fade = work->fade;
    work->fade = fade + 8;
    if (0xff < fade + 8) {
      work->fade = 0xff;
      work->phase = 4;
    }
    break;
  case EVT_GAME_OVER_INPUT:
    if (((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_UP) != 0) || ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_DOWN) != 0)) {
      work->toggle = (u32)(work->toggle == 0);
    }
    else if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_CROSS) != 0) {
      work->phase = 5;
    }
    break;
  case EVT_GAME_OVER_FADE_OUT_SET_CHOICE:
    if (work->fade < 9) {
      work->fade = 0;
      if (work->toggle == 0) {
        datClearFlag(FLG_EVENT_GAMEOVER_CHOICE);
      }
      else {
        datSetFlagOn(FLG_EVENT_GAMEOVER_CHOICE);
      }
      work->phase = 8;
    }
    else {
      work->fade = work->fade + -8;
    }
    break;
  case EVT_GAME_OVER_ASK_MESSAGE:
    evtMessageWindowRequest(window, 0, 1, -1);
    work->phase = 7;
    break;
  case EVT_GAME_OVER_READ_MESSAGE_CHOICE:
    if (evtMessageWindowIsDone(window) == 1) {
      if (evtMessageWindowGetResult(window) == 0) {
        datClearFlag(FLG_EVENT_GAMEOVER_CHOICE);
      }
      else {
        datSetFlagOn(FLG_EVENT_GAMEOVER_CHOICE);
      }
      work->phase = 8;
    }
    break;
  case EVT_GAME_OVER_STOP:
    return KWLNTASK_STOP;
  }
  evtCustomEventDrawGameOverChoices(work);
  evtMessageWindowUpdate(window);
  return KWLNTASK_CONTINUE;
}
// FUN_0039D880
void evtCustomEventDestroyGameOverTask(KwlnTask* task)
{
    EvtCustomWorkD880* work;

    work = task->workData;
    if (work->cdvd != NULL) {
        H_Cdvd_Destroy(work->cdvd);
        work->cdvd = NULL;
    }
    evtMessageWindowClose(&work->window);
    evtFreePooled(work, EVT_POOL_CUSTOM_EVENT, 0x40);
}
/* Update callback of "CustomEvent HavePeru": finds the hero's persona for the active Social Link's arcana, loads
 * haveperu.pak / .bmd and shows the line with the arcana and persona names as arguments. */
// FUN_0039D8E0
void* evtCustomEventUpdateHavePeruTask(KwlnTask* task)
{
  EvtCustomMessageTaskWork* work;
  u32* config;
  EvtMessageWindow* window;
  s8 arcana;
  s16 characterId;
  HCdvd* textHandle;
  BmdHeader* bmd;
  const char* arcanaName;
  const char* personaName;
  u32 fileSize;

  work = task->workData;
  config = work->config;
  window = &work->window;
  switch (work->phase) {
  case 0:
    if ((config[1] & 8) != 0) {
      characterId = FUN_0016dd40();
      work->socialLinkId = characterId;
      if (datIsSocialLinkIdValid(characterId) == 0) {
        K_Assert("mt_evtCustomEvent.c",0xf23);
      }
      if (datFindHeroPersonaForSocialLink((s16)work->socialLinkId,&work->row) == 0) {
        return KWLNTASK_STOP;
      }
    }
    else {
      work->socialLinkId = 0;
      work->row = 1;
    }
    textHandle = H_Cdvd_Request("event/sys/haveperu.pak",1);
    work->textHandle = textHandle;
    work->phase = 1;
    break;
  case 1:
    if (H_Cdvd_IsFileLoaded(work->textHandle) == 1) {
      bmd = H_Cdvd_CacheFindFile("event/sys/haveperu.bmd",&fileSize);
      evtMessageWindowOpenType0(window,bmd);
      work->phase = 2;
    }
    break;
  case EVT_LINK_MESSAGE_SHOW:
    arcana = datGetSocialLinkArcana((s16)work->socialLinkId);
    arcanaName = datCalcGetArcanaName((u8)arcana);
    evtMessageWindowSetTextArg(window, 0, arcanaName);
    personaName = datPersonaGetName((u16)work->row);
    evtMessageWindowSetTextArg(window, 1, personaName);
    evtMessageWindowRequest(window,0,-1,-1);
    work->phase = 3;
    break;
  case EVT_LINK_MESSAGE_WAIT:
    if (evtMessageWindowIsDone(window) == 1) {
      work->phase = 4;
    }
    break;
  case EVT_LINK_MESSAGE_STOP:
    return KWLNTASK_STOP;
  }
  evtMessageWindowUpdate(window);
  return KWLNTASK_CONTINUE;
}
// FUN_0039DB00
void evtCustomEventDestroyHavePeruTask(KwlnTask* task)
{
    EvtCustomWorkDB00* work;

    work = task->workData;
    if (work->cdvd != NULL) {
        H_Cdvd_Destroy(work->cdvd);
        work->cdvd = NULL;
    }
    evtMessageWindowClose(&work->window);
    evtFreePooled(work, EVT_POOL_CUSTOM_EVENT, 0x38);
}
// An explicit s16 result local confirms the contract but leaves the same four-word
// W295: the a0-sext was datHasPendingSocialLinkRankUp's hidden short argument, not an
// allocation floor; passing it explicitly matched.
// FUN_0039DB60
void* evtCustomEventUpdateLvupMesHavePeruTask(KwlnTask* task)
{
  EvtCustomMessageTaskWork* work;
  u32* config;
  EvtMessageWindow* window;
  s16 characterId;
  HCdvd* textHandle;
  BmdHeader* bmd;
  u32 fileSize;

  work = task->workData;
  config = work->config;
  window = &work->window;
  switch (work->phase) {
  case 0:
    if ((config[1] & 8) == 0) {
      datSetActiveSocialLink(SOCIAL_LINK_YUKARI);
      datStartSocialLink(SOCIAL_LINK_YUKARI);
      datSetSocialLinkRankReadyFlag(SOCIAL_LINK_YUKARI,2,1);
    }
    characterId = FUN_0016dd40();
    work->socialLinkId = characterId;
    if (datHasPendingSocialLinkRankUp(characterId) == 0) {
      return KWLNTASK_STOP;
    }
    textHandle = H_Cdvd_Request("event/sys/lvup.pak",1);
    work->textHandle = textHandle;
    work->phase = 1;
    break;
  case 1:
    if (H_Cdvd_IsFileLoaded(work->textHandle) == 1) {
      bmd = H_Cdvd_CacheFindFile("event/sys/lvup.bmd",&fileSize);
      evtMessageWindowOpenType0(window,bmd);
      work->phase = 2;
    }
    break;
  case EVT_LINK_MESSAGE_SHOW:
    evtMessageWindowRequest(window,0,-1,-1);
    work->phase = 3;
    break;
  case EVT_LINK_MESSAGE_WAIT:
    if (evtMessageWindowIsDone(window) == 1) {
      work->phase = 4;
    }
    break;
  case EVT_LINK_MESSAGE_STOP:
    return KWLNTASK_STOP;
  }
  evtMessageWindowUpdate(window);
  return KWLNTASK_CONTINUE;
}
// FUN_0039DD30
void evtCustomEventDestroyLvupMesHavePeruTask(KwlnTask* task)
{
    EvtCustomWorkDD30* work;

    work = task->workData;
    if (work->cdvd != NULL) {
        H_Cdvd_Destroy(work->cdvd);
        work->cdvd = NULL;
    }
    evtMessageWindowClose(&work->window);
    evtFreePooled(work, EVT_POOL_CUSTOM_EVENT, 0x34);
}
#pragma push
/* measured: evtCustomEventUpdatePerukoeTask nd 15 -> 0; keep the persona ID above the loop counter in the saved registers. */
#pragma opt_lifetimes on
/* Update callback of "CustomEvent Perukoe" (the persona's voice at a link rank): sets Yukari as active link, loads
 * perukoe.pak / .bmd, shows the persona name and skills of the link's persona list in the nm message window, and the
 * line for rank 10. */
// FUN_0039DD90
void* evtCustomEventUpdatePerukoeTask(KwlnTask* task)
{
    EvtCustomWorkE130* work;
    EvtEventWork* event;
    EvtMessageWindow* window;
    u32 size;
    s32 skillCount;
    u16 skills[12];
    s32 i;
    u32 persona;

    work = task->workData;
    event = work->event;
    window = &work->window;
    switch (work->phase) {
    case 0:
        if (!(event->flags & EVT_FLAG_PLAY_MODE)) {
            datSetActiveSocialLink(SOCIAL_LINK_YUKARI);
            datStartSocialLink(SOCIAL_LINK_YUKARI);
        }
        work->socialLink = (s16)datGetActiveSocialLink();
        work->index = 0;
        work->personas = Comu_ListArcanaPersonas(work->socialLink, &work->count);
        if (work->count <= 0) {
            return KWLNTASK_STOP;
        }
        work->cdvd = H_Cdvd_Request("event/sys/perukoe.pak", 1);
        work->phase = 1;
        break;
    case 1:
        if (H_Cdvd_IsFileLoaded(work->cdvd) == 1) {
            evtMessageWindowOpenType0(window, H_Cdvd_CacheFindFile("event/sys/perukoe.bmd", &size));
            fclMiscCreatePopupWindow(H_Cdvd_CacheFindFile("event/sys/tuto.bmd", &size));
            work->pending = TRUE;
            work->phase = 2;
        }
        break;
    case EVT_PERUKOE_SHOW_PERSONA: {
        s32 index = work->index;
        if (index >= work->count) {
            work->phase = 4;
            break;
        }
        {
            const u16* entry = &work->personas[index];
            persona = *entry;
        }
        {
            u8 level = gPersonaTable[persona].baseLevel;
            nmMesWindowSetCurrentValue(0, level, ITF_MES_VAR_NUMBER);
        }
        nmMesWindowSetCurrentString(1, datPersonaGetName((u16)persona));
        for (i = 0; i < 3; i++) {
            nmMesWindowSetCurrentString(i + 2, comuDataGetBlankText());
        }
        datPersonaCollectInnateSkills((u16)persona, skills, &skillCount);
        for (i = 0; i < skillCount; i++) {
            nmMesWindowSetCurrentString(i + 2, datCalcGetSkillName(skills[i]));
        }
        printf("personaid = %d\n", persona);
        fclMiscShowMessage(0);
        work->phase = 3;
        break;
    }
    case EVT_PERUKOE_WAIT_PERSONA:
        if (!nmMesWindowCurrentOpenState()) {
            nmMesWindowCloseCurrentAndReleaseRowText();
            work->index++;
            work->phase = 2;
        }
        nmMesWindowUpdateCurrentWithFrameClose();
        break;
    case EVT_PERUKOE_SHOW_END: {
        const char* text;
        if (datGetSocialLinkLevel(work->socialLink) == SOCIAL_LINK_MAX_LEVEL) {
            text = sPersonaVoiceFinished;
        } else {
            text = sPersonaVoiceMore;
        }
        evtMessageWindowSetTextArg(window, 5, text);
        evtMessageWindowRequest(window, 0, -1, -1);
        work->phase = 5;
        break;
    }
    case EVT_PERUKOE_WAIT_END:
        if (evtMessageWindowIsDone(window) == 1) {
            work->phase = 6;
        }
        break;
    case EVT_PERUKOE_STOP:
        return KWLNTASK_STOP;
    }
    evtMessageWindowUpdate(window);
    return KWLNTASK_CONTINUE;
}
#pragma pop
// FUN_0039E130
void evtCustomEventDestroyPerukoeTask(KwlnTask* task)
{
    EvtCustomWorkE130* work;

    work = task->workData;
    if (work->pending != 0) {
        fclDestroyMessage();
        work->pending = 0;
    }
    if (work->cdvd != NULL) {
        H_Cdvd_Destroy(work->cdvd);
        work->cdvd = NULL;
    }
    evtMessageWindowClose(&work->window);
    evtFreePooled(work, EVT_POOL_CUSTOM_EVENT, 0x44);
}
/* Starts the custom event task selected by a C-EVENT node's kind and marks the event as running a custom event (flag
 * 0x20000). */
// FUN_0039E1B0
u32 evtCustomEventStart(EvtEventWork* event, EvtChildNode* child)
{
    if (event->slots.customEventTask != NULL) {
        kwlnTaskDestroyWithHierarchy(event->slots.customEventTask);
        event->slots.customEventTask = NULL;
    }
    switch (child->payload.custom.kind) {
    case EVT_CEVENT_HIRU_SASOI: {
        EvtCustomWork9830* work = evtAllocPooled(sizeof(EvtCustomWork9830), EVT_POOL_CUSTOM_EVENT);
        work->event = event;
        work->command = child;
        work->resourceId = 0;
        event->slots.customEventTask = kwlnTaskCreate(event->slots.viewerTask,
            "CustomEvent HiruSasoi", KWLN_PRIO_EVENT_VIEWER_PLUS_1, evtCustomEventUpdateHiruSasoiTask, evtCustomEventDestroyHiruSasoiTask, work);
        break;
    }
    case EVT_CEVENT_BASHO2_SASOI: {
        EvtCustomTaskContext* work = evtAllocPooled(sizeof(EvtCustomWork9BE0), EVT_POOL_CUSTOM_EVENT);
        work->event = event;
        work->command = child;
        event->slots.customEventTask = kwlnTaskCreate(event->slots.viewerTask,
            "CustomEvent Basho2Sasoi", KWLN_PRIO_EVENT_VIEWER_PLUS_1, evtCustomEventUpdateBasho2SasoiTask, evtCustomEventDestroyBasho2SasoiTask, work);
        break;
    }
    case EVT_CEVENT_PARAM_UD: {
        EvtCustomTaskContext* work = evtAllocPooled(sizeof(EvtCustomWorkA560), EVT_POOL_CUSTOM_EVENT);
        work->event = event;
        work->command = child;
        event->slots.customEventTask = kwlnTaskCreate(event->slots.viewerTask,
            "CustomEvent ParamUD", KWLN_PRIO_EVENT_VIEWER_PLUS_1, evtCustomEventUpdateParamUdTask, evtCustomEventDestroyParamUdTask, work);
        break;
    }
    case EVT_CEVENT_HOLY_HOGO: {
        EvtCustomTaskContext* work = evtAllocPooled(sizeof(EvtCustomWorkA840), EVT_POOL_CUSTOM_EVENT);
        work->event = event;
        work->command = child;
        event->slots.customEventTask = kwlnTaskCreate(event->slots.viewerTask,
            "CustomEvent HolyHogo", KWLN_PRIO_EVENT_VIEWER_PLUS_1, evtCustomEventUpdateHolyHogoTask, evtCustomEventDestroyHolyHogoTask, work);
        break;
    }
    case EVT_CEVENT_HAN_DENWA: {
        KwlnTask* parent;
        u16 id;
        EvtCustomWorkB830* work;

        id = child->payload.custom.resourceId;
        parent = event->slots.viewerTask;
        work = RwMalloc(sizeof(EvtCustomWorkB830), rwMEMHINTDUR_GLOBAL);
        memset(work, 0, sizeof(EvtCustomWorkB830));
        work->resourceId = id;
        event->slots.customEventTask = kwlnTaskCreate(parent, "HanDenwa", KWLN_PRIO_EVENT_VIEWER_PLUS_1,
            evtCustomEventUpdateHanDenwaTask, evtCustomEventDestroyHanDenwaTask, work);
        break;
    }
    case EVT_CEVENT_UWAKI_HAKKAKU: {
        EvtCustomTaskContext* work = evtAllocPooled(sizeof(EvtCustomWorkC090), EVT_POOL_CUSTOM_EVENT);
        work->event = event;
        work->command = child;
        event->slots.customEventTask = kwlnTaskCreate(event->slots.viewerTask,
            "CustomEvent UwakiHakkaku", KWLN_PRIO_EVENT_VIEWER_PLUS_1, evtCustomEventUpdateUwakiHakkakuTask, evtCustomEventDestroyUwakiHakkakuTask, work);
        break;
    }
    case EVT_CEVENT_MORAU_PRESENT: {
        EvtCustomTaskContext* work = evtAllocPooled(sizeof(EvtCustomWorkC3E0), EVT_POOL_CUSTOM_EVENT);
        work->event = event;
        work->command = child;
        event->slots.customEventTask = kwlnTaskCreate(event->slots.viewerTask,
            "CustomEvent Morau Present", KWLN_PRIO_EVENT_VIEWER_PLUS_1, evtCustomEventUpdateMorauPresentTask, evtCustomEventDestroyMorauPresentTask, work);
        break;
    }
    case EVT_CEVENT_AGERU_PRESENT: {
        EvtCustomTaskContext* work = evtAllocPooled(sizeof(EvtCustomWorkCD60), EVT_POOL_CUSTOM_EVENT);
        work->event = event;
        work->command = child;
        event->slots.customEventTask = kwlnTaskCreate(event->slots.viewerTask,
            "CustomEvent Ageru Present", KWLN_PRIO_EVENT_VIEWER_PLUS_1, evtCustomEventUpdateAgeruPresentTask, evtCustomEventDestroyAgeruPresentTask, work);
        break;
    }
    case EVT_CEVENT_HIDUKE_MESSAGE: {
        EvtCustomTaskContext* work = evtAllocPooled(sizeof(EvtCustomWorkCFB0), EVT_POOL_CUSTOM_EVENT);
        work->event = event;
        work->command = child;
        event->slots.customEventTask = kwlnTaskCreate(event->slots.viewerTask,
            "CustomEvent Hiduke Message", KWLN_PRIO_EVENT_VIEWER_PLUS_1, evtCustomEventUpdateHidukeMessageTask, evtCustomEventDestroyHidukeMessageTask, work);
        break;
    }
    case EVT_CEVENT_CARD_EFFECT: {
        EvtCustomTaskContext* work = evtAllocPooled(sizeof(EvtCustomSetupTaskWork), EVT_POOL_CUSTOM_EVENT);
        work->event = event;
        work->command = child;
        event->slots.customEventTask = kwlnTaskCreate(event->slots.viewerTask,
            "CustomEvent Card Effect", KWLN_PRIO_EVENT_VIEWER_PLUS_1, evtCustomEventUpdateCardEffectTask, evtCustomEventDestroyCardEffectTask, work);
        break;
    }
    case EVT_CEVENT_GAME_OVER: {
        EvtCustomTaskContext* work = evtAllocPooled(sizeof(EvtCustomMovieTaskWork), EVT_POOL_CUSTOM_EVENT);
        work->event = event;
        work->command = child;
        event->slots.customEventTask = kwlnTaskCreate(event->slots.viewerTask,
            "CustomEvent GameOver", KWLN_PRIO_ETC_DRAW_PLUS_1, evtCustomEventUpdateGameOverTask, evtCustomEventDestroyGameOverTask, work);
        break;
    }
    case EVT_CEVENT_HAVE_PERU: {
        EvtCustomTaskContext* work = evtAllocPooled(sizeof(EvtCustomWorkDB00), EVT_POOL_CUSTOM_EVENT);
        work->event = event;
        work->command = child;
        event->slots.customEventTask = kwlnTaskCreate(event->slots.viewerTask,
            "CustomEvent HavePeru", KWLN_PRIO_EVENT_VIEWER_PLUS_1, evtCustomEventUpdateHavePeruTask, evtCustomEventDestroyHavePeruTask, work);
        break;
    }
    case EVT_CEVENT_LVUP_MES_HAVE_PERU: {
        EvtCustomTaskContext* work = evtAllocPooled(sizeof(EvtCustomWorkDD30), EVT_POOL_CUSTOM_EVENT);
        work->event = event;
        work->command = child;
        event->slots.customEventTask = kwlnTaskCreate(event->slots.viewerTask,
            "LvupMes HavePeru", KWLN_PRIO_EVENT_VIEWER_PLUS_1, evtCustomEventUpdateLvupMesHavePeruTask, evtCustomEventDestroyLvupMesHavePeruTask, work);
        break;
    }
    case EVT_CEVENT_PERUKOE: {
        EvtCustomTaskContext* work = evtAllocPooled(sizeof(EvtCustomWorkE130), EVT_POOL_CUSTOM_EVENT);
        work->event = event;
        work->command = child;
        event->slots.customEventTask = kwlnTaskCreate(event->slots.viewerTask,
            "CustomEvent Perukoe", KWLN_PRIO_EVENT_VIEWER_PLUS_1, evtCustomEventUpdatePerukoeTask, evtCustomEventDestroyPerukoeTask, work);
        break;
    }
    }
    if (event->slots.customEventTask == NULL) {
        K_Assert("mt_evtCustomEvent.c", 0x11b8);
    }
    event->flags |= EVT_FLAG_CUSTOM_EVENT;
    return 1;
}
// FUN_0039e6f0


u32 evtIsDebugKeysEnabled(void)



{

  return gEvtDebugKeysEnabled;

}
// W414 direct element-index loop probes raised evtCustomEventLoadAttachModelList nd17 -> nd37; retained cached entries form.
/* measured: with constant propagation off, the local constant stays in a variable as it does in
 * retail. */
#pragma push
#pragma opt_propagation off
/* Registers the event file's ATTACH MODEL resources (type-1 custom entries, ids from 30000) into the event work's
 * list1. */
// FUN_0039E700
void evtCustomEventLoadAttachModelList(EvtEventWork *work)
{
  EvtSceneSource *customData;
  int entryCount;
  int recordIndex;
  u8* resourceData;
  int value;
  s32 type;
  MtEvtCustomEntry *record;
  u16 *idSlot;
  s16 listId;
  void **resourceSlot;
  u32 *valueSlot;

  work->list1.count = 0;
  customData = work->customData;
  recordIndex = 0;
  type = 1;
  for (; recordIndex < customData->entryCount; recordIndex++) {
    record = customData->entries;
    record = record + recordIndex;
    if (record->type != type) {
      continue;
    }
    entryCount = work->list1.count;
    if (entryCount >= 10) {
      break;
    }
    resourceData = &customData->primary->image[0] + record->imageOffset;
    value = record->dataSize;
    listId = entryCount + 30000;
    idSlot = &work->list1.ids[entryCount];
    *idSlot = listId;
    resourceSlot = &work->list1.resources[entryCount];
    *resourceSlot = resourceData;
    valueSlot = &work->list1.values[entryCount];
    *valueSlot = value;
    value = work->list1.count;
    work->list1.count = value + 1;
  }
  printf("regist ATTACH MODEL no =%d\n",work->list1.count);
  return;
}
#pragma pop
// FUN_0039E7C0
void evtCustomEventDetachAllNpcAttachments(void)
{
    Resrc* res;

    for (res = MT_Scene_GetResListHead(RESRC_TYPE_MODELNPC); res != NULL; res = res->next) {
        evtCustomEventDetachAllModels(((ResrcModelNpc*)res)->mdl);
    }
}
// FUN_0039E820
void evtCustomEventDetachAllModels(Model* mdl)
{
    int i;

    for (i = 0; i < 3; i++) {
        evtCustomEventDetachModel(mdl, i);
    }
}
/* Attaches event-registered model `index` to model attach slot `slot` at the helper point `text`; returns 1 on
 * success. */
// FUN_0039E880
u32 evtCustomEventAttachModel(EvtEventWork* work, Model* mdl, s32 slot, s32 listIndex, u32 helperName)
{
  s32 started;
  RwMatrix matrix;

  if (work->list1.count <= listIndex) {
    return 0;
  }
  if (slot >= 3) {
    return 0;
  }
  started = 0;
  if ((mdl->attachedWpns[slot].flags & MDL_ATTACHED_WPN_ENABLED) && mdl->attachedWpns[slot].wpnMdl) {
    started = 1;
  }
  if (started == 1) {
    mdlDestroyAttachedWpn(mdl, slot);
  }
  if (mdlGetHelperMatrix(mdl, helperName, &matrix) == 0) {
    return 0;
  }
  if (mdlSearch(MODEL_TYPE_NPC, work->list1.ids[listIndex], 0) == NULL) {
    mdlCreateAttachedWpnFromRmdMemory(mdl, slot, 5, work->list1.ids[listIndex], work->list1.resources[listIndex],
                  work->list1.values[listIndex], 1);
  }
  else {
    mdlCreateAttachedWpn(mdl, slot, MODEL_TYPE_NPC, work->list1.ids[listIndex], 0);
  }
  mdlAttachedWpnSetHelperId(mdl, slot, helperName);
  return 1;
}
// FUN_0039EA20
void evtCustomEventDetachModel(Model* mdl, int slot)
{
    int attached;

    if (slot < 3 && slot >= 0 && mdl != NULL) {
        attached = 0;
        if ((mdl->attachedWpns[slot].flags & MDL_ATTACHED_WPN_ENABLED) != 0 && mdl->attachedWpns[slot].wpnMdl != NULL) {
            attached = 1;
        }
        if (attached == 1) {
            mdlDestroyAttachedWpn(mdl, slot);
        }
    }
}
/* measured: with constant propagation off, the local constant stays in a variable as it does in
 * retail. */
#pragma push
#pragma opt_propagation off
/* Registers the event file's PACK MODEL resources (type-2 custom entries, ids from 31000) into the event work's
 * list2. */
// FUN_0039EAA0
void evtCustomEventLoadPackModelList(EvtEventWork *work)
{
  MtEvtCustomList5 *output;
  EvtSceneSource *customData;
  int entryCount;
  int recordIndex;
  u8* resourceData;
  int value;
  s32 type;
  MtEvtCustomEntry *record;
  s16 *idSlot;
  void **resourceSlot;
  s32 *valueSlot;
  s16 listId;

  output = &work->list2;
  memset(output,0,0x38);
  customData = work->customData;
  recordIndex = 0;
  type = 2;
  for (; recordIndex < customData->entryCount; recordIndex++) {
    record = customData->entries;
    record = record + recordIndex;
    if (record->type != type) {
      continue;
    }
    entryCount = output->count;
    if (entryCount >= 5) {
      break;
    }
    resourceData = &customData->primary->image[0] + record->imageOffset;
    value = record->dataSize;
    listId = entryCount + 31000;
    idSlot = &output->ids[entryCount];
    *idSlot = listId;
    resourceSlot = &output->resources[entryCount];
    *resourceSlot = resourceData;
    valueSlot = &output->values[entryCount];
    *valueSlot = value;
    value = output->count;
    output->count = value + 1;
  }
  printf("PACK MODEL No =%d\n",output->count);
  return;
}
#pragma pop
/* Destroys the pack-model NPC resources reserved for the custom event: the type-3 resource ids 0x38e + i for i < 8 (0xf8e..0xf95 inclusive, created through
 * evtCustomEventResId by mt_evtLoadSave.c), only the ones that exist. Not a general cleanup. */
// FUN_0039EB90
void evtCustomEventReleaseReservedNpcSlots(void)
{
    int resourceIndex;
    u32 resourceId;
    u32 resource;

    for (resourceIndex = 0; resourceIndex < 8; resourceIndex = resourceIndex + 1) {
        resourceId = resourceIndex + 0x38eU & 0x3ff | 0xc00;
        resource = FUN_003b5d10((u16)resourceId);
        if (resource != 0) {
            MT_Scene_DestroyRes((u16)resourceId);
        }
    }
    return;
}
// FUN_0039EC10
void* evtCustomEventGetPackModel(EvtEventWork* work, int index, u32* outValue, u32* outId)
{
    if (index >= 5 || index < 0) {
        return 0;
    }
    *outValue = work->list2.values[index];
    *outId = (u16)work->list2.ids[index];
    return work->list2.resources[index];
}

// FUN_0039EC60
s32 evtCustomEventResId(s32 object)
{
    return object + 0x38e;
}

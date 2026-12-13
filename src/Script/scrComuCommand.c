#include "Kernel/Kwln/kwlnTask.h"
#include "include_asm.h"
#include "temporary.h"
#include "Kosaka/k_assert.h"
#include "Script/scrComuCommand.h"
#include "comuEventTypes.h"
#include "Event/mt_evtNode.h"
#include "Script/scrTraceCode.h"
#include "g_flags.h"
#include "Event/Comu/comuFunction.h"
#include "Main/Battle/Data/datCalc.h"
#include "Main/Battle/Data/datPersonaTypes.h"
#include "Main/Battle/Data/datPersona.h"
#include "Event/mt_evtMisc.h"
#include "datCalendar.h"
#include "Main/admini.h"
#include "comuData.h"
#include "Event/mt_evtMenu.h"
#include "comuTimerSequence.h"
#include "Scene/mt_sceneFunc.h"
#include "Event/mt_evtCustomEvent.h"
#include "pcId.h"
#include "itfMesIds.h"
#include "Event/mt_evtIds.h"
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */


void datGetItemName(short id, short rank);

void itfMesMngSetVariableText(int windowIndex, ...);
void datSetSocialLinkReversedFlag(s32 socialLink, s32 enabled);
void datSetSocialLinkBrokenFlag(s32 socialLink, s32 enabled);
u32 comuGetEventPlaceName(u32 placeId);
extern ComuSasoiCandidate sScrComuEventCandidate;

short datGetAcademicPoint(short pcId);
short datGetCharmPoint(short pcId);
short datGetCouragePoint(short pcId);
short datGetAcademicLevel(short academicPoint);
short datGetCharmLevel(short charmPoint);
short datGetCourageLevel(short couragePoint);
void datSetAcademicPoint(short pcId, short academicPoint);
void datSetCharmPoint(short pcId, short charmPoint);
void datSetCouragePoint(short pcId, short couragePoint);
const char* h_campGetAcademicLevelString(short idx);
const char* h_campGetCharmLevelString(short idx);
const char* h_campGetCourageLevelString(short idx);
void itfMesMngSetVariableValue(int windowIndex, ...);
void itfMesMngSetVariable(int windowIndex, ...);
ComuDayEvent* Comu_GetDayEvent(int index);
void mtMiscPlayOrStopEventAdx(int handle, int id, int slot);
void datPersonaCollectInnateSkills(u16 personaId, u16* skills, int* skillCount);
u32 comuGetLinkTitle(s32 socialLink);
int Comu_CollectCallLinks(void* links);
u16* Comu_ListArcanaPersonas(int socialLink, int *count);
void mtMiscStopSoundChannel(int channel, int fadeFrames);
void datAddSocialLinkExp(short socialLink, int amount);
/* Old-style on purpose: the retail call in scrComuRegisterShoppingOrder evaluates its arguments in K&R order (the two gp loads, then the
 * prices[slot] load before the slot move); the prototype in datSocialLink.h reorders them (nd 17). */
void datRegisterDayEvent();

extern s16 gScrComuSeesGirlLinkId0;
extern s16 gScrComuSeesGirlLinkId1;
extern s16 gScrComuSeesGirlLinkId2;
extern s16 gScrComuSeesGirlLinkId3;

static int sStartLinkEventSeqStarted;   // DAT_007ce5ac
static int sContinueEventSeqStarted;   // DAT_007ce5b0
static u32 sScrComuTodayDayEventId;   // DAT_007ce5b4
static ComuDayEvent* sScrComuTodayDayEvent;   // DAT_007ce5b8
static KwlnTask* sRankUpMessageTask; // 007ce5bc
static KwlnTask* sScrComuRevMailSeqTask;   // uGpffffb8d0
static KwlnTask* sScrComuHanDenwaTask;   // uGpffffb8d4
static int sEntryListIndex;   // iGpffffb8d8. Next entry the persona-skills command reads
static u16* sEntryList;   // iGpffffb8dc. Persona ids of the entry list scrComuStartEntryList opened
static int sEntryListCount;   // iGpffffb8e0. Entries in that list
static u32 sScrComuDueDayEventSlot; // DAT_007ce5d4


typedef struct
{
    s16 ids[6];
} ScrComuLinkIds;
static const s16 sRomanceLinkIds[6] = { 6, 7, 8, 9, 10, 11 }; // DAT_0069d518
typedef int code(...);
typedef struct {
  u64 xy;
  f32 z;
} EvtPosition65430;
typedef u8 bool;
typedef struct {
  u8 pad_00[0x80];
  s32 count;
  int *head;
  int *tail;
} MtEvtNodeList;
float evtDecodeMoveSpeed(int param);

void evtResetNonWorkPoolByteCounts(void);

// FUN_0035f1b0
u32 scrComuIsSocialLinkOpen(void)
{
    int socialLink;
    int isOpen;

    socialLink = scrGetIntPara(0);
    isOpen = datSocialLinkLevelIsNotZero(socialLink);
    if (isOpen == 1) {
        scrSetIntReturnVal(1);
    } else {
        scrSetIntReturnVal(0);
    }
    return 1;
}

/* Script command: among the six romance links (ids 6..11) that are open and neither reversed / pending nor broken,
 * finds the one with the highest rank and returns its 1-based position in that list (0 when there is none). */
// FUN_0035f210
u32 scrComuFindBestRomanceLinkSlot(void)
{
    s16 links[6];
    int i;
    int bestIdx;
    int best;
    int linkId;
    int isOpen;

    *(ScrComuLinkIds*)links = *(ScrComuLinkIds*)sRomanceLinkIds;
    bestIdx = -1;
    best = bestIdx;
    for (i = 0; i < 6; i++) {
        linkId = links[i];
        isOpen = datSocialLinkLevelIsNotZero(linkId);
        if (isOpen != 0 && datIsSocialLinkReversedOrPending(linkId) != 1 && datIsSocialLinkBroken(linkId) != 1 &&
            best < datGetSocialLinkLevel(linkId)) {
            bestIdx = i;
            best = datGetSocialLinkLevel(linkId);
        }
    }
    if (bestIdx == -1) {
        scrSetIntReturnVal(0);
    } else {
        scrSetIntReturnVal(bestIdx + 1);
    }
    return 1;
}

/* measured: scrComuFindBestSeesGirlLinkSlot nd 16 -> 0 */
#pragma optimization_level 1
/* Script command: same search as scrComuFindBestRomanceLinkSlot over the four forward link ids stored in the table at
 * 007cca60; returns the 1-based position of the highest-ranked usable link, or 0. */
// FUN_0035f360
u32 scrComuFindBestSeesGirlLinkSlot(void)
{
    s16 links[4];
    int i;
    int bestIdx;
    int best;
    int linkId;
    int isOpen;
    s16 link0;
    s16 link1;
    s16 link2;
    s16 link3;

    link0 = gScrComuSeesGirlLinkId0;
    link1 = gScrComuSeesGirlLinkId1;
    link2 = gScrComuSeesGirlLinkId2;
    link3 = gScrComuSeesGirlLinkId3;
    links[0] = link0;
    links[1] = link1;
    links[2] = link2;
    links[3] = link3;
    bestIdx = -1;
    best = bestIdx;
    for (i = 0; i < 4; i++) {
        linkId = links[i];
        isOpen = datSocialLinkLevelIsNotZero(linkId);
        if (isOpen != 0 && datIsSocialLinkReversedOrPending(linkId) != 1 && datIsSocialLinkBroken(linkId) != 1 &&
            best < datGetSocialLinkLevel(linkId)) {
            bestIdx = i;
            best = datGetSocialLinkLevel(linkId);
        }
    }
    if (bestIdx == -1) {
        scrSetIntReturnVal(0);
    } else {
        scrSetIntReturnVal(bestIdx + 1);
    }
    return 1;
}
#pragma optimization_level 2
#pragma optimization_level 2

/* Steps the pending social link event record once (comuEventExecStep); when it asks a question builds the event
 * request from the chosen prompt (event id, argument, flag) and starts it with adminiChangeSeq(ADMINI_SEQ_FIELD2,
 * req); returns 0 when the record is finished. `startedFlag` marks that a started sequence has ended (admini seq 0,
 * next -1) so answers are accepted again. */
// FUN_0035f4a0
u32 scrComuStartEventSequence(int* startedFlag)
{
    ComuSasoiCandidate* state;
    ComuSasoiPrompt* entry;
    int result;
    int force;
    int idx;
    ScrComuEventReq req;

    idx = 0;
    force = 0;
    state = datGetPendingComuEvent();
    if (*startedFlag == 1 && adminiGetNowSeqId() == 0 && adminiGetNextSeqId() == -1) {
        force = 1;
        *startedFlag = 0;
    }
    result = comuEventExecStep(state, &idx, force);
    if (result == 1) {
        if (idx != 0) {
            entry = &state->prompts[idx - 1];
            req.eventId = entry->eventId;
            req.variantId = entry->variantId;
            req.subVariantId = entry->flag;
            *startedFlag = 1;
            adminiChangeSeq(ADMINI_SEQ_FIELD2, &req, 0x1c, 0);
        }
    } else {
        return 0;
    }
    return 1;
}

// FUN_0035f5b0
u32 scrComuStartLinkEvent(void)
{
    int socialLink;
    int result;
    ComuSasoiCandidate buf;

    socialLink = scrGetIntPara(0);
    result = datSocialLinkLevelIsNotZero(socialLink);
    if (result == 0) {
        return 1;
    }
    if (scrGetCmdTimer() == 0) {
        sStartLinkEventSeqStarted = 0;
        result = Comu_BuildLinkEventCandidate(socialLink, &buf);
        K_ASSERT(result != 0, 0xbf);
        datSetPendingComuEvent(&buf);
    } else {
        if (scrComuStartEventSequence(&sStartLinkEventSeqStarted) == 0) {
            return 1;
        }
    }
    return 0;
}

// FUN_0035f680
u32 scrComuPrepareLinkEvent(void)
{
    int socialLink;
    int result;

    socialLink = scrGetIntPara(0);
    result = Comu_BuildLinkEventCandidate(socialLink, &sScrComuEventCandidate);
    K_ASSERT(result != 0, 0xd7);
    datSetActiveSocialLink(socialLink);
    result = scrGetMesHandleIdx();
    if (result >= 0) {
        itfMesMngSetVariableText(result, 0, comuGetEventPlaceName((u8)sScrComuEventCandidate.prompts[0].placeId));
    }
    return 1;
}

// FUN_0035f730
u32 scrComuContinueEventSequence(void)
{
    if (scrGetCmdTimer() == 0) {
        sContinueEventSeqStarted = 0;
        datSetPendingComuEvent(&sScrComuEventCandidate);
    } else {
        if (scrComuStartEventSequence(&sContinueEventSeqStarted) == 0) {
            return 1;
        }
    }
    return 0;
}

/* Script command: on the first call looks up today's dated scene event (comuTimerFindSchoolSceneEvent: event id, variant, argument);
 * when there is one it clears the active social link (0xff) and starts the event with
 * adminiChangeSeq(ADMINI_SEQ_FIELD2, req) and returns 0; returns 1 at once when there is none; later calls wait until
 * the sequence has ended. */
// FUN_0035f7a0
u32 scrComuRunScheduledSchoolScene(void)
{
    int result;
    ScrComuEventReq req;
    u32 c;
    u32 b;
    u32 a;

    c = 0;
    b = 0;
    a = 0;
    if (scrGetCmdTimer() == 0) {
        result = comuTimerFindSchoolSceneEvent(&c, &b, &a);
        if (result == 0) {
            return 1;
        } else {
            datSetActiveSocialLink(0xff);
            req.eventId = c;
            req.variantId = b;
            req.subVariantId = a;
            adminiChangeSeq(ADMINI_SEQ_FIELD2, &req, 0x1c, 0);
        }
    } else {
        if (adminiGetNowSeqId() == 0 && adminiGetNextSeqId() == -1) {
            return 1;
        } else {
            return 0;
        }
    }
    return 0;
}

/* Script command: adds points (cap 999) to the hero's Academics (0), Charm (1) or Courage (2); sets message variables
 * 0 and 1 to the old and new level names and returns 1 when the level changed, 0 otherwise. */
// FUN_0035f880
u32 scrComuAddSocialStatPoints(void)
{
    int oldLevel;
    int newLevel;
    const char* oldStr;
    const char* newStr;
    int statType;
    int points;
    int handle;

    oldLevel = 0;
    newLevel = 0;
    oldStr = NULL;
    newStr = NULL;
    handle = scrGetMesHandleIdx();
    if (handle < 0) {
        return 1;
    }
    statType = scrGetIntPara(0);
    K_ASSERT(statType < 3, 0x139);
    points = scrGetIntPara(1);
    switch (statType) {
    case 2:
        oldLevel = datGetCourageLevel(datGetCouragePoint(PC_HERO));
        points += datGetCouragePoint(PC_HERO);
        if (points > 999) {
            points = 999;
        }
        newLevel = datGetCourageLevel(points);
        datSetCouragePoint(PC_HERO, points);
        break;
    case 0:
        oldLevel = datGetAcademicLevel(datGetAcademicPoint(PC_HERO));
        points += datGetAcademicPoint(PC_HERO);
        if (points > 999) {
            points = 999;
        }
        newLevel = datGetAcademicLevel(points);
        datSetAcademicPoint(PC_HERO, points);
        break;
    case 1:
        oldLevel = datGetCharmLevel(datGetCharmPoint(PC_HERO));
        points += datGetCharmPoint(PC_HERO);
        if (points > 999) {
            points = 999;
        }
        newLevel = datGetCharmLevel(points);
        datSetCharmPoint(PC_HERO, points);
        break;
    }
    if (oldLevel != newLevel) {
        switch (statType) {
        case 2:
            oldStr = h_campGetCourageLevelString(oldLevel);
            newStr = h_campGetCourageLevelString(newLevel);
            break;
        case 0:
            oldStr = h_campGetAcademicLevelString(oldLevel);
            newStr = h_campGetAcademicLevelString(newLevel);
            break;
        case 1:
            oldStr = h_campGetCharmLevelString(oldLevel);
            newStr = h_campGetCharmLevelString(newLevel);
            break;
        }
        itfMesMngSetVariableText
(handle, 0, oldStr);
        itfMesMngSetVariableText(handle, 1, newStr);
        scrSetIntReturnVal(1);
    } else {
        scrSetIntReturnVal(0);
    }
    return 1;
}

// FUN_0035fbd0
u32 scrComuAddEquippedPersonaStat(void)
{
    int amount;
    short personaId;
    int statId;

    statId = scrGetIntPara(0);
    K_ASSERT(statId < 5, 0x186);
    amount = scrGetIntPara(1);
    personaId = datPersonaGetEquippedHeroPersonaSlot();
    datPersonaAddToNaturalStatHeroPersona(personaId, statId, amount);
    return 1;
}

// FUN_0035fc70
u32 scrComuAddPersonaBonusStatByPcId(void)
{
    int pcId;
    int statId;
    int amount;
    extern void datPersonaAddToBonusStatByPcId(u16 pcId, u16 statId, int amount);

    pcId = scrGetIntPara(0);
    statId = scrGetIntPara(1);
    K_ASSERT(statId < 5, 0x19a);
    amount = scrGetIntPara(2);
    datPersonaAddToBonusStatByPcId(pcId, statId, amount);
    return 1;
}

// FUN_0035fd00
u32 scrComuGetEquippedPersonaStat(void)
{
    short personaId;
    int statId;

    statId = scrGetIntPara(0);
    K_ASSERT(statId < 5, 0x1af);
    personaId = datPersonaGetEquippedHeroPersonaSlot();
    scrSetIntReturnVal(datPersonaGetHeroPersonaStatWithEquipment(personaId, statId));
    return 1;
}

// FUN_0035FD80
u32 scrComuGetEquippedPersonaId(void)
{
    u16 communityId;

    communityId = datPersonaGetEquippedHeroPersonaId();
    scrSetIntReturnVal(communityId);
    return 1;
}

// Element addresses are held as pointer values: b210 adds base + scaled index before the member displacement (docs/matching-levers.md E.5).
/* Shows today's shopping offer in the message variables: the four entry ids (0..3, names through datGetItemName), the sales pitch (4), the three
 * prices (5..7) and three quantities (9..11). Display only: the delivery lists are formatted by scrComuFormatShoppingDeliveryItems. */
// FUN_0035fdb0
u32 scrComuPrepareTodayShoppingOffer(void)
{
    int itemId;
    ComuDayEvent* event;
    int found;
    int i;
    int handle;
    int id;
    s16* entryIdSlot;
    u32* valueSlot;
    u8* quantitySlot;

    handle = scrGetMesHandleIdx();
    K_ASSERT(handle >= 0, 0x1d3);
    found = Comu_FindDayEventByDate(clndGetCurrentMonth(), clndGetCurrentDay(), &id);
    if (found == 1) {
        event = Comu_GetDayEvent(id);
        sScrComuTodayDayEventId = id;
        sScrComuTodayDayEvent = event;
        for (i = 0; i < 4; i++) {
            entryIdSlot = &event->entryIds[i];
            itemId = (u16)*entryIdSlot;
            datGetItemName((s16)itemId, 2);
            itfMesMngSetVariableValue(handle, i, itemId);
            itfMesMngSetVariableValue(handle, i + 0xd, 2);
        }
        itfMesMngSetVariableText(handle, 4, comuDataGetDayEventPitch(event->pitchIdx));
        for (i = 0; i < 3; i++) {
            valueSlot = &event->prices[i];
            itfMesMngSetVariable(handle, i + 5, *valueSlot, ITF_MES_VAR_NUMBER);
        }
        for (i = 0; i < 3; i++) {
            quantitySlot = &event->entryValues[i];
            itfMesMngSetVariable(handle, i + 9, *quantitySlot, ITF_MES_VAR_NUMBER);
        }
        scrSetIntReturnVal(1);
    } else {
        scrSetIntReturnVal(0);
    }
    return 1;
}


/* Script command COMM 224 (arity 1; next to the shopping handlers COMM 223 / 225): returns the price of slot 0..2 of today's shopping offer
 * (event->prices[slot]), the word scrComuRegisterShoppingOrder then passes to datRegisterDayEvent for subtraction from the hero's money. */
// FUN_0035ff80
u32 scrComuGetShoppingOfferPrice(void)
{
    int slot;
    ComuDayEvent* event;

    K_ASSERT(sScrComuTodayDayEvent != 0, 0x210);
    slot = scrGetIntPara(0);
    K_ASSERT(slot >= 0 && slot < 3, 0x215);
    event = sScrComuTodayDayEvent;
    scrSetIntReturnVal(event->prices[slot]);
    return 1;
}

// 12 bytes. Wrapped so the table init compiles as mwcc's inline block copy


/* Script command: orders slot 0..2 of today's shopping offer. datRegisterDayEvent pays that slot's price from the hero's money and
 * stores the slot as the event's priceIndex, but only when the event is not registered yet (a second order changes nothing). */
// FUN_00360020
u32 scrComuRegisterShoppingOrder(void)
{
    int slot;
    ComuDayEvent* event;

    K_ASSERT(sScrComuTodayDayEvent != 0, 0x223);
    slot = scrGetIntPara(0);
    event = sScrComuTodayDayEvent;
    datRegisterDayEvent(sScrComuTodayDayEventId, slot, event->prices[slot]);
    return 1;
}
#pragma optimization_level 2

/* Removing this loses scrComuFindBestSeesGirlLinkSlot (MATCH nd0 -> MISMATCH nd16) - measured W161. */
// FUN_00360090
u32 scrComuFindDueDayEvent(void)
{
    int result;
    int slot;

    result = scrGetMesHandleIdx();
    K_ASSERT(result >= 0, 0x23d);
    result = datFindDueDayEvent(&slot);
    if (result == 1) {
        sScrComuDueDayEventSlot = slot;
        scrSetIntReturnVal(1);
    } else {
        scrSetIntReturnVal(0);
    }
    return 1;
}


// 28 bytes. Payload for adminiChangeSeq(ADMINI_SEQ_COMU_EVENT?)



// Element addresses are held as pointer values: b210 adds base + scaled index before the member displacement (docs/matching-levers.md E.5).
/* Script command: formats the delivery list of the due day event into the message variables: for each of its first priceIndex + 2 entries the
 * item id (variable 2 * i, shown through its item name) and the quantity (variable 2 * i + 1). Returns the entry count as well. */
// FUN_00360110
u32 scrComuFormatShoppingDeliveryItems(void)
{
    int i;
    int priceIndex;
    int handle;
    int quantity;
    int itemId;
    int eventId;
    DatSocialLinkBlock* linkBlock;
    ComuDayEvent* event;
    s16* entryIdSlot;
    u8* quantitySlot;

    linkBlock = datGetSocialLinkBlock();
    eventId = sScrComuDueDayEventSlot;
    event = Comu_GetDayEvent(eventId);
    handle = scrGetMesHandleIdx();
    K_ASSERT(handle >= 0, 0x25e);
    priceIndex = linkBlock->dayEventPriceIndex[eventId];
    for (i = 0; i < priceIndex + 2; i++) {
        entryIdSlot = &event->entryIds[i];
        itemId = *entryIdSlot;
        quantitySlot = &event->entryValues[i];
        quantity = *quantitySlot;

        datGetItemName(itemId, 2);
        itfMesMngSetVariableValue(handle, i * 2, (short)itemId);
        itfMesMngSetVariable(handle, i * 2 + 1, quantity, ITF_MES_VAR_NUMBER);
        itfMesMngSetVariableValue(handle, i + 0xd, 2);
    }
    scrSetIntReturnVal(priceIndex + 2);
    return 1;
}

// FUN_00360250
u32 scrComuClaimShoppingDelivery(void)
{
    datGetSocialLinkBlock();
    datClaimDayEventRewards(sScrComuDueDayEventSlot);
    return 1;
}

// FUN_00360280
u32 scrComuGetSocialLinkLevel(void)
{
    char level;
    int socialLink;
    int valid;

    socialLink = scrGetIntPara(0);
    valid = datIsSocialLinkIdValid(socialLink);
    K_ASSERT(valid != 0, 0x293);
    level = datGetSocialLinkLevel(socialLink);
    scrSetIntReturnVal(level);
    return 1;
}

// Provisional name: second flag bank need not mean a pending reversal
// FUN_00360300
u32 scrComuIsLinkReversedOrPending(void)
{
    int socialLink;
    int result;

    socialLink = scrGetIntPara(0);
    result = datIsSocialLinkIdValid(socialLink);
    K_ASSERT(result != 0, 0x2a1);
    result = datSocialLinkLevelIsNotZero(socialLink);
    if (result == 0) {
        scrSetIntReturnVal(0);
        return 1;
    }
    result = datIsSocialLinkReversedOrPending(socialLink);
    if (result == 1) {
        scrSetIntReturnVal(1);
    } else {
        scrSetIntReturnVal(0);
    }
    return 1;
}

// FUN_003603d0
u32 scrComuIsLinkBroken(void)
{
    int socialLink;
    int result;

    socialLink = scrGetIntPara(0);
    result = datIsSocialLinkIdValid(socialLink);
    K_ASSERT(result != 0, 0x2b9);
    result = datSocialLinkLevelIsNotZero(socialLink);
    if (result == 0) {
        scrSetIntReturnVal(0);
        return 1;
    }
    result = datIsSocialLinkBroken(socialLink);
    if (result == 1) {
        scrSetIntReturnVal(1);
    } else {
        scrSetIntReturnVal(0);
    }
    return 1;
}

// FUN_003604a0
u32 scrComuAddSocialLinkExp(void)
{
    int socialLink;
    int value;
    int isOpen;

    socialLink = scrGetIntPara(0);
    value = datIsSocialLinkIdValid(socialLink);
    K_ASSERT(value != 0, 0x2d2);
    value = scrGetIntPara(1);
    K_ASSERT(value >= 0, 0x2d6);
    isOpen = datSocialLinkLevelIsNotZero(socialLink);
    if (isOpen == 0) {
        return 1;
    }
    datAddSocialLinkExp(socialLink, value);
    return 1;
}

// FUN_00360570
u32 scrComuRaiseSocialLinkLevel(void)
{
    char level;
    int socialLink;
    int result;

    socialLink = scrGetIntPara(0);
    result = datIsSocialLinkIdValid(socialLink);
    K_ASSERT(result != 0, 0x2ea);
    result = datSocialLinkLevelIsNotZero(socialLink);
    if (result == 0) {
        return 1;
    }
    level = datGetSocialLinkLevel(socialLink);
    if (level > 0 && level < 10) {
        datSetSocialLinkLevel(socialLink, level + 1);
    }
    return 1;
}

/* Removing this loses scrComuGetShoppingOfferPrice (MATCH nd0 -> MISMATCH nd7); loses scrComuRegisterShoppingOrder (MATCH nd0 -> MISMATCH nd7) - measured W161. */
// FUN_00360640
u32 scrComuSetLinkReversed(void)
{
    int socialLink;
    int enabled;
    int result;

    socialLink = scrGetIntPara(0);
    enabled = scrGetIntPara(1);
    result = datIsSocialLinkIdValid(socialLink);
    K_ASSERT(result != 0, 0x306);
    result = datSocialLinkLevelIsNotZero(socialLink);
    if (result == 0) {
        return 1;
    }
    datSetSocialLinkReversedFlag(socialLink, enabled != 0);
    return 1;
}

// FUN_003606f0
u32 scrComuSetLinkBroken(void)
{
    int socialLink;
    int enabled;
    int result;

    socialLink = scrGetIntPara(0);
    enabled = scrGetIntPara(1);
    result = datIsSocialLinkIdValid(socialLink);
    K_ASSERT(result != 0, 0x321);
    result = datSocialLinkLevelIsNotZero(socialLink);
    if (result == 0) {
        return 1;
    }
    datSetSocialLinkBrokenFlag(socialLink, enabled != 0);
    return 1;
}
// FUN_003607a0
u32 scrComuSetLinkSummaryMessageVars(void)
{
    int socialLink;
    int handle;
    int level;
    char arcana;
    int valid;

    socialLink = scrGetIntPara(0);
    level = 0;
    valid = datIsSocialLinkIdValid(socialLink);
    K_ASSERT(valid != 0, 0x33d);
    handle = scrGetMesHandleIdx();
    K_ASSERT(handle >= 0, 0x343);
    if (datSocialLinkLevelIsNotZero(socialLink) == 1) {
        level = datGetSocialLinkLevel(socialLink);
    }
    itfMesMngSetVariableText(handle, 0, comuGetLinkTitle(socialLink));
    arcana = datGetSocialLinkArcana(socialLink);
    itfMesMngSetVariableText(handle, 1, datCalcGetArcanaName(arcana));
    itfMesMngSetVariable(handle, 2, level, ITF_MES_VAR_NUMBER);
    return 1;
}

// FUN_003608e0
u32 scrComuGetLinkEventKind(void)
{
    int socialLink;
    int result;

    socialLink = scrGetIntPara(0);
    result = datIsSocialLinkIdValid(socialLink);
    K_ASSERT(result != 0, 0x367);
    result = datSocialLinkLevelIsNotZero(socialLink);
    K_ASSERT(result != 0, 0x36a);
    scrSetIntReturnVal(Comu_GetLinkEventKind(socialLink));
    return 1;
}

// FUN_00360990
u32 scrComuAdvanceRankUpSequence(void)
{
    int para0;
    int para1;

    para0 = scrGetIntPara(0);
    para1 = scrGetIntPara(1);
    if (scrGetCmdTimer() == 0) {
        sRankUpMessageTask = evtCardEffectCreateTask(NULL, para0, para1, 0x400);
    } else {
        if (kwlnTaskExists(sRankUpMessageTask) == 0) {
            sRankUpMessageTask = NULL;
            return 1;
        }
    }
    return 0;
}

// FUN_00360a40
u32 scrComuStartRevMailSeq(void)
{
    if (scrGetCmdTimer() == 0) {
        sScrComuRevMailSeqTask = comuTimerCreateRevMailSeqTask(0, 0xc00);
    } else {
        if (kwlnTaskExists(sScrComuRevMailSeqTask) == 0) {
            sScrComuRevMailSeqTask = 0;
            return 1;
        }
    }
    return 0;
}

// FUN_00360ab0
u32 scrComuHasInvitationCandidates(void)
{
    int result;
    u8 buf[128];

    result = Comu_CollectCallLinks(buf);
    if (result == 0) {
        scrSetIntReturnVal(0);
    } else {
        scrSetIntReturnVal(1);
    }
    return 1;
}

// FUN_00360b00
u32 scrComuStartHanDenwaTask(void)
{
    if (scrGetCmdTimer() == 0) {
        sScrComuHanDenwaTask = evtCustomEventCreateHanDenwaTask(0, 0xc00);
    } else {
        if (kwlnTaskExists(sScrComuHanDenwaTask) == 0) {
            sScrComuHanDenwaTask = 0;
            return 1;
        }
    }
    return 0;
}

// FUN_00360b70
u32 scrComuFindLinkPersona(void)
{
    int socialLink;
    int handle;
    int found;
    u32 personaId;

    socialLink = scrGetIntPara(0);
    handle = datIsSocialLinkIdValid(socialLink);
    K_ASSERT(handle != 0, 0x3d9);
    handle = scrGetMesHandleIdx();
    found = datFindHeroPersonaForSocialLink(socialLink, &personaId);
    if (found == 1) {
        if (handle >= 0) {
            itfMesMngSetVariableText(handle, 0, datPersonaGetName(personaId));
        }
        scrSetIntReturnVal(personaId);
    } else {
        scrSetIntReturnVal(0);
    }
    return 1;
}

/* Script command: op 0 calls mtMiscPlayOrStopEventAdx for channel + 3 with soundId; op 1 stops channel + 3 and does not read soundId (the stop acts
 * on the channel, not on a sound id). */
// FUN_00360c50
u32 scrComuControlEventAdx(void)
{
    int op;
    int channel;
    int soundId;

    op = scrGetIntPara(0);
    channel = scrGetIntPara(1);
    soundId = scrGetIntPara(2);
    switch (op) {
    case 0:
        mtMiscPlayOrStopEventAdx(0, soundId, channel + 3);
        break;
    case 1:
        mtMiscStopSoundChannel(channel + 3, 0);
        break;
    }
    return 1;
}

// FUN_00360cf0
u32 scrComuStartEntryList(void)
{
    int listId;

    listId = scrGetIntPara(0);
    sEntryListIndex = 0;
    sEntryList = Comu_ListArcanaPersonas(listId, &sEntryListCount);
    scrSetIntReturnVal(sEntryListCount);
    return 1;
}

/* Script command: reads the next persona of the entry list (sEntryList), sets message variables 0 / 1 to its base
 * level and name, blanks variables 2..4, then fills them with the names of the skills the persona starts with
 * (datPersonaCollectInnateSkills) and advances the list index. */
// FUN_00360d40
u32 scrComuFormatNextPersonaAndInnateSkills(void)
{
    int personaId;
    int blankSkillIdx;
    int handle;
    u16 skills[14];
    int skillCount;
    int learnedSkillIdx;

    personaId = sEntryList[sEntryListIndex];
    handle = scrGetMesHandleIdx();
    K_ASSERT(handle >= 0, 0x424);
    K_ASSERT(sEntryListCount > sEntryListIndex, 0x427);
    itfMesMngSetVariable(handle, 0, gPersonaTable[personaId].baseLevel, ITF_MES_VAR_NUMBER);
    itfMesMngSetVariableText(handle, 1, datPersonaGetName(personaId));
    for (blankSkillIdx = 0; blankSkillIdx < 3; blankSkillIdx++) {
        itfMesMngSetVariableText(handle, blankSkillIdx + 2, comuDataGetBlankText());
    }
    datPersonaCollectInnateSkills(personaId, skills, &skillCount);
    for (learnedSkillIdx = 0; learnedSkillIdx < skillCount; learnedSkillIdx++) {
        itfMesMngSetVariableText(handle, learnedSkillIdx + 2, datCalcGetSkillName(skills[learnedSkillIdx]));
    }
    sEntryListIndex++;
    return 1;
}


/* Tests whether an event child node's activation condition (none / event variable / flag) holds. */
// FUN_00360ed0
s32 evtChildNodeCompFlagHolds(EvtChildNode* child)
{
    s32 bankOffset;

    bankOffset = 0;
    if (evtNodeKindHasConditionColumn(child->kind) == 0) {
        return 1;
    }
    switch (child->area.source) {
    case 0:
        return 1;
    case 1:
        return child->area.expected == evtGetCutFlag(child->area.key);
    case EVT_COND_SOURCE_GLOBAL_FLAG:
        if (child->area.bank >= EVT_FLAG_BANK_COUNT) {
            return 0;
        }
        switch (child->area.bank) {
        case EVT_FLAG_BANK_E:
            bankOffset = 0;
            break;
        case EVT_FLAG_BANK_C:
            bankOffset = 0x400;
            break;
        case EVT_FLAG_BANK_S:
            bankOffset = 0x1000;
            break;
        }
        if (child->area.expected == 0) {
            return datIsFlagSet(child->area.key + bankOffset) == 0;
        }
        if (datIsFlagSet(child->area.key + bankOffset) == 1) {
            return 1;
        }
        return 0;
    default:
        printf("ASSERT!! Comp flag Invalid Value!! objtype =%d\n", child->kind);
        memset(&child->area, 0, sizeof(child->area));
        return 1;
    }
}




 
 
 
 


// FUN_00361050
void evtWorkSetJumpFrame(EvtEventWork* work, u32 frame)
{
    work->jumpFrame = frame;
    work->jumpPending = 1;
}

/* Resets the event main task's work block (limit 0x21c frames) while keeping the debug menu's window slots. */
// FUN_00361070
void evtWorkReset(EvtEventWork* work)
{
    u32 type;
    EvtWorkSlots slots;

    type = work->allocationAddress;
    slots = work->slots;
    memset(work, 0, sizeof(EvtEventWork));
    work->allocationAddress = type;
    work->slots = slots;
    evtResetNonWorkPoolByteCounts();
    work->flags |= EVT_FLAG_STOPPED;
    work->limit = 0x21c;
    work->limitMax = work->limit - 1;
    work->memoryStatsEnabled = 1;
}









// Transferred the matched node-walk shape: hoist the bound once, then advance
// the link before incrementing the counter. This improves nd216 -> nd189 at
// unchanged size 480/480; hidden-argument probes reached 504/480 and were reverted.
















/* W367 pragma probe: opt_loop_invariants on nd 61 -> 36; off nd 61; object 116/128. */


// Two honest branch-layout attempts were measured and reverted: an early return
// from the search loop regressed nd108 -> nd173/size260 -> 264; inverting the
// call test plus an early post-loop return regressed to nd118/size272.
#pragma opt_loop_invariants reset

















/* W367 pragma probe: opt_propagation off nd 1120 -> 1076; on nd 1120; object 1504/1584. */


#pragma opt_propagation reset






/* W367 pragma probe: opt_dead_assignments off nd 1471 -> 1426; on nd 1471; object 2220/2224. Stacked loop invariants exceeded the window (nd 1465, object 2228/2224). */


#pragma opt_dead_assignments reset
/* W367 pragma probe: opt_lifetimes on nd 1957 -> 1953; off nd 1957; object 2828/2960. */


// b210 floor: the only residual is call-argument setup order. At +0xc8/+0xcc,
// retail loads a2 before a0; at +0xec..+0x100, retail loads v0/addiu/andi,
// a3/t0 before a0, while b210 emits the independent a0 load first.
#pragma opt_lifetimes reset

// W295: the "call-argument setup order" here was fixable: retail loads the lh
// (arg3) before the stack fills and the lhu (arg1) last - two volatile-ordered
// temps reproduce it (same lever as evtUnitUpdateRotChange).


/* W367 pragma probe: opt_common_subs off nd 296 -> 280; on nd 296; object 512/528. */


#pragma opt_common_subs reset









// The first divergence suggests a 0x000ffc00 mask, but that informed spelling
// regressed nd219 -> nd224 and size392 -> 396, so it was reverted.
/* W367 pragma probe: opt_common_subs off nd 239 -> 170; on nd 239; object 400/400. */


// Corrected the case-0 byte contract to u8 (retail lbu). The seven remaining
// differing words are b210 call-argument setup order at +0x8c/+0x90 and
// +0xc8/+0xcc: retail materializes a1 before the independent a0 load.
#pragma opt_common_subs reset




// Caller-specific absolute BYTE-base loads reproduce retail's shared DAT offsets.
// A typed aggregate assignment and early stack-pointer local now reproduce
// retail's load/store staging; five reloc-masked words remain as b210 choices:
// a1 setup, v0/v1 load coloring, and independent store/call setup.
















/* W367 pragma probe: opt_loop_invariants on nd 103 -> 91; off nd 103; object 288/288. */


#pragma opt_loop_invariants reset






/* W367 pragma probe: opt_lifetimes on nd 404 -> 301; off nd 404; object 780/784. */


#pragma opt_lifetimes reset
/* W367 pragma probe: opt_lifetimes on nd 135 -> 125; off nd 135; object 300/336. */


#pragma opt_lifetimes reset
/* W367 stacked probe: opt_loop_invariants + opt_lifetimes nd 451 -> 431; singles 447/436; object 984/992. */


#pragma opt_lifetimes reset
#pragma opt_loop_invariants reset



// Removed an invented cast-only base local so the function uses param_3 directly.
// This improves nd245 -> nd244 at unchanged size348/352; the remaining first
// divergence is saved-register coloring and load/branch scheduling.
/* W367 pragma probe: opt_common_subs off nd 244 -> 212; on nd 244; object 348/352. */


#pragma opt_common_subs reset










/* W367 pragma probe: opt_common_subs off nd 836 -> 766; on nd 836; object 1388/1392. */


#pragma opt_common_subs reset














































/* W367 pragma probe: opt_loop_invariants on nd 296 -> 275; off nd 296; object 996/1024. */


#pragma opt_loop_invariants reset
/* W367 pragma probe: opt_loop_invariants on nd 886 -> 879; off nd 886; object 1396/1408. */


// Removing the decompiler's apparent t0 call-output assignment regressed
// nd224 -> nd234 at unchanged size376/384, so the assignment was restored.
#pragma opt_loop_invariants reset










/* W367 pragma probe: opt_common_subs off nd 72 -> 61; on nd 72; object 744/752. */


#pragma opt_common_subs reset








// b210 floor after an informed type attempt regressed and was reverted: all 22
// remaining words are cyclic saved-register coloring (ours s1/s0/s3/s2 versus
// retail s3/s2/s1/s0), including the dependent moves/sign extensions/branches.


/* W367 pragma probe: opt_common_subs off nd 977 -> 927; on nd 977; object 1564/1568. */


#pragma opt_common_subs reset






/* W367 pragma probe: opt_propagation off nd 1100 -> 1093; on nd 1100; object 1688/1696. */


#pragma opt_propagation reset

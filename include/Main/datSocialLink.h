#ifndef DATSOCIALLINK_H
#define DATSOCIALLINK_H

#include "Utils.h"
#include "rw/std/stddef.h"
#include "GameIds/socialLinkIds.h"

/* The highest rank of a social link. datGetSocialLinkLevel returns the stored rank unclamped: 0 for a link that was never started (datInitSocialLink
 * zeroes the block; a started link begins at 1), otherwise 1..10; rank 10 is the maximum the camp link row, the rank 10 comu events and the shop checks test. */
#define SOCIAL_LINK_MAX_LEVEL 10

void datSubtractSocialLinkDaysToReverse(s32 socialLink, s32 amount);
#include "comuSasoiData.h"


/* ITEMTBL #12: 91 calendar labels per US bank, not NPC availability. The zero month probe is beyond #12. See docs/modder-joins.md#field-schedule. */
typedef struct DatSocialLinkAvailability
{
    s16 first;         // 0x00. Month
    s16 second;        // 0x02. Day
    s32 flag;          // 0x04. Display if zero or set; March type 19 bypasses this test
    s16 type;          // 0x08. Index into gDatCalendarEventNames
    s16 pad_000a;    // 0x0a
} DatSocialLinkAvailability;
extern DatSocialLinkAvailability* gDatSocialLinkAvailability; // 007cdfb8

// 0x24-byte table of the social links the hero can be caught two-timing by (evtCustomEventUpdateUwakiHakkakuTask reads it).
typedef struct DatLinkPicks
{
    s32 links[6];          // 0x00
    s32 count;             // 0x18
    s32 secondLink;        // 0x1c
    s32 daysSinceApr5;     // 0x20
} DatLinkPicks;

// The social link block of DatHeroStatus (DatHeroStatus.socialLink, 0x508 bytes starting at 0x14): save chunk 3 stores it whole,
// datInitSocialLink clears it. datGetSocialLinkBlock() returns its address.
typedef struct DatSocialLinkBlock
{
    s16 activeSocialLink;          // 0x000
    s8 socialLinkStat[SOCIAL_LINK_COUNT];         // 0x002
    u32 socialLinkExp[SOCIAL_LINK_COUNT];         // 0x020. Current experience towards the next rank
    s8 progress[SOCIAL_LINK_COUNT];               // 0x098. Clamped to 0..9
    s16 lastMetDay[SOCIAL_LINK_COUNT];            // 0x0b6. Day count since Apr 5 when last met, 0 if never
    s16 daysToReverse[SOCIAL_LINK_COUNT];         // 0x0f2. Reverse countdown in days: 60 (romance links) / 90 / 1000 (never counts down); -1 each morning, -15 for another romance link. datSubtractSocialLinkDaysToReverse lowers it only for ranks 1..9, holds it at 1 while the link is the pending second comu event and clamps it at 0; reaching 0 does not write a flag by itself: the reversal is handled separately and sets the per-link flag FLG_COMU_REVERSED_BASE (2304) + link
    s16 dates[SOCIAL_LINK_COUNT];                 // 0x12e
    u16 counters[SOCIAL_LINK_COUNT];              // 0x16a. Capped at 0x20
    u16 status[SOCIAL_LINK_COUNT];                // 0x1a6
    u8 pad_01e2[2];                 // 0x1e2
    ComuSasoiCandidate event_1e4;  // 0x1e4. The pending event record: the comu timer sequence copies it as a whole, the scene boot decoder runs it
    u8 lastRomanceValid;           // 0x21c. 1 once a romance link has been remembered (set by datSetLastRomanceLink with lastRomanceLink and lastRomanceDay)
    u8 pad_021d;                    // 0x21d
    s16 lastRomanceLink;           // 0x21e. Id of the romance link (6..11) the hero last spent time with
    s16 lastRomanceDay;            // 0x220. Day count since Apr 5 of that meeting
    u8 pad_0222[2];                 // 0x222
    DatLinkPicks linkPicks;        // 0x224
    ComuSasoiCandidate event_248;  // 0x248. Second scene boot record
    s32 eventFlags[0x80];          // 0x280. Per calendar day event slot: [slot] is 1 once it is registered, [slot + 0x40] is 1 once its reward was handed out
    u8 dayEventPriceIndex[0x40];        // 0x480. Per calendar day event: the index (0..2) of the offered price that was ordered (written by datRegisterDayEvent); delivery hands out priceIndex + 2 entries
    s8 cancellationMonth[SOCIAL_LINK_COUNT];              // 0x4c0. Month the link was last met on the calendar
    s8 cancellationDay[SOCIAL_LINK_COUNT];                // 0x4de. Day of that meeting
    u8 unused04fc[3];                 // 0x4fc
    u8 eventCounters[8];           // 0x4ff. Capped at 200
    u8 pad_0507;                    // 0x507
} DatSocialLinkBlock;

typedef char DatSocialLinkBlockSize[(sizeof(DatSocialLinkBlock) == 0x508) ? 1 : -1];
typedef char DatSocialLinkBlock_event_1e4_at_0x1e4[(offsetof(DatSocialLinkBlock, event_1e4) == 0x1e4) ? 1 : -1];
typedef char DatSocialLinkBlock_linkPicks_at_0x224[(offsetof(DatSocialLinkBlock, linkPicks) == 0x224) ? 1 : -1];
typedef char DatSocialLinkBlock_event_248_at_0x248[(offsetof(DatSocialLinkBlock, event_248) == 0x248) ? 1 : -1];
typedef char DatSocialLinkBlock_eventFlags_at_0x280[(offsetof(DatSocialLinkBlock, eventFlags) == 0x280) ? 1 : -1];
typedef char DatSocialLinkBlock_dayEventPriceIndex_at_0x480[(offsetof(DatSocialLinkBlock, dayEventPriceIndex) == 0x480) ? 1 : -1];
typedef char DatSocialLinkBlock_meetMonth_at_0x4c0[(offsetof(DatSocialLinkBlock, cancellationMonth) == 0x4c0) ? 1 : -1];
typedef char DatSocialLinkBlock_extraCounters_at_0x4ff[(offsetof(DatSocialLinkBlock, eventCounters) == 0x4ff) ? 1 : -1];

// Absolute view of the social-link dates stored in DatGlobal (the lastMetDay array of the block, at DatGlobal + 0x74 + 0xb6).
typedef struct DatSocialLinkGlobalView
{
    u8 unused0000[0x12a]; // 0x000
    s16 lastMetDay[SOCIAL_LINK_COUNT];        // 0x12a. Day count since Apr 5, 0 if never met
} DatSocialLinkGlobalView;

s32 datIsSocialLinkBroken(s32 socialLink);

// g_data.c: the block of the active social link, and the pending event record kept at 00836458
DatSocialLinkBlock* datGetSocialLinkBlock(void);
ComuSasoiCandidate* datGetPendingComuEvent(void);
s8 datGetSocialLinkLevel(s16 socialLink);
s8 datGetSocialLinkArcana(s16 socialLink);
s32 datFindHeroPersonaForSocialLink(s16 socialLink, u32* personaId);
u32 datIsSocialLinkIdValid(s16 socialLink);
void datSetSocialLinkLevel(s16 socialLink, s8 level);
s32 datFindDueDayEvent(s32* outSlot);
void datRegisterDayEvent(s32 slot, s32 priceIndex, s32 amount);
void datStartSocialLink(s16 socialLink);
s32 datGetDaysSinceSocialLinkMet(s16 socialLink);
s32 datIsSocialLinkReversedOrPending(s32 socialLink);
void datClaimDayEventRewards(s32 slot);
void datSetActiveSocialLink(s16 activeSocialLink);
s16 datGetActiveSocialLink(void);
u32 datSocialLinkLevelIsNotZero(s16 socialLink);
void datSetPendingComuEvent(const ComuSasoiCandidate* values);
s32 datIsPendingComuEventMode1(void);
s32 datHasPendingComuEvent(void);
s32 datHasPendingSocialLinkRankUp(s32 socialLink);
void datStampSocialLinkCancellationDate(s32 socialLink);
s32 datIsRomanceSocialLink(s16 value);
void datScheduleComuEvent(s32 month, s32 day, const ComuSasoiCandidate* record, s32 flag);

#endif

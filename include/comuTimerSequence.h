#ifndef COMUTIMERSEQUENCE_H
#define COMUTIMERSEQUENCE_H

#include "Utils.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Main/datSocialLink.h"
#include "Event/mt_evtMessage.h"
#include "h_cdvd.h"
#include "GameIds/socialLinkIds.h"

typedef enum ComuTimerPhase
{
    COMU_TIMER_PHASE_START = 0x0, // Provisional name: Not every social step uses this phase sequence
    COMU_TIMER_PHASE_DELAY = 0x1, // Provisional name: Not every social step uses this phase sequence
    COMU_TIMER_PHASE_WAIT_SEQUENCE = 0x2, // Provisional name: Not every social step uses this phase sequence
    COMU_TIMER_PHASE_FINISH = 0x3, // Provisional name: Not every social step uses this phase sequence
    COMU_TIMER_PHASE_LUNCH_FINISH = 0x4, // Provisional name: This finish phase is specific to the lunch callback
} ComuTimerPhase;

typedef enum ComuRunPendingPhase
{
    COMU_PENDING_PHASE_INIT = 0x0, // Provisional name: The pending event path was not observed in a run
    COMU_PENDING_PHASE_RUN_EVENT = 0x1, // Provisional name: The pending event path was not observed in a run
    COMU_PENDING_PHASE_SET_DELAY = 0x2, // Provisional name: The pending event path was not observed in a run
    COMU_PENDING_PHASE_WAIT_DELAY = 0x3, // Provisional name: The pending event path was not observed in a run
    COMU_PENDING_PHASE_WAIT_SEQUENCE = 0x4, // Provisional name: The pending event path was not observed in a run
} ComuRunPendingPhase;

// 88 bytes. Work area of the comu timer sequence task; each step function returns the next step
typedef struct ComuTimerWork
{
    s32 state;    // 0x00. Phase inside the current step
    s32 timer;    // 0x04. Frames waited so far
    s32 timerMax; // 0x08. Frames to wait before the phase ends
    s32 unused0c; // 0x0c. Only ComuTimerWork_Reset zeroes it, nothing reads it
    s32 unused10; // 0x10. Only ComuTimerWork_Reset zeroes it, nothing reads it
    s32 unused14; // 0x14. Only ComuTimerWork_Reset zeroes it, nothing reads it
    KwlnTask* task;                  // 0x18
    u8 pad_1c[4];                    // 0x1c
    ComuSasoiCandidate snapshot;     // 0x20. Copy of the social link block's pending event record (+0x1e4)
} ComuTimerWork;

// The pending social event record at 0095b750 (the timer sequence copies it into the social link block)
ComuSasoiCandidate* comuTimerGetPendingEvent(void);

// 184 bytes. Work area of the RevMailSeq task
typedef struct RevMailSeqWork
{
    s32 state;          // 0x00
    s32 timer;          // 0x04
    s32 timerMax;       // 0x08
    u16 sceneResourceId;      // 0x0c
    u8 pad_0e[2];             // 0x0e
    s32 mailCount;            // 0x10
    s32 mailIdx;              // 0x14
    s32 socialLinks[SOCIAL_LINK_COUNT]; // 0x18
    KwlnTask* taskHandle;     // 0x90
    EvtMessageWindow msgWindow; // 0x94
    HCdvd* fileHandle;        // 0xb4
} RevMailSeqWork;
typedef char RevMailSeqWorkSizeCheck[(sizeof(RevMailSeqWork) == 0xb8) ? 1 : -1];

/* Event numbers dispatched by the calendar timer. The school and holiday date-message
 * IDs key the date rows of comuTable resource 0x70; the class variants come from 0x7d. */
typedef enum ComuEventNo {
    COMU_EVENT_NO_STORY_BRIEFING = 0x8c,          // E140_004: Tartarus briefing.
    COMU_EVENT_NO_SCHOOL_HIDUKE_MESSAGE = 0x321,  // E801_001: school date announcements.
    COMU_EVENT_NO_MORNING_SCENE_A = 0x322,        // E802_001: school morning conversation A.
    COMU_EVENT_NO_MORNING_SCENE_B = 0x323,        // E803_001: school morning conversation B.
    COMU_EVENT_NO_CLASS_DOZE = 0x325,             // E805: stay awake or doze off.
    COMU_EVENT_NO_CLASS_QUIZ = 0x326,             // E806: classroom question and answer.
    COMU_EVENT_NO_CLASS_LECTURE = 0x327,          // E807: the teacher's lecture.
    COMU_EVENT_NO_HOLIDAY_WAKEUP = 0x328,         // E808_001: no school today, wake up for a meeting.
    COMU_EVENT_NO_INVITATION = 0x329,             // E809_001: a link invites the hero somewhere.
    COMU_EVENT_NO_APPOINTMENT_CANCEL_TEXT = 0x32a, // Provisional name: the cancellation path is known, but E810's presentation as a text was not independently verified.
    COMU_EVENT_NO_HOLIDAY_HIDUKE_MESSAGE = 0x32b, // E811_001: holiday date announcements.
    COMU_EVENT_NO_LUNCH_INVITATION = 0x32c,       // Provisional name: comuTimerStepHiruSasoi requests variant 2; E812_001 is only a wrapper.
    COMU_EVENT_NO_TIMER_PROMPT = 0x336, // Provisional name: The KOIBITO labels do not identify the exact timer prompt.
    COMU_EVENT_NO_MOVIE_INVITATION = 0x38e,       // E910_001: invitation with link title, Arcana and rank.
} ComuEventNo;

// 28 bytes. Payload of adminiChangeSeq(ADMINI_SEQ_FIELD2): starts a social link event (K_Seq_CallField2 reads 0x0c/0x10/0x14 as the event reader's arguments)
typedef struct ComuTimerSeqReq
{
    u8 unused00[0x0c]; // 0x00
    u32 eventId;     // 0x0c. Event number (ComuEventNo for the built-in calendar events)
    u32 variantId;   // 0x10. Variant id: the event reader's variantId (writers store 1, 2, 4 or a prompt argument)
    u32 subVariantId; // 0x14. The event reader's sub-variant (ComuLookupRow.subVariant): a social link id or a scene argument
    u32 unused18;      // 0x18
} ComuTimerSeqReq;

// 28 bytes. Payload of adminiChangeSeq(ADMINI_SEQ_FIELD): changes the field map (K_Seq_CallField reads the five u16 as K_Field_CreateRootTask's majorId, minorId, entryId, the word at 0x06, altMinorId)
typedef struct ComuFieldSeqReq
{
    u16 majorId;     // 0x00
    u16 minorId;     // 0x02
    u16 entryId;     // 0x04. Entry marker id of the field the sequence changes to (FldRootWork.entryId: the marker the party arrives at)
    u16 fieldVariant;      // 0x06
    u16 altMinorId;  // 0x08. Alternate minor id, always 0 here (the field root then derives it with K_Fldrc_GetAltMinorId)
    u8 unused0a[0x12]; // 0x0a
} ComuFieldSeqReq;

u32 comuTimerFindSchoolSceneEvent(u32* eventId, u32* argument1, u32* argument2);

KwlnTask* comuTimerCreateRevMailSeqTask(KwlnTask* parent, u16 sceneResourceId);

#endif

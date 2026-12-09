#ifndef COMU_SASOI_DATA_H
#define COMU_SASOI_DATA_H

#include "Utils.h"

// Date slot of the event schedule (ComuTable.slots)
typedef struct ComuSasoiSlot
{
    u8 month;  // 0x00
    u8 day;    // 0x01
    u8 comuId; // 0x02. 0xff matches any link.
} ComuSasoiSlot;

// Level window in which a link can invite (ComuTable.rules)
typedef struct ComuSasoiRule
{
    u8 comuId;       // 0x00
    u8 minLevel;     // 0x01
    u8 maxLevel;     // 0x02
    u8 unk_03;       // 0x03
    u16 introLine;   // 0x04: first message of the invitation
    u16 introSecond; // 0x06: second argument of the opening evtMessageWindowRequest
    u16 acceptLine;  // 0x08: reply when the hero accepts
    u16 declineLine; // 0x0a: reply when the hero declines
} ComuSasoiRule;
typedef char ComuSasoiRule_sizeof[(sizeof(ComuSasoiRule) == 0xc) ? 1 : -1];

// Period during which a link cannot invite (ComuTable.blackouts). A month of 0xff
// in the end date makes the start date a single date or special calendar condition.
typedef struct ComuSasoiBlackout
{
    u8 comuId;     // 0x00
    u8 startMonth; // 0x01
    u8 startDay;   // 0x02
    u8 endMonth;   // 0x03
    u8 endDay;     // 0x04
} ComuSasoiBlackout;

// A class scene scheduled for a calendar day and period (event 0x325 / 0x326 / 0x327).
typedef struct ComuClassEvent
{
    u8 month;
    u8 day;
    u8 unk02[2];
    s32 afternoon;  // 0 = the morning period (time 2), nonzero = the afternoon (time 4)
    u16 eventId;
    u8 arg1;
    u8 arg2;
} ComuClassEvent;

// Three halfwords copied together by the invitation builder (003BE410, 003BE4B8, FUN_003be2a0). Retail copies them as halfwords
// and, for one source table, clears the byte at 0x05 afterwards.
typedef struct ComuSasoiPrompt
{
    s16 messageId; // 0x00. The event number comuGetEventPlaceName maps to a name is its low byte (callers narrow it to u8; DatSocialEventRecord calls that byte kind)
    u16 eventId;   // 0x02. Event started when this prompt is chosen (FUN_003bf180's first argument; retail reads it with lhu)
    u8 arg;        // 0x04
    u8 flag;       // 0x05
} ComuSasoiPrompt;
typedef char ComuSasoiPrompt_sizeof[(sizeof(ComuSasoiPrompt) == 6) ? 1 : -1];

// Calendar day on which an invitation is already taken (entries of ComuSasoiState.pairs)
typedef struct ComuSasoiPair
{
    u8 month; // 0x00
    u8 day;   // 0x01
} ComuSasoiPair;

// Social link record in the invitation table (0x18 bytes)
typedef struct ComuSasoiEntry
{
    u8 comuId;                  // 0x00
    u8 unk_01;                  // 0x01
    ComuSasoiPrompt prompts[2]; // 0x02. Copied into the candidate's first two prompts
    u16 values[5];              // 0x0e. Copied into ComuSasoiCandidate.values
} ComuSasoiEntry;
typedef char ComuSasoiEntry_sizeof[(sizeof(ComuSasoiEntry) == 0x18) ? 1 : -1];

// Invitation tables of the comu table (ComuTable.sasoi, returned by FUN_003bdd50)
typedef struct ComuSasoiState
{
    ComuSasoiEntry* entries; // 0x00
    s32 entryCount;          // 0x04
    ComuSasoiPair* pairs;    // 0x08
    s32 pairCount;           // 0x0c
} ComuSasoiState;

/* Kind of a candidate record (ComuSasoiCandidate::kind): which of the link's event bodies FUN_003be2a0 builds and comuEventExecStep runs. The ladder
 * of FUN_003bded0 / FUN_003be8e0 picks it from the link's state. High for RANKUP and INVITATION (the field logs of the six rank-up routes and the day-loop
 * routes, and their producers); the others are medium or low as marked. */
typedef enum ComuEventKind {
    COMU_EVENT_HANGOUT = 0,        /* medium: the ladder's result when nothing is ready; comuEventExecStep runs the normal hang-out (progress + 1, days-to-reverse reset) */
    COMU_EVENT_RANKUP = 1,         /* high: applies the pending rank-up at step 0 (FUN_001725a0) and clears the invitation flags at its end; FUN_003be2a0 raises the link's level with `advance` */
    COMU_EVENT_RANKUP_RECORD = 2,  /* low: the ladder returns it when a rank-up is ready and the record's flags (FUN_003be1c0) hold; the prompt comes from the record table (comuFindRecordPrompt) */
    COMU_EVENT_REVERSED = 3,       /* medium: the link is reversed or pending (FUN_001717c0); promptsKind3[link]; no route reaches it */
    COMU_EVENT_BROKEN = 4,         /* medium: the link is broken (FUN_00172160); promptsKind4[link] */
    COMU_EVENT_MAX_RANK = 5,       /* medium: rank 10; the closing prompt of copy0; only the countdown is reset */
    COMU_EVENT_ROMANCE_STATUS = 6, /* low: FUN_003be2a0 asserts a romance link (6..11) and picks promptsKind6[(link - 6) * 4 + status tier]; the ladder never produces it */
    COMU_EVENT_INVITATION = 7,     /* high: comuSasoiMakeInvitation and the other invitation builders pass it to FUN_003be2a0; the step sets the link's FLG_COMU_INVITED_BASE flag at its end */
} ComuEventKind;

/* ComuSasoiCandidate::state, the state machine of comuEventExecStep (the field log of a rank-up walks 0 -> 1 -> 2 -> 1 -> 3). */
typedef enum ComuEventState {
    COMU_EVENT_STATE_START = 0,     /* make the link active, set the neglect flag, step 0 */
    COMU_EVENT_STATE_PICK_STEP = 1, /* choose the kind's next step: to RUN_STEP while step < 4, else DONE */
    COMU_EVENT_STATE_RUN_STEP = 2,  /* run the step: ask the player when allowAnswers is set, apply the script's FLG_COMU_REQ_* requests, back to PICK_STEP */
    COMU_EVENT_STATE_DONE = 3,      /* finish: the kind's closing flags, days-to-reverse reset, the link's rank-up handling */
} ComuEventState;

// Invitation record of one candidate link (0x38 bytes, filled by FUN_003be8e0 through FUN_003be2a0).
typedef struct ComuSasoiCandidate
{
    u8 comuId;                  // 0x00
    u8 socialLink;              // 0x01. Social link of the spot FUN_003be020 picked (kind 0): comuEventExecStep passes it to datSetActiveSocialLink / datSocialLinkLevelIsNotZero
    u8 kind;                    // 0x02. ComuEventKind
    u8 unk_03;
    s32 promptCount;            // 0x04: valid entries of prompts
    u8 step;                    // 0x08. Progress through the kind's steps (comuEventExecStep), 4 when finished
    u8 unk_09[3];               // 0x09
    s32 state;                  // 0x0c. ComuEventState (comuEventExecStep)
    u32 mode;                   // 0x10. FUN_00172a20 sets it on the pending record, FUN_00172a30 tests it for 1
    u16 values[5];              // 0x14
    ComuSasoiPrompt prompts[4]; // 0x1e
    u8 unk_36[2];               // 0x36
} ComuSasoiCandidate;
typedef char ComuSasoiCandidate_sizeof[(sizeof(ComuSasoiCandidate) == 0x38) ? 1 : -1];

// One row of a link's rank table (copy0 resource): two prompts and the link whose spot the rank also unlocks.
typedef struct ComuSasoiRankRow
{
    ComuSasoiPrompt prompts[2]; // 0x00
    u8 spotLink;                // 0x0c. 0 when the row has no spot
    u8 unk_0d;                  // 0x0d
} ComuSasoiRankRow;
typedef char ComuSasoiRankRow_sizeof[(sizeof(ComuSasoiRankRow) == 14) ? 1 : -1];

// Per-link resource gComuTable.copy0[link]: 9 levels of 10 ranks, then the closing prompt
typedef struct ComuSasoiRankBlock
{
    u8 unk_00[8];                // 0x00
    ComuSasoiRankRow rows[90];   // 0x08. (level - 1) * 10 + rank
    ComuSasoiPrompt closing;     // 0x4f4
} ComuSasoiRankBlock;

// Per-link resource gComuTable.copy1[link]: four prompts per level
typedef struct ComuSasoiLevelBlock
{
    u8 unk_00[8];                          // 0x00
    ComuSasoiPrompt levels[9][4];          // 0x08. [level - 1]
} ComuSasoiLevelBlock;

// An outing on a fixed date or special calendar condition.
typedef struct ComuFixedOuting
{
    u8 month;
    u8 day; // Condition number when month is 0xff.
    u8 argument;
} ComuFixedOuting;

// An outing available for random selection between two inclusive dates.
typedef struct ComuRandomOuting
{
    u8 firstMonth;
    u8 firstDay;
    u8 lastMonth;
    u8 lastDay;
    u8 argument;
} ComuRandomOuting;

typedef struct ComuOutingAgenda
{
    const ComuFixedOuting* fixedA;
    s32 fixedACount;
    const ComuFixedOuting* fixedB;
    s32 fixedBCount;
    const ComuRandomOuting* randomA;
    s32 randomACount;
    const ComuRandomOuting* randomB;
    s32 randomBCount;
} ComuOutingAgenda;

typedef char ComuFixedOuting_sizeof[(sizeof(ComuFixedOuting) == 3) ? 1 : -1];
typedef char ComuRandomOuting_sizeof[(sizeof(ComuRandomOuting) == 5) ? 1 : -1];
typedef char ComuOutingAgenda_sizeof[(sizeof(ComuOutingAgenda) == 0x20) ? 1 : -1];

const ComuOutingAgenda* FUN_003bdd40(void);
u32 FUN_003bf200(s32 month, s32 day, s32 targetMonth, s32 targetDay);
u32 FUN_003bf270(s32 month, s32 day, s32 startMonth, s32 startDay, s32 endMonth, s32 endDay);
u32 FUN_003bea20(s32 promptIndex, const ComuSasoiCandidate* entry);

#endif

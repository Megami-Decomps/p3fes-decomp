#ifndef MT_EVT_CUSTOM_EVENT_H
#define MT_EVT_CUSTOM_EVENT_H

#include "type.h"
#include "Event/mt_evtNode.h"
#include "Event/mt_evtMessage.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "comuSasoiData.h"
#include "GameIds/socialLinkIds.h"





typedef struct HCdvd HCdvd;

// Work blocks of the custom-event tasks, recovered from their destroy callbacks
// (cdvd handle, message window and the freed allocation size); other fields unknown.
typedef struct EvtCustomWork9BE0
{
    u8 pad_0000[0xc];
    HCdvd* cdvd;                 // 0xc
    EvtMessageWindow window;     // 0x10
    u8 pad_0030[0xc];
} EvtCustomWork9BE0;

// Parameter-up event (evtCustomEventUpdateParamUdTask): rolls the amount, applies it and shows the old and new level.
typedef struct EvtCustomWorkA560
{
    s32 phase;                   // 0x00
    u32* config;                 // 0x04: event pointer; config[1] & EVT_FLAG_PLAY_MODE gates stat writes (see EvtParamUdPayload)
    struct EvtChildNode* command; // 0x08
    HCdvd* cdvd;                 // 0x0c
    EvtMessageWindow window;     // 0x10
    BmdHeader* messageData;           // 0x30
    s32 stat;                    // 0x34: payload stat, 0 academics .. 7
    s32 mode;                    // 0x38: payload mode
    s32 roll;                    // 0x3c: amount chosen from the payload by the roll
    s32 amount;                  // 0x40
    s32 levelBefore;             // 0x44
    s32 levelAfter;              // 0x48
    u16 resourceId;              // 0x4c
    u8 pad_4e[2];                // 0x4e
    const char* statName;        // 0x50
    const char* levelBeforeName; // 0x54
    const char* levelAfterName;  // 0x58
} EvtCustomWorkA560;
typedef char EvtCustomWorkA560SizeCheck[(sizeof(EvtCustomWorkA560) == 0x5c) ? 1 : -1];

typedef struct EvtCustomWorkA840
{
    u8 pad_0000[0xc];
    HCdvd* cdvd;                 // 0xc
    EvtMessageWindow window;     // 0x10
    u8 pad_0030[0x8];
} EvtCustomWorkA840;

// Two-timing event (evtCustomEventUpdateUwakiHakkakuTask): walks the social links the hero can be caught with, one model and
// message set per link.
typedef struct EvtCustomWorkC090
{
    s32 phase;                   // 0x00
    u32* config;                 // 0x04: config[1] bit 3 = the picks come from the global table
    struct EvtChildNode* command; // 0x08
    HCdvd* cdvd;                 // 0x0c
    EvtMessageWindow window;     // 0x10
    BmdHeader* messageData;           // 0x30
    s32 index;                   // 0x34: next link to show
    s32 count;                   // 0x38
    s32 links[6];                // 0x3c
    s32 secondLink;              // 0x54
    s32 daysSinceApr5;           // 0x58
    s32 link;                    // 0x5c: link being shown
    Model* model;                // 0x60: model stream of that link's character
    u16 npc;                     // 0x64: scene resource of the character
    u16 resourceId;              // 0x66
    struct KwlnTask* messageTask; // 0x68
} EvtCustomWorkC090;
typedef char EvtCustomWorkC090SizeCheck[(sizeof(EvtCustomWorkC090) == 0x6c) ? 1 : -1];

typedef struct EvtCustomGiveRecord EvtCustomGiveRecord;
struct EvtEventWork;
struct EvtChildNode;

typedef struct EvtCustomItemChoices
{
    u8 unused0000[0x14];                  // 0x0000. unused: filled whole by file-record, never read
    u16 ids[5];                        // 0x14
} EvtCustomItemChoices;

// Selects an item and displays its name before granting it.
typedef struct EvtCustomWorkC3E0
{
    s32 phase;                         // 0x00
    struct EvtEventWork* event;        // 0x04
    struct EvtChildNode* command;      // 0x08
    HCdvd* cdvd;                       // 0x0c
    EvtMessageWindow window;           // 0x10
    BmdHeader* messageData;                 // 0x30
    s32 slot;                          // 0x34
    u16 itemId;                        // 0x38
    s32 page;                          // 0x3c
    EvtCustomItemChoices* choices;     // 0x40
} EvtCustomWorkC3E0;
typedef char EvtCustomWorkC3E0SizeCheck[(sizeof(EvtCustomWorkC3E0) == 0x44) ? 1 : -1];

// Gift event (evtCustomEventUpdateAgeruPresentTask): the hero offers one of the gifts he carries to the active social link and
// the link's reaction depends on how many gift points the gift is worth.
typedef struct EvtCustomWorkCD60
{
    s32 phase;                   // 0x00
    struct EvtEventWork* event;  // 0x04
    struct EvtChildNode* command; // 0x08
    HCdvd* cdvd;                 // 0x0c
    EvtMessageWindow window;     // 0x10
    BmdHeader* messageData;           // 0x30
    s32 choice;                  // 0x34: menu result
    u8 pad_38[4];                // 0x38
    u16 items[4];                // 0x3c: gift item ids on offer
    s32 slots[4];                // 0x44: their positions in the 4 x 4 gift table
    s32 points;                  // 0x54: gift points of the chosen gift
    u8 pad_58[4];                // 0x58
    s32 link;                    // 0x5c: active social link
    s32 outcome;                 // 0x60: 0 none, 1..3 by the points
    s32 count;                   // 0x64: gifts on offer
    u16 resourceId;              // 0x68
    u8 pad_6a[2];                // 0x6a
} EvtCustomWorkCD60;
typedef char EvtCustomWorkCD60SizeCheck[(sizeof(EvtCustomWorkCD60) == 0x6c) ? 1 : -1];

typedef struct EvtCustomWorkCFB0
{
    u8 pad_0000[0xc];
    HCdvd* cdvd;                 // 0xc
    EvtMessageWindow window;     // 0x10
    u8 pad_0030[0x8];
} EvtCustomWorkCFB0;

typedef struct EvtCustomWorkD880
{
    u8 pad_0000[0xc];
    HCdvd* cdvd;                 // 0xc
    u8 pad_0010[0x10];
    EvtMessageWindow window;     // 0x20
} EvtCustomWorkD880;

typedef struct EvtCustomWorkDB00
{
    u8 pad_0000[0x10];
    HCdvd* cdvd;                 // 0x10
    EvtMessageWindow window;     // 0x14
    u8 pad_0034[0x4];
} EvtCustomWorkDB00;

typedef struct EvtCustomWorkDD30
{
    u8 pad_0000[0x10];
    HCdvd* cdvd;                 // 0x10
    EvtMessageWindow window;     // 0x14
} EvtCustomWorkDD30;

// Work for the custom-event persona announcement and its completion message.
typedef struct EvtCustomWorkE130
{
    s32 phase;                         // 0x00
    struct EvtEventWork* event;         // 0x04
    struct EvtChildNode* command;      // 0x08
    s32 socialLink;                    // 0x0c
    HCdvd* cdvd;                       // 0x10
    EvtMessageWindow window;           // 0x14
    s32 count;                         // 0x34
    s32 index;                         // 0x38
    u16* personas;                     // 0x3c
    s32 pending;                       // 0x40
} EvtCustomWorkE130;
typedef char EvtCustomWorkE130SizeCheck[(sizeof(EvtCustomWorkE130) == 0x44) ? 1 : -1];

// Work block of the message-box custom event (0x8dc bytes, created by evtCustomEventCreateHanDenwaTask): walks the social links the hero can
// be caught with and shows each one's invitation lines (evtCustomEventUpdateHanDenwaTask).
typedef struct EvtCustomWorkB830
{
    s32 phase;                   // 0x000
    u16 resourceId;              // 0x004
    u8 pad_0006[2];
    s32 linkCount;               // 0x008
    s32 linkIndex;               // 0x00c
    s32 links[SOCIAL_LINK_COUNT]; // 0x010
    s32 unused0088;                       // 0x0088. unused: written 0 by evtCustomEventUpdateHanDenwaTask phase 0, never read
    u8 pad_008c[0x800];           // 0x08c
    s16 activeLink;              // 0x88c
    u8 pad_088e[2];
    EvtPMCounter timer;          // 0x890: frame wait (count so far, limit)
    HCdvd* cdvd;                 // 0x898
    EvtMessageWindow window;     // 0x89c
    BmdHeader* messageData;           // 0x8bc
    s32 socialLink;              // 0x8c0
    u8 pad_08c4[4];
    s32 choice;                  // 0x8c8
    s32 skillCount;              // 0x8cc
    s32 skillIndex;              // 0x8d0
    u16* skills;                 // 0x8d4
    s32 pending;                 // 0x8d8: nonzero while fclDestroyMessage must run on teardown
} EvtCustomWorkB830;
typedef char EvtCustomWorkB830SizeCheck[(sizeof(EvtCustomWorkB830) == 0x8dc) ? 1 : -1];

// Work of the noon invitation task (evtCustomEventUpdateHiruSasoiTask, "CustomEvent HiruSasoi"): walks the candidate
// links, shows each one walking in along the event path with its invitation lines, takes the
// hero's answer and registers the accepted link event.
typedef struct EvtCustomWork9830
{
    s32 phase;                   // 0x00
    s32 index;                   // 0x04: candidate being shown
    u16 heroResourceId;          // 0x08: the hero's scene resource (from the command)
    u8 pad_000a[2];
    s32 followUp;                // 0x0c: 1 when the link offers its extra line
    ComuSasoiCandidate record;   // 0x10: copy of the candidate being shown
    struct EvtEventWork* event;  // 0x48
    struct EvtChildNode* command; // 0x4c
    struct ComuSasoiCandidates* candidates; // 0x50
    HCdvd* cdvd;                 // 0x54
    EvtMessageWindow window;     // 0x58
    BmdHeader* messageData;           // 0x78
    s32 answer;                  // 0x7c: 0 accept, 1 decline, 2 other
    s32 accepted;                // 0x80
    ComuSasoiRule* rule;         // 0x84
    EvtPMCounter timer;          // 0x88: frame wait (count so far, limit)
    f32 pathLength;              // 0x90: where the walk-in settles
    u16 resourceId;              // 0x94: the link's scene resource
    u8 pad_0096[2];
    struct Model* model;         // 0x98
} EvtCustomWork9830;
typedef char EvtCustomWork9830SizeCheck[(sizeof(EvtCustomWork9830) == 0x9c) ? 1 : -1];

// Work of the message-box custom-event tasks driven by evtCustomEventUpdateHavePeruTask and evtCustomEventUpdateLvupMesHavePeruTask.
typedef struct EvtCustomMessageTaskWork
{
    s32 phase;               // 0x00
    u32* config;             // 0x04: config[1] bit 3 = the event has no intro lines
    u8 pad_0008[4];            // 0x08
    s32 characterId;         // 0x0c: s16 character id in the low half
    HCdvd* textHandle;       // 0x10
    EvtMessageWindow window; // 0x14
    u32 row;                 // 0x34: the persona id datFindHeroPersonaForSocialLink returns
} EvtCustomMessageTaskWork;

// The item record a give task hands out; its item id is the halfword at 0x14.
struct EvtCustomGiveRecord
{
    u8 unused0000[0x14];                  // 0x0000. unused: filled whole by file-record, never read
    u16 itemId;  // 0x14
};

// Work of the custom-event item-give tasks: phase, the event config, the record being given, the archive and its message
// window. evtCustomEventUpdateHolyHogoTask keeps the page's item id in the word at 0x34, evtCustomEventUpdateBasho2SasoiTask
// the selection result: two work blocks of their own, with the same layout otherwise.
typedef struct EvtCustomHolyHogoWork
{
    s32 phase;               // 0x00
    u32* config;             // 0x04: config[1] bit 3 = the event has no intro lines
    EvtCustomGiveRecord* record; // 0x08: the record being given
    HCdvd* archive;          // 0x0c: archive request (H_Cdvd_Request)
    EvtMessageWindow window; // 0x10
    BmdHeader* messageData;  // 0x30: the archive's message file
    s16 itemId;              // 0x34: the page's item id
    u8 pad_36[2];
    s32 itemIndex;           // 0x38: item table index, -1 until chosen
} EvtCustomHolyHogoWork;

typedef struct EvtCustomBasho2SasoiWork
{
    s32 phase;               // 0x00
    u32* config;             // 0x04: config[1] bit 3 = the event has no intro lines
    EvtCustomGiveRecord* record; // 0x08: the record being given
    HCdvd* archive;          // 0x0c: archive request (H_Cdvd_Request)
    EvtMessageWindow window; // 0x10
    BmdHeader* messageData;  // 0x30: the archive's message file
    s32 choice;              // 0x34: the selection result
    s32 itemIndex;           // 0x38: item table index, -1 until chosen
} EvtCustomBasho2SasoiWork;

// Work of the custom-event message-box movie task (evtCustomEventUpdateGameOverTask): it loads the event
// archive and the message stream, fades the box in, waits for a button and fades out.
typedef struct EvtCustomMovieTaskWork
{
    s32 phase;               // 0x00
    u32* config;             // 0x04: config[1] bit 3 = the event has no intro lines
    u8 pad_0008[4];            // 0x08
    HCdvd* archive;          // 0x0c: archive request (H_Cdvd_Request)
    struct HSfdAsyncEntry* stream; // 0x10: async message stream request from hsfdAsyncRequest
    void* texture;           // 0x14: texture returned by hsfdAsyncTakeResult, drawn by evtCustomEventDrawGameOverChoices
    s32 fade;                // 0x18: 0..0xff, 8 per frame
    u32 toggle;              // 0x1c: flipped by confirm, selects the sound
    EvtMessageWindow window; // 0x20
} EvtCustomMovieTaskWork;

// One model slot record of the custom-event work (0xc bytes, five slots). The renderer
// in mdlManager.c walks the same table and dereferences model->0xd8 / model->0xdc.
typedef struct EvtModelSlot
{
    u8 flags;        // 0x00: bit 0 = slot has been started
    u8 pad_0001[3];    // 0x01
    s32 model;       // 0x04: model handle
    u8 pad_0008[4];    // 0x08
} EvtModelSlot;

// Partial custom-event work layout with the model slot table (evtCustomEventAttachModel).
typedef struct EvtCustomModelWork
{
    u8 pad_0000[0x3b4];
    EvtModelSlot slots[5];    // 0x3b4
} EvtCustomModelWork;

// Work of the custom-event setup task (evtCustomEventUpdateCardEffectTask): it spawns the message task.
typedef struct EvtCustomSetupTaskWork
{
    s32 phase;                     // 0x00
    u32* config;                   // 0x04
    MtEvtCustomEntry* entry;       // 0x08: the entry being started
    KwlnTask* messageTask;         // 0x0c
} EvtCustomSetupTaskWork;

// Work of the custom-event dialog task (evtCustomEventUpdateHidukeMessageTask).
typedef struct EvtCustomDialogTaskWork
{
    s32 phase;               // 0x00
    EvtEventWork* event;     // 0x04
    u8 pad_0008[4];            // 0x08
    HCdvd* textHandle;       // 0x0c
    EvtMessageWindow window; // 0x10
    BmdHeader* messageData;  // 0x30
    s32 dialogId;            // 0x34
    u8 pad_0038[4];            // 0x38
} EvtCustomDialogTaskWork;

// Closes the message window (mt_evtMessage.c).
u32 evtIsDebugKeysEnabled(void);
void evtCustomEventReleaseRes(void);
s32 evtCustomEventResId(s32 object);

KwlnTask* evtCustomEventCreateHanDenwaTask(KwlnTask* parent, u16 resourceId);

/* EvtCustomBasho2SasoiWork.phase. */
enum EvtBasho2Phase {
    EVT_BASHO2_SHOW_INTRO = 2,
    EVT_BASHO2_WAIT_INTRO = 3,
    EVT_BASHO2_ASK = 4,
    EVT_BASHO2_WAIT_CHOICE = 5,
    EVT_BASHO2_SET_MODE_REPLY = 6,
    EVT_BASHO2_WAIT_REPLY = 7,
    EVT_BASHO2_STOP = 8,
};

/* EvtCustomMovieTaskWork.phase. */
enum EvtGameOverPhase {
    EVT_GAME_OVER_TAKE_TEXTURE = 2,
    EVT_GAME_OVER_FADE_IN = 3,
    EVT_GAME_OVER_INPUT = 4,
    EVT_GAME_OVER_FADE_OUT_SET_CHOICE = 5,
    EVT_GAME_OVER_ASK_MESSAGE = 6, // Provisional name: The BMD question and return-value path may never replace the texture/UI route.
    EVT_GAME_OVER_READ_MESSAGE_CHOICE = 7, // Provisional name: The BMD question and return-value path may never replace the texture/UI route.
    EVT_GAME_OVER_STOP = 8,
};

/* Gift point tiers: the middle and high tiers select different messages and jumps. */
enum EvtGiftOutcome {
    EVT_GIFT_OUTCOME_MIDDLE = 2,
    EVT_GIFT_OUTCOME_HIGH = 3,
};

/* EvtCustomWorkCD60.phase. */
enum EvtGiftPhase {
    EVT_GIFT_ASK_GIVE = 2,
    EVT_GIFT_CHECK_GIVE = 3,
    EVT_GIFT_ASK_CATEGORY = 4,
    EVT_GIFT_WAIT_CATEGORY = 5,
    EVT_GIFT_LIST_ITEMS = 6,
    EVT_GIFT_CHECK_ITEM = 7,
    EVT_GIFT_NO_ITEMS = 8,
    EVT_GIFT_WAIT_NO_ITEMS = 9,
    EVT_GIFT_SHOW_REACTION = 10,
    EVT_GIFT_WAIT_REACTION = 11,
    EVT_GIFT_JUMP_STOP = 12,
};

/* EvtCustomWorkB830.phase. */
enum EvtHanDenwaPhase {
    EVT_HAN_DENWA_ADVANCE = 2, // Provisional name: It is unclear whether the jump into the next call is intentional pacing or just an empty transition.
    EVT_HAN_DENWA_START_CALL = 3,
    EVT_HAN_DENWA_ASK_AVAILABLE = 4,
    EVT_HAN_DENWA_CHECK_AVAILABLE = 5,
    EVT_HAN_DENWA_BUSY = 6,
    EVT_HAN_DENWA_WAIT_BUSY = 7,
    EVT_HAN_DENWA_OFFER = 8,
    EVT_HAN_DENWA_CHECK_OFFER = 9,
    EVT_HAN_DENWA_OFFER_WITH_PERSONA = 10,
    EVT_HAN_DENWA_ASK_WITH_PERSONA = 11,
    EVT_HAN_DENWA_CHECK_CONFLICT = 12,
    EVT_HAN_DENWA_DECLINE = 13,
    EVT_HAN_DENWA_WAIT_DECLINE = 14,
    EVT_HAN_DENWA_SHOW_LINK = 15,
    EVT_HAN_DENWA_LIST_PERSONAS = 16,
    EVT_HAN_DENWA_ASK_LIST_PERSONAS = 17, // Provisional name: No live transition to the optional persona-list question or its answer check.
    EVT_HAN_DENWA_CHECK_LIST_PERSONAS = 18, // Provisional name: No live transition to the optional persona-list question or its answer check.
    EVT_HAN_DENWA_SHOW_PERSONA = 19,
    EVT_HAN_DENWA_WAIT_PERSONA = 20,
    EVT_HAN_DENWA_END_PERSONAS = 21, // Provisional name: The end-of-list request uses row 8; the displayed text and continuation for this loop are unconfirmed.
    EVT_HAN_DENWA_WAIT_PERSONAS_END = 22, // Provisional name: The end-of-list request uses row 8; the displayed text and continuation for this loop are unconfirmed.
    EVT_HAN_DENWA_ASK_REPLACE = 23,
    EVT_HAN_DENWA_CHECK_REPLACE = 24,
    EVT_HAN_DENWA_SHOW_ORIGINAL_LINK = 25,
    EVT_HAN_DENWA_SHOW_ORIGINAL_PERSONA = 26,
    EVT_HAN_DENWA_WAIT_ORIGINAL_PERSONA = 27,
    EVT_HAN_DENWA_LIST_ORIGINAL_PERSONAS = 28,
    EVT_HAN_DENWA_END_ORIGINAL_PERSONAS = 29, // Provisional name: The end-of-list request uses row 8; the displayed text and continuation for this loop are unconfirmed.
    EVT_HAN_DENWA_WAIT_ORIGINAL_END = 30, // Provisional name: The end-of-list request uses row 8; the displayed text and continuation for this loop are unconfirmed.
    EVT_HAN_DENWA_COMMIT_INVITATION = 31,
    EVT_HAN_DENWA_WAIT_CONFIRMATION = 32,
    EVT_HAN_DENWA_STOP = 33,
};

/* EvtCustomDialogTaskWork.phase. */
enum EvtHidukePhase {
    EVT_HIDUKE_SHOW = 2,
    EVT_HIDUKE_WAIT = 3,
    EVT_HIDUKE_STOP = 4,
};

/* Message set passed to evtCustomEventHiruSasoiMessageIndex, not the answer itself. */
enum EvtHiruMessageSet {
    EVT_HIRU_SET_ANSWER_1 = 2, // Provisional name: The alternative phases have no proven entry and the retail BMD is shorter than the hard-coded guard.
    EVT_HIRU_SET_ANSWER_2 = 3, // Provisional name: The alternative phases have no proven entry and the retail BMD is shorter than the hard-coded guard.
};

/* EvtCustomWork9830.phase. */
enum EvtHiruPhase {
    EVT_HIRU_OPEN_WINDOW = 2,
    EVT_HIRU_NEXT_CANDIDATE = 3,
    EVT_HIRU_SELECT_APPROACH = 4,
    EVT_HIRU_START_NPC_PATH = 5,
    EVT_HIRU_WAIT_PATH_PAUSE = 6,
    EVT_HIRU_NPC_INTRO = 7,
    EVT_HIRU_NPC_WAIT_ANSWER = 8,
    EVT_HIRU_NPC_REPLY = 9,
    EVT_HIRU_WAIT_RULE_REPLY = 10,
    EVT_HIRU_ALT_NPC_INVITE = 11, // Provisional name: The alternate NPC/hero sequence has no proven entry or matching alternative dialogue layout.
    EVT_HIRU_ALT_NPC_WAIT_INVITE = 12, // Provisional name: The alternate NPC/hero sequence has no proven entry or matching alternative dialogue layout.
    EVT_HIRU_ALT_NPC_ASK = 13, // Provisional name: The alternate NPC/hero sequence has no proven entry or matching alternative dialogue layout.
    EVT_HIRU_ALT_NPC_WAIT_ANSWER = 14, // Provisional name: The alternate NPC/hero sequence has no proven entry or matching alternative dialogue layout.
    EVT_HIRU_ALT_NPC_REPLY = 15, // Provisional name: The alternate NPC/hero sequence has no proven entry or matching alternative dialogue layout.
    EVT_HIRU_ALT_NPC_WAIT_REPLY = 16, // Provisional name: The alternate NPC/hero sequence has no proven entry or matching alternative dialogue layout.
    EVT_HIRU_ALT_NPC_FOLLOW_UP = 17, // Provisional name: The alternate NPC/hero sequence has no proven entry or matching alternative dialogue layout.
    EVT_HIRU_ALT_NPC_WAIT_FOLLOW_UP = 18, // Provisional name: The alternate NPC/hero sequence has no proven entry or matching alternative dialogue layout.
    EVT_HIRU_RESUME_PATH = 19,
    EVT_HIRU_WAIT_PATH_END = 20,
    EVT_HIRU_REMOVE_NPC = 21,
    EVT_HIRU_HERO_ALERT = 22,
    EVT_HIRU_WAIT_HERO_ALERT = 23,
    EVT_HIRU_HERO_INTRO = 24,
    EVT_HIRU_HERO_WAIT_ANSWER = 25,
    EVT_HIRU_HERO_REPLY = 26,
    EVT_HIRU_ALT_HERO_ADVANCE = 27, // Provisional name: The alternate NPC/hero sequence has no proven entry or matching alternative dialogue layout.
    EVT_HIRU_ALT_HERO_ALERT = 28, // Provisional name: The alternate NPC/hero sequence has no proven entry or matching alternative dialogue layout.
    EVT_HIRU_ALT_HERO_PREAMBLE = 29, // Provisional name: The alternate NPC/hero sequence has no proven entry or matching alternative dialogue layout.
    EVT_HIRU_ALT_HERO_WAIT_PREAMBLE = 30, // Provisional name: The alternate NPC/hero sequence has no proven entry or matching alternative dialogue layout.
    EVT_HIRU_ALT_HERO_INVITE = 31, // Provisional name: The alternate NPC/hero sequence has no proven entry or matching alternative dialogue layout.
    EVT_HIRU_ALT_HERO_WAIT_INVITE = 32, // Provisional name: The alternate NPC/hero sequence has no proven entry or matching alternative dialogue layout.
    EVT_HIRU_ALT_HERO_ASK = 33, // Provisional name: The alternate NPC/hero sequence has no proven entry or matching alternative dialogue layout.
    EVT_HIRU_ALT_HERO_WAIT_ANSWER = 34, // Provisional name: The alternate NPC/hero sequence has no proven entry or matching alternative dialogue layout.
    EVT_HIRU_ALT_HERO_REPLY = 35, // Provisional name: The alternate NPC/hero sequence has no proven entry or matching alternative dialogue layout.
    EVT_HIRU_ALT_HERO_WAIT_REPLY = 36, // Provisional name: The alternate NPC/hero sequence has no proven entry or matching alternative dialogue layout.
    EVT_HIRU_ALT_HERO_FOLLOW_UP = 37, // Provisional name: The alternate NPC/hero sequence has no proven entry or matching alternative dialogue layout.
    EVT_HIRU_ALT_HERO_WAIT_FOLLOW_UP = 38, // Provisional name: The alternate NPC/hero sequence has no proven entry or matching alternative dialogue layout.
    EVT_HIRU_ALT_HERO_NEXT = 39, // Provisional name: The alternate NPC/hero sequence has no proven entry or matching alternative dialogue layout.
    EVT_HIRU_STORE_PENDING = 40,
    EVT_HIRU_STOP = 41,
};

/* EvtCustomHolyHogoWork.phase. */
enum EvtHolyHogoPhase {
    EVT_HOLY_HOGO_SHOW_NOTICE = 2,
    EVT_HOLY_HOGO_WAIT_NOTICE = 3,
    EVT_HOLY_HOGO_SHOW_TEXT = 4,
    EVT_HOLY_HOGO_WAIT_TEXT = 5,
    EVT_HOLY_HOGO_STOP = 6,
};

/* EvtCustomMessageTaskWork.phase. */
enum EvtLinkMessagePhase {
    EVT_LINK_MESSAGE_SHOW = 2,
    EVT_LINK_MESSAGE_WAIT = 3,
    EVT_LINK_MESSAGE_STOP = 4,
};

/* EvtCustomWorkA560.phase. */
enum EvtParamUdPhase {
    EVT_PARAM_UD_SHOW_CHANGE = 2,
    EVT_PARAM_UD_WAIT_CHANGE = 3,
    EVT_PARAM_UD_CHECK_LEVEL = 4,
    EVT_PARAM_UD_WAIT_LEVEL = 5,
    EVT_PARAM_UD_SHOW_STAT_MESSAGE = 6, // Provisional name: The additional stat-specific text branch lacks a confirmed entry and matching message.
    EVT_PARAM_UD_WAIT_STAT_MESSAGE = 7, // Provisional name: The additional stat-specific text branch lacks a confirmed entry and matching message.
    EVT_PARAM_UD_STOP = 8,
};

/* EvtCustomWorkE130.phase. */
enum EvtPerukoePhase {
    EVT_PERUKOE_SHOW_PERSONA = 2,
    EVT_PERUKOE_WAIT_PERSONA = 3,
    EVT_PERUKOE_SHOW_END = 4, // Provisional name: The capped and uncapped end messages have not been independently tied to the displayed template.
    EVT_PERUKOE_WAIT_END = 5, // Provisional name: The capped and uncapped end messages have not been independently tied to the displayed template.
    EVT_PERUKOE_STOP = 6,
};

/* EvtCustomWorkC3E0.phase. */
enum EvtReceiveGiftPhase {
    EVT_RECEIVE_GIFT_OPEN_WINDOW = 2,
    EVT_RECEIVE_GIFT_SHOW_ITEM = 3,
    EVT_RECEIVE_GIFT_WAIT_GIVE_ITEM = 4,
    EVT_RECEIVE_GIFT_FINISH = 5,
};

/* EvtCustomWorkC090.phase. */
enum EvtUwakiPhase {
    EVT_UWAKI_NEXT_LINK = 2,
    EVT_UWAKI_START_NPC_PATH = 3,
    EVT_UWAKI_WAIT_NPC = 4,
    EVT_UWAKI_SHOW_INTRO = 5, // Provisional name: The file string does not prove the live UWAKI dialogue, response or reverse condition.
    EVT_UWAKI_WAIT_INTRO = 6, // Provisional name: The file string does not prove the live UWAKI dialogue, response or reverse condition.
    EVT_UWAKI_ASK_RESPONSE = 7, // Provisional name: The file string does not prove the live UWAKI dialogue, response or reverse condition.
    EVT_UWAKI_WAIT_RESPONSE = 8, // Provisional name: The file string does not prove the live UWAKI dialogue, response or reverse condition.
    EVT_UWAKI_SHOW_REPLY = 9, // Provisional name: The file string does not prove the live UWAKI dialogue, response or reverse condition.
    EVT_UWAKI_CHECK_REVERSE = 10, // Provisional name: The file string does not prove the live UWAKI dialogue, response or reverse condition.
    EVT_UWAKI_START_REVERSE = 11,
    EVT_UWAKI_WAIT_REVERSE = 12,
    EVT_UWAKI_START_RETURN = 13,
    EVT_UWAKI_WAIT_RETURN = 14,
    EVT_UWAKI_STOP = 15,
};

#endif // MT_EVT_CUSTOM_EVENT_H

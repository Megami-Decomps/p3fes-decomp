#ifndef MT_EVTMESSAGE_H
#define MT_EVTMESSAGE_H

#include "type.h"
#include "rw/rwplcore.h"
#include "Event/mt_evtPMFileReader.h"

struct KwlnTask;
struct HCdvd;
typedef struct BmdHeader BmdHeader;
struct HSfdAsyncEntry;
struct RwTexture;

// The event number is passed as a word and narrowed when saved in message work.
struct KwlnTask* evtCardEffectCreateTask(struct KwlnTask* parent, s32 eventNo, s32 kind, u16 actorId);

// Message window of the event runtime (0x20 bytes; the event work embeds one at +0x82c).
typedef struct EvtMessageWindow
{
    s32 opened;                // 0x00: nonzero while a message stream is open
    s32 type;                  // 0x04: stream type given at open (0, 1 or 2)
    s32 handle;                // 0x08: stream handle returned by FUN_003a2d80
    s32 requestState;          // 0x0c: request step 0..5 (evtMessageWindowRequest sets 1, evtMessageWindowUpdate steps it)
    s32 pendingArgs[3];        // 0x10: [0] message index, [1] choice menu index (< 0: none), [2] cut-flag slot that receives the answer
    s32 result;                // 0x1c: -1 until a selection is made
} EvtMessageWindow;

// Open a message window on a BMD image (the message stream is itfMesMngInitialize's); the type selects the window kind.
s32 evtMessageWindowOpenType0(EvtMessageWindow* window, BmdHeader* bmd);
s32 evtMessageWindowOpenType1(EvtMessageWindow* window, BmdHeader* bmd);
s32 evtMessageWindowOpenType2(EvtMessageWindow* window, BmdHeader* bmd);

u32 evtMessageWindowIsOpen(EvtMessageWindow* window);
s32 evtMessageWindowRecordCount(EvtMessageWindow* window);
u32 evtMessageWindowGetRecordKind(EvtMessageWindow* window, u32 arg);
void evtMessageWindowSetTextArg(EvtMessageWindow* window, s32 slot, const void* text);
void evtMessageWindowSetNumberArg(EvtMessageWindow* window, s32 slot, s32 value);
void evtMessageWindowUpdate(EvtMessageWindow* window);

struct Model;
struct ResrcModelChar;

// 16 bytes. Animation speed and enable state of one scene character, saved by evtMessageSaveSceneModelStates for the message box.
typedef struct EvtMessageResState
{
    f32 animSpeed;                 // 0x00
    struct Model* mdl;             // 0x04
    s32 enabled;                   // 0x08
    struct ResrcModelChar* res;    // 0x0c
} EvtMessageResState;

typedef struct EvtMessageCard
{
    s32 phase;          // 0x00
    u8 pad_0004[4];
    s32 alpha;          // 0x08. Fade value of the card, 0..255; the scene effect gets half of it
    s32 slide;          // 0x0c
    u8 pad_0010[4];
    f32 angle;          // 0x14
    f32 depth;          // 0x18
    RwRGBA tint;        // 0x1c
    s32 pad_0020;         // 0x20
    s32 shown;          // 0x24
    s32 splitAngle;     // 0x28
    u32 dialogPhase;    // 0x2c: state of the acknowledgement windows (evtMessageUpdateCardDialog)
    f32 flipAngle[1];   // 0x30. Angle of the card turn, advanced by evtMessageDrawCardFlip
    s32 flipFrame[1];   // 0x34. Frames into the card turn, 0 when idle
    u8 pad_0038[4];       // 0x38
    s32 flag3c;         // 0x3c
    EvtPMCounter timer; // 0x40: frame counter of the card steps
    u8 pad_0048[4];       // 0x48
} EvtMessageCard;
typedef char EvtMessageCardSizeCheck[(sizeof(EvtMessageCard) == 0x4c) ? 1 : -1];

// Message work owned by the message task (0xfc bytes, created by evtCardEffectCreateTask and
// freed by the destroy callback evtCardEffectDestroyTask). It holds the two message windows.
typedef struct EvtMessageWork
{
    s32 phase;                // 0x00
    s16 eventNo;              // 0x04: event number, also used as a message index
    u8 pad_0006[2];             // 0x06
    u32 kind;                 // 0x08. Card effect kind, 0..3
    u16 actorId;              // 0x0c. Scene actor the effect attaches to
    u8 pad_000e[2];             // 0x0e
    struct HCdvd* handle10;   // 0x10
    struct HCdvd* textureArchives[2]; // 0x14
    EvtMessageWindow windowA; // 0x1c
    EvtMessageWindow windowB; // 0x3c
    BmdHeader* data5c;        // 0x5c
    struct HSfdAsyncEntry* textureRequests[2]; // 0x60
    struct RwTexture* textures[2];             // 0x68
    s32 loadCount;            // 0x70
    void* effectFiles[7];     // 0x74: the .EPL effect files loaded for the running message box
    struct KwlnTask* task90; // 0x90: task that drives the message box
    EvtMessageCard card;      // 0x94
    s16 cueId;                // 0xe0. Sound cue restarted when the effect ends, -1 stops the BGM
    u8 pad_00e2[2];             // 0xe2
    s32 sceneResourceCount;  // 0xe4
    EvtMessageResState* resStates; // 0xe8: one entry per scene character resource (sceneResourceCount)
    u16 resIds[7];            // 0xec: scene resources released on destroy
    u8 pad_00fa[2];             // 0xfa
} EvtMessageWork;

void evtMessageSaveSceneModelStates(EvtMessageWork* work);
void evtMessageDrawCardFlip(EvtMessageWork* work, f32* angle, s32 frame, u32* texture);
void evtMessageAttachSceneEffect(EvtMessageWork *work, s32 slot, u16 actorId);
typedef char EvtMessageWorkSizeCheck[(sizeof(EvtMessageWork) == 0xfc) ? 1 : -1];

// Inline form of evtMessageWindowIsOpen (0x39eee0). Retail evidence: the window
// helpers below it expand the test in place (lw/sltu, no jal), while the out-of-line
// copy at 0x39eee0 is called from other units.
static inline u8 evtMessageWindowOpenTest(const EvtMessageWindow* window)
{
    return window->opened != 0;
}
void evtMessageWindowRequest(EvtMessageWindow* window, s32 messageIndex, s32 choiceIndex, s32 resultSlot);
s32 evtMessageWindowIsDone(EvtMessageWindow* window);
s32 evtMessageWindowGetResult(EvtMessageWindow* window);
// Hides the parts of the open window's message handle selected by the mask (itfMesMngSetChoiceHiddenMask); the retail HiruSasoi task passes 4.
void evtMessageWindowSetHiddenMask(EvtMessageWindow* window, u32 hiddenMask);
void evtMessageWindowClose(EvtMessageWindow* window);
void evtMessageWindowReset(EvtMessageWindow* window);
void evtMessageWindowResetTyped(EvtMessageWindow* window);

void evtMessageWindowSetLinkLevelArg(EvtMessageWindow* window, u32 slot, s32 socialLink);

/* Kinds passed from the card editor to evtCardEffectCreateTask. */
enum EvtCardEffectKind {
    EVT_CARD_KIND_REVERSE = 2,
    EVT_CARD_KIND_HAMETU = 3,
};

/* Effect record slots for evtMessageCreateCardSceneEffect, in card scene order. */
enum EvtCardFxSlot {
    EVT_CARD_FX_CMY01_02_SECOND = 2,
    EVT_CARD_FX_CMY04_06 = 3,
    EVT_CARD_FX_FLASH = 5,
    EVT_CARD_FX_CMY06_01 = 6,
};

/* EvtMessageCard.phase. */
enum EvtCardPhase {
    EVT_CARD_PHASE_LOAD_BACK_TEXTURE = 2,
    EVT_CARD_PHASE_REQUEST_ARCANA = 3,
    EVT_CARD_PHASE_LOAD_ARCANA_TEXTURE = 4,
    EVT_CARD_PHASE_WAIT_TEXTURES = 5,
    EVT_CARD_PHASE_OPEN_INTRO = 6,
    EVT_CARD_PHASE_ADVANCE_TO_FLASH = 7, // Provisional name: The delay chain before flash is not known to run for any specific card kind.
    EVT_CARD_PHASE_DELAY_BEFORE_FLASH = 8, // Provisional name: The delay chain before flash is not known to run for any specific card kind.
    EVT_CARD_PHASE_ADVANCE_AFTER_DELAY = 9, // Provisional name: The delay chain before flash is not known to run for any specific card kind.
    EVT_CARD_PHASE_FLASH = 10,
    EVT_CARD_PHASE_SLIDE_IN = 11,
    EVT_CARD_PHASE_START_REVEAL = 12,
    EVT_CARD_PHASE_SET_INITIAL_ANGLE = 13,
    EVT_CARD_PHASE_FADE_IN = 14,
    EVT_CARD_PHASE_TURN_TO_90 = 15,
    EVT_CARD_PHASE_TURN_TO_180 = 16,
    EVT_CARD_PHASE_WAIT_TURN = 17,
    EVT_CARD_PHASE_CARD_DIALOG = 19,
    EVT_CARD_PHASE_SELECT_OUTCOME = 20,
    EVT_CARD_PHASE_REVERSE_TINT = 21,
    EVT_CARD_PHASE_DEPTH_ONLY = 22, // Provisional name: Depth operations are visible; no independent entry or reason for this separate phase is established.
    EVT_CARD_PHASE_START_BREAK = 23,
    EVT_CARD_PHASE_SPLIT = 24,
    EVT_CARD_PHASE_FADE_BROKEN = 25,
    EVT_CARD_PHASE_START_FADE_OUT = 26,
    EVT_CARD_PHASE_FADE_OUT = 27,
    EVT_CARD_PHASE_ATTACH_ACTOR_FX = 28,
    EVT_CARD_PHASE_WAIT_ACTOR_FX = 29,
    EVT_CARD_PHASE_ADVANCE_TO_SLIDE_OUT = 30, // Provisional name: The branch advances toward slide-out but a visible or required frame delay is unproven.
    EVT_CARD_PHASE_SLIDE_OUT = 31,
    EVT_CARD_PHASE_SHOW_RESULT = 32,
    EVT_CARD_PHASE_WAIT_RESULT = 33,
    EVT_CARD_PHASE_START_END_DELAY = 34,
    EVT_CARD_PHASE_RESTORE_AUDIO_STOP = 35,
};

/* EvtMessageWindow.requestState. */
enum EvtMessageRequestState {
    EVT_MESSAGE_REQUEST_WAIT_MESSAGE = 2,
    EVT_MESSAGE_REQUEST_REQUEST_CHOICE = 3,
    EVT_MESSAGE_REQUEST_WAIT_CHOICE = 4,
    EVT_MESSAGE_REQUEST_FINISH = 5,
};

/* EvtMessageWork.phase. */
enum EvtCardTaskPhase {
    EVT_CARD_TASK_CREATE_CARD_TASK = 2,
    EVT_CARD_TASK_WAIT_CARD_TASK = 3,
    EVT_CARD_TASK_STOP = 4,
};

#endif

#ifndef SFL_RESULT_H
#define SFL_RESULT_H

#include "Main/Battle/Cmd/gc_pose.h"
#include "Main/g_data.h"
#include "Utils.h"
#include "rw/rtquat.h"
#include "rw/rwplcore.h"

/*
 * Layout of the 0x600-byte panel embedded in each result entry
 * (initialized by sflDataInitPanel / sflDataSetupLayoutPanel).
 */
typedef struct SflResultPanel
{
    u32 flags;                  // 0x000
    u32 type;                   // 0x004
    u32 pad_0x08[2];            // 0x008
    RtQuat rotation;            // 0x010
    RwV3d position;             // 0x020
    RwV3d scale;                // 0x02c
    void *model;                // 0x038
    f32 elapsed;                // 0x03c
    u8 color[4];                // 0x040
    u8 pad_0x44[0x10];         // 0x044
    u16 pad_54;                // 0x054. Two-byte gap: no function reads or writes it
    u8 pad_0x56[0x5aa];        // 0x056
} SflResultPanel;

typedef char SflResultPanel_size_must_be_0x600[
    sizeof(SflResultPanel) == 0x600 ? 1 : -1];

typedef struct SflResultCardData
{
    u16 id;                     // 0x04
    u16 pad_0x06;               // 0x06
    u32 pad_0x08;               // 0x08
} SflResultCardData;

typedef struct SflResultBlankData
{
    u32 majorId;                // 0x04
    u32 minorId;                // 0x08
} SflResultBlankData;

typedef union SflResultEntryPayload /* tagged: type */
{
    SflResultCardData card;
    SflResultBlankData blank;
} SflResultEntryPayload;

typedef struct SflResultEntryHeader
{
    u32 type;                   // 0x00
    SflResultEntryPayload data; // 0x04
} SflResultEntryHeader;

typedef char SflResultEntryHeader_size_must_be_0x0c[
    sizeof(SflResultEntryHeader) == 0x0c ? 1 : -1];

/*
 * Layout recovered from sfl_result.c (stride 0x670).
 */
typedef struct SflResultEntry
{
    SflResultEntryHeader header;       // 0x000
    SflResultPanel panel;              // 0x00c
    GcPosePositionController pose;     // 0x60c
} SflResultEntry;

typedef char SflResultEntry_size_must_be_0x670[
    sizeof(SflResultEntry) == 0x670 ? 1 : -1];

typedef struct SflResultStatPair
{
    u32 stat;                   // 0x00
    s32 amount;                 // 0x04
} SflResultStatPair;

/*
 * Layout recovered from sfl_result.c and br_root.c (work + 0x1fd60..0x23280).
 */
typedef struct SflResultWork
{
    u32 flags;                          // 0x0000
    u32 state;                          // 0x0004
    u32 mode;                           // 0x0008
    u32 pad_0c;                       // 0x000c
    u32 unused10; // 0x10. Only brRewardStart stores 0, nothing reads it
    u32 pad_14;                       // 0x0014
    u32 expPercent;                     // 0x0018. Experience percentage of the battle reward: 100, times a Minor Arcana card's amount / 100
    u32 nonPersonaIndices[8];           // 0x001c
    u32 personaIndices[8];              // 0x003c
    SflResultEntry entries[8];          // 0x005c
    s32 entryCount;                     // 0x33dc
    u16 dismissedIds[8];                // 0x33e0. Personas the hero gives up from the full stock (removed from it by the caller)
    u16 obtainedIds[8];                 // 0x33f0. Incoming personas the hero keeps (copied to the battle result)
    s32 dismissedCount;                 // 0x3400
    s32 obtainedCount;                  // 0x3404
    s32 nonPersonaCursor;               // 0x3408
    s32 personaCursor;                  // 0x340c
    s32 dismissedCursor;                // 0x3410. Index into dismissedIds while the messages run
    s32 obtainedCursor;                 // 0x3414. Index into obtainedIds while the messages run
    s32 nonPersonaCount;                // 0x3418
    s32 personaCount;                   // 0x341c
    DatEquipment rewardEquipment[8];    // 0x3420. Equipment records granted by the reward script
    s32 rewardEquipmentCount;           // 0x34c0
    struct ScrData *script;             // 0x34c4
    u32 fade1Dir;                       // 0x34c8
    s32 fade1Alpha;                     // 0x34cc
    s32 fade1Timer;                     // 0x34d0
    u32 fade2Dir;                       // 0x34d4
    s32 fade2Alpha;                     // 0x34d8
    s32 fade2Timer;                     // 0x34dc
    void *activeEffect;                 // 0x34e0
    u32 subState;                       // 0x34e4
    SflResultStatPair statPairs[5];     // 0x34e8
    s32 statPairCursor;                 // 0x3510
    s32 statPairCount;                  // 0x3514
    u8 pad_0x3518[8];                   // 0x3518
} SflResultWork;

typedef char SflResultWork_size_must_be_0x3520[
    sizeof(SflResultWork) == 0x3520 ? 1 : -1];

/* The reward panel work of the battle result: sfl_result.c installs it, br_root and br_friend read its flags */
extern SflResultWork* gBrReward; // 007ce2e0

/* Panel and pose helpers the result screens call (retail gc_model, sfl_data, gc_pose). */
void sflDataSetupLayoutPanel(void* panel);
void sflDataSetupFramePanel(void* panel);
void pscModelSetSuitSpriteId(void* panel, u32 majorId, u32 minorId);
void func_0024fd80(void* pose);
void brRewardAdvanceState(void);
u32 gcResHasPendingRequests(void);
u32 sflCardIsExiting(void);
void sflDataUpdatePanelModel(void* panel);
void brRewardAnimateCurrentEntry(void);
void brRewardReleaseResources(void);
u32 brRewardHasEntry(const SflResultEntryHeader* request);
void brRewardDrawCupCardEffect(void);
void brRewardPrepareEntries(void);
void brRewardApplySuitCard(void);
void brRewardShutdown(void);
void brRewardStart(void);
void brRewardDraw(void);
void brRewardShowDismissedPersonaMessage(void);
void brRewardShowObtainedPersonaMessage(void);
void brRewardOpenPersonaList(void);
void brRewardCollectPersonaListResult(void);
void brRewardStartPersonaEntries(void);
void brRewardPlaceSuitEntries(void);
void brRewardInit(SflResultWork* work);
void brRewardUpdate(void);
u32 brRewardIsActive(void);
void brRewardRegisterEntry(const SflResultEntryHeader *entry);
u32 brRewardCupCardIsUseful(u32 rank);
void brRewardDiscardPending(void);
void brRewardGetDismissedPersonas(u16* ids, s32* count);
void brRewardGetObtainedPersonas(u16* ids, s32* count);
u32 brRewardGetExpPercent(void);

#endif

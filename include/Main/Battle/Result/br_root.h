#ifndef BR_ROOT_H
#define BR_ROOT_H

#include "Utils.h"
#include "rw/rwplcore.h"
#include "Main/OpEd/brpSeqParam.h"
#include "Main/Battle/Data/datPersona.h"
#include "Main/OpEd/op_fade_mid.h"
#include "Main/Battle/Result/br_res.h"
#include "Main/Battle/Result/br_panel.h"
#include "Main/Battle/Result/br_hero.h"
#include "Main/Battle/Result/br_persona.h"
#include "Main/Battle/Result/brp_param.h"

typedef struct KwlnTask KwlnTask;

// 8 bytes
typedef struct BrRootEntry
{
    u16 id;
    u16 pad;
    s32 value;
} BrRootEntry;

// 12 bytes
typedef struct BrRootPersonaEntry
{
    BrpSeqParam param;
    void* resource;
} BrRootPersonaEntry;

/* Parameters the result card task is created with: BrRootWork.cardParams, filled by brRootInitFromBattleResult from the setup block and
 * forwarded by brRootCreateShuffleRootTask to sflRootStoreSetupParams. */
typedef struct BrCardSetupParams
{
    u32 flags;                       // 0x00. Bit 0 set when the setup asked for the editor flow
    u32 encountId;                 // 0x04. 0x1d4 or 0x1d5, selects the card variant
    u32 killCount;                   // 0x08. Enemies defeated in the battle: brRootInitFromBattleResult copies the setup block's killCount (BtlResult.killCount); never read in the decomp
    u32 level;                       // 0x0c
    u32 enemyLevel;                  // 0x10
} BrCardSetupParams;

// 0xa7a0 bytes (42912 bytes; allocated in brRootCreateBattleResultTask)
typedef struct BrRootWork
{
    u32 flags;                    // 0x0000
    u32 requestFlags;             // 0x0004
    u32 completedFlags;           // 0x0008
    u32 state;                    // 0x000c
    u32 phase;                    // 0x0010
    u32 selection;                // 0x0014
    KwlnTask* childTasks[4];      // 0x0018
    u32 subState28;               // 0x0028
    u8 pad_002c[0x0c];            // 0x002c
    u32 subState38;               // 0x0038
    u32 subMode3c;                // 0x003c
    u8 pad_0040[0x54];            // 0x0040
    KwlnTask* cardTask;           // 0x0094
    BrRootEntry entries[3];       // 0x0098
    u32 entryCount;               // 0x00b0
    s32 baseExperience;           // 0x00b4
    s32 expAmount;                // 0x00b8
    s32 oldLevel;                 // 0x00bc
    s32 newLevel;                 // 0x00c0
    s32 levelUpPersonaIndex;          // 0x00c4 cursor into the Persona level-up queue below
    u8 pad_00c8[0x0c];            // 0x00c8
    u16 levelUpPersonaIds[12];    // 0x00d4 Personas passing datPersonaCanLevelUp
    s32 levelUpPersonaCount;      // 0x00ec
    u16 resultIds[12];            // 0x00f0
    s32 resultCount;              // 0x0108
    u16 partyIds[4];              // 0x010c
    s32 partyIdCount;             // 0x0114
    u32 alivePartyCount;               // 0x0118
    s32 expUnitCount;             // 0x011c
    BrCardSetupParams cardParams; // 0x0120
    u8 pad_0134[0x0c];            // 0x0134
    u16 fuukaSkills[8];    // 0x0140
    s32 fuukaSkillCount;   // 0x0150
    s32 fuukaSkillIdx;     // 0x0154
    DatPersonaLevelUpResult fuukaLevelUps; // 0x0158
    BrpSeqWork seq;               // 0x0180 (brpSeqInit)
    u8 pad_038c[4];               // 0x038c
    BrRes res;                    // 0x0390 (brResInit)
    BrPanelResultWork panel;      // 0x03e0 (brPanelInit)
    u32 adjustedExperience;       // 0x2a50
    s32 rewardEnemyLevel;         // 0x2a54
    s32 encountId;           // 0x2a58
    s32 expRewardPercent;         // 0x2a5c
    BrHeroWork hero;              // 0x2a60 (brHeroInit)
    BrPersonaWork persona;        // 0x63d0 (brPersonaInit)
    u8 pad_63dc[4];               // 0x63dc
    BrLvpnlWork lvpnl;            // 0x63e0 (brLvpnlInit)
    BrpPersonaWork personaWindow; // 0x6a00 (brpPersonaInit)
    u8 pad_6a0c[4];               // 0x6a0c
    BrpParamWork param;           // 0x6a10 (brpParamInit)
    u32 nextMode;                 // 0xa680
    u8 pad_a670[0x0c];            // 0xa670
    RwIm2DVertex drawQuad[4];     // 0xa690
    s32 waitTimer;                // 0xa790
    u8 pad_a780[0x0c];            // 0xa780
} BrRootWork;

typedef char BrRootWork_size_must_be_0xa7a0[sizeof(BrRootWork) == 0xa7a0 ? 1 : -1];

/* The battle result root work: brRootCreateBattleResultTask allocates and publishes it; br_root, br_friend and sfl_result read it */
extern BrRootWork* gBrRoot; // 007ce2d8
void brRootDestroyShuffleRootTask(KwlnTask *task);
void* brRootUpdateShuffleRootTask(KwlnTask* task);
/* The result root takes the battle result record itself (gBtl->result): brRootStartBattleResult creates the task, brRootInitFromBattleResult copies it into BrRootWork. */
struct BtlResult;
KwlnTask* brRootCreateBattleResultTask(const struct BtlResult* params);
KwlnTask* brRootStartBattleResult(const struct BtlResult* params);
void brRootInitFromBattleResult(KwlnTask* task, const struct BtlResult* params);
void* brRootUpdateBattleResultTask(KwlnTask* task);
void* brRootUpdateBattleResultDraw0Task(KwlnTask* task);
void* brRootUpdateBattleResultDraw1Task(KwlnTask* task);
void* brRootUpdateBattleResultDraw2Task(KwlnTask* task);
void* brRootUpdateBattleResultDraw3Task(KwlnTask *task);
void brRootShowRewardPanel(KwlnTask* task);
void brRootReadShuffleResult(KwlnTask* task);
void brRootDestroyShuffleRootTaskHierarchy(KwlnTask* task);
void brRootStartRewardPhase(KwlnTask* task);
void brRootDispatchPostExp(KwlnTask* task);
void brRootReleaseHeroPanel(KwlnTask* task);
void brRootApplyFuukaLearnedSkills(KwlnTask* task);
void* brRootClosePersonaLevelUpDisplay(KwlnTask* task);
void brRootDestroyBattleResultTask(KwlnTask* task);
void brRootStartHeroLevelUp(void);
u32 brRootIsCardActive(KwlnTask* task);
void brRootGetHeroAndSurvivingAllyIds(u16* outIds, s32* count);
void brRootShutdownSubsystems(KwlnTask *task);
void brRootRequestArchiveOrStartHeroLevelUp(KwlnTask *task);
void brRootStartPersonaLevelUpMessage(KwlnTask *task);
BrRootWork* brRootGetWork(void);
void brRootRequestFuukaLevelArchive(KwlnTask *task);
void* brRootUpdateShuffleRootDraw0Task(KwlnTask *task);
void* brRootUpdateShuffleRootDraw1Task(KwlnTask *task);
void brRootShutdownShuffleSubsystems(KwlnTask *task);
void brRootDestroyTaskHierarchy(KwlnTask *task);
void brRootInitShuffleCamera(KwlnTask* task);
void brRootDestroyBattleResult(KwlnTask *task);
void brRootAdvanceLevelUpMessage(void);
void brRootFadeOutLevelUp(void);

u32 brRootIsResultActive(KwlnTask* task);

void brRootBeginFadeOut(KwlnTask* task);

u32 brRootIsFadeOutPending(KwlnTask* task);

void brRootBeginResult(KwlnTask* task);

KwlnTask* brRootCreateShuffleRootTask(const BrCardSetupParams* params);

u32 brRootCanPrefetchFieldArchives(void);

#endif

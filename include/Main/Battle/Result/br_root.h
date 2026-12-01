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

// 68 bytes
typedef struct BrRootSetupEntry
{
    union
    {
        u32 valid;                 // 0x00
        struct
        {
            u16 id;                // 0x00
            u16 pad;               // 0x02
        };
    };
    u32 value;                     // 0x04
} BrRootSetupEntry;

typedef struct BrRootSetupParams
{
    u32 flags;
    BrRootSetupEntry entries[3];
    u32 entryCount;
    u32 field20;
    u16 partyIds[4];
    u32 partyCount;
    u32 field30;
    u32 field34;
    u32 field38;
    u32 field3c;
    u32 field40;
} BrRootSetupParams;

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

/* Parameters the result card task is created with: BrRootWork.cardParams, filled by func_001f0ad0 from the setup block and
 * forwarded by func_001f2080 to func_001f4650. */
typedef struct BrCardSetupParams
{
    u32 flags;                       // 0x00. Bit 0 set when the setup asked for the editor flow
    u32 requestCode;                 // 0x04. 0x1d4 or 0x1d5, selects the card variant
    u32 unk_08;                      // 0x08
    u32 level;                       // 0x0c
    u32 enemyLevel;                  // 0x10
} BrCardSetupParams;

// 0xa7a0 bytes (42912 bytes; allocated in func_001ef500)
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
    u8 unk_002c[0x0c];            // 0x002c
    u32 subState38;               // 0x0038
    u32 subMode3c;                // 0x003c
    u8 unk_0040[0x54];            // 0x0040
    KwlnTask* cardTask;           // 0x0094
    BrRootEntry entries[3];       // 0x0098
    u32 entryCount;               // 0x00b0
    s32 baseExperience;           // 0x00b4
    s32 expAmount;                // 0x00b8
    s32 oldLevel;                 // 0x00bc
    s32 newLevel;                 // 0x00c0
    s32 learnedSkillIdx;          // 0x00c4
    u8 unk_00c8[0x0c];            // 0x00c8
    u16 learnedPersonaIds[12];    // 0x00d4
    s32 learnedPersonaCount;      // 0x00ec
    u16 resultIds[12];            // 0x00f0
    s32 resultCount;              // 0x0108
    u16 partyIds[4];              // 0x010c
    s32 partyIdCount;             // 0x0114
    u32 partyCount;               // 0x0118
    s32 expScaleMode;             // 0x011c
    BrCardSetupParams cardParams; // 0x0120
    u8 unk_0134[0x0c];            // 0x0134
    u16 sixthPersonaSkills[8];    // 0x0140
    s32 sixthPersonaSkillCount;   // 0x0150
    s32 sixthPersonaSkillIdx;     // 0x0154
    DatPersonaInitBonus sixthPersonaBonus; // 0x0158
    BrpSeqWork seq;               // 0x0180 (brpSeqInit)
    u8 pad_038c[4];               // 0x038c
    BrRes res;                    // 0x0390 (brRes00233970)
    BrPanelResultWork panel;      // 0x03e0 (brPanel00234820)
    u32 adjustedExperience;       // 0x2a50
    s32 rewardEnemyLevel;         // 0x2a54
    s32 rewardCategory;           // 0x2a58
    s32 expRewardPercent;         // 0x2a5c
    BrHeroWork hero;              // 0x2a60 (brHero002626e0)
    BrPersonaWork persona;        // 0x63d0 (brPersonaInit)
    u8 pad_63dc[4];               // 0x63dc
    BrLvpnlWork lvpnl;            // 0x63e0 (func_00275a70)
    BrpPersonaWork personaWindow; // 0x6a00 (func_00276910)
    u8 pad_6a0c[4];               // 0x6a0c
    BrpParamWork param;           // 0x6a10 (func_00276d10)
    u32 nextMode;                 // 0xa680
    u8 unk_a684[0x0c];            // 0xa684
    RwIm2DVertex drawQuad[4];     // 0xa690
    s32 waitTimer;                // 0xa790
    u8 unk_a794[0x0c];            // 0xa794
} BrRootWork;

typedef char BrRootWork_size_must_be_0xa7a0[sizeof(BrRootWork) == 0xa7a0 ? 1 : -1];

/* The battle result root work: func_001ef500 (eff_afpack.c) allocates and publishes it; br_root, br_friend and sfl_result read it */
extern BrRootWork* gBrRoot; // 007ce2d8
void brRootDestroyShuffleRootTask(KwlnTask *task);
void* brRootUpdateShuffleRootTask(KwlnTask* task);
void func_001f0ad0(KwlnTask* task, const BrRootSetupParams* params);
void* brRootUpdateBattleResultTask(KwlnTask* task);
void* func_001f07a0(KwlnTask* task);
void* func_001f08c0(KwlnTask* task);
void* func_001f0900(KwlnTask* task);
void* func_001f0940(KwlnTask *task);
void func_001f1c90(KwlnTask* task);
void func_001f1aa0(KwlnTask* task);
void func_001f0a60(KwlnTask* task);
void func_001f0ab0(KwlnTask* task);
void func_001f0d70(KwlnTask* task);
void func_001f0fd0(KwlnTask* task);
void func_001f0eb0(KwlnTask* task);
void* func_001f1210(KwlnTask* task);
void brRootDestroyBattleResultTask(KwlnTask* task);
void func_001f0ff0(void);
u32 func_001f30b0(KwlnTask* task);
void brRoot001f1df0(u16* outIds, s32* count);
void func_001f0990(KwlnTask *task);
void func_001f0f40(KwlnTask *task);
void func_001f1140(KwlnTask *task);
BrRootWork* brRoot001f1c50(void);
void brRoot001f1e90(KwlnTask *task);
void* brRootUpdateShuffleRootDraw0Task(KwlnTask *task);
void* brRootUpdateShuffleRootDraw1Task(KwlnTask *task);
void func_001f2ff0(KwlnTask *task);
void func_001f30d0(KwlnTask *task);
void func_001f30f0(KwlnTask* task);
void func_001f1c20(KwlnTask *task);
void func_001f10b0(void);
void func_001f10f0(void);

u32 func_001f1b00(KwlnTask* task);

void func_001f1b20(KwlnTask* task);

u32 func_001f1b40(KwlnTask* task);

void brRoot001f1b60(KwlnTask* task);

KwlnTask* func_001f2080(const BrCardSetupParams* params);

#endif

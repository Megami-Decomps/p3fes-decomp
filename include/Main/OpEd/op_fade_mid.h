#ifndef OP_FADE_MID_H
#define OP_FADE_MID_H

#include "Utils.h"
#include "rw/rwplcore.h"
#include "Main/Battle/Panel/bp_panelWork.h"
#include "Main/Battle/Data/datEquipment.h"
#include "Main/OpEd/brpSeqParam.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Main/Battle/Data/datPersonaTypes.h"

typedef struct DatPersonaWork DatPersonaWork;
struct KwlnTask;

/* One row of the skill power-up table: a skill and the stronger skill it becomes; both zero ends the table. */
typedef struct BrpSkillUpgrade
{
    u16 from;
    u16 to;
} BrpSkillUpgrade;

extern BrpSkillUpgrade* gBrpSkillUpgrades;

typedef struct BrpUnlockedSkill
{
    u16 skillId;                // 0x00
    u16 pad_0x02;               // 0x02
    u32 requiredLevel;          // 0x04
} BrpUnlockedSkill;

typedef char BrpUnlockedSkill_size_must_be_0x08[
    sizeof(BrpUnlockedSkill) == 0x08 ? 1 : -1];

typedef struct BrpSeqWork
{
    u32 flags;                  // 0x000
    u16 personaId;              // 0x004
    u16 pad_0x06;               // 0x006
    u32 unitId;                 // 0x008
    u32 pad_0x0c;               // 0x00c
    s32 state;                  // 0x010
    u32 subState;               // 0x014
    u32 skillStep;              // 0x018. Step of the skill-learn stage (state 3: message, forget grid, answer prompt)
    u32 birthStep;              // 0x01c. Step of the birth reward stage (state 5, steps 0-6)
    u32 changeStep;             // 0x020. Step of the skill change prompt (state 4: old -> new skill, steps 0 / 1)
    u32 statStep;               // 0x024. Step of the stat gain stage (state 2; step 1 = the stat panel animation)
    s32 firstStatIndex;         // 0x028
    s32 lastStatIndex;          // 0x02c
    DatPersonaWork *persona;    // 0x030
    DatPersonaNormalLearnTable *growthTable;// 0x034
    DatPersonaLevelUpResult initialBonus; // 0x038. Level difference and natural stat gains, filled by datPersonaRollLevelUps
    u16 initialSkills[8];       // 0x060
    u32 pad_0x70;               // 0x070
    s32 initialSkillCount;      // 0x074
    s32 nextGrowthIndex;        // 0x078
    s32 growthCount;            // 0x07c
    u16 evolvePersonaId;        // 0x080
    u16 pad_0x82;               // 0x082
    s32 giftItemId;             // 0x084
    DatEquipment giftWork;      // 0x088. Gift item record (0x14 bytes)
    s32 swapMode;               // 0x09c. Which message the skill swap shows
    u16 oldSkillId;             // 0x0a0. Skill the swap forgets
    u16 newSkillId;             // 0x0a2. Skill the swap learns
    s32 rewardKind;             // 0x0a4. 0: evolved persona, 1: gift item
    u8 pad_0xa8[0x108];         // 0x0a8
    s32 unlockedSkillCursor;    // 0x1b0
    s32 pendingSkillCount;      // 0x1b4
    s32 cursorRow;              // 0x1b8. Skill list row (2 is the last skill)
    s32 cursorColumn;           // 0x1bc
    s32 unlockedSkillTotal;     // 0x1c0
    BrpUnlockedSkill unlockedSkills[9]; // 0x1c4. The 0x210 BrRootWork reserves ends after nine rows
} BrpSeqWork;

typedef char BrpSeqWork_size_must_be_0x20c[
    sizeof(BrpSeqWork) == 0x20c ? 1 : -1];

/* Work area of the level-up panel of the result screen (gBrLvpnlWork): one quad per entry */
typedef struct BrLvpnlWork
{
    u32 flags;                // 0x000
    u8 pad_004[0x0c];         // 0x004
    RwIm2DVertex vertices[6][4]; // 0x010: one 4-vertex quad per entry
    s32 animationFrame;       // 0x610
    u32 animationMode;        // 0x614
} BrLvpnlWork;
typedef char BrLvpnlWork_size_must_be_0x620[sizeof(BrLvpnlWork) == 0x620 ? 1 : -1];

/* Work area of the persona portrait window of the result screen (gBrpPersonaWork) */
typedef struct BrpPersonaWork
{
    u32 flags;
    struct KwlnTask *handle;
    s16 personaId;
    u16 pad;
} BrpPersonaWork;

typedef struct BpSelectPosition {
    f32 x;
    f32 y;
} BpSelectPosition;

/* Work area of the battle panel marker sprite (bpRes texture 2 frame 0x3a, shown by btlVoice.c's boss scene): gBpSelectWork. */
typedef struct BpSelectWork
{
    u32 flags;              // 0x000
    u32 unk_004;            // 0x004
    u32 unk_008;            // 0x008
    u32 unk_00c;            // 0x00c
    BcmPanelSlot quad;      // 0x010
    s32 timer;              // 0x110
    BpSelectPosition position;// 0x114
} BpSelectWork;

/* The work pointers of the opening/ending/result flow, one per module (the owner's functions work on it; the modules around
 * it read it): brp_seq 3c0, brp_root 3c4, br_lvpnl 3c8, brp_persona 3cc, brp_param 3d0, ed_scroll 3d4, ed_res 3d8, ed_sr 3dc and
 * its task 3e0, bp_select 3e4. */
extern BrpSeqWork *gBrpSeqWork;             // 007ce3c0
extern BrLvpnlWork *gBrLvpnlWork;           // 007ce3c8
extern BrpPersonaWork *gBrpPersonaWork;     // 007ce3cc
extern struct BrpParamWork *gBrpParamWork; // 007ce3d0
extern u32 *gEdScrollWork;                  // 007ce3d4
extern u32 *gEdResWork;                     // 007ce3d8
extern u32 *gEdSrWork;                      // 007ce3dc
extern struct KwlnTask *gEdSrTask;           // 007ce3e0
extern BpSelectWork *gBpSelectWork;        // 007ce3e4

struct BrpParamWork;
DatPersonaLearnEntry* brpSeqGetLearnEntry(s32 index);
u32 func_00275370(void);
void brpSeqStartLevelUpMessage(void);
void brpCreatePersonaGrowTasks(void);
void func_00275520(void);
u32 func_00275670(void);
void* brpRootUpdatePersonaGrowTask(KwlnTask* task);
void* brpRootUpdatePersonaGrowDrawTask(KwlnTask* task);
void func_002757e0(void *resource);
void func_002758e0(struct KwlnTask *arg0, u16 arg1);
void brLvpnlInit(BrLvpnlWork *work);
void func_00275a80(void);
void func_00275a90(void);
void brLvpnlUpdate(void);
void brLvpnlDraw(void);
void func_002760f0(void);
void brLvpnlDisableDrawing(void);
void brLvpnlEnableDrawing(void);
void brpPersonaInit(BrpPersonaWork *work);
void brpPersonaShutdown(void);
void brpPersonaUpdate(void);
void brpPersonaOpen(struct KwlnTask *statusTask, u16 personaId);
void func_00276a80(void);
void func_00276b10(void);
void func_00276ba0(void);
void func_00276c30(void);
u32 brpPersonaIsLoading(void);
void func_00276d10(struct BrpParamWork *work);
void brpParamShutdown(void);
void func_00276d90(void);
void func_00277070(void);
void brpParamUpdate(void);
void func_002771f0(void);
void brpParamDraw(void);

#endif

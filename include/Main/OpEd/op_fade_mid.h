#ifndef OP_FADE_MID_H
#define OP_FADE_MID_H

#include "Utils.h"
#include "Main/Battle/Result/brp_resource.h"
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

/* BrpSeqWork::state: the stages of the level-up sequence (brpSeqUpdate switches on it; brpSeqNextStage picks the next). */
typedef enum BrpSeqState
{
    BRPSEQ_STATE_WAIT_PORTRAIT    = 0, /* brpSeqUpdate case 0: waits for brpPersonaIsLoading() == 0 */
    BRPSEQ_STATE_LEVEL_UP_MESSAGE = 1, /* brpSeqStartLevelUpMessage: record 0 with the persona's name */
    BRPSEQ_STATE_STAT_GAINS       = 2, /* brpSeqStartStatGains: one message per stat with a gain */
    BRPSEQ_STATE_SKILL_LEARN      = 3, /* brpSeqStartSkillLearn: new skills, the forget-a-skill grid when a ninth is added */
    BRPSEQ_STATE_SKILL_CHANGE     = 4, /* brpSeqStartSkillChangePrompt: power-up / change prompt (oldSkillId -> newSkillId) */
    BRPSEQ_STATE_BIRTH            = 5, /* medium: brpSeqStartBirthPrompt: evolve (rewardKind 0, 'shift %d') or gift item (1, 'get item %d') */
    BRPSEQ_STATE_DONE             = 6 /* brpSeqFinish */
} BrpSeqState;

/* BrpSeqWork::flags. */
#define BRPSEQ_FLAG_RUNNING          0x1      /* set at the end of brpSeqStart, cleared by brpSeqFinish; brpSeqIsRunning */
#define BRPSEQ_FLAG_UNUSED_2         0x2      /* low: asserted clear in brpSeqStart / brpSeqFinish, never set in the tree */
#define BRPSEQ_FLAG_EVOLVE_PENDING   0x4      /* set when the evolution is accepted (rewardKind 0); brpSeqApplyReward -> brpSeqAddEvolvedPersona clears it */
#define BRPSEQ_FLAG_GIFT_PENDING     0x8      /* set when the gift is accepted (rewardKind 1); brpSeqApplyReward adds the item and clears it */
#define BRPSEQ_FLAG_BIRTH_REWARD     0x10     /* medium: set by brpSeqStart from brpSeqHasBirthReward; brpSeqNextStage stage 4 starts the prompt and clears it */
#define BRPSEQ_FLAG_SKILL_CHANGE     0x20     /* set by brpSeqRollSkillChange; stage 3 starts the change prompt and clears it */
#define BRPSEQ_FLAG_BIRTH_SCENE      0x40     /* set around the evolve / gift scene (state 5); brpSeqDrawBirthScene calls brpBirthDraw (the BrpBirthWork draw) and the update brpBirthUpdate (its update) only while set */
#define BRPSEQ_FLAG_WINDOW_OPEN      0x80     /* nmMesWindowOpenCurrent called by brpSeqStart; brpSeqShutdown destroys the window when set */
#define BRPSEQ_FLAG_PORTRAIT_PENDING 0x100    /* medium: set at the end of brpSeqStart, cleared by state 0 once the portrait finished loading (brpSeqIsPortraitPending reads it; w5rev-op renamed the flag from PANEL_INTRO) */

/* BrpSeqWork::rewardKind: what the birth stage gives. */
typedef enum BrpSeqReward
{
    BRPSEQ_REWARD_EVOLVE = 0, /* brpSeqUpdate state 5: `if (~persona->flags & 8)`: evolvePersonaId = brDataChooseShiftPersona(personaId), 'shift %d' */
    BRPSEQ_REWARD_GIFT   = 1 /* else: giftItemId = brDataRollGiftItem(personaId), 'get item %d' */
} BrpSeqReward;

typedef struct BrpSeqWork
{
    u32 flags;                  // 0x000
    u16 personaId;              // 0x004
    u16 pad_0x06;               // 0x006
    u32 suppressBirthReward;    // 0x008. Copy of BrpSeqParam.suppressBirthReward: bit 0 blocks the birth reward (state 5 asserts it clear before the prompt)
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
    u16 workingSkills[8];       // 0x060. The edited skill list: copied from the persona, appended to when a skill is learned, compacted after a forget; shown as the edited list and reconciled with the persona skills. Layout hazard: the cursor can select index 8, the ninth slot, which would sit at +0x70 (pad_0x70), outside this array; left unwidened
    u32 pad_0x70;               // 0x070
    s32 workingSkillCount;      // 0x074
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
    s32 upcomingSkillCursor;    // 0x1b0. Cursor in upcomingSkills
    s32 pendingSkillCount;      // 0x1b4
    s32 skillCursorColumn;      // 0x1b8. Column 2 selects the ninth skill.
    s32 skillCursorRow;         // 0x1bc. Remembered row; column 2 displays row 1 instead.
    s32 upcomingSkillTotal;     // 0x1c0. Entries of upcomingSkills: skills the persona has not learned above its pre-gain level, with no ceiling at the current level, so future entries are shown too (pendingSkillCount, separate, is what learning stops at)
    BrpUnlockedSkill upcomingSkills[9]; // 0x1c4. The 0x210 BrRootWork reserves ends after nine rows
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
    u32 pad_04;            // 0x004
    u32 pad_08;            // 0x008
    u32 pad_0c;            // 0x00c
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
u32 brpSeqIsPortraitPending(void);
void brpSeqStartLevelUpMessage(void);
void brpCreatePersonaGrowTasks(void);
void brpRootDestroy(void);
u32 brpRootIsGrowSequenceRunning(void);
void* brpRootUpdatePersonaGrowTask(KwlnTask* task);
void* brpRootUpdatePersonaGrowDrawTask(KwlnTask* task);
void brpRootLoadResourcePack(BrpResourceHeader* resource);
void brpRootSetupPersonaDisplay(struct KwlnTask *statusTask, u16 personaId);
void brLvpnlInit(BrLvpnlWork *work);
void brLvpnlClearWork(void);
void brLvpnlCreate(void);
void brLvpnlUpdate(void);
void brLvpnlDraw(void);
void brLvpnlLayout(void);
void brLvpnlDisableDrawing(void);
void brLvpnlEnableDrawing(void);
void brpPersonaInit(BrpPersonaWork *work);
void brpPersonaShutdown(void);
void brpPersonaUpdate(void);
void brpPersonaOpen(struct KwlnTask *statusTask, u16 personaId);
void brpPersonaSetStateBit10(void);
void brpPersonaSetStateBit8(void);
void brpPersonaSetStateBit2(void);
void brpPersonaClearStateBit2(void);
u32 brpPersonaIsLoading(void);
void brpParamInit(struct BrpParamWork *work);
void brpParamShutdown(void);
void brpParamCreate(void);
void brpParamReleaseTexts(void);
void brpParamUpdate(void);
void brpParamLayout(void);
void brpParamDraw(void);

#endif

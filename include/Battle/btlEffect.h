#ifndef BTLEFFECT_H
#define BTLEFFECT_H

#include "Battle/btlAIPickTable.h"
#include "Utils.h"
#include "Battle/btlFormation.h"
#include "Battle/btlUnit.h"
#include "Battle/btlAction.h"
#include "Battle/btlPacket.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Main/Battle/Data/datCalc.h"
#include "rw/rwplcore.h"
#include "rw/rwcore.h"

/* Cursor state of the battle list menus; menus chain through parent/child. */
typedef struct FormationMenuState FormationMenuState;
struct FormationMenuState {
  s16 x;
  s16 y;
  s16 firstEntry;
  s16 selectedEntry;
  s16 unk8;
  s16 visibleEntries;
  s16 entryCount;
  u8 pad_0e[2];
  void (*onOpen)(FormationMenuState* menu);   // 0x10
  u32 (*onInput)(FormationMenuState* menu, BtlAction* action); // 0x14
  void (*onDraw)(FormationMenuState* menu, u32 a, u32 b, BtlAction* action); // 0x18
  u8 pad_1c[4];
  FormationMenuState* parent;                 // 0x20
  FormationMenuState* child;                  // 0x24
};

/* Work of the battle command menu task. */
typedef struct BtlMenuTask
{
    u16 state;                 // 0x00
    u8 pad_02[2];
    BtlAction* action;         // 0x04
    FormationMenuState* menu;  // 0x08
    FormationMenuState* current; // 0x0c
    KwlnTask* task;             // 0x10
} BtlMenuTask;

/* Fixed pool of effect nodes (0x30 of them) handed out by btlEffectAllocPool. */
typedef struct BtlEffectPool
{
    BtlEffectNode* node[0x30]; // 0x00
    u8 pad_c0[0x08];
} BtlEffectPool;

/* Owner side of one effect: the node it drives plus the formation placement. */
typedef struct BtlEffectHandle
{
    u8 flags;             // 0x00. Bit 0 requests a rebuild of the node
    u8 pad_01[3];
    BtlUnit* owner;            // 0x04
    BtlEffectNode* node;  // 0x08
    struct BtlFormationState* placement; // 0x0c
    s16 formationId;      // 0x10. -1 when none
    u8 pad_12[2];
    u32 color;            // 0x14
} BtlEffectHandle;

/* Argument block of the message-colour packet handler. */
typedef struct BtlEffectMessageWork
{
    u8 color[4]; // 0x00
    s16 size;    // 0x04
} BtlEffectMessageWork;

/* Work of the gauge-refresh command: which gauge of which unit, and a signed delta. */
typedef struct BtlGaugeWork
{
    BtlUnit* unit; // 0x00
    u8 kind;       // 0x04. 0 hp, 1 sp
    u8 pad_05;
    s16 delta;     // 0x06
} BtlGaugeWork;

/* Work of the name-plate message commands. */
typedef struct BtlMessageWork
{
    BtlUnit* unit;  // 0x00. The updaters do not use it.
    u16 id;        // 0x04
    u8 pad_06[2];
    u32 frame;     // 0x08
} BtlMessageWork;

/* Work of the skill announcement command. */
typedef struct BtlCastMessageWork
{
    BtlUnit* unit; // 0x00
    u32 skill;     // 0x04
    u32 frame;     // 0x08
} BtlCastMessageWork;

/* Work of packet 0x50a, with the action result payload at +0x08. */
typedef struct BtlFormation050aWork
{
    BtlUnit* attacker;        // 0x00
    BtlUnit* target;          // 0x04
    union {
        u8 payload[0x1c];    // 0x08
        struct {
            s32 value0;
            s32 value1;
            u32 resultFlags;
            u32 resultDetail;
            u32 resultValue;
            u32 unk_1c[2];
        };
    };
    s32 skillId;              // 0x24. -1 if no skill is attached to the result
    u16 attackFlags;          // 0x28
    u16 reactionFlags;        // 0x2a
    u16 hitCount;             // 0x2c
    u16 hitIndex;             // 0x2e
    u32 enabled;              // 0x30
} BtlFormation050aWork;

/* The selection the action gathered (BtlAction::selection, +0x88). */
static inline BtlTargetSelection* btlActionSelection(BtlAction* action)
{
    return &action->selection;
}

/* Per-action filter used when listing target candidates. */
typedef u32 (*FormationPredicate)(BtlAction* unit, u32 selector);

/* Entry of the battle command tables: runs a command for an action, 0 when it declines. */

/* Prototypes of the battle effect routines defined in btlEffect.c. */

void btlEffectDrawAll(void);
void btlEffectReleaseNode(BtlEffectNode* node);
BtlPacket* btlEffectCreateReleasePacket(u16 mode);
BtlPacket* btlFormationDispatchPacketNew(BtlUnit* arg0, BtlUnit* arg1, BtlUnit* arg2);
void btlEffectReleaseAllNodes(void);
void btlEffectReleaseFormationSlots(void);
BtlEffectPool* btlEffectAllocPool(void);
void btlEffectFreePool(BtlEffectPool* pool);
void btlEffectDestroyHandle(BtlEffectHandle* handle);
void func_002bbe00(BtlEffectHandle* handle);
u32 btlEffectGetSlotIdFromMask(s32 mask);
void func_002bc0e0(s32 mask, RwRGBA* color);
void btlEffectInitLoadPacket(void* workData);
u32 btlEffectUpdateLoadPacket(void* workData);
void btlEffectLoadShadowFormations(void);
u32 btlEffectUpdateFadeOutPacket(void* arg);
const char* func_00173220(u16 id);
void func_001fe9b0(const char* text);
void btlEffectShowSkillCastMessage(BtlUnit* unit, u32 skill);
void btlEffectInitUnitGauges(BtlUnit* unit, BtlUnitGauge* gauges);
u32 func_002bd080(void* workData);
u32 func_002bd2e0(void* workData);
u32 btlEffectUpdateSkillNameMessagePacket(void* workData);
u32 func_002bd5f0(void* workData);
u32 btlEffectUpdateCommandNameMessagePacket(void* workData);
u32 btlEffectUpdateCastMessagePacket(void* workData);
BtlPacket* btlFormationCreate050aPacket(BtlUnit* attacker, BtlUnit* target, s32 skillId, u16 attackFlags, u16 reactionFlags, u16 hitCount, u16 hitIndex, const void* payload);
u32 func_002bdcd0(void* workData);
BtlPacket* func_002bddd0(void);
u16 func_002bde10(BtlAction* actor, u16* output);
u32 func_002be580(u32 unused, BtlAction* action);
u32 func_002BE5D0(u32 unused, BtlAction* action);
u32 func_002BE5F0(u32 unused, BtlAction* action);
void func_002BE610(FormationMenuState* menu);
u32 func_002be620(FormationMenuState* menu, BtlAction* action);
u32 func_002be9e0(FormationMenuState* menu, BtlAction* action);
u16 btlEffectGetBattleCommandCalcState(void);
u32 func_002be2f0(FormationMenuState* menu);
void func_002bed10(void);
void* btlEffectUpdateBattleCommandDrawTask(KwlnTask* task);
void btlEffectDestroyBattleCommandCalcTask(KwlnTask* task);
void func_002bedd0(BtlAction* action);
void func_002bf690(u16 id);
s32 btlCond_MYMP(BtlAction* action, s32 percent);
s32 btlCond_MYLV_O(BtlAction* action, u32 level);
s32 btlCond_ENBAD_ALL(BtlAction* action, u32 status);
u32 btlCond_FRID(BtlAction* action, u32 charId);
u32 btlCond_ENID(BtlAction* action, u32 charId);
u32 btlCond_FRHOJO(BtlAction* action, u32 status);
u32 btlCond_ENHOJO(BtlAction* action, u32 status);
u32 btlCond_ESCAPE(BtlAction* action, s32 unused);
void btlEffectDrawAllUnitHpGauges(void);
BtlPacket* func_002bfae0(void);
u32 func_002bfb90(void* workData);
void func_002f5030(BtlAction* action);
u32 func_002f5320(void);
u32 func_002cda10(void);
u32 func_002d06e0(void);
u32 func_002d0720(void);
u32 btlAICommandScriptGetWeaponElement(void);
u32 func_002d0970(void);
u32 func_002d09d0(void);
u32 func_002cd7f0(void);
u32 func_002cd8c0(void);
u32 func_002cd940(void);
u32 func_002cded0(void);
u32 func_002ce010(void);
u32 func_002ce090(void);
u32 func_002ce440(void);
u32 btlAICommandScriptPickLowestHpEc(void);
u32 btlAICommandScriptPickLowestHpPc(void);
u32 func_002d0760(void);
u32 func_002d0860(void);
u32 func_002c7540(void);
u32 func_002c75d0(void);
u32 func_002cf450(void);
u32 func_002cf580(void);
u32 func_002cf6b0(void);
u32 func_002cfb20(void);
u32 func_002cfc50(void);
u32 func_002cfd80(void);
u32 func_002cf340(void);
u32 func_002cf070(void);
u32 func_002cf1d0(void);
u32 func_002cef10(void);
u32 func_002ce5c0(void);
u32 func_002d05c0(void);
u32 func_002d0270(void);
void func_002c0070(BtlAction* action, BtlTargetSelection* selection);
void btlFormationEntrySetSelected(BtlTargetSelection* selection, const BtlAction* target);
BtlAction* func_002c08c0(BtlTargetSelection* selection);
u32 btlTargetSelectionSelectByUid(BtlTargetSelection* selection);
#include "Battle/btlEffectTarget.h"
u32 func_002cfeb0(void);
u32 func_002d0150(void);
u16 func_002c0f40(BtlAction* action, u32 selector, u32 excluded, u8 sideFlags, u32 rejected, FormationPredicate predicate, BtlAction** out);

// Fills `action->target` with the actions of `action->selection` (or one of them) that pass `predicate`:
// `options` bit 0x20 re-collects the selection, 0x1/0x2/0x10 add down/affinity/skill filters, 0x4 keeps every match,
// 0x8 returns 0 instead of falling back when none qualifies. Returns 1 once a target is set.
u32 btlAICommandSelectCandidates(BtlAction* action, u32 selector, u32 excludedFlags, u16 options, s32 rejectedResult, FormationPredicate predicate);
u32 func_002ceb20(void);
u32 func_002cec30(void);
u32 func_002c9ce0(void);
u32 func_002cc330(void);
u32 func_002cffc0(void);
s32 btlCond_FRALLHP(BtlAction* action, s32 percent);
u32 btlCond_MYHREC(BtlAction* action, u32 unused);
s32 btlCond_FRCNT(BtlAction* action, u32 conditionValue);
u32 func_002ced60(void);
u32 func_002cd4e0(void);
void btlFormation002bb760(void);
void btlFormation002bf970(void);
void btlFormation002bf990(void);
void btlFormation002bf9a0(void);
void btlEffectHandleSetFormationId(BtlEffectHandle* handle, s16 value);
s16 btlEffectHandleGetFormationId(BtlEffectHandle* handle);
/* Old-style on purpose, split between its two sides: btlUnitUpdateAll passes the unit's RwRGBA draw colour by value (an unaligned word
 * load, lwr/lwl at 0x0028739c), while the definition at 0x002bbf80 masks register $a1 as a u32 (it matches only with a u32 parameter;
 * an RwRGBA parameter is spilled and measures 3 to 5 instructions off). No prototype contradicts either side. */
void btlEffectHandleSetAlphaColor();
BtlPacket* btlEffectCreateFadeOutPacket(const RwRGBA* color, u16 fadeMode);
void btlEffectDrawQuad2D(f32 x, f32 y, f32 width, f32 height, f32 textureX, f32 textureY, u32 color, const RwRaster* raster);
void btlEffectDrawUnitHpGauge(BtlUnit* unit, f32 offsetX, f32 offsetY, u32 color, BtlUnitGauge* gauge);
void func_002c0ac0(BtlAction* action, BtlTargetSelection* selection);
void btlEffectResetEntry(u16 *node);
u32 func_002bc7b0(void* workData);
void LAB_002bd060(void* context);
void LAB_002bd210(void* packetWork);
void func_002be390(FormationMenuState* menu, s16 offsetX, s16 offsetY);
void func_002be720(FormationMenuState* menu, s16 offsetX, s16 offsetY, BtlAction* action);
void btlEffectDestroyBattleCommandCalcTaskByName(void);
void btlFormationEntryCopySelected(s32 destination, s32 source);
s32 btlCond_FRHP(BtlAction* action, u32 conditionValue);
s32 btlCond_ENHP(BtlAction *action, u32 conditionValue);
s32 btlCond_ENHP_O(BtlAction *action, u32 conditionValue);
u32 btlCond_MYBAD(BtlAction* action, u32 selector);
s32 btlCond_FRBAD(BtlAction* action, u32 conditionValue);
s32 btlCond_ENBAD(BtlAction *action, u32 conditionValue);
s32 btlCond_SENSEI(BtlAction* action);
s32 btlCond_FRHANSYA(BtlAction* action, u32 conditionValue);
s32 btlCond_ENHANSYA(BtlAction *action, u32 conditionValue);
s32 btlCond_FRKYUSYU(BtlAction* action, u32 conditionValue);
s32 btlCond_ENKYUSYU(BtlAction *action, u32 conditionValue);
s32 btlCond_FRMUKOU(BtlAction* action, u32 conditionValue);
s32 btlCond_ENMUKOU(BtlAction *action, u32 conditionValue);
s32 btlCond_FRWEAK(BtlAction* action, u32 conditionValue);
s32 btlCond_ENWEAK(BtlAction *action, u32 conditionValue);
s32 btlCond_FRUSEATTR(BtlAction* action, u32 conditionValue);
s32 btlCond_ENUSEATTR(BtlAction *action, u32 conditionValue);
s32 btlCond_FRUSESKIL(BtlAction* action, u32 conditionValue);
s32 btlCond_ENUSESKIL(BtlAction *action, u32 conditionValue);
s32 btlCond_FRGROUP(BtlAction* action, u32 conditionValue);
s32 btlCond_ENGROUP(BtlAction *action, u32 conditionValue);
u32 btlCond_MORE(BtlAction* action);
s32 btlCond_FRHANSYA_ST(BtlAction *action, u32 conditionValue);
s32 btlCond_ENHANSYA_ST(BtlAction *action, u32 conditionValue);
s32 btlCond_FRKYUSYU_ST(BtlAction *action, u32 conditionValue);
s32 btlCond_ENKYUSYU_ST(BtlAction *action, u32 conditionValue);
s32 btlCond_FRMUKOU_ST(BtlAction *action, u32 conditionValue);
s32 btlCond_ENMUKOU_ST(BtlAction *action, u32 conditionValue);
s32 btlCond_FRWEAK_ST(BtlAction *action, u32 conditionValue);
s32 btlCond_ENWEAK_ST(BtlAction *action, u32 conditionValue);
void func_002bf980(void);
u32 btlAICommandAnySideUnitMatches(BtlAction* action, u32 selector, u32 sideMaskArg, u32 excludedStatus, u16 optionsArg, FormationPredicate predicate);
u32 btlFormationUpdate050aPacket(void *data);
void func_002bea80(FormationMenuState* menu, s16 offsetX, s16 offsetY);
void* btlEffectUpdateBattleCommandCalcTask(KwlnTask* task);
void func_002bf850(void);
void func_002bf880(void);
void func_002bf8b0(void);
void func_002bf8e0(void);
void func_002bf910(void);
void func_002bf940(void);
u32 func_002bfab0(void* workData);
u32 func_002bfb20(void* workData);
void func_002bfc70(s32 mode);
u32 func_002c1360(BtlAction* action, u32 percent);
u32 btlCond_SUMMON(void);
u32 btlCond_MYGROUP(BtlAction* action, u32 selector);
u8* btlFormationCreateDefaultPacket(void);
KwlnTask* btlEffectCreateBattleCommandCalcTask(BtlAction *action);
BtlAction* btlFormationCurrentEntry(BtlTargetSelection* selection);
// Bit per unit genus among the selection's candidate actions
u32 btlEffectCollectGenusMask(BtlTargetSelection* selection);

void btlUnitResourceClearFlag(BtlEffectPool* pool);

u32 btlCond_MYHANSYA(BtlAction* action, u32 slot);

u32 btlCond_MYKYUSYU(BtlAction* action, u32 slot);

u32 btlCond_MYMUKOU(BtlAction* action, u32 slot);

u32 btlCond_MYWEAK(BtlAction* action, u32 slot);

u32 func_002bfc90(void);

#endif

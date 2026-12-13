#ifndef BTLTARGET_H
#define BTLTARGET_H

#include "Utils.h"
#include "rw/rwplcore.h"
#include "GameIds/btlCommandIds.h"

typedef struct BtlAction BtlAction;
struct BtlActionResolution;
struct BtlUnit;

// 80 bytes
typedef struct BtlTarget
{
    BtlAction* targetedActions[12]; // 0x00
    u8 procedureActive;             // 0x30. Set while the action procedure task runs
    u8 pad_0031;
    u16 targetedCount;              // 0x32
    u16 commandId;                  // 0x34. Current command in target mode (attack, skills, ...). See enum 'BtlCommandId'
    u16 specificId;                 // 0x36. Id depending on the current command: the skill id for the attack, skill and item commands (for the item command it is the skill of the item card, datCalcGetConsumableSkillId(itemId); the item itself is in itemId)
    u16 itemId;                     // 0x38. Item id of the item command (the menu stores selectedEntry + 0xfa1, the AI script its parameter); specificId then holds the item's skill. The action's record packet (btlTargetUpdateCommandCostPacket) takes one of this item from the inventory
    u16 originalSpecificId;          // 0x3a
    u16 personaId;                  // 0x3c. Persona id for the persona command (the command result's value2; passed to btlUnitInitPersona)
    u16 summonIds[3];               // 0x3e. Unit ids the summon action creates, up to three, 0 ends the list (btlActionUpdateStateSummon)
    u16 oldCommandId;               // 0x44. See enum 'BtlCommandId'
    u16 oldSpecificId;              // 0x46
    u16 dropOverrideItemId;            // 0x48
    u8 dropOverrideChance;         // 0x4a
    u8 pad_004b;
    struct KwlnTask* procedureTask; // 0x4c. Task of the running action procedure
} BtlTarget;

typedef struct BtlTargetResult
{
    s32 hpDelta;
    s32 spDelta;
    u32 statusFlags;
    u32 clearStatusFlags; // Statuses to clear (cured mask); the set mask is statusFlags. btlMain supplies DEAD here for a revival and btlAction DOWN
    u32 buffMask;         /* 0x10. On the skill path this carries the applied buff mask or zero, not base damage. */
    s16 drainHp;           /* 0x14. HP the user drains with this hit (abs(hpDelta) for effect kinds 0xc/0xd), healed to the user by the Skill state after the hit. s16: retail reads it with lh (0x00293dac, 0x00293e00) */
    s16 drainSp;           /* 0x16. SP the user drains with this hit (abs(spDelta) for SP effect kinds 0xc/0xd), healed like drainHp (0x00293dbc, 0x00293e08) */
    s8 reactionAnimId;     /* 0x18. Hit-reaction animation id of the struck unit (btlTargetGetHitReactionAnimId): passed to btlUnitCreateAnimPacket; -1 = none */
    s8 skillElement; // Resolved attack element of the skill (datCalcGetSkillAttribute: PC weapon element, enemy skill override or the skill table's); -1 after btlTargetResultReset
    u16 flags;             /* 0x1a. See BtlTargetResultFlag. Bit 2 (value 4): the attacker stumbles after missing this target (datCalcRollStumbleOnMiss); camera state ATTACK_SLIP */
} BtlTargetResult;

// BtlTargetResult.flags
typedef enum
{
    BTL_RESULT_FLAG_CLEAR_DOWN = 0x1,
    BTL_RESULT_FLAG_ANIMATE_CLEAR_DOWN = 0x2,
    BTL_RESULT_FLAG_ATTACKER_STUMBLES = 0x4, // The attacker stumbles after missing this target (datCalcRollStumbleOnMiss); camera state ATTACK_SLIP
    BTL_RESULT_FLAG_ALL_OUT = 0x8,           // An All-Out attack (skill effect kind 16)
    BTL_RESULT_FLAG_ENDURE = 0x10,           // The target survives a lethal hit (datCalcResolveLethalHitGuard)
    BTL_RESULT_FLAG_TRAFURI = 0x20,          // Trafuri (BtlSkillData.specialRule 6)
    BTL_RESULT_FLAG_USER_HP_SACRIFICE = 0x40, // Copied from BTL_SKILL_FLAG_USER_HP_SACRIFICE: btlAction queues the self result (PC 1 HP, otherwise DEAD)
    BTL_RESULT_FLAG_GIGA_SPARK = 0x80,       // Giga Spark (specialRule 9)
    BTL_RESULT_FLAG_PRIMAL_DARKNESS = 0x100, // Primal Darkness
    BTL_RESULT_FLAG_DARK_EMBRACE = 0x200,    // Dark Embrace
} BtlTargetResultFlag;

// Packet ids of the target module (btlTarget.c, modules 7 and 8) and of the action procedure (module 0xd); BtlPacketModule has no name for them
typedef enum
{
    BTLTARGET_PACKET_RESULT = 0x700,
    BTLTARGET_PACKET_ONE_MORE_COUNT = 0x701, /* counts a unit's One More: 2 wins over 1, the default clears any positive count; unit refs bracket the update */
    BTLTARGET_PACKET_COMMANDCOST = 0x702,
    BTLTARGET_PACKET_BUFF_CLEAR = 0x703, /* applies the queued buff clears (bits, levels, turns) of a target and the attacker; not all buffs, not a record request */
    BTLSOUND_PACKET_REQUEST_RECORD = 0x800, /* sound module 8: calls the record selector (gBtlSoundEventSelectors) and retries while busy; requestFlags bit 0 waits for idle; requestHandled is cached even for skips and does not imply playback */
    BTLSOUND_PACKET_DIRECT_RECORD = 0x801, /* sound module 8: plays a record of the loaded bank by index at once; no selector step and no wait for playback */
    BTLTARGET_PACKET_EMPTY = 0x802,
    BTLTARGET_PACKET_SPAWNACTIONPROC = 0xd00,
} BtlTargetPacket;

/* Pathfinding node. Obstacle corners, the four fixed party nodes and the route start/goal all share
 * this 0x130-byte layout; the search state and neighbor lists live in the tail.
 *
 * BtlTargetObstacle.corners[] starts eight bytes into the group, so a raw record pointer taken as
 * `group + i * 0x130` sees every field shifted by +0x08: its +0x18 is nextCorner (0x10 here) and
 * its +0x1c is active (0x14 here). Read the array, not the raw record. */
// 304 bytes
typedef struct BtlTargetNode
{
    RwV2d corner;                         // 0x00. Obstacle polygon corner
    RwV2d pos;                            // 0x08. Path point
    struct BtlTargetNode* nextCorner;     // 0x10. Next corner of the same obstacle
    f32 active;                           // 0x14. Node is usable when positive
    f32 clearance;                        // 0x18
    f32 g;                                // 0x1c. Search cost so far
    f32 f;                                // 0x20. Cost plus heuristic
    struct BtlTargetNode* openNext;       // 0x24
    struct BtlTargetNode* closedNext;     // 0x28
    struct BtlTargetNode* parent;         // 0x2c
    struct BtlTargetNode* neighbors[32];  // 0x30
    f32 distances[32];                    // 0xb0. Planar distances to the neighbors
} BtlTargetNode;

/* Obstacle group: an 8-byte header, a quad of corner nodes and the link to the next group. */
// 1232 bytes
typedef struct BtlTargetObstacle
{
    s16 tileX;                            // 0x00
    s16 tileZ;                            // 0x02
    f32 radius;                           // 0x04
    BtlTargetNode corners[4];             // 0x08
    struct BtlTargetObstacle* prev;       // 0x4c8
    struct BtlTargetObstacle* next;       // 0x4cc
} BtlTargetObstacle;

// 1032 bytes
typedef struct BtlTargetRoute
{
    RwV2d points[128];  // 0x000
    u16 count;          // 0x400
    u16 cursor;         // 0x402
    u8 status;          // 0x404. 1 searching, 2 route found, 3 failed
} BtlTargetRoute;
typedef char BtlTargetRouteSizeCheck[(sizeof(BtlTargetRoute) == 0x408) ? 1 : -1];

void btlTargetResetWork(BtlTargetRoute* route);
u32 btlTargetFindRoute(BtlTargetRoute* route, const RwV2d* start, const RwV2d* end, f32 radius);
void btlTargetInit(BtlTarget* target);
void btlTargetReset(BtlTarget* target);
void btlTargetPickBadStatusCommand(BtlAction* action, BtlTarget* target, u32 statusMask);
void btlTargetUpdateRushToggle(void);
void btlTargetResetRouteSearch(void);
void btlTargetAddUnitObstacle(struct BtlUnit* unit, RwV3d* outPos);
u32 btlTargetRefreshUnitObstacle(struct BtlUnit* unit);
u32 btlTargetIsHighCutArmorWearer(struct BtlUnit* unit);
u16 btlTargetGetAverageLevel(u16 mask, u32 badStatus);
u16 btlTargetGetOpeningSide(void);

f32 btlTargetGetHorizontalDistance(const RwV3d* from, const RwV3d* to);
u32 btlSkillIsPhysical(s16 skillId);
u32 btlActionUsesSingleTargetKind(BtlAction* action);
void btlTargetCalcActionResults(BtlAction* action);
f32 btlTargetPointLineDistance(RwV2d* a, RwV2d* b, RwV2d* point, RwV2d* projected);
struct RtQuat;
f32 btlTargetQuatAngle(const struct RtQuat* left, const struct RtQuat* right);
u16 btlTargetCountUnitsWithoutBadStatus(u16 mask, u32 badStatus);
u32 btlCommandGetHitSpacing(u16 index);
u32 btlTargetIsAnswerMetis(struct BtlUnit* unit);
u32 btlActionAnyTargetResultHasDownStatus(BtlAction* action);
u32 btlActionAnyTargetRepelled(BtlAction* action);
s32 btlActionHealsOtherSameSide(BtlAction* action);
u32 btlActionAnyTargetRevived(BtlAction* action);
s32 btlActionDamagesUnblocked(BtlAction* action);
u32 btlActionAnyTargetNullifiedAbsorbedOrRepelled(BtlAction* action);
void btlTargetClearResolutionMessageId(struct BtlActionResolution* resolution);
void btlTargetStopRush(void);
s32 btlTargetCanToggleRush(void);
u32 btlScrCmdQueueMoonlessGownApplyScene(void);
u32 btlScrCmdQueueMoonlessGownClearScene(void);
u32 btlScrCmdGetTurnsSinceMoonlessGownMark(void);
u32 btlScrCmdFirstEnemyHasMoonlessGown(void);
u32 btlScrCmdQueueNyxScene(void);
u32 btlScrCmdGetEncounterFlag20(void);
u32 btlScrCmdSetCameraStateCommand(void);
u32 btlScrCmdSetCameraStateAll(void);
u32 btlScrCmdMoveCameraToPoints(void);
u32 btlScrCmdSetCameraPointsFirst(void);
u32 btlScrCmdSetCameraPointsSecond(void);
u32 btlScrCmdMoveCameraToStoredPoints(void);
u32 btlTargetScriptEnqueue(void);
u32 btlTargetScriptEnqueueS32(void);
u32 btlScrCmdEnableRushToggle(void);
u32 btlScrCmdDisableRushToggle(void);
u32 btlScrCmdShowPartyPanels(void);
u32 btlScrCmdHidePartyPanels(void);
s32 btlScrCmdPlayingActorMatchesCharId(void);
u32 btlTargetAIPickAction(void);
s32 btlScrCmd_AI_RND(void);
u32 btlScrCmdGetScriptVar(void);
u32 btlScrCmdSetScriptVar(void);
void btlTargetResultReset(BtlTargetResult* record);
s32 btlTargetNearSegment(const f32* a, const f32* b, const f32* point, f32 tolerance);
u32 btlActionAnyTargetResultHasStumble(BtlAction* action);
u32 btlActionTargetsMultipleOwnSide(BtlAction* action);
f32 btlTargetSmoothStep(f32 value, f32* motion);
u32 btlGetEncountId(void);
s32 btlSkillPickRandomOracle(void);

typedef struct BtlUnit BtlUnit;
u32 btlTargetIsAnswerLeader(BtlUnit* unit);

#endif
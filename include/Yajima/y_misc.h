#ifndef Y_MISC_H
#define Y_MISC_H

#include "Utils.h"
#include "h_cursor.h"
#include "Yajima/y_misc_internal.h"
#include "Kosaka/Field/k_unit.h"

u32 Y_Misc_GetT0Count();
void Y_Misc_ResetFollowerAndSmapState(void);
void Y_Misc_SetFollowersPausedExcept(char exclude, s32 value);
void Y_Misc_SetFollowersCombatOrder(s8 value);
u32 Y_Misc_IsFollowerInSoloBattle(char slot);
void Y_Misc_LoadSmapTextures(void);
void Y_Misc_DisperseFollowers(void);
void Y_Misc_GatherFollowers(void);
u32 Y_Misc_IsAnyFollowerPaused(void);
void* Y_Misc_UpdateStaireDispProcTask(KwlnTask *task);
void Y_Misc_DestroyStaireDispProcTask(KwlnTask *task);
KwlnTask* Y_Misc_CreateStaireDispProcTask(KwlnTask *parent);
void Y_Misc_SetStaireDispPosition(KwlnTask *task, YajimaVec2 position);
void Y_Misc_GetStaireDispBox(RwV4d *outBox, KwlnTask *task);
void Y_Misc_HideStaireDisp(KwlnTask *task);
void Y_Misc_CreateSmapCornerSprites(KwlnTask *task);
void Y_Misc_ResetSmapPartySparkles(char slot);
void* Y_Misc_UpdateSmapMaskDrawTask(KwlnTask* task);
void Y_Misc_DestroySmapMaskDrawTask(KwlnTask *task);
KwlnTask* Y_Misc_CreateSmapMaskDrawTask(KwlnTask *parent, YajimaVec2 position, s8 arg, u8 flag);
void Y_Misc_DestroyNpcThinkProcTask(KwlnTask *task);
u32 Y_Misc_CountFollowerCellVisit(KwlnTask *task);
u32 Y_Misc_PickFollowerDirectionLeftHand(KwlnTask *task);
u32 Y_Misc_PickFollowerDirectionRightHand(KwlnTask *task);
u32 Y_Misc_PickFollowerDirectionStraightThenRight(KwlnTask *task);
u32 Y_Misc_PickFollowerDirectionStraightThenLeft(KwlnTask *task);
u32 Y_Misc_FindFollowerUnvisitedDirection(KwlnTask *task);
void Y_Misc_FlipFollowerHandAfterRoomSteps(KwlnTask *task);
void Y_Misc_FlipFollowerStraightSideAfterRoomSteps(KwlnTask *task);
void Y_Misc_MarkFollowerRoomVisited(KwlnTask *task);
s32 Y_Misc_PickFollowerLeastVisitedDirection(KwlnTask *task);
s32 Y_Misc_ExpandFollowerPathSearch(KwlnTask *task);
void Y_Misc_BuildFollowerRoute(KwlnTask *task);
u32 Y_Misc_MoveFollowerTowardTarget(KwlnTask* task, f32 reach, f32 threshold, const YVec3f* target);
u32 Y_Misc_MoveFollowerToFormation(KwlnTask *task, const YVec3f *target, f32 limit, f32 catchUpRadius);
void Y_Misc_AssignFollowerQueueIndex(char slot);
s8 Y_Misc_GetUnitThinkMode(FldUnit *row);
char Y_Misc_CountHurtMembersNear(char slot);
short Y_Misc_FindPoisonedMemberNear(char slot);
char Y_Misc_FindBestStatusCureMember(void);
s32 Y_Misc_PlanFollowerRoute(KwlnTask *task, s32 startX, s32 startY, YVec3f *position, s8 goalX, s8 goalY);
void Y_Misc_UpdateFollowerFollowMode(KwlnTask *task);
void Y_Misc_RequestFollowerEndGatherReport(char slot, s32 unused);
u32 Y_Misc_IsFollowerOutsideFormationStates(char slot);
void Y_Misc_FindNearestStairsPos(YVec3f *output, char slot);
void Y_Misc_CheckFollowerChestSight(char slot);
void Y_Misc_UpdateFollowerAid(KwlnTask *task);
short Y_Misc_ChooseFollowerCureSkill(char slotA, char slotB);
char Y_Misc_CountMemberBadStatuses(char slot);
short Y_Misc_FindSamarecarmUser(char slotIndex);
short Y_Misc_FindRecarmUser(char slotIndex);
void* Y_Misc_UpdateTreasureFreeProcTask(KwlnTask* task);
void Y_Misc_DestroyTreasureFreeProcTask(KwlnTask *task);
void Y_Misc_SetFollowerMode(char slot, u8 value);
char Y_Misc_GetThinkModeBySlot(char unitSlot);
KwlnTask* Y_Misc_CreateSmapDrawProcTask(KwlnTask *parent, RwV2d scroll);
void Y_Misc_SetSmapDrawVisible(KwlnTask *task, u8 value);
s32 Y_Misc_IsSmapDrawReady(void);
void Y_Misc_SeqCallMap(s32 isRestored, void* seqData);
s32 Y_Misc_SeqExitMap(void);
s32 Y_Misc_SeqCheckMap(void);
void Y_Misc_SetSmapDrawFixedPosition(KwlnTask *task, u8 value);
u32 Y_Misc_GetSmapRoomAnchor(s8 x, s8 y);
void Y_Misc_SetFollowersPaused(s8 value);
void Y_Misc_RequestFollowerSoloBattle(char slot, char enemyRow);
void Y_Misc_UpdateFollowerExploreMode(KwlnTask *task);
void Y_Misc_UpdateFollowerSoloBattleMode(KwlnTask *task);
u32 Y_Misc_CanEngageNearestVisibleFoe(void *unused, char slot);
u32 Y_Misc_SeekingFollowerSeesFoeNearHero(KwlnTask *unused, char slot);
void Y_Misc_UpdateFollowerReport(KwlnTask *task);
s16 Y_Misc_TryCastFollowerHeals(char user, char target, char mode);
void Y_Misc_UpdateFollowerReviveApproach(KwlnTask *task);
KwlnTask* Y_Misc_CreateTreasureFreeProcTask(void *arg);

/* Y_Misc_SetFollowerFormation selects the formation dispatch in
 * Y_Misc_UpdateFollowerFollowMode: gather enters steps 7..9, single file 10..12. */
typedef enum FldFollowerFormation {
    Y_FOLLOWER_FORMATION_GATHER = 0,
    Y_FOLLOWER_FORMATION_SINGLE_FILE = 1
} FldFollowerFormation;

void Y_Misc_SetFollowerFormation(u8 value);

#endif
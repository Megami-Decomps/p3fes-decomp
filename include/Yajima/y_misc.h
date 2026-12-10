#ifndef Y_MISC_H
#define Y_MISC_H

#include "Utils.h"
#include "h_cursor.h"
#include "Yajima/y_misc_internal.h"
#include "Kosaka/Field/k_unit.h"

u32 Y_Misc_GetT0Count();
void Y_Misc_ResetFollowerAndSmapState(void);
void Y_Misc_SetFollowersPausedExcept(char exclude, s32 value);
void FUN_00435370(s8 value);
u32 Y_Misc_IsFollowerInSoloBattle(char slot);
void Y_Misc_LoadSmapTextures(void);
void Y_Misc_DisperseFollowers(void);
void Y_Misc_GatherFollowers(void);
u32 Y_Misc_IsAnyFollowerPaused(void);
void* Y_Misc_UpdateStaireDispProcTask(KwlnTask *task);
void Y_Misc_DestroyStaireDispProcTask(KwlnTask *task);
KwlnTask* Y_Misc_CreateStaireDispProcTask(KwlnTask *parent);
void FUN_00430220(KwlnTask *task, YajimaVec2 position);
void FUN_00430270(RwV4d *output, KwlnTask *task);
void FUN_004302a0(KwlnTask *task);
void FUN_00430630(KwlnTask *task);
void Y_Misc_ResetSmapPartySparkles(char slot);
void* Y_Misc_UpdateSmapMaskDrawTask(KwlnTask* task);
void Y_Misc_DestroySmapMaskDrawTask(KwlnTask *task);
KwlnTask* Y_Misc_CreateSmapMaskDrawTask(KwlnTask *parent, YajimaVec2 position, s8 arg, u8 flag);
void Y_Misc_DestroyNpcThinkProcTask(KwlnTask *task);
u32 FUN_00431880(KwlnTask *task);
u32 Y_Misc_PickFollowerDirectionLeftHand(KwlnTask *task);
u32 Y_Misc_PickFollowerDirectionRightHand(KwlnTask *task);
u32 Y_Misc_PickFollowerDirectionStraightThenRight(KwlnTask *task);
u32 FUN_00432bb0(KwlnTask *task);
u32 Y_Misc_FindFollowerUnvisitedDirection(KwlnTask *task);
void FUN_004332f0(KwlnTask *task);
void FUN_004333d0(KwlnTask *task);
void FUN_004334d0(KwlnTask *task);
s32 FUN_004339d0(KwlnTask *task);
s32 Y_Misc_ExpandFollowerPathSearch(KwlnTask *task);
void FUN_004343d0(KwlnTask *task);
u32 FUN_00434770(KwlnTask* task, f32 reach, f32 threshold, const YVec3f* target);
u32 FUN_00434920(KwlnTask *task, const YVec3f *target, f32 limit, f32 reach);
void FUN_00434c90(char slot);
s8 Y_Misc_GetUnitThinkMode(FldUnit *row);
char FUN_00435440(char slot);
short Y_Misc_FindPoisonedMemberNear(char slot);
char Y_Misc_FindBestStatusCureMember(void);
s32 Y_Misc_PlanFollowerRoute(KwlnTask *task, s32 startX, s32 startY, YVec3f *position, s8 goalX, s8 goalY);
void Y_Misc_UpdateFollowerFollowMode(KwlnTask *task);
void FUN_00437e00(char slot, s32 mode);
u32 FUN_00437e20(char slot);
void FUN_00437e80(YVec3f *output, char slot);
void Y_Misc_CheckFollowerChestSight(char slot);
void FUN_0043a960(KwlnTask *task);
short Y_Misc_ChooseFollowerCureSkill(char slotA, char slotB);
char Y_Misc_CountMemberBadStatuses(char slot);
short Y_Misc_FindSamarecarmUser(char slotIndex);
short Y_Misc_FindRecarmUser(char slotIndex);
void* Y_Misc_UpdateTreasureFreeProcTask(KwlnTask* task);
void Y_Misc_DestroyTreasureFreeProcTask(KwlnTask *task);
void FUN_0043c7a0(char slot, u8 value);
char FUN_0043c7f0(char slot);
KwlnTask* Y_Misc_CreateSmapDrawProcTask(KwlnTask *parent, RwV2d scroll);
void Y_Misc_SetSmapDrawVisible(KwlnTask *task, u8 value);
s32 FUN_0042ba30(void);
void Y_Misc_SeqCallMap(s32 isRestored, void* seqData);
s32 Y_Misc_SeqExitMap(void);
s32 Y_Misc_SeqCheckMap(void);
void Y_Misc_SetSmapDrawFixedPosition(KwlnTask *task, u8 value);
u32 Y_Misc_GetSmapRoomAnchor(s8 x, s8 y);
void Y_Misc_SetFollowersPaused(s8 value);
void FUN_0043a1a0(char slot, char value);
void Y_Misc_UpdateFollowerExploreMode(KwlnTask *task);
void Y_Misc_UpdateFollowerSoloBattleMode(KwlnTask *task);
u32 Y_Misc_FollowerSeesFoe(void *unused, char slot);
u32 FUN_0043a0b0(void *unused, char slot);
void Y_Misc_UpdateFollowerReport(KwlnTask *task);
s16 FUN_0043a9d0(char user, char target, char mode);
void FUN_0043bf50(KwlnTask *task);
KwlnTask* Y_Misc_CreateTreasureFreeProcTask(void *arg);

/* Y_Misc_SetFollowerFormation selects the formation dispatch in
 * Y_Misc_UpdateFollowerFollowMode: gather enters steps 7..9, single file 10..12. */
typedef enum FldFollowerFormation {
    Y_FOLLOWER_FORMATION_GATHER = 0,
    Y_FOLLOWER_FORMATION_SINGLE_FILE = 1
} FldFollowerFormation;

void func_00434f60(u8 value);

#endif
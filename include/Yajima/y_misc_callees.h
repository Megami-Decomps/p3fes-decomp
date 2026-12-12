#ifndef Y_MISC_CALLEES_H
#define Y_MISC_CALLEES_H

#include "Utils.h"
#include "Yajima/y_misc_internal.h"
#include "Event/mt_misc.h"
#include "Kosaka/Field/k_fldFrame.h"
#include "Scene/mt_sceneFunc.h"

/* True prototypes of engine routines y_misc.c calls. */


/* Releases a sprite/effect node handle. */

/* Sets or clears a script event flag. */

/* Message window routines of nmCmdList.c. */
struct BmdHeader;
u8 nmMesWindowOpenCurrent(struct BmdHeader* message);
u32 nmMesWindowQueueCurrentChoice(s32 string);
void nmMesWindowSetCurrentDefaultChoice(u8 flag);
u32 nmMesWindowGetCurrentCursor(void);
s32 nmMesWindowCurrentOpenState(void);
u32 fclDestroyMessage(void);
u32 nmMesWindowLatchChoice(void);
void nmMesWindowUpdateCurrentAndRelease(void);

/* Engine routines called by y_misc.c, y_timeLimit.c (prototypes recovered from call sites). */
RwV3d Y_Misc_FindSmapStairsEntrance(KwlnTask *task);
f32 func_001a5aa0(const void *matrix);
void K_FldFrame_SetEplSlotStatus(void *task, s32 index, u16 value);
KwlnTask* K_FldFrame_CreateCollisMoverTask(KwlnTask* parent, ResrcModelChar* resource);
void K_FldFrame_SetMovePoint(void *task, s32 index, const void *point);
void K_FldFrame_SetMoverUpdateMode(KwlnTask* task, s32 mode);
s32 K_FldFrame_GetMovePointCount(KwlnTask* task);

KwlnTask* K_Encount_FindTaskOfUnit(struct FldUnit* unit);
f32 opTitleSinf(f32 angle);
f32 opTitleCosf(f32 value);
void FUN_00269a10(void *mesh, void *callback);
void MT_Scene_DestroyRes(u16 resTypeId);
int FUN_00524670(u64 left, u8 (*right)[16], u32 size);
void FUN_00524828(void *dst, void *src, int size);
f32 FUN_0052ea18(f32 x, f32 y);

/* Screen mapping: eases a position pair between two endpoints (mode 0 linear, 1 sine, 2 cosine). */
void Y_Misc_EaseVec2(YajimaVec2 *position, char mode, s16 fromX, s16 toX, s16 fromY, s16 toY, s16 frame, s16 duration);
/* The lmap model task (y_misc.c): the model index it shows, its state and the move task slot. */
KwlnTask* Y_Misc_CreateLmapModelProcTask(KwlnTask* parent, s8 modelIdx);
void Y_Misc_SetLmapModelProcLocation(KwlnTask* task, s8 modelIdx);
void Y_Misc_SetLmapModelProcRoute(KwlnTask* task, s8 modelIdx, s8 unk);
void Y_Misc_SetLmapModelProcHighlight(KwlnTask* task, s8 value);
void Y_Misc_ConfirmLmapModelProc(KwlnTask* task);
s8 Y_Misc_IsLmapModelProcBusy(KwlnTask* task);
KwlnTask** Y_Misc_GetLmapMoveTaskSlot(void);

/* Screen mapping offset of a pair of halfword extents (mode 0 half of the first pair, 1 centre between the pairs, 2 difference of the halves). */
YajimaVec2 Y_Misc_GetCenteredOffset(s8 mode, s16 areaWidth, s16 areaHeight, s16 c, s16 d);

/* Eases `from` towards `to` after `time` of `duration` frames (mode 0 linear, 1 sine, 2 cosine); the callee narrows the
 * mode. Retail's callers evaluate the mode before the position operands, i.e. it is the first parameter. */
f32 fclEaseInterpolate(char mode, f32 from, f32 to, f32 time, f32 duration);

/* Distance test of two positions against a radius (retail evaluates the radius last), and the effect cue task of a party unit. */
s16 Y_Misc_ChooseFollowerReviveSkill(char slotA, char slotB);
void Y_StParts_UpdateEneChaseStates(char enemyRow);
void Y_StParts_UpdateEneChaseStatesAlt(char slot);
u32 Y_StParts_ReplanRouteChase(char enemyRow, char partySlot);
void Y_StParts_StepEneAroundTarget(char slot, char target);

/* Field controls and character helpers shared by the party and enemy unit tasks. */
void K_VPad_SetControlFlags(KwlnTask *task, s32 controlFlags);

/* Chase trigger helpers of the field unit control tasks (y_misc.c, y_stparts.c). */
u32 Y_Misc_GetFieldUnitHp(char slot);

/* Map cell helpers (y_misc.c): the dungeon cell anchor index of a cell, and the tile sprite of a party slot. */
void Y_Misc_RevealSmapCells(KwlnTask *task, s32 slot, s8 column, s8 row);

/* Encounter start between a player unit and an enemy row (K_Battle_CreateBattleTask creates the task, K_Encount_JoinBattleTask joins an existing one). */
KwlnTask *K_Battle_CreateBattleTask(KwlnTask *parent, struct FldUnit *pc, struct FldUnit *ec);
u32 K_Encount_JoinBattleTask(KwlnTask *owner, struct FldUnit *pc, struct FldUnit *ec);

/* Field unit work (defined in y_misc.c and y_stparts.c). The slot is a K&R `char` parameter in the definitions, so
 * callers pass it as an int; Y_StParts_RequestEneEngageFollower stores its value byte signed. */
u32 Y_Misc_IsFollowerPaused(int slot);
s32 Y_Misc_IsFollowerFree(int slot);
void Y_StParts_RequestReportFindStair(int slot);
void Y_StParts_RequestReportFindEscape(int slot);
void Y_StParts_RequestReportTired(int slot);
void Y_StParts_RequestReportFindDeath(int slot);
void Y_StParts_RequestReportStartBattle(int slot);
void Y_StParts_RequestReportCatchCold(int slot);

/* Screen sprite tasks (y_misc.c, fclCombineEffect.c players). */
KwlnTask *Y_Misc_CreateTmxDispProcTask(KwlnTask *parent, RwTexture *texture, s8 variant, s8 flag, f32 u, f32 v);
KwlnTask *Y_Misc_CreateTmxDispExProcTaskAutoPriority(KwlnTask *parent, RwTexture *texture, YajimaVec2 position, RwRGBA color, f32 depth,
                       YSpriteRect *size, YSpriteRect *rect, s32 blend);
KwlnTask *Y_Misc_CreateTmxDispExProcTask(KwlnTask *parent, RwTexture *texture, YajimaVec2 position, RwRGBA color, f32 depth,
                       YSpriteRect *size, YSpriteRect *rect, s32 blend);
KwlnTask *Y_Misc_CreateTmxDispExSizedProcTask(KwlnTask *parent, RwTexture *texture, YajimaVec2 position, RwRGBA color, f32 depth, f32 width,
                       f32 height, f32 u1, f32 v1, YSpriteRect *rect);
void Y_Misc_SetTmxDispPosition(KwlnTask *task, YajimaVec2 position);
void Y_Misc_SetTmxDispColor(KwlnTask *task, u8 r, u8 g, u8 b, u8 a);
void Y_Misc_SetTmxDispSize(f32 width, f32 height, KwlnTask *task);
void Y_Misc_SetTmxDispHidden(KwlnTask *task, u8 value);
void Y_Misc_SetTmxDispRenderMode(KwlnTask *task, u8 value);
void Y_Misc_DrawTmxQuad(f32 depth, u32 color, f32 x, f32 y, s32 width, s32 height, RwTexture *texture);

/* Sets the enable byte of every active field unit row. */

/* Minimap cursor and sprite refresh. */
void Y_Misc_UpdateSmapFloorTilePositions(KwlnTask *task);


u32 FUN_001acc30(void *line, void *hitPointDst);

u32 K_Scene_IsBossFloor(void);




void nmMesWindowUpdateCurrentAndRelease(void);

/* nm list library (comuData.c) called through the Yajima NmlistManager view of its context. */
NmlistManager *nmListAllocContext(s32 payloadSize, s32 (*onInsert)(), s32 (*onDestroy)(), s32 (*onCheck)());
NmlistNode *nmListAppendNewNode(NmlistManager *ctx, s32 id, s32 payloadSize);
NmlistNode *nmListFindNodeById(NmlistManager *ctx, NmlistList *list, s32 id);
void nmListDestroyContext(NmlistManager *ctx);
NmlistNode *nmListRemoveAndFreeNode(NmlistManager *ctx, NmlistList *list, NmlistNode *node);
void nmListClear(NmlistManager *ctx, NmlistList *list);

void FUN_00521250(void *destination, const void *source, u32 size);

u32 FUN_00524388(const char *string);

f32 FUN_0052e878(f32 angle);

s32 K_FldFrame_StartEplSlot(KwlnTask *eplTask, void *position);


#endif

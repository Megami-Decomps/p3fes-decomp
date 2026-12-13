#ifndef MT_SCENEFUNC_H
#define MT_SCENEFUNC_H

#include "Utils.h"
#include "Scene/resrcManager.h"

#define MT_ICON_EPL_03 2
#define MT_ICON_EPL_08 7
#define MT_ICON_EPL_18 17

typedef struct KwlnTask KwlnTask;

// Work data of the delayed effect release task.
typedef struct MtSceneEffectTimer
{
    s32 framesLeft;
    void* effect;
} MtSceneEffectTimer;

void* MT_Scene_UpdateIconEplDestroyDellTask(KwlnTask* task);
void MT_Scene_DestroyIconEplDestroyDellTask(KwlnTask* task);

KwlnTask* MT_SceneFunc_CreateTasks();
u32 MT_Scene_IsResMoving(u16 resTypeId);
// Evaluates the cubic Bezier given by the four x, y and z control values at t (0 to 1).
void MT_Scene_EvalCubicBezier(f32 t, f32* x, f32* y, f32* z, f32* outX, f32* outY, f32* outZ);
// Starts the resource's movement along the path block at the given speed; the last argument loops it.
u32 MT_Scene_BeginResPathAnimById(u16 resTypeId, ResrcPathBlock* path, f32 speed, u32 loop);
u32 MT_Scene_SetResFootsteps(u16 resId, u8 mode, u8 cueSlot, u16 period, u16 delay);
u32 MT_Scene_BeginResFadeById(u16 resTypeId, u8 targetAlpha, u32 duration, u32 specialTransparency);
u32 MT_Scene_BeginCameraFovById(u16 resId, f32 target, u32 duration);
u32 MT_Scene_ChangeResMotion(Resrc* res, u32 slot, u32 animId, u32 blendFrames, u32 loop, s32 startFrame, f32 speed);
u32 MT_Scene_QueueResMotion(Resrc* res, u32 slotIdx, u32 animId, u32 blendFrames, u32 loop, s32 startFrame, f32 speed);
void MT_Scene_LinkCameraRes(u16 resId, u16 value, f32 scalar);
u32 MT_Scene_SetResVisibleById(u16 resTypeId, int enabled);
u32 MT_Scene_QueueResMotionById(u16 resId, u32 slotIdx, u32 animId, u32 blendFrames, u32 loop, s32 startFrame, f32 speed);
const u32* Comu_GetRankExpThresholds(int index);
u8 Comu_GetLinkTable7EValue(int linkId);
u32 Comu_IsSequenceIdle(void);
u32 MT_Scene_BeginResScaleById(u16 resId, RwV3d* target, u32 duration);
u32 MT_Scene_StopResAnimsById(u16 resId);
u32 MT_Scene_SetResRenderTexShadowModeById(u16 resTypeId, int enabled);
void MT_Scene_UnlinkCameraRes(u16 resId);
void MT_Scene_StartShake(s32 first, s32 second);
void MT_Scene_StopShake(void);
void Comu_AdvanceReverseCountdowns(void);
void Comu_ClearLinkCalledFlags(void);
void Comu_StartFieldEventSeq(u32 value0, u32 variantId, u32 value2);

u32 MT_Scene_SetModelIconById(u16 resTypeId,u32 iconIndex);

u32 MT_Scene_SetActiveCameraRes(u16 resId);

u32 Comu_FindEventCue(u32 id, u32 variant, s32 subVariant);

KwlnTask* Comu_StartSiteibiEventProcedure(u32 handle,u32 value);

u32 Comu_GetLinkEventKind(s32 socialLink);

u32 Comu_FindDayEventByDate(u32 first, u32 second, s32* outIndex);

void MT_Scene_GetAngleDelta(float *from,float *to,float *deltaOut);

#endif
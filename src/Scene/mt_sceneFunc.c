#include "Kosaka/Field/k_fldFrame.h"
#include "Main/admini.h"
#include "h_snd.h"
#include "Script/scrScriptProcess.h"
#include "Kosaka/k_view.h"
#include "Kosaka/k_assert.h"
#include "temporary.h"
#include "temporary.h"
#include "include_asm.h"
#include "Scene/mt_sceneFunc.h"
#include "Scene/mt_scene.h"
#include "Graphics/Effect/effMisc.h"
#include "comuSasoiData.h"
#include "comuSasoi.h"
#include "comuTimerSequence.h"
#include "datCalendarCondition.h"
#include "Scene/resrcManager.h"
#include "Graphics/Model/mdlManager.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "libm.h"
#include "h_cdvd.h"
#include "Graphics/Model/mdlEffect.h"
#include "Event/Comu/comuFunction.h"
#include "Main/datSocialLink.h"
#include "Event/Fcl/fclCombineTypes.h"
#include "Script/scrTraceCode.h"
#include "g_flags.h"
#include "Kernel/Kwln/kwln.h"
#include "datCalendar.h"
#include "Kosaka/Field/k_shadow.h"
#include "Main/g_data.h"
#include "pcId.h"
#include "GameIds/socialLinkIds.h"
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */
extern u16 sSceneShakeEnabled;
extern s16 sSceneShakeFrames;
extern u16 sSceneShakeStrengthX;
extern u16 sSceneShakeStrengthY;

typedef int (*code)(...);
typedef u32 undefined3;
typedef u32 int3;
#define CONCAT13(a,b) ((((u32)(a) & 0xffu) << 24) | ((u32)(b) & 0x00ffffffu))
#ifndef CONCAT44
#define CONCAT44(hi,lo) ((((u64)(hi)) << 32) | (u32)(lo))
#endif
#ifndef ABS
#define ABS(x) ((x) < 0 ? -(x) : (x))
#endif
extern const RwV3d sSceneFloorNormal __attribute__((aligned(8)));
/* Axis constants copied by MT_Scene_OffsetPointByRotation. */
// Provisional name: `Forward` is the reading of the unrotated vector; the bytes only say +Z
extern const RwV3d sOffsetPointForward __attribute__((aligned(8)));
extern const RwV3d sOffsetPointAxisX __attribute__((aligned(8)));
extern const RwV3d sOffsetPointAxisY __attribute__((aligned(8)));
extern const RwV3d sOffsetPointAxisZ __attribute__((aligned(8)));
extern const RwV3d sDirectionYawReference;
// Provisional name: the name follows the filler and the index; the 25-slot count and the 'icon effect' wording come from the path table, and the object was only seen at boot
extern HCdvd* gMtSceneIconEffectFiles[];

 

extern const char* const gMtSceneIconEffectPaths[26]; // 25 paths followed by a NULL entry


// Event flag test: nonzero when the flag is set (mt_misc.c).
extern f64 acos(f64 value);
void MT_Scene_StopShake(void);
void MT_Scene_DrawEffectsSorted(Resrc* head);
void mdlEffectFlushInLayer(Model* effect, s32 layer);
void MT_Scene_UpdateShake(void);
void MT_Scene_ApplyCameraResource(ResrcType07* res);

/* Stack-built path description handed to MT_Scene_SampleCurve: a segment
 * count byte, then the curve control points and weights, then the two
 * floats the sampler writes back. */
typedef RwV3d ScenePathPoint;
typedef struct ScenePath
{
  s8 count;
  u8 pad01[3];
  ScenePathPoint points[1];
} ScenePath;

typedef struct ScenePathSample
{
    s8 segmentCount;        // 0x000
    u8 pad001[3];
    f32 points[25][3];      // 0x004..0x12f. Catmull-Rom control points
    f32 outX;               // 0x130
    f32 outY;               // 0x134
} ScenePathSample;

typedef struct SceneInterpWork SceneInterpWork;
struct SceneInterpWork
{
  u8 pad0[0x10];
  float value10;
  float value14;
  float value18;
  u8 pad1[0xc];
  u32 flags28;
  u8 pad2[0x38];
  float value64;
  float value68;
  float value6c;
  float value70;
  float value74;
  float value78;
  u8 value7c;
  u8 value7d;
  u8 pad3[2];
  u32 value80;
  u32 value84;
};



/* Region 0x390000-0x3CFFFF recovered prototypes */
void* MT_SceneFunc_UpdateSceneMngTask(KwlnTask* sceneMngTask);
void MT_SceneFunc_DestroySceneMngTask(KwlnTask* sceneMngTask);
void* MT_SceneFunc_UpdateSceneMngDrawTask(KwlnTask* sceneMngDrawTask);
KwlnTask* MT_SceneFunc_CreateTasks();
u32 MT_Scene_BeginResPathAnim(Resrc* res, ResrcPathBlock* path, f32 speed, u32 loop);
u32 MT_Scene_BeginResPathAnimById(u16 resTypeId, ResrcPathBlock* path, f32 speed,
                                  u32 loop);
u32 MT_Scene_BeginResScaleById(u16 resId, RwV3d* target, u32 duration);
u32 MT_Scene_BeginResFade(Resrc* res, u8 targetAlpha, u32 duration, u32 specialTransparency);
u32 MT_Scene_StopResAnimsById(u16 resId);
extern f64 FUN_00530da0(f32 value);

// Note: MT_SceneFunc_LoadIconEffects keeps an absolute table base in retail.

u32 MT_Scene_SetResActive(Resrc* res,int enabled);
void MT_Scene_UpdateRes(Resrc* res);
u32 MT_Scene_GetFloorMaterial(const RwV3d* position);
u32 MT_Scene_SetModelIcon(Resrc* res, u32 iconIndex);
u32 MT_Scene_SetModelIconById(u16 resTypeId,u32 iconIndex);
u32 MT_Scene_SetResRenderTexShadowMode(Resrc* res, int enable);
u32 MT_Scene_SetResRenderTexShadowModeById(u16 resTypeId,int enable);
void MT_Scene_UnlinkCameraRes(u16 resId);

void MT_Scene_GetCameraResPosition(RwV3d* outVec, ResrcType07* cameraRes, f32 distance);
void MT_Scene_WrapObjectAngles(int object);
void MT_Scene_GetAngleDelta(float *from,float *to,float *deltaOut);
extern void MT_Scene_GetAngleDelta(float *from, float *to, float *deltaOut);
void MT_Scene_GetDirectionYaw(const float *direction,float *angles);
void MT_Scene_SampleCurve(ScenePathSample* path, float t, float* out);
float MT_Scene_EvalEasing(u32 easeMode,float length,float elapsed);
float MT_Scene_GetCurveSegmentLength(float t0,float t1,float *cx,float *cy,
                  float *cz,float *start,float *end);
float MT_Scene_GetCurveLength(ScenePath* path);
float MT_Scene_SamplePath(char *pathData,float elapsedDistance,float totalDistance,float *position,float *rotation);
/* Retail call: MT_Scene_ChangeResMotion + 0x160. */
// Retail animation helpers use the model/slot/id widths directly.
/* Retail calls: FUN_003bc220 + 0x1e8, + 0x494. */
/* Retail calls: FUN_003bbd40 + 0x0ac, + 0x178; FUN_003bc220 + 0x110, + 0x138, + 0x2a0, + 0x2d8, + 0x3e0, + 0x408; MT_Scene_GetCurveLengthLimited + 0x0e0, + 0x118. */
/* Retail call: MT_Scene_EvalEasing + 0x0d4. */
/* Retail call: FUN_003bc0e0 + 0x0d8. */
s32 MT_Scene_GetShakeOffset(RwV2d* offset);
void MT_Scene_UpdateShake(void);
void MT_Scene_StopShake(void);
int MT_Scene_CompareEffectDistance(const void* lhsSlot, const void* rhsSlot);
void MT_Scene_DrawEffectsSorted(Resrc* head);
// Icon textures loaded for the scene menu (indexed like gMtSceneIconEffectPaths).
void* MT_Scene_FindIconEffectData(u32 iconIndex);

/* Region call-cast macros */





/* Starts a Bezier path animation of a resource (speed, optional loop). */
// FUN_003B88C0
u32 MT_Scene_BeginResPathAnim(Resrc* res, ResrcPathBlock* path, f32 speed, u32 loop)
{
    if (res == NULL) {
        return 0;
    }

    res->flags |= RESRC_FLAG_MOVING;
    res->flags &= ~RESRC_FLAG_PATH_LOOP;
    if (loop == 1) {
        res->flags |= RESRC_FLAG_PATH_LOOP;
    }
    res->moveSpeed = speed;
    res->moveMode = 2;
    res->moveElapsed.distance = 0.0f;
    if (res->ownedData == NULL) {
        res->ownedData = RwMalloc(sizeof(ResrcPathBlock), 0x40000);
        if (res->ownedData == NULL) {
            K_Assert("mt_sceneFunc.c", 0x23b);
        }
    }
    *(ResrcPathBlock*)res->ownedData = *path;
    res->moveParam.length = MT_Scene_GetCurveLength((ScenePath*)res->ownedData);
    printf("path bezier max kyori = %f \n", FUN_00530da0(res->moveParam.length));
    return 1;
}
// FUN_003B89F0
u32 MT_Scene_BeginResPathAnimById(u16 resTypeId, ResrcPathBlock* path, f32 speed,
                                  u32 loop)
{
    Resrc* res;
    u32 result;

    res = MT_Scene_GetRes(resTypeId);
    if (res != NULL)
    {
        result = MT_Scene_BeginResPathAnim(res, path, speed, loop);
    }
    else
    {
        result = 0;
    }
    return result;
}

// FUN_003B8A60
u8 MT_Scene_BeginResRotate(Resrc* res, RwV3d* target, u32 duration, u8 mode)
{
    RwV3d values;

    values = *target;
    if (res == NULL) {
        return 0;
    }
    MT_Scene_WrapObjectAngles((int)res);
    MT_Scene_WrapAngles((float*)&values);
    res->flags |= RESRC_FLAG_ROTATING;
    res->rotFrom = res->rotation;
    res->rotTo = values;
    res->rotState = 0;
    res->rotMode = mode;
    res->rotDuration = duration;
    res->rotElapsed = 0;
    return 1;
}

// FUN_003B8B30
u32 MT_Scene_BeginResRotateById(u16 resId, RwV3d* rotation, u32 duration, u8 mode)
{
    Resrc* res;
    RwV3d values;
    u32 result;

    res = MT_Scene_GetRes(resId);
    if (res == NULL) {
        result = 0;
    }
    else {
        // The same body is expanded here; retail keeps its own NULL test after the copy.
        values = *rotation;
        if (res == NULL) {
            result = 0;
        }
        else {
            MT_Scene_WrapObjectAngles((int)res);
            MT_Scene_WrapAngles((float*)&values);
            res->flags |= RESRC_FLAG_ROTATING;
            res->rotFrom = res->rotation;
            res->rotTo = values;
            res->rotState = 0;
            res->rotMode = mode;
            res->rotDuration = duration;
            res->rotElapsed = 0;
            result = 1;
        }
    }
    return result;
}
// FUN_003B8C30
u32 MT_Scene_BeginResScaleById(u16 resId, RwV3d* target, u32 duration)
{
    Resrc* res;
    u32 result;

    res = MT_Scene_GetRes(resId);
    if (res == NULL) {
        result = 0;
    }
    else if (res == NULL) {
        result = 0;
    }
    else {
        res->flags |= RESRC_FLAG_SCALING;
        res->scaleAnim.from = res->scale;
        res->scaleAnim.to = *target;
        res->scaleAnim.duration = duration;
        res->scaleAnim.elapsed = 0;
        result = 1;
    }
    return result;
}
 
/* Starts a timed alpha fade of an NPC model or effect resource. */
// FUN_003B8CE0
u32 MT_Scene_BeginResFade(Resrc* res, u8 targetAlpha, u32 duration, u32 specialTransparency)
{
    RwRGBA modelColor;
    RwRGBA effectColor;
    u8 alpha;

    if (res == NULL) {
        return 0;
    }
    switch (RESRC_GET_TYPE(res->resTypeId)) {
    case RESRC_TYPE_MODELNPC:
        modelColor = *mdlGetColor(((ResrcModelNpc*)res)->mdl);
        alpha = modelColor.a;
        if (specialTransparency == 1) {
            res->fadeFlag = 1;
        }
        else {
            res->fadeFlag = 0;
        }
        break;
    case RESRC_TYPE_06:
        mdlEffectGetPackedColor(((ResrcEffect*)res)->handle, &effectColor);
        alpha = effectColor.a;
        break;
    default:
        return 0;
    }
    res->flags |= RESRC_FLAG_FADING;
    res->fadeValue = alpha;
    res->fadeTarget = targetAlpha;
    res->fadeDuration = duration;
    res->fadeElapsed = 0;
    return 1;
}
// FUN_003B8E10
u32 MT_Scene_BeginResFadeById(u16 resTypeId, u8 targetAlpha, u32 duration,
                                  u32 specialTransparency)
{
    Resrc* res;
    u32 result;

    res = MT_Scene_GetRes(resTypeId);
    if (res != NULL)
    {
        result = MT_Scene_BeginResFade(res, targetAlpha, duration, specialTransparency);
    }
    else
    {
        result = 0;
    }
    return result;
}
/* Starts a timed change of a camera resource's field of view. */
// FUN_003B8E80
u32 MT_Scene_BeginCameraFovById(u16 resId, f32 target, u32 duration)
{
    ResrcType07* res;
    u32 result;

    res = (ResrcType07*)MT_Scene_GetRes(resId);
    if (res == NULL) {
        result = 0;
    }
    else if (res == NULL) {
        result = 0;
    }
    else {
        if (RESRC_GET_TYPE(res->base.resTypeId) != 7) {
            result = 0;
        }
        else {
            res->base.flags |= RESRC_FLAG_SCALAR;
            res->base.scalarFrom = res->fov;
            res->base.scalarTo = target;
            res->base.scalarDuration = duration;
            res->base.scalarElapsed = 0;
            result = 1;
        }
    }
    return result;
}
/* Stops every running move / rotate / scale / fade / scalar animation of a resource. */
// FUN_003B8F30
u32 MT_Scene_StopResAnimsById(u16 resId)
{
    Resrc* res;
    u32 result;

    res = MT_Scene_GetRes(resId);
    if (res == NULL) {
        result = 0;
    }
    else if (res == NULL) {
        result = 0;
    }
    else {
        res->flags &= ~RESRC_FLAG_MOVING;
        res->flags &= ~RESRC_FLAG_ROTATING;
        res->flags &= ~RESRC_FLAG_SCALING;
        res->flags &= ~RESRC_FLAG_PATH_LOOP;
        res->flags &= ~RESRC_FLAG_SCALAR;
        res->flags &= ~RESRC_FLAG_UNK_0800;
        res->flags &= ~RESRC_FLAG_UNK_1000;
        res->flags &= ~RESRC_FLAG_MOTION_QUEUED;
        res->flags &= ~RESRC_FLAG_FADING;
        result = 1;
    }
    return result;
}
/* Changes the animation (motion) of a model resource at once. */
// FUN_003B8FF0
u32 MT_Scene_ChangeResMotion(Resrc* res, u32 slot, u32 animId, u32 blendFrames, u32 loop, s32 startFrame, f32 speed)
{
    u32 animFlags;
    Model* mdl;

    if (res == NULL) {
        return 0;
    }
    switch (RESRC_GET_TYPE(res->resTypeId)) {
    case RESRC_TYPE_MODELCHAR:
        mdl = ((ResrcModelChar*)res)->mdl;
        break;
    case RESRC_TYPE_MODELUNK:
        mdl = ((ResrcModelUnk*)res)->mdl;
        break;
    case RESRC_TYPE_MODELNPC:
        mdl = ((ResrcModelNpc*)res)->mdl;
        break;
    case RESRC_TYPE_MODELFLD:
        mdl = ((ResrcModelFld*)res)->mdl;
        break;
    default:
        return 0;
    }
    animFlags = 0;
    if (loop == 1) {
        animFlags |= 1;
    }
    if (mdlAnimEntryIsPlaceholder(mdl, slot, animId) == 0) {
        mdlAnimSetSpeed(mdl, slot, speed);
        mdlAnimSet(mdl, slot, animId, blendFrames, animFlags);
        if (startFrame > 0) {
            mdlAnimSetFrame(mdl, slot, (f32)startFrame);
        }
        printf("motion change hModel=%x,groupno=%d minorno=%d\n", mdl, slot, animId);
    }
    res->flags &= ~RESRC_FLAG_MOTION_QUEUED;
    return 1;
}
// FUN_003B91C0
u32 MT_Scene_ChangeResMotionById(u16 resId, u32 slotIdx, u32 animId, u32 blendFrames, u32 loop, s32 startFrame, f32 speed)
{
    Resrc* res;
    u32 result;

    res = MT_Scene_GetRes(resId);
    if (res != NULL) {
        result = MT_Scene_ChangeResMotion(res, slotIdx, animId, blendFrames, loop, startFrame, speed);
    }
    else {
        result = 0;
    }
    return result;
}
/* Queues a model motion on a character, unknown-model or NPC resource: stores slot, animation id, blend frames, loop, start frame and speed in
 * its queuedAnim request and sets RESRC_FLAG_MOTION_QUEUED; MT_Scene_UpdateRes starts it when the slot's animation has ended. Returns 0 for other
 * resource types. */
// FUN_003B9260
u32 MT_Scene_QueueResMotion(Resrc* res, u32 slotIdx, u32 animId, u32 blendFrames, u32 loop, s32 startFrame, f32 speed)
{
    ResrcQueuedAnim* request;

    if (res == NULL) {
        return 0;
    }
    switch (RESRC_GET_TYPE(res->resTypeId)) {
    case 1:
        request = &((ResrcModelChar*)res)->queuedAnim;
        break;
    case 2:
        request = &((ResrcModelUnk*)res)->queuedAnim;
        break;
    case 3:
        request = &((ResrcModelNpc*)res)->queuedAnim;
        break;
    default:
        return 0;
    }
    res->flags |= RESRC_FLAG_MOTION_QUEUED;
    request->slotIdx = slotIdx;
    request->animId = animId;
    request->blendFrames = blendFrames;
    request->loop = loop;
    request->startFrame = startFrame;
    request->speed = speed;
    return 1;
}

#pragma push
/* Removing this loses MT_Scene_QueueResMotionById (MATCH nd0 -> MISMATCH nd34) - measured W161. */
#pragma opt_rebuildconditionals off
// FUN_003B9320
u32 MT_Scene_QueueResMotionById(u16 resId, u32 slotIdx, u32 animId, u32 blendFrames, u32 loop, s32 startFrame, f32 speed)
{
    Resrc* res;
    u32 result;

    res = MT_Scene_GetRes(resId);
    if (res != NULL) {
        result = MT_Scene_QueueResMotion(res, slotIdx, animId, blendFrames, loop, startFrame, speed);
    }
    else {
        result = 0;
    }
    return result;
}

#pragma pop
/* measured: MT_Scene_SetResMotionSlot nd 29 -> 0 with an early missing-resource exit
 * and lifetimes enabled, which keeps the second lookup result in v0 until tested. */
#pragma push
#pragma opt_lifetimes on
/* Event / script helper: for an NPC resource id applies the motion given by its parameters at once (looping when
 * `motion` is -1) and otherwise also queues a following motion (MT_Scene_QueueResMotion) that starts when the first
 * one ends. */
// FUN_003B93C0
void MT_Scene_SetResMotionSlot(u32 resId, short slot, short animId, short motion,
                               short loop)
{
    Resrc* res;
    u16 id;
    s32 motionId;

    id = (u16)RESRC_MAKE_TYPEID((u16)resId, RESRC_TYPE_MODELNPC);

    motionId = motion;
    if (motionId == -1)
    {
        res = MT_Scene_GetRes(id);
        if (res == NULL)
        {
            return;
        }
        MT_Scene_ChangeResMotion(res, 0, slot, animId, 1, 0, 1.0f);
        return;
    }

    res = MT_Scene_GetRes(id);
    if (res != NULL)
    {
        MT_Scene_ChangeResMotion(res, 0, slot, animId, 0, 0, 1.0f);
    }

    res = MT_Scene_GetRes(id);
    if (res != NULL)
    {
        MT_Scene_QueueResMotion(res, 0, motionId, loop, 1, 0, 1.0f);
    }
}
#pragma pop

// FUN_003B9500
u32 MT_Scene_SetResActive(Resrc* res, int enabled)
{
    u32 result;

    if (res == NULL)
    {
        result = 0;
    }
    else
    {
        if (enabled == 1)
        {
            res->flags |= RESRC_FLAG_VISIBLE;
        }
        else
        {
            res->flags &= ~RESRC_FLAG_VISIBLE;
        }
        result = 1;
    }
    return result;
}

// FUN_003b9550


u32 MT_Scene_SetResActiveById(u16 resTypeId,int enabled)



{
  Resrc* res;

  res = MT_Scene_GetRes(resTypeId);

  if (res != 0) {
    return (MT_Scene_SetResActive)(res,enabled);
  }

  return 0;
}
static inline u32 resrcIsMoving(const Resrc* res)
{
    u32 result;
    if (res == NULL) {
        result = 0;
    } else if ((res->flags & RESRC_FLAG_MOVING) != 0) {
        result = 1;
    } else {
        result = 0;
    }
    return result;
}

/* The ID lookup and the inlined pointer query each check for a missing resource. */
// FUN_003B95A0
u32 MT_Scene_IsResMoving(u16 resTypeId)
{
    Resrc* res;

    res = MT_Scene_GetRes(resTypeId);
    if (res == NULL) {
        return 0;
    }
    return resrcIsMoving(res);
}


/* Test whether a movement step has not yet reached its destination, including unordered distances. */
static inline s32 sceneUpdateStepContinues(f32 distance, f32 step)
{
    return !(distance <= step);
}

/* Compute the displacement between two resource positions. */
static inline void sceneUpdateDifference(RwV3d* out, const RwV3d* end, const RwV3d* start)
{
    out->x = end->x - start->x;
    out->y = end->y - start->y;
    out->z = end->z - start->z;
}

/* Play the footstep sound of the terrain under the resource and cycle its four-note sequence. */
static inline void sceneUpdateFootstep(Resrc* res)
{
    s32 terrain = MT_Scene_GetFloorMaterial(&res->position);
    ResrcFootsteps* foot = &res->footsteps;
    s16 stream = foot->stream;
    s16 sound = foot->sequence + terrain * 4;

    sdkSndStartStream(HSND_BANK_COMMON_SE, stream, 1, sound);
    foot->sequence++;
    if (foot->sequence >= 4) {
        foot->sequence = 0;
    }
}

/* Per-frame update of one scene resource: advances `frames` steps (1 per call, skipFrames when RESRC_FLAG_SKIP is set, 0 while the paused flag 8
 * is set) of its linear, eased or Bezier-path move, its rotation (wrapped to 0..360), its scale and its opacity fade (character and effect
 * colours), the type-7 (camera) scalar animation, the queued model motion and the footstep sound sequence. */
// FUN_003B9610
void MT_Scene_UpdateRes(Resrc* res)
{
    s32 frames = 0;

    if (res == NULL) {
        return;
    }
    if (res->flags & RESRC_FLAG_SKIP) {
        frames = res->skipFrames;
        res->flags &= ~RESRC_FLAG_SKIP;
        res->skipFrames = 0;
    } else if (!(res->flags & RESRC_FLAG_DIRTY)) {
        frames = 1;
    }
    if (frames < 0) {
        frames = 0;
    }

    if (res->flags & RESRC_FLAG_MOVING) {
        RwV3d end = res->moveTo;
        RwV3d current = res->position;
        RwV3d delta;
        RwV3d unit;
        RwV3d position;
        RwV3d rotation;

        if (res->moveMode == 0) {
            f32 length;
            s32 remaining;
            sceneUpdateDifference(&delta, &end, &current);
            length = RwV3dLength(&delta);
            remaining = frames;
            do {
                if (!sceneUpdateStepContinues(length, res->moveSpeed)) {
                    res->position = end;
                    res->flags &= ~RESRC_FLAG_MOVING;
                    printf("move idou end=%d\n", res->flags);
                    break;
                }
                RwV3dNormalize(&unit, &delta);
                if (remaining > 0) {
                    res->position.x += unit.x * res->moveSpeed;
                    res->position.y += unit.y * res->moveSpeed;
                    res->position.z += unit.z * res->moveSpeed;
                }
                remaining--;
            } while (remaining > 0);
            MT_Scene_ApplyResTransform(res, &res->position, NULL, NULL);
        } else if (res->moveMode == 1) {
            sceneUpdateDifference(&delta, &end, &res->moveFrom);
            if (res->moveParam.duration == 0) {
                res->position = end;
                res->flags &= ~RESRC_FLAG_MOVING;
                printf("move length0  end=%d\n", res->flags);
            } else {
                u32 ease;
                delta.x /= (f32)res->moveParam.duration;
                delta.y /= (f32)res->moveParam.duration;
                delta.z /= (f32)res->moveParam.duration;
                ease = res->moveFlag;
                switch (ease) {
                case MT_SCENE_EASE_LINEAR:
                    res->position.x = delta.x * (f32)res->moveElapsed.frames + res->moveFrom.x;
                    res->position.y = delta.y * (f32)res->moveElapsed.frames + res->moveFrom.y;
                    res->position.z = delta.z * (f32)res->moveElapsed.frames + res->moveFrom.z;
                    break;
                case MT_SCENE_EASE_CURVE_1: case MT_SCENE_EASE_CURVE_2: case MT_SCENE_EASE_CURVE_3: case MT_SCENE_EASE_CURVE_4: case MT_SCENE_EASE_CURVE_5: {
                    f32 amount = MT_Scene_EvalEasing(ease, (f32)res->moveParam.duration, (f32)res->moveElapsed.frames);
                    res->position.x = res->moveFrom.x + delta.x * amount;
                    res->position.y = res->moveFrom.y + delta.y * amount;
                    res->position.z = res->moveFrom.z + delta.z * amount;
                    break;
                }
                }
                if (res->moveElapsed.frames >= res->moveParam.duration) {
                    res->position = end;
                    res->flags &= ~RESRC_FLAG_MOVING;
                } else {
                    res->moveElapsed.frames += frames;
                }
            }
            MT_Scene_ApplyResTransform(res, &res->position, NULL, NULL);
        } else if (res->moveMode == 2) {
            s32 i;
            MT_Scene_SamplePath(res->ownedData, res->moveElapsed.distance, res->moveParam.length, &position.x,
                                &rotation.x);
            if (!(res->moveElapsed.distance < res->moveParam.length)) {
                if (res->flags & RESRC_FLAG_PATH_LOOP) {
                    res->moveElapsed.distance -= res->moveParam.length;
                } else {
                    res->flags &= ~RESRC_FLAG_MOVING;
                }
            }
            res->position = position;
            for (i = 0; i < frames; i++) {
                res->moveElapsed.distance += res->moveSpeed;
            }
            MT_Scene_ApplyResTransform(res, &res->position, NULL, NULL);
            if (!(res->flags & RESRC_FLAG_DIRTY)) {
                res->rotation = rotation;
                MT_Scene_ApplyResTransform(res, NULL, &res->rotation, NULL);
            }
        }
    }
    if (res->flags & RESRC_FLAG_ROTATING) {
        if (res->rotDuration == 0) {
            res->rotation = res->rotTo;
            res->flags &= ~RESRC_FLAG_ROTATING;
            MT_Scene_ApplyResTransform(res, NULL, &res->rotation, NULL);
        } else if (res->rotElapsed == 0) {
            res->rotElapsed += frames;
        } else {
            RwV3d delta;
            RwV3d rotation;
            f32 x;
            f32 y;
            f32 z;
            f32 duration;
            MT_Scene_GetAngleDelta(&res->rotFrom.x, &res->rotTo.x, &delta.x);
            duration = (f32)res->rotDuration;
            x = delta.x / duration;
            y = delta.y / duration;
            z = delta.z / duration;
            switch (res->rotMode) {
            case MT_SCENE_EASE_LINEAR: {
                u32 elapsed = res->rotElapsed;
                rotation.x = res->rotFrom.x + x * (f32)elapsed;
                rotation.y = res->rotFrom.y + y * (f32)elapsed;
                rotation.z = res->rotFrom.z + z * (f32)elapsed;
                break;
            }
            case MT_SCENE_EASE_CURVE_1: case MT_SCENE_EASE_CURVE_2: case MT_SCENE_EASE_CURVE_3: case MT_SCENE_EASE_CURVE_4: case MT_SCENE_EASE_CURVE_5: {
                f32 amount = MT_Scene_EvalEasing(res->rotMode, (f32)res->rotDuration, (f32)res->rotElapsed);
                rotation.x = res->rotFrom.x + x * amount;
                rotation.y = res->rotFrom.y + y * amount;
                rotation.z = res->rotFrom.z + z * amount;
                break;
            }
            }
            res->rotation = rotation;
            if (res->rotElapsed >= res->rotDuration) {
                res->rotation = res->rotTo;
                res->flags &= ~RESRC_FLAG_ROTATING;
            } else {
                res->rotElapsed += frames;
            }
            if (frames != 0) {
                MT_Scene_ApplyResTransform(res, NULL, &res->rotation, NULL);
            }
        }
    }
    MT_Scene_WrapAngles(&res->rotation.x);

    if (res->flags & RESRC_FLAG_SCALING) {
        ResrcScaleAnim* scale = &res->scaleAnim;
        if (scale->duration == 0) {
            res->scale = scale->to;
            res->flags &= ~RESRC_FLAG_SCALING;
            MT_Scene_ApplyResTransform(res, NULL, NULL, &res->scale);
        } else {
            f32 duration = (f32)scale->duration;
            u32 elapsed = scale->elapsed;
            RwV3d result;
            f32 stepX = (scale->to.x - scale->from.x) / duration;
            f32 stepY = (scale->to.y - scale->from.y) / duration;
            f32 stepZ = (scale->to.z - scale->from.z) / duration;
            result.x = scale->from.x + stepX * (f32)elapsed;
            result.y = scale->from.y + stepY * (f32)elapsed;
            result.z = scale->from.z + stepZ * (f32)elapsed;
            res->scale = result;
            if (scale->elapsed >= scale->duration) {
                res->scale = scale->to;
                res->flags &= ~RESRC_FLAG_SCALING;
            } else {
                scale->elapsed += frames;
            }
            if (frames != 0) {
                MT_Scene_ApplyResTransform(res, NULL, NULL, &res->scale);
            }
        }
    }

    if (res->flags & RESRC_FLAG_FADING) {
        u8 alpha;
        if (res->fadeDuration == 0) {
            alpha = res->fadeTarget;
            res->flags &= ~RESRC_FLAG_FADING;
        } else if (res->fadeElapsed >= res->fadeDuration) {
            alpha = res->fadeTarget;
            res->flags &= ~RESRC_FLAG_FADING;
        } else {
            f32 start = (f32)(u32)res->fadeValue;
            f32 end = (f32)(u32)res->fadeTarget;
            f32 delta = (end - start) / (f32)res->fadeDuration;
            alpha = (u8)(start + delta * (f32)res->fadeElapsed);
            res->fadeElapsed += frames;
        }
        switch (RESRC_GET_TYPE(res->resTypeId)) {
        case 3: {
            ResrcModelChar* character = (ResrcModelChar*)res;
            RwRGBA color = *mdlGetColor(character->mdl);
            color.a = alpha;
            if (color.a < 0xFF) {
                if (res->fadeFlag != 0) {
                    mdlSetSpecialTransparency(character->mdl);
                    printf("tokushu trans on\n");
                } else {
                    mdlClearSpecialTransparency(character->mdl);
                }
            } else {
                mdlClearSpecialTransparency(character->mdl);
            }
            mdlSetColor(character->mdl, &color);
            break;
        }
        case 6: {
            ResrcEffect* effect = (ResrcEffect*)res;
            RwRGBA color;
            mdlEffectGetPackedColor(effect->handle, &color);
            color.a = alpha;
            mdlEffectSetPackedColor(effect->handle, &color);
            break;
        }
        }
    }
    if (res->flags & RESRC_FLAG_SCALAR) {
        switch (RESRC_GET_TYPE(res->resTypeId)) {
        case 7: {
            ResrcType07* camera = (ResrcType07*)res;
            s32 duration = res->scalarDuration;
            f32 start = res->scalarFrom;
            f32 end = res->scalarTo;
            s32 elapsed = res->scalarElapsed;
            if (duration <= 0) {
                camera->fov = end;
                res->flags &= ~RESRC_FLAG_SCALAR;
            } else {
                f32 delta = (end - start) / (f32)duration;
                camera->fov = start + delta * (f32)res->moveElapsed.frames;
                if (elapsed >= duration) {
                    camera->fov = end;
                    res->flags &= ~RESRC_FLAG_SCALAR;
                } else {
                    res->scalarElapsed += frames;
                }
            }
            break;
        }
        }
    }

    {
        s32 type = RESRC_GET_TYPE(res->resTypeId);
        if (type == 1) {
            ResrcModelChar* character = (ResrcModelChar*)res;
            s32 i;
            for (i = 0; i < 3; i++) {
                void** slot = &character->effects[i];
                if (*slot != NULL) {
                    mdlEffectCommitAndAdvance(*slot);
                }
            }
        } else if (type == 3) {
            ResrcModelChar* character = (ResrcModelChar*)res;
            s32 i;
            for (i = 0; i < 3; i++) {
                void** slot = &character->effects[i];
                if (*slot != NULL) {
                    mdlEffectCommitAndAdvance(*slot);
                }
            }
        } else if (type == 6) {
            ResrcEffect* effect = (ResrcEffect*)res;
            if (effect->handle != NULL) {
                mdlEffectCommitAndAdvance(effect->handle);
            }
        }
    }
    if (res->flags & RESRC_FLAG_MOTION_QUEUED) {
        ResrcQueuedAnim* request = NULL;
        Model* mdl = NULL;
        switch (RESRC_GET_TYPE(res->resTypeId)) {
        case 1:
            request = &((ResrcModelChar*)res)->queuedAnim;
            mdl = ((ResrcModelChar*)res)->mdl;
            break;
        case 2:
            request = &((ResrcModelUnk*)res)->queuedAnim;
            mdl = ((ResrcModelUnk*)res)->mdl;
            break;
        case 3:
            request = &((ResrcModelChar*)res)->queuedAnim;
            mdl = ((ResrcModelChar*)res)->mdl;
            break;
        }
        if (request != NULL && mdl->animSlots[request->slotIdx].anim.isAnimEnd == 1) {
            MT_Scene_ChangeResMotion(res, request->slotIdx, request->animId, request->blendFrames, request->loop,
                         request->startFrame, request->speed);
            res->flags &= ~RESRC_FLAG_MOTION_QUEUED;
        }
    }
    {
        ResrcFootsteps* foot = &res->footsteps;
        switch (foot->mode) {
        case 0:
            break;
        case 1:
        case 2:
            if (foot->mode == 1) {
                if (!(res->flags & RESRC_FLAG_MOVING)) {
                    foot->mode = 0;
                    sceneUpdateFootstep(res);
                    break;
                }
            } else if (foot->mode == 2) {
                if (!(res->flags & RESRC_FLAG_ROTATING)) {
                    foot->mode = 0;
                    sceneUpdateFootstep(res);
                    break;
                }
            } else {
                break;
            }
            if (frames != 0) {
                if (foot->delay > 0) {
                    foot->delay--;
                } else {
                    if (foot->elapsed == 0) {
                        sceneUpdateFootstep(res);
                    }
                    foot->elapsed++;
                    if (foot->elapsed >= foot->period) {
                        if (foot->period <= 0) {
                            foot->mode = 0;
                        } else {
                            foot->elapsed = 0;
                        }
                    }
                }
            }
            break;
        }
    }
}
/* A typed, 8-byte-aligned source normal gives the retail 8-byte XY copy
 * and separate Z load; the triangle array starts at the next aligned slot. */
// FUN_003BAA70
u32 MT_Scene_GetFloorMaterial(const RwV3d* position)
{
    const u8* indices;
    u32 majorId;
    u32 areaId;
    u32 result;
    struct {
        RwV3d normal;
        const RwV3d* triangle[3] __attribute__((aligned(8)));
    } probe;

    Resrc* resource = MT_Scene_GetResListHead(RESRC_TYPE_21);
    majorId = gMtScene->fldMajorId;
    areaId = gMtScene->fldMinorId;
    if (majorId >= 0x14 && majorId < 0x1d && areaId >= 0x32) {
        areaId -= 0x31;
    }
    indices = sFieldFloorMaterialByArea[majorId];
    if (indices == NULL) {
        return 0;
    }
    result = indices[areaId];
    for (; resource != NULL; resource = resource->next) {
        const ResrcFldHit* hit = (const ResrcFldHit*)resource;
        probe.normal = sSceneFloorNormal;
        probe.triangle[0] = &hit->vertices[0];
        probe.triangle[1] = &hit->vertices[1];
        probe.triangle[2] = &hit->vertices[2];
        if (K_FldFrame_IsPointInTriangle(position, probe.triangle, &probe.normal) == 1) {
            f32 ground = probe.triangle[0]->y;
            f32 height = position->y;
            if (height < ground + 100.0f && height > ground - 100.0f) {
                result = hit->materialId;
                break;
            }
        }
        probe.triangle[0] = &hit->vertices[1];
        probe.triangle[1] = &hit->vertices[2];
        probe.triangle[2] = &hit->vertices[3];
        if (K_FldFrame_IsPointInTriangle(position, probe.triangle, &probe.normal) == 1) {
            f32 ground = probe.triangle[0]->y;
            f32 height = position->y;
            if (height < ground + 100.0f && height > ground - 100.0f) {
                result = hit->materialId;
                break;
            }
        }
    }
    return result;
}
static inline void mtSceneQueueIconRelease(void** slot, void* effect)
{
    MtSceneEffectTimer* timer;

    if (effect != NULL) {
        timer = RwCalloc(1, sizeof(*timer), rwMEMHINTDUR_GLOBAL);
        if (kwlnTaskCreate(NULL, "IconEplDestroyDell", KWLN_PRIO_ICON_EPL_DESTROY, MT_Scene_UpdateIconEplDestroyDellTask, MT_Scene_DestroyIconEplDestroyDellTask, timer) != NULL) {
            timer->framesLeft = 2;
            timer->effect = effect;
        }
        *slot = NULL;
    }
}

/* Sets the emote icon over a character model: loads the icon effect for `iconIndex` into one of the model's two
 * alternating effect slots and queues the replaced effect for release (icon 10 uses a third slot). */
// FUN_003BAC40
u32 MT_Scene_SetModelIcon(Resrc* res, u32 iconIndex)
{
    s32 type;

    if (res == NULL) {
        return 0;
    }
    type = RESRC_GET_TYPE(res->resTypeId);
    if (type == RESRC_TYPE_MODELCHAR) {
        ResrcModelChar* model = (ResrcModelChar*)res;
        u8 icon = iconIndex;
        if (icon == 10) {
            if (model->effects[2] != NULL) {
                mdlEffectStart(model->effects[2]);
                printf("10ban icon reset\n");
            } else {
                void* data = MT_Scene_FindIconEffectData(icon);
                if (data != NULL) {
                    void* effect = mdlEffectCreateFromResource(data);
                    model->effects[2] = effect;
                    K_ASSERT(effect != NULL, 0x69a);
                    printf("10ban icon create\n");
                }
            }
        } else {
            u32 oldSlot;
            u32 newSlot = 1;
            void** slot;
            void* previousEffect;
            void* data;
            if (model->iconSlot == 0) {
                oldSlot = newSlot;
                newSlot = 0;
            } else {
                oldSlot = 0;
            }
            previousEffect = model->effects[oldSlot];
            slot = &model->effects[oldSlot];
            mtSceneQueueIconRelease(slot, previousEffect);
            data = MT_Scene_FindIconEffectData((u8)iconIndex);
            if (data != NULL) {
                model->effects[newSlot] = mdlEffectCreateFromResource(data);
                K_ASSERT(model->effects[newSlot] != NULL, 0x6b3);
            }
            model->iconSlot = model->iconSlot == 0;
        }
    } else if (type == RESRC_TYPE_MODELNPC) {
        ResrcModelNpc* model = (ResrcModelNpc*)res;
        u8 icon = iconIndex;
        if (icon == 10) {
            if (model->effects[2] != NULL) {
                mdlEffectStart(model->effects[2]);
                printf("10ban icon reset\n");
            } else {
                void* data = MT_Scene_FindIconEffectData(icon);
                if (data != NULL) {
                    model->effects[2] = mdlEffectCreateFromResource(data);
                    printf("10ban icon create\n");
                    K_ASSERT(model->effects[2] != NULL, 0x6c8);
                }
            }
        } else {
            u32 oldSlot;
            u32 newSlot = 1;
            s8 previous = model->iconSlot;
            void** slot;
            void* previousEffect;
            void* data;
            if (previous == 0) {
                oldSlot = newSlot;
                newSlot = 0;
            } else {
                oldSlot = 0;
            }
            model->iconSlot = previous == 0;
            previousEffect = model->effects[oldSlot];
            slot = &model->effects[oldSlot];
            mtSceneQueueIconRelease(slot, previousEffect);
            data = MT_Scene_FindIconEffectData((u8)iconIndex);
            if (data != NULL) {
                model->effects[newSlot] = mdlEffectCreateFromResource(data);
                K_ASSERT(model->effects[newSlot] != NULL, 0x6e3);
            }
        }
    } else {
        return 0;
    }
    return 1;
}

// FUN_003BB010


u32 MT_Scene_SetModelIconById(u16 resTypeId,u32 iconIndex)



{

  Resrc *res;


  

  res = MT_Scene_GetRes(resTypeId);

  if (res != 0) {

    return MT_Scene_SetModelIcon(res,iconIndex);

  }

  return 0;

}
// FUN_003BB060


void MT_Scene_SetNpcModelIconById(u16 npcId, u16 value)



{
  Resrc *res;

  

  res = MT_Scene_GetRes(npcId & 0x3ff | 0xc00);

  if (res != 0) {

    MT_Scene_SetModelIcon(res,(u8)(value & 0xff));

  }

  return;

}
/* Switches a character / NPC resource's render-texture shadow between mode 3 and mode 0. */
// FUN_003BB0C0
u32 MT_Scene_SetResRenderTexShadowMode(Resrc* res, int enable)
{
    KwlnTask* task;
    u32 result;

    task = NULL;
    if (res == NULL) {
        result = 0;
    }
    else {
        switch (RESRC_GET_TYPE(res->resTypeId)) {
        case RESRC_TYPE_MODELCHAR:
            task = ((ResrcModelChar*)res)->renderTexShadowTask;
            break;
        case RESRC_TYPE_MODELNPC:
            task = ((ResrcModelNpc*)res)->renderTexShadowTask;
            break;
        default:
            break;
        }
        if (task == NULL) {
            result = 0;
        }
        else {
            if (enable == 1) {
                K_FldShadow_SetRenderTexMode(task, 3);
            }
            else {
                K_FldShadow_SetRenderTexMode(task, 0);
            }
            result = 1;
        }
    }
    return result;
}
// Provisional name: 'ById' forwarder: MT_Scene_GetRes(id) then the setter; the shadow mode values 3 / 0 have no retail names
// FUN_003BB180


u32 MT_Scene_SetResRenderTexShadowModeById(u16 resTypeId,int enable)
{
  Resrc *res;

  res = MT_Scene_GetRes(resTypeId);
  if (res != 0) {
    return (MT_Scene_SetResRenderTexShadowMode)(res,enable);
  }

  return 0;
}
/* Sets up the periodic footstep sounds of a moving or rotating resource. */
// FUN_003BB1D0
u32 MT_Scene_SetResFootsteps(u16 resId, u8 mode, u8 stream, u16 period, u16 delay)
{
    Resrc* res;
    ResrcFootsteps* footsteps;
    u32 result;

    res = MT_Scene_GetRes(resId);
    if (res == NULL) {
        result = 0;
    }
    else if (res == NULL) {
        result = 0;
    }
    else {
        footsteps = &res->footsteps;
        memset(footsteps, 0, 10);
        footsteps->mode = mode;
        footsteps->sequence = 0;
        footsteps->stream = stream;
        footsteps->period = period;
        footsteps->delay = delay;
        result = 1;
    }
    return result;
}
/* Makes one camera (type-7) resource the active one. */
// FUN_003BB280
u32 MT_Scene_SetActiveCameraRes(u16 resId)
{
    ResrcType07* res;
    ResrcType07* other;
    u32 result;

    res = (ResrcType07*)MT_Scene_GetRes(resId);
    if (res == NULL) {
        result = 0;
    }
    else if (res == NULL) {
        result = 0;
    }
    else {
        if (RESRC_GET_TYPE(res->base.resTypeId) != 7) {
            result = 0;
        }
        else {
            for (other = (ResrcType07*)MT_Scene_GetResListHead(RESRC_TYPE_CAMERA); other != NULL; other = (ResrcType07*)other->base.next) {
                other->isActive = 0;
            }
            result = 1;
            res->isActive = result;
        }
    }
    return result;
}

// FUN_003BB340
void MT_Scene_ClearActiveCameraRes(void)
{
    Resrc* res;

    for (res = MT_Scene_GetResListHead(RESRC_TYPE_CAMERA); res != NULL; res = res->next) {
        ((ResrcType07*)res)->isActive = 0;
    }
}
// FUN_003BB390
void MT_Scene_LinkCameraRes(u16 cameraResId, u16 targetResId, f32 distance)
{
    Resrc* res;

    if (RESRC_GET_TYPE(cameraResId) == RESRC_TYPE_CAMERA && (res = MT_Scene_GetRes(cameraResId)) != NULL) {
        ((ResrcType07*)res)->followResId = targetResId;
        ((ResrcType07*)res)->followDistance = distance;
    }
}
// FUN_003BB400
void MT_Scene_UnlinkCameraRes(u16 cameraResId)
{
    Resrc* res;

    if (RESRC_GET_TYPE(cameraResId) == RESRC_TYPE_CAMERA && (res = MT_Scene_GetRes(cameraResId)) != NULL) {
        ((ResrcType07*)res)->followResId = 0;
        ((ResrcType07*)res)->followDistance = 0;
    }
}
/* measured: retail loads the second axis field by field, so propagation stays off and the
 * axis2 components are held in named temporaries. */
#pragma push
#pragma opt_propagation off
/* Writes the point that lies `scale` units behind `input` along the direction obtained by rotating a reference vector
 * by the X, Y and Z angles (degrees): the position of a camera that looks at `input` with that orientation from that
 * distance. */
// FUN_003BB450
void MT_Scene_OffsetPointByRotation(float *input, float scale, float angleX, float angleY,
                 float angleZ, float *result)
{
  RwV3d axis0 __attribute__((aligned(8)));
  RwV3d transformed;
  RwV3d source;
  RwV3d output;
  RwV3d axis1 __attribute__((aligned(8)));
  RwV3d axis2 __attribute__((aligned(8)));
  RwV3d axis3 __attribute__((aligned(8)));
  RwMatrix matrix;
  RwV3d *axisPointer;

  axis0 = sOffsetPointForward;
  axis1 = sOffsetPointAxisX;
  axisPointer = &axis2;
  axis2 = sOffsetPointAxisY;
  axis3 = sOffsetPointAxisZ;

  matrix.at.z = 1.0f;
  matrix.up.y = 1.0f;
  matrix.right.x = 1.0f;
  matrix.up.x = 0.0f;
  matrix.right.z = 0.0f;
  matrix.right.y = 0.0f;
  matrix.at.y = 0.0f;
  matrix.at.x = 0.0f;
  matrix.up.z = 0.0f;
  matrix.pos.z = 0.0f;
  matrix.pos.y = 0.0f;
  matrix.pos.x = 0.0f;
  matrix.flags |= rwMATRIXINTERNALIDENTITY | rwMATRIXTYPEORTHONORMAL;

  RwMatrixRotate(&matrix, axisPointer, angleY, 1);
  RwMatrixRotate(&matrix, &axis1, angleX, 1);
  RwMatrixRotate(&matrix, &axis3, angleZ, 1);
  RwV3dTransformVector(&transformed, &axis0, &matrix);

  source = *(RwV3d *)input;
  output.x = source.x - transformed.x * scale;
  output.y = source.y - transformed.y * scale;
  output.z = source.z - transformed.z * scale;
  *(RwV3d *)result = output;
}
#pragma pop
/* Computes the position of a camera (type-7) resource into outPosition: its own position, or, when a link target (value10c) is set, the target's
 * position pulled back 15 units along its facing, then offset by `distance` along the camera rotation (MT_Scene_OffsetPointByRotation). */
// Provisional name: 'Position' vs the helper's meaning of `scale` (offset along the camera rotation)
// FUN_003BB620
void MT_Scene_GetCameraResPosition(RwV3d *outPosition, ResrcType07* cameraRes, float distance)
{
  RwV3d base;
  RwV3d axis;
  RwV3d output;
  RwV3d direction;
  RwV3d normalized;
  Resrc* linkTarget;

  base = cameraRes->base.position;
  axis = cameraRes->base.rotation;
  if (cameraRes->followResId != 0) {
    linkTarget = MT_Scene_GetRes(cameraRes->followResId);
    if (linkTarget != NULL) {
      base.x = linkTarget->position.x;
      base.y = linkTarget->position.y;
      base.z = linkTarget->position.z;
      distance = cameraRes->followDistance;
      {
        RwMatrix matrix = MT_Scene_BuildResMatrix(&base, &axis);
        direction = matrix.right;
      }
      RwV3dNormalize(&normalized, &direction);
      base.x = base.x - 15.0f * normalized.x;
      base.z = base.z - 15.0f * normalized.z;
    }
  }
  MT_Scene_OffsetPointByRotation(&base.x, distance, axis.x, axis.y, axis.z, &output.x);
  *outPosition = output;
}

extern RwFrame* func_004cb930(RwFrame* frame);

/* measured: MT_Scene_ApplyCameraResource nd 6 -> 0 with opt_propagation off (stage the camera position before storing). */
#pragma push
#pragma opt_propagation off
// FUN_003BB7A0
void MT_Scene_ApplyCameraResource(ResrcType07* res)
{
    static const RwV3d defaultYawAxis __attribute__((aligned(8))) = {0.0f, 1.0f, 0.0f};
    static const RwV3d defaultPitchAxis __attribute__((aligned(8))) = {1.0f, 0.0f, 0.0f};
    static const RwV3d defaultRollAxis __attribute__((aligned(8))) = {0.0f, 0.0f, 1.0f};
    RwV3d position;
    RwV3d yawAxis __attribute__((aligned(8)));
    RwV3d pitchAxis __attribute__((aligned(8)));
    RwV3d rollAxis __attribute__((aligned(8)));
    RwV2d shake;
    RwV3d shift;
    RwCamera* camera;
    RwFrame* frame;
    RwMatrix* matrix;
    f32 x;
    f32 y;
    f32 z;

    camera = kwlnGetMainCamera();
    yawAxis = defaultYawAxis;
    pitchAxis = defaultPitchAxis;
    rollAxis = defaultRollAxis;
    // Retail obtains the frame before checking the inputs (003BB810).
    frame = camera->object.object.parent;
    if (res == NULL || camera == NULL || frame == NULL) {
        return;
    }
    MT_Scene_GetCameraResPosition(&position, res, 0.0f);
    x = position.x;
    y = position.y;
    z = position.z;
    res->base.position.x = x;
    res->base.position.y = y;
    res->base.position.z = z;

    matrix = RwMatrixCreate();
    RwMatrixSetIdentity(matrix);
    RwMatrixRotate(matrix, &yawAxis, res->base.rotation.y, rwCOMBINEPRECONCAT);
    RwMatrixRotate(matrix, &pitchAxis, res->base.rotation.x, rwCOMBINEPRECONCAT);
    RwMatrixRotate(matrix, &rollAxis, res->base.rotation.z, rwCOMBINEPRECONCAT);
    RwMatrixTranslate(matrix, &position, rwCOMBINEPOSTCONCAT);
    if (MT_Scene_GetShakeOffset(&shake) == 1) {
        shift.x = shake.x;
        shift.y = shake.y;
        shift.z = 0.0f;
        RwMatrixTranslate(matrix, &shift, rwCOMBINEPRECONCAT);
    }
    func_004cb930(frame);
    RwFrameTransform(frame, matrix, rwCOMBINEREPLACE);
    RwMatrixDestroy(matrix);
    K_View_SetFov(camera, res->fov);
}
#pragma pop

#pragma push
/* Removing this loses FUN_003bb9b0 (MATCH nd0 -> MISMATCH nd143) - measured W161. */
#pragma opt_loop_invariants on
/* Wrap three Euler angles in place, in degrees. For each axis subtract 360 while at least 360, then add 360 while
 * negative. The upper bound is not rechecked after addition. */
// FUN_003BB9B0
void MT_Scene_WrapAngles(float *angles)



{

  int axis;
  float wrapped [4];

  wrapped[0] = *angles;
  wrapped[1] = angles[1];
  wrapped[2] = angles[2];
  for (axis = 0; axis < 3; axis = axis + 1) {
    while (wrapped[axis] >= 360.0f) {
      wrapped[axis] = wrapped[axis] - 360.0f;
    }
    while (wrapped[axis] < 0.0f) {
      wrapped[axis] = wrapped[axis] + 360.0f;
    }
  }

  *angles = wrapped[0];

  angles[1] = wrapped[1];

  angles[2] = wrapped[2];

  return;

}
#pragma pop
// FUN_003BBA70


void MT_Scene_WrapObjectAngles(int object)



{

  (MT_Scene_WrapAngles)((float *)(object + 0x10));

  return;

}
#pragma push
/* opt_loop_invariants on: measured off nd 95, object 236/240; on nd 0, object 228/240 (MATCH); retain on. */
#pragma opt_loop_invariants on
/* Write the shortest signed rotation from each source angle to its destination, in degrees. Each of the three
 * results lies in (-180, 180], with half-turn ties resolved to +180. */
// FUN_003BBAA0
void MT_Scene_GetAngleDelta(float *from,float *to,float *deltaOut)
{
  int axis;
  float delta[4];
  float adjusted[4];
  const float wrap = 360.0f;
  const float limit = 180.0f;

  delta[0] = to[0] - from[0];
  delta[1] = to[1] - from[1];
  delta[2] = to[2] - from[2];
  MT_Scene_WrapAngles(delta);
  adjusted[0] = delta[0];
  adjusted[1] = delta[1];
  adjusted[2] = delta[2];
  for (axis = 0; axis < 3; axis = axis + 1) {
    if (adjusted[axis] <= limit) {
      continue;
    }
    adjusted[axis] = -(wrap - adjusted[axis]);
  }
  deltaOut[0] = adjusted[0];
  deltaOut[1] = adjusted[1];
  deltaOut[2] = adjusted[2];
}
#pragma pop
/* Turns a direction vector into a heading about Y in degrees (0 for a zero vector); pitch and roll are 0. */
// FUN_003BBB90
void MT_Scene_GetDirectionYaw(const float* direction, float* angles)
{
  RwV3d reference;
  RwV3d normalized;
  float length;
  float yaw;

  reference = sDirectionYawReference;
  length = RwV3dNormalize(&normalized, (const RwV3d*)direction);
  if (length == 0.0f) {
    angles[0] = 0.0f;
    angles[1] = 0.0f;
    angles[2] = 0.0f;
  }
  else {
    normalized.y = 0.0f;
    yaw = 57.29579f * (f32)acos((f64)(normalized.x * reference.x +
                         normalized.y * reference.y + normalized.z * reference.z));
    if (normalized.x < 0.0f) {
      yaw = yaw * -1.0f;
    }
    angles[1] = yaw;
    angles[0] = 0.0f;
    angles[2] = 0.0f;
  }
}
/* Cubic Bezier (Bernstein weights). */
/* Read four control points from separate x, y and z arrays and write the three coordinates at t. The endpoints are
 * t = 0 and 1; the parameter is not clamped. */
// FUN_003BBC90
void MT_Scene_EvalCubicBezier(float t, float *x, float *y, float *z, float *outX,
                  float *outY, float *outZ)
{
  float oneMinus = 1.0f - t;
  float oneMinusSquared = oneMinus * oneMinus;
  float w0;
  float w1;
  float w2;
  float w3;
  float tSquared;
  float rx;

  RwV3d result;
  w0 = oneMinus * oneMinusSquared;
  rx = x[0] * w0;
  w1 = t * (3.0f * oneMinusSquared);
  rx += x[1] * w1;
  tSquared = t * t;
  w2 = (3.0f * oneMinus) * tSquared;
  rx += x[2] * w2;
  w3 = t * tSquared;
  rx += x[3] * w3;
  result.x = rx;
  rx = y[0] * w0;
  rx += y[1] * w1;
  rx += y[2] * w2;
  rx += y[3] * w3;
  result.y = rx;
  rx = z[0] * w0;
  rx += z[1] * w1;
  rx += z[2] * w2;
  rx += z[3] * w3;
  result.z = rx;

  *outX = result.x;
  *outY = result.y;
  *outZ = result.z;
}
/* opt_lifetimes on: measured nd 62 -> 0, object 400/400 -> 400/400. */
/* Measured: opt_loop_invariants on keeps the control-point base outside each copy loop (nd 236 -> 0). */
#pragma push
#pragma opt_loop_invariants on
/* measured: MT_Scene_SampleCurve MATCH only with opt_lifetimes on (MISMATCH nd 62 without). */
#pragma opt_lifetimes on
/* Samples a multi-segment cubic Bezier at t in 0..1 (the segment is chosen by t * segmentCount) and writes the point. */
// FUN_003BBD40
void MT_Scene_SampleCurve(ScenePathSample* path, float t, float* out)
{
  float x[4];
  float y[4];
  float z[4];
  float step;
  int segment;
  int i;

  if (path->segmentCount > 0) {
    if (t >= 1.0f) {
      i = 0;
      segment = path->segmentCount - 1;
      for (; i < 4; i = i + 1) {
        x[i] = path->points[segment * 3 + i][0];
        y[i] = path->points[segment * 3 + i][1];
        z[i] = path->points[segment * 3 + i][2];
      }
      MT_Scene_EvalCubicBezier(1.0f, x, y, z, out, out + 1, out + 2);
    }
    else {
      step = 1.0f / (float)(int)path->segmentCount;
      segment = (int)(t / step);
      i = 0;
      for (; i < 4; i = i + 1) {
        x[i] = path->points[segment * 3 + i][0];
        y[i] = path->points[segment * 3 + i][1];
        z[i] = path->points[segment * 3 + i][2];
      }
      while (t > step) {
        t = t - step;
      }
      MT_Scene_EvalCubicBezier(t / step, x, y, z, out, out + 1, out + 2);
    }
  }
}
#pragma opt_lifetimes reset
#pragma pop

/* Evaluates the easing curve `mode` (0..5) at elapsed / duration, scaled by the length. */
// FUN_003BBED0
float MT_Scene_EvalEasing(u32 easeMode, float length, float elapsed)
{
  ScenePathSample sample;
  const RwV4d* control;

  if (easeMode >= MT_SCENE_EASE_COUNT) {
    K_Assert("mt_sceneFunc.c",0x980);
  }
  if (length == 0.0f) {
    elapsed = 1.0f;
  }
  else {
    elapsed = elapsed / length;
  }
  sample.segmentCount = 1;
  sample.points[0][0] = 0.0f;
  sample.points[0][1] = 0.0f;
  sample.points[0][2] = 0.0f;
  control = MT_Scene_GetEaseCurve(easeMode);
  sample.points[1][0] = control->x;
  sample.points[1][1] = control->z;
  sample.points[1][2] = 0.0f;
  sample.points[2][0] = control->y;
  sample.points[2][1] = control->w;
  sample.points[2][2] = 0.0f;
  sample.points[3][0] = 1.0f;
  sample.points[3][1] = 1.0f;
  sample.points[3][2] = 0.0f;
  MT_Scene_SampleCurve(&sample, elapsed, &sample.outX);
  return sample.outY * length;
}
/* Write the two XYZ samples at t0 and t1 and return their straight-line distance in path units, not the arc length
 * between them. */
// FUN_003BBFD0
float MT_Scene_GetCurveSegmentLength(float t0, float t1, float* cx, float* cy,
                                     float* cz, float* start, float* end)
{
  RwV3d delta;
  float firstX;
  float secondX;
  float firstY;
  float secondY;
  float firstZ;
  float secondZ;
  float length;

  MT_Scene_EvalCubicBezier(t0, cx, cy, cz, &firstX, &firstY, &firstZ);
  MT_Scene_EvalCubicBezier(t1, cx, cy, cz, &secondX, &secondY, &secondZ);
  delta.x = secondX - firstX;
  delta.y = secondY - firstY;
  delta.z = secondZ - firstZ;
  length = RwV3dLength(&delta);
  start[0] = firstX;
  start[1] = firstY;
  start[2] = firstZ;
  end[0] = secondX;
  end[1] = secondY;
  end[2] = secondZ;
  return length;
}
/* measured: MT_Scene_GetCurveLength nd 190 -> 0 with opt_loop_invariants on (segment base formed once per segment). */
#pragma push
#pragma opt_loop_invariants on
/* Approximate total path length in coordinate units by summing 20 chords per cubic segment. Adjacent segments
 * share an endpoint; an empty path returns zero. */
// FUN_003BC0E0
float MT_Scene_GetCurveLength(ScenePath* path)
{
  int segment;
  int index;
  int step;
  float total;
  float segmentLength;
  float start[4];
  float end[4];
  float cx[4];
  float cy[4];
  float cz[4];

  total = 0.0f;
  for (segment = 0; segment < path->count; segment = segment + 1) {
    for (index = 0; index < 4; index = index + 1) {
      cx[index] = path->points[segment * 3 + index].x;
      cy[index] = path->points[segment * 3 + index].y;
      cz[index] = path->points[segment * 3 + index].z;
    }
    segmentLength = 0.0f;
    for (step = 0; step < 0x14; step = step + 1) {
      float t0 = (float)step;
      t0 *= gSceneCurveStep;
      segmentLength = segmentLength +
          MT_Scene_GetCurveSegmentLength(t0,
                                         (float)(step + 1) * gSceneCurveStep,
                                         cx, cy, cz, start, end);
    }
    total = total + segmentLength;
  }
  return total;
}
#pragma pop

#pragma push
/* measured: without loop-invariant hoisting the path point base is recomputed every iteration,
 * unlike retail. */
#pragma opt_loop_invariants on
// Samples a scene path at the elapsed distance, writing position and rotation.
// FUN_003BC220
float MT_Scene_SamplePath(char *pathData, float elapsedDistance, float totalDistance,
                          float *position, float *rotation)
{
  f32 ax0, ax1, ay0, ay1, az0, az1;
  f32 bx0, bx1, by0, by1, bz0, bz1;
  f32 cx0, cx1, cy0, cy1, cz0, cz1;
  ScenePathPoint at;
  ScenePathPoint delta;
  ScenePathPoint back;
  ScenePathPoint dir;
  ScenePathPoint endDelta;
  ScenePathPoint sampleDelta;
  ScenePathPoint backDelta;
  f32 x[4];
  f32 y[4];
  f32 z[4];
  f32 accumulatedDistance;
  f32 sampleTime;
  f32 nextTime;
  f32 step;
  f32 pathTime;
  f32 sampleLength;
  f32 fraction;
  f32 advance;
  f32 tangentTime;
  f32 sx, sy, sz;
  s32 segmentIndex;
  s32 sampleIndex;
  s8 segmentCount;
  s32 pointIndex;
  ScenePath *path;
  ScenePathPoint *points;

  path = (ScenePath *)pathData;
  accumulatedDistance = 0.0f;
  segmentCount = path->count;
  step = (1.0f / (f32)segmentCount) / 20.0f;
  pathTime = accumulatedDistance;
  if (totalDistance <= elapsedDistance) {
    s32 controlIndex;

    pointIndex = (segmentCount - 1) * 3;
    for (controlIndex = 0; controlIndex < 4; controlIndex++) {
      x[controlIndex] = path->points[pointIndex + controlIndex].x;
      y[controlIndex] = path->points[pointIndex + controlIndex].y;
      z[controlIndex] = path->points[pointIndex + controlIndex].z;
    }
    MT_Scene_EvalCubicBezier(gBtlUnitArcScaleLimit, x, y, z, &ax0, &ay0, &az0);
    MT_Scene_EvalCubicBezier(1.0f, x, y, z, &ax1, &ay1, &az1);
    endDelta.x = ax1 - ax0;
    endDelta.y = ay1 - ay0;
    endDelta.z = az1 - az0;
    RwV3dLength(&endDelta);
    at.x = ax1;
    at.y = ay1;
    at.z = az1;
    *(ScenePathPoint *)position = at;
    delta.x = at.x - ax0;
    delta.y = at.y - ay0;
    delta.z = at.z - az0;
    RwV3dNormalize(&dir, &delta);
    MT_Scene_GetDirectionYaw(&dir.x, rotation);
    return 1.0f;
  }
  for (segmentIndex = 0; segmentIndex < path->count; segmentIndex++) {
    s32 controlIndex;

    for (controlIndex = 0; controlIndex < 4; controlIndex++) {
      points = &path->points[segmentIndex * 3 + controlIndex];
      x[controlIndex] = points->x;
      y[controlIndex] = points->y;
      z[controlIndex] = points->z;
    }
    for (sampleIndex = 0; sampleIndex < 20; sampleIndex++) {
      sampleTime = (f32)sampleIndex;
      sampleTime *= 0.05f;
      MT_Scene_EvalCubicBezier(sampleTime, x, y, z, &bx0, &by0, &bz0);
      nextTime = (f32)(sampleIndex + 1);
      nextTime *= 0.05f;
      MT_Scene_EvalCubicBezier(nextTime, x, y, z, &bx1, &by1, &bz1);
      sampleDelta.x = bx1 - bx0;
      sampleDelta.y = by1 - by0;
      sampleDelta.z = bz1 - bz0;
      sampleLength = RwV3dLength(&sampleDelta);
      sx = bx0;
      sy = by0;
      sz = bz0;
      at.x = bx1;
      at.y = by1;
      at.z = bz1;
      accumulatedDistance += sampleLength;
      if (!(accumulatedDistance < elapsedDistance)) {
        fraction = 1.0f - (accumulatedDistance - elapsedDistance) / sampleLength;
        advance = step * fraction;
        pathTime += advance;
        delta.x = at.x - sx;
        delta.y = at.y - sy;
        delta.z = at.z - sz;
        position[0] = sx + delta.x * fraction;
        position[1] = sy + delta.y * fraction;
        position[2] = sz + delta.z * fraction;
        tangentTime = sampleTime + advance;
        MT_Scene_EvalCubicBezier(tangentTime, x, y, z, &cx0, &cy0, &cz0);
        MT_Scene_EvalCubicBezier(tangentTime - 0.0001f, x, y, z, &cx1, &cy1, &cz1);
        backDelta.x = cx1 - cx0;
        backDelta.y = cy1 - cy0;
        backDelta.z = cz1 - cz0;
        RwV3dLength(&backDelta);
        back.x = cx0 - cx1;
        back.y = cy0 - cy1;
        back.z = cz0 - cz1;
        RwV3dNormalize(&dir, &back);
        MT_Scene_GetDirectionYaw(&dir.x, rotation);
        return pathTime;
      }
      pathTime += step;
    }
  }
  return 0.0f;
}
#pragma pop
/* Length of the first `limit` segments of a Bezier path. */
// Provisional name: 'Limited' = the first `limit` segments; one caller (HiruSasoi custom event)
// FUN_003BC730
float MT_Scene_GetCurveLengthLimited(ScenePathSample* path, int limit)
{
  int index;
  int pointBase;
  int segment;
  int done;
  int step;
  float stepLength;
  float total;
  float x0[4];
  float y0[4];
  float z0[4];
  RwV3d delta;
  float firstX;
  float secondX;
  float firstY;
  float secondY;
  float firstZ;
  float secondZ;

  total = 0.0f;
  done = 0;
  segment = 0;
  while (segment < path->segmentCount) {
    if (done == limit) {
      return total;
    }
    index = 0;
    pointBase = segment * 3;
    for (; index < 4; index = index + 1) {
      f32 (*point)[3] = &path->points[index + pointBase];
      x0[index] = (*point)[0];
      y0[index] = (*point)[1];
      z0[index] = (*point)[2];
    }
    for (step = 0; step < 0x14; step = step + 1) {
      MT_Scene_EvalCubicBezier((float)step * gSceneCurveStep, x0, y0, z0,
                   &firstX, &firstY, &firstZ);
      MT_Scene_EvalCubicBezier((float)(step + 1) * gSceneCurveStep, x0, y0, z0,
                   &secondX, &secondY, &secondZ);
      delta.x = secondX - firstX;
      delta.y = secondY - firstY;
      delta.z = secondZ - firstZ;
      stepLength = RwV3dLength(&delta);
      total = total + stepLength;
    }
    done = done + 1;
    segment = segment + 1;
  }
  return 0.0f;
}

// Provisional name: 'LastSegmentIndex' = segmentCount - 1 read from one caller
// FUN_003BC8F0


int MT_Scene_GetPathLastSegmentIndex(char *path)



{

  return *path + -1;

}
/* optimization_level 1: measured O2 nd 18, object 56/64; O1 nd 0, object 60/64 (MATCH); retain O1. */
#pragma optimization_level 1
// FUN_003BC900


s32 MT_Scene_GetShakeOffset(RwV2d* offset)



{

  if (sSceneShakeEnabled == 0) {
    return 0;
  }
  offset->x = gMtSceneData.shakeOffset[0];
  offset->y = gMtSceneData.shakeOffset[1];
  return 1;

}
#pragma optimization_level 2
static f32 sSceneShakeFullRangeRatios[2] = { 0.6f, 0.6f };

/* Snapshot both ratios before updating the shake. Preserve their grouped
 * loads and the post-RNG amplitude reload used in the fused expression. */
#pragma push
#pragma opt_dead_assignments off
/* Per-frame update of the screen shake (offset, decaying strength). */
// FUN_003BC940
void MT_Scene_UpdateShake(void)
{
    f32 range[2];
    f32 ratio[2];
    f32 ratioX;
    f32 ratioY;
    s32 axis;
    s32 remaining;

    ratioX = sSceneShakeFullRangeRatios[0];
    ratioY = sSceneShakeFullRangeRatios[1];
    ratio[0] = ratioX;
    ratio[1] = ratioY;
    if (sSceneShakeEnabled == 0) {
        gMtSceneData.shakeOffset[0] = 0.0f;
        gMtSceneData.shakeOffset[1] = 0.0f;
        gMtSceneData.shakeReserved38 = 0;
        gMtSceneData.shakeReserved3c = 0;
        return;
    }
    if (sSceneShakeFrames == 0) {
        sSceneShakeEnabled = 0;
        return;
    }
    range[0] = 0.01f * (f32)sSceneShakeStrengthX;
    range[1] = 0.01f * (f32)sSceneShakeStrengthY;
    for (axis = 0; axis < 2; axis++) {
        f32 maxOffset = range[axis];
        if (maxOffset != 0.0f) {
            f32 random = effMiscRandFloat(NULL);
            f32 amplitude = range[axis];
            f32 delta = 0.5f * amplitude + 0.5f * (amplitude * random);
            f32* offsets = gMtSceneData.shakeOffset;
            f32* offset = &offsets[axis];
            if (!(fabsf(*offset) < range[axis] * ratio[axis])) {
                if (*offset <= 0.0f) {
                    *offset += delta;
                } else {
                    *offset -= delta;
                }
            } else {
                *offset += 2.0f * (delta * (effMiscRandFloat(NULL) - 0.5f));
            }
            if (*offset < -maxOffset) {
                *offset = -maxOffset;
            }
            if (!(*offset <= maxOffset)) {
                *offset = maxOffset;
            }
        }
    }
    remaining = sSceneShakeFrames;
    if (remaining > 0) {
        s32 divisor = remaining + 5;
        sSceneShakeStrengthX -= (u16)(sSceneShakeStrengthX / divisor);
        sSceneShakeStrengthY -= (u16)(sSceneShakeStrengthY / divisor);
    }
    if (remaining > 0) {
        sSceneShakeFrames--;
    }
}
#pragma pop
// FUN_003BCBF0
void MT_Scene_StartShake(s32 first, s32 second)
{
    if (second == 0)
    {
        sSceneShakeEnabled = 0;
    }
    else
    {
        sSceneShakeEnabled = 1;
        if (first == 0)
        {
            sSceneShakeFrames = -1;
        }
        else
        {
            sSceneShakeFrames = (s16)first;
        }
        sSceneShakeStrengthY = second * 10;
        sSceneShakeStrengthX = (sSceneShakeStrengthY << 2) / 10;
        mdlEffectSeqStart(first, (s16)second);
    }
}
// FUN_003BCC80


void MT_Scene_StopShake(void)



{

  sSceneShakeEnabled = 0;

  mdlEffectSeqStop();

  return;

}
#pragma push
/* Removing this loses FUN_003bccb0 (MATCH nd0 -> MISMATCH nd14) - measured W161. */
#pragma opt_loop_invariants on
/* Scene manager per-frame task: updates the screen shake, updates every resource of every type (MT_Scene_UpdateRes)
 * and applies the active camera (type-7) resource to the main camera. */
// FUN_003bccb0
void* MT_SceneFunc_UpdateSceneMngTask(KwlnTask* sceneMngTask)
{
    s32 i;
    Resrc* res;
    ResrcType07* type7Res;
    s32 type7Status;

    (MT_Scene_UpdateShake)();
    for (i = 1; i < RESRC_TYPE_MAX; i++)
    {
        for (res = MT_Scene_GetResListHead(i); res != NULL; res = res->next)
        {
            (MT_Scene_UpdateRes)(res);
        }
    }

    type7Res = (ResrcType07*)MT_Scene_GetResListHead(RESRC_TYPE_CAMERA);
    type7Status = 1;
    for (; type7Res != NULL; type7Res = (ResrcType07*)type7Res->base.next)
    {
        if (type7Res->isActive == type7Status)
        {
            MT_Scene_ApplyCameraResource(type7Res);
            break;
        }
    }

    return KWLNTASK_CONTINUE;
}
#pragma pop

// FUN_003bcd80
void MT_SceneFunc_DestroySceneMngTask(KwlnTask* sceneMngTask)
{
    (MT_Scene_StopShake)();
}
/* qsort comparator: effect resources by distance to the camera. */
// FUN_003BCDA0
int MT_Scene_CompareEffectDistance(const void* lhsSlot, const void* rhsSlot)
{
    ResrcEffect* lhs;
    RwCamera* camera;
    RwMatrix* cameraLtm;
    ResrcEffect* rhs;
    RwV3d lhsDelta;
    RwV3d rhsDelta;
    RwV3d origin;
    RwMatrix lhsMatrix;
    RwMatrix rhsMatrix;
    RwV3d* lhsPos;
    RwV3d* rhsPos;

    camera = kwlnGetMainCamera();
    cameraLtm = RwFrameGetLTM(camera->object.object.parent);
    origin = cameraLtm->pos;
    lhs = *(ResrcEffect* const*)lhsSlot;
    rhs = *(ResrcEffect* const*)rhsSlot;
    mdlEffectBuildObjectMatrix(lhs->handle, &lhsMatrix);
    mdlEffectBuildObjectMatrix(rhs->handle, &rhsMatrix);
    lhsPos = &lhsMatrix.pos;
    rhsPos = &rhsMatrix.pos;
    lhsDelta.x = lhsPos->x - origin.x;
    lhsDelta.y = lhsPos->y - origin.y;
    lhsDelta.z = lhsPos->z - origin.z;
    rhsDelta.x = rhsPos->x - origin.x;
    rhsDelta.y = rhsPos->y - origin.y;
    rhsDelta.z = rhsPos->z - origin.z;
    return (int)(RwV3dLength(&lhsDelta) - RwV3dLength(&rhsDelta));
}
/* Collects the enabled mode-0 effect resources that have a handle, sorts them by distance to the main camera with
 * MT_Scene_CompareEffectDistance (qsort) and submits each one through mdlEffectFlushInLayer(handle, 3) in that order. */
// Provisional name: the draw order (sorted by camera distance): the comparator direction was only read by the earlier lane
// FUN_003BCEB0
void MT_Scene_DrawEffectsSorted(Resrc* resListHead)
{
    Resrc* head;
    ResrcEffect** sorted;
    s32 count;
    s32 i;
    s32 j;

    count = 0;
    head = resListHead;
    for (; resListHead != NULL; resListHead = resListHead->next) {
        if ((resListHead->flags & RESRC_FLAG_VISIBLE) != 0 && ((ResrcEffect*)resListHead)->handle != 0) {
            switch (((ResrcEffect*)resListHead)->mode) {
            case 0:
                count++;
            }
        }
    }
    sorted = RwMalloc(count * sizeof(ResrcEffect*), 0x40000);
    j = 0;
    for (resListHead = head; resListHead != NULL; resListHead = resListHead->next) {
        if ((resListHead->flags & RESRC_FLAG_VISIBLE) != 0 && ((ResrcEffect*)resListHead)->handle != 0) {
            switch (((ResrcEffect*)resListHead)->mode) {
            case 0:
                sorted[j] = (ResrcEffect*)resListHead;
                j++;
            }
        }
    }
    qsort(sorted, count, sizeof(ResrcEffect*), MT_Scene_CompareEffectDistance);
    for (i = 0; i < count; i++) {
        mdlEffectFlushInLayer((Model*)sorted[i]->handle, 3);
    }
    RwFree(sorted);
}
/* Scene manager draw task: draws the effect resources of the scene sorted by distance (MT_Scene_DrawEffectsSorted) and the effect
 * resources whose mode is 1 on layer 6. */
// FUN_003bd010
void* MT_SceneFunc_UpdateSceneMngDrawTask(KwlnTask* sceneMngDrawTask)
{
    Resrc* res;
    ResrcEffect* effect;

    res = MT_Scene_GetResListHead(RESRC_TYPE_06);
    MT_Scene_DrawEffectsSorted(res);
    for (; res != NULL; res = res->next)
    {
        effect = (ResrcEffect*)res;
        if ((res->flags & RESRC_FLAG_VISIBLE) != 0 && effect->handle != 0)
        {
            switch ((s8)effect->mode)
            {
            case 0:
                break;
            case 1:
                mdlEffectFlushInLayer((Model*)effect->handle, 6);
                break;
            default:
                break;
            }
        }
    }

    return KWLNTASK_CONTINUE;
}
// FUN_003bd0b0
KwlnTask* MT_SceneFunc_CreateTasks()
{
    KwlnTask* sceneMngTask;

    sceneMngTask = kwlnTaskCreate(NULL,
                                  "SceneManager Task",
                                  KWLN_PRIO_SCENE_MANAGER,
                                  MT_SceneFunc_UpdateSceneMngTask,
                                  MT_SceneFunc_DestroySceneMngTask,
                                  NULL);


    kwlnTaskCreate(sceneMngTask,
                   "SceneManager Draw",
                   KWLN_PRIO_3D_DRAW_BEGIN_PLUS_11,
                   MT_SceneFunc_UpdateSceneMngDrawTask,
                   NULL,
                   NULL);

    return sceneMngTask;
}
// FUN_003BD130
void MT_SceneFunc_LoadIconEffects(void)
{
  HCdvd** slot;
  s32 i;

  for (i = 0; i < 0x19; i++) {
    if (gMtSceneIconEffectPaths[i] != NULL) {
      slot = gMtSceneIconEffectFiles;
      slot[i] = H_Cdvd_Request(gMtSceneIconEffectPaths[i],0);
      H_Cdvd_ReadSync(slot[i]);
    }
  }
  return;
}
// FUN_003BD1C0
void* MT_Scene_FindIconEffectData(u32 iconIndex)
{
    u32 size;
    const char* const* path;

    if (25 < iconIndex) {
        return NULL;
    }

    path = gMtSceneIconEffectPaths + iconIndex;
    if (*path == NULL) {
        return NULL;
    }

    return H_Cdvd_CacheFindFile(*path, &size);
}

// FUN_003BD230


u32 MT_SceneFunc_CmdSetHeroIcon(void)



{

  u8 value;

  

  scrGetIntPara(0);

  value = scrGetIntPara(1);

  (MT_Scene_SetModelIconById)(0x400,value);

  return 1;

}


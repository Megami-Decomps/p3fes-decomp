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
#include "Main/g_data.h"
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */
extern u16 sSceneShakeEnabled;
extern s16 sSceneShakeFrames;
extern u16 sSceneShakeStrengthX;
extern u16 sSceneShakeStrengthY;

extern u32 DAT_007ce66c;
extern u32 func_0016dce0(s16 socialLink);

extern s8 datGetSocialLinkLevel(s16 socialLink);
extern u32 datSocialLinkLevelIsNotZero(s16 socialLink);
extern void func_0016e410(s16 socialLink,s8 level);
extern s8 func_0016dd20(s16 socialLink);
extern s32 clndGetCurrentMonth(void);
extern s32 clndGetCurrentDay(void);
extern u32 func_003c2c50(u32 comuId);
extern u32 datGetNextExp(s16 pcId);
extern u32 func_003c3e80(ComuSasoiCandidate* event);
extern const char* sComuPackPath;     // "event/comuPack.pak"
extern const char* sComuTablePath;    // "event/comuTable.bin"
extern const char* sSiteibiEventPath; // "event/SiteibiEvent.bf"
extern HCdvd* sComuPackCdvd;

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
extern const RwV3d DAT_006a2ed8 __attribute__((aligned(8)));
extern const RwV3d DAT_006a2ee8 __attribute__((aligned(8)));
extern const RwV3d DAT_006a2ef8 __attribute__((aligned(8)));
extern const RwV3d DAT_006a2f08 __attribute__((aligned(8)));
extern const RwV3d DAT_006a2f48;
extern u32 DAT_0095b000[];

 

extern const char* const gMtSceneIconEffectPaths[26]; // 25 paths followed by a NULL entry


// Event flag test: nonzero when the flag is set (mt_misc.c).
extern f64 acos(f64 value);
void MT_Scene_StopShake(void);
void FUN_003bceb0(Resrc* head);
void FUN_0034fd70(Model* mdl, s32 type);
void FUN_003bc940(void);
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

/* Spot record filled with the position of the link picked by FUN_003be020. */
typedef struct SceneComuSpot
{
    u8 unk_00;              // 0x00
    u8 socialLink;          // 0x01
    u8 unk_02[0x28];        // 0x02
    ComuSpotPos pos;        // 0x2a
} SceneComuSpot;

/* 0x1c-byte sound request posted by the scene boot machine. */
typedef struct SceneSoundRequest
{
  u32 unk_00[3];
  u32 id;        /* 0x0c */
  u32 arg;       /* 0x10 */
  u32 flag;      /* 0x14 */
  u32 unk_18;
} SceneSoundRequest;

/* Scene boot/teleport state shared by the two state machines. */
typedef struct SceneBootState
{
  int phase;     /* 0x00 */
  int brief;     /* 0x04 */
  int briefMax;  /* 0x08 */
} SceneBootState;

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
u32 FUN_003b88c0(Resrc* res, ResrcPathBlock* path, f32 speed, u32 loop);
u32 MT_Scene_BeginResPathAnimById(u16 resTypeId, ResrcPathBlock* path, f32 speed,
                                  u32 loop);
u32 FUN_003b8c30(u16 resId, RwV3d* target, u32 duration);
u32 FUN_003b8ce0(Resrc* res, u8 target, u32 duration, u32 flag);
extern void mdlEffectGetPackedColor(void* effect, void* color);
u32 FUN_003b8f30(u16 resId);
extern f64 FUN_00530da0(f32 value);

// Note: func_003bd130 keeps an absolute table base in retail.

u32 MT_Scene_SetResActive(Resrc* param_1,int param_2);
u32 FUN_003b9550(u16 param_1,int param_2);
void FUN_003b9610(Resrc* res);
u32 MT_Scene_GetFloorMaterial(const RwV3d* position);
u32 MT_Scene_SetModelIcon(Resrc* res, u32 iconIndex);
u32 func_003bb010(u16 param_1,u32 param_2);
u32 FUN_003bb0c0(Resrc* res, int enable);
extern void func_0019c310(KwlnTask* task, s32 flags);
u32 FUN_003bb180(u16 param_1,int param_2);
void FUN_003bb400(u16 resId);

void FUN_003bb620(RwV3d* outVec, ResrcType07* anchor, f32 scale);
void MT_Scene_WrapObjectAngles(int param_1);
void MT_Scene_GetAngleDelta(float *param_1,float *param_2,float *param_3);
extern void MT_Scene_GetAngleDelta(float *param_1, float *param_2, float *param_3);
void MT_Scene_GetDirectionYaw(const float *param_1,float *param_2);
void MT_Scene_EvalCubicBezier(float param_1,float *param_2,float *param_3,float *param_4,float *param_5,  float *param_6,float *param_7);
void MT_Scene_SampleCurve(ScenePathSample* path, float t, float* out);
float FUN_003bbed0(u32 param_3,float param_1,float param_2);
float MT_Scene_GetCurveSegmentLength(float param_1,float param_2,float *param_3,float *param_4,
                  float *param_5,float *param_6,float *param_7);
float MT_Scene_GetCurveLength(ScenePath* path);
float MT_Scene_SamplePath(char *param_1,float param_2,float param_3,float *param_4,float *param_5);
/* Retail call: FUN_003b8ff0 + 0x160. */
// Retail animation helpers use the model/slot/id widths directly.
/* Retail calls: FUN_003bc220 + 0x1e8, + 0x494. */
/* Retail calls: FUN_003bbd40 + 0x0ac, + 0x178; FUN_003bc220 + 0x110, + 0x138, + 0x2a0, + 0x2d8, + 0x3e0, + 0x408; FUN_003bc730 + 0x0e0, + 0x118. */
/* Retail call: FUN_003bbed0 + 0x0d4. */
/* Retail call: FUN_003bc0e0 + 0x0d8. */
s32 MT_Scene_GetShakeOffset(RwV2d* offset);
void FUN_003bc940(void);
void MT_Scene_StopShake(void);
int FUN_003bcda0(const void* lhsSlot, const void* rhsSlot);
void FUN_003bceb0(Resrc* head);
// Icon textures loaded for the scene menu (indexed like gMtSceneIconEffectPaths).
extern int FUN_00100d80();
extern void FUN_001023a0();
void* MT_Scene_FindIconEffectData(u32 iconIndex);

/* Region call-cast macros */





// FUN_003B88C0
u32 FUN_003b88c0(Resrc* res, ResrcPathBlock* path, f32 speed, u32 loop)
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
        result = FUN_003b88c0(res, path, speed, loop);
    }
    else
    {
        result = 0;
    }
    return result;
}

// FUN_003B8A60
u8 FUN_003b8a60(Resrc* res, RwV3d* target, u32 duration, u8 mode)
{
    RwV3d values;

    values = *target;
    if (res == NULL) {
        return 0;
    }
    MT_Scene_WrapObjectAngles((int)res);
    MT_Scene_WrapAngles((float*)&values);
    res->flags |= 4;
    res->rotFrom = res->rotation;
    res->rotTo = values;
    res->rotState = 0;
    res->rotMode = mode;
    res->rotDuration = duration;
    res->rotElapsed = 0;
    return 1;
}

// FUN_003B8B30
u32 FUN_003b8b30(u16 resId, RwV3d* rotation, u32 duration, u8 mode)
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
u32 FUN_003b8c30(u16 resId, RwV3d* target, u32 duration)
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
 
// FUN_003B8CE0
u32 FUN_003b8ce0(Resrc* res, u8 target, u32 duration, u32 flag)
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
        if (flag == 1) {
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
    res->fadeTarget = target;
    res->fadeDuration = duration;
    res->fadeElapsed = 0;
    return 1;
}
// FUN_003B8E10
u32 MT_Scene_SetResColorParamById(u16 resTypeId, u8 target, u32 duration,
                                  u32 flag)
{
    Resrc* res;
    u32 result;

    res = MT_Scene_GetRes(resTypeId);
    if (res != NULL)
    {
        result = FUN_003b8ce0(res, target, duration, flag);
    }
    else
    {
        result = 0;
    }
    return result;
}
// FUN_003B8E80
u32 FUN_003b8e80(u16 resId, f32 target, u32 duration)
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
            res->base.scalarFrom = res->value100;
            res->base.scalarTo = target;
            res->base.scalarDuration = duration;
            res->base.scalarElapsed = 0;
            result = 1;
        }
    }
    return result;
}
// FUN_003B8F30
u32 FUN_003b8f30(u16 resId)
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
        res->flags &= ~RESRC_FLAG_UNK_2000;
        res->flags &= ~RESRC_FLAG_FADING;
        result = 1;
    }
    return result;
}
// FUN_003B8FF0
u32 FUN_003b8ff0(Resrc* res, u32 slotIdx, u32 animId, u32 blendFrames, u32 loop, s32 startFrame, f32 speed)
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
    if (func_003186e0(mdl, slotIdx, animId) == 0) {
        mdlAnimSetSpeed(mdl, slotIdx, speed);
        mdlAnimSet(mdl, slotIdx, animId, blendFrames, animFlags);
        if (startFrame > 0) {
            mdlAnim00318770(mdl, slotIdx, (f32)startFrame);
        }
        printf("motion change hModel=%x,groupno=%d minorno=%d\n", mdl, slotIdx, animId);
    }
    res->flags &= ~RESRC_FLAG_UNK_2000;
    return 1;
}
// FUN_003B91C0
u32 FUN_003b91c0(u16 resId, u32 slotIdx, u32 animId, u32 blendFrames, u32 loop, s32 startFrame, f32 speed)
{
    Resrc* res;
    u32 result;

    res = MT_Scene_GetRes(resId);
    if (res != NULL) {
        result = FUN_003b8ff0(res, slotIdx, animId, blendFrames, loop, startFrame, speed);
    }
    else {
        result = 0;
    }
    return result;
}
// FUN_003B9260
u32 FUN_003b9260(Resrc* res, u32 slotIdx, u32 animId, u32 blendFrames, u32 loop, s32 startFrame, f32 speed)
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
    res->flags |= 0x2000;
    request->slotIdx = slotIdx;
    request->animId = animId;
    request->blendFrames = blendFrames;
    request->loop = loop;
    request->startFrame = startFrame;
    request->speed = speed;
    return 1;
}

#pragma push
/* Removing this loses FUN_003b9320 (MATCH nd0 -> MISMATCH nd34) - measured W161. */
#pragma opt_rebuildconditionals off
// FUN_003B9320
u32 FUN_003b9320(u16 resId, u32 slotIdx, u32 animId, u32 blendFrames, u32 loop, s32 startFrame, f32 speed)
{
    Resrc* res;
    u32 result;

    res = MT_Scene_GetRes(resId);
    if (res != NULL) {
        result = FUN_003b9260(res, slotIdx, animId, blendFrames, loop, startFrame, speed);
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
        FUN_003b8ff0(res, 0, slot, animId, 1, 0, 1.0f);
        return;
    }

    res = MT_Scene_GetRes(id);
    if (res != NULL)
    {
        FUN_003b8ff0(res, 0, slot, animId, 0, 0, 1.0f);
    }

    res = MT_Scene_GetRes(id);
    if (res != NULL)
    {
        FUN_003b9260(res, 0, motionId, loop, 1, 0, 1.0f);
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
            res->flags |= 2;
        }
        else
        {
            res->flags &= 0xfffffffd;
        }
        result = 1;
    }
    return result;
}

// FUN_003B9550


u32 FUN_003b9550(u16 id,int enabled)



{
  Resrc* res;

  res = MT_Scene_GetRes(id);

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

    sdkSndStartStream(0, stream, 1, sound);
    foot->sequence++;
    if (foot->sequence >= 4) {
        foot->sequence = 0;
    }
}

// FUN_003B9610
void FUN_003b9610(Resrc* res)
{
    s32 frames = 0;

    if (res == NULL) {
        return;
    }
    if (res->flags & 0x20) {
        frames = res->skipFrames;
        res->flags &= ~0x20;
        res->skipFrames = 0;
    } else if (!(res->flags & 8)) {
        frames = 1;
    }
    if (frames < 0) {
        frames = 0;
    }

    if (res->flags & 1) {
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
                    res->flags &= ~1;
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
            FUN_003b7460(res, &res->position, NULL, NULL);
        } else if (res->moveMode == 1) {
            sceneUpdateDifference(&delta, &end, &res->moveFrom);
            if (res->moveParam.duration == 0) {
                res->position = end;
                res->flags &= ~1;
                printf("move length0  end=%d\n", res->flags);
            } else {
                u32 ease;
                delta.x /= (f32)res->moveParam.duration;
                delta.y /= (f32)res->moveParam.duration;
                delta.z /= (f32)res->moveParam.duration;
                ease = res->moveFlag;
                switch (ease) {
                case 0:
                    res->position.x = delta.x * (f32)res->moveElapsed.frames + res->moveFrom.x;
                    res->position.y = delta.y * (f32)res->moveElapsed.frames + res->moveFrom.y;
                    res->position.z = delta.z * (f32)res->moveElapsed.frames + res->moveFrom.z;
                    break;
                case 1: case 2: case 3: case 4: case 5: {
                    f32 amount = FUN_003bbed0(ease, (f32)res->moveParam.duration, (f32)res->moveElapsed.frames);
                    res->position.x = res->moveFrom.x + delta.x * amount;
                    res->position.y = res->moveFrom.y + delta.y * amount;
                    res->position.z = res->moveFrom.z + delta.z * amount;
                    break;
                }
                }
                if (res->moveElapsed.frames >= res->moveParam.duration) {
                    res->position = end;
                    res->flags &= ~1;
                } else {
                    res->moveElapsed.frames += frames;
                }
            }
            FUN_003b7460(res, &res->position, NULL, NULL);
        } else if (res->moveMode == 2) {
            s32 i;
            MT_Scene_SamplePath(res->ownedData, res->moveElapsed.distance, res->moveParam.length, &position.x,
                                &rotation.x);
            if (!(res->moveElapsed.distance < res->moveParam.length)) {
                if (res->flags & 0x40) {
                    res->moveElapsed.distance -= res->moveParam.length;
                } else {
                    res->flags &= ~1;
                }
            }
            res->position = position;
            for (i = 0; i < frames; i++) {
                res->moveElapsed.distance += res->moveSpeed;
            }
            FUN_003b7460(res, &res->position, NULL, NULL);
            if (!(res->flags & 8)) {
                res->rotation = rotation;
                FUN_003b7460(res, NULL, &res->rotation, NULL);
            }
        }
    }
    if (res->flags & 4) {
        if (res->rotDuration == 0) {
            res->rotation = res->rotTo;
            res->flags &= ~4;
            FUN_003b7460(res, NULL, &res->rotation, NULL);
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
            case 0: {
                u32 elapsed = res->rotElapsed;
                rotation.x = res->rotFrom.x + x * (f32)elapsed;
                rotation.y = res->rotFrom.y + y * (f32)elapsed;
                rotation.z = res->rotFrom.z + z * (f32)elapsed;
                break;
            }
            case 1: case 2: case 3: case 4: case 5: {
                f32 amount = FUN_003bbed0(res->rotMode, (f32)res->rotDuration, (f32)res->rotElapsed);
                rotation.x = res->rotFrom.x + x * amount;
                rotation.y = res->rotFrom.y + y * amount;
                rotation.z = res->rotFrom.z + z * amount;
                break;
            }
            }
            res->rotation = rotation;
            if (res->rotElapsed >= res->rotDuration) {
                res->rotation = res->rotTo;
                res->flags &= ~4;
            } else {
                res->rotElapsed += frames;
            }
            if (frames != 0) {
                FUN_003b7460(res, NULL, &res->rotation, NULL);
            }
        }
    }
    MT_Scene_WrapAngles(&res->rotation.x);

    if (res->flags & 0x8000) {
        ResrcScaleAnim* scale = &res->scaleAnim;
        if (scale->duration == 0) {
            res->scale = scale->to;
            res->flags &= ~0x8000;
            FUN_003b7460(res, NULL, NULL, &res->scale);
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
                res->flags &= ~0x8000;
            } else {
                scale->elapsed += frames;
            }
            if (frames != 0) {
                FUN_003b7460(res, NULL, NULL, &res->scale);
            }
        }
    }

    if (res->flags & 0x4000) {
        u8 alpha;
        if (res->fadeDuration == 0) {
            alpha = res->fadeTarget;
            res->flags &= ~0x4000;
        } else if (res->fadeElapsed >= res->fadeDuration) {
            alpha = res->fadeTarget;
            res->flags &= ~0x4000;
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
                    mdl00319050(character->mdl);
                    printf("tokushu trans on\n");
                } else {
                    mdl00319070(character->mdl);
                }
            } else {
                mdl00319070(character->mdl);
            }
            mdlSetColor(character->mdl, &color);
            break;
        }
        case 6: {
            ResrcEffect* effect = (ResrcEffect*)res;
            RwRGBA color;
            mdlEffectGetPackedColor(effect->handle, &color);
            color.a = alpha;
            mdlEffectSetPackedColor(effect->handle, (s32*)&color);
            break;
        }
        }
    }
    if (res->flags & 0x400) {
        switch (RESRC_GET_TYPE(res->resTypeId)) {
        case 7: {
            ResrcType07* camera = (ResrcType07*)res;
            s32 duration = res->scalarDuration;
            f32 start = res->scalarFrom;
            f32 end = res->scalarTo;
            s32 elapsed = res->scalarElapsed;
            if (duration <= 0) {
                camera->value100 = end;
                res->flags &= ~0x400;
            } else {
                f32 delta = (end - start) / (f32)duration;
                camera->value100 = start + delta * (f32)res->moveElapsed.frames;
                if (elapsed >= duration) {
                    camera->value100 = end;
                    res->flags &= ~0x400;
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
                    FUN_0034fd30(*slot);
                }
            }
        } else if (type == 3) {
            ResrcModelChar* character = (ResrcModelChar*)res;
            s32 i;
            for (i = 0; i < 3; i++) {
                void** slot = &character->effects[i];
                if (*slot != NULL) {
                    FUN_0034fd30(*slot);
                }
            }
        } else if (type == 6) {
            ResrcEffect* effect = (ResrcEffect*)res;
            if (effect->handle != NULL) {
                FUN_0034fd30(effect->handle);
            }
        }
    }
    if (res->flags & 0x2000) {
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
            FUN_003b8ff0(res, request->slotIdx, request->animId, request->blendFrames, request->loop,
                         request->startFrame, request->speed);
            res->flags &= ~0x2000;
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
                if (!(res->flags & 1)) {
                    foot->mode = 0;
                    sceneUpdateFootstep(res);
                    break;
                }
            } else if (foot->mode == 2) {
                if (!(res->flags & 4)) {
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
        if (kwlnTaskCreate(NULL, "IconEplDestroyDell", 0x1cef, FUN_003b8210, FUN_003b8270, timer) != NULL) {
            timer->framesLeft = 2;
            timer->effect = effect;
        }
        *slot = NULL;
    }
}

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
                FUN_0034fd10(model->effects[2]);
                printf("10ban icon reset\n");
            } else {
                void* data = MT_Scene_FindIconEffectData(icon);
                if (data != NULL) {
                    void* effect = FUN_0034fcd0(data);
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
                model->effects[newSlot] = FUN_0034fcd0(data);
                K_ASSERT(model->effects[newSlot] != NULL, 0x6b3);
            }
            model->iconSlot = model->iconSlot == 0;
        }
    } else if (type == RESRC_TYPE_MODELNPC) {
        ResrcModelNpc* model = (ResrcModelNpc*)res;
        u8 icon = iconIndex;
        if (icon == 10) {
            if (model->effects[2] != NULL) {
                FUN_0034fd10(model->effects[2]);
                printf("10ban icon reset\n");
            } else {
                void* data = MT_Scene_FindIconEffectData(icon);
                if (data != NULL) {
                    model->effects[2] = FUN_0034fcd0(data);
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
                model->effects[newSlot] = FUN_0034fcd0(data);
                K_ASSERT(model->effects[newSlot] != NULL, 0x6e3);
            }
        }
    } else {
        return 0;
    }
    return 1;
}

// FUN_003BB010


u32 func_003bb010(u16 id,u32 value)



{

  Resrc *res;


  

  res = MT_Scene_GetRes(id);

  if (res != 0) {

    return MT_Scene_SetModelIcon(res,value);

  }

  return 0;

}
// FUN_003BB060


void FUN_003bb060(u16 resId, u16 value)



{
  Resrc *res;

  

  res = MT_Scene_GetRes(resId & 0x3ff | 0xc00);

  if (res != 0) {

    MT_Scene_SetModelIcon(res,(u8)(value & 0xff));

  }

  return;

}
// FUN_003BB0C0
u32 FUN_003bb0c0(Resrc* res, int enable)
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
                func_0019c310(task, 3);
            }
            else {
                func_0019c310(task, 0);
            }
            result = 1;
        }
    }
    return result;
}
// FUN_003BB180


u32 FUN_003bb180(u16 resTypeId,int enabled)
{
  Resrc *res;

  res = MT_Scene_GetRes(resTypeId);
  if (res != 0) {
    return (FUN_003bb0c0)((Resrc *)res,enabled);
  }

  return 0;
}
// FUN_003BB1D0
u32 FUN_003bb1d0(u16 resId, u8 mode, u8 stream, u16 period, u16 delay)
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
// FUN_003BB280
u32 FUN_003bb280(u16 resId)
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
            for (other = (ResrcType07*)MT_Scene_GetResListHead(7); other != NULL; other = (ResrcType07*)other->base.next) {
                other->active108 = 0;
            }
            result = 1;
            res->active108 = result;
        }
    }
    return result;
}

// FUN_003BB340
void FUN_003bb340(void)
{
    Resrc* res;

    for (res = MT_Scene_GetResListHead(7); res != NULL; res = res->next) {
        ((ResrcType07*)res)->active108 = 0;
    }
}
// FUN_003BB390
void FUN_003bb390(u16 resId, u16 value, f32 scalar)
{
    Resrc* res;

    if (RESRC_GET_TYPE(resId) == RESRC_TYPE_07 && (res = MT_Scene_GetRes(resId)) != NULL) {
        ((ResrcType07*)res)->value10c = value;
        ((ResrcType07*)res)->value104 = scalar;
    }
}
// FUN_003BB400
void FUN_003bb400(u16 resId)
{
    Resrc* res;

    if (RESRC_GET_TYPE(resId) == RESRC_TYPE_07 && (res = MT_Scene_GetRes(resId)) != NULL) {
        ((ResrcType07*)res)->value10c = 0;
        ((ResrcType07*)res)->value104 = 0;
    }
}
/* measured: retail loads the second axis field by field, so propagation stays off and the
 * axis2 components are held in named temporaries. */
#pragma push
#pragma opt_propagation off
// FUN_003BB450
void MT_Scene_OffsetPointByRotation(float *input, float scale, float angle_y, float angle_x,
                 float angle_z, float *result)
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

  axis0 = DAT_006a2ed8;
  axis1 = DAT_006a2ee8;
  axisPointer = &axis2;
  axis2 = DAT_006a2ef8;
  axis3 = DAT_006a2f08;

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
  matrix.flags |= 0x20003;

  RwMatrixRotate(&matrix, axisPointer, angle_x, 1);
  RwMatrixRotate(&matrix, &axis1, angle_y, 1);
  RwMatrixRotate(&matrix, &axis3, angle_z, 1);
  RwV3dTransformVector(&transformed, &axis0, &matrix);

  source = *(RwV3d *)input;
  output.x = source.x - transformed.x * scale;
  output.y = source.y - transformed.y * scale;
  output.z = source.z - transformed.z * scale;
  *(RwV3d *)result = output;
}
#pragma pop
/* measured: retail keeps values in their own registers instead of propagating copies. */
#pragma push
#pragma opt_propagation off
// FUN_003BB620 NONMATCHING
void FUN_003bb620(RwV3d *outVec, ResrcType07* anchor, float scale)
{
    // Residual (14 edit instructions of 93): `matrixCopy = matrix` is a RwMatrix struct copy, which mwcc emits as four 16-byte lq/sq pairs (a local copied to a local);
    // retail copies with the eight-iteration lw/lw/sw/sw loop (0x003bb6b4), which mwcc emits when the source is reached through a pointer, an array element or a struct
    // member (alignment unknown) and the destination is still a plain local (its `.right` is then read with ld/sd). Measured 0-edit spelling, refused as a one-use alias
    // temporary: `RwMatrix *matrixPointer = &matrix; ... matrixCopy = *matrixPointer;` (under the function's opt_propagation off the pointer survives and the copy becomes
    // the lw loop). RwMatrixCopy(&matrixCopy, &matrix) folds back to lq/sq (14); `RwMatrix matrices[2]` gives the loop but 8 edits (the `.right` read loses its ld/sd).
    // The former `directionPointer = &direction` local is gone: it changed nothing (14 edits with and without).

  RwV3d base;
  RwV3d axis;
  RwV3d output;
  RwV3d direction;
  RwV3d normalized;
  RwMatrix matrixCopy;
  RwMatrix matrix;
  Resrc* camera;

  base = anchor->base.position;
  axis = anchor->base.rotation;
  if (anchor->value10c != 0) {
    camera = MT_Scene_GetRes(anchor->value10c);
    if (camera != NULL) {
      base.x = camera->position.x;
      base.y = camera->position.y;
      base.z = camera->position.z;
      scale = anchor->value104;
      MT_Scene_BuildResMatrix((u32 *)&matrix, &base, &axis);
      matrixCopy = matrix;
      direction = matrixCopy.right;
      RwV3dNormalize(&normalized, &direction);
      base.x = base.x - 15.0f * normalized.x;
      base.z = base.z - 15.0f * normalized.z;
    }
  }
  MT_Scene_OffsetPointByRotation(&base.x, scale, axis.x, axis.y, axis.z, &output.x);
  *outVec = output;
}
#pragma pop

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
    FUN_003bb620(&position, res, 0.0f);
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
    K_View_SetFov(camera, res->value100);
}
#pragma pop

#pragma push
/* Removing this loses FUN_003bb9b0 (MATCH nd0 -> MISMATCH nd143) - measured W161. */
#pragma opt_loop_invariants on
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
// FUN_003BBB90
void MT_Scene_GetDirectionYaw(const float* direction, float* angles)
{
  RwV3d reference;
  RwV3d normalized;
  float length;
  float yaw;

  reference = DAT_006a2f48;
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

// FUN_003BBED0
float FUN_003bbed0(u32 pathIndex, float length, float distance)
{
  ScenePathSample sample;
  const RwV4d* control;

  if (pathIndex >= 6) {
    K_Assert("mt_sceneFunc.c",0x980);
  }
  if (length == 0.0f) {
    distance = 1.0f;
  }
  else {
    distance = distance / length;
  }
  sample.segmentCount = 1;
  sample.points[0][0] = 0.0f;
  sample.points[0][1] = 0.0f;
  sample.points[0][2] = 0.0f;
  control = FUN_003b55b0(pathIndex);
  sample.points[1][0] = control->x;
  sample.points[1][1] = control->z;
  sample.points[1][2] = 0.0f;
  sample.points[2][0] = control->y;
  sample.points[2][1] = control->w;
  sample.points[2][2] = 0.0f;
  sample.points[3][0] = 1.0f;
  sample.points[3][1] = 1.0f;
  sample.points[3][2] = 0.0f;
  MT_Scene_SampleCurve(&sample, distance, &sample.outX);
  return sample.outY * length;
}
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
// FUN_003BC730
float FUN_003bc730(ScenePathSample* path, int limit)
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

// FUN_003BC8F0


int FUN_003bc8f0(char *code)



{

  return *code + -1;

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
// FUN_003BC940
void FUN_003bc940(void)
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

  FUN_003500e0();

  return;

}
#pragma push
/* Removing this loses FUN_003bccb0 (MATCH nd0 -> MISMATCH nd14) - measured W161. */
#pragma opt_loop_invariants on
// FUN_003bccb0
void* MT_SceneFunc_UpdateSceneMngTask(KwlnTask* sceneMngTask)
{
    s32 i;
    Resrc* res;
    ResrcType07* type7Res;
    s32 type7Status;

    (FUN_003bc940)();
    for (i = 1; i < RESRC_TYPE_MAX; i++)
    {
        for (res = MT_Scene_GetResListHead(i); res != NULL; res = res->next)
        {
            (FUN_003b9610)(res);
        }
    }

    type7Res = (ResrcType07*)MT_Scene_GetResListHead(7);
    type7Status = 1;
    for (; type7Res != NULL; type7Res = (ResrcType07*)type7Res->base.next)
    {
        if (type7Res->active108 == type7Status)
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
// FUN_003BCDA0
int FUN_003bcda0(const void* lhsSlot, const void* rhsSlot)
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
// FUN_003BCEB0
void FUN_003bceb0(Resrc* res)
{
    Resrc* head;
    ResrcEffect** sorted;
    s32 count;
    s32 i;
    s32 j;

    count = 0;
    head = res;
    for (; res != NULL; res = res->next) {
        if ((res->flags & 2) != 0 && ((ResrcEffect*)res)->handle != 0) {
            switch (((ResrcEffect*)res)->mode) {
            case 0:
                count++;
            }
        }
    }
    sorted = RwMalloc(count * sizeof(ResrcEffect*), 0x40000);
    j = 0;
    for (res = head; res != NULL; res = res->next) {
        if ((res->flags & 2) != 0 && ((ResrcEffect*)res)->handle != 0) {
            switch (((ResrcEffect*)res)->mode) {
            case 0:
                sorted[j] = (ResrcEffect*)res;
                j++;
            }
        }
    }
    qsort(sorted, count, sizeof(ResrcEffect*), FUN_003bcda0);
    for (i = 0; i < count; i++) {
        FUN_0034fd70((Model*)sorted[i]->handle, 3);
    }
    RwFree(sorted);
}
// FUN_003bd010
void* MT_SceneFunc_UpdateSceneMngDrawTask(KwlnTask* sceneMngDrawTask)
{
    Resrc* res;
    ResrcEffect* effect;

    res = MT_Scene_GetResListHead(6);
    FUN_003bceb0(res);
    for (; res != NULL; res = res->next)
    {
        effect = (ResrcEffect*)res;
        if ((res->flags & 2) != 0 && effect->handle != 0)
        {
            switch ((s8)effect->mode)
            {
            case 0:
                break;
            case 1:
                FUN_0034fd70((Model*)effect->handle, 6);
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
                                  110,
                                  MT_SceneFunc_UpdateSceneMngTask,
                                  MT_SceneFunc_DestroySceneMngTask,
                                  NULL);


    kwlnTaskCreate(sceneMngTask,
                   "SceneManager Draw",
                   2109,
                   MT_SceneFunc_UpdateSceneMngDrawTask,
                   NULL,
                   NULL);

    return sceneMngTask;
}
// FUN_003BD130
void func_003bd130(void)
{
  int* slot;
  s32 i;

  for (i = 0; i < 0x19; i++) {
    if (gMtSceneIconEffectPaths[i] != NULL) {
      slot = (int *)DAT_0095b000;
      slot[i] = FUN_00100d80(gMtSceneIconEffectPaths[i],0);
      FUN_001023a0(slot[i]);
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


u32 FUN_003bd230(void)



{

  u8 value;

  

  scrGetIntPara(0);

  value = scrGetIntPara(1);

  (func_003bb010)(0x400,value);

  return 1;

}

/* Loader of the social link event table (comuPack.pak: comuTable.bin and SiteibiEvent.bf).
   Residual (2 of 378 instructions): the directory loop's closing compare is `slti $at` in retail, `slti $v1` here.
   measured: opt_loop_invariants on hoists the table bases out of the directory and copy loops (retail keeps &gComuTable in a
   register with displacements 8/0x244); no other opt_* knob changes the two words. */
#pragma push
#pragma opt_loop_invariants on
// FUN_003BD280
void func_003bd280(void)
{
    u32 size;
    s32 i;
    ComuTableFileEntry* entry;
    u8* fileBytes;
    s32 j;
    s32 k;
    s32 l;

    sComuPackCdvd = H_Cdvd_Request(sComuPackPath, 1);
    H_Cdvd_ReadSync(sComuPackCdvd);
    gComuTable.file = H_Cdvd_CacheFindFile(sComuTablePath, &size);
    gComuTable.scriptHeader = H_Cdvd_CacheFindFile(sSiteibiEventPath, &size);
    if (gComuTable.file->version != 1) {
        printf("error!! comuTableBinFile Version Invalid  SupportVersion=%d (%d)", 1, gComuTable.file->version);
        gComuTable.file = NULL;
        return;
    }
    entry = gComuTable.file->directory;
    /* The bound is `<=` over the 0x8f-slot tables, so the loop runs for 0x90 entries (003BD310-003BD370: slti 0x90; the `<` form gives
       `slti $v1`, retail's `<=` gives `slti $at`). The 144th entry stores its resolved offset in size[0] (0x95b2b4) and its size in
       copy0[0] (0x95b480); the copy loop below rewrites copy0[0], size[0] is never read, so the overrun is harmless and kept. */
    for (i = 0; i <= COMU_TABLE_DIRECTORY_SIZE; i++) {
        if (entry->offset != 0) {
            fileBytes = (u8*)gComuTable.file;
            gComuTable.data[i] = fileBytes + entry->offset; /* runtime-sized blobs: offsets from the file's directory */
        } else {
            gComuTable.data[i] = NULL;
        }
        gComuTable.size[i] = entry->size;
        entry++;
    }
    printf("comuTableBinFile Load version=%d tableno=%d\n", gComuTable.file->version, gComuTable.file->tableNo);
    for (j = 0; j < COMU_TABLE_COPY_SIZE; j++) {
        gComuTable.copy0[j] = (ComuSasoiRankBlock*)gComuTable.data[j];
    }
    for (k = 0; k < COMU_TABLE_COPY_SIZE; k++) {
        gComuTable.copy1[k] = (ComuSasoiLevelBlock*)gComuTable.data[0x20 + k];
    }
    for (l = 0; l < COMU_TABLE_COPY_SIZE; l++) {
        gComuTable.copy2[l] = gComuTable.data[0x40 + l];
    }
    if (gComuTable.data[0x60] != NULL) {
        gComuTable.siteibi.events = (SiteibiEvent*)gComuTable.data[0x60];
        gComuTable.siteibi.total = gComuTable.size[0x60] / 24;
    }
    if (gComuTable.data[0x6a] != NULL) {
        gComuTable.unk_5f0.data = gComuTable.data[0x6a];
        gComuTable.unk_5f0.count = gComuTable.size[0x6a] / 4;
    }
    if (gComuTable.data[0x6b] != NULL) {
        gComuTable.unk_5f8.data = gComuTable.data[0x6b];
        gComuTable.unk_5f8.count = gComuTable.size[0x6b] / 6;
    }
    gComuTable.commands = (ComuCommandRow*)gComuTable.data[0x70];
    gComuTable.commandCount = gComuTable.size[0x70] / 10;
    gComuTable.outings.fixedA = (const ComuFixedOuting*)gComuTable.data[0x63];
    gComuTable.outings.fixedACount = gComuTable.size[0x63] / 3;
    gComuTable.outings.fixedB = (const ComuFixedOuting*)gComuTable.data[0x64];
    gComuTable.outings.fixedBCount = gComuTable.size[0x64] / 3;
    gComuTable.outings.randomA = (const ComuRandomOuting*)gComuTable.data[0x65];
    gComuTable.outings.randomACount = gComuTable.size[0x65] / 5;
    gComuTable.outings.randomB = (const ComuRandomOuting*)gComuTable.data[0x66];
    gComuTable.outings.randomBCount = gComuTable.size[0x66] / 5;
    gComuTable.blackouts = (ComuSasoiBlackout*)gComuTable.data[0x68];
    gComuTable.blackoutCount = gComuTable.size[0x68] / 5;
    gComuTable.unk_630.data = gComuTable.data[0x69];
    gComuTable.unk_630.count = gComuTable.size[0x69] / 3;
    gComuTable.sasoi.entries = (ComuSasoiEntry*)gComuTable.data[0x72];
    gComuTable.sasoi.entryCount = gComuTable.size[0x72] / 24;
    gComuTable.sasoi.pairs = (ComuSasoiPair*)gComuTable.data[0x73];
    gComuTable.sasoi.pairCount = gComuTable.size[0x73] / 2;
    gComuTable.giftPoints = gComuTable.data[0x74];
    gComuTable.giftPointCount = gComuTable.size[0x74] / 16;
    gComuTable.slots = (ComuSasoiSlot*)gComuTable.data[0x8b];
    gComuTable.slotCount = gComuTable.size[0x8b] / 3;
    gComuTable.requirements = (ComuRequirementRow*)gComuTable.data[0x75];
    gComuTable.requirementCount = gComuTable.size[0x75] / 2;
    gComuTable.promptsKind3 = (ComuSasoiPrompt*)gComuTable.data[0x77];
    gComuTable.unk_68c = gComuTable.data[0x7f];
    gComuTable.linkFlags = gComuTable.data[0x7e];
    gComuTable.promptsKind4 = (ComuSasoiPrompt*)gComuTable.data[0x78];
    gComuTable.promptsKind6 = (ComuSasoiPrompt*)gComuTable.data[0x79];
    gComuTable.spots = (ComuSpotPos*)gComuTable.data[0x7a];
    gComuTable.records = (ComuTableEntry*)gComuTable.data[0x7b];
    gComuTable.recordCount = gComuTable.size[0x7b] / 26;
    gComuTable.schedule = (ComuScheduleRow*)gComuTable.data[0x80];
    gComuTable.scheduleCount = gComuTable.size[0x80] / 5;
    gComuTable.timeEvents = (ComuSasoiTimeEvent*)gComuTable.data[0x7d];
    gComuTable.timeEventCount = gComuTable.size[0x7d] / 12;
    gComuTable.dayEvents = (ComuDayEvent*)gComuTable.data[0x7c];
    gComuTable.unk_670 = gComuTable.data[0x81];
    gComuTable.rules = (ComuSasoiRule*)gComuTable.data[0x83];
    gComuTable.ruleCount = gComuTable.size[0x83] / 12;
    gComuTable.gifts = (u16 (*)[4])gComuTable.data[0x84];
    gComuTable.unk_684 = (f32*)gComuTable.data[0x85];
    gComuTable.giftThresholds = gComuTable.data[0x86];
    gComuTable.lookups = (ComuLookupRow*)gComuTable.data[0x87];
    gComuTable.lookupCount = gComuTable.size[0x87] / 6;
    gComuTable.linkRows = (ComuLinkRow*)gComuTable.data[0x88];
    gComuTable.linkRowCount = gComuTable.size[0x88] / 8;
}
#pragma opt_loop_invariants reset
#pragma pop
// FUN_003BD870


ComuTable* FUN_003bd870(void)
{
  return &gComuTable;
}
// FUN_003BD880


SiteibiEventTable* Comu_GetSiteibiEvtTable(void)
{
  return &gComuTable.siteibi;
}
// FUN_003BD890


ComuTableRef* func_003bd890(void)
{
  return &gComuTable.unk_5f0;
}
// FUN_003BD8A0


ComuTableRef* func_003bd8a0(void)
{
  return &gComuTable.unk_5f8;
}
#pragma push
/* opt_loop_invariants on: measured off nd 43, object 236/240; on nd 0, object 236/240 (MATCH); retain on. */
#pragma opt_loop_invariants on
// FUN_003BD8B0


u32 FUN_003bd8b0(u32 id, u32 variant, u32 subVariant)
{
  int index = 0;
  ComuLookupRow *entries = gComuTable.lookups;
  int count = gComuTable.lookupCount;
  u32 wildcard = 0xff;

  for (; index < count; index++) {
    ComuLookupRow *entry = &entries[index];

    if (entry->subVariant == wildcard) {
      if (id == entry->id && variant == entry->variant) {
        return entry->result;
      }
    } else if (id == entry->id && variant == entry->variant
               && subVariant == entry->subVariant) {
      return entry->result;
    }
  }

  if ((s32)id >= 0 && (s32)id < 500) {
    return 0;
  }
  if ((s32)id >= 990 && (s32)id < 1000) {
    return 0;
  }
  return (u32)-1;
}
#pragma pop
// FUN_003BD9A0
u16 FUN_003bd9a0(u32 linkId,u32 level)
{
  const ComuLinkRow* rows;
  const ComuLinkRow* row;
  s32 count;
  s32 i;

  i = 0;
  rows = gComuTable.linkRows;
  count = gComuTable.linkRowCount;
  for (; i < count; i++) {
    row = &rows[i];
    if (linkId != row->linkId) {
      continue;
    }
    if (level != row->level) {
      continue;
    }
    if (datIsFlagSet(0xa88) == 1) {
      const ComuLinkRow* found = gComuTable.linkRows;
      return found[i].first;
    } else {
      const ComuLinkRow* found = gComuTable.linkRows;
      return found[i].second;
    }
  }
  return 0;
}
/* Measured: opt_propagation off keeps the row offset for the value reload after the scenario flag check (nd 16 -> 0). */
#pragma push
#pragma opt_propagation off
// FUN_003BDA60
u32 FUN_003bda60(u32 command,u32 sub,u32 id,u32 mode)
{
  ComuCommandRow* rows;
  ComuCommandRow* row;
  s32 count;
  s32 i;

  count = gComuTable.commandCount;
  for (i = 0; i < count; i++) {
    rows = gComuTable.commands;
    row = &rows[i];
    if (command != row->command) {
      continue;
    }
    if (sub != row->sub) {
      continue;
    }
    if (id != row->id) {
      continue;
    }
    if (mode != row->mode) {
      continue;
    }
    if (row->flagId != 0) {
      if (datIsFlagSet(row->flagId) != 1) {
        return gComuTable.commands[i].value;
      }
    } else {
      return row->value;
    }
  }
  return 0xffffffff;
}
#pragma pop
// FUN_003BDB80


float FUN_003bdb80(void)



{

  return *gComuTable.unk_684;

}
// FUN_003BDBA0


const u8* Comu_GetGiftThresholds(void)



{

  return gComuTable.giftThresholds;

}
// FUN_003BDBB0


u16 FUN_003bdbb0(void)



{

  const u16* points = (const u16*)gComuTable.data[0x89];

  return *points;

}

#pragma push
#pragma opt_propagation off
// FUN_003BDBD0
void FUN_003bdbd0(s32 socialLink)
{
    s32 i;
    u32 ready;

    if (func_0016dce0((s16)socialLink) != 0 && FUN_00172a50((s16)socialLink) != 0) {
        for (i = 0; i < 6; i++) {
            if (socialLink != i + 6) {
                if (func_0016dce0((s16)(i + 6)) == 0) {
                    K_Assert("comuFunction.c", 0x1b6);
                }
                if (datSocialLinkLevelIsNotZero((s16)(i + 6)) == 0) {
                    ready = 0;
                } else if (FUN_00172a50((s16)(i + 6)) == 0) {
                    ready = 0;
                } else if (datGetSocialLinkLevel((s16)(i + 6)) >= gComuTable.data[0x8c][i]) {
                    ready = 1;
                } else {
                    ready = 0;
                }
                if (ready) {
                    u16 points = *(const u16*)gComuTable.data[0x8a];
                    /* Retail reads these stored bits as signed at 003bdd00; a signed storage model was nd 41. */
                    FUN_00171960(i + 6, (s16)points);
                }
            }
        }
    }
}
#pragma pop

// FUN_003BDD40

const ComuOutingAgenda* FUN_003bdd40(void)
{
  return &gComuTable.outings;
}

// FUN_003BDD50

ComuSasoiState* FUN_003bdd50(void)
{
  return &gComuTable.sasoi;
}

// FUN_003BDD60


void func_003bdd60(u32 handle,u32 value)



{

  scrCreateTaskFromHeader(handle, gComuTable.scriptHeader, value);

  return;

}

// FUN_003BDD90


const u32* FUN_003bdd90(int index)



{

  const ComuTable* table = &gComuTable;
  const u32* result;

  

  if (0x1e < index) {

    result = 0;

  }

  else {

    /* Retail's bound admits index 0x1e, one past copy2: the read lands on the first word of the next table (siteibi.events). */
    result = table->copy2[index];

  }

  return result;

}

// FUN_003BDDD0

s16* func_003bddd0(void)
{
  return (s16*)gComuTable.data[0x82];
}

// FUN_003BDDE0


void FUN_003bdde0(void)



{
  extern u32 FUN_0016e100(s16 socialLink);
  /* This caller uses the s32 ABI; the settled callers above intentionally materialize long arguments. */
  extern s32 FUN_001717c0(s32 socialLink);
  extern s8 FUN_0016dba0(s16 socialLink);
  extern s16 FUN_00171ac0(s32 socialLink);
  extern void FUN_00171c40(s32 socialLink,s32 value);

  char kind;

  short rank;

  u32 flag;

  int linkId;

  

  for (linkId = 0; linkId < 0x1e; linkId = linkId + 1) {


    if (((((flag = FUN_0016e100((short)linkId)) != 0) &&

          ((flag = FUN_001717c0(linkId)) != 1)) &&

         ((flag = FUN_00172160(linkId)) != 1)) &&

        ((kind = FUN_0016dba0((short)linkId)) != '\n')) {

      FUN_00171960(linkId,1);

      rank = FUN_00171ac0(linkId);

      if (rank < 1) {

        FUN_00171c40(linkId,1);

      }

    }

  }

  return;

}

// FUN_003BDED0


u32 FUN_003bded0(s32 socialLink)
{
  u32 maxLevel;
  s32 reached;

  maxLevel = datGetSocialLinkLevel((s16)socialLink);
  if (maxLevel == 10) {
    return 5;
  }
  reached = FUN_00172160(socialLink);
  if (reached == 1) {
    return 4;
  }
  reached = FUN_001717c0(socialLink);
  if (reached == 1) {
    return 3;
  }
  reached = FUN_00172660(socialLink);
  if (reached == 1) {
    reached = FUN_003be1c0(socialLink, maxLevel + 1);
    if (reached == 1) {
      return 2;
    }
    return 1;
  }
  return 0;
}

// FUN_003BDFC0


u8 FUN_003bdfc0(int linkId)



{

  u32 valid;

  

  valid = func_0016dce0((short)linkId);

  if (valid == 0) {

    K_Assert("comuFunction.c",0x291);

  }

  return gComuTable.linkFlags[linkId];

}

// FUN_003BE020
u32 FUN_003be020(s32 unused, void* record, u32 socialLink)
{
    SceneComuSpot* spot = record;
    ComuRequirementRow* requirements;
    s32 count;
    s32 i;
    s32 id;
    s32 level;
    s32 minLevel;
    ComuSpotPos* pos;

    requirements = gComuTable.requirements;
    count = gComuTable.requirementCount;
    for (i = 0; i < count; i++) {
        id = requirements[i].socialLink;
        if (socialLink != id) {
            continue;
        }
        minLevel = requirements[i].minLevel;
        if (FUN_00172a50((s16)id) == 0) {
            continue;
        }
        if (datSocialLinkLevelIsNotZero((s16)id) == 1) {
            level = datGetSocialLinkLevel((s16)id);
        } else {
            level = 0;
        }
        if (level < minLevel) {
            continue;
        }
        if (level > 0 && (FUN_001717c0(id) == 1 || FUN_00172160(id) == 1)) {
            continue;
        }
        pos = &gComuTable.spots[id - 6];
        spot->pos = *pos;
        spot->socialLink = id;
        return 1;
    }
    return 0;
}

// FUN_003BE1A0

u8 FUN_003be1a0(ComuSasoiCandidate* record)
{
  return record->promptCount == 3;
}

/* Measured: opt_loop_invariants on lifts the field index scale out of the record scan (nd 111 -> 0). */
#pragma push
#pragma opt_loop_invariants on
// FUN_003BE1C0
u32 FUN_003be1c0(u32 id, s32 fieldIndex)
{
  s32 count;
  s32 i;

  count = gComuTable.recordCount;
  if (fieldIndex < 2) {
    return 0;
  }

  for (i = 0; i < count; i++) {
    ComuTableEntry *rows = gComuTable.records;
    if (id == rows[i].id && rows[i].flags[fieldIndex - 2] != 0 &&
        datGetFlag(rows[i].flags[fieldIndex - 2]) == 0) {
      return 1;
    }
  }
  return 0;
}
#pragma pop

/* The prompt of a link's record in the comu table, NULL when the table has none. */
static inline ComuSasoiPrompt* comuFindRecordPrompt(u32 comuId)
{
    s32 count;
    s32 i;

    count = gComuTable.recordCount;
    for (i = 0; i < count; i++) {
        if (comuId == gComuTable.records[i].id) {
            return &gComuTable.records[i].prompt;
        }
    }
    return NULL;
}

/* Candidate record builder: fills a ComuSasoiCandidate (or the pending request's entry) with the prompts of one link for one kind
   (0..5: rank of the link; 7: pending invitation). `advance` raises the link's rank (kind 1) or picks the invitation by *choice (kind 7).
   Retail clears the third halfword's high byte only in kind 3 (ComuSasoiPrompt.flag).
   measured: opt_loop_invariants and opt_lifetimes together 22 edits; loop_invariants alone 40, lifetimes alone 24, neither 42; the kind 2
   search as an inlined find-or-NULL helper (the NULL assignment sits after the loop, where retail has it) and reading
   gComuTable.records at each use (the loop-invariant load lands after `i = 0`) closed the last 22. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
// FUN_003BE2A0
u32 FUN_003be2a0(s32 advance, s32* choice, u32 comuId, u32 kind, void* record)
{
    ComuSasoiState* state;
    s32 rank;
    s32 level;
    ComuSasoiCandidate* candidate = record;
    s32 linkIndex;
    ComuSasoiPrompt* recordPrompt;
    s32 count;
    ComuSasoiEntry* invite;
    ComuSasoiRankRow* row;
    ComuSasoiEntry* entries;
    s32 i;
    ComuSasoiPrompt* levelPrompts;
    s32 tableCount;
    s32 j;
    s32 matches;
    ComuTable* table;
    u16 list[0x20];

    table = &gComuTable;
    count = 0;
    if (func_0016dce0((s16)comuId) == 0) {
        K_Assert("comuFunction.c", 0x32a);
    }
    memset(candidate, 0, sizeof(ComuSasoiCandidate));
    candidate->comuId = comuId;
    candidate->kind = kind;
    level = datGetSocialLinkLevel((s16)comuId);
    if (level <= 0) {
        return 0;
    }
    switch (kind) {
    case 0:
        if (table->copy0[comuId] == NULL) {
            K_Assert("comuFunction.c", 0x339);
        }
        rank = func_0016dd20((s16)comuId);
        if (rank > 9) {
            rank = 9;
        }
        row = &table->copy0[comuId]->rows[(level - 1) * 10 + rank];
        count += 2;
        candidate->prompts[0] = row->prompts[0];
        candidate->prompts[1] = row->prompts[1];
        if (row->spotLink != 0) {
            if (FUN_003be020(comuId, candidate, row->spotLink) == 1) {
                count++;
            }
        }
        break;
    case 1:
        if (table->copy1[comuId] == NULL) {
            K_Assert("comuFunction.c", 0x351);
        }
        levelPrompts = table->copy1[comuId]->levels[level - 1];
        candidate->prompts[0] = levelPrompts[0];
        candidate->prompts[1] = levelPrompts[1];
        candidate->prompts[2] = levelPrompts[2];
        candidate->prompts[3] = levelPrompts[3];
        count = 3;
        if (advance == 1) {
            func_0016e410((s16)comuId, (s8)(level + 1));
        }
        break;
    case 2:
        recordPrompt = comuFindRecordPrompt(comuId);
        if (recordPrompt == NULL) {
            K_Assert("comuFunction.c", 0x365);
        }
        candidate->prompts[0] = *recordPrompt;
        count = 1;
        break;
    case 3:
        candidate->prompts[0] = gComuTable.promptsKind3[comuId];
        candidate->prompts[0].flag = 0;
        count = 1;
        break;
    case 4:
        candidate->prompts[0] = gComuTable.promptsKind4[comuId];
        count = 1;
        break;
    case 5:
        if (table->copy0[comuId] == NULL) {
            K_Assert("comuFunction.c", 0x37d);
        }
        candidate->prompts[0] = table->copy0[comuId]->closing;
        count = 1;
        break;
    case 6:
        if (FUN_00172a50((s16)comuId) == 0) {
            K_Assert("comuFunction.c", 0x388);
        }
        linkIndex = func_003c2570(comuId);
        candidate->prompts[0] = gComuTable.promptsKind6[(comuId - 6) * 4 + linkIndex];
        count = 1;
        break;
    case 7:
        state = &gComuTable.sasoi;
        matches = 0;
        entries = state->entries;
        tableCount = state->entryCount;
        for (i = 0; i < tableCount; i++) {
            if (comuId == entries[i].comuId) {
                if (matches >= 0x20) {
                    break;
                }
                list[matches] = i;
                matches++;
            }
        }
        if (matches == 0) {
            K_Assert("comuFunction.c", 0x3b3);
            return 0;
        }
        if (advance == 1) {
            invite = &entries[list[*choice]];
        } else {
            if (level < 2 || level >= 10) {
                K_Assert("comuFunction.c", 0x3ca);
            }
            invite = &entries[list[level - 2]];
        }
        candidate->prompts[0] = invite->prompts[0];
        candidate->prompts[1] = invite->prompts[1];
        for (j = 0; j < 5; j++) {
            candidate->values[j] = invite->values[j];
        }
        count = 2;
        break;
    default:
        break;
    }
    candidate->promptCount = count;
    return 1;
}
#pragma opt_lifetimes reset
#pragma opt_loop_invariants reset
#pragma pop

// FUN_003BE8E0
u32 FUN_003be8e0(s32 socialLink, void* entry)
{
  u32 rank;
  s32 maxLevel;
  s32 reached;

  if ((socialLink >= 0x1e) || (socialLink < 0)) {
    K_Assert("comuFunction.c",0x3e8);
  }

  maxLevel = datGetSocialLinkLevel((s16)socialLink);
  if (maxLevel == 10) {
    rank = 5;
  }
  else {
    reached = FUN_00172160(socialLink);
    if (reached == 1) {
      rank = 4;
    }
    else {
      reached = FUN_001717c0(socialLink);
      if (reached == 1) {
        rank = 3;
      }
      else {
        reached = FUN_00172660(socialLink);
        if (reached == 1) {
          reached = FUN_003be1c0(socialLink, maxLevel + 1);
          if (reached == 1) {
            rank = 2;
          }
          else {
            rank = 1;
          }
        }
        else {
          rank = 0;
        }
      }
    }
  }

  FUN_003be2a0(0, 0, socialLink, rank, entry);
  return 1;
}

// FUN_003BEA20
u32 FUN_003bea20(s32 promptIndex, const ComuSasoiCandidate* entry)
{
    if (promptIndex >= 4) {
        K_Assert("comuFunction.c", 0x3f9);
    }
    if ((u8)entry->prompts[promptIndex].messageId >= 0x2a) {
        K_Assert("comuFunction.c", 0x3fb);
    }
    return (u8)entry->prompts[promptIndex].messageId;
}

// FUN_003BEAB0
u32 FUN_003beab0(u32 first, u32 second, s32* outIndex)
{
  ComuDayEvent* rows;
  s32 i;

  i = 0;
  rows = gComuTable.dayEvents;
  for (; i < 0x40; i++) {
    if (first != rows[i].month) {
      continue;
    }
    if (second != rows[i].day) {
      continue;
    }
    *outIndex = i;
    return 1;
  }
  return 0;
}


// FUN_003BEB10


ComuDayEvent* FUN_003beb10(int index)



{
  if ((index < 0) || !(index < 0x40)) {

    K_Assert("comuFunction.c",0x416);

  }

  return &gComuTable.dayEvents[index];

}

// FUN_003BEB70


void FUN_003beb70(int linkId)



{

  u32 valid;

  

  valid = func_0016dce0((short)linkId);

  if (valid == 0) {

    K_Assert("comuFunction.c",0x422);

  }

  datSetFlag(linkId + 0x9d0,1);

  return;

}

/* measured: FUN_003beca0 matches only with auto_inline on here (the call form leaves nd 8); retail carries this body (K_Assert line 0x42b) inline in FUN_003beca0, and FUN_003bebd0 keeps its own copy. */
#pragma push
#pragma auto_inline on
// FUN_003BEBD0
u8 FUN_003bebd0(int socialLink)
{
    u32 flag;

    flag = func_0016dce0(socialLink);
    if (flag == 0) {
        K_Assert("comuFunction.c", 0x42b);
    }
    flag = datGetFlag(socialLink + 0x9d0);
    if (flag == 1) {
        return 1;
    }
    return 0;
}
#pragma pop

// FUN_003BEC50


void FUN_003bec50(void)



{

  int linkId;

  

  for (linkId = 0; linkId < 0x1e; linkId = linkId + 1) {

    datSetFlag(linkId + 0x9d0,0);

  }

  return;

}

// FUN_003BECA0
s32 FUN_003beca0(u32* out)
{
    ComuScheduleRow* schedule;
    s32 scheduleCount;
    s32 month;
    s32 day;
    s32 i;
    s32 found;
    s32 id;
    s32 level;
    s32 minLevel;
    s32 maxLevel;
    s32 eventMonth;
    s32 eventDay;

    found = 0;
    scheduleCount = gComuTable.scheduleCount;
    schedule = gComuTable.schedule;
    eventMonth = 0;
    eventDay = 0;
    month = clndGetCurrentMonth();
    day = clndGetCurrentDay();
    if (FUN_003c2b40(&eventMonth, &eventDay) == 0) {
        return 0;
    }
    for (i = 0; i < scheduleCount; i++) {
        if (month != schedule[i].month || day != schedule[i].day) {
            continue;
        }
        id = schedule[i].socialLink;
        minLevel = schedule[i].minLevel;
        maxLevel = schedule[i].maxLevel;
        level = datGetSocialLinkLevel((s16)id);
        if (minLevel <= level && maxLevel >= level && (level != 9 || FUN_00172660(id) != 1)) {
            if (FUN_003bebd0(id) != 1 && func_003c2c50(id) != 0) {
                out[found] = id;
                found++;
            }
        }
    }
    return found;
}

/* measured: FUN_003bee80 differing words 65 -> 0 with opt_loop_invariants on (the sort loops keep the table bases in registers). */
#pragma push
#pragma opt_loop_invariants on
// FUN_003BEE80
s16* FUN_003bee80(s32 socialLink, s32* count)
{
    extern s16 DAT_0095b730[];
    s32 arcana;
    s32 i;
    s32 sortI;
    s32 sortJ;
    s32 n;
    s32 nextIndex;
    s32 nextLevel;
    s32 level;
    s32 personaLevel;
    u16 swapA;
    u16 swapB;
    u16 flags;

    arcana = func_0016df30(socialLink);
    n = 0;
    level = func_0016d280(datGetNextExp(1)) & 0xff;
    nextIndex = -1;
    nextLevel = 9999;
    for (i = 1; i < 0x100; i++) {
        if (arcana != gPersonaTable[i].arcana) {
            continue;
        }
        flags = gPersonaTable[i].flags;
        if ((flags & 0x10) || (flags & 8) || ((flags & 0x40) && datGetSocialLinkLevel(socialLink) != 10)) {
            continue;
        }
        personaLevel = gPersonaTable[i].baseLevel;
        if (personaLevel <= level) {
            if (n >= 0xf) {
                K_Assert("comuFunction.c", 0x4b2);
            }
            DAT_0095b730[n] = i;
            n++;
        } else if (personaLevel < nextLevel) {
            nextLevel = personaLevel;
            nextIndex = i;
        }
    }
    if (nextIndex != -1) {
        if (n >= 0xf) {
            K_Assert("comuFunction.c", 0x4c4);
        }
        DAT_0095b730[n] = nextIndex;
        n++;
    }
    *count = n;
    for (sortI = 0; sortI < n - 1; sortI++) {
        for (sortJ = sortI + 1; sortJ < n; sortJ++) {
            swapA = DAT_0095b730[sortI];
            swapB = DAT_0095b730[sortJ];
            if (gPersonaTable[swapB].baseLevel < gPersonaTable[swapA].baseLevel) {
                DAT_0095b730[sortI] = swapB;
                DAT_0095b730[sortJ] = swapA;
            }
        }
    }
    if (n == 0) {
        K_Assert("comuFunction.c", 0x4dd);
    }
    return DAT_0095b730;
}
#pragma pop

// FUN_003BF130


u32 FUN_003bf130(void)



{

  u32 result;

  u32 status;

  

  status = adminiGetNowSeqId();

  if ((status == 0) && ((status = adminiGetNextSeqId()) == -1)) {

    result = 1;

  }

  else {

    result = 0;

  }

  return result;

}

// FUN_003BF180


void FUN_003bf180(u32 value0,u32 value1,u32 value2)



{
  struct {
    u8 data[12];
    u32 value0;
    u32 value1;
    u32 value2;
    u32 pad;
  } packet;

  memset(packet.data,0,0x1c);

  packet.value0 = value0;
  packet.value1 = value1;
  packet.value2 = value2;

  adminiChangeSeq(3,packet.data,0x1c,0);
  return;
}

// FUN_003BF200


u32 FUN_003bf200(s32 majorNo, s32 minorNo, s32 targetMajor, s32 targetMinor)



{

  u32 match;

  u32 result;

  

  if (targetMajor == 0xff) {

    result = func_0017e050(targetMinor,majorNo,minorNo);

    match = result == 1;

  }

  else if ((majorNo == targetMajor) && (minorNo == targetMinor)) {

    match = 1;

  }

  else {

    match = 0;

  }

  return match;

}

// FUN_003BF270


u32

FUN_003bf270(s32 month, s32 day, s32 startMonth, s32 startDay, s32 endMonth, s32 endDay)



{
  if (startMonth > endMonth || ((startMonth == endMonth) && (endDay < startDay))) {
    if (startMonth <= month) {
      if (startMonth == month) {
        if (startDay <= day) {
          return 1;
        }
      } else {
        return 1;
      }
    } else {
      if (!(endMonth < month)) {
        if (endMonth == month) {
          if (!(endDay < day)) {
            return 1;
          }
        } else {
          return 1;
        }
      }
    }
  } else if ((startMonth <= month) && (month <= endMonth)) {
    if (startMonth == month) {
      if (startDay <= day) {
        return 1;
      }
    } else {
      if (endMonth == month) {
        if (!(endDay < day)) {
          return 1;
        }
      } else {
        return 1;
      }
    }
  }
  return 0;
}

// FUN_003BF370
void* FUN_003bf370(KwlnTask* task)
{
  SceneBootState* state;
  SceneSoundRequest request;
  u32 result;
  u32 triggered;
  DatSocialLinkBlock* sceneRes;
  s32 complete;
  int phase;

  state = kwlnTaskGetWorkData(task);
  sceneRes = datGetActiveSocialLinkPtr();
  phase = state->phase;

  switch (phase) {
  case 0:
    DAT_007ce66c = 0;
    state->phase = 1;
    break;
  case 1:
    result = func_003c3e80(&sceneRes->event_1e4);
    if (result == 0) {
      state->phase = 2;
    }
    break;
  case 2:
    state->brief = 0;
    state->briefMax = 2;
    state->phase = 3;
    break;
  case 3:
    if (state->brief >= state->briefMax) {
      state->brief = 0;
      state->briefMax = 0;
      triggered = 1;
    }
    else {
      state->brief = state->brief + 1;
      triggered = 0;
    }
    if (triggered == 0) {
      break;
    }
    memset(&request, 0, 0x1c);
    request.id = 0x35d;
    request.arg = 1;
    request.flag = 0;
    adminiChangeSeq(3, &request, 0x1c, 0);
    state->phase = 4;
    break;
  case 4:
    if (adminiGetNowSeqId() == 0 && adminiGetNextSeqId() == -1) {
      complete = 1;
    } else {
      complete = 0;
    }
    if (complete == 1) {
      return KWLNTASK_STOP;
    }
    break;
  }
  return KWLNTASK_CONTINUE;
}

// FUN_003BF510
void* FUN_003bf510(KwlnTask* task)
{
  SceneBootState* state;
  u32 result;
  DatSocialLinkBlock* sceneRes;
  s32 complete;

  state = kwlnTaskGetWorkData(task);
  sceneRes = datGetActiveSocialLinkPtr();

  switch (state->phase) {
  case 0:
    state->phase = 1;
    break;
  case 1:
    result = func_003c3e80(&sceneRes->event_248);
    if (result == 0) {
      state->phase = 2;
    }
    break;
  case 2:
    return KWLNTASK_STOP;
  case 3:
    if (adminiGetNowSeqId() == 0 && adminiGetNextSeqId() == -1) {
      complete = 1;
    } else {
      complete = 0;
    }
    if (complete == 1) {
      return KWLNTASK_STOP;
    }
    break;
  default:
    break;
  }

  return KWLNTASK_CONTINUE;
}

// FUN_003BF610
void* FUN_003bf610(KwlnTask* task)
{
    ComuTimerWork* work;
    u32 status;
    u32 done;
    u16 packet[14];

    work = (ComuTimerWork*)kwlnTaskGetWorkData(task);
    switch (work->state) {
    case 0:
        work->timer = 0;
        work->timerMax = 2;
        work->state = 1;
        break;
    case 1:
        memset(packet, 0, 0x1c);
        packet[0] = 7;
        packet[1] = 1;
        packet[2] = 0;
        packet[4] = 0;
        adminiChangeSeq(2, packet, 0x1c, 0);
        work->state = 2;
        break;
    case 2:
        status = adminiGetNowSeqId();
        if ((status == 0) && ((status = adminiGetNextSeqId()) == -1)) {
            done = 1;
        }
        else {
            done = 0;
        }
        if (done == 1) {
            return KWLNTASK_STOP;
        }
        break;
    }
    return KWLNTASK_CONTINUE;
}

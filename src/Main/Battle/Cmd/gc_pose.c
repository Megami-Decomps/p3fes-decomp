#include "Utils.h"
#include "Main/Battle/Cmd/bp_tut.h"
#include "include_asm.h"
#include "Main/Battle/Cmd/gc_pose.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Kernel/Kwln/kwln.h"
#include "Kosaka/k_assert.h"
#include "rw/rprandom.h"
#include "rw/rwplcore.h"
#include "rw/rtquat.h"

static void gcPoseInitRandomPositionDefaults(GcPoseController* pose);
static void gcPose0024f410(GcPoseController* pose);
static void gcPoseInitTranslationPosition(GcPoseController* pose);
static void gcPoseBuildRandomPositionControlPoints(GcPoseController* pose, const RwV3d* offset);
static void gcPoseInitRandomRotationDefaults(GcPoseController* pose);
static void gcPoseBuildRandomRotationControlPoints(GcPoseController* pose, const RwV3d* offset);


void gcPoseAdvance(GcPoseController* pose, s32 delta);







/* Recovered battle-misc support prelude */
void gcPoseProjectToScreen(float* output, const RwV3d* input);


static inline GcPoseManager* gcPoseGetManager(void)
{
    K_ASSERT(gGcPoseManager != NULL, 0x5d);
    return gGcPoseManager;
}

// FUN_0024DA00
void gcPoseInit(GcPoseManager* work)
{
    work->head = NULL;
    work->tail = NULL;
    gGcPoseManager = work;
}

// FUN_0024DA20
void gcPoseShutdown(void)
{
    K_ASSERT(gGcPoseManager != NULL, 0x5d);
    gGcPoseManager = NULL;
}

// FUN_0024DA60
void gcPoseRegister(void* node)
{
    GcPoseController* pose = node;
    GcPoseManager* list = gcPoseGetManager();

    pose->flags = 0;
    pose->field_0x10 = 0;
    if (list->head != NULL) {
        pose->prev = list->tail;
        pose->next = NULL;
        list->tail->next = pose;
        list->tail = pose;
    } else {
        pose->next = NULL;
        pose->prev = NULL;
        list->head = pose;
        list->tail = pose;
    }
}

// FUN_0024DAF0
void gcPoseUnregister(void* node)
{
    GcPoseManager* list = gcPoseGetManager();
    GcPoseController* pose = node;
    GcPoseController* link;

    link = pose->next;
    if (link != NULL) {
        link->prev = pose->prev;
    }
    link = pose->prev;
    if (link != NULL) {
        link->next = pose->next;
    }
    if (pose == list->head) {
        list->head = pose->next;
    }
    if (pose == list->tail) {
        list->tail = pose->prev;
    }
}

// Provisional name: 'Advance' vs 'Update' split between the manager loop and the per-controller step; adds 0x10000 (one frame in 16.16) to every started controller's time
// FUN_0024DB90
void gcPoseAdvanceAll(void)
{
    GcPoseController* pose = gcPoseGetManager()->head;

    while (pose != NULL) {
        if ((~pose->flags & 1u) == 0) {
            gcPoseAdvance(pose, 0x10000);
        }
        pose = pose->next;
    }
}

/* Update every pose controller.
 * queueCount = 0 and gcPoseUpdate (gcPoseUpdate) for every controller of the list. */
// Provisional name: same split as gcPoseAdvanceAll
// FUN_0024DC10
void gcPoseUpdateAll(void)
{
    GcPoseManager* list = gcPoseGetManager();
    GcPoseController* pose;

    list->queueCount = 0;
    pose = list->head;
    while (pose != NULL) {
        gcPoseUpdate(pose);
        pose = pose->next;
    }
}

static inline f32 gcPoseRandomExtent(f32 extent)
{
    return extent / 2.0f -
        extent * (f32)(RpRandom() & 0xfff) / 4096.0f;
}

/*
 * Resolves the pose controllers queued in `queue` (a stack, dependants pushed on top): a controller
 * whose inputs are all up to date computes its value, clears its dirty flag (2) and is popped.
 * measured: gcPoseUpdate with neither pragma 162 edit instructions, opt_loop_invariants on (hoists up.y and
 * up.z into $f21/$f20) 161, opt_lifetimes on (the shared counter `i` gets one register per loop) 88, both -> 4;
 * a `motion` pointer in the two case-3 arms (its `&motion->target` argument is computed first) -> 0.
 */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Evaluate one pose controller for this flip (position and rotation).
 * Evaluates one controller each flip: interpolates the position (fixed, random segment, follow, translation) and
 * rotation (value, follow, motion, random) with gcPoseBuildRandomPositionControlPoints / gcPoseGetPosition / gcPoseGetVectorPtr /
 * gcPoseGetRotation / gcPoseBuildRandomRotationControlPoints and the ... */
// Provisional name: evaluates one controller (position modes 0..3, type-1 difference, rotation modes 0..4) via a queue of source controllers; the kind names are read from the bodies
// FUN_0024DC90
void gcPoseUpdate(void* camera)
{
    GcPoseManager* list = gcPoseGetManager();
    s32 queued;
    s32 i;
    GcPoseController* pose;
    RwV3d value;
    RwV3d other;
    RwV3d reverse;
    RwV3d first;
    RwV3d second;
    RwV3d perp;
    RwV3d up = { 0.0f, 0.0f, 1.0f };
    RwV3d axis;
    RtQuat quat;
    RtQuat product;
    RtQuat next;

    K_ASSERT(list->queueCount == 0, 0xe6);
    list->queue[list->queueCount] = camera;
    list->queueCount++;

    while (list->queueCount != 0) {
        pose = list->queue[list->queueCount - 1];
        if ((pose->flags & 1) && (pose->flags & GC_POSE_DIRTY)) {
            switch (pose->type) {
                case 0:
                    switch (pose->state.position.mode) {
                        case 1: {
                            GcPosePositionRandomData* data = &pose->state.position.data.random;
                            f32 t;

                            t = (f32)pose->field_0x10 / (f32)(data->segmentFrames << 16);
                            if (pose->field_0x10 >= (data->segmentFrames << 16)) {
                                value.x = data->controlPoint.x - data->anchor.x;
                                value.y = data->controlPoint.y - data->anchor.y;
                                value.z = data->controlPoint.z - data->anchor.z;
                                reverse.x = -value.x;
                                reverse.y = -value.y;
                                reverse.z = -value.z;
                                data->sample = data->anchor;
                                value.x = gcPoseRandomExtent(data->randomExtent);
                                value.y = gcPoseRandomExtent(data->randomExtent);
                                value.z = gcPoseRandomExtent(data->randomExtent);
                                data->anchor = value;
                                gcPoseBuildRandomPositionControlPoints(pose, &reverse);
                                pose->field_0x10 = 0;
                                t = (f32)pose->field_0x10 / (f32)(data->segmentFrames << 16);
                            }
                            pose->state.position.value.x =
                                data->sample.x * (1.0f - t) * (1.0f - t) * (1.0f - t) +
                                3.0f * data->shiftedSample.x * t * (1.0f - t) * (1.0f - t) +
                                3.0f * data->controlPoint.x * t * t * (1.0f - t) +
                                data->anchor.x * t * t * t;
                            pose->state.position.value.y =
                                data->sample.y * (1.0f - t) * (1.0f - t) * (1.0f - t) +
                                3.0f * data->shiftedSample.y * t * (1.0f - t) * (1.0f - t) +
                                3.0f * data->controlPoint.y * t * t * (1.0f - t) +
                                data->anchor.y * t * t * t;
                            pose->state.position.value.z =
                                data->sample.z * (1.0f - t) * (1.0f - t) * (1.0f - t) +
                                3.0f * data->shiftedSample.z * t * (1.0f - t) * (1.0f - t) +
                                3.0f * data->controlPoint.z * t * t * (1.0f - t) +
                                data->anchor.z * t * t * t;
                            pose->state.position.value.x *= data->scale;
                            pose->state.position.value.y *= data->scale;
                            pose->state.position.value.z *= data->scale;
                            break;
                        }
                        case 0:
                            break;
                        case GC_POSITION_VECTOR: {
                            GcPoseController** poses = pose->state.position.data.vector.values;

                            queued = 0;
                            for (i = 0; i < 3; i++) {
                                if (poses[i] != NULL && (~poses[i]->flags & 2u) == 0) {
                                    K_ASSERT(list->queueCount < 0x80, 0x132);
                                    list->queue[list->queueCount++] = poses[i];
                                    queued = 1;
                                }
                            }
                            if (queued) {
                                continue;
                            }
                            value.x = 0.0f;
                            value.y = 0.0f;
                            value.z = 0.0f;
                            for (i = 0; i < 3; i++) {
                                if (poses[i] != NULL) {
                                    gcPoseGetPosition(poses[i], &other);
                                    value.x += other.x;
                                    value.y += other.y;
                                    value.z += other.z;
                                }
                            }
                            pose->state.position.value = value;
                            break;
                        }
                        case GC_POSITION_TRANSLATION: {
                            GcPoseTranslationData* data = &pose->state.position.data.translation;
                            f32 t;

                            if (pose->state.position.data.translation.flags & GC_TRANSLATION_RUNNING) {
                                if (pose->field_0x10 >= data->duration) {
                                    pose->field_0x10 = data->duration;
                                }
                            }
                            if (data->flags & GC_TRANSLATION_RUNNING) {
                                switch (data->active) {
                                    case 0:
                                        t = (f32)pose->field_0x10 / (f32)data->duration;
                                        value = data->direction;
                                        other = data->acceleration;
                                        other.x -= data->direction.x;
                                        other.y -= data->direction.y;
                                        other.z -= data->direction.z;
                                        other.x *= t;
                                        other.y *= t;
                                        other.z *= t;
                                        pose->state.position.value.x = other.x + value.x;
                                        pose->state.position.value.y = other.y + value.y;
                                        pose->state.position.value.z = other.z + value.z;
                                        break;
                                    case 1: {
                                        f32 half;
                                        f32 x;
                                        f32 y;
                                        f32 z;
                                        t = (f32)pose->field_0x10 / 1966080.0f;
                                        half = 0.5f * t;
                                        x = data->acceleration.x * half;
                                        y = data->acceleration.y * half;
                                        z = data->acceleration.z * half;
                                        x += data->direction.x;
                                        y += data->direction.y;
                                        z += data->direction.z;
                                        x *= t;
                                        y *= t;
                                        z *= t;
                                        value.x = data->start.x + x;
                                        value.y = data->start.y + y;
                                        value.z = data->start.z + z;
                                        pose->state.position.value = value;
                                        break;
                                    }
                                }
                            }
                            if ((data->flags & GC_TRANSLATION_RUNNING) && pose->field_0x10 >= data->duration) {
                                data->flags &= ~1;
                            }
                            break;
                        }
                        default:
                            K_ASSERT(0, 0x17d);
                            break;
                    }
                    break;
                case 1:
                    switch (pose->state.position.mode) {
                        case 0:
                            break;
                        case 1: {
                            GcPoseController** poses = pose->state.position.data.vector.values;

                            queued = 0;
                            for (i = 0; i < 2; i++) {
                                if ((~poses[i]->flags & 2u) == 0) {
                                    K_ASSERT(list->queueCount < 0x80, 0x198);
                                    list->queue[list->queueCount++] = poses[i];
                                    queued = 1;
                                }
                            }
                            if (queued) {
                                continue;
                            }
                            gcPoseGetPosition(poses[0], &value);
                            gcPoseGetPosition(poses[1], &other);
                            pose->state.position.value.x = other.x - value.x;
                            pose->state.position.value.y = other.y - value.y;
                            pose->state.position.value.z = other.z - value.z;
                            break;
                        }
                        default:
                            K_ASSERT(0, 0x1a9);
                            break;
                    }
                    break;
                case 2:
                    switch (pose->state.rotation.mode) {
                        case 0:
                            break;
                        case 1: {
                            GcPoseController** poses = pose->state.rotation.data.vector.values;
                            RwV3d* directionA;
                            RwV3d* directionB;
                            f32 dot;

                            queued = 0;
                            for (i = 0; i < 2; i++) {
                                if ((~poses[i]->flags & 2u) == 0) {
                                    K_ASSERT(list->queueCount < 0x80, 0x1c4);
                                    list->queue[list->queueCount++] = poses[i];
                                    queued = 1;
                                }
                            }
                            if (queued) {
                                continue;
                            }
                            directionA = gcPoseGetVectorPtr(poses[0]);
                            directionB = gcPoseGetVectorPtr(poses[1]);
                            RwV3dNormalize(&first, directionA);
                            RwV3dNormalize(&second, directionB);
                            dot = first.x * second.x + first.y * second.y + first.z * second.z;
                            perp.x = second.x - first.x * dot;
                            perp.y = second.y - first.y * dot;
                            perp.z = second.z - first.z * dot;
                            RwV3dNormalize(&perp, &perp);
                            dot = perp.x * up.x + perp.y * up.y + perp.z * up.z;
                            if (dot == -1.0f || dot == 1.0f) {
                                axis.x = 0.0f;
                                axis.y = 1.0f;
                                axis.z = 0.0f;
                            } else {
                                axis.x = perp.y * up.z - perp.z * up.y;
                                axis.y = perp.z * up.x - perp.x * up.z;
                                axis.z = perp.x * up.y - perp.y * up.x;
                            }
                            RtQuatRotate(&pose->state.rotation.value, &axis, 180.0f * (dot - 1.0f) / 2.0f, rwCOMBINEREPLACE);
                            dot = second.x * perp.x + second.y * perp.y + second.z * perp.z;
                            if (dot == -1.0f || dot == 1.0f) {
                                axis.x = 0.0f;
                                axis.y = 1.0f;
                                axis.z = 0.0f;
                            } else {
                                axis.x = second.y * perp.z - second.z * perp.y;
                                axis.y = second.z * perp.x - second.x * perp.z;
                                axis.z = second.x * perp.y - second.y * perp.x;
                            }
                            RtQuatRotate(&pose->state.rotation.value, &axis, 180.0f * (dot - 1.0f) / 2.0f, rwCOMBINEPOSTCONCAT);
                            break;
                        }
                        case GC_ROTATION_VECTOR: {
                            GcPoseController** poses = pose->state.rotation.data.vector.values;
                            s32 haveFirst;

                            queued = 0;
                            for (i = 0; i < 3; i++) {
                                if (poses[i] != NULL && (~poses[i]->flags & 2u) == 0) {
                                    K_ASSERT(list->queueCount < 0x80, 0x212);
                                    list->queue[list->queueCount++] = poses[i];
                                    queued = 1;
                                }
                            }
                            if (queued) {
                                continue;
                            }
                            haveFirst = 0;
                            for (i = 0; i < 3; i++) {
                                if (poses[i] != NULL) {
                                    if (haveFirst == 0) {
                                        gcPoseGetRotation(poses[i], &quat);
                                        haveFirst = 1;
                                    } else {
                                        gcPoseGetRotation(poses[i], &next);
                                        product.real = quat.real * next.real -
                                            (quat.imag.x * next.imag.x + quat.imag.y * next.imag.y + quat.imag.z * next.imag.z);
                                        product.imag.x = quat.imag.y * next.imag.z - quat.imag.z * next.imag.y;
                                        product.imag.y = quat.imag.z * next.imag.x - quat.imag.x * next.imag.z;
                                        product.imag.z = quat.imag.x * next.imag.y - quat.imag.y * next.imag.x;
                                        product.imag.x += next.imag.x * quat.real;
                                        product.imag.y += next.imag.y * quat.real;
                                        product.imag.z += next.imag.z * quat.real;
                                        product.imag.x += quat.imag.x * next.real;
                                        product.imag.y += quat.imag.y * next.real;
                                        product.imag.z += quat.imag.z * next.real;
                                        quat = product;
                                    }
                                }
                            }
                            pose->state.rotation.value = quat;
                            break;
                        }
                        case GC_ROTATION_MOTION: {
                            GcPoseRotationMotionData* data = &pose->state.rotation.data.motion;
                            f32 t;

                            if (pose->state.rotation.data.motion.flags & GC_ROTATION_MOTION_RUNNING) {
                                if (pose->field_0x10 >= data->duration) {
                                    pose->field_0x10 = data->duration;
                                }
                            }
                            if (data->flags & GC_ROTATION_MOTION_RUNNING) {
                                switch (data->active) {
                                    case 0: {
                                        GcPoseRotationKinematics* motion = &data->motion;
                                        t = (f32)pose->field_0x10 / (f32)data->duration;
                                        RtQuatRotate(&pose->state.rotation.value, &motion->target,
                                                     360.0f * ((motion->startAngle + t * (motion->endAngle - motion->startAngle)) / 6.2831855f),
                                                     rwCOMBINEREPLACE);
                                        break;
                                    }
                                    case 1: {
                                        GcPoseRotationKinematics* motion = &data->motion;
                                        t = (f32)pose->field_0x10 / 1966080.0f;
                                        RtQuatRotate(&pose->state.rotation.value, &motion->target,
                                                     360.0f * ((motion->startAngle + (motion->velocity * t + 0.5f * motion->acceleration * t * t)) / 6.2831855f),
                                                     rwCOMBINEREPLACE);
                                        break;
                                    }
                                }
                            }
                            if ((data->flags & GC_ROTATION_MOTION_RUNNING) && pose->field_0x10 >= data->duration) {
                                data->flags &= ~1;
                            }
                            break;
                        }
                        case GC_ROTATION_RANDOM: {
                            GcPoseRotationRandomData* data = &pose->state.rotation.data.random;
                            f32 t;

                            t = (f32)pose->field_0x10 / (f32)(data->segmentFrames << 16);
                            if (pose->field_0x10 >= (data->segmentFrames << 16)) {
                                value.x = data->controlPoint.x - data->anchor.x;
                                value.y = data->controlPoint.y - data->anchor.y;
                                value.z = data->controlPoint.z - data->anchor.z;
                                reverse.x = -value.x;
                                reverse.y = -value.y;
                                reverse.z = -value.z;
                                data->sample = data->anchor;
                                value.x = gcPoseRandomExtent(data->randomExtentX);
                                value.y = gcPoseRandomExtent(data->randomExtentY);
                                value.z = gcPoseRandomExtent(data->randomExtentZ);
                                data->anchor = value;
                                gcPoseBuildRandomRotationControlPoints(pose, &reverse);
                                pose->field_0x10 = 0;
                                t = (f32)pose->field_0x10 / (f32)(data->segmentFrames << 16);
                            }
                            first.x =
                                data->sample.x * (1.0f - t) * (1.0f - t) * (1.0f - t) +
                                3.0f * data->shiftedSample.x * t * (1.0f - t) * (1.0f - t) +
                                3.0f * data->controlPoint.x * t * t * (1.0f - t) +
                                data->anchor.x * t * t * t;
                            first.y =
                                data->sample.y * (1.0f - t) * (1.0f - t) * (1.0f - t) +
                                3.0f * data->shiftedSample.y * t * (1.0f - t) * (1.0f - t) +
                                3.0f * data->controlPoint.y * t * t * (1.0f - t) +
                                data->anchor.y * t * t * t;
                            first.z =
                                data->sample.z * (1.0f - t) * (1.0f - t) * (1.0f - t) +
                                3.0f * data->shiftedSample.z * t * (1.0f - t) * (1.0f - t) +
                                3.0f * data->controlPoint.z * t * t * (1.0f - t) +
                                data->anchor.z * t * t * t;
                            first.x *= data->scale;
                            first.y *= data->scale;
                            first.z *= data->scale;
                            axis.x = 1.0f;
                            axis.y = 0.0f;
                            axis.z = 0.0f;
                            RtQuatRotate(&quat, &axis, first.x, rwCOMBINEREPLACE);
                            axis.x = 0.0f;
                            axis.y = 1.0f;
                            axis.z = 0.0f;
                            RtQuatRotate(&quat, &axis, first.y, rwCOMBINEPOSTCONCAT);
                            axis.x = 0.0f;
                            axis.y = 0.0f;
                            axis.z = 1.0f;
                            RtQuatRotate(&quat, &axis, first.z, rwCOMBINEPOSTCONCAT);
                            pose->state.rotation.value = quat;
                            break;
                        }
                        default:
                            K_ASSERT(0, 0x2a5);
                            break;
                    }
                    break;
                default:
                    K_ASSERT(0, 0x2ab);
                    break;
            }
        }
        pose->flags &= ~2;
        list->queueCount--;
    }
}
#pragma pop

/* Start a pose controller (set the started flag and initialise its mode).
 * Flags |= 1 and by type/mode runs the defaults of the mode (random position gcPoseInitRandomPositionDefaults, translation
 * gcPoseInitTranslationPosition, random rotation gcPoseInitRandomRotationDefaults). */
// Provisional name: sets flag 1 and runs the per-mode defaults; 'Start' = registers the pose for the card scene's first update
// FUN_0024F090
void gcPoseStart(void* node)
{
    GcPoseController* pose = node;
    u32 mode;

    pose->flags |= 1;
    switch (pose->type) {
        case 0:
            mode = pose->state.position.mode;
            switch (mode) {
                case 1:
                    gcPoseInitRandomPositionDefaults(pose);
                    break;
                case 0:
                case 2:
                    break;
                case 3:
                    gcPoseInitTranslationPosition(pose);
                    break;
                default:
                    K_ASSERT(0, 0x2d4);
                    break;
            }
            break;
        case 1:
            mode = pose->state.position.mode;
            switch (mode) {
                case 0:
                case 1:
                    break;
                default:
                    K_ASSERT(0, 0x2e4);
                    break;
            }
            break;
        case 2:
            mode = pose->state.rotation.mode;
            switch (mode) {
                case 0:
                case 1:
                case 2:
                    break;
                case 3:
                    pose->state.rotation.data.motion.flags = 0;
                    break;
                case GC_ROTATION_RANDOM:
                    gcPoseInitRandomRotationDefaults(pose);
                    break;
                default:
                    K_ASSERT(0, 0x2fb);
                    break;
            }
            break;
        default:
            K_ASSERT(0, 0x302);
            break;
    }
}

// Provisional name: which members are "params"
// FUN_0024F210
void gcPoseSetRandomPositionParams(GcPosePositionController* pose, f32 first, s32 value, f32 fourth)
{
    K_ASSERT(pose->type == 0, 0x30b);
    K_ASSERT(pose->mode == 1, 0x30c);
    pose->data.random.randomExtent = first;
    pose->data.random.segmentFrames = value;
    pose->data.random.offsetScale = fourth;
    pose->flags |= GC_POSE_DIRTY;
}

// Provisional name: which scale the argument sets
// FUN_0024F2C0
void gcPoseSetRandomPositionScale(GcPosePositionController* pose, f32 value)
{
    K_ASSERT(pose->type == 0, 0x31b);
    K_ASSERT(pose->mode == 1, 0x31c);
    pose->data.random.scale = value;
    pose->flags |= GC_POSE_DIRTY;
}




// Provisional name: which defaults (extent, segment frames, scales) are set and the first sample
// FUN_0024F350
static void gcPoseInitRandomPositionDefaults(GcPoseController* pose)
{
    RwV3d offset;
    GcPosePositionRandomData *poseData;

    K_ASSERT(pose->type == 0, 0x329);
    K_ASSERT(pose->state.position.mode == 1, 0x32a);

    poseData = &pose->state.position.data.random;
    poseData->randomExtent = 10.0f;
    poseData->segmentFrames = 0xb4;
    poseData->offsetScale = 10.0f;
    poseData->scale = 1.0f;
    gcPose0024f410(pose);

    offset.x = 0.0f;
    offset.y = 0.0f;
    offset.z = poseData->offsetScale;
    gcPoseBuildRandomPositionControlPoints(pose, &offset);
}

// FUN_0024F410
static void gcPose0024f410(GcPoseController* pose)
{
    RwV3d value;
    GcPosePositionRandomData* poseData;

    K_ASSERT(pose->type == 0, 0x341);
    K_ASSERT(pose->state.position.mode == 1, 0x342);
    poseData = &pose->state.position.data.random;

    value.x = gcPoseRandomExtent(poseData->randomExtent);
    value.y = gcPoseRandomExtent(poseData->randomExtent);
    value.z = gcPoseRandomExtent(poseData->randomExtent);
    poseData->sample = value;

    value.x = gcPoseRandomExtent(poseData->randomExtent);
    value.y = gcPoseRandomExtent(poseData->randomExtent);
    value.z = gcPoseRandomExtent(poseData->randomExtent);
    poseData->anchor = value;
}

// Provisional name: only a flag clear is witnessed; 'Init'
// FUN_0024F780
static void gcPoseInitTranslationPosition(GcPoseController* pose)
{
    K_ASSERT(pose->type == 0, 0x355);
    K_ASSERT(pose->state.position.mode == 3, 0x356);
    pose->state.position.data.translation.flags = 0;
}

/* Compute the shifted sample and tangent of a random position segment.
 * From the sample and an offset builds the cross/tangent vectors of the random segment around the anchor. */
// FUN_0024F7F0
static void gcPoseBuildRandomPositionControlPoints(GcPoseController* state, const RwV3d* offset)
{
    GcPosePositionRandomData *pose;
    RwV3d fromOrigin;
    RwV3d toOrigin;
    RwV3d anchor = { 0.0f, 0.0f, 0.0f };
    f32 crossX;
    f32 crossY;
    f32 crossZ;
    f32 tangentX;
    f32 tangentY;
    f32 tangentZ;
    f32 scale;

    pose = &state->state.position.data.random;
    pose->shiftedSample.x = pose->sample.x + offset->x;
    pose->shiftedSample.y = pose->sample.y + offset->y;
    pose->shiftedSample.z = pose->sample.z + offset->z;

    fromOrigin.x = anchor.x - pose->anchor.x;
    fromOrigin.y = anchor.y - pose->anchor.y;
    fromOrigin.z = anchor.z - pose->anchor.z;
    toOrigin.x = pose->anchor.x - pose->sample.x;
    toOrigin.y = pose->anchor.y - pose->sample.y;
    toOrigin.z = pose->anchor.z - pose->sample.z;
    RwV3dNormalize(&fromOrigin, &fromOrigin);
    RwV3dNormalize(&toOrigin, &toOrigin);
    crossX = toOrigin.y * fromOrigin.z - toOrigin.z * fromOrigin.y;
    crossY = toOrigin.z * fromOrigin.x - toOrigin.x * fromOrigin.z;
    crossZ = toOrigin.x * fromOrigin.y - toOrigin.y * fromOrigin.x;
    tangentX = crossY * fromOrigin.z - crossZ * fromOrigin.y;
    tangentY = crossZ * fromOrigin.x - crossX * fromOrigin.z;
    tangentZ = crossX * fromOrigin.y - crossY * fromOrigin.x;

    scale = pose->offsetScale;
    tangentX *= scale;
    tangentY *= scale;
    tangentZ *= scale;
    pose->controlPoint.x = pose->anchor.x + tangentX;
    pose->controlPoint.y = pose->anchor.y + tangentY;
    pose->controlPoint.z = pose->anchor.z + tangentZ;
}

// FUN_0024f960
void gcPoseGetPosition(void* pose, RwV3d* output)
{
    GcPoseController* ctrl = (GcPoseController*)pose;
    K_ASSERT(ctrl->type == 0, 0x375);
    K_ASSERT(ctrl->state.position.mode < 4, 0x376);
    *output = ctrl->state.position.value;
}

// FUN_0024F9F0
void gcPoseSetPosition(void* node, const void* source)
{
    GcPoseController* pose = node;
    const RwV3d* position = source;
    K_ASSERT(pose->state.position.mode < 4, 0x37d);
    switch (pose->state.position.mode) {
        case 0:
        case GC_POSITION_TRANSLATION:
            pose->state.position.value = *position;
            break;
        default:
            K_ASSERT(0, 0x386);
            break;
    }
}

// Provisional name: It asserts only position.mode < 2 (no type check), so type-0 use is not excluded; "vector" follows the type-1 controller (direction)
// FUN_0024faa0
RwV3d* gcPoseGetVectorPtr(void* pose)
{
    GcPoseController* ctrl = (GcPoseController*)pose;
    K_ASSERT(ctrl->state.position.mode < 2, 0x38e);
    return &ctrl->state.position.value;
}

// Provisional name: Only the type-1 fixed caller (sflCardBeginRender) is confirmed; mode 1 (random) use unseen
// FUN_0024FAF0
void gcPoseSetVector(GcPoseVectorController* pose, const RwV3d* position)
{
    K_ASSERT(pose->mode < 2, 0x395);
    switch (pose->mode) {
        case 0:
        case 1:
            pose->value = *position;
            break;
        default:
            K_ASSERT(0, 0x39e);
            break;
    }
}

// FUN_0024fba0
void gcPoseGetRotation(GcPoseController *pose, RtQuat *rotation)
{
    K_ASSERT(pose->type == 2, 0x3a6);
    K_ASSERT(pose->state.rotation.mode < 5, 0x3a7);
    *rotation = pose->state.rotation.value;
}

// FUN_0024FC40
void gcPoseSetRotation(GcPoseController* pose, RtQuat* rotation)
{
    K_ASSERT(pose->type == 2, 0x3ae);
    switch (pose->state.rotation.mode) {
        case 0:
        case 1:
        case GC_ROTATION_VECTOR:
        case GC_ROTATION_MOTION:
            pose->state.rotation.value = *rotation;
            break;
        default:
            K_ASSERT(0, 0x3b9);
            break;
    }
}

// FUN_0024FD10
void gcPose0024fd10(GcPoseController* pose)
{
    pose->type = 0;
    pose->state.position.mode = 0;
}

// Provisional name: mode names come from the setter bodies
// FUN_0024FD20
void gcPoseSetRandomPositionMode(GcPosePositionController* pose)
{
    pose->type = 0;
    pose->mode = 1;
}

// Provisional name: 'composite' is the reading; 'follow' over-claims tracking
// FUN_0024FD40
void gcPoseSetCompositePositionMode(GcPosePositionController* pose)
{
    GcPoseController** values;
    s32 index;

    pose->type = 0;
    pose->mode = 2;
    values = pose->data.vector.values;
    for (index = 0; index < 3; index++) {
        values[index] = 0;
    }
}

// Provisional name: 'translation' for mode 3 is the tree's own struct name
// FUN_0024FD80
void gcPoseSetTranslationPositionMode(GcPosePositionController* pose)
{
    pose->type = 0;
    pose->mode = 3;
}

// Provisional name: Type 1 may have a more specific engine term than "vector" (it is a direction: fixed, or the difference of two position controllers)
// FUN_0024FDA0
void gcPoseSetFixedVectorMode(GcPoseVectorController* pose)
{
    pose->type = 1;
    pose->mode = 0;
}

// Provisional name: 'composite' is the reading, 'follow' over-claims
// FUN_0024FDC0
void gcPoseSetCompositeRotationMode(GcPoseController* pose)
{
    GcPoseController** values;
    s32 index;

    pose->type = 2;
    pose->state.rotation.mode = 2;
    values = pose->state.rotation.data.vector.values;
    for (index = 0; index < 3; index++) {
        values[index] = 0;
    }
}

// Provisional name: 'motion' = the tree's GcPoseRotationMotionData (angle lerp or kinematics about an axis)
// FUN_0024FE00
void gcPoseSetMotionRotationMode(GcPoseController* pose)
{
    pose->type = 2;
    pose->state.rotation.mode = 3;
}

// Provisional name: rotation mode names come from the setter bodies
// FUN_0024FE20
void gcPoseSetRandomRotationMode(GcPoseController* pose)
{
    pose->type = 2;
    pose->state.rotation.mode = 4;
}

// Provisional name: which defaults (extents 5/15/15, segmentFrames 0xb4, scales 1) are set and the first sample
// FUN_0024FE40
static void gcPoseInitRandomRotationDefaults(GcPoseController* pose)
{
    RwV3d offset;
    GcPoseRotationRandomData* poseData;

    K_ASSERT(pose->type == 2, 0x41b);
    K_ASSERT(pose->state.rotation.mode == 4, 0x41c);
    poseData = &pose->state.rotation.data.random;
    poseData->randomExtentX = 5.0f;
    poseData->randomExtentY = 15.0f;
    poseData->randomExtentZ = 15.0f;
    poseData->segmentFrames = 0xB4;
    poseData->offsetScale = 1.0f;
    poseData->scale = 1.0f;
    gcPoseSampleRandomRotation(pose);
    offset.x = 0.0f;
    offset.y = 0.0f;
    offset.z = poseData->offsetScale;
    gcPoseBuildRandomRotationControlPoints(pose, &offset);
}

// Provisional name: 'Sample' draws the next random target of the segment
// FUN_0024FF10
void gcPoseSampleRandomRotation(GcPoseController* pose)
{
    RwV3d value;
    GcPoseRotationRandomData* poseData;

    K_ASSERT(pose->type == 2, 0x434);
    K_ASSERT(pose->state.rotation.mode == 4, 0x435);
    poseData = &pose->state.rotation.data.random;

    value.x = gcPoseRandomExtent(poseData->randomExtentX);
    value.y = gcPoseRandomExtent(poseData->randomExtentY);
    value.z = gcPoseRandomExtent(poseData->randomExtentZ);
    poseData->sample = value;

    value.x = gcPoseRandomExtent(poseData->randomExtentX);
    value.y = gcPoseRandomExtent(poseData->randomExtentY);
    value.z = gcPoseRandomExtent(poseData->randomExtentZ);
    poseData->anchor = value;
}

/* Compute the shifted sample and tangent of a random rotation segment.
 * shiftedSample = sample + offset and the cross/tangent vectors of the rotation segment. */
// FUN_00250280
static void gcPoseBuildRandomRotationControlPoints(GcPoseController* state, const RwV3d* offset)
{
    GcPoseRotationRandomData *pose;
    RwV3d fromOrigin;
    RwV3d toOrigin;
    RwV3d anchor = { 0.0f, 0.0f, 0.0f };
    f32 crossX;
    f32 crossY;
    f32 crossZ;
    f32 tangentX;
    f32 tangentY;
    f32 tangentZ;
    f32 scale;

    pose = &state->state.rotation.data.random;
    pose->shiftedSample.x = pose->sample.x + offset->x;
    pose->shiftedSample.y = pose->sample.y + offset->y;
    pose->shiftedSample.z = pose->sample.z + offset->z;

    fromOrigin.x = anchor.x - pose->anchor.x;
    fromOrigin.y = anchor.y - pose->anchor.y;
    fromOrigin.z = anchor.z - pose->anchor.z;
    toOrigin.x = pose->anchor.x - pose->sample.x;
    toOrigin.y = pose->anchor.y - pose->sample.y;
    toOrigin.z = pose->anchor.z - pose->sample.z;
    RwV3dNormalize(&fromOrigin, &fromOrigin);
    RwV3dNormalize(&toOrigin, &toOrigin);
    crossX = toOrigin.y * fromOrigin.z - toOrigin.z * fromOrigin.y;
    crossY = toOrigin.z * fromOrigin.x - toOrigin.x * fromOrigin.z;
    crossZ = toOrigin.x * fromOrigin.y - toOrigin.y * fromOrigin.x;
    tangentX = crossY * fromOrigin.z - crossZ * fromOrigin.y;
    tangentY = crossZ * fromOrigin.x - crossX * fromOrigin.z;
    tangentZ = crossX * fromOrigin.y - crossY * fromOrigin.x;

    scale = pose->offsetScale;
    tangentX *= scale;
    tangentY *= scale;
    tangentZ *= scale;
    pose->controlPoint.x = pose->anchor.x + tangentX;
    pose->controlPoint.y = pose->anchor.y + tangentY;
    pose->controlPoint.z = pose->anchor.z + tangentZ;
}

// FUN_002503F0
void gcPose002503f0(GcPoseController* pose, s32 index, GcPoseController* value)
{
    K_ASSERT(pose->state.position.mode == 2, 0x45c);
    K_ASSERT(index < 3, 0x45d);
    pose->state.position.data.vector.values[index] = value;
}

/* Recovered battle-misc harvest: 0x002505B0-0x00250F80 */
// Provisional name: 'Translation' = position mode 3 motion; clears flags bit 0 of the translation data
// FUN_00250480
void gcPoseStopTranslation(GcPosePositionController *pose)
{
    K_ASSERT(pose->type == 0, 0x466);
    K_ASSERT(pose->mode == 3, 0x467);
    pose->data.translation.flags &= ~(u32)GC_TRANSLATION_RUNNING;
}

// Provisional name: mode 3 'active 0' is a straight lerp from the current value to the point passed in the (mis-named) acceleration parameter over frames<<16; siblings gcPoseStartEaseOut/EaseIn/DirectedTranslation are the other kinds
// FUN_00250500
void gcPoseStartLinearTranslation(GcPosePositionController *pose, RwV3d *acceleration, int frames)
{
    K_ASSERT(pose->mode == 3, 0x471);
    pose->data.translation.active = 0;
    pose->data.translation.acceleration = *acceleration;
    pose->data.translation.direction = pose->value;
    pose->field_0x10 = 0;
    pose->data.translation.duration = frames << 0x10;
    pose->data.translation.flags |= GC_TRANSLATION_RUNNING;
}

/* The translation update moves start + (direction + acceleration * t / 2) * t. */
/* Type 0, mode 3: solve for constant acceleration from the current position to target, using direction as initial
 * velocity in position units per second. Supply 1..32767 frames at 30 Hz so the signed 16.16 duration stays
 * positive. */
// FUN_002505B0
void gcPoseStartDirectedTranslation(GcPosePositionController *work, const RwV3d *target, u32 frames, const RwV3d *direction)
{
    GcPoseTranslationData *state;
    RwV3d *acceleration;
    s32 fixedFrames;
    f32 duration;
    RwV3d delta;
    RwV3d normalizedDelta;
    RwV3d normalizedDirection;
    f32 dot;
    f32 directionLength;
    f32 projectedX;
    f32 projectedY;
    RwV3d accelerationValue;
    f32 correctionX;
    f32 correctionY;
    f32 correctionZ;
    f32 factor;

    K_ASSERT(work->type == 0, 0x4a9);
    K_ASSERT(work->mode == 3, 0x4aa);

    fixedFrames = frames << 16;
    duration = (f32)fixedFrames / 1966080.0f;
    state = &work->data.translation;
    state->active = 1;
    acceleration = &state->acceleration;
    state->direction = *direction;
    state->target = *target;
    state->start = work->value;

    delta.x = state->target.x - state->start.x;
    delta.y = state->target.y - state->start.y;
    delta.z = state->target.z - state->start.z;
    RwV3dNormalize(&normalizedDelta, &delta);
    RwV3dNormalize(&normalizedDirection, acceleration + 1);

    dot = normalizedDelta.x * normalizedDirection.x +
          normalizedDelta.y * normalizedDirection.y +
          normalizedDelta.z * normalizedDirection.z;
    directionLength = RwV3dLength(acceleration + 1);
    projectedX = normalizedDelta.x * (dot * directionLength);
    directionLength = RwV3dLength(acceleration + 1);
    projectedY = normalizedDelta.y * (dot * directionLength);
    directionLength = RwV3dLength(acceleration + 1);
    {
        f32 projectedZ;

        projectedZ = normalizedDelta.z * (dot * directionLength);

        accelerationValue.x = projectedX * duration;
        accelerationValue.y = projectedY * duration;
        accelerationValue.z = projectedZ * duration;
        accelerationValue.x -= delta.x;
        accelerationValue.y -= delta.y;
        accelerationValue.z -= delta.z;
        accelerationValue.x *= 2.0f;
        accelerationValue.y *= 2.0f;
        accelerationValue.z *= 2.0f;
        factor = -1.0f / (duration * duration);
        accelerationValue.x *= factor;
        accelerationValue.y *= factor;
        accelerationValue.z *= factor;

        correctionX = (acceleration + 1)->x - projectedX;
        correctionY = (acceleration + 1)->y - projectedY;
        correctionZ = (acceleration + 1)->z - projectedZ;
        correctionX *= duration;
        correctionY *= duration;
        correctionZ *= duration;
        correctionX *= 2.0f;
        correctionY *= 2.0f;
        correctionZ *= 2.0f;
        correctionX *= factor;
        correctionY *= factor;
        correctionZ *= factor;
        *acceleration = accelerationValue;
        acceleration->x += correctionX;
        acceleration->y += correctionY;
        acceleration->z += correctionZ;
    }

    work->field_0x10 = 0;
    state->duration = fixedFrames;
    state->flags |= GC_TRANSLATION_RUNNING;
}

/* Type 0, mode 3: move from the current position to target, decelerating uniformly to rest. Supply 1..32767 frames
 * at 30 Hz so the signed 16.16 duration stays positive. */
// FUN_002508C0
void gcPoseStartEaseOutTranslation(GcPosePositionController* work, RwV3d* target, u32 frames)
{
    s32 fixedFrames;
    f32 duration;
    f32 factor;
    f32 delta;
    f32 x;
    f32 y;
    f32 z;

    K_ASSERT(work->type == 0, 0x4d6);
    K_ASSERT(work->mode == 3, 0x4d7);

    fixedFrames = frames << 16;
    duration = (f32)fixedFrames / 1966080.0f;
    work->data.translation.active = 1;
    work->data.translation.target = *target;
    work->data.translation.start = work->value;

    factor = 2.0f / (duration * duration);
    delta = work->data.translation.target.x -
            work->data.translation.start.x;
    x = delta * factor;
    delta = work->data.translation.target.y -
            work->data.translation.start.y;
    y = delta * factor;
    delta = work->data.translation.target.z -
            work->data.translation.start.z;
    z = delta * factor;

    work->data.translation.acceleration.x = -1.0f * x;
    work->data.translation.acceleration.y = -1.0f * y;
    work->data.translation.acceleration.z = -1.0f * z;
    work->data.translation.direction.x = x * duration;
    work->data.translation.direction.y = y * duration;
    work->data.translation.direction.z = z * duration;

    work->field_0x10 = 0;
    work->data.translation.duration = fixedFrames;
    work->data.translation.flags |= GC_TRANSLATION_RUNNING;
}

/* Type 0, mode 3: accelerate uniformly from rest at the current position to reach target. Supply 1..32767 frames
 * at 30 Hz so the signed 16.16 duration stays positive. */
// FUN_00250A30
void gcPoseStartEaseInTranslation(GcPosePositionController* work, RwV3d* target, u32 frames)
{
    s32 fixedFrames;
    f32 duration;
    f32 factor;
    f32 delta;
    RwV3d acceleration;

    K_ASSERT(work->type == 0, 0x4f5);
    K_ASSERT(work->mode == 3, 0x4f6);

    fixedFrames = frames << 16;
    duration = (f32)fixedFrames / 1966080.0f;
    work->data.translation.active = 1;
    work->data.translation.target = *target;
    work->data.translation.start = work->value;

    factor = 2.0f / (duration * duration);
    delta = work->data.translation.target.x -
            work->data.translation.start.x;
    acceleration.x = delta * factor;
    delta = work->data.translation.target.y -
            work->data.translation.start.y;
    acceleration.y = delta * factor;
    delta = work->data.translation.target.z -
            work->data.translation.start.z;
    acceleration.z = delta * factor;
    work->data.translation.acceleration = acceleration;

    work->data.translation.direction.x = 0;
    work->data.translation.direction.y = 0;
    work->data.translation.direction.z = 0;
    work->field_0x10 = 0;
    work->data.translation.duration = fixedFrames;
    work->data.translation.flags |= GC_TRANSLATION_RUNNING;
}


/* True while a translation pose is moving.
 * Asserts mode 3 and returns data.translation.flags & 1. */
// Provisional name: data.translation.flags & 1 is 'translating'
// FUN_00250b90
u32 gcPoseIsTranslating(GcPosePositionController *pose)
{
    K_ASSERT(pose->mode == 3, 0x512);
    return pose->data.translation.flags & GC_TRANSLATION_RUNNING;
}




















// FUN_00250BE0


void gcPoseSetCompositeRotationSource(GcPoseController* pose, s32 element, GcPoseController* value)
{

    K_ASSERT(pose->type == 2, 0x52f);
    K_ASSERT(pose->state.rotation.mode == 2, 0x530);
    pose->state.rotation.data.vector.values[element] = value;
}

// Provisional name: 'Motion' = rotation mode 3; clears flags bit 0 of the motion data
// FUN_00250c70
void gcPoseStopMotion(GcPoseController *pose)
{
    K_ASSERT(pose->type == 2, 0x539);
    K_ASSERT(pose->state.rotation.mode == 3, 0x53a);
    pose->state.rotation.data.motion.flags &= ~(u32)GC_ROTATION_MOTION_RUNNING;
}

/* Set the type-2, mode-3 quaternion to startAngle about the target axis, then decelerate uniformly to rest at
 * endAngle. Angles are in radians; supply 1..32767 frames at 30 Hz for a positive signed 16.16 duration. */
// FUN_00250CF0
void gcPoseStartRotation(GcPoseController* work, RwV3d* target, f32 startAngle, f32 endAngle, s32 frames)
{
    GcPoseRotationMotionData *state;
    GcPoseRotationKinematics *motion;
    f32 duration;
    f32 acceleration;

    K_ASSERT(work->type == 2, 0x55d);
    K_ASSERT(work->state.rotation.mode == 3, 0x55e);

    state = &work->state.rotation.data.motion;
    motion = &state->motion;
    state->active = 1;
    motion->target = *target;
    motion->startAngle = startAngle;
    motion->endAngle = endAngle;
    RtQuatRotate(&work->state.rotation.value, target,
                 (motion->startAngle / 6.2831855f) * 360.0f, rwCOMBINEREPLACE);

    duration = (f32)(frames << 16) / 1966080.0f;
    acceleration = ((motion->endAngle - motion->startAngle) * 2.0f) /
                   (duration * duration);
    motion->acceleration = -acceleration;
    motion->velocity = acceleration * duration;
    work->field_0x10 = 0;
    state->duration = frames << 16;
    state->flags |= GC_ROTATION_MOTION_RUNNING;
}

// Provisional name: data.motion.flags & 1 is 'moving' (the rotation counterpart of gcPoseIsTranslating)
// FUN_00250e70
u32 gcPoseIsMoving(GcPoseController *pose)
{
    K_ASSERT(pose->type == 2, 0x57d);
    K_ASSERT(pose->state.rotation.mode == 3, 0x57e);
    return pose->state.rotation.data.motion.flags & GC_ROTATION_MOTION_RUNNING;
}

// Provisional name: which scale (segment offset) the argument sets
// FUN_00250ef0
void gcPoseSetRandomRotationScale(GcPoseController *pose, float scale)
{
    K_ASSERT(pose->type == 2, 0x588);
    K_ASSERT(pose->state.rotation.mode == 4, 0x589);
    pose->state.rotation.data.random.scale = scale;
    pose->flags |= GC_POSE_DIRTY;
}

// Retail cross-check restored the state-0 interpolation path and state-2 mode fields.
// The state-0 mode-3 path now clamps, interpolates, and clears completion flags.
// State-2 mode-3 uses the node's inline pose payload, matching retail addressing.
// State-2 mode-4 uses its distinct duration field for the second cubic segment.
// Queue setup and cleanup avoid an unnecessary persistent counter local.
// The function remains NONMATCHING while these semantic repairs alter scheduling.
// FUN_00250F80


void gcPoseProjectToScreen(float* output, const RwV3d* input)
{
    RwV3d projected;

    RwV3dTransformPoint(&projected, input, &kwlnGetMainCamera()->viewMatrix);
    output[0] = (projected.x / projected.z) * SCREEN_WIDTH;
    output[1] = (projected.y / projected.z) * SCREEN_HEIGHT;
}




/* Recovered battle-misc support prelude */



// Provisional name: adds a step to one controller's time and marks it changed; 'Advance' vs 'Update' split
// FUN_00251010
void gcPoseAdvance(GcPoseController* pose, s32 delta)
{
    pose->field_0x10 += delta;
    pose->flags |= GC_POSE_DIRTY;
}

// FUN_00251030
void gcPoseMarkDirty(void* node)
{
    GcPoseController* pose = node;

    pose->flags |= GC_POSE_DIRTY;
}


/* Recovered battle-misc harvest: 0x00251060-0x00251A20 */

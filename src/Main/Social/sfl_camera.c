#include "Kernel/Kwln/kwlnTask.h"
#include "Kosaka/k_assert.h"
#include "Main/Battle/Cmd/gc_pose.h"
#include "Main/Social/sfl_camera.h"
#include "Utils.h"
#include "rw/rwplcore.h"
#include "rw/rwcore.h"
#include "rw/rtquat.h"

static SflCameraWork* sSflCamera; // DAT_007ce33c

extern void gcPose002503f0(GcPoseController* pose, s32 index, GcPoseController* value);
extern void gcPose0024fd20(GcPoseController* pose);
extern void gcPose0024fd40(GcPoseController* pose);

static inline SflCameraNode* sflCameraFindRequiredNode(SflCameraNode* node, s32 id)
{
    u32 key;

    key = (u16)id;
    while (node != NULL) {
        if (node->id == key) {
            return node;
        }
        node = node->next;
    }
    K_ASSERT(0, 0xaf);
    return NULL;
}

// FUN_0024d110
void sflCameraInit(SflCameraWork* work)
{
    K_ASSERT(sSflCamera == NULL, 0x42);
    work->flags = 0;
    work->head = NULL;
    sSflCamera = work;
}

// FUN_0024d160
void sflCameraShutdown(void)
{
    K_ASSERT(sSflCamera != NULL, 0x3b);
    K_ASSERT(sSflCamera != NULL, 0x4e);
    sSflCamera = NULL;
}

// FUN_0024d1c0
void sflCameraUpdate(void)
{
    SflCameraWork* work;
    SflCameraNode* node;

    K_ASSERT(sSflCamera != NULL, 0x3b);
    work = sSflCamera;
    K_ASSERT(rwGlobals.currCamera == NULL, 0x58);
    if ((~work->flags & 1) == 0 && (~work->flags & 2) == 0) {
        node = sflCamera0024d430(work->activeId);
        func_0024d5e0(node);
        func_0024d7d0(work->camera, node);
    }
}

// FUN_0024d280
void sflCameraSetCamera(RwCamera* camera)
{
    SflCameraWork* work;

    K_ASSERT(sSflCamera != NULL, 0x3b);
    work = sSflCamera;
    work->camera = camera;
    work->flags |= 1;
}

// FUN_0024d2e0
void sflCameraRegisterNode(s32 id, SflCameraNode* node)
{
    SflCameraWork* work;

    K_ASSERT(sSflCamera != NULL, 0x3b);
    work = sSflCamera;
    K_ASSERT(sflCamera0024d3b0(id) == 0, 0x79);
    node->id = (u16)id;
    if (work->head != NULL) {
        node->prev = work->tail;
        node->next = NULL;
        work->tail->next = node;
        work->tail = node;
    } else {
        node->next = NULL;
        node->prev = NULL;
        work->head = node;
        work->tail = node;
    }
    node->timer = 0;
}

// FUN_0024d3b0
u32 sflCamera0024d3b0(s32 id)
{
    SflCameraNode* node;
    u32 key;

    K_ASSERT(sSflCamera != NULL, 0x3b);
    node = sSflCamera->head;
    key = id & 0xffff;
    while (node != NULL) {
        if (node->id == key) {
            return 1;
        }
        node = node->next;
    }
    return 0;
}

// FUN_0024d430
SflCameraNode* sflCamera0024d430(s32 id)
{
    SflCameraNode* node;
    u32 key;

    K_ASSERT(sSflCamera != NULL, 0x3b);
    node = sSflCamera->head;
    key = id & 0xffff;
    while (node != NULL) {
        if (node->id == key) {
            return node;
        }
        node = node->next;
    }
    K_ASSERT(0, 0xaf);
    return NULL;
}

// FUN_0024D4C0
void sflCameraActivateNode(s32 id)
{
    SflCameraWork* work;
    SflCameraNode* node;

    K_ASSERT(sSflCamera != NULL, 0x3b);
    work = sSflCamera;
    K_ASSERT(work != NULL, 0x3b);
    node = sSflCamera->head;
    node = sflCameraFindRequiredNode(node, id);
    work->activeId = (u16)id;
    work->flags |= 2;
    switch (node->type) {
    case 1:
        gcPose0024f090(&node->targetOffsetPose);
        gcPose002503f0((GcPoseController*)&node->positionPose, 0, node->posPose);
        gcPose0024f090(&node->positionPose);
        break;
    }
}

/* Updates a camera node: reads its poses and computes the position and look-at rotation. */
// FUN_0024D5E0
void func_0024d5e0(SflCameraNode* node)
{
    RwV3d forward;
    RwV3d right;
    f32 axisX;
    f32 axisY;
    f32 axisZ;
    RwV3d up;
    RwV3d posePosition;
    RwMatrix* matrix;

    K_ASSERT(node->type != 0, 0xd0);
    matrix = RwMatrixCreate();
    node->timer += 0x10000;
    switch (node->type) {
    case 1:
        switch (node->posMode) {
        case 1:
            gcPoseGetPosition(&node->positionPose, &node->position);
            break;
        }
        switch (node->targetMode) {
        case 1:
            gcPoseGetPosition(node->targetPose, &posePosition);
            forward.x = posePosition.x - node->position.x;
            forward.y = posePosition.y - node->position.y;
            forward.z = posePosition.z - node->position.z;
            RwV3dLength(&forward);
            RwV3dNormalize(&forward, &forward);
            axisX = 0.0f;
            axisY = 1.0f;
            axisZ = 0.0f;
            right.x = axisY * forward.z - axisZ * forward.y;
            right.y = axisZ * forward.x - axisX * forward.z;
            right.z = axisX * forward.y - axisY * forward.x;
            up.x = forward.y * right.z - forward.z * right.y;
            up.y = forward.z * right.x - forward.x * right.z;
            up.z = forward.x * right.y - forward.y * right.x;
            RwV3dNormalize(&matrix->at, &forward);
            RwV3dNormalize(&matrix->right, &right);
            RwV3dNormalize(&matrix->up, &up);
            RtQuatConvertFromMatrix(&node->rotation, matrix);
            break;
        }
        break;
    default:
        K_ASSERT(0, 0xfc);
        break;
    }
    RwMatrixDestroy(matrix);
}





/* Writes a camera node's rotation (quaternion) and position into the RwCamera's frame. */
// FUN_0024D7D0
void func_0024d7d0(RwCamera* camera, const SflCameraNode* node)
{
    RwFrame* frame;
    f32 y;
    f32 x;
    f32 z;
    f32 real;
    f32 norm;
    f32 scale;
    f32 twoX;
    f32 twoY;
    f32 twoZ;
    f32 xx;
    f32 xy;
    f32 xz;
    f32 yy;
    f32 yz;
    f32 zz;
    f32 xw;
    f32 yw;
    f32 zw;

    frame = (RwFrame*)camera->object.object.parent;
    y = node->rotation.imag.y;
    x = node->rotation.imag.x;
    z = node->rotation.imag.z;
    real = node->rotation.real;

    norm = y * y;
    norm += x * x;
    norm += z * z;
    norm = norm + real * real;
    scale = 2.0f / norm;
    twoX = x * scale;
    twoY = y * scale;
    twoZ = z * scale;
    xw = twoX * real;
    yw = twoY * real;
    zw = twoZ * real;
    xx = x * twoX;
    xy = y * twoY;
    xz = z * twoZ;
    yy = y * twoZ;
    yz = z * twoX;
    zz = x * twoY;

    frame->modelling.right.x = 1.0f - (xy + xz);
    frame->modelling.right.y = zz + zw;
    frame->modelling.right.z = yz - yw;
    frame->modelling.up.x = zz - zw;
    frame->modelling.up.y = 1.0f - (xz + xx);
    frame->modelling.up.z = yy + xw;
    frame->modelling.at.x = yz + yw;
    frame->modelling.at.y = yy - xw;
    frame->modelling.at.z = 1.0f - (xx + xy);
    frame->modelling.pos.x = 0.0f;
    frame->modelling.pos.y = 0.0f;
    frame->modelling.pos.z = 0.0f;
    frame->modelling.flags = rwMATRIXTYPEORTHONORMAL;
    RwFrameTranslate(frame, &node->position, rwCOMBINEPOSTCONCAT);
}

// FUN_0024D8D0
void sflCameraInitNode(SflCameraNode* node)
{
    node->type = 1;
    node->posMode = 1;
    node->targetMode = 1;
    gcPose0024fd20((GcPoseController*)&node->targetOffsetPose);
    gcPoseRegister(&node->targetOffsetPose);
    gcPose0024fd40((GcPoseController*)&node->positionPose);
    gcPoseRegister(&node->positionPose);
}

// FUN_0024d940
void sflCameraSetPositionPose(SflCameraNode* node, GcPoseController* pose)
{
    K_ASSERT(node->type != 0, 0x124);
    node->posPose = pose;
}

// FUN_0024d9a0
void sflCameraSetTargetPose(SflCameraNode* node, GcPoseController* pose)
{
    K_ASSERT(node->type != 0, 0x129);
    node->targetPose = pose;
}

// FUN_0024DA00
void gcPoseInit(GcPoseManager* work)
{
    work->head = NULL;
    work->tail = NULL;
    gGcPoseManager = work;
}






// Retail cross-check restored the state-0 interpolation path and state-2 mode fields.
// The state-0 mode-3 path now clamps, interpolates, and clears completion flags.
// State-2 mode-3 uses the node's inline pose payload, matching retail addressing.
// State-2 mode-4 uses its distinct duration field for the second cubic segment.
// Queue setup and cleanup avoid an unnecessary persistent counter local.
// The function remains NONMATCHING while these semantic repairs alter scheduling.

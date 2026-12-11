#ifndef SFL_CAMERA_H
#define SFL_CAMERA_H

#include "Main/Battle/Cmd/gc_pose.h"
#include "Utils.h"
#include "rw/rwcore.h"
#include "rw/rtquat.h"

typedef struct SflCameraNode SflCameraNode;

/*
 * Layout recovered from sfl_camera.c and br_root.c (work + 0xbcf0..0xbd04).
 */
typedef struct SflCameraWork
{
    u32 flags;               // 0x00
    SflCameraNode* head;     // 0x04
    SflCameraNode* tail;     // 0x08
    u16 activeId;            // 0x0c
    u16 pad_0x0e;            // 0x0e
    RwCamera* camera;        // 0x10
} SflCameraWork;

typedef char SflCameraWork_size_must_be_0x14[
    sizeof(SflCameraWork) == 0x14 ? 1 : -1];

/*
 * Layout recovered from sfl_camera.c and br_root.c (work + 0xbf28..0xc034).
 */
struct SflCameraNode
{
    u32 unk_0x00;                              // 0x00
    u16 id;                                    // 0x04
    u16 pad_0x06;                              // 0x06
    SflCameraNode* prev;                       // 0x08
    SflCameraNode* next;                       // 0x0c
    RtQuat rotation;                           // 0x10
    RwV3d position;                            // 0x20
    u32 type;                                  // 0x2c
    u32 posMode;                               // 0x30
    GcPoseController* posPose;                 // 0x34
    u32 targetMode;                            // 0x38
    GcPoseController* targetPose;              // 0x3c
    u32 timer;                                 // 0x40
    GcPosePositionController positionPose;     // 0x44
    GcPosePositionController targetOffsetPose; // 0xa8
};

typedef char SflCameraNode_size_must_be_0x10c[
    sizeof(SflCameraNode) == 0x10c ? 1 : -1];

void sflCameraInit(SflCameraWork* work);
void sflCameraShutdown(void);
void sflCameraUpdate(void);
void sflCameraSetCamera(RwCamera* camera);
void sflCameraRegisterNode(s32 id, SflCameraNode* node);
u32 sflCameraHasNode(s32 id);
SflCameraNode* sflCameraFindNode(s32 id);
void sflCameraActivateNode(s32 id);
void sflCameraUpdateNode(SflCameraNode* node);
void sflCameraApplyNode(RwCamera* camera, const SflCameraNode* node);
void sflCameraInitNode(SflCameraNode* node);
void sflCameraSetPositionPose(SflCameraNode* node, GcPoseController* pose);
void sflCameraSetTargetPose(SflCameraNode* node, GcPoseController* pose);
void gcPoseInit(GcPoseManager* work);

#endif

#ifndef K_FLDCAMERA_H
#define K_FLDCAMERA_H

#include "Utils.h"
#include "rw/rwcore.h"

#define FLDCAMERA_FLAG_DRAWDEADZONE (1 << 31) // 0x80000000. Draw a cylinder that represents the current deadzone

typedef struct ResrcModelChar ResrcModelChar;
typedef struct HCdvd HCdvd;
typedef struct KwlnTask KwlnTask;

/* FldCamera::type. Types 2..5 are named from the role the camera code gives them (low: the role is visible, the meaning is not):
 * K_FldCamera_ApplySceneCameraResource / RestoreCmr / FldCamera_ApplyCmr re-aim type 2 at the controller frame's position; K_FldCamera_SetType
 * samples nine path points of the field's camera curve (res->curve, every 0.125) for types 3 and 4 and FldCamera_FindNearestPathPoint picks the
 * nearest of them; type 5 is re-aimed like type 0 (rotation 0) by the same switch (w4-kfld, reviewed). */
typedef enum
{
    FLDCAMERA_TYPE_0 = 0,
    FLDCAMERA_TYPE_FIXED = 1,
    FLDCAMERA_TYPE_TRACK_FRAME = 2,
    FLDCAMERA_TYPE_CURVE_3 = 3,
    FLDCAMERA_TYPE_CURVE_4 = 4,
    FLDCAMERA_TYPE_5 = 5
} FldCameraType;

typedef enum
{
    FLDCAMERA_STATE_UPDATE,
    FLDCAMERA_STATE_IDLE
} FldCameraState;

// 112 bytes. Content of a '.CMR' file.
typedef struct CmrFile
{
    u8 unkData1[0x08];
    f32 fov;           // 0x08. Fov in deg
    s32 pad_000c;        // 0x0c
    RwMatrix mat;      // 0x10
    u16 type;          // 0x50. See enum 'FldCameraType'
    RwV3d posOffset;   // 0x54
    f32 xzDeadZone;    // 0x60
    f32 yDeadZone;     // 0x64
    u8 unkData2[0x08];
} CmrFile;

// 96 bytes. The camera record K_FldCamera_SaveCmr saves and K_FldCamera_RestoreCmr restores: the live camera (fov, frame matrix,
// type, offsets), kept by the field event while a battle runs. The 16-byte aligned matrix makes the struct copies
// quadword moves, as in retail.
typedef struct FldCameraRuntimeCmr
{
    RwMatrix mat __attribute__((aligned(16))); // 0x00
    f32 fov;                // 0x40
    u16 type;               // 0x44. See enum 'FldCameraType'
    u16 pad;                // 0x46
    RwV3d posOffset;        // 0x48
    f32 xzDeadZone;         // 0x54
    f32 yDeadZone;          // 0x58
    u32 pad_005c;                // 0x5c
} FldCameraRuntimeCmr;
typedef char FldCameraRuntimeCmrSizeCheck[(sizeof(FldCameraRuntimeCmr) == 0x60) ? 1 : -1];

// 24 bytes. Work data for a transient camera rotation task.
typedef struct FldCameraRotationWork
{
    u32 state;             // 0x00
    s32 duration;          // 0x04. Number of update frames
    s32 frame;             // 0x08. Current update frame
    f32 initialRotation;   // 0x0c
    f32 angleDelta;        // 0x10. Total signed rotation
    f32 lastSine;          // 0x14
} FldCameraRotationWork;

// 208 bytes. Work data for the "field camera controller" task.
typedef struct FldCamera
{
    u32 state;                   // 0x00. See 'FldCameraState' enum
    u32 flags;                   // 0x04. See 'FLDCAMERA_FLAG_*'
    u32 type;                    // 0x08
    RwFrame* frame;              // 0x0c. Frame controlling the RwCamera
    RwFrame* parentFrame;        // 0x10
    RwV3d posOffset;             // 0x14
    f32 xzDeadZone;              // 0x20
    f32 yDeadZone;               // 0x24
    u8 unkData3[0x18];           // 0x28
    KwlnTask* deadZoneTask;      // 0x40
    KwlnTask* pointTask0;        // 0x44
    KwlnTask* pointTask1;        // 0x48
    KwlnTask* pointTask2;        // 0x4c
    void* drawState;             // 0x50
    u8 unkData4[0x0c];           // 0x54
    RwV3d cameraPoints[9];       // 0x60. Nine points sampled from the field's camera curve (every 0.125) for camera types 3 and 4; the controller finds the one nearest to the hero
    ResrcModelChar* playerResrc; // 0xcc
} FldCamera;

u32 K_FldCamera_GetType(KwlnTask* fldCameraTask);
RwV3d* K_FldCamera_GetPos(KwlnTask* fldCameraTask);
void K_FldCamera_SetPlayerResrcByTypeid(KwlnTask* fldCameraTask, u16 resTypeId);

void K_FldCamera_SetType(KwlnTask* fldCameraTask, u32 type);
void K_FldCamera_RotateAroundUp(KwlnTask* fldCameraTask, f32 amount);
void* K_FldCamera_UpdateFieldCameraRotationTask(KwlnTask* cameraRotationTask);
void K_FldCamera_DestroyFieldCameraRotationTask(KwlnTask* cameraRotationTask);
KwlnTask* K_FldCamera_CreateRotationToPlayerHeadingTask(KwlnTask* parentTask, s32 duration, s32 headingOffset);
KwlnTask* K_FldCamera_CreateRotationToHeadingTask(KwlnTask* parentTask, s32 duration, s32 heading);
void K_FldCamera_SaveCmr(FldCameraRuntimeCmr* cmr, KwlnTask* fldCameraTask);
void K_FldCamera_RestoreCmr(KwlnTask* fldCameraTask, const FldCameraRuntimeCmr* cmr);
HCdvd* K_FldCamera_RequestCmr(void);
u32 K_FldCamera_ReadCmr(HCdvd* cmrRequest, RwMatrix* matrix, f32* fov, u32* type,
                  RwV3d* posOffset, f32* xzDeadZone, f32* yDeadZone);
void K_FldCamera_ApplySceneCameraResource(void);
void K_FldCamera_LoadOpmap(void);

#endif
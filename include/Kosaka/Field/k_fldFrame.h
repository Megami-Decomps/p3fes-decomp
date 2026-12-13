#ifndef K_FLDFRAME_H
#define K_FLDFRAME_H

#include "Utils.h"
#include "rw/rwplcore.h"
#include "rw/rpcollisTypes.h"
#include "h_cdvd.h"

typedef struct Model Model;
typedef struct KwlnTask KwlnTask;
typedef struct FldUnit FldUnit;
struct DungeonNode;

#define COLLISCTL_FLAG_NOUPDATE   (1 << 27) // 0x8000000
#define COLLISCTL_FLAG_NOCOLLIS   (1 << 28) // 0x10000000. Disable collisions
#define COLLISCTL_FLAG_GROUNDSNAP (1 << 30) // 0x40000000
#define COLLISCTL_FLAG_DEBUGDRAW  (1 << 31) // 0x80000000. Draw collisions

#define FLDFRAME_COLLIS_FLAG_STATICWORLD (1 << 0) // 0x01. Use the static collision world

// Location of Field's frame collision state pointer.

typedef enum
{
    COLLISCTL_STATE_DIRTY,
    COLLISCTL_STATE_NOTDIRTY,
    COLLISCTL_STATE_IDLE
} CollisCtlState;

// 52 bytes. Task data for a "collision controler" task
typedef struct CollisCtl
{
    u32 state;              // 0x00. See 'CollisCtlState' enum
    u32 flags;              // 0x04. See 'COLLISCTL_FLAG_*'
    u16 resTypeId;          // 0x08. Typeid of the resrc owning the CollisCtl
    u16 charId;             // 0x0a
    FldUnit* fldUnit;       // 0x0c
    Model* mdl;             // 0x10
    RwV3d velocity;         // 0x14
    f32 sphereCollisRadius; // 0x20. Radius of the sphere collision
    s32 unused0024;                       // 0x0024. unused: written 0 by K_FldFrame_CreateCtlTask, never read
    u32 requestedDistTotal;          // 0x28. Sum of the integer-truncated distances of the accepted movement requests (unsigned, wraps; not a float). Only requests accepted while the controller is NOTDIRTY count, not every attempted command, and it is a counter of requested distance, not a position
    s32 xGrid;              // 0x2c. Current X grid
    s32 zGrid;              // 0x30. Current Z grid
} CollisCtl;

// 4 bytes. Task data for the collision-sphere debug child task.
typedef struct CollisSphereDebug
{
    u32 drawEnabled; // 0x00
} CollisSphereDebug;

// 520 bytes. Output buffer of the field collision queries: the clump-level query (K_FldFrame_FindTransWallsInClump) fills the first
// table, the atomic-level one (K_FldFrame_FindTransWallsInAtomic) the atomics.
typedef struct FldFrameAtomicOutput
{
    s32 itemCount;      // 0x00. Results of the clump-level query
    s32 count;          // 0x04. Results of the atomic-level query
    void* items[64];    // 0x08
    struct RpAtomic* atomics[64]; // 0x108
} FldFrameAtomicOutput;
typedef char FldFrameAtomicOutputSizeCheck[(sizeof(FldFrameAtomicOutput) == 0x208) ? 1 : -1];


typedef struct RpClump RpClump;
void K_FldFrame_FindTransWallsInClump(RpClump* collisionWorld, const RwSphere* sphere, const RwLine* line, FldFrameAtomicOutput* result);
/* Field BGM mute switch (gp-relative, `-0x4AEC($gp)`, 0x007ce204). 1 makes K_FldFrame_StartFieldBgm return before it starts a track; retail never writes it. */
extern s32 gFldBgmDisabled;

void K_FldFrame_FindTransWallsInAtomic(struct DungeonNode* object, const RwLine* line, FldFrameAtomicOutput* result);

u32 K_FldFrame_IsPointInTriangle(const RwV3d* point, const RwV3d** tri, const RwV3d* normal);
u32 K_FldFrame_Raycast(RwLine line, RwV3d* hitPointDst);

// collis ctl
KwlnTask* K_FldFrame_CreateCtlTask(KwlnTask* parent, u32 resTypeId, s32 unused, f32 sphereCollisRadius);
f32 K_FldFrame_CtlGetSphereCollisRadius(KwlnTask* collisCtlTask);
void K_FldFrame_CtlSetSphereCollisRadius(KwlnTask* collisCtlTask, f32 radius);
s32 K_FldFrame_CtlGetXGrid(KwlnTask* collisCtlTask);
s32 K_FldFrame_CtlGetZGrid(KwlnTask* collisCtlTask);
u32 K_FldFrame_CtlGetRequestedDistTotal(KwlnTask* collisCtlTask);
void K_FldFrame_CtlSetFlags(KwlnTask* collisCtlTask, u32 flags);
void K_FldFrame_CtlClearFlags(KwlnTask* collisCtlTask, u32 flags);
RwV3d K_FldFrame_CtlGetPos(KwlnTask* collisCtlTask);
u32 K_FldFrame_AddMovePoint(KwlnTask* task, const RwV3d* position, f32 duration);
u32 K_FldFrame_AddTurnPoint(KwlnTask* task, const RwV3d* position, s32 duration);
void K_FldFrame_CtlUpdateMdlMat(KwlnTask* collisCtlTask, const RwMatrix* mat);
void K_FldFrame_CtlMoveInDir(f32 dist, KwlnTask* collisCtlTask, const RwV3d* normalizedDir);
void K_FldFrame_CtlMoveForward(KwlnTask* collisCtlTask, f32 dist);
void K_FldFrame_CtlRotate(KwlnTask* collisCtlTask, const RwV3d* axis, f32 angle);

KwlnTask* K_FldFrame_CreateDeathSeTask(KwlnTask* parent, FldUnit* unit);
u32 K_FldFrame_IsEplLoaded(const KwlnTask* task);
void K_FldFrame_ClearMovePoints(KwlnTask* task);
/* Slot -1 refers to the main stream. Nonnegative indices address the queued clones. */
s32 K_FldFrame_StartEplSlot(KwlnTask* eplTask, const RwV3d* position);
void K_FldFrame_SetEplSlotStatus(KwlnTask* task, s32 index, u16 value);
void K_FldFrame_SetEplSlotMatrix(KwlnTask* task, s32 index, const RwMatrix* matrix);
void K_FldFrame_SetEplSlotPosition(KwlnTask* task, s32 index, const RwV3d* position);
void K_FldFrame_StopEplSlot(KwlnTask* task, s32 index);
void K_FldFrame_StopAllEplSlots(KwlnTask* task);
KwlnTask* K_FldFrame_CreateEplTask(KwlnTask* parent, const char* path, u32 duration, HCdvd* cdvd);
KwlnTask* K_FldFrame_CreateEplDelayTask(KwlnTask* parent);
void K_FldFrame_StartFieldBgm(void);
void K_FldFrame_UpdateCollisGrid(KwlnTask* collisCtlTask);
void K_FldFrame_SnapToGround(KwlnTask* collisCtlTask);
void K_FldFrame_SetMovePathMode(KwlnTask* task, s32 mode);
void K_FldFrame_SetMoveTurnMode(KwlnTask* task, s32 turnFrames);
u32* K_FldFrame_GetMovePoint(KwlnTask* task, s32 index);

s32 K_FldFrame_GetEplSlotFrame(const KwlnTask* task, s32 index);
void K_FldFrame_QueueEplSound(KwlnTask* task, u32 value, const RwV3d* position, u32 sound, u32 flags);
void K_FldFrame_SetDeathSeRunning(KwlnTask* task, u32 value);
void K_FldFrame_CtlSetPosition(KwlnTask* collisCtlTask, const RwV3d* position);
u32 K_FldFrame_AddWaitPoint(KwlnTask* task, s32 duration);
void K_FldFrame_SetMovePointCount(KwlnTask* task, s32 pointCount);

#endif
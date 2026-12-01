#ifndef K_VPAD_H
#define K_VPAD_H

#include "Utils.h"
#include "rw/rwplcore.h"
#include "Graphics/Effect/effAfpackRenderTypes.h"

typedef struct KwlnTask KwlnTask;
typedef struct Model Model;
typedef struct HCdvd HCdvd;
typedef struct RuntimeListNode RuntimeListNode;

// 144 bytes
typedef struct VPadWork
{
    u32 state;                // 0x00
    u8 unkData1[0x4c];        // 0x04
    KwlnTask* rotateTask;     // 0x50
    KwlnTask* collisCtlTask;  // 0x54
    Model* mdl;               // 0x58
    u32 controlMode;          // 0x5c
    u32 controlFlags;         // 0x60
    u8 unkData2[0x08];        // 0x64
    u32 animState;            // 0x6c
    s32 animId;               // 0x70
    f32 cameraHeading;        // 0x74
    s32 moveTimer;            // 0x78
    s32 animDebounce;         // 0x7c
    s32 stationaryFrames;     // 0x80
    KwlnTask* cameraTask;     // 0x84
    KwlnTask* eventTask;      // 0x88
    u8 unkData3[0x04];        // 0x8c
} VPadWork;

typedef enum
{
    PCROTATE_STATE_IDLE,
    PCROTATE_STATE_ROTATING
} PcRotateState;

// 96 bytes
typedef struct PcRotateWork
{
    RwMatrix mat;            // 0x00
    u32 state;               // 0x40. See enum 'PcRotateState'
    KwlnTask* collisCtlTask; // 0x44
    Model* mdl;              // 0x48
    f32 startHeading;        // 0x4c. Player heading when the rotation was requested
    f32 targetHeading;       // 0x50. Heading of the input
    f32 angle;               // 0x54
    s32 steps;               // 0x58
    s32 maxSteps;            // 0x5c
} PcRotateWork;

KwlnTask* K_VPad_CreateTask(KwlnTask* parent, KwlnTask* collisCtlTask, Model* mdl);

KwlnTask* K_VPad_CreateRotateTask(KwlnTask* parent, KwlnTask* collisCtlTask, Model* mdl);
u32 K_VPad_IsRotating(KwlnTask* rotatePcTask);
void func_001e9920(void* outputData, const void* configData);
void func_001ed8a0(void* work, void* renderData);
void Vpad_RefreshSelection(RuntimeWork* work);
void Vpad_Activate(RuntimeWork* work);

/* Project a screen-space quad into the camera and convert a depth-buffer value. */
void func_001e7b10(RwV3d* vertices, f32 scale);
f32 func_001e7c20(u32 depth);
f32 func_001e13c0(void);

/* Field camera/environment (CMR/ENV) archive requests: request, poll, consume, release. */
HCdvd* func_001e2da0(u16 majorId, u16 minorId, s16 variant);
u32 func_001e2e50(HCdvd* request, void** outFile, u16 majorId, u16 minorId, s16 variant);
s32 func_001e3940(HCdvd* request, void* file);
HCdvd* func_001e6cb0(u16 majorId, u16 minorId);
HCdvd* func_001e7470(u16 majorId, u16 minorId);
u32 func_001e6d50(HCdvd* request, void** outFile, u16 majorId, u16 minorId);
void func_001e6ea0(void* fileMemory);
s32 func_001e74e0(void* request);
void func_001e7520(void* request);
void Vpad_BuildRotatedQuad(RwV3d* vertices, const RwV3d* translation, f32 width, f32 depth, f32 angle);
void func_001e7410(void);
void func_001e2430(void);
void func_001e2930(s32 enabled);
void func_001e2b10(s32 enabled);
void* K_VPad_CreateCreateNpcTask(void* parent);
void* K_VPad_CreateCreateNpcListTask(void* parent);
void* K_FldPosEdit_CreateCreatePosTask(void* parent);
void* K_FldPosEdit_CreateCreateNpcListTask(void* parent);
void func_001e7a60(void* renderData);
void func_001e7aa0(RuntimeWork* work, s32 index, void* data);
s32 effAfterHistoryIndex(const RuntimeWork* work, s32 index);
void func_001e88f0(RuntimeWork* work, s32 section, RwV3d* output);
void* func_001e8e80(RuntimeWork* work, void* material);
void func_001e9a90(void* workData);
f32 func_001ecd90(void* data, s32 index, s32 vectorSet);
f32 func_001ecec0(void* data, s32 index);
void func_001ed080(f32 value, RuntimeWork* work);
void func_001ed0b0(RuntimeWork* work);
s32 Vpad_HasEntries(void* workData);
extern f32 gFldPadDefaultMoveSpeed; // 007ce230
extern f32 gFldPadRunSpeedScale; // 007ce234
extern f32 gFldPadCameraTurnStep; // 007ce22c

void* func_001eda00(void* work, void* value);
void func_001edf10(RuntimeListNode* node);

#endif
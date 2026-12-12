#ifndef K_VPAD_H
#define K_VPAD_H

#include "Utils.h"
#include "rw/rwplcore.h"
#include "Graphics/Effect/effAfpackRenderTypes.h"

struct RpGeometry;
struct RpAtomic;
struct RpMaterial;
typedef struct KwlnTask KwlnTask;
typedef struct Model Model;
typedef struct HCdvd HCdvd;
struct HbnHeader;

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
void effAfterInitTrail(RuntimeInterpolation* output, const RuntimeRibbonConfig* config);
void effAfterClearGeometry(const RuntimeInterpolation* path, struct RpGeometry* render);
void AfPackRefreshEndpoints(RuntimeWork* work);
void AfPackRelease(RuntimeWork* work);

/* Project a screen-space quad into the camera and convert a depth-buffer value. */
void K_SceneDraw_ProjectScreenQuad(RwV3d* vertices, f32 depth);
f32 K_SceneDraw_DepthToViewZ(u32 depth);
f32 K_VPad_GetMoveSpeed(void);

/* Field camera/environment (CMR/ENV) archive requests: request, poll, consume, release. */
HCdvd* K_FldFBN_RequestFbn(u16 majorId, u16 minorId, s16 variant);
u32 K_FldFBN_StartNpcModels(HCdvd* request, void** outFile, u16 majorId, u16 minorId, s16 variant);
struct FieldNpcFileHeader;
s32 K_FldFBN_PlaceNpcModels(HCdvd* request, struct FieldNpcFileHeader* file);
/* Set while the talk tables supplied a model (K_FldFBN_StartNpcModels sets it; K_VPad_SaveFieldEditorNodes reads it). */
// Provisional name: the name word 'gFldTalkModelSupplied' (role read from the writers / readers; an earlier proposal read it as 'talk model loaded'); the meaning of the editor's refusal is unknown
extern s32 gFldTalkModelSupplied;
HCdvd* K_VPad_RequestHbn(u16 majorId, u16 minorId);
HCdvd* K_VPad_RequestMap(u16 majorId, u16 minorId);
u32 K_VPad_ReadHbn(HCdvd* request, struct HbnHeader** outFile, u16 majorId, u16 minorId);
void K_VPad_CreateHbnResources(struct HbnHeader* header);
s32 K_VPad_IsRequestLoaded(void* request);
void K_VPad_DestroyRequest(void* request);
void K_BuildRotatedXzQuad(RwV3d* vertices, const RwV3d* translation, f32 width, f32 depth, f32 angle);
void K_VPad_ReleaseFieldBuffer(void);
void K_VPad_BuildFieldEditorNodes(void);
void K_VPad_FreeAllFieldResourceNodes(s32 enabled);
void K_VPad_FreeAllFieldTaskNodes(s32 enabled);
void* K_VPad_CreateCreateNpcTask(void* parent);
void* K_VPad_CreateCreateNpcListTask(void* parent);
void* K_FldPosEdit_CreateCreatePosTask(void* parent);
void* K_FldPosEdit_CreateCreateNpcListTask(void* parent);
struct RpAtomic* K_SceneDraw_CreateScreenQuads(s32 quadCount, u32 flags);
void K_SceneDraw_DestroyScreenQuads(struct RpAtomic* renderData);
void K_SceneDraw_SetScreenQuadMaterial(struct RpAtomic* atomic, s32 quadIndex, struct RpMaterial* data);
s32 effAfterHistoryIndex(const RuntimeInterpolation* work, s32 index);
void effAfterFrameNormal(const RuntimeInterpolation* queue, s32 section, RwV3d* output);
void* effAfterCreateRibbon(RuntimeInterpolation* work, void* ribbonMaterial);
void effAfterDestroyTrail(RuntimeInterpolation* queue);
f32 effAfterSideSegmentLength(const RuntimeInterpolation* history, s32 section, s32 side);
f32 effAfterSectionTurnFactor(const RuntimeInterpolation* history, s32 section);
void effAfterStartFade(f32 value, RuntimeInterpolation* interp);
void effAfterResetTrail(RuntimeInterpolation* interp);
s32 AfPackHasEntries(const RuntimeResetEntry* entry);
extern f32 gFldPadDefaultMoveSpeed; // 007ce230
extern f32 gFldPadRunSpeedScale; // 007ce234
extern f32 gFldPadCameraTurnStep; // 007ce22c

void* AfPackCreate(void* resource, void* owner);
AfPack* AfPackBindResource(const void* resourceData);
RuntimeListNode* AfPackCreateInstance(AfPack* pack);
void AfPackListAppend(RuntimeListNode* node);
void AfPackStartSections(RuntimeListNode* node);
s32 AfPackIsActive(RuntimeListNode* node);
void AfPackUpdate(RuntimeListNode* pack);
void AfPackDraw(RuntimeListNode* pack);

/* RuntimeFieldEditorWork.state in k_vpad.c, not the nested menu selection. */
typedef enum RuntimeFieldEditorState
{
    K_FIELD_EDITOR_MENU = 2,
    K_FIELD_EDITOR_WAIT_CONTROLLER = 3,
    K_FIELD_EDITOR_CONFIRM_CLEAR = 4,
    K_FIELD_EDITOR_CONFIRM_EXIT = 5,
    K_FIELD_EDITOR_SELECT_SAVE_FILE = 6,
    K_FIELD_EDITOR_CONFIRM_SAVE = 7,
    K_FIELD_EDITOR_EXIT = 8
} RuntimeFieldEditorState;

#endif
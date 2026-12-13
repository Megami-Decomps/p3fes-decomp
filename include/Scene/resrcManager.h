#ifndef RESRCMANAGER_H
#define RESRCMANAGER_H

#include "Utils.h"
#include "rw/rwplcore.h"

typedef struct KwlnTask KwlnTask;
typedef struct Model Model;

#define RESRC_ID_MASK   0x3ff
#define RESRC_TYPE_MASK 0xffc00
#define RESRC_GET_ID(resTypeId)           ((resTypeId) & RESRC_ID_MASK)
#define RESRC_GET_TYPE(resTypeId)         (((resTypeId) & RESRC_TYPE_MASK) >> 10)
#define RESRC_MAKE_TYPEID(resId, resType) (RESRC_GET_ID((resId)) | ((resType) << 10))

typedef enum
{
    RESRC_TYPE_MODELCHAR = 1,
    RESRC_TYPE_MODELUNK,
    RESRC_TYPE_MODELNPC,
    RESRC_TYPE_LIGHTCHAR,
    RESRC_TYPE_LIGHTNPC,
    RESRC_TYPE_06,
    RESRC_TYPE_CAMERA,
    RESRC_TYPE_08,
    RESRC_TYPE_09,
    RESRC_TYPE_MODELFLD,
    RESRC_TYPE_11,
    RESRC_TYPE_FLD,
    RESRC_TYPE_FLDHIT,
    RESRC_TYPE_14,
    RESRC_TYPE_15,
    RESRC_TYPE_16,
    RESRC_TYPE_17,
    RESRC_TYPE_18,
    RESRC_TYPE_19,
    RESRC_TYPE_20,
    RESRC_TYPE_21,
    RESRC_TYPE_MAX
} ResrcType;

typedef struct Resrc Resrc;

// 12-byte footstep sound block at Resrc+0xa8 (set by MT_Scene_SetResFootsteps, which clears the first 10 bytes)
typedef struct ResrcFootsteps
{
    u8 mode;          // 0x00. 0: off, 1: until the movement ends, 2: until the rotation ends
    u8 sequence;      // 0x01. Note of the four-step cycle
    u8 cueSlot;       // 0x02. Cue slot sent to H_Snd_PlaySeCue for each step (indexes the sound cue/token array; the terrain and sequence produce the other arguments)
    u8 pad_0003;        // 0x03
    u16 elapsed;      // 0x04. Frames into the current period
    u16 period;       // 0x06. Frames between two steps
    u16 delay;        // 0x08. Frames to wait before the first step
    u8 pad_000a[2];     // 0x0a
} ResrcFootsteps;

// 24-byte scale interpolation block at Resrc+0x88 (started by MT_Scene_BeginResScaleById)
typedef struct ResrcScaleAnim
{
    RwV3d from;       // 0x00
    RwV3d to;         // 0x0c
    u32 duration;     // 0x18
    u32 elapsed;      // 0x1c
} ResrcScaleAnim;

// 0x18-byte model animation request of the model resources (queued by MT_Scene_QueueResMotion, played by the
// resource update once the model's previous animation has ended)
typedef struct ResrcQueuedAnim
{
    u32 slotIdx;      // 0x00
    u32 animId;       // 0x04
    u32 blendFrames;  // 0x08
    u32 loop;         // 0x0c
    s32 startFrame;   // 0x10
    f32 speed;        // 0x14
} ResrcQueuedAnim;

// 0x130-byte control-point block of a scene movement curve. A curve of `segmentCount`
// cubic segments stores four control points for the first segment and three more for
// each further segment, so points[] holds segmentCount * 3 + 1 entries.
typedef struct MtSceneCurve
{
    s8 segmentCount;      // 0x00
    u8 pad_0001[3];         // 0x01
    RwV3d points[0x19];   // 0x04: 25 points fill the whole 0x130-byte block
} MtSceneCurve;
typedef char MtSceneCurveSizeCheck[(sizeof(MtSceneCurve) == 0x130) ? 1 : -1];

// The movement path a Resrc owns (Resrc::ownedData in path mode) is this same block.
typedef MtSceneCurve ResrcPathBlock;

// Resrc::flags
#define RESRC_FLAG_MOVING     0x0001 // position animation running (mt_sceneFunc.c)
#define RESRC_FLAG_VISIBLE    0x0002 // drawn: MT_Scene_SetResVisible(ById) sets and clears it, independent of the pause bit 8; the draw passes of k_sceneDraw.c, the shadow and wall code test it
#define RESRC_FLAG_ROTATING   0x0004 // rotation animation running
#define RESRC_FLAG_PAUSED     0x0008 // the resource's own time is paused: set by every MT_Scene_CreateRes*, toggled by MT_Scene_SetResPaused(ById), read by MT_Scene_IsResPaused. While set, MT_Scene_UpdateRes advances 0 frames per update and skips the rotation step, but a pending RESRC_FLAG_SKIP still advances skipFrames (the event player steps time by hand that way): not a blanket ban on processing
#define RESRC_FLAG_PATH_LOOP  0x0040 // path movement restarts at the end
#define RESRC_FLAG_SKIP       0x0020 // the next update advances skipFrames frames and clears the flag
#define RESRC_FLAG_SCALAR     0x0400 // scalar animation running (type 7)
#define RESRC_FLAG_UNK_0800   0x0800
#define RESRC_FLAG_UNK_1000   0x1000
#define RESRC_FLAG_MOTION_QUEUED 0x2000 // a queuedAnim is waiting: MT_Scene_QueueResMotion sets it, MT_Scene_UpdateRes starts the motion when the slot isAnimEnd == 1 and clears it, MT_Scene_ChangeResMotion clears it
#define RESRC_FLAG_FADING     0x4000 // opacity animation running
#define RESRC_FLAG_SCALING    0x8000 // scale animation running
#define RESRC_FLAG_PERSONA          0x00010000 // set by SceneDraw_SetResPersona: the resource takes its own light colours in the persona pass of k_sceneDraw.c
#define RESRC_FLAG_DRAW_BASE        0x20000000 // the base model is drawn: tested before baseMdl is drawn in the field, character and npc passes of k_sceneDraw.c
#define RESRC_FLAG_DIRECTIONAL_ONLY 0x40000000 // set by SceneDraw_SetDirectionalOnly: lit with its own directional light colour and matrix
#define RESRC_FLAG_CUSTOM_LIGHT     0x80000000 // set by SceneDraw_SetCustomLight: lit with its own ambient, secondary and directional lights (customDirMat / customDirColor)

// 256 bytes. Base struct for every type of resource
struct Resrc
{
    u16 resTypeId;     // 0x00. bits 0-9 = id. bits 10-15 = type (See enum 'ResrcType')
    u8 unkData0[0x02];
    RwV3d position;    // 0x04
    RwV3d rotation;    // 0x10
    RwV3d scale;       // 0x1c
    u32 flags;         // 0x28
    // Position movement (mt_scene.c / mt_sceneFunc.c): mode 0 linear by speed, 1 timed, 2 along a path
    RwV3d moveFrom;     // 0x2c
    RwV3d moveTo;       // 0x38
    u8 pad_0044[0x0c];    // 0x44
    u8 moveMode;        // 0x50
    u8 moveFlag;        // 0x51
    u8 pad_0052[2];       // 0x52
    ResrcPathBlock* ownedData; // 0x54. Freed by resrcMngDestroyRes when non-NULL (mode 2: ResrcPathBlock)
    f32 moveSpeed;      // 0x58
    union { /* tagged: moveMode */
        u32 frames;     // mode 1
        f32 distance;   // mode 2
    } moveElapsed;      // 0x5c
    union { /* tagged: moveMode */
        u32 duration;   // mode 1: frames
        f32 length;     // mode 2: path length
    } moveParam;        // 0x60
    // Rotation / scale / fade / scalar interpolations (started by mt_sceneFunc.c).
    // Each one has the same shape: from, to, state/mode, duration, elapsed.
    RwV3d rotFrom;      // 0x64
    RwV3d rotTo;        // 0x70
    u8 rotState;        // 0x7c
    u8 rotMode;         // 0x7d
    u8 pad_007e[2];       // 0x7e
    u32 rotDuration;    // 0x80
    u32 rotElapsed;     // 0x84
    ResrcScaleAnim scaleAnim; // 0x88
    ResrcFootsteps footsteps; // 0xa8
    u8 fadeValue;       // 0xb4
    u8 fadeTarget;      // 0xb5
    u8 pad_00b6[2];       // 0xb6
    u32 fadeDuration;   // 0xb8
    u32 fadeElapsed;    // 0xbc
    s8 fadeFlag;        // 0xc0
    u8 pad_00c1[3];       // 0xc1
    f32 scalarFrom;     // 0xc4
    f32 scalarTo;       // 0xc8
    u32 scalarDuration; // 0xcc
    u32 scalarElapsed;  // 0xd0
    u8 pad_00d4[0x20];    // 0xd4
    u32 skipFrames;     // 0xf4. Frames the next update advances when RESRC_FLAG_SKIP is set
    Resrc* next;       // 0xf8
    Resrc* prev;       // 0xfc
};
typedef char ResrcSizeCheck[(sizeof(Resrc) == 0x100) ? 1 : -1];

// Types 14-19: a vector and a scalar parameter (positions of scene markers)
typedef struct ResrcVecParam
{
    Resrc base;       // 0x00
    RwV3d vec100;     // 0x100
    f32 value10c;     // 0x10c
} ResrcVecParam;

// Type 7 resource (the event camera; scalar animation): fov starts at 35.0f
typedef struct ResrcType07
{
    Resrc base;       // 0x00
    f32 fov;          // 0x100. Field of view of the camera: MT_Scene_ApplyCameraResource passes it to K_View_SetFov; MT_Scene_BeginCameraFovById animates it
    f32 followDistance;     // 0x104
    s32 isActive;     // 0x108. 1 on the one camera resource the scene manager task applies (MT_Scene_SetActiveCameraRes)
    u16 followResId;     // 0x10c
} ResrcType07;

// 496 bytes. Character resource. The records that hold RwMatrix members (this one, ModelNpc, LightNpc, Fld) are
// 16-byte aligned: retail copies them with quadword moves (evtResourceBackupRestore).
typedef struct ResrcModelChar
{
    Resrc base;                    // 0x00
    void* effects[3];              // 0x100. Icon effects owned by the resource
    s8 iconSlot;                  // 0x10c. Next alternating icon slot to load
    u8 pad_010d[0x03];
    ResrcQueuedAnim queuedAnim;    // 0x110
    Model* mdl;                    // 0x128
    RwRGBAReal ambientColor;       // 0x12c
    RwRGBAReal customDirColor;     // 0x13c
    u8 pad_14c[4];
    RwMatrix customDirMat;        // 0x150
    RwRGBAReal lightColor;         // 0x190. Scene light colour slot
    RwMatrix directionalMat;       // 0x1a0
    KwlnTask* collisCtlTask;       // 0x1e0
    KwlnTask* renderTexShadowTask; // 0x1e4
    Model* baseMdl;                // 0x1e8. Base model (field/base.RMD)       
    Model* unkMdl;                 // 0x1ec
} __attribute__((aligned(16))) ResrcModelChar;

// Message and script of a plain talk entry (ResrcModelNpc::talkA)
typedef struct ResrcNpcTalkA
{
    u16 id;          // 0x00. Resource id of the virtual NPC it stands in for; 0xffff ends a group
    u16 areaId;      // 0x02. Model of the NPC (both 0: none)
    u16 roomId;      // 0x04
    u16 animId;      // 0x06. Animation the NPC model starts with
    s32 msgId;       // 0x08. -1: the entry runs a script instead
    s32 scriptIndex; // 0x0c. -1: none
    s32 flag;        // 0x10. -1: always there; else the NPC is left out once the flag is set
    f32 scale;       // 0x14. Uniform model scale, 0: leave the model as it is
    u8 pad_0018[0x08];
} ResrcNpcTalkA;

// Message and script of a talk entry with its own message heap (ResrcModelNpc::talkB)
typedef struct ResrcNpcTalkB
{
    u16 id;               // 0x00. Resource id of the virtual NPC it stands in for; 0xffff marks an empty record
    u16 month;            // 0x02
    u16 day;              // 0x04
    u16 time;             // 0x06
    s32 requireAny[7];    // 0x08
    s32 excludeFlags[15]; // 0x24
    u16 mapGroup;         // 0x60
    u16 mapNumber;        // 0x62
    u16 areaId;           // 0x64. Model of the NPC (both 0: none)
    u16 roomId;           // 0x66
    u16 animId;           // 0x68. Animation the NPC model starts with
    u8 pad_006a[0x02];
    s32 msgId;            // 0x6c. -1: the entry runs a script instead
    s32 scriptIndex;      // 0x70. -1: none
    s32 iconFlag;         // 0x74. 0xff: no icon; else flags 0x900 + n / 0x940 + n choose the icon over the NPC
    u8 pad_0078[0x08];
} ResrcNpcTalkB;

// 544 bytes. NPC resource
typedef struct ResrcModelNpc
{
    Resrc base;                    // 0x00
    void* effects[3];              // 0x100. Icon effects owned by the resource
    s8 iconSlot;                  // 0x10c. Next alternating icon slot to load
    u8 pad_010d[0x03];
    ResrcQueuedAnim queuedAnim;    // 0x110
    Model* mdl;                    // 0x128
    RwRGBAReal ambientColor;       // 0x12c
    RwRGBAReal customDirColor;     // 0x13c
    u8 pad_14c[4];
    RwMatrix customDirMat;        // 0x150
    RwRGBAReal lightColor;         // 0x190. Scene light colour slot
    RwMatrix directionalMat;       // 0x1a0
    u16 fieldType;                 // 0x1e0
    u8 sourceType;                 // 0x1e2
    u8 pad_01e3;
    u32 fieldValue;                // 0x1e4
    KwlnTask* collisCtlTask;       // 0x1e8
    Model* baseMdl;                // 0x1ec. Base model (field/base.RMD) 
    KwlnTask* renderTexShadowTask; // 0x1f0
    s32 talkKind;                  // 0x1f4. 1: talkA, 2: talkB
    ResrcNpcTalkA* talkA;          // 0x1f8
    ResrcNpcTalkB* talkB;          // 0x1fc
    void* heap200;                 // 0x200. Freed with RwFree on destroy
    s32 heap200Size;               // 0x204
    void* heap208;                 // 0x208. Freed with RwFree on destroy
    u8 pad_020c[0x04];
    KwlnTask* unkTask;             // 0x210. Task flagged 0x20 when the field shuts down
    u8 pad_0214[0x0c];
} __attribute__((aligned(16))) ResrcModelNpc;

// 464 bytes. Resource whose model handle sits at 0x118
typedef struct ResrcModelUnk
{
    Resrc base;       // 0x00
    ResrcQueuedAnim queuedAnim; // 0x100
    Model* mdl;       // 0x118
    RwRGBAReal ambientColor;        // 0x11c
    RwRGBAReal secondaryColor;      // 0x12c
    u8 pad_013c[0x04];
    RwMatrix secondaryMat;          // 0x140
    RwRGBAReal directionalColor;    // 0x180
    RwMatrix directionalMat;        // 0x190
} ResrcModelUnk;
typedef char ResrcModelUnkSizeCheck[(sizeof(ResrcModelUnk) == 0x1d0) ? 1 : -1];

// Type 6 resource: an effect object handle with a mode byte
typedef struct ResrcEffect
{
    Resrc base;       // 0x00
    s8 mode;          // 0x100
    u8 pad_0101[0x03];
    void* handle;     // 0x104. Effect object (mdlEffectCreateFromResource / mdlEffectClone)
} ResrcEffect;

// 432 bytes. Lighting parameters resource for characters
typedef struct ResrcLightChar
{
    Resrc base;                  // 0x00
    RwRGBAReal ambientColor;     // 0x100
    RwRGBAReal directionalColor; // 0x110
    RwMatrix directionalMat;     // 0x120
    RwRGBAReal secondDirColor;   // 0x160. Directional light colour for characters without their own lighting
    RwMatrix secondDirMat;            // 0x170
} ResrcLightChar;
typedef char ResrcLightCharSizeCheck[(sizeof(ResrcLightChar) == 0x1b0) ? 1 : -1];

// 432 bytes. Lighting parameters resource for npcs
typedef struct ResrcLightNpc
{
    Resrc base;          // 0x00
    RwRGBAReal ambColor; // 0x100
    RwRGBAReal dirColor; // 0x110
    RwMatrix dirMat;     // 0x120
    RwRGBAReal secondDirColor; // 0x160
    RwMatrix secondDirMat;    // 0x170
} __attribute__((aligned(16))) ResrcLightNpc;
typedef char ResrcLightNpcSizeCheck[(sizeof(ResrcLightNpc) == 0x1b0) ? 1 : -1];

// 304 bytes
typedef struct ResrcModelFld
{
    Resrc base;       // 0x00
    Resrc* cellResource; // 0x100. Resource belonging to the model's dungeon cell
    Model* mdl;       // 0x104
    KwlnTask* fadeTask; // 0x108. Alpha fade task of the model (field model alpha), NULL when idle
    s32 fadeTimer;    // 0x10c. Frames the model has been waiting to fade back in
    u32 overlay;      // 0x110
    u8 pad_0114[0x18];
    Model* shadowMdl; // 0x12c
} ResrcModelFld;

// Type 20 resource (partial)
typedef struct ResrcType20
{
    Resrc base;       // 0x00
    u32 state;        // 0x100
    f32 value104;     // 0x104
    RwMatrix* fieldMatrix; // 0x108. Heap RwMatrix copy (made at creation, freed on destroy)
    RwV3d vec10c;     // 0x10c
    f32 value118;     // 0x118
    f32 value11c;     // 0x11c
} ResrcType20;

// 368 bytes. Field resource
typedef struct ResrcFld
{
    Resrc base;               // 0x00
    RwRGBAReal ambLightColor; // 0x100
    RwRGBAReal dirLightColor; // 0x110
    RwMatrix dirLightMat;     // 0x120
    void* fieldData;         // 0x160. Owned by the FLD resource until FldRc_Destroy
    u8 unkData[0x0c];
} __attribute__((aligned(16))) ResrcFld;

// 336 bytes. Types 13 and 21: a coloured quad on the XZ plane described by a center, quadParams [width, depth, angle] and its 4 corner points
typedef struct ResrcFldHit
{
    Resrc base;        // 0x00
    RwRGBA color;      // 0x100
    RwV3d center;      // 0x104
    f32 quadParams[3]; // 0x110. [width, depth, angle], not XYZ extents: K_BuildRotatedXzQuad halves width and depth for X / Z and rotates by the third
    RwV3d vertices[4]; // 0x11c
    s32 materialId;    // 0x14c
} ResrcFldHit;

// 88 bytes
typedef struct ResrcManager
{
    Resrc* resLists[RESRC_TYPE_MAX]; // 0x00. Head of list for every type of resource
} ResrcManager;

ResrcManager* resrcMngCreate();
void resrcMngDestroy(ResrcManager* resManager);
Resrc* resrcMngCreateRes(ResrcManager* resManager, u16 resTypeId);
void resrcMngDestroyRes(ResrcManager* resManager, Resrc* res);
Resrc* resrcMngGetListHead(ResrcManager* resManager, u8 resType);
Resrc* resrcMngGetListTail(ResrcManager* resManager, u8 resType);
Resrc* resrcMngGetRes(ResrcManager* resManager, u16 resTypeId);
u32 resrcMngGetTotalResInList(ResrcManager* resManager, u8 resType);
const RwV4d* MT_Scene_GetEaseCurve(s32 index); // control points of curve `index` (the six-entry table at 0x6a2af0)

#endif
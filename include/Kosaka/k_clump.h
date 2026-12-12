#ifndef K_CLUMP_H
#define K_CLUMP_H

#include "rw/rwcore.h"
#include "Utils.h"

typedef struct RpAtomic RpAtomic;
typedef struct RpMaterial RpMaterial;
typedef struct RpClump RpClump;
typedef struct RpWorld RpWorld;
typedef struct RpHAnimHierarchy RpHAnimHierarchy;
typedef struct HCdvd HCdvd;

typedef RpAtomic* (*KAtomicCallback)(RpAtomic* atomic, void* data);
extern RpClump* func_004916d0(RpClump* clump, KAtomicCallback callback, void* data);

// 44 bytes. Render-list entry used by the field clump material callbacks.
typedef struct KClumpMaterialNode
{
    RpAtomic* object;                // 0x00
    u32 fogDisabled;                 // 0x04. 1 when the material carries "per3FogDisable" user data: the draw passes switch fog off around the atomic
    u32 transWall;                   // 0x08. 1 when the material carries "per3TrnsWall" user data: the passes queue a node whose colorScale alpha is in (0, 1) for the blend pass
    f32 colorScale[4];               // 0x0c
    u32 kind;                        // 0x1c
    u8 pad_0020[8];                  // 0x20
    struct KClumpMaterialNode* next; // 0x28
} KClumpMaterialNode;
typedef char KClumpMaterialNodeSizeCheck[(sizeof(KClumpMaterialNode) == 0x2c) ? 1 : -1];

typedef struct KClumpFreeState
{
    s32 nodeCount;                // 0x00. Nodes pushed on any list (K_Clump_AddAtomicCategory)
    s32 fogDisabledCount;         // 0x04. Nodes pushed with fogDisabled set
    /* K_Clump_AddAtomicCategory maps the material category to a list index:
     * category:  0 1 2 3 4 5 6 7 8 9
     * list:      0 0 3 7 8 1 2 4 5 6
     * K_Clump_DrawPrimaryPass visits 0, 3, 4, 5; K_Clump_DrawSecondaryPass 6;
     * K_Clump_DrawBlendPass visits 1, 2, 3, 8, 7 (list 3 is shared).
     * The category roles need named exporter settings or sample materials with
     * known render settings and matching per3MatAlpha values. */
    KClumpMaterialNode* lists[9]; // 0x08
} KClumpFreeState;

// Variable-length render list: count followed by up to 128 material nodes.
typedef struct KClumpNodeList
{
    s32 count;            // 0x00
    KClumpMaterialNode items[1]; // 0x04
} KClumpNodeList;

// 180 bytes. Task data for a field effect stream player.
typedef struct KClumpStreamWork
{
    u32 state;            // 0x00
    HCdvd* cdvd;          // 0x04
    u32 duration;         // 0x08
    u32 fromMemory;       // 0x0c
    u32 mode;             // 0x10
    struct MdlEffectRoot* stream;         // 0x14
    u32 current;          // 0x18
    u16 currentStatus;    // 0x1c
    u16 pad1e;            // 0x1e
    u32 count;            // 0x20
    struct MdlEffectRoot* queuedStreams[8]; // 0x24
    u32 queuedValues[8];  // 0x44
    u16 queuedStatus[8];  // 0x64
    char path[0x40];      // 0x74
} KClumpStreamWork;
typedef char KClumpStreamWorkSizeCheck[(sizeof(KClumpStreamWork) == 0xb4) ? 1 : -1];

/* 0xd0 bytes. The delayed sound task's work: sounds queued with K_FldFrame_QueueEplSound, started one per `delay` frames by K_FldFrame_UpdateEplDelayTask. */
typedef struct KClumpSoundWork
{
    s32 state;        // 0x00
    s32 delay;        // 0x04. Frames between two sounds
    s32 timer;        // 0x08
    s32 count;        // 0x0c
    u32 values[8];    // 0x10
    RwV3d positions[8]; // 0x30
    u32 sounds[8];    // 0x90
    u32 flags[8];     // 0xb0
} KClumpSoundWork;
typedef char KClumpSoundWorkSizeCheck[(sizeof(KClumpSoundWork) == 0xd0) ? 1 : -1];

void K_Clump_DrawBlendPass(KClumpFreeState* state, u32 mode);
void K_Clump_DrawPrimaryPass(KClumpFreeState* state, u32 mode);
void K_Clump_DrawSecondaryPass(KClumpFreeState* state, u32 mode);
void K_Clump_RenderVisibleAtomics(RpClump* object);
void* K_Clump_CreateBuckets(RpClump* sourceClump);
void K_Clump_UpdateObjects(RpClump* clump, RpHAnimHierarchy* hierarchy);
u32 K_Clump_GeometryHasMatUsrData(RpWorld* geometry, const char* name);
void K_Clump_AddMaterialNode(KClumpNodeList* entries, const KClumpMaterialNode* source);
void K_Clump_ClearNodeList(KClumpNodeList* list);   /* empties the list */
void K_FldFrame_DrawSortedTransNodes(KClumpNodeList* list);
extern KClumpNodeList gKClumpBlendList; // 008668f0. The field clump material list: filled by the stream player (k_clump.c), emptied and drawn by the shadow node and scene draw tasks

/* Integer user-data lookup by ordinal: the output pair is the value and its owning frame. */
typedef struct KClumpIntPropertyResult
{
    s32 value;
    RwFrame* frame;
} KClumpIntPropertyResult;

s32 K_Clump_CountIntUsrData(RpClump* object, const char* name);
/* Retail callers load a0 = 0 before the jal and the callee ignores it. */
void K_Clump_CreateKillMetricsTask(s32 unused);
/* Stub: returns NULL; its callers also load a0 = 0 (see K_Clump_CreateKillMetricsTask). */
void* K_Clump_CreateMetricsDrawTask(s32 unused);
void K_Clump_GetIntUsrDataAt(KClumpIntPropertyResult* result, RpClump* object, const char* name, s32 index);
s32 K_Clump_MatUsrDataGetInt(const RpMaterial* material, const char* name);
u32 K_Clump_MatUsrDataHasData(const RpMaterial* material, const char* name);

RwFrame* K_Clump_FindIntUsrDataFrame(RpClump* object, const char* name, s32 value);

u32 K_Clump_HasBlendPassEntries(const KClumpFreeState* state);
void K_Clump_FreeState(KClumpFreeState* state);
u32 K_Clump_StateFlagIsSet(const KClumpFreeState* state);

/* Atomic categories queued by K_Clump_AddAtomicCategory and drawn by the sorted transparency pass. */
enum KClumpMaterialKind {
    K_CLUMP_MAT_DUAL_PASS = 2,
    K_CLUMP_MAT_ALPHA48 = 3,
    K_CLUMP_MAT_ALPHA42 = 4,
    K_CLUMP_MAT_BLEND_ZWRITE = 5, // Provisional name: List membership does not settle the distinguishing depth-write or shadow-test behavior in all passes.
    K_CLUMP_MAT_BLEND_SHADOW_TEST = 6, // Provisional name: List membership does not settle the distinguishing depth-write or shadow-test behavior in all passes.
    K_CLUMP_MAT_PRIMARY_NO_ZWRITE = 7,
    K_CLUMP_MAT_PRIMARY_ZWRITE = 8,
    K_CLUMP_MAT_SECONDARY = 9,
};

#endif
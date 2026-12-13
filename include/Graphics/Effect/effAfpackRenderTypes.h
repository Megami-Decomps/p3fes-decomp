#ifndef EFF_AFPACK_RENDER_TYPES_H
#define EFF_AFPACK_RENDER_TYPES_H

#include "Utils.h"
#include "rw/rwplcore.h"

typedef struct RuntimeWork RuntimeWork;
typedef struct RuntimePathWork RuntimePathWork;

// 8 bytes. Start (0) and end (1) colour of one ribbon channel
typedef struct RuntimeColorPair
{
    u8 color[2][4];
} RuntimeColorPair;

// 0x18 bytes. Ribbon material descriptor
typedef struct RuntimeRibbonMaterial
{
    u32 flags;                // 0x00. Bit 0: the ribbon is textured
    void* texture;            // 0x04
    RuntimeColorPair pairs[2]; // 0x08. One colour pair per ribbon side
} RuntimeRibbonMaterial;

typedef char RuntimeRibbonMaterial_size_must_be_0x18[sizeof(RuntimeRibbonMaterial) == 0x18 ? 1 : -1];

// 0x34 bytes. Ribbon parameter block: section weights, side widths and turn weights
typedef struct RuntimeRibbonParam
{
    f32 mid[3];       // 0x00. Weights of the current/previous/next section directions (array order; eff_after.c maps indices 0, 2, 1 to mid, next, prev)
    f32 headMid;      // 0x0c
    f32 headNext;     // 0x10
    f32 tailMid;      // 0x14
    f32 tailPrev;     // 0x18
    f32 width[2];     // 0x1c
    f32 turnWeight[2];     // 0x24. Per-side turn weight (multiplied by the section turn factor and added to the geometric scale; not an opacity)
    f32 scale;       // 0x2c. Scale of the sum of both edge lengths
    f32 unused0030;       // 0x30
} RuntimeRibbonParam;

typedef char RuntimeRibbonParam_size_must_be_0x34[sizeof(RuntimeRibbonParam) == 0x34 ? 1 : -1];

// 0x18 bytes. Ribbon section configuration
typedef struct RuntimeRibbonConfig
{
    RuntimeRibbonParam* param;       // 0x00
    RuntimeRibbonMaterial* material; // 0x04
    s32 capacity;                    // 0x08. Samples kept per ring
    s32 sectionCount;                // 0x0c
    s32 mode;                        // 0x10. Ribbon layout
    f32 width;                       // 0x14
} RuntimeRibbonConfig;

typedef char RuntimeRibbonConfig_size_must_be_0x18[sizeof(RuntimeRibbonConfig) == 0x18 ? 1 : -1];

typedef struct AfPackEndpointKeys
{
    s32 firstHelperKey;
    s32 secondHelperKey;
} AfPackEndpointKeys;

// 0x24 bytes. Relocated afterimage pack: header counts, then the section/parameter/material/timing/command tables
typedef struct AfPack
{
    u32 flags;                     // 0x00
    s16 sectionCount;              // 0x04
    u16 parameterCount;            // 0x06
    u16 materialCount;             // 0x08
    u8 pad_000a[2];              // 0x0a
    RuntimeRibbonConfig* sections; // 0x0c. sectionCount configurations
    RuntimeRibbonParam* parameters; // 0x10
    RuntimeRibbonMaterial* materials; // 0x14
    AfPackEndpointKeys* endpointKeys;          // 0x18. A start/end pair per section
    u8** commands;                 // 0x1c. A command stream per section
    void* owner;                   // 0x20
} AfPack;

typedef char AfPack_size_must_be_0x24[sizeof(AfPack) == 0x24 ? 1 : -1];

// 0x08 bytes. One (geometry, material) pair in the render-object array.
typedef struct RuntimeRenderObject
{
    void* geometry;  // 0x00
    void* material;  // 0x04
} RuntimeRenderObject;

typedef char RuntimeRenderObject_size_must_be_0x08[sizeof(RuntimeRenderObject) == 0x08 ? 1 : -1];

// 0x08 bytes. One padded slot in the node's render-object pointer array.
typedef struct RuntimeRenderObjectSlot
{
    struct RpAtomic* atomic;       // 0x00. Its frame is the parent of the RenderWare object
    struct RpMaterial* material;   // 0x04. The ribbon triangles share this material
} RuntimeRenderObjectSlot;

typedef char RuntimeRenderObjectSlot_size_must_be_0x08[sizeof(RuntimeRenderObjectSlot) == 0x08 ? 1 : -1];

// 0x4c bytes. Sample rings, paths and interpolation state of one ribbon.
typedef struct RuntimeInterpolation
{
    const RuntimeRibbonConfig* config;   // 0x00
    u32 flags;          // 0x04. Bit 0: interpolation requested, bit 1: colours built
    s32 count;          // 0x08. Samples queued
    s32 writeIndex;     // 0x0c
    RwV3d* vectors[2];  // 0x10. Sampled positions and normals
    RwV3d* offsets[2][2]; // 0x18. Per vector set, the two offset rings
    RuntimePathWork* firstPath;  // 0x28. Sampled path storage (effAfterInitTrail: capacity - 1 columns, 0x40 rows)
    RuntimePathWork* secondPath; // 0x2c. The second one, same shape
    RwV3d* extraData;   // 0x30. Tail of the allocation owning the six rings; not separately freed
    RwMatrix* matrix;   // 0x34. Created by effAfterInitTrail (RwMatrixCreate)
    u32 phase;          // 0x38
    f32 time;           // 0x3c
    f32 fadeStartTime;           // 0x40
    f32 fadeDuration;             // 0x44
    s16 mode;           // 0x48. Ribbon layout
    u8 pad_004a[2];
} RuntimeInterpolation;
typedef char RuntimeInterpolation_size_must_be_0x4c[sizeof(RuntimeInterpolation) == 0x4c ? 1 : -1];

// 0x20 bytes. Resetting a section rewinds the command cursor to the start of its stream.
typedef struct RuntimeResetEntry
{
    u32 flags;                    // 0x00
    u16* cursor;                  // 0x04. Current opcode
    u16* commands;                // 0x08. First opcode of this section (AfPack::commands)
    u8 pad_000c[4];
    RuntimeInterpolation* target; // 0x10
    u32 elapsed;                  // 0x14
    u16 fadeGate;                    // 0x18
    u8 pad_001a[2];
    u32 duration;                 // 0x1c
} RuntimeResetEntry;

typedef char RuntimeResetEntry_size_must_be_0x20[sizeof(RuntimeResetEntry) == 0x20 ? 1 : -1];

// 0x18 bytes. A position and a normal in world space, one per render record.
typedef struct RuntimeRenderVectors
{
    RwV3d firstEndpoint; // 0x00
    RwV3d secondEndpoint;   // 0x0c
} RuntimeRenderVectors;

typedef char RuntimeRenderVectors_size_must_be_0x18[sizeof(RuntimeRenderVectors) == 0x18 ? 1 : -1];

// 0x24 bytes. Render node built by the render setup routine; the four record arrays follow it.
typedef struct RuntimeListNode
{
    u32 flags;                              // 0x00
    AfPack* input;                          // 0x04. Bound section configuration
    RuntimeInterpolation* entries;          // 0x08. 0x4c-byte trail queues
    RuntimeRenderObjectSlot* renderObjects; // 0x0c. Atomic/material pairs
    RuntimeResetEntry* resets;              // 0x10. 0x20-byte command records
    RuntimeRenderVectors* vectors;          // 0x14. Pairs of world-space samples
    struct RuntimeListNode* previous;       // 0x18
    struct RuntimeListNode* next;           // 0x1c
    RwRGBA color;                           // 0x20
} RuntimeListNode;

typedef char RuntimeListNode_size_must_be_0x24[sizeof(RuntimeListNode) == 0x24 ? 1 : -1];

#endif

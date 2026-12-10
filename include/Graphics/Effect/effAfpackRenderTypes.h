#ifndef EFF_AFPACK_RENDER_TYPES_H
#define EFF_AFPACK_RENDER_TYPES_H

#include "Utils.h"
#include "rw/rwplcore.h"

typedef struct RuntimeWork RuntimeWork;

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
    f32 mid[3];       // 0x00. Weights of the previous/current/next section directions
    f32 headMid;      // 0x0c
    f32 headNext;     // 0x10
    f32 tailMid;      // 0x14
    f32 tailPrev;     // 0x18
    f32 width[2];     // 0x1c
    f32 alpha[2];     // 0x24
    f32 lengthScale;  // 0x2c
    f32 unk_30;       // 0x30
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

// 0x24 bytes. Relocated afterimage pack: header counts, then the section/parameter/material/timing/command tables
typedef struct AfPack
{
    u32 flags;                     // 0x00
    s16 sectionCount;              // 0x04
    u16 parameterCount;            // 0x06
    u16 materialCount;             // 0x08
    u8 reserved0a[2];              // 0x0a
    RuntimeRibbonConfig* sections; // 0x0c. sectionCount configurations
    RuntimeRibbonParam* parameters; // 0x10
    RuntimeRibbonMaterial* materials; // 0x14
    void* timing;                  // 0x18. A start/end pair per section
    u8** commands;                 // 0x1c. A command stream per section
    void* owner;                   // 0x20
} AfPack;

typedef char AfPack_size_must_be_0x24[sizeof(AfPack) == 0x24 ? 1 : -1];

// 0x14 bytes. Alias of the runtime work used by the bind-and-run pass.
typedef struct RuntimeRenderBinding
{
    u32 flags;               // 0x00
    AfPack* config;     // 0x04
    void* renderObjects;     // 0x08
    u32 reserved;            // 0x0c
    void* entries;           // 0x10. count reset records, 0x20 bytes each
} RuntimeRenderBinding;

typedef char RuntimeRenderBinding_size_must_be_0x14[sizeof(RuntimeRenderBinding) == 0x14 ? 1 : -1];

// 0x08 bytes. One (geometry, material) pair in the render-object array.
typedef struct RuntimeRenderObject
{
    void* geometry;  // 0x00
    void* material;  // 0x04
} RuntimeRenderObject;

typedef char RuntimeRenderObject_size_must_be_0x08[sizeof(RuntimeRenderObject) == 0x08 ? 1 : -1];

// 0x08 bytes. A material's colour follows its flags word.
typedef struct RuntimeRenderMaterial
{
    u32 flags;     // 0x00. Bit zero marks a resource-backed material
    RwRGBA color;  // 0x04
} RuntimeRenderMaterial;

typedef char RuntimeRenderMaterial_size_must_be_0x08[sizeof(RuntimeRenderMaterial) == 0x08 ? 1 : -1];

// 0x08 bytes. One padded slot in the node's render-object pointer array.
typedef struct RuntimeRenderObjectSlot
{
    RwObject* atomic;            // 0x00. RenderWare atomic header, whose parent is its frame
    RuntimeRenderMaterial* material; // 0x04. Material with trailing colour bytes
} RuntimeRenderObjectSlot;

typedef char RuntimeRenderObjectSlot_size_must_be_0x08[sizeof(RuntimeRenderObjectSlot) == 0x08 ? 1 : -1];

// 0x4c bytes. One render record in RuntimeRenderNode::entries.
typedef struct RuntimeRenderEntry
{
    RuntimeRibbonConfig* config; // 0x00
    u8 reserved04[0x48];         // 0x04
} RuntimeRenderEntry;

typedef char RuntimeRenderEntry_size_must_be_0x4c[sizeof(RuntimeRenderEntry) == 0x4c ? 1 : -1];

// 0x20 bytes. Reset record used by the bind-and-run pass.
typedef struct RuntimeResetEntry
{
    u32 flags;            // 0x00
    u32 value;            // 0x04
    u8* commands;         // 0x08. The command stream of the pack section this record runs (AfPack::commands)
    u32 reserved0c;       // 0x0c
    void* work;           // 0x10
    u8 reserved14[0x0c];  // 0x14
} RuntimeResetEntry;

typedef char RuntimeResetEntry_size_must_be_0x20[sizeof(RuntimeResetEntry) == 0x20 ? 1 : -1];

// 0x18 bytes. A position and a normal in world space, one per render record.
typedef struct RuntimeRenderVectors
{
    RwV3d position; // 0x00
    RwV3d normal;   // 0x0c
} RuntimeRenderVectors;

typedef char RuntimeRenderVectors_size_must_be_0x18[sizeof(RuntimeRenderVectors) == 0x18 ? 1 : -1];

// 0x24 bytes. Render node built by the render setup routine; the four record arrays follow it.
typedef struct RuntimeRenderNode
{
    u32 flags;                              // 0x00
    RuntimeWork* input;                     // 0x04
    RuntimeRenderEntry* entries;            // 0x08. count records, 0x4c bytes each
    RuntimeRenderObjectSlot* renderObjects; // 0x0c. count atomic/material slots
    RuntimeResetEntry* resets;              // 0x10. count command records, 0x20 bytes each
    RuntimeRenderVectors* vectors;          // 0x14. count world-space samples, 0x18 bytes each
    u8 reserved18[8];                       // 0x18
    RwRGBA color;                           // 0x20. Default render colour
} RuntimeRenderNode;

typedef char RuntimeRenderNode_size_must_be_0x24[sizeof(RuntimeRenderNode) == 0x24 ? 1 : -1];

#endif

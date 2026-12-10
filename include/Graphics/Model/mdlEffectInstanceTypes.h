#ifndef MDL_EFFECT_INSTANCE_TYPES_H
#define MDL_EFFECT_INSTANCE_TYPES_H

#include "type.h"
#include "rw/rwTextureInternal.h"
#include "mdl_effect_emitter_internal.h"
#include "Graphics/Model/mdlEffectTypes.h"
#include "PackedRgba.h"

/* Effect-instance, particle and helper layouts recovered from the shared P4 sources. */

/* Parameter block the model effect copies in at +0x2C (0x68 bytes): colour keys, the size track, the
 * duration and the draw-flag byte. */
typedef struct MdlEffectModelParameters {
    EffectTintKeys tint; /* +0x00 */
    EffectScalarTrack size; /* +0x34 */
    u32 duration; /* +0x60 */
    u8 drawFlags; /* +0x64 */
    u8 pad65[3];
} MdlEffectModelParameters;

typedef struct BlurFilterNode {
    u8 pad00[0x10];
    s32 color; /* +0x10 */
    union {
        f32 scalar;
        s32 signedValue;
    } scale; /* +0x14 */
    union {
        s32 signedValue;
        u16 half[2];
    } kind; /* +0x18 */
    s32 elapsed; /* +0x1C */
    u8 * slots; /* +0x20 */
    union {
        const void * constPointer;
        u8 * bytes;
    } configuration; /* +0x24 */
    u8 * reference; /* +0x28 */
    s32 nodeNext; /* +0x2C */
    s32 nodePrevious; /* +0x30 */
    u8 pad34[0x10];
    s16 tag; /* +0x44 */
    u8 pad46[0x2];
    u8 * owner; /* +0x48 */
    u8 pad4C[0x14];
} BlurFilterNode;

/* Layouts follow the node constructors (0x60 bytes), slot stride (0x34)
 * and configuration readers. Mode-dependent integer, float and alpha-byte
 * representations share unions; unknown resource spans stay uninterpreted. */
typedef struct BlurFilterParameters {
    union { /* packed: sw .signedValue at 0x3499a0; sb .signedByte[3] at 0x349a00 (effBlurFilterUpdateScreenRect) */
        s32 signedValue;
        s8 signedByte[4];
    } unk00; /* +0x00 */
    union {
        f32 scalar;
        u32 unsignedValue;
        PackedRgba colour;
    } unk04; /* +0x04 */
    union {
        f32 scalar;
        s32 signedValue;
    } unk08; /* +0x08 */
    union {
        f32 scalar;
        PackedRgba colour;
    } unk0C; /* +0x0C */
    union {
        f32 scalar;
        s32 signedValue;
    } unk10; /* +0x10 */
    union {
        f32 scalar;
        s32 signedValue;
    } unk14; /* +0x14 */
    union {
        f32 scalar;
        s32 signedValue;
    } unk18; /* +0x18 */
    f32 unk1C; /* +0x1C */
    f32 unk20; /* +0x20 */
    f32 unk24; /* +0x24 */
    union {
        f32 scalar;
        s32 signedValue;
    } unk28; /* +0x28 */
    f32 unk2C; /* +0x2C */
    f32 unk30; /* +0x30 */
} BlurFilterParameters;

/* The configuration is the effect's parameter block: colour and opacity keys, three scalar tracks, the
 * duration and screen-space flag, then the 0xC0-byte live parameter block the callbacks refresh. */
typedef struct BlurFilterConfiguration {
    EffectTintKeys tint; /* +0x00 */
    EffectScalarTrack intensity; /* +0x34 */
    EffectScalarTrack spread; /* +0x60 */
    EffectScalarTrack extent; /* +0x8C */
    s32 duration; /* +0xB8 */
    u8 screenSpace; /* +0xBC */
    u8 padBD[0x3];
    BlurFilterParameters params; /* +0xC0 */
} BlurFilterConfiguration;

typedef struct BlurFilterQuad {
    u8 pad00[0x14];
    f32 unk14; /* +0x14 */
    f32 unk18; /* +0x18 */
    f32 unk1C; /* +0x1C */
    f32 unk20; /* +0x20 */
    f32 unk24; /* +0x24 */
    f32 unk28; /* +0x28 */
} BlurFilterQuad;

typedef struct BlurFilterRef {
    s32 kind; /* +0x00 */
    s32 references; /* +0x04 */
    u8 * resource; /* +0x08 */
} BlurFilterRef;

typedef struct BlurFilterSlot {
    union {
        f32 scalar;
        u32 unsignedValue;
    } unk00; /* +0x00 */
    union {
        f32 scalar;
        s32 signedValue;
    } unk04; /* +0x04 */
    u8 pad08[0x4];
    union { /* packed: lw/sw .signedValue (+0xc) at 0x348f94/0x348f98; sb .byte[3] at 0x3491f4 (mdlEffectInitRandomQuad, effBlurFilterTickSlotsA) */
        s32 signedValue;
        u8 byte[4];
    } unk0C; /* +0x0C */
    s32 unk10; /* +0x10 */
    f32 unk14; /* +0x14 */
    f32 unk18; /* +0x18 */
    f32 unk1C; /* +0x1C */
    f32 unk20; /* +0x20 */
    f32 unk24; /* +0x24 */
    f32 unk28; /* +0x28 */
    f32 unk2C; /* +0x2C */
    f32 unk30; /* +0x30 */
} BlurFilterSlot;

typedef struct RwMatrixTag RwMatrixTag;

/* Share the native matrix declaration with camera users. */
typedef RwMatrixTag BtlShuffleMatrix;

typedef struct DistortParticleRecord {
    f32 xPhase; /* +0x00 */
    f32 xStep; /* +0x04 */
    f32 xAmplitude; /* +0x08 */
    f32 yPhase; /* +0x0C */
    f32 yStep; /* +0x10 */
    f32 yAmplitude; /* +0x14 */
    f32 scale; /* +0x18 */
} DistortParticleRecord;

typedef struct DistortParticleSourceList {
    u8 pad00[0x8];
    s32 count; /* +0x08 */
    s32 flags; /* +0x0C */
    s32 active; /* +0x10 */
    u8 pad14[0x4];
    u8 * records; /* +0x18 */
} DistortParticleSourceList;

typedef struct DistortParticleSourceRecord {
    u8 pad00[0x10];
    s32 state; /* +0x10 */
    s32 color; /* +0x14 */
    f32 scale; /* +0x18 */
    f32 angle; /* +0x1C */
} DistortParticleSourceRecord;

typedef struct EffGeometryRaster {
    u8 pad00[0xC];
    u32 unk0C; /* +0x0C */
    u32 unk10; /* +0x10 */
} EffGeometryRaster;

typedef struct EffHlpData
{
    u8 raw[0x60];  // 0x00
    s32 mode;      // 0x60
    u8 tail[4];    // 0x64
} EffHlpData;      // 0x68

typedef struct EffHlpWork
{
    u8 zero[0x20];   // 0x00
    f32 alpha;       // 0x20
    s32 lastTex;     // 0x24
    u32 count;       // 0x28
    u8 pad[4];       // 0x2C
    EffHlpData data; // 0x30
    u32 *list;       // 0x98
    u32 *listAlloc;  // 0x9C
    Model *model; // 0xA0
} EffHlpWork;        // 0xA4

/* RingCreateKindInstance allocates this 0x50-byte header followed by kind data.
 * Quadword transforms occupy +0x00/+0x10/+0x20; the update paths copy them whole. */
typedef unsigned int EffRingQuad __attribute__((mode(TI)));

typedef struct EffRingInstance {
    EffRingQuad position;
    EffRingQuad rotation;
    EffRingQuad scale;
    s32 packedColor;
    s32 age;
    s32 kind;
    u8 *work;
    u8 *parameters;
    u8 pad44[0xC];
} EffRingInstance;

/* Ring circles share the width prefix; the center-filled variant stores its motion parameters four bytes earlier. */
typedef struct EffRingCircleParameters {
    u8 pad00[0x34];
    s32 duration;
    u32 segments;
    u8 pad3C[4];
    f32 radius;
    u8 pad44[0xC];
    f32 innerWidth, middleWidth, outerWidth;
    u8 pad5C[4];
    f32 speed, acceleration;
    u8 reverse;
} EffRingCircleParameters;

typedef struct EffRingCircleScaledParameters {
    u8 pad00[0x34];
    s32 duration;
    u32 segments;
    u8 pad3C[4];
    f32 radius;
    u8 pad44[0xC];
    f32 innerWidth, middleWidth, outerWidth;
    f32 speed, acceleration;
    u8 reverse;
} EffRingCircleScaledParameters;

/* Random scale words precede this 0x10-byte tail in the same allocation. */
typedef struct EffRingRandomBlock {
    u8 *scales;
    MdlEffectVectorInstance *sourceInstance;
    EffGeometryBlock *geometry;
    void *allocation;
} EffRingRandomBlock;

typedef struct MdlCallbackState {
    u8 pad00[0x34];
    s32 count;
    s32 callbackIndex;
} MdlCallbackState;

typedef struct { u8 c0; u8 c1; u8 c2; u8 c3; } MdlCol;

/* Colour and screen rectangle (left, top, right, bottom at +0x8) of the direct quad builder. */
typedef struct MdlEffectRectParameters {
    u8 color[4];
    u8 pad4[4];
    f32 left, top, right, bottom;
} MdlEffectRectParameters;

/* World position of a camera frame: the modelling matrix's translation row. */
typedef struct MdlEffectFramePosition {
    u8 pad0[0x40];
    f32 x, y, z;
} MdlEffectFramePosition;

typedef struct MdlEffectCamera {
    u32 unk0;
    u8 *frame;
    u8 pad8[0x18];
    u8 viewMatrix[0x40]; /* +0x20 */
    s32 raster;
    s32 depthRaster;
    u8 pad68[0x18];
    f32 nearPlane, farPlane;
} MdlEffectCamera;

/* Camera texture retained by the screen-overlay task. */
typedef struct MdlEffectCameraTexture {
    u8 phase;             /* +0x00 */
    u8 pad1;
    u16 duration;         /* +0x02 */
    u16 elapsed;          /* +0x04 */
    u8 pad6[2];
    RwRaster *raster;     /* +0x08 */
    RwCamera *camera;     /* +0x0C */
} MdlEffectCameraTexture;

/* Scheduler payload pointer and per-command counter used by the fade/UI
 * callbacks. Payload layouts differ by callback, so the pointer stays opaque. */
typedef struct MdlEffectCommand {
    f32 position[3];
    u32 unkC;
    f32 orientation[4];
    f32 scale;
    u32 unk24;
    u32 counter;
    u32 unk2C;
    u8 *object;
    u32 unk34;
    u8 *parameters;
} MdlEffectCommand;

typedef struct MdlEffectDelayParameters { u8 pad0[0x38]; u32 entryCount; } MdlEffectDelayParameters;

typedef struct MdlEffectDelayedEntry { u32 unk0; s32 age; u8 pad8[8]; } MdlEffectDelayedEntry;

/* One lens-flare element: 13 per variant, each a textured quad at a fraction of the way from the anchor to the
 * screen centre. */
typedef struct MdlEffectFlareEntry {
    f32 positionFactor; /* +0x00 */
    f32 sizeFactor; /* +0x04 */
    u8 texture; /* +0x08: effect texture index */
    u8 pad09[3];
    u32 packedColor; /* +0x0C: the element is hidden when its alpha byte is zero */
} MdlEffectFlareEntry;

typedef struct MdlEffectFlareInstance {
    EffectVuVector position; /* +0x00 */
    s32 age; /* +0x10 */
    s32 packedColor; /* +0x14 */
    EffectTintKeys tint; /* +0x18: colour keys, then the opacity keys at +0x3C (resourceId.half[0]: the draw layer slot) */
    f32 scale; /* +0x4C */
    s32 duration; /* +0x50 */
    u8 variant; /* +0x54 */
    u8 pad55[3];
    struct EffMultipartBlock *geometry; /* +0x58 */
} MdlEffectFlareInstance;

typedef struct MdlEffectInstance {
    f32 positionX; /* +0x0 */
    f32 positionY; /* +0x4 */
    f32 positionZ; /* +0x8 */
    u8 padC[4];
    f32 rotation[4]; /* +0x10 */
    f32 scale; /* +0x20 */
    f32 layerWeight; /* +0x24 */
    s32 tint; /* +0x28 */
    MdlEffectModelParameters params; /* +0x2C */
    Model *model; /* +0x94 */
    u32 elapsed; /* +0x98 */
    struct MdlEffectInstance *next; /* +0x9C, pool 0 list link */
} MdlEffectInstance;

typedef struct MdlEffectLineNovaInstance { u8 position[0x10]; s32 packedColor; s32 age; s32 kind; } MdlEffectLineNovaInstance;


/* Material-color callback input: a geometry wrapper pointer at +0x3C.
 * The concrete effect subtype is not established by this callback alone. */
typedef struct MdlEffectMaterialOwner { u8 pad0[0x3C]; u8 **geometry; } MdlEffectMaterialOwner;

/* Intrusive node fields and the lookup key used by mdlEffectFindNodeById. */
typedef struct MdlEffectNode {
    MdlEffectState state;
    s32 startFrame;
    s32 flags;
    u8 attributes[4];
    u8 *children;
    u8 *primitive; /* the node's primitive; mdlEffectFindNodeById compares its address with the id */
    s32 sourceIndex;
    s32 sourceFlags;
    char name[0x10];
    u8 *next;
    u8 *previous;
    u8 padB4[0xC];
} MdlEffectNode;

/* Partial layouts: only the fields accessed by these helpers are established. */
typedef struct MdlEffectObject {
    u8 pad00[0x40];
    u_long128 position;
    u_long128 orientation;
    u8 pad60[4];
    u32 packedColor;
    u8 pad68[0x1c];
    u32 frameCount;
} MdlEffectObject;

typedef struct MdlEffectQuadState {
    u32 unk0;
    s32 unk4;
    s32 unk8;
    f32 unkC;
    u32 unk10;
    f32 centerX, centerY;
    f32 left, top, right, bottom;
} MdlEffectQuadState;

typedef struct MdlEffectQuadEntry {
    u32 frame;
    f32 progress;
    MdlEffectQuadState state;
} MdlEffectQuadEntry;

/* Randomized quad initializer: source +0x28 is the full side length;
 * generated bounds are centered on the independently jittered X/Y values. */
typedef struct MdlEffectQuadParameters {
    u32 unk0;
    s32 frameRange;
    u32 unk8;
    s32 unkC;
    s32 unk10;
    f32 unk14;
    u32 unk18;
    f32 centerX, centerY, spread;
    s32 size;
} MdlEffectQuadParameters;

/* Common fields read by the kind-specific scale appliers. Parameter meaning
 * beyond the common multiplier operation is not established. Three 8-byte
 * entries begin at +0x74; only the first float of each entry is scaled. */
typedef struct MdlEffectScalePair { f32 value; u32 unk4; } MdlEffectScalePair;

typedef struct MdlEffectScaleParameters {
    u8 pad0[0x64];
    f32 unk64;
    f32 unk68;
    u8 pad6C[8];
    MdlEffectScalePair components[3];
    u8 pad8C[0x3C];
    f32 unkC8;
    f32 unkCC;
    f32 unkD0;
    f32 unkD4;
    f32 unkD8;
    f32 unkDC;
    f32 unkE0;
    f32 unkE4;
    f32 unkE8;
    f32 unkEC;
    f32 unkF0;
} MdlEffectScaleParameters;

typedef struct MdlEffectShakeRecord {
    s32 duration; /* +0x0 */
    u16 amplitude; /* +0x4 */
    u8 pad6[0x2];
    u32 fadeIn; /* +0x8 */
    s32 fadeOut; /* +0xC */
    u8 pad10[0x4];
} MdlEffectShakeRecord;

/* The work of a shake sequence task: the frame counter, then the record the envelope reads. */
typedef struct MdlEffectShakeTask {
    s32 frame; /* +0x0 */
    MdlEffectShakeRecord record; /* +0x4 */
} MdlEffectShakeTask;

/* Self-relative parameter blocks become direct pointers when their allocation
 * word is nonzero. Freeing clears the pointer, count and allocation together. */
typedef struct MdlEffectSource {
    u8 pad0[0xC];
    u16 helperFormat; /* +0x0C. 0 includes a helper-data header before the model. */
    u8 pad0E[2];
    u8 *parameters;
    s32 count;
    u8 *allocation;
    u32 unk1C;
    u8 *secondaryParameters;
    s32 secondaryCount;
    u8 *secondaryAllocation;
} MdlEffectSource;

typedef struct MdlEffectRumbleParams
{
    s16 duration;   // 0x00
    u8 unk_02[2];
    s16 intensity;  // 0x04
    u8 unk_06[2];
    s16 onFrames;   // 0x08
    u8 unk_0a[2];
    s16 offFrames;  // 0x0c
} MdlEffectRumbleParams;

typedef struct WindEffect {
    u8 pad0[0x20];
    u_long128 unk20; /* +0x20 */
    s32 tint; /* +0x30 */
    u32 elapsed; /* +0x34 */
    u32 kind; /* +0x38 */
    struct MdlEffectMultipartBlock *block; /* +0x3C */
    void *config; /* +0x40 */
} WindEffect;

/* The effect colours are the SDK's RwRGBA (battle units keep theirs in BtlUnit::cols). */
typedef struct RwRGBA BtlEplColor;
typedef struct BtlEplV3
{
    f32 x;
    f32 y;
    f32 z;
} BtlEplV3;


/* Size of the screen-capture texture and the raster that holds it (0x00957ba8). */
typedef struct MdlEffectScreenCapture {
    u8 *raster;   /* +0x00. The cached display raster (an RwRaster) */
    f32 width;    /* +0x04 */
    f32 height;   /* +0x08 */
} MdlEffectScreenCapture;
extern MdlEffectScreenCapture gEffectScreenCapture;

#include "Graphics/Model/mdlEffectLightState.h"

#endif

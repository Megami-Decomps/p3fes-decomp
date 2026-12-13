#ifndef MDL_EFFECT_INSTANCE_TYPES_H
#define MDL_EFFECT_INSTANCE_TYPES_H

#include "type.h"
#include "rw/rwTextureInternal.h"
#include "mdl_effect_emitter_internal.h"
#include "Graphics/Model/mdlEffectTypes.h"
#include "PackedRgba.h"
#include "Graphics/Model/mdlEffectEffTypes.h"

/* Effect-instance, particle and helper layouts recovered from the shared P4 sources. */

/* Parameter block the model effect copies in at +0x2C (0x68 bytes): colour keys, the size track, the
 * duration and the depth test / write byte. */
typedef struct MdlEffectModelParameters {
    EffectTintKeys tint; /* +0x00 */
    EffectScalarTrack size; /* +0x34 */
    u32 duration; /* +0x60 */
    u8 enableDepthTestAndWrite; /* +0x64: non-zero sets MDL_FLAG_ZTEST | MDL_FLAG_ZWRITE on the model at draw, zero clears them */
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
    s32 configColorPrefix; /* +0x30 */
    u8 pad34[0x10];
    s16 configColorHalf14; /* +0x44 */
    u8 pad46[0x2];
    u8 * configColorWord18; /* +0x48 */
    u8 pad4C[0x14];
} BlurFilterNode;

/* The live parameter block at BlurFilterConfiguration+0xC0 is one of these per-kind views. The kind rows of
 * gEffBlurFilterKindsA (rows 1..5 and 7: A1..A5, A7) and gEffBlurFilterKindsB (rows 1 and 2: B1, B2) give the
 * payload size as 0xC0 + the view size; each kind's update, slot and draw functions read only its own view.
 * Mode-dependent integer and float words share unions. */

/* A1: full-screen zoom / rotate of the captured screen (effBlurFilterUpdateScreenRect, drawn by DrawSlotPass). */
typedef struct BlurFilterParamsA1 {
    PackedRgba color; /* +0x00 */
    u32 unused0004; /* +0x04: the resource id copy effBlurFilterUpdateScreenRect writes; no reader */
    f32 angle; /* +0x08 */
    f32 scale; /* +0x0C */
    f32 centerX; /* +0x10 */
    f32 centerY; /* +0x14 */
    f32 left; /* +0x18 */
    f32 top; /* +0x1C */
    f32 right; /* +0x20 */
    f32 bottom; /* +0x24 */
} BlurFilterParamsA1;

/* A2: rectangle anchored at the projected effect position and scaled by the projected radius (effBlurFilterUpdateRectFromScale, drawn by DrawRefPass); with the
 * configuration's screenSpace flag set it is the fixed centre (320, 224) plus / minus the extent instead. */
typedef struct BlurFilterParamsA2 {
    u32 unused0000; /* +0x00: part of the file record's copy, zero in every disc record */
    PackedRgba color; /* +0x04 */
    s32 unused0008; /* +0x08: the resource id copy effBlurFilterUpdateRectFromScale writes; no reader */
    f32 angle; /* +0x0C */
    f32 scale; /* +0x10 */
    f32 centerX; /* +0x14 */
    f32 centerY; /* +0x18 */
    f32 left; /* +0x1C */
    f32 top; /* +0x20 */
    f32 right; /* +0x24 */
    f32 bottom; /* +0x28 */
} BlurFilterParamsA2;

/* A3: randomly placed quads, the slot table of effBlurFilterAllocSlots / StepSlotsA / TickSlotsA.
 * The disc records hold stale values in words the update rewrites every step (A3 +0x14 0.005, +0x18 0.13, +0x24 0x100; A4 +0x14 0.025,
 * +0x1C -2.4 / 7.0, +0x28 0x100); only +0, +4, +8, +0x28 (A3) and +0, +4, +8, +0x18 (A4) are authored. */
typedef struct BlurFilterParamsA3 {
    u32 slotCount; /* +0x00 */
    u32 frameRange; /* +0x04 */
    f32 phaseStep; /* +0x08 */
    PackedRgba color; /* +0x0C */
    s32 resourceId; /* +0x10 */ // Provisional name: provenance suggests an ID but its copy is not dereferenced
    f32 angleRadians; /* +0x14 */
    f32 scaleAmplitude; /* +0x18 */
    f32 centerX; /* +0x1C */
    f32 centerY; /* +0x20 */
    f32 spread; /* +0x24 */
    s32 size; /* +0x28 */
} BlurFilterParamsA3;

/* A4: ring of quads, the slot table of effBlurFilterAllocRingSlots / StepSlotsC / AdvanceSlots (stale disc words: see A3). */
typedef struct BlurFilterParamsA4 {
    u32 slotCount; /* +0x00 */
    f32 progressStep; /* +0x04 */
    f32 progressSpacing; /* +0x08 */
    PackedRgba color; /* +0x0C */
    s32 resourceId; /* +0x10 */ // Provisional name: source name suggests an ID but no lookup uses the copy
    f32 angleRadians; /* +0x14 */
    f32 scaleAmplitude; /* +0x18 */
    f32 phaseStep; /* +0x1C */
    f32 centerX; /* +0x20 */
    f32 centerY; /* +0x24 */
    s32 radius; /* +0x28: written as (s32)extent, read as (f32)s32 */
} BlurFilterParamsA4;

/* A5: offset overlay (effBlurFilterUpdateScreenRectSimple, drawn by DrawOverlay through mdlEffectBuildOffsetQuad). */
typedef struct BlurFilterParamsA5 {
    PackedRgba color; /* +0x00 */
    u32 unused0004; /* +0x04: the resource id copy effBlurFilterUpdateScreenRectSimple writes; no reader */
    f32 offsetAngleDegrees; /* +0x08 */
    f32 offsetPixels; /* +0x0C */
    f32 unused0010; /* +0x10: the centre x effBlurFilterUpdateScreenRectSimple writes (320.0f); no builder reads it */
    f32 unused0014; /* +0x14: the centre y written there (224.0f); no reader */
    f32 left; /* +0x18 */
    f32 top; /* +0x1C */
    f32 right; /* +0x20 */
    f32 bottom; /* +0x24 */
} BlurFilterParamsA5;

/* A7: spawned quads, the slot table of effBlurFilterAllocSpawnSlots / StepSlotsB / TickSlotsB / SpawnSlot. */
typedef struct BlurFilterParamsA7 {
    u32 slotCount; /* +0x00 */
    u32 frameRange; /* +0x04 */
    f32 phaseStep; /* +0x08 */
    PackedRgba color; /* +0x0C */
    s32 resourceId; /* +0x10 */ // Provisional name: copied word could be retained metadata with no current resource meaning
    f32 angleRadians; /* +0x14 */
    f32 scaleAmplitude; /* +0x18 */
    f32 centerX; /* +0x1C */
    f32 centerY; /* +0x20 */
    f32 unused0024; /* +0x24: the extent effBlurFilterStepSlotsB writes where A3 keeps its spread; no A7 reader */
    s32 size; /* +0x28 */
    f32 minSpanY; /* +0x2C */
    f32 minSpanX; /* +0x30 */
    u8 unused0034[0x40]; /* +0x34: resource tail, never touched */
} BlurFilterParamsA7;

/* B1: full-screen untextured colour quad (effBlurFilterUpdateScreenRectFlagged, drawn by DrawAux). */
typedef struct BlurFilterParamsB1 {
    PackedRgba color; /* +0x00 */
    u32 unused0004; /* +0x04: the resource id copy effBlurFilterUpdateScreenRectFlagged writes; no reader */
    f32 left; /* +0x08 */
    f32 top; /* +0x0C */
    f32 right; /* +0x10 */
    f32 bottom; /* +0x14 */
} BlurFilterParamsB1;

/* B2: rectangle anchored at the projected effect position and scaled by the projected radius (effBlurFilterUpdateRectFromScaleAux, drawn by DrawPassB); with the
 * configuration's screenSpace flag set it is the fixed centre (320, 224) plus / minus the extent instead. */
typedef struct BlurFilterParamsB2 {
    u32 unused0000; /* +0x00: part of the file record's copy, zero in every disc record */
    f32 unused0004; /* +0x04: the centre x effBlurFilterUpdateRectFromScaleAux writes; no builder reads it */
    f32 unused0008; /* +0x08: the centre y written there; no reader */
    PackedRgba color; /* +0x0C */
    s32 unused0010; /* +0x10: the resource id copy written there; no reader */
    f32 left; /* +0x14 */
    f32 top; /* +0x18 */
    f32 right; /* +0x1C */
    f32 bottom; /* +0x20 */
} BlurFilterParamsB2;

/* The configuration is the effect's parameter block: colour and opacity keys, three scalar tracks, the
 * duration and screen-space flag (a 0xC0-byte prefix), then the live parameter block the callbacks refresh (the kind's view, whose size varies by kind). */
typedef struct BlurFilterConfiguration {
    EffectTintKeys tint; /* +0x00 */
    EffectScalarTrack intensity; /* +0x34 */
    EffectScalarTrack angleTrack; /* +0x60 */
    EffectScalarTrack extent; /* +0x8C */
    s32 duration; /* +0xB8 */
    u8 screenSpace; /* +0xBC */
    u8 padBD[0x3];
    union { /* union of the per-kind parameter views: kind table row -> view (gEffBlurFilterKindsA rows 1..5,7 = A1,A2,A3,A4,A5,A7; gEffBlurFilterKindsB rows 1,2 = B1,B2); the kind table's size column is the total payload size, 0xC0 + the view size (A rows 1 / 2 / 7: 0xe8 / 0xec / 0x134, B rows 1 / 2: 0xd8 / 0xe4), so 0xC0 is the prefix length, not a fixed tail size */
        BlurFilterParamsA1 a1;
        BlurFilterParamsA2 a2;
        BlurFilterParamsA3 a3;
        BlurFilterParamsA4 a4;
        BlurFilterParamsA5 a5;
        BlurFilterParamsA7 a7;
        BlurFilterParamsB1 b1;
        BlurFilterParamsB2 b2;
    } params; /* +0xC0 */
} BlurFilterConfiguration;

/* What the draw code of a blur slot gets: pad_0000 is slot +0x08, the billboard (colour, screen rectangle) starts at slot +0x0C. */
typedef struct MdlEffectChainBody {
    u8 pad_0000[4];
    MdlEffectBillboardParameters billboard; /* +0x04 */
} MdlEffectChainBody;

/* A3 / A7 slot (0x34): frames of delay, the reseed phase, then the body handed to the draw code. */
typedef struct BlurFilterRandomSlot {
    u32 delay; /* +0x00: random start delay in frames, counted down by TickSlotsA / TickSlotsB */
    f32 phase; /* +0x04: starts at -pi, the reseed marker is pi + 1, sin(phase) drives the scale */
    MdlEffectChainBody body; /* +0x08 */
} BlurFilterRandomSlot;

/* A4 slot (0x34): the fraction of the life elapsed (negative while the slot waits), the wobble phase, the body. */
typedef struct BlurFilterRingSlot {
    f32 progress; /* +0x00 */
    f32 phase; /* +0x04 */
    MdlEffectChainBody body; /* +0x08 */
} BlurFilterRingSlot;

typedef struct BlurFilterRef {
    s32 kind; /* +0x00 */
    s32 references; /* +0x04 */
    u8 * resource; /* +0x08 */
} BlurFilterRef;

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
    s32 ticks; /* +0x10 */
    u8 pad14[0x4];
    u8 * records; /* +0x18 */
} DistortParticleSourceList;

typedef struct DistortParticleSourceRecord {
    u8 pad00[0x10];
    s32 age; /* +0x10 */
    s32 color; /* +0x14 */
    f32 scale; /* +0x18 */
    f32 angle; /* +0x1C */
} DistortParticleSourceRecord;

typedef struct EffGeometryRaster {
    u8 pad00[0xC];
    u32 width; /* +0x0C */
    u32 height; /* +0x10 */
} EffGeometryRaster;

typedef struct EffHlpData
{
    u8 raw[0x60];  // 0x00
    s32 duration;      // 0x60. Length in frames; non-zero plays the model animation once, zero loops it (EffHelperCreate)
    u8 tail[4];    // 0x64
} EffHlpData;      // 0x68

typedef struct EffHlpWork
{
    u8 positionAndRotation[0x20];   // 0x00
    f32 scale;       // 0x20. Uniform view scale of the helper sprite (1.0 by default), multiplied into its transform
    s32 packedColor;     // 0x24. Packed tint the sampled colour is modulated with (-1 by default)
    u32 count;       // 0x28
    u8 pad[4];       // 0x2C
    EffHlpData data; // 0x30
    struct MdlEffectRoot **list;      // 0x98
    struct MdlEffectRoot **listAlloc; // 0x9C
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
    u32 pad_0000;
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
    u32 pad_000c;
    f32 orientation[4];
    f32 scale;
    u32 pad_0024;
    u32 counter; /* +0x28: the common elapsed-frame counter (the rumble step reads it; not a dedicated fade or UI payload) */
    u32 pad_002c;
    u8 *object;
    u32 pad_0034;
    u8 *parameters;
} MdlEffectCommand;

typedef struct MdlEffectDelayParameters { u8 pad0[0x38]; u32 entryCount; } MdlEffectDelayParameters;

typedef struct MdlEffectDelayedEntry { u32 pad_0000; s32 age; u8 pad8[8]; } MdlEffectDelayedEntry;

/* One lens-flare element: 13 per variant, each placed at centre + (anchor - centre) * positionFactor (a signed multiplier from the screen
 * centre, e.g. 0.95, -0.8, -1; not a bounded anchor-to-centre fraction); the draw emits four quads per element (stride 16). */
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
    f32 animSpeed; /* +0x24: speed handed to the model animation at draw; 1.0 once the effect advances, reset to 0.0 after each draw */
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

/* Intrusive node fields and the lookup key used by mdlEffectFindNodeByPrimitive. */
typedef struct MdlEffectNode {
    MdlEffectState state;
    s32 startFrame;
    s32 flags;
    u8 attributes[4];
    u8 *children;
    u8 *primitive; /* the node's primitive; mdlEffectFindNodeByPrimitive compares its address with the id */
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
} MdlEffectObject;

/* Common fields read by the kind-specific scale appliers. Parameter meaning
 * beyond the common multiplier operation is not established. Three 8-byte
 * entries begin at +0x74; only the first float of each entry is scaled. */
/* Pairs [0] and [1] overlay size.firstMiddle/firstFraction and secondMiddle/secondFraction; pair [2] overlays EffectScalarTrack.pad24,
 * which the key sampler never reads. */
typedef struct MdlEffectScalePair { f32 value; f32 fraction; } MdlEffectScalePair;

typedef struct MdlEffectScaleParameters {
    u8 pad_0000[0x64];
    f32 sizeStart; /* +0x64: common.size.keys.start */
    f32 sizeEnd; /* +0x68: common.size.keys.end */
    u8 pad_006c[8];
    MdlEffectScalePair middles[3]; /* +0x74 */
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
    s32 parameterBytes;
    u8 *allocation;
    u32 pad_001c;
    u8 *secondaryParameters;
    s32 secondaryBytes;
    u8 *secondaryAllocation;
} MdlEffectSource;

typedef struct MdlEffectRumbleParams
{
    s16 duration;   // 0x00
    u8 pad_0002[2];
    s16 intensity;  // 0x04
    u8 pad_0006[2];
    s16 onFrames;   // 0x08
    u8 pad_000a[2];
    s16 offFrames;  // 0x0c
} MdlEffectRumbleParams;

typedef struct WindEffect {
    u8 pad0[0x20];
    u_long128 pad_0020; /* +0x20 */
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

#ifndef POLYGON_FLASH_INTERNAL_H
#define POLYGON_FLASH_INTERNAL_H

#include "type.h"
#include "sce/eetypes.h"
#include "Graphics/Model/mdlEffectTypes.h"
#include "effect_vu0_internal.h"
#include "effect_mesh_internal.h"
#include "eff_geometry_block_internal.h"

/* Layouts recovered in the Persona 4 effPolygonFlash.c twin (identical retail bytes). */

/* 4-byte color, copied field-by-field by retail. */
typedef RwRGBA Color4;

/* Common flash instance header: the quad-copy allocator reserves 0x50 bytes
 * before its variable parameter payload; all emitters read these same slots. */
typedef struct FlashEffect {
    f32 position[4], rotation[4];
    f32 scale[4];
    s32 color;
    u32 frame;
    u32 kind;
    u8 *state;
    u8 *parameters;
    u8 pad44[0xC];
} FlashEffect;

/* Allocation header that comes before the variant-sized particle array. */
typedef struct FlashBlock {
    u8 *particles;
    EffGeometryBlock *geometry;
    void *allocation;
    u8 padC[4];
} FlashBlock;

/* Motion block of flash kind 4 (Directional, parameter block 0x80 bytes): the words from +0x60. */
typedef struct FlashDirectionalMotion {
    f32 width; /* +0x60 */
    f32 widthRandomness; /* +0x64 */
    f32 length; /* +0x68 */
    f32 lengthRandomness; /* +0x6C */
    s32 lengthGrowthFrames; /* +0x70 */
    f32 angularVelocity; /* +0x74 */
    f32 angularRandomness; /* +0x78 */
    f32 angularAcceleration; /* +0x7C */
} FlashDirectionalMotion;

/* Motion block of flash kind 5 (Textured, parameter block 0x88 bytes): the words from +0x60. */
typedef struct FlashTexturedMotion {
    f32 width; /* +0x60 */
    f32 widthRandomness; /* +0x64 */
    f32 length; /* +0x68 */
    f32 lengthRandomness; /* +0x6C */
    f32 radialOffset; /* +0x70 */
    f32 radialOffsetRandomness; /* +0x74 */
    f32 radialVelocity; /* +0x78 */
    f32 radialVelocityRandomness; /* +0x7C */
    f32 radialAcceleration; /* +0x80 */
    u8  reverse; /* +0x84 */
} FlashTexturedMotion;

/* Motion block of flash kind 6 (CenteredStrip, parameter block 0xA4 bytes): the words from +0x60. */
typedef struct FlashCenteredStripMotion {
    f32 width; /* +0x60 */
    f32 widthRandomness; /* +0x64 */
    f32 startLength; /* +0x68 */
    f32 startLengthRandomness; /* +0x6C */
    f32 endLength; /* +0x70 */
    f32 endLengthRandomness; /* +0x74 */
    f32 startRadius; /* +0x78 */
    f32 startRadiusRandomness; /* +0x7C */
    f32 endRadius; /* +0x80 */
    f32 endRadiusRandomness; /* +0x84 */
    f32 startInclination; /* +0x88 */
    f32 startInclinationRandomness; /* +0x8C */
    f32 endInclination; /* +0x90 */
    f32 endInclinationRandomness; /* +0x94 */
    f32 angularVelocity; /* +0x98 */
    f32 angularVelocityRandomness; /* +0x9C */
    f32 angularAcceleration; /* +0xA0 */
} FlashCenteredStripMotion;

/* Motion block of flash kind 7 (Box, parameter block 0xA8 bytes): the words from +0x60. */
typedef struct FlashBoxMotion {
    f32 baseWidth; /* +0x60 */
    f32 tipWidth; /* +0x64 */
    f32 widthRandomness; /* +0x68 */
    f32 startLength; /* +0x6C */
    f32 startLengthRandomness; /* +0x70 */
    f32 endLength; /* +0x74 */
    f32 endLengthRandomness; /* +0x78 */
    f32 startRadius; /* +0x7C */
    f32 startRadiusRandomness; /* +0x80 */
    f32 endRadius; /* +0x84 */
    f32 endRadiusRandomness; /* +0x88 */
    f32 startInclination; /* +0x8C */
    f32 startInclinationRandomness; /* +0x90 */
    f32 endInclination; /* +0x94 */
    f32 endInclinationRandomness; /* +0x98 */
    f32 angularVelocity; /* +0x9C */
    f32 angularVelocityRandomness; /* +0xA0 */
    f32 angularAcceleration; /* +0xA4 */
} FlashBoxMotion;

/* Motion block of flash kind 8 (AgedBox, parameter block 0x98 bytes): the words from +0x60. */
typedef struct FlashAgedBoxMotion {
    f32 width; /* +0x60 */
    f32 widthRandomness; /* +0x64 */
    f32 length; /* +0x68 */
    f32 lengthRandomness; /* +0x6C */
    f32 startRadius; /* +0x70 */
    f32 startRadiusRandomness; /* +0x74 */
    f32 endRadius; /* +0x78 */
    f32 endRadiusRandomness; /* +0x7C */
    f32 inclination; /* +0x80 */
    f32 inclinationRandomness; /* +0x84 */
    f32 travelVelocity; /* +0x88 */
    f32 travelVelocityRandomness; /* +0x8C */
    f32 travelAcceleration; /* +0x90 */
    u8  reverse; /* +0x94 */
} FlashAgedBoxMotion;

/* Motion block of flash kind 9 (TexturedStrip, parameter block 0xA8 bytes): the words from +0x60. */
typedef struct FlashTexturedStripMotion {
    f32 width; /* +0x60 */
    f32 widthRandomness; /* +0x64 */
    f32 startLength; /* +0x68 */
    f32 startLengthRandomness; /* +0x6C */
    f32 endLength; /* +0x70 */
    f32 endLengthRandomness; /* +0x74 */
    f32 startRadius; /* +0x78 */
    f32 startRadiusRandomness; /* +0x7C */
    f32 endRadius; /* +0x80 */
    f32 endRadiusRandomness; /* +0x84 */
    f32 startInclination; /* +0x88 */
    f32 startInclinationRandomness; /* +0x8C */
    f32 endInclination; /* +0x90 */
    f32 endInclinationRandomness; /* +0x94 */
    f32 angularVelocity; /* +0x98 */
    f32 angularVelocityRandomness; /* +0x9C */
    f32 angularAcceleration; /* +0xA0 */
    f32 topV; /* +0xA4 */
} FlashTexturedStripMotion;

typedef union FlashMotion {
    FlashDirectionalMotion directional;
    FlashTexturedMotion textured;
    FlashCenteredStripMotion centeredStrip;
    FlashBoxMotion box;
    FlashAgedBoxMotion agedBox;
    FlashTexturedStripMotion texturedStrip;
} FlashMotion;

/* Shared parameter prefix. Variant motion fields follow the two colors. */
typedef struct FlashParameters {
    EffectTintKeys tint;
    u32 lastFrame;
    s32 count;
    u8 pad3C[8];
    f32 fadeIn, fadeOut;
    s32 life, births;
    u8 recycle, burst, geometryFlag;
    u8 pad57;
    u32 innerColor, outerColor;
    /* Motion payloads vary by flash kind (parameter block sizes 0x80 .. 0xa8). 0xa8 ends the shared prefix, not the retail parameters: kind 9 (the textured strip)
     * has an allocation size of 0x108 in the retail table and extends past 0xa8 into the palette and mode at 0xc4. */
    FlashMotion motion; /* +0x60 */
} FlashParameters;
typedef char FlashMotionSizeCheck[(sizeof(FlashMotion) == 0x48) ? 1 : -1];
typedef char FlashParametersSizeCheck[(sizeof(FlashParameters) == 0xa8) ? 1 : -1];

/* Four texture-coordinate pairs are filled per 0x20-byte quad. */
typedef struct FlashUvQuad {
    f32 coordinates[8];
} FlashUvQuad;


typedef struct FlashRotatingParticle {
    s32 age;
    f32 angularVelocity;
    f32 angle;
    f32 radius;
    f32 width;
    f32 length;
} FlashRotatingParticle;

typedef struct FlashRotatingState {
    FlashRotatingParticle *particles;
    EffGeometryBlock *geometryOwner;
    void *allocation;
    u8 pad_000c[4];
} FlashRotatingState;

typedef struct FlashRotatingConfig {
    u8 prefix[0x34];
    u32 lastFrame;
    s32 count;
    u8 unused003c[8]; /* part of a whole-struct copy; no code reads it */
    f32 fadeIn;
    f32 fadeOut;
    s32 life;
    s32 births;
    u8 recycle;
    u8 burst;
    u8 pad_0056[2];
    u32 innerColor;
    u32 outerColor;
    f32 width;
    f32 length;
    f32 sizeRandomness;
    f32 radius;
    f32 radiusRandomness;
    f32 angularVelocity;
    f32 angularRandomness;
    f32 angularAcceleration;
} FlashRotatingConfig;

typedef struct FlashVertex {
    f32 x, y, z;
} FlashVertex;

typedef char FlashRotatingParticleSize[(sizeof(FlashRotatingParticle) == 0x18) ? 1 : -1];
typedef char FlashRotatingStateSize[(sizeof(FlashRotatingState) == 0x10) ? 1 : -1];
typedef char FlashRotatingConfigSize[(sizeof(FlashRotatingConfig) == 0x80) ? 1 : -1];
typedef char FlashVertexSize[(sizeof(FlashVertex) == 0x0c) ? 1 : -1];

/* The inclusive colour-fill bound reproduces retail's branch shape; see docs/matching.md. */
typedef struct FlashRadialParticle {
    s32 age;
    f32 velocity;
    f32 angle;
    f32 firstRadius;
    f32 secondRadius;
    f32 baseRadius;
    f32 width;
} FlashRadialParticle;

typedef struct FlashRadialState {
    FlashRadialParticle *particles;
    EffGeometryBlock *geometryOwner;
    void *allocation;
    u8 pad_000c[4];
} FlashRadialState;

typedef struct FlashRadialConfig {
    u8 prefix[0x34];
    u32 lastFrame;
    s32 count;
    u8 unused003c[8]; /* part of a whole-struct copy; no code reads it */
    f32 fadeIn;
    f32 fadeOut;
    s32 life;
    s32 births;
    u8 recycle;
    u8 burst;
    u8 pad_0056[2];
    u32 innerColor;
    u32 outerColor;
    f32 width;
    f32 unused64;
    f32 sizeRandomness;
    f32 radius;
    f32 radiusRandomness;
    f32 baseRadius;
    f32 baseRandomness;
    f32 velocity;
    f32 velocityRandomness;
    f32 acceleration;
    u8 reverse;
    u8 pad_0089[3];
} FlashRadialConfig;

typedef char FlashRadialStateSize[(sizeof(FlashRadialState) == 0x10) ? 1 : -1];
typedef char FlashRadialParticleSize[(sizeof(FlashRadialParticle) == 0x1c) ? 1 : -1];
typedef char FlashRadialConfigSize[(sizeof(FlashRadialConfig) == 0x8c) ? 1 : -1];

typedef struct FlashEvolvingRadialParticle {
    s32 age;
    f32 verticalVelocity, angularVelocity, angle;
    f32 firstRadius, secondRadius, baseRadius, radiusStep, width;
    u8 pad_0024[8];
} FlashEvolvingRadialParticle;
typedef struct FlashEvolvingRadialState {
    FlashEvolvingRadialParticle *particles;
    EffGeometryBlock *geometryOwner;
    void *allocation;
    u8 pad_000c[4];
} FlashEvolvingRadialState;
typedef struct FlashEvolvingRadialConfig {
    u8 prefix[0x34];
    u32 lastFrame;
    s32 count;
    u8 unused003c[8]; /* part of a whole-struct copy; no code reads it */
    f32 fadeIn, fadeOut;
    s32 life, births;
    u8 recycle, burst;
    u8 pad_0056[2];
    u32 innerColor, outerColor;
    f32 width, unused64, sizeRandomness;
    f32 radius, radiusRandomness;
    f32 startRadius, startRadiusRandomness, endRadius, endRadiusRandomness;
    f32 angularVelocity, angularRandomness, sharedAcceleration;
    f32 verticalVelocity, verticalRandomness, gravity;
} FlashEvolvingRadialConfig;
typedef char FlashEvolvingRadialParticleSize[(sizeof(FlashEvolvingRadialParticle)==0x2c)?1:-1];
typedef char FlashEvolvingRadialConfigSize[(sizeof(FlashEvolvingRadialConfig)==0x9c)?1:-1];

typedef struct FlashTexturedDirectionalParticle {
    s32 age;
    f32 radialVelocity;
    f32 angle;
    f32 length;
    f32 radialOffset;
    f32 width;
} FlashTexturedDirectionalParticle;

typedef struct FlashTexturedDirectionalState {
    FlashTexturedDirectionalParticle *particles;
    EffGeometryBlock *geometry;
    void *allocation;
    u8 pad_000c[4];
} FlashTexturedDirectionalState;

typedef struct FlashTexturedDirectionalAllocation {
    FlashTexturedDirectionalState state;
    FlashTexturedDirectionalParticle particles[];
} FlashTexturedDirectionalAllocation;

typedef struct FlashCenteredStripParticle {
    s32 age;
    f32 angle;
    f32 angularVelocity;
    f32 length;
    f32 lengthStep;
    f32 radius;
    f32 radiusStep;
    f32 inclination;
    f32 inclinationStep;
    f32 width;
} FlashCenteredStripParticle;

typedef struct FlashCenteredStripState {
    FlashCenteredStripParticle *particles;
    EffGeometryBlock *geometry;
    void *allocation;
    u8 pad_000c[4];
} FlashCenteredStripState;

typedef struct FlashCenteredStripAllocation {
    FlashCenteredStripState state;
    FlashCenteredStripParticle particles[];
} FlashCenteredStripAllocation;

typedef struct FlashBoxParticle {
    s32 age;
    f32 angle;
    f32 angularVelocity;
    f32 length;
    f32 lengthStep;
    f32 radius;
    f32 radiusStep;
    f32 inclination;
    f32 inclinationStep;
    f32 baseWidth;
    f32 tipWidth;
} FlashBoxParticle;

typedef struct FlashBoxState {
    FlashBoxParticle *particles;
    EffGeometryBlock *geometry;
    void *allocation;
    u8 pad_000c[4];
} FlashBoxState;

typedef struct FlashBoxAllocation {
    FlashBoxState header;
    FlashBoxParticle particles[];
} FlashBoxAllocation;

typedef struct FlashAgedBoxParticle {
    s32 age;
    f32 travelVelocity;
    f32 angle;
    f32 length;
    f32 radius;
    f32 radiusStep;
    f32 inclination;
    f32 width;
} FlashAgedBoxParticle;

typedef struct FlashAgedBoxState {
    FlashAgedBoxParticle *particles;
    EffGeometryBlock *geometry;
    void *allocation;
    u8 pad_000c[4];
} FlashAgedBoxState;

typedef struct FlashAgedBoxAllocation {
    FlashAgedBoxState state;
    FlashAgedBoxParticle particles[];
} FlashAgedBoxAllocation;

#endif

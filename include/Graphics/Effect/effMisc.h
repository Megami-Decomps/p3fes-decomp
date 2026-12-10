#ifndef EFFMISC_H
#define EFFMISC_H

#include "Utils.h"
#include "rw/rwcore.h"
#include "effect_vu0_internal.h"

// Not really sure about the name of this file

// 16 bytes
typedef struct EffRandState
{
    u32 x[4]; // 0x00
} EffRandState;

void effMiscQuatMultiplyVU(void);
void effMiscNormalizeVU(void);

void effMiscBuildRotationVU(void);
void effMiscEulerToQuatVU(f32 angleX, f32 angleY, f32 angleZ);
void effMiscMatrixToQuatVU(const EffectVuVector rows[4]);
void effMiscRotateXVU(f32 angle);
void effMiscAxisAngleMatrix(f32 angle, const EffectVuVector* axis, RwMatrix* matrix);
void effMiscAxisAngleVU(f32 angle, const EffectVuVector* axis);
void effMiscRotateYVU(f32 angle);
void effMiscCombineRotationVU(void);
void effMiscDrawScreenColor(const RwRGBA* color, u32 saveAndRestoreRenderState);
u32 effMiscRand(EffRandState* state);
f32 effMiscRandFloat(EffRandState* state);
u32 effMiscRandRange(EffRandState* state, u32 max);
void effMiscRandInit(EffRandState* state, u32 seed);

#endif
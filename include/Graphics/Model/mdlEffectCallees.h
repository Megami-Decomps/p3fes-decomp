#ifndef MDL_EFFECT_CALLEES_H
#define MDL_EFFECT_CALLEES_H

#include "type.h"

/* True prototypes of engine routines mdlEffect.c calls. Where retail call sites in one address range
 * need a different argument conversion than the rest, docs/mdlEffect_tu_boundary_evidence.md lists them. */



struct RpAtomic* func_00491880(void);

u32 FUN_004920a0(u32 handle);

struct RpGeometry* func_00493710(u32 a, u32 triangleCount, u32 format);

struct RpMaterial* func_00494be0(void);

RwFrame* func_004caf10(void);







void RpClumpForAllAtomics(struct RpClump* clump, void *callback, void *data);

#endif

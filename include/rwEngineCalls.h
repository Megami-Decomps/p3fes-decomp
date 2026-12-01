#ifndef RWENGINECALLS_H
#define RWENGINECALLS_H

#include "rw/rwcore.h"

/* RenderWare entry points the game calls that have no retail name yet (the retail asm identifies them: the raster lock/unlock family, frame
 * destroy, the engine video-mode queries). The vendor units under src/rw keep their own raw Ghidra declarations, so this header is not part of
 * rwcore.h: first-party units include it. */
RwRaster* func_004cde00(RwRaster* raster);
RwRaster* func_004cde40(RwRaster* raster);
RwBool func_004cde90(RwRaster* raster);
RwUInt8* func_004cdf30(RwRaster* raster, RwInt32 lockMode);
RwUInt8* func_004ce200(RwRaster* raster, RwUInt8 level, RwInt32 lockMode);
RwBool FUN_004caf80(RwFrame* frame);
RwFrame* func_004cb930(RwFrame* frame);
void func_004d1840(void* object, RwFrame* frame);
RwVideoMode* func_004ca560(RwVideoMode* modeInfo, RwInt32 modeIndex);
RwInt32 func_004ca5b0(void);
RwBool func_004aa3d0(RwReal value);
RwImage* func_004cbf20(RwImage* image);
void func_004aa550(RwCamera* camera);
void* func_004b45b0(void* maestro, struct RwStream* stream);
void FUN_004f1780(RwRaster* raster, RwUInt32 lock);

/* RenderWare matrix routines the first-party code calls (named from the SDK; the retail bodies are in src/rw/rwplcore.c). RwV3dTransformPoints is a thunk
 * through the engine function table that returns pointsOut. */
RwMatrix* RwMatrixRotateOneMinusCosineSine(RwMatrix* matrix, const RwV3d* unitAxis, RwReal oneMinusCosine, RwReal sine, RwOpCombineType combineOp);
RwV3d* RwV3dTransformPoints(RwV3d* pointsOut, const RwV3d* pointsIn, RwInt32 numPoints, const RwMatrix* matrix);

#endif

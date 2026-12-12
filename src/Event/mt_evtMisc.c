#include "rw/rwcore.h"
#include "Kosaka/k_view.h"
#include "Kernel/Kwln/kwln.h"
#include "Kosaka/k_assert.h"
#include "temporary.h"
#include "h_pad.h"
#include "include_asm.h"
#include "Event/mt_evtNode.h"
#include "Event/mt_evtCutin.h"
#include "Event/mt_motionInterp.h"
#include "Event/mt_evtMenu.h"
#include "rw/rwplcore.h"
#include "rw/rwTextureInternal.h"
#include "Scene/mt_scene.h"

#include "Event/mt_evtMiscTwinTypes.h"
#include "Event/mt_miscRandom.h"
#include "Graphics/Model/mdlManager.h"
#include "Script/scrTraceCode.h"
#include "Event/mt_evtMisc.h"
#include "Kosaka/Field/k_sceneDraw.h"
#include "Event/mt_evtMain.h"
#include "Scene/mt_sceneFunc.h"
#include "Event/mt_evtIds.h"
#include "Event/mt_evtMenuIds.h"
#include "Scene/resrcManager.h"

extern void SceneDraw_SetCustomLight(u16 resTypeId, u32 customLight);
extern RwRGBAReal* K_Scene_GetNpcDirLightColor(void);

typedef u8 bool;
#ifndef CONCAT44
#define CONCAT44(hi, lo) ((((u64)(hi)) << 32) | (u32)(lo))
#endif
typedef char *va_list;
#define va_start(ap,last) (ap = ((va_list)__builtin_next_arg(last) - (__builtin_args_info(2) >= 8 ? 0 : (8 - __builtin_args_info(2)) * 8)))
#define va_end(ap) ((void)0)
extern void vsprintf(u8 *text,const char *format,va_list args);
extern u32 FUN_00530da0(float value);
// Draws one formatted menu line: screen position, layer depth, colour and text.
extern void FUN_001050e0(RwV2d position, f32 depth, RwRGBA color, u8 *text);
/* One entry of the weighted-pick table at 0x9589e0: the ticket range
 * [start, end] the random draw falls in, and the entry's weight. */
typedef struct MtEvtWeightEntry {
    u32 start;
    u32 end;
    s32 weight;
} MtEvtWeightEntry;

extern MtEvtWeightEntry sEvtWeightedPickEntries[];




extern EvtChildNode gEvtEaseClipboard; // the child copied by evtEaseClipboardCopy
extern EvtRecordTable gEvtChildTemplateTable[];
extern void FUN_00359380(f32 length,void *mat,int saveAndRestoreRenderState);
extern int mdlFileDecodePcModelId(u16 type,u16 id,u32 *outPcId,int *outVariant);
extern u32 MT_Scene_SetResActive(int res,int enabled);
// Provisional name: it duplicates EvtLightBurst.count; the release uses the global, so it is a last-created count, not a per-burst one; "LightBurst" is itself a provisional (editor-only) name
extern u32 sEvtLightBurstRowCount;
extern u32 gEvtEaseClipboardKind;

f32 evtCommandParamF32(s32 param);
u32 evtCutinGetSequenceValue(EvtEventWork* work, s32 subIndex, u16* outValue);
void evtLightBurstRelease(EvtLightBurst *burst);
  // Residual: this body is the goto structure rewritten as if/else, with the aliases
  // and every field typed. What is left (nd 126) is block order: retail lays the
  // current-child matrix copy and the empty-child fill out in the opposite order to
  // b210's choice for both `search == 0` and the `from == 0 && to == 0` arms.
struct EvtMiscWork;
struct Resrc;
void evtApplyLightSlotToResource(struct EvtMiscWork *work, struct Resrc *resource, struct Resrc *sourceResource);
int mtMiscQueuedSoundNoop();
s32 mdlFileDecodePcModelId(u16 type, u16 id, u32 *outPcId, s32 *outVariant);
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */
extern SceneLightSlot gSceneLightSlots[];


/* measured: evtChildTemplateCopy 95 -> 0 edits when b210 inlines this allocator at both sites. */
#pragma push
#pragma auto_inline on
// FUN_00386AE0
void* evtAllocPooled(s32 size, s32 pool)
{
    void* ptr;

    ptr = RwCalloc(1, size, 0x40000);
    if (ptr == NULL) {
        K_Assert("mt_evtMisc.c", 0x3b);
    }
    evtPoolBytesAdd(pool, size);
    return ptr;
}
#pragma pop


// FUN_00386B70
void evtFreePooled(void* ptr, s32 pool, s32 size)
{
    RwFree(ptr);
    if (pool < EVT_POOL_COUNT && pool >= 0 && pool != EVT_POOL_LIGHT_BLOCK) {
        switch (pool) {
        case EVT_POOL_WORK:
        case EVT_POOL_PM1:
        case EVT_POOL_PM2:
        case EVT_POOL_PM3:
            gEvtAllocationPoolBytes[pool] = 0;
            break;
        default:
            gEvtAllocationPoolBytes[pool] = gEvtAllocationPoolBytes[pool] - size;
            break;
        }
    }
}


// FUN_00386C40
void evtPoolBytesAdd(s32 pool, s32 size)
{
    if (pool < EVT_POOL_COUNT && pool >= 0) {
        switch (pool) {
        case EVT_POOL_WORK:
        case EVT_POOL_PM1:
        case EVT_POOL_PM2:
        case EVT_POOL_PM3:
            gEvtAllocationPoolBytes[pool] = size;
            break;
        default:
            gEvtAllocationPoolBytes[pool] = gEvtAllocationPoolBytes[pool] + size;
            break;
        }
    }
}



#pragma push
#pragma opt_loop_invariants on
// FUN_00386CD0


u32 evtSlotTableIdle(void)
{
  s32 pool;

  for (pool = 0; pool < EVT_POOL_COUNT; pool = pool + 1) {
    if ((pool != EVT_POOL_WORK) && (pool != EVT_POOL_PM1) && (pool != EVT_POOL_PM2) && (pool != EVT_POOL_PM3) && (gEvtAllocationPoolBytes[pool] != 0)) {
      return 0;
    }
  }
  return 1;
}
#pragma pop


// FUN_00386D50
void evtFormatMemoryTotal(EvtEventWork *work)
{
    u32 usedMb;
    int i;
    char text [32];
    for (i = 0; i < 0xd; i = i + 1) {
    }
    if (gRwAllocatedBytes < work->slots.allocBaseline) {
        work->slots.allocBaseline = gRwAllocatedBytes;
    }
    usedMb = FUN_00530da0(((float)(gRwAllocatedBytes - work->slots.allocBaseline) / 1024.0f) / 1024.0f);
    sprintf(text,"TOTAL(%3.2fM)",usedMb);
    return;
}


// FUN_00386e10
u32 evtGetMajorNo(EvtEventWork* work)
{
    return work->slots.load.majorNo;
}


// FUN_00386E20
void evtSetMajorNo(EvtEventWork* work, u32 majorNo)
{
    work->slots.load.majorNo = majorNo;
    gEvtMajorNo = majorNo;
}


// FUN_00386e30
u32 evtGetMinorNo(EvtEventWork* work)
{
    return work->slots.load.minorNo;
}


// FUN_00386E40
void evtSetMinorNo(EvtEventWork* work, u32 minorNo)
{
    work->slots.load.minorNo = minorNo;
    gEvtMinorNo = minorNo;
}


// Provisional name: 'ResourceAxes': which resources list 8 holds; debug draw called every frame from mtMiscUpdateEventDraw3DTask but gated by a debug flag | runev1 run, still open: what the editor feature does is not shown in a still
// FUN_00386E50
void evtDrawResourceAxes(void)
{
  ResrcManager* manager;
  Resrc* res;
  RwMatrix matrix;
  RwV3d position;
  RwV3d rotation;

  manager = MT_Scene_GetResManager();
  if (manager != NULL) {
    RwRenderStateSet(1, 0);
    RwRenderStateSet(7, 2);
    RwRenderStateSet(0xc, 1);
    RwRenderStateSet(10, 3);
    RwRenderStateSet(0xb, 6);
    for (res = manager->resLists[8]; res != NULL; res = res->next) {
      position = res->position;
      rotation = res->rotation;
      matrix = MT_Scene_BuildResMatrix(&position, &rotation);
      FUN_00359380(15.0f,&matrix,1);
    }
  }
  return;
}


/* Draws a flat-coloured 2D rectangle. */
// FUN_00386F70
void evtDrawRect2D(float depth,RwV2d *origin,RwV2d *size,RwRGBA *colorValue)
{
  RwIm2DVertex vertices[6];
  RwRGBA color;
  f32 recipZ;
  f32 z;
  s32 left;
  s32 right;
  s32 top;
  s32 bottom;
  EvtRenderFrame *camera;

  left = (s32)origin->x;
  right = (s32)(origin->x + size->x);
  top = (s32)origin->y;
  bottom = (s32)(origin->y + size->y);
  color = *colorValue;

  camera = (EvtRenderFrame *)kwlnGetMainCamera();
  recipZ = 1.0f / camera->scale;
  z = RwIm2DGetNearScreenZ() - depth;

  vertices[0].u.els.scrVertex.x = (f32)left;
  vertices[0].u.els.scrVertex.y = (f32)top;
  vertices[0].u.els.scrVertex.z = z;
  vertices[0].u.els.color.r = (f32)color.r;
  vertices[0].u.els.color.g = (f32)color.g;
  vertices[0].u.els.color.b = (f32)color.b;
  vertices[0].u.els.color.a = (f32)color.a;
  vertices[0].u.els.recipZ = recipZ;

  vertices[1].u.els.scrVertex.x = (f32)right;
  vertices[1].u.els.scrVertex.y = (f32)top;
  vertices[1].u.els.scrVertex.z = z;
  vertices[1].u.els.color.r = (f32)color.r;
  vertices[1].u.els.color.g = (f32)color.g;
  vertices[1].u.els.color.b = (f32)color.b;
  vertices[1].u.els.color.a = (f32)color.a;
  vertices[1].u.els.recipZ = recipZ;

  vertices[2].u.els.scrVertex.x = (f32)left;
  vertices[2].u.els.scrVertex.y = (f32)bottom;
  vertices[2].u.els.scrVertex.z = z;
  vertices[2].u.els.color.r = (f32)color.r;
  vertices[2].u.els.color.g = (f32)color.g;
  vertices[2].u.els.color.b = (f32)color.b;
  vertices[2].u.els.color.a = (f32)color.a;
  vertices[2].u.els.recipZ = recipZ;

  vertices[3].u.els.scrVertex.x = (f32)left;
  vertices[3].u.els.scrVertex.y = (f32)bottom;
  vertices[3].u.els.scrVertex.z = z;
  vertices[3].u.els.color.r = (f32)color.r;
  vertices[3].u.els.color.g = (f32)color.g;
  vertices[3].u.els.color.b = (f32)color.b;
  vertices[3].u.els.color.a = (f32)color.a;
  vertices[3].u.els.recipZ = recipZ;

  vertices[4].u.els.scrVertex.x = (f32)right;
  vertices[4].u.els.scrVertex.y = (f32)top;
  vertices[4].u.els.scrVertex.z = z;
  vertices[4].u.els.color.r = (f32)color.r;
  vertices[4].u.els.color.g = (f32)color.g;
  vertices[4].u.els.color.b = (f32)color.b;
  vertices[4].u.els.color.a = (f32)color.a;
  vertices[4].u.els.recipZ = recipZ;

  vertices[5].u.els.scrVertex.x = (f32)right;
  vertices[5].u.els.scrVertex.y = (f32)bottom;
  vertices[5].u.els.scrVertex.z = z;
  vertices[5].u.els.color.r = (f32)color.r;
  vertices[5].u.els.color.g = (f32)color.g;
  vertices[5].u.els.color.b = (f32)color.b;
  vertices[5].u.els.color.a = (f32)color.a;
  vertices[5].u.els.recipZ = recipZ;
  RwRenderStateSet(1, 0);
  RwRenderStateSet(7, 2);
  RwRenderStateSet(0xc, 1);
  RwRenderStateSet(6, 1);
  RwRenderStateSet(8, 1);
  RwRenderStateSet(10, 5);
  RwRenderStateSet(0xb, 6);
  RpSkyRenderStateSet(2,(void*)0x44);
  RpSkyRenderStateSet(3,(void*)0x717fb);
  RwIm2DRenderPrimitive(3,vertices,6);
}


/* Draws a textured 2D quad from four corner points and uv pairs. */
// FUN_003877C0
void evtDrawTexturedQuad2D(RwV2d* corners, RwV2d* uv, RwTexture* texture, RwRGBA* colorValue, f32 depth, f32 scale)
{
    RwIm2DVertex vertices[6];
    RwV2d corner[4];
    RwV2d texCoord[4];
    RwRGBA color;
    f32 recipZ;
    f32 z;
    s32 i;
    EvtRenderFrame* camera;

    for (i = 0; i < 4; i++) {
        corner[i] = corners[i];
        texCoord[i] = uv[i];
    }
    color = *colorValue;
    camera = (EvtRenderFrame*)kwlnGetMainCamera();
    recipZ = 1.0f / camera->scale;
    z = RwIm2DGetNearScreenZ() - depth;

    vertices[0].u.els.scrVertex.x = corner[0].x;
    vertices[0].u.els.scrVertex.y = corner[0].y;
    vertices[0].u.els.scrVertex.z = z;
    vertices[0].u.els.color.r = (f32)color.r;
    vertices[0].u.els.color.g = (f32)color.g;
    vertices[0].u.els.color.b = (f32)color.b;
    vertices[0].u.els.color.a = (f32)color.a;
    vertices[0].u.els.u = texCoord[0].x;
    vertices[0].u.els.v = texCoord[0].y;
    vertices[0].u.els.recipZ = recipZ;

    vertices[1].u.els.scrVertex.x = corner[1].x;
    vertices[1].u.els.scrVertex.y = corner[1].y;
    vertices[1].u.els.scrVertex.z = z;
    vertices[1].u.els.color.r = (f32)color.r;
    vertices[1].u.els.color.g = (f32)color.g;
    vertices[1].u.els.color.b = (f32)color.b;
    vertices[1].u.els.color.a = (f32)color.a;
    vertices[1].u.els.u = texCoord[1].x;
    vertices[1].u.els.v = texCoord[1].y;
    vertices[1].u.els.recipZ = recipZ;

    vertices[2].u.els.scrVertex.x = corner[2].x;
    vertices[2].u.els.scrVertex.y = corner[2].y;
    vertices[2].u.els.scrVertex.z = z;
    vertices[2].u.els.color.r = (f32)color.r;
    vertices[2].u.els.color.g = (f32)color.g;
    vertices[2].u.els.color.b = (f32)color.b;
    vertices[2].u.els.color.a = (f32)color.a;
    vertices[2].u.els.u = texCoord[2].x;
    vertices[2].u.els.v = texCoord[2].y;
    vertices[2].u.els.recipZ = recipZ;

    vertices[3].u.els.scrVertex.x = corner[1].x;
    vertices[3].u.els.scrVertex.y = corner[1].y;
    vertices[3].u.els.scrVertex.z = z;
    vertices[3].u.els.color.r = (f32)color.r;
    vertices[3].u.els.color.g = (f32)color.g;
    vertices[3].u.els.color.b = (f32)color.b;
    vertices[3].u.els.color.a = (f32)color.a;
    vertices[3].u.els.u = texCoord[1].x;
    vertices[3].u.els.v = texCoord[1].y;
    vertices[3].u.els.recipZ = recipZ;

    vertices[4].u.els.scrVertex.x = corner[2].x;
    vertices[4].u.els.scrVertex.y = corner[2].y;
    vertices[4].u.els.scrVertex.z = z;
    vertices[4].u.els.color.r = (f32)color.r;
    vertices[4].u.els.color.g = (f32)color.g;
    vertices[4].u.els.color.b = (f32)color.b;
    vertices[4].u.els.color.a = (f32)color.a;
    vertices[4].u.els.u = texCoord[2].x;
    vertices[4].u.els.v = texCoord[2].y;
    vertices[4].u.els.recipZ = recipZ;

    vertices[5].u.els.scrVertex.x = corner[3].x;
    vertices[5].u.els.scrVertex.y = corner[3].y;
    vertices[5].u.els.scrVertex.z = z;
    vertices[5].u.els.color.r = (f32)color.r;
    vertices[5].u.els.color.g = (f32)color.g;
    vertices[5].u.els.color.b = (f32)color.b;
    vertices[5].u.els.color.a = (f32)color.a;
    vertices[5].u.els.u = texCoord[3].x;
    vertices[5].u.els.v = texCoord[3].y;
    vertices[5].u.els.recipZ = recipZ;
    RwRenderStateSet(1, texture->raster);
    RwRenderStateSet(7, 2);
    RwRenderStateSet(0xc, 1);
    RwRenderStateSet(6, 1);
    RwRenderStateSet(8, 1);
    RwRenderStateSet(10, 5);
    RwRenderStateSet(0xb, 6);
    RpSkyRenderStateSet(2, (void*)0x44);
    RpSkyRenderStateSet(3, (void*)0x717fb);
    RwIm2DRenderPrimitive(3, vertices, 6);
}


/* Draws a textured 2D rectangle (rotated about its centre) with a blend mode. */
// FUN_00388000
void evtDrawTexturedRect2D(f32* position, f32* size, f32* uv0, f32* uv1, u32* texture, RwRGBA* colorValue, f32 depth, f32 angle, u32 blendMode)
{
    RwRGBA color;
    RwV3d in0;
    RwV3d in1;
    RwV3d in2;
    RwV3d in3;
    RwV3d out0;
    RwV3d out1;
    RwV3d out2;
    RwV3d out3;
    RwIm2DVertex vertices[6];
    RwMatrix matrix;
    s32 left;
    s32 right;
    s32 top;
    s32 bottom;
    f32 centerX;
    f32 centerY;
    f32 recipZ;
    f32 z;
    EvtRenderFrame* camera;

    left = (s32)position[0];
    right = (s32)(position[0] + size[0]);
    top = (s32)position[1];
    bottom = (s32)(position[1] + size[1]);
    color = *colorValue;
    centerX = position[0] + size[0] / 2.0f;
    centerY = position[1] + size[1] / 2.0f;
    RwMatrixSetIdentity(&matrix);
    RwMatrixRotate(&matrix, &gMtSceneZAxis, angle, rwCOMBINEPRECONCAT);
    in0.x = (f32)left - centerX;
    in0.y = (f32)top - centerY;
    in0.z = 0.0f;
    in1.x = (f32)right - centerX;
    in1.y = in0.y;
    in1.z = 0.0f;
    in2.x = in0.x;
    in2.y = (f32)bottom - centerY;
    in2.z = 0.0f;
    in3.x = in1.x;
    in3.y = in2.y;
    in3.z = 0.0f;
    RwV3dTransformPoint(&out0, &in0, &matrix);
    RwV3dTransformPoint(&out1, &in1, &matrix);
    RwV3dTransformPoint(&out2, &in2, &matrix);
    RwV3dTransformPoint(&out3, &in3, &matrix);
    out0.x += centerX;
    out0.y += centerY;
    out1.x += centerX;
    out1.y += centerY;
    out2.x += centerX;
    out2.y += centerY;
    out3.x += centerX;
    out3.y += centerY;
    camera = (EvtRenderFrame*)kwlnGetMainCamera();
    recipZ = 1.0f / camera->scale;
    z = RwIm2DGetNearScreenZ() - depth;

    vertices[0].u.els.scrVertex.x = out0.x;
    vertices[0].u.els.scrVertex.y = out0.y;
    vertices[0].u.els.scrVertex.z = z;
    vertices[0].u.els.color.r = (f32)color.r;
    vertices[0].u.els.color.g = (f32)color.g;
    vertices[0].u.els.color.b = (f32)color.b;
    vertices[0].u.els.color.a = (f32)color.a;
    vertices[0].u.els.u = uv0[0];
    vertices[0].u.els.v = uv0[1];
    vertices[0].u.els.recipZ = recipZ;

    vertices[1].u.els.scrVertex.x = out1.x;
    vertices[1].u.els.scrVertex.y = out1.y;
    vertices[1].u.els.scrVertex.z = z;
    vertices[1].u.els.color.r = (f32)color.r;
    vertices[1].u.els.color.g = (f32)color.g;
    vertices[1].u.els.color.b = (f32)color.b;
    vertices[1].u.els.color.a = (f32)color.a;
    vertices[1].u.els.u = uv1[0];
    vertices[1].u.els.v = uv0[1];
    vertices[1].u.els.recipZ = recipZ;

    vertices[2].u.els.scrVertex.x = out2.x;
    vertices[2].u.els.scrVertex.y = out2.y;
    vertices[2].u.els.scrVertex.z = z;
    vertices[2].u.els.color.r = (f32)color.r;
    vertices[2].u.els.color.g = (f32)color.g;
    vertices[2].u.els.color.b = (f32)color.b;
    vertices[2].u.els.color.a = (f32)color.a;
    vertices[2].u.els.u = uv0[0];
    vertices[2].u.els.v = uv1[1];
    vertices[2].u.els.recipZ = recipZ;

    vertices[3].u.els.scrVertex.x = out2.x;
    vertices[3].u.els.scrVertex.y = out2.y;
    vertices[3].u.els.scrVertex.z = z;
    vertices[3].u.els.color.r = (f32)color.r;
    vertices[3].u.els.color.g = (f32)color.g;
    vertices[3].u.els.color.b = (f32)color.b;
    vertices[3].u.els.color.a = (f32)color.a;
    vertices[3].u.els.u = uv0[0];
    vertices[3].u.els.v = uv1[1];
    vertices[3].u.els.recipZ = recipZ;

    vertices[4].u.els.scrVertex.x = out1.x;
    vertices[4].u.els.scrVertex.y = out1.y;
    vertices[4].u.els.scrVertex.z = z;
    vertices[4].u.els.color.r = (f32)color.r;
    vertices[4].u.els.color.g = (f32)color.g;
    vertices[4].u.els.color.b = (f32)color.b;
    vertices[4].u.els.color.a = (f32)color.a;
    vertices[4].u.els.u = uv1[0];
    vertices[4].u.els.v = uv0[1];
    vertices[4].u.els.recipZ = recipZ;

    vertices[5].u.els.scrVertex.x = out3.x;
    vertices[5].u.els.scrVertex.y = out3.y;
    vertices[5].u.els.scrVertex.z = z;
    vertices[5].u.els.color.r = (f32)color.r;
    vertices[5].u.els.color.g = (f32)color.g;
    vertices[5].u.els.color.b = (f32)color.b;
    vertices[5].u.els.color.a = (f32)color.a;
    vertices[5].u.els.u = uv1[0];
    vertices[5].u.els.v = uv1[1];
    vertices[5].u.els.recipZ = recipZ;
    RwRenderStateSet(1, *texture);
    RwRenderStateSet(7, 2);
    RwRenderStateSet(0xc, 1);
    RwRenderStateSet(6, 1);
    RwRenderStateSet(8, 1);
    switch (blendMode) {
    case 0:
        RpSkyRenderStateSet(2, (void*)0x44);
        RpSkyRenderStateSet(3, (void*)0x717fb);
        break;
    case 1:
        RpSkyRenderStateSet(2, (void*)0x48);
        RpSkyRenderStateSet(3, (void*)0x71801);
        break;
    }
    RwIm2DRenderPrimitive(3, vertices, 6);
}
/* Draws a 2D line between two points. */
// FUN_00388A40
void evtDrawLine2D(float depth,RwV2d *from,RwV2d *to,RwRGBA *colorValue)
{
  RwIm2DVertex vertices[6];
  RwRGBA color;
  f32 recipZ;
  f32 z;
  s32 left;
  s32 right;
  s32 top;
  s32 bottom;
  EvtRenderFrame *camera;

  left = (s32)from->x;
  right = (s32)to->x;
  top = (s32)from->y;
  bottom = (s32)to->y;
  color = *colorValue;

  camera = (EvtRenderFrame *)kwlnGetMainCamera();
  recipZ = 1.0f / camera->scale;
  z = RwIm2DGetNearScreenZ() - depth;

  vertices[0].u.els.scrVertex.x = (f32)left;
  vertices[0].u.els.scrVertex.y = (f32)top;
  vertices[0].u.els.scrVertex.z = z;
  vertices[0].u.els.color.r = (f32)color.r;
  vertices[0].u.els.color.g = (f32)color.g;
  vertices[0].u.els.color.b = (f32)color.b;
  vertices[0].u.els.color.a = (f32)color.a;
  vertices[0].u.els.recipZ = recipZ;

  vertices[1].u.els.scrVertex.x = (f32)right;
  vertices[1].u.els.scrVertex.y = (f32)bottom;
  vertices[1].u.els.scrVertex.z = z;
  vertices[1].u.els.color.r = (f32)color.r;
  vertices[1].u.els.color.g = (f32)color.g;
  vertices[1].u.els.color.b = (f32)color.b;
  vertices[1].u.els.color.a = (f32)color.a;
  vertices[1].u.els.recipZ = recipZ;
  RwRenderStateSet(1, 0);
  RwRenderStateSet(7, 2);
  RwRenderStateSet(0xc, 1);
  RwRenderStateSet(10, 3);
  RwRenderStateSet(0xb, 6);
  RpSkyRenderStateSet(2,(void*)0x44);
  RpSkyRenderStateSet(3,(void*)0x717fb);
  RwIm2DRenderPrimitive(1,vertices,2);
}


/* measured: evtPickWeightedIndex nd 125 -> 0 with loop invariants and lifetime optimization. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Weighted random pick of one of `count` entries (weights as percentages of 100). */
// FUN_00388DF0
s32 evtPickWeightedIndex(s32 count, const s32* weights)
{
    MtEvtWeightEntry* entries;
    s32 total;
    s32 fallback;
    s32 greatestWeight;
    u32 draw;
    s32 index;

    total = 0;
    fallback = 0;
    greatestWeight = 0;
    if (count > 10)
    {
        K_Assert("mt_evtMisc.c", 0x42d);
    }
    entries = sEvtWeightedPickEntries;
    memset(entries, 0, count * sizeof(*entries));
    for (index = 0; index < count; ++index)
    {
        s32 weight = weights[index];
        if (weight == 0)
        {
            MtEvtWeightEntry* entry = &entries[index];
            entry->start = -1;
            entry->end = -1;
            entry->weight = -1;
        }
        else
        {
            MtEvtWeightEntry* entry = &entries[index];
            entry->start = total;
            total += weight;
            entry->end = total - 1;
            entry->weight = weight;
        }
    }
    draw = mtMiscRandomRange(100);
    printf("random value=%d\n", draw);
    for (index = 0; index < count; ++index)
    {
        const MtEvtWeightEntry* entry = &entries[index];
        if (entry->start != (u32)-1 && entry->start <= draw && entry->end >= draw)
        {
            return index;
        }
    }
    for (index = 0; index < count; ++index)
    {
        s32 weight = entries[index].weight;
        if (weight != -1 && greatestWeight < weight)
        {
            greatestWeight = weight;
            fallback = index;
        }
    }
    return fallback;
}
#pragma pop


/* Frees the editor's backup copies of the scene resources. */
// FUN_00388FF0
void evtResourceBackupFree(EvtEventWork* work)
{
    s32 index;
    s32 count;
    u32 size;
    void* entry;

    if (work->slots.arrayData == NULL) {
        work->slots.arrayCount = 0;
        return;
    }
    count = work->slots.arrayCount;
    for (index = 0; index < count; ++index) {
        void** entries = work->slots.arrayData;
        if (entries[index] == NULL) {
            continue;
        }
        /* Retail checks both the occupied slot and the pointer passed to the free. */
        entry = entries[index];
        if (entry != NULL) {
            RwFree(entry);
            entries = work->slots.arrayData;
            entries[index] = NULL;
        }
    }
    size = work->slots.arrayCount * sizeof(*work->slots.arrayData);
    RwFree(work->slots.arrayData);
    gEvtAllocationPoolBytes[EVT_POOL_MISC] -= size;
    work->slots.arrayData = NULL;
    work->slots.arrayCount = 0;
}

#define EVT_SAVE_RES(TYPE) \
    do { \
        saved = RwCalloc(1, sizeof(TYPE), 0x40000); \
        if (saved == NULL) { \
            K_Assert("mt_evtMisc.c", 0x3b); \
        } \
        evtPoolBytesAdd(EVT_POOL_MISC, sizeof(TYPE)); \
        *(TYPE*)saved = *(TYPE*)res; \
    } while (0)

/* Editor: saves a copy of every scene resource record so the event can be edited and restored. */
// FUN_003890E0
void evtResourceBackupSave(EvtEventWork* work)
{
    Resrc* scan;
    s32 supported;
    s32 size;
    Resrc* saved;
    s32 kind;
    Resrc* res;
    s32 type;
    s32 total;
    s32 index;
    void** entries;

    total = 0;
    index = 0;
    evtResourceBackupFree(work);
    for (type = 1; type < RESRC_TYPE_MAX; type++) {
        scan = MT_Scene_GetResListHead(type);
        if (scan != NULL) {
            kind = RESRC_GET_TYPE(scan->resTypeId);
            switch (kind) {
            case RESRC_TYPE_MODELCHAR:
            case RESRC_TYPE_MODELNPC:
            case RESRC_TYPE_LIGHTNPC:
            case 6:
            case RESRC_TYPE_CAMERA:
            case RESRC_TYPE_FLD:
                supported = 1;
                break;
            default:
                supported = 0;
                break;
            }
            if (supported != 0) {
                while (scan != NULL) {
                    total++;
                    scan = scan->next;
                }
            }
        }
    }
    if (total != 0) {
        work->slots.arrayCount = total;
        size = total * sizeof(void*);
        entries = RwCalloc(1, size, 0x40000);
        if (entries == NULL) {
            K_Assert("mt_evtMisc.c", 0x3b);
        }
        evtPoolBytesAdd(EVT_POOL_MISC, size);
        work->slots.arrayData = entries;
        for (type = 1; type < RESRC_TYPE_MAX; type++) {
            res = MT_Scene_GetResListHead(type);
            if (res != NULL) {
                kind = RESRC_GET_TYPE(res->resTypeId);
                switch (kind) {
                case RESRC_TYPE_MODELCHAR:
                case RESRC_TYPE_MODELNPC:
                case RESRC_TYPE_LIGHTNPC:
                case 6:
                case RESRC_TYPE_CAMERA:
                case RESRC_TYPE_FLD:
                    supported = 1;
                    break;
                default:
                    supported = 0;
                    break;
                }
                if (supported != 0) {
                    while (res != NULL) {
                        saved = NULL;
                        switch (RESRC_GET_TYPE(res->resTypeId)) {
                        case RESRC_TYPE_MODELCHAR:
                            EVT_SAVE_RES(ResrcModelChar);
                            break;
                        case RESRC_TYPE_MODELNPC:
                            EVT_SAVE_RES(ResrcModelNpc);
                            break;
                        case RESRC_TYPE_LIGHTNPC:
                            EVT_SAVE_RES(ResrcLightNpc);
                            break;
                        case RESRC_TYPE_06:
                            EVT_SAVE_RES(ResrcEffect);
                            break;
                        case RESRC_TYPE_CAMERA:
                            EVT_SAVE_RES(ResrcType07);
                            break;
                        case RESRC_TYPE_08:
                            EVT_SAVE_RES(Resrc);
                            break;
                        case RESRC_TYPE_09:
                            EVT_SAVE_RES(ResrcEffect);
                            break;
                        case RESRC_TYPE_MODELFLD:
                            EVT_SAVE_RES(ResrcModelFld);
                            break;
                        case RESRC_TYPE_FLD:
                            EVT_SAVE_RES(ResrcFld);
                            break;
                        }
                        work->slots.arrayData[index] = saved;
                        res = res->next;
                        index++;
                    }
                }
            }
        }
    }
}


/* Editor: restores the saved scene resource records. */
// FUN_003897F0
void evtResourceBackupRestore(EvtEventWork* work)
{
    s32 count;
    s32 index;
    Resrc* saved;
    Resrc* live;
    void** entries;

    count = work->slots.arrayCount;
    printf("resrc data restore=%d\n", count);
    for (index = 0; index < count; index++) {
        entries = work->slots.arrayData;
        if (entries[index] == NULL) {
            continue;
        }
        saved = entries[index];
        live = MT_Scene_GetRes(saved->resTypeId);
        if (saved == NULL || live == NULL) {
            continue;
        }
        switch (RESRC_GET_TYPE(saved->resTypeId)) {
        case RESRC_TYPE_MODELCHAR:
            *(ResrcModelChar*)live = *(ResrcModelChar*)saved;
            break;
        case RESRC_TYPE_MODELNPC:
            *(ResrcModelNpc*)live = *(ResrcModelNpc*)saved;
            printf("resBackup npc %f %f %f   %f %f %f \n", saved->position.x, saved->position.y, saved->position.z,
                   live->position.x, live->position.y, live->position.z);
            break;
        case RESRC_TYPE_LIGHTNPC:
            *(ResrcLightNpc*)live = *(ResrcLightNpc*)saved;
            break;
        case RESRC_TYPE_06:
            *(ResrcEffect*)live = *(ResrcEffect*)saved;
            break;
        case RESRC_TYPE_CAMERA:
            *(ResrcType07*)live = *(ResrcType07*)saved;
            break;
        case RESRC_TYPE_08:
            *live = *saved;
            break;
        case RESRC_TYPE_09:
            *(ResrcEffect*)live = *(ResrcEffect*)saved;
            break;
        case RESRC_TYPE_MODELFLD:
            *(ResrcModelFld*)live = *(ResrcModelFld*)saved;
            break;
        case RESRC_TYPE_FLD:
            *(ResrcFld*)live = *(ResrcFld*)saved;
            break;
        default:
            continue;
        }
        MT_Scene_ApplyResTransform(live, &live->position, &live->rotation, NULL);
    }
}


/* measured: evtChildTemplateCopy needs both passes: 33 edits without opt_lifetimes (allocator register reuse),
 * 1 without opt_loop_invariants (base-first addu in the second indexed write). */
#pragma push
#pragma opt_lifetimes on
#pragma opt_loop_invariants on
/* Editor: copies a UNIT node's children into the paste buffer. */
// Provisional name: 'ChildTemplateCopy': the table gEvtChildTemplateTable is the paste buffer (applied name); purpose read from code
// FUN_00389B50
void evtChildTemplateCopy(EvtNode* node)
{
    s32 index;
    EvtChildNode* records;
    s32 count;
    EvtChildNode* child;

    count = 0;
    switch (node->kind) {
    case EVT_NODE_KIND_UNIT:
    case EVT_NODE_KIND_PACK_UNIT:
        break;
    default:
        return;
    }
    for (child = node->childHead; child != NULL; child = child->next) {
        count++;
    }
    if (count != 0) {
        if (gEvtChildTemplateTable[0].entries != NULL) {
            evtChildTemplateFree();
        }
        records = evtAllocPooled(count * sizeof(*records), EVT_POOL_SCENE);
        gEvtChildTemplateTable[0].entries = records;
        gEvtChildTemplateTable[0].count = count;
        gEvtChildTemplateTable[0].kind = node->kind;
        index = 0;
        for (child = node->childHead; child != NULL; child = child->next, index++) {
            records[index] = *child;
            if (child->ownedPath != NULL) {
                records[index].ownedPath = evtAllocPooled(sizeof(EvtBezierPath), EVT_POOL_PATH);
                *records[index].ownedPath = *child->ownedPath;
            }
        }
    }
}
#pragma pop


/* Editor: pastes the buffered UNIT children into a node. */
// Provisional name: 'ChildTemplatePaste': paste of the buffered UNIT children
// FUN_00389D80
void evtChildTemplatePaste(EvtEventWork* work, EvtNode* node)
{
    s32 count;
    s32 index;
    EvtChildNode* child;
    EvtChildNode* template;
    EvtChildNode* records;
    EvtChildNode saved;
    EvtBezierPath** owned;

    switch (node->kind) {
    case EVT_NODE_KIND_UNIT:
    case EVT_NODE_KIND_PACK_UNIT:
        count = gEvtChildTemplateTable[0].count;
        records = gEvtChildTemplateTable[0].entries;
        if (count != 0) {
            for (index = 0; index < count; index++) {
                template = &records[index];
                child = evtNodeCreateChild(node, template->start, work);
                saved = *child;
                *child = *template;
                if (node->kind == EVT_NODE_KIND_PACK_UNIT) {
                    child->payload.op.word20 = saved.payload.op.word20;
                } else {
                    child->payload.op.word20 = 0;
                }
                child->ownedPath = saved.ownedPath;
                owned = &template->ownedPath;
                if (*owned != NULL) {
                    evtChildEnsurePathBlock(child);
                    *child->ownedPath = **owned;
                }
                child->next = saved.next;
                child->prev = saved.prev;
            }
        }
        break;
    }
}


/* Editor: frees the paste buffer of UNIT children. */
// Provisional name: 'ChildTemplateFree': frees the paste buffer entries
// FUN_00389F40
void evtChildTemplateFree(void)
{
  EvtChildNode* records;
  s32 count;
  s32 i;
  s32 pool;

  count = gEvtChildTemplateTable[0].count;
  records = gEvtChildTemplateTable[0].entries;
  if (count != 0) {
    for (i = 0; i < count; i++) {
      EvtBezierPath** ownedBlock = &records[i].ownedPath;
      if (*ownedBlock != 0) {
        RwFree(*ownedBlock);
        *ownedBlock = 0;
      }
    }
    RwFree(gEvtChildTemplateTable[0].entries);
    pool = count * (s32)sizeof(*records);
    if (pool < 13 && pool >= 0 && pool != EVT_POOL_LIGHT_BLOCK) {
      switch (pool) {
      case 0:
      case EVT_POOL_PM1:
      case EVT_POOL_PM2:
      case EVT_POOL_PM3:
        gEvtAllocationPoolBytes[pool] = 0;
        break;
      default:
        gEvtAllocationPoolBytes[pool] = gEvtAllocationPoolBytes[pool] - 1;
        break;
      }
    }
    gEvtChildTemplateTable[0].entries = 0;
    gEvtChildTemplateTable[0].count = 0;
  }
  return;
}


// Provisional name: 'GetCameraMode': unk_65c is 0/1 selecting which of the two camera resources (0x1e58 / 0x1e59) is active; the field is unnamed | runev1 run, still open: what the editor feature does is not shown in a still
// FUN_0038a0b0
u32 evtGetCameraMode(EvtEventWork* work)
{
    return work->cameraMode;
}


// FUN_0038A0C0
void evtSetCameraMode(EvtEventWork* work, s32 mode)
{
    if (mode < 2) {
        switch (mode) {
        case EVT_CAMERA_MODE_PRIMARY:
            MT_Scene_SetActiveCameraRes(EVT_CAMERA_RES_PRIMARY);
            break;
        case EVT_CAMERA_MODE_SECONDARY:
            MT_Scene_SetActiveCameraRes(EVT_CAMERA_RES_SECONDARY);
            break;
        }
        work->cameraMode = mode;
    }
}


// Provisional name: 'EaseClipboardCopy': gEvtEaseClipboard holds one child copied with its node kind; purpose read from the matching paste
// FUN_0038A140
void evtEaseClipboardCopy(u32 kind, const EvtChildNode* child)
{
    gEvtEaseClipboardKind = kind;
    gEvtEaseClipboard = *child;
}


/* The paste half of the easing clipboard: copies the clipboard back into the child when it was taken from a node of the same kind, and only for
 * kind 0x21 (a one-case switch, retail's `beq; nop; b`). The four bound loads stay in the loop behind their own hoisted `lui`s because the clipboard
 * is one object read through a struct copy of the bounds and a union word copy of the values.
 * measured: evtEaseClipboardPaste nd 28 -> 0 with the word type the kind-tagged float/word union (4 -> 0: the element copy of an aggregate forms both addresses before the load) and opt_loop_invariants on. */
#pragma push
#pragma opt_loop_invariants on
// Provisional name: 'EaseClipboardPaste': pastes the clipboard child only when the node kind matches (kind 0x21 copies unk_02, the ease payload and the area)
// FUN_0038A180
void evtEaseClipboardPaste(s32 kind, EvtChildNode* child)
{
    s32 i;

    if (gEvtEaseClipboardKind == kind) {
        switch (gEvtEaseClipboardKind) {
        case 0x21:
            child->duration = gEvtEaseClipboard.duration;
            for (i = 0; i < 10; i++) {
                child->payload.ease[i] = gEvtEaseClipboard.payload.ease[i];
                child->area = gEvtEaseClipboard.area;
            }
            break;
        }
    }
}
#pragma pop


// FUN_0038A220
float evtMenuLayerDepth(int layer)
{
    return 100.0f - (float)layer * 10.0f;
}


/* Queue an editor line at pixel coordinates (x, y) with the given depth. The formatted text must fit 256 bytes
 * including NUL and be safe as a second format string with no arguments. Avoid styles 2 and 3: they leave the
 * color unset. */
// FUN_0038A260
void evtMenuDrawText(s32 x,s32 y,f32 depth,s32 style,const char *format,...)
{
  va_list args;
  u8 text[256];
  RwRGBA color;
  RwV2d position;

  va_start(args,format);
  vsprintf(text,format,args);

  switch (style) {
  case 0:
    color.b = 0xe6;
    color.g = 0xe6;
    color.r = 0xe6;
    color.a = 0xff;
    break;
  case 1:
    color.g = 0x80;
    color.r = 0x80;
    color.b = 0xff;
    color.a = 0xff;
    break;
  case 2:
  case 3:
    break;
  case 4:
    color.g = 0x80;
    color.r = 0x80;
    color.b = 0xff;
    color.a = 0xff;
    break;
  case 5:
    color.g = 0x80;
    color.r = 0x80;
    color.b = 0xff;
    color.a = 0xff;
    break;
  case 6:
    color.r = 0xf0;
    color.g = 0xf0;
    color.b = 0x64;
    color.a = 0xff;
    break;
  case 0xe:
    color.r = 0x80;
    color.g = 0xc8;
    color.b = 0xc8;
    color.a = 0xff;
    break;
  default:
    color.b = 0x80;
    color.g = 0x80;
    color.r = 0x80;
    color.a = 0xff;
    break;
  }

  position.x = (f32)x;
  position.y = (f32)y;
  FUN_001050e0(position,depth,color,text);
}


// FUN_0038A480
int evtClampAdd(int value,int delta,int minimum,int maximum)
{
    value = value + delta;
    if (value < minimum) {
        value = minimum;
    }
    if (!(value < maximum)) {
        value = maximum;
    }
    return value;
}


/* Decodes a MESSAGE child: the message record index (plus an optional cut-in sequence offset) and its kind. */
// FUN_0038A4B0
u32 evtMessageChildGetValue(EvtEventWork* work, const EvtChildNode* child, u32* outValue, u32* outKind)
{
  const EvtCustomRecord* record = (const EvtCustomRecord*)child;
  u16 resolved;
  s32 type;

  *outValue = (int)record->packed & 0xfff;
  *outKind = (int)record->packed >> 0xc & 0xf;
  type = record->selector;

  switch (type) {
  case 1:
  case EVT_MESSAGE_SOURCE_REF1:
  case EVT_MESSAGE_SOURCE_REF2:
  case EVT_MESSAGE_SOURCE_REF3:
  case EVT_MESSAGE_SOURCE_REF4:
    resolved = 0;
    if (evtCutinGetSequenceValue(work, record->selector - 1, &resolved) == 1) {
      if (resolved == 0xffff) {
        return 0;
      }
      *outValue = *outValue + (u32)resolved;
    }
    else {
      return 0;
    }
    break;

  case EVT_MESSAGE_SOURCE_JOUTYUU:
    return 0;

  default:
    break;
  }

  return 1;
}


// Provisional name: 'CameraSnapshotSave': resource 0x1e59 as the working camera is read from evtSetCameraMode
// FUN_0038A590
void evtCameraSnapshotSave(EvtEventWork* work, s32 slot)
{
    ResrcType07* source = (ResrcType07*)MT_Scene_GetRes(EVT_CAMERA_RES_SECONDARY);
    if (slot < 3 && source != NULL) {
        work->sceneSnapshots[slot] = *source;
    }
}


// FUN_0038A620
void evtRestoreDebugCameraSnapshot(EvtEventWork* work, s32 slot)
{
    ResrcType07* destination = (ResrcType07*)MT_Scene_GetRes(EVT_CAMERA_RES_SECONDARY);
    if (slot < 3 && destination != NULL && slot == 2) {
        *destination = work->sceneSnapshots[slot];
    }
}


// FUN_0038A6C0
void evtCameraEnterEditor(EvtEventWork* work)
{
    ResrcType07* res;

    res = (ResrcType07*)MT_Scene_GetRes(EVT_CAMERA_RES_SECONDARY);
    if (res != NULL) {
        work->sceneSnapshot = *res;
    }
    work->resourceSel = work->cameraMode;
}


// Provisional name: run (forced editor): 2 calls in the LOAD PROJ session (menu work, 1 ...) -> 0 then -> 1 and one at the first menu update, made when the menu selection changes; the function sets the active camera resource from resourceSel (0 -> 0x1e58, 1 -> 0x1e59) and cameraMode, but no shot shows the view changing
// FUN_0038A730
void evtCameraApplySelection(EvtEventWork* work)
{
    s32 mode;

    MT_Scene_GetRes(EVT_CAMERA_RES_SECONDARY);
    mode = work->resourceSel;
    if (mode < 2) {
        switch (mode) {
        case EVT_CAMERA_MODE_PRIMARY:
            MT_Scene_SetActiveCameraRes(EVT_CAMERA_RES_PRIMARY);
            break;
        case EVT_CAMERA_MODE_SECONDARY:
            MT_Scene_SetActiveCameraRes(EVT_CAMERA_RES_SECONDARY);
            break;
        }
        work->cameraMode = mode;
    }
}
/* opt_lifetimes on: evtGetCameraFlatAxes nd12 -> nd0, object 320/320; measured W319. */
 #pragma push
 #pragma opt_lifetimes on
// Provisional name: 'CameraFlatAxes' (which axes); never ran
// FUN_0038A7C0
void evtGetCameraFlatAxes(RwV3d* atOut, RwV3d* rightOut)
{
    RwCamera* camera;
    RwMatrix* ltm;
    RwV3d input;

    camera = kwlnGetMainCamera();
    {
        RwV3d atNormal = {0.0f, 0.0f, 0.0f};
        RwV3d rightNormal = {0.0f, 0.0f, 0.0f};

        if (camera != NULL && camera->object.object.parent != NULL) {
            ltm = RwFrameGetLTM(camera->object.object.parent);
            input = ltm->at;
            input.y = 0;
            RwV3dNormalize(&atNormal, &input);
            input = ltm->right;
            input.y = 0;
            RwV3dNormalize(&rightNormal, &input);
            *atOut = atNormal;
            *rightOut = rightNormal;
        }
    }
}
#pragma opt_lifetimes reset
#pragma pop


// FUN_0038A900
f32 evtCommandParamF32(s32 param) {
    return (f32)param + 2.0f;
}


/* Declared with its resource result: retail never writes $v0 here, the caller's argument register comes back (evtLightBurstCreate reads ->next from it). */
/* Editor light preview: saves one resource's light colours and block into a row. */
// Provisional name: 'LightBurstSaveRow' (what a light burst row is); never ran
// FUN_0038A920
ResrcMenuPayload* evtLightBurstSaveRow(EvtMenuRow* rows, ResrcMenuPayload* resource, s32 index)
{
  s32 kind;
  u16 idKind;
  f32 r;
  f32 g;
  f32 b;
  f32 a;

  idKind = resource->base.resTypeId;
  kind = (s32)(idKind & 0xffc00) >> 10;
  if (kind == 3) {
    rows += index;
    rows->idKind = idKind;
    r = resource->payload.ambient.colour.r;
    g = resource->payload.ambient.colour.g;
    b = resource->payload.ambient.colour.b;
    a = resource->payload.ambient.colour.a;
    rows->values[0] = r;
    rows->values[1] = g;
    rows->values[2] = b;
    rows->values[3] = a;
    r = resource->payload.ambient.extra.r;
    g = resource->payload.ambient.extra.g;
    b = resource->payload.ambient.extra.b;
    a = resource->payload.ambient.extra.a;
    rows->values[4] = r;
    rows->values[5] = g;
    rows->values[6] = b;
    rows->values[7] = a;
    rows->block = resource->payload.ambient.block;
  }
  else if (kind == 1) {
    rows += index;
    rows->idKind = idKind;
    r = resource->payload.ambient.colour.r;
    g = resource->payload.ambient.colour.g;
    b = resource->payload.ambient.colour.b;
    a = resource->payload.ambient.colour.a;
    rows->values[0] = r;
    rows->values[1] = g;
    rows->values[2] = b;
    rows->values[3] = a;
    r = resource->payload.ambient.extra.r;
    g = resource->payload.ambient.extra.g;
    b = resource->payload.ambient.extra.b;
    a = resource->payload.ambient.extra.a;
    rows->values[4] = r;
    rows->values[5] = g;
    rows->values[6] = b;
    rows->values[7] = a;
    rows->block = resource->payload.ambient.block;
  }
  else if (kind == 0xc) {
    rows += index;
    rows->idKind = idKind;
    r = resource->payload.effect.colour.r;
    g = resource->payload.effect.colour.g;
    b = resource->payload.effect.colour.b;
    a = resource->payload.effect.colour.a;
    rows->values[0] = r;
    rows->values[1] = g;
    rows->values[2] = b;
    rows->values[3] = a;
    r = resource->payload.effect.extra.r;
    g = resource->payload.effect.extra.g;
    b = resource->payload.effect.extra.b;
    a = resource->payload.effect.extra.a;
    rows->values[4] = r;
    rows->values[5] = g;
    rows->values[6] = b;
    rows->values[7] = a;
    rows->block = resource->payload.effect.block;
  }
}


#pragma push
/* measured: evtLightBurstCreate nd ~120 -> 0 with opt_propagation off (the 0 + x of the three-list total is kept, the burst fields are copied through locals). */
#pragma opt_propagation off
/* Editor: snapshots the lighting of a group of scene resources (the 'light burst' the SLIGHT page previews). */
// Provisional name: 'LightBurstCreate' (light burst = the effect type); never ran
// FUN_0038AB00
EvtLightBurst* evtLightBurstCreate(s32 mode, u16 resId)
{
    Resrc* res;
    s32 total = 0;
    EvtLightBurst* burst;
    s32 bytes;
    u32* source;
    s32 index = 0;
    RwRGBAReal* color;
    f32 r;
    f32 g;
    EvtMenuRow* rows;
    u32 firstWord;
    u32* destination;
    RwMatrix* matrix;
    f32 b;
    u32 secondWord;
    s32 pairs;
    s32 size;
    f32 a;

    if (mode == 0) {
        return NULL;
    } else if (mode == 1) {
        total = total + MT_Scene_GetTotalResInList(RESRC_TYPE_MODELNPC) + MT_Scene_GetTotalResInList(RESRC_TYPE_MODELCHAR);
        total = total + MT_Scene_GetTotalResInList(RESRC_TYPE_FLD);
    } else if (mode == 2) {
        total = total + MT_Scene_GetTotalResInList(RESRC_TYPE_MODELNPC) + MT_Scene_GetTotalResInList(RESRC_TYPE_MODELCHAR);
    } else if (mode == 3) {
        total = 1;
    } else {
        sEvtLightBurstRowCount = 0;
        return NULL;
    }
    sEvtLightBurstRowCount = total;
    if (total == 0) {
        return NULL;
    }
    size = total * sizeof(EvtMenuRow);
    rows = RwCalloc(1, size, 0x40000);
    if (rows == NULL) {
        K_Assert("mt_evtMisc.c", 0x3b);
    }
    bytes = total * (s32)sizeof(EvtMenuRow);
    evtPoolBytesAdd(EVT_POOL_MISC, size);
    memset(rows, 0, bytes);
    if (mode == 1) {
        for (res = MT_Scene_GetResListHead(RESRC_TYPE_MODELNPC); res != NULL;) {
            res = evtLightBurstSaveRow(rows, (ResrcMenuPayload*)res, index)->base.next;
            index++;
        }
        for (res = MT_Scene_GetResListHead(RESRC_TYPE_MODELCHAR); res != NULL;) {
            res = evtLightBurstSaveRow(rows, (ResrcMenuPayload*)res, index)->base.next;
            index++;
        }
        for (res = MT_Scene_GetResListHead(RESRC_TYPE_FLD); res != NULL;) {
            res = evtLightBurstSaveRow(rows, (ResrcMenuPayload*)res, index)->base.next;
            index++;
        }
    } else if (mode == 2) {
        for (res = MT_Scene_GetResListHead(RESRC_TYPE_MODELNPC); res != NULL;) {
            res = evtLightBurstSaveRow(rows, (ResrcMenuPayload*)res, index)->base.next;
            index++;
        }
        for (res = MT_Scene_GetResListHead(RESRC_TYPE_MODELCHAR); res != NULL;) {
            res = evtLightBurstSaveRow(rows, (ResrcMenuPayload*)res, index)->base.next;
            index++;
        }
    } else if (mode == 3) {
        res = MT_Scene_GetRes(resId);
        if (res != NULL) {
            evtLightBurstSaveRow(rows, (ResrcMenuPayload*)res, 0);
        } else {
            size = sEvtLightBurstRowCount * sizeof(EvtMenuRow);
            RwFree(rows);
            gEvtAllocationPoolBytes[EVT_POOL_MISC] = gEvtAllocationPoolBytes[EVT_POOL_MISC] - size;
            return NULL;
        }
    }
    burst = RwCalloc(1, sizeof(EvtLightBurst), 0x40000);
    if (burst == NULL) {
        K_Assert("mt_evtMisc.c", 0x3b);
    }
    evtPoolBytesAdd(EVT_POOL_MISC, sizeof(EvtLightBurst));
    burst->count = total;
    burst->value = mode;
    burst->entries = rows;
    color = K_Scene_GetNpcAmbLightColor();
    matrix = K_Scene_GetNpcDirLightMat();
    if (color != NULL) {
        r = color->r;
        g = color->g;
        b = color->b;
        a = color->a;
        burst->color0[0] = r;
        burst->color0[1] = g;
        burst->color0[2] = b;
        burst->color0[3] = a;
    }
    color = K_Scene_GetNpcDirLightColor();
    if (color != NULL) {
        r = color->r;
        g = color->g;
        b = color->b;
        a = color->a;
        burst->color1[0] = r;
        burst->color1[1] = g;
        burst->color1[2] = b;
        burst->color1[3] = a;
    }
    if (matrix != NULL) {
        source = (u32*)matrix;
        destination = burst->table;
        pairs = 8;
        do {
            firstWord = source[0];
            secondWord = source[1];
            source = source + 2;
            pairs = pairs - 1;
            destination[0] = firstWord;
            destination[1] = secondWord;
            destination = destination + 2;
        } while (0 < pairs);
    }
    return burst;
}
#pragma pop


/* Editor light preview: restores one saved resource's lighting. */
// Provisional name: 'LightBurstRestoreRow'; never ran
// FUN_0038AF70
void evtLightBurstRestoreRow(EvtMenuRow* row)
{
  ResrcMenuPayload* res;
  s32 kind;
  f32 r;
  f32 g;
  f32 b;
  f32 a;

  res = (ResrcMenuPayload*)MT_Scene_GetRes(row->idKind);
  kind = (s32)(row->idKind & 0xffc00) >> 10;
  if (kind == 3) {
    r = row->values[0];
    g = row->values[1];
    b = row->values[2];
    a = row->values[3];
    res->payload.ambient.colour.r = r;
    res->payload.ambient.colour.g = g;
    res->payload.ambient.colour.b = b;
    res->payload.ambient.colour.a = a;
    r = row->values[4];
    g = row->values[5];
    b = row->values[6];
    a = row->values[7];
    res->payload.ambient.extra.r = r;
    res->payload.ambient.extra.g = g;
    res->payload.ambient.extra.b = b;
    res->payload.ambient.extra.a = a;
    res->payload.ambient.block = row->block;
  }
  else if (kind == 1) {
    r = row->values[0];
    g = row->values[1];
    b = row->values[2];
    a = row->values[3];
    res->payload.ambient.colour.r = r;
    res->payload.ambient.colour.g = g;
    res->payload.ambient.colour.b = b;
    res->payload.ambient.colour.a = a;
    r = row->values[4];
    g = row->values[5];
    b = row->values[6];
    a = row->values[7];
    res->payload.ambient.extra.r = r;
    res->payload.ambient.extra.g = g;
    res->payload.ambient.extra.b = b;
    res->payload.ambient.extra.a = a;
    res->payload.ambient.block = row->block;
  }
  else if (kind == 0xc) {
    r = row->values[0];
    g = row->values[1];
    b = row->values[2];
    a = row->values[3];
    res->payload.effect.colour.r = r;
    res->payload.effect.colour.g = g;
    res->payload.effect.colour.b = b;
    res->payload.effect.colour.a = a;
    r = row->values[4];
    g = row->values[5];
    b = row->values[6];
    a = row->values[7];
    res->payload.effect.extra.r = r;
    res->payload.effect.extra.g = g;
    res->payload.effect.extra.b = b;
    res->payload.effect.extra.a = a;
    res->payload.effect.block = row->block;
  }
  return;
}


/* Editor light preview: restores the lighting of the saved resources and frees the burst. */
// Provisional name: 'LightBurstRelease'; never ran
// FUN_0038B140
void evtLightBurstRelease(EvtLightBurst *burst)
{
  s32 i;
  f32 *first;
  f32 *second;
  u32 *table;
  u32 *source;
  u32 firstWord;
  u32 secondWord;
  f32 color0;
  f32 color1;
  f32 color2;
  f32 color3;
  s32 pairs;
  s32 size;

  if (burst != 0) {
    for (i = 0; i < burst->count; i++) {
      evtLightBurstRestoreRow(&burst->entries[i]);
    }
    first = (f32 *)K_Scene_GetNpcAmbLightColor();
    second = (f32 *)K_Scene_GetNpcAmbLightColor();
    table = (u32 *)K_Scene_GetNpcDirLightMat();
    if (first != 0) {
      color0 = burst->color0[0];
      color1 = burst->color0[1];
      color2 = burst->color0[2];
      color3 = burst->color0[3];
      first[0] = color0;
      first[1] = color1;
      first[2] = color2;
      first[3] = color3;
    }
    if (second != 0) {
      color0 = burst->color1[0];
      color1 = burst->color1[1];
      color2 = burst->color1[2];
      color3 = burst->color1[3];
      second[0] = color0;
      second[1] = color1;
      second[2] = color2;
      second[3] = color3;
    }
    if (table != 0) {
      source = burst->table;
      pairs = 8;
      do {
        firstWord = source[0];
        secondWord = source[1];
        source = source + 2;
        pairs = pairs + -1;
        table[0] = firstWord;
        table[1] = secondWord;
        table = table + 2;
      } while (0 < pairs);
    }
    size = sEvtLightBurstRowCount * 0x70;
    {
      void (**freeFn)(void*) = &rwGlobals.memFuncs.RwFree;
      (*freeFn)(burst->entries);
      gEvtAllocationPoolBytes[EVT_POOL_MISC] = gEvtAllocationPoolBytes[EVT_POOL_MISC] - size;
      (*freeFn)(burst);
      gEvtAllocationPoolBytes[EVT_POOL_MISC] = gEvtAllocationPoolBytes[EVT_POOL_MISC] - 0x70;
    }
  }
  return;
}


/* W415 ORDER probes: explicit ascending switch plus f32 copy types lowered nd319 -> 12 (obj648/window656). The remaining five words are only post-call loop setup order at offsets 336/340/344 (move/addiu); no width-pair rows. Assignment reorder regressed to nd24; all six local declaration permutations were nd12,16,17,18,19,20; schedule-on was nd422/obj596. For-loop and while-loop rewrites of that setup both regressed to nd226/obj656 and nd227/obj656. */
/* W420 negative: post-call assignment reorder nd12/object648/window656/rate1.85% -> nd24/object648/window656/rate3.70%; rejected. */
/* Editor light preview: applies preview colours and angles to one saved resource. */
// Provisional name: 'LightBurstApplyRow'; never ran
// FUN_0038B2C0
void evtLightBurstApplyRow(const EvtMenuRow* row, const RwRGBAReal* ambient,
                  const RwRGBAReal* directional, const RwV3d* angles, s32 mode)
{
    Resrc* resource;
    s32 type;

    resource = MT_Scene_GetRes(row->idKind);
    if (resource != NULL) {
        type = RESRC_GET_TYPE(row->idKind);
        if (type == RESRC_TYPE_MODELNPC) {
            ResrcModelNpc* npc = (ResrcModelNpc*)resource;
            npc->ambientColor = *ambient;
            npc->customDirColor = *directional;
            evtBuildLightDirMatrix(&npc->customDirMat, angles);
            switch (mode) {
            case 1:
            case 2:
                SceneDraw_SetCustomLight(npc->base.resTypeId, 0);
                *K_Scene_GetNpcAmbLightColor() = npc->ambientColor;
                *K_Scene_GetNpcDirLightColor() = npc->customDirColor;
                *K_Scene_GetNpcDirLightMat() = npc->customDirMat;
                break;
            case 3:
                SceneDraw_SetCustomLight(npc->base.resTypeId, 1);
                break;
            }
        } else if (type == RESRC_TYPE_MODELCHAR) {
            ResrcModelChar* pc = (ResrcModelChar*)resource;
            pc->ambientColor = *ambient;
            pc->customDirColor = *directional;
            evtBuildLightDirMatrix(&pc->customDirMat, angles);
        } else if (type == RESRC_TYPE_FLD) {
            ResrcFld* light = (ResrcFld*)resource;
            light->ambLightColor = *ambient;
            light->dirLightColor = *directional;
            evtBuildLightDirMatrix(&light->dirLightMat, angles);
        }
    }
}



// Provisional name: 'LightBurstApply'; never ran
// FUN_0038B550
void evtLightBurstApply(EvtLightBurst* burst, const RwRGBAReal* ambient,
                  const RwRGBAReal* directional, const RwV3d* angles)
{
  s32 i;

  if (burst != 0) {
    for (i = 0; i < burst->count; i++) {
      evtLightBurstApplyRow(&burst->entries[i], ambient, directional, angles, burst->value);
    }
  }
  return;
}

/* Builds a light direction matrix from yaw / pitch angles. */
// Provisional name: 'BuildLightDirMatrix' (which light); never ran
// FUN_0038B600
void evtBuildLightDirMatrix(RwMatrix* matrix, const RwV3d* angles)
{
  RwMatrix work;

  // The SDK macro preserves the other flag bits and pad words, as in retail.
  RwMatrixSetIdentity(&work);
  RwMatrixRotate(&work, &gMtSceneYAxis, angles->y, rwCOMBINEPRECONCAT);
  RwMatrixRotate(&work, &gMtSceneXAxis, angles->x, rwCOMBINEPRECONCAT);

  *matrix = work;
}


/* Zero marks an unset auxiliary frame; the three event-kind groups share the shift. */
static inline void shiftChildEndFrame(s16* endFrame, const EvtEventWork* work, s32 delta)
{
    s16 changed;
    if (*endFrame != 0) {
        changed = (*endFrame += (s16)delta);
        if (changed < 0) {
            *endFrame = 0;
        }
        // The editor checks a further step before clamping the stored frame.
        if ((s32)work->limit < *endFrame + delta) {
            *endFrame = work->limit - 1;
        }
    }
}

/* Measured: evtEditResizeTimeline nd 395 -> 0 with loop invariants. */
#pragma push
#pragma opt_loop_invariants on
/* Editor: lengthens or shortens the event's timeline and shifts the later children. */
// Provisional name: run (forced editor, MOVE ALLFRAME dialog commit, flip 1676): called as (work, delta 0, firstFrame 10) -> 1 together with evtEditInsertFrames(work, 10, 0) -> 33 and evtEditShiftJumpFrames(work, 10, 0) -> -5: the delta argument was 0 in all three calls (the value in the dialog was never changed), so no resize happened and the effect on the timeline was not seen
// FUN_0038B6E0
void evtEditResizeTimeline(EvtEventWork* work, s32 delta, s32 firstFrame)
{
    s32 end;
    EvtNode* node;
    EvtChildNode* child;
    if (work->nodeCount > 0) {
        end = work->limitMax + delta;
        if (end < 0) {
            work->limitMax = 10;
        } else {
            work->limitMax = end;
        }
        end = work->limit + delta;
        if (end < 0) {
            work->limit = 10;
        } else {
            work->limit = end;
        }
        if ((s32)work->limit < work->frame) {
            work->frame = work->limit;
        }
        for (node = work->nodeList; node != NULL; node = node->next) {
            for (child = node->childHead; child != NULL; child = child->next) {
                s16 nodeStart = node->frameOffset;
                s32 absoluteStart = child->start + nodeStart;
                if (absoluteStart >= firstFrame) {
                    s32 newStart = delta + absoluteStart;
                    if (newStart < nodeStart) {
                        child->start = 0;
                    } else if ((s32)work->limit < newStart) {
                        child->start = work->limit - 1 - nodeStart;
                    } else {
                        child->start += (u16)delta;
                    }
                    switch (node->kind) {
                    case EVT_NODE_KIND_D3P:
                    case EVT_NODE_KIND_EPL:
                        shiftChildEndFrame(&child->payload.timing.alternateEndFrame, work, delta);
                        break;
                    case EVT_NODE_KIND_BED:
                        shiftChildEndFrame(&child->payload.timing.endFrame, work, delta);
                        break;
                    case EVT_NODE_KIND_MG1:
                    case EVT_NODE_KIND_MG2:
                        shiftChildEndFrame(&child->payload.timing.alternateEndFrame, work, delta);
                        break;
                    }
                }
            }
        }
        work->prevFrame--;
        evtWorkResetOpenMessageWindow(work);
        evtMainRefreshResourcesPaused(work);
    }
}
#pragma pop


/* The two duration editors apply the same crossing test, after any kind check. */
static inline void adjustCrossingDuration(EvtChildNode* child, s32 frame, u16 delta)
{
    u16 duration = child->duration;
    if (duration != 0 && child->start < frame && frame <= child->start + duration) {
        child->duration = duration + delta;
    }
}

/* Shared by all three auxiliary-frame edit branches. */
static inline void clampShiftedEndFrame(s16* end, s16 delta)
{
    s16 next;
    next = (*end += delta);
    if (next < 0) {
        *end = 0;
    }
}

/* Editor: extends the durations of the children that cross a frame. */
// Provisional name: run (forced editor, MOVE ALLFRAME commit): called as (work, frame 10, delta 0) -> 33 in the same step as the other two, with delta 0, so no duration was extended; what is shifted (children crossing a frame) rests on the body
// FUN_0038B960
void evtEditInsertFrames(EvtEventWork* work, s32 frame, s32 delta)
{
    EvtNode* node;
    EvtChildNode* child;
    s32 part;
    s32 endFrame = 0;

    for (node = work->nodeList; node != NULL; node = node->next) {
        for (child = node->childHead; child != NULL; child = child->next) {
            const EvtMenuLabelRow* labels;
            s32 kind;
            // Refresh the kind and its edit row at each test, including after asserts.
            for (part = 0;
                 kind = node->kind, labels = &gEvtMenuLabelRows[kind], part < labels->count;
                 part++) {
                // Form the entry address before reading its code (retail 0038b9b0, lever E.5).
                const s8* partCode = &labels->parts[part];
                switch (*partCode) {
                case EVT_FIELD_LENG:
                    if (kind != EVT_NODE_KIND_CTL_CAM) {
                        adjustCrossingDuration(child, frame, delta);
                    }
                    break;
                case EVT_FIELD_FADE:
                    adjustCrossingDuration(child, frame, delta);
                    break;
                case EVT_FIELD_END:
                    switch (kind) {
                    case EVT_NODE_KIND_D3P:
                    case EVT_NODE_KIND_EPL:
                        endFrame = child->payload.timing.alternateEndFrame;
                        break;
                    case EVT_NODE_KIND_BED:
                        endFrame = child->payload.timing.endFrame;
                        break;
                    case EVT_NODE_KIND_MG1:
                    case EVT_NODE_KIND_MG2:
                        endFrame = child->payload.timing.alternateEndFrame;
                        break;
                    default:
                        K_Assert("mt_evtMisc.c", 0xa72);
                        break;
                    }
                    if (child->start < frame && frame <= endFrame && endFrame != 0) {
                        switch (node->kind) {
                        case EVT_NODE_KIND_D3P:
                        case EVT_NODE_KIND_EPL:
                            clampShiftedEndFrame(&child->payload.timing.alternateEndFrame, delta);
                            break;
                        case EVT_NODE_KIND_BED:
                            clampShiftedEndFrame(&child->payload.timing.endFrame, delta);
                            break;
                        case EVT_NODE_KIND_MG1:
                        case EVT_NODE_KIND_MG2:
                            clampShiftedEndFrame(&child->payload.timing.alternateEndFrame, delta);
                            break;
                        default:
                            K_Assert("mt_evtMisc.c", 0xa89);
                            break;
                        }
                    }
                    break;
                }
            }
        }
    }
}


/* Shared by the frame references in the event-command payloads. */
static inline void shiftAuxiliaryFrame(EvtEventWork* work, s16* frame, s32 from, s32 delta)
{
    if (*frame >= from) {
        *frame += (s16)delta;
        if (*frame < 0) {
            *frame = 0;
        }
        /* Retail checks the next shifted position against the signed frame bound. */
        if ((s32)work->limit < *frame + delta) {
            *frame = work->limit - 1;
        }
    }
}

/* measured: loop invariants hoist the command switch table and selectors (nd 1889 -> 0). */
#pragma push
#pragma opt_loop_invariants on
/* Editor: adjusts the jump target frames after the timeline was edited. */
// Provisional name: run (forced editor, MOVE ALLFRAME commit): called as (work, from 10, delta 0) -> -5, delta 0, so no jump target moved; 'jump frame' (the jump node kinds' target frames) rests on the body
// FUN_0038BC70
void evtEditShiftJumpFrames(EvtEventWork* work, s32 from, s32 delta)
{
    EvtNode* node;
    EvtChildNode* child;

    for (node = work->nodeList; node != NULL; node = node->next) {
        for (child = node->childHead; child != NULL; child = child->next) {
            switch (node->kind) {
            case EVT_NODE_KIND_JUMP:
                shiftAuxiliaryFrame(work, &child->payload.timing.endFrame, from, delta);
                break;
            case EVT_NODE_KIND_COND_JUMP:
                shiftAuxiliaryFrame(work, &child->payload.h003682f0.jumpKaze, from, delta);
                shiftAuxiliaryFrame(work, &child->payload.h003682f0.jumpKazegimi, from, delta);
                shiftAuxiliaryFrame(work, &child->payload.h003682f0.jumpHirou, from, delta);
                shiftAuxiliaryFrame(work, &child->payload.h003682f0.jumpTuujou, from, delta);
                shiftAuxiliaryFrame(work, &child->payload.h003682f0.jumpKoutyou, from, delta);
                shiftAuxiliaryFrame(work, &child->payload.h003682f0.jumpZekkoutyou, from, delta);
                break;
            case EVT_NODE_KIND_COMULVJUMP:
                shiftAuxiliaryFrame(work, &child->payload.h00368440.jumpComuLv, from, delta);
                shiftAuxiliaryFrame(work, &child->payload.h00368440.jumpElse, from, delta);
                break;
            case EVT_NODE_KIND_RAN_JUMP:
                shiftAuxiliaryFrame(work, &child->payload.h00368020.jumpFrame0, from, delta);
                shiftAuxiliaryFrame(work, &child->payload.h00368020.jumpFrame1, from, delta);
                shiftAuxiliaryFrame(work, &child->payload.h00368020.jumpFrame2, from, delta);
                shiftAuxiliaryFrame(work, &child->payload.h00368020.jumpFrame3, from, delta);
                break;
            case EVT_NODE_KIND_CNT_JUMP:
                shiftAuxiliaryFrame(work, &child->payload.h003685c0.jumpFrame0, from, delta);
                shiftAuxiliaryFrame(work, &child->payload.h003685c0.jumpFrame1, from, delta);
                shiftAuxiliaryFrame(work, &child->payload.h003685c0.jumpFrame2, from, delta);
                shiftAuxiliaryFrame(work, &child->payload.h003685c0.jumpFrame3, from, delta);
                break;
            case EVT_NODE_KIND_HOLY_JUMP:
                shiftAuxiliaryFrame(work, &child->payload.h00368680.jumpCanPromise, from, delta);
                shiftAuxiliaryFrame(work, &child->payload.h00368680.jumpCannotPromise, from, delta);
                break;
            case EVT_NODE_KIND_C_EVENT:
                switch (child->payload.custom.kind) {
                case EVT_CEVENT_MORAU_PRESENT:
                    shiftAuxiliaryFrame(work, &child->payload.custom.itemRewardCommand, from, delta);
                    break;
                case EVT_CEVENT_AGERU_PRESENT:
                    shiftAuxiliaryFrame(work, &child->payload.custom.giftTargetFrames[0], from, delta);
                    shiftAuxiliaryFrame(work, &child->payload.custom.giftTargetFrames[1], from, delta);
                    shiftAuxiliaryFrame(work, &child->payload.custom.giftTargetFrames[2], from, delta);
                    shiftAuxiliaryFrame(work, &child->payload.custom.giftTargetFrames[3], from, delta);
                    break;
                }
                break;
            }
        }
    }
}
#pragma pop


/* Finds the child active at a frame and the next one of a node. */
// FUN_0038C460
void evtNodeFindChildrenAround(EvtNode *node, s32 frame, EvtChildNode **outCurrent, EvtChildNode **outNext)
{
  s32 base;

  *outCurrent = 0;
  *outNext = 0;
  if (node != 0) {
    base = node->frameOffset;
    *outNext = node->childHead;
    while (*outNext != 0) {
      if ((s32)(*outNext)->start + base > frame) {
        break;
      }
      *outNext = (*outNext)->next;
    }
    if (*outNext != 0) {
      *outCurrent = (*outNext)->prev;
    }
    else {
      *outCurrent = node->childTail;
    }
    if (evtNodeKindHasConditionColumn(node->kind) == 1) {
      while (*outCurrent != 0) {
        if (evtChildNodeCompFlagHolds(*outCurrent) == 1) {
          break;
        }
        *outCurrent = (*outCurrent)->prev;
      }
    }
  }
  return;
}


#pragma push
// Preserve the row address setup before the first column load (nd 16 -> 0).
#pragma opt_loop_invariants on
/* Samples a SLIGHT (scene light) node's blended light block and two values at a frame (the starting state of a new
 * light child). */
// Provisional name: 'SlightSampleAtFrame': samples the blended light block and two values of a SLIGHT node at a frame as the starting state of a new child; ran 64 times, the sample's role is read from the caller evtNodeCreateChild
// FUN_0038C540
void evtSlightSampleAtFrame(EvtEventWork* work, EvtNode* node, s32 frame, EvtMotionMatrix* out,
                  f32* outPrimary, f32* outSecondary)
{
  EvtChildNode* current;
  EvtChildNode* next;
  EvtMotionMatrix* from;
  EvtMotionMatrix* to;
  f32 currentPrimary;
  f32 nextPrimary;
  f32 currentSecondary;
  f32 nextSecondary;
  f32 t;
  f32 empty;
  s32 lower;
  s32 upper;
  s32 interpolate;
  s32 i;

  evtNodeFindChildrenAround(node, frame, &current, &next);
  if (current != NULL) {
    lower = current->start;
  }
  else {
    lower = work->startFrame;
  }
  if (next != NULL) {
    upper = next->start;
  }
  else {
    upper = work->limitMax;
  }
  if (upper - lower != 0) {
    t = (f32)(frame - lower) / (f32)(upper - lower);
  }
  else {
    t = 0.0f;
  }
  if (current != NULL) {
    from = current->ownedBlock48;
    currentPrimary = current->payload.motion.primary;
    currentSecondary = current->payload.motion.secondary;
    interpolate = current->value;
  }
  else {
    empty = 0.7f;
    out->rows[0][0] = empty;
    out->rows[0][1] = empty;
    out->rows[0][2] = empty;
    out->rows[0][3] = 0.0f;
    out->rows[1][0] = 0.0f;
    out->rows[1][1] = 0.0f;
    out->rows[1][2] = 0.0f;
    out->rows[1][3] = 0.0f;
    empty = 0.2f;
    out->rows[2][0] = empty;
    out->rows[2][1] = empty;
    out->rows[2][2] = empty;
    out->rows[2][3] = 0.0f;
    *outPrimary = 7.0f;
    *outSecondary = 0.0f;
    return;
  }
  if (next != NULL) {
    to = next->ownedBlock48;
    nextPrimary = next->payload.motion.primary;
    nextSecondary = next->payload.motion.secondary;
  }
  else {
    for (i = 0; i < 4; i++) {
      out->rows[0][i] = from->rows[0][i];
      out->rows[1][i] = from->rows[1][i];
      out->rows[2][i] = from->rows[2][i];
    }
    *outPrimary = currentPrimary;
    *outSecondary = currentSecondary;
    return;
  }
  if (from == NULL && to == NULL) {
    empty = 0.7f;
    out->rows[0][0] = empty;
    out->rows[0][1] = empty;
    out->rows[0][2] = empty;
    out->rows[0][3] = 0.0f;
    out->rows[1][0] = 0.0f;
    out->rows[1][1] = 0.0f;
    out->rows[1][2] = 0.0f;
    out->rows[1][3] = 0.0f;
    empty = 0.2f;
    out->rows[2][0] = empty;
    out->rows[2][1] = empty;
    out->rows[2][2] = empty;
    out->rows[2][3] = 0.0f;
    *outPrimary = 7.0f;
    *outSecondary = 0.0f;
    return;
  }
  if (interpolate == 0) {
    for (i = 0; i < 4; i++) {
      out->rows[0][i] = from->rows[0][i];
      out->rows[1][i] = from->rows[1][i];
      out->rows[2][i] = from->rows[2][i];
    }
    *outPrimary = currentPrimary;
    *outSecondary = currentSecondary;
  }
  else {
    mtMiscLerpMotionMatrix(interpolate, t, from, to, out);
    *outPrimary = evtLerpFloatIfEnabled(interpolate, t, currentPrimary, nextPrimary);
    *outSecondary = evtLerpFloatIfEnabled(interpolate, t, currentSecondary, nextSecondary);
  }
}
#pragma pop


/* Retail splits the selector failures into return sites, then tests the shared result. */
static inline s32 evtCutFlagKeyIsActive(EvtEventWork* work, const EvtChildNode* child)
{
    const EvtCustomRecord* data = (const EvtCustomRecord*)child;
    u16 resolved;
    switch (data->selector) {
    case 1:
    case EVT_MESSAGE_SOURCE_REF1:
    case EVT_MESSAGE_SOURCE_REF2:
    case EVT_MESSAGE_SOURCE_REF3:
    case EVT_MESSAGE_SOURCE_REF4:
        resolved = 0;
        if (evtCutinGetSequenceValue(work, data->selector - 1, &resolved) == 1) {
            if (resolved != 0xffff)
                break;
            return 0;
        }
        return 0;
    case EVT_MESSAGE_SOURCE_JOUTYUU:
        return 0;
    default:
        break;
    }
    return 1;
}

/* measured: evtResetCutFlags nd 286 -> 0 with loop invariants enabled. */
#pragma push
#pragma opt_loop_invariants on
/* Resets the ten 'cut flags' (script value slots) that no active MESSAGE child owns at the current frame to -1. */
// FUN_0038C830
void evtResetCutFlags(EvtEventWork* work, s32 frame)
{
    EvtNode* track;
    EvtChildNode* child;
    s32 group;
    s32 found;
    s32 index;
    u32 empty;

    track = work->nodeList;
    while (track != NULL) {
        if (track->kind == 4)
            break;
        track = track->next;
    }
    if (track != NULL) {
        for (index = 0; index < 10; index++) {
            found = false;
            for (child = track->childHead; child != NULL; child = child->next) {
                const EvtCustomRecord* data = (const EvtCustomRecord*)child;
                group = ((s32)data->packed >> 12) & 0xf;
                if (evtCutFlagKeyIsActive(work, child)) {
                    /* Active keys are ordered by start frame. */
                    if (frame < child->start)
                        break;
                    if (group - 1 == index) {
                        found = true;
                        break;
                    }
                }
            }
            if (!found) {
                empty = (u32)-1;
                if (evtGetCutFlag(index) != empty) {
                    evtSetCutFlag(index, empty);
                    printf("initial cutflag[%d] \n", index);
                }
            }
        }
    }
}
#pragma pop


/* opt_loop_invariants on: FUN_0038CA00 nd50 -> nd0, object 128/128; measured W319. */


#pragma push
#pragma opt_loop_invariants on
/* Resets the three scene light slots (gSceneLightSlots) to their defaults: second colour 0.7, angles 0, first colour
 * 0.2, mode and resource cleared. */
// FUN_0038CA00
void sceneLightSlotsReset(void)
{
    f32 secondColor;
    f32 firstColor;
    s32 index;
    SceneLightSlot *entry;
    SceneLightSlot *slots;
    f32 unknown38;

    index = 0;
    slots = gSceneLightSlots;
    secondColor = 0.7f;
    firstColor = 0.2f;
    unknown38 = 7.0f;
    for (; index < 3; index = index + 1) {
        entry = &slots[index];
        entry->secondColor.x = secondColor;
        entry->secondColor.y = secondColor;
        entry->secondColor.z = secondColor;
        entry->secondColor.w = 0.0f;
        entry->angles.x = 0.0f;
        entry->angles.y = 0.0f;
        entry->angles.z = 0.0f;
        entry->angles.w = 0.0f;
        entry->firstColor.x = firstColor;
        entry->firstColor.y = firstColor;
        entry->firstColor.z = firstColor;
        entry->firstColor.w = 0.0f;
        entry->unused0038 = unknown38;
        entry->unused003c = 0.0f;
        entry->mode = 0;
        entry->resource = NULL;
    }
}
#pragma pop


/* W415 census recheck: all seven relocations resolve to the same ordered retail targets; the reported callee discrepancy is an offset shift, not a wrong callee. */
/* Resource list node: only the intrusive next link at +0xf8 is used here. */
typedef struct EvtResNode { u16 id; u8 pad02[0xf6]; struct EvtResNode *next; } EvtResNode;
/* Event work block (only the resource node table is used here). */
typedef struct EvtMiscWork { u8 pad_0000[0x870]; RwRGBAReal sceneAmbientColor; RwRGBAReal sceneDirectionalColor; RwMatrix sceneDirectionalMatrix; u8 pad_08d0[0x97c - 0x8d0]; s32 nodeCount; EvtResNode **nodeTable; } EvtMiscWork;
static inline EvtResNode *EvtMiscFindNode(EvtMiscWork *work, u32 id)
{
  s32 k;
  s32 tableCount;
  EvtResNode *match;

  tableCount = work->nodeCount;
  for (k = 0; k < tableCount; k++) {
    match = work->nodeTable[k];
    if (match->id == id) {
      return match;
    }
  }
  return NULL;
}
#pragma push
#pragma opt_propagation off
/* Per-frame: applies the scene light slots to the event's NPC, character and field resources. */
// FUN_0038CA80
void evtApplySceneLightSlots(EvtMiscWork *work)
{
  EvtResNode *nodes[51];
  s32 count;
  s32 i;
  s32 k;
  s32 tableCount;
  EvtResNode *node1;
  EvtResNode *node2;
  EvtResNode *node3;
  EvtResNode *node;
  EvtResNode *match;
  EvtResNode *found;
  u32 id;
  EvtResNode **slot;

  count = 0;
  i = 0;
  count += MT_Scene_GetTotalResInList(RESRC_TYPE_MODELNPC);
  count += MT_Scene_GetTotalResInList(RESRC_TYPE_MODELCHAR);
  count += MT_Scene_GetTotalResInList(RESRC_TYPE_FLD);
  if (count < 0x33) {
    node1 = (EvtResNode *)MT_Scene_GetResListHead(RESRC_TYPE_MODELNPC);
    while (node1 != NULL) {
      nodes[i] = node1;
      i++;
      node1 = node1->next;
    }
    node2 = (EvtResNode *)MT_Scene_GetResListHead(RESRC_TYPE_MODELCHAR);
    while (node2 != NULL) {
      nodes[i] = node2;
      i++;
      node2 = node2->next;
    }
    node3 = (EvtResNode *)MT_Scene_GetResListHead(RESRC_TYPE_FLD);
    while (node3 != NULL) {
      nodes[i] = node3;
      i++;
      node3 = node3->next;
    }
    i = 0;
    while (i < count) {
      slot = &nodes[i];
      node = *slot;
      id = node->id;
      found = EvtMiscFindNode(work, id);
      evtApplyLightSlotToResource(work, (Resrc *)node, (Resrc *)found);
      i++;
    }
  }
}
#pragma pop


/* The three light-slot arms of evtApplyLightSlotToResource build their direction matrix from the slot's pitch and yaw. */
static inline void evtBuildLightMatrix(RwMatrix* out, f32 pitch, f32 yaw)
{
  RwMatrix work;

  RwMatrixSetIdentity(&work);
  RwMatrixRotate(&work, &gMtSceneYAxis, yaw, rwCOMBINEPRECONCAT);
  RwMatrixRotate(&work, &gMtSceneXAxis, pitch, rwCOMBINEPRECONCAT);
  *out = work;
}

#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* measured: evtApplyLightSlotToResource nd 1,505 -> 214 edits with opt_loop_invariants on (the slot table address is formed once per scan) and opt_lifetimes on (242 -> 214); 214 -> 96 with `npc` for the NPC arm's resource (no shared `resource + 0x12C` temporary), 96 -> 0 with the slot angles read into `pitch` and `yaw` before the matrix helper (retail loads both ahead of the identity stores). */
/* Applies one scene light slot's colours and direction to a resource. */
// FUN_0038CC10
void evtApplyLightSlotToResource(EvtMiscWork *work, Resrc *resource, Resrc *sourceResource)
{
    SceneLightSlot* slot;
    s32 index;
    s32 found;
    s32 reload;
    RwRGBAReal* ambient;
    RwRGBAReal* directional;
    RwMatrix* matrix;
    f32 pitch;
    f32 yaw;
    ResrcModelNpc* npc;

    found = -1;
    reload = 0;
    if (resource == NULL) {
        return;
    }
    switch (RESRC_GET_TYPE(resource->resTypeId)) {
    case RESRC_TYPE_MODELNPC:
        SceneDraw_SetCustomLight(resource->resTypeId, 0);
        break;
    }
    for (index = 0; index < 3; index++) {
        slot = &gSceneLightSlots[index];
        if (slot->mode == 3 && slot->resource == resource) {
            found = index;
            if (RESRC_GET_TYPE(resource->resTypeId) == RESRC_TYPE_MODELNPC) {
                SceneDraw_SetCustomLight(resource->resTypeId, 1);
            }
            break;
        }
    }
    if (found == -1 && RESRC_GET_TYPE(resource->resTypeId) != RESRC_TYPE_FLD) {
        for (index = 0; index < 3; index++) {
            if (gSceneLightSlots[index].mode == 2) {
                found = index;
                break;
            }
        }
    }
    if (found == -1) {
        for (index = 0; index < 3; index++) {
            if (gSceneLightSlots[index].mode == 1) {
                found = index;
                break;
            }
        }
    }
    if (found == -1) {
        if (sourceResource != NULL) {
            switch (RESRC_GET_TYPE(resource->resTypeId)) {
            case RESRC_TYPE_MODELNPC:
                ((ResrcModelNpc*)resource)->ambientColor = ((ResrcModelNpc*)sourceResource)->ambientColor;
                ((ResrcModelNpc*)resource)->customDirColor = ((ResrcModelNpc*)sourceResource)->customDirColor;
                ((ResrcModelNpc*)resource)->customDirMat = ((ResrcModelNpc*)sourceResource)->customDirMat;
                ambient = K_Scene_GetNpcAmbLightColor();
                directional = K_Scene_GetNpcDirLightColor();
                matrix = K_Scene_GetNpcDirLightMat();
                *ambient = work->sceneAmbientColor;
                *directional = work->sceneDirectionalColor;
                *matrix = work->sceneDirectionalMatrix;
                break;
            case RESRC_TYPE_MODELCHAR:
                ((ResrcModelChar*)resource)->ambientColor = ((ResrcModelChar*)sourceResource)->ambientColor;
                ((ResrcModelChar*)resource)->customDirColor = ((ResrcModelChar*)sourceResource)->customDirColor;
                ((ResrcModelChar*)resource)->customDirMat = ((ResrcModelChar*)sourceResource)->customDirMat;
                break;
            case RESRC_TYPE_FLD:
                ((ResrcFld*)resource)->ambLightColor = ((ResrcFld*)sourceResource)->ambLightColor;
                ((ResrcFld*)resource)->dirLightColor = ((ResrcFld*)sourceResource)->dirLightColor;
                ((ResrcFld*)resource)->dirLightMat = ((ResrcFld*)sourceResource)->dirLightMat;
                break;
            }
        }
        return;
    }
    if ((gSceneLightSlots[found].mode == 2 || gSceneLightSlots[found].mode == 1) && RESRC_GET_TYPE(resource->resTypeId) == RESRC_TYPE_MODELNPC) {
        reload = 1;
    }
    if (RESRC_GET_TYPE(resource->resTypeId) == RESRC_TYPE_MODELNPC) {
        npc = (ResrcModelNpc*)resource;
        npc->ambientColor.r = gSceneLightSlots[found].firstColor.x;
        npc->ambientColor.g = gSceneLightSlots[found].firstColor.y;
        npc->ambientColor.b = gSceneLightSlots[found].firstColor.z;
        npc->ambientColor.a = 0.0f;
        npc->customDirColor.r = gSceneLightSlots[found].secondColor.x;
        npc->customDirColor.g = gSceneLightSlots[found].secondColor.y;
        npc->customDirColor.b = gSceneLightSlots[found].secondColor.z;
        npc->customDirColor.a = 0.0f;
        pitch = gSceneLightSlots[found].angles.x;
        yaw = gSceneLightSlots[found].angles.y;
        evtBuildLightMatrix(&npc->customDirMat, pitch, yaw);
        if (reload == 1) {
            ambient = K_Scene_GetNpcAmbLightColor();
            directional = K_Scene_GetNpcDirLightColor();
            matrix = K_Scene_GetNpcDirLightMat();
            *ambient = npc->ambientColor;
            *directional = npc->customDirColor;
            *matrix = npc->customDirMat;
        }
    } else if (RESRC_GET_TYPE(resource->resTypeId) == RESRC_TYPE_MODELCHAR) {
        ((ResrcModelChar*)resource)->ambientColor.r = gSceneLightSlots[found].firstColor.x;
        ((ResrcModelChar*)resource)->ambientColor.g = gSceneLightSlots[found].firstColor.y;
        ((ResrcModelChar*)resource)->ambientColor.b = gSceneLightSlots[found].firstColor.z;
        ((ResrcModelChar*)resource)->ambientColor.a = 0.0f;
        ((ResrcModelChar*)resource)->customDirColor.r = gSceneLightSlots[found].secondColor.x;
        ((ResrcModelChar*)resource)->customDirColor.g = gSceneLightSlots[found].secondColor.y;
        ((ResrcModelChar*)resource)->customDirColor.b = gSceneLightSlots[found].secondColor.z;
        ((ResrcModelChar*)resource)->customDirColor.a = 0.0f;
        pitch = gSceneLightSlots[found].angles.x;
        yaw = gSceneLightSlots[found].angles.y;
        evtBuildLightMatrix(&((ResrcModelChar*)resource)->customDirMat, pitch, yaw);
    } else if (RESRC_GET_TYPE(resource->resTypeId) == RESRC_TYPE_FLD) {
        ((ResrcFld*)resource)->ambLightColor.r = gSceneLightSlots[found].firstColor.x;
        ((ResrcFld*)resource)->ambLightColor.g = gSceneLightSlots[found].firstColor.y;
        ((ResrcFld*)resource)->ambLightColor.b = gSceneLightSlots[found].firstColor.z;
        ((ResrcFld*)resource)->ambLightColor.a = 0.0f;
        ((ResrcFld*)resource)->dirLightColor.r = gSceneLightSlots[found].secondColor.x;
        ((ResrcFld*)resource)->dirLightColor.g = gSceneLightSlots[found].secondColor.y;
        ((ResrcFld*)resource)->dirLightColor.b = gSceneLightSlots[found].secondColor.z;
        ((ResrcFld*)resource)->dirLightColor.a = 0.0f;
        pitch = gSceneLightSlots[found].angles.x;
        yaw = gSceneLightSlots[found].angles.y;
        evtBuildLightMatrix(&((ResrcFld*)resource)->dirLightMat, pitch, yaw);
    }
}
#pragma pop


/* Stores a SLIGHT node's light into slot `slotIndex` (< 3): second colour, angles, first colour, mode; the resource
 * pointer is kept only for mode 3. */
// FUN_0038D560
void sceneLightSlotSet(s32 slotIndex, s32 mode, u32 resource, f32 *secondColor,
                       f32 *angles, f32 *firstColor)
{
  if (slotIndex < 3) {
    gSceneLightSlots[slotIndex].secondColor.x = secondColor[0];
    gSceneLightSlots[slotIndex].secondColor.y = secondColor[1];
    gSceneLightSlots[slotIndex].secondColor.z = secondColor[2];
    gSceneLightSlots[slotIndex].secondColor.w = 0.0f;
    gSceneLightSlots[slotIndex].angles.x = angles[0];
    gSceneLightSlots[slotIndex].angles.y = angles[1];
    gSceneLightSlots[slotIndex].angles.z = angles[2];
    gSceneLightSlots[slotIndex].angles.w = angles[3];
    gSceneLightSlots[slotIndex].firstColor.x = firstColor[0];
    gSceneLightSlots[slotIndex].firstColor.y = firstColor[1];
    gSceneLightSlots[slotIndex].firstColor.z = firstColor[2];
    gSceneLightSlots[slotIndex].firstColor.w = 1.0f;
    gSceneLightSlots[slotIndex].mode = mode;
    if (mode == 3) {
      gSceneLightSlots[slotIndex].resource = (void *)resource;
    }
    else {
      gSceneLightSlots[slotIndex].resource = 0;
    }
  }
  return;
}


// FUN_0038d6b0
void evtSetCutFlag(s32 index, s32 value)
{
  s32* slot;
  if (index >= EVT_CUT_FLAG_COUNT || index < 0) {
    return;
  }
  // Form the slot address first to keep retail's index shift ahead of the table load.
  slot = &(gScrMemory->i + EVT_CUT_FLAG_FIRST_SCR_INT)[index];
  *slot = value;
}

// FUN_0038D6F0
u32 evtGetCutFlag(s32 index)
{
  const s32* slot;

  if (index >= EVT_CUT_FLAG_COUNT) {
    return 0xffffffff;
  }
  // Form the slot address before reading its value.
  slot = &(gScrMemory->i + EVT_CUT_FLAG_FIRST_SCR_INT)[index];
  return *slot;
}


// Provisional name: The per-item hook's intended action is unknown (it is the constant-0 mtMiscQueuedSoundNoop)
// FUN_0038D720
void evtClearQueuedSounds(EvtEventWork *work)
{
  s32 i;
  u32 *handle;

  for (i = 0; i < work->queuedSoundCount; i++) {
    handle = &work->queuedSounds[i];
    mtMiscQueuedSoundNoop(((EvtCustomSoundData *)work->customData)->table[0], *handle);
  }
  work->queuedSoundCount = 0;
  return;
}


// FUN_0038D790
void evtChildEnsurePathBlock(EvtChildNode* child)
{
    EvtBezierPath* block;

    if (child->ownedPath == NULL) {
        block = RwCalloc(1, 0x130, 0x40000);
        if (block == NULL) {
            K_Assert("mt_evtMisc.c", 0x3b);
        }
        evtPoolBytesAdd(EVT_POOL_PATH, 0x130);
        child->ownedPath = block;
        if (block == NULL) {
            K_Assert("mt_evtMisc.c", 0x1261);
        }
    }
}


/* opt_loop_invariants on + opt_propagation off: FUN_0038D840 nd24 -> nd8 (loop-only nd10), object 196/208; measured W319. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_propagation off
/* Converts an event Bezier path into a scene curve: segment count in byte 0 and the control points copied, with the
 * selected index marked. */
// FUN_0038D840
void evtBezierPathToCurve(const EvtBezierPath *source, MtSceneCurve *destination, s32 selectedIndex)
{
  s32 count;
  s32 index;
  s32 reverseIndex;
  s32 selectedIndexInList;

  if (source->flag == 0) {
    count = source->segments * 3 + 1;
    destination->segmentCount = source->segments;
    index = 0;
    selectedIndexInList = 1;
    reverseIndex = count - 1;
    for (; index < count; index++) {
      if (selectedIndex == selectedIndexInList) {
        destination->points[index] = source->points[reverseIndex - index];
      }
      else {
        destination->points[index] = source->points[index];
      }
    }
  }
  return;
}
#pragma opt_propagation reset
#pragma pop
// FUN_0038D910
void evtNpcDeactivateIfHidden(ResrcModelNpc* npc)
{
  Model *mdl;
  u32 visible;
  s32 state;

  visible = 0;
  state = 0;
  mdl = npc->mdl;
  if ((mdlFileDecodePcModelId(mdl->type,mdl->id,&visible,&state) == 1) && (visible == 0)) {
    MT_Scene_SetResActive((int)npc,0);
  }
}


// FUN_0038D980
u32 evtGetCutFlagCommand(void)
{
  s32 index;
  u32 value;

  index = scrGetIntPara(0);
  if (index >= 0xa) {
    K_Assert("mt_evtMisc.c",0x12f2);
  }
  if (index >= 0xa) {
    value = 0xffffffff;
  }
  else {
    // Form the slot address first to keep retail's index shift ahead of the table load.
    const s32* slot = &(gScrMemory->i + EVT_CUT_FLAG_FIRST_SCR_INT)[index];
    value = *slot;
  }
  scrSetIntReturnVal(value);
  return 1;
}


// Provisional name: 'ChildHasPathBlock' (path block meaning); never ran
// FUN_0038DA10
u32 evtChildHasPathBlock(EvtChildNode* child)
{
    switch (child->kind) {
    case EVT_NODE_KIND_UNIT:
    case EVT_NODE_KIND_PACK_UNIT:
        printf("unit path frameno =%d\n", child->start);
        if (child->payload.op.operation == EVT_UNIT_MODE_POS_CHANGE_D && child->payload.op.arg04 == 1) {
            return 1;
        }
        break;
    case EVT_NODE_KIND_C_EVENT:
        if (child->payload.op.operation == EVT_CEVENT_HIRU_SASOI) {
            return 1;
        }
        if (child->payload.op.operation == EVT_CEVENT_UWAKI_HAKKAKU) {
            return 1;
        }
        break;
    }
    return 0;
}


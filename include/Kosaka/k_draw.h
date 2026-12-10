#ifndef K_DRAW_H
#define K_DRAW_H

#include "Utils.h"
#include "rw/rwcore.h"

typedef struct KwlnTask KwlnTask;
typedef struct Model Model;

// 20 bytes
typedef struct PointDrawWork
{
    u32 drawEnabled; // 0x00
    RwV3d center;    // 0x04
    RwRGBA color;    // 0x10
} PointDrawWork;

// 24 bytes
typedef struct CylinderDrawWork
{
    u32 drawEnabled; // 0x00
    RwV3d center;    // 0x04
    f32 radius;      // 0x10
    f32 height;      // 0x14
} CylinderDrawWork;

// 80 bytes
typedef struct PositionDrawWork
{
    RwMatrix mat;     // 0x00
    u8 unkData1[0x04];
    RwRGBA color;     // 0x44
    u8 unkData2[0x08];
} PositionDrawWork;

KwlnTask* K_Draw_CreatePointTask(KwlnTask* parent);
void K_Draw_SetPointDrawEnabled(KwlnTask* pointTask, u32 drawEnabled);
void K_Draw_SetPointCenter(KwlnTask* pointTask, const RwV3d* center);
void K_Draw_SetPointColor(KwlnTask* pointTask, const RwRGBA* color);

KwlnTask* K_Draw_CreateCylinderTask(KwlnTask* parent);
void K_Draw_SetCylinderDrawEnabled(KwlnTask* cylinderTask, u32 drawEnabled);
void K_Draw_SetCylinderCenter(KwlnTask* cylinderTask, const RwV3d* center);
void K_Draw_SetCylinderRadius(KwlnTask* cylinderTask, f32 radius);
void K_Draw_SetCylinderHeight(KwlnTask* cylinderTask, f32 height);

KwlnTask* K_Draw_CreatePositionTask(KwlnTask* parent);
void K_Draw_SetPositionColor(KwlnTask* positionTask, const RwRGBA* color);
RwV3d K_Draw_CopyPositionCenter(KwlnTask* positionTask);
RwMatrix* K_Draw_GetPositionMatrix(KwlnTask* positionTask);
void K_Draw_SetPositionPos(KwlnTask* positionTask, const RwV3d* pos);
void K_Draw_MovePositionInDir(f32 dist, KwlnTask* positionTask, const RwV3d* dir);
void K_Draw_RotatePosition(KwlnTask* positionTask, const RwV3d* axis, f32 angle);

/* Arc drawing task used by the field party effects. */
KwlnTask* K_Draw_CreateCircleTask(KwlnTask* parent);
void K_Draw_SetCircleDrawEnabled(KwlnTask* task, u32 state);
void K_Draw_SetCircleModel(KwlnTask* task, Model* model);
void K_Draw_SetCircleCenter(KwlnTask* task, const RwV3d* center);
void K_Draw_SetCircleColor(KwlnTask* task, const RwRGBA* color);
void K_Draw_SetCircleArc(KwlnTask* task, f32 angle, f32 radius);
f32 KDraw_MatrixPitchDeg(const RwMatrix* matrix);
f32 KDraw_MatrixRollDeg(const RwMatrix* matrix);

void K_Draw_SnapPositionToGround(KwlnTask* task);
f32 KDraw_MatrixYawDeg(const RwMatrix* matrix);

#endif
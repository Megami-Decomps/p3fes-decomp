#include "Kosaka/Field/k_fldFilter.h"
#include "include_asm.h"
#include "rw/rwplcore.h"
#include "Kosaka/Field/k_fldCamera.h"
#include "Kosaka/Field/k_fldFrame.h"
#include "Kosaka/Field/k_field.h"
#include "Kosaka/Field/k_fldrc.h"
#include "Kosaka/Field/k_sceneDraw.h"
#include "Kernel/Kwln/kwln.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Scene/resrcManager.h"
#include "Kosaka/k_draw.h"
#include "Kosaka/k_assert.h"
#include "rw/rwcore.h"
#include "h_cdvd.h"
#include "temporary.h"
#include "rwEngineCalls.h"
#include "rw/rwResourceStream.h"

#define FLDFILTER_FILE_SIZE 74752 // in bytes


/* The filter controller keeps the first six words in the small-BSS block. */
/* 0x124-byte frame record: leading type word, then the cell grid. */
typedef struct SFilterRecord
{
    u32 type;           // 0x00
    u32 colors[8][9];   // 0x04. Packed RGBA corner colours of the 7x8 cell grid
} SFilterRecord;

extern SFilterRecord* sFilterFile;
extern s32 sFilterCurrent;
extern s32 sFilterBrightness;
extern f32 sFilterDuration;
extern f32 sFilterBlend;
extern s32 sFilterPreviousIndex;

/* Alpha of the field filter (255 = opaque): K_FldFilter_SetAlpha stores it, K_FldFilter_Main scales the
 * corner colours by it / 255 unless it is 255. Retail 0x007cc2c8 (GP -0x6A28) = 255. */
static s32 sFldFilterAlpha = 255; // 007cc2c8

extern void func_004cb420(RwFrame* parent, RwFrame* child);
extern void func_004cb590(RwFrame* frame);
extern void FUN_0048d480(void* curve, s32 mode, f32 time, RwV3d* dst, void* aux);

/* measured: retail's register lifetimes need these scoped optimizer settings. */
#pragma opt_loop_invariants on
#pragma opt_propagation off
/* Initialises the quad grid of the filter: each FilterQuad covers 80 x 64 pixels at the camera's near plane with
 * recipZ = 1 / near. */
// FUN_001d4460
static void K_FldFilter_InitQuads(RwCamera* camera)
{
    f32 depth = camera->nearPlane;
    f32 inv = 1.0f / depth;
    s32 i;
    s32 j;
    FilterQuad* row;
    FilterQuad* quad;
    f32 left;
    f32 top;
    f32 right;
    f32 bottom;
    s32 x;
    s32 topY;
    s32 bottomY;

    for (i = 0; i < FLDFILTER_GRID_HEIGHT; i++)
    {
        j = 0;
        row = sFilterGrid[i];
        while (j < FLDFILTER_GRID_WIDTH)
        {
            x = (j * 5) << 4;
            quad = row + j;
            left = (f32)x;
            quad->vert[0].u.els.scrVertex.x = left;
            topY = i << 6;
            bottomY = topY + 64;
            top = (f32)topY;
            quad->vert[0].u.els.scrVertex.y = top;
            quad->vert[0].u.els.scrVertex.z = depth;
            j++;
            right = (f32)((j * 5) << 4);
            quad->vert[1].u.els.scrVertex.x = right;
            quad->vert[1].u.els.scrVertex.y = top;
            quad->vert[1].u.els.scrVertex.z = depth;
            quad->vert[2].u.els.scrVertex.x = left;
            bottom = (f32)bottomY;
            quad->vert[2].u.els.scrVertex.y = bottom;
            quad->vert[2].u.els.scrVertex.z = depth;
            quad->vert[3].u.els.scrVertex.x = right;
            quad->vert[3].u.els.scrVertex.y = bottom;
            quad->vert[3].u.els.scrVertex.z = depth;
            quad->vert[0].u.els.recipZ = inv;
            quad->vert[1].u.els.recipZ = inv;
            quad->vert[2].u.els.recipZ = inv;
            quad->vert[3].u.els.recipZ = inv;
        }
    }
}
#pragma opt_propagation on
#pragma opt_loop_invariants reset

// FUN_001d4560
void K_FldFilter_Init()
{
    HCdvd* cdvd;

    if (sFilterFile == NULL)
    {
        sFilterFile = RwCalloc(1, FLDFILTER_FILE_SIZE, rwMEMHINTDUR_GLOBAL);
    }

    cdvd = H_Cdvd_Request("field/FILTER.FLD", HCDVD_FILENORMAL);
    H_Cdvd_ReadSync(cdvd);

    memcpy(sFilterFile, cdvd->request.fileMemory, FLDFILTER_FILE_SIZE);

    H_Cdvd_Destroy(cdvd);

    K_FldFilter_InitQuads(kwlnGetMainCamera());
}

/* measured: K_FldFilter_Main edits 501 -> 195 with opt_loop_invariants on; 183 -> 0 with the file typed as a SFilterRecord pointer
 * indexed directly (retail keeps the record offsets as integers and re-reads the file pointer per cell; a record pointer local
 * caches it), the declaration order, `bytes` zero-initialised in an inner block after the colour maths (its fill sits there in retail)
 * and `k = 0` before the quad address. */
#pragma push
#pragma opt_loop_invariants on
/* Draws the field's colour filter every frame: advances the blend between the previous and the current FILTER.FLD
 * table (sFilterBlend by 1 / duration), sets the sky render states by the table's type (0..3) and draws the 8 x 7
 * grid of quads with each corner's colour, the brightness added to the alpha and, while blending, the previous
 * table's colours mixed in. */
// FUN_001D4610
void K_FldFilter_Main(void)
{
    s32 k;
    f32 blend;
    s32 currentIndex;
    s32 j;
    f32 inverse;
    s32 i;
    s32 previousIndex;

    currentIndex = sFilterCurrent;
    if (currentIndex == 0)
    {
        return;
    }
    blend = sFilterBlend;
    if (blend < 1.0f)
    {
        sFilterBlend = blend + 1.0f / sFilterDuration;
        if (sFilterBlend > 1.0f)
        {
            sFilterBlend = 1.0f;
            sFilterPreviousIndex = currentIndex;
        }
    }
    previousIndex = sFilterPreviousIndex;
    blend = sFilterBlend;
    inverse = 1.0f - blend;
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 0);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, 0);
    RwRenderStateSet(rwRENDERSTATESHADEMODE, 2);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, 0);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, 1);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x71801);
    switch (sFilterFile[currentIndex].type)
    {
    case 0:
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
        break;
    case 1:
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x48);
        break;
    case 2:
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x42);
        break;
    case 3:
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)6);
        break;
    }
    for (i = 0; i < FLDFILTER_GRID_HEIGHT; i++)
    {
        for (j = 0; j < FLDFILTER_GRID_WIDTH; j++)
        {
            s32 w;
            s32 red0, green0, blue0, alpha0;
            s32 red1, green1, blue1, alpha1;
            s32 red2, green2, blue2, alpha2;
            s32 red3, green3, blue3, alpha3;
            FilterQuad* quad;

            w = sFilterFile[currentIndex].colors[i][j];
            red0 = w & 0xff;
            green0 = (w >> 8) & 0xff;
            blue0 = (w >> 16) & 0xff;
            alpha0 = (w >> 24) & 0xff;
            w = sFilterFile[currentIndex].colors[i][j + 1];
            red1 = w & 0xff;
            green1 = (w >> 8) & 0xff;
            blue1 = (w >> 16) & 0xff;
            alpha1 = (w >> 24) & 0xff;
            w = sFilterFile[currentIndex].colors[i + 1][j + 1];
            red2 = w & 0xff;
            green2 = (w >> 8) & 0xff;
            blue2 = (w >> 16) & 0xff;
            alpha2 = (w >> 24) & 0xff;
            w = sFilterFile[currentIndex].colors[i + 1][j];
            red3 = w & 0xff;
            green3 = (w >> 8) & 0xff;
            blue3 = (w >> 16) & 0xff;
            alpha3 = (w >> 24) & 0xff;
            alpha0 += sFilterBrightness;
            alpha1 += sFilterBrightness;
            alpha2 += sFilterBrightness;
            alpha3 += sFilterBrightness;
            if (alpha0 < 0)
            {
                alpha0 = 0;
            }
            if (alpha0 > 255)
            {
                alpha0 = 255;
            }
            if (alpha1 < 0)
            {
                alpha1 = 0;
            }
            if (alpha1 > 255)
            {
                alpha1 = 255;
            }
            if (alpha2 < 0)
            {
                alpha2 = 0;
            }
            if (alpha2 > 255)
            {
                alpha2 = 255;
            }
            if (sFilterBlend < 1.0f)
            {
                s32 sr0, sg0, sb0, sa0;
                s32 sr1, sg1, sb1, sa1;
                s32 sr2, sg2, sb2, sa2;
                s32 sr3, sg3, sb3, sa3;

                w = sFilterFile[previousIndex].colors[i][j];
                sr0 = w & 0xff;
                sg0 = (w >> 8) & 0xff;
                sb0 = (w >> 16) & 0xff;
                sa0 = (w >> 24) & 0xff;
                w = sFilterFile[previousIndex].colors[i][j + 1];
                sr1 = w & 0xff;
                sg1 = (w >> 8) & 0xff;
                sb1 = (w >> 16) & 0xff;
                sa1 = (w >> 24) & 0xff;
                w = sFilterFile[previousIndex].colors[i + 1][j + 1];
                sr2 = w & 0xff;
                sg2 = (w >> 8) & 0xff;
                sb2 = (w >> 16) & 0xff;
                sa2 = (w >> 24) & 0xff;
                w = sFilterFile[previousIndex].colors[i + 1][j];
                sr3 = w & 0xff;
                sg3 = (w >> 8) & 0xff;
                sb3 = (w >> 16) & 0xff;
                sa3 = (w >> 24) & 0xff;
                sa0 += sFilterBrightness;
                sa1 += sFilterBrightness;
                sa2 += sFilterBrightness;
                sa3 += sFilterBrightness;
                if (sa0 < 0)
                {
                    sa0 = 0;
                }
                if (sa0 > 255)
                {
                    sa0 = 255;
                }
                if (sa1 < 0)
                {
                    sa1 = 0;
                }
                if (sa1 > 255)
                {
                    sa1 = 255;
                }
                if (sa2 < 0)
                {
                    sa2 = 0;
                }
                if (sa2 > 255)
                {
                    sa2 = 255;
                }
                red0 = (s32)((f32)red0 * blend + (f32)sr0 * inverse);
                green0 = (s32)((f32)green0 * blend + (f32)sg0 * inverse);
                blue0 = (s32)((f32)blue0 * blend + (f32)sb0 * inverse);
                alpha0 = (s32)((f32)alpha0 * blend + (f32)sa0 * inverse);
                red1 = (s32)((f32)red1 * blend + (f32)sr1 * inverse);
                green1 = (s32)((f32)green1 * blend + (f32)sg1 * inverse);
                blue1 = (s32)((f32)blue1 * blend + (f32)sb1 * inverse);
                alpha1 = (s32)((f32)alpha1 * blend + (f32)sa1 * inverse);
                red2 = (s32)((f32)red2 * blend + (f32)sr2 * inverse);
                green2 = (s32)((f32)green2 * blend + (f32)sg2 * inverse);
                blue2 = (s32)((f32)blue2 * blend + (f32)sb2 * inverse);
                alpha2 = (s32)((f32)alpha2 * blend + (f32)sa2 * inverse);
                red3 = (s32)((f32)red3 * blend + (f32)sr3 * inverse);
                green3 = (s32)((f32)green3 * blend + (f32)sg3 * inverse);
                blue3 = (s32)((f32)blue3 * blend + (f32)sb3 * inverse);
                alpha3 = (s32)((f32)alpha3 * blend + (f32)sa3 * inverse);
            }
            if (sFldFilterAlpha != 255)
            {
                red0 = red0 * sFldFilterAlpha / 255;
                green0 = green0 * sFldFilterAlpha / 255;
                blue0 = blue0 * sFldFilterAlpha / 255;
                alpha0 = alpha0 * sFldFilterAlpha / 255;
                red1 = red1 * sFldFilterAlpha / 255;
                green1 = green1 * sFldFilterAlpha / 255;
                blue1 = blue1 * sFldFilterAlpha / 255;
                alpha1 = alpha1 * sFldFilterAlpha / 255;
                red2 = red2 * sFldFilterAlpha / 255;
                green2 = green2 * sFldFilterAlpha / 255;
                blue2 = blue2 * sFldFilterAlpha / 255;
                alpha2 = alpha2 * sFldFilterAlpha / 255;
                red3 = red3 * sFldFilterAlpha / 255;
                green3 = green3 * sFldFilterAlpha / 255;
                blue3 = blue3 * sFldFilterAlpha / 255;
                alpha3 = alpha3 * sFldFilterAlpha / 255;
            }
            {
                u8 bytes[16] = {0};

                bytes[0] = (u8)red0;
                bytes[1] = (u8)green0;
                bytes[2] = (u8)blue0;
                bytes[3] = (u8)alpha0;
                bytes[4] = (u8)red1;
                bytes[5] = (u8)green1;
                bytes[6] = (u8)blue1;
                bytes[7] = (u8)alpha1;
                bytes[8] = (u8)red3;
                bytes[9] = (u8)green3;
                bytes[10] = (u8)blue3;
                bytes[11] = (u8)alpha3;
                bytes[12] = (u8)red2;
                bytes[13] = (u8)green2;
                bytes[14] = (u8)blue2;
                bytes[15] = (u8)alpha2;
                k = 0;
                quad = &sFilterGrid[i][j];
                while (k < 4)
                {
                    quad->vert[k].u.els.color.r = (f32)bytes[k * 4];
                    quad->vert[k].u.els.color.g = (f32)bytes[k * 4 + 1];
                    quad->vert[k].u.els.color.b = (f32)bytes[k * 4 + 2];
                    quad->vert[k].u.els.color.a = (f32)bytes[k * 4 + 3];
                    k++;
                }
                RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, quad->vert, 4);
            }
        }
    }
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717FB);
}

#pragma pop

// FUN_001d50c0
void fldFilterBeginTransition(s32 index, u32 type, s32 duration)
{
    if (duration == 0)
    {
        sFilterBlend = 1.0f;
        sFilterPreviousIndex = index;
        sFilterDuration = 1.0f;
    }
    else
    {
        sFilterBlend = 0.0f;
        sFilterPreviousIndex = sFilterCurrent;
        sFilterDuration = (f32)duration;
    }
    sFilterCurrent = index;
    sFilterFile[index].type = type;
}

// FUN_001d5130
void K_FldFilter_SetAlpha(u32 alpha)
{
    sFldFilterAlpha = alpha;
}

/* Return the closest camera point to the controlled character. */

/* Index of the camera controller's cameraPoints[9] entry nearest to the hero. */
// FUN_001d5140
s32 FldCamera_FindNearestPathPoint(KwlnTask* cameraTask)
{
    s32 bestIndex;
    FldCamera* work;
    struct
    {
        RwV3d playerPos;
        u8 pad_000c[4];
        RwV3d pointCopy;
    } scratch;
    f32 bestDistance;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 distance;
    f32 pointY;
    f32 pointZ;
    f32 pointX;
    s32 index;

    work = (FldCamera*)cameraTask->workData;
    scratch.playerPos = K_FldFrame_CtlGetPos(work->playerResrc->collisCtlTask);
    scratch.pointCopy = scratch.playerPos;
    bestDistance = 3.4028235e+38f;
    index = 0;
    pointY = scratch.pointCopy.y;
    pointZ = scratch.pointCopy.z;
    pointX = scratch.pointCopy.x;
    for (; index < 9; index++)
    {
        RwV3d* point = &work->cameraPoints[index];

        dx = point->x - pointX;
        dy = point->y - pointY;
        dz = point->z - pointZ;
        distance = sqrtf(dx * dx + dy * dy + dz * dz);
        if (bestDistance > distance)
        {
            bestDistance = distance;
            bestIndex = index;
        }
    }
    return bestIndex;
}
// FUN_001d5220
void* FldCamera_UpdateFieldCameraControlerTask(KwlnTask* cameraTask)
{
    FldCamera* work;

    work = (FldCamera*)cameraTask->workData;
    if (work->playerResrc == NULL)
    {
        return KWLNTASK_CONTINUE;
    }
    switch (work->state)
    {
    case 0:
        switch (work->type)
        {
        case FLDCAMERA_TYPE_FIXED:
        case FLDCAMERA_TYPE_CURVE_4:
            break;
        case FLDCAMERA_TYPE_0:
        case FLDCAMERA_TYPE_TRACK_FRAME:
        case FLDCAMERA_TYPE_5:
        {
            RwV3d playerPos = K_FldFrame_CtlGetPos(work->playerResrc->collisCtlTask);
            RwV3d cameraPos;
            RwV3d delta;
            RwV3d lookPos;
            f32 horizontal;
            f32 excess;
            f32 height;
            s32 moved;

            cameraPos = *K_FldCamera_GetPos(cameraTask);
            moved = 0;
            if (work->type == FLDCAMERA_TYPE_0 || work->type == FLDCAMERA_TYPE_5)
            {
                if (((RwFrame*)kwlnGetMainCamera()->object.object.parent)->object.parent == work->parentFrame)
                {
                    func_004cb590(kwlnGetMainCamera()->object.object.parent);
                    func_004cb420(work->parentFrame, work->frame);
                    func_004cb420(work->frame, kwlnGetMainCamera()->object.object.parent);
                }
            }
            else
            {
                if (((RwFrame*)kwlnGetMainCamera()->object.object.parent)->object.parent != NULL)
                {
                    func_004cb590(kwlnGetMainCamera()->object.object.parent);
                }
                if (work->frame->object.parent != NULL)
                {
                    func_004cb590(work->frame);
                }
                func_004cb420(work->parentFrame, kwlnGetMainCamera()->object.object.parent);
            }
            playerPos.x += work->posOffset.x;
            playerPos.y += work->posOffset.y;
            playerPos.z += work->posOffset.z;
            delta.x = playerPos.x - cameraPos.x;
            delta.y = playerPos.y - cameraPos.y;
            delta.z = playerPos.z - cameraPos.z;
            height = delta.y;
            /* measured: rwSqrt (sqrt.s into $f2, the zero in $f1) 0 edits at this site, libm sqrtf exchanges the two registers */
            rwSqrt(&horizontal, delta.x * delta.x + delta.z * delta.z);
            if (!(horizontal <= work->xzDeadZone))
            {
                excess = horizontal - work->xzDeadZone;
                delta.y = 0.0f;
                RwV3dNormalize(&delta, &delta);
                delta.x *= excess;
                delta.y *= excess;
                delta.z *= excess;
                RwFrameTranslate(work->frame, &delta, rwCOMBINEPOSTCONCAT);
                moved = 1;
            }
            delta.y = height;
            if (height < 0.0f)
            {
                height *= -1.0f;
            }
            if (!(height <= work->yDeadZone / 2.0f))
            {
                excess = height - work->yDeadZone / 2.0f;
                delta.x = 0.0f;
                delta.z = 0.0f;
                if (delta.y < 0.0f)
                {
                    delta.y = -excess;
                }
                else
                {
                    delta.y = excess;
                }
                RwFrameTranslate(work->frame, &delta, rwCOMBINEPOSTCONCAT);
                moved = 1;
            }
            if (moved == 1 && work->type == FLDCAMERA_TYPE_TRACK_FRAME)
            {
                RwCamera* camera;

                lookPos = ((RwFrame*)kwlnGetMainCamera()->object.object.parent)->modelling.pos;
                camera = kwlnGetMainCamera();
                K_CameraLookAtBasis(camera, &lookPos, K_FldCamera_GetPos(cameraTask), NULL);
            }
            break;
        }
        case FLDCAMERA_TYPE_CURVE_3:
        {
            RwV3d playerPos = K_FldFrame_CtlGetPos(work->playerResrc->collisCtlTask);
            RwV3d dir;
            f32 weight;
            f32 dy;
            f32 dx;
            f32 dz;
            f32 vx;
            f32 vy;
            f32 vz;
            f32 cx;
            f32 cy;
            f32 cz;
            f32 along;
            f32 dirLength;
            f32 moveLength;
            f32 ratio;
            f32 segmentBias;
            s32 index;
            s32 lower;
            s32 upper;

            index = FldCamera_FindNearestPathPoint(cameraTask);
            if (K_Field_Get()->rcRes[0]->curve != NULL)
            {
                lower = index - 1;
                if (lower < 0)
                {
                    lower = 0;
                }
                upper = index + 1;
                if (upper > 8)
                {
                    upper = 8;
                }
                dx = work->cameraPoints[upper].x - work->cameraPoints[lower].x;
                dir.x = dx;
                dy = work->cameraPoints[upper].y - work->cameraPoints[lower].y;
                dir.y = dy;
                dz = work->cameraPoints[upper].z - work->cameraPoints[lower].z;
                dir.z = dz;
                /* vx/vy/vz first hold the offset from the segment start to the player (separate locals for it: 9 edits, the
                 * subtractions then follow the dot product's operand order) and then the offset from the start to the
                 * closest point; retail stores dir twice: 0x001d5678-0x001d5688 right after the differences and again at
                 * 0x001d56f4-0x001d56fc after the closest point. */
                vx = work->cameraPoints[lower].x - playerPos.x;
                vy = work->cameraPoints[lower].y - playerPos.y;
                vz = work->cameraPoints[lower].z - playerPos.z;
                along = -(vx * dx + vy * dy + vz * dz) / (dx * dx + dy * dy + dz * dz);
                cx = work->cameraPoints[lower].x + dx * along;
                cy = work->cameraPoints[lower].y + dy * along;
                cz = work->cameraPoints[lower].z + dz * along;
                dir.x = dx;
                dir.y = dy;
                dir.z = dz;
                vx = cx - work->cameraPoints[lower].x;
                vy = cy - work->cameraPoints[lower].y;
                vz = cz - work->cameraPoints[lower].z;
                dirLength = sqrtf(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
                moveLength = sqrtf(vx * vx + vy * vy + vz * vz);
                ratio = moveLength / dirLength;
                printf("%f %f %f  %f\n", dirLength, moveLength, ratio, dx * vx + dy * vy + dz * vz);
                if (dir.x * vx + dir.y * vy + dir.z * vz < 0.0f)
                {
                    weight = 0.0f;
                }
                else
                {
                    weight = ratio;
                }
                if (!(weight <= 1.0f))
                {
                    weight = 1.0f;
                }
                if (weight < 0.0f)
                {
                    weight = 0.0f;
                }
                weight = weight * 0.25f;
                printf("%f\n", weight);
                segmentBias = 0.125f * (f32)lower;
                weight = weight + segmentBias;
                printf("%f\n", segmentBias);
                printf("%f\n", weight);
                if (!(weight <= 1.0f))
                {
                    weight = 1.0f;
                }
                if (weight < 0.0f)
                {
                    weight = 0.0f;
                }
                FUN_0048d480(K_Field_Get()->rcRes[0]->curve, SPLINE_TIME_LINEAR, weight, &dir, NULL);
                K_Draw_SetPointCenter(work->pointTask0, &dir);
                K_Draw_SetPointCenter(work->pointTask1, &work->cameraPoints[lower]);
                K_Draw_SetPointCenter(work->pointTask2, &work->cameraPoints[upper]);
            }
            break;
        }
        }
        {
            RwV3d center;

            K_Draw_SetCylinderDrawEnabled(cameraTask->child, (work->flags & FLDCAMERA_FLAG_DRAWDEADZONE) != 0);
            center = *K_FldCamera_GetPos(cameraTask);
            K_Draw_SetCylinderCenter(cameraTask->child, &center);
            K_Draw_SetCylinderRadius(cameraTask->child, work->xzDeadZone);
            K_Draw_SetCylinderHeight(cameraTask->child, work->yDeadZone);
        }
        break;
    case 1:
        break;
    }
    return KWLNTASK_CONTINUE;
}

// FUN_001d59e0
void FldCamera_DestroyFieldCameraControlerTask(KwlnTask* cameraTask)
{
    FldCamera* work;

    work = (FldCamera*)cameraTask->workData;
    if (((RwFrame*)kwlnGetMainCamera()->object.object.parent)->object.parent != NULL)
    {
        func_004cb590((RwFrame*)kwlnGetMainCamera()->object.object.parent);
    }
    if (work->frame->object.parent != NULL)
    {
        func_004cb590(work->frame);
    }
    FUN_004caf80(work->frame);
    func_004cb420(work->parentFrame, kwlnGetMainCamera()->object.object.parent);
    RwFree(cameraTask->workData);
}

// W419 rejected probes (verify.py; nd/object/window and nd/object rate):
// K_FldFilter_InitQuads dependent rightOffset expression: 16/252/256 (0.0635) -> 78/244/256 (0.3197).
// K_FldFilter_Main stateFunc/vertices declaration swap: 1769/2732/2736 (0.6475) -> 1769/2732/2736 (no change).
// filter camera task state guard: 1230/1656/1984 (0.7428) -> 1232/1672/1984 (0.7368); aggregate-line local: 1254/1716/1984 (0.7308); both rejected.
// W420 state guard reconstruction: 1230/1656/1984 (0.7428) -> 1244/1680/1984 (0.7405), verified rate improvement.
/* W421 K_FldFilter_InitQuads probes: top/bottom materialization order
 * nd24/object252/window256 (0.095238); float declaration order
 * nd17/252/256 (0.067460); float locals first nd31/252/256 (0.123016);
 * integer declaration order stayed nd16/252/256 (0.063492). */

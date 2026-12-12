
#include "Graphics/Effect/eff_afterTypes.h"

#include "rw/rwplcore.h"
#include "rw/rpworldTypes.h"
#include "Kosaka/k_vpad.h"
#include "include_asm.h"
#include "Kosaka/Field/k_fldFrame.h"
#include "Kosaka/k_draw.h"
#include "Kosaka/k_support.h"
#include "Kosaka/Field/k_field.h"
#include "Kosaka/Field/k_fldCamera.h"
#include "Kosaka/Field/k_event.h"
#include "Kosaka/Field/k_fldrc.h"
#include "Kosaka/Field/k_sceneDraw.h"
#include "Kosaka/k_lbox.h"
#include "Scene/mt_scene.h"
#include "Scene/resrcManager.h"
#include "Kernel/Kwln/kwln.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Graphics/Model/mdlManager.h"
#include "Main/g_data.h"
#include "h_pad.h"
#include "libm.h"
#include "Utils.h"
#include "h_cdvd.h"
#include "Kosaka/Field/k_fieldRuntime.h"
#include "Main/Battle/Result/br_root.h"
#include "Main/Battle/Data/datUnit.h"
#include "pcId.h"
#include "g_flags.h"
#include "Graphics/Effect/effAfterIds.h"
#include "Graphics/Model/mdlEffectIds.h"

#pragma pack(push)
#pragma pack(2)
typedef struct RuntimeDurationCommand {
    u16 opcode;
    u32 duration;
} RuntimeDurationCommand;
#pragma pack(pop)
typedef union RuntimeDurationWord { /* packed: lw 0x4c($sp) at 0x1ebbd8; sh .halves at 0x1ebb50 (effAfterRunCommands) */
    u32 value;
    u16 halves[2];
} RuntimeDurationWord;
extern s32 func_004c3880(void* matrix);
#include "libc.h"
#include "rwEngineCalls.h"
#include "Graphics/Effect/eff_afpack.h"
#include "../src/Graphics/Effect/eff_after_geometry.inc"
#include "Graphics/Effect/eff_after.h"
#define FIELD_RUNTIME_PRIMARY_ALLOCATOR RwMalloc
typedef struct RuntimeSurfaceQueue
{
    RuntimeRibbonConfig* config; // 0x00
    u32 pad_0004;
    s32 count;
    s32 cursor;
    RwV3d* vectors[2];    // 0x10. Sampled positions and normals
    RwV3d* offsets[2][2]; // 0x18. Per vector set, the two offset rings
} RuntimeSurfaceQueue;
extern void effAfterQueueSectionOffsets(RuntimeSurfaceQueue* queue, s32 section);
extern void effAfterGetBlendedColor(const RuntimeWork* work, s32 channel, f32 amount,
                          RwRGBA* output);
/* Allocates the sampled path storage of one trail: three vector arrays and a matrix in one block, with columnCount /
 * rowCount, colour 0xffffffff and flags 3. */
// Provisional name: 'PathWork' is the noun of the tree's own struct RuntimePathWork (a Runtime* placeholder-grade name): the body allocates the sampled-path storage of one trail (three vector arrays and a matrix in one block) for effAfterInitTrail
// FUN_001E7CE0
RuntimePathWork* effAfterCreatePathWork(u32 columns, u32 rows)
{
    RuntimePathWork* work;
    u8* block;
    u8* cursor;
    u32 firstSize;
    u32 secondSize;
    u32 size;

    firstSize = columns * 0x18;
    secondSize = (columns + 1) * 0x0c;
    size = (rows + 1) * 0x24;
    size += firstSize;
    size += secondSize;
    block = (u8*)FIELD_RUNTIME_PRIMARY_ALLOCATOR(size, 0x40000);
    work = (RuntimePathWork*)block;

    cursor = block + sizeof(RuntimePathWork);
    work->firstVectors = (RwV3d*)cursor;
    cursor += firstSize;
    work->secondVectors = (RwV3d*)cursor;
    cursor += secondSize;
    work->thirdVectors = (RwV3d*)cursor;

    work->matrix = RwMatrixCreate();
    work->flags = 0;
    work->unused001c = 0;
    work->columnCount = columns;
    work->rowCount = rows;
    work->color[0] = 0xff;
    work->color[1] = 0xff;
    work->color[2] = 0xff;
    work->color[3] = 0xff;
    work->flags |= 1;
    work->flags |= 2;
    return work;
}

// Provisional name: 'PathWork' follows the struct RuntimePathWork (see effAfterCreatePathWork): the body destroys the work's matrix and frees the block
// FUN_001E7DE0
void effAfterDestroyPathWork(RuntimePathWork* work)
{
    RwMatrixDestroy(work->matrix);
    RwFree(work);
}

/* Measured: preserve the sum before the scale load and fused accumulation (nd 43 -> 0). */
#pragma push
#pragma opt_propagation off
// FUN_001E7E30
f32 effAfterGetSegmentLength(const RuntimeDistanceWork* work, s32 index)
{
    s32 firstIndex;
    s32 nextIndex;
    RwV3d delta;
    f32 total;
    f32 result;
    f32 length;
    RuntimeDistanceConfig* config;
    f32 sum;

    firstIndex = effAfterHistoryIndex((const RuntimeWork*)work, index);
    nextIndex = effAfterHistoryIndex((const RuntimeWork*)work, index + 1);
    total = 0.0f;

    delta.x = work->firstVectors[nextIndex].x -
              work->firstVectors[firstIndex].x;
    delta.y = work->firstVectors[nextIndex].y -
              work->firstVectors[firstIndex].y;
    delta.z = work->firstVectors[nextIndex].z -
              work->firstVectors[firstIndex].z;
    total += RwV3dLength(&delta);

    delta.x = work->secondVectors[nextIndex].x -
              work->secondVectors[firstIndex].x;
    delta.y = work->secondVectors[nextIndex].y -
              work->secondVectors[firstIndex].y;
    delta.z = work->secondVectors[nextIndex].z -
              work->secondVectors[firstIndex].z;
    length = RwV3dLength(&delta);
    sum = total + length;
    /* Retail starts the scaled sum at zero (ADDA.S), then accumulates with MADD.S. */
    result = 0.0f;
    config = work->config[0];
    result += sum * config->scale;
    return result;
}
#pragma pop
#pragma opt_propagation reset

/* Maps a normalised distance along the after-image trail to a segment index and the fraction inside it: sums the
 * segment lengths (both edges, scaled), walks the ring-buffer sections accumulating each share until the distance is
 * passed, and asserts on a zero-length section. */
// FUN_001E7F90
void effAfterSectionFraction(const RuntimeDistanceWork* queue, f32 distance, u32* outSection,
                   f32* outFraction)
{
    RwV3d leadingDelta;
    RwV3d trailingDelta;
    u8* vectorBase;
    RwV3d* nextSample;
    RwV3d* firstSample;
    s32 firstOffset;
    s32 nextOffset;
    s32 leadingIndex;
    s32 trailingIndex;
    s32 firstIndex;
    s32 nextIndex;
    s32 totalIndex;
    s32 currentSection;
    f32 previous;
    f32 cumulative;
    f32 total;
    f32 scaledLength;
    f32 sectionLength;
    f32 nextX;
    f32 targetDistance = distance;
    total = 0.0f;
    for (totalIndex = 0; totalIndex < queue->count - 1; totalIndex++)
    {
        total += effAfterGetSegmentLength(queue, totalIndex);
    }

    if (total <= 0.0f)
    {
        *outSection = 0;
        *outFraction = 0.0f;
        return;
    }

    currentSection = 0;
    while (currentSection < queue->count - 1)
    {

        cumulative = 0.0f;
        for (leadingIndex = 0; leadingIndex < currentSection + 1;
             leadingIndex++)
        {
            firstIndex = effAfterHistoryIndex((const RuntimeWork*)queue, leadingIndex);
            nextIndex =
                effAfterHistoryIndex((const RuntimeWork*)queue, leadingIndex + 1);
            sectionLength = 0.0f;
            vectorBase = (u8*)queue->firstVectors;
            firstOffset = firstIndex * sizeof(RwV3d);
            nextOffset = nextIndex * sizeof(RwV3d);
            nextSample = (RwV3d*)(vectorBase + nextOffset);
            nextX = nextSample->x;
            firstSample = (RwV3d*)(vectorBase + firstOffset);
            leadingDelta.x = nextX - firstSample->x;
            leadingDelta.y = nextSample->y - firstSample->y;
            leadingDelta.z = nextSample->z - firstSample->z;
            sectionLength += RwV3dLength(&leadingDelta);

            vectorBase = (u8*)queue->secondVectors;
            nextSample = (RwV3d*)(vectorBase + nextOffset);
            nextX = nextSample->x;
            firstSample = (RwV3d*)(vectorBase + firstOffset);
            leadingDelta.x = nextX - firstSample->x;
            leadingDelta.y = nextSample->y - firstSample->y;
            leadingDelta.z = nextSample->z - firstSample->z;
            sectionLength += RwV3dLength(&leadingDelta);
            scaledLength = 0.0f;
            scaledLength +=
                sectionLength *
                queue->config[0]->scale;
            cumulative += scaledLength / total;
        }
        if (targetDistance < cumulative)
        {
            break;
        }
        currentSection++;
    }

    if (currentSection == 0)
    {
        previous = 0.0f;
    }
    else
    {
        previous = 0.0f;
        for (trailingIndex = 0; trailingIndex < currentSection;
             trailingIndex++)
        {
            firstIndex = effAfterHistoryIndex((const RuntimeWork*)queue, trailingIndex);
            nextIndex =
                effAfterHistoryIndex((const RuntimeWork*)queue, trailingIndex + 1);
            sectionLength = 0.0f;
            vectorBase = (u8*)queue->firstVectors;
            firstOffset = firstIndex * sizeof(RwV3d);
            nextOffset = nextIndex * sizeof(RwV3d);
            nextSample = (RwV3d*)(vectorBase + nextOffset);
            nextX = nextSample->x;
            firstSample = (RwV3d*)(vectorBase + firstOffset);
            trailingDelta.x = nextX - firstSample->x;
            trailingDelta.y = nextSample->y - firstSample->y;
            trailingDelta.z = nextSample->z - firstSample->z;
            sectionLength += RwV3dLength(&trailingDelta);
            vectorBase = (u8*)queue->secondVectors;

            nextSample = (RwV3d*)(vectorBase + nextOffset);
            nextX = nextSample->x;
            firstSample = (RwV3d*)(vectorBase + firstOffset);
            trailingDelta.x = nextX - firstSample->x;
            trailingDelta.y = nextSample->y - firstSample->y;
            trailingDelta.z = nextSample->z - firstSample->z;
            sectionLength += RwV3dLength(&trailingDelta);
            scaledLength = 0.0f;
            scaledLength +=
                sectionLength *
                queue->config[0]->scale;
            previous += scaledLength / total;
        }
    }

    *outSection = currentSection;
    sectionLength = cumulative - previous;
    if (sectionLength <= 0.0f)
    {
        K_Assert("eff_after.c", 0x81);
    }
    *outFraction = (targetDistance - previous) / sectionLength;
}

// FUN_001E8330. Translate a logical sample index into the ring buffer.
s32 effAfterHistoryIndex(const RuntimeWork* work, s32 index)
{
    s32 result;

    result = (s32)work->state - 1 - index;
    if (result < 0)
    {
        result += (s32)work->completedFlags;
    }
    return result;
}


/* Builds the unit direction in which one ribbon edge (`side` 0 / 1) is offset sideways at a trail section: takes the
 * edge samples of the section and the next one from the ring buffer, crosses the forward and side vectors (the order
 * depends on the side) into an in-plane axis, scales it by its dot product with the section's frame vector (computed
 * by the helper called first, so the axis follows that vector's orientation) and normalises it; asserts on fewer than
 * two samples. */
// FUN_001E8360
void effAfterSideAxis(void* queue, s32 section, s32 side, RwV3d* outDirection)
{
    typedef struct RuntimeSurfaceWork
    {
        void* config;
        u32 state;
        s32 count;
        s32 cursor;
        RwV3d* vectors[2];
    } RuntimeSurfaceWork;

    RuntimeSurfaceWork* data;
    RwV3d* points[2][2];
    RwV3d sideDelta;
    RwV3d forward;
    RwV3d normal;
    RwV3d axis;
    RwV3d frameNormal;
    RwV3d* point;
    RwV3d** pointRow;
    s32 firstIndex;
    u32 selected;
    u32 other;
    f32 projection;

    data = queue;
    if (data->count < 2)
    {
        K_Assert("eff_after.c", 0xad);
    }

    if (section == data->count - 1)
    {
        s32 secondIndex;
        secondIndex = data->cursor - 1 - section;
        if (secondIndex < 0)
        {
            secondIndex += data->count;
        }
        firstIndex = data->cursor - section;
        if (firstIndex < 0)
        {
            firstIndex += data->count;
        }

        effAfterFrameNormal(queue, section, &frameNormal);
        points[0][0] = &data->vectors[(other = side & 1)][secondIndex];
        selected = (side + 1) & 1;
        points[0][1] = &data->vectors[selected][secondIndex];
        points[1][0] = &data->vectors[other][firstIndex];
        points[1][1] = &data->vectors[selected][firstIndex];

        pointRow = points[other];
        point = pointRow[selected];
        sideDelta.x = point->x - points[0][0]->x;
        sideDelta.y = point->y - points[0][0]->y;
        sideDelta.z = point->z - points[0][0]->z;
        RwV3dNormalize(&sideDelta, &sideDelta);

        pointRow = points[selected];
        point = pointRow[other];
        projection = point->x;
        forward.x = projection - points[0][0]->x;
        forward.y = point->y - points[0][0]->y;
        forward.z = point->z - points[0][0]->z;
        RwV3dNormalize(&forward, &forward);

        normal.x = sideDelta.y * forward.z - sideDelta.z * forward.y;
        normal.y = sideDelta.z * forward.x - sideDelta.x * forward.z;
        normal.z = sideDelta.x * forward.y - sideDelta.y * forward.x;
        RwV3dNormalize(&normal, &normal);

        switch (side)
        {
        case 0:
            axis.x = normal.y * sideDelta.z - normal.z * sideDelta.y;
            axis.y = normal.z * sideDelta.x - normal.x * sideDelta.z;
            axis.z = normal.x * sideDelta.y - normal.y * sideDelta.x;
            break;
        case 1:
            axis.x = forward.y * normal.z - forward.z * normal.y;
            axis.y = forward.z * normal.x - forward.x * normal.z;
            axis.z = forward.x * normal.y - forward.y * normal.x;
            break;
        }

        projection =
            axis.x * frameNormal.x + axis.y * frameNormal.y + axis.z * frameNormal.z;
        axis.x *= projection;
        axis.y *= projection;
        axis.z *= projection;
        RwV3dNormalize(outDirection, &axis);
    }
    else
    {
        s32 secondIndex;
        secondIndex = data->cursor - 1 - section;
        if (secondIndex < 0)
        {
            secondIndex += data->count;
        }
        firstIndex = -2 - section;
        firstIndex += data->cursor;
        if (firstIndex < 0)
        {
            firstIndex += data->count;
        }

        effAfterFrameNormal(queue, section, &frameNormal);
        points[0][0] = &data->vectors[(other = side & 1)][secondIndex];
        selected = (side + 1) & 1;
        points[0][1] = &data->vectors[selected][secondIndex];
        points[1][0] = &data->vectors[other][firstIndex];
        points[1][1] = &data->vectors[selected][firstIndex];

        pointRow = points[other];
        point = pointRow[selected];
        sideDelta.x = point->x - points[0][0]->x;
        sideDelta.y = point->y - points[0][0]->y;
        sideDelta.z = point->z - points[0][0]->z;
        RwV3dNormalize(&sideDelta, &sideDelta);

        pointRow = points[selected];
        point = pointRow[other];
        projection = point->x;
        forward.x = projection - points[0][0]->x;
        forward.y = point->y - points[0][0]->y;
        forward.z = point->z - points[0][0]->z;
        RwV3dNormalize(&forward, &forward);

        normal.x = sideDelta.y * forward.z - sideDelta.z * forward.y;
        normal.y = sideDelta.z * forward.x - sideDelta.x * forward.z;
        normal.z = sideDelta.x * forward.y - sideDelta.y * forward.x;
        RwV3dNormalize(&normal, &normal);

        switch (side)
        {
        case 0:
            axis.x = sideDelta.y * normal.z - sideDelta.z * normal.y;
            axis.y = sideDelta.z * normal.x - sideDelta.x * normal.z;
            axis.z = sideDelta.x * normal.y - sideDelta.y * normal.x;
            break;
        case 1:
            axis.x = normal.y * forward.z - normal.z * forward.y;
            axis.y = normal.z * forward.x - normal.x * forward.z;
            axis.z = normal.x * forward.y - normal.y * forward.x;
            break;
        }

        projection =
            axis.x * frameNormal.x + axis.y * frameNormal.y + axis.z * frameNormal.z;
        axis.x *= projection;
        axis.y *= projection;
        axis.z *= projection;
        RwV3dNormalize(outDirection, &axis);
    }
}

/* Computes the frame vector of one trail section: N = normalised cross product of the across-ribbon edge vectors
 * (second ring minus first ring) of the section's two newest samples, then the newest edge vector crossed with N, in
 * one order or the other depending on which edge ring moved further (a direction in the ribbon surface, perpendicular
 * to the edge); asserts on fewer than two samples. Used by the side-axis code as a sign reference. */
// Provisional name: role read from the body and callers (Surface normal of one section of the after-image ribbon)
// FUN_001E88F0
void effAfterFrameNormal(RuntimeWork* work, s32 section, RwV3d* output)
{
    typedef struct RuntimeFrameWork
    {
        void* config;
        u32 state;
        s32 count;
        s32 cursor;
        RwV3d* firstVectors;
        RwV3d* secondVectors;
    } RuntimeFrameWork;

    RuntimeFrameWork* data;
    RwV3d* firstLeading;
    RwV3d* firstTrailing;
    RwV3d* secondLeading;
    RwV3d* secondTrailing;
    RwV3d leadingDelta;
    RwV3d secondSide;
    RwV3d normal;
    s32 firstIndex;
    f32 leadingLength;
    f32 trailingLength;

    data = (RuntimeFrameWork*)work;
    if (data->count < 2)
    {
        K_Assert("eff_after.c", 0xfa);
    }

    if (section == data->count - 1)
    {
        s32 secondIndex;
        firstIndex = data->cursor - 1 - section;
        if (firstIndex < 0)
        {
            firstIndex += data->count;
        }
        firstLeading = &data->firstVectors[firstIndex];
        firstTrailing = &data->secondVectors[firstIndex];

        secondIndex = data->cursor - section;
        if (secondIndex < 0)
        {
            secondIndex += data->count;
        }
        secondLeading = &data->firstVectors[secondIndex];
        secondTrailing = &data->secondVectors[secondIndex];

        leadingDelta.x = firstLeading->x - secondLeading->x;
        leadingDelta.y = firstLeading->y - secondLeading->y;
        leadingDelta.z = firstLeading->z - secondLeading->z;
        leadingLength = RwV3dLength(&leadingDelta);

        leadingDelta.x = firstTrailing->x - secondTrailing->x;
        leadingDelta.y = firstTrailing->y - secondTrailing->y;
        leadingDelta.z = firstTrailing->z - secondTrailing->z;
        trailingLength = RwV3dLength(&leadingDelta);

        leadingDelta.x = firstTrailing->x - firstLeading->x;
        leadingDelta.y = firstTrailing->y - firstLeading->y;
        leadingDelta.z = firstTrailing->z - firstLeading->z;
        RwV3dNormalize(&leadingDelta, &leadingDelta);

        secondSide.x = secondTrailing->x - secondLeading->x;
        secondSide.y = secondTrailing->y - secondLeading->y;
        secondSide.z = secondTrailing->z - secondLeading->z;
        RwV3dNormalize(&secondSide, &secondSide);

        normal.x = leadingDelta.y * secondSide.z - leadingDelta.z * secondSide.y;
        normal.y = leadingDelta.z * secondSide.x - leadingDelta.x * secondSide.z;
        normal.z = leadingDelta.x * secondSide.y - leadingDelta.y * secondSide.x;
        RwV3dNormalize(&normal, &normal);

        *output = normal;
        if (!(leadingLength <= trailingLength))
        {
            output->x = leadingDelta.y * normal.z - leadingDelta.z * normal.y;
            output->y = leadingDelta.z * normal.x - leadingDelta.x * normal.z;
            output->z = leadingDelta.x * normal.y - leadingDelta.y * normal.x;
        }
        else
        {
            output->x = normal.y * leadingDelta.z - normal.z * leadingDelta.y;
            output->y = normal.z * leadingDelta.x - normal.x * leadingDelta.z;
            output->z = normal.x * leadingDelta.y - normal.y * leadingDelta.x;
        }
    }
    else
    {
        s32 secondIndex;
        firstIndex = data->cursor - 1 - section;
        if (firstIndex < 0)
        {
            firstIndex += data->count;
        }
        firstLeading = &data->firstVectors[firstIndex];
        firstTrailing = &data->secondVectors[firstIndex];

        secondIndex = -2 - section;
        secondIndex += data->cursor;
        if (secondIndex < 0)
        {
            secondIndex += data->count;
        }
        secondLeading = &data->firstVectors[secondIndex];
        secondTrailing = &data->secondVectors[secondIndex];

        leadingDelta.x = firstLeading->x - secondLeading->x;
        leadingDelta.y = firstLeading->y - secondLeading->y;
        leadingDelta.z = firstLeading->z - secondLeading->z;
        leadingLength = RwV3dLength(&leadingDelta);

        leadingDelta.x = firstTrailing->x - secondTrailing->x;
        leadingDelta.y = firstTrailing->y - secondTrailing->y;
        leadingDelta.z = firstTrailing->z - secondTrailing->z;
        trailingLength = RwV3dLength(&leadingDelta);

        leadingDelta.x = firstTrailing->x - firstLeading->x;
        leadingDelta.y = firstTrailing->y - firstLeading->y;
        leadingDelta.z = firstTrailing->z - firstLeading->z;
        RwV3dNormalize(&leadingDelta, &leadingDelta);

        secondSide.x = secondTrailing->x - secondLeading->x;
        secondSide.y = secondTrailing->y - secondLeading->y;
        secondSide.z = secondTrailing->z - secondLeading->z;
        RwV3dNormalize(&secondSide, &secondSide);

        normal.x = secondSide.y * leadingDelta.z - secondSide.z * leadingDelta.y;
        normal.y = secondSide.z * leadingDelta.x - secondSide.x * leadingDelta.z;
        normal.z = secondSide.x * leadingDelta.y - secondSide.y * leadingDelta.x;
        RwV3dNormalize(&normal, &normal);

        *output = normal;
        if (!(leadingLength <= trailingLength))
        {
            output->x = leadingDelta.y * normal.z - leadingDelta.z * normal.y;
            output->y = leadingDelta.z * normal.x - leadingDelta.x * normal.z;
            output->z = leadingDelta.x * normal.y - leadingDelta.y * normal.x;
        }
        else
        {
            output->x = normal.y * leadingDelta.z - normal.z * leadingDelta.y;
            output->y = normal.z * leadingDelta.x - normal.x * leadingDelta.z;
            output->z = normal.x * leadingDelta.y - normal.y * leadingDelta.x;
        }
    }
}

#pragma push
/* measured: effAfterCreateRibbon nd 284 -> 219 -> 0 with opt_loop_invariants on (retail hoists the section-count loads out of the build loops). */
#pragma opt_loop_invariants on
/* Create the ribbon geometry of an afterimage trail: allocate the vertex / index storage for the configured number of
 * sections and initialise the queue and the path samples. */
// FUN_001E8E80. Build the ribbon geometry: index, color and texture coordinates for the queue layout.
void* effAfterCreateRibbon(RuntimeWork* work, void* ribbonMaterial)
{
    RuntimeInterpolation* queue;
    RuntimeRibbonConfig* cfg;
    RwSphere bounds;
    RpGeometry* geometry;
    RpTriangle* triangle;
    RpTriangle* firstStripTriangle;
    RpTriangle* secondStripTriangle;
    RpTriangle* attributeTriangle;
    RwRGBA* color;
    RwV2d* uv;
    s32 vertexCount;
    s32 triangleCount;
    u32 flags;
    s32 sections;
    s32 lastIndex;
    s32 v;
    s32 i;
    f32 t;
    f32 denominator;

    queue = (RuntimeInterpolation*)work;
    flags = 0x4a;
    if ((((RuntimeInterpolation*)work)->config->material->flags & AFTER_RIBBON_TEXTURED) != 0)
    {
        flags |= 4;
    }
    triangleCount = 0;
    vertexCount = 0;
    switch (queue->mode)
    {
    case AFTER_RIBBON_STRIP:
        sections = queue->config->sectionCount;
        triangleCount = (sections - 1) * 2 + 1;
        vertexCount = sections * 2 + 1;
        break;
    case AFTER_RIBBON_TRIPLE:
        sections = queue->config->sectionCount;
        triangleCount = sections * 4 + 4;
        vertexCount = sections * 3 + 6;
        break;
    case AFTER_RIBBON_LAYOUT_2:
        sections = queue->config->sectionCount;
        triangleCount = sections * 4 + 4;
        vertexCount = sections * 3 + 6;
        break;
    }
    geometry = func_00493710(vertexCount, triangleCount, flags);
    triangle = geometry->triangles;
    switch (queue->mode)
    {
    case AFTER_RIBBON_STRIP:
        for (i = 0; i < queue->config->sectionCount - 1; i++)
        {
            s32 next;
            s32 mid;

            v = i * 2;
            next = v + 2;
            mid = v + 1;
            func_00493210(geometry, &triangle[0], v, mid, next);
            func_00493210(geometry, &triangle[1], mid, v + 3, next);
            triangle += 2;
        }
        v = i * 2;
        func_00493210(geometry, &triangle[0], v, v + 1, v + 2);
        break;
    case AFTER_RIBBON_TRIPLE:
    {
        s32 section;
        u16 stripVertex;

        firstStripTriangle = triangle;
        func_00493210(geometry, &firstStripTriangle[0], 0, 3, 2);
        func_00493210(geometry, &firstStripTriangle[1], 2, 4, 1);
        firstStripTriangle += 2;
        stripVertex = 2;
        for (section = 0; section < queue->config->sectionCount; section++)
        {
            s32 base;
            s32 next;
            s32 a;
            s32 b;

            base = stripVertex;
            next = base + 3;
            a = base + 1;
            func_00493210(geometry, &firstStripTriangle[0], stripVertex, a, next);
            b = base + 2;
            func_00493210(geometry, &firstStripTriangle[1], stripVertex, next, b);
            func_00493210(geometry, &firstStripTriangle[2], a, base + 4, next);
            func_00493210(geometry, &firstStripTriangle[3], b, next, base + 5);
            firstStripTriangle += 4;
            stripVertex += 3;
        }
        {
            s32 base;
            s32 next;

            base = stripVertex;
            next = base + 3;
            func_00493210(geometry, &firstStripTriangle[0], stripVertex, base + 1, next);
            func_00493210(geometry, &firstStripTriangle[1], stripVertex, next, base + 2);
        }
    }
    break;
    case AFTER_RIBBON_LAYOUT_2:
    {
        s32 section;
        u16 stripVertex;

        secondStripTriangle = triangle;
        func_00493210(geometry, &secondStripTriangle[0], 0, 3, 2);
        func_00493210(geometry, &secondStripTriangle[1], 2, 4, 1);
        secondStripTriangle += 2;
        stripVertex = 2;
        for (section = 0; section < queue->config->sectionCount; section++)
        {
            s32 base;
            s32 next;
            s32 a;
            s32 b;

            base = stripVertex;
            next = base + 3;
            a = base + 1;
            func_00493210(geometry, &secondStripTriangle[0], stripVertex, a, next);
            b = base + 2;
            func_00493210(geometry, &secondStripTriangle[1], stripVertex, next, b);
            func_00493210(geometry, &secondStripTriangle[2], a, base + 4, next);
            func_00493210(geometry, &secondStripTriangle[3], b, next, base + 5);
            secondStripTriangle += 4;
            stripVertex += 3;
        }
        {
            s32 base;
            s32 next;

            base = stripVertex;
            next = base + 3;
            func_00493210(geometry, &secondStripTriangle[0], stripVertex, base + 1, next);
            func_00493210(geometry, &secondStripTriangle[1], stripVertex, next, base + 2);
        }
    }
    break;
    }
    {
        s32 index;

        attributeTriangle = geometry->triangles;
        for (index = 0; index < triangleCount;)
        {
            func_00493230(geometry, attributeTriangle, ribbonMaterial);
            index++;
            attributeTriangle++;
        }
        switch (queue->mode)
        {
        case AFTER_RIBBON_STRIP:
            color = geometry->preLitLum;
            for (index = 0; index < queue->config->sectionCount;)
            {
                if (index == 0)
                {
                    t = (f32)index / (f32)(queue->config->sectionCount - 1);
                }
                else
                {
                    t = ((f32)index - 0.5f) / (f32)(queue->config->sectionCount - 1);
                }
                effAfterGetBlendedColor(work, 0, t, color);
                index++;
                color += 2;
            }
            effAfterGetBlendedColor(work, 0, 1.0f, color);
            {
                s32 rightIndex;
                RwRGBA* rightColor;

                rightColor = geometry->preLitLum + 1;
                for (rightIndex = 0; rightIndex < queue->config->sectionCount;)
                {
                    t = (f32)rightIndex / (f32)(queue->config->sectionCount - 1);
                    effAfterGetBlendedColor(work, 1, t, rightColor);
                    rightIndex++;
                    rightColor += 2;
                }
            }
            break;
        case AFTER_RIBBON_TRIPLE:
        {
            s32 k;
            RwRGBA* c;

            c = geometry->preLitLum;
            for (k = 0; k < vertexCount;)
            {
                c->r = 0;
                c->g = 0;
                c->b = 0;
                c->a = 0;
                k++;
                c++;
            }
        }
        break;
        case AFTER_RIBBON_LAYOUT_2:
        {
            s32 k;
            RwRGBA* c;

            c = geometry->preLitLum;
            for (k = 0; k < vertexCount;)
            {
                c->r = 0;
                c->g = 0;
                c->b = 0;
                c->a = 0;
                k++;
                c++;
            }
        }
        break;
        }
        cfg = queue->config;
        if ((cfg->material->flags & AFTER_RIBBON_TEXTURED) != 0)
        {
            switch (queue->mode)
            {
            case AFTER_RIBBON_STRIP:
                uv = geometry->texCoords[0];
                for (index = 0; index < queue->config->sectionCount;)
                {
                    if (queue->config->sectionCount - 1 <= 0)
                    {
                        K_Assert("eff_after.c", 0x229);
                    }
                    if (index == 0)
                    {
                        uv[0].x = (f32)index / (f32)(queue->config->sectionCount - 1);
                    }
                    else
                    {
                        uv[0].x = ((f32)index - 0.5f) / (f32)(queue->config->sectionCount - 1);
                    }
                    uv[0].y = 0.0f;
                    index++;
                    uv += 2;
                }
                uv[0].x = 1.0f;
                uv[0].y = 0.0f;
                {
                    s32 rightIndex;
                    RwV2d* rightUv;

                    rightUv = geometry->texCoords[0] + 1;
                    for (rightIndex = 0; rightIndex < queue->config->sectionCount;)
                    {
                        if (queue->config->sectionCount - 1 <= 0)
                        {
                            K_Assert("eff_after.c", 0x237);
                        }
                        rightUv[0].x = (f32)rightIndex / (f32)(queue->config->sectionCount - 1);
                        rightUv[0].y = 1.0f;
                        rightIndex++;
                        rightUv += 2;
                    }
                }
                break;
            case AFTER_RIBBON_TRIPLE:
                uv = geometry->texCoords[0];
                sections = cfg->sectionCount;
                lastIndex = sections * 3 + 6;
                denominator = 0.5f + (f32)sections;
                uv[0].x = 0.0f;
                uv[0].y = 0.0f;
                uv[1].x = 0.0f;
                uv[1].y = 1.0f;
                uv[2].x = 0.0f;
                uv[2].y = 0.5f;
                uv[lastIndex - 3].x = 1.0f;
                uv[lastIndex - 3].y = 0.0f;
                uv[lastIndex - 2].x = 1.0f;
                uv[lastIndex - 2].y = 1.0f;
                uv[lastIndex - 1].x = 1.0f;
                uv[lastIndex - 1].y = 0.5f;
                {
                    RwV2d* q;
                    s32 k;
                    f32 h;
                    f32 step;
                    f32 u;

                    u = 1.0f / denominator;
                    step = u;
                    h = 0.5f / denominator;
                    q = uv + 3;
                    k = 0;
                    while (k < queue->config->sectionCount)
                    {
                        q[0].x = h;
                        q[0].y = 0.0f;
                        q[1].x = h;
                        q[1].y = 1.0f;
                        q += 3;
                        k++;
                        h += step;
                    }
                    {
                        s32 centerIndex;
                        RwV2d* center;

                        center = uv + 5;
                        centerIndex = 0;
                        while (centerIndex < queue->config->sectionCount)
                        {
                            center[0].x = u;
                            center[0].y = 0.5f;
                            centerIndex++;
                            u += step;
                            center += 3;
                        }
                    }
                }
                break;
            case AFTER_RIBBON_LAYOUT_2:
                uv = geometry->texCoords[0];
                sections = cfg->sectionCount;
                lastIndex = sections * 3 + 6;
                denominator = 0.5f + (f32)sections;
                uv[0].x = 0.0f;
                uv[0].y = 0.0f;
                uv[1].x = 0.0f;
                uv[1].y = 1.0f;
                uv[2].x = 0.0f;
                uv[2].y = 0.5f;
                uv[lastIndex - 3].x = 1.0f;
                uv[lastIndex - 3].y = 0.0f;
                uv[lastIndex - 2].x = 1.0f;
                uv[lastIndex - 2].y = 1.0f;
                uv[lastIndex - 1].x = 1.0f;
                uv[lastIndex - 1].y = 0.5f;
                {
                    s32 k;
                    RwV2d* q;
                    f32 u;
                    f32 step;
                    f32 h;

                    u = 1.0f / denominator;
                    step = u;
                    h = 0.5f / denominator;
                    q = uv + 3;
                    k = 0;
                    while (k < queue->config->sectionCount)
                    {
                        q[0].x = h;
                        q[0].y = 0.0f;
                        q[1].x = h;
                        q[1].y = 1.0f;
                        q += 3;
                        k++;
                        h += step;
                    }
                    {
                        s32 centerIndex;
                        RwV2d* center;

                        center = uv + 5;
                        centerIndex = 0;
                        while (centerIndex < queue->config->sectionCount)
                        {
                            center[0].x = u;
                            center[0].y = 0.5f;
                            centerIndex++;
                            u += step;
                            center += 3;
                        }
                    }
                }
                break;
            }
        }
    }
    bounds.center.x = 0.0f;
    bounds.center.y = 0.0f;
    bounds.center.z = 0.0f;
    bounds.radius = 1000000000;
    geometry->morphTarget->boundingSphere = bounds;
    return geometry;
}
#pragma pop

/* Measured: retain the two path word counts until the byte-size calculation (nd 204 -> 0). */
#pragma push
#pragma opt_dead_assignments off
/* Initialise the path object of an afterimage trail queue from its section configuration (state, counts and path
 * work). */
// FUN_001E9920
void effAfterInitTrail(void* queue, const void* sectionConfig)
{
    typedef struct RuntimePathConfig
    {
        u8 unused0000[8]; /* part of a whole-struct copy; no code reads it */
        u32 firstCount;
        u32 secondCount;
        u32 value;
    } RuntimePathConfig;
    typedef struct RuntimePathObject
    {
        const RuntimePathConfig* config;
        u32 state;
        u32 currentIndex;
        u32 count;
        RwV3d* vectors[6];
        RuntimePathWork* firstPath;
        RuntimePathWork* secondPath;
        void* extraData;
        RwMatrix* matrix;
        u8 pad_0038[0x10];
        s16 value;
    } RuntimePathObject;

    RuntimePathObject* output;
    const RuntimePathConfig* config;
    u32 size;
    u32 pathDataWords;
    u32 pathExtraWords;

    output = queue;
    config = sectionConfig;
    size = 0;
    size += config->firstCount * 0x18;
    size += config->firstCount * 0x30;
    pathExtraWords = config->secondCount * 2;
    pathDataWords = config->secondCount * 16;
    size += (pathDataWords + pathExtraWords) * sizeof(u32);
    output->vectors[0] = FIELD_RUNTIME_PRIMARY_ALLOCATOR(size, 0x40000);
    output->vectors[1] = output->vectors[0] + config->firstCount;
    output->vectors[2] = output->vectors[1] + config->firstCount;
    output->vectors[3] = output->vectors[2] + config->firstCount;
    output->vectors[4] = output->vectors[3] + config->firstCount;
    output->vectors[5] = output->vectors[4] + config->firstCount;
    output->extraData = output->vectors[5] + config->firstCount;

    output->state = 0;
    output->config = config;
    output->currentIndex = 0;
    output->count = 0;
    output->firstPath = effAfterCreatePathWork(config->firstCount - 1, 0x40);
    output->secondPath = effAfterCreatePathWork(config->firstCount - 1, 0x40);
    output->matrix = RwMatrixCreate();
    output->value = (s16)config->value;
}
#pragma pop
#pragma opt_dead_assignments reset

// FUN_001E9A90. Release a field runtime object's owned resources.
void effAfterDestroyTrail(void* queue)
{
    RuntimeWork* work;

    work = (RuntimeWork*)queue;
    func_004c3880(work->next);
    effAfterDestroyPathWork((RuntimePathWork*)work->renderData);
    effAfterDestroyPathWork((RuntimePathWork*)work->childTask);
    RwFree(work->phase);
}

/* measured: effAfterRebuildTrailMesh (P4 sibling effAfterRebuildTrailMesh) needs these settings together. */
/* measured: effAfterRebuildTrailMesh edits 890 -> 0 with opt_lifetimes on + opt_loop_invariants on (tools/pragma_search.py), the ring base loaded into a `ring` local before the scaled ring index, and the colour tail written as `colors[index - 1]` rather than through a cursor. */
#pragma push
#pragma opt_lifetimes on
#pragma opt_loop_invariants on
/* Rebuild the geometry of an afterimage trail from its queued samples: per section, interpolate the path, derive the
 * side axes and fill the ribbon vertices, colours and UVs (the long mesh builder of eff_after.c). */
// FUN_001E9AF0
void effAfterRebuildTrailMesh(void* work, RpGeometry** geometry)
{
    RuntimeInterpolation* queue = work;
    RwV3d* cameraPosition;
    RwV3d* controlEnd;
    RwV3d* controlStart;
    s32 index;
    s32 firstOffset;
    s32 secondIndex;
    RwRGBA* colorCursor;
    s32 sampleIndex;
    RwRGBA* colors;
    RwV3d* vertexCursor;
    s32 countOrAddress;
    u32 cachedSection;
    RwV3d* outputVertex;
    RwV3d* vectorCursor;
    RwV3d* vertexBase;
    RwV3d* ring;
    f32 blend;
    f32 weight;
    f32 sampleFraction;
    f32 sampleStep;
    f32 halfWidth;
    f32 fraction;
    u32 section;
    RwV3d toCamera;
    RwV3d cur;
    RwV3d prev;
    RwV3d tangent;
    RwV3d sideOffset;
    RwV3d first;
    RwV3d last;
    RwSphere bound;
    RwV3d ctrl[4];

    RpGeometryLock(*geometry, 0x1a);
    if ((queue->flags & AFTER_INTERP_REQUESTED) != 0 || (~queue->flags & 2) != 0)
    {
        switch (queue->mode)
        {
        case AFTER_RIBBON_STRIP:
        {
            s32 i;
            RwRGBA* col;

            col = (*geometry)->preLitLum;
            for (i = 0; i < queue->config->sectionCount;)
            {
                if (queue->config->sectionCount - 1 < 1)
                {
                    K_Assert("eff_after.c", 0x3d4);
                }
                if (i == 0)
                {
                    fraction = (f32)i / (f32)(queue->config->sectionCount - 1);
                }
                else
                {
                    fraction = ((f32)i - 0.5f) / (f32)(queue->config->sectionCount - 1);
                }
                effAfterGetBlendedColor(work, 0, fraction, col);
                i++;
                col += 2;
            }
            effAfterGetBlendedColor(work, 0, 1.0f, col);
            col = (*geometry)->preLitLum + 1;
            for (i = 0; i < queue->config->sectionCount;)
            {
                if (queue->config->sectionCount - 1 < 1)
                {
                    K_Assert("eff_after.c", 0x3df);
                }
                fraction = (f32)i / (f32)(queue->config->sectionCount - 1);
                effAfterGetBlendedColor(work, 1, fraction, col);
                i++;
                col += 2;
            }
        }
        break;
        case AFTER_RIBBON_TRIPLE:
        {
            colors = (*geometry)->preLitLum;
            effAfterGetBlendedColor(work, 0, 0.0f, colors);
            effAfterGetBlendedColor(work, 1, 0.0f, colors + 1);
            colors[2].r = (colors[0].r + colors[1].r) >> 1;
            colors[2].g = (colors[0].g + colors[1].g) >> 1;
            colors[2].b = (colors[0].b + colors[1].b) >> 1;
            colors[2].a = (colors[0].a + colors[1].a) >> 1;
            index = queue->config->sectionCount * 3 + 6;
            effAfterGetBlendedColor(work, 0, 1.0f, colors + (index - 3));
            effAfterGetBlendedColor(work, 1, 1.0f, colors + (index - 2));
            colors[index - 1].r = (colors[index - 3].r + colors[index - 2].r) >> 1;
            colors[index - 1].g = (colors[index - 3].g + colors[index - 2].g) >> 1;
            colors[index - 1].b = (colors[index - 3].b + colors[index - 2].b) >> 1;
            colors[index - 1].a = (colors[index - 3].a + colors[index - 2].a) >> 1;
            blend = 0.5f + (f32)queue->config->sectionCount;
            sampleStep = 1.0f / blend;
            colorCursor = colors + 3;
            sampleFraction = 0.5f / blend;
            for (countOrAddress = 0; countOrAddress < queue->config->sectionCount;)
            {
                effAfterGetBlendedColor(work, 0, sampleFraction, colorCursor++);
                effAfterGetBlendedColor(work, 1, sampleFraction, colorCursor++);
                colorCursor++;
                countOrAddress++;
                sampleFraction += sampleStep;
            }
            {
                s32 j;
                RwRGBA* c;

                c = colors + 5;
                for (j = 0; j < queue->config->sectionCount;)
                {
                    c->r = (c[2].r + (c[1].r + (c[-2].r + c[-1].r))) >> 2;
                    c->g = (c[2].g + (c[1].g + (c[-2].g + c[-1].g))) >> 2;
                    c->b = (c[2].b + (c[1].b + (c[-2].b + c[-1].b))) >> 2;
                    c->a = (c[2].a + (c[1].a + (c[-2].a + c[-1].a))) >> 2;
                    j++;
                    c += 3;
                }
            }
        }
        break;

        case AFTER_RIBBON_LAYOUT_2:
        {
            s32 i;
            s32 k;
            RwRGBA* col;
            RwRGBA* cur;
            s32 lim;
            f32 den;
            f32 step;
            f32 t;

            col = (*geometry)->preLitLum;
            effAfterGetBlendedColor(work, 1, 0.0f, col);
            effAfterGetBlendedColor(work, 1, 0.0f, col + 1);
            lim = queue->config->sectionCount * 3 + 6;
            effAfterGetBlendedColor(work, 1, 1.0f, col + (lim - 3));
            effAfterGetBlendedColor(work, 1, 1.0f, col + (lim - 2));
            den = 0.5f + (f32)queue->config->sectionCount;
            step = 1.0f / den;
            cur = col + 3;
            t = 0.5f / den;
            for (i = 0; i < queue->config->sectionCount;)
            {
                effAfterGetBlendedColor(work, 1, t, cur++);
                effAfterGetBlendedColor(work, 1, t, cur++);
                cur++;
                i++;
                t += step;
            }
            effAfterGetBlendedColor(work, 0, 0.0f, col + 2);
            effAfterGetBlendedColor(work, 0, 1.0f, col + (lim - 1));
            step = 1.0f / (f32)den;
            t = step;
            col += 5;
            for (k = 0; k < queue->config->sectionCount;)
            {
                effAfterGetBlendedColor(work, 0, t, col);
                k++;
                t += step;
                col += 3;
            }
        }
        }
        queue->flags = queue->flags | AFTER_INTERP_COLORS_BUILT;
    }
    if (queue->count < 2)
    {
        switch (queue->mode)
        {
        case AFTER_RIBBON_STRIP:
        {
            RwV3d* end;

            vertexCursor = (*geometry)->morphTarget->verts;
            end = vertexCursor + (*geometry)->numVertices;
            for (countOrAddress = 0; countOrAddress < queue->config->sectionCount + 1;)
            {
                if (end == vertexCursor)
                {
                    K_Assert("eff_after.c", 0x43f);
                }
                vertexCursor->x = 0.0f;
                vertexCursor->y = 0.0f;
                vertexCursor->z = 0.0f;
                countOrAddress++;
                vertexCursor += 2;
            }
            vertexCursor = (*geometry)->morphTarget->verts + 1;
            for (countOrAddress = 0; countOrAddress < queue->config->sectionCount;)
            {
                if (end == vertexCursor)
                {
                    K_Assert("eff_after.c", 0x449);
                }
                vertexCursor->x = 0.0f;
                vertexCursor->y = 0.0f;
                vertexCursor->z = 0.0f;
                countOrAddress++;
                vertexCursor += 2;
            }
        }
        break;
        case AFTER_RIBBON_TRIPLE:
        {
            countOrAddress = queue->config->sectionCount * 3 + 6;
            vertexCursor = (*geometry)->morphTarget->verts;
            for (index = 0; index < countOrAddress;)
            {
                vertexCursor->x = 0.0f;
                vertexCursor->y = 0.0f;
                vertexCursor->z = 0.0f;
                index++;
                vertexCursor++;
            }
        }
        break;
        case AFTER_RIBBON_LAYOUT_2:
        {
            countOrAddress = queue->config->sectionCount * 3 + 6;
            vertexCursor = (*geometry)->morphTarget->verts;
            for (index = 0; index < countOrAddress;)
            {
                vertexCursor->x = 0.0f;
                vertexCursor->y = 0.0f;
                vertexCursor->z = 0.0f;
                index++;
                vertexCursor++;
            }
        }
        }
    }
    else
    {
        switch (queue->mode)
        {
        case AFTER_RIBBON_STRIP:
        {
            RwV3d* out;
            u32 cache;
            s32 side;
            s32 jj;
            RwV3d* base;
            RwV3d* lim;
            s32 span;
            s32 ia;
            s32 ib;
            RwV3d* pa;
            RwV3d* pb;
            RwV3d* ring;
            f32 s;

            base = (*geometry)->morphTarget->verts;
            lim = base + (*geometry)->numVertices;
            for (side = 0; side < 2;)
            {
                out = base + side;
                cache = 0xffffffff;
                switch (side)
                {
                case 0:
                    span = queue->config->sectionCount;
                    break;
                case 1:
                    span = queue->config->sectionCount - 1;
                    break;
                }
                for (jj = 0; jj < span;)
                {
                    if (queue->config->sectionCount - 1 < 1)
                    {
                        K_Assert("eff_after.c", 0x483);
                    }
                    if (side == 0)
                    {
                        if (jj == 0)
                        {
                            effAfterSectionFraction(work, (f32)jj / (f32)(queue->config->sectionCount - 1), &section, &fraction);
                        }
                        else
                        {
                            effAfterSectionFraction(work, ((f32)jj - 0.5f) / (f32)(queue->config->sectionCount - 1), &section, &fraction);
                        }
                    }
                    else
                    {
                        effAfterSectionFraction(work, (f32)jj / (f32)(queue->config->sectionCount - 1), &section, &fraction);
                    }
                    if (section != cache)
                    {
                        cache = section;
                        ia = (queue->writeIndex - 1) - section;
                        if (ia < 0)
                        {
                            ia = ia + queue->count;
                        }
                        ib = (queue->writeIndex - 1) - (section + 1);
                        if (ib < 0)
                        {
                            ib = ib + queue->count;
                        }
                        ring = queue->vectors[side];
                        pa = &ring[ia];
                        ctrl[0] = *pa;
                        pb = &queue->offsets[side][0][ia];
                        ctrl[1].x = pa->x - pb->x;
                        ctrl[1].y = pa->y - pb->y;
                        ctrl[1].z = pa->z - pb->z;
                        pa = &queue->offsets[side][1][ia];
                        pb = &ring[ib];
                        ctrl[2].x = pb->x + pa->x;
                        ctrl[2].y = pb->y + pa->y;
                        ctrl[2].z = pb->z + pa->z;
                        ctrl[3] = *pb;
                    }
                    s = 1.0f - fraction;
                    if (!(out < lim))
                    {
                        K_Assert("eff_after.c", 0x4a0);
                    }
                    out->x = ctrl[0].x * s * s * s + 3.0f * ctrl[1].x * fraction * s * s + 3.0f * ctrl[2].x * fraction * fraction * s + ctrl[3].x * fraction * fraction * fraction;
                    out->y = ctrl[0].y * s * s * s + 3.0f * ctrl[1].y * fraction * s * s + 3.0f * ctrl[2].y * fraction * fraction * s + ctrl[3].y * fraction * fraction * fraction;
                    out->z = ctrl[0].z * s * s * s + 3.0f * ctrl[1].z * fraction * s * s + 3.0f * ctrl[2].z * fraction * fraction * s + ctrl[3].z * fraction * fraction * fraction;
                    jj++;
                    out = out + 2;
                }
                jj = queue->writeIndex - queue->count;
                if (jj < 0)
                {
                    jj = jj + queue->count;
                }
                if (out >= lim)
                {
                    K_Assert("eff_after.c", 0x4b1);
                }
                pb = &queue->vectors[side][jj];
                *out = *pb;
                if (queue->count < queue->config->capacity)
                {
                    section = 0;
                }
                else
                {
                    section = queue->writeIndex;
                }
                side++;
            }
        }
        break;
        case AFTER_RIBBON_TRIPLE:
        {
            countOrAddress = queue->config->sectionCount * 3 + 6;
            vertexCursor = (*geometry)->morphTarget->verts;
            for (index = 0; index < countOrAddress;)
            {
                vertexCursor->x = 0.0f;
                vertexCursor->y = 0.0f;
                vertexCursor->z = 0.0f;
                index++;
                vertexCursor++;
            }
            vertexBase = (*geometry)->morphTarget->verts;
            countOrAddress = queue->writeIndex - 1;
            if (countOrAddress < 0)
            {
                countOrAddress = countOrAddress + queue->count;
            }
            vectorCursor = &queue->vectors[0][countOrAddress];
            vertexBase[0] = *vectorCursor;
            vectorCursor = &queue->vectors[1][countOrAddress];
            vertexBase[1] = *vectorCursor;
            vertexBase[2].x = vertexBase[0].x + vertexBase[1].x;
            vertexBase[2].y = vertexBase[0].y + vertexBase[1].y;
            vertexBase[2].z = vertexBase[0].z + vertexBase[1].z;
            vertexBase[2].x = vertexBase[2].x * 0.5f;
            vertexBase[2].y = vertexBase[2].y * 0.5f;
            vertexBase[2].z = vertexBase[2].z * 0.5f;
            countOrAddress = queue->config->sectionCount * 3 + 6;
            index = queue->writeIndex - queue->count;
            if (index < 0)
            {
                index = index + queue->count;
            }
            vertexBase[countOrAddress - 3] = queue->vectors[0][index];
            vertexBase[countOrAddress - 2] = queue->vectors[1][index];
            vertexBase[countOrAddress - 1].x = vertexBase[countOrAddress - 3].x + vertexBase[countOrAddress - 2].x;
            vertexBase[countOrAddress - 1].y = vertexBase[countOrAddress - 3].y + vertexBase[countOrAddress - 2].y;
            vertexBase[countOrAddress - 1].z = vertexBase[countOrAddress - 3].z + vertexBase[countOrAddress - 2].z;
            vertexBase[countOrAddress - 1].x = vertexBase[countOrAddress - 1].x * 0.5f;
            vertexBase[countOrAddress - 1].y = vertexBase[countOrAddress - 1].y * 0.5f;
            vertexBase[countOrAddress - 1].z = vertexBase[countOrAddress - 1].z * 0.5f;
            vertexBase = (*geometry)->morphTarget->verts;
            blend = (f32)queue->config->sectionCount + 0.5f;
            sampleStep = 1.0f / blend;
            for (index = 0; index < 2; index = index + 1)
            {
                switch (index)
                {
                case 0:
                    outputVertex = vertexBase + 3;
                    break;
                case 1:
                    outputVertex = vertexBase + 4;
                    break;
                }
                sampleFraction = 0.5f / blend;
                cachedSection = 0xffffffff;
                for (sampleIndex = 0; sampleIndex < queue->config->sectionCount;)
                {
                    effAfterSectionFraction(work, sampleFraction, &section, &fraction);
                    if (section != cachedSection)
                    {
                        cachedSection = section;
                        firstOffset = (queue->writeIndex - 1) - section;
                        if (firstOffset < 0)
                        {
                            firstOffset = firstOffset + queue->count;
                        }
                        secondIndex = (queue->writeIndex - 1) - (section + 1);
                        if (secondIndex < 0)
                        {
                            secondIndex = secondIndex + queue->count;
                        }
                        ring = queue->vectors[index];
                        vectorCursor = &ring[firstOffset];
                        ctrl[0] = *vectorCursor;
                        controlStart = &queue->offsets[index][0][firstOffset];
                        ctrl[1].x = vectorCursor->x - controlStart->x;
                        ctrl[1].y = vectorCursor->y - controlStart->y;
                        ctrl[1].z = vectorCursor->z - controlStart->z;
                        vectorCursor = &queue->offsets[index][1][firstOffset];
                        controlStart = &ring[secondIndex];
                        ctrl[2].x = controlStart->x + vectorCursor->x;
                        ctrl[2].y = controlStart->y + vectorCursor->y;
                        ctrl[2].z = controlStart->z + vectorCursor->z;
                        ctrl[3] = *controlStart;
                    }
                    weight = 1.0f - fraction;
                    outputVertex->x = ctrl[0].x * weight * weight * weight + 3.0f * ctrl[1].x * fraction * weight * weight + 3.0f * ctrl[2].x * fraction * fraction * weight + ctrl[3].x * fraction * fraction * fraction;
                    outputVertex->y = ctrl[0].y * weight * weight * weight + 3.0f * ctrl[1].y * fraction * weight * weight + 3.0f * ctrl[2].y * fraction * fraction * weight + ctrl[3].y * fraction * fraction * fraction;
                    outputVertex->z = ctrl[0].z * weight * weight * weight + 3.0f * ctrl[1].z * fraction * weight * weight + 3.0f * ctrl[2].z * fraction * fraction * weight + ctrl[3].z * fraction * fraction * fraction;
                    sampleFraction = sampleFraction + sampleStep;
                    sampleIndex++;
                    outputVertex = outputVertex + 3;
                }
                outputVertex = vertexBase + 5;
                for (sampleIndex = 0; sampleIndex < queue->config->sectionCount;)
                {
                    outputVertex->x = outputVertex[-2].x + outputVertex[-1].x;
                    outputVertex->y = outputVertex[-2].y + outputVertex[-1].y;
                    outputVertex->z = outputVertex[-2].z + outputVertex[-1].z;
                    outputVertex->x = outputVertex->x + outputVertex[1].x;
                    outputVertex->y = outputVertex->y + outputVertex[1].y;
                    outputVertex->z = outputVertex->z + outputVertex[1].z;
                    outputVertex->x = outputVertex->x + outputVertex[2].x;
                    outputVertex->y = outputVertex->y + outputVertex[2].y;
                    outputVertex->z = outputVertex->z + outputVertex[2].z;
                    outputVertex->x = outputVertex->x * 0.25f;
                    outputVertex->y = outputVertex->y * 0.25f;
                    outputVertex->z = outputVertex->z * 0.25f;
                    sampleIndex++;
                    outputVertex = outputVertex + 3;
                }
            }
        }
        break;
        case AFTER_RIBBON_LAYOUT_2:
        {
            halfWidth = queue->config->width / 2.0f;
            cameraPosition = &((RwFrame*)((RwObject*)kwlnGetMainCamera())->parent)->modelling.pos;
            vertexBase = (*geometry)->morphTarget->verts;
            weight = 0.5f + (f32)queue->config->sectionCount;
            sampleFraction = 1.0f / weight;
            weight = 0.5f / weight;
            cachedSection = 0xffffffff;
            vectorCursor = vertexBase + 3;
            index = queue->writeIndex - 1;
            if (index < 0)
            {
                index = index + queue->count;
            }
            prev = queue->vectors[0][index];
            for (index = 0; index < queue->config->sectionCount;)
            {
                effAfterSectionFraction(work, weight, &section, &fraction);
                if (section != cachedSection)
                {
                    cachedSection = section;
                    sampleIndex = (queue->writeIndex - 1) - section;
                    if (sampleIndex < 0)
                    {
                        sampleIndex = sampleIndex + queue->count;
                    }
                    secondIndex = (queue->writeIndex - 1) - (section + 1);
                    if (secondIndex < 0)
                    {
                        secondIndex = secondIndex + queue->count;
                    }
                    ring = queue->vectors[0];
                    controlStart = &ring[sampleIndex];
                    ctrl[0] = *controlStart;
                    controlEnd = &queue->offsets[0][0][sampleIndex];
                    ctrl[1].x = controlStart->x - controlEnd->x;
                    ctrl[1].y = controlStart->y - controlEnd->y;
                    ctrl[1].z = controlStart->z - controlEnd->z;
                    controlStart = &queue->offsets[0][1][sampleIndex];
                    controlEnd = &ring[secondIndex];
                    ctrl[2].x = controlEnd->x + controlStart->x;
                    ctrl[2].y = controlEnd->y + controlStart->y;
                    ctrl[2].z = controlEnd->z + controlStart->z;
                    ctrl[3] = *controlEnd;
                }
                blend = 1.0f - fraction;
                cur.x = ctrl[0].x * blend * blend * blend + 3.0f * ctrl[1].x * fraction * blend * blend + 3.0f * ctrl[2].x * fraction * fraction * blend + ctrl[3].x * fraction * fraction * fraction;
                cur.y = ctrl[0].y * blend * blend * blend + 3.0f * ctrl[1].y * fraction * blend * blend + 3.0f * ctrl[2].y * fraction * fraction * blend + ctrl[3].y * fraction * fraction * fraction;
                cur.z = ctrl[0].z * blend * blend * blend + 3.0f * ctrl[1].z * fraction * blend * blend + 3.0f * ctrl[2].z * fraction * fraction * blend + ctrl[3].z * fraction * fraction * fraction;
                if (index == 0)
                {
                    first = cur;
                }
                toCamera.x = cameraPosition->x - cur.x;
                toCamera.y = cameraPosition->y - cur.y;
                toCamera.z = cameraPosition->z - cur.z;
                RwV3dNormalize(&toCamera, &toCamera);
                tangent.x = prev.x - cur.x;
                tangent.y = prev.y - cur.y;
                tangent.z = prev.z - cur.z;
                RwV3dNormalize(&tangent, &tangent);
                sideOffset.x = toCamera.y * tangent.z - toCamera.z * tangent.y;
                sideOffset.y = toCamera.z * tangent.x - toCamera.x * tangent.z;
                sideOffset.z = toCamera.x * tangent.y - toCamera.y * tangent.x;
                RwV3dNormalize(&sideOffset, &sideOffset);
                blend = toCamera.x * tangent.x + toCamera.y * tangent.y + toCamera.z * tangent.z;
                if (blend < 0.0f)
                {
                    blend = blend * -1.0f;
                }
                blend = blend * (blend * blend);
                blend = halfWidth * (1.0f - blend);
                sideOffset.x = sideOffset.x * blend;
                sideOffset.y = sideOffset.y * blend;
                sideOffset.z = sideOffset.z * blend;
                vectorCursor[0].x = cur.x + sideOffset.x;
                vectorCursor[0].y = cur.y + sideOffset.y;
                vectorCursor[0].z = cur.z + sideOffset.z;
                vectorCursor[1].x = cur.x - sideOffset.x;
                vectorCursor[1].y = cur.y - sideOffset.y;
                vectorCursor[1].z = cur.z - sideOffset.z;
                vectorCursor += 3;
                prev = cur;
                weight = weight + sampleFraction;
                index++;
            }
            sampleIndex = queue->config->sectionCount * 3 + 6;
            vectorCursor = vertexBase + (sampleIndex - 3);
            index = queue->writeIndex - queue->count;
            if (index < 0)
            {
                index = index + queue->count;
            }
            controlEnd = &queue->vectors[0][index];
            cur = *controlEnd;
            toCamera.x = cameraPosition->x - cur.x;
            toCamera.y = cameraPosition->y - cur.y;
            toCamera.z = cameraPosition->z - cur.z;
            RwV3dNormalize(&toCamera, &toCamera);
            tangent.x = prev.x - cur.x;
            tangent.y = prev.y - cur.y;
            tangent.z = prev.z - cur.z;
            RwV3dNormalize(&tangent, &tangent);
            sideOffset.x = toCamera.y * tangent.z - toCamera.z * tangent.y;
            sideOffset.y = toCamera.z * tangent.x - toCamera.x * tangent.z;
            sideOffset.z = toCamera.x * tangent.y - toCamera.y * tangent.x;
            RwV3dNormalize(&sideOffset, &sideOffset);
            weight = toCamera.x * tangent.x + toCamera.y * tangent.y + toCamera.z * tangent.z;
            if (weight < 0.0f)
            {
                weight = weight * -1.0f;
            }
            weight = weight * (weight * weight);
            weight = halfWidth * (1.0f - weight);
            sideOffset.x = sideOffset.x * weight;
            sideOffset.y = sideOffset.y * weight;
            sideOffset.z = sideOffset.z * weight;
            vectorCursor[0].x = cur.x + sideOffset.x;
            vectorCursor[0].y = cur.y + sideOffset.y;
            vectorCursor[0].z = cur.z + sideOffset.z;
            vectorCursor[1].x = cur.x - sideOffset.x;
            vectorCursor[1].y = cur.y - sideOffset.y;
            vectorCursor[1].z = cur.z - sideOffset.z;
            vertexBase[sampleIndex - 1].x = vertexBase[sampleIndex - 3].x + vertexBase[sampleIndex - 2].x;
            vertexBase[sampleIndex - 1].y = vertexBase[sampleIndex - 3].y + vertexBase[sampleIndex - 2].y;
            vertexBase[sampleIndex - 1].z = vertexBase[sampleIndex - 3].z + vertexBase[sampleIndex - 2].z;
            vertexBase[sampleIndex - 1].x = vertexBase[sampleIndex - 1].x * 0.5f;
            vertexBase[sampleIndex - 1].y = vertexBase[sampleIndex - 1].y * 0.5f;
            vertexBase[sampleIndex - 1].z = vertexBase[sampleIndex - 1].z * 0.5f;
            index = queue->writeIndex - 1;
            if (index < 0)
            {
                index = index + queue->count;
            }
            vectorCursor = &queue->vectors[0][index];
            last = *vectorCursor;
            toCamera.x = cameraPosition->x - last.x;
            toCamera.y = cameraPosition->y - last.y;
            toCamera.z = cameraPosition->z - last.z;
            RwV3dNormalize(&toCamera, &toCamera);
            tangent.x = last.x - first.x;
            tangent.y = last.y - first.y;
            tangent.z = last.z - first.z;
            RwV3dNormalize(&tangent, &tangent);
            sideOffset.x = toCamera.y * tangent.z - toCamera.z * tangent.y;
            sideOffset.y = toCamera.z * tangent.x - toCamera.x * tangent.z;
            sideOffset.z = toCamera.x * tangent.y - toCamera.y * tangent.x;
            RwV3dNormalize(&sideOffset, &sideOffset);
            weight = toCamera.x * tangent.x + toCamera.y * tangent.y + toCamera.z * tangent.z;
            if (weight < 0.0f)
            {
                weight = weight * -1.0f;
            }
            weight = weight * (weight * weight);
            halfWidth = halfWidth * (1.0f - weight);
            sideOffset.x = sideOffset.x * halfWidth;
            sideOffset.y = sideOffset.y * halfWidth;
            sideOffset.z = sideOffset.z * halfWidth;
            vertexBase[0].x = last.x + sideOffset.x;
            vertexBase[0].y = last.y + sideOffset.y;
            vertexBase[0].z = last.z + sideOffset.z;
            vertexBase[1].x = last.x - sideOffset.x;
            vertexBase[1].y = last.y - sideOffset.y;
            vertexBase[1].z = last.z - sideOffset.z;
            vertexBase[2].x = vertexBase[0].x + vertexBase[1].x;
            vertexBase[2].y = vertexBase[0].y + vertexBase[1].y;
            vertexBase[2].z = vertexBase[0].z + vertexBase[1].z;
            vertexBase[2].x = vertexBase[2].x * 0.5f;
            vertexBase[2].y = vertexBase[2].y * 0.5f;
            vertexBase[2].z = vertexBase[2].z * 0.5f;
            vertexBase = vertexBase + 5;
            for (countOrAddress = 0; countOrAddress < queue->config->sectionCount;)
            {
                vertexBase->x = vertexBase[-2].x + vertexBase[-1].x;
                vertexBase->y = vertexBase[-2].y + vertexBase[-1].y;
                vertexBase->z = vertexBase[-2].z + vertexBase[-1].z;
                vertexBase->x = vertexBase->x + vertexBase[1].x;
                vertexBase->y = vertexBase->y + vertexBase[1].y;
                vertexBase->z = vertexBase->z + vertexBase[1].z;
                vertexBase->x = vertexBase->x + vertexBase[2].x;
                vertexBase->y = vertexBase->y + vertexBase[2].y;
                vertexBase->z = vertexBase->z + vertexBase[2].z;
                vertexBase->x = vertexBase->x * 0.25f;
                vertexBase->y = vertexBase->y * 0.25f;
                vertexBase->z = vertexBase->z * 0.25f;
                countOrAddress++;
                vertexBase = vertexBase + 3;
            }
        }
        }
    }
    RpGeometryUnlock(*geometry);
    (*geometry)->lockedSinceLastInst = (*geometry)->lockedSinceLastInst | EFF_GEOMETRY_LOCK_MESH;
    bound.center.x = 0.0f;
    bound.center.y = 0.0f;
    bound.center.z = 0.0f;
    bound.radius = 1000000000;
    (*geometry)->morphTarget->boundingSphere = bound;
}
#pragma pop

// FUN_001EB920. Append a position-normal sample and refresh queue state.
void effAfterQueuePush(void* data, const RwV3d* pointA, const RwV3d* pointB)
{
    typedef struct RuntimeSampleConfig
    {
        u8 unused0000[8]; /* part of a whole-struct copy; no code reads it */
        s32 capacity; // 0x08
    } RuntimeSampleConfig;
    typedef struct RuntimeSampleQueue
    {
        RuntimeSampleConfig* config;
        u32 pad_0004;
        s32 count;
        s32 writeIndex;
        RwV3d* positions;
        RwV3d* normals;
    } RuntimeSampleQueue;

    RuntimeSampleQueue* queue;
    s32 index;

    queue = data;
    index = queue->writeIndex;
    queue->positions[index] = *pointA;
    queue->normals[index] = *pointB;

    if (queue->count < queue->config->capacity)
    {
        queue->count++;
    }
    queue->writeIndex++;
    queue->writeIndex %= queue->config->capacity;

    switch (queue->count)
    {
    case 0:
        K_Assert("eff_after.c", 0x5be);
        break;
    case 1:
        break;
    case 2:
        effAfterQueueSectionOffsets((RuntimeSurfaceQueue*)queue, 0);
        break;
    default:
        effAfterQueueSectionOffsets((RuntimeSurfaceQueue*)queue, 1);
        effAfterQueueSectionOffsets((RuntimeSurfaceQueue*)queue, 0);
        break;
    }
}

// FUN_001EBA50
void effAfterResetCommand(RuntimeResetWork* work)
{
    work->value = work->completedFlags;
    work->flags = 0;
    effAfterResetTrail(work->work);
}

#pragma push
/* measured (packed duration body): each of the three is needed; without opt_propagation off 31 edits, without
 * opt_loop_invariants on 4, without opt_pulloutconstants off 116. */
#pragma opt_propagation off
#pragma opt_loop_invariants on
#pragma opt_pulloutconstants off
/* The P4 twin (P4 0x004BAED0, eff_after.c) reads the six-byte record's 32-bit duration the same way: a halfword-aligned
 * operand is copied as two halves through a pointer to the stack word, a word-aligned one with one word load of the
 * packed record (lwr/lwl here). The first read in the opcode-1 timing arm is retail's (0x1ebb30-0x1ebb6c). */
// FUN_001EBA80
void effAfterRunCommands(RuntimeCommandWork* work, u32* unused)
{
    u16* cursor;
    RuntimeDurationWord duration;
    u16* durationParts;
    RuntimeWork* target;
    s32 stop;

    cursor = work->cursor;
    stop = 0;
    do
    {
        switch (*cursor)
        {
        case AFTER_CMD_END:
            stop = 1;
            break;
        case AFTER_CMD_WAIT:
            if ((~work->flags & 1) != 0)
            {
                if ((((u32)(cursor + 1) >> 1) & 1) != 0)
                {
                    durationParts = duration.halves;
                    durationParts[0] = cursor[1];
                    durationParts[1] = cursor[2];
                }
                else
                {
                    duration.value = ((RuntimeDurationCommand*)cursor)->duration;
                }
                work->flags |= AFTER_COMMAND_WAITING;
                work->elapsed = 0;
            }
            else
            {
                work->elapsed++;
            }
            if ((((u32)(cursor + 1) >> 1) & 1) != 0)
            {
                durationParts = duration.halves;
                durationParts[0] = cursor[1];
                durationParts[1] = cursor[2];
            }
            else
            {
                duration.value = ((RuntimeDurationCommand*)cursor)->duration;
            }
            stop = 1;
            if (work->elapsed >= duration.value)
            {
                cursor += 3;
                work->flags &= ~1;
                stop = 0;
            }
            break;
        case AFTER_CMD_TRAIL_ON:
            work->flags |= AFTER_COMMAND_PUSH_TRAIL;
            cursor++;
            break;
        case AFTER_CMD_TRAIL_OFF:
            work->flags &= ~2;
            cursor++;
            break;
        case AFTER_CMD_CLEAR_TRAIL:
            target = work->target;
            target->completedFlags = 0;
            target->state = 0;
            cursor++;
            break;
        case AFTER_CMD_FADE_START:
            switch (work->delay)
            {
            case 0:
                if (work->duration != 0)
                {
                    effAfterStartFade((f32)work->duration / 30.0f, work->target);
                }
                break;
            }
            cursor++;
            break;
        case AFTER_CMD_SET_FADE_DELAY:
            work->delay = (s16)cursor[1];
            cursor += 2;
            break;
        case AFTER_CMD_SET_FADE_DURATION:
            if ((((u32)(cursor + 1) >> 1) & 1) != 0)
            {
                durationParts = duration.halves;
                durationParts[0] = cursor[1];
                durationParts[1] = cursor[2];
            }
            else
            {
                duration.value = ((RuntimeDurationCommand*)cursor)->duration;
            }
            work->duration = duration.value;
            cursor += 3;
            break;
        case AFTER_CMD_MODEL_SPACE:
            work->flags |= AFTER_COMMAND_DIRECT_ENDPOINTS;
            cursor++;
            break;
        }
    } while (!stop);
    work->cursor = cursor;
}
#pragma pop

// FUN_001EBD80. Build the four offset rings (position/normal, this and the following section) of one ribbon section.
void effAfterQueueSectionOffsets(RuntimeSurfaceQueue* queue, s32 section)
{
    RwV3d acc;
    RwV3d dir;
    f32 widths[2];
    f32 alphas[2];
    f32 mid0;
    f32 w0;
    f32 w1;
    f32 alpha1;
    f32 alpha0;
    f32 prev0;
    f32 next0;
    f32 scale;
    f32 term;
    f32 scale2;
    f32 mid1;
    f32 next1;
    f32 prev1;
    f32 *pw;
    s32 sel;
    s32 following;

    widths[0] = queue->config->param->width[0];
    alphas[0] = queue->config->param->alpha[0];
    widths[1] = queue->config->param->width[1];
    alphas[1] = queue->config->param->alpha[1];
    sel = !(effAfterSideSegmentLength(queue, section, 0) > effAfterSideSegmentLength(queue, section, 1));
    if (queue->count == 2) {
        mid0 = queue->config->param->headMid;
        next0 = queue->config->param->headNext;
        prev0 = 0.0f;
    } else if (section == 0) {
        mid0 = queue->config->param->headMid;
        next0 = queue->config->param->headNext;
        prev0 = 0.0f;
    } else {
        mid0 = queue->config->param->mid[0];
        next0 = queue->config->param->mid[2];
        prev0 = queue->config->param->mid[1];
    }

    /* This section, position side. */
    acc.x = 0.0f;
    acc.y = 0.0f;
    acc.z = 0.0f;
    pw = &widths[sel & 1];
    w0 = *pw;
    scale = w0 * effAfterSideSegmentLength(queue, section, 0);
    pw = &alphas[sel & 1];
    alpha0 = *pw;
    term = alpha0 * effAfterSectionTurnFactor(queue, section);
    scale = scale + term;
    effAfterSideAxis(queue, section, 0, &dir);
    dir.x *= mid0;
    dir.y *= mid0;
    dir.z *= mid0;
    acc.x += dir.x;
    acc.y += dir.y;
    acc.z += dir.z;
    if (queue->count < 2) {
        K_Assert("eff_after.c", 0x151);
    }
    if (section == 0) {
        dir.x = 0.0f;
        dir.y = 0.0f;
        dir.z = 0.0f;
    } else {
        s32 ia;
        s32 ib;

        ia = queue->cursor - 1 - section;
        if (ia < 0) {
            ia += queue->count;
        }
        ib = queue->cursor - section;
        if (ib < 0) {
            ib += queue->count;
        }
        dir.x = queue->vectors[0][ib].x - queue->vectors[0][ia].x;
        dir.y = queue->vectors[0][ib].y - queue->vectors[0][ia].y;
        dir.z = queue->vectors[0][ib].z - queue->vectors[0][ia].z;
        RwV3dNormalize(&dir, &dir);
    }
    dir.x *= prev0;
    dir.y *= prev0;
    dir.z *= prev0;
    acc.x += dir.x;
    acc.y += dir.y;
    acc.z += dir.z;
    if (queue->count < 2) {
        K_Assert("eff_after.c", 0x13A);
    }
    if (section == queue->count - 1) {
        dir.x = 0.0f;
        dir.y = 0.0f;
        dir.z = 0.0f;
    } else {
        s32 ia;
        s32 ib;

        ia = queue->cursor - 1 - section;
        if (ia < 0) {
            ia += queue->count;
        }
        ib = -2 - section + queue->cursor;
        if (ib < 0) {
            ib += queue->count;
        }
        dir.x = queue->vectors[0][ia].x - queue->vectors[0][ib].x;
        dir.y = queue->vectors[0][ia].y - queue->vectors[0][ib].y;
        dir.z = queue->vectors[0][ia].z - queue->vectors[0][ib].z;
        RwV3dNormalize(&dir, &dir);
    }
    dir.x *= next0;
    dir.y *= next0;
    dir.z *= next0;
    acc.x += dir.x;
    acc.y += dir.y;
    acc.z += dir.z;
    RwV3dNormalize(&acc, &acc);
    acc.x *= scale;
    acc.y *= scale;
    acc.z *= scale;
    {
        s32 ia = queue->cursor - 1 - section;

        if (ia < 0) {
            ia += queue->count;
        }
        queue->offsets[0][0][ia] = acc;
    }

    /* This section, normal side. */
    acc.x = 0.0f;
    acc.y = 0.0f;
    acc.z = 0.0f;
    pw = &widths[(sel + 1) & 1];
    w1 = *pw;
    scale = w1 * effAfterSideSegmentLength(queue, section, 1);
    pw = &alphas[(sel + 1) & 1];
    alpha1 = *pw;
    term = alpha1 * effAfterSectionTurnFactor(queue, section);
    scale = scale + term;
    effAfterSideAxis(queue, section, 1, &dir);
    dir.x *= mid0;
    dir.y *= mid0;
    dir.z *= mid0;
    acc.x += dir.x;
    acc.y += dir.y;
    acc.z += dir.z;
    if (queue->count < 2) {
        K_Assert("eff_after.c", 0x151);
    }
    if (section == 0) {
        dir.x = 0.0f;
        dir.y = 0.0f;
        dir.z = 0.0f;
    } else {
        s32 ia;
        s32 ib;

        ia = queue->cursor - 1 - section;
        if (ia < 0) {
            ia += queue->count;
        }
        ib = queue->cursor - section;
        if (ib < 0) {
            ib += queue->count;
        }
        dir.x = queue->vectors[1][ib].x - queue->vectors[1][ia].x;
        dir.y = queue->vectors[1][ib].y - queue->vectors[1][ia].y;
        dir.z = queue->vectors[1][ib].z - queue->vectors[1][ia].z;
        RwV3dNormalize(&dir, &dir);
    }
    dir.x *= prev0;
    dir.y *= prev0;
    dir.z *= prev0;
    acc.x += dir.x;
    acc.y += dir.y;
    acc.z += dir.z;
    if (queue->count < 2) {
        K_Assert("eff_after.c", 0x13A);
    }
    if (section == queue->count - 1) {
        dir.x = 0.0f;
        dir.y = 0.0f;
        dir.z = 0.0f;
    } else {
        s32 ia;
        s32 ib;

        ia = queue->cursor - 1 - section;
        if (ia < 0) {
            ia += queue->count;
        }
        ib = -2 - section + queue->cursor;
        if (ib < 0) {
            ib += queue->count;
        }
        dir.x = queue->vectors[1][ia].x - queue->vectors[1][ib].x;
        dir.y = queue->vectors[1][ia].y - queue->vectors[1][ib].y;
        dir.z = queue->vectors[1][ia].z - queue->vectors[1][ib].z;
        RwV3dNormalize(&dir, &dir);
    }
    dir.x *= next0;
    dir.y *= next0;
    dir.z *= next0;
    acc.x += dir.x;
    acc.y += dir.y;
    acc.z += dir.z;
    RwV3dNormalize(&acc, &acc);
    acc.x *= scale;
    acc.y *= scale;
    acc.z *= scale;
    {
        s32 ia = queue->cursor - 1 - section;

        if (ia < 0) {
            ia += queue->count;
        }
        queue->offsets[1][0][ia] = acc;
    }

    if (queue->count == 2 || (queue->count == 3 && section == 1)) {
        mid1 = queue->config->param->tailMid;
        next1 = 0.0f;
        prev1 = queue->config->param->tailPrev;
    } else {
        mid1 = queue->config->param->mid[0];
        next1 = queue->config->param->mid[2];
        prev1 = queue->config->param->mid[1];
    }

    /* Following section, position side. */
    acc.x = 0.0f;
    acc.y = 0.0f;
    acc.z = 0.0f;
    following = section + 1;
    w0 *= effAfterSideSegmentLength(queue, section, 0);
    term = alpha0 * effAfterSectionTurnFactor(queue, section);
    scale2 = w0 + term;
    effAfterSideAxis(queue, following, 0, &dir);
    dir.x *= mid1;
    dir.y *= mid1;
    dir.z *= mid1;
    acc.x += dir.x;
    acc.y += dir.y;
    acc.z += dir.z;
    if (queue->count < 2) {
        K_Assert("eff_after.c", 0x151);
    }
    if (following == 0) {
        dir.x = 0.0f;
        dir.y = 0.0f;
        dir.z = 0.0f;
    } else {
        s32 ia;
        s32 ib;

        ia = queue->cursor - 1 - following;
        if (ia < 0) {
            ia += queue->count;
        }
        ib = queue->cursor - following;
        if (ib < 0) {
            ib += queue->count;
        }
        dir.x = queue->vectors[0][ib].x - queue->vectors[0][ia].x;
        dir.y = queue->vectors[0][ib].y - queue->vectors[0][ia].y;
        dir.z = queue->vectors[0][ib].z - queue->vectors[0][ia].z;
        RwV3dNormalize(&dir, &dir);
    }
    dir.x *= prev1;
    dir.y *= prev1;
    dir.z *= prev1;
    acc.x += dir.x;
    acc.y += dir.y;
    acc.z += dir.z;
    if (queue->count < 2) {
        K_Assert("eff_after.c", 0x13A);
    }
    if (following == queue->count - 1) {
        dir.x = 0.0f;
        dir.y = 0.0f;
        dir.z = 0.0f;
    } else {
        s32 ia;
        s32 ib;

        ia = queue->cursor - 1 - following;
        if (ia < 0) {
            ia += queue->count;
        }
        ib = -2 - following + queue->cursor;
        if (ib < 0) {
            ib += queue->count;
        }
        dir.x = queue->vectors[0][ia].x - queue->vectors[0][ib].x;
        dir.y = queue->vectors[0][ia].y - queue->vectors[0][ib].y;
        dir.z = queue->vectors[0][ia].z - queue->vectors[0][ib].z;
        RwV3dNormalize(&dir, &dir);
    }
    dir.x *= next1;
    dir.y *= next1;
    dir.z *= next1;
    acc.x += dir.x;
    acc.y += dir.y;
    acc.z += dir.z;
    RwV3dNormalize(&acc, &acc);
    acc.x *= scale2;
    acc.y *= scale2;
    acc.z *= scale2;
    {
        s32 ia = queue->cursor - 1 - section;

        if (ia < 0) {
            ia += queue->count;
        }
        queue->offsets[0][1][ia] = acc;
    }

    /* Following section, normal side. */
    acc.x = 0.0f;
    acc.y = 0.0f;
    acc.z = 0.0f;
    following = section + 1;
    scale2 = w1 * effAfterSideSegmentLength(queue, section, 1);
    term = alpha1 * effAfterSectionTurnFactor(queue, section);
    scale2 = scale2 + term;
    effAfterSideAxis(queue, following, 1, &dir);
    dir.x *= mid1;
    dir.y *= mid1;
    dir.z *= mid1;
    acc.x += dir.x;
    acc.y += dir.y;
    acc.z += dir.z;
    if (queue->count < 2) {
        K_Assert("eff_after.c", 0x151);
    }
    if (following == 0) {
        dir.x = 0.0f;
        dir.y = 0.0f;
        dir.z = 0.0f;
    } else {
        s32 ia;
        s32 ib;

        ia = queue->cursor - 1 - following;
        if (ia < 0) {
            ia += queue->count;
        }
        ib = queue->cursor - following;
        if (ib < 0) {
            ib += queue->count;
        }
        dir.x = queue->vectors[1][ib].x - queue->vectors[1][ia].x;
        dir.y = queue->vectors[1][ib].y - queue->vectors[1][ia].y;
        dir.z = queue->vectors[1][ib].z - queue->vectors[1][ia].z;
        RwV3dNormalize(&dir, &dir);
    }
    dir.x *= prev1;
    dir.y *= prev1;
    dir.z *= prev1;
    acc.x += dir.x;
    acc.y += dir.y;
    acc.z += dir.z;
    if (queue->count < 2) {
        K_Assert("eff_after.c", 0x13A);
    }
    if (following == queue->count - 1) {
        dir.x = 0.0f;
        dir.y = 0.0f;
        dir.z = 0.0f;
    } else {
        s32 ia;
        s32 ib;

        ia = queue->cursor - 1 - following;
        if (ia < 0) {
            ia += queue->count;
        }
        ib = -2 - following + queue->cursor;
        if (ib < 0) {
            ib += queue->count;
        }
        dir.x = queue->vectors[1][ia].x - queue->vectors[1][ib].x;
        dir.y = queue->vectors[1][ia].y - queue->vectors[1][ib].y;
        dir.z = queue->vectors[1][ia].z - queue->vectors[1][ib].z;
        RwV3dNormalize(&dir, &dir);
    }
    dir.x *= next1;
    dir.y *= next1;
    dir.z *= next1;
    acc.x += dir.x;
    acc.y += dir.y;
    acc.z += dir.z;
    RwV3dNormalize(&acc, &acc);
    acc.x *= scale2;
    acc.y *= scale2;
    acc.z *= scale2;
    {
        s32 ia = queue->cursor - 1 - section;

        if (ia < 0) {
            ia += queue->count;
        }
        queue->offsets[1][1][ia] = acc;
    }
}

/* Returns the length of the segment `section` steps back from the newest sample on one edge ring (`side` 0 / 1) of
 * the trail (distance between ring samples index + 1 and index back, ring-buffer wrapped); asserts when `section` is
 * the last section. */
// FUN_001ECD90
f32 effAfterSideSegmentLength(void* queue, s32 section, s32 side)
{
    typedef struct RuntimeVectorHistory
    {
        u32 pad_0000[2];
        s32 count;
        s32 current;
        RwV3d* vectors[2];
    } RuntimeVectorHistory;

    RuntimeVectorHistory* history;
    s32 sampleIndex;
    RwV3d delta;

    history = queue;
    if (section == history->count - 1)
    {
        K_Assert("eff_after.c", 0x6fb);
    }

    sampleIndex = (-2 - section) + history->current;
    if (sampleIndex < 0)
    {
        sampleIndex += history->count;
    }
    delta = history->vectors[side][sampleIndex];
    sampleIndex = (history->current - 1) - section;
    if (sampleIndex < 0)
    {
        sampleIndex += history->count;
    }
    delta.x -= history->vectors[side][sampleIndex].x;
    delta.y -= history->vectors[side][sampleIndex].y;
    delta.z -= history->vectors[side][sampleIndex].z;
    return RwV3dLength(&delta);
}

/* Returns (1 - dot) / 2 of the normalised blade directions (second point minus first point) of two adjacent samples:
 * 0 for parallel, 1 for opposite directions. */
// FUN_001ECEC0
f32 effAfterSectionTurnFactor(void* queue, s32 section)
{
    typedef struct RuntimeVectorHistory
    {
        u32 pad_0000[2];
        s32 count;
        s32 current;
        RwV3d* positions;
        RwV3d* normals;
    } RuntimeVectorHistory;

    RuntimeVectorHistory* history;
    s32 sampleIndex;
    RwV3d first;
    RwV3d second;

    history = queue;
    if (section == history->count - 1)
    {
        K_Assert("eff_after.c", 0x70c);
    }

    sampleIndex = (history->current - 1) - section;
    if (sampleIndex < 0)
    {
        sampleIndex += history->count;
    }
    first = history->normals[sampleIndex];
    first.x -= history->positions[sampleIndex].x;
    first.y -= history->positions[sampleIndex].y;
    first.z -= history->positions[sampleIndex].z;
    RwV3dNormalize(&first, &first);

    sampleIndex = (-2 - section) + history->current;
    if (sampleIndex < 0)
    {
        sampleIndex += history->count;
    }
    second = history->normals[sampleIndex];
    second.x -= history->positions[sampleIndex].x;
    second.y -= history->positions[sampleIndex].y;
    second.z -= history->positions[sampleIndex].z;
    RwV3dNormalize(&second, &second);

    return (1.0f - (first.x * second.x + first.y * second.y + first.z * second.z)) / 2.0f;
}

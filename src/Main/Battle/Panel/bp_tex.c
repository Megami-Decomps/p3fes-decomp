#include "Main/Battle/Panel/bp_tex.h"
#include "rw/std/stdlib.h"
#include "Main/Battle/Panel/bp_panelWork.h"
#include "Kosaka/k_assert.h"
#include "tmx.h"
#include "rw/rwplcore.h"
#include "rw/rwcore.h"
#include "Kernel/Kwln/kwln.h"
#include "libc.h"
#include "rwEngineCalls.h"
#include "Main/Battle/Panel/bp_rootIds.h"

#define BCM_29_STATE(state, value) (*setStatePtr)((state), (void *)(value))
#define BCM_29_QUAD(vertices, count, a, b, c) (*setQuadPtr)((RwIm2DVertex *)(vertices), (count), (a), (b), (c))
#define BCM_29_STATE2(state, value) (*setStatePtr2)((state), (void *)(value))
#define BCM_2AE_STATE(state, value) (*pRender)((state), (void *)(value))
#define BCM_2AE_QUAD(vertices, count, a, b, c) (*pQuad)((RwIm2DVertex *)(vertices), (count), (a), (b), (c))




extern f32 sinf(f32 value);
extern f32 FUN_0052e6d8(f32 value);

extern f32 func_0052ea18(f32 y, f32 x);
extern f32 sqrtf(f32 value);

typedef struct BpTexTexture
{
    u32 unused;
    BpTexFrameData* frames;
    RwRaster** rasters;
    u32 rasterCount;
    u32 frameCount;
} BpTexTexture;

// Header of the sprite file the panel textures are built from
typedef struct BpTexSprHeader
{
    u32 unused0000;          // 0x00. 1 in all 16 files read (nothing reads it)
    u32 unused0004;          // 0x04. 0 in all 16 files read (nothing reads it)
    char magic[4];           // 0x08. "SPR0"
    u32 headerSize;          // 0x0c. 0x20: the header's own length
    u32 payloadSize;         // 0x10. File size - 4
    u16 rasterCount;         // 0x14
    u16 frameCount;          // 0x16
    u32 rasterTableOffset;   // 0x18
    u32 frameTableOffset;    // 0x1c
} BpTexSprHeader;

// 8 bytes. Table entry pointing at a raster or frame inside the sprite file
typedef struct BpTexSprEntry
{
    u32 unused0000;  // 0x00. SPR files: the first word of every raster / frame table entry is 0 (385 entries read), only offset is read
    u32 offset;  // 0x04. From the start of the file
} BpTexSprEntry;

// Frame record inside the sprite file
typedef struct BpTexSprFrame
{
    u32 unused0000;   // 0x00. 0 in all 335 frames read
    char name[16];    // 0x04. NUL-terminated Shift-JIS frame name (empty on some frames)
    u32 rasterIndex;  // 0x14
    u32 id;           // 0x18
    u8 unused001c[0x38];  // 0x1c. SPR files: zero except +0x2c (49 frames) and +0x34, +0x38, +0x40 (27 frames): file data nothing reads
    s32 left;         // 0x54
    s32 top;          // 0x58
    s32 right;        // 0x5c
    s32 bottom;       // 0x60
    u32 colors[4];    // 0x64
} BpTexSprFrame;





/* measured: bpTexCreateFromSpr nd 146 -> 0 with opt_rotateloops off, preserving the entry jump of the four-color loop.
 * On this typed body, optimization_level 2 instead of 3 gives nd 122; schedule on gives nd 366. */
#pragma push
#pragma optimization_level 3
/* Removing this loses bpTexCreateFromSpr (MATCH nd0 -> MISMATCH nd366) - measured. */
#pragma schedule off
#pragma opt_rotateloops off
/* Build a sprite-sheet texture (frames + rasters) from SPR file data.
 * From an SPR file image (BpTexSprHeader) allocates a BpTexTexture of 0x14 + frameCount * sizeof(BpTexFrameData)
 * bytes, fills the frames and creates each raster (bpTexCreateTmxRaster). */
// Provisional name: 'Spr' is the tree's own name for the sprite container (BpTexSprHeader); the file format is not named by a retail string
// FUN_0021C9F0
void* bpTexCreateFromSpr(void* sprMemory)
{
    u8* file;
    const BpTexSprHeader* source;
    BpTexTexture* texture;
    BpTexFrameData* frameBase;
    BpTexSprEntry* rasterTable;
    BpTexSprEntry* frameTable;
    s32 i;
    u32 allocationSize;

    file = sprMemory;
    source = sprMemory;
    allocationSize = 0;
    allocationSize += 0x14;
    allocationSize += (u32)source->frameCount * sizeof(BpTexFrameData);
    allocationSize += (u32)source->rasterCount * 4;
    texture = (BpTexTexture*)RwMalloc(allocationSize, rwMEMHINTDUR_GLOBAL);
    frameBase = (BpTexFrameData*)(texture + 1);
    texture->frames = frameBase;
    texture->rasters = (RwRaster**)(frameBase + source->frameCount);
    texture->frameCount = source->frameCount;
    texture->rasterCount = source->rasterCount;

    rasterTable = (BpTexSprEntry*)(file + source->rasterTableOffset);
    for (i = 0; i < source->rasterCount; i++)
    {
        BpTexSprEntry* entry;
        RwRaster* raster;

        entry = &rasterTable[i];
        raster = bpTexCreateTmxRaster(file + entry->offset);
        texture->rasters[i] = raster;
    }

    frameTable = (BpTexSprEntry*)(file + source->frameTableOffset);
    for (i = 0; i < source->frameCount; i++)
    {
        BpTexSprEntry* entry;
        BpTexFrameData* frame;
        BpTexSprFrame* frameSource;
        u32 color;
        s32 j;

        entry = &frameTable[i];
        frameSource = (BpTexSprFrame*)(file + entry->offset);
        frame = texture->frames + i;
        frame->texture = texture;
        frame->rasterIndex = frameSource->rasterIndex;
        frame->id = frameSource->id;
        frame->width = frameSource->right - frameSource->left;
        frame->height = frameSource->bottom - frameSource->top;
        frame->x = frameSource->left;
        frame->y = frameSource->top;
        j = 0;
        while (j < 4)
        {
            color = frameSource->colors[j];
            frame->corners[j].red = (u8)(((color >> 24) * 0xff) >> 7);
            frame->corners[j].green = (u8)((((color >> 16) & 0xff) * 0xff) >> 7);
            frame->corners[j].blue = (u8)((((color >> 8) & 0xff) * 0xff) >> 7);
            frame->corners[j].alpha = (u8)(((color & 0xff) * 0xff) >> 7);
            j++;
        }
    }

    return texture;
}
#pragma pop
#pragma opt_rotateloops reset
#pragma optimization_level 2
#pragma opt_common_subs on


// Provisional name: never ran in the counter runs; frees the rasters and the BpTexTexture; the 'Spr' reading is as for Create
// FUN_0021CC20
void bpTexDestroy(void* textureData)
{
    BpTexTexture* texture = (BpTexTexture*)textureData;
    s32 i;

    for (i = 0; i < (s32)texture->rasterCount; i++)
    {
        func_004cde90(texture->rasters[i]);
    }
    RwFree(texture);
}
// FUN_0021CCA0
void* bpTexGetFrame(void* textureData, s32 index)
{
    BpTexTexture* texture = (BpTexTexture*)textureData;

    if (texture == NULL)
    {
        return NULL;
    }
    return &texture->frames[index];
}

// FUN_0021CCE0
RwRaster* bpTexGetFrameRaster(const BpTexFrameData* frame)
{
    BpTexTexture* texture = frame->texture;

    return texture->rasters[frame->rasterIndex];
}

/* Normalised UV rectangle of a frame.
 * Converts the frame's x/y/width/height into normalised u0,v0,u1,v1 of its raster (rasterWidth/Height) written to
 * uv[4]. */
// FUN_0021cd00
void bpTexGetFrameUv(void* frameData, f32* uv)
{
    BpTexFrameData* frame;
    BpTexTexture* texture;
    RwRaster* raster;

    frame = (BpTexFrameData*)frameData;
    texture = frame->texture;
    raster = texture->rasters[frame->rasterIndex];
    {
        f32 xRange[2] = {0};

        xRange[0] = (f32)frame->x;
        xRange[1] = (f32)(frame->x + frame->width);
        {
            f32 yRange[2] = {0};
            s32 rasterWidth;
            s32 rasterHeight;

            yRange[0] = (f32)frame->y;
            yRange[1] = (f32)(frame->y + frame->height);
            rasterWidth = raster->width;
            rasterHeight = raster->height;

            if ((~frame->id & 1) != 0)
            {
                uv[0] = xRange[0] / (f32)rasterWidth;
                uv[2] = xRange[1] / (f32)rasterWidth;
            }
            else
            {
                uv[0] = xRange[1] / (f32)rasterWidth;
                uv[2] = xRange[0] / (f32)rasterWidth;
            }

            if ((~frame->id & 2) != 0)
            {
                uv[1] = yRange[0] / (f32)rasterHeight;
                uv[3] = yRange[1] / (f32)rasterHeight;
            }
            else
            {
                uv[1] = yRange[1] / (f32)rasterHeight;
                uv[3] = yRange[0] / (f32)rasterHeight;
            }
        }
    }
}


/* UV rectangle of a frame for a draw mode.
 * Like bpTexGetFrameUv with a mode argument that flips/swaps the rectangle. */
// Provisional name: the 8 modes (flip/rotate selectors) are not named
// FUN_0021cec0
void bpTexGetFrameUvMode(BpTexFrameData* frame, f32* uv, u32 mode)
{
    BpTexTexture* texture;
    RwRaster* raster;

    texture = frame->texture;
    raster = texture->rasters[frame->rasterIndex];
    {
        f32 xRange[2] = {0};

        xRange[0] = (f32)frame->x;
        xRange[1] = (f32)(frame->x + frame->width);
        {
            f32 yRange[2] = {0};
            s32 rasterWidth;
            s32 rasterHeight;
            u32 xMode;
            u32 yMode;

            yRange[0] = (f32)frame->y;
            yRange[1] = (f32)(frame->y + frame->height);
            rasterWidth = raster->width;
            rasterHeight = raster->height;

            switch (mode)
            {
            case 0:
                xMode = 0;
                yMode = 1;
                break;
            case 1:
                xMode = 2;
                yMode = 0;
                break;
            case 2:
                xMode = 0;
                yMode = 2;
                break;
            case 3:
                xMode = 1;
                yMode = 0;
                break;
            case 4:
                xMode = 2;
                yMode = 1;
                break;
            case 5:
                xMode = 2;
                yMode = 2;
                break;
            case 6:
                xMode = 2;
                yMode = 1;
                break;
            case 7:
                xMode = 1;
                yMode = 1;
                break;
            }

            switch (xMode)
            {
            case 0:
                if ((~frame->id & 1) != 0)
                {
                    uv[0] = xRange[0] / (f32)rasterWidth;
                    uv[2] = xRange[1] / (f32)rasterWidth;
                }
                else
                {
                    uv[0] = xRange[1] / (f32)rasterWidth;
                    uv[2] = xRange[0] / (f32)rasterWidth;
                }
                break;
            case 1:
                if ((~frame->id & 1) != 0)
                {
                    uv[0] = xRange[0] / (f32)rasterWidth;
                    uv[2] = (xRange[0] + 1.0f) / (f32)rasterWidth;
                }
                else
                {
                    uv[0] = xRange[1] / (f32)rasterWidth;
                    uv[2] = (xRange[1] - 1.0f) / (f32)rasterWidth;
                }
                break;
            case 2:
                if ((~frame->id & 1) != 0)
                {
                    uv[0] = (xRange[1] - 1.0f) / (f32)rasterWidth;
                    uv[2] = xRange[1] / (f32)rasterWidth;
                }
                else
                {
                    uv[0] = (xRange[0] + 1.0f) / (f32)rasterWidth;
                    uv[2] = xRange[0] / (f32)rasterWidth;
                }
                break;
            }

            switch (yMode)
            {
            case 0:
                if ((~frame->id & 2) != 0)
                {
                    uv[1] = yRange[0] / (f32)rasterHeight;
                    uv[3] = yRange[1] / (f32)rasterHeight;
                }
                else
                {
                    uv[1] = yRange[1] / (f32)rasterHeight;
                    uv[3] = yRange[0] / (f32)rasterHeight;
                }
                break;
            case 1:
                if ((~frame->id & 2) != 0)
                {
                    uv[1] = yRange[0] / (f32)rasterHeight;
                    uv[3] = (yRange[0] + 1.0f) / (f32)rasterHeight;
                }
                else
                {
                    uv[1] = yRange[1] / (f32)rasterHeight;
                    uv[3] = (yRange[1] - 1.0f) / (f32)rasterHeight;
                }
                break;
            case 2:
                if ((~frame->id & 2) != 0)
                {
                    uv[1] = (yRange[1] - 1.0f) / (f32)rasterHeight;
                    uv[3] = yRange[1] / (f32)rasterHeight;
                }
                else
                {
                    uv[1] = (yRange[0] + 1.0f) / (f32)rasterHeight;
                    uv[3] = yRange[0] / (f32)rasterHeight;
                }
                break;
            }
        }
    }
}

/* Initialise a quad's UVs, colours and depth from a sprite frame.
 * For the four Im2D vertices of the quad: u/v from bpTexGetFrameUv, reciprocalDepth = 1 / camera->nearPlane, depth =
 * RwIm2DGetNearScreenZ(), colours from the frame's corner colours. */
// FUN_0021D3B0
void bpTexSetQuadFrame(void* destination, void* frameData)
{
    RwIm2DVertex* quad = (RwIm2DVertex*)destination;
    BpTexFrameData* frame = (BpTexFrameData*)frameData;
    RwCamera* camera;
    f32 uv[4];
    f32 reciprocalDepth;

    camera = kwlnGetMainCamera();
    reciprocalDepth = 1.0f / camera->nearPlane;
    bpTexGetFrameUv(frame, uv);
    quad[0].u.els.u = uv[0];
    quad[0].u.els.v = uv[1];
    quad[0].u.els.recipZ = reciprocalDepth;
    quad[0].u.els.scrVertex.z = RwIm2DGetNearScreenZ();
    quad[0].u.els.color.r = (f32)frame->corners[0].red;
    quad[0].u.els.color.g = (f32)frame->corners[0].green;
    quad[0].u.els.color.b = (f32)frame->corners[0].blue;
    quad[0].u.els.color.a = (f32)frame->corners[0].alpha;
    quad[1].u.els.u = uv[2];
    quad[1].u.els.v = uv[1];
    quad[1].u.els.recipZ = reciprocalDepth;
    quad[1].u.els.scrVertex.z = RwIm2DGetNearScreenZ();
    quad[1].u.els.color.r = (f32)frame->corners[1].red;
    quad[1].u.els.color.g = (f32)frame->corners[1].green;
    quad[1].u.els.color.b = (f32)frame->corners[1].blue;
    quad[1].u.els.color.a = (f32)frame->corners[1].alpha;
    quad[2].u.els.u = uv[2];
    quad[2].u.els.v = uv[3];
    quad[2].u.els.recipZ = reciprocalDepth;
    quad[2].u.els.scrVertex.z = RwIm2DGetNearScreenZ();
    quad[2].u.els.color.r = (f32)frame->corners[2].red;
    quad[2].u.els.color.g = (f32)frame->corners[2].green;
    quad[2].u.els.color.b = (f32)frame->corners[2].blue;
    quad[2].u.els.color.a = (f32)frame->corners[2].alpha;
    quad[3].u.els.u = uv[0];
    quad[3].u.els.v = uv[3];
    quad[3].u.els.recipZ = reciprocalDepth;
    quad[3].u.els.scrVertex.z = RwIm2DGetNearScreenZ();
    quad[3].u.els.color.r = (f32)frame->corners[3].red;
    quad[3].u.els.color.g = (f32)frame->corners[3].green;
    quad[3].u.els.color.b = (f32)frame->corners[3].blue;
    quad[3].u.els.color.a = (f32)frame->corners[3].alpha;
}

// FUN_0021D890
void bpTexSetQuadCorners(void* destination, const f32* vertices)
{
    RwIm2DVertex* quad = (RwIm2DVertex*)destination;

    quad[0].u.els.scrVertex.x = vertices[0];
    quad[0].u.els.scrVertex.y = vertices[1];
    quad[1].u.els.scrVertex.x = vertices[2];
    quad[1].u.els.scrVertex.y = vertices[3];
    quad[2].u.els.scrVertex.x = vertices[4];
    quad[2].u.els.scrVertex.y = vertices[5];
    quad[3].u.els.scrVertex.x = vertices[6];
    quad[3].u.els.scrVertex.y = vertices[7];
}

// FUN_0021D8E0
void bpTexSetQuadRect(void* destination, const f32* rect)
{
    RwIm2DVertex* quad = (RwIm2DVertex*)destination;

    quad[0].u.els.scrVertex.x = rect[0];
    quad[0].u.els.scrVertex.y = rect[1];
    quad[1].u.els.scrVertex.x = rect[0] + rect[2];
    quad[1].u.els.scrVertex.y = rect[1];
    quad[2].u.els.scrVertex.x = rect[0] + rect[2];
    quad[2].u.els.scrVertex.y = rect[1] + rect[3];
    quad[3].u.els.scrVertex.x = rect[0];
    quad[3].u.els.scrVertex.y = rect[1] + rect[3];
}

// FUN_0021D950
void bpTexSetQuadColor(void* destination, const u8* color)
{
    RwIm2DVertex* quad = (RwIm2DVertex*)destination;

    quad[0].u.els.color.r = (f32)color[0];
    quad[0].u.els.color.g = (f32)color[1];
    quad[0].u.els.color.b = (f32)color[2];
    quad[0].u.els.color.a = (f32)color[3];
    quad[1].u.els.color.r = (f32)color[0];
    quad[1].u.els.color.g = (f32)color[1];
    quad[1].u.els.color.b = (f32)color[2];
    quad[1].u.els.color.a = (f32)color[3];
    quad[2].u.els.color.r = (f32)color[0];
    quad[2].u.els.color.g = (f32)color[1];
    quad[2].u.els.color.b = (f32)color[2];
    quad[2].u.els.color.a = (f32)color[3];
    quad[3].u.els.color.r = (f32)color[0];
    quad[3].u.els.color.g = (f32)color[1];
    quad[3].u.els.color.b = (f32)color[2];
    quad[3].u.els.color.a = (f32)color[3];
}

/* Set an individual RGBA colour for each vertex of a quad.
 * Stores colors[0..3] into the four vertex colours. */
// FUN_0021DD60
void bpTexSetQuadCornerColors(void* destination, const BpTexColor* colors)
{
    RwIm2DVertex* quad = (RwIm2DVertex*)destination;

    quad[0].u.els.color.r = (f32)colors[0].red;
    quad[0].u.els.color.g = (f32)colors[0].green;
    quad[0].u.els.color.b = (f32)colors[0].blue;
    quad[0].u.els.color.a = (f32)colors[0].alpha;
    quad[1].u.els.color.r = (f32)colors[1].red;
    quad[1].u.els.color.g = (f32)colors[1].green;
    quad[1].u.els.color.b = (f32)colors[1].blue;
    quad[1].u.els.color.a = (f32)colors[1].alpha;
    quad[2].u.els.color.r = (f32)colors[2].red;
    quad[2].u.els.color.g = (f32)colors[2].green;
    quad[2].u.els.color.b = (f32)colors[2].blue;
    quad[2].u.els.color.a = (f32)colors[2].alpha;
    quad[3].u.els.color.r = (f32)colors[3].red;
    quad[3].u.els.color.g = (f32)colors[3].green;
    quad[3].u.els.color.b = (f32)colors[3].blue;
    quad[3].u.els.color.a = (f32)colors[3].alpha;
}

#pragma push
#pragma opt_propagation off /* measured: bpTexSetQuadRotated nd 11 -> 0 together with opt_pulloutconstants off (neither alone) */
#pragma opt_pulloutconstants off
/* Place a quad around a centre, rotated to a direction vector.
 * Rotates the quad corners (sine/cosine of the angle of the direction vector, atan via x0052ea18) around the centre
 * with the given size. */
// FUN_0021e170
void bpTexSetQuadRotated(void* destination,
                   const f32* center,
                   const f32* direction,
                   const f32* size)
{
    RwIm2DVertex* quad = (RwIm2DVertex*)destination;
    f32 sourcePoints[4][2];
    f32* nextPoint;
    f32* point;
    f32 length;
    f32 angle;
    f32 sine;
    f32 cosine;
    f32 y;
    f32 x;
    f32 rotatedX;
    f32 rotatedY;
    f32 cx;
    f32 cy;
    s32 i;
    s32 j;

    length = sqrtf(direction[0] * direction[0] +
                   direction[1] * direction[1]);
    angle = func_0052ea18(direction[0] / length,
                          -(direction[1] / length));
    sourcePoints[0][0] = -size[0] / 2.0f;
    sourcePoints[0][1] = -size[1] / 2.0f;
    sourcePoints[1][0] = size[0] / 2.0f;
    sourcePoints[1][1] = sourcePoints[0][1];
    sourcePoints[2][0] = sourcePoints[1][0];
    sourcePoints[2][1] = size[1] / 2.0f;
    sourcePoints[3][0] = sourcePoints[0][0];
    sourcePoints[3][1] = sourcePoints[2][1];
    for (i = 0; i < 4; i++)
    {
        point = sourcePoints[i];
        nextPoint = point + 1;
        y = *nextPoint;
        x = *point;
        sine = sinf(angle);
        cosine = FUN_0052e6d8(angle);
        rotatedX = x * cosine - y * sine;
        sine = sinf(angle);
        cosine = FUN_0052e6d8(angle);
        rotatedY = x * sine + y * cosine;
        point[0] = rotatedX;
        nextPoint[0] = rotatedY;
    }
    j = 0;
    cx = center[0];
    cy = center[1];
    while (j < 4)
    {
        point = sourcePoints[j];
        point[0] += cx;
        point[1] += cy;
        j++;
    }
    quad[0].u.els.scrVertex.x = sourcePoints[0][0];
    quad[0].u.els.scrVertex.y = sourcePoints[0][1];
    quad[1].u.els.scrVertex.x = sourcePoints[1][0];
    quad[1].u.els.scrVertex.y = sourcePoints[1][1];
    quad[2].u.els.scrVertex.x = sourcePoints[2][0];
    quad[2].u.els.scrVertex.y = sourcePoints[2][1];
    quad[3].u.els.scrVertex.x = sourcePoints[3][0];
    quad[3].u.els.scrVertex.y = sourcePoints[3][1];
}
#pragma pop

/* Initialise a quad from a frame with a flip/orientation mode.
 * Like bpTexSetQuadFrame with a mode that selects flipped UV orders and colours (via bpTexGetFrameUvMode). */
// Provisional name: ablation: only banner-a changes (x 200-423, y 104-113, 1,933 px): the thin dark bar joining the two diamond end caps under the 'Strike Attack' banner vanishes and the right cap sits elsewhere; the function has 37 callers and the 0..7 mode values (mirrored UV / colour orders) are not named or read per caller
// FUN_0021e380
void bpTexSetQuadFrameMode(void* destination, void* frameData, u32 mode)
{
    RwIm2DVertex* quad = (RwIm2DVertex*)destination;
    BpTexFrameData* frame;
    RwCamera* camera;
    const BpTexColor* firstColor;
    const BpTexColor* secondColor;
    const BpTexColor* thirdColor;
    const BpTexColor* fourthColor;
    f32 uv[4];
    f32 reciprocalDepth;

    camera = kwlnGetMainCamera();
    frame = (BpTexFrameData*)frameData;
    reciprocalDepth = 1.0f / camera->nearPlane;
    switch (mode)
    {
        case 0:
            bpTexGetFrameUvMode(frame, uv, 0);
            firstColor = &frame->corners[0];
            secondColor = &frame->corners[1];
            thirdColor = &frame->corners[1];
            fourthColor = &frame->corners[0];
            break;
        case 1:
            bpTexGetFrameUvMode(frame, uv, 1);
            firstColor = &frame->corners[1];
            secondColor = &frame->corners[1];
            thirdColor = &frame->corners[2];
            fourthColor = &frame->corners[2];
            break;
        case 2:
            bpTexGetFrameUvMode(frame, uv, 2);
            firstColor = &frame->corners[3];
            secondColor = &frame->corners[2];
            thirdColor = &frame->corners[2];
            fourthColor = &frame->corners[3];
            break;
        case 3:
            bpTexGetFrameUvMode(frame, uv, 3);
            firstColor = &frame->corners[0];
            secondColor = &frame->corners[0];
            thirdColor = &frame->corners[3];
            fourthColor = &frame->corners[3];
            break;
        case 4:
            bpTexGetFrameUvMode(frame, uv, 4);
            firstColor = &frame->corners[1];
            secondColor = &frame->corners[1];
            thirdColor = &frame->corners[1];
            fourthColor = &frame->corners[1];
            break;
        case 5:
            bpTexGetFrameUvMode(frame, uv, 5);
            firstColor = &frame->corners[2];
            secondColor = &frame->corners[2];
            thirdColor = &frame->corners[2];
            fourthColor = &frame->corners[2];
            break;
        case 6:
            bpTexGetFrameUvMode(frame, uv, 6);
            firstColor = &frame->corners[3];
            secondColor = &frame->corners[3];
            thirdColor = &frame->corners[3];
            fourthColor = &frame->corners[3];
            break;
        case 7:
            bpTexGetFrameUvMode(frame, uv, 7);
            firstColor = &frame->corners[0];
            secondColor = &frame->corners[0];
            thirdColor = &frame->corners[0];
            fourthColor = &frame->corners[0];
            break;
    }
    quad[0].u.els.u = uv[0];
    quad[0].u.els.v = uv[1];
    quad[0].u.els.recipZ = reciprocalDepth;
    quad[0].u.els.scrVertex.z = RwIm2DGetNearScreenZ();
    quad[0].u.els.color.r = (f32)firstColor->red;
    quad[0].u.els.color.g = (f32)firstColor->green;
    quad[0].u.els.color.b = (f32)firstColor->blue;
    quad[0].u.els.color.a = (f32)firstColor->alpha;
    quad[1].u.els.u = uv[2];
    quad[1].u.els.v = uv[1];
    quad[1].u.els.recipZ = reciprocalDepth;
    quad[1].u.els.scrVertex.z = RwIm2DGetNearScreenZ();
    quad[1].u.els.color.r = (f32)secondColor->red;
    quad[1].u.els.color.g = (f32)secondColor->green;
    quad[1].u.els.color.b = (f32)secondColor->blue;
    quad[1].u.els.color.a = (f32)secondColor->alpha;
    quad[2].u.els.u = uv[2];
    quad[2].u.els.v = uv[3];
    quad[2].u.els.recipZ = reciprocalDepth;
    quad[2].u.els.scrVertex.z = RwIm2DGetNearScreenZ();
    quad[2].u.els.color.r = (f32)thirdColor->red;
    quad[2].u.els.color.g = (f32)thirdColor->green;
    quad[2].u.els.color.b = (f32)thirdColor->blue;
    quad[2].u.els.color.a = (f32)thirdColor->alpha;
    quad[3].u.els.u = uv[0];
    quad[3].u.els.v = uv[3];
    quad[3].u.els.recipZ = reciprocalDepth;
    quad[3].u.els.scrVertex.z = RwIm2DGetNearScreenZ();
    quad[3].u.els.color.r = (f32)fourthColor->red;
    quad[3].u.els.color.g = (f32)fourthColor->green;
    quad[3].u.els.color.b = (f32)fourthColor->blue;
    quad[3].u.els.color.a = (f32)fourthColor->alpha;
}

// Provisional name: maps a draw-order integer (0..65535) to a depth between the main camera's near and far planes; 'Depth' vs 'Order depth'
// FUN_0021ea00
f32 bpTexGetDepth(s32 duration)
{
    RwCamera* camera;
    f32 nearPlane;
    f32 maxDepth;
    f32 farPlane;
    f32 value;
    u32 unsignedDuration;

    camera = kwlnGetMainCamera();
    nearPlane = camera->nearPlane;
    camera = kwlnGetMainCamera();
    farPlane = camera->farPlane;
    unsignedDuration = (u32)duration;
    maxDepth = 65535.0f;
    value = (f32)unsignedDuration;
    return ((-maxDepth * nearPlane) * farPlane) /
           ((-maxDepth * farPlane) -
            (value - maxDepth) * (farPlane - nearPlane));
}

// FUN_0021EAC0
void bpTexSetQuadDepth(void* destination, f32 value)
{
    RwIm2DVertex* quad = (RwIm2DVertex*)destination;

    quad[0].u.els.scrVertex.z = value;
    quad[1].u.els.scrVertex.z = value;
    quad[2].u.els.scrVertex.z = value;
    quad[3].u.els.scrVertex.z = value;
}

// Provisional name: argument is (u0, v0, u1, v1): 'Corners' vs 'Rect' wording
// FUN_0021EAE0
void bpTexSetQuadUvCorners(void* destination, const f32* rect)
{
    RwIm2DVertex* quad = (RwIm2DVertex*)destination;
    RwCamera* camera;
    f32 reciprocalDepth;

    camera = kwlnGetMainCamera();
    reciprocalDepth = 1.0f / camera->nearPlane;
    quad[0].u.els.u = rect[0];
    quad[0].u.els.v = rect[1];
    quad[0].u.els.recipZ = reciprocalDepth;
    quad[1].u.els.u = rect[2];
    quad[1].u.els.v = rect[1];
    quad[1].u.els.recipZ = reciprocalDepth;
    quad[2].u.els.u = rect[2];
    quad[2].u.els.v = rect[3];
    quad[2].u.els.recipZ = reciprocalDepth;
    quad[3].u.els.u = rect[0];
    quad[3].u.els.v = rect[3];
    quad[3].u.els.recipZ = reciprocalDepth;
}

/* Set the UV rectangle (u, v, w, h) of a quad.
 * u/v of the four vertices from rect = (u, v, width, height) plus reciprocalDepth. */
// Provisional name: argument is (u, v, w, h)
// FUN_0021EB80
void bpTexSetQuadUvRect(void* destination, const f32* rect)
{
    RwIm2DVertex* quad = (RwIm2DVertex*)destination;
    RwCamera* camera;
    f32 reciprocalDepth;

    camera = kwlnGetMainCamera();
    reciprocalDepth = 1.0f / camera->nearPlane;
    quad[0].u.els.u = rect[0];
    quad[0].u.els.v = rect[1];
    quad[0].u.els.recipZ = reciprocalDepth;
    quad[1].u.els.u = rect[0] + rect[2];
    quad[1].u.els.v = rect[1];
    quad[1].u.els.recipZ = reciprocalDepth;
    quad[2].u.els.u = rect[0] + rect[2];
    quad[2].u.els.v = rect[1] + rect[3];
    quad[2].u.els.recipZ = reciprocalDepth;
    quad[3].u.els.u = rect[0];
    quad[3].u.els.v = rect[1] + rect[3];
    quad[3].u.els.recipZ = reciprocalDepth;
}


/* Retail 0x0021ec40-0x0021f080: TMX format selection, palette upload, and
 * format-specific row-major pixel copies. */
// FUN_0021EC40
RwRaster* bpTexCreateTmxRaster(void* tmxMemory)
{
    typedef struct BpTexPalette {
        const u32* colors;
        u32 flags;
    } BpTexPalette;
    const u8* source;
    BpTexPalette paletteView;
    s32 depth;
    RwRaster* raster;
    const TmxHeader* header;
    u8* paletteOut;
    u8* pixelsOut;
    s32 rasterFlags;
    s32 paletteIndex8;
    s32 paletteIndex4;
    s32 column32;
    s32 row32;
    s32 row24;
    s32 column24;
    s32 row8;
    s32 column8;
    s32 row4;
    s32 column4;

    paletteView.flags = 0;
    source = (const u8*)tmxMemory;
    header = (const TmxHeader*)source;
    {
        s32 decodedDepth;
        decodedDepth = 0;
        switch (header->pixelFormat)
        {
        case 0:
            decodedDepth = 0x20;
            break;
        case 1:
            decodedDepth = 0x18;
            break;
        case TMX_PSMCT16:
        case TMX_PSMCT16S:
            decodedDepth = 0x10;
            break;
        case TMX_PSMT8:
        case TMX_PSMT8H:
            decodedDepth = 8;
            break;
        case TMX_PSMT4:
        case TMX_PSMT4HL:
        case TMX_PSMT4HH:
            decodedDepth = 4;
            break;
        }
        depth = decodedDepth;
    }
    if (depth == 0)
    {
        K_ASSERT(false, 0x65);
    }
    source += 0x40;
    switch (depth)
    {
    case 8:
        paletteView.colors = (const u32*)source;
        source += (u32)header->paletteCount << 10;
        paletteView.flags |= BP_PALETTE_FLAG_HAS_COLORS;
        break;
    case 4:
        paletteView.colors = (const u32*)source;
        source += (u32)header->paletteCount << 6;
        paletteView.flags |= BP_PALETTE_FLAG_HAS_COLORS;
        break;
    }
    rasterFlags = 0;
    rasterFlags |= rwRASTERTYPETEXTURE;
    switch (depth)
    {
    case 0x20:
        rasterFlags |= rwRASTERFORMAT8888;
        break;
    case 0x18:
        rasterFlags |= rwRASTERFORMAT888;
        break;
    case 8:
        rasterFlags |= (rwRASTERFORMATPAL8 | rwRASTERFORMAT8888);
        break;
    case 4:
        rasterFlags |= (rwRASTERFORMATPAL4 | rwRASTERFORMAT8888);
        break;
    default:
        K_ASSERT(false, 0x8d);
        break;
    }
    raster = RwRasterCreate(header->width, header->height, depth, rasterFlags);
    if (paletteView.flags & BP_PALETTE_FLAG_HAS_COLORS)
    {
        const u32* colors = paletteView.colors;
        paletteOut = (u8*)func_004cdf30(raster, 1);
        switch (depth)
        {
        case 8:
            for (paletteIndex8 = 0; paletteIndex8 < 0x100; paletteIndex8++)
            {
                *(u32*)paletteOut = *colors;
                colors++;
                paletteOut += 4;
            }
            break;
        case 4:
            for (paletteIndex4 = 0; paletteIndex4 < 0x10; paletteIndex4++)
            {
                *(u32*)paletteOut = *colors;
                colors++;
                paletteOut += 4;
            }
            break;
        }
        func_004cde40(raster);
    }
    pixelsOut = func_004ce200(raster, 0, 1);
    switch (depth)
    {
    case 0x20:
        for (row32 = 0; row32 < (s32)header->height; row32++)
        {
            for (column32 = 0; column32 < (s32)header->width; column32++)
            {
                *(s32*)pixelsOut = *(const s32*)source;
                source += 4;
                pixelsOut += 4;
            }
        }
        break;
    case 0x18:
        for (row24 = 0; row24 < (s32)header->height; row24++)
        {
            for (column24 = 0; column24 < (s32)header->width * 3; column24++)
            {
                *pixelsOut = *source;
                source += 1;
                pixelsOut += 1;
            }
        }
        break;
    case 8:
        for (row8 = 0; row8 < (s32)header->height; row8++)
        {
            for (column8 = 0; column8 < (s32)header->width; column8++)
            {
                *pixelsOut = *source;
                source += 1;
                pixelsOut += 1;
            }
        }
        break;
    case 4:
        for (row4 = 0; row4 < (s32)header->height; row4++)
        {
            for (column4 = 0; column4 < (s32)header->width >> 3; column4++)
            {
                *(s32*)pixelsOut = *(const s32*)source;
                source += 4;
                pixelsOut += 4;
            }
        }
        break;
    }
    func_004cde00(raster);
    return raster;
}







// Element addresses are held as pointer values: b210 adds base + scaled index before the member displacement (docs/matching-levers.md E.5).
// Element addresses are held as pointer values: b210 adds base + scaled index before the member displacement (docs/matching-levers.md E.5).
/* W454 frame work: buffered rect/quad scratch and direct previous reads
 * reduced this function from 0x1f0/496B, nd7333 to 0x110/272B, nd7288.
 * Retail remains 0xd0/208B; the frame excess is now s5-s7 vs f28-f31. */
/* Residual: the tail dispatch is laid out around labelled jumps in retail (nd 399, 2924 bytes against 2960) and itemFlags[] needs the base-first addu of a raw byte offset. */
/*
 * The command panel stores all of its render records in one work area.  The
 * retail code uses the records as packed byte arrays; keeping the addressing
 * in these small helpers makes the state-machine routines below considerably
 * easier to audit than a collection of magic pointer casts.
 */









/* Removing this loses bcmPanelRefreshOperationRows (MATCH nd0 -> MISMATCH nd19) - measured W302. */



// Previous body was a wrong-helper stub unrelated to retail (1296B window).
// Rewritten from disasm: retail dispatches per-record state via a switch
// (case 0/2 shared, case 1 loops 4 quad slots), using the same
// rwGlobals.device.setRenderState/fpIm2DRenderTriangle vtable style as this file's other draw
// functions. Key finding: fpIm2DRenderTriangle must be re-cast to a fresh local
// inside both the state==1 loop and the case 0/2 body, matching retail's
// W389 measured first-use swap (slot0 before records): nd11/1292B -> nd16/1292B
// (window 1296B), reverted. Residual is the 2-variable register-bank swap
// (slot0/setQuad), unfixable per the declaration/statement-order floor.
/* W389 measured opt_dead_assignments off: nd1212/1760B -> nd1211/1748B (window 1792B). */
// Previous body was a wrong-helper stub unrelated to retail (1120B window).
// Rewritten from disasm: retail draws each record's icon then 2 status
// quads (state==1 draws 4), then a table3 and table1 resource pair,
// using the same rwGlobals.device.setRenderState/fpIm2DRenderTriangle vtable style as this
// file's other draw functions; table3 is stack-spilled (not register-
// resident) since it's needed after many intervening calls.
// nd 153->705 raw obj-growth artifact (obj 1104B/1120B, was 248B wrong
// stub); content-diff (register-agnostic) confirms 100% correct call
// sequence/offsets/constants. Residual is that MWCC does not allocate a
// persistent register to the rwGlobals.device.setRenderState/fpIm2DRenderTriangle casts at any
// of the 4 sites here (recomputes transiently in $v0 instead), unlike
// the otherwise-identical pattern in bcmPanelDrawOperationTexts above - 6 declaration/
// statement-reorder attempts confirmed this is unfixable from C source.
#pragma optimization_level 2

/* W357 measured bcmPanelDrawOperationList: opt_propagation off nd2166/3392B -> nd2127/3224B,
 * window 3776B. W419 coordinate-store recovery: nd2127/3224B ->
 * nd2128/3240B, window 3776B, rate 0.659739 -> 0.656790. Moving
 * coordinates plus colours before the frame call was rejected: nd2148/3268B,
 * window 3776B, rate 0.657895. */
#pragma opt_propagation off
/* W420 selector-kind declaration reorder: nd2128/3240B, window 3776B, rate
 * 0.656790 -> nd2144/3224B, rate 0.665012; reverted. */
/* W421 reconstruction probes (all reverted): colour[4] nd2129/3240B,
 * rate 0.657099; duplicated selector path nd2525/3720B, rate 0.678763;
 * common-render rewrite nd2426/3564B, rate 0.680696; signed selector
 * index nd2286/3388B, rate 0.674734; selector case-body reorder
 * nd2289/3372B, rate 0.678826; selector reload expressions
 * nd2317/3388B, rate 0.683884. Baseline retained at nd2128/3240B,
 * window 3776B, rate 0.656790. */
#pragma opt_propagation reset

/* W414 named fpIm2DRenderTriangle alias-placement probes (top-level and secondary declaration sites) stayed nd11/1292B (window 1296B); reverted. Residual is the documented slot0/setQuad register-bank floor. */
/* W420 operand-order helper probes: nd11/1292B, window 1296B, rate 0.008514
 * -> nd23/1292B, rate 0.017802 and nd19/1292B, rate 0.014706 in the two
 * directions; both reverted. */
/* W421 row classification: offsets 100, 160, 164, 188, 220, 252, 284,
 * 468 and 500 are candidate s0/s3 colouring substitutions (for example,
 * candidate addiu $s3,$s2,0x6080 versus retail addiu $s0,$s2,0x6080,
 * and candidate lw $v0,($s0) versus retail lw $v0,($s3)); offsets 512
 * and 532 likewise select the alternate pointer register. No commutative
 * operation differs. */
// Previous body used bcm_panel_read/write's wrong work-relative base for
// the 0x55c/0x550 count/progress fields (should be overlay0-relative,
// same bug class as bcmPanelDrawOperationTexts/bcmPanelDrawPersonaTexts) and fabricated the
// interpolated y-offset via raw integer bit-pattern arithmetic instead
// of retail's genuine float divide. The enlarged local rectangle preserves
// retail's 0x70-byte frame, while explicit temporaries preserve mul ordering.
// Previous body was a wrong-helper stub unrelated to retail (2128B window).
// Rewritten from disasm: retail computes a safe float-to-byte alpha via
// a magic-2^31 overflow-guarded cast, draws two frame quads, an N-slot
// overlay strip with a per-record colour switch, then (mode==3 only) a
// pair of icon draws whose x/y scale differs between the mode-0 (shift)
// and mode-1/2 (float multiply) paths despite sharing constants. obj
// 356B->2096B/2128B (98.5%); register-agnostic content-diff confirms
// correct call sequence/offsets/constants throughout. Residual is a
// handful of register-bank/scheduling floors, the largest being that
// the alpha byte does not keep a persistent register as far into the
// function as retail's build does at the two mode==3 tail call sites.
#pragma push
#pragma opt_dead_assignments off
#pragma pop
#pragma opt_dead_assignments reset

// Previous body was a wrong-helper stub (232B) unrelated to retail (1296B
// window). Rewritten from disasm: retail does a 9-entry jump-table
// resource dispatch + per-slot rwGlobals.device.setRenderState/fpIm2DRenderTriangle indirect-vtable
// quad-draw calls (matching bcmPanelDrawSkillTexts's style), not the guessed
// bcm_panel_* helpers. obj now 1292B/1296B; residual is a single
// register-bank choice (retail s3/mine s4 for `work`) cascading through
// the whole body - 2 declaration-order attempts had no effect (floor).
/* W389 measured opt_lifetimes on: nd562/1296B -> nd217/1280B (window 1296B). */
/* W420 obj2-local elimination/reuse: nd390/2108B, window 2128B, rate
 * 0.185009 unchanged; reverted. */
// Previous body was a wrong-helper stub unrelated to retail (1168B window).
// Rewritten from disasm: retail sets a fixed initial vtable state(9,2),
// draws a 6-slot resource strip, then 4 single quads reusing/refreshing
// the vtable casts per retail's own re-materialization points, a 4-slot
// double-quad loop, then a final 2-quad pair - all via the established
// rwGlobals.device.setRenderState/fpIm2DRenderTriangle style. nd 198->16 (obj 1156B/1168B);
// residual is a table0/loop-counter register-bank swap, unfixable per
// the usual declaration-order floor (2 attempts tried).
/* Residual: retail lays the slot setup out after the state test with shared tail blocks (nd 413, 660 bytes against 688); only labelled jumps reproduce that block order. */
/* W389 measured opt_loop_invariants on: nd1997/2852B -> nd1941/2732B (window 3024B). */
#pragma push
#pragma opt_lifetimes on
/* W420 direct positive-branch probe: nd175/1280B, window 1296B, rate 0.136719
 * unchanged; moving setQuad3 before the switch instead produced nd218/1280B,
 * rate 0.170313; both reverted. */
/* Residual: two instructions in the paired slot loop (nd 14); retail steps both slots from one byte-offset record pointer. */
#pragma pop
#pragma opt_lifetimes reset


/* Retail rebuild: six panel slots, state alpha, frame/scrollbar, and four two-part list rows are implemented. */
#pragma push
/* W389 measured opt_lifetimes on: nd1910/3296B -> nd1908/3296B (window 3328B). */
#pragma opt_lifetimes on
#pragma pop
#pragma opt_lifetimes reset

/* W389 measured opt_loop_invariants on: nd797/1676B -> nd716/1676B (window 1728B). */
#undef BCM_29_STATE
#undef BCM_29_STATE2
#undef BCM_29_QUAD
 

// Previous body was a wrong-helper stub unrelated to retail (624B window).
// Rewritten from disasm: retail loops 3 quad-setter calls, then computes a
// flag from state fields 0x463c/0x4644, gating frFontDrawListEx + a resource
// draw, matching bcmPanelDrawConfirmedPanel's rwGlobals.device.setRenderState/fpIm2DRenderTriangle style.
// nd 89->7 (obj 612B/624B); residual is the state-1 loop's register-bank
// Fixed: swapping i and record declaration order resolved the s3/s4 register coloring.
#pragma push
#pragma opt_loop_invariants on
#pragma pop
#pragma opt_loop_invariants reset

#undef BCM_2AE_STATE
#undef BCM_2AE_QUAD
#pragma push
#pragma opt_loop_invariants on
#pragma pop
#pragma opt_loop_invariants reset

// Previous body was a wrong-helper stub unrelated to retail (720B window).
// Rewritten from disasm: retail draws 3 rects (2 sharing a resource fetch)
// with a shared alpha255=255*weight computed once and reused, matching
/* Residual: retail shares one resource block between the two state cases (nd 121, 300 bytes against 320); only labelled jumps reproduce that block order. */
/* W389 measured opt_lifetimes on: nd442/636B -> nd441/636B (window 640B). */



/* W310/W357 measured sflCardBeginRender: optimization_level 1 nd85/288B -> nd0/320B. */




/* W357 measured sflCardFindFreeNode: optimization_level 3 nd18/168B -> nd0/168B. */


/* Retail queueing performs its root census and action-record writes inline. */
/* W310 measured: opt_common_subs off nd434->407, object 668/672; reset nd434. */







/* W357 debt: sflCardUpdateNode at honest -O2 is 2860B vs 2656B window
 * (nd2145), 204B over. optimization_level 3 measures 2516B/2656
 * (nd1915) and preserves link layout; real repair needs retail frame
 * comparison, ordered helper call census, and the ABS_f32 stub sweep. */


/*
 * Retail offsets 0x9ec-0xbc4 count unowned roots, locate each by index, and redraw leaves.
 */
/* W310 measured: opt_loop_invariants on nd2267->2266, object 2908/3024; reset nd2267. */





/*
 * The command-panel work area lives in the same GP slot used by bcm_panel.c.
 */









#pragma opt_common_subs reset

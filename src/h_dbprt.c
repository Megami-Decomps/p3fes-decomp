#include "h_dbprt.h"
#include "include_asm.h"
#include "h_sfd_async.h"
#include "h_cdvd.h"
#include "Kernel/Kwln/kwln.h"
#include "temporary.h"
#include "Camp/_h_camp_persona.h"
#include "g_flags.h"



typedef char* va_list;
#define va_start(ap, last) (ap = ((va_list)__builtin_next_arg(last) - (__builtin_args_info(2) >= 8 ? 0 : (8 - __builtin_args_info(2)) * 8)))
#define va_end(ap) ((void)0)
extern int vsprintf(char* buffer, const char* fmt, va_list args);

#define HDBPRT_LOG_MAXLINE 15
#define HDBPRT_LOG_MAXCHAR 256
#define HDBPRT_GRID_WIDTH  (640 / 12)
#define HDBPRT_GRID_HEIGHT (480 / 12)

RwV2d sLogBoxPos = {28.0f, 42.0f};
RwV2d sLogStringsPos = {36.0f, 50.0f};

static RwRaster* sFontRaster;

static RwImage* sFontImage;
static HDbText3D* sText3DList;
static s8 sLogLine;
static s32 sLogVisible;
static char sGrid[HDBPRT_GRID_HEIGHT][HDBPRT_GRID_WIDTH];
static char sLogs[HDBPRT_LOG_MAXLINE][HDBPRT_LOG_MAXCHAR];



void H_Dbprt_DrawText3D(void);
static f32 H_Dbprt_CalculateScreenZ(f32 zOffset);
void H_Dbprt_DrawLog(void);
static void H_Dbprt_AppendText3D(HDbText3D* text);

/* measured: expanding the glyph-atlas column remainder at its two sites (H_Dbprt_Main, H_Dbprt_DrawLog) moves the unsigned
   glyph truncation and the correction path to other registers; P4 sdkDbprt carries the same helper. */
static inline s32 H_Dbprt_Remainder(s32 value, s32 divisor)
{
    return value % divisor;
}


#include "h_chrdsp.h"
#include "Main/g_data.h"
#define HCHRDP_WORK_COUNT 3
#define HCHRDP_LAYER_COUNT 3
#define HCHRDP_QUAD_COUNT  5
#define rwTEXTUREADDRESSBORDER 4

typedef void (*HChrdspDrawPrimitive)(s32 primitiveType, RwIm2DVertex* vertices,
                                     s32 vertexCount);
extern s32 printf(const char* format, ...);
#include "h_pad.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Kernel/h_malloc.h"
#include "Kosaka/k_assert.h"
#include "sceCalls.h"
#define HPAD_PAD_STATE_FIND_CTP1 2
#define HPAD_PAD_STATE_STABLE    6

static u_long128 sAddrPort1[scePadDmaBufferMax] __attribute__((aligned(64))); // 007e0840
static u_long128 sAddrPort2[scePadDmaBufferMax] __attribute__((aligned(64))); // 007e0740
static union
{
    u16 h;
    u8 b;
} sRumbleIntensity;

static inline void H_Dbprt_AppendText3D(HDbText3D* text)
{
    HDbText3D* last;

    if (sText3DList == NULL)
    {
        sText3DList = text;
        return;
    }

    last = sText3DList;
    for (;;)
    {
        if (last->next == NULL)
        {
            last->next = text;
            break;
        }
        last = last->next;
    }
}


/* Loads font/size12/f11_001.tmx into a palettised texture raster for the debug text and clears the character grid
 * and the 3D text list. */
// FUN_001042E0
void H_Dbprt_Init()
{
    HCdvd* cdvd;
    RwRaster* raster;

    cdvd = H_Cdvd_Request("font/size12/f11_001.tmx", HCDVD_FILENORMAL);
    H_Cdvd_ReadSync(cdvd);

    sFontImage = RwImageRead("font/size12/f11_001.tmx");

    H_Cdvd_Destroy(cdvd);

    raster = RwRasterCreate(sFontImage->width,
                            sFontImage->height,
                            4,
                            rwRASTERTYPETEXTURE |
                            rwRASTERFORMATPAL4 |
                            rwRASTERFORMAT8888);
    sFontRaster = raster;
    RwRasterSetFromImage(raster, sFontImage);

    RwImageDestroy(sFontImage);
    sFontImage = NULL;

    H_Cdvd_Noop();

    memset(sGrid, ' ', sizeof(sGrid));
    sText3DList = NULL;
}

// FUN_001043B0
void H_Dbprt_Flush()
{
    HDbText3D* curr;
    HDbText3D* next;

    memset(sGrid, ' ', sizeof(sGrid));

    curr = sText3DList;
    sText3DList = NULL;
    while (true)
    {
        if (curr == NULL)
        {
            break;
        }

        next = curr->next;
        RwFree(curr);
        curr = next;
    }
}

#pragma opt_lifetimes on
/* Removing this worsens FUN_00104420 (nd244 -> nd268) - measured W161. */
#pragma opt_loop_invariants on
/* Draws the debug text grid: one textured quad per non-blank cell from the 16 x 16 font sheet, then the 3D debug
 * texts and the log window. */
// FUN_00104420
void H_Dbprt_Main()
{
    f32 textureCoordinates[8];
    RwIm2DVertex vertices[4];
    f32 recipZ;
    f32 rowTop;
    f32 rowBottom;
    s32 column;
    s32 row;
    s32 vertex;
    u8* line;

    recipZ = 1.0f / kwlnGetMainCamera()->nearPlane;

    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, true);
    RwRenderStateSet(rwRENDERSTATESHADEMODE, rwSHADEMODEGOURAUD);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, true);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, rwFILTERNEAREST);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, true);

    kwlnPushCommonRenderStates();
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, sFontRaster);

    for (vertex = 0; vertex < 4; vertex++)
    {
        RwIm2DVertex* vertexPtr = &vertices[vertex];

        vertexPtr->u.els.recipZ = recipZ;
        vertexPtr->u.els.color.r = 255.0f;
        vertexPtr->u.els.color.g = 255.0f;
        vertexPtr->u.els.color.b = 255.0f;
        vertexPtr->u.els.color.a = 255.0f;
        vertexPtr->u.els.scrVertex.z = RwIm2DGetNearScreenZ();
    }

    row = 0;
    while (row < HDBPRT_GRID_HEIGHT)
    {
        column = 0;
        line = (u8*)sGrid[row];
        rowTop = 12.0f * (f32)row;
        rowBottom = 11.0f + rowTop;
        for (; column < HDBPRT_GRID_WIDTH; column++)
        {
            if (line[column] != ' ')
            {
                s32 glyphIndex;
                f32 leftX;
                f32 rightX;
                f32 leftU;
                f32 topV;
                s32 index;
                s32 tileColumn;

                leftX = 12.0f * (f32)column;
                vertices[0].u.els.scrVertex.x = leftX;
                vertices[0].u.els.scrVertex.y = rowTop;
                rightX = 11.0f + leftX;
                vertices[1].u.els.scrVertex.x = rightX;
                vertices[1].u.els.scrVertex.y = rowTop;
                vertices[2].u.els.scrVertex.x = leftX;
                vertices[2].u.els.scrVertex.y = rowBottom;
                vertices[3].u.els.scrVertex.x = rightX;
                vertices[3].u.els.scrVertex.y = rowBottom;
                glyphIndex = line[column] - ' ';
                tileColumn = H_Dbprt_Remainder((u8)glyphIndex, 16);
                leftU = 0.0625f * (f32)tileColumn;
                textureCoordinates[0] = leftU;
                topV = 0.0625f * (f32)(s32)((u32)(u8)glyphIndex >> 4);
                textureCoordinates[1] = topV;
                textureCoordinates[2] = 0.046875f + leftU;
                textureCoordinates[3] = topV;
                textureCoordinates[4] = leftU;
                textureCoordinates[5] = 0.046875f + topV;
                textureCoordinates[6] = 0.046875f + leftU;
                textureCoordinates[7] = 0.046875f + topV;
                for (index = 0; index < 4; index++)
                {
                    f32* texcoord = &textureCoordinates[index * 2];

                    vertices[index].u.els.u = texcoord[0];
                    vertices[index].u.els.v = texcoord[1];
                }
                RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vertices, 4);
            }
        }
        row++;
    }

    H_Dbprt_DrawText3D();
    H_Dbprt_DrawLog();
}

#pragma opt_loop_invariants reset
#pragma opt_lifetimes reset
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
// FUN_00104710
void H_Dbprt_DrawText3D(void)
{
    HDbText3D* text;
    f32 textureCoordinates[8];
    RwIm2DVertex vertices[4];
    f32 recipZ;
    f32 screenZ;
    f32 leftX;
    f32 offsetX;
    f32 leftU;
    f32 topV;
    s32 column;
    s32 vertex;
    s8 glyph;
    s32 tileColumn;
    s32 tileRow;

    /* Retail calls kwlnGetMainCamera() three more times here, and twice per text entry below, discarding the result. */
    recipZ = 1.0f / kwlnGetMainCamera()->nearPlane;
    kwlnGetMainCamera();
    kwlnGetMainCamera();
    kwlnGetMainCamera();
    text = sText3DList;
    kwlnPushCommonRenderStates();
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, sFontRaster);
    while (true)
    {
        if (text == NULL)
        {
            break;
        }
        kwlnGetMainCamera();
        kwlnGetMainCamera();
        if (text->pos.z != 0.0f)
        {
            screenZ = H_Dbprt_CalculateScreenZ(text->pos.z);
        }
        for (column = 0; column < HDBPRT_LOG_MAXCHAR; column++)
        {
            glyph = text->text[column];
            if (glyph == 0)
            {
                break;
            }
            if (glyph != ' ')
            {
                if (text->pos.z == 0.0f)
                {
                    offsetX = 12.0f * (f32)column;
                    leftX = text->pos.x + offsetX;
                    vertices[0].u.els.scrVertex.x = leftX;
                    vertices[0].u.els.scrVertex.y = text->pos.y;
                    vertices[1].u.els.scrVertex.x = 11.0f + leftX;
                    vertices[1].u.els.scrVertex.y = text->pos.y;
                    vertices[2].u.els.scrVertex.x = leftX;
                    vertices[2].u.els.scrVertex.y = 11.0f + text->pos.y;
                    vertices[3].u.els.scrVertex.x = vertices[1].u.els.scrVertex.x;
                    vertices[3].u.els.scrVertex.y = vertices[2].u.els.scrVertex.y;
                    glyph -= ' ';
                    tileColumn = glyph % 16;
                    leftU = 0.0625f * (f32)tileColumn;
                    textureCoordinates[0] = leftU;
                    tileRow = glyph / 16;
                    topV = 0.0625f * (f32)tileRow;
                    textureCoordinates[1] = topV;
                    textureCoordinates[2] = 0.046875f + leftU;
                    textureCoordinates[3] = topV;
                    textureCoordinates[4] = leftU;
                    textureCoordinates[5] = 0.046875f + topV;
                    textureCoordinates[6] = 0.046875f + leftU;
                    textureCoordinates[7] = 0.046875f + topV;
                    for (vertex = 0; vertex < 4; vertex++)
                    {
                        RwIm2DVertex* vertexPtr = &vertices[vertex];

                        vertexPtr->u.els.scrVertex.z = RwIm2DGetNearScreenZ() - text->zOffset;
                        vertexPtr->u.els.color.r = text->color.r;
                        vertexPtr->u.els.color.g = text->color.g;
                        vertexPtr->u.els.color.b = text->color.b;
                        vertexPtr->u.els.color.a = text->color.a;
                        vertexPtr->u.els.recipZ = recipZ;
                        vertexPtr->u.els.u = textureCoordinates[vertex * 2];
                        vertexPtr->u.els.v = textureCoordinates[vertex * 2 + 1];
                    }
                    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vertices, 4);
                }
                else
                {
                    offsetX = 12.0f * (f32)column;
                    leftX = text->pos.x + offsetX;
                    vertices[0].u.els.scrVertex.x = leftX;
                    vertices[0].u.els.scrVertex.y = text->pos.y;
                    vertices[1].u.els.scrVertex.x = 11.0f + leftX;
                    vertices[1].u.els.scrVertex.y = text->pos.y;
                    vertices[2].u.els.scrVertex.x = leftX;
                    vertices[2].u.els.scrVertex.y = 11.0f + text->pos.y;
                    vertices[3].u.els.scrVertex.x = vertices[1].u.els.scrVertex.x;
                    vertices[3].u.els.scrVertex.y = vertices[2].u.els.scrVertex.y;
                    glyph -= ' ';
                    tileColumn = glyph % 16;
                    leftU = 0.0625f * (f32)tileColumn;
                    textureCoordinates[0] = leftU;
                    tileRow = glyph / 16;
                    topV = 0.0625f * (f32)tileRow;
                    textureCoordinates[1] = topV;
                    textureCoordinates[2] = 0.046875f + leftU;
                    textureCoordinates[3] = topV;
                    textureCoordinates[4] = leftU;
                    textureCoordinates[5] = 0.046875f + topV;
                    textureCoordinates[6] = 0.046875f + leftU;
                    textureCoordinates[7] = 0.046875f + topV;
                    for (vertex = 0; vertex < 4; vertex++)
                    {
                        RwIm2DVertex* vertexPtr = &vertices[vertex];

                        vertexPtr->u.els.scrVertex.z = screenZ;
                        vertexPtr->u.els.color.r = text->color.r;
                        vertexPtr->u.els.color.g = text->color.g;
                        vertexPtr->u.els.color.b = text->color.b;
                        vertexPtr->u.els.color.a = text->color.a;
                        vertexPtr->u.els.recipZ = recipZ;
                        vertexPtr->u.els.u = textureCoordinates[vertex * 2];
                        vertexPtr->u.els.v = textureCoordinates[vertex * 2 + 1];
                    }
                    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vertices, 4);
                }
            }
        }
        text = text->next;
    }
}
#pragma pop

/* Format a printf-style string and write it into the debug text grid at the given column and row,
 * starting a new line on each newline. */
// FUN_00104D10
void H_Dbprt_FmtAt(RwV2d pos, const char* fmt, ...)
{
    va_list args;
    char buffer[HDBPRT_LOG_MAXCHAR];
    f32 posY;
    s32 character;
    s32 x;
    s32 y;
    s32 baseX;
    s8 glyph;
    s32 glyphAddress;
    u8* glyphPointer;

    posY = ((RwV2d*)&pos)->y;
    va_start(args, fmt);
    vsprintf(buffer, fmt, args);
    x = (s32)((RwV2d*)&pos)->x;
    y = (s32)posY;
    character = 0;
    baseX = x;
    while (character < HDBPRT_LOG_MAXCHAR)
    {
        if (((RwV2d*)&pos)->x < HDBPRT_GRID_WIDTH && posY < HDBPRT_GRID_HEIGHT &&
            x < HDBPRT_GRID_WIDTH && y < HDBPRT_GRID_HEIGHT)
        {
            glyphAddress = (s32)((u8*)buffer + character);
            glyphPointer = (u8*)glyphAddress;
            glyph = *(s8*)glyphPointer;
            if (glyph != 0)
            {
                if (glyph == '\n')
                {
                    x = baseX;
                    y++;
                }
                else
                {
                    if (y == HDBPRT_GRID_HEIGHT - 1 && x >= HDBPRT_GRID_WIDTH)
                    {
                        printf("ERROR \n");
                    }
                    else
                    {
                        sGrid[y][x] = glyph;
                    }
                    x++;
                }
                character++;
                continue;
            }
        }
        break;
    }
}




















/* H_Dbprt_FmtCol3D / H_Dbprt_Fmt3D / H_Dbprt_FmtZOff3D (the upstream map's trio, kept): "3D" names the existing HDbText3D list and the
 * H_Dbprt_DrawText3D family they append to, not the input vector: `pos` is a screen XY pair, pos.z is stored as 0, and the depth is the separate
 * zOffset (0 here; the draw subtracts it from the near Z). */
// FUN_00104EB0
void H_Dbprt_FmtCol3D(RwV2d pos, RwRGBA color, const char* fmt, ...)
{
    HDbText3D* text;
    va_list args;

    text = RwCalloc(1, sizeof(HDbText3D), rwMEMHINTDUR_GLOBAL);
    va_start(args, fmt);
    vsprintf(text->text, fmt, args);

    text->pos.x = pos.x;
    text->pos.y = pos.y;
    text->pos.z = 0.0f;
    text->color = color;
    text->zOffset = 0.0f;

    H_Dbprt_AppendText3D(text);
}
// FUN_00104FD0
void H_Dbprt_Fmt3D(RwV2d pos, const char* fmt, ...)
{
    HDbText3D* text;
    va_list args;

    text = RwCalloc(1, sizeof(HDbText3D), rwMEMHINTDUR_GLOBAL);
    va_start(args, fmt);
    vsprintf(text->text, fmt, args);

    text->pos.x = pos.x;
    text->pos.y = pos.y;
    text->pos.z = 0.0f;
    text->zOffset = 0.0f;
    text->color.a = 255;
    text->color.b = 255;
    text->color.g = 255;
    text->color.r = 255;

    H_Dbprt_AppendText3D(text);
}

/* Removing this worsens FUN_001059b0 (nd2207 -> nd2247) - measured W161. */
// FUN_001050E0
void H_Dbprt_FmtZOff3D(RwV2d pos, f32 zOffset, RwRGBA color, const char* fmt, ...)
{
    HDbText3D* text;
    va_list args;

    text = RwCalloc(1, sizeof(HDbText3D), rwMEMHINTDUR_GLOBAL);
    va_start(args, fmt);
    vsprintf(text->text, fmt, args);

    text->pos.x = pos.x;
    text->pos.y = pos.y;
    text->pos.z = 0.0f;
    text->zOffset = zOffset;
    text->color = color;

    H_Dbprt_AppendText3D(text);
}

// FUN_00105210
static f32 H_Dbprt_CalculateScreenZ(f32 zOffset)
{
    f32 zBufferFar;
    f32 zBufferNear;
    f32 farPlane;
    f32 nearPlane;
    f32 z;

    zBufferFar = rwGlobals.device.zBufferFar;
    zBufferNear = rwGlobals.device.zBufferNear;
    farPlane = kwlnGetMainCamera()->farPlane;
    nearPlane = kwlnGetMainCamera()->nearPlane;

    z = 0.0f + zBufferFar + (nearPlane / zOffset) *
                                ((zOffset - farPlane) * ((zBufferNear - zBufferFar) / (nearPlane - farPlane)));
    if (z < 0.0f)
    {
        z = 0.0f;
    }

    return z;
}

/* Formats a debug log line (vsprintf into a fixed buffer) and appends it to the log, scrolling the oldest line out
 * when the log is full. */
// FUN_001052B0
void H_Dbprt_FmtLog(const char* fmt, ...)
{
    char buffer[HDBPRT_LOG_MAXCHAR];
    s32 i;
    s32 line;
    va_list args;

    for (line = 0; line < HDBPRT_LOG_MAXCHAR; line++)
    {
        buffer[line] = 0;
    }

    va_start(args, fmt);
    vsprintf(buffer, fmt, args);

    if (sLogLine == HDBPRT_LOG_MAXLINE)
    {
        for (i = 1; i < HDBPRT_LOG_MAXLINE; i++)
        {
            memcpy(sLogs[i - 1], sLogs[i], HDBPRT_LOG_MAXCHAR);
        }
        sLogLine--;
    }

    memcpy(sLogs[sLogLine], buffer, HDBPRT_LOG_MAXCHAR);
    sLogLine++;
}

/* Draws the debug log: a grey box at sLogBoxPos, then the log lines glyph by glyph from the font atlas.
 * measured: H_Dbprt_DrawLog edits 43 -> 0 with opt_loop_invariants on (the atlas constants and the vertex colours are
 * hoisted out of the glyph loops). The render state and the primitive calls are the SDK macros: retail keeps each device
 * slot's address in one saved register from its first use ($s0, $s1). */
#pragma opt_loop_invariants on
/* Draws the debug log window: a translucent grey box and then every logged line as font quads at the log's text
 * origin; nothing when the log is hidden. */
// FUN_001053F0
void H_Dbprt_DrawLog(void)
{
    RwV2d boxOrigin;
    RwV2d textOrigin;
    f32 textureCoordinates[8];
    RwIm2DVertex vertices[4];
    f32 recipZ;
    f32 rowTop;
    f32 rowBottom;
    f32 edge;
    s32 column;
    s32 row;
    s32 vertex;
    u8* line;

    recipZ = 1.0f / kwlnGetMainCamera()->nearPlane;
    if (sLogVisible == 0)
    {
        return;
    }

    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, true);
    RwRenderStateSet(rwRENDERSTATESHADEMODE, rwSHADEMODEGOURAUD);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, true);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, rwFILTERNEAREST);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, true);
    boxOrigin = sLogBoxPos;
    kwlnPushCommonRenderStates();
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);

    for (vertex = 0; vertex < 4; vertex++)
    {
        RwIm2DVertex* vertexPtr = &vertices[vertex];

        vertexPtr->u.els.recipZ = recipZ;
        vertexPtr->u.els.color.r = 64.0f;
        vertexPtr->u.els.color.g = 64.0f;
        vertexPtr->u.els.color.b = 64.0f;
        vertexPtr->u.els.color.a = 128.0f;
        vertexPtr->u.els.scrVertex.z = RwIm2DGetNearScreenZ();
    }

    vertices[0].u.els.scrVertex.x = boxOrigin.x;
    vertices[0].u.els.scrVertex.y = boxOrigin.y;
    edge = 480.0f + boxOrigin.x;
    vertices[1].u.els.scrVertex.x = 16.0f + edge;
    vertices[1].u.els.scrVertex.y = boxOrigin.y;
    vertices[2].u.els.scrVertex.x = boxOrigin.x;
    edge = 180.0f + boxOrigin.y;
    vertices[2].u.els.scrVertex.y = 16.0f + edge;
    vertices[3].u.els.scrVertex.x = vertices[1].u.els.scrVertex.x;
    vertices[3].u.els.scrVertex.y = vertices[2].u.els.scrVertex.y;
    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vertices, 4);

    kwlnPushCommonRenderStates();
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, sFontRaster);

    for (vertex = 0; vertex < 4; vertex++)
    {
        RwIm2DVertex* vertexPtr = &vertices[vertex];

        vertexPtr->u.els.recipZ = recipZ;
        vertexPtr->u.els.color.r = 255.0f;
        vertexPtr->u.els.color.g = 255.0f;
        vertexPtr->u.els.color.b = 255.0f;
        vertexPtr->u.els.color.a = 255.0f;
        vertexPtr->u.els.scrVertex.z = RwIm2DGetNearScreenZ();
    }

    for (row = 0; row < sLogLine; row++)
    {
        line = (u8*)sLogs[row];
        column = 0;
        rowTop = 12.0f * (f32)row;
        rowBottom = 11.0f + rowTop;
        for (; column < HDBPRT_GRID_WIDTH; column++)
        {
            u8 glyph;

            textOrigin = sLogStringsPos;
            glyph = line[column];
            if (glyph == 0)
            {
                break;
            }
            if (glyph != ' ')
            {
                f32 leftX;
                f32 rightX;
                f32 leftU;
                f32 topV;
                s32 tileColumn;
                s32 index;

                leftX = 12.0f * (f32)column;
                vertices[0].u.els.scrVertex.x = leftX + textOrigin.x;
                vertices[0].u.els.scrVertex.y = rowTop + textOrigin.y;
                rightX = 11.0f + leftX;
                vertices[1].u.els.scrVertex.x = rightX + textOrigin.x;
                vertices[1].u.els.scrVertex.y = vertices[0].u.els.scrVertex.y;
                vertices[2].u.els.scrVertex.x = vertices[0].u.els.scrVertex.x;
                vertices[2].u.els.scrVertex.y = rowBottom + textOrigin.y;
                vertices[3].u.els.scrVertex.x = vertices[1].u.els.scrVertex.x;
                vertices[3].u.els.scrVertex.y = vertices[2].u.els.scrVertex.y;
                glyph -= ' ';
                tileColumn = H_Dbprt_Remainder((s32)glyph, 16);
                leftU = 0.0625f * (f32)tileColumn;
                textureCoordinates[0] = leftU;
                topV = 0.0625f * (f32)(s32)((u32)glyph >> 4);
                textureCoordinates[1] = topV;
                textureCoordinates[2] = 0.046875f + leftU;
                textureCoordinates[3] = topV;
                textureCoordinates[4] = leftU;
                textureCoordinates[5] = 0.046875f + topV;
                textureCoordinates[6] = 0.046875f + leftU;
                textureCoordinates[7] = 0.046875f + topV;
                for (index = 0; index < 4; index++)
                {
                    f32* texcoord = &textureCoordinates[index * 2];

                    vertices[index].u.els.u = texcoord[0];
                    vertices[index].u.els.v = texcoord[1];
                }
                RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vertices, 4);
            }
        }
    }
}
#pragma opt_loop_invariants reset

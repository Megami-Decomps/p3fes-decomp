#ifndef ITF_MES_FRAME_H
#define ITF_MES_FRAME_H

#include "Utils.h"
#include "itfMesFrameDraw.h"

/* Four-word state of a window frame fade: phase 0 hidden, 1 opening, 2 open, 3 closing. */
typedef struct ItfMesFrameAnim
{
    s32 phase;         // 0x00
    s32 slide;         // 0x04 percent of the slide-in still to travel (kinds 10 and 11); kind 12 (assist window) stores its assist manager slot here
    s32 tick;          // 0x08 frames spent in the current phase
    s32 alpha;         // 0x0c
} ItfMesFrameAnim;

typedef struct ItfMesFrameTask ItfMesFrameTask;
typedef s32 (*ItfMesFrameStep)(ItfMesFrameTask* frame);

/* Window frame task; kind picks the draw and animation callbacks. */
struct ItfMesFrameTask
{
    ItfMesFrameTask* self; // 0x00 heap block of the frame
    void* bodyBlock;       // 0x04 heap block behind anim
    void* body;            // 0x08 style body; kinds 10-14 lead it with an ItfMesFrameAnim
    u32 positionArg;       // 0x0c. Stored position argument set / added with the rectangle (forwarded beside the colours but ignored by the GSL cont, which reads the rgba array): neutral, not proven depth
    s32 rect[4];           // 0x10
    s32 textX;             // 0x20
    s32 textY;             // 0x24
    s32 travel;            // 0x28 distance the frame slides, the divisor of the fade of itfPnlDrawWindowFrame
    s32 rgba[4];          // 0x2c colour of the frame (r, g, b, a): itfPnlSetColor stores it and hands it to the body's colour setter; the draw hooks read rgba[3] as the fade alpha
    u8 kind;               // 0x3c
    u8 pad_3d[0x03];
    ItfMesFrameStep step[4]; // 0x40 reset, open, close, idle (itfPnlRunResetStep / OpenStep / CloseStep / IdleStep; itfMesUpdateFrames runs them in the phases 0x100 open, 0x200 idle, 0x300 close)
};

/* Style bodies of the backdrop frames (kinds 0-5 and 8); sizes match DAT_006a1d10. */
typedef struct ItfMesRgba
{
    s32 r;
    s32 g;
    s32 b;
    s32 a;
} ItfMesRgba;

typedef struct ItfMesPoint
{
    s32 x;
    s32 y;
} ItfMesPoint;

/* Vertical strip: the same x at the top and bottom edge. */
typedef struct ItfMesStrip
{
    s32 x0;
    s32 y0;
    s32 x1;
    s32 y1;
} ItfMesStrip;

/* Kind 0: four strips and a top and bottom colour. */
typedef struct ItfMesFrameStrips
{
    ItfMesStrip strip[4];  // 0x00
    ItfMesRgba top;        // 0x40
    ItfMesRgba bottom;     // 0x50
} ItfMesFrameStrips;

/* Kind 1: gradient frame; kind 2 is the same with fewer gradient steps. */
typedef struct ItfMesFrameGradient1
{
    ItfMesPoint vertex[0x28]; // 0x00
    ItfMesRgba color[8];   // 0x140 base, tint, six gradient steps
} ItfMesFrameGradient1;

typedef struct ItfMesFrameGradient2
{
    ItfMesPoint vertex[0x20]; // 0x00
    ItfMesRgba color[6];   // 0x100 base, tint, four gradient steps
} ItfMesFrameGradient2;

/* Kind 3: quad, colour, one shade and two edge shades. */
typedef struct ItfMesFrameQuadEdges
{
    ItfMesPoint corner[4]; // 0x00
    ItfMesRgba color;      // 0x20
    ItfMesRgba shade;      // 0x30
    ItfMesRgba edge[2];    // 0x40
} ItfMesFrameQuadEdges;

/* Kind 4: quad and colour. */
typedef struct ItfMesFrameQuad
{
    ItfMesPoint corner[4]; // 0x00
    ItfMesRgba color;      // 0x20
} ItfMesFrameQuad;

/* Kind 5: six points in two rows of three and two colours. */
typedef struct ItfMesFrameBand
{
    ItfMesPoint point[6];  // 0x00
    ItfMesRgba top;        // 0x30
    ItfMesRgba bottom;     // 0x40
} ItfMesFrameBand;

/* Kind 8: texture id, four strips and a pair of colours. */
typedef struct ItfMesFrameTextured
{
    s32 texture;           // 0x00
    ItfMesStrip strip[4];  // 0x04
    ItfMesRgba color[2];   // 0x44
} ItfMesFrameTextured;

/* Draw primitives of the frame bodies: vertex and colour blocks plus index tables. */
void fmGslContDrawGouraudQuad(const void* vertices, const ItfMesRgba* colors, const u8* vertexIndex, const u8* colorIndex, u32 frameColor, s32 mode);
void fmGslContDrawFadeBars(s32* rect, ItfMesRgba* color, u32 frameColor, s32 edge, s32 mode);

/* Gradient table builder: fills count colours after `out` from the base colour and a step table. */
void fmGslContScaleColors(ItfMesRgba* dst, s32 r, s32 g, s32 b, s32 alpha, ItfMesRgba* table, s32 count);
extern ItfMesRgba sItfPnlGradient1Steps[];
extern ItfMesRgba sItfPnlGradient2Steps[];
extern ItfMesRgba sItfPnlTintScaleDark[];
extern ItfMesRgba sItfPnlTintScaleBright[];

/* Per-kind callbacks (tables indexed by the frame kind): the geometry setter, the colour setter and the draw hook. */
typedef void (*ItfMesFrameRectFunc)(void* body, s32 x0, s32 y0, s32 x1, s32 y1);
typedef void (*ItfMesFrameColorFunc)(void* body, s32 r, s32 g, s32 b, s32 a);
typedef void (*ItfMesFrameHookFunc)(ItfMesFrameTask* frame, s32 mode);

/* Frame stores precede optional body setters. Dialog kinds 10 and 11 have neither setter. Draw takes the
 * frame and mode; see docs/bindings.md for the 15 rows. */
extern ItfMesFrameRectFunc gItfPnlGeomFuncs[];
extern ItfMesFrameColorFunc gItfPnlColorFuncs[];
extern ItfMesFrameHookFunc gItfPnlDrawFuncs[];

#endif

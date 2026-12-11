#ifndef RWPLCORE_H
#define RWPLCORE_H

#include "Utils.h"
#include "sce/eetypes.h"
#include "rw/rwplugin.h"

// RENDERWARE TYPES
typedef int RwFixed;
typedef int RwInt32;
typedef unsigned int RwUInt32;
typedef short RwInt16;
typedef unsigned short RwUInt16;
typedef unsigned char RwUInt8;
typedef signed char RwInt8;
typedef char RwChar;
typedef long RwInt64;
typedef unsigned long RwUInt64;
typedef float RwReal;
typedef RwInt32 RwBool;

// persona 3 uses renderware 3.7.0.2
#define RW_LIB_VERSION 0x37002

// pack RGBA components into an unsigned int (ARGB)
#define PACK_RWRGBA(r,g,b,a) ((RwUInt32)(((a) << 24) | ((r) << 16) | ((g) << 8) | (b)))

// The engine globals are reached through RWSRCGLOBAL, as in the RenderWare headers:
// (((RwGlobals *)RwEngineInstance)->member). The retail library addresses its static RwGlobals
// directly (0x00960000, rwGlobals) rather than loading an engine-instance pointer, so
// RwEngineInstance is that object's address. RwGlobals itself is declared further down.
#ifndef RwEngineInstance
#define RwEngineInstance ((void*)&rwGlobals)
#endif
#ifndef RWSRCGLOBAL
#define RWSRCGLOBAL(variable) (((RwGlobals*)RwEngineInstance)->variable)
#endif

// macros to call 'RwGlobals' func ptr
// memFuncs
#define RwMalloc(size, hint)          (RWSRCGLOBAL(memFuncs).RwMalloc)((size), (hint))
#define RwFree(ptr)                      (RWSRCGLOBAL(memFuncs).RwFree)((ptr))
#define RwRealloc(ptr, newSize, hint) (RWSRCGLOBAL(memFuncs).RwRealloc)((ptr), (newSize), (hint))
#define RwCalloc(count, size, hint)   (RWSRCGLOBAL(memFuncs).RwCalloc)((count), (size), (hint))

// device
#define RwRenderStateSet(state, val) RWSRCGLOBAL(device).setRenderState((state), (void*)(val))
#define RwRenderStateGet(state, val) RWSRCGLOBAL(device).getRenderState((state), (void*)(val))

// std func
#define RWSTDFUNC(type) (RWSRCGLOBAL(stdFunc)[(type)])

// 4 bytes. Values from 0 to 255
typedef struct RwRGBA
{
    RwUInt8 r;
    RwUInt8 g;
    RwUInt8 b;
    RwUInt8 a;
} RwRGBA;

// 16 bytes. Values from 0.0f to 1.0f
typedef struct RwRGBAReal
{
    RwReal r;
    RwReal g;
    RwReal b;
    RwReal a;
} RwRGBAReal;

// 8 bytes
/* RenderWare video modes (badevice.h, PS2 flags). */
typedef enum RwVideoModeFlag
{
    rwVIDEOMODEEXCLUSIVE = 0x0001,
    rwVIDEOMODEINTERLACE = 0x0002,
    rwVIDEOMODEFFINTERLACE = 0x0004,
    rwVIDEOMODE_PS2_FSAASHRINKBLIT = 0x0100,
    rwVIDEOMODE_PS2_FSAAREADCIRCUIT = 0x0200,
    rwVIDEOMODEFLAGFORCEENUMSIZEINT = 0x7fffffff
} RwVideoModeFlag;

typedef struct RwVideoMode
{
    RwInt32 width;
    RwInt32 height;
    RwInt32 depth;
    RwVideoModeFlag flags;
    RwInt32 refRate;
    RwInt32 format;
} RwVideoMode;

typedef struct RwV2d
{
    RwReal x; // 0x00
    RwReal y; // 0x04
} RwV2d;

// 12 bytes
typedef struct RwV3d
{
    RwReal x; // 0x00
    RwReal y; // 0x04
    RwReal z; // 0x08
} RwV3d;

#define RwV3dScale(out, vec, scale)    \
    do                                 \
    {                                  \
        (out)->x = (vec)->x * (scale); \
        (out)->y = (vec)->y * (scale); \
        (out)->z = (vec)->z * (scale); \
    } while (0)

#define RwV3dDotProductMacro(lhs, rhs) \
    ((lhs)->x * (rhs)->x + (lhs)->y * (rhs)->y + (lhs)->z * (rhs)->z)

// 16 bytes
typedef struct RwV4dTag
{
    RwReal x; // 0x00
    RwReal y; // 0x04
    RwReal z; // 0x08
    RwReal w; // 0x0c
} RwV4d;

// 16 bytes
typedef struct
{
    RwInt32 x; // 0x00
    RwInt32 y; // 0x04
    RwInt32 w; // 0x08
    RwInt32 h; // 0x0c
} RwRect;

// 16 bytes
typedef struct
{
    RwV3d center;  // 0x00
    RwReal radius; // 0x0c
} RwSphere;

typedef enum
{
    rwMATRIXTYPENORMAL = 0x00000001,
    rwMATRIXTYPEORTHOGONAL = 0x00000002,
    rwMATRIXTYPEORTHONORMAL = 0x00000003,
    rwMATRIXTYPEMASK = 0x00000003
} RwMatrixType;

typedef enum
{
    rwMATRIXINTERNALIDENTITY = 0x00020000
} RwMatrixFlag;

#ifndef RWALIGN
#define RWALIGN(type, x) type __attribute__((aligned(x)))
#endif
#ifndef rwMATRIXALIGNMENT
#define rwMATRIXALIGNMENT 16
#endif

// 64 bytes (16-byte aligned as in RenderWare 3.7 PS2 SDK sky2/rwplcore.h)
struct RwMatrixTag
{
    RwV3d right;    // 0x00
    RwUInt32 flags; // 0x0c

    RwV3d up;       // 0x10
    RwUInt32 pad1;  // 0x1c

    RwV3d at;       // 0x20
    RwUInt32 pad2;  // 0x2c
    
    RwV3d pos;      // 0x30
    RwUInt32 pad3;  // 0x3c
};
typedef struct RwMatrixTag RWALIGN(RwMatrix, rwMATRIXALIGNMENT);

// 12 bytes
typedef struct RwMatrixTolerance
{
    RwReal normal;     // 0x00
    RwReal orthogonal; // 0x04
    RwReal identity;   // 0x08
} RwMatrixTolerance;

typedef enum
{
    rwCOMBINEREPLACE = 0,
    rwCOMBINEPRECONCAT,
    rwCOMBINEPOSTCONCAT,
} RwOpCombineType;

#define rwMatrixSetFlags(mat, bits) ((mat)->flags = (bits))
#define rwMatrixGetFlags(mat) ((mat)->flags)

// A non-debug RenderWare build spells the matrix copy as a struct assignment (RwMatrixCopyMacro, rw/plcore/bamatrix.h).
#define RwMatrixCopy(dst, src) (*(dst) = *(src))

#define RwMatrixSetIdentity(mat)                                                                               \
    do                                                                                                         \
    {                                                                                                          \
        (mat)->right.x = (mat)->up.y = (mat)->at.z = (RwReal)1.0;                                              \
        (mat)->right.y = (mat)->right.z = (mat)->up.x = (RwReal)0.0;                                           \
        (mat)->up.z = (mat)->at.x = (mat)->at.y = (RwReal)0.0;                                                 \
        (mat)->pos.x = (mat)->pos.y = (mat)->pos.z = (RwReal)0.0;                                              \
        rwMatrixSetFlags((mat), rwMatrixGetFlags(mat) | (rwMATRIXINTERNALIDENTITY | rwMATRIXTYPEORTHONORMAL)); \
    } while (0)

typedef struct RwLLLink RwLLLink;

// 8 bytes
struct RwLLLink
{
    RwLLLink* next; // 0x00
    RwLLLink* prev; // 0x04
};

// 8 bytes
typedef struct RwLinkList
{
    RwLLLink link; // 0x00
} RwLinkList;

// 8 bytes
typedef struct RwObject
{
    RwUInt8 type;         // 0x00
    RwUInt8 subType;      // 0x01
    RwUInt8 flags;        // 0x02
    RwUInt8 privateFlags; // 0x03
    void* parent;         // 0x04
} RwObject;

#define rwObjectGetParent(obj) (((const RwObject*)(obj))->parent)

typedef struct RwStream RwStream;


// 64 bytes
typedef struct RwSky2DVertexFields
{
    RwV3d          scrVertex;   // 0x00
    RwReal         camVertex_z; // 0x0c
    RwReal         u;           // 0x10
    RwReal         v;           // 0x14
    RwReal         recipZ;      // 0x18
    RwReal         pad1;        // 0x1c
    RwRGBAReal     color;       // 0x20
    RwV3d          objNormal;   // 0x30
    RwReal         pad2;        // 0x3c
} RwSky2DVertexFields;

// 64 bytes
typedef union
{
    RwSky2DVertexFields els;
    u_long128 qWords[4];
} RwSky2DVertexAlignementOverlay;

// 64 bytes
typedef struct RwSky2DVertex
{
    RwSky2DVertexAlignementOverlay u; // 0x00
} RwSky2DVertex;

typedef RwSky2DVertex RwIm2DVertex;

// Square root: one sqrt.s through an asm operand pair, the result stored through a pointer. Retail's game code colours its square roots as this
// form does (sflCursorLayout, brItemUpdateStockOverBg: libm sqrtf exchanges the two float registers), and the P4 twin's sky2 rwplcore.h defines rwSqrtMacro the same way.
// Use it only where retail's square root is this macro.
#define rwSqrtMacro(root, input)                                   \
    {                                                              \
        RwReal sqrtOut = (RwReal)0;                                \
        RwReal sqrtIn = input;                                     \
        asm("sqrt.s %0, %1" : "=f"(sqrtOut) : "f"(sqrtIn) : "cc"); \
        *(root) = sqrtOut;                                         \
    }
#define rwSqrt(result, x) rwSqrtMacro(result, x)
#define RwIm2DGetNearScreenZ() (RWSRCGLOBAL(device).zBufferNear)
#define RwIm2DGetFarScreenZ() (RWSRCGLOBAL(device).zBufferFar)
#define RwIm2DRenderLine(_vertices, _numVertices, _vert1, _vert2) (RWSRCGLOBAL(device).fpIm2DRenderLine(_vertices, _numVertices, _vert1, _vert2))
#define RwIm2DRenderTriangle(_vertices, _numVertices, _vert1, _vert2, _vert3) (RWSRCGLOBAL(device).fpIm2DRenderTriangle(_vertices, _numVertices, _vert1, _vert2, _vert3))
#define RwIm2DRenderPrimitive(_primType, _vertices, _numVertices) (RWSRCGLOBAL(device).fpIm2DRenderPrimitive(_primType, _vertices, _numVertices))
#define RwIm2DRenderIndexedPrimitive(_primType, _vertices, _numVertices, _indices, _numIndices) (RWSRCGLOBAL(device).fpIm2DRenderIndexedPrimitive(_primType, _vertices, _numVertices, _indices, _numIndices))


typedef enum
{
    rwRENDERSTATENARENDERSTATE,

    rwRENDERSTATETEXTURERASTER,
    rwRENDERSTATETEXTUREADDRESS,
    rwRENDERSTATETEXTUREADDRESSU,
    rwRENDERSTATETEXTUREADDRESSV,
    rwRENDERSTATETEXTUREPERSPECTIVE,
    rwRENDERSTATEZTESTENABLE,            // true or false
    rwRENDERSTATESHADEMODE,              // See enum 'RwShadeMode'
    rwRENDERSTATEZWRITEENABLE,           // true or false
    rwRENDERSTATETEXTUREFILTER,          // See enum 'RwTextureFilterMode'
    rwRENDERSTATESRCBLEND,               // See enum 'RwBlendFunction'
    rwRENDERSTATEDESTBLEND,              // See enum 'RwBlendFunction'
    rwRENDERSTATEVERTEXALPHAENABLE,      // true or false
    rwRENDERSTATEBORDERCOLOR,
    rwRENDERSTATEFOGENABLE,
    rwRENDERSTATEFOGCOLOR,
    rwRENDERSTATEFOGTYPE,                // See enum 'RwFogType'
    rwRENDERSTATEFOGDENSITY,
    rwRENDERSTATECULLMODE = 20,          // See enum 'RwCullMode'
    rwRENDERSTATESTENCILENABLE,
    rwRENDERSTATESTENCILFAIL,
    rwRENDERSTATESTENCILZFAIL,
    rwRENDERSTATESTENCILPASS,
    rwRENDERSTATESTENCILFUNCTION,
    rwRENDERSTATESTENCILFUNCTIONREF,
    rwRENDERSTATESTENCILFUNCTIONMASK,
    rwRENDERSTATESTENCILFUNCTIONWRITEMASK,
    rwRENDERSTATEALPHATESTFUNCTION,
    rwRENDERSTATEALPHATESTFUNCTIONREF
} RwRenderState;

typedef enum
{
    rwSHADEMODENASHADEMODE,

    rwSHADEMODEFLAT,
    rwSHADEMODEGOURAUD
} RwShadeMode;

typedef enum
{
    rwBLENDNABLEND,

    rwBLENDZERO,
    rwBLENDONE,
    rwBLENDSRCCOLOR,
    rwBLENDINVSRCCOLOR,
    rwBLENDSRCALPHA,
    rwBLENDINVSRCALPHA,
    rwBLENDDESTALPHA,
    rwBLENDINVDESTALPHA,
    rwBLENDDESTCOLOR,
    rwBLENDINVDESTCOLOR,
    rwBLENDSRCALPHASAT
} RwBlendFunction;

typedef enum
{
    rwFILTERNAFILTERMODE,

    rwFILTERNEAREST,
    rwFILTERLINEAR,
    rwFILTERMIPNEAREST,
    rwFILTERMIPLINEAR,
    rwFILTERLINEARMIPNEAREST,
    rwFILTERLINEARMIPLINEAR
} RwTextureFilterMode;

typedef enum
{
    rwFOGTYPENAFOGTYPE,

    rwFOGTYPELINEAR,
    rwFOGTYPEEXPONENTIAL,
    rwFOGTYPEEXPONENTIAL2
} RwFogType;

typedef enum
{
    rwCULLMODENACULLMODE,

    rwCULLMODECULLNONE,
    rwCULLMODECULLBACK,
    rwCULLMODECULLFRONT
} RwCullMode;

typedef enum
{
    rwSTANDARDCAMERAENDUPDATE = 10,
    rwSTANDARDCAMERACLEAR = 21,
    rwSTANDARDMAX = 29
} RwStdFunc;

typedef enum
{
    rwPRIMTYPENAPRIMTYPE,
    rwPRIMTYPELINELIST,
    rwPRIMTYPEPOLYLINE,
    rwPRIMTYPETRILIST,
    rwPRIMTYPETRISTRIP,
    rwPRIMTYPETRIFAN,
    rwPRIMTYPEPOINTLIST,
} RwPrimitiveType;

typedef RwBool (*RwStandardFunc)(void* out, void* inOut, RwInt32 nI);

typedef RwBool (*RwSystemFunc)(RwInt32 nOption, void* pOut, void* pInOut, RwInt32 nIn);

// See enmu 'RwRenderState'
typedef RwBool (*RwRenderStateSetFunc)(RwRenderState renderState, void* val);
typedef RwBool (*RwRenderStateGetFunc)(RwRenderState renderState, void* val);

typedef RwBool (*RwIm2DRenderLineFunction)(RwIm2DVertex* vertices, RwInt32 numVertices, RwInt32 vert1, RwInt32 vert2);

typedef RwBool (*RwIm2DRenderTriangleFunction)(RwIm2DVertex* vertices, RwInt32 numVertices, RwInt32 vert1, RwInt32 vert2, RwInt32 vert3);

typedef RwBool (*RwIm2DRenderPrimitiveFunction)(RwPrimitiveType primType, RwIm2DVertex* vertices, RwInt32 numVertices);

typedef RwBool (*RwIm2DRenderIndexedPrimitiveFunction)(RwPrimitiveType primType, RwIm2DVertex* vertices, RwInt32 numVertices, RwUInt16* indices, RwInt32 numIndices);

// 56 bytes
typedef struct RwDevice
{
    RwReal gammaCorrection;              // 0x00
    RwSystemFunc fpSystem;               // 0x04
    RwReal zBufferNear;                  // 0x08
    RwReal zBufferFar;                   // 0x0c
    RwRenderStateSetFunc setRenderState; // 0x10
    RwRenderStateGetFunc getRenderState; // 0x14                 
    RwIm2DRenderLineFunction fpIm2DRenderLine; // 0x18
    RwIm2DRenderTriangleFunction fpIm2DRenderTriangle; // 0x1c
    RwIm2DRenderPrimitiveFunction fpIm2DRenderPrimitive; // 0x20
    RwIm2DRenderIndexedPrimitiveFunction fpIm2DRenderIndexedPrimitive; // 0x24
    u8 unkData2[0x10];
} RwDevice;

typedef enum
{
    rwMEMHINTDUR_NADURATION = 0x00000000,
    rwMEMHINTDUR_FUNCTION   = 0x00010000,
    rwMEMHINTDUR_FRAME      = 0x00020000,
    rwMEMHINTDUR_EVENT      = 0x00030000,
    rwMEMHINTDUR_GLOBAL     = 0x00040000,
    rwMEMHINTDUR_MASK       = 0x00FF0000
} RwMemoryHintDuration;

// 16 bytes
typedef struct RwMemoryFunctions
{
    void* (*RwMalloc)(RwUInt32 size, RwUInt32 hint);
    void  (*RwFree)(void* ptr);
    void* (*RwRealloc)(void* ptr, RwUInt32 newSize, RwUInt32 hint);
    void* (*RwCalloc)(RwUInt32 elemCount, RwUInt32 elemSize, RwUInt32 hint);
} RwMemoryFunctions;

// 300 bytes
typedef struct
{
    void* currCamera;                      // 0x00
    void* currWorld;                       // 0x04
    u8 unkData1[0x08];
    RwDevice device;                       // 0x10
    RwStandardFunc stdFunc[rwSTANDARDMAX]; // 0x48
    RwLinkList dirtyFrameList;             // 0xbc
    u8 unkData2[0x08];
    RwChar* (*stringCopy)(RwChar* dest, const RwChar* source); // 0xcc
    u8 unkData2b[0x38];
    RwMemoryFunctions memFuncs;            // 0x108
    void (*internalMalloc)(void);          // 0x118
    void (*internalFree)(void);            // 0x11c
    u8 unkData3[0x04];
    RwBool engineInitialized;              // 0x124
    RwUInt32 resArenaSize;                 // 0x128
} RwGlobals;

extern RwGlobals rwGlobals; // not sure where to place this

RwBool RwEngineGetMatrixTolerances(RwMatrixTolerance* const tolerance);
RwBool RwEngineSetMatrixTolerances(const RwMatrixTolerance* const tolerance);
RwMatrix* RwMatrixOptimize(RwMatrix* matrix, const RwMatrixTolerance* tolerance);
RwMatrix* RwMatrixUpdate(RwMatrix* matrix);
RwMatrix* RwMatrixMultiply(RwMatrix* matrixOut, const RwMatrix* matrixIn1, const RwMatrix* matrixIn2);
RwMatrix* RwMatrixInvert(RwMatrix* matrixOut, const RwMatrix* matrixIn);
RwMatrix* RwMatrixRotate(RwMatrix* matrix, const RwV3d* axis, RwReal angle, RwOpCombineType combineOp);
RwMatrix* RwMatrixScale(RwMatrix* matrix, const RwV3d* scale, RwOpCombineType combineOp);
RwMatrix* RwMatrixTranslate(RwMatrix* matrix, const RwV3d* translation, RwOpCombineType combineOp);
RwMatrix* RwMatrixTransform(RwMatrix* matrix, const RwMatrix* transform, RwOpCombineType combineOp);
RwBool RwMatrixDestroy(RwMatrix* matrix);
RwMatrix* RwMatrixCreate(void);

RwReal RwV3dNormalize(RwV3d* out, const RwV3d* in);
RwV3d* RwV3dTransformVector(RwV3d* out, const RwV3d* in, const RwMatrix* matrix);
RwReal RwV3dLength(const RwV3d* in);
RwReal RwV2dLength(const RwV2d* in);
RwReal RwV2dNormalize(RwV2d* out, const RwV2d* in);
RwV3d* RwV3dTransformPoint(RwV3d* pointOut, const RwV3d* pointIn, const RwMatrix* matrix);

RwUInt32 RwEngineGetVersion();
RwBool RwEngineInit(const RwMemoryFunctions* memFuncs, RwUInt32 flags, RwUInt32 resArenaSize);
RwBool RwEngineGetMatrixTolerances(RwMatrixTolerance * const tolerance);
RwMatrix* RwMatrixTranslate(RwMatrix * matrix, const RwV3d * translation, RwOpCombineType combineOp);
RwMatrix* RwMatrixOptimize(RwMatrix * matrix, const RwMatrixTolerance * tolerance);
RwV3d* RwV3dTransformVector(RwV3d * vectorOut, const RwV3d * vectorIn, const RwMatrix * matrix);
RwReal RwV3dNormalize(RwV3d * out, const RwV3d * in);
RwReal RwV3dLength(const RwV3d * in);
RwMatrix* RwMatrixRotate(RwMatrix * matrix, const RwV3d * axis, RwReal angle, RwOpCombineType combineOp);
RwMatrix* RwMatrixUpdate(RwMatrix * matrix);
RwMatrix* RwMatrixOptimize(RwMatrix * matrix, const RwMatrixTolerance * tolerance);
RwMatrix* RwMatrixRotate(RwMatrix * matrix, const RwV3d * axis, RwReal angle, RwOpCombineType combineOp);
RwMatrix* RwMatrixTranslate(RwMatrix * matrix, const RwV3d * translation, RwOpCombineType combineOp);
RwReal RwV3dLength(const RwV3d * in);
RwReal RwV3dNormalize(RwV3d * out, const RwV3d * in);

int func_004c21e0();

#endif
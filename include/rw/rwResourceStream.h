#ifndef RW_RESOURCE_STREAM_H
#define RW_RESOURCE_STREAM_H

#include "rw/rwcore.h"
#include "rw/rpworld.h"

/* Compact application declarations matching SDK plcore/bastream.h and babinary.h. */
typedef enum RwStreamType
{
    rwNASTREAM = 0,
    rwSTREAMFILE,
    rwSTREAMFILENAME,
    rwSTREAMMEMORY,
    rwSTREAMCUSTOM,
    rwSTREAMTYPEFORCEENUMSIZEINT = 0x7fffffff
} RwStreamType;

typedef enum RwStreamAccessType
{
    rwNASTREAMACCESS = 0,
    rwSTREAMREAD,
    rwSTREAMWRITE,
    rwSTREAMAPPEND,
    rwSTREAMACCESSTYPEFORCEENUMSIZEINT = 0x7fffffff
} RwStreamAccessType;

/* First-party layout of the SDK stream. File and filename streams use the
 * file handle variant; the open type determines which payload is active. */
typedef struct RwStreamMemory
{
    RwUInt32 position;
    RwUInt32 size;
    RwUInt8* block;
} RwStreamMemory;

typedef struct RwStreamCustom
{
    RwBool (*close)(void* data);
    RwUInt32 (*read)(void* data, void* buffer, RwUInt32 length);
    RwBool (*write)(void* data, const void* buffer, RwUInt32 length);
    RwBool (*skip)(void* data, RwUInt32 offset);
    void* data;
} RwStreamCustom;

struct RwStream
{
    RwStreamType type;
    RwStreamAccessType access;
    RwInt32 position;
    union /* tagged: type */ {
        RwStreamMemory memory;
        void* file;
        RwStreamCustom custom;
    } source;
    RwBool rwOwned;
};

typedef struct RwMemory
{
    RwUInt8* start;
    RwUInt32 length;
} RwMemory;

typedef struct RwChunkHeaderInfo
{
    RwUInt32 type;
    RwUInt32 length;
    RwUInt32 version;
    RwUInt32 buildNum;
    RwBool isComplex;
} RwChunkHeaderInfo;

RwStream* RwStreamOpen(RwStreamType type, RwStreamAccessType access, const void* data);
RwStream* RwStreamSkip(RwStream* stream, RwUInt32 offset);
RwUInt32 RwStreamRead(RwStream* stream, void* buffer, RwUInt32 length);
RwBool RwStreamClose(RwStream* stream, void* data);
RwStream* RwStreamReadChunkHeaderInfo(RwStream* stream, RwChunkHeaderInfo* chunk);
RpClump* RpClumpStreamRead(RwStream* stream);

typedef struct RwTexDictionary RwTexDictionary;
typedef RwTexture* (*RwTextureCallBack)(RwTexture* texture, void* data);

typedef struct RpSpline RpSpline;

RpSpline* RpSplineStreamRead(RwStream* stream);
RwTexDictionary* RtPITexDictionaryStreamRead(RwStream* stream);
RwTexDictionary* RwTexDictionaryStreamRead(RwStream* stream);
RwBool RwTexDictionaryDestroy(RwTexDictionary* dictionary);
const RwTexDictionary* RwTexDictionaryForAllTextures(const RwTexDictionary* dictionary,
                                                      RwTextureCallBack callback, void* data);

/* Linear progression of the time parameter, not the shape of the spline. */
enum SplineTimeMode {
    SPLINE_TIME_LINEAR = 10,
};

#endif

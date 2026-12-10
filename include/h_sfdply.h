#ifndef H_SFDPLY_H
#define H_SFDPLY_H

#include "Utils.h"
#include "rw/rwplcore.h"

typedef struct KwlnTask KwlnTask;

typedef enum
{
    HSFD_ORPHEUSAWAKENING = 7
} HSfdId;

typedef enum
{
    HSFD_STATE_IDLE,
    HSFD_STATE_WAIT_FOR_FADE = 2,
    HSFD_STATE_FADE_IN,
    HSFD_STATE_PLAYING,
    HSFD_STATE_FADE_OUT,
    HSFD_STATE_CLEANUP,
    HSFD_STATE_COUNTDOWN,       // 7. Starts a 30 frame timer and runs through 8 and 9 into 10
    HSFD_STATE_COUNTDOWN_8,
    HSFD_STATE_COUNTDOWN_9,
    HSFD_STATE_COUNTDOWN_WAIT,  // 10
    HSFD_STATE_NO_MEMORY        // 11. Prints the allocation failure until a button is pressed
} HSfdState;

// 48 bytes. Sofdec player creation parameters (MWSFD_CRPRM).
typedef struct HSfdPlayerParam
{
    s32 mode;           // 0x00. 1: Sofdec file
    s32 maxBitRate;     // 0x04
    s32 maxWidth;       // 0x08
    s32 maxHeight;      // 0x0C
    s32 maxSkip;        // 0x10
    s32 bufferSeconds;  // 0x14
    void* work;         // 0x18
    s32 workSize;       // 0x1C
    s32 component;      // 0x20
    s32 bufferFormat;   // 0x24
    s32 reserved28;     // 0x28
    s32 reserved2C;     // 0x2C
} HSfdPlayerParam;

// 144 bytes. The decoded frame record the player hands out (mwPlyGetCurFrm).
typedef struct HSfdFrame
{
    void* buffer;               // 0x00
    s32 displayFrame;           // 0x04
    s32 bufferFormat;           // 0x08
    s32 width;                  // 0x0C
    s32 height;                 // 0x10
    s32 macroblockWidth;        // 0x14
    s32 macroblockHeight;       // 0x18
    s32 pictureType;            // 0x1C
    s32 frameRate;              // 0x20
    s32 frameNumber;            // 0x24
    s32 time;                   // 0x28
    s32 timeUnit;               // 0x2C
    s32 concatenation;          // 0x30
    s32 frameInFile;            // 0x34
    s32 timeInFile;             // 0x38
    s32 errorCount;             // 0x3C
    s32 recoveryCount;          // 0x40
    void* pictureUserData;      // 0x44
    s32 pictureUserLength;      // 0x48
    s32 frameType;              // 0x4C
    u64 extension[7];           // 0x50
    void* supplementalData;     // 0x88
    s32 supplementalLength;     // 0x8C
} HSfdFrame;

// 544 bytes. The movie task owns every pointer in this structure.
typedef struct HSfd
{
    u8 streamHeader[0x04];          // 0x000
    void* decoder;                  // 0x004. The Sofdec player handle
    HSfdPlayerParam params;         // 0x008
    s32 playerStatus;               // 0x038
    u8 reserved3C[0x04];            // 0x03C
    HSfdFrame frame;                // 0x040
    void* renderTarget;             // 0x0D0
    void* streamDescriptor;         // 0x0D4. The decoder work memory again
    s32 usesLoopPlayer;             // 0x0D8
    u8 reservedDC[0x04];            // 0x0DC
    RwIm2DVertex quads[4];          // 0x0E0
    void* decoderWork;              // 0x1E0
    s16 state;                      // 0x1E4. See enum 'HSfdState'.
    s16 fadeOutFrames;              // 0x1E6. The movie's fade-out length when it has a fade
    s16 unknown1E8;                 // 0x1E8
    s16 id;                         // 0x1EA. See enum 'HSfdId'.
    s16 unknown1EC;                 // 0x1EC
    s16 stateTimer;                 // 0x1EE
    u8 reserved1F0[0x04];           // 0x1F0
    u32 isStart;                    // 0x1F4
    s32 decodeResult;               // 0x1F8
    u32 ownsCamera;                 // 0x1FC
    void* displayBuffer;            // 0x200
    s32 fadeOutFrame;               // 0x204
    s32 fadeInFrame;                // 0x208
    s32 streamFlags;                // 0x20C
    s32 frameWidth;                 // 0x210
    s32 frameHeight;                // 0x214
    u8 trailingData[0x08];          // 0x218
} HSfd;

void* H_SfdPlay_UpdateTask(KwlnTask* sfdPlayTask);
void H_SfdPlay_DestroyTask(KwlnTask* sfdPlayTask);
KwlnTask* H_SfdPlay_CreateTaskIdle(KwlnTask* parent);

u32 H_SfdPlayCmd_CALL_MOVIE(void);
u32 H_SfdPlayCmd_MOVIE_SYNC(void);

KwlnTask* H_SfdPlay_CreateTask(KwlnTask* parent, s16 movieId);

KwlnTask* func_0010bce0(KwlnTask* parent, s32 id);

#endif
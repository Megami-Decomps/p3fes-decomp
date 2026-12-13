#ifndef H_SFDPLY_H
#define H_SFDPLY_H

#include "Utils.h"
#include "rw/rwplcore.h"

typedef struct KwlnTask KwlnTask;

/* The movie id: the index of gSfdMovieTable (0x5d4b70, 0x28-byte rows: file name, raster kind, maximum size, fade frames), the `movieId` of H_SfdPlay_CreateTask and the id
 * HSfd::id keeps. Every name is the stem of the row's retail file name (w6rev-sys re-derived all 44 from the table: 44 of 44 equal the .sfd stem; row 0 is 'test\\tohyam\\staff000.sfd').
 * HSFD_ORPHEUSAWAKENING is the older alias of id 7. Names and evidence: the w6-sys enum proposals and their review (docs/notes/recovery-inventory-64.md). */
typedef enum
{
    HSFD_STAFF000_TEST = 0, /* test\tohyam\staff000.sfd */
    HSFD_P3CTOP = 1, /* sfd/P3CTOP.sfd */
    HSFD_ED = 2, /* sfd/ED.sfd */
    HSFD_P3CT001 = 3, /* sfd/P3CT001.sfd */
    HSFD_P3CT002 = 4, /* sfd/P3CT002.sfd */
    HSFD_P3CT003 = 5, /* sfd/P3CT003.sfd */
    HSFD_P3CT004 = 6, /* sfd/P3CT004.sfd */
    HSFD_P3CT005 = 7, /* sfd/P3CT005.sfd */
    HSFD_P3CT006 = 8, /* sfd/P3CT006.sfd */
    HSFD_P3CT007 = 9, /* sfd/P3CT007.sfd */
    HSFD_P3CT008 = 10, /* sfd/P3CT008.sfd */
    HSFD_P3CT009 = 11, /* sfd/P3CT009.sfd */
    HSFD_P3CT010 = 12, /* sfd/P3CT010.sfd */
    HSFD_P3CT013 = 13, /* sfd/P3CT013.sfd */
    HSFD_P3CT015 = 14, /* sfd/P3CT015.sfd */
    HSFD_P3CT019_01 = 15, /* sfd/P3CT019_01.sfd */
    HSFD_P3CT019_02 = 16, /* sfd/P3CT019_02.sfd */
    HSFD_P3CT021 = 17, /* sfd/P3CT021.sfd */
    HSFD_P3CT023 = 18, /* sfd/P3CT023.sfd */
    HSFD_P3CT026 = 19, /* sfd/P3CT026.sfd */
    HSFD_P3CT027_01 = 20, /* sfd/P3CT027_01.sfd */
    HSFD_P3CT027_02 = 21, /* sfd/P3CT027_02.sfd */
    HSFD_P3CT028 = 22, /* sfd/P3CT028.sfd */
    HSFD_P3CT029 = 23, /* sfd/P3CT029.sfd */
    HSFD_P3CT030_01 = 24, /* sfd/P3CT030_01.sfd */
    HSFD_P3CT030_02 = 25, /* sfd/P3CT030_02.sfd */
    HSFD_P3CT001_01 = 26, /* sfd/P3CT001_01.sfd */
    HSFD_P3CT001_02 = 27, /* sfd/P3CT001_02.sfd */
    HSFD_P3CT002_00 = 28, /* sfd/P3CT002_00.sfd */
    HSFD_P3CT017 = 29, /* sfd/P3CT017.sfd */
    HSFD_P3CT022_01 = 30, /* sfd/P3CT022_01.sfd */
    HSFD_P3CT022_02 = 31, /* sfd/P3CT022_02.sfd */
    HSFD_STAFF_ROLL_A = 32, /* sfd/STAFF_ROLL_A.sfd */
    HSFD_STAFF_ROLL_B = 33, /* sfd/STAFF_ROLL_B.sfd */
    HSFD_GAME_START = 34, /* sfd/GAME_START.sfd */
    HSFD_P3CTOP2 = 35, /* sfd/P3CTOP2.sfd */
    HSFD_P3FCT001 = 36, /* sfd/P3FCT001.sfd */
    HSFD_P3FCT002 = 37, /* sfd/P3FCT002.sfd */
    HSFD_P3FCT003 = 38, /* sfd/P3FCT003.sfd */
    HSFD_P3FCT004 = 39, /* sfd/P3FCT004.sfd */
    HSFD_P3FCT005 = 40, /* sfd/P3FCT005.sfd */
    HSFD_P3FCT006 = 41, /* sfd/P3FCT006.sfd */
    HSFD_STAFF_ROLL_F = 42, /* sfd/STAFF_ROLL_F.sfd */
    HSFD_P3FCT007 = 43, /* sfd/P3FCT007.sfd */
    HSFD_ORPHEUSAWAKENING = 7
} HSfdId;

typedef enum
{
    HSFD_STATE_IDLE,
    HSFD_STATE_WAIT_FOR_FADE = 2,
    HSFD_STATE_INITIAL_PLAYBACK,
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
    s32 pad_0028;     // 0x28
    s32 pad_002c;     // 0x2C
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

// 544 bytes. The movie task allocates and frees the decoder work, display buffer and render target it points to (H_SfdPlay_DestroyTask); the pointers inside `frame` come from the player's current frame and are not freed here.
typedef struct HSfd
{
    u8 streamHeader[0x04];          // 0x000
    void* decoder;                  // 0x004. The Sofdec player handle
    HSfdPlayerParam params;         // 0x008
    s32 playerStatus;               // 0x038
    u8 pad_003c[0x04];            // 0x03C
    HSfdFrame frame;                // 0x040
    void* renderTarget;             // 0x0D0
    void* decoderWorkAlias;         // 0x0D4. Non-owning copy of decoderWork (not a second allocation; not cleared on release)
    s32 usesLoopPlayer;             // 0x0D8
    u8 pad_00dc[0x04];            // 0x0DC
    RwIm2DVertex quadVertices[4];          // 0x0E0
    void* decoderWork;              // 0x1E0
    s16 state;                      // 0x1E4. See enum 'HSfdState'.
    s16 fadeOutFrames;              // 0x1E6. The movie's fade-out length when it has a fade
    s16 unused01e8;                 // 0x1E8
    s16 id;                         // 0x1EA. See enum 'HSfdId'.
    s16 pad_01ec;                 // 0x1EC
    s16 stateTimer;                 // 0x1EE
    u8 pad_01f0[0x04];           // 0x1F0
    u32 autoStartAndStopTask;                    // 0x1F4. Selects the task lifetime: set = start playback automatically and stop the task at the end, clear = release the task back to idle (a reusable task can still play with it clear); independent of usesLoopPlayer
    s32 decodeResult;               // 0x1F8
    u32 rendererReinitPending;                 // 0x1FC. Latch set after the renderer teardown and cleared once the renderer is reinitialised with the existing main camera; not camera ownership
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

KwlnTask* H_SfdPlay_CreateTaskForStaffRoll(KwlnTask* parent, s32 id);

/* Movie table raster selector, not a GS pixel format. */
typedef enum HSfdRasterKind
{
    HSFD_RASTER_640X448 = 5,
    HSFD_RASTER_640X368 = 6
} HSfdRasterKind;

#endif
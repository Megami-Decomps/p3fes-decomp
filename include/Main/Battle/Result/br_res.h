#ifndef BR_RES_H
#define BR_RES_H
#include "Utils.h"

typedef struct HCdvd HCdvd;
typedef struct RwRaster RwRaster;

/* Resource block of the battle result screen (0x50 bytes). */
typedef struct BrRes {
    u32 loadMask;       // 0x00. Bit n: request n has been issued
    u32 readyMask;      // 0x04. 1/2 textures, 4 buffers, 0x10 panel set, 0x20 data, 0x40 icons
    u32 unused0008; // 0x08. written only by brResInit (zeroed once)
    HCdvd* request[3];     // 0x0c. cdvd requests
    u32 pad_0018;         // 0x18
    void* texture[2];   // 0x1c. bp_tex handles (bpTexCreateFromSpr)
    void* buffer[2];    // 0x24
    void* data;         // 0x2c
    void* icon[2];      // 0x30. bp_tex handles
    void* panel[4];     // 0x38. bp_tex handles
    RwRaster* raster[2]; // 0x48
} BrRes;

void brResInit(BrRes* work);
void brResRequestBaseArchive(void);
u32 brResIsBaseArchiveLoading(void);
void brResRequestLevelArchive(void);
u32 brResIsLevelArchiveLoading(void);
void brResRequestLvhArchive(void);
u32 brResIsLvhArchiveLoading(void);
void* brResGetPanelTexture(s32 index);
RwRaster* brResGetPanelRaster(s32 index);
void brResShutdown(void);
void brResUpdate(void);
void* brResGetTexture(s32 index);
void* brResGetBuffer(s32 index);
void* brResGetIcon(s32 index);
void brResSetIconTexture(s32 index, void* data);
void brResCopyData(void* data, u32 size);
u32 brResGetData(void);

#endif
#ifndef BR_ITEM_H
#define BR_ITEM_H

#include "Utils.h"
#include "h_maestro.h"
#include "rw/rwplcore.h"
#include "Main/Social/sfl_psel.h"

// 0x8d0 bytes. Battle-result item popup work structure.
typedef struct BrItemWork
{
    u32 flags;                  // 0x000 bit 0: active, bit 1: animating
    u32 state;                  // 0x004
    MaestroBlobNode* sprite;    // 0x008
    s32 timer;                  // 0x00c
    RwIm2DVertex bg0[4];        // 0x010
    RwIm2DVertex bg1[4];        // 0x110
    RwIm2DVertex bg2[4];        // 0x210
    RwIm2DVertex fadeQuad[4];   // 0x310
    RwIm2DVertex itemQuad[4];   // 0x410
    RwIm2DVertex textQuad[4];   // 0x510
    RwIm2DVertex numQuad[4];    // 0x610
    RwIm2DVertex iconQuad[4];   // 0x710
    RwIm2DVertex tri[3];        // 0x810
} BrItemWork;

typedef char BrItemWork_size_must_be_0x8d0[sizeof(BrItemWork) == 0x8d0 ? 1 : -1];

void maestroBlobSetQuad(RwIm2DVertex* vertices, MaestroBlobNode* sprite, s32 frameIndex);
void maestroBlobSetQuadEdge(RwIm2DVertex* vertices, MaestroBlobNode* sprite, s32 frameIndex, u32 mode);
s32 maestroBlobGetEntryWidth(MaestroBlobNode* sprite, s32 index);
s32 maestroBlobGetEntryHeight(MaestroBlobNode* sprite, s32 index);
RwRaster* maestroBlobGetEntryRaster(MaestroBlobNode* sprite, s32 index);
void sflPselOverlayInit(SflPselOverlayWork* work);
KwlnTask* brItemCreateStockOverBgTask(KwlnTask* parent, void* battle_data);
void brItemStartStockOverBgOutro(void);

#endif

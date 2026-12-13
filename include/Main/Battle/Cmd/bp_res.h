#ifndef BP_RES_H
#define BP_RES_H

#include "Utils.h"
#include "h_cdvd.h"

typedef struct RwRaster RwRaster;

/* Indices into BpResWork.textures, not member indices in the BP_ALL archives. */
#define BP_RES_TEX_I_BATTLE03      2
#define BP_RES_TEX_I_MEMBER01      3
#define BP_RES_TEX_I_B_BAD01       4
#define BP_RES_TEX_PRIMARY_FACE    5
#define BP_RES_TEX_I_BATTLE_ICON01 6

// 0x88 bytes
typedef struct BpResWork
{
    u32 requestFlags;       // 0x00
    u32 readyFlags;       // 0x04. BP_RES_READY_*: resources whose creation finished (the getters require them) and that cleanup may release; distinct from requestFlags
    HCdvd* bpAllCdvd;       // 0x08
    u32 pad_000c;             // 0x0c
    void* textures[7];      // 0x10
    s32 unused002c[3]; // 0x2c. written only by bpResRequestPanelArchive (cleared, one word per active party member); nothing reads it
    void* partyTextures[3]; // 0x38
    s32 partyIdx;           // 0x44
    s32 partyIds[3];        // 0x48
    void* buffers[6];       // 0x54
    u32 unused006c; // 0x6c. written only by bpResStoreIntroModeCopy (the intro mode that bpRootSetIntroMode also keeps in BpRootWork.introMode); its apparent getter returns the constant 0
    HCdvd* tmxCdvd;         // 0x70
    RwRaster* tmxRaster;    // 0x74
    void* subBuffers[3];    // 0x78
    HCdvd* subCdvd;         // 0x84
} BpResWork;

typedef char BpResWork_size_must_be_0x88[sizeof(BpResWork) == 0x88 ? 1 : -1];

void bpResRequestPanelArchive(void);
u32 bpResIsPanelLoading(void);
void bpResStoreIntroModeCopy(u32 value);
u32 bpResReturnZeroStub(void);
void bpResShutdown(void);
void bpResUpdate(void);
void* bpResGetTexture(s32 index);
void* bpResGetPartyTexture(u32 partyId);
void* bpResGetFusionSpellMessage(s32 index);
void* bpResGetTacticsMessage(void);
void* bpResGetCommandMessageArchive(void);
void* bpResGetActionMessageArchive(void);
void* bpResGetSupportMessage(void);
RwRaster* bpResGetIntroRaster(u32 id);
void bpResNoOp(void);
void bpResRequestTutorialArchive(void);
u32 bpResIsTutorialArchiveLoading(void);
void* bpResGetTutorialBuffer(s32 index);
void bpResFreeTutorialBuffers(void);

/* bp_res's work: bp_res.c's functions work on it, bse_main.c's init bpResInit clears two words of it and stores it. */
extern BpResWork* gBpResWork;               // 007ce304
void bpResInit(BpResWork* work);

#endif

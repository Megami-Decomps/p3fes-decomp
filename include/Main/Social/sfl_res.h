#ifndef SFL_RES_H
#define SFL_RES_H

#include "Utils.h"

struct HCdvd;
struct RwRaster;

/* Pending CD I/O and the raster/blob objects it produces (0x84 bytes). */
typedef struct SflResourceManager
{
    u32 requestFlags;                  // 0x00
    u32 loadedFlags;                   // 0x04
    struct RwRaster* groundRasters[3]; // 0x08
    struct RwRaster* baseRasters[5]; // 0x14
    struct RwRaster* baseSecondaryRasters[6]; // 0x28
    struct RwRaster* effectRasters[6]; // 0x40
    void* baseSpriteData; // 0x58
    void* tutorialFiles[2]; // 0x5c
    struct HCdvd* groundRequest; // 0x64
    struct HCdvd* baseRequest; // 0x68
    struct HCdvd* effectRequest; // 0x6c
    struct HCdvd* tutorialRequest; // 0x70
    struct HCdvd* personaChangeRequest; // 0x74
    void* baseDataFiles[2]; // 0x78
    void* personaChangeSprite;         // 0x80 bp_tex handle (bpTexCreateFromSpr)
} SflResourceManager;

typedef char SflResourceManager_size_must_be_0x84[
    sizeof(SflResourceManager) == 0x84 ? 1 : -1];

void pscModelSetAxisScale(void* work, const f32* value);
void pscModelSetSpriteRotation(void* work, const f32* value);
void pscModelSetPersonaSpriteLocked(void* work);
void pscModelSetPersonaSpriteRange(void* work);
void pscModelSetSuitSpriteScale(void* work, f32 value);
void sflResInit(SflResourceManager* work);
void sflResUpdate(void);
u32 sflResIsBaseArchivePending(void);
void sflResShutdown(void);
void sflResRequestBaseArchive(void);
void sflResRequestGroundArchive(void);
u32 sflResIsGroundArchivePending(void);
void sflResRequestEffectArchive(void);
u32 sflResIsEffectArchivePending(void);
void* sflResGetBaseRaster(s32 index);
void* sflResGetGroundRaster(s32 index);
void* sflResGetBaseSecondaryRaster(s32 index);
void* sflResGetEffectRaster(s32 index);
void* sflResGetBaseDataFile(s32 index);
void* sflResGetBaseSpriteData(void);
struct SflGroundRasterResource;
void sflResLoadGroundRasters(struct SflGroundRasterResource* resource);
void sflResRequestTutorialArchive(void);
u32 sflResIsTutorialArchivePending(void);
void* sflResGetTutorialFile(s32 index);
void sflResDestroyTutorialFiles(void);
void sflResRequestPersonaChangeSprite(void);
u32 sflResIsPersonaChangeSpritePending(void);
void* sflResGetPersonaChangeSprite(void);
void sflResDestroyPersonaChangeSprite(void);

#endif

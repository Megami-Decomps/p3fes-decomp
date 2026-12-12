#ifndef FCL_SHOP_PACKS_H
#define FCL_SHOP_PACKS_H

#include "type.h"

typedef struct FclShopSpritePackEntry
{
    s8 setIndex;    // 0x00
    u8 pad_01;
    s16 frame;      // 0x02
    s16 offsetX;    // 0x04
    s16 offsetY;    // 0x06
} FclShopSpritePackEntry;

/* Descriptor in SLUS data (sprite-set paths and an entry table), not a disk header. Draw code does not
 * check entryIndex against entryCount, setIndex (s8) against count, or frame + frameOffset against that
 * SPR's output count. Drugstore entry 0 is set 2 (i_shop_icon01.spr), frame 0. fclSpritePackDrawSprite
 * adds entry offsets to x/y; the Ex and ExKeepStates variants scale them by scaleX/scaleY. */
typedef struct FclShopSpritePackFile
{
    const char *const *name;            // 0x00
    s32 count;                          // 0x04
    const FclShopSpritePackEntry *entries; // 0x08
    s32 entryCount;                     // 0x0c
} FclShopSpritePackFile;

/* Runtime sprite pack: loaded sprite sets plus the entry table of the file. */
typedef struct FclShopSpritePack
{
    s32 loaded;                         // 0x00. Number of sets loaded so far
    const FclShopSpritePackFile *file;  // 0x04
    struct MaestroBlobNode **sets;      // 0x08
    const FclShopSpritePackEntry *entries; // 0x0c
    s32 entryCount;                     // 0x10. Entries in the file's table
    struct MaestroBlobNode* setStorage[1]; // 0x14
} FclShopSpritePack;
struct HCdvd;
void fclSpritePackInit(const FclShopSpritePackFile *file, struct HCdvd *request);
void fclSpritePackDestroy(void);
u32 fclSpritePackLoadCurrent(void);
u32 fclSpritePackLoadSets(FclShopSpritePack *pack);
const FclShopSpritePackFile* fclShopGetSpritePackFile(s32 curveKind);
const FclShopSpritePackFile* fclMcGetSpritePackFile(void);
extern const FclShopSpritePackFile gMcSpritePackFile; /* 006a99c0: the tenth pack file, after the nine shop packs */

typedef void (*FclShopFontCallback)(s32 x, s32 y, f32 depth, u32 color, s32 palette, s32 glyph, s32 index, s32 length, void *userData);
u32 fclDrawSpriteDrawNumberText(s32 x, s32 y, f32 depth, u32 color, s32 palette, const char* text,
                 u32 flags, s32 spacing, FclShopFontCallback draw, void *userData);

#endif

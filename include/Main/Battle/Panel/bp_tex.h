#ifndef BP_TEX_H
#define BP_TEX_H

#include "Utils.h"

typedef struct RwRaster RwRaster;
struct SflCardNode;
struct SflResultPanel;
struct BcmPanel;

typedef struct BpTexColor {
    u8 red;
    u8 green;
    u8 blue;
    u8 alpha;
} BpTexColor;
typedef char BpTexColorSizeCheck[(sizeof(BpTexColor) == 4) ? 1 : -1];

struct BpTexTexture;
typedef struct BpTexFrameData
{
    struct BpTexTexture* texture;
    u32 id;
    u32 rasterIndex;
    s32 width;
    s32 height;
    s32 x;
    s32 y;
    BpTexColor corners[4];
} BpTexFrameData;

/* One vertex of a panel quad (0x40 bytes; a quad is four of them). */
typedef struct BpTexVertex
{
    f32 x;                /* 0x00 */
    f32 y;                /* 0x04 */
    f32 depth;            /* 0x08 */
    u32 unk_0C;           /* 0x0C */
    f32 u;                /* 0x10 */
    f32 v;                /* 0x14 */
    f32 reciprocalDepth;  /* 0x18 */
    u32 unk_1C;           /* 0x1C */
    f32 color[4];         /* 0x20 */
    u8 unk_30[0x10];      /* 0x30 */
} BpTexVertex;

/* Reusable panel geometry: bpTexSetQuadCorners reads four XY pairs, while
 * bpTexSetQuadRect reads the first two pairs as the origin and extent. */
typedef f32 BpTexGeometry[8];

void* bpTexCreateFromSpr(void* sprMemory);
RwRaster* bpTexCreateTmxRaster(void* tmxMemory);

void bpTexDestroy(void* textureData);
void* bpTexGetFrame(void* textureData, s32 index);
RwRaster* bpTexGetFrameRaster(void* frameData);
void bpTexGetFrameUv(void* frameData, f32* uv);
void bpTexGetFrameUvMode(void* frame, f32* uv, u32 mode);
void bpTexSetQuadFrame(void* destination, void* frameData);
void bpTexSetQuadCorners(void* destination, const f32* vertices);
void bpTexSetQuadRect(void* destination, const f32* rect);
void bpTexSetQuadColor(void* destination, const u8* color);
void bpTexSetQuadCornerColors(void* destination, const BpTexColor* colors);
void bpTexSetQuadRotated(void* destination, const f32* center, const f32* direction, const f32* size);
void bpTexSetQuadFrameMode(void* destination, void* frameData, u32 mode);
f32 bpTexGetDepth(s32 duration);
void bpTexSetQuadDepth(void* destination, f32 value);
void bpTexSetQuadUvCorners(void* destination, const f32* rect);
void bpTexSetQuadUvRect(void* destination, const f32* rect);

void sflCardDraw(void);
void sflCardBeginRender(void);
s32 sflCardGetRootCount(void);
void sflCardSetTransitionPending(u32* work);
void sflCardQueueNodePair(u32 first, u32 second);
struct SflCardNode* sflCardFindFreeNode(void);
struct SflCardNode* sflCardFindNodeByIndex(u32 index);
s32 sflCardGetNodeCount(void);
void sflCardQueueNodeRange(s32 start, s32 count);
void sflCardRemoveNodeAt(s32 index);
u32 sflCardIsShuffleActive(void);
struct SflCardNode* sflCardGetCurrentNode(void);
struct SflCardNode* sflCardFindNodeById(u32 id);
void sflCardApplyGlobalAlpha(f32 amount, void* node);
u32 sflCardHasPendingNode(void);
void sflCardUpdateNode(struct SflCardNode* node);
void sflCardCollectLeafPos(struct SflCardNode* node, struct SflResultPanel** panels, s32* count);
void sflCardCollectLeaves(struct SflCardNode* node, struct SflCardNode** leaves, s32* count);
void sflCardBuildPosition(f32* output, u32 index, void* source, u32 count);
void sflCardBuildFixedPosition(f32* output, void* source);
void bcmPanelInit(struct BcmPanel* work);
void bcmPanelDestroy(void);
void bcmPanelOpen(u32 selection);
void bcmPanelClose(void);
void bcmPanelDraw(void);
void bcmPanelDrawTexts(void);
#endif


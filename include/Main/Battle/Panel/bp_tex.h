#ifndef BP_TEX_H
#define BP_TEX_H

#include "Utils.h"
#include "rw/rwplcore.h"

typedef struct RwRaster RwRaster;
struct SflCardNode;
struct PscModel;
struct BcmPanel;

typedef struct BpTexColor {
    u8 red;
    u8 green;
    u8 blue;
    u8 alpha;
} BpTexColor;
typedef char BpTexColorSizeCheck[(sizeof(BpTexColor) == 4) ? 1 : -1];

struct BpTexSprHeader;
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

/* Reusable panel geometry: bpTexSetQuadCorners reads four XY pairs, while
 * bpTexSetQuadRect reads the first two pairs as the origin and extent. */
typedef f32 BpTexGeometry[8];

struct BpTexTexture* bpTexCreateFromSpr(struct BpTexSprHeader* source);
RwRaster* bpTexCreateTmxRaster(void* tmxMemory);

void bpTexDestroy(struct BpTexTexture* texture);
BpTexFrameData* bpTexGetFrame(const struct BpTexTexture* texture, s32 index);
RwRaster* bpTexGetFrameRaster(const BpTexFrameData* frameData);
void bpTexGetFrameUv(BpTexFrameData* frame, f32* uv);
void bpTexGetFrameUvForMode(BpTexFrameData* frame, f32* uv, u32 mode);
void bpTexSetQuadFrame(RwIm2DVertex* quad, BpTexFrameData* frame);
void bpTexSetQuadCorners(RwIm2DVertex* quad, const f32* vertices);
void bpTexSetQuadRect(RwIm2DVertex* quad, const f32* rect);
void bpTexSetQuadColor(RwIm2DVertex* quad, const u8* color);
void bpTexSetQuadCornerColors(RwIm2DVertex* quad, const BpTexColor* colors);
void bpTexSetQuadRotated(RwIm2DVertex* quad, const f32* center, const f32* direction, const f32* size);
void bpTexSetQuadFrameMode(RwIm2DVertex* quad, BpTexFrameData* frame, u32 mode);
f32 bpTexGetDepth(s32 duration);
void bpTexSetQuadDepth(RwIm2DVertex* quad, f32 value);
void bpTexSetQuadUvCorners(RwIm2DVertex* quad, const f32* rect);
void bpTexSetQuadUvRect(RwIm2DVertex* quad, const f32* rect);

void sflCardDraw(void);
void sflCardBeginRender(void);
s32 sflCardGetRootCount(void);
void sflCardSetTransitionPending(u32* work);
void sflCardQueueNodePair(u32 first, u32 second);
struct SflCardNode* sflCardFindFreeNode(void);
struct SflCardNode* sflCardFindNodeByIndex(u32 index);
s32 sflCardCountRootNodes(void);
void sflCardQueueNodeRange(s32 start, s32 count);
void sflCardQueueOpenStack(s32 index); /* index counts from the END of the stack list, not a card index */
u32 sflCardIsShuffleActive(void);
struct SflCardNode* sflCardGetCurrentNode(void);
struct SflCardNode* sflCardFindRootByIndex(u32 id);
void sflCardTintLeafPanelsPink(f32 amount, void* node);
u32 sflCardHasPendingNode(void);
void sflCardUpdateNode(struct SflCardNode* node);
void sflCardCollectLeafPanels(struct SflCardNode* node, struct PscModel** panels, s32* count);
void sflCardCollectLeaves(struct SflCardNode* node, struct SflCardNode** leaves, s32* count);
void sflCardBuildPosition(RwV3d* output, u32 index, const struct PscModel* source, u32 count);
void sflCardBuildFixedPosition(RwV3d* output, const struct PscModel* source);
void bcmPanelInit(struct BcmPanel* work);
void bcmPanelDestroy(void);
void bcmPanelOpen(u32 selection);
void bcmPanelClose(void);
void bcmPanelDraw(void);
void bcmPanelRender(void);
#endif


#ifndef BP_TEX_H
#define BP_TEX_H

#include "Utils.h"

typedef struct RwRaster RwRaster;
struct SflCardNode;
struct SflResultPanel;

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

/* Reusable panel geometry: func_0021d890 reads four XY pairs, while
 * func_0021d8e0 reads the first two pairs as the origin and extent. */
typedef f32 BpTexGeometry[8];

void* bpTex0021c9f0(void* sprMemory);
RwRaster* bpTexCreateTmxRaster(void* tmxMemory);

void func_0021cc20(void* textureData);
void* func_0021cca0(void* textureData, s32 index);
RwRaster* func_0021cce0(void* frameData);
void func_0021cd00(void* frameData, f32* uv);
void func_0021cec0(void* frame, f32* uv, u32 mode);
void func_0021d3b0(void* destination, void* frameData);
void func_0021d890(void* destination, const f32* vertices);
void func_0021d8e0(void* destination, const f32* rect);
void func_0021d950(void* destination, const u8* color);
void func_0021dd60(void* destination, const BpTexColor* colors);
void func_0021e170(void* destination, const f32* center, const f32* direction, const f32* size);
void func_0021e380(void* destination, void* frameData, u32 mode);
f32 func_0021ea00(s32 duration);
void func_0021eac0(void* destination, f32 value);
void func_0021eae0(void* destination, const f32* rect);
void func_0021eb80(void* destination, const f32* rect);

void bpTexSortVisibleNodes(void);
void bpTexBeginRender(void);
void bpTexResetNodes(void);
void bpTexSetTransitionPending(u32* work);
void bpTexQueueNodePair(u32 first, u32 second);
struct SflCardNode* bpTexFindFreeNode(void);
struct SflCardNode* bpTexFindNodeByIndex(u32 index);
s32 bpTexGetNodeCount(void);
void bpTexQueueNodeRange(s32 start, s32 count);
void bpTexRemoveNodeAt(s32 index);
u32 bpTexIsShuffleActive(void);
struct SflCardNode* bpTexGetCurrentNode(void);
struct SflCardNode* bpTexFindNodeById(u32 id);
void bpTexApplyGlobalAlpha(f32 amount, void* node);
u32 bpTexHasPendingNode(void);
void bpTexUpdateNode(struct SflCardNode* node);
void bpTexCollectLeafPos(struct SflCardNode* node, struct SflResultPanel** panels, s32* count);
void bpTexCollectLeaves(void* node, void* values, s32* count);
void bpTexBuildPosition(f32* output, u32 index, void* source, u32 count);
void bpTexBuildFixedPosition(f32* output, void* source);
void bcmPanelInit(void* work);
void bcmPanelDestroy(void);
void func_0021f150(u32 selection);
void func_0021f3c0(void);
void bcmPanelDraw(void);
void func_00221b60(void);
#endif


#include "Utils.h"
#include "Main/Social/gc_model.h"
#include "include_asm.h"
#include "Kosaka/k_assert.h"
#include "Main/Battle/Panel/sfl_dataTwinTypes.h"
#include "Main/Battle/Panel/sfl_rewardTables.h"
#include "Main/g_data.h"
#include "libm.h"
#include "Main/Battle/Panel/sfl_data.h"
#include "libc.h"
extern f32 gSflDataLowerY; // 007cb024, -3.84f

typedef struct PanelUv {
    f32 u;
    f32 v;
} PanelUv;

typedef struct PanelVec3 {
    f32 x;
    f32 y;
    f32 z;
} PanelVec3;

typedef struct PanelQuaternion {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
} PanelQuaternion;


typedef struct PanelMatrix {
    PanelVec3 right;
    u32 flags;
    PanelVec3 up;
    u32 pad1;
    PanelVec3 at;
    u32 pad2;
    PanelVec3 pos;
    u32 pad3;
} PanelMatrix;

typedef struct PanelTransform {
    u8 pad_00[0x10];
    PanelQuaternion rotation;
    PanelVec3 translation;
    PanelVec3 scale;
    void* model;
} PanelTransform;
extern void pscModelBuildTileVertices(void* destination, PscModel* model);
extern f32 gTwoPi;



extern int sprintf(char*, const char*, ...);
extern u32 strlen(const char*);

static const SflCardRank sSflCardRankRows[196] = // 0068d140
{
    { 0 },
    { 255, 100, 0, 5, 10, 0, 1, 1 },
    { 255, 100, 0, 5, 10, 0, 1, 1 },
    { 255, 100, 0, 5, 10, 0, 1, 1 },
    { 255, 100, 0, 5, 10, 0, 1, 1 },
    { 255, 100, 0, 5, 10, 0, 1, 1 },
    { 255, 100, 0, 5, 10, 0, 1, 1 },
    { 255, 100, 0, 5, 10, 0, 1, 1 },
    { 255, 100, 0, 5, 10, 0, 1, 1 },
    { 255, 100, 0, 5, 10, 0, 1, 1 },
    { 255, 100, 0, 5, 10, 0, 1, 1 },
    { 255, 100, 0, 5, 10, 0, 1, 1 },
    { 255, 100, 0, 5, 10, 0, 2, 2 },
    { 255, 100, 0, 5, 10, 0, 2, 2 },
    { 255, 100, 0, 5, 10, 0, 2, 2 },
    { 255, 100, 0, 5, 10, 0, 2, 2 },
    { 255, 100, 0, 5, 10, 0, 2, 2 },
    { 255, 100, 0, 5, 10, 0, 2, 2 },
    { 255, 100, 0, 5, 10, 0, 2, 2 },
    { 255, 100, 0, 5, 10, 0, 2, 2 },
    { 255, 100, 0, 5, 10, 0, 2, 2 },
    { 255, 100, 0, 5, 10, 0, 2, 2 },
    { 255, 100, 0, 5, 10, 0, 2, 2 },
    { 255, 100, 0, 5, 10, 0, 2, 2 },
    { 255, 100, 0, 5, 10, 0, 2, 2 },
    { 255, 100, 0, 5, 10, 0, 2, 2 },
    { 255, 100, 0, 5, 10, 0, 2, 2 },
    { 255, 100, 0, 5, 10, 0, 2, 2 },
    { 255, 100, 0, 5, 10, 0, 2, 2 },
    { 255, 100, 0, 5, 10, 0, 2, 2 },
    { 255, 100, 0, 5, 10, 0, 2, 2 },
    { 255, 100, 0, 5, 10, 0, 2, 2 },
    { 255, 100, 0, 5, 10, 0, 3, 3 },
    { 255, 100, 0, 5, 10, 0, 3, 3 },
    { 255, 100, 0, 5, 10, 0, 3, 3 },
    { 255, 100, 0, 5, 10, 0, 3, 3 },
    { 255, 100, 0, 5, 10, 0, 3, 3 },
    { 255, 100, 0, 5, 10, 0, 3, 3 },
    { 255, 100, 0, 5, 10, 0, 3, 3 },
    { 255, 100, 0, 5, 10, 0, 3, 3 },
    { 255, 100, 0, 5, 10, 0, 3, 3 },
    { 255, 100, 0, 5, 10, 0, 3, 3 },
    { 255, 100, 0, 5, 10, 0, 3, 3 },
    { 255, 100, 0, 5, 10, 0, 3, 3 },
    { 255, 100, 0, 5, 10, 0, 3, 3 },
    { 255, 100, 0, 5, 10, 0, 3, 3 },
    { 255, 100, 0, 5, 10, 0, 3, 3 },
    { 255, 100, 0, 5, 10, 0, 4, 4 },
    { 255, 100, 0, 5, 10, 0, 4, 4 },
    { 255, 100, 0, 5, 10, 0, 4, 4 },
    { 255, 100, 0, 5, 10, 0, 4, 4 },
    { 255, 100, 0, 5, 10, 0, 4, 4 },
    { 255, 100, 0, 5, 10, 0, 4, 4 },
    { 255, 100, 0, 5, 10, 0, 4, 4 },
    { 255, 100, 0, 5, 10, 0, 4, 4 },
    { 255, 100, 0, 5, 10, 0, 4, 4 },
    { 255, 100, 0, 5, 10, 0, 5, 5 },
    { 255, 100, 0, 5, 10, 0, 5, 5 },
    { 255, 100, 0, 5, 10, 0, 5, 5 },
    { 255, 100, 0, 5, 10, 0, 5, 5 },
    { 255, 100, 0, 5, 10, 0, 5, 5 },
    { 255, 100, 0, 5, 10, 0, 5, 5 },
    { 255, 100, 0, 5, 10, 0, 5, 5 },
    { 255, 100, 0, 5, 10, 0, 5, 5 },
    { 255, 100, 0, 5, 10, 0, 5, 5 },
    { 255, 100, 0, 5, 10, 0, 5, 5 },
    { 255, 100, 0, 5, 10, 0, 5, 5 },
    { 255, 100, 0, 5, 10, 0, 5, 5 },
    { 255, 100, 0, 5, 10, 0, 6, 6 },
    { 255, 100, 0, 5, 10, 0, 6, 6 },
    { 255, 100, 0, 5, 10, 0, 6, 6 },
    { 255, 100, 0, 5, 10, 0, 6, 6 },
    { 255, 100, 0, 5, 10, 0, 6, 6 },
    { 255, 100, 0, 5, 10, 0, 6, 6 },
    { 255, 100, 0, 5, 10, 0, 6, 6 },
    { 255, 100, 0, 5, 10, 0, 6, 6 },
    { 255, 100, 0, 5, 10, 0, 6, 6 },
    { 255, 100, 0, 5, 10, 0, 6, 6 },
    { 255, 100, 0, 5, 10, 0, 6, 6 },
    { 255, 100, 0, 5, 10, 0, 6, 6 },
    { 255, 100, 0, 0, 0, 0, 6, 6 },
    { 255, 100, 0, 100, 0, 0, 6, 6 },
    { 255, 100, 0, 5, 10, 0, 7, 7 },
    { 255, 100, 0, 5, 10, 0, 2, 2 },
    { 255, 100, 0, 5, 10, 0, 7, 7 },
    { 255, 100, 0, 5, 10, 0, 7, 7 },
    { 255, 100, 0, 5, 10, 0, 7, 7 },
    { 255, 100, 0, 5, 10, 0, 7, 7 },
    { 255, 100, 0, 5, 10, 0, 7, 7 },
    { 255, 100, 0, 5, 10, 0, 7, 7 },
    { 255, 100, 0, 5, 10, 0, 7, 7 },
    { 255, 100, 0, 5, 10, 0, 7, 7 },
    { 255, 100, 0, 5, 10, 0, 7, 7 },
    { 255, 100, 0, 5, 10, 0, 7, 7 },
    { 255, 100, 0, 5, 10, 0, 7, 7 },
    { 255, 100, 0, 5, 10, 0, 7, 7 },
    { 255, 100, 0, 5, 10, 0, 7, 7 },
    { 255, 100, 0, 5, 10, 0, 7, 7 },
    { 255, 100, 0, 5, 10, 0, 7, 7 },
    { 255, 100, 0, 5, 10, 0, 8, 8 },
    { 255, 100, 0, 5, 10, 0, 8, 8 },
    { 255, 100, 0, 5, 10, 0, 8, 8 },
    { 255, 100, 0, 5, 10, 0, 8, 8 },
    { 255, 100, 0, 5, 10, 0, 8, 8 },
    { 255, 100, 0, 5, 10, 0, 8, 8 },
    { 255, 100, 0, 5, 10, 0, 8, 8 },
    { 255, 100, 0, 5, 10, 0, 8, 8 },
    { 255, 100, 0, 5, 10, 0, 8, 8 },
    { 255, 100, 0, 5, 10, 0, 8, 8 },
    { 255, 100, 0, 5, 10, 0, 8, 8 },
    { 255, 100, 0, 5, 10, 0, 8, 8 },
    { 255, 100, 0, 5, 10, 0, 8, 8 },
    { 255, 100, 0, 5, 10, 0, 8, 8 },
    { 255, 100, 0, 5, 10, 0, 8, 8 },
    { 255, 100, 0, 5, 10, 0, 9, 9 },
    { 255, 100, 0, 5, 10, 0, 9, 9 },
    { 255, 100, 0, 5, 10, 0, 9, 9 },
    { 255, 100, 0, 5, 10, 0, 9, 9 },
    { 255, 100, 0, 5, 10, 0, 9, 9 },
    { 255, 100, 0, 5, 10, 0, 9, 9 },
    { 255, 100, 0, 5, 10, 0, 10, 10 },
    { 255, 100, 0, 5, 10, 0, 10, 10 },
    { 255, 100, 0, 5, 10, 0, 10, 10 },
    { 255, 100, 0, 5, 10, 0, 10, 10 },
    { 255, 100, 0, 5, 10, 0, 9, 9 },
    { 100, 0, 0, 0, 0, 0, 1, 11 },
    { 100, 0, 0, 0, 0, 0, 2, 12 },
    { 100, 0, 0, 0, 0, 0, 3, 13 },
    { 100, 0, 0, 0, 0, 0, 4, 14 },
    { 100, 0, 0, 0, 0, 0, 5, 15 },
    { 100, 0, 0, 0, 0, 0, 6, 16 },
    { 255, 100, 0, 5, 10, 0, 9, 25 },
    { 255, 100, 0, 5, 10, 0, 9, 26 },
    { 255, 100, 0, 5, 10, 0, 9, 27 },
    { 255, 100, 0, 5, 10, 0, 9, 28 },
    { 255, 100, 0, 5, 10, 0, 9, 29 },
    { 255, 100, 0, 5, 10, 0, 9, 30 },
    { 255, 100, 0, 5, 10, 0, 9, 31 },
    { 255, 100, 0, 5, 10, 0, 9, 25 },
    { 255, 100, 0, 5, 10, 0, 9, 24 },
    { 255, 100, 0, 5, 10, 0, 9, 25 },
    { 255, 100, 0, 5, 10, 0, 9, 25 },
    { 255, 100, 0, 5, 10, 0, 9, 25 },
    { 255, 100, 0, 5, 10, 0, 9, 25 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
};
static const SflCardRange sSflCardRangesJourney[8] = // 0068d8f0
{
    { 1, 25, 7 },
    { 23, 32, 129 },
    { 30, 42, 119 },
    { 40, 55, 65 },
    { 48, 70, 4 },
    { 0, 0, 0 },
    { 0, 0, 0 },
    { 0, 0, 0 },
};
static const SflCardRange sSflCardRangesAnswer[8] = // 0068d910
{
    { 1, 25, 146 },
    { 23, 32, 129 },
    { 30, 42, 119 },
    { 40, 55, 65 },
    { 48, 70, 4 },
    { 0, 0, 0 },
    { 0, 0, 0 },
    { 0, 0, 0 },
};
static const SflRewardRow sSflRewardRows[50] = // 0068d930
{
    { 2, 3, { { 1, 100 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } }, { { 0, 60 }, { 1, 40 }, { 0, 0 } } },
    { 2, 3, { { 1, 100 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } }, { { 0, 60 }, { 1, 40 }, { 0, 0 } } },
    { 3, 4, { { 1, 100 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } }, { { 0, 50 }, { 1, 50 }, { 0, 0 } } },
    { 3, 4, { { 1, 100 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } }, { { 0, 50 }, { 1, 50 }, { 0, 0 } } },
    { 2, 4, { { 1, 100 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } }, { { 0, 50 }, { 1, 50 }, { 0, 0 } } },
    { 2, 4, { { 1, 100 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } }, { { 0, 50 }, { 1, 50 }, { 0, 0 } } },
    { 3, 4, { { 1, 100 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } }, { { 0, 50 }, { 1, 50 }, { 0, 0 } } },
    { 3, 4, { { 1, 100 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } }, { { 0, 50 }, { 1, 50 }, { 0, 0 } } },
    { 3, 4, { { 1, 50 }, { 3, 50 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } }, { { 0, 40 }, { 1, 60 }, { 0, 0 } } },
    { 3, 4, { { 1, 50 }, { 3, 50 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } }, { { 0, 40 }, { 1, 60 }, { 0, 0 } } },
    { 3, 4, { { 1, 50 }, { 3, 50 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } }, { { 0, 40 }, { 1, 60 }, { 0, 0 } } },
    { 3, 4, { { 1, 50 }, { 3, 50 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } }, { { 0, 40 }, { 1, 60 }, { 0, 0 } } },
    { 3, 4, { { 1, 50 }, { 3, 50 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } }, { { 0, 40 }, { 1, 30 }, { 2, 30 } } },
    { 3, 4, { { 1, 50 }, { 3, 50 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } }, { { 0, 40 }, { 1, 30 }, { 2, 30 } } },
    { 3, 4, { { 1, 50 }, { 3, 50 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } }, { { 0, 40 }, { 1, 30 }, { 2, 30 } } },
    { 3, 4, { { 1, 50 }, { 3, 50 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } }, { { 0, 40 }, { 1, 30 }, { 2, 30 } } },
    { 3, 5, { { 1, 50 }, { 4, 50 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } }, { { 0, 40 }, { 1, 30 }, { 2, 30 } } },
    { 3, 5, { { 1, 50 }, { 4, 50 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } }, { { 0, 40 }, { 1, 30 }, { 2, 30 } } },
    { 3, 5, { { 1, 50 }, { 4, 50 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } }, { { 0, 40 }, { 1, 30 }, { 2, 30 } } },
    { 3, 5, { { 1, 50 }, { 4, 50 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } }, { { 0, 40 }, { 1, 30 }, { 2, 30 } } },
    { 3, 5, { { 1, 50 }, { 6, 50 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } }, { { 0, 40 }, { 1, 30 }, { 2, 30 } } },
    { 3, 5, { { 1, 50 }, { 6, 50 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } }, { { 0, 40 }, { 1, 30 }, { 2, 30 } } },
    { 3, 5, { { 1, 50 }, { 6, 50 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } }, { { 0, 40 }, { 1, 30 }, { 2, 30 } } },
    { 3, 5, { { 1, 50 }, { 6, 50 }, { 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 } }, { { 0, 40 }, { 1, 30 }, { 2, 30 } } },
    { 4, 5, { { 1, 40 }, { 4, 30 }, { 6, 30 }, { 0, 0 }, { 0, 0 }, { 0, 0 } }, { { 0, 40 }, { 1, 30 }, { 2, 30 } } },
    { 4, 5, { { 1, 40 }, { 4, 30 }, { 6, 30 }, { 0, 0 }, { 0, 0 }, { 0, 0 } }, { { 0, 40 }, { 1, 30 }, { 2, 30 } } },
    { 4, 5, { { 1, 40 }, { 4, 30 }, { 6, 30 }, { 0, 0 }, { 0, 0 }, { 0, 0 } }, { { 0, 40 }, { 1, 30 }, { 2, 30 } } },
    { 4, 5, { { 1, 40 }, { 4, 30 }, { 6, 30 }, { 0, 0 }, { 0, 0 }, { 0, 0 } }, { { 0, 40 }, { 1, 30 }, { 2, 30 } } },
    { 4, 5, { { 1, 40 }, { 4, 30 }, { 8, 30 }, { 0, 0 }, { 0, 0 }, { 0, 0 } }, { { 0, 40 }, { 1, 30 }, { 2, 30 } } },
    { 4, 5, { { 1, 40 }, { 4, 30 }, { 8, 30 }, { 0, 0 }, { 0, 0 }, { 0, 0 } }, { { 0, 40 }, { 1, 30 }, { 2, 30 } } },
    { 4, 5, { { 1, 40 }, { 4, 30 }, { 8, 30 }, { 0, 0 }, { 0, 0 }, { 0, 0 } }, { { 0, 40 }, { 1, 30 }, { 2, 30 } } },
    { 4, 5, { { 1, 40 }, { 4, 30 }, { 8, 30 }, { 0, 0 }, { 0, 0 }, { 0, 0 } }, { { 0, 40 }, { 1, 30 }, { 2, 30 } } },
    { 4, 5, { { 1, 25 }, { 4, 25 }, { 8, 25 }, { 0, 25 }, { 0, 0 }, { 0, 0 } }, { { 0, 40 }, { 1, 30 }, { 2, 30 } } },
    { 4, 5, { { 1, 25 }, { 4, 25 }, { 8, 25 }, { 0, 25 }, { 0, 0 }, { 0, 0 } }, { { 0, 40 }, { 1, 30 }, { 2, 30 } } },
    { 4, 5, { { 1, 25 }, { 4, 25 }, { 8, 25 }, { 0, 25 }, { 0, 0 }, { 0, 0 } }, { { 0, 40 }, { 1, 30 }, { 2, 30 } } },
    { 4, 5, { { 1, 25 }, { 4, 25 }, { 8, 25 }, { 0, 25 }, { 0, 0 }, { 0, 0 } }, { { 0, 40 }, { 1, 30 }, { 2, 30 } } },
    { 4, 5, { { 1, 10 }, { 4, 20 }, { 8, 30 }, { 0, 40 }, { 0, 0 }, { 0, 0 } }, { { 0, 40 }, { 1, 30 }, { 2, 30 } } },
    { 4, 5, { { 1, 10 }, { 4, 20 }, { 8, 30 }, { 0, 40 }, { 0, 0 }, { 0, 0 } }, { { 0, 40 }, { 1, 30 }, { 2, 30 } } },
    { 4, 5, { { 1, 10 }, { 4, 20 }, { 8, 20 }, { 0, 40 }, { 0, 0 }, { 0, 0 } }, { { 0, 40 }, { 1, 30 }, { 2, 30 } } },
    { 4, 5, { { 1, 10 }, { 4, 20 }, { 8, 30 }, { 0, 40 }, { 0, 0 }, { 0, 0 } }, { { 0, 40 }, { 1, 30 }, { 2, 30 } } },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
};
static const SflBlankRanges sSflBlankRangesAnswer[32] = // 0068de20
{
    { { { 1, 1 }, { 1, 1 }, { 1, 1 }, { 1, 1 } } },
    { { { 1, 1 }, { 1, 1 }, { 1, 1 }, { 1, 1 } } },
    { { { 1, 2 }, { 1, 2 }, { 1, 2 }, { 1, 2 } } },
    { { { 1, 3 }, { 1, 3 }, { 1, 3 }, { 1, 3 } } },
    { { { 1, 4 }, { 1, 4 }, { 1, 4 }, { 1, 4 } } },
    { { { 2, 5 }, { 2, 5 }, { 2, 5 }, { 2, 5 } } },
    { { { 3, 6 }, { 3, 6 }, { 3, 6 }, { 3, 6 } } },
    { { { 4, 7 }, { 4, 7 }, { 4, 7 }, { 4, 7 } } },
    { { { 5, 8 }, { 5, 8 }, { 5, 8 }, { 5, 8 } } },
    { { { 6, 9 }, { 6, 9 }, { 6, 9 }, { 6, 9 } } },
    { { { 7, 10 }, { 7, 10 }, { 7, 10 }, { 7, 10 } } },
    { { { 1, 2 }, { 3, 5 }, { 3, 4 }, { 3, 4 } } },
    { { { 3, 4 }, { 4, 6 }, { 4, 5 }, { 4, 5 } } },
    { { { 5, 6 }, { 6, 8 }, { 6, 7 }, { 6, 7 } } },
    { { { 7, 8 }, { 8, 9 }, { 8, 9 }, { 8, 9 } } },
    { { { 8, 9 }, { 9, 10 }, { 9, 10 }, { 9, 10 } } },
    { { { 10, 10 }, { 10, 10 }, { 10, 10 }, { 10, 10 } } },
    { { { 3, 6 }, { 4, 7 }, { 3, 6 }, { 4, 7 } } },
    { { { 4, 7 }, { 4, 7 }, { 4, 7 }, { 4, 7 } } },
    { { { 4, 7 }, { 4, 7 }, { 4, 7 }, { 4, 7 } } },
    { { { 4, 7 }, { 5, 8 }, { 4, 7 }, { 5, 8 } } },
    { { { 5, 8 }, { 5, 8 }, { 5, 8 }, { 5, 8 } } },
    { { { 5, 8 }, { 5, 8 }, { 5, 8 }, { 5, 8 } } },
    { { { 5, 8 }, { 6, 9 }, { 5, 8 }, { 6, 9 } } },
    { { { 9, 10 }, { 9, 10 }, { 9, 10 }, { 9, 10 } } },
    { { { 7, 9 }, { 7, 9 }, { 7, 9 }, { 7, 9 } } },
    { { { 2, 2 }, { 2, 3 }, { 2, 3 }, { 2, 3 } } },
    { { { 2, 3 }, { 2, 4 }, { 2, 4 }, { 2, 4 } } },
    { { { 3, 4 }, { 3, 4 }, { 3, 4 }, { 3, 4 } } },
    { { { 4, 5 }, { 4, 5 }, { 4, 5 }, { 4, 5 } } },
    { { { 5, 6 }, { 5, 6 }, { 5, 6 }, { 5, 6 } } },
    { { { 6, 7 }, { 6, 7 }, { 6, 7 }, { 6, 7 } } },
};
static const SflSpanWeights sSflSpanWeights[4] = // 0068df20
{
    { 50, 50, -1, -1 },
    { 30, 30, 40, -1 },
    { 15, 20, 30, 35 },
    { 0, 0, 0, 0 },
};
static const SflActionRow sSflActionRows[4] = // 0068df30
{
    { 1, 5, 9, 13, 17, 21, 25, 29, 33, 37 },
    { 2, 6, 10, 14, 18, 22, 26, 30, 34, 38 },
    { 3, 7, 11, 15, 19, 23, 27, 31, 35, 39 },
    { 0, 4, 8, 12, 16, 20, 24, 28, 32, 36 },
};
static const SflShuffleRates sSflShuffleRates[32] = // 0068df60
{
    { 40, 40, 20, { 0, 0, 0 } },
    { 100, 0, 0, { 0, 0, 0 } },
    { 0, 100, 0, { 0, 0, 0 } },
    { 80, 10, 0, { 0, 0, 0 } },
    { 70, 30, 0, { 0, 0, 0 } },
    { 30, 70, 0, { 0, 0, 0 } },
    { 80, 0, 20, { 0, 0, 0 } },
    { 0, 50, 50, { 0, 0, 0 } },
    { 60, 0, 40, { 0, 0, 0 } },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
    { 0 },
};
static const SflShuffleSpeed sSflShuffleSpeeds[37] = // 0068e020
{
    { 20, 9, 5 },
    { 10, 3, 6 },
    { 20, 3, 6 },
    { 20, 12, 6 },
    { 20, 12, 6 },
    { 20, 12, 6 },
    { 20, 12, 6 },
    { 20, 12, 6 },
    { 20, 12, 6 },
    { 20, 12, 6 },
    { 0, 0, 0 },
    { 0, 0, 0 },
    { 0, 0, 0 },
    { 0, 0, 0 },
    { 0, 0, 0 },
    { 0, 0, 0 },
    { 0, 0, 0 },
    { 0, 0, 0 },
    { 0, 0, 0 },
    { 0, 0, 0 },
    { 0, 0, 0 },
    { 0, 0, 0 },
    { 0, 0, 0 },
    { 0, 0, 0 },
    { 0, 0, 0 },
    { 0, 0, 0 },
    { 0, 0, 0 },
    { 0, 0, 0 },
    { 0, 0, 0 },
    { 0, 0, 0 },
    { 0, 0, 0 },
    { 0, 0, 0 },
    { 115, 102, 108 },
    { 95, 100, 97 },
    { 116, 97, 46 },
    { 99, 0, 0 },
    { 0, 0, 0 },
};
static const SflBlankRanges sSflBlankRangesJourney[32] = // 0068dd20
{
    { { { 1, 1 }, { 1, 1 }, { 1, 1 }, { 1, 1 } } },
    { { { 1, 1 }, { 1, 1 }, { 1, 1 }, { 1, 1 } } },
    { { { 1, 2 }, { 1, 2 }, { 1, 2 }, { 1, 2 } } },
    { { { 1, 3 }, { 1, 3 }, { 1, 3 }, { 1, 3 } } },
    { { { 1, 4 }, { 1, 4 }, { 1, 4 }, { 1, 4 } } },
    { { { 2, 5 }, { 2, 5 }, { 2, 5 }, { 2, 5 } } },
    { { { 3, 6 }, { 3, 6 }, { 3, 6 }, { 3, 6 } } },
    { { { 4, 7 }, { 4, 7 }, { 4, 7 }, { 4, 7 } } },
    { { { 5, 8 }, { 5, 8 }, { 5, 8 }, { 5, 8 } } },
    { { { 6, 9 }, { 6, 9 }, { 6, 9 }, { 6, 9 } } },
    { { { 7, 10 }, { 7, 10 }, { 7, 10 }, { 7, 10 } } },
    { { { 1, 2 }, { 3, 5 }, { 3, 4 }, { 3, 4 } } },
    { { { 3, 4 }, { 4, 6 }, { 4, 5 }, { 4, 5 } } },
    { { { 5, 6 }, { 6, 8 }, { 6, 7 }, { 6, 7 } } },
    { { { 7, 8 }, { 8, 9 }, { 8, 9 }, { 8, 9 } } },
    { { { 8, 9 }, { 9, 10 }, { 9, 10 }, { 9, 10 } } },
    { { { 10, 10 }, { 10, 10 }, { 10, 10 }, { 10, 10 } } },
    { { { 3, 6 }, { 4, 7 }, { 3, 6 }, { 4, 7 } } },
    { { { 4, 7 }, { 4, 7 }, { 4, 7 }, { 4, 7 } } },
    { { { 4, 7 }, { 4, 7 }, { 4, 7 }, { 4, 7 } } },
    { { { 4, 7 }, { 5, 8 }, { 4, 7 }, { 5, 8 } } },
    { { { 5, 8 }, { 5, 8 }, { 5, 8 }, { 5, 8 } } },
    { { { 5, 8 }, { 5, 8 }, { 5, 8 }, { 5, 8 } } },
    { { { 5, 8 }, { 6, 9 }, { 5, 8 }, { 6, 9 } } },
    { { { 6, 9 }, { 6, 9 }, { 6, 9 }, { 6, 9 } } },
    { { { 6, 9 }, { 6, 9 }, { 6, 9 }, { 6, 9 } } },
    { { { 1, 4 }, { 1, 4 }, { 1, 4 }, { 1, 4 } } },
    { { { 1, 4 }, { 1, 4 }, { 1, 4 }, { 1, 4 } } },
    { { { 1, 4 }, { 1, 4 }, { 1, 4 }, { 1, 4 } } },
    { { { 1, 4 }, { 1, 4 }, { 1, 4 }, { 1, 4 } } },
    { { { 1, 4 }, { 1, 4 }, { 1, 4 }, { 1, 4 } } },
    { { { 1, 4 }, { 1, 4 }, { 1, 4 }, { 1, 4 } } },
};
extern void pscModelInitQuadVertices(u8* dst);

/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */










// FUN_00209d40
s32 sflDataDecodeCoinOptionKind(const s16* value)
{
    switch (*value) {
    case 0:
        return 0;
    case 1:
        return 1;
    case -1:
        return 2;
    default:
        K_ASSERT(0, 0x8c);
        return -1;
    }
}

// Provisional name: only a table accessor: the name echoes the tree's own table name sSflCardRankRows, what the rows mean is not read
// FUN_00209dc0
const SflCardRank* sflDataGetCardRankRows(void)
{
    return sSflCardRankRows;
}

// Provisional name: only a table accessor: the name echoes the tree's own table name sSflCardRangesAnswer/Journey, what the rows mean is not read
// FUN_00209dd0
const SflCardRange* sflDataGetCardRanges(void)
{
    return datGetScenarioMode() ? sSflCardRangesAnswer : sSflCardRangesJourney;
}

// Provisional name: only a table accessor: the name echoes the tree's own table name sSflRewardRows, what the rows mean is not read
// FUN_00209e10
const SflRewardRow* sflDataGetRewardRows(void)
{
    return sSflRewardRows;
}

// Provisional name: only a table accessor: the name echoes the tree's own table name sSflBlankRangesAnswer/Journey, what the rows mean is not read
// FUN_00209e20
const SflBlankRanges* sflDataGetBlankRanges(void)
{
    return datGetScenarioMode() ? sSflBlankRangesAnswer : sSflBlankRangesJourney;
}

// Provisional name: only a table accessor: the name echoes the tree's own table name sSflSpanWeights, what the rows mean is not read
// FUN_00209e60
const SflSpanWeights* sflDataGetSpanWeights(void)
{
    return sSflSpanWeights;
}

// Provisional name: only a table accessor: the name echoes the tree's own table name sSflActionRows, what the rows mean is not read
// FUN_00209e70
const SflActionRow* sflDataGetActionRows(void)
{
    return sSflActionRows;
}

// Provisional name: only a table accessor: the name echoes the tree's own table name sSflShuffleRates, what the rows mean is not read
// FUN_00209e80
const SflShuffleRates* sflDataGetShuffleRates(void)
{
    return sSflShuffleRates;
}

// Provisional name: only a table accessor: the name echoes the tree's own table name sSflShuffleSpeeds, what the rows mean is not read
// FUN_00209e90
const SflShuffleSpeed* sflDataGetShuffleSpeeds(void)
{
    return sSflShuffleSpeeds;
}

// FUN_00209ea0
void sflDataInitPanel(PscModel* panel)
{
    panel->flags = 0;
    panel->frame = NULL;
    panel->position.x = 0.0f;
    panel->position.y = 0.0f;
    panel->position.z = 0.0f;
    panel->rotationW = 1.0f;
    panel->rotation.x = 0.0f;
    panel->rotation.y = 0.0f;
    panel->rotation.z = 0.0f;
    panel->axisScale.x = 1.0f;
    panel->axisScale.y = 1.0f;
    panel->axisScale.z = 1.0f;
    panel->elapsed = 0.0f;
    panel->color.c[0] = 0xff;
    panel->color.c[1] = 0xff;
    panel->color.c[2] = 0xff;
    panel->color.c[3] = 0xff;
    panel->tileMesh = NULL;
}

// FUN_00209F00
void sflDataSetupLayoutPanel(void* work)
{
    /* Float fields are cleared with integer word stores, as in retail. */
    u8* panel = (u8*)work;

    PscVec firstUpperRight;
    PscVec firstUpperLeft;
    PscVec firstLowerLeft;
    PscVec firstLowerRight;
    PscVec secondUpperRight;
    PscVec secondUpperLeft;
    PscVec secondLowerLeft;
    PscVec secondLowerRight;
    PscVec thirdUpperRight;
    PscVec thirdUpperLeft;
    PscVec thirdLowerLeft;
    PscVec thirdLowerRight;
    PscVec fourthUpperRight;
    PscVec fourthUpperLeft;
    PscVec fourthLowerLeft;
    PscVec fourthLowerRight;
    PscVec fifthUpperRight;
    PscVec fifthUpperLeft;
    PscVec fifthLowerLeft;
    PscVec fifthLowerRight;
    PscVec sixthUpperRight;
    PscVec sixthUpperLeft;
    PscVec sixthLowerLeft;
    PscVec sixthLowerRight;
    PscVec seventhUpperRight;
    PscVec seventhUpperLeft;
    PscVec seventhLowerLeft;
    PscVec seventhLowerRight;
    PscVec shadowUpperRight;
    PscVec shadowUpperLeft;
    PscVec shadowLowerLeft;
    PscVec shadowLowerRight;
    PscVec eighthUpperRight;
    PscVec eighthUpperLeft;
    PscVec eighthLowerLeft;
    PscVec eighthLowerRight;
    f32 halfWidth;
    f32 halfHeight;
    f32 upperEdge;
    f32 lowerEdge;

    sflDataInitPanel((PscModel*)panel);
    ((PscModel *)panel)->mode = 0;
    pscModelInitQuadVertices(panel + 0xe0);
    ((PscModel *)panel)->u.m01.arcanaGroup = 0;
    firstUpperRight.x = halfWidth = 2.3203125f;
    firstUpperRight.y = halfHeight = 3.1499999f;
    firstUpperRight.z = 0.0f;
    ((PscModel *)panel)->u.m01.b0[0].dir = firstUpperRight;
    firstUpperLeft.x = -halfWidth;
    firstUpperLeft.y = halfHeight;
    firstUpperLeft.z = 0.0f;
    ((PscModel *)panel)->u.m01.b0[1].dir = firstUpperLeft;
    firstLowerLeft.x = -halfWidth;
    firstLowerLeft.y = -halfHeight;
    firstLowerLeft.z = 0.0f;
    ((PscModel *)panel)->u.m01.b0[2].dir = firstLowerLeft;
    firstLowerRight.x = halfWidth;
    firstLowerRight.y = -halfHeight;
    firstLowerRight.z = 0.0f;
    ((PscModel *)panel)->u.m01.b0[3].dir = firstLowerRight;
    ((PscModel *)panel)->u.m01.b0[0].c[0] = 255;
    ((PscModel *)panel)->u.m01.b0[0].c[1] = 255;
    ((PscModel *)panel)->u.m01.b0[0].c[2] = 255;
    ((PscModel *)panel)->u.m01.b0[0].c[3] = 255;
    ((PscModel *)panel)->u.m01.b0[1].c[0] = 255;
    ((PscModel *)panel)->u.m01.b0[1].c[1] = 255;
    ((PscModel *)panel)->u.m01.b0[1].c[2] = 255;
    ((PscModel *)panel)->u.m01.b0[1].c[3] = 255;
    ((PscModel *)panel)->u.m01.b0[2].c[0] = 255;
    ((PscModel *)panel)->u.m01.b0[2].c[1] = 255;
    ((PscModel *)panel)->u.m01.b0[2].c[2] = 255;
    ((PscModel *)panel)->u.m01.b0[2].c[3] = 255;
    ((PscModel *)panel)->u.m01.b0[3].c[0] = 255;
    ((PscModel *)panel)->u.m01.b0[3].c[1] = 255;
    ((PscModel *)panel)->u.m01.b0[3].c[2] = 255;
    ((PscModel *)panel)->u.m01.b0[3].c[3] = 255;
    ((PscModel *)panel)->u.m01.b0[0].f1c = 0.88671875f;
    ((PscModel *)panel)->u.m01.b0[1].f1c = 0.11328125f;
    ((PscModel *)panel)->u.m01.b0[2].f1c = 0.11328125f;
    ((PscModel *)panel)->u.m01.b0[3].f1c = 0.88671875f;
    ((PscModel *)panel)->u.m01.b0[0].f20 = 0.08984375f;
    ((PscModel *)panel)->u.m01.b0[1].f20 = 0.08984375f;
    ((PscModel *)panel)->u.m01.b0[2].f20 = 0.91015625f;
    ((PscModel *)panel)->u.m01.b0[3].f20 = 0.91015625f;
    secondUpperRight.x = 3.0f;
    secondUpperRight.y = upperEdge = 3.84f;
    secondUpperRight.z = 0.0f;
    ((PscModel *)panel)->u.m01.b1[0].dir = secondUpperRight;
    secondUpperLeft.x = -3.0f;
    secondUpperLeft.y = upperEdge;
    secondUpperLeft.z = 0.0f;
    ((PscModel *)panel)->u.m01.b1[1].dir = secondUpperLeft;
    secondLowerLeft.x = -3.0f;
    secondLowerLeft.y = lowerEdge = (-3.84f);
    secondLowerLeft.z = 0.0f;
    ((PscModel *)panel)->u.m01.b1[2].dir = secondLowerLeft;
    secondLowerRight.x = 3.0f;
    secondLowerRight.y = lowerEdge;
    secondLowerRight.z = 0.0f;
    ((PscModel *)panel)->u.m01.b1[3].dir = secondLowerRight;
    ((PscModel *)panel)->u.m01.b1[0].c[0] = 255;
    ((PscModel *)panel)->u.m01.b1[0].c[1] = 255;
    ((PscModel *)panel)->u.m01.b1[0].c[2] = 255;
    ((PscModel *)panel)->u.m01.b1[0].c[3] = 255;
    ((PscModel *)panel)->u.m01.b1[1].c[0] = 255;
    ((PscModel *)panel)->u.m01.b1[1].c[1] = 255;
    ((PscModel *)panel)->u.m01.b1[1].c[2] = 255;
    ((PscModel *)panel)->u.m01.b1[1].c[3] = 255;
    ((PscModel *)panel)->u.m01.b1[2].c[0] = 255;
    ((PscModel *)panel)->u.m01.b1[2].c[1] = 255;
    ((PscModel *)panel)->u.m01.b1[2].c[2] = 255;
    ((PscModel *)panel)->u.m01.b1[2].c[3] = 255;
    ((PscModel *)panel)->u.m01.b1[3].c[0] = 255;
    ((PscModel *)panel)->u.m01.b1[3].c[1] = 255;
    ((PscModel *)panel)->u.m01.b1[3].c[2] = 255;
    ((PscModel *)panel)->u.m01.b1[3].c[3] = 255;
    ((PscModel *)panel)->u.m01.b1[0].f1c = 1.0f;
    ((PscModel *)panel)->u.m01.b1[1].f1c = 0.0f;
    ((PscModel *)panel)->u.m01.b1[2].f1c = 0.0f;
    ((PscModel *)panel)->u.m01.b1[3].f1c = 1.0f;
    ((PscModel *)panel)->u.m01.b1[0].f20 = 0.0f;
    ((PscModel *)panel)->u.m01.b1[1].f20 = 0.0f;
    ((PscModel *)panel)->u.m01.b1[2].f20 = 1.0f;
    ((PscModel *)panel)->u.m01.b1[3].f20 = 1.0f;
    thirdUpperRight.x = halfWidth;
    thirdUpperRight.y = halfHeight;
    thirdUpperRight.z = 0.0f;
    ((PscModel *)panel)->u.m01.b2[0].dir = thirdUpperRight;
    thirdUpperLeft.x = -halfWidth;
    thirdUpperLeft.y = halfHeight;
    thirdUpperLeft.z = 0.0f;
    ((PscModel *)panel)->u.m01.b2[1].dir = thirdUpperLeft;
    thirdLowerLeft.x = -halfWidth;
    thirdLowerLeft.y = -halfHeight;
    thirdLowerLeft.z = 0.0f;
    ((PscModel *)panel)->u.m01.b2[2].dir = thirdLowerLeft;
    thirdLowerRight.x = halfWidth;
    thirdLowerRight.y = -halfHeight;
    thirdLowerRight.z = 0.0f;
    ((PscModel *)panel)->u.m01.b2[3].dir = thirdLowerRight;
    ((PscModel *)panel)->u.m01.b2[0].c[0] = 255;
    ((PscModel *)panel)->u.m01.b2[0].c[1] = 255;
    ((PscModel *)panel)->u.m01.b2[0].c[2] = 255;
    ((PscModel *)panel)->u.m01.b2[0].c[3] = 127;
    ((PscModel *)panel)->u.m01.b2[1].c[0] = 255;
    ((PscModel *)panel)->u.m01.b2[1].c[1] = 255;
    ((PscModel *)panel)->u.m01.b2[1].c[2] = 255;
    ((PscModel *)panel)->u.m01.b2[1].c[3] = 127;
    ((PscModel *)panel)->u.m01.b2[2].c[0] = 255;
    ((PscModel *)panel)->u.m01.b2[2].c[1] = 255;
    ((PscModel *)panel)->u.m01.b2[2].c[2] = 255;
    ((PscModel *)panel)->u.m01.b2[2].c[3] = 127;
    ((PscModel *)panel)->u.m01.b2[3].c[0] = 255;
    ((PscModel *)panel)->u.m01.b2[3].c[1] = 255;
    ((PscModel *)panel)->u.m01.b2[3].c[2] = 255;
    ((PscModel *)panel)->u.m01.b2[3].c[3] = 127;
    ((PscModel *)panel)->u.m01.b2[0].f1c = 1.0f;
    ((PscModel *)panel)->u.m01.b2[1].f1c = 0.0f;
    ((PscModel *)panel)->u.m01.b2[2].f1c = 0.0f;
    ((PscModel *)panel)->u.m01.b2[3].f1c = 1.0f;
    ((PscModel *)panel)->u.m01.b2[0].f20 = 0.0f;
    ((PscModel *)panel)->u.m01.b2[1].f20 = 0.0f;
    ((PscModel *)panel)->u.m01.b2[2].f20 = 1.0f;
    ((PscModel *)panel)->u.m01.b2[3].f20 = 1.0f;
    fourthUpperRight.x = halfWidth;
    fourthUpperRight.y = halfHeight;
    fourthUpperRight.z = 0.0f;
    ((PscModel *)panel)->u.m01.b3[0].dir = fourthUpperRight;
    fourthUpperLeft.x = -halfWidth;
    fourthUpperLeft.y = halfHeight;
    fourthUpperLeft.z = 0.0f;
    ((PscModel *)panel)->u.m01.b3[1].dir = fourthUpperLeft;
    fourthLowerLeft.x = -halfWidth;
    fourthLowerLeft.y = -halfHeight;
    fourthLowerLeft.z = 0.0f;
    ((PscModel *)panel)->u.m01.b3[2].dir = fourthLowerLeft;
    fourthLowerRight.x = halfWidth;
    fourthLowerRight.y = -halfHeight;
    fourthLowerRight.z = 0.0f;
    ((PscModel *)panel)->u.m01.b3[3].dir = fourthLowerRight;
    ((PscModel *)panel)->u.m01.b3[0].c[0] = 255;
    ((PscModel *)panel)->u.m01.b3[0].c[1] = 255;
    ((PscModel *)panel)->u.m01.b3[0].c[2] = 255;
    ((PscModel *)panel)->u.m01.b3[0].c[3] = 127;
    ((PscModel *)panel)->u.m01.b3[1].c[0] = 255;
    ((PscModel *)panel)->u.m01.b3[1].c[1] = 255;
    ((PscModel *)panel)->u.m01.b3[1].c[2] = 255;
    ((PscModel *)panel)->u.m01.b3[1].c[3] = 127;
    ((PscModel *)panel)->u.m01.b3[2].c[0] = 255;
    ((PscModel *)panel)->u.m01.b3[2].c[1] = 255;
    ((PscModel *)panel)->u.m01.b3[2].c[2] = 255;
    ((PscModel *)panel)->u.m01.b3[2].c[3] = 127;
    ((PscModel *)panel)->u.m01.b3[3].c[0] = 255;
    ((PscModel *)panel)->u.m01.b3[3].c[1] = 255;
    ((PscModel *)panel)->u.m01.b3[3].c[2] = 255;
    ((PscModel *)panel)->u.m01.b3[3].c[3] = 127;
    ((PscModel *)panel)->u.m01.b3[0].f1c = 1.0f;
    ((PscModel *)panel)->u.m01.b3[1].f1c = 0.0f;
    ((PscModel *)panel)->u.m01.b3[2].f1c = 0.0f;
    ((PscModel *)panel)->u.m01.b3[3].f1c = 1.0f;
    ((PscModel *)panel)->u.m01.b3[0].f20 = 0.0f;
    ((PscModel *)panel)->u.m01.b3[1].f20 = 0.0f;
    ((PscModel *)panel)->u.m01.b3[2].f20 = 1.0f;
    ((PscModel *)panel)->u.m01.b3[3].f20 = 1.0f;
    fifthUpperRight.x = 3.0f;
    fifthUpperRight.y = upperEdge;
    fifthUpperRight.z = 0.0f;
    ((PscModel *)panel)->u.m01.b4[0].dir = fifthUpperRight;
    fifthUpperLeft.x = -3.0f;
    fifthUpperLeft.y = upperEdge;
    fifthUpperLeft.z = 0.0f;
    ((PscModel *)panel)->u.m01.b4[1].dir = fifthUpperLeft;
    fifthLowerLeft.x = -3.0f;
    fifthLowerLeft.y = lowerEdge;
    fifthLowerLeft.z = 0.0f;
    ((PscModel *)panel)->u.m01.b4[2].dir = fifthLowerLeft;
    fifthLowerRight.x = 3.0f;
    fifthLowerRight.y = lowerEdge;
    fifthLowerRight.z = 0.0f;
    ((PscModel *)panel)->u.m01.b4[3].dir = fifthLowerRight;
    ((PscModel *)panel)->u.m01.b4[0].c[0] = 255;
    ((PscModel *)panel)->u.m01.b4[0].c[1] = 255;
    ((PscModel *)panel)->u.m01.b4[0].c[2] = 255;
    ((PscModel *)panel)->u.m01.b4[0].c[3] = 153;
    ((PscModel *)panel)->u.m01.b4[1].c[0] = 255;
    ((PscModel *)panel)->u.m01.b4[1].c[1] = 255;
    ((PscModel *)panel)->u.m01.b4[1].c[2] = 255;
    ((PscModel *)panel)->u.m01.b4[1].c[3] = 153;
    ((PscModel *)panel)->u.m01.b4[2].c[0] = 255;
    ((PscModel *)panel)->u.m01.b4[2].c[1] = 255;
    ((PscModel *)panel)->u.m01.b4[2].c[2] = 255;
    ((PscModel *)panel)->u.m01.b4[2].c[3] = 153;
    ((PscModel *)panel)->u.m01.b4[3].c[0] = 255;
    ((PscModel *)panel)->u.m01.b4[3].c[1] = 255;
    ((PscModel *)panel)->u.m01.b4[3].c[2] = 255;
    ((PscModel *)panel)->u.m01.b4[3].c[3] = 153;
    ((PscModel *)panel)->u.m01.b4[0].f1c = 1.0f;
    ((PscModel *)panel)->u.m01.b4[1].f1c = 0.0f;
    ((PscModel *)panel)->u.m01.b4[2].f1c = 0.0f;
    ((PscModel *)panel)->u.m01.b4[3].f1c = 1.0f;
    ((PscModel *)panel)->u.m01.b4[0].f20 = 0.0f;
    ((PscModel *)panel)->u.m01.b4[1].f20 = 0.0f;
    ((PscModel *)panel)->u.m01.b4[2].f20 = 1.0f;
    ((PscModel *)panel)->u.m01.b4[3].f20 = 1.0f;
    sixthUpperRight.x = halfWidth;
    sixthUpperRight.y = halfHeight;
    sixthUpperRight.z = 0.0f;
    ((PscModel *)panel)->u.m01.b5[0].dir = sixthUpperRight;
    sixthUpperLeft.x = -halfWidth;
    sixthUpperLeft.y = halfHeight;
    sixthUpperLeft.z = 0.0f;
    ((PscModel *)panel)->u.m01.b5[1].dir = sixthUpperLeft;
    sixthLowerLeft.x = -halfWidth;
    sixthLowerLeft.y = -halfHeight;
    sixthLowerLeft.z = 0.0f;
    ((PscModel *)panel)->u.m01.b5[2].dir = sixthLowerLeft;
    sixthLowerRight.x = halfWidth;
    sixthLowerRight.y = -halfHeight;
    sixthLowerRight.z = 0.0f;
    ((PscModel *)panel)->u.m01.b5[3].dir = sixthLowerRight;
    ((PscModel *)panel)->u.m01.b5[0].c[0] = 255;
    ((PscModel *)panel)->u.m01.b5[0].c[1] = 255;
    ((PscModel *)panel)->u.m01.b5[0].c[2] = 255;
    ((PscModel *)panel)->u.m01.b5[0].c[3] = 255;
    ((PscModel *)panel)->u.m01.b5[1].c[0] = 255;
    ((PscModel *)panel)->u.m01.b5[1].c[1] = 255;
    ((PscModel *)panel)->u.m01.b5[1].c[2] = 255;
    ((PscModel *)panel)->u.m01.b5[1].c[3] = 255;
    ((PscModel *)panel)->u.m01.b5[2].c[0] = 255;
    ((PscModel *)panel)->u.m01.b5[2].c[1] = 255;
    ((PscModel *)panel)->u.m01.b5[2].c[2] = 255;
    ((PscModel *)panel)->u.m01.b5[2].c[3] = 255;
    ((PscModel *)panel)->u.m01.b5[3].c[0] = 255;
    ((PscModel *)panel)->u.m01.b5[3].c[1] = 255;
    ((PscModel *)panel)->u.m01.b5[3].c[2] = 255;
    ((PscModel *)panel)->u.m01.b5[3].c[3] = 255;
    ((PscModel *)panel)->u.m01.b5[0].f1c = 0.88671875f;
    ((PscModel *)panel)->u.m01.b5[1].f1c = 0.11328125f;
    ((PscModel *)panel)->u.m01.b5[2].f1c = 0.11328125f;
    ((PscModel *)panel)->u.m01.b5[3].f1c = 0.88671875f;
    ((PscModel *)panel)->u.m01.b5[0].f20 = 0.08984375f;
    ((PscModel *)panel)->u.m01.b5[1].f20 = 0.08984375f;
    ((PscModel *)panel)->u.m01.b5[2].f20 = 0.91015625f;
    ((PscModel *)panel)->u.m01.b5[3].f20 = 0.91015625f;
    seventhUpperRight.x = halfWidth;
    seventhUpperRight.y = halfHeight;
    seventhUpperRight.z = 0.0f;
    ((PscModel *)panel)->u.m01.b6[0].dir = seventhUpperRight;
    seventhUpperLeft.x = -halfWidth;
    seventhUpperLeft.y = halfHeight;
    seventhUpperLeft.z = 0.0f;
    ((PscModel *)panel)->u.m01.b6[1].dir = seventhUpperLeft;
    seventhLowerLeft.x = -halfWidth;
    seventhLowerLeft.y = -halfHeight;
    seventhLowerLeft.z = 0.0f;
    ((PscModel *)panel)->u.m01.b6[2].dir = seventhLowerLeft;
    seventhLowerRight.x = halfWidth;
    seventhLowerRight.y = -halfHeight;
    seventhLowerRight.z = 0.0f;
    ((PscModel *)panel)->u.m01.b6[3].dir = seventhLowerRight;
    ((PscModel *)panel)->u.m01.b6[0].c[0] = 255;
    ((PscModel *)panel)->u.m01.b6[0].c[1] = 255;
    ((PscModel *)panel)->u.m01.b6[0].c[2] = 255;
    ((PscModel *)panel)->u.m01.b6[0].c[3] = 255;
    ((PscModel *)panel)->u.m01.b6[1].c[0] = 255;
    ((PscModel *)panel)->u.m01.b6[1].c[1] = 255;
    ((PscModel *)panel)->u.m01.b6[1].c[2] = 255;
    ((PscModel *)panel)->u.m01.b6[1].c[3] = 255;
    ((PscModel *)panel)->u.m01.b6[2].c[0] = 255;
    ((PscModel *)panel)->u.m01.b6[2].c[1] = 255;
    ((PscModel *)panel)->u.m01.b6[2].c[2] = 255;
    ((PscModel *)panel)->u.m01.b6[2].c[3] = 255;
    ((PscModel *)panel)->u.m01.b6[3].c[0] = 255;
    ((PscModel *)panel)->u.m01.b6[3].c[1] = 255;
    ((PscModel *)panel)->u.m01.b6[3].c[2] = 255;
    ((PscModel *)panel)->u.m01.b6[3].c[3] = 255;
    ((PscModel *)panel)->u.m01.b6[0].f1c = 0.88671875f;
    ((PscModel *)panel)->u.m01.b6[1].f1c = 0.11328125f;
    ((PscModel *)panel)->u.m01.b6[2].f1c = 0.11328125f;
    ((PscModel *)panel)->u.m01.b6[3].f1c = 0.88671875f;
    ((PscModel *)panel)->u.m01.b6[0].f20 = 0.08984375f;
    ((PscModel *)panel)->u.m01.b6[1].f20 = 0.08984375f;
    ((PscModel *)panel)->u.m01.b6[2].f20 = 0.91015625f;
    ((PscModel *)panel)->u.m01.b6[3].f20 = 0.91015625f;
    shadowUpperRight.x = 3.0f;
    shadowUpperRight.y = upperEdge;
    shadowUpperRight.z = 0.0f;
    ((PscModel *)panel)->transitionQuad[0].dir = shadowUpperRight;
    shadowUpperLeft.x = -3.0f;
    shadowUpperLeft.y = upperEdge;
    shadowUpperLeft.z = 0.0f;
    ((PscModel *)panel)->transitionQuad[1].dir = shadowUpperLeft;
    shadowLowerLeft.x = -3.0f;
    shadowLowerLeft.y = lowerEdge;
    shadowLowerLeft.z = 0.0f;
    ((PscModel *)panel)->transitionQuad[2].dir = shadowLowerLeft;
    shadowLowerRight.x = 3.0f;
    shadowLowerRight.y = lowerEdge;
    shadowLowerRight.z = 0.0f;
    ((PscModel *)panel)->transitionQuad[3].dir = shadowLowerRight;
    ((PscModel *)panel)->transitionQuad[0].c[0] = 255;
    ((PscModel *)panel)->transitionQuad[0].c[1] = 255;
    ((PscModel *)panel)->transitionQuad[0].c[2] = 255;
    ((PscModel *)panel)->transitionQuad[0].c[3] = 64;
    ((PscModel *)panel)->transitionQuad[1].c[0] = 255;
    ((PscModel *)panel)->transitionQuad[1].c[1] = 255;
    ((PscModel *)panel)->transitionQuad[1].c[2] = 255;
    ((PscModel *)panel)->transitionQuad[1].c[3] = 64;
    ((PscModel *)panel)->transitionQuad[2].c[0] = 255;
    ((PscModel *)panel)->transitionQuad[2].c[1] = 255;
    ((PscModel *)panel)->transitionQuad[2].c[2] = 255;
    ((PscModel *)panel)->transitionQuad[2].c[3] = 64;
    ((PscModel *)panel)->transitionQuad[3].c[0] = 255;
    ((PscModel *)panel)->transitionQuad[3].c[1] = 255;
    ((PscModel *)panel)->transitionQuad[3].c[2] = 255;
    ((PscModel *)panel)->transitionQuad[3].c[3] = 64;
    ((PscModel *)panel)->transitionQuad[0].f1c = 1.0f;
    ((PscModel *)panel)->transitionQuad[1].f1c = 0.0f;
    ((PscModel *)panel)->transitionQuad[2].f1c = 0.0f;
    ((PscModel *)panel)->transitionQuad[3].f1c = 1.0f;
    ((PscModel *)panel)->transitionQuad[0].f20 = 0.0f;
    ((PscModel *)panel)->transitionQuad[1].f20 = 0.0f;
    ((PscModel *)panel)->transitionQuad[2].f20 = 1.0f;
    ((PscModel *)panel)->transitionQuad[3].f20 = 1.0f;
    eighthUpperRight.x = 3.0f;
    eighthUpperRight.y = upperEdge;
    eighthUpperRight.z = 0.0f;
    ((PscModel *)panel)->u.m01.b7[0].dir = eighthUpperRight;
    eighthUpperLeft.x = -3.0f;
    eighthUpperLeft.y = upperEdge;
    eighthUpperLeft.z = 0.0f;
    ((PscModel *)panel)->u.m01.b7[1].dir = eighthUpperLeft;
    eighthLowerLeft.x = -3.0f;
    eighthLowerLeft.y = lowerEdge;
    eighthLowerLeft.z = 0.0f;
    ((PscModel *)panel)->u.m01.b7[2].dir = eighthLowerLeft;
    eighthLowerRight.x = 3.0f;
    eighthLowerRight.y = lowerEdge;
    eighthLowerRight.z = 0.0f;
    ((PscModel *)panel)->u.m01.b7[3].dir = eighthLowerRight;
    ((PscModel *)panel)->u.m01.b7[0].c[0] = 255;
    ((PscModel *)panel)->u.m01.b7[0].c[1] = 255;
    ((PscModel *)panel)->u.m01.b7[0].c[2] = 255;
    ((PscModel *)panel)->u.m01.b7[0].c[3] = 255;
    ((PscModel *)panel)->u.m01.b7[1].c[0] = 255;
    ((PscModel *)panel)->u.m01.b7[1].c[1] = 255;
    ((PscModel *)panel)->u.m01.b7[1].c[2] = 255;
    ((PscModel *)panel)->u.m01.b7[1].c[3] = 255;
    ((PscModel *)panel)->u.m01.b7[2].c[0] = 255;
    ((PscModel *)panel)->u.m01.b7[2].c[1] = 255;
    ((PscModel *)panel)->u.m01.b7[2].c[2] = 255;
    ((PscModel *)panel)->u.m01.b7[2].c[3] = 255;
    ((PscModel *)panel)->u.m01.b7[3].c[0] = 255;
    ((PscModel *)panel)->u.m01.b7[3].c[1] = 255;
    ((PscModel *)panel)->u.m01.b7[3].c[2] = 255;
    ((PscModel *)panel)->u.m01.b7[3].c[3] = 255;
    ((PscModel *)panel)->u.m01.b7[0].f1c = 1.0f;
    ((PscModel *)panel)->u.m01.b7[1].f1c = 0.0f;
    ((PscModel *)panel)->u.m01.b7[2].f1c = 0.0f;
    ((PscModel *)panel)->u.m01.b7[3].f1c = 1.0f;
    ((PscModel *)panel)->u.m01.b7[0].f20 = 0.0f;
    ((PscModel *)panel)->u.m01.b7[1].f20 = 0.0f;
    ((PscModel *)panel)->u.m01.b7[2].f20 = 1.0f;
    ((PscModel *)panel)->u.m01.b7[3].f20 = 1.0f;
}

// FUN_0020A800
void sflDataSetupFramePanel(void* work)
{
    /* Float fields are cleared with integer word stores, as in retail. */
    u8* panel;
    PscVec outerUpperRight;
    PscVec outerLowerRight;
    PscVec outerLowerLeft;
    PscVec outerUpperLeft;
    PscVec innerUpperRight;
    PscVec innerLowerRight;
    PscVec innerLowerLeft;
    PscVec innerUpperLeft;
    PscVec centerUpperRight;
    PscVec centerLowerRight;
    PscVec centerLowerLeft;
    PscVec centerUpperLeft;
    f32 upperY;
    f32 lowerY;

    panel = (u8*)work;
    sflDataInitPanel((PscModel*)panel);
    ((PscModel *)panel)->mode = 1;
    pscModelInitQuadVertices(panel + 0xe0);
    ((PscModel *)panel)->u.m01.b3[0].dir.x = 0.0f;

    outerUpperRight.x = 3.0f;
    upperY = 3.84f;
    outerUpperRight.y = upperY;
    outerUpperRight.z = 0.0f;
    ((PscModel *)panel)->u.m01.b0[0].dir = outerUpperRight;
    outerLowerRight.x = -3.0f;
    outerLowerRight.y = upperY;
    outerLowerRight.z = 0.0f;
    ((PscModel *)panel)->u.m01.b0[1].dir = outerLowerRight;
    outerLowerLeft.x = -3.0f;
    lowerY = gSflDataLowerY;
    outerLowerLeft.y = lowerY;
    outerLowerLeft.z = 0.0f;
    ((PscModel *)panel)->u.m01.b0[2].dir = outerLowerLeft;
    outerUpperLeft.x = 3.0f;
    outerUpperLeft.y = lowerY;
    outerUpperLeft.z = 0.0f;
    ((PscModel *)panel)->u.m01.b0[3].dir = outerUpperLeft;

    ((PscModel *)panel)->u.m01.b0[0].c[0] = 0xff;
    ((PscModel *)panel)->u.m01.b0[0].c[1] = 0xff;
    ((PscModel *)panel)->u.m01.b0[0].c[2] = 0xff;
    ((PscModel *)panel)->u.m01.b0[0].c[3] = 0xff;
    ((PscModel *)panel)->u.m01.b0[1].c[0] = 0xff;
    ((PscModel *)panel)->u.m01.b0[1].c[1] = 0xff;
    ((PscModel *)panel)->u.m01.b0[1].c[2] = 0xff;
    ((PscModel *)panel)->u.m01.b0[1].c[3] = 0xff;
    ((PscModel *)panel)->u.m01.b0[2].c[0] = 0xff;
    ((PscModel *)panel)->u.m01.b0[2].c[1] = 0xff;
    ((PscModel *)panel)->u.m01.b0[2].c[2] = 0xff;
    ((PscModel *)panel)->u.m01.b0[2].c[3] = 0xff;
    ((PscModel *)panel)->u.m01.b0[3].c[0] = 0xff;
    ((PscModel *)panel)->u.m01.b0[3].c[1] = 0xff;
    ((PscModel *)panel)->u.m01.b0[3].c[2] = 0xff;
    ((PscModel *)panel)->u.m01.b0[3].c[3] = 0xff;
    ((PscModel *)panel)->u.m01.b0[0].f1c = 1.0f;
    ((PscModel *)panel)->u.m01.b0[1].f1c = 0.0f;
    ((PscModel *)panel)->u.m01.b0[2].f1c = 0.0f;
    ((PscModel *)panel)->u.m01.b0[3].f1c = 1.0f;
    ((PscModel *)panel)->u.m01.b0[0].f20 = 0.0f;
    ((PscModel *)panel)->u.m01.b0[1].f20 = 0.0f;
    ((PscModel *)panel)->u.m01.b0[2].f20 = 0.63671875f;
    ((PscModel *)panel)->u.m01.b0[3].f20 = 0.63671875f;

    innerUpperRight.x = 3.0f;
    innerUpperRight.y = upperY;
    innerUpperRight.z = 0.0f;
    ((PscModel *)panel)->u.m01.b1[0].dir = innerUpperRight;
    innerLowerRight.x = -3.0f;
    innerLowerRight.y = upperY;
    innerLowerRight.z = 0.0f;
    ((PscModel *)panel)->u.m01.b1[1].dir = innerLowerRight;
    innerLowerLeft.x = -3.0f;
    innerLowerLeft.y = lowerY;
    innerLowerLeft.z = 0.0f;
    ((PscModel *)panel)->u.m01.b1[2].dir = innerLowerLeft;
    innerUpperLeft.x = 3.0f;
    innerUpperLeft.y = lowerY;
    innerUpperLeft.z = 0.0f;
    ((PscModel *)panel)->u.m01.b1[3].dir = innerUpperLeft;

    ((PscModel *)panel)->u.m01.b1[0].c[0] = 0xff;
    ((PscModel *)panel)->u.m01.b1[0].c[1] = 0xff;
    ((PscModel *)panel)->u.m01.b1[0].c[2] = 0xff;
    ((PscModel *)panel)->u.m01.b1[0].c[3] = 0xff;
    ((PscModel *)panel)->u.m01.b1[1].c[0] = 0xff;
    ((PscModel *)panel)->u.m01.b1[1].c[1] = 0xff;
    ((PscModel *)panel)->u.m01.b1[1].c[2] = 0xff;
    ((PscModel *)panel)->u.m01.b1[1].c[3] = 0xff;
    ((PscModel *)panel)->u.m01.b1[2].c[0] = 0xff;
    ((PscModel *)panel)->u.m01.b1[2].c[1] = 0xff;
    ((PscModel *)panel)->u.m01.b1[2].c[2] = 0xff;
    ((PscModel *)panel)->u.m01.b1[2].c[3] = 0xff;
    ((PscModel *)panel)->u.m01.b1[3].c[0] = 0xff;
    ((PscModel *)panel)->u.m01.b1[3].c[1] = 0xff;
    ((PscModel *)panel)->u.m01.b1[3].c[2] = 0xff;
    ((PscModel *)panel)->u.m01.b1[3].c[3] = 0xff;
    ((PscModel *)panel)->u.m01.b1[0].f1c = 1.0f;
    ((PscModel *)panel)->u.m01.b1[1].f1c = 0.0f;
    ((PscModel *)panel)->u.m01.b1[2].f1c = 0.0f;
    ((PscModel *)panel)->u.m01.b1[3].f1c = 1.0f;
    ((PscModel *)panel)->u.m01.b1[0].f20 = 0.0f;
    ((PscModel *)panel)->u.m01.b1[1].f20 = 0.0f;
    ((PscModel *)panel)->u.m01.b1[2].f20 = 0.63671875f;
    ((PscModel *)panel)->u.m01.b1[3].f20 = 0.63671875f;

    centerUpperRight.x = 3.0f;
    centerUpperRight.y = 3.0f;
    centerUpperRight.z = 0.0f;
    ((PscModel *)panel)->u.m01.b2[0].dir = centerUpperRight;
    centerLowerRight.x = -3.0f;
    centerLowerRight.y = 3.0f;
    centerLowerRight.z = 0.0f;
    ((PscModel *)panel)->u.m01.b2[1].dir = centerLowerRight;
    centerLowerLeft.x = -3.0f;
    centerLowerLeft.y = -3.0f;
    centerLowerLeft.z = 0.0f;
    ((PscModel *)panel)->u.m01.b2[2].dir = centerLowerLeft;
    centerUpperLeft.x = 3.0f;
    centerUpperLeft.y = -3.0f;
    centerUpperLeft.z = 0.0f;
    ((PscModel *)panel)->u.m01.b2[3].dir = centerUpperLeft;

    ((PscModel *)panel)->u.m01.b2[0].c[0] = 0;
    ((PscModel *)panel)->u.m01.b2[0].c[1] = 0;
    ((PscModel *)panel)->u.m01.b2[0].c[2] = 0;
    ((PscModel *)panel)->u.m01.b2[0].c[3] = 0xff;
    ((PscModel *)panel)->u.m01.b2[1].c[0] = 0;
    ((PscModel *)panel)->u.m01.b2[1].c[1] = 0;
    ((PscModel *)panel)->u.m01.b2[1].c[2] = 0;
    ((PscModel *)panel)->u.m01.b2[1].c[3] = 0xff;
    ((PscModel *)panel)->u.m01.b2[2].c[0] = 0;
    ((PscModel *)panel)->u.m01.b2[2].c[1] = 0;
    ((PscModel *)panel)->u.m01.b2[2].c[2] = 0;
    ((PscModel *)panel)->u.m01.b2[2].c[3] = 0xff;
    ((PscModel *)panel)->u.m01.b2[3].c[0] = 0;
    ((PscModel *)panel)->u.m01.b2[3].c[1] = 0;
    ((PscModel *)panel)->u.m01.b2[3].c[2] = 0;
    ((PscModel *)panel)->u.m01.b2[3].c[3] = 0xff;
    ((PscModel *)panel)->u.m01.b2[0].f1c = 1.0f;
    ((PscModel *)panel)->u.m01.b2[1].f1c = 0.0f;
    ((PscModel *)panel)->u.m01.b2[2].f1c = 0.0f;
    ((PscModel *)panel)->u.m01.b2[3].f1c = 1.0f;
    ((PscModel *)panel)->u.m01.b2[0].f20 = 0.0f;
    ((PscModel *)panel)->u.m01.b2[1].f20 = 0.0f;
    ((PscModel *)panel)->u.m01.b2[2].f20 = 1.0f;
    ((PscModel *)panel)->u.m01.b2[3].f20 = 1.0f;
}

// FUN_0020AB30
void sflDataSetupQuadPanel(void* work)
{
    /* Float fields are cleared with integer word stores, as in retail. */
    u8* panel;
    PscVec upperRight;
    PscVec lowerRight;
    PscVec lowerLeft;
    PscVec upperLeft;

    panel = (u8*)work;
    sflDataInitPanel((PscModel*)panel);
    ((PscModel *)panel)->mode = 2;
    pscModelInitQuadVertices(panel + 0xe0);

    upperRight.x = 3.0f;
    upperRight.y = 3.84f;
    upperRight.z = 0.0f;
    ((PscModel *)panel)->u.w170[0].dir = upperRight;

    lowerRight.x = -3.0f;
    lowerRight.y = 3.84f;
    lowerRight.z = 0.0f;
    ((PscModel *)panel)->u.w170[1].dir = lowerRight;

    lowerLeft.x = -3.0f;
    lowerLeft.y = gSflDataLowerY;
    lowerLeft.z = 0.0f;
    ((PscModel *)panel)->u.w170[2].dir = lowerLeft;

    upperLeft.x = 3.0f;
    upperLeft.y = gSflDataLowerY;
    upperLeft.z = 0.0f;
    ((PscModel *)panel)->u.w170[3].dir = upperLeft;

    ((PscModel *)panel)->u.w170[0].c[0] = 0xff;
    ((PscModel *)panel)->u.w170[0].c[1] = 0xff;
    ((PscModel *)panel)->u.w170[0].c[2] = 0xff;
    ((PscModel *)panel)->u.w170[0].c[3] = 0xff;
    ((PscModel *)panel)->u.w170[1].c[0] = 0xff;
    ((PscModel *)panel)->u.w170[1].c[1] = 0xff;
    ((PscModel *)panel)->u.w170[1].c[2] = 0xff;
    ((PscModel *)panel)->u.w170[1].c[3] = 0xff;
    ((PscModel *)panel)->u.w170[2].c[0] = 0xff;
    ((PscModel *)panel)->u.w170[2].c[1] = 0xff;
    ((PscModel *)panel)->u.w170[2].c[2] = 0xff;
    ((PscModel *)panel)->u.w170[2].c[3] = 0xff;
    ((PscModel *)panel)->u.w170[3].c[0] = 0xff;
    ((PscModel *)panel)->u.w170[3].c[1] = 0xff;
    ((PscModel *)panel)->u.w170[3].c[2] = 0xff;
    ((PscModel *)panel)->u.w170[3].c[3] = 0xff;

    ((PscModel *)panel)->u.w170[0].f1c = 0.9921875f;
    ((PscModel *)panel)->u.w170[1].f1c = 0.0f;
    ((PscModel *)panel)->u.w170[2].f1c = 0.0f;
    ((PscModel *)panel)->u.w170[3].f1c = 0.9921875f;
    ((PscModel *)panel)->u.w170[0].f20 = 0.0078125f;
    ((PscModel *)panel)->u.w170[1].f20 = 0.0078125f;
    ((PscModel *)panel)->u.w170[2].f20 = 0.63671875f;
    ((PscModel *)panel)->u.w170[3].f20 = 0.63671875f;
}

// FUN_0020ac80
void sflDataNoOp(void* work)
{
    (void)work;
}


// Reconstructed state interpolation, UV projection, and corner rotation from retail control flow.
// Remaining excess is retained pending MWCCPS2 register-allocation and scheduling convergence.

/* measured: sflDataUpdatePanelModel edit instructions 38 -> 0 with opt_loop_invariants on (the 0.5f corner constants leave the loops). */
#pragma push
#pragma opt_loop_invariants on
/* Update one animated panel model (phases, tile vertices) of the Shuffle Time scene.
 * per-flip animation of a PscModel panel from elapsed cycles (fast, slow, pulse and bob phases) building its tile
 * vertices with pscModelBuildTileVertices. */
// Provisional name: ablation (Shuffle Time) makes only the Persona card's framed picture darker / less lit while the Minor Arcana card art does not change, and the function has 10 callers in 5 modules (fclCombineEffect, sfl_result, brp_birth, sfl_card, bpTex node); only one caller's effect was seen, the animated fields (colour phases) were not read
// FUN_0020ac90
void sflDataUpdatePanelModel(PscModel* model)
{
    s32 mode;
    f32 elapsedCycles;
    f32 fastPhase;
    f32 slowPhase;
    f32 pulsePhase;
    f32 bobPhase;
    f32 phaseProgress;
    f32 remainingPhase;
    f32 pulseSize;
    f32 pulseScale;
    f32 textureLow;
    f32 textureHigh;
    f32 angle;
    f32 pulseBase;
    s32 i;
    s32 j;
    s32 k;
    PanelUv rotatingUv[4];

    model->elapsed += 0.033333335f;
    mode = model->mode;
    switch (mode) {
    case 0:
    elapsedCycles = model->elapsed / 8.0f;
    fastPhase = elapsedCycles - (f32)(s32)elapsedCycles;
    model->u.m01.b2[0].f20 = fastPhase;
    model->u.m01.b2[1].f20 = fastPhase;
    model->u.m01.b2[2].f20 = 1.0f + fastPhase;
    model->u.m01.b2[3].f20 = 1.0f + fastPhase;
    elapsedCycles = model->elapsed / 6.0f;
    slowPhase = elapsedCycles - (f32)(s32)elapsedCycles;
    model->u.m01.b3[0].f20 = slowPhase;
    model->u.m01.b3[1].f20 = slowPhase;
    model->u.m01.b3[2].f20 = 1.0f + slowPhase;
    model->u.m01.b3[3].f20 = 1.0f + slowPhase;
    elapsedCycles = model->elapsed / 4.0f;
    pulsePhase = elapsedCycles - (f32)(s32)elapsedCycles;
    if (pulsePhase < 0.5f) {
        pulseBase = 0.3f;
        model->u.m01.b8[0].dir.y = pulseBase + ((pulseBase * pulsePhase) / 0.5f);
    } else {
        phaseProgress = (pulsePhase - 0.5f) / 0.5f;
        remainingPhase = 1.0f - phaseProgress;
        pulseBase = 0.3f;
        pulseSize = pulseBase + pulseBase * remainingPhase;
        model->u.m01.b8[0].dir.y = pulseSize;
    }
    elapsedCycles = model->elapsed / 2.0f;
    bobPhase = elapsedCycles - (f32)(s32)elapsedCycles;
    if (bobPhase < 0.5f) {
        model->u.m01.b8[0].dir.x = (0.8f * bobPhase) / 0.5f;
    } else {
        model->u.m01.b8[0].dir.x = 0.8f * (1.0f - ((bobPhase - 0.5f) / 0.5f));
    }
    pulseSize = 100.0f + 20.0f * bobPhase;
    pulseScale = pulseSize / 100.0f;
    textureHigh = 0.5f + (0.38671875f / pulseScale);
    model->u.m01.b6[0].f1c = textureHigh;
    textureLow = 0.5f - (0.38671875f / pulseScale);
    model->u.m01.b6[1].f1c = textureLow;
    model->u.m01.b6[2].f1c = textureLow;
    model->u.m01.b6[3].f1c = textureHigh;
    textureLow = 0.5f - (0.41015625f / pulseScale);
    model->u.m01.b6[0].f20 = textureLow;
    model->u.m01.b6[1].f20 = textureLow;
    textureLow = 0.5f + (0.41015625f / pulseScale);
    model->u.m01.b6[2].f20 = textureLow;
    model->u.m01.b6[3].f20 = textureLow;
        break;
    case 1:
    elapsedCycles = model->elapsed / 2.0f;
    bobPhase = elapsedCycles - (f32)(s32)elapsedCycles;
    if (bobPhase < 0.5f) {
        model->u.m01.b3[0].dir.y = (0.8f * bobPhase) / 0.5f;
    } else {
        phaseProgress = (bobPhase - 0.5f) / 0.5f;
        remainingPhase = 1.0f - phaseProgress;
        model->u.m01.b3[0].dir.y = 0.8f * remainingPhase;
    }
    pulseSize = 70.0f + 20.0f * bobPhase;
    pulseScale = pulseSize / 100.0f;
    textureHigh = 0.5f + (0.38671875f / pulseScale);
    model->u.m01.b2[0].f1c = textureHigh;
    textureLow = 0.5f - (0.38671875f / pulseScale);
    model->u.m01.b2[1].f1c = textureLow;
    model->u.m01.b2[2].f1c = textureLow;
    model->u.m01.b2[3].f1c = textureHigh;
    textureLow = 0.5f - (0.41015625f / pulseScale);
    model->u.m01.b2[0].f20 = textureLow;
    model->u.m01.b2[1].f20 = textureLow;
    textureLow = 0.5f + (0.41015625f / pulseScale);
    model->u.m01.b2[2].f20 = textureLow;
    model->u.m01.b2[3].f20 = textureLow;
        break;
    }
    if ((model->flags & PSC_MODEL_ROTATING_OVERLAY) != 0) {
        switch (model->mode) {
        case 0: {
            f32 y;
            f32 x;
            f32 nx;
            f32 ny;
            rotatingUv[0].u = 1.0f;
            rotatingUv[0].v = 1.0f;
            rotatingUv[1].u = 0.0f;
            rotatingUv[1].v = 1.0f;
            rotatingUv[2].u = 0.0f;
            rotatingUv[2].v = 0.0f;
            rotatingUv[3].u = 1.0f;
            rotatingUv[3].v = 0.0f;
            angle = gTwoPi * (model->elapsed / 4.0f);
            for (i = 0; i < 4; i++) {
                rotatingUv[i].u -= 0.5f;
                rotatingUv[i].v -= 0.5f;
            }
            for (j = 0; j < 4; j++) {
                y = rotatingUv[j].v;
                x = rotatingUv[j].u;
                nx = x * cosf(angle) - y * sinf(angle);
                ny = x * sinf(angle) + y * cosf(angle);
                rotatingUv[j].u = nx;
                rotatingUv[j].v = ny;
            }
            for (k = 0; k < 4; k++) {
                rotatingUv[k].u += 0.5f;
                rotatingUv[k].v += 0.5f;
            }
            model->u.m01.b7[0].f1c = rotatingUv[0].u;
            model->u.m01.b7[0].f20 = rotatingUv[0].v;
            model->u.m01.b7[1].f1c = rotatingUv[1].u;
            model->u.m01.b7[1].f20 = rotatingUv[1].v;
            model->u.m01.b7[2].f1c = rotatingUv[2].u;
            model->u.m01.b7[2].f20 = rotatingUv[2].v;
            model->u.m01.b7[3].f1c = rotatingUv[3].u;
            model->u.m01.b7[3].f20 = rotatingUv[3].v;
            break;
        }
        }
    }
    if ((model->flags & 1) != 0) {
        model->transitionTime += 0x10000;
        switch (model->transitionKind) {
        case 0:
            if ((u32)model->transitionTime >= 0x1E0000U) {
                model->flags &= ~1;
            }
            break;
        case 1:
            break;
        }
    }
    if ((model->flags & 8) != 0) {
        pscModelBuildTileVertices(model->tileMesh, model);
    }
}
#pragma pop














/* Removing this worsens pscModelInitTileMesh (nd12 -> nd259) and 1 more - measured W161. */

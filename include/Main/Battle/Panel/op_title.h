#ifndef OP_TITLE_H
#define OP_TITLE_H

#include "Utils.h"
#include "rw/rwcore.h"

typedef struct OpTitleMesh OpTitleMesh;

struct OpTitleMesh
{
    RwIm2DVertex* vertices; /* 0x00 */
    u16* indices;           /* 0x04 */
    s32 width;              /* 0x08. Columns of quads */
    s32 height;             /* 0x0c. Rows of quads */
    s32 vertexCount;        /* 0x10 */
    s32 indexCount;         /* 0x14 */
    s32 mode;               /* 0x18. 0: quad grid, 1: staggered strips */
    u8 pad_1c[4];           /* 0x1c */
};

/* What opTitle00269a10 hands the per-vertex callback: the mesh, the grid position as 0..1 fractions, the caller's user word and the vertex index. */
struct OpWaitWork;
typedef struct OpTitleMeshArgs
{
    OpTitleMesh* mesh; /* 0x00 */
    f32 u;             /* 0x04 */
    f32 v;             /* 0x08 */
    struct OpWaitWork* user; /* 0x0c */
    u32 index;         /* 0x10 */
} OpTitleMeshArgs;

/* Per-vertex callback descriptor: the function and its user word. */
typedef struct OpTitleMeshCallback
{
    void (*function)(OpTitleMeshArgs*); /* 0x00 */
    struct OpWaitWork* user;             /* 0x04 */
} OpTitleMeshCallback;

/* Title mesh builders and draw hooks (op_title.c). 00269690 builds the mesh for a mode from the column and row counts. */
OpTitleMesh* opTitleCreateMesh(s32 mode, s32 columns, s32 rows);
void opTitleFreeMesh(void* memory);
void opTitleDrawMesh(OpTitleMesh* mesh);
void opTitle00269a10(OpTitleMesh* mesh, OpTitleMeshCallback* callback);
f32 opTitleSinf(f32 angle);
f32 opTitleCosf(f32 value);

typedef struct OpTitleWork OpTitleWork;
void opTitleInit(OpTitleWork* work);

#endif

#ifndef MAIN_SOCIAL_GC_MODEL_H
#define MAIN_SOCIAL_GC_MODEL_H

#include "Utils.h"
#include "rw/rwplcore.h"

/* Vertex and mesh of the panel tile builder: nine alternating 8/7-point rows make 68 vertices. */
typedef struct PanelTileVertex
{
    RwV3d position;         // 0x00
    u8 color[4];            // 0x0c
    RwV3d normal;           // 0x10
    f32 u;                  // 0x1c
    f32 v;                  // 0x20
} PanelTileVertex;

enum PanelTileMeshFlag
{
    PANEL_TILE_MESH_TURNED = 1 // bit 0: the mesh is drawn turned 180 degrees about Y
};

typedef struct PanelTileMesh
{
    s32 flags;                          // 0x000. Bit 0: drawn turned 180 degrees about Y (set by pscModelBuildTileVertices)
    PanelTileVertex vertices[68];       // 0x004
    RwV3d lightPosition;                // 0x994. World position of the light the vertices are shaded from
    f32 specularWeight;                 // 0x9a0
    f32 diffuseWeight;                  // 0x9a4
} PanelTileMesh;

typedef char PanelTileMesh_size_must_be_0x9a8[
    sizeof(PanelTileMesh) == 0x9a8 ? 1 : -1];

struct PscModel;
void pscModelBuildTileVertices(PanelTileMesh* mesh, struct PscModel* transform);
void pscModelDrawIndexedMesh(PanelTileMesh* mesh, RwMatrix* transform);

f32 pscCardSlotX(s32 value, s32 mode);
void pscModelScreenPos(s32 unused, const f32* source, f32 scale, void* viewport);
void pscPanelWriteVertexColors(void* work, const u8* color);
void pscModelSetSpriteMesh(void* work, PanelTileMesh* resource);
void pscModelSetSpritePosition(void* work, const f32* value);
void pscModelGetSpritePosition(const void* work, f32* value);

void pscModelScreenPosHalfPixel(void* unused, const f32* source, f32 scale, void* viewport);
void pscPanelSetColor(void* work, const RwRGBA* color);

typedef enum PscModelFlags
{
    PSC_MODEL_TRANSITION       = 0x1, // Provisional name: The extra render pass may have another purpose
    PSC_MODEL_ROTATING_OVERLAY = 0x2,
    PSC_MODEL_REFRESH_COLORS   = 0x4,
    PSC_MODEL_TILE_MESH        = 0x8
} PscModelFlags;

typedef enum PscModelMode
{
    PSC_MODEL_MODE_QUAD = 2
} PscModelMode;

/* Low bits of the mode-zero Persona view, not the suit index. */
#define PSC_PERSONA_LEVEL_LOCKED 0x1

#endif
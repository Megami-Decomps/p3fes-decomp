#ifndef MAIN_SOCIAL_GC_MODEL_H
#define MAIN_SOCIAL_GC_MODEL_H

#include "Utils.h"
#include "rw/rwplcore.h"
#include "Main/Battle/Panel/sfl_dataTwinTypes.h"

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

void pscModelDraw(PscModel* model);
void pscModelSetAxisScale(PscModel* work, const RwV3d* value);
void pscModelSetSpriteRotation(PscModel* work, const RtQuat* value);
void pscModelSetPersonaSpriteLocked(PscModel* work);
void pscModelSetPersonaSpriteRange(PscModel* work);
void pscModelSetSuitSpriteScale(PscModel* work, f32 value);
f32 pscModelPanelScale(const PscModel* model, f32 scale);
void pscModelInitQuadVertices(PscLight* quad);
void pscModelBuildTileVertices(PanelTileMesh* mesh, struct PscModel* transform);
void pscModelDrawIndexedMesh(PanelTileMesh* mesh, RwMatrix* transform);

f32 pscCardSlotX(s32 value, s32 mode);
void pscModelScreenPos(const PscModel* unused, const f32* source, f32 scale, RwV3d* out);
void pscPanelWriteVertexColors(PscLight* quad, const RwRGBA* color);
void pscModelSetSpriteMesh(PscModel* work, PanelTileMesh* resource);
void pscModelSetSpritePosition(PscModel* work, const RwV3d* value);
void pscModelGetSpritePosition(const PscModel* work, RwV3d* value);

void pscModelScreenPosHalfPixel(const PscModel* unused, const f32* source, f32 scale, RwV3d* out);
void pscPanelSetColor(PscModel* work, const RwRGBA* color);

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
#ifndef TWIN_MAIN_BATTLE_PANEL_SFL_DATATWINTYPES_H
#define TWIN_MAIN_BATTLE_PANEL_SFL_DATATWINTYPES_H

/* Originally generated from the Persona 4 twins by tools/twin_cleanup.py.
 * Checked and completed against P3 panel initializers, animation writes and containing allocations. */
#include "type.h"
#include "rw/rwplcore.h"

#include "rw/rtquat.h"
#include "rw/std/stddef.h"

struct PscLight {
    RwV3d dir;        /* 0x00: vertex position */
    u8 c[4];           /* 0x0C: RGBA */
    RwV3d unused;     /* 0x10 */
    f32 f1c;           /* 0x1C: texture U */
    f32 f20;           /* 0x20: texture V */
};
typedef struct PscLight PscLight;

struct PanelTileMesh;

struct PscModel {
    u32 flags;
    s32 mode;
    u8 pad08[8];
    RtQuat rotation;     /* 0x10 */
    RwV3d position;     /* 0x20: translation passed to the RenderWare matrix functions */
    RwV3d axisScale;
    struct RwFrame *frame;        /* 0x38: parent frame for the position */
    f32 elapsed;
    RwRGBA color;
    s32 transitionTime; /* 0x44: 16.16 frame counter */
    s32 transitionKind; // Provisional name: only kinds 0 and 1 are handled and 'transition kind' is the reading of that switch
    PscLight transitionQuad[4];  /* Transition quad, uploaded with a 0x24-byte stride. */ // Provisional name: sfl_data fills it with shadow corner vectors, so 'transition quad' versus 'shadow quad' is open
    struct PanelTileMesh *tileMesh; // Provisional name: PanelTileMesh is declared in the header but defined by other units, so the pointer's type is not confirmed from this struct's own code
    PscLight e0[4];
    union /* tagged: mode */
    {
        struct
        {
            s32 arcanaGroup; // Provisional name: mode 0 reads it as portrait flags (PSC_PERSONA_LEVEL_LOCKED) and mode 1 as the suit lookup key, so 'arcana group' names only the mode 1 reading
            union /* tagged: mode */
            {
                s32 arcanaIndex; /* mode 1: card index within the arcana group arcanaGroup */
                u16 personaId;   /* mode 0: persona portrait */
            } card;               /* 0x174 */
            PscLight b0[4];
            PscLight b1[4];
            PscLight b2[4];
            PscLight b3[4];
            PscLight b4[4];
            PscLight b5[4];
            PscLight b6[4];
            PscLight b7[4];
            f32 bob;   /* 0x5f8: second overlay alpha factor */
            f32 pulse; /* 0x5fc: first overlay alpha factor */
        } m01;
        PscLight w170[4];
    } u;
};
typedef struct PscModel PscModel;

typedef char PscModelLayout[sizeof(PscModel) == 0x600 && offsetof(PscModel, tileMesh) == 0xDC &&
    offsetof(PscModel, u.m01.card) == 0x174 && offsetof(PscModel, u.m01.bob) == 0x5F8 ? 1 : -1];

#endif

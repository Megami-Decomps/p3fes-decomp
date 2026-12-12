#ifndef K_FIELDRUNTIME_H
#define K_FIELDRUNTIME_H

#include "Utils.h"
#include "rw/rwplcore.h"

typedef struct FieldRuntimeResourceNode FieldRuntimeResourceNode;
typedef struct FieldRuntimeTaskNode FieldRuntimeTaskNode;

/* A placed NPC (0x70 bytes): a record of a field's .FBN file (Field/k_fldFBN.c) and a node of the list the field editor
 * keeps (k_vpad.c). */
struct FieldRuntimeResourceNode
{
    struct Model* resource;              // 0x00
    u16 modelMajorId;                   // 0x04: model file type (first argument of mdlCreateAndResolvePath; editor row MAJOR ID)
    u16 modelMinorId;                   // 0x06: model file id (second argument; MINOR ID)
    u16 resourceId;                     // 0x08
    u8 type;                            // 0x0a
    u8 flags;                           // 0x0b
    f32 collisionRadius;                // 0x0c: radius of the collision sphere (COLLIS RADIUS)
    u32 value;                          // 0x10
    u8 pad_0014[0x0c];
    RwMatrix matrix;                    // 0x20
    u8 shadowType;                      // 0x60: shadow type given to MT_Scene_CreateResModelNpc (SHADOW TYPE)
    u8 sourceType;                      // 0x61
    u8 pad_0062[2];
    f32 shadowRadius;                   // 0x64: radius of the shadow (SHADOW RADIUS)
    FieldRuntimeResourceNode* previous; // 0x68
    FieldRuntimeResourceNode* next;     // 0x6c
};

/* A placed position marker (0x60 bytes): the second record kind of the .FBN file and of the editor's lists. */
struct FieldRuntimeTaskNode
{
    struct KwlnTask* task;          // 0x00
    u8 pad_0004[0x0c];
    RwMatrix matrix;                // 0x10
    u16 resourceId;                 // 0x50
    u8 pad_0052[2];
    FieldRuntimeTaskNode* previous; // 0x54
    FieldRuntimeTaskNode* next;     // 0x58
    u8 pad_005c[4];
};

/* The two list heads of the field editor's runtime nodes (one object, k_vpad.c's sFieldRuntimeLists). */
typedef struct FieldRuntimeLists
{
    FieldRuntimeResourceNode* resources;  // 0x00
    FieldRuntimeTaskNode* tasks;          // 0x04
} FieldRuntimeLists;

FieldRuntimeLists* K_VPad_GetFieldEditorNodes(void);

/* FbnCreateModels: MODEL_TYPE_FLD with this minor ID loads editor.RMD only in the editor. */
#define FLDFBN_EDITOR_MODEL_ID 0xffff

/* Custom model lighting, copied between the FBN record and the NPC placement editor. */
#define FLDFBN_NPC_FLAG_CUSTOM_LIGHT 0x1

#endif

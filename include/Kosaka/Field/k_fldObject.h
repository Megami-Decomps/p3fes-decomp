#ifndef K_FLDOBJECT_H
#define K_FLDOBJECT_H

#include "Utils.h"
#include "Main/g_data.h"
#include "Scene/resrcManager.h"

// 12 bytes. Descriptor the script object points at (0x11c)
typedef struct FldObjectWork
{
    u8 selectionWeightBytes[0x02]; // +0 selection weight (u16 weight in the EncounterGroupEntry view).
    u16 type;      // 0x02. 4021: special, < 4000: equipment id, 4000-4999: item id, >= 5000: other
    u8 pad_0004;
    u8 equipmentEffectOverride;    // 0x05. Equipment effect override (0: none, an effect is rolled instead)
    u8 count;      // 0x06. Quantity added to the inventory
    u8 flags;      // +7 bit 0 selects the model and affects the roll; FldObject.active is separate.
    u32 param;     // 0x08. Only meaningful for type 4021
} FldObjectWork;

// 312 bytes. Pickup object placed in the field (gFldObjects[32]). gFldScriptObject is the
// one the running field script is talking to. Only the first 0x0c bytes are cleared
// when the object is reset. The event grid (gFldEventUnitGrid) lists the objects of each cell;
// K_FldEvent_FindObjectWithinDist returns the first active one within range in the viewer's cell.
typedef struct FldObject
{
    u32 active;             // 0x00
    u32 triggered;          // 0x04
    u16 resTypeId;          // 0x08. Resource created for the object
    u8 pad_000a[0x02];
    ResrcVecParam spawn;    // 0x0c. Copy of the spawn marker resource
    FldObjectWork* work;    // 0x11c
    DatEquipment equipment; // 0x120. Equipment record handed out for equipment-type objects
    Model* shadowMdl;       // 0x134. Shadow model owned by the pickup's scene resource
} FldObject;
typedef char FldObjectSizeCheck[(sizeof(FldObject) == 0x138) ? 1 : -1];

typedef struct FldDungeonTeleport
{
    u32 state;           // 0x000. 0: choose marker, 1: placed, 2: not placed
    ResrcVecParam spawn; // 0x004. Copy of the selected teleport marker
    Model* shadowMdl;    // 0x114
} FldDungeonTeleport;
typedef char FldDungeonTeleportSizeCheck[(sizeof(FldDungeonTeleport) == 0x118) ? 1 : -1];

extern FldDungeonTeleport gFldDungeonTeleport;
extern FldObject gFldObjects[32];
extern s32 gFldObjectCount; // 007ce288. How many of gFldObjects are live: incremented by K_FldObject_CreateModel, decremented by K_FldObject_Destroy, zeroed by the field init
extern FldObject* gFldScriptObject;

#endif

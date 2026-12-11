#ifndef BTLFORMATION_H
#define BTLFORMATION_H

#include "Utils.h"
#include "Battle/btlPacket.h"
#include "rw/rtquat.h"

typedef struct BtlPacket BtlPacket;
typedef struct BtlUnit BtlUnit;

typedef enum
{
    BTLFORMATION_PACKET_UNK03 = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_FORMATION, 3),
    BTLFORMATION_PACKET_UNK04 = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_FORMATION, 4)
} BtlFormationPacket;

// 4 bytes
typedef struct BtlFormationPacket002b8d60
{
    u16 genusMask; // 0x00. Bit per unit genus the packet places
    u16 flags;     // 0x02. 1 snaps positions, 2 snaps rotations, 0x8000 skips units that are not placeable
} BtlFormationPacket002b8d60;

// 2 bytes
typedef struct BtlFormationPacket002b8f40
{
    u16 flags; // 0x00. 1 pushes the player units away from the camera
} BtlFormationPacket002b8f40;

// 16 bytes. Work of packet 0xb00: pulls a unit (and its persona) toward another one
typedef struct BtlFormationMoveWork
{
    BtlUnit* source; // 0x00
    BtlUnit* target; // 0x04
    f32 distance;    // 0x08
    u16 flags;       // 0x0c. 1 moves the source and its persona, 2 moves the target
} BtlFormationMoveWork;

// 24 bytes. One placement point of a formation
typedef struct BtlFormationSlot
{
    u8 present;  // 0x00
    u8 pad_0001[3];
    f32 x;       // 0x04
    f32 z;       // 0x08
    u8 unused000c[4]; // table data nothing reads: 0 (92 slots), 180 (the 120 slots of the five enemy positions) or 1 (4 slots)
    f32 spaceX;  // 0x10. Enemy side: room the slot leaves before a unit of that reach no longer fits
    f32 spaceZ;  // 0x14
} BtlFormationSlot;

// 224 bytes. Formation table entry
typedef struct BtlFormationEntry
{
    BtlFormationSlot slots[9]; // 0x00
    u16 minimums[3];           // 0xd8. The entry is used when none of the three party values is below its minimum
    u16 enemyCount;            // 0xde. Retail value is the sum of minimums[3] (= the present enemy slots 4..8 in all 24 entries); no code reads it
} BtlFormationEntry;

// 84 bytes. Placement of a formation effect
typedef struct BtlFormationPlacement
{
    u8 pad_0000[0x20];
    RwV3d offset;      // 0x20
    f32 height;        // 0x2c. Height of the unit the placement follows (btlFormationPlaceAroundUnit uses half of it, scaled, as the vertical half extent); same retail layout as BtlFormationWork
    f32 radius;        // 0x30. Sphere radius of that unit (scaled by the unit's scale in btlFormationPlaceAroundUnit)
    RwV3d position;    // 0x34
    RtQuat rotation;   // 0x40
    f32 scale;         // 0x50
} BtlFormationPlacement;

// Anchor an effect is attached to
typedef struct BtlFormationAnchor
{
    u8 pad_0000;
    u8 heightMode;
    u8 positionMode;
    u8 pad_0003;
    u16 value;         // 0x04. Joint index, or the radius when used as one
} BtlFormationAnchor;

/* Packet 0x301 owns the effect node until both timing predicates finish. */
typedef struct BtlFormationEffectWork
{
    struct BtlFormationState* formation; // 0x00
    BtlUnit* source; // 0x04
    BtlUnit* target; // 0x08
    u16 side;      // 0x0c
    u8 pad_0e[2];
    struct BtlEffectNode* effect; // 0x10
    u32 resource;  // 0x14
    u32 elapsed;   // 0x18
    u32 flags;     // 0x1c
} BtlFormationEffectWork;

/* Formation object driven by an effect node; the node mirrors its tint here. */
typedef struct BtlEffectFormation
{
    u8 pad_00[0x10];
    u32 color;     // 0x10
} BtlEffectFormation;

// 36 bytes
typedef struct BtlEffectNode
{
    u16 flags;     // 0x00. 0x200 active, 0x40 frozen, 0x80/0x100 fade in/out
    u16 pad_0002;
    u32 color;     // 0x04. Packed RGBA, alpha in the high byte
    u8 fadeStep;   // 0x08
    u8 pad_09[3];
    u32 counter;   // 0x0c
    u8* formation; // 0x10
    struct MdlEffectRoot* effect; // 0x14
    struct Model* model; // 0x18
    struct BtlEffectNode* previous; // 0x1c
    struct BtlEffectNode* next;     // 0x20
} BtlEffectNode;

/* Work of the VU placement transform: an identity rotation plus the anchor geometry. */
typedef struct BtlFormationVuWork
{
    RtQuat rotation; // 0x00. Identity rotation handed to the transform
    RwV3d center;    // 0x10. Centre of the units the anchor follows
    f32 radius;      // 0x1c. Anchor radius
} BtlFormationVuWork;

struct BtlFormationState;
void btlEffectFormatSkillBedPath(u16 skillId, char* destination);
BtlPacket* btlFormationCreateNamedPacket(struct BtlFormationState* formation, const char* path, u16 mode);
extern struct BtlFormationState* gBtlShadowFormations[1];
struct BtlAction;
struct BtlEffectHandle;
struct BtlEffectHandle* btlEffectCreateHandle(BtlUnit* owner);
struct BtlFormationState* btlFormationAllocState(u16 kind);
void btlFormationReleaseState(struct BtlFormationState* state);
void btlFormationCopyDefault(struct BtlFormationState* state);
void btlFormationCopyRecord(struct BtlFormationState* state, u8* source);
void btlFormationSetSlot(struct BtlFormationState* state, void* resource);
BtlPacket* btlFormationCreatePacket(struct BtlFormationState* formation, BtlUnit* source, BtlUnit* target, u16 side, u32 flags);
BtlPacket* btlFormationCreateMovePacket(BtlUnit* source, BtlUnit* target, f32 distance, u16 flags);
BtlPacket* btlFormationCreateStepPacket(struct BtlAction* action, u32 moveActor, u32 rotateTargets);
BtlPacket* btlFormationCreateTurnPacket(BtlUnit* actor, struct BtlAction* targetAction, struct BtlAction* partnerAction, u16 action);
u32 btlFormationCreateWork(struct BtlFormationState* state, u16 listIndex, BtlUnit* source, BtlUnit* target, u32 flags);
struct BtlFormationState* btlBossGetPersonaFormation(struct BtlAction* action);

u32 btlFormationIsReady(void* workData);

BtlPacket* btlFormationCreateResetPacket(s32 param_1, u32 flags);
f32 btlFormationGetScale(BtlUnit* unit);
struct BtlFormationDescriptor;
u32 btlFormationGetFlags(struct BtlFormationDescriptor* record);
BtlPacket* btlFormationCreateReformPacket(s32 param_1);

void btlFormationCountEnemySizes(u16* counts);
u16 btlFormationFindEntryIndex(u16* counts);
void btlFormationSetSlotOccupancy(BtlUnit* unit, u16 slot, s32 value);
void btlFormationPlaceUnits(void);
void btlFormationVuTransform(f32 distance, f32 height, const RwV3d* center, const RtQuat* rotation, const BtlFormationAnchor* anchor, RwV4d* position);
void btlFormationSetDrawMatrix(RwMatrix* matrix);
void btlFormationPlaceAroundUnit(BtlFormationPlacement* placement, BtlUnit* unit, BtlFormationAnchor* anchor, RwV4d* out);
void btlFormationPlaceAtHelper(BtlFormationPlacement* placement, BtlUnit* unit, BtlFormationAnchor* anchor, RwV4d* out);
void btlFormationPlaceAtWeaponHelper1(BtlFormationPlacement* placement, BtlUnit* unit, BtlFormationAnchor* anchor, RwV4d* out);
void btlFormationPlaceAtWeaponHelper0(BtlFormationPlacement* placement, BtlUnit* unit, BtlFormationAnchor* anchor, RwV4d* out);
void btlFormationPlaceAroundAllUnits(BtlFormationPlacement* placement, BtlUnit* unit, BtlFormationAnchor* anchor, RwV4d* out);
void btlFormationPlaceAroundOwnSide(BtlFormationPlacement* placement, BtlUnit* unit, BtlFormationAnchor* anchor, RwV4d* out);
void btlFormationPlaceAroundOpposingSide(BtlFormationPlacement* placement, BtlUnit* unit, BtlFormationAnchor* anchor, RwV4d* out);
u32 btlFormationUpdateNamedPacket(void* workData);
void btlFormationInitPacket(void* workData);
void btlFormationRelease(void* workData);

#endif
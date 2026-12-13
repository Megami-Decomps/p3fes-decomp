#ifndef BTLBOSS_H
#define BTLBOSS_H

#include "Utils.h"
#include "Battle/btlPacket.h"
#include "Battle/btlUnit.h"

#ifndef BTLPACKET_MODULE_BOSS
#define BTLPACKET_MODULE_BOSS 14
#endif

typedef struct BtlCameraStateEntry BtlCameraStateEntry;
typedef struct BtlAction BtlAction;

typedef enum
{
    BTLBOSS_PACKET_LOADPAK = BTLPACKET_MAKE_ID(BTLPACKET_MODULE_BOSS, 0)
} BtlBossPacket;

const BtlCameraStateEntry* btlBossGetCameraStateEntry(u16 cameraState);

s16 btlBossGetIdleBlendOverride(BtlUnit* unit, u16* flags);
void btlBossSetPartyFirstOpeningOrder(void);
u32 btlBossCheckHermitKnockDownFallback(BtlAction* action, BtlAction* target, u16 skillId, u16 outcome, u16 hitKind, u32 options);
u32 btlBossGetMovePosition(BtlAction* action, f32* position);
struct BtlCamera;
u32 btlBossIsErebusPhysicalTargetException(struct BtlCamera* camera);
u32 btlBossIsDistinctSameGenusNonEnemyPair(BtlUnit* first, BtlUnit* second);
void btlBossGetPositiveZOffsetPosition(BtlUnit* unit, RwV3d* position);
BtlActorGeometry* btlBossGetUnitGeometryOverride(BtlUnit* unit);
BtlActorGeometry* btlBossGetAnimRecordBounds(BtlUnit* unit);
void* btlBossGetFirstPakFile();
void* btlBossGetPakFile(u16 index);
void btlBossInitEncounterResources();

#endif
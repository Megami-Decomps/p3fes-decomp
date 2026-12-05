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

s16 func_002f9560(BtlUnit* unit, u16* flags);
void func_002fac80(void);
u32 FUN_002fd220(BtlAction* action, BtlAction* target, u16 skillId, u16 outcome, u16 hitKind, u32 options);
u32 FUN_002fde40(BtlAction* action, f32* position);
u32 FUN_002fdfe0(int camera);
u32 btlBossUnitsSameGenus(BtlUnit* first, BtlUnit* second);
void FUN_002fddb0(BtlUnit* unit, RwV3d* position);
BtlActorGeometry* func_002fc410(BtlUnit* unit);
BtlActorGeometry* func_002fc520(BtlUnit* unit);
void* func_002f8810();
void* btlBossGetPakFile(u16 index);
void btlBossInitEncounterResources();

#endif
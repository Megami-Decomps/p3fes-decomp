#ifndef K_ENEMY_H
#define K_ENEMY_H

#include "Utils.h"
#include "Kosaka/Field/k_event.h"
#include "Yajima/y_misc_internal.h"

typedef struct HCdvd HCdvd;

// 576 bytes. field/table/enemy.bin (enemy_aegis.bin for the Answer): the unit radius rows, then the swing timings
typedef struct FldEnemyTable
{
    YUnitRadius radius[6];          // 0x000. gUnitRadiusTable: one row per enemy kind (kinds 1 .. 5 are used)
    FldEventWeaponTiming weapon[8]; // 0x180. gFldWeaponTimings: one row per weapon type (0 .. 7)
} FldEnemyTable;
typedef char FldEnemyTableSizeCheck[(sizeof(FldEnemyTable) == 0x240) ? 1 : -1];

extern FldEnemyTable gFldEnemyTableBuffer; // 00871ec0. Both loaders copy the whole file here (cdvd->fileSize = 0x240)

HCdvd* K_FldEnemy_RequestTable(void);
u32 K_FldEnemy_InstallTable(void* object);

#endif
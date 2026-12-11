#include "Kosaka/Field/k_enemy.h"
#include "Main/g_data.h"
#include "h_cdvd.h"
#include "temporary.h"




// FUN_001d4360
HCdvd* K_FldEnemy_RequestTable(void)
{
    char buffer[128];

    if (datGetScenarioMode() == SCENARIO_MODE_JOURNEY)
    {
        sprintf(buffer, "field/table/enemy.bin");
    }
    else
    {
        sprintf(buffer, "field/table/enemy_aegis.bin");
    }

    if (H_Cdvd_FileExists(buffer))
    {
        return H_Cdvd_Request(buffer, HCDVD_FILENORMAL);
    }
    // Retail falls through with H_Cdvd_FileExists' false (zero) result in the return register.
}

#include "Kosaka/Field/k_unit.h"
#include "Kosaka/k_misc.h"
#include "Kosaka/Field/k_sceneDraw.h"
#include "Kosaka/Field/k_encount.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Graphics/Model/mdlManager.h"
#include "Scene/resrcManager.h"
#include "Scene/mt_scene.h"
#include "Battle/battle.h"
#include "Main/Battle/Data/datUnit.h"
 
 







/* Removing this loses K_FldUnit_ResetPcModelSlots (MATCH nd0 -> MISMATCH nd82) - measured W161. */



// Retail offsets 0x21c-0x464 expand the scenario dispatch; offsets 0x684-0xedc re-fetch each PC model cache field per case.
// The remaining register coloring/layout differences are intentionally NONMATCHING.
// Measured opt_loop_invariants on: nd2603 -> 2599, object 3784/3808; retained (under window).
// Measured opt_propagation off: nd2599 -> 2592, object 3800/3808; stacked opt_loop_invariants on + opt_propagation off: nd2599 -> 2592, object 3800/3808; retained (under window).
#pragma opt_propagation on
#pragma opt_loop_invariants off




/* Removing this worsens K_FldUnit_SetupPcUnits (nd2894 -> nd3129) - measured W161. */








/* Marker resources (RESRC_TYPE_14) as the field code walks them: the marker id
 * at 0x00 and a list link retail reads at +0x1f0, past the 0x110-byte
 * ResrcVecParam allocation. */
typedef struct FldMarkerListNode
{
    ResrcVecParam res;                // 0x00
    u8 pad_0110[0xe0];                 // 0x110..0x1f0
    struct FldMarkerListNode* next;   // 0x1f0
} FldMarkerListNode;



// Measured opt_common_subs off: nd506 -> 418, object 812/816; retained (under window).
#pragma opt_common_subs reset





/* Removing this worsens K_FldUnit_PickEnemySpawnMarker (nd485 -> nd512) - measured W161. */


// Measured opt_loop_invariants on: nd491 -> 418, object 804/864; retained (under window).


/* Removing this worsens K_FldUnit_RestoreEcUnits (nd448 -> nd516) - measured W161. */













/* Removing this worsens K_FldObject_PickSpawnMarker (nd502 -> nd511) - measured W161. */


// Measured opt_dead_assignments off: nd1517 -> 1499, object 2116/2192; retained (under window).

// Measured opt_lifetimes on: nd425 -> 424, object 1024/1056; stacked opt_loop_invariants on + opt_lifetimes on: nd425 -> 424, object 1024/1056; retained (under window).
/* Removing this worsens func_001d32a0 (nd588 -> nd637) - measured W161. */
















// Address-expression probe floor: retained nd7 form; typed byte/base-local and postTask shapes measured worse (nd23, nd62-64, nd171). Residuals are offsets 164/168 (task load/branch register) and 196/200 (clear-address addu/reload versus retail base addu/addiu).

// Measured opt_propagation off: plain (non-qualified) cdvd loads materialize the
// size argument before the source pointer, as retail does (baseline nd4).
#pragma opt_propagation off

// FUN_001d43e0
u32 K_FldEnemy_InstallTable(void* object)
{
    HCdvd* cdvd;
    u32 fileSize;

    if (H_Cdvd_IsFileLoaded(object) == 0)
    {
        return 0;
    }
    cdvd = (HCdvd*)object;
    gUnitRadiusTable = gFldEnemyTableBuffer.radius;
    fileSize = cdvd->fileSize;
    memcpy(&gFldEnemyTableBuffer, cdvd->fileMemory, fileSize);
    gFldWeaponTimings = (FldEventWeaponTiming*)&gUnitRadiusTable[6];
    H_Cdvd_Destroy(cdvd);
    return 1;
}
#pragma opt_propagation reset
#pragma opt_loop_invariants reset

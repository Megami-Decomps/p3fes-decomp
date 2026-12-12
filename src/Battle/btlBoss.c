#include "Battle/btlFormation.h"
#include "Battle/btlBoss.h"
#include "include_asm.h"
#include "Battle/btlAction.h"
#include "Battle/btlUnit.h"
#include "Battle/btlVoice.h"
#include "Battle/btlCamera.h"
#include "Kosaka/k_assert.h"
#include "Battle/battle.h"
#include "Graphics/Model/mdlManager.h"
#include "h_cdvd.h"
#include "Script/scrScriptProcess.h"
#include "rw/rwcore.h"
#include "Battle/btlBossTwinTypes.h"
#include "GameIds/charIds.h"
#include "Main/Battle/Data/datUnit.h"
#include "GameIds/encountIds.h"


/* Recovered battle-misc support prelude */
/* Single-precision. Left implicitly declared these promoted their float
   argument to double, emitting fptodp calls retail does not make. */
/* Retail DATA table loads span 0x002fb8e4-0x002fc3ec; keep each table as a
   separate symbol so every lookup retains its retail HI/LO address pair. */
/* Retail keeps each animation-byte table as a distinct external DATA object. */

/* Absolute vtable aliases preserve the retail address materialization. */
/* W442: btlBossStartScriptProcedure indexes the battle work block through its own extern
 * declaration of the same object; that separate declaration is what reproduces
 * retail's relocation there. Measured nd 200 -> 62 at 448/448B. */

extern const BtlCameraStateEntry gBtlBossCameraStateEntries[][BTLCAMERA_STATE_MAX];



const BtlCameraStateEntry gBtlBossCameraStateEntries[3][BTLCAMERA_STATE_MAX] =
{
    {
        {NULL, NULL, 0, 0, NULL},
        {NULL, NULL, 1, 0, NULL},
        {NULL, NULL, 1, 1, NULL},
        {NULL, NULL, 1, 1, NULL},
        {NULL, NULL, 1, 1, NULL},
        {NULL, NULL, 1, 1, NULL},
        {(void(*)(BtlCamera*))btlBossCameraInitStateRoundup, btlBossCameraUpdateStateRoundup, 1, 1, NULL},
        {NULL, NULL, 1, 1, NULL},
        {NULL, NULL, 1, 1, NULL},
        {(void(*)(BtlCamera*))btlBossCameraInitStateOwn, NULL, 1, 0, NULL},
        {btlBossCameraInitStateAttackShort, (void(*)(BtlCamera*))btlBossCameraUpdateStateAttackShort, 1, 1, NULL},
        {btlBossCameraInitStateAttackLong, (void(*)(BtlCamera*))btlBossCameraUpdateStateAttackLong, 1, 1, NULL},
        {(void(*)(BtlCamera*))btlBossCameraInitStateAttackDownP, (void(*)(BtlCamera*))btlBossCameraUpdateStateAttackDownP, 1, 1, NULL},
        {btlBossCameraInitStateAttackDownE, btlBossCameraUpdateStateAttackDownE, 1, 1, NULL},
        {btlBossCameraInitStateAttackSlip, (void(*)(BtlCamera*))btlBossCameraUpdateStateAttackSlip, 1, 1, NULL},
        {NULL, NULL, 1, 1, NULL},
        {btlBossCameraInitStateSkillReciteP, (void(*)(BtlCamera*))btlBossCameraUpdateStateSkillReciteP, 1, 0, NULL},
        {(void(*)(BtlCamera*))btlBossCameraInitStateSkillReciteE, NULL, 1, 0, NULL},
        {(void(*)(BtlCamera*))btlBossCameraInitStateMoveTarget, NULL, 1, 1, NULL},
        {(void(*)(BtlCamera*))btlBossCameraInitStateMoveTarget, NULL, 1, 1, NULL},
        {(void(*)(BtlCamera*))btlBossCameraInitStateMoveHome, NULL, 1, 1, NULL},
        {(void(*)(BtlCamera*))btlBossCameraInitStateSkillExecPc, NULL, 1, 1, NULL},
        {(void(*)(BtlCamera*))btlBossCameraInitStateSkillExecEc, btlBossCameraUpdateStateSkillExecEc, 1, 1, NULL},
        {NULL, NULL, 1, 0, NULL},
        {NULL, NULL, 1, 0, NULL},
        {NULL, NULL, 1, 1, NULL},
        {NULL, NULL, 1, 1, NULL},
        {NULL, NULL, 1, 1, NULL},
        {btlBossCameraInitStateCommand, NULL, 0, 1, NULL},
        {btlBossCameraInitStateTarget, (void(*)(BtlCamera*))btlBossCameraUpdateStateTarget, 0, 1, NULL},
        {(void(*)(BtlCamera*))btlBossCameraInitStateFree, NULL, 0, 1, NULL},
        {(void(*)(BtlCamera*))btlBossCameraInitStateFree, NULL, 0, 1, NULL},
        {NULL, NULL, 1, 0, NULL},
        {NULL, NULL, 1, 0, NULL},
        {(void(*)(BtlCamera*))btlBossCameraInitStateOrder, NULL, 1, 1, NULL},
        {NULL, NULL, 0, 1, NULL},
        {NULL, NULL, 0, 1, NULL},
        {(void(*)(BtlCamera*))btlBossCameraInitStateAll, NULL, 1, 0, NULL},
        {(void(*)(BtlCamera*))btlBossCameraInitStateEnemyAll, NULL, 1, 0, NULL},
        {NULL, NULL, 1, 0, NULL},
    },
    {
        {NULL, NULL, 0, 0, NULL},
        {NULL, NULL, 1, 0, NULL},
        {NULL, NULL, 1, 1, NULL},
        {NULL, NULL, 1, 1, NULL},
        {NULL, NULL, 1, 1, NULL},
        {NULL, NULL, 1, 1, NULL},
        {NULL, NULL, 1, 1, NULL},
        {NULL, NULL, 1, 1, NULL},
        {NULL, NULL, 1, 1, NULL},
        {NULL, NULL, 1, 1, NULL},
        {NULL, NULL, 1, 1, NULL},
        {NULL, NULL, 1, 1, NULL},
        {NULL, NULL, 1, 0, NULL},
        {NULL, NULL, 1, 1, NULL},
        {NULL, NULL, 1, 1, NULL},
        {NULL, NULL, 1, 1, NULL},
        {NULL, NULL, 1, 1, NULL},
        {(void(*)(BtlCamera*))btlBossCameraInitStateSkillReciteE, NULL, 1, 1, NULL},
        {NULL, NULL, 1, 1, NULL},
        {NULL, NULL, 1, 1, NULL},
        {NULL, NULL, 1, 1, NULL},
        {(void(*)(BtlCamera*))btlBossCameraInitStateSkillExecPc, NULL, 1, 1, NULL},
        {(void(*)(BtlCamera*))btlBossCameraInitStateSkillExecEc, NULL, 1, 1, NULL},
        {NULL, NULL, 1, 0, NULL},
        {NULL, NULL, 1, 0, NULL},
        {NULL, NULL, 1, 1, NULL},
        {NULL, NULL, 1, 1, NULL},
        {NULL, NULL, 1, 1, NULL},
        {btlBossCameraInitStateCommand, NULL, 0, 1, NULL},
        {btlBossCameraInitStateTarget, (void(*)(BtlCamera*))btlBossCameraUpdateStateTarget, 0, 1, NULL},
        {(void(*)(BtlCamera*))btlBossCameraInitStateFree, NULL, 0, 1, NULL},
        {(void(*)(BtlCamera*))btlBossCameraInitStateFree, NULL, 0, 1, NULL},
        {NULL, NULL, 1, 0, NULL},
        {NULL, NULL, 1, 0, NULL},
        {(void(*)(BtlCamera*))btlBossCameraInitStateOrder, NULL, 1, 1, NULL},
        {NULL, NULL, 0, 1, NULL},
        {NULL, NULL, 0, 1, NULL},
        {(void(*)(BtlCamera*))btlBossCameraInitStateAll, NULL, 1, 0, NULL},
        {(void(*)(BtlCamera*))btlBossCameraInitStateEnemyAll, NULL, 1, 0, NULL},
        {NULL, NULL, 1, 0, NULL},
    },
    {
        {NULL, NULL, 0, 0, NULL},
        {NULL, NULL, 1, 0, NULL},
        {NULL, NULL, 1, 1, NULL},
        {NULL, NULL, 1, 1, NULL},
        {NULL, NULL, 1, 1, NULL},
        {NULL, NULL, 1, 1, NULL},
        {btlBossCameraInitStateCommand, NULL, 1, 1, NULL},
        {NULL, NULL, 1, 1, NULL},
        {NULL, NULL, 1, 1, NULL},
        {btlBossCameraInitStateCommand, NULL, 1, 1, NULL},
        {(void(*)(BtlCamera*))btlBossCameraInitStateAttackSet2, NULL, 1, 1, NULL},
        {(void(*)(BtlCamera*))btlBossCameraInitStateAttackSet2, NULL, 1, 1, NULL},
        {(void(*)(BtlCamera*))btlBossCameraInitStateAttackSet2, NULL, 1, 0, NULL},
        {(void(*)(BtlCamera*))btlBossCameraInitStateAttackSet2, NULL, 1, 1, NULL},
        {(void(*)(BtlCamera*))btlBossCameraInitStateAttackSet2, NULL, 1, 1, NULL},
        {(void(*)(BtlCamera*))btlBossCameraInitStateAttackSet2, NULL, 1, 1, NULL},
        {NULL, NULL, 1, 1, NULL},
        {btlBossCameraInitStateCommand, NULL, 1, 1, NULL},
        {(void(*)(BtlCamera*))btlBossCameraInitStateMoveSet2, NULL, 1, 1, NULL},
        {(void(*)(BtlCamera*))btlBossCameraInitStateMoveSet2, NULL, 1, 1, NULL},
        {(void(*)(BtlCamera*))btlBossCameraInitStateMoveSet2, NULL, 1, 1, NULL},
        {btlBossCameraInitStateCommand, NULL, 1, 1, NULL},
        {btlBossCameraInitStateCommand, NULL, 1, 1, NULL},
        {NULL, NULL, 1, 0, NULL},
        {NULL, NULL, 1, 0, NULL},
        {NULL, NULL, 1, 1, NULL},
        {NULL, NULL, 1, 1, NULL},
        {NULL, NULL, 1, 1, NULL},
        {btlBossCameraInitStateCommand, NULL, 0, 1, NULL},
        {btlBossCameraInitStateTarget, (void(*)(BtlCamera*))btlBossCameraUpdateStateTarget, 0, 1, NULL},
        {btlBossCameraInitStateCommand, NULL, 0, 1, NULL},
        {btlBossCameraInitStateCommand, NULL, 0, 1, NULL},
        {NULL, NULL, 1, 0, NULL},
        {NULL, NULL, 1, 0, NULL},
        {(void(*)(BtlCamera*))btlBossCameraInitStateOrder, NULL, 1, 1, NULL},
        {NULL, NULL, 0, 1, NULL},
        {NULL, NULL, 0, 1, NULL},
        {btlBossCameraInitStateCommand, NULL, 1, 0, NULL},
        {btlBossCameraInitStateCommand, NULL, 1, 0, NULL},
        {NULL, NULL, 1, 0, NULL},
    },
};

static inline u16 btlBossGetEncounterId()
{
    return gBtl->startInfo.enmUnits->encountId;
}

/* Defeat checks for encounters 0x1a4 and 0x1b4: 0 once one of the listed boss units is down (FUN_0030b5a0 == 0).
 * Encounters 0x1a0 and 0x1a8 call the out-of-line counterparts btlBossCheck1A0 / btlBossCheck1A8; these two are inlined
 * into btlBossCheckDefeat, whose early "return 0" jumps to the shared copy-to-result block (docs/matching-levers.md C.5). */


/* After the boss archive loads, bind encounter-specific files to newly allocated formation slots. The Hanged Man
 * instead clears bossFlag and slot 3's short value; unlisted encounters do nothing. */
// FUN_002f7dc0
void btlBossInitEncounterResources()
{
    switch (gBtl->startInfo.enmUnits->encountId)
    {
        case BTLENCOUNT_TAKAYA_JIN:
            gBtl->bossSlots[0].object = btlFormationAllocState(BTLFORMATION_ALLOC_SHARED);
            btlFormationSetSlot(gBtl->bossSlots[0].object, btlBossGetPakFile(4));
            gBtl->bossSlots[1].object = btlFormationAllocState(BTLFORMATION_ALLOC_SHARED);
            btlFormationSetSlot(gBtl->bossSlots[1].object, btlBossGetPakFile(5));
            gBtl->bossSlots[2].object = btlFormationAllocState(BTLFORMATION_ALLOC_SHARED);
            btlFormationSetSlot(gBtl->bossSlots[2].object, btlBossGetPakFile(6));
            break;

        case BTLENCOUNT_HANGED_MAN:
            gBtl->bossSlots[3].shortValue = 0;
            gBtl->bossFlag = 0;
            break;

        case BTLENCOUNT_CHIDORI:
            gBtl->bossSlots[0].object = btlFormationAllocState(BTLFORMATION_ALLOC_SHARED);
            btlFormationSetSlot(gBtl->bossSlots[0].object, btlBossGetPakFile(3));
            gBtl->bossSlots[1].object = btlFormationAllocState(BTLFORMATION_ALLOC_SHARED);
            btlFormationSetSlot(gBtl->bossSlots[1].object, btlBossGetPakFile(4));
            gBtl->bossSlots[2].object = btlFormationAllocState(BTLFORMATION_ALLOC_SHARED);
            btlFormationSetSlot(gBtl->bossSlots[2].object, btlBossGetPakFile(5));
            break;

        case BTLENCOUNT_JIN:
            gBtl->bossSlots[0].object = btlFormationAllocState(BTLFORMATION_ALLOC_SHARED);
            btlFormationSetSlot(gBtl->bossSlots[0].object, btlBossGetPakFile(3));
            gBtl->bossSlots[1].object = btlFormationAllocState(BTLFORMATION_ALLOC_SHARED);
            btlFormationSetSlot(gBtl->bossSlots[1].object, btlBossGetPakFile(4));
            gBtl->bossSlots[2].object = btlFormationAllocState(BTLFORMATION_ALLOC_SHARED);
            btlFormationSetSlot(gBtl->bossSlots[2].object, btlBossGetPakFile(5));
            break;

        case BTLENCOUNT_TAKAYA:
            gBtl->bossSlots[0].object = btlFormationAllocState(BTLFORMATION_ALLOC_SHARED);
            btlFormationSetSlot(gBtl->bossSlots[0].object, btlBossGetPakFile(3));
            gBtl->bossSlots[1].object = btlFormationAllocState(BTLFORMATION_ALLOC_SHARED);
            btlFormationSetSlot(gBtl->bossSlots[1].object, btlBossGetPakFile(4));
            gBtl->bossSlots[2].object = btlFormationAllocState(BTLFORMATION_ALLOC_SHARED);
            btlFormationSetSlot(gBtl->bossSlots[2].object, btlBossGetPakFile(5));
            break;

        case BTLENCOUNT_NYX_AVATAR:
            gBtl->bossSlots[0].object = btlFormationAllocState(BTLFORMATION_ALLOC_SHARED);
            btlFormationSetSlot(gBtl->bossSlots[0].object, btlBossGetPakFile(2));
            break;

        case BTLENCOUNT_NYX:
            gBtl->bossSlots[0].object = btlFormationAllocState(BTLFORMATION_ALLOC_SHARED);
            btlFormationSetSlot(gBtl->bossSlots[0].object, btlBossGetPakFile(2));
            break;

        case BTLENCOUNT_ELIZABETH:
            gBtl->bossSlots[0].object = btlFormationAllocState(BTLFORMATION_ALLOC_SHARED);
            btlFormationSetSlot(gBtl->bossSlots[0].object, btlBossGetPakFile(3));
            gBtl->bossSlots[1].object = btlFormationAllocState(BTLFORMATION_ALLOC_SHARED);
            btlFormationSetSlot(gBtl->bossSlots[1].object, btlBossGetPakFile(4));
            gBtl->bossSlots[2].object = btlFormationAllocState(BTLFORMATION_ALLOC_SHARED);
            btlFormationSetSlot(gBtl->bossSlots[2].object, btlBossGetPakFile(5));
            gBtl->bossSlots[3].object = btlFormationAllocState(BTLFORMATION_ALLOC_SHARED);
            btlFormationSetSlot(gBtl->bossSlots[3].object, btlBossGetPakFile(6));
            break;

        case BTLENCOUNT_METIS:
            gBtl->bossSlots[0].object = btlFormationAllocState(BTLFORMATION_ALLOC_SHARED);
            btlFormationSetSlot(gBtl->bossSlots[0].object, btlBossGetPakFile(3));
            gBtl->bossSlots[1].object = btlFormationAllocState(BTLFORMATION_ALLOC_SHARED);
            btlFormationSetSlot(gBtl->bossSlots[1].object, btlBossGetPakFile(4));
            gBtl->bossSlots[2].object = btlFormationAllocState(BTLFORMATION_ALLOC_SHARED);
            btlFormationSetSlot(gBtl->bossSlots[2].object, btlBossGetPakFile(5));
            break;

        case BTLENCOUNT_UNKNOWN_1B0:
            gBtl->bossSlots[0].object = btlFormationAllocState(BTLFORMATION_ALLOC_SHARED);
            btlFormationSetSlot(gBtl->bossSlots[0].object, btlBossGetPakFile(3));
            gBtl->bossSlots[1].object = btlFormationAllocState(BTLFORMATION_ALLOC_SHARED);
            btlFormationSetSlot(gBtl->bossSlots[1].object, btlBossGetPakFile(4));
            gBtl->bossSlots[2].object = btlFormationAllocState(BTLFORMATION_ALLOC_SHARED);
            btlFormationSetSlot(gBtl->bossSlots[2].object, btlBossGetPakFile(5));
            gBtl->bossSlots[3].object = btlFormationAllocState(BTLFORMATION_ALLOC_SHARED);
            btlFormationSetSlot(gBtl->bossSlots[3].object, btlBossGetPakFile(6));
            break;

        case BTLENCOUNT_AKIHIKO_KEN:
        case BTLENCOUNT_JUNPEI_KOROMARU:
        case BTLENCOUNT_YUKARI_MITSURU:
            gBtl->bossSlots[0].object = btlFormationAllocState(BTLFORMATION_ALLOC_SHARED);
            btlFormationSetSlot(gBtl->bossSlots[0].object, btlBossGetPakFile(4));
            gBtl->bossSlots[1].object = btlFormationAllocState(BTLFORMATION_ALLOC_SHARED);
            btlFormationSetSlot(gBtl->bossSlots[1].object, btlBossGetPakFile(5));
            gBtl->bossSlots[2].object = btlFormationAllocState(BTLFORMATION_ALLOC_SHARED);
            btlFormationSetSlot(gBtl->bossSlots[2].object, btlBossGetPakFile(6));
            break;

        case BTLENCOUNT_EREBUS:
            gBtl->bossSlots[0].object = btlFormationAllocState(BTLFORMATION_ALLOC_SHARED);
            btlFormationSetSlot(gBtl->bossSlots[0].object, btlBossGetPakFile(5));
            break;

        default:
            break;
    }
}

/* Release the boss formation states allocated for the encounter. */
// FUN_002f8460
void btlBossReleaseEncounterResources()
{
    u16 encounterId;

    encounterId = gBtl->startInfo.enmUnits->encountId;
    switch (encounterId)
    {
        case BTLENCOUNT_TAKAYA_JIN:
            btlFormationReleaseState(gBtl->bossSlots[0].object);
            gBtl->bossSlots[0].object = NULL;
            btlFormationReleaseState(gBtl->bossSlots[1].object);
            gBtl->bossSlots[1].object = NULL;
            btlFormationReleaseState(gBtl->bossSlots[2].object);
            gBtl->bossSlots[2].object = NULL;
            break;
        case BTLENCOUNT_CHIDORI:
            btlFormationReleaseState(gBtl->bossSlots[0].object);
            gBtl->bossSlots[0].object = NULL;
            btlFormationReleaseState(gBtl->bossSlots[1].object);
            gBtl->bossSlots[1].object = NULL;
            btlFormationReleaseState(gBtl->bossSlots[2].object);
            gBtl->bossSlots[2].object = NULL;
            break;
        case BTLENCOUNT_JIN:
            btlFormationReleaseState(gBtl->bossSlots[0].object);
            gBtl->bossSlots[0].object = NULL;
            btlFormationReleaseState(gBtl->bossSlots[1].object);
            gBtl->bossSlots[1].object = NULL;
            btlFormationReleaseState(gBtl->bossSlots[2].object);
            gBtl->bossSlots[2].object = NULL;
            break;
        case BTLENCOUNT_TAKAYA:
            btlFormationReleaseState(gBtl->bossSlots[0].object);
            gBtl->bossSlots[0].object = NULL;
            btlFormationReleaseState(gBtl->bossSlots[1].object);
            gBtl->bossSlots[1].object = NULL;
            btlFormationReleaseState(gBtl->bossSlots[2].object);
            gBtl->bossSlots[2].object = NULL;
            break;
        case BTLENCOUNT_NYX_AVATAR:
            btlFormationReleaseState(gBtl->bossSlots[0].object);
            gBtl->bossSlots[0].object = NULL;
            break;
        case BTLENCOUNT_NYX:
            btlFormationReleaseState(gBtl->bossSlots[0].object);
            gBtl->bossSlots[0].object = NULL;
            break;
        case BTLENCOUNT_ELIZABETH:
            btlFormationReleaseState(gBtl->bossSlots[0].object);
            gBtl->bossSlots[0].object = NULL;
            btlFormationReleaseState(gBtl->bossSlots[1].object);
            gBtl->bossSlots[1].object = NULL;
            btlFormationReleaseState(gBtl->bossSlots[2].object);
            gBtl->bossSlots[2].object = NULL;
            btlFormationReleaseState(gBtl->bossSlots[3].object);
            gBtl->bossSlots[3].object = NULL;
            break;
        case BTLENCOUNT_METIS:
            btlFormationReleaseState(gBtl->bossSlots[0].object);
            gBtl->bossSlots[0].object = NULL;
            btlFormationReleaseState(gBtl->bossSlots[1].object);
            gBtl->bossSlots[1].object = NULL;
            btlFormationReleaseState(gBtl->bossSlots[2].object);
            gBtl->bossSlots[2].object = NULL;
            break;
        case BTLENCOUNT_UNKNOWN_1B0:
            btlFormationReleaseState(gBtl->bossSlots[0].object);
            gBtl->bossSlots[0].object = NULL;
            btlFormationReleaseState(gBtl->bossSlots[1].object);
            gBtl->bossSlots[1].object = NULL;
            btlFormationReleaseState(gBtl->bossSlots[2].object);
            gBtl->bossSlots[2].object = NULL;
            btlFormationReleaseState(gBtl->bossSlots[3].object);
            gBtl->bossSlots[3].object = NULL;
            break;
        case BTLENCOUNT_AKIHIKO_KEN:
        case BTLENCOUNT_JUNPEI_KOROMARU:
        case BTLENCOUNT_YUKARI_MITSURU:
            btlFormationReleaseState(gBtl->bossSlots[0].object);
            gBtl->bossSlots[0].object = NULL;
            btlFormationReleaseState(gBtl->bossSlots[1].object);
            gBtl->bossSlots[1].object = NULL;
            btlFormationReleaseState(gBtl->bossSlots[2].object);
            gBtl->bossSlots[2].object = NULL;
            break;
        case BTLENCOUNT_EREBUS:
            btlFormationReleaseState(gBtl->bossSlots[0].object);
            gBtl->bossSlots[0].object = NULL;
            break;
        default:
            break;
    }
}



// FUN_002f8790
void btlBossReleasePak(void)
{
    if (gBtl->bossPakCdvd != NULL)
    {
        btlBossReleaseEncounterResources();
        H_Cdvd_Destroy(gBtl->bossPakCdvd);
        gBtl->bossPakCdvd = NULL;
    }
}

// FUN_002f87e0
void* btlBossGetPakFile(u16 index)
{
    u32 fileSize;

    return H_Cdvd_ArchiveGetFile(gBtl->bossPakCdvd, index, &fileSize);
}

// FUN_002f8810
void* btlBossGetFirstPakFile()
{
    u32 fileSize;

    return H_Cdvd_ArchiveGetFile(gBtl->bossPakCdvd, 0, &fileSize);
}




// FUN_002f8840
const BtlCameraStateEntry* btlBossGetCameraStateEntry(u16 cameraState)
{
    const BtlCameraStateEntry* entry;
    s16 bossCameraSet;

    if (!(gBtl->scriptFlags & BTL_SCRIPT_FLAG_BOSS_CAMERAS))
    {
        return NULL;
    }

    bossCameraSet = gBtl->bossCameraSet;
    entry = &gBtlBossCameraStateEntries[bossCameraSet][cameraState];

    if (entry->init == NULL && entry->update == NULL)
    {
        return NULL;
    }

    return entry;
}

/* measured: btlBossHasPartnerUnit nd 83 -> 0 with opt_loop_invariants on; btlBossUnitIsBoss and btlBossGetUnitPositionOverride are unchanged without it. */
#pragma push
#pragma opt_loop_invariants on

/* Retail expands both searches inline: each `return` inside the loop is an assignment to the u8 result slot (daddiu)
 * and a jump to the end of the expansion, not to the function epilogue. */
static inline u8 btlBossEc1a0HasPartnerUnit()
{
    BtlUnit* unit;

    for (unit = gBtl->unitLists[UNIT_GENUS_EC].head; unit != NULL; unit = unit->next)
    {
        switch (unit->charId)
        {
            /* retail compares charId against 0x100 (beq to the loop step, like the default); dropping the label is nd 198 */
            case CHAR_PRIESTESS:
            default:
                break;
            case CHAR_MUTTERING_TIARA_113:
            case CHAR_MUTTERING_TIARA_114:
                return 1;
        }
    }
    return 0;
}

/* Choose the Chariot/Justice camera variant from the first matching in-battle enemy: 1 for Chariot or Justice, 0
 * for character 0x115 or no match. */
static inline u8 btlBossEc1a4HasPartnerUnit()
{
    BtlUnit* unit;

    for (unit = gBtl->unitLists[UNIT_GENUS_EC].head; unit != NULL; unit = unit->next)
    {
        switch (unit->charId)
        {
            case CHAR_115:
                if (unit->flags3 & BTLUNIT_FLAG3_IN_BATTLE)
                {
                    return 0;
                }
                break;
            case CHAR_CHARIOT:
            case CHAR_JUSTICE:
                if (unit->flags3 & BTLUNIT_FLAG3_IN_BATTLE)
                {
                    return 1;
                }
                break;
            default:
                break;
        }
    }
    return 0;
}

// Provisional name: the Fortune/Strength (1A6) and Hanged Man branches are read as 'partner' by analogy with btlBossEc1a0HasPartnerUnit / btlBossEc1a4HasPartnerUnit; the boss camera is the only caller
// FUN_002f88c0
u8 btlBossHasPartnerUnit(void)
{
    u16 encounterId;

    encounterId = btlBossGetEncounterId();
    switch (encounterId)
    {
        case BTLENCOUNT_PRIESTESS:
            return btlBossEc1a0HasPartnerUnit();
        case BTLENCOUNT_CHARIOT_JUSTICE:
            return btlBossEc1a4HasPartnerUnit();
        case BTLENCOUNT_FORTUNE_STRENGTH:
            return btlBoss1A6IsStrengthAlive() != 1;
        case BTLENCOUNT_HANGED_MAN:
            return gBtl->bossFlag == 1;
        default:
            return 0;
    }
}
#pragma pop

/* Whether the unit is a boss unit of the current encounter. */
// FUN_002f8a40
u32 btlBossUnitIsBoss(BtlUnit* unit)
{
    u32 result;
    u32 isBoss;
    u16 encounterId;

    encounterId = btlBossGetEncounterId();
    switch (encounterId)
    {
        case BTLENCOUNT_COWARDLY_MAYA:
            result = 0;
            break;
        case BTLENCOUNT_PRIESTESS:
            if (unit->genus != UNIT_GENUS_EC)
            {
                isBoss = 0;
            }
            else
            {
                switch (unit->charId)
                {
                    case CHAR_PRIESTESS:
                        isBoss = 1;
                        break;
                    default:
                        isBoss = 0;
                        break;
                }
            }
            result = isBoss;
            break;
        case BTLENCOUNT_EMPRESS_EMPEROR:
            if (unit->genus != UNIT_GENUS_EC)
            {
                isBoss = 0;
            }
            else
            {
                switch (unit->charId)
                {
                    case CHAR_EMPRESS:
                    case CHAR_EMPEROR:
                        isBoss = 1;
                        break;
                    default:
                        isBoss = 0;
                        break;
                }
            }
            result = isBoss;
            break;
        case BTLENCOUNT_HIEROPHANT:
            if (unit->genus != UNIT_GENUS_EC)
            {
                isBoss = 0;
            }
            else
            {
                switch (unit->charId)
                {
                    case CHAR_HIEROPHANT:
                        isBoss = 1;
                        break;
                    default:
                        isBoss = 0;
                        break;
                }
            }
            result = isBoss;
            break;
        case BTLENCOUNT_LOVERS:
            if (unit->genus != UNIT_GENUS_EC)
            {
                isBoss = 0;
            }
            else
            {
                switch (unit->charId)
                {
                    case CHAR_LOVERS:
                        isBoss = 1;
                        break;
                    default:
                        isBoss = 0;
                        break;
                }
            }
            result = isBoss;
            break;
        case BTLENCOUNT_CHARIOT_JUSTICE:
            if (unit->genus != UNIT_GENUS_EC)
            {
                isBoss = 0;
            }
            else
            {
                switch (unit->charId)
                {
                    case CHAR_115:
                    case CHAR_CHARIOT:
                    case CHAR_JUSTICE:
                        isBoss = 1;
                        break;
                    default:
                        isBoss = 0;
                        break;
                }
            }
            result = isBoss;
            break;
        case BTLENCOUNT_HERMIT:
            if (unit->genus != UNIT_GENUS_EC)
            {
                isBoss = 0;
            }
            else
            {
                switch (unit->charId)
                {
                    case CHAR_HERMIT:
                        isBoss = 1;
                        break;
                    default:
                        isBoss = 0;
                        break;
                }
            }
            result = isBoss;
            break;
        case BTLENCOUNT_FORTUNE_STRENGTH:
            if (unit->genus != UNIT_GENUS_EC)
            {
                isBoss = 0;
            }
            else
            {
                switch (unit->charId)
                {
                    case CHAR_STRENGTH:
                        isBoss = 1;
                        break;
                    default:
                        isBoss = 0;
                        break;
                }
            }
            result = isBoss;
            break;
        case BTLENCOUNT_TAKAYA_JIN:
            result = 0;
            break;
        case BTLENCOUNT_HANGED_MAN:
            if (unit->genus != UNIT_GENUS_EC)
            {
                isBoss = 0;
            }
            else
            {
                switch (unit->charId)
                {
                    case CHAR_HANGED_MAN:
                        isBoss = 1;
                        break;
                    default:
                        isBoss = 0;
                        break;
                }
            }
            result = isBoss;
            break;
        case BTLENCOUNT_CHIDORI:
            result = 0;
            break;
        case BTLENCOUNT_JIN:
            result = 0;
            break;
        case BTLENCOUNT_TAKAYA:
            result = 0;
            break;
        case BTLENCOUNT_NYX_AVATAR:
            result = unit->genus == UNIT_GENUS_EC;
            break;
        case BTLENCOUNT_NYX:
            if (unit->genus != UNIT_GENUS_EC)
            {
                isBoss = 0;
            }
            else
            {
                switch (unit->charId)
                {
                    case CHAR_NYX:
                        isBoss = 1;
                        break;
                    default:
                        isBoss = 0;
                        break;
                }
            }
            result = isBoss;
            break;
        case BTLENCOUNT_ELIZABETH:
            result = 0;
            break;
        case BTLENCOUNT_METIS:
        case BTLENCOUNT_UNKNOWN_1B0:
        case BTLENCOUNT_AKIHIKO_KEN:
        case BTLENCOUNT_JUNPEI_KOROMARU:
        case BTLENCOUNT_YUKARI_MITSURU:
            result = 0;
            break;
        case BTLENCOUNT_EREBUS:
            result = unit->genus == UNIT_GENUS_EC;
            break;
        default:
            result = 0;
            break;
    }
    return result;
}

// Provisional name: run: returns 0 in all 16 forced encounters that ran (0x1a0-0x1ae, 0x1c8), 80+ calls; the body is a stub returning 0 (both arguments unused), so the 'unit position override' word is only the caller's reading (btlUnitGetHomeAndFocus tests != 1) and a run cannot show more
// FUN_002f8ea0
u32 btlBossGetUnitPositionOverride(BtlUnit* unit, RwV3d* target)
{
    (void)unit;
    (void)target;
    return 0;
}

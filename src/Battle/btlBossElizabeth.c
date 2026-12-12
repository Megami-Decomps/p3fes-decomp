#include "rw/std/math.h"
#include "Battle/btlFormation.h"
#include "Battle/btlBoss.h"
#include "include_asm.h"
#include "Battle/btlAction.h"
#include "Battle/btlUnit.h"
#include "Battle/btlVoice.h"
#include "Battle/btlCamera.h"
#include "Kosaka/k_assert.h"
#include "Battle/battle.h"
#include "Battle/btlOrder.h"
#include "Graphics/Model/mdlManager.h"
#include "h_cdvd.h"
#include "Script/scrScriptProcess.h"
#include "Script/scr.h"
#include "Battle/btlAIScript.h"
#include "dds3Process.h"
#include "rw/rwcore.h"
#include "Battle/btlBossTwinTypes.h"
#include "Main/Battle/Data/datCalc.h"
#include "Kernel/Kwln/kwln.h"
#include "Main/Battle/Panel/bp_root.h"
#include "Battle/btlBossElizabeth.h"
#include "Main/Battle/Data/datPersona.h"
#include "itfMesManager.h"
#include "Main/Battle/Data/datUnit.h"
#include "GameIds/charIds.h"
#include "pcId.h"
#include "GameIds/encountIds.h"
#include "GameIds/personaIds.h"
#include "GameIds/skillIds.h"
#include "Battle/btlPacket.h"
#include "Main/Battle/Data/datBuffIds.h"


/* Recovered battle-misc support prelude */
/* The Elizabeth call at 0x002fd258 passes only the two unit pointers. */
/* The view this file has of datCalcGetBuffLevel (datCalc.c, where it returns s8): retail tests its raw result at 002fbfcc
 * (jal; bnez v0) and narrows it itself where it wants the sign (dsll32/dsra32 24 at 002fbf94 and in btlBossGetAttackFormation).
 * With the s8 prototype both tests are sign-extended (measured: two extra instructions at 002fbfcc). */
s32 datCalcGetBuffLevel(DatUnit* unit, u32 buffIndex);
/* Single-precision. Left implicitly declared these promoted their float
   argument to double, emitting fptodp calls retail does not make. */

/* Absolute vtable aliases preserve the retail address materialization. */
/* W442: btlBossStartScriptProcedure indexes the battle work block through its own extern
 * declaration of the same object; that separate declaration is what reproduces
 * retail's relocation there. Measured nd 200 -> 62 at 448/448B. */
extern void* FUN_004e3630(void);

extern u32 btlBossVoiceScene1B4Update(BtlAction* action);
extern void btlTargetRemoveUnitObstacle(BtlUnit* unit);
typedef struct BtlBossAnimRecord
{
    u16 pad_0000;
    BtlActorGeometry bounds;
} BtlBossAnimRecord;
extern BtlActorGeometry gBtlBossGeometryChar10dFlagged;
extern BtlActorGeometry gBtlBossGeometryChar0f1Alt;
extern BtlBossAnimRecord* gBtlBossAnimRecords;

static inline u16 btlBossGetEncounterId()
{
    return gBtl->startInfo.enmUnits->encountId;
}
static inline BtlUnit* btlBossGetEnemyHead()
{
    return gBtl->unitLists[UNIT_GENUS_EC].head;
}
static inline u32 btlBossCreateModePacket(u16 archiveIndex)
{
    void* object;
    void* file;
    BtlAction* work;
    void* generated;
    u32 fileSize;
    BtlUnit* unit;

    object = btlFormationAllocState(0);
    file = H_Cdvd_ArchiveGetFile(gBtl->bossPakCdvd, archiveIndex, &fileSize);
    btlFormationCopyRecord(object, file);
    work = gBtl->actionList.head;
    unit = work->unit;
    generated = btlFormationCreatePacket(object, unit, unit, 0, 0x200);
    btlPacketRegister(generated, BTLPACKET_TYPE_3D);
    btlFormationReleaseState(object);
    return 1;
}
static inline BtlActorGeometry* btlBossGetSpecialAnim1A8(BtlUnit* unit)
{
    if (unit->genus != UNIT_GENUS_EC)
    {
        return NULL;
    }
    if (unit->charId != CHAR_HANGED_MAN)
    {
        return NULL;
    }
    if (gBtl->bossFlag == 1)
    {
        return &gBtlBossGeometryChar10dFlagged;
    }
    return NULL;
}
static inline BtlActorGeometry* btlBossGetSpecialAnim1B4(BtlUnit* unit)
{
    u32 resource;

    if (unit->genus != UNIT_GENUS_EC)
    {
        return NULL;
    }
    if (unit->charId != CHAR_EREBUS)
    {
        return NULL;
    }
    resource = btlBossGetEncounterId() == BTLENCOUNT_EREBUS
        ? gBtl->bossSlots[1].value
        : 0;
    if (resource == 1)
    {
        return &gBtlBossGeometryChar0f1Alt;
    }
    return NULL;
}

/* Defeat checks for encounters 0x1a4 and 0x1b4: 0 once one of the listed boss units is down (FUN_0030b5a0 == 0).
 * Encounters 0x1a0 and 0x1a8 call the out-of-line counterparts btlBossCheck1A0 / btlBossCheck1A8; these two are inlined
 * into btlBossCheckDefeat, whose early "return 0" jumps to the shared copy-to-result block (docs/matching-levers.md C.5). */
static inline u32 btlBossCheck1A4(void)
{
    BtlUnit* unit;

    for (unit = gBtl->unitLists[UNIT_GENUS_EC].head; unit != NULL; unit = unit->next)
    {
        switch (unit->charId)
        {
        case CHAR_CHARIOT:
        case CHAR_JUSTICE:
            if (datCalcIsDead(unit->datUnit, 0) == 0)
            {
                return 0;
            }
            break;
        default:
            break;
        }
    }
    return 1;
}

static inline u32 btlBossCheck1B4(void)
{
    BtlUnit* unit;

    for (unit = gBtl->unitLists[UNIT_GENUS_EC].head; unit != NULL; unit = unit->next)
    {
        switch (unit->charId)
        {
        case CHAR_EREBUS:
            if (datCalcIsDead(unit->datUnit, 0) == 0)
            {
                return 0;
            }
            break;
        default:
            break;
        }
    }
    return 1;
}

/* Removing this worsens btlBossHasPartnerUnit (nd2 -> nd85) - measured W161. */
// FUN_002F8EB0
s16 btlBossGetAttackAnimationByElement(BtlUnit* unit, s16 index)
{
    s8 value;
    u16 result;
    switch (btlBossGetEncounterId())
    {
        case BTLENCOUNT_ELIZABETH:
            if (unit->genus != UNIT_GENUS_EC)
            {
                result = -1;
            }
            else if (unit->charId != CHAR_ELIZABETH)
            {
                result = -1;
            }
            else
            {
                K_ASSERT(index < 0x1d0, 417);
                value = gDatSkillAttrTable[index].attr;
                switch (value)
                {
                    case 0:
                        result = 4;
                        break;
                    case 1:
                        result = 5;
                        break;
                    case 2:
                        result = 6;
                        break;
                    default:
                        result = -1;
                        break;
                }
            }
            return result;
        default:
            return -1;
    }
}

#pragma opt_loop_invariants reset
typedef struct BossSkillAnimationRow {
    u16 commands[4];
} BossSkillAnimationRow;

extern const BossSkillAnimationRow* gBossCommandAnimRows; /* 007CE4A4: command rows for unit IDs 0x95..0x9c. */

/* Measured: hoist the command comparison and slot constants out of the row scan (nd 174 without). */
#pragma push
#pragma opt_loop_invariants on
// Provisional name: the override branches are taken only in encounters that crash in this setup (0x1af-0x1b4)
// FUN_002F8FD0
s16 btlBossGetCommandAnimation(BtlUnit* unit, s16 command)
{
    Battle* battle = gBtl;
    u16 animation;
    u16 unitId;

    switch (battle->startInfo.enmUnits->encountId) {
    case BTLENCOUNT_EMPRESS_EMPEROR:
        if (unit->genus != UNIT_GENUS_EC) {
            animation = (u16)-1;
        } else if (command != SKILL_PARADIGM_SHIFT) {
            animation = (u16)-1;
        } else {
            switch (unit->charId) {
            case CHAR_EMPRESS:
            case CHAR_EMPEROR:
                animation = 0x17;
                break;
            default:
                animation = (u16)-1;
                break;
            }
        }
        return (s16)animation;
    case BTLENCOUNT_HIEROPHANT:
        if (unit->genus != UNIT_GENUS_EC) {
            animation = (u16)-1;
        } else if (command != SKILL_PROPHECY_OF_RUIN) {
            animation = (u16)-1;
        } else {
            switch (unit->charId) {
            case CHAR_HIEROPHANT:
                animation = 0x17;
                break;
            default:
                animation = (u16)-1;
                break;
            }
        }
        return (s16)animation;
    case BTLENCOUNT_LOVERS:
        if (unit->genus != UNIT_GENUS_EC) {
            animation = (u16)-1;
        } else {
            switch (unit->charId) {
            case CHAR_LOVERS:
                if (btlSkillIsPhysical(command) != 0) {
                    animation = 0x18;
                    break;
                }
            default:
                animation = (u16)-1;
                break;
            }
        }
        return (s16)animation;
    case BTLENCOUNT_HERMIT:
        if (unit->genus != UNIT_GENUS_EC) {
            animation = (u16)-1;
        } else {
            switch (unit->charId) {
            case CHAR_HERMIT:
                if (command == SKILL_CHARGE) {
                    animation = 0x17;
                    break;
                }
                if (command == SKILL_GIGA_SPARK) {
                    animation = 0x19;
                    break;
                }
            default:
                animation = (u16)-1;
                break;
            }
        }
        return (s16)animation;
    case BTLENCOUNT_FORTUNE_STRENGTH:
        if (unit->genus != UNIT_GENUS_EC) {
            animation = (u16)-1;
        } else {
            if (unit->charId != CHAR_STRENGTH) {
                goto invalidSkill; /* shared exit: typed early return nd 12; combined test -2 words, nested switch +4. */
            }
            switch (command) {
            case SKILL_SWIFT_STRIKE:
            case SKILL_HEAT_WAVE:
            case SKILL_AKASHA_ARTS:
            case SKILL_BLADE_OF_FURY:
            case SKILL_DEATHBOUND:
            case SKILL_PRALAYA:
            case SKILL_ARROW_RAIN:
            case SKILL_MYRIAD_ARROWS:
            case SKILL_VORPAL_BLADE:
                animation = 0x18;
                break;
            default:
            invalidSkill: /* Retail joins failures from 002F926C and 002F92E8 at 002F92FC. */
                animation = (u16)-1;
                break;
            }
        }
        return (s16)animation;
    case BTLENCOUNT_HANGED_MAN:
        if (unit->genus != UNIT_GENUS_EC) {
            animation = (u16)-1;
        } else {
            switch (unit->charId) {
            case CHAR_HANGED_MAN:
                if (command == SKILL_ARMED_AND_READY) {
                    if (battle->bossFlag == 0) {
                        animation = 7;
                    } else {
                        animation = 0x15;
                    }
                    break;
                }
            default:
                animation = (u16)-1;
                break;
            }
        }
        return (s16)animation;
    case BTLENCOUNT_EREBUS:
        if (unit->genus != UNIT_GENUS_EC) {
            animation = (u16)-1;
        } else if (unit->charId != CHAR_EREBUS) {
            animation = (u16)-1;
        } else {
            switch (command) {
            case SKILL_PRIMAL_DARKNESS:
            case SKILL_PRIMAL_DARKNESS_127:
            case SKILL_PRIMAL_DARKNESS_128:
            case SKILL_DARK_EMBRACE:
                animation = 0;
                break;
            default:
                animation = (u16)-1;
                break;
            }
        }
        return (s16)animation;
    default:
        if (unit->genus == UNIT_GENUS_EC) {
            unitId = unit->charId;
            switch (unitId) {
            case CHAR_BRONZE_DICE:
            case CHAR_IRON_DICE:
            case CHAR_SILVER_DICE:
            case CHAR_PLATINUM_DICE:
            case CHAR_MIND_DICE:
            case CHAR_CURSE_DICE:
            case CHAR_DEATH_DICE:
            case CHAR_RECKONING_DICE:
            {
                u32 row = (u16)(unitId - 0x95);
                u16 index = 0;
                for (; index < 4; index++) {
                    if (command == gBossCommandAnimRows[row].commands[index]) {
                        switch (index) {
                        case 0: return 4;
                        case 1: return 7;
                        case 2: return 0x17;
                        case 3: return 0x18;
                        }
                    }
                }
                return 7;
            }
            }
        }
        return -1;
    }
}
#pragma pop

/* Boss override: the animation state for the Hermit / Hanged Man. */
// Provisional name: the override branches are taken only in encounters that crash in this setup (0x1af-0x1b4)
// FUN_002F9560
s16 btlBossGetStateAnimation(BtlUnit* unit, u16* flags)
{
    s16 result;
    u16 encounterId;
    void* resource;
    encounterId = btlBossGetEncounterId();
    switch (encounterId)
    {
        case BTLENCOUNT_HERMIT:
            if (unit->genus != UNIT_GENUS_EC)
            {
                result = -1;
            }
            else if (unit->charId != CHAR_HERMIT)
            {
                result = -1;
            }
            else if (flags[1] == 0x17)
            {
                result = 0;
            }
            else
            {
                resource = encounterId == BTLENCOUNT_HERMIT
                    ? gBtl->bossSlots[0].object
                    : NULL;
                if (resource != NULL)
                {
                    result = 0xc;
                }
                else
                {
                    result = -1;
                }
            }
            return result;
        case BTLENCOUNT_HANGED_MAN:
            if (unit->genus != UNIT_GENUS_EC)
            {
                result = -1;
            }
            else if (unit->charId != CHAR_HANGED_MAN)
            {
                result = -1;
            }
            else if (flags[1] == 0x19)
            {
                result = 0;
            }
            else
            {
                result = -1;
            }
            return result;
        default:
            return -1;
    }
}

// FUN_002F9690
s16 btlBossGetEnemySkillLeadBlendFrames(BtlUnit* unit)
{
    u16 encounterId;
    encounterId = btlBossGetEncounterId();
    switch (encounterId)
    {
        case BTLENCOUNT_METIS:
        case BTLENCOUNT_UNKNOWN_1B0:
        case BTLENCOUNT_AKIHIKO_KEN:
        case BTLENCOUNT_JUNPEI_KOROMARU:
        case BTLENCOUNT_YUKARI_MITSURU:
            if (unit->genus == UNIT_GENUS_EC)
            {
                return 0;
            }
            break;
        default:
            break;
    }
    return -1;
}

/* W373 pragma sweep nd/obj: base 879/1300; singles LI=874/1296 LT=879/1300 CS=938/1428(over) PR=884/1300 SR=879/1300 DA=884/1308; retain LI on. */
// FUN_002F9710
void btlBossInitLoadPakPacket(void* work)
{
    u16 encountId;
    encountId = gBtl->startInfo.enmUnits->encountId;
    switch (encountId)
    {
    case BTLENCOUNT_COWARDLY_MAYA:
        gBtl->bossPakCdvd = H_Cdvd_Request("snd_benc/boss/e1C8.pak", HCDVD_FILEARCHIVE);
        break;
    case BTLENCOUNT_PRIESTESS:
        gBtl->bossPakCdvd = H_Cdvd_Request("snd_benc/boss/e1A0.pak", HCDVD_FILEARCHIVE);
        break;
    case BTLENCOUNT_EMPRESS_EMPEROR:
        gBtl->bossPakCdvd = H_Cdvd_Request("snd_benc/boss/e1A1.pak", HCDVD_FILEARCHIVE);
        break;
    case BTLENCOUNT_HIEROPHANT:
        gBtl->bossPakCdvd = H_Cdvd_Request("snd_benc/boss/e1A2.pak", HCDVD_FILEARCHIVE);
        break;
    case BTLENCOUNT_LOVERS:
        gBtl->bossPakCdvd = H_Cdvd_Request("snd_benc/boss/e1A3.pak", HCDVD_FILEARCHIVE);
        break;
    case BTLENCOUNT_CHARIOT_JUSTICE:
        gBtl->bossPakCdvd = H_Cdvd_Request("snd_benc/boss/e1A4.pak", HCDVD_FILEARCHIVE);
        break;
    case BTLENCOUNT_HERMIT:
        gBtl->bossPakCdvd = H_Cdvd_Request("snd_benc/boss/e1A5.pak", HCDVD_FILEARCHIVE);
        break;
    case BTLENCOUNT_FORTUNE_STRENGTH:
        gBtl->bossPakCdvd = H_Cdvd_Request("snd_benc/boss/e1A6.pak", HCDVD_FILEARCHIVE);
        break;
    case BTLENCOUNT_TAKAYA_JIN:
        gBtl->bossPakCdvd = H_Cdvd_Request("snd_benc/boss/e1A7.pak", HCDVD_FILEARCHIVE);
        break;
    case BTLENCOUNT_HANGED_MAN:
        gBtl->bossPakCdvd = H_Cdvd_Request("snd_benc/boss/e1A8.pak", HCDVD_FILEARCHIVE);
        break;
    case BTLENCOUNT_CHIDORI:
        gBtl->bossPakCdvd = H_Cdvd_Request("snd_benc/boss/e1A9.pak", HCDVD_FILEARCHIVE);
        break;
    case BTLENCOUNT_JIN:
        gBtl->bossPakCdvd = H_Cdvd_Request("snd_benc/boss/e1AA.pak", HCDVD_FILEARCHIVE);
        break;
    case BTLENCOUNT_TAKAYA:
        gBtl->bossPakCdvd = H_Cdvd_Request("snd_benc/boss/e1AB.pak", HCDVD_FILEARCHIVE);
        break;
    case BTLENCOUNT_NYX_AVATAR:
        gBtl->bossPakCdvd = H_Cdvd_Request("snd_benc/boss/e1AC.pak", HCDVD_FILEARCHIVE);
        break;
    case BTLENCOUNT_NYX:
        gBtl->bossPakCdvd = H_Cdvd_Request("snd_benc/boss/e1AD.pak", HCDVD_FILEARCHIVE);
        break;
    case BTLENCOUNT_ELIZABETH:
        gBtl->bossPakCdvd = H_Cdvd_Request("snd_benc/boss/e1AE.pak", HCDVD_FILEARCHIVE);
        break;
    case BTLENCOUNT_METIS:
        gBtl->bossPakCdvd = H_Cdvd_Request("snd_benc/boss/e1AF.pak", HCDVD_FILEARCHIVE);
        break;
    case BTLENCOUNT_UNKNOWN_1B0:
        gBtl->bossPakCdvd = H_Cdvd_Request("snd_benc/boss/e1B0.pak", HCDVD_FILEARCHIVE);
        break;
    case BTLENCOUNT_AKIHIKO_KEN:
        gBtl->bossPakCdvd = H_Cdvd_Request("snd_benc/boss/e1B1.pak", HCDVD_FILEARCHIVE);
        break;
    case BTLENCOUNT_JUNPEI_KOROMARU:
        gBtl->bossPakCdvd = H_Cdvd_Request("snd_benc/boss/e1B2.pak", HCDVD_FILEARCHIVE);
        break;
    case BTLENCOUNT_YUKARI_MITSURU:
        gBtl->bossPakCdvd = H_Cdvd_Request("snd_benc/boss/e1B3.pak", HCDVD_FILEARCHIVE);
        break;
    case BTLENCOUNT_EREBUS:
        gBtl->bossPakCdvd = H_Cdvd_Request("snd_benc/boss/e1B4.pak", HCDVD_FILEARCHIVE);
        break;
    default:
        break;
    }
}

// FUN_002f9b60
u32 btlBossUpdateLoadPakPacket(void* work)
{
    if (gBtl->bossPakCdvd == NULL)
    {
        return 1;
    }

    if (H_Cdvd_IsFileLoaded(gBtl->bossPakCdvd))
    {
        btlBossInitEncounterResources();

        return 1;
    }

    return 0;
}

// FUN_002f9bc0
BtlPacket* btlBossCreateLoadPakPacket(void)
{
    BtlPacket* packet;

    packet = btlPacketCreate(BTLBOSS_PACKET_LOADPAK, 0);

    packet->flags &= ~(1 << 0);
    packet->initFunc = btlBossInitLoadPakPacket;
    packet->updateFunc = btlBossUpdateLoadPakPacket;

    return packet;
}


/* Marks the boss units of an encounter when their action is created: flag bits on the unit, the persona of the three
 * encounters that summon one, or the encounter's own routine. Each arm reads the unit after the action's flag test and
 * picks the boss with a switch on its id (retail: beq, b at 002f9c7c). The three persona arms test the id twice. */
// FUN_002f9c10
u32 btlBossOnActionCreate(BtlAction* action)
{
    switch (btlBossGetEncounterId())
    {
        case BTLENCOUNT_PRIESTESS:
            if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)
            {
                BtlUnit* unit = action->unit;
                if (unit->genus == UNIT_GENUS_EC)
                {
                    switch (unit->charId)
                    {
                        case CHAR_PRIESTESS:
                            unit->flags3 |= BTLUNIT_FLAG3_SKIP_DEATH_FADE;
                            unit->flags3 |= BTLUNIT_FLAG3_UNK40;
                            unit->flags3 |= BTLUNIT_FLAG3_UNK400;
                            break;
                    }
                }
            }
            return 1;
        case BTLENCOUNT_EMPRESS_EMPEROR:
            if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)
            {
                BtlUnit* unit = action->unit;
                if (unit->genus == UNIT_GENUS_EC)
                {
                    switch (unit->charId)
                    {
                        case CHAR_EMPRESS:
                        case CHAR_EMPEROR:
                            *(u16*)unit->datUnit |= 0x40;
                            unit->flags3 |= BTLUNIT_FLAG3_SKIP_DEATH_FADE;
                            break;
                    }
                }
            }
            return 1;
        case BTLENCOUNT_HIEROPHANT:
            if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)
            {
                BtlUnit* unit = action->unit;
                if (unit->genus == UNIT_GENUS_EC)
                {
                    switch (unit->charId)
                    {
                        case CHAR_HIEROPHANT:
                            unit->flags3 |= BTLUNIT_FLAG3_SKIP_DEATH_FADE;
                            unit->flags3 |= BTLUNIT_FLAG3_UNK40;
                            unit->flags3 |= BTLUNIT_FLAG3_UNK400;
                            break;
                    }
                }
            }
            return 1;
        case BTLENCOUNT_LOVERS:
            if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)
            {
                BtlUnit* unit = action->unit;
                if (unit->genus == UNIT_GENUS_EC)
                {
                    switch (unit->charId)
                    {
                        case CHAR_LOVERS:
                            unit->flags3 |= BTLUNIT_FLAG3_SKIP_DEATH_FADE;
                            unit->flags3 |= BTLUNIT_FLAG3_UNK40;
                            unit->flags3 |= BTLUNIT_FLAG3_UNK400;
                            break;
                    }
                }
            }
            return 1;
        case BTLENCOUNT_CHARIOT_JUSTICE:
            btlBossOnActionCreate1A4(action);
            return 1;
        case BTLENCOUNT_HERMIT:
            if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)
            {
                BtlUnit* unit = action->unit;
                if (unit->genus == UNIT_GENUS_EC)
                {
                    switch (unit->charId)
                    {
                        case CHAR_HERMIT:
                            unit->flags3 |= BTLUNIT_FLAG3_SKIP_DEATH_FADE;
                            unit->flags3 |= BTLUNIT_FLAG3_UNK40;
                            unit->flags3 |= BTLUNIT_FLAG3_UNK400;
                            break;
                    }
                }
            }
            return 1;
        case BTLENCOUNT_FORTUNE_STRENGTH:
            if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)
            {
                BtlUnit* unit = action->unit;
                if (unit->genus == UNIT_GENUS_EC)
                {
                    switch (unit->charId)
                    {
                        case CHAR_FORTUNE:
                        case CHAR_STRENGTH:
                            *(u16*)unit->datUnit |= 0x40;
                            unit->flags3 |= BTLUNIT_FLAG3_SKIP_DEATH_FADE;
                            break;
                    }
                }
            }
            return 1;
        case BTLENCOUNT_TAKAYA_JIN:
            btlBossOnActionCreate1A7(action);
            return 1;
        case BTLENCOUNT_HANGED_MAN:
            if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)
            {
                BtlUnit* unit = action->unit;
                if (unit->genus == UNIT_GENUS_EC)
                {
                    switch (unit->charId)
                    {
                        case CHAR_HANGED_MAN:
                            action->activeFlags &= ~BTLACTION_ACTIVE_IN_BATTLE;
                            unit->flags3 |= BTLUNIT_FLAG3_SKIP_DEATH_FADE;
                            unit->flags3 |= BTLUNIT_FLAG3_UNK40;
                            unit->flags3 |= BTLUNIT_FLAG3_UNK400;
                            break;
                        case CHAR_STATUE:
                        case CHAR_STATUE_117:
                        case CHAR_STATUE_118:
                            *(u16*)unit->datUnit |= 0x40;
                            unit->flags3 |= BTLUNIT_FLAG3_SKIP_DEATH_FADE;
                            break;
                    }
                }
            }
            return 1;
        case BTLENCOUNT_CHIDORI:
            if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)
            {
                BtlUnit* unit = action->unit;
                if (unit->genus == UNIT_GENUS_EC)
                {
                    switch (unit->charId)
                    {
                        case CHAR_CHIDORI:
                            action->activeFlags |= BTLACTION_ACTIVE_HAS_PERSONA;
                            unit->flags3 |= BTLUNIT_FLAG3_SKIP_DEATH_FADE;
                            unit->flags3 |= BTLUNIT_FLAG3_UNK40;
                            unit->flags3 |= BTLUNIT_FLAG3_USE_REACTION_22;
                            break;
                    }
                    switch (unit->charId)
                    {
                        case CHAR_CHIDORI:
                            btlUnitInitPersona(unit, PERSONA_MEDEA);
                            break;
                    }
                }
            }
            break;
        case BTLENCOUNT_JIN:
            if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)
            {
                BtlUnit* unit = action->unit;
                if (unit->genus == UNIT_GENUS_EC)
                {
                    switch (unit->charId)
                    {
                        case CHAR_JIN_10F:
                            action->activeFlags |= BTLACTION_ACTIVE_HAS_PERSONA;
                            unit->flags3 |= BTLUNIT_FLAG3_SKIP_DEATH_FADE;
                            unit->flags3 |= BTLUNIT_FLAG3_UNK40;
                            unit->flags3 |= BTLUNIT_FLAG3_USE_REACTION_22;
                            break;
                    }
                    switch (unit->charId)
                    {
                        case CHAR_JIN_10F:
                            btlUnitInitPersona(unit, PERSONA_MOROS);
                            break;
                    }
                }
            }
            break;
        case BTLENCOUNT_TAKAYA:
            if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)
            {
                BtlUnit* unit = action->unit;
                if (unit->genus == UNIT_GENUS_EC)
                {
                    switch (unit->charId)
                    {
                        case CHAR_TAKAYA_110:
                            action->activeFlags |= BTLACTION_ACTIVE_HAS_PERSONA;
                            unit->flags3 |= BTLUNIT_FLAG3_SKIP_DEATH_FADE;
                            unit->flags3 |= BTLUNIT_FLAG3_UNK40;
                            unit->flags3 |= BTLUNIT_FLAG3_USE_REACTION_22;
                            break;
                    }
                    switch (unit->charId)
                    {
                        case CHAR_TAKAYA_110:
                            btlUnitInitPersona(unit, PERSONA_HYPNOS);
                            break;
                    }
                }
            }
            break;
        case BTLENCOUNT_NYX_AVATAR:
            if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)
            {
                BtlUnit* unit = action->unit;
                if (unit->genus == UNIT_GENUS_EC)
                {
                    switch (unit->charId)
                    {
                        case CHAR_NYX_AVATAR:
                            unit->flags3 |= BTLUNIT_FLAG3_SKIP_DEATH_FADE;
                            unit->flags3 |= BTLUNIT_FLAG3_UNK40;
                            *(u16*)unit->datUnit |= 0x40;
                            unit->flags3 |= BTLUNIT_FLAG3_UNK400;
                            btlOrderAddAction(action);
                            break;
                    }
                }
            }
            return 1;
        case BTLENCOUNT_NYX:
            btlBossOnActionCreate1AD(action);
            return 1;
        case BTLENCOUNT_ELIZABETH:
            btlBossOnActionCreate1AE(action);
            return 1;
        case BTLENCOUNT_METIS:
            btlBossOnActionCreate1AF(action);
            break;
        case BTLENCOUNT_UNKNOWN_1B0:
            btlBossOnActionCreate1B0(action);
            break;
        case BTLENCOUNT_AKIHIKO_KEN:
        case BTLENCOUNT_JUNPEI_KOROMARU:
        case BTLENCOUNT_YUKARI_MITSURU:
            btlBossOnActionCreate1B1To1B3(action);
            break;
        case BTLENCOUNT_EREBUS:
            btlBossOnActionCreate1B4(action);
            break;
    }
    return 0;
}

/* Boss placement dispatcher: switches on the encounter id (Cowardly Maya, Priestess, Empress + Emperor, Hierophant,
 * Lovers, ...) and calls the matching btlBossPlaceUnits<ID>; returns 1 when the encounter has its own placement. */
// FUN_002fa240
u32 btlBossPlaceUnits(void)
{
    switch (btlBossGetEncounterId())
    {
        case BTLENCOUNT_COWARDLY_MAYA: btlBossPlaceUnits1C8(); return 1;
        case BTLENCOUNT_PRIESTESS: btlBossPlaceUnits1A0(); return 1;
        case BTLENCOUNT_EMPRESS_EMPEROR: btlBossPlaceUnits1A1(); return 1;
        case BTLENCOUNT_HIEROPHANT: btlBossPlaceUnits1A2(); return 1;
        case BTLENCOUNT_LOVERS: btlBossPlaceUnits1A3(); return 1;
        case BTLENCOUNT_CHARIOT_JUSTICE: btlBossPlaceUnits1A4(); return 1;
        case BTLENCOUNT_HERMIT: btlBossPlaceUnits1A5(); return 1;
        case BTLENCOUNT_FORTUNE_STRENGTH: btlBossPlaceUnits1A6(); return 1;
        case BTLENCOUNT_TAKAYA_JIN: btlBossPlaceUnits1A7(); return 1;
        case BTLENCOUNT_HANGED_MAN: btlBossPlaceUnits1A8(); return 1;
        case BTLENCOUNT_CHIDORI: btlBossPlaceUnits1A9(); return 1;
        case BTLENCOUNT_JIN: btlBossPlaceUnits1AA(); return 1;
        case BTLENCOUNT_TAKAYA: btlBossPlaceUnits1AB(); return 1;
        case BTLENCOUNT_NYX_AVATAR: btlBossPlaceUnits1AC(); return 1;
        case BTLENCOUNT_NYX: btlBossPlaceUnits1AD(); return 1;
        case BTLENCOUNT_ELIZABETH: btlBossPlaceUnits1AE(); return 1;
        case BTLENCOUNT_METIS: btlBossPlaceUnits1AF(); return 1;
        case BTLENCOUNT_UNKNOWN_1B0: btlBossPlaceUnits1B0(); return 1;
        case BTLENCOUNT_AKIHIKO_KEN:
        case BTLENCOUNT_JUNPEI_KOROMARU:
        case BTLENCOUNT_YUKARI_MITSURU: btlBossPlaceUnits1B1To1B3(); return 1;
        case BTLENCOUNT_EREBUS: btlBossPlaceUnits1B4(); return 1;
        default: return 0;
    }
}

/* Registers the voice scene of a boss encounter when one of its bosses acts: `phase` is 0 before the action and 1 after
 * it. Same arm shape as btlBossOnActionCreate (flag test, the unit, a switch on its id). Encounter 0x1a8 also records the
 * acting action in the next free boss slot (the count is read once: lhu at 002fa854, +1 stored at 002fa86c). */
// FUN_002fa510
void btlBossRegisterVoiceScene(BtlAction* action, u32 phase)
{
    switch (btlBossGetEncounterId())
    {
        case BTLENCOUNT_EMPRESS_EMPEROR:
            if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)
            {
                BtlUnit* unit = action->unit;
                if (unit->genus == UNIT_GENUS_EC)
                {
                    switch (unit->charId)
                    {
                        case CHAR_EMPRESS:
                        case CHAR_EMPEROR:
                            if (phase == 1)
                            {
                                btlVoiceQueueScene(btlBossVoiceScene1A1Init, btlBossVoiceScene1A1Update, action);
                            }
                            break;
                    }
                }
            }
            break;
        case BTLENCOUNT_CHARIOT_JUSTICE:
            if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)
            {
                BtlUnit* unit = action->unit;
                if (unit->genus == UNIT_GENUS_EC)
                {
                    switch (unit->charId)
                    {
                        case CHAR_115:
                            if (phase == 1)
                            {
                                btlVoiceQueueScene(btlBossVoiceScene1A4Char115Init, btlBossVoiceScene1A4Char115Update, action);
                            }
                            break;
                        case CHAR_CHARIOT:
                        case CHAR_JUSTICE:
                            if (phase == 0)
                            {
                                if (btlVoiceHasQueuedScene() != 0)
                                {
                                    action = NULL;
                                }
                                btlVoiceQueueScene(btlBossVoiceScene1A4ChariotJusticeInit, btlBossVoiceScene1A4ChariotJusticeUpdate, action);
                            }
                            break;
                    }
                }
            }
            break;
        case BTLENCOUNT_FORTUNE_STRENGTH:
            if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)
            {
                BtlUnit* unit = action->unit;
                if (unit->genus == UNIT_GENUS_EC)
                {
                    switch (unit->charId)
                    {
                        case CHAR_FORTUNE:
                        case CHAR_STRENGTH:
                            if (phase == 1 && btlVoiceHasQueuedScene() == 0)
                            {
                                btlVoiceQueueScene(btlBossVoiceScene1A6Init, btlBossVoiceScene1A6Update, action);
                            }
                            break;
                    }
                }
            }
            break;
        case BTLENCOUNT_TAKAYA_JIN:
            if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)
            {
                BtlUnit* unit = action->unit;
                if (unit->genus == UNIT_GENUS_EC)
                {
                    switch (unit->charId)
                    {
                        case CHAR_TAKAYA:
                        case CHAR_JIN:
                            if (phase != 0 && btlVoiceHasQueuedScene() == 0)
                            {
                                btlVoiceQueueScene(btlBossVoiceScene1A7Init, btlBossVoiceScene1A7Update, action);
                            }
                            break;
                    }
                }
            }
            break;
        case BTLENCOUNT_HANGED_MAN:
            if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)
            {
                BtlUnit* unit = action->unit;
                if (unit->genus == UNIT_GENUS_EC)
                {
                    switch (unit->charId)
                    {
                        case CHAR_STATUE:
                        case CHAR_STATUE_117:
                        case CHAR_STATUE_118:
                            if (phase == 1)
                            {
                                u16 count = gBtl->bossSlots[3].count;
                                gBtl->bossSlots[count].object = action;
                                gBtl->bossSlots[3].count = count + 1;
                                btlVoiceQueueScene(btlBossVoiceScene1A8Init, btlBossVoiceScene1A8Update, action);
                            }
                            break;
                    }
                }
            }
            break;
        case BTLENCOUNT_NYX_AVATAR:
            if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)
            {
                if (action->unit->genus == UNIT_GENUS_EC && btlVoiceHasQueuedScene() == 0)
                {
                    if (gBtlVoiceBossForms[gBtl->bossSlots[1].count].charId == 0)
                    {
                        btlVoiceQueueScene(btlBossVoiceScene1ACNoFormInit, btlBossVoiceScene1ACNoFormUpdate, action);
                    }
                    else
                    {
                        btlVoiceQueueScene(btlBossVoiceScene1ACFormInit, btlBossVoiceScene1ACFormUpdate, action);
                    }
                }
            }
            break;
        case BTLENCOUNT_AKIHIKO_KEN:
        case BTLENCOUNT_JUNPEI_KOROMARU:
        case BTLENCOUNT_YUKARI_MITSURU:
            if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)
            {
                BtlUnit* unit = action->unit;
                if (unit->genus == UNIT_GENUS_EC)
                {
                    switch (unit->charId)
                    {
                        case CHAR_AKIHIKO:
                        case CHAR_KEN:
                        case CHAR_JUNPEI:
                        case CHAR_KOROMARU:
                        case CHAR_YUKARI:
                        case CHAR_MITSURU:
                            if (phase != 0 && btlVoiceHasQueuedScene() == 0)
                            {
                                btlVoiceQueueScene(btlBossVoiceScene1B1To1B3Init, btlBossVoiceScene1B1To1B3Update, action);
                            }
                            break;
                    }
                }
            }
            break;
        case BTLENCOUNT_EREBUS:
            if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)
            {
                BtlUnit* unit = action->unit;
                if (unit->genus == UNIT_GENUS_EC)
                {
                    switch (unit->charId)
                    {
                        case CHAR_EREBUS:
                            if (phase != 0 && btlVoiceHasQueuedScene() == 0)
                            {
                                gBtl->bossSlots[2].value = 0;
                                btlVoiceQueueScene(btlBossVoiceScene1B4Init, btlBossVoiceScene1B4Update, action);
                            }
                            break;
                    }
                }
            }
            break;
    }
}


// FUN_002faa50
void btlBossAdjustResult(BtlAction* source, BtlAction* target, BtlTargetResult* result)
{
    switch (btlBossGetEncounterId())
    {
        case BTLENCOUNT_HERMIT:
            btlBossAdjustResult1A5(source, target, result);
            break;

        case BTLENCOUNT_EREBUS:
            btlBossAdjustResult1B4(source, target, result);
            break;
    }
}
/* Measured: invariant motion hoists the character IDs out of the unit loops (nd 40 without). */
#pragma push
#pragma opt_loop_invariants on
/* Adjusts boss units after loading: encounter 0x1a4 / 0x1a8 call their hooks, 0x1a5 hides the Hermit (model flag,
 * tint alpha 0), 0x1ac hides the Nyx Avatar, 0x1b4 puts the 0xf2 unit at the origin with its idle animation. */
// FUN_002FAAB0
void btlBossOnUnitLoad(void)
{
    switch (btlBossGetEncounterId())
    {
    case BTLENCOUNT_CHARIOT_JUSTICE:
        btlBossOnUnitLoad1A4();
        break;
    case BTLENCOUNT_HERMIT:
    {
        BtlUnit* unit = btlBossGetEnemyHead();
        while (unit != NULL)
        {
            switch (unit->charId)
            {
            case CHAR_HERMIT:
                unit->mdl->shadowFlags |= MDL_SHADOW_FLAG_COLOR_SCALE;
                gBtl->bossSlots[2].value = 0;
                unit->mdl->runtimeData.cueState.tint.a = 0;
                break;
            }
            unit = unit->next;
        }
        break;
    }
    case BTLENCOUNT_HANGED_MAN:
        btlBossOnUnitLoad1A8();
        break;
    case BTLENCOUNT_NYX_AVATAR:
    {
        BtlUnit* unit = btlBossGetEnemyHead();
        while (unit != NULL)
        {
            switch (unit->charId)
            {
            case CHAR_NYX_AVATAR:
                unit->mdl->shadowFlags |= MDL_SHADOW_FLAG_COLOR_SCALE;
                gBtl->bossSlots[3].value = 0;
                unit->mdl->runtimeData.cueState.tint.a = 0;
                break;
            }
            unit = unit->next;
        }
        break;
    }
    case BTLENCOUNT_EREBUS:
    {
        BtlUnit* unit;
        s8 resumeMode;
        for (unit = btlBossGetEnemyHead(); unit != NULL; unit = unit->next)
        {
            switch (unit->charId)
            {
            case CHAR_0F2:
                btlTargetRemoveUnitObstacle(unit);
                btlUnitUpdateIdleAnimFromStatus(unit, 0);
                resumeMode = unit->idleAnimMode;
                btlUnitAnimate(unit, unit->idleAnimId, 0, unit->idleAnimSpeed, resumeMode);
                btlUnitHideModel(unit);
                btlUnitSetPos(unit, &gZeroVector3);
                break;
            }
        }
        break;
    }
    default:
        break;
    }
}
#pragma pop





// Provisional name: 'ReorderTurnOrder' (party first, head action kept in front): the body is two btlOrder calls; the boss-opening role is the caller's
// FUN_002fac80
void btlBossReorderTurnOrder(void)
{
    btlOrderMoveGenusFirst(0);
    btlOrderMoveActionToFront(gBtl->actionList.head);
}

/* Starts the opening of a boss encounter: most encounters play a formation record of the boss archive (three of them
 * without reporting it, so the caller does not wait), four have their own routines. */
// FUN_002facc0
u32 btlBossStart()
{
    switch (btlBossGetEncounterId())
    {
        case BTLENCOUNT_COWARDLY_MAYA:
            return btlBossCreateModePacket(0);
        case BTLENCOUNT_PRIESTESS:
            btlBossStart1A0();
            return 1;
        case BTLENCOUNT_EMPRESS_EMPEROR:
            btlBossStart1A1();
            return 1;
        case BTLENCOUNT_HIEROPHANT:
            return btlBossCreateModePacket(1);
        case BTLENCOUNT_LOVERS:
            return btlBossCreateModePacket(1);
        case BTLENCOUNT_CHARIOT_JUSTICE:
            return btlBossCreateModePacket(1);
        case BTLENCOUNT_HERMIT:
            return btlBossCreateModePacket(1);
        case BTLENCOUNT_FORTUNE_STRENGTH:
            btlBossStart1A6();
            return 1;
        case BTLENCOUNT_TAKAYA_JIN:
            return btlBossCreateModePacket(1);
        case BTLENCOUNT_HANGED_MAN:
            btlBossStart1A8();
            return 1;
        case BTLENCOUNT_CHIDORI:
            btlBossCreateModePacket(1);
            break;
        case BTLENCOUNT_JIN:
            btlBossCreateModePacket(1);
            break;
        case BTLENCOUNT_TAKAYA:
            btlBossCreateModePacket(1);
            break;
        case BTLENCOUNT_NYX_AVATAR:
            return btlBossCreateModePacket(1);
        case BTLENCOUNT_NYX:
            return btlBossCreateModePacket(1);
        case BTLENCOUNT_ELIZABETH:
            return btlBossCreateModePacket(1);
        case BTLENCOUNT_METIS:
            return btlBossCreateModePacket(1);
        case BTLENCOUNT_UNKNOWN_1B0:
            return btlBossCreateModePacket(1);
        case BTLENCOUNT_AKIHIKO_KEN:
        case BTLENCOUNT_JUNPEI_KOROMARU:
        case BTLENCOUNT_YUKARI_MITSURU:
            return btlBossCreateModePacket(1);
        case BTLENCOUNT_EREBUS:
            return btlBossCreateModePacket(1);
    }
    return 0;
}

/* Defeat-hook dispatcher: switches on the encounter id (Priestess, Hierophant, Lovers, Hermit, Hanged Man, ...) and
 * calls the matching btlBossEnemyDead<ID>; returns 1 when a hook ran. */
// FUN_002FB690
u32 btlBossRunEnemyDeadHook(void)
{
    switch (btlBossGetEncounterId())
    {
        case BTLENCOUNT_PRIESTESS:
            btlBossEnemyDead1A0();
            return 1;
        case BTLENCOUNT_HIEROPHANT:
            btlBossEnemyDead1A2();
            return 1;
        case BTLENCOUNT_LOVERS:
            btlBossEnemyDead1A3();
            return 1;
        case BTLENCOUNT_HERMIT:
            btlBossEnemyDead1A5();
            return 1;
        case BTLENCOUNT_HANGED_MAN:
            btlBossEnemyDead1A8();
            return 1;
        case BTLENCOUNT_CHIDORI:
            btlBossEnemyDead1A9();
            return 1;
        case BTLENCOUNT_JIN:
            btlBossEnemyDead1AA();
            return 1;
        case BTLENCOUNT_TAKAYA:
            btlBossEnemyDead1AB();
            return 1;
        case BTLENCOUNT_NYX:
            btlBossEnemyDead1AD();
            return 1;
        case BTLENCOUNT_ELIZABETH:
            btlBossEnemyDead1AE();
            return 1;
        case BTLENCOUNT_METIS:
            btlBossEnemyDead1AF();
            return 1;
        case BTLENCOUNT_UNKNOWN_1B0:
            btlBossEnemyDead1B0();
            return 1;
        case BTLENCOUNT_EREBUS:
            btlBossEnemyDead1B4();
            return 1;
        default:
            return 0;
    }
}

/* The animation tables of the boss forms: for each of the 26 unit animation ids (the index of gBtlUnitAnimIndexTable in btlUnit.c)
 * the animation that form plays. They lie in the read-only data of the boss scenes, one group per encounter, and only
 * btlBossGetUnitAnimation reads them. */
extern const u8 kBtlBossAnimsChar100[26];
extern const u8 kBtlBossAnimsChar101[26];
extern const u8 kBtlBossAnimsChar102[26];
extern const u8 kBtlBossAnimsChar103[26];
extern const u8 kBtlBossAnimsChar104[26];
extern const u8 kBtlBossAnimsChar105[26];
extern const u8 kBtlBossAnimsChar106[26];
extern const u8 kBtlBossAnimsChar115[26];
extern const u8 kBtlBossAnimsChar107[26];
extern const u8 kBtlBossAnimsChar109[26];
extern const u8 kBtlBossAnimsChar10a[26];
extern const u8 kBtlBossAnimsChar10b[26];
extern const u8 kBtlBossAnimsChar10c[26];
extern const u8 kBtlBossAnimsChar10d[26];
extern const u8 kBtlBossAnimsChar10dFlagged[26];
extern const u8 kBtlBossAnimsChar116[26];
extern const u8 kBtlBossAnimsChar119[26];
extern const u8 kBtlBossAnimsChar108[26];
extern const u8 kBtlBossAnimsChar10f[26];
extern const u8 kBtlBossAnimsChar110[26];
extern const u8 kBtlBossAnimsEnc1ac[26];
extern const u8 kBtlBossAnimsChar112[26];
extern const u8 kBtlBossAnimsChar126[26];
extern const u8 kBtlBossAnimsChar0e9[26];
extern const u8 kBtlBossAnimsChar0ea[26];
extern const u8 kBtlBossAnimsChar0f0[26];
extern const u8 kBtlBossAnimsChar0f1[26];
extern const u8 kBtlBossAnimsChar0f1Alt[26];


/* Same body as btlBoss1A5GetSpecialState (btlVoice.c); retail expands it twice inside btlBossGetUnitAnimation (002fbb90, 002fbbc8). */
static inline u32 btlBoss1a5GetState(void)
{
    u32 state;

    if (btlBossGetEncounterId() == BTLENCOUNT_HERMIT)
    {
        state = gBtl->bossSlots[0].value;
    }
    else
    {
        state = 0;
    }
    return state;
}

static inline s16 btlBoss1a0GetAnimation(BtlUnit* unit, u16 id)
{
    if (unit->genus != UNIT_GENUS_EC)
    {
        return -1;
    }
    switch (unit->charId)
    {
        case CHAR_PRIESTESS:
            return kBtlBossAnimsChar100[id];
    }
    return -1;
}

static inline s16 btlBoss1a2GetAnimation(BtlUnit* unit, u16 id)
{
    if (unit->genus != UNIT_GENUS_EC)
    {
        return -1;
    }
    switch (unit->charId)
    {
        case CHAR_HIEROPHANT:
            return kBtlBossAnimsChar103[id];
    }
    return -1;
}

static inline s16 btlBoss1a1GetAnimation(BtlUnit* unit, u16 id)
{
    if (unit->genus != UNIT_GENUS_EC)
    {
        return -1;
    }
    switch (unit->charId)
    {
        case CHAR_EMPRESS:
            return kBtlBossAnimsChar101[id];
        case CHAR_EMPEROR:
            return kBtlBossAnimsChar102[id];
    }
    return -1;
}

static inline s16 btlBoss1a3GetAnimation(BtlUnit* unit, u16 id)
{
    if (unit->genus != UNIT_GENUS_EC)
    {
        return -1;
    }
    if (unit->charId != CHAR_LOVERS)
    {
        return -1;
    }
    return kBtlBossAnimsChar104[id];
}

static inline s16 btlBoss1a4GetAnimation(BtlUnit* unit, u16 id)
{
    if (unit->genus != UNIT_GENUS_EC)
    {
        return -1;
    }
    switch (unit->charId)
    {
        case CHAR_CHARIOT:
            return kBtlBossAnimsChar105[id];
        case CHAR_JUSTICE:
            return kBtlBossAnimsChar106[id];
        case CHAR_115:
            return kBtlBossAnimsChar115[id];
    }
    return -1;
}

/* Boss 0x1a5 (Hermit) animation override: for the Hermit enemy unit maps logical animation ids 0, 3 and 0x11 to the
 * special animation 0xf while its special state is set (and mirrors it in bossSlots[2].value), others to the table
 * kBtlBossAnimsChar107. */
static inline s16 btlBoss1a5GetAnimation(BtlUnit* unit, u16 id)
{
    if (unit->genus != UNIT_GENUS_EC)
    {
        return -1;
    }
    if (unit->charId != CHAR_HERMIT)
    {
        return -1;
    }
    switch (id)
    {
        case 0:
        case 3:
        case 0x11:
            if (btlBoss1a5GetState() != 0)
            {
                gBtl->bossSlots[2].value = 1;
                return 0xf;
            }
            break;
    }
    if (btlBoss1a5GetState() == 0)
    {
        gBtl->bossSlots[2].value = 0;
    }
    return kBtlBossAnimsChar107[id];
}

/* Fortune + Strength animation override: for the Fortune unit maps animation ids 0, 3, 0x11 and 9 to 6 while
 * bossSlots[3].value is 1, otherwise kBtlBossAnimsChar109[id]; Strength uses kBtlBossAnimsChar10a; the units
 * 0xe2-0xe8 and every non-enemy return -1. */
static inline s16 btlBoss1a6GetAnimation(BtlUnit* unit, u16 id)
{
    if (unit->genus != UNIT_GENUS_EC)
    {
        return -1;
    }
    switch (unit->charId)
    {
        case CHAR_FORTUNE:
            switch (id)
            {
                case 0:
                case BTLUNIT_ANIM_IDLE_AILMENT:
                case BTLUNIT_ANIM_IDLE_LOWHP:
                case BTLUNIT_ANIM_IDLE_DOWN:
                    if (gBtl->bossSlots[3].value == 1)
                    {
                        return 6;
                    }
                    break;
            }
            return kBtlBossAnimsChar109[id];
        case CHAR_STRENGTH:
            return kBtlBossAnimsChar10a[id];
        case CHAR_0E2:
        case CHAR_0E3:
        case CHAR_0E4:
        case CHAR_0E5:
        case CHAR_0E6:
        case CHAR_0E7:
        case CHAR_0E8:
            return -1;
    }
    return -1;
}

static inline s16 btlBoss1a7GetAnimation(BtlUnit* unit, u16 id)
{
    if (unit->genus != UNIT_GENUS_EC)
    {
        return -1;
    }
    switch (unit->charId)
    {
        case CHAR_TAKAYA:
            return kBtlBossAnimsChar10b[id];
        case CHAR_JIN:
            return kBtlBossAnimsChar10c[id];
    }
    return -1;
}

/* Hanged Man / Statue animation override: the Hanged Man uses kBtlBossAnimsChar10d, or its Flagged table while
 * gBtl->bossFlag is set; the statues use kBtlBossAnimsChar116; the Devious Maya units answer 0xf for id 3 while
 * ARMED_READY, else their table; -1 otherwise. */
static inline s16 btlBoss1a8GetAnimation(BtlUnit* unit, u16 id)
{
    if (unit->genus != UNIT_GENUS_EC)
    {
        return -1;
    }
    switch (unit->charId)
    {
        case CHAR_HANGED_MAN:
            if (gBtl->bossFlag == 0)
            {
                return kBtlBossAnimsChar10d[id];
            }
            return kBtlBossAnimsChar10dFlagged[id];
        case CHAR_STATUE:
        case CHAR_STATUE_117:
        case CHAR_STATUE_118:
            return kBtlBossAnimsChar116[id];
        case CHAR_DEVIOUS_MAYA_119:
        case CHAR_DEVIOUS_MAYA_127:
            if (id == 3 && datCalcChkBadStatus(unit->datUnit, UNIT_BADSTATUS_ARMED_READY) != 0)
            {
                return 0xf;
            }
            return kBtlBossAnimsChar119[id];
    }
    return -1;
}

static inline s16 btlBoss1acGetAnimation(BtlUnit* unit, u16 id)
{
    if (unit->genus != UNIT_GENUS_EC)
    {
        return -1;
    }
    switch (id)
    {
        case 0:
        case 3:
        case 0x11:
            if ((s8)datCalcGetBuffLevel(unit->datUnit, DAT_BUFF_MOONLESS_GOWN) > 0)
            {
                gBtl->bossSlots[3].value = 1;
                return 0xf;
            }
            break;
    }
    if (datCalcGetBuffLevel(unit->datUnit, DAT_BUFF_MOONLESS_GOWN) == 0)
    {
        gBtl->bossSlots[3].value = 0;
    }
    return kBtlBossAnimsEnc1ac[id];
}

static inline s16 btlBoss1adGetAnimation(BtlUnit* unit, u16 id)
{
    if (unit->genus != UNIT_GENUS_EC)
    {
        return -1;
    }
    if (unit->charId != CHAR_NYX)
    {
        return -1;
    }
    return kBtlBossAnimsChar112[id];
}

static inline s16 btlBoss1a9GetAnimation(BtlUnit* unit, u16 id)
{
    if (unit->genus != UNIT_GENUS_EC)
    {
        return -1;
    }
    switch (unit->charId)
    {
        case CHAR_CHIDORI:
            return kBtlBossAnimsChar108[id];
    }
    return -1;
}

static inline s16 btlBoss1aaGetAnimation(BtlUnit* unit, u16 id)
{
    if (unit->genus != UNIT_GENUS_EC)
    {
        return -1;
    }
    switch (unit->charId)
    {
        case CHAR_JIN_10F:
            return kBtlBossAnimsChar10f[id];
    }
    return -1;
}

static inline s16 btlBoss1abGetAnimation(BtlUnit* unit, u16 id)
{
    if (unit->genus != UNIT_GENUS_EC)
    {
        return -1;
    }
    switch (unit->charId)
    {
        case CHAR_TAKAYA_110:
            return kBtlBossAnimsChar110[id];
    }
    return -1;
}

static inline s16 btlBoss1aeGetAnimation(BtlUnit* unit, u16 id)
{
    if (unit->genus != UNIT_GENUS_EC)
    {
        return -1;
    }
    switch (unit->charId)
    {
        case CHAR_ELIZABETH:
            return kBtlBossAnimsChar126[id];
    }
    return -1;
}

static inline s16 btlBoss1afGetAnimation(BtlUnit* unit, u16 id)
{
    if (unit->genus != UNIT_GENUS_EC)
    {
        return -1;
    }
    switch (unit->charId)
    {
        case CHAR_METIS:
            return kBtlBossAnimsChar0e9[id];
    }
    return -1;
}

static inline s16 btlBoss1b0GetAnimation(BtlUnit* unit, u16 id)
{
    if (unit->genus != UNIT_GENUS_EC)
    {
        return -1;
    }
    switch (unit->charId)
    {
        case CHAR_0EA:
            return kBtlBossAnimsChar0ea[id];
    }
    return -1;
}

static inline s16 btlBoss1b1GetAnimation(BtlUnit* unit, u16 id)
{
    if (unit->genus != UNIT_GENUS_EC)
    {
        return -1;
    }
    switch (unit->charId)
    {
        case CHAR_AKIHIKO:
        case CHAR_KEN:
        case CHAR_JUNPEI:
        case CHAR_KOROMARU:
        case CHAR_YUKARI:
        case CHAR_MITSURU:
            return kBtlBossAnimsChar0f0[id];
    }
    return -1;
}

static inline s16 btlBoss1b4GetAnimation(BtlUnit* unit, u16 id)
{
    if (unit->genus != UNIT_GENUS_EC)
    {
        return -1;
    }
    switch (unit->charId)
    {
        case CHAR_EREBUS:
            if (gBtl->bossSlots[1].value == 0)
            {
                if (id == 2 && datCalcIsLowHp(unit->datUnit) != 0)
                {
                    return 6;
                }
                return kBtlBossAnimsChar0f1[id];
            }
            return kBtlBossAnimsChar0f1Alt[id];
    }
    return -1;
}
/* The animation a boss unit plays for a unit animation id, or -1 to use the default table: one resolver per encounter,
 * all expanded in place in retail (each arm ends on its own jump to the shared exit). Some resolvers also keep the
 * boss slots up to date while they pick: 0x1a5 and 0x1ac latch slot 2 / slot 3 while the boss state or buff 0xb holds. */
// FUN_002fb860
s16 btlBossGetUnitAnimation(BtlUnit* unit, u16 id)
{
    switch (btlBossGetEncounterId())
    {
        case BTLENCOUNT_PRIESTESS:
            return btlBoss1a0GetAnimation(unit, id);
        case BTLENCOUNT_HIEROPHANT:
            return btlBoss1a2GetAnimation(unit, id);
        case BTLENCOUNT_EMPRESS_EMPEROR:
            return btlBoss1a1GetAnimation(unit, id);
        case BTLENCOUNT_LOVERS:
            return btlBoss1a3GetAnimation(unit, id);
        case BTLENCOUNT_CHARIOT_JUSTICE:
            return btlBoss1a4GetAnimation(unit, id);
        case BTLENCOUNT_HERMIT:
            return btlBoss1a5GetAnimation(unit, id);
        case BTLENCOUNT_FORTUNE_STRENGTH:
            return btlBoss1a6GetAnimation(unit, id);
        case BTLENCOUNT_TAKAYA_JIN:
            return btlBoss1a7GetAnimation(unit, id);
        case BTLENCOUNT_HANGED_MAN:
            return btlBoss1a8GetAnimation(unit, id);
        case BTLENCOUNT_NYX_AVATAR:
            return btlBoss1acGetAnimation(unit, id);
        case BTLENCOUNT_NYX:
            return btlBoss1adGetAnimation(unit, id);
        case BTLENCOUNT_CHIDORI:
            return btlBoss1a9GetAnimation(unit, id);
        case BTLENCOUNT_JIN:
            return btlBoss1aaGetAnimation(unit, id);
        case BTLENCOUNT_TAKAYA:
            return btlBoss1abGetAnimation(unit, id);
        case BTLENCOUNT_ELIZABETH:
            return btlBoss1aeGetAnimation(unit, id);
        case BTLENCOUNT_METIS:
            return btlBoss1afGetAnimation(unit, id);
        case BTLENCOUNT_UNKNOWN_1B0:
            return btlBoss1b0GetAnimation(unit, id);
        case BTLENCOUNT_AKIHIKO_KEN:
        case BTLENCOUNT_JUNPEI_KOROMARU:
        case BTLENCOUNT_YUKARI_MITSURU:
            return btlBoss1b1GetAnimation(unit, id);
        case BTLENCOUNT_EREBUS:
            return btlBoss1b4GetAnimation(unit, id);
        default:
            return -1;
    }
}



// FUN_002fc410
BtlActorGeometry* btlBossGetUnitGeometryOverride(BtlUnit* unit)
{
    switch (btlBossGetEncounterId())
    {
    case BTLENCOUNT_HANGED_MAN:
        return btlBossGetSpecialAnim1A8(unit);
    case BTLENCOUNT_EREBUS:
        return btlBossGetSpecialAnim1B4(unit);
    default:
        return NULL;
    }
}

// FUN_002fc520
BtlActorGeometry* btlBossGetAnimRecordBounds(BtlUnit* unit)
{
    s16 animation;

    if (unit->genus != UNIT_GENUS_EC)
    {
        return NULL;
    }
    animation = btlBossGetAnimRecordIndex(unit->charId);
    if (animation == -1)
    {
        return NULL;
    }
    switch (animation)
    {
    case 0x14:
    case 0x15:
        return NULL;
    default:
        return &gBtlBossAnimRecords[animation].bounds;
    }
}

/* Camera distance margin to keep around a boss unit (-1 when none). */
// Provisional name: runev2 forced boss runs (FORCED reachability only), eax read as float bits: mode-4 returns 306.0 (0x1a0), 220.0 (0x1a1), 240.0 (0x1a2), 325.0 (0x1a3), 240.0 (0x1a4; 305.0 in mode 0xb), 363.0 (0x1a5), 327.5 (0x1a6), which fit sphereRadius * scale + 100..200 of the body; 0 for the other encounters, where the body (btlBossElizabeth.c:1783-1858) returns -1.0f (a float result is not in eax, so the eax capture cannot show the -1.0f); the margin's use in the camera was not traced
// FUN_002FC5D0
f32 btlBossGetCameraMargin(const BtlUnit* actor, const BtlUnit* target, u16 mode)
{
    if ((gBtl->flags & BTL_FLAG_BOSS_BATTLE) == 0) {
        return -1.0f;
    }
    if (target->genus != UNIT_GENUS_EC) {
        return -1.0f;
    }
    if (actor->genus == UNIT_GENUS_PS) {
        switch (target->charId) {
        case CHAR_EREBUS:
            if (mode != 2 && mode != 0) {
                return -1.0f;
            }
            return target->sphereRadius * target->scale + 500.0f;
        }
    }
    if (mode != 11 && mode != BTLUNIT_ANIM_ATTACK_3 && mode != BTLUNIT_ANIM_ATTACK_2 && mode != BTLUNIT_ANIM_ATTACK_1) {
        return -1.0f;
    }
    switch (target->charId) {
    case CHAR_PRIESTESS:
        return target->sphereRadius * target->scale + 150.0f;
    case CHAR_EMPRESS:
    case CHAR_EMPEROR:
        return target->sphereRadius * target->scale + 100.0f;
    case CHAR_HIEROPHANT:
        return target->sphereRadius * target->scale + 100.0f;
    case CHAR_LOVERS:
        return target->sphereRadius * target->scale + 150.0f;
    case CHAR_CHARIOT:
        return target->sphereRadius * target->scale + 150.0f;
    case CHAR_JUSTICE:
        return target->sphereRadius * target->scale + 175.0f;
    case CHAR_115:
        return target->sphereRadius * target->scale + 50.0f;
    case CHAR_HERMIT:
        return target->sphereRadius * target->scale + 125.0f;
    case CHAR_CHIDORI:
        break;
    case CHAR_FORTUNE:
        return target->sphereRadius * target->scale;
    case CHAR_STRENGTH:
        return target->sphereRadius * target->scale + 200.0f;
    case CHAR_TAKAYA:
    case CHAR_JIN:
        break;
    case CHAR_HANGED_MAN:
        return target->sphereRadius * target->scale + 100.0f;
    case CHAR_JIN_10F:
    case CHAR_TAKAYA_110:
        break;
    case CHAR_NYX_AVATAR:
    case CHAR_NYX_AVATAR_11A:
    case CHAR_NYX_AVATAR_11B:
    case CHAR_NYX_AVATAR_11C:
    case CHAR_NYX_AVATAR_11D:
    case CHAR_NYX_AVATAR_11E:
    case CHAR_NYX_AVATAR_11F:
    case CHAR_NYX_AVATAR_120:
    case CHAR_NYX_AVATAR_121:
    case CHAR_NYX_AVATAR_122:
    case CHAR_NYX_AVATAR_123:
    case CHAR_NYX_AVATAR_124:
    case CHAR_NYX_AVATAR_125:
    case CHAR_NYX_AVATAR_128:
        return target->sphereRadius * target->scale + 375.0f;
    case CHAR_NYX:
    case CHAR_ELIZABETH:
    case 0x1af:
        break;
    case CHAR_EREBUS:
        return 100.0f + (target->sphereRadius * target->scale + 450.0f);
    }
    return -1.0f;
}

/* Recovered battle-misc harvest: 0x002FCAA0-0x002FED10 */
/* For a matching encounter and enemy character, copy boss formation slots 0-2 into the three cast-effect outputs
 * and return 1. Otherwise return 0 without touching the outputs. */
// Provisional name: runev2 forced boss runs (FORCED reachability only): returns 1 in exactly 0x1a7 (TAKAYA_JIN), 0x1a9 (CHIDORI), 0x1aa (JIN), 0x1ab (TAKAYA) and 0x1ae (ELIZABETH) and 0 in the other forced Journey encounters; the body (btlBossElizabeth.c:1866) returns 1 with gBtl->bossSlots[0..2] only when the acting unit is the boss and also has cases for METIS and 1B0-1B3 (Answer, not reached); what the three slots hold was not logged
// FUN_002FCAA0
u32 btlBossGetSkillFormationSlots(BtlAction* action, struct BtlFormationState** outSlots)
{
    u16 encounterId;
    u32 result;
    u32 caseResult;

    encounterId = gBtl->startInfo.enmUnits->encountId;
    switch (encounterId)
    {
    case BTLENCOUNT_TAKAYA_JIN:
        if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) == 0)
            caseResult = 0;
        else
        {
            if (action->unit->genus != UNIT_GENUS_EC)
                caseResult = 0;
            else
            {
                switch (action->unit->charId)
                {
                case CHAR_TAKAYA:
                case CHAR_JIN:
                    *outSlots = gBtl->bossSlots[0].formation;
                    outSlots[1] = gBtl->bossSlots[1].formation;
                    outSlots[2] = gBtl->bossSlots[2].formation;
                    caseResult = 1;
                    break;
                default:
                    caseResult = 0;
                    break;
                }
            }
        }
        result = caseResult;
        break;
    case BTLENCOUNT_CHIDORI:
        if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) == 0)
            caseResult = 0;
        else
        {
            if (action->unit->genus != UNIT_GENUS_EC)
                caseResult = 0;
            else
            {
                switch (action->unit->charId)
                {
                case CHAR_CHIDORI:
                    *outSlots = gBtl->bossSlots[0].formation;
                    outSlots[1] = gBtl->bossSlots[1].formation;
                    outSlots[2] = gBtl->bossSlots[2].formation;
                    caseResult = 1;
                    break;
                default:
                    caseResult = 0;
                    break;
                }
            }
        }
        result = caseResult;
        break;
    case BTLENCOUNT_JIN:
        if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) == 0)
            caseResult = 0;
        else
        {
            if (action->unit->genus != UNIT_GENUS_EC)
                caseResult = 0;
            else
            {
                switch (action->unit->charId)
                {
                case CHAR_JIN_10F:
                    *outSlots = gBtl->bossSlots[0].formation;
                    outSlots[1] = gBtl->bossSlots[1].formation;
                    outSlots[2] = gBtl->bossSlots[2].formation;
                    caseResult = 1;
                    break;
                default:
                    caseResult = 0;
                    break;
                }
            }
        }
        result = caseResult;
        break;
    case BTLENCOUNT_TAKAYA:
        if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) == 0)
            caseResult = 0;
        else
        {
            if (action->unit->genus != UNIT_GENUS_EC)
                caseResult = 0;
            else
            {
                switch (action->unit->charId)
                {
                case CHAR_TAKAYA_110:
                    *outSlots = gBtl->bossSlots[0].formation;
                    outSlots[1] = gBtl->bossSlots[1].formation;
                    outSlots[2] = gBtl->bossSlots[2].formation;
                    caseResult = 1;
                    break;
                default:
                    caseResult = 0;
                    break;
                }
            }
        }
        result = caseResult;
        break;
    case BTLENCOUNT_ELIZABETH:
        if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) == 0)
            caseResult = 0;
        else
        {
            if (action->unit->genus != UNIT_GENUS_EC)
                caseResult = 0;
            else
            {
                switch (action->unit->charId)
                {
                case CHAR_ELIZABETH:
                    *outSlots = gBtl->bossSlots[0].formation;
                    outSlots[1] = gBtl->bossSlots[1].formation;
                    outSlots[2] = gBtl->bossSlots[2].formation;
                    caseResult = 1;
                    break;
                default:
                    caseResult = 0;
                    break;
                }
            }
        }
        result = caseResult;
        break;
    case BTLENCOUNT_METIS:
        if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) == 0)
            caseResult = 0;
        else
        {
            if (action->unit->genus != UNIT_GENUS_EC)
                caseResult = 0;
            else
            {
                switch (action->unit->charId)
                {
                case CHAR_METIS:
                    *outSlots = gBtl->bossSlots[0].formation;
                    outSlots[1] = gBtl->bossSlots[1].formation;
                    outSlots[2] = gBtl->bossSlots[2].formation;
                    caseResult = 1;
                    break;
                default:
                    caseResult = 0;
                    break;
                }
            }
        }
        result = caseResult;
        break;
    case BTLENCOUNT_UNKNOWN_1B0:
        if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) == 0)
            caseResult = 0;
        else
        {
            if (action->unit->genus != UNIT_GENUS_EC)
                caseResult = 0;
            else
            {
                switch (action->unit->charId)
                {
                case CHAR_0EA:
                    *outSlots = gBtl->bossSlots[0].formation;
                    outSlots[1] = gBtl->bossSlots[1].formation;
                    outSlots[2] = gBtl->bossSlots[2].formation;
                    caseResult = 1;
                    break;
                default:
                    caseResult = 0;
                    break;
                }
            }
        }
        result = caseResult;
        break;
    case BTLENCOUNT_AKIHIKO_KEN:
    case BTLENCOUNT_JUNPEI_KOROMARU:
    case BTLENCOUNT_YUKARI_MITSURU:
        if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) == 0)
            caseResult = 0;
        else
        {
            if (action->unit->genus != UNIT_GENUS_EC)
                caseResult = 0;
            else
            {
                switch (action->unit->charId)
                {
                case CHAR_AKIHIKO:
                case CHAR_KEN:
                case CHAR_JUNPEI:
                case CHAR_KOROMARU:
                case CHAR_YUKARI:
                case CHAR_MITSURU:
                    *outSlots = gBtl->bossSlots[0].formation;
                    outSlots[1] = gBtl->bossSlots[1].formation;
                    outSlots[2] = gBtl->bossSlots[2].formation;
                    caseResult = 1;
                    break;
                default:
                    caseResult = 0;
                    break;
                }
            }
        }
        result = caseResult;
        break;
    default:
        result = 0;
        break;
    }
    return result;
}

/* For an enemy action by Elizabeth in her encounter or by character 0xea in encounter 0x1b0, return the formation
 * in boss slot 3. Otherwise return NULL so the Persona change uses the default effect. */
// FUN_002FCF50
struct BtlFormationState* btlBossGetPersonaFormation(BtlAction* action)
{
    u16 encounterId;
    struct BtlFormationState* result;
    struct BtlFormationState* caseResult;

    encounterId = gBtl->startInfo.enmUnits->encountId;
    switch (encounterId)
    {
    case BTLENCOUNT_ELIZABETH:
        if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) == 0)
            caseResult = 0;
        else
        {
            if (action->unit->genus != UNIT_GENUS_EC)
                caseResult = 0;
            else
            {
                switch (action->unit->charId)
                {
                case CHAR_ELIZABETH:
                    caseResult = gBtl->bossSlots[3].object;
                    break;
                default:
                    caseResult = 0;
                    break;
                }
            }
        }
        result = caseResult;
        break;
    case BTLENCOUNT_UNKNOWN_1B0:
        if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) == 0)
            caseResult = 0;
        else
        {
            if (action->unit->genus != UNIT_GENUS_EC)
                caseResult = 0;
            else
            {
                switch (action->unit->charId)
                {
                case CHAR_0EA:
                    caseResult = gBtl->bossSlots[3].object;
                    break;
                default:
                    caseResult = 0;
                    break;
                }
            }
        }
        result = caseResult;
        break;
    default:
        result = 0;
        break;
    }
    return result;
}
/* Return boss slot 0 for Nyx or Erebus acting as an enemy in its own encounter, or NULL to use the standard skill
 * self-effect. */
// FUN_002FD060
struct BtlFormationState* btlBossGetSkillFormation(BtlAction* action)
{
    u16 encounterId;
    struct BtlFormationState* result;
    struct BtlFormationState* caseResult;

    encounterId = gBtl->startInfo.enmUnits->encountId;
    switch (encounterId)
    {
    case BTLENCOUNT_NYX:
        if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) == 0)
            caseResult = 0;
        else
        {
            if (action->unit->genus != UNIT_GENUS_EC)
                caseResult = 0;
            else
            {
                if (action->unit->charId == CHAR_NYX)
                    caseResult = gBtl->bossSlots[0].formation;
                else
                    caseResult = 0;
            }
        }
        result = caseResult;
        break;
    case BTLENCOUNT_EREBUS:
        if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) == 0)
            caseResult = 0;
        else
        {
            if (action->unit->genus != UNIT_GENUS_EC)
                caseResult = 0;
            else
            {
                if (action->unit->charId == CHAR_EREBUS)
                    caseResult = gBtl->bossSlots[0].formation;
                else
                    caseResult = 0;
            }
        }
        result = caseResult;
        break;
    default:
        result = 0;
        break;
    }
    return result;
}

/* For a repelling target, return boss slot 0 only if it is an enemy in the Nyx Avatar encounter with a positive
 * Moonless Gown level. Otherwise return NULL for the default repel effect. */
// FUN_002FD160
struct BtlFormationState* btlBossGetAttackFormation(BtlAction* action)
{
    s8 helperResult;
    struct BtlFormationState* result;
    struct BtlFormationState* caseResult;
    u16 encounterId;

    encounterId = gBtl->startInfo.enmUnits->encountId;
    switch (encounterId)
    {
    case BTLENCOUNT_NYX_AVATAR:
        if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) == 0)
            caseResult = 0;
        else
        {
            if (action->unit->genus != UNIT_GENUS_EC)
                caseResult = 0;
            else
            {
                helperResult = (s8)datCalcGetBuffLevel(action->unit->datUnit, DAT_BUFF_MOONLESS_GOWN);
                if (helperResult > 0)
                    caseResult = gBtl->bossSlots[0].formation;
                else
                    caseResult = 0;
            }
        }
        result = caseResult;
        break;
    default:
        result = 0;
        break;
    }
    return result;
}

/* skillId, outcome, hitKind and options are never read: the call at 002d6c74 (btlTargetCalcActionResults) sets $a2..$a5 as well. */
// Provisional name: the override branches are taken only in encounters that crash in this setup (0x1af-0x1b4)
// FUN_002FD220
u32 btlBossOverrideHitResult(BtlAction* action, BtlAction* target, u16 skillId, u16 outcome, u16 hitKind, u32 options)
{
    u32 encounterResult;
    u32 result;
    int bossState;
    int helperResult;

    switch (gBtl->startInfo.enmUnits->encountId)
    {
    case BTLENCOUNT_HERMIT:
        helperResult = datCalcCanKnockDown(action->unit->datUnit, target->unit->datUnit, skillId, outcome, hitKind);
        if (helperResult == 0)
        {
            encounterResult = 0;
        }
        else
        {
            if (gBtl->startInfo.enmUnits->encountId == BTLENCOUNT_HERMIT)
            {
                bossState = gBtl->bossSlots[0].state;
            }
            else
            {
                bossState = 0;
            }
            if (bossState == 0)
            {
                encounterResult = 0;
            }
            else
            {
                encounterResult = gBtl->bossSlots[1].state == 0;
            }
        }
        result = encounterResult;
        break;
    default:
        result = 0;
        break;
    }
    return result;
}

// FUN_002FD2E0
s32 btlBossStartScriptProcedure(BtlAction* action, u16 kind)
{
    // The prcdIdx of an unlisted kind is retail's untouched third argument register ($a2): the original local was never set on that path.
    u32 prcdIdx;
    KwlnTask* task;
    ScrData* scr;

    if (gBtl->bossVoiceActionId[kind] == action->id && gBtl->bossVoiceActionTarget[kind] == action->turnCount)
    {
        return 0;
    }
    switch (kind)
    {
    case 0:
        if (gBtl->bossEventProcedure[0] == -1)
        {
            return 0;
        }
        prcdIdx = gBtl->bossEventProcedure[0];
        break;
    case 1:
        if (gBtl->bossEventProcedure[1] == -1)
        {
            return 0;
        }
        prcdIdx = gBtl->bossEventProcedure[1];
        break;
    case 2:
        if (gBtl->bossEventProcedure[2] == -1)
        {
            return 0;
        }
        prcdIdx = gBtl->bossEventProcedure[2];
        break;
    }
    task = scrCreateTaskFromHeader(gBtl->btlTask->priority - 1, gBtlEcAiScript, prcdIdx);
    scrSetUserData(task, gBtl->actionList.head);
    scr = dds3GetProcessWorkData(task);
    if (scr->mesHandleIdx >= 0)
    {
        itfMesMngSetVariableText(scr->mesHandleIdx, 0, datPersonaGetBattleName(PC_HERO));
    }
    kwlnTaskAddChild(gBtl->btlTask, task);
    gBtl->bossEventTask = task;
    gBtl->bossVoiceActionId[kind] = action->id;
    gBtl->bossVoiceActionTarget[kind] = action->turnCount;
    return 1;
}

// FUN_002FD4A0
u32 btlBossIsEventTaskRunning(void)
{
    KwlnTask* task;
    task = gBtl->bossEventTask;
    if (task == NULL)
    {
        return 0;
    }
    if (kwlnTaskExists(task) == 0)
    {
        gBtl->bossEventTask = NULL;
        return 0;
    }
    return 1;
}

// FUN_002FD500
u32 btlBossHasEventTask(void)
{
  return gBtl->bossEventTask != NULL;
}

/* Per-unit-per-flip boss update dispatcher: switches on the encounter id (Hermit, Fortune + Strength, Hanged Man, Nyx
 * Avatar, Erebus) and calls btlBossUpdateUnit1A5 / 1A6 / 1A8 / 1B4. */
// FUN_002FD520
void btlBossUpdateUnit(BtlUnit* unit)
{
    u16 encounterId;
    u8* text;
    u8 value;
    encounterId = gBtl->startInfo.enmUnits->encountId;
    switch (encounterId)
    {
    case BTLENCOUNT_HERMIT:
        btlBossUpdateUnit1A5(unit);
        break;
    case BTLENCOUNT_FORTUNE_STRENGTH:
        btlBossUpdateUnit1A6(unit);
        break;
    case BTLENCOUNT_HANGED_MAN:
        btlBossUpdateUnit1A8(unit);
        break;
    case BTLENCOUNT_NYX_AVATAR:
        if (unit->genus == UNIT_GENUS_EC && (unit->flags2 & BTLUNIT_FLAG2_UPDATE) != 0)
        {
            if (gBtl->bossSlots[3].value != 0)
            {
                text = &unit->mdl->runtimeData.cueState.tint.a;
                value = *text;
                if (value < 0xdf)
                {
                    *text = value + 0x20;
                }
                else
                {
                    *text = 0xff;
                }
            }
            else
            {
                text = &unit->mdl->runtimeData.cueState.tint.a;
                if (*text > 0x20)
                {
                    *text -= 0x20;
                }
                else
                {
                    *text = 0;
                }
            }
        }
        break;
    case BTLENCOUNT_EREBUS:
        btlBossUpdateUnit1B4(unit);
        break;
    default:
        break;
    }
}

/* Residual: retail leaves the party scan through a case-local return block reached by a jump; the early return compiles to a branch to the shared epilogue (nd 2, branch targets only). */
// FUN_002FD660
u32 btlBossCheckDefeat(void)
{
    u16 encounterId;
    u32 result;

    encounterId = gBtl->startInfo.enmUnits->encountId;
    switch (encounterId)
    {
    case BTLENCOUNT_PRIESTESS:
        result = btlBossCheck1A0();
        break;
    case BTLENCOUNT_CHARIOT_JUSTICE:
        result = btlBossCheck1A4();
        break;
    case BTLENCOUNT_HANGED_MAN:
        result = btlBossCheck1A8();
        break;
    case BTLENCOUNT_EREBUS:
        result = btlBossCheck1B4();
        break;
    default:
        result = 0;
        break;
    }
    return result;
}

// FUN_002FD7C0
u32 btlBossAllowsRush(void)
{
    DatUnitEc* encounter;
    u16 encounterId;
    encounter = gBtl->startInfo.enmUnits;
    if (encounter == NULL) {
        return 0;
    }
    encounterId = encounter->encountId;
    switch (encounterId) {
    case BTLENCOUNT_COWARDLY_MAYA:
    case BTLENCOUNT_NYX:
        return 0;
    default:
        break;
    }
    return 1;
}

// FUN_002FD820
void btlBossDisablePanelCommands(void)
{
    Battle* work;
    u16 encounterId;
    work = gBtl;
    encounterId = work->startInfo.enmUnits->encountId;
    switch (encounterId) {
    case BTLENCOUNT_NYX:
        if (3 < work->bossSlots[1].count) {
            bpRootDisableAttackCommand();
            bpRootDisableWaitCommand();
        }
        bpRootDisableItemCommand();
        bpRootDisablePersonaCommand();
        bpRootDisableOperationCommand();
        bpRootDisableEscapeCommand();
        break;
    default:
        break;
    }
}

/* BtlCore2 W419 negative: fd8a0 direct action->unit expressions held nd43 at 716/720B; retain cached data local. */
// Provisional name: the override branches are taken only in encounters that crash in this setup (0x1af-0x1b4)
// FUN_002FD8A0
void btlBossOnActionIdle(BtlAction* action)
{
    BtlUnit* data;

    switch (gBtl->startInfo.enmUnits->encountId)
    {
    case BTLENCOUNT_TAKAYA_JIN:
        if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)
        {
            data = action->unit;
            if (data->genus == UNIT_GENUS_EC)
            {
                switch (data->charId)
                {
                case CHAR_TAKAYA:
                case CHAR_JIN:
                    btlActionIdleWeaponAnim(action);
                    break;
                default:
                    break;
                }
            }
        }
        break;
    case BTLENCOUNT_CHIDORI:
        if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)
        {
            data = action->unit;
            if (data->genus == UNIT_GENUS_EC)
            {
                switch (data->charId)
                {
                case CHAR_CHIDORI:
                    btlActionIdleWeaponAnim(action);
                    break;
                default:
                    break;
                }
            }
        }
        break;
    case BTLENCOUNT_JIN:
        if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)
        {
            data = action->unit;
            if (data->genus == UNIT_GENUS_EC)
            {
                switch (data->charId)
                {
                case CHAR_JIN_10F:
                    btlActionIdleWeaponAnim(action);
                    break;
                default:
                    break;
                }
            }
        }
        break;
    case BTLENCOUNT_TAKAYA:
        if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)
        {
            data = action->unit;
            if (data->genus == UNIT_GENUS_EC)
            {
                switch (data->charId)
                {
                case CHAR_TAKAYA_110:
                    btlActionIdleWeaponAnim(action);
                    break;
                default:
                    break;
                }
            }
        }
        break;
    case BTLENCOUNT_ELIZABETH:
        if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)
        {
            data = action->unit;
            if (data->genus == UNIT_GENUS_EC)
            {
                switch (data->charId)
                {
                case CHAR_ELIZABETH:
                    btlActionIdleWeaponAnim(action);
                    break;
                default:
                    break;
                }
            }
        }
        break;
    case BTLENCOUNT_METIS:
        if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)
        {
            data = action->unit;
            if (data->genus == UNIT_GENUS_EC)
            {
                switch (data->charId)
                {
                case CHAR_METIS:
                    btlActionIdleWeaponAnim(action);
                    break;
                default:
                    break;
                }
            }
        }
        break;
    case BTLENCOUNT_UNKNOWN_1B0:
        if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)
        {
            data = action->unit;
            if (data->genus == UNIT_GENUS_EC)
            {
                switch (data->charId)
                {
                case CHAR_0EA:
                    btlActionIdleWeaponAnim(action);
                    break;
                default:
                    break;
                }
            }
        }
        break;
    case BTLENCOUNT_AKIHIKO_KEN:
    case BTLENCOUNT_JUNPEI_KOROMARU:
    case BTLENCOUNT_YUKARI_MITSURU:
        if ((action->activeFlags & BTLACTION_ACTIVE_HAS_UNIT) != 0)
        {
            data = action->unit;
            if (data->genus == UNIT_GENUS_EC)
            {
                switch (data->charId)
                {
                case CHAR_AKIHIKO:
                case CHAR_KEN:
                case CHAR_JUNPEI:
                case CHAR_KOROMARU:
                case CHAR_YUKARI:
                case CHAR_MITSURU:
                    btlActionIdleWeaponAnim(action);
                    break;
                default:
                    break;
                }
            }
        }
        break;
    default:
        break;
    }
}

// FUN_002FDB70


u32 btlBossIsNotBossBattle(void)



{

  return ((gBtl->flags & BTL_FLAG_BOSS_BATTLE) != 0) ^ 1;

}

// FUN_002FDB90


u32 btlBossIsNotBossBattle2(void)



{

  return ((gBtl->flags & BTL_FLAG_BOSS_BATTLE) != 0) ^ 1;

}

// FUN_002FDBB0
s32 btlBossActionIsStationary(BtlAction* action, BtlUnit* unit)
{
    if ((gBtl->flags & BTL_FLAG_BOSS_BATTLE) != 0)
    {
        if ((gBtlCharRecords[unit->charId].flags & 1) != 0)
        {
            return !btlCommandIsMovement(unit, (s32)((s16*)&action->target)[27],
                                 btlActionHasNoTargetClass(action));
        }
        if (btlActionHasNoTargetClass(action) == 0 &&
            (gBtlCharRecords[unit->charId].flags & 0x20) != 0)
        {
            return 1;
        }
    }
    return 0;
}

/* int-width return: retail's caller (btlActionUpdateStateSkill, 0x00290ed4) tests $v0 unmasked. */
// FUN_002FDCB0
u32 btlBossIsBossBattleEnemy(BtlUnit* unit)
{
  u32 result;
  if ((gBtl->flags & BTL_FLAG_BOSS_BATTLE) == 0) {
    result = 0;
  }
  else {
    result = unit->genus == UNIT_GENUS_EC;
  }
  return result;
}

// FUN_002FDCF0
u32 btlBossFlagPairOk(BtlUnit* first, BtlUnit* second)
{
    u8 value;

    if ((((BtlBattleState *)gBtl)->flags & 0x200000) != 0)
    {
        value = first->genus;
        if (value == 1 && value == second->genus)
        {
            return 0;
        }
    }

    return 1;
}

// FUN_002FDD40


u32 btlBossUnitsSameGenus(BtlUnit* first, BtlUnit* second)
{
    if ((gBtl->flags & BTL_FLAG_BOSS_BATTLE) == 0)
    {
        return 0;
    }
    if (first->genus == UNIT_GENUS_EC)
    {
        return 0;
    }
    if (first == second)
    {
        return 0;
    }
    return first->genus == second->genus;
}

// Provisional name: run (9 forced encounters, 2 calls each): the output keeps the unit's X / Y and moves Z by +(radius * scale + 200) from the cell position (0x1a0 z -400 -> -44, 0x1a3 -300 -> +75, 0x1aa -300 -> -50), toward the party side (the bosses stand at negative Z); that this is 'in front of' the unit (its facing) and not just 'toward the party' was not checked
// FUN_002FDDB0


void btlBossGetFrontPosition(BtlUnit* unit, RwV3d* position)
{
    position->x = (f32)(unit->cellX * 25 - 0x6d6);
    position->y = unit->pos.y;
    position->z = (f32)(unit->cellZ * 25 - 0x6d6);
    position->z = unit->sphereRadius * unit->scale + 200.0f + position->z;
}

// FUN_002FDE40
u32 btlBossGetMovePosition(BtlAction* action, f32* position)
{
    u16 encounterId;

    if ((gBtl->flags & BTL_FLAG_BOSS_BATTLE) == 0)
    {
        return 0;
    }
    encounterId = gBtl->startInfo.enmUnits->encountId;
    switch (encounterId)
    {
    case BTLENCOUNT_TAKAYA_JIN:
        return btlBossGetMovePosition1A7(action, position);
    case BTLENCOUNT_JIN:
        return btlBossGetMovePosition1AA(action, position);
    default:
        return 0;
    }
}

// Provisional name: 'SelectActionPacket': Erebus form -> packet update function; the packets themselves not identified | runev1 run, still open: which param/encounter returns a function
// FUN_002FDED0
BtlPacketUpdateFunc btlBossSelectActionPacket(s16 skillId)
{
    BtlPacketUpdateFunc result;
    BtlPacketUpdateFunc caseResult;
    u16 encounterId;

    encounterId = gBtl->startInfo.enmUnits->encountId;
    switch (encounterId)
    {
    case BTLENCOUNT_EREBUS:
        /* Source case order is intentional: MWCC emits the retail reverse order. */
        switch (skillId)
        {
        case SKILL_PRIMAL_DARKNESS:
        case SKILL_PRIMAL_DARKNESS_127:
        case SKILL_PRIMAL_DARKNESS_128:
        case SKILL_DARK_EMBRACE:
            gBtl->erebusReciteSkillId = skillId;
            break;
        default:
            gBtl->erebusReciteSkillId = -1;
            break;
        }
        switch (skillId)
        {
        case SKILL_PRIMAL_DARKNESS:
        case SKILL_PRIMAL_DARKNESS_127:
        case SKILL_PRIMAL_DARKNESS_128:
            caseResult = btlBossUpdateResetFadePacket1B4;
            break;
        default:
            caseResult = 0;
            break;
        }
        result = caseResult;
        break;
    default:
        result = 0;
        break;
    }
    return result;
}

// FUN_002FDFA0


u8 btlBossIsNotErebusBattle(void)
{
    u16 encounterId;

    encounterId = gBtl->startInfo.enmUnits->encountId;
    switch (encounterId)
    {
        case BTLENCOUNT_EREBUS:
            return 0;
        default:
            return 1;
    }
}

/* Whether the camera should treat the action as Erebus's single-target special. */
// Provisional name: the override branches are taken only in encounters that crash in this setup (0x1af-0x1b4)
// FUN_002FDFE0
u32 btlBossIsErebusSingleTargetSpecial(BtlCamera* camera)
{
    BtlAction* action;
    BtlAction* targetAction;
    u16 encounterId;
    encounterId = gBtl->startInfo.enmUnits->encountId;
    switch (encounterId)
    {
    case BTLENCOUNT_EREBUS:
        action = camera->action;
        targetAction = action->target.targetedActions[0];
        if (targetAction != NULL &&
            action->target.targetedCount == 1 &&
            btlSkillIsPhysical((s16)action->target.specificId) == 1 &&
            datCalcIsWeaponSkill(camera->action->target.specificId) == 0 &&
            targetAction->unit->genus == UNIT_GENUS_EC &&
            targetAction->unit->charId == CHAR_EREBUS)
            return 1;
        break;
    default:
        break;
    }
    return 0;
}




































/* RenderWare raster prefix and camera clip distances used by the screen texture draw. */
typedef struct BtlBossRaster {
  u8 pad0[0xC];
  s32 width, height;
} BtlBossRaster;
typedef struct BtlBossCamera {
  u32 pad_0000;
  u8* frame;
  u8 pad8[0x58];
  s32 raster;
  s32 depthRaster;
  u8 pad68[0x18];
  f32 nearPlane, farPlane;
} BtlBossCamera;


/* measured: btlScreenFadeDrawQuad nd 39 -> 0 with opt_propagation off; retain the render-state callback address. */
#pragma push
#pragma opt_propagation off
/* Draw the display raster as a tinted quad with the supplied filter, blend and test modes. Scale 0 covers 640 by
 * 448 pixels; other scales center it at (319.5, 223.5). Unbind the raster afterward. */
// Provisional name: runev2 forced boss runs (FORCED reachability only): 4 calls at flip 1526 in all 15 forced runs (the encounter's intro fade: arguments (1.0, 7cc970, 0x44) and (1.0333, ffffd558, 0x44)), not boss-specific; no picture, so 'full-screen quad versus circular fan' is not decided
// FUN_002FE0B0
void btlScreenFadeDrawQuad(float scale, const RwRGBA* color, s32 blendMode, s32 testMode, RwTextureFilterMode textureFilter)
{
  struct {
    RwIm2DVertex vertices[4];
  } work;
  f32 sx;
  f32 sy;
  f32 x0;
  f32 y0;
  f32 x1;
  f32 y1;
  f32 z;
  f32 inv;
  f32 cx;
  f32 cy;
  f32 w320;
  f32 w224;
  f32 n320;
  f32 n224;
  f32 f;
  f32 g;
  u8* cam;
  u8* disp;

  cam = (u8*)kwlnGetMainCamera();
  disp = (u8*)FUN_004e3630();
  f = (f32)((BtlBossRaster*)disp)->width;
  sx = 640.0f / f;
  g = (f32)((BtlBossRaster*)disp)->height;
  sy = 448.0f / g;
  x1 = 640.0f;
  y1 = 448.0f;
  if (scale == 0.0f) {
    x0 = 0.0f;
    y0 = 0.0f;
  } else {
    w320 = 320.0f;
    n320 = -w320;
    cx = 319.5f;
    x0 = cx + n320 * scale;
    w224 = 224.0f;
    n224 = -w224;
    cy = 223.5f;
    y0 = cy + n224 * scale;
    x1 = cx + w320 * scale;
    y1 = cy + w224 * scale;
  }
  RwRenderStateSet(rwRENDERSTATESHADEMODE, 2);
  RwRenderStateSet(rwRENDERSTATECULLMODE, 1);
  RwRenderStateSet(rwRENDERSTATEFOGENABLE, 0);
  RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 0);
  RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, 0);
  RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, textureFilter);
  RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, 1);
  RwRenderStateSet(rwRENDERSTATETEXTURERASTER, disp);
  RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)blendMode);
  RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)testMode);
  z = RwIm2DGetFarScreenZ();
  inv = 1.0f / ((BtlBossCamera*)cam)->farPlane;
  work.vertices[0].u.els.scrVertex.x = x0;
  work.vertices[0].u.els.scrVertex.y = y0;
  work.vertices[0].u.els.scrVertex.z = z;
  work.vertices[0].u.els.color.r = (f32)(u32)color->r;
  work.vertices[0].u.els.color.g = (f32)(u32)color->g;
  work.vertices[0].u.els.color.b = (f32)(u32)color->b;
  work.vertices[0].u.els.color.a = (f32)(u32)color->a;
  work.vertices[0].u.els.recipZ = inv;
  work.vertices[0].u.els.u = 0.0f;
  work.vertices[0].u.els.v = 0.0f;
  work.vertices[1].u.els.scrVertex.x = x0;
  work.vertices[1].u.els.scrVertex.y = y1;
  work.vertices[1].u.els.scrVertex.z = z;
  work.vertices[1].u.els.color.r = (f32)(u32)color->r;
  work.vertices[1].u.els.color.g = (f32)(u32)color->g;
  work.vertices[1].u.els.color.b = (f32)(u32)color->b;
  work.vertices[1].u.els.color.a = (f32)(u32)color->a;
  work.vertices[1].u.els.recipZ = inv;
  work.vertices[1].u.els.u = 0.0f;
  work.vertices[1].u.els.v = sy;
  work.vertices[2].u.els.scrVertex.x = x1;
  work.vertices[2].u.els.scrVertex.y = y0;
  work.vertices[2].u.els.scrVertex.z = z;
  work.vertices[2].u.els.color.r = (f32)(u32)color->r;
  work.vertices[2].u.els.color.g = (f32)(u32)color->g;
  work.vertices[2].u.els.color.b = (f32)(u32)color->b;
  work.vertices[2].u.els.color.a = (f32)(u32)color->a;
  work.vertices[2].u.els.recipZ = inv;
  work.vertices[2].u.els.u = sx;
  work.vertices[2].u.els.v = 0.0f;
  work.vertices[3].u.els.scrVertex.x = x1;
  work.vertices[3].u.els.scrVertex.y = y1;
  work.vertices[3].u.els.scrVertex.z = z;
  work.vertices[3].u.els.color.r = (f32)(u32)color->r;
  work.vertices[3].u.els.color.g = (f32)(u32)color->g;
  work.vertices[3].u.els.color.b = (f32)(u32)color->b;
  work.vertices[3].u.els.color.a = (f32)(u32)color->a;
  work.vertices[3].u.els.recipZ = inv;
  work.vertices[3].u.els.u = sx;
  work.vertices[3].u.els.v = sy;
  RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, work.vertices, 4);
  RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
}
#pragma pop






























/* Retail reconstruction: state setup 0x2fe7d4-0x2fe880, vertex setup
   0x2fe888-0x2fe9cc, 40-iteration strip 0x2fe9e0-0x2feb60, and final
   vertex/draw path 0x2feb70-0x2fecbc. */
enum { BOSS_FAN_RIM_SEGMENTS = 40 };

// Provisional name: a triangle fan with centre and edge colours around 40 rim points is a circular fade shape by shape only, its fade-task use was not re-read
// FUN_002FE780
void btlScreenFadeDrawFan(f32 scale, const RwRGBA* centerColor, const RwRGBA* edgeColor, s32 blendMode, s32 testMode)
{
    RwCamera* camera;
    RwIm2DVertex vertices[BOSS_FAN_RIM_SEGMENTS + 2];
    RwIm2DVertex* vertex;
    f32 angle;
    f32 radius;
    f32 farZ;
    f32 reciprocalZ;
    f32 x;
    f32 y;
    u16 i;
    u16 vertexCount;

    camera = kwlnGetMainCamera();
    RwRenderStateSet(rwRENDERSTATESHADEMODE, rwSHADEMODEGOURAUD);
    RwRenderStateSet(rwRENDERSTATECULLMODE, rwCULLMODECULLNONE);
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, NULL);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, NULL);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, NULL);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, 1);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)blendMode);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)testMode);
    farZ = RwIm2DGetFarScreenZ();
    reciprocalZ = 1.0f / camera->farPlane;
    radius = scale * sqrtf(320.0f * 320.0f + 224.0f * 224.0f);
    angle = 0.0f;
    vertices[0].u.els.scrVertex.x = 320.0f;
    vertices[0].u.els.scrVertex.y = 224.0f;
    vertices[0].u.els.scrVertex.z = farZ;
    vertices[0].u.els.recipZ = reciprocalZ;
    vertices[0].u.els.color.r = (f32)(u32)centerColor->r;
    vertices[0].u.els.color.g = (f32)(u32)centerColor->g;
    vertices[0].u.els.color.b = (f32)(u32)centerColor->b;
    vertices[0].u.els.color.a = (f32)(u32)centerColor->a;
    vertexCount = 1;
    for (i = 0; i < BOSS_FAN_RIM_SEGMENTS; i++) {
        x = 320.0f + radius * cosf(angle);
        y = 224.0f + radius * sinf(angle);
        vertex = &vertices[vertexCount];
        vertex->u.els.scrVertex.x = x;
        vertex->u.els.scrVertex.y = y;
        vertex->u.els.scrVertex.z = farZ;
        vertex->u.els.recipZ = reciprocalZ;
        vertex->u.els.color.r = (f32)(u32)edgeColor->r;
        vertex->u.els.color.g = (f32)(u32)edgeColor->g;
        vertex->u.els.color.b = (f32)(u32)edgeColor->b;
        vertex->u.els.color.a = (f32)(u32)edgeColor->a;
        vertexCount++;
        angle += (f32)(6.283185307179586 / BOSS_FAN_RIM_SEGMENTS);
    }
    /* Close the fan at its first rim point. Retail copies XYZ at 002FEB78..94
       before installing the current far depth at 002FEB98. */
    vertices[vertexCount].u.els.scrVertex.x = vertices[1].u.els.scrVertex.x;
    vertices[vertexCount].u.els.scrVertex.y = vertices[1].u.els.scrVertex.y;
    vertices[vertexCount].u.els.scrVertex.z = vertices[1].u.els.scrVertex.z;
    vertices[vertexCount].u.els.scrVertex.z = farZ;
    vertices[vertexCount].u.els.recipZ = reciprocalZ;
    vertices[vertexCount].u.els.color.r = (f32)(u32)edgeColor->r;
    vertices[vertexCount].u.els.color.g = (f32)(u32)edgeColor->g;
    vertices[vertexCount].u.els.color.b = (f32)(u32)edgeColor->b;
    vertices[vertexCount].u.els.color.a = (f32)(u32)edgeColor->a;
    RwIm2DRenderPrimitive(rwPRIMTYPETRIFAN, vertices, sizeof(vertices) / sizeof(vertices[0]));
}

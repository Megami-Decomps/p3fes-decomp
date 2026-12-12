#include "Main/Battle/Result/br_friend.h"
#include "Main/Battle/Result/br_data.h"
#include "Main/Battle/Result/br_root.h"
#include "Main/Battle/Result/br_card.h"
#include "Main/Social/sfl_result.h"
#include "Main/Battle/Data/datEquipment.h"
#include "include_asm.h"




// TODO


#include "Main/Social/sfl_res.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Kosaka/k_assert.h"
#include "Main/Battle/Data/datPersona.h"
#include "Main/g_data.h"
#include "Main/Social/sfl_psel.h"
#include "Script/scrTraceCode.h"
#include "Main/Battle/Cmd/gc_pose.h"
#include "pcId.h"
#include "GameIds/personaIds.h"















/* W389 measured brRewardCupCardIsUseful opt_lifetimes on: nd 471 -> 465; object 1212/1216 -> 1212/1216. */

/* Removing this loses brRewardHasEntry (MATCH nd0 -> MISMATCH nd57) - measured W161. */



extern s32 printf(const char *, ...);
extern void brPanelDraw(void);
extern void brpParamDraw(void);
extern void brLvpnlDraw(void);
extern void brLvpnlShutdown(void);
extern void brpPersonaShutdown(void);
extern void brpParamShutdown(void);
extern void brLvpnlCreate(void);
extern void sflPselUpdate(void);
extern u32 sflCountIsActive(void);
extern void sflCountFadeOut(void);
extern void sflPselDraw(void);
extern void sflPselShutdown(void);
extern void sflScriptClearWork(void);
extern void sflDataSetupLayoutPanel(void *work);
extern void sflDataSetupFramePanel(void *work);
extern void pscModelSetSuitSpriteId(void *work, u32 a, u32 b);
extern void pscModelSetAxisScale(void *work, const f32 *value);
extern void pscModelSetSpriteRotation(void *work, const f32 *value);
extern void sflDataUpdatePanelModel(void *model);
extern void *sflResGetBaseSpriteData(void);
extern void sflPselAddIncomingPersona(u16 personaId);
extern void sflPselOpen(void);
extern void sflResRequestBaseArchive(void);
extern u32 gcResHasPendingRequests(void);
extern void *sflResGetBaseDataFile(s32 index);
extern void datSetMoney(u32 money);
extern u32 sflCardIsExiting(void);
extern void sflResRequestTutorialArchive(void);
/* Retail's calls in this unit (brfEvolvePartyPersona, brfGetPersonaLearnedSkillOrder, brfAddFriendExperience) hand datPersonaGetByPcId the caller's
 * register at full width: no `andi $a0, $a0, 0xffff` before the jal, and some pass no argument at all (a0 is still the
 * caller's pcId). Against a u16 prototype every call site narrows (g_data.c and btlUnit.c show that form), so br_friend
 * is the one unit that never saw the prototype: an old-style declaration under the canonical name, and this file must
 * not include datPersonaGetByPcId.h. */
DatPersonaWork* datPersonaGetByPcId();
void brRewardAdvanceState(void);
void *brRootUpdateShuffleRootTask(KwlnTask *task);
// Provisional name: never ran; the meaning of flags 0x1211..0x1219 (unnamed in g_flags.h) as 'equipment changed' rests on its single caller brfApplyEquipmentPresets (called when changedSlots != 0)
// FUN_001f9d70
void brfFlagEquipmentChanged(u32 pcId)
{
    switch ((u16)pcId) {
    case PC_YUKARI: datSetFlag(FLG_BRF_EQUIPMENT_CHANGED_YUKARI, 1); break;
    case PC_AIGIS: datSetFlag(FLG_BRF_EQUIPMENT_CHANGED_AIGIS, 1); break;
    case PC_MITSURU: datSetFlag(FLG_BRF_EQUIPMENT_CHANGED_MITSURU, 1); break;
    case PC_JUNPEI: datSetFlag(FLG_BRF_EQUIPMENT_CHANGED_JUNPEI, 1); break;
    case PC_AKIHIKO: datSetFlag(FLG_BRF_EQUIPMENT_CHANGED_AKIHIKO, 1); break;
    case PC_KEN: datSetFlag(FLG_BRF_EQUIPMENT_CHANGED_KEN, 1); break;
    case PC_SHINJIRO_OR_METIS: datSetFlag(FLG_BRF_EQUIPMENT_CHANGED_SHINJIRO_OR_METIS, 1); break;
    case PC_KOROMARU: datSetFlag(FLG_BRF_EQUIPMENT_CHANGED_KOROMARU, 1); break;
    default: K_ASSERT(false, 0x49); break;
    }
}

/* Give a party member experience: level up its persona and learn/forget skills.
 * datPersonaAddExp on the party member's persona, level-up check (datPersonaCanLevelUp), skill learning
 * (datPersonaSetSkill / datPersonaResetSkill). */
// FUN_001F9E90
void brfAddFriendExperience(s32 pcId, s32 exp)
{
    u16 partyMember;
    DatPersonaWork* persona;
    s32 previousLevel;
    DatPersonaLevelUpResult result;
    s32 firstSkill;
    s32 skillCount;
    s32 i;
    DatPersonaLearnEntry* skills;
    BrDataPartyLearnTable* row;
    BrDataPartyLearnTable* partyLearn;

    K_ASSERT(exp >= 0, 0x5e);
    partyMember = pcId;
    printf("friend %d\n", partyMember);
    switch (partyMember) {
    case PC_YUKARI:
    case PC_AIGIS:
    case PC_MITSURU:
    case PC_JUNPEI:
    case PC_FUUKA:
    case PC_AKIHIKO:
    case PC_KEN:
    case PC_SHINJIRO_OR_METIS:
    case PC_KOROMARU:
        break;
    default:
        K_ASSERT(false, 0x6f);
        break;
    }
    previousLevel = datGetLevel(pcId);
    persona = datPersonaGetByPcId(pcId);
    K_ASSERT(persona != NULL, 0x75);
    datPersonaAddExp(persona, exp);
    if (datPersonaCanLevelUp(persona) != 0) {
        datPersonaRollLevelUps(persona, &result);
        partyLearn = gDatPersonaPartyLearnTable;
        row = &partyLearn[persona->id - 0xc0];
        brDataFindLearnRange(row->skills, 0x20, persona->level, result.levelsGained,
                       &firstSkill, &skillCount);
        skills = &row->skills[firstSkill];
        datPersonaApplyLevelUps(persona, &result);
        for (i = 0; i < skillCount; i++, skills++) {
            switch (skills->type) {
            case 1:
                printf("add skill %x\n", skills->skillId);
                datPersonaSetSkill(persona, skills->skillId);
                break;
            case 2:
                printf("remove skill %x\n", skills->skillId);
                datPersonaResetSkill(persona, skills->skillId);
                break;
            }
        }
        printf("f%x lv up %d\n", partyMember, previousLevel);
    }
}

// Provisional name: 'friend' = party member (the module word); body gives each member the first preset at game init/new cycle
// FUN_001FA0D0
void brfInitFriendEquipment(void)
{
    DatEquipment equipment;
    s32 pcId;
    const BrDataEquipmentPreset* preset;

    for (pcId = 0; pcId < PC_MAX; pcId++) {
        switch (pcId) {
        case PC_YUKARI:
        case PC_AIGIS:
        case PC_MITSURU:
        case PC_JUNPEI:
        case PC_AKIHIKO:
        case PC_KEN:
        case PC_SHINJIRO_OR_METIS:
        case PC_KOROMARU:
            switch ((u16)pcId) {
            case PC_YUKARI:
                preset = sYukariEquipmentPresets;
                break;
            case PC_AIGIS:
                preset = sAigisEquipmentPresets;
                break;
            case PC_MITSURU:
                preset = sMitsuruEquipmentPresets;
                break;
            case PC_JUNPEI:
                preset = sJunpeiEquipmentPresets;
                break;
            case PC_AKIHIKO:
                preset = sAkihikoEquipmentPresets;
                break;
            case PC_KEN:
                preset = sKenEquipmentPresets;
                break;
            case PC_SHINJIRO_OR_METIS:
                preset = sShinjiroOrMetisEquipmentPresets;
                break;
            case PC_KOROMARU:
                preset = sKoromaruEquipmentPresets;
                break;
            default:
                K_ASSERT(false, 0x35);
                preset = NULL;
                break;
            }
            K_ASSERT(preset->level == 0, 0xc8);
            if (preset->equipmentIds[EQUIPMENT_TYPE_WEAPON] != 0) {
                datCreateEquipmentPlain(preset->equipmentIds[EQUIPMENT_TYPE_WEAPON], &equipment);
                datSetEquipmentRecord(pcId, EQUIPMENT_TYPE_WEAPON, &equipment);
                datSetEquipmentIdx(pcId, EQUIPMENT_TYPE_WEAPON, EQUIPMENT_TYPE_WEAPON);
            }
            if (preset->equipmentIds[EQUIPMENT_TYPE_ARMOR] != 0) {
                datCreateEquipmentPlain(preset->equipmentIds[EQUIPMENT_TYPE_ARMOR], &equipment);
                datSetEquipmentRecord(pcId, EQUIPMENT_TYPE_ARMOR, &equipment);
                datSetEquipmentIdx(pcId, EQUIPMENT_TYPE_ARMOR, EQUIPMENT_TYPE_ARMOR);
            }
            if (preset->equipmentIds[EQUIPMENT_TYPE_BOOTS] != 0) {
                datCreateEquipmentPlain(preset->equipmentIds[EQUIPMENT_TYPE_BOOTS], &equipment);
                datSetEquipmentRecord(pcId, EQUIPMENT_TYPE_BOOTS, &equipment);
                datSetEquipmentIdx(pcId, EQUIPMENT_TYPE_BOOTS, EQUIPMENT_TYPE_BOOTS);
            }
            if (preset->equipmentIds[EQUIPMENT_TYPE_ACCESSORY] != 0) {
                datCreateEquipmentPlain(preset->equipmentIds[EQUIPMENT_TYPE_ACCESSORY], &equipment);
                datSetEquipmentRecord(pcId, EQUIPMENT_TYPE_ACCESSORY, &equipment);
                datSetEquipmentIdx(pcId, EQUIPMENT_TYPE_ACCESSORY, EQUIPMENT_TYPE_ACCESSORY);
            }
            break;
        case PC_FUUKA:
            // Fuuka uses fixed equipment IDs instead of a level-based preset.
            datCreateEquipmentPlain(0xfe, &equipment);
            datSetEquipmentRecord(pcId, EQUIPMENT_TYPE_WEAPON, &equipment);
            datSetEquipmentIdx(pcId, EQUIPMENT_TYPE_WEAPON, EQUIPMENT_TYPE_WEAPON);
            datCreateEquipmentPlain(0x43f, &equipment);
            datSetEquipmentRecord(pcId, EQUIPMENT_TYPE_ARMOR, &equipment);
            datSetEquipmentIdx(pcId, EQUIPMENT_TYPE_ARMOR, EQUIPMENT_TYPE_ARMOR);
            datCreateEquipmentPlain(0x821, &equipment);
            datSetEquipmentRecord(pcId, EQUIPMENT_TYPE_BOOTS, &equipment);
            datSetEquipmentIdx(pcId, EQUIPMENT_TYPE_BOOTS, EQUIPMENT_TYPE_BOOTS);
            datCreateEquipmentPlain(0xc47, &equipment);
            datSetEquipmentRecord(pcId, EQUIPMENT_TYPE_ACCESSORY, &equipment);
            datSetEquipmentIdx(pcId, EQUIPMENT_TYPE_ACCESSORY, EQUIPMENT_TYPE_ACCESSORY);
        }
    }
}


// FUN_001fa450
void brfUpdateFriendEquip(void)
{
    s32 busy;

    busy = datGetScenarioMode();
    if (busy == 0) {
        printf("brfUpdateFriendEquip\n");
        brfApplyEquipmentPresets(PC_YUKARI);
        brfApplyEquipmentPresets(PC_AIGIS);
        brfApplyEquipmentPresets(PC_MITSURU);
        brfApplyEquipmentPresets(PC_JUNPEI);
        brfApplyEquipmentPresets(PC_AKIHIKO);
        brfApplyEquipmentPresets(PC_KEN);
        brfApplyEquipmentPresets(PC_SHINJIRO_OR_METIS);
        brfApplyEquipmentPresets(PC_KOROMARU);
    }
}
/* measured: brfApplyEquipmentPresets nd 746 -> 0 with scoped propagation disabled; preserve
 * the separate original and working slot masks and the narrow free-slot scans. */
#pragma push
#pragma opt_propagation off
// FUN_001FA4F0
void brfApplyEquipmentPresets(u32 pcId)
{
    s32 firstIndex;
    s32 indexCount;
    DatEquipment record;
    s32 i;
    s32 level;
    u16 boots;
    u16 accessory;
    s32 weaponRating;
    s32 armorRating;
    s32 bootsRating;
    s32 accessoryRating;
    u16 weapon;
    u16 armor;
    const BrDataEquipmentPreset* presets;
    const BrDataEquipmentPreset* preset;
    u32 occupiedSlots;
    u32 originalSlots;
    u32 changedSlots;
    s32 previousLevel;
    s32 partyIndex;
    s16 member;

    partyIndex = (u16)pcId;
    switch (partyIndex) {
    case PC_YUKARI:
    case PC_AIGIS:
    case PC_MITSURU:
    case PC_JUNPEI:
    case PC_AKIHIKO:
    case PC_KEN:
    case PC_SHINJIRO_OR_METIS:
    case PC_KOROMARU:
        break;
    default:
        K_ASSERT(false, 0x136);
        break;
    }
    member = pcId;
    level = datGetLevel(member);
    previousLevel = datGetEquipPresetLevel(partyIndex);
    if (previousLevel < level) {
        switch (partyIndex) {
        case PC_YUKARI:
            presets = sYukariEquipmentPresets;
            break;
        case PC_AIGIS:
            presets = sAigisEquipmentPresets;
            break;
        case PC_MITSURU:
            presets = sMitsuruEquipmentPresets;
            break;
        case PC_JUNPEI:
            presets = sJunpeiEquipmentPresets;
            break;
        case PC_AKIHIKO:
            presets = sAkihikoEquipmentPresets;
            break;
        case PC_KEN:
            presets = sKenEquipmentPresets;
            break;
        case PC_SHINJIRO_OR_METIS:
            presets = sShinjiroOrMetisEquipmentPresets;
            break;
        case PC_KOROMARU:
            presets = sKoromaruEquipmentPresets;
            break;
        default:
            K_ASSERT(false, 0x35);
            presets = NULL;
            break;
        }
        brDataFindEquipmentPresetRange(presets, previousLevel, level - previousLevel, &firstIndex, &indexCount);
        preset = &presets[firstIndex];
        originalSlots = 0;
        changedSlots = 0;
        {
            s16 equippedSlot = datGetEquipmentIdx(member, EQUIPMENT_TYPE_WEAPON);
            if (equippedSlot != -1) {
                weapon = datGetEquipmentId(member, equippedSlot);
                weaponRating = ((const DatWeaponRecord*)datGetWeaponRecord(weapon))->upgradeRating;
                originalSlots |= (1 << EQUIPMENT_TYPE_WEAPON);
            }
        }
        {
            s16 equippedSlot = datGetEquipmentIdx(member, EQUIPMENT_TYPE_ARMOR);
            if (equippedSlot != -1) {
                armor = datGetEquipmentId(member, equippedSlot);
                armorRating = ((const DatArmorRecord*)datGetArmorRecord(armor))->upgradeRating;
                originalSlots |= (1 << EQUIPMENT_TYPE_ARMOR);
            }
        }
        {
            s16 equippedSlot = datGetEquipmentIdx(member, EQUIPMENT_TYPE_BOOTS);
            if (equippedSlot != -1) {
                boots = datGetEquipmentId(member, equippedSlot);
                bootsRating = ((const DatFootwearRecord*)datGetFootwearRecord(boots))->upgradeRating;
                originalSlots |= (1 << EQUIPMENT_TYPE_BOOTS);
            }
        }
        {
            s16 equippedSlot = datGetEquipmentIdx(member, EQUIPMENT_TYPE_ACCESSORY);
            if (equippedSlot != -1) {
                accessory = datGetEquipmentId(member, equippedSlot);
                accessoryRating = ((const DatAccessoryRecord*)datGetAccessoryRecord(accessory))->upgradeRating;
                originalSlots |= (1 << EQUIPMENT_TYPE_ACCESSORY);
            }
        }
        // Track the best available item in each slot over the newly unlocked rows.
        occupiedSlots = originalSlots;
        for (i = 0; i < indexCount; i++, preset++) {
            if (preset->equipmentIds[EQUIPMENT_TYPE_WEAPON] > 0) {
                s32 rating = ((const DatWeaponRecord*)datGetWeaponRecord(preset->equipmentIds[EQUIPMENT_TYPE_WEAPON]))->upgradeRating;
                if (occupiedSlots & (1 << EQUIPMENT_TYPE_WEAPON)) {
                    if (weaponRating < rating) {
                        weapon = preset->equipmentIds[EQUIPMENT_TYPE_WEAPON];
                        weaponRating = rating;
                        changedSlots |= (1 << EQUIPMENT_TYPE_WEAPON);
                    }
                } else {
                    weapon = preset->equipmentIds[EQUIPMENT_TYPE_WEAPON];
                    weaponRating = rating;
                    occupiedSlots |= (1 << EQUIPMENT_TYPE_WEAPON);
                    changedSlots |= (1 << EQUIPMENT_TYPE_WEAPON);
                }
            }
            if (preset->equipmentIds[EQUIPMENT_TYPE_ARMOR] > 0) {
                s32 rating = ((const DatArmorRecord*)datGetArmorRecord(preset->equipmentIds[EQUIPMENT_TYPE_ARMOR]))->upgradeRating;
                if (occupiedSlots & (1 << EQUIPMENT_TYPE_ARMOR)) {
                    if (armorRating < rating) {
                        armor = preset->equipmentIds[EQUIPMENT_TYPE_ARMOR];
                        armorRating = rating;
                        changedSlots |= (1 << EQUIPMENT_TYPE_ARMOR);
                    }
                } else {
                    armor = preset->equipmentIds[EQUIPMENT_TYPE_ARMOR];
                    armorRating = rating;
                    occupiedSlots |= (1 << EQUIPMENT_TYPE_ARMOR);
                    changedSlots |= (1 << EQUIPMENT_TYPE_ARMOR);
                }
            }
            if (preset->equipmentIds[EQUIPMENT_TYPE_BOOTS] > 0) {
                s32 rating = ((const DatFootwearRecord*)datGetFootwearRecord(preset->equipmentIds[EQUIPMENT_TYPE_BOOTS]))->upgradeRating;
                if (occupiedSlots & (1 << EQUIPMENT_TYPE_BOOTS)) {
                    if (bootsRating < rating) {
                        boots = preset->equipmentIds[EQUIPMENT_TYPE_BOOTS];
                        bootsRating = rating;
                        changedSlots |= (1 << EQUIPMENT_TYPE_BOOTS);
                    }
                } else {
                    boots = preset->equipmentIds[EQUIPMENT_TYPE_BOOTS];
                    bootsRating = rating;
                    occupiedSlots |= (1 << EQUIPMENT_TYPE_BOOTS);
                    changedSlots |= (1 << EQUIPMENT_TYPE_BOOTS);
                }
            }
            if (preset->equipmentIds[EQUIPMENT_TYPE_ACCESSORY] > 0) {
                s32 rating = ((const DatAccessoryRecord*)datGetAccessoryRecord(preset->equipmentIds[EQUIPMENT_TYPE_ACCESSORY]))->upgradeRating;
                if (occupiedSlots & (1 << EQUIPMENT_TYPE_ACCESSORY)) {
                    if (accessoryRating < rating) {
                        accessory = preset->equipmentIds[EQUIPMENT_TYPE_ACCESSORY];
                        accessoryRating = rating;
                        changedSlots |= (1 << EQUIPMENT_TYPE_ACCESSORY);
                    }
                } else {
                    accessory = preset->equipmentIds[EQUIPMENT_TYPE_ACCESSORY];
                    accessoryRating = rating;
                    occupiedSlots |= (1 << EQUIPMENT_TYPE_ACCESSORY);
                    changedSlots |= (1 << EQUIPMENT_TYPE_ACCESSORY);
                }
            }
        }
        // Replace equipment already in a slot, or use the first empty inventory slot.
        if (changedSlots & (1 << EQUIPMENT_TYPE_WEAPON)) {
            s32 destination;
            datCreateEquipmentPlain(weapon, &record);
            if (originalSlots & (1 << EQUIPMENT_TYPE_WEAPON)) {
                destination = datGetEquipmentIdx(member, EQUIPMENT_TYPE_WEAPON);
                if (datIsPartyEquipmentPlayerSupplied(partyIndex, EQUIPMENT_TYPE_WEAPON)) {
                    datSaveWornEquipment(pcId, EQUIPMENT_TYPE_WEAPON, destination);
                    datClearPartyEquipmentPlayerSupplied(partyIndex, destination);
                }
                datSetEquipmentRecord(member, destination, &record);
            } else {
                s16 slotOwner;
                K_ASSERT(datGetEquipmentIdx(member, EQUIPMENT_TYPE_WEAPON) == -1, 0x1df);
                destination = 0;
                slotOwner = member;
                for (; destination < 4; destination++) {
                    if (datGetEquipmentId(slotOwner, destination) == 0) {
                        break;
                    }
                }
                datSetEquipmentRecord(member, destination, &record);
            }
        }
        if (changedSlots & (1 << EQUIPMENT_TYPE_ARMOR)) {
            s32 destination;
            datCreateEquipmentPlain(armor, &record);
            if (originalSlots & (1 << EQUIPMENT_TYPE_ARMOR)) {
                destination = datGetEquipmentIdx(member, EQUIPMENT_TYPE_ARMOR);
                if (datIsPartyEquipmentPlayerSupplied(partyIndex, EQUIPMENT_TYPE_ARMOR)) {
                    datSaveWornEquipment(pcId, EQUIPMENT_TYPE_ARMOR, destination);
                    datClearPartyEquipmentPlayerSupplied(partyIndex, destination);
                }
                datSetEquipmentRecord(member, destination, &record);
            } else {
                s16 slotOwner;
                K_ASSERT(datGetEquipmentIdx(member, EQUIPMENT_TYPE_ARMOR) == -1, 0x1f7);
                destination = 0;
                slotOwner = member;
                for (; destination < 4; destination++) {
                    if (datGetEquipmentId(slotOwner, destination) == 0) {
                        break;
                    }
                }
                datSetEquipmentRecord(member, destination, &record);
            }
        }
        if (changedSlots & (1 << EQUIPMENT_TYPE_BOOTS)) {
            s32 destination;
            datCreateEquipmentPlain(boots, &record);
            if (originalSlots & (1 << EQUIPMENT_TYPE_BOOTS)) {
                destination = datGetEquipmentIdx(member, EQUIPMENT_TYPE_BOOTS);
                if (datIsPartyEquipmentPlayerSupplied(partyIndex, EQUIPMENT_TYPE_BOOTS)) {
                    datSaveWornEquipment(pcId, EQUIPMENT_TYPE_BOOTS, destination);
                    datClearPartyEquipmentPlayerSupplied(partyIndex, destination);
                }
                datSetEquipmentRecord(member, destination, &record);
            } else {
                s16 slotOwner;
                K_ASSERT(datGetEquipmentIdx(member, EQUIPMENT_TYPE_BOOTS) == -1, 0x210);
                destination = 0;
                slotOwner = member;
                for (; destination < 4; destination++) {
                    if (datGetEquipmentId(slotOwner, destination) == 0) {
                        break;
                    }
                }
                datSetEquipmentRecord(member, destination, &record);
            }
        }
        if (changedSlots & (1 << EQUIPMENT_TYPE_ACCESSORY)) {
            s16 slotOwner;
            s32 destination;
            datCreateEquipmentPlain(accessory, &record);
            if (originalSlots & (1 << EQUIPMENT_TYPE_ACCESSORY)) {
                destination = datGetEquipmentIdx(member, EQUIPMENT_TYPE_ACCESSORY);
                if (datIsPartyEquipmentPlayerSupplied(partyIndex, EQUIPMENT_TYPE_ACCESSORY)) {
                    datSaveWornEquipment(pcId, EQUIPMENT_TYPE_ACCESSORY, destination);
                    datClearPartyEquipmentPlayerSupplied(partyIndex, destination);
                }
                datSetEquipmentRecord(member, destination, &record);
            } else {
                K_ASSERT(datGetEquipmentIdx(member, EQUIPMENT_TYPE_ACCESSORY) == -1, 0x229);
                destination = 0;
                slotOwner = member;
                for (; destination < 4; destination++) {
                    if (datGetEquipmentId(slotOwner, destination) == 0) {
                        break;
                    }
                }
                datSetEquipmentRecord(member, destination, &record);
            }
        }
        if (changedSlots != 0) {
            brfFlagEquipmentChanged(pcId);
        }
        datSetEquipPresetLevel(partyIndex, level);
    }
}
#pragma pop
/* measured: brfEvolvePartyPersonaCommand nd 8 -> 0; retain the narrow snapshot owner and
 * the full-width evolution ID through their separate call paths. */
#pragma push
#pragma opt_propagation off
// FUN_001FAEA0
u32 brfEvolvePartyPersonaCommand(void)
{
    u8 bonusStats[PERSONA_STAT_MAX];
    u16 statOwner = scrGetIntPara(0);
    s32 pcId = statOwner;
    DatPersonaWork* original = datPersonaGetByPcId(statOwner);

    if (datGetScenarioMode() == 0 && original != NULL) {
        s32 stat;
        for (stat = 0; stat < PERSONA_STAT_MAX; stat++) {
            bonusStats[stat] = datPersonaGetBonusStat(original, stat);
        }
    }
    switch ((u16)pcId) {
    case PC_HERO:
        if (datGetScenarioMode() != 0 && original->id == PERSONA_ATHENA) {
            datPersonaAddHeroPersona(PERSONA_ORPHEUS);
            datPersonaEquipHeroPersonaById(PERSONA_ORPHEUS);
            datPersonaRemoveHeroPersonaById(original->id);
        }
        break;
    case PC_YUKARI:
        if (original->id == PERSONA_IO) {
            brfEvolvePartyPersona(pcId, PERSONA_ISIS);
        }
        break;
    case PC_AIGIS:
        if (original->id == PERSONA_PALLADION) {
            brfEvolvePartyPersona(pcId, PERSONA_ATHENA);
        }
        break;
    case PC_MITSURU:
        if (original->id == PERSONA_PENTHESILEA) {
            brfEvolvePartyPersona(pcId, PERSONA_ARTEMISIA);
        }
        break;
    case PC_JUNPEI:
        if (original->id == PERSONA_HERMES) {
            brfEvolvePartyPersona(pcId, PERSONA_TRISMEGISTUS);
        }
        break;
    case PC_FUUKA:
        if (original->id == PERSONA_LUCIA) {
            brfEvolvePartyPersona(pcId, PERSONA_JUNO);
        }
        break;
    case PC_AKIHIKO:
        if (original->id == PERSONA_POLYDEUCES) {
            brfEvolvePartyPersona(pcId, PERSONA_CAESAR);
        }
        break;
    case PC_KEN:
        if (original->id == PERSONA_NEMESIS) {
            brfEvolvePartyPersona(pcId, PERSONA_KALA_NEMI);
        }
        break;
    default:
        K_ASSERT(false, 0x2ca);
        break;
    }
    /* Retail repeats the save test (001faed4 and 001fb0c4); the setter at
     * 001fb0f8 reuses the snapshot with no separate initialization. */
    if (datGetScenarioMode() == 0 && original != NULL) {
        s32 stat;
        for (stat = 0; stat < PERSONA_STAT_MAX; stat++) {
            u16 id = stat;
            u8 bonus = bonusStats[stat];
            datPersonaSetBonusStatByPcId(statOwner, id, bonus);
        }
    }
    return 1;
}
#pragma pop


// Provisional name: never ran; 'Evolve' = switch a party member to a new persona id keeping the level (caller brfEvolvePartyPersonaCommand)
// FUN_001fb130
void brfEvolvePartyPersona(s32 pcId, s32 personaId)
{
    DatPersonaWork* persona;
    u32 skill;
    u16 level;
    /* Retail's view in this function (config/retail_view_allowlist.txt): the caller's two words go to datPersonaSetPcPersona unconverted, with no andi 0xFFFF. */
    extern u32 datPersonaSetPcPersona();

    persona = datPersonaGetByPcId();
    level = persona->level;
    datPersonaSetPcPersona(pcId, personaId);
    persona = datPersonaGetByPcId(pcId);
    skill = datPersonaGetExpForLevel(persona, level);
    brfAddFriendExperience(pcId, skill);
}

// FUN_001FB1B0
s32 brfGetPersonaLearnedSkillOrder(u32 source, u16 skillId)
{
    DatPersonaWork* persona;

    persona = datPersonaGetByPcId();
    return datPersonaGetLevelLearnedSkillOrder(persona->id, skillId);
}

// W389 residual nd2: the sole differing instruction is commutative mul.s operand order (retail f0*f1 vs. ours f1*f0); this is a documented compiler floor.
/* W389 measured brDataAdjustPersonaExperience opt_dead_assignments off: nd 260 -> 219; object 580/592 -> 584/592. */





#include "Main/Battle/Result/br_panel.h"
#include "Main/Battle/Result/br_res.h"
#include "Main/Social/sfl_script.h"
#include "h_fade.h"
#include "rw/rwcore.h"
#include "rw/rprandom.h"
#include "Battle/battle.h"
#include "libc.h"




/* Result-resource and data helpers not yet described by public headers. */
 

















/* Retail 0x1f13f0-0x1f1a64: level-up propagation, hero/party EXP, and
 * newly learned-skill collection. */










#pragma opt_propagation reset












/* Retail 0x1f3270-0x1f4648: reconstructed result-card selection and reward dispatch. */






















/* Retail reconstruction spans 0x001f6630-0x001f6a5c: reward reset, card setup, and two indexed animation passes. */




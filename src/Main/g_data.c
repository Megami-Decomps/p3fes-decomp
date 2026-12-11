#include "rw/rwcore.h"
#include "Main/datAuxData.h"
#include "nmMesWindow.h"
#include "Main/g_data.h"
#include "Main/datSkill.h"
#include "Event/Fcl/fclPublic.h"
#include "Main/Battle/Data/datEquipment.h"
#include "include_asm.h"
#include "Main/datSocialLink.h"
#include "Main/Battle/Data/datCalc.h"
#include "Kosaka/k_assert.h"
#include "Script/scrTraceCode.h"
#include "temporary.h"
#include "datCalendar.h"
#include "rw/rprandom.h"
#include "Scene/mt_sceneFunc.h"
#include "comuTable.h"
#include "comuSasoi.h"
#include "GameIds/itemIds.h"
#include "pcId.h"
#include "GameIds/socialLinkIds.h"
#include "g_flags.h"




// The social link block of the hero status, which starts at activeSocialLink.
#define SOCIAL_LINK_BLOCK (&gGlobalWork.heroStatus.socialLink)
#define SOCIAL_DATA_POINTS_OFFSET 0xD2
#define SOCIAL_DATA_COUNTER_OFFSET 0xD6
extern s16* Comu_GetDaysToReverseDefaults(void);
extern void datAddSocialLinkDate(DatSocialLinkDate date);
extern u32 datCreateEquipmentRolled(s16 itemId, DatEquipment* itemData);


// 005dc050
static const u32 sPlayerExpThreshold[MAX_CHARACTER_LEVEL] = 
{
    0, 20, 47, 99, 185, 312, 490, 726, 1030,
    1410, 1873, 2429, 3085, 3851, 4735, 5744, 6888, 8174,
    9612, 11210, 12975, 14917, 17043, 19363, 21885, 24616, 27566,
    30742, 34154, 37810, 41717, 45885, 50321, 55035, 60035, 65328,
    70924, 76830, 83056, 89610, 96499, 103733, 111319, 119267, 127585,
    136280, 145362, 154838, 164718, 175010, 185721, 196861, 208437, 220459,
    232935, 245872, 259280, 273166, 287540, 302410, 317783, 333669, 350075,
    367011, 384485, 402504, 421078, 440214, 459922, 480210, 501085, 522557,
    544633, 567323, 590635, 614576, 639156, 664382, 690264, 716810, 744027,
    771925, 800511, 829795, 859785, 890488, 921914, 954070, 986966, 1020610,
    1055009, 1090173, 1126109, 1162827, 1200335, 1238640, 1277752, 1317678, 1358428,
};

static const s16 academicLevelThreshold[6] = { 0, 20, 80, 140, 200, 260 }; // 005e3068
static const s16 charmLevelThreshold[6] =    { 0, 15, 30, 45, 60, 80 };    // 005e3078
static const s16 courageLevelThreshold[6] =  { 0, 15, 30, 45, 60, 80 };    // 005e3088

static s16 sSavedPartyIds[4]; // 007cdfa8
static u32 sScenarioMode;     // 007cdfa4. See enum 'ScenarioMode'

DatGlobal gGlobalWork; // 00836200
DatPc gPcs[PC_MAX];    // 00833948

extern u32 gSpecialStatusMessage;
extern u8 DAT_00830000_a[];
extern u8 DAT_00830000_b[];
extern u8 DAT_00830000_c[];


const s8 gDatSocialLinkArcana[30] = // 005e3220
{
    1, 2, 3, 4, 5, 6, 7, 3, 4, 22, 12, 9, 8, 8, 8, 9,
    10, 11, 11, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21,
};
extern u16 D_00831CE0[];
typedef const char* DatNameRow[5]; // 0x14 bytes: name pointers indexed by field
static const DatNameRow sDatWeaponNames[257] = // 005dddc0
{
    { "Dummy", "Dummy", "Dummy", "Dummy", "Dummy" },
    { "Imitation Katana", "Imitation Katana", "Imitation Katana", "Imitation Katana", "Imitation Katana" },
    { "Outenta Mitsuyo", "Outenta Mitsuyo", "Outenta Mitsuyo", "Outenta Mitsuyo", "Outenta Mitsuyo" },
    { "Mikazuki Munechika", "Mikazuki Munechika", "Mikazuki Munechika", "Mikazuki Munechika", "Mikazuki Munechika" },
    { "Myohou Muramasa", "Myohou Muramasa", "Myohou Muramasa", "Myohou Muramasa", "Myohou Muramasa" },
    { "Onimaru Kunitsuna", "Onimaru Kunitsuna", "Onimaru Kunitsuna", "Onimaru Kunitsuna", "Onimaru Kunitsuna" },
    { "Juzumaru", "Juzumaru", "Juzumaru", "Juzumaru", "Juzumaru" },
    { "Kishido Blade", "Kishido Blade", "Kishido Blade", "Kishido Blade", "Kishido Blade" },
    { "Two-handed Sword", "Two-handed Sword", "Two-handed Sword", "Two-handed Sword", "Two-handed Sword" },
    { "Claymore", "Claymore", "Claymore", "Claymore", "Claymore" },
    { "Deathbringer", "Deathbringer", "Deathbringer", "Deathbringer", "Deathbringer" },
    { "Apocalypse", "Apocalypse", "Apocalypse", "Apocalypse", "Apocalypse" },
    { "Balmung", "Balmung", "Balmung", "Balmung", "Balmung" },
    { "Bastard Sword", "Bastard Sword", "Bastard Sword", "Bastard Sword", "Bastard Sword" },
    { "0x00E", "0x00E", "0x00E", "0x00E", "0x00E" },
    { "0x00F", "0x00F", "0x00F", "0x00F", "0x00F" },
    { "Dark Slayer", "Dark Slayer", "Dark Slayer", "Dark Slayer", "Dark Slayer" },
    { "Galahad's Sword", "Galahad's Sword", "Galahad's Sword", "Galahad's Sword", "Galahad's Sword" },
    { "Zweihander", "Zweihander", "Zweihander", "Zweihander", "Zweihander" },
    { "Basic Katana", "Basic Katana", "Basic Katana", "Basic Katana", "Basic Katana" },
    { "Basic Sword", "Basic Sword", "Basic Sword", "Basic Sword", "Basic Sword" },
    { "Basic Longsword", "Basic Longsword", "Basic Longsword", "Basic Longsword", "Basic Longsword" },
    { "Spiked Bat", "Spiked Bat", "Spiked Bat", "Spiked Bat", "Spiked Bat" },
    { "Laevateinn", "Laevateinn", "Laevateinn", "Laevateinn", "Laevateinn" },
    { "Masakado's Katana", "Masakado's Katana", "Masakado's Katana", "Masakado's Katana", "Masakado's Katana" },
    { "All-purpose Katana", "All-purpose Katana", "All-purpose Katana", "All-purpose Katana", "All-purpose Katana" },
    { "0x01A", "0x01A", "0x01A", "0x01A", "0x01A" },
    { "Tsubaki-maru", "Tsubaki-maru", "Tsubaki-maru", "Tsubaki-maru", "Tsubaki-maru" },
    { "Raikou", "Raikou", "Raikou", "Raikou", "Raikou" },
    { "Tobi-botaru", "Tobi-botaru", "Tobi-botaru", "Tobi-botaru", "Tobi-botaru" },
    { "0x01E", "0x01E", "0x01E", "0x01E", "0x01E" },
    { "0x01F", "0x01F", "0x01F", "0x01F", "0x01F" },
    { "Rapier", "Rapier", "Rapier", "Rapier", "Rapier" },
    { "Elegant Fleuret", "Elegant Fleuret", "Elegant Fleuret", "Elegant Fleuret", "Elegant Fleuret" },
    { "Skrep", "Skrep", "Skrep", "Skrep", "Skrep" },
    { "Damascus Rapier", "Damascus Rapier", "Damascus Rapier", "Damascus Rapier", "Damascus Rapier" },
    { "Main Gauche", "Main Gauche", "Main Gauche", "Main Gauche", "Main Gauche" },
    { "Night Falcon", "Night Falcon", "Night Falcon", "Night Falcon", "Night Falcon" },
    { "Saber", "Saber", "Saber", "Saber", "Saber" },
    { "Tizona", "Tizona", "Tizona", "Tizona", "Tizona" },
    { "Silver Saber", "Silver Saber", "Silver Saber", "Silver Saber", "Silver Saber" },
    { "Sol Blade", "Sol Blade", "Sol Blade", "Sol Blade", "Sol Blade" },
    { "0x02A", "0x02A", "0x02A", "0x02A", "0x02A" },
    { "Ascalon", "Ascalon", "Ascalon", "Ascalon", "Ascalon" },
    { "Shortsword", "Shortsword", "Shortsword", "Shortsword", "Shortsword" },
    { "Gimlet", "Gimlet", "Gimlet", "Gimlet", "Gimlet" },
    { "Gladius", "Gladius", "Gladius", "Gladius", "Gladius" },
    { "Sin Blade", "Sin Blade", "Sin Blade", "Sin Blade", "Sin Blade" },
    { "Aroundight", "Aroundight", "Aroundight", "Aroundight", "Aroundight" },
    { "Excalibur", "Excalibur", "Excalibur", "Excalibur", "Excalibur" },
    { "Mother Rapier", "Mother Rapier", "Mother Rapier", "Mother Rapier", "Mother Rapier" },
    { "Mother Saber", "Mother Saber", "Mother Saber", "Mother Saber", "Mother Saber" },
    { "Mother Epee", "Mother Epee", "Mother Epee", "Mother Epee", "Mother Epee" },
    { "Steel Pipe", "Steel Pipe", "Steel Pipe", "Steel Pipe", "Steel Pipe" },
    { "Deus Xiphos", "Deus Xiphos", "Deus Xiphos", "Deus Xiphos", "Deus Xiphos" },
    { "Lucifer's Blade", "Lucifer's Blade", "Lucifer's Blade", "Lucifer's Blade", "Lucifer's Blade" },
    { "0x038", "0x038", "0x038", "0x038", "0x038" },
    { "0x039", "0x039", "0x039", "0x039", "0x039" },
    { "0x03A", "0x03A", "0x03A", "0x03A", "0x03A" },
    { "0x03B", "0x03B", "0x03B", "0x03B", "0x03B" },
    { "0x03C", "0x03C", "0x03C", "0x03C", "0x03C" },
    { "0x03D", "0x03D", "0x03D", "0x03D", "0x03D" },
    { "0x03E", "0x03E", "0x03E", "0x03E", "0x03E" },
    { "0x03F", "0x03F", "0x03F", "0x03F", "0x03F" },
    { "0x040", "0x040", "0x040", "0x040", "0x040" },
    { "Sonic Fist", "Sonic Fist", "Sonic Fist", "Sonic Fist", "Sonic Fist" },
    { "Fists of Fury", "Fists of Fury", "Fists of Fury", "Fists of Fury", "Fists of Fury" },
    { "Supreme Gloves", "Supreme Gloves", "Supreme Gloves", "Supreme Gloves", "Supreme Gloves" },
    { "Pugilist's Fists", "Pugilist's Fists", "Pugilist's Fists", "Pugilist's Fists", "Pugilist's Fists" },
    { "Golden Gloves", "Golden Gloves", "Golden Gloves", "Golden Gloves", "Golden Gloves" },
    { "Champion Gloves", "Champion Gloves", "Champion Gloves", "Champion Gloves", "Champion Gloves" },
    { "Kaiser Knuckles", "Kaiser Knuckles", "Kaiser Knuckles", "Kaiser Knuckles", "Kaiser Knuckles" },
    { "Crusher Fist", "Crusher Fist", "Crusher Fist", "Crusher Fist", "Crusher Fist" },
    { "Brass Knuckles", "Brass Knuckles", "Brass Knuckles", "Brass Knuckles", "Brass Knuckles" },
    { "Blood Baghnakh", "Blood Baghnakh", "Blood Baghnakh", "Blood Baghnakh", "Blood Baghnakh" },
    { "Titanic Knuckles", "Titanic Knuckles", "Titanic Knuckles", "Titanic Knuckles", "Titanic Knuckles" },
    { "Wings of Vanth", "Wings of Vanth", "Wings of Vanth", "Wings of Vanth", "Wings of Vanth" },
    { "Beast Fangs", "Beast Fangs", "Beast Fangs", "Beast Fangs", "Beast Fangs" },
    { "Wicked Cestus", "Wicked Cestus", "Wicked Cestus", "Wicked Cestus", "Wicked Cestus" },
    { "Bladefist", "Bladefist", "Bladefist", "Bladefist", "Bladefist" },
    { "Double Ziggurat", "Double Ziggurat", "Double Ziggurat", "Double Ziggurat", "Double Ziggurat" },
    { "Dragon Fangs", "Dragon Fangs", "Dragon Fangs", "Dragon Fangs", "Dragon Fangs" },
    { "Root Gloves", "Root Gloves", "Root Gloves", "Root Gloves", "Root Gloves" },
    { "Root Knuckles", "Root Knuckles", "Root Knuckles", "Root Knuckles", "Root Knuckles" },
    { "Root Cestus", "Root Cestus", "Root Cestus", "Root Cestus", "Root Cestus" },
    { "Jack's Gloves", "Jack's Gloves", "Jack's Gloves", "Jack's Gloves", "Jack's Gloves" },
    { "Sabazios", "Sabazios", "Sabazios", "Sabazios", "Sabazios" },
    { "Evil Gloves", "Evil Gloves", "Evil Gloves", "Evil Gloves", "Evil Gloves" },
    { "0x058", "0x058", "0x058", "0x058", "0x058" },
    { "0x059", "0x059", "0x059", "0x059", "0x059" },
    { "0x05A", "0x05A", "0x05A", "0x05A", "0x05A" },
    { "0x05B", "0x05B", "0x05B", "0x05B", "0x05B" },
    { "0x05C", "0x05C", "0x05C", "0x05C", "0x05C" },
    { "0x05D", "0x05D", "0x05D", "0x05D", "0x05D" },
    { "0x05E", "0x05E", "0x05E", "0x05E", "0x05E" },
    { "0x05F", "0x05F", "0x05F", "0x05F", "0x05F" },
    { "Staff of Guts", "Staff of Guts", "Staff of Guts", "Staff of Guts", "Staff of Guts" },
    { "0x061", "0x061", "0x061", "0x061", "0x061" },
    { "Megaton Rod", "Megaton Rod", "Megaton Rod", "Megaton Rod", "Megaton Rod" },
    { "0x063", "0x063", "0x063", "0x063", "0x063" },
    { "Night Stalker", "Night Stalker", "Night Stalker", "Night Stalker", "Night Stalker" },
    { "Staff of Wrath", "Staff of Wrath", "Staff of Wrath", "Staff of Wrath", "Staff of Wrath" },
    { "0x066", "0x066", "0x066", "0x066", "0x066" },
    { "Cross Rod", "Cross Rod", "Cross Rod", "Cross Rod", "Cross Rod" },
    { "Guillotine Axe", "Guillotine Axe", "Guillotine Axe", "Guillotine Axe", "Guillotine Axe" },
    { "Heavy Axe", "Heavy Axe", "Heavy Axe", "Heavy Axe", "Heavy Axe" },
    { "Executioner's Axe", "Executioner's Axe", "Executioner's Axe", "Executioner's Axe", "Executioner's Axe" },
    { "Celtis", "Celtis", "Celtis", "Celtis", "Celtis" },
    { "0x06C", "0x06C", "0x06C", "0x06C", "0x06C" },
    { "Ogre Hammer", "Ogre Hammer", "Ogre Hammer", "Ogre Hammer", "Ogre Hammer" },
    { "Gaea's Grace", "Gaea's Grace", "Gaea's Grace", "Gaea's Grace", "Gaea's Grace" },
    { "Charun's Hammer", "Charun's Hammer", "Charun's Hammer", "Charun's Hammer", "Charun's Hammer" },
    { "Colossus", "Colossus", "Colossus", "Colossus", "Colossus" },
    { "Golden Crusher", "Golden Crusher", "Golden Crusher", "Golden Crusher", "Golden Crusher" },
    { "Origin Club", "Origin Club", "Origin Club", "Origin Club", "Origin Club" },
    { "Origin Axe", "Origin Axe", "Origin Axe", "Origin Axe", "Origin Axe" },
    { "Origin Hammer", "Origin Hammer", "Origin Hammer", "Origin Hammer", "Origin Hammer" },
    { "Bus Stop Sign", "Bus Stop Sign", "Bus Stop Sign", "Bus Stop Sign", "Bus Stop Sign" },
    { "Corpse Rod", "Corpse Rod", "Corpse Rod", "Corpse Rod", "Corpse Rod" },
    { "Mjolnir", "Mjolnir", "Mjolnir", "Mjolnir", "Mjolnir" },
    { "Crescent Rod", "Crescent Rod", "Crescent Rod", "Crescent Rod", "Crescent Rod" },
    { "0x079", "0x079", "0x079", "0x079", "0x079" },
    { "0x07A", "0x07A", "0x07A", "0x07A", "0x07A" },
    { "0x07B", "0x07B", "0x07B", "0x07B", "0x07B" },
    { "0x07C", "0x07C", "0x07C", "0x07C", "0x07C" },
    { "0x07D", "0x07D", "0x07D", "0x07D", "0x07D" },
    { "0x07E", "0x07E", "0x07E", "0x07E", "0x07E" },
    { "0x07F", "0x07F", "0x07F", "0x07F", "0x07F" },
    { "Omega Spear", "Omega Spear", "Omega Spear", "Omega Spear", "Omega Spear" },
    { "Ranseur", "Ranseur", "Ranseur", "Ranseur", "Ranseur" },
    { "Lance of Death", "Lance of Death", "Lance of Death", "Lance of Death", "Lance of Death" },
    { "Friuli Spear", "Friuli Spear", "Friuli Spear", "Friuli Spear", "Friuli Spear" },
    { "Rhongowennan", "Rhongowennan", "Rhongowennan", "Rhongowennan", "Rhongowennan" },
    { "Gae Bolg", "Gae Bolg", "Gae Bolg", "Gae Bolg", "Gae Bolg" },
    { "Glaive", "Glaive", "Glaive", "Glaive", "Glaive" },
    { "Treason Couse", "Treason Couse", "Treason Couse", "Treason Couse", "Treason Couse" },
    { "Sexy Lance", "Sexy Lance", "Sexy Lance", "Sexy Lance", "Sexy Lance" },
    { "Voulge", "Voulge", "Voulge", "Voulge", "Voulge" },
    { "Poison Glaive", "Poison Glaive", "Poison Glaive", "Poison Glaive", "Poison Glaive" },
    { "Yanyue Dao", "Yanyue Dao", "Yanyue Dao", "Yanyue Dao", "Yanyue Dao" },
    { "Cross Spear", "Cross Spear", "Cross Spear", "Cross Spear", "Cross Spear" },
    { "Shiden", "Shiden", "Shiden", "Shiden", "Shiden" },
    { "Ouka Jumonji", "Ouka Jumonji", "Ouka Jumonji", "Ouka Jumonji", "Ouka Jumonji" },
    { "Ote-gine", "Ote-gine", "Ote-gine", "Ote-gine", "Ote-gine" },
    { "Nihon-gou", "Nihon-gou", "Nihon-gou", "Nihon-gou", "Nihon-gou" },
    { "Tonbo-kiri", "Tonbo-kiri", "Tonbo-kiri", "Tonbo-kiri", "Tonbo-kiri" },
    { "Foundation Spear", "Foundation Spear", "Foundation Spear", "Foundation Spear", "Foundation Spear" },
    { "Foundation Glaive", "Foundation Glaive", "Foundation Glaive", "Foundation Glaive", "Foundation Glaive" },
    { "Foundation Pike", "Foundation Pike", "Foundation Pike", "Foundation Pike", "Foundation Pike" },
    { "Scrub Brush", "Scrub Brush", "Scrub Brush", "Scrub Brush", "Scrub Brush" },
    { "Gungnir", "Gungnir", "Gungnir", "Gungnir", "Gungnir" },
    { "Pinaka", "Pinaka", "Pinaka", "Pinaka", "Pinaka" },
    { "0x098", "0x098", "0x098", "0x098", "0x098" },
    { "0x099", "0x099", "0x099", "0x099", "0x099" },
    { "0x09A", "0x09A", "0x09A", "0x09A", "0x09A" },
    { "0x09B", "0x09B", "0x09B", "0x09B", "0x09B" },
    { "0x09C", "0x09C", "0x09C", "0x09C", "0x09C" },
    { "0x09D", "0x09D", "0x09D", "0x09D", "0x09D" },
    { "0x09E", "0x09E", "0x09E", "0x09E", "0x09E" },
    { "0x09F", "0x09F", "0x09F", "0x09F", "0x09F" },
    { "Short Bow", "Short Bow", "Short Bow", "Short Bow", "Short Bow" },
    { "Uta", "Uta", "Uta", "Uta", "Uta" },
    { "Composite Bow", "Composite Bow", "Composite Bow", "Composite Bow", "Composite Bow" },
    { "Bow of Affection", "Bow of Affection", "Bow of Affection", "Bow of Affection", "Bow of Affection" },
    { "0x0A4", "0x0A4", "0x0A4", "0x0A4", "0x0A4" },
    { "0x0A5", "0x0A5", "0x0A5", "0x0A5", "0x0A5" },
    { "Siren's Song", "Siren's Song", "Siren's Song", "Siren's Song", "Siren's Song" },
    { "Kamatha", "Kamatha", "Kamatha", "Kamatha", "Kamatha" },
    { "Great Bow", "Great Bow", "Great Bow", "Great Bow", "Great Bow" },
    { "Pleiades", "Pleiades", "Pleiades", "Pleiades", "Pleiades" },
    { "Lightning Bow", "Lightning Bow", "Lightning Bow", "Lightning Bow", "Lightning Bow" },
    { "0x0AB", "0x0AB", "0x0AB", "0x0AB", "0x0AB" },
    { "Practice Bow", "Practice Bow", "Practice Bow", "Practice Bow", "Practice Bow" },
    { "Shigetou-yumi", "Shigetou-yumi", "Shigetou-yumi", "Shigetou-yumi", "Shigetou-yumi" },
    { "Higo-yumi", "Higo-yumi", "Higo-yumi", "Higo-yumi", "Higo-yumi" },
    { "Hero's Bow", "Hero's Bow", "Hero's Bow", "Hero's Bow", "Hero's Bow" },
    { "Mary's Resolve", "Mary's Resolve", "Mary's Resolve", "Mary's Resolve", "Mary's Resolve" },
    { "Yoichi's Bow", "Yoichi's Bow", "Yoichi's Bow", "Yoichi's Bow", "Yoichi's Bow" },
    { "Source Bow", "Source Bow", "Source Bow", "Source Bow", "Source Bow" },
    { "Source Longbow", "Source Longbow", "Source Longbow", "Source Longbow", "Source Longbow" },
    { "Source Yumi", "Source Yumi", "Source Yumi", "Source Yumi", "Source Yumi" },
    { "Toy Bow", "Toy Bow", "Toy Bow", "Toy Bow", "Toy Bow" },
    { "Sarnga", "Sarnga", "Sarnga", "Sarnga", "Sarnga" },
    { "Quintessence Bow", "Quintessence Bow", "Quintessence Bow", "Quintessence Bow", "Quintessence Bow" },
    { "0x0B8", "0x0B8", "0x0B8", "0x0B8", "0x0B8" },
    { "0x0B9", "0x0B9", "0x0B9", "0x0B9", "0x0B9" },
    { "0x0BA", "0x0BA", "0x0BA", "0x0BA", "0x0BA" },
    { "0x0BB", "0x0BB", "0x0BB", "0x0BB", "0x0BB" },
    { "0x0BC", "0x0BC", "0x0BC", "0x0BC", "0x0BC" },
    { "0x0BD", "0x0BD", "0x0BD", "0x0BD", "0x0BD" },
    { "0x0BE", "0x0BE", "0x0BE", "0x0BE", "0x0BE" },
    { "0x0BF", "0x0BF", "0x0BF", "0x0BF", "0x0BF" },
    { "0x0C0", "0x0C0", "0x0C0", "0x0C0", "0x0C0" },
    { "0x0C1", "0x0C1", "0x0C1", "0x0C1", "0x0C1" },
    { "Orgone Rifle", "Orgone Rifle", "Orgone Rifle", "Orgone Rifle", "Orgone Rifle" },
    { "Maxima Sniper", "Maxima Sniper", "Maxima Sniper", "Maxima Sniper", "Maxima Sniper" },
    { "Kiss of Athena", "Kiss of Athena", "Kiss of Athena", "Kiss of Athena", "Kiss of Athena" },
    { "Pandemonium", "Pandemonium", "Pandemonium", "Pandemonium", "Pandemonium" },
    { "0x0C6", "0x0C6", "0x0C6", "0x0C6", "0x0C6" },
    { "Albireo", "Albireo", "Albireo", "Albireo", "Albireo" },
    { "Medusa", "Medusa", "Medusa", "Medusa", "Medusa" },
    { "Six-shot", "Six-shot", "Six-shot", "Six-shot", "Six-shot" },
    { "Megadeath", "Megadeath", "Megadeath", "Megadeath", "Megadeath" },
    { "Orgilabeus", "Orgilabeus", "Orgilabeus", "Orgilabeus", "Orgilabeus" },
    { "0x0CC", "0x0CC", "0x0CC", "0x0CC", "0x0CC" },
    { "Grenade Launcher", "Grenade Launcher", "Grenade Launcher", "Grenade Launcher", "Grenade Launcher" },
    { "Railgun", "Railgun", "Railgun", "Railgun", "Railgun" },
    { "0x0CF", "0x0CF", "0x0CF", "0x0CF", "0x0CF" },
    { "Antimatter Cannon", "Antimatter Cannon", "Antimatter Cannon", "Antimatter Cannon", "Antimatter Cannon" },
    { "Brighid's Flame", "Brighid's Flame", "Brighid's Flame", "Brighid's Flame", "Brighid's Flame" },
    { "Nucleus Rifle", "Nucleus Rifle", "Nucleus Rifle", "Nucleus Rifle", "Nucleus Rifle" },
    { "Nucleus SMG", "Nucleus SMG", "Nucleus SMG", "Nucleus SMG", "Nucleus SMG" },
    { "Nucleus Cannon", "Nucleus Cannon", "Nucleus Cannon", "Nucleus Cannon", "Nucleus Cannon" },
    { "Rocket Punch", "Rocket Punch", "Rocket Punch", "Rocket Punch", "Rocket Punch" },
    { "Metatronius", "Metatronius", "Metatronius", "Metatronius", "Metatronius" },
    { "Phalanx B2", "Phalanx B2", "Phalanx B2", "Phalanx B2", "Phalanx B2" },
    { "Gamma Storm", "Gamma Storm", "Gamma Storm", "Gamma Storm", "Gamma Storm" },
    { "Axion IG", "Axion IG", "Axion IG", "Axion IG", "Axion IG" },
    { "Missile Launcher", "Missile Launcher", "Missile Launcher", "Missile Launcher", "Missile Launcher" },
    { "Fermion Cannon", "Fermion Cannon", "Fermion Cannon", "Fermion Cannon", "Fermion Cannon" },
    { "Assault Rifle", "Assault Rifle", "Assault Rifle", "Assault Rifle", "Assault Rifle" },
    { "0x0D2", "0x0D2", "0x0D2", "0x0D2", "0x0D2" },
    { "0x0D3", "0x0D3", "0x0D3", "0x0D3", "0x0D3" },
    { "0x0D4", "0x0D4", "0x0D4", "0x0D4", "0x0D4" },
    { "0x0E0", "0x0E0", "0x0E0", "0x0E0", "0x0E0" },
    { "Raven Claw", "Raven Claw", "Raven Claw", "Raven Claw", "Raven Claw" },
    { "Kunai", "Kunai", "Kunai", "Kunai", "Kunai" },
    { "Blitz Kunai", "Blitz Kunai", "Blitz Kunai", "Blitz Kunai", "Blitz Kunai" },
    { "Gale Kodachi", "Gale Kodachi", "Gale Kodachi", "Gale Kodachi", "Gale Kodachi" },
    { "Kunai of Carnage", "Kunai of Carnage", "Kunai of Carnage", "Kunai of Carnage", "Kunai of Carnage" },
    { "0x0E6", "0x0E6", "0x0E6", "0x0E6", "0x0E6" },
    { "Karasu-maru", "Karasu-maru", "Karasu-maru", "Karasu-maru", "Karasu-maru" },
    { "Shadowrend", "Shadowrend", "Shadowrend", "Shadowrend", "Shadowrend" },
    { "0x0E9", "0x0E9", "0x0E9", "0x0E9", "0x0E9" },
    { "0x0EA", "0x0EA", "0x0EA", "0x0EA", "0x0EA" },
    { "0x0EB", "0x0EB", "0x0EB", "0x0EB", "0x0EB" },
    { "Sword Breaker", "Sword Breaker", "Sword Breaker", "Sword Breaker", "Sword Breaker" },
    { "Silver Moon", "Silver Moon", "Silver Moon", "Silver Moon", "Silver Moon" },
    { "Sylph Blade", "Sylph Blade", "Sylph Blade", "Sylph Blade", "Sylph Blade" },
    { "Pesh Kabz", "Pesh Kabz", "Pesh Kabz", "Pesh Kabz", "Pesh Kabz" },
    { "Athame", "Athame", "Athame", "Athame", "Athame" },
    { "Grand Slasher", "Grand Slasher", "Grand Slasher", "Grand Slasher", "Grand Slasher" },
    { "Elementary Kunai", "Elementary Kunai", "Elementary Kunai", "Elementary Kunai", "Elementary Kunai" },
    { "Elementary Knife", "Elementary Knife", "Elementary Knife", "Elementary Knife", "Elementary Knife" },
    { "Bone", "Bone", "Bone", "Bone", "Bone" },
    { "Vajra", "Vajra", "Vajra", "Vajra", "Vajra" },
    { "Elementary Mask", "Elementary Mask", "Elementary Mask", "Elementary Mask", "Elementary Mask" },
    { "0x0F7", "0x0F7", "0x0F7", "0x0F7", "0x0F7" },
    { "0x0F8", "0x0F8", "0x0F8", "0x0F8", "0x0F8" },
    { "0x0F9", "0x0F9", "0x0F9", "0x0F9", "0x0F9" },
    { "0x0FA", "0x0FA", "0x0FA", "0x0FA", "0x0FA" },
    { "0x0FB", "0x0FB", "0x0FB", "0x0FB", "0x0FB" },
    { "0x0FC", "0x0FC", "0x0FC", "0x0FC", "0x0FC" },
    { "0x0FD", "0x0FD", "0x0FD", "0x0FD", "0x0FD" },
    { "Bare Hand", "Bare Hand", "Bare Hand", "Bare Hand", "Bare Hand" },
    { "0x0FF", "0x0FF", "0x0FF", "0x0FF", "0x0FF" },
    { "Reserved", "Reserved", "Reserved", "Reserved", "Reserved" },
};

void datSetSocialLinkReversedFlag(s32 socialLink, s32 enabled);
void datSetSocialLinkCounter(s32 socialLink, u16 value);
void datSetSocialLinkBrokenFlag(s32 socialLink, s32 enabled);
void datSetSocialLinkRankReadyFlag(s32 socialLink, s32 rank, s32 enabled);
void datSetSocialLinkRankDoneFlag(s32 socialLink, s32 rank, s32 enabled);
extern f32 Comu_GetArcanaBonusScale(void);



#include "Camp/h_camp.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "h_cdvd.h"
#include "h_maestro.h"
#include "h_snd.h"
#include "Main/Battle/Data/datPersona.h"
#include "Main/Battle/Data/datPersonaGetByPcId.h"
#include "Utils.h"
typedef u8 undefined1;
typedef u16 undefined2;
typedef u32 undefined4;
typedef u64 undefined8;
typedef int bool;
typedef unsigned long ulong;
typedef struct CampFloatPair
{
    f32 x;
    f32 y;
} CampFloatPair;
#define CAMP_PTR64(value) ((undefined8)(uintptr_t)(value))
extern s32* gDatItemTblRecords28;
extern u8* gDatItemTblRecords16;
static HCdvd* sItemTblRequest; // 007cdfe8
void datPsModelGetRecord(u16, u16, void*) __attribute__((aligned(16)));
void datPsModelLoadTable(void) __attribute__((aligned(16)));
typedef struct CampBridgeScreenWork
{
    u32 state;          /* 0x00 */
    u32 timer;          /* 0x04 */
    u32 personaId;      /* 0x08 */
    u32 opacity;        /* 0x0c (low halfword used by the fade) */
    u32 fadeTimer;      /* 0x10 (low halfword used by the fade) */
    u32 command;        /* 0x14 */
    u32 active;         /* 0x18 */
    u32 transitionKind; /* 0x1c (low halfword used by the fade) */
    u32 reserved20;     /* 0x20 */
    u32 reserved24;     /* 0x24 */
    u32 childTask;      /* 0x28 */
} CampBridgeScreenWork;
typedef struct CampBridgeStateWork
{
    u32 state;          /* 0x00 */
    u32 mode;           /* 0x04 */
    u32 setupTask;      /* 0x08 */
    u32 activeTask;     /* 0x0c */
    u32 screenMode;     /* 0x10 */
} CampBridgeStateWork;
typedef struct CampBridgePersonaDispWork
{
    u32 state;          /* 0x00 */
    u32 personaId;      /* 0x04 */
    u32 reserved08;     /* 0x08 */
    u32 mode;           /* 0x0c */
    f32 alpha;          /* 0x10 */
    f32 slideStep;      /* 0x14 */
    f32 slidePosition;  /* 0x18 */
    f32 depth;          /* 0x1c */
    void* parseRequest; /* 0x20 */
    HCdvd* cdvd;        /* 0x24 */
    void* resource;     /* 0x28 */
} CampBridgePersonaDispWork;
typedef struct CampBridgeBlendWork
{
    u32 state;       /* 0x00 */
    s32 timer;       /* 0x04 */
    u32 reserved08;  /* 0x08 */
    u32 mode;        /* 0x0c */
    u32 archive;     /* 0x10 */
    u32 sourceTask;  /* 0x14 */
    u32 targetTask;  /* 0x18 */
} CampBridgeBlendWork;
typedef struct CampTargetLoadWork
{
    u32 state;                 /* +0x00 */
    u32 reserved04;            /* +0x04 */
    s32 frame;                 /* +0x08 */
    u32 drawIdWord;            /* +0x0c (low half is the draw id) */
    void* archive;             /* +0x10 */
    void* resources[2];        /* +0x14 */
    CampEquipmentWork* listA;     /* +0x1c */
    CampEquipmentWork* listB;     /* +0x20 */
    void* childTask;           /* +0x24 */
} CampTargetLoadWork;
typedef struct CampTargetMenuWork
{
    u32 state;                 /* +0x00 */
    s32 frame;                 /* +0x04 */
    u32 reserved08;            /* +0x08 */
    void* archive;             /* +0x0c */
    void* resources[2];        /* +0x10 */
    CampEquipmentWork* list;      /* +0x18 */
    void* childTask;           /* +0x1c */
    u32 result;                /* +0x20 */
} CampTargetMenuWork;

static inline u8 datGetLevel_impl(s16 pcId)
{
    DatPc* pc;

    if (IS_HERO(pcId))
    {
        return datCalcGetLevel(&gGlobalWork.heroUnit);
    }

    pc = &gPcs[2];
    return datCalcGetLevel(&pc[pcId - 2].unit);
}
static inline u32 datGetExp_impl(s16 pcId)
{
    DatPersonaWork* persona;

    if (IS_HERO(pcId))
    {
        return gGlobalWork.heroStatus.exp;
    }

    persona = datPersonaGetByPcId(pcId);
    K_ASSERT(persona != NULL, 622);
    return datPersonaGetExp(persona);
}
static inline u8 datGetLevelFromExp_impl(s32 exp)
{
    u8 index;
    u8 level;
    const u32* thresholds;

    level = 0;
    index = 0;
    thresholds = sPlayerExpThreshold;
    while (index < MAX_CHARACTER_LEVEL)
    {
        if (exp < (s32)thresholds[index])
        {
            return level;
        }
        level++;
        index++;
    }
    return MAX_CHARACTER_LEVEL;
}
/* Count of item `index` held by `pcId`: the hero's consumable stock (ids from 4000), the shared stock (pc id -1), or the id/value pairs of a
 * pc in the 0x100.. range (record pcId - 0x100 of gPcs, written as gPartyPcs[pcId - 0x102]: gPartyPcs is gPcs biased by two). */
static inline u16 datGetItemCount_impl(s16 pcId, s16 index)
{
    s32 i;

    if (pcId == PC_HERO)
    {
        return gGlobalWork.heroEquip.itemCounts[index - 4000];
    }
    if (pcId == -1)
    {
        return D_00831CE0[index];
    }
    if (pcId >= 0x100)
    {
        for (i = 0; i < 20; i++)
        {
            if (pcId == gPartyPcs[pcId - 0x102].equipPairs[i].id)
            {
                return gPartyPcs[pcId - 0x102].equipPairs[i].value;
            }
        }
        return 0;
    }
    return 0;
}
static inline void* datGetResource0_impl(s16 id)
{
    if (id < 1000)
    {
        return &gDatWeaponRecords[id];
    }
    return NULL;
}
static inline void* datGetResource1_impl(s16 id)
{
    if (id >= ARMOR_FIRST && id < BOOTS_FIRST)
    {
        return &gDatArmorRecords[id - 1000];
    }
    return NULL;
}
static inline void* datGetResource2_impl(s16 id)
{
    if (id >= BOOTS_FIRST && id < ACCESSORY_FIRST)
    {
        return &gDatFootwearRecords[id - 2000];
    }
    return NULL;
}
static inline void* datGetResource3_impl(s16 id)
{
    if (id >= ACCESSORY_FIRST && id < ITEM_FIRST)
    {
        return &gDatAccessoryRecords[id - 3000];
    }
    return NULL;
}
static inline void* datGetResource4_impl(s16 id)
{
    if (id >= 3000)
    {
        return &gDatSkillCardTable[id - 4000];
    }
    return NULL;
}
/* Returns the table record of an item id and its category (0 weapon, 1 armor, 2 footwear, 3 accessory, 4 consumable
 * item) by walking the id ranges ARMOR_FIRST / BOOTS_FIRST / ACCESSORY_FIRST / ITEM_FIRST. */
static inline void* datGetResource_impl(s16 id, s32* category)
{
    if (id < ARMOR_FIRST)
    {
        *category = 0;
        return datGetResource0_impl(id);
    }
    if (id < BOOTS_FIRST)
    {
        *category = 1;
        return datGetResource1_impl(id);
    }
    if (id < ACCESSORY_FIRST)
    {
        *category = 2;
        return datGetResource2_impl(id);
    }
    if (id < ITEM_FIRST)
    {
        *category = 3;
        return datGetResource3_impl(id);
    }

    *category = 4;
    return datGetResource4_impl(id);
}

typedef struct CampHelpPaths
{
    const char* paths[8];
} CampHelpPaths;

// FUN_0016BA00
f32 datPsModelGetScale(u32 group, u32 personaId)
{
    if (gDatPsModelTable == NULL) {
        K_Assert("g_data.c", 0x86);
    }
    return gDatPsModelTable->groups[group & 0xffff]
        .records[personaId & 0xffff].scale;
}

// FUN_0016BA80
f32 datPsModelGetOffsetX(u32 group, u32 personaId)
{
    if (gDatPsModelTable == NULL) {
        K_Assert("g_data.c", 0x8b);
    }
    return (f32)(s32)gDatPsModelTable->groups[group & 0xffff].records[personaId & 0xffff].offsetX;
}

// FUN_0016BB00
f32 datPsModelGetOffsetY(u32 group, u32 personaId)
{
    if (gDatPsModelTable == NULL) {
        K_Assert("g_data.c", 0x90);
    }
    return (f32)(s32)gDatPsModelTable->groups[group & 0xffff].records[personaId & 0xffff].offsetY;
}

// FUN_0016BB80
f32 datPsModelGetOffsetZ(u32 group, u32 personaId)
{
    if (gDatPsModelTable == NULL) {
        K_Assert("g_data.c", 0x95);
    }
    return (f32)(s32)gDatPsModelTable->groups[group & 0xffff].records[personaId & 0xffff].offsetZ;
}

// FUN_0016BC00
f32 datPsModelGetStartAnimation(u32 group, u32 personaId)
{
    if (gDatPsModelTable == NULL) {
        K_Assert("g_data.c", 0x9a);
    }
    return (f32)(s32)gDatPsModelTable->groups[group & 0xffff].records[personaId & 0xffff].startAnimationId;
}


// FUN_0016BC80
void datPsModelGetAmbientColor(u32 group, u32 personaId, f32* outColor)
{
    if (gDatPsModelTable == NULL) {
        K_Assert("g_data.c", 0xa5);
    }
    outColor[0] = (f32)(s32)(((s32)gDatPsModelTable->groups[group & 0xffff]
        .records[personaId & 0xffff].ambientColor >> 24) & 0xff) / 255.0f;
    outColor[1] = (f32)(s32)(((s32)gDatPsModelTable->groups[group & 0xffff]
        .records[personaId & 0xffff].ambientColor >> 16) & 0xff) / 255.0f;
    outColor[2] = (f32)(s32)(((s32)gDatPsModelTable->groups[group & 0xffff]
        .records[personaId & 0xffff].ambientColor >> 8) & 0xff) / 255.0f;
    outColor[3] = (f32)(s32)(gDatPsModelTable->groups[group & 0xffff]
        .records[personaId & 0xffff].ambientColor & 0xff) / 255.0f;
}

// FUN_0016BDB0
void datPsModelGetDirectionalColor(u32 group, u32 personaId, f32* outColor)
{
    if (gDatPsModelTable == NULL) {
        K_Assert("g_data.c", 0xaf);
    }
    outColor[0] = (f32)(s32)(((s32)gDatPsModelTable->groups[group & 0xffff]
        .records[personaId & 0xffff].directionalColor >> 24) & 0xff) / 255.0f;
    outColor[1] = (f32)(s32)(((s32)gDatPsModelTable->groups[group & 0xffff]
        .records[personaId & 0xffff].directionalColor >> 16) & 0xff) / 255.0f;
    outColor[2] = (f32)(s32)(((s32)gDatPsModelTable->groups[group & 0xffff]
        .records[personaId & 0xffff].directionalColor >> 8) & 0xff) / 255.0f;
    outColor[3] = (f32)(s32)(gDatPsModelTable->groups[group & 0xffff]
        .records[personaId & 0xffff].directionalColor & 0xff) / 255.0f;
}

// FUN_0016BEE0
void datPsModelGetLightRotation(u16 group, u16 personaId, void* outQuat)
{
    if (gDatPsModelTable == NULL) {
        K_Assert("g_data.c", 0xb8);
    }
    memcpy(outQuat, gDatPsModelTable->groups[group].lightRotations +
                    gDatPsModelTable->groups[group].records[personaId].lightRotationIdx * 0x10, 0x10);
}

// FUN_0016BF80
void datPsModelGetRecord(u16 group, u16 personaId, void* outRecord)
{
    if (outRecord == NULL) {
        K_Assert("g_data.c", 0xc3);
    }
    memcpy(outRecord, &gDatPsModelTable->groups[group].records[personaId], 0x20);
}

/* Loads facility/ps_model.bin: two groups of 0x20-byte persona model records plus 16-byte light quaternions.
 * Copies them into one RwMalloc block (gDatPsModelTable) so datPsModel* can read them by (group, persona id). */
// FUN_0016C010
void datPsModelLoadTable(void)
{
    HCdvd* cdvd;
    DatPsModelTable* file;
    u8* payload;

    cdvd = H_Cdvd_Request("facility/ps_model.bin", 0);
    H_Cdvd_ReadSync(cdvd);
    file = cdvd->fileMemory;
    gDatPsModelTable = RwMalloc(
        (((file->groups[0].recordCount + file->groups[1].recordCount) << 5) + 0x20) +
        ((file->groups[0].lightRotationCount + file->groups[1].lightRotationCount) << 4), rwMEMHINTDUR_GLOBAL);
    gDatPsModelTable->groups[0].recordCount = file->groups[0].recordCount;
    gDatPsModelTable->groups[0].lightRotationCount = file->groups[0].lightRotationCount;
    gDatPsModelTable->groups[0].records = (DatPsModelRecord*)(gDatPsModelTable + 1);
    gDatPsModelTable->groups[0].lightRotations = (u8*)(gDatPsModelTable->groups[0].records +
                                                 gDatPsModelTable->groups[0].recordCount);
    payload = (u8*)(file + 1);
    memcpy(gDatPsModelTable->groups[0].records,
                 payload, gDatPsModelTable->groups[0].recordCount * sizeof(DatPsModelRecord));
    payload += gDatPsModelTable->groups[0].recordCount * sizeof(DatPsModelRecord);
    memcpy(gDatPsModelTable->groups[0].lightRotations,
                 payload, gDatPsModelTable->groups[0].lightRotationCount << 4);
    gDatPsModelTable->groups[1].recordCount = file->groups[1].recordCount;
    gDatPsModelTable->groups[1].lightRotationCount = file->groups[1].lightRotationCount;
    gDatPsModelTable->groups[1].records =
        (DatPsModelRecord*)(gDatPsModelTable->groups[0].lightRotations +
            (gDatPsModelTable->groups[0].lightRotationCount << 4));
    gDatPsModelTable->groups[1].lightRotations = (u8*)(gDatPsModelTable->groups[1].records +
                                                 gDatPsModelTable->groups[1].recordCount);
    payload += gDatPsModelTable->groups[0].lightRotationCount << 4;
    memcpy(gDatPsModelTable->groups[1].records,
                 payload, gDatPsModelTable->groups[1].recordCount * sizeof(DatPsModelRecord));
    payload += gDatPsModelTable->groups[1].recordCount * sizeof(DatPsModelRecord);
    memcpy(gDatPsModelTable->groups[1].lightRotations,
                 payload, gDatPsModelTable->groups[1].lightRotationCount << 4);
    H_Cdvd_Destroy(cdvd);
}

/* Boot loader of the item and help data: reads help/datMsg.pak and installs the eight help message handles (weapon,
 * armor, boots, accessory, add-effect, item, event item, skill).
 * Then loads the ps_model table (datPsModelLoadTable), copies event/itemtbl.bin into gItemTblFile and parses it
 * (datParseItemTblFile). */
// FUN_0016C1D0
void datLoadHelpAndItemTables(void)
{
    const char* helpPaths[] = {
        "help/datWeaponHelp.bmd", "help/datArmorHelp.bmd",
        "help/datBootsHelp.bmd", "help/datAccessoryHelp.bmd",
        "help/datAddEffectHelp.bmd", "help/datItemHelp.bmd",
        "help/datEventItemHelp.bmd", "help/datSkillHelp.bmd"
    };
    u32 resourceSize;
    HCdvd* cdvd;
    void* resource;
    s32 i;
    s32 copySize;

    H_Cdvd_ReadSync(H_Cdvd_Request("help/datMsg.pak", 1));
    for (i = 0; i < 8; i++) {
        resource = H_Cdvd_CacheFindFile(helpPaths[i], &resourceSize);
        nmMesWindowInstallHandle(i, resource);
    }
    datPsModelLoadTable();
    sItemTblRequest = H_Cdvd_Request("event/itemtbl.bin", 0);
    H_Cdvd_ReadSync(sItemTblRequest);
    cdvd = sItemTblRequest;
    copySize = cdvd->fileSize;
    memcpy(gItemTblFile, cdvd->fileMemory, copySize);

    H_Cdvd_Destroy(sItemTblRequest);
    datParseItemTblFile();
}

/* Parses gItemTblFile in place: each section is a count word followed by its rows (16-byte header, then the rows).
 * Publishes the section pointers (weapon, armor, footwear, accessory rows, rank weights, stat ranges, rank scales, rank
 * rolls, effect pricing, social link availability) and the 0x23 calendar event names. */
// FUN_0016C2F0
void datParseItemTblFile(void)
{
    u8* data;
    u32 count;
    s32 n;
    s32 scaled;
    u8* p;

    data = (u8*)gItemTblFile;
    count = *(u32*)data;
    p = data + 0x10;
    gDatWeaponRecords = (DatWeaponRecord*)p;
    p += count * 0x28;
    n = *(s32*)p;
    p += 0x10;
    gDatItemTblRecords16 = p;
    p += n << 4;
    n = *(s32*)p;
    p += 0x10;
    gDatArmorRecords = (DatArmorRecord*)p;
    p += n << 5;
    n = *(s32*)p;
    p += 0x10;
    gDatFootwearRecords = (DatFootwearRecord*)p;
    p += n << 5;
    n = *(s32*)p;
    p += 0x10;
    gDatAccessoryRecords = (DatAccessoryRecord*)p;
    scaled = n << 3;
    p += (scaled + n) << 2;
    n = *(s32*)p;
    p += 0x10;
    gDatItemTblRecords28 = (s32*)p;
    p += ((n << 3) - n) << 2;
    n = *(s32*)p;
    p += 0x10;
    gDatSkillCardTable = (DatCalcSkillCard*)p;
    p += ((n << 3) - n) << 2;
    n = *(s32*)p;
    p += 0x10;
    gDatRankWeightRows = (DatRankWeightRow*)p;
    p += n << 4;
    n = *(s32*)p;
    p += 0x10;
    gDatStatRangeRows = (DatStatRangeRow*)p;
    p += n << 5;
    n = *(s32*)p;
    p += 0x10;
    gDatRankScaleTable = (DatRankScaleRow*)p;
    scaled = n << 2;
    p += (scaled + n) << 2;
    n = *(s32*)p;
    p += 0x10;
    gDatEffectRollRows = (DatEffectRollRow*)p;
    p += n << 5;
    n = *(s32*)p;
    p += 0x10;
    gDatEffectPricingRows = (DatEffectPricingRow*)p;
    p += n << 3;
    n = *(s32*)p;
    p += 0x10;
    gDatSocialLinkAvailability = (DatSocialLinkAvailability*)p;
    scaled = n << 1;
    scaled += n;
    p += scaled << 2;
    {
        const DatCalendarEventName* entry;
        const DatCalendarEventName** output;
        u32 i;

        entry = (const DatCalendarEventName*)(p + 0x10);
        i = 0;
        output = gDatCalendarEventNames;
        for (; i < 0x23; i++) {
            output[i] = entry;
            entry++;
        }
    }
}

// FUN_0016c470
u8 datGetLevel(s16 pcId)
{
    DatPc* pc;

    if (IS_HERO(pcId))
    {
        return datCalcGetLevel(&gGlobalWork.heroUnit);
    }

    pc = &gPcs[2];

    return datCalcGetLevel(&pc[pcId - 2].unit);
}

// FUN_0016c4f0
u16 datGetHp(s16 pcId)
{
    DatPc* pc;

    if (IS_HERO(pcId))
    {
        return datCalcGetHp(&gGlobalWork.heroUnit);
    }

    pc = &gPcs[2];

    return datCalcGetHp(&pc[pcId - 2].unit);
}



// FUN_0016c570
u16 datGetSp(s16 pcId)
{
    DatPc* pc;

    if (IS_HERO(pcId))
    {
        return datCalcGetSp(&gGlobalWork.heroUnit);
    }

    pc = &gPcs[2];

    return datCalcGetSp(&pc[pcId - 2].unit);
}

// FUN_0016c5f0
u16 datGetMaxHp(s16 pcId)
{
    DatPc* pc;

    if (IS_HERO(pcId))
    {
        return datCalcGetMaxHp(&gGlobalWork.heroUnit);
    }

    pc = &gPcs[2];

    return datCalcGetMaxHp(&pc[pcId - 2].unit);
}

// FUN_0016c670
u16 datGetMaxSp(s16 pcId)
{
    DatPc* pc;

    if (IS_HERO(pcId))
    {
        return datCalcGetMaxSp(&gGlobalWork.heroUnit);
    }

    pc = &gPcs[2];

    return datCalcGetMaxSp(&pc[pcId - 2].unit);
}

// FUN_0016c6f0
s16 datGetAcademicPoint(s16 pcId)
{
    if (IS_HERO(pcId))
    {
        return gGlobalWork.heroStatus.socialStats.academicPoint;
    }

    return gPcs[pcId].socialStats.academicPoint;
}

// FUN_0016c740
s16 datGetCharmPoint(s16 pcId)
{
    if (IS_HERO(pcId))
    {
        return gGlobalWork.heroStatus.socialStats.charmPoint;
    }

    return gPcs[pcId].socialStats.charmPoint;
}

// FUN_0016c790
s16 datGetCouragePoint(s16 pcId)
{
    if (IS_HERO(pcId))
    {
        return gGlobalWork.heroStatus.socialStats.couragePoint;
    }

    return gPcs[pcId].socialStats.couragePoint;
}

// FUN_0016c7e0
u32 datGetExp(s16 pcId)
{
    DatPersonaWork* persona; // per

    if (IS_HERO(pcId))
    {
        return gGlobalWork.heroStatus.exp;
    }

    persona = datPersonaGetByPcId(pcId);
    K_ASSERT(persona != NULL, 622);

    return datPersonaGetExp(persona);
}

// FUN_0016c860
u32 datGetPersonaId(s16 pcId)
{
    DatPc* pc;
    s16 equipped;

    if (IS_HERO(pcId))
    {
        equipped = gGlobalWork.heroPersona.equippedPersona;

        K_ASSERT(equipped < 12, 633);

        return gGlobalWork.heroPersona.personas[equipped].id;
    }

    pc = &gPcs[2];

    return pc[pcId - 2].persona.id;
}

// FUN_0016c910
s32 datGetEquippedPersona()
{
    return gGlobalWork.heroPersona.equippedPersona;
}

// FUN_0016c920
u16 datGetPhysicalCondition(s16 pcId)
{
    if (IS_HERO(pcId))
    {
        return gGlobalWork.heroStatus.physicalState.physicalCondition;
    }

    return gPcs[pcId].physicalState.physicalCondition;
}

// FUN_0016c970
u32 datGetBadStatusNoDown(s16 pcId)
{
    DatPc* pc;

    if (IS_HERO(pcId))
    {
        return datCalcGetBadStatusNoDown(&gGlobalWork.heroUnit);
    }

    pc = &gPcs[2];

    return datCalcGetBadStatusNoDown(&pc[pcId - 2].unit);
}

// FUN_0016c9f0
u16 datGetFatigueCounter(s16 pcId)
{
    if (IS_HERO(pcId))
    {
        return gGlobalWork.heroStatus.physicalState.fatigueCounter;
    }

    return gPcs[pcId].physicalState.fatigueCounter;
}

// FUN_0016ca40
u16 datGetOldFatigueCounter(s16 pcId)
{
    if (IS_HERO(pcId))
    {
        return gGlobalWork.heroStatus.physicalState.oldFatigueCounter;
    }

    return gPcs[pcId].physicalState.oldFatigueCounter;
}

/* Adds a signed amount to a party member's fatigue counter (hero or gPcs) and clamps it to 0..oldFatigueCounter before
 * storing it with datSetFatigueCounter. */
// FUN_0016ca90
void datAddFatigueCounter(s16 pcId, s16 delta)
{
    extern void datSetFatigueCounter(s16, s16);
    u16 rawFatigueCounter;
    s32 fatigueCounter;
    s32 oldFatigueCounter;
    s32 newFatigueCounter;

    if (IS_HERO(pcId))
    {
        rawFatigueCounter = gGlobalWork.heroStatus.physicalState.fatigueCounter;
    }
    else
    {
        rawFatigueCounter = gPcs[pcId].physicalState.fatigueCounter;
    }
    fatigueCounter = rawFatigueCounter;

    if (IS_HERO(pcId))
    {
        rawFatigueCounter = gGlobalWork.heroStatus.physicalState.oldFatigueCounter;
    }
    else
    {
        rawFatigueCounter = gPcs[pcId].physicalState.oldFatigueCounter;
    }
    oldFatigueCounter = rawFatigueCounter;

    newFatigueCounter = fatigueCounter + delta;
    if (newFatigueCounter < 0)
    {
        newFatigueCounter = 0;
    }
    else if (newFatigueCounter > oldFatigueCounter)
    {
        newFatigueCounter = oldFatigueCounter;
    }

    datSetFatigueCounter(pcId, newFatigueCounter);
}

/* measured: datPersonaGetEquipmentStatBonus (datPersona.c) expands this lookup in place as retail does (auto_inline on, no other caller in the unit). */
#pragma push
#pragma auto_inline on
// FUN_0016cb80
s16 datGetEquipmentIdx(s16 pcId, s16 equipmentType)
{
    DatPc* pc;

    if (IS_HERO(pcId))
    {
        return gGlobalWork.heroEquip.equipmentsIdx[equipmentType];
    }

    pc = &gPcs[2];

    return pc[pcId - 2].equipmentsIdx[equipmentType];
}
#pragma pop

// FUN_0016cc00
u16 datGetBaseMaxHp(s16 pcId)
{
    u8 level;

    if (IS_HERO(pcId))
    {
        level = datCalcGetLevel(&gGlobalWork.heroUnit);
    }
    else
    {
        DatPc* pc = &gPcs[2];
        level = datCalcGetLevel(&pc[pcId - 2].unit);
    }

    return gPcLevelStats[level - 1][pcId].hp;
}

// FUN_0016ccb0
u16 datGetBaseMaxSp(s16 pcId)
{
    u8 level;

    if (IS_HERO(pcId))
    {
        level = datCalcGetLevel(&gGlobalWork.heroUnit);
    }
    else
    {
        DatPc* pc = &gPcs[2];
        level = datCalcGetLevel(&pc[pcId - 2].unit);
    }

    return gPcLevelStats[level - 1][pcId].sp;
}

// FUN_0016cd60
DatUnit* datGetUnit(s16 pcId)
{
    DatPc* pc;

    if (IS_HERO(pcId))
    {
        return &gGlobalWork.heroUnit;
    }

    K_ASSERT(pcId < PC_MAX, 737);

    pc = &gPcs[2];

    return &pc[pcId - 2].unit;
}

/* W357 measured optimization_level 1: without nd8/object96 (MISMATCH), with nd0/object96 (MATCH); retained. */
// FUN_0016cdf0
void datInitUnit(s16 pcId)
{
    u32 idx;
    DatPc* pcsNoReserved;

    if (IS_HERO(pcId))
    {
        memset(&gGlobalWork.heroUnit, 0, sizeof(DatUnit));

        gGlobalWork.heroUnit.id = pcId;
        gGlobalWork.heroUnit.id2 = pcId;
        gGlobalWork.heroUnit.aiTactic = AI_TACTIC_ACT_FREELY;

        return;
    }

    idx = pcId - PC_YUKARI;
    pcsNoReserved = &gPcs[PC_YUKARI];
    memset(&pcsNoReserved[idx].unit, 0, sizeof(DatUnit));

    gPcs[pcId].unit.id = pcId;
    gPcs[pcId].unit.id2 = pcId;
    gPcs[pcId].unit.aiTactic = AI_TACTIC_ACT_FREELY;
}
// FUN_0016cef0
void datSetLevel(s16 pcId, u8 level)
{
    if (IS_HERO(pcId))
    {
        gGlobalWork.heroUnit.level = level;
    }
    else
    {
        K_ASSERT(false, 770);
    }
}
// FUN_0016cf40
void datSetHp(s16 pcId, s16 hp)
{
    if (IS_HERO(pcId))
    {
        gGlobalWork.heroUnit.hp = hp;
    }
    else
    {
        gPcs[pcId].unit.hp = hp;
    }
}

// FUN_0016cf90
void datSetSp(s16 pcId, s16 sp)
{
    if (IS_HERO(pcId))
    {
        gGlobalWork.heroUnit.sp = sp;
    }
    else
    {
        gPcs[pcId].unit.sp = sp;
    }
}

// FUN_0016cfe0
void datSetAcademicPoint(s16 pcId, s16 academicPoint)
{
    K_ASSERT(academicPoint >= SOCIAL_STAT_MIN_POINT && academicPoint <= SOCIAL_STAT_MAX_POINT, 797);

    if (IS_HERO(pcId))
    {
        gGlobalWork.heroStatus.socialStats.academicPoint = academicPoint;
        return;
    }

    gPcs[pcId].socialStats.academicPoint = academicPoint;
}

// FUN_0016d090
void datSetCharmPoint(s16 pcId, s16 charmPoint)
{
    K_ASSERT(charmPoint >= SOCIAL_STAT_MIN_POINT && charmPoint <= SOCIAL_STAT_MAX_POINT, 808);

    if (IS_HERO(pcId))
    {
        datGetCharmLevel(gGlobalWork.heroStatus.socialStats.charmPoint);
        gGlobalWork.heroStatus.socialStats.charmPoint = charmPoint;
        datGetCharmLevel(gGlobalWork.heroStatus.socialStats.charmPoint);
        return;
    }

    gPcs[pcId].socialStats.charmPoint = charmPoint;
}

// FUN_0016d160
void datSetCouragePoint(s16 pcId, s16 couragePoint)
{
    K_ASSERT(couragePoint >= SOCIAL_STAT_MIN_POINT && couragePoint <= SOCIAL_STAT_MAX_POINT, 828);

    if (IS_HERO(pcId))
    {
        datGetCourageLevel(gGlobalWork.heroStatus.socialStats.couragePoint);
        gGlobalWork.heroStatus.socialStats.couragePoint = couragePoint;
        datGetCourageLevel(gGlobalWork.heroStatus.socialStats.couragePoint);
        return;
    }

    gPcs[pcId].socialStats.couragePoint = couragePoint;
}

// FUN_0016d230
void datSetExp(s16 pcId, u32 exp)
{
    if (IS_HERO(pcId))
    {
        gGlobalWork.heroStatus.exp = exp;
    }
    else
    {
        K_ASSERT(false, 858);
    }
}

/* measured: datLevelFromExp MATCH only with opt_loop_invariants on (MISMATCH nd 19 without). */
#pragma opt_loop_invariants on
// FUN_0016d280
u8 datLevelFromExp(s32 exp)
{
    u8 level = 0;
    u8 index = 0;

    while (index < MAX_CHARACTER_LEVEL)
    {
        if (exp < (s32)sPlayerExpThreshold[index])
        {
            return level;
        }
        level++;
        index++;
    }

    return MAX_CHARACTER_LEVEL;
}
#pragma opt_loop_invariants reset

// FUN_0016d2f0
u32 datGetExpUntilNextLevel(s16 pcId)
{
    u8 level;
    u32 nextThreshold;

    if (datGetLevelFromExp_impl(datGetExp_impl(pcId)) == MAX_CHARACTER_LEVEL)
    {
        return 0;
    }

    level = datGetLevelFromExp_impl(datGetExp_impl(pcId)) + 1;
    K_ASSERT(level > 0 && level <= MAX_CHARACTER_LEVEL, 876);

    nextThreshold = sPlayerExpThreshold[level - 1];
    return nextThreshold - datGetExp_impl(pcId);
}

// FUN_0016D560
u8 datDidCharacterLevelUp(s16 pcId, u32 expGain)
{
    u8 level;
    u8 savedCount;

    if (IS_HERO(pcId))
    {
        gGlobalWork.heroStatus.exp += expGain;
        savedCount = datGetLevelFromExp_impl(gGlobalWork.heroStatus.exp);
    }
    else
    {
        K_ASSERT(false, 901);
    }

    level = datGetLevel_impl(pcId);
    if (savedCount != level)
    {
        return true;
    }
    return false;
}

/* Sets a party member's physical condition (GOOD 0, GREAT 2, TIRED 3, SICK 5).
 * When it changes, writes a per-condition value (0 for GOOD, 1 for GREAT with slot pcId + 25 cleared, 50 for TIRED, 60
 * for SICK) into the member's aux data slot pcId + 15; leaving TIRED restores the fatigue counter to oldFatigueCounter. */
// FUN_0016d6b0
void datSetPhysicalCondition(s16 pcId, u16 physicalCondition)
{
    u16 currentPhysicalCondition;
    u16 oldFatigueCounter;

    if (IS_HERO(pcId))
    {
        currentPhysicalCondition = gGlobalWork.heroStatus.physicalState.physicalCondition;
    }
    else
    {
        currentPhysicalCondition = gPcs[pcId].physicalState.physicalCondition;
    }

    if (currentPhysicalCondition != physicalCondition)
    {
        switch (physicalCondition)
        {
            case PHYSICAL_CONDITION_GOOD:
                datSetAuxData(pcId + 15, 0);
                break;
            case PHYSICAL_CONDITION_GREAT:
                datSetAuxData(pcId + 15, 1);
                datSetAuxData(pcId + 25, 0);
                break;
            case PHYSICAL_CONDITION_TIRED:
                datSetAuxData(pcId + 15, 50);
                break;
            case PHYSICAL_CONDITION_SICK:
                datSetAuxData(pcId + 15, 60);
                break;
        }
    }

    if (currentPhysicalCondition == PHYSICAL_CONDITION_TIRED && physicalCondition != PHYSICAL_CONDITION_TIRED)
    {
        extern void datSetFatigueCounter(s16, s16);
        if (IS_HERO(pcId))
        {
            oldFatigueCounter = gGlobalWork.heroStatus.physicalState.oldFatigueCounter;
        }
        else
        {
            oldFatigueCounter = gPcs[pcId].physicalState.oldFatigueCounter;
        }
        datSetFatigueCounter(pcId, oldFatigueCounter);
    }

    if (IS_HERO(pcId))
    {
        gGlobalWork.heroStatus.physicalState.physicalCondition = physicalCondition;
    }
    else
    {
        gPcs[pcId].physicalState.physicalCondition = physicalCondition;
    }
}

// FUN_0016d8b0
void datSetBadStatus(s16 pcId, u32 flags)
{
    DatPc* pc;

    if (IS_HERO(pcId))
    {
        datCalcSetBadStatus(&gGlobalWork.heroUnit, flags);
        return;
    }

    pc = &gPcs[2];

    datCalcSetBadStatus(&pc[pcId - 2].unit, flags);
}

// FUN_0016d930
void datSetFatigueCounter(s16 pcId, u16 fatigueCounter)
{
    if (IS_HERO(pcId))
    {
        gGlobalWork.heroStatus.physicalState.fatigueCounter = fatigueCounter;
        return;
    }

    gPcs[pcId].physicalState.fatigueCounter = fatigueCounter;
}

// FUN_0016d980
void datSetOldFatigueCounter(s16 pcId, u16 oldFatigueCounter)
{
    if (IS_HERO(pcId))
    {
        gGlobalWork.heroStatus.physicalState.oldFatigueCounter = oldFatigueCounter;
        return;
    }

    gPcs[pcId].physicalState.oldFatigueCounter = oldFatigueCounter;
}

// FUN_0016d9d0
void datClearBadStatus(s16 pcId, u32 flags)
{
    DatPc* pc;

    if (IS_HERO(pcId))
    {
        datCalcClearBadStatus(&gGlobalWork.heroUnit, flags);
        return;
    }

    pc = &gPcs[2];

    datCalcClearBadStatus(&pc[pcId - 2].unit, flags);
}

// FUN_0016da50
void datSetEquipmentIdx(s16 pcId, s16 equipmentType, s16 equipmentIdx)
{
    if (IS_HERO(pcId))
    {
        gGlobalWork.heroEquip.equipmentsIdx[equipmentType] = equipmentIdx;
    }
    else
    {
        gPcs[pcId].equipmentsIdx[equipmentType] = equipmentIdx;
    }
}

// FUN_0016dad0
void datSetAiTactic(s16 pcId, s16 aiTacticId)
{
    K_ASSERT(aiTacticId < AI_TACTIC_MAX, 999);

    if (IS_HERO(pcId))
    {
        gGlobalWork.heroUnit.aiTactic = aiTacticId;
        return;
    }

    gPcs[pcId].unit.aiTactic = aiTacticId;
}

// FUN_0016db70
void datInitSocialLink()
{
    memset(&gGlobalWork.heroStatus.socialLink, 0, 0x508);
}

// FUN_0016dba0
s8 datGetSocialLinkLevel(s16 socialLink)
{
    return gGlobalWork.heroStatus.socialLink.socialLinkStat[socialLink];
}


/* Removing this loses datFindHeroPersonaForSocialLink (MATCH nd0 -> MISMATCH nd108) - measured W161. */
#pragma opt_loop_invariants on
/* Finds the hero's highest-level persona whose arcana equals the arcana of a social link.
 * Returns 1 and its id in *personaId, 0 when the stock has none. */
// FUN_0016dbc0
s32 datFindHeroPersonaForSocialLink(s16 socialLink, u32* personaId)
{
    s8 arcana;
    u32 found = false;
    u8 bestLevel = 0;
    s32 bestPersonaId = -1;
    u16 i;

    arcana = (s8)datGetSocialLinkArcana(socialLink);
    for (i = 0; i < 12; i++)
    {
        DatPersonaWork* persona;
        u8 personaArcana;

        if (!datPersonaHeroPersonaValid(i))
        {
            continue;
        }

        persona = datPersonaGetHeroPersona(i);
        personaArcana = (u8)datPersonaGetArcana(persona->id);
        if (personaArcana != arcana ||
            bestLevel >= persona->level)
        {
            continue;
        }

        found = true;
        bestPersonaId = persona->id;
        bestLevel = persona->level;
    }

    if (found == true)
    {
        *personaId = bestPersonaId;
        return true;
    }

    return false;
}

#pragma opt_loop_invariants off

// FUN_0016dce0
u32 datIsSocialLinkIdValid(s16 socialLink)
{
    if (socialLink < 0 || socialLink >= SOCIAL_LINK_COUNT)
    {
        return false;
    }
    return true;
}

// FUN_0016dd20
s8 datGetSocialLinkProgress(s16 socialLink)
{
    return gGlobalWork.heroStatus.socialLink.progress[socialLink];
}

// FUN_0016dd40
s16 datGetActiveSocialLink(void)
{
    return gGlobalWork.heroStatus.socialLink.activeSocialLink;
}

// FUN_0016dd50
s32 datGetMoney(void)
{
    return gGlobalWork.heroMoney;
}

// FUN_0016dd60
s16 datGetPartyId(s32 idx)
{
    return gGlobalWork.partyIds[idx];
}

// FUN_0016dd80
s32 datGetAiTactic(s16 pcId)
{
    if (IS_HERO(pcId))
    {
        return gGlobalWork.heroUnit.aiTactic;
    }

    return gPcs[pcId].unit.aiTactic;
}

// FUN_0016ddd0
void datIncrementEventCounter(s32 index)
{
    u8* counters;

    K_ASSERT(index < 8 && index >= 0, 1257);
    counters = SOCIAL_LINK_BLOCK->extraCounters;
    if (counters[index] < 200)
    {
        counters[index] += 1;
    }
    else
    {
        counters[index] = 200;
    }
}

// FUN_0016de50
u8 datGetEventCounter(s32 index)
{
    K_ASSERT(index < 8 && index >= 0, 1290);

    return gGlobalWork.heroStatus.socialLink.extraCounters[index];
}

// FUN_0016deb0
#pragma opt_loop_invariants on
s16 datFindSocialLinkByArcana(s16 arcana)
{
    s32 socialLink;
    s32 bestLevel;
    s16 bestLink;

    bestLevel = -1;
    bestLink = bestLevel;
    for (socialLink = 0; socialLink < SOCIAL_LINK_COUNT; socialLink++)
    {
        if (gDatSocialLinkArcana[socialLink] == arcana &&
            bestLevel < gGlobalWork.heroStatus.socialLink.socialLinkStat[socialLink])
        {
            bestLink = socialLink;
            bestLevel = gGlobalWork.heroStatus.socialLink.socialLinkStat[socialLink];
        }
    }

    return bestLink;
}

#pragma opt_loop_invariants off

// FUN_0016df30
s8 datGetSocialLinkArcana(s16 socialLink)
{
    u32 valid;

    if (socialLink < 0 || socialLink >= SOCIAL_LINK_COUNT)
    {
        valid = false;
    }
    else
    {
        valid = true;
    }
    if (!valid)
    {
        K_Assert("g_data.c", 0x54b);
    }

    return gDatSocialLinkArcana[socialLink];
}

/* Resets a social link that has not started: its level, its flags and the ten rank resources. The link id is the s16
 * parameter; the setters below take a full word, so each call converts it (one dsll32/dsra32 shared by the calls ahead
 * of the loop, 0x0016E034, and one after it, 0x0016E0B0).
 * measured: datStartSocialLink edits 23 -> 0 with opt_loop_invariants on: the conversion of the rank loop's two calls is
 * hoisted and shared with the three calls before the loop. */
#pragma push
#pragma opt_loop_invariants on
/* Starts a social link that has no rank yet: sets rank 1, clears the link's flag banks and the ten per-rank flag pairs,
 * then marks rank 1 ready and done.
 * Does nothing when the link already has a rank. */
// FUN_0016dfb0
void datStartSocialLink(s16 socialLink)
{
    s32 rank;
    u32 valid;

    if (socialLink < 0 || socialLink >= SOCIAL_LINK_COUNT)
    {
        valid = false;
    }
    else
    {
        valid = true;
    }
    K_ASSERT(valid, 1370);
    if (datSocialLinkLevelIsNotZero(socialLink) != true)
    {
        datSetSocialLinkLevel(socialLink, 1);
        datSetSocialLinkReversedFlag(socialLink, 0);
        datSetSocialLinkBrokenFlag(socialLink, 0);
        datSetSocialLinkCounter(socialLink, 0);
        for (rank = 1; rank <= 10; rank++)
        {
            datSetSocialLinkRankReadyFlag(socialLink, rank, false);
            datSetSocialLinkRankDoneFlag(socialLink, rank, false);
        }
        datSetSocialLinkRankReadyFlag(socialLink, 1, true);
        datSetSocialLinkRankDoneFlag(socialLink, 1, true);
    }
}
#pragma opt_loop_invariants reset
#pragma pop

// FUN_0016e100
u32 datSocialLinkLevelIsNotZero(s16 socialLink)
{
    u32 isValidSocialLink;

    if (socialLink < SOCIAL_LINK_SEES || socialLink >= SOCIAL_LINK_COUNT)
    {
        isValidSocialLink = false;
    }
    else
    {
        isValidSocialLink = true;
    }

    K_ASSERT(isValidSocialLink, 1429);

    if (gGlobalWork.heroStatus.socialLink.socialLinkStat[socialLink] <= 0)
    {
        return false;
    }

    return true;
}


/* Two groups of three {social link, value} pairs (the Kazushi and the Keisuke club links): returns the value of the
 * first link of the selected group whose rank is above 0, else 0. */
// FUN_0016e190
s16 datGetJoinedClubIndex(s32 socialLink)
{
    struct LinkedSocialLink
    {
        s16 socialLink;
        s16 value;
    };
    s32 i;
    s32 socialLinkOffset;
    struct LinkedSocialLink links[2][3] = {
        { { 12, 1 }, { 13, 2 }, { 14, 3 } },
        { { 17, 4 }, { 18, 5 }, { 19, 6 } }
    };
    struct LinkedSocialLink* selectedLinks;

    i = 0;
    socialLinkOffset = socialLink * 3;
    selectedLinks = &links[0][0] + socialLinkOffset;
    for (; i < 3; i++)
    {
        s16 linkedSocialLink;
        u32 valid;

        linkedSocialLink = selectedLinks[i].socialLink;
        if (linkedSocialLink < 0 || linkedSocialLink >= SOCIAL_LINK_COUNT)
        {
            valid = false;
        }
        else
        {
            valid = true;
        }
        K_ASSERT(valid, 1429);
        if (((s8*)&gGlobalWork)[linkedSocialLink + 0x76] > 0)
        {
            return (&links[0][0])[i + socialLinkOffset].value;
        }
    }

    return 0;
}

/* measured: datAddSocialLinkExp nd 187 -> 0 with propagation off: the float `scaled` survives and is converted ahead of the multiplier call; the
   s16 `socialLinkValue` is the one ext retail does before the final store. The pragma region continues into datSetSocialLinkLevel. */
#pragma opt_propagation off
/* Adds experience to a social link of rank 1..9: the amount is scaled when the hero has a persona of the link's arcana,
 * and capped at the next rank's threshold.
 * Reaching the threshold sets the 'ready' flag of the next rank. */
// FUN_0016e2b0
void datAddSocialLinkExp(s16 socialLink, s32 amount)
{
    f32 scaled;
    u32 valid;
    s32 level;
    u32 personaId;
    s16 socialLinkValue;
    const u32* table;
    u32 limit;

    level = gGlobalWork.heroStatus.socialLink.socialLinkStat[socialLink];
    if (socialLink < 0 || socialLink >= SOCIAL_LINK_COUNT)
    {
        valid = false;
    }
    else
    {
        valid = true;
    }
    if (valid && level < 10 && level > 0)
    {
        if (datFindHeroPersonaForSocialLink(socialLink, &personaId) == 1)
        {
            scaled = amount;
            amount = scaled * Comu_GetArcanaBonusScale();
        }
        gGlobalWork.heroStatus.socialLink.socialLinkExp[socialLink] += amount;
        table = Comu_GetRankExpThresholds(socialLink);
        K_ASSERT(table != NULL, 1495);
        limit = table[level - 1];
        if (limit <= gGlobalWork.heroStatus.socialLink.socialLinkExp[socialLink])
        {
            socialLinkValue = socialLink;
            gGlobalWork.heroStatus.socialLink.socialLinkExp[socialLink] = limit;
            datSetSocialLinkRankReadyFlag(socialLinkValue, level + 1, true);
        }
    }
}

/* Sets a social link's rank (asserts <= 10): stores it, resets the exp to 0 or to the previous rank threshold, sets the
 * per-rank ready/done flags for ranks <= rank, and resets the progress to 0. */
// FUN_0016E410
void datSetSocialLinkLevel(s16 socialLink, s8 level)
{
    s32 socialLinkValue;
    s32 levelValue;
    s32 rank;
    u32 valid;
    u32 enabled;
    u32 tableValue;
    const u32* table;

    levelValue = level;
    K_ASSERT(levelValue <= 10, 1516);
    socialLinkValue = socialLink;
    gGlobalWork.heroStatus.socialLink.socialLinkStat[socialLinkValue] = level;
    datResetSocialLinkDaysToReverse(socialLinkValue);

    if (levelValue < 2)
    {
        if (socialLinkValue < 0 || socialLinkValue >= SOCIAL_LINK_COUNT)
        {
            valid = false;
        }
        else
        {
            valid = true;
        }
        if (valid)
        {
            gGlobalWork.heroStatus.socialLink.socialLinkExp[socialLinkValue] = 0;
        }
    }
    if (levelValue > 1 && levelValue <= 10)
    {
        table = Comu_GetRankExpThresholds(socialLinkValue);
        K_ASSERT(table != NULL, 1528);
        tableValue = table[levelValue - 2];
        if (socialLinkValue < 0 || socialLinkValue >= SOCIAL_LINK_COUNT)
        {
            valid = false;
        }
        else
        {
            valid = true;
        }
        if (valid)
        {
            gGlobalWork.heroStatus.socialLink.socialLinkExp[socialLinkValue] =
                tableValue;
        }
    }

    for (rank = 1; rank <= 10; rank++)
    {
        enabled = false;
        if (rank <= levelValue)
        {
            enabled = true;
        }
        datSetSocialLinkRankReadyFlag(socialLinkValue, rank, enabled);
        datSetSocialLinkRankDoneFlag(socialLinkValue, rank, enabled);
    }
    datSetSocialLinkProgress(socialLink, 0);
}
#pragma opt_propagation reset

/* Measured: opt_common_subs off retains the retail index loads for the signed-short API. */
#pragma push
/* Removing this loses datSetSocialLinkProgress (MATCH nd0 -> MISMATCH nd56) - measured. */
#pragma opt_common_subs off
/* Stores a social link's progress clamped to 0..9; ignores an invalid link id. */
// FUN_0016e5f0
void datSetSocialLinkProgress(s16 socialLink, s8 progress)
{
    u32 isValidSocialLink;
    s32 index;
    s8* base;
    s8* value;

    index = socialLink;
    if (index < 0 || index >= 30)
    {
        isValidSocialLink = false;
    }
    else
    {
        isValidSocialLink = true;
    }

    if (!isValidSocialLink)
    {
        return;
    }

    base = SOCIAL_LINK_BLOCK->progress;
    value = base + socialLink;
    *value = progress;
    if (progress < 0)
    {
        *value = 0;
    }
    if (*value >= 10)
    {
        *value = 9;
    }
}
#pragma pop
#pragma opt_common_subs reset

/* Advances a social link's progress by one (clamped 0..9); prints 'no exist comu %s %d' and returns when the link has
 * no rank. */
// FUN_0016e670
void datAddSocialLinkProgress(s16 socialLink)
{
    u32 isValidSocialLink;
    s16 index;
    s8* base;
    s8* progress;

    index = socialLink;
    if (index < 0 || index >= 30)
    {
        isValidSocialLink = false;
    }
    else
    {
        isValidSocialLink = true;
    }

    if (!isValidSocialLink)
    {
        return;
    }

    if (index < SOCIAL_LINK_SEES || index >= SOCIAL_LINK_COUNT)
    {
        isValidSocialLink = false;
    }
    else
    {
        isValidSocialLink = true;
    }
    K_ASSERT(isValidSocialLink, 1429);

    if (gGlobalWork.heroStatus.socialLink.socialLinkStat[index] <= 0)
    {
        printf("no exist comu %s %d", __FILE__, 0x620);
        return;
    }
    base = SOCIAL_LINK_BLOCK->progress;
    progress = base + (s64)socialLink;
    *progress += 1;
    if (*progress < 0)
    {
        *progress = 0;
    }
    if (*progress >= 10)
    {
        *progress = 9;
    }
}

/* Stores the day (days since Apr 5) a social link was last met, clamped to 0..360. */
// FUN_0016E7A0
void datSetSocialLinkLastMetDay(s16 socialLink, s16 day)
{
    u32 isValidSocialLink;

    if (socialLink < 0 || socialLink >= SOCIAL_LINK_COUNT)
    {
        isValidSocialLink = false;
    }
    else
    {
        isValidSocialLink = true;
    }

    if (!isValidSocialLink)
    {
        return;
    }

    if (day < 0)
    {
        gGlobalWork.heroStatus.socialLink.lastMetDay[socialLink] = 0;
        return;
    }
    if (day > 360)
    {
        day = 360;
        gGlobalWork.heroStatus.socialLink.lastMetDay[socialLink] = day;
        return;
    }
    gGlobalWork.heroStatus.socialLink.lastMetDay[socialLink] = day;
}

/* Days since a social link was last met: 0 when never, else the current day count minus the stored day (asserts it is
 * not negative). */
// Provisional name: the day base: whether the value is days since Apr 5 minus lastMetDay exactly (no run printed or compared a value)
// FUN_0016e850
s32 datGetDaysSinceSocialLinkMet(s16 socialLink)
{
    u32 isValidSocialLink;
    s16* dayPtr;
    s16 day;
    s16* dates;

    if (socialLink < 0 || socialLink >= SOCIAL_LINK_COUNT)
    {
        isValidSocialLink = false;
    }
    else
    {
        isValidSocialLink = true;
    }

    K_ASSERT(isValidSocialLink, 1612);
    dates = ((DatSocialLinkGlobalView*)&gGlobalWork)->lastMetDay;
    dayPtr = &dates[socialLink];
    if (*dayPtr == 0)
    {
        return 0;
    }

    day = datGetDaysSinceApr5() - *dayPtr;
    K_ASSERT(day >= 0, 1620);
    return day;
}

// FUN_0016e920
void datSetActiveSocialLink(s16 activeSocialLink)
{
    gGlobalWork.heroStatus.socialLink.activeSocialLink = activeSocialLink;
}

// FUN_0016e930
void datSetMoney(u32 money)
{
    K_ASSERT(money <= 9999999, 1674);

    gGlobalWork.heroMoney = money;
}

// FUN_0016e990
void datSetPartyId(s32 idx, s16 pcId)
{
    gGlobalWork.partyIds[idx] = pcId;
}

// FUN_0016e9b0
u32 datAddMoney(s32 amount)
{
    s32 finalMoney;

    finalMoney = amount + gGlobalWork.heroMoney;
    if (finalMoney > 9999999)
    {
        finalMoney = 9999999;
    }
    else if (finalMoney < 0)
    {
        finalMoney = 0;
    }

    K_ASSERT((u32)finalMoney <= 9999999, 1674);

    gGlobalWork.heroMoney = finalMoney;

    return finalMoney;
}

// Provisional name: never ran, the sign convention (1 = overflow, -1 = underflow) is read from the body only
// FUN_0016ea40
s32 datCheckMoneyAfterAdd(s32 amount)
{
    s32 total = amount + gGlobalWork.heroMoney;

    if (total > 9999999)
    {
        return 1;
    }
    return -(total < 0);
}

/* measured: datScrCmdAddPartyMember MATCH only with opt_loop_invariants on (MISMATCH nd 18 without); datScrCmd_SAVE_PARTY MATCH only with opt_loop_invariants on (MISMATCH nd 39 without); datScrCmd_RESTORE_PARTY MATCH only with opt_loop_invariants on (MISMATCH nd 42 without). */
#pragma opt_loop_invariants on
/* Script command (gScrCmdTable row 133, 2 parameters): when the pc id of the second parameter is not already one of the
 * first three party slots, puts it into the first free of them; replaces slot 2 when all three are used. */
// FUN_0016ea80
u32 datScrCmdAddPartyMember(void)
{
    s32 i;
    s32 j;
    s32 found = false;
    s16* slot;

    for (i = 0; i < 3; i++)
    {
        if (gGlobalWork.partyIds[i] == scrGetIntPara(1))
        {
            found = true;
        }
    }

    if (!found)
    {
        for (j = 0; j < 3; j++)
        {
            slot = &gGlobalWork.partyIds[j];
            if (*slot == PC_NONE)
            {
                *slot = scrGetIntPara(1);
                found = true;
                break;
            }
        }
    }

    if (!found)
    {
        gGlobalWork.partyIds[2] = scrGetIntPara(1);
    }

    return true;
}

// FUN_0016eb80
u32 datScrCmd_SAVE_PARTY()
{
    s16 i;

    for (i = 0; i < 4; i++)
    {
        sSavedPartyIds[i] = gGlobalWork.partyIds[i];
    }

    return true;
}

// FUN_0016EBE0
u32 datScrCmd_RESTORE_PARTY(void)
{
    s16 i;

    for (i = 0; i < 4; i++)
    {
        gGlobalWork.partyIds[i] = sSavedPartyIds[i];
    }
    return true;
}
#pragma opt_loop_invariants reset


// FUN_0016ec40
u32 datScrCmd_CLEAR_PARTY_ID()
{
    gGlobalWork.partyIds[scrGetIntPara(0)] = PC_NONE;

    return true;
}

// FUN_0016ec80
u32 datScrCmd_GET_PARTY_ID()
{
    scrSetIntReturnVal(gGlobalWork.partyIds[scrGetIntPara(0)]);

    return true;
}


/* Removing this loses datScrCmdRemovePartyMember (MATCH nd0 -> MISMATCH nd105) - measured W161. */
/* measured: datScrCmdRemovePartyMember MATCH only with opt_loop_invariants on (MISMATCH nd 105 without). */
#pragma opt_loop_invariants on
/* Script command (gScrCmdTable row 213): removes the pc id of parameter 0 from the four party slots and shifts the
 * later ones down. */
// FUN_0016ecd0
u32 datScrCmdRemovePartyMember(void)
{
    s32 i;
    s32 j;
    s16* slot;
    s16 current;

    for (i = 0; i < 4; i++)
    {
        slot = &gGlobalWork.partyIds[i];
        current = *slot;
        if (current == scrGetIntPara(0))
        {
            *slot = PC_NONE;
            break;
        }
    }

    for (j = 0; j < 4; j++)
    {
        if (gGlobalWork.partyIds[j] == PC_NONE)
        {
            for (; j < 3; j++)
            {
                gGlobalWork.partyIds[j] = gGlobalWork.partyIds[j + 1];
            }
            break;
        }
    }

    return true;
}
#pragma opt_loop_invariants reset

// FUN_0016edd0
u32 datScrCmd_GET_MONEY()
{
    scrSetIntReturnVal(gGlobalWork.heroMoney);

    return true;
}

// FUN_0016ee00
u32 datScrCmd_ADD_MONEY()
{
    s32 baseMoney;
    s32 finalMoney;

    baseMoney = gGlobalWork.heroMoney;
    finalMoney = baseMoney + scrGetIntPara(0);
    if (finalMoney > 9999999)
    {
        finalMoney = 9999999;
    }

    K_ASSERT((u32)finalMoney <= 9999999, 1674);

    gGlobalWork.heroMoney = finalMoney;

    return true;
}

// FUN_0016ee90
u32 datScrCmd_REMOVE_MONEY()
{
    s32 baseMoney;
    s32 finalMoney;

    baseMoney = gGlobalWork.heroMoney;
    if (baseMoney < scrGetIntPara(0))
    {
        finalMoney = 0;
    }
    else
    {
        finalMoney = baseMoney - scrGetIntPara(0);
    }

    K_ASSERT((u32)finalMoney <= 9999999, 1674);

    gGlobalWork.heroMoney = finalMoney;

    return true;
}

// FUN_0016ef20
s16 datGetDaysSinceApr5(void)
{
    return gGlobalWork.calendarWork.daysSinceApr5;
}

// FUN_0016ef30
u8 datGetTime(void)
{
    return gGlobalWork.calendarWork.time;
}

// FUN_0016ef40
s16 datGetDaysSkipTarget()
{
    return gGlobalWork.calendarWork.daysSkipTarget;
}

// FUN_0016ef50
u8 datGetTimeSkipTarget()
{
    return gGlobalWork.calendarWork.timeSkipTarget;
}

// FUN_0016ef60
u32 datGetSkipToTarget()
{
    return gGlobalWork.calendarWork.skipToTarget;
}


/* Removing this loses datLevelFromExp (MATCH nd0 -> MISMATCH nd19) - measured W161. */
// FUN_0016ef70. Updates 'daysSinceApr5' and sets the correct 'FLG_DAY_*' flags
void datSetDaysSinceApr5(s16 daysSinceApr5)
{
    u32 currentWeekDay;

    datSetFlag(FLG_DAY_IS_MONDAY, false);
    datSetFlag(FLG_DAY_IS_TUESDAY, false);
    datSetFlag(FLG_DAY_IS_WEDNESDAY, false);
    datSetFlag(FLG_DAY_IS_THURSDAY, false);
    datSetFlag(FLG_DAY_IS_FRIDAY, false);
    datSetFlag(FLG_DAY_IS_SATURDAY, false);
    datSetFlag(FLG_DAY_IS_SUNDAY, false);
    datSetFlag(FLG_DAY_IS_DAYOFF, false);

    if (daysSinceApr5 != gGlobalWork.calendarWork.daysSinceApr5)
    {
        datClearPendingComuEvent(); 
        datClearLinkPicks();
        datSetFlag(FLG_COMU_MORNING_CLASS_DONE, false);
    }

    gGlobalWork.calendarWork.daysSinceApr5 = daysSinceApr5;

    currentWeekDay = clndGetCurrentWeekDay();
    switch (currentWeekDay)
    {
        case CALENDAR_DAY_SUNDAY:    datSetFlag(FLG_DAY_IS_SUNDAY, true);    break;
        case CALENDAR_DAY_MONDAY:    datSetFlag(FLG_DAY_IS_MONDAY, true);    break;
        case CALENDAR_DAY_TUESDAY:   datSetFlag(FLG_DAY_IS_TUESDAY, true);   break;
        case CALENDAR_DAY_WEDNESDAY: datSetFlag(FLG_DAY_IS_WEDNESDAY, true); break;
        case CALENDAR_DAY_THURSDAY:  datSetFlag(FLG_DAY_IS_THURSDAY, true);  break;
        case CALENDAR_DAY_FRIDAY:    datSetFlag(FLG_DAY_IS_FRIDAY, true);    break;
        case CALENDAR_DAY_SATURDAY:  datSetFlag(FLG_DAY_IS_SATURDAY, true);  break;
    }

    if (clndIsHolidayOrSunday())
    {
        datSetFlag(FLG_DAY_IS_DAYOFF, true);
    }
}
// FUN_0016f150
void datSetTime(u8 time)
{
    gGlobalWork.calendarWork.time = time;
}
// FUN_0016f160
void datSetDaysSkipTarget(s16 days)
{
    gGlobalWork.calendarWork.daysSkipTarget = days;
}

// FUN_0016f170
void datSetTimeSkipTarget(u8 time)
{
    gGlobalWork.calendarWork.timeSkipTarget = time;
}

// FUN_0016f180
void datSetSkipToTarget(u32 val)
{
    gGlobalWork.calendarWork.skipToTarget = val;
}

// FUN_0016f190
u32 datGetFlag(s32 bit)
{
    s32 mask;
    s32 idx;

    idx = bit / 32;
    mask = bit % 32;

    return (gGlobalWork.flags[idx] & (1 << mask)) != 0;
}

/* Removing this loses datFindSocialLinkByArcana (MATCH nd0 -> MISMATCH nd47) - measured W161. */
// FUN_0016f1f0. See 'g_flags.h' !!!
void datSetFlag(s32 bit, u32 enabled)
{
    s32 mask;
    s32 idx;

    K_ASSERT(bit >= 0 && bit < FLG_MAX, 1933);

    if (bit == 4982)
    {
        printf("hit \n");
    }

    idx = bit / 32;
    mask = bit % 32;
    mask = 1 << mask;
    
    if (enabled)
    {
        gGlobalWork.flags[idx] |= mask;
        return;
    }

    gGlobalWork.flags[idx] &= ~mask;
}
// FUN_0016f2e0
void datClearFlagAll()
{
    s32 i;
    DatGlobal* work;
    u32* p;

    i = 0;
    work = &gGlobalWork;
    for (; i < FLG_ARR_SIZE; i++)
    {
        p = work->flags + i;
        *p = 0;
    }
}

// FUN_0016f320
void datInitDefaultOptions(void)
{
    gGlobalWork.flags[12] |= 0x8;
    gGlobalWork.flags[12] |= 0x10;
    gGlobalWork.flags[12] &= ~0x20;
    gGlobalWork.flags[12] |= 0x40;
    gGlobalWork.flags[12] &= ~0x80;
    gGlobalWork.flags[12] &= ~0x100;
    gGlobalWork.flags[12] &= ~0x200;

    datPersonaSetStockCapacityTier(1);
}
// FUN_0016f380
s32 datGetAuxData(s32 idx)
{
    K_ASSERT(idx < 128, 2001);

    return gGlobalWork.auxData[idx];
}

// FUN_0016f3e0
void datSetAuxData(s32 idx, s32 value)
{
    K_ASSERT(idx < 128, 2007);

    gGlobalWork.auxData[idx] = value;
}
// FUN_0016f450
void datClearAuxData(void)
{
    s32 i;
    DatGlobal* work;
    s32* slot;

    i = 0;
    work = &gGlobalWork;
    for (; i < 0x7f; i++)
    {
        slot = work->auxData + i;
        *slot = 0;
    }
}

// FUN_0016f490
s32 datCountEquipments(s16 pcId)
{
    s32 count;
    s32 pcValue;

    count = 0;
    pcValue = pcId;
    if (pcValue == -1)
    {
        s32 index;
        DatEquipment* equipment;

        index = 0;
        equipment = gEquipmentStock;
        for (; index < 20; index++)
        {
            if (equipment[index].id != 0)
            {
                count++;
            }
        }
        return count;
    }

    if (pcValue == 1)
    {
        s32 index;
        DatEquipment* equipment;

        index = 0;
        equipment = gGlobalWork.heroEquip.equipments;
        for (; index < 300; index++)
        {
            if (equipment[index].id != 0)
            {
                count++;
            }
        }
        return count;
    }

    if (pcValue >= 0x100)
    {
        s32 index;
        DatPc* record;

        index = 0;
        /* the record bias is applied after the unbiased base (retail folds it into the load displacement, lhu -0x6948 / -0x66C);
         * every `gPartyPcs[pcValue - 2]` / `gPartyPcs + pcValue - 2` spelling multiplies the biased index and measures 59-66 */
        record = gPartyPcs + pcValue;
        for (; index < 4; index++)
        {
            DatEquipment* equipment = &record[-0x102].altEquipments[index];
            if (equipment->id != 0)
            {
                count++;
            }
        }
        return count;
    }

    {
        s32 index;
        DatPc* record;

        index = 0;
        record = gPartyPcs + pcValue;
        for (; index < 4; index++)
        {
            DatEquipment* equipment = &record[-2].equipments[index];
            if (equipment->id != 0)
            {
                count++;
            }
        }
    }

    return count;
}

/* measured: datPersonaGetEquipmentStatBonus (datPersona.c) expands this lookup in place as retail does (auto_inline on, no other caller in the unit). */
#pragma push
#pragma auto_inline on
// FUN_0016f630
u16 datGetEquipmentId(s16 pcId, s32 equipmentIdx)
{
    s32 offset;
    u8* equipment;

    if (pcId == -1)
    {
        return gEquipmentStock[equipmentIdx].id;
    }
    else if (IS_HERO(pcId))
    {
        return gGlobalWork.heroEquip.equipments[equipmentIdx].id;
    }
    else if (pcId >= 0x100)
    {
        return gPcs[pcId - 0x100].altEquipments[equipmentIdx].id;
    }

    return gPcs[pcId].equipments[equipmentIdx].id;
}
#pragma pop

// FUN_0016f720
u32 datGetEquipmentType(s16 pcId, s32 equipmentIdx)
{
    DatEquipment* base;

    if (pcId == -1)
    {
        return gEquipmentStock[equipmentIdx].type;
    }
    else if (IS_HERO(pcId))
    {
        base = gGlobalWork.heroEquip.equipments;
        return base[equipmentIdx].type;
    }
    else if (pcId >= 0x100)
    {
        return gPcs[pcId - 0x100].altEquipments[equipmentIdx].type;
    }

    return gPcs[pcId].equipments[equipmentIdx].type;
}

// FUN_0016f810
u8 datGetEquipmentRank(s16 pcId, s32 equipmentIdx)
{
    u8* base;

    if (pcId == -1)
    {
        return gEquipmentStock[equipmentIdx].rank;
    }
    else if (IS_HERO(pcId))
    {
        return gGlobalWork.heroEquip.equipments[equipmentIdx].rank;
    }
    else if (pcId >= 0x100)
    {
        return gPcs[pcId - 0x100].altEquipments[equipmentIdx].rank;
    }

    return gPcs[pcId].equipments[equipmentIdx].rank;
}

// FUN_0016f900
u8 datGetEquipmentEffect(s16 pcId, s32 equipmentIdx)
{
    u8* base;

    if (pcId == -1)
    {
        return gEquipmentStock[equipmentIdx].effect;
    }
    else if (IS_HERO(pcId))
    {
        return gGlobalWork.heroEquip.equipments[equipmentIdx].effect;
    }
    else if (pcId >= 0x100)
    {
        return gPcs[pcId - 0x100].altEquipments[equipmentIdx].effect;
    }

    return gPcs[pcId].equipments[equipmentIdx].effect;
}

/* Removing this loses datScrCmdAddPartyMember (MATCH nd0 -> MISMATCH nd18) - measured W161. */
// FUN_0016f9f0
u16 datGetEquipmentAttack(s16 pcId, s32 equipmentIdx)
{
    DatEquipment* base;

    if (pcId == -1)
    {
        return gEquipmentStock[equipmentIdx].attack;
    }
    else if (IS_HERO(pcId))
    {
        base = gGlobalWork.heroEquip.equipments;
        return base[equipmentIdx].attack;
    }
    else if (pcId >= 0x100)
    {
        return gPcs[pcId - 0x100].altEquipments[equipmentIdx].attack;
    }

    return gPcs[pcId].equipments[equipmentIdx].attack;
}

// FUN_0016fae0
u16 datGetEquipmentAccuracy(s16 pcId, s32 equipmentIdx)
{
    DatEquipment* base;

    if (pcId == -1)
    {
        return gEquipmentStock[equipmentIdx].accuracy;
    }
    else if (IS_HERO(pcId))
    {
        base = gGlobalWork.heroEquip.equipments;
        return base[equipmentIdx].accuracy;
    }
    else if (pcId >= 0x100)
    {
        return gPcs[pcId - 0x100].altEquipments[equipmentIdx].accuracy;
    }

    return gPcs[pcId].equipments[equipmentIdx].accuracy;
}
// FUN_0016fbd0
u16 datGetEquipmentDefense(s16 pcId, s32 equipmentIdx)
{
    DatEquipment* base;

    if (pcId == -1)
    {
        return gEquipmentStock[equipmentIdx].defense;
    }
    else if (IS_HERO(pcId))
    {
        base = gGlobalWork.heroEquip.equipments;
        return base[equipmentIdx].defense;
    }
    else if (pcId >= 0x100)
    {
        return gPcs[pcId - 0x100].altEquipments[equipmentIdx].defense;
    }

    return gPcs[pcId].equipments[equipmentIdx].defense;
}

// FUN_0016fcc0
u16 datGetEquipmentEvasion(s16 pcId, s32 equipmentIdx)
{
    DatEquipment* base;

    if (pcId == -1)
    {
        return gEquipmentStock[equipmentIdx].evasion;
    }
    else if (IS_HERO(pcId))
    {
        base = gGlobalWork.heroEquip.equipments;
        return base[equipmentIdx].evasion;
    }
    else if (pcId >= 0x100)
    {
        return gPcs[pcId - 0x100].altEquipments[equipmentIdx].evasion;
    }

    return gPcs[pcId].equipments[equipmentIdx].evasion;
}

/* Returns the equipment record of a pc id and slot: -1 the shared stock, the hero's equipments, ids 0x100 and up the
 * alternate equipment of that party member, else the party member's equipments. */
// FUN_0016FDB0
DatEquipment* datGetEquipmentPtr(s16 pcId, s32 equipmentIdx)
{
    s32 pcIndex;
    DatPc* pcs;

    if (pcId == -1)
    {
        return &gEquipmentStock[equipmentIdx];
    }
    else if (IS_HERO(pcId))
    {
        return &gGlobalWork.heroEquip.equipments[equipmentIdx];
    }
    else if (pcId >= 0x100)
    {
        DatPc* altPcs;

        pcIndex = pcId - 0x102;
        altPcs = &gPcs[2];
        return &altPcs[pcIndex].altEquipments[equipmentIdx];
    }

    pcIndex = pcId - 2;
    pcs = &gPcs[2];
    return &pcs[pcIndex].equipments[equipmentIdx];
}

// FUN_0016fea0
void datSetEquipmentId(s16 pcId, s32 equipmentIdx, u16 id)
{
    if (pcId == -1)
    {
        gEquipmentStock[equipmentIdx].id = id;
    }
    else if (IS_HERO(pcId))
    {
        gGlobalWork.heroEquip.equipments[equipmentIdx].id = id;
    }
    else if (pcId >= 0x100)
    {
        gPcs[pcId - 0x100].altEquipments[equipmentIdx].id = id;
    }
    else
    {
        gPcs[pcId].equipments[equipmentIdx].id = id;
    }
}


// FUN_0016ff90
void datSetEquipmentType(s16 pcId, s32 equipmentIdx, u32 type)
{
    DatEquipment* base;

    if (pcId == -1)
    {
        gEquipmentStock[equipmentIdx].type = type;
    }
    else if (IS_HERO(pcId))
    {
        base = gGlobalWork.heroEquip.equipments;
        base[equipmentIdx].type = type;
    }
    else if (pcId >= 0x100)
    {
        gPcs[pcId - 0x100].altEquipments[equipmentIdx].type = type;
    }
    else
    {
        gPcs[pcId].equipments[equipmentIdx].type = type;
    }
}


// FUN_00170080
void datSetEquipmentRank(s16 pcId, s32 equipmentIdx, u8 rank)
{
    if (pcId == -1)
    {
        gEquipmentStock[equipmentIdx].rank = rank;
    }
    else if (IS_HERO(pcId))
    {
        gGlobalWork.heroEquip.equipments[equipmentIdx].rank = rank;
    }
    else if (pcId >= 0x100)
    {
        gPcs[pcId - 0x100].altEquipments[equipmentIdx].rank = rank;
    }
    else
    {
        gPcs[pcId].equipments[equipmentIdx].rank = rank;
    }
}

// FUN_00170170
void datSetEquipmentEffect(s16 pcId, s32 equipmentIdx, u8 effect)
{
    if (pcId == -1)
    {
        gEquipmentStock[equipmentIdx].effect = effect;
    }
    else if (IS_HERO(pcId))
    {
        gGlobalWork.heroEquip.equipments[equipmentIdx].effect = effect;
    }
    else if (pcId >= 0x100)
    {
        gPcs[pcId - 0x100].altEquipments[equipmentIdx].effect = effect;
    }
    else
    {
        gPcs[pcId].equipments[equipmentIdx].effect = effect;
    }
}

// FUN_00170260
void datSetEquipmentAttack(s16 pcId, s32 equipmentIdx, u16 attack)
{
    DatEquipment* base;

    if (pcId == -1)
    {
        gEquipmentStock[equipmentIdx].attack = attack;
    }
    else if (IS_HERO(pcId))
    {
        base = gGlobalWork.heroEquip.equipments;
        base[equipmentIdx].attack = attack;
    }
    else if (pcId >= 0x100)
    {
        gPcs[pcId - 0x100].altEquipments[equipmentIdx].attack = attack;
    }
    else
    {
        gPcs[pcId].equipments[equipmentIdx].attack = attack;
    }
}

// FUN_00170350
void datSetEquipmentAccuracy(s16 pcId, s32 equipmentIdx, u16 accuracy)
{
    DatEquipment* base;

    if (pcId == -1)
    {
        gEquipmentStock[equipmentIdx].accuracy = accuracy;
    }
    else if (IS_HERO(pcId))
    {
        base = gGlobalWork.heroEquip.equipments;
        base[equipmentIdx].accuracy = accuracy;
    }
    else if (pcId >= 0x100)
    {
        gPcs[pcId - 0x100].altEquipments[equipmentIdx].accuracy = accuracy;
    }
    else
    {
        gPcs[pcId].equipments[equipmentIdx].accuracy = accuracy;
    }
}

// FUN_00170440
void datSetEquipmentDefense(s16 pcId, s32 equipmentIdx, u16 defense)
{
    DatEquipment* base;

    if (pcId == -1)
    {
        gEquipmentStock[equipmentIdx].defense = defense;
    }
    else if (IS_HERO(pcId))
    {
        base = gGlobalWork.heroEquip.equipments;
        base[equipmentIdx].defense = defense;
    }
    else if (pcId >= 0x100)
    {
        gPcs[pcId - 0x100].altEquipments[equipmentIdx].defense = defense;
    }
    else
    {
        gPcs[pcId].equipments[equipmentIdx].defense = defense;
    }
}

// FUN_00170530
void datSetEquipmentEvasion(s16 pcId, s32 equipmentIdx, u16 evasion)
{
    DatEquipment* base;

    if (pcId == -1)
    {
        gEquipmentStock[equipmentIdx].evasion = evasion;
    }
    else if (IS_HERO(pcId))
    {
        base = gGlobalWork.heroEquip.equipments;
        base[equipmentIdx].evasion = evasion;
    }
    else if (pcId >= 0x100)
    {
        gPcs[pcId - 0x100].altEquipments[equipmentIdx].evasion = evasion;
    }
    else
    {
        gPcs[pcId].equipments[equipmentIdx].evasion = evasion;
    }
}








// FUN_00170620
DatPcEquipPair* datGetItemSlotPtr(s16 pcId, s16 index)
{
    DatPc* pc = &gPcs[2];

    return &pc[pcId - 2].itemSlots[index];
}

// FUN_00170670
u16 datGetItemSlotId(s16 pcId, s16 index)
{
    return gPcs[pcId].itemSlots[index].id;
}

// FUN_001706c0
s16 datGetItemSlotValue(s16 pcId, s16 index)
{
    return gPcs[pcId].itemSlots[index].value;
}

// FUN_00170710
void datSetItemSlotValue(s16 pcId, s16 index, s16 value)
{
    gPcs[pcId].itemSlots[index].value = value;
}

#pragma push
#pragma opt_loop_invariants on
// FUN_00170760
u16 datGetItemCount(s16 pcId, s16 itemId)
{
    return datGetItemCount_impl(pcId, itemId);
}
#pragma opt_loop_invariants reset
#pragma pop

#pragma push
#pragma opt_loop_invariants on
/* Sets the count of consumable item `itemId` for a holder: the hero's itemCounts, the shared stock (pcId -1) or the
 * {id, value} pairs of a pc id >= 0x100 (the matching pair, else the first free one, gets the count; its id is cleared
 * when the count is 0).
 * Asserts the count <= 99. */
// FUN_00170860
void datSetItemCount(s16 pcId, s16 itemId, u16 count)
{
    s32 i;
    s32 j;

    K_ASSERT(count <= 99, 0x925);
    if (pcId == PC_HERO)
    {
        gGlobalWork.heroEquip.itemCounts[itemId - 4000] = count;
        return;
    }
    if (pcId == -1)
    {
        D_00831CE0[itemId] = count;
        return;
    }
    if (pcId >= 0x100)
    {
        for (i = 0; i < 20; i++)
        {
            if (pcId == gPartyPcs[pcId - 0x102].equipPairs[i].id)
            {
                gPartyPcs[pcId - 0x102].equipPairs[i].value = count;
                if (count == 0)
                {
                    gPartyPcs[pcId - 0x102].equipPairs[i].id = 0;
                }
                return;
            }
        }
        for (j = 0; j < 20; j++)
        {
            if (gPartyPcs[pcId - 0x102].equipPairs[j].id == 0)
            {
                gPartyPcs[pcId - 0x102].equipPairs[j].value = count;
                if (count == 0)
                {
                    gPartyPcs[pcId - 0x102].equipPairs[j].id = 0;
                }
                return;
            }
        }
    }
}
#pragma opt_loop_invariants reset
#pragma pop

// Provisional name: what equipPairs holds (the items a member collected while exploring), ran in two long runs but its returned id was never compared with anything
// FUN_00170a40
u16 datGetEquipPairId(s16 pcId, s16 index)
{
    if (pcId >= 0x100)
    {
        pcId -= 0x100;
    }
    return gPcs[pcId].equipPairs[index].id;
}

// FUN_00170ab0
s16 datGetEquipPairValue(s16 pcId, s16 index)
{
    if (pcId >= 0x100)
    {
        pcId -= 0x100;
    }
    return gPcs[pcId].equipPairs[index].value;
}

// FUN_00170b20
void datSetEquipPairId(s16 pcId, s16 index, u16 value)
{
    if (pcId >= 0x100)
    {
        pcId -= 0x100;
    }
    gPcs[pcId].equipPairs[index].id = value;
}

// FUN_00170b90
void datSetEquipPairValue(s16 pcId, s16 index, s16 value)
{
    if (pcId >= 0x100)
    {
        pcId -= 0x100;
    }
    gPcs[pcId].equipPairs[index].value = value;
}

#pragma push
#pragma opt_loop_invariants on
// FUN_00170c00
u32 datAddItemCount(s16 pcId, s16 itemId, s16 delta)
{
    s32 value = datGetItemCount_impl(pcId, itemId) + delta;

    if (value >= 99)
    {
        value = 99;
    }
    else if (value < 0)
    {
        value = 0;
    }
    datSetItemCount(pcId, itemId, value);
    return value;
}
#pragma opt_loop_invariants reset
#pragma pop

// FUN_00170d60
void* datGetWeaponRecord(s16 weaponId)
{
    if (weaponId < 1000)
    {
        return &gDatWeaponRecords[weaponId];
    }
    return NULL;
}

// FUN_00170da0
void* datGetArmorRecord(s16 armorId)
{
    if (armorId >= ARMOR_FIRST && armorId < BOOTS_FIRST)
    {
        return &gDatArmorRecords[armorId - 1000];
    }
    return NULL;
}

// FUN_00170df0
void* datGetFootwearRecord(s16 bootsId)
{
    if (bootsId >= BOOTS_FIRST && bootsId < ACCESSORY_FIRST)
    {
        return &gDatFootwearRecords[bootsId - 2000];
    }
    return NULL;
}

// FUN_00170e40
void* datGetAccessoryRecord(s16 accessoryId)
{
    if (accessoryId >= ACCESSORY_FIRST && accessoryId < ITEM_FIRST)
    {
        return &gDatAccessoryRecords[accessoryId - 3000];
    }
    return NULL;
}

// FUN_00170e90
void* datGetSkillCardRecord(s16 itemId)
{
    if (itemId >= 3000)
    {
        return &gDatSkillCardTable[itemId - 4000];
    }
    return NULL;
}

// FUN_00170ed0
void* datGetItemRecord(s16 itemId, s32* category)
{
    return datGetResource_impl(itemId, category);
}

/* Index of an item id inside its category: subtracts the start of the weapon / armor / footwear / accessory /
 * consumable / key item range. */
// FUN_00171060
s16 datGetItemIndexInCategory(s16 itemId)
{
    itemId = (s16)itemId;
    if (itemId < ARMOR_FIRST)
    {
        return itemId;
    }
    if (itemId < BOOTS_FIRST)
    {
        return itemId - 1000;
    }
    if (itemId < ACCESSORY_FIRST)
    {
        return itemId - 2000;
    }
    if (itemId < ITEM_FIRST)
    {
        return itemId - 3000;
    }
    if (itemId < KEYITEM_FIRST)
    {
        return itemId - 4000;
    }
    return itemId - 5000;
}

static const DatNameRow sDatArmorNames[129] = // 005dfa10
{
    { "Dummy", "Dummy", "Dummy", "Dummy", "Dummy" },
    { "Plain Shirt", "Plain Shirt", "Plain Shirt", "Plain Shirt", "Plain Shirt" },
    { "Knit Cardigan", "Knit Cardigan", "Knit Cardigan", "Knit Cardigan", "Knit Cardigan" },
    { "Ruffled Blouse", "Ruffled Blouse", "Ruffled Blouse", "Ruffled Blouse", "Ruffled Blouse" },
    { "Dress Shirt", "Dress Shirt", "Dress Shirt", "Dress Shirt", "Dress Shirt" },
    { "Red Vest", "Red Vest", "Red Vest", "Red Vest", "Red Vest" },
    { "Zip Hoodie", "Zip Hoodie", "Zip Hoodie", "Zip Hoodie", "Zip Hoodie" },
    { "Long Pea Coat", "Long Pea Coat", "Long Pea Coat", "Long Pea Coat", "Long Pea Coat" },
    { "All-purpose Apron", "All-purpose Apron", "All-purpose Apron", "All-purpose Apron", "All-purpose Apron" },
    { "Emergency Vest", "Emergency Vest", "Emergency Vest", "Emergency Vest", "Emergency Vest" },
    { "Rash Guard", "Rash Guard", "Rash Guard", "Rash Guard", "Rash Guard" },
    { "Camo Shirt", "Camo Shirt", "Camo Shirt", "Camo Shirt", "Camo Shirt" },
    { "Bulletproof Shirt", "Bulletproof Shirt", "Bulletproof Shirt", "Bulletproof Shirt", "Bulletproof Shirt" },
    { "Metal Protector", "Metal Protector", "Metal Protector", "Metal Protector", "Metal Protector" },
    { "Amenity Suit", "Amenity Suit", "Amenity Suit", "Amenity Suit", "Amenity Suit" },
    { "0x100F", "0x100F", "0x100F", "0x100F", "0x100F" },
    { "0x1010", "0x1010", "0x1010", "0x1010", "0x1010" },
    { "0x1011", "0x1011", "0x1011", "0x1011", "0x1011" },
    { "0x1012", "0x1012", "0x1012", "0x1012", "0x1012" },
    { "Master's Garment", "Master's Garment", "Master's Garment", "Master's Garment", "Master's Garment" },
    { "Amigo Poncho", "Amigo Poncho", "Amigo Poncho", "Amigo Poncho", "Amigo Poncho" },
    { "Bulletproof Vest", "Bulletproof Vest", "Bulletproof Vest", "Bulletproof Vest", "Bulletproof Vest" },
    { "Tetra Jammer", "Tetra Jammer", "Tetra Jammer", "Tetra Jammer", "Tetra Jammer" },
    { "Robe of Salvation", "Robe of Salvation", "Robe of Salvation", "Robe of Salvation", "Robe of Salvation" },
    { "Mantle of Wind", "Mantle of Wind", "Mantle of Wind", "Mantle of Wind", "Mantle of Wind" },
    { "Robe of Warding", "Robe of Warding", "Robe of Warding", "Robe of Warding", "Robe of Warding" },
    { "Defender Cloak", "Defender Cloak", "Defender Cloak", "Defender Cloak", "Defender Cloak" },
    { "Gigantic Armor", "Gigantic Armor", "Gigantic Armor", "Gigantic Armor", "Gigantic Armor" },
    { "Kukai's Vestment", "Kukai's Vestment", "Kukai's Vestment", "Kukai's Vestment", "Kukai's Vestment" },
    { "Kaiser Armor", "Kaiser Armor", "Kaiser Armor", "Kaiser Armor", "Kaiser Armor" },
    { "Final Armor", "Final Armor", "Final Armor", "Final Armor", "Final Armor" },
    { "Demon's Mail", "Demon's Mail", "Demon's Mail", "Demon's Mail", "Demon's Mail" },
    { "Rangda Robe", "Rangda Robe", "Rangda Robe", "Rangda Robe", "Rangda Robe" },
    { "Papal Robe", "Papal Robe", "Papal Robe", "Papal Robe", "Papal Robe" },
    { "Armor of Light", "Armor of Light", "Armor of Light", "Armor of Light", "Armor of Light" },
    { "0x1023", "0x1023", "0x1023", "0x1023", "0x1023" },
    { "Silver Plate", "Silver Plate", "Silver Plate", "Silver Plate", "Silver Plate" },
    { "Carbon Jacket", "Carbon Jacket", "Carbon Jacket", "Carbon Jacket", "Carbon Jacket" },
    { "Shirt of Chivalry", "Shirt of Chivalry", "Shirt of Chivalry", "Shirt of Chivalry", "Shirt of Chivalry" },
    { "Sid's Jacket", "Sid's Jacket", "Sid's Jacket", "Sid's Jacket", "Sid's Jacket" },
    { "0x1028", "0x1028", "0x1028", "0x1028", "0x1028" },
    { "0x1029", "0x1029", "0x1029", "0x1029", "0x1029" },
    { "Tigerhide Belt", "Tigerhide Belt", "Tigerhide Belt", "Tigerhide Belt", "Tigerhide Belt" },
    { "Hero's Knickers", "Hero's Knickers", "Hero's Knickers", "Hero's Knickers", "Hero's Knickers" },
    { "0x102C", "0x102C", "0x102C", "0x102C", "0x102C" },
    { "Stealth Shirt", "Stealth Shirt", "Stealth Shirt", "Stealth Shirt", "Stealth Shirt" },
    { "Powered Suit", "Powered Suit", "Powered Suit", "Powered Suit", "Powered Suit" },
    { "0x102F", "0x102F", "0x102F", "0x102F", "0x102F" },
    { "0x1030", "0x1030", "0x1030", "0x1030", "0x1030" },
    { "0x1031", "0x1031", "0x1031", "0x1031", "0x1031" },
    { "Hallowed Plate", "Hallowed Plate", "Hallowed Plate", "Hallowed Plate", "Hallowed Plate" },
    { "Phantom Robe", "Phantom Robe", "Phantom Robe", "Phantom Robe", "Phantom Robe" },
    { "0x1034", "0x1034", "0x1034", "0x1034", "0x1034" },
    { "0x1035", "0x1035", "0x1035", "0x1035", "0x1035" },
    { "High-cut Armor", "High-cut Armor", "High-cut Armor", "High-cut Armor", "High-cut Armor" },
    { "0x1037", "0x1037", "0x1037", "0x1037", "0x1037" },
    { "0x1038", "0x1038", "0x1038", "0x1038", "0x1038" },
    { "Battle Leotard", "Battle Leotard", "Battle Leotard", "Battle Leotard", "Battle Leotard" },
    { "Spiked Bra", "Spiked Bra", "Spiked Bra", "Spiked Bra", "Spiked Bra" },
    { "0x103B", "0x103B", "0x103B", "0x103B", "0x103B" },
    { "Eternal Plate", "Eternal Plate", "Eternal Plate", "Eternal Plate", "Eternal Plate" },
    { "Dog Suit", "Dog Suit", "Dog Suit", "Dog Suit", "Dog Suit" },
    { "Cross Dog Suit", "Cross Dog Suit", "Cross Dog Suit", "Cross Dog Suit", "Cross Dog Suit" },
    { "Titanium Dog Suit", "Titanium Dog Suit", "Titanium Dog Suit", "Titanium Dog Suit", "Titanium Dog Suit" },
    { "Light Dog Suit", "Light Dog Suit", "Light Dog Suit", "Light Dog Suit", "Light Dog Suit" },
    { "Leather Dog Suit", "Leather Dog Suit", "Leather Dog Suit", "Leather Dog Suit", "Leather Dog Suit" },
    { "Metal Dog Suit", "Metal Dog Suit", "Metal Dog Suit", "Metal Dog Suit", "Metal Dog Suit" },
    { "Dark Dog Suit", "Dark Dog Suit", "Dark Dog Suit", "Dark Dog Suit", "Dark Dog Suit" },
    { "Powered Dog Suit", "Powered Dog Suit", "Powered Dog Suit", "Powered Dog Suit", "Powered Dog Suit" },
    { "Lunar Dog Suit", "Lunar Dog Suit", "Lunar Dog Suit", "Lunar Dog Suit", "Lunar Dog Suit" },
    { "Aura Dog Suit", "Aura Dog Suit", "Aura Dog Suit", "Aura Dog Suit", "Aura Dog Suit" },
    { "Aramid Vest", "Aramid Vest", "Aramid Vest", "Aramid Vest", "Aramid Vest" },
    { "Aramid Harness", "Aramid Harness", "Aramid Harness", "Aramid Harness", "Aramid Harness" },
    { "Aramid Semi-Shell", "Aramid Semi-Shell", "Aramid Semi-Shell", "Aramid Semi-Shell", "Aramid Semi-Shell" },
    { "Aramid Full-Shell", "Aramid Full-Shell", "Aramid Full-Shell", "Aramid Full-Shell", "Aramid Full-Shell" },
    { "Aramid Plate", "Aramid Plate", "Aramid Plate", "Aramid Plate", "Aramid Plate" },
    { "Aramid Compound", "Aramid Compound", "Aramid Compound", "Aramid Compound", "Aramid Compound" },
    { "Ergo Scale", "Ergo Scale", "Ergo Scale", "Ergo Scale", "Ergo Scale" },
    { "Ergo Armor", "Ergo Armor", "Ergo Armor", "Ergo Armor", "Ergo Armor" },
    { "Fifth Number", "Fifth Number", "Fifth Number", "Fifth Number", "Fifth Number" },
    { "Papillon Method", "Papillon Method", "Papillon Method", "Papillon Method", "Papillon Method" },
    { "Blue Shorts", "Blue Shorts", "Blue Shorts", "Blue Shorts", "Blue Shorts" },
    { "Pink Bikini", "Pink Bikini", "Pink Bikini", "Pink Bikini", "Pink Bikini" },
    { "Blue Swimwear", "Blue Swimwear", "Blue Swimwear", "Blue Swimwear", "Blue Swimwear" },
    { "Elegant Bikini", "Elegant Bikini", "Elegant Bikini", "Elegant Bikini", "Elegant Bikini" },
    { "Sky Sundress", "Sky Sundress", "Sky Sundress", "Sky Sundress", "Sky Sundress" },
    { "Baseball Jersey", "Baseball Jersey", "Baseball Jersey", "Baseball Jersey", "Baseball Jersey" },
    { "Turtleneck", "Turtleneck", "Turtleneck", "Turtleneck", "Turtleneck" },
    { "Red Shorts", "Red Shorts", "Red Shorts", "Red Shorts", "Red Shorts" },
    { "0x1059", "0x1059", "0x1059", "0x1059", "0x1059" },
    { "Enamel Torso", "Enamel Torso", "Enamel Torso", "Enamel Torso", "Enamel Torso" },
    { "Velour Torso", "Velour Torso", "Velour Torso", "Velour Torso", "Velour Torso" },
    { "Nacre Torso", "Nacre Torso", "Nacre Torso", "Nacre Torso", "Nacre Torso" },
    { "Bisque Torso", "Bisque Torso", "Bisque Torso", "Bisque Torso", "Bisque Torso" },
    { "Bulletproof Torso", "Bulletproof Torso", "Bulletproof Torso", "Bulletproof Torso", "Bulletproof Torso" },
    { "Chevalier Torso", "Chevalier Torso", "Chevalier Torso", "Chevalier Torso", "Chevalier Torso" },
    { "Zircon Torso", "Zircon Torso", "Zircon Torso", "Zircon Torso", "Zircon Torso" },
    { "Jacquedrose", "Jacquedrose", "Jacquedrose", "Jacquedrose", "Jacquedrose" },
    { "Vermelies", "Vermelies", "Vermelies", "Vermelies", "Vermelies" },
    { "Oceanus Scale", "Oceanus Scale", "Oceanus Scale", "Oceanus Scale", "Oceanus Scale" },
    { "Soul of Athena", "Soul of Athena", "Soul of Athena", "Soul of Athena", "Soul of Athena" },
    { "Joruri Tengu", "Joruri Tengu", "Joruri Tengu", "Joruri Tengu", "Joruri Tengu" },
    { "Aigis Armor v.100", "Aigis Armor v.100", "Aigis Armor v.100", "Aigis Armor v.100", "Aigis Armor v.100" },
    { "Meseauzer", "Meseauzer", "Meseauzer", "Meseauzer", "Meseauzer" },
    { "0x1068", "0x1068", "0x1068", "0x1068", "0x1068" },
    { "Hard Dog Suit", "Hard Dog Suit", "Hard Dog Suit", "Hard Dog Suit", "Hard Dog Suit" },
    { "S.Outfit Main", "S.Outfit Main", "S.Outfit Main", "S.Outfit Main", "S.Outfit Main" },
    { "W.Outfit Main", "W.Outfit Main", "W.Outfit Main", "W.Outfit Main", "W.Outfit Main" },
    { "S.Outfit Junpei", "S.Outfit Junpei", "S.Outfit Junpei", "S.Outfit Junpei", "S.Outfit Junpei" },
    { "W.Outfit Junpei", "W.Outfit Junpei", "W.Outfit Junpei", "W.Outfit Junpei", "W.Outfit Junpei" },
    { "S.Outfit Akihiko", "S.Outfit Akihiko", "S.Outfit Akihiko", "S.Outfit Akihiko", "S.Outfit Akihiko" },
    { "W.Outfit Akihiko", "W.Outfit Akihiko", "W.Outfit Akihiko", "W.Outfit Akihiko", "W.Outfit Akihiko" },
    { "S.Outfit Yukari", "S.Outfit Yukari", "S.Outfit Yukari", "S.Outfit Yukari", "S.Outfit Yukari" },
    { "W.Outfit Yukari", "W.Outfit Yukari", "W.Outfit Yukari", "W.Outfit Yukari", "W.Outfit Yukari" },
    { "S.Outfit Mitsuru", "S.Outfit Mitsuru", "S.Outfit Mitsuru", "S.Outfit Mitsuru", "S.Outfit Mitsuru" },
    { "W.Outfit Mitsuru", "W.Outfit Mitsuru", "W.Outfit Mitsuru", "W.Outfit Mitsuru", "W.Outfit Mitsuru" },
    { "W.Outfit Ken", "W.Outfit Ken", "W.Outfit Ken", "W.Outfit Ken", "W.Outfit Ken" },
    { "Maid Outfit (Y)", "Maid Outfit (Y)", "Maid Outfit (Y)", "Maid Outfit (Y)", "Maid Outfit (Y)" },
    { "Maid Outfit (M)", "Maid Outfit (M)", "Maid Outfit (M)", "Maid Outfit (M)", "Maid Outfit (M)" },
    { "S.Uniform Main", "S.Uniform Main", "S.Uniform Main", "S.Uniform Main", "S.Uniform Main" },
    { "S.Uniform Junpei", "S.Uniform Junpei", "S.Uniform Junpei", "S.Uniform Junpei", "S.Uniform Junpei" },
    { "S.Uniform Akihiko", "S.Uniform Akihiko", "S.Uniform Akihiko", "S.Uniform Akihiko", "S.Uniform Akihiko" },
    { "S.Uniform Yukari", "S.Uniform Yukari", "S.Uniform Yukari", "S.Uniform Yukari", "S.Uniform Yukari" },
    { "S.Uniform Mitsuru", "S.Uniform Mitsuru", "S.Uniform Mitsuru", "S.Uniform Mitsuru", "S.Uniform Mitsuru" },
    { "W.Uniform Aigis", "W.Uniform Aigis", "W.Uniform Aigis", "W.Uniform Aigis", "W.Uniform Aigis" },
    { "S.Uniform Ken", "S.Uniform Ken", "S.Uniform Ken", "S.Uniform Ken", "S.Uniform Ken" },
    { "Maid Outfit (A)", "Maid Outfit (A)", "Maid Outfit (A)", "Maid Outfit (A)", "Maid Outfit (A)" },
    { "Rock Dog Suit", "Rock Dog Suit", "Rock Dog Suit", "Rock Dog Suit", "Rock Dog Suit" },
    { "Dummy", "Dummy", "Dummy", "Dummy", "Dummy" },
};

static const DatNameRow sDatFootwearNames[98] = // 005e08c0
{
    { "Dummy", "Dummy", "Dummy", "Dummy", "Dummy" },
    { "Engineer Boots", "Engineer Boots", "Engineer Boots", "Engineer Boots", "Engineer Boots" },
    { "Brown Loafers", "Brown Loafers", "Brown Loafers", "Brown Loafers", "Brown Loafers" },
    { "Knee-high Boots", "Knee-high Boots", "Knee-high Boots", "Knee-high Boots", "Knee-high Boots" },
    { "Straight Tip", "Straight Tip", "Straight Tip", "Straight Tip", "Straight Tip" },
    { "Inverse Shoes", "Inverse Shoes", "Inverse Shoes", "Inverse Shoes", "Inverse Shoes" },
    { "Soccer Shoes", "Soccer Shoes", "Soccer Shoes", "Soccer Shoes", "Soccer Shoes" },
    { "Western Boots", "Western Boots", "Western Boots", "Western Boots", "Western Boots" },
    { "Health Sandals", "Health Sandals", "Health Sandals", "Health Sandals", "Health Sandals" },
    { "Max Safety Shoes", "Max Safety Shoes", "Max Safety Shoes", "Max Safety Shoes", "Max Safety Shoes" },
    { "Rubber Sole", "Rubber Sole", "Rubber Sole", "Rubber Sole", "Rubber Sole" },
    { "High-tech Sandals", "High-tech Sandals", "High-tech Sandals", "High-tech Sandals", "High-tech Sandals" },
    { "Leather Boots", "Leather Boots", "Leather Boots", "Leather Boots", "Leather Boots" },
    { "Inline Skates", "Inline Skates", "Inline Skates", "Inline Skates", "Inline Skates" },
    { "Mechanical Geta", "Mechanical Geta", "Mechanical Geta", "Mechanical Geta", "Mechanical Geta" },
    { "Combat Boots", "Combat Boots", "Combat Boots", "Combat Boots", "Combat Boots" },
    { "Crimson Greaves", "Crimson Greaves", "Crimson Greaves", "Crimson Greaves", "Crimson Greaves" },
    { "Magic Sandals", "Magic Sandals", "Magic Sandals", "Magic Sandals", "Magic Sandals" },
    { "Cyber Shoes", "Cyber Shoes", "Cyber Shoes", "Cyber Shoes", "Cyber Shoes" },
    { "Silent Sandals", "Silent Sandals", "Silent Sandals", "Silent Sandals", "Silent Sandals" },
    { "Needle Shoes", "Needle Shoes", "Needle Shoes", "Needle Shoes", "Needle Shoes" },
    { "Jet Boots", "Jet Boots", "Jet Boots", "Jet Boots", "Jet Boots" },
    { "Greaves of Dawn", "Greaves of Dawn", "Greaves of Dawn", "Greaves of Dawn", "Greaves of Dawn" },
    { "Assassin's Shoes", "Assassin's Shoes", "Assassin's Shoes", "Assassin's Shoes", "Assassin's Shoes" },
    { "Mirage Sandals", "Mirage Sandals", "Mirage Sandals", "Mirage Sandals", "Mirage Sandals" },
    { "0x2019", "0x2019", "0x2019", "0x2019", "0x2019" },
    { "0x201A", "0x201A", "0x201A", "0x201A", "0x201A" },
    { "Shoes of Light", "Shoes of Light", "Shoes of Light", "Shoes of Light", "Shoes of Light" },
    { "Shoes of Bane", "Shoes of Bane", "Shoes of Bane", "Shoes of Bane", "Shoes of Bane" },
    { "Idaten's Sandals", "Idaten's Sandals", "Idaten's Sandals", "Idaten's Sandals", "Idaten's Sandals" },
    { "War God's Boots", "War God's Boots", "War God's Boots", "War God's Boots", "War God's Boots" },
    { "Holy Shoes", "Holy Shoes", "Holy Shoes", "Holy Shoes", "Holy Shoes" },
    { "Goddess Boots", "Goddess Boots", "Goddess Boots", "Goddess Boots", "Goddess Boots" },
    { "Hanzo's Sandals", "Hanzo's Sandals", "Hanzo's Sandals", "Hanzo's Sandals", "Hanzo's Sandals" },
    { "0x2022", "0x2022", "0x2022", "0x2022", "0x2022" },
    { "0x2023", "0x2023", "0x2023", "0x2023", "0x2023" },
    { "Dragon Boots", "Dragon Boots", "Dragon Boots", "Dragon Boots", "Dragon Boots" },
    { "R/C Geta", "R/C Geta", "R/C Geta", "R/C Geta", "R/C Geta" },
    { "0x2026", "0x2026", "0x2026", "0x2026", "0x2026" },
    { "Rugged Geta", "Rugged Geta", "Rugged Geta", "Rugged Geta", "Rugged Geta" },
    { "Killer Cleats", "Killer Cleats", "Killer Cleats", "Killer Cleats", "Killer Cleats" },
    { "0x2029", "0x2029", "0x2029", "0x2029", "0x2029" },
    { "Lion Sandals", "Lion Sandals", "Lion Sandals", "Lion Sandals", "Lion Sandals" },
    { "Warrior's Boots", "Warrior's Boots", "Warrior's Boots", "Warrior's Boots", "Warrior's Boots" },
    { "0x202C", "0x202C", "0x202C", "0x202C", "0x202C" },
    { "0x202D", "0x202D", "0x202D", "0x202D", "0x202D" },
    { "Vernal Sandals", "Vernal Sandals", "Vernal Sandals", "Vernal Sandals", "Vernal Sandals" },
    { "0x202F", "0x202F", "0x202F", "0x202F", "0x202F" },
    { "0x2030", "0x2030", "0x2030", "0x2030", "0x2030" },
    { "0x2031", "0x2031", "0x2031", "0x2031", "0x2031" },
    { "Hallowed Boots", "Hallowed Boots", "Hallowed Boots", "Hallowed Boots", "Hallowed Boots" },
    { "0x2033", "0x2033", "0x2033", "0x2033", "0x2033" },
    { "Beast Leggings", "Beast Leggings", "Beast Leggings", "Beast Leggings", "Beast Leggings" },
    { "0x2035", "0x2035", "0x2035", "0x2035", "0x2035" },
    { "Quick Pumps", "Quick Pumps", "Quick Pumps", "Quick Pumps", "Quick Pumps" },
    { "0x2037", "0x2037", "0x2037", "0x2037", "0x2037" },
    { "Sexy Heels", "Sexy Heels", "Sexy Heels", "Sexy Heels", "Sexy Heels" },
    { "0x2039", "0x2039", "0x2039", "0x2039", "0x2039" },
    { "0x203A", "0x203A", "0x203A", "0x203A", "0x203A" },
    { "0x203B", "0x203B", "0x203B", "0x203B", "0x203B" },
    { "Eternal Shoes", "Eternal Shoes", "Eternal Shoes", "Eternal Shoes", "Eternal Shoes" },
    { "Bare Paws", "Bare Paws", "Bare Paws", "Bare Paws", "Bare Paws" },
    { "0x203E", "0x203E", "0x203E", "0x203E", "0x203E" },
    { "0x203F", "0x203F", "0x203F", "0x203F", "0x203F" },
    { "0x2040", "0x2040", "0x2040", "0x2040", "0x2040" },
    { "0x2041", "0x2041", "0x2041", "0x2041", "0x2041" },
    { "0x2042", "0x2042", "0x2042", "0x2042", "0x2042" },
    { "0x2043", "0x2043", "0x2043", "0x2043", "0x2043" },
    { "0x2044", "0x2044", "0x2044", "0x2044", "0x2044" },
    { "0x2045", "0x2045", "0x2045", "0x2045", "0x2045" },
    { "0x2046", "0x2046", "0x2046", "0x2046", "0x2046" },
    { "Civilized Legs", "Civilized Legs", "Civilized Legs", "Civilized Legs", "Civilized Legs" },
    { "Fiber Legs", "Fiber Legs", "Fiber Legs", "Fiber Legs", "Fiber Legs" },
    { "Pearlite Legs", "Pearlite Legs", "Pearlite Legs", "Pearlite Legs", "Pearlite Legs" },
    { "Fullerene Legs", "Fullerene Legs", "Fullerene Legs", "Fullerene Legs", "Fullerene Legs" },
    { "Ceramic Legs", "Ceramic Legs", "Ceramic Legs", "Ceramic Legs", "Ceramic Legs" },
    { "Cobalt Legs", "Cobalt Legs", "Cobalt Legs", "Cobalt Legs", "Cobalt Legs" },
    { "Titanium Legs", "Titanium Legs", "Titanium Legs", "Titanium Legs", "Titanium Legs" },
    { "Cermet Legs", "Cermet Legs", "Cermet Legs", "Cermet Legs", "Cermet Legs" },
    { "Ergo Legs", "Ergo Legs", "Ergo Legs", "Ergo Legs", "Ergo Legs" },
    { "Kugelbein", "Kugelbein", "Kugelbein", "Kugelbein", "Kugelbein" },
    { "Black Loafers", "Black Loafers", "Black Loafers", "Black Loafers", "Black Loafers" },
    { "Dummy", "Dummy", "Dummy", "Dummy", "Dummy" },
    { "Enamel Pied", "Enamel Pied", "Enamel Pied", "Enamel Pied", "Enamel Pied" },
    { "Suede Pied", "Suede Pied", "Suede Pied", "Suede Pied", "Suede Pied" },
    { "Solid Pied", "Solid Pied", "Solid Pied", "Solid Pied", "Solid Pied" },
    { "Bisque Pied", "Bisque Pied", "Bisque Pied", "Bisque Pied", "Bisque Pied" },
    { "Alumina Pied", "Alumina Pied", "Alumina Pied", "Alumina Pied", "Alumina Pied" },
    { "Titanium Pied", "Titanium Pied", "Titanium Pied", "Titanium Pied", "Titanium Pied" },
    { "Zircon Pied", "Zircon Pied", "Zircon Pied", "Zircon Pied", "Zircon Pied" },
    { "Baskins", "Baskins", "Baskins", "Baskins", "Baskins" },
    { "Leprechaun Toe", "Leprechaun Toe", "Leprechaun Toe", "Leprechaun Toe", "Leprechaun Toe" },
    { "Blood Aries", "Blood Aries", "Blood Aries", "Blood Aries", "Blood Aries" },
    { "Swan Legs", "Swan Legs", "Swan Legs", "Swan Legs", "Swan Legs" },
    { "Ella's Slippers", "Ella's Slippers", "Ella's Slippers", "Ella's Slippers", "Ella's Slippers" },
    { "Aigis Legs v.100", "Aigis Legs v.100", "Aigis Legs v.100", "Aigis Legs v.100", "Aigis Legs v.100" },
    { "Centurion", "Centurion", "Centurion", "Centurion", "Centurion" },
    { "Dummy", "Dummy", "Dummy", "Dummy", "Dummy" },
};

static const char *const sDatAccessoryNames[152] = // 005e17c0
{
    "Dummy!",
    "Power Band",
    "Mega Power Band",
    "Giga Power Band",
    "Tera Power Band",
    "Magic Band",
    "Mega Magic Band",
    "Giga Magic Band",
    "Tera Magic Band",
    "Guard Band",
    "Mega Guard Band",
    "Giga Guard Band",
    "Tera Guard Band",
    "Speed Band",
    "Mega Speed Band",
    "Giga Speed Band",
    "Tera Speed Band",
    "Luck Band",
    "Mega Luck Band",
    "Giga Luck Band",
    "Tera Luck Band",
    "0x3015",
    "Black God's Rock",
    "0x3017",
    "0x3018",
    "0x3019",
    "Kohryu's Scale",
    "0x301B",
    "0x301C",
    "0x301D",
    "Mystic Rock",
    "0x301F",
    "0x3020",
    "0x3021",
    "Blazing Flame",
    "0x3023",
    "0x3024",
    "0x3025",
    "Frozen Stone",
    "0x3027",
    "0x3028",
    "0x3029",
    "Lightning Gloves",
    "0x302B",
    "0x302C",
    "0x302D",
    "Storm Ring",
    "0x302F",
    "0x3030",
    "White Feather",
    "Radiant Halo",
    "0x3033",
    "Black Feather",
    "Ring of Darkness",
    "0x3036",
    "Narcissus Flower",
    "Staunch Anklets",
    "Unbreakable Cage",
    "Serpent's Eye",
    "Ring of Serenity",
    "Frost Cap",
    "Lightning Armlet",
    "Alicorn",
    "Tome of the Void",
    "Omnipotent Orb",
    "Slash Ward",
    "Slash Repeller",
    "Strike Ward",
    "Strike Repeller",
    "Pierce Ward",
    "Pierce Repeller",
    "Flame Charm",
    "Eye of Flame",
    "Ice Charm",
    "Eye of Ice",
    "Wind Charm",
    "Eye of Wind",
    "Thunder Charm",
    "Eye of Thunder",
    "Masakado's Hair",
    "Book of Enoch",
    "Fire Bracers",
    "Agni Bracers",
    "Ice Bracers",
    "Varuna Bracers",
    "Thunder Bracers",
    "Indra Bracers",
    "Wind Bracers",
    "Vayu Bracers",
    "Indigo Cape",
    "Rosary",
    "Prayer Beads",
    "0x305C",
    "0x305D",
    "0x305E",
    "Frenzy Beads",
    "Warrior's Seal",
    "War God's Seal",
    "Berserker's Seal",
    "Land Badge",
    "Earth Badge",
    "Space Badge",
    "Mage's Mark",
    "Sorcerer's Mark",
    "Wizard's Mark",
    "0x3069",
    "0x306A",
    "0x306B",
    "0x306C",
    "Power Enhancer",
    "Guard Enhancer",
    "Speed Enhancer",
    "Shadow Sensor",
    "Sigma Drive",
    "Omega Drive",
    "Barbaric Bracers",
    "Divine Pillar",
    "Chakra Ring",
    "Rudra Ring",
    "0x3077",
    "0x3078",
    "0x3079",
    "Draupnir",
    "Spirit Bracers",
    "Sacrificial Idol",
    "0x307D",
    "0x307E",
    "0x307F",
    "Portable Player",
    "Silver Necklace",
    "Heart Choker",
    "Leather Gloves",
    "Red Ribbon",
    "Koromaru Wings",
    "Fancy Nails",
    "Wristband",
    "Beanie",
    "Silver Ring",
    "0x308A",
    "Platinum Watch",
    "0x308C",
    "0x308D",
    "0x308E",
    "Bead Necklace",
    "Life Ring",
    "Energy Ring",
    "Vitality Ring",
    "Spirit Ring",
    "Spell Ring",
    "Magic Ring",
    "Dummy",
    0,
};

static const char *const sDatConsumableNames[224] = // 005e2700
{
    "Dummy",
    "Medicine",
    "Medical Powder",
    "Bead",
    "Snuff Soul",
    "Chewing Soul",
    "Precious Egg",
    "Soma",
    "Dis-Poison",
    "Revival Bead",
    "Balm of Life",
    "Me Patra Gem",
    "Muscle Drink",
    "Odd Morsel",
    "Rancid Gravy",
    "Powerful Drug",
    "Umugi Water",
    "Amrita Water",
    "Nihil Longsword",
    "Dis-Rage",
    "Dis-Charm",
    "Treasure Box Cash",
    "Purifying Rice",
    "Curse Paper",
    "Fierce Sutra",
    "Agility Sutra",
    "Protection Sutra",
    "Flame Magatama",
    "Gale Magatama",
    "Frigid Magatama",
    "Shock Magatama",
    "0x401F",
    "Patra Gem",
    "Traesto Gem",
    "Bead Chain",
    "Magic Mirror",
    "Attack Mirror",
    "Dekaja Gem",
    "Dekunda Gem",
    "Homunculus",
    "Plume of Dusk",
    "Agilao Gem",
    "Maragi Gem",
    "Bufula Gem",
    "Mabufu Gem",
    "Garula Gem",
    "Magaru Gem",
    "Zionga Gem",
    "Mazio Gem",
    "Megido Gem",
    "Trafuri Gem",
    "0x4033",
    "Sword of Page",
    "Sword of Knight",
    "Sword of Queen",
    "Sword of King",
    "Cup of Page",
    "Cup of Knight",
    "Cup of Queen",
    "Cup of King",
    "Wand of Page",
    "Wand of Knight",
    "Wand of Queen",
    "Wand of King",
    "Coin of Page",
    "Coin of Knight",
    "Coin of Queen",
    "Coin of King",
    "0x4044",
    "Nihil Sword",
    "Nihil Gloves",
    "Nihil Spear",
    "Nihil Bow",
    "Nihil Axe",
    "Nihil Knife",
    "Nihil Gun",
    "0x404C",
    "0x404D",
    "0x404E",
    "0x404F",
    "Rose Bouquet",
    "Red Pine Bonsai",
    "Mini Cactus",
    "Glass Vase",
    "Perfume",
    "Brand Purse",
    "Brand Watch",
    "Brand Bag",
    "Teddy Bear",
    "Japanese Doll",
    "Kaleidoscope",
    "Goggle-eyed Idol",
    "Jack Frost Doll",
    "Book Cover",
    "Lucky Charm",
    "Ganesha Bank",
    "Amethyst",
    "Aquamarine",
    "Emerald",
    "Onyx",
    "Opal",
    "Garnet",
    "Sapphire",
    "Diamond",
    "Turquoise",
    "Topaz",
    "Pearl",
    "Ruby",
    "Weird Takoyaki",
    "Wild Burger",
    "Instant Ramen",
    "Side Dish",
    "Dr. Salt",
    "Mad Bull",
    "SoBay",
    "Moonkist",
    "Cielo Mist",
    "Nastea",
    "BauerBar",
    "Cylon Tea",
    "1UP",
    "Starvicks",
    "Aguafeena",
    "Durian Soda",
    "Fountain Dew",
    "Jumbo Juice",
    "V6",
    "Special Drink",
    "Beetle Shell",
    "Old Lantern",
    "Yakisoba Bread",
    "Apple Strudel",
    "Cutlet Sandwich",
    "Melon Bread",
    "Crab Bread",
    "Fried Bread",
    "Coffee Jelly",
    "Chocolate Cake",
    "Fuuka's Cookie",
    "Champagne",
    "Medicated Patch",
    "Handmade Keychain",
    "0x408E",
    "0x408F",
    "Wealth Coin",
    "Treasure Coin",
    "Supreme Coin",
    "Opulent Coin",
    "Luxury Coin",
    "Glorious Coin",
    "Megidolaon Gem",
    "Oden Juice",
    "Super Cat Food",
    "Red Quillon",
    "White Quillon",
    "Black Quillon",
    "0x409C",
    "0x409D",
    "Lead Medal",
    "Steel Medal",
    "Bronze Medal",
    "Silver Medal",
    "Gold Medal",
    "Anatomical Model",
    "Gekkoukan Boogie",
    "Queen Elizabeth",
    "Mahjong Tile",
    "Inari Sushi",
    "Platinum Medal",
    "Bronze Figurine",
    "Snake Scale",
    "Relic Fragment",
    "Greasy Gear",
    "Tiara's Hair",
    "Knight's Reins",
    "Empress's Mirror",
    "Gold Handguard",
    "Gold Ring",
    "Red Armor Plate",
    "Pink Feather",
    "Moon Tablet",
    "Sand of Time",
    "Rainbow Hair",
    "Bloody Button",
    "Shadow Shard",
    "Shadow Crystal",
    "Empress's Mask",
    "Vibrant Cloth",
    "Beetle Horn",
    "Golden Beard",
    "Massive Wheel",
    "Dense Rock",
    "Broken Heart",
    "Fine Statuette",
    "Nama-yatsuhashi",
    "Pickled Turnip",
    "Konpeito",
    "Mibu Cracker",
    "Diet Food",
    "Super Diet Food",
    "Veggie Supplement",
    "Health Supplement",
    "Mega Protein",
    "Sappy Jelly",
    "Mind Supplement",
    "Copper Doorknob",
    "Silver Glasses",
    "Golden Pacifier",
    "Platinum Noseplug",
    "Diamond Pickler",
    "Steel Right Arm",
    "Broken Wheel",
    "Shining Beard",
    "Ebon Heart",
    "Fire Element",
    "Thunder Element",
    "Ice Element",
    "Throne of Ruin",
    "Burning Grail",
    "Scarlet Choker",
    "Infernal Armor",
    "Bloody Horse",
    "All-Seeing Eye",
    "0x40DF",
};

static const char *const sDatKeyItemNames[130] = // 005e2e60
{
    "Dummy",
    "Velvet Key",
    "Steel Fragment",
    "0x5003",
    "Handmade Choker",
    "0x5005",
    "0x5006",
    "Cheap Lighter",
    "Persimmon Fruit",
    "Yukari's Strap",
    "Headphones",
    "Motorcycle Key",
    "Kids' Letter",
    "Manga",
    "Sports Tape",
    "0x500F",
    "Screenshot Data",
    "Award Letter",
    "Charred Screw",
    "Bead Ring",
    "0x5014",
    "Money Pouch",
    "Thank-you Letter",
    "Reserve Tag",
    "Car Key",
    "Gourmet License",
    "Worn Notebook",
    "0x501B",
    "Red Fountain Pen",
    "Persimmon Leaf",
    "0x501E",
    "0x501F",
    "Platinum Bookmark",
    "Torn Black Cloth",
    "Sugar Key",
    "Machine Core",
    "Marionette",
    "Lily Petal",
    "Masakados",
    "Old Document 01",
    "Old Document 02",
    "Old Document 03",
    "Old Document 04",
    "Old Document 05",
    "Old Document 06",
    "Old Document 07",
    "Old Document 08",
    "0x502F",
    "Small Cheongsam",
    "Book of Ancients",
    "Blue Scale",
    "Rainbow Feather",
    "Red Muffler",
    "Kanetsugu's Helm",
    "Colorless Mask",
    "Pine Resin",
    "Fencing Epee",
    "Glasses Wipe",
    "Poinsettia",
    "Handheld Game",
    "Fruit Knife",
    "Featherman R",
    "Amateur Protein",
    "Gourmet Dog Food",
    "Machine Oil",
    "Key of Time",
    "True Key",
    "0x5043",
    "0x5044",
    "0x5045",
    "0x5046",
    "0x5047",
    "0x5048",
    "0x5049",
    "0x504A",
    "0x504B",
    "0x504C",
    "0x504D",
    "0x504E",
    "0x504F",
    "0x5050",
    "0x5051",
    "0x5052",
    "0x5053",
    "0x5054",
    "0x5055",
    "0x5056",
    "0x5057",
    "0x5058",
    "0x5059",
    "0x505A",
    "0x505B",
    "0x505C",
    "0x505D",
    "0x505E",
    "0x505F",
    "0x5060",
    "0x5061",
    "0x5062",
    "0x5063",
    "0x5064",
    "0x5065",
    "0x5066",
    "0x5067",
    "0x5068",
    "0x5069",
    "0x506A",
    "0x506B",
    "0x506C",
    "0x506D",
    "0x506E",
    "0x506F",
    "0x5070",
    "0x5071",
    "0x5072",
    "0x5073",
    "0x5074",
    "0x5075",
    "0x5076",
    "0x5077",
    "0x5078",
    "0x5079",
    "0x507A",
    "0x507B",
    "0x507C",
    "0x507D",
    "0x507E",
    "0x507F",
    "",
    0,
};

/* Name string of an item id: weapon, armor and footwear ids index tables of 5 name columns by `rank`, accessories,
 * consumables and key items one name each. */
// FUN_00171110
const char* datGetItemName(s16 id, s16 rank)
{
    s32 idValue = id;
    if (idValue < ARMOR_FIRST)
    {
        return sDatWeaponNames[idValue][rank];
    }
    if (idValue < BOOTS_FIRST)
    {
        return sDatArmorNames[idValue - 1000][rank];
    }
    if (idValue < ACCESSORY_FIRST)
    {
        return sDatFootwearNames[idValue - 2000][rank];
    }
    if (idValue < ITEM_FIRST)
    {
        return sDatAccessoryNames[idValue - 3000];
    }
    if (idValue < KEYITEM_FIRST)
    {
        return sDatConsumableNames[idValue - 4000];
    }
    return sDatKeyItemNames[idValue - 5000];
}

// FUN_00171250
u32 datGetItemCategory(s16 itemId)
{
    if (itemId < ARMOR_FIRST)
    {
        return 0;
    }
    if (itemId < BOOTS_FIRST)
    {
        return 1;
    }
    if (itemId < ACCESSORY_FIRST)
    {
        return 2;
    }
    if (itemId < ITEM_FIRST)
    {
        return 3;
    }
    return 4;
}

// FUN_001712D0
u16 datGetItemEquipMask(s16 id)
{
    s32 category;
    void* resource = datGetItemRecord(id, &category);

    switch (category)
    {
    case 0:
        return ((DatWeaponRecord*)resource)->equipMask;
    case 1:
        return ((DatArmorRecord*)resource)->equipMask;
    case 2:
        return ((DatFootwearRecord*)resource)->equipMask;
    case 3:
        return ((DatAccessoryRecord*)resource)->equipMask;
    default:
        return 0;
    }
}

// FUN_00171360
u32 datIsKeyItemId(u16 itemId)
{
    if (itemId < 5000)
    {
        return 0;
    }

    return itemId < 0x1408;
}

/* Marks a key item (id 5000..5127) as owned by setting its bit in gGlobalWork.flags (flag number id - 0x1188); asserts
 * the id range. */
// FUN_00171390
void datAddKeyItem(u32 itemId)
{
    s32 index;
    u16 eventFlag;
    u32 valid;

    eventFlag = itemId;
    if (eventFlag < 5000)
    {
        valid = false;
    }
    else if (eventFlag >= 0x1408)
    {
        valid = false;
    }
    else
    {
        valid = true;
    }
    if (!valid)
    {
        K_Assert("g_data.c", 0x9fe);
    }

    index = eventFlag - 0x1188;
    if (index < 0 || index >= 0x1600)
    {
        K_Assert("g_data.c", 0x78d);
    }
    if (index == 0x1376)
    {
        printf((char*)&gSpecialStatusMessage);
    }
    gGlobalWork.flags[((u16)itemId - 0x1188) / 32] |=
        1u << (((u16)itemId - 0x1188) % 32);
}

// FUN_001714b0
u8* datGetRankWeightRow(s32 index)
{
    return gDatRankWeightRows[index].weights;
}

// FUN_001714d0
DatStatRangeRow* datGetStatRangeRow(s32 index)
{
    return &gDatStatRangeRows[index];
}

// FUN_001714f0
DatEffectPricingRow* datGetEffectPricingRow(s32 index)
{
    return &gDatEffectPricingRows[index];
}

// FUN_00171510
f32 datGetRankScale(s16 row, s16 column)
{
    return gDatRankScaleTable[row][column];
}

// FUN_00171550
u8 datRollEquipmentEffect(u8 unused1, u32 unused2, u16 rollTableIndex)
{
    u32 random = RpRandom() % 100;
    s32 i;
    u32 threshold = 0;
    DatEffectRollRow* table;

    i = 0;
    table = gDatEffectRollRows;
    table += rollTableIndex;
    for (; i < 16; i++)
    {
        threshold += table->entries[i].chance;
        if (random <= threshold)
        {
            return gDatEffectRollRows[rollTableIndex].entries[i].effect;
        }
    }
    return gDatEffectRollRows[rollTableIndex].entries[15].effect;
}

/* For weapons, armor and footwear: reads the row's effect roll table index and returns that table's single effect when its
 * first entry is a certain (100%) roll, else 0xff; consumables and accessories give 0. */
// FUN_001715f0
u32 datGetFixedEffect(s16 id)
{
    s32 category;
    u8* resource;
    DatEffectRollRow* row;
    s32 tableIndex = 0;

    id = (s16)id;
    if (id >= ITEM_FIRST)
    {
        return 0;
    }

    if (id < ARMOR_FIRST)
    {
        category = 0;
    }
    else if (id < BOOTS_FIRST)
    {
        category = 1;
    }
    else if (id < ACCESSORY_FIRST)
    {
        category = 2;
    }
    else if (id < ITEM_FIRST)
    {
        category = 3;
    }
    else
    {
        category = 4;
    }

    switch (category)
    {
    case 0:
        resource = datGetResource0_impl(id);
        tableIndex = ((DatWeaponRecord*)resource)->tableIndex;
        break;
    case 1:
        resource = datGetResource1_impl(id);
        tableIndex = ((DatArmorRecord*)resource)->tableIndex;
        break;
    case 2:
        resource = datGetResource2_impl(id);
        tableIndex = ((DatFootwearRecord*)resource)->tableIndex;
        break;
    case 3:
        return 0;
    }

    row = &gDatEffectRollRows[tableIndex];
    return row->entries[0].chance == 'd' ? row->entries[0].effect : 0xff;
}

// FUN_001717b0
DatSocialLinkBlock* datGetSocialLinkBlock(void)
{
    return SOCIAL_LINK_BLOCK;
}

/* Retail checks bounds at 0xAD0, then at 0xAC3 before querying the pending flag. */
static inline bool datSocialLinkHasPendingFlag(s32 socialLink)
{
    s32 valid = true;

    if ((s16)socialLink < 0 || (s16)socialLink >= SOCIAL_LINK_COUNT)
    {
        valid = false;
    }
    K_ASSERT(valid, 0xAC3);
    return datIsFlagSet(socialLink + FLG_COMU_PENDING_BASE) == 1;
}

// Provisional name: the word 'Pending': that flag bank 0x920 means 'about to reverse' is inferred from its callers, not seen set
// FUN_001717C0
s32 datIsSocialLinkReversedOrPending(s32 socialLink)
{
    s32 valid;

    if ((s16)socialLink < 0 || (s16)socialLink >= SOCIAL_LINK_COUNT)
    {
        valid = false;
    }
    else
    {
        valid = true;
    }
    K_ASSERT(valid, 0xAD0);
    if (datIsFlagSet(socialLink + FLG_COMU_REVERSED_BASE) == 1 || datSocialLinkHasPendingFlag(socialLink) == true)
    {
        return true;
    }
    return false;
}

/* Counts one more into a social link's counter (DatSocialLinkBlock.counters), capped at 0x20. */
// Provisional name: never ran, what the counter counts (reversals vs 'pending' stamps)
// FUN_001718B0
void datIncrementSocialLinkCounter(s32 socialLink)
{
    DatSocialLinkBlock* block = SOCIAL_LINK_BLOCK;
    s32 valid;
    u16* counters;
    u16* counter;

    if ((s16)socialLink < 0 || (s16)socialLink >= SOCIAL_LINK_COUNT)
    {
        valid = false;
    }
    else
    {
        valid = true;
    }
    K_ASSERT(valid, 0xAE0);
    counters = block->counters;
    counter = &counters[socialLink];
    if (*counter < 0x20)
    {
        (*counter)++;
    }
    else
    {
        *counter = 0x20;
    }
}

/* Lowers a social link's days-to-reverse countdown by `amount` unless it is >= 1000 (that link never reverses): only
 * for ranks 1..9, forced to 1 when the link is the one selected by datGetSecondComuEvent, clamped at 0.
 * The morning loop calls it with 1 per day; the romance links also lose 15 when another romance link is advanced. */
// FUN_00171960
void datSubtractSocialLinkDaysToReverse(s32 socialLink, s32 amount)
{
    DatSocialLinkBlock* pointOwner;
    s16 selectedSocialLink = 0;
    s16* point;
    s8* levels;
    s32 valid;
    s32 secondValid;
    s8 socialLevel;

    pointOwner = SOCIAL_LINK_BLOCK;
    pointOwner = (DatSocialLinkBlock*)((socialLink << 1) + (u32)pointOwner);
    point = pointOwner->daysToReverse;
    if (*point >= 1000)
    {
        return;
    }
    if ((s16)socialLink < 0 || (s16)socialLink >= SOCIAL_LINK_COUNT)
    {
        valid = false;
    }
    else
    {
        valid = true;
    }
    K_ASSERT(valid, 0xB00);
    if ((s16)socialLink < 0 || (s16)socialLink >= SOCIAL_LINK_COUNT)
    {
        secondValid = false;
    }
    else
    {
        secondValid = true;
    }
    K_ASSERT(secondValid, 0x595);
    levels = SOCIAL_LINK_BLOCK->socialLinkStat;
    socialLevel = levels[(s16)socialLink];
    if (socialLevel > 0 && socialLevel != 10)
    {
        *point = *point - amount;
        if (datGetSecondComuEvent(&selectedSocialLink) != NULL && selectedSocialLink == socialLink)
        {
            *point = 1;
        }
        if (*point < 0)
        {
            *point = 0;
        }
    }
}

// FUN_00171AC0
s16 datGetSocialLinkDaysToReverse(s32 socialLink)
{
    DatSocialLinkBlock* block = SOCIAL_LINK_BLOCK;
    s32 valid;

    if ((s16)socialLink < 0 || (s16)socialLink >= SOCIAL_LINK_COUNT)
    {
        valid = false;
    }
    else
    {
        valid = true;
    }
    K_ASSERT(valid, 0xB20);
    return block->daysToReverse[socialLink];
}

/* Restores a social link's days-to-reverse countdown to its default from the comu table (60 days for the romance links,
 * 90 for the other reversible links, 1000 for the ones that never reverse). */
// FUN_00171B50
void datResetSocialLinkDaysToReverse(s32 socialLink)
{
    DatSocialLinkBlock* block;
    s32 valid;
    s32 secondValid;
    s16 defaultPoints;
    s16* defaults;

    if ((s16)socialLink < 0 || (s16)socialLink >= SOCIAL_LINK_COUNT)
    {
        valid = false;
    }
    else
    {
        valid = true;
    }
    K_ASSERT(valid, 0xB2C);
    defaults = Comu_GetDaysToReverseDefaults();
    defaultPoints = defaults[socialLink];
    block = SOCIAL_LINK_BLOCK;
    if ((s16)socialLink < 0 || (s16)socialLink >= SOCIAL_LINK_COUNT)
    {
        secondValid = false;
    }
    else
    {
        secondValid = true;
    }
    K_ASSERT(secondValid, 0xAF0);
    block->daysToReverse[socialLink] = defaultPoints;
}

/* W357 measured optimization_level 0: without nd10/object24 (MISMATCH), with nd0/object44 (MATCH); window 48; retained. */

/* Sets or clears the link's reversed flag (flag 0x900 + link): the morning loop sets it when the countdown reaches 0,
 * the soured-relationship mail and scripts set or clear it.
 * Setting (when clear): counter + 1, countdown 0, flag set; always raises flag 0x987. Clearing: flag cleared, countdown
 * back to the table default. The camp S.Link screen draws a reversed link's portrait flipped. */
// FUN_00171C40
void datSetSocialLinkReversedFlag(s32 socialLink, s32 enabled)
{
    DatSocialLinkBlock* block;
    s32 valid;
    s32 secondValid;
    u16* counters;
    u16* counter;
    s16 defaultPoints;
    s16* defaults;

    if ((s16)socialLink < 0 || (s16)socialLink >= SOCIAL_LINK_COUNT)
    {
        valid = false;
    }
    else
    {
        valid = true;
    }
    K_ASSERT(valid, 0xB3C);
    if (enabled == 1)
    {
        if (datIsFlagSet(socialLink + FLG_COMU_REVERSED_BASE) == 0)
        {
            block = SOCIAL_LINK_BLOCK;
            if ((s16)socialLink < 0 || (s16)socialLink >= SOCIAL_LINK_COUNT)
            {
                valid = false;
            }
            else
            {
                valid = true;
            }
            K_ASSERT(valid, 0xAE0);
            counters = block->counters;
            counter = &counters[socialLink];
            if (*counter < 0x20)
            {
                (*counter)++;
            }
            else
            {
                *counter = 0x20;
            }

            block = SOCIAL_LINK_BLOCK;
            if ((s16)socialLink < 0 || (s16)socialLink >= SOCIAL_LINK_COUNT)
            {
                valid = false;
            }
            else
            {
                valid = true;
            }
            K_ASSERT(valid, 0xAF0);
            block->daysToReverse[socialLink] = 0;
            datSetFlagOn(socialLink + FLG_COMU_REVERSED_BASE);
        }
        datSetFlagOn(FLG_COMU_ANY_LINK_REVERSED);
    }
    else
    {
        datClearFlag(socialLink + FLG_COMU_REVERSED_BASE);
        if ((s16)socialLink < 0 || (s16)socialLink >= SOCIAL_LINK_COUNT)
        {
            valid = false;
        }
        else
        {
            valid = true;
        }
        K_ASSERT(valid, 0xB2C);
        defaults = Comu_GetDaysToReverseDefaults();
        defaultPoints = defaults[socialLink];
        block = SOCIAL_LINK_BLOCK;
        if ((s16)socialLink < 0 || (s16)socialLink >= SOCIAL_LINK_COUNT)
        {
            secondValid = false;
        }
        else
        {
            secondValid = true;
        }
        K_ASSERT(secondValid, 0xAF0);
        block->daysToReverse[socialLink] = defaultPoints;
    }
}

// FUN_00171E90
void datSetSocialLinkCounter(s32 socialLink, u16 value)
{
    DatSocialLinkBlock* block = SOCIAL_LINK_BLOCK;
    s32 valid;

    if ((s16)socialLink < 0 || (s16)socialLink >= SOCIAL_LINK_COUNT)
    {
        valid = false;
    }
    else
    {
        valid = true;
    }
    K_ASSERT(valid, 0xB58);
    if (value > 0x20)
    {
        block->counters[socialLink] = 0x20;
    }
    else
    {
        block->counters[socialLink] = value;
    }
}

/* Sets or clears the link's flag in bank 0x920: setting adds one to the link's counter, stamps today's day into
 * dates[link] and sets the flag. */
// Provisional name: never ran, the word 'Pending' (meaning of flag bank 0x920) and that the counter it bumps is the one datIncrementSocialLinkCounter bumps
// FUN_00171F50
void datSetSocialLinkPendingFlag(s32 socialLink, s32 enabled)
{
    s32 valid;
    s32 secondValid;
    s32 thirdValid;

    if ((s16)socialLink < 0 || (s16)socialLink >= SOCIAL_LINK_COUNT)
    {
        valid = false;
    }
    else
    {
        valid = true;
    }
    K_ASSERT(valid, 0xB9B);
    if (enabled == 1)
    {
        if (datIsFlagSet(socialLink + FLG_COMU_PENDING_BASE) == 0)
        {
            DatSocialLinkBlock* block;

            if ((s16)socialLink < 0 || (s16)socialLink >= SOCIAL_LINK_COUNT)
            {
                secondValid = false;
            }
            else
            {
                secondValid = true;
            }
            K_ASSERT(secondValid, 0xB76);
            datIncrementSocialLinkCounter(socialLink);
            block = SOCIAL_LINK_BLOCK;
            if ((s16)socialLink < 0 || (s16)socialLink >= SOCIAL_LINK_COUNT)
            {
                thirdValid = false;
            }
            else
            {
                thirdValid = true;
            }
            K_ASSERT(thirdValid, 0xB8B);
            block->dates[socialLink] = gGlobalWork.calendarWork.daysSinceApr5;
            datSetFlagOn(socialLink + FLG_COMU_PENDING_BASE);
        }
    }
    else
    {
        datClearFlag(socialLink + FLG_COMU_PENDING_BASE);
    }
}

// Provisional name: What writes status[] and what its values mean (the romance status word) is unchanged
// FUN_001720C0
u16 datGetSocialLinkStatusAndDate(s32 socialLink, s32* outDate)
{
    DatSocialLinkBlock* block = SOCIAL_LINK_BLOCK;
    s32 valid;

    if ((s16)socialLink < 0 || (s16)socialLink >= SOCIAL_LINK_COUNT)
    {
        valid = false;
    }
    else
    {
        valid = true;
    }
    K_ASSERT(valid, 0xBB0);
    *outDate = block->dates[socialLink];
    return block->status[socialLink];
}

// Provisional name: that flag bank 0x940 is the game's 'broken' state (named from FLG_COMU_REQ_BREAK_LINK and one forum report), not another state
// FUN_00172160
s32 datIsSocialLinkBroken(s32 socialLink)
{
    s32 valid;

    if ((s16)socialLink < 0 || (s16)socialLink >= SOCIAL_LINK_COUNT)
    {
        valid = false;
    }
    else
    {
        valid = true;
    }
    K_ASSERT(valid, 0xBDC);
    if (datIsFlagSet(socialLink + FLG_COMU_BROKEN_BASE) == 1)
    {
        return true;
    }
    return false;
}

/* Sets or clears the link's flag in bank 0x940 (and 0x988); clearing also drops the reversed flag (0x900) and restores
 * the default days-to-reverse countdown. */
// FUN_00172200
void datSetSocialLinkBrokenFlag(s32 socialLink, s32 enabled)
{
    s32 valid;
    s32 secondValid;
    s32 thirdValid;
    s16* defaults;
    s16 defaultPoints;
    DatSocialLinkBlock* block;

    if ((s16)socialLink < 0 || (s16)socialLink >= SOCIAL_LINK_COUNT)
    {
        valid = false;
    }
    else
    {
        valid = true;
    }
    K_ASSERT(valid, 0xBEB);
    if (enabled == 1)
    {
        datSetFlagOn(socialLink + FLG_COMU_BROKEN_BASE);
        datSetFlagOn(FLG_COMU_ANY_LINK_BROKEN);
        return;
    }
    datClearFlag(socialLink + FLG_COMU_BROKEN_BASE);
    if ((s16)socialLink < 0 || (s16)socialLink >= SOCIAL_LINK_COUNT)
    {
        secondValid = false;
    }
    else
    {
        secondValid = true;
    }
    K_ASSERT(secondValid, 0xB3C);
    datClearFlag(socialLink + FLG_COMU_REVERSED_BASE);
    if ((s16)socialLink < 0 || (s16)socialLink >= SOCIAL_LINK_COUNT)
    {
        thirdValid = false;
    }
    else
    {
        thirdValid = true;
    }
    K_ASSERT(thirdValid, 0xB2C);
    defaults = Comu_GetDaysToReverseDefaults();
    defaultPoints = defaults[socialLink];
    block = SOCIAL_LINK_BLOCK;
    K_ASSERT(datIsSocialLinkIdValid((s16)socialLink) != 0, 0xAF0);
    block->daysToReverse[socialLink] = defaultPoints;
}

/* Sets or clears flag A of rank 1..10 of a social link (flag 0x400 + link * 0x20 + rank - 1). */
// FUN_001723A0
void datSetSocialLinkRankReadyFlag(s32 socialLink, s32 rank, s32 enabled)
{
    s32 resourceId = rank - 1 + (socialLink * 0x20 + FLG_COMU_RANK_READY_BASE);
    s32 valid;

    if (rank <= 0)
    {
        K_Assert(__FILE__, 0xC00);
    }
    if ((s16)socialLink < 0 || (s16)socialLink >= SOCIAL_LINK_COUNT)
    {
        valid = false;
    }
    else
    {
        valid = true;
    }
    K_ASSERT(valid, 0xC03);
    if (rank <= 0 || rank > 10)
    {
        return;
    }
    if (enabled == 1)
    {
        datSetFlagOn(resourceId);
        return;
    }
    datClearFlag(resourceId);
}

/* Sets or clears flag B of rank 1..10 of a social link (flag 0x410 + link * 0x20 + rank - 1). */
// FUN_001724A0
void datSetSocialLinkRankDoneFlag(s32 socialLink, s32 rank, s32 enabled)
{
    s32 resourceId = rank - 1 + (socialLink * 0x20 + FLG_COMU_RANK_DONE_BASE);
    s32 valid;

    if (rank <= 0)
    {
        K_Assert(__FILE__, 0xC17);
    }
    if ((s16)socialLink < 0 || (s16)socialLink >= SOCIAL_LINK_COUNT)
    {
        valid = false;
    }
    else
    {
        valid = true;
    }
    K_ASSERT(valid, 0xC19);
    if (rank <= 0 || rank > 10)
    {
        return;
    }
    if (enabled == 1)
    {
        datSetFlagOn(resourceId);
        return;
    }
    datClearFlag(resourceId);
}

// FUN_001725A0
void datApplyPendingSocialLinkRankUp(s32 socialLink)
{
    s16 shortSocialLink = socialLink;
    s8* levels = SOCIAL_LINK_BLOCK->socialLinkStat;
    s32 socialLevel = levels[shortSocialLink];
    s32 valid;

    if (shortSocialLink < 0 || shortSocialLink >= SOCIAL_LINK_COUNT)
    {
        valid = false;
    }
    else
    {
        valid = true;
    }
    K_ASSERT(valid, 0xC2E);
    if (datHasPendingSocialLinkRankUp(socialLink) == 1)
    {
        datSetSocialLinkLevel((s16)socialLink, socialLevel + 1);
    }
}

/* True when a rank of the link has flag A set and flag B clear (ranks 1..10). */
// FUN_00172660
s32 datHasPendingSocialLinkRankUp(s32 socialLink)
{
    s32 valid;
    s32 rank;
    s32 firstResourceBase;
    s32 secondResourceBase;
    s32 rankOffset;
    s32 secondResource;

    if ((s16)socialLink < 0 || (s16)socialLink >= SOCIAL_LINK_COUNT)
    {
        valid = false;
    }
    else
    {
        valid = true;
    }
    K_ASSERT(valid, 0xC3F);
    rank = 1;
    secondResourceBase = (socialLink << 5) + FLG_COMU_RANK_DONE_BASE;
    firstResourceBase = (socialLink << 5) + FLG_COMU_RANK_READY_BASE;
    while (rank <= 10)
    {
        rankOffset = rank - 1;
        secondResource = rankOffset + secondResourceBase;
        if (datIsFlagSet(rankOffset + firstResourceBase) == 1)
        {
            if (datIsFlagSet(secondResource) == 0)
            {
                return true;
            }
        }
        rank++;
    }
    return false;
}

// Provisional name: whether 'valid' means 'in use', the all-0 / all-0xff placeholder test is read from the body and the caller names the parameter a prompt
// FUN_00172750
s32 datIsComuEventRecordValid(const DatSocialEventRecord* record)
{
    if (record->kind == 0xFF && record->id == 0 && record->flagA == 0 && record->flagB == 0)
    {
        return false;
    }
    if (record->kind == 0 && record->id == 0 && record->flagA == 0 && record->flagB == 0)
    {
        return false;
    }
    return true;
}

// FUN_001727E0
void datClearComuEventBits(void)
{
    gGlobalWork.flags[0x4c] &= ~0x80;
    gGlobalWork.flags[0x4c] &= ~0x100;
    gGlobalWork.flags[0x4c] &= ~0x200;
    gGlobalWork.flags[0x4c] &= ~0x400;
    gGlobalWork.flags[0x4c] &= ~0x800;
}

// Provisional name: what flag bit 0x400 of word 0x4c stands for (comuEventExecStep tests it through datIsComuConditionFlagSet and discards the result), the parameter is the CONDITION value (0..3), not a pc id
// FUN_00172820
void datSetHeroConditionAndFlag(s32 pcId)
{
    gGlobalWork.flags[0x4c] |= 0x400;
    datSetPhysicalCondition(PC_HERO, pcId);
}

/* measured: datIsHeroConditionFlagSet nd 10 -> 0 */
#pragma optimization_level 0
// Provisional name: Whether flag 0x400 of word 0x4c means more than "a COND_ON event forced the hero condition"; its only caller discards the result
// FUN_00172860
u8 datIsHeroConditionFlagSet(void)
{
    if ((gGlobalWork.flags[0x4c] & 0x400) != 0)
    {
        return 1;
    }
    return 0;
}

#pragma optimization_level 2
#pragma optimization_level 2



















// FUN_00172890
void datClearPendingComuEvent(void)
{
    datClearFlag(FLG_COMU_EVENT_SET);
    memset(&SOCIAL_LINK_BLOCK->event_1e4, 0, 0x38);
}

/* Stores a social link event record (0x38 bytes) as the pending event: clears the old one, copies it, sets
 * FLG_COMU_EVENT_SET and the mode 0; asserts at most 4 prompts. */
// FUN_001728D0
void datSetPendingComuEvent(const ComuSasoiCandidate* values)
{
    DatSocialLinkBlock* block = SOCIAL_LINK_BLOCK;
    const u32* source;
    u32* destination;
    u32 firstValue;
    u32 secondValue;
    s32 remaining;

    datClearFlag(FLG_COMU_EVENT_SET);
    memset(&SOCIAL_LINK_BLOCK->event_1e4, 0, 0x38);
    datSetFlagOn(FLG_COMU_EVENT_SET);
    destination = (u32*)&block->event_1e4;
    remaining = 7;
    source = (const u32*)values;
    do
    {
        firstValue = source[0];
        secondValue = source[1];
        source += 2;
        remaining--;
        destination[0] = firstValue;
        destination[1] = secondValue;
        destination += 2;
    } while (remaining > 0);
    datSetPendingComuEventMode(0);
    if (block->event_1e4.promptCount <= 4)
    {
        return;
    }
    K_Assert(__FILE__, 0xC9C);
}

// Provisional name: that event_1e4 is the 'pending' event record (named from FLG_COMU_EVENT_SET and the timer sequence), the body only returns its address
// FUN_00172990
ComuSasoiCandidate* datGetPendingComuEvent(void)
{
    return &SOCIAL_LINK_BLOCK->event_1e4;
}
















// FUN_001729A0
s32 datHasPendingComuEvent(void)
{
    return datIsFlagSet(FLG_COMU_EVENT_SET) == 1;
}

/* measured: opt_propagation off keeps the pending event's address in a register for lbu 0x24($v0).
 * With propagation on the record offset folds into the load (4 edit instructions). */
#pragma push
#pragma opt_propagation off
// Provisional name: that the second prompt is the alternative place the Basho2Sasoi dialog offers (the body only returns prompts[1].placeId, which is the place id)
// FUN_001729D0
u8 datGetPendingComuEventSecondPlaceId(u32* outValue)
{
    ComuSasoiCandidate* record = &SOCIAL_LINK_BLOCK->event_1e4;
    u8 value = record->prompts[1].placeId;

    if (value != 0xFF)
    {
        *outValue = value;
        return true;
    }
    return false;
}

#pragma pop

// Provisional name: never ran, 'step' is the name of the field comuEventExecStep advances, no run read it
// FUN_00172A10
u8 datGetPendingComuEventStep(void)
{
    return SOCIAL_LINK_BLOCK->event_1e4.step;
}

// Provisional name: what 'mode' selects: only the value 0 was ever stored (by datSetPendingComuEvent), mode 1 never occurred in a run
// FUN_00172A20
void datSetPendingComuEventMode(u32 value)
{
    SOCIAL_LINK_BLOCK->event_1e4.mode = value;
}

// Provisional name: never ran, what mode 1 of the pending event means
// FUN_00172A30
s32 datIsPendingComuEventMode1(void)
{
    return SOCIAL_LINK_BLOCK->event_1e4.mode == 1;
}







// FUN_00172A50
s32 datIsRomanceSocialLink(s16 value)
{
    s16 i;
    s32 checkedValue;

    i = 0;
    checkedValue = value;
    while (i < 6)
    {
        if (checkedValue == i + 6)
        {
            return true;
        }
        i++;
    }
    return false;
}

/* Removing this loses func_00177280 (MATCH nd0 -> MISMATCH nd26) and 2 more - measured W161. */


/* Removing this loses func_00177410 (MATCH nd0 -> MISMATCH nd89) - measured W161. */


/* Removing this worsens datClearPartySavedEquipments (nd14 -> nd121) - measured W161. */
/* W389 classification: register-colouring/loop-index allocation floor; six singles and all 15 knob pairs were neutral, declaration-order trial nd19 vs baseline nd14. */



















/* Camp/data bridge functions at retail 0x001675B0-0x0016C2F0. */


/* Retail globals shared by the Camp bridge state machines. */
/* Retail accesses these flag words by absolute address. */

/* Data bridge globals initialized by datPsModelLoadTable/datParseItemTblFile. */

/* Unresolved retail helpers. Old-style declarations preserve the mixed-width
 * call ABI recovered from the stripped executable. */

/* These task archive names are addressed absolutely by retail. */

/* Target entry prototypes keep all callbacks visible before their first use. */



/* Work area for the 0x14-byte state task (the first five words overlap the
 * screen work above but carry different meanings). */

/* Work area allocated by h_campFrStatusUpdatePersonaDrawTask for the persona display child. */

/* Work area allocated by h_campFrStatusCreateFrStatusFlashDrawTask (0x1c bytes). */


/* Work area used by h_campTradeUpdateEquipmentSwapDrawTask/h_campTradeDestroyEquipmentSwapDrawTask. */

/* Work area used by h_campTradeUpdateItemDiscardDrawTask/h_campTradeDestroyItemDiscardDrawTask. */

























/* opt_loop_invariants on: baseline nd1045/2096B -> on nd1038/2096B; retained. */

#pragma opt_loop_invariants reset




/* opt_loop_invariants on: baseline nd1082/1628B -> on nd1079/1628B; opt_propagation off nd1070/1600B; stacked nd1045/1596B; retained. */

#pragma opt_propagation reset
#pragma opt_loop_invariants reset
/* Existing lifetime/propagation scope: baseline nd555/812B; single probes nd552/812B and nd552/808B; stacked probe nd551/808B; retained. */

/* opt_lifetimes on and opt_propagation off are both active for this draw helper. */

#pragma opt_propagation reset
#pragma opt_lifetimes reset
/* opt_lifetimes on: baseline nd1098/1576B -> on nd1087/1576B; propagation off nd1093/1576B; stacked nd1099/1576B; lifetimes retained. */



/* opt_lifetimes on: baseline nd1526/2180B -> on nd1518/2180B; retained. */

/* opt_propagation off: baseline nd1935/2576B -> off nd1912/2464B; retained. */


// FUN_00172AB0
void datSetLastRomanceLink(s16 socialLink)
{
    SOCIAL_LINK_BLOCK->lastRomanceValid = 1;
    SOCIAL_LINK_BLOCK->lastRomanceLink = socialLink;
    SOCIAL_LINK_BLOCK->lastRomanceDay = gGlobalWork.calendarWork.daysSinceApr5;
}

// FUN_00172AE0
void datClearSecondComuEvent(void)
{
    datClearFlag(FLG_COMU_EVENT_248_SET);
    memset(&SOCIAL_LINK_BLOCK->event_248, 0, 0x38);
}

// Provisional name: never ran, whether it removes the right calendar date (datRemoveLastSocialLinkDate only removes the LAST one)
// FUN_00172B20
void datCancelScheduledComuEvent(void)
{
    s16 value;
    if (datGetSecondComuEvent(&value) != 0)
    {
        datRemoveLastSocialLinkDate();
        datClearFlag(FLG_COMU_EVENT_248_SET);
        memset(&SOCIAL_LINK_BLOCK->event_248, 0, 0x38);
    }
}

// FUN_00172B80
void datScheduleComuEvent(s32 month, s32 day, const ComuSasoiCandidate* values, s32 flag)
{
    u32* destination = (u32*)&SOCIAL_LINK_BLOCK->event_248;
    const u32* source;
    s32 remaining;
    DatSocialLinkDate packed;
    u32 firstValue;
    u32 secondValue;

    memset(&SOCIAL_LINK_BLOCK->event_248, 0, 0x38);
    remaining = 7;
    source = (const u32*)values;
    do
    {
        firstValue = source[0];
        secondValue = source[1];
        source += 2;
        remaining--;
        destination[0] = firstValue;
        destination[1] = secondValue;
        destination += 2;
    } while (remaining > 0);
    datSetFlagOn(FLG_COMU_EVENT_248_SET);
    memset(&packed, 0, sizeof(packed));
    packed.month = month;
    packed.day = day;
    packed.linkId = values->comuId;
    /* retail reads the low byte of the first prompt directly (lbu 0x1e($s1) at 0x00172c1c); ComuSasoiCandidate has no byte member there, prompts[0].placeId is an s16 and (u8)placeId measures lh */
    packed.reserved03 = ((const u8*)values)[0x1E];
    datAddSocialLinkDate(packed);
}

// Provisional name: the word 'Second': that event_248 is the 'second' pending event (named from its two writers, not from a displayed result)
// FUN_00172C50
u8* datGetSecondComuEvent(s16* outValue)
{
    u8* data = &SOCIAL_LINK_BLOCK->event_248.comuId;

    if (datIsFlagSet(FLG_COMU_EVENT_248_SET) == 1)
    {
        *outValue = data[0];
        return data;
    }
    return NULL;
}

// Provisional name: never ran, whether meetMonth / meetDay are the 'met' date or the last contact date
// FUN_00172CC0
void datStampSocialLinkMeetDate(s32 socialLink)
{
    s32 valid;
    u32 month;
    u32 day;

    if ((s16)socialLink < 0 || (s16)socialLink >= SOCIAL_LINK_COUNT)
    {
        valid = false;
    }
    else
    {
        valid = true;
    }
    K_ASSERT(valid, 0xD3F);
    month = clndGetCurrentMonth();
    day = clndGetCurrentDay();
    SOCIAL_LINK_BLOCK->meetMonth[(s16)socialLink] = (u8)month;
    SOCIAL_LINK_BLOCK->meetDay[(s16)socialLink] = (u8)day;
}

// Provisional name: ran in a few runs without a displayed list, that meetMonth / meetDay equal to today means 'met today' is read from the body
// FUN_00172D70
s32 datCollectLinksMetToday(s32* outSocialLinks)
{
    s32 count = 0;
    u32 month = clndGetCurrentMonth();
    u32 day = clndGetCurrentDay();
    s32 socialLink = 0;
    DatGlobal* data = &gGlobalWork;

    for (; socialLink < SOCIAL_LINK_COUNT; socialLink++)
    {
        s8* record = data->heroStatus.socialLink.meetMonth + socialLink;
        if (record[0] != month)
        {
            continue;
        }
        if (data->heroStatus.socialLink.meetDay[socialLink] != day)
        {
            continue;
        }
        outSocialLinks[count] = socialLink;
        count++;
    }
    return count;
}

// Provisional name: what linkPicks stores (the day's link choices), only seen zeroing it at boot and at the first save-load
// FUN_00172e10
void datClearLinkPicks(void)
{
    memset(&SOCIAL_LINK_BLOCK->linkPicks, 0, sizeof(DatLinkPicks));
}

// Provisional name: never ran, what linkPicks holds
// FUN_00172E40
DatLinkPicks* datGetLinkPicks(void)
{
    return &SOCIAL_LINK_BLOCK->linkPicks;
}

// FUN_00172E50
void datRegisterDayEvent(s32 slot, s32 owner, s32 amount)
{
    s32 remaining = (s32)gGlobalWork.heroMoney - amount;

    K_ASSERT(remaining >= 0, 0xD87);
    if (slot >= 0x40 && slot < 0)
    {
        K_Assert(__FILE__, 0xD8A);
    }
    if (SOCIAL_LINK_BLOCK->eventFlags[slot] != 1)
    {
        SOCIAL_LINK_BLOCK->eventFlags[slot] = 1;
        SOCIAL_LINK_BLOCK->eventFlags[slot + 0x40] = 0;
        SOCIAL_LINK_BLOCK->eventProgress[slot] = owner;
        if (remaining > 9999999)
        {
            remaining = 9999999;
        }
        K_ASSERT((u32)remaining <= 9999999u, 0x68A);
        gGlobalWork.heroMoney = remaining;
    }
}

// FUN_00172F70
s32 datFindDueDayEvent(s32* outSlot)
{
    s32* records = SOCIAL_LINK_BLOCK->eventFlags;
    s32 currentDay = gGlobalWork.calendarWork.daysSinceApr5;
    s32 slot;

    for (slot = 0; slot < 0x40; slot++)
    {
        s32* recordState = &records[slot];
        if (recordState[0] == 1 && recordState[0x40] == 0)
        {
            const ComuDayEvent* record = Comu_GetDayEvent(slot);
            if (currentDay >= clndGetDaysSinceStartFromDate(record->dueMonth, record->dueDay))
            {
                *outSlot = slot;
                return true;
            }
        }
    }
    return false;
}

/* Retail forms the entry id and count addresses with base-first addu at 0x001730f4 and 0x001730fc.
 * As traced in matching-levers E.5, taking each element's address as a value gives this order;
 * direct member subscripts add the scaled index first at both sites. */
/* Hands out the rewards of a registered day event slot: marks it claimed and gives entryIds[0 .. progress + 1] of its
 * ComuDayEvent record.
 * Consumables go to the shared stock (pc id -1), equipment into free gEquipmentStock slots. */
// Provisional name: never ran, the reward grant is read from the body and the day-event resource only, no event paid out in a run
// FUN_00173040
void datClaimDayEventRewards(s32 slot)
{
    const ComuDayEvent* record;
    s16 itemId;
    s32* state;
    s32 itemIndex;
    s32 amount;
    s32 itemSlot;
    s32 found;
    s32 itemCount;
    u16 count;
    s32 normalizedCount;
    DatEquipment itemData;

    record = Comu_GetDayEvent(slot);
    K_ASSERT(SOCIAL_LINK_BLOCK->eventFlags[slot] != 0, 0xDBC);
    state = &SOCIAL_LINK_BLOCK->eventFlags[0x40];
    state += slot;
    K_ASSERT(*state != 1, 0xDBF);
    *state = 1;
    itemCount = SOCIAL_LINK_BLOCK->eventProgress[slot];
    for (itemIndex = 0; itemIndex < itemCount + 2; itemIndex++)
    {
        const s16* entryIdSlot = &record->entryIds[itemIndex];
        const u8* entryCountSlot = &record->entryValues[itemIndex];
        itemId = *entryIdSlot;
        count = *entryCountSlot;
        if (itemId >= ITEM_FIRST)
        {
            datSetItemCount(-1, itemId, count);
        }
        else
        {
            datCreateEquipmentRolled(itemId, &itemData);
            amount = 0;
            normalizedCount = count & 0xFFFF;
            while (amount < normalizedCount)
            {
                found = 0;
                itemSlot = 0;
                {
                    const DatEquipment* itemSlots = gEquipmentStock;
                    while (itemSlot < DAT_EQUIPMENT_STOCK_SIZE)
                    {
                        if (itemSlots[itemSlot].id == 0)
                        {
                            datSetEquipmentRecord(-1, (s16)itemSlot, &itemData);
                            found = 1;
                            break;
                        }
                        itemSlot++;
                    }
                }
                K_ASSERT(found != 0, 0xDE2);
                amount++;
            }
        }
    }
}

/* datPersona.c is a second source file of this unit. */
#include "../src/Main/Battle/Data/datPersona.c"
#include "Battle/btlSkillData.h"

/* g_data_2.c is a second source file of this unit. */
#include "../src/Main/g_data_2.c"

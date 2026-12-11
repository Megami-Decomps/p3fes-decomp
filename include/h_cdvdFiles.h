#ifndef H_CDVDFILES_H
#define H_CDVDFILES_H

/* Entry indices of the retail archives the first-party code opens with H_Cdvd_ArchiveGetFile(cdvd, fileIdx, &size).
 * Each archive keeps its entries in a fixed order (a 0x100-byte header holding the entry's name, then its data padded to 0x40 bytes); the names
 * below are the entry names stored in the retail archives (DATA.CVM / BTL.CVM of the disc), so each enumerator says which retail file it is.
 * One enum per archive (or per family of archives with the same layout): the same index is a different file in another archive. */

/* The entries of a sound bank archive: skill/NNN.se (BTL.CVM; all 464 hold NNN.hd, NNN.bd, NNN.sq in that order), the three chunks H_Snd_LoadBankFromMemory takes
 * (hdData, bdData, sqData): bank header, sample body and sequence. mdlCueOwnerPoll reads the model cue banks ('model/enemy/emNNN.se' in the code; no such file is in
 * DATA.CVM or BTL.CVM) the same way, in the same order. */
typedef enum HsndBankFile
{
    HSND_BANK_FILE_HD = 0, /* 'NNN.hd': the bank header (starts with the 'SCEIVers' tag) */
    HSND_BANK_FILE_BD = 1, /* 'NNN.bd': the sample (ADPCM) body */
    HSND_BANK_FILE_SQ = 2  /* 'NNN.sq': the sequence ('SCEIVers' tag) */
} HsndBankFile;

/* camp/camp_all.pak (The Journey) and camp/camp_all2.pak (The Answer): the 14 camp sprite packs. The entry index is also the slot of
 * gCampResources (h_perefect2UpdateCampSprSetupFileTask stores entry i to gCampResources[i]; h_perefect2GetCampResource / SetCampResource
 * take the same numbers). Names are the retail entry names without directory and extension; camp_all2.pak swaps entries 2 and 9 for the
 * AGS_ variants ('chara/AGS_i_cha03.spr', 'status/AGS_i_new_camp_status01.spr'). Entries 14..25 (the status tmx and the .anm files) are not packs. */
typedef enum CampResourceSlot
{
    CAMP_RES_ICON01 = 0,       /* 'all_icon/i_camp_icon01.spr' */
    CAMP_RES_HELP01 = 1,       /* 'main_all/i_new_camp_help01.spr' */
    CAMP_RES_CHARA = 2,        /* 'chara/i_cha01.spr' */
    CAMP_RES_PERSONA_GRD = 3,  /* 'chara/i_persona_grd.spr' */
    CAMP_RES_MAIN01 = 4,       /* 'main_all/i_new_camp_main01.spr' */
    CAMP_RES_MAIN02 = 5,       /* 'main_all/i_new_camp_main02.spr' */
    CAMP_RES_MAIN03 = 6,       /* 'main_all/i_new_camp_main03.spr' */
    CAMP_RES_MAIN04 = 7,       /* 'main_all/i_new_camp_main04.spr' */
    CAMP_RES_MAIN05 = 8,       /* 'main_all/i_new_camp_main05.spr' */
    CAMP_RES_STATUS01 = 9,     /* 'status/i_new_camp_status01.spr' */
    CAMP_RES_STATUS02 = 10,    /* 'status/i_new_camp_status02.spr' */
    CAMP_RES_STATUS04 = 11,    /* 'status/i_new_camp_status04.spr' */
    CAMP_RES_HELP06 = 12,      /* 'main_all/i_new_camp_help06.spr' */
    CAMP_RES_HELP07 = 13       /* 'main_all/i_new_camp_help07.spr' */
} CampResourceSlot;

/* camp/camp_status.pak (loaded by h_campUpdateSpriteSetupTask): eight of the camp_all packs; entry -> gCampResources slot:
 * 0 -> 0, 1 -> 1, 2 -> 6, 3 -> 8, 4 -> 9, 5 -> 10, 6 -> 11, 7 -> 12 (the same retail file names as the CampResourceSlot entries of those slots). */
typedef enum CampStatusPakFile
{
    CAMP_STATUS_PAK_ICON01 = 0,   /* 'all_icon/i_camp_icon01.spr' */
    CAMP_STATUS_PAK_HELP01 = 1,   /* 'main_all/i_new_camp_help01.spr' */
    CAMP_STATUS_PAK_MAIN03 = 2,   /* 'main_all/i_new_camp_main03.spr' */
    CAMP_STATUS_PAK_MAIN05 = 3,   /* 'main_all/i_new_camp_main05.spr' */
    CAMP_STATUS_PAK_STATUS01 = 4, /* 'status/i_new_camp_status01.spr' */
    CAMP_STATUS_PAK_STATUS02 = 5, /* 'status/i_new_camp_status02.spr' */
    CAMP_STATUS_PAK_STATUS04 = 6, /* 'status/i_new_camp_status04.spr' */
    CAMP_STATUS_PAK_HELP06 = 7    /* 'main_all/i_new_camp_help06.spr' */
} CampStatusPakFile;

/* The first three entries of the camp page archives camp/camp_per.pak (persona list), camp_skil.pak (skill list) and camp_item.pak (item list):
 * each page's own sprite sheet, the shared panel sprites and the page's help-bar sheet (entries 3 on are .anm files). The three tasks store
 * them to resources[0..2]. */
typedef enum CampPagePakFile
{
    CAMP_PAGE_PAK_SHEET = 0, /* 'persona/i_new_camp_per01.spr' / 'skill/i_new_camp_skill01.spr' / 'item/i_new_camp_item01.spr' */
    CAMP_PAGE_PAK_PANEL = 1, /* 'item/i_new_camp_panel.spr' (the same file in all three) */
    CAMP_PAGE_PAK_HELP = 2   /* 'main_all/i_new_camp_help04.spr' / 'help02' / 'help03' */
} CampPagePakFile;

/* facility/pss_battle.pak, pss_shuffle.pak, pss_combine.pak, pss_antique.pak and pss_book.pak (psStatusSpriteInit): entries 0..2 are the same
 * three files in all five (psStatusSpriteInit stores them to gCampResources slots 6, 8 and 10: the CampResourceSlot entries of the same names
 * '../camp/...'); entry 3 is the facility's status sheet (work->spriteA). Entry 4 is a different retail sheet per facility ('i_new_all_status_upup00.spr' for battle and shuffle,
 * 'upup01' for antique, stored as spriteB; 'i_new_camp_status03.spr' for combine and book, stored as spriteC) and has no name here: no retail name is common to the five and what the sheet
 * shows is unread (the 4s of psStatusSpriteInit stay literals; a provisional PSS_PAK_EXTRA_SHEET was proposed and is held for the owner's ruling on MEDIUM enumerators). */
typedef enum PsStatusPakFile
{
    PSS_PAK_MAIN03 = 0,      /* '../camp/main_all/i_new_camp_main03.spr' */
    PSS_PAK_MAIN05 = 1,      /* '../camp/main_all/i_new_camp_main05.spr' */
    PSS_PAK_STATUS02 = 2,    /* '../camp/status/i_new_camp_status02.spr' */
    PSS_PAK_ALL_STATUS = 3   /* '../camp/status/i_new_all_status00 / 01 / 02 / 03.spr' (battle, shuffle, combine and book, antique) */
} PsStatusPakFile;

/* battle/cutin/per_efc0_NN_00.bin (and the AGS_ variant), the Maestro per-effect-0 scene archive of H_Maestro_UpdatePerEfect0DrawTask: entries 0..2
 * are three cut-in .cpk streams (opened in a loop), then the two effect placement files. */
typedef enum MaestroSceneFile
{
    MAESTRO_SCENE_FILE_EPL_1 = 3, /* 'epl/S_EFF_01.EPL': the first effect resource (mdlEffectCreateFromResource, work->tail[0]) */
    MAESTRO_SCENE_FILE_EPL_2 = 4  /* 'epl/S_EFF_02.EPL': the second (work->tail[1]) */
} MaestroSceneFile;

/* stratum/stratum_dat (Y_StParts_UpdateStratumPartsProcTask). Entries 3..15 are the tile / bg / f_tar .tmx textures, which the task loads
 * from the loose files of the same names instead. */
typedef enum YStratumDatFile
{
    YSTRATUM_DAT_TERMINAL = 0, /* 'i_terminal01.spr' */
    YSTRATUM_DAT_FONT = 1,     /* 'i_font02a.spr' */
    YSTRATUM_DAT_BLOCK = 2     /* 'i_block01.spr' */
} YStratumDatFile;

/* lmap/lmap_dat (the local map menu): entries 0..5 are 'cursor_01..06.RMD' and 6..11 'mapsym00..05.RMD' (y_misc.c loads them as entry i - 1 and
 * i + 6), then the map sprite pack. */
typedef enum YLmapDatFile
{
    YLMAP_DAT_MAP_SPRITE = 12 /* 'i_map.spr' */
} YLmapDatFile;

#endif

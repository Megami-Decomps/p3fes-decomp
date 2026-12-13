#ifndef EVENT_MT_EVTIDS_H
#define EVENT_MT_EVTIDS_H

/* Ids, kinds and flag bits of the event player (mt_evtMain.c, mt_evtMisc.c, mt_evtCustomEvent.c, mt_evtLoadSave.c, mt_evtPMFileReader.c,
 * mt_misc.c) and its debug editor (the ids of the editor's pages are in mt_evtMenuIds.h).
 *
 * Names and evidence: the w4-evtcore / w4-evtedit enum proposals and their independent reviews (docs/notes/recovery-inventory-57.md).
 * Confidence is high unless a row says otherwise. */

/* EvtNode::kind / EvtChildNode::kind: the node kinds of an event scene. The retail label table gEvtNodeKindLabels (0x0069f1b0,
 * 51 rows of 30 bytes) is indexed by node->kind in the editor (evtMenuNodeListDrawRow prints labels.text[node->kind]), so the index is the
 * kind and each enumerator is the game's own label with the spaces replaced by underscores (the 'CTL CAM' label is CTL_CAM, 'B UP' is
 * B_UP, 'C-EVENT' is C_EVENT). The editor's mode / title strings of each kind agree with the label (w4rev-evtedit). The players
 * (evtMainUpdate*Nodes, evtMainPlayKeyedNode, evtMainPlayInstantChild) dispatch on these values. */
typedef enum EvtNodeKind {
    EVT_NODE_KIND_STAGE      = 0,
    EVT_NODE_KIND_UNIT       = 1,
    EVT_NODE_KIND_CAMERA     = 2,
    EVT_NODE_KIND_D3P        = 3,
    EVT_NODE_KIND_MESSAGE    = 4,
    EVT_NODE_KIND_ADX_SE     = 5,
    EVT_NODE_KIND_FADE       = 6,
    EVT_NODE_KIND_QUAKE      = 7,
    EVT_NODE_KIND_BLUR       = 8,
    EVT_NODE_KIND_LIGHT      = 9,
    EVT_NODE_KIND_SLIGHT     = 10,
    EVT_NODE_KIND_SFOG       = 11,
    EVT_NODE_KIND_FF         = 12,
    EVT_NODE_KIND_BLUR2      = 13,
    EVT_NODE_KIND_MBLUR      = 14,
    EVT_NODE_KIND_DBLUR      = 15,
    EVT_NODE_KIND_FILTER     = 16,
    EVT_NODE_KIND_MFILTER    = 17,
    EVT_NODE_KIND_BED        = 18,
    EVT_NODE_KIND_ADX_BGM    = 19,
    EVT_NODE_KIND_MG1        = 20,
    EVT_NODE_KIND_MG2        = 21,
    EVT_NODE_KIND_FBOKASI    = 22,
    EVT_NODE_KIND_RBLUR      = 23,
    EVT_NODE_KIND_TMX        = 24,
    EVT_NODE_KIND_RAIN       = 25,
    EVT_NODE_KIND_EPL        = 26,
    EVT_NODE_KIND_HBLUR      = 27,
    EVT_NODE_KIND_PADACT     = 28,
    EVT_NODE_KIND_MOVIE      = 29,
    EVT_NODE_KIND_TIMEI      = 30,
    EVT_NODE_KIND_RENDERTEX  = 31,
    EVT_NODE_KIND_BISTA      = 32,
    EVT_NODE_KIND_CTL_CAM    = 33,
    EVT_NODE_KIND_WAIT       = 34,
    EVT_NODE_KIND_B_UP       = 35,
    EVT_NODE_KIND_KOMA       = 36,
    EVT_NODE_KIND_P3EFF      = 37,
    EVT_NODE_KIND_JUMP       = 38,
    EVT_NODE_KIND_KEYFREE    = 39,
    EVT_NODE_KIND_RAN_JUMP   = 40,
    EVT_NODE_KIND_C_EVENT    = 41,
    EVT_NODE_KIND_COND_JUMP  = 42,
    EVT_NODE_KIND_COND_ON    = 43,
    EVT_NODE_KIND_COMULVJUMP = 44,
    EVT_NODE_KIND_CNT_JUMP   = 45,
    EVT_NODE_KIND_HOLY_JUMP  = 46,
    EVT_NODE_KIND_FIELDOBJ   = 47,
    EVT_NODE_KIND_PACK_UNIT  = 48,
    EVT_NODE_KIND_FIELDEFF   = 49,
    EVT_NODE_KIND_SPU_SE     = 50,
    EVT_NODE_KIND_COUNT      = 51
} EvtNodeKind;

/* The mode of a UNIT (kind 1) / PACK-UNIT (0x30) child: EvtChildPayload kindUnit.mode / EvtPayloadOp.operation. The retail string table
 * sUnitModeNames (mt_evtMain.c, 11 entries) is indexed by it and each evtUnitUpdate* body compares the operation with the index of its own
 * name (w4rev-evtcore checked all ten updaters and evtMainUpdateUnitNodes, which calls them). */
typedef enum EvtUnitMode {
    EVT_UNIT_MODE_DISP          = 0,   /* evtUnitUpdateDisp: shows / hides the unit resource */
    EVT_UNIT_MODE_POS_CHANGE_D  = 1,   /* evtUnitUpdatePosChangeD: move to a position, follow a Bezier path or place directly */
    EVT_UNIT_MODE_MOTION_CHANGE = 2,   /* evtUnitUpdateMotionChange: starts the per-slot animations */
    EVT_UNIT_MODE_POS_CHANGE    = 3,   /* evtUnitUpdatePosChange: children with a target resource id */
    EVT_UNIT_MODE_ROT_CHANGE    = 4,   /* evtUnitUpdateRotChange: rotation about Y over a duration */
    EVT_UNIT_MODE_ICON_DISP     = 5,   /* evtUnitUpdateIconDisp: MT_Scene_SetModelIcon of the resource */
    EVT_UNIT_MODE_KUBI          = 6,   /* evtUnitUpdateKubi: mdlLookAt blend factor and target ('KUBI' = neck) */
    EVT_UNIT_MODE_MODEL_ATTACH  = 7,   /* evtUnitUpdateModelAttach: attach / detach an event model */
    EVT_UNIT_MODE_ALPHA_CHANGE  = 8,   /* evtUnitUpdateAlphaChange: MT_Scene_BeginResFadeById */
    EVT_UNIT_MODE_SHADOW_ONOFF  = 9,   /* evtUnitUpdateShadowOnOff */
    EVT_UNIT_MODE_SCALE_CHANGE  = 10   /* evtUnitUpdateScaleChange: uniform scale over a duration */
} EvtUnitMode;

/* EvtCustomPayload::kind of the C-EVENT nodes (EVT_NODE_KIND_C_EVENT): the command evtCustomEventStart starts. gEvtCEventModeNames
 * (retail table, mt_evtMain.c) holds the editor's label of each; evtCustomEventStart's cases 0..13 create the tasks of the same names
 * ("CustomEvent HiruSasoi", "... Basho2Sasoi", ... "Perukoe") in this order (w4rev-evtcore checked case by case). */
typedef enum EvtCustomEventKind {
    EVT_CEVENT_HIRU_SASOI         = 0,   /* 'HIRU SASO' */
    EVT_CEVENT_BASHO2_SASOI       = 1,   /* 'BASHO2SAS' */
    EVT_CEVENT_PARAM_UD           = 2,   /* 'PARA UPDW': the hero's academics / charm / courage / persona stat change */
    EVT_CEVENT_HOLY_HOGO          = 3,   /* 'HOLYHOGO' */
    EVT_CEVENT_HAN_DENWA          = 4,   /* 'HANDENWA': task "HanDenwa" */
    EVT_CEVENT_UWAKI_HAKKAKU      = 5,   /* 'UWAKI HAK' */
    EVT_CEVENT_MORAU_PRESENT      = 6,   /* 'MORAU PRE': the hero receives a gift item */
    EVT_CEVENT_AGERU_PRESENT      = 7,   /* 'AGERU PRE': the destination frame is selected by the gift outcome */
    EVT_CEVENT_HIDUKE_MESSAGE     = 8,   /* 'HIDUKEMES': a date message from the calendar */
    EVT_CEVENT_CARD_EFFECT        = 9,   /* 'CARDEFF' */
    EVT_CEVENT_GAME_OVER          = 10,  /* 'GAMEOVER' */
    EVT_CEVENT_HAVE_PERU          = 11,  /* 'HAVEPERU' */
    EVT_CEVENT_LVUP_MES_HAVE_PERU = 12,  /* 'LVUPMES': task "LvupMes HavePeru" */
    EVT_CEVENT_PERUKOE            = 13   /* 'PERUKOE' */
} EvtCustomEventKind;

/* The mode byte of an ADX_BGM node (EvtChildPayload kindAdxBgm.half00): it indexes the retail editor labels PLAY FADEIN FADEOUT TRANS VOLDOWN VOLUP ALLSTOP
 * (sAdxBgmCommandNames, ELF strings) and evtMainPlayInstantChild calls the matching sound function per mode.
 * FADEIN, TRANS, VOLDOWN and VOLUP are retail editor labels only, not implemented fades, transitions or volume changes:
 * modes 1 and 3 call zero-return / no-op stubs in mt_misc.c, modes 4 and 5 break out without doing anything (mode 3's
 * editor lower bound is -1). */
typedef enum EvtAdxBgmMode {
    EVT_ADXBGM_PLAY    = 0,
    EVT_ADXBGM_FADEIN  = 1,
    EVT_ADXBGM_FADEOUT = 2,
    EVT_ADXBGM_TRANS   = 3,
    EVT_ADXBGM_VOLDOWN = 4,
    EVT_ADXBGM_VOLUP   = 5,
    EVT_ADXBGM_ALLSTOP = 6
} EvtAdxBgmMode;

/* The command byte of an ADX_SE node (kindAdxSe.byte02): the retail editor labels PLAY CH0 / STOP CH0 / PLAY CH1 / STOP CH1 (sAdxSeCommandNames);
 * evtMainPlayInstantChild plays EVE_*.ADX on sound channel 3 / 4 and stops it per command. */
typedef enum EvtAdxSeCommand {
    EVT_ADXSE_PLAY_CH0 = 0,
    EVT_ADXSE_STOP_CH0 = 1,
    EVT_ADXSE_PLAY_CH1 = 2,
    EVT_ADXSE_STOP_CH1 = 3
} EvtAdxSeCommand;

/* The mode byte of a B_UP (bust-up) node (kindBUp.mode): the retail labels LOAD FADEOUT KUCHI MEPACHI (sBUpModeNames, whose rows 4..6 repeat LOAD and add
 * START / RELEASE: not named here); the editor pages of modes 2 / 3 are titled KUCHI (mouth) and MEPACHI (blink). */
typedef enum EvtBustUpMode {
    EVT_BUP_LOAD    = 0,
    EVT_BUP_FADEOUT = 1,
    EVT_BUP_KUCHI   = 2,
    EVT_BUP_MEPACHI = 3
} EvtBustUpMode;

/* The mode of a P3EFF node (kindP3eff.mode): the retail labels CREATE / MOVE DIRECT / DELETE / ALPHA (sP3effModeNames); evtMenuChildListCommit
 * opens the DELETE and ALPHA pages for modes 2 and 3. */
typedef enum EvtP3effMode {
    EVT_P3EFF_CREATE      = 0,
    EVT_P3EFF_MOVE_DIRECT = 1,
    EVT_P3EFF_DELETE      = 2,
    EVT_P3EFF_ALPHA       = 3
} EvtP3effMode;

/* The byte of a COND_ON node (kindCondOn.byte00): the retail labels KAZE KAZEGIMI HIROU TUUJOU KOUTYOU ZEKKOUTYOU (ELF a130);
 * evtMainPlayKeyedNode maps them onto the physical conditions 5 4 3 0 1 2 (CharacterPhysicalCondition). */
typedef enum EvtCondOnMode {
    EVT_CONDON_KAZE       = 0,
    EVT_CONDON_KAZEGIMI   = 1,
    EVT_CONDON_HIROU      = 2,
    EVT_CONDON_TUUJOU     = 3,
    EVT_CONDON_KOUTYOU    = 4,
    EVT_CONDON_ZEKKOUTYOU = 5
} EvtCondOnMode;

/* The stat byte of the PARAM_UD custom event (the payload's `stat` evtCustomEventUpdateParamUdTask): 0..2 read and write the hero's academics / charm / courage
 * points, 3..7 call datPersonaAddToNaturalStatHeroPersona(heroPersona, stat - 3, amount) (the PersonaStats STRENGTH .. LUCK). */
typedef enum EvtParamUdStat {
    EVT_PARAMUD_STAT_ACADEMICS = 0,
    EVT_PARAMUD_STAT_CHARM     = 1,
    EVT_PARAMUD_STAT_COURAGE   = 2,
    EVT_PARAMUD_STAT_STRENGTH  = 3,
    EVT_PARAMUD_STAT_MAGIC     = 4,
    EVT_PARAMUD_STAT_ENDURANCE = 5,
    EVT_PARAMUD_STAT_AGILITY   = 6,
    EVT_PARAMUD_STAT_LUCK      = 7
} EvtParamUdStat;

/* Bits of the scene info's `options` byte (EvtSceneInfo; the retail project page labels, ELF 0x59de50). */
#define EVT_SCENE_OPTION_VOICE_FILE_LOAD 0x1   /* 'VOICE FILE LOAD?' */
#define EVT_SCENE_OPTION_MESSAGE_TYPE    0x2   /* 'MESSAGE TYPE' */
#define EVT_SCENE_OPTION_BATTLE_BLUR     0x4   /* 'BATTLE BLUR USE?' */
#define EVT_SCENE_OPTION_MESSAGE_WINDOW  0x8   /* the scene's message window: set when the scene carries a message section */

/* Bits of EvtEventWork::flags. Meaning read from the code that sets and clears each bit (w4-evtcore, reviewed). */
#define EVT_FLAG_STOPPED          0x1      /* medium: toggled by Start in evtEventViewerUpdatePlay, which runs the pad frame stepper while it is set; the work reset (evtWorkReset) and load state 0 set it; a blocking wait in evtMainUpdateWaitFlags */
#define EVT_FLAG_QUAKE_STARTED_THIS_FRAME     0x2      /* per evaluation, not the quake's duration: set by the QUAKE start (evtMainPlayInstantChild), masked off again every frame by evtMainEvaluateFrame (SLUS 366ae8-f0) and tested by the quake child end before StopShake; an explicit stop can clear it during that evaluation (E123_001.PM2 starts a quake at 110 that lasts 100 frames) */
#define EVT_FLAG_BLUR_ACTIVE      0x4      /* medium: set by the BLUR case of evtMainPlayKeyedNode when its offsets are not both 0, cleared otherwise and every frame */
#define EVT_FLAG_PLAY_MODE        0x8      /* set by the first update of "(ZikkiPlayMode)EventViewer" (evtEventViewerUpdateStart: flags = 8); the editor and debug paths test it clear */
#define EVT_FLAG_SUPPRESS_COMMANDS 0x10    /* low: tested by the FADE, ADX_SE, ADX_BGM and MESSAGE players; no function in the tree sets it */
#define EVT_FLAG_WAIT_MESSAGE     0x20     /* set by the WAIT node (operation 0) and by evtMainUpdateMessageNodes while a window shows; cleared when evtMessageWindowIsDone */
#define EVT_FLAG_LOAD_REQUEST     0x80     /* set by evtRequestLoad, cleared at the end of the load state */
#define EVT_FLAG_FIELD_EDIT_GO    0x100u   /* the editor choice requests field editing; cleared by the wait state */
#define EVT_FLAG_KOMA0_BUSY       0x200    /* a KOMA node's show request for slot 0 is pending, waiting for the load: set before the show is requested (SLUS 3643a0-414), cleared when mt_evtMain.c leaves state 1 (mtMiscGetKomaState(0) != 1; mt_misc.c advances the slot to 2 when loaded, 3 when started); not set for every load and not held throughout playback */
#define EVT_FLAG_KOMA1_BUSY       0x400    /* the same for slot 1 */
#define EVT_FLAG_KOMA2_BUSY       0x800    /* the same for slot 2 */
#define EVT_FLAG_BUSTUP_BUSY      0x1000   /* set by the bust-up request of mt_misc.c (mtMiscRequestBustUp), cleared when fclBankManagerIsBusy() == 0 */
#define EVT_FLAG_WAIT_FADE        0x2000   /* set by the WAIT node (operation 1) while the fade-out is not done */
#define EVT_FLAG_MOVIE_ACTIVE     0x4000   /* set when the MOVIE child starts the movie task, cleared when that task is gone */
#define EVT_FLAG_NM_MESSAGE_OPEN  0x8000   /* medium: the nm message window of the scene info (message line with options & 8); cleared when nmMesWindowCurrentOpenState() == 0 */
#define EVT_FLAG_LOAD_NPCS        0x10000  /* set by evtStartNpcLoad (starts the NPC load), cleared by the NPC load state (evtEventViewerUpdateNpcLoad) */
#define EVT_FLAG_CUSTOM_EVENT     0x20000  /* set by evtCustomEventStart, cleared when the resume task is gone */
#define EVT_FLAG_EXIT             0x40000  /* set at the end frame and by the exit combos; the main state then waits for the fade and ends the task */

/* Pool ids of evtAllocPooled / evtFreePooled / evtPoolBytesAdd: the event player's allocation accounting (gEvtAllocationPoolBytes[13]).
 * Pools 0, 4, 5 and 6 hold one block each (their byte count is stored, not added); pool 9 is the one evtFreePooled leaves out of
 * its accounting. Names: what lives in the pool (w4-evtcore; WORK, SCENE, CUSTOM_EVENT, LIGHT_BLOCK are medium). */
typedef enum EvtPool {
    EVT_POOL_WORK         = 0,    /* the 0x990-byte EvtEventWork (evtEventViewerCreateTask) */
    EVT_POOL_SCENE        = 1,    /* the 0x40-byte PM reader work, the 0x130 scene source and its 0x1fc slots block, the child template records */
    EVT_POOL_CUSTOM_EVENT = 2,    /* the work of most custom event tasks, not all: the HanDenwa work (0x8dc) is RwMalloc'ed, memset and freed directly */
    EVT_POOL_PM1          = 4,    /* the PM1 file image (evtPMFileReaderUpdateTask, also its stand-in when the file is not requested) */
    EVT_POOL_PM2          = 5,    /* the PM2 file image */
    EVT_POOL_PM3          = 6,    /* the PM3 file image */
    EVT_POOL_NODE         = 7,    /* the 0x9c-byte EvtNode */
    EVT_POOL_CHILD        = 8,    /* the 0x54-byte EvtChildNode */
    EVT_POOL_LIGHT_BLOCK  = 9,    /* the 0x30-byte light block of SLIGHT children */
    EVT_POOL_PATH         = 10,   /* the 0x130-byte path block of a child */
    EVT_POOL_EFFECT_TABLE = 11,   /* the 400-byte effect table (evtEffectTableCreate) */
    EVT_POOL_MISC         = 12,   /* resource backups, light bursts (mt_evtMisc.c) */
    EVT_POOL_COUNT        = 13
} EvtPool;

/* EvtMovieFile.format: evtSceneSourceBind and the scene node loaders select
 * EvtScenePackedRecord instead of EvtSceneRecord at format 4. */
typedef enum EvtMovieFormat {
    EVT_MOVIE_FORMAT_PACKED = 4
} EvtMovieFormat;

/* Full type-7 resource keys, not the local ids 600 and 601 passed to
 * MT_Scene_CreateResType07 by evtLoadCtlCamNode. */
typedef enum EvtCameraRes {
    EVT_CAMERA_RES_PRIMARY = 0x1e58,
    EVT_CAMERA_RES_SECONDARY = 0x1e59
} EvtCameraRes;

/* evtSetCameraMode selects the active camera from the pair above. */
typedef enum EvtCameraMode {
    EVT_CAMERA_MODE_PRIMARY = 0,
    EVT_CAMERA_MODE_SECONDARY = 1
} EvtCameraMode;

/* Section codes of the PM1 / PM2 / PM3 files (EvtMovieSection::code) that evtSceneSourceBind stores. Only the codes the binder reads are named. */
typedef enum EvtPm1Section {
    EVT_PM1_SECTION_NODE_NAMES     = 1,    /* medium: work->names (0x20-byte rows) + count1C; the loader reads source->names[nameRefs[i].index] */
    EVT_PM1_SECTION_02             = 2,    /* id name only: evtSaveWriteSectionTable sizes it 0x10 per STAGE node, for mode 1 only (the writer refuses mode 1) */
    EVT_PM1_SECTION_CUSTOM_ENTRIES = 3,    /* medium: work->entries / entryCount (MtEvtCustomEntry, 0x20 bytes: the ATTACH / PACK model data) */
    EVT_PM1_SECTION_MESSAGE        = 6,    /* work->message (BmdHeader): the event's message file */
    EVT_PM1_SECTION_FILES          = 7,    /* medium: work->files (EvtSceneFile: offset + kind); kind 4 files go to the effect table */
    EVT_PM1_SECTION_08             = 8,    /* id names only (9..12 and 23 likewise): the section table writer lists these ids as empty cases, no section is written for them */
    EVT_PM1_SECTION_09             = 9,
    EVT_PM1_SECTION_10             = 10,
    EVT_PM1_SECTION_11             = 11,
    EVT_PM1_SECTION_12             = 12,
    EVT_PM1_SECTION_NAME_REFS      = 22,   /* medium: work->nameRefs / nameCount: one TMX node per reference */
    EVT_PM1_SECTION_23             = 23,
    EVT_PM1_SECTION_CUTIN_TABLE    = 27    /* work->cutinTable; retail prints '!!!!!!!!!!! gaibu Ref Table found  =%x' when it has entries */
} EvtPm1Section;

/* The PM2 element sizes in the comments (bytes) are the ones evtSaveWriteSectionTable writes and a full scan of the retail PM2 files confirms; each *_BLOCKS
 * section holds one block per child of the matching node kind (evtSaveScene writes them in id order). */
typedef enum EvtPm2Section {
    EVT_PM2_SECTION_INFO         = 0,      /* work->times = EvtSceneInfo (frame range and the field destination) */
    EVT_PM2_SECTION_NODE_NAMES   = 1,      /* 32: the short node names (work->shortNameCount rows) */
    EVT_PM2_SECTION_RECORDS      = 4,      /* work->records (packedRecords when the header format is 4) + recordCount: the scene records the loaders scan */
    EVT_PM2_SECTION_CAMERA_KEYS  = 5,      /* 16: one row per CAMERA node */
    EVT_PM2_SECTION_SLIGHT_BLOCKS = 13,    /* 48: work->slightBlocks (EvtBlock30: the SLIGHT children's light blocks; the writer counts EVT_NODE_KIND_SLIGHT children) */
    EVT_PM2_SECTION_SFOG_BLOCKS  = 14,     /* 32: SFOG children */
    EVT_PM2_SECTION_BLUR2_BLOCKS = 15,     /* 40: BLUR2 children */
    EVT_PM2_SECTION_MBLUR_BLOCKS = 16,     /* 44: MBLUR children */
    EVT_PM2_SECTION_DBLUR_BLOCKS = 17,     /* 44: DBLUR children */
    EVT_PM2_SECTION_FILTER_BLOCKS = 18,    /* 24: FILTER children */
    EVT_PM2_SECTION_MFILTER_BLOCKS = 19,   /* 36: MFILTER children */
    EVT_PM2_SECTION_RBLUR_BLOCKS = 20,     /* 44: RBLUR children */
    EVT_PM2_SECTION_KEYS         = 21,     /* work->keys / keyCount (EvtSceneKey); retail prints 'object table set ok.' */
    EVT_PM2_SECTION_HBLUR_BLOCKS = 24,     /* 40: HBLUR children */
    EVT_PM2_SECTION_RAIN_BLOCKS  = 25,     /* 64: RAIN children */
    EVT_PM2_SECTION_BEZIER_PATHS = 26      /* medium: work->blocks / count68 (EvtBezierPath array) */
} EvtPm2Section;

typedef enum EvtPm3Section {
    EVT_PM3_SECTION_RECORDS = 4            /* medium: the only code read: work->altRecords (the ADX_SE / ADX_BGM sound records when the header format is >= 6) */
} EvtPm3Section;

/* The file kind (version digit of the 'PMD' header) the section table writer takes as its mode: evtSaveScene passes 2 for the pm2 file and 3 for the pm3 file;
 * evtSaveWriteSectionTable refuses mode 1 (PM1) with an assert. */
typedef enum EvtPmFile {
    EVT_PM_FILE_PM1 = 1,
    EVT_PM_FILE_PM2 = 2,
    EVT_PM_FILE_PM3 = 3
} EvtPmFile;

/* The script memory int slot of cut flag 0: evtGetCutFlag / evtSetCutFlag use gScrMemory->i[EVT_CUT_FLAG_FIRST_SCR_INT + index] for the
 * EVT_CUT_FLAG_COUNT cut flags (ScrMemory.i[200] is at +0x320; retail prints 'initial cutflag[%d]' in evtResetCutFlags). */
#define EVT_CUT_FLAG_FIRST_SCR_INT 200
#define EVT_CUT_FLAG_COUNT 10

/* EvtShortQuad.bank: flag offset 0 / 0x400 / 0x1000, retail debug labels E / C / S */
typedef enum EvtFlagBank
{
    EVT_FLAG_BANK_E = 0x0,
    EVT_FLAG_BANK_C = 0x1,
    EVT_FLAG_BANK_S = 0x2,
    EVT_FLAG_BANK_COUNT = 0x3
} EvtFlagBank;

/* mtMiscPlayOrStopEventAdx: the editor pairs SECH0 (HSND_CHANNEL_EVENT_ADX) with SECH1. Not a bank-independent channel role. */
enum EvtAdxSeChannel {
    EVT_ADXSE_CHANNEL_SECH1 = 4,
};

/* EvtShortQuad.source: the condition editor resets an out-of-range source to zero. */
enum EvtConditionSource {
    EVT_COND_SOURCE_GLOBAL_FLAG = 2,
    EVT_COND_SOURCE_COUNT = 3,
};

/* The Start-button skip path checks E080_001 and E080_005. */
enum EvtMajorNo {
    EVT_MAJOR_GAME_OVER = 80,
};

/* The MESSAGE child selector (kindMessage.byte05) and its editor sources, not condition sources. */
enum EvtMessageSource {
    EVT_MESSAGE_SOURCE_REF1 = 2,
    EVT_MESSAGE_SOURCE_REF2 = 3,
    EVT_MESSAGE_SOURCE_REF3 = 4,
    EVT_MESSAGE_SOURCE_REF4 = 5,
    EVT_MESSAGE_SOURCE_JOUTYUU = 6,
};

/* Only the SLIGHT overlay uses byte22 for the resource target. */
enum EvtSlightTarget {
    EVT_SLIGHT_TARGET_RESOURCE = 3,
};

/* evtLoadBustUpNodes clears stored B_UP operations at or above this limit. */
enum EvtBustUpRecordLimit {
    EVT_BUP_RECORD_MODE_LIMIT = 4,
};

/* byte04Unit in the POS_CHANGE_D branch only. */
enum EvtUnitPosMode {
    EVT_UNIT_POS_DIRECT = 2,
};

/* SLIGHT target scope shared by scene slots and the preview. */
typedef enum EvtLightScope
{
    EVT_LIGHT_SCOPE_ALL_UNITS = 2,
    EVT_LIGHT_SCOPE_RESOURCE = 3,
} EvtLightScope;

#endif

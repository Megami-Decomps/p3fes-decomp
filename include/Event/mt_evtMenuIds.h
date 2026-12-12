#ifndef EVENT_MT_EVTMENUIDS_H
#define EVENT_MT_EVTMENUIDS_H

/* Ids of the event debug editor (the "(ZikkiPlayMode)EventViewer" of mt_evtMenu.c / mt_evtMain.c): its pages, the columns of the child list,
 * the list-box value windows and the parts of the node offset strip. The node kinds are in mt_evtIds.h.
 *
 * Names and evidence: the w4-evtedit enum proposals and their independent review (docs/notes/recovery-inventory-57.md). The editor never runs in
 * a route, so every row is static evidence (retail text, tables and code). */

/* The pages of the editor: slot ids of the retail page update table 0x006a0270 (gEvtMenuPageUpdateHandlers) and the commit table 0x0069de40.
 * evtMenuPushPage(menuId, ..) pushes one, EvtEventWork::state / menuId hold the current one and EvtMenuStackEntry::menuId the saved ones.
 * Slots 18..20 and 22 are null in both tables and unnamed. Names come from the page's title string and the code that opens it. */
typedef enum EvtMenuPage {
    EVT_MENU_PAGE_NONE               = 0,  /* medium: no page: the editor is closed (menu->state = 0) */
    EVT_MENU_PAGE_PROJECT            = 1,  /* the project menu: rows "SAVE PROJ >>" .. "BATTLE BLUR" */
    EVT_MENU_PAGE_CHOICE             = 2,  /* the generic title + item list: every yes/no and mode choice */
    EVT_MENU_PAGE_NAME_KEYBOARD      = 3,  /* the keyboard page with the retail key rows "1234567890A" / "BCDEFGHIJKL" / "MNOPQRSTUVW" / "XYZ_[B][OK]" */
    EVT_MENU_PAGE_NODE_LIST          = 4,  /* the node list */
    EVT_MENU_PAGE_CHILD_LIST         = 5,  /* the child list of the selected node */
    EVT_MENU_PAGE_FRAME_VALUE        = 6,  /* the "FRAME CHANGE." page */
    EVT_MENU_PAGE_INT_VALUE          = 7,  /* the "VALUE CHANGE." integer page */
    EVT_MENU_PAGE_FLOAT_VALUE        = 8,  /* the "VALUE CHANGE." float page (slot 8 of the commit table holds the same function as slot 7) */
    EVT_MENU_PAGE_EVENT_SELECT       = 9,  /* the "[E%3d_%03d.PM1+2+3]" event number page */
    EVT_MENU_PAGE_RESOURCE_PICK      = 10,  /* the "RESID  %d" resource list */
    EVT_MENU_PAGE_SPRITE             = 11,  /* medium: the detail page of the DAT column that runs the sprite editor for TMX */
    EVT_MENU_PAGE_UNUSED_12          = 12,  /* low: pushed by evtMenuChildListCommit for the D3P-like kinds 20 / 21 but slot 12 of both tables is null: the page does nothing */
    EVT_MENU_PAGE_MESSAGE            = 13,  /* the "MESSAGE MENU" page */
    EVT_MENU_PAGE_CONDITION          = 14,  /* the "FLAG COMPARE MENU" page */
    EVT_MENU_PAGE_NODE_OFFSET        = 15,  /* the node offset strip (OFFSET, SLIGHT TYPE, PATH, IDX) */
    EVT_MENU_PAGE_MOTION_CHANGE      = 16,  /* the "MOTION CHANGE MENU" page */
    EVT_MENU_PAGE_SLIGHT_TARGET      = 17,  /* the DISABLE / ALL / UNIT ALL / resource target list of SLIGHT */
    EVT_MENU_PAGE_UNUSED_21          = 21,  /* low: pushed by evtMenuChildListCommit for field kind 20 but slot 21 of both tables is null (ids 18..22 are all null) */
    EVT_MENU_PAGE_POS_CHANGE         = 23,  /* the "POS CHANGE MENU" page */
    EVT_MENU_PAGE_CONTROL_CAMERA     = 24,  /* medium: the "CONTROL CAMERA MENU" page; no function pushes it (a dead page: the name is the title only) */
    EVT_MENU_PAGE_ROT_CHANGE         = 25,  /* the "CHANGE ROT MENU" page */
    EVT_MENU_PAGE_EDIT_WINDOW        = 26,  /* medium: the page that runs a list-box value window (kind in EvtEventWork.value16c: EvtEditWindow) */
    EVT_MENU_PAGE_DIRECT_MOVE        = 27,  /* the "DIRECT MOVE" page */
    EVT_MENU_PAGE_BEZIER_EDIT        = 28,  /* the "BEZIER EDIT" page */
    EVT_MENU_PAGE_ICON               = 29,  /* the "ICON MENU" page */
    EVT_MENU_PAGE_KOMA               = 30,  /* the "KOMA MENU" page */
    EVT_MENU_PAGE_KUBI               = 31,  /* the "KUBI MENU" page */
    EVT_MENU_PAGE_RANDOM_JUMP        = 32,  /* the "RANDOM JUNP MENU" page */
    EVT_MENU_PAGE_CUSTOM_EVENT       = 33,  /* the "CUSTOM EVENT  MENU" page */
    EVT_MENU_PAGE_COND_JUMP          = 34,  /* the "CONDITION JUMP  MENU" page */
    EVT_MENU_PAGE_ATTACH_MODEL       = 35,  /* the "ATTACH MODEL MENU" page */
    EVT_MENU_PAGE_COMULV_RANDOM_JUMP = 36,  /* the "COMU LV RANDOM JUMP" page */
    EVT_MENU_PAGE_PARAM_UPDOWN       = 37,  /* the "PARAM UPDOWN MENU" page */
    EVT_MENU_PAGE_COUNT_JUMP         = 38,  /* the "COUNT JUMP MENU" page */
    EVT_MENU_PAGE_HOLIDAY_JUMP       = 39,  /* the "KYUJITU YAKUSOKU JUMP MENU" page */
    EVT_MENU_PAGE_FUNCTION_CURVE     = 40,  /* the "FUNCTION CURVE MENU" page */
    EVT_MENU_PAGE_PRESENT_RECEIVE    = 41,  /* the "PRESENT MENU" page (C-EVENT mode MORAU PRE) */
    EVT_MENU_PAGE_FIELDOBJ_ANIM      = 42,  /* the "FIELD OBJ ANIM MENU" page */
    EVT_MENU_PAGE_PRESENT_GIVE       = 43,  /* the "PRESENT AGERU MENU" page (C-EVENT mode AGERU PRE) */
    EVT_MENU_PAGE_DEBUG              = 44,  /* the "DEBUG MENU" page opened by the project row 12 */
    EVT_MENU_PAGE_CARD_EFFECT        = 45,  /* the "CARD EFFECT MENU" page */
    EVT_MENU_PAGE_FOOTSTEP           = 46,  /* the "ASIOTO MENU" page (ASIOTO = footsteps) */
    EVT_MENU_PAGE_SPU_SE             = 47,  /* the "SPU SE MENU" page */
    EVT_MENU_PAGE_COUNT = 48
} EvtMenuPage;

/* The 30 column kinds of the child list (EvtEventWork::fieldKind, gEvtFieldKinds[node kind][column], the label rows of gEvtMenuLabelRows):
 * the index of the retail column label table 0x0069e100 that evtMenuChildListDrawTitle prints, so each enumerator is the game's own label
 * (index == kind, w4rev-evtedit). Five kinds are never selected by any row: they claim nothing beyond the label. */
typedef enum EvtFieldKind {
    EVT_FIELD_START        = 0,  /* 'START' */
    EVT_FIELD_LENG         = 1,  /* 'LENG' */
    EVT_FIELD_RANGE        = 2,  /* 'RANGE' */
    EVT_FIELD_ALPHA        = 3,  /* 'ALPHA' */
    EVT_FIELD_SCALE        = 4,  /* 'SCALE' */
    EVT_FIELD_HOKAN        = 5,  /* 'HOKAN' */
    EVT_FIELD_FOVY         = 6,  /* 'FOVY' */
    EVT_FIELD_VOLUME       = 7,  /* 'VOLUME' (never selected by a row of gEvtMenuLabelRows) */
    EVT_FIELD_NO           = 8,  /* 'NO' */
    EVT_FIELD_END          = 9,  /* 'END' */
    EVT_FIELD_LINK         = 10,  /* 'LINK' */
    EVT_FIELD_SW           = 11,  /* 'SW' */
    EVT_FIELD_MODE         = 12,  /* 'MODE' */
    EVT_FIELD_DAT          = 13,  /* 'DAT' */
    EVT_FIELD_SOFTEN_BIAS  = 14,  /* 'SOFTEN_BIAS' (never selected by a row of gEvtMenuLabelRows) */
    EVT_FIELD_FADE         = 15,  /* 'FADE' */
    EVT_FIELD_PRE          = 16,  /* 'PRE' */
    EVT_FIELD_MESSAGE      = 17,  /* 'MESSAGE' */
    EVT_FIELD_FLAG         = 18,  /* 'FLAG' */
    EVT_FIELD_PARAM        = 19,  /* 'PARAM' */
    EVT_FIELD_TMX          = 20,  /* 'TMX' */
    EVT_FIELD_INT          = 21,  /* 'INT' (never selected by a row of gEvtMenuLabelRows) */
    EVT_FIELD_CAMERA_PARAM = 22,  /* 'CAMERA PARAM' (never selected by a row of gEvtMenuLabelRows) */
    EVT_FIELD_BUSTUP_PARAM = 23,  /* 'BUSTUP PARAM' */
    EVT_FIELD_AMB          = 24,  /* 'AMB' (never selected by a row of gEvtMenuLabelRows) */
    EVT_FIELD_EFFECT       = 25,  /* 'EFFECT' */
    EVT_FIELD_POS          = 26,  /* 'POS' */
    EVT_FIELD_CAM          = 27,  /* 'CAM' */
    EVT_FIELD_UNIQ_PARAM   = 28,  /* 'UNIQ PARAM' */
    EVT_FIELD_RESID        = 29  /* 'RESID' */,
    EVT_FIELD_COUNT = 30
} EvtFieldKind;

/* The list-box value windows the edit page EVT_MENU_PAGE_EDIT_WINDOW runs (EvtEventWork::value16c while that page is current): the values
 * the opener functions store; the switches of the window preview / commit functions read them. Values 1, 5 and 18 are read there but no
 * opener sets them. */
typedef enum EvtEditWindow {
    EVT_EDIT_WINDOW_BUSTUP        = 0,   /* X, Y, BUPNO, FUKU, HYOUJOU of a B_UP child */
    EVT_EDIT_WINDOW_FIELD_NO      = 2,   /* FIELD MAJOR NO / MINOR NO / FBN NO / ENV NO */
    EVT_EDIT_WINDOW_PC_CONTROL    = 3,   /* "PC CONTROL?" */
    EVT_EDIT_WINDOW_LIGHT         = 4,   /* AMB R/G/B and DIR R/G/B/Y/X of a SLIGHT child (previewed live) */
    EVT_EDIT_WINDOW_EFFECT_CREATE = 6,   /* BANK NO, EFFECT NO, DRAW 2D? (P3EFF CREATE) */
    EVT_EDIT_WINDOW_EFFECT_MOVE   = 7,   /* BANK NO, LENGTH (P3EFF MOVE) */
    EVT_EDIT_WINDOW_MOVE_POSITION = 8,   /* medium: moves the position / aim vectors with the pad (P3EFF position, UNIT direct move) */
    EVT_EDIT_WINDOW_CAMERA_DIRECT = 9,   /* medium: runs the debug camera and stores its six floats */
    EVT_EDIT_WINDOW_UNIT_PICK     = 10,  /* "VIEW LENGTH", "SEL  UNIT": cycles the unit, stores table[index] and the length into the CTL CAM child */
    EVT_EDIT_WINDOW_USE_COUNTER   = 11,  /* "USE COUNTER NO" */
    EVT_EDIT_WINDOW_KUBI_ROT      = 12,  /* medium: turns the aim angles stored in the UNIT KUBI payload */
    EVT_EDIT_WINDOW_PADACT        = 13,  /* ZIKAN, TUYOSA, ON ZIKAN, OFF ZIKAN (PADACT payload) */
    EVT_EDIT_WINDOW_UNIT_ALPHA    = 14,  /* LENGTH, ALPHA, TOKUSHU ALPHA (UNIT ALPHA CHANGE) */
    EVT_EDIT_WINDOW_EFFECT_ALPHA  = 15,  /* BANKNO, LENGTH, ALPHA (P3EFF ALPHA) */
    EVT_EDIT_WINDOW_UNIT_SCALE    = 16,  /* LENGTH, SCALE VAL (UNIT SCALE CHANGE) */
    EVT_EDIT_WINDOW_SPU_FILE      = 17   /* "EVENT SPUFILE LOAD" */
} EvtEditWindow;

/* The parts of the node offset strip (EVT_MENU_PAGE_NODE_OFFSET): gEvtNodeOffsetParts[kind].parts and the retail labels gEvtOffsetPageLabels
 * (0x0069e6a0) 'OFFSET', 'SLIGHT TYPE', 'PATH', 'IDX'. */
typedef enum EvtOffsetPart {
    EVT_OFFSET_PART_OFFSET     = 0,   /* node->frameOffset, edited through the integer page */
    EVT_OFFSET_PART_SLIGHT_TYPE = 1,  /* the SLIGHT target (gEvtOffsetModeLabels[byte22] or a resource id); only the SLIGHT row has it */
    EVT_OFFSET_PART_PATH       = 2,   /* SOUTAI / ZETTAI (relative / absolute path apply mode); the D3P, BED and EPL rows */
    EVT_OFFSET_PART_IDX        = 3    /* the node's byte22 as a number; only PACK-UNIT has it */
} EvtOffsetPart;

/* Editor row indices are local to a page. The same selectedField value has different meanings on other pages. */
enum EvtAnimParamsRow {
    EVT_ANIM_ROW_HOKAN = 2,
    EVT_ANIM_ROW_OFFSET = 3,
    EVT_ANIM_ROW_SPEED = 4,
    EVT_ANIM_ROW_WRAP = 5, // Provisional name: Cursor wraps on a row that neither renderer nor input switch handles.
};

enum EvtCondJumpRow {
    EVT_COND_JUMP_ROW_HIROU = 2,
    EVT_COND_JUMP_ROW_TUUJOU = 3,
    EVT_COND_JUMP_ROW_KOUTYOU = 4,
    EVT_COND_JUMP_ROW_ZEKKOUTYOU = 5,
};

enum EvtConditionRow {
    EVT_CONDITION_ROW_COMPARE_VALUE = 2,
    EVT_CONDITION_ROW_GLOBAL_FLAG_TYPE = 3,
    EVT_CONDITION_ROW_HELP_VALUE = 5,
    EVT_CONDITION_ROW_HELP_SELECT = 6,
    EVT_CONDITION_ROW_HELP_ENTER = 7,
    EVT_CONDITION_ROW_HELP_CANCEL = 8,
};

enum EvtCountJumpRow {
    EVT_COUNT_JUMP_ROW_VALUE_2 = 2,
    EVT_COUNT_JUMP_ROW_VALUE_3 = 3,
    EVT_COUNT_JUMP_ROW_JUMP_1 = 4,
    EVT_COUNT_JUMP_ROW_JUMP_2 = 5,
    EVT_COUNT_JUMP_ROW_JUMP_3 = 6,
    EVT_COUNT_JUMP_ROW_JUMP_4 = 7,
};

enum EvtDirectMoveRow {
    EVT_DIRECT_MOVE_ROW_SPEED = 2,
    EVT_DIRECT_MOVE_ROW_LOOP = 3,
    EVT_DIRECT_MOVE_ROW_MUSI_STOP = 4,
    EVT_DIRECT_MOVE_ROW_AUTO_ROTATE = 5,
    EVT_DIRECT_MOVE_ROW_FOOTSTEP = 6,
    EVT_DIRECT_MOVE_ROW_EDIT_POSITION = 7,
};

enum EvtKomaRow {
    EVT_KOMA_ROW_TYPE = 2,
    EVT_KOMA_ROW_CHARACTER = 3,
    EVT_KOMA_ROW_FACE = 4,
    EVT_KOMA_ROW_COSTUME = 5,
    EVT_KOMA_ROW_SYURUI = 6,
    EVT_KOMA_ROW_REF_NO = 7,
};

enum EvtMessageRow {
    EVT_MESSAGE_ROW_LOCAL_FLAG = 2,
    EVT_MESSAGE_ROW_DISPLAY = 3,
    EVT_MESSAGE_ROW_HELP_VALUE = 5,
    EVT_MESSAGE_ROW_HELP_SELECT = 6,
    EVT_MESSAGE_ROW_HELP_ENTER = 7,
    EVT_MESSAGE_ROW_HELP_CANCEL = 8,
};

enum EvtMotionChangeRow {
    EVT_MOTION_ROW_MOTION_NO = 2,
    EVT_MOTION_ROW_LOOP = 3,
    EVT_MOTION_ROW_HOKAN = 4,
    EVT_MOTION_ROW_OFFSET = 5,
    EVT_MOTION_ROW_SPEED = 6,
    EVT_MOTION_ROW_USE_SECOND = 7,
    EVT_MOTION_ROW_SECOND_MOTION_NO = 8,
    EVT_MOTION_ROW_SECOND_LOOP = 9,
    EVT_MOTION_ROW_SECOND_HOKAN = 10,
    EVT_MOTION_ROW_SECOND_SPEED = 11,
};

enum EvtParamUpDownRow {
    EVT_PARAM_UD_ROW_VALUE_40_PERCENT = 2,
    EVT_PARAM_UD_ROW_VALUE_30_PERCENT = 3,
    EVT_PARAM_UD_ROW_VALUE_20_PERCENT = 4,
    EVT_PARAM_UD_ROW_VALUE_10_PERCENT = 5,
    EVT_PARAM_UD_ROW_RES_ID = 6,
};

enum EvtPresentGiveRow {
    EVT_PRESENT_ROW_MIDDLE_JUMP = 2,
    EVT_PRESENT_ROW_HIGH_JUMP = 3,
    EVT_PRESENT_ROW_TARGET_RES_ID = 4,
    EVT_PRESENT_ROW_JOY_MOTION = 5,
    EVT_PRESENT_ROW_NEXT_MOTION = 6,
    EVT_PRESENT_ROW_TYPE = 7,
};

enum EvtProjectRow {
    EVT_PROJECT_ROW_LOAD_NEW = 2,
    EVT_PROJECT_ROW_SET_START = 3,
    EVT_PROJECT_ROW_SET_END = 4,
    EVT_PROJECT_ROW_SET_TOTAL = 5,
    EVT_PROJECT_ROW_MOVE_ALL = 6,
    EVT_PROJECT_ROW_FIELD_NO = 7,
    EVT_PROJECT_ROW_FIELD_EDIT = 8,
    EVT_PROJECT_ROW_PC_CONTROL = 9,
    EVT_PROJECT_ROW_COUNT_INDEX = 10,
    EVT_PROJECT_ROW_DEF_TABLE = 11,
    EVT_PROJECT_ROW_DEBUG = 12,
    EVT_PROJECT_ROW_SPU_SOUND = 13,
    EVT_PROJECT_ROW_LOAD_VOICE = 14,
    EVT_PROJECT_ROW_MESSAGE_TYPE = 15,
    EVT_PROJECT_ROW_BATTLE_BLUR = 16,
};

enum EvtRandomJumpRow {
    EVT_RANDOM_JUMP_ROW_PROBABILITY_2 = 2,
    EVT_RANDOM_JUMP_ROW_PROBABILITY_3 = 3,
    EVT_RANDOM_JUMP_ROW_JUMP_FRAME_0 = 4,
    EVT_RANDOM_JUMP_ROW_JUMP_FRAME_1 = 5,
    EVT_RANDOM_JUMP_ROW_JUMP_FRAME_2 = 6,
    EVT_RANDOM_JUMP_ROW_JUMP_FRAME_3 = 7,
};

enum EvtRotChangeRow {
    EVT_ROT_ROW_LENGTH = 2,
    EVT_ROT_ROW_FOOTSTEP = 3,
};

enum EvtKubiRow {
    EVT_KUBI_ROW_EDIT_ROT = 2,
};

/* EvtEventWork.choiceCursor. */
enum EvtDeleteChoice {
    EVT_DELETE_CHOICE_ALL = 2,
};

enum EvtCustomEventRow {
    EVT_CUSTOM_ROW_EDIT_END = 2,
};

enum EvtAttachModelRow {
    EVT_ATTACH_ROW_MODEL_INDEX = 2,
    EVT_ATTACH_ROW_MAX_POS_ID = 3,
};

enum EvtCardEffectRow {
    EVT_CARD_ROW_COMU_ID = 2,
};

enum EvtFootstepRow {
    EVT_FOOTSTEP_ROW_PERIOD = 2,
    EVT_FOOTSTEP_ROW_WAIT = 3,
};

enum EvtSpuSeRow {
    EVT_SPU_SE_ROW_SET_NUMBER = 2,
    EVT_SPU_SE_ROW_SEQ_NUMBER = 3,
};

/* Style values in evtMenuDrawText. */
enum EvtTextStyle {
    EVT_TEXT_STYLE_SELECTED_ACTIVE = 4, // Provisional name: Style 6 or 14 may have non-editor uses; 4 and 5 are visibly identical in renderer.
    EVT_TEXT_STYLE_SELECTED_INACTIVE = 5, // Provisional name: Style 6 or 14 may have non-editor uses; 4 and 5 are visibly identical in renderer.
    EVT_TEXT_STYLE_SPRITE_HIGHLIGHT = 6, // Provisional name: Style 6 or 14 may have non-editor uses; 4 and 5 are visibly identical in renderer.
    EVT_TEXT_STYLE_LABEL = 14, // Provisional name: Style 6 or 14 may have non-editor uses; 4 and 5 are visibly identical in renderer.
};

#define EVT_SPRITE_FIELD_RED     2
#define EVT_SPRITE_FIELD_GREEN   3
#define EVT_SPRITE_FIELD_BLUE    4
#define EVT_SPRITE_FIELD_ALPHA   5
#define EVT_SPRITE_FIELD_BLEND   6
#define EVT_SPRITE_FIELD_SCALE_W 7
#define EVT_SPRITE_FIELD_SCALE_H 8

/* Top-left coordinates of the list boxes built by the event editor. */
#define EVT_EDIT_BUSTUP_BOX_X 16
#define EVT_EDIT_BUSTUP_BOX_Y 64
#define EVT_EDIT_LIGHT_BOX_X 200
#define EVT_EDIT_LIGHT_BOX_Y 320
#define EVT_EDIT_FIELD_BOX_X 240
#define EVT_EDIT_FIELD_BOX_Y 128
#define EVT_EDIT_MOVE_BOX_X 170
#define EVT_EDIT_MOVE_BOX_Y 300
#define EVT_EDIT_CAMERA_BOX_X 16
#define EVT_EDIT_CAMERA_BOX_Y 96
#define EVT_EDIT_CHILD_BOX_X 190
#define EVT_EDIT_CHILD_BOX_Y 256

/* Integer row IDs from the descriptor order in the matching evtMenuOpen*Window. */
#define EVT_EDIT_BUSTUP_ROW_NUMBER 2
#define EVT_EDIT_BUSTUP_ROW_OUTFIT 3
#define EVT_EDIT_BUSTUP_ROW_EXPRESSION 4
#define EVT_EDIT_LIGHT_ROW_DIR_Y 6
#define EVT_EDIT_LIGHT_ROW_DIR_X 7
#define EVT_EDIT_FIELD_NO_ROW_FBN 2
#define EVT_EDIT_FIELD_NO_ROW_ENV 3
#define EVT_EDIT_EFFECT_CREATE_ROW_DRAW_2D 2
#define EVT_EDIT_PADACT_ROW_ON_TIME 2
#define EVT_EDIT_PADACT_ROW_OFF_TIME 3
#define EVT_EDIT_UNIT_ALPHA_ROW_SPECIAL 2
#define EVT_EDIT_EFFECT_ALPHA_ROW_ALPHA 2

#define EVT_CHILD_RESULT_NODE_OFFSET (-4)
#define EVT_CHILD_RESULT_DELETE      (-2)

#endif

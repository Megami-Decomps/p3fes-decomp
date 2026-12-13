#ifndef ITFMESIDS_H
#define ITFMESIDS_H

/* Ids, phases and flag bits of the message window (itfMesManager.c, itfPanel.c, ItfMes in itfMesManager.h) and of the message variables / names the tag
 * commands insert (itfMesCmd*).
 *
 * Names and evidence: the w5-itf enum proposals and their independent review (docs/notes/recovery-inventory-61.md). Confidence is high unless a comment says
 * otherwise; the review capped a few rows by the confidence of the function they mirror. The phase fields share one word (ItfMes::flags): the frame
 * phase, the choice frame phase, the label frame phase, the row phase and the choice phase each own a mask, and the ITF_MES_NO_LABEL .. ITF_MES_AUTO_ADVANCE macros are the option bits above them. */

/* ItfMes::type: the window type the preset functions switch on (itfMesMngApplyWindowPreset sets 4..7 from the script commands; the type picks the frame kind, the box geometry and the choice frame). */
typedef enum ItfMesWindowType
{
    ITF_MES_WINDOW_DEFAULT         = 0, /* low: types 0 and 1 share the narrow box (-0x390 .. 0x1a30, itfMesBoxSetType) and frame kind 6; none of the 95 runs opens one (script messages use type 4) */
    ITF_MES_WINDOW_DEFAULT_1       = 1, /* low: the same box as type 0 */
    ITF_MES_WINDOW_WIDE            = 2, /* low: the wider box (-0x610 .. 0x1cb0); never opened */
    ITF_MES_WINDOW_CHOICE_CENTERED = 3, /* low: itfMesMngOpenChoice builds a kind-9 frame and centres the rows only for type 3; never opened */
    ITF_MES_WINDOW_DIALOG          = 4, /* the type every script message (command 0 / 1 / 2 / 3), the event message windows (evtMessageWindowOpenType0..2 all call itfMesMngChangeWindowType(handle, 4, 0)) and the battle dialog use; frame kind 10 (eight sprites), label at (0x290, 0xa48), row at (0x360, 0xb18) | RUNTIME: itfMesMngChangeWindowType(type 4) 15,451 times in ... */
    ITF_MES_WINDOW_ASSIST          = 5, /* frame kind 12 whose draw hook itfPnlDrawAssist draws through the assist manager (fclMiscDrawSlotSprite) and whose body carries the assist slot; fclMisc.c opens it with itfMesMngApplyWindowPreset(id, 5) for the message assist window (fclMiscUpdateMsgAssistTask) | RUNTIME: 512 type-5 changes in the 95 runs */
    ITF_MES_WINDOW_POPUP           = 6, /* medium: frame kind 13 (a full-width box with two corner triangles), self-closing (script command 38), positioned by the layout tags (fclMiscApplyMessageLayout), opened by fclMiscCreatePopupWindow in fclMisc | RUNTIME: 982 type-6 changes in the 95 runs; 'popup' is our word */
    ITF_MES_WINDOW_FRAMELESS       = 7 /* low: frame kind 14 whose draw hook itfPnlDrawNone is empty; no script calls command 39; never opened */
} ItfMesWindowType;

/* ItfMesFrameTask::kind, the first argument of itfPnlRegist2: the frame kind that picks the geometry setter, the colour setter and the draw hook (the retail tables
 * 0x6a1c10 / 0x6a1c50 / 0x6a1c90 and the body size table). The names describe the body shape. Nothing registers kinds 0-5 and 8 (the callers use 6, 7, 9 .. 14); kinds 0, 3, 4, 6, 8
 * and 9 draw (fmGslContDrawGouraudQuad is a real quad draw), only 1, 2, 5, 7 and 14 draw nothing (w5rev-itf). */
typedef enum ItfPnlKind
{
    ITF_PNL_STRIPS        = 0, /* itfPnlSetGeomStrips / itfPnlSetColorStrips / itfPnlDrawStrips (table entry 0); bodySize 0x60 = ItfMesFrameStrips */
    ITF_PNL_GRADIENT1     = 1, /* ItfMesFrameGradient1 (0x1c0 body): 40 vertices, 8 colours */
    ITF_PNL_GRADIENT2     = 2, /* ItfMesFrameGradient2 (0x160): 32 vertices, 6 colours */
    ITF_PNL_QUAD_EDGES    = 3, /* ItfMesFrameQuadEdges (0x60) */
    ITF_PNL_QUAD          = 4, /* ItfMesFrameQuad (0x30) */
    ITF_PNL_BAND          = 5, /* ItfMesFrameBand (0x50) */
    ITF_PNL_WINDOW        = 6, /* medium: default message window frame (types 0-3): itfPnlDrawWindowFrame */
    ITF_PNL_LABEL         = 7, /* medium: speaker label frame: itfMesUpdateLabelFrame registers it; itfMesDrawFrames never draws frame[0] */
    ITF_PNL_TEXTURED      = 8, /* medium: ItfMesFrameTextured (0x64): texture id + strips + colours; never registered */
    ITF_PNL_CHOICE_SHADE  = 9, /* medium: itfMesCreateCenteredChoiceFrame registers it behind a type-3 choice list */
    ITF_PNL_DIALOG        = 10, /* window type 4: itfPnlDrawDialog (8 sprites), reset / open / close steps */
    ITF_PNL_DIALOG_CHOICE = 11, /* itfMesCreateChoiceFrameType4: itfPnlDrawDialogChoice */
    ITF_PNL_ASSIST        = 12, /* window type 5: itfPnlDrawAssist, open / close steps */
    ITF_PNL_POPUP         = 13, /* medium: window type 6: itfPnlDrawPopup */
    ITF_PNL_NONE          = 14, /* window type 7: empty draw hook itfPnlDrawNone */
    ITF_PNL_COUNT         = 15 /* itfPnlRegist2 asserts kind < 0xf (the three retail kind tables 0x6a1c10 / 0x6a1c50 / 0x6a1c90 have 15 rows) */
} ItfPnlKind;

/* ItfMes::flags & ITF_MES_FRAME_PHASE_MASK: the main frame's phase (itfMesUpdateFrames: OPENING runs the frame's open step until it returns 1 and then sets OPEN together with row phase 3;
 * OPEN runs the idle step; CLOSING runs the close step and clears the bits; itfMesMngCloseWindow forces CLOSING; itfMesCmdWindowClose waits for CLOSED). */
#define ITF_MES_FRAME_PHASE_MASK 0x300
typedef enum ItfMesFramePhase
{
    ITF_MES_FRAME_CLOSED  = 0x000,
    ITF_MES_FRAME_OPENING = 0x100,
    ITF_MES_FRAME_OPEN    = 0x200,
    ITF_MES_FRAME_CLOSING = 0x300
} ItfMesFramePhase;

/* ItfMes::flags & ITF_MES_CHOICE_FRAME_PHASE_MASK: the frame behind a choice list (itfMesCreateCenteredChoiceFrame / Type4 set OPENING; itfMesUpdateFrames moves it to OPEN together with row phase 3; CLOSING
 * runs the close step and releases frame[2]; itfMesUpdateChoice waits for the phase to leave OPENING). */
#define ITF_MES_CHOICE_FRAME_PHASE_MASK 0xc00
typedef enum ItfMesChoiceFramePhase
{
    ITF_MES_CHOICE_FRAME_NONE    = 0x000,
    ITF_MES_CHOICE_FRAME_OPENING = 0x400,
    ITF_MES_CHOICE_FRAME_OPEN    = 0x800,
    ITF_MES_CHOICE_FRAME_CLOSING = 0xc00
} ItfMesChoiceFramePhase;

/* ItfMes::flags & ITF_MES_LABEL_PHASE_MASK: the speaker label's frame (itfMesUpdateLabelFrame sets OPENING / CLOSING; itfMesUpdateFrames raises frame[0]'s alpha by 0x20 per frame to 200 and then
 * sets OPEN, or lowers it to 0 and releases the frame). */
#define ITF_MES_LABEL_PHASE_MASK 0x3000
typedef enum ItfMesLabelFramePhase
{
    ITF_MES_LABEL_NONE    = 0x0000,
    ITF_MES_LABEL_OPENING = 0x1000,
    ITF_MES_LABEL_OPEN    = 0x2000,
    ITF_MES_LABEL_CLOSING = 0x3000
} ItfMesLabelFramePhase;

/* ItfMes::flags & ITF_MES_ROW_PHASE_MASK: the message row's phase (itfMesMngRequestMessage sets OPENING when the frame has to open first, or REVEALING; itfMesUpdateFrames moves OPENING to
 * REVEALING once the frame has opened; itfMesDraw draws the text from REVEALING on and switches to WAIT_BUTTON when frFontDrawList reports the whole text visible; itfMesUpdateRow handles WAIT_BUTTON:
 * button or auto advance). */
#define ITF_MES_ROW_PHASE_MASK 0x7
typedef enum ItfMesRowPhase
{
    ITF_MES_ROW_IDLE        = 0,
    ITF_MES_ROW_OPENING     = 2,
    ITF_MES_ROW_REVEALING   = 3,
    ITF_MES_ROW_WAIT_BUTTON = 4
} ItfMesRowPhase;

/* ItfMes::flags & ITF_MES_CHOICE_PHASE_MASK: the choice list's phase (itfMesMngOpenChoice sets REQUESTED, itfMesUpdateChoice REVEALING while the list is revealed, itfMesDraw INTERACTIVE once the list has
 * fully appeared (cursor enabled, placement.enabled = 2), itfMesUpdateChoice CONFIRMED on the answer; itfMesUpdateChoice's state 2 waits for INTERACTIVE). */
#define ITF_MES_CHOICE_PHASE_MASK 0x38
typedef enum ItfMesChoicePhase
{
    ITF_MES_CHOICE_NONE        = 0x00,
    ITF_MES_CHOICE_REQUESTED   = 0x10,
    ITF_MES_CHOICE_REVEALING   = 0x18,
    ITF_MES_CHOICE_INTERACTIVE = 0x20,
    ITF_MES_CHOICE_CONFIRMED   = 0x28
} ItfMesChoicePhase;

/* ItfMes::flags option bits (the mask for outside callers of itfMesMngSetFlagBits / itfMesMngClearFlagBits is ITF_MES_OUTSIDE_FLAG_MASK). */
#define ITF_MES_OUTSIDE_FLAG_MASK 0xffff0000
#define ITF_MES_NO_LABEL          0x00010000 /* copied from text state bit 1 (tags 0x10 / 0x31) by itfMesBuildPageText; itfMesUpdateLabelFrame closes the label frame and itfMesDraw skips the label list while it is set */
#define ITF_MES_HIDE_TEXT         0x00020000 /* medium: itfMesDraw draws neither label nor row text while it is set; set from outside (itfMesMngSetFlagBits callers), cleared by itfMesReleaseRowText */
#define ITF_MES_HIDE_CHOICE       0x00040000 /* medium: itfMesDraw skips the choice list while it is set; cleared by itfMesClearChoice */
#define ITF_MES_HIDE_FRAMES       0x00080000 /* medium: itfMesDrawFrames returns without drawing while it is set */
#define ITF_MES_NO_MARKER         0x00100000 /* itfMesUpdateRow enables the 'more' marker only when it is clear; the presets of types 5 sets it, 4 / 6 / 7 clear it; evtMessageWindowReset and nmCmdList.c clear it with 0x800000 */
#define ITF_MES_OPEN_WITH_MESSAGE 0x00200000 /* set by itfMesCmdWindowOpen, the popup command, nmCmdList.c and fclMisc (itfMesMngSetFlagBits(handle, 0x200000)); itfMesMngRequestMessage opens the frame ('open message request!!') when it is set and the frame is closed; itfMesBuildPageText uses narrow line spacing for type 4 with it; itfMesMngCloseWindow clears it */
#define ITF_MES_NO_SKIP           0x00400000 /* medium: itfMesUpdateRow does not let a button press show the whole text while it is set; itfMesBuildPageText skips itfMesFastForwardPlainRuns (instant text) when it is set; set by the type 5 / 6 / 7 presets */
#define ITF_MES_AUTO_END          0x00800000 /* medium: itfMesUpdateRow ends the message (row state -1) as soon as the page is fully shown, without waiting for a button; cleared by the type 4 / 6 / 7 presets and by evtMessageWindowReset */
#define ITF_MES_JUST_REQUESTED    0x01000000 /* medium: set by itfMesMngRequestMessage and cleared by itfMesUpdateRow on the next frame: while it is set the button that confirmed the previous message cannot show this text at once */
#define ITF_MES_NO_BUST_WAIT      0x02000000 /* medium: itfMesUpdateFrames waits for fclBankManagerIsBusy() == 0 before opening the frame unless it is set; set by the type 5 / 7 presets, cleared by 4 / 6 */
#define ITF_MES_NO_BUTTON_ADVANCE 0x04000000 /* medium: itfMesUpdateRow ignores Cross / Circle / Triangle for page advance and skip while it is set; copied from text state bit 0x80 (tag 0x46) by itfMesBuildPageText and set by the type 5 preset */
#define ITF_MES_AUTO_ADVANCE      0x08000000 /* medium: itfMesUpdateRow advances the page when frFontPollFinishedGlyphCount reports the text and its waits done; copied from text state bits 0x40 / 0x80 (tags 0x46 / 0x47) by itfMesBuildPageText */

/* ItfMesRow::state (itfMesMngGetRowState). The proposal spelled these ITF_MES_ROW_*, which collides with ItfMesRowPhase's ITF_MES_ROW_IDLE: ITF_MES_ROWSTATE_*. */
typedef enum ItfMesRowState
{
    ITF_MES_ROWSTATE_IDLE    = 0, /* the commands reset the row to 0 after each message */
    ITF_MES_ROWSTATE_SHOWING = 1, /* itfMesMngRequestMessage sets 1 */
    ITF_MES_ROWSTATE_DONE    = -1, /* itfMesUpdateRow sets -1 after the last page; evtMessageWindowUpdate waits for `itfMesMngGetRowState < 0` */
    ITF_MES_ROWSTATE_CLOSING = -2 /* the popup command sets -2 while it waits for the close */
} ItfMesRowState;

/* ItfMesSelection::state: itfMesMngOpenChoice sets 1, itfMesUpdateChoice moves 1 -> 2 -> 3 -> 4 -> -1. */
typedef enum ItfMesChoiceState
{
    ITF_MES_CHOICE_IDLE         = 0, /* no choice open */
    ITF_MES_CHOICE_OPENING      = 1, /* itfMesMngOpenChoice sets 1 */
    ITF_MES_CHOICE_WAIT_INPUT   = 2, /* itfMesUpdateChoice waits for the answer (and for ITF_MES_CHOICE_INTERACTIVE) */
    ITF_MES_CHOICE_CONFIRM_FADE = 3, /* the confirm fade (confirmCountdown 0x80 .. 0) */
    ITF_MES_CHOICE_SCROLL_BACK  = 4, /* scrolls the window back */
    ITF_MES_CHOICE_DONE         = -1 /* itfMesCmdWindowChoose returns the cursor when it sees < 0; evtMessageWindowUpdate waits for `itfMesMngGetChoiceState < 0` */
} ItfMesChoiceState;

/* The `format` argument of itfMesMngSetVariable (script command 28 SET_MSG_VAR(slot, value, format); nmMesWindowSetCurrentValue forwards it): what the message variable `slot` holds for the value. */
typedef enum ItfMesVariableFormat
{
    ITF_MES_VAR_NUMBER           = 0, /* decimal text of the value (sprintf "%d"); evtMessageWindowSetNumberArg / SetLinkLevelArg pass 0 */
    ITF_MES_VAR_ITEM_NAME        = 3, /* datGetItemName((s16)value, 2) */
    ITF_MES_VAR_DECORATED_NUMBER = 4, /* low: signed decimal glyph codes with a suffix glyph (0xa680), values above 0x3e8 become a single glyph (0xb280); built by itfMesFormatDigits */
    ITF_MES_VAR_SKILL_NAME       = 5, /* gSkillNameTable[value] */
    ITF_MES_VAR_NAME_TABLE_6     = 6, /* low: gItfMesFormat6TextTable[value] (0x20-byte names, filled at run time by code outside the unit) */
    ITF_MES_VAR_NAME_TABLE_7     = 7, /* low: gItfMesFormat7TextTable[value] */
    ITF_MES_VAR_ARCANA_NAME      = 8, /* gDatArcanaNames[value] */
    ITF_MES_VAR_BYTE_TABLE       = 9, /* low: the sign-extended byte gItfMesFormat9SignedBytes[value] stored as a text pointer (looks mistyped) */
    ITF_MES_VAR_CHARACTER_NAME   = 16, /* gDatCharNames[value] */
    ITF_MES_VAR_RAW_VALUE        = 17 /* medium: itfMesMngSetVariableValue: the 4-byte value itself (read by tags 0x1a through *slot) */
} ItfMesVariableFormat;

/* The club ids of the club-name table (0x6a25c0, 7 rows; itfMesCmdInsertClubName asserts the index < 7): the value the club check of g_data.c returns (1..6 for the two groups of three club links). */
typedef enum ItfMesClubId
{
    CLUB_GO_HOME          = 0, /* retail string table at 0x6a25c0: [0] = "Go-home" */
    CLUB_TRACK_TEAM       = 1, /* retail string table at 0x6a25c0: [1] = "Track Team" */
    CLUB_KENDO_TEAM       = 2, /* retail string table at 0x6a25c0: [2] = "Kendo Team" */
    CLUB_SWIM_TEAM        = 3, /* retail string table at 0x6a25c0: [3] = "Swim Team" */
    CLUB_PHOTOGRAPHY_CLUB = 4, /* retail string table at 0x6a25c0: [4] = "Photography Club" */
    CLUB_ART_CLUB         = 5, /* retail string table at 0x6a25c0: [5] = "Art Club" */
    CLUB_MUSIC_CLUB       = 6, /* retail string table at 0x6a25c0: [6] = "Music Club" */
    CLUB_COUNT            = 7 /* one past the last row of the table: itfMesCmdInsertClubName asserts the index < 7 */
} ItfMesClubId;

/* The byte set by message tag 0x2d (itfMesCmdSetFarewellVariant) that itfMesCmdInsertFarewell uses to pick one of the four farewell words of the table at 0x6a24d0. */
typedef enum ItfMesFarewellVariant
{
    FAREWELL_SAYONARA       = 0, /* medium: retail string table at 0x6a24d0, row 0: [0] = "Sayonara" (rows 1..7 are filled with 'Big surprise') */
    FAREWELL_MATA_NA        = 1, /* medium: retail string table at 0x6a24d0, row 0: [1] = "Mata na" (rows 1..7 are filled with 'Big surprise') */
    FAREWELL_JA_NE          = 2, /* medium: retail string table at 0x6a24d0, row 0: [2] = "Ja ne" (rows 1..7 are filled with 'Big surprise') */
    FAREWELL_HASTA_LA_VISTA = 3 /* medium: retail string table at 0x6a24d0, row 0: [3] = "Hasta la vista" (rows 1..7 are filled with 'Big surprise') */
} ItfMesFarewellVariant;

typedef enum ItfArgumentByte
{
    ITF_ARG_ZERO_HIGH_BYTE = 255
} ItfArgumentByte;

typedef enum ItfChoiceButtonIndex
{
    ITF_CHOICE_BUTTON_CROSS = 6,
    ITF_CHOICE_BUTTON_UP    = 12,
    ITF_CHOICE_BUTTON_DOWN  = 14
} ItfChoiceButtonIndex;

typedef enum ItfChoicePalette
{
    ITF_CHOICE_PALETTE_SELECTED = 6
} ItfChoicePalette;

typedef enum ItfFrameAnimPhase
{
    ITF_FRAME_ANIM_OPEN    = 2,
    ITF_FRAME_ANIM_CLOSING = 3
} ItfFrameAnimPhase;

/* MSG1 relocation prefix, tested low bit first. Each test assumes the preceding bits were set. */
typedef enum ItfRelocControl
{
    ITF_RELOC_PREFIX_EXTENDED          = 0x1,
    ITF_RELOC_PREFIX_THIRD_BIT_FOLLOWS = 0x2,
    ITF_RELOC_PREFIX_RUN               = 0x4
} ItfRelocControl;

#endif

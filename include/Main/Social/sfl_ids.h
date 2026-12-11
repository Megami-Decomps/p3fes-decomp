#ifndef MAIN_SOCIAL_SFL_IDS_H
#define MAIN_SOCIAL_SFL_IDS_H

/* Type and state words of the Shuffle Time screen (sfl_card.c, sfl_panel.c, sfl_ground.c, sfl_result.c, sfl_root.c, br_root.c).
 * Names: the w3-social enum proposals and their review (docs/notes/recovery-inventory-51.md). The card types are the retail debug
 * strings; the states and modes are named after the function that starts them. Confidence in each comment (high / medium / low). */

/* Type of a card of the result list and of a card node (SflResultEntryHeader::type, SflCardNode.header.type). High: the retail
 * debug strings sfl_root.c prints for each value ("card type persona" / "card type sarcana" / "card type white") and the three
 * constructors sflCardAddPersonaNode / sflCardAddSuitNode / sflCardAddBlankNode that store them. */
typedef enum SflCardType
{
    SFL_CARD_PERSONA = 0, /* a Persona card (the Persona id) */
    SFL_CARD_SUIT = 1,    /* a Minor Arcana card (SflSuit, rank); the retail string says "sarcana" */
    SFL_CARD_BLANK = 2,   /* the blank card: br_root treats it as the card that loses the pending rewards */
} SflCardType;

/* SflCardWork::state (sflCardUpdate's two switches). Each value is stored by one starter function; the names say what it starts. */
typedef enum SflCardState
{
    SFL_CARD_STATE_IDLE = 0,   /* bpTexPrepareNodes sets 0 */
    SFL_CARD_STATE_REVEAL = 1, /* medium: sflCardStartReturnAnim: a 12-frame half turn of the selected card */
    SFL_CARD_STATE_SKIP = 2,   /* medium: sflCardSkipShuffle */
    SFL_CARD_STATE_INTRO = 3,  /* medium: sflCardStartIntro */
    SFL_CARD_STATE_EXIT = 4,   /* low: sflCardStartExit resets the timer and sets list flag 0x800 */
    SFL_CARD_STATE_SPIN = 5,   /* medium: sflCardStartShuffleSpin: a 90-frame spin of the whole layout towards a random shuffle target */
} SflCardState;

/* SflPanelWork::mode: the starters of sfl_panel.c. */
typedef enum SflPanelMode
{
    SFL_PANEL_MODE_OPENING = 0,        /* The card-count label over the opening camera dolly. */
    SFL_PANEL_MODE_DOUBLE_UP_GLOW = 1, /* The first Double Up flash, seen with the Double Up ribbons. */
    SFL_PANEL_MODE_LAST_CHANCE_GLOW = 2, /* The flash when the retry prompt and Last Chance ribbons appear. */
    SFL_PANEL_MODE_IDLE = 3,    /* low: set on activation; the update has no case for it */
} SflPanelMode;

/* SflGroundWork::mode: assigned by the ground animation starters and read by its update/draw code. */
typedef enum SflGroundMode
{
    SFL_GROUND_MODE_NONE = 0,     /* sflGroundInit */
    SFL_GROUND_MODE_BANNERS = 1,            /* The opening "SHUFFLE TIME!!" banners. */
    SFL_GROUND_MODE_FLASH = 2,              /* The flash as the first cards fade in. */
    SFL_GROUND_MODE_DOUBLE_UP_RIBBONS = 3,  /* "DOUBLE UP!!" banner and scrolling strips on the first double. */
    SFL_GROUND_MODE_LAST_CHANCE_RIBBONS = 4, /* "LAST CHANCE!!" banner for retrying a failed doubled pick. */
    SFL_GROUND_MODE_BACKDROP = 5,  /* low: the brp_birth backdrop: grid and particles only */
} SflGroundMode;

/* Shuffle Time bank battle/shuffle/sfl_base.bin (51 rows; retail labels SFL_SHOW_AFTER_* / SFLRET_*, truncated to 24 bytes in the file) */
typedef enum SflMessage
{
    SFL_MSG_SHOW_AFTER_SARCANA = 0x0,
    SFL_MSG_SHOW_AFTER_PERSONA = 0x1,
    SFL_MSG_SHOW_AFTER_PERSONAIN = 0x2,
    SFL_MSG_SHOW_AFTER_PERSONAIG = 0x3,
    SFL_MSG_SHOW_AFTER_WHITE = 0x4,
    SFL_MSG_SHOW_LASTCHK = 0x5,
    SFL_MSG_DOUBLE = 0x6,
    SFL_MSG_DOUBLE_TUTORIAL = 0x7,
    SFL_MSG_YN = 0x8,
    SFL_MSG_GETCARDPERSONA = 0x9,
    SFL_MSG_GETCARD_ARCANA_GET_ITEM = 0xa,
    SFL_MSG_GETCARD_ARCANA_GET_ITEMS = 0xb,
    SFL_MSG_GETCARD_ARCANA_GET_MONEY = 0xc,
    SFL_MSG_GETCARD_ARCANA_WAND_STRENGTH = 0xd,
    SFL_MSG_RMPERSONA = 0xe,
    SFL_MSG_RMPERSONA2 = 0xf,
    SFL_MSG_GETPERSONA = 0x10,
    SFL_MSG_UPPARAM0 = 0x11,
    SFL_MSG_UPPARAM1 = 0x12,
    SFL_MSG_UPPARAM2 = 0x13,
    SFL_MSG_UPPARAM3 = 0x14,
    SFL_MSG_UPPARAM4 = 0x15,
    SFL_MSG_UPPARAM50 = 0x16,
    SFL_MSG_UPPARAM51 = 0x17,
    SFL_MSG_UPPARAM6_COURAGE = 0x18,
    SFL_MSG_UPPARAM7_CHARM = 0x19,
    SFL_MSG_UPPARAM8_ACADEMICS = 0x1a,
    SFL_MSG_UPPARAM61_COURAGE_LEVEL = 0x1b,
    SFL_MSG_UPPARAM71_CHARM_LEVEL = 0x1c,
    SFL_MSG_UPPARAM81_ACADEMICS_LEVEL = 0x1d,
    SFL_MSG_UPPARAM9 = 0x1e,
    SFL_MSG_CUREHP = 0x1f,
    SFL_MSG_CUREHPALL = 0x20,
    SFL_MSG_CUREMP = 0x21,
    SFL_MSG_CUREMPALL = 0x22,
    SFL_MSG_CUREBAT = 0x23,
    SFL_MSG_CUREBATALL = 0x24,
    SFL_MSG_CUREBREAK = 0x25,
    SFL_MSG_CUREBATC = 0x26,
    SFL_MSG_CUREBATCALL = 0x27,
    SFL_MSG_ADDSTAT_FINE = 0x28,
    SFL_MSG_ADDSTATALL_FINE = 0x29,
    SFL_MSG_ADDSTAT_GROOVE = 0x2a,
    SFL_MSG_ADDSTATALL_GROOVE = 0x2b,
    SFL_MSG_NOEFFECT = 0x2c,
    SFL_MSG_PERSONAOVER = 0x2d,
    SFL_MSG_PERSONRMCHK = 0x2e,
    SFL_MSG_PERSONRM = 0x2f,
    SFL_MSG_PERSONRM_YN = 0x30,
    SFL_MSG_PERSONEQUIP = 0x31,
    SFL_MSG_CURSE = 0x32
} SflMessage;

#endif

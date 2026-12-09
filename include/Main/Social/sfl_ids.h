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
    SFL_CARD_STATE_SKIP = 2,   /* medium: sflCard00258a50 */
    SFL_CARD_STATE_INTRO = 3,  /* medium: sflCard00259250 */
    SFL_CARD_STATE_EXIT = 4,   /* low: sflCard00259310 resets the timer and sets list flag 0x800 */
    SFL_CARD_STATE_SPIN = 5,   /* medium: sflCardStartShuffleSpin: a 90-frame spin of the whole layout towards a random shuffle target */
} SflCardState;

/* SflPanelWork::mode: the starters of sfl_panel.c. */
typedef enum SflPanelMode
{
    SFL_PANEL_MODE_OPENING = 0, /* medium: 50 frames, camera dolly, the label with the card count */
    SFL_PANEL_MODE_GLOW_A = 1,  /* low: 30 frames, glow quads from effect raster 0 (the draw switch uses raster 1 for it) */
    SFL_PANEL_MODE_GLOW_B = 2,  /* low: 30 frames, the same quads with raster 2: what A and B stand for is not known */
    SFL_PANEL_MODE_IDLE = 3,    /* low: set on activation; the update has no case for it */
} SflPanelMode;

/* SflGroundWork::mode: the starters of sfl_ground.c (A / B names are low, as the function names are). */
typedef enum SflGroundMode
{
    SFL_GROUND_MODE_NONE = 0,     /* sflGroundInit */
    SFL_GROUND_MODE_BANNERS = 1,  /* medium: six banners, particles and the grid */
    SFL_GROUND_MODE_FLASH = 2,    /* medium: a flash from the base raster 3 */
    SFL_GROUND_MODE_RIBBONS_A = 3, /* low */
    SFL_GROUND_MODE_RIBBONS_B = 4, /* low */
    SFL_GROUND_MODE_BACKDROP = 5,  /* low: the brp_birth backdrop: grid and particles only */
} SflGroundMode;

#endif

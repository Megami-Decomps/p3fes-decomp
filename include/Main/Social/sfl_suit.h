#ifndef MAIN_SOCIAL_SFL_SUIT_H
#define MAIN_SOCIAL_SFL_SUIT_H

/* The four suits of the Minor Arcana cards of Shuffle Time, in the order of the retail name table sSflSuitNames
 * (0x684610: "Sword", "Coin", "Wand", "Cup"). The suit is the first id of a suit card (SflResultBlankData.majorId,
 * SflCardNode.header.data.blank.majorId) and selects the card texture file ("sord", "coin", "wand", "cup"). */
typedef enum SflSuit
{
    SFL_SUIT_SWORD = 0,
    SFL_SUIT_COIN = 1,
    SFL_SUIT_WAND = 2,
    SFL_SUIT_CUP = 3,
} SflSuit;

#endif

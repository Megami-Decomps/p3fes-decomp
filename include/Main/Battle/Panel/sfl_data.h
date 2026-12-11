#ifndef MAIN_BATTLE_PANEL_SFL_DATA_H
#define MAIN_BATTLE_PANEL_SFL_DATA_H

#include "Utils.h"

/* One row per reward value: how often the card shuffle swaps two cards, takes one out and closes a span. */
typedef struct SflShuffleRates
{
    u8 swap;    // 0x00
    u8 out;     // 0x01
    u8 close;   // 0x02
    u8 pad[3];  // 0x03
} SflShuffleRates;

/* One row per reward point value: the script value the shuffle starts and ends at, and how many moves it makes. */
typedef struct SflShuffleSpeed
{
    u8 start;    // 0x00
    u8 end;      // 0x01
    u8 actions;  // 0x02
} SflShuffleSpeed;

typedef char SflShuffleRates_size_must_be_6[sizeof(SflShuffleRates) == 6 ? 1 : -1];
typedef char SflShuffleSpeed_size_must_be_3[sizeof(SflShuffleSpeed) == 3 ? 1 : -1];

/* One row of the result card rank table (sflDataGetCardRankRows), indexed by the encounter's reward rank. */
typedef struct SflCardRank
{
    u8 unused0000; // table data nothing reads: column 0 of sSflCardRankRows is 255 (137 rows), 0 (53) or 100 (6)
    u8 chanceA;     // 0x01: percent
    u8 chanceB;     // 0x02: percent, rolled when A hit
    u8 chanceC;     // 0x03: percent (doubled while flag 0x1319 is set)
    u8 chanceD;     // 0x04: percent
    u8 pad_0005;
    u16 rewardRow;  // 0x06: 1-based column of the action table (sflDataGetActionRows)
    u16 rangeRow;   // 0x08: row of the blank card range table (sflDataGetBlankRanges)
} SflCardRank;

/* Persona id window of the cards that count at one player level (sflDataGetCardRanges). */
typedef struct SflCardRange
{
    u8 min;         // 0x00
    u8 max;         // 0x01
    u16 cardId;     // 0x02
} SflCardRange;

/* Weight of one outcome of a reward row. */
typedef struct SflRewardPair
{
    u8 value;       // 0x00
    u8 weight;      // 0x01
} SflRewardPair;

/* One row per reward action (sflDataGetRewardRows): how many cards the result shows, and the weighted reward values. */
typedef struct SflRewardRow
{
    u8 minCards;               // 0x00
    u8 maxCards;               // 0x01
    SflRewardPair points[6];   // 0x02
    SflRewardPair bonus[3];    // 0x0e
} SflRewardRow;

typedef struct SflIdRange
{
    u8 min;
    u8 max;
} SflIdRange;

/* One row per blank card range (sflDataGetBlankRanges): the id range each of four card types draws from. */
typedef struct SflBlankRanges
{
    SflIdRange range[4];
} SflBlankRanges;

/* Weights of the ids of a blank card range, one row per span of two to four ids (sflDataGetSpanWeights). */
typedef s8 SflSpanWeights[4];

/* Reward action by [player situation][1-based rank column] (sflDataGetActionRows). */
typedef u8 SflActionRow[10];

/* One of the five card slots the shuffle draws from. */
typedef struct SflCardSlot
{
    s16 id;
    u16 weight;
} SflCardSlot;

typedef char SflCardRank_size_must_be_10[sizeof(SflCardRank) == 10 ? 1 : -1];
typedef char SflRewardRow_size_must_be_0x14[sizeof(SflRewardRow) == 0x14 ? 1 : -1];
typedef char SflBlankRanges_size_must_be_8[sizeof(SflBlankRanges) == 8 ? 1 : -1];

const SflCardRank* sflDataGetCardRankRows(void);
const SflCardRange* sflDataGetCardRanges(void);
const SflRewardRow* sflDataGetRewardRows(void);
const SflBlankRanges* sflDataGetBlankRanges(void);
const SflSpanWeights* sflDataGetSpanWeights(void);
const SflActionRow* sflDataGetActionRows(void);
const SflShuffleRates* sflDataGetShuffleRates(void);
const SflShuffleSpeed* sflDataGetShuffleSpeeds(void);
void sflDataNoOp(void* work);

#endif
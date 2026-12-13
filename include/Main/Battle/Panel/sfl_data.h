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
    u16 shuffleProfileColumn;  // 0x06: 1-based column of the action table (sflDataGetRewardActionRows)
    u16 rangeRow;   // 0x08: direct suit-rank row (sflDataGetSuitRankRanges)
} SflCardRank;

/* Extra Persona test (flags & 0x2000): enemy level vs rows 0..4, then index by match ordinal. See docs/modder-joins.md#shuffle-pools. */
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

/* One row per shuffle profile (sflDataGetRewardRows): bounds on the card count, six weighted command-rate choices and three weighted speed choices (SLUS 0x68d930: row 0 selects rate 1 and speeds 0/1 with weights 60/40); prize processing is separate. */
typedef struct SflShuffleProfile
{
    u8 minCards;               // 0x00
    u8 maxCards;               // 0x01
    SflRewardPair rateChoices[6];   // 0x02
    SflRewardPair speedChoices[3];    // 0x0e
} SflShuffleProfile;

typedef struct SflIdRange
{
    u8 min;
    u8 max;
} SflIdRange;

/* Suit rank ranges in column order Sword, Wand, Cup, Coin (mapped columns 0/3/1/2 of the 32 x 8 tables sSflSuitRankRangesJourney / Answer, values 1..10; the scenario selects the table, type-1 suits vs type-2 blanks). Not white cards. */
typedef struct SflSuitRankRanges
{
    SflIdRange range[4];
} SflSuitRankRanges;

/* Suit rank weights for inclusive spans 2..4; index by span - 2. */
typedef s8 SflSpanWeights[4];

/* Reward action by [player situation][1-based rank column] (sflDataGetRewardActionRows). */
typedef u8 SflActionRow[10];

/* One of the five card slots the shuffle draws from. */
typedef struct SflCardSlot
{
    s16 id;
    u16 weight;
} SflCardSlot;

typedef char SflCardRank_size_must_be_10[sizeof(SflCardRank) == 10 ? 1 : -1];
typedef char SflShuffleProfile_size_must_be_0x14[sizeof(SflShuffleProfile) == 0x14 ? 1 : -1];
typedef char SflSuitRankRanges_size_must_be_8[sizeof(SflSuitRankRanges) == 8 ? 1 : -1];

const SflCardRank* sflDataGetCardRankRows(void);
const SflCardRange* sflDataGetCardRanges(void);
const SflShuffleProfile* sflDataGetRewardRows(void);
const SflSuitRankRanges* sflDataGetSuitRankRanges(void);
const SflSpanWeights* sflDataGetSpanWeights(void);
const SflActionRow* sflDataGetRewardActionRows(void);
const SflShuffleRates* sflDataGetShuffleRates(void);
const SflShuffleSpeed* sflDataGetShuffleActionProfiles(void);
void sflDataNoOp(void* work);

#endif
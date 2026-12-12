#include "Kernel/Kwln/kwlnTask.h"
#include "Main/datAuxData.h"
#include "include_asm.h"
#include "Kosaka/k_assert.h"
#include "Main/Battle/Result/br_card.h"
#include "Main/Battle/Result/br_panel.h"
#include "Main/Battle/Result/br_res.h"
#include "Main/Social/sfl_res.h"
#include "Main/Social/sfl_script.h"
#include "Main/Social/sfl_card.h"
#include "Main/Battle/Data/datPersona.h"
#include "Main/Battle/Data/datPersonaGetByPcId.h"
#include "Main/Battle/Panel/sfl_data.h"
#include "temporary.h"
#include "Main/g_data.h"
#include "h_fade.h"
#include "rw/rwcore.h"
#include "rw/rprandom.h"
#include "nmCmdList.h"
#include "Main/Social/sfl_count.h"
#include "Main/Social/sfl_cursor.h"
#include "Main/Social/sfl_ground.h"
#include "Main/Battle/Result/sfl_root.h"
#include "Main/Social/sfl_panel.h"
#include "Main/Battle/Panel/bp_tex.h"
#include "Battle/battle.h"
#include "pcId.h"
#include "GameIds/personaIds.h"
#include "Main/Social/sfl_suit.h"
#include "g_flags.h"
#include "Main/Social/sfl_ids.h"
#include "hsndIds.h"
#include "Main/Battle/Result/br_cardIds.h"


/* Result-resource and data helpers not yet described by public headers. */
 
extern void brPanelDraw(void);
extern void brpParamDraw(void);
extern void brLvpnlDraw(void);
extern void brLvpnlShutdown(void);
extern void brpPersonaShutdown(void);
extern void brpParamShutdown(void);
extern void brLvpnlCreate(void);

extern void sflPselUpdate(void);
extern u32 sflCountIsActive(void);
extern void sflCountFadeOut(void);
extern SflCardNode *sflCardGetCurrentNode(void);
extern void nmMesWindowUpdateCurrent(s32 release);
extern u32 nmMesWindowCloseCurrent(s32 release);

extern void sflCardDraw(void);
extern void sflPselDraw(void);
extern void sflPselShutdown(void);
extern void sflScriptClearWork(void);

extern void pscModelSetAxisScale(void *work, const f32 *value);
extern void pscModelSetSpriteRotation(void *work, const f32 *value);
extern void *sflResGetBaseSpriteData(void);
extern void sflPselAddIncomingPersona(u16 personaId);
extern void sflPselOpen(void);
extern void sflResRequestBaseArchive(void);
extern void *sflResGetBaseDataFile(s32 index);
extern void datSetMoney(u32 money);
// Retail calls the window value setter here with an unsigned value (the shared prototype in nmCmdList.h takes s32 and loads it in another order).
extern u32 func_003c7c20(s32 slot, u32 value, u32 format);
extern void sdkSndStartStream(s32 bank, s32 cueSlot, s32 setNumber, s32 sequenceNumber);
static const char *const sSflSuitNames[4] = // 00684610
{
    "Sword",
    "Coin",
    "Wand",
    "Cup",
};
extern void sflResRequestTutorialArchive(void);


void *brRootUpdateShuffleRootTask(KwlnTask *task);

/* Retail 0x1f13f0-0x1f1a64: level-up propagation, hero/party EXP, and
 * newly learned-skill collection. */






















/* Level a result card can still be at: by the player's level, per scenario mode (retail 0x684700 and 0x6846e0). */
static const s16 sScenarioCardLevels[10] = { 23, 23, 24, 24, 25, 25, 26, 27, 28, 29 };
static const s16 sCardLevels[9] = { 2, 2, 2, 3, 4, 5, 5, 6, 6 };
/* Result-card picker (retail 0x1f3270-0x1f4650): Persona candidates, reserved white cards and suit ranks.
 * See docs/modder-joins.md#shuffle-pools for the separate trigger, rank rolls and extra Persona test.
 * measured: opt_loop_invariants on + opt_lifetimes on 666 -> 502 edit instructions (the persona-table base and the player level are hoisted
 * out of the scan loop, `i` takes temporaries in the call-free loops); the s32 `playerLevel` temp keeps `baseLevel`'s extension at the
 * assignment (s16 from s16 elides it); `if (a == b) {} else {}` shapes are single-case switches / `cardLevel <= level` forms; the asserts that
 * follow a printf test `> 6` / `> 4` (the `slti $at` form). `mode` is read unset when `work->variant` is not 0..2 (retail leaves $s4 as it was
 * at 0x1f368c and reads it at 0x1f36e4, where the default arm asserts line 0x5f2).
 * The spill slots are closed by the web numbering (slots are handed out in descending vreg order): `first` is declared just before `last`, `j` after `reserved`,
 * and the first loop (the 0x100 persona scan) uses `j`, so the card-selection loop's `j` is a later web than the hoisted span-row temporary. The suit-card
 * re-roll's `type = (type == 3) ? type + 1 : type;` keeps the `bne` on the `continue` jump (retail 0x1f4340 targets the `b` at 0x1f434c); the `if (type == 3) type++;`
 * form is threaded straight to the loop head (15 -> 1 -> 0 edit instructions). */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Build the Shuffle Time card list from encounter rank, levels, scenario and flags.
 * Ordinary Persona candidates come from gPersonaTable. The extra test in mode 2 uses
 * sflDataGetCardRanges; sflDataGetBlankRanges feeds suits, not reserved white cards. */
// FUN_001f3270
void sflRootBuildCardList(KwlnTask* task)
{
    BrCardWork* work;
    const SflBlankRanges* blankRanges;
    const SflSpanWeights* spanWeights;
    const SflActionRow* actionRows;
    const SflCardRange* cardRanges;
    const SflCardRank* rankTable;
    s32 nextCard;
    const SflCardRank* rank;
    const BtlEncountTable* encount;
    const SflBlankRanges* blank;
    s32 first;
    s32 last;
    const SflCardRange* range;
    s32 matches;
    SflResultEntryHeader check;
    u16 cardIds[5];
    SflResultEntryHeader entries[6];
    u32 cardFlags[5];
    SflCardSlot slots[6];
    s16 candidates[256];
    SflCardNode* node;
    u16 candidateCount;
    s16 level;
    s16 baseLevel;
    s16 threshold;
    s32 mode;
    u32 scaled;
    s16 best;
    s16 limit;
    s32 i;
    s32 cardCount;
    s32 k;
    u32 resultFlags;
    u32 roll;
    const SflRewardRow* reward;
    u32 total;
    u32 value;
    s32 slotCount;
    s32 slotLimit;
    s32 sum;
    s32 picked;
    const SflRewardRow* rewardRows;
    s32 reserved;
    s32 j;
    s32 usedCount;
    s32 type;
    s32 span;
    u32 request;
    u32 chance;
    s16 upper;
    s32 selectedCount;
    u32 noPick;
    s32 playerLevel;
    u32 majorId;
    u32 minorId;
    s32 minCards;
    s32 cardLevel;
    SflResultEntryHeader* out;
    SflCardSlot* slot;
    u16 cardId;

    work = task->workData;
    rewardRows = sflDataGetRewardRows();
    blankRanges = sflDataGetBlankRanges();
    spanWeights = sflDataGetSpanWeights();
    actionRows = sflDataGetActionRows();
    sflDataGetCardRanges();
    candidateCount = 0;
    playerLevel = (s16)(datGetLevel(PC_HERO) & 0xff);
    if (datGetScenarioMode() != 0) {
        baseLevel = playerLevel;
        if (baseLevel >= 0x19 && (u32)baseLevel < 0x23) {
            threshold = sScenarioCardLevels[baseLevel - 0x19] + 1;
        } else {
            threshold = baseLevel - 5;
        }
    } else {
        baseLevel = playerLevel;
        if (baseLevel > 0 && (u32)baseLevel < 10) {
            threshold = sCardLevels[baseLevel - 1] + 1;
        } else {
            threshold = baseLevel - 5;
        }
    }
    level = work->level;
    best = -1;
    upper = 100;
    noPick = work->flags & BR_CARD_FLAG_DOUBLE_DRAW;
    if (noPick != 0) {
        limit = 20;
    } else {
        limit = (s16)level < 50 ? 10 : 15;
    }
    for (j = 0; j < 0x100; j++) { // Maximum killed level window, hero threshold and possible above-hero replacement.
        if (!(gPersonaTable[j].flags & 0xdb)) {
            s16 cardLevel = gPersonaTable[j].baseLevel;
            if (cardLevel <= level && cardLevel >= level - limit) {
                if (baseLevel < cardLevel && cardLevel < upper) {
                    best = j;
                    upper = cardLevel;
                }
                if (cardLevel < threshold) {
                    candidates[candidateCount] = j;
                    candidateCount++;
                }
            }
        }
    }
    if (best != -1 && noPick == 0 && RpRandom() % 100 < 10) {
        if (candidateCount >= 0x100) {
            K_Assert("sfl_root.c", 0x4af);
        }
        candidates[0] = best;
        candidateCount = 1;
    }
    if (candidateCount > 0) {
        for (i = 0; i < 5; i++) {
            slots[i].id = candidates[RpRandom() % candidateCount];
            slots[i].weight = 0x14;
        }
    } else {
        for (i = 0; i < 5; i++) {
            slots[i].id = -1;
            slots[i].weight = 0;
        }
    }
    slots[5].id = -1;
    slots[5].weight = 0;
    work->unused0018 = 0;
    encount = &gEncountTbl[work->requestCode];
    rankTable = sflDataGetCardRankRows();
    cardRanges = sflDataGetCardRanges();
    resultFlags = 0;
    if (encount->rewardRank == 0) {
        K_Assert("sfl_root.c", 0x4cf);
    }
    rank = rankTable + encount->rewardRank;
    blank = blankRanges + rank->rangeRow;
    switch (work->variant) {
    case 0:
        if (work->reservedEntryCount == 0) {
            mode = 0;
        } else {
            mode = 2;
        }
        break;
    case 1:
        if (work->reservedEntryCount == 0) {
            mode = 1;
        } else {
            mode = 2;
        }
        break;
    case 2:
        mode = 2;
        break;
    }
    switch (mode) {
    case 0:
        cardFlags[0] = 0;
        cardIds[0] = 0x2e;
        selectedCount = 1;
        resultFlags |= SFL_BUILD_FIRST_PERSONA_SLOT;
        break;
    case 1:
        cardFlags[0] = 0;
        cardIds[0] = 0x2e;
        cardFlags[1] = 0;
        cardIds[1] = 0xe;
        selectedCount = 2;
        resultFlags |= (SFL_BUILD_FIRST_PERSONA_SLOT | SFL_BUILD_SECOND_PERSONA_SLOT);
        break;
    case 2:
        if (RpRandom() % 100 < rank->chanceA) {
            resultFlags |= SFL_BUILD_FIRST_PERSONA_SLOT;
        }
        if ((resultFlags & SFL_BUILD_FIRST_PERSONA_SLOT) && RpRandom() % 100 < rank->chanceB) {
            resultFlags |= SFL_BUILD_SECOND_PERSONA_SLOT;
        }
        if (datGetFlag(FLG_SHUFFLE_SKIP_CHANCE_C) == 0 && datGetFlag(FLG_REAPER_SPAWNED) == 0) {
            roll = RpRandom() % 100;
            chance = rank->chanceC;
            if (datGetFlag(FLG_DIFFICULTY_HARD) != 0) {
                scaled = 2.0f * (f32)chance;
                chance = (u16)scaled;
            }
            if (roll < (u16)chance) {
                resultFlags |= SFL_BUILD_CURSE_ENABLED;
            }
        }
        if (work->reservedEntryCount != 0) {
            if (work->flags & 0x2000) {
                slotLimit = 4;
            } else {
                slotLimit = 5;
            }
        } else {
            slotLimit = 0;
            if (resultFlags & SFL_BUILD_FIRST_PERSONA_SLOT) {
                slotLimit++;
            }
            if (resultFlags & SFL_BUILD_SECOND_PERSONA_SLOT) {
                slotLimit++;
            }
        }
        slotCount = 0;
        for (i = 0; i < 6; i++) {
            if (slots[i].id == -1) {
                break;
            }
            slotCount++;
        }
        sum = 0;
        for (i = 0; i < slotCount; i++) {
            sum += slots[i].weight;
        }
        selectedCount = 0;
        if (sum > 0) {
            for (j = 0; j < slotLimit; j++) {
                roll = RpRandom() % (u32)sum;
                value = 0;
                for (k = 0; k < slotCount; k++) {
                    slot = &slots[k];
                    value += slot->weight;
                    if (roll < value) {
                        break;
                    }
                }
                if (k >= slotCount) {
                    K_Assert("sfl_root.c", 0x59d);
                }
                check.type = 0;
                slot = &slots[k];
                cardId = slot->id;
                check.data.card.id = cardId;
                if (brRewardHasEntry(&check) == 0) {
                    if (selectedCount >= 5) {
                        K_Assert("sfl_root.c", 0x5ad);
                    }
                    cardFlags[selectedCount] = 0;
                    cardIds[selectedCount] = cardId;
                    selectedCount++;
                }
            }
        }
        if (work->flags & 0x2000) {
            matches = 0;
            for (i = 0; i < 5; i++) {
                range = &cardRanges[i];
                if (work->enemyLevel >= range->min && work->enemyLevel <= range->max) {
                    matches++;
                }
            }
            if (matches != 0) {
                roll = RpRandom() % matches;
                picked = 0;
                for (i = 0; i < 5; i++) {
                    range = &cardRanges[i];
                    if (work->enemyLevel >= range->min && work->enemyLevel <= range->max) {
                        if (roll == picked) {
                            break;
                        }
                        picked++;
                    }
                }
                if (picked >= matches) {
                    K_Assert("sfl_root.c", 0x5d8);
                }
                range = &cardRanges[picked]; // Retail uses the match ordinal, not row i. Reachability of the 0x2000 path is unverified.
                check.type = 0;
                check.data.card.id = range->cardId;
                if (brRewardHasEntry(&check) == 0) {
                    if (selectedCount >= 5) {
                        K_Assert("sfl_root.c", 0x5e3);
                    }
                    cardFlags[selectedCount] = 0;
                    cardIds[selectedCount] = range->cardId;
                    cardFlags[selectedCount] |= SFL_BUILD_PERSONA_TRANSITION_PENDING;
                    selectedCount++;
                }
            }
        }
        break;
    default:
        K_Assert("sfl_root.c", 0x5f2);
        break;
    }
    for (i = 0; i < selectedCount; i++) {
        cardLevel = gPersonaTable[cardIds[i]].baseLevel;
        if ((datGetLevel(PC_HERO) & 0xff) < cardLevel) {
            cardFlags[i] |= SFL_BUILD_PERSONA_LEVEL_LOCKED;
        }
    }
    for (i = 0; i < selectedCount; i++) {
        if (~cardFlags[i] & 1) {
            resultFlags |= SFL_BUILD_HAS_LEVEL_ELIGIBLE;
        }
    }
    if (resultFlags & SFL_BUILD_HAS_LEVEL_ELIGIBLE) {
        slotLimit = 0;
    } else if (resultFlags & SFL_BUILD_CURSE_ENABLED) {
        slotLimit = 1;
    } else if (work->reservedEntryCount != 0) {
        slotLimit = 2;
    } else {
        slotLimit = 3;
    }
    if (rank->rewardRow - 1 < 0) {
        K_Assert("sfl_root.c", 0x616);
    }
    work->rewardAction = actionRows[slotLimit][rank->rewardRow - 1];
    reward = &rewardRows[work->rewardAction];
    total = 0;
    for (i = 0; i < 6; i++) {
        total += reward->points[i].weight;
    }
    if (total == 0) {
        K_Assert("sfl_root.c", 0x627);
    }
    roll = RpRandom() % total;
    value = 0;
    for (i = 0; i < 6; i++) {
        value += reward->points[i].weight;
        if (roll < value) {
            break;
        }
    }
    if (i >= 6) {
        K_Assert("sfl_root.c", 0x631);
    }
    work->rewardValue = reward->points[i].value;
    total = 0;
    for (i = 0; i < 3; i++) {
        total += reward->bonus[i].weight;
    }
    if (total == 0) {
        K_Assert("sfl_root.c", 0x63c);
    }
    roll = RpRandom() % total;
    value = 0;
    for (i = 0; i < 3; i++) {
        value += reward->bonus[i].weight;
        if (roll < value) {
            break;
        }
    }
    if (i >= 3) {
        K_Assert("sfl_root.c", 0x646);
    }
    work->rewardPoints = reward->bonus[i].value;
    switch (mode) {
    case 0:
        cardCount = 4;
        break;
    case 1:
        cardCount = 2;
        break;
    case 2:
        minCards = reward->minCards;
        if (reward->maxCards == minCards) {
            cardCount = minCards;
        } else {
            cardCount = minCards + RpRandom() % (reward->maxCards - minCards + 1);
        }
        break;
    }
    printf("card num %d\n", cardCount);
    if (cardCount > 6) {
        K_Assert("sfl_root.c", 0x66b);
    }
    reserved = work->reservedEntryCount;
    if (cardCount - 1 < reserved) {
        reserved = cardCount - 1;
    }
    if (cardCount - reserved < selectedCount) {
        selectedCount = cardCount - reserved;
    }
    nextCard = 0;
    for (i = 0; i < cardCount; i++) {
        out = &entries[i];
        usedCount = 0;
        if (i < reserved) {
            printf("card type white\n");
            out->type = 2;
            usedCount = 1;
        } else if (nextCard < selectedCount) {
            for (j = nextCard; j < selectedCount; j++) {
                check.type = 0;
                check.data.card.id = cardIds[j];
                if (brRewardHasEntry(&check) == 0) {
                    printf("card type persona\n");
                    out->type = 0;
                    out->data.card.id = cardIds[j];
                    nextCard = j + 1;
                    usedCount = 1;
                    break;
                }
            }
        }
        if (usedCount == 0) {
            printf("card type sarcana\n");
            out->type = 1;
            type = RpRandom() & 3;
            printf("type %d\n", type);
            for (;;) {
                switch (type) {
                case 0:
                    first = blank->range[0].min;
                    last = blank->range[0].max;
                    break;
                case 1:
                    first = blank->range[3].min;
                    last = blank->range[3].max;
                    break;
                case SFL_SUIT_WAND:
                    first = blank->range[1].min;
                    last = blank->range[1].max;
                    break;
                case SFL_SUIT_CUP:
                    first = blank->range[2].min;
                    last = blank->range[2].max;
                    break;
                }
                if (first == last) {
                    request = first;
                } else {
                    span = last + 1 - first;
                    printf("num %d\n", span);
                    if (span > 4) {
                        K_Assert("sfl_root.c", 0x6c4);
                    }
                    sum = 0;
                    for (j = 0; j < span; j++) {
                        sum += spanWeights[span - 2][j];
                        printf("%d,", spanWeights[span - 2][j]);
                    }
                    printf("\n");
                    total = RpRandom() % sum;
                    printf("rnd %d\n", total);
                    value = 0;
                    for (j = 0; j < span; j++) {
                        value += spanWeights[span - 2][j];
                        if (total < value) {
                            break;
                        }
                    }
                    printf("j %d\n", j);
                    if (j >= span) {
                        K_Assert("sfl_root.c", 0x6da);
                    }
                    request = first + j;
                }
                if (type == SFL_SUIT_CUP && brRewardCupCardIsUseful(request) == 0) {
                    type = RpRandom() % 3;
                    type = (type == SFL_SUIT_CUP) ? type + 1 : type;
                    continue;
                }
                break;
            }
            out->data.blank.majorId = type;
            out->data.blank.minorId = request;
        }
    }
    for (i = 0; i < cardCount; i++) {
        out = &entries[i];
        if (out->type != 1) {
            break;
        }
    }
    if (i == cardCount) {
        majorId = entries[0].data.blank.majorId;
        minorId = entries[0].data.blank.minorId;
        for (j = 0; j < cardCount; j++) {
            out = &entries[j];
            if (out->data.blank.majorId != majorId || out->data.blank.minorId != minorId) {
                break;
            }
        }
        if (j == cardCount) {
            out = &entries[RpRandom() % cardCount];
            switch (majorId) {
            case SFL_SUIT_SWORD:
                out->data.blank.majorId = SFL_SUIT_WAND;
                break;
            case SFL_SUIT_COIN:
                out->data.blank.majorId = SFL_SUIT_SWORD;
                break;
            case SFL_SUIT_WAND:
                out->data.blank.majorId = SFL_SUIT_COIN;
                break;
            case SFL_SUIT_CUP:
                out->data.blank.majorId = SFL_SUIT_COIN;
                break;
            }
        }
    }
    for (i = 0; i < selectedCount; i++) {
        node = sflCardAddPersonaNode(cardIds[i]);
        if (cardFlags[i] & SFL_BUILD_PERSONA_LEVEL_LOCKED) {
            sflCardSetLevelLocked(node);
        } else if (cardFlags[i] & SFL_BUILD_PERSONA_TRANSITION_PENDING) {
            sflCardSetTransitionPending(&node->flags);
        }
    }
    if (work->reservedEntryCount == 0) {
        sflResRequestBaseArchive();
    }
    for (i = 0; i < cardCount; i++) {
        out = &entries[i];
        switch (out->type) {
        case 1:
            node = sflCardAddSuitNode(out->data.blank.majorId, out->data.blank.minorId);
            if (resultFlags & SFL_BUILD_CURSE_ENABLED) {
                if (~resultFlags & 8) {
                    sflCardSetCursed(node);
                    resultFlags |= SFL_BUILD_CURSE_ASSIGNED;
                } else if (RpRandom() % 100 < rank->chanceD) {
                    sflCardSetCursed(node);
                }
            }
            break;
        case 0:
            break;
        case 2:
            sflCardAddBlankNode();
            break;
        }
    }
    sflCardRequestNodeTextures();
    work->state = BR_CARD_STATE_CREATED;
}
#pragma pop

/* Store the card setup parameters of the battle in the Shuffle Time work.
 * Copy level, enemyLevel and requestCode, not killCount or flags. Choose the variant by requestCode;
 * only code 0x1d5 also checks the hero stock for Pixie. */
// Provisional name: SetupParams may suggest a full copy; only level, enemyLevel and requestCode transfer, and requestCode also selects the variant
// FUN_001f4650
void sflRootStoreSetupParams(KwlnTask *task, const BrCardSetupParams *params)
{
    BrCardWork *work;
    DatPersonaWork *persona;
    s32 count;
    s32 i;
    u32 code;

    work = task->workData;
    work->level = params->level;
    work->enemyLevel = params->enemyLevel;
    work->requestCode = params->requestCode;
    code = params->requestCode;
    switch (code) {
    case 0x1d4:
        work->variant = 0;
        break;
    case 0x1d5:
        count = datPersonaCountHeroPersonas() & 0xffff;
        for (i = 0; i < count; i++) {
            persona = datPersonaGetHeroPersona((s16)i);
            if (persona->id == PERSONA_PIXIE) break;
        }
        if (i == count) {
            work->variant = 1;
        } else {
            work->variant = 2;
        }
        break;
    default:
        work->variant = 2;
        break;
    }
}

/* Open the message window for the card the player picked: a Persona card (message 2 and a sound when sflCard002561c0,
 * else the persona name and message 3 when the hero already owns it, 1 for a new one), a Suit card (message 0 with
 * the suit's name), a Blank card (message 4 and a sound); sets flag 0x40 and state 0x11. */
// FUN_001f4750
void sflRootShowPickedCardMessage(KwlnTask *task)
{
    BrCardWork *work = task->workData;
    SflCardNode *card = sflCardGetCurrentNode();

    switch (card->header.type) {
    case SFL_CARD_PERSONA:
        if (sflCardIsLevelLocked(card) != 0) {
            nmMesWindowRequestCurrentMessage(SFL_MSG_SHOW_AFTER_PERSONAIN);
            sdkSndStartStream(HSND_BANK_BATTLE_SE, 15, HSND_BSE_GROUP_CARDS, HSND_BSE_CARD_LOCKED_OR_BLANK);
        } else {
            nmMesWindowSetCurrentString(0, datPersonaGetRow(card->header.data.card.id));
            if (sflRootHasHeroPersona(card->header.data.card.id) != 0) {
                nmMesWindowRequestCurrentMessage(SFL_MSG_SHOW_AFTER_PERSONAIG);
            } else {
                nmMesWindowRequestCurrentMessage(SFL_MSG_SHOW_AFTER_PERSONA);
            }
        }
        break;
    case SFL_CARD_SUIT:
        func_003c7c20(0, card->header.data.blank.minorId, 0);
        nmMesWindowSetCurrentString(1, sSflSuitNames[card->header.data.blank.majorId]);
        nmMesWindowRequestCurrentMessage(SFL_MSG_SHOW_AFTER_SARCANA);
        break;
    case SFL_CARD_BLANK:
        nmMesWindowRequestCurrentMessage(SFL_MSG_SHOW_AFTER_WHITE);
        sdkSndStartStream(HSND_BANK_BATTLE_SE, 15, HSND_BSE_GROUP_CARDS, HSND_BSE_CARD_LOCKED_OR_BLANK);
        break;
    }
    work->flags |= BR_CARD_FLAG_PICKED_MESSAGE;
    work->state = BR_CARD_STATE_CARD_PICKED;
}

// FUN_001f48d0
void sflRootRequestGroundArchive(KwlnTask *task)
{
    BrCardWork *work = task->workData;
    sflResRequestGroundArchive();
    work->flags |= BR_CARD_FLAG_LOADING;
}

// FUN_001f4910
u32 sflRootIsCardLoading(KwlnTask *task)
{
    return ((BrCardWork *)task->workData)->flags & BR_CARD_FLAG_LOADING;
}

// FUN_001f4930
void sflRootBeginCardFadeOut(KwlnTask *task)
{
    BrCardWork *work = task->workData;
    sflGroundStartBanners();
    work->flags |= BR_CARD_FLAG_FADING_OUT;
}

// FUN_001f4970
u32 sflRootIsCardFadeOutPending(KwlnTask *task)
{
    return ((BrCardWork *)task->workData)->flags & BR_CARD_FLAG_FADING_OUT;
}

// FUN_001f4990
u32 sflRootIsTutorialPending(void)
{
    K_ASSERT(gBrCard != NULL, 0xfe);
    if (gBrCard->requestCode != 0x1d4) {
        return 0;
    }
    return gBrCard->reservedEntryCount == 0;
}

/* measured: sflRootCreateShuffleCommand opt_lifetimes on (one web per loop of the shared counter `i`) takes it from 19 to 8 edit instructions; the second selection loop tests
 * `roll < sum + weights[pick]` before adding the weight (the double read makes the element address a value: `addiu`, `lw 0(...)`, as retail), 8 -> 0. */
#pragma push
#pragma opt_lifetimes on
/* Create the shuffle command (the card shuffle sequence) of Shuffle Time.
 * Reads the shuffle rates and speeds (sflDataGetShuffleRates/Speeds), the hero persona's level and stats and builds the
 * shuffle command buffer with sflScriptConfigureCommandBuffer. */
// FUN_001f4a00
void sflRootCreateShuffleCommand(void)
{
    BrCardWork* work;
    const SflShuffleRates* rates;
    const SflShuffleSpeed* speed;
    DatPersonaWork* persona;
    u32 enabled[4];
    u32 weights[4];
    s32 openLengths[8];
    s32 count;
    s32 i;
    s32 start;
    s32 end;
    u32 jitterRange = 1;
    u32 total;
    u32 roll;
    u32 sum;
    u32 first;
    s32 stackCount;
    s32 lastWasMove;
    s32 pick;
    u32 second;
    u32 last;
    s32 length;
    f32 swapCost = 1.0f;
    f32 closeCost = 1.0f;
    f32 outCost = 3.0f;
    f32 swapRate;
    f32 closeRate;
    f32 outRate;
    f32 rateTotal;
    f32 actions;
    f32 progress;

    K_ASSERT(gBrCard != NULL, 0xfe);
    work = gBrCard;
    sflDataGetRewardRows();
    rates = sflDataGetShuffleRates();
    speed = sflDataGetShuffleSpeeds();
    work->flags |= BR_CARD_FLAG_SHUFFLING;
    persona = datPersonaGetByPcId(PC_HERO);
    datPersonaGetStatWithEquipment(persona, 4);
    datPersonaGetLevel(persona);
    sflScriptConfigureCommandBuffer((u32)work->card.scriptBuffer, 0x400);
    printf("sfl_root: start create shuffle command\n");
    printf("\n");
    sflScriptQueueWaitCommand(10);
    printf("sfl : num_root\n", count = sflCardGetRootCount());
    printf("\n");
    rates += work->rewardValue;
    speed += work->rewardPoints;
    start = speed->start;
    end = speed->end;
    rateTotal = 0.0f;
    rateTotal += (f32)rates->swap;
    rateTotal += (f32)rates->out;
    rateTotal += (f32)rates->close;
    swapRate = (f32)rates->swap / rateTotal;
    closeRate = (f32)rates->close / rateTotal;
    outRate = (f32)rates->out / rateTotal;
    printf("rate\n");
    printf("swap  : %f\n", swapRate);
    printf("close : %f\n", closeRate);
    printf("out   : %f\n", outRate);
    printf("\n");
    printf("value\n");
    printf("swap  : %f\n", swapCost);
    printf("close : %f\n", closeCost);
    printf("out   : %f\n", outCost);
    printf("\n");
    printf("act: %f\n", swapCost * swapRate + closeCost * closeRate + outCost * outRate);
    printf("cnt_act: %d\n", speed->actions);
    actions = (f32)speed->actions;
    actions += (f32)(RpRandom() % jitterRange);
    weights[0] = rates->swap;
    weights[1] = rates->close;
    weights[2] = rates->close;
    weights[3] = rates->out;
    if (weights[0] == 0 && rates->close != 0)
    {
        weights[0] = 1;
    }
    stackCount = 0;
    lastWasMove = 0;
    K_ASSERT(actions >= 1.0f, 0x871);
    printf("max_act: %f\n", actions - 0.5f);
    progress = 0.0f;
    end -= start;
    while (progress <= actions - 0.5f)
    {
        sflScriptQueueSetCardValueCommand((s32)((f32)start + progress * (f32)end / actions));
        for (i = 0; i < 4; i++)
        {
            enabled[i] = 0;
        }
        enabled[0] = 1;
        enabled[3] = 1;
        if (count >= 3)
        {
            enabled[1] = 1;
        }
        if (stackCount != 0 && lastWasMove == 0)
        {
            enabled[2] = 1;
        }
        total = 0;
        for (i = 0; i < 4; i++)
        {
            if (enabled[i] != 0)
            {
                total += weights[i];
            }
        }
        K_ASSERT(total != 0, 0x88b);
        roll = RpRandom() % total;
        sum = 0;
        for (pick = 0; pick < 4; pick++)
        {
            if (enabled[pick] != 0)
            {
                if (roll < sum + weights[pick])
                {
                    break;
                }
                sum += weights[pick];
            }
        }
        switch (pick)
        {
        case 0:
            lastWasMove = 0;
            first = RpRandom() % count;
            second = RpRandom() % (count - 1);
            if (second >= first)
            {
                last = second + 1;
            }
            else
            {
                last = first;
                first = second;
            }
            sflScriptQueueSwapCommand(first, last);
            progress += 1.0f;
            printf("val_act: %f\n", progress);
            break;
        case 1:
            lastWasMove = 1;
            length = RpRandom() % (count - 2) + 2;
            sflScriptQueueCloseCommand(RpRandom() % (count - length + 1), length);
            progress += 1.0f;
            printf("val_act: %f\n", progress);
            openLengths[stackCount] = length;
            stackCount++;
            count -= length - 1;
            break;
        case SFL_PICK_OPEN_GROUP:
            sflScriptQueueOpenCommand(0);
            printf("val_act: %f\n", progress);
            stackCount--;
            count += openLengths[stackCount] - 1;
            break;
        case SFL_PICK_SHUFFLE:
            break;
        }
        switch (pick)
        {
        case 0:
        case 1:
        case SFL_PICK_OPEN_GROUP:
            sflScriptQueueStartActionsCommand();
            sflScriptQueueWaitForActionsCommand();
            break;
        }
        switch (pick)
        {
        case SFL_PICK_SHUFFLE:
            sflScriptQueueShuffleCommand();
            progress += 3.0f;
            printf("val_act: %f\n", progress);
            break;
        }
    }
    for (i = 0; i < stackCount; i++)
    {
        sflScriptQueueOpenCommand(0);
        sflScriptQueueStartActionsCommand();
        sflScriptQueueWaitForActionsCommand();
    }
    sflScriptQueueEndCommand();
    sflCardPrepareNodes();
    sdkSndStartStream(HSND_BANK_BATTLE_SE, 0, HSND_BSE_GROUP_CARDS, 1);
    work->state = 7;
}
#pragma pop

/* After the picked card was shown (state 17 or 21): when BrCardWork flag 0x1000 is set show the warning message
 * (sflRootShowCardWarning), otherwise start the reward display (brRewardStart) and go to state 22. */
// FUN_001f53a0
void sflRootBeginReward(void)
{
    BrCardWork *work;
    u32 state;

    K_ASSERT(gBrCard != NULL, 0xfe);
    work = gBrCard;
    state = work->state;
    for (;;) {
        switch (state) {
        case 21:
        case BR_CARD_STATE_CARD_PICKED:
            if ((work->flags & BR_CARD_FLAG_SHORTEN_REAPER) != 0) {
                sflRootShowCardWarning();
                return;
            }
            state = 24;
            continue;
        case 24:
            K_ASSERT(gBrCard != NULL, 0xfe);
            work = gBrCard;
            brRewardStart();
            work->state = BR_CARD_STATE_REWARD;
            return;
        default:
            K_ASSERT(false, 0x943);
            continue;
        }
    }
}

// Provisional name: 'Warning': the card behind BrCardWork flag 0x1000 (a pick that ends by shortening the Reaper limit) is not identified; message 0x32 text unread
// FUN_001f54a0
void sflRootShowCardWarning(void)
{
    BrCardWork *work;
    K_ASSERT(gBrCard != NULL, 0xfe);
    work = gBrCard;
    nmMesWindowRequestCurrentMessage(SFL_MSG_CURSE);
    sdkSndStartStream(HSND_BANK_BATTLE_SE, 15, HSND_BSE_GROUP_CARDS, HSND_BSE_CARD_CURSE);
    work->state = 24;
}

// FUN_001f5510
void sflRootEndShuffle(void)
{
    BrCardWork* work;
    u16 ids[14];
    s32 count;
    s32 i;

    K_ASSERT(gBrCard != NULL, 0xfe);
    work = gBrCard;
    if ((work->flags & BR_CARD_FLAG_SHORTEN_REAPER) != 0) {
        datSetFlag(FLG_FIELD_SHORTEN_REAPER_LIMIT, 1);
    }
    brRewardGetDismissedPersonas(ids, &count);
    for (i = 0; i < count; i++) {
        datPersonaRemoveHeroPersonaById(ids[i]);
    }
    work->state = BR_CARD_STATE_NONE;
    work->flags &= ~BR_CARD_FLAG_ACTIVE;
}

// FUN_001f55e0
void sflRootStartCardSelection(void)
{
    BrCardWork *work;
    K_ASSERT(gBrCard != NULL, 0xfe);
    work = gBrCard;
    sflCardStartSelection();
    sflCursorStart();
    sflPanelSetFlag8();
    sflCountStart();
    work->state = 11;
}

// Provisional name: The shown prompt (message 7 / 6, choice 8) and the exact meaning of choice 0 are not read; "reshuffle" is inferred from the card round counter
// FUN_001f5650
void sflRootBeginReshuffle(void)
{
    BrCardWork *work;
    K_ASSERT(gBrCard != NULL, 0xfe);
    work = gBrCard;
    sflCardStartExit();
    work->state = 25;
}

// Provisional name: what the 24..28 limit counts (picks) and what happens at the limit (aux data 0x38/0x39 are unnamed)
// FUN_001f56b0
void sflRootAdvancePickCounter(void)
{
    u32 current = datGetAuxData(DATAUX_SHUFFLE_COUNTER);
    u32 limit = datGetAuxData(DATAUX_SHUFFLE_COUNTER_LIMIT);
    if (current == limit) {
        current = 24;
        current += RpRandom() % 5;
        datSetAuxData(DATAUX_SHUFFLE_COUNTER, 0);
        datSetAuxData(DATAUX_SHUFFLE_COUNTER_LIMIT, current);
    } else {
        datSetAuxData(DATAUX_SHUFFLE_COUNTER, datGetAuxData(DATAUX_SHUFFLE_COUNTER) + 1);
    }
}

// FUN_001f5760
u32 sflRootHasHeroPersona(u16 personaId)
{
    s32 i;
    s32 count = datPersonaCountHeroPersonas() & 0xffff;
    u32 target;
    i = 0;
    target = personaId & 0xffff;
    for (; i < count; i++) {
        DatPersonaWork *p = datPersonaGetHeroPersona((s16)i);
        K_ASSERT(p != NULL, 0x99c);
        if (target == p->id) {
            break;
        }
    }
    return i < count;
}

/* Ready for field prefetch once creation and outstanding card loads clear, even before the deal. */
// FUN_001f5810
u32 sflRootAreCardLoadsIdle(KwlnTask* task)
{
    BrCardWork* card;
    u32 result;

    K_ASSERT(gBrCard != NULL, 0xfe);
    card = gBrCard;
    if ((((BrCardWork *)task->workData)->flags & BR_CARD_FLAG_LOADING) != 0) {
        result = 0;
    } else if (card->state == BR_CARD_STATE_CREATED) {
        result = 0;
    } else if (sflResIsBaseArchivePending() != 0 ||
               sflCardIsLoadPending() != 0 ||
               sflResIsEffectArchivePending() != 0 ||
               sflResIsPersonaChangeSpritePending() != 0) {
        result = 0;
    } else {
        result = 1;
    }
    return result;
}






/* Retail reconstruction spans 0x001f6630-0x001f6a5c: reward reset, card setup, and two indexed animation passes. */








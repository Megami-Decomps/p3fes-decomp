#ifndef EVENT_FCL_FCLSHOP_H
#define EVENT_FCL_FCLSHOP_H

#include "Utils.h"
#include "nmSequence.h"
#include "Event/Fcl/fclMiscTypes.h"
#include "Event/Fcl/fclShopTypes.h"

typedef struct HCdvd HCdvd;

typedef struct FclCdvdRequest {
    HCdvd *handle;      // 0x00
    void *data;         // 0x04. Cached file data
} FclCdvdRequest;

// Shop main state. It is the user data of the shop's nm sequence manager and owns one node per sub screen.
typedef struct FclShopMain
{
    s32 mode;          // 0x00. Facility: 0 police box, 1 Be Blue V, 2 pharmacy, 3 company, 4 Shinshoudo Antiques, 5 souvenir, 6 lot, 7 Velvet Room fusion, 8 Elizabeth counter
    s32 state;         // 0x04. Shop phase; selects which item list to show
    u32 flags;         // 0x08
    u32 pad_0c;        // 0x0c
    NmNode* nodes[16]; // 0x10. Node of each sub screen, indexed by node kind - 1: 0 ROOT, 1 BUY, 2 SELL, 3 TALK, 5 TRADE, 6 ARMSCOMBINE, 7 QUEST, 8 QUESTCANCEL, 9 BOOK, 10 BOOKREGIST, 11 HELP, 12 BG, 13 MONEY, 14 SUBTITLE, 15 LOAD (4 is unused)
    u8 pad_50[8];      // 0x50
    HCdvd *cdvdHandle; // 0x58
    void *package;     // 0x5c. Loaded data of cdvdHandle
    FclCdvdRequest messageFiles[4]; // 0x60. The load schedule's message files (msg_<shop>.bmd, msg_quest.bmd, datMyth.bmd), slot = step minor
    KwlnTask* task;    // 0x80. Main shop task
    KwlnTask* statusTask;  // 0x84. psStatus task of the antique (facility 3) / compendium (facility 4) Persona pane
    u16 pad_88;        // 0x88
    s16 selectedRequestId;  // 0x8a. Id of the request record the player chose in the quest list
    s16 skippedRequestIds[4];     // 0x8c
    KwlnTask *rankUp;  // 0x94
    FclPanelStream* result; // 0x98
} FclShopMain;

typedef char FclShopMainSizeCheck[(sizeof(FclShopMain) == 0x9c) ? 1 : -1];

// First two words of every shop node's work area: the value the node reports when it ends and its
// state flags. The node kinds that need more have their own struct below, with the same prefix.
typedef struct FclShopWork
{
    s32 result;   // 0x00. Value the node reports when it ends
    u32 flags;    // 0x04. Bit 0: finished, bit 1: waiting, bit 3: report 1 instead of result
} FclShopWork;

// Kind 1 (the shop's own list screen): its handles and the list task it started.
typedef struct FclShopRootWork
{
    s32 result;                 // 0x00
    u32 flags;                  // 0x04
    s32 phase;                  // 0x08. 0 until the handles are up, 1 once running
    FclShopMenu* handles;    // 0x0c. Handles of the list the node drives
    FclRowMenu* task;    // 0x10. Result stream and task pair it started
    u32 pad_14;                 // 0x14
} FclShopRootWork;

// Work of a shop node that owns a sub sequence: the sequence and one optional second context.
typedef struct FclShopSeqWork
{
    s32 result;           // 0x00
    u32 flags;            // 0x04
    s32 phase;            // 0x08. 1 once the sequence exists
    NmContext* seq;       // 0x0c. The node's sub sequence
    NmContext* extra;     // 0x10. Second sequence, 0 when unused
    u32 pad_14;           // 0x14
} FclShopSeqWork;

typedef struct FclShopQuantitySeqWork {
    s32 result;
    u32 flags;
    s32 phase;
    NmContext *seq;
    NmContext *extra;
    FclShopQuantityPanel picker; // 0x14, after the five-word sequence prefix
} FclShopQuantitySeqWork;

/* Item trade's two menus, selected row, and item inspection data. */
typedef struct FclShopItemTradeWork {
    s32 result;
    u32 flags;
    s32 phase;
    NmContext *seq;
    NmContext *extra;
    NmNode *selection;
    FclShopItemSource source;
    FclShopItem item;
} FclShopItemTradeWork;

// Work of the money display (kind 14): the amount drawn, the last settled balance it counts away from and the slide phases of the
// balance panel and the balance-with-price panel.
typedef struct FclShopMoneyWork
{
    u32 command;        // 0x00
    u32 flags;          // 0x04. FCL_MONEY_SLIDE_* bits: 0/1 slide the balance panel in / out, 2/3 the same for the second phase (balance with price)
    s32 displayedMoney; // 0x08
    s32 lastSettledMoney;    // 0x0c. The previous balance: the count-up weights it down against the live money (datGetMoney is read each frame), which is stored here at completion; not the destination
    s32 moneyTimer;     // 0x10
    u32 price;          // 0x14. Total price shown beneath the balance
    s16 balanceSlide;         // 0x18. Slide ramp 0..255 of the balance panel (X offset)
    s16 priceSlide;         // 0x1a. Slide ramp 0..255 of the second phase (balance with price)
    s16 balanceSlideTimer;    // 0x1c. Tick counter of balanceSlide (ten ticks)
    s16 priceSlideTimer;    // 0x1e. Tick counter of priceSlide (ten ticks)
} FclShopMoneyWork;

// Work area of the nodes that keep an item list (kinds 2 and 3)
typedef struct FclShopListNodeWork
{
    s32 result;        // 0x00
    u32 flags;         // 0x04
    u32 phase;         // 0x08
    u32 purchaseId;        // 0x0c
    NmContext* list;   // 0x10
    NmNode *selection; // 0x14
    FclShopQuantityPanel picker; // 0x18
    FclShopComparison comparison; // 0x4c
    FclShopPartyList *party; // 0xe4
} FclShopListNodeWork;

// Work area of the effect node that holds its sub sequence at 0x10
typedef struct FclShopEffectWork
{
    s32 result;     // 0x00
    u32 flags;      // 0x04
    u32 unused0008;     // 0x08
    u32 pad_0c;     // 0x0c
    NmContext* sub; // 0x10
} FclShopEffectWork;

// Work area of the effect node that holds its sub sequence at 0x0c
typedef struct FclShopEffectWorkB
{
    s32 result;     // 0x00
    u32 flags;      // 0x04
    u32 unused0008;     // 0x08
    NmContext* sub; // 0x0c
} FclShopEffectWorkB;

// Row record the list nodes keep as their user data (NmObject.params[1]). Not the item
// record of fclShopTypes.h: this one starts with the row flags word.
typedef struct FclShopListRow
{
    u32 flags;       // 0x00. Bit 4: not for sale, bit 6: locked
    s16 id;          // 0x04
    u8 pad_06[2];    // 0x06
    u32 flags2;      // 0x08. Bit 12: sold in stacks
    u8 pad_0c[2];    // 0x0c
    s16 count;       // 0x0e. Number owned
    u8 pad_10[4];    // 0x10
    s16 costItem1;   // 0x14. First item the trade takes from the player (fclShopTradeNodeUpdate calls fclShopAddItem(costItem1, -costAmount1) after giving the row's item id once)
    s16 costAmount1; // 0x16. Amount of costItem1 taken
    s16 costItem2;   // 0x18. Second item the trade takes (fclShopAddItem(costItem2, -costAmount2))
    s16 costAmount2; // 0x1a. Amount of costItem2 taken
} FclShopListRow;

// Work area of the shop kinds that run a list and a trade (kinds 6, 8 and 9)
typedef struct FclShopTradeWork
{
    s32 result;         // 0x00
    u32 flags;          // 0x04
    u32 phase;          // 0x08
    NmContext* resource; // 0x0c. List screen
    NmNode* selection;   // 0x10. Chosen list entry
} FclShopTradeWork;

// Work area of the buy list node
typedef struct FclShopBuyWork
{
    s32 result;         // 0x00
    u32 flags;          // 0x04
    u32 phase;          // 0x08
    NmContext* resource; // 0x0c. List screen
    NmNode* selection;   // 0x10. Chosen list entry
    FclShopQuantityPanel picker; // 0x14. Quantity picker and animated placement
} FclShopBuyWork;

// Work area of the node that lets the player pick between two choices (kind 10)
typedef struct FclShopChoiceWork
{
    s32 result;     // 0x00
    u32 flags;      // 0x04
    u32 phase;      // 0x08
    u32 cursor;     // 0x0c. Currently highlighted choice
    NmContext* resource; // 0x10. Choice screen
    u32 selection;  // 0x14. Entry the player picked
} FclShopChoiceWork;

typedef struct FclShopLoadStep {
    s16 asset;
    s8 major;
    s8 minor;
    const char *path;
} FclShopLoadStep;

typedef struct FclShopLoadSchedule {
    const FclShopLoadStep *steps;
    s32 count;
} FclShopLoadSchedule;

// Work area of the node that walks the shop table (kind 16)
typedef struct FclShopTableWork
{
    s32 result;      // 0x00
    s32 mode;        // 0x04. Shop mode the table row belongs to
    s32 phase;       // 0x08. 0 starts loading a step, 1 polls it
    u8 pad_0c[0x40]; // 0x0c
    u32 unused004c;      // 0x4c
    const FclShopLoadSchedule *schedule; // 0x50
    s32 step;        // 0x54. Current entry in the load schedule
} FclShopTableWork;

#endif

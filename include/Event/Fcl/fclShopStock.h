#ifndef EVENT_FCL_FCLSHOPSTOCK_H
#define EVENT_FCL_FCLSHOPSTOCK_H

#include "type.h"

/* Calendar date packed into 16 bits. */
typedef struct FclShopDateBits {
    s8 day : 6;
    s16 month : 6;
    s8 kind : 4;
} FclShopDateBits;

/* Length in days packed into 16 bits. */
typedef struct FclShopSpanBits {
    s16 days : 12;
    s8 kind : 4;
} FclShopSpanBits;

/* Availability window of a slot or stock row (8 bytes), decoded by fclShopCheckAvailability. */
typedef struct FclShopAvailability {
    s16 weekMask;   /* 0x00. Bit per weekday the entry is on sale */
    s16 flagId;     /* 0x02. Story flag that must be set, 0 for none */
    union {
        s16 startDate;      /* 0x04. Packed: month in bits 6..11, day in bits 0..5 */
        FclShopDateBits start;
    };
    union {
        s16 endDate;        /* 0x06. Packed like startDate; the top nibble says how the range ends */
        FclShopDateBits end;
        FclShopSpanBits span;
    };
} FclShopAvailability;

typedef char FclShopDateBitsSize[(sizeof(FclShopDateBits) == 2) ? 1 : -1];
typedef char FclShopSpanBitsSize[(sizeof(FclShopSpanBits) == 2) ? 1 : -1];
typedef char FclShopAvailabilitySize[(sizeof(FclShopAvailability) == 8) ? 1 : -1];

/* Entry shared by the catalogue and stock-list builders (0x08 bytes). */
typedef struct FclShopListEntry {
    s16 id;
    s16 pricePercent; /* Read by the stock-list builder only (fclShopAddStockRowItems: price = base price * pricePercent / 100, or the stock row's default percent when this is not positive); the catalogue builder (fclShopAddEntryListItems) ignores it and keeps the item's base price */
    s8 requiresFlag;
    s8 flags;
    s8 limit;
    u8 pad07;
} FclShopListEntry;

/* Row of a shop stock list (0x14 bytes). */
typedef struct FclShopStockRow {
    u8 unused00[2];       /* 0x00 */
    s16 pricePercent;  /* 0x02. Default percentage applied to item prices */
    s16 minLevel;       /* 0x04. Player level needed, 0 for always */
    s16 entryCount;    /* 0x06 */
    FclShopListEntry *entries; /* 0x08 */
    FclShopAvailability availability; /* 0x0c */
} FclShopStockRow;      /* 0x14 */

typedef char FclShopListEntrySize[(sizeof(FclShopListEntry) == 0x08) ? 1 : -1];
typedef char FclShopStockRowSize[(sizeof(FclShopStockRow) == 0x14) ? 1 : -1];

typedef struct FclShopStockList {
    s32 count;              /* 0x00 */
    FclShopStockRow *row;   /* 0x04 */
} FclShopStockList;         /* 0x08 */

/* Row of the shop's catalogue list (0x0c bytes): stock unlocked from a player level. */
typedef struct FclShopCatalogRow {
    s32 minLevel;       /* 0x00 */
    s32 itemCount;      /* 0x04 */
    FclShopListEntry *entries; /* 0x08 */
} FclShopCatalogRow;    /* 0x0c */

/* Row of a shop's line list: a line is picked when its flags/availability pass. */
typedef struct FclShopLineRow {
    u32 flags;              /* 0x00. 1 needs daytime, 2 one-shot flag, 4 needs night */
    u16 flagId;             /* 0x04. 0xffff for none */
    u8 unused06[2];           /* 0x06 */
    s16 text[4];            /* 0x08. Candidate message ids, -1 for none */
    FclShopAvailability availability; /* 0x10 */
} FclShopLineRow;           /* 0x18 */

typedef struct FclShopLineList {
    s32 count;              /* 0x00 */
    FclShopLineRow *row;    /* 0x04 */
} FclShopLineList;          /* 0x08 */

/* Per social link level message ids of a shop (0x20 bytes, indexed by level; 0 is the default). */
typedef struct FclShopTier {
    u8 unused00[4];
    s32 itemCount;
    FclShopListEntry *entries;
    s16 text[6];        /* 0x0c. [0] and [1] fallback lines of the two line lists, [level + 1] per category */
    s16 stat[4];        /* 0x18 */
} FclShopTier;          /* 0x20 */

typedef struct FclShopData {
    u32 unused00;               /* 0x00. Zero in all 14 rows, no code reads it */
    s32 tierCount;              /* 0x04. Length of the tier array (11 or 1; 0 for the two rows with no tiers), no code reads it */
    FclShopTier *tier;          /* 0x08 */
    FclShopLineList lineA;      /* 0x0c. Picked with tier text[1] as fallback */
    FclShopLineList lineB;      /* 0x14. Picked with tier text[0] as fallback */
} FclShopData;

typedef struct FclShopEntry {
    FclShopStockList regularStock;  /* 0x00. Stock checked by the default list query */
    FclShopStockList stock[2];      /* 0x08 */
    s32 catalogCount;               /* 0x18 */
    FclShopCatalogRow *catalog;     /* 0x1c */
    FclShopData *data;              /* 0x20 */
} FclShopEntry;                     /* 0x24 */

typedef char FclShopEntrySizeCheck[(sizeof(FclShopEntry) == 0x24) ? 1 : -1];

FclShopEntry* fclShopFindEntry(s32 shopIndex);
void fclShopSelectStockRowIndex(FclShopStockList* stock, s32 listIndex, s32* cursor);
FclShopCatalogRow* fclShopNextCatalogRow(FclShopEntry* shop, s32* cursor);
s32 fclShopGetSocialLinkLevel(s32 shopIndex);
void fclShopFillStockSnapshot(s32 shopIndex, struct FclShopStockResult* history);

#endif

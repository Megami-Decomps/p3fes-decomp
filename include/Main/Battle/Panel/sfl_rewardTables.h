#ifndef MAIN_BATTLE_PANEL_SFL_REWARD_TABLES_H
#define MAIN_BATTLE_PANEL_SFL_REWARD_TABLES_H

#include "type.h"

/* Each scenario has a row for each rank of a reward card. */
typedef struct SflRewardEquipmentOption {
    s16 id;
    s16 rank;
    u16 effect;
    s16 weight;
} SflRewardEquipmentOption;

typedef struct SflRewardEquipmentRow {
    SflRewardEquipmentOption options[32];
} SflRewardEquipmentRow;

typedef struct SflRewardPaymentOption {
    s16 kind; /* -1 terminates the list; 0 is money and 1 is an item. */
    s16 pad_0002;
    union { /* tagged: kind */
        s32 money;
        struct {
            u16 id;
            u16 reserved;
            s16 count;
        } item;
    } data;
} SflRewardPaymentOption;

typedef struct SflRewardPaymentRow {
    SflRewardPaymentOption options[16];
} SflRewardPaymentRow;

typedef struct SflRewardStatOption {
    s16 weight;
    s16 amount;
} SflRewardStatOption;

typedef struct SflRewardStatRow {
    SflRewardStatOption options[6];
} SflRewardStatRow;

typedef struct SflRewardConditionOption {
    s8 weight;
    s8 amount;
} SflRewardConditionOption;

typedef struct SflRewardConditionRow {
    SflRewardConditionOption options[13];
} SflRewardConditionRow;

typedef char SflRewardEquipmentRow_size_must_be_0x100[sizeof(SflRewardEquipmentRow) == 0x100 ? 1 : -1];
typedef char SflRewardPaymentRow_size_must_be_0xc0[sizeof(SflRewardPaymentRow) == 0xc0 ? 1 : -1];
typedef char SflRewardStatRow_size_must_be_0x18[sizeof(SflRewardStatRow) == 0x18 ? 1 : -1];
typedef char SflRewardConditionRow_size_must_be_0x1a[sizeof(SflRewardConditionRow) == 0x1a ? 1 : -1];

const SflRewardEquipmentRow* sflRewardGetSwordEquipmentRows(void);
const SflRewardPaymentRow* sflRewardGetCoinRows(void);
const SflRewardStatRow* sflRewardGetWandRows(void);
const SflRewardConditionRow* sflRewardGetCupConditionRows(void);
s32 sflDataDecodeCoinOptionKind(const s16* value);

#endif

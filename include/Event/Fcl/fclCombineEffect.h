#ifndef EVENT_FCL_FCLCOMBINEEFFECT_H
#define EVENT_FCL_FCLCOMBINEEFFECT_H

#include "type.h"

typedef struct KwlnTask KwlnTask;

/* Result summary filled by the bank and copied by the combine-effect player. */
typedef struct FclCombineSummary {
    u32 flags;      /* 0x00 */
    s16 spread;     /* 0x04. Effect variant; panel count is spread + 2. */
    u16 resultPersonaId;   /* 0x06 */
    u16 ingredientIds[8];     /* 0x08. Ingredient panel IDs. */
} FclCombineSummary;

typedef char FclCombineSummarySizeCheck[sizeof(FclCombineSummary) == 0x18 ? 1 : -1];

KwlnTask *fclCmbEffCreate(const FclCombineSummary *summary);

#endif

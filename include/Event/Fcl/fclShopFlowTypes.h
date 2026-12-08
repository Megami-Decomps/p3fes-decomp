#ifndef EVENT_FCL_FCLSHOPFLOWTYPES_H
#define EVENT_FCL_FCLSHOPFLOWTYPES_H

#include "Utils.h"
#include "Main/datShopStockResult.h"
#include "nmSequence.h"

// 0x14 bytes. State kept by a shop flow task between menu steps.
typedef struct FclShopFlowWork
{
    u32 reserved00; // 0x00
    u32 flags;      // 0x04
    u32 state;      // 0x08. Phase, or resource handle for the alternate flow
    NmContext *owner; // 0x0c. Owning list task
    NmNode *event;  // 0x10. Node selected by the current step
} FclShopFlowWork;

typedef char FclShopFlowWork_size_must_be_0x14[
    sizeof(FclShopFlowWork) == 0x14 ? 1 : -1];

/* Work area of a UI list task; the layout depends on which menu owns the task. */
typedef struct FclShopUiWork {
    u32 flags;              /* 0x00 */
    s32 task;               /* 0x04 */
    s32 result;             /* 0x08. Result stream handle */
    s32 result2;            /* 0x0c. Second result stream handle */
    s32 mode;               /* 0x10 */
    s32 unk_14;             /* 0x14 */
    s32 cursorLocked;       /* 0x18 */
} FclShopUiWork;

/* Data of one row of the persona list: the persona and the sprite list that draws it. */
typedef struct FclShopPersonaNode {
    u8 unk_00[4];       /* 0x00 */
    struct DatPersonaWork *persona; /* 0x04 */
    s32 price;         /* 0x08. Compendium price */
    struct FclPanelStream *result; /* 0x0c */
} FclShopPersonaNode;

#endif

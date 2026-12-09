#ifndef EVENT_FCL_FCLCOMBINELIST_H
#define EVENT_FCL_FCLCOMBINELIST_H

#include "Event/Fcl/fclCombineTypes.h"

/* The bank passes zero in a2 at 003D3E60 and 003D3E9C. */
FclList *fclCombineListCreateIngredientList(FclCombineSlot *stock, s32 spread, s32 reserved);
FclList *fclCombineListCreateRecipeList(FclCombineSlot *stock, s32 spread, s32 reserved);
FclPanelStream *fclPanelStreamCreate(void *owner);
u32 fclPanelStreamIsSettled(FclPanelStream *stream);
FclPanelNode *fclRowMenuStartPanel(FclPanelStream* stream, s32 panel, s32 phase, s32 delay);
FclPanelNode *fclPanelStreamFind(FclPanelStream *stream, s32 panelId);
FclPanelNode *fclPanelStreamStartShopPartyListPanel(FclPanelStream *stream, s32 panel, s32 phase, u16 delay);
u32 fclPanelStreamUpdate(FclPanelStream *stream);
void fclPanelStreamDestroy(FclPanelStream *stream);
FclPanelNode *fclCombineListStartPanel(FclPanelStream *stream, s32 panel, s32 phase, s32 delay);

FclCombineArc *fclCombineList003decd0(NmContext *owner);
FclPanelNode *fclCombineList003dee80(FclCombineArc *context, s32 value, s32 preset,
                                       s32 sourceValue, s32 direction, s32 duration);
void fclCombineList003ded40(FclCombineArc* context);
void fclCombineList003ded70(FclCombineArc* context);
s32 fclCombineList003df010(FclCombineArc *context);
s32 fclCombineArcSwingToSelected(FclCombineArc *arc);

#endif

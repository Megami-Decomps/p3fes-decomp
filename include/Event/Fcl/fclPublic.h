#ifndef EVENT_FCL_FCLPUBLIC_H
#define EVENT_FCL_FCLPUBLIC_H

#include "type.h"

struct FclShopReward;

/* Facility slot queries and text helpers also used by the Camp UI. */
void fclShopDrawRequestTitle(s32 x, s32 y, s32 depth, s32 color, s32 style, s32 effect, s32 slot);
void fclShopDrawRequestDescription(s32 x, s32 y, s32 depth, s32 color, s32 style, s32 effect, s32 slot);
s32 fclShopGetRequestState(s16 requestId);
s16 fclShopGetRequestSortKey(s16 requestId);
s32 fclShopGetRequestEndMonth(s16 requestId);
s32 fclShopGetRequestEndDay(s16 requestId);
struct FclShopReward *fclShopGetRequestReward(s16 requestId);
s32 fclShopGetRequestStars(s16 slot);

typedef struct BmdHeader BmdHeader;
typedef struct KwlnTask KwlnTask;
typedef struct RwRGBAReal RwRGBAReal;

u32 fclMiscCreatePopupWindow(BmdHeader* bmd);

u8 fclMiscShowMessage(u32 recordIndex);

void fclMiscCreateMsgAssistTask(void);

void fclMiscSetBmdSource(BmdHeader* source);

s32 fclBankManagerIsBusy(void);

s32 fclBankManagerSetState(s32 id, s32 mask);

s32 fclBankManagerGetShownInfo(s32 wantAlt);

void fclBankManagerEndHidden(void);

void psModelClearFlags(KwlnTask* task, s32 flags);

void psModelFadeAmbientLight(KwlnTask* task, RwRGBAReal* value, s32 frames);

void psModelFadeDirectionalLight(KwlnTask* task, RwRGBAReal* value, s32 frames);

s16 fclBankManagerRequestBust(s32 id, s32 mask);

void fclBankManagerRequestCloseAll(void);

#endif

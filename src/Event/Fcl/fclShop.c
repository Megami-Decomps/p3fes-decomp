





s16* datGetRequestSlotValue(s32 index);
void datGetShopDelivery(void* destination);
void datClearShopDelivery(void);
void datAdvanceReminderMessageSequence(void);
u32 datRefreshShopStock(u32 index);







/* nmCmdList.c, included by this TU only as the prototypes it needs. */
NmNode* nmCmdListGetConfirmed(NmContext* ctx);
void nmCmdListRequestCloseAndFinish(NmContext* ctx);
void nmMesWindowUpdateCurrentWithFrameClose(void);
void nmMesWindowSetCurrentValue(s32 slot, s32 value, s32 format);
u32 nmMesWindowApplyCurrentPresetByMode(s32 mode);








u32 datSocialLinkLevelIsNotZero(s16 socialLink);
s32 datHasPendingSocialLinkRankUp(s32 socialLink);
void* nmSeqNodeGetWork(NmNode* node);

void* nmSeqGetExtra();

float gFloat0p8;
float gFclShopDimAlphaScale;
float gFclShopZoomInRise;
float gFloat0p001 = 0.001f; // 007caf24 (0x3a83126f)
float gFclShopZoomSettleDrop;
float gFclShopZoomSettleFrom;
extern u8 *gFclShopFusionEffectLevelRows;
extern u32 gFclShopFusionEffectLevelRowCount;
u32 gFclShopPersonaOverrideRowCount;
/* FUSION_EXACT_PROTOS */
void nmListDestroyContext(NmContext* ctx);
u16 datPersonaGetEquippedHeroPersonaId(void);

f32 datGetRankScale(s16 row, s16 column);


















// Measured fclShopMenuDrawPanelDrugstore: direct call nd8; alias alone nd8; typed byte-pointer a1 nd0 (object 432).

NmContext *fclShopCreateStockSnapshotList(s32 title, s32 alt, u32 options);














































































































































void datApplyPendingSocialLinkRankUp(u64 socialLink);
extern const char* datGetItemName(s16 id, s16 rank);
DatPersonaWork *datGetPersonaByCompendium(s32 idx);


/* FUSION_GLOBALS */
/* Five {message, limit} deadline reminder rows (see the definition in fclShopMisc.c): a deterministic sequence, not a weighted pick. */
FclShopWeightRow sFclShopDeadlineReminderRows[];


float gFclShopDimAlphaScale;
float gFclShopPanelAlphaScale;
float gDegToRad;






// HARVESTED 3D-42FF


/* auto-extern (generated) */

typedef unsigned int ShopU128 __attribute__((mode(TI)));

typedef struct {
    u32 camera[16];
    u8 path[76];
    u8 result[4];
} FclShopLoadStack;

#include "Main/Battle/Data/datEquipment.h"
#include "Kernel/Kwln/kwln.h"
#include "libc.h"
#include "pcId.h"
#include "GameIds/equipTypes.h"
#include "g_flags.h"
#include "hsndIds.h"
#include "Event/Fcl/fclRound2Ids.h"
#include "h_snd.h"
#include "Main/admini.h"
#include "nmMesWindow.h"
#include "Kernel/Kwln/kwlnTask.h"

typedef struct FclShopDelivery {
    u32 pad_00;
    DatEquipment equipment;
    s16 bonus;
    u16 pad_1a;
} FclShopDelivery;

typedef char FclShopDeliverySizeCheck[sizeof(FclShopDelivery) == 0x1c ? 1 : -1];

typedef struct FclShopManagerStack {
    FclShopCalendar eventDate;
    FclShopDelivery delivery;
    u8 pad_3c[4];
    FclShopCalendar date;
    char dateText[32];
} FclShopManagerStack;
static const FclShopLoadStep sFclShopStepsWeapon[5] = // 006a67d0
{
    { FCL_SHOP_LOAD_SCENE, 8, 5, 0 },
    { FCL_SHOP_LOAD_PACKAGE, 0, 0, "fcl_weapon.pak" },
    { FCL_SHOP_LOAD_SPRITE_PACK, 0, 0, 0 },
    { FCL_SHOP_LOAD_MESSAGE_FILE, 0, 0, "msg_weapon.bmd" },
    { FCL_SHOP_LOAD_BG_LAYOUT, 0, 0, 0 },
};
static const FclShopLoadStep sFclShopStepsAccessory[5] = // 006a6840
{
    { FCL_SHOP_LOAD_SCENE, 8, 6, 0 },
    { FCL_SHOP_LOAD_PACKAGE, 0, 0, "fcl_accessory.pak" },
    { FCL_SHOP_LOAD_SPRITE_PACK, 0, 0, 0 },
    { FCL_SHOP_LOAD_MESSAGE_FILE, 0, 0, "msg_accessory.bmd" },
    { FCL_SHOP_LOAD_BG_LAYOUT, 0, 0, 0 },
};
static const FclShopLoadStep sFclShopStepsDrugstore[5] = // 006a68b0
{
    { FCL_SHOP_LOAD_SCENE, 8, 4, 0 },
    { FCL_SHOP_LOAD_PACKAGE, 0, 0, "fcl_drugstore.pak" },
    { FCL_SHOP_LOAD_SPRITE_PACK, 0, 0, 0 },
    { FCL_SHOP_LOAD_MESSAGE_FILE, 0, 0, "msg_drugstore.bmd" },
    { FCL_SHOP_LOAD_BG_LAYOUT, 0, 0, 0 },
};
static const FclShopLoadStep sFclShopStepsCompany[4] = // 006a6900
{
    { FCL_SHOP_LOAD_PACKAGE, 0, 0, "fcl_company.pak" },
    { FCL_SHOP_LOAD_SPRITE_PACK, 0, 0, 0 },
    { FCL_SHOP_LOAD_MESSAGE_FILE, 0, 0, "msg_company.bmd" },
    { FCL_SHOP_LOAD_BG_LAYOUT, 0, 0, 0 },
};
static const FclShopLoadStep sFclShopStepsAntique[6] = // 006a6940
{
    { FCL_SHOP_LOAD_SCENE, 8, 7, 0 },
    { FCL_SHOP_LOAD_PACKAGE, 0, 0, "fcl_antique.pak" },
    { FCL_SHOP_LOAD_SPRITE_PACK, 0, 0, 0 },
    { FCL_SHOP_LOAD_MESSAGE_FILE, 0, 0, "msg_antique.bmd" },
    { FCL_SHOP_LOAD_PSSTATUS, 0, 0, 0 },
    { FCL_SHOP_LOAD_BG_LAYOUT, 0, 0, 0 },
};
static const FclShopLoadStep sFclShopStepsSouvenir[3] = // 006a6990
{
    { FCL_SHOP_LOAD_SPRITE_PACK, 0, 0, 0 },
    { FCL_SHOP_LOAD_MESSAGE_FILE, 0, 0, "msg_souvenir.bmd" },
    { FCL_SHOP_LOAD_BG_LAYOUT, 0, 0, 0 },
};
static const FclShopLoadStep sFclShopStepsLot[3] = // 006a69c0
{
    { FCL_SHOP_LOAD_SPRITE_PACK, 0, 0, 0 },
    { FCL_SHOP_LOAD_MESSAGE_FILE, 0, 0, "msg_lot.bmd" },
    { FCL_SHOP_LOAD_BG_LAYOUT, 0, 0, 0 },
};
static const FclShopLoadStep sFclShopStepsElevatorGirl[6] = // 006a6a60
{
    { FCL_SHOP_LOAD_PACKAGE, 0, 0, "fcl_elevatorgirl.pak" },
    { FCL_SHOP_LOAD_SPRITE_PACK, 0, 0, 0 },
    { FCL_SHOP_LOAD_MESSAGE_FILE, 0, 0, "msg_elevator_girl.bmd" },
    { FCL_SHOP_LOAD_MESSAGE_WINDOW, 8, 1, "facility/msg/msg_quest.bmd" },
    { FCL_SHOP_LOAD_MESSAGE_WINDOW, 9, 2, "help/datMyth.bmd" },
    { FCL_SHOP_LOAD_PSSTATUS, 0, 0, 0 },
};
static const FclShopLoadSchedule sFclShopLoadSchedules[9] = // 006a6a90
{
    { sFclShopStepsWeapon, 5 },
    { sFclShopStepsAccessory, 5 },
    { sFclShopStepsDrugstore, 5 },
    { sFclShopStepsCompany, 4 },
    { sFclShopStepsAntique, 6 },
    { sFclShopStepsSouvenir, 3 },
    { sFclShopStepsLot, 3 },
    { 0, 0 },
    { sFclShopStepsElevatorGirl, 6 },
};
/* FUSION_EXACT_PROTOS */














































































































typedef struct FclShopRow
{
    u8 bytes[0x10];
} FclShopRow;

/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */
static const char *const sFclShopSpriteNamesWeapon[5] = // 006a76e0
{
    "facility/weapon/spr/i_shoppol_01.spr",
    "facility/weapon/spr/i_shoppol_02.spr",
    "facility/i_shop_icon01.spr",
    "facility/weapon/spr/i_shoppol_bg.spr",
    "facility/i_s_new01.spr",
};
static const FclShopSpritePackEntry sFclShopSpriteEntriesWeapon[105] = // 006a7c50
{
    { 2, 0, 0, 0, 0 },
    { 4, 0, 0, 375, 14 },
    { 3, 0, 0, 0, 0 },
    { 0, 0, 11, -53, -36 },
    { 0, 0, 12, -53, -36 },
    { 0, 0, 13, -53, -36 },
    { 0, 0, 14, -53, -36 },
    { 0, 0, 19, -53, 0 },
    { 0, 0, 21, -53, -36 },
    { 0, 0, 22, -53, -36 },
    { 0, 0, 23, -53, -36 },
    { 0, 0, 24, -53, -36 },
    { 0, 0, 29, -53, 0 },
    { 0, 0, 15, -25, 0 },
    { 0, 0, 32, -23, 0 },
    { 0, 0, 16, 0, 0 },
    { 0, 0, 17, -40, 0 },
    { 0, 0, 18, -40, 0 },
    { 0, 0, 25, -25, 0 },
    { 0, 0, 33, -23, 0 },
    { 0, 0, 26, 0, 0 },
    { 0, 0, 27, -40, 0 },
    { 0, 0, 28, -40, 0 },
    { 0, 0, 71, 191, 51 },
    { 0, 0, 71, 222, 377 },
    { 0, 0, 80, 20, 56 },
    { 0, 0, 81, 20, 381 },
    { 0, 0, 82, 20, 381 },
    { 0, 0, 83, 20, 381 },
    { 0, 0, 91, 457, 27 },
    { 0, 0, 92, 466, 39 },
    { 0, 0, 101, 0, 0 },
    { 0, 0, 102, 0, 0 },
    { 0, 0, 103, 0, 0 },
    { 0, 0, 119, 258, 26 },
    { 0, 0, 121, 22, 30 },
    { 0, 0, 125, 137, 30 },
    { 0, 0, 122, 373, 1 },
    { 0, 0, 123, 0, 0 },
    { 0, 0, 124, 0, 0 },
    { 0, 0, 126, 0, 0 },
    { 0, 0, 127, 150, 0 },
    { 0, 0, 128, 22, 5 },
    { 0, 0, 131, 258, 7 },
    { 0, 0, 132, 258, 7 },
    { 0, 0, 133, 317, 8 },
    { 0, 0, 134, 426, -6 },
    { 0, 0, 135, 426, -6 },
    { 0, 0, 136, 384, 11 },
    { 0, 0, 137, 384, 11 },
    { 0, 0, 181, 415, 117 },
    { 0, 0, 182, 440, 96 },
    { 0, 0, 183, 440, 135 },
    { 0, 0, 184, 476, 84 },
    { 0, 0, 191, 0, 0 },
    { 0, 0, 218, 86, 3 },
    { 0, 0, 192, 103, 0 },
    { 0, 0, 211, 0, 31 },
    { 0, 0, 210, 231, 31 },
    { 0, 0, 212, 5, 32 },
    { 0, 0, 213, 89, 39 },
    { 0, 0, 214, 0, 27 },
    { 0, 0, 215, 0, 54 },
    { 0, 0, 216, 0, 27 },
    { 0, 0, 217, 0, 54 },
    { 0, 0, 219, 151, 5 },
    { 0, 0, 209, 125, 9 },
    { 0, 0, 221, 57, 0 },
    { 0, 0, 222, 57, -1 },
    { 0, 0, 223, 1, 33 },
    { 0, 0, 224, 69, 33 },
    { 0, 0, 225, 1, 33 },
    { 0, 0, 226, 69, 33 },
    { 0, 0, 228, 0, 0 },
    { 0, 0, 229, 0, 0 },
    { 0, 0, 231, 59, 23 },
    { 0, 0, 230, 57, 23 },
    { 0, 0, 233, 1, 33 },
    { 0, 0, 237, 1, 33 },
    { 0, 0, 243, 42, 61 },
    { 0, 0, 166, 28, 28 },
    { 0, 0, 167, 187, 29 },
    { 0, 0, 168, 180, 29 },
    { 0, 0, 169, 184, 27 },
    { 0, 0, 170, 225, 61 },
    { 0, 0, 141, 26, 3 },
    { 0, 0, 143, 12, 3 },
    { 0, 0, 145, 12, 3 },
    { 0, 0, 147, 6, 3 },
    { 0, 0, 153, 0, 0 },
    { 0, 0, 154, 96, 0 },
    { 0, 0, 156, 378, 0 },
    { 0, 0, 158, 479, 0 },
    { 0, 0, 160, 378, 0 },
    { 0, 0, 162, 378, 0 },
    { 0, 0, 165, 579, -5 },
    { 0, 0, 251, 282, 26 },
    { 0, 0, 0, 19, 286 },
    { 0, 0, 1, 110, 286 },
    { 0, 0, 2, 106, 358 },
    { 0, 0, 3, 192, 385 },
    { 1, 0, 0, 0, 0 },
    { 1, 0, 1, 0, 0 },
    { 1, 0, 2, 0, 0 },
    { 1, 0, 3, 0, 0 },
};
static const char *const sFclShopSpriteNamesAccessory[7] = // 006a77f0
{
    "facility/accessory/spr/i_shopacc_02.spr",
    "facility/accessory/spr/i_shopacc_03.spr",
    "facility/accessory/spr/i_shopacc_04.spr",
    "facility/accessory/spr/i_shopacc_05.spr",
    "facility/i_shop_icon01.spr",
    "facility/accessory/spr/i_shopacc_bg.spr",
    "facility/i_s_new01.spr",
};
static const FclShopSpritePackEntry sFclShopSpriteEntriesAccessory[99] = // 006a7fa0
{
    { 4, 0, 0, 0, 0 },
    { 6, 0, 0, 375, 14 },
    { 5, 0, 0, 0, 0 },
    { 0, 0, 11, -53, -35 },
    { 0, 0, 12, -53, -35 },
    { 0, 0, 13, -53, -35 },
    { 0, 0, 14, -53, -35 },
    { 0, 0, 19, -53, 0 },
    { 0, 0, 21, -53, -35 },
    { 0, 0, 22, -53, -35 },
    { 0, 0, 23, -53, -35 },
    { 0, 0, 24, -53, -35 },
    { 0, 0, 29, -53, 0 },
    { 0, 0, 15, -50, 0 },
    { 0, 0, 16, 2, 0 },
    { 0, 0, 17, -39, 0 },
    { 0, 0, 18, -37, 0 },
    { 0, 0, 25, -50, 0 },
    { 0, 0, 26, 2, 0 },
    { 0, 0, 27, -39, 0 },
    { 0, 0, 28, -37, 0 },
    { 0, 0, 30, 0, 0 },
    { 0, 0, 71, 377, 280 },
    { 0, 0, 72, 266, 360 },
    { 0, 0, 72, 266, 360 },
    { 0, 0, 80, 420, 289 },
    { 0, 0, 81, 43, 369 },
    { 0, 0, 82, 43, 369 },
    { 0, 0, 83, 401, 369 },
    { 0, 0, 91, 457, 27 },
    { 0, 0, 92, 466, 39 },
    { 0, 0, 101, 0, 0 },
    { 0, 0, 102, 0, 0 },
    { 0, 0, 103, 0, 0 },
    { 0, 0, 121, -22, -34 },
    { 0, 0, 122, 373, 1 },
    { 0, 0, 123, 0, 0 },
    { 0, 0, 124, 0, 0 },
    { 0, 0, 126, 0, 0 },
    { 0, 0, 127, 150, 0 },
    { 0, 0, 128, 22, 5 },
    { 0, 0, 131, 258, 7 },
    { 0, 0, 132, 258, 7 },
    { 0, 0, 133, 317, 8 },
    { 0, 0, 134, 426, -6 },
    { 0, 0, 135, 426, -6 },
    { 0, 0, 136, 384, 11 },
    { 0, 0, 137, 384, 11 },
    { 0, 0, 181, 415, 117 },
    { 0, 0, 182, 440, 96 },
    { 0, 0, 183, 440, 135 },
    { 0, 0, 184, 476, 84 },
    { 0, 0, 191, 0, 0 },
    { 0, 0, 192, 80, 0 },
    { 0, 0, 211, 1, 29 },
    { 0, 0, 210, 232, 29 },
    { 0, 0, 212, 6, 30 },
    { 0, 0, 213, 90, 37 },
    { 0, 0, 221, 47, 0 },
    { 0, 0, 222, 47, 0 },
    { 0, 0, 223, 0, 0 },
    { 0, 0, 224, 0, 0 },
    { 0, 0, 225, -35, 30 },
    { 0, 0, 226, 0, 0 },
    { 0, 0, 227, -35, 30 },
    { 0, 0, 228, 0, 0 },
    { 0, 0, 229, 0, 0 },
    { 0, 0, 231, 48, 19 },
    { 0, 0, 230, 48, 19 },
    { 0, 0, 233, -31, 34 },
    { 0, 0, 238, -31, 34 },
    { 0, 0, 243, -1, 74 },
    { 0, 0, 167, 0, -37 },
    { 0, 0, 141, 26, 3 },
    { 0, 0, 143, 12, 3 },
    { 0, 0, 145, 12, 3 },
    { 0, 0, 147, 6, 3 },
    { 0, 0, 153, 0, 0 },
    { 0, 0, 154, 96, 0 },
    { 0, 0, 156, 378, 0 },
    { 0, 0, 158, 479, 0 },
    { 0, 0, 160, 378, 0 },
    { 0, 0, 162, 378, 0 },
    { 0, 0, 165, 579, -5 },
    { 0, 0, 251, 282, 26 },
    { 1, 0, 0, 0, 0 },
    { 2, 0, 0, 0, 0 },
    { 2, 0, 1, 0, 0 },
    { 2, 0, 2, 0, 0 },
    { 2, 0, 3, 0, 0 },
    { 0, 0, 6, 0, 0 },
    { 0, 0, 5, 61, 58 },
    { 0, 0, 4, 1, 2 },
    { 0, 0, 0, 89, 110 },
    { 0, 0, 3, 93, 112 },
    { 0, 0, 2, 64, 61 },
    { 0, 0, 1, 5, 5 },
    { 0, 0, 7, 97, 13 },
    { 3, 0, 0, 0, 0 },
};
static const char *const sFclShopSpriteNamesDrugstore[5] = // 006a78a0
{
    "facility/drugstore/spr/i_shopdrk_02.spr",
    "facility/drugstore/spr/i_shopdrk_03.spr",
    "facility/i_shop_icon01.spr",
    "facility/drugstore/spr/i_shopdrk_bg.spr",
    "facility/i_s_new01.spr",
};
static const FclShopSpritePackEntry sFclShopSpriteEntriesDrugstore[90] = // 006a82c0
{
    { 2, 0, 0, 0, 0 },
    { 4, 0, 0, 375, 14 },
    { 3, 0, 0, 0, 0 },
    { 0, 0, 11, -54, -31 },
    { 0, 0, 12, -54, -31 },
    { 0, 0, 13, -54, -31 },
    { 0, 0, 14, -54, -31 },
    { 0, 0, 19, -54, -1 },
    { 0, 0, 21, -54, -31 },
    { 0, 0, 22, -54, -31 },
    { 0, 0, 23, -54, -31 },
    { 0, 0, 24, -54, -31 },
    { 0, 0, 29, -54, -1 },
    { 0, 0, 15, -52, 0 },
    { 0, 0, 16, -52, 0 },
    { 0, 0, 17, -52, 0 },
    { 0, 0, 18, -52, 0 },
    { 0, 0, 25, -52, 0 },
    { 0, 0, 26, -52, 0 },
    { 0, 0, 27, -52, 0 },
    { 0, 0, 28, -52, 0 },
    { 0, 0, 30, -69, -33 },
    { 0, 0, 32, 43, -33 },
    { 0, 0, 31, -57, -33 },
    { 0, 0, 32, 43, -33 },
    { 0, 0, 72, 235, 360 },
    { 0, 0, 72, 266, 375 },
    { 0, 0, 71, 368, 361 },
    { 0, 0, 80, 30, 368 },
    { 0, 0, 81, 43, 384 },
    { 0, 0, 82, 401, 369 },
    { 0, 0, 84, 43, 383 },
    { 0, 0, 83, 401, 369 },
    { 0, 0, 91, 457, 27 },
    { 0, 0, 92, 466, 39 },
    { 0, 0, 101, -8, 0 },
    { 0, 0, 102, -4, 0 },
    { 0, 0, 103, 0, 0 },
    { 0, 0, 121, -22, -34 },
    { 0, 0, 122, 373, 1 },
    { 0, 0, 123, 0, 0 },
    { 0, 0, 124, 0, 0 },
    { 0, 0, 126, 0, 0 },
    { 0, 0, 127, 150, 0 },
    { 0, 0, 128, 22, 5 },
    { 0, 0, 131, 258, 7 },
    { 0, 0, 132, 258, 7 },
    { 0, 0, 133, 317, 8 },
    { 0, 0, 134, 426, -6 },
    { 0, 0, 135, 426, -6 },
    { 0, 0, 136, 384, 11 },
    { 0, 0, 137, 384, 11 },
    { 0, 0, 181, 415, 117 },
    { 0, 0, 182, 440, 96 },
    { 0, 0, 183, 440, 135 },
    { 0, 0, 184, 476, 84 },
    { 0, 0, 191, 0, 0 },
    { 0, 0, 192, 80, 0 },
    { 0, 0, 211, 1, 29 },
    { 0, 0, 210, 232, 29 },
    { 0, 0, 212, 6, 30 },
    { 0, 0, 213, 89, 37 },
    { 0, 0, 221, 53, 6 },
    { 0, 0, 222, 53, 6 },
    { 0, 0, 223, 0, 0 },
    { 0, 0, 224, 0, 0 },
    { 0, 0, 225, 0, 0 },
    { 0, 0, 226, 0, 0 },
    { 0, 0, 227, 0, 0 },
    { 0, 0, 228, 6, 6 },
    { 0, 0, 229, 6, 6 },
    { 0, 0, 231, 54, 25 },
    { 0, 0, 230, 54, 25 },
    { 0, 0, 233, 4, 4 },
    { 0, 0, 238, 4, 4 },
    { 0, 0, 243, 39, 46 },
    { 0 },
    { 0 },
    { 0, 0, 1, 0, 0 },
    { 0, 0, 2, 0, 0 },
    { 0, 0, 3, 0, 0 },
    { 0 },
    { 0, 0, 1, 49, 331 },
    { 0, 0, 2, 4, 4 },
    { 0, 0, 3, 91, 75 },
    { 0, 0, 4, 170, 85 },
    { 1, 0, 0, 0, 0 },
    { 1, 0, 1, 86, 17 },
    { 1, 0, 2, 165, 0 },
    { 1, 0, 3, 209, 17 },
};
static const char *const sFclShopSpriteNamesCompany[3] = // 006a7918
{
    "facility/company/spr/i_shopkou02.spr",
    "facility/company/spr/i_shopkou03.spr",
    "facility/i_shop_icon01.spr",
};
static const FclShopSpritePackEntry sFclShopSpriteEntriesCompany[52] = // 006a8590
{
    { 2, 0, 0, 0, 0 },
    { 0, 0, 11, -54, -35 },
    { 0, 0, 13, -54, -35 },
    { 0, 0, 14, -54, -35 },
    { 0, 0, 19, -54, 0 },
    { 0, 0, 21, -54, -35 },
    { 0, 0, 23, -54, -35 },
    { 0, 0, 24, -54, -35 },
    { 0, 0, 29, -54, 0 },
    { 0, 0, 15, -48, 0 },
    { 0, 0, 17, -37, 0 },
    { 0, 0, 18, -17, 0 },
    { 0, 0, 25, -48, 0 },
    { 0, 0, 27, -37, 0 },
    { 0, 0, 28, -17, 0 },
    { 0, 0, 80, 268, 394 },
    { 0, 0, 81, 374, 374 },
    { 0, 0, 82, 374, 374 },
    { 0, 0, 91, 457, 27 },
    { 0, 0, 92, 466, 39 },
    { 0, 0, 101, 0, 0 },
    { 0, 0, 102, 0, 0 },
    { 0, 0, 121, -21, -25 },
    { 0, 0, 122, 367, 1 },
    { 0, 0, 123, 0, 0 },
    { 0, 0, 124, 0, 0 },
    { 0, 0, 126, 0, 0 },
    { 0, 0, 128, 150, 0 },
    { 0, 0, 127, 22, 5 },
    { 0, 0, 181, 415, 117 },
    { 0, 0, 182, 440, 96 },
    { 0, 0, 183, 440, 135 },
    { 0, 0, 184, 476, 84 },
    { 0, 0, 131, 265, 5 },
    { 0, 0, 132, 265, 5 },
    { 0, 0, 0, 493, 188 },
    { 0, 0, 1, 495, 188 },
    { 0, 0, 2, 493, 270 },
    { 0, 0, 3, 459, 332 },
    { 0, 0, 4, 460, 186 },
    { 1, 0, 0, 0, 0 },
    { 1, 0, 1, 0, 0 },
    { 1, 0, 2, 0, 0 },
    { 1, 0, 3, 0, 0 },
    { 1, 0, 4, 0, 0 },
    { 1, 0, 7, 0, 0 },
    { 1, 0, 8, 0, 0 },
    { 1, 0, 9, 0, 0 },
    { 1, 0, 10, 0, 0 },
    { 1, 0, 14, 0, 0 },
    { 1, 0, 15, 0, 0 },
    { 1, 0, 16, 0, 0 },
};
static const char *const sFclShopSpriteNamesAntique[6] = // 006a79e0
{
    "facility/antique/spr/i_shopkot_01.spr",
    "facility/antique/spr/i_shop_arcana.spr",
    "facility/i_shop_icon01.spr",
    "facility/i_shop_icon02.spr",
    "facility/antique/spr/i_shopkot_bg.spr",
    "facility/i_s_new01.spr",
};
static const FclShopSpritePackEntry sFclShopSpriteEntriesAntique[250] = // 006a8730
{
    { 2, 0, 0, 0, 0 },
    { 5, 0, 0, 375, 14 },
    { 4, 0, 0, 0, 0 },
    { 1, 0, 0, 0, 0 },
    { 3, 0, 0, 0, 0 },
    { 0, 0, 170, 0, 0 },
    { 0, 0, 232, 0, 0 },
    { 0, 0, 243, 0, 0 },
    { 0, 0, 255, 0, 0 },
    { 0, 0, 34, -50, -34 },
    { 0, 0, 11, -50, -34 },
    { 0, 0, 35, -50, -34 },
    { 0, 0, 35, -50, -34 },
    { 0, 0, 13, -50, -34 },
    { 0, 0, 14, -50, -34 },
    { 0, 0, 19, -50, 0 },
    { 0, 0, 36, -50, -34 },
    { 0, 0, 21, -50, -34 },
    { 0, 0, 37, -50, -34 },
    { 0, 0, 37, -50, -34 },
    { 0, 0, 23, -50, -34 },
    { 0, 0, 24, -50, -34 },
    { 0, 0, 29, -50, 0 },
    { 0, 0, 39, -48, 0 },
    { 0, 0, 15, -24, 0 },
    { 0, 0, 41, -25, 0 },
    { 0, 0, 42, -46, 0 },
    { 0, 0, 17, -37, 0 },
    { 0, 0, 18, -39, 0 },
    { 0, 0, 43, -48, 0 },
    { 0, 0, 25, -24, 0 },
    { 0, 0, 45, -25, 0 },
    { 0, 0, 46, -46, 0 },
    { 0, 0, 27, -37, 0 },
    { 0, 0, 28, -39, 0 },
    { 0, 0, 276, 0, 0 },
    { 0, 0, 277, 149, 9 },
    { 0, 0, 312, 182, 59 },
    { 0, 0, 313, 182, 59 },
    { 0, 0, 279, 337, 36 },
    { 0, 0, 280, 308, 52 },
    { 0, 0, 120, 49, 38 },
    { 0, 0, 117, 43, 37 },
    { 0, 0, 283, 30, 5 },
    { 0, 0, 315, 52, 31 },
    { 0, 0, 282, 54, 24 },
    { 0, 0, 315, 79, 31 },
    { 0, 0, 281, 12, 11 },
    { 0, 0, 315, 32, 31 },
    { 0, 0, 79, 299, 49 },
    { 0, 0, 290, 71, 11 },
    { 0, 0, 288, 273, 31 },
    { 0, 0, 280, 456, 38 },
    { 0, 0, 289, 160, 85 },
    { 0, 0, 314, 456, 45 },
    { 0, 0, 314, 294, 81 },
    { 0, 0, 79, 454, 49 },
    { 0, 0, 286, 81, 17 },
    { 0, 0, 287, 427, 35 },
    { 0, 0, 291, 577, 41 },
    { 0, 0, 314, 586, 45 },
    { 0, 0, 314, 447, 81 },
    { 0, 0, 79, 461, 48 },
    { 0, 0, 286, 81, 17 },
    { 0, 0, 284, 433, 28 },
    { 0, 0, 314, 456, 45 },
    { 0, 0, 314, 452, 81 },
    { 0, 0, 79, 461, 48 },
    { 0, 0, 285, 81, 7 },
    { 0, 0, 284, 433, 28 },
    { 0, 0, 314, 456, 45 },
    { 0, 0, 314, 452, 81 },
    { 0, 0, 78, 611, 360 },
    { 0, 0, 80, 420, 365 },
    { 0, 0, 81, 67, 53 },
    { 0, 0, 85, 63, 52 },
    { 0, 0, 84, 63, 53 },
    { 0, 0, 82, 63, 52 },
    { 0, 0, 83, 60, 52 },
    { 0, 0, 73, -58, -41 },
    { 0, 0, 76, 535, -41 },
    { 0, 0, 74, -58, -41 },
    { 0, 0, 76, 437, -41 },
    { 0, 0, 75, -58, -41 },
    { 0, 0, 76, 339, -41 },
    { 0, 0, 91, 457, 27 },
    { 0, 0, 92, 466, 39 },
    { 0, 0, 101, 0, 0 },
    { 0, 0, 102, 0, 0 },
    { 0, 0, 103, 0, 0 },
    { 0, 0, 320, 0, 0 },
    { 0, 0, 321, 0, 0 },
    { 0, 0, 322, 0, 0 },
    { 0, 0, 323, 0, 0 },
    { 0, 0, 264, 0, 0 },
    { 0, 0, 265, 0, 0 },
    { 0, 0, 266, 0, 0 },
    { 0, 0, 324, 0, 0 },
    { 0, 0, 325, 0, 0 },
    { 0, 0, 323, 0, 0 },
    { 0, 0, 269, 0, 0 },
    { 0, 0, 268, 0, 0 },
    { 0, 0, 271, 0, 0 },
    { 0, 0, 270, 0, 0 },
    { 0, 0, 8, -66, 254 },
    { 0, 0, 327, 0, 50 },
    { 0, 0, 328, 241, 0 },
    { 0, 0, 329, 283, 134 },
    { 0, 0, 49, -19, -17 },
    { 0, 0, 50, 289, -17 },
    { 0, 0, 121, 373, 1 },
    { 0, 0, 114, 259, 1 },
    { 0, 0, 130, -19, 11 },
    { 0, 0, 123, -19, 4 },
    { 0, 0, 55, 215, 195 },
    { 0, 0, 56, 296, 192 },
    { 0, 0, 298, 12, 244 },
    { 0, 0, 69, 0, 0 },
    { 0, 0, 70, 242, 0 },
    { 0, 0, 191, 17, 7 },
    { 0, 0, 189, 111, 9 },
    { 0, 0, 160, 0, 35 },
    { 0, 0, 161, 185, 35 },
    { 0, 0, 213, 17, 42 },
    { 0, 0, 214, 17, 69 },
    { 0, 0, 217, 111, 9 },
    { 0, 0, 212, 149, 17 },
    { 0, 0, 57, 217, 195 },
    { 0, 0, 60, 529, 195 },
    { 0, 0, 299, 479, 135 },
    { 0, 0, 315, 499, 162 },
    { 0, 0, 129, -9, -15 },
    { 0, 0, 123, -9, -17 },
    { 1, 0, 50, 0, 0 },
    { 1, 0, 51, 100, 0 },
    { 0, 0, 97, 299, 13 },
    { 0, 0, 113, 582, -2 },
    { 0, 0, 95, 116, 26 },
    { 0, 0, 301, 0, 0 },
    { 0, 0, 302, 211, -23 },
    { 0, 0, 303, 323, 4 },
    { 0, 0, 109, 0, 0 },
    { 0, 0, 106, 111, 2 },
    { 0, 0, 106, 228, 2 },
    { 0, 0, 108, 156, 0 },
    { 0, 0, 107, 297, 0 },
    { 0, 0, 71, 358, -9 },
    { 0, 0, 293, 0, 0 },
    { 0, 0, 294, 234, 51 },
    { 0, 0, 116, 47, 77 },
    { 0, 0, 295, 0, 0 },
    { 0, 0, 296, 188, 20 },
    { 0, 0, 115, 44, 26 },
    { 0, 0, 304, 0, 0 },
    { 0, 0, 305, 231, -5 },
    { 0, 0, 111, 8, 4 },
    { 0, 0, 112, 52, 4 },
    { 0, 0, 51, -9, -21 },
    { 0, 0, 52, 619, -21 },
    { 0, 0, 7, 237, -9 },
    { 0, 0, 273, -36, 299 },
    { 0, 0, 307, 0, 0 },
    { 0, 0, 308, 239, 49 },
    { 0, 0, 110, 92, 55 },
    { 0, 0, 220, 0, 0 },
    { 0, 0, 222, 253, 0 },
    { 0, 0, 309, 0, 0 },
    { 0, 0, 310, 163, 10 },
    { 0, 0, 105, 25, 16 },
    { 0, 0, 221, 0, 0 },
    { 0, 0, 222, 274, 0 },
    { 0, 0, 93, 16, 35 },
    { 0, 0, 97, 84, 38 },
    { 0, 0, 94, 17, 17 },
    { 0, 0, 94, 177, 17 },
    { 0, 0, 165, 0, 0 },
    { 0, 0, 166, 401, 0 },
    { 0, 0, 162, 0, 0 },
    { 0, 0, 211, 9, 6 },
    { 0, 0, 213, 9, 34 },
    { 0, 0, 214, 9, 62 },
    { 0, 0, 217, 95, 9 },
    { 0, 0, 218, 160, 11 },
    { 0, 0, 212, 124, 15 },
    { 0, 0, 58, 0, 0 },
    { 0, 0, 60, 317, 0 },
    { 0, 0, 225, 0, 0 },
    { 0, 0, 226, 89, 45 },
    { 0, 0, 227, 20, 50 },
    { 0, 0, 228, 63, 85 },
    { 0, 0, 229, 144, 90 },
    { 0, 0, 230, 98, 114 },
    { 0, 0, 231, 142, 114 },
    { 0, 0, 61, -19, -14 },
    { 0, 0, 54, 410, -14 },
    { 0, 0, 122, -19, -11 },
    { 0, 0, 124, 153, 143 },
    { 0, 0, 128, -87, 129 },
    { 0, 0, 127, 20, 145 },
    { 0, 0, 163, 0, 0 },
    { 0, 0, 164, 236, 0 },
    { 0, 0, 211, 10, 6 },
    { 0, 0, 215, 11, 6 },
    { 0, 0, 216, 11, 34 },
    { 0, 0, 59, 255, 237 },
    { 0, 0, 60, 560, 237 },
    { 0, 0, 212, 137, 15 },
    { 0, 0, 53, -19, -17 },
    { 0, 0, 54, 289, -17 },
    { 0, 0, 122, -19, -11 },
    { 0, 0, 65, 300, 88 },
    { 0, 0, 67, 296, 151 },
    { 0, 0, 66, 277, 154 },
    { 0, 0, 63, 279, 154 },
    { 0, 0, 64, 556, 89 },
    { 0, 0, 300, -7, 192 },
    { 0, 0, 125, 394, 150 },
    { 0, 0, 126, 494, 150 },
    { 0, 0, 127, 407, 154 },
    { 0, 0, 158, 0, 0 },
    { 0, 0, 159, 347, 16 },
    { 0, 0, 132, 33, 20 },
    { 0, 0, 134, 291, 27 },
    { 0, 0, 133, 313, 20 },
    { 0, 0, 136, 374, 27 },
    { 0, 0, 127, 397, 23 },
    { 0, 0, 138, 28, 20 },
    { 0, 0, 135, 263, 45 },
    { 0, 0, 136, 346, 41 },
    { 0, 0, 158, 0, 0 },
    { 0, 0, 167, 340, 16 },
    { 0, 0, 131, 45, 20 },
    { 0, 0, 134, 291, 25 },
    { 0, 0, 133, 309, 20 },
    { 0, 0, 136, 367, 27 },
    { 0, 0, 127, 390, 23 },
    { 0, 0, 137, 34, 21 },
    { 0, 0, 135, 257, 46 },
    { 0, 0, 136, 333, 42 },
    { 0, 0, 331, 256, 73 },
    { 0, 0, 332, 411, 49 },
    { 0, 0, 0, 20, 242 },
    { 0, 0, 1, 85, 294 },
    { 0, 0, 2, 143, 327 },
    { 0, 0, 3, 15, 237 },
    { 0, 0, 4, 80, 289 },
    { 0, 0, 5, 138, 322 },
    { 0, 0, 9, 0, 0 },
    { 0, 0, 87, 0, 0 },
    { 0, 0, 88, 317, 0 },
};
static const char *const sFclShopSpriteNamesCombine[5] = // 006a7ad0
{
    "facility/combine/spr/i_gattai01.spr",
    "facility/combine/spr/i_gattai_arcana01.spr",
    "facility/combine/spr/i_gattai_menu01.spr",
    "facility/i_gattai_back01.spr",
    "facility/i_gattai_bust01.spr",
};
static const FclShopSpritePackEntry sFclShopSpriteEntriesCombine[97] = // 006a8f00
{
    { 2, 0, 0, 0, 394 },
    { 2, 0, 1, 410, 5 },
    { 2, 0, 3, -38, 0 },
    { 2, 0, 5, -34, 0 },
    { 2, 0, 6, 0, 0 },
    { 2, 0, 21, -29, 79 },
    { 2, 0, 22, -50, 96 },
    { 2, 0, 36, -50, 113 },
    { 0 },
    { 0, 0, 1, 0, 0 },
    { 0, 0, 2, 0, 0 },
    { 0, 0, 4, 62, 6 },
    { 2, 0, 39, 28, 6 },
    { 0, 0, 9, 64, 19 },
    { 0, 0, 5, 342, 15 },
    { 0, 0, 21, 397, 23 },
    { 0, 0, 18, 417, 25 },
    { 0, 0, 23, 507, 23 },
    { 0, 0, 19, 527, 25 },
    { 0, 0, 17, 556, 53 },
    { 0, 0, 17, 283, 53 },
    { 0, 0, 6, 317, 64 },
    { 0, 0, 15, 28, 50 },
    { 0, 0, 51, 64, 48 },
    { 1, 0, 0, 64, 48 },
    { 0, 0, 7, 0, 0 },
    { 0, 0, 34, 12, 98 },
    { 1, 0, 45, 34, 98 },
    { 1, 0, 46, 153, 98 },
    { 1, 0, 47, 221, 98 },
    { 1, 0, 48, 130, 102 },
    { 1, 0, 48, 242, 102 },
    { 0, 0, 35, 354, 98 },
    { 1, 0, 55, 351, 98 },
    { 0, 0, 49, 12, 122 },
    { 0, 0, 72, 12, 122 },
    { 1, 0, 55, 19, 122 },
    { 1, 0, 0, 44, 122 },
    { 1, 0, 80, 44, 122 },
    { 0, 0, 29, 118, 124 },
    { 0, 0, 31, 291, 127 },
    { 0, 0, 40, 112, 141 },
    { 0, 0, 21, 354, 123 },
    { 0, 0, 23, 354, 123 },
    { 0, 0, 25, 354, 123 },
    { 0, 0, 26, 354, 123 },
    { 0, 0, 27, 0, 0 },
    { 0, 0, 58, 4, 112 },
    { 0, 0, 59, 514, 112 },
    { 0, 0, 60, 113, 122 },
    { 0, 0, 36, 337, 98 },
    { 1, 0, 53, 349, 102 },
    { 1, 0, 49, 428, 98 },
    { 1, 0, 48, 394, 102 },
    { 1, 0, 48, 528, 102 },
    { 0, 0, 41, 337, 121 },
    { 0, 0, 51, 338, 122 },
    { 1, 0, 0, 338, 122 },
    { 0, 0, 40, 406, 141 },
    { 0, 0, 61, 526, 112 },
    { 0, 0, 60, 407, 122 },
    { 0, 0, 62, 4, 112 },
    { 0, 0, 63, 235, 112 },
    { 0, 0, 37, 334, 98 },
    { 0, 0, 39, 426, 73 },
    { 0, 0, 69, 304, 102 },
    { 1, 0, 45, 330, 98 },
    { 1, 0, 46, 449, 98 },
    { 1, 0, 47, 517, 98 },
    { 1, 0, 48, 426, 102 },
    { 1, 0, 48, 538, 102 },
    { 0, 0, 36, 12, 98 },
    { 0, 0, 38, 12, 73 },
    { 1, 0, 50, 10, 98 },
    { 1, 0, 51, 129, 98 },
    { 1, 0, 52, 197, 98 },
    { 1, 0, 48, 106, 102 },
    { 1, 0, 48, 218, 102 },
    { 0, 0, 43, 299, 120 },
    { 0, 0, 44, 299, 374 },
    { 0, 0, 47, 299, 122 },
    { 0, 0, 64, 4, 114 },
    { 0, 0, 65, 198, 114 },
    { 0, 0, 60, 82, 122 },
    { 0, 0, 4, 80, 21 },
    { 2, 0, 44, 28, 21 },
    { 0, 0, 13, 64, 34 },
    { 0, 0, 70, 0, 0 },
    { 0, 0, 53, 25, 81 },
    { 0, 0, 55, 41, 81 },
    { 0, 0, 45, 374, 82 },
    { 0, 0, 46, 374, 239 },
    { 0, 0, 47, 0, 0 },
    { 0, 0, 66, 19, 75 },
    { 0, 0, 67, 266, 75 },
    { 3, 0, 0, 0, 0 },
    { 4, 0, 0, 256, 0 },
};
static const char *const sFclShopSpriteNamesElevatorGirl[8] = // 006a7c00
{
    "facility/elevatorgirl/spr/i_elega01.spr",
    "facility/elevatorgirl/spr/i_elega02.spr",
    "facility/elevatorgirl/spr/i_elega03.spr",
    "facility/elevatorgirl/spr/i_elega04.spr",
    "facility/i_shop_icon01.spr",
    "facility/i_gattai_back01.spr",
    "facility/elevatorgirl/spr/i_elega05.spr",
    "facility/i_gattai_bust02.spr",
};
static const FclShopSpritePackEntry sFclShopSpriteEntriesElevatorGirl[167] = // 006a9210
{
    { 4, 0, 0, 0, 0 },
    { 0 },
    { 0, 0, 8, 0, 7 },
    { 0, 0, 12, 344, 8 },
    { 1, 0, 0, 380, 14 },
    { 1, 0, 10, 385, 12 },
    { 1, 0, 11, 385, 12 },
    { 1, 0, 12, 385, 12 },
    { 1, 0, 13, 385, 12 },
    { 1, 0, 14, 385, 12 },
    { 1, 0, 15, 385, 12 },
    { 1, 0, 16, 385, 12 },
    { 1, 0, 17, 385, 12 },
    { 1, 0, 18, 385, 12 },
    { 1, 0, 26, 450, 28 },
    { 1, 0, 19, 495, 26 },
    { 0, 0, 9, -25, 43 },
    { 0, 0, 15, 21, 20 },
    { 0, 0, 10, 45, 7 },
    { 0, 0, 16, 21, 18 },
    { 2, 0, 0, 25, 91 },
    { 2, 0, 2, 41, 91 },
    { 2, 0, 4, 19, 85 },
    { 2, 0, 5, 266, 85 },
    { 0, 0, 7, 374, 82 },
    { 0, 0, 5, 374, 239 },
    { 0, 0, 6, 0, 0 },
    { 0, 0, 1, 0, 0 },
    { 0, 0, 10, 57, 7 },
    { 0, 0, 17, 21, 18 },
    { 0, 0, 25, 0, 0 },
    { 0, 0, 26, 0, 0 },
    { 0, 0, 27, 0, 0 },
    { 0, 0, 28, 0, 0 },
    { 2, 0, 8, 14, 75 },
    { 0, 0, 35, 16, 78 },
    { 0, 0, 36, 231, 78 },
    { 0, 0, 37, 487, 78 },
    { 0, 0, 38, 562, 78 },
    { 0, 0, 39, 75, 78 },
    { 0, 0, 39, 330, 78 },
    { 0, 0, 3, 617, 99 },
    { 0, 0, 5, 617, 210 },
    { 0, 0, 6, 0, 0 },
    { 2, 0, 14, 14, 99 },
    { 2, 0, 15, 14, 99 },
    { 2, 0, 16, 14, 99 },
    { 2, 0, 17, 14, 99 },
    { 2, 0, 18, 14, 99 },
    { 2, 0, 18, 14, 99 },
    { 2, 0, 89, 14, 99 },
    { 2, 0, 89, 14, 99 },
    { 2, 0, 19, 44, 99 },
    { 2, 0, 20, 44, 99 },
    { 2, 0, 21, 44, 99 },
    { 2, 0, 22, 44, 99 },
    { 2, 0, 23, 44, 99 },
    { 2, 0, 23, 44, 99 },
    { 2, 0, 90, 44, 99 },
    { 2, 0, 90, 44, 99 },
    { 2, 0, 33, 505, 113 },
    { 2, 0, 34, 505, 113 },
    { 2, 0, 35, 505, 113 },
    { 2, 0, 36, 505, 113 },
    { 2, 0, 37, 505, 113 },
    { 2, 0, 37, 505, 113 },
    { 2, 0, 94, 505, 113 },
    { 2, 0, 94, 505, 113 },
    { 2, 0, 24, 549, 108 },
    { 2, 0, 26, 549, 108 },
    { 2, 0, 28, 549, 108 },
    { 2, 0, 30, 549, 108 },
    { 2, 0, 25, 549, 108 },
    { 2, 0, 27, 549, 108 },
    { 2, 0, 29, 549, 108 },
    { 2, 0, 31, 549, 108 },
    { 2, 0, 10, -2, 95 },
    { 2, 0, 95, -2, 95 },
    { 2, 0, 9, 463, 104 },
    { 2, 0, 11, 10, 98 },
    { 2, 0, 12, 510, 98 },
    { 2, 0, 38, 14, 294 },
    { 2, 0, 39, 612, 294 },
    { 2, 0, 41, 59, 382 },
    { 2, 0, 43, 0, 388 },
    { 2, 0, 40, 396, 381 },
    { 2, 0, 42, 408, 382 },
    { 2, 0, 44, 493, 383 },
    { 2, 0, 87, 0, 382 },
    { 2, 0, 73, 489, 109 },
    { 2, 0, 74, 489, 109 },
    { 2, 0, 75, 489, 109 },
    { 2, 0, 76, 489, 109 },
    { 2, 0, 77, 489, 109 },
    { 2, 0, 77, 489, 109 },
    { 2, 0, 92, 489, 109 },
    { 2, 0, 92, 489, 109 },
    { 2, 0, 78, 489, 109 },
    { 2, 0, 79, 489, 109 },
    { 2, 0, 80, 489, 109 },
    { 2, 0, 81, 489, 109 },
    { 2, 0, 82, 489, 109 },
    { 2, 0, 82, 489, 109 },
    { 2, 0, 93, 489, 109 },
    { 2, 0, 93, 489, 109 },
    { 0, 0, 10, 72, 7 },
    { 0, 0, 18, 21, 18 },
    { 0, 0, 9, 17, 7 },
    { 0, 0, 19, 21, 20 },
    { 0, 0, 29, 0, 0 },
    { 0, 0, 30, 0, 0 },
    { 0, 0, 12, 336, 8 },
    { 2, 0, 50, 372, 17 },
    { 2, 0, 51, 598, 24 },
    { 6, 0, 13, 0, 0 },
    { 6, 0, 14, 0, 0 },
    { 6, 0, 2, 353, 9 },
    { 0, 0, 11, 237, 366 },
    { 0, 0, 20, 291, 365 },
    { 3, 0, 55, 597, 370 },
    { 3, 0, 45, 584, 353 },
    { 2, 0, 53, 31, 74 },
    { 2, 0, 55, 282, 74 },
    { 2, 0, 57, 335, 74 },
    { 2, 0, 59, 586, 74 },
    { 3, 0, 65, 43, 77 },
    { 3, 0, 66, 527, 77 },
    { 3, 0, 63, 189, 77 },
    { 3, 0, 64, 342, 77 },
    { 2, 0, 62, 81, 104 },
    { 2, 0, 63, 510, 104 },
    { 3, 0, 57, 84, 104 },
    { 3, 0, 58, 199, 104 },
    { 3, 0, 59, 267, 104 },
    { 3, 0, 60, 422, 104 },
    { 3, 0, 61, 176, 108 },
    { 3, 0, 61, 288, 108 },
    { 3, 0, 62, 400, 108 },
    { 0, 0, 4, 530, 126 },
    { 0, 0, 5, 530, 284 },
    { 0, 0, 6, 0, 0 },
    { 2, 0, 64, 89, 128 },
    { 3, 0, 0, 89, 128 },
    { 2, 0, 66, 158, 148 },
    { 2, 0, 67, 387, 148 },
    { 2, 0, 68, 74, 148 },
    { 2, 0, 70, 81, 119 },
    { 2, 0, 71, 427, 119 },
    { 2, 0, 69, 158, 128 },
    { 0, 0, 9, 17, 7 },
    { 0, 0, 21, 21, 20 },
    { 0, 0, 12, 478, 8 },
    { 0, 0, 31, 510, 18 },
    { 2, 0, 84, 81, 104 },
    { 2, 0, 86, 158, 128 },
    { 2, 0, 85, 285, 119 },
    { 5, 0, 0, 0, 0 },
    { 3, 0, 0, 0, 0 },
    { 6, 0, 3, 349, 75 },
    { 6, 0, 4, 423, 75 },
    { 6, 0, 5, 349, 113 },
    { 6, 0, 6, 558, 113 },
    { 6, 0, 7, 349, 147 },
    { 6, 0, 8, 558, 147 },
    { 6, 0, 9, 349, 372 },
    { 6, 0, 10, 558, 372 },
    { 7, 0, 0, 256, 0 },
};
static const FclShopSpritePackFile sFclShopSpritePackFiles[9] = // 006a9930
{
    { sFclShopSpriteNamesWeapon, 5, sFclShopSpriteEntriesWeapon, 105 },
    { sFclShopSpriteNamesAccessory, 7, sFclShopSpriteEntriesAccessory, 99 },
    { sFclShopSpriteNamesDrugstore, 5, sFclShopSpriteEntriesDrugstore, 90 },
    { sFclShopSpriteNamesCompany, 3, sFclShopSpriteEntriesCompany, 52 },
    { sFclShopSpriteNamesAntique, 6, sFclShopSpriteEntriesAntique, 250 },
    { sFclShopSpriteNamesAccessory, 7, sFclShopSpriteEntriesAccessory, 99 },
    { sFclShopSpriteNamesAccessory, 7, sFclShopSpriteEntriesAccessory, 99 },
    { sFclShopSpriteNamesCombine, 5, sFclShopSpriteEntriesCombine, 97 },
    { sFclShopSpriteNamesElevatorGirl, 8, sFclShopSpriteEntriesElevatorGirl, 167 },
};
/* Each 0x24-byte NmNodeDesc template starts with create/destroy/update/draw targets (params[0..3]), then
 * work size and key name. Work sizes: LOAD (node 16) 0x60, BG (13) 0xc, ROOT (1) 0x14, BUY (2) 0xe8.
 * FclShopRootWork declares pad_14, one word beyond ROOT's 0x14 work area; fclShop*.c never touches it. */
/* See docs/bindings.md for creator IDs and hooks. Init runs during creation; BUY can finish by object mask 8
 * or work+4 mask 1. */
extern const NmNodeDesc sFclShopLoadNodeDesc;
extern const NmNodeDesc sFclShopBuyNodeDesc;
extern const NmNodeDesc sFclShopSellNodeDesc;
extern const NmNodeDesc sFclShopArmsCombineNodeDesc;
extern const NmNodeDesc sFclShopTradeNodeDesc;
extern const NmNodeDesc sFclShopQuestNodeDesc;
extern const NmNodeDesc sFclShopQuestCancelNodeDesc;
extern const NmNodeDesc sFclShopBookNodeDesc;
extern const NmNodeDesc sFclShopBookRegistNodeDesc;
extern const NmNodeDesc sFclShopHelpNodeDesc;
extern const NmNodeDesc sFclShopRootNodeDesc;
extern const NmNodeDesc sFclShopTalkNodeDesc;
extern const NmNodeDesc sFclShopMoneyNodeDesc;
extern const NmNodeDesc sFclShopSubtitleNodeDesc;
extern const NmNodeDesc sFclShopBgNodeDesc;

















#undef auStack_f0
#undef auStack_d0
#undef apuStack_b0
#undef auStack_60
#undef uStack_48
#undef uStack_44
#undef uStack_40
#undef uStack_38
#undef uStack_34
#undef uStack_30
#undef uStack_2c
#undef uStack_28
#undef uStack_20
#undef uStack_1c
#undef uStack_18
#undef uStack_10
#undef uStack_c
#undef uStack_8



// FUN_003E0700
void fclShopStart(s32 mode)
{
    u32 arg = (u32)mode;

    switch (mode) {
    case FCL_SHOP_POLICE_BOX:
    case FCL_SHOP_BE_BLUE_V:
    case FCL_SHOP_PHARMACY:
    case FCL_SHOP_ANTIQUES:
        adminiChangeSeq(ADMINI_SEQ_FACILITY, &arg, 4, 0);
        break;
    default:
        fclShopCreateTasks(mode);
        break;
    }
}

// FUN_003E0780
void fclShopCreateTasks(u32 mode)
{
    FclShopMain* main;
    KwlnTask* task;

    fclShopCreateContext(mode);
    main = nmSeqGetExtra(gFclShopContext);
    task = kwlnTaskCreate(NULL, fclShopTaskName, KWLN_PRIO_GAME_ROOT_BASE, fclShopUpdateTask, NULL, NULL);
    main->task = task;
    task = kwlnTaskCreate(task, "fclShopDraw", KWLN_PRIO_ETC_DRAW_MINUS_9, fclShopUpdateDrawTask, NULL, NULL);
    kwlnTaskCreate(task, "fclShopDraw2", KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11, fclShopUpdateDraw2Task, NULL, NULL);
}

// FUN_003E0830
void* fclShopUpdateTask(KwlnTask *task)
{
    if (fclShopUpdateContext() != 0) {
        return KWLNTASK_STOP;
    }
    return 0;
}

// FUN_003E0870
void* fclShopUpdateDrawTask(KwlnTask *task)
{
    FclShopMain* main = (FclShopMain*)nmSeqGetExtra(gFclShopContext);

    fclShopDrawContext();
    main->flags |= FCL_SHOP_MAIN_PANEL_DRAW_PASS;
    fclPanelStreamForEach(main->result, fclShopDrawScreenPanel, 0);
    main->flags &= ~(u32)FCL_SHOP_MAIN_PANEL_DRAW_PASS;
    return 0;
}

// FUN_003E08E0
void* fclShopUpdateDraw2Task(KwlnTask *task)
{
    FclShopMain* main = (FclShopMain*)nmSeqGetExtra(gFclShopContext);

    fclPanelStreamForEach(main->result, fclShopDrawScreenPanel, 0);
    return 0;
}

// FUN_003E0920


u32 fclShopScriptWaitCheck(void)



{

  return fclShopIsActive();

}

// FUN_003E0940
NmContext *fclShopGetContext(void)
{
    return gFclShopContext;

}

/* measured: default nd 16 -> nd 0 with opt_common_subs off. */
#pragma push
#pragma opt_common_subs off
// FUN_003E0950
void fclShopCreateContext(s32 mode)
{
    FclShopMain* main;

    if (gFclShopContext != 0) {
        return;
    }
    gFclShopContext = nmSeqAllocContext(fclShopUpdateSequence, 0x9c);
    main = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
    main->mode = mode;
    main->result = fclPanelStreamCreate(main);
    main->state = 1;
    printf("[%s:%d]", "fclShop.c", 0x1a9);
    printf("SHOP TYPE%d\n", mode);
    H_Dbprt_FmtLog("SHOP TYPE%d\n", mode);
}
#pragma pop
#pragma opt_common_subs reset

/* opt_loop_invariants on hoists the request-slot base, giving retail's base + i*8 + 0x60 order; measured: off nd58 -> on nd0. */
#pragma opt_loop_invariants on
/* Releases a shop's scene, message handles, CDVD requests and panel stream. */
// FUN_003E0A10
void fclShopReleaseResources(NmContext* ctx)
{
    FclShopMain* main;
    s32 i;

    main = (FclShopMain*)nmSeqGetExtra(ctx);
    if (datGetFlag(FLG_COMPANY_SHOP_HIDE_DATE) == 1) {
        datSetFlag(FLG_HIDE_DATE_HUD, 0);
    }
    fclSpritePackDestroy();
    switch (main->mode) {
    case FCL_SHOP_POLICE_BOX:
    case FCL_SHOP_BE_BLUE_V:
    case FCL_SHOP_PHARMACY:
    case FCL_SHOP_ANTIQUES:
        MT_Scene_Destroy();
        break;
    case FCL_SHOP_ELIZABETH:
        nmMesWindowReleaseHandle(NM_HANDLE_QUEST_MESSAGES);
        nmMesWindowReleaseHandle(NM_HANDLE_PERSONA_MYTH);
        break;
    }
    fclDestroyMessage();
    if (main->cdvdHandle != 0) {
        H_Cdvd_Destroy(main->cdvdHandle);
        main->cdvdHandle = 0;
    } else {
        for (i = 0; i < 2; i++) {
            if (main->messageFiles[i].handle != 0) {
                H_Cdvd_Destroy(main->messageFiles[i].handle);
                main->messageFiles[i].handle = 0;
                main->messageFiles[i].data = NULL;
            }
        }
    }
    fclPanelStreamDestroy(main->result);
}
#pragma opt_loop_invariants reset



// FUN_003E0B70
void fclShopDestroy(void)
{
    if (gFclShopContext != 0) {
        fclShopReleaseResources(gFclShopContext);
        nmSeqDestroyContext(gFclShopContext);
    }
    gFclShopContext = 0;
}

// FUN_003E0BB0


u32 fclShopIsActive(void)



{

  return gFclShopContext != 0;

}

// FUN_003E0BC0
u32 fclShopUpdateContext(void)
{
    if (nmSeqUpdate(gFclShopContext) != 0) {
        fclShopReleaseResources(gFclShopContext);
        nmSeqDestroyContext(gFclShopContext);
        gFclShopContext = 0;
        return 1;
    }
    return 0;
}

/* The sentinel retains the node's current value for that axis. */
#define FCL_KEEP_AXIS (-32768)
#define FCL_SHOP_SLIDE_PAIR \
    {{value, 0, 200, 0, 0, 0, 0, 0, 0, 255, delay, 10}, \
     {value, 0, 0, 0, -30, 0, 0, 0, FCL_KEEP_AXIS, 0, delay, 4}}

/* 006A6B20: start/end motions for the 18 result slots. The local slot ID and
 * delay vary by command; the rest of each preset comes from the same table. */
#define FCL_SHOP_MOTION_TABLE \
    { \
        {{value, 0, 0, 0, 0, 0, 0, 0, 0, 255, delay, 10}, \
         {value, 0, 0, 0, 0, 0, 0, 0, FCL_KEEP_AXIS, 0, delay, 10}}, \
        {{value, 0, 32, 0, 0, 0, 0, 0, 0, 255, delay, 10}, \
         {value, 0, 0, 0, 0, 0, 0, 0, FCL_KEEP_AXIS, 0, delay, 5}}, \
        {{value, 0, 300, 0, 0, 0, 0, 0, 0, 255, delay, 10}, \
         {value, 0, 0, 0, 100, 0, 0, 0, FCL_KEEP_AXIS, 0, delay, 5}}, \
        {{value, 0, 300, 0, 0, 0, 0, 0, 0, 255, delay, 10}, \
         {value, 0, 0, 0, 100, 0, 0, 0, FCL_KEEP_AXIS, 0, delay, 5}}, \
        FCL_SHOP_SLIDE_PAIR, \
        FCL_SHOP_SLIDE_PAIR, \
        FCL_SHOP_SLIDE_PAIR, \
        FCL_SHOP_SLIDE_PAIR, \
        FCL_SHOP_SLIDE_PAIR, \
        FCL_SHOP_SLIDE_PAIR, \
        FCL_SHOP_SLIDE_PAIR, \
        FCL_SHOP_SLIDE_PAIR, \
        FCL_SHOP_SLIDE_PAIR, \
        FCL_SHOP_SLIDE_PAIR, \
        FCL_SHOP_SLIDE_PAIR, \
        FCL_SHOP_SLIDE_PAIR, \
        FCL_SHOP_SLIDE_PAIR, \
        {{value, 1040, 0, 0, 0, 0, 0, 0, 0, 255, delay, 10}, \
         {value, 0, 0, 0, 0, 0, 0, 0, FCL_KEEP_AXIS, 0, delay, 10}}, \
    }

#define FCL_SHOP_READ_MOTION(ID, SIDE, DELAY, MOTION) \
    FclPanelStream *stream = shop->result; \
    s16 delay = (DELAY); \
    s32 value = (ID); \
    FclShopResultPresets presets = FCL_SHOP_MOTION_TABLE; \
    memcpy(&(MOTION), &presets[(ID)][(SIDE)], sizeof(MOTION))

#define FCL_SHOP_APPLY_MOTION(ID, SIDE, DELAY, MOTION) \
    do { \
        FCL_SHOP_READ_MOTION(ID, SIDE, DELAY, MOTION); \
        fclPanelStreamApplyRecord(fclPanelStreamStartPanel(stream, (ID), (MOTION).extraSize), &(MOTION)); \
    } while (0)

/* Starts the enter (phase 0) or exit (phase 1) motion of one of the shop screen's 18 panel groups from the 18 x 2
 * preset table. */
// FUN_003E0C20
void fclShopPlayScreenPanel(FclShopMain *shop, u32 panel, u32 phase)
{
    /* Selected records stay live for the node update, independently of the
     * full local preset table in each phase arm. */
    FclPanelMotion motion0Start, motion0End;
    FclPanelMotion motion1Start, motion1End;
    FclPanelMotion motion2Start, motion2End, motion2EndNow;
    FclPanelMotion motion3Start, motion3End, motion3EndNow;
    FclPanelMotion motion4Start, motion4End;
    FclPanelMotion motion5Start, motion5End;
    FclPanelMotion motion6Start, motion6End;
    FclPanelMotion motion7Start, motion7End;
    FclPanelMotion motion8Start, motion8End;
    FclPanelMotion motion9Start, motion9End;
    FclPanelMotion motion10Start, motion10End;
    FclPanelMotion motion11Start, motion11End;
    FclPanelMotion motion12Start, motion12End;
    FclPanelMotion motion13Start, motion13End;
    FclPanelMotion motion14Start, motion14End;
    FclPanelMotion motion15Start, motion15End;
    FclPanelMotion motion16Start, motion16End;
    FclPanelMotion motion17Start, motion17End;

    switch (panel) {
    case 0:
        if (shop->mode == FCL_SHOP_SCHOOL_STORE) {
            return;
        }
        if (phase == 0) {
            FclPanelNode *node;
            FCL_SHOP_READ_MOTION(0, 0, 0, motion0Start);
            node = fclPanelStreamStartPanel(stream, 0, motion0Start.extraSize);
            nmListUnlinkNode(&stream->list->list, node->link);
            nmListInsertAfter(&stream->list->list, NULL, node->link);
            fclPanelStreamApplyRecord(node, &motion0Start);
            return;
        }
        if (phase == 1) {
            FclPanelNode *node;
            FCL_SHOP_READ_MOTION(0, 1, 0, motion0End);
            node = fclPanelStreamStartPanel(stream, 0, motion0End.extraSize);
            nmListUnlinkNode(&stream->list->list, node->link);
            nmListInsertAfter(&stream->list->list, NULL, node->link);
            fclPanelStreamApplyRecord(node, &motion0End);
            return;
        }
        break;
    case 1:
        if (phase == 0) {
            FCL_SHOP_APPLY_MOTION(1, 0, 0, motion1Start);
            return;
        }
        if (phase == 1) {
            FCL_SHOP_APPLY_MOTION(1, 1, 0, motion1End);
            return;
        }
        break;
    case FCL_PANEL_MONEY:
        if (phase == 0) {
            FCL_SHOP_APPLY_MOTION(2, 0, 0, motion2Start);
            return;
        }
        if (phase == 1) {
            FCL_SHOP_APPLY_MOTION(2, 1, 30, motion2End);
            return;
        }
        if (phase == FCL_PANEL_MOTION_END_NOW) {
            FCL_SHOP_APPLY_MOTION(2, 1, 0, motion2EndNow);
            return;
        }
        break;
    case FCL_PANEL_SUMMON_MONEY:
        if (phase == 0) {
            FCL_SHOP_APPLY_MOTION(3, 0, 0, motion3Start);
            return;
        }
        if (phase == 1) {
            FCL_SHOP_APPLY_MOTION(3, 1, 30, motion3End);
            return;
        }
        if (phase == FCL_PANEL_MOTION_END_NOW) {
            FCL_SHOP_APPLY_MOTION(3, 1, 0, motion3EndNow);
            return;
        }
        break;
    case FCL_PANEL_ROOT:
        if (phase == 0) {
            FCL_SHOP_APPLY_MOTION(4, 0, 0, motion4Start);
            return;
        }
        if (phase == 1) {
            FCL_SHOP_APPLY_MOTION(4, 1, 0, motion4End);
            return;
        }
        break;
    case FCL_PANEL_ITEM_LIST:
        if (phase == 0) {
            FCL_SHOP_APPLY_MOTION(5, 0, 0, motion5Start);
            return;
        }
        if (phase == 1) {
            FCL_SHOP_APPLY_MOTION(5, 1, 0, motion5End);
            return;
        }
        break;
    case FCL_PANEL_SELL:
        if (phase == 0) {
            FCL_SHOP_APPLY_MOTION(6, 0, 0, motion6Start);
            return;
        }
        if (phase == 1) {
            FCL_SHOP_APPLY_MOTION(6, 1, 0, motion6End);
            return;
        }
        break;
    case FCL_PANEL_TRADE:
        if (phase == 0) {
            FCL_SHOP_APPLY_MOTION(7, 0, 0, motion7Start);
            return;
        }
        if (phase == 1) {
            FCL_SHOP_APPLY_MOTION(7, 1, 0, motion7End);
            return;
        }
        break;
    case FCL_PANEL_PARTY:
        if (phase == 0) {
            FCL_SHOP_APPLY_MOTION(8, 0, 0, motion8Start);
            return;
        }
        if (phase == 1) {
            FCL_SHOP_APPLY_MOTION(8, 1, 0, motion8End);
            return;
        }
        break;
    case FCL_PANEL_FUSION_PERSONAS:
        if (phase == 0) {
            FCL_SHOP_APPLY_MOTION(9, 0, 0, motion9Start);
            return;
        }
        if (phase == 1) {
            FCL_SHOP_APPLY_MOTION(9, 1, 0, motion9End);
            return;
        }
        break;
    case FCL_PANEL_FUSION_STATUS:
        if (phase == 0) {
            FCL_SHOP_APPLY_MOTION(10, 0, 0, motion10Start);
            return;
        }
        if (phase == 1) {
            FCL_SHOP_APPLY_MOTION(10, 1, 0, motion10End);
            return;
        }
        break;
    case FCL_PANEL_FUSION_PREVIEW:
        if (phase == 0) {
            FCL_SHOP_APPLY_MOTION(11, 0, 0, motion11Start);
            return;
        }
        if (phase == 1) {
            FCL_SHOP_APPLY_MOTION(11, 1, 0, motion11End);
            return;
        }
        break;
    case FCL_PANEL_BOOK_LIST:
        if (phase == 0) {
            FCL_SHOP_APPLY_MOTION(12, 0, 0, motion12Start);
            return;
        }
        if (phase == 1) {
            FCL_SHOP_APPLY_MOTION(12, 1, 0, motion12End);
            return;
        }
        break;
    case FCL_PANEL_BOOK_MODEL:
        if (phase == 0) {
            FCL_SHOP_APPLY_MOTION(13, 0, 0, motion13Start);
            return;
        }
        if (phase == 1) {
            FCL_SHOP_APPLY_MOTION(13, 1, 0, motion13End);
            return;
        }
        break;
    case FCL_PANEL_BOOK_INFO:
        if (phase == 0) {
            FCL_SHOP_APPLY_MOTION(14, 0, 0, motion14Start);
            return;
        }
        if (phase == 1) {
            FCL_SHOP_APPLY_MOTION(14, 1, 0, motion14End);
            return;
        }
        break;
    case FCL_PANEL_REGISTER_LIST:
        if (phase == 0) {
            FCL_SHOP_APPLY_MOTION(15, 0, 0, motion15Start);
            return;
        }
        if (phase == 1) {
            FCL_SHOP_APPLY_MOTION(15, 1, 0, motion15End);
            return;
        }
        break;
    case FCL_PANEL_REGISTER_PREVIEW:
        if (phase == 0) {
            FCL_SHOP_APPLY_MOTION(16, 0, 0, motion16Start);
            return;
        }
        if (phase == 1) {
            FCL_SHOP_APPLY_MOTION(16, 1, 0, motion16End);
            return;
        }
        break;
    case FCL_PANEL_PARTICLES:
        if (phase == 0) {
            FCL_SHOP_APPLY_MOTION(17, 0, 0, motion17Start);
            return;
        }
        if (phase == 1) {
            FCL_SHOP_APPLY_MOTION(17, 1, 0, motion17End);
            return;
        }
        if (phase == 3) {
            FclPanelNode *node = fclPanelStreamFind(shop->result, 17);
            ((FclNodeValueStorage *)node->value_storage)->values[0] |= 2;
            return;
        }
        if (phase == 4) {
            FclPanelNode *node = fclPanelStreamFind(shop->result, 17);
            ((FclNodeValueStorage *)node->value_storage)->values[0] &= ~2;
        }
        break;
    }
}




#undef FCL_SHOP_APPLY_MOTION
#undef FCL_SHOP_READ_MOTION
#undef FCL_SHOP_MOTION_TABLE
#undef FCL_SHOP_SLIDE_PAIR
#undef FCL_KEEP_AXIS

/* auto-extern (generated) */
typedef unsigned int ShopU128 __attribute__((mode(TI)));


/* FUSION_EXACT_PROTOS */










































































































/* Particle `index` of a set, written at every use: fclShopSpawnParticles re-forms set + index * 16 at the start of each store group
 * (retail recomputes it after the RpRandom calls; a slot pointer local holds it once with the array offset folded in, 27 edit
 * instructions), fclShopDrawParticles takes its loop pointer from it. */
static inline FclParticle *fclParticleAt(FclParticleSet *set, s32 index)
{
    return &set->particle[index];
}

/* Spawns drifting sprite particles into a particle set. */
// FUN_003E5B00
void fclShopSpawnParticles(FclParticleSet* set, u32 source, char direction, int count, int magnitude)
{
    u32 random;
    s32 index;
    s32 created;
    s32 negativeDirection;

    created = 0;
    index = 0;
    negativeDirection = -direction;
    while (index < 64) {
        if (fclParticleAt(set, index)->timer == 0) {
            fclParticleAt(set, index)->source = source;
            if (source != 0) {
                random = RpRandom();
                fclParticleAt(set, index)->timer = (u16)(((random % 0xffff) * 20) / 0xffff + 30);
            } else {
                random = RpRandom();
                fclParticleAt(set, index)->timer = (u16)(((random % 0xffff) * 10) / 0xffff + 20);
            }
            random = RpRandom();
            fclParticleAt(set, index)->delay = (u8)((magnitude * (random % 0xffff)) / 0xffff);
            if ((set->flags & 2) != 0) {
                fclParticleAt(set, index)->direction =
                    (s8)(negativeDirection + (((RpRandom() % 0xffff) * 5) / 0xffff));
                random = RpRandom();
                fclParticleAt(set, index)->x = (s16)(0x294 - ((random % 0xffff) * 10) / 0xffff);
                random = RpRandom();
                fclParticleAt(set, index)->y = (s16)(((random % 0xffff) * 400) / 0xffff - 100);
            } else {
                fclParticleAt(set, index)->direction =
                    (s8)(direction + (((RpRandom() % 0xffff) * 5) / 0xffff));
                random = RpRandom();
                fclParticleAt(set, index)->x = (s16)(((random % 0xffff) * 10) / 0xffff - 20);
                random = RpRandom();
                fclParticleAt(set, index)->y = (s16)(((random % 0xffff) * 400) / 0xffff - 100);
            }
            fclParticleAt(set, index)->alpha = 0xff;
            fclParticleAt(set, index)->spin = 0;
            random = RpRandom();
            fclParticleAt(set, index)->angle = (s16)(((random % 0xffff) * 360) / 0xffff);
            created++;
            set->count++;
            if (created >= count) {
                return;
            }
        }
        index++;
    }
}

/* Steps and draws one drifting particle sprite of the shop backdrop. */
// FUN_003E5E20
void fclShopUpdateParticle(FclParticleSet* set, FclParticle* particle)
{
    s16 step;

    if (particle->delay > 0) {
        particle->delay--;
    } else {
        step = (s32)(0.25f * (f32)(particle->spin + particle->direction));
        particle->x += step;
        particle->y += (particle->direction & 1) * 2 + 2;
        particle->spin--;
        if (particle->spin < 1) {
            particle->spin = (s8)((((u32)RpRandom() % 0xffffU) * 10U) / 0xffffU);
        }
        particle->angle = (s16)((f32)particle->angle + (1.0f + (f32)particle->spin / 5.0f));
        if (particle->angle < 0) {
            particle->angle += 0x168;
        }
        if (particle->angle > 0x168) {
            particle->angle -= 0x168;
        }
        if (particle->timer < 0x19) {
            particle->alpha = (u8)((f32)(set->alpha * particle->timer) / 25.0f);
        } else {
            particle->alpha = set->alpha;
        }
        if (particle->alpha != 0) {
            fclDrawPackSpriteEx(particle->x, particle->y, 0.0f, (u8)(0.15f * (f32)particle->alpha),
                         0xf7, 0, 0, 0, (f32)particle->angle, 1.0f, 1.0f);
        }
        particle->timer--;
        if (particle->timer == 0) {
            set->count--;
        }
    }
}

/* Per-frame spawn and update of the shop backdrop's particle layer. */
// FUN_003E6130
void fclShopDrawParticles(FclParticleDraw* draw)
{
    FclParticleSet* set;
    FclShopMain* context;
    FclParticle* particle;
    u32 random;
    s32 scale;
    u32 expected;
    s32 i;

    context = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
    set = draw->set;
    expected = 0;
    if (set->interval == 0) {
        random = RpRandom();
        set->interval = (random % 0xffff * 60) / 0xffff + 10;
    }
    set->alpha = draw->alpha;
    set->frame = set->frame + 1;
    if (set->frame >= set->interval) {
        set->frame = 0;
        random = RpRandom();
        set->interval = (random % 0xffff * 60) / 0xffff + 10;
        scale = 5;
        if (set->interval >= 50) {
            random = RpRandom();
            set->spawnDirection = (random % 0xffff * 15) / 0xffff + 15;
        } else {
            random = RpRandom();
            set->spawnDirection = (random % 0xffff * 15) / 0xffff + 10;
        }
        if (set->spawnDirection >= 25) {
            scale = 30;
        }
        fclShopSpawnParticles(set, 0, set->spawnDirection, (s32)(gFloat0p7 * (f32)scale), 0x28);
        if (set->spawnDirection == 28) {
            fclShopSpawnParticles(set, 1, (s8)((f32)set->spawnDirection * 0.5f), scale, 0x28);
        } else {
            fclShopSpawnParticles(set, 1, (s8)((f32)set->spawnDirection * 0.5f),
                         (s32)(0.3f * (f32)scale), 0x28);
        }
    }
    if ((context->flags & FCL_SHOP_MAIN_PANEL_DRAW_PASS) != 0) {
        expected = 1;
    }
    for (i = 0; i < 0x40; i++) {
        particle = fclParticleAt(set, i);
        if (particle->timer > 0 && particle->source == expected) {
            fclShopUpdateParticle(set, particle);
        }
    }
}

typedef struct FclShopButtonGroup {
    s32 *sprites;
    s32 count;
} FclShopButtonGroup;

static char sFclShopBackdropNumber[4] = "%d";

/* Draws one panel of the shop screen: backdrop, money, button hints for the shop type, particles. */
// FUN_003E6400
void fclShopDrawScreenPanel(FclPanelStream* unused, void* payload, void* context)
{
    FclParticleDraw * panel = payload;
    FclShopMain *shop = nmSeqGetExtra(gFclShopContext);
    s32 weaponButtons[3] = { 31, 32, 33 };
    s32 armorButtons[3] = { 31, 32, 33 };
    s32 accessoryButtons[3] = { 35, 36, 37 };
    s32 tradeButtons[2] = { 20, 21 };
    s32 defaultButtons[3] = { 87, 88, 89 };
    s32 alternateButtons[6] = { 30, 31, 109, 110, 32, 33 };
    /* The per-shop counts come with the button lists. */
    FclShopButtonGroup buttons[9] = {
        { NULL, 3 }, { NULL, 3 }, { NULL, 3 }, { NULL, 2 }, { NULL, 3 },
        { NULL, 3 }, { NULL, 3 }, { NULL, 3 }, { NULL, 6 }
    };
    s32 x;
    s32 y;
    s32 alpha;

    buttons[0].sprites = weaponButtons;
    buttons[1].sprites = armorButtons;
    buttons[2].sprites = accessoryButtons;
    buttons[3].sprites = tradeButtons;
    buttons[4].sprites = defaultButtons;
    buttons[5].sprites = defaultButtons;
    buttons[6].sprites = defaultButtons;
    buttons[7].sprites = defaultButtons;
    buttons[8].sprites = alternateButtons;
    x = panel->x;
    y = panel->y;
    alpha = panel->alpha;
    switch (panel->mode) {
    case 0:
        if ((shop->flags & FCL_SHOP_MAIN_PANEL_DRAW_PASS) == 0) {
            FclShopMain *owner = nmSeqGetExtra(gFclShopContext);
            if (owner->mode != FCL_SHOP_ELIZABETH) {
                fclDrawPackSpriteEx(x, y, 100.0f, (u8)(s16)alpha, 2, 0, 0, 0, 0.0f, 5.0f, 3.5f);
            } else {
                f32 zoom = 2.5f;
                fclDrawPackSpriteEx(x, y, 100.0f, (u8)(s16)alpha, 0x9c, 0, 0, 0, 0.0f, zoom, zoom);
            }
        }
        break;
    case 1:
        if ((shop->flags & FCL_SHOP_MAIN_PANEL_DRAW_PASS) == 0) {
            fclDrawPackSprite(x, y, 0.0f, (u8)alpha, 0xa6, 0);
        }
        break;
    case FCL_PANEL_MONEY:
        if ((shop->flags & FCL_SHOP_MAIN_PANEL_DRAW_PASS) != 0) {
            s64 opacity = (s16)alpha;
            char money[32];
            fclDrawPackSprite(x, y, 0.0f, (u8)opacity, 0x6f, 0);
            fclDrawPackSprite(x, y, 0.0f, (u8)opacity, 0x70, 0);
            fclDrawPackSprite(x, y, 0.0f, (u8)opacity, 0x71, 0);
            sprintf(money, sFclShopBackdropNumber, fclShopMoneyNodeGetDisplayed());
            fclDrawNumber(x + 0x24f, y + 0x19, 0.0f, (u8)opacity, 3, money, (FCL_NUMBER_ALIGN_RIGHT | FCL_NUMBER_GROUP_THOUSANDS));
        }
        break;
    case FCL_PANEL_SUMMON_MONEY:
        if ((shop->flags & FCL_SHOP_MAIN_PANEL_DRAW_PASS) != 0) {
            s64 opacity = (s16)alpha;
            char money[32];
            fclDrawPackSprite(x, y, 0.0f, (u8)opacity, 0x72, 0);
            fclDrawPackSprite(x, y, 0.0f, (u8)opacity, 0x73, 0);
            fclDrawPackSprite(x, y, 0.0f, (u8)opacity, 0x74, 0);
            fclDrawPackSprite(x, y - 1, 0.0f, (u8)opacity, 0x70, 0);
            fclDrawPackSprite(x, y - 1, 0.0f, (u8)opacity, 0x71, 0);
            sprintf(money, sFclShopBackdropNumber, fclShopMoneyNodeGetDisplayed());
            fclDrawNumber(x + 0x24f, y + 0x18, 0.0f, (u8)opacity, 3, money, (FCL_NUMBER_ALIGN_RIGHT | FCL_NUMBER_GROUP_THOUSANDS));
        }
        break;
    case FCL_PANEL_ROOT:
    case FCL_PANEL_SELL:
    case FCL_PANEL_TRADE:
    case FCL_PANEL_FUSION_PREVIEW:
        if ((shop->flags & FCL_SHOP_MAIN_PANEL_DRAW_PASS) != 0) {
            s32 *sprites = buttons[fclShopGetMode()].sprites;
            fclDrawPackSprite(x + 0x1ef, y + 0x199, 0.0f, (u8)alpha, sprites[0], 0);
            fclDrawPackSprite(x + 0x233, y + 0x199, 0.0f, (u8)alpha, sprites[1], 0);
        }
        break;
    case FCL_PANEL_ITEM_LIST:
        if ((shop->flags & FCL_SHOP_MAIN_PANEL_DRAW_PASS) != 0) {
            s32 *sprites = buttons[fclShopGetMode()].sprites;
            u32 mode = fclShopGetMode();
            switch (mode) {
            case 0:
            case 1:
                fclDrawPackSprite(x + 0x156, y + 0x199, 0.0f, (u8)alpha, sprites[2], 0);
                fclDrawPackSprite(x + 0x1ef, y + 0x199, 0.0f, (u8)alpha, sprites[0], 0);
                fclDrawPackSprite(x + 0x233, y + 0x199, 0.0f, (u8)alpha, sprites[1], 0);
                break;
            default:
                fclDrawPackSprite(x + 0x1ef, y + 0x199, 0.0f, (u8)alpha, sprites[0], 0);
                fclDrawPackSprite(x + 0x233, y + 0x199, 0.0f, (u8)alpha, sprites[1], 0);
            }
        }
        break;
    case FCL_PANEL_PARTY:
        if ((shop->flags & FCL_SHOP_MAIN_PANEL_DRAW_PASS) != 0) {
            s32 *sprites = buttons[fclShopGetMode()].sprites;
            fclDrawPackSprite(x + 0x192, y + 0x199, 0.0f, (u8)alpha, sprites[2], 0);
            fclDrawPackSprite(x + 0x233, y + 0x199, 0.0f, (u8)alpha, sprites[1], 0);
        }
        break;
    case FCL_PANEL_FUSION_PERSONAS:
        if ((shop->flags & FCL_SHOP_MAIN_PANEL_DRAW_PASS) != 0) {
            s32 *sprites = buttons[fclShopGetMode()].sprites;
            fclDrawPackSprite(x + 0x1f2, y + 0x184, 0.0f, (u8)alpha, sprites[2], 0);
            fclDrawPackSprite(x + 0x1ef, y + 0x199, 0.0f, (u8)alpha, sprites[0], 0);
            fclDrawPackSprite(x + 0x233, y + 0x199, 0.0f, (u8)alpha, sprites[1], 0);
        }
        break;
    case FCL_PANEL_FUSION_STATUS:
        if ((shop->flags & FCL_SHOP_MAIN_PANEL_DRAW_PASS) != 0) {
            fclDrawPackSprite(x + 0x233, y + 0x199, 0.0f, (u8)alpha, buttons[fclShopGetMode()].sprites[1], 0);
        }
        break;
    case FCL_PANEL_BOOK_LIST:
        if ((shop->flags & FCL_SHOP_MAIN_PANEL_DRAW_PASS) != 0) {
            s32 *sprites = buttons[fclShopGetMode()].sprites;
            fclDrawPackSprite(x + 0x1ef, y + 0x199, 0.0f, (u8)alpha, sprites[0], 0);
            fclDrawPackSprite(x + 0x233, y + 0x199, 0.0f, (u8)alpha, sprites[1], 0);
        }
        break;
    case FCL_PANEL_BOOK_MODEL:
        if ((shop->flags & FCL_SHOP_MAIN_PANEL_DRAW_PASS) != 0) {
            s32 *sprites = buttons[fclShopGetMode()].sprites;
            fclDrawPackSprite(x + 0x1ef, y + 0x199, 0.0f, (u8)alpha, sprites[4], 0);
            fclDrawPackSprite(x + 0x233, y + 0x199, 0.0f, (u8)alpha, sprites[1], 0);
        }
        break;
    case FCL_PANEL_BOOK_INFO:
        if ((shop->flags & FCL_SHOP_MAIN_PANEL_DRAW_PASS) != 0) {
            fclDrawPackSprite(x + 0x233, y + 0x199, 0.0f, (u8)alpha, buttons[fclShopGetMode()].sprites[1], 0);
        }
        break;
    case FCL_PANEL_REGISTER_LIST:
        if ((shop->flags & FCL_SHOP_MAIN_PANEL_DRAW_PASS) != 0) {
            s32 *sprites = buttons[fclShopGetMode()].sprites;
            fclDrawPackSprite(x + 0x1ef, y + 0x199, 0.0f, (u8)alpha, sprites[0], 0);
            fclDrawPackSprite(x + 0x233, y + 0x199, 0.0f, (u8)alpha, sprites[1], 0);
        }
        break;
    case FCL_PANEL_REGISTER_PREVIEW:
        if ((shop->flags & FCL_SHOP_MAIN_PANEL_DRAW_PASS) != 0) {
            s32 *sprites = buttons[fclShopGetMode()].sprites;
            fclDrawPackSprite(x + 0x1ef, y + 0x199, 0.0f, (u8)alpha, sprites[5], 0);
            fclDrawPackSprite(x + 0x233, y + 0x199, 0.0f, (u8)alpha, sprites[1], 0);
        }
        break;
    case FCL_PANEL_PARTICLES:
        fclShopDrawParticles(panel);
        break;
    }
}
#undef auStack_f0
#undef auStack_d0
#undef apuStack_b0
#undef auStack_60
#undef uStack_48
#undef uStack_44
#undef uStack_40
#undef uStack_38
#undef uStack_34
#undef uStack_30
#undef uStack_2c
#undef uStack_28
#undef uStack_20
#undef uStack_1c
#undef uStack_18
#undef uStack_10
#undef uStack_c
#undef uStack_8

// FUN_003E6D40


u32 fclShopDrawContext(void)



{

  nmSeqDraw(gFclShopContext);

  return 0;

}

// FUN_003E6D70
u32 fclShopHasStockOfferFlag(void)
{
    FclShopMain* main;

    if (gFclShopContext != 0) {
        main = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
        if ((main->flags & FCL_SHOP_MAIN_STOCK_OFFER) != 0) {
            return 1;
        }
    }
    return 0;
}

// FUN_003E6DC0
u32 fclShopGetMode(void)
{
    FclShopMain* shop;
    u32 result;

    K_ASSERT(gFclShopContext != 0, 0x4a2);
    if (gFclShopContext != 0)
    {
        shop = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
        result = shop->mode;
    }
    else
    {
        result = 0xffffffff;
    }
    return result;
}

// FUN_003E6E20
u32 fclShopTestAnyFlags(u32 mask)
{
    if (gFclShopContext != 0) {
        FclShopMain* shop = nmSeqGetExtra(gFclShopContext);
        u32 flags = shop->flags;
        if ((flags & mask) != 0) {
            return 1;
        }
    }
    return 0;
}

/* Retail keeps this format as a four-byte writable small-data object (distinct from sFclStockCountFormat); the draw sites use it for calendar and non-date quantities alike. */
static char sFclShopDecimalFormat[4] = "%d"; // 007CD7C8

/* Raw membership test of `id` in the four skipped-request halfwords (+8c of the main work), including the zero sentinel: the candidate filter (fclShopUpdateSequence) uses it to
 * skip requests and a deferred request is recorded in the first empty slot. Not a social link test.
 * The two scans keep the element address before dereferencing it (base-first addu at 003E7300 and 003E786C; see matching-levers E.5). */
static inline s32 fclShopIsRequestSkipped(FclShopMain *shop, s32 id)
{
    s32 i;
    for (i = 0; i < 4; i++) {
        const s16 *link = &shop->skippedRequestIds[i];
        if (*link == id) {
            return 1;
        }
    }
    return 0;
}

#pragma push
/* measured: fclShopUpdateSequence nd 3273 -> 0; retain the shop event registers
 * and the link-list addresses and animation arguments in the state arms. */
#pragma opt_lifetimes on
#pragma opt_loop_invariants on
// FUN_003E6E80
u32 fclShopUpdateSequence(void* contextArg)
{
    NmContext * context = contextArg;
    s16 slotCode;
    FclShopMain *shop;
    FclShopMain *activeShop;
    const s16 *candidate;
    s32 index;
    s32 messageId;
    s32 result;
    s32 introMessage;
    FclShopManagerStack scratch;

    shop = nmSeqGetExtra(context);
    nmMesWindowUpdateCurrentWithFrameClose();
    fclPanelStreamUpdate(shop->result);
    switch (shop->state) {
    /* Load the shop and open the initial messages. */
    case 1:
        shop->state = 4;
        fclShopBgNodeStart(shop);
        break;
    case FCL_SHOP_STATE_EXIT_FADE:
        switch (shop->mode) {
        case FCL_SHOP_POLICE_BOX:
        case FCL_SHOP_BE_BLUE_V:
        case FCL_SHOP_PHARMACY:
        case FCL_SHOP_ANTIQUES:
            H_Fade_FadeOut();
            H_Fade_SetType(HFADE_ANMAREA);
            break;
        }
        shop->state = 3;
        /* fall through */
    case FCL_SHOP_STATE_WAIT_EXIT_FADE: {
        s32 finished = 1;
        u32 fadeStatus = H_Fade_IsIdleOrHolding();
        if (fadeStatus == finished) {
            return finished;
        }
        break;
    }
    case FCL_SHOP_STATE_START_LOAD:
        shop->state = 5;
        fclShopLoadNodeStart(shop);
        /* fall through */
    case FCL_SHOP_STATE_WAIT_LOAD:
        result = fclShopLoadNodeTakeResult(shop);
        if (result != -1) {
            shop->state = 6;
        }
        break;
    case FCL_SHOP_STATE_OPEN_WINDOWS:
        shop->state = 9;
        memset(shop->skippedRequestIds, 0, sizeof(shop->skippedRequestIds));
        fclShopMoneyNodeStart(shop);
        fclShopSubtitleNodeStart(shop);
        nmMesWindowOpenCurrent(shop->messageFiles[0].data);
        result = fclShopHasDiscountRow(shop->mode);
        if (result != 0) {
            shop->flags |= FCL_SHOP_MAIN_STOCK_OFFER;
        }
        switch (shop->mode) {
        case FCL_SHOP_POLICE_BOX:
        case FCL_SHOP_BE_BLUE_V:
        case FCL_SHOP_PHARMACY:
        case FCL_SHOP_ANTIQUES:
            H_Snd_PlayBgm(HSND_BGM_PAULOWNIA_MALL, 1);
            H_Fade_FadeIn();
            H_Fade_SetType(HFADE_ANMAREA);
            break;
        }
        introMessage = (s16)fclShopGetFirstVisitMessageId(shop->mode);
        if (introMessage != -1) {
            slotCode = fclShopGetFirstVisitFlagId(shop->mode);
            result = datGetFlag(slotCode);
            if (result == 0) {
                shop->state = 7;
                nmMesWindowApplyCurrentPresetByMode(2);
                fclMiscShowMessage(introMessage);
                slotCode = fclShopGetFirstVisitFlagId(shop->mode);
                datSetFlag(slotCode, 1);
            }
        }
        break;
    case FCL_SHOP_STATE_WAIT_INTRO_MESSAGE:
        result = nmMesWindowCurrentOpenState();
        if (result == 0) {
            nmMesWindowCloseCurrentAndReleaseRowText();
            shop->state = 8;
        }
        break;
    case FCL_SHOP_STATE_WAIT_INTRO_FRAME_CLOSE:
        result = nmMesWindowCurrentHasActiveMainOrLabelFrame();
        if (result == 0) {
            nmMesWindowApplyCurrentPresetByMode(0);
            shop->state = 9;
        }
        break;
    case FCL_SHOP_STATE_GREET:
        shop->state = 10;
        result = fclShopPickGreetingMessage(shop->mode);
        if (result != -1) {
            nmMesWindowRequestCurrentMessage(result);
        } else {
            shop->state = 0xd;
            break;
        }
        /* fall through */
    case FCL_SHOP_STATE_WAIT_GREETING:
        result = nmMesWindowCurrentOpenState();
        if (result == 0) {
            nmMesWindowCloseCurrentAndReleaseRowText();
            result = fclShopHasDiscountRow(shop->mode);
            if (result != 0) {
                shop->state = 0xb;
            } else {
                shop->state = 0xd;
            }
        }
        break;
    case FCL_SHOP_STATE_SHOW_STOCK_OFFER:
        shop->state = 0xc;
        nmMesWindowRequestCurrentMessage(1);
        /* fall through */
    case FCL_SHOP_STATE_WAIT_STOCK_OFFER:
        result = nmMesWindowCurrentOpenState();
        if (result == 0) {
            nmMesWindowCloseCurrentAndReleaseRowText();
            shop->state = 0xd;
        }
        break;
    /* Check calendar offers and pending Persona requests. */
    case FCL_SHOP_STATE_CHECK_PENDING:
        switch (shop->mode) {
        case FCL_SHOP_ANTIQUES:
            result = fclShopGetPendingDeliveryState(&scratch.date);
            if (result == 1) {
                shop->state = 0x21;
                return 0;
            }
            shop->state = 0x27;
            break;
        case FCL_SHOP_ELIZABETH:
            if ((shop->flags & (u32)FCL_SHOP_MAIN_EXPIRED_HANDLED) == 0 && fclShopHasExpiredRequest() != 0) {
                fclShopRemoveExpiredRequests();
                shop->flags |= FCL_SHOP_MAIN_EXPIRED_HANDLED;
                shop->state = 0xe;
                shop->flags |= FCL_SHOP_MAIN_REQUEST_BATCH;
                return 0;
            }
            for (index = 0; index < 3; index++) {
                candidate = datGetRequestSlotValue(index);
                if (candidate != NULL) {
                    s16 candidateId = *candidate;
                    if (!fclShopIsRequestSkipped(shop, candidateId) && fclShopRequestRequirementMet(candidateId) != 0) {
                        shop->selectedRequestId = *candidate;
                        shop->flags |= FCL_SHOP_MAIN_REQUEST_BATCH;
                        shop->state = 0x12;
                        return 0;
                    }
                }
            }
            if ((shop->flags & (u32)FCL_SHOP_MAIN_REQUEST_BATCH) != 0) {
                shop->flags &= ~2U;
                shop->state = 0x1f;
                activeShop = nmSeqGetExtra(gFclShopContext);
                fclShopPlayScreenPanel(activeShop, 1, 0);
                break;
            }
            /* fall through */
        default:
            shop->state = 0x27;
            break;
        }
        break;
    case FCL_SHOP_STATE_START_EXPIRED_INTRO: {
        s32 intro = 0xf;
        shop->state = intro;
        nmMesWindowRequestCurrentMessage(intro);
    }
        /* fall through */
    case FCL_SHOP_STATE_WAIT_EXPIRED_INTRO:
        result = nmMesWindowCurrentOpenState();
        if (result == 0) {
            nmMesWindowCloseCurrentAndReleaseRowText();
            shop->state = 0x10;
        }
        break;
    case FCL_SHOP_STATE_SHOW_DEADLINE_REMINDER:
        shop->state = 0x11;
        messageId = fclShopGetDeadlineReminderMessageId();
        nmMesWindowRequestCurrentMessage(messageId);
        datAdvanceReminderMessageSequence();
        /* fall through */
    case FCL_SHOP_STATE_WAIT_DEADLINE_REMINDER:
        result = nmMesWindowCurrentOpenState();
        if (result == 0) {
            nmMesWindowCloseCurrentAndReleaseRowText();
            shop->state = 0xd;
        }
        break;
    case FCL_SHOP_STATE_START_REPORT_INTRO:
        activeShop = nmSeqGetExtra(gFclShopContext);
        fclShopPlayScreenPanel(activeShop, 1, 0);
        shop->state = 0x13;
        if ((shop->flags & (u32)FCL_SHOP_MAIN_REPORT_INTRO_SHOWN) == 0) {
            nmMesWindowRequestCurrentMessage(8);
        } else {
            nmMesWindowRequestCurrentMessage(0xe);
        }
        shop->flags |= FCL_SHOP_MAIN_REPORT_INTRO_SHOWN;
        /* fall through */
    case FCL_SHOP_STATE_WAIT_REPORT_INTRO:
        result = nmMesWindowCurrentOpenState();
        if (result == 0) {
            nmMesWindowCloseCurrentAndReleaseRowText();
            shop->state = 0x14;
        }
        break;
    case FCL_SHOP_STATE_SHOW_REQUEST_FEEDBACK:
        shop->state = 0x15;
        slotCode = fclShopPrepareRequestFeedbackMessage(shop->selectedRequestId);
        nmMesWindowRequestCurrentMessage(slotCode);
        /* fall through */
    case FCL_SHOP_STATE_WAIT_REQUEST_FEEDBACK:
        result = nmMesWindowCurrentOpenState();
        if (result == 0) {
            nmMesWindowCloseCurrentAndReleaseRowText();
            shop->state = 0x16;
        }
        break;
    case FCL_SHOP_STATE_CHECK_REQUIREMENT_AND_REWARD:
        if (fclShopRequestTestOrConsumeRequirement(shop->selectedRequestId, 0) == 0) {
            shop->state = 0x17;
            nmMesWindowRequestCurrentMessage(0xc);
            break;
        }
        switch (fclShopRequestProcessReward(shop->selectedRequestId, 0)) {
        case 1:
            shop->state = 0x17;
            nmMesWindowRequestCurrentMessage(0xb);
            return 0;
        case 2:
            shop->state = 0x18;
            nmMesWindowRequestCurrentMessage(10);
            nmMesWindowQueueCurrentChoice(0);
            nmMesWindowSetCurrentDefaultChoice(0);
            return 0;
        default:
            shop->state = 0x19;
            nmMesWindowRequestCurrentMessage(9);
            break;
        }
        break;
    case FCL_SHOP_STATE_WAIT_BEFORE_DEFERRAL:
        result = nmMesWindowCurrentOpenState();
        if (result == 0) {
            nmMesWindowCloseCurrentAndReleaseRowText();
            shop->state = 0x1d;
        }
        break;
        /* fall through */
    case FCL_SHOP_STATE_WAIT_REWARD_CHOICE:
        result = nmMesWindowCurrentOpenState();
        if (result == 0) {
            nmMesWindowCloseCurrentAndReleaseRowText();
            result = nmMesWindowGetCurrentChoice();
            if (result == 0) {
                shop->state = 0x1a;
            } else {
                shop->state = 0x1d;
            }
        }
        break;
    case FCL_SHOP_STATE_WAIT_REWARD_INTRO:
        result = nmMesWindowCurrentOpenState();
        if (result == 0) {
            nmMesWindowCloseCurrentAndReleaseRowText();
            shop->state = 0x1a;
        }
        break;
    case FCL_SHOP_STATE_SHOW_REWARD_RECEIPT:
        result = nmMesWindowCurrentHasActiveMainOrLabelFrame();
        if (result != 0) {
            return 0;
        }
        activeShop = nmSeqGetExtra(gFclShopContext);
        fclShopPlayScreenPanel(activeShop, 1, 1);
        shop->state = 0x1b;
        slotCode = fclShopPrepareRequestRewardMessage(shop->selectedRequestId);
        nmMesWindowRequestCurrentMessage(slotCode);
        result = fclShopGetRequestRewardMoney(shop->selectedRequestId);
        if (result != 0) {
            activeShop = nmSeqGetExtra(gFclShopContext);
            fclShopPlayScreenPanel(activeShop, FCL_PANEL_MONEY, 0);
        }
        /* fall through */
    case FCL_SHOP_STATE_WAIT_REWARD_RECEIPT:
        result = nmMesWindowCurrentOpenState();
        if (result == 0) {
            nmMesWindowCloseCurrentAndReleaseRowText();
            shop->state = 0x1c;
        }
        break;
    case FCL_SHOP_STATE_COMMIT_REWARD:
        result = nmMesWindowCurrentHasActiveMainOrLabelFrame();
        if (result != 0) {
            return 0;
        }
        result = fclShopGetRequestRewardMoney(shop->selectedRequestId);
        if (result != 0) {
            activeShop = nmSeqGetExtra(gFclShopContext);
            fclShopPlayScreenPanel(activeShop, FCL_PANEL_MONEY, 1);
        } else {
            H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_SHOP_REWARD_TRADE_OR_BALANCE);
        }
        fclShopRequestProcessReward(shop->selectedRequestId, 1);
        fclShopCompleteRequest(shop->selectedRequestId);
        if (fclShopHasPendingLinkRankUp(shop->mode) != 0) {
            shop->state = 0x38;
        } else {
            shop->state = 0xd;
        }
        break;
    case FCL_SHOP_STATE_SHOW_DEFERRAL:
        shop->state = 0x1e;
        nmMesWindowRequestCurrentMessage(0xd);
        /* fall through */
    case FCL_SHOP_STATE_WAIT_DEFERRAL:
        result = nmMesWindowCurrentOpenState();
        if (result == 0) {
            nmMesWindowCloseCurrentAndReleaseRowText();
            shop->state = 0xd;
            {
                s32 selected = shop->selectedRequestId;
                if (!fclShopIsRequestSkipped(shop, selected)) {
                    for (index = 0; index < 4; index++) {
                        s16 *link = &shop->skippedRequestIds[index];
                        if (*link == 0) {
                            *link = selected;
                            break;
                        }
                    }
                }
            }
            activeShop = nmSeqGetExtra(gFclShopContext);
            fclShopPlayScreenPanel(activeShop, 1, 1);
        }
        break;
    case FCL_SHOP_STATE_END_REQUEST_BATCH:
        shop->state = 0x20;
        shop->flags &= ~8U;
        shop->flags &= ~0x10U;
        nmMesWindowRequestCurrentMessage(0x10);
        /* fall through */
    case FCL_SHOP_STATE_WAIT_BATCH_END:
        result = nmMesWindowCurrentOpenState();
        if (result == 0) {
            nmMesWindowCloseCurrentAndReleaseRowText();
            shop->state = 0x27;
            activeShop = nmSeqGetExtra(gFclShopContext);
            fclShopPlayScreenPanel(activeShop, 1, 1);
        }
        break;
    /* Handle the scheduled equipment delivery. */
    case FCL_SHOP_STATE_START_DELIVERY:
        shop->state = 0x22;
        nmMesWindowRequestCurrentMessage(0x14);
        /* fall through */
    case FCL_SHOP_STATE_WAIT_DELIVERY_INTRO:
        result = nmMesWindowCurrentOpenState();
        if (result == 0) {
            nmMesWindowCloseCurrentAndReleaseRowText();
            shop->state = 0x23;
        }
        break;
    case FCL_SHOP_STATE_CHECK_EQUIPMENT_SPACE:
        index = datCountEquipments(PC_HERO);
        if (300 - index <= 0) {
            shop->state = 0x24;
        } else {
            shop->state = 0x25;
            break;
        }
        nmMesWindowRequestCurrentMessage(0x16);
        /* fall through */
    case FCL_SHOP_STATE_WAIT_DELIVERY_FULL:
        result = nmMesWindowCurrentOpenState();
        if (result == 0) {
            nmMesWindowCloseCurrentAndReleaseRowText();
            shop->state = 0x27;
        }
        break;
    case FCL_SHOP_STATE_RECEIVE_EQUIPMENT:
        shop->state = 0x26;
        datGetShopDelivery(&scratch.delivery);
        datAddHeroEquipment(&scratch.delivery.equipment);
        datClearShopDelivery();
        fclShopAddSocialLinkPoints(shop->mode, scratch.delivery.bonus);
        nmMesWindowSetCurrentValue(0, scratch.delivery.equipment.rank, ITF_MES_VAR_RAW_VALUE);
        nmMesWindowSetCurrentValue(1, scratch.delivery.equipment.id, ITF_MES_VAR_RAW_VALUE);
        result = fclShopIsFusionUnlockFlagUnset(scratch.delivery.equipment.id);
        if (result != 0) {
            nmMesWindowRequestCurrentMessage(0x17);
        } else {
            nmMesWindowRequestCurrentMessage(0x18);
        }
        fclShopUnlockFusionEquipment(scratch.delivery.equipment.id);
        /* fall through */
    case FCL_SHOP_STATE_WAIT_RECEIPT:
        result = nmMesWindowCurrentOpenState();
        if (result == 0) {
            nmMesWindowCloseCurrentAndReleaseRowText();
            shop->state = 0x27;
        }
        break;
    case FCL_SHOP_STATE_REFRESH_STOCK:
        {
            s32 set = 1;
            result = datGetFlag(FLG_COMPANY_SHOP_HIDE_DATE);
            if (result == set) {
                datSetFlag(FLG_HIDE_DATE_HUD, set);
            }
        }
        result = datRefreshShopStock(shop->mode);
        if (result != 0) {
            shop->state = 0x28;
        } else {
            shop->state = 0x2a;
            fclShopBgNodeSetTarget(0, 0);
        }
        break;
    case FCL_SHOP_STATE_SHOW_STOCK_REFRESH:
        shop->state = 0x29;
        nmMesWindowRequestCurrentMessage(3);
        /* fall through */
    case FCL_SHOP_STATE_WAIT_STOCK_REFRESH:
        result = nmMesWindowCurrentOpenState();
        if (result == 0) {
            nmMesWindowCloseCurrentAndReleaseRowText();
            shop->state = 0x27;
        }
        break;
    /* Dispatch and poll the active shop menu. */
    case FCL_SHOP_STATE_DISPATCH_ROOT:
        if ((shop->flags & (u32)FCL_SHOP_MAIN_RANK_UP_PENDING) != 0) {
            result = fclShopBgNodeIsDispatchingEvents(0);
            if (result != 0) {
                break;
            }
            fclShopBgNodeSetTarget(0, 1);
            shop->state = 0x38;
            break;
        }
        if ((shop->mode == FCL_SHOP_ELIZABETH) &&
                fclShopHasReportableRequest(shop->skippedRequestIds, 4) != 0) {
            result = fclShopBgNodeIsDispatchingEvents(0);
            if (result != 0) {
                break;
            }
            fclShopBgNodeSetTarget(0, 1);
            shop->state = 0xd;
            break;
        }
        result = datRefreshShopStock(shop->mode);
        if (result != 0) {
            result = fclShopBgNodeIsDispatchingEvents(0);
            if (result != 0) {
                break;
            }
            shop->state = 0x28;
            break;
        }
        shop->state = 0x2b;
        fclShopRootNodeStart(shop);
        /* fall through */
        /* fall through */
    case FCL_SHOP_STATE_POLL_ROOT:
        /* messageId is the ROOT menu result, not a BMD record. Results 1, 5 and 6 select state 0x2c, 0x2d
         * or 0x2e and BG target 2. Those states create BUY: fclShopBuyNodeInit reads shop->state
         * synchronously to select buy-list option 0, 1 or 2 before the switch to 0x2f (poll). */
        messageId = fclShopRootNodeTakeResult(shop);
        switch (messageId) {
        case 1:
            shop->state = 0x2c;
            fclShopBgNodeSetTarget(0, FCL_BG_TARGET_ENTER_BUY);
            break;
        case FCL_SHOP_ACTION_BUY_WEAPONS:
            shop->state = 0x2d;
            fclShopBgNodeSetTarget(0, FCL_BG_TARGET_ENTER_BUY);
            break;
        case FCL_SHOP_ACTION_BUY_ARMOR:
            shop->state = 0x2e;
            fclShopBgNodeSetTarget(0, FCL_BG_TARGET_ENTER_BUY);
            break;
        case FCL_SHOP_ACTION_SELL:
            shop->state = 0x30;
            fclShopBgNodeSetTarget(0, FCL_BG_TARGET_ENTER_SELL);
            break;
            /* fall through */
    case FCL_SHOP_ACTION_TALK_OR_HELP:
            if (shop->mode == FCL_SHOP_ELIZABETH) {
                shop->state = 0x32;
                fclShopBgNodeSetTarget(0, 1);
            } else {
                shop->state = 0x34;
                fclShopBgNodeSetTarget(0, 1);
            }
            break;
        case FCL_SHOP_ACTION_LEAVE:
            shop->state = 0x36;
            fclShopBgNodeSetTarget(0, 1);
            break;
        case FCL_SHOP_ACTION_TRADE_ITEMS:
            shop->state = 0x45;
            fclShopBgNodeSetTarget(0, FCL_BG_TARGET_ENTER_TRADE_DEFAULT);
            break;
        case FCL_SHOP_ACTION_TRADE_CARDS:
            shop->state = 0x47;
            fclShopBgNodeSetTarget(0, FCL_BG_TARGET_ENTER_TRADE_ALT);
            break;
        case FCL_SHOP_ACTION_ARMS_COMBINE:
            if (fclShopGetPendingDeliveryState(NULL) == -1) {
                shop->state = 0x41;
                fclShopBgNodeSetTarget(0, 1);
                activeShop = nmSeqGetExtra(gFclShopContext);
                fclShopPlayScreenPanel(activeShop, 0, 1);
            } else if (fclShopHasFusionMaterials() == 0) {
                shop->state = 0x43;
                fclShopBgNodeSetTarget(0, 1);
                activeShop = nmSeqGetExtra(gFclShopContext);
                fclShopPlayScreenPanel(activeShop, 0, 1);
            } else {
                shop->state = 0x3f;
                fclShopBgNodeSetTarget(0, FCL_BG_TARGET_ENTER_FUSION);
            }
            break;
        case FCL_SHOP_ACTION_REQUEST:
            shop->state = 0x49;
            fclShopBgNodeSetTarget(0, 1);
            break;
        case FCL_SHOP_ACTION_CANCEL_REQUEST:
            shop->state = 0x4b;
            fclShopBgNodeSetTarget(0, 1);
            break;
        case FCL_SHOP_ACTION_COMPENDIUM:
            shop->state = 0x4d;
            fclShopBgNodeSetTarget(0, 1);
            break;
        case FCL_SHOP_ACTION_REGISTER_PERSONA:
            shop->state = 0x4f;
            fclShopBgNodeSetTarget(0, 1);
        }
        break;
    case FCL_SHOP_STATE_START_BUY_DEFAULT:
    case FCL_SHOP_STATE_START_BUY_WEAPONS:
    case FCL_SHOP_STATE_START_BUY_ARMOR:
        fclShopBuyNodeStart(shop);
        shop->state = 0x2f;
        /* fall through */
    case FCL_SHOP_STATE_POLL_BUY:
        result = fclShopBuyNodeTakeResult(shop);
        if (result != -1) {
            shop->state = 0x2a;
            fclShopBgNodeSetTarget(0, FCL_BG_TARGET_LEAVE_BUY);
        }
        break;
    case FCL_SHOP_STATE_START_SELL:
        shop->state = 0x31;
        fclShopSellNodeStart(shop);
        /* fall through */
    case FCL_SHOP_STATE_POLL_SELL:
        result = fclShopSellNodeTakeResult(shop);
        if (result != -1) {
            shop->state = 0x2a;
            fclShopBgNodeSetTarget(0, FCL_BG_TARGET_LEAVE_SELL);
        }
        break;
    case FCL_SHOP_STATE_START_HELP:
        shop->state = 0x33;
        fclShopHelpNodeStart(shop);
        /* fall through */
    case FCL_SHOP_STATE_POLL_HELP:
        result = fclShopHelpNodeTakeResult(shop);
        if (result != -1) {
            shop->state = 0x2a;
            fclShopBgNodeSetTarget(0, 0);
        }
        break;
    case FCL_SHOP_STATE_START_TALK:
        result = fclShopBgNodeIsDispatchingEvents(0);
        if (result != 0) {
            break;
        }
        shop->state = 0x35;
        fclShopTalkNodeStart(shop);
        /* fall through */
    case FCL_SHOP_STATE_POLL_TALK:
        result = fclShopTalkNodeTakeResult(shop);
        if (result == -1) {
            break;
        }
        shop->state = 0x2a;
        if ((shop->flags & (u32)FCL_SHOP_MAIN_RANK_UP_PENDING) == 0) {
            fclShopBgNodeSetTarget(0, 0);
        }
        break;
    case FCL_SHOP_STATE_BEGIN_EXIT:
        shop->state = 0x37;
        /* fall through */
    case FCL_SHOP_STATE_REQUEST_EXIT_FADE:
        shop->state = 2;
        break;
    /* Show the shop rank change and its follow-up message. */
    case FCL_SHOP_STATE_ADVANCE_LINK:
        shop->state = 0x39;
        shop->flags &= ~1U;
        fclShopStartOrRankUpSocialLink(shop->mode);
        result = fclShopGetLinkRankMessageId(shop->mode, 1);
        if (result == -1) {
            shop->state = 0x3a;
            break;
        }
        nmMesWindowRequestCurrentMessage(result);
        /* fall through */
    case FCL_SHOP_STATE_WAIT_RANK_MESSAGE:
        result = nmMesWindowCurrentOpenState();
        if (result == 0) {
            nmMesWindowCloseCurrentAndReleaseRowText();
            shop->state = 0x3a;
        }
        break;
    case FCL_SHOP_STATE_START_RANK_CARD: {
        s32 eventId = -1;
        s32 menuKind = 1;
        index = shop->mode;
        if (index == 0) {
            eventId = 0xf;
        } else if (index == 4) {
            eventId = 3;
        } else if (index == 8) {
            eventId = 2;
        }
        if (eventId == -1) {
            K_Assert("fclShop.c", 0x78c);
        }
        if (fclShopGetSocialLinkLevel(shop->mode) == 1) {
            menuKind = 0;
        }
        shop->rankUp = evtCardEffectCreateTask(0, eventId, menuKind, 0xc00);
        shop->state = 0x3b;
    }
        /* fall through */
    case FCL_SHOP_STATE_WAIT_RANK_CARD:
        result = kwlnTaskGetState(shop->rankUp);
        if (result == 3) {
            shop->state = 0x3c;
        }
        break;
    case FCL_SHOP_STATE_SHOW_RANK_FOLLOWUP:
        shop->state = 0x3d;
        result = fclShopGetLinkRankMessageId(shop->mode, 2);
        if (result == -1) {
            shop->state = 0x3e;
            break;
        }
        nmMesWindowRequestCurrentMessage(result);
        /* fall through */
    case FCL_SHOP_STATE_WAIT_RANK_FOLLOWUP:
        result = nmMesWindowCurrentOpenState();
        if (result == 0) {
            nmMesWindowCloseCurrentAndReleaseRowText();
            shop->state = 0x3e;
        }
        break;
    case FCL_SHOP_STATE_RESUME_AFTER_RANK:
        if ((shop->flags & (u32)FCL_SHOP_MAIN_REQUEST_BATCH) != 0) {
            shop->state = 0xd;
        } else {
            shop->state = 0x2a;
            fclShopBgNodeSetTarget(0, 0);
        }
        break;
    case FCL_SHOP_STATE_START_ARMS_COMBINE:
        fclShopArmsCombineNodeStart(shop);
        shop->state = 0x40;
        /* fall through */
    case FCL_SHOP_STATE_POLL_ARMS_COMBINE:
        result = fclShopArmsCombineNodeTakeResult(shop);
        switch (result) {
        case -1:
            break;
        case 1:
            shop->state = 0x2a;
            break;
        default:
            shop->state = 0x2a;
            fclShopBgNodeSetTarget(0, FCL_BG_TARGET_LEAVE_FUSION);
            break;
        }
        break;
    case FCL_SHOP_STATE_SHOW_DELIVERY_DATE:
        result = fclShopBgNodeIsDispatchingEvents(0);
        if (result != 0) {
            break;
        }
        shop->state = 0x42;
        fclShopGetPendingDeliveryState(&scratch.eventDate);
        sprintf(scratch.dateText, sFclShopDecimalFormat, scratch.eventDate.month);
        nmMesWindowSetCurrentString(0, scratch.dateText);
        sprintf(scratch.dateText, sFclShopDecimalFormat, scratch.eventDate.day);
        nmMesWindowSetCurrentString(1, scratch.dateText);
        nmMesWindowRequestCurrentMessage(0x15);
        if (shop->mode == FCL_SHOP_ANTIQUES) {
            activeShop = nmSeqGetExtra(gFclShopContext);
            fclShopPlayScreenPanel(activeShop, FCL_PANEL_PARTICLES, 1);
        }
        /* fall through */
    case FCL_SHOP_STATE_WAIT_DELIVERY_DATE:
        result = nmMesWindowCurrentOpenState();
        if (result == 0) {
            nmMesWindowCloseCurrentAndReleaseRowText();
            shop->state = 0x2a;
            fclShopBgNodeSetTarget(0, 0);
            if (shop->mode == FCL_SHOP_ANTIQUES) {
                activeShop = nmSeqGetExtra(gFclShopContext);
                fclShopPlayScreenPanel(activeShop, FCL_PANEL_PARTICLES, 0);
            }
        }
        break;
    case FCL_SHOP_STATE_SHOW_NO_MATERIALS:
        result = fclShopBgNodeIsDispatchingEvents(0);
        if (result != 0) {
            break;
        }
        shop->state = 0x44;
        nmMesWindowRequestCurrentMessage(0x19);
        if (shop->mode == FCL_SHOP_ANTIQUES) {
            activeShop = nmSeqGetExtra(gFclShopContext);
            fclShopPlayScreenPanel(activeShop, FCL_PANEL_PARTICLES, 1);
        }
        /* fall through */
    case FCL_SHOP_STATE_WAIT_NO_MATERIALS:
        result = nmMesWindowCurrentOpenState();
        if (result == 0) {
            nmMesWindowCloseCurrentAndReleaseRowText();
            shop->state = 0x2a;
            fclShopBgNodeSetTarget(0, 0);
            if (shop->mode == FCL_SHOP_ANTIQUES) {
                activeShop = nmSeqGetExtra(gFclShopContext);
                fclShopPlayScreenPanel(activeShop, FCL_PANEL_PARTICLES, 0);
            }
        }
        break;
    case FCL_SHOP_STATE_START_TRADE_DEFAULT:
        fclShopTradeNodeStart(shop);
        shop->state = 0x46;
        /* fall through */
    case FCL_SHOP_STATE_POLL_TRADE_DEFAULT:
        result = fclShopTradeNodeTakeResult(shop);
        if (result != -1) {
            shop->state = 0x2a;
            fclShopBgNodeSetTarget(0, FCL_BG_TARGET_LEAVE_TRADE_DEFAULT);
        }
        break;
    case FCL_SHOP_STATE_START_TRADE_ALT:
        fclShopTradeNodeStart(shop);
        shop->state = 0x48;
        /* fall through */
    case FCL_SHOP_STATE_POLL_TRADE_ALT:
        result = fclShopTradeNodeTakeResult(shop);
        if (result != -1) {
            shop->state = 0x2a;
            fclShopBgNodeSetTarget(0, FCL_BG_TARGET_LEAVE_TRADE_ALT);
        }
        break;
    case FCL_SHOP_STATE_START_QUEST:
        fclShopQuestNodeStart(shop);
        shop->state = 0x4a;
        /* fall through */
    case FCL_SHOP_STATE_POLL_QUEST:
        result = fclShopQuestNodeTakeResult(shop);
        if (result != -1) {
            shop->state = 0x2a;
            fclShopBgNodeSetTarget(0, 0);
        }
        break;
    case FCL_SHOP_STATE_START_QUEST_CANCEL:
        fclShopQuestCancelNodeStart(shop);
        shop->state = 0x4c;
        /* fall through */
    case FCL_SHOP_STATE_POLL_QUEST_CANCEL:
        result = fclShopQuestCancelNodeTakeResult(shop);
        if (result != -1) {
            shop->state = 0x2a;
            fclShopBgNodeSetTarget(0, 0);
        }
        break;
    case FCL_SHOP_STATE_START_BOOK:
        fclShopBookNodeStart(shop);
        shop->state = 0x4e;
        /* fall through */
    case FCL_SHOP_STATE_POLL_BOOK:
        result = fclShopBookNodeTakeResult(shop);
        if (result != -1) {
            shop->state = 0x2a;
            fclShopBgNodeSetTarget(0, 0);
        }
        break;
    case FCL_SHOP_STATE_START_BOOK_REGIST:
        fclShopBookRegistNodeStart(shop);
        shop->state = 0x50;
        /* fall through */
    case FCL_SHOP_STATE_POLL_BOOK_REGIST:
        result = fclShopBookRegistNodeTakeResult(shop);
        if (result != -1) {
            shop->state = 0x2a;
            fclShopBgNodeSetTarget(0, 0);
        }
    }
    return 0;
}
#pragma pop
#pragma opt_lifetimes reset
#pragma opt_loop_invariants reset

// FUN_003E86C0
void fclShopLoadNodeStart(FclShopMain* shop)
{
    NmNodeDesc desc;
    NmNode* node;

    desc = sFclShopLoadNodeDesc;
    node = nmSeqCreateNode(gFclShopContext, FCL_SHOP_NODE_LOAD, &desc, 0, 2);
    if (shop != NULL)
    {
        shop->nodes[FCL_SHOP_NODE_LOAD - 1] = node;
    }
}

// FUN_003E8740
u32 fclShopLoadNodeTakeResult(FclShopMain* shop)
{
    NmNode* node;
    NmObject* obj;
    FclShopWork* work;
    u32 result;

    node = shop->nodes[FCL_SHOP_NODE_LOAD - 1];
    if (node == NULL || (obj = node->obj) == NULL)
    {
        result = 0xffffffff;
    }
    else if ((obj->flags & NM_OBJECT_FINISHED) != 0)
    {
        work = (FclShopWork*)nmSeqNodeGetWork(node);
        shop->nodes[FCL_SHOP_NODE_LOAD - 1] = NULL;
        result = work->result;
    }
    else
    {
        result = 0xffffffff;
    }
    return result;
}

// FUN_003E87C0
u32 fclShopLoadNodeInit(NmContext* ctx, NmNode* node)
{
    FclShopMain* shop;
    FclShopTableWork* work;
    s32 mode;

    shop = (FclShopMain*)nmSeqGetExtra(ctx);
    work = (FclShopTableWork*)nmSeqNodeGetWork(node);
    mode = shop->mode;
    work->mode = mode;
    work->schedule = &sFclShopLoadSchedules[mode];
    work->step = 0;
    work->unused004c = 0;
    work->phase = 0;
    return 0;
}

// FUN_003E8830
s32 fclShopLoadNodeDestroy(s32 unused, NmNode* trackId, s32 unusedChannel) {
    nmSeqNodeGetWork(trackId);
    return 0;
}

static const char sShopEpisodeMessageFormat[] = "facility/msg/AGS_%s";
static const char sShopMessageFormat[] = "facility/msg/%s";
static const char sShopEpisodePackageFormat[] = "facility/AGS_%s";
static const char sShopPackageFormat[] = "facility/%s";
static char sShopLoadFileFormat[4] = "%s";

/* measured: 003E8860 nd 22 -> 0; retain the base-first request indexing. */
#pragma push
#pragma opt_loop_invariants on
/* Phase 0 starts a schedule step and phase 1 polls it. Message files need only an archive-cache lookup:
 * phase 0 sets loaded, so phase 1 need not wait. Pharmacy order: scene (8, 4), fcl_drugstore.pak, sprite
 * sets, msg_drugstore.bmd in message slot 0, BG layout. Nonzero scenario mode prefixes the package and
 * message basenames with AGS_. FclShopTableWork +0x4c is zeroed at init and never read. */
// FUN_003E8860
NmCallback fclShopLoadNodeUpdate(NmContext *context, NmNode *node)
{
    FclShopMain *shop = nmSeqGetExtra(context);
    FclShopTableWork *loader = nmSeqNodeGetWork(node);
    const FclShopLoadStep *step;
    const FclShopLoadSchedule *schedule;
    u32 fileSize;
    char path[64];
    RwMatrix transform;

    for (;;) {
        s32 loaded = 0;
        schedule = loader->schedule;
        step = &schedule->steps[loader->step];
        switch (loader->phase) {
        case 0:
            switch (step->asset) {
            case FCL_SHOP_LOAD_PSSTATUS:
                switch (shop->mode) {
                case FCL_SHOP_ELIZABETH:
                    shop->statusTask = psStatusStart(shop->task, PS_STATUS_FACILITY_BOOK, 5, 5);
                    break;
                default:
                case FCL_SHOP_ANTIQUES:
                    shop->statusTask = psStatusStart(shop->task, PS_STATUS_FACILITY_ANTIQUE, 5, 5);
                    break;
                }
                break;
            case FCL_SHOP_LOAD_SPRITE_PACK: {
                const FclShopSpritePackFile *pack = fclGetSpritePackFile(loader->mode);
                fclSpritePackInit(pack, shop->cdvdHandle);
                break;
            }
            case FCL_SHOP_LOAD_MESSAGE_FILE:
                if (shop->messageFiles[step->minor].handle != NULL) {
                    K_Assert("fclShop.c", 0x8a2);
                }
                if (datGetScenarioMode() != 0) {
                    sprintf(path, sShopEpisodeMessageFormat, step->path);
                } else {
                    sprintf(path, sShopMessageFormat, step->path);
                }
                loaded = 1;
                shop->messageFiles[step->minor].data = H_Cdvd_CacheFindFile(path, &fileSize);
                if (shop->messageFiles[step->minor].data == NULL) {
                    K_Assert("fclShop.c", 0x8ad);
                }
                break;
            case FCL_SHOP_LOAD_MESSAGE_WINDOW:
                if (shop->messageFiles[step->minor].handle != NULL) {
                    K_Assert("fclShop.c", 0x8b3);
                }
                sprintf(path, sShopLoadFileFormat, step->path);
                loaded = 1;
                shop->messageFiles[step->minor].data = H_Cdvd_CacheFindFile(path, &fileSize);
                if (shop->messageFiles[step->minor].data == NULL) {
                    K_Assert("fclShop.c", 0x8b9);
                }
                break;
            case FCL_SHOP_LOAD_SCENE:
                MT_Scene_Load(step->major, step->minor);
                break;
            case FCL_SHOP_LOAD_BG_LAYOUT:
                fclShopBgNodeStartLayout(0);
                break;
            case FCL_SHOP_LOAD_PACKAGE:
                if (datGetScenarioMode() != 0) {
                    sprintf(path, sShopEpisodePackageFormat, step->path);
                } else {
                    sprintf(path, sShopPackageFormat, step->path);
                }
                shop->cdvdHandle = H_Cdvd_Request(path, HCDVD_FILEARCHIVE);
                break;
            }
            loader->phase = 1;
            /* fallthrough */
        case 1:
            switch (step->asset) {
            case FCL_SHOP_LOAD_PSSTATUS:
                if (psStatusIsLoaded(shop->statusTask) != 0) {
                    loaded = 1;
                }
                break;
            case FCL_SHOP_LOAD_SPRITE_PACK:
                if (fclSpritePackLoadCurrent() != 0) {
                    loaded = 1;
                }
                break;
            case FCL_SHOP_LOAD_MESSAGE_FILE:
                if (loaded != 0 || H_Cdvd_IsFileLoaded(shop->messageFiles[step->minor].handle) != 0) {
                    s32 slot = step->minor;
                    HCdvd *request = shop->messageFiles[slot].handle;
                    if (request != NULL) {
                        void *data = request->request.fileMemory;
                        shop->messageFiles[slot].data = data;
                    }
                    loaded = 1;
                }
                break;
            case FCL_SHOP_LOAD_MESSAGE_WINDOW:
                if (loaded != 0 || H_Cdvd_IsFileLoaded(shop->messageFiles[step->minor].handle) != 0) {
                    s32 slot = step->minor;
                    HCdvd *request = shop->messageFiles[slot].handle;
                    if (request != NULL) {
                        void *data = request->request.fileMemory;
                        shop->messageFiles[slot].data = data;
                    }
                    loaded = 1;
                    nmMesWindowInstallHandle(step->major, shop->messageFiles[step->minor].data);
                }
                break;
            case FCL_SHOP_LOAD_SCENE:
                if (MT_Scene_TryLoadFinish() != 0) {
                    fclApplyLoadedSceneCamera(&transform);
                    loaded = 1;
                }
                break;
            case FCL_SHOP_LOAD_BG_LAYOUT:
                if (fclShopBgNodeIsLayoutReady(0) != 0) {
                    loaded = 1;
                }
                break;
            case FCL_SHOP_LOAD_PACKAGE:
                if (loaded != 0 || H_Cdvd_IsFileLoaded(shop->cdvdHandle) != 0) {
                    if (shop->cdvdHandle != NULL) {
                        shop->package = shop->cdvdHandle->request.fileMemory;
                    }
                    loaded = 1;
                }
                break;
            }
            if (loaded != 0) {
                if (++loader->step >= loader->schedule->count) {
                    return nmStepDone;
                }
                loader->phase = 0;
            }
            break;
        }
        if (loaded == 0) {
            return NULL;
        }
    }
}
#pragma opt_loop_invariants reset
#pragma pop

/* Reached only through a shop function-pointer table, never by jal, which is why nothing
 * in this file references it. Retail 0x003e8e10 is `daddu $v0, $zero, $zero; jr $ra; nop`. */
// FUN_003E8E10
u32 fclShopLoadNodeDraw(void)
{
    return 0;
}

/* Create the ROOT node (top-level menu of the shop (the BUY / SELL / TALK / LEAVE menu, or the Elizabeth counter row
 * menu in mode 8)) of the shop's node sequence.
 * Copies sFclShopRootNodeDesc (key 'ROOT') to a stack NmNodeDesc and creates the node of kind 1 with
 * nmSeqCreateNode(gFclShopContext, 1, ..), storing it in FclShopMain.nodes[0]. */
// FUN_003E8E20
NmNode* fclShopRootNodeStart(FclShopMain* shop)
{
    NmNodeDesc desc;
    NmNode* node;
    FclShopMain* context;
    FclShopRootWork* work;

    K_ASSERT(shop != NULL, 0x922);
    context = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
    fclShopPlayScreenPanel(context, FCL_PANEL_ROOT, 0);
    node = shop->nodes[FCL_SHOP_NODE_ROOT - 1];
    if (node == NULL)
    {
        desc = sFclShopRootNodeDesc;
        node = nmSeqCreateNode(gFclShopContext, FCL_SHOP_NODE_ROOT, &desc, 0, 2);
        shop->nodes[FCL_SHOP_NODE_ROOT - 1] = node;
        if (shop->mode == FCL_SHOP_ANTIQUES)
        {
            context = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
            fclShopPlayScreenPanel(context, FCL_PANEL_PARTICLES, 0);
        }
    }
    else
    {
        work = (FclShopRootWork*)nmSeqNodeGetWork(node);
        if (shop->mode == FCL_SHOP_ELIZABETH)
        {
            nmCmdListUnlockInput(work->task->task);
            nmCmdListRequestOpen(work->task->task);
            fclRowMenuUpdateRowStates(work->task);
            fclRowMenuPlayEnterPanels(work->task);
            work->phase = 0;
        }
        else
        {
            nmCmdListUnlockInput(work->handles->owner);
            fclShopMenuRefresh(work->handles);
            nmCmdListRequestOpen(work->handles->owner);
            work->flags |= FCL_SHOP_NODE_WAITING;
            context = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
            fclShopPlayScreenPanel(context, 0, 1);
        }
    }
    return node;
}

/* Poll the ROOT node: -1 while it runs, else the value it finished with.
 * Reads FclShopMain.nodes[0]; returns -1 until the node has finished (NmObject.flags bit 3 or work flag 1), then
 * returns FclShopWork.result and keeps the node pointer (it only clears work flag 1). */
// FUN_003E8FF0
u32 fclShopRootNodeTakeResult(FclShopMain* owner)
{
    NmNode* node;
    NmObject* obj;
    FclShopWork* work;
    FclShopMain* shop;
    u32 result;
    node = owner->nodes[FCL_SHOP_NODE_ROOT - 1];
    if (node == NULL || (obj = node->obj) == NULL)
    {
        result = -1;
    }
    else
    {
        work = (FclShopWork*)nmSeqNodeGetWork(node);
        if ((obj->flags & NM_OBJECT_FINISHED) != 0 || (work->flags & FCL_SHOP_NODE_FINISHED) != 0)
        {
            shop = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
            fclShopPlayScreenPanel(shop, FCL_PANEL_ROOT, 1);
            work->flags &= ~1;
            result = work->result;
        }
        else
        {
            result = -1;
        }
    }
    return result;
}

// FUN_003E90B0
u32 fclShopRootNodeInit(NmContext* ctx, NmNode* node)
{
    FclShopMain* shop;
    FclShopRootWork* work;
    FclShopMain* context;

    shop = (FclShopMain*)nmSeqGetExtra(ctx);
    work = (FclShopRootWork*)nmSeqNodeGetWork(node);
    if (shop->mode == FCL_SHOP_ELIZABETH)
    {
        work->task = fclRowMenuCreate(FCL_ROW_MENU_ELIZABETH_MENU);
        context = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
        fclShopPlayScreenPanel(context, 0, 0);
        work->phase = 0;
    }
    else
    {
        work->handles = fclShopMenuCreate(shop->mode);
        work->flags |= FCL_SHOP_NODE_WAITING;
    }
    return 0;
}

// FUN_003E9160
u32 fclShopRootNodeDestroy(NmContext* ctx, NmNode* node)
{
    FclShopMain* shop;
    FclShopRootWork* work;
    FclShopMain* context;

    shop = (FclShopMain*)nmSeqGetExtra(ctx);
    work = (FclShopRootWork*)nmSeqNodeGetWork(node);
    if (shop->mode == FCL_SHOP_ELIZABETH)
    {
        fclRowMenuDestroy(work->task);
        context = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
        fclShopPlayScreenPanel(context, 1, 1);
    }
    else
    {
        fclShopMenuDestroy(work->handles);
    }
    return 0;
}

/* Input handling of the Elizabeth counter's top menu inside the ROOT node. */
// FUN_003E9200
u32 fclShopRootNodeUpdateRequestMenu(NmContext* ctx, NmNode* node)
{
    FclShopRootWork* work;
    NmContext* resource;
    FclRowMenu* item;
    NmNode* event;
    FclShopMain* context;
    u32 flag;
    s32 result;

    nmSeqGetExtra(ctx);
    work = (FclShopRootWork*)nmSeqNodeGetWork(node);
    resource = work->task->task;
    item = nmContextManager(resource)->work;
    result = fclRowMenuUpdate(item);
    if (result == 3)
    {
        return -1;
    }
    switch (work->phase)
    {
    case 0:
        if (fclPanelStreamIsSettled(item->result) == 0)
        {
            return 0;
        }
        context = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
        fclShopPlayScreenPanel(context, 1, 0);
        work->phase = 1;
        break;
    case 1:
        break;
    default:
        break;
    }
    event = nmCmdListGetConfirmed(resource);
    if (event != NULL)
    {
        flag = *(u32*)nmNodeObject(event)->params[1] & 1;
        if (flag == 0)
        {
            nmCmdListLockInput(resource);
            H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
            K_Scene_SetFieldResVisible(0, 1);
            SceneDraw_SetResVisible(RESRC_MAKE_TYPEID(0, RESRC_TYPE_MODELNPC), 0);
            SceneDraw_SetResVisible(RESRC_MAKE_TYPEID(1, RESRC_TYPE_MODELNPC), 0);
            SceneDraw_SetResVisible(RESRC_MAKE_TYPEID(2, RESRC_TYPE_MODELNPC), 0);
            nmCmdListRequestCloseAndFinish(resource);
            fclRowMenuPlayLeavePanels(item);
            context = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
            fclShopPlayScreenPanel(context, 1, 1);
            return event->id;
        }
        if (flag != 0)
        {
            H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_ERROR);
        }
    }
    else if (nmCmdListIsCancelled(resource) != 0)
    {
        nmCmdListLockInput(resource);
        H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
        nmCmdListRequestCloseAndFinish(resource);
        fclRowMenuPlayLeavePanels(item);
        context = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
        fclShopPlayScreenPanel(context, 1, 1);
        return 4;
    }
    else if (nmCmdListGetMovedForward(resource) != 0 || nmCmdListGetMovedBackward(resource) != 0)
    {
        H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
    }
    else if (nmCmdListWasPagedDown(resource) != 0 || nmCmdListWasPagedUp(resource) != 0)
    {
        H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_PAGE);
    }
    return 0;
}

/* Per-frame step of the ROOT node: top-level menu of the shop (the BUY / SELL / TALK / LEAVE menu, or the Elizabeth
 * counter row menu in mode 8). */
// FUN_003E94F0
u32 fclShopRootNodeUpdate(NmContext* ctx, NmNode* node)
{
    FclShopMain* shop;
    FclShopRootWork* work;
    s32 next;
    u32 flags;
    FclShopMain* current;

    shop = (FclShopMain*)nmSeqGetExtra(ctx);
    work = (FclShopRootWork*)nmSeqNodeGetWork(node);
    if (shop->mode == FCL_SHOP_ELIZABETH)
    {
        next = fclShopRootNodeUpdateRequestMenu(ctx, node);
        switch (next)
        {
        case 0:
            break;
        case -1:
            if ((work->flags & FCL_SHOP_NODE_WAITING) != 0)
            {
                flags = work->flags & ~2;
                work->flags = flags;
                work->flags = flags | 1;
                work->result = 4;
            }
            break;
        default:
            if (next == 4)
            {
                K_Scene_SetFieldResVisible(1, 1);
                SceneDraw_SetResVisible(RESRC_MAKE_TYPEID(0, RESRC_TYPE_MODELNPC), 1);
                SceneDraw_SetResVisible(RESRC_MAKE_TYPEID(1, RESRC_TYPE_MODELNPC), 1);
                SceneDraw_SetResVisible(RESRC_MAKE_TYPEID(2, RESRC_TYPE_MODELNPC), 1);
                current = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
                fclShopPlayScreenPanel(current, 0, 1);
                work->flags |= FCL_SHOP_NODE_WAITING;
            }
            else
            {
                work->flags |= FCL_SHOP_NODE_FINISHED;
                work->result = next;
            }
            break;
        }
    }
    else
    {
        if ((work->flags & FCL_SHOP_NODE_WAITING) != 0)
        {
            return 0;
        }
        next = fclShopMenuUpdate(work->handles);
        switch (next)
        {
        case 0:
            break;
        case -1:
            work->flags |= FCL_SHOP_NODE_WAITING;
            break;
        default:
            work->flags |= FCL_SHOP_NODE_FINISHED;
            work->result = next;
            if (next != 3)
            {
                current = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
                fclShopPlayScreenPanel(current, 0, 0);
            }
            break;
        }
    }
    return 0;
}

// FUN_003E96F0
u32 fclShopRootNodeDraw(NmContext* ctx, NmNode* node)
{
    FclShopMain* shop;
    FclShopRootWork* work;

    shop = (FclShopMain*)nmSeqGetExtra(ctx);
    work = (FclShopRootWork*)nmSeqNodeGetWork(node);
    if (shop->mode == FCL_SHOP_ELIZABETH)
    {
        fclRowMenuDraw(work->task);
    }
    else
    {
        if ((work->flags & FCL_SHOP_NODE_WAITING) != 0)
        {
            return 0;
        }
        fclShopMenuDraw(work->handles);
    }
    return 0;
}

// FUN_003E9790
void fclShopRootNodeResume(s32 enabled)
{
    FclShopMain* shop;
    FclShopWork* work;

    shop = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
    work = (FclShopWork*)nmSeqNodeGetWork(shop->nodes[FCL_SHOP_NODE_ROOT - 1]);
    if (enabled == 0)
    {
        work->flags &= ~2;
    }
}

// FUN_003E97F0
NmNode* fclShopBuyNodeStart(FclShopMain* owner)
{
    NmNodeDesc desc;
    NmNode* node;
    FclShopMain* shop;

    desc = sFclShopBuyNodeDesc;
    node = nmSeqCreateNode(gFclShopContext, FCL_SHOP_NODE_BUY, &desc, 0, 2);
    if (owner != NULL)
    {
        owner->nodes[FCL_SHOP_NODE_BUY - 1] = node;
    }
    nmSeqNodeGetWork(node);
    shop = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
    fclShopPlayScreenPanel(shop, FCL_PANEL_ITEM_LIST, 0);
    return node;
}

/* Poll the BUY node: -1 while it runs, else the value it finished with.
 * Reads FclShopMain.nodes[1]; returns -1 until the node has finished (NmObject.flags bit 3 or work flag 1), then
 * returns FclShopWork.result and clears nodes[1]. */
// FUN_003E98B0
u32 fclShopBuyNodeTakeResult(FclShopMain* owner)
{
    NmNode* node;
    NmObject* obj;
    FclShopWork* work;
    FclShopMain* shop;
    u32 result;
    node = owner->nodes[FCL_SHOP_NODE_BUY - 1];
    if (node == NULL || (obj = node->obj) == NULL)
    {
        result = -1;
    }
    else
    {
        work = (FclShopWork*)nmSeqNodeGetWork(node);
        if ((obj->flags & NM_OBJECT_FINISHED) != 0 || (work->flags & FCL_SHOP_NODE_FINISHED) != 0)
        {
            owner->nodes[FCL_SHOP_NODE_BUY - 1] = NULL;
            shop = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
            fclShopPlayScreenPanel(shop, FCL_PANEL_ITEM_LIST, 1);
            result = work->result;
        }
        else
        {
            result = -1;
        }
    }
    return result;
}

/* Create callback of the BUY node: initialises its work area. */
// FUN_003E9970
u32 fclShopBuyNodeInit(NmContext* ctx, NmNode* node)
{
    FclShopMain* shop;
    FclShopListNodeWork* work;
    s32 mode;
    s32 list;
    FclShopPartyList *handle;

    shop = (FclShopMain*)nmSeqGetExtra(ctx);
    mode = shop->mode;
    work = (FclShopListNodeWork*)nmSeqNodeGetWork(node);
    list = shop->state;
    if (list == FCL_SHOP_STATE_START_BUY_DEFAULT)
    {
        work->list = fclShopCreateBuyListOrCheckNewRows(mode, 0);
    }
    else if (list == FCL_SHOP_STATE_START_BUY_WEAPONS)
    {
        work->list = fclShopCreateBuyListOrCheckNewRows(mode, 1);
    }
    else if (list == FCL_SHOP_STATE_START_BUY_ARMOR)
    {
        work->list = fclShopCreateBuyListOrCheckNewRows(mode, 2);
    }
    if ((shop->mode == FCL_SHOP_POLICE_BOX) || (shop->mode == FCL_SHOP_BE_BLUE_V))
    {
        handle = fclShopPartyListCreate(mode);
        work->party = handle;
    }
    else
    {
        work->party = 0;
    }
    work->phase = 1;
    work->flags = work->flags | FCL_SHOP_NODE_WAITING;
    return 0;
}

// FUN_003E9A90
u32 fclShopBuyNodeDestroy(NmContext* ctx, NmNode* node)
{
    FclShopListNodeWork* work;

    work = (FclShopListNodeWork*)nmSeqNodeGetWork(node);
    nmCmdListDestroy(work->list);
    if (work->party != 0)
    {
        fclShopPartyListDestroy(work->party);
    }
    return 0;
}

/* Preserve the argument load order for the item and shop mode snapshots. */
#pragma push
#pragma opt_propagation off
// FUN_003E9AF0
NmCallback fclShopBuyNodeUpdate(NmContext *ctx, NmNode *node)
{
    FclShopMain *shop;
    FclShopListNodeWork *work;
    NmContext *list;
    FclShopPartyList *party;
    s32 previewDone;
    char text[32];

    shop = nmSeqGetExtra(ctx);
    previewDone = 0;
    work = nmSeqNodeGetWork(node);
    if ((work->flags & FCL_SHOP_NODE_WAITING) != 0) {
        return NULL;
    }
    list = work->list;
    party = work->party;
    if (fclShopBuyListStep(list) != 0) {
        return nmStepDone;
    }
    if (party != NULL) {
        previewDone = fclShopPartyListUpdate(party);
    }

    switch (work->phase) {
    case 0:
        break;
    case 1:
        if ((work->flags & FCL_SHOP_NODE_CLOSE_COMPARISON) != 0) {
            work->flags &= ~4U;
            fclShopComparisonClose(&work->comparison);
            nmCmdListRequestOpen(list);
        }
        work->phase = 2;
        nmCmdListUnlockInput(list);
        work->selection = NULL;
        /* fall through */
    case FCL_BUY_SELECT: {
        NmNode *selected = nmCmdListGetConfirmed(list);
        if (selected != NULL) {
            FclShopListNode *row = (FclShopListNode *)nmNodeObject(selected)->params[1];
            work->selection = selected;
            if ((row->flags & FCL_SHOP_ROW_LIMIT_REACHED) != 0) {
                work->phase = 7;
                nmCmdListLockInput(list);
                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_ERROR);
            } else if ((row->flags & FCL_SHOP_ROW_DIM) != 0) {
                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_ERROR);
            } else {
                s32 full = 0;
                if ((row->item.attrs & FCL_SHOP_ATTR_EQUIPMENT) != 0) {
                    if (datCountEquipments(PC_HERO) == 300) {
                        work->phase = 5;
                        full = 1;
                        H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_ERROR);
                    } else {
                        work->phase = 9;
                        H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
                    }
                    fclShopQuantitySetItem(&work->picker.quantity, &row->item);
                    work->picker.quantity.value = 1;
                    nmCmdListLockInput(list);
                } else {
                    work->phase = 3;
                    H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
                    fclShopSubtitleNodeRequestTransition(FCL_SUBTITLE_BUY_QUANTITY);
                    fclShopQuantitySetItem(&work->picker.quantity, &row->item);
                    fclShopQuantityOpen(&work->picker.quantity, 0);
                    fclShopListHideCursor(list);
                    nmCmdListLockInput(list);
                }
                if (full != 0) {
                    fclShopMoneyNodeSetPrice(0);
                } else {
                    fclShopMoneyNodeSetPrice(work->picker.quantity.item.price * work->picker.quantity.value);
                }
            }
        } else if (nmCmdListIsCancelled(list) != 0) {
            work->phase = 0;
            nmCmdListRequestCloseAndFinish(list);
            work->flags |= FCL_SHOP_NODE_FINISHED;
            H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
        } else if ((nmCmdListGetStatus(list) & NMCMD_DISPLAY_SHOWN) != 0 &&
                   ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_L1) != 0 ||
                    (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_L1) != 0 ||
                    (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_R1) != 0 ||
                    (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_R1) != 0)) {
            s32 mode = shop->mode;
            if (mode != FCL_SHOP_POLICE_BOX && mode != FCL_SHOP_BE_BLUE_V) {
                break;
            }
            {
                work->phase = 11;
                nmCmdListRequestClose(list);
                fclShopMoneyNodeRequestSlide(3);
                fclShopMoneyNodeRequestSlide(1);
            }
        }
        break;
    }
    case FCL_BUY_BEGIN_QUANTITY:
        work->phase = 4;
        /* fall through */
    case FCL_BUY_QUANTITY:
        switch (fclShopQuantityPanelUpdate(&work->picker)) {
        case 1:
            work->phase = 17;
            fclShopAddMoney(-work->picker.quantity.item.price, work->picker.quantity.value);
            fclShopAddItem(work->picker.quantity.item.id, work->picker.quantity.value);
            fclShopRefreshRowStates(list);
            fclShopListShowCursor(list);
            fclShopSubtitleNodeRequestTransition(FCL_SUBTITLE_BUY_LIST);
            break;
        case 2:
            work->phase = 1;
            nmCmdListUnlockInput(list);
            fclShopListShowCursor(list);
            fclShopSubtitleNodeRequestTransition(FCL_SUBTITLE_BUY_LIST);
            break;
        }
        break;
    case FCL_BUY_ENTER_PARTY:
        if ((nmCmdListGetStatus(list) & NMCMD_STATUS_SHOWN_OR_FADING_MASK) != 0) {
            break;
        }
        fclShopPartyListShow(party);
        work->phase = 12;
        fclShopPlayScreenPanel(nmSeqGetExtra(gFclShopContext), FCL_PANEL_ITEM_LIST, 1);
        fclShopPlayScreenPanel(nmSeqGetExtra(gFclShopContext), FCL_PANEL_PARTY, 0);
        /* fall through */
    case FCL_BUY_PARTY:
        if (previewDone != 0) {
            fclShopPlayScreenPanel(nmSeqGetExtra(gFclShopContext), FCL_PANEL_ITEM_LIST, 0);
            fclShopPlayScreenPanel(nmSeqGetExtra(gFclShopContext), FCL_PANEL_PARTY, 1);
            work->phase = 1;
            nmCmdListRequestOpen(list);
            fclShopMoneyNodeRequestSlide(2);
            fclShopMoneyNodeRequestSlide(0);
        }
        break;
    case FCL_BUY_ASK_PURCHASE:
        work->phase = 10;
        sprintf(text, sFclShopDecimalFormat, work->picker.quantity.item.price * work->picker.quantity.value);
        nmMesWindowSetCurrentString(0, text);
        nmMesWindowRequestCurrentMessage(4);
        nmMesWindowQueueCurrentChoice(0);
        nmMesWindowSetCurrentDefaultChoice(0);
        /* fall through */
    case FCL_BUY_PURCHASE_CHOICE:
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowCloseCurrentAndReleaseRowText();
            if (nmMesWindowGetCurrentChoice() == 0) {
                s32 mode;
                fclShopAddMoney(-work->picker.quantity.item.price, work->picker.quantity.value);
                work->purchaseId = fclShopAddItem(work->picker.quantity.item.id, work->picker.quantity.value);
                fclShopRefreshRowStates(list);
                mode = shop->mode;
                if (!((mode != FCL_SHOP_POLICE_BOX && mode != FCL_SHOP_BE_BLUE_V) ||
                      (datGetItemEquipMask(work->picker.quantity.item.id) & 0x20) == 0)) {
                    work->phase = 13;
                    fclShopComparisonStart(&work->comparison, &work->picker.quantity.item);
                    nmCmdListRequestClose(list);
                } else {
                    work->phase = 17;
                }
            } else {
                work->phase = 1;
            }
            fclShopMoneyNodeSetPrice(0);
        }
        break;
    case FCL_BUY_SHOW_EQUIP_FULL:
        work->phase = 6;
        nmMesWindowRequestCurrentMessage(9);
        /* fall through */
    case FCL_BUY_WAIT_EQUIP_FULL:
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowCloseCurrentAndReleaseRowText();
            work->phase = 1;
        }
        break;
    case FCL_BUY_SHOW_ROW_LIMIT:
        work->phase = 8;
        nmMesWindowRequestCurrentMessage(2);
        /* fall through */
    case FCL_BUY_WAIT_ROW_LIMIT:
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowCloseCurrentAndReleaseRowText();
            work->phase = 1;
        }
        break;
    case FCL_BUY_ASK_EQUIP:
        work->phase = 14;
        {
            s32 equipPrompts[4] = { 12, 13, 13, 14 }; /* 006A70A0 */
            nmMesWindowRequestCurrentMessage(equipPrompts[(s32)(work->picker.quantity.item.attrs & FCL_SHOP_ATTR_CATEGORY_MASK) >> 8]);
        }
        nmMesWindowQueueCurrentChoice(0);
        nmMesWindowSetCurrentDefaultChoice(0);
        work->flags |= FCL_SHOP_NODE_CLOSE_COMPARISON;
        /* fall through */
    case FCL_BUY_EQUIP_CHOICE:
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowCloseCurrentAndReleaseRowText();
            if (nmMesWindowGetCurrentChoice() == 0) {
                s16 slot;
                s16 equipmentId;
                FclShopListMeta *member;
                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_EQUIP);
                slot = (s32)(work->picker.quantity.item.attrs & FCL_SHOP_ATTR_CATEGORY_MASK) >> 8;
                equipmentId = work->purchaseId;
                datSetEquipmentIdx(PC_HERO, slot, equipmentId);
                member = work->party->owner->list.head->obj;
                fclShopRefreshMemberEquipmentRows(PC_HERO, member);
                work->phase = 15;
            } else {
                work->phase = 17;
            }
        }
        break;
    case FCL_BUY_SHOW_EQUIPPED:
        work->phase = 16;
        nmMesWindowRequestCurrentMessage(15);
        /* fall through */
    case FCL_BUY_WAIT_EQUIPPED:
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowCloseCurrentAndReleaseRowText();
            work->phase = 17;
        }
        break;
    case FCL_BUY_SHOW_AFTER_PURCHASE: {
        s32 message;
        s16 itemId;
        work->phase = 18;
        itemId = work->picker.quantity.item.id;
        message = fclShopGetAfterPurchaseMessageId(shop->mode, itemId);
        if (message == -1) {
            work->phase = 21;
            break;
        }
        nmMesWindowRequestCurrentMessage(message);
        /* fall through */
    }
    case FCL_BUY_WAIT_AFTER_PURCHASE:
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowCloseCurrentAndReleaseRowText();
            work->phase = 21;
        }
        break;
    case FCL_BUY_CHECK_RANK: {
        s32 mode = shop->mode;
        s16 itemId = work->picker.quantity.item.id;
        fclShopAddSocialLinkPoints(mode, itemId);
        if (fclShopHasPendingLinkRankUp(shop->mode) != 0) {
            work->phase = 19;
        } else {
            work->phase = 1;
        }
        break;
    }
    case FCL_BUY_SHOW_RANK: {
        s32 message;
        work->phase = 20;
        message = fclShopGetLinkRankMessageId(shop->mode, 0);
        if (message != -1) {
            nmMesWindowRequestCurrentMessage(message);
        }
        /* fall through */
    }
    case FCL_BUY_WAIT_RANK:
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowCloseCurrentAndReleaseRowText();
            nmCmdListRequestCloseAndFinish(list);
            work->flags |= FCL_SHOP_NODE_FINISHED;
            shop->flags |= FCL_SHOP_MAIN_RANK_UP_PENDING;
        }
        break;
    }
    fclShopComparisonUpdate(&work->comparison);
    return NULL;
}
#pragma pop
#pragma opt_propagation reset

// FUN_003EA4D0
u32 fclShopBuyNodeDraw(NmContext* ctx, NmNode* node)
{
    FclShopListNodeWork* work;
    FclShopPartyList *handle;

    work = (FclShopListNodeWork*)nmSeqNodeGetWork(node);
    if ((work->flags & FCL_SHOP_NODE_WAITING) != 0)
    {
        return 0;
    }
    nmCmdListDraw(work->list);
    handle = work->party;
    if (handle != 0)
    {
        fclShopPartyListDraw(handle);
    }
    fclShopQuantityPanelDraw(&work->picker);
    fclShopComparisonDraw(&work->comparison);
    return 0;
}

// FUN_003EA560
u32 fclShopBuyNodeResume(int command)
{
    FclShopMain* shop;
    FclShopListNodeWork* work;

    shop = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
    work = (FclShopListNodeWork*)nmSeqNodeGetWork(shop->nodes[FCL_SHOP_NODE_BUY - 1]);
    switch (command)
    {
    case 0:
        work->flags &= ~2;
        break;
    case 1:
        if ((*(u32*)nmContextManager(work->list)->work & 2) != 0)
        {
            return 1;
        }
        break;
    }
    return 0;
}

// FUN_003EA600
NmNode* fclShopSellNodeStart(FclShopMain* owner)
{
    NmNodeDesc desc;
    NmNode* node;
    FclShopMain* shop;

    desc = sFclShopSellNodeDesc;
    node = nmSeqCreateNode(gFclShopContext, FCL_SHOP_NODE_SELL, &desc, 0, 2);
    if (owner != NULL)
    {
        owner->nodes[FCL_SHOP_NODE_SELL - 1] = node;
    }
    shop = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
    fclShopPlayScreenPanel(shop, FCL_PANEL_SELL, 0);
    return node;
}

/* Poll the SELL node: -1 while it runs, else the value it finished with.
 * Reads FclShopMain.nodes[2]; returns -1 until the node has finished (NmObject.flags bit 3 or work flag 1), then
 * returns FclShopWork.result and clears nodes[2]. */
// FUN_003EA6B0
u32 fclShopSellNodeTakeResult(FclShopMain* owner)
{
    NmNode* node;
    NmObject* obj;
    FclShopWork* work;
    FclShopMain* shop;
    u32 result;
    node = owner->nodes[FCL_SHOP_NODE_SELL - 1];
    if (node == NULL || (obj = node->obj) == NULL)
    {
        result = -1;
    }
    else
    {
        work = (FclShopWork*)nmSeqNodeGetWork(node);
        if ((obj->flags & NM_OBJECT_FINISHED) != 0 || (work->flags & FCL_SHOP_NODE_FINISHED) != 0)
        {
            shop = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
            fclShopPlayScreenPanel(shop, FCL_PANEL_SELL, 1);
            owner->nodes[FCL_SHOP_NODE_SELL - 1] = NULL;
            result = work->result;
        }
        else
        {
            result = -1;
        }
    }
    return result;
}

// FUN_003EA770
u32 fclShopSellNodeInit(NmContext* ctx, NmNode* node)
{
    FclShopMain* shop;
    FclShopSeqWork* work;

    shop = (FclShopMain*)nmSeqGetExtra(ctx);
    work = (FclShopSeqWork*)nmSeqNodeGetWork(node);
    work->seq = fclShopCreateSellList(shop->mode);
    work->phase = 1;
    work->flags = work->flags | FCL_SHOP_SEQ_SUPPRESS_DRAW;
    return 0;
}

// FUN_003EA7E0
u32 fclShopSellNodeDestroy(NmContext* ctx, NmNode* node)
{
    FclShopSeqWork* work;

    work = (FclShopSeqWork*)nmSeqNodeGetWork(node);
    nmCmdListDestroy(work->seq);
    return 0;
}

// FUN_003EA820


NmCallback fclShopSellNodeUpdate(NmContext* ctx, NmNode* node)
{
    FclShopBuyWork* work;
    NmContext* resource;
    NmNode* object;
    FclShopListNode* item;
    char text[32];

    work = (FclShopBuyWork*)nmSeqNodeGetWork(node);
    if ((work->flags & 2) != 0)
    {
        return NULL;
    }

    resource = work->resource;
    if (fclShopSellListStep(resource) != 0)
    {
        return nmStepDone;
    }

    switch (work->phase)
    {
    case 1:
        work->phase = 2;
        nmCmdListUnlockInput(resource);
        work->selection = 0;
        /* fallthrough */
    case FCL_SELL_SELECT:
        object = nmCmdListGetConfirmed(resource);
        if (object != NULL)
        {
            item = (FclShopListNode*)nmNodeObject(object)->params[1];
            work->selection = object;
            if ((item->flags & FCL_SHOP_ROW_CURRENT) != 0)
            {
                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_ERROR);
                work->phase = 3;
                nmCmdListLockInput(resource);
                break;
            }
            if ((item->flags & FCL_SHOP_ROW_DIM) != 0)
            {
                break;
            }
            if ((item->item.attrs & FCL_SHOP_ATTR_EQUIPMENT) != 0)
            {
                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
                work->phase = 7;
                fclShopQuantitySetItem(&work->picker.quantity, &item->item);
                work->picker.quantity.value = 1;
                nmCmdListLockInput(resource);
                break;
            }

            H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
            work->phase = 5;
            fclShopSubtitleNodeRequestTransition(FCL_SUBTITLE_SELL_QUANTITY);
            fclShopQuantitySetItem(&work->picker.quantity, &item->item);
            fclShopQuantityOpen(&work->picker.quantity, 1);
            fclShopListHideCursor(resource);
            nmCmdListLockInput(resource);
            break;
        }

        if (nmCmdListIsCancelled(resource) != 0)
        {
            work->phase = 0;
            nmCmdListRequestCloseAndFinish(resource);
            work->flags |= 1;
            H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
        }
        break;
    case FCL_SELL_SHOW_CURRENT_ERROR:
        work->phase = 4;
        nmMesWindowRequestCurrentMessage(10);
        /* fallthrough */
    case FCL_SELL_WAIT_CURRENT_ERROR:
        if (nmMesWindowCurrentOpenState() == 0)
        {
            nmMesWindowCloseCurrentAndReleaseRowText();
            work->phase = 1;
        }
        break;

    case FCL_SELL_BEGIN_QUANTITY:
        work->phase = 6;
        /* fallthrough */
    case FCL_SELL_QUANTITY:
        switch (fclShopQuantityPanelUpdate(&work->picker))
        {
        case 1:
            work->phase = 1;
            fclShopAddMoney(work->picker.quantity.item.price, work->picker.quantity.value);
            fclShopRemoveItem(&work->picker.quantity.item, work->picker.quantity.value);
            fclShopRefreshSellRow(resource, work->selection);
            fclShopListShowCursor(resource);
            fclShopSubtitleNodeRequestTransition(FCL_SUBTITLE_SELL_LIST);
            break;
        case 2:
            work->phase = 1;
            nmCmdListUnlockInput(resource);
            fclShopListShowCursor(resource);
            fclShopSubtitleNodeRequestTransition(FCL_SUBTITLE_SELL_LIST);
            break;
        }
        break;
    case FCL_SELL_ASK_SALE:
        work->phase = 8;
        fclShopMoneyNodeSetPrice(work->picker.quantity.item.price * work->picker.quantity.value);
        sprintf(text, sFclShopDecimalFormat,
                work->picker.quantity.item.price * work->picker.quantity.value);
        nmMesWindowSetCurrentString(0, text);
        nmMesWindowRequestCurrentMessage(6);
        nmMesWindowQueueCurrentChoice(0);
        nmMesWindowSetCurrentDefaultChoice(0);
        /* fallthrough */
    case FCL_SELL_SALE_CHOICE:
        if (nmMesWindowCurrentOpenState() == 0)
        {
            nmMesWindowCloseCurrentAndReleaseRowText();
            if (nmMesWindowGetCurrentChoice() == 0)
            {
                fclShopAddMoney(work->picker.quantity.item.price, work->picker.quantity.value);
                fclShopRemoveItem(&work->picker.quantity.item, work->picker.quantity.value);
                fclShopRefreshSellRow(resource, work->selection);
            }
            work->phase = 1;
            fclShopMoneyNodeSetPrice(0);
        }
        break;
    }

    return NULL;
}

// FUN_003EAC40
u32 fclShopSellNodeDraw(NmContext* ctx, NmNode* node)
{
    FclShopQuantitySeqWork* work;

    work = (FclShopQuantitySeqWork*)nmSeqNodeGetWork(node);
    if ((work->flags & 2) != 0)
    {
        return 0;
    }
    nmCmdListDraw(work->seq);
    fclShopQuantityPanelDraw(&work->picker);
    return 0;
}

// FUN_003EACB0
void fclShopSellNodeResume(s32 enabled)
{
    FclShopMain* shop;
    FclShopWork* work;

    shop = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
    work = (FclShopWork*)nmSeqNodeGetWork(shop->nodes[FCL_SHOP_NODE_SELL - 1]);
    if (enabled == 0)
    {
        work->flags &= ~2;
    }
}

// FUN_003EAD10
NmNode* fclShopArmsCombineNodeStart(FclShopMain* owner)
{
    NmNodeDesc desc;
    NmNode* node;
    FclShopMain* shop;

    desc = sFclShopArmsCombineNodeDesc;
    node = nmSeqCreateNode(gFclShopContext, FCL_SHOP_NODE_ARMSCOMBINE, &desc, 0, 2);
    if (owner != NULL)
    {
        owner->nodes[FCL_SHOP_NODE_ARMSCOMBINE - 1] = node;
    }
    shop = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
    fclShopPlayScreenPanel(shop, FCL_PANEL_ITEM_LIST, 0);
    nmSeqNodeGetWork(node);
    return node;
}

/* Poll the ARMSCOMBINE node: -1 while it runs, else the value it finished with.
 * Reads FclShopMain.nodes[6]; returns -1 until the node has finished (NmObject.flags bit 3 or work flag 1), then
 * returns FclShopWork.result (1 when work flag 8 is set) and clears nodes[6]. */
// FUN_003EADD0
u32 fclShopArmsCombineNodeTakeResult(FclShopMain* owner)
{
    NmNode* node;
    NmObject* obj;
    FclShopWork* work;
    FclShopMain* shop;
    u32 result;
    node = owner->nodes[FCL_SHOP_NODE_ARMSCOMBINE - 1];
    if (node == NULL || (obj = node->obj) == NULL)
    {
        result = -1;
    }
    else
    {
        work = (FclShopWork*)nmSeqNodeGetWork(node);
        if ((obj->flags & NM_OBJECT_FINISHED) != 0 || (work->flags & FCL_SHOP_NODE_FINISHED) != 0)
        {
            owner->nodes[FCL_SHOP_NODE_ARMSCOMBINE - 1] = NULL;
            shop = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
            fclShopPlayScreenPanel(shop, FCL_PANEL_ITEM_LIST, 1);
            if ((work->flags & FCL_SHOP_NODE_REPORT_ONE) != 0)
            {
                result = 1;
            }
            else
            {
                result = work->result;
            }
        }
        else
        {
            result = -1;
        }
    }
    return result;
}

// FUN_003EAEB0
u32 fclShopArmsCombineNodeInit(NmContext* ctx, NmNode* node)
{
    FclShopMain* shop;
    FclShopSeqWork* work;
    s32 mode;

    shop = (FclShopMain*)nmSeqGetExtra(ctx);
    mode = shop->mode;
    work = (FclShopSeqWork*)nmSeqNodeGetWork(node);
    work->seq = fclShopCreateWeaponFusionBaseList(mode);
    work->extra = 0;
    work->phase = 1;
    work->flags = work->flags | FCL_SHOP_SEQ_SUPPRESS_DRAW;
    return 0;
}

// FUN_003EAF30
u32 fclShopArmsCombineNodeDestroy(NmContext* ctx, NmNode* node)
{
    FclShopSeqWork* work;

    work = (FclShopSeqWork*)nmSeqNodeGetWork(node);
    nmCmdListDestroy(work->seq);
    if (work->extra != 0)
    {
        nmCmdListDestroy(work->extra);
    }
    return 0;
}

// FUN_003EAF90
NmCallback fclShopArmsCombineNodeUpdate(NmContext *ctx, NmNode *node)
{
    FclShopMain *shop = nmSeqGetExtra(ctx);
    FclShopItemTradeWork *work = nmSeqNodeGetWork(node);
    NmContext *personaList;
    char text[32];

    if ((work->flags & FCL_SHOP_NODE_WAITING) != 0) {
        return NULL;
    }
    if (fclShopArmsCombineBaseListStep(work->seq) != 0) {
        return nmStepDone;
    }
    personaList = work->extra;
    if (personaList != NULL && fclShopArmsCombinePersonaListStep(personaList) != 0) {
        nmCmdListDestroy(work->extra);
        work->extra = NULL;
    }
    switch (work->phase) {
    case 0:
        work->flags |= FCL_SHOP_NODE_FINISHED;
        break;
    case 1:
        nmCmdListUnlockInput(work->seq);
        work->phase = 2;
        /* fall through */
    case FCL_ARMS_SELECT_BASE: {
        NmContext *list = work->seq;
        NmNode *row = nmCmdListGetConfirmed(list);
        if (row != NULL) {
            H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
            work->selection = row;
            work->phase = 5;
            nmCmdListLockInput(list);
            nmCmdListRequestClose(list);
            fclShopBgNodeSetTarget(0, FCL_BG_TARGET_BASE_TO_PERSONA);
        } else if (nmCmdListIsCancelled(list) != 0) {
            work->phase = 0;
            H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
            nmCmdListRequestCloseAndFinish(list);
            work->flags |= FCL_SHOP_NODE_FINISHED;
        }
        break;
    }
    case FCL_ARMS_ENTER_PERSONAS:
        fclShopPlayScreenPanel(nmSeqGetExtra(gFclShopContext), FCL_PANEL_ITEM_LIST, 1);
        fclShopPlayScreenPanel(nmSeqGetExtra(gFclShopContext), FCL_PANEL_FUSION_PERSONAS, 0);
        if (work->extra == NULL) {
            FclShopListNode *row = (FclShopListNode *)nmNodeObject(work->selection)->params[1];
            work->extra = fclShopCreateFusionPersonaList(0, &row->item);
        }
        nmCmdListUnlockInput(work->extra);
        work->phase = 6;
        /* fall through */
    case FCL_ARMS_SELECT_PERSONA: {
        NmContext *list = work->extra;
        NmNode *row = nmCmdListGetConfirmed(list);
        if (row != NULL) {
            FclShopSkillNode *candidate = (FclShopSkillNode *)nmNodeObject(row)->params[1];
            work->selection = row;
            if ((candidate->flags & FCL_SHOP_ROW_DIM) == 0) {
                FclShopListNode *itemRow;
                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
                work->phase = 11;
                nmCmdListLockInput(list);
                nmCmdListRequestClose(list);
                itemRow = (FclShopListNode *)nmNodeObject(work->seq->list.cursor)->params[1];
                fclShopBuildWeaponFusionResult(&work->source, &itemRow->item, candidate->persona);
                fclShopMakeItemFromSource(&work->source, &work->item);
                fclShopBgNodeSetTarget(0, FCL_BG_TARGET_PERSONA_TO_PREVIEW);
            }
        } else if (nmCmdListIsCancelled(list) != 0) {
            H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
            nmCmdListRequestCloseAndFinish(list);
            work->phase = 1;
            nmCmdListRequestOpen(work->seq);
            fclShopBgNodeSetTarget(0, FCL_BG_TARGET_PERSONA_TO_BASE);
            fclShopPlayScreenPanel(nmSeqGetExtra(gFclShopContext), FCL_PANEL_ITEM_LIST, 0);
            fclShopPlayScreenPanel(nmSeqGetExtra(gFclShopContext), FCL_PANEL_FUSION_PERSONAS, 1);
        } else if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_TRIANGLE) != 0 ||
                   (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_TRIANGLE) != 0) {
            FclShopSkillNode *candidate;
            H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CUE_3);
            work->phase = 7;
            nmCmdListRequestClose(work->extra);
            fclShopBgNodeSetTarget(0, FCL_BG_TARGET_SHOW_STATUS);
            candidate = (FclShopSkillNode *)nmNodeObject(work->extra->list.cursor)->params[1];
            psStatusSetStateON(shop->statusTask, PS_STATUS_FADE_IN);
            psStatusSetPreview(shop->statusTask, candidate->persona, NULL);
        }
        break;
    }
    case FCL_ARMS_SHOW_EQUIPPED_WEAPON:
        work->phase = 4;
        nmMesWindowRequestCurrentMessage(26);
        /* fall through */
    case FCL_ARMS_WAIT_EQUIPPED_WEAPON:
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowCloseCurrentAndReleaseRowText();
            work->phase = 11;
        }
        break;
    case FCL_ARMS_SHOW_EQUIPPED_PERSONA:
        work->phase = 10;
        nmMesWindowRequestCurrentMessage(27);
        /* fall through */
    case FCL_ARMS_WAIT_EQUIPPED_PERSONA:
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowCloseCurrentAndReleaseRowText();
            work->phase = 11;
        }
        break;
    case FCL_ARMS_ENTER_STATUS:
        work->phase = 8;
        fclShopPlayScreenPanel(nmSeqGetExtra(gFclShopContext), FCL_PANEL_FUSION_PERSONAS, 1);
        fclShopPlayScreenPanel(nmSeqGetExtra(gFclShopContext), FCL_PANEL_FUSION_STATUS, 0);
        /* fall through */
    case FCL_ARMS_STATUS:
        if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) != 0 ||
            (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_CIRCLE) != 0) {
            fclShopPlayScreenPanel(nmSeqGetExtra(gFclShopContext), FCL_PANEL_FUSION_PERSONAS, 0);
            fclShopPlayScreenPanel(nmSeqGetExtra(gFclShopContext), FCL_PANEL_FUSION_STATUS, 1);
            H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CLOSE);
            work->phase = 5;
            nmCmdListRequestOpen(work->extra);
            fclShopBgNodeSetTarget(0, FCL_BG_TARGET_HIDE_STATUS);
            psStatusSetStateON(shop->statusTask, PS_STATUS_FADE_OUT);
        }
        break;
    case FCL_ARMS_WAIT_PREVIEW:
        if (fclShopBgNodeIsDispatchingEvents(0) != 0) {
            break;
        }
        work->phase = 12;
        fclShopPlayScreenPanel(nmSeqGetExtra(gFclShopContext), FCL_PANEL_FUSION_PERSONAS, 1);
        fclShopPlayScreenPanel(nmSeqGetExtra(gFclShopContext), FCL_PANEL_FUSION_PREVIEW, 0);
        /* fall through */
    case FCL_ARMS_PREVIEW:
        if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) != 0 ||
            (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_CROSS) != 0) {
            FclShopListNode *itemRow;
            s16 slot;
            H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
            itemRow = (FclShopListNode *)nmNodeObject(work->seq->list.cursor)->params[1];
            if ((itemRow->flags & FCL_SHOP_ROW_CURRENT) != 0) {
                slot = itemRow->item.slot;
                if (slot == (s16)datGetEquipmentIdx(PC_HERO, EQUIPMENT_TYPE_WEAPON)) {
                    work->phase = 3;
                    break;
                }
            }
            {
                FclShopSkillNode *candidate = (FclShopSkillNode *)nmNodeObject(work->extra->list.cursor)->params[1];
                if ((candidate->flags & FCL_SHOP_ROW_CURRENT) != 0) {
                    work->phase = 9;
                } else {
                    work->phase = 13;
                }
            }
        } else if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) != 0 ||
                   (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_CIRCLE) != 0) {
            H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
            work->phase = 5;
            nmCmdListRequestOpen(work->extra);
            work->flags &= ~4U;
            fclShopBgNodeSetTarget(0, FCL_BG_TARGET_PREVIEW_TO_PERSONA);
            fclShopPlayScreenPanel(nmSeqGetExtra(gFclShopContext), FCL_PANEL_FUSION_PERSONAS, 0);
            fclShopPlayScreenPanel(nmSeqGetExtra(gFclShopContext), FCL_PANEL_FUSION_PREVIEW, 1);
        }
        break;
    case FCL_ARMS_ASK_FUSION:
        work->phase = 14;
        nmMesWindowSetCurrentValue(0, (s8)work->item.kind, ITF_MES_VAR_RAW_VALUE);
        nmMesWindowSetCurrentValue(1, work->item.id, ITF_MES_VAR_RAW_VALUE);
        if (fclShopIsFusionUnlockFlagUnset(work->item.id) != 0) {
            nmMesWindowRequestCurrentMessage(17);
        } else {
            nmMesWindowRequestCurrentMessage(18);
        }
        nmMesWindowQueueCurrentChoice(0);
        nmMesWindowSetCurrentDefaultChoice(0);
        /* fall through */
    case FCL_ARMS_FUSION_CHOICE:
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowCloseCurrentAndReleaseRowText();
            if (nmMesWindowGetCurrentChoice() == 0) {
                work->phase = 15;
            } else {
                work->phase = 11;
            }
        }
        break;
    case FCL_ARMS_SHOW_DELIVERY: {
        s32 quantity;
        work->phase = 16;
        quantity = 1;
        if ((work->source.tradeFlags & FCL_TRADE_TWO_DAY_DELIVERY) != 0) {
            quantity = 2;
        }
        sprintf(text, sFclShopDecimalFormat, quantity);
        nmMesWindowSetCurrentString(0, text);
        nmMesWindowRequestCurrentMessage(19);
        /* fall through */
    }
    case FCL_ARMS_WAIT_DELIVERY:
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowCloseCurrentAndReleaseRowText();
            work->phase = 17;
            work->flags &= ~4U;
            work->flags |= FCL_SHOP_NODE_REPORT_ONE;
            datSetShopDelivery(&work->source);
            fclShopBgNodeSetTarget(0, FCL_BG_TARGET_SUBMIT_DELIVERY);
            fclShopPlayScreenPanel(nmSeqGetExtra(gFclShopContext), FCL_PANEL_ROOT, 0);
            fclShopPlayScreenPanel(nmSeqGetExtra(gFclShopContext), FCL_PANEL_FUSION_PREVIEW, 1);
        }
        break;
    case FCL_ARMS_CONSUME_INPUTS: {
        FclShopSkillNode *candidate;
        FclShopListNode *itemRow;
        work->phase = 0;
        candidate = (FclShopSkillNode *)nmNodeObject(work->extra->list.cursor)->params[1];
        datPersonaRemoveHeroPersonaById(candidate->persona->id);
        itemRow = (FclShopListNode *)nmNodeObject(work->seq->list.cursor)->params[1];
        fclShopRemoveItem(&itemRow->item, 1);
        nmCmdListRequestCloseAndFinish(work->seq);
        break;
    }
    }
    return NULL;
}

// FUN_003EB940
u32 fclShopArmsCombineNodeDraw(NmContext* ctx, NmNode* node)
{
    FclShopSeqWork* work;
    NmContext* secondary;

    work = (FclShopSeqWork*)nmSeqNodeGetWork(node);
    if ((work->flags & FCL_SHOP_SEQ_SUPPRESS_DRAW) != 0)
    {
        return 0;
    }
    nmCmdListDraw(work->seq);
    secondary = work->extra;
    if (secondary != 0)
    {
        nmCmdListDraw(secondary);
    }
    return 0;
}

// FUN_003EB9B0
void fclShopArmsCombineNodeResume(s32 enabled)
{
    FclShopMain* shop;
    FclShopWork* work;

    shop = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
    work = (FclShopWork*)nmSeqNodeGetWork(shop->nodes[FCL_SHOP_NODE_ARMSCOMBINE - 1]);
    if (enabled == 0)
    {
        work->flags &= ~2;
    }
}

// FUN_003EBA10
NmNode* fclShopTradeNodeStart(FclShopMain* owner)
{
    NmNodeDesc desc;
    NmNode* node;
    FclShopMain* shop;

    desc = sFclShopTradeNodeDesc;
    node = nmSeqCreateNode(gFclShopContext, FCL_SHOP_NODE_TRADE, &desc, 0, 2);
    if (owner != NULL)
    {
        owner->nodes[FCL_SHOP_NODE_TRADE - 1] = node;
    }
    nmSeqNodeGetWork(node);
    shop = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
    fclShopPlayScreenPanel(shop, FCL_PANEL_TRADE, 0);
    return node;
}

/* Poll the TRADE node: -1 while it runs, else the value it finished with.
 * Reads FclShopMain.nodes[5]; returns -1 until the node has finished (NmObject.flags bit 3 or work flag 1), then
 * returns FclShopWork.result and clears nodes[5]. */
// FUN_003EBAD0
u32 fclShopTradeNodeTakeResult(FclShopMain* owner)
{
    NmNode* node;
    NmObject* obj;
    FclShopWork* work;
    FclShopMain* shop;
    u32 result;
    node = owner->nodes[FCL_SHOP_NODE_TRADE - 1];
    if (node == NULL || (obj = node->obj) == NULL)
    {
        result = -1;
    }
    else
    {
        work = (FclShopWork*)nmSeqNodeGetWork(node);
        if ((obj->flags & NM_OBJECT_FINISHED) != 0 || (work->flags & FCL_SHOP_NODE_FINISHED) != 0)
        {
            shop = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
            fclShopPlayScreenPanel(shop, FCL_PANEL_TRADE, 1);
            owner->nodes[FCL_SHOP_NODE_TRADE - 1] = NULL;
            result = work->result;
        }
        else
        {
            result = -1;
        }
    }
    return result;
}

/* Create callback of the TRADE node: initialises its work area. */
// FUN_003EBB90
u32 fclShopTradeNodeInit(NmContext* ctx, NmNode* node)
{
    FclShopMain* shop;
    FclShopSeqWork* work;
    u32 handle;

    shop = (FclShopMain*)nmSeqGetExtra(ctx);
    handle = shop->mode;
    work = (FclShopSeqWork*)nmSeqNodeGetWork(node);
    if (shop->state == FCL_SHOP_STATE_START_TRADE_DEFAULT)
    {
        work->seq = fclShopCreateTradeList(handle, 0);
    }
    else if (shop->state == FCL_SHOP_STATE_START_TRADE_ALT)
    {
        work->seq = fclShopCreateTradeList(handle, 1);
    }
    else
    {
        K_ASSERT(0, 0xec7);
    }
    work->phase = 1;
    work->flags = work->flags | FCL_SHOP_SEQ_SUPPRESS_DRAW;
    return 0;
}

// FUN_003EBC70
u32 fclShopTradeNodeDestroy(NmContext* ctx, NmNode* node)
{
    FclShopSeqWork* work;

    work = (FclShopSeqWork*)nmSeqNodeGetWork(node);
    nmCmdListDestroy(work->seq);
    return 0;
}

/* measured: retail negates the second stat amount before loading its stat ID (nd 10 -> 0, same 808 bytes). */
#pragma push
#pragma opt_propagation off
// FUN_003EBCB0
NmCallback fclShopTradeNodeUpdate(NmContext* ctx, NmNode* node)
{
    /* This caller passes the signed quantities with default argument promotions. */
    extern u32 fclShopAddItem();
    FclShopTradeWork* work;
    NmContext* resource;
    NmNode* object;
    FclShopListRow* item;
    u32 price;
    s32 amount;
    char text[32];

    nmSeqGetExtra(ctx);
    work = (FclShopTradeWork*)nmSeqNodeGetWork(node);
    if ((work->flags & FCL_SHOP_NODE_WAITING) != 0)
    {
        return NULL;
    }

    resource = work->resource;
    if (fclShopTradeListStep(resource) != 0)
    {
        return nmStepDone;
    }

    switch (work->phase)
    {
    case 0:
        break;
    case 1:
        nmCmdListUnlockInput(resource);
        work->phase = 2;
        /* fallthrough */
    case FCL_TRADE_LIST_SELECT:
        object = nmCmdListGetConfirmed(resource);
        if (object != NULL)
        {
            item = (FclShopListRow*)nmNodeObject(object)->params[1];
            work->selection = object;
            nmCmdListLockInput(resource);
            if ((item->flags & 0x10) == 0)
            {
                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
                work->phase = 5;
            }
            else if (item->count >= 99)
            {
                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_ERROR);
                work->phase = 3;
            }
            else
            {
                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_ERROR);
                work->phase = 1;
            }
            break;
        }
        if (nmCmdListIsCancelled(resource) != 0)
        {
            work->phase = 0;
            H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
            nmCmdListRequestCloseAndFinish(resource);
            work->flags |= FCL_SHOP_NODE_FINISHED;
        }
        break;

    case FCL_TRADE_SHOW_LIMIT:
        work->phase = 4;
        nmMesWindowRequestCurrentMessage(9);
        /* fallthrough */
    case FCL_TRADE_WAIT_LIMIT:
        if (nmMesWindowCurrentOpenState() == 0)
        {
            nmMesWindowCloseCurrentAndReleaseRowText();
            work->phase = 1;
        }
        break;

    case FCL_TRADE_SHOW_OFFER:
        work->phase = 6;
        price = (u32)datGetItemName(
            ((FclShopListRow*)nmNodeObject(work->selection)->params[1])->id, 2);
        sprintf(text, sShopLoadFileFormat, price);
        nmMesWindowSetCurrentString(0, text);
        nmMesWindowRequestCurrentMessage(0x10);
        nmMesWindowQueueCurrentChoice(0);
        nmMesWindowSetCurrentDefaultChoice(0);
        /* fallthrough */
    case FCL_TRADE_WAIT_OFFER:
        if (nmMesWindowCurrentOpenState() == 0)
        {
            nmMesWindowCloseCurrentAndReleaseRowText();
            if (nmMesWindowGetCurrentChoice() == 0)
            {
                item = (FclShopListRow*)nmNodeObject(work->selection)->params[1];
                fclShopAddItem(item->id, 1);
                amount = -item->costAmount1;
                fclShopAddItem(item->costItem1, amount);
                amount = -item->costAmount2;
                fclShopAddItem(item->costItem2, amount);
                fclShopRefreshOfferRows(resource);
                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_SHOP_REWARD_TRADE_OR_BALANCE);
            }
            work->phase = 1;
        }
        break;
    }

    return NULL;
}
#pragma pop

// FUN_003EBFE0
u32 fclShopTradeNodeDraw(NmContext* ctx, NmNode* node)
{
    FclShopSeqWork* work;

    work = (FclShopSeqWork*)nmSeqNodeGetWork(node);
    if ((work->flags & FCL_SHOP_SEQ_SUPPRESS_DRAW) != 0)
    {
        return 0;
    }
    nmCmdListDraw(work->seq);
    return 0;
}

// FUN_003EC030
void fclShopTradeNodeResume(s32 enabled)
{
    FclShopMain* shop;
    FclShopWork* work;

    shop = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
    work = (FclShopWork*)nmSeqNodeGetWork(shop->nodes[FCL_SHOP_NODE_TRADE - 1]);
    if (enabled == 0)
    {
        work->flags &= ~2;
    }
}

// FUN_003EC090
NmNode* fclShopQuestNodeStart(FclShopMain* owner)
{
    NmNodeDesc desc;
    NmNode* node;
    FclShopMain* shop;

    desc = sFclShopQuestNodeDesc;
    node = nmSeqCreateNode(gFclShopContext, FCL_SHOP_NODE_QUEST, &desc, 0, 2);
    if (owner != NULL)
    {
        owner->nodes[FCL_SHOP_NODE_QUEST - 1] = node;
    }
    nmSeqNodeGetWork(node);
    shop = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
    fclShopPlayScreenPanel(shop, FCL_PANEL_ITEM_LIST, 0);
    return node;
}

/* Poll the QUEST node: -1 while it runs, else the value it finished with.
 * Reads FclShopMain.nodes[7]; returns -1 until the node has finished (NmObject.flags bit 3 or work flag 1), then
 * returns FclShopWork.result and clears nodes[7]. */
// FUN_003EC150
u32 fclShopQuestNodeTakeResult(FclShopMain* owner)
{
    NmNode* node;
    NmObject* obj;
    FclShopWork* work;
    FclShopMain* shop;
    u32 result;
    node = owner->nodes[FCL_SHOP_NODE_QUEST - 1];
    if (node == NULL || (obj = node->obj) == NULL)
    {
        result = -1;
    }
    else
    {
        work = (FclShopWork*)nmSeqNodeGetWork(node);
        if ((obj->flags & NM_OBJECT_FINISHED) != 0 || (work->flags & FCL_SHOP_NODE_FINISHED) != 0)
        {
            shop = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
            fclShopPlayScreenPanel(shop, FCL_PANEL_ITEM_LIST, 1);
            owner->nodes[FCL_SHOP_NODE_QUEST - 1] = NULL;
            result = work->result;
        }
        else
        {
            result = -1;
        }
    }
    return result;
}

// FUN_003EC210
u32 fclShopQuestNodeInit(NmContext* ctx, NmNode* node)
{
    FclShopMain* shop;
    FclShopSeqWork* work;
    s32 mode;

    shop = (FclShopMain*)nmSeqGetExtra(ctx);
    mode = shop->mode;
    work = (FclShopSeqWork*)nmSeqNodeGetWork(node);
    work->seq = fclShopCreateRequestList(mode, 0);
    work->phase = 1;
    return 0;
}

// FUN_003EC280
u32 fclShopQuestNodeDestroy(NmContext* ctx, NmNode* node)
{
    FclShopSeqWork* work;

    work = (FclShopSeqWork*)nmSeqNodeGetWork(node);
    fclShopRequestListDestroy(work->seq);
    return 0;
}

// FUN_003EC2C0
NmCallback fclShopQuestNodeUpdate(NmContext* ctx, NmNode* node)
{
    FclShopTradeWork* work;
    NmContext* resource;
    NmNode* object;
    u32* itemFlags;
    FclShopListRow* item;
    s16 value;
    s32 mode;
    s32 available;
    char text[32];

    nmSeqGetExtra(ctx);
    work = (FclShopTradeWork*)nmSeqNodeGetWork(node);
    if ((work->flags & FCL_SHOP_NODE_WAITING) != 0)
    {
        return NULL;
    }

    resource = work->resource;
    if (fclShopRequestListUpdate(resource) != 0)
    {
        return nmStepDone;
    }

    switch (work->phase)
    {
    case 0:
        break;
    case 1:
        nmCmdListUnlockInput(resource);
        work->phase = 2;
        /* fallthrough */
    case FCL_TRADE_LIST_SELECT:
        object = nmCmdListGetConfirmed(resource);
        if (object != NULL)
        {
            itemFlags = (u32*)nmNodeObject(object)->params[1];
            work->selection = object;
            if ((*itemFlags & 0x10) == 0)
            {
                available = datCountRequests() < 3;
                if (available == 0)
                {
                    H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
                    nmCmdListLockInput(resource);
                    work->phase = 7;
                }
                else
                {
                    work->phase = 3;
                    nmCmdListLockInput(resource);
                    H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
                }
            }
            else
            {
                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_ERROR);
            }
            break;
        }
        if (nmCmdListIsCancelled(resource) != 0)
        {
            work->phase = 0;
            H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
            nmCmdListRequestCloseAndFinish(resource);
            work->flags |= FCL_SHOP_NODE_FINISHED;
        }
        break;

    case FCL_QUEST_SHOW_ACCEPT:
        work->phase = 4;
        nmMesWindowRequestCurrentMessage(1);
        nmMesWindowQueueCurrentChoice(0);
        nmMesWindowSetCurrentDefaultChoice(0);
        /* fallthrough */
    case FCL_QUEST_WAIT_ACCEPT:
        if (nmMesWindowCurrentOpenState() == 0)
        {
            nmMesWindowCloseCurrentAndReleaseRowText();
            if (nmMesWindowGetCurrentChoice() == 0)
            {
                if (fclShopAcceptRequest(
                    ((FclShopListRow*)nmNodeObject(work->selection)->params[1])->id) != 0)
                {
                    fclShopRefreshRequestRow(work->resource, work->selection);
                    work->phase = 5;
                }
                else
                {
                    work->phase = 1;
                }
            }
            else
            {
                work->phase = 1;
            }
        }
        break;

    case FCL_QUEST_SHOW_DEADLINE:
        work->phase = 6;
        item = (FclShopListRow*)nmNodeObject(work->selection)->params[1];
        value = fclShopGetRequestEndMonth(item->id);
        sprintf(text, sFclShopDecimalFormat, value);
        nmMesWindowSetCurrentString(0, text);
        value = fclShopGetRequestEndDay(item->id);
        sprintf(text, sFclShopDecimalFormat, value);
        nmMesWindowSetCurrentString(1, text);
        mode = fclShopGetRequestDeadlineState(item->id);
        switch (mode)
        {
        case 2:
            nmMesWindowRequestCurrentMessage(4);
            break;
        case 3:
            nmMesWindowRequestCurrentMessage(3);
            break;
        case 1:
        default:
            nmMesWindowRequestCurrentMessage(2);
            break;
        }
        /* fallthrough */
    case FCL_QUEST_WAIT_DEADLINE:
        if (nmMesWindowCurrentOpenState() == 0)
        {
            nmMesWindowCloseCurrentAndReleaseRowText();
            work->phase = 1;
        }
        break;

    case FCL_QUEST_SHOW_REQUEST_LIMIT:
        work->phase = 8;
        nmMesWindowRequestCurrentMessage(5);
        /* fallthrough */
    case FCL_QUEST_WAIT_REQUEST_LIMIT:
        if (nmMesWindowCurrentOpenState() == 0)
        {
            nmMesWindowCloseCurrentAndReleaseRowText();
            work->phase = 1;
        }
        break;
    }

    return NULL;
}

// FUN_003EC6A0
u32 fclShopQuestNodeDraw(NmContext* ctx, NmNode* node)
{
    FclShopSeqWork* work;

    work = (FclShopSeqWork*)nmSeqNodeGetWork(node);
    if ((work->flags & FCL_SHOP_SEQ_SUPPRESS_DRAW) != 0)
    {
        return 0;
    }
    nmCmdListDraw(work->seq);
    return 0;
}

// FUN_003EC6F0
NmNode* fclShopQuestCancelNodeStart(FclShopMain* owner)
{
    NmNodeDesc desc;
    NmNode* node;
    FclShopMain* shop;

    desc = sFclShopQuestCancelNodeDesc;
    node = nmSeqCreateNode(gFclShopContext, FCL_SHOP_NODE_QUESTCANCEL, &desc, 0, 2);
    if (owner != NULL)
    {
        owner->nodes[FCL_SHOP_NODE_QUESTCANCEL - 1] = node;
    }
    nmSeqNodeGetWork(node);
    shop = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
    fclShopPlayScreenPanel(shop, FCL_PANEL_ITEM_LIST, 0);
    return node;
}

/* Poll the QUESTCANCEL node: -1 while it runs, else the value it finished with.
 * Reads FclShopMain.nodes[8]; returns -1 until the node has finished (NmObject.flags bit 3 or work flag 1), then
 * returns FclShopWork.result and clears nodes[8]. */
// FUN_003EC7B0
u32 fclShopQuestCancelNodeTakeResult(FclShopMain* owner)
{
    NmNode* node;
    NmObject* obj;
    FclShopWork* work;
    FclShopMain* shop;
    u32 result;
    node = owner->nodes[FCL_SHOP_NODE_QUESTCANCEL - 1];
    if (node == NULL || (obj = node->obj) == NULL)
    {
        result = -1;
    }
    else
    {
        work = (FclShopWork*)nmSeqNodeGetWork(node);
        if ((obj->flags & NM_OBJECT_FINISHED) != 0 || (work->flags & FCL_SHOP_NODE_FINISHED) != 0)
        {
            owner->nodes[FCL_SHOP_NODE_QUESTCANCEL - 1] = NULL;
            shop = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
            fclShopPlayScreenPanel(shop, FCL_PANEL_ITEM_LIST, 1);
            result = work->result;
        }
        else
        {
            result = -1;
        }
    }
    return result;
}

// FUN_003EC870
u32 fclShopQuestCancelNodeInit(NmContext* ctx, NmNode* node)
{
    FclShopMain* shop;
    FclShopSeqWork* work;
    s32 mode;

    shop = (FclShopMain*)nmSeqGetExtra(ctx);
    mode = shop->mode;
    work = (FclShopSeqWork*)nmSeqNodeGetWork(node);
    work->seq = fclShopCreateRequestList(mode, 1);
    work->phase = 1;
    return 0;
}

// FUN_003EC8E0
u32 fclShopQuestCancelNodeDestroy(NmContext* ctx, NmNode* node)
{
    FclShopSeqWork* work;

    work = (FclShopSeqWork*)nmSeqNodeGetWork(node);
    fclShopRequestListDestroy(work->seq);
    return 0;
}

// FUN_003EC920


NmCallback fclShopQuestCancelNodeUpdate(NmContext* ctx, NmNode* node)
{
    FclShopTradeWork* work;
    NmContext* resource;
    NmNode* object;
    FclShopListRow* item;
    u32* itemFlags;
    s32 amount;
    char text[32];

    nmSeqGetExtra(ctx);
    work = (FclShopTradeWork*)nmSeqNodeGetWork(node);
    if ((work->flags & FCL_SHOP_NODE_WAITING) != 0)
    {
        return NULL;
    }

    resource = work->resource;
    if (fclShopRequestListUpdate(resource) != 0)
    {
        return nmStepDone;
    }

    switch (work->phase)
    {
    case 0:
        break;
    case 1:
        nmCmdListUnlockInput(resource);
        work->phase = 2;
        /* fallthrough */
    case FCL_TRADE_LIST_SELECT:
        object = nmCmdListGetConfirmed(resource);
        if (object != NULL)
        {
            itemFlags = (u32*)nmNodeObject(object)->params[1];
            work->selection = object;
            if ((*itemFlags & 2) == 0)
            {
                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
                work->phase = 3;
                nmCmdListLockInput(resource);
            }
            break;
        }
        if (nmCmdListIsCancelled(resource) != 0)
        {
            work->phase = 0;
            H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
            nmCmdListRequestCloseAndFinish(resource);
            work->flags |= FCL_SHOP_NODE_FINISHED;
        }
        break;

    case FCL_QUESTCANCEL_SHOW_FEE:
        work->phase = 4;
        amount = fclShopGetRequestFeeBase(
            ((FclShopListRow*)nmNodeObject(work->selection)->params[1])->id);
        sprintf(text, sFclShopDecimalFormat, amount / 2);
        nmMesWindowSetCurrentString(0, text);
        nmMesWindowRequestCurrentMessage(6);
        nmMesWindowQueueCurrentChoice(0);
        nmMesWindowSetCurrentDefaultChoice(0);
        fclShopPlayScreenPanel(nmSeqGetExtra(gFclShopContext), FCL_PANEL_MONEY, 0);
        /* fallthrough */
    case FCL_QUESTCANCEL_WAIT_FEE:
        if (nmMesWindowCurrentOpenState() == 0)
        {
            nmMesWindowCloseCurrentAndReleaseRowText();
            if (nmMesWindowGetCurrentChoice() == 0)
            {
                work->phase = 5;
            }
            else
            {
                work->phase = 1;
                fclShopPlayScreenPanel(nmSeqGetExtra(gFclShopContext), FCL_PANEL_MONEY, 2);
            }
        }
        break;

    case FCL_QUESTCANCEL_SHOW_CANCEL:
        work->phase = 6;
        nmMesWindowRequestCurrentMessage(7);
        /* fallthrough */
    case FCL_QUESTCANCEL_WAIT_CANCEL:
        if (nmMesWindowCurrentOpenState() == 0)
        {
            nmMesWindowCloseCurrentAndReleaseRowText();
            item = (FclShopListRow*)nmNodeObject(work->selection)->params[1];
            amount = -fclShopGetRequestFeeBase(item->id);
            datAddMoney(amount / 2);
            fclShopCancelRequest(item->id);
            nmCmdListRemoveItem(resource, work->selection);
            work->selection = 0;
            work->phase = 9;
            fclShopPlayScreenPanel(nmSeqGetExtra(gFclShopContext), FCL_PANEL_MONEY, 1);
        }
        break;

    case FCL_TRADE_LIST_CHECK_REMAINING:
        if (datCountRequests() == 0)
        {
            work->phase = 0;
            nmCmdListRequestCloseAndFinish(resource);
        }
        else
        {
            work->phase = 1;
        }
        break;

    case FCL_QUESTCANCEL_SHOW_DEADLINE_REMINDER:
        work->phase = 8;
        nmMesWindowRequestCurrentMessage(fclShopGetDeadlineReminderMessageId());
        datAdvanceReminderMessageSequence();
        /* fallthrough */
    case FCL_QUESTCANCEL_WAIT_DEADLINE_REMINDER:
        if (nmMesWindowCurrentOpenState() == 0)
        {
            nmMesWindowCloseCurrentAndReleaseRowText();
            work->phase = 9;
        }
        break;
    }

    return NULL;
}

// FUN_003ECCE0
u32 fclShopQuestCancelNodeDraw(NmContext* ctx, NmNode* node)
{
    FclShopSeqWork* work;

    work = (FclShopSeqWork*)nmSeqNodeGetWork(node);
    if ((work->flags & FCL_SHOP_SEQ_SUPPRESS_DRAW) != 0)
    {
        return 0;
    }
    nmCmdListDraw(work->seq);
    return 0;
}

// FUN_003ECD30
NmNode* fclShopBookNodeStart(FclShopMain* owner)
{
    NmNodeDesc desc;
    NmNode* node;
    FclShopMain* shop;

    desc = sFclShopBookNodeDesc;
    node = nmSeqCreateNode(gFclShopContext, FCL_SHOP_NODE_BOOK, &desc, 0, 2);
    if (owner != NULL)
    {
        owner->nodes[FCL_SHOP_NODE_BOOK - 1] = node;
    }
    nmSeqNodeGetWork(node);
    shop = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
    fclShopPlayScreenPanel(shop, FCL_PANEL_BOOK_LIST, 0);
    return node;
}

/* Poll the BOOK node: -1 while it runs, else the value it finished with.
 * Reads FclShopMain.nodes[9]; returns -1 until the node has finished (NmObject.flags bit 3 or work flag 1), then
 * returns FclShopWork.result and clears nodes[9]. */
// FUN_003ECDF0
u32 fclShopBookNodeTakeResult(FclShopMain* owner)
{
    NmNode* node;
    NmObject* obj;
    FclShopWork* work;
    FclShopMain* shop;
    u32 result;
    node = owner->nodes[FCL_SHOP_NODE_BOOK - 1];
    if (node == NULL || (obj = node->obj) == NULL)
    {
        result = -1;
    }
    else
    {
        work = (FclShopWork*)nmSeqNodeGetWork(node);
        if ((obj->flags & NM_OBJECT_FINISHED) != 0 || (work->flags & FCL_SHOP_NODE_FINISHED) != 0)
        {
            shop = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
            fclShopPlayScreenPanel(shop, FCL_PANEL_BOOK_LIST, 1);
            owner->nodes[FCL_SHOP_NODE_BOOK - 1] = NULL;
            result = work->result;
        }
        else
        {
            result = -1;
        }
    }
    return result;
}

// FUN_003ECEB0
u32 fclShopBookNodeInit(NmContext* ctx, NmNode* node)
{
    FclShopMain* shop;
    FclShopEffectWork* work;
    FclShopDrawWork* effect;
    s32 mode;
    KwlnTask* task;

    shop = (FclShopMain*)nmSeqGetExtra(ctx);
    mode = shop->mode;
    work = (FclShopEffectWork*)nmSeqNodeGetWork(node);
    work->sub = fclShopCreateBookList(mode, 0);
    effect = nmContextManager(work->sub)->work;
    effect->personaPanel = shop->statusTask;
    task = psModelCreateTask(shop->task, 0);
    effect->effect = task;
    psModelSetPlacementGroup(task, 1);
    psStatusSetFadeInFrames(effect->personaPanel, 5);
    psStatusSetFadeOutFrames(effect->personaPanel, 5);
    work->unused0008 = 1;
    return 0;
}

// FUN_003ECF80
u32 fclShopBookNodeDestroy(NmContext* ctx, NmNode* node)
{
    FclShopEffectWork* work;
    FclShopDrawWork* effect;

    work = (FclShopEffectWork*)nmSeqNodeGetWork(node);
    effect = nmContextManager(work->sub)->work;
    kwlnTaskDestroyWithHierarchy(effect->effect);
    fclShopBookListDestroy(work->sub);
    return 0;
}

// FUN_003ECFE0


NmCallback fclShopBookNodeUpdate(NmContext* ctx, NmNode* node)
{
    FclShopChoiceWork* work;
    NmContext* resource;
    u8* selection;
    FclShopMain* context;

    nmSeqGetExtra(ctx);
    work = (FclShopChoiceWork*)nmSeqNodeGetWork(node);
    if ((work->flags & 2) != 0)
    {
        return NULL;
    }

    resource = work->resource;
    if (fclShopBookListUpdate(resource) != 0)
    {
        return nmStepDone;
    }

    switch (work->phase)
    {
    case 0:
        break;
    case 1:
        nmCmdListUnlockInput(resource);
        work->phase = 2;
        /* fallthrough */
    case FCL_BOOK_SELECT:
        selection = (u8*)nmCmdListGetConfirmed(resource);
        if (selection != NULL)
        {
            H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
            work->selection = (u32)selection;
            work->phase = 3;
            nmCmdListRequestClose(resource);
            context = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
            fclShopPlayScreenPanel(context, FCL_PANEL_BOOK_LIST, 1);
            break;
        }
        if (nmCmdListIsCancelled(resource) != 0)
        {
            work->phase = 0;
            H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
            nmCmdListRequestCloseAndFinish(resource);
            work->flags |= 1;
            break;
        }
        if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_L1) != 0 || (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_L1) != 0)
        {
            if (work->cursor == 1)
            {
                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_PAGE);
                fclShopBookListSetSortMode(resource, 1);
            }
            work->cursor = 0;
            break;
        }
        if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_R1) != 0 || (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_R1) != 0)
        {
            if (work->cursor == 0)
            {
                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_PAGE);
                fclShopBookListSetSortMode(resource, 0);
            }
            work->cursor = 1;
        }
        break;

    case FCL_BOOK_OPEN_DETAIL:
        work->phase = 4;
        fclShopBookListOpenDetail(resource);
        context = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
        fclShopPlayScreenPanel(context, FCL_PANEL_MONEY, 2);
        /* fallthrough */
    case FCL_BOOK_DETAIL:
        if (fclShopBookListUpdateDetail(resource) != 0)
        {
            work->phase = 1;
            nmCmdListRequestOpen(resource);
            context = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
            fclShopPlayScreenPanel(context, FCL_PANEL_MONEY, 0);
            context = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
            fclShopPlayScreenPanel(context, FCL_PANEL_BOOK_LIST, 0);
            context = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
            fclShopPlayScreenPanel(context, FCL_PANEL_BOOK_MODEL, 1);
        }
        break;
    }

    return NULL;
}

// FUN_003ED310
u32 fclShopBookNodeDraw(NmContext* ctx, NmNode* node)
{
    NmContext* handle;
    FclShopSeqWork* work;

    work = (FclShopSeqWork*)nmSeqNodeGetWork(node);
    if ((work->flags & FCL_SHOP_SEQ_SUPPRESS_DRAW) != 0)
    {
        return 0;
    }
    handle = work->extra;
    nmCmdListDraw(handle);
    fclShopBookListDrawNop(handle);
    return 0;
}

// FUN_003ED380
NmNode* fclShopBookRegistNodeStart(FclShopMain* shop)
{
    NmNodeDesc desc;
    NmNode* node;

    desc = sFclShopBookRegistNodeDesc;
    node = nmSeqCreateNode(gFclShopContext, FCL_SHOP_NODE_BOOKREGIST, &desc, 0, 2);
    if (shop != NULL)
    {
        shop->nodes[FCL_SHOP_NODE_BOOKREGIST - 1] = node;
    }
    nmSeqNodeGetWork(node);
    return node;
}

/* Poll the BOOKREGIST node: -1 while it runs, else the value it finished with.
 * Reads FclShopMain.nodes[10]; returns -1 until the node has finished (NmObject.flags bit 3 or work flag 1), then
 * returns FclShopWork.result and clears nodes[10]. */
// FUN_003ED420
u32 fclShopBookRegistNodeTakeResult(FclShopMain* owner)
{
    NmNode* node;
    NmObject* obj;
    FclShopWork* work;
    FclShopMain* shop;
    u32 result;
    node = owner->nodes[FCL_SHOP_NODE_BOOKREGIST - 1];
    if (node == NULL || (obj = node->obj) == NULL)
    {
        result = -1;
    }
    else
    {
        work = (FclShopWork*)nmSeqNodeGetWork(node);
        if ((obj->flags & NM_OBJECT_FINISHED) != 0 || (work->flags & FCL_SHOP_NODE_FINISHED) != 0)
        {
            shop = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
            fclShopPlayScreenPanel(shop, FCL_PANEL_REGISTER_LIST, 1);
            owner->nodes[FCL_SHOP_NODE_BOOKREGIST - 1] = NULL;
            result = work->result;
        }
        else
        {
            result = -1;
        }
    }
    return result;
}

// FUN_003ED4E0
u32 fclShopBookRegistNodeInit(NmContext* ctx, NmNode* node)
{
    FclShopMain* shop;
    FclShopEffectWorkB* work;
    FclShopDrawWork* effect;
    s32 mode;
    KwlnTask* handle;

    shop = (FclShopMain*)nmSeqGetExtra(ctx);
    mode = shop->mode;
    work = (FclShopEffectWorkB*)nmSeqNodeGetWork(node);
    work->sub = fclShopCreateBookList(mode, 1);
    effect = nmContextManager(work->sub)->work;
    handle = shop->statusTask;
    effect->personaPanel = handle;
    psStatusSetLabelMode(handle, PS_LABEL_MODE_BOOK_REGISTER);
    psStatusSetTabs(effect->personaPanel, 2, 0);
    psStatusSetSlideTo15Frames(effect->personaPanel, 8, 8);
    work->unused0008 = 1;
    return 0;
}

// FUN_003ED5A0
u32 fclShopBookRegistNodeDestroy(NmContext* ctx, NmNode* node)
{
    FclShopSeqWork* work;

    work = (FclShopSeqWork*)nmSeqNodeGetWork(node);
    fclShopBookListDestroy(work->seq);
    return 0;
}

// FUN_003ED5E0
NmCallback fclShopBookRegistNodeUpdate(u32 contextHandle, NmNode* nodeHandle)
{
  FclShopFlowWork* work;
  NmContext* owner;
  FclShopDrawWork* ui;
  FclShopPersonaNode* node;
  NmNode* selection;
  s32 event;
  u32 mask;
  void *context;
  DatPersonaWork *comparison;
  char answer;

  nmSeqGetExtra(contextHandle);

  work = (FclShopFlowWork*)nmSeqNodeGetWork(nodeHandle);

  if ((work->flags & 2) != 0) {
    return NULL;
  }

  owner = work->owner;

  ui = nmContextManager(owner)->work;

  event = fclShopBookRegistListUpdate(owner);

  if (event != 0) {
    return nmStepDone;
  }
  switch (work->state) {
    case 0:

      psStatusSetStateON(ui->personaPanel, PS_STATUS_FADE_OUT);

      break;

    case 1:

      context = (void *)nmSeqGetExtra(gFclShopContext);

      fclShopPlayScreenPanel(context, FCL_PANEL_REGISTER_LIST, 0);

      nmCmdListUnlockInput(owner);

      work->state = 2;

      psStatusSetStateON(ui->personaPanel, PS_STATUS_FADE_OUT);

      nmMesWindowRequestCurrentMessage(0x17);

      nmMesWindowSetCurrentMesFlags(ITF_MES_NO_BUTTON_ADVANCE);

      nmMesWindowSetCurrentMesFlags(ITF_MES_NO_MARKER);

    /* Fall through. */
    case FCL_REGISTER_SELECT:

      selection = nmCmdListGetConfirmed(owner);

      if (selection != NULL) {
        context = (void *)nmSeqGetExtra(gFclShopContext);

        fclShopPlayScreenPanel(context, FCL_PANEL_REGISTER_LIST, 1);

        context = (void *)nmSeqGetExtra(gFclShopContext);

        fclShopPlayScreenPanel(context, FCL_PANEL_REGISTER_PREVIEW, 0);

        H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);

        psStatusSetTabIndex(ui->personaPanel, 0);

        work->event = selection;

        work->state = 3;

        nmCmdListRequestClose(owner);

        nmMesWindowClearCurrentMesFlags(ITF_MES_NO_BUTTON_ADVANCE);

        nmMesWindowClearCurrentMesFlags(ITF_MES_NO_MARKER);

        nmMesWindowCloseCurrentAndReleaseRowText();
      } else {
        event = nmCmdListIsCancelled(owner);

        if (event != 0) {
          work->state = 0;

          H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);

          nmCmdListRequestCloseAndFinish(owner);

          work->flags |= 1;

          nmMesWindowClearCurrentMesFlags(ITF_MES_NO_BUTTON_ADVANCE);

          nmMesWindowClearCurrentMesFlags(ITF_MES_NO_MARKER);

          nmMesWindowCloseCurrentAndReleaseRowText();
        } else {
          if (((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_SQUARE) != 0) ||
              ((gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_SQUARE) != 0)) {
            H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);

            nmCmdListLockInput(owner);

            work->state = 0xb;
          }
        }
      }

      break;

    case FCL_REGISTER_WAIT_PREVIEW:

      mask = nmCmdListGetStatus(owner);

      if ((mask & 5) != 0) {
        break;
      }

      work->state = 4;

      psStatusSetPreview(
          ui->personaPanel,
          ((FclShopPersonaNode*)((NmItem*)owner->list.cursor->obj)->work)->persona, 0);

      psStatusSetStateON(ui->personaPanel, PS_STATUS_FADE_IN);

      nmMesWindowCloseCurrentAndReleaseRowText();

    /* Fall through. */
    case FCL_REGISTER_PREVIEW:

      if (((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) != 0) ||
          ((gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_CROSS) != 0)) {
        H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);

        work->state = 5;
      } else {
        if (((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) != 0) ||
            ((gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_CIRCLE) != 0)) {
          H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);

          work->state = 1;

          nmCmdListRequestOpen(owner);

          context = (void *)nmSeqGetExtra(gFclShopContext);

          fclShopPlayScreenPanel(context, FCL_PANEL_REGISTER_PREVIEW, 1);
        } else {
          if (((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_L1) != 0) ||
              ((gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_L1) != 0)) {
            answer = psStatusGetTabIndex(ui->personaPanel);

            if (answer == 0) {
              node = ((NmItem*)owner->list.cursor->obj)->work;
              comparison = datGetPersonaByCompendium(node->persona->id);
              event = psStatusSetComparePersonas(ui->personaPanel, node->persona, comparison);

              if (event != 0) {
                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_PAGE);

                ui->cursorLocked = 1;

                psStatusSetTabIndex(ui->personaPanel, 1);
              }
            }
          } else {
            if (((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_R1) != 0) ||
                ((gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_R1) != 0)) {
              answer = psStatusGetTabIndex(ui->personaPanel);
              if (answer != 1) {
                break;
              }
              node = ((NmItem*)owner->list.cursor->obj)->work;
              comparison = datGetPersonaByCompendium(node->persona->id);
              event = psStatusSetComparePersonas(ui->personaPanel, node->persona, comparison);

              if (event != 0) {
                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_PAGE);

                ui->cursorLocked = 0;

                psStatusSetTabIndex(ui->personaPanel, 0);
              }
            }
          }
        }
      }

      break;

    case FCL_REGISTER_ASK_ONE:

      work->state = 6;

      nmMesWindowRequestCurrentMessage(0x18);

      nmMesWindowQueueCurrentChoice(0);

      nmMesWindowSetCurrentDefaultChoice(1);

    /* Fall through. */
    case FCL_REGISTER_CHOOSE_ONE:

      event = nmMesWindowCurrentOpenState();

      if (event == 0) {
        nmMesWindowCloseCurrentAndReleaseRowText();

        event = nmMesWindowGetCurrentChoice();

        if (event == 0) {
          node = ((NmItem*)work->event->obj)->work;
          datSetCompendiumPersona(node->persona);

          nmCmdListRemoveItem(owner, work->event);

          work->event = NULL;

          work->state = 7;
        } else {
          nmCmdListRequestOpen(owner);

          work->state = 1;

          context = (void *)nmSeqGetExtra(gFclShopContext);

          fclShopPlayScreenPanel(context, FCL_PANEL_REGISTER_PREVIEW, 1);
        }
      }

      break;

    case FCL_REGISTER_SHOW_REGISTERED:

      work->state = 8;

      nmMesWindowRequestCurrentMessage(0x19);

    /* Fall through. */
    case FCL_REGISTER_WAIT_REGISTERED:

      event = nmMesWindowCurrentOpenState();

      if (event == 0) {
        nmMesWindowCloseCurrentAndReleaseRowText();

        if (owner->list.count != 0) {
          nmCmdListRequestOpen(owner);

          work->state = 1;
        } else {
          work->state = 9;

          psStatusSetStateON(ui->personaPanel, PS_STATUS_FADE_OUT);
        }

        context = (void *)nmSeqGetExtra(gFclShopContext);

        fclShopPlayScreenPanel(context, FCL_PANEL_REGISTER_PREVIEW, 1);
      }

      break;

    case FCL_REGISTER_SHOW_LIST_EMPTY:

      work->state = 10;

      nmMesWindowRequestCurrentMessage(0x1d);

    /* Fall through. */
    case FCL_REGISTER_WAIT_LIST_EMPTY:

      event = nmMesWindowCurrentOpenState();

      if (event == 0) {
        nmMesWindowCloseCurrentAndReleaseRowText();

        nmCmdListRequestCloseAndFinish(owner);

        work->state = 0;
      }

      break;

    case FCL_REGISTER_ASK_ALL:

      work->state = 0xc;

      nmMesWindowRequestCurrentMessage(0x1a);

      nmMesWindowQueueCurrentChoice(0);

      nmMesWindowSetCurrentDefaultChoice(1);

      nmMesWindowClearCurrentMesFlags(ITF_MES_NO_BUTTON_ADVANCE);

    /* Fall through. */
    case FCL_REGISTER_CHOOSE_ALL:

      event = nmMesWindowCurrentOpenState();

      if (event == 0) {
        nmMesWindowCloseCurrentAndReleaseRowText();

        event = nmMesWindowGetCurrentChoice();

        if (event == 0) {
          work->state = 0xd;

          fclShopBookRegistListCommit(owner);
        } else {
          work->state = 1;
        }
      }

      break;

    case FCL_REGISTER_SHOW_ALL_DONE:

      work->state = 0xe;

      nmMesWindowRequestCurrentMessage(0x1b);

    /* Fall through. */
    case FCL_REGISTER_WAIT_ALL_DONE:

      event = nmMesWindowCurrentOpenState();

      if (event == 0) {
        nmMesWindowCloseCurrentAndReleaseRowText();

        work->state = 0;

        nmCmdListRequestCloseAndFinish(owner);
  }
  }
  return NULL;
}
// FUN_003EDD80
u32 fclShopBookRegistNodeDraw(NmContext* ctx, NmNode* node)
{
    FclShopSeqWork* work;

    work = (FclShopSeqWork*)nmSeqNodeGetWork(node);
    if ((work->flags & FCL_SHOP_SEQ_SUPPRESS_DRAW) != 0)
    {
        return 0;
    }
    nmCmdListDraw(work->seq);
    return 0;
}

// FUN_003EDDD0
NmNode* fclShopHelpNodeStart(FclShopMain* owner)
{
    NmNodeDesc desc;
    NmNode* node;
    FclShopMain* shop;

    desc = sFclShopHelpNodeDesc;
    node = nmSeqCreateNode(gFclShopContext, FCL_SHOP_NODE_HELP, &desc, 0, 2);
    if (owner != NULL)
    {
        owner->nodes[FCL_SHOP_NODE_HELP - 1] = node;
    }
    shop = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
    fclShopPlayScreenPanel(shop, FCL_PANEL_ITEM_LIST, 0);
    return node;
}

/* Poll the HELP node: -1 while it runs, else the value it finished with.
 * Reads FclShopMain.nodes[11]; returns -1 until the node has finished (NmObject.flags bit 3), then returns
 * FclShopWork.result and clears nodes[11]. */
// FUN_003EDE80
u32 fclShopHelpNodeTakeResult(FclShopMain* owner)
{
    NmNode* node;
    NmObject* obj;
    FclShopWork* work;
    FclShopMain* shop;
    u32 result;
    node = owner->nodes[FCL_SHOP_NODE_HELP - 1];
    if (node == NULL || (obj = node->obj) == NULL)
    {
        result = -1;
    }
    else if ((obj->flags & NM_OBJECT_FINISHED) != 0)
    {
        shop = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
        fclShopPlayScreenPanel(shop, FCL_PANEL_ITEM_LIST, 1);
        work = (FclShopWork*)nmSeqNodeGetWork(node);
        owner->nodes[FCL_SHOP_NODE_HELP - 1] = NULL;
        result = work->result;
    }
    else
    {
        result = -1;
    }
    return result;
}

// FUN_003EDF20
u32 fclShopHelpNodeInit(NmContext* ctx, NmNode* node)
{
    FclResultNodeWork* work;

    nmSeqGetExtra(ctx);
    work = (FclResultNodeWork*)nmSeqNodeGetWork(node);
    work->task = fclRowMenuCreate(FCL_ROW_MENU_ELIZABETH_TOPICS);
    work->flags = 2;
    return 0;
}

// FUN_003EDF80
u32 fclShopHelpNodeDestroy(NmContext* ctx, NmNode* node)
{
    FclResultNodeWork* work;

    work = (FclResultNodeWork*)nmSeqNodeGetWork(node);
    fclRowMenuDestroy(work->task);
    return 0;
}

// FUN_003EDFC0
NmCallback fclShopHelpNodeUpdate(NmContext *unused, NmNode *node)
{
    FclResultNodeWork *work = nmSeqNodeGetWork(node);
    FclRowMenu *task = work->task;
    NmContext *owner = task->task;

    if (fclRowMenuUpdate(task) == 3) {
        return nmStepDone;
    }
    if (nmCmdListGetMovedForward(owner) != 0 || nmCmdListGetMovedBackward(owner) != 0) {
        H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
    }
    if (nmCmdListWasPagedDown(owner) != 0 || nmCmdListWasPagedUp(owner) != 0) {
        H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_PAGE);
    }
    switch (work->flags) {
    case 1:
        work->flags = 0;
        fclShopPlayScreenPanel(nmSeqGetExtra(gFclShopContext), 1, 1);
        break;
    case FCL_HELP_ENTER:
        work->flags = 3;
        /* fall through */
    case FCL_HELP_WAIT_MENU:
        if (fclPanelStreamIsSettled(work->task->result) == 0) {
            break;
        }
        fclShopPlayScreenPanel(nmSeqGetExtra(gFclShopContext), 1, 0);
        work->flags = 4;
        nmCmdListUnlockInput(owner);
        /* fall through */
    case FCL_HELP_SELECT:
        if (nmCmdListGetConfirmed(owner) != 0) {
            H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
            nmCmdListLockInput(owner);
            work->flags = 5;
            fclShopPlayScreenPanel(nmSeqGetExtra(gFclShopContext), 1, 1);
            fclShopPlayScreenPanel(nmSeqGetExtra(gFclShopContext), FCL_PANEL_ITEM_LIST, 1);
            fclRowMenuPlayTopicSelectedPanels(work->task);
        } else if (nmCmdListIsCancelled(owner) != 0) {
            H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
            nmCmdListRequestCloseAndFinish(owner);
            work->flags = 1;
            fclRowMenuPlayHelpLeavePanels(work->task);
        }
        break;
    case FCL_HELP_WAIT_TOPIC: {
        FclShopGatedNode *selected;
        if (fclPanelStreamIsSettled(work->task->result) == 0) {
            break;
        }
        work->flags = 6;
        selected = ((FclShopListMeta *)owner->list.cursor->obj)->data;
        nmMesWindowRequestCurrentMessage(selected->row->messageId);
        /* fall through */
    }
    case FCL_HELP_WAIT_MESSAGE:
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowCloseCurrentAndReleaseRowText();
            work->flags = 3;
            fclShopPlayScreenPanel(nmSeqGetExtra(gFclShopContext), FCL_PANEL_ITEM_LIST, 0);
            fclRowMenuPlayTopicDonePanels(work->task);
        }
        break;
    }
    return NULL;
}

// FUN_003EE2D0
u32 fclShopHelpNodeDraw(NmContext* ctx, NmNode* node)
{
    FclResultNodeWork* work;

    work = (FclResultNodeWork*)nmSeqNodeGetWork(node);
    fclRowMenuDraw(work->task);
    return 0;
}

// FUN_003EE310
NmNode* fclShopTalkNodeStart(FclShopMain* owner)
{
    NmNodeDesc desc;
    NmNode* node;
    FclShopMain* shop;

    desc = sFclShopTalkNodeDesc;
    node = nmSeqCreateNode(gFclShopContext, FCL_SHOP_NODE_TALK, &desc, 0, 2);
    if (owner != NULL)
    {
        owner->nodes[FCL_SHOP_NODE_TALK - 1] = node;
    }
    if (owner->mode == FCL_SHOP_ANTIQUES)
    {
        shop = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
        fclShopPlayScreenPanel(shop, FCL_PANEL_PARTICLES, 1);
    }
    return node;
}

/* Poll the TALK node: -1 while it runs, else the value it finished with.
 * Reads FclShopMain.nodes[3]; returns -1 until the node has finished (NmObject.flags bit 3), then returns
 * FclShopWork.result and clears nodes[3]. */
// FUN_003EE3D0
u32 fclShopTalkNodeTakeResult(FclShopMain* owner)
{
    NmNode* node;
    NmObject* obj;
    FclShopWork* work;
    FclShopMain* shop;
    u32 result;
    node = owner->nodes[FCL_SHOP_NODE_TALK - 1];
    if (node == NULL || (obj = node->obj) == NULL)
    {
        result = -1;
    }
    else if ((obj->flags & NM_OBJECT_FINISHED) != 0)
    {
        work = (FclShopWork*)nmSeqNodeGetWork(node);
        owner->nodes[FCL_SHOP_NODE_TALK - 1] = NULL;
        if (owner->mode == FCL_SHOP_ANTIQUES)
        {
            shop = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
            fclShopPlayScreenPanel(shop, FCL_PANEL_PARTICLES, 0);
        }
        result = work->result;
    }
    else
    {
        result = -1;
    }
    return result;
}

// FUN_003EE480
u32 fclShopTalkNodeInit(NmContext* ctx, NmNode* node)
{
    FclShopMain* shop;
    u32 handle;

    shop = (FclShopMain*)nmSeqGetExtra(ctx);
    nmSeqNodeGetWork(node);
    handle = fclShopPickTalkMessage(shop->mode);
    nmMesWindowRequestCurrentMessage(handle);
    return 0;
}

// FUN_003EE4E0
s32 fclShopTalkNodeDestroy(s32 unused, NmNode* trackId, s32 unusedChannel) {
    nmSeqNodeGetWork(trackId);
    return 0;
}

// FUN_003EE510
NmCallback fclShopTalkNodeUpdate(void)
{
    if (nmMesWindowCurrentOpenState() == 0)
    {
        nmMesWindowCloseCurrentAndReleaseRowText();
        return nmStepDone;
    }
    return NULL;
}

// FUN_003EE560
u32 fclShopTalkNodeDraw(void)
{
    return 0;
}

// FUN_003EE570
void fclShopMoneyNodeStart(FclShopMain* shop)
{
    NmNodeDesc desc;
    NmNode* node;

    desc = sFclShopMoneyNodeDesc;
    node = nmSeqCreateNode(gFclShopContext, FCL_SHOP_NODE_MONEY, &desc, 0, 2);
    if (shop != NULL)
    {
        shop->nodes[FCL_SHOP_NODE_MONEY - 1] = node;
    }
}

// FUN_003EE5F0
u32 fclShopMoneyNodeInit(NmContext* ctx, NmNode* node)
{
    FclShopMoneyWork* work;
    u32 money;

    nmSeqGetExtra(ctx);
    work = (FclShopMoneyWork*)nmSeqNodeGetWork(node);
    money = datGetMoney();
    work->lastSettledMoney = money;
    work->displayedMoney = money;
    return 0;
}

// FUN_003EE640
s32 fclShopMoneyNodeDestroy(s32 unused, NmNode* trackId, s32 unusedChannel) {
    nmSeqNodeGetWork(trackId);
    return 0;
}

/* Count down five ticks only while the balance differs from lastSettledMoney. Play a sound at the start, interpolate from lastSettledMoney
 * toward the live balance (the old balance with a decreasing weight) and store the live balance in lastSettledMoney at the end. Step the two independent
 * ten-tick panel slides (balanceSlide / priceSlide ramp 0..255 and move the panels along X) and clear completed requests. Return 0. */
// FUN_003EE670
u32 fclShopMoneyNodeUpdate(u32 unused, NmNode* handle)
{
    FclShopMoneyWork* work;
    s32 money;
    s32 timer;

    money = datGetMoney();
    work = (FclShopMoneyWork*)nmSeqNodeGetWork(handle);
    if (money != work->lastSettledMoney)
    {
        if (work->moneyTimer == 0)
        {
            H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_SHOP_REWARD_TRADE_OR_BALANCE);
            work->moneyTimer = 5;
        }
        timer = work->moneyTimer - 1;
        work->moneyTimer = timer;
        work->displayedMoney =
            (s32)((f32)money + (f32)(timer * (work->lastSettledMoney - money)) / 5.0f);
        if (work->moneyTimer == 0)
        {
            work->displayedMoney = money;
            work->lastSettledMoney = money;
        }
    }
    else
    {
        work->displayedMoney = money;
    }

    if ((work->flags & FCL_MONEY_SLIDE_IN_FIRST) != 0)
    {
        work->balanceSlideTimer++;
        work->balanceSlide = (work->balanceSlideTimer * 0xff) / 10;
        if (work->balanceSlideTimer >= 10)
        {
            work->flags &= ~1;
            work->balanceSlide = 0xff;
            work->balanceSlideTimer = 0;
        }
    }
    else if ((work->flags & FCL_MONEY_SLIDE_OUT_FIRST) != 0)
    {
        work->balanceSlideTimer++;
        work->balanceSlide = 0xff - (work->balanceSlideTimer * 0xff) / 10;
        if (work->balanceSlideTimer >= 10)
        {
            work->flags &= ~2;
            work->balanceSlide = 0;
            work->balanceSlideTimer = 0;
        }
    }

    if ((work->flags & FCL_MONEY_SLIDE_IN_SECOND) != 0)
    {
        work->priceSlideTimer++;
        work->priceSlide = (work->priceSlideTimer * 0xff) / 10;
        if (work->priceSlideTimer >= 10)
        {
            work->flags &= ~4;
            work->priceSlide = 0xff;
            work->priceSlideTimer = 0;
        }
    }
    else if ((work->flags & FCL_MONEY_SLIDE_OUT_SECOND) != 0)
    {
        work->priceSlideTimer++;
        work->priceSlide = 0xff - (work->priceSlideTimer * 0xff) / 10;
        if (work->priceSlideTimer >= 10)
        {
            work->flags &= ~8;
            work->priceSlide = 0;
            work->priceSlideTimer = 0;
        }
    }
    return 0;
}

/* Draw callback of the MONEY node. */
// FUN_003EE920
u32 fclShopMoneyNodeDraw(NmContext* ctx, NmNode* node)
{
    extern float cosf(float);
    extern float sinf(float);
    FclShopMain* shop = (FclShopMain*)nmSeqGetExtra(ctx);
    FclShopMoneyWork* work;
    u32 value;
    float cosine;
    float zero;
    s32 x;
    s32 textX;
    char text[32];
    s32 descriptors[18] = { 29, 30, 29, 30, 33, 34, 18, 19, 85, 86, 29, 30, 29, 30, 29, 30, 29, 30 };


    if (shop->mode == FCL_SHOP_ELIZABETH)
    {
        return 0;
    }

    work = (FclShopMoneyWork*)nmSeqNodeGetWork(node);
    value = work->displayedMoney;
    cosine = cosf((1.5707964f * (float)work->balanceSlide) / 255.0f);
    x = (s32)(sinf((1.5707964f * (float)work->priceSlide) / 255.0f) * 300.0f + cosine * 300.0f);
    zero = 0.0f;
    fclDrawPackSprite(x, 0, zero, 0xff, descriptors[shop->mode * 2], 0);
    fclDrawPackSprite(x, -3, 0.0f, 0xff, descriptors[shop->mode * 2 + 1], 0);
    sprintf(text, sFclShopDecimalFormat, value);
    textX = x + 0x26d;
    fclDrawNumber(textX, 0x27, 0.0f, 0xff, 0, text, (FCL_NUMBER_ALIGN_RIGHT | FCL_NUMBER_GROUP_THOUSANDS));

    cosine = cosf((1.5707964f * (float)work->priceSlide) / 255.0f);
    x = (s32)(cosine * 300.0f);
    fclDrawPackSprite(x, -0xc, 0.0f, 0xff, descriptors[shop->mode * 2], 0);
    fclDrawPackSprite(x, 10, 0.0f, 0xff, descriptors[shop->mode * 2], 0);
    fclDrawPackSprite(x, -3, 0.0f, 0xff, descriptors[shop->mode * 2 + 1], 0);
    sprintf(text, sFclShopDecimalFormat, value);
    textX = x + 0x26d;
    fclDrawNumber(textX, 0x1c, 0.0f, 0xff, 0, text, (FCL_NUMBER_ALIGN_RIGHT | FCL_NUMBER_GROUP_THOUSANDS));
    sprintf(text, sFclShopDecimalFormat, work->price);
    textX = x + 0x26d;
    fclDrawNumber(textX, 0x31, 0.0f, 0xff, 0, text, (FCL_NUMBER_ALIGN_RIGHT | FCL_NUMBER_GROUP_THOUSANDS));

    return 0;
}

// FUN_003EEC60
void fclShopMoneyNodeRequestSlide(int fadeType)
{
    FclShopMain* shop;
    FclShopMoneyWork* work;

    shop = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
    work = (FclShopMoneyWork*)nmSeqNodeGetWork(shop->nodes[FCL_SHOP_NODE_MONEY - 1]);
    if (fadeType == 0)
    {
        work->flags = work->flags | FCL_MONEY_SLIDE_IN_FIRST;
    }
    else if (fadeType == 1)
    {
        work->flags = work->flags | FCL_MONEY_SLIDE_OUT_FIRST;
    }
    else if (fadeType == 2)
    {
        work->flags = work->flags | FCL_MONEY_SLIDE_IN_SECOND;
    }
    else if (fadeType == 3)
    {
        work->flags = work->flags | FCL_MONEY_SLIDE_OUT_SECOND;
    }
}

// FUN_003EED10
void fclShopMoneyNodeSetPrice(u32 price)
{
    FclShopMain* shop;
    FclShopMoneyWork* work;

    shop = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
    work = (FclShopMoneyWork*)nmSeqNodeGetWork(shop->nodes[FCL_SHOP_NODE_MONEY - 1]);
    work->price = price;
}

// FUN_003EED50
u32 fclShopMoneyNodeGetDisplayed(void)
{
    FclShopMain* shop;
    FclShopMoneyWork* work;

    shop = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
    work = (FclShopMoneyWork*)nmSeqNodeGetWork(shop->nodes[FCL_SHOP_NODE_MONEY - 1]);
    return work->displayedMoney;
}

// FUN_003EED90
void fclShopSubtitleNodeStart(FclShopMain* shop)
{
    NmNodeDesc desc;
    NmNode* node;

    desc = sFclShopSubtitleNodeDesc;
    node = nmSeqCreateNode(gFclShopContext, FCL_SHOP_NODE_SUBTITLE, &desc, 0, 2);
    if (shop != NULL)
    {
        shop->nodes[FCL_SHOP_NODE_SUBTITLE - 1] = node;
    }
}

// FUN_003EEE10
u32 fclShopSubtitleNodeInit(NmContext* ctx, NmNode* node)
{
    nmSeqGetExtra(ctx);
    nmSeqNodeGetWork(node);
    return 0;
}

// FUN_003EEE50
s32 fclShopSubtitleNodeDestroy(s32 unused, NmNode* trackId, s32 unusedChannel) {
    nmSeqNodeGetWork(trackId);
    return 0;
}

typedef struct FclShopGuidePose {
    s16 x;
    s16 y;
    s8 id;
    u8 alpha;
    s16 timer;
} FclShopGuidePose;

typedef struct FclShopGuideWork {
    u32 unused;
    u32 flags;
    FclShopGuidePose pose[6];
} FclShopGuideWork;

#pragma push
/* Removing this loses fclShopSubtitleNodeUpdate (MATCH nd0 -> MISMATCH nd364) - measured W161. */
#pragma opt_loop_invariants on
/* Step each flagged subtitle pose for this shop mode. Fade-in takes priority and moves any offset toward zero;
 * fade-out holds position. After five ticks reset the offsets and timer and clear the completed request bit.
 * Return 0. */
// FUN_003eee80
u32 fclShopSubtitleNodeUpdate(NmContext* ctx, NmNode* handle)
{
    typedef struct ShopMaskPair
    {
        u32 active;
        u32 fading;
    } ShopMaskPair;
    typedef struct ShopEntry
    {
        s16 x;
        s16 y;
        s16 id;
    } ShopEntry;
    typedef struct ShopEntryGroup
    {
        ShopEntry* entries;
        u32 count;
    } ShopEntryGroup;
    s32 mode = *(s32*)nmSeqGetExtra(ctx);
    ShopMaskPair masks[9] = { { 0x1, 0x2 }, { 0x4, 0x8 }, { 0x10, 0x20 }, { 0x40, 0x80 }, { 0x100, 0x200 }, { 0x400, 0x800 }, { 0x1000, 0x2000 }, { 0x4000, 0x8000 }, { 0x10000, 0x20000 } };
    s32 durations[10] = { 5, 5, 5, 5, 5, 5, 5, 5, 5, 5 };
    ShopEntry group0Storage[5] = { { -200, 0, 0 }, { -200, 0, 1 }, { -200, 0, 2 }, { -200, 0, 3 }, { -200, 0, 4 } };
    ShopEntry group1Storage[5] = { { -200, 0, 0 }, { -200, 0, 1 }, { 200, 0, 2 }, { 200, 0, 3 }, { 200, 0, 4 } };
    ShopEntry group2Storage[5] = { { -200, 0, 0 }, { -200, 0, 1 }, { -200, 0, 2 }, { -200, 0, 3 }, { -200, 0, 4 } };
    ShopEntry group3Storage[3] = { { 0, 0, 0 }, { 200, 0, 1 }, { 200, 0, 3 } };
    ShopEntry group4Storage[6] = { { 200, 0, 0 }, { -200, 0, 1 }, { -200, 0, 5 }, { -200, 0, 6 }, { -200, 0, 7 }, { -200, 0, 8 } };
    s16 group6Storage[6] = { -200, 0, 0, -200, 0, 1 };
    ShopEntry group8Storage[5] = { { 200, 0, 0 }, { -200, 0, 1 }, { 200, 0, 2 }, { 200, 0, 3 }, { 200, 0, 4 } };
    ShopEntryGroup groups[9] = { { NULL, 5 }, { NULL, 5 }, { NULL, 5 }, { NULL, 3 }, { NULL, 6 }, { NULL, 0 }, { NULL, 2 }, { NULL, 0 }, { NULL, 5 } };
    u32* source32;
    u32* dest32;
    s16* source16;
    s16* dest16;
    s32 count;
    u32 i;
    FclShopGuideWork* work;
    ShopEntry* entry;
    ShopEntry* entries;
    u8* slotBase;
    ShopEntryGroup* group;
    s16* entryId;
    s32 divisor;
    s32 fullAlpha;
    FclShopGuidePose* slot;
    s16 id;
    u32 first32;
    u32 second32;
    s16 first16;
    s16 second16;
    s16* singleSource;
    s16* singleDest;
    s32 singleCount;
    s16 singleValue;


    groups[0].entries = group0Storage;
    groups[1].entries = group1Storage;
    groups[2].entries = group2Storage;
    groups[3].entries = group3Storage;
    groups[4].entries = group4Storage;
    groups[6].entries = (ShopEntry*)group6Storage;
    groups[8].entries = group8Storage;

    work = (FclShopGuideWork*)nmSeqNodeGetWork(handle);
    group = &groups[mode];
    entries = group->entries;
    i = 0;
    divisor = 5;
    fullAlpha = 0xff;
    while (i < group->count)
    {
        entry = &entries[i];
        entryId = &entry->id;
        id = *entryId;
        if ((work->flags & masks[id].active) != 0)
        {
            slot = &work->pose[i];
            slot->id = (s8)id;
            slot->alpha = (u8)((slot->timer * fullAlpha) / divisor);
            slot->x = entry->x -
                ((slot->timer * entry->x) / divisor);
            slot->y = entry->y -
                ((slot->timer * entry->y) / divisor);
            slot->timer++;
            if (slot->timer >= durations[i])
            {
                work->flags &= ~masks[*entryId].active;
                slot->timer = 0;
                slot->alpha = 0xff;
                slot->x = 0;
                slot->y = 0;
            }
        }
        else if ((work->flags & masks[id].fading) != 0)
        {
            slot = &work->pose[i];
            slot->id = (s8)id;
            slot->alpha =
                (u8)(fullAlpha - ((slot->timer * fullAlpha) / divisor));
            slot->timer++;
            if (slot->timer >= divisor)
            {
                work->flags &= ~masks[*entryId].fading;
                slot->timer = 0;
                slot->alpha = 0;
                slot->x = 0;
                slot->y = 0;
            }
        }
        i++;
    }
    return 0;
}
#pragma pop

typedef struct FclShopGuideEntry {
    s16 plate;
    s16 caption;
} FclShopGuideEntry;

typedef struct FclShopGuideGroup {
    const FclShopGuideEntry *entries;
    u32 count;
} FclShopGuideGroup;

/* Draw callback of the SUBTITLE node. */
// FUN_003EF2B0
u32 fclShopSubtitleNodeDraw(NmContext *unused, NmNode *node)
{
    FclShopMain *shop = nmSeqGetExtra(gFclShopContext);
    FclShopGuideEntry weapons[5] = { {23, 25}, {24, 26}, {24, 27}, {24, 28}, {24, 28} };
    FclShopGuideEntry armor[5] = { {22, 25}, {23, 26}, {24, 27}, {24, 28}, {24, 28} };
    FclShopGuideEntry accessory[5] = { {25, 28}, {26, 29}, {27, 30}, {26, 31}, {27, 32} };
    FclShopGuideEntry itemTrade[3] = { {-1, 15}, {-1, 16}, {-1, 17} };
    FclShopGuideEntry parts[6] = { {-32768, 73}, {-32764, 74}, {-32765, 75}, {-32766, 76}, {-32767, 77}, {-32767, 78} };
    FclShopGuideEntry normal[5] = { {22, 25}, {23, 26}, {24, 27}, {24, 28}, {24, 28} };
    FclShopGuideEntry alternative[5] = { {22, 25}, {23, 26}, {24, 27}, {24, 28}, {24, 28} };
    FclShopGuideGroup groups[9] = {
        {NULL, 5}, {NULL, 5}, {NULL, 5}, {NULL, 3}, {NULL, 6},
        {NULL, 0}, {NULL, 5}, {NULL, 0}, {NULL, 5}
    };
    const FclShopGuideGroup *group;
    const FclShopGuideEntry *entries;
    FclShopGuideWork *work;
    s16 x;
    s16 y;
    u32 i;
    u8 alpha;

    groups[0].entries = weapons;
    groups[1].entries = armor;
    groups[2].entries = accessory;
    groups[3].entries = itemTrade;
    groups[4].entries = parts;
    groups[6].entries = normal;
    groups[8].entries = alternative;
    group = &groups[shop->mode];
    entries = group->entries;
    work = nmSeqNodeGetWork(node);
    for (i = 0; i < group->count; i++) {
        FclShopGuidePose *slot;
        const FclShopGuideEntry *entry;
        s16 plate;
        slot = &work->pose[i];
        alpha = slot->alpha;
        if (alpha != 0) {
            x = slot->x;
            y = slot->y;
            entry = &entries[i];
            plate = entry->plate;
            if (plate != -1) {
                if ((plate & 0x8000) != 0) {
                    switch (plate & 0x7fff) {
                    case 0:
                        break;
                    case 1: {
                        s32 drawX;
                        y += 324;
                        drawX = x;
                        fclDrawPackSprite(drawX, y, 0.0f, alpha, 0x43, 0);
                        fclDrawPackSprite(drawX, y, 0.0f, alpha, 0x44, 0);
                        fclDrawPackSprite(drawX, y, 0.0f, alpha, 0x45, 0);
                        fclDrawPackSprite(drawX, y, 0.0f, alpha, 0x46, 0);
                        fclDrawPackSprite(drawX, y, 0.0f, alpha, 0x47, 0);
                        break;
                    }
                    case 2: {
                        s32 drawX;
                        y += 323;
                        drawX = x;
                        fclDrawPackSprite(drawX, y, 0.0f, alpha, 0x3e, 0);
                        fclDrawPackSprite(drawX, y, 0.0f, alpha, 0x3f, 0);
                        fclDrawPackSprite(drawX, y, 0.0f, alpha, 0x40, 0);
                        fclDrawPackSprite(drawX, y, 0.0f, alpha, 0x41, 0);
                        fclDrawPackSprite(drawX, y, 0.0f, alpha, 0x42, 0);
                        break;
                    }
                    case 3: {
                        s32 drawX;
                        y += 323;
                        drawX = x;
                        fclDrawPackSprite(drawX, y, 0.0f, alpha, 0x38, 0);
                        fclDrawPackSprite(drawX, y, 0.0f, alpha, 0x39, 0);
                        fclDrawPackSprite(drawX, y, 0.0f, alpha, 0x3a, 0);
                        fclDrawPackSprite(drawX, y, 0.0f, alpha, 0x3b, 0);
                        fclDrawPackSprite(drawX, y, 0.0f, alpha, 0x3c, 0);
                        fclDrawPackSprite(drawX, y, 0.0f, alpha, 0x3d, 0);
                        break;
                    }
                    case 4: {
                        s32 drawX;
                        y += 321;
                        drawX = x;
                        fclDrawPackSprite(drawX, y, 0.0f, alpha, 0x31, 0);
                        fclDrawPackSprite(drawX, y, 0.0f, alpha, 0x32, 0);
                        fclDrawPackSprite(drawX, y, 0.0f, alpha, 0x33, 0);
                        fclDrawPackSprite(drawX, y, 0.0f, alpha, 0x34, 0);
                        fclDrawPackSprite(drawX, y, 0.0f, alpha, 0x35, 0);
                        fclDrawPackSprite(drawX, y, 0.0f, alpha, 0x36, 0);
                        fclDrawPackSprite(drawX, y, 0.0f, alpha, 0x37, 0);
                        break;
                    }
                    }
                } else {
                    fclDrawPackSprite(x, y, 0.0f, alpha, plate, 0);
                }
            }
            fclDrawPackSprite(x, y, 0.0f, alpha, entry->caption, 0);
        }
    }
    return 0;
}

/* Enable one guide plate group of the SUBTITLE node.
 * Sets bit `type` (0..17) in the SUBTITLE node's (nodes[14]) work flags: one bit per guide plate group
 * (fclShopBgAdvanceSubtitleSync maps title animation messages 5..22 to bits 0..17); fclShopSubtitleNodeUpdate fades
 * the plates whose bit is set. */
// FUN_003EF970
u32 fclShopSubtitleNodeRequestTransition(u32 type)
{
    FclShopMain* shop;
    FclShopWork* work;

    shop = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
    work = (FclShopWork*)nmSeqNodeGetWork(shop->nodes[FCL_SHOP_NODE_SUBTITLE - 1]);
    switch (type)
    {
    case 0:
        work->flags = work->flags | FCL_SUBTITLE_FLAG_ROOT_START;
        break;
    case 1:
        work->flags = work->flags | FCL_SUBTITLE_FLAG_ROOT_END;
        break;
    case FCL_SUBTITLE_BUY_LIST:
        work->flags = work->flags | FCL_SUBTITLE_FLAG_BUY_LIST;
        break;
    case FCL_SUBTITLE_BUY_QUANTITY:
        work->flags = work->flags | FCL_SUBTITLE_FLAG_BUY_QUANTITY;
        break;
    case FCL_SUBTITLE_SELL_LIST:
        work->flags = work->flags | FCL_SUBTITLE_FLAG_SELL_LIST;
        break;
    case FCL_SUBTITLE_SELL_QUANTITY:
        work->flags = work->flags | FCL_SUBTITLE_FLAG_SELL_QUANTITY;
        break;
    case FCL_SUBTITLE_BUY_SLIDE:
        work->flags = work->flags | FCL_SUBTITLE_FLAG_BUY_SLIDE;
        break;
    case FCL_SUBTITLE_BUY_FADE:
        work->flags = work->flags | FCL_SUBTITLE_FLAG_BUY_FADE;
        break;
    case FCL_SUBTITLE_SELL_SLIDE:
        work->flags = work->flags | FCL_SUBTITLE_FLAG_SELL_SLIDE;
        break;
    case FCL_SUBTITLE_SELL_FADE:
        work->flags = work->flags | FCL_SUBTITLE_FLAG_SELL_FADE;
        break;
    case FCL_SUBTITLE_TRADE_DEFAULT_START:
        work->flags = work->flags | FCL_SUBTITLE_FLAG_TRADE_DEFAULT_START;
        break;
    case FCL_SUBTITLE_TRADE_DEFAULT_END:
        work->flags = work->flags | FCL_SUBTITLE_FLAG_TRADE_DEFAULT_END;
        break;
    case FCL_SUBTITLE_TRADE_ALT_START:
        work->flags = work->flags | FCL_SUBTITLE_FLAG_TRADE_ALT_START;
        break;
    case FCL_SUBTITLE_TRADE_ALT_END:
        work->flags = work->flags | FCL_SUBTITLE_FLAG_TRADE_ALT_END;
        break;
    case FCL_SUBTITLE_FUSION_BASE_START:
        work->flags = work->flags | FCL_SUBTITLE_FLAG_FUSION_BASE_START;
        break;
    case FCL_SUBTITLE_FUSION_BASE_END:
        work->flags = work->flags | FCL_SUBTITLE_FLAG_FUSION_BASE_END;
        break;
    case FCL_SUBTITLE_FUSION_PERSONA_START:
        work->flags = work->flags | FCL_SUBTITLE_FLAG_FUSION_PERSONA_START;
        break;
    case FCL_SUBTITLE_FUSION_PERSONA_END:
        work->flags = work->flags | FCL_SUBTITLE_FLAG_FUSION_PERSONA_END;
    }
    return 0;
}

// FUN_003EFB40
void fclShopBgNodeStart(FclShopMain* shop)
{
    NmNodeDesc desc;
    NmNode* node;

    desc = sFclShopBgNodeDesc;
    node = nmSeqCreateNode(gFclShopContext, FCL_SHOP_NODE_BG, &desc, 0, 2);
    if (shop != NULL)
    {
        shop->nodes[FCL_SHOP_NODE_BG - 1] = node;
    }
}

// FUN_003EFBC0
u32 fclShopBgNodeInit(NmContext* ctx, NmNode* node)
{
    FclShopMain* shop;
    FclTitleNodeWork* work;
    FclShopBgManager* title;

    shop = (FclShopMain*)nmSeqGetExtra(ctx);
    work = (FclTitleNodeWork*)nmSeqNodeGetWork(node);
    title = fclShopMiscBgManagerCreate();
    work->title = title;
    title->mode = shop->mode;
    return 0;
}

// FUN_003EFC20
u32 fclShopBgNodeDestroy(NmContext* ctx, NmNode* node)
{
    FclTitleNodeWork* work;

    work = (FclTitleNodeWork*)nmSeqNodeGetWork(node);
    fclShopMiscBgManagerDestroy(work->title);
    return 0;
}

// FUN_003EFC60
u32 fclShopBgNodeUpdate(NmContext* ctx, NmNode* node)
{
    FclTitleNodeWork* work;

    work = (FclTitleNodeWork*)nmSeqNodeGetWork(node);
    fclShopMiscBgManagerUpdate(work->title);
    return 0;
}

// FUN_003EFCA0
u32 fclShopBgNodeDraw(NmContext* ctx, NmNode* node)
{
    FclTitleNodeWork* work;

    work = (FclTitleNodeWork*)nmSeqNodeGetWork(node);
    fclShopMiscBgManagerDrawPhase3(work->title);
    return 0;
}

// FUN_003EFCE0
u32 fclShopBgNodeStartLayout(s32 unused)
{
    FclShopMain* shop;
    FclTitleNodeWork* work;
    NmNode* node;

    node = NULL;
    shop = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
    if (shop != NULL)
    {
        node = shop->nodes[FCL_SHOP_NODE_BG - 1];
    }
    if (node == NULL)
    {
        return 0;
    }
    work = (FclTitleNodeWork*)nmSeqNodeGetWork(node);
    fclShopMiscBgManagerSetLayout(work->title, &sFclShopBgLayouts[shop->mode]);
    return 0;
}

// FUN_003EFD70
s32 fclShopBgNodeIsLayoutReady(s32 unused)
{
    FclShopMain* shop;
    FclTitleNodeWork* work;
    NmNode* node;

    node = NULL;
    shop = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
    if (shop != NULL)
    {
        node = shop->nodes[FCL_SHOP_NODE_BG - 1];
    }
    if (node == NULL)
    {
        return 0;
    }
    work = (FclTitleNodeWork*)nmSeqNodeGetWork(node);
    return fclShopMiscBgManagerRunSetup(work->title) != 0;
}

// FUN_003EFDE0
void fclShopBgNodeSetTarget(u32 unused, s32 value)
{
    FclShopMain* shop;
    FclTitleNodeWork* work;
    NmNode* node;

    node = NULL;
    shop = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
    if (shop->mode != FCL_SHOP_ELIZABETH)
    {
        if (shop != NULL)
        {
            node = shop->nodes[FCL_SHOP_NODE_BG - 1];
        }
        if (node != NULL)
        {
            work = (FclTitleNodeWork*)nmSeqNodeGetWork(node);
            fclShopMiscBgManagerSetTarget(work->title, value);
        }
    }
}

// FUN_003EFE60
u32 fclShopBgNodeIsDispatchingEvents(s32 reserved)
{
    FclShopMain* shop;
    FclTitleNodeWork* work;
    NmNode* node;
    u32 result;

    node = NULL;
    shop = (FclShopMain*)nmSeqGetExtra(gFclShopContext);
    if (shop != NULL)
    {
        node = shop->nodes[FCL_SHOP_NODE_BG - 1];
    }
    if (node == NULL)
    {
        result = 0;
    }
    else
    {
        work = (FclTitleNodeWork*)nmSeqNodeGetWork(node);
        result = fclShopMiscBgManagerIsDispatchingEvents(work->title);
    }
    return result;
}

// FUN_003EFED0
const FclShopSpritePackFile* fclGetSpritePackFile(s32 curveKind) {
    return &sFclShopSpritePackFiles[curveKind];
}

// FUN_003EFEF0
const FclShopSpritePackFile* fclMcGetSpritePackFile(void)
{
    return &gMcSpritePackFile;
}
/* Snapshot of what a shop stocks now (catalogue rows, link level, offer flags, stock row) for the history record. */
// FUN_003EFF00
void fclShopFillStockSnapshot(s32 shopIndex, FclShopStockResult* history)
{
    FclShopStockResult* result;
    FclShopEntry* shop;
    FclShopCatalogRow* row;
    s32 index;

    result = history;
    shop = fclShopFindEntry(shopIndex);
    index = 0;
    while ((row = fclShopNextCatalogRow(shop, &index)) != NULL)
    {
        s32 minLevel = row->minLevel;
        u8 playerLevel = datGetLevel(PC_HERO);
        if (playerLevel < minLevel)
        {
            index--;
            break;
        }
    }
    result->count = (u8)index;
    result->kind = fclShopGetSocialLinkLevel(shopIndex);
    result->value = fclShopReadOfferFlags();
    index = 0;
    fclShopSelectStockRowIndex(&shop->regularStock, 0, &index);
    result->result = index;
}









/* Reconstructed the packed shop-date availability gate and all date-mode paths. */




// Confirmed b210 floor: only five branch immediates differ at +136/+148/+160/+172/+184;
// our inner-switch exits target the final join, while retail targets the shared exit branch.
















// Confirmed b210 floor: only +128/+132 differ, with the signed halfword extension
// routed through $v0 here versus directly through $a0 in retail.








// W212: narrowing the maintained result to short measured nd187 -> nd227 and 416/432 -> 444/432; rejected as over-window.


// Retail sibling begins at 0x3f3280; comparator body reconstructed from 0x3f3280-0x3f33c8.


#pragma opt_loop_invariants reset







// Typed integer call views preserve the retail 32-bit ABI for these draw helpers.










#undef auStack_30
#undef acStack_20
#undef sStack_10
#undef sStack_e
#undef sStack_c
#undef sStack_a
#undef acStack_8

#undef auStack_30
#undef acStack_20
#undef sStack_10
#undef sStack_e
#undef sStack_c
#undef sStack_a
#undef acStack_8







// Filled in from retail disassembly: sibling fclShopListDrawRowFadeOut's pattern (3/3/1
// true-branch, 2/2/0 false-branch constants to fclShopDrawListRow/fclShopDrawFusionPersonaRow)
// applies here too, except the "else" sub-case in each branch substitutes
// iVar6 (a computed draw-x offset) and iVar5 (a computed fade alpha) for
// param_1/param_3 - a background/unselected variant of the same draw call.



// Filled in from retail disassembly, same dispatch family as the sibling
// functions above (3/3/1 true-branch, 2/2/0 false-branch constants to
// fclShopDrawListRow/fclShopDrawFusionPersonaRow). Residual: a register-bank floor (obj
// 1088B vs 1056B window); logic and constants verified against retail.



// Retyped params to match retail's dispatch to fclShopListDrawRowFadeIn/7fe0/8180
// (int coords/index, not u64); case 0xc/1 now byte-identical to retail.
// Residual: case 0x14's two adds route through a scratch reg instead of
// landing directly in $a0/$a1 - compiler scheduling floor.








// Window was wrongly 784B (should be 400B) - see fclShopCompareSellRows split below.
// Full logic rewritten from retail disasm: if/else order, switch-based
// dispatch, and int/long typing all fixed. Residual: register-bank
// choice for param_1/param_2 (s2/s1 in retail vs s5/s4 here).
// Exact remaining words are the +164/+168/+172 ordering of the $s3 sign extension
// and the independent initialization of $s5; their values and uses are identical.

// Hidden sibling: only referenced via nmCmdListSortItems(uVar7,0x3f9cb0,0) as a
// raw callback pointer literal in fclShopCreateSellList below, never via jal, so
// Ghidra's boundary scan absorbed it into FUN_003f9b20_y2's window (784B
// instead of the true 400B). Splitting it out here as its own function
// per the p3-window-nullsub-discovery Case C procedure.

























// W325 pragma sweep: opt_common_subs off nd91 -> nd89 (obj 260/272).






// W325 pragma sweep: opt_common_subs off nd156 -> nd131 (obj 440/448).












// W212: rotating the copied-table loop to retail's apparent branch target measured nd206 -> nd295 (488 -> 492 bytes); rejected.







// Confirmed pre-JAL setup-order floor: +160/+164/+168 contain the same address
// computation and signed extension, with retail materializing $a1 before $a0.


// W212: signed short result local measured nd94 -> nd117 and 240/240 -> 248/240; rejected as over-window.





// W325 pragma sweep: opt_common_subs off nd718 -> nd713 (obj 1004/1008).




// W212: signed-byte and typed-callback transfer measured nd914 -> nd972 (1344 -> 1320 bytes); rejected.
// W212: retaining the final callback across calls fixed the 0x100-byte frame but measured nd914 -> nd942 and 1344/1344 -> 1352/1344; rejected as over-window.
// W325 pragma sweep: opt_loop_invariants on nd953 -> nd939 (obj 1328/1344).












// Confirmed cyclic register-coloring floor: +60 through +100 use $a2/$a1 here
// where retail uses $a1/$a2; all five loads and their dataflow are otherwise identical.



















































// W325 pragma sweep: opt_common_subs off nd564 -> nd463 (obj 840/848).


// Confirmed b210 floor: only +0xd0 differs in commutative addu operand order
// (`addu $v0,$v1,$v0` versus `$v0,$v0,$v1`); all table loads and remaining words match.































// W325 pragma sweep: opt_loop_invariants on nd953 -> nd872 (obj 1460/1472).
#undef bStack_3c
#undef FORMAT_SHOP_RECORD_TEXT

// Addressing-signal audit: retail really uses the same two $gp-relative format-string
// addresses and the same $gp-relative float load. Only +440/+444/+448 call setup differs.





// Confirmed control-flow placement floor: +400 through +444 booleanizes the clamp
// switch here; a direct if/else measured worse (nd16 -> nd19) and was reverted.










// Typed callback values preserve retail's call setup order.


#pragma opt_common_subs reset





// W325 pragma sweep: opt_common_subs off nd1235 -> nd1212 (obj 2112/2112).











// W212: absolute u32 alias for DAT_006af930 measured nd290 -> nd295 (588 -> 592 bytes); rejected.


















































































/* FUSION_EXACT_PROTOS */

































#pragma opt_loop_invariants off











#undef asStack_80
#undef afStack_7c
#undef auStack_70
#undef auStack_60
#undef afStack_40









/* FUSION_EXACT_PROTOS */























































/* FUSION_GLOBALS */



















/* W327 measured: opt_common_subs off normalized_diff 431 -> 409; object 640/640 -> 616/640 (without/with). */

#pragma opt_common_subs reset







/* W327 measured: opt_loop_invariants on normalized_diff 804 -> 786; object 1172/1248 -> 1164/1248 (without/with). */

#pragma opt_loop_invariants reset






#pragma opt_propagation reset
/* W327 measured: opt_loop_invariants on normalized_diff 792 -> 780; object 1172/1248 -> 1164/1248 (without/with). */

#pragma opt_loop_invariants reset






/* W327 measured: opt_loop_invariants on normalized_diff 1006 -> 986; object 1404/1424 -> 1404/1424 (without/with). */

#pragma opt_loop_invariants reset

















/* W327 measured: opt_loop_invariants on normalized_diff 719 -> 672; object 1252/1280 -> 1252/1280 (without/with). */

#pragma opt_loop_invariants reset








/* W327 measured: opt_loop_invariants on normalized_diff 573 -> 524; object 1116/1152 -> 1116/1152 (without/with). */

#pragma opt_loop_invariants reset

/* W327 measured: opt_common_subs off normalized_diff 555 -> 486; object 752/736 -> 736/736 (without/with). */

#pragma opt_common_subs reset



/* W327 measured: opt_common_subs off normalized_diff 582 -> 458; object 804/784 -> 784/784 (without/with). */

#pragma opt_common_subs reset

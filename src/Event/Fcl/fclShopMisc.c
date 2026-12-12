




#include "Main/datPairKey.h"
#include "Kernel/Kwln/kwln.h"
#include "libc.h"
#include "GameIds/itemIds.h"
#include "pcId.h"
#include "datCalendar.h"
#include "GameIds/arcanaIds.h"
#include "GameIds/socialLinkIds.h"
#include "g_flags.h"
#include "nmCmdListIds.h"
#include "frFontIds.h"
#include "itfMesIds.h"
#include "hsndIds.h"
#include "Event/Fcl/fclRound2Ids.h"
#include "Kernel/Kwln/kwlnTask.h"

void H_Maestro_Rewind(KwlnTask* hmaestroTask);


extern s8 datGetSocialLinkLevel(s16 socialLink);



extern DatPersonaWork* FUN_00174a90(s16 slot);


/* nmCmdList.c, included by this TU only as the prototypes it needs. */
NmNode* nmCmdListGetConfirmed(NmContext* ctx);
void nmCmdListRequestCloseAndFinish(NmContext* ctx);





// Adds the cursor marker next to a row; retail inlines it three times into fclShopMenuUpdate.
static inline void FclShopSpawnMarker(FclShopMenu* handles, FclShopListLink* selected, u16 mode, u16 flag)
{
    FclShopPosMeta* position;
    FclShopListOwner* helper;
    FclShopContainer* container;
    FclShopListLink* link;
    FclShopMarker* marker;
    s32 id;
    s32 y;
    s32 x;

    id = selected->id;
    position = (FclShopPosMeta*)(selected->obj);
    y = position->y;
    x = position->x;
    helper = handles->helper;
    container = helper->work;
    link = (FclShopListLink*)nmListAppendNewNode(helper, helper->list.count + 1, 0x14);
    marker = (FclShopMarker*)(link->obj);
    marker->x = x;
    marker->y = y;
    marker->id = id;
    marker->flag = flag;
    marker->value = container->flags;
    marker->mode = mode;
}

void* nmSeqGetExtra();

FclShopRequestRecord *datFindRequestSlot(s16 requestId);
s16* datGetRequestSlotValue(s32 index);





#define FCL_SHOP_DISPATCH_DEFAULTS { \
  {0, 4, -100, 0, 0, 0, 0, 0, 0, 255, 0, 10}, \
  {0, 0, -32768, 0, 0, 0, 0, 0, -32768, 0, 0, 5}, \
  {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1}, \
  {0, 0, -32768, 0, 0, 0, 0, 0, 255, 0, 0, 10}, \
  {0, 0, 0, 0, 0, 0, 0, 0, 0, 255, 0, 10}, \
  {0, 0, -32768, 0, 0, 0, 0, 0, -32768, 0, 0, 5}, \
  {0, 0, -100, 0, 0, 0, 0, 0, 0, 255, 0, 10}, \
  {0, 0, -32768, 0, 0, 0, 0, 0, -32768, 0, 0, 5}, \
  {0, 0, 400, 0, 0, 0, 0, 0, 0, 255, 0, 10}, \
  {0, 0, -32768, 0, 0, 0, 0, 0, -32768, 0, 0, 5}, \
  {0, 0, -100, 0, 0, 0, 0, 0, 0, 255, 0, 10}, \
  {0, 0, -32768, 0, 0, 0, 0, 0, -32768, 0, 0, 5}, \
  {0, 0, 0, 200, 0, 0, 0, 0, 0, 255, 0, 10}, \
  {0, 0, -32768, 0, 0, 0, 0, 0, -32768, 0, 0, 5}, \
  {0, 0, 0, 0, 0, 0, 0, 0, 0, 255, 0, 10}, \
  {0, 0, -32768, 0, 0, 0, 0, 0, -32768, 0, 0, 5}, \
  {0, 0, 0, 0, 0, 0, 0, 0, 0, 255, 0, 10}, \
  {0, 0, -32768, 0, 0, 0, 0, 0, -32768, 0, 0, 5}, \
}

// Builds the output record of one dispatch case: a copy of the default key table patched with the case id,
// its COPY entry and the combined list call.
#define FCL_SHOP_DISPATCH(RESULT, ID, COPY, OUT) do { \
  FclPanelMotion table[18] = FCL_SHOP_DISPATCH_DEFAULTS; \
  table[0].panelId = (ID); table[0].delay = 0; \
  table[1].panelId = (ID); table[1].delay = 0; \
  table[2].panelId = (ID); table[2].delay = 0; \
  table[3].panelId = (ID); table[3].delay = 0; \
  table[4].panelId = (ID); table[4].delay = 0; \
  table[5].panelId = (ID); table[5].delay = 0; \
  table[6].panelId = (ID); table[6].delay = 0; \
  table[7].panelId = (ID); table[7].delay = 0; \
  table[8].panelId = (ID); table[8].delay = 0; \
  table[9].panelId = (ID); table[9].delay = 0; \
  table[10].panelId = (ID); table[10].delay = 0; \
  table[11].panelId = (ID); table[11].delay = 0; \
  table[12].panelId = (ID); table[12].delay = 0; \
  table[13].panelId = (ID); table[13].delay = 0; \
  table[14].panelId = (ID); table[14].delay = 0; \
  table[15].panelId = (ID); table[15].delay = 0; \
  table[16].panelId = (ID); table[16].delay = 0; \
  table[17].panelId = (ID); table[17].delay = 0; \
  memcpy(&(OUT), &table[COPY], sizeof(OUT)); \
  { s32 extraSize = (OUT).extraSize; fclPanelStreamApplyRecord(fclPanelStreamStartPanel((RESULT), (ID), extraSize), &(OUT)); } \
} while (0)
#define FCL_SHOP_MISC_DEFAULTS { \
  {0, 0, -100, 0, 0, 0, 0, 0, 0, 255, 0, 10}, \
  {0, 0, -32768, 0, 0, 0, 0, 0, -32768, 0, 0, 5}, \
  {0, 0, 100, 0, 0, 0, 0, 0, 0, 255, 0, 10}, \
  {0, 0, -32768, 0, 0, 0, 0, 0, -32768, 0, 0, 5}, \
  {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1}, \
  {0, 0, 0, 0, 0, 0, 0, 0, 255, 0, 0, 18}, \
  {0, 0, 400, 0, 0, 0, 0, 0, 0, 255, 0, 10}, \
  {0, 0, 0, 0, 0, 0, 0, 0, -32768, 0, 0, 4}, \
  {0, 0, -100, 0, 0, 0, 0, 0, 0, 255, 0, 10}, \
  {0, 0, 0, 0, 0, 0, 0, 0, -32768, 0, 0, 4}, \
  {0, 0, 100, 0, 0, 0, 0, 0, 0, 255, 0, 10}, \
  {0, 0, 0, 0, 0, 0, 0, 0, -32768, 0, 0, 4}, \
  {0, 0, -100, 0, 0, 0, 0, 0, 0, 255, 0, 10}, \
  {0, 0, 0, 0, 0, 0, 0, 0, -32768, 0, 0, 4}, \
  {0, 0, 100, 0, 0, 0, 0, 0, 0, 255, 0, 10}, \
  {0, 0, 0, 0, 0, 0, 0, 0, -32768, 0, 0, 4}, \
  {0, 0, -300, 0, 0, 0, 0, 0, 0, 255, 0, 10}, \
  {0, 0, 0, 0, 0, 0, 0, 0, -32768, 0, 0, 4}, \
  {0, 0, -300, 0, 0, 0, 0, 0, 0, 255, 0, 10}, \
  {0, 0, 0, 0, 0, 0, 0, 0, -32768, 0, 0, 4}, \
  {0, 0, 300, 0, 0, 0, 0, 0, 0, 255, 0, 10}, \
  {0, 0, 0, 0, 0, 0, 0, 0, -32768, 0, 0, 4}, \
  {0, 0, 100, 0, 0, 0, 0, 0, 0, 255, 0, 10}, \
  {0, 0, 0, 0, 60, 0, 0, 0, -32768, 0, 0, 4}, \
  {0, 0, 300, 0, 0, 0, 0, 0, 0, 255, 0, 10}, \
  {0, 0, 0, 0, 60, 0, 0, 0, -32768, 0, 0, 4}, \
  {0, 0, 0, 0, 0, 0, 0, 0, 0, 255, 0, 10}, \
  {0, 0, 0, 0, 0, 0, 0, 0, -32768, 0, 0, 5}, \
}

// Builds the output record of one result case: a copy of the default key table patched with the case id and
// field, its COPY entry and the combined list call.
#define FCL_SHOP_MISC_BUILD(RESULT, ID, FIELD, COPY, OUT) do { \
  FclPanelMotion table[28] = FCL_SHOP_MISC_DEFAULTS; \
  table[0].panelId = (ID); table[0].delay = (FIELD); \
  table[1].panelId = (ID); table[1].delay = (FIELD); \
  table[2].panelId = (ID); table[2].delay = (FIELD); \
  table[3].panelId = (ID); table[3].delay = (FIELD); \
  table[4].panelId = (ID); table[4].delay = (FIELD); \
  table[5].panelId = (ID); table[5].delay = (FIELD); \
  table[6].panelId = (ID); table[6].delay = (FIELD); \
  table[7].panelId = (ID); table[7].delay = (FIELD); \
  table[8].panelId = (ID); table[8].delay = (FIELD); \
  table[9].panelId = (ID); table[9].delay = (FIELD); \
  table[10].panelId = (ID); table[10].delay = (FIELD); \
  table[11].panelId = (ID); table[11].delay = (FIELD); \
  table[12].panelId = (ID); table[12].delay = (FIELD); \
  table[13].panelId = (ID); table[13].delay = (FIELD); \
  table[14].panelId = (ID); table[14].delay = (FIELD); \
  table[15].panelId = (ID); table[15].delay = (FIELD); \
  table[16].panelId = (ID); table[16].delay = (FIELD); \
  table[17].panelId = (ID); table[17].delay = (FIELD); \
  table[18].panelId = (ID); table[18].delay = (FIELD); \
  table[19].panelId = (ID); table[19].delay = (FIELD); \
  table[20].panelId = (ID); table[20].delay = (FIELD); \
  table[21].panelId = (ID); table[21].delay = (FIELD); \
  table[22].panelId = (ID); table[22].delay = (FIELD); \
  table[23].panelId = (ID); table[23].delay = (FIELD); \
  table[24].panelId = (ID); table[24].delay = (FIELD); \
  table[25].panelId = (ID); table[25].delay = (FIELD); \
  table[26].panelId = (ID); table[26].delay = (FIELD); \
  table[27].panelId = (ID); table[27].delay = (FIELD); \
  memcpy(&(OUT), &table[COPY], sizeof(OUT)); \
  { s32 extraSize = (OUT).extraSize; fclPanelStreamApplyRecord(fclPanelStreamStartPanel((RESULT), (ID), extraSize), &(OUT)); } \
} while (0)
u32 datSocialLinkLevelIsNotZero(s16 socialLink);
void datAddSocialLinkExp(s16 socialLink, s32 amount);
void datStartSocialLink(s16 socialLink);
s32 datHasPendingSocialLinkRankUp(s32 socialLink);

float gFloat0p8;
float gFclShopDimAlphaScale;
float gFclShopZoomInRise;
float gFclShopZoomSettleDrop;
float gFclShopZoomSettleFrom;
FclShopPersonaSkill *gFclShopPersonaSkills;
s32 gFclShopPersonaSkillCount;
FclShopSlot *gFclShopSlots; // SLUS 0x7cd8f0 -> 0x6ad4c0. See docs/modder-joins.md#request-slot.
FclShopItemKey *gFclShopItemKeys;
// Provisional name: 'Slot' is the row struct's name FclShopSlotRow
FclShopSlotRow *gFclShopSlotRows;
FclShopKeyRule *gFclShopKeyRules;
u32 gFclShopItemKeyCount;
u32 gFclShopKeyRuleCount;
u32 gFclShopSlotRowCount;
/* FUSION_EXACT_PROTOS */
extern float sinf(float);
extern float cosf(float);
void nmListDestroyContext(NmContext* ctx);
u32 datGetScenarioMode(void);
u16 datPersonaGetEquippedHeroPersonaId(void);
f32 datGetRankScale(s16 row, s16 column);
u8 datGetEquipmentRank(s16 pcId, s32 equipmentIdx);















void datGetShopDelivery(void* destination);












// Measured fclShopMenuDrawPanelDrugstore: direct call nd8; alias alone nd8; typed byte-pointer a1 nd0 (object 432).

NmContext *fclShopCreateStockSnapshotList(s32 title, s32 alt, u32 options);












  /* not fclShop.h's menu node object (0x0c bytes + NmContext*) */






















































































/* The calendar insert receives the raw slot word and returns a success flag. */
s32 datAddRequest();






























































void datApplyPendingSocialLinkRankUp(u64 socialLink);
extern const char* datGetItemName(s16 id, s16 rank);
void itfMesMngSetVariableText(s32 windowIndex, s32 slot, const void *text);
void itfMesMngSetVariable(s32 windowIndex, s32 slot, s32 value, u32 format);
DatPersonaWork *datGetPersonaByCompendium(s32 idx);
s32 datPersonaFindSkillIdx(DatPersonaWork *persona, u16 skillId);
void H_Maestro_SetAlphaMult(KwlnTask* hmaestroTask, f32 alphaMult);


/* FUSION_GLOBALS */
static char sFclSlotNameFormat[4] = "%s";
static const char sFclSlotEmptyFormat[] = "oooooooo";
static FclShopListEntry sFclShopWeaponJourneyRegularStockRow0Entries[1] = // 007cd7e0
{
    { 0, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopWeaponJourneyRegularStockRow2Entries[1] = // 007cd7e8
{
    { ARMOR_BASEBALL_JERSEY, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopWeaponJourneyStock1Row0Entries[1] = // 007cd7f0
{
    { 0, 0, 0, 8, 1, 0 },
};
static FclShopListEntry sFclShopAccessoryJourneyRegularStockRow0Entries[1] = // 007cd7f8
{
    { 0, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopAccessoryJourneyStock1Row0Entries[1] = // 007cd800
{
    { 0, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopDrugstoreJourneyRegularStockRow0Entries[1] = // 007cd808
{
    { 0, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopAntiqueJourneyRegularStockRow0Entries[1] = // 007cd810
{
    { WEAPON_ALBIREO, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopAntiqueJourneyCatalogRow1Entries[1] = // 007cd818
{
    { WEAPON_GRENADE_LAUNCHER, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopAntiqueJourneyCatalogRow2Entries[1] = // 007cd820
{
    { WEAPON_ORGONE_RIFLE, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopAntiqueJourneyCatalogRow3Entries[1] = // 007cd828
{
    { WEAPON_MEDUSA, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopAntiqueJourneyCatalogRow4Entries[1] = // 007cd830
{
    { WEAPON_RAILGUN, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopAntiqueJourneyCatalogRow5Entries[1] = // 007cd838
{
    { WEAPON_KISS_OF_ATHENA, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopAntiqueJourneyCatalogRow6Entries[1] = // 007cd840
{
    { WEAPON_MAXIMA_SNIPER, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopAntiqueJourneyCatalogRow7Entries[1] = // 007cd848
{
    { WEAPON_PANDEMONIUM, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopWeaponAnswerRegularStockRow0Entries[1] = // 007cd850
{
    { 0, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopWeaponAnswerStock1Row0Entries[1] = // 007cd858
{
    { 0, 0, 0, 8, 1, 0 },
};
static FclShopListEntry sFclShopAccessoryAnswerRegularStockRow0Entries[1] = // 007cd860
{
    { 0, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopAccessoryAnswerStock1Row0Entries[1] = // 007cd868
{
    { 0, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopDrugstoreAnswerRegularStockRow0Entries[1] = // 007cd870
{
    { 0, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopAntiqueAnswerRegularStockRow0Entries[1] = // 007cd878
{
    { WEAPON_ALBIREO, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopAntiqueAnswerCatalogRow1Entries[1] = // 007cd880
{
    { WEAPON_GRENADE_LAUNCHER, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopAntiqueAnswerCatalogRow2Entries[1] = // 007cd888
{
    { WEAPON_ORGONE_RIFLE, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopAntiqueAnswerCatalogRow3Entries[1] = // 007cd890
{
    { WEAPON_MEDUSA, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopAntiqueAnswerCatalogRow4Entries[1] = // 007cd898
{
    { WEAPON_RAILGUN, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopAntiqueAnswerCatalogRow5Entries[1] = // 007cd8a0
{
    { WEAPON_KISS_OF_ATHENA, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopAntiqueAnswerCatalogRow6Entries[1] = // 007cd8a8
{
    { WEAPON_MAXIMA_SNIPER, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopAntiqueAnswerCatalogRow7Entries[1] = // 007cd8b0
{
    { WEAPON_PANDEMONIUM, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopLotJourneyRegularStockRow0Entries[1] = // 007cd8b8
{
    { ITEM_MUSCLE_DRINK, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopWeaponJourneyRegularStockRow1Entries[7] = // 006a99d0
{
    { ARMOR_BLUE_SHORTS, 0, 0, 0, -1, 0 },
    { ARMOR_PINK_BIKINI, 0, 0, 0, -1, 0 },
    { ARMOR_BLUE_SWIMWEAR, 0, 0, 0, -1, 0 },
    { ARMOR_ELEGANT_BIKINI, 0, 0, 0, -1, 0 },
    { ARMOR_SKY_SUNDRESS, 0, 0, 0, -1, 0 },
    { ARMOR_BASEBALL_JERSEY, 0, 0, 0, -1, 0 },
    { ARMOR_RED_SHORTS, 0, 0, 0, -1, 0 },
};
static FclShopStockRow sFclShopWeaponJourneyRegularStockRows[3] = // 006a9a10
{
    { { 0, 0 }, 100, 0, 1, sFclShopWeaponJourneyRegularStockRow0Entries, { 127, 0, 0, 0 } },
    { { 0, 0 }, 100, 0, 7, sFclShopWeaponJourneyRegularStockRow1Entries, { 127, 0, 4568, 4298 } },
    { { 0, 0 }, 100, 0, 1, sFclShopWeaponJourneyRegularStockRow2Entries, { 127, 0, 4678, 4298 } },
};
static FclShopStockRow sFclShopWeaponJourneyStock0Rows[1] = // 006a9a50
{
    { { 0, 0 }, 100, 0, 0, 0, { 2, 0, 0, 0 } },
};
static FclShopStockRow sFclShopWeaponJourneyStock1Rows[1] = // 006a9a70
{
    { { 0, 0 }, 100, 0, 1, sFclShopWeaponJourneyStock1Row0Entries, { 127, 0, 4353, 4382 } },
};
static FclShopTier sFclShopWeaponJourneyTiers[11] = // 006a9a90
{
    { { 0, 0, 0, 0 }, 0, 0, { -1, -1, 49, 50, 51, -1 }, { -1, -1, -1, -1 } },
    { { 0, 0, 0, 0 }, 0, 0, { 30, 34, 49, 50, 51, -1 }, { -1, -1, -1, -1 } },
    { { 0, 0, 0, 0 }, 0, 0, { 30, 34, 49, 50, 51, -1 }, { -1, 52, 53, -1 } },
    { { 0, 0, 0, 0 }, 0, 0, { 29, 34, 49, 50, 51, -1 }, { -1, 54, 55, -1 } },
    { { 0, 0, 0, 0 }, 0, 0, { 29, 34, 49, 50, 51, -1 }, { -1, 56, 57, -1 } },
    { { 0, 0, 0, 0 }, 0, 0, { 29, 34, 49, 50, 51, -1 }, { -1, 56, 57, -1 } },
    { { 0, 0, 0, 0 }, 0, 0, { 29, 34, 49, 50, 51, -1 }, { -1, 56, 57, -1 } },
    { { 0, 0, 0, 0 }, 0, 0, { 29, 34, 49, 50, 51, -1 }, { -1, 56, 57, -1 } },
    { { 0, 0, 0, 0 }, 0, 0, { 29, 34, 49, 50, 51, -1 }, { -1, 56, 57, -1 } },
    { { 0, 0, 0, 0 }, 0, 0, { 29, 34, 49, 50, 51, -1 }, { -1, 56, 57, -1 } },
    { { 0, 0, 0, 0 }, 0, 0, { 29, 34, 49, 50, 51, -1 }, { -1, 56, 57, -1 } },
};
static FclShopListEntry sFclShopWeaponJourneyCatalogRow0Entries[7] = // 006a9bf0
{
    { WEAPON_KISHIDO_BLADE, 0, 0, 0, -1, 0 },
    { WEAPON_GLADIUS, 0, 0, 0, -1, 0 },
    { WEAPON_SHORT_BOW, 0, 0, 0, -1, 0 },
    { ARMOR_RASH_GUARD, 0, 0, 0, -1, 0 },
    { ARMOR_CAMO_SHIRT, 0, 0, 0, -1, 0 },
    { BOOTS_RUBBER_SOLE, 0, 0, 0, -1, 0 },
    { BOOTS_HIGH_TECH_SANDALS, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopWeaponJourneyCatalogRow1Entries[8] = // 006a9c30
{
    { WEAPON_BASTARD_SWORD, 0, 0, 0, -1, 0 },
    { WEAPON_SABER, 0, 0, 0, -1, 0 },
    { WEAPON_BRASS_KNUCKLES, 0, 0, 0, -1, 0 },
    { WEAPON_SIRENS_SONG, 0, 0, 0, -1, 0 },
    { ARMOR_AMENITY_SUIT, 0, 0, 0, -1, 0 },
    { ARMOR_BULLETPROOF_SHIRT, 0, 0, 0, -1, 0 },
    { BOOTS_LEATHER_BOOTS, 0, 0, 0, -1, 0 },
    { BOOTS_INLINE_SKATES, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopWeaponJourneyCatalogRow2Entries[8] = // 006a9c70
{
    { WEAPON_RAIKOU, 0, 0, 0, -1, 0 },
    { WEAPON_ELEGANT_FLEURET, 0, 0, 0, -1, 0 },
    { WEAPON_SONIC_FIST, 0, 0, 0, -1, 0 },
    { WEAPON_SHIGETOU_YUMI, 0, 0, 0, -1, 0 },
    { ARMOR_METAL_PROTECTOR, 0, 0, 0, -1, 0 },
    { ARMOR_MASTERS_GARMENT, 0, 0, 0, -1, 0 },
    { BOOTS_MECHANICAL_GETA, 0, 0, 0, -1, 0 },
    { BOOTS_COMBAT_BOOTS, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopWeaponJourneyCatalogRow3Entries[8] = // 006a9cb0
{
    { WEAPON_TWO_HANDED_SWORD, 0, 0, 0, -1, 0 },
    { WEAPON_SILVER_SABER, 0, 0, 0, -1, 0 },
    { WEAPON_BEAST_FANGS, 0, 0, 0, -1, 0 },
    { WEAPON_UTA, 0, 0, 0, -1, 0 },
    { ARMOR_AMIGO_PONCHO, 0, 0, 0, -1, 0 },
    { ARMOR_BULLETPROOF_VEST, 0, 0, 0, -1, 0 },
    { BOOTS_CRIMSON_GREAVES, 0, 0, 0, -1, 0 },
    { BOOTS_MAGIC_SANDALS, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopWeaponJourneyCatalogRow4Entries[13] = // 006a9cf0
{
    { WEAPON_DARK_SLAYER, 0, 0, 0, -1, 0 },
    { WEAPON_TIZONA, 0, 0, 0, -1, 0 },
    { WEAPON_KAISER_KNUCKLES, 0, 0, 0, -1, 0 },
    { WEAPON_HEAVY_AXE, 0, 0, 0, -1, 0 },
    { WEAPON_CROSS_SPEAR, 0, 0, 0, -1, 0 },
    { WEAPON_KAMATHA, 0, 0, 0, -1, 0 },
    { WEAPON_GRENADE_LAUNCHER, 0, 0, 0, -1, 0 },
    { ARMOR_TETRA_JAMMER, 0, 0, 0, -1, 0 },
    { ARMOR_ROBE_OF_SALVATION, 0, 0, 0, -1, 0 },
    { ARMOR_ARAMID_FULL_SHELL, 0, 0, 0, -1, 0 },
    { BOOTS_CYBER_SHOES, 0, 0, 0, -1, 0 },
    { BOOTS_SILENT_SANDALS, 0, 0, 0, -1, 0 },
    { BOOTS_FULLERENE_LEGS, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopWeaponJourneyCatalogRow5Entries[15] = // 006a9d60
{
    { WEAPON_TSUBAKI_MARU, 0, 0, 0, -1, 0 },
    { WEAPON_SKREP, 0, 0, 0, -1, 0 },
    { WEAPON_FISTS_OF_FURY, 0, 0, 0, -1, 0 },
    { WEAPON_OGRE_HAMMER, 0, 0, 0, -1, 0 },
    { WEAPON_SEXY_LANCE, 0, 0, 0, -1, 0 },
    { WEAPON_HIGO_YUMI, 0, 0, 0, -1, 0 },
    { WEAPON_BLITZ_KUNAI, 0, 0, 0, -1, 0 },
    { WEAPON_ORGONE_RIFLE, 0, 0, 0, -1, 0 },
    { ARMOR_MANTLE_OF_WIND, 0, 0, 0, -1, 0 },
    { ARMOR_ROBE_OF_WARDING, 0, 0, 0, -1, 0 },
    { ARMOR_LEATHER_DOG_SUIT, 0, 0, 0, -1, 0 },
    { ARMOR_ARAMID_PLATE, 0, 0, 0, -1, 0 },
    { BOOTS_NEEDLE_SHOES, 0, 0, 0, -1, 0 },
    { BOOTS_JET_BOOTS, 0, 0, 0, -1, 0 },
    { BOOTS_CERAMIC_LEGS, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopWeaponJourneyCatalogRow6Entries[15] = // 006a9de0
{
    { WEAPON_CLAYMORE, 0, 0, 0, -1, 0 },
    { WEAPON_SIN_BLADE, 0, 0, 0, -1, 0 },
    { WEAPON_WICKED_CESTUS, 0, 0, 0, -1, 0 },
    { WEAPON_MEGATON_ROD, 0, 0, 0, -1, 0 },
    { WEAPON_LANCE_OF_DEATH, 0, 0, 0, -1, 0 },
    { WEAPON_COMPOSITE_BOW, 0, 0, 0, -1, 0 },
    { WEAPON_SILVER_MOON, 0, 0, 0, -1, 0 },
    { WEAPON_MEDUSA, 0, 0, 0, -1, 0 },
    { ARMOR_DEFENDER_CLOAK, 0, 0, 0, -1, 0 },
    { ARMOR_GIGANTIC_ARMOR, 0, 0, 0, -1, 0 },
    { ARMOR_LIGHT_DOG_SUIT, 0, 0, 0, -1, 0 },
    { ARMOR_ARAMID_COMPOUND, 0, 0, 0, -1, 0 },
    { BOOTS_GREAVES_OF_DAWN, 0, 0, 0, -1, 0 },
    { BOOTS_ASSASSINS_SHOES, 0, 0, 0, -1, 0 },
    { BOOTS_COBALT_LEGS, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopWeaponJourneyCatalogRow7Entries[15] = // 006a9e60
{
    { WEAPON_DEATHBRINGER, 0, 0, 0, -1, 0 },
    { WEAPON_MAIN_GAUCHE, 0, 0, 0, -1, 0 },
    { WEAPON_TITANIC_KNUCKLES, 0, 0, 0, -1, 0 },
    { WEAPON_GUILLOTINE_AXE, 0, 0, 0, -1, 0 },
    { WEAPON_RANSEUR, 0, 0, 0, -1, 0 },
    { WEAPON_GREAT_BOW, 0, 0, 0, -1, 0 },
    { WEAPON_SWORD_BREAKER, 0, 0, 0, -1, 0 },
    { WEAPON_RAILGUN, 0, 0, 0, -1, 0 },
    { ARMOR_KUKAIS_VESTMENT, 0, 0, 0, -1, 0 },
    { ARMOR_KAISER_ARMOR, 0, 0, 0, -1, 0 },
    { ARMOR_TITANIUM_DOG_SUIT, 0, 0, 0, -1, 0 },
    { ARMOR_ERGO_SCALE, 0, 0, 0, -1, 0 },
    { BOOTS_KILLER_CLEATS, 0, 0, 0, -1, 0 },
    { BOOTS_LION_SANDALS, 0, 0, 0, -1, 0 },
    { BOOTS_TITANIUM_LEGS, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopWeaponJourneyCatalogRow8Entries[15] = // 006a9ee0
{
    { WEAPON_ZWEIHANDER, 0, 0, 0, -1, 0 },
    { WEAPON_ASCALON, 0, 0, 0, -1, 0 },
    { WEAPON_CRUSHER_FIST, 0, 0, 0, -1, 0 },
    { WEAPON_COLOSSUS, 0, 0, 0, -1, 0 },
    { WEAPON_OUKA_JUMONJI, 0, 0, 0, -1, 0 },
    { WEAPON_HEROS_BOW, 0, 0, 0, -1, 0 },
    { WEAPON_PESH_KABZ, 0, 0, 0, -1, 0 },
    { WEAPON_KISS_OF_ATHENA, 0, 0, 0, -1, 0 },
    { ARMOR_CARBON_JACKET, 0, 0, 0, -1, 0 },
    { ARMOR_PHANTOM_ROBE, 0, 0, 0, -1, 0 },
    { ARMOR_CROSS_DOG_SUIT, 0, 0, 0, -1, 0 },
    { ARMOR_ERGO_ARMOR, 0, 0, 0, -1, 0 },
    { BOOTS_MIRAGE_SANDALS, 0, 0, 0, -1, 0 },
    { BOOTS_SHOES_OF_BANE, 0, 0, 0, -1, 0 },
    { BOOTS_CERMET_LEGS, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopWeaponJourneyCatalogRow9Entries[15] = // 006a9f60
{
    { WEAPON_TOBI_BOTARU, 0, 0, 0, -1, 0 },
    { WEAPON_DAMASCUS_RAPIER, 0, 0, 0, -1, 0 },
    { WEAPON_SUPREME_GLOVES, 0, 0, 0, -1, 0 },
    { WEAPON_GAEAS_GRACE, 0, 0, 0, -1, 0 },
    { WEAPON_VOULGE, 0, 0, 0, -1, 0 },
    { WEAPON_LIGHTNING_BOW, 0, 0, 0, -1, 0 },
    { WEAPON_SHADOWREND, 0, 0, 0, -1, 0 },
    { WEAPON_MAXIMA_SNIPER, 0, 0, 0, -1, 0 },
    { ARMOR_FINAL_ARMOR, 0, 0, 0, -1, 0 },
    { ARMOR_DEMONS_MAIL, 0, 0, 0, -1, 0 },
    { ARMOR_POWERED_DOG_SUIT, 0, 0, 0, -1, 0 },
    { ARMOR_FIFTH_NUMBER, 0, 0, 0, -1, 0 },
    { BOOTS_IDATENS_SANDALS, 0, 0, 0, -1, 0 },
    { BOOTS_WAR_GODS_BOOTS, 0, 0, 0, -1, 0 },
    { BOOTS_ERGO_LEGS, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopWeaponJourneyCatalogRow10Entries[15] = // 006a9fe0
{
    { WEAPON_GALAHADS_SWORD, 0, 0, 0, -1, 0 },
    { WEAPON_GIMLET, 0, 0, 0, -1, 0 },
    { WEAPON_WINGS_OF_VANTH, 0, 0, 0, -1, 0 },
    { WEAPON_YANYUE_DAO, 0, 0, 0, -1, 0 },
    { WEAPON_YOICHIS_BOW, 0, 0, 0, -1, 0 },
    { WEAPON_ATHAME, 0, 0, 0, -1, 0 },
    { WEAPON_CELTIS, 0, 0, 0, -1, 0 },
    { WEAPON_PANDEMONIUM, 0, 0, 0, -1, 0 },
    { ARMOR_PAPAL_ROBE, 0, 0, 0, -1, 0 },
    { ARMOR_SILVER_PLATE, 0, 0, 0, -1, 0 },
    { ARMOR_DARK_DOG_SUIT, 0, 0, 0, -1, 0 },
    { ARMOR_PAPILLON_METHOD, 0, 0, 0, -1, 0 },
    { BOOTS_HOLY_SHOES, 0, 0, 0, -1, 0 },
    { BOOTS_HANZOS_SANDALS, 0, 0, 0, -1, 0 },
    { BOOTS_KUGELBEIN, 0, 0, 0, -1, 0 },
};
static FclShopCatalogRow sFclShopWeaponJourneyCatalogRows[11] = // 006aa060
{
    { 1, 7, sFclShopWeaponJourneyCatalogRow0Entries },
    { 9, 8, sFclShopWeaponJourneyCatalogRow1Entries },
    { 17, 8, sFclShopWeaponJourneyCatalogRow2Entries },
    { 26, 8, sFclShopWeaponJourneyCatalogRow3Entries },
    { 32, 13, sFclShopWeaponJourneyCatalogRow4Entries },
    { 39, 15, sFclShopWeaponJourneyCatalogRow5Entries },
    { 47, 15, sFclShopWeaponJourneyCatalogRow6Entries },
    { 55, 15, sFclShopWeaponJourneyCatalogRow7Entries },
    { 60, 15, sFclShopWeaponJourneyCatalogRow8Entries },
    { 65, 15, sFclShopWeaponJourneyCatalogRow9Entries },
    { 70, 15, sFclShopWeaponJourneyCatalogRow10Entries },
};
static FclShopLineRow sFclShopWeaponJourneyLineARows[24] = // 006aa0f0
{
    { 0, 0xffff, { 255, 255 }, { 32, -1, -1, -1 }, { 127, 0, 0, 0 } },
    { 0, 0xffff, { 255, 255 }, { 32, -1, -1, -1 }, { 127, 0, 4353, 4382 } },
    { 0, 0xffff, { 255, 255 }, { 33, -1, -1, -1 }, { 127, 0, 4417, 4425 } },
    { 4, 0xffff, { 255, 255 }, { 34, -1, -1, -1 }, { 127, 0, 4426, 4438 } },
    { 4, 0xffff, { 255, 255 }, { 33, -1, -1, -1 }, { 127, 0, 4439, 4447 } },
    { 4, 0xffff, { 255, 255 }, { 35, -1, -1, -1 }, { 127, 0, 4481, 4488 } },
    { 4, 0xffff, { 255, 255 }, { 36, -1, -1, -1 }, { 127, 0, 4489, 4496 } },
    { 4, 0xffff, { 255, 255 }, { 33, -1, -1, -1 }, { 127, 0, 4497, 4509 } },
    { 4, 0xffff, { 255, 255 }, { 37, -1, -1, -1 }, { 127, 0, 4510, 4551 } },
    { 4, 0xffff, { 255, 255 }, { 38, -1, -1, -1 }, { 127, 0, 4552, 4561 } },
    { 4, 0xffff, { 255, 255 }, { 33, -1, -1, -1 }, { 127, 0, 4562, 4573 } },
    { 4, 0xffff, { 255, 255 }, { 39, -1, -1, -1 }, { 127, 0, 4574, 4614 } },
    { 4, 0xffff, { 255, 255 }, { 40, -1, -1, -1 }, { 127, 0, 4615, 4624 } },
    { 4, 0xffff, { 255, 255 }, { 33, -1, -1, -1 }, { 127, 0, 4625, 4636 } },
    { 4, 0xffff, { 255, 255 }, { 41, -1, -1, -1 }, { 127, 0, 4637, 4677 } },
    { 4, 0xffff, { 255, 255 }, { 42, -1, -1, -1 }, { 127, 0, 4678, 4685 } },
    { 4, 0xffff, { 255, 255 }, { 33, -1, -1, -1 }, { 127, 0, 4686, 4698 } },
    { 4, 0xffff, { 255, 255 }, { 43, -1, -1, -1 }, { 127, 0, 4699, 4740 } },
    { 4, 0xffff, { 255, 255 }, { 44, -1, -1, -1 }, { 127, 0, 4741, 4752 } },
    { 4, 0xffff, { 255, 255 }, { 33, -1, -1, -1 }, { 127, 0, 4753, 4762 } },
    { 4, 0xffff, { 255, 255 }, { 45, -1, -1, -1 }, { 127, 0, 4763, 4803 } },
    { 4, 0xffff, { 255, 255 }, { 46, -1, -1, -1 }, { 127, 0, 4804, 4816 } },
    { 4, 0xffff, { 255, 255 }, { 33, -1, -1, -1 }, { 127, 0, 4817, 4866 } },
    { 4, 0xffff, { 255, 255 }, { 47, -1, -1, -1 }, { 127, 0, 4867, 4319 } },
};
static FclShopLineRow sFclShopWeaponJourneyLineBRows[1] = // 006aa330
{
    { 0, 0xffff, { 255, 255 }, { 29, -1, -1, -1 }, { 127, 0, 0, 0 } },
};
static FclShopData sFclShopWeaponJourneyData[1] = // 006aa350
{
    {
        0, 11, sFclShopWeaponJourneyTiers, { 24, sFclShopWeaponJourneyLineARows },
        { 1, sFclShopWeaponJourneyLineBRows },
    },
};
static FclShopStockRow sFclShopAccessoryJourneyRegularStockRows[1] = // 006aa370
{
    { { 0, 0 }, 100, 0, 1, sFclShopAccessoryJourneyRegularStockRow0Entries, { 127, 0, 0, 0 } },
};
static FclShopStockRow sFclShopAccessoryJourneyStock0Rows[1] = // 006aa390
{
    { { 0, 0 }, 100, 0, 0, 0, { 1, 0, 0, 0 } },
};
static FclShopStockRow sFclShopAccessoryJourneyStock1Rows[1] = // 006aa3b0
{
    { { 0, 0 }, 100, 0, 1, sFclShopAccessoryJourneyStock1Row0Entries, { 127, 0, 4353, 4382 } },
};
static FclShopTier sFclShopAccessoryJourneyTiers[1] = // 006aa3d0
{
    { { 0, 0, 0, 0 }, 0, 0, { -1, -1, 43, 44, 45, -1 }, { -1, -1, -1, -1 } },
};
static FclShopListEntry sFclShopAccessoryJourneyCatalogRow0Entries[7] = // 006aa3f0
{
    { ACCESSORY_POWER_BAND, 0, 0, 0, -1, 0 },
    { ACCESSORY_MAGIC_BAND, 0, 0, 0, -1, 0 },
    { ACCESSORY_GUARD_BAND, 0, 0, 0, -1, 0 },
    { ACCESSORY_SPEED_BAND, 0, 0, 0, -1, 0 },
    { ACCESSORY_LUCK_BAND, 0, 0, 0, -1, 0 },
    { ACCESSORY_LIFE_RING, 0, 0, 0, -1, 0 },
    { ACCESSORY_SPIRIT_RING, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopAccessoryJourneyCatalogRow1Entries[11] = // 006aa430
{
    { ACCESSORY_FIRE_BRACERS, 0, 0, 0, -1, 0 },
    { ACCESSORY_ICE_BRACERS, 0, 0, 0, -1, 0 },
    { ACCESSORY_THUNDER_BRACERS, 0, 0, 0, -1, 0 },
    { ACCESSORY_WIND_BRACERS, 0, 0, 0, -1, 0 },
    { ACCESSORY_ROSARY, 0, 0, 0, -1, 0 },
    { ACCESSORY_PRAYER_BEADS, 0, 0, 0, -1, 0 },
    { ACCESSORY_POWER_ENHANCER, 0, 0, 0, -1, 0 },
    { ACCESSORY_GUARD_ENHANCER, 0, 0, 0, -1, 0 },
    { ACCESSORY_SPEED_ENHANCER, 0, 0, 0, -1, 0 },
    { ACCESSORY_ENERGY_RING, 0, 0, 0, -1, 0 },
    { ACCESSORY_SPELL_RING, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopAccessoryJourneyCatalogRow2Entries[14] = // 006aa490
{
    { ACCESSORY_SLASH_WARD, 0, 0, 0, -1, 0 },
    { ACCESSORY_STRIKE_WARD, 0, 0, 0, -1, 0 },
    { ACCESSORY_PIERCE_WARD, 0, 0, 0, -1, 0 },
    { ACCESSORY_FLAME_CHARM, 0, 0, 0, -1, 0 },
    { ACCESSORY_ICE_CHARM, 0, 0, 0, -1, 0 },
    { ACCESSORY_WIND_CHARM, 0, 0, 0, -1, 0 },
    { ACCESSORY_THUNDER_CHARM, 0, 0, 0, -1, 0 },
    { ACCESSORY_MEGA_POWER_BAND, 0, 0, 0, -1, 0 },
    { ACCESSORY_MEGA_MAGIC_BAND, 0, 0, 0, -1, 0 },
    { ACCESSORY_MEGA_GUARD_BAND, 0, 0, 0, -1, 0 },
    { ACCESSORY_MEGA_SPEED_BAND, 0, 0, 0, -1, 0 },
    { ACCESSORY_MEGA_LUCK_BAND, 0, 0, 0, -1, 0 },
    { ACCESSORY_VITALITY_RING, 0, 0, 0, -1, 0 },
    { ACCESSORY_MAGIC_RING, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopAccessoryJourneyCatalogRow3Entries[10] = // 006aa500
{
    { ACCESSORY_AGNI_BRACERS, 0, 0, 0, -1, 0 },
    { ACCESSORY_VARUNA_BRACERS, 0, 0, 0, -1, 0 },
    { ACCESSORY_INDRA_BRACERS, 0, 0, 0, -1, 0 },
    { ACCESSORY_VAYU_BRACERS, 0, 0, 0, -1, 0 },
    { ACCESSORY_GIGA_POWER_BAND, 0, 0, 0, -1, 0 },
    { ACCESSORY_GIGA_MAGIC_BAND, 0, 0, 0, -1, 0 },
    { ACCESSORY_GIGA_GUARD_BAND, 0, 0, 0, -1, 0 },
    { ACCESSORY_GIGA_SPEED_BAND, 0, 0, 0, -1, 0 },
    { ACCESSORY_GIGA_LUCK_BAND, 0, 0, 0, -1, 0 },
    { ACCESSORY_PLATINUM_WATCH, 0, 0, 0, -1, 0 },
};
static FclShopCatalogRow sFclShopAccessoryJourneyCatalogRows[4] = // 006aa550
{
    { 1, 7, sFclShopAccessoryJourneyCatalogRow0Entries },
    { 9, 11, sFclShopAccessoryJourneyCatalogRow1Entries },
    { 17, 14, sFclShopAccessoryJourneyCatalogRow2Entries },
    { 26, 10, sFclShopAccessoryJourneyCatalogRow3Entries },
};
static FclShopLineRow sFclShopAccessoryJourneyLineARows[13] = // 006aa580
{
    { 0, 0xffff, { 255, 255 }, { 30, -1, -1, -1 }, { 127, 0, 0, 0 } },
    { 0, 0xffff, { 255, 255 }, { 30, -1, -1, -1 }, { 127, 0, 4353, 4382 } },
    { 0, 0xffff, { 255, 255 }, { 31, -1, -1, -1 }, { 127, 0, 4417, 4433 } },
    { 0, 0xffff, { 255, 255 }, { 32, -1, -1, -1 }, { 127, 0, 4434, 4487 } },
    { 0, 0xffff, { 255, 255 }, { 33, -1, -1, -1 }, { 127, 0, 4488, 4557 } },
    { 0, 0xffff, { 255, 255 }, { 34, -1, -1, -1 }, { 127, 0, 4558, 4617 } },
    { 0, 0xffff, { 255, 255 }, { 35, -1, -1, -1 }, { 127, 0, 4618, 4690 } },
    { 0, 0xffff, { 255, 255 }, { 36, -1, -1, -1 }, { 127, 0, 4691, 4748 } },
    { 0, 0xffff, { 255, 255 }, { 37, -1, -1, -1 }, { 127, 0, 4749, 4803 } },
    { 0, 0xffff, { 255, 255 }, { 38, -1, -1, -1 }, { 127, 0, 4804, 4877 } },
    { 0, 0xffff, { 255, 255 }, { 39, -1, -1, -1 }, { 127, 0, 4878, 4895 } },
    { 0, 0xffff, { 255, 255 }, { 40, -1, -1, -1 }, { 127, 0, 4161, 4163 } },
    { 0, 0xffff, { 255, 255 }, { 41, -1, -1, -1 }, { 127, 0, 4164, 4191 } },
};
static FclShopLineRow sFclShopAccessoryJourneyLineBRows[1] = // 006aa6c0
{
    { 0, 0xffff, { 255, 255 }, { 29, -1, -1, -1 }, { 127, 0, 0, 0 } },
};
static FclShopData sFclShopAccessoryJourneyData[1] = // 006aa6e0
{
    {
        0, 1,
        sFclShopAccessoryJourneyTiers,
        { 13, sFclShopAccessoryJourneyLineARows },
        { 1, sFclShopAccessoryJourneyLineBRows },
    },
};
static FclShopStockRow sFclShopDrugstoreJourneyRegularStockRows[1] = // 006aa700
{
    { { 0, 0 }, 200, 0, 1, sFclShopDrugstoreJourneyRegularStockRow0Entries, { 127, 0, 0, 0 } },
};
static FclShopStockRow sFclShopDrugstoreJourneyStock0Rows[1] = // 006aa720
{
    { { 0, 0 }, 100, 0, 0, 0, { 64, 0, 0, 0 } },
};
static FclShopListEntry sFclShopDrugstoreJourneyStock1Row0Entries[2] = // 006aa740
{
    { 0, 0, 0, 0, -1, 0 },
    { 0, 0, 0, 0, -1, 0 },
};
static FclShopStockRow sFclShopDrugstoreJourneyStock1Rows[1] = // 006aa750
{
    { { 0, 0 }, 100, 0, 2, sFclShopDrugstoreJourneyStock1Row0Entries, { 127, 0, 4353, 4382 } },
};
static FclShopTier sFclShopDrugstoreJourneyTiers[1] = // 006aa770
{
    { { 0, 0, 0, 0 }, 0, 0, { -1, -1, 42, 43, 44, -1 }, { -1, -1, -1, -1 } },
};
static FclShopListEntry sFclShopDrugstoreJourneyCatalogRow0Entries[5] = // 006aa790
{
    { ITEM_MEDICINE, 0, 0, 0, -1, 0 },
    { ITEM_MUSCLE_DRINK, 0, 0, 0, -1, 0 },
    { ITEM_PATRA_GEM, 0, 0, 0, -1, 0 },
    { ITEM_REVIVAL_BEAD, 0, 0, 0, -1, 0 },
    { ITEM_SUPER_CAT_FOOD, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopDrugstoreJourneyCatalogRow1Entries[3] = // 006aa7c0
{
    { ITEM_DIS_POISON, 0, 0, 0, -1, 0 },
    { ITEM_DIS_RAGE, 0, 0, 0, -1, 0 },
    { ITEM_DIS_CHARM, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopDrugstoreJourneyCatalogRow2Entries[2] = // 006aa7e0
{
    { ITEM_MEDICAL_POWDER, 0, 0, 0, -1, 0 },
    { ITEM_ME_PATRA_GEM, 0, 0, 0, -1, 0 },
};
static FclShopCatalogRow sFclShopDrugstoreJourneyCatalogRows[3] = // 006aa7f0
{
    { 1, 5, sFclShopDrugstoreJourneyCatalogRow0Entries },
    { 7, 3, sFclShopDrugstoreJourneyCatalogRow1Entries },
    { 12, 2, sFclShopDrugstoreJourneyCatalogRow2Entries },
};
static FclShopLineRow sFclShopDrugstoreJourneyLineARows[12] = // 006aa820
{
    { 0, 0xffff, { 255, 255 }, { 30, -1, -1, -1 }, { 127, 0, 0, 0 } },
    { 0, 0xffff, { 255, 255 }, { 30, -1, -1, -1 }, { 127, 0, 4353, 4382 } },
    { 0, 0xffff, { 255, 255 }, { 31, -1, -1, -1 }, { 127, 0, 4417, 4433 } },
    { 0, 0xffff, { 255, 255 }, { 32, -1, -1, -1 }, { 127, 0, 4434, 4487 } },
    { 0, 0xffff, { 255, 255 }, { 33, -1, -1, -1 }, { 127, 0, 4488, 4557 } },
    { 0, 0xffff, { 255, 255 }, { 34, -1, -1, -1 }, { 127, 0, 4558, 4617 } },
    { 0, 0xffff, { 255, 255 }, { 35, -1, -1, -1 }, { 127, 0, 4618, 4690 } },
    { 0, 0xffff, { 255, 255 }, { 36, -1, -1, -1 }, { 127, 0, 4691, 4748 } },
    { 0, 0xffff, { 255, 255 }, { 37, -1, -1, -1 }, { 127, 0, 4749, 4803 } },
    { 0, 0xffff, { 255, 255 }, { 38, -1, -1, -1 }, { 127, 0, 4804, 4877 } },
    { 0, 0xffff, { 255, 255 }, { 39, -1, -1, -1 }, { 127, 0, 4878, 4895 } },
    { 0, 0xffff, { 255, 255 }, { 40, -1, -1, -1 }, { 127, 0, 4161, 4191 } },
};
static FclShopLineRow sFclShopDrugstoreJourneyLineBRows[1] = // 006aa940
{
    { 0, 0xffff, { 255, 255 }, { 29, -1, -1, -1 }, { 127, 0, 0, 0 } },
};
static FclShopData sFclShopDrugstoreJourneyData[1] = // 006aa960
{
    {
        0, 1,
        sFclShopDrugstoreJourneyTiers,
        { 12, sFclShopDrugstoreJourneyLineARows },
        { 1, sFclShopDrugstoreJourneyLineBRows },
    },
};
static FclShopListEntry sFclShopCompanyJourneyRegularStockRow0Entries[3] = // 006aa980
{
    { ITEM_YAKISOBA_BREAD, 0, 0, 8, 2, 0 },
    { ITEM_FRIED_BREAD, 0, 0, 8, 2, 0 },
    { ITEM_BOOK_COVER, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopCompanyJourneyRegularStockRow1Entries[3] = // 006aa9a0
{
    { ITEM_YAKISOBA_BREAD, 0, 0, 8, 2, 0 },
    { ITEM_APPLE_STRUDEL, 0, 0, 8, 2, 0 },
    { ITEM_BOOK_COVER, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopCompanyJourneyRegularStockRow2Entries[3] = // 006aa9c0
{
    { ITEM_APPLE_STRUDEL, 0, 0, 8, 2, 0 },
    { ITEM_CUTLET_SANDWICH, 0, 0, 8, 1, 0 },
    { ITEM_BOOK_COVER, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopCompanyJourneyRegularStockRow3Entries[3] = // 006aa9e0
{
    { ITEM_CUTLET_SANDWICH, 0, 0, 8, 1, 0 },
    { ITEM_MELON_BREAD, 0, 0, 8, 2, 0 },
    { ITEM_BOOK_COVER, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopCompanyJourneyRegularStockRow4Entries[3] = // 006aaa00
{
    { ITEM_MELON_BREAD, 0, 0, 8, 2, 0 },
    { ITEM_CRAB_BREAD, 0, 0, 8, 2, 0 },
    { ITEM_BOOK_COVER, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopCompanyJourneyRegularStockRow5Entries[3] = // 006aaa20
{
    { ITEM_CRAB_BREAD, 0, 0, 8, 2, 0 },
    { ITEM_FRIED_BREAD, 0, 0, 8, 2, 0 },
    { ITEM_BOOK_COVER, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopCompanyJourneyRegularStockRow6Entries[7] = // 006aaa40
{
    { ITEM_YAKISOBA_BREAD, 0, 0, 8, 2, 0 },
    { ITEM_APPLE_STRUDEL, 0, 0, 8, 2, 0 },
    { ITEM_CUTLET_SANDWICH, 0, 0, 8, 1, 0 },
    { ITEM_MELON_BREAD, 0, 0, 8, 2, 0 },
    { ITEM_CRAB_BREAD, 0, 0, 8, 2, 0 },
    { ITEM_FRIED_BREAD, 0, 0, 8, 2, 0 },
    { ITEM_BOOK_COVER, 0, 0, 0, -1, 0 },
};
static FclShopStockRow sFclShopCompanyJourneyRegularStockRows[7] = // 006aaa80
{
    { { 0, 0 }, 100, 0, 3, sFclShopCompanyJourneyRegularStockRow0Entries, { 1, 0, 0, 0 } },
    { { 0, 0 }, 100, 0, 3, sFclShopCompanyJourneyRegularStockRow1Entries, { 2, 0, 0, 0 } },
    { { 0, 0 }, 100, 0, 3, sFclShopCompanyJourneyRegularStockRow2Entries, { 4, 0, 0, 0 } },
    { { 0, 0 }, 100, 0, 3, sFclShopCompanyJourneyRegularStockRow3Entries, { 8, 0, 0, 0 } },
    { { 0, 0 }, 100, 0, 3, sFclShopCompanyJourneyRegularStockRow4Entries, { 16, 0, 0, 0 } },
    { { 0, 0 }, 100, 0, 3, sFclShopCompanyJourneyRegularStockRow5Entries, { 32, 0, 0, 0 } },
    { { 0, 0 }, 100, 0, 7, sFclShopCompanyJourneyRegularStockRow6Entries, { 64, 0, 0, 0 } },
};
static FclShopListEntry sFclShopCompanyJourneyStock1Row0Entries[2] = // 006aab10
{
    { 0, 0, 0, 0, -1, 0 },
    { 0, 0, 0, 0, -1, 0 },
};
static FclShopStockRow sFclShopCompanyJourneyStock1Rows[1] = // 006aab20
{
    { { 0, 0 }, 100, 0, 2, sFclShopCompanyJourneyStock1Row0Entries, { 127, 0, 4353, 4382 } },
};
static FclShopTier sFclShopCompanyJourneyTiers[1] = // 006aab40
{
    { { 0, 0, 0, 0 }, 0, 0, { -1, -1, 43, 44, 45, -1 }, { -1, -1, -1, -1 } },
};
static FclShopLineRow sFclShopCompanyJourneyLineARows[13] = // 006aab60
{
    { 0, 0xffff, { 255, 255 }, { 30, -1, -1, -1 }, { 127, 0, 0, 0 } },
    { 0, 0xffff, { 255, 255 }, { 30, -1, -1, -1 }, { 127, 0, 4353, 4382 } },
    { 0, 0xffff, { 255, 255 }, { 31, -1, -1, -1 }, { 127, 0, 4417, 4447 } },
    { 0, 0xffff, { 255, 255 }, { 32, -1, -1, -1 }, { 127, 0, 4481, 4488 } },
    { 0, 0xffff, { 255, 255 }, { 33, -1, -1, -1 }, { 127, 0, 4489, 4510 } },
    { 0, 0xffff, { 255, 255 }, { 34, -1, -1, -1 }, { 127, 0, 4545, 4575 } },
    { 0, 0xffff, { 255, 255 }, { 35, -1, -1, -1 }, { 127, 0, 4609, 4690 } },
    { 0, 0xffff, { 255, 255 }, { 36, -1, -1, -1 }, { 127, 0, 4691, 4739 } },
    { 0, 0xffff, { 255, 255 }, { 37, -1, -1, -1 }, { 127, 0, 4740, 4746 } },
    { 0, 0xffff, { 255, 255 }, { 38, -1, -1, -1 }, { 127, 0, 4747, 4767 } },
    { 0, 0xffff, { 255, 255 }, { 39, -1, -1, -1 }, { 127, 0, 4801, 4830 } },
    { 0, 0xffff, { 255, 255 }, { 40, -1, -1, -1 }, { 127, 0, 4865, 4895 } },
    { 0, 0xffff, { 255, 255 }, { 41, -1, -1, -1 }, { 127, 0, 4161, 4319 } },
};
static FclShopLineRow sFclShopCompanyJourneyLineBRows[1] = // 006aaca0
{
    { 0, 0xffff, { 255, 255 }, { 29, -1, -1, -1 }, { 127, 0, 0, 0 } },
};
static FclShopData sFclShopCompanyJourneyData[1] = // 006aacc0
{
    {
        0, 1, sFclShopCompanyJourneyTiers, { 13, sFclShopCompanyJourneyLineARows },
        { 1, sFclShopCompanyJourneyLineBRows },
    },
};
static FclShopStockRow sFclShopAntiqueJourneyRegularStockRows[1] = // 006aace0
{
    { { 0, 0 }, 100, 0, 1, sFclShopAntiqueJourneyRegularStockRow0Entries, { 127, 0, 0, 0 } },
};
static FclShopListEntry sFclShopAntiqueJourneyStock1Row0Entries[2] = // 006aad00
{
    { 0, 0, 0, 0, -1, 0 },
    { 0, 0, 0, 0, -1, 0 },
};
static FclShopStockRow sFclShopAntiqueJourneyStock1Rows[1] = // 006aad10
{
    { { 0, 0 }, 100, 0, 2, sFclShopAntiqueJourneyStock1Row0Entries, { 127, 0, 4353, 4382 } },
};
static FclShopListEntry sFclShopAntiqueJourneyTier1Entries[2] = // 006aad30
{
    { 0, 0, 0, 0, -1, 0 },
    { 0, 0, 0, 0, -1, 0 },
};
static FclShopTier sFclShopAntiqueJourneyTiers[11] = // 006aad40
{
    { { 0, 0, 0, 0 }, 0, 0, { -1, -1, 44, 45, 46, -1 }, { -1, -1, -1, -1 } },
    { { 0, 0, 0, 0 }, 2, sFclShopAntiqueJourneyTier1Entries, { 30, 33, 44, 45, 46, -1 }, { -1, -1, -1, -1 } },
    { { 0, 0, 0, 0 }, 2, sFclShopAntiqueJourneyTier1Entries, { 30, 33, 44, 45, 46, -1 }, { -1, 47, 48, -1 } },
    { { 0, 0, 0, 0 }, 2, sFclShopAntiqueJourneyTier1Entries, { 30, 33, 44, 45, 46, -1 }, { -1, 49, 50, -1 } },
    { { 0, 0, 0, 0 }, 2, sFclShopAntiqueJourneyTier1Entries, { 30, 34, 44, 45, 46, -1 }, { -1, 51, 52, -1 } },
    { { 0, 0, 0, 0 }, 2, sFclShopAntiqueJourneyTier1Entries, { 30, 34, 44, 45, 46, -1 }, { -1, 53, 54, -1 } },
    { { 0, 0, 0, 0 }, 2, sFclShopAntiqueJourneyTier1Entries, { 30, 34, 44, 45, 46, -1 }, { -1, 55, 56, -1 } },
    { { 0, 0, 0, 0 }, 2, sFclShopAntiqueJourneyTier1Entries, { 30, 35, 44, 45, 46, -1 }, { -1, 57, 58, -1 } },
    { { 0, 0, 0, 0 }, 2, sFclShopAntiqueJourneyTier1Entries, { 30, 35, 44, 45, 46, -1 }, { -1, 59, 60, -1 } },
    { { 0, 0, 0, 0 }, 2, sFclShopAntiqueJourneyTier1Entries, { 30, 35, 44, 45, 46, -1 }, { -1, 61, 62, -1 } },
    { { 0, 0, 0, 0 }, 2, sFclShopAntiqueJourneyTier1Entries, { 30, 36, 44, 45, 46, -1 }, { -1, 63, 64, -1 } },
};
static FclShopListEntry sFclShopAntiqueJourneyCatalogRow0Entries[2] = // 006aaea0
{
    { WEAPON_ALBIREO, 0, 0, 0, -1, 0 },
    { ITEM_MEDICINE, 0, 0, 0, -1, 0 },
};
static FclShopCatalogRow sFclShopAntiqueJourneyCatalogRows[8] = // 006aaeb0
{
    { 1, 2, sFclShopAntiqueJourneyCatalogRow0Entries },
    { 32, 1, sFclShopAntiqueJourneyCatalogRow1Entries },
    { 39, 1, sFclShopAntiqueJourneyCatalogRow2Entries },
    { 47, 1, sFclShopAntiqueJourneyCatalogRow3Entries },
    { 55, 1, sFclShopAntiqueJourneyCatalogRow4Entries },
    { 60, 1, sFclShopAntiqueJourneyCatalogRow5Entries },
    { 65, 1, sFclShopAntiqueJourneyCatalogRow6Entries },
    { 70, 1, sFclShopAntiqueJourneyCatalogRow7Entries },
};
static FclShopLineRow sFclShopAntiqueJourneyLineARows[11] = // 006aaf10
{
    { 0, 0xffff, { 255, 255 }, { 33, -1, -1, -1 }, { 127, 0, 0, 0 } },
    { 0, 0xffff, { 255, 255 }, { 41, -1, -1, -1 }, { 127, 0, 4353, 4510 } },
    { 0, 0xffff, { 255, 255 }, { 33, -1, -1, -1 }, { 127, 0, 4545, 4564 } },
    { 0, 0xffff, { 255, 255 }, { 34, -1, -1, -1 }, { 127, 0, 4565, 4618 } },
    { 0, 0xffff, { 255, 255 }, { 42, -1, -1, -1 }, { 127, 0, 4619, 4639 } },
    { 0, 0xffff, { 255, 255 }, { 35, -1, -1, -1 }, { 127, 0, 4673, 4692 } },
    { 0, 0xffff, { 255, 255 }, { 36, -1, -1, -1 }, { 127, 0, 4693, 4740 } },
    { 0, 0xffff, { 255, 255 }, { 37, -1, -1, -1 }, { 127, 0, 4741, 4804 } },
    { 0, 0xffff, { 255, 255 }, { 38, -1, -1, -1 }, { 127, 0, 4805, 4830 } },
    { 0, 0xffff, { 255, 255 }, { 39, -1, -1, -1 }, { 127, 0, 4865, 4895 } },
    { 0, 0xffff, { 255, 255 }, { 40, -1, -1, -1 }, { 127, 0, 4161, 4319 } },
};
static FclShopLineRow sFclShopAntiqueJourneyLineBRows[4] = // 006ab020
{
    { 2, 0x173, { 0, 0 }, { 29, -1, -1, -1 }, { 127, 0, 0, 0 } },
    { 2, 0x174, { 0, 0 }, { 31, -1, -1, -1 }, { 127, 0, 4161, 4319 } },
    { 0, 0xffff, { 255, 255 }, { 32, -1, -1, -1 }, { 127, 0, 4161, 4319 } },
    { 0, 0xffff, { 255, 255 }, { 30, -1, -1, -1 }, { 127, 0, 0, 0 } },
};
static FclShopData sFclShopAntiqueJourneyData[1] = // 006ab080
{
    {
        0, 11, sFclShopAntiqueJourneyTiers, { 11, sFclShopAntiqueJourneyLineARows },
        { 4, sFclShopAntiqueJourneyLineBRows },
    },
};
static FclShopStockRow sFclShopWeaponAnswerRegularStockRows[1] = // 006ab0a0
{
    { { 0, 0 }, 100, 0, 1, sFclShopWeaponAnswerRegularStockRow0Entries, { 127, 0, 0, 0 } },
};
static FclShopStockRow sFclShopWeaponAnswerStock0Rows[1] = // 006ab0c0
{
    { { 0, 0 }, 100, 0, 0, 0, { 2, 0, 0, 0 } },
};
static FclShopStockRow sFclShopWeaponAnswerStock1Rows[1] = // 006ab0e0
{
    { { 0, 0 }, 100, 0, 1, sFclShopWeaponAnswerStock1Row0Entries, { 127, 0, 4353, 4382 } },
};
static FclShopTier sFclShopWeaponAnswerTiers[11] = // 006ab100
{
    { { 0, 0, 0, 0 }, 0, 0, { -1, -1, 62, 63, 64, -1 }, { -1, -1, -1, -1 } },
    { { 0, 0, 0, 0 }, 0, 0, { 30, 34, 62, 63, 64, -1 }, { -1, -1, -1, -1 } },
    { { 0, 0, 0, 0 }, 0, 0, { 30, 34, 62, 63, 64, -1 }, { -1, 65, 66, -1 } },
    { { 0, 0, 0, 0 }, 0, 0, { 29, 34, 62, 63, 64, -1 }, { -1, 67, 68, -1 } },
    { { 0, 0, 0, 0 }, 0, 0, { 29, 34, 62, 63, 64, -1 }, { -1, 69, 70, -1 } },
    { { 0, 0, 0, 0 }, 0, 0, { 29, 34, 62, 63, 64, -1 }, { -1, 69, 70, -1 } },
    { { 0, 0, 0, 0 }, 0, 0, { 29, 34, 62, 63, 64, -1 }, { -1, 69, 70, -1 } },
    { { 0, 0, 0, 0 }, 0, 0, { 29, 34, 62, 63, 64, -1 }, { -1, 69, 70, -1 } },
    { { 0, 0, 0, 0 }, 0, 0, { 29, 34, 62, 63, 64, -1 }, { -1, 69, 70, -1 } },
    { { 0, 0, 0, 0 }, 0, 0, { 29, 34, 62, 63, 64, -1 }, { -1, 69, 70, -1 } },
    { { 0, 0, 0, 0 }, 0, 0, { 29, 34, 62, 63, 64, -1 }, { -1, 69, 70, -1 } },
};
static FclShopListEntry sFclShopWeaponAnswerCatalogRow0Entries[33] = // 006ab260
{
    { WEAPON_TWO_HANDED_SWORD, 0, 0, 0, -1, 0 },
    { WEAPON_BEAST_FANGS, 0, 0, 0, -1, 0 },
    { WEAPON_CRESCENT_ROD, 0, 0, 0, -1, 0 },
    { WEAPON_FRIULI_SPEAR, 0, 0, 0, -1, 0 },
    { WEAPON_UTA, 0, 0, 0, -1, 0 },
    { WEAPON_ALBIREO, 0, 0, 0, -1, 0 },
    { WEAPON_KUNAI_OF_CARNAGE, 0, 0, 0, -1, 0 },
    { WEAPON_DARK_SLAYER, 0, 0, 0, -1, 0 },
    { WEAPON_TIZONA, 0, 0, 0, -1, 0 },
    { WEAPON_KAISER_KNUCKLES, 0, 0, 0, -1, 0 },
    { WEAPON_HEAVY_AXE, 0, 0, 0, -1, 0 },
    { WEAPON_CROSS_SPEAR, 0, 0, 0, -1, 0 },
    { WEAPON_KAMATHA, 0, 0, 0, -1, 0 },
    { WEAPON_GRENADE_LAUNCHER, 0, 0, 0, -1, 0 },
    { WEAPON_SYLPH_BLADE, 0, 0, 0, -1, 0 },
    { ARMOR_AMIGO_PONCHO, 0, 0, 0, -1, 0 },
    { ARMOR_BULLETPROOF_VEST, 0, 0, 0, -1, 0 },
    { ARMOR_ARAMID_FULL_SHELL, 0, 0, 0, -1, 0 },
    { ARMOR_BISQUE_TORSO, 0, 0, 0, -1, 0 },
    { ARMOR_ROCK_DOG_SUIT, 0, 0, 0, -1, 0 },
    { ARMOR_TETRA_JAMMER, 0, 0, 0, -1, 0 },
    { ARMOR_ROBE_OF_SALVATION, 0, 0, 0, -1, 0 },
    { ARMOR_ARAMID_PLATE, 0, 0, 0, -1, 0 },
    { ARMOR_BULLETPROOF_TORSO, 0, 0, 0, -1, 0 },
    { ARMOR_DOG_SUIT, 0, 0, 0, -1, 0 },
    { BOOTS_CRIMSON_GREAVES, 0, 0, 0, -1, 0 },
    { BOOTS_MAGIC_SANDALS, 0, 0, 0, -1, 0 },
    { BOOTS_FULLERENE_LEGS, 0, 0, 0, -1, 0 },
    { BOOTS_BISQUE_PIED, 0, 0, 0, -1, 0 },
    { BOOTS_CYBER_SHOES, 0, 0, 0, -1, 0 },
    { BOOTS_SILENT_SANDALS, 0, 0, 0, -1, 0 },
    { BOOTS_CERAMIC_LEGS, 0, 0, 0, -1, 0 },
    { BOOTS_ALUMINA_PIED, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopWeaponAnswerCatalogRow1Entries[17] = // 006ab370
{
    { WEAPON_TSUBAKI_MARU, 0, 0, 0, -1, 0 },
    { WEAPON_SKREP, 0, 0, 0, -1, 0 },
    { WEAPON_FISTS_OF_FURY, 0, 0, 0, -1, 0 },
    { WEAPON_OGRE_HAMMER, 0, 0, 0, -1, 0 },
    { WEAPON_SEXY_LANCE, 0, 0, 0, -1, 0 },
    { WEAPON_HIGO_YUMI, 0, 0, 0, -1, 0 },
    { WEAPON_ORGONE_RIFLE, 0, 0, 0, -1, 0 },
    { WEAPON_BLITZ_KUNAI, 0, 0, 0, -1, 0 },
    { ARMOR_MANTLE_OF_WIND, 0, 0, 0, -1, 0 },
    { ARMOR_ROBE_OF_WARDING, 0, 0, 0, -1, 0 },
    { ARMOR_LEATHER_DOG_SUIT, 0, 0, 0, -1, 0 },
    { ARMOR_ARAMID_COMPOUND, 0, 0, 0, -1, 0 },
    { ARMOR_CHEVALIER_TORSO, 0, 0, 0, -1, 0 },
    { BOOTS_NEEDLE_SHOES, 0, 0, 0, -1, 0 },
    { BOOTS_JET_BOOTS, 0, 0, 0, -1, 0 },
    { BOOTS_COBALT_LEGS, 0, 0, 0, -1, 0 },
    { BOOTS_TITANIUM_PIED, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopWeaponAnswerCatalogRow2Entries[16] = // 006ab400
{
    { WEAPON_CLAYMORE, 0, 0, 0, -1, 0 },
    { WEAPON_SIN_BLADE, 0, 0, 0, -1, 0 },
    { WEAPON_WICKED_CESTUS, 0, 0, 0, -1, 0 },
    { WEAPON_MEGATON_ROD, 0, 0, 0, -1, 0 },
    { WEAPON_LANCE_OF_DEATH, 0, 0, 0, -1, 0 },
    { WEAPON_COMPOSITE_BOW, 0, 0, 0, -1, 0 },
    { WEAPON_SILVER_MOON, 0, 0, 0, -1, 0 },
    { WEAPON_MEDUSA, 0, 0, 0, -1, 0 },
    { ARMOR_GIGANTIC_ARMOR, 0, 0, 0, -1, 0 },
    { ARMOR_LIGHT_DOG_SUIT, 0, 0, 0, -1, 0 },
    { ARMOR_ERGO_SCALE, 0, 0, 0, -1, 0 },
    { ARMOR_ZIRCON_TORSO, 0, 0, 0, -1, 0 },
    { BOOTS_GREAVES_OF_DAWN, 0, 0, 0, -1, 0 },
    { BOOTS_ASSASSINS_SHOES, 0, 0, 0, -1, 0 },
    { BOOTS_TITANIUM_LEGS, 0, 0, 0, -1, 0 },
    { BOOTS_ZIRCON_PIED, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopWeaponAnswerCatalogRow3Entries[15] = // 006ab480
{
    { WEAPON_DEATHBRINGER, 0, 0, 0, -1, 0 },
    { WEAPON_MAIN_GAUCHE, 0, 0, 0, -1, 0 },
    { WEAPON_TITANIC_KNUCKLES, 0, 0, 0, -1, 0 },
    { WEAPON_GUILLOTINE_AXE, 0, 0, 0, -1, 0 },
    { WEAPON_RANSEUR, 0, 0, 0, -1, 0 },
    { WEAPON_GREAT_BOW, 0, 0, 0, -1, 0 },
    { WEAPON_SWORD_BREAKER, 0, 0, 0, -1, 0 },
    { WEAPON_RAILGUN, 0, 0, 0, -1, 0 },
    { ARMOR_KAISER_ARMOR, 0, 0, 0, -1, 0 },
    { ARMOR_TITANIUM_DOG_SUIT, 0, 0, 0, -1, 0 },
    { ARMOR_ERGO_ARMOR, 0, 0, 0, -1, 0 },
    { ARMOR_JACQUEDROSE, 0, 0, 0, -1, 0 },
    { BOOTS_KILLER_CLEATS, 0, 0, 0, -1, 0 },
    { BOOTS_CERMET_LEGS, 0, 0, 0, -1, 0 },
    { BOOTS_BASKINS, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopWeaponAnswerCatalogRow4Entries[16] = // 006ab500
{
    { WEAPON_ZWEIHANDER, 0, 0, 0, -1, 0 },
    { WEAPON_ASCALON, 0, 0, 0, -1, 0 },
    { WEAPON_CRUSHER_FIST, 0, 0, 0, -1, 0 },
    { WEAPON_COLOSSUS, 0, 0, 0, -1, 0 },
    { WEAPON_OUKA_JUMONJI, 0, 0, 0, -1, 0 },
    { WEAPON_HEROS_BOW, 0, 0, 0, -1, 0 },
    { WEAPON_PESH_KABZ, 0, 0, 0, -1, 0 },
    { WEAPON_KISS_OF_ATHENA, 0, 0, 0, -1, 0 },
    { ARMOR_CARBON_JACKET, 0, 0, 0, -1, 0 },
    { ARMOR_CROSS_DOG_SUIT, 0, 0, 0, -1, 0 },
    { ARMOR_FIFTH_NUMBER, 0, 0, 0, -1, 0 },
    { ARMOR_VERMELIES, 0, 0, 0, -1, 0 },
    { BOOTS_MIRAGE_SANDALS, 0, 0, 0, -1, 0 },
    { BOOTS_SHOES_OF_BANE, 0, 0, 0, -1, 0 },
    { BOOTS_ERGO_LEGS, 0, 0, 0, -1, 0 },
    { BOOTS_LEPRECHAUN_TOE, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopWeaponAnswerCatalogRow5Entries[15] = // 006ab580
{
    { WEAPON_TOBI_BOTARU, 0, 0, 0, -1, 0 },
    { WEAPON_DAMASCUS_RAPIER, 0, 0, 0, -1, 0 },
    { WEAPON_SUPREME_GLOVES, 0, 0, 0, -1, 0 },
    { WEAPON_GAEAS_GRACE, 0, 0, 0, -1, 0 },
    { WEAPON_VOULGE, 0, 0, 0, -1, 0 },
    { WEAPON_LIGHTNING_BOW, 0, 0, 0, -1, 0 },
    { WEAPON_SHADOWREND, 0, 0, 0, -1, 0 },
    { WEAPON_MAXIMA_SNIPER, 0, 0, 0, -1, 0 },
    { ARMOR_FINAL_ARMOR, 0, 0, 0, -1, 0 },
    { ARMOR_POWERED_DOG_SUIT, 0, 0, 0, -1, 0 },
    { ARMOR_PAPILLON_METHOD, 0, 0, 0, -1, 0 },
    { ARMOR_OCEANUS_SCALE, 0, 0, 0, -1, 0 },
    { BOOTS_IDATENS_SANDALS, 0, 0, 0, -1, 0 },
    { BOOTS_KUGELBEIN, 0, 0, 0, -1, 0 },
    { BOOTS_BLOOD_ARIES, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopWeaponAnswerCatalogRow6Entries[12] = // 006ab600
{
    { WEAPON_GALAHADS_SWORD, 0, 0, 0, -1, 0 },
    { WEAPON_GIMLET, 0, 0, 0, -1, 0 },
    { WEAPON_WINGS_OF_VANTH, 0, 0, 0, -1, 0 },
    { WEAPON_CELTIS, 0, 0, 0, -1, 0 },
    { WEAPON_YANYUE_DAO, 0, 0, 0, -1, 0 },
    { WEAPON_YOICHIS_BOW, 0, 0, 0, -1, 0 },
    { WEAPON_PANDEMONIUM, 0, 0, 0, -1, 0 },
    { WEAPON_ATHAME, 0, 0, 0, -1, 0 },
    { ARMOR_SILVER_PLATE, 0, 0, 0, -1, 0 },
    { ARMOR_DARK_DOG_SUIT, 0, 0, 0, -1, 0 },
    { ARMOR_SOUL_OF_ATHENA, 0, 0, 0, -1, 0 },
    { ARMOR_JORURI_TENGU, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopWeaponAnswerCatalogRow7Entries[3] = // 006ab660
{
    { BOOTS_HANZOS_SANDALS, 0, 0, 0, -1, 0 },
    { BOOTS_SWAN_LEGS, 0, 0, 0, -1, 0 },
    { BOOTS_ELLAS_SLIPPERS, 0, 0, 0, -1, 0 },
};
static FclShopCatalogRow sFclShopWeaponAnswerCatalogRows[8] = // 006ab680
{
    { 1, 33, sFclShopWeaponAnswerCatalogRow0Entries },
    { 37, 17, sFclShopWeaponAnswerCatalogRow1Entries },
    { 44, 16, sFclShopWeaponAnswerCatalogRow2Entries },
    { 51, 15, sFclShopWeaponAnswerCatalogRow3Entries },
    { 58, 16, sFclShopWeaponAnswerCatalogRow4Entries },
    { 65, 15, sFclShopWeaponAnswerCatalogRow5Entries },
    { 72, 12, sFclShopWeaponAnswerCatalogRow6Entries },
    { 72, 3, sFclShopWeaponAnswerCatalogRow7Entries },
};
static FclShopLineRow sFclShopWeaponAnswerLineARows[14] = // 006ab6e0
{
    { 0, 0xffff, { 255, 255 }, { 32, -1, -1, -1 }, { 127, 0, 0, 0 } },
    { 0, 0x2e1, { 0, 0 }, { 48, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2e2, { 0, 0 }, { 49, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2e3, { 0, 0 }, { 50, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2e4, { 0, 0 }, { 51, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2e5, { 0, 0 }, { 52, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2e6, { 0, 0 }, { 53, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2e7, { 0, 0 }, { 54, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2e8, { 0, 0 }, { 55, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2e9, { 0, 0 }, { 56, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2ea, { 0, 0 }, { 57, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2eb, { 0, 0 }, { 58, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2ec, { 0, 0 }, { 59, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2ed, { 0, 0 }, { 60, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
};
static FclShopLineRow sFclShopWeaponAnswerLineBRows[1] = // 006ab830
{
    { 0, 0xffff, { 255, 255 }, { 29, -1, -1, -1 }, { 127, 0, 0, 0 } },
};
static FclShopData sFclShopWeaponAnswerData[1] = // 006ab850
{
    {
        0, 11, sFclShopWeaponAnswerTiers, { 14, sFclShopWeaponAnswerLineARows },
        { 1, sFclShopWeaponAnswerLineBRows },
    },
};
static FclShopStockRow sFclShopAccessoryAnswerRegularStockRows[1] = // 006ab870
{
    { { 0, 0 }, 100, 0, 1, sFclShopAccessoryAnswerRegularStockRow0Entries, { 127, 0, 0, 0 } },
};
static FclShopStockRow sFclShopAccessoryAnswerStock0Rows[1] = // 006ab890
{
    { { 0, 0 }, 100, 0, 0, 0, { 1, 0, 0, 0 } },
};
static FclShopStockRow sFclShopAccessoryAnswerStock1Rows[1] = // 006ab8b0
{
    { { 0, 0 }, 100, 0, 1, sFclShopAccessoryAnswerStock1Row0Entries, { 127, 0, 4353, 4382 } },
};
static FclShopTier sFclShopAccessoryAnswerTiers[1] = // 006ab8d0
{
    { { 0, 0, 0, 0 }, 0, 0, { -1, -1, 56, 57, 58, -1 }, { -1, -1, -1, -1 } },
};
static FclShopListEntry sFclShopAccessoryAnswerCatalogRow0Entries[5] = // 006ab8f0
{
    { ACCESSORY_POWER_BAND, 0, 0, 0, -1, 0 },
    { ACCESSORY_MAGIC_BAND, 0, 0, 0, -1, 0 },
    { ACCESSORY_GUARD_BAND, 0, 0, 0, -1, 0 },
    { ACCESSORY_SPEED_BAND, 0, 0, 0, -1, 0 },
    { ACCESSORY_LUCK_BAND, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopAccessoryAnswerCatalogRow1Entries[4] = // 006ab920
{
    { ACCESSORY_FIRE_BRACERS, 0, 0, 0, -1, 0 },
    { ACCESSORY_ICE_BRACERS, 0, 0, 0, -1, 0 },
    { ACCESSORY_THUNDER_BRACERS, 0, 0, 0, -1, 0 },
    { ACCESSORY_WIND_BRACERS, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopAccessoryAnswerCatalogRow2Entries[5] = // 006ab940
{
    { ACCESSORY_MEGA_POWER_BAND, 0, 0, 0, -1, 0 },
    { ACCESSORY_MEGA_MAGIC_BAND, 0, 0, 0, -1, 0 },
    { ACCESSORY_MEGA_GUARD_BAND, 0, 0, 0, -1, 0 },
    { ACCESSORY_MEGA_SPEED_BAND, 0, 0, 0, -1, 0 },
    { ACCESSORY_MEGA_LUCK_BAND, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopAccessoryAnswerCatalogRow3Entries[9] = // 006ab970
{
    { ACCESSORY_AGNI_BRACERS, 0, 0, 0, -1, 0 },
    { ACCESSORY_VARUNA_BRACERS, 0, 0, 0, -1, 0 },
    { ACCESSORY_INDRA_BRACERS, 0, 0, 0, -1, 0 },
    { ACCESSORY_VAYU_BRACERS, 0, 0, 0, -1, 0 },
    { ACCESSORY_GIGA_POWER_BAND, 0, 0, 0, -1, 0 },
    { ACCESSORY_GIGA_MAGIC_BAND, 0, 0, 0, -1, 0 },
    { ACCESSORY_GIGA_GUARD_BAND, 0, 0, 0, -1, 0 },
    { ACCESSORY_GIGA_SPEED_BAND, 0, 0, 0, -1, 0 },
    { ACCESSORY_GIGA_LUCK_BAND, 0, 0, 0, -1, 0 },
};
static FclShopCatalogRow sFclShopAccessoryAnswerCatalogRows[4] = // 006ab9c0
{
    { 1, 5, sFclShopAccessoryAnswerCatalogRow0Entries },
    { 9, 4, sFclShopAccessoryAnswerCatalogRow1Entries },
    { 17, 5, sFclShopAccessoryAnswerCatalogRow2Entries },
    { 26, 9, sFclShopAccessoryAnswerCatalogRow3Entries },
};
static FclShopLineRow sFclShopAccessoryAnswerLineARows[14] = // 006ab9f0
{
    { 0, 0xffff, { 255, 255 }, { 30, -1, -1, -1 }, { 127, 0, 0, 0 } },
    { 0, 0x2e1, { 0, 0 }, { 42, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2e2, { 0, 0 }, { 43, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2e3, { 0, 0 }, { 44, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2e4, { 0, 0 }, { 45, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2e5, { 0, 0 }, { 46, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2e6, { 0, 0 }, { 47, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2e7, { 0, 0 }, { 48, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2e8, { 0, 0 }, { 49, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2e9, { 0, 0 }, { 50, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2ea, { 0, 0 }, { 51, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2eb, { 0, 0 }, { 52, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2ec, { 0, 0 }, { 53, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2ed, { 0, 0 }, { 54, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
};
static FclShopLineRow sFclShopAccessoryAnswerLineBRows[1] = // 006abb40
{
    { 0, 0xffff, { 255, 255 }, { 29, -1, -1, -1 }, { 127, 0, 0, 0 } },
};
static FclShopData sFclShopAccessoryAnswerData[1] = // 006abb60
{
    {
        0, 1, sFclShopAccessoryAnswerTiers, { 14, sFclShopAccessoryAnswerLineARows },
        { 1, sFclShopAccessoryAnswerLineBRows },
    },
};
static FclShopStockRow sFclShopDrugstoreAnswerRegularStockRows[1] = // 006abb80
{
    { { 0, 0 }, 200, 0, 1, sFclShopDrugstoreAnswerRegularStockRow0Entries, { 127, 0, 0, 0 } },
};
static FclShopStockRow sFclShopDrugstoreAnswerStock0Rows[1] = // 006abba0
{
    { { 0, 0 }, 100, 0, 0, 0, { 64, 0, 0, 0 } },
};
static FclShopListEntry sFclShopDrugstoreAnswerStock1Row0Entries[2] = // 006abbc0
{
    { 0, 0, 0, 0, -1, 0 },
    { 0, 0, 0, 0, -1, 0 },
};
static FclShopStockRow sFclShopDrugstoreAnswerStock1Rows[1] = // 006abbd0
{
    { { 0, 0 }, 100, 0, 2, sFclShopDrugstoreAnswerStock1Row0Entries, { 127, 0, 4353, 4382 } },
};
static FclShopTier sFclShopDrugstoreAnswerTiers[1] = // 006abbf0
{
    { { 0, 0, 0, 0 }, 0, 0, { -1, -1, 42, 43, 44, -1 }, { -1, -1, -1, -1 } },
};
static FclShopListEntry sFclShopDrugstoreAnswerCatalogRow0Entries[4] = // 006abc10
{
    { ITEM_MEDICINE, 0, 0, 0, -1, 0 },
    { ITEM_MUSCLE_DRINK, 0, 0, 0, -1, 0 },
    { ITEM_PATRA_GEM, 0, 0, 0, -1, 0 },
    { ITEM_REVIVAL_BEAD, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopDrugstoreAnswerCatalogRow1Entries[3] = // 006abc30
{
    { ITEM_DIS_POISON, 0, 0, 0, -1, 0 },
    { ITEM_DIS_RAGE, 0, 0, 0, -1, 0 },
    { ITEM_DIS_CHARM, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopDrugstoreAnswerCatalogRow2Entries[2] = // 006abc50
{
    { ITEM_MEDICAL_POWDER, 0, 0, 0, -1, 0 },
    { ITEM_ME_PATRA_GEM, 0, 0, 0, -1, 0 },
};
static FclShopCatalogRow sFclShopDrugstoreAnswerCatalogRows[3] = // 006abc60
{
    { 1, 4, sFclShopDrugstoreAnswerCatalogRow0Entries },
    { 1, 3, sFclShopDrugstoreAnswerCatalogRow1Entries },
    { 1, 2, sFclShopDrugstoreAnswerCatalogRow2Entries },
};
static FclShopLineRow sFclShopDrugstoreAnswerLineARows[14] = // 006abc90
{
    { 0, 0xffff, { 255, 255 }, { 30, -1, -1, -1 }, { 127, 0, 0, 0 } },
    { 0, 0x2e1, { 0, 0 }, { 63, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2e2, { 0, 0 }, { 64, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2e3, { 0, 0 }, { 65, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2e4, { 0, 0 }, { 66, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2e5, { 0, 0 }, { 67, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2e6, { 0, 0 }, { 68, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2e7, { 0, 0 }, { 69, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2e8, { 0, 0 }, { 70, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2e9, { 0, 0 }, { 71, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2ea, { 0, 0 }, { 72, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2eb, { 0, 0 }, { 73, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2ec, { 0, 0 }, { 74, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2ed, { 0, 0 }, { 75, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
};
static FclShopLineRow sFclShopDrugstoreAnswerLineBRows[1] = // 006abde0
{
    { 0, 0xffff, { 255, 255 }, { 29, -1, -1, -1 }, { 127, 0, 0, 0 } },
};
static FclShopData sFclShopDrugstoreAnswerData[1] = // 006abe00
{
    {
        0, 1, sFclShopDrugstoreAnswerTiers, { 14, sFclShopDrugstoreAnswerLineARows },
        { 1, sFclShopDrugstoreAnswerLineBRows },
    },
};
static FclShopListEntry sFclShopCompanyAnswerRegularStockRow0Entries[3] = // 006abe20
{
    { ITEM_YAKISOBA_BREAD, 0, 0, 8, 2, 0 },
    { ITEM_FRIED_BREAD, 0, 0, 8, 2, 0 },
    { ITEM_BOOK_COVER, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopCompanyAnswerRegularStockRow1Entries[3] = // 006abe40
{
    { ITEM_YAKISOBA_BREAD, 0, 0, 8, 2, 0 },
    { ITEM_APPLE_STRUDEL, 0, 0, 8, 2, 0 },
    { ITEM_BOOK_COVER, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopCompanyAnswerRegularStockRow2Entries[3] = // 006abe60
{
    { ITEM_APPLE_STRUDEL, 0, 0, 8, 2, 0 },
    { ITEM_CUTLET_SANDWICH, 0, 0, 8, 1, 0 },
    { ITEM_BOOK_COVER, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopCompanyAnswerRegularStockRow3Entries[3] = // 006abe80
{
    { ITEM_CUTLET_SANDWICH, 0, 0, 8, 1, 0 },
    { ITEM_MELON_BREAD, 0, 0, 8, 2, 0 },
    { ITEM_BOOK_COVER, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopCompanyAnswerRegularStockRow4Entries[3] = // 006abea0
{
    { ITEM_MELON_BREAD, 0, 0, 8, 2, 0 },
    { ITEM_CRAB_BREAD, 0, 0, 8, 2, 0 },
    { ITEM_BOOK_COVER, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopCompanyAnswerRegularStockRow5Entries[3] = // 006abec0
{
    { ITEM_CRAB_BREAD, 0, 0, 8, 2, 0 },
    { ITEM_FRIED_BREAD, 0, 0, 8, 2, 0 },
    { ITEM_BOOK_COVER, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopCompanyAnswerRegularStockRow6Entries[7] = // 006abee0
{
    { ITEM_YAKISOBA_BREAD, 0, 0, 8, 2, 0 },
    { ITEM_APPLE_STRUDEL, 0, 0, 8, 2, 0 },
    { ITEM_CUTLET_SANDWICH, 0, 0, 8, 1, 0 },
    { ITEM_MELON_BREAD, 0, 0, 8, 2, 0 },
    { ITEM_CRAB_BREAD, 0, 0, 8, 2, 0 },
    { ITEM_FRIED_BREAD, 0, 0, 8, 2, 0 },
    { ITEM_BOOK_COVER, 0, 0, 0, -1, 0 },
};
static FclShopStockRow sFclShopCompanyAnswerRegularStockRows[7] = // 006abf20
{
    { { 0, 0 }, 100, 0, 3, sFclShopCompanyAnswerRegularStockRow0Entries, { 1, 0, 0, 0 } },
    { { 0, 0 }, 100, 0, 3, sFclShopCompanyAnswerRegularStockRow1Entries, { 2, 0, 0, 0 } },
    { { 0, 0 }, 100, 0, 3, sFclShopCompanyAnswerRegularStockRow2Entries, { 4, 0, 0, 0 } },
    { { 0, 0 }, 100, 0, 3, sFclShopCompanyAnswerRegularStockRow3Entries, { 8, 0, 0, 0 } },
    { { 0, 0 }, 100, 0, 3, sFclShopCompanyAnswerRegularStockRow4Entries, { 16, 0, 0, 0 } },
    { { 0, 0 }, 100, 0, 3, sFclShopCompanyAnswerRegularStockRow5Entries, { 32, 0, 0, 0 } },
    { { 0, 0 }, 100, 0, 7, sFclShopCompanyAnswerRegularStockRow6Entries, { 64, 0, 0, 0 } },
};
static FclShopListEntry sFclShopCompanyAnswerStock1Row0Entries[2] = // 006abfb0
{
    { 0, 0, 0, 0, -1, 0 },
    { 0, 0, 0, 0, -1, 0 },
};
static FclShopStockRow sFclShopCompanyAnswerStock1Rows[1] = // 006abfc0
{
    { { 0, 0 }, 100, 0, 2, sFclShopCompanyAnswerStock1Row0Entries, { 127, 0, 4353, 4382 } },
};
static FclShopTier sFclShopCompanyAnswerTiers[1] = // 006abfe0
{
    { { 0, 0, 0, 0 }, 0, 0, { -1, -1, 43, 44, 45, -1 }, { -1, -1, -1, -1 } },
};
static FclShopLineRow sFclShopCompanyAnswerLineARows[13] = // 006ac000
{
    { 0, 0xffff, { 255, 255 }, { 30, -1, -1, -1 }, { 127, 0, 0, 0 } },
    { 0, 0xffff, { 255, 255 }, { 30, -1, -1, -1 }, { 127, 0, 4353, 4382 } },
    { 0, 0xffff, { 255, 255 }, { 31, -1, -1, -1 }, { 127, 0, 4417, 4447 } },
    { 0, 0xffff, { 255, 255 }, { 32, -1, -1, -1 }, { 127, 0, 4481, 4488 } },
    { 0, 0xffff, { 255, 255 }, { 33, -1, -1, -1 }, { 127, 0, 4489, 4510 } },
    { 0, 0xffff, { 255, 255 }, { 34, -1, -1, -1 }, { 127, 0, 4545, 4575 } },
    { 0, 0xffff, { 255, 255 }, { 35, -1, -1, -1 }, { 127, 0, 4609, 4690 } },
    { 0, 0xffff, { 255, 255 }, { 36, -1, -1, -1 }, { 127, 0, 4691, 4739 } },
    { 0, 0xffff, { 255, 255 }, { 37, -1, -1, -1 }, { 127, 0, 4740, 4746 } },
    { 0, 0xffff, { 255, 255 }, { 38, -1, -1, -1 }, { 127, 0, 4747, 4767 } },
    { 0, 0xffff, { 255, 255 }, { 39, -1, -1, -1 }, { 127, 0, 4801, 4830 } },
    { 0, 0xffff, { 255, 255 }, { 40, -1, -1, -1 }, { 127, 0, 4865, 4895 } },
    { 0, 0xffff, { 255, 255 }, { 41, -1, -1, -1 }, { 127, 0, 4161, 4319 } },
};
static FclShopLineRow sFclShopCompanyAnswerLineBRows[1] = // 006ac140
{
    { 0, 0xffff, { 255, 255 }, { 29, -1, -1, -1 }, { 127, 0, 0, 0 } },
};
static FclShopData sFclShopCompanyAnswerData[1] = // 006ac160
{
    {
        0, 1, sFclShopCompanyAnswerTiers, { 13, sFclShopCompanyAnswerLineARows },
        { 1, sFclShopCompanyAnswerLineBRows },
    },
};
static FclShopStockRow sFclShopAntiqueAnswerRegularStockRows[1] = // 006ac180
{
    { { 0, 0 }, 100, 0, 1, sFclShopAntiqueAnswerRegularStockRow0Entries, { 127, 0, 0, 0 } },
};
static FclShopListEntry sFclShopAntiqueAnswerStock1Row0Entries[2] = // 006ac1a0
{
    { 0, 0, 0, 0, -1, 0 },
    { 0, 0, 0, 0, -1, 0 },
};
static FclShopStockRow sFclShopAntiqueAnswerStock1Rows[1] = // 006ac1b0
{
    { { 0, 0 }, 100, 0, 2, sFclShopAntiqueAnswerStock1Row0Entries, { 127, 0, 4353, 4382 } },
};
static FclShopListEntry sFclShopAntiqueAnswerTier1Entries[2] = // 006ac1d0
{
    { 0, 0, 0, 0, -1, 0 },
    { 0, 0, 0, 0, -1, 0 },
};
static FclShopTier sFclShopAntiqueAnswerTiers[11] = // 006ac1e0
{
    { { 0, 0, 0, 0 }, 0, 0, { -1, -1, 57, 58, 59, -1 }, { -1, -1, -1, -1 } },
    { { 0, 0, 0, 0 }, 2, sFclShopAntiqueAnswerTier1Entries, { 30, 33, 57, 58, 59, -1 }, { -1, -1, -1, -1 } },
    { { 0, 0, 0, 0 }, 2, sFclShopAntiqueAnswerTier1Entries, { 30, 33, 57, 58, 59, -1 }, { -1, 60, 61, -1 } },
    { { 0, 0, 0, 0 }, 2, sFclShopAntiqueAnswerTier1Entries, { 30, 33, 57, 58, 59, -1 }, { -1, 62, 63, -1 } },
    { { 0, 0, 0, 0 }, 2, sFclShopAntiqueAnswerTier1Entries, { 30, 34, 57, 58, 59, -1 }, { -1, 64, 65, -1 } },
    { { 0, 0, 0, 0 }, 2, sFclShopAntiqueAnswerTier1Entries, { 30, 34, 57, 58, 59, -1 }, { -1, 66, 67, -1 } },
    { { 0, 0, 0, 0 }, 2, sFclShopAntiqueAnswerTier1Entries, { 30, 34, 57, 58, 59, -1 }, { -1, 68, 69, -1 } },
    { { 0, 0, 0, 0 }, 2, sFclShopAntiqueAnswerTier1Entries, { 30, 35, 57, 58, 59, -1 }, { -1, 70, 71, -1 } },
    { { 0, 0, 0, 0 }, 2, sFclShopAntiqueAnswerTier1Entries, { 30, 35, 57, 58, 59, -1 }, { -1, 72, 73, -1 } },
    { { 0, 0, 0, 0 }, 2, sFclShopAntiqueAnswerTier1Entries, { 30, 35, 57, 58, 59, -1 }, { -1, 74, 75, -1 } },
    { { 0, 0, 0, 0 }, 2, sFclShopAntiqueAnswerTier1Entries, { 30, 36, 57, 58, 59, -1 }, { -1, 76, 77, -1 } },
};
static FclShopListEntry sFclShopAntiqueAnswerCatalogRow0Entries[2] = // 006ac340
{
    { WEAPON_ALBIREO, 0, 0, 0, -1, 0 },
    { ITEM_MEDICINE, 0, 0, 0, -1, 0 },
};
static FclShopCatalogRow sFclShopAntiqueAnswerCatalogRows[8] = // 006ac350
{
    { 1, 2, sFclShopAntiqueAnswerCatalogRow0Entries },
    { 32, 1, sFclShopAntiqueAnswerCatalogRow1Entries },
    { 39, 1, sFclShopAntiqueAnswerCatalogRow2Entries },
    { 47, 1, sFclShopAntiqueAnswerCatalogRow3Entries },
    { 55, 1, sFclShopAntiqueAnswerCatalogRow4Entries },
    { 60, 1, sFclShopAntiqueAnswerCatalogRow5Entries },
    { 65, 1, sFclShopAntiqueAnswerCatalogRow6Entries },
    { 70, 1, sFclShopAntiqueAnswerCatalogRow7Entries },
};
static FclShopLineRow sFclShopAntiqueAnswerLineARows[14] = // 006ac3b0
{
    { 0, 0xffff, { 255, 255 }, { 33, -1, -1, -1 }, { 127, 0, 0, 0 } },
    { 0, 0x2e1, { 0, 0 }, { 43, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2e2, { 0, 0 }, { 44, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2e3, { 0, 0 }, { 45, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2e4, { 0, 0 }, { 46, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2e5, { 0, 0 }, { 47, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2e6, { 0, 0 }, { 48, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2e7, { 0, 0 }, { 49, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2e8, { 0, 0 }, { 50, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2e9, { 0, 0 }, { 51, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2ea, { 0, 0 }, { 52, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2eb, { 0, 0 }, { 53, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2ec, { 0, 0 }, { 54, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
    { 0, 0x2ed, { 0, 0 }, { 55, -1, -1, -1 }, { 127, 0, 4319, 4319 } },
};
static FclShopLineRow sFclShopAntiqueAnswerLineBRows[4] = // 006ac500
{
    { 2, 0x173, { 0, 0 }, { 29, -1, -1, -1 }, { 127, 0, 0, 0 } },
    { 2, 0x174, { 0, 0 }, { 31, -1, -1, -1 }, { 127, 0, 4161, 4319 } },
    { 0, 0xffff, { 255, 255 }, { 32, -1, -1, -1 }, { 127, 0, 4161, 4319 } },
    { 0, 0xffff, { 255, 255 }, { 30, -1, -1, -1 }, { 127, 0, 0, 0 } },
};
static FclShopData sFclShopAntiqueAnswerData[1] = // 006ac560
{
    {
        0, 11, sFclShopAntiqueAnswerTiers, { 14, sFclShopAntiqueAnswerLineARows },
        { 4, sFclShopAntiqueAnswerLineBRows },
    },
};
static FclShopListEntry sFclShopLotJourneyRegularStockRow1Entries[4] = // 006ac580
{
    { ITEM_MUSCLE_DRINK, 0, 0, 0, -1, 0 },
    { ITEM_MUSCLE_DRINK, 0, 0, 0, -1, 0 },
    { ITEM_MUSCLE_DRINK, 0, 0, 0, -1, 0 },
    { ITEM_MUSCLE_DRINK, 0, 0, 0, -1, 0 },
};
static FclShopStockRow sFclShopLotJourneyRegularStockRows[3] = // 006ac5a0
{
    { { 0, 0 }, 200, 0, 1, sFclShopLotJourneyRegularStockRow0Entries, { 127, 0, 0, 0 } },
    { { 0, 0 }, 100, 0, 4, sFclShopLotJourneyRegularStockRow1Entries, { 127, 0, 4353, 4382 } },
    { { 0, 0 }, 200, 0, 4, sFclShopLotJourneyRegularStockRow1Entries, { 127, 0, 4417, 4446 } },
};
static FclShopLineRow sFclShopLotJourneyLineARows[2] = // 006ac5e0
{
    { 0, 0xffff, { 255, 255 }, { 29, -1, -1, -1 }, { 127, 0, 0, 0 } },
    { 0, 0xffff, { 255, 255 }, { 29, -1, -1, -1 }, { 127, 0, 4353, 4382 } },
};
static FclShopLineRow sFclShopLotJourneyLineBRows[1] = // 006ac610
{
    { 0, 0xffff, { 255, 255 }, { 28, -1, -1, -1 }, { 127, 0, 0, 0 } },
};
static FclShopData sFclShopLotJourneyData[1] = // 006ac630
{
    { 0, 0, 0, { 2, sFclShopLotJourneyLineARows }, { 1, sFclShopLotJourneyLineBRows } },
};
static FclShopListEntry sFclShopSouvenirJourneyRegularStockRow0Entries[5] = // 006ac650
{
    { ITEM_RANCID_GRAVY, 0, 0, 0, -1, 0 },
    { ITEM_RANCID_GRAVY, 0, 0, 0, -1, 0 },
    { ITEM_RANCID_GRAVY, 0, 0, 0, -1, 0 },
    { ITEM_RANCID_GRAVY, 0, 0, 0, -1, 0 },
    { ITEM_RANCID_GRAVY, 0, 0, 0, -1, 0 },
};
static FclShopListEntry sFclShopSouvenirJourneyRegularStockRow1Entries[5] = // 006ac680
{
    { ITEM_RANCID_GRAVY, 0, 0, 0, -1, 0 },
    { ITEM_RANCID_GRAVY, 0, 0, 0, -1, 0 },
    { ITEM_RANCID_GRAVY, 0, 0, 0, -1, 0 },
    { ITEM_RANCID_GRAVY, 0, 0, 0, -1, 0 },
    { ITEM_RANCID_GRAVY, 0, 0, 0, -1, 0 },
};
static FclShopStockRow sFclShopSouvenirJourneyRegularStockRows[3] = // 006ac6b0
{
    { { 0, 0 }, 200, 0, 5, sFclShopSouvenirJourneyRegularStockRow0Entries, { 127, 0, 0, 0 } },
    { { 0, 0 }, 100, 0, 5, sFclShopSouvenirJourneyRegularStockRow1Entries, { 127, 0, 4353, 4382 } },
    { { 0, 0 }, 200, 0, 5, sFclShopSouvenirJourneyRegularStockRow1Entries, { 127, 0, 4417, 4446 } },
};
static FclShopTier sFclShopSouvenirJourneyTiers[1] = // 006ac6f0
{
    { { 0, 0, 0, 0 }, 0, 0, { -1, -1, 31, 32, 33, -1 }, { -1, -1, -1, -1 } },
};
static FclShopLineRow sFclShopSouvenirJourneyLineARows[2] = // 006ac710
{
    { 0, 0xffff, { 255, 255 }, { 29, -1, -1, -1 }, { 127, 0, 0, 0 } },
    { 0, 0xffff, { 255, 255 }, { 29, -1, -1, -1 }, { 127, 0, 4353, 4382 } },
};
static FclShopLineRow sFclShopSouvenirJourneyLineBRows[1] = // 006ac740
{
    { 0, 0xffff, { 255, 255 }, { 28, -1, -1, -1 }, { 127, 0, 0, 0 } },
};
static FclShopData sFclShopSouvenirJourneyData[1] = // 006ac760
{
    {
        0, 1, sFclShopSouvenirJourneyTiers, { 2, sFclShopSouvenirJourneyLineARows },
        { 1, sFclShopSouvenirJourneyLineBRows },
    },
};
static FclShopTier sFclShopElevatorGirlJourneyTiers[11] = // 006ac780
{
    { { 0, 0, 0, 0 }, 0, 0, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1 } },
    { { 0, 0, 0, 0 }, 0, 0, { -1, -1, -1, -1, -1, -1 }, { -1, -1, -1, -1 } },
    { { 0, 0, 0, 0 }, 0, 0, { -1, -1, -1, -1, -1, -1 }, { -1, 47, 48, -1 } },
    { { 0, 0, 0, 0 }, 0, 0, { -1, -1, -1, -1, -1, -1 }, { -1, 49, 50, -1 } },
    { { 0, 0, 0, 0 }, 0, 0, { -1, -1, -1, -1, -1, -1 }, { -1, 51, 52, -1 } },
    { { 0, 0, 0, 0 }, 0, 0, { -1, -1, -1, -1, -1, -1 }, { -1, 53, 54, -1 } },
    { { 0, 0, 0, 0 }, 0, 0, { -1, -1, -1, -1, -1, -1 }, { -1, 55, 56, -1 } },
    { { 0, 0, 0, 0 }, 0, 0, { -1, -1, -1, -1, -1, -1 }, { -1, 57, 58, -1 } },
    { { 0, 0, 0, 0 }, 0, 0, { -1, -1, -1, -1, -1, -1 }, { -1, 59, 60, -1 } },
    { { 0, 0, 0, 0 }, 0, 0, { -1, -1, -1, -1, -1, -1 }, { -1, 61, 62, -1 } },
    { { 0, 0, 0, 0 }, 0, 0, { -1, -1, -1, -1, -1, -1 }, { -1, 63, 64, -1 } },
};
static FclShopLineRow sFclShopElevatorGirlJourneyLineARows[2] = // 006ac8e0
{
    { 0, 0xffff, { 255, 255 }, { 35, -1, -1, -1 }, { 127, 0, 0, 0 } },
    { 1, 0xffff, { 255, 255 }, { 35, -1, -1, -1 }, { 127, 0, 4375, 8592 } },
};
static FclShopLineRow sFclShopElevatorGirlJourneyLineBRows[1] = // 006ac910
{
    { 0, 0xffff, { 255, 255 }, { -1, -1, -1, -1 }, { 127, 0, 0, 0 } },
};
static FclShopData sFclShopElevatorGirlJourneyData[1] = // 006ac930
{
    {
        0, 11,
        sFclShopElevatorGirlJourneyTiers,
        { 2, sFclShopElevatorGirlJourneyLineARows },
        { 1, sFclShopElevatorGirlJourneyLineBRows },
    },
};
static FclShopLineRow sFclShopCombineJourneyLineARows[2] = // 006ac950
{
    { 0, 0xffff, { 255, 255 }, { -1, -1, -1, -1 }, { 127, 0, 0, 0 } },
    { 0, 0xffff, { 255, 255 }, { 17, -1, -1, -1 }, { 127, 0, 4353, 4382 } },
};
static FclShopLineRow sFclShopCombineJourneyLineBRows[2] = // 006ac980
{
    { 0, 0xffff, { 255, 255 }, { -1, -1, -1, -1 }, { 127, 0, 0, 0 } },
    { 0, 0xffff, { 255, 255 }, { 18, -1, -1, -1 }, { 127, 0, 0, 0 } },
};
static FclShopData sFclShopCombineJourneyData[1] = // 006ac9b0
{
    { 0, 0, 0, { 2, sFclShopCombineJourneyLineARows }, { 2, sFclShopCombineJourneyLineBRows } },
};
static FclShopEntry sFclShopEntries[18] = // 006ac9d0
{
    {
        { 3, sFclShopWeaponJourneyRegularStockRows },
        { { 1, sFclShopWeaponJourneyStock0Rows }, { 1, sFclShopWeaponJourneyStock1Rows } },
        11,
        sFclShopWeaponJourneyCatalogRows,
        sFclShopWeaponJourneyData,
    },
    {
        { 1, sFclShopAccessoryJourneyRegularStockRows },
        { { 1, sFclShopAccessoryJourneyStock0Rows }, { 1, sFclShopAccessoryJourneyStock1Rows } },
        4,
        sFclShopAccessoryJourneyCatalogRows,
        sFclShopAccessoryJourneyData,
    },
    {
        { 1, sFclShopDrugstoreJourneyRegularStockRows },
        { { 1, sFclShopDrugstoreJourneyStock0Rows }, { 1, sFclShopDrugstoreJourneyStock1Rows } },
        3,
        sFclShopDrugstoreJourneyCatalogRows,
        sFclShopDrugstoreJourneyData,
    },
    {
        { 7, sFclShopCompanyJourneyRegularStockRows },
        { { 0, 0 }, { 1, sFclShopCompanyJourneyStock1Rows } },
        0,
        0,
        sFclShopCompanyJourneyData,
    },
    {
        { 1, sFclShopAntiqueJourneyRegularStockRows },
        { { 0, 0 }, { 1, sFclShopAntiqueJourneyStock1Rows } },
        8,
        sFclShopAntiqueJourneyCatalogRows,
        sFclShopAntiqueJourneyData,
    },
    { { 3, sFclShopSouvenirJourneyRegularStockRows }, { { 0, 0 }, { 0, 0 } }, 0, 0, sFclShopSouvenirJourneyData },
    { { 3, sFclShopLotJourneyRegularStockRows }, { { 0, 0 }, { 0, 0 } }, 0, 0, sFclShopLotJourneyData },
    { { 0, 0 }, { { 0, 0 }, { 0, 0 } }, 0, 0, sFclShopCombineJourneyData },
    { { 0, 0 }, { { 0, 0 }, { 0, 0 } }, 0, 0, sFclShopElevatorGirlJourneyData },
    {
        { 1, sFclShopWeaponAnswerRegularStockRows },
        { { 1, sFclShopWeaponAnswerStock0Rows }, { 1, sFclShopWeaponAnswerStock1Rows } },
        8,
        sFclShopWeaponAnswerCatalogRows,
        sFclShopWeaponAnswerData,
    },
    {
        { 1, sFclShopAccessoryAnswerRegularStockRows },
        { { 1, sFclShopAccessoryAnswerStock0Rows }, { 1, sFclShopAccessoryAnswerStock1Rows } },
        4,
        sFclShopAccessoryAnswerCatalogRows,
        sFclShopAccessoryAnswerData,
    },
    {
        { 1, sFclShopDrugstoreAnswerRegularStockRows },
        { { 1, sFclShopDrugstoreAnswerStock0Rows }, { 1, sFclShopDrugstoreAnswerStock1Rows } },
        3,
        sFclShopDrugstoreAnswerCatalogRows,
        sFclShopDrugstoreAnswerData,
    },
    {
        { 7, sFclShopCompanyAnswerRegularStockRows },
        { { 0, 0 }, { 1, sFclShopCompanyAnswerStock1Rows } },
        0,
        0,
        sFclShopCompanyAnswerData,
    },
    {
        { 1, sFclShopAntiqueAnswerRegularStockRows },
        { { 0, 0 }, { 1, sFclShopAntiqueAnswerStock1Rows } },
        8,
        sFclShopAntiqueAnswerCatalogRows,
        sFclShopAntiqueAnswerData,
    },
    { { 3, sFclShopSouvenirJourneyRegularStockRows }, { { 0, 0 }, { 0, 0 } }, 0, 0, sFclShopSouvenirJourneyData },
    { { 3, sFclShopLotJourneyRegularStockRows }, { { 0, 0 }, { 0, 0 } }, 0, 0, sFclShopLotJourneyData },
    { { 0, 0 }, { { 0, 0 }, { 0, 0 } }, 0, 0, sFclShopCombineJourneyData },
    { { 0, 0 }, { { 0, 0 }, { 0, 0 } }, 0, 0, sFclShopElevatorGirlJourneyData },
};
/* Unlock flag id per shop item (-1 when always available). */
static const s16 sFclShopSubtypeFlagIds[8] = // 006acc60
{
    339, -1, 336, 342, 343, 341, 337, 344,
};
extern FclShopGatedList sFclRowMenuLists[3];
static const FclShopPairRow sFclShopFirstVisitRows[9] = // 006acc70
{
    { -1, -1 },
    { -1, -1 },
    { -1, -1 },
    { -1, -1 },
    { -1, -1 },
    { -1, -1 },
    { -1, -1 },
    { -1, -1 },
    { -1, -1 },
};
/* Item id ranges of the shop categories. */
static const FclShopIdRange sFclShopHiddenIdRanges[16] = // 006acca0
{
    { 0x1000, 0x100b },
    { 0xfe5, 0xfeb },
    { 0xfb2, 0 },
    { 0xfe5, 0 },
    { 0xfe6, 0 },
    { 0xfe7, 0 },
    { 0xfe8, 0 },
    { 0xfe9, 0 },
    { 0xfea, 0 },
    { 0xfeb, 0 },
    { 0x1043, 0 },
    { 0x1044, 0 },
    { 0x1045, 0 },
    { 0x1046, 0 },
    { 0x1047, 0 },
    { 0xfc8, 0 },
};
/* Sixteen-bit item id list copied by fclShopDrawOwnedCount. */
u32 sFclShopWeightedMessageRows[];


typedef struct {
  FclShopOfferList defaultOffers;
  FclShopOfferList alternateOffers;
  FclShopOfferList *entries;
  s32 entryCount;
} FclShopStockConfig;
// Provisional name: rows not decoded; TradeOffer is the callers' naming
extern FclShopStockConfig sFclShopTradeOfferConfig;
/* Retail keeps this format as a four-byte writable small-data object. */
static char sFclStockCountFormat[4] = "%d";
float gFclShopDimAlphaScale;
float gFclShopPanelAlphaScale;
float gDegToRad;
extern s32 gFclShopSlotCount; // SLUS 0x7cd8f4: 100 physical slots, not visible rows.
extern u32 datGetNewGameCycle(void);
u32 gFclScriptShopMode;
extern u32 datRefreshShopStock(u32 index);
extern void datGetShopStockPrevious(s32 index, FclShopStockResult* date);





/* Shop table lookup: the first nine entries are the base game, the next nine the Answer. */
static inline FclShopEntry *fclShopGetEntry(s32 shopIndex)
{
    K_ASSERT(shopIndex >= 0 && shopIndex < FCL_SHOP_COUNT, 0xb9);
    if (datGetScenarioMode() == 0) {
        return &sFclShopEntries[shopIndex];
    }
    return &sFclShopEntries[shopIndex + FCL_SHOP_COUNT];
}

/* Story flag of the skill card whose id is `id`, 0 when it has none (flags 0x1280..0x1297). */
static inline s32 fclShopFindSkillFlag(u32 id)
{
    s16 table[24] = {
        0x13, 0x14, 0x15, 0x32, 0x33, 0x34, 0xb2, 0xb3, 0xb4, 0x92, 0x93, 0x94,
        0x72, 0x73, 0x74, 0x52, 0x53, 0x54, 0xd2, 0xd3, 0xd4, 0xf2, 0xf3, 0xf6
    };
    u32 i;
    u32 key;

    i = 0;
    key = id;
    for (; i < 24; i++) {
        if (key == (u16)table[i]) {
            return i + 0x1280;
        }
    }
    return 0;
}

/* Index into a line's candidate texts: the retail expression is always 0. */
static inline s32 fclShopRandomIndex(void)
{
    u32 randomValue = RpRandom();
    return randomValue % 0xffff / 0xffff;
}

/* Message table of a shop for the current social link level (level 0 is the default row). */
static inline FclShopTier *fclShopGetTier(FclShopData *data, s32 socialLink)
{
    s8 level;

    K_ASSERT(data->tier != NULL, 0x19c);
    if (socialLink == 0xff) {
        return data->tier;
    }
    if (datSocialLinkLevelIsNotZero((s16)socialLink) == 0) {
        return data->tier;
    }
    level = datGetSocialLinkLevel((s16)socialLink);
    if (level == 0) {
        return data->tier;
    }
    K_ASSERT(level >= 1 && level <= FCL_SHOP_MAX_SOCIAL_LEVEL, 0x1a2);
    return &data->tier[level];
}






















extern HCdvd *gFclSpritePackRequest; /* Package request retained alongside the sprite pack. */
extern FclShopSpritePack *gFclSpritePack;































































// FUN_003EFFF0
FclShopEntry *fclShopFindEntry(s32 shopIndex)
{
    return fclShopGetEntry(shopIndex);
}

// HARVESTED 3D-42FF


// FUN_003F0090
s32 fclShopGetFirstVisitMessageId(s32 shopMode)
{
    return sFclShopFirstVisitRows[shopMode].first;
}

// FUN_003F00B0
s32 fclShopGetFirstVisitFlagId(s32 shopMode)
{
    return sFclShopFirstVisitRows[shopMode].second;
}

/* measured: 003f00d0 nd 110 -> 0 with opt_common_subs off */
#pragma push
#pragma opt_common_subs off
// Provisional name: run (f6-pol, 9 calls): returns a row pointer (0x8772134) or NULL for a list and mode, called from fclShopSelectStockRow with mode 1 first and mode 0 as the fallback; what modes 0 / 1 mean (regular vs date-limited rows) and the hero-level filter were not exercised
// FUN_003F00D0
FclShopStockRow *fclShopFindStockRow(FclShopStockList *list, s32 mode, s32 *cursor)
{
    s32 localCursor = 0;
    FclShopStockRow *row;
    s32 index;
    s32* current;

    if (cursor == NULL) {
        current = &localCursor;
    } else {
        current = cursor;
    }
    row = list->row;
    index = *current;
    for (; index < list->count; index++) {
        s16 requiredLevel = row->minLevel;
        /* At 003F014C the level failure skips the row step, not the index step. */
        if (requiredLevel != 0 && requiredLevel > (u8)datGetLevel(PC_HERO)) {
            continue;
        }
        if (fclShopCheckAvailability(&row->availability, mode) != 0) {
            *current = index;
            return row;
        }
        row++;
    }
    *current = -1;
    return NULL;
}
#pragma pop
#pragma opt_common_subs reset

// Provisional name: run (f6-pol flips 1419, 1673): returns the row 0x8772134 found by the mode-1 lookup, the mode-0 lookup on the second list returns 0: the date-limited-first-then-regular order is as read; what makes a row date-limited (kind 1 for the police list on 11/1) was not matched to the data
// FUN_003F01D0
void fclShopSelectStockRow(FclShopStockList *stock, s32 listIndex, s32 *cursor)
{
    FclShopStockList *list = &stock[listIndex];

    if (fclShopFindStockRow(list, 1, cursor) != NULL) {
        return;
    }
    *cursor = 0;
    fclShopFindStockRow(list, 0, cursor);
}

/* True when the shop currently has a stock row to offer (special-sale announcement).
 * For shops 0..2 (weapon, accessory, drugstore) true when fclShopFindStockRow finds a row of mode 1 (else mode 0) in the
 * shop's stock list; asserts the shop index. */
// FUN_003F0240
u32 fclShopHasStockToOffer(s32 shopIndex)
{
    FclShopEntry *shop = fclShopGetEntry(shopIndex);
    FclShopStockRow *row;

    switch (shopIndex) {
    case 0:
    case 1:
    case 2:
        row = fclShopFindStockRow(shop->stock, 1, NULL);
        if (row == NULL) {
            row = fclShopFindStockRow(shop->stock, 0, NULL);
        }
        if (row != NULL) {
            return 1;
        }
    }
    return 0;
}

/* The catalogue step takes a generic cursor and reads it as the s32 it is. Evidence: retail keeps the catalogue cursor
 * of fclShopCreateBuyList (sp+0x134) and fclShopCreateStockSnapshotList (sp+0x7C) in a stack slot that no addiu ever forms; b210 keeps an
 * address-taken local in memory, read and written directly, when the inline reaches it through a pointer of another
 * type (here void * read as s32), while a same-type s32 * access promotes it to a register (56 / 37 edits). */
static inline FclShopCatalogRow *fclShopNextCatalog(FclShopEntry *shop, void *cursor)
{
    s32 index = *(s32 *)cursor;
    if (index >= shop->catalogCount) {
        return NULL;
    }
    *(s32 *)cursor = index + 1;
    return &shop->catalog[index];
}

// FUN_003F0350
FclShopCatalogRow *fclShopNextCatalogRow(FclShopEntry *shop, s32 *cursor)
{
    K_ASSERT(cursor != NULL, 0x13b);
    return fclShopNextCatalog(shop, cursor);
}

/* Social link level that gates the shop's lines, stock and prices (0 = link not started).
 * Maps the shop mode to its social link (0 -> SOCIAL_LINK_UNUSED_JUSTICE, 4 -> SOCIAL_LINK_UNUSED_EMPRESS, 8 ->
 * SOCIAL_LINK_UNUSED_PRIESTESS, any other shop has none) and returns that link's level, or 0 when the link has not
 * started. */
// FUN_003F03E0
s32 fclShopGetSocialLinkLevel(s32 shopIndex)
{
    s32 socialLink;
    s8 level;

    switch (shopIndex) {
    case 0:
        socialLink = SOCIAL_LINK_UNUSED_JUSTICE;
        break;
    case 4:
        socialLink = SOCIAL_LINK_UNUSED_EMPRESS;
        break;
    case 8:
        socialLink = SOCIAL_LINK_UNUSED_PRIESTESS;
        break;
    default:
        return 0;
    }
    if (socialLink == 0xff) {
        return 0;
    }
    if (datSocialLinkLevelIsNotZero(socialLink) == 0) {
        return 0;
    }
    level = datGetSocialLinkLevel((s16)socialLink);
    if (level == 0) {
        return 0;
    }
    K_ASSERT(level >= 1 && level <= FCL_SHOP_MAX_SOCIAL_LEVEL, 0x15c);
    return level;
}

/* measured: 003F04F0 nd 6 -> 0; keep the weekday halfword load before forming the bit. */
#pragma push
#pragma opt_propagation off
/* Does a stock/slot/line rule (weekdays, story flag, date window) apply today?
 * Tests an FclShopAvailability rule: the weekday bit of weekMask (clndGetCurrentWeekDay), the story flag flagId, and
 * the date window (clndIsDateInRange by the end date, clndIsDateInRangeFromStart by the span; mode 1 and 2 change the
 * no-date and span cases). */
// FUN_003F04F0
u32 fclShopCheckAvailability(FclShopAvailability *rule, s32 mode)
{
    s32 available;
    s16 start;
    s16 flag;
    u32 weekday;
    s16 weekMask;

    if (rule == NULL) {
        K_Assert("fclShopMisc.c", 0x16c);
    }
    weekday = clndGetCurrentWeekDay();
    weekMask = rule->weekMask;
    available = 1;
    if ((weekMask & (available << weekday)) == 0) {
        return 0;
    }
    flag = rule->flagId;
    if (flag != 0) {
        if (datGetFlag(flag) == 0) {
            available = 0;
        }
    }
    if (available == 0) {
        return 0;
    }
    start = rule->startDate;
    if (start == 0) {
        return mode != 1;
    }
    if (mode == 2) {
        s32 month = rule->start.month;
        s32 day = rule->start.day;
        return clndIsDateInRangeFromStart(month, day, 365);
    }
    if (rule->start.kind != 1) {
        K_Assert("fclShopMisc.c", 0x17f);
    }
    switch (rule->end.kind) {
    case 1:
        return clndIsDateInRange(rule->start.month, rule->start.day, rule->end.month, rule->end.day) != 0;
    case FCL_DATE_DAYS_FROM_START:
        return clndIsDateInRangeFromStart(rule->start.month, rule->start.day, rule->span.days) != 0;
    case 0:
        return 1;
    default:
        return 0;
    }
}
#pragma opt_propagation reset
#pragma pop

/* Pick the first usable message line row of a shop (checked against flags and date).
 * Returns the first FclShopLineRow of the list whose flags (needs day 1 / night 4 against the social link state,
 * one-shot flag 2 clears flagId), story flag and availability pass fclShopCheckAvailability. */
// FUN_003F06E0
FclShopLineRow *fclShopPickLine(FclShopLineList *list, u32 mode)
{
    FclShopLineRow *row = list->row;
    s32 i;

    for (i = 0; i < list->count; i++) {
        if ((row->flags & FCL_LINE_POLICE_ZERO_LINK_ONLY) != 0) {
            if (fclShopGetSocialLinkLevel(fclShopGetMode()) != 0) {
                row++;
                continue;
            }
        }
        if ((row->flags & FCL_LINE_ELIZABETH_ZERO_LINK_ONLY) != 0) {
            if (fclShopGetSocialLinkLevel(fclShopGetMode()) != 0) {
                row++;
                continue;
            }
        }
        if ((row->flagId == 0xffff || datGetFlag(row->flagId) != 0) && fclShopCheckAvailability(&row->availability, mode) != 0) {
            if (row->flagId != 0xffff && (row->flags & FCL_LINE_CONSUME_FLAG) != 0) {
                datSetFlag(row->flagId, 0);
            }
            return row;
        }
        row++;
    }
    return NULL;
}

/* Message id of the shopkeeper's greeting when the shop opens.
 * From FclShopData.lineB (first row with mode 1, else the social-link tier's text[0], else mode 0) returns a random
 * candidate text id (RpRandom via fclShopRandomIndex), -1 when none. */
// FUN_003F0830
s32 fclShopPickGreetingMessage(s32 shopIndex)
{
    FclShopData *data;
    FclShopLineRow *line;
    FclShopTier *tier;
    s32 socialLink;
    s16 choice;

    switch (shopIndex) {
    case 0:
        socialLink = 0xf;
        break;
    case 4:
        socialLink = 3;
        break;
    default:
        socialLink = 0xff;
        break;
    }
    data = fclShopGetEntry(shopIndex)->data;
    line = fclShopPickLine(&data->lineB, 1);
    if (line != NULL) {
        choice = line->text[fclShopRandomIndex()];
        if (choice != -1) {
            return line->text[0];
        }
    } else {
        if (socialLink != 0xff) {
            tier = fclShopGetTier(data, socialLink);
            if (tier != NULL && tier->text[0] != -1) {
                return tier->text[0];
            }
        }
        line = fclShopPickLine(&data->lineB, 0);
        if (line != NULL) {
            choice = line->text[fclShopRandomIndex()];
            if (choice != -1) {
                return choice;
            }
        }
    }
    return -1;
}

/* Picks the shopkeeper's 'talk' message id of a shop for the current date and social-link tier (-1 when none).
 * The same pick over FclShopData.lineA with tier text[1] as fallback; a row with flag 1 queries fclShopTestFlags(1)
 * and ignores the result */
// FUN_003F0AC0
s32 fclShopPickTalkMessage(s32 shopIndex)
{
    FclShopData *data;
    FclShopLineRow *line;
    FclShopTier *tier;
    s32 socialLink;
    s16 choice;

    switch (shopIndex) {
    case 0:
        socialLink = 0xf;
        break;
    case 4:
        socialLink = 3;
        break;
    default:
        socialLink = 0xff;
        break;
    }
    data = fclShopGetEntry(shopIndex)->data;
    line = fclShopPickLine(&data->lineA, 1);
    if (line != NULL) {
        if ((line->flags & FCL_LINE_ELIZABETH_ZERO_LINK_ONLY) != 0) {
            fclShopTestFlags(1);
        }
        choice = line->text[fclShopRandomIndex()];
        if (choice != -1) {
            return choice;
        }
    } else {
        if (socialLink != 0xff) {
            tier = fclShopGetTier(data, socialLink);
            if (tier != NULL && tier->text[1] != -1) {
                return tier->text[1];
            }
        }
        line = fclShopPickLine(&data->lineA, 0);
        if (line != NULL) {
            choice = line->text[fclShopRandomIndex()];
            if (choice != -1) {
                return choice;
            }
        }
    }
    return -1;
}

typedef struct FclShopWeaponDef {
    u8 pad_00[0x22];
    u16 tierFlags;
    s32 tradeValue;
} FclShopWeaponDef;

typedef struct FclShopArmorDef {
    u8 pad_00[0x18];
    u16 tierFlags;
    u8 pad_1a[2];
    s32 tradeValue;
} FclShopArmorDef;

typedef struct FclShopAccessoryDef {
    u8 pad_00[0x16];
    u16 tierFlags;
    u8 pad_18[8];
    s32 tradeValue;
} FclShopAccessoryDef;

typedef struct FclShopSkillCardDef {
    u8 pad_00[0x10];
    u16 tierFlags;
    u8 unused12[6];
    s32 tradeValue;
} FclShopSkillCardDef;

/* The equipment's trade value is also its reward amount for the shop's social link. */
static inline s32 fclShopTradePrice(s32 id)
{
    s32 category;
    s32 amount;
    const void *item = datGetItemRecord(id, &category);

    switch (category) {
    case FCL_SHOP_CAT_WEAPON:
        amount = ((const FclShopWeaponDef *)item)->tradeValue;
        break;
    case FCL_SHOP_CAT_ARMOR:
        amount = ((const FclShopArmorDef *)item)->tradeValue;
        break;
    case FCL_SHOP_CAT_FOOTWEAR:
        amount = ((const FclShopArmorDef *)item)->tradeValue;
        break;
    case FCL_SHOP_CAT_ACCESSORY:
        amount = ((const FclShopAccessoryDef *)item)->tradeValue;
        break;
    case FCL_SHOP_CAT_ITEM:
        amount = ((const FclShopSkillCardDef *)item)->tradeValue;
        break;
    }
    return amount;
}

/* Give the shop's social link points for a purchase or delivery. */
// FUN_003F0D60
s32 fclShopAddSocialLinkPoints(int type, u32 id)
{
  s32 amount;
  s32 socialLink;

  switch (type) {
  case 0:
    socialLink = 0xf;
    amount = fclShopTradePrice(id);
    break;
  case 4:
    socialLink = 3;
    amount = (short)id;
    break;
  case 8:
    socialLink = 2;
    amount = (short)id;
    break;
  default:
    return 0;
  }
  if (datSocialLinkLevelIsNotZero(socialLink) == 0) {
    return 0;
  }
  datAddSocialLinkExp(socialLink,amount);
  return amount;
}

/* Quality tier (0..3) of an equipment item from its tier flag bits.
 * Looks the item up (datGetItemRecord gives the category 0..4) and maps the record's tierFlags bits 0x4/0x8/0x10 to
 * 1/2/3 (0 otherwise) for weapons, armor and boots. */
// Provisional name: "tier" is our word for the three tierFlags bits of the item record
// FUN_003F0EC0
u32 fclShopGetItemTier(s32 itemId)
{
    u32 tier = 0;
    s32 category;
    const void *item = datGetItemRecord(itemId, &category);
    switch (category) {
    case FCL_SHOP_CAT_WEAPON: {
        u16 flags = ((const FclShopWeaponDef *)item)->tierFlags;
        if (flags & FCL_TIER_FLAG_FAVORITE_LARGE) {
            tier = 3;
        } else if (flags & FCL_TIER_FLAG_FAVORITE_MIDDLE) {
            tier = 2;
        } else if (flags & FCL_TIER_FLAG_FAVORITE_SMALL) {
            tier = 1;
        }
        break;
    }
    case FCL_SHOP_CAT_ARMOR: {
        u16 flags = ((const FclShopArmorDef *)item)->tierFlags;
        if (flags & FCL_TIER_FLAG_FAVORITE_LARGE) {
            tier = 3;
        } else if (flags & FCL_TIER_FLAG_FAVORITE_MIDDLE) {
            tier = 2;
        } else if (flags & FCL_TIER_FLAG_FAVORITE_SMALL) {
            tier = 1;
        }
        break;
    }
    case FCL_SHOP_CAT_FOOTWEAR: {
        u16 flags = ((const FclShopArmorDef *)item)->tierFlags;
        if (flags & FCL_TIER_FLAG_FAVORITE_LARGE) {
            tier = 3;
        } else if (flags & FCL_TIER_FLAG_FAVORITE_MIDDLE) {
            tier = 2;
        } else if (flags & FCL_TIER_FLAG_FAVORITE_SMALL) {
            tier = 1;
        }
        break;
    }
    case FCL_SHOP_CAT_ACCESSORY: {
        u16 flags = ((const FclShopAccessoryDef *)item)->tierFlags;
        if (flags & FCL_TIER_FLAG_FAVORITE_LARGE) {
            tier = 3;
        } else if (flags & FCL_TIER_FLAG_FAVORITE_MIDDLE) {
            tier = 2;
        } else if (flags & FCL_TIER_FLAG_FAVORITE_SMALL) {
            tier = 1;
        }
        break;
    }
    case FCL_SHOP_CAT_ITEM: {
        u16 flags = ((const FclShopSkillCardDef *)item)->tierFlags;
        if (flags & FCL_TIER_FLAG_FAVORITE_LARGE) {
            tier = 3;
        } else if (flags & FCL_TIER_FLAG_FAVORITE_MIDDLE) {
            tier = 2;
        } else if (flags & FCL_TIER_FLAG_FAVORITE_SMALL) {
            tier = 1;
        }
        break;
    }
    }
    return tier;
}

/* Message id the shopkeeper says after buying an item of that tier.
 * For shops 0 and 4 takes the tier row of the shop's social link and returns tier->text[itemTier + 1] with itemTier =
 * fclShopGetItemTier(itemId), -1 when none. */
// Provisional name: "tier" is our word for the three tierFlags bits of the item record
// FUN_003F10B0
s32 fclShopGetPurchaseMessageId(s32 shopIndex, s16 itemId)
{
    FclShopData *data;
    FclShopTier *tier;
    s32 socialLink;
    s32 level;

    switch (shopIndex) {
    case 0:
        socialLink = 0xf;
        break;
    case 4:
        socialLink = 3;
        break;
    default:
        return -1;
    }
    data = fclShopGetEntry(shopIndex)->data;
    tier = fclShopGetTier(data, socialLink);
    if (tier != NULL) {
        level = fclShopGetItemTier(itemId);
        if (level != 0) {
            return tier->text[level + 1];
        }
    }
    return -1;
}

/* Read one of the four stat values of the shop's social link tier.
 * tier->stat[index] of the shop's social link tier (shops 0 and 4), else -1. */
// Provisional name: the shop social-link flow is unreachable in FES (links 15 / 3 / 2 never start), so the role is read from the code only
// FUN_003F12A0
s32 fclShopGetLinkRankMessageId(s32 shopIndex, s32 index)
{
    FclShopData *data;
    FclShopTier *tier;
    s32 socialLink;
    s32 result;

    switch (shopIndex) {
    case 0:
        socialLink = 0xf;
        break;
    case 4:
        socialLink = 3;
        break;
    default:
        return -1;
    }
    data = fclShopGetEntry(shopIndex)->data;
    tier = fclShopGetTier(data, socialLink);
    if (tier != NULL) {
        result = tier->stat[index];
    } else {
        result = -1;
    }
    return result;
}

// Provisional name: the meaning of datHasPendingSocialLinkRankUp (exp reached the next rank) is read from a local named `reached` in comuFunction.c and from the caller flow; the whole shop rank-up flow is unreachable in FES
// FUN_003F1470
u32 fclShopHasLinkRankUp(s32 shopIndex)
{
    s16 socialLink;

    switch (shopIndex) {
    case 0:
        socialLink = 0xf;
        break;
    case 4:
        socialLink = 3;
        break;
    case 8:
        socialLink = 2;
        break;
    default:
        return 0;
    }
    if (datSocialLinkLevelIsNotZero(socialLink) == 0) {
        return 0;
    }
    return datHasPendingSocialLinkRankUp(socialLink);
}

// Provisional name: the shop social-link flow is unreachable in FES (links 15 / 3 / 2 never start), so the role is read from the code only
// FUN_003F1520
void fclShopAdvanceSocialLink(s32 shopIndex)
{
    s16 socialLink;

    switch (shopIndex) {
    case 0:
        socialLink = 0xf;
        break;
    case 4:
        socialLink = 3;
        break;
    case 8:
        socialLink = 2;
        break;
    default:
        return;
    }
    if (datSocialLinkLevelIsNotZero(socialLink) != 0) {
        datApplyPendingSocialLinkRankUp(socialLink);
    } else {
        datStartSocialLink(socialLink);
    }
}

// FUN_003F15D0
s32 fclShopAddMoney(s32 unitAmount, s32 quantity)
{
    s32 before = datGetMoney();
    s32 after = before;

    if (after + unitAmount * quantity > 9999999) {
        after = 9999999;
    }
    if (before + unitAmount * quantity < 0) {
        after = 0;
    } else {
        after = after + unitAmount * quantity;
    }
    if (after >= 9999999) {
        after = 9999999;
    }
    datSetMoney(after);
    return after - before;
}


// FUN_003F1690
s32 fclShopAddEquipmentRecord(void *record)
{
    s32 slot;
    u16 equipmentId;

    for (slot = 0; slot < 300; slot++) {
        equipmentId = datGetEquipmentId(PC_HERO, slot);
        if (equipmentId == 0) {
            datSetEquipmentRecord(PC_HERO, (s16)slot, record);
            return slot;
        }
    }
    return -1;
}

/* Give (positive amount) or take (negative amount) an item and log it in the shop's stock history.
 * By the item category (datGetItemRecord): equipment (0..3) is looked up (datCreateEquipmentRolled) and stored with fclShopAddEquipmentRecord, a
 * consumable (4) changes the count by `amount` (datAddItemCount(PC_HERO, itemId, count)). */
// FUN_003F1720
u32 fclShopAddItem(u32 itemId, s32 amount)
{
    u32 result;
    DatEquipment record;
    s32 category = -1;
    DatPairKey key;

    datGetItemRecord(itemId, &category);
    switch (category) {
    case FCL_SHOP_CAT_WEAPON:
    case FCL_SHOP_CAT_ARMOR:
    case FCL_SHOP_CAT_FOOTWEAR:
    case FCL_SHOP_CAT_ACCESSORY:
        datCreateEquipmentRolled(itemId, &record);
        result = fclShopAddEquipmentRecord(&record);
        break;
    case FCL_SHOP_CAT_ITEM: {
        s16 count = amount;
        datAddItemCount(PC_HERO, itemId, count);
        result = (s16)itemId;
        break;
    }
    }
    key.low = fclShopGetMode();
    key.high = 0;
    {
        s16 count = amount;
        datSubPairCounter(key, itemId & 0xffff, count);
    }
    return result;
}

// FUN_003F1830
u32 fclShopRemoveItem(FclShopItem *item, s32 amount)
{
    s32 category = -1;
    s16 itemId = item->id;

    datGetItemRecord(itemId, &category);
    switch (category) {
    case FCL_SHOP_CAT_WEAPON:
    case FCL_SHOP_CAT_ARMOR:
    case FCL_SHOP_CAT_FOOTWEAR:
    case FCL_SHOP_CAT_ACCESSORY:
        datSetEquipmentId(PC_HERO, item->slot, 0);
        break;
    case FCL_SHOP_CAT_ITEM:
        datAddItemCount(PC_HERO, itemId, (s16)(-amount));
        break;
    }
    return 1;
}

/* Count inventory slots for equipment and the stack quantity for consumables. */
static inline u32 fclShopCountStockByKind(s32 itemId, s32 *kind)
{
    u32 count = 0;
    s32 slot;

    datGetItemRecord(itemId, kind);
    switch (*kind) {
    case 0:
    case 1:
    case 2:
    case 3:
        slot = 0;
        itemId = (s16)itemId;
        for (; slot < 300; slot++) {
            if (itemId == (u16)datGetEquipmentId(PC_HERO, slot)) {
                count++;
            }
        }
        break;
    case 4:
        return (u16)datGetItemCount(PC_HERO, itemId);
    }
    return count;
}

/* measured: 003F9B20 nd 7 -> 0 when the owned-item scan expands here.
 * 003FEB30 also expands all three scans; 003FEE40 keeps its retail calls. */
#pragma push
#pragma auto_inline on
/* How many of an item the hero owns.
 * Equipment categories count the hero's slots holding that id (300 slots), the consumable category returns its stack
 * count (datGetItemCount). */
// FUN_003F1910
u32 fclShopCountOwned(s32 itemId)
{
    s32 category = -1;
    u32 count = 0;
    s32 slot;

    datGetItemRecord(itemId, &category);
    switch (category) {
    case FCL_SHOP_CAT_WEAPON:
    case FCL_SHOP_CAT_ARMOR:
    case FCL_SHOP_CAT_FOOTWEAR:
    case FCL_SHOP_CAT_ACCESSORY:
        slot = 0;
        itemId = (s16)itemId;
        for (; slot < 300; slot++) {
            if (itemId == (u16)datGetEquipmentId(PC_HERO, slot)) {
                count++;
            }
        }
        break;
    case FCL_SHOP_CAT_ITEM:
        return datGetItemCount(PC_HERO, itemId) & 0xffff;
    }
    return count;
}
#pragma pop


/* Pack an item category mask into the shop item's attribute word (sort key, category, flags).
 * Turns an item database category mask into FclShopItem.attrs: 0x1000 (equipment-like) / 0x4000 flags, 0x2000 when
 * bits 8..15 are set and the sub category 1..7 or the 0x109..0x40e codes of bits 16..20. */
// Provisional name: the attribute bit meanings (equipment kind, upper kind) are read from the item categories
// FUN_003F1A10
u32 fclShopPackItemAttrs(u32 mask)
{
    u32 flags = 0;

    if ((mask & 0x7ffff) != 0) {
        flags |= FCL_SHOP_ATTR_EQUIPMENT;
    } else {
        flags |= FCL_SHOP_ATTR_NON_EQUIPMENT;
    }
    if ((mask & WEAPON_CATEGORY_FUSED_MASK) != 0) {
        mask = mask >> 8;
        flags |= FCL_SHOP_ATTR_UPPER_KIND;
    }
    switch (mask & WEAPON_CATEGORY_2H_SWORD) {
    case 0:
        if ((mask & WEAPON_CATEGORY_1H_SWORD) != 0) {
            flags |= FCL_PACKED_SWORD_1H;
        } else if ((mask & WEAPON_CATEGORY_BOW) != 0) {
            flags |= FCL_PACKED_BOW;
        } else if ((mask & WEAPON_CATEGORY_SPEAR) != 0) {
            flags |= FCL_PACKED_SPEAR;
        } else if ((mask & WEAPON_CATEGORY_AXE) != 0) {
            flags |= FCL_PACKED_AXE;
        } else if ((mask & WEAPON_CATEGORY_FIST) != 0) {
            flags |= FCL_PACKED_FIST;
        } else if ((mask & WEAPON_CATEGORY_GUN) != 0) {
            flags |= FCL_PACKED_GUN;
        } else if ((mask & WEAPON_CATEGORY_KNIFE) != 0) {
            flags |= 7;
        } else if ((mask & ITEM_CLASS_ARMOR) != 0) {
            flags |= FCL_PACKED_ARMOR;
        } else if ((mask & ITEM_CLASS_FOOTWEAR) != 0) {
            flags |= FCL_PACKED_FOOTWEAR;
        } else if ((mask & ITEM_CLASS_ACCESSORY) != 0) {
            flags |= FCL_PACKED_ACCESSORY;
        } else if ((mask & ITEM_CLASS_NORMAL_ITEM) != 0) {
            flags |= FCL_PACKED_NORMAL_ITEM;
        } else if ((mask & ITEM_CLASS_KEY_ITEM) != 0) {
            flags |= FCL_PACKED_KEY_ITEM;
        } else {
            flags = 0;
        }
        break;
    }
    return flags;
}

/* For non-key items, datGetItemRecord supplies the FCL_SHOP_CAT_* category: 0 weapon, 1 armor, 2 footwear,
 * 3 accessory, 4 consumable. Weapons fill stat[0..1] (attack/accuracy), armor stat[2] (defence), footwear
 * stat[3] (evasion) and accessories stat[0..4] from half[2..6]. Every category case sets kind to 2. */
// FUN_003F1BA0
void fclShopMakeItemFromId(FclShopItem *item,u32 itemId)
{
  FclShopDbRecord *record;
  int special;
  int category;

  category = -1;
  if (item == 0) {
    K_Assert("fclShopMisc.c",0x3cc);
  }
  memset(item,0,0x1c);
  item->id = (short)itemId;
  item->count = 0;
  special = datIsKeyItemId(itemId & 0xffff);
  if (special != 0) {
    item->attrs = fclShopPackItemAttrs(0x100000);
  }
  else {
    record = (FclShopDbRecord *)datGetItemRecord(itemId,&category);
    switch (category) {
    case FCL_SHOP_CAT_WEAPON:
      item->attrs = fclShopPackItemAttrs(record->word[1]);
      item->price = record->word[6];
      item->stat[0] = record->half[4];
      item->stat[1] = record->half[6];
      item->kind = 2;
      item->effect = 0x82;
      break;
    case FCL_SHOP_CAT_ARMOR:
      item->attrs = fclShopPackItemAttrs(record->word[1]);
      item->price = record->word[4];
      item->stat[2] = record->half[4];
      item->kind = 2;
      item->effect = 0x82;
      break;
    case FCL_SHOP_CAT_FOOTWEAR:
      datGetEffectPricingRow(record->half[6]);
      item->attrs = fclShopPackItemAttrs(record->word[1]);
      item->price = record->word[4];
      item->stat[3] = record->half[4];
      item->kind = 2;
      item->effect = 0x82;
      break;
    case FCL_SHOP_CAT_ACCESSORY:
      item->attrs = fclShopPackItemAttrs(record->word[0]);
      item->price = record->word[4];
      item->stat[0] = record->half[2];
      item->stat[1] = record->half[4];
      item->stat[2] = record->half[3];
      item->stat[3] = record->half[5];
      item->stat[4] = record->half[6];
      item->kind = 2;
      break;
    case FCL_SHOP_CAT_ITEM:
      /* Consumable: word 0 is the category mask (this reader uses all three low bytes), word 3 the price.
       * kind 2 later supplies the rank argument of datGetItemName, not a category. */
      item->attrs = fclShopPackItemAttrs(record->word[0]);
      item->price = record->word[3];
      item->kind = 2;
      break;
    }
  }
}

typedef struct FclShopWeaponPricing {
    u32 pad_00;
    u32 categoryMask;
    u8 pad_08[16];
    u32 price;
    s16 rankTable;
} FclShopWeaponPricing;

typedef struct FclShopArmorPricing {
    u32 pad_00;
    u32 categoryMask;
    u8 pad_08[8];
    u32 price;
    s16 rankTable;
} FclShopArmorPricing;

typedef struct FclShopAccessoryPricing {
    u32 categoryMask;
    u16 stat[5];
    u8 pad_0e[2];
    u32 price;
} FclShopAccessoryPricing;

typedef struct FclShopEffectPricing {
    f32 multiplier;
    u32 unused04;
} FclShopEffectPricing;

static inline s32 fclShopApplyEquipmentPrice(u32 base, const FclShopEffectPricing *effect, f32 rankScale)
{
    f32 adjusted = (f32)base * effect->multiplier;
    return (s32)(adjusted * rankScale);
}

/* measured: 003F1DC0 nd 18 -> 0; stage table/rank loads and retain the effect reload. */
#pragma push
#pragma opt_common_subs off
#pragma opt_propagation off
/* Build a FclShopItem for a piece of equipment the hero owns (its own price and stats). */
// FUN_003F1DC0
u32 fclShopMakeItemFromEquipSlot(s32 pcId, FclShopItem *item, s32 slot)
{
    void *record;
    s32 category;
    s32 id;

    if (slot < 0 || slot >= 300) {
        K_Assert("fclShopMisc.c", 0x40f);
    }
    if (item == NULL) {
        K_Assert("fclShopMisc.c", 0x410);
    }
    memset(item, 0, sizeof(*item));
    id = (s16)datGetEquipmentId((s16)pcId, slot);
    if (id == 0) {
        return 0;
    }
    item->id = id;
    item->count = 1;
    item->slot = slot;
    category = 0;
    record = datGetItemRecord(id, &category);
    switch (category) {
    case FCL_SHOP_CAT_WEAPON: {
        const FclShopWeaponPricing *def = record;
        const FclShopEffectPricing *effect;
        f32 rankScale;
        s16 rankTable;
        s8 rank;
        item->effect = datGetEquipmentEffect(pcId, slot);
        effect = (const FclShopEffectPricing *)datGetEffectPricingRow(item->effect);
        item->kind = datGetEquipmentRank(pcId, slot);
        item->attrs = fclShopPackItemAttrs(def->categoryMask);
        rankTable = def->rankTable;
        rank = (s8)item->kind;
        rankScale = datGetRankScale(rankTable, rank);
        item->price = fclShopApplyEquipmentPrice(def->price, effect, rankScale);
        item->stat[0] = datGetEquipmentAttack(pcId, slot);
        item->stat[1] = datGetEquipmentAccuracy(pcId, slot);
        break;
    }
    case FCL_SHOP_CAT_ARMOR: {
        const FclShopArmorPricing *def = record;
        const FclShopEffectPricing *effect;
        f32 rankScale;
        s16 rankTable;
        s8 rank;
        item->effect = datGetEquipmentEffect(pcId, slot);
        effect = (const FclShopEffectPricing *)datGetEffectPricingRow(item->effect);
        item->kind = datGetEquipmentRank(pcId, slot);
        item->attrs = fclShopPackItemAttrs(def->categoryMask);
        rankTable = def->rankTable;
        rank = (s8)item->kind;
        rankScale = datGetRankScale(rankTable, rank);
        item->price = fclShopApplyEquipmentPrice(def->price, effect, rankScale);
        item->stat[2] = datGetEquipmentDefense(pcId, slot);
        break;
    }
    case FCL_SHOP_CAT_FOOTWEAR: {
        const FclShopArmorPricing *def = record;
        const FclShopEffectPricing *effect;
        f32 rankScale;
        s16 rankTable;
        s8 rank;
        item->effect = datGetEquipmentEffect(pcId, slot);
        effect = (const FclShopEffectPricing *)datGetEffectPricingRow(item->effect);
        item->kind = datGetEquipmentRank(pcId, slot);
        item->attrs = fclShopPackItemAttrs(def->categoryMask);
        rankTable = def->rankTable;
        rank = (s8)item->kind;
        rankScale = datGetRankScale(rankTable, rank);
        item->price = fclShopApplyEquipmentPrice(def->price, effect, rankScale);
        item->stat[3] = datGetEquipmentEvasion(pcId, slot);
        break;
    }
    case FCL_SHOP_CAT_ACCESSORY: {
        const FclShopAccessoryPricing *def = record;
        item->effect = datGetEquipmentEffect(pcId, slot);
        item->kind = 2;
        item->attrs = fclShopPackItemAttrs(def->categoryMask);
        item->price = def->price;
        item->stat[0] = def->stat[0];
        item->stat[1] = def->stat[2];
        item->stat[2] = def->stat[1];
        item->stat[3] = def->stat[3];
        item->stat[4] = def->stat[4];
        break;
    }
    case FCL_SHOP_CAT_ITEM: {
        const FclShopConsumableDef *def = record;
        K_Assert("fclShopMisc.c", 0x442);
        item->kind = 2;
        item->attrs = fclShopPackItemAttrs(def->categoryMask);
        item->price = def->price;
        break;
    }
    }
    return 1;
}
#pragma opt_common_subs reset
#pragma opt_propagation reset
#pragma pop

/* Build a FclShopItem for a consumable the hero owns (0 when none).
 * Zeroes the item; count = hero's stack (datGetItemCount); 0 returns 0, else id, attrs from the definition's
 * categoryMask, price and count. */
// FUN_003F2240
s32 fclShopMakeItemFromConsumable(FclShopItem *item, s32 itemId)
{
    s16 count;
    FclShopConsumableDef *def;

    K_ASSERT(item != 0, 0x450);
    memset(item, 0, 0x1c);
    count = datGetItemCount(PC_HERO, (short)itemId);
    if (count == 0) {
        return 0;
    }
    def = (FclShopConsumableDef *)datGetSkillCardRecord((long)(short)itemId);
    item->id = itemId;
    item->attrs = fclShopPackItemAttrs(def->categoryMask);
    item->price = def->price;
    item->count = count;
    return 1;
}

#pragma push
#pragma auto_inline on
static inline NmNode *FclShopFindRowNode(NmContext *owner, s16 id)
{
    NmNode *node;

    for (node = owner->list.head; node != NULL; node = node->next) {
        if (((FclShopListNode *)((FclShopListMeta *)node->obj)->data)->item.id == id) {
            return node;
        }
    }
    return NULL;
}
#pragma pop
/* measured: fclShopApplyStockDiscount edits 110 -> 17 with opt_loop_invariants on (the 0.25 / 0.3 / 0.5 factors and the clamp value are loaded before the discount loop); the row search is an inlined helper (7 edits without it). */
#pragma push
#pragma opt_loop_invariants on
/* Apply the discounted-stock price cuts (25%/30%/50%) to the buy list's rows. */
// Provisional name: which discount tiers the entry flags 2 / 4 select (30% / 50%) is read from the code only
// FUN_003F2320
u32 fclShopApplyStockDiscount(NmContext *owner, const FclShopStockRow *stock)
{
    FclShopListWork *work;
    const FclShopListEntry *entry;
    NmNode *node;
    FclShopListNode *row;
    s32 i;

    work = nmContextManager(owner)->work;
    work->flags |= FCL_LIST_WORK_DISCOUNT_APPLIED;
    entry = stock->entries;
    for (i = 0; i < stock->entryCount; i++) {
        s32 id = entry->id;

        if (id != 0 && (entry->flags & FCL_STOCK_ENTRY_SALE)) {
            node = FclShopFindRowNode(owner, id);
            if (node != NULL) {
                row = ((FclShopListMeta *)node->obj)->data;
                row->flags |= FCL_SHOP_ROW_ON_SALE;
                if (entry->flags & FCL_STOCK_ENTRY_SALE_50) {
                    row->flags |= FCL_SHOP_ROW_SALE_50;
                } else if (entry->flags & FCL_STOCK_ENTRY_SALE_30) {
                    row->flags |= FCL_SHOP_ROW_SALE_30;
                }
            }
        }
        entry++;
    }
    for (node = owner->list.head; node != NULL; node = node->next) {
        row = ((FclShopListMeta *)node->obj)->data;
        if (row->flags & FCL_SHOP_ROW_SALE_50) {
            row->item.price = (f32)row->item.price - (f32)row->item.price * 0.5f;
        } else if (row->flags & FCL_SHOP_ROW_SALE_30) {
            row->item.price = (f32)row->item.price - (f32)row->item.price * 0.3f;
        } else {
            row->item.price = (f32)row->item.price - (f32)row->item.price * 0.25f;
        }
        if (row->item.price < 0) {
            row->item.price = 1;
        }
    }
    fclShopRefreshRowStates(owner);
    return 0;
}
#pragma pop


static inline u32 fclShopGetOfferFlags(void)
{
    u32 mask = 0;
    u32 i;
    s32 flagId;

    for (i = 0; i < 8; i++) {
        flagId = sFclShopSubtypeFlagIds[i];
        if (flagId != -1) {
            if (datGetFlag(flagId) != 0) {
                mask = (mask | ((1 << i) & 0xffffU)) & 0xffffU;
                continue;
            }
        }
        if (i == 6 && datGetScenarioMode() != 0) {
            mask = (mask | ((1 << i) & 0xffffU)) & 0xffffU;
        }
    }
    return mask;
}

static inline void fclShopSetOfferFlags(u16 flags)
{
    u32 i;
    s32 flagId;

    for (i = 0; i < 8; i++) {
        if (i != 6 || datGetScenarioMode() == 0) {
            flagId = sFclShopSubtypeFlagIds[i];
            if (flagId != -1) {
                if ((flags & (1 << i)) != 0) {
                    datSetFlag(flagId, 1);
                } else {
                    datSetFlag(flagId, 0);
                }
            }
        }
    }
}

// FUN_003F2510
u32 fclShopReadOfferFlags(void)
{
    return fclShopGetOfferFlags();
}

/* The upper half of the counter key is the generation selected by the shop schedule. */
extern u16 gFclShopStockGeneration;

enum {
    FCL_STOCK_WEAPONS = 0x400,
    FCL_STOCK_ARMOR = 0x800,
    FCL_STOCK_PROBE = 0x1000,
    FCL_STOCK_SKIP_DUPLICATES = 0x2000,
    FCL_STOCK_HIGHLIGHT = 0x1,
    FCL_STOCK_IGNORE_LIMIT = 0x4000
};

/* Add the items of one stock row to the buy list (or only probe whether any would be added). */
// FUN_003F25E0
u32 fclShopAddStockRowItems(NmContext *owner, const FclShopStockRow *stock, u32 listFlags)
{
    const FclShopListEntry *entry;
    s32 allow;
    s32 kind;
    s32 index;
    u32 weapons;
    u32 armor;
    u32 check;
    u32 unique;
    u32 highlight;
    u32 unlimited;

    entry = stock->entries;
    index = 0;
    weapons = listFlags & FCL_STOCK_WEAPONS;
    armor = listFlags & FCL_STOCK_ARMOR;
    check = listFlags & FCL_STOCK_PROBE;
    unique = listFlags & FCL_STOCK_SKIP_DUPLICATES;
    highlight = listFlags & FCL_STOCK_HIGHLIGHT;
    unlimited = listFlags & FCL_STOCK_IGNORE_LIMIT;
    while (index < stock->entryCount) {
        s32 id = entry->id;
        if (id != 0) {
            const FclShopWeaponPricing *def;
            allow = 1;
            def = datGetItemRecord(id, &kind);
            if (weapons != 0 && kind != 0) {
                allow = 0;
            }
            if (armor != 0 && kind != 1 && kind != 2 && kind != 3) {
                allow = 0;
            }
            if (kind <= 0) {
                u32 subtype = (u8)fclShopPackItemAttrs(def->categoryMask);
                if (subtype != 6 || datGetScenarioMode() == 0) {
                    s16 flagId = sFclShopSubtypeFlagIds[subtype];
                    if (flagId != -1 && datGetFlag(flagId) == 0) {
                        allow = 0;
                    }
                }
            }
            if (entry->requiresFlag == 1 && datGetFlag(FLG_NEW_CYCLE_INITIALIZED) == 0) {
                allow = 0;
            }
            if (allow != 0) {
                if (check != 0) {
                    return 1;
                }
                if (unique != 0) {
                    s16 itemKey = id;
                    if (nmListFindNodeByKey(owner, &owner->list, itemKey) != NULL) {
                        allow = 0;
                    }
                }
            }
            if (allow != 0) {
                NmNode *node = nmCmdListAddItem(owner, owner->list.count + 1, sizeof(FclShopListNode), NULL);
                FclShopListNode *row;
                FclShopItem *item;
                s16 percent;
                s16 itemKey = id;
                node->key = itemKey;
                row = ((FclShopListMeta *)node->obj)->data;
                if (highlight != 0) {
                    row->flags |= FCL_SHOP_ROW_HIGHLIGHT;
                }
                if (unlimited == 0 && (entry->flags & FCL_STOCK_ENTRY_LIMITED) != 0) {
                    DatPairStoredKey key;
                    u16 generation = gFclShopStockGeneration;
                    key.parts.low = fclShopGetMode();
                    key.parts.high = generation;
                    if (datSetPairCounter(key, id, entry->limit)->remaining == 0) {
                        row->flags |= FCL_SHOP_ROW_LIMIT_REACHED;
                    }
                }
                fclShopMakeItemFromId(&row->item, id);
                item = &row->item;
                K_ASSERT(item != NULL && stock != NULL && entry != NULL, 0x45e);
                percent = entry->pricePercent;
                if (percent > 0) {
                    row->item.price = row->item.price * percent / 100;
                } else {
                    row->item.price = row->item.price * stock->pricePercent / 100;
                }
                fclShopRefreshRowState(owner, node);
            }
        }
        entry++;
        index++;
    }
    return 0;
}

/* Add the items of a catalogue/tier entry array to the buy list (or probe).
 * The same list building for a plain entry array (catalogue row or social link tier: entries, count, flags) with the
 * same filter bits, price percent and per-entry limit. */
// FUN_003F2940
u32 fclShopAddEntryListItems(NmContext *owner, const FclShopListEntry *stockEntries, s32 count, u32 flags)
{
    const FclShopListEntry *entries;
    s32 allow;
    s32 index;
    s32 kind;
    s32 weapons;
    s32 armor;
    s32 check;
    s32 unique;
    s32 highlight;
    s32 unlimited;

    entries = stockEntries;
    index = 0;
    weapons = flags & FCL_STOCK_WEAPONS;
    armor = flags & FCL_STOCK_ARMOR;
    check = flags & FCL_STOCK_PROBE;
    unique = flags & FCL_STOCK_SKIP_DUPLICATES;
    highlight = flags & FCL_STOCK_HIGHLIGHT;
    unlimited = flags & FCL_STOCK_IGNORE_LIMIT;
    while (index < count) {
        s32 id = entries->id;
        if (id != 0) {
            const FclShopWeaponPricing *def;
            allow = 1;
            def = datGetItemRecord(id, &kind);
            if (weapons != 0 && kind != 0) {
                allow = 0;
            }
            if (armor != 0 && kind != 1 && kind != FCL_SHOP_CAT_FOOTWEAR && kind != FCL_SHOP_CAT_ACCESSORY) {
                allow = 0;
            }
            if (kind <= 0) {
                u32 subtype = (u8)fclShopPackItemAttrs(def->categoryMask);
                if (subtype != 6 || datGetScenarioMode() == 0) {
                    s16 flag = sFclShopSubtypeFlagIds[subtype];
                    if (flag != -1 && datGetFlag(flag) == 0) {
                        allow = 0;
                    }
                }
            } else if (entries->requiresFlag != 1) {
                s32 category = datGetItemEquipMask(id);
                if (category == 0x80) {
                    s32 subtype = -1;
                    if (kind == 1 || kind == FCL_SHOP_CAT_FOOTWEAR) {
                        subtype = 6;
                    }
                    if (subtype != -1) {
                        s16 flag = sFclShopSubtypeFlagIds[(u8)subtype];
                        if (flag != -1 && datGetFlag(flag) == 0) {
                            allow = 0;
                        }
                    }
                } else if (category == 0x4000) {
                    s32 subtype = -1;
                    if (kind == 1 || kind == FCL_SHOP_CAT_FOOTWEAR) {
                        subtype = 7;
                    }
                    if (subtype != -1) {
                        s32 group = (u8)subtype;
                        if (group != 6 || datGetScenarioMode() == 0) {
                            s16 flag = sFclShopSubtypeFlagIds[group];
                            if (flag != -1 && datGetFlag(flag) == 0) {
                                allow = 0;
                            }
                        }
                    }
                }
            }
            if (allow != 0) {
                if (check != 0) {
                    return 1;
                }
                if (unique != 0) {
                    s16 itemKey = id;
                    if (nmListFindNodeByKey(owner, &owner->list, itemKey) != NULL) {
                        allow = 0;
                    }
                }
            }
            if (entries->requiresFlag == 1 && datGetFlag(FLG_NEW_CYCLE_INITIALIZED) == 0) {
                allow = 0;
            }
            if (allow != 0) {
                NmNode *node = nmCmdListAddItem(owner, owner->list.count + 1, sizeof(FclShopListNode), NULL);
                FclShopListNode *row;
                s16 itemKey = id;
                node->key = itemKey;
                row = ((FclShopListMeta *)node->obj)->data;
                row->flags |= flags;
                if (highlight != 0) {
                    row->flags |= FCL_SHOP_ROW_HIGHLIGHT;
                }
                if (unlimited == 0 && (entries->flags & FCL_STOCK_ENTRY_LIMITED) != 0) {
                    DatPairStoredKey key;
                    u16 generation = gFclShopStockGeneration;
                    key.parts.low = fclShopGetMode();
                    key.parts.high = generation;
                    if (datSetPairCounter(key, id, entries->limit)->remaining == 0) {
                        row->flags |= FCL_SHOP_ROW_LIMIT_REACHED;
                    }
                }
                fclShopMakeItemFromId(&row->item, id);
                fclShopRefreshRowState(owner, node);
            }
        }
        entries++;
        index++;
    }
    return 0;
}

// FUN_003F2D60
u32 fclShopRefreshRowStates(FclShopListOwner *owner)
{
    FclShopListLink *link;

    for (link = owner->list.head; link != NULL; link = link->next) {
        fclShopRefreshRowState(owner, link);
    }
    return 0;
}

/* Recompute one buy-list row's owned count and its disabled / sold-out flags.
 * Recounts the owned amount (clamps flag 0x10 'disabled' at 99 owned or when datGetMoney() < price) and sets 0x20
 * when the shop stock history says the item is sold out (datGetPairCounter == 0), which also disables the row. */
// FUN_003F2DC0
u32 fclShopRefreshRowState(FclShopListOwner *owner, FclShopListLink *link)
{
    FclShopListNode *entry = ((FclShopListMeta *)link->obj)->data;
    s16 itemId;
    s16 count;
    u32 price;
    u32 flags;
    s32 category;
    DatPairKey key;

    entry->flags &= ~FCL_SHOP_ROW_DIM;
    itemId = entry->item.id;
    category = -1;
    count = fclShopCountStockByKind(itemId, &category);
    entry->item.count = count;
    if (entry->item.count >= 99) {
        entry->flags |= FCL_SHOP_ROW_DIM;
    }
    price = (u32)entry->item.price;
    if (datGetMoney() < price) {
        entry->flags |= FCL_SHOP_ROW_DIM;
    }
    key.low = fclShopGetMode();
    key.high = 0;
    if (datGetPairCounter(key, entry->item.id) == 0) {
        entry->flags |= FCL_SHOP_ROW_LIMIT_REACHED;
    }
    flags = entry->flags;
    if ((flags & FCL_SHOP_ROW_LIMIT_REACHED) != 0) {
        entry->flags = flags | FCL_SHOP_ROW_DIM;
    }
    return 0;
}

// W212: narrowing the maintained result to short measured nd187 -> nd227 and 416/432 -> 444/432; rejected as over-window.
/* measured: 003F2F70 nd 13 -> 0; preserve the catalogue and stock query lifetimes. */
#pragma push
#pragma opt_lifetimes on
static inline FclShopStockRow *fclShopNextStock(FclShopStockList *list, s32 *cursor)
{
    FclShopStockRow *stock = fclShopFindStockRow(list, 0, cursor);
    if (stock != NULL) {
        (*cursor)++;
        return stock;
    }
    return NULL;
}

/* True when the shop currently has anything the player could buy (for the menu entry state). */
// Provisional name: run: returns 1 in all 13 calls (police with probe options 1 and 2, the accessory / pharmacy / antique shops with probe 1 / 2); no shop with an empty BUY list was reached, and the mapping of the probe options 0 / 1 / 2 to the BUY row kinds was not exercised
// FUN_003F2F70
u32 fclShopHasBuyableItems(NmContext *owner, s32 shopIndex, u32 options)
{
    u32 flags = 0;
    FclShopEntry *shop;
    FclShopListWork *work;
    FclShopStockRow *stock;
    s32 index;
    u32 queryFlags;
    u32 timedStockFlags;
    FclShopCatalogRow *catalog;
    s32 count;

    if ((options & 1) != 0) {
        flags |= FCL_STOCK_WEAPONS;
    }
    if ((options & 2) != 0) {
        flags |= FCL_STOCK_ARMOR;
    }
    shop = fclShopGetEntry(shopIndex);
    work = nmContextManager(owner)->work;
    work->shopMode = shopIndex;
    work->listKind = shopIndex;
    stock = fclShopFindStockRow(&shop->regularStock, 1, NULL);
    if (stock == NULL) {
        stock = fclShopFindStockRow(&shop->regularStock, 0, NULL);
    }
    if (stock != NULL) {
        queryFlags = flags | FCL_STOCK_PROBE;
        if (fclShopAddStockRowItems(owner, stock, queryFlags) != 0) {
            return 1;
        }
    }
    index = 0;
    queryFlags = flags | FCL_STOCK_PROBE;
    while ((catalog = fclShopNextCatalog(shop, &index)) != NULL) {
        s32 level = catalog->minLevel;
        if (level > (u8)datGetLevel(PC_HERO)) {
            break;
        }
        {
            u32 empty = fclShopAddEntryListItems(owner, catalog->entries, catalog->itemCount, queryFlags) ? 0 : 1;
            if (empty != 0) {
                continue;
            }
        }
        return 1;
    }
    index = 0;
    timedStockFlags = flags | (FCL_STOCK_PROBE | FCL_STOCK_HIGHLIGHT);
    while ((stock = fclShopNextStock(&shop->stock[1], &index)) != NULL) {
        {
            u32 empty = fclShopAddStockRowItems(owner, stock, timedStockFlags) ? 0 : 1;
            if (empty != 0) {
                continue;
            }
        }
        return 1;
    }
    count = fclShopGetSocialLinkLevel(shopIndex);
    for (index = 1; index <= count; index++) {
        FclShopTier *tier = &shop->data->tier[index];
        if (tier != NULL && fclShopAddEntryListItems(owner, tier->entries, tier->itemCount, queryFlags) != 0) {
            return 1;
        }
    }
    return 0;
}
#pragma opt_lifetimes reset
#pragma pop

/* Sort comparator of the shop item rows (category, then stat or price).
 * Orders rows by attrs & 0xff, then by the stat selected by (attrs & 0xf00) >> 8 (attack, defence, evasion, or
 * 0x98967f - price). */
// FUN_003f3280
s32 fclShopCompareListRows(const void *leftEntry, const void *rightEntry)
{
    FclShopListLink *const *linkA = (FclShopListLink *const *)leftEntry;
    FclShopListLink *const *linkB = (FclShopListLink *const *)rightEntry;
  FclShopListNode *nodeA;
  FclShopListNode *nodeB;
  s32 result;
  s32 keyA;
  s32 keyB;
  s32 attrsA;
  s32 attrsB;

  nodeA = (FclShopListNode *)((FclShopListMeta *)(*linkA)->obj)->data;
  nodeB = (FclShopListNode *)((FclShopListMeta *)(*linkB)->obj)->data;
  attrsB = nodeB->item.attrs;
  attrsA = nodeA->item.attrs;
  result = (attrsA & FCL_SHOP_ATTR_KIND_MASK) - (attrsB & FCL_SHOP_ATTR_KIND_MASK);
  if (result == 0) {
    switch ((attrsB & FCL_SHOP_ATTR_CATEGORY_MASK) >> 8) {
    case FCL_SHOP_CAT_WEAPON:
      keyB = nodeB->item.stat[0];
      break;
    case FCL_SHOP_CAT_ARMOR:
      keyB = nodeB->item.stat[2];
      break;
    case FCL_SHOP_CAT_FOOTWEAR:
      keyB = nodeB->item.stat[3];
      break;
    case FCL_SHOP_CAT_ITEM:
      keyB = 0x98967f - nodeB->item.price;
      break;
    default:
      keyB = 0;
      break;
    }
    switch ((attrsA & FCL_SHOP_ATTR_CATEGORY_MASK) >> 8) {
    case FCL_SHOP_CAT_WEAPON:
      keyA = nodeA->item.stat[0];
      break;
    case FCL_SHOP_CAT_ARMOR:
      keyA = nodeA->item.stat[2];
      break;
    case FCL_SHOP_CAT_FOOTWEAR:
      keyA = nodeA->item.stat[3];
      break;
    case FCL_SHOP_CAT_ITEM:
      keyA = 0x98967f - nodeA->item.price;
      break;
    default:
      keyA = 0;
      break;
    }
    result = keyB - keyA;
    if (result == 0) {
      result = nodeB->item.id - nodeA->item.id;
    }
  }
  return result;
}

// Retail sibling begins at 0x3f3280; comparator body reconstructed from 0x3f3280-0x3f33c8.
/* measured: fclShopCreateBuyList edits 111 -> 64 by declaration order (358/358 instructions), 19 with one shared scan cursor, 11 with opt_loop_invariants and opt_lifetimes on (the tier loop's bound and the cursor webs; 14 and 16 with either alone); the final body (three cursors, the generic catalogue step) is 0, 5 without opt_loop_invariants, 3 without opt_lifetimes. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* BUY list: 0x58 extra work bytes, five visible rows (four at the school store), pitch 26. The first stock
 * scan reads firstIndex uninitialized; only the fallback starts at 0. Catalog and secondary stock OR 0x100
 * and 0x200 respectively into gFclShopStockGeneration. Link tiers (0x300) apply only to shops 0, 4 and 8,
 * never the pharmacy. FCL_STOCK_SKIP_DUPLICATES (0x2000) skips listed items. Sorting renumbers item keys
 * from 1. */
// FUN_003F33D0
NmContext *fclShopCreateBuyList(s32 shopMode, u32 options)
{
    // Three cursors, retail's three slots: the stock and tier scans share `index` (0x13C, its address reaches fclShopFindStockRow through
    // the stock step), the first-stock lookup has `firstIndex` (0x138), the catalogue scan `catalogIndex` (0x134, kept in memory by
    // the catalogue step's generic cursor).
    // With options bit 2 the retail result is the 0/1 of fclShopHasNewRows (g_data_2.c tests it against NULL), hence the cast.
    NmContext *owner;
    u32 flags = 0;
    FclShopEntry *shop;
    s32 rows = 5;
    FclShopListWork *work;
    FclShopStockRow *stock;
    FclShopCatalogRow *catalog;
    s32 index;
    s32 firstIndex;
    s32 catalogIndex;
    s32 count;
    u32 queryFlags;
    NmContext *other;

    if (shopMode == FCL_SHOP_SCHOOL_STORE) {
        rows = 4;
    }
    if ((options & FCL_BUY_OPTION_WEAPONS) != 0) {
        flags |= FCL_STOCK_WEAPONS;
    }
    if ((options & FCL_BUY_OPTION_ARMOR) != 0) {
        flags |= FCL_STOCK_ARMOR;
    }
    shop = fclShopGetEntry(shopMode);
    owner = nmCmdListCreate(0, 0x58, rows, 0x1a);
    work = nmContextManager(owner)->work;
    work->shopMode = shopMode;
    work->listKind = shopMode;
    stock = fclShopFindStockRow(&shop->regularStock, 1, &firstIndex);
    if (stock == NULL) {
        firstIndex = 0;
        stock = fclShopFindStockRow(&shop->regularStock, 0, &firstIndex);
    }
    if (stock != NULL) {
        gFclShopStockGeneration = (u8)firstIndex;
        fclShopAddStockRowItems(owner, stock, flags | FCL_STOCK_SKIP_DUPLICATES);
    }
    catalogIndex = 0;
    queryFlags = flags | FCL_STOCK_SKIP_DUPLICATES;
    while ((catalog = fclShopNextCatalog(shop, &catalogIndex)) != NULL) {
        s32 level = catalog->minLevel;

        if (level > (u8)datGetLevel(PC_HERO)) {
            break;
        }
        gFclShopStockGeneration = (u8)catalogIndex | 0x100;
        fclShopAddEntryListItems(owner, catalog->entries, catalog->itemCount, queryFlags);
    }
    index = 0;
    while ((stock = fclShopNextStock(&shop->stock[1], &index)) != NULL) {
        gFclShopStockGeneration = (u8)index | 0x200;
        fclShopAddStockRowItems(owner, stock, flags | (FCL_STOCK_SKIP_DUPLICATES | FCL_STOCK_HIGHLIGHT));
    }
    count = fclShopGetSocialLinkLevel(shopMode);
    for (index = 1; index <= count; index++) {
        FclShopTier *tier = &shop->data->tier[index];

        if (tier != NULL) {
            gFclShopStockGeneration = (index & 0xff) | 0x300;
            fclShopAddEntryListItems(owner, tier->entries, tier->itemCount, queryFlags);
        }
    }
    stock = fclShopFindStockRow(&shop->stock[0], 1, NULL);
    if (stock == NULL) {
        stock = fclShopFindStockRow(&shop->stock[0], 0, NULL);
    }
    if (stock != NULL) {
        fclShopApplyStockDiscount(owner, stock);
    }
    if (shopMode != FCL_SHOP_SCHOOL_STORE) {
        if ((options & FCL_BUY_OPTION_CHECK_NEW_ROWS) != 0) {
            NmContext *result = NULL;

            if ((other = fclShopCreateStockSnapshotList(shopMode, 1, options)) != NULL) {
                result = (NmContext *)fclShopHasNewRows(owner, other);
                nmCmdListDestroy(other);
            }
            nmCmdListDestroy(owner);
            return result;
        }
        datRefreshShopStock(shopMode);
        if ((other = fclShopCreateLastVisitList(shopMode, options)) != NULL) {
            fclShopMarkNewRows(owner, other);
            nmCmdListDestroy(other);
        }
    }
    nmCmdListSortItems(owner, fclShopCompareListRows, 0);
    nmCmdListRequestOpen(owner);
    {
        NmUpdateCallback update[8] = {fclShopListUpdateWeapon, fclShopListUpdateAccessory, fclShopListUpdateDrugstore,
                                fclShopListUpdateCompany, fclShopListUpdateAntique, fclShopListUpdateAccessory,
                                fclShopListUpdateAccessory, fclShopListUpdateAccessory};
        NmDrawCallback panel[8] = {fclShopListDrawPanelWeapon, fclShopListDrawPanelAccessory, fclShopListDrawPanelDrugstore,
                               fclShopListDrawPanelCompany, fclShopListDrawPanelAntique, fclShopListDrawPanelAccessory,
                               fclShopListDrawPanelAccessory, fclShopListDrawPanelAccessory};
        NmItemCallback draw[8] = {fclShopListDrawRowWeapon, fclShopListDrawRowAccessory, fclShopListDrawRowDrugstore,
                              fclShopListDrawRowCompany, fclShopListDrawRowAntique, fclShopListDrawRowDefault,
                              fclShopListDrawRowDefault, fclShopListDrawRowDefault};
        s32 positions[8][2] = {{42, 80}, {42, 80}, {42, 80}, {42, 58}, {57, 67}, {22, 67}, {22, 67}, {22, 67}};

        nmCmdListSetUpdateCallback(owner, update[shopMode]);
        nmCmdListSetDrawCallback(owner, panel[shopMode]);
        nmCmdListSetItemCallback(owner, draw[shopMode]);
        nmCmdListSetPosition(owner, positions[shopMode][0], positions[shopMode][1]);
    }
    if (shopMode == FCL_SHOP_ANTIQUES) {
        nmContextManager(owner)->fadeInFrames = 10;
    } else {
        nmContextManager(owner)->fadeInFrames = 20;
    }
    nmContextManager(owner)->fadeOutFrames = 10;
    return owner;
}
#pragma pop

// Provisional name: what the history / last-visit date stamp is for is inferred from the call flow
// FUN_003F3970
NmContext *fclShopCreateLastVisitList(s32 title, u32 flags)
{
    return fclShopCreateStockSnapshotList(title, 0, flags);
}

/* measured: fclShopCreateStockSnapshotList edits 59 -> 37 by declaration order; opt_loop_invariants on keeps the u16 offer-flag operand out of the loop as in 003ff150; the final body is 0, 14 without it. */
#pragma push
#pragma opt_loop_invariants on
// Provisional name: what the history / last-visit date stamp is for is inferred from the call flow
// FUN_003F39A0
NmContext *fclShopCreateStockSnapshotList(s32 title, s32 alt, u32 options)
{
    // The catalogue cursor stays in memory (sp+0x7C, shared with the tier counter) through the catalogue step's generic cursor;
    // retail reads the offer rank once into `count` before the tier loop (lbu 0x71 into $s1).
    NmContext *owner;
    u32 queryFlags;
    u32 saved;
    FclShopEntry *shop;
    u32 flags = 0;
    FclShopStockRow *stock;
    s32 index;
    FclShopStockResult date;
    FclShopCatalogRow *catalog;
    s32 count;

    if (alt == 0) {
        datGetShopStockPrevious(title, &date);
    } else {
        datGetShopStockResult(title, 0, &date);
    }
    saved = fclShopGetOfferFlags();
    fclShopSetOfferFlags(date.value);
    if ((options & 1) != 0) {
        flags |= FCL_STOCK_WEAPONS;
    }
    if ((options & 2) != 0) {
        flags |= FCL_STOCK_ARMOR;
    }
    shop = fclShopGetEntry(title);
    owner = nmCmdListCreate(0, 0x58, 5, 0x1a);
    if (shop->regularStock.count <= date.result) {
        stock = NULL;
    } else {
        stock = &shop->regularStock.row[date.result];
    }
    if (stock != NULL) {
        fclShopAddStockRowItems(owner, stock, flags | (FCL_STOCK_SKIP_DUPLICATES | FCL_STOCK_IGNORE_LIMIT));
    }
    index = 0;
    queryFlags = flags | (FCL_STOCK_SKIP_DUPLICATES | FCL_STOCK_IGNORE_LIMIT);
    while ((catalog = fclShopNextCatalog(shop, &index)) != NULL) {
        if (index > date.count) {
            break;
        }
        fclShopAddEntryListItems(owner, catalog->entries, catalog->itemCount, queryFlags);
    }
    count = date.kind;
    for (index = 1; index <= count; index++) {
        FclShopTier *tier = &shop->data->tier[index];

        if (tier != NULL) {
            fclShopAddEntryListItems(owner, tier->entries, tier->itemCount, queryFlags);
        }
    }
    fclShopSetOfferFlags((u16)saved);
    return owner;
}
#pragma opt_loop_invariants reset
#pragma pop


// FUN_003F3DC0
void fclShopMarkNewRows(NmContext *owner, NmContext *nmlist)
{
    FclShopListLink *link;
    FclShopListNode *node;
    NmNode *found;

    for (link = owner->list.head; link != NULL; link = link->next) {
        node = ((FclShopListMeta *)link->obj)->data;
        if ((found = nmListFindNodeByKey(nmlist, &nmlist->list, node->item.id)) != 0) {
            nmListRemoveAndFreeNode(nmlist, &nmlist->list, found);
        } else {
            node->flags |= FCL_SHOP_ROW_NEW;
        }
    }
}

// FUN_003F3E60
u32 fclShopHasNewRows(NmContext *owner, NmContext *nmlist)
{
    FclShopListLink *link = owner->list.head;

    while (link != NULL) {
        FclShopListNode *node = ((FclShopListMeta *)link->obj)->data;
        NmNode *found = nmListFindNodeByKey(nmlist, &nmlist->list, node->item.id);

        if (found != 0) {
            nmListRemoveAndFreeNode(nmlist, &nmlist->list, found);
        } else {
            return 1;
        }
        link = link->next;
    }
    return 0;
}

// FUN_003F3F00
u32 fclShopBuyListStep(FclShopListOwner *task)
{
    u32 result = fclShopListUpdateIsClosed(task);

    if (nmCmdListGetMovedDown(task) != 0 || nmCmdListGetMovedUp(task) != 0) {
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
    }
    if (nmCmdListWasPagedDown(task) != 0 || nmCmdListWasPagedUp(task) != 0) {
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_PAGE);
    }
    return result;
}

/* Draw callback of the police-box (weapon) BUY and SELL lists: backdrop and stat panels.
 * Weapon panel: backdrop, stat panel fclShopDrawWeaponStats, equipment stat panel fclShopDrawEquipCompare (draws four slots' equipment ids
 * and stat numbers). */
// FUN_003F3FC0
void fclShopListDrawPanelWeapon(s32 x, s32 y, u32 alpha, void* context)
{
    NmContext * owner = context;
    s32 panelAlpha = 0;
    NmNode *selected = owner->list.cursor;
    FclShopSlideWork *work = nmContextManager(owner)->work;

    x += work->pose.x;
    y += work->pose.y;
    switch (nmCmdListGetDisplayState(owner)) {
    case NMCMD_DISPLAY_FADING_IN:
        panelAlpha = 255;
        break;
    case NMCMD_DISPLAY_FADING_OUT:
        panelAlpha = alpha;
        break;
    case NMCMD_DISPLAY_SHOWN:
        panelAlpha = 255;
        break;
    }
    if (panelAlpha != 0) {
        s32 sliderX;
        s32 sliderY;
        s32 sliderAlpha;
        f32 scale;
        s32 scroll;
        s32 headerAlpha = panelAlpha * work->panelAlpha / 255;

        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, 1);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 0);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void *)0x3200d);
        fclDrawTexturedRect(work->panelX + 0x89, 0x1e, 0.0f, 0x70, 0x22, 0, 1);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, 0);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 1);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void *)0x7000d);
        fclDrawPackSprite(0, 0, 1.0f, headerAlpha, 0x23, 0);
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void *)0x44);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void *)0x717fb);
        fclDrawPackSprite(work->panelX, work->panelY, 0.0f, panelAlpha, 0x24, 0);
        sliderX = x;
        sliderY = y;
        sliderX += work->tiltOffsetX;
        sliderY += work->tilt;
        sliderAlpha = panelAlpha * work->scaleAlpha / 255;
        scale = work->scale;
        scroll = nmContextManager(owner)->scroll.topPos;
        {
            s32 trackX = sliderX - 0x15;
            s32 trackY = sliderY - 1;
            f32 depth = 0.0f;
            fclDrawPackSpriteEx(trackX, trackY, depth, sliderAlpha, 0x26, 0, 0, 0, depth, 1.0f, scale);
        }
        {
            s32 knobX = sliderX - 0x13;
            s32 knobY = sliderY + 3 + scroll * 0x68 / 65535;
            f32 depth = 0.0f;
            fclDrawPackSpriteEx(knobX, knobY, depth, sliderAlpha, 0x27, 0, 0, 0, depth, 1.0f, scale);
        }
    }
    fclShopDrawOwnedCount(x - 0x15, y + 0x8b, alpha, owner, selected);
    if (work->mode == -1) {
        fclShopDrawWeaponStats(0x161, 0xe0, alpha, owner, selected);
        fclShopDrawItemDescription(0x161, 0x130, alpha, owner, selected);
        return;
    }
    fclShopDrawEquipCompare(0x15d, 0xe0, alpha, owner, selected);
    fclShopDrawItemDescription(0x161, 0x133, alpha, owner, selected);
}

/* Draw callback of the accessory-shop BUY and SELL lists: backdrop and stat panel.
 * Accessory panel with fclShopDrawAccessoryStats. */
// FUN_003F4350
void fclShopListDrawPanelAccessory(s32 x, s32 y, u32 alpha, void* context)
{
    NmContext * owner = context;
    s32 panelAlpha = 0;
    NmNode *selected = owner->list.cursor;
    FclShopSlideWork *work = nmContextManager(owner)->work;

    x += work->pose.x;
    y += work->pose.y;
    switch (nmCmdListGetDisplayState(owner)) {
    case NMCMD_DISPLAY_FADING_IN:
        panelAlpha = 255;
        break;
    case NMCMD_DISPLAY_FADING_OUT:
        panelAlpha = alpha;
        break;
    case NMCMD_DISPLAY_SHOWN:
        panelAlpha = 255;
        break;
    }
    if (panelAlpha != 0) {
        s32 sliderX;
        s32 sliderY;
        s32 sliderAlpha;
        f32 scale;
        s32 scroll;

        fclDrawPackSprite(x + work->panelX, y + work->panelY, 0.0f, panelAlpha * work->panelAlpha / 255, 0x22, 0);
        sliderX = x;
        sliderY = y;
        sliderX += work->tiltOffsetX;
        sliderY += work->tilt;
        sliderAlpha = panelAlpha * work->scaleAlpha / 255;
        scale = work->scale;
        scroll = nmContextManager(owner)->scroll.topPos;
        {
            s32 trackX = sliderX - 0x15;
            s32 trackY = sliderY - 0xb;
            f32 depth = 0.0f;
            fclDrawPackSpriteEx(trackX, trackY, depth, sliderAlpha, 0x24, 0, 0, 0, depth, 1.0f, scale);
        }
        {
            s32 knobX = sliderX - 0x13;
            s32 knobY = sliderY + 4 + scroll * 0x68 / 65535;
            f32 depth = 0.0f;
            fclDrawPackSpriteEx(knobX, knobY, depth, sliderAlpha, 0x25, 0, 0, 0, depth, 1.0f, scale);
        }
    }
    fclShopDrawOwnedCount(x - 0x15, y + 0x8b, alpha, owner, selected);
    if (work->mode == -1) {
        fclShopDrawAccessoryStats(0x15a, 0xe6, alpha, owner, selected);
        fclShopDrawItemDescription(0x15b, 0x134, alpha, owner, selected);
        return;
    }
    fclShopDrawItemDescription(x + 1, y + 0xac, alpha, owner, selected);
}

/* Pharmacy BUY/SELL: pack entries 0x26..0x29 select outputs 121..124 of set 0 (i_shopdrk_02.spr), with
 * offsets (-22, -34), (373, 1), (0, 0), (0, 0). Draw 0x26 at (x + panelX, y + panelY); 0x27 is the
 * cursorSprite in fclShopListDrawRowDrugstore. From the slider origin (x + tiltOffsetX, y + tilt), draw
 * 0x28 at (-21, -11) and 0x29 at (-19, 4 + topPos * 104 / 65535), both with Y scale work->scale. At
 * positions[2] = (42, 80), 104 = (5 rows - 1) * pitch 26. */
// FUN_003F45E0
void fclShopListDrawPanelDrugstore(s32 x, s32 y, u32 alpha, void* context)
{
    NmContext * owner = context;
    s32 panelAlpha = 0;
    NmNode *selected = owner->list.cursor;
    FclShopSlideWork *work = nmContextManager(owner)->work;

    x += work->pose.x;
    y += work->pose.y;
    switch (nmCmdListGetDisplayState(owner)) {
    case NMCMD_DISPLAY_FADING_IN:
        panelAlpha = 255;
        break;
    case NMCMD_DISPLAY_FADING_OUT:
        panelAlpha = alpha;
        break;
    case NMCMD_DISPLAY_SHOWN:
        panelAlpha = 255;
        break;
    }
    if (panelAlpha != 0) {
        s32 sliderX;
        s32 sliderY;
        s32 sliderAlpha;
        f32 scale;
        s32 scroll;

        fclDrawPackSprite(x + work->panelX, y + work->panelY, 0.0f, panelAlpha * work->panelAlpha / 255, 0x26, 0);
        sliderX = x;
        sliderY = y;
        sliderX += work->tiltOffsetX;
        sliderY += work->tilt;
        sliderAlpha = panelAlpha * work->scaleAlpha / 255;
        scale = work->scale;
        scroll = nmContextManager(owner)->scroll.topPos;
        {
            s32 trackX = sliderX - 0x15;
            s32 trackY = sliderY - 0xb;
            f32 depth = 0.0f;
            fclDrawPackSpriteEx(trackX, trackY, depth, sliderAlpha, 0x28, 0, 0, 0, depth, 1.0f, scale);
        }
        {
            s32 knobX = sliderX - 0x13;
            s32 knobY = sliderY + 4 + scroll * 0x68 / 65535;
            f32 depth = 0.0f;
            fclDrawPackSpriteEx(knobX, knobY, depth, sliderAlpha, 0x29, 0, 0, 0, depth, 1.0f, scale);
        }
    }
    fclShopDrawOwnedCount(x - 0x15, y + 0x8b, alpha, owner, selected);
    if (work->mode == -1) {
        fclShopDrawDrugstoreEffects(0x47, 0x104, alpha, owner, selected);
        fclShopDrawItemDescription(0x48, 0x150, alpha, owner, selected);
        return;
    }
    fclShopDrawItemDescription(x + 1, y + 0xaf, alpha, owner, selected);
}

/* Draw callback of the company shop BUY and SELL lists. */
// FUN_003F4870
void fclShopListDrawPanelCompany(s32 x, s32 y, u32 alpha, void* context)
{
    NmContext * owner = context;
    s32 panelAlpha = 0;
    NmNode *selected = owner->list.cursor;
    FclShopSlideWork *work = nmContextManager(owner)->work;

    x += work->pose.x;
    y += work->pose.y;
    switch (nmCmdListGetDisplayState(owner)) {
    case NMCMD_DISPLAY_FADING_IN:
        panelAlpha = 255;
        break;
    case NMCMD_DISPLAY_FADING_OUT:
        panelAlpha = alpha;
        break;
    case NMCMD_DISPLAY_SHOWN:
        panelAlpha = 255;
        break;
    }
    if (panelAlpha != 0) {
        s32 sliderX;
        s32 sliderY;
        s32 sliderAlpha;
        f32 scale;
        s32 scroll;

        fclDrawPackSprite(x + work->panelX, y + work->panelY, 0.0f, panelAlpha * work->panelAlpha / 255, 0x16, 0);
        sliderX = x;
        sliderY = y;
        sliderX += work->tiltOffsetX;
        sliderY += work->tilt;
        sliderAlpha = panelAlpha * work->scaleAlpha / 255;
        scale = work->scale;
        scroll = nmContextManager(owner)->scroll.topPos;
        {
            s32 trackX = sliderX - 0x15;
            s32 trackY = sliderY - 1;
            f32 depth = 0.0f;
            fclDrawPackSpriteEx(trackX, trackY, depth, sliderAlpha, 0x18, 0, 0, 0, depth, 1.0f, scale);
        }
        {
            s32 knobX = sliderX - 0x13;
            s32 knobY = sliderY + scroll * 0x56 / 65535;
            f32 depth = 0.0f;
            fclDrawPackSpriteEx(knobX, knobY, depth, sliderAlpha, 0x19, 0, 0, 0, depth, 1.0f, scale);
        }
    }
    fclShopDrawOwnedCount(x - 0x1a, y + 0x7d, alpha, owner, selected);
    fclShopDrawItemDescription(x - 0x16, y + 0x9d, alpha, owner, selected);
}

/* Draws the frame pieces of the antique-shop list panel in one of five styles.
 * Draws the frame sprite pieces of the antique-shop list panel chosen by `style` 0..4
 * ({0xcf,0xd0,0xd5,0xd6,0xd2,0xd3,0xd4} for 0/1, {0x6c..0x80} for 2, {0x9d,0x9e}, {0xc1,0xc2,0xcc,0xcd}) at the panel
 * pose scaled by gFclShopPanelAlphaScale; called by fclShopListDrawPanelAntique. */
// Provisional name: which sub-screen picks style 0..4 is unconfirmed
// FUN_003F4A90
s32 fclShopDrawAntiquePanelFrame(s32 x, s32 y, s32 alpha, s32 style, NmContext *unused, const FclShopPanelPose *pose)
{
    s32 opacity;
    f32 faded;

    x += pose->x;
    y += pose->y;
    faded = gFclShopPanelAlphaScale * (f32)alpha;
    opacity = (s32)(faded * (f32)pose->alpha / 255.0f);
    switch (style) {
    case 0:
    case 1:
        fclDrawPackSprite(x, y, 0.0f, opacity, 0xcf, 0);
        fclDrawPackSprite(x, y, 0.0f, opacity, 0xd0, 0);
        fclDrawPackSprite(x, y, 0.0f, opacity, 0xd5, 0);
        fclDrawPackSprite(x, y, 0.0f, opacity, 0xd6, 0);
        fclDrawPackSprite(x, y, 0.0f, opacity, 0xd2, 0);
        fclDrawPackSprite(x, y, 0.0f, opacity, 0xd3, 0);
        fclDrawPackSprite(x, y, 0.0f, opacity, 0xd4, 0);
        break;
    case FCL_ANTIQUE_FRAME_FUSION_BASE:
        fclDrawPackSprite(x, y, 0.0f, opacity, 0x6c, 0);
        fclDrawPackSprite(x, y, 0.0f, opacity, 0x6d, 0);
        fclDrawPackSprite(x, y, 0.0f, opacity, 0x72, 0);
        fclDrawPackSprite(x, y, 0.0f, opacity, 0x73, 0);
        fclDrawPackSprite(x, y, 0.0f, opacity, 0x7f, 0);
        fclDrawPackSprite(x, y, 0.0f, opacity, 0x80, 0);
        break;
    case FCL_ANTIQUE_FRAME_FUSION_PERSONAS:
        fclDrawPackSprite(x, y, 0.0f, opacity, 0x9d, 0);
        fclDrawPackSprite(x, y, 0.0f, opacity, 0x9e, 0);
        break;
    case FCL_ANTIQUE_FRAME_DEFAULT:
    default:
        fclDrawPackSprite(x, y, 0.0f, opacity, 0xc1, 0);
        fclDrawPackSprite(x, y, 0.0f, opacity, 0xc2, 0);
        fclDrawPackSprite(x, y, 0.0f, opacity, 0xcc, 0);
        fclDrawPackSprite(x, y, 0.0f, opacity, 0xcd, 0);
        break;
    }
    return 0;
}

enum { FCL_SCROLL_BAR, FCL_SCROLL_THUMB, FCL_SCROLL_HEIGHT };

/* Measured: nd 178 -> 0. Keep the opacity, sprite and float scale
 * setup in retail order; the shared Y local spans disjoint draw arms. */
#pragma push
#pragma opt_propagation off
#pragma opt_pulloutconstants off
/* Draw callback of the antique-shop lists: backdrop, material and result panels.
 * Panel with the material rows fclShopDrawMaterialRows and the fusion info fclShopDrawAntiqueItemStats. */
// FUN_003F4DE0
void fclShopListDrawPanelAntique(s32 x, s32 y, u32 alpha, void* context)
{
    NmContext * owner = context;
    s32 panelAlpha;
    s32 barY;
    NmNode *selected;
    FclShopSlideWork *work;
    FclShopPanelPose *pose;

    panelAlpha = 0;
    selected = owner->list.cursor;
    work = nmContextManager(owner)->work;
    pose = &work->pose;
    x += work->pose.x;
    y += work->pose.y;
    switch (nmCmdListGetDisplayState(owner)) {
    case NMCMD_DISPLAY_FADING_IN:
        panelAlpha = 255;
        break;
    case NMCMD_DISPLAY_FADING_OUT:
        panelAlpha = alpha;
        break;
    case NMCMD_DISPLAY_SHOWN:
        panelAlpha = 255;
        break;
    }
    switch (work->mode) {
    case FCL_SPECIAL_LIST_TRADE_DEFAULT: {
        s32 barX;
        f32 scale;
        s32 position;
        fclShopDrawAntiquePanelFrame(x, y, panelAlpha, 0, owner, pose);
        {
            s32 styles[5][3] = {
                { 209, 113, 104 }, { 209, 113, 104 }, { 112, 113, 158 },
                { 131, 132, 158 }, { 195, 113, 104 }
            };
            barX = x + work->tiltOffsetX;
            barY = y + work->tilt;
            panelAlpha = panelAlpha * work->scaleAlpha / 255;
            scale = work->scale;
            position = nmContextManager(owner)->scroll.topPos;
            {
                f32 depth = 0.0f;
                u8 opacity = panelAlpha;
                s32 sprite = styles[0][FCL_SCROLL_BAR];
                fclDrawPackSpriteEx(barX, barY, depth, opacity, sprite, 0, 0, 0, depth, 1.0f, scale);
            }
            {
                s32 thumbY = barY + styles[0][FCL_SCROLL_HEIGHT] * position / 65535;
                f32 depth = 0.0f;
                u8 opacity = panelAlpha;
                s32 sprite = styles[0][FCL_SCROLL_THUMB];
                fclDrawPackSpriteEx(barX, thumbY, depth, opacity, sprite, 0, 0, 0, depth, 1.0f, scale);
            }
            fclShopDrawMaterialRows(0x7a, 0xff, pose->alpha, owner, selected);
            fclShopDrawItemDescription(x + 0x11d, y + 0x5e, alpha, owner, selected);
            fclShopDrawOwnedCountAntique(x, y, alpha, 1, owner, selected);
        }
        break;
    }
    case FCL_SPECIAL_LIST_TRADE_ALTERNATE: {
        s32 barX;
        f32 scale;
        s32 position;
        fclShopDrawAntiquePanelFrame(x, y, panelAlpha, 1, owner, pose);
        {
            s32 styles[5][3] = {
                { 209, 113, 104 }, { 209, 113, 104 }, { 112, 113, 158 },
                { 131, 132, 158 }, { 195, 113, 104 }
            };
            barX = x + work->tiltOffsetX;
            barY = y + work->tilt;
            panelAlpha = panelAlpha * work->scaleAlpha / 255;
            scale = work->scale;
            position = nmContextManager(owner)->scroll.topPos;
            {
                f32 depth = 0.0f;
                u8 opacity = panelAlpha;
                s32 sprite = styles[1][FCL_SCROLL_BAR];
                fclDrawPackSpriteEx(barX, barY, depth, opacity, sprite, 0, 0, 0, depth, 1.0f, scale);
            }
            {
                s32 thumbY = barY + styles[1][FCL_SCROLL_HEIGHT] * position / 65535;
                f32 depth = 0.0f;
                u8 opacity = panelAlpha;
                s32 sprite = styles[1][FCL_SCROLL_THUMB];
                fclDrawPackSpriteEx(barX, thumbY, depth, opacity, sprite, 0, 0, 0, depth, 1.0f, scale);
            }
            fclShopDrawMaterialRows(0x81, 0x100, pose->alpha, owner, selected);
            fclShopDrawItemDescription(x + 0x11d, y + 0x5e, alpha, owner, selected);
            fclShopDrawOwnedCountAntique(x, y, alpha, 1, owner, selected);
        }
        break;
    }
    case FCL_SPECIAL_LIST_FUSION_BASE: {
        s32 barX;
        f32 scale;
        s32 position;
        fclShopDrawAntiquePanelFrame(x, y, panelAlpha, FCL_ANTIQUE_FRAME_FUSION_BASE, owner, pose);
        {
            s32 styles[5][3] = {
                { 209, 113, 104 }, { 209, 113, 104 }, { 112, 113, 158 },
                { 131, 132, 158 }, { 195, 113, 104 }
            };
            barX = x + work->tiltOffsetX;
            barY = y + work->tilt;
            panelAlpha = panelAlpha * work->scaleAlpha / 255;
            scale = work->scale;
            position = nmContextManager(owner)->scroll.topPos;
            {
                f32 depth = 0.0f;
                u8 opacity = panelAlpha;
                s32 sprite = styles[2][FCL_SCROLL_BAR];
                fclDrawPackSpriteEx(barX, barY, depth, opacity, sprite, 0, 0, 0, depth, 1.0f, scale);
            }
            {
                s32 thumbY = barY + styles[2][FCL_SCROLL_HEIGHT] * position / 65535;
                f32 depth = 0.0f;
                u8 opacity = panelAlpha;
                s32 sprite = styles[2][FCL_SCROLL_THUMB];
                fclDrawPackSpriteEx(barX, thumbY, depth, opacity, sprite, 0, 0, 0, depth, 1.0f, scale);
            }
            fclShopDrawAntiqueItemStats(x + 0x159, y + 0x5f, pose->alpha, owner, selected);
            fclShopDrawItemDescriptionAntique(x + 0xf6, y + 0xc8, alpha, owner, selected);
            fclShopDrawOwnedCountAntique(x, y + 0x28, pose->alpha, 0, owner, selected);
        }
        break;
    }
    case FCL_SPECIAL_LIST_FUSION_PERSONAS: {
        s32 barX;
        f32 scale;
        s32 position;
        fclShopDrawAntiquePanelFrame(x, y, panelAlpha, FCL_ANTIQUE_FRAME_FUSION_PERSONAS, owner, pose);
        {
            s32 styles[5][3] = {
                { 209, 113, 104 }, { 209, 113, 104 }, { 112, 113, 158 },
                { 131, 132, 158 }, { 195, 113, 104 }
            };
            barX = x + work->tiltOffsetX;
            barY = y + work->tilt;
            panelAlpha = panelAlpha * work->scaleAlpha / 255;
            scale = work->scale;
            position = nmContextManager(owner)->scroll.topPos;
            {
                f32 depth = 0.0f;
                u8 opacity = panelAlpha;
                s32 sprite = styles[3][FCL_SCROLL_BAR];
                fclDrawPackSpriteEx(barX, barY, depth, opacity, sprite, 0, 0, 0, depth, 1.0f, scale);
            }
            {
                s32 thumbY = barY + styles[3][FCL_SCROLL_HEIGHT] * position / 65535;
                f32 depth = 0.0f;
                u8 opacity = panelAlpha;
                s32 sprite = styles[3][FCL_SCROLL_THUMB];
                fclDrawPackSpriteEx(barX, thumbY, depth, opacity, sprite, 0, 0, 0, depth, 1.0f, scale);
            }
        }
        break;
    }
    default: {
        s32 barX;
        f32 scale;
        s32 position;
        fclShopDrawAntiquePanelFrame(x, y, panelAlpha, FCL_ANTIQUE_FRAME_DEFAULT, owner, pose);
        {
            s32 styles[5][3] = {
                { 209, 113, 104 }, { 209, 113, 104 }, { 112, 113, 158 },
                { 131, 132, 158 }, { 195, 113, 104 }
            };
            barX = x + work->tiltOffsetX;
            barY = y + work->tilt;
            panelAlpha = panelAlpha * work->scaleAlpha / 255;
            scale = work->scale;
            position = nmContextManager(owner)->scroll.topPos;
            {
                f32 depth = 0.0f;
                u8 opacity = panelAlpha;
                s32 sprite = styles[4][FCL_SCROLL_BAR];
                fclDrawPackSpriteEx(barX, barY, depth, opacity, sprite, 0, 0, 0, depth, 1.0f, scale);
            }
            {
                s32 thumbY = barY + styles[4][FCL_SCROLL_HEIGHT] * position / 65535;
                f32 depth = 0.0f;
                u8 opacity = panelAlpha;
                s32 sprite = styles[4][FCL_SCROLL_THUMB];
                fclDrawPackSpriteEx(barX, thumbY, depth, opacity, sprite, 0, 0, 0, depth, 1.0f, scale);
            }
            fclShopDrawEquipCompareAntique(0x117, 0xd2, pose->alpha, 1, owner, selected);
            fclShopDrawItemDescription(0x141, 0x133, alpha, owner, selected);
            fclShopDrawOwnedCountAntique(x, y, pose->alpha, 0, owner, selected);
        }
        break;
    }
    }
}
#pragma pop
#pragma opt_propagation reset
#pragma opt_pulloutconstants reset

/* A row is selected when mode mask 1 is set and work flag 1 is clear. Draw pack entry 0 with frame offset
 * 2 * (u8)attrs + selected. Caption: font slot 1 at (+0x20, +1), palette 5 normally, 6 when selected, 1
 * when selected with FCL_SHOP_ROW_HIGHLIGHT. Mode mask 2 skips the price or limit icon; mask 4 skips
 * dimming. */
// FUN_003F55B0
void fclShopDrawListRow(s32 x, s32 y, s32 alpha, FclShopListOwner *owner, FclShopListLink *link, u32 mode)
{
    s8 captionPalette = 5;
    s32 numberFonts[2] = {2, 1};
    char text[24];
    s32 unavailableIcons[5][2] = {{43, 44}, {41, 42}, {45, 46}, {33, 34}, {41, 42}};
    s32 selected = 0;
    s32 originalAlpha = alpha;
    FclShopListWork *work = nmContextManager(owner)->work;
    FclShopListNode *entry = ((FclShopListMeta *)link->obj)->data;
    const char *name;
    s16 kind;

    if ((mode & FCL_LIST_ROW_SELECTED) != 0) {
        if ((work->flags & FCL_LIST_WORK_CURSOR_HIDDEN) == 0) {
            selected = 1;
        }
        if (selected) {
            if ((entry->flags & FCL_SHOP_ROW_HIGHLIGHT) != 0) {
                captionPalette = 1;
            } else {
                captionPalette = 6;
            }
        }
    }
    if ((mode & FCL_LIST_ROW_IGNORE_DIM) == 0 && (entry->flags & FCL_SHOP_ROW_DIM) != 0) {
        alpha = (s32)((f32)alpha * gFclShopDimAlphaScale);
    }
    if ((entry->flags & FCL_SHOP_ROW_NEW) != 0) {
        fclDrawPackSprite(x, y, 0.0f, originalAlpha, 1, 0);
    }
    fclDrawPackSprite(x, y, 0.0f, alpha, 0, ((u8)entry->item.attrs << 1) + selected);
    kind = (s8)entry->item.kind;
    name = datGetItemName(entry->item.id, kind);
    frFontDrawText(x + 0x20, y + 1, 0.0f, alpha | 0xffffff00U, captionPalette, 1, name, 0, 0);
    if ((mode & FCL_LIST_ROW_HIDE_PRICE_COLUMN) == 0) {
        if ((entry->flags & FCL_SHOP_ROW_LIMIT_REACHED) != 0) {
            s32 icon = unavailableIcons[fclShopGetMode()][selected];
            fclDrawPackSprite(x, y, 0.0f, originalAlpha, icon, 0);
        } else {
            sprintf(text, sFclStockCountFormat, entry->item.price);
            fclDrawNumber(x + 0x16c, y + 0xb, 0.0f, alpha, numberFonts[selected], text, (FCL_NUMBER_ALIGN_RIGHT | FCL_NUMBER_GROUP_THOUSANDS));
        }
    }
}

/* measured: 003F5830 nd 164 -> 0. */
#pragma push
#pragma opt_propagation off
/* Draws one row of the weapon-fusion persona list (arcana icon, persona name, level, and the item with its element icon).
 * Draws one row of the persona list of the fusion screens: row frame sprites 0x85/0x86/0x89, the arcana icon of the
 * persona (gPersonaTable[id].arcana), its name (gDatPersonaNames), the level number, and (when node->amount != 0) an
 * element icon and the item name. */
// FUN_003F5830
void fclShopDrawFusionPersonaRow(s32 x, s32 y, s32 alpha, FclShopListOwner *owner, FclShopListLink *link, u32 mode)
{
    s32 font = 5;
    s32 costCharacters[2] = {2, 1};
    FclShopSkillNode *node;
    const char *name;
    s32 row;
    s32 x2;
    s32 y2;
    char text[24];

    row = 0;
    node = ((FclShopListMeta *)link->obj)->data;
    if ((mode & 1) != 0) {
        font = 6;
        row = 1;
    }
    if ((node->flags & FCL_SHOP_ROW_DIM) != 0) {
        alpha = (s32)((f32)alpha * gFclShopDimAlphaScale);
    }
    fclDrawPackSprite(x, y, 0.0f, alpha, 0x85, row << 1);
    fclDrawPackSprite(x, y, 0.0f, alpha, 0x86, row << 1);
    x2 = x;
    y2 = y;
    fclDrawPackSprite(x2 + 0xe, y2 + 3, 0.0f, alpha, 3,
                 (gPersonaTable[node->persona->id].arcana - 1) * 2 + row);
    {
        u32 color = alpha | 0xffffff00;
        s32 nameX = x2 + 0x75;
        s32 nameY = y2 + 2;
        f32 nameScale = 0.0f;
        s8 character = font;
        const char* skillName = gDatPersonaNames[node->persona->id].text;
        frFontDrawTextWidthScaled(nameX, nameY, nameScale, color, character, 1, skillName, 0, 0x78);
    }
    sprintf(text, sFclStockCountFormat, node->persona->level);
    fclDrawNumber(x2 + 0x14e, y2 + 10, 0.0f, alpha & 0xff, costCharacters[row], text, 1);
    if (node->amount != 0) {
        fclDrawPackSprite(x2 + 0x15e, y2 - 1, 0.0f, alpha, 4, (node->element << 1) + row);
        name = datGetItemName(node->amount, 2);
        {
            s32 nameX = x2 + 0x184;
            s32 nameY = y2 + 1;
            f32 nameScale = 0.0f;
            s8 character = font;
            frFontDrawTextWidthScaled(nameX, nameY, nameScale, alpha | 0xffffff00, character, 1, name, 0, 0x73);
        }
    }
    if (row == 0) {
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x89, 0);
    }
}
#pragma pop
#pragma opt_propagation reset

// Element addresses are held as pointer values: b210 adds base + scaled index before the member displacement (docs/matching-levers.md E.5).
// FUN_003F5AB0
void fclShopDrawWeaponStats(u32 x, u32 y, u32 alpha, NmContext *unused, NmNode *node)
{
  char text[24];
  char rowMask[5] = {3, 4, 8, 0, 0};
  s16 positions[8] = {98, 35, 222, 35, 98, 56, 222, 56};
  FclShopStatus* status;
  s16* position;
  s16* stat;
  u32 i;

  status = ((FclShopMenuData *)node->obj)->status;
  fclDrawPackSprite(x, y, 0.0f, alpha, 0x36, 0);
  fclDrawPackSprite(x, y, 0.0f, alpha, 0x37, 0);
  fclDrawPackSprite(x, y, 0.0f, alpha, 0x38, status->flags & 0xff);
  fclDrawPackSprite(x, y, 0.0f, alpha, 0x39, 0);
  fclDrawPackSprite(x, y, 0.0f, alpha, 0x3a, 0);
  fclDrawPackSprite(x, y, 0.0f, alpha, 0x3b, 0);
  for (i = 0; (int)i < 4; i++) {
    if (((long)rowMask[(int)(status->flags & 0xf00) >> 8] & (long)(1 << i)) != 0) {
      stat = &status->stats[i];
      sprintf(text, sFclStockCountFormat, *stat);
      position = positions + i * 2;
      fclDrawNumber((int)x + (int)position[0], (int)y + (int)position[1], 0.0f, alpha, 1, text, FCL_NUMBER_ALIGN_CENTER);
    } else {
      fclDrawPackSprite((int)x + (i & 1) * 0x7c, (int)y + ((int)i >> 1 & 1U) * 0x15, 0.0f, alpha, 0x3c, 0);
    }
  }
}

/* measured: fclShopDrawDrugstoreEffects shape. */
#pragma push
#pragma opt_propagation off
/* Draws the stat panel of the accessory-shop BUY list (up to four stat numbers of the highlighted item).
 * The same layout for accessories (frames 0x34-0x38, blank slot 0x39) */
// FUN_003F5D10
void fclShopDrawAccessoryStats(s32 x, s32 y, u32 alpha, NmContext *unused, NmNode *node)
{
    char masks[5] = {3, 4, 8, 0, 0};
    char text[24];
    FclShopPairRow positions[4] = {{98, 35}, {222, 35}, {98, 56}, {222, 56}};
    FclShopListNode *entry = ((FclShopListMeta *)node->obj)->data;
    s32 i;

    fclDrawPackSprite(x, y, 0.0f, alpha, 0x34, 0);
    fclDrawPackSprite(x, y, 0.0f, alpha, 0x35, (u8)entry->item.attrs);
    fclDrawPackSprite(x, y, 0.0f, alpha, 0x36, 0);
    fclDrawPackSprite(x, y, 0.0f, alpha, 0x37, 0);
    fclDrawPackSprite(x, y, 0.0f, alpha, 0x38, 0);
    for (i = 0; i < 4; i++) {
        if ((masks[(s32)(entry->item.attrs & FCL_SHOP_ATTR_CATEGORY_MASK) >> 8] & (1 << i)) != 0) {
            s16 *stat = &entry->item.stat[i];
            FclShopPairRow *position;
            sprintf(text, sFclStockCountFormat, *stat);
            position = &positions[i];
            fclDrawNumber(x + position->first, y + position->second, 0.0f, alpha, 1, text, FCL_NUMBER_ALIGN_CENTER);
        } else {
            fclDrawPackSprite(x + (i & 1) * 0x7c, y + ((i >> 1) & 1) * 0x15, 0.0f, alpha, 0x39, 0);
        }
    }
}
#pragma pop

/* measured: 003F5F50 nd 11 -> 0. */
#pragma push
#pragma opt_propagation off
/* Draws the effect panel of the pharmacy BUY list (effect icon and numbers of the highlighted item).
 * The pharmacy panel: an effect icon chosen from icons[attrs & 0xff] (frame 0x39) and up to four effect numbers with
 * blank slot 0x3d */
// FUN_003F5F50
void fclShopDrawDrugstoreEffects(s32 x, s32 y, u32 alpha, NmContext *owner, NmNode *node)
{
    char masks[5] = {3, 4, 8, 0, 0};
    char text[24];
    FclShopPairRow positions[4] = {{98, 35}, {222, 35}, {98, 56}, {222, 56}};
    FclShopListNode *entry = ((FclShopListMeta *)node->obj)->data;
    s32 i;

    fclDrawPackSprite(x, y + 1, 0.0f, alpha, 0x38, 0);
    {
        s32 icons[14] = {0, 1, 7, 8, 2, 4, 11, 3, 0, 5, 6, 9, 0, 10};
        s32 top = y + 1;
        f32 depth = 0.0f;
        u8 opacity = alpha;
        s32 icon = icons[(u8)entry->item.attrs];
        fclDrawPackSprite(x, top, depth, opacity, 0x39, icon);
    }
    fclDrawPackSprite(x, y, 0.0f, alpha, 0x3a, 0);
    fclDrawPackSprite(x, y, 0.0f, alpha, 0x3b, 0);
    fclDrawPackSprite(x, y, 0.0f, alpha, 0x3c, 0);
    for (i = 0; i < 4; i++) {
        if ((masks[(s32)(entry->item.attrs & FCL_SHOP_ATTR_CATEGORY_MASK) >> 8] & (1 << i)) != 0) {
            s16 *stat = &entry->item.stat[i];
            FclShopPairRow *position;
            sprintf(text, sFclStockCountFormat, *stat);
            position = &positions[i];
            fclDrawNumber(x + position->first, y + position->second, 0.0f, alpha, 1, text, FCL_NUMBER_ALIGN_CENTER);
        } else {
            fclDrawPackSprite(x + (i & 1) * 0x7c, y + ((i >> 1) & 1) * 0x15, 0.0f, alpha, 0x3d, 0);
        }
    }
}
#pragma pop

/* Draws the 'equipped vs. shop item' stat comparison of the weapon BUY list (attack / accuracy or defense or evasion).
 * For the highlighted weapon / armor / footwear draws the hero's equipped attack+accuracy (weapon) or defense (armor)
 * or evasion (footwear) beside the item's stat (datGetEquipmentAttack/Accuracy/Defense/Evasion), dashes for stats the
 * category lacks */
// FUN_003F61D0
void fclShopDrawEquipCompare(s32 x, s32 y, s32 alpha, NmContext *unused, NmNode *selected)
{
    const s8 dim[5] = {0, 1, 2, 0, 0};
    s16 origin[4] = {123, 7, 193, 7};
    const s8 statIds[5][2] = {{0, 1}, {2, -1}, {-1, 3}, {-1, -1}, {-1, -1}};
    char text[16];
    FclShopListNode *entry = ((FclShopListMeta *)selected->obj)->data;
    s32 category = (s32)(entry->item.attrs & FCL_SHOP_ATTR_CATEGORY_MASK) >> 8;
    s32 detailAlpha;
    s32 value;

    fclDrawPackSprite(x, y, 0.0f, alpha, 0x36, 0);
    fclDrawPackSprite(x, y, 0.0f, alpha, 0x37, 0);
    fclDrawPackSprite(x, y, 0.0f, alpha, 0x38, (u8)entry->item.attrs);
    if (dim[category] == 0) {
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x3d, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x3e, 0);
    } else {
        detailAlpha = alpha;
        if (statIds[category][0] == -1) {
            detailAlpha = (s32)(0.5f * (f32)alpha);
        }
        fclDrawPackSprite(x, y, 0.0f, detailAlpha, 0x3f, 0);
        detailAlpha = alpha;
        if (statIds[category][1] == -1) {
            detailAlpha = (s32)(0.5f * (f32)alpha);
        }
        fclDrawPackSprite(x, y, 0.0f, detailAlpha, 0x40, 0);
    }
    fclDrawPackSprite(x, y + 0x1b, 0.0f, alpha, 0x37, 0);
    if (statIds[category][0] != -1) {
        if (dim[category] == 0) {
            value = datGetEquipmentAttack(PC_HERO, (s16)datGetEquipmentIdx(PC_HERO, (s16)category)) & 0xffff;
        } else {
            value = datGetEquipmentDefense(PC_HERO, (s16)datGetEquipmentIdx(PC_HERO, (s16)category)) & 0xffff;
        }
        sprintf(text, sFclStockCountFormat, value);
        fclDrawNumber(x + origin[0], y + 0x1b + origin[1], 0.0f, alpha, 1, text, FCL_NUMBER_ALIGN_CENTER);
        fclDrawPackSprite(x, y + 0x1b, 0.0f, alpha, 0x41, 0);
        sprintf(text, sFclStockCountFormat, entry->item.stat[statIds[category][0]]);
        fclDrawNumber(x + origin[2], y + 0x1b + origin[3], 0.0f, alpha, 1, text, FCL_NUMBER_ALIGN_CENTER);
    } else {
        fclDrawPackSprite(x, y + 0x1b, 0.0f, alpha, 0x42, 0);
        fclDrawPackSprite(x + 0x11, y + 0x1b, 0.0f, alpha, 0x42, 0);
        fclDrawPackSprite(x + 0x22, y + 0x1b, 0.0f, alpha, 0x42, 0);
        fclDrawPackSprite(x + 0x33, y + 0x1b, 0.0f, alpha, 0x42, 0);
    }
    fclDrawPackSprite(x, y + 0x36, 0.0f, alpha, 0x37, 0);
    if (statIds[category][1] != -1) {
        if (dim[category] == 0) {
            value = datGetEquipmentAccuracy(PC_HERO, (s16)datGetEquipmentIdx(PC_HERO, (s16)category)) & 0xffff;
        } else {
            value = datGetEquipmentEvasion(PC_HERO, (s16)datGetEquipmentIdx(PC_HERO, (s16)category)) & 0xffff;
        }
        sprintf(text, sFclStockCountFormat, value);
        fclDrawNumber(x + origin[0], y + 0x36 + origin[1], 0.0f, alpha, 1, text, FCL_NUMBER_ALIGN_CENTER);
        fclDrawPackSprite(x, y + 0x36, 0.0f, alpha, 0x41, 0);
        sprintf(text, sFclStockCountFormat, entry->item.stat[statIds[category][1]]);
        fclDrawNumber(x + origin[2], y + 0x36 + origin[3], 0.0f, alpha, 1, text, FCL_NUMBER_ALIGN_CENTER);
        return;
    }
    fclDrawPackSprite(x, y + 0x36, 0.0f, alpha, 0x42, 0);
    fclDrawPackSprite(x + 0x11, y + 0x36, 0.0f, alpha, 0x42, 0);
    fclDrawPackSprite(x + 0x22, y + 0x36, 0.0f, alpha, 0x42, 0);
    fclDrawPackSprite(x + 0x33, y + 0x36, 0.0f, alpha, 0x42, 0);
}

#undef auStack_30
#undef acStack_20
#undef sStack_10
#undef sStack_e
#undef sStack_c
#undef sStack_a
#undef acStack_8
/* measured: fclShopDrawEquipCompareAntique nd 32 -> 0 with opt_lifetimes on (the dimmed-row alpha and the row temporaries swap $v0/$v1 without it). */
#pragma push
#pragma opt_lifetimes on
/* Antique-shop variant of the equipped-vs-item stat comparison.
 * The same comparison as fclShopDrawEquipCompare with the antique-panel sprites (0xb1..0xce) and a `style` switch */
// Provisional name: which on-screen element each frame id draws is not identified (frames are named by id only)
// FUN_003F67E0
void fclShopDrawEquipCompareAntique(s32 x, s32 y, s32 alpha, s32 style, NmContext *owner, NmNode *selected)
{
    const s8 dim[5] = {0, 1, 2, 0, 0};
    s16 origin[4] = {133, 13, 203, 13};
    const s8 statIds[5][2] = {{0, 1}, {2, -1}, {-1, 3}, {-1, -1}, {-1, -1}};
    char text[16];
    FclShopListNode *entry = ((FclShopListMeta *)selected->obj)->data;
    s32 category = (s32)(entry->item.attrs & FCL_SHOP_ATTR_CATEGORY_MASK) >> 8;
    s32 detailAlpha;
    s32 value;

    switch (style) {
    case 0:
        fclDrawPackSprite(x, y, 0.0f, alpha, 0xb1, 0);
        break;
    case 1:
        fclDrawPackSprite(x, y, 0.0f, alpha, 0xc7, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0xc8, 0);
        break;
    }
    fclDrawPackSprite(x, y, 0.0f, alpha, 0xc9, 0);
    fclDrawPackSprite(x, y, 0.0f, alpha, 0xb5, 0);
    fclDrawPackSprite(x + 0x70, y + 8, 0.0f, alpha, 5, (u8)entry->item.attrs);
    if (dim[category] == 0) {
        detailAlpha = alpha;
        if (statIds[category][0] == -1) {
            detailAlpha = (s32)(0.5f * (f32)alpha);
        }
        fclDrawPackSprite(x, y, 0.0f, detailAlpha, 0xb3, 0);
        detailAlpha = alpha;
        if (statIds[category][1] == -1) {
            detailAlpha = (s32)(0.5f * (f32)alpha);
        }
        fclDrawPackSprite(x, y, 0.0f, detailAlpha, 0xb4, 0);
    } else {
        detailAlpha = alpha;
        if (statIds[category][0] == -1) {
            detailAlpha = (s32)(0.5f * (f32)alpha);
        }
        fclDrawPackSprite(x, y, 0.0f, detailAlpha, 0xca, 0);
        detailAlpha = alpha;
        if (statIds[category][1] == -1) {
            detailAlpha = (s32)(0.5f * (f32)alpha);
        }
        fclDrawPackSprite(x, y, 0.0f, detailAlpha, 0xcb, 0);
    }
    fclDrawPackSprite(x, y + 0x1c, 0.0f, alpha, 0xb5, 0);
    if (statIds[category][0] != -1) {
        if (dim[category] == 0) {
            value = datGetEquipmentAttack(PC_HERO, (s16)datGetEquipmentIdx(PC_HERO, (s16)category)) & 0xffff;
        } else {
            value = datGetEquipmentDefense(PC_HERO, (s16)datGetEquipmentIdx(PC_HERO, (s16)category)) & 0xffff;
        }
        sprintf(text, sFclStockCountFormat, value);
        fclDrawNumber(x + origin[0], y + 0x1c + origin[1], 0.0f, alpha, 1, text, FCL_NUMBER_ALIGN_CENTER);
        fclDrawPackSprite(x, y + 0x1c, 0.0f, alpha, 0xb6, 0);
        sprintf(text, sFclStockCountFormat, entry->item.stat[statIds[category][0]]);
        fclDrawNumber(x + origin[2], y + 0x1c + origin[3], 0.0f, alpha, 1, text, FCL_NUMBER_ALIGN_CENTER);
    } else {
        detailAlpha = (s32)(0.5f * (f32)alpha);
        fclDrawPackSprite(x, y + 0x1c, 0.0f, detailAlpha, 0xce, 0);
        fclDrawPackSprite(x + 0x11, y + 0x1c, 0.0f, detailAlpha, 0xce, 0);
        fclDrawPackSprite(x + 0x22, y + 0x1c, 0.0f, detailAlpha, 0xce, 0);
        fclDrawPackSprite(x + 0x33, y + 0x1c, 0.0f, detailAlpha, 0xce, 0);
    }
    fclDrawPackSprite(x, y + 0x38, 0.0f, alpha, 0xb5, 0);
    if (statIds[category][1] != -1) {
        if (dim[category] == 0) {
            value = datGetEquipmentAccuracy(PC_HERO, (s16)datGetEquipmentIdx(PC_HERO, (s16)category)) & 0xffff;
        } else {
            value = datGetEquipmentEvasion(PC_HERO, (s16)datGetEquipmentIdx(PC_HERO, (s16)category)) & 0xffff;
        }
        sprintf(text, sFclStockCountFormat, value);
        fclDrawNumber(x + origin[0], y + 0x38 + origin[1], 0.0f, alpha, 1, text, FCL_NUMBER_ALIGN_CENTER);
        fclDrawPackSprite(x, y + 0x38, 0.0f, alpha, 0xb6, 0);
        sprintf(text, sFclStockCountFormat, entry->item.stat[statIds[category][1]]);
        fclDrawNumber(x + origin[2], y + 0x38 + origin[3], 0.0f, alpha, 1, text, FCL_NUMBER_ALIGN_CENTER);
        return;
    }
    detailAlpha = (s32)(0.5f * (f32)alpha);
    fclDrawPackSprite(x, y + 0x38, 0.0f, detailAlpha, 0xce, 0);
    fclDrawPackSprite(x + 0x11, y + 0x38, 0.0f, detailAlpha, 0xce, 0);
    fclDrawPackSprite(x + 0x22, y + 0x38, 0.0f, detailAlpha, 0xce, 0);
    fclDrawPackSprite(x + 0x33, y + 0x38, 0.0f, detailAlpha, 0xce, 0);
}
#pragma pop
#undef auStack_30
#undef acStack_20
#undef sStack_10
#undef sStack_e
#undef sStack_c
#undef sStack_a
#undef acStack_8

/* measured: 003F6F20 nd 212 -> 0; retain the two independent dimmed-row setup stages. */
#pragma push
#pragma opt_propagation off
/* Draws the stat block of the highlighted item in the antique-shop panel.
 * Antique panel stat block (sprites 0x75-0x7e, stat numbers of the highlighted item without the hero comparison, half
 * alpha for the missing stat) */
// Provisional name: which on-screen element each frame id draws is not identified (frames are named by id only)
// FUN_003F6F20
void fclShopDrawAntiqueItemStats(s32 x, s32 y, s32 alpha, NmContext *unused, NmNode *node)
{
    const s8 dim[5] = {0, 1, 2, 0, 0};
    s16 origin[2] = {157, 14};
    const s8 statIds[5][2] = {{0, 1}, {2, -1}, {-1, 3}, {-1, -1}, {-1, -1}};
    char text[16];
    FclShopListNode *entry = ((FclShopListMeta *)node->obj)->data;
    s32 category = (s32)(entry->item.attrs & FCL_SHOP_ATTR_CATEGORY_MASK) >> 8;
    f32 panelAlpha = gFclShopPanelAlphaScale * (f32)alpha;
    s32 detailAlpha;

    fclDrawPackSprite(x, y, 0.0f, (u8)panelAlpha, 0x75, 0);
    fclDrawPackSprite(x, y, 0.0f, (u8)panelAlpha, 0x76, 0);
    fclDrawPackSprite(x, y, 0.0f, alpha, 0x77, 0);
    fclDrawPackSprite(x, y, 0.0f, alpha, 0x78, 0);
    fclDrawPackSprite(x + 137, y + 8, 0.0f, alpha, 5, (u8)entry->item.attrs + 22);
    fclDrawPackSprite(x, y, 0.0f, alpha, 0x79, 0);
    fclDrawPackSprite(x, y, 0.0f, alpha, 0x7a, 0);
    detailAlpha = alpha;
    if (dim[category] != 0) {
        detailAlpha = (s32)(0.5f * (f32)alpha);
    }
    fclDrawPackSprite(x, y, 0.0f, detailAlpha, 0x7b, 0);
    fclDrawPackSprite(x, y, 0.0f, detailAlpha, 0x7c, 0);
    fclDrawPackSprite(x, y + 35, 0.0f, alpha, 0x7d, 0);
    if (statIds[category][0] != -1) {
        sprintf(text, sFclStockCountFormat, entry->item.stat[statIds[category][0]]);
        fclDrawNumber(x + origin[0], y + 35 + origin[1], 0.0f, alpha, 1, text, FCL_NUMBER_ALIGN_CENTER);
    } else {
        s32 faded = (s32)(0.5f * (f32)alpha);
        s32 rowY = y + 35;
        fclDrawPackSprite(x, rowY, 0.0f, faded, 0x7e, 0);
    }
    fclDrawPackSprite(x, y + 62, 0.0f, alpha, 0x7d, 0);
    if (statIds[category][1] != -1) {
        sprintf(text, sFclStockCountFormat, entry->item.stat[statIds[category][1]]);
        fclDrawNumber(x + origin[0], y + 62 + origin[1], 0.0f, alpha, 1, text, FCL_NUMBER_ALIGN_CENTER);
    } else {
        s32 faded = (s32)(0.5f * (f32)alpha);
        s32 rowY = y + 62;
        fclDrawPackSprite(x, rowY, 0.0f, faded, 0x7e, 0);
    }
}
#pragma pop

// W443 switch layout: declaring cases 0-3 before case 4 places the retail loop body before the case-4 lookup; target nd602/896 is retained because the owned-file total improves.
/* measured: 003F7390 nd 15 -> 0; the loop-invariant colour and element addresses hoist. */
#pragma push
#pragma opt_loop_invariants on
/* Draw the materials a trade row needs with required and owned counts.
 * For the row's two FclShopMaterial entries with a non-zero count draws the item name (datGetItemName), the required
 * count and the owned count (fclShopCountStockByKind). */
// Provisional name: which on-screen element each frame id draws is not identified (frames are named by id only)
// FUN_003F7390
void fclShopDrawMaterialRows(s32 x, s32 y, u32 alpha, NmContext *owner, NmNode *node)
{
    FclShopMaterialNode *row = ((FclShopListMeta *)node->obj)->data;
    char text[16];
    s32 color;
    s32 left;
    s32 top;
    s32 i;

    fclDrawPackSprite(x, y, 0.0f, alpha, 0xe2, 0);
    fclDrawPackSprite(x, y, 0.0f, alpha, 0xdb, 0);
    fclDrawPackSprite(x, y, 0.0f, alpha, 0xdc, 0);
    fclDrawPackSprite(x, y, 0.0f, alpha, 0xdd, 0);
    fclDrawPackSprite(x, y, 0.0f, alpha, 0xdf, 0);
    fclDrawPackSprite(x, y, 0.0f, alpha, 0xe0, 0);
    fclDrawPackSprite(x, y, 0.0f, alpha, 0xe1, 0);
    i = 0;
    color = alpha | 0xffffff00;
    for (; i < 2; i++) {
        if (row->material[i].count != 0) {
            s32 kind;
            s32 owned;
            s16 id;

            left = x + 0x1c;
            top = y + 0x10 + i * 0x1a;
            fclDrawPackSprite(left + 0x13, top + 0x21, 0.0f, alpha, 0, 0x1b);
            frFontDrawText(left + 0x33, top + 0x23, 0.0f, color, 6, 1, datGetItemName(row->material[i].id, 2), 0, 0);
            fclDrawPackSprite(left, top, 0.0f, alpha, 0xe3, 0);
            sprintf(text, sFclStockCountFormat, row->material[i].count);
            fclDrawNumber(left + 0x13e, top + 0x2c, 0.0f, alpha, 1, text, 1);
            fclDrawPackSprite(left, top, 0.0f, alpha, 0xe4, 0);
            id = row->material[i].id;
            kind = -1;
            owned = fclShopCountStockByKind(id, &kind);
            sprintf(text, sFclStockCountFormat, owned);
            fclDrawNumber(left + 0x1a6, top + 0x2c, 0.0f, alpha, 1, text, 1);
        }
    }
}
#pragma opt_loop_invariants reset
#pragma pop

// FUN_003F7730
void fclShopDrawOwnedCount(int x,int y,u32 alpha,FclShopListOwner *owner,FclShopListLink *link)
{
  FclShopListWork *work;
  FclShopListNode *node;
  char text[16];
  s16 sprites[15] = { 40, 41, 42, 38, 39, 40, 42, 43, 44, 26, 27, 28, 196, 197, 198 };

  work = (FclShopListWork *)nmContextManager(owner)->work;
  node = (FclShopListNode *)((FclShopListMeta *)link->obj)->data;
  fclDrawPackSprite(x, y, 0.0f, alpha, sprites[work->shopMode * 3], 0);
  fclDrawPackSprite(x, y, 0.0f, alpha, sprites[work->shopMode * 3 + 1], 0);
  fclDrawPackSprite(x, y, 0.0f, alpha, sprites[work->shopMode * 3 + 2], 0);
  sprintf(text,"%2d",(short)node->item.count);
  fclDrawNumber(x + 0x8b, y + 0xc, 0.0f, alpha, 1, text, 1);
}

// FUN_003F7890
void fclShopDrawOwnedCountAntique(s32 x, s32 y, u32 alpha, s32 mode, NmContext *owner, NmNode *node)
{
    s16 sprites[2][3] = { {196, 197, 198}, {216, 217, 218} };
    char count[16];
    FclShopListNode *entry = ((FclShopListMeta *)node->obj)->data;

    switch (mode) {
    case 0:
        fclDrawPackSprite(x, y, 0.0f, alpha, sprites[mode][0], 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, sprites[mode][1], 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, sprites[mode][2], 0);
        sprintf(count, "%2d", entry->item.count);
        fclDrawNumber(x + 0x95, y + 0x99, 0.0f, alpha, 3, count, 1);
        break;
    case 1:
        fclDrawPackSprite(x, y, 0.0f, alpha, sprites[mode][0], 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, sprites[mode][2], 0);
        sprintf(count, "%2d", entry->item.count);
        fclDrawNumber(x + 0x223, y + 0xa2, 0.0f, alpha, 3, count, 1);
        break;
    }
}

/* Draws the description (help text) of the highlighted item at the bottom of a shop list panel.
 * NmHelpMessageDraw of the item's help text: equipment (attrs bit 0x1000) with its effect word, a slot-keyed text for
 * the equipment list kind -1, else the plain item id */
// FUN_003F7A80
void fclShopDrawItemDescription(s32 x, s32 y, u32 alpha, NmContext *owner, NmNode *node)
{
    FclShopListNode *entry = ((FclShopListMeta *)node->obj)->data;
    FclShopListWork *work = nmContextManager(owner)->work;

    if (work->listKind == -1 && (entry->item.attrs & FCL_SHOP_ATTR_EQUIPMENT) != 0) {
        nmHelpMessageDraw(x, y, 0.0f, alpha | 0xffffff00, 1, 5, NM_HELP_EQUIPPED_SLOT, entry->item.slot);
        return;
    }
    if ((entry->item.attrs & FCL_SHOP_ATTR_EQUIPMENT) != 0) {
        u8 effect = datGetFixedEffect(entry->item.id);
        switch (effect) {
        case 0xff:
            nmHelpMessageDraw(x, y, 0.0f, alpha | 0xffffff00, 1, 5, NM_HELP_ITEM_WITH_EFFECT,
                         FCL_SHOP_PACK_WORD(entry->item.id, entry->item.effect));
            break;
        case 0:
            nmHelpMessageDraw(x, y, 0.0f, alpha | 0xffffff00, 1, 5, NM_HELP_ITEM_WITH_EFFECT,
                         FCL_SHOP_PACK_WORD(entry->item.id, 0));
            break;
        default:
            nmHelpMessageDraw(x, y, 0.0f, alpha | 0xffffff00, 1, 5, NM_HELP_ITEM_WITH_EFFECT,
                         FCL_SHOP_PACK_WORD(entry->item.id, effect));
            break;
        }
    } else {
        nmHelpMessageDraw(x, y, 0.0f, alpha | 0xffffff00, 1, 5, NM_HELP_ITEM, entry->item.id);
    }
}

// FUN_003F7C60
void fclShopDrawItemDescriptionAntique(s32 x, s32 y, u32 alpha, NmContext *owner, NmNode *node)
{
    FclShopListNode *entry = ((FclShopListMeta *)node->obj)->data;

    FclShopListWork *work = nmContextManager(owner)->work;

    if (work->listKind == -1 && (entry->item.attrs & FCL_SHOP_ATTR_EQUIPMENT) != 0) {
        nmHelpMessageDraw(x, y, 0.0f, alpha | 0xffffff00, 1, 5, NM_HELP_EQUIPPED_SLOT, entry->item.slot);
        return;
    }
    if ((entry->item.attrs & FCL_SHOP_ATTR_EQUIPMENT) != 0) {
        nmHelpMessageDraw(x, y, 0.0f, alpha | 0xffffff00, 1, 5, NM_HELP_ITEM_WITH_EFFECT, FCL_SHOP_PACK_WORD(entry->item.id, entry->item.effect));
    } else {
        nmHelpMessageDraw(x, y, 0.0f, alpha | 0xffffff00, 1, 5, NM_HELP_ITEM, entry->item.id);
    }
}

/* measured: 003F7D50 nd 9 -> 0; keep the row and cursor fade steps separate. */
#pragma push
#pragma opt_propagation off
/* Draws one list row while the shop list is fading in (rows slide in from the left; the cursor row also fades in its
 * highlight).
 * Row draw for display state 0xc: nmCmdListGetStatus returns 0xc while the list is FADING_IN (nmCmdList.c), so rows
 * slide in from 30 px left over 5 frames, staggered by the row's distance from the top row, cursor row first;
 * dispatched by fclShopListDrawRowDefault. */
// FUN_003F7D50
void fclShopListDrawRowFadeIn(s32 x, s32 y, u32 alpha, FclShopListOwner *owner, FclShopListLink *link)
{
    FclShopContainer *container = owner->work;
    FclShopListWork *work = container->work;
    FclShopListMeta *topMeta;
    FclShopListMeta *meta;
    s16 frame;
    s32 rowDistance;
    u32 fade = 0;
    s32 step = 0;
    s32 drawX;
    s32 drawAlpha;
    s16 mode;

    frame = container->fadeFrame;
    topMeta = container->topNode->obj;
    meta = link->obj;
    rowDistance = meta->index - topMeta->index;
    if (frame >= rowDistance) {
        step = frame - rowDistance;
        if (step >= 5) {
            step = 5;
        }
    }
    drawX = x - (0x1e - (step * 0x1e) / 5);
    drawAlpha = (step * 0xff) / 5;
    if (frame >= 4) {
        s32 cursorStep = frame - 4;
        if (cursorStep >= 5) {
            cursorStep = 5;
        }
        fade = (cursorStep * 0xff) / 5;
    }
    if (owner->list.cursor == link) {
        fclDrawPackSprite(x, y, 0.0f, fade, 0x23, 0);
        mode = work->listKind;
        if (mode == FCL_SPECIAL_LIST_TRADE_DEFAULT || mode == FCL_SPECIAL_LIST_TRADE_ALTERNATE) {
            fclShopDrawListRow(x, y, alpha, owner, link, (FCL_LIST_ROW_HIDE_PRICE_COLUMN | FCL_LIST_ROW_SELECTED));
        } else if (mode == FCL_SPECIAL_LIST_FUSION_PERSONAS) {
            fclShopDrawFusionPersonaRow(x, y, alpha, owner, link, 3);
        } else {
            fclShopDrawListRow(drawX, y, drawAlpha, owner, link, 1);
        }
    } else {
        mode = work->listKind;
        if (mode == FCL_SPECIAL_LIST_TRADE_DEFAULT || mode == FCL_SPECIAL_LIST_TRADE_ALTERNATE) {
            fclShopDrawListRow(x, y, alpha, owner, link, FCL_LIST_ROW_HIDE_PRICE_COLUMN);
        } else if (mode == FCL_SPECIAL_LIST_FUSION_PERSONAS) {
            fclShopDrawFusionPersonaRow(x, y, alpha, owner, link, 2);
        } else {
            fclShopDrawListRow(drawX, y, drawAlpha, owner, link, 0);
        }
    }
}
#pragma pop
#pragma opt_propagation reset

/* Draws one list row while the shop list is fading out.
 * Row draw for display state 0x14 (nmCmdListGetStatus FADING_OUT) called with the origin offset added by the
 * dispatcher; draws the highlight sprite 0x23 for the cursor row and the row in variants 3/1 (cursor) or 2/0 */
// FUN_003F7FE0
void fclShopListDrawRowFadeOut(s32 x, s32 y, u32 alpha, FclShopListOwner *owner, FclShopListLink *link)
{
    FclShopListWork *work = nmContextManager(owner)->work;
    s16 mode;

    if (owner->list.cursor == link) {
        fclDrawPackSprite(x, y, 0, alpha, 0x23, 0);
        mode = work->listKind;
        if (mode == FCL_SPECIAL_LIST_TRADE_DEFAULT || mode == FCL_SPECIAL_LIST_TRADE_ALTERNATE) {
            fclShopDrawListRow(x, y, alpha, owner, link, (FCL_LIST_ROW_HIDE_PRICE_COLUMN | FCL_LIST_ROW_SELECTED));
        } else if (mode == FCL_SPECIAL_LIST_FUSION_PERSONAS) {
            fclShopDrawFusionPersonaRow(x, y, alpha, owner, link, 3);
        } else {
            fclShopDrawListRow(x, y, alpha, owner, link, 1);
        }
    } else {
        mode = work->listKind;
        if (mode == FCL_SPECIAL_LIST_TRADE_DEFAULT || mode == FCL_SPECIAL_LIST_TRADE_ALTERNATE) {
            fclShopDrawListRow(x, y, alpha, owner, link, FCL_LIST_ROW_HIDE_PRICE_COLUMN);
        } else if (mode == FCL_SPECIAL_LIST_FUSION_PERSONAS) {
            fclShopDrawFusionPersonaRow(x, y, alpha, owner, link, 2);
        } else {
            fclShopDrawListRow(x, y, alpha, owner, link, 0);
        }
    }
}

// Address-mode probe: DAT_006aeee0 absolute array alias improved nd716 -> 439; object 1048/1056 -> 1052/1056.
// FUN_003F8180
void fclShopListDrawRowShown(s32 x, s32 y, u32 alpha, FclShopListOwner *owner, FclShopListLink *link)
{
    FclShopListWork *work;
    FclShopListNode *row;
    s16 mode;

    work = nmContextManager(owner)->work;
    if (owner->list.cursor == link) {
        s16 icons[3][4] = { { 0x2d, 0x31, 0x30, 0x2e }, { 0x2b, 0x2f, 0x2e, 0x2c }, { 0x2b, 0x2f, 0x2e, 0x2c } };

        row = ((FclShopListMeta *)link->obj)->data;
        if ((row->flags & FCL_SHOP_ROW_ON_SALE) != 0) {
            fclDrawPackSprite(x, y, 0.0f, alpha, icons[work->shopMode][0], 0);
            if ((row->flags & FCL_SHOP_ROW_SALE_50) != 0) {
                fclDrawPackSprite(x, y, 0.0f, alpha, icons[work->shopMode][2], 0);
            } else {
                if ((row->flags & FCL_SHOP_ROW_SALE_30) != 0) {
                    fclDrawPackSprite(x, y, 0.0f, alpha, icons[work->shopMode][1], 0);
                }
            }
            fclDrawPackSprite(x, y, 0.0f, alpha, icons[work->shopMode][3], 0);
        }
        if ((work->flags & FCL_LIST_WORK_CURSOR_HIDDEN) == 0) {
            fclDrawPackSprite(x, y, 0.0f, alpha, 0x23, 0);
        }
        mode = work->listKind;
        if (mode == FCL_SPECIAL_LIST_TRADE_DEFAULT || mode == FCL_SPECIAL_LIST_TRADE_ALTERNATE) {
            fclShopDrawListRow(x, y, alpha, owner, link, (FCL_LIST_ROW_HIDE_PRICE_COLUMN | FCL_LIST_ROW_SELECTED));
        } else if (mode == FCL_SPECIAL_LIST_FUSION_PERSONAS) {
            fclShopDrawFusionPersonaRow(x, y, alpha, owner, link, 3);
        } else {
            fclShopDrawListRow(x, y, alpha, owner, link, 1);
        }
    } else {
        s16 icons[3][4] = { { 0x2d, 0x31, 0x30, 0x2e }, { 0x2b, 0x2f, 0x2e, 0x2c }, { 0x2b, 0x2f, 0x2e, 0x2c } };

        row = ((FclShopListMeta *)link->obj)->data;
        if ((row->flags & FCL_SHOP_ROW_ON_SALE) != 0) {
            fclDrawPackSprite(x, y, 0.0f, alpha, icons[work->shopMode][0], 0);
            if ((row->flags & FCL_SHOP_ROW_SALE_50) != 0) {
                fclDrawPackSprite(x, y, 0.0f, alpha, icons[work->shopMode][2], 0);
            } else {
                if ((row->flags & FCL_SHOP_ROW_SALE_30) != 0) {
                    fclDrawPackSprite(x, y, 0.0f, alpha, icons[work->shopMode][1], 0);
                }
            }
            fclDrawPackSprite(x, y, 0.0f, alpha, icons[work->shopMode][3], 0);
        }
        mode = work->listKind;
        if (mode == FCL_SPECIAL_LIST_TRADE_DEFAULT || mode == FCL_SPECIAL_LIST_TRADE_ALTERNATE) {
            fclShopDrawListRow(x, y, alpha, owner, link, FCL_LIST_ROW_HIDE_PRICE_COLUMN);
        } else if (mode == FCL_SPECIAL_LIST_FUSION_PERSONAS) {
            fclShopDrawFusionPersonaRow(x, y, alpha, owner, link, 2);
        } else {
            fclShopDrawListRow(x, y, alpha, owner, link, 0);
        }
    }
}

// Filled in from retail disassembly, same dispatch family as the sibling
// functions above (3/3/1 true-branch, 2/2/0 false-branch constants to
// fclShopDrawListRow/fclShopDrawFusionPersonaRow). Residual: a register-bank floor (obj
// 1088B vs 1056B window); logic and constants verified against retail.
// FUN_003F85A0
void fclShopListDrawRowDefault(s32 x, s32 y, u32 alpha, void* context, void* node)
{
    FclShopListOwner * owner = context;
    FclShopListLink * link = node;
    FclShopListWork *work;

    switch (nmCmdListGetDisplayState(owner)) {
    case NMCMD_DISPLAY_FADING_IN:
        fclShopListDrawRowFadeIn(x, y, alpha, owner, link);
        break;
    case NMCMD_DISPLAY_FADING_OUT:
        work = nmContextManager(owner)->work;
        fclShopListDrawRowFadeOut(x + work->originX, y + work->originY, alpha, owner, link);
        break;
    case NMCMD_DISPLAY_SHOWN:
        fclShopListDrawRowShown(x, y, alpha, owner, link);
        break;
    }
}

/* Row draw callback of the police-box BUY and SELL lists.
 * Row background + fclShopDrawListRow variants. */
// FUN_003F86A0
void fclShopListDrawRowWeapon(s32 x, s32 y, u32 alpha, void* context, void* node)
{
    FclShopListOwner * owner = context;
    FclShopListLink * link = node;
    FclShopListWork *work;

    work = nmContextManager(owner)->work;
    switch (nmCmdListGetDisplayState(owner)) {
    case NMCMD_DISPLAY_FADING_IN:
        if (owner->list.cursor == link) {
            fclDrawPackSprite(x, y, 0.0f, alpha, 0x25, 0);
            fclShopDrawListRow(x, y, alpha, owner, link, 1);
        } else {
            fclShopDrawListRow(x, y, alpha, owner, link, 0);
        }
        break;
    case NMCMD_DISPLAY_FADING_OUT:
        x += work->originX;
        y += work->originY;
        if (owner->list.cursor == link) {
            fclDrawPackSprite(x, y, 0.0f, alpha, 0x25, 0);
            fclShopDrawListRow(x, y, alpha, owner, link, 1);
        } else {
            fclShopDrawListRow(x, y, alpha, owner, link, 0);
        }
        break;
    case NMCMD_DISPLAY_SHOWN: {
        s16 icons[3][4] = {{45, 49, 48, 46}, {43, 47, 46, 44}, {43, 47, 46, 44}};
        FclShopListWork *modeWork = nmContextManager(owner)->work;
        FclShopListNode *row = ((FclShopListMeta *)link->obj)->data;

        if ((row->flags & FCL_SHOP_ROW_ON_SALE) != 0) {
            fclDrawPackSprite(x, y, 0.0f, alpha, icons[modeWork->shopMode][0], 0);
            if ((row->flags & FCL_SHOP_ROW_SALE_50) != 0) {
                fclDrawPackSprite(x, y, 0.0f, alpha, icons[modeWork->shopMode][2], 0);
            } else if ((row->flags & FCL_SHOP_ROW_SALE_30) != 0) {
                fclDrawPackSprite(x, y, 0.0f, alpha, icons[modeWork->shopMode][1], 0);
            }
            fclDrawPackSprite(x, y, 0.0f, alpha, icons[modeWork->shopMode][3], 0);
        }
        if (owner->list.cursor == link) {
            if ((work->flags & FCL_LIST_WORK_CURSOR_HIDDEN) == 0) {
                fclDrawPackSprite(x, y, 0.0f, alpha, 0x25, 0);
            }
            fclShopDrawListRow(x, y, alpha, owner, link, 1);
        } else {
            fclShopDrawListRow(x, y, alpha, owner, link, 0);
        }
        break;
    }
    }
}

/* Draws one row of the shop list by display state.
 * While the list fades in (state 12) the row slides in from 30 px left over 5 frames, staggered by its distance from
 * the top row, and the cursor row fades its highlight sprite in; otherwise the row is drawn in place. */
static inline void fclShopDrawSlidingStock(s32 x, s32 y, u32 alpha, FclShopListOwner *owner, FclShopListLink *link, s32 cursorSprite)
{
    FclShopListWork *work;
    s32 step;
    u32 fade;

    fade = 0;
    step = 0;
    work = nmContextManager(owner)->work;
    switch (nmCmdListGetDisplayState(owner)) {
    case NMCMD_DISPLAY_FADING_IN: {
        NmManager *manager;
        FclShopListMeta *top;
        FclShopListMeta *meta;
        s32 frame;
        s32 distance;
        s32 drawX;
        s32 drawAlpha;
        manager = owner->work;
        frame = manager->fadeFrame;
        top = manager->topNode->obj;
        meta = link->obj;
        distance = meta->index - top->index;
        if (frame >= distance) {
            step = frame - distance;
            if (step >= 5) {
                step = 5;
            }
        }
        drawX = x - (30 - step * 30 / 5);
        drawAlpha = step * 255 / 5;
        if (frame >= 4) {
            s32 cursorStep = frame - 4;
            if (cursorStep >= 5) {
                cursorStep = 5;
            }
            fade = cursorStep * 255 / 5;
        }
        if (owner->list.cursor == link) {
            fclDrawPackSprite(x, y, 0.0f, fade, cursorSprite, 0);
            fclShopDrawListRow(drawX, y, drawAlpha, owner, link, 1);
        } else {
            fclShopDrawListRow(drawX, y, drawAlpha, owner, link, 0);
        }
        break;
    }
    case NMCMD_DISPLAY_FADING_OUT: {
        s32 shiftedX = x + work->originX;
        s32 shiftedY = y + work->originY;
        if (owner->list.cursor == link) {
            fclDrawPackSprite(shiftedX, shiftedY, 0.0f, alpha, cursorSprite, 0);
            fclShopDrawListRow(shiftedX, shiftedY, alpha, owner, link, 1);
        } else {
            fclShopDrawListRow(shiftedX, shiftedY, alpha, owner, link, 0);
        }
        break;
    }
    case NMCMD_DISPLAY_SHOWN: {
        s16 icons[3][4] = {{45, 49, 48, 46}, {43, 47, 46, 44}, {43, 47, 46, 44}};
        FclShopListWork *modeWork = nmContextManager(owner)->work;
        FclShopListNode *row = ((FclShopListMeta *)link->obj)->data;

        if ((row->flags & FCL_SHOP_ROW_ON_SALE) != 0) {
            fclDrawPackSprite(x, y, 0.0f, alpha, icons[modeWork->shopMode][0], 0);
            if ((row->flags & FCL_SHOP_ROW_SALE_50) != 0) {
                fclDrawPackSprite(x, y, 0.0f, alpha, icons[modeWork->shopMode][2], 0);
            } else if ((row->flags & FCL_SHOP_ROW_SALE_30) != 0) {
                fclDrawPackSprite(x, y, 0.0f, alpha, icons[modeWork->shopMode][1], 0);
            }
            fclDrawPackSprite(x, y, 0.0f, alpha, icons[modeWork->shopMode][3], 0);
        }
        if (owner->list.cursor == link) {
            if ((work->flags & FCL_LIST_WORK_CURSOR_HIDDEN) == 0) {
                fclDrawPackSprite(x, y, 0.0f, alpha, cursorSprite, 0);
            }
            fclShopDrawListRow(x, y, alpha, owner, link, 1);
        } else {
            fclShopDrawListRow(x, y, alpha, owner, link, 0);
        }
        break;
    }
    }
}

/* measured: 003F8A00 nd 9 -> 0; keep the slide and cursor fade stages distinct. */
#pragma push
#pragma opt_propagation off
// FUN_003F8A00
void fclShopListDrawRowAccessory(s32 x, s32 y, u32 alpha, void* context, void* node)
{
    FclShopListOwner * owner = context;
    FclShopListLink * link = node;
    fclShopDrawSlidingStock(x, y, alpha, owner, link, 0x23);
}
#pragma pop
#pragma opt_propagation reset

/* measured: 003F8E10 nd 9 -> 0; keep the slide and cursor fade stages distinct. */
#pragma push
#pragma opt_propagation off
// FUN_003F8E10
void fclShopListDrawRowDrugstore(s32 x, s32 y, u32 alpha, void* context, void* node)
{
    FclShopListOwner * owner = context;
    FclShopListLink * link = node;
    fclShopDrawSlidingStock(x, y, alpha, owner, link, 0x27);
}
#pragma pop
#pragma opt_propagation reset

/* measured: 003F9220 nd 9 -> 0; keep the slide and cursor fade stages distinct. */
#pragma push
#pragma opt_propagation off
/* Row draw callback of the company BUY and SELL lists. */
// FUN_003F9220
void fclShopListDrawRowCompany(s32 x, s32 y, u32 alpha, void* context, void* node)
{
    FclShopListOwner * owner = context;
    FclShopListLink * link = node;
    FclShopListWork *work;
    s32 step;
    u32 fade;

    fade = 0;
    step = 0;
    work = nmContextManager(owner)->work;
    switch (nmCmdListGetDisplayState(owner)) {
    case NMCMD_DISPLAY_FADING_IN: {
        NmManager *manager;
        FclShopListMeta *top;
        FclShopListMeta *meta;
        s32 frame;
        s32 distance;
        s32 drawX;
        s32 drawAlpha;
        manager = owner->work;
        frame = manager->fadeFrame;
        top = manager->topNode->obj;
        meta = link->obj;
        distance = meta->index - top->index;
        if (frame >= distance) {
            step = frame - distance;
            if (step >= 5) {
                step = 5;
            }
        }
        drawX = x - (30 - step * 30 / 5);
        drawAlpha = step * 255 / 5;
        if (frame >= 4) {
            s32 cursorStep = frame - 4;
            if (cursorStep >= 5) {
                cursorStep = 5;
            }
            fade = cursorStep * 255 / 5;
        }
        if (owner->list.cursor == link) {
            fclDrawPackSprite(x, y, 0.0f, fade, 0x17, 0);
            fclShopDrawListRow(drawX, y, drawAlpha, owner, link, 1);
        } else {
            fclShopDrawListRow(drawX, y, drawAlpha, owner, link, 0);
        }
        break;
    }
    case NMCMD_DISPLAY_FADING_OUT:
        x += work->originX;
        y += work->originY;
        if (owner->list.cursor == link) {
            fclDrawPackSprite(x, y, 0.0f, alpha, 0x17, 0);
            fclShopDrawListRow(x, y, alpha, owner, link, 1);
        } else {
            fclShopDrawListRow(x, y, alpha, owner, link, 0);
        }
        break;
    case NMCMD_DISPLAY_SHOWN:
        if (owner->list.cursor == link) {
            if ((work->flags & FCL_LIST_WORK_CURSOR_HIDDEN) == 0) {
                fclDrawPackSprite(x, y, 0.0f, alpha, 0x17, 0);
            }
            fclShopDrawListRow(x, y, alpha, owner, link, 1);
        } else {
            fclShopDrawListRow(x, y, alpha, owner, link, 0);
        }
        break;
    }
}
#pragma pop
#pragma opt_propagation reset

/* measured: 003F9510 nd 39 -> 0; preserve the byte opacity and the selected icon loads. */
#pragma push
#pragma opt_propagation off
/* Row draw callback of the antique-shop lists. */
// FUN_003F9510
void fclShopListDrawRowAntique(s32 x, s32 y, u32 alpha, void* context, void* node)
{
    FclShopListOwner * owner = context;
    FclShopListLink * link = node;
    u32 fade = 0;
    s32 step = 0;
    FclShopListWork *work;
    s32 mode = 0;
    FclShopStockDraw draw;
    s32 cursor;
    s32 iconIds[3] = {110, 111, 136};
    work = nmContextManager(owner)->work;
    switch (work->listKind) {
    case FCL_SPECIAL_LIST_TRADE_DEFAULT:
    case FCL_SPECIAL_LIST_TRADE_ALTERNATE:
        mode = 2;
        cursor = 1;
        draw = fclShopDrawListRow;
        break;
    case FCL_SPECIAL_LIST_FUSION_BASE:
        mode = 6;
        cursor = 1;
        draw = fclShopDrawListRow;
        break;
    case FCL_SPECIAL_LIST_FUSION_PERSONAS:
        mode = 2;
        cursor = 2;
        draw = fclShopDrawFusionPersonaRow;
        break;
    default:
        cursor = 0;
        draw = fclShopDrawListRow;
        break;
    }
    switch (nmCmdListGetDisplayState(owner)) {
    case NMCMD_DISPLAY_FADING_IN: {
        NmManager *manager;
        FclShopListMeta *top;
        FclShopListMeta *meta;
        s32 frame;
        s32 distance;
        s32 drawX;
        s32 drawAlpha;
        manager = owner->work;
        frame = manager->fadeFrame;
        top = manager->topNode->obj;
        meta = link->obj;
        distance = meta->index - top->index;
        if (frame >= distance) {
            step = frame - distance;
            if (step >= 5) {
                step = 5;
            }
        }
        drawX = x - (30 - step * 30 / 5);
        drawAlpha = step * 255 / 5;
        if (frame >= 4) {
            s32 cursorStep = frame - 4;
            if (cursorStep >= 5) {
                cursorStep = 5;
            }
            fade = cursorStep * 255 / 5;
        }
        if (owner->list.cursor == link) {
            f32 depth = 0.0f;
            u8 opacity = fade;
            s32 icon = iconIds[cursor];
            fclDrawPackSprite(x, y, depth, opacity, icon, 0);
            draw(drawX, y, drawAlpha, owner, link, mode | FCL_LIST_ROW_SELECTED);
        } else {
            draw(drawX, y, drawAlpha, owner, link, mode);
        }
        break;
    }
    case NMCMD_DISPLAY_FADING_OUT:
        x += work->originX;
        y += work->originY;
        if (owner->list.cursor == link) {
            f32 depth = 0.0f;
            u8 opacity = alpha;
            s32 icon = iconIds[cursor];
            fclDrawPackSprite(x, y, depth, opacity, icon, 0);
            draw(x, y, alpha, owner, link, mode | FCL_LIST_ROW_SELECTED);
        } else {
            draw(x, y, alpha, owner, link, mode);
        }
        break;
    case NMCMD_DISPLAY_SHOWN:
        if (owner->list.cursor == link) {
            if ((work->flags & FCL_LIST_WORK_CURSOR_HIDDEN) == 0) {
                f32 depth = 0.0f;
                u8 opacity = alpha;
                s32 icon = iconIds[cursor];
                fclDrawPackSprite(x, y, depth, opacity, icon, 0);
            }
            draw(x, y, alpha, owner, link, mode | FCL_LIST_ROW_SELECTED);
        } else {
            draw(x, y, alpha, owner, link, mode);
        }
        break;
    }
}
#pragma pop
#pragma opt_propagation reset

/* True unless the item id is in a hidden id range (such items are not listed for sale).
 * Scans sFclShopHiddenIdRanges (16 FclShopIdRange rows: [lo, hi], hi 0 = the single id lo; the header documents it as
 * 'ids a shop never offers') and returns 0 when the id falls in one, else 1. */
// Provisional name: the 16 hidden id ranges (0x1000-0x100b, 0xfb2, 0xfe5-0xfeb, 0x1043-0x1047, 0xfc8) may mean "never listed in the SELL list" rather than "cannot be sold"
// FUN_003F98F0
u32 fclShopIsIdSellable(u16 itemId)
{
    const FclShopIdRange *range;
    u32 i;
    s32 id;
    u16 hi;

    range = sFclShopHiddenIdRanges;
    i = 0;
    id = itemId;
    for (; i < 16; range++, i++) {
        K_ASSERT(!(range->lo == 0 && range->hi != 0), 0xe12);
        hi = range->hi;
        if (hi != 0) {
            if (!(id < range->lo)) {
                if (id <= (hi & 0xffff)) {
                    return 0;
                }
            }
        } else if (id == range->lo) {
            return 0;
        }
    }
    return 1;
}

/* Add the hero's equipment (filtered by a mask) to a list as rows.
 * For each of the hero's 300 equipment slots whose mask bits (datGetEquipmentType) intersect `mask` and that is not hidden
 * (fclShopIsIdSellable) builds the item (fclShopMakeItemFromEquipSlot) and adds a list row; the currently equipped slot gets
 * flags 0x10. */
// FUN_003F99D0
u32 fclShopAddOwnedEquipRows(FclShopListOwner *owner,u32 mask)
{
  FclShopListNode *node;
  u32 price;
  short equipIdx;
  FclShopListLink *link;
  u32 bits;
  int ok;
  int slot;
  FclShopItem item;

  for (slot = 0; slot < 300; slot = (u32)((int)slot + 1)) {
    bits = datGetEquipmentType(PC_HERO,slot);
    if ((((mask & bits) != 0) && ((ok = fclShopMakeItemFromEquipSlot(PC_HERO,&item,slot)) != 0)) &&
       ((ok = fclShopIsIdSellable(slot & 0xffff)) != 0)) {
      link = (FclShopListLink *)nmCmdListAddItem(owner,owner->list.count + 1,0x20,0);
      node = (FclShopListNode *)((FclShopListMeta *)link->obj)->data;
      memcpy(&node->item,&item,0x1c);
      if (((item.attrs & FCL_SHOP_ATTR_EQUIPMENT) != 0) &&
         ((equipIdx = datGetEquipmentIdx(PC_HERO,(short)((s32)(item.attrs & FCL_SHOP_ATTR_CATEGORY_MASK) >> 8))) ==
          slot)) {
        node->flags = node->flags | FCL_SHOP_ROW_DIM;
        node->flags = node->flags | FCL_SHOP_ROW_CURRENT;
      }
      price = node->item.price;
      node->item.price = (int)price >> 2;
      if ((int)price >> 2 < 1) {
        node->item.price = 1;
      }
    }
  }
  return 0;
}

// FUN_003F9B20
u32 fclShopRefreshSellRow(NmContext* ctx, NmNode* selected)
{
    FclShopListNode* row = ((FclShopListMeta*)selected->obj)->data;

    if ((row->item.attrs & FCL_SHOP_ATTR_NON_EQUIPMENT) != 0) {
        row->item.count = fclShopCountOwned(row->item.id);
    } else {
        if (datGetEquipmentId(PC_HERO, row->item.slot) != 0) {
            row->item.count = 1;
        } else {
            row->item.count = 0;
        }
    }
    if (row->item.count == 0) {
        nmCmdListRemoveItem(ctx, selected);
    }
    return 0;
}

// Window was wrongly 784B (should be 400B) - see fclShopCompareSellRows split below.
// Full logic rewritten from retail disasm: if/else order, switch-based
// dispatch, and int/long typing all fixed. Residual: register-bank
// choice for param_1/param_2 (s2/s1 in retail vs s5/s4 here).
// Exact remaining words are the +164/+168/+172 ordering of the $s3 sign extension
// and the independent initialization of $s5; their values and uses are identical.
// Provisional name: what the category sort keys order by is read from the code
// FUN_003F9CB0
s32 fclShopCompareSellRows(const void *leftEntry, const void *rightEntry)
{
    FclShopListLink *const *linkA = (FclShopListLink *const *)leftEntry;
    FclShopListLink *const *linkB = (FclShopListLink *const *)rightEntry;
  FclShopListNode *nodeA;
  FclShopListNode *nodeB;
  s32 result;
  s32 flagA;
  s32 flagB;
  s32 keyA;
  s32 keyB;
  s32 attrsA;
  s32 attrsB;

  nodeA = (FclShopListNode *)((FclShopListMeta *)(*linkA)->obj)->data;
  nodeB = (FclShopListNode *)((FclShopListMeta *)(*linkB)->obj)->data;
  flagB = (nodeB->flags & 0x40) == 0;
  flagA = (nodeA->flags & 0x40) == 0;
  result = flagB - flagA;
  if (result == 0) {
    attrsB = nodeB->item.attrs;
    attrsA = nodeA->item.attrs;
    result = (attrsA & FCL_SHOP_ATTR_KIND_MASK) - (attrsB & FCL_SHOP_ATTR_KIND_MASK);
    if (result == 0) {
      switch ((attrsB & FCL_SHOP_ATTR_CATEGORY_MASK) >> 8) {
      case FCL_SHOP_CAT_WEAPON:
        keyB = nodeB->item.stat[0];
        break;
      case FCL_SHOP_CAT_ARMOR:
        keyB = nodeB->item.stat[2];
        break;
      case FCL_SHOP_CAT_FOOTWEAR:
        keyB = nodeB->item.stat[3];
        break;
      case FCL_SHOP_CAT_ITEM:
        keyB = 0x98967f - nodeB->item.price;
        break;
      default:
        keyB = 0;
        break;
      }
      switch ((attrsA & FCL_SHOP_ATTR_CATEGORY_MASK) >> 8) {
      case FCL_SHOP_CAT_WEAPON:
        keyA = nodeA->item.stat[0];
        break;
      case FCL_SHOP_CAT_ARMOR:
        keyA = nodeA->item.stat[2];
        break;
      case FCL_SHOP_CAT_FOOTWEAR:
        keyA = nodeA->item.stat[3];
        break;
      case FCL_SHOP_CAT_ITEM:
        keyA = 0x98967f - nodeA->item.price;
        break;
      default:
        keyA = 0;
        break;
      }
      result = keyB - keyA;
      if (result == 0) {
        result = nodeB->item.id - nodeA->item.id;
      }
    }
  }
  return result;
}

// Hidden sibling: only referenced via nmCmdListSortItems(task,0x3f9cb0,0) as a
// raw callback pointer literal in fclShopCreateSellList below, never via jal, so
// Ghidra's boundary scan absorbed it into fclShopRefreshSellRow's window (784B
// instead of the true 400B). Splitting it out here as its own function
// per the p3-window-nullsub-discovery Case C procedure.
typedef struct FclShopMenuUpdateCallbacks {
    NmUpdateCallback fn[8];
} FclShopMenuUpdateCallbacks;

typedef struct FclShopMenuDrawCallbacks {
    NmDrawCallback fn[8];
} FclShopMenuDrawCallbacks;

typedef struct FclShopMenuItemCallbacks {
    NmItemCallback fn[8];
} FclShopMenuItemCallbacks;

static const FclShopMenuUpdateCallbacks sFclStockUpdatePreset = {{
    fclShopListUpdateWeapon, fclShopListUpdateAccessory, fclShopListUpdateDrugstore,
    fclShopListUpdateCompany, fclShopListUpdateAntique, fclShopListUpdateAccessory,
    fclShopListUpdateAccessory, fclShopListUpdateAccessory
}};

static const FclShopMenuDrawCallbacks sFclStockDrawPreset = {{
    fclShopListDrawPanelWeapon, fclShopListDrawPanelAccessory, fclShopListDrawPanelDrugstore,
    fclShopListDrawPanelCompany, fclShopListDrawPanelAccessory, fclShopListDrawPanelAccessory,
    fclShopListDrawPanelAccessory, fclShopListDrawPanelAccessory
}};

static const FclShopMenuItemCallbacks sFclStockItemPreset = {{
    fclShopListDrawRowWeapon, fclShopListDrawRowAccessory, fclShopListDrawRowDrugstore,
    fclShopListDrawRowCompany, fclShopListDrawRowDefault, fclShopListDrawRowDefault,
    fclShopListDrawRowDefault, fclShopListDrawRowDefault
}};
/* Create the SELL item list of a shop.
 * Creates the list context (nmCmdListCreate), adds the hero's sellable equipment (fclShopAddOwnedEquipRows) and
 * consumables (fclShopMakeItemFromConsumable per consumable id), sorts with fclShopCompareSellRows and installs the SELL list callbacks. */
// FUN_003F9E30
NmContext *fclShopCreateSellList(s32 mode)
{
    s32 positions[8][2] = {{42, 80}, {42, 74}, {42, 80}, {22, 67}, {22, 67}, {22, 67}, {22, 67}, {22, 67}};
    NmContext *owner;
    FclShopListWork *work;
    s32 itemId;
    /* Retail stacks the three aligned callback tables at 0x70, 0x90 and 0xb0. */
    struct {
        FclShopItem item;
        FclShopMenuItemCallbacks itemFns __attribute__((aligned(16)));
        FclShopMenuDrawCallbacks drawFns;
        FclShopMenuUpdateCallbacks updateFns;
    } rows;

    owner = nmCmdListCreate(0, 0x58, 5, 0x1a);
    work = nmContextManager(owner)->work;
    work->shopMode = mode;
    work->listKind = -1;
    fclShopAddOwnedEquipRows(owner, 0x7ffff);
    for (itemId = 4000; itemId < ITEM_END; itemId++) {
        if (itemId - 4000 >= 300) {
            break;
        }
        if (fclShopMakeItemFromConsumable(&rows.item, itemId) != 0 && fclShopIsIdSellable((u16)itemId) != 0) {
            NmNode *link = nmCmdListAddItem(owner, owner->list.count + 1, sizeof(FclShopListNode), 0);
            FclShopListNode *entry = ((FclShopListMeta *)link->obj)->data;
            memcpy(&entry->item, &rows.item, sizeof(rows.item));
            entry->item.price >>= 2;
            if (entry->item.price <= 0) {
                entry->item.price = 1;
            }
        }
    }
    nmCmdListSortItems(owner, fclShopCompareSellRows, 0);
    nmCmdListRequestOpen(owner);
    {
        rows.updateFns = sFclStockUpdatePreset;
        rows.drawFns = sFclStockDrawPreset;
        rows.itemFns = sFclStockItemPreset;
        nmCmdListSetUpdateCallback(owner, rows.updateFns.fn[mode]);
        nmCmdListSetDrawCallback(owner, rows.drawFns.fn[mode]);
        nmCmdListSetItemCallback(owner, rows.itemFns.fn[mode]);
    }
    nmCmdListSetPosition(owner, positions[mode][0], positions[mode][1]);
    nmContextManager(owner)->fadeInFrames = 20;
    nmContextManager(owner)->fadeOutFrames = 10;
    return owner;
}

// FUN_003FA0D0
u32 fclShopSellListStep(FclShopListOwner *task)
{
    u32 result = fclShopListUpdateIsClosed(task);

    if (nmCmdListGetMovedDown(task) != 0 || nmCmdListGetMovedUp(task) != 0) {
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
    }
    if (nmCmdListWasPagedDown(task) != 0 || nmCmdListWasPagedUp(task) != 0) {
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_PAGE);
    }
    return result;
}

// FUN_003FA190
u32 fclShopListHideCursor(FclShopListOwner *owner)
{
    FclShopUiWork *work = nmContextManager(owner)->work;

    work->flags |= FCL_LIST_WORK_CURSOR_HIDDEN;
    return 0;
}

// FUN_003FA1B0
u32 fclShopListShowCursor(FclShopListOwner *owner)
{
    FclShopUiWork *work = nmContextManager(owner)->work;

    work->flags &= ~(u32)FCL_LIST_WORK_CURSOR_HIDDEN;
    return 0;
}

// FUN_003FA1E0


u32 fclShopListUpdateIsClosed(NmContext *task)
{
  return nmCmdListUpdate(task) == NMCMD_UPDATE_CLOSED_FINISHED;
}

/* Per-frame update callback of the police-box BUY and SELL lists. */
// FUN_003FA210
void fclShopListUpdateWeapon(void* context)
{
    FclShopListOwner* owner = context;
    FclShopSlideWork* work = nmContextManager(owner)->work;
    s16 frame;
    s32 step;

    switch (nmCmdListGetDisplayState(owner)) {
    case NMCMD_DISPLAY_FADING_IN:
        frame = nmContextManager(owner)->fadeFrame;
        work->pose.x = 0;
        work->pose.y = 0;
        if (frame < 6) {
            work->pose.alpha = (s16)(s32)((f32)(frame * 0xff) / 5.0f);
        } else {
            work->pose.alpha = 0xff;
        }
        frame = nmContextManager(owner)->fadeFrame;
        if (frame < 6) {
            work->panelX = 0xff38;
            work->panelAlpha = 0;
        } else {
            step = frame - 6;
            if (step < 5) {
                work->panelX = (s16)(s32)((f32)(step * 0x8c) / 4.0f + -140.0f);
                work->panelY = 0;
                work->panelAlpha = 0xff;
            }
        }
        frame = nmContextManager(owner)->fadeFrame;
        if (frame < 8) {
            work->scaleAlpha = 0;
        } else {
            step = frame - 8;
            if (step < 6) {
                work->scaleAlpha = 0xff;
                work->scale = gFldShadowFarScale + (gFclShopZoomInRise * (f32)step) / 5.0f;
            }
        }
        if (frame >= 0xd) {
            step = frame - 0xd;
            if (step < 5) {
                work->tilt = (s16)(s32)((f32)(step * -3) / 4.0f + 3.0f);
                work->scale = gFclShopZoomSettleFrom + (gFclShopZoomSettleDrop * (f32)step) / 4.0f;
            }
        }
        break;
    case NMCMD_DISPLAY_FADING_OUT:
        frame = nmContextManager(owner)->fadeFrame;
        if (frame < 0xb) {
            work->pose.x = (s16)(s32)((f32)(frame * -0xa0) / 10.0f);
        } else {
            work->pose.x = -160;
        }
        if (frame < 6) {
            work->pose.alpha = (s16)(s32)((f32)(frame * -0xff) / 5.0f + 255.0f);
        } else {
            work->pose.alpha = 0;
        }
        break;
    case NMCMD_DISPLAY_SHOWN:
    default:
        break;
    }
}

/* Per-frame update callback of the accessory BUY and SELL lists. */
// FUN_003FA520
void fclShopListUpdateAccessory(void* context)
{
    FclShopListOwner* owner = context;
    FclShopSlideWork* work = nmContextManager(owner)->work;
    s16 frame;
    s32 step;
    u32 state;

    state = nmCmdListGetDisplayState(owner);
    if (state != NMCMD_DISPLAY_SHOWN) {
        switch (state) {
        case NMCMD_DISPLAY_FADING_IN:
            frame = nmContextManager(owner)->fadeFrame;
            work->pose.x = 0;
            work->pose.y = 0;
            if (frame < 6) {
                work->pose.alpha = (s16)(s32)((f32)(frame * 0xff) / 5.0f);
            } else {
                work->pose.alpha = 0xff;
            }
            frame = nmContextManager(owner)->fadeFrame;
            if (frame < 5) {
                work->panelX = (s16)(s32)((f32)(frame * 0xa0) / 4.0f + -160.0f);
                work->panelY = 0;
                work->panelAlpha = 0xff;
            }
            frame = nmContextManager(owner)->fadeFrame;
            if (frame < 8) {
                work->scaleAlpha = 0;
            } else {
                step = frame - 8;
                if (step < 6) {
                    work->scaleAlpha = 0xff;
                    work->scale = gFldShadowFarScale + (gFclShopZoomInRise * (f32)step) / 5.0f;
                }
            }
            if (frame >= 0xd) {
                step = frame - 0xd;
                if (step < 5) {
                    work->tilt = (s16)(s32)((f32)(step * -3) / 4.0f + 3.0f);
                    work->scale = gFclShopZoomSettleFrom + (gFclShopZoomSettleDrop * (f32)step) / 4.0f;
                }
            }
            break;
        case NMCMD_DISPLAY_FADING_OUT:
            frame = nmContextManager(owner)->fadeFrame;
            if (frame < 0xb) {
                work->pose.x = (s16)(s32)((f32)(frame * -0xa0) / 10.0f);
            } else {
                work->pose.x = -0xa0;
            }
            if (frame < 6) {
                work->pose.alpha = (s16)(s32)((f32)(frame * -0xff) / 5.0f + 255.0f);
            } else {
                work->pose.alpha = 0;
            }
        }
    }
}

/* Per-frame update callback of the pharmacy BUY and SELL lists. */
// FUN_003FA800
void fclShopListUpdateDrugstore(void* context)
{
    FclShopListOwner* owner = context;
    FclShopSlideWork* work = nmContextManager(owner)->work;
    s16 frame;
    s32 step;
    u32 state;

    state = nmCmdListGetDisplayState(owner);
    if (state != NMCMD_DISPLAY_SHOWN) {
        switch (state) {
        case NMCMD_DISPLAY_FADING_IN:
            frame = nmContextManager(owner)->fadeFrame;
            work->pose.x = 0;
            work->pose.y = 0;
            if (frame < 6) {
                work->pose.alpha = (s16)(s32)((f32)(frame * 0xff) / 5.0f);
            } else {
                work->pose.alpha = 0xff;
            }
            frame = nmContextManager(owner)->fadeFrame;
            if (frame < 5) {
                work->panelX = (s16)(s32)((f32)(frame * 0xa0) / 4.0f + -160.0f);
                work->panelY = 0;
                work->panelAlpha = 0xff;
            }
            frame = nmContextManager(owner)->fadeFrame;
            if (frame < 8) {
                work->scaleAlpha = 0;
            } else {
                step = frame - 8;
                if (step < 6) {
                    work->scaleAlpha = 0xff;
                    work->scale = gFldShadowFarScale + (gFclShopZoomInRise * (f32)step) / 5.0f;
                }
            }
            if (frame >= 0xd) {
                step = frame - 0xd;
                if (step < 5) {
                    work->tilt = (s16)(s32)((f32)(step * -3) / 4.0f + 3.0f);
                    work->scale = gFclShopZoomSettleFrom + (gFclShopZoomSettleDrop * (f32)step) / 4.0f;
                }
            }
            break;
        case NMCMD_DISPLAY_FADING_OUT:
            frame = nmContextManager(owner)->fadeFrame;
            if (frame < 0xb) {
                work->pose.x = (s16)(s32)((f32)(frame * -0xa0) / 10.0f);
            } else {
                work->pose.x = -0xa0;
            }
            if (frame < 6) {
                work->pose.alpha = (s16)(s32)((f32)(frame * -0xff) / 5.0f + 255.0f);
            } else {
                work->pose.alpha = 0;
            }
        }
    }
}

/* Per-frame update callback of the company BUY and SELL lists. */
// FUN_003FAAE0
void fclShopListUpdateCompany(void* context)
{
    FclShopListOwner* owner = context;
    FclShopSlideWork* work = nmContextManager(owner)->work;
    s16 frame;
    s32 step;
    u32 state;

    state = nmCmdListGetDisplayState(owner);
    if (state != NMCMD_DISPLAY_SHOWN) {
        switch (state) {
        case NMCMD_DISPLAY_FADING_IN:
            frame = nmContextManager(owner)->fadeFrame;
            work->pose.x = 0;
            work->pose.y = 0;
            if (frame < 6) {
                work->pose.alpha = (s16)(s32)((f32)(frame * 0xff) / 5.0f);
            } else {
                work->pose.alpha = 0xff;
            }
            frame = nmContextManager(owner)->fadeFrame;
            if (frame < 5) {
                work->panelX = (s16)(s32)((f32)(frame * 0xa0) / 4.0f + -160.0f);
                work->panelY = 0;
                work->panelAlpha = 0xff;
            }
            frame = nmContextManager(owner)->fadeFrame;
            if (frame < 8) {
                work->scaleAlpha = 0;
            } else {
                step = frame - 8;
                if (step < 6) {
                    work->scaleAlpha = 0xff;
                    work->scale = gFldShadowFarScale + (gFclShopZoomInRise * (f32)step) / 5.0f;
                }
            }
            if (frame >= 0xd) {
                step = frame - 0xd;
                if (step < 5) {
                    work->tilt = (s16)(s32)((f32)(step * -3) / 4.0f + 3.0f);
                    work->scale = gFclShopZoomSettleFrom + (gFclShopZoomSettleDrop * (f32)step) / 4.0f;
                }
            }
            break;
        case NMCMD_DISPLAY_FADING_OUT:
            frame = nmContextManager(owner)->fadeFrame;
            if (frame < 0xb) {
                work->pose.x = (s16)(s32)((f32)(frame * -0xa0) / 10.0f);
            } else {
                work->pose.x = -0xa0;
            }
            if (frame < 6) {
                work->pose.alpha = (s16)(s32)((f32)(frame * -0xff) / 5.0f + 255.0f);
            } else {
                work->pose.alpha = 0;
            }
        }
    }
}

/* Per-frame update callback of the antique-shop lists. */
// FUN_003FADC0
void fclShopListUpdateAntique(void* context)
{
    FclShopListOwner* owner = context;
    FclShopSlideWork* work = nmContextManager(owner)->work;
    s16 frame;
    s32 step;
    u32 state;

    state = nmCmdListGetDisplayState(owner);
    switch (state) {
    case NMCMD_DISPLAY_FADING_IN:
        frame = nmContextManager(owner)->fadeFrame;
        work->pose.x = 0;
        work->pose.y = 0;
        if (frame < 6) {
            work->pose.alpha = (s16)(s32)((f32)(frame * 0xff) / 5.0f);
        } else {
            work->pose.alpha = 0xff;
        }
        frame = nmContextManager(owner)->fadeFrame;
        if (frame < 6) {
            work->panelX = -200;
            work->panelAlpha = 0;
        } else {
            step = frame - 6;
            if (step < 5) {
                work->panelX = (s16)(s32)((f32)(step * 0x8c) / 4.0f + -140.0f);
                work->panelY = 0;
                work->panelAlpha = 0xff;
            }
        }
        frame = nmContextManager(owner)->fadeFrame;
        if (frame < 1) {
            work->scaleAlpha = 0;
        } else {
            step = frame - 1;
            if (step < 6) {
                work->scaleAlpha = 0xff;
                work->scale = gFldShadowFarScale + (gFclShopZoomInRise * (f32)step) / 5.0f;
            }
        }
        if (!(frame < 6)) {
            step = frame - 5;
            if (step < 4) {
                work->tilt = (s16)(s32)((f32)(step * -3) / 3.0f + 3.0f);
                work->scale = gFclShopZoomSettleFrom + (gFclShopZoomSettleDrop * (f32)step) / 3.0f;
            }
        }
        break;
    case NMCMD_DISPLAY_FADING_OUT:
        frame = nmContextManager(owner)->fadeFrame;
        if (frame < 0xb) {
            work->pose.x = (s16)(s32)((f32)(frame * -0xa0) / 10.0f);
        } else {
            work->pose.x = -160;
        }
        if (frame < 6) {
            work->pose.alpha = (s16)(s32)((f32)(frame * -0xff) / 5.0f + 255.0f);
        } else {
            work->pose.alpha = 0;
        }
        break;
    case NMCMD_DISPLAY_SHOWN:
        break;
    }
}


/* Open the quantity picker for a buy or sell.
 * Asserts the picker, sets flags 1 (active) and 2 (buying) or 4 (selling), value 1, state 1, zero alphas, and the max
 * quantity from money / price, 99 minus owned and the shop stock history (datGetPairCounter). */
// FUN_003FB0C0
void fclShopQuantityOpen(FclShopQuantity *quantity,u32 selling)
{
  u32 flags;
  DatPairKey lookup;
  int limit;
  int stock;

  if (quantity == 0) {
    K_Assert("fclShopMisc.c",0xffa);
  }
  quantity->flags = quantity->flags | FCL_QUANTITY_ACTIVE;
  quantity->value = 1;
  quantity->state = 1;
  quantity->alpha = 0;
  quantity->upAlpha = 0;
  quantity->downAlpha = 0;
  if (selling != 0) {
    quantity->flags = quantity->flags | FCL_QUANTITY_SELLING;
  }
  else {
    quantity->flags = quantity->flags | FCL_QUANTITY_BUYING;
  }
  flags = quantity->flags;
  if ((flags & FCL_QUANTITY_BUYING) != 0) {
    limit = 99;
    if (quantity->item.price != 0) {
      limit = datGetMoney();
      limit = (u32)limit / quantity->item.price;
    }
    if (99 < limit + quantity->item.count) {
      limit = 99 - quantity->item.count;
    }
    lookup.low = fclShopGetMode();
    lookup.high = 0;
    stock = datGetPairCounter(lookup,quantity->item.id);
    if ((stock != -1) && (stock < limit)) {
      limit = stock;
    }
    if (quantity->value >= limit) {
      quantity->flags = quantity->flags | FCL_QUANTITY_AT_MAX;
    }
    else {
      quantity->flags = quantity->flags & ~(u32)FCL_QUANTITY_AT_MAX;
    }
  }
  else {
    if ((flags & FCL_QUANTITY_SELLING) != 0) {
      if ((long)quantity->value >= (long)quantity->item.count) {
        quantity->flags = flags | FCL_QUANTITY_AT_MAX;
      }
      else {
        quantity->flags = flags & ~(u32)FCL_QUANTITY_AT_MAX;
      }
    }
  }
  if (quantity->value == 1) {
    quantity->flags = quantity->flags | FCL_QUANTITY_AT_MIN;
  }
  else {
    quantity->flags = quantity->flags & ~(u32)FCL_QUANTITY_AT_MIN;
  }
}

// FUN_003FB290
void fclShopQuantitySetItem(FclShopQuantity *quantity, FclShopItem *item)
{
    K_ASSERT(quantity != NULL, 0x1018);
    memcpy(&quantity->item, item, sizeof(FclShopItem));
}

/* Read the D-pad and adjust the buy quantity within what the player can afford.
 * D-pad releases step the value by +1 (up 0x1000), -1 (down 0x4000), +10 (right 0x2000), -10 (left 0x8000), clamped
 * to 1..min(99 - owned, money / price) and the stock history; sets the max/min flags 8/0x10. */
// FUN_003FB2F0
int fclShopQuantityReadBuyInput(FclShopQuantity *quantity)
{
  DatPairKey lookup;
  int money;
  u32 stock;
  u32 value;
  int step;
  u32 limit;

  step = 0;
  datGetMoney();
  if (((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_UP) != 0) || ((gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_UP) != 0)) {
    step = 1;
  }
  else if (((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_DOWN) != 0) || ((gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_DOWN) != 0)) {
    step = -1;
  }
  else if (((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) != 0) || ((gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_RIGHT) != 0)) {
    step = 10;
  }
  else if (((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) != 0) || ((gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_LEFT) != 0)) {
    step = -10;
  }
  if (step != 0) {
    value = quantity->value + step;
    if (99 < (int)value) {
      value = 99;
    }
    else if ((int)value < 1) {
      value = 1;
    }
    limit = 99;
    if (quantity->item.price != 0) {
      money = datGetMoney();
      limit = (u32)money / quantity->item.price;
    }
    if (99 < (int)(limit + (int)quantity->item.count)) {
      limit = 99 - (int)quantity->item.count;
    }
    lookup.low = fclShopGetMode();
    lookup.high = 0;
    stock = datGetPairCounter(lookup,quantity->item.id);
    if ((stock != 0xffffffff) && ((int)stock < (int)limit)) {
      limit = stock;
    }
    if ((int)value >= (int)limit) {
      quantity->flags = quantity->flags | FCL_QUANTITY_AT_MAX;
      value = limit;
    }
    else {
      quantity->flags = quantity->flags & ~(u32)FCL_QUANTITY_AT_MAX;
    }
    if (value == 1) {
      quantity->flags = quantity->flags | FCL_QUANTITY_AT_MIN;
    }
    else {
      quantity->flags = quantity->flags & ~(u32)FCL_QUANTITY_AT_MIN;
    }
    if (quantity->value == value) {
      return 0;
    }
    quantity->value = value;
    if (step > 0) {
      step = 1;
    }
    else if (step < 0) {
      step = 2;
    }
  }
  return step;
}

/* Read the D-pad and adjust the sell quantity within what the player owns.
 * The same stepping, clamped to 1..owned count (quantity->item.count). */
// FUN_003fb530
int fclShopQuantityReadSellInput(FclShopQuantity *quantity)
{
  int step;
  int value;
  int max;

  step = 0;
  max = quantity->item.count;
  if (((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_UP) != 0) ||
      ((gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_UP) != 0)) {
    step = 1;
  }
  else if (((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_DOWN) != 0) ||
           ((gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_DOWN) != 0)) {
    step = -1;
  }
  else if (((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) != 0) ||
           ((gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_RIGHT) != 0)) {
    step = 10;
  }
  else if (((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) != 0) ||
           ((gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_LEFT) != 0)) {
    step = -10;
  }
  if (step != 0) {
    value = quantity->value + step;
    if (max < value) {
      value = max;
    }
    else if (value < 1) {
      value = 1;
    }
    if (value >= max) {
      quantity->flags |= FCL_QUANTITY_AT_MAX;
    }
    else {
      quantity->flags &= ~8;
    }
    if (value == 1) {
      quantity->flags = quantity->flags | FCL_QUANTITY_AT_MIN;
    }
    else {
      quantity->flags = quantity->flags & ~(u32)FCL_QUANTITY_AT_MIN;
    }
    if (quantity->value == value) {
      return 0;
    }
    quantity->value = value;
    if (step > 0) {
      return 1;
    }
    if (step < 0) {
      return 2;
    }
  }
  return step;
}

enum {
    FCL_QUANTITY_OPEN = 1,
    FCL_QUANTITY_DONE,
    FCL_QUANTITY_START_SLIDE,
    FCL_QUANTITY_SLIDE,
    FCL_QUANTITY_START_FADE,
    FCL_QUANTITY_FADE,
    FCL_QUANTITY_INPUT,
    FCL_QUANTITY_CONFIRM
};

// FUN_003FB6B0
int fclShopQuantityPanelUpdate(FclShopQuantityPanel *panel)
{
    FclShopQuantity *quantity = &panel->quantity;
    s32 result = 0;
    s32 changed = 0;
    u32 flags;
    char priceText[32];

    flags = quantity->flags;
    if ((flags & FCL_QUANTITY_ACTIVE) == 0) {
        return 0;
    }
    switch (quantity->state) {
    case FCL_QUANTITY_OPEN:
        quantity->state = FCL_QUANTITY_START_SLIDE;
        break;
    case FCL_QUANTITY_DONE:
        quantity->flags = flags & ~FCL_QUANTITY_ACTIVE;
        if ((quantity->flags & FCL_QUANTITY_ACCEPTED) != 0) {
            result = 1;
        } else if ((quantity->flags & FCL_QUANTITY_CANCELLED) != 0) {
            result = 2;
        }
        quantity->flags &= ~FCL_QUANTITY_ACCEPTED;
        quantity->flags &= ~FCL_QUANTITY_CANCELLED;
        fclShopMoneyNodeSetPrice(0);
        return result;
    case FCL_QUANTITY_START_SLIDE:
        quantity->state = FCL_QUANTITY_SLIDE;
        quantity->frame = 0;
        quantity->alpha = 255;
        panel->x = -500;
        panel->y = 0;
        if ((quantity->flags & FCL_QUANTITY_BUYING) != 0) {
            fclShopSubtitleNodeShow(FCL_SUBTITLE_BUY_SLIDE);
        } else if ((quantity->flags & FCL_QUANTITY_SELLING) != 0) {
            fclShopSubtitleNodeShow(FCL_SUBTITLE_SELL_SLIDE);
        }
        /* fallthrough */
    case FCL_QUANTITY_SLIDE: {
        s16 frame = ++quantity->frame;
        panel->x = (s16)(-100.0f * cosf(gHalfPi * frame / 5.0f));
        if (quantity->frame >= 5) {
            quantity->state = FCL_QUANTITY_INPUT;
            quantity->alpha = 255;
            panel->x = 0;
            panel->y = 0;
        }
        break;
    }
    case FCL_QUANTITY_START_FADE:
        quantity->state = FCL_QUANTITY_FADE;
        quantity->frame = 0;
        if ((quantity->flags & FCL_QUANTITY_BUYING) != 0) {
            fclShopSubtitleNodeShow(FCL_SUBTITLE_BUY_FADE);
        } else if ((quantity->flags & FCL_QUANTITY_SELLING) != 0) {
            fclShopSubtitleNodeShow(FCL_SUBTITLE_SELL_FADE);
        }
        /* fallthrough */
    case FCL_QUANTITY_FADE: {
        s16 frame = ++quantity->frame;
        quantity->alpha = (s16)(255.0f - (f32)(frame * 255) / 5.0f);
        if (quantity->frame >= 5) {
            quantity->state = FCL_QUANTITY_DONE;
        }
        break;
    }
    case FCL_QUANTITY_INPUT:
        result = 1;
        break;
    case FCL_QUANTITY_CONFIRM:
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowReleaseCurrent();
            if (nmMesWindowGetCurrentChoice() == 0) {
                quantity->flags |= FCL_QUANTITY_ACCEPTED;
            } else {
                quantity->flags |= FCL_QUANTITY_CANCELLED;
            }
            quantity->state = FCL_QUANTITY_START_FADE;
        }
        break;
    }

    if (result != 0) {
        result = 0;
        if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) ||
            (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_CROSS)) {
            sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
            quantity->state = FCL_QUANTITY_CONFIRM;
            sprintf(priceText, sFclStockCountFormat, quantity->item.price * quantity->value);
            nmMesWindowSetCurrentString(0, priceText);
            if ((quantity->flags & FCL_QUANTITY_BUYING) != 0) {
                nmMesWindowRequestCurrentMessage(4);
            } else if ((quantity->flags & FCL_QUANTITY_SELLING) != 0) {
                nmMesWindowRequestCurrentMessage(6);
            }
            nmMesWindowQueueCurrentChoice(0);
            nmMesWindowSetCurrentDefaultChoice(0);
        } else if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) ||
                   (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_CIRCLE)) {
            sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
            quantity->state = FCL_QUANTITY_START_FADE;
            quantity->flags |= FCL_QUANTITY_CANCELLED;
        } else {
            if ((quantity->flags & FCL_QUANTITY_BUYING) != 0) {
                changed = fclShopQuantityReadBuyInput(quantity);
            } else if ((quantity->flags & FCL_QUANTITY_SELLING) != 0) {
                changed = fclShopQuantityReadSellInput(quantity);
            }
            fclShopMoneyNodeSetPrice(quantity->item.price * quantity->value);
            if (changed != 0) {
                sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
            }
        }
    }
    if (changed == 1 || (quantity->flags & FCL_QUANTITY_AT_MAX) != 0) {
        quantity->upAlpha = 32;
    }
    if (changed == 2 || (quantity->flags & FCL_QUANTITY_AT_MIN) != 0) {
        quantity->downAlpha = 32;
    }
    {
        s32 up = quantity->upAlpha + 32;
        s32 down;
        if (up < 255) {
            quantity->upAlpha = up;
        } else {
            quantity->upAlpha = 255;
        }
        down = quantity->downAlpha + 32;
        if (down < 255) {
            quantity->downAlpha = down;
        } else {
            quantity->downAlpha = 255;
        }
    }
    return result;
}

/* Draw the quantity picker panel.
 * Draws the picker (frame sprites by shop mode, item name, price, quantity and the up/down arrows with their alphas)
 * at (panel->x, panel->y). */
// FUN_003FBC00
u32 fclShopQuantityPanelDraw(FclShopQuantityPanel *panel)
{
    char text[16];
    s32 style = fclShopGetMode();
    u32 sprites[9][4] = {
        {53, 50, 51, 52}, {51, 48, 49, 50}, {55, 52, 53, 54}, {32, 29, 30, 31}, {51, 48, 49, 50},
        {51, 48, 49, 50}, {51, 48, 49, 50}, {51, 48, 49, 50}, {51, 48, 49, 50}};
    s32 x;
    s32 y;
    s32 alpha;

    if ((panel->quantity.flags & FCL_QUANTITY_ACTIVE) == 0) {
        return 0;
    }
    x = panel->x;
    y = panel->y;
    alpha = panel->quantity.alpha;
    fclDrawPackSprite(x, y, 0.0f, alpha, sprites[style][0], 0);
    fclDrawPackSprite(x + 0x2a, y + 0x69, 0.0f, alpha, 0, (u8)panel->quantity.item.attrs * 2 + 1);
    frFontDrawText(x + 0x4a, y + 0x73, 0.0f, alpha | 0xffffff00, 6, 1,
                 datGetItemName(panel->quantity.item.id, (s8)panel->quantity.item.kind), FRFONT_ALIGN_MIDDLE, 0);
    sprintf(text, sFclStockCountFormat, panel->quantity.item.price);
    fclDrawNumber(x + 0x196, y + 0x75, 0.0f, alpha, 1, text, (FCL_NUMBER_ALIGN_RIGHT | FCL_NUMBER_GROUP_THOUSANDS));
    fclDrawPackSprite(x, y, 0.0f, alpha, sprites[style][1], 0);
    sprintf(text, sFclStockCountFormat, panel->quantity.value);
    fclDrawNumber(x + 0x1c0, y + 0x75, 0.0f, alpha, 1, text, FCL_NUMBER_ALIGN_CENTER);
    fclDrawPackSprite(x, y - panel->quantity.upAlpha * 3 / 255, 0.0f, panel->quantity.upAlpha * alpha / 255, sprites[style][2], 0);
    fclDrawPackSprite(x, y + panel->quantity.downAlpha * 3 / 255, 0.0f, panel->quantity.downAlpha * alpha / 255, sprites[style][3], 0);
    return 0;
}

// FUN_003FBE70
void fclShopComparisonStart(FclShopComparison *comparison, FclShopItem *bought)
{
    s16 slot;

    memset(comparison, 0, sizeof(FclShopComparison));
    slot = datGetEquipmentIdx(PC_HERO, (s16)((s32)(bought->attrs & FCL_SHOP_ATTR_CATEGORY_MASK) >> 8));
    fclShopMakeItemFromEquipSlot(PC_HERO, &comparison->equipped, slot);
    memcpy(&comparison->bought, bought, sizeof(FclShopItem));
    comparison->flags |= FCL_COMPARISON_ACTIVE;
    comparison->state = 1;
}

// FUN_003FBF10
void fclShopComparisonClose(FclShopComparison *comparison)
{
    comparison->state = 3;
}

/* Per-frame fade of the comparison panel.
 * State machine of the comparison panel: 1/2 fade in alpha over 10 frames to state 5, 3/4 fade out to 0. */
// FUN_003FBF20
u32 fclShopComparisonUpdate(FclShopComparison *comparison)
{
    s32 timer;

    switch (comparison->state) {
    case 1:
        comparison->state = 2;
        comparison->timer = 0;
    case FCL_COMPARE_FADE_IN:
        timer = comparison->timer;
        comparison->timer = timer + 1;
        comparison->alpha = (s16)(s32)((f32)((timer + 1) * 0xff) / 10.0f);
        if (comparison->timer < 10) {
            break;
        }
        comparison->state = 5;
        comparison->timer = 0;
        break;
    case FCL_COMPARE_START_FADE_OUT:
        comparison->state = 4;
        comparison->timer = 0;
    case FCL_COMPARE_FADE_OUT:
        timer = comparison->timer;
        comparison->timer = timer + 1;
        comparison->alpha = (s16)(s32)((f32)((timer + 1) * -0xff) / 10.0f + 255.0f);
        if (comparison->timer >= 10) {
            comparison->flags &= ~(u32)FCL_COMPARISON_ACTIVE;
            comparison->timer = 0;
        }
        break;
    case FCL_COMPARE_SHOWN:
    default:
        break;
    }
    return 0;
}

/* Draw the equipped-versus-bought comparison for weapons.
 * Draws the comparison panel layout of mode 0 (police box): backdrop fclShopComparisonDrawBackdrop, names and stat numbers
 * (attack/accuracy) of equipped and bought weapons. */
// FUN_003FC060
u32 fclShopComparisonDrawWeapon(FclShopComparison *comparison)
{
    s16 alpha;
    u32 color;
    char text[8];

    if ((comparison->flags & FCL_COMPARISON_ACTIVE) == 0) {
        return 0;
    }
    alpha = comparison->alpha;
    fclShopComparisonDrawBackdrop(0, 0, alpha, 0, comparison->backgroundParams);
    fclDrawPackSprite(24, 75, 0.0f, alpha, 0x4a, 0);
    fclDrawPackSprite(24, 75, 0.0f, alpha, 0x4c, 0);
    fclDrawPackSprite(24, 75, 0.0f, alpha, 0x43, 0);
    fclDrawPackSprite(55, 187, 0.0f, alpha, 0x49, 0);
    fclDrawPackSprite(55, 187, 0.0f, alpha, 0x4b, 0);
    fclDrawPackSprite(55, 187, 0.0f, alpha, 0x44, 0);

    {
        const FclShopItem *item = &comparison->equipped;
        const char *name;
        s16 itemKind;
        s32 statIndex;
        s32 x;
        const s32 y = 95;

        x = 200;
        fclDrawPackSprite(x, y, 0.0f, alpha, 0, (u8)item->attrs * 2);
        color = alpha | 0xffffff00;
        itemKind = (s8)item->kind;
        name = datGetItemName(item->id, itemKind);
        frFontDrawText(232, y + 2, 0.0f, color, 5, 1, name, 0, 0);
        for (statIndex = 0; statIndex < 4; statIndex++) {
            const s16 *stat = &item->stat[statIndex];
            if (*stat == 0) {
                fclDrawPackSprite(x, y, 0.0f, alpha, 0x47, 0);
                fclDrawPackSprite(x, y, 0.0f, alpha, 0x48, 0);
                fclDrawPackSprite(x, y, 0.0f, alpha, 0x4d, statIndex);
                fclDrawPackSprite(x, y, 0.0f, alpha, 0x4f, 0);
            } else {
                fclDrawPackSprite(x, y, 0.0f, alpha, 0x45, 0);
                fclDrawPackSprite(x, y, 0.0f, alpha, 0x46, 0);
                fclDrawPackSprite(x, y, 0.0f, alpha, 0x4e, statIndex);
                sprintf(text, sFclStockCountFormat, *stat);
                fclDrawNumber(x + 75, y + 60, 0.0f, alpha, 2, text, 1);
            }
            x += 82;
        }
    }

    {
        const FclShopItem *item = &comparison->bought;
        const char *name;
        s16 itemKind;
        s32 statIndex;
        s32 x;
        const s32 y = 187;

        x = 200;
        fclDrawPackSprite(x, y, 0.0f, alpha, 0, (u8)item->attrs * 2);
        itemKind = (s8)item->kind;
        name = datGetItemName(item->id, itemKind);
        frFontDrawText(232, y + 2, 0.0f, color, 5, 1, name, 0, 0);
        for (statIndex = 0; statIndex < 4; statIndex++) {
            const s16 *stat = &item->stat[statIndex];
            if (*stat == 0) {
                fclDrawPackSprite(x, y, 0.0f, alpha, 0x47, 0);
                fclDrawPackSprite(x, y, 0.0f, alpha, 0x48, 0);
                fclDrawPackSprite(x, y, 0.0f, alpha, 0x4d, statIndex);
                fclDrawPackSprite(x, y, 0.0f, alpha, 0x4f, 0);
            } else {
                fclDrawPackSprite(x, y, 0.0f, alpha, 0x45, 0);
                fclDrawPackSprite(x, y, 0.0f, alpha, 0x46, 0);
                fclDrawPackSprite(x, y, 0.0f, alpha, 0x4e, statIndex);
                sprintf(text, sFclStockCountFormat, *stat);
                fclDrawNumber(x + 75, y + 60, 0.0f, alpha, 2, text, 1);
            }
            x += 82;
        }
    }
    return 0;
}

/* measured: 003FC540 nd 63 -> 0; retain the per-pass stat pointer and cursor lifetimes. */
#pragma push
#pragma opt_lifetimes on
/* Draw the equipped-versus-bought comparison for the accessory shop.
 * Not read in detail: it is the mode 1 branch of fclShopComparisonDraw (mode 1 = Be Blue V, the accessory shop; the
 * list builder tables put the accessory panel on mode 1) and draws the same panel parts with its own layout. */
// Provisional name: which on-screen element each frame id draws is not identified (frames are named by id only)
// FUN_003FC540
u32 fclShopComparisonDrawAccessory(FclShopComparison *comparison)
{
    const FclShopItem *item;
    s32 alpha;
    s32 statIndex;
    s32 x;
    u32 textColor;
    char text[8];
    const char *name;

    if ((comparison->flags & FCL_COMPARISON_ACTIVE) == 0) {
        return 0;
    }
    alpha = comparison->alpha;
    fclDrawPackSprite(0x2b, 0x1c, 0.0f, alpha, 0x42, 0);
    fclDrawPackSprite(0x2b, 0x1c, 0.0f, alpha, 0x44, 0);
    fclDrawPackSprite(0x2b, 0x1c, 0.0f, alpha, 0x3a, 0);
    fclDrawPackSprite(0x2b, 0xb0, 0.0f, alpha, 0x41, 0);
    fclDrawPackSprite(0x2b, 0xb0, 0.0f, alpha, 0x43, 0);
    fclDrawPackSprite(0x2b, 0xb0, 0.0f, alpha, 0x3b, 0);

    item = &comparison->equipped;
    x = 0x4e;
    fclDrawPackSprite(x, 0x44, 0.0f, alpha, 0, (u8)comparison->equipped.attrs << 1);
    textColor = alpha | 0xffffff00;
    name = datGetItemName(item->id, (s8)item->kind);
    frFontDrawText(0x6e, 0x46, 0.0f, textColor, 5, 1, name, 0, 0);
    for (statIndex = 0; statIndex < 5; statIndex++) {
        const s16 *stat = &item->stat[statIndex];
        if (*stat == 0) {
            fclDrawPackSprite(x, 0x44, 0.0f, alpha, 0x40, 0);
            fclDrawPackSprite(x, 0x44, 0.0f, alpha, 0x45, statIndex);
            fclDrawPackSprite(x, 0x44, 0.0f, alpha, 0x47, 0);
        } else {
            fclDrawPackSprite(x, 0x44, 0.0f, alpha, 0x3e, 0);
            fclDrawPackSprite(x, 0x44, 0.0f, alpha, 0x46, statIndex);
            sprintf(text, sFclStockCountFormat, *stat);
            fclDrawNumber(x + 0x1a, 0x8c, 0.0f, alpha, 2, text, 1);
        }
        x += 0x42;
    }

    item = &comparison->bought;
    x = 0x4e;
    fclDrawPackSprite(x, 0xd8, 0.0f, alpha, 0, (u8)comparison->bought.attrs << 1);
    name = datGetItemName(item->id, (s8)item->kind);
    frFontDrawText(0x6e, 0xda, 0.0f, textColor, 5, 1, name, 0, 0);
    for (statIndex = 0; statIndex < 5; statIndex++) {
        const s16 *stat = &item->stat[statIndex];
        if (*stat == 0) {
            fclDrawPackSprite(x, 0xd8, 0.0f, alpha, 0x40, 0);
            fclDrawPackSprite(x, 0xd8, 0.0f, alpha, 0x45, statIndex);
            fclDrawPackSprite(x, 0xd8, 0.0f, alpha, 0x47, 0);
        } else {
            fclDrawPackSprite(x, 0xd8, 0.0f, alpha, 0x3e, 0);
            fclDrawPackSprite(x, 0xd8, 0.0f, alpha, 0x46, statIndex);
            sprintf(text, sFclStockCountFormat, *stat);
            fclDrawNumber(x + 0x1a, 0x120, 0.0f, alpha, 2, text, 1);
        }
        x += 0x42;
    }

    return 0;
}

#pragma opt_lifetimes reset
#pragma pop

// FUN_003FC980
u32 fclShopComparisonDraw(FclShopComparison *comparison)
{
    u32 result;

    if (fclShopGetMode() == 0) {
        result = fclShopComparisonDrawWeapon(comparison);
    } else if (fclShopGetMode() == 1) {
        result = fclShopComparisonDrawAccessory(comparison);
    } else {
        result = 0;
    }
    return result;
}

// FUN_003FCA00
void fclShopComparisonDrawBackdrop(s32 unusedX, s32 unusedY, s32 alpha, s32 unusedFlags, void *unusedState)
{
    fclDrawPackSprite(0, 0, 0.0f, alpha, 0x52, 0);
    fclDrawPackSprite(0, 0, 0.0f, alpha, 0x53, 0);
    fclDrawPackSprite(0, 0, 0.0f, alpha, 0x54, 0);
    fclDrawPackSprite(0, 0, 0.0f, alpha, 0x50, 0);
    fclDrawPackSprite(0, 0, 0.0f, alpha, 0x51, 0);
}

// FUN_003FCAD0
void fclShopEquipListDrawPanelWeapon(s32 unusedX, s32 unusedY, u32 alpha, void* context)
{
    NmContext * owner = context;
    FclShopListNode *entry = ((FclShopListMeta *)owner->list.cursor->obj)->data;

    FclShopListWork *work = nmContextManager(owner)->work;

    if (work->listKind == -1 && (entry->item.attrs & FCL_SHOP_ATTR_EQUIPMENT) != 0) {
        nmHelpMessageDraw(0x125, 0xe3, 0.0f, alpha | 0xffffff00, 1, 5, NM_HELP_EQUIPPED_SLOT, entry->item.slot);
        return;
    }
    if ((entry->item.attrs & FCL_SHOP_ATTR_EQUIPMENT) != 0) {
        nmHelpMessageDraw(0x125, 0xe3, 0.0f, alpha | 0xffffff00, 1, 5, NM_HELP_ITEM_WITH_EFFECT, FCL_SHOP_PACK_WORD(entry->item.id, entry->item.effect));
    } else {
        nmHelpMessageDraw(0x125, 0xe3, 0.0f, alpha | 0xffffff00, 1, 5, NM_HELP_ITEM, entry->item.id);
    }
}
/* Draws the frame of one row of the weapon-mode party equipment list (highlight, slot icon, category parts).
 * Row frame of the weapon-mode equipment list: cursor highlight 0x5f, row sprites 0x59/0x5a and the category icon
 * 0x55+category with category-specific sprites 0x5b-0x5e */
// FUN_003FCBE0
void fclShopEquipListDrawRowFrameWeapon(s32 x, s32 y, u32 alpha, FclShopListOwner *owner, FclShopListLink *link)
{
    u32 selected;
    FclShopListNode *node;
    s32 category;

    selected = 0;
    if (alpha != 0) {
        node = ((FclShopListMeta *)link->obj)->data;
        if (link == owner->list.cursor) {
            selected = 1;
            fclDrawPackSprite(x, y, 0, alpha, 0x5f, 0);
        }
        fclDrawPackSprite(x, y, 0, alpha, 0x59, -((s32)selected * 2));
        fclDrawPackSprite(x, y, 0, alpha, 0x5a, -((s32)selected * 2));
        fclDrawPackSprite(x, y, 0, alpha, ((s32)(node->item.attrs & FCL_SHOP_ATTR_CATEGORY_MASK) >> 8) + 0x55, selected);
        category = (s32)(node->item.attrs & FCL_SHOP_ATTR_CATEGORY_MASK) >> 8;
        switch (category) {
        case FCL_SHOP_CAT_WEAPON:
            fclDrawPackSprite(x, y, 0, alpha, 0x5b, selected);
            fclDrawPackSprite(x, y, 0, alpha, 0x5c, selected);
            break;
        case FCL_SHOP_CAT_ARMOR:
            fclDrawPackSprite(x, y, 0, alpha, 0x5d, selected);
            break;
        case FCL_SHOP_CAT_FOOTWEAR:
            fclDrawPackSprite(x, y, 0, alpha, 0x5e, selected);
            break;
        case FCL_SHOP_CAT_ACCESSORY:
            break;
        }
    }
}

/* The list-specific font presets occupy separate retail small-data entries. */
static inline void fclShopDrawEquipmentStats(s32 x, s32 y, u32 alpha, FclShopListOwner *owner, FclShopListLink *link, s8 font, const s32 *numberFonts)
{
    s32 selected = 0;
    char text[24];
    FclShopListNode *entry;

    if (alpha != 0) {
        const char *name;
        s16 kind;

        entry = ((FclShopListMeta *)link->obj)->data;
        if (link == owner->list.cursor) {
            font = 6;
            selected = 1;
        }
        fclDrawPackSprite(x + 0x71, y - 3, 0.0f, alpha, 0, ((u8)entry->item.attrs << 1) + selected);
        kind = (s8)entry->item.kind;
        name = datGetItemName(entry->item.id, kind);
        frFontDrawText(x + 0x91, y - 1, 0.0f, alpha | 0xffffff00U, font, 1, name, 0, 0);
        switch ((s32)(entry->item.attrs & FCL_SHOP_ATTR_CATEGORY_MASK) >> 8) {
        case FCL_SHOP_CAT_WEAPON: {
            s32 numberFont;
            const s32 *fontSlot;
            sprintf(text, sFclStockCountFormat, entry->item.stat[0]);
            fontSlot = &numberFonts[selected];
            numberFont = *fontSlot;
            fclDrawNumber(x + 0x1d1, y + 7, 0.0f, alpha, numberFont, text, 1);
            sprintf(text, sFclStockCountFormat, entry->item.stat[1]);
            fclDrawNumber(x + 0x236, y + 7, 0.0f, alpha, numberFont, text, 1);
            break;
        }
        case FCL_SHOP_CAT_ARMOR:
            sprintf(text, sFclStockCountFormat, entry->item.stat[2]);
            fclDrawNumber(x + 0x1d1, y + 7, 0.0f, alpha, numberFonts[selected], text, 1);
            break;
        case FCL_SHOP_CAT_FOOTWEAR:
            sprintf(text, sFclStockCountFormat, entry->item.stat[3]);
            fclDrawNumber(x + 0x1d1, y + 7, 0.0f, alpha, numberFonts[selected], text, 1);
            break;
        case FCL_SHOP_CAT_ACCESSORY:
            break;
        }
    }
}

/* measured: 003FCDC0 nd 215 -> 0; retain the staged name and the case-zero font slot. */
#pragma push
#pragma opt_propagation off
// FUN_003FCDC0
void fclShopEquipListDrawRowStatsWeapon(s32 x, s32 y, u32 alpha, FclShopListOwner *owner, FclShopListLink *link)
{
    s8 font = 5;
    s32 numberFonts[2] = {2, 1};
    fclShopDrawEquipmentStats(x, y, alpha, owner, link, font, numberFonts);
}
#pragma pop
#pragma opt_propagation reset

// FUN_003FD010
void fclShopEquipListDrawRowWeapon(s32 x, s32 y, u32 alpha, void* context, void* node)
{
    FclShopListOwner * owner = context;
    FclShopListLink * link = node;
    fclShopEquipListDrawRowStatsWeapon(x, y, alpha, owner, link);
}

// FUN_003FD030
void fclShopEquipListDrawPanelAccessory(s32 unusedX, s32 unusedY, u32 alpha, void* context)
{
    NmContext * owner = context;
    FclShopListNode *entry = ((FclShopListMeta *)owner->list.cursor->obj)->data;

    FclShopListWork *work = nmContextManager(owner)->work;

    if (work->listKind == -1 && (entry->item.attrs & FCL_SHOP_ATTR_EQUIPMENT) != 0) {
        nmHelpMessageDraw(0x53, 0xfa, 0.0f, alpha | 0xffffff00, 1, 5, NM_HELP_EQUIPPED_SLOT, entry->item.slot);
        return;
    }
    if ((entry->item.attrs & FCL_SHOP_ATTR_EQUIPMENT) != 0) {
        nmHelpMessageDraw(0x53, 0xfa, 0.0f, alpha | 0xffffff00, 1, 5, NM_HELP_ITEM_WITH_EFFECT, FCL_SHOP_PACK_WORD(entry->item.id, entry->item.effect));
    } else {
        nmHelpMessageDraw(0x53, 0xfa, 0.0f, alpha | 0xffffff00, 1, 5, NM_HELP_ITEM, entry->item.id);
    }
}

/* Draws the frame of one row of the accessory-mode party equipment list.
 * Accessory-mode twin of the weapon row frame (sprites 0x53 highlight, 0x4d/0x4e, 0x49+category, 0x4f-0x52) */
// FUN_003FD140
void fclShopEquipListDrawRowFrameAccessory(s32 x, s32 y, u32 alpha, FclShopListOwner *owner, FclShopListLink *link)
{
    u32 selected;
    FclShopListNode *node;
    u32 unselected;
    s32 category;

    selected = 0;
    if (alpha != 0) {
        node = ((FclShopListMeta *)link->obj)->data;
        if (link == owner->list.cursor) {
            selected = 1;
            fclDrawPackSprite(x, y, 0, alpha, 0x53, 0);
        }
        unselected = selected;
        fclDrawPackSprite(x, y, 0, alpha, 0x4d, -(unselected * 2));
        fclDrawPackSprite(x, y, 0, alpha, 0x4e, -(unselected * 2));
        fclDrawPackSprite(x, y, 0, alpha, ((s32)(node->item.attrs & FCL_SHOP_ATTR_CATEGORY_MASK) >> 8) + 0x49, selected);
        category = (s32)(node->item.attrs & FCL_SHOP_ATTR_CATEGORY_MASK) >> 8;
        switch (category) {
        case FCL_SHOP_CAT_WEAPON:
            fclDrawPackSprite(x, y, 0, alpha, 0x4f, 1 - unselected);
            fclDrawPackSprite(x, y, 0, alpha, 0x50, 1 - unselected);
            break;
        case FCL_SHOP_CAT_ARMOR:
            fclDrawPackSprite(x, y, 0, alpha, 0x51, 1 - unselected);
            break;
        case FCL_SHOP_CAT_FOOTWEAR:
            fclDrawPackSprite(x, y, 0, alpha, 0x52, 1 - unselected);
            break;
        case FCL_SHOP_CAT_ACCESSORY:
            break;
        }
    }
}

/* measured: 003FD320 nd 215 -> 0; retain the staged name and the case-zero font slot. */
#pragma push
#pragma opt_propagation off
// FUN_003FD320
void fclShopEquipListDrawRowAccessory(s32 x, s32 y, u32 alpha, void* context, void* node)
{
    FclShopListOwner * owner = context;
    FclShopListLink * link = node;
    s8 font = 5;
    s32 numberFonts[2] = {2, 1};
    fclShopDrawEquipmentStats(x, y, alpha, owner, link, font, numberFonts);
}
#pragma pop
#pragma opt_propagation reset

/* measured: 003FD570 nd 191 -> 0. */
#pragma push
#pragma opt_propagation off
/* Fill the party equipment list with the hero and the available party members.
 * Adds one member node (pcId, an equipment list from fclShopCreateEquipList, a panel stream) for the hero and for
 * every party member whose join flag (336..344) is set, skipping Shinjiro when dead. */
// Provisional name: roles for non-hero members: the fixture's party is the hero alone
// FUN_003FD570
s32 fclShopPartyListFill(s32 mode, FclShopPartyList *party)
{
    s32 memberFlags[11] = { 0, 0, 336, 337, 338, 339, 0, 341, 342, 343, 344 };
    FclShopPartyMember *member;
    u32 pcId;
    s32 flag;
    NmContext *menu = party->owner;
    s32 available;

    member = (FclShopPartyMember *)nmListAppendNewNode(menu, 1, sizeof(*member))->obj;
    member->pcId = 1;
    member->list = fclShopCreateEquipList(mode, PC_HERO);
    member->result = fclPanelStreamCreate(member);

    for (pcId = 0; pcId < PC_MAX; pcId++) {
        s32 *memberFlag = &memberFlags[pcId];
        flag = *memberFlag;
        if (flag != 0 && datGetFlag(flag) != 0) {
            if (flag == 0x157) {
                if (datGetFlag(FLG_SHINJIRO_DEAD) != 0) {
                    available = 0;
                } else {
                    available = 1;
                }
            } else if (flag == 0x152) {
                if (datGetFlag(FLG_SHOP_MEMBER_152_AVAILABLE) != 0) {
                    available = 1;
                } else {
                    available = 0;
                }
            } else {
                available = 1;
            }
            if (available) {
                FclShopPartyMember *row = (FclShopPartyMember *)nmListAppendNewNode(menu, pcId, sizeof(*row))->obj;
                row->pcId = pcId;
                row->list = fclShopCreateEquipList(mode, pcId);
                row->result = fclPanelStreamCreate(row);
            }
        }
    }
    return 0;
}
#pragma pop
#pragma opt_propagation reset

// Provisional name: roles for non-hero members: the fixture's party is the hero alone
// FUN_003FD730
u32 fclShopPartyMemberLoadEquipment(s32 pcId, FclShopListMeta *member)
{
    FclShopListLink *link = member->task->list.head;
    FclShopItem item;
    s32 slot;
    s16 index;

    for (slot = 0; slot < 4; slot++) {
        index = datGetEquipmentIdx((s16)pcId, (s16)slot);
        fclShopMakeItemFromEquipSlot(pcId, &item, index);
        memcpy(&((FclShopListNode *)((FclShopListMeta *)link->obj)->data)->item, &item, sizeof(FclShopItem));
        link = link->next;
    }
    return 0;
}

// Provisional name: roles for non-hero members: the fixture's party is the hero alone
// FUN_003FD7E0
u32 fclShopPartyMemberDestroy(void* unused0, void* node)
{
    FclShopListLink *link = node;
    FclShopListMeta *meta = (link->obj);

    fclPanelStreamDestroy(meta->result);
    nmCmdListDestroy(meta->task);
    return 0;
}

// FUN_003FD820
FclShopPartyList *fclShopPartyListCreate(s32 mode)
{
    FclShopListOwner *owner;
    FclShopPartyList *handles;

    owner = (FclShopListOwner *)nmListAllocContext(0xc, 0, fclShopPartyMemberDestroy, 0);
    handles = owner->work;
    handles->owner = owner;
    handles->mode = mode;
    handles->result = fclPanelStreamCreate(0);
    fclShopPartyListFill(mode, handles);
    return handles;
}

// FUN_003FD8A0
void fclShopPartyListDestroy(FclShopPartyList *handles)
{
    fclPanelStreamDestroy(handles->result);
    nmListDestroyContext(handles->owner);
}

// FUN_003FD8E0
void fclShopPartyListShow(FclShopPartyList *handles)
{
    FclShopListMeta *meta = (handles->owner->list.cursor->obj);

    nmCmdListRequestOpen(meta->task);
    fclPanelStreamStartShopPartyListPanel(handles->result, 0, 0, 0);
    fclPanelStreamStartShopPartyListPanel(handles->result, 3, 0, 0);
    fclPanelStreamStartShopPartyListPanel(meta->result, 1, 0, 5);
    sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CUE_3);
}

/* Per-frame update of the party preview list (L1/R1 member switch).
 * Steps the panel streams and member lists, handles L1/R1 to move the cursor to the previous/next member and plays
 * the switch sound; returns 1 when a switch finished. */
// FUN_003FD990
u32 fclShopPartyListUpdate(FclShopPartyList *party)
{
    NmContext *owner = party->owner;
    s32 result = 0;
    NmNode *row;
    NmNode *node;
    NmNode *selected;
    FclShopListMeta *meta;

    fclPanelStreamUpdate(party->result);
    for (node = party->owner->list.head; node != NULL; node = node->next) {
        FclShopListMeta *member = node->obj;
        fclShopPartyMemberListStep(member->task);
        fclPanelStreamUpdate(member->result);
    }
    selected = owner->list.cursor;
    meta = selected->obj;
    if ((nmCmdListGetStatus(meta->task) & NMCMD_STATUS_ACCEPTS_INPUT) != 0) {
        if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L1) || (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_L1)) {
            if (selected != nmListStepCursorBackward(owner, &owner->list)) {
                s32 index;
                FclShopListMeta *next;
                NmContext *list;
                sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_PAGE);
                nmCmdListRequestClose(meta->task);
                fclPanelStreamStartShopPartyListPanel(meta->result, 1, 1, 0);
                index = meta->task->list.cursor->id - 1;
                next = owner->list.cursor->obj;
                fclPanelStreamStartShopPartyListPanel(next->result, 1, 0, 5);
                nmCmdListRequestOpen(next->task);
                list = next->task;
                nmListSelectNodeByIndex(list, &list->list, index);
            }
        } else if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_R1) || (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_R1)) {
            if (selected != nmListStepCursorForward(owner, &owner->list)) {
                s32 index;
                FclShopListMeta *next;
                NmContext *list;
                sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_PAGE);
                nmCmdListRequestClose(meta->task);
                fclPanelStreamStartShopPartyListPanel(meta->result, 1, 1, 0);
                index = meta->task->list.cursor->id - 1;
                next = owner->list.cursor->obj;
                fclPanelStreamStartShopPartyListPanel(next->result, 1, 0, 5);
                nmCmdListRequestOpen(next->task);
                list = next->task;
                nmListSelectNodeByIndex(list, &list->list, index);
            }
        } else if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) || (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_CIRCLE)) {
            sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CLOSE);
            for (row = party->owner->list.head; row != NULL; row = row->next) {
                FclShopListMeta *member = row->obj;
                nmCmdListRequestClose(member->task);
            }
            result = 1;
            fclPanelStreamStartShopPartyListPanel(((FclShopListMeta *)owner->list.cursor->obj)->result, 1, 1, 0);
            fclPanelStreamStartShopPartyListPanel(party->result, 0, 1, 0);
            fclPanelStreamStartShopPartyListPanel(party->result, 3, 1, 0);
        }
        nmListResetCursorWalk(owner, &owner->list);
    }
    return result;
}

/* measured: 003FDCC0 nd 13 -> 0; keep the badge ID load after the byte opacity. */
#pragma push
#pragma opt_propagation off
/* Panel visitor of the party equipment list screen: draws the mode badge, the member's name and the equipment rows.
 * Panel-stream visitor of the party list: switch on the draw mode (0 badge sprite {96,84}[party mode], 1 member given
 * name, 3 the equipment rows with the row frame draws); sole CALLER fclShopPartyListDraw (fclPanelStreamForEach) */
// FUN_003FDCC0
void fclShopPartyListDrawPanel(FclPanelStream* stream, void* payload, void* context)
{
    FclDrawResult * draw = payload;
    FclShopPartyList * party = context;
    FclShopPartyMember *member = stream->work;
    s32 badges[2] = {96, 84};
    s32 x = draw->x_offset;
    s32 y = draw->y_offset;
    s32 alpha = draw->alpha_scale;

    if (alpha != 0) {
        switch (draw->mode) {
        case 0: {
            f32 depth = 0.0f;
            u8 opacity = alpha;
            s32 badge = badges[party->mode];
            fclDrawPackSprite(x, y, depth, opacity, badge, 0);
            break;
        }
        case 1: {
            const char *name = (const char *)datPersonaGetGivenName((s16)member->pcId);
            frFontDrawTextWidthScaled(x + 0x1c9, y + 0x26, 0.0f, alpha | 0xffffff00, 5, 0,
                                 name, FRFONT_ALIGN_CENTER_X | FRFONT_ALIGN_MIDDLE, 0x73);
            break;
        }
        case FCL_PARTY_PANEL_EQUIPMENT_FRAMES: {
            FclShopListMeta *selected = party->owner->list.cursor->obj;
            NmContext *list = selected->task;
            NmManager *manager = list->work;
            FclShopListWork *work = manager->work;
            if (work->shopMode == FCL_SHOP_POLICE_BOX) {
                NmNode *node = list->list.head;
                s32 row = 0;
                fclDrawPackSprite(0, 0, 0.0f, alpha, 0x52, 0);
                fclDrawPackSprite(0, 0, 0.0f, alpha, 0x53, 0);
                fclDrawPackSprite(0, 0, 0.0f, alpha, 0x54, 0);
                fclDrawPackSprite(0, 0, 0.0f, alpha, 0x50, 0);
                fclDrawPackSprite(0, 0, 0.0f, alpha, 0x51, 0);
                while (node != NULL) {
                    NmManager *mgr = list->work;
                    fclShopEquipListDrawRowFrameWeapon(x + mgr->drawX, y + mgr->drawY + row * mgr->itemSpacing, alpha, list, node);
                    node = node->next;
                    row++;
                }
            } else {
                NmNode *node = list->list.head;
                s32 row = 0;
                fclDrawPackSprite(x + manager->drawX, y + manager->drawY, 0.0f, alpha, 0x48, 0);
                while (node != NULL) {
                    NmManager *mgr = list->work;
                    fclShopEquipListDrawRowFrameAccessory(x + mgr->drawX, y + mgr->drawY + row * mgr->itemSpacing, alpha, list, node);
                    node = node->next;
                    row++;
                }
            }
            break;
        }
        }
    }
}
#pragma pop
#pragma opt_propagation reset

// FUN_003FDF80
u32 fclShopPartyListDraw(FclShopPartyList *handles)
{
    FclShopListLink *link;

    fclPanelStreamForEach(handles->result, fclShopPartyListDrawPanel, handles);
    for (link = handles->owner->list.head; link != NULL; link = link->next) {
        FclShopListMeta *meta = (link->obj);

        fclPanelStreamForEach(meta->result, fclShopPartyListDrawPanel, handles);
        nmCmdListDraw(meta->task);
    }
    return 0;
}


static inline void fclShopListAddEquipRow(FclShopListOwner *list, s32 pcId, s32 i)
{
    FclShopItem item;
    FclShopListLink *link;
    s16 equipIdx = datGetEquipmentIdx((short)pcId, (short)i);

    fclShopMakeItemFromEquipSlot(pcId, &item, equipIdx);
    link = (FclShopListLink *)nmCmdListAddItem(list, list->list.count + 1, 0x20, 0);
    memcpy(&((FclShopListNode *)((FclShopListMeta *)link->obj)->data)->item, &item, 0x1c);
}

/* measured: 003FE020 nd 18 -> 0; the row fill is an inlined helper (its item buffer sits below the table copies in the frame). */
/* Create the equipped-items preview list of one party member.
 * Creates a 4-row list context (nmCmdListCreate) and adds the party member's four equipped items through the inline
 * fclShopListAddEquipRow (fclShopMakeItemFromEquipSlot per slot). */
// FUN_003FE020
NmContext *fclShopCreateEquipList(s32 mode, s32 pcId)
{
    FclShopListOwner *list;
    FclShopListWork *work;
    s32 i;

    list = nmCmdListCreate(0, 0x58, 5, 0x24);
    work = (FclShopListWork *)nmContextManager(list)->work;
    if ((mode != 0) && (mode != 1)) {
        K_Assert("fclShopMisc.c", 0x148a);
    }
    work->shopMode = (short)mode;
    for (i = 0; i < 4; i = i + 1) {
        fclShopListAddEquipRow(list, pcId, i);
    }
    {
        NmDrawCallback update[2] = {fclShopEquipListDrawPanelWeapon, fclShopEquipListDrawPanelAccessory};
        NmItemCallback draw[2] = {fclShopEquipListDrawRowWeapon, fclShopEquipListDrawRowAccessory};
        s32 size[4] = {26, 78, 26, 104};

        nmCmdListSetDrawCallback(list, update[mode]);
        nmCmdListSetItemCallback(list, draw[mode]);
        nmCmdListSetPosition(list, size[mode * 2], size[mode * 2 + 1]);
    }
    nmContextManager(list)->fadeInFrames = 10;
    nmContextManager(list)->fadeOutFrames = 5;
    return list;
}

/* Per-frame input/sound helper of a party member's equipment list.
 * nmCmdListUpdate(task) then the list's cursor / tab sounds (sdkSndStartStream 0 and 5). */
// FUN_003FE1F0
u32 fclShopPartyMemberListStep(FclShopListOwner *task)
{
    u32 finished = nmCmdListUpdate(task) == NMCMD_UPDATE_CLOSED_FINISHED;

    if (nmCmdListGetMovedDown(task) != 0 || nmCmdListGetMovedUp(task) != 0) {
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
    }
    if (nmCmdListWasPagedDown(task) != 0 || nmCmdListWasPagedUp(task) != 0) {
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_PAGE);
    }
    return finished;
}

static inline u16 fclShopLandmarkId(u32 index)
{
    s16 ids[8] = { 0xfb2, 0xfe5, 0xfe6, 0xfe7, 0xfe8, 0xfe9, 0xfea, 0xfeb };

    if (index < 8) {
        return ids[index];
    }
    return 0;
}

/* Retail 003FE2C8-003FE36C has the landmark scan and its early-success exit inline. */
static inline u32 fclShopOwnsLandmark(void)
{
    u32 index;
    u16 id;

    for (index = 0; (id = fclShopLandmarkId(index)) != 0; index++) {
        if (datGetItemCount(PC_HERO, (s16)id) != 0) {
            return 1;
        }
    }
    return 0;
}

/* measured: 003FE2B0 8 -> 0; use the loop-invariant pass for the shared landmark ID range test. */
#pragma push
#pragma opt_loop_invariants on
// FUN_003FE2B0
u32 fclShopHasFusionMaterials(void)
{
  s16 counter;
  u32 mask;

  if (fclShopOwnsLandmark() != 0) {
    return 1;
  }
  for (counter = 0; counter < 300; counter++) {
    mask = datGetEquipmentType(PC_HERO,counter);
    if ((mask & 0xff00) != 0) {
      return 1;
    }
  }
  return 0;
}

#pragma opt_loop_invariants reset
#pragma pop

/* measured: 003FE3E0 8 -> 0; use the loop-invariant pass for the shared landmark ID range test. */
#pragma push
#pragma opt_loop_invariants on
/* Create the 'select base weapon' list of the weapon fusion screen. */
// Provisional name: what base, landmark and key rule mean in the weapon-fusion data is unconfirmed
// FUN_003FE3E0
NmContext *fclShopCreateFusionBaseList(s32 menuId)
{
    NmContext *owner;
    FclShopListWork *work;
    u32 index;
    s32 id;
    FclShopItem item;
    s32 personaIndex;

    owner = nmCmdListCreate(0, 0x58, 7, 0x1a);
    work = nmContextManager(owner)->work;
    work->shopMode = menuId;
    work->listKind = -4;
    for (index = 0; (id = fclShopLandmarkId(index)) != 0; index++) {
        if (fclShopMakeItemFromConsumable(&item, id) != 0) {
            NmNode *link = nmCmdListAddItem(owner, owner->list.count + 1, 0x20, NULL);
            NmItem *row = link->obj;
            FclShopListNode *entry = row->work;
            memcpy(&entry->item, &item, sizeof(item));
            for (personaIndex = 0; personaIndex < (u16)datPersonaGetHeroStockCapacity(); personaIndex++) {
                datPersonaGetHeroPersona((s16)personaIndex);
            }
        }
    }
    fclShopAddOwnedEquipRows(owner, 0xff00);
    nmCmdListRequestOpen(owner);
    nmCmdListSetUpdateCallback(owner, fclShopListUpdateAntique);
    nmCmdListSetDrawCallback(owner, fclShopListDrawPanelAntique);
    nmCmdListSetItemCallback(owner, fclShopListDrawRowAntique);
    nmCmdListSetPosition(owner, 0x39, 0x48);
    nmContextManager(owner)->fadeInFrames = 11;
    nmContextManager(owner)->fadeOutFrames = 6;
    return owner;
}

#pragma opt_loop_invariants reset
#pragma pop

// FUN_003FE5D0
u32 fclShopArmsCombineBaseListStep(FclShopListOwner *task)
{
    u32 finished = nmCmdListUpdate(task) == NMCMD_UPDATE_CLOSED_FINISHED;

    if (nmCmdListGetMovedDown(task) != 0 || nmCmdListGetMovedUp(task) != 0) {
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
    }
    if (nmCmdListWasPagedDown(task) != 0 || nmCmdListWasPagedUp(task) != 0) {
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_PAGE);
    }
    return finished;
}

/* Fill the persona rows of the weapon fusion's 'select a Persona' list.
 * For every hero persona slot with a persona adds a list row holding the chosen item and the persona. */
// Provisional name: what base, landmark and key rule mean in the weapon-fusion data is unconfirmed
// FUN_003FE690
u32 fclShopFillFusionPersonaRows(NmContext* task, FclShopItem *item, s32 unused)
{
    FclShopDbRecord *record;
    s32 category;
    FclShopListLink *link;
    s16 skillId;
    s32 i;
    FclShopSkillNode *node;
    DatPersonaWork *persona;

    for (i = 0; i < (s32)(datPersonaGetHeroStockCapacity() & 0xffff); i++) {
        if ((persona = datPersonaGetHeroPersona((s16)i)) != 0) {
            link = (FclShopListLink *)nmCmdListAddItem((FclShopListOwner *)task, ((FclShopListOwner *)task)->list.count + 1, 0x20, 0);
            node = ((FclShopListMeta *)link->obj)->data;
            memcpy(&((FclShopListNode *)node)->item, item, 0x1c);
            node->persona = persona;
            if (fclShopFindFusionResult(item->id, persona, &skillId) != 0) {
                record = (FclShopDbRecord *)datGetItemRecord(skillId, &category);
                node->elementBits = fclShopPackItemAttrs(record->word[1]);
                node->amount = skillId;
            } else {
                node->elementBits = 0;
                node->amount = 0;
            }
            fclShopMarkFusionPersonaRow(task, link);
        }
    }
    return 0;
}

// FUN_003FE7D0
u32 fclShopMarkFusionPersonaRow(NmContext* task, FclShopListLink *link)
{
    FclShopSkillNode *node = ((FclShopListMeta *)link->obj)->data;

    if (node->amount == 0) {
        node->flags |= FCL_SHOP_ROW_DIM;
    }
    if (node->persona->id == datPersonaGetEquippedHeroPersonaId()) {
        node->flags |= FCL_SHOP_ROW_CURRENT;
    }
    return 0;
}

// FUN_003FE850
NmContext *fclShopCreateFusionPersonaList(u16 title, FclShopItem *item)
{
    FclShopListOwner *owner;
    FclShopListWork *work;
    NmContext *task;

    task = nmCmdListCreate(0, 0x58, 6, 0x1e);
    owner = (FclShopListOwner *)task;
    work = nmContextManager(owner)->work;
    work->shopMode = title;
    work->listKind = -5;
    fclShopFillFusionPersonaRows(task, item, 0);
    nmCmdListRequestOpen(owner);
    nmCmdListSetUpdateCallback(task, fclShopListUpdateAntique);
    nmCmdListSetDrawCallback(task, fclShopListDrawPanelAntique);
    nmCmdListSetItemCallback(task, fclShopListDrawRowAntique);
    nmCmdListSetPosition(task, 0x19, 0x79);
    nmContextManager(owner)->fadeInFrames = 0xb;
    nmContextManager(owner)->fadeOutFrames = 6;
    return owner;
}

// FUN_003FE950
u32 fclShopArmsCombinePersonaListStep(FclShopListOwner *task)
{
    u32 finished = nmCmdListUpdate(task) == NMCMD_UPDATE_CLOSED_FINISHED;

    if (nmCmdListGetMovedDown(task) != 0 || nmCmdListGetMovedUp(task) != 0) {
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
    }
    if (nmCmdListWasPagedDown(task) != 0 || nmCmdListWasPagedUp(task) != 0) {
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_PAGE);
    }
    return finished;
}

// W414 probe: hoisting the owner link head into a named callAddress local left nd10 (obj288/window288);
// pre-JAL argument setup order remains a compiler floor.
// Confirmed pre-JAL setup-order floor: +160/+164/+168 contain the same address
// computation and signed extension, with retail materializing $a1 before $a0.
/* Add the rows of a trade offer table to the trade list. */
// FUN_003FEA10
u32 fclShopAddOfferRows(FclShopListOwner *owner,FclShopOfferList *list,int unused)
{
  short id;
  FclShopListNode *node;
  u32 flag;
  FclShopListLink *link;
  FclShopOfferRow *row;
  int i;

  row = list->row;
  for (i = 0; i < list->count; i = i + 1) {
    if ((row->flagId == 0) || ((flag = datGetFlag(row->flagId)) == 1)) {
      id = row->id;
      if ((id != 0) && (row->data[1] != 0)) {
        link = (FclShopListLink *)nmCmdListAddItem(owner,owner->list.count + 1,0x20,0);
        link->key = (int)id;
        node = (FclShopListNode *)((FclShopListMeta *)link->obj)->data;
        flag = (short)id;
        fclShopMakeItemFromId(&node->item,flag);
        memcpy(&node->item.stat,row->data,0xe);
        fclShopRefreshOfferRow(owner, link);
      }
    }
    row = row + 1;
  }
  return 0;
}

/* Row data for offer lists with up to two stock prerequisites. */
typedef struct FclShopRequirements {
    u32 flags;           /* 0x00 */
    s16 item;            /* 0x04 */
    u8 pad_06[8];        /* 0x06 */
    s16 value;           /* 0x0e. Current stock of this item */
    u8 pad_10[4];        /* 0x10 */
    s16 item1;           /* 0x14 */
    s16 target1;         /* 0x16 */
    s16 item2;           /* 0x18 */
    s16 target2;         /* 0x1a */
} FclShopRequirements;

// FUN_003FEB30
u32 fclShopRefreshOfferRow(FclShopListOwner *owner, FclShopListLink *selected)
{
    FclShopListMeta *row = selected->obj;
    FclShopRequirements *req = row->data;

    req->value = fclShopCountOwned(req->item);
    if (req->value >= 99) {
        req->flags |= FCL_OFFER_ROW_UNAVAILABLE;
    }
    if (req->target1 == 0) {
        K_Assert("fclShopMisc.c", 0x15b8);
    }
    if ((req->item1 != 0 && (s32)fclShopCountOwned(req->item1) < req->target1) ||
        (req->item2 != 0 && (s32)fclShopCountOwned(req->item2) < req->target2)) {
        req->flags |= FCL_OFFER_ROW_UNAVAILABLE;
    }
    return 0;
}

// W212: signed short result local measured nd94 -> nd117 and 240/240 -> 248/240; rejected as over-window.
/* measured: 003FEE40 nd 715 -> 0; its three owned-item scans are retail calls. */
#pragma push
#pragma dont_inline on
/* Recompute all trade rows' owned counts and can-trade states.
 * The same refresh for every row of the list. */
// FUN_003FEE40
u32 fclShopRefreshOfferRows(FclShopListOwner *owner)
{
  FclShopListLink *link;
  FclShopRequirements *req;
  u32 ok;

  for (link = owner->list.head; link != 0; link = link->next) {
    req = (FclShopRequirements *)((FclShopListMeta *)link->obj)->data;
    req->value = fclShopCountOwned(req->item);
    ok = (req->value < 0x63);
    if (ok == 0) {
      req->flags = req->flags | FCL_OFFER_ROW_UNAVAILABLE;
    }
    if (req->target1 == 0) {
      K_Assert("fclShopMisc.c",0x15b8);
    }
    if (((req->item1 != 0) &&
         ((s32)fclShopCountOwned(req->item1) < req->target1)) ||
        ((req->item2 != 0) &&
         ((s32)fclShopCountOwned(req->item2) < req->target2))) {
      req->flags = req->flags | FCL_OFFER_ROW_UNAVAILABLE;
    }
  }
  return 0;
}
#pragma pop

/* Create the TRADE offer list (card or item trades) of the antique shop.
 * Creates the list (mode -2 for the default offer table, -3 for the alternate one at sFclShopTradeOfferConfig) of the antique
 * shop's trade offers via fclShopAddOfferRows, adding the social link tier offers up to the link level. */
// FUN_003FEF30
NmContext *fclShopCreateTradeList(s32 title, s32 alt)
{
    FclShopOfferList *offers;
    FclShopStockConfig *config;
    NmContext *owner;
    FclShopListWork *work;

    owner = nmCmdListCreate(0, 0x58, 5, 0x1a);
    work = nmContextManager(owner)->work;
    work->shopMode = title;
    config = &sFclShopTradeOfferConfig;
    if (alt == 0) {
        work->listKind = -2;
        offers = &config->defaultOffers;
    } else {
        work->listKind = -3;
        offers = &config->alternateOffers;
    }
    if (offers == NULL) {
        K_Assert("fclShopMisc.c", 0x15ea);
    }
    fclShopAddOfferRows(owner, offers, 0);
    if (alt == 0) {
        s32 i;
        s32 count = fclShopGetSocialLinkLevel(4);
        for (i = 1; i <= count; i++) {
            FclShopOfferList *entry;
            if (i < 0 || config->entryCount < i) {
                K_Assert("fclShopMisc.c", 0x1df);
            }
            entry = &config->entries[i];
            if (entry != NULL) {
                fclShopAddOfferRows(owner, entry, 0);
            }
        }
    }
    if (alt == 0) {
        NmContext *filter;
        datRefreshShopStock(title);
        if ((filter = fclShopCreateTradeSnapshotList(title, alt)) != NULL) {
            fclShopMarkChangedOfferRows(owner, filter);
            nmCmdListDestroy(filter);
        }
    }
    nmCmdListRequestOpen(owner);
    nmCmdListSetUpdateCallback(owner, fclShopListUpdateAntique);
    nmCmdListSetDrawCallback(owner, fclShopListDrawPanelAntique);
    nmCmdListSetItemCallback(owner, fclShopListDrawRowAntique);
    nmCmdListSetPosition(owner, 0x39, 0x48);
    nmContextManager(owner)->fadeInFrames = 10;
    nmContextManager(owner)->fadeOutFrames = 5;
    return owner;
}

/* measured: 003FF150 nd 312 -> 0 with the saved offer-rank bound. */
#pragma push
#pragma opt_loop_invariants on
/* Trade list as of the earlier visit (for the NEW markers).
 * The same list as fclShopCreateTradeList but for the previous stock result (value holds the offer flags, kind the offer rank). */
// Provisional name: what the history / last-visit date stamp is for is inferred from the call flow
// FUN_003FF150
NmContext *fclShopCreateTradeSnapshotList(s32 title, s32 alt)
{
    FclShopOfferList *offers;
    FclShopStockConfig *config;
    NmContext *owner;
    FclShopListWork *work;
    FclShopStockResult date;
    u32 flags;

    datGetShopStockPrevious(title, &date);
    flags = fclShopGetOfferFlags();
    fclShopSetOfferFlags(date.value);
    owner = nmCmdListCreate(0, 0x58, 5, 0x1a);
    work = nmContextManager(owner)->work;
    config = &sFclShopTradeOfferConfig;
    if (alt == 0) {
        work->listKind = -2;
        offers = &config->defaultOffers;
    } else {
        work->listKind = -3;
        offers = &config->alternateOffers;
    }
    if (offers == NULL) {
        K_Assert("fclShopMisc.c", 0x162f);
    }
    fclShopAddOfferRows(owner, offers, 0);
    if (alt == 0) {
        s32 count = date.kind;
        s32 i;
        for (i = 1; i <= count; i++) {
            FclShopOfferList *entry;
            if (i < 0 || config->entryCount < i) {
                K_Assert("fclShopMisc.c", 0x1df);
            }
            entry = &config->entries[i];
            if (entry != NULL) {
                fclShopAddOfferRows(owner, entry, 0);
            }
        }
    }
    fclShopSetOfferFlags((u16)flags);
    return owner;
}
#pragma pop
#pragma opt_loop_invariants reset

// Provisional name: run (f6-mal, flip 7673, TRADE page of the antique shop): one call (TRADE list, node, out); the function is void; no row was new in this fixture, so the marking (FCL_SHOP_ROW_NEW set for new or changed rows) was not seen
// FUN_003FF460
void fclShopMarkChangedOfferRows(NmContext* menu, NmContext* filter)
{
    NmNode* entry;

    for (entry = menu->list.head; entry != NULL; entry = entry->next) {
        FclShopListNode* row = ((FclShopListMeta*)entry->obj)->data;
        NmNode* found;
        if ((found = nmListFindNodeByKey(filter, &filter->list, row->item.id)) != NULL) {
            FclShopListNode* other = ((FclShopListMeta*)found->obj)->data;
            s32 same = row->item.stat[1] == other->item.stat[1] &&
                  row->item.stat[0] == other->item.stat[0] &&
                  row->item.stat[3] == other->item.stat[3] &&
                  row->item.stat[2] == other->item.stat[2];
            if (!same) {
                row->flags |= FCL_SHOP_ROW_NEW;
            }
            nmListRemoveAndFreeNode(filter, &filter->list, found);
        } else {
            row->flags |= FCL_SHOP_ROW_NEW;
        }
    }
}

// FUN_003FF570
u32 fclShopTradeListStep(FclShopListOwner *task)
{
    u32 finished = nmCmdListUpdate(task) == NMCMD_UPDATE_CLOSED_FINISHED;

    if (nmCmdListGetMovedDown(task) != 0 || nmCmdListGetMovedUp(task) != 0) {
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
    }
    if (nmCmdListWasPagedDown(task) != 0 || nmCmdListWasPagedUp(task) != 0) {
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_PAGE);
    }
    return finished;
}

// W325 pragma sweep: opt_common_subs off nd718 -> nd713 (obj 1004/1008).
/* Draw one entry of the shop's top menu (frame plus label sprites).
 * Draws a shop menu row's label from its sprite tables (baseIds[mode][variant], ids per mode) with a scale/alpha:
 * variant 1 when flags & 1 (selected); columns[mode][row] picks the entry's sprite column. */
// FUN_003FF630
void fclShopMenuDrawEntry(s32 x, s32 y, s32 depth, s32 alpha, f32 scale, s16 sprite, s16 row, u32 flags)
{
    s16 baseIds[9][2] = { { 7, 12 }, { 7, 12 }, { 7, 12 }, { 4, 8 }, { 15, 22 }, { 7, 12 }, { 7, 12 }, { 7, 12 }, { 7, 12 } };
    u8 columns[9][14] = {
        { 0, 2, 3, 4, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0 },
        { 0, 1, 2, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        { 0, 1, 2, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        { 0, 0, 1, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        { 1, 0, 4, 5, 0, 0, 0, 3, 2, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        { 0, 0, 1, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
        { 0, 0, 4, 5, 0, 0, 0, 0, 0, 0, 1, 2, 3, 0 },
    };
    s16 ids0[20] = { 3, 13, 8, 18, 3, 14, 8, 19, 4, 15, 9, 20, 5, 16, 10, 21, 6, 17, 11, 22 };
    s16 ids1[16] = { 3, 13, 8, 17, 4, 14, 9, 18, 5, 15, 10, 19, 6, 16, 11, 20 };
    s16 ids2[16] = { 3, 13, 8, 17, 4, 14, 9, 18, 5, 15, 10, 19, 6, 16, 11, 20 };
    s16 ids3[12] = { 1, 9, 5, 12, 2, 10, 6, 13, 3, 11, 7, 14 };
    s16 ids4[24] = { 9, 23, 16, 29, 10, 24, 17, 30, 11, 25, 18, 31, 12, 26, 19, 32, 13, 27, 20, 33, 14, 28, 21, 34 };
    s16 ids6[12] = { 3, 13, 8, 17, 5, 15, 10, 19, 6, 16, 11, 20 };
    s16 ids8[16] = { 3, 13, 8, 17, 4, 14, 9, 18, 5, 15, 10, 19, 6, 16, 11, 20 };
    s16 *tables[9] = { ids0, ids1, ids2, ids3, ids4, NULL, ids6, NULL, ids8 };
    s16 *ids;
    s32 variant;

    variant = 0;
    if ((flags & 1) != 0) {
        variant = 1;
    }
    if (tables[sprite] != NULL) {
        ids = tables[sprite];
    }
    fclDrawPackSpriteEx(x, y, 0.0f, alpha, baseIds[sprite][variant], 0, 0, 0, 0.0f, scale, scale);
    fclDrawPackSpriteEx(x, y, 0.0f, alpha, ids[variant * 2 + columns[sprite][row] * 4], 0, 0, 0, 0.0f, scale, scale);
    if ((flags & 2) != 0) {
        fclDrawPackSpriteEx(x, y, 0.0f, alpha, ids[variant * 2 + 1 + columns[sprite][row] * 4], 0, 0, 0, 0.0f, scale, scale);
    }
}
#pragma opt_common_subs reset

/* measured: 003FFA20 nd 14 -> 0. */
#pragma push
#pragma opt_propagation off
/* Draw the expanding fade-out echo of the menu entry the player just picked.
 * Draws a selected row again scaled up by 0.5 (mode 0) or 0.25 (cos curve) while its alpha fades (255 or 128 to 0)
 * for `duration` frames; returns 1 when elapsed >= duration (the caller deletes the node). */
// FUN_003FFA20
s32 fclShopMenuDrawFlash(s32 x, s32 y, FclShopFadeRow* row)
{
    f32 scale;
    s32 alpha;
    s16 sprite;
    s16 rowIndex;

    if (row->mode == 0) {
        s16 duration = row->duration;
        s16 elapsed = row->elapsed;
        scale = 1.0f + (0.5f * (f32)elapsed) / (f32)duration;
        alpha = 255 - (elapsed * 255) / duration;
    } else {
        f32 elapsed = row->elapsed;
        f32 halfPi = gHalfPi;
        scale = 1.0f + 0.25f * -cosf(halfPi + (halfPi * elapsed) / (f32)row->duration);
        alpha = 128 - (row->elapsed * 128) / row->duration;
    }
    sprite = row->frame;
    rowIndex = row->count - 1;
    fclShopMenuDrawEntry(x, y, 0, alpha, scale, sprite, rowIndex, 1);
    if (++row->elapsed >= row->duration) {
        return 1;
    }
    return 0;
}
#pragma pop
#pragma opt_propagation reset

/* Grey out the menu rows (BUY ...) whose item list would be empty.
 * For each menu row (FclShopMenuNode.kind 1, 5, 6 ...) probes the shop with fclShopHasBuyableItems on a throw-away list
 * (options 0 / 1 / 2) and sets flag 1 (greyed out) when nothing is buyable. */
// Provisional name: what each state number means (greyed / normal / selected / hidden)
// FUN_003FFBB0
void fclShopMenuUpdateRowStates(FclShopListOwner *owner, FclShopListLink *firstLink)
{
    FclShopListLink *link;

    for (link = firstLink; link != NULL; link = link->next) {
        FclShopMenuNode *node = ((FclShopListMeta *)link->obj)->data;
        u32 mode;
        NmContext *task;
        s32 result;

        switch (node->kind) {
        case 1:
            mode = fclShopGetMode();
            task = nmCmdListCreate(0, 0x58, 5, 0x1a);
            result = fclShopHasBuyableItems(task, mode, 0);
            nmCmdListDestroy(task);
            if (result == 0) {
                node->flags |= FCL_MENU_ROW_UNAVAILABLE;
            }
            break;
        case FCL_SHOP_ACTION_BUY_WEAPONS:
            mode = fclShopGetMode();
            task = nmCmdListCreate(0, 0x58, 5, 0x1a);
            result = fclShopHasBuyableItems(task, mode, 1);
            nmCmdListDestroy(task);
            if (result == 0) {
                node->flags |= FCL_MENU_ROW_UNAVAILABLE;
            }
            break;
        case FCL_SHOP_ACTION_BUY_ARMOR:
            mode = fclShopGetMode();
            task = nmCmdListCreate(0, 0x58, 5, 0x1a);
            result = fclShopHasBuyableItems(task, mode, 2);
            nmCmdListDestroy(task);
            if (result == 0) {
                node->flags |= FCL_MENU_ROW_UNAVAILABLE;
            }
            break;
        case FCL_SHOP_ACTION_REGISTER_PERSONA:
            result = fclShopHasChangedRegisteredPersona();
            if (result == 0) {
                node->flags |= FCL_MENU_ROW_UNAVAILABLE;
            } else {
                node->flags &= ~(u32)FCL_MENU_ROW_UNAVAILABLE;
            }
            break;
        case FCL_SHOP_ACTION_CANCEL_REQUEST:
            result = datCountRequests();
            if (result == 0) {
                node->flags |= FCL_MENU_ROW_UNAVAILABLE;
            } else {
                node->flags &= ~(u32)FCL_MENU_ROW_UNAVAILABLE;
            }
            break;
        }
    }
}

// FUN_003FFE00
void fclShopMenuRefresh(FclShopMenu *handles)
{
    FclShopListOwner *owner;
    FclShopListLink *link;

    if (handles != NULL) {
        owner = handles->owner;
        for (link = owner->list.head; link != NULL; link = link->next) {
            fclShopMenuUpdateRowStates(owner, link);
        }
    }
}

// W212: signed-byte and typed-callback transfer measured nd914 -> nd972 (1344 -> 1320 bytes); rejected.
// W212: retaining the final callback across calls fixed the 0x100-byte frame but measured nd914 -> nd942 and 1344/1344 -> 1352/1344; rejected as over-window.
// W325 pragma sweep: opt_loop_invariants on nd953 -> nd939 (obj 1328/1344).
// W325 pragma sweep: opt_common_subs off nd953 -> nd894 (obj 1344/1344).
/* Each case builds its entry kinds in an array-initialised local (retail's byte-pair copy loop from the pooled template, at a stack slot of
   its own) and copies them with one ld/sd into `items`; a struct local would be a single ld/sd from the template (measured), hence the
   one-element arrays.  Mode 8 never sets `id` (retail passes the unwritten $s3 at 0x400254) and calls datGetFlag twice for nothing
   (0x400108, 0x400114); the flags switch has cases for bits retail never sets. */
/* Create the shop's top menu (BUY / SELL / TALK / LEAVE rows) for a shop mode.
 * Builds the shop's top menu: per mode the position, sprite id, row count and preset of entry kinds (the police box
 * uses {5, 6, 2, 3, 4}), adds one row per kind (greyed out when its list would be empty) and a helper list for the
 * flash echoes of picked rows. */
// FUN_003FFE60
FclShopMenu *fclShopMenuCreate(s32 mode)
{
    s32 flags;
    s32 id;
    s32 count;
    FclShopMenu *handles;
    NmDrawCallback draw = fclShopMenuDrawPanelDefault;
    NmItemCallback itemDraw = fclShopMenuDrawRow;
    NmNode *node;
    s32 x;
    s32 y;
    FclShopListOwner *owner;
    FclShopListOwner *helper;
    FclShopMenuPreset items;
    s32 i;

    switch (mode) {
    case 0:
        x = 0x9a;
        y = 0x81;
        id = 0x66;
        count = 5;
        {
            FclShopMenuPreset preset[1] = { { { 5, 6, 2, 3, 4 } } };
            items = preset[0];
        }
        break;
    case FCL_SHOP_PHARMACY:
        x = 0xd7;
        y = 0x64;
        id = 0x70;
        count = 4;
        {
            FclShopMenuPreset preset[1] = { { { 1, 2, 3, 4 } } };
            items = preset[0];
        }
        draw = fclShopMenuDrawPanelDrugstore;
        break;
    case FCL_SHOP_ANTIQUES:
        flags = 0;
        if (datGetFlag(FLG_SHOP_MENU_4_ALT_PRESET) != 0) {
            flags |= FCL_ANTIQUE_INCLUDE_FUSION;
        }
        id = 0x62;
        switch (flags) {
        case 0:
            x = 0xa8;
            y = 0x6c;
            count = 4;
            {
                FclShopMenuPreset preset[1] = { { { 9, 8, 3, 4 } } };
                items = preset[0];
            }
            break;
        case 1:
            x = 0x77;
            y = 0x6c;
            count = 5;
            {
                FclShopMenuPreset preset[1] = { { { 1, 9, 8, 3, 4 } } };
                items = preset[0];
            }
            break;
        case FCL_ANTIQUE_INCLUDE_FUSION:
            x = 0x77;
            y = 0x6c;
            count = 5;
            {
                FclShopMenuPreset preset[1] = { { { 7, 9, 8, 3, 4 } } };
                items = preset[0];
            }
            break;
        case FCL_ANTIQUE_PRESET_FUSION_AND_BUY:
            x = 0x46;
            y = 0x6c;
            count = 6;
            {
                FclShopMenuPreset preset[1] = { { { 7, 1, 9, 8, 3, 4 } } };
                items = preset[0];
            }
            break;
        }
        draw = fclShopMenuDrawPanelAntique;
        break;
    case FCL_SHOP_ELIZABETH:
        x = 0x28;
        y = 0x16d;
        datGetFlag(FLG_VELVET_REQUESTS_INTRO_SEEN);
        datGetFlag(FLG_VELVET_COMPENDIUM_INTRO_SEEN);
        count = 6;
        {
            FclShopMenuPreset preset[1] = { { { 10, 11, 12, 13, 3, 4 } } };
            items = preset[0];
        }
        break;
    case FCL_SHOP_SCHOOL_STORE:
        x = 0x5d;
        y = 0x55;
        id = 0x71;
        count = 3;
        {
            FclShopMenuPreset preset[1] = { { { 1, 3, 4 } } };
            items = preset[0];
        }
        break;
    case FCL_SHOP_LOT:
        x = 0xe6;
        y = 0x16d;
        id = 0x70;
        count = 3;
        {
            FclShopMenuPreset preset[1] = { { { 1, 3, 4 } } };
            items = preset[0];
        }
        break;
    default:
        x = 0xe6;
        y = 0x16d;
        id = 0x70;
        count = 4;
        {
            FclShopMenuPreset preset[1] = { { { 1, 2, 3, 4 } } };
            items = preset[0];
        }
        break;
    }
    owner = nmCmdListCreate(0, 0xc, 0xa, id);
    handles = nmContextManager(owner)->work;
    handles->owner = owner;
    helper = nmListAllocContext(4, NULL, NULL, NULL);
    nmContextManager(helper)->flags = mode;
    handles->helper = helper;
    handles->mode = mode;
    for (i = 0; i < count; i++) {
        s32 kind = items.kinds[i];

        node = nmCmdListAddItem(owner, kind, 8, NULL);
        ((FclShopMenuNode *)((FclShopListMeta *)node->obj)->data)->kind = items.kinds[i];
        fclShopMenuUpdateRowStates(owner, node);
    }
    nmCmdListAddFlags(owner, NMCMD_FLAG_HORIZONTAL);
    nmCmdListSetPosition(owner, x, y);
    nmCmdListRequestOpen(owner);
    nmCmdListSetDrawCallback(owner, draw);
    nmCmdListSetItemCallback(owner, itemDraw);
    nmContextManager(owner)->fadeInFrames = 10;
    nmContextManager(owner)->fadeOutFrames = 10;
    return handles;
}

// FUN_004003A0
void fclShopMenuDestroy(FclShopMenu *handles)
{
    if (handles != NULL) {
        if (handles->helper != 0) {
            nmListDestroyContext(handles->helper);
        }
        nmCmdListDestroy(handles->owner);
    }
}

// W417 failed shape probes: top-level inversion nd342, direct sentinel return nd340, nested branch restructure nd291, flag/inner reorder nd207, direct zero return nd205, branch return nd31 (obj664), and final direct return nd137 (obj668); reverted. The explicit branch return 4 is exact.
/* A valid choice or cancel locks input and requests a close. Return the row ID for a choice, 4 for cancel, -1 for
 * NMCMD_UPDATE_CLOSED, otherwise 0. Movement, valid choices and cancel add markers; a disabled choice only sounds
 * an error. */
// FUN_004003F0
u32 fclShopMenuUpdate(FclShopMenu* handles)
{
    FclShopListOwner* owner;
    FclShopListLink* selected;
    FclShopListLink* link;
    u32 result;

    owner = handles->owner;
    if (nmCmdListUpdate(owner) == NMCMD_UPDATE_CLOSED) {
        return 0xffffffff;
    }
    selected = owner->list.cursor;
    link = (FclShopListLink*)nmCmdListGetConfirmed(owner);
    if (link != 0) {
        if ((*(u32*)((FclShopListMeta *)link->obj)->data & 1) != 0) {
            sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_ERROR);
            return 0;
        }
        nmCmdListLockInput(owner);
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
        result = link->id;
        nmCmdListRequestClose(owner);
        FclShopSpawnMarker(handles, selected, FCL_MARKER_ON_CLOSE, 0);
        return result;
    }
    link = (FclShopListLink*)nmCmdListIsCancelled(owner);
    if (link != 0) {
        nmCmdListLockInput(owner);
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
        nmCmdListRequestClose(owner);
        FclShopSpawnMarker(handles, selected, FCL_MARKER_ON_CLOSE, 0);
        return 4;
    }
    if (nmCmdListGetMovedDown(owner) != 0 || nmCmdListGetMovedUp(owner) != 0) {
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
        FclShopSpawnMarker(handles, selected, FCL_MARKER_ON_MOVE, 1);
    }
    return 0;
}

// FUN_00400690
u32 fclShopMenuDraw(FclShopMenu *handles)
{
    nmCmdListDraw(handles->owner);
    return 0;
}

// FUN_004006C0
void fclShopMenuDrawPanelDefault(s32 x, s32 y, u32 alpha, void* context)
{
    FclShopListOwner * owner = context;
  FclShopListOwner *list;
  FclShopListLink *link;
  FclShopListLink *current;
  FclShopFadeRow *row;
  int done;

  list = ((FclShopMenu *)nmContextManager(owner)->work)->helper;
  link = list->list.head;
  while (link != 0) {
    row = (FclShopFadeRow *)(link->obj);
    done = fclShopMenuDrawFlash(row->first,row->second,row);
    current = link;
    link = link->next;
    if (done != 0) {
      nmListRemoveAndFreeNode(list,&list->list,current);
    }
  }
}

/* Panel draw callback of the pharmacy's top menu.
 * Pharmacy frame sprites 0x15-0x18 and the flash helper rows. */
// FUN_00400740
void fclShopMenuDrawPanelDrugstore(s32 x, s32 y, u32 alpha, void* context)
{
    FclShopListOwner * owner = context;
  FclShopListOwner *list;
  FclShopListLink *link;
  FclShopListLink *current;
  FclShopFadeRow *row;
  int done;
  FclShopMenu *handles;

  handles = (FclShopMenu *)nmContextManager(owner)->work;
  fclDrawPackSprite(x, y, 1.0f, alpha, 0x15, 0);
  fclDrawPackSprite(x, y, 1.0f, alpha, 0x16, 0);
  fclDrawPackSprite(x + 0x15d, y, 1.0f, alpha, 0x15, 0);
  fclDrawPackSprite(x + 0x15d, y, 1.0f, alpha, 0x16, 0);
  fclDrawPackSprite(x + 0x70, y, 1.0f, alpha, 0x17, 0);
  fclDrawPackSprite(x + 0x70, y, 1.0f, alpha, 0x18, 0);
  fclDrawPackSprite(x + 0xe0, y, 1.0f, alpha, 0x17, 0);
  fclDrawPackSprite(x + 0xe0, y, 1.0f, alpha, 0x18, 0);
  list = handles->helper;
  link = list->list.head;
  while (link != 0) {
    row = (FclShopFadeRow *)(link->obj);
    done = fclShopMenuDrawFlash(row->first,row->second,row);
    current = link;
    link = link->next;
    if (done != 0) {
      nmListRemoveAndFreeNode(list,&list->list,current);
    }
  }
}

/* Panel draw callback of the antique shop's top menu.
 * Frame sprites by row count (4: 0x53/0x54, 5: 0x51/0x52, 6: 0x4f/0x50) and the flash helper rows. */
// FUN_004008F0
void fclShopMenuDrawPanelAntique(s32 x, s32 y, u32 alpha, void* context)
{
    FclShopListOwner* owner = context;
    FclShopMenu* handles = nmContextManager(owner)->work;
    NmContext* markers;
    NmNode* node;

    switch (owner->list.count) {
    case 4:
        fclDrawPackSprite(x, y, 1.0f, alpha, 0x53, 0);
        fclDrawPackSprite(x, y, 1.0f, alpha, 0x54, 0);
        break;
    case 5:
        fclDrawPackSprite(x, y, 1.0f, alpha, 0x51, 0);
        fclDrawPackSprite(x, y, 1.0f, alpha, 0x52, 0);
        break;
    case 6:
        fclDrawPackSprite(x, y, 1.0f, alpha, 0x4f, 0);
        fclDrawPackSprite(x, y, 1.0f, alpha, 0x50, 0);
        break;
    }
    markers = handles->helper;
    node = markers->list.head;
    while (node != NULL) {
        FclShopFadeRow* row = node->obj;
        s32 done = fclShopMenuDrawFlash(row->first, row->second, row);
        NmNode* current = node;
        node = node->next;
        if (done != 0) {
            nmListRemoveAndFreeNode(markers, &markers->list, current);
        }
    }
}

/* measured: 00400A90 nd 66 -> 0. */
#pragma push
#pragma opt_propagation off
/* Draws one top-menu row while the menu fades out: the selected row slides off to the right.
 * Row draw for display state 0x14 (FADING_OUT): the cursor row slides right by elapsed*600/fadeOutFrames px at full
 * alpha, other rows keep their alpha (dimmed by gFclShopDimAlphaScale when flagged), through fclShopMenuDrawEntry with
 * variant selected|2 */
// FUN_00400A90
void fclShopMenuDrawRowSelected(s32 x, s32 y, s32 alpha, FclShopListOwner* owner, FclShopListLink* link)
{
    s32 drawAlpha = alpha;
    NmManager* manager = owner->work;
    FclShopMarker* marker = manager->work;
    FclShopMenuNode* row = ((FclShopListMeta*)link->obj)->data;
    s32 selected = 0;
    s32 xOffset = 0;
    s32 elapsed = manager->fadeFrame;
    s32 duration = manager->fadeOutFrames;
    f32 scale;
    s16 sprite;
    s16 rowIndex;

    if (link == owner->list.cursor) {
        selected = 1;
    }
    if (selected != 0) {
        xOffset = (s32)((f32)(elapsed * 600) / (f32)duration);
        drawAlpha = 0xff;
    }
    if ((row->flags & FCL_MENU_ROW_UNAVAILABLE) != 0) {
        drawAlpha = (s32)((f32)drawAlpha * gFclShopDimAlphaScale);
    }
    x += xOffset;
    scale = 1.0f;
    sprite = marker->id;
    rowIndex = link->id - 1;
    fclShopMenuDrawEntry(x, y, 0, drawAlpha, scale, sprite, rowIndex, selected | 2);
}
#pragma pop
#pragma opt_propagation reset

/* Used in both stationary draw states. */
static inline void FclShopDrawBadge(s32 x, s32 y, s32 alpha, FclShopListOwner* owner, FclShopListLink* link)
{
    FclShopMarker* marker = nmContextManager(owner)->work;
    FclShopMenuNode* row = ((FclShopListMeta*)link->obj)->data;
    s32 selected = 0;
    f32 scale;
    s16 sprite;
    s16 rowIndex;

    if (link == owner->list.cursor) {
        selected = 1;
    }
    if ((row->flags & FCL_MENU_ROW_UNAVAILABLE) != 0) {
        alpha = (s32)((f32)alpha * gFclShopDimAlphaScale);
    }
    scale = 1.0f;
    sprite = marker->id;
    rowIndex = link->id - 1;
    fclShopMenuDrawEntry(x, y, 0, alpha, scale, sprite, rowIndex, selected | 2);
}

/* measured: 00400B90 nd 76 -> 0. */
#pragma push
#pragma opt_propagation off
// FUN_00400B90
void fclShopMenuDrawRow(s32 x, s32 y, u32 alpha, void* context, void* node)
{
    FclShopListOwner* owner = context;
    FclShopListLink* link = node;
    switch (nmCmdListGetDisplayState(owner)) {
    case NMCMD_DISPLAY_FADING_IN:
        FclShopDrawBadge(x, y, alpha, owner, link);
        break;
    case NMCMD_DISPLAY_FADING_OUT:
        fclShopMenuDrawRowSelected(x, y, alpha, owner, link);
        break;
    case NMCMD_DISPLAY_SHOWN:
        FclShopDrawBadge(x, y, alpha, owner, link);
        break;
    }
}
#pragma pop
#pragma opt_propagation reset

// FUN_00400D60
FclShopBgManager *fclShopMiscBgManagerCreate(void)
{
    FclShopListOwner *owner;
    FclShopBgManager *work;
    KwlnTask *task;

    owner = (FclShopListOwner *)nmListAllocContext(0x20, 0, 0, 0);
    work = owner->work;
    work->listTask = owner;
    task = kwlnTaskCreate(0, "fclShopDrawBGLow", KWLN_PRIO_ETC_DRAW_BEGIN, fclShopMiscUpdateDrawBgLowTask, 0, work);
    work->task = task;
    task = kwlnTaskCreate(task, "fclShopDrawBGHighLow", KWLN_PRIO_ETC_DRAW_MINUS_10, fclShopMiscUpdateDrawBgHighLowTask, 0, work);
    kwlnTaskCreate(task, "fclShopDrawBGHighTop", KWLN_PRIO_ETC_DRAW_MINUS_8, fclShopMiscUpdateDrawBgHighTopTask, 0, work);
    work->target = -1;
    return work;
}

// FUN_00400E30
void fclShopMiscBgManagerDestroy(FclShopBgManager *work)
{
    if (work != NULL && work->listTask != 0) {
        if (work->task != NULL) {
            kwlnTaskDestroyWithHierarchy(work->task);
        }
        nmListDestroyContext(work->listTask);
    }
}

/* Per-frame update of the shop BG layers: fires the track events and steps every layer. */
// FUN_00400E90
void fclShopMiscBgManagerUpdate(FclShopBgManager* work)
{
    NmContext* list = work->listTask;
    NmNode* node;
    FclShopBgLayer* row;
    u32 animating;

    if ((work->flags & FCL_BG_MANAGER_ACTIVE) != 0) {
        if ((work->flags & FCL_BG_MANAGER_DISPATCH_EVENTS) != 0) {
            FclShopBgTrack* track = &work->layout->tracks[work->track];
            FclShopBgEvent* events = track->events;
            s32 i;
            s32 elapsed = 0;

            for (i = 0; i < track->count; i++) {
                FclShopBgEvent* event;

                event = &events[i];
                if (work->frame == event->frame) {
                    node = nmListFindNodeById(list, &list->list, event->row + 1);
                    row = node->obj;
                    if ((row->flags & FCL_BG_LAYER_ACTIVE) == 0) {
                        row->flags |= FCL_BG_LAYER_ACTIVE;
                        row->flags |= FCL_BG_LAYER_ACTIVATION_LATCH;
                    } else {
                        switch (event->operation) {
                        case FCL_BG_OP_DEACTIVATE:
                            row->flags &= ~1;
                            row->flags &= ~2;
                            break;
                        }
                    }
                    if (row->def->advance == NULL) {
                        K_Assert("fclShopMisc.c", 0x192a);
                    }
                    row->def->advance(work, row, event);
                }
                if (event->frame <= work->frame) {
                    elapsed++;
                }
            }
            if (elapsed == track->count) {
                work->flags &= ~2;
            }
        }
        animating = 0;
        for (node = list->list.head; node != NULL; node = node->next) {
            row = node->obj;
            if ((row->flags & FCL_BG_LAYER_ACTIVE) != 0) {
                switch (row->def->advance(work, row, NULL)) {
                case 0:
                    animating = 1;
                    break;
                case 1:
                    row->flags &= ~2;
                    break;
                case 2:
                    row->flags &= ~1;
                    break;
                }
            }
            row->frame++;
            if (row->frame >= 0xfffffff) {
                row->frame = 0xfffffff;
            }
        }
        work->frame++;
        if (work->frame >= 0xfffffff) {
            work->frame = 0xfffffff;
        }
        if ((work->flags & FCL_BG_MANAGER_TARGET_PENDING) != 0 && !animating) {
            work->flags &= ~4;
            work->flags |= FCL_BG_MANAGER_DISPATCH_EVENTS;
            work->track = work->target;
            work->frame = 0;
        }
    }
}

// FUN_00401170
void fclShopMiscBgManagerDrawPhase3(FclShopBgManager* work)
{
    FclShopListLink* link;
    FclShopListOwner* owner;
    u32 flags = work->flags;
    u32 active = flags & 1;

    if (active == 0) {
        return;
    }
    owner = work->listTask;
    /* Same guard and draw-pass shape as the phase 0 and phase 4 callbacks. */
    if (active != 0) {
        for (link = owner->list.head; link != NULL; link = link->next) {
            FclShopBgLayer* row = link->obj;
            FclShopBgLayerDef* def = row->def;
            if (def->drawPhase == FCL_BG_PHASE_NODE && (row->flags & FCL_BG_LAYER_ACTIVE) != 0 && def->draw != NULL) {
                def->draw(work, row);
            }
        }
    }
}

// FUN_00401210
void* fclShopMiscUpdateDrawBgLowTask(KwlnTask* task)
{
    FclShopBgManager *work = task->workData;
    FclShopListLink *link;
    FclShopListOwner *owner;
    u32 flags = work->flags;
    u32 active = flags & 1;

    if (active == 0) {
        return KWLNTASK_CONTINUE;
    }
    owner = work->listTask;
    if (active != 0) {
        for (link = owner->list.head; link != NULL; link = link->next) {
            FclShopBgLayer *row = (FclShopBgLayer *)(link->obj);
            FclShopBgLayerDef *def = row->def;

            if (def->drawPhase == 0 && (row->flags & FCL_BG_LAYER_ACTIVE) != 0 && def->draw != NULL) {
                (*def->draw)(work, row);
            }
        }
    }
    return KWLNTASK_CONTINUE;
}

// FUN_004012C0
void* fclShopMiscUpdateDrawBgHighLowTask(KwlnTask* task)
{
    FclShopBgManager *work = task->workData;
    FclShopListLink *link;
    FclShopListOwner *owner;

    if ((work->flags & FCL_BG_MANAGER_ACTIVE) == 0) {
        return KWLNTASK_CONTINUE;
    }
    owner = work->listTask;
    if ((work->flags & FCL_BG_MANAGER_ACTIVE) != 0) {
        for (link = owner->list.head; link != NULL; link = link->next) {
            FclShopBgLayer *row = (FclShopBgLayer *)(link->obj);
            FclShopBgLayerDef *def = row->def;

            if (def->drawPhase == FCL_BG_PHASE_HIGH_LOW && (row->flags & FCL_BG_LAYER_ACTIVE) != 0 && def->draw != NULL) {
                (*def->draw)(work);
            }
        }
    }
    return KWLNTASK_CONTINUE;
}

// FUN_00401370
void* fclShopMiscUpdateDrawBgHighTopTask(KwlnTask* task)
{
    FclShopBgManager *work = task->workData;
    FclShopListLink *link;
    FclShopListOwner *owner;
    u32 flags = work->flags;
    u32 active = flags & 1;

    if (active == 0) {
        return KWLNTASK_CONTINUE;
    }
    owner = work->listTask;
    if (active != 0) {
        for (link = owner->list.head; link != NULL; link = link->next) {
            FclShopBgLayer *row = (FclShopBgLayer *)(link->obj);
            FclShopBgLayerDef *def = row->def;

            if (def->drawPhase == FCL_BG_PHASE_HIGH_TOP && (row->flags & FCL_BG_LAYER_ACTIVE) != 0 && def->draw != NULL) {
                (*def->draw)(work);
            }
        }
    }
    return KWLNTASK_CONTINUE;
}

// Residual: retail adds the title def array base before the row offset (base + offset); typed array indexing emits offset + base, matching needs a hoisted byte offset temp (banned stride math).
/* measured: retail indexes the definition table before adding its base (nd 4 -> 0, same 192 bytes). */
#pragma push
#pragma opt_loop_invariants on
// FUN_00401420
void fclShopMiscBgManagerSetLayout(FclShopBgManager *work, FclShopBgLayout *layout)
{
  FclShopListOwner *owner;
  FclShopListLink *link;
  FclShopBgLayer *row;
  int i;

  work->layout = layout;
  owner = work->listTask;
  for (i = 0; i < layout->count; i = i + 1) {
    link = (FclShopListLink *)nmListAppendNewNode(owner,owner->list.count + 1,layout->def[i].extraSize + 0x10);
    row = (FclShopBgLayer *)(link->obj);
    row->def = layout->def + i;
    if (layout->def[i].extraSize != 0) {
      row->extra = row + 1;
    }
  }
}
#pragma pop

// FUN_004014E0
u32 fclShopMiscBgManagerRunSetup(FclShopBgManager *work)
{
  FclShopListLink *link;
  FclShopBgLayer *row;
  u32 flags;

  for (link = work->listTask->list.head; link != 0; link = link->next) {
    row = (FclShopBgLayer *)(link->obj);
    if ((row->def->setup != 0) && ((row->flags & FCL_BG_LAYER_SETUP_DONE) == 0)) {
      if (row->def->setup(work, row) == 0) {
        return 0;
      }
      row->flags = row->flags | FCL_BG_LAYER_SETUP_DONE;
    }
  }
  flags = work->flags;
  work->flags = flags & 0xfffffffe;
  work->flags = flags & 0xfffffffe | 2;
  return 1;
}

// FUN_004015A0
void fclShopMiscBgManagerSetTarget(FclShopBgManager *work, s32 target)
{
    if (work->target != target) {
        if ((work->flags & FCL_BG_MANAGER_ACTIVE) != 0) {
            work->flags |= FCL_BG_MANAGER_TARGET_PENDING;
        }
        work->flags |= FCL_BG_MANAGER_ACTIVE;
        work->target = target;
    }
}

// Provisional name: run: returns 1 then 0 on consecutive flips at the end of every shop visit (same pair as fclShopBgNodeIsSettled); the flags word (flag 2) was not read
// FUN_004015E0


u32 fclShopMiscBgManagerIsSettled(FclShopBgManager *work)



{

  return (work->flags & FCL_BG_MANAGER_DISPATCH_EVENTS) != 0;

}

// Provisional name: the meaning of the BG manager flag bits and phase numbers is read from the code only
// FUN_00401600


int fclShopMiscBgManagerControlMaestro(FclShopBgManager* work, KwlnTask* maestro, s32 phase)
{
  switch (phase) {
  case 1:
  case FCL_MAESTRO_OP_FADE_IN:
    H_Maestro_Rewind(maestro);
    H_Maestro_RequestDraw(maestro);
    break;
  case FCL_MAESTRO_OP_HIDE_AND_REWIND:
    H_Maestro_SetAlphaMult(maestro,0.0f);
    H_Maestro_Rewind(maestro);
    break;
  case FCL_MAESTRO_OP_DEACTIVATE:
  case 0x23:
    H_Maestro_Rewind(maestro);
    break;
  }
  return phase;
}

/* Bit mask of the persona's strongest stat(s).
 * Reads the persona's stats 0..4 (datPersonaGetTotalStat16(persona, i)) and returns a bit mask of the highest one(s) (1, 2, 4 ...
 * with ties OR-ed). */
// FUN_004016D0
u32 fclShopGetPersonaStatMask(void *persona)
{
    u32 flags;
    s32 best;
    s32 value;

    best = datPersonaGetTotalStat16(persona, 0);
    flags = 1;
    value = datPersonaGetTotalStat16(persona, 1);
    if (best <= value) {
        if (best == value) {
            flags |= FCL_PERSONA_STAT_MASK_MAGIC;
        } else {
            flags = 2;
        }
        best = value;
    }
    value = datPersonaGetTotalStat16(persona, 2);
    if (best < value) {
        if (best == value) {
            flags |= FCL_PERSONA_STAT_MASK_ENDURANCE;
        } else {
            flags = 4;
        }
        best = value;
    }
    value = datPersonaGetTotalStat16(persona, 3);
    if (best < value) {
        if (best == value) {
            flags |= FCL_PERSONA_STAT_MASK_AGILITY;
        } else {
            flags = 8;
        }
        best = value;
    }
    value = datPersonaGetTotalStat16(persona, 4);
    if (best < value) {
        if (best == value) {
            flags |= FCL_PERSONA_STAT_MASK_LUCK;
        } else {
            flags = 0x10;
        }
    }
    return flags;
}


// Provisional name: what base, landmark and key rule mean in the weapon-fusion data is unconfirmed
// FUN_00401800
int fclShopGetSkillUnlockFlag(u16 id)
{
    return fclShopFindSkillFlag(id);
}

static inline u32 fclShopSkillFlagUnset(s32 flagId)
{
    if (flagId != 0) {
        if (datGetFlag(flagId) == 0) {
            return 1;
        }
    }
    return 0;
}

// Provisional name: what base, landmark and key rule mean in the weapon-fusion data is unconfirmed
// FUN_00401890
u32 fclShopIsFusionEntryLocked(s32 id)
{
    return fclShopSkillFlagUnset(fclShopFindSkillFlag((u16)id));
}

// Provisional name: the role is read from the code and its callers only (no route ran it)
// FUN_00401950
u32 fclShopUnlockFusionEntry(u16 id)
{
    s32 flagId = fclShopFindSkillFlag(id);

    if (flagId != 0) {
        datSetFlag(flagId, 1);
    }
    return 0;
}

/* Cards that teach their skill to any persona are the shop's landmark items. */
static inline s32 fclShopIsOpenCard(u16 item)
{
    u32 i = 0;
    u32 listed;

    for (; (listed = fclShopLandmarkId(i)) != 0; i++) {
        if (item == listed) {
            return 1;
        }
    }
    return 0;
}

static inline s32 fclShopFindPersonaSkill(s32 personaId)
{
    FclShopPersonaSkill *row = gFclShopPersonaSkills;
    s32 count = gFclShopPersonaSkillCount;
    s32 i;

    for (i = 0; i < count; i++) {
        if (personaId == row[i].persona) {
            return row[i].skill;
        }
    }
    return 0;
}

static inline u16 fclShopItemKeyOf(u16 item)
{
    u32 i;
    FclShopItemKey *row;
    u32 count;

    row = gFclShopItemKeys;
    i = 0;
    count = gFclShopItemKeyCount;

    for (; i < count; i++) {
        if (row->item == item) {
            return row->key;
        }
        row++;
    }
    return 0;
}

static inline s32 fclShopKeyRuleFits(FclShopKeyRule *rule, DatPersonaWork *persona)
{
    K_ASSERT(rule != 0, 0x1a47);
    return (rule->affinity & fclShopGetPersonaStatMask(persona)) != 0 ? 1 : 0;
}

static inline FclShopKeyRule *fclShopFindKeyRule(s16 key, DatPersonaWork *persona)
{
    FclShopKeyRule *rule = gFclShopKeyRules;
    u32 i = 0;

    for (; i < gFclShopKeyRuleCount; i++) {
        if (rule->key == key && fclShopKeyRuleFits(rule, persona)) {
            return rule;
        }
        rule++;
    }
    return NULL;
}

#pragma push
/* measured: 00401A00: hoist the landmark literal to sp+0x60 above the scan; each iteration copies it to sp+0x70. */
#pragma opt_loop_invariants on
/* What the weapon fusion makes from this item and Persona (0 none, 1 by stat rule, 2 Persona-specific). */
// Provisional name: what base, landmark and key rule mean in the weapon-fusion data is unconfirmed
// FUN_00401A00
u32 fclShopFindFusionResult(s16 itemId, DatPersonaWork *persona, s16 *outSkill)
{
    FclShopKeyRule *rule;
    s16 fallback;
    s16 *skill;
    s32 personaSkill;

    if (outSkill != NULL) {
        skill = outSkill;
    } else {
        skill = &fallback;
    }
    K_ASSERT(persona != 0, 0x1aa8);
    personaSkill = fclShopFindPersonaSkill(persona->id);
    *skill = personaSkill;
    if (personaSkill != 0) {
        return 2;
    }
    rule = fclShopFindKeyRule(fclShopIsOpenCard(itemId) ? itemId : (s16)fclShopItemKeyOf(itemId), persona);
    if (rule == NULL) {
        return 0;
    }
    *skill = rule->skill;
    return 1;
}
#pragma opt_loop_invariants reset
#pragma pop

// FUN_00401C90
FclShopRange *fclShopFindLevelRange(FclShopRangeTable *table, DatPersonaWork *persona)
{
    FclShopRange *range = table->entry;
    u32 i = 0;
    u32 count = table->count;
    u8 key;

    while (i < count) {
        key = persona->level;
        if (range->lo <= key && range->hi >= key) {
            return range;
        }
        range++;
        i++;
    }
    return NULL;
}

// FUN_00401CF0
FclShopStageRow *fclShopFindStageRow(DatPersonaWork *persona)
{
    u8 key;
    FclShopStageRow *row;
    u32 index;
    u32 count;

    K_ASSERT(persona != 0, 0x1ada);
    row = (FclShopStageRow *)gFclShopStageRows;
    index = 0;
    count = gFclShopStageRowCount;
    while (index < count) {
        key = persona->level;
        if (row->lo <= key && row->hi >= key) {
            return row;
        }
        row++;
        index++;
    }
    return 0;
}

// Provisional name: the body is clear but its game meaning is unconfirmed (it never ran)
// FUN_00401D90
FclShopSlotRow *fclShopFindPersonaRow(DatPersonaWork *persona)
{
    FclShopSlotRow *row = gFclShopSlotRows;
    u32 i = 0;
    u32 count = gFclShopSlotRowCount;

    while (i < count) {
        if (row->slot == persona->id) {
            return row;
        }
        row++;
        i++;
    }
    return NULL;
}

#pragma push
#pragma opt_propagation off /* measured: fclShopBuildFusionResult 5 -> 0 edits; preserve the ID load and move at 00402158. */
/* measured: 00401DE0: the same landmark literal and per-iteration copy as 00401A00, at sp+0x80 and sp+0x90. */
#pragma opt_loop_invariants on
// Provisional name: what base, landmark and key rule mean in the weapon-fusion data is unconfirmed
// FUN_00401DE0
u32 fclShopBuildFusionResult(FclShopItemSource *source, FclShopItem *item, DatPersonaWork *persona)
{
    FclShopKeyRule *rule;
    FclShopRange *range;
    FclShopStageRow *stage;
    FclShopSlotRow *slotRow;
    const FclShopWeaponPricing *weapon;
    s32 personaId;
    s32 rawSkill;
    s16 skill;
    s16 itemId;
    s16 key;
    s16 episode;
    u16 skillId;
    s32 today;
    s16 date;

    K_ASSERT(item != NULL, 0x1b5d);
    K_ASSERT(persona != NULL, 0x1b5e);
    memset(source, 0, sizeof(*source));
    personaId = persona->id;
    rawSkill = fclShopFindPersonaSkill(personaId);
    skill = rawSkill;
    if (rawSkill != 0) {
        source->tradeFlags |= FCL_TRADE_TWO_DAY_DELIVERY;
        K_ASSERT(&source->equipment.id != NULL, 0x1b2f);
        datCreateEquipmentRolled(skill, &source->equipment);
    } else {
        itemId = item->id;
        if (fclShopIsOpenCard(itemId) != 0) {
            key = itemId;
            if (gPersonaTable[personaId].arcana == ARCANA_FOOL) {
                episode = 1;
            } else {
                episode = 0;
            }
        } else {
            key = (s16)fclShopItemKeyOf(itemId);
            if (gPersonaTable[personaId].arcana == ARCANA_FOOL) {
                episode = 1;
            } else {
                episode = 0;
            }
        }
        rule = fclShopFindKeyRule(key, persona);
        if (rule == NULL) {
            return 0;
        }
        K_ASSERT(rule != NULL, 0x1b37);
        skillId = rule->skill;
        weapon = datGetWeaponRecord((s16)skillId); /* sign extension at 00402134 */
        source->equipment.id = skillId;
        source->equipment.type = weapon->categoryMask;
        fclShopPackItemAttrs(source->equipment.type);
        /* Retail reloads source->equipment.id with lh at 00402158 after the call at 00402150. */
        skillId = source->equipment.id;
        datGetWeaponRecord((s16)skillId);
        range = fclShopFindLevelRange(&rule->ranges, persona);
        K_ASSERT(range != NULL, 0x1afa);
        source->equipment.attack = range->stat0;
        source->equipment.accuracy = range->stat1;
        stage = fclShopFindStageRow(persona);
        K_ASSERT(stage != NULL, 0x1b05);
        source->equipment.effect = stage->effect[gPersonaTable[persona->id].arcana - 1];
        if (episode) {
            slotRow = fclShopFindPersonaRow(persona);
            K_ASSERT(slotRow != NULL, 0x1b51);
            K_ASSERT(&source->equipment.id != NULL, 0x1b52);
            source->equipment.attack = slotRow->stat0;
            source->equipment.accuracy = slotRow->stat1;
            source->equipment.effect = slotRow->effect;
        }
    }
    today = (s16)datGetDaysSinceApr5();
    if ((source->tradeFlags & FCL_TRADE_TWO_DAY_DELIVERY) != 0) {
        date = today + 2;
    } else {
        date = today + 1;
    }
    source->month = clndGetMonthFromDaysSinceApr5(date);
    source->day = clndGetDayOfMonthFromDaysSinceApr5(date);
    source->tradeFlags |= FCL_TRADE_DELIVERY_PRESENT;
    if (fclShopSkillFlagUnset(fclShopGetSkillUnlockFlag(source->equipment.id))) {
        source->price = fclShopTradePrice((s16)source->equipment.id); /* lh at 00402320 */
    } else {
        source->price = persona->level / 5 + 1;
    }
    return 1;
}
#pragma opt_propagation reset
#pragma opt_loop_invariants reset
#pragma pop

// FUN_00402400
void fclShopMakeItemFromSource(FclShopItemSource *source, FclShopItem *item)
{
    u32 attrs;

    item->id = source->equipment.id;
    item->count = 1;
    item->effect = source->equipment.effect;
    item->kind = source->equipment.rank;
    attrs = fclShopPackItemAttrs(source->equipment.type);
    item->attrs = attrs;
    item->price = 1;
    item->stat[0] = source->equipment.attack;
    item->stat[1] = source->equipment.accuracy;
}

// Provisional name: what the delivery record is (datGetShopDelivery) and whether 1 means due or only "within the next 365 days": the result is 0 none, 1 start date within 365 days, -1 otherwise | runev1 run, still open: 1 (due) / -1 (expired) not seen
// FUN_00402480
u32 fclShopGetPendingDeliveryState(FclShopCalendar *calendar)
{
    FclShopCalendar local;

    if (calendar == NULL) {
        calendar = &local;
    }
    datGetShopDelivery(calendar);
    if ((calendar->flags & 1) == 0) {
        return 0;
    }
    if (clndIsDateInRangeFromStart(calendar->month, calendar->day, 0x16d) != 0) {
        return 1;
    }
    return 0xffffffff;
}

// W416 measured negative: retail offset 64 has a 0x10 extension, while ours already has the same pair nearby at 52/56; layout, not width.
/* Does this equipment slot satisfy an item requirement of a request?
 * Compares the hero's equipment slot with a packed item spec (id, rank bits 24-27, effect bits 16-23) under the match
 * flags (1 at least, 2 any rank, 4 any effect, 8 allow the equipped one) and rejects the equipped slot. */
// Provisional name: the role is read from the code and its callers only (no route ran it)
// FUN_00402510
u32 fclShopEquipSlotMatches(s32 packedItem, s32 equipType, u32 flags, s32 slot)
{
    if (equipType == -1) {
        equipType = datGetItemCategory((s16)(u16)packedItem);
    }
    if ((u16)packedItem == (u16)datGetEquipmentId(PC_HERO, slot)) {
        if ((flags & FCL_EQUIP_MATCH_INCLUDE_EQUIPPED) == 0 && slot == (s16)datGetEquipmentIdx(PC_HERO, (s16)equipType)) {
            return 0;
        }
        if ((flags & FCL_EQUIP_MATCH_IGNORE_EXACT_RANK) == 0) {
            s32 rank = (packedItem >> 24) & 0xf;
            if (rank != (u8)datGetEquipmentRank(PC_HERO, slot)) {
                return 0;
            }
        }
        if ((flags & FCL_EQUIP_MATCH_IGNORE_EFFECT) == 0) {
            s32 effect = (packedItem >> 16) & 0xff;
            if (effect != (u8)datGetEquipmentEffect(PC_HERO, slot)) {
                return 0;
            }
        }
        if ((flags & FCL_EQUIP_MATCH_RANK_INDEX_CEILING) != 0) {
            s32 equippedRank = datGetEquipmentRank(PC_HERO, slot);
            s32 rank = (packedItem >> 24) & 0xf;
            if (rank < equippedRank) {
                return 0;
            }
        }
        return 1;
    }
    return 0;
}

/* Skip item-category IDs. Return 0 if the equipment copies exceed free hero slots. Before generating each copy,
 * mode flag 1 consumes an extra roll if flag 2 is set or item bits 24-27 are nonzero. Add each copy with effect
 * bits 16-23 unless flag 4 keeps the generated effect. Return 1. */
// FUN_004026B0
u32 fclShopGiveEquipmentReward(int item,int quantity,u32 mode)
{
  int available;
  int count;
  u32 category;
  u32 iterationCategory;
  u32 forceCategory;
  u32 preserveEffect;
  u8 effect;
  u32 randomize;
  DatEquipment scratch;

  if (datGetItemCategory((s16)(item & 0xffff)) != FCL_SHOP_CAT_ITEM) {
    available = datCountEquipments(PC_HERO);
    if (300 - available < quantity) {
      return 0;
    }

    count = 0;
    forceCategory = mode & FCL_EQUIP_REWARD_BYPASS_ZERO_RNG_GATE;
    category = (item >> 24) & 0xf;
    randomize = mode & FCL_EQUIP_REWARD_EXTRA_RNG_DRAW;
    preserveEffect = mode & FCL_EQUIP_REWARD_KEEP_ROLLED_EFFECT;
    effect = (u8)(item >> 16);

    for (; count < quantity; count = count + 1) {
      if (forceCategory != 0) {
        iterationCategory = 2;
      } else {
        iterationCategory = category;
      }
      if ((iterationCategory != 0) && (randomize != 0)) {
        RpRandom();
      }
      datCreateEquipmentRolled((short)item,&scratch);
      if (preserveEffect == 0) {
        scratch.effect = effect;
      }
      datAddHeroEquipment(&scratch);
    }
  }
  return 1;
}

static inline void fclShopFormatSlotName(char *text, s32 kind, const FclShopSlotValue *value)
{
    switch (kind) {
    case 0: {
        s16 category = value->item.category;
        sprintf(text, sFclSlotNameFormat, datGetItemName(value->item.id, category));
        break;
    }
    case 1:
        sprintf(text, sFclSlotNameFormat, gDatCharNames[(s16)value->item.id].text);
        break;
    case FCL_FORMAT_SLOT_PERSONA:
        sprintf(text, sFclSlotNameFormat, gDatPersonaNames[(s16)value->item.id].text);
        break;
    case FCL_FORMAT_SLOT_NUMBER:
        sprintf(text, sFclStockCountFormat, value->word);
        break;
    case FCL_FORMAT_SLOT_EMPTY:
        sprintf(text, sFclSlotEmptyFormat);
        break;
    }
}

/* measured: 00402800 nd 25 -> 0; load the category before the item ID. */
#pragma push
#pragma opt_propagation off
/* Format the text lines of a request for the list and detail displays.
 * Builds the request's requirement and reward lines (sprintf x16: item names via datGetItemName, counts, dates, star
 * glyphs through itfMesMngSetVariableText / itfMesMngSetVariable message string helpers) into the draw message buffers. */
// FUN_00402800
void fclShopSetRequestMessageVariables(s16 slot)
{
    s32 window = nmMesWindowGetHandle(8);
    FclShopRequirement *requirement = fclShopGetRequestRequirement(slot);
    FclShopReward *reward = fclShopGetRequestReward(slot);
    char text[32];

    fclShopFormatSlotName(text, requirement->kind, &requirement->value);
    itfMesMngSetVariableText(window, 0, text);
    if (requirement->kind == 0) {
        s32 category;
        itfMesMngSetVariable(window, FCL_REQUEST_SLOT_REQUIREMENT_ITEM, (s16)requirement->value.item.id, ITF_MES_VAR_RAW_VALUE);
        if ((requirement->bits & FCL_EQUIP_MATCH_IGNORE_EXACT_RANK) != 0) {
            category = 2;
        } else {
            category = requirement->value.item.category;
        }
        itfMesMngSetVariable(window, FCL_REQUEST_SLOT_REQUIREMENT_CATEGORY, category, ITF_MES_VAR_RAW_VALUE);
    }
    sprintf(text, sFclStockCountFormat, requirement->count);
    itfMesMngSetVariableText(window, 1, text);
    fclShopFormatSlotName(text, reward->kind, &reward->value);
    itfMesMngSetVariableText(window, 5, text);
    if (reward->kind == 0) {
        itfMesMngSetVariable(window, FCL_REQUEST_SLOT_REWARD_ITEM_ID, (s16)reward->value.item.id, ITF_MES_VAR_RAW_VALUE);
        itfMesMngSetVariable(window, FCL_REQUEST_SLOT_REWARD_NAME_COLUMN, reward->value.item.category, ITF_MES_VAR_RAW_VALUE);
    }
    sprintf(text, sFclStockCountFormat, reward->count);
    itfMesMngSetVariableText(window, 6, text);
    sprintf(text, sFclStockCountFormat, fclShopGetRequestFeeBase(slot));
    itfMesMngSetVariableText(window, 9, text);
    sprintf(text, sFclStockCountFormat, (s16)fclShopGetRequestEndMonth(slot));
    itfMesMngSetVariableText(window, 10, text);
    sprintf(text, sFclStockCountFormat, (s16)fclShopGetRequestEndDay(slot));
    itfMesMngSetVariableText(window, 11, text);
    sprintf(text, sFclStockCountFormat, fclShopGetRequestSortKey(slot));
    itfMesMngSetVariableText(window, 12, text);
}
#pragma pop
#pragma opt_propagation reset

/* measured: 00402C80 nd 25 -> 0; stage the signed name category before its ID. */
#pragma push
#pragma opt_propagation off
/* Set the message window arguments (item names, counts, dates) of a request text.
 * The same formatting but into the message window arguments (nmMesWindowSetCurrentString x8 / nmMesWindowSetCurrentValue x4). */
// FUN_00402C80
void fclShopSetRequestCurrentMessageVariables(s16 slot)
{
    FclShopRequirement *requirement = fclShopGetRequestRequirement(slot);
    FclShopReward *reward = fclShopGetRequestReward(slot);
    char text[32];

    fclShopFormatSlotName(text, requirement->kind, &requirement->value);
    nmMesWindowSetCurrentString(0, text);
    if (requirement->kind == 0) {
        s32 category;
        nmMesWindowSetCurrentValue(2, (s16)requirement->value.item.id, ITF_MES_VAR_RAW_VALUE);
        if ((requirement->bits & FCL_EQUIP_MATCH_IGNORE_EXACT_RANK) != 0) {
            category = 2;
        } else {
            category = requirement->value.item.category;
        }
        nmMesWindowSetCurrentValue(3, category, ITF_MES_VAR_RAW_VALUE);
    }
    sprintf(text, sFclStockCountFormat, requirement->count);
    nmMesWindowSetCurrentString(1, text);
    fclShopFormatSlotName(text, reward->kind, &reward->value);
    nmMesWindowSetCurrentString(5, text);
    if (reward->kind == 0) {
        nmMesWindowSetCurrentValue(7, (s16)reward->value.item.id, ITF_MES_VAR_RAW_VALUE);
        nmMesWindowSetCurrentValue(8, reward->value.item.category, ITF_MES_VAR_RAW_VALUE);
    }
    sprintf(text, sFclStockCountFormat, reward->count);
    nmMesWindowSetCurrentString(6, text);
    sprintf(text, sFclStockCountFormat, fclShopGetRequestFeeBase(slot));
    nmMesWindowSetCurrentString(9, text);
    sprintf(text, sFclStockCountFormat, (s16)fclShopGetRequestEndMonth(slot));
    nmMesWindowSetCurrentString(10, text);
    sprintf(text, sFclStockCountFormat, (s16)fclShopGetRequestEndDay(slot));
    nmMesWindowSetCurrentString(11, text);
    sprintf(text, sFclStockCountFormat, fclShopGetRequestSortKey(slot));
    nmMesWindowSetCurrentString(12, text);
}
#pragma pop
#pragma opt_propagation reset

// FUN_004030B0
s16 fclShopPrepareRequestRewardMessage(u16 slot)
{
    s16 slotId = (s16)slot;

    fclShopSetRequestCurrentMessageVariables(slotId);
    return fclShopGetRequestRewardMessageId(slotId);
}

// FUN_004030F0
s16 fclShopPrepareRequestFeedbackMessage(u16 slot)
{
    s16 slotId = (s16)slot;

    fclShopSetRequestCurrentMessageVariables(slotId);
    return fclShopGetRequestFeedbackMessageId(slotId);
}

/* measured: fclShopDrawRequestRow only expands this wrapper (and the slot query it calls, below) with the pragma on: 0 edits, a plain call is 18+. */
#pragma push
#pragma auto_inline on
// Provisional name: title vs description are two message slots read from layout; the picture of the Accept list agrees
// FUN_00403130
void fclShopDrawRequestTitle(s32 x, s32 y, s32 depth, s32 color, s32 style, s32 effect, s32 slot)
{
    datSetFlag(FLG_MES_RW_ALLOC, 1);
    fclShopSetRequestMessageVariables(slot);
    datSetFlag(FLG_MES_RW_ALLOC, 0);
    nmHelpMessageDraw(x, y, depth, color, style, effect, NM_HELP_REQUEST, fclShopGetRequestTitleMessageId(slot));
}
#pragma pop

// Provisional name: title vs description are two message slots read from layout; the picture of the Accept list agrees
// FUN_00403220
void fclShopDrawRequestDescription(s32 x, s32 y, s32 depth, s32 color, s32 style, s32 effect, s32 slot)
{
    fclShopSetRequestMessageVariables(slot);
    nmHelpMessageDraw(x, y, depth, color, style, effect, NM_HELP_REQUEST, fclShopGetRequestDescriptionMessageId(slot));
}

// FUN_004032F0
s32 fclShopAcceptRequest(u32 requestId)
{
    fclShopSetRequestActiveFlag(requestId, 1);
    return datAddRequest(requestId);
}

// FUN_00403340
void fclShopCancelRequest(s32 requestId)
{
    datRemoveRequest(requestId);
    fclShopSetRequestActiveFlag((s16)requestId, 0);
}

// FUN_00403380
s32 fclShopGetRequestState(s16 requestId)
{
    if (datGetFlag((s16)requestId + 0x1170) != 0) {
        return 3;
    }
    if (fclShopCheckAvailability(fclShopGetRequestAvailability(requestId), 0) != 0) {
        return datFindRequestSlot(requestId) != 0;
    }
    return 2;
}

/* Bucket of the time left in a request's date window (3 no end date, 2 today is the last day, 1 still before the end,
 * 0 past it).
 * From the availability's end kind: 0 returns 3; 1 or 2 compare today's day count (datGetDaysSinceApr5) with the end
 * date or with the start plus the span (clndGetDaysSinceStartFromDate). */
// Provisional name: whether 2 means 'on the last day' (the end date of request 94 was not read)
// FUN_00403410
s32 fclShopGetRequestDeadlineState(s16 slot)
{
  FclShopAvailability *avail;
  s32 result;
  short days;
  int today;
  int target;
  int start;

  avail = fclShopGetRequestAvailability(slot);
  switch (avail->end.kind) {
  case 0:
    return 3;
  case 1:
    days = datGetDaysSinceApr5();
    today = days;
    target = clndGetDaysSinceStartFromDate(avail->end.month, avail->end.day);
    break;
  case FCL_DATE_DAYS_FROM_START:
    days = datGetDaysSinceApr5();
    today = days;
    start = clndGetDaysSinceStartFromDate(avail->start.month, avail->start.day);
    target = avail->span.days + start;
    break;
  }
  if (today == target) {
    result = 2;
  }
  else {
    result = today < target;
  }
  return result;
}

// State of a persona slot as the two reservation loops below compute it; retail inlines it into both.
static inline s32 FclShopSlotState(s16 slot)
{
    if (datGetFlag(slot + 0x1170) != 0) {
        return 3;
    }
    if (fclShopCheckAvailability(fclShopGetRequestAvailability(slot), 0) != 0) {
        if (datFindRequestSlot(slot) != 0) {
            return 1;
        }
    } else {
        return 2;
    }
    return 0;
}

// FUN_00403520
u32 fclShopHasExpiredRequest(void)
{
    s32 i;
    FclShopRequestRecord *ref;

    for (i = 0; i < 3; i++) {
        ref = (FclShopRequestRecord *)datGetRequestSlotValue(i);
        if (ref != 0) {
            if (FclShopSlotState(ref->requestId) == 2) {
                return 1;
            }
        }
    }
    return 0;
}

/* Scan the three accepted-request slots for state 2, removing each unavailable request and clearing its optional
 * active flag. Restart after each removal because the slots are sorted again. Return the number removed. */
// FUN_00403610
s32 fclShopRemoveExpiredRequests(void)
{
    s32 i;
    s32 count;
    FclShopRequestRecord *ref;
    s64 slot;

    i = 0;
    count = 0;
    while (i < 3) {
        ref = (FclShopRequestRecord *)datGetRequestSlotValue(i);
        if (ref != 0) {
            if (FclShopSlotState(ref->requestId) == 2) {
                slot = ref->requestId;
                datRemoveRequest(slot);
                fclShopSetRequestActiveFlag(slot, 0);
                count++;
                i = 0;
                continue;
            }
        }
        i++;
    }
    return count;
}

static inline s16 fclShopSlotSortKey(s16 slot)
{
    return gFclShopSlots[slot].reward.stat[5];
}

// FUN_00403740
s16 fclShopGetRequestSortKey(s16 requestId)
{
    return fclShopSlotSortKey(requestId);
}

/* measured: fclShopDrawRequestRow expands the query inside fclShopDrawRequestTitle's body (0 edits; left as a call, 17); read into a local first the expansion is a statement placed before the call's arguments, as retail has it (nd 48 -> 0, the standalone bytes unchanged). */
#pragma push
#pragma auto_inline on
// FUN_00403760
s16 fclShopGetRequestTitleMessageId(s16 slot)
{
    s16 value;

    value = gFclShopSlots[slot].reward.stat[0];
    return value;
}
#pragma pop

/* measured: fclShopDrawRequestDetail nd -> 0; the slot query is inlined at this later call site. */
#pragma push
#pragma auto_inline on
// FUN_00403780
s16 fclShopGetRequestDescriptionMessageId(s16 slot)
{
    return gFclShopSlots[slot].reward.stat[1];
}
#pragma pop
#pragma auto_inline reset

// FUN_004037A0
s16 fclShopGetRequestRewardMessageId(s16 slot)
{
    return gFclShopSlots[slot].reward.stat[3];
}

// FUN_004037C0
s16 fclShopGetRequestFeedbackMessageId(s16 slot)
{
    return gFclShopSlots[slot].reward.stat[2];
}

/* measured: fclShopRefreshRequestRow nd 11 -> 0; the slot query is inlined at this later call site. */
#pragma push
#pragma auto_inline on
// FUN_004037E0
FclShopAvailability *fclShopGetRequestAvailability(s16 requestId)
{
    return &gFclShopSlots[requestId].availability;
}
#pragma pop
#pragma auto_inline reset

// FUN_00403800
s32 fclShopGetRequestEndMonth(s16 requestId)
{
    FclShopAvailability *availability = &gFclShopSlots[requestId].availability;

    return availability->end.month;
}

// FUN_00403830
s32 fclShopGetRequestEndDay(s16 requestId)
{
    FclShopAvailability *availability = &gFclShopSlots[requestId].availability;

    return availability->end.day;
}

// FUN_00403860
FclShopRequirement *fclShopGetRequestRequirement(s16 requestId)
{
    return &gFclShopSlots[requestId].req;
}

// FUN_00403880
FclShopReward *fclShopGetRequestReward(s16 requestId)
{
    return &gFclShopSlots[requestId].reward;
}

// FUN_004038A0
u32 fclShopGetRequestRewardMoney(s16 requestId)
{
    FclShopSlot *entry = &gFclShopSlots[requestId];
    FclShopReward *reward = &entry->reward;

    if (entry->reward.kind == FCL_REWARD_MONEY) {
        return reward->value.word;
    }
    return 0;
}

// FUN_004038E0
u32 fclShopGetRequestFeeBase(s16 slot)
{
    return gFclShopSlots[slot].reward.feeBase;
}

/* measured: fclShopDrawRequestDetail nd -> 0; the star count is inlined at this later call site. */
#pragma push
#pragma auto_inline on
// FUN_00403900
s32 fclShopGetRequestStars(s16 slot)
{
    return gFclShopSlots[slot].reward.stat[6];
}
#pragma pop
#pragma auto_inline reset

// FUN_00403920
u32 fclShopRequestWantsEnemyDefeat(s16 requestId, s16 charId)
{
    FclShopSlot *entry = &gFclShopSlots[requestId];
    FclShopRequirement *req = &entry->req;

    if (entry->req.kind == 1 && (s16)req->value.item.id == charId) {
        return 1;
    }
    return 0;
}

/* The level and skill test of a slot's persona requirement (retail repeats it three times). */
static inline s32 fclShopPersonaMeetsRequirement(DatPersonaWork *persona, FclShopRequirement *req)
{
    u16 bits = req->bits;

    if ((bits & 8) != 0 && persona->level < req->value.persona.limit) {
        return 0;
    }
    if ((bits & 0x10) != 0 && datPersonaFindSkillIdx(persona, (u16)req->value.persona.limit) == -1) {
        return 0;
    }
    return 1;
}

/* The owned-item test of an item requirement: the stock count for consumables (type 4), else a scan of the equipment slots.
 * measured: fclShopRequestRequirementMet 19 -> 0 edits with the masked id held as u32 and narrowed at each call (retail keeps the masked id in
 * $s3 and sign-extends it afresh, dsll32/dsra32, for each of the two calls). */
static inline s32 fclShopOwnsEnoughItems(s32 packed, u32 flags, s16 count)
{
    u32 id = (u16)packed;
    s32 i;
    s32 found;
    s32 type;

    switch (type = datGetItemCategory((s16)id)) {
    case 4:
        if ((datGetItemCount(PC_HERO, (s16)id) & 0xffff) >= count) {
            return 1;
        }
        break;
    default:
        found = 0;
        for (i = 0; i < 300; i++) {
            if (fclShopEquipSlotMatches(packed, type, flags | 8, i) != 0) {
                found++;
                if (found >= count) {
                    return 1;
                }
            }
        }
        break;
    }
    return 0;
}

static inline s32 fclShopAnyHeroMeets(FclShopRequirement *req)
{
    s32 i;

    for (i = 0; i < (s32)(datPersonaGetHeroStockCapacity() & 0xffff); i++) {
        DatPersonaWork *persona = datPersonaGetHeroPersona((s16)i);

        if (persona != NULL && fclShopPersonaMeetsRequirement(persona, req) != 0) {
            return 1;
        }
    }
    return 0;
}

/* measured: fclShopRequestRequirementMet edits 59 -> 42 with opt_loop_invariants on (the `flags | 8` and the narrowed count leave the scan loop as in retail). */
#pragma push
#pragma opt_loop_invariants on
/* Can the player hand in this Elizabeth request now (its requirement is met)?
 * By requirement kind: 0 items owned in enough quantity (fclShopOwnsEnoughItems), 1 defeat count of the
 * accepted-request record >= count (the counter is raised by datRequestCountEnemyDefeat when the enemy dies), 2 compendium / stock
 * persona meeting the level and skill test, 3 enough money, 4 story flag set. */
// FUN_00403970
u32 fclShopRequestRequirementMet(s16 requestId)
{
    FclShopSlot *entry = &gFclShopSlots[requestId];
    FclShopRequirement *req = &entry->req;
    DatPersonaWork *persona;
    s32 enough;

    switch (entry->req.kind) {
    case 0: {
        u32 flags = 0;
        s32 packed;
        s16 count;

        if ((req->bits & FCL_EQUIP_MATCH_RANK_INDEX_CEILING) != 0) {
            flags |= FCL_EQUIP_MATCH_RANK_INDEX_CEILING;
        }
        if ((req->bits & FCL_EQUIP_MATCH_IGNORE_EXACT_RANK) != 0) {
            flags |= FCL_EQUIP_MATCH_IGNORE_EXACT_RANK;
        }
        if ((req->bits & FCL_EQUIP_MATCH_IGNORE_EFFECT) != 0) {
            flags |= FCL_EQUIP_MATCH_IGNORE_EFFECT;
        }
        packed = (req->value.item.category & 0xf) << 24 | (req->value.item.effect & 0xff) << 16 |
                 (u16)(s16)req->value.item.id;
        count = req->count;
        enough = fclShopOwnsEnoughItems(packed, flags, count);
        if (enough == 0) {
            return 0;
        }
        break;
    }
    case 1: {
        FclShopRequestRecord *ref = datFindRequestSlot(requestId);

        if (ref == NULL) {
            return 0;
        }
        if (ref->progress < req->count) {
            return 0;
        }
        break;
    }
    case FCL_REQUIREMENT_PERSONA:
        if ((req->flags & 2) != 0) {
            if (req->value.persona.id == 0) {
                K_Assert("fclShopMisc.c", 0x1db3);
            }
            persona = datGetPersonaByCompendium(req->value.persona.id);
            if (persona == NULL) {
                return 0;
            }
            if (fclShopPersonaMeetsRequirement(persona, req) == 0) {
                return 0;
            }
        } else if (req->value.persona.id == 0) {
            enough = fclShopAnyHeroMeets(req);
            if (enough == 0) {
                return 0;
            }
        } else {
            persona = datPersonaGetHeroPersonaById((u16)req->value.persona.id);
            if (persona == NULL) {
                return 0;
            }
            if (fclShopPersonaMeetsRequirement(persona, req) == 0) {
                return 0;
            }
        }
        break;
    case FCL_REQUIREMENT_MONEY:
        if (datGetMoney() < req->value.word) {
            return 0;
        }
        break;
    case FCL_REQUIREMENT_EVENT_FLAG:
        if (datGetFlag(req->value.word) == 0) {
            return 0;
        }
        break;
    }
    return 1;
}
#pragma opt_loop_invariants reset
#pragma pop


/* Retail 00403E8C-00403EC4 inlines the early-return ID scan and tests its result. */
static inline s32 fclShopContainsRequest(const s16* ids, s32 count, s32 id)
{
    s32 i;

    for (i = 0; i < count; i++) {
        if (id == ids[i]) {
            return 1;
        }
    }
    return 0;
}

// Provisional name: the requirement kinds other than items (kind table) are unconfirmed
// FUN_00403E40
u32 fclShopHasReportableRequest(s16* ids, s32 count)
{
    s32 slot;

    for (slot = 0; slot < 3; slot++) {
        const s16* requestId = datGetRequestSlotValue(slot);
        if (requestId != NULL) {
            if (fclShopContainsRequest(ids, count, *requestId) == 0 && fclShopRequestRequirementMet(*requestId) != 0) {
                return 1;
            }
        }
    }
    return 0;
}

/* measured: 00403F20 nd 9 -> 0; pass the claim quantity, owner ID and item ID in retail setup order. */
#pragma push
#pragma opt_propagation off
/* Check (claim 0) or give (claim 1) the reward of a request. */
// FUN_00403F20
u32 fclShopRequestGiveReward(s16 requestId, s32 claim)
{
    FclShopSlot *entry = &gFclShopSlots[requestId];
    FclShopReward *reward = &entry->reward;

    switch (reward->kind) {
    case 0:
        switch (datGetItemCategory((s16)reward->value.item.id)) {
        case FCL_SHOP_CAT_ITEM:
            if (claim != 0) {
                if (datIsKeyItemId(reward->value.item.id) != 0) {
                    datAddKeyItem(reward->value.item.id);
                } else {
                    u8 quantity = reward->count;
                    s32 pc = 1;
                    s16 itemId = reward->value.item.id;
                    datAddItemCount(pc, itemId, quantity);
                }
            }
            break;
        default:
            if (claim == 0) {
                if (300 - datCountEquipments(PC_HERO) < reward->count) {
                    return 1;
                }
            } else {
                u32 flags = 0;
                u16 rewardBits = reward->bits;
                if ((rewardBits & FCL_EQUIP_REWARD_EXTRA_RNG_DRAW) != 0) {
                    flags |= FCL_EQUIP_REWARD_EXTRA_RNG_DRAW;
                }
                if ((rewardBits & FCL_EQUIP_REWARD_BYPASS_ZERO_RNG_GATE) != 0) {
                    flags |= FCL_EQUIP_REWARD_BYPASS_ZERO_RNG_GATE;
                }
                if ((rewardBits & FCL_EQUIP_REWARD_KEEP_ROLLED_EFFECT) != 0) {
                    flags |= FCL_EQUIP_REWARD_KEEP_ROLLED_EFFECT;
                }
                if (fclShopGiveEquipmentReward((reward->value.item.category & 0xf) << 24 |
                                 (reward->value.item.effect & 0xff) << 16 |
                                 (u16)(s16)reward->value.item.id, reward->count, flags) == 0) {
                    return 1;
                }
            }
            break;
        }
        break;
    case FCL_REWARD_PERSONA:
        if (datPersonaTryAddHeroPersona(reward->value.item.id) == NULL) {
            return 3;
        }
        break;
    case FCL_REWARD_MONEY:
        if (claim == 0) {
            if (datCheckMoneyAfterAdd((s32)reward->value.word) > 0) {
                return 2;
            }
        } else {
            datAddMoney((s32)reward->value.word);
        }
        break;
    }
    return 0;
}
#pragma pop
#pragma opt_propagation reset

/* Test or take the items / Persona a request asks for.
 * When the request takes its requirement (flag 1): consume == 0 only tests it, else removes the items (datAddItemCount
 * / datSetEquipmentId), or the persona (datPersonaRemoveHeroPersonaById by id, datPersonaGetEquippedHeroPersonaId) and pays money (datAddMoney). */
// FUN_00404120
u32 fclShopRequestConsumeRequirement(s16 requestId, s32 consume)
{
    s32 index;
    s32 equippedType;
    s32 consumed;
    s32 type;
    u32 required;
    FclShopSlot *entry = &gFclShopSlots[requestId];
    FclShopRequirement *requirement = &entry->req;

    u32 matchFlags;
    s32 packedItem;

    required = requirement->flags & 1;
    if (required == 0) {
        return 1;
    }
    switch (requirement->kind) {
    case 0: {
        switch (type = datGetItemCategory((s16)requirement->value.item.id)) {
        case 4: {
            s16 itemId = (s16)requirement->value.item.id;
            if (consume == 0) {
                return 1;
            }
            {
                s16 signedId = itemId;
                s16 quantity = -requirement->count;
                datAddItemCount(PC_HERO, signedId, quantity);
            }
            break;
        }
        default: {
            u32 flags = 0;
            u32 bits;

            consumed = 0;
            bits = requirement->bits;

            if ((bits & FCL_EQUIP_MATCH_RANK_INDEX_CEILING) != 0) {
                flags |= FCL_EQUIP_MATCH_RANK_INDEX_CEILING;
            }
            if ((bits & FCL_EQUIP_MATCH_IGNORE_EXACT_RANK) != 0) {
                flags |= FCL_EQUIP_MATCH_IGNORE_EXACT_RANK;
            }
            if ((bits & FCL_EQUIP_MATCH_IGNORE_EFFECT) != 0) {
                flags |= FCL_EQUIP_MATCH_IGNORE_EFFECT;
            }
            packedItem = (requirement->value.item.category & 0xf) << 24 |
                         (requirement->value.item.effect & 0xff) << 16 |
                         (u16)(s16)requirement->value.item.id;
            index = 0;
            matchFlags = flags | FCL_EQUIP_MATCH_INCLUDE_EQUIPPED;
            for (; index < 300; index++) {
                if (fclShopEquipSlotMatches(packedItem, type, matchFlags, index) != 0) {
                    for (equippedType = 0; equippedType < 4; equippedType++) {
                        if (index == (s16)datGetEquipmentIdx(PC_HERO, (s16)equippedType)) {
                            return 0;
                        }
                    }
                    if (consume == 0) {
                        return 1;
                    }
                    datSetEquipmentId(PC_HERO, index, 0);
                    if (++consumed >= requirement->count) {
                        return 1;
                    }
                }
            }
            K_Assert("fclShopMisc.c", 0x1e65);
            break;
        }
        }
        break;
    }
    case 1:
        return 1;
    case FCL_REQUIREMENT_PERSONA: {
        s16 personaId = requirement->value.item.id;
        if (personaId == (u16)datPersonaGetEquippedHeroPersonaId()) {
            K_Assert("fclShopMisc.c", 0x1e6d);
        }
        if (consume == 0) {
            return 1;
        }
        datPersonaRemoveHeroPersonaById(requirement->value.item.id);
        break;
    }
    case FCL_REQUIREMENT_MONEY:
        if (datGetMoney() < requirement->value.word) {
            K_Assert("fclShopMisc.c", 0x1e72);
        }
        if (consume == 0) {
            return 1;
        }
        datAddMoney(-(s32)requirement->value.word);
        break;
    }
    return 1;
}
#pragma opt_common_subs reset

// FUN_00404470
void fclShopSetRequestActiveFlag(s16 slot, u32 enabled)
{
    FclShopRequirement *req = &gFclShopSlots[slot].req;

    if (req->acceptedFlagId != (u16)-1) {
        datSetFlag(req->acceptedFlagId, enabled);
    }
}


// Confirmed b210 floor: only +0xd0 differs in commutative addu operand order
// (`addu $v0,$v1,$v0` versus `$v0,$v0,$v1`); all table loads and remaining words match.
// Residual: retail keeps the byte offset slot*0x40 in a register and adds the table base at every use; typed slot indexing loads the base first.
// FUN_004044C0 NONMATCHING
void fclShopCompleteRequest(s32 requestId)
{
    // Residual: 7 edits (the wide slot parameter gives retail's narrowing for the first call); retail also forms slot * 0x40 right after that narrowing and keeps the offset in a saved register, ours keeps the raw slot and scales at the use.
    // Behaviour: retail indexes the table with (s16)slot, ours with slot; identical for every real slot (0..99, the table holds 100 rows). `(s16)slot` at the index is 9 edits.
    // Floors round: an s16 slot parameter (retail's own prologue narrowing, prototype changed in fclFacility.c) is 9 edits, with a `row = &gFclShopSlots[slot]` local 9; every opt_* knob singly or in pairs is 7 or worse.
    FclShopRequestRecord *record;
    FclShopRequirement *req;
    s16 stat;
    u32 mode;

    record = datFindRequestSlot(requestId);
    if (record == 0) {
        K_ASSERT(0, 0x1e90);
    }
    fclShopRequestConsumeRequirement(record->requestId, 1);
    datSetFlag(record->requestId + 0x1170, 1);
    req = &gFclShopSlots[requestId].req;
    if (req->acceptedFlagId != (u16)-1) {
        datSetFlag(req->acceptedFlagId, 0);
    }
    req = &gFclShopSlots[record->requestId].req;
    if (req->flagIdB != (u16)-1) {
        datSetFlag(req->flagIdB, 1);
    }
    datRemoveRequest(record->requestId);
    stat = gFclShopSlots[record->requestId].reward.stat[4];
    mode = fclShopGetMode();
    fclShopAddSocialLinkPoints(mode, stat);
}

/* The flag scan exits before checking the date range when a required flag is absent. */
static inline s32 FclShopSlotIsAvailable(FclShopSlot* row)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        u16* flag = &row->requiredFlags[i];
        if (*flag != 0xffff && datGetFlag(*flag) == 0) {
            return 0;
        }
    }
    if (fclShopCheckAvailability(&row->availability, 2) != 0) {
        return 1;
    }
    return 0;
}
/* Fill the Accept list with the Elizabeth requests that are on offer.
 * For every entry of gFclShopSlots (gFclShopSlotCount rows, row 0x37 only while its unlock check passes) with
 * reward.stat[5] != 0 that is available today (required flags and availability mode 2) appends a row for its request
 * id and a panel stream, then refreshes it. */
// FUN_004045D0
void fclShopFillRequestRows(FclShopListOwner* owner)
{
    s32 count;
    FclShopSlot* row;
    s32 index;
    NmNode* link;

    row = gFclShopSlots;
    count = gFclShopSlotCount;

    for (index = 0; index < count; index++) {
        if (index != 0x37 || datGetNewGameCycle() != 0) {
            FclShopSlot* candidate = &gFclShopSlots[(s16)index];
            if (candidate->reward.stat[5] != 0) {
                if (FclShopSlotIsAvailable(row)) {
                    FclShopSlotMenuItem* item;
                    link = nmCmdListAddItem(owner, owner->list.count + 1, sizeof(FclShopSlotMenuItem), NULL);
                    item = ((FclShopListMeta*)link->obj)->data;
                    item->slot = index;
                    item->list = fclPanelStreamCreate(NULL);
                    fclShopRefreshRequestRow(owner, link);
                }
            }
        }
        row++;
    }
}

/* Measured: keep the copied preset size staged before the other call arguments (nd 181 -> 0). */
#pragma push
#pragma opt_propagation off
/* Starts the enter / leave panel motions of the request list rows for a mode and side.
 * For the request list `mode` (0..3) and `side` (0 / 1) starts the matching panel motions (FCL_SHOP_DISPATCH default-
 * key records) on every row's result stream and the list's own stream */
// Provisional name: the panel and motion kinds the function starts are unnamed ids
// FUN_00404750
void fclShopRequestListStartPanels(NmContext *task, u32 mode, u32 side)
{
  FclShopListOwner *list;
  FclShopSlotMenuWork *work;
  FclPanelStream *rowResult;
  FclShopListLink *rowLink;
  FclPanelStream *altResult;
  FclShopListLink *altLink;
  FclShopListLink *primaryLink;
  FclPanelStream *primaryResult;
  FclPanelStream *result;
  FclPanelMotion out0, out1, out2, out3, out4, out5, out6, out7;
  FclPanelMotion out8, out9, out10, out11, out12, out13, out14, out15;

  list = task;
  work = nmContextManager(list)->work;
  switch (mode) {
  case 0:
    if (side == 0) {
      for (primaryLink = list->list.head; primaryLink != NULL; primaryLink = primaryLink->next) {
        primaryResult = ((FclShopSlotMenuItem *)((FclShopListMeta *)primaryLink->obj)->data)->list;
        FCL_SHOP_DISPATCH(primaryResult, 0, 0, out0);
      }
    }
    else if (side == 1) {
      for (altLink = list->list.head; altLink != NULL; altLink = altLink->next) {
        altResult = ((FclShopSlotMenuItem *)((FclShopListMeta *)altLink->obj)->data)->list;
        FCL_SHOP_DISPATCH(altResult, 0, 1, out1);
      }
    }
    break;
  case 1:
    if (side == 0) {
      for (rowLink = list->list.head; rowLink != NULL; rowLink = rowLink->next) {
        rowResult = ((FclShopSlotMenuItem *)((FclShopListMeta *)rowLink->obj)->data)->list;
        FCL_SHOP_DISPATCH(rowResult, 0, 0, out2);
      }
    }
    else if (side == 1) {
      rowLink = list->list.cursor;
      if (rowLink != NULL) {
        result = ((FclShopSlotMenuItem *)((FclShopListMeta *)rowLink->obj)->data)->list;
        FCL_SHOP_DISPATCH(result, 1, 3, out3);
      }
    }
    break;
  case FCL_REQUEST_PANEL_LIST_HEADER:
    if (side == 0) {
      result = work->list;
      FCL_SHOP_DISPATCH(result, 2, 4, out4);
    }
    else if (side == 1) {
      result = work->list;
      FCL_SHOP_DISPATCH(result, 2, 5, out5);
    }
    break;
  case FCL_REQUEST_PANEL_DETAIL:
    if (side == 0) {
      result = work->list;
      FCL_SHOP_DISPATCH(result, 3, 6, out6);
    }
    else if (side == 1) {
      result = work->list;
      FCL_SHOP_DISPATCH(result, 3, 7, out7);
    }
    break;
  case FCL_REQUEST_PANEL_CALENDAR:
    if (side == 0) {
      result = work->list;
      FCL_SHOP_DISPATCH(result, 4, 8, out8);
    }
    else if (side == 1) {
      result = work->list;
      FCL_SHOP_DISPATCH(result, 4, 9, out9);
    }
    break;
  case FCL_REQUEST_PANEL_LIST_VARIANT:
    if (side == 0) {
      result = work->list;
      FCL_SHOP_DISPATCH(result, 5, 10, out10);
    }
    else if (side == 1) {
      result = work->list;
      FCL_SHOP_DISPATCH(result, 5, 11, out11);
    }
    break;
  case FCL_REQUEST_PANEL_BACKGROUND:
    if (side == 0) {
      result = work->list;
      FCL_SHOP_DISPATCH(result, 6, 12, out12);
    }
    else if (side == 1) {
      result = work->list;
      FCL_SHOP_DISPATCH(result, 6, 13, out13);
    }
    break;
  case FCL_REQUEST_PANEL_SCROLLBAR:
    if (side == 0) {
      result = work->list;
      FCL_SHOP_DISPATCH(result, 7, 14, out14);
    }
    else if (side == 1) {
      result = work->list;
      FCL_SHOP_DISPATCH(result, 7, 15, out15);
    }
    break;
  default:
    break;
  }
}
#pragma pop
// FUN_00405970
u32 fclShopRefreshRequestRow(NmContext *ctx, NmNode *link)
{
    FclShopSlotNode *node = ((FclShopListMeta *)link->obj)->data;
    s16 slot = node->requestId;
    s32 state;

    state = FclShopSlotState(slot);
    switch (state) {
    case FCL_REQUEST_DONE:
    case 1:
    case FCL_REQUEST_UNAVAILABLE:
    case 4:
        node->flags |= 0x10;
        node->state = state;
        break;
    default:
        if (datGetFlag(node->requestId + 0x10ff) == 0) {
            node->flags |= 0x100;
        }
        break;
    }
    return 0;
}

// Provisional name: the panel and motion kinds the function starts are unnamed ids
// FUN_00405A90
s32 fclShopRequestListNodeExit(u32 unused0, FclShopListLink *link)
{
    FclShopSlotMenuItem *data = ((FclShopListMeta *)link->obj)->data;

    fclPanelStreamDestroy(data->list);
}

/* Sort the request list, request opening and return the context. Show up to five rows at a time with ten-frame
 * fades. Mode 0 builds the Accept list, including disabled entries; other modes list accepted requests for
 * cancellation. shopMode is unused. */
// FUN_00405AC0
NmContext *fclShopCreateRequestList(s32 shopMode, s32 mode)
{
    FclShopListOwner* owner;
    FclShopSlotMenuWork* work;
    FclShopSlotMenuItem* item;
    FclShopListLink* link;
    FclShopRequestRecord* ref;
    NmContext *task;
    s32 count;
    s32 slot;
    s32 state;

    task = nmCmdListCreate(0, 0xc, 5, 0x1c);
    owner = task;
    work = nmContextManager(owner)->work;
    if (mode == 0) {
        fclShopFillRequestRows(owner);
    } else {
        count = datCountRequests();
        for (slot = 0; slot < count; slot++) {
            ref = (FclShopRequestRecord *)datGetRequestSlotValue(slot);
            link = (FclShopListLink*)nmCmdListAddItem(owner, owner->list.count + 1, 0xc, 0);
            item = ((FclShopListMeta *)link->obj)->data;
            item->slot = ref->requestId;
            item->list = fclPanelStreamCreate(0);
            item = ((FclShopListMeta *)link->obj)->data;
            state = fclShopGetRequestState(item->slot);
            switch (state) {
            case FCL_REQUEST_DONE:
            case 1:
            case FCL_REQUEST_UNAVAILABLE:
            case 4:
                item->state = state;
                break;
            }
        }
        work->flags |= FCL_SLOT_MENU_ACCEPTED_LIST;
    }
    fclShopSortRequestList(owner);
    work->list = fclPanelStreamCreate(0);
    nmCmdListRequestOpen(owner);
    nmCmdListSetExitCallback(task, fclShopRequestListNodeExit);
    nmCmdListSetDrawCallback(task, fclShopRequestListDrawPanel);
    nmCmdListSetItemCallback(task, fclShopRequestListDrawItem);
    nmCmdListSetPosition(task, 0, 0);
    nmContextManager(owner)->fadeInFrames = 10;
    nmContextManager(owner)->fadeOutFrames = 10;
    fclShopRequestListStartPanels(task, FCL_REQUEST_PANEL_BACKGROUND, 0);
    fclShopRequestListStartPanels(task, 1, 0);
    fclShopRequestListStartPanels(task, 0, 0);
    fclShopRequestListStartPanels(task, FCL_REQUEST_PANEL_LIST_HEADER, 0);
    fclShopRequestListStartPanels(task, FCL_REQUEST_PANEL_LIST_VARIANT, 0);
    fclShopRequestListStartPanels(task, FCL_REQUEST_PANEL_CALENDAR, 0);
    fclShopRequestListStartPanels(task, FCL_REQUEST_PANEL_DETAIL, 0);
    fclShopRequestListStartPanels(task, FCL_REQUEST_PANEL_SCROLLBAR, 0);
    return task;
}

// FUN_00405D60
void fclShopRequestListDestroy(FclShopListOwner *owner)
{
    FclShopSlotMenuWork *work = nmContextManager(owner)->work;

    fclPanelStreamDestroy(work->list);
    nmCmdListDestroy(owner);
}

// Provisional name: what the category sort keys order by is read from the code
// FUN_00405DB0
s32 fclShopCompareRequestRows(const void *leftEntry, const void *rightEntry)
{
    FclShopListLink *const *left = (FclShopListLink *const *)leftEntry;
    FclShopListLink *const *right = (FclShopListLink *const *)rightEntry;
    FclShopSlotMenuItem* leftItem = ((FclShopListMeta*)(*left)->obj)->data;
    FclShopSlotMenuItem* rightItem = ((FclShopListMeta*)(*right)->obj)->data;
    s16 leftRank = fclShopSlotSortKey(leftItem->slot);
    s16 rightRank = fclShopSlotSortKey(rightItem->slot);

    return rightRank - leftRank;
}

// FUN_00405E00
void fclShopSortRequestList(FclShopListOwner *owner)
{
    nmCmdListSortItems(owner, fclShopCompareRequestRows, 0);
}

/* Per-frame update of the request list (Elizabeth's quest list): streams, sounds, row motions, marks the highlighted
 * request as seen.
 * Steps the list's and every row's panel stream, the list update (closed finished result), cursor / page sounds,
 * restarts the row motions and marks the cursor request as seen (datSetFlag(id + 0x10ff, 1)) */
// FUN_00405E30
u32 fclShopRequestListUpdate(FclShopListOwner *owner)
{
    FclShopSlotMenuWork *work = nmContextManager(owner)->work;
    FclShopListLink *link;
    u32 finished;

    fclPanelStreamUpdate(work->list);
    for (link = owner->list.head; link != NULL; link = link->next) {
        fclPanelStreamUpdate(((FclShopSlotMenuItem *)((FclShopListMeta *)link->obj)->data)->list);
    }
    finished = nmCmdListUpdate(owner);
    finished = (finished == NMCMD_UPDATE_CLOSED_FINISHED);
    if (nmCmdListGetMovedDown(owner) != 0 || nmCmdListGetMovedUp(owner) != 0) {
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
    }
    if (nmCmdListWasPagedDown(owner) != 0 || nmCmdListWasPagedUp(owner) != 0) {
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_PAGE);
    }
    fclShopRequestListStartPanels(owner, 1, 1);
    if (owner->list.cursor != NULL) {
        FclShopListNode *node = ((FclShopListMeta *)owner->list.cursor->obj)->data;

        datSetFlag(node->item.id + 0x10ff, 1);
    }
    return finished;
}

/* Where a slot stands against its availability window: 3 always on sale, 2 ends today, 1 still to come, 0 passed.
   Retail leaves today/target unset for a window kind above 2 (the default arm jumps to the compare). */
static inline s32 fclShopWindowState(FclShopAvailability *avail)
{
    s16 days;
    s32 today;
    s32 target;

    switch (avail->end.kind) {
    case 0:
        return 3;
    case 1:
        days = datGetDaysSinceApr5();
        today = days;
        target = clndGetDaysSinceStartFromDate(avail->end.month, avail->end.day);
        break;
    case FCL_DATE_DAYS_FROM_START:
        days = datGetDaysSinceApr5();
        today = days;
        target = avail->span.days + clndGetDaysSinceStartFromDate(avail->start.month, avail->start.day);
        break;
    }
    if (today == target) {
        return 2;
    }
    if (today < target) {
        return 1;
    }
    return 0;
}

/* Draw one row of the request list.
 * Draws one request row: frame sprites, the request text (fclShopSetRequestMessageVariables), the date numbers (days since Apr 5,
 * clndGetDaysSinceStartFromDate) and a pulsing marker (sinf). */
// FUN_00405F70
void fclShopDrawRequestRow(s32 x, s32 y, s32 alpha, FclPanelNode *node, FclShopListOwner *owner, FclShopListLink *link, s32 selected)
{
    s32 *phase = node->value_storage;
    u32 iconColors[8] = { 0xb3defb00, 0xb3defb00, 0x6d6d6d00, 0x6d6d6d00, 0x004fa000, 0x004fa000, 0x2a2a2a00, 0x2a2a2a00 };
    u32 numberColors[8] = { 0xb3defb00, 0x2e375b00, 0x76767600, 0x76767600, 0x004fa000, 0x004fa000, 0x2a2a2a00, 0x2a2a2a00 };
    char text[8];
    FclShopSlotMenuItem *data;
    FclShopAvailability *avail;
    s32 dim;
    s32 textIndex;
    s32 iconIndex;
    s32 state;
    s32 month;

    (*phase)++;
    if (*phase >= 45) {
        *phase = 0;
    }
    dim = (s32)(0.4f * ((f32)alpha * (0.2f + 0.8f * sinf(3.1415927f * (f32)*phase / 45.0f))));
    data = ((FclShopListMeta *)link->obj)->data;
    textIndex = data->state;
    iconIndex = textIndex;
    if ((u32)(textIndex - 2) < 2) {
        alpha *= 0.8f;
    }
    if (selected != 0) {
        iconIndex += 4;
        textIndex += 4;
    }
    sprintf(text, "%02d", gFclShopSlots[data->slot].reward.stat[5]);
    fclDrawNumberColor(x + 0xf, y + 0x6e, 0.0f, alpha | numberColors[textIndex], 1, text, 0);
    fclShopDrawRequestTitle(x + 0x30, y + 0x66, 0, alpha | iconColors[iconIndex], 1, 6, data->slot);
    if ((data->flags & 0x100) != 0) {
        fclDrawPackSprite(x, y, 0.0f, dim, 0x4c, 0);
        fclDrawPackSprite(x, y, 0.0f, dim, 0x4d, 0);
    }
    avail = &gFclShopSlots[data->slot].availability;
    state = fclShopWindowState(avail);
    switch (state) {
    case 2:
        fclDrawPackSprite(x, y, 0.0f, alpha, iconIndex + 0x59, 0);
        break;
    case 3:
        fclDrawPackSprite(x, y, 0.0f, alpha, iconIndex + 0x61, 0);
        break;
    case 1:
    default:
        month = gFclShopSlots[data->slot].availability.end.month;
        sprintf(text, "%02d", (s16)month);
        fclDrawNumberColor(x + 0x1f7, y + 0x6e, 0.0f, alpha | iconColors[textIndex], 3, text, 1);
        fclDrawPackSprite(x, y, 0.0f, alpha, iconIndex + 0x3c, 0);
        sprintf(text, "%02d", gFclShopSlots[data->slot].availability.end.day);
        fclDrawNumberColor(x + 0x202, y + 0x6e, 0.0f, alpha | iconColors[textIndex], 3, text, 0);
        break;
    }
    fclDrawPackSprite(x, y, 0.0f, alpha, iconIndex + 0x44, 0);
    fclDrawPackSprite(x, y, 0.0f, alpha, 0x4e, 0);
}
#undef auStack_50
#undef auStack_30
#undef auStack_8





















#pragma push
#pragma opt_propagation off
/* Draw the detail panel of the selected request.
 * Draws the selected request's detail panel: requirement item (fclShopMakeItemFromId + name via datGetItemName),
 * reward lines, star glyphs and the text effects. */
// FUN_004064E0 NONMATCHING
void fclShopDrawRequestDetail(s32 x, s32 y, s32 alpha, FclShopListOwner *owner, FclShopListLink *link, NmManager *manager, s32 selected)
{
    // Residual: 2 edits; retail sets $a0 (&item) before loading the item id into $a1, ours loads it first. Exact only with an s16 field and an s16 fclShopMakeItemFromId parameter (nd 0), which regresses 25 functions.
    FclShopListNode *node;
    FclShopReward *reward;
    char text[32];
    FclShopItem item;
    s32 slot;
    s32 stars;
    s32 width;
    s32 i;

    if (owner->list.cursor != NULL) {
        node = ((FclShopListMeta *)owner->list.cursor->obj)->data;
        reward = &gFclShopSlots[node->item.id].reward;
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x51, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x52, 0);
        slot = node->item.id;
        fclShopSetRequestMessageVariables(slot);
        nmHelpMessageDraw(x + 0x3d, y + 0x127, 0.0f, (u8)(u32)(0.85f * (f32)alpha) | 0x1e225d00, 1, 6, NM_HELP_REQUEST, fclShopGetRequestDescriptionMessageId(slot));
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x53, 0);
        switch (reward->kind) {
        case 0:
            fclShopMakeItemFromId(&item, (s16)reward->value.item.id);
            fclDrawPackSprite(x + 0x77, y + 0x178, 0.0f, alpha, 0, ((u8)item.attrs << 1) + 1);
            fclShopFormatSlotName(text, reward->kind, &reward->value);
            width = x + frFontDrawTextWidthScaled(x + 0x9a, y + 0x182, 0.0f, alpha | 0xffffff00, 6, 1, text, 0x11, 0x78);
            fclDrawPackSprite(width + 0xa4, y, 0.0f, alpha, 0x54, 0);
            sprintf(text, sFclStockCountFormat, reward->count);
            fclDrawNumberColor(width + 0xc7, y + 0x184, 0.0f, alpha | 0xffffff00, 3, text, FCL_NUMBER_ALIGN_CENTER);
            break;
        case FCL_REWARD_MONEY:
            fclShopFormatSlotName(text, reward->kind, &reward->value);
            width = fclDrawNumberColor(x + 0x7b, y + 0x184, 0.0f, alpha | 0xffffff00, 3, text, FCL_NUMBER_GROUP_THOUSANDS);
            fclDrawPackSprite(x + 0x85 + width, y, 0.0f, alpha, 0x58, 0);
            break;
        }
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x55, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x56, 0);
        stars = gFclShopSlots[node->item.id].reward.stat[6];
        for (i = 0; i < 5; i++) {
            if (i < stars) {
                fclDrawPackSprite(x + i * 0x17, y, 0.0f, alpha, 0x57, 1);
            } else {
                fclDrawPackSprite(x + i * 0x17, y, 0.0f, alpha, 0x57, 0);
            }
        }
    }
}
#pragma opt_propagation reset
#pragma pop

// Addressing-signal audit: retail really uses the same two $gp-relative format-string
// addresses and the same $gp-relative float load. Only +440/+444/+448 call setup differs.
#undef bStack_3c
#undef FORMAT_SHOP_RECORD_TEXT
/* Draw today's date, weekday and time-of-day sprite relative to (x, y). Remap the Dark Hour and holiday/Sunday
 * slots 2-5; draw the month and day digits at 80% of the supplied alpha. */
// FUN_00406AA0
void fclShopDrawCalendarHeader(int x,int y,u32 alpha)



{

  u32 timeSlot;

  int isHoliday;

  u32 dateValue;
  u32 drawAlpha;

  int baseY;

  int baseX;
  int drawX;
  int drawY;
  int weekDay;

  float scaledAlpha;

  char text [8];



  timeSlot = datGetTime();

  timeSlot = timeSlot & 0xff;

  if (timeSlot == CALENDAR_TIME_DARK_HOUR) {

    timeSlot = 9;

  }

  isHoliday = clndIsHolidayOrSunday();

  if ((isHoliday == 1) && (timeSlot - 2 < 4)) {

    timeSlot = 8;

  }

  timeSlot = timeSlot - 1;

  if ((int)timeSlot < 0) {

    timeSlot = 0;

  }

  fclDrawPackSprite(x, y, 0.0f, alpha, 3, 0);

  fclDrawPackSprite(x, y, 0.0f, alpha, timeSlot + 5, 0);

  dateValue = clndGetCurrentMonth();

  sprintf(text,sFclStockCountFormat,dateValue);

  scaledAlpha = gFloat0p8 * (float)(int)alpha;

  timeSlot = (u32)scaledAlpha;
  drawAlpha = timeSlot | 0xffffff00;

  baseX = (int)x;

  baseY = (int)y;

  drawX = baseX + 0x212;
  drawY = baseY + 0x1b;
  fclDrawNumberColor(drawX, drawY, 0.0f, drawAlpha, 3, text, FCL_NUMBER_ALIGN_CENTER);

  drawX = baseX + 0x60;
  fclDrawPackSprite(drawX, y, 0.0f, alpha, 0xe, 0);

  dateValue = clndGetCurrentDay();

  sprintf(text,sFclStockCountFormat,dateValue);

  drawX = baseX + 0x23c;
  drawY = baseY + 0x1b;
  fclDrawNumberColor(drawX, drawY, 0.0f, drawAlpha, 3, text, FCL_NUMBER_ALIGN_CENTER);

  weekDay = (int)clndGetCurrentWeekDay();

  drawX = baseX + 0x60;
  drawY = baseY + 1;
  fclDrawPackSprite(drawX, drawY, 0.0f, alpha, 0xf, weekDay);

  return;

}

/* Draw the whole request list screen.
 * Draws the request list screen: 16 background sprites, the date header (fclShopDrawCalendarHeader), the rows (fclShopDrawRequestRow) and
 * the detail (fclShopDrawRequestDetail). */
// FUN_00406CA0
void fclShopDrawRequestPanel(FclPanelStream *stream, FclPanelNode *node, void *userData)
{
    FclShopDrawRecord *record = userData;
    s32 selected = 0;
    s32 xOffset;
    s32 yOffset;
    s32 x;
    s32 y;
    s32 alpha;
    s16 baseAlpha;
    FclShopListOwner *owner;
    NmManager *manager;
    FclShopSlotMenuWork *work;

    xOffset = node->current_x;
    x = record->x + xOffset;
    yOffset = node->current_y;
    y = record->y + yOffset;
    baseAlpha = record->alpha;
    alpha = baseAlpha * node->alpha / 255;
    if (alpha == 0) {
        return;
    }
    if ((record->flags & FCL_DRAW_ROW_SELECTED) != 0) {
        selected = 1;
    }
    owner = record->owner;
    manager = owner->work;
    work = manager->work;
    switch (node->panelId) {
    case 0:
        if ((work->flags & FCL_SLOT_MENU_ROW_PASS) != 0) {
            FclShopListMeta *meta = record->link->obj;
            FclShopSlotMenuItem *item = meta->data;
            s32 add = selected * 4;
            fclDrawPackSprite(x, y, 0.0f, alpha, item->state + add + 0x2c, 0);
            fclDrawPackSprite(x, y, 0.0f, alpha, item->state + add + 0x34, 0);
            return;
        }
        fclShopDrawRequestRow(x, y, alpha, node, owner, record->link, selected);
        return;
    case 1: {
        s32 dimmed;

        if ((work->flags & FCL_SLOT_MENU_ROW_PASS) == 0) {
            break;
        }
        dimmed = (f32)alpha * gFloat0p8;
        if (owner->list.cursor != record->link) {
            f32 opacity = dimmed;
            f32 rate = 0.5f;
            dimmed = opacity * rate;
        }
        fclDrawPackSprite(x, y, 0.0f, dimmed, 0x4f, 0);
        fclDrawPackSprite(x, y, 0.0f, dimmed, 0x50, 0);
        return;
    }
    case FCL_REQUEST_PANEL_LIST_HEADER:
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x22, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x23, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x24, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x25, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x26, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x27, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x28, 0);
        return;
    case FCL_REQUEST_PANEL_CALENDAR:
        fclShopDrawCalendarHeader(x, y, alpha);
        return;
    case FCL_REQUEST_PANEL_LIST_VARIANT:
        if ((work->flags & FCL_SLOT_MENU_ACCEPTED_LIST) == 0) {
            fclDrawPackSprite(x, y, 0.0f, alpha, 0x1c, 0);
            fclDrawPackSprite(x, y, 0.0f, alpha, 0x1d, 0);
            return;
        }
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x69, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x6a, 0);
        return;
    case FCL_REQUEST_PANEL_DETAIL:
        fclShopDrawRequestDetail(x, y, alpha, owner, record->link, manager, selected);
        return;
    case FCL_REQUEST_PANEL_BACKGROUND:
        fclDrawPackSprite(0, 0, 0.0f, alpha, 0x1b, 0);
        return;
    case FCL_REQUEST_PANEL_SCROLLBAR:
        if (owner->list.count >= (u32)manager->visibleRows) {
            s32 scroll = manager->scroll.topPos;
            {
                f32 depth = 0.0f;
                u8 opacity = alpha;
                f32 scale = 1.0f;
                fclDrawPackSpriteEx(0, 0, depth, opacity, 0x29, 0, 0, 0, 0.0f, scale, scale);
            }
            {
                f32 depth = 0.0f;
                u8 opacity = alpha;
                f32 scale = 1.0f;
                fclDrawPackSpriteEx(0, 0, depth, opacity, 0x2a, 0, 0, 0, 0.0f, scale, scale);
            }
            {
                s32 thumbY = 0x65 + scroll * 78 / 65535;
                f32 depth = 0.0f;
                u8 opacity = alpha;
                f32 scale = 1.0f;
                fclDrawPackSpriteEx(0x269, thumbY, depth, opacity, 0x2b, 0, 0, 0, 0.0f, scale, scale);
            }
        }
        break;
    }
}

// Provisional name: the panel and motion kinds the function starts are unnamed ids
// FUN_00407180
void fclShopRequestListDrawPanel(s32 x, s32 y, u32 alpha, void* context)
{
    FclShopListOwner * owner = context;
    FclShopSlotMenuWork *work = nmContextManager(owner)->work;
    FclPanelStream *result = work->list;
    FclShopDrawRecord record;

    record.x = x;
    record.y = y;
    record.alpha = alpha;
    record.owner = owner;
    record.link = 0;
    fclPanelStreamForEach(result, (FclResultCallback)fclShopDrawRequestPanel, &record);
    work->flags |= FCL_SLOT_MENU_ROW_PASS;
    nmListRemoveCheckedNodes(owner);
    work->flags &= ~(u32)FCL_SLOT_MENU_ROW_PASS;
}

// Provisional name: the panel and motion kinds the function starts are unnamed ids
// FUN_00407210
void fclShopRequestListDrawItem(s32 x, s32 y, u32 alpha, void* context, void* node)
{
    FclShopListOwner * owner = context;
    FclShopListLink * link = node;
    FclPanelStream *result = ((FclShopSlotMenuItem *)((FclShopListMeta *)link->obj)->data)->list;
    FclShopDrawRecord record;

    memset(&record, 0, 0x18);
    if (owner->list.cursor == link) {
        record.flags |= FCL_DRAW_ROW_SELECTED;
    }
    record.x = x;
    record.y = y;
    record.alpha = alpha;
    record.owner = owner;
    record.link = link;
    fclPanelStreamForEach(result, (FclResultCallback)fclShopDrawRequestPanel, &record);
}

/* Measured: keep the copied preset size staged before the other call arguments (nd 358 -> 0). */
#pragma push
#pragma opt_propagation off
/* Starts the enter / leave panel motions of a compendium (book) list row for a side.
 * The compendium counterpart of fclShopRequestListStartPanels: starts the enter / leave panel motions (default key
 * records via FCL_SHOP_DISPATCH) for the book list rows by (row, side) */
// FUN_004072D0
void fclShopBookListStartPanels(NmContext *owner, s32 row, s32 side)
{

  FclShopDrawWork *work;
  FclShopListLink *rowLink;
  FclPanelStream *rowResult;
  FclPanelStream *result2;
  FclPanelStream *result;
  FclPanelStream *nextResult;
  FclPanelMotion out0, out1, out2, out3, out4, out5, out6, out7, out8, out9;
  FclPanelMotion out10, out11, out12, out13, out14, out15, out16, out17, out18, out19;
  FclPanelMotion out20, out21, out22, out23, out24, out25, out26, out27, out28, out29;

  work = (FclShopDrawWork *)nmContextManager(owner)->work;
  result = work->spriteList;
  result2 = work->selectList;
  switch (row) {
  case FCL_BOOK_GROUP_LIST_CONTENT:
    if (side == 0) {
      FCL_SHOP_MISC_BUILD(result, 0, 5, 0, out0);
      if (work->mode == FCL_BOOK_MODE_SUMMON) {
        nextResult = work->spriteList;
        FCL_SHOP_MISC_BUILD(nextResult, 1, 10, 2, out1);
      }
    } else if (side == 1) {
      FCL_SHOP_MISC_BUILD(result, 0, 0, 1, out2);
      if (work->mode == FCL_BOOK_MODE_SUMMON) {
        nextResult = work->spriteList;
        FCL_SHOP_MISC_BUILD(nextResult, 1, 0, 3, out3);
      }
    }
    break;

  case FCL_BOOK_GROUP_ROW_CURSOR:
    if (side == 0) {
      for (rowLink = owner->list.head; rowLink != NULL; rowLink = rowLink->next) {
        rowResult = ((FclShopPersonaNode *)((FclShopListMeta *)rowLink->obj)->data)->result;
        FCL_SHOP_MISC_BUILD(rowResult, 2, 0, 4, out4);
      }
    } else if ((side == 1) && (owner->list.cursor != NULL)) {
      rowLink = owner->list.cursor;
      rowResult = ((FclShopPersonaNode *)((FclShopListMeta *)rowLink->obj)->data)->result;
      FCL_SHOP_MISC_BUILD(rowResult, 2, 0, 5, out5);
    }
    break;

  case FCL_BOOK_GROUP_BROWSE_CONTROLS:
    if (side == 0) {
      fclShopPlayScreenPanel(nmSeqGetExtra(fclShopGetContext()), FCL_PANEL_MONEY, 0);
      FCL_SHOP_MISC_BUILD(result, 8, 0, 16, out6);
      FCL_SHOP_MISC_BUILD(result, 4, 5, 8, out7);
      FCL_SHOP_MISC_BUILD(result, 5, 5, 10, out8);
      FCL_SHOP_MISC_BUILD(result, 6, 0, 12, out9);
      FCL_SHOP_MISC_BUILD(result, 7, 0, 14, out10);
      FCL_SHOP_MISC_BUILD(result, 3, 10, 6, out11);
    } else if (side == 1) {
      fclShopPlayScreenPanel(nmSeqGetExtra(fclShopGetContext()), FCL_PANEL_MONEY, 2);
      FCL_SHOP_MISC_BUILD(result, 8, 0, 17, out12);
      FCL_SHOP_MISC_BUILD(result, 4, 0, 9, out13);
      FCL_SHOP_MISC_BUILD(result, 5, 0, 11, out14);
      FCL_SHOP_MISC_BUILD(result, 6, 0, 13, out15);
      FCL_SHOP_MISC_BUILD(result, 7, 0, 15, out16);
      FCL_SHOP_MISC_BUILD(result, 3, 0, 7, out17);
    }
    break;

  case FCL_BOOK_GROUP_REGISTER_CONTROLS:
    if (side == 0) {
      FCL_SHOP_MISC_BUILD(result, 9, 0, 18, out18);
      FCL_SHOP_MISC_BUILD(result, 10, 0, 20, out19);
      FCL_SHOP_MISC_BUILD(result, 6, 0, 12, out20);
    } else if (side == 1) {
      FCL_SHOP_MISC_BUILD(result, 9, 0, 19, out21);
      FCL_SHOP_MISC_BUILD(result, 10, 0, 21, out22);
      FCL_SHOP_MISC_BUILD(result, 6, 0, 13, out23);
    }
    break;

  case FCL_BOOK_GROUP_DESCRIPTION_FRAME:
    if (side == 0) {
      FCL_SHOP_MISC_BUILD(result2, 11, 0, 22, out24);
    } else if (side == 1) {
      FCL_SHOP_MISC_BUILD(result2, 11, 0, 23, out25);
    }
    break;

  case FCL_BOOK_GROUP_ARCANA_AND_NAME:
    if (side == 0) {
      FCL_SHOP_MISC_BUILD(result2, 12, 0, 24, out26);
    } else if (side == 1) {
      FCL_SHOP_MISC_BUILD(result2, 12, 0, 25, out27);
    }
    break;

  case FCL_BOOK_GROUP_SCROLL:
    if (side == 0) {
      FCL_SHOP_MISC_BUILD(result, 13, 0, 26, out28);
    } else if (side == 1) {
      FCL_SHOP_MISC_BUILD(result, 13, 0, 27, out29);
    }
    break;
  }
}
#pragma pop
// W414 fresh probes: direct clamp-if measured nd73 (obj508/window528), and the
// single-case clamp switch measured nd78 (obj516/window528); both were rejected.
// Confirmed control-flow placement floor: +400 through +444 booleanizes the clamp
// switch here; a direct if/else measured worse (nd16 -> nd19) and was reverted.
static inline s32 fclShopPersonaStatSum(DatPersonaWork* persona)
{
    return (u8)datPersonaGetTotalStat(persona, PERSONA_STAT_LUCK) +
        ((u8)datPersonaGetTotalStat(persona, PERSONA_STAT_AGILITY) +
         ((u8)datPersonaGetTotalStat(persona, PERSONA_STAT_ENDURANCE) +
          ((u8)datPersonaGetTotalStat(persona, PERSONA_STAT_STRENGTH) + (u8)datPersonaGetTotalStat(persona, PERSONA_STAT_MAGIC))));
}

/* Fill the compendium list with its Personas and their summon prices. */
// FUN_00409C80
u32 fclShopFillBookRows(NmContext* list)
{
    DatPersonaWork* persona;
    s32 id;

    fclShopGetSocialLinkLevel(8);
    for (id = 1; id < 0x100; id++) {
        if ((persona = datGetPersonaByCompendium(id)) != NULL) {
            NmNode* node;
            FclShopPersonaNode* row;
            s32 stats;

            node = nmCmdListAddItem(list, list->list.count + 1, sizeof(FclShopPersonaNode), 0);
            row = ((NmItem*)node->obj)->work;
            row->persona = persona;
            stats = fclShopPersonaStatSum(persona);
            row->price = stats * fclShopPersonaStatSum(persona) * 3 + 2000;
            if (datGetFlag(FLG_DIFFICULTY_HARD) != 0) {
                s32 increased = row->price * 4;
                if (increased > 9999999) {
                    row->price = 9999999;
                } else {
                    row->price = increased;
                }
            }
            row->result = fclPanelStreamCreate(NULL);
        }
    }
    return 0;
}

// Provisional name: The mode-8 root bypasses the generic menu; no run has taken row 13
// FUN_00409E90
u32 fclShopHasChangedRegisteredPersona(void)
{
    s32 i;
    DatPersonaWork* persona;

    for (i = 0; i < (s32)(datPersonaGetHeroStockCapacity() & 0xffff); i++) {
        persona = datPersonaGetHeroPersona((s16)i);
        if (persona != 0) {
            if (datComparePersonaToCompendium(persona) == 1) {
                return 1;
            }
        }
    }
    return 0;
}

// Provisional name: its effect is a resource release, which a picture does not show
// FUN_00409F20
s32 fclShopBookListNodeExit(u32 unused0, FclShopListLink *link)
{
    FclShopPersonaNode *data = ((FclShopListMeta *)link->obj)->data;

    fclPanelStreamDestroy(data->result);
}

/* Create the Persona compendium list shown by the BOOK / BOOKREGIST nodes.
 * Creates the compendium list context (nmCmdListCreate), fills it (fclShopFillBookRows, or the hero's own Personas for
 * mode 1), installs the update / panel / item draw callbacks fclShopBookListNodeExit / fclShopBookListDrawPanel / fclShopBookListDrawItem and the
 * default sort. */
// FUN_00409F50
NmContext *fclShopCreateBookList(s32 shopMode, s32 mode)
{
  FclShopListOwner *list;
  FclShopDrawWork *work;
  FclShopListLink *link;
  FclShopPersonaNode *node;
  u32 count;
  DatPersonaWork *persona;
  u32 isPersona;
  int i;

  list = nmCmdListCreate(0,0x28,8,0x18);
  work = (FclShopDrawWork *)nmContextManager(list)->work;
  if (mode == 0) {
    work->mode = 0xfffffff8;
    fclShopFillBookRows(list);
    fclShopBookListSetSortMode(list,1);
  }
  else {
    work->mode = 0xfffffff7;
    for (i = 0; count = datPersonaGetHeroStockCapacity(),
         i < (int)(count & 0xffff); i++) {
      if ((persona = FUN_00174a90((short)i)) != 0) {
        isPersona = datComparePersonaToCompendium(persona);
        if (isPersona == 1) {
          link = (FclShopListLink *)nmCmdListAddItem(list,list->list.count + 1,0x10,0);
          node = (FclShopPersonaNode *)((FclShopListMeta *)link->obj)->data;
          node->persona = persona;
          node->result = fclPanelStreamCreate(0);
        }
      }
    }
  }
  nmCmdListSelectNodeAtRow(list,list->list.head,0);
  work->unused24 = datGetCompendiumCompletionPercent();
  work->spriteList = fclPanelStreamCreate(0);
  if (mode == 0) {
    work->selectList = fclPanelStreamCreate(0);
  }
  nmCmdListRequestOpen(list);
  nmCmdListSetExitCallback(list,fclShopBookListNodeExit);
  nmCmdListSetDrawCallback(list,fclShopBookListDrawPanel);
  nmCmdListSetItemCallback(list,fclShopBookListDrawItem);
  nmCmdListSetPosition(list,0,0);
  nmContextManager(list)->fadeInFrames = 10;
  nmContextManager(list)->fadeOutFrames = 5;
  if (mode == 0) {
    fclShopBookListStartPanels(list,FCL_BOOK_GROUP_ROW_CURSOR,0);
    fclShopBookListStartPanels(list,FCL_BOOK_GROUP_LIST_CONTENT,0);
    fclShopBookListStartPanels(list,FCL_BOOK_GROUP_BROWSE_CONTROLS,0);
    fclShopBookListStartPanels(list,FCL_BOOK_GROUP_SCROLL,0);
  }
  else {
    fclShopBookListStartPanels(list,FCL_BOOK_GROUP_ROW_CURSOR,0);
    fclShopBookListStartPanels(list,FCL_BOOK_GROUP_LIST_CONTENT,0);
    fclShopBookListStartPanels(list,FCL_BOOK_GROUP_REGISTER_CONTROLS,0);
    fclShopBookListStartPanels(list,FCL_BOOK_GROUP_SCROLL,0);
  }
  return list;
}

// FUN_0040A200
void fclShopBookListDestroy(FclShopListOwner *owner)
{
    FclShopDrawWork *work = nmContextManager(owner)->work;

    fclPanelStreamDestroy(work->spriteList);
    if (work->selectList != 0) {
        fclPanelStreamDestroy(work->selectList);
    }
    nmCmdListDestroy(owner);
}

// FUN_0040A260
void fclShopBookRegistListCommit(FclShopListOwner *owner)
{
    FclShopListLink *link;

    for (link = owner->list.head; link != NULL; link = link->next) {
        FclShopPersonaNode *node = ((FclShopListMeta *)link->obj)->data;

        datSetCompendiumPersona(node->persona);
    }
}

/* Per-frame input and row motion update of the compendium list (BOOK node).
 * Steps the panel streams and rows, tests the list state (nmCmdListUpdate == 3 = closed), plays the cursor / tab sounds
 * and starts the row motions (fclShopBookListStartPanels). */
// FUN_0040A2B0
u32 fclShopBookListUpdate(FclShopListOwner *owner)
{
  u32 isDone;
  u32 pad;
  FclShopDrawWork *work;
  FclShopListLink *link;
  FclPanelStream *selectList;

  work = (FclShopDrawWork *)nmContextManager(owner)->work;
  selectList = work->selectList;
  fclPanelStreamUpdate(work->spriteList);
  if (work->selectList != 0) {
    fclPanelStreamUpdate(selectList);
  }
  for (link = owner->list.head; link != 0; link = link->next) {
    fclPanelStreamUpdate(((FclShopPersonaNode *)((FclShopListMeta *)link->obj)->data)->result);
  }
  isDone = nmCmdListUpdate(owner);
  isDone = (isDone == NMCMD_UPDATE_CLOSED_FINISHED);
  pad = nmCmdListGetMovedDown(owner);
  if ((pad != 0) || ((pad = nmCmdListGetMovedUp(owner)) != 0)) {
    sdkSndStartStream(HSND_BANK_COMMON_SE,0,0,NMUI_SOUND_CURSOR);
  }
  pad = nmCmdListWasPagedDown(owner);
  if ((pad != 0) || ((pad = nmCmdListWasPagedUp(owner)) != 0)) {
    sdkSndStartStream(HSND_BANK_COMMON_SE,0,0,NMUI_SOUND_PAGE);
  }
  fclShopBookListStartPanels(owner,FCL_BOOK_GROUP_ROW_CURSOR,1);
  if (isDone != 0) {
    if (work->mode == FCL_BOOK_MODE_SUMMON) {
      fclShopBookListStartPanels(owner,FCL_BOOK_GROUP_LIST_CONTENT,1);
      fclShopBookListStartPanels(owner,FCL_BOOK_GROUP_BROWSE_CONTROLS,1);
      fclShopBookListStartPanels(owner,FCL_BOOK_GROUP_SCROLL,1);
    }
    else {
      fclShopBookListStartPanels(owner,FCL_BOOK_GROUP_LIST_CONTENT,1);
      fclShopBookListStartPanels(owner,FCL_BOOK_GROUP_REGISTER_CONTROLS,1);
      fclShopBookListStartPanels(owner,FCL_BOOK_GROUP_SCROLL,1);
    }
  }
  return isDone;
}

// FUN_0040A490
u32 fclShopBookRegistListUpdate(FclShopListOwner *owner)
{
    FclShopDrawWork *work = nmContextManager(owner)->work;
    FclShopListLink *link;
    u32 finished;

    fclPanelStreamUpdate(work->spriteList);
    for (link = owner->list.head; link != NULL; link = link->next) {
        fclPanelStreamUpdate(((FclShopPersonaNode *)((FclShopListMeta *)link->obj)->data)->result);
    }
    finished = nmCmdListUpdate(owner);
    finished = (finished == NMCMD_UPDATE_CLOSED_FINISHED);
    if (nmCmdListGetMovedDown(owner) != 0 || nmCmdListGetMovedUp(owner) != 0) {
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
    }
    if (nmCmdListWasPagedDown(owner) != 0 || nmCmdListWasPagedUp(owner) != 0) {
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_PAGE);
    }
    fclShopBookListStartPanels(owner, FCL_BOOK_GROUP_ROW_CURSOR, 1);
    return finished;
}

// Residual: retail loads both rows' record pointers after both list chains; typed row access hoists the first record load next to its chain (needs the record held as an untyped word).
// Provisional name: what the category sort keys order by is read from the code
// FUN_0040A5B0
s32 fclShopCompareBookRows(const void *leftEntry, const void *rightEntry)
{
    FclShopListLink *const *linkA = (FclShopListLink *const *)leftEntry;
    FclShopListLink *const *linkB = (FclShopListLink *const *)rightEntry;
    FclShopSkillPickNode *dataA;
    FclShopSkillPickNode *dataB;
    s32 result;

    dataA = ((FclShopListMeta *)(*linkA)->obj)->data;
    dataB = ((FclShopListMeta *)(*linkB)->obj)->data;
    result = (s32)dataB->info->cost - (s32)dataA->info->cost;
    if (result == 0) {
        result = (s32)gPersonaTable[dataA->info->index].arcana - (s32)gPersonaTable[dataB->info->index].arcana;
        if (result == 0) {
            result = (s32)dataA->info->index - (s32)dataB->info->index;
        }
    }
    return result;
}

// Residual: same record load ordering as the sibling comparator fclShopCompareBookRows; typed row access hoists the record loads.
// Provisional name: what the category sort keys order by is read from the code
// FUN_0040A640
s32 fclShopCompareBookRowsByArcana(const void *leftEntry, const void *rightEntry)
{
    FclShopListLink *const *linkA = (FclShopListLink *const *)leftEntry;
    FclShopListLink *const *linkB = (FclShopListLink *const *)rightEntry;
    FclShopSkillPickNode *dataA;
    FclShopSkillPickNode *dataB;
    s32 result;

    dataA = ((FclShopListMeta *)(*linkA)->obj)->data;
    dataB = ((FclShopListMeta *)(*linkB)->obj)->data;
    result = (s32)gPersonaTable[dataA->info->index].arcana - (s32)gPersonaTable[dataB->info->index].arcana;
    if (result == 0) {
        result = (s32)dataB->info->cost - (s32)dataA->info->cost;
        if (result == 0) {
            result = (s32)dataA->info->index - (s32)dataB->info->index;
        }
    }
    return result;
}

// Typed callback values preserve retail's call setup order.
// FUN_0040A6D0
void fclShopBookListSetSortMode(FclShopListOwner *owner, s32 mode)
{
    FclShopDrawWork *work = nmContextManager(owner)->work;
    u32 callbackSet = nmCmdListGetCursorRow(owner);
    FclShopListLink *selected = owner->list.cursor;

    if (mode == 1) {
        nmCmdListSortItems(owner, fclShopCompareBookRowsByArcana, 0);
    } else {
        nmCmdListSortItems(owner, fclShopCompareBookRows, 0);
    }
    nmCmdListSelectNodeAtRow(owner, selected, callbackSet);
    if (mode == 1) {
        work->flags |= FCL_BOOK_FLAG_ARCANA_SORT;
    } else {
        work->flags &= ~(u32)FCL_BOOK_FLAG_ARCANA_SORT;
    }
}

// FUN_0040A7C0
void fclShopDrawBookGlyph(s32 x, s32 y, f32 depth, u32 color, s32 palette,
                  s32 glyph, s32 index, s32 length, void *userData)
{
    fclDrawPackSprite(x, y, depth, (u8)color, 0x78, glyph);
}

/* A name palette occupies one aligned word in the retail font table. */
typedef struct FclShopNameFont {
    s8 palette;
    u8 pad_01[3];
} __attribute__((aligned(4))) FclShopNameFont;

static char sFclCompendiumNumberFormat[4] = "%d";

// Provisional name: whether it also draws the panel or only gates it (a `ret` patch cannot separate the two)
// FUN_0040A7F0
void fclShopDrawBookRow(FclPanelStream* unused, void* payload, void* context)
{
    FclShopSpriteNode * sprite = payload;
    FclShopDrawRecord * draw = context;
    s32 x;
    s32 y;
    /* Y of the visible name row, separate from the fixed panel origin. */
    s32 nameY;
    NmNode *nameRow;
    s32 selected;
    s32 alpha;
    NmContext *owner;
    NmManager *list;
    FclShopDrawWork *work;

    selected = 0;
    x = draw->x + sprite->x;
    y = draw->y + sprite->y;
    alpha = (s16)draw->alpha * sprite->alpha / 255;
    if (alpha == 0) {
        return;
    }
    if ((draw->flags & FCL_DRAW_ROW_SELECTED) != 0) {
        selected = 1;
    }
    owner = draw->owner;
    list = owner->work;
    work = list->work;
    /* measured: the item loops below re-read draw->owner->work each time, as retail does (nmContextManager() copies the owner first, nd 10). */
    switch (sprite->type) {
    case 0: {
        s32 i;
        u32 color;
        char levelText[16];

        nameRow = list->topNode;
        if (work->mode == FCL_BOOK_MODE_REGISTER) {
            x += 0x3e;
            y -= 0x1c;
        }
        i = 0;
        color = alpha | 0xffffff00U;
        while (i < ((NmManager*)draw->owner->work)->visibleRows) {
            s32 highlight;
            highlight = 0;
            if (nameRow == draw->owner->list.cursor) {
                highlight = 1;
            }
            nameY = y + i * ((NmManager*)draw->owner->work)->itemSpacing;
            if ((work->flags & FCL_BOOK_FLAG_FIRST_DRAW_PASS) != 0) {
                fclDrawPackSprite(x, nameY, 0.0f, alpha, 0x8d, highlight);
                fclDrawPackSprite(x, nameY, 0.0f, alpha, 0x8f, 0);
            } else {
                FclShopNameFont nameFonts[2] = { { 6 }, { 5 } };
                s32 numberFonts[2] = { 3, 4 };
                FclShopPersonaNode *entry = (FclShopPersonaNode *)nmNodeObject(nameRow)->params[1];
                const DatPersonaTableEntry *definition = &gPersonaTable[(u16)entry->persona->id];
                s32 baseFrame = (definition->arcana - 1) * 2;
                s32 frame = baseFrame + highlight;
                fclDrawPackSprite(x, nameY, 0.0f, alpha, 0x8e, frame);
                frFontDrawTextWidthScaled(x + 0xa3, nameY + 0x84, 0.0f, color,
                                     nameFonts[highlight].palette, 1,
                                     gDatPersonaNames[(u16)entry->persona->id].text, FRFONT_ALIGN_MIDDLE, 0x6e);
                sprintf(levelText, sFclCompendiumNumberFormat, entry->persona->level);
                fclDrawNumber(x + 0x174, nameY + 0x85, 0.0f, alpha, numberFonts[highlight], levelText, 1);
            }
            nameRow = nameRow->next;
            if (nameRow == NULL) {
                return;
            }
            i++;
        }
        break;
    }
    case 1: {
        NmNode *row = list->topNode;
        s32 i = 0;
        char priceText[16];
        while (i < ((NmManager*)draw->owner->work)->visibleRows) {
            s32 highlight;
            s32 rowY;
            highlight = 0;
            if (row == draw->owner->list.cursor) {
                highlight = 1;
            }
            rowY = y + i * ((NmManager*)draw->owner->work)->itemSpacing;
            if ((work->flags & FCL_BOOK_FLAG_FIRST_DRAW_PASS) != 0) {
                fclDrawPackSprite(x, rowY, 0.0f, alpha, 0x90, 0);
            } else {
                s32 numberFonts[2] = { 3, 4 };
                FclShopPersonaNode *entry = (FclShopPersonaNode *)nmNodeObject(row)->params[1];
                sprintf(priceText, sFclCompendiumNumberFormat, entry->price);
                fclDrawNumber(x + 0x205, rowY + 0x85, 0.0f, alpha, numberFonts[highlight], priceText, (FCL_NUMBER_ALIGN_RIGHT | FCL_NUMBER_GROUP_THOUSANDS));
            }
            row = row->next;
            if (row == NULL) {
                return;
            }
            i++;
        }
        break;
    }
    case FCL_BOOK_SPRITE_ROW_CURSOR:
        if ((work->flags & FCL_BOOK_FLAG_FIRST_DRAW_PASS) != 0) {
            if (work->mode == FCL_BOOK_MODE_SUMMON) {
                if (selected == 0) {
                    f32 opacity = (f32)alpha;
                    opacity *= gFloat0p8;
                    alpha = (s32)opacity;
                }
                if (selected != 0) {
                    fclDrawPackSprite(x, y, 0.0f, alpha, 0x94, 0);
                }
                fclDrawPackSprite(x, y, 0.0f, alpha, 0x92, 0);
                fclDrawPackSprite(x, y, 0.0f, alpha, 0x93, 0);
            } else {
                if (selected == 0) {
                    f32 opacity = (f32)alpha;
                    opacity *= gFloat0p8;
                    alpha = (s32)opacity;
                }
                if (selected != 0) {
                    fclDrawPackSprite(x + 0x3e, y - 0x1c, 0.0f, alpha, 0x9a, 0);
                }
                fclDrawPackSprite(x + 0x3e, y - 0x1c, 0.0f, alpha, 0x92, 0);
                fclDrawPackSprite(x + 0x3e, y - 0x1c, 0.0f, alpha, 0x9b, 0);
            }
        }
        break;
    case FCL_BOOK_SPRITE_BROWSE_TITLE:
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x6b, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x6c, 0);
        return;
    case FCL_BOOK_SPRITE_REGISTRATION_RATE: {
        char countText[32];
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x75, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x76, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x77, 0);
        sprintf(countText, sFclCompendiumNumberFormat, datGetCompendiumCompletionPercent());
        fclDrawNumberWithGlyphCallback(x, y, 0.0f, (u8)alpha, 0, countText, 1, 0x26, fclShopDrawBookGlyph);
        break;
    }
    case FCL_BOOK_SPRITE_ARCANA_SORT:
        if ((work->flags & FCL_BOOK_FLAG_ARCANA_SORT) != 0) {
            selected = 1;
        }
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x79, selected);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x7a, selected);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x7d, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x7f, 0);
        break;
    case FCL_BOOK_SPRITE_LEVEL_SORT:
        if ((work->flags & FCL_BOOK_FLAG_ARCANA_SORT) == 0) {
            selected = 1;
        }
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x7b, selected);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x7c, selected);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x7e, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x80, 0);
        break;
    case FCL_BOOK_SPRITE_LIST_LEFT:
        if (work->mode == FCL_BOOK_MODE_SUMMON) {
            fclDrawPackSprite(x, y, 0.0f, alpha, 0x81, 0);
            fclDrawPackSprite(x, y, 0.0f, alpha, 0x83, 0);
            fclDrawPackSprite(x, y, 0.0f, alpha, 0x84, 0);
            fclDrawPackSprite(x, y, 0.0f, alpha, 0x85, 0);
            fclDrawPackSprite(x, y, 0.0f, alpha, 0x87, 0);
            fclDrawPackSprite(x, y, 0.0f, alpha, 0x88, 0);
        } else {
            fclDrawPackSprite(x + 0x3e, y - 0x1c, 0.0f, alpha, 0x81, 0);
            fclDrawPackSprite(x + 0x3e, y - 0x1c, 0.0f, alpha, 0x83, 0);
            fclDrawPackSprite(x + 0x3e, y - 0x1c, 0.0f, alpha, 0x84, 0);
            fclDrawPackSprite(x + 0x3e, y - 0x1c, 0.0f, alpha, 0x85, 0);
            fclDrawPackSprite(x + 0x3e, y - 0x1c, 0.0f, alpha, 0x87, 0);
            fclDrawPackSprite(x + 0x3e, y - 0x1c, 0.0f, alpha, 0x88, 0);
        }
        break;
    case FCL_BOOK_SPRITE_LIST_RIGHT:
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x82, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x86, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x89, 0);
        break;
    case FCL_BOOK_SPRITE_REGISTER_TITLE:
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x95, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x96, 0);
        break;
    case FCL_BOOK_SPRITE_REGISTER_ALL:
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x97, 0);
        fclDrawPackSprite(x, y, 0.0f, alpha, 0x98, 0);
        break;
    case FCL_BOOK_SPRITE_DESCRIPTION_FRAME:
    case FCL_BOOK_SPRITE_ARCANA_AND_NAME:
        break;
    case FCL_BOOK_SPRITE_SCROLLBAR:
        if (work->mode == FCL_BOOK_MODE_SUMMON) {
            if (owner->list.count >= (u32)list->visibleRows) {
                s32 progress = list->scroll.topPos;
                fclDrawPackSpriteEx(x, y, 0.0f, alpha, 0x8a, 0, 0, 0, 0.0f, 1.0f, 1.0f);
                fclDrawPackSpriteEx(x, y, 0.0f, alpha, 0x8b, 0, 0, 0, 0.0f, 1.0f, 1.0f);
                fclDrawPackSpriteEx(x + 0x212, y + 0x80 + progress * 125 / 65535, 0.0f,
                             alpha, 0x8c, 0, 0, 0, 0.0f, 1.0f, 1.0f);
            }
        } else if (owner->list.count >= (u32)list->visibleRows) {
            s32 progress = list->scroll.topPos;
            fclDrawPackSpriteEx(x - 0x54, y - 0x1c, 0.0f, alpha, 0x8a, 0, 0, 0, 0.0f, 1.0f, 1.0f);
            fclDrawPackSpriteEx(x - 0x54, y - 0x1c, 0.0f, alpha, 0x8b, 0, 0, 0, 0.0f, 1.0f, 1.0f);
            fclDrawPackSpriteEx(x + 0x1be, y + 0x64 + progress * 125 / 65535, 0.0f,
                         alpha, 0x8c, 0, 0, 0, 0.0f, 1.0f, 1.0f);
        }
        break;
    }
}
#pragma opt_common_subs reset

// Residual: retail adds the skill table row offset before the table base (offset + base); typed table indexing emits base + offset, matching needs flat stride math (banned).
// FUN_0040B3A0
void fclShopBookDrawPersonaInfoPanel(FclPanelStream* unused, void* payload, void* context)
{
    FclShopSpriteNode * node = payload;
    FclShopDrawData * data = context;
  int x;
  int y;
  int alpha;
  FclShopSkillPickNode *work;
  u8 *tableEntry;
  int rowY;
  int drawX;
  int drawY;
  int i;

  x = node->x;
  y = node->y;
  alpha = node->alpha;
  if (alpha != 0) {
    switch (node->type) {
    case FCL_BOOK_SPRITE_DESCRIPTION_FRAME:
      work = (FclShopSkillPickNode *)((FclShopListMeta *)data->selected->obj)->data;
      fclDrawPackSprite(x, y, 0.0f, alpha, 0xa0, 0);
      fclDrawPackSprite(x, y, 0.0f, alpha, 0xa1, 0);
      for (i = 0; i < 9; i = i + 1) {
        rowY = y + i * 0x19;
        fclDrawPackSprite(x, rowY, 0.0f, alpha, 0xa2, 0);
        fclDrawPackSprite(x, rowY, 0.0f, alpha, 0xa3, 0);
      }
      fclDrawPackSprite(x, y, 0.0f, alpha, 0xa4, 0);
      fclDrawPackSprite(x, y, 0.0f, alpha, 0xa5, 0);
      drawX = x + 0x16c;
      drawY = y + 0x77;
      nmHelpMessageDraw(drawX, drawY, 0.0f, alpha | 0xffffff00, 1, 6, NM_HELP_CATEGORY_4, work->info->index);
      break;
    case FCL_BOOK_SPRITE_ARCANA_AND_NAME:
      work = (FclShopSkillPickNode *)((FclShopListMeta *)data->selected->obj)->data;
      fclDrawPackSprite(x, y, 0.0f, alpha, 0x9e, 0);
      fclDrawPackSprite(x, y, 0.0f, alpha, 0x9f, 0);
      drawX = x + 0x15d;
      drawY = y + 0x4d;
      fclDrawPackSprite(drawX, drawY, 0.0f, alpha, 0x9d, ((gPersonaTable[work->info->index].arcana - 1) * 2 + 1));
      drawX = x + 0x1af;
      drawY = y + 0x48;
      frFontDrawTextWidthScaled(drawX, drawY, 0.0f, 0xffffffff, 5, 1, gDatPersonaNames[work->info->index].text, 0, 0x78);
      break;
    }
  }
}

/* Panel draw callback of the compendium list.
 * Background sprite and the row draws via fclPanelStreamForEach with fclShopDrawBookRow / fclShopBookDrawPersonaInfoPanel. */
// Provisional name: which parts it draws itself (a `ret` patch also drops its return value)
// FUN_0040B630
void fclShopBookListDrawPanel(s32 x, s32 y, u32 alpha, void* context)
{
    FclShopListOwner * owner = context;
  FclShopDrawWork *work;
  FclPanelStream *spriteList;
  FclPanelStream *selectList;
  u32 flags;
  FclShopDrawData data;

  work = (FclShopDrawWork *)nmContextManager(owner)->work;
  spriteList = work->spriteList;
  selectList = work->selectList;
  fclDrawPackSprite(0, 0, 0.0f, (u8)alpha, 0x1b, 0);
  data.x = x;
  data.y = y;
  data.alpha = alpha;
  data.owner = owner;
  data.selected = 0;
  work->flags = work->flags | FCL_BOOK_FLAG_FIRST_DRAW_PASS;
  fclPanelStreamForEach(spriteList,fclShopDrawBookRow,&data);
  flags = work->flags;
  work->flags = flags & 0xfffffffb;
  work->flags = flags & 0xfffffffb | 4;
  nmListRemoveCheckedNodes(owner);
  work->flags = work->flags & ~(u32)FCL_BOOK_FLAG_FIRST_DRAW_PASS;
  fclPanelStreamForEach(spriteList,fclShopDrawBookRow,&data);
  if (selectList != 0) {
    data.x = x;
    data.y = y;
    data.alpha = alpha;
    data.owner = owner;
    data.selected = owner->list.cursor;
    fclPanelStreamForEach(selectList,fclShopBookDrawPersonaInfoPanel,&data);
  }
}

// Provisional name: ablation (patched to ret): only the SELECTED row changes (cyan highlight bar behind 'Mothman 32 38.963' disappears and its text turns dark; 15.7k / 10.8k px in vcm05 / vcm08), the other rows, the arcana badge, header and footer are unchanged, so the unselected rows are not drawn through this callback; the body draws a row record with flag 1 when the cursor is on it through fclPanelStreamForEach(fclShopDrawBookRow)
// FUN_0040B780
void fclShopBookListDrawItem(s32 x, s32 y, u32 alpha, void* context, void* node)
{
    FclShopListOwner * owner = context;
    FclShopListLink * link = node;
    FclPanelStream *result = ((FclShopPersonaNode *)((FclShopListMeta *)link->obj)->data)->result;
    FclShopDrawRecord record;

    memset(&record, 0, 0x18);
    if (owner->list.cursor == link) {
        record.flags |= FCL_DRAW_ROW_SELECTED;
    }
    record.x = x;
    record.y = y;
    record.alpha = alpha;
    record.owner = owner;
    record.link = link;
    fclPanelStreamForEach(result, fclShopDrawBookRow, &record);
}

// FUN_0040B840
void fclShopBookListOpenDetail(FclShopListOwner *owner)
{
    FclShopDrawWork *work = nmContextManager(owner)->work;
    FclShopPersonaNode *node;
    void *mainWork;

    work->cursorLocked = 0;
    work->panelState = 1;
    work->flags |= FCL_BOOK_FLAG_DETAIL_OPEN;
    node = ((FclShopListMeta *)owner->list.cursor->obj)->data;
    psStatusSetPreview(work->personaPanel, node->persona, 0);
    psStatusSetStateON(work->personaPanel, PS_STATUS_FADE_IN);
    psStatusSetLabelMode(work->personaPanel, PS_LABEL_MODE_BOOK_DETAIL);
    psStatusSetTabs(work->personaPanel, 2, work->cursorLocked ^ 1);
    mainWork = (void *)nmSeqGetExtra(fclShopGetContext());
    fclShopPlayScreenPanel(mainWork, FCL_PANEL_BOOK_MODEL, 0);
}

static char sFclCompendiumPurchaseName[4] = "%s";

/* Measured: propagation off preserves the pad snapshots and the side
 * value shared by the first exit draw. Owner/entry/refresh order: nd 36 -> 0. */
#pragma push
#pragma opt_propagation off
// FUN_0040B910
u32 fclShopBookListUpdateDetail(NmContext *ctx)
{
    /* Keep the callback context for the first busy check; use the owner
     * for selection and redraws after the dispatch. */
    NmContext *owner = ctx;
    FclShopPersonaNode *entry;
    s32 refresh;
    FclShopDrawWork *work;
    NmNode *selected;
    s32 allowInput;
    char text[32];
    s32 repeat;
    s32 virtualRepeat;
    s32 pressed;
    s32 virtualPressed;

    allowInput = 0;
    refresh = 0;
    selected = ctx->list.cursor;
    work = nmContextManager(ctx)->work;
    entry = (FclShopPersonaNode *)nmNodeObject(selected)->params[1];
    switch (work->panelState) {
    case FCL_DETAIL_CLOSE:
        work->flags &= ~1U;
        psStatusSetStateON(work->personaPanel, PS_STATUS_FADE_OUT);
        psModelClearFlags(work->effect, 1);
        return 1;
    case 1:
    case 2:
    case 3:
    case 4:
        if ((nmCmdListGetStatus(ctx) & NMCMD_STATUS_SHOWN_OR_FADING_MASK) != 0) {
            return 0;
        }
        allowInput = 1;
        break;
    case FCL_DETAIL_CHECK_SUMMON:
        work->panelState = 7;
        if (datPersonaGetHeroPersonaById(entry->persona->id) != NULL) {
            nmMesWindowRequestCurrentMessage(21);
        } else {
            s32 count = (u16)datPersonaCountHeroPersonas();
            if (count >= (u16)datPersonaGetHeroStockCapacity()) {
                nmMesWindowRequestCurrentMessage(22);
            } else {
                u32 price = entry->price;
                if (datGetMoney() < price) {
                    sprintf(text, sFclCompendiumNumberFormat, price);
                    nmMesWindowSetCurrentString(0, text);
                    nmMesWindowRequestCurrentMessage(19);
                } else {
                    sprintf(text, sFclCompendiumNumberFormat, price);
                    nmMesWindowSetCurrentString(0, text);
                    nmMesWindowRequestCurrentMessage(18);
                    nmMesWindowQueueCurrentChoice(0);
                    nmMesWindowSetCurrentDefaultChoice(1);
                    work->panelState = 6;
                    fclShopPlayScreenPanel(nmSeqGetExtra(fclShopGetContext()), FCL_PANEL_SUMMON_MONEY, 0);
                }
            }
        }
        break;
    case FCL_DETAIL_SUMMON_CHOICE:
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowReleaseCurrent();
            if (nmMesWindowGetCurrentChoice() == 0) {
                entry = (FclShopPersonaNode *)nmNodeObject(owner->list.cursor)->params[1];
                datAddMoney(-entry->price);
                datPersonaAddHeroPersonaCopy(entry->persona);
                work->panelState = 8;
                fclShopPlayScreenPanel(nmSeqGetExtra(fclShopGetContext()), FCL_PANEL_SUMMON_MONEY, 1);
            } else {
                work->panelState = 1;
                fclShopPlayScreenPanel(nmSeqGetExtra(fclShopGetContext()), FCL_PANEL_SUMMON_MONEY, 2);
            }
        }
        break;
    case FCL_DETAIL_WAIT_ERROR:
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowReleaseCurrent();
            work->panelState = 1;
        }
        break;
    case FCL_DETAIL_SHOW_SUMMONED:
        work->panelState = 9;
        entry = (FclShopPersonaNode *)nmNodeObject(owner->list.cursor)->params[1];
        sprintf(text, sFclCompendiumPurchaseName, gDatPersonaNames[entry->persona->id].text);
        nmMesWindowSetCurrentString(0, text);
        nmMesWindowRequestCurrentMessage(20);
        /* fall through */
    case FCL_DETAIL_WAIT_SUMMONED:
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowReleaseCurrent();
            work->panelState = 10;
        }
        break;
    }
    if (allowInput == 0) {
        return 0;
    }
    /* Save each pad bank on first use; later tests reuse the same sample. */
    if (((repeat = gPads[HPAD_PORT_1].btn.justPressedRepeat) & HPAD_BTN_UP) != 0 ||
        ((virtualRepeat = gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat) & HPAD_BTN_UP) != 0) {
        if (owner->list.count > 1U) {
            if (nmCmdListCursorUp(owner) != NULL) {
                sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                refresh = 1;
            }
        }
        nmListResetCursorWalk(owner, &owner->list);
    } else if ((repeat & HPAD_BTN_DOWN) != 0 ||
               (virtualRepeat & HPAD_BTN_DOWN) != 0) {
        if (owner->list.count > 1U) {
            if (nmCmdListCursorDown(owner) != NULL) {
                sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                refresh = 1;
            }
        }
        nmListResetCursorWalk(owner, &owner->list);
    } else if (((pressed = gPads[HPAD_PORT_1].btn.justPressed) & HPAD_BTN_CROSS) != 0 ||
               ((virtualPressed = gPads[HPAD_PORT_1].virtualBtn.justPressed) & HPAD_BTN_CROSS) != 0) {
        if (work->cursorLocked == 0) {
            work->panelState = 5;
            sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
        }
    } else if (((pressed & HPAD_BTN_R1) != 0 ||
                (virtualPressed & HPAD_BTN_R1) != 0) && work->cursorLocked == 1) {
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_PAGE);
        work->cursorLocked = 0;
        fclShopBookListStartPanels(owner, FCL_BOOK_GROUP_DESCRIPTION_FRAME, 1);
        fclShopBookListStartPanels(owner, FCL_BOOK_GROUP_ARCANA_AND_NAME, 1);
        psModelSetPersona(work->effect, entry->persona->id);
        psModelClearFlags(work->effect, 1);
        psStatusSetTabIndex(work->personaPanel, work->cursorLocked ^ 1);
        refresh = 1;
        fclShopPlayScreenPanel(nmSeqGetExtra(fclShopGetContext()), FCL_PANEL_BOOK_MODEL, 0);
        fclShopPlayScreenPanel(nmSeqGetExtra(fclShopGetContext()), FCL_PANEL_BOOK_INFO, refresh);
    } else if (((pressed & HPAD_BTN_L1) != 0 ||
                (virtualPressed & HPAD_BTN_L1) != 0) && work->cursorLocked == 0) {
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_PAGE);
        work->cursorLocked = 1;
        fclShopBookListStartPanels(owner, FCL_BOOK_GROUP_DESCRIPTION_FRAME, 0);
        fclShopBookListStartPanels(owner, FCL_BOOK_GROUP_ARCANA_AND_NAME, 0);
        psModelAddFlags(work->effect, 1);
        psStatusSetTabIndex(work->personaPanel, work->cursorLocked ^ 1);
        refresh = 1;
        fclShopPlayScreenPanel(nmSeqGetExtra(fclShopGetContext()), FCL_PANEL_BOOK_MODEL, refresh);
        fclShopPlayScreenPanel(nmSeqGetExtra(fclShopGetContext()), FCL_PANEL_BOOK_INFO, 0);
    } else if ((pressed & HPAD_BTN_CIRCLE) != 0 ||
               (virtualPressed & HPAD_BTN_CIRCLE) != 0) {
        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
        work->panelState = 10;
        {
            s32 locked = work->cursorLocked;
            if (locked == 1) {
                fclShopBookListStartPanels(owner, FCL_BOOK_GROUP_DESCRIPTION_FRAME, 1);
                fclShopBookListStartPanels(owner, FCL_BOOK_GROUP_ARCANA_AND_NAME, 1);
                fclShopPlayScreenPanel(nmSeqGetExtra(fclShopGetContext()), FCL_PANEL_BOOK_INFO, 1);
            } else {
                fclShopPlayScreenPanel(nmSeqGetExtra(fclShopGetContext()), FCL_PANEL_BOOK_MODEL, 1);
            }
        }
    }
    if (refresh != 0) {
        switch (work->cursorLocked) {
        case 0:
            psStatusSetStateON(work->personaPanel, PS_STATUS_RESET_PERSONA);
            break;
        case 1:
            entry = (FclShopPersonaNode *)nmNodeObject(owner->list.cursor)->params[1];
            psModelSetPersona(work->effect, entry->persona->id);
            break;
        }
        entry = (FclShopPersonaNode *)nmNodeObject(owner->list.cursor)->params[1];
        psStatusSetPreview(work->personaPanel, entry->persona, NULL);
    }
    return 0;
}
#pragma pop
#pragma opt_propagation reset

// FUN_0040C150
void fclShopBookListDrawNop(FclShopListOwner *owner)
{
    FclShopUiWork *work = nmContextManager(owner)->work;

    /* Retail retains the bit-0 test but no body; fclShopMiscUpdateDrawBgHighLowTask has the
     * corresponding inactive-work guard before its menu update. */
    if ((work->flags & FCL_LIST_WORK_CURSOR_HIDDEN) == 0) {
        return;
    }
}

// Provisional name: the body is clear but its game meaning is unconfirmed (it never ran)
// FUN_0040C170
u32 fclShopPickWeightedMessageId(void)
{
    u32 roll;
    FclShopWeightRow *row;
    s32 i;
    FclShopWeightRow *current;

    roll = datGetPairCounterSeq();
    i = 0;
    row = (FclShopWeightRow *)sFclShopWeightedMessageRows;
    do {
        current = row + i;
        if (roll <= current->limit) {
            return current->result;
        }
        roll = roll - current->limit;
        i++;
    } while (roll != 0);
    return 0;
}


/* Add the rows of a gated menu list to a result task's list.
 * Asserts, then adds one row per FclShopGatedRow of the list whose two story flags (flagA / flagB, 0 = none) are set,
 * at slot slots[i] or the next index. */
// FUN_0040C1E0
void fclRowMenuAddRows(FclRowMenu *work,FclShopGatedList *list,s32 *slots)
{
  FclShopGatedRow *row;
  FclShopListOwner *owner;
  FclShopListLink *link;
  FclShopGatedNode *node;
  int slot;
  int i;

  if ((work == 0) || (list == 0)) {
    K_Assert("fclShopMisc.c",0x273b);
  }
  owner = work->task;
  row = list->row;
  for (i = 0; i < list->count; i = i + 1, row = row + 1) {
    if (((row->flagA == 0) || (datGetFlag(row->flagA) != 0)) &&
        ((row->flagB == 0) || (datGetFlag(row->flagB) != 0))) {
      if (slots != 0) {
        slot = slots[i];
      }
      else {
        slot = owner->list.count + 1;
      }
      link = (FclShopListLink *)nmCmdListAddItem(owner,slot,0xc,0);
      node = (FclShopGatedNode *)((FclShopListMeta *)link->obj)->data;
      node->row = row;
      node->result = fclPanelStreamCreate(list);
    }
  }
}

static inline int fclShopHasCompendiumPersona(void)
{
  int i;
  DatPersonaWork* persona;

  for (i = 0; i < (int)(datPersonaGetHeroStockCapacity() & 0xffff); i++) {
    persona = datPersonaGetHeroPersona((s16)i);
    if ((persona != 0) && (datComparePersonaToCompendium(persona) == 1)) {
      return 1;
    }
  }
  return 0;
}

/* Grey out the Elizabeth counter's rows that have nothing to show.
 * For row 0xd sets / clears flag 1 (greyed) by fclShopHasCompendiumPersona, for row 0xb by datCountRequests() == 0 (no
 * accepted requests), likewise for the other rows. */
// FUN_0040C310
void fclRowMenuUpdateRowStates(FclRowMenu *work)
{
  FclShopListLink *link;
  u32 *flags;

  link = work->task->list.head;
  while (link != 0) {
    switch (link->id) {
    case 0xd:
      flags = (u32 *)((FclShopListMeta *)link->obj)->data;
      if (fclShopHasCompendiumPersona() == 0) {
        *flags |= 1;
      }
      else {
        *flags &= 0xfffffffe;
      }
      break;
    case 0xb:
      flags = (u32 *)((FclShopListMeta *)link->obj)->data;
      if (datCountRequests() == 0) {
        *flags |= 1;
      }
      else {
        *flags &= 0xfffffffe;
      }
      break;
    }
    link = link->next;
  }
}

// Provisional name: the panel ids 0..7 the function starts are unnamed numbers
// FUN_0040C460
void fclRowMenuNodeExit(u32 unused0, FclShopListLink *link)
{
    FclShopGatedNode *data = ((FclShopListMeta *)link->obj)->data;

    fclPanelStreamDestroy(data->result);
}

// Provisional name: the panel ids 0..7 the function starts are unnamed numbers
// FUN_0040C490
void fclRowMenuPlayEnterPanels(FclRowMenu *work)
{
    fclRowMenuPlayPanel(work, FCL_ROW_PANEL_MENU_BACKDROP, 0);
    fclRowMenuPlayPanel(work, 0, 0);
    fclRowMenuPlayPanel(work, 1, 0);
    fclRowMenuPlayPanel(work, FCL_ROW_PANEL_VELVET_ROOM_TITLE, 0);
    fclRowMenuPlayPanel(work, FCL_ROW_PANEL_CALENDAR, 0);
}

// Provisional name: the panel ids 0..7 the function starts are unnamed numbers
// FUN_0040C520
void fclRowMenuPlayLeavePanels(FclRowMenu *work)
{
    fclRowMenuPlayPanel(work, FCL_ROW_PANEL_MENU_BACKDROP, 1);
    fclRowMenuPlayPanel(work, 0, 1);
    fclRowMenuPlayPanel(work, 1, 1);
    fclRowMenuPlayPanel(work, FCL_ROW_PANEL_VELVET_ROOM_TITLE, 1);
    fclRowMenuPlayPanel(work, FCL_ROW_PANEL_CALENDAR, 1);
}

// Provisional name: the panel ids 0..7 the function starts are unnamed numbers
// FUN_0040C5B0
void fclRowMenuPlayHelpLeavePanels(FclRowMenu *work)
{
    fclRowMenuPlayPanel(work, FCL_ROW_PANEL_MENU_BACKDROP, 1);
    fclRowMenuPlayPanel(work, 0, 1);
    fclRowMenuPlayPanel(work, 1, 1);
    fclRowMenuPlayPanel(work, FCL_ROW_PANEL_TOPIC_FRAME, 1);
    fclRowMenuPlayPanel(work, FCL_ROW_PANEL_TOPIC_TITLE, 1);
    fclRowMenuPlayPanel(work, FCL_ROW_PANEL_SCROLLBAR, 1);
}

// Provisional name: the panel ids 0..7 the function starts are unnamed numbers
// FUN_0040C650
void fclRowMenuPlayTopicSelectedPanels(FclRowMenu *work)
{
    fclRowMenuPlayPanel(work, 0, 3);
    fclRowMenuPlayPanel(work, FCL_ROW_PANEL_SCROLLBAR, 1);
}

// Provisional name: the panel ids 0..7 the function starts are unnamed numbers
// FUN_0040C6A0
void fclRowMenuPlayTopicDonePanels(FclRowMenu *work)
{
    fclRowMenuPlayPanel(work, 0, 0);
    fclRowMenuPlayPanel(work, FCL_ROW_PANEL_SCROLLBAR, 0);
}

// W212: absolute u32 alias for DAT_006af930 measured nd290 -> nd295 (588 -> 592 bytes); rejected.
/* Create the row menu of a mode (0 Igor's 9 talk topics, 1 Elizabeth's 7 request topics, 2 Elizabeth's 6-entry
 * counter menu: Accept / Cancel request, View Compendium, Register Persona, Talk, Done). */
// FUN_0040C6F0
FclRowMenu *fclRowMenuCreate(s32 mode)
{
    NmContext *owner;
    FclRowMenu *work;

    if (mode < FCL_ROW_MENU_VELVET_TOPICS || mode > FCL_ROW_MENU_ELIZABETH_MENU) {
        K_Assert("fclShopMisc.c", 0x27ad);
    }
    owner = nmCmdListCreate(0, sizeof(FclRowMenu), 7, 0x1c);
    work = nmContextManager(owner)->work;
    work->task = owner;
    work->result = fclPanelStreamCreate(work);
    work->mode = mode;
    if (mode == FCL_ROW_MENU_ELIZABETH_MENU) {
        s32 slots[8] = { 10, 11, 12, 13, 3, 4, 0, 0 };
        fclRowMenuAddRows(work, &sFclRowMenuLists[mode], slots);
        fclRowMenuUpdateRowStates(work);
    } else {
        fclRowMenuAddRows(work, &sFclRowMenuLists[mode], NULL);
    }
    nmCmdListRequestOpen(owner);
    nmCmdListSetUpdateCallback(owner, fclRowMenuUpdateCallback);
    nmCmdListSetDrawCallback(owner, fclRowMenuDrawPanelCallback);
    nmCmdListSetItemCallback(owner, fclRowMenuDrawItemCallback);
    nmCmdListSetExitCallback(owner, (NmCallback)fclRowMenuNodeExit);
    nmCmdListSetPosition(owner, 0, 0);
    nmContextManager(owner)->fadeInFrames = 10;
    nmContextManager(owner)->fadeOutFrames = 10;
    if (mode == FCL_ROW_MENU_ELIZABETH_MENU) {
        fclRowMenuPlayPanel(work, FCL_ROW_PANEL_MENU_BACKDROP, 0);
        fclRowMenuPlayPanel(work, 0, 0);
        fclRowMenuPlayPanel(work, 1, 0);
        fclRowMenuPlayPanel(work, FCL_ROW_PANEL_VELVET_ROOM_TITLE, 0);
        fclRowMenuPlayPanel(work, FCL_ROW_PANEL_CALENDAR, 0);
    } else {
        fclRowMenuPlayPanel(work, FCL_ROW_PANEL_MENU_BACKDROP, 0);
        fclRowMenuPlayPanel(work, 0, 0);
        fclRowMenuPlayPanel(work, 1, 0);
        fclRowMenuPlayPanel(work, FCL_ROW_PANEL_TOPIC_FRAME, 0);
        fclRowMenuPlayPanel(work, FCL_ROW_PANEL_TOPIC_TITLE, 0);
        fclRowMenuPlayPanel(work, FCL_ROW_PANEL_SCROLLBAR, 0);
    }
    return work;
}

// FUN_0040C9A0
void fclRowMenuDestroy(FclRowMenu *work)
{
    K_ASSERT(work != NULL, 0x27d2);
    fclPanelStreamDestroy(work->result);
    nmCmdListDestroy(work->task);
}

// FUN_0040CA00
u32 fclRowMenuUpdate(FclRowMenu *owner)
{
    u32 state;

    if ((state = nmCmdListUpdate(owner->task)) == NMCMD_UPDATE_CLOSED) {
        fclRowMenuPlayPanel(owner, FCL_ROW_PANEL_MENU_BACKDROP, 1);
        fclRowMenuPlayPanel(owner, 0, 1);
        fclRowMenuPlayPanel(owner, 1, 1);
        fclRowMenuPlayPanel(owner, FCL_ROW_PANEL_TOPIC_FRAME, 1);
        fclRowMenuPlayPanel(owner, FCL_ROW_PANEL_TOPIC_TITLE, 1);
        fclRowMenuPlayPanel(owner, FCL_ROW_PANEL_SCROLLBAR, 1);
    }
    return state;
}

/* Draw the row menu.
 * Draws the list context (nmCmdListDraw) and runs the panel stream draw fclPanelStreamForEach twice with fclRowMenuDrawRows. */
// FUN_0040CAD0
void fclRowMenuDraw(FclRowMenu *work)
{
  FclShopListOwner *owner;
  FclShopListLink *link;
  FclShopListLink *selected;
  FclShopPosMeta *meta;
  int count;
  FclShopDrawRecord record;

  count = 0;
  owner = work->task;
  nmCmdListDraw(owner);
  link = nmContextManager(owner)->topNode;
  selected = owner->list.cursor;
  while (link != 0) {
    if (link != selected) {
      meta = (FclShopPosMeta *)((FclShopListMeta *)link->obj)->data;
      memset(&record,0,0x18);
      record.x = ((FclShopPosMeta *)(link->obj))->x;
      record.y = ((FclShopPosMeta *)(link->obj))->y;
      record.alpha = (u16)nmContextManager(owner)->alpha;
      record.owner = owner;
      record.link = link;
      fclPanelStreamForEach(meta->result,fclRowMenuDrawRows,&record);
    }
    link = link->next;
    count = count + 1;
    if (count >= nmContextManager(owner)->visibleRows) {
      break;
    }
  }
  meta = (FclShopPosMeta *)((FclShopListMeta *)selected->obj)->data;
  memset(&record,0,0x18);
  record.flags = record.flags | FCL_DRAW_ROW_SELECTED;
  record.x = ((FclShopPosMeta *)(selected->obj))->x;
  record.y = ((FclShopPosMeta *)(selected->obj))->y;
  record.alpha = (u16)nmContextManager(owner)->alpha;
  record.owner = owner;
  record.link = selected;
  fclPanelStreamForEach(meta->result,fclRowMenuDrawRows,&record);
}

/* Draw the rows and panel of the row menu.
 * Draws the menu panel: about 15 sprites, two names (frFontDrawText), the calendar header (fclShopDrawCalendarHeader) and the rows'
 * frame sprites. */
// FUN_0040CC30
void fclRowMenuDrawRows(FclPanelStream* stream, void* payload, void* context)
{
    FclShopSpriteNode * sprite = payload;
    FclShopDrawRecord * draw = context;
    s32 x;
    s32 y;
    s32 alpha;
    s16 selected;
    NmContext *owner;
    NmManager *list;
    FclRowMenu *work;

    selected = 0;
    x = draw->x + sprite->x;
    y = draw->y + sprite->y;
    alpha = (s16)draw->alpha * sprite->alpha / 255;
    if (alpha == 0) {
        return;
    }
    if ((draw->flags & FCL_DRAW_ROW_SELECTED) != 0) {
        selected = 1;
    }
    owner = draw->owner;
    list = owner->work;
    work = list->work;
    switch (sprite->type) {
    case 0: {
        switch (work->mode) {
        case FCL_ROW_MENU_ELIZABETH_TOPICS:
        case FCL_ROW_MENU_ELIZABETH_MENU:
            fclDrawPackSprite(x, y, 0.0f, alpha, 0x14, selected);
            fclDrawPackSprite(x, y, 0.0f, alpha, 0x15, selected);
            break;
        case FCL_ROW_MENU_VELVET_TOPICS:
            fclDrawPackSprite(x, y, 0.0f, alpha, 0x58, selected);
            fclDrawPackSprite(x, y, 0.0f, alpha, 0x59, selected);
            break;
        }

        {
            FclShopNameFont nameFonts[2] = {{6}, {5}};
            FclShopGatedNode *entry;
            FclRowMenu *current;
            current = nmContextManager(draw->owner)->work;
            entry = (FclShopGatedNode *)nmNodeObject(draw->link)->params[1];
            if ((entry->flags & 1) != 0) {
                f32 opacity = (f32)alpha;
                opacity *= 0.5f;
                alpha = (s32)opacity;
            }
            switch (current->mode) {
            case FCL_ROW_MENU_ELIZABETH_TOPICS:
            case FCL_ROW_MENU_ELIZABETH_MENU:
                frFontDrawText(x + 0x40, y + 0x61, 0.0f, alpha | 0xffffff00U,
                            nameFonts[selected].palette, 1, entry->row->name, FRFONT_ALIGN_MIDDLE, 0);
                return;
            case FCL_ROW_MENU_VELVET_TOPICS:
                frFontDrawText(x + 0x40, y + 0x57, 0.0f, alpha | 0xffffff00U,
                            nameFonts[selected].palette, 1, entry->row->name, FRFONT_ALIGN_MIDDLE, 0);
                return;
            }
        }
        break;
    }
    case 1: {
        FclPanelNode *anchor = fclPanelStreamFind(stream, 0);
        if (anchor != NULL) {
            FclRowMenu *current;
            s32 anchorX;
            s32 anchorY;
            anchorY = y + anchor->current_y;
            anchorX = x + anchor->current_x;
            current = nmContextManager(draw->owner)->work;
            switch (current->mode) {
            case FCL_ROW_MENU_ELIZABETH_TOPICS:
            case FCL_ROW_MENU_ELIZABETH_MENU:
                fclDrawPackSprite(anchorX, anchorY, 0.0f, alpha, 0x16, 0);
                fclDrawPackSprite(anchorX, anchorY, 0.0f, alpha, 0x17, 0);
                return;
            case FCL_ROW_MENU_VELVET_TOPICS:
                fclDrawPackSprite(anchorX, anchorY, 0.0f, alpha, 0x5d, 0);
                fclDrawPackSprite(anchorX, anchorY, 0.0f, alpha, 0x5e, 0);
                return;
            }
        }
        break;
    }
    case FCL_ROW_PANEL_TOPIC_FRAME:
        switch (work->mode) {
        case FCL_ROW_MENU_ELIZABETH_TOPICS:
            fclDrawPackSprite(x, y, 2.0f, alpha, 0x12, 0);
            return;
        case FCL_ROW_MENU_VELVET_TOPICS:
            fclDrawPackSprite(x, y, 2.0f, alpha, 0x54, 0);
            fclDrawPackSprite(x, y, 0.0f, alpha, 0x55, 0);
            return;
        }
        break;
    case FCL_ROW_PANEL_TOPIC_TITLE:
        switch (work->mode) {
        case FCL_ROW_MENU_ELIZABETH_TOPICS:
            fclDrawPackSprite(x, y, 0.0f, alpha, 0x13, 0);
            return;
        case FCL_ROW_MENU_VELVET_TOPICS:
            fclDrawPackSprite(x, y, 1.0f, alpha, 0x56, 0);
            return;
        }
        break;
    case FCL_ROW_PANEL_VELVET_ROOM_TITLE:
        fclDrawPackSprite(x, y, 1.0f, alpha, 2, 0);
        return;
    case FCL_ROW_PANEL_MENU_BACKDROP:
        if (work->mode == FCL_ROW_MENU_VELVET_TOPICS) {
            return;
        }
        fclDrawPackSprite(x, y, 10.0f, alpha, 1, 0);
        return;
    case FCL_ROW_PANEL_CALENDAR:
        fclShopDrawCalendarHeader(x, y, alpha);
        return;
    case FCL_ROW_PANEL_SCROLLBAR:
        if (work->mode == FCL_ROW_MENU_VELVET_TOPICS) {
            if (owner->list.count >= (u32)list->visibleRows) {
                s32 progress = list->scroll.topPos;
                fclDrawPackSpriteEx(x, y, 0.0f, alpha, 0x5a, 0, 0, 0, 0.0f, 1.0f, 1.0f);
                fclDrawPackSpriteEx(x, y, 0.0f, alpha, 0x5b, 0, 0, 0, 0.0f, 1.0f, 1.0f);
                fclDrawPackSpriteEx(x + 0x176, y + 0x54 + progress * 124 / 65535, 0.0f,
                             alpha, 0x5c, 0, 0, 0, 0.0f, 1.0f, 1.0f);
                return;
            }
        } else if (owner->list.count >= (u32)list->visibleRows) {
            s32 progress = list->scroll.topPos;
            fclDrawPackSpriteEx(x, y, 0.0f, alpha, 0x18, 0, 0, 0, 0.0f, 1.0f, 1.0f);
            fclDrawPackSpriteEx(x, y, 0.0f, alpha, 0x19, 0, 0, 0, 0.0f, 1.0f, 1.0f);
            fclDrawPackSpriteEx(x + 0x176, y + 0x54 + progress * 124 / 65535, 0.0f,
                         alpha, 0x1a, 0, 0, 0, 0.0f, 1.0f, 1.0f);
        }
        break;
    }
}

// FUN_0040D330
void fclRowMenuUpdateCallback(void* context)
{
    FclShopListOwner * owner = context;
    FclRowMenu *work = nmContextManager(owner)->work;
    FclShopListLink *link;

    fclPanelStreamUpdate(work->result);
    for (link = owner->list.head; link != NULL; link = link->next) {
        FclShopGatedNode *data = ((FclShopListMeta *)link->obj)->data;

        fclPanelStreamUpdate(data->result);
    }
    fclRowMenuPlayPanel(work, 1, 1);
}

// FUN_0040D3B0
void fclRowMenuDrawPanelCallback(s32 x, s32 y, u32 alpha, void* context)
{
    FclShopListOwner * owner = context;
    FclShopDrawRecord record;
    FclRowMenu *work = nmContextManager(owner)->work;

    record.x = x;
    record.y = y;
    record.alpha = alpha;
    record.owner = owner;
    record.link = 0;
    fclPanelStreamForEach(work->result, fclRowMenuDrawRows, &record);
}

// Provisional name: the panel ids 0..7 the function starts are unnamed numbers
// FUN_0040D400
void fclRowMenuDrawItemCallback(s32 x, s32 y, u32 alpha, void* context, void* node)
{
  return;
}

/* Script command: open the facility (shop or fusion) given by script parameter 0.
 * Reads script parameter 0 into gFclScriptShopMode (0..6, 8: fclShopStart(mode) opens the shop sequence; 7:
 * fclCombineStart opens the Velvet Room fusion; anything else sets -1) and returns 1.
 * One caller: DATA.CVM FIELD/PACK/F005_001.PAC, f005.bf, comu_velvet_room (proc 26). PUSHS 7; COMM 42
 * enters fusion. Menu item ID 1 selects Normal (spread 0), not the recipe browser. */
// FUN_0040D410
u32 fclShopScriptOpen(void)
{
    u32 mode;

    mode = scrGetIntPara(0);
    gFclScriptShopMode = mode;
    switch (mode) {
    case FCL_SHOP_POLICE_BOX:
    case FCL_SHOP_BE_BLUE_V:
    case FCL_SHOP_PHARMACY:
    case FCL_SHOP_SCHOOL_STORE:
    case FCL_SHOP_ANTIQUES:
    case FCL_SHOP_SOUVENIR:
    case FCL_SHOP_LOT:
    case FCL_SHOP_ELIZABETH:
        fclShopStart(mode);
        break;
    case FCL_SHOP_VELVET_ROOM:
        fclCombineStart();
        break;
    default:
        gFclScriptShopMode = 0xffffffff;
    }
    return 1;
}

/* Script command: wait until the opened facility has been closed.
 * Returns 0 until the command timer reaches 4, then polls fclShopScriptWaitCheck() (shops) or fclCombineScriptWaitCheck() (fusion) by
 * gFclScriptShopMode: 1 once the facility closed. */
// FUN_0040D490
u32 fclShopScriptWait(void)
{
    s32 result;

    result = scrGetCmdTimer();
    if (result < 4) {
        return 0;
    }
    switch (gFclScriptShopMode) {
    case FCL_SHOP_POLICE_BOX:
    case FCL_SHOP_BE_BLUE_V:
    case FCL_SHOP_PHARMACY:
    case FCL_SHOP_SCHOOL_STORE:
    case FCL_SHOP_ANTIQUES:
    case FCL_SHOP_SOUVENIR:
    case FCL_SHOP_LOT:
    case FCL_SHOP_ELIZABETH:
        result = fclShopScriptWaitCheck();
        if (result == 0) {
            return 1;
        }
        break;
    case FCL_SHOP_VELVET_ROOM:
        result = fclCombineScriptWaitCheck();
        if (result == 0) {
            return 1;
        }
        break;
    default:
        gFclScriptShopMode = 0xffffffff;
    }
    return 0;
}

/* Script command 44: destroy the facility selected by the last open command, using fusion for mode 7 and shops for
 * modes 0-6 and 8. Set unknown modes to -1 and return 1 without waiting. */
// Provisional name: which retail script command calls it is not isolated
// FUN_0040D540
u32 fclShopScriptClose(void)



{

  switch(gFclScriptShopMode) {

  case FCL_SHOP_POLICE_BOX:

  case FCL_SHOP_BE_BLUE_V:

  case FCL_SHOP_PHARMACY:

  case FCL_SHOP_SCHOOL_STORE:

  case FCL_SHOP_ANTIQUES:

  case FCL_SHOP_SOUVENIR:

  case FCL_SHOP_LOT:

  case FCL_SHOP_ELIZABETH:

    fclShopDestroy();

    break;

  case FCL_SHOP_VELVET_ROOM:

    fclCombineDestroy();

    break;

  default:

    gFclScriptShopMode = 0xffffffff;

  }

  return 1;

}

// Provisional name: whether this primitive belongs to the fcl module (fclDraw / fclSpritePack) or to shared UI code is not settled
// FUN_0040D5B0


void fclDrawFilledRect(int x,int y,int width,int height,u32 color)



{


  fclDrawRect(x,y,0.0f,width,height,color);


  return;
}

// FUN_0040D5E0


void fclDrawRect(int x,int y,float depth,int width,int height,u32 color)



{


  fclDrawTexturedRect(x,y,depth,width,height,color,0);


  return;
}

// FUN_0040D610


void fclDrawTexturedRect(int x,int y,float depth,int width,int height,u32 color,s32 texture)



{


  fclDrawQuad(x,y,depth,width,height,color,texture,0);


  return;
}






































/* Emit the 2D quad behind the rectangle draw helpers.
 * Sets the RenderWare 2D state and emits the quad (RpSkyRenderStateSet, kwlnGetMainCamera). */
// FUN_0040D640
void fclDrawQuad(int x, int y, float depth, int width, int height, u32 color, s32 mode, s32 texture)
{
    /* Retail leaves a 0x40-byte frame gap above the four strip vertices, as in btlMainDrawColorOverlay (0029e4b0). */
    RwIm2DVertex vertices[5];
    u32 red;
    u32 green;
    u32 blue;
    u32 alpha;
    f32 z;
    f32 recipZ;

    if (mode == 0) {
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void *)0x44);
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void *)0x717fb);
        RwRenderStateSet(6, 1);
        RwRenderStateSet(8, 1);
        RwRenderStateSet(7, 2);
        RwRenderStateSet(9, 2);
        RwRenderStateSet(0xc, 1);
        RwRenderStateSet(0xe, 0);
        RwRenderStateSet(0x14, 2);
        RwRenderStateSet(1, 0);
    }
    red = (color >> 24) & 0xff;
    green = (color >> 16) & 0xff;
    blue = (color >> 8) & 0xff;
    alpha = color & 0xff;
    z = RwIm2DGetNearScreenZ() - depth;
    if (texture != 0) {
        RwRenderStateSet(1, texture);
        recipZ = 1.0f / kwlnGetMainCamera()->farPlane;
        vertices[0].u.els.recipZ = recipZ;
        vertices[0].u.els.u = 0.0f;
        vertices[0].u.els.v = 0.0f;
        vertices[1].u.els.recipZ = recipZ;
        vertices[1].u.els.u = 0.0f;
        vertices[1].u.els.v = 1.0f;
        vertices[2].u.els.recipZ = recipZ;
        vertices[2].u.els.u = 1.0f;
        vertices[2].u.els.v = 0.0f;
        vertices[3].u.els.recipZ = recipZ;
        vertices[3].u.els.u = 1.0f;
        vertices[3].u.els.v = 1.0f;
    }
    vertices[0].u.els.scrVertex.x = (f32)x;
    vertices[0].u.els.scrVertex.y = (f32)y;
    vertices[0].u.els.scrVertex.z = z;
    vertices[0].u.els.color.r = (f32)red;
    vertices[0].u.els.color.g = (f32)green;
    vertices[0].u.els.color.b = (f32)blue;
    vertices[0].u.els.color.a = (f32)alpha;
    vertices[1].u.els.scrVertex.x = (f32)x;
    vertices[1].u.els.scrVertex.y = (f32)(y + height);
    vertices[1].u.els.scrVertex.z = z;
    vertices[1].u.els.color.r = (f32)red;
    vertices[1].u.els.color.g = (f32)green;
    vertices[1].u.els.color.b = (f32)blue;
    vertices[1].u.els.color.a = (f32)alpha;
    vertices[2].u.els.scrVertex.x = (f32)(x + width);
    vertices[2].u.els.scrVertex.y = (f32)y;
    vertices[2].u.els.scrVertex.z = z;
    vertices[2].u.els.color.r = (f32)red;
    vertices[2].u.els.color.g = (f32)green;
    vertices[2].u.els.color.b = (f32)blue;
    vertices[2].u.els.color.a = (f32)alpha;
    vertices[3].u.els.scrVertex.x = (f32)(x + width);
    vertices[3].u.els.scrVertex.y = (f32)(y + height);
    vertices[3].u.els.scrVertex.z = z;
    vertices[3].u.els.color.r = (f32)red;
    vertices[3].u.els.color.g = (f32)green;
    vertices[3].u.els.color.b = (f32)blue;
    vertices[3].u.els.color.a = (f32)alpha;
    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, vertices, 4);
    RwRenderStateSet(1, 0);
}




























static inline void fclShopSetVertexColor(RwIm2DVertex *vertex, u32 red, u32 green, u32 blue, u32 alpha)
{
    vertex->u.els.color.r = red;
    vertex->u.els.color.g = green;
    vertex->u.els.color.b = blue;
    vertex->u.els.color.a = alpha;
}

/* measured: 0040DCC0 nd 900 -> 0; keep the angle product separate from the quarter-turn sum. */
#pragma push
#pragma opt_propagation off
/* Draw a coloured triangle (cursor arrow).
 * Builds three RwIm2DVertex around (x, y) at radii firstRadius / secondRadius / thirdRadius turned by angleDegrees,
 * with the colour, and draws them (render state set unless preserveState). */
// FUN_0040DCC0
void fclDrawTriangle(s32 x, s32 y, f32 depth, s32 firstRadius, s32 secondRadius, s32 thirdRadius,
                  u32 color, s32 angleDegrees, s32 preserveState)
{
    RwIm2DVertex vertices[3];
    u32 red;
    u32 green;
    u32 blue;
    u32 alpha;
    f32 screenZ;

    if (preserveState == 0) {
        RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void *)SCE_GS_SET_ALPHA(0, 1, 0, 1, 0));
        RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void *)SCE_GS_SET_TEST(1, 5, 127, 1, 0, 0, 1, 3));
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, TRUE);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, TRUE);
        RwRenderStateSet(rwRENDERSTATESHADEMODE, rwSHADEMODEGOURAUD);
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, rwFILTERLINEAR);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, TRUE);
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, FALSE);
        RwRenderStateSet(rwRENDERSTATECULLMODE, rwCULLMODECULLBACK);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    }
    red = (u8)(color >> 24);
    green = (u8)(color >> 16);
    blue = (u8)(color >> 8);
    alpha = (u8)color;
    screenZ = RwIm2DGetNearScreenZ() - depth;
    {
        f32 angularOffset;
        f32 cosineOffset;
        f32 quarterTurn;
        f32 radians;
        f32 sineOffset;
        angularOffset = gDegToRad * (f32)angleDegrees;
        quarterTurn = gHalfPi;
        radians = quarterTurn + angularOffset;
        cosineOffset = (f32)firstRadius * cosf(radians);
        sineOffset = (f32)-firstRadius * sinf(radians);
        vertices[0].u.els.scrVertex.x = (f32)x + cosineOffset;
        vertices[0].u.els.scrVertex.y = (f32)y + sineOffset;
        vertices[0].u.els.scrVertex.z = screenZ;
        fclShopSetVertexColor(&vertices[0], red, green, blue, alpha);
    }
    {
        f32 angularOffset = gDegToRad * (f32)(angleDegrees + 120);
        f32 quarterTurn = gHalfPi;
        f32 radians = quarterTurn + angularOffset;
        f32 cosineOffset = (f32)secondRadius * cosf(radians);
        f32 sineOffset = (f32)-secondRadius * sinf(radians);
        vertices[1].u.els.scrVertex.x = (f32)x + cosineOffset;
        vertices[1].u.els.scrVertex.y = (f32)y + sineOffset;
        vertices[1].u.els.scrVertex.z = screenZ;
        fclShopSetVertexColor(&vertices[1], red, green, blue, alpha);
    }
    {
        f32 angularOffset = gDegToRad * (f32)(angleDegrees - 120);
        f32 quarterTurn = gHalfPi;
        f32 radians = quarterTurn + angularOffset;
        f32 cosineOffset = (f32)thirdRadius * cosf(radians);
        f32 sineOffset = (f32)-thirdRadius * sinf(radians);
        vertices[2].u.els.scrVertex.x = (f32)x + cosineOffset;
        vertices[2].u.els.scrVertex.y = (f32)y + sineOffset;
        vertices[2].u.els.scrVertex.z = screenZ;
        fclShopSetVertexColor(&vertices[2], red, green, blue, alpha);
    }
    RwIm2DRenderPrimitive(rwPRIMTYPETRILIST, vertices, 3);
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
}
#pragma opt_propagation reset
#pragma pop


/* FUSION_EXACT_PROTOS */




// FUN_0040E300
void fclSpritePackInit(const FclShopSpritePackFile *file, HCdvd *request)
{
    if (gFclSpritePack != 0) {
        fclSpritePackFree(gFclSpritePack);
    }
    gFclSpritePack = fclSpritePackCreate(file);
    gFclSpritePackRequest = request;
}

// FUN_0040E360


void fclSpritePackDestroy(void)



{


  fclSpritePackFree(gFclSpritePack);
  gFclSpritePack = 0;

  gFclSpritePackRequest = 0;

  return;

}



// Provisional name: whether this primitive belongs to the fcl module (fclDraw / fclSpritePack) or to shared UI code is not settled
// FUN_0040E390
u32 fclSpritePackLoadCurrent(void)
{
  return fclSpritePackLoadSets(gFclSpritePack);
}

// FUN_0040E3C0
void fclDrawPackSprite(s32 x, s32 y, f32 depth, u8 alpha, s32 entryIndex, s32 frameOffset)
{
    fclSpritePackDrawSprite(x, y, depth, alpha, entryIndex, frameOffset, gFclSpritePack);
}

// FUN_0040E3F0
void fclDrawPackSpriteEx(s32 x, s32 y, f32 depth, u8 alpha, s32 entryIndex, s32 frameOffset,
                  s32 originX, s32 originY, f32 rotation, f32 scaleX, f32 scaleY)
{
    fclSpritePackDrawSpriteEx(x, y, depth, alpha, entryIndex, frameOffset, gFclSpritePack, originX, originY, rotation, scaleX, scaleY);
}

// Provisional name: the Additive claim is not shown: campD8SetSprite(sprite, 0) only skips setting the render states (setStates = 0, the normal draw passes 1 and sets SRCALPHA/INVSRCALPHA); whether the callers have set an additive GS alpha is unproven
// FUN_0040E420
void fclDrawPackSpriteExKeepStates(s32 x, s32 y, f32 depth, s32 alpha, s32 spriteId, s32 flags,
                  s32 originX, s32 originY, f32 rotation, f32 scaleX, f32 scaleY)
{
    fclSpritePackDrawSpriteExKeepStates(x, y, depth, alpha, spriteId, flags, gFclSpritePack, originX, originY, rotation, scaleX, scaleY);
}


// FUN_0040E450
FclShopSpritePack *fclSpritePackCreate(const FclShopSpritePackFile *file)
{
    FclShopSpritePack *pack;
    s32 size;

    size = file->count * 4 + 0x14;
    pack = (FclShopSpritePack *)RwMalloc(size, 0x40000);
    memset(pack, 0, size);
    pack->file = file;
    pack->sets = pack->setStorage;
    pack->entries = file->entries;
    pack->entryCount = file->entryCount;
    pack->loaded = 0;
    return pack;
}

/* loaded counts sets queued, not rasters built. Returns 1 after queueing every set (five for the
 * pharmacy). A cache miss would queue a NULL source. campD8 keeps the source pointer and reads it in
 * campD8UpdateSpritePack from the 2D draw-begin task, so the archive bytes must stay valid until then.
 * fclShopReleaseResources frees the packs before the archive request. */
// FUN_0040E4F0
u32 fclSpritePackLoadSets(FclShopSpritePack *pack)
{
    s32 index;
    void* file;
    MaestroBlobNode* set;
    u32 fileSize;

    do {
        index = pack->loaded;
        file = H_Cdvd_CacheFindFile(pack->file->name[index], &fileSize);
        set = campD8LoadSpritePackFromMemory(file);
        pack->sets[index] = set;
        index = pack->loaded;
        pack->loaded = index + 1;
    } while (index + 1 < pack->file->count);
    return 1;
}

// FUN_0040E580
void fclSpritePackFree(FclShopSpritePack *pack)
{
    s32 i;

    if (pack != 0) {
        for (i = 0; i < pack->file->count; i++) {
            campD8FreeSpritePack(pack->sets[i]);
        }
        RwFree(pack);
    }
}

// FUN_0040E610
u32 fclSpritePackDrawSprite(int x, int y, float depth, u8 alpha, int entryIndex, int frameOffset, FclShopSpritePack* pack)
{
  const FclShopSpritePackEntry* entry;
  MaestroRenderNode* sprite;

  entry = &pack->entries[entryIndex];
  sprite = campD8MakeSprite(NULL, pack->sets[entry->setIndex], entry->frame + frameOffset);
  sprite->x = (float)(x + entry->offsetX);
  sprite->y = (float)(y + entry->offsetY);
  sprite->depth = depth;
  sprite->alphaLoss = 0xff - alpha;
  campD8SetSprite(sprite, 1);
  campD8SubmitSprite(sprite);
  return 0;
}


#pragma push
/* Removing this worsens fclSpritePackDrawSpriteEx (nd14 -> nd76) - measured W161. */
#pragma opt_rebuildconditionals off
// Confirmed b210 floor: +276/+368 only reverse commutative mul.s operands;
// +308..+352 and +400..+444 select $v0 here versus $v1 in retail.
// FUN_0040E710
u32 fclSpritePackDrawSpriteEx(int x, int y, float depth, u8 alpha, int entryIndex, int frameOffset, FclShopSpritePack* pack, int pivotX, int pivotY, float angle, float scaleX, float scaleY)
{
  const FclShopSpritePackEntry* entry;
  MaestroRenderNode* sprite;

  entry = &pack->entries[entryIndex];
  sprite = campD8MakeSprite(NULL, pack->sets[entry->setIndex], entry->frame + frameOffset);
  sprite->x = (float)entry->offsetX * scaleX + (float)x;
  sprite->y = (float)entry->offsetY * scaleY + (float)y;
  sprite->depth = depth;
  sprite->alphaLoss = 0xff - alpha;
  sprite->pivotX = pivotX;
  sprite->pivotY = pivotY;
  sprite->angle = angle;
  sprite->xScale = (u16)(4096.0f * scaleX);
  sprite->yScale = (u16)(4096.0f * scaleY);
  campD8SetSprite(sprite, 1);
  campD8SubmitSprite(sprite);
  return 0;
}
#pragma opt_loop_invariants off
#pragma pop

// Provisional name: the Additive claim is not shown: setStates = 0 skips the render-state setup of campD8SetSprite
// FUN_0040E930
u32 fclSpritePackDrawSpriteExKeepStates(int x, int y, float depth, int alpha, int entryIndex, int frameOffset, FclShopSpritePack* pack, int pivotX, int pivotY, float angle, float scaleX, float scaleY)
{
  const FclShopSpritePackEntry* entry;
  MaestroRenderNode* sprite;

  entry = &pack->entries[entryIndex];
  sprite = campD8MakeSprite(NULL, pack->sets[entry->setIndex], entry->frame + frameOffset);
  sprite->x = (float)entry->offsetX * scaleX + (float)x;
  sprite->y = (float)entry->offsetY * scaleY + (float)y;
  sprite->depth = depth;
  sprite->alphaLoss = 0xff - (alpha & 0xff);
  sprite->pivotX = pivotX;
  sprite->pivotY = pivotY;
  sprite->angle = angle;
  sprite->xScale = (u16)(4096.0f * scaleX);
  sprite->yScale = (u16)(4096.0f * scaleY);
  campD8SetSprite(sprite, 0);
  campD8SubmitSprite(sprite);
  return 0;
}

/* fclDrawNumber and fclDrawNumberColor pass the per-style digit advance {16, 13, 13, 15, 15} as pixel
 * spacing, not a caption palette. Style 1 uses camp/font/i_font02a.spr at spacing 13; the digit value
 * selects the sprite record. Flag masks: 1 right-aligns, 2 centers, 8 adds thousands separators (9 = right
 * + grouping). */
// FUN_0040EB50
s32 fclDrawNumber(s32 x, s32 y, f32 depth, u8 color, s32 font, const void *text, s32 flags)
{
    u32 digitSpacing[5] = { 16, 13, 13, 15, 15 };

    return fclDrawNumberWithGlyphCallback(x, y, depth, (color & 0xff) | 0xffffff00, font, text, flags,
                        digitSpacing[font], fclDrawSpriteDrawNumberGlyph);
}

// FUN_0040EBC0
s32 fclDrawNumberColor(s32 x, s32 y, f32 depth, s32 color, s32 font, const void *text, s32 flags)
{
    u32 digitSpacing[5] = { 16, 13, 13, 15, 15 };

    return fclDrawNumberWithGlyphCallback(x, y, depth, color, font, text, flags, digitSpacing[font], fclDrawSpriteDrawNumberGlyph);
}

// FUN_0040EC20
s32 fclDrawNumberWithGlyphCallback(s32 x, s32 y, f32 depth, u32 color, s32 palette, const char* text, u32 flags,
                 s32 spacing, FclShopFontCallback callback)
{
    return fclDrawSpriteDrawNumberText(x, y, depth, color, palette, text, flags, spacing, callback, 0);
}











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

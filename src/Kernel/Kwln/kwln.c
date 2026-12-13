#include "Kernel/Kwln/kwln.h"
#include "Event/mt_misc.h"
#include "Main/datAuxData.h"
#include "include_asm.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Kernel/Kwln/kwlnRoot.h"
#include "Kernel/h_memcard.h"
#include "Kernel/h_malloc.h"
#include "rw/rpworld.h"
#include "rw/rprandom.h"
#include "sce/eekernel.h"
#include "sce/eeregs.h"
#include "sce/sifdev.h"
#include "sce/sifrpc.h"
#include "sce/libcdvd.h"
#include "h_pad.h"
#include "h_chrdsp.h"
#include "temporary.h"
#include "Main/g_data.h"
#include "Main/Battle/Data/datEquipment.h"
#include "Main/admini.h"
#include "Main/Battle/Panel/bs_root.h"
#include "Kosaka/Field/k_field.h"
#include "Kosaka/Field/k_fldFilter.h"
#include "Kosaka/k_data.h"
#include "Yajima/y_misc.h"
#include "h_cdvd.h"
#include "h_dbprt.h"
#include "h_fade.h"
#include "Main/Battle/Result/br_data.h"
#include "Camp/h_camp.h"
#include "Main/Battle/Result/br_friend.h"
#include "Main/Social/sfl_cursor.h"
#include "Graphics/Model/mdlEffectCallees.h"
#include "h_sndcom.h"
#include "Graphics/primitive.h"
#include "Main/Battle/Data/datPersona.h"
#include "rwEngineCalls.h"
#include "sceCalls.h"
#include "Kosaka/Field/k_shadow.h"
#include "pcId.h"
#include "datCalendar.h"
#include "g_flags.h"
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */
void kwlnPrintStreamErrorViaPrintf(void* unused, char* value);

#undef preservedFlagIds
#undef preservedFlagValues
#undef preservedFlags


#define KWLN_COMMON_RENDERSTATES (rwRENDERSTATEFOGDENSITY + 1)

#define LOAD_IOP_MODULE(fileName, args, argp)                   \
    do                                                          \
    {                                                           \
    } while (sceSifLoadModule((fileName), (args), (argp)) < 0);

static RwRGBA sClearColor;         // 007ce128
static RwRGBA sFieldBaseClearColor; // 007ce124
static u32 sFlags;                 // 007ce120
u32 gT0CountVal;                   // 007ce0fc. Current value of T0_COUNT reg
u8 gFogAlpha;                      // 007ce0e4
u8 gFogGreen;                      // 007ce0e0
u8 gFogBlue;                       // 007ce0dc
u8 gFogRed;                        // 007ce0d8
u32 gFogEnabled;                   // 007ce0d4
static KwlnTask* sRootTask;        // 007ce0d0
u32 gCurrWorldIdx;                 // 007ce0cc. always 0
static s32 sMainThreadId;          // 007ce0c8
static RwCamera* sMainCamera;      // 007ce0c0
static RpLight* sSecondaryLight;    // 007ce0b0
static RpLight* sDirectionalLight; // 007ce0ac
static RpLight* sAmbientLight;     // 007ce0a8
static RpWorld* sWorlds[2];        // 007ce0a0. Only the first index is used
static u64 sT0Count64;             // 007ce098

// a lot of them are probably temporary here
f32 g18deg = 3.14159274 / 10;               // 007caf00
f32 gRadToDegFactor = 180.0f / 3.14159274;  // 007caea8
f32 gPI = 3.14159274;                       // 007cae58
f32 gFloat0p7 = 0.7f;                   // 007cadd0. 0.69999999f
f32 gRadToDegFactor2 = 180.0f / 3.14159274;
f32 gAspectRatio = 4.0f / 3.0f;             // 007cad1c

u32 sPushedRenderStates[KWLN_COMMON_RENDERSTATES]; // 00847eb0
typedef struct KwlnPluginRegistration
{
    void* pluginData;
    u32 parentPluginId;
    u32 pluginSize;
    u32 basePluginId;
    void* callback;
} KwlnPluginRegistration;
#define KWLN_REGISTER(reg, data, parent, size, base) \
    do \
    { \
        (reg).pluginData = (void*)(data); \
        (reg).pluginSize = (size); \
        (reg).basePluginId = (base); \
        (reg).parentPluginId = (parent); \
        (reg).callback = NULL; \
        func_0046a830(&(reg)); \
    } while (0)

typedef struct KwlnWorldBounds
{
    RwV3d maximum;
    RwV3d minimum;
} KwlnWorldBounds;
typedef struct KwlnRendererLocals
{
    KwlnCameraView cameraView;
    RwVideoMode videoMode;
    u32 pad_0028[2];
    KwlnWorldBounds bounds;
} KwlnRendererLocals;

typedef void* (*KwlnAllocateFunc)(u32 size, u32 hint);
/* RenderWare's scratch buffer/count (0x0095f57c/0x0095f580) are in the
 * zero-filled tail of retail's flattened LOAD, outside the signed 16-bit
 * small-data window around .reginfo's _gp (0x007d2cf0). Use .bss here. */
extern s32* gTriangulationIndexScratch __attribute__((section(".bss")));
extern u32 gTriangulationIndexScratchWords __attribute__((section(".bss")));

#define KWLN_U32_AT(address) (*(u32*)(address))
/* Video-mode block the movie subsystem is initialised with (0x00847f30, 0x20 bytes). */
typedef struct KwlnVideoMode
{
    f32 vfreq;   // 0x00. MWSFD_INIT_PRM.vfreq, the video refresh rate (59.94 from the ELF table next to gAspectRatio)
    u32 x04;   // 0x04. Set to 1 before the subsystem starts // Provisional name: same constant as adjacent nfrm_pool but separate field
    u32 nfrm_pool;   // 0x08. Set to 1 before the subsystem starts
    u32 x0c;   // 0x0c // Provisional name: zero initialization and copy do not establish the CRI option
    u8 unused0010[0x10]; // 0x10. x10..x1c of the record: no code touches them (bss zero)
} KwlnVideoMode;
extern KwlnVideoMode gKwlnVideoMode;

#define KWLN_F32_AT(address) (*(f32*)(address))
#define KWLN_LIGHT_AT(address) (*(RpLight* *)(address))
extern void* sImageFormatBmp;
extern void* sImageFormatTmx;
extern const RwRGBAReal sKwlnAmbientLightColor;
extern const RwV3d gRotationAxisX;
extern const RwV3d gRotationAxisY;
extern const RwRGBAReal sKwlnPrimaryDirectionalLightColor;
extern const RwRGBAReal sKwlnSecondaryDirectionalLightColor;
extern void* gKwlnUnusedRwGlobals; /* write-only: kwlnUpdate stores &rwGlobals when the timer-reprogram flag (0x7cc134) is set, nothing reads it */
extern u8 kKwlnPluginData00[];
extern u8 kKwlnPluginData01[];
extern u8 kKwlnPluginData02[];
extern u8 kKwlnPluginData03[];
extern u8 kKwlnPluginData04[];
extern u8 kKwlnPluginData05[];
extern u8 kKwlnPluginData06[];
extern u8 kKwlnPluginData07[];
extern u8 kKwlnPluginData08[];
extern u8 kKwlnPluginData09[];
extern u8 kKwlnPluginData10[];
extern u8 kKwlnPluginData11[];
extern u8 kKwlnPluginData12[];
extern u8 kKwlnPluginData13[];
extern u8 kKwlnPluginData14[];
extern u8 kKwlnPluginData15[];
extern u8 kKwlnPluginData16[];
extern u8 kKwlnPluginData17[];
extern u8 kKwlnPluginData18[];
extern u8 kKwlnPluginData19[];
extern u8 kKwlnPluginData20[];
extern u8 kKwlnPluginData21[];
extern u8 kKwlnPluginData22[];
extern u8 kKwlnPluginData23[];
extern u8 kKwlnPluginData24[];
extern u8 kKwlnPluginData25[];
extern u8 kKwlnPluginData26[];
extern u8 kKwlnPluginData27[];
extern u8 kKwlnPluginData28[];
extern u8 kKwlnPluginData29[];
extern u8 kKwlnPluginData30[];
extern u8 kKwlnPluginData31[];
extern u8 kKwlnPluginData32[];
typedef struct KwlnRofsInitParams
{
    s32 slotCount;       // 0x00, 0x3c bytes per slot
    s32 groupCount;      // 0x04
    s32 entriesPerGroup; // 0x08, 0x30 bytes per entry
    void* work;          // 0x0c
} KwlnRofsInitParams;
typedef char KwlnRofsInitParamsSizeCheck[(sizeof(KwlnRofsInitParams) == 0x10) ? 1 : -1];
typedef struct KwlnAdxInitParams
{
    const char* root;   // 0x00
    s32 readModeEx;     // 0x04, fourth dvCiSetRdMode argument
    s32 retryCount;     // 0x08
    s32 speed;          // 0x0c
    s32 dataPattern;    // 0x10
} KwlnAdxInitParams;
typedef char KwlnAdxInitParamsSizeCheck[(sizeof(KwlnAdxInitParams) == 0x14) ? 1 : -1];
extern KwlnRofsInitParams gKwlnRofsInitParams;
extern KwlnAdxInitParams gKwlnAdxInitParams;
extern u8 gKwlnRofsWork[];
extern const void gCvmDirectoryDataVol[];
extern const void gCvmDirectoryDataBgm[];
extern const void gCvmDirectoryDataBtl[];
extern u32 sNewCycleCarryOverFlagIds[]; // 005e4f60
extern const u16 sInitialPersonaIdsScenario[];
extern const u16 sInitialPersonaIdsJourney[]; // 005e4f20

u32 datGetNewGameCycle(void);
u32 datPersonaGetStockCapacityTier(void);
extern void func_00505e48(const char* message, ...);
void func_00540ea8(void);
void datInitDefaultOptions(void);
void datClearAuxData(void);
void datPersonaClearHeroName(void);
void datClearPartySavedEquipments(void);
void datClearSocialLinkDates(void);
void datClearCharIdBits(void);
void datClearKnownAffinityBits(void);
void datClearShopDelivery(void);
void datClearRequestSlots(void);
void datInitShopStockHistory(void);
void K_FldEvent_ClearFieldGlobals(void);
void func_004ac860(u32 size, u32 alignment);
RwCamera* kwlnCameraCreate(u32 width, u32 height, u32 createZBuffer);
void func_0045f7d0(void);
void func_004661b0(void);
void func_00468c50(void);
void func_0046a530(void);
void func_0046a750(u32 count);
void func_0046a830(KwlnPluginRegistration* registration);
void func_00473590(void);
void func_00488fe0(void);
void func_0048a1a0(void);
void func_0048dcf0(void);
void func_0048f030(void);
void func_00494760(void* object);
void* func_004947c0(u32 type);
void func_0049a980(void);
RpWorld* func_0049a400(const KwlnWorldBounds* bounds);
void func_004a9f20(f32 x, f32 y, f32 z, f32 w);
void func_004aa390(f32 nearPlane);
void func_004aa550(RwCamera* camera);
void func_004b6350(void);
void func_004b6640(void);
void RpUVAnimPluginAttach(void);
void func_004c4c00(u32 value);
void func_004c7cf0(s32 value);
void func_004ca600(u32 value);
void func_004ca640(void);
void func_004ca700(u32* output);
s32 func_004ccd50(void** output, void* callback, void* cleanup);
void func_004d6ab0(u32 size, u32 alignment, u32 flags);
void func_004d82a0(u32 value);
void func_004d8300(u32 value);
void func_004d8310(u32 value);
u32 func_004f1e10(void);
void func_004f8e10(void);
void cvFs_init_wrapper(u32 value);
s32 cvFs_open_add_volume_wrapper(void* output, const void* data, u32 value);
void func_0053b4f8(void* output);
void ADXT_Init(void);
void func_00540570(void* callback, void* userData);
void func_00540588(u32 value);
void func_005417e0(u32 width, u32 height);
void func_00547668(void* data);
void func_0054cfe8(void);
void func_00567820(void* data);
void func_00569f60(u32 unused, u32 option, u32 enabled);
void func_0057f768(void* data);
void H_Cdvd_InitFileSystems(void);
void H_Snd_Init(void);
void H_Snd_Update(void);
void hsfdAsyncSuspendWorker(void);
void hsfdAsyncInit(void);
void H_SndCom_Init(void);
void H_SndCom_UpdateBankSlots(void);
void h_perefect2ClearCampResources(void);
void H_Maestro_LoadCampFontSprites(void);
void K_Data_LoadFukaScript(void);
void K_Data_StartSoundStreamLoad(void);
void K_FldUnit_LoadEnemyTable(void);
void K_FldCamera_LoadOpmap(void);
void K_Support_LoadFieldIconTextures(void);
void K_VPad_CaptureScreenshotToHost(void);
void h_permixefcLoadPartyPanelResources(void);
void h_permixefcLoadAreaPanelResource(void);
void AfPackCreateAfterEffectRenderTask(void);
void gcmBuildTileIndices(void);
void btlBootInit(void);
void mdlClearListTails(void);
void mdlEffectInit(void);
void fmGslContBootInitMessageSystems(void);
void MT_SceneFunc_LoadIconEffects(void);
void Comu_LoadTableBinFile(void);
void func_004ba2a0(void);
void func_004bad50(void);
void kwlnPrintStreamError(void* unused, char* value);
void datAllocHeroEquipmentBag(void);
void func_004fa4b8(void* callback);
s32 kwlnVblankHandler(void);

/* Initialises a new game: resets every party unit, persona, equipment and item, clears flags, aux data and the
 * calendar to the start of the selected scenario (Journey: day 2 / Souchou time, The Answer: day 0x168 / early
 * morning, level 20), gives the starting equipment and re-initialises the field, shop and social-link state; keeps
 * the option flags when gCampKeepOptionFlags is set. */
// FUN_00195de0
void kwlnInitGameData()
{
    u32 preservedFlags[FLG_OPT_COUNT];
    DatEquipment standardRecord;
    DatEquipment alternateRecord;
    s32 i;
    u16 unitId;
    const u16* personaTable;

    gMcSaveLoaded = 0;
    if (gCampKeepOptionFlags != 0)
    {
        for (i = 0; i < FLG_OPT_COUNT; i++)
        {
            preservedFlags[i] = datGetFlag(FLG_OPT_FIRST + i);
        }
    }

    datClearRequestSlots();
    datClearSocialLinkDates();
    H_Dbprt_Flush();
    datSetMoney(0);
    datCompendiumInit();
    datSetNewGameCycle(0);
    datPersonaClearHeroName();

    for (i = 1; i < 11; i++)
    {
        datInitUnit(i);
        if (datGetScenarioMode() != 0)
        {
            if (i == 1)
            {
                datSetHeroLevel(i, 20);
            }
        }
        else if (i == 1)
        {
            datSetHeroLevel(i, 1);
        }

        if (i == 1)
        {
            if (datGetScenarioMode() != 0)
            {
                datSetHeroExp(i, 0x2bca);
            }
            else
            {
                datSetHeroExp(i, 0);
            }
        }
        datSetHp(i, 0);
        datSetSp(i, 0);
        datSetAcademicPoint(i, 0);
        datSetCharmPoint(i, 0);
        datSetCouragePoint(i, 0);
        datSetPhysicalCondition(i, PHYSICAL_CONDITION_NORMAL);
        datSetBadStatus(i, 0);
        datSetEquipmentIdx(i, EQUIPMENT_TYPE_WEAPON, -1);
        datSetEquipmentIdx(i, EQUIPMENT_TYPE_ARMOR, -1);
        datSetEquipmentIdx(i, EQUIPMENT_TYPE_BOOTS, -1);
        datSetEquipmentIdx(i, EQUIPMENT_TYPE_ACCESSORY, -1);
        datInitPersona(i);
        if (datGetScenarioMode() != 0)
        {
            unitId = (u16)i;
            personaTable = sInitialPersonaIdsScenario + i;
            datPersonaSetPcPersona(unitId, personaTable[-1]);
        }
        else
        {
            unitId = (u16)i;
            personaTable = sInitialPersonaIdsJourney + i;
            datPersonaSetPcPersona(unitId, personaTable[-1]);
        }
        datSetHp(i, datGetMaxHp(i));
        datSetSp(i, datGetMaxSp(i));
        datSetFatigueCounter(i, 0x20);
        datSetOldFatigueCounter(i, 0x20);

        if (i != 1)
        {
            datSetEquipPresetLevel(i, datGetLevel(i) & 0xff);
        }
    }

    datClearFlagAll();
    datClearAuxData();
    datInitDefaultOptions();

    if (datGetScenarioMode() != 0)
    {
        datSetTime(CALENDAR_TIME_EARLY_MORNING);
        datSetDaysSinceApr5(0x168);
        datSetFlag(FLG_SUPPRESS_DATE_HUD, 0);
        datSetFlag(FLG_SCENARIO_ANSWER, 1);
        datSetFlag(FLG_SCENARIO_JOURNEY, 0);
    }
    else
    {
        datSetTime(CALENDAR_TIME_SOUCHOU);
        datSetDaysSinceApr5(2);
        datSetFlag(FLG_SUPPRESS_DATE_HUD, 1);
        datSetFlag(FLG_SCENARIO_ANSWER, 0);
        datSetFlag(FLG_SCENARIO_JOURNEY, 1);
    }
    datSetFlag(FLG_CLND_DARK_HOUR_SEQ_ENABLED, 1);
    datSetSkipToTarget(0);

    for (i = 0; i < 300; i++)
    {
        datSetEquipmentId(PC_HERO, i, 0);
    }

    for (i = 0; i < 20; i++)
    {
        datSetEquipmentId(-1, i, 0);
        datSetEquipmentId(PC_ALT_EQUIPMENT_YUKARI, i, 0);
        datSetEquipmentId(PC_ALT_EQUIPMENT_AIGIS, i, 0);
        datSetEquipmentId(PC_ALT_EQUIPMENT_MITSURU, i, 0);
        datSetEquipmentId(PC_ALT_EQUIPMENT_JUNPEI, i, 0);
        datSetEquipmentId(PC_ALT_EQUIPMENT_FUUKA, i, 0);
        datSetEquipmentId(PC_ALT_EQUIPMENT_AKIHIKO, i, 0);
        datSetEquipmentId(PC_ALT_EQUIPMENT_KEN, i, 0);
        datSetEquipmentId(PC_ALT_EQUIPMENT_SHINJIRO_OR_METIS, i, 0);
        datSetEquipmentId(PC_ALT_EQUIPMENT_KOROMARU, i, 0);

        datSetEquipPairId(PC_YUKARI, 0, 0);
        datSetEquipPairValue(PC_YUKARI, 0, 0);
        datSetEquipPairId(PC_AIGIS, 0, 0);
        datSetEquipPairValue(PC_AIGIS, 0, 0);
        datSetEquipPairId(PC_MITSURU, 0, 0);
        datSetEquipPairValue(PC_MITSURU, 0, 0);
        datSetEquipPairId(PC_JUNPEI, 0, 0);
        datSetEquipPairValue(PC_JUNPEI, 0, 0);
        datSetEquipPairId(PC_FUUKA, 0, 0);
        datSetEquipPairValue(PC_FUUKA, 0, 0);
        datSetEquipPairId(PC_AKIHIKO, 0, 0);
        datSetEquipPairValue(PC_AKIHIKO, 0, 0);
        datSetEquipPairId(PC_KEN, 0, 0);
        datSetEquipPairValue(PC_KEN, 0, 0);
        datSetEquipPairId(PC_SHINJIRO_OR_METIS, 0, 0);
        datSetEquipPairValue(PC_SHINJIRO_OR_METIS, 0, 0);
        datSetEquipPairId(PC_KOROMARU, 0, 0);
        datSetEquipPairValue(PC_KOROMARU, 0, 0);
    }

    for (i = 0; i < 300; i++)
    {
        datSetItemCount(PC_HERO, i + 0xfa0, 0);
        datSetItemCount(-1, i + 0xfa0, 0);
    }

    datClearPartySavedEquipments();
    if (datGetScenarioMode() == 0)
    {
        datCreateEquipmentPlain(0x20, &standardRecord);
        datAddHeroEquipment(&standardRecord);
        datCreateEquipmentPlain(0x3e9, &standardRecord);
        datAddHeroEquipment(&standardRecord);
        datCreateEquipmentPlain(0x7d1, &standardRecord);
        datAddHeroEquipment(&standardRecord);
        datCreateEquipmentPlain(0xc38, &standardRecord);
        datAddHeroEquipment(&standardRecord);
        datSetEquipmentIdx(PC_HERO, EQUIPMENT_TYPE_WEAPON, 0);
        datSetEquipmentIdx(PC_HERO, EQUIPMENT_TYPE_ARMOR, 1);
        datSetEquipmentIdx(PC_HERO, EQUIPMENT_TYPE_BOOTS, 2);
        datSetEquipmentIdx(PC_HERO, EQUIPMENT_TYPE_ACCESSORY, 3);
    }
    else
    {
        datCreateEquipmentPlain(0xcb, &alternateRecord);
        datAddHeroEquipment(&alternateRecord);
        datCreateEquipmentPlain(0x431, &alternateRecord);
        datAddHeroEquipment(&alternateRecord);
        datCreateEquipmentPlain(0x819, &alternateRecord);
        datAddHeroEquipment(&alternateRecord);
        datCreateEquipmentPlain(0xc3c, &alternateRecord);
        datAddHeroEquipment(&alternateRecord);
        datSetEquipmentIdx(PC_HERO, EQUIPMENT_TYPE_WEAPON, 0);
        datSetEquipmentIdx(PC_HERO, EQUIPMENT_TYPE_ARMOR, 1);
        datSetEquipmentIdx(PC_HERO, EQUIPMENT_TYPE_BOOTS, 2);
        datSetEquipmentIdx(PC_HERO, EQUIPMENT_TYPE_ACCESSORY, 3);
    }

    brfInitPartyMemberEquipment();
    brDataGiveHeroPersonaStartExp();
    /* A new game starts with no companion. When seeding a party, fill only slots 0..2 with companions (never the hero) and leave slot 3 empty:
     * btlScrCmd_CALL_BATTLE puts the hero at partyUnits[0] and writes nonempty slot i to partyUnits[i + 1]. Slot 3 would write at index 4, one past the array. */
    datSetPartyId(0, 0);
    datSetPartyId(1, 0);
    datSetPartyId(2, 0);
    datSetPartyId(3, 0);
    datResetTotalBtl();
    K_Field_Init();
    K_FldEvent_ClearFieldGlobals();
    datClearCharIdBits();
    datInitShufflePickCounter();
    datInitShopStockHistory();
    datClearShopDelivery();
    datClearKnownAffinityBits();

    if (gCampKeepOptionFlags != 0)
    {
        for (i = 0; i < FLG_OPT_COUNT; i++)
        {
            datSetFlag(FLG_OPT_FIRST + i, preservedFlags[i]);
        }
        gCampKeepOptionFlags = 0;
    }

    datInitSocialLink();
}

// FUN_00196770
void kwlnPushCommonRenderStates()
{
    s32 i;

    for (i = 0; i < KWLN_COMMON_RENDERSTATES; i++)
    {
        RwRenderStateGet(i, &sPushedRenderStates[i]);
    }
}

/* New Game+ reset after the ending: saves the option flags and the carry-over flag list, re-initialises the party,
 * calendar, items and shop / social-link state as for a new game, restores the saved flags; the clear counter is
 * incremented first. */
// FUN_001967d0
void kwlnResetGameDataForNewCycle(void)
{
    struct
    {
        u32 preservedFlagIds[0x3d * 2];
        u32 padding[2];
        u32 preservedFlagValues[200];
        u32 preservedFlags[FLG_OPT_COUNT];
    } resetStorage;
#define preservedFlagIds resetStorage.preservedFlagIds
#define preservedFlagValues resetStorage.preservedFlagValues
#define preservedFlags resetStorage.preservedFlags
    u32 savedHeroPersona;
    u32 savedAuxValue;
    s32 i;

    u32* source;
    u32* destination;
    s32 copyCount;
    u32 carriedFlagId0;
    u32 carriedFlagId1;

    source = sNewCycleCarryOverFlagIds;
    destination = preservedFlagIds;
    copyCount = 0x3d;
    do
    {
        carriedFlagId0 = source[0];
        carriedFlagId1 = source[1];
        source += 2;
        copyCount--;
        destination[0] = carriedFlagId0;
        destination[1] = carriedFlagId1;
        destination += 2;
    } while (copyCount > 0);

    savedAuxValue = datGetAuxData(DATAUX_PLAY_TIME_FRAMES);
    datSetNewGameCycle(datGetNewGameCycle() + 1);

    for (i = 0; i < FLG_OPT_COUNT; i++)
    {
        preservedFlags[i] = datGetFlag(FLG_OPT_FIRST + i);
    }

    for (i = 0; i < 200; i++)
    {
        if (preservedFlagIds[i] == 0)
        {
            break;
        }
        preservedFlagValues[i] = datGetFlag(preservedFlagIds[i]);
    }

    datClearRequestSlots();
    datClearSocialLinkDates();

    savedHeroPersona = datPersonaGetStockCapacityTier() & 0xffff;
    datInitPersona(PC_HERO);
    datPersonaSetPcPersona(1, sInitialPersonaIdsJourney[0]);
    datSetPhysicalCondition(PC_HERO, PHYSICAL_CONDITION_NORMAL);
    datSetBadStatus(PC_HERO, 0);
    datSetHp(PC_HERO, datGetMaxHp(PC_HERO));
    datSetSp(PC_HERO, datGetMaxSp(PC_HERO));
    datSetFatigueCounter(PC_HERO, 0x20);
    datSetOldFatigueCounter(PC_HERO, 0x20);

    for (i = 2; i < 11; i++)
    {
        datInitUnit(i);
        if (i == 1)
        {
            datSetHeroLevel(i, 1);
        }
        if (i == 1)
        {
            datSetHeroExp(i, 0);
        }
        datSetHp(i, 0);
        datSetSp(i, 0);
        datSetAcademicPoint(i, 0);
        datSetCharmPoint(i, 0);
        datSetCouragePoint(i, 0);
        datSetPhysicalCondition(i, PHYSICAL_CONDITION_NORMAL);
        datSetBadStatus(i, 0);
        datSetEquipmentIdx(i, EQUIPMENT_TYPE_WEAPON, (u16)-1);
        datSetEquipmentIdx(i, EQUIPMENT_TYPE_ARMOR, (u16)-1);
        datSetEquipmentIdx(i, EQUIPMENT_TYPE_BOOTS, (u16)-1);
        datSetEquipmentIdx(i, EQUIPMENT_TYPE_ACCESSORY, (u16)-1);
        datInitPersona(i);
        datPersonaSetPcPersona(i, ((const u16*)sInitialPersonaIdsJourney + i)[-1]);
        datSetHp(i, datGetMaxHp(i));
        datSetSp(i, datGetMaxSp(i));
        datSetFatigueCounter(i, 0x20);
        datSetOldFatigueCounter(i, 0x20);
        if (i != 1)
        {
            datSetEquipPresetLevel(i, datGetLevel(i) & 0xff);
        }
    }

    datClearFlagAll();
    datClearAuxData();
    datInitDefaultOptions();
    datSetTime(CALENDAR_TIME_SOUCHOU);
    datSetDaysSinceApr5(2);
    datSetFlag(FLG_CLND_DARK_HOUR_SEQ_ENABLED, 1);
    datSetSkipToTarget(0);

    for (i = 0; i < 20; i++)
    {
        datSetEquipmentId(-1, i, 0);
        datSetEquipmentId(PC_ALT_EQUIPMENT_YUKARI, i, 0);
        datSetEquipmentId(PC_ALT_EQUIPMENT_AIGIS, i, 0);
        datSetEquipmentId(PC_ALT_EQUIPMENT_MITSURU, i, 0);
        datSetEquipmentId(PC_ALT_EQUIPMENT_JUNPEI, i, 0);
        datSetEquipmentId(PC_ALT_EQUIPMENT_FUUKA, i, 0);
        datSetEquipmentId(PC_ALT_EQUIPMENT_AKIHIKO, i, 0);
        datSetEquipmentId(PC_ALT_EQUIPMENT_KEN, i, 0);
        datSetEquipmentId(PC_ALT_EQUIPMENT_SHINJIRO_OR_METIS, i, 0);
        datSetEquipmentId(PC_ALT_EQUIPMENT_KOROMARU, i, 0);

        datSetEquipPairId(PC_YUKARI, 0, 0);
        datSetEquipPairValue(PC_YUKARI, 0, 0);
        datSetEquipPairId(PC_AIGIS, 0, 0);
        datSetEquipPairValue(PC_AIGIS, 0, 0);
        datSetEquipPairId(PC_MITSURU, 0, 0);
        datSetEquipPairValue(PC_MITSURU, 0, 0);
        datSetEquipPairId(PC_JUNPEI, 0, 0);
        datSetEquipPairValue(PC_JUNPEI, 0, 0);
        datSetEquipPairId(PC_FUUKA, 0, 0);
        datSetEquipPairValue(PC_FUUKA, 0, 0);
        datSetEquipPairId(PC_AKIHIKO, 0, 0);
        datSetEquipPairValue(PC_AKIHIKO, 0, 0);
        datSetEquipPairId(PC_KEN, 0, 0);
        datSetEquipPairValue(PC_KEN, 0, 0);
        datSetEquipPairId(PC_SHINJIRO_OR_METIS, 0, 0);
        datSetEquipPairValue(PC_SHINJIRO_OR_METIS, 0, 0);
        datSetEquipPairId(PC_KOROMARU, 0, 0);
        datSetEquipPairValue(PC_KOROMARU, 0, 0);
    }

    for (i = 0; i < 300; i++)
    {
        datSetItemCount(PC_HERO, i + 0xfa0, 0);
        datSetItemCount(-1, i + 0xfa0, 0);
    }

    datClearPartySavedEquipments();
    brfInitPartyMemberEquipment();
    brDataGiveHeroPersonaStartExp();
    datSetPartyId(0, 0);
    datSetPartyId(1, 0);
    datSetPartyId(2, 0);
    datSetPartyId(3, 0); /* Keep empty: btlScrCmd_CALL_BATTLE has room for only three companions after the hero. */
    datResetTotalBtl();
    datClearCharIdBits();
    datInitShufflePickCounter();
    datInitShopStockHistory();
    datClearShopDelivery();
    datClearKnownAffinityBits();
    datInitSocialLink();

    for (i = 0; i < FLG_OPT_COUNT; i++)
    {
        datSetFlag(FLG_OPT_FIRST + i, preservedFlags[i]);
    }

    for (i = 0; i < 200; i++)
    {
        if (preservedFlagIds[i] == 0)
        {
            break;
        }
        datSetFlag(preservedFlagIds[i], preservedFlagValues[i]);
    }

    datPersonaSetStockCapacityTier(savedHeroPersona);
    datSetFlag(FLG_NEW_CYCLE_INITIALIZED, 1);
    datSetFlag(FLG_SUPPRESS_DATE_HUD, 1);
    datSetAuxData(DATAUX_PLAY_TIME_FRAMES, savedAuxValue);
}

// FUN_00196fe0
s32 kwlnT0OverflowHandler(s32 intc)
{
    if (intc == INTC_TIM0 && 
       (DGET_T0_MODE() & (1 << T_MODE_OVFF_O)))
    {
        DGET_T0_MODE() |= (1 << T_MODE_OVFF_O);

        sT0Count64 += 0x10000;
    }

    ExitHandler();

    return 0;
}

// FUN_00197030. HPad, memcard and IOP module init
void kwlnInitPS2Systems()
{
    char img[64];

    sceSifInitRpc(0);
    sceSifInitIopHeap();

    sceCdInit(SCECdINIT);
    sceCdMmode(SCECdDVD);

    sprintf(img, "cdrom0:\\LIB31\\%s;1", IOP_IMAGE_FILE);
    while (sceSifRebootIop(img) ? 0 : 1);
    while (sceSifSyncIop() ? 0 : 1);
    sceSifInitRpc(0);
    sceSifInitIopHeap();

    sceCdInit(SCECdINIT);
    sceCdMmode(SCECdDVD);

    AddIntcHandler(INTC_TIM0, kwlnT0OverflowHandler, 0);

    sT0Count64 = 0;

    DPUT_T0_COUNT(0);
    DPUT_T0_COMP(0);
    DPUT_T0_HOLD(0);
    DPUT_T0_MODE((1 << T_MODE_CLKS_O) | (1 << T_MODE_CUE_O) | (1 << T_MODE_OVFE_O));
    DPUT_T1_COUNT(0);

    EnableIntc(INTC_TIM0);

    gFrameCount = 0;
    gFrameCount2 = 0;

    LOAD_IOP_MODULE("cdrom0:\\LIB31\\SIO2MAN.IRX;1", 0, NULL);
    LOAD_IOP_MODULE("cdrom0:\\LIB31\\SIO2D.IRX;1", 0, NULL);
    LOAD_IOP_MODULE("cdrom0:\\LIB31\\PADMAN.IRX;1", 0, NULL);
    LOAD_IOP_MODULE("cdrom0:\\LIB31\\DBCMAN.IRX;1", 0, NULL);
    LOAD_IOP_MODULE("cdrom0:\\LIB31\\MC2_S1.IRX;1", 0, NULL);
    LOAD_IOP_MODULE("cdrom0:\\LIB31\\LIBSD.IRX;1", 0, NULL);
    LOAD_IOP_MODULE("cdrom0:\\LIB31\\CRI_ADXI.IRX;1", 20, "sdinit=0 spucore=1");
    LOAD_IOP_MODULE("cdrom0:\\LIB31\\SDRDRV.IRX;1", 0, NULL);
    LOAD_IOP_MODULE("cdrom0:\\LIB31\\MODHSYN.IRX;1", 0, NULL);
    LOAD_IOP_MODULE("cdrom0:\\LIB31\\MODMSIN.IRX;1", 0, NULL);
    LOAD_IOP_MODULE("cdrom0:\\LIB31\\MODSESQ.IRX;1", 0, NULL);
    LOAD_IOP_MODULE("cdrom0:\\LIB31\\SKSOUND.IRX;1", 0, NULL);
    LOAD_IOP_MODULE("cdrom0:\\LIB31\\SKHSYNTH.IRX;1", 0, NULL);
    LOAD_IOP_MODULE("cdrom0:\\LIB31\\SKHSYNTH.IRX;1", 0, NULL); // ?
    LOAD_IOP_MODULE("cdrom0:\\LIB31\\SKSESQ.IRX;1", 24, "maxtrack=16\0maxentry=16");

    H_Pad_Init();
    H_Memcard_Init();

    sMainThreadId = GetThreadId();
}

/* Create a directional light of the supplied color with an identity frame or rotations of 25 degrees about X then
 * 170 about Y. Return NULL on light or frame allocation failure, releasing any light already allocated. Otherwise
 * call RpWorldAddLight for the current world and return the light without checking the add result. */
static inline RpLight* kwlnCreateDirectionalLight(const RwRGBAReal* color, s32 useRotation)
{
    RpWorld* world = sWorlds[gCurrWorldIdx];
    RpLight* light;
    RwFrame* frame;

    if ((light = func_004947c0(1)) != NULL)
    {
        if ((frame = func_004caf10()) != NULL)
        {
            light->object.object.flags = 1;
            if (useRotation)
            {
                RwFrameRotate(frame, &gRotationAxisX, 25.0f, rwCOMBINEREPLACE);
                RwFrameRotate(frame, &gRotationAxisY, 170.0f, rwCOMBINEPOSTCONCAT);
            }
            else
            {
                func_004cb930(frame);
            }
            func_004d1840(light, frame);
            RpLightSetColor(light, color);
            RpWorldAddLight(world, light);
            return light;
        }
        func_00494760(light);
    }
    return NULL;
}

// RenderWare engine, plugin, world, light, camera, and callback initialization
// FUN_00197350
void kwlnInitRenderer(void)
{
    KwlnPluginRegistration registration0;
    KwlnPluginRegistration registration1;
    KwlnPluginRegistration registration2;
    KwlnPluginRegistration registration3;
    KwlnPluginRegistration registration4;
    KwlnPluginRegistration registration5;
    KwlnPluginRegistration registration6;
    KwlnPluginRegistration registration7;
    KwlnPluginRegistration registration8;
    KwlnPluginRegistration registration9;
    KwlnPluginRegistration registration10;
    KwlnPluginRegistration registration11;
    KwlnPluginRegistration registration12;
    KwlnPluginRegistration registration13;
    KwlnPluginRegistration registration14;
    KwlnPluginRegistration registration15;
    KwlnPluginRegistration registration16;
    KwlnPluginRegistration registration17;
    KwlnPluginRegistration registration18;
    KwlnPluginRegistration registration19;
    KwlnPluginRegistration registration20;
    KwlnPluginRegistration registration21;
    KwlnPluginRegistration registration22;
    KwlnPluginRegistration registration23;
    KwlnPluginRegistration registration24;
    KwlnPluginRegistration registration25;
    KwlnPluginRegistration registration26;
    KwlnPluginRegistration registration27;
    KwlnPluginRegistration registration28;
    KwlnPluginRegistration registration29;
    KwlnPluginRegistration registration30;
    KwlnPluginRegistration registration31;
    KwlnPluginRegistration registration32;
    KwlnRendererLocals locals;
    u32 cameraDescriptorInit[2];
    s32 callbackSuccess;
    RpLight* light;
    RpWorld* world;
    RwCamera* camera;
    func_004ac860(0x20, 0x20);
    RwEngineInit(H_ChkMem_GetRwMemoryFunctions(), 0, 0x800000);
    func_0046a750(7);

    KWLN_REGISTER(registration0, kKwlnPluginData00, 0,       0x1001, 1);
    KWLN_REGISTER(registration1, kKwlnPluginData01, 0x1001,  0x1002, 2);
    KWLN_REGISTER(registration2, kKwlnPluginData02, 0x1001,  0x1003, 2);
    KWLN_REGISTER(registration3, kKwlnPluginData03, 0,       4,      1);
    KWLN_REGISTER(registration4, kKwlnPluginData04, 0,       5,      1);
    KWLN_REGISTER(registration5, kKwlnPluginData05, 4,       6,      2);
    KWLN_REGISTER(registration6, kKwlnPluginData06, 5,       7,      2);
    func_0049a980();
    func_0045f7d0();
    func_0048dcf0();
    func_00468c50();
    KWLN_REGISTER(registration7, kKwlnPluginData07, 0,       0x1100b, 1);
    KWLN_REGISTER(registration8, kKwlnPluginData08, 0,       0x1100c, 1);
    KWLN_REGISTER(registration9, kKwlnPluginData09, 0x1100b, 0x1100d, 2);
    KWLN_REGISTER(registration10, kKwlnPluginData10, 0x1100c, 0x1100e, 2);
    KWLN_REGISTER(registration11, kKwlnPluginData11, 0x1100b, 0x1100f, 2);
    KWLN_REGISTER(registration12, kKwlnPluginData12, 0x1100c, 0x11010, 2);
    func_004b6640();
    func_004661b0();
    func_0048a1a0();
    KWLN_REGISTER(registration13, kKwlnPluginData13, 0,       0x11001, 1);
    KWLN_REGISTER(registration14, kKwlnPluginData14, 0x11001, 0x11002, 2);
    KWLN_REGISTER(registration15, kKwlnPluginData15, 0,       0x11011, 1);
    KWLN_REGISTER(registration16, kKwlnPluginData16, 0,       0x11012, 1);
    KWLN_REGISTER(registration17, kKwlnPluginData17, 0x11011, 0x11013, 2);
    KWLN_REGISTER(registration18, kKwlnPluginData18, 0x11012, 0x11014, 2);
    func_0046a530();
    RpUVAnimPluginAttach();
    func_004f8e10();
    KWLN_REGISTER(registration19, kKwlnPluginData19, 0,       0x1001f, 2);
    KWLN_REGISTER(registration20, kKwlnPluginData20, 0,       0x10020, 1);
    KWLN_REGISTER(registration21, kKwlnPluginData21, 0,       0x10021, 1);
    KWLN_REGISTER(registration22, kKwlnPluginData22, 0,       0x10022, 1);
    KWLN_REGISTER(registration23, kKwlnPluginData23, 0,       0x10023, 1);
    KWLN_REGISTER(registration24, kKwlnPluginData24, 0,       0x10024, 1);
    KWLN_REGISTER(registration25, kKwlnPluginData25, 0,       0x1002a, 1);
    KWLN_REGISTER(registration26, kKwlnPluginData26, 0,       0x1002b, 1);
    func_00473590();
    KWLN_REGISTER(registration27, kKwlnPluginData27, 0,       0x1001d, 1);
    KWLN_REGISTER(registration28, kKwlnPluginData28, 0x1001d, 0x1001e, 2);
    KWLN_REGISTER(registration29, kKwlnPluginData29, 0,       0x1001b, 1);
    KWLN_REGISTER(registration30, kKwlnPluginData30, 0x1001b, 0x1001c, 2);
    KWLN_REGISTER(registration31, kKwlnPluginData31, 0,       0x10019, 1);
    KWLN_REGISTER(registration32, kKwlnPluginData32, 0x10019, 0x1001a, 2);

    func_00488fe0();
    func_0048f030();
    cameraDescriptorInit[1] = 0;
    func_004ca700(&cameraDescriptorInit[1]);
    func_004d82a0(0);
    func_004ca600(0x52);
    func_004c4c00(0x380000);
    PrimInterpRegister();
    func_004d6ab0(0x280000, 0x400, 0);
    func_004ca640();
    FldShadow_InstallIntcHandler();
    locals.bounds.minimum.z = -150.0f;
    locals.bounds.minimum.y = -150.0f;
    locals.bounds.minimum.x = -150.0f;
    locals.bounds.maximum.z = 150.0f;
    locals.bounds.maximum.y = 150.0f;
    locals.bounds.maximum.x = 150.0f;
    world = sWorlds[gCurrWorldIdx] = func_0049a400(&locals.bounds);
    if ((light = func_004947c0(2)) != NULL)
    {
        RpLightSetColor(light, &sKwlnAmbientLightColor);
        RpWorldAddLight(world, light);
    }
    sAmbientLight = light;

    sDirectionalLight = kwlnCreateDirectionalLight(&sKwlnPrimaryDirectionalLightColor, 0);
    sSecondaryLight = kwlnCreateDirectionalLight(&sKwlnSecondaryDirectionalLightColor, 1);

    world = sWorlds[gCurrWorldIdx];
    func_004ca560(&locals.videoMode, func_004ca5b0());
    if ((camera = kwlnCameraCreate(locals.videoMode.width, locals.videoMode.height, 1)) != NULL)
    {
        RwCameraSetFarClipPlane(camera, 25600.0f);
        RwCameraSetNearClipPlane(camera, 20.0f);
        RpWorldAddCamera(world, camera);
        locals.cameraView.offset.x = 0.0f;
        locals.cameraView.offset.y = 0.0f;
        locals.cameraView.width = locals.videoMode.width;
        locals.cameraView.height = locals.videoMode.height;
        kwlnCameraResizeView(camera, &locals.cameraView, 0.5f, gAspectRatio);
        camera->fogPlane = 0.1f;
    }
    sMainCamera = camera;

    printf("--->camera raster depth %d %d %d\n", func_004f1e10(), camera->frameBuffer->depth, camera->zBuffer->depth);
    func_004aa550(sMainCamera);
    func_004aa390(0.5f);
    func_004aa3d0(1.01f * sMainCamera->nearPlane);
    func_004a9f20(0.0f, 0.0f, 640.0f, 448.0f);
    func_004b6350();

    gTriangulationIndexScratch = RwMalloc(0xc000, 0x40000);
    gTriangulationIndexScratchWords = 0x3000;
    H_Malloc_Init(RwMalloc(0xa0000, 0x40000), 0xa0000);

    if (func_004ccd50(&sImageFormatBmp, func_004ba2a0, func_004bad50) == 0)
    {
        callbackSuccess = 0;
    }
    else if (func_004ccd50(&sImageFormatTmx, tmxImageReadCallback, tmxImageWriteCallbackStub) == 0)
    {
        callbackSuccess = 0;
    }
    else
    {
        callbackSuccess = 1;
    }
    if (callbackSuccess == 0)
    {
        K_AbortStub("Cannot register image file format", "kwln.c", 0x4c8);
    }
}

// FUN_00197F80
void kwlnPrintStreamError(void* unused, char* value)
{
    func_00505e48(value);
    func_00505e48("\r\n");
}



// FUN_00197FB0
void kwlnPrintStreamErrorViaPrintf(void* unused, char* value)
{
    printf(value);
}
// FUN_00197fe0
s32 kwlnVblankHandler(void)
{
    func_00540ea8();
    __asm__ volatile("sync");
    __asm__ volatile("ei");
    return 0;
}

/* Boot sequence: mount the CVM volumes (VOL / BGM / BTL), initialise cdvd, sound, bust-ups, fade packs and the camp
 * font sprites, create the render tasks. */
// FUN_00198010. Runtime, asynchronous I/O, task, field, and battle bootstrap
void kwlnInitSubsystems()
{
    H_Cdvd_Init();
    H_Cdvd_InitFileSystems();
    datAllocHeroEquipmentBag();
    h_perefect2ClearCampResources();
    H_SndCom_Init();
    H_Snd_Init();

    memset(&gKwlnAdxInitParams, 0, sizeof(gKwlnAdxInitParams));
    gKwlnAdxInitParams.root = "/";
    gKwlnAdxInitParams.readModeEx = 0;
    func_00547668(&gKwlnAdxInitParams);
    func_00540588(0);
    func_005417e0(5, 5);
    ADXT_Init();
    func_0054cfe8();
    func_00540570(kwlnPrintStreamErrorViaPrintf, NULL);
    func_004fa4b8(kwlnVblankHandler);

    gKwlnRofsInitParams.slotCount = 6;
    gKwlnRofsInitParams.groupCount = 3;
    gKwlnRofsInitParams.entriesPerGroup = 0x344;
    gKwlnRofsInitParams.work = gKwlnRofsWork;
    func_00567820(&gKwlnRofsInitParams);
    func_00569f60(0, 0, 1);
    cvFs_init_wrapper(0);

    while (cvFs_open_add_volume_wrapper(&"VOL", "CDV:data.cvm", 0) != 0)
    {
    }
    while (cvFs_open_add_volume_wrapper(&"BGM", "CDV:bgm.cvm", 0) != 0)
    {
    }
    while (cvFs_open_add_volume_wrapper(&"BTL", "CDV:btl.cvm", 0) != 0)
    {
    }
    func_00566b08(&"VOL", gCvmDirectoryDataVol);
    func_00566b08(&"BGM", gCvmDirectoryDataBgm);
    func_00566b08(&"BTL", gCvmDirectoryDataBtl);
    func_0053b4f8(&"VOL");

    memset(&gKwlnVideoMode, 0, 0x20);
    gKwlnVideoMode.vfreq = *((f32*)&gAspectRatio + 4);
    gKwlnVideoMode.x04 = 1;
    gKwlnVideoMode.nfrm_pool = 1;
    gKwlnVideoMode.x0c = 0;
    func_0057f768(&gKwlnVideoMode);
    func_00540570(kwlnPrintStreamError, NULL);

    kwlnSetFlags(KWLN_FLAG_HOLD_DRAW_TASKS, true);
    adminiCreateTask();
    mdlClearListTails();
    H_Dbprt_Init(sMainCamera);
    H_Chrdsp_Init();
    kwlnPushCommonRenderStates();
    func_004d8300(1);
    func_004d8310(1);
    hsfdAsyncInit();
    mdlEffectInit();
    btlBootInit();
    MT_SceneFunc_LoadIconEffects();
    fmGslContBootInitMessageSystems();
    mtMiscCreateKomaManagerTask(NULL);
    Comu_LoadTableBinFile();
    K_FldFilter_Init();
    K_Support_LoadFieldIconTextures();
    K_Data_StartSoundStreamLoad();
    K_Data_LoadFldMainScript();
    K_Data_LoadDngFloorsData(0);
    K_FldCamera_LoadOpmap();
    K_Data_LoadFukaScript();
    K_Data_CreateFldBaseMdl();
    K_FldUnit_LoadEnemyTable();
    K_Data_LoadComuTable();
    K_Data_LoadNpcComuScript();
    H_Fade_ReadPak();
    H_Maestro_LoadCampFontSprites();
    h_permixefcLoadAreaPanelResource();
    h_permixefcLoadPartyPanelResources();
    AfPackCreateAfterEffectRenderTask();
    datSetAuxData(0x3f, 0);
    datClearRequestSlots();
    datLoadHelpAndItemTables();
    gcmBuildTileIndices();
    Y_Misc_LoadSmapTextures();
    bsRootInit();
}

extern u32 gKwlnTimerInitPending;

/* Runs one frame of the game: when gKwlnTimerInitPending is set it only clears it and reprograms the T0 timer registers;
 * otherwise it reads the T0 counter, steps cdvd reads, the sound update and the pad, clears the draw-error flag and
 * runs the task scheduler (Pad 2 L1 + Select + Start runs K_VPad_CaptureScreenshotToHost instead of it), then suspends the async
 * worker and calls func_004c7cf0(1); returns false when the scheduler asks to stop. */
// FUN_001983a0
u8 kwlnUpdate()
{
    if (gKwlnTimerInitPending != 0)
    {
        gKwlnUnusedRwGlobals = &rwGlobals;
        gKwlnTimerInitPending = 0;
        KWLN_U32_AT(0x10000000) = 0;
        KWLN_U32_AT(0x10000010) = 0x83;
    }
    else
    {
        gT0CountVal = Y_Misc_GetT0Count();
        H_Cdvd_Read();
        H_SndCom_UpdateBankSlots();
        H_Snd_Update();
        H_Pad_Update();
        sFlags &= ~KWLN_FLAG_ERR;

        if (((gWorkPads[HPAD_PORT_2].btn.pressed & HPAD_BTN_L1) != 0 &&
             (gWorkPads[HPAD_PORT_2].btn.pressed & HPAD_BTN_SELECT) != 0) &&
            (gWorkPads[HPAD_PORT_2].btn.justPressed & HPAD_BTN_START) != 0)
        {
            K_VPad_CaptureScreenshotToHost();
        }
        else
        {
            if (kwlnTaskMain() == 0)
            {
                return false;
            }
        }

frame_end:
        hsfdAsyncSuspendWorker();
        func_004c7cf0(1);
    }

    gFrameCount2++;
    gFrameCount++;

    return true;
}

// FUN_001984c0. Initialize everything + main loop
void kwlnMain()
{
    kwlnInitPS2Systems();
    kwlnInitRenderer();
    kwlnInitSubsystems();

    while (true)
    {
        sRootTask = kwlnRootCreateTask();
        
        kwlnInitGameData();

        RpRandomSeed(DGET_T0_COUNT());
        RpRandomSeedMT(DGET_T0_COUNT());

        // main loop
        while (kwlnTaskExists(sRootTask))
        {
            kwlnUpdate();
        }
    }
}

// FUN_00198540
RpWorld* kwlnGetWorld(u32 worldIdx)
{
    return sWorlds[worldIdx];
}



// FUN_00198560
RpLight* kwlnGetAmbientLight(void)
{
    return sAmbientLight;
}

// FUN_00198570
RpLight* kwlnGetDirectionalLight(void)
{
    return sDirectionalLight;
}
// FUN_00198580
RpLight* kwlnGetSecondaryLight(void)
{
    return sSecondaryLight;
}

// FUN_00198590
RwCamera* kwlnGetMainCamera(void)
{
    return sMainCamera;
}

// FUN_001985a0
RwRGBA* kwlnGetClearColor()
{
    return &sClearColor;
}

// FUN_001985b0
void kwlnSetClearColor(u8 r, u8 g, u8 b, u8 a)
{
    sClearColor.r = r;
    sClearColor.g = g;
    sClearColor.b = b;
    sClearColor.a = a;
}

// FUN_001985d0
RwRGBA* kwlnGetFieldBaseClearColor(void)
{
    return &sFieldBaseClearColor;
}

// FUN_001985e0
void kwlnSetFieldBaseClearColor(u8 r, u8 g, u8 b, u8 a)
{
    sFieldBaseClearColor.r = r;
    sFieldBaseClearColor.g = g;
    sFieldBaseClearColor.b = b;
    sFieldBaseClearColor.a = a;
}

// FUN_00198600
u32 kwlnGetFlags()
{
    return sFlags;
}

// FUN_00198610
void kwlnSetFlags(u32 flag, u32 enabled)
{
    if (enabled == true)
    {
        sFlags |= flag;
        return;
    }

    sFlags &= ~flag;
}

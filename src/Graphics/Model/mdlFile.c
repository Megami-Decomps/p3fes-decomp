typedef void (*MdlVoidFnU32)(unsigned int);
#include "Graphics/Model/mdlFile.h"
#include "Graphics/Model/mdlEffect.h"
#include "rw/rwTextureInternal.h"
#include "include_asm.h"
#include "Graphics/Model/mdlManager.h"
#include "Graphics/Model/mdlFldCharIds.h"
#include "Graphics/Model/mdlFileTypes.h"
#include "Main/g_data.h"
#include "Main/Battle/Data/datCalc.h"
#include "Main/Battle/Data/datUnit.h"
#include "Battle/btlVoice.h"
#include "Battle/btlBoss.h"
#include "Battle/btlMain.h"
#include "temporary.h"
#include "rw/rtquat.h"
#include "pcId.h"
#include "hsndIds.h"
#include "GameIds/itemIds.h"
#include "h_cdvdFiles.h"
#include "Graphics/Model/mdlCueTypes.h"
#include "GameIds/charIds.h"
#include "g_flags.h"



extern f32 sqrtf(f32 value);
extern f32 fabsf(f32 value);
#pragma intrinsic fabsf
#define MODEL_PATH "model/"
u32 mdlFileFormatModelPath(u16 type, u16 id, char* dst);



typedef int (*code)(...);
typedef u8 MdlDispatchSlot[0x10];
typedef u8 bool;
typedef struct MdlTypeDispatch {
    code destroy;
    code create;
    code release;
    code advance;
    code finish;
    s32 allocationSize;
} MdlTypeDispatch;
typedef struct MdlExtendedDispatch {
    code callback0;
    code callback1;
    code callback2;
    code callback3;
    code callback4;
    code callback5;
    code callback6;
} MdlExtendedDispatch;
typedef struct MdlDispatch13 {
    code callbacks[13];
} MdlDispatch13;
typedef struct MdlStridedValue {
    s32 value;
    u8 next[0x18];
} MdlStridedValue;
typedef struct MdlStridedCallback24 {
    code callback;
    u8 next[0x14];
} MdlStridedCallback24;
typedef struct MdlStridedCallback28 {
    code callback;
    u8 next[0x18];
} MdlStridedCallback28;
typedef struct MdlAnimationCursor {
    u32 frame;
    int animation[1];
} MdlAnimationCursor;
typedef struct MdlFileResource {
    u8 unused0000[4]; /* part of a whole-struct copy; no code reads it */
    int child;
    u8 unused0008[0x58]; /* part of a whole-struct copy; no code reads it */
    u32 unused0060; /* part of a whole-struct copy; no code reads it */
    u32 unused0064; /* part of a whole-struct copy; no code reads it */
} MdlFileResource;
typedef struct MdlRuntimeState {
    u8 unused0000[0x38]; /* part of a whole-struct copy; no code reads it */
    s32 allocationCount;
    u8 unused003c[0x50]; /* part of a whole-struct copy; no code reads it */
    u32 minimumMode;
} MdlRuntimeState;
typedef u8 *(*MdlMatAnimBeginFn)(MdlMatAnimChannel *channel, f32 scale);
typedef u8 *(*MdlMatAnimBlendFn)(MdlMatAnimChannel *channel, MdlMatAnimChannel *other, f32 scale1, f32 scale2, f32 scale3);
typedef u8 *(*MdlMatAnimCreateFn)(MdlMatAnimChannel *channel, f32 scale1, RwRGBA *color, f32 scale2);
typedef void (*MdlMatAnimApplyFn)(u8 *work, RpMaterial *material);
/* One entry per material animation channel kind: start a channel, blend two channels, start a
 * channel against the node colour, then apply the working object to each collected material. */
typedef struct MdlFrameDispatch {
    MdlMatAnimBeginFn begin;
    MdlMatAnimBlendFn blend;
    MdlMatAnimCreateFn create;
    MdlMatAnimApplyFn apply;
} MdlFrameDispatch;
/* Four-entry per-channel callback table of the material animation nodes (0x0069bb10). */
/* Begin, blend, create and apply are separate selectors. Channel 2 has no blend or create but apply is a real
 * no-op. See docs/bindings.md. */
extern MdlFrameDispatch gMdlMatAnimChannelDispatch[4];
/* Header of one material animation chunk: channel size, duration and stride, then the length of the
 * material name that follows it in the stream. */
typedef struct MdlMatAnimChunkHeader {
    u32 count;
    f32 duration;
    u32 stride;
    u32 nameLength;
    u32 unused0010; /* part of a whole-struct copy; no code reads it */
} MdlMatAnimChunkHeader;
/* Context of mdlMatAnimFlagClumpMatches: the collector to fill and the name to look for. */
typedef struct MdlMatAnimSearch {
    MdlMatAnimCollector *collector;
    const char *name;
} MdlMatAnimSearch;
void mdlFileEffectListClear(u32 *list);
void mdlEffectListReleaseNodes(u32 *list);
void mdlEffectListReleaseHandles(u32 *list);
/* All three retail callers pass the owning model, but this updater does not read it. */ void mdlRefreshSecondaryEffect(u8 *attachment, void *model);
void mdlSetWrapperValue(MdlFileAttachment *wrapper, u32 value);
void mdlClearWrapperHandle(MdlFileAttachment *wrapper);
/* Dereferences the resource pointer then returns the first word of its payload. */ u32 mdlReadResourceHeaderWord(u32* resource);
int mdlFileSelectCacheSlot(u16 type, u16 id);
void mdlCueOwnerRequestFile(MdlCueOwner *owner, u16 type, u16 id);
u32 mdlCueOwnerPoll(MdlCueOwner *owner);
static s32 mdlFindTrackKeyIndex(MdlFileTrack *track, f32 sampleTime);
u8 *mdlSampleTrackScalar(MdlFileTrack *track, f32 time);
static u32 *mdlSampleVec4Track(int *table, float t);
void mdlMatAnimBlendNode(MdlMatAnimNode *node, f32 scale1, MdlMatAnimNode *other, f32 scale2, f32 scale3);
RpMaterial *mdlMatAnimCollectMaterial(RpMaterial *material, const MdlMatAnimSearch *search);
void *mdlMatAnimFlagMatchedAtomic(void *atomic, void *context);
void *mdlMatAnimFlagClumpMatches(void *clump, MdlMatAnimSearch *search);
void *mdlMatAnimCountAtomicMatch(void *atomic, void *context);
u16 mdlMatAnimCountClumpMatches(void *clump, u32 nameAddress);
MdlMatAnimCollector *mdlMatAnimCollectorCreate(u16 capacity);
void mdlReleaseU16Ref(MdlMatAnimCollector *wrapper);
MdlMatAnimCollector *mdlRetainU16Ref(MdlMatAnimCollector *wrapper);
void mdlAppendU32Entry(MdlMatAnimCollector *list, RpMaterial *material);
extern u64 H_Snd_StartMemoryStream();
/* Retail view (config/retail_view_allowlist.txt): mdlEffectListDrawInLayer hands its incoming word to mdlEffectFlushInLayer unnarrowed. */
extern void mdlEffectFlushInLayer(void *effect, s32 layer);
extern u32 AfPackCreate(u32 resource, u32 owner);
extern void mdlDraw(Model* mdl);
extern s32 func_0048ef30(RpUserDataArray *array);
extern char *func_0048ef80(RpUserDataArray *array, s32 index);
extern void *RpClumpForAllAtomics(void *clump, void *callback, void *data);
/* Per-index unlock flag ids (-1 when always available). */
extern u32 gMdlCueCacheUseCounter;
extern MdlScalarSample gMdlScalarSample0; /* 0x007ce530: time, value */
extern MdlScalarSample gMdlScalarSample1; /* 0x007ce538: time, value */
#include "rw/rpworld.h"
#include "rw/rphanim.h"
#include "h_cdvd.h"
#include "Kosaka/Field/k_fldrc.h"
#include "Kosaka/k_assert.h"
#include "Kosaka/k_clump.h"
#include "rw/rwResourceStream.h"
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */
extern void AfPackMarkDirty();
extern void AfPackNoop();
extern void AfPackSetColor();
typedef struct MdlShortVec8 {
    short values[8];
} MdlShortVec8;
void mdlAttachedWpnSetHelperId(Model* mdl, u16 wpnIdx, s32 value);
/* "model/", the model directory. Unsized: retail takes its address absolutely (lui/addiu at 0031e5a8), not through gp. */
extern char gModelPathPrefix[];
typedef struct MdlAnimResourceEntry
{
    void* resource;
    u8 flags;
    u8 pad_0005[3];
} MdlAnimResourceEntry;
typedef int (*code)(...);
typedef u8 bool;
/* Remap of one NPC model id to another while a story flag is set: flag, source id, replacement id. */
typedef struct MdlNpcModelRemap {
    u16 flag;
    u16 from;
    u16 to;
} MdlNpcModelRemap;
/* Retail 0x69aee0: four 6-byte rows. Remap before looking up the seasonal variant. */
extern MdlNpcModelRemap gMdlNpcModelRemaps[4];
/* Retail 0x69af00: 190 ascending NPC model IDs. Days 57..178 select the decimal n%05da path, other days
 * n%05db. The path formatter does not try the other file if one is missing. */
// Provisional name: the name states the content (NPC model ids); an earlier proposal named the role instead (the ids that have a seasonal pair of files)
extern u16 gMdlNpcModelIds[0xbe];
void mdlFileFormatNpcModelPath(char* dst,u16 id);
u32 mdlFileDecodePcModelId(int type,int id,int *outPcId,int *outVariant);
void mdlFileResolveNpcModelPath(char* dst,u16 id);
u32 mdlFileFormatModelPath(u16 type,u16 id,char* dst);

/* ---- plausible declarations ---- */
extern void *uttmxCreateRasterFromTmx(const TmxHeader *image);
extern void sdkSndStartStream(s16 bank, s16 cueSlot, s16 setNumber, s16 sequenceNumber);
extern s32 H_Snd_IsChannelPlaying(s16 channel);
extern void H_Snd_StopSeCue(s16 bankSlot, s16 cueSlot);
/* Retail 0x69b0d0: 11 halfwords. Decode party placeholders 60000..60399 before category lookup. */
// Provisional name: an earlier proposal called it gMdlPcNpcModelIds (the NPC model id of each party member): category vs party member wording
extern const u16 gMdlNpcCategoryModelIds[];
typedef struct MdlCacheSlot {
    u32 lastUse; /* +0x0 */
    u16 type; /* +0x4 */
    u16 id; /* +0x6 */
} MdlCacheSlot;
extern MdlCacheSlot gMdlCueCacheSlots[3];
u32 mdlEffectListAddSharedNode(MdlEffectListNode **list, MdlEffectListNode *source, u16 matrixIndex);
void mdlCueOwnerStartStream(MdlCueOwner *owner, u16 a, u16 b, u16 c);


/* measured: mdlFileFormatNpcModelPath nd 299 -> 0 with opt_loop_invariants on (the remap and table loops keep their bases in registers). */
#pragma push
#pragma opt_loop_invariants on
/* Seasonal NPC model remap: the first table entry whose flag is set and whose source id matches. Retail inlines it
 * into mdlFileFormatNpcModelPath (the loop exit and the early return merge in one register). */
static inline u16 mdlNpcRemapModel(u32 id)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (datGetFlag(gMdlNpcModelRemaps[i].flag) == 1 && id == gMdlNpcModelRemaps[i].from) {
            return gMdlNpcModelRemaps[i].to;
        }
    }
    return id;
}

/* Write the path of an NPC model: apply the story-flag id remap, then for ids in the seasonal table pick the 'a' /
 * 'b' season file by the days since 5 April (< 57 -> b, < 179 -> a, else b), otherwise n%05d.RMD under model/npc/. */
// FUN_0031B4A0
void mdlFileFormatNpcModelPath(char* dst, u16 id)
{
    s32 seasonal;
    u32 index;
    s16 days;
    u16 modelId;

    seasonal = 0;
    modelId = mdlNpcRemapModel(id);
    for (index = 0; index < 0xbe; index++) {
        if (modelId == gMdlNpcModelIds[index]) {
            seasonal = 1;
            break;
        }
        if (gMdlNpcModelIds[index] > modelId) {
            break;
        }
    }
    if (seasonal == 1) {
        days = datGetDaysSinceApr5();
        if (days < 0x39) {
            sprintf(dst, "%snpc/n%05db.RMD", "model/", modelId);
        } else if (days < 0xb3) {
            sprintf(dst, "%snpc/n%05da.RMD", "model/", modelId);
        } else {
            sprintf(dst, "%snpc/n%05db.RMD", "model/", modelId);
        }
    } else {
        sprintf(dst, "%snpc/n%05d.RMD", "model/", modelId);
    }
}
#pragma pop




/* Decode the placeholder NPC model ids 60000-60399 into a party member ID (outPcId) and a costume variant. */
// FUN_0031B680
u32 mdlFileDecodePcModelId(int type, int id, int* outPcId, int* outVariant)
{
    s16 partyId;

    if (type != 5) {
        return 0;
    }
    if ((id >= 60000) && (id < 0xeac4)) {
        *outPcId = 1;
        *outVariant = id % 100;
        return 1;
    }
    if ((id >= 0xeac4) && (id < 0xeb28)) {
        partyId = datGetPartyId(0);
        *outPcId = partyId;
        *outVariant = id % 100;
        return 1;
    }
    if ((id >= 0xeb28) && (id < 0xeb8c)) {
        partyId = datGetPartyId(1);
        *outPcId = partyId;
        *outVariant = id % 100;
        return 1;
    }
    if ((id >= 0xeb8c) && (id < 0xebf0)) {
        partyId = datGetPartyId(2);
        *outPcId = partyId;
        *outVariant = id % 100;
        return 1;
    }
    return 0;
}




/* The party member models of type 1 (BTLCHAR: battle and field party) use mdlFileAttachBtlCharWeapons. */
/* measured: mdlFileAttachPcNpcWeapons nd 34 -> 0 with opt_propagation off (the pair cases widen the weapon id once for the left-hand sum and again for the path
 * argument, as retail does). Old-style definition on purpose: a prototype in scope here changes mdlFileAttachWeaponsForPcModel's argument setup (see mdlFile.h). */
#pragma push
#pragma opt_propagation off
/* On a type-5 NPC model, attach the supported member's equipped weapon to slot 3 (helper 500). Aigis, Akihiko and
 * the hero with fists or a gun also use slot 4 (helper 501), with the model ID increased by 1000. Unhandled member
 * IDs attach nothing. */
// FUN_0031B820
void mdlFileAttachPcNpcWeapons(mdl, pcId)
Model* mdl;
u32 pcId;
{
    char path[0x100];
    s32 hasLeft;
    s32 hasMain;
    u32 leftModel;
    u16 weaponModel;
    u16 rightModel;
    u32 weaponType;

    hasLeft = 0;
    weaponModel = datGetEquipmentId(pcId, datGetEquipmentIdx(pcId, EQUIPMENT_TYPE_WEAPON));
    switch (pcId)
    {
    case PC_HERO:
        weaponType = (u8)datCalcGetHeldWeaponType(datGetUnit(PC_HERO));
        if (weaponType != WEAPON_TYPE_FIST && weaponType != WEAPON_TYPE_GUN)
        {
            mdlCreateAttachedWpn(mdl, MDL_WPN_SLOT_FLD_RIGHT, MODEL_TYPE_WEAPONH, weaponModel, 0);
        }
        else
        {
            if (mdlSearch(MODEL_TYPE_WEAPON, weaponModel, 0) == 0)
            {
                if (weaponType != WEAPON_TYPE_GUN)
                {
                    sprintf(path, "%sweapon/wp%03X_R_h.RMD", MODEL_PATH, weaponModel);
                }
                else
                {
                    sprintf(path, "%sweapon/wp%03X_R.RMD", MODEL_PATH, weaponModel);
                }
                mdlCreateAttachedWpnFromPath(mdl, MDL_WPN_SLOT_FLD_RIGHT, MODEL_TYPE_WEAPON, weaponModel, path, 0);
            }
            else
            {
                mdlCreateAttachedWpn(mdl, MDL_WPN_SLOT_FLD_RIGHT, MODEL_TYPE_WEAPON, weaponModel, 0);
            }
            leftModel = weaponModel + 0x3e8;
            if (mdlSearch(MODEL_TYPE_WEAPON, leftModel, 0) == 0)
            {
                if (weaponType != WEAPON_TYPE_GUN)
                {
                    sprintf(path, "%sweapon/wp%03X_L_h.RMD", MODEL_PATH, weaponModel);
                }
                else
                {
                    sprintf(path, "%sweapon/wp%03X_L.RMD", MODEL_PATH, weaponModel);
                }
                mdlCreateAttachedWpnFromPath(mdl, MDL_WPN_SLOT_FLD_LEFT, MODEL_TYPE_WEAPON, leftModel, path, 0);
                hasLeft = 1;
            }
            else
            {
                mdlCreateAttachedWpn(mdl, MDL_WPN_SLOT_FLD_LEFT, MODEL_TYPE_WEAPON, leftModel, 0);
                hasLeft = 1;
            }
        }
        hasMain = 1;
        break;
    case PC_YUKARI:
        mdlCreateAttachedWpn(mdl, MDL_WPN_SLOT_FLD_RIGHT, MODEL_TYPE_WEAPON, weaponModel, 0);
        hasMain = 1;
        break;
    case PC_AIGIS:
        if (mdlSearch(MODEL_TYPE_WEAPON, weaponModel, 0) == 0)
        {
            sprintf(path, "%sweapon/wp%03X_R.RMD", MODEL_PATH, weaponModel);
            mdlCreateAttachedWpnFromPath(mdl, MDL_WPN_SLOT_FLD_RIGHT, MODEL_TYPE_WEAPON, weaponModel, path, 0);
        }
        else
        {
            mdlCreateAttachedWpn(mdl, MDL_WPN_SLOT_FLD_RIGHT, MODEL_TYPE_WEAPON, weaponModel, 0);
        }
        rightModel = weaponModel;
        leftModel = rightModel + 0x3e8;
        if (mdlSearch(MODEL_TYPE_WEAPON, leftModel, 0) == 0)
        {
            sprintf(path, "%sweapon/wp%03X_L.RMD", MODEL_PATH, weaponModel);
            mdlCreateAttachedWpnFromPath(mdl, MDL_WPN_SLOT_FLD_LEFT, MODEL_TYPE_WEAPON, leftModel, path, 0);
            hasLeft = 1;
        }
        else
        {
            mdlCreateAttachedWpn(mdl, MDL_WPN_SLOT_FLD_LEFT, MODEL_TYPE_WEAPON, leftModel, 0);
            hasLeft = 1;
        }
        hasMain = 1;
        break;
    case PC_MITSURU:
        mdlCreateAttachedWpn(mdl, MDL_WPN_SLOT_FLD_RIGHT, MODEL_TYPE_WEAPON, weaponModel, 0);
        hasMain = 1;
        break;
    case PC_JUNPEI:
        mdlCreateAttachedWpn(mdl, MDL_WPN_SLOT_FLD_RIGHT, MODEL_TYPE_WEAPON, weaponModel, 0);
        hasMain = 1;
        break;
    case PC_AKIHIKO:
        if (mdlSearch(MODEL_TYPE_WEAPON, weaponModel, 0) == 0)
        {
            sprintf(path, "%sweapon/wp%03X_R.RMD", MODEL_PATH, weaponModel);
            mdlCreateAttachedWpnFromPath(mdl, MDL_WPN_SLOT_FLD_RIGHT, MODEL_TYPE_WEAPON, weaponModel, path, 0);
        }
        else
        {
            mdlCreateAttachedWpn(mdl, MDL_WPN_SLOT_FLD_RIGHT, MODEL_TYPE_WEAPON, weaponModel, 0);
        }
        rightModel = weaponModel;
        leftModel = rightModel + 0x3e8;
        if (mdlSearch(MODEL_TYPE_WEAPON, leftModel, 0) == 0)
        {
            sprintf(path, "%sweapon/wp%03X_L.RMD", MODEL_PATH, weaponModel);
            mdlCreateAttachedWpnFromPath(mdl, MDL_WPN_SLOT_FLD_LEFT, MODEL_TYPE_WEAPON, leftModel, path, 0);
            hasLeft = 1;
        }
        else
        {
            mdlCreateAttachedWpn(mdl, MDL_WPN_SLOT_FLD_LEFT, MODEL_TYPE_WEAPON, leftModel, 0);
            hasLeft = 1;
        }
        hasMain = 1;
        break;
    case PC_KEN:
        mdlCreateAttachedWpn(mdl, MDL_WPN_SLOT_FLD_RIGHT, MODEL_TYPE_WEAPON, weaponModel, 0);
        hasMain = 1;
        break;
    case PC_SHINJIRO_OR_METIS:
        if (datGetScenarioMode() != 0)
        {
            if (mdlSearch(MODEL_TYPE_WEAPON, weaponModel, 0) == 0)
            {
                sprintf(path, "%sweapon/wp%03X_f.RMD", MODEL_PATH, weaponModel);
                mdlCreateAttachedWpnFromPath(mdl, MDL_WPN_SLOT_FLD_RIGHT, MODEL_TYPE_WEAPON, weaponModel, path, 0);
            }
            else
            {
                mdlCreateAttachedWpn(mdl, MDL_WPN_SLOT_FLD_RIGHT, MODEL_TYPE_WEAPON, weaponModel, 0);
            }
        }
        else
        {
            mdlCreateAttachedWpn(mdl, MDL_WPN_SLOT_FLD_RIGHT, MODEL_TYPE_WEAPON, weaponModel, 0);
        }
        hasMain = 1;
        break;
    case PC_KOROMARU:
        mdlCreateAttachedWpn(mdl, MDL_WPN_SLOT_FLD_RIGHT, MODEL_TYPE_WEAPON, weaponModel, 0);
        hasMain = 1;
        break;
    default:
        return;
    }
    if (hasMain == 1)
    {
        mdlAttachedWpnSetHelperId(mdl, MDL_WPN_SLOT_FLD_RIGHT, MDL_HELPER_RIGHT_HAND);
    }
    if (hasLeft == 1)
    {
        mdlAttachedWpnSetHelperId(mdl, MDL_WPN_SLOT_FLD_LEFT, MDL_HELPER_LEFT_HAND);
    }
}
#pragma pop




/* The weapon category of a type 5 model that the model tables do not list: its place in the ten listed ids
 * (46, 96, 146, 196, 246, 346, 396, 446, 497, 998; 0x0069b190), 9 for the last. Retail expands this into mdlFileAttachWeaponsForPcModel and walks
 * twenty entries of the ten: it copies the ten ids to its frame (sp+0x20, five word copies from 0x0069b190) and the loop reads sp+0x20+2*i for i < 20,
 * so entries 10..19 are the frame words behind the array (0x34 unused, variant at 0x38, category at 0x3c, the caller's frame from 0x40). An id the list does not
 * hold finds nothing unless such a word happens to equal it. The ten-entry array is the shape that matches, so it stays; a port must give the walk real
 * words to read (an optimiser treats the access past the tenth entry as unreachable and "finds" a category for every type 5 model). */
static inline u32 mdlFileFindListedCategory(Model* mdl, s32* category)
{
    s32 modelId = mdl->id;
    u16 ids[10] = { 46, 96, 146, 196, 246, 346, 396, 446, 497, 998 };
    s32 index;

    if (mdl->type != MODEL_TYPE_NPC)
    {
        return 0;
    }
    for (index = 0; index < 20; index++)
    {
        if (modelId == ids[index])
        {
            if (ids[index] != 0x3e6)
            {
                *category = index + 1;
            }
            else
            {
                *category = 9;
            }
            return 1;
        }
    }
    return 0;
}

// Provisional name: the verb / noun is the lane's wording for: If the model is a party member's field model, attach its equipped ..., no P3 string names the step
// FUN_0031BE80
u32 mdlFileAttachWeaponsForPcModel(Model* mdl)
{
    s32 category;
    s32 variant;

    category = 0;
    variant = 0;
    if (mdlFileDecodePcModelId(mdl->type, mdl->id, &category, &variant) == 1)
    {
        if (category != 0 && variant != 0)
        {
            mdlFileAttachPcNpcWeapons(mdl, category);
            return 1;
        }
        return 0;
    }
    if (mdlFileFindListedCategory(mdl, &category) == 1)
    {
        mdlFileAttachPcNpcWeapons(mdl, category);
        return 1;
    }
    return 0;
}




/* Resolve an NPC model id (placeholder ids 60000+ become the party member's current model) and format its path. */
// FUN_0031C000
void mdlFileResolveNpcModelPath(char *dst, u16 id)
{
    s32 category;
    s32 variant;
    u32 modelId;
    DatUnit *unit;
    u8 weaponType;

    modelId = id;
    category = 0;
    variant = 0;
    if (mdlFileDecodePcModelId(5, modelId, &category, &variant) == 1) {
        if (category >= 0xb) {
            K_Assert("mdlFile.c", 0x1a7);
        }
        if (category == 0) {
            sprintf(dst, "%snpc/kara.RMD", MODEL_PATH);
            return;
        }
        if ((category == 1) && (variant == 2)) {
            s16 weaponModels[8] = { 1201, 1202, 1203, 1204, 1205, 46, 1206, 46 };
            unit = datGetUnit(PC_HERO);
            weaponType = datCalcGetHeldWeaponType(unit);
            if (weaponType >= 8) {
                K_Assert("mdlFile.c", 0x1bc);
            }
            if (datGetScenarioMode() != 0) {
                modelId = 0x91;
            } else {
                modelId = (u16)weaponModels[weaponType];
            }
            printf("60002 = buki model yomikae modelno=%d\n", modelId);
        } else if ((category == 9) && (datGetScenarioMode() != 0)) {
            modelId = 0x3e6;
        } else {
            modelId = gMdlNpcCategoryModelIds[category];
        }
    }
    mdlFileFormatNpcModelPath(dst, modelId);
}
/* measured: mdlFileAttachBtlCharWeapons nd 34 -> 0 with opt_common_subs off (retail widens the weapon id for each use in the pair cases; the explicit `rightId`
 * is the one widened copy retail shares in category 1). */
#pragma push
#pragma opt_common_subs off
/* Attach the equipped weapon models to a MODEL_TYPE_BTLCHAR model (slots 0 / 1, helpers 500 / 501; the hero's single
 * weapon is a type 10 WP*_H model, the others type 7) with the same per-member rules as mdlFileAttachPcNpcWeapons;
 * returns 0 for other model types. Called when the battle unit model loads and when the field party model is created
 * or reloaded (k_unit, k_event camp reload, Kyoto NPC mode). */
// FUN_0031C1D0
u32 mdlFileAttachBtlCharWeapons(Model* mdl)
{
    char path[0x100];
    u32 leftModel;
    u16 weaponModel;
    s32 rightId;
    u32 weaponType;

    if (mdl->type != MODEL_TYPE_BTLCHAR)
    {
        return 0;
    }
    weaponModel = datGetEquipmentId(mdl->id, datGetEquipmentIdx(mdl->id, EQUIPMENT_TYPE_WEAPON));
    switch (mdl->id)
    {
    case 1:
        weaponType = (u8)datCalcGetHeldWeaponType(datGetUnit(PC_HERO));
        if (weaponType != WEAPON_TYPE_FIST && weaponType != WEAPON_TYPE_GUN)
        {
            mdlCreateAttachedWpn(mdl, MDL_WPN_SLOT_BTL_RIGHT, MODEL_TYPE_WEAPONH, weaponModel, 0);
        }
        else
        {
            if (mdlSearch(MODEL_TYPE_WEAPONH, weaponModel, 0) == 0)
            {
                if (weaponType != WEAPON_TYPE_GUN)
                {
                    sprintf(path, "%sweapon/wp%03X_R_h.RMD", MODEL_PATH, weaponModel);
                }
                else
                {
                    sprintf(path, "%sweapon/wp%03X_R.RMD", MODEL_PATH, weaponModel);
                }
                mdlCreateAttachedWpnFromPath(mdl, MDL_WPN_SLOT_BTL_RIGHT, MODEL_TYPE_WEAPONH, weaponModel, path, 0);
            }
            else
            {
                mdlCreateAttachedWpn(mdl, MDL_WPN_SLOT_BTL_RIGHT, MODEL_TYPE_WEAPONH, weaponModel, 0);
            }
            rightId = weaponModel;
            leftModel = rightId + 0x3e8;
            if (mdlSearch(MODEL_TYPE_WEAPONH, leftModel, 0) == 0)
            {
                if (weaponType != WEAPON_TYPE_GUN)
                {
                    sprintf(path, "%sweapon/wp%03X_L_h.RMD", MODEL_PATH, rightId);
                }
                else
                {
                    sprintf(path, "%sweapon/wp%03X_L.RMD", MODEL_PATH, rightId);
                }
                mdlCreateAttachedWpnFromPath(mdl, MDL_WPN_SLOT_BTL_LEFT, MODEL_TYPE_WEAPONH, leftModel, path, 0);
            }
            else
            {
                mdlCreateAttachedWpn(mdl, MDL_WPN_SLOT_BTL_LEFT, MODEL_TYPE_WEAPONH, leftModel, 0);
            }
        }
        break;
    case PC_YUKARI:
        mdlCreateAttachedWpn(mdl, MDL_WPN_SLOT_BTL_RIGHT, MODEL_TYPE_WEAPON, weaponModel, 0);
        break;
    case PC_AIGIS:
        if (mdlSearch(MODEL_TYPE_WEAPON, weaponModel, 0) == 0)
        {
            sprintf(path, "%sweapon/wp%03X_R.RMD", MODEL_PATH, weaponModel);
            mdlCreateAttachedWpnFromPath(mdl, MDL_WPN_SLOT_BTL_RIGHT, MODEL_TYPE_WEAPON, weaponModel, path, 0);
        }
        else
        {
            mdlCreateAttachedWpn(mdl, MDL_WPN_SLOT_BTL_RIGHT, MODEL_TYPE_WEAPON, weaponModel, 0);
        }
        leftModel = weaponModel + 0x3e8;
        if (mdlSearch(MODEL_TYPE_WEAPON, leftModel, 0) == 0)
        {
            sprintf(path, "%sweapon/wp%03X_L.RMD", MODEL_PATH, weaponModel);
            mdlCreateAttachedWpnFromPath(mdl, MDL_WPN_SLOT_BTL_LEFT, MODEL_TYPE_WEAPON, leftModel, path, 0);
        }
        else
        {
            mdlCreateAttachedWpn(mdl, MDL_WPN_SLOT_BTL_LEFT, MODEL_TYPE_WEAPON, leftModel, 0);
        }
        break;
    case PC_MITSURU:
        mdlCreateAttachedWpn(mdl, MDL_WPN_SLOT_BTL_RIGHT, MODEL_TYPE_WEAPON, weaponModel, 0);
        break;
    case PC_JUNPEI:
        mdlCreateAttachedWpn(mdl, MDL_WPN_SLOT_BTL_RIGHT, MODEL_TYPE_WEAPON, weaponModel, 0);
        break;
    case PC_AKIHIKO:
        if (mdlSearch(MODEL_TYPE_WEAPON, weaponModel, 0) == 0)
        {
            sprintf(path, "%sweapon/wp%03X_R.RMD", MODEL_PATH, weaponModel);
            mdlCreateAttachedWpnFromPath(mdl, MDL_WPN_SLOT_BTL_RIGHT, MODEL_TYPE_WEAPON, weaponModel, path, 0);
        }
        else
        {
            mdlCreateAttachedWpn(mdl, MDL_WPN_SLOT_BTL_RIGHT, MODEL_TYPE_WEAPON, weaponModel, 0);
        }
        leftModel = weaponModel + 0x3e8;
        if (mdlSearch(MODEL_TYPE_WEAPON, leftModel, 0) == 0)
        {
            sprintf(path, "%sweapon/wp%03X_L.RMD", MODEL_PATH, weaponModel);
            mdlCreateAttachedWpnFromPath(mdl, MDL_WPN_SLOT_BTL_LEFT, MODEL_TYPE_WEAPON, leftModel, path, 0);
        }
        else
        {
            mdlCreateAttachedWpn(mdl, MDL_WPN_SLOT_BTL_LEFT, MODEL_TYPE_WEAPON, leftModel, 0);
        }
        break;
    case PC_KEN:
        mdlCreateAttachedWpn(mdl, MDL_WPN_SLOT_BTL_RIGHT, MODEL_TYPE_WEAPON, weaponModel, 0);
        break;
    case PC_SHINJIRO_OR_METIS:
        if (datGetScenarioMode() != 0)
        {
            if (mdlSearch(MODEL_TYPE_WEAPON, weaponModel, 0) == 0)
            {
                sprintf(path, "%sweapon/wp%03X_f.RMD", MODEL_PATH, weaponModel);
                mdlCreateAttachedWpnFromPath(mdl, MDL_WPN_SLOT_BTL_RIGHT, MODEL_TYPE_WEAPON, weaponModel, path, 0);
            }
            else
            {
                mdlCreateAttachedWpn(mdl, MDL_WPN_SLOT_BTL_RIGHT, MODEL_TYPE_WEAPON, weaponModel, 0);
            }
        }
        else
        {
            mdlCreateAttachedWpn(mdl, MDL_WPN_SLOT_BTL_RIGHT, MODEL_TYPE_WEAPON, weaponModel, 0);
        }
        break;
    case PC_KOROMARU:
        mdlCreateAttachedWpn(mdl, MDL_WPN_SLOT_BTL_RIGHT, MODEL_TYPE_WEAPON, weaponModel, 0);
        break;
    }
    mdlAttachedWpnSetHelperId(mdl, MDL_WPN_SLOT_BTL_RIGHT, MDL_HELPER_RIGHT_HAND);
    mdlAttachedWpnSetHelperId(mdl, MDL_WPN_SLOT_BTL_LEFT, MDL_HELPER_LEFT_HAND);
    return 1;
}
#pragma pop

/* ---- Recovered range 0x31D600-0x357DC0 (Ghidra reference) ---- */


/* Ghidra stack/global temporaries that are referenced before a matching local declaration. */

/* Retail's VU0 colour-modulate kernel (COP2 macro mode + MMI pack).
   Unpacks two packed RGBA u32s to floats, scales each by gColorByteScale
   (1/255), multiplies, rescales by 255.0f, converts back and packs.
   VU macro-mode and MMI parallel ops cannot be expressed in C. */

/* The animation kernels spill both packed colours before entering the VU
   sequence.  Keep the loads inside the asm so those addressable spills are
   preserved instead of being folded back into integer registers. */


/* Some retail paths reserve v0 for the macro-mode sequence and spill its result. */


/* The 0x90-byte animation frames interleave their second colour spill with
   the VU kernel.  Fixed VU/GPR registers are part of the retail macro-mode
   sequence; the result is written to the caller's contiguous colour stack. */









#ifndef CONCAT44
#define CONCAT44(hi, lo) ((((u64)(hi)) << 32) | (u32)(lo))
#endif
#ifndef CONCAT11
#define CONCAT11(hi, lo) ((u16)((((u16)(u8)(hi)) << 8) | (u8)(lo)))
#endif
/* mdlEffectUpdateScreenSprite is also called with its first argument passed through. */
// Typed aliases preserve the floating-point ABI used by the particle update routine.

// Provisional name: the verb / noun is the lane's wording for: Request the sound cue data (voice / SE bank) of a model, always ..., no P3 string names the step, never ran in the 96 traced runs
// FUN_0031C7E0
u32 mdlFileRequestModelCue(Model *model)
{
    mdlCueOwnerRequestFile(&model->runtimeData.cueState.owner, model->type, model->id);
    return 1;
}




typedef struct MdlPathTable
{
    const char* const* names;
    s32 count;
} MdlPathTable;
// Provisional name: an earlier proposal called it gMdlTypeNameTables: whether it is a path table or a table of type-name lists is a wording choice
extern MdlPathTable gMdlPathTables[];

/* Builds the model file path of a model type and id (the battle character files also select the outfit variant from the equipped weapon,
 * and the scenario mode picks the form without equipment). Types without a case read the name table. */
// FUN_0031C820
u32 mdlFileFormatModelPath(u16 type, u16 id, char* dst)
{
    s16 pcId;
    s16 equipment;
    u8 weaponType;

    switch (type)
    {
    case MODEL_TYPE_BTLCHAR:
        pcId = id;
        equipment = datGetEquipmentId(pcId, datGetEquipmentIdx(pcId, EQUIPMENT_TYPE_ARMOR));
        if (id == 1)
        {
            if (datGetScenarioMode() != 0)
            {
                switch (equipment)
                {
                case ARMOR_SKY_SUNDRESS:
                    sprintf(dst, "%splayer/bc003_c0a.RMD", MODEL_PATH);
                    break;
                case ARMOR_MAID_OUTFIT_A:
                    sprintf(dst, "%splayer/bc003_c3a.RMD", MODEL_PATH);
                    break;
                case ARMOR_W_UNIFORM_AIGIS:
                    sprintf(dst, "%splayer/bc003_c4a.RMD", MODEL_PATH);
                    break;
                default:
                    if (datGetFlag(FLG_USE_AGS_ASSETS) == 1)
                    {
                        sprintf(dst, "%splayer/bc001f.RMD", MODEL_PATH);
                    }
                    else
                    {
                        sprintf(dst, "%splayer/bc001f_c9.RMD", MODEL_PATH);
                    }
                    break;
                }
            }
            else
            {
                weaponType = datCalcGetHeldWeaponType(datGetUnit(PC_HERO));
                if (weaponType == WEAPON_TYPE_1H_SWORD && datGetFlag(FLG_SEES_INVITATION_TRIGGERED) == 0 && datGetFlag(FLG_NEW_CYCLE_INITIALIZED) == 0 && mdlFileIsAltVariantUnlocked(1, 1) == 0)
                {
                    sprintf(dst, "%splayer/bc001_wp0_c9.RMD", MODEL_PATH);
                }
                else
                {
                    switch (equipment)
                    {
                    case ARMOR_BLUE_SHORTS:
                        sprintf(dst, "%splayer/bc%03X_wp%X_c0.RMD", MODEL_PATH, 1, weaponType);
                        break;
                    case ARMOR_S_OUTFIT_MAIN:
                        sprintf(dst, "%splayer/bc%03X_wp%X_c1.RMD", MODEL_PATH, 1, weaponType);
                        break;
                    case ARMOR_W_OUTFIT_MAIN:
                        sprintf(dst, "%splayer/bc%03X_wp%X_c2.RMD", MODEL_PATH, 1, weaponType);
                        break;
                    case ARMOR_S_UNIFORM_MAIN:
                        sprintf(dst, "%splayer/bc%03X_wp%X_c4.RMD", MODEL_PATH, 1, weaponType);
                        break;
                    case ARMOR_SHIRT_OF_CHIVALRY:
                        sprintf(dst, "%splayer/bc%03X_wp%X_c5.RMD", MODEL_PATH, 1, weaponType);
                        break;
                    default:
                        sprintf(dst, "%splayer/bc%03X_wp%X.RMD", MODEL_PATH, 1, weaponType);
                        break;
                    }
                }
            }
        }
        else
        {
            switch (id)
            {
            case PC_YUKARI:
                switch (equipment)
                {
                case ARMOR_PINK_BIKINI:
                    sprintf(dst, "%splayer/bc002_c0.RMD", MODEL_PATH, id);
                    break;
                case ARMOR_S_OUTFIT_YUKARI:
                    sprintf(dst, "%splayer/bc002_c1.RMD", MODEL_PATH, id);
                    break;
                case ARMOR_W_OUTFIT_YUKARI:
                    sprintf(dst, "%splayer/bc002_c2.RMD", MODEL_PATH, id);
                    break;
                case ARMOR_MAID_OUTFIT_Y:
                    sprintf(dst, "%splayer/bc002_c3.RMD", MODEL_PATH, id);
                    break;
                case ARMOR_S_UNIFORM_YUKARI:
                    sprintf(dst, "%splayer/bc002_c4.RMD", MODEL_PATH, id);
                    break;
                case ARMOR_HIGH_CUT_ARMOR:
                    sprintf(dst, "%splayer/bc002_c5.RMD", MODEL_PATH, id);
                    break;
                default:
                    if (datGetScenarioMode() != 0)
                    {
                        sprintf(dst, "%splayer/bc002f.RMD", MODEL_PATH);
                    }
                    else
                    {
                        sprintf(dst, "%splayer/bc002.RMD", MODEL_PATH);
                    }
                    break;
                }
                break;
            case PC_AIGIS:
                switch (equipment)
                {
                case ARMOR_SKY_SUNDRESS:
                    sprintf(dst, "%splayer/bc003_c0.RMD", MODEL_PATH, id);
                    break;
                case ARMOR_MAID_OUTFIT_A:
                    sprintf(dst, "%splayer/bc003_c3.RMD", MODEL_PATH, id);
                    break;
                case ARMOR_W_UNIFORM_AIGIS:
                    sprintf(dst, "%splayer/bc003_c4.RMD", MODEL_PATH, id);
                    break;
                default:
                    if (datGetScenarioMode() != 0)
                    {
                        sprintf(dst, "%splayer/bc003f.RMD", MODEL_PATH);
                    }
                    else
                    {
                        sprintf(dst, "%splayer/bc003.RMD", MODEL_PATH);
                    }
                    break;
                }
                break;
            case PC_MITSURU:
                switch (equipment)
                {
                case ARMOR_ELEGANT_BIKINI:
                    sprintf(dst, "%splayer/bc004_c0.RMD", MODEL_PATH, id);
                    break;
                case ARMOR_S_OUTFIT_MITSURU:
                    sprintf(dst, "%splayer/bc004_c1.RMD", MODEL_PATH, id);
                    break;
                case ARMOR_W_OUTFIT_MITSURU:
                    sprintf(dst, "%splayer/bc004_c2.RMD", MODEL_PATH, id);
                    break;
                case ARMOR_MAID_OUTFIT_M:
                    sprintf(dst, "%splayer/bc004_c3.RMD", MODEL_PATH, id);
                    break;
                case ARMOR_S_UNIFORM_MITSURU:
                    sprintf(dst, "%splayer/bc004_c4.RMD", MODEL_PATH, id);
                    break;
                case ARMOR_HIGH_CUT_ARMOR:
                    sprintf(dst, "%splayer/bc004_c5.RMD", MODEL_PATH, id);
                    break;
                default:
                    if (datGetScenarioMode() != 0)
                    {
                        sprintf(dst, "%splayer/bc004f.RMD", MODEL_PATH);
                    }
                    else
                    {
                        sprintf(dst, "%splayer/bc004.RMD", MODEL_PATH);
                    }
                    break;
                }
                break;
            case PC_JUNPEI:
                switch (equipment)
                {
                case ARMOR_RED_SHORTS:
                    sprintf(dst, "%splayer/bc005_c0.RMD", MODEL_PATH, id);
                    break;
                case ARMOR_S_OUTFIT_JUNPEI:
                    sprintf(dst, "%splayer/bc005_c1.RMD", MODEL_PATH, id);
                    break;
                case ARMOR_W_OUTFIT_JUNPEI:
                    sprintf(dst, "%splayer/bc005_c2.RMD", MODEL_PATH, id);
                    break;
                case ARMOR_S_UNIFORM_JUNPEI:
                    sprintf(dst, "%splayer/bc005_c4.RMD", MODEL_PATH, id);
                    break;
                case ARMOR_SHIRT_OF_CHIVALRY:
                    sprintf(dst, "%splayer/bc005_c5.RMD", MODEL_PATH, id);
                    break;
                default:
                    if (datGetScenarioMode() != 0)
                    {
                        sprintf(dst, "%splayer/bc005f.RMD", MODEL_PATH);
                    }
                    else
                    {
                        sprintf(dst, "%splayer/bc005.RMD", MODEL_PATH);
                    }
                    break;
                }
                break;
            case PC_AKIHIKO:
                switch (equipment)
                {
                case ARMOR_BLUE_SWIMWEAR:
                    sprintf(dst, "%splayer/bc007_c0.RMD", MODEL_PATH, id);
                    break;
                case ARMOR_S_OUTFIT_AKIHIKO:
                    sprintf(dst, "%splayer/bc007_c1.RMD", MODEL_PATH, id);
                    break;
                case ARMOR_W_OUTFIT_AKIHIKO:
                    sprintf(dst, "%splayer/bc007_c2.RMD", MODEL_PATH, id);
                    break;
                case ARMOR_S_UNIFORM_AKIHIKO:
                    sprintf(dst, "%splayer/bc007_c4.RMD", MODEL_PATH, id);
                    break;
                case ARMOR_SHIRT_OF_CHIVALRY:
                    sprintf(dst, "%splayer/bc007_c5.RMD", MODEL_PATH, id);
                    break;
                default:
                    if (datGetScenarioMode() != 0)
                    {
                        sprintf(dst, "%splayer/bc007f.RMD", MODEL_PATH);
                    }
                    else
                    {
                        sprintf(dst, "%splayer/bc007.RMD", MODEL_PATH);
                    }
                    break;
                }
                break;
            case PC_KEN:
                switch (equipment)
                {
                case ARMOR_BASEBALL_JERSEY:
                    sprintf(dst, "%splayer/bc008_c1.RMD", MODEL_PATH, id);
                    break;
                case ARMOR_W_OUTFIT_KEN:
                    sprintf(dst, "%splayer/bc008_c2.RMD", MODEL_PATH, id);
                    break;
                case ARMOR_S_UNIFORM_KEN:
                    sprintf(dst, "%splayer/bc008_c4.RMD", MODEL_PATH, id);
                    break;
                case ARMOR_SHIRT_OF_CHIVALRY:
                    sprintf(dst, "%splayer/bc008_c5.RMD", MODEL_PATH, id);
                    break;
                default:
                    if (datGetScenarioMode() != 0)
                    {
                        sprintf(dst, "%splayer/bc008f.RMD", MODEL_PATH);
                    }
                    else
                    {
                        sprintf(dst, "%splayer/bc008.RMD", MODEL_PATH);
                    }
                    break;
                }
                break;
            case PC_SHINJIRO_OR_METIS:
                if (datGetScenarioMode() != 0)
                {
                    sprintf(dst, "%splayer/bc009f.RMD", MODEL_PATH);
                }
                else
                {
                    switch (equipment)
                    {
                    case ARMOR_SHIRT_OF_CHIVALRY:
                        sprintf(dst, "%splayer/bc009_c5.RMD", MODEL_PATH);
                        break;
                    default:
                        sprintf(dst, "%splayer/bc009.RMD", MODEL_PATH);
                        break;
                    }
                }
                break;
            case PC_KOROMARU:
            default:
                sprintf(dst, "%splayer/bc%03X.RMD", MODEL_PATH, id);
                break;
            }
        }
        break;
    case MODEL_TYPE_ENEMY:
        sprintf(dst, "%senemy/em%03X.RMD", MODEL_PATH, id);
        break;
    case MODEL_TYPE_PERSONA:
        sprintf(dst, "%spersona/ps%03X.RMD", MODEL_PATH, id);
        break;
    case MODEL_TYPE_WEAPONH:
        sprintf(dst, "%sweapon/wp%03X_h.RMD", MODEL_PATH, id);
        break;
    case MODEL_TYPE_WEAPON:
        sprintf(dst, "%sweapon/wp%03X.RMD", MODEL_PATH, id);
        break;
    case MODEL_TYPE_ENEMYSYMBOL:
        sprintf(dst, "%ssymbol/es%03X.RMD", MODEL_PATH, id);
        break;
    case MODEL_TYPE_FLDCHAR:
        sprintf(dst, "%sfield/fc_%02d_%02d.RMD", MODEL_PATH, (id >> 8) & 0xff, id & 0xff);
        break;
    case MODEL_TYPE_NPC:
        mdlFileResolveNpcModelPath(dst, id);
        break;
    case MODEL_TYPE_PERSONAFCL:
        sprintf(dst, "%sfacilityp/fp%03X.RMD", MODEL_PATH, id);
        break;
    default:
        sprintf(dst, "%s%s", MODEL_PATH, gMdlPathTables[type].names[id]);
        break;
    }
    return 1;
}




/* Retail callers also pass the model id, though only type selects the pack format here. */
// FUN_0031d4f0
u8 mdlFileIsTypePac(u16 type, u16 id)
{
    switch (type)
    {
        case MODEL_TYPE_BTLCHAR: // fallthrough
        case MODEL_TYPE_ENEMY:   return true;
    }

    return false;
}





/* Resolve the file path of a model: BTLCHAR and ENEMY models live in packs ('.pac', RMD + sound cue data), so the
 * path from mdlFileFormatModelPath gets the pac extension (or the unlocked-variant file); other types return the
 * plain RMD path. */
// FUN_0031d530
u32 mdlFileResolvePackPath(u16 type, u16 id, char* dst)
{
    char path[0x100];
    char* name;
    s32 len;
    u32 isPac;

    switch (type)
    {
        case MODEL_TYPE_BTLCHAR:
        case MODEL_TYPE_ENEMY:
            isPac = 1;
            break;
        default:
            isPac = 0;
            break;
    }

    if (isPac == 0)
    {
        return mdlFileFormatModelPath(type, id, dst);
    }
    mdlFileFormatModelPath(type, id, path);
    len = strlen(path);
    if (!mdlFileIsAltVariantUnlocked(type, id))
    {
        path[len - 3] = 'p';
        path[len - 2] = 'a';
        path[len - 1] = 'c';
    }
    else
    {
        path[len - 4] = 'a';
        path[len - 3] = '.';
        path[len - 2] = 'p';
        path[len - 1] = 'a';
        path[len] = 'c';
        path[len + 1] = '\0';
        len++; 
    }
    while (path[len] != '\\' && path[len] != '/')
    {
        len--;
    }
    name = path + len;
    sprintf(dst, "%spack%s", MODEL_PATH, name);
    return 1;
}




// FUN_0031D6B0
u32 mdlEffectListCreate(void)
{
    u32 list;

    list = (u32)RwMalloc(4, 0x40000);
    mdlFileEffectListClear((u32 *)list);
    return list;
}




// FUN_0031D700
u32 mdlEffectListCopy(MdlEffectListNode **source)
{
    u32 copy;
    MdlEffectListNode *node;

    copy = (u32)RwMalloc(4, 0x40000);
    mdlFileEffectListClear((u32 *)copy);
    for (node = *source; node != 0; node = node->next) {
        mdlEffectListAddSharedNode((MdlEffectListNode **)copy, node, node->matrixIndex);
    }
    return copy;
}




// FUN_0031D790
void mdlEffectListDestroy(u32 *list)
{
  mdlEffectListReleaseNodes(list);

  RwFree(list);
}




// FUN_0031D7D0
void mdlFileEffectListClear(u32 *list)
{
    *list = 0;
}

/* Preserve the payload length before allocating/copying the node (nd 7 -> 0). */
#pragma push
#pragma opt_propagation off
/* Add an effect data block (copied from the file) to an effect list as a new node bound to a helper matrix index. */
// FUN_0031D7E0
MdlEffectListNode* mdlEffectListAddData(MdlEffectListNode** list, const void* source, s32 size,
                               u16 matrixIndex, u32 flags)
{
    MdlEffectListData* data;
    u32 length;
    MdlEffectListNode* node;

    length = size;
    data = RwMalloc(length + sizeof(MdlEffectListData), rwMEMHINTDUR_GLOBAL);
    data->payload = data + 1;
    data->handle = 0;
    data->flags = flags;
    data->references = 1;
    memcpy((void*)data->payload, source, length);
    node = RwMalloc(sizeof(MdlEffectListNode), rwMEMHINTDUR_GLOBAL);
    memset(node, 0, sizeof(*node));
    node->previous = 0;
    if (*list != NULL)
    {
        (*list)->previous = node;
        node->next = *list;
    }
    else
    {
        node->next = 0;
    }
    *list = node;
    node->data = data;
    node->matrixIndex = matrixIndex;
    return node;
}
#pragma pop




// FUN_0031D900
u32 mdlEffectListAddSharedNode(MdlEffectListNode **list, MdlEffectListNode *source, u16 matrixIndex)
{
    MdlEffectListNode *node;

    node = (MdlEffectListNode *)RwMalloc(sizeof(MdlEffectListNode), 0x40000);
    memset(node, 0, sizeof(MdlEffectListNode));
    node->previous = 0;
    if (*list != 0) {
        (*list)->previous = node;
        node->next = *list;
    } else {
        node->next = 0;
    }
    *list = node;
    node->data = source->data;
    node->matrixIndex = matrixIndex;
    source->data->references++;
    return (u32)node;
}

/* Move the effects of an effect list to the model's helper matrices (pose update each frame). */
// FUN_0031D9C0
void mdlEffectListUpdatePoses(MdlEffectListNode** list, Model* model)
{
    MdlEffectListNode* node;
    RwMatrix matrix;
    RwMatrix rotated;
    RtQuat rotation;

    for (node = *list; node != NULL; node = node->next) {
        if (node->handle == NULL) {
            break;
        }
        if (mdlGetHelperMatrix(model, node->matrixIndex, &matrix) == 0) {
            matrix = model->mat;
        }
        if (model->id == CHAR_EREBUS && model->type == MODEL_TYPE_ENEMY &&
            node->matrixIndex >= 5000 && node->matrixIndex < 5005) {
            RwMatrixSetIdentity(&rotated);
            rotated.pos = matrix.pos;
        } else {
            f32 length;
            RtQuatConvertFromMatrix(&rotation, &matrix);
            length = sqrtf(RtQuatModulusSquaredMacro(&rotation));
            if (length != 0.0f) {
                rotation.imag.x /= length;
                rotation.imag.y /= length;
                rotation.imag.z /= length;
                rotation.real /= length;
            }
            RtQuatConvertToMatrix(&rotation, &rotated);
            rotated.pos = matrix.pos;
        }
        mdlEffectSetMatrixPose(node->handle, &rotated);
        mdlEffectCommitAndAdvance(node->handle);
    }
}

// Provisional name: the verb / noun is the lane's wording for: Draw every effect of an effect list in the given effect layer, no P3 string names the step
// FUN_0031DC80
void mdlEffectListDrawInLayer(u8 **list, s32 mode)
{
    void *payload;
    MdlEffectListNode *node;

    node = (MdlEffectListNode *)*list;
    while (node != NULL) {
        payload = node->handle;
        if (payload != 0) {
            mdlEffectFlushInLayer(payload, mode);
        }
        node = node->next;
    }
}

// FUN_0031DCE0
void mdlEffectListCallFlagged(u32 *list, s16 unusedIndex)
{
  MdlEffectListNode *node;

  for (node = (MdlEffectListNode *)*list; node != NULL; node = node->next) {

    if ((node->handle != 0) && ((node->data->flags & 1) != 0)) {

      mdlEffectStart(node->handle);
    }


  }

  return;

}

// FUN_0031DD40
void mdlEffectListSetColor(u8 **list, const RwRGBA *color)
{
    void *payload;
    MdlEffectListNode *node;

    node = (MdlEffectListNode *)*list;
    while (node != NULL) {
        payload = node->handle;
        if (payload != 0) {
            mdlEffectSetPackedColor(payload, color);
        }
        node = node->next;
    }
}




// FUN_0031DDA0
void mdlEffectListSetUniformScale(int *list, float scale[3])
{
    MdlEffectListNode *current;
    float average;

    average = (scale[0] + scale[1] + scale[2]) / 3.0f;
    for (current = (MdlEffectListNode *)*list; current != 0; current = current->next) {
        if (current->handle != 0) {
            mdlEffectSetUniformScale(current->handle, average);
        }
    }
}

// FUN_0031DE30
void mdlEffectListReleaseNodes(u32 *list)
{
    MdlEffectListNode *current;
    MdlEffectListNode *next;

    mdlEffectListReleaseHandles(list);
    current = (MdlEffectListNode *)*list;
    while (current != 0) {
        next = current->next;
        current->data->references = current->data->references - 1;
        if (current->data->references == 0) {
            RwFree(current->data);
        }
        RwFree(current);
        current = next;
    }
    *list = 0;
}




// FUN_0031DED0
void mdlEffectListRefreshHandles(u32 *list)
{
    MdlEffectListNode *node;
    void *value;

    for (node = (MdlEffectListNode *)*list; node != NULL; node = node->next) {
        if (node->handle != 0) {
            if (node->handle == node->data->handle) {
                node->data->handle = 0;
            }
            mdlEffectDestroy(node->handle);
        }
        if (node->data->handle == 0) {
            value = mdlEffectCreateFromResource(node->data->payload);
            node->handle = value;
            node->data->handle = value;
        } else {
            value = mdlEffectClone(node->data->handle);
            node->handle = value;
        }
    }
}

// FUN_0031DF80
void mdlEffectListReleaseHandles(u32 *list)
{
    MdlEffectListNode *node;

    for (node = (MdlEffectListNode *)*list; node != NULL; node = node->next) {
        if (node->handle != 0) {
            if (node->handle == node->data->handle) {
                node->data->handle = 0;
            }
            mdlEffectDestroy(node->handle);
            node->handle = 0;
        }
    }
}




// FUN_0031DFF0
u32 mdlCreateSharedWrapper(const void *source, s32 size)
{
    MdlFileSharedResource *block;
    MdlRefWrapper *wrapper;

    block = (MdlFileSharedResource *)RwMalloc(size + sizeof(MdlFileSharedResource), 0x40000);
    block->payload = (u8 *)(block + 1);
    block->references = 1;
    memcpy(block->payload, source, size);
    wrapper = (MdlRefWrapper *)RwMalloc(sizeof(MdlRefWrapper), 0x40000);
    memset(wrapper, 0, sizeof(MdlRefWrapper));
    wrapper->resource = block;
    return (u32)wrapper;
}




// FUN_0031E0B0
u32 mdlCloneSharedWrapper(MdlRefWrapper *source)
{
    MdlRefWrapper *wrapper;

    wrapper = (MdlRefWrapper *)RwMalloc(sizeof(MdlRefWrapper), 0x40000);
    memset(wrapper, 0, sizeof(MdlRefWrapper));
    wrapper->resource = source->resource;
    wrapper->resource->references++;
    return (u32)wrapper;
}




// FUN_0031E130
void mdlReleaseSharedWrapper(MdlRefWrapper *wrapper)
{
    if (wrapper->handle != 0) {
        AfPackRelease(wrapper->handle);
    }
    wrapper->resource->references = wrapper->resource->references - 1;
    if (wrapper->resource->references == 0) {
        RwFree(wrapper->resource);
    }
    RwFree(wrapper);
}




// FUN_0031E1B0
/* All three retail callers pass the owning model, but this updater does not read it. */
void mdlRefreshSecondaryEffect(u8 *attachment, void *model)
{
    u8 *effect;

    effect = (u8 *)((MdlFileAttachment *)attachment)->handle;
    if (effect != NULL) {
        AfPackRefreshEndpoints(effect);
    }
}




// FUN_0031E1E0
/* All three retail callers pass the owning model, but this updater does not read it. */
void mdlAttachmentMarkDirty(u8 *attachment, void *model)
{
    u8 *effect;

    effect = (u8 *)((MdlFileAttachment *)attachment)->handle;
    if (effect != NULL) {
        AfPackMarkDirty(effect);
    }
}




// Provisional name: 'OnLoop' rests on its single caller mdlAnimSlotLoopCallback (the loop-restart path), and the callee it calls (AfPackNoop) is an empty reserved hook, so what an attachment does when its animation loops is not witnessed
// FUN_0031E210
/* All three retail callers pass the owning model, but this updater does not read it. */
void mdlAttachmentOnLoop(u8 *attachment, void *model)
{
    u8 *effect;

    effect = (u8 *)((MdlFileAttachment *)attachment)->handle;
    if (effect != NULL) {
        AfPackNoop(effect);
    }
}




// FUN_0031E240
/* All three retail callers pass the owning color, but this updater does not read it. */
void mdlAttachmentSetColor(u8 *attachment, void *color)
{
    u8 *effect;

    effect = (u8 *)((MdlFileAttachment *)attachment)->handle;
    if (effect != NULL) {
        AfPackSetColor(effect);
    }
}




// FUN_0031E270
void mdlSetWrapperValue(MdlFileAttachment *wrapper, u32 value)
{
  u32 resource;

  u32 result;

  resource = mdlReadResourceHeaderWord(&wrapper->resource);

  result = AfPackCreate(resource,value);

  wrapper->handle = result;

  return;

}




// FUN_0031E2C0
void mdlClearWrapperHandle(MdlFileAttachment *wrapper)
{
    if (wrapper->handle != 0) {
        AfPackRelease(wrapper->handle);
        wrapper->handle = 0;
    }
}




/* Dereferences the resource pointer then returns the first word of its payload. */ u32 mdlReadResourceHeaderWord(u32* resource);
// FUN_0031E300
/* Dereferences the resource pointer then returns the first word of its payload. */
u32 mdlReadResourceHeaderWord(u32* resource)
{
    return *(u32*)*resource;
}




/* measured: mdlFileSelectCacheSlot nd 86 -> 18 with opt_loop_invariants on (the slot table base is hoisted in front of
 * each loop) and 18 -> 0 with opt_lifetimes on (the one counter of the two loops takes a register per loop). */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
// FUN_0031E310
int mdlFileSelectCacheSlot(u16 type, u16 id)
{
    u16 i;
    s32 victim;
    u32 oldest;

    for (i = 0; i < 3U; i++) {
        if (type == gMdlCueCacheSlots[i].type && id == gMdlCueCacheSlots[i].id) {
            return i + 3;
        }
    }
    victim = -1;
    oldest = victim;
    for (i = 0; i < 3U; i++) {
        if (gMdlCueCacheSlots[i].lastUse < oldest) {
            oldest = gMdlCueCacheSlots[i].lastUse;
            victim = i;
        }
    }
    gMdlCueCacheSlots[victim].lastUse = ++gMdlCueCacheUseCounter;
    gMdlCueCacheSlots[victim].type = type;
    gMdlCueCacheSlots[victim].id = id;
    return victim + 3;
}
#pragma pop




// Provisional name: 'AltVariant' is read from the second voice / model file names (bc%03Xa.acx, the *_c9 outfit) selected by this test and from the gMdlVoiceUnlockFlags table, the story meaning of the flags is not read
// FUN_0031E420
u32 mdlFileIsAltVariantUnlocked(u16 type, u16 id)
{
    u32 available;
    s32 index;

    if (type != 1) {
        available = 0;
    } else {
        index = (u16)id;
        if (index < 2) {
            available = 0;
        } else if (gMdlVoiceUnlockFlags[index] == -1) {
            available = 0;
        } else if (datGetScenarioMode() != 0) {
            available = 1;
        } else {
            available = datGetFlag(gMdlVoiceUnlockFlags[index]);
        }
    }
    return available;
}




/* Sound cues whose ids are streamed from their own bank and must never be replaced by a memory copy.
 * Retail inlines this into mdlCueOwnerSetData: the switch default and the type != 2 test share one exit that
 * yields 0, the shape of an inlined function's return paths. mdlCueOwnerRequestFile carries the same id list as a flag. */
static inline s32 mdlCueIsStreamedOnly(u16 type, u16 id)
{
    if (type == 2) {
        switch (id) {
        case CHAR_STATUE:
        case CHAR_STATUE_117:
        case CHAR_STATUE_118:
        case CHAR_0E2:
        case CHAR_0E3:
        case CHAR_0E4:
        case CHAR_0E5:
        case CHAR_0E6:
        case CHAR_0E7:
            return 1;
        }
    }
    return 0;
}

/* measured: mdlCueOwnerRequestFile nd 29 -> 0 with opt_lifetimes on (callee-saved colouring of the owner/type/id copies) */
#pragma push
#pragma opt_lifetimes on
/* Start loading the sound cue file of a model (character voice .acx or enemy .se bank). Allocates the 0x20-byte
 * MdlCue (mode 1 for BTLCHAR voices, mode 2 for enemies) and starts the file request. */
// FUN_0031E4D0
void mdlCueOwnerRequestFile(MdlCueOwner *owner, u16 type, u16 id)
{
    MdlCue *cue;
    char path[0x100];
    s32 locked;
    u32 available;
    u8 weaponType;
    s32 index;

    locked = mdlCueIsStreamedOnly(type, id);
    if (locked == 0) {
        cue = owner->cue;
        if (cue == NULL || (cue->flags & MDL_CUE_READY) == 0) {
            switch (type) {
            case 1:
                if (cue == NULL) {
                    cue = RwMalloc(0x20, 0x40000);
                    memset(cue, 0, 0x20);
                    cue->references = 1;
                    cue->type = type;
                    cue->id = id;
                    cue->mode = 1;
                    owner->cue = cue;
                }
                if (id == 1) {
                    if (datGetScenarioMode() != 0) {
                        sprintf(path, "%splayer/bc%03Xf.acx", gModelPathPrefix, 1);
                    } else {
                        weaponType = datCalcGetHeldWeaponType(datGetUnit(PC_HERO));
                        sprintf(path, "%splayer/bc%03X_wp%X.acx", gModelPathPrefix, 1, weaponType);
                    }
                } else if (datGetScenarioMode() != 0 && id == 9) {
                    sprintf(path, "%splayer/bc%03Xf.acx", gModelPathPrefix, id);
                } else {
                    if (type != 1) {
                        available = 0;
                    } else {
                        index = id;
                        if (index < 2) {
                            available = 0;
                        } else if (gMdlVoiceUnlockFlags[index] == -1) {
                            available = 0;
                        } else if (datGetScenarioMode() != 0) {
                            available = 1;
                        } else {
                            available = datGetFlag(gMdlVoiceUnlockFlags[index]);
                        }
                    }
                    if (available == 0) {
                        sprintf(path, "%splayer/bc%03X.acx", gModelPathPrefix, id);
                    } else {
                        sprintf(path, "%splayer/bc%03Xa.acx", gModelPathPrefix, id);
                    }
                }
                owner->cue->request = H_Cdvd_Request(path, 0);
                owner->cue->flags |= MDL_CUE_REQUESTED;
                break;
            case 2:
                if (cue == NULL) {
                    cue = RwMalloc(0x20, 0x40000);
                    memset(cue, 0, 0x20);
                    cue->references = 1;
                    cue->type = type;
                    cue->id = id;
                    cue->mode = 2;
                    owner->cue = cue;
                }
                owner->cue->channel = mdlFileSelectCacheSlot(type, id);
                sprintf(path, "%senemy/em%03X.se", gModelPathPrefix, id);
                owner->cue->request = H_Cdvd_Request(path, 1);
                owner->cue->flags |= MDL_CUE_REQUESTED;
                break;
            }
        }
    }
}
#pragma pop




/* 0x100-byte header in front of each of the three sound banks of a streamed cue; the last word is the
 * size of the bank that follows (banks are aligned to 0x40). */
typedef struct MdlCueBankHeader {
    u8 unused0000[0xfc]; /* part of a whole-struct copy; no code reads it */
    s32 size; /* +0xfc */
} MdlCueBankHeader;
/* measured: mdlCueOwnerSetData nd 38 -> 0 (retail's saved-register colouring of the parameters and the chunk walk) */
#pragma push
#pragma opt_lifetimes on
/* Set a model's sound cue data from a loaded file (copy for voices, bank upload for enemy SE). */
// Provisional name: the verb / noun is the lane's wording for: Set a model's sound cue data from a loaded file (copy for voices ..., no P3 string names the step
// FUN_0031E8D0
void mdlCueOwnerSetData(MdlCueOwner *owner, u16 type, u16 id, void *data, u32 size)
{
    MdlCue *cue;
    void *copy;
    MdlCueBankHeader header;
    u8 *source;
    void *chunkData[3];
    s32 chunkSize[3];
    s32 chunkIndex;
    u8 *payload;

    if (!mdlCueIsStreamedOnly(type, id) && (owner->cue == NULL || (owner->cue->flags & MDL_CUE_READY) == 0)) {
        switch (type) {
        case 1:
            if (owner->cue == NULL) {
                cue = RwMalloc(0x20, 0x40000);
                memset(cue, 0, 0x20);
                cue->references = 1;
                cue->type = type;
                cue->id = id;
                cue->mode = 1;
                owner->cue = cue;
            }
            cue = owner->cue;
            copy = RwMalloc(size, 0x40000);
            cue->channel = (s32)copy;
            memcpy(copy, data, size);
            owner->cue->flags &= (0xffff & ~MDL_CUE_REQUESTED);
            owner->cue->flags |= MDL_CUE_READY;
            break;
        case 2:
            if (owner->cue == NULL) {
                cue = RwMalloc(0x20, 0x40000);
                memset(cue, 0, 0x20);
                cue->references = 1;
                cue->type = type;
                cue->id = id;
                cue->mode = 2;
                owner->cue = cue;
            }
            owner->cue->request = 0;
            owner->cue->channel = mdlFileSelectCacheSlot(type, id);
            source = data;
            for (chunkIndex = 0; chunkIndex < 3; chunkIndex++) {
                memcpy(&header, source, sizeof(header));
                payload = source + 0x100;
                chunkData[chunkIndex] = payload;
                chunkSize[chunkIndex] = header.size;
                source = payload + ((header.size + 0x3f) / 64) * 0x40;
            }
            H_Snd_LoadBankFromMemory((s16)owner->cue->channel, chunkData[0], chunkSize[0], chunkData[1], chunkSize[1],
                               chunkData[2], chunkSize[2]);
            owner->cue->flags |= MDL_CUE_BANK_LOAD_STARTED;
            owner->cue->flags |= MDL_CUE_REQUESTED;
            break;
        }
    }
}
#pragma pop

/* Poll the loading of a model's sound cue; returns 1 once it is ready (or absent). Returns 1 when the owner has no
 * cue, the cue is ready (flags & 1) or nothing is requested. */
// FUN_0031EBE0
u32 mdlCueOwnerPoll(MdlCueOwner *owner)
{
    MdlCue *cue;
    MdlCue *loaded;
    HCdvd *request;
    void *copy;
    void *fileData;
    u32 fileSize;
    u32 result;
    u32 size0;
    u32 size1;
    u32 size2;
    void *data0;
    void *data1;
    void *data2;

    cue = owner->cue;
    if (cue == NULL) {
        result = 1;
    } else if ((cue->flags & MDL_CUE_READY) != 0) {
        result = 1;
    } else if ((cue->flags & MDL_CUE_REQUESTED) == 0) {
        result = 1;
    } else {
        switch (cue->type) {
        case 1:
            if (H_Cdvd_IsFileLoaded(cue->request) != 0) {
                loaded = owner->cue;
                request = loaded->request;
                fileSize = request->request.fileSize;
                fileData = request->request.fileMemory;
                copy = RwMalloc(fileSize, 0x40000);
                loaded->channel = (s32)copy;
                memcpy(copy, fileData, fileSize);
                if (owner->cue->request != 0) {
                    H_Cdvd_Destroy(owner->cue->request);
                    owner->cue->request = 0;
                }
                owner->cue->flags |= MDL_CUE_READY;
                owner->cue->flags &= ~2;
                return 1;
            }
            break;
        case 2:
            if ((cue->flags & MDL_CUE_BANK_LOAD_STARTED) == 0) {
                if (H_Cdvd_IsFileLoaded(cue->request) == 0) {
                    return 0;
                }
                data0 = H_Cdvd_ArchiveGetFile(owner->cue->request, HSND_BANK_FILE_HD, &size0);
                data1 = H_Cdvd_ArchiveGetFile(owner->cue->request, HSND_BANK_FILE_BD, &size1);
                data2 = H_Cdvd_ArchiveGetFile(owner->cue->request, HSND_BANK_FILE_SQ, &size2);
                H_Snd_LoadBankFromMemory((s16)owner->cue->channel, data0, size0, data1, size1, data2, size2);
                owner->cue->flags |= MDL_CUE_BANK_LOAD_STARTED;
            } else {
                if (H_Snd_IsBankSlotReady((s16)cue->channel) == 0) {
                    return 0;
                }
                if (owner->cue->request != 0) {
                    H_Cdvd_Destroy(owner->cue->request);
                    owner->cue->request = 0;
                }
                owner->cue->flags |= MDL_CUE_READY;
                owner->cue->flags &= ~2;
                owner->cue->flags |= MDL_CUE_BANK_READY;
                owner->cue->flags &= ~8;
                return 1;
            }
            break;
        default:
            return 1;
        }
        result = 0;
    }
    return result;
}




// FUN_0031EE80
void mdlCueRetain(MdlCue **dst, MdlCue **src)
{
    MdlCue *cue;

    cue = *src;
    if (cue != 0) {
        cue->references++;
        *dst = cue;
    }
}




// FUN_0031EEB0
void mdlCueOwnerInit(MdlCueOwner *owner)
{
    owner->cue = 0;
    owner->startDelay = -1;
    owner->rampDelay = -1;
    owner->rampActive = -1;
    owner->flags |= MDL_CUE_OWNER_ENABLE_START_IDS;
}




// FUN_0031EEE0
void mdlCueRelease(MdlCue **slot)
{
    MdlCue *cue;

    cue = *slot;
    if (cue != 0) {
        if (--cue->references == 0) {
            switch (cue->mode) {
            case 1:
                if (cue->channel != 0) {
                    RwFree((void *)(cue->channel));
                }
                break;
            }
            RwFree(cue);
        }
        *slot = 0;
    }
}





/* The row comes from the weapon table (protagonist), the character table or the enemy table. */
/* measured: mdlCueOwnerStartAnimCue nd 802 -> 0 with opt_loop_invariants on (the -1 compared against the candidate ids stays in a register). */
#pragma push
#pragma opt_loop_invariants on
/* Schedule the animation slot's optional stream and ramp on the cue owner, adding the blend delay in frames.
 * Without a matching mode-2 row, slots 4 and 5 can still request a ramp. */
// Provisional name: the verb / noun is the lane's wording for: On an animation change, schedule the model's sound cue for that ..., no P3 string names the step
// FUN_0031EF80
void mdlCueOwnerStartAnimCue(MdlCueOwner* owner, s16 slot, u16 delay)
{
    MdlCue* cue;
    MdlCueRow* row;
    s32 open;
    s32* gate;
    u16 count;
    u16 i;
    u16 j;

    if ((owner->flags & MDL_CUE_OWNER_ENABLE_ANIM_CUES) && (cue = owner->cue) != NULL && (cue->flags & MDL_CUE_READY))
    {
        switch (cue->mode)
        {
        case 1:
            if (cue->type == 1)
            {
                if (cue->id == 1)
                {
                    row = &gMdlWeaponCueRows[(u8)datCalcGetHeldWeaponType(datGetUnit(PC_HERO))][slot];
                }
                else
                {
                    if (cue->id < 2)
                    {
                        open = 0;
                    }
                    else if (*(gate = &gMdlVoiceUnlockFlags[cue->id]) == -1)
                    {
                        open = 0;
                    }
                    else if (datGetScenarioMode() != 0)
                    {
                        open = 1;
                    }
                    else
                    {
                        open = datGetFlag(*gate);
                    }
                    if (open == 0)
                    {
                        row = &gMdlVoiceCueRows[owner->cue->id - 2][slot];
                    }
                    else
                    {
                        row = &gMdlVoiceCueRows[owner->cue->id + 7][slot];
                    }
                }
            }
            if ((owner->flags & MDL_CUE_OWNER_ENABLE_START_IDS) ? 1 : 0)
            {
                count = 0;
                for (i = 0; i < 3; i++)
                {
                    if (row->ids[i] != -1)
                    {
                        count++;
                    }
                }
                if (count > 0 && (slot != 2 || owner->slot != slot || H_Snd_IsChannelPlaying(3) == 0))
                {
                    owner->startType = 3;
                    owner->startDelay = row->delay + delay;
                    owner->startId = row->ids[datCalcRand(count)];
                    owner->startData = (void*)owner->cue->channel;
                }
            }
            if (row->flags != -1)
            {
                owner->rampFrom = !(row->flags & MDL_CUE_ROW_USE_COMMON_BANK);
                owner->rampTo = 0xb;
                owner->rampDelay = row->rampDelay + delay;
                owner->rampTime = (row->flags >> 16) & 0xfff;
                owner->rampFlags = row->flags;
            }
            else
            {
                owner->rampDelay = -2;
            }
            owner->slot = slot;
            return;
        case 2:
            if (cue->type == 2)
            {
                s16 index = btlBossGetAnimRecordIndex(cue->id);
                if (index != -1)
                {
                    row = &gMdlEnemyCueRows[index][slot];
                    if ((owner->flags & MDL_CUE_OWNER_ENABLE_START_IDS) ? 1 : 0)
                    {
                        count = 0;
                        for (j = 0; j < 3; j++)
                        {
                            if (row->ids[j] != -1)
                            {
                                count++;
                            }
                        }
                        if (count > 0 && (slot != 2 || owner->slot != slot || H_Snd_IsChannelPlaying(4) == 0))
                        {
                            owner->startType = 4;
                            owner->startDelay = row->delay + delay;
                            owner->startId = row->ids[datCalcRand(count)];
                            owner->startData = btlBossGetFirstPakFile();
                        }
                    }
                    if (row->flags != -1)
                    {
                        if (row->flags & MDL_CUE_ROW_USE_COMMON_BANK)
                        {
                            owner->rampFrom = 0;
                        }
                        else if (row->flags & MDL_CUE_ROW_USE_BATTLE_BANK)
                        {
                            owner->rampFrom = 1;
                        }
                        else if (row->flags & MDL_CUE_ROW_USE_CACHED_BANK)
                        {
                            owner->rampFrom = owner->cue->channel;
                        }
                        switch (owner->cue->channel)
                        {
                        case MDL_CUE_BANK_CACHE_0:
                            owner->rampTo = 1;
                            break;
                        case MDL_CUE_BANK_CACHE_1:
                            owner->rampTo = 2;
                            break;
                        case MDL_CUE_BANK_CACHE_2:
                            owner->rampTo = 3;
                            break;
                        }
                        owner->rampDelay = row->rampDelay + delay;
                        owner->rampTime = (row->flags >> 16) & 0xfff;
                        owner->rampFlags = row->flags;
                    }
                    else
                    {
                        owner->rampDelay = -2;
                    }
                    owner->slot = slot;
                    return;
                }
            }
            if (slot == 4 || slot == 5)
            {
                if (H_Snd_IsBankSlotReady((s16)owner->cue->channel) != 0)
                {
                    owner->rampFrom = owner->cue->channel;
                    owner->rampDelay = delay;
                    owner->rampTime = 0;
                    owner->rampFlags = slot - 4;
                    switch (owner->cue->channel)
                    {
                    case MDL_CUE_BANK_CACHE_0:
                        owner->rampTo = 1;
                        break;
                    case MDL_CUE_BANK_CACHE_1:
                        owner->rampTo = 2;
                        break;
                    case MDL_CUE_BANK_CACHE_2:
                        owner->rampTo = 3;
                        break;
                    }
                    owner->slot = slot;
                }
            }
            break;
        }
    }
}
#pragma pop

/* Preserve the staged ramp arguments before reading rampFrom (nd 8 -> 0). */
#pragma push
#pragma opt_propagation off
/* Per-frame update of a model's sound cue: finish loading, fire the delayed start and the ramp. */
// Provisional name: the verb / noun is the lane's wording for: Per-frame update of a model's sound cue: finish loading, fire the ..., no P3 string names the step
// FUN_0031F5C0
void mdlCueOwnerUpdate(MdlCueOwner *owner)
{
    mdlCueOwnerPoll(owner);
    if ((owner->cue != 0) && ((owner->cue->flags & MDL_CUE_READY) != 0)) {
        if (owner->startDelay >= 0) {
            if (owner->startDelay == 0) {
                H_Snd_StartMemoryStream(owner->startType, owner->startData, owner->startId);
                owner->startDelay = -1;
            } else {
                owner->startDelay--;
            }
        }
        if (owner->rampDelay >= 0) {
            if (owner->rampDelay == 0) {
                s16 rampTo = owner->rampTo;
                s16 rampTime = owner->rampTime;
                s16 rampFlags = owner->rampFlags;
                sdkSndStartStream(owner->rampFrom, rampTo, rampTime, rampFlags);
                owner->rampActive = owner->rampFrom;
                owner->rampDelay = -1;
            } else {
                owner->rampDelay--;
            }
        } else if (owner->rampDelay == -2) {
            if (owner->rampActive >= 0) {
                H_Snd_StopSeCue(owner->rampActive, owner->rampTo);
                owner->rampActive = -1;
            }
            owner->rampDelay = -1;
        }
    }
}
#pragma pop




// Provisional name: the verb / noun is the lane's wording for: Start the model cue's sound stream with the given parameters, no P3 string names the step, never ran in the 96 traced runs
// FUN_0031F6D0
void mdlCueOwnerStartStream(MdlCueOwner *owner, u16 a, u16 b, u16 c)
{
    MdlCue *cue;

    cue = owner->cue;
    if ((cue != 0) && ((cue->flags & MDL_CUE_READY) != 0) && ((cue->flags & MDL_CUE_BANK_READY) != 0)) {
        sdkSndStartStream(cue->channel, a, b, c);
    }
}




/* measured: mdlSampleTrackScalar 35 edits -> 0 with auto_inline on here: retail's sampler (0x0031F7A0) has this search
 * expanded in place, and the out-of-line copy stays for the two blend functions, which call it. */
#pragma push
#pragma auto_inline on
// FUN_0031F740
static s32 mdlFindTrackKeyIndex(MdlFileTrack *track, f32 sampleTime)
{
    s32 mid;
    s32 hi;
    s32 lo;
    s32 stride;
    u8 *base;

    lo = 0;
    hi = track->count - 1;
    stride = track->stride;
    base = track->keys;
    do {
        mid = (lo + hi + 1) >> 1;
        /* Key times use the file-provided byte stride; only the interpolation payload has a fixed key layout. */
        if (sampleTime < ((MdlFileScalarKey *)(base + stride * mid))->time) {
            mid = mid - 1;
            hi = mid;
        } else {
            lo = mid;
        }
    } while (lo < hi);
    return mid;
}
#pragma pop

/* Samples a scalar track at `time` into gMdlScalarSample0 and returns that pair as an untyped pointer: this is the
 * `begin` slot of kind 0 in the material-animation dispatch table (row 0 of gMdlMatAnimChannelDispatch at 0x0069BB10, slot type
 * MdlMatAnimBeginFn), whose return is the slot's generic work pointer; each kind's blend functions convert it to their
 * own sample type.
 * measured: mdlBlendTrackSamples 80 edits -> 0 and mdlBlendTrackWithAlpha 41 -> 0 with auto_inline on and
 * inline_max_auto_size(16) here: retail expands the sampler in both (twice in the first), each copy calling
 * mdlFindTrackKeyIndex (jal at 0x0031F884, 0x0031F910 and 0x0031F9E4), and keeps this out-of-line copy;
 * inline_max_auto_size(14) keeps the calls. */
#pragma push
#pragma auto_inline on
#pragma inline_max_auto_size(16)
/* Sample a scalar key track at a time by linear interpolation between the neighbouring keys (clamped at the last
 * key); writes the value and returns the sample block that holds the time. P4 twin mdlSampleTrackScalar. */
// FUN_0031F7A0
u8 *mdlSampleTrackScalar(MdlFileTrack *track, f32 time)
{
    s32 index;
    MdlFileScalarKey *base;

    base = (MdlFileScalarKey *)track->keys;
    index = mdlFindTrackKeyIndex(track, time);
    if ((u32)index >= (u32)(track->count - 1)) {
        gMdlScalarSample0.value = base[index].value;
    } else {
        MdlFileScalarKey *key;
        f32 x0;
        f32 y0;
        f32 x1;
        f32 y1;
        f32 ratio;
        f32 delta;

        key = base + index;
        x0 = key[0].time;
        y0 = key[0].value;
        ratio = time - x0;
        x1 = key[1].time;
        ratio = ratio / (x1 - x0);
        y1 = key[1].value;
        delta = y1 - y0;
        gMdlScalarSample0.value = y0 + delta * ratio;
    }
    gMdlScalarSample0.time = time;
    return (u8 *)&gMdlScalarSample0;
}
#pragma pop

/* Blends the samples of two scalar tracks by blendFactor into gMdlScalarSample1. Each sample pair is copied out of the
 * sampler's untyped result: retail copies it member by member (the value reloaded, then both stores, at 0x0031F8F8 and
 * 0x0031F984), which is what the copy through the cast gives; a copy of the typed global is ld/sd (11 edits). */
// FUN_0031F870
u8 *mdlBlendTrackSamples(MdlFileTrack *track, f32 sampleTime, MdlFileTrack *other, f32 otherTime, f32 blendFactor)
{
    MdlScalarSample first;
    MdlScalarSample second;
    f32 difference;

    /* kind 0's sample type: the begin slot returns the generic work pointer */
    first = *(MdlScalarSample *)mdlSampleTrackScalar(track, sampleTime);
    second = *(MdlScalarSample *)mdlSampleTrackScalar(other, otherTime);
    difference = second.value - first.value;
    gMdlScalarSample1.value = first.value + difference * blendFactor;
    return (u8 *)&gMdlScalarSample1;
}

/* Samples the scalar track at sampleTime and moves the value toward (1 - byte 3 of other / 255) by
 * otherTime. Returns the sample pair at gMdlScalarSample0.time. */
// FUN_0031F9D0
void *mdlBlendTrackWithAlpha(float sampleTime,MdlFileTrack *track,float otherTime,const RwRGBA *other)
{
    MdlScalarSample *out;
    f32 difference;
    f32 addend;

    out = (MdlScalarSample *)mdlSampleTrackScalar(track, sampleTime); /* kind 0's sample type */
    difference = 1.0f - (f32)other->a / 255.0f;
    addend = out->value;
    difference -= addend;
    out->value = addend + difference * otherTime;
    return out;
}

// FUN_0031FAF0
void mdlApplyMaterialColorRow(void *row,void *material)
{
  u32 packedColor;
  float opacity;
  u8 rgba[4];
  u32 alpha;

  packedColor = K_Clump_MatUsrDataGetInt(material,"per3modelMatColor");

  opacity = (1.0f - ((f32 *)row)[1]) * 255.0f;

  alpha = ((u8)(opacity));
  rgba[2] = (u8)packedColor;
  rgba[1] = (u8)((u32)packedColor >> 8);
  rgba[0] = (u8)((u32)packedColor >> 0x10);
  rgba[3] = (u8)alpha;

  K_Fldrc_SetMaterialColorUserData((u32)material,rgba);
  return;
}

/* Result vectors of the track samplers: sample, blend and the third result (0x00957240..0x0095726f). */
extern Code47Vec4 gMdlTrackSamples[3];

// FUN_0031FBD0
static u32 *mdlSampleVec4Track(int *table, float t)
{
  Code47Vec4 *entry;
  float fraction;
  float start;
  float value;
  float delta;
  int hi;
  int lo;
  int stride;
  u8 *keys;
  Code47Vec4 *points;
  int mid;

  keys = (u8 *)table[3];
  points = (Code47Vec4 *)keys;
  lo = 0;
  hi = *table - 1;
  stride = table[2];
  do {
    mid = (lo + hi + 1) >> 1;
    /* Key times use the file-provided byte stride; only the interpolation payload has a fixed key layout. */
    if (t < ((Code47Vec4 *)(keys + stride * mid))->x) {
      hi = --mid;
    }
    else {
      lo = mid;
    }
  } while (lo < hi);
  if ((u32)mid >= (u32)(*table - 1)) {
    gMdlTrackSamples[0].y = points[mid].y;
    gMdlTrackSamples[0].z = points[mid].z;
    gMdlTrackSamples[0].w = points[mid].w;
  }
  else {
    entry = points + mid;
    start = entry[0].x;
    fraction = t - start;
    fraction /= entry[1].x - start;
    value = entry[0].y;
    delta = entry[1].y - value;
    gMdlTrackSamples[0].y = fraction * delta + value;
    value = entry[0].z;
    delta = entry[1].z - value;
    gMdlTrackSamples[0].z = fraction * delta + value;
    value = entry[0].w;
    delta = entry[1].w - value;
    gMdlTrackSamples[0].w = fraction * delta + value;
  }
  gMdlTrackSamples[0].x = t;
  return (u32 *)&gMdlTrackSamples[0];
}

// W420 swapped mixed helper parameter declarations to integer-first order: FUN_0031fd00 nd8 -> MATCH (216/224), no collateral changes.
// FUN_0031FD00


u8 * mdlBlendVec4Tracks(float firstTime, int *track1, float secondTime, int *track2, float blend)
{
  struct Float4 { float x, y, z, w; } first;
  struct Float4 second;

  first = *(struct Float4 *)mdlSampleVec4Track(track1, firstTime);
  second = *(struct Float4 *)mdlSampleVec4Track(track2, secondTime);
  gMdlTrackSamples[1].y = blend * (second.y - first.y) + first.y;
  gMdlTrackSamples[1].z = blend * (second.z - first.z) + first.z;
  gMdlTrackSamples[1].w = blend * (second.w - first.w) + first.w;
  return (u8 *)&gMdlTrackSamples[1];
}




/* Sample a Vec4 track and blend its first three components toward a byte colour (bytes / 255) by a weight; returns
 * the sampled block. P4 twin mdlBlendTrackColorBytes. */
// FUN_0031FDE0
void *mdlBlendTrackColorBytes(u8 *track, f32 time, u8 *color, f32 weight)
{
    f32 *out;
    f32 second;
    f32 third;
    f32 first;
    f32 addend;
    f32 difference;

    out = (f32 *)mdlSampleVec4Track((int *)track, time);
    second = (f32)(u32)color[1] / 255.0f;
    third = (f32)(u32)color[2] / 255.0f;
    first = (f32)(u32)color[0] / 255.0f;

    difference = first;
    addend = out[1];
    difference -= addend;
    out[1] = (0.0f + (addend) + (weight) * (difference));

    difference = second;
    addend = out[2];
    difference -= addend;
    out[2] = (0.0f + (addend) + (weight) * (difference));

    difference = third;
    addend = out[3];
    difference -= addend;
    out[3] = (0.0f + (addend) + (weight) * (difference));
    return out;
}




// FUN_0031FF40
void mdlStoreColorBytes(void *sample, void *material)
{
    u8 *dst;

    dst = (u8 *)material + 4;
    dst[0] = (u8)(255.0f * ((f32 *)sample)[1]);
    dst[1] = (u8)(255.0f * ((f32 *)sample)[2]);
    dst[2] = (u8)(255.0f * ((f32 *)sample)[3]);
}




// FUN_00320060
u32 * mdlMatAnimChannel2BeginStub(void)
{
  return (u32 *)&gMdlTrackSamples[2];
}




// FUN_00320070
void mdlMatAnimChannel2ApplyNoop(void)
{
}




/* Blend two material-animation nodes of the same material set and apply the result to the materials. */
// FUN_00320080
void mdlMatAnimBlendNode(MdlMatAnimNode *node, f32 scale1, MdlMatAnimNode *other, f32 scale2, f32 scale3)
{
    MdlMatAnimCollector *collector;
    MdlMatAnimChannel *channel;
    MdlMatAnimChannel *otherChannel;
    MdlFrameDispatch *dispatch;
    MdlFrameDispatch *entry;
    u32 channelIndex;
    u32 entryIndex;
    u32 entryCount;
    u8 *blendWork;
    u8 *createWork;

    collector = node->table;
    if (collector == other->table) {
        entryCount = collector->count;
        for (channelIndex = 0; channelIndex < 4; channelIndex++) {
            dispatch = &gMdlMatAnimChannelDispatch[channelIndex];
            if (dispatch->apply != NULL) {
                channel = &node->channels[channelIndex];
                if (channel->data != NULL) {
                    otherChannel = &other->channels[channelIndex];
                    if (otherChannel->data != NULL) {
                        blendWork = dispatch->blend(channel, otherChannel, scale1, scale2, scale3);
                        entry = &gMdlMatAnimChannelDispatch[channelIndex];
                        for (entryIndex = 0; entryIndex < entryCount; entryIndex++) {
                            entry->apply(blendWork, collector->entries[entryIndex]);
                        }
                    } else {
                        createWork = dispatch->create(channel, scale1, &node->color, scale3);
                        entry = &gMdlMatAnimChannelDispatch[channelIndex];
                        for (entryIndex = 0; entryIndex < entryCount; entryIndex++) {
                            entry->apply(createWork, collector->entries[entryIndex]);
                        }
                    }
                }
            }
        }
    }
}




// FUN_00320230
u32 mdlMatAnimListCreate(void)
{
    u32 *head;

    head = (u32 *)RwMalloc(4, 0x40000);
    memset(head, 0, sizeof(u32));
    *head = 0;
    return (u32)head;
}




/* Free a material-animation track list: every node releases its four channel buffers and its material set reference,
 * then the nodes and the list head. P4 twin mdlMatAnimFreeList. */
// FUN_00320290
void mdlMatAnimFreeList(MdlMatAnimNode **list)
{
    MdlMatAnimNode *node;
    MdlMatAnimNode *nextNode;
    u32 channelIndex;
    MdlMatAnimChannel *channel;

    node = *list;
    while (node != NULL) {
        nextNode = (MdlMatAnimNode *)node->next;
        for (channelIndex = 0; channelIndex < 4; channelIndex++) {
            channel = &node->channels[channelIndex];
            if (channel->data != NULL) {
                RwFree(channel->data);
                channel->data = NULL;
            }
            channel->count = 0;
            channel->duration.word = 0;
            channel->stride = 0;
        }
        mdlReleaseU16Ref(node->table);
        RwFree(node);
        node = nextNode;
    }
    RwFree(list);
}





/* Scaled apply: for each node, initialises each enabled channel with the scale, then applies every table entry to that channel's working object.
 * The per-entry loop walks its own row pointer, set after the begin call, as the Persona 4 twin (FUN_0047FBF0) does. */
// FUN_00320380
void mdlMatAnimApplyScaled(MdlMatAnimNode **list, f32 scale)
{
    MdlMatAnimNode *node;
    MdlMatAnimCollector *collector;
    MdlMatAnimChannel *channel;
    MdlFrameDispatch *dispatch;
    MdlFrameDispatch *entry;
    u32 channelIndex;
    u32 entryIndex;
    u32 entryCount;
    u8 *work;

    node = *list;
    while (node != NULL) {
        collector = node->table;
        entryCount = collector->count;
        for (channelIndex = 0; channelIndex < 4; channelIndex++) {
            dispatch = &gMdlMatAnimChannelDispatch[channelIndex];
            if (dispatch->apply == NULL) {
                continue;
            }
            channel = &node->channels[channelIndex];
            if (channel->data == NULL) {
                continue;
            }
            work = dispatch->begin(channel, scale);
            entry = &gMdlMatAnimChannelDispatch[channelIndex];
            for (entryIndex = 0; entryIndex < entryCount; entryIndex++) {
                entry->apply(work, collector->entries[entryIndex]);
            }
        }
        node = (MdlMatAnimNode *)node->next;
    }
}
/* The first node of the list whose collector is `table`, or NULL. */
static inline MdlMatAnimNode *mdlMatAnimFindNodeByTable(MdlMatAnimNode **list, MdlMatAnimCollector *table)
{
    MdlMatAnimNode *node;

    node = *list;
    while (node != NULL) {
        if (node->table == table) {
            return node;
        }
        node = (MdlMatAnimNode *)node->next;
    }
    return NULL;
}

/* Apply the blend of two material-animation track lists to the model's materials. */
// Provisional name: the verb / noun is the lane's wording for: Apply the blend of two material-animation track lists to the model's ..., no P3 string names the step
// FUN_003204A0
void mdlMatAnimBlendLists(MdlMatAnimNode **list, f32 scale1, f32 scale2, f32 scale3)
{
    MdlMatAnimNode *node;
    MdlMatAnimNode *other;
    MdlMatAnimCollector *collector;
    MdlMatAnimChannel *channel;
    MdlFrameDispatch *dispatch;
    u32 channelIndex;
    u32 entryIndex;
    u32 entryCount;
    u8 *work;

    node = *list;
    while (node != NULL) {
        collector = node->table;
        other = mdlMatAnimFindNodeByTable(list, collector);
        if (other != NULL) {
            mdlMatAnimBlendNode(node, scale1, other, scale2, scale3);
        } else {
            entryCount = collector->count;
            for (channelIndex = 0; channelIndex < 4; channelIndex++) {
                dispatch = &gMdlMatAnimChannelDispatch[channelIndex];
                if (dispatch->apply != NULL) {
                    channel = &node->channels[channelIndex];
                    if (channel->data != NULL) {
                        work = dispatch->create(channel, scale1, &node->color, scale3);
                        for (entryIndex = 0; entryIndex < entryCount; entryIndex++) {
                            dispatch->apply(work, collector->entries[entryIndex]);
                        }
                    }
                }
            }
        }
        node = (MdlMatAnimNode *)node->next;
    }
}




/* For each node, applies every enabled channel's init callback with scale1, the node pivot and
 * scale2, then applies each table entry to the working object. The per-entry loop walks its own
 * row pointer, set after the create call, as in mdlMatAnimApplyScaled. */
// FUN_00320640
void mdlMatAnimApplyWithPivot(MdlMatAnimNode **list, f32 scale1, f32 scale2)
{
    MdlMatAnimNode *node;
    MdlMatAnimCollector *collector;
    MdlMatAnimChannel *channel;
    MdlFrameDispatch *dispatch;
    MdlFrameDispatch *entry;
    u32 channelIndex;
    u32 entryIndex;
    u32 entryCount;
    u8 *work;

    node = *list;
    while (node != NULL) {
        collector = node->table;
        entryCount = collector->count;
        for (channelIndex = 0; channelIndex < 4; channelIndex++) {
            dispatch = &gMdlMatAnimChannelDispatch[channelIndex];
            if (dispatch->apply == NULL) {
                continue;
            }
            channel = &node->channels[channelIndex];
            if (channel->data == NULL) {
                continue;
            }
            work = dispatch->create(channel, scale1, &node->color, scale2);
            entry = &gMdlMatAnimChannelDispatch[channelIndex];
            for (entryIndex = 0; entryIndex < entryCount; entryIndex++) {
                entry->apply(work, collector->entries[entryIndex]);
            }
        }
        node = (MdlMatAnimNode *)node->next;
    }
}




// FUN_00320770
void mdlMatAnimCopyNodeMaterial(MdlMatAnimNode **list)
{
    MdlMatAnimNode *node;
    MdlMatAnimCollector *table;
    RpMaterial *material;
    u32 entryCount;
    u32 entryIndex;

    for (node = *list; node != NULL; node = (MdlMatAnimNode *)node->next) {
        table = node->table;
        entryCount = table->count;
        for (entryIndex = 0; entryIndex < entryCount; entryIndex++) {
            material = table->entries[entryIndex];
            material->color = node->color;
            material = table->entries[entryIndex];
            material->surfaceProps = node->surface;
        }
    }
}




/* Longest channel duration over all nodes of a material-animation list (0 for an empty list). P4 twin
 * mdlMatAnimMaxDuration. */
// FUN_00320810
f32 mdlMatAnimMaxDuration(u8 **list)
{
    f32 maximumDuration;
    f32 duration;
    MdlMatAnimNode *node;
    MdlMatAnimChannel *channel;
    u32 channelIndex;

    maximumDuration = 0.0f;
    node = (MdlMatAnimNode *)(*list);
    while (node != NULL) {
        channelIndex = 0;
        while (channelIndex < 4U) {
            channel = &node->channels[channelIndex];
            if (channel->data != NULL) {
                duration = channel->duration.value;
                if (duration > maximumDuration) {
                    maximumDuration = duration;
                }
            }
            channelIndex += 1;
        }
        node = (MdlMatAnimNode *)node->next;
    }
    return maximumDuration;
}




#pragma optimization_level 2




/* Read a material colour animation chunk of the model file into a track list node. Reads one material animation chunk
 * (RMD chunk 0xf0f00080..0xf0f00083 = colour channel 0..3): a 0x14-byte header (name length, count, stride,
 * duration). */
// FUN_00320880
u32 mdlMatAnimReadChunk(RwStream *stream, MdlMatAnimNode **list, u32 chunkTag, RpClump* clump)
{
    MdlMatAnimChunkHeader header;
    MdlMatAnimSearch search;
    MdlMatAnimNode *node;
    MdlMatAnimChannel *channel;
    MdlMatAnimCollector *collector;
    MdlMatAnimCollector *table;
    RpMaterial *material;
    char nameBuffer[0x80];
    char *name;
    s32 allocated;
    u16 matchCount;
    u32 index;
    u32 dataSize;

    RwStreamRead(stream, &header, 0x14);
    if (header.nameLength < 0x80) {
        name = nameBuffer;
        allocated = 0;
    } else {
        name = RwMalloc(header.nameLength + 1, 0x40000);
        allocated = 1;
    }
    index = header.nameLength;
    RwStreamRead(stream, name, index);
    name[header.nameLength] = 0;
    matchCount = mdlMatAnimCountClumpMatches(clump, (u32)name);
    search.collector = mdlMatAnimCollectorCreate(matchCount);
    search.name = name;
    mdlMatAnimFlagClumpMatches(clump, &search);
    if (allocated != 0) {
        RwFree(name);
    }
    table = search.collector;
    node = mdlMatAnimFindNodeByTable(list, table);
    if (node == NULL) {
        node = RwMalloc(0x58, 0x40000);
        memset(node, 0, 0x58);
        for (index = 0; index < 4; index++) {
            node->channels[index].count = 0;
            node->channels[index].duration.word = 0;
            node->channels[index].stride = 0;
            node->channels[index].data = NULL;
        }
        node->next = NULL;
        node->table = mdlRetainU16Ref(table);
        collector = node->table;
        material = collector->entries[0];
        node->color = material->color;
        node->surface = material->surfaceProps;
        if (*list == NULL) {
            node->next = NULL;
            *list = node;
        } else {
            node->next = (u8 *)*list;
            *list = node;
        }
    }
    mdlReleaseU16Ref(search.collector);
    switch (chunkTag) {
    case MDL_RMD_CHUNK_MATANIM_CHANNEL0:
        channel = &node->channels[0];
        break;
    case MDL_RMD_CHUNK_MATANIM_CHANNEL1:
        channel = &node->channels[1];
        break;
    case MDL_RMD_CHUNK_MATANIM_CHANNEL2:
        channel = &node->channels[2];
        break;
    case MDL_RMD_CHUNK_MATANIM_CHANNEL3:
        channel = &node->channels[3];
        break;
    }
    dataSize = header.count * header.stride;
    if (channel->data == NULL) {
        channel->count = header.count;
        channel->duration.value = header.duration;
        channel->stride = header.stride;
        channel->data = RwMalloc(dataSize, 0x40000);
        RwStreamRead(stream, channel->data, dataSize);
    } else {
        RwStreamSkip(stream, dataSize);
    }
    return 1;
}






/* Append a material whose string user data matches the requested name. Returning NULL
 * stops the material walk for this atomic. P4 twin mdlMatAnimCollectMaterial. */
// FUN_00320BA0
RpMaterial *mdlMatAnimCollectMaterial(RpMaterial *material, const MdlMatAnimSearch *search)
{
    s32 arrayCount;
    s32 dataCount;
    s32 arrayIndex;
    s32 dataIndex;
    RpUserDataArray *userData;
    char *name;
    char *data;

    arrayCount = RpMaterialGetUserDataArrayCount(material);
    arrayIndex = 0;
    while (arrayIndex < arrayCount) {
        userData = RpMaterialGetUserDataArray(material, arrayIndex);
        name = RpUserDataArrayGetName(userData);
        if (strcmp(name, "name") == 0) {
            dataCount = func_0048ef30(userData);
            dataIndex = 0;
            while (dataIndex < dataCount) {
                if (RpUserDataArrayGetFormat(userData) == rpSTRINGUSERDATA) {
                    data = func_0048ef80(userData, dataIndex);
                    if (strcmp(search->name, data) == 0) {
                        mdlAppendU32Entry(search->collector, material);
                        return NULL;
                    }
                }
                dataIndex++;
            }
        }
        arrayIndex++;
    }
    return material;
}




// FUN_00320CF0
void *mdlMatAnimFlagMatchedAtomic(void *atomic, void *context)
{
    RpGeometry *geometry;
    s32 materialCount;
    s32 materialIndex;

    geometry = ((struct RpAtomic *)atomic)->geometry;
    materialCount = geometry->matList.numMaterials;
    for (materialIndex = 0; materialIndex < materialCount; materialIndex++) {
        if (mdlMatAnimCollectMaterial(geometry->matList.materials[materialIndex], context) == NULL) {
            geometry->flags |= rpGEOMETRYMODULATEMATERIALCOLOR;
            break;
        }
    }
    return atomic;
}

// FUN_00320DA0
void *mdlMatAnimFlagClumpMatches(void *clump, MdlMatAnimSearch *search)
{
    RpClumpForAllAtomics(clump, mdlMatAnimFlagMatchedAtomic, search);
    return clump;
}





/* W414 probes: declaration/type and geometry-alias variants left FUN_00320de0 at nd17/396/400; reverted. */
/* Atomic callback: for each material of the atomic, adds one to the counter at +4 of the stack result when a user-data string matches the name; each material counts once. Returns the atomic. */
// FUN_00320DE0
void *mdlMatAnimCountAtomicMatch(void *atomic, void *context)
{
    s32 arrayCount;
    s32 dataCount;
    void *material;
    RpUserDataArray *userData;
    s32 materialCount;
    s32 i;
    s32 j;
    s32 k;
    u8 *list;

    list = (u8 *)((struct RpAtomic *)atomic)->geometry;
    materialCount = ((struct RpGeometry *)list)->matList.numMaterials;
    i = 0;
    while (i < materialCount) {
        material = (void *)((u32 *)((struct RpGeometry *)list)->matList.materials)[i];
        arrayCount = RpMaterialGetUserDataArrayCount(material);
        j = 0;
        while (j < arrayCount) {
            userData = RpMaterialGetUserDataArray(material, j);
            if (strcmp(RpUserDataArrayGetName(userData), "name") == 0) {
                dataCount = func_0048ef30(userData);
                k = 0;
                while (k < dataCount) {
                    if (RpUserDataArrayGetFormat(userData) == rpSTRINGUSERDATA &&
                        strcmp((char *)((MdlMatAnimMatchCount *)context)->name,
                               func_0048ef80(userData, k)) == 0) {
                        ((MdlMatAnimMatchCount *)context)->count = ((MdlMatAnimMatchCount *)context)->count + 1;
                        break;
                    } else {
                        k++;
                    }
                }
            }
            j++;
        }
        i++;
    }
    return atomic;
}

// FUN_00320F70
u16 mdlMatAnimCountClumpMatches(void *clump, u32 nameAddress)
{
    struct {
        u32 input;
        u16 output;
    } stack;

    stack.input = nameAddress;
    stack.output = 0;
    RpClumpForAllAtomics(clump, mdlMatAnimCountAtomicMatch, &stack);
    return stack.output;
}




// FUN_00320FB0
MdlMatAnimCollector *mdlMatAnimCollectorCreate(u16 capacity)
{
    MdlMatAnimCollector *list;

    list = RwMalloc(capacity * sizeof(RpMaterial *) + sizeof(MdlMatAnimCollector), 0x40000);
    list->entries = (RpMaterial **)(list + 1);
    list->count = 0;
    list->references = 1;
    list->capacity = capacity;
    return list;
}




// FUN_00321010
void mdlReleaseU16Ref(MdlMatAnimCollector *wrapper)
{
    wrapper->references = wrapper->references - 1;
    if (wrapper->references == 0) {
        RwFree(wrapper);
    }
}

// FUN_00321050
MdlMatAnimCollector *mdlRetainU16Ref(MdlMatAnimCollector *wrapper)
{
    wrapper->references = wrapper->references + 1;
    return wrapper;
}

// FUN_00321070
void mdlAppendU32Entry(MdlMatAnimCollector *list, RpMaterial *material)
{
    list->entries[list->count] = material;
    list->count++;
}




// FUN_003210A0
RwTexture *mdlEffectGetTexture(u32 index)
{
    return gEffectTextures[(u16)index];
}




// FUN_003210C0
RwTexture *mdlFileCreateTmxTexture(const TmxHeader *image)
{
    RwTexture *texture;
    u32 status;

    texture = RwTextureCreate(uttmxCreateRasterFromTmx(image));
    status = texture->filterAddressing;
    status = (status & 0xffffff00) | 2;
    texture->filterAddressing = status;
    status = (status & 0xffff00ff) | 0x1100;
    texture->filterAddressing = status;
    return texture;
}

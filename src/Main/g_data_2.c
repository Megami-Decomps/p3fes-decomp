#include "Event/Fcl/fclShopTypes.h"
#include "Kernel/h_memcard.h"
/* Retail has one source file for this unit: every K_ASSERT here names "g_data.c" (0x5e3098). */
#line 1 "g_data.c"
#include "rw/rwplcore.h"
#include "include_asm.h"

#include "Main/g_data.h"
#include "Main/datSkill.h"
#include "Main/Battle/Data/datPersona.h"
#include "Battle/btlSkillData.h"
#include "Kosaka/k_assert.h"
#include "temporary.h"

#include "Main/Battle/Data/datCalc.h"
#include "Battle/btlCallsCommon.h"
#include "Battle/btlMain.h"
#include "Main/Battle/Data/datCalc.h"
#include "Battle/btlUnit.h"
#include "Script/scrTraceCode.h"
#include "datCalendar.h"
#include "Scene/mt_scene.h"
#include "Kosaka/Field/k_dungeon.h"
#include "pcId.h"
#include "Main/g_dataSaveIds.h"
#include "Main/Battle/Data/datPersonaTypes.h"

#define SOCIAL_DATA_POINTS_OFFSET 0xD2
#define SOCIAL_DATA_COUNTER_OFFSET 0xD6
s32 fclCombineGetArrivalMessage(u32 personaId);
#include "Camp/h_camp.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "h_cdvd.h"
#include "h_maestro.h"
#include "h_snd.h"
#include "Utils.h"
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */
typedef u8 undefined1;
typedef u16 undefined2;
typedef u32 undefined4;
typedef u64 undefined8;
typedef int bool;
typedef unsigned long ulong;
#define CAMP_PTR64(value) ((undefined8)(uintptr_t)(value))




typedef unsigned long long u64;
typedef int bool;
#define true 1
#define false 0

extern int memcmp(const void* left, const void* right, u32 size);
extern void qsort(void* base, u32 count, u32 width, int (*compare)(const void*, const void*));
extern int printf(const char* fmt, ...);
extern int sprintf(char* dst, const char* fmt, ...);
extern s16 fclShopGetRequestSortKey(s16 requestId);
extern u32 fclShopRequestWantsEnemyDefeat(s16 id, s16 charId);
extern void fclShopFillStockSnapshot(s32 shopIndex, FclShopStockResult* out);
void datApplySaveChunk(u32 saveType, u32 id, u32 size, const void* data);
void datApplyOtherGameSaveChunk(u32 saveType, u32 id, u32 size, const void* data);
u32 datGetNewGameCycle(void);
int datCompareRequestSlots(const void* leftArg, const void* rightArg);
u32 datCheckShopStockHistoryChange(s32 index, const FclShopStockResult* fresh);


static const s32 sDatPcSkillFlagIndices[11][2] = // 005e3840
{
    { 0, 0 },
    { 2702, 2703 },
    { 2608, 2626 },
    { 2609, 2627 },
    { 2610, 2628 },
    { 2611, 2629 },
    { 2612, 2630 },
    { 2613, 2631 },
    { 2614, 2632 },
    { 2615, 2633 },
    { 2616, 2634 },
};


extern u32 gNewGameCycleCount[];
extern void* gDatChunkDestUnit;
extern void* gDatChunkDestCompendium;
extern void* gDatChunkDestFlags;
extern void* gDatChunkDestCharIdBits;

extern u8 (*gDatEffectStatBonusRows)[5];

#define PTRP(addr) (*(u8**)(addr))

/* The retail data tables are deliberately kept at their original addresses. */
typedef struct ResourceEntry
{
    u16 id;
    u16 pad_02;
    u8 data[0x10];
} ResourceEntry;

typedef struct DateRecord
{
    u8 month;
    u8 day;
    s16 year;
    s32 serial;
} DateRecord;











// FUN_00177A90


void* datGetSavedEquipmentPtr(u16 pcId, s32 index)
{
    s32 adjustedPcId;
    DatPc* pc;

    adjustedPcId = pcId - 2;
    K_ASSERT(adjustedPcId >= 0 && adjustedPcId < 10, 0xf22);
    K_ASSERT(index >= 0 && index < 4, 0xf23);

    pc = &gPcs[2];
    return &pc[adjustedPcId].savedEquipments[index];
}

/* W357 pragma sweep: datBuildSaveImage default nd3325/object4636; loop_invariants on nd3322/object4636; lifetimes on nd3321/object4636; common_subs off nd3176/object4704; common+loop nd3177/object4704; common+lifetimes nd3175/object4704 retained; loop+lifetimes nd3320/object4636; all three nd3176/object4704; window 4736. */
// FUN_00177B50
void datClearSavedEquipmentSlot(int pcId, int index)
{
    gPcs[pcId].savedEquipments[index].id = 0;
}

// FUN_00177B90
void datSaveWornEquipment(u32 pcId, int dstIndex, int srcIndex)
{
    DatPc* pcs;
    DatPc* pc;

    pcs = &gPcs[2];
    pc = &pcs[(pcId & 0xffff) - 2];
    memcpy(&pc->savedEquipments[dstIndex], &pc->equipments[srcIndex], sizeof(DatEquipment));
}
 
// FUN_00177C10
void datMarkPartyEquipmentPlayerSupplied(int pcId, int slot)
{
    pcId -= 2;
    gPartyPcs[pcId].slotFlags[slot] |= 1;
}


// FUN_00177C50
void datClearPartyEquipmentPlayerSupplied(int pcId, int slot)
{
    pcId -= 2;
    gPartyPcs[pcId].slotFlags[slot] &= ~1;
}

// FUN_00177CA0
u32 datIsPartyEquipmentPlayerSupplied(int pcId, int slot)
{
    pcId -= 2;
    return gPartyPcs[pcId].slotFlags[slot] & 1;
}

/* W357 pragma sweep: datAddSocialLinkDate default nd121/object296; loop_invariants on nd55/object296; lifetimes on nd118/object296; loop+lifetimes nd0/object296 retained; window 304. */
// FUN_00177ce0
void datSetEquipPresetLevel(s32 pcId, u32 level)
{
    gPcs[pcId].equipPresetLevel = level;
}

/* W357 measured optimization_level 1: without nd5/object96 (MISMATCH), with nd0/object96 (MATCH); retained. */
// FUN_00177d10
u32 datGetEquipPresetLevel(s32 pcId)
{
    return gPcs[pcId].equipPresetLevel;
}

// FUN_00177d40
void datAllocHeroEquipmentBag(void)
{
    gGlobalWork.heroEquip.equipments = (DatEquipment*)RwCalloc(300, 0x14, 0x40000);
    gGlobalWork.heroEquip.itemCounts = (u16*)RwCalloc(300, 2, 0x40000);
}

/* W419 DAT_00960184 first two loads via _sda: nd3098/object4696/window4736 (65.97%) vs baseline nd3175/object4704 (67.49%); retained. */
/* Save slot header, written right after the save type word. */
typedef struct DatSaveHeader
{
    s16 days;       // 0x00. Days since Apr 5
    s16 time;       // 0x02
    s32 playTime;   // 0x04
    s8 level;       // 0x08
    s8 difficulty;  // 0x09. 0 normal, 1 easy (FLG_DIFFICULTY_EASY), 2 hard (FLG_DIFFICULTY_HARD)
    s8 cycleCount;  // 0x0a. New Game+ cycle count
    u8 unused000b;      // 0x0b. Nothing writes it (non-zero in 1 of 24 retail saves)
    s8 firstName[0x12]; // 0x0c
    s8 secondName[0x12]; // 0x1e
    s8 fldMajor;    // 0x30
    s8 fldMinor;    // 0x31
    s16 checksum;   // 0x32. Byte sum of the first 0x32 bytes
} DatSaveHeader;

typedef char DatSaveHeaderSizeCheck[(sizeof(DatSaveHeader) == 0x34) ? 1 : -1];


/* One save chunk: id word, size word, data. cursor and offset advance together. */
#define SAVE_CHUNK(chunkIdValue, data, dataSize) \
    do { \
        chunkId = (chunkIdValue); \
        memcpy(cursor, &chunkId, 4); \
        chunkSize = (dataSize); \
        memcpy(cursor + 4, &chunkSize, 4); \
        memcpy(cursor + 8, (data), (dataSize)); \
        cursor += 8 + (dataSize); \
        offset += 8 + (dataSize); \
    } while (0)

#pragma push
#pragma opt_loop_invariants on
/* Builds the save image in a fresh 0x20000 byte buffer: the save type word, the 0x34 byte slot header, then the chunks (id, size, data) of every
 * persistent block, the ten party records, a checksum chunk and the -1 end marker. *outSize receives the used size. measured: opt_loop_invariants on
 * hoists the base of the name copies; the offsets before the party loop fold into constants because cursor and offset advance together by
 * literal sizes (a chunk size read back from its stack slot did not fold); the party records are gPartyPcs[i] (gPcs[i + 2] adds the bias first). */
// FUN_00177db0
void* datBuildSaveImage(u32 saveType, s32* outSize)
{
    DatSaveHeader header;
    u8* buffer;
    u8* cursor;
    u8* body;
    u32 chunkId;
    u32 chunkSize;
    u8 bodySum;
    u8 headerSum;
    u8* headerBytes;
    s32 offset;
    u32 i;
    u32 charIndex;
    u32 sumIndex;
    u32 bodyIndex;

    gGlobalWork.savedFldMajorId = gMtScene->fldMajorId;
    gGlobalWork.savedFldMinorId = gMtScene->fldMinorId;
    gGlobalWork.savedDungeonFloor = K_FldDungeon_GetCurrentFloor();
    buffer = RwCalloc(1, 0x20000, 0x40000);
    chunkId = 0;
    cursor = buffer;
    offset = 0;
    memcpy(cursor, &saveType, 4);
    cursor += 4;
    offset += 4;
    header.playTime = gGlobalWork.auxData[47];
    header.days = gGlobalWork.calendarWork.daysSinceApr5;
    header.time = gGlobalWork.calendarWork.time;
    for (charIndex = 0; charIndex < 0x12; charIndex++) {
        header.firstName[charIndex] = gGlobalWork.heroName[charIndex];
    }
    for (charIndex = 0; charIndex < 0x12; charIndex++) {
        header.secondName[charIndex] = gGlobalWork.heroName[charIndex + 0x12];
    }
    header.fldMajor = gMtScene->fldMajorId;
    header.fldMinor = gMtScene->fldMinorId;
    header.level = datGetLevelFromExp_impl(gGlobalWork.heroStatus.exp);
    header.cycleCount = datGetNewGameCycle();
    /* Word 152 contains both difficulty bits. This header prioritizes Hard over Easy. Header +0x32 stores
     * an 8-bit sum of +0..+0x31 in 16 bits, including the unwritten byte at +0xb. Do not regenerate it from
     * named fields alone. */
    if (gGlobalWork.flags[152] & FLG_MASK_DIFFICULTY_HARD) {
        header.difficulty = 2;
    } else if (gGlobalWork.flags[152] & FLG_MASK_DIFFICULTY_EASY) {
        header.difficulty = 1;
    } else {
        header.difficulty = 0;
    }
    headerBytes = (u8*)&header;
    headerSum = 0;
    for (sumIndex = 0; sumIndex < 0x32; sumIndex++) {
        headerSum += headerBytes[sumIndex];
    }
    header.checksum = headerSum;
    memcpy(cursor, &header, 0x34);
    cursor += 0x34;
    offset += 0x34;
    body = cursor;
    SAVE_CHUNK(SAVE_CHUNK_HERO_NAME, gGlobalWork.heroName, 0x24);
    SAVE_CHUNK(SAVE_CHUNK_HERO_UNIT_AND_STATS, &gGlobalWork.heroUnit, 0x50);
    SAVE_CHUNK(SAVE_CHUNK_SOCIAL_LINK_BLOCK, &gGlobalWork.heroStatus.socialLink, 0x508);
    SAVE_CHUNK(SAVE_CHUNK_HERO_STATUS_UNK_51C, gGlobalWork.heroStatus.unk_51c, 0x10);
    SAVE_CHUNK(SAVE_CHUNK_HERO_EQUIPMENT_INDEX, gGlobalWork.heroEquip.equipmentsIdx, 8);
    SAVE_CHUNK(SAVE_CHUNK_HERO_EQUIPMENT, gGlobalWork.heroEquip.equipments, 0x1770);
    SAVE_CHUNK(SAVE_CHUNK_HERO_ITEM_COUNTS, gGlobalWork.heroEquip.itemCounts, 0x258);
    SAVE_CHUNK(SAVE_CHUNK_CALENDAR_DAYS, &gGlobalWork.calendarWork.daysSinceApr5, 2);
    SAVE_CHUNK(SAVE_CHUNK_CALENDAR_TIME, &gGlobalWork.calendarWork.time, 1);
    SAVE_CHUNK(SAVE_CHUNK_CALENDAR_SKIP_TO_TARGET, &gGlobalWork.calendarWork.skipToTarget, 4);
    SAVE_CHUNK(SAVE_CHUNK_CALENDAR_DAYS_SKIP_TARGET, &gGlobalWork.calendarWork.daysSkipTarget, 2);
    SAVE_CHUNK(SAVE_CHUNK_CALENDAR_TIME_SKIP_TARGET, &gGlobalWork.calendarWork.timeSkipTarget, 1);
    SAVE_CHUNK(SAVE_CHUNK_CALENDAR_DATES, gGlobalWork.calendarWork.dates, 0x400);
    SAVE_CHUNK(SAVE_CHUNK_HERO_PERSONA_EQUIPPED, &gGlobalWork.heroPersona.equippedPersona, 2);
    SAVE_CHUNK(SAVE_CHUNK_HERO_PERSONAS, gGlobalWork.heroPersona.personas, 0x270);
    SAVE_CHUNK(SAVE_CHUNK_COMPENDIUM, gGlobalWork.compendium, 0x3400);
    SAVE_CHUNK(SAVE_CHUNK_FLAGS, gGlobalWork.flags, 0x2c0);
    SAVE_CHUNK(SAVE_CHUNK_MONEY, &gGlobalWork.heroMoney, 4);
    SAVE_CHUNK(SAVE_CHUNK_PARTY_IDS, gGlobalWork.partyIds, 8);
    SAVE_CHUNK(SAVE_CHUNK_TOTAL_BATTLES, &gGlobalWork.totalBtl, 4);
    SAVE_CHUNK(SAVE_CHUNK_FLD_MAJOR_ID, &gGlobalWork.savedFldMajorId, 4);
    SAVE_CHUNK(SAVE_CHUNK_FLD_MINOR_ID, &gGlobalWork.savedFldMinorId, 4);
    SAVE_CHUNK(SAVE_CHUNK_DUNGEON_FLOOR, &gGlobalWork.savedDungeonFloor, 4);
    SAVE_CHUNK(SAVE_CHUNK_CHAR_ID_BITS, gGlobalWork.charIdBits, 0x2c);
    SAVE_CHUNK(SAVE_CHUNK_AUX_DATA, gGlobalWork.auxData, 0x200);
    SAVE_CHUNK(SAVE_CHUNK_SHOP_DELIVERY, gGlobalWork.shopDelivery, 0x1c);
    SAVE_CHUNK(SAVE_CHUNK_REQUEST_SLOTS, gGlobalWork.requestSlots, 0x10);
    SAVE_CHUNK(SAVE_CHUNK_FAREWELL_VARIANTS, gGlobalWork.farewellVariants, 8);
    SAVE_CHUNK(SAVE_CHUNK_PAIR_COUNTER_SEQ, &gGlobalWork.pairCounterSeq, 4);
    SAVE_CHUNK(SAVE_CHUNK_PAIR_COUNTERS, gGlobalWork.pairCounters, 0x100);
    SAVE_CHUNK(SAVE_CHUNK_SHOP_STOCK_HISTORY, gGlobalWork.shopStockHistory, 0x90);
    SAVE_CHUNK(SAVE_CHUNK_KNOWN_AFFINITY_BITS, gGlobalWork.knownAffinityBits, 0x1a8);
    /* Both time tags copy the same byte. Normal restore applies size-one occurrences in stream order. All ten
     * party records follow; a serialized group is not proof of a playable character. */
    SAVE_CHUNK(SAVE_CHUNK_CALENDAR_TIME_COPY, &gGlobalWork.calendarWork.time, 1);
    SAVE_CHUNK(SAVE_CHUNK_NEW_GAME_CYCLES, gNewGameCycleCount, 4);
    SAVE_CHUNK(SAVE_CHUNK_SCENARIO_INDEX, &gGlobalWork.scenarioIndex, 4);
    for (i = 0; i < 10; i++) {
        SAVE_CHUNK(SAVE_CHUNK_PARTY_GROUP1_UNK_00 + (i << 8), &gPartyPcs[i].unk_00, 4);
        SAVE_CHUNK(SAVE_CHUNK_PARTY_GROUP1_UNIT + (i << 8), &gPartyPcs[i].unit, DAT_SAVE_PC_UNIT_SPAN);
        SAVE_CHUNK(SAVE_CHUNK_PARTY_GROUP1_EQUIPMENT_INDEX + (i << 8), gPartyPcs[i].equipmentsIdx, 8);
        SAVE_CHUNK(SAVE_CHUNK_PARTY_GROUP1_EQUIPMENT + (i << 8), gPartyPcs[i].equipments, 0x50);
        SAVE_CHUNK(SAVE_CHUNK_PARTY_GROUP1_ITEM_SLOTS + (i << 8), gPartyPcs[i].itemSlots, 0x30);
        SAVE_CHUNK(SAVE_CHUNK_PARTY_GROUP1_PERSONA + (i << 8), &gPartyPcs[i].persona, 0x34);
        SAVE_CHUNK(SAVE_CHUNK_PARTY_GROUP1_SLOT_FLAGS_A + (i << 8), &gPartyPcs[i].slotFlags[0], 0x10);
        SAVE_CHUNK(SAVE_CHUNK_PARTY_GROUP1_SLOT_FLAGS_B + (i << 8), &gPartyPcs[i].slotFlags[4], 0x10);
        SAVE_CHUNK(SAVE_CHUNK_PARTY_GROUP1_SAVED_EQUIPMENT + (i << 8), gPartyPcs[i].savedEquipments, 0x50);
        SAVE_CHUNK(SAVE_CHUNK_PARTY_GROUP1_ALT_EQUIPMENT + (i << 8), gPartyPcs[i].altEquipments, DAT_SAVE_PC_ALT_SPAN);
        SAVE_CHUNK(SAVE_CHUNK_PARTY_GROUP1_EQUIP_PAIRS + (i << 8), gPartyPcs[i].equipPairs, 0x50);
        SAVE_CHUNK(SAVE_CHUNK_PARTY_GROUP1_EQUIP_PRESET_LEVEL + (i << 8), &gPartyPcs[i].equipPresetLevel, 4);
    }
    SAVE_CHUNK(SAVE_CHUNK_EQUIPMENT_STOCK, gEquipmentStock, 0x190);
    /* Preserve all 600 bytes at DatNameWork+0x70. Normal restore requires the exact size and rebuilds the
     * three leading names separately. */
    SAVE_CHUNK(SAVE_CHUNK_NAME_WORK, gDatNameWork.saveBlock, 0x258);
    /* In the observed type-3 save images, tag 0x2000 at 0x8d49 holds the one-byte sum over [0x38, 0x8d49).
     * Only the -1 word follows that chunk. */
    bodySum = 0;
    for (bodyIndex = 0; bodyIndex < offset - 0x38; bodyIndex++) {
        bodySum += body[bodyIndex];
    }
    SAVE_CHUNK(0x2000, &bodySum, 1);
    chunkId = -1;
    memcpy(cursor, &chunkId, 4);
    offset += 4;
    *outSize = offset;
    printf("save size = %d \n", offset);
    return buffer;
}
#pragma pop

/* Applies a loaded save image: walks its chunks (id, size, data) up to the end marker and hands each to
 * datApplySaveChunk (or datApplyOtherGameSaveChunk in the other-game mode), then rebuilds gDatNameWork from the hero name.
 * Check restored HP immediately after normal chunk application: later field entry can revive a party member at 1 HP
 * if DEAD and FLG_FIELD_REVIVE_DEAD_PC are both set. */
// FUN_00179030
void datApplySaveImage(u32 saveType, void* stream, s32 streamSize)
{
    u8* cursor = (u8*)stream;
    u32 id;
    u32 size;

    if (saveType >= 2) cursor += 0x34;
    for (;;)
    {
        memcpy(&id, cursor, 4);
        printf((const char*)" extract data ID = %08X\n", id);
        if (id == 0xffffffff || id == 0x2000) break;
        memcpy(&size, cursor + 4, 4);
        cursor += 8;
        if (gMcOtherGameSaveMode != 0)
            datApplyOtherGameSaveChunk(saveType, id, size, cursor);
        else
            datApplySaveChunk(saveType, id, size, cursor);
        cursor += size;
    }
    if (gMcOtherGameSaveMode == 0)
    {
        memset(gDatNameWork.firstName, 0, 0x12);
        memset(gDatNameWork.secondName, 0, 0x12);
        memset(gDatNameWork.fullName, 0, 0x24);
        memcpy(gDatNameWork.firstName, gGlobalWork.heroName, 0x12);
        memcpy(gDatNameWork.secondName, &gGlobalWork.heroName[0x12], 0x12);
        sprintf(gDatNameWork.fullName, "%s %s", gDatNameWork.secondName, gDatNameWork.firstName);
    }
}

/* Input starts after type. Below 0x1000 bytes fails; types below 3 otherwise pass here. For type >= 3 skip
 * the header and walk nonempty chunks until the first checksum. Compare its data byte to the low byte of the
 * preceding body sum. The consumed-length test is not a full bounds check; this does not validate the schema,
 * header sum, checksum size or trailer. Apply walks separately. */
// FUN_001791d0
bool datVerifySaveImage(u32 saveType, const void* stream, s32 streamSize)
{
    u32 consumed;
    const u8* start;
    const u8* cursor;
    u32 limit;
    u32 id;
    u32 size;
    u32 checksum;
    u32 i;
    u8 stored;

    cursor = (const u8*)stream;
    start = (const u8*)stream;
    if (streamSize < 0x1000) return false;
    if (saveType >= 2)
    {
        cursor += 0x34;
        start = cursor;
    }
    if (saveType >= 3)
    {
        consumed = 0;
        limit = (u32)(streamSize - 0x34);
        for (;;)
        {
            memcpy(&id, cursor, 4);
            if (id == 0xffffffff)
                break;
            if (id == 0x2000)
            {
                checksum = 0;
                for (i = 0; i < consumed; i++)
                    checksum = (checksum + start[i]) & 0xff;
                memcpy(&size, cursor + 4, 4);
                memcpy(&stored, cursor + 8, 1);
                return ((u32)((u8)checksum ^ stored) < 1);
            }
            memcpy(&size, cursor + 4, 4);
            if (size == 0)
                return false;
            cursor += 8;
            cursor += size;
            consumed += 8;
            consumed += size;
            if (consumed < limit)
                continue;
            return false;
        }
        return false;
    }
    return true;
}

// FUN_00179360
void datApplySaveChunk(u32 saveType, u32 id, u32 size, const void* data)
{
    u32 group;
    (void)saveType;

    /* Scalar records: retail bodies 0x179ad8..0x17a01c. */
    switch (id)
    {
        case SAVE_CHUNK_HERO_NAME:
            if (size == 0x24) memcpy(gGlobalWork.heroName, data, 0x24);
            break;
        case SAVE_CHUNK_HERO_UNIT_AND_STATS:
            if (size == 0x50) memcpy(&gGlobalWork.heroUnit, data, 0x50);
            break;
        case SAVE_CHUNK_SOCIAL_LINK_BLOCK:
            if (size == 0x508) memcpy(&gGlobalWork.heroStatus.socialLink, data, 0x508);
            break;
        case SAVE_CHUNK_HERO_STATUS_UNK_51C:
            if (size == 0x10) memcpy(gGlobalWork.heroStatus.unk_51c, data, 0x10);
            break;
        case SAVE_CHUNK_HERO_EQUIPMENT_INDEX:
            if (size == 8) memcpy(gGlobalWork.heroEquip.equipmentsIdx, data, 8);
            break;
        case SAVE_CHUNK_HERO_EQUIPMENT:
            if (size == 6000) memcpy(gGlobalWork.heroEquip.equipments, data, size);
            break;
        case SAVE_CHUNK_HERO_ITEM_COUNTS:
            if (size == 600) memcpy(gGlobalWork.heroEquip.itemCounts, data, size);
            break;
        case SAVE_CHUNK_CALENDAR_DAYS:
            if (size == 2) memcpy(&gGlobalWork.calendarWork.daysSinceApr5, data, size);
            break;
        case SAVE_CHUNK_CALENDAR_TIME:
            if (size == 1) memcpy(&gGlobalWork.calendarWork.time, data, size);
            break;
        case SAVE_CHUNK_CALENDAR_SKIP_TO_TARGET:
            if (size == 4) memcpy(&gGlobalWork.calendarWork.skipToTarget, data, size);
            break;
        case SAVE_CHUNK_CALENDAR_DAYS_SKIP_TARGET:
            if (size == 2) memcpy(&gGlobalWork.calendarWork.daysSkipTarget, data, size);
            break;
        case SAVE_CHUNK_CALENDAR_TIME_SKIP_TARGET:
            if (size == 1) memcpy(&gGlobalWork.calendarWork.timeSkipTarget, data, size);
            break;
        case SAVE_CHUNK_CALENDAR_DATES:
            if (size == 0x400) memcpy(gGlobalWork.calendarWork.dates, data, size);
            break;
        case SAVE_CHUNK_HERO_PERSONA_EQUIPPED:
            if (size == 2) memcpy(&gGlobalWork.heroPersona.equippedPersona, data, size);
            break;
        case SAVE_CHUNK_HERO_PERSONAS:
            if (size == 0x270) memcpy(gGlobalWork.heroPersona.personas, data, size);
            break;
        case SAVE_CHUNK_COMPENDIUM:
            if (size == 0x3400) memcpy(gGlobalWork.compendium, data, size);
            break;
        case SAVE_CHUNK_FLAGS:
            if (size == 0x2c0) memcpy(gGlobalWork.flags, data, size);
            break;
        case SAVE_CHUNK_MONEY:
            if (size == 4) memcpy(&gGlobalWork.heroMoney, data, size);
            break;
        case SAVE_CHUNK_PARTY_IDS:
            if (size == 8) memcpy(gGlobalWork.partyIds, data, size);
            break;
        case SAVE_CHUNK_TOTAL_BATTLES:
            if (size == 4) memcpy(&gGlobalWork.totalBtl, data, size);
            break;
        case SAVE_CHUNK_FLD_MAJOR_ID:
            if (size == 4) memcpy(&gGlobalWork.savedFldMajorId, data, size);
            break;
        case SAVE_CHUNK_FLD_MINOR_ID:
            if (size == 4) memcpy(&gGlobalWork.savedFldMinorId, data, size);
            break;
        case SAVE_CHUNK_DUNGEON_FLOOR:
            if (size == 4) memcpy(&gGlobalWork.savedDungeonFloor, data, size);
            break;
        case SAVE_CHUNK_CHAR_ID_BITS:
            if (size == 0x2c) memcpy(gGlobalWork.charIdBits, data, size);
            break;
        case SAVE_CHUNK_AUX_DATA:
            if (size == 0x200) memcpy(gGlobalWork.auxData, data, size);
            break;
        case SAVE_CHUNK_SHOP_DELIVERY:
            if (size == 0x1c) memcpy(gGlobalWork.shopDelivery, data, size);
            break;
        case SAVE_CHUNK_REQUEST_SLOTS:
            if (size == 0x10) memcpy(gGlobalWork.requestSlots, data, size);
            break;
        case SAVE_CHUNK_FAREWELL_VARIANTS:
            if (size == 8) memcpy(gGlobalWork.farewellVariants, data, size);
            break;
        case SAVE_CHUNK_PAIR_COUNTER_SEQ:
            if (size == 4) memcpy(&gGlobalWork.pairCounterSeq, data, size);
            break;
        case SAVE_CHUNK_PAIR_COUNTERS:
            if (size == 0x100) memcpy(gGlobalWork.pairCounters, data, size);
            break;
        case SAVE_CHUNK_SHOP_STOCK_HISTORY:
            if (size == 0x90) memcpy(gGlobalWork.shopStockHistory, data, size);
            break;
        case SAVE_CHUNK_UNUSED_32:
            break;
        case SAVE_CHUNK_KNOWN_AFFINITY_BITS:
            if (size == 0x1a8) memcpy(gGlobalWork.knownAffinityBits, data, size);
            break;
        case SAVE_CHUNK_CALENDAR_TIME_COPY:
            if (size == 1) memcpy(&gGlobalWork.calendarWork.time, data, size);
            break;
        case SAVE_CHUNK_NEW_GAME_CYCLES:
            if (size == 4) memcpy(gNewGameCycleCount, data, size);
            break;
        case SAVE_CHUNK_SCENARIO_INDEX:
            if (size == 4) memcpy(&gGlobalWork.scenarioIndex, data, size);
            break;

        /* Group bodies: retail 0x17a044..0x17a3b8. */
        case SAVE_CHUNK_PARTY_GROUP1_UNK_00:
        case SAVE_CHUNK_PARTY_GROUP2_UNK_00:
        case SAVE_CHUNK_PARTY_GROUP3_UNK_00:
        case SAVE_CHUNK_PARTY_GROUP4_UNK_00:
        case SAVE_CHUNK_PARTY_GROUP5_UNK_00:
        case SAVE_CHUNK_PARTY_GROUP6_UNK_00:
        case SAVE_CHUNK_PARTY_GROUP7_UNK_00:
        case SAVE_CHUNK_PARTY_GROUP8_UNK_00:
        case SAVE_CHUNK_PARTY_GROUP9_UNK_00:
        case SAVE_CHUNK_PARTY_GROUP10_UNK_00:
            group = id >> 8;
            if (size == 4)
                memcpy(&gPartyPcs[group - 1].unk_00, data, size);
            break;
        case SAVE_CHUNK_PARTY_GROUP1_UNIT:
        case SAVE_CHUNK_PARTY_GROUP2_UNIT:
        case SAVE_CHUNK_PARTY_GROUP3_UNIT:
        case SAVE_CHUNK_PARTY_GROUP4_UNIT:
        case SAVE_CHUNK_PARTY_GROUP5_UNIT:
        case SAVE_CHUNK_PARTY_GROUP6_UNIT:
        case SAVE_CHUNK_PARTY_GROUP7_UNIT:
        case SAVE_CHUNK_PARTY_GROUP8_UNIT:
        case SAVE_CHUNK_PARTY_GROUP9_UNIT:
        case SAVE_CHUNK_PARTY_GROUP10_UNIT:
            group = id >> 8;
            if (size == DAT_SAVE_PC_UNIT_SPAN)
                memcpy(&gPartyPcs[group - 1].unit, data, size);
            break;
        case SAVE_CHUNK_PARTY_GROUP1_EQUIPMENT_INDEX:
        case SAVE_CHUNK_PARTY_GROUP2_EQUIPMENT_INDEX:
        case SAVE_CHUNK_PARTY_GROUP3_EQUIPMENT_INDEX:
        case SAVE_CHUNK_PARTY_GROUP4_EQUIPMENT_INDEX:
        case SAVE_CHUNK_PARTY_GROUP5_EQUIPMENT_INDEX:
        case SAVE_CHUNK_PARTY_GROUP6_EQUIPMENT_INDEX:
        case SAVE_CHUNK_PARTY_GROUP7_EQUIPMENT_INDEX:
        case SAVE_CHUNK_PARTY_GROUP8_EQUIPMENT_INDEX:
        case SAVE_CHUNK_PARTY_GROUP9_EQUIPMENT_INDEX:
        case SAVE_CHUNK_PARTY_GROUP10_EQUIPMENT_INDEX:
            group = id >> 8;
            if (size == 8)
                memcpy(gPartyPcs[group - 1].equipmentsIdx, data, size);
            break;
        case SAVE_CHUNK_PARTY_GROUP1_EQUIPMENT:
        case SAVE_CHUNK_PARTY_GROUP2_EQUIPMENT:
        case SAVE_CHUNK_PARTY_GROUP3_EQUIPMENT:
        case SAVE_CHUNK_PARTY_GROUP4_EQUIPMENT:
        case SAVE_CHUNK_PARTY_GROUP5_EQUIPMENT:
        case SAVE_CHUNK_PARTY_GROUP6_EQUIPMENT:
        case SAVE_CHUNK_PARTY_GROUP7_EQUIPMENT:
        case SAVE_CHUNK_PARTY_GROUP8_EQUIPMENT:
        case SAVE_CHUNK_PARTY_GROUP9_EQUIPMENT:
        case SAVE_CHUNK_PARTY_GROUP10_EQUIPMENT:
            group = id >> 8;
            if (size == 0x50)
                memcpy(gPartyPcs[group - 1].equipments, data, size);
            break;
        case SAVE_CHUNK_PARTY_GROUP1_ITEM_SLOTS:
        case SAVE_CHUNK_PARTY_GROUP2_ITEM_SLOTS:
        case SAVE_CHUNK_PARTY_GROUP3_ITEM_SLOTS:
        case SAVE_CHUNK_PARTY_GROUP4_ITEM_SLOTS:
        case SAVE_CHUNK_PARTY_GROUP5_ITEM_SLOTS:
        case SAVE_CHUNK_PARTY_GROUP6_ITEM_SLOTS:
        case SAVE_CHUNK_PARTY_GROUP7_ITEM_SLOTS:
        case SAVE_CHUNK_PARTY_GROUP8_ITEM_SLOTS:
        case SAVE_CHUNK_PARTY_GROUP9_ITEM_SLOTS:
        case SAVE_CHUNK_PARTY_GROUP10_ITEM_SLOTS:
            group = id >> 8;
            if (size == 0x30)
                memcpy(gPartyPcs[group - 1].itemSlots, data, size);
            break;
        case SAVE_CHUNK_PARTY_GROUP1_PERSONA:
        case SAVE_CHUNK_PARTY_GROUP2_PERSONA:
        case SAVE_CHUNK_PARTY_GROUP3_PERSONA:
        case SAVE_CHUNK_PARTY_GROUP4_PERSONA:
        case SAVE_CHUNK_PARTY_GROUP5_PERSONA:
        case SAVE_CHUNK_PARTY_GROUP6_PERSONA:
        case SAVE_CHUNK_PARTY_GROUP7_PERSONA:
        case SAVE_CHUNK_PARTY_GROUP8_PERSONA:
        case SAVE_CHUNK_PARTY_GROUP9_PERSONA:
        case SAVE_CHUNK_PARTY_GROUP10_PERSONA:
            group = id >> 8;
            if (size == 0x34)
                memcpy(&gPartyPcs[group - 1].persona, data, size);
            break;
        case SAVE_CHUNK_PARTY_GROUP1_SLOT_FLAGS_A:
        case SAVE_CHUNK_PARTY_GROUP2_SLOT_FLAGS_A:
        case SAVE_CHUNK_PARTY_GROUP3_SLOT_FLAGS_A:
        case SAVE_CHUNK_PARTY_GROUP4_SLOT_FLAGS_A:
        case SAVE_CHUNK_PARTY_GROUP5_SLOT_FLAGS_A:
        case SAVE_CHUNK_PARTY_GROUP6_SLOT_FLAGS_A:
        case SAVE_CHUNK_PARTY_GROUP7_SLOT_FLAGS_A:
        case SAVE_CHUNK_PARTY_GROUP8_SLOT_FLAGS_A:
        case SAVE_CHUNK_PARTY_GROUP9_SLOT_FLAGS_A:
        case SAVE_CHUNK_PARTY_GROUP10_SLOT_FLAGS_A:
            group = id >> 8;
            if (size == 0x10)
                memcpy(&gPartyPcs[group - 1].slotFlags[0], data, size);
            break;
        case SAVE_CHUNK_PARTY_GROUP1_SLOT_FLAGS_B:
        case SAVE_CHUNK_PARTY_GROUP2_SLOT_FLAGS_B:
        case SAVE_CHUNK_PARTY_GROUP3_SLOT_FLAGS_B:
        case SAVE_CHUNK_PARTY_GROUP4_SLOT_FLAGS_B:
        case SAVE_CHUNK_PARTY_GROUP5_SLOT_FLAGS_B:
        case SAVE_CHUNK_PARTY_GROUP6_SLOT_FLAGS_B:
        case SAVE_CHUNK_PARTY_GROUP7_SLOT_FLAGS_B:
        case SAVE_CHUNK_PARTY_GROUP8_SLOT_FLAGS_B:
        case SAVE_CHUNK_PARTY_GROUP9_SLOT_FLAGS_B:
        case SAVE_CHUNK_PARTY_GROUP10_SLOT_FLAGS_B:
            group = id >> 8;
            if (size == 0x10)
                memcpy(&gPartyPcs[group - 1].slotFlags[4], data, size);
            break;
        case SAVE_CHUNK_PARTY_GROUP1_SAVED_EQUIPMENT:
        case SAVE_CHUNK_PARTY_GROUP2_SAVED_EQUIPMENT:
        case SAVE_CHUNK_PARTY_GROUP3_SAVED_EQUIPMENT:
        case SAVE_CHUNK_PARTY_GROUP4_SAVED_EQUIPMENT:
        case SAVE_CHUNK_PARTY_GROUP5_SAVED_EQUIPMENT:
        case SAVE_CHUNK_PARTY_GROUP6_SAVED_EQUIPMENT:
        case SAVE_CHUNK_PARTY_GROUP7_SAVED_EQUIPMENT:
        case SAVE_CHUNK_PARTY_GROUP8_SAVED_EQUIPMENT:
        case SAVE_CHUNK_PARTY_GROUP9_SAVED_EQUIPMENT:
        case SAVE_CHUNK_PARTY_GROUP10_SAVED_EQUIPMENT:
            group = id >> 8;
            if (size == 0x50)
                memcpy(gPartyPcs[group - 1].savedEquipments, data, size);
            break;
        case SAVE_CHUNK_PARTY_GROUP1_ALT_EQUIPMENT:
        case SAVE_CHUNK_PARTY_GROUP2_ALT_EQUIPMENT:
        case SAVE_CHUNK_PARTY_GROUP3_ALT_EQUIPMENT:
        case SAVE_CHUNK_PARTY_GROUP4_ALT_EQUIPMENT:
        case SAVE_CHUNK_PARTY_GROUP5_ALT_EQUIPMENT:
        case SAVE_CHUNK_PARTY_GROUP6_ALT_EQUIPMENT:
        case SAVE_CHUNK_PARTY_GROUP7_ALT_EQUIPMENT:
        case SAVE_CHUNK_PARTY_GROUP8_ALT_EQUIPMENT:
        case SAVE_CHUNK_PARTY_GROUP9_ALT_EQUIPMENT:
        case SAVE_CHUNK_PARTY_GROUP10_ALT_EQUIPMENT:
            group = id >> 8;
            if (size == DAT_SAVE_PC_ALT_SPAN)
                memcpy(gPartyPcs[group - 1].altEquipments, data, size);
            break;
        case SAVE_CHUNK_PARTY_GROUP1_EQUIP_PAIRS:
        case SAVE_CHUNK_PARTY_GROUP2_EQUIP_PAIRS:
        case SAVE_CHUNK_PARTY_GROUP3_EQUIP_PAIRS:
        case SAVE_CHUNK_PARTY_GROUP4_EQUIP_PAIRS:
        case SAVE_CHUNK_PARTY_GROUP5_EQUIP_PAIRS:
        case SAVE_CHUNK_PARTY_GROUP6_EQUIP_PAIRS:
        case SAVE_CHUNK_PARTY_GROUP7_EQUIP_PAIRS:
        case SAVE_CHUNK_PARTY_GROUP8_EQUIP_PAIRS:
        case SAVE_CHUNK_PARTY_GROUP9_EQUIP_PAIRS:
        case SAVE_CHUNK_PARTY_GROUP10_EQUIP_PAIRS:
            group = id >> 8;
            if (size == 0x50)
                memcpy(gPartyPcs[group - 1].equipPairs, data, size);
            break;
        case SAVE_CHUNK_PARTY_GROUP1_EQUIP_PRESET_LEVEL:
        case SAVE_CHUNK_PARTY_GROUP2_EQUIP_PRESET_LEVEL:
        case SAVE_CHUNK_PARTY_GROUP3_EQUIP_PRESET_LEVEL:
        case SAVE_CHUNK_PARTY_GROUP4_EQUIP_PRESET_LEVEL:
        case SAVE_CHUNK_PARTY_GROUP5_EQUIP_PRESET_LEVEL:
        case SAVE_CHUNK_PARTY_GROUP6_EQUIP_PRESET_LEVEL:
        case SAVE_CHUNK_PARTY_GROUP7_EQUIP_PRESET_LEVEL:
        case SAVE_CHUNK_PARTY_GROUP8_EQUIP_PRESET_LEVEL:
        case SAVE_CHUNK_PARTY_GROUP9_EQUIP_PRESET_LEVEL:
        case SAVE_CHUNK_PARTY_GROUP10_EQUIP_PRESET_LEVEL:
            group = id >> 8;
            if (size == 4)
                memcpy(&gPartyPcs[group - 1].equipPresetLevel, data, size);
            break;

        case SAVE_CHUNK_EQUIPMENT_STOCK:
            if (size == 400) memcpy(gEquipmentStock, data, size);
            break;
        case SAVE_CHUNK_NAME_WORK:
            if (size == 600) memcpy(gDatNameWork.saveBlock, data, size);
            break;
        default:
            break;
    }
}

/* Chunk handler used when loading another game's save (gMcOtherGameSaveMode): only the chunks the carry-over needs are
 * copied into the gDatChunkDest* buffers. */
// FUN_0017a430
void datApplyOtherGameSaveChunk(u32 saveType, u32 id, u32 size, const void* data)
{
    (void)saveType;
    switch (id)
    {
        case SAVE_CHUNK_HERO_NAME: break;
        case SAVE_CHUNK_HERO_UNIT_AND_STATS:
            if (gDatChunkDestUnit != NULL && size == 0x50)
                memcpy(gDatChunkDestUnit, data, 0x50);
            break;
        case SAVE_CHUNK_SOCIAL_LINK_BLOCK: break;
        case SAVE_CHUNK_HERO_STATUS_UNK_51C: break;
        case SAVE_CHUNK_HERO_EQUIPMENT_INDEX: break;
        case SAVE_CHUNK_HERO_EQUIPMENT: break;
        case SAVE_CHUNK_HERO_ITEM_COUNTS: break;
        case SAVE_CHUNK_CALENDAR_DAYS: break;
        case SAVE_CHUNK_CALENDAR_TIME: break;
        case SAVE_CHUNK_CALENDAR_SKIP_TO_TARGET: break;
        case SAVE_CHUNK_CALENDAR_DAYS_SKIP_TARGET: break;
        case SAVE_CHUNK_CALENDAR_TIME_SKIP_TARGET: break;
        case SAVE_CHUNK_CALENDAR_DATES: break;
        case SAVE_CHUNK_HERO_PERSONA_EQUIPPED: break;
        case SAVE_CHUNK_HERO_PERSONAS: break;
        case SAVE_CHUNK_COMPENDIUM:
            if (gDatChunkDestCompendium != NULL && size == 0x3400)
                memcpy(gDatChunkDestCompendium, data, size);
            break;
        case SAVE_CHUNK_FLAGS:
            if (gDatChunkDestFlags != NULL && size == 0x2c0)
                memcpy(gDatChunkDestFlags, data, size);
            break;
        case SAVE_CHUNK_MONEY: break;
        case SAVE_CHUNK_PARTY_IDS: break;
        case SAVE_CHUNK_TOTAL_BATTLES: break;
        case SAVE_CHUNK_FLD_MAJOR_ID: break;
        case SAVE_CHUNK_FLD_MINOR_ID: break;
        case SAVE_CHUNK_DUNGEON_FLOOR: break;
        case SAVE_CHUNK_CHAR_ID_BITS:
            if (size == 0x2c)
                memcpy(gDatChunkDestCharIdBits, data, size);
            break;
        case SAVE_CHUNK_AUX_DATA: break;
        case SAVE_CHUNK_SHOP_DELIVERY: break;
        case SAVE_CHUNK_REQUEST_SLOTS: break;
        case SAVE_CHUNK_FAREWELL_VARIANTS: break;
        case SAVE_CHUNK_PAIR_COUNTER_SEQ: break;
        case SAVE_CHUNK_PAIR_COUNTERS: break;
        case SAVE_CHUNK_SHOP_STOCK_HISTORY: break;
        case SAVE_CHUNK_UNUSED_32: break;
        case SAVE_CHUNK_KNOWN_AFFINITY_BITS: break;
        case SAVE_CHUNK_CALENDAR_TIME_COPY: break;
        case SAVE_CHUNK_NEW_GAME_CYCLES: break;
        case SAVE_CHUNK_SCENARIO_INDEX: break;
        case SAVE_CHUNK_PARTY_GROUP1_UNK_00: break;
        case SAVE_CHUNK_PARTY_GROUP2_UNK_00: break;
        case SAVE_CHUNK_PARTY_GROUP3_UNK_00: break;
        case SAVE_CHUNK_PARTY_GROUP4_UNK_00: break;
        case SAVE_CHUNK_PARTY_GROUP5_UNK_00: break;
        case SAVE_CHUNK_PARTY_GROUP6_UNK_00: break;
        case SAVE_CHUNK_PARTY_GROUP7_UNK_00: break;
        case SAVE_CHUNK_PARTY_GROUP8_UNK_00: break;
        case SAVE_CHUNK_PARTY_GROUP9_UNK_00: break;
        case SAVE_CHUNK_PARTY_GROUP10_UNK_00: break;
        case SAVE_CHUNK_PARTY_GROUP1_UNIT: break;
        case SAVE_CHUNK_PARTY_GROUP2_UNIT: break;
        case SAVE_CHUNK_PARTY_GROUP3_UNIT: break;
        case SAVE_CHUNK_PARTY_GROUP4_UNIT: break;
        case SAVE_CHUNK_PARTY_GROUP5_UNIT: break;
        case SAVE_CHUNK_PARTY_GROUP6_UNIT: break;
        case SAVE_CHUNK_PARTY_GROUP7_UNIT: break;
        case SAVE_CHUNK_PARTY_GROUP8_UNIT: break;
        case SAVE_CHUNK_PARTY_GROUP9_UNIT: break;
        case SAVE_CHUNK_PARTY_GROUP10_UNIT: break;
        case SAVE_CHUNK_PARTY_GROUP1_EQUIPMENT_INDEX: break;
        case SAVE_CHUNK_PARTY_GROUP2_EQUIPMENT_INDEX: break;
        case SAVE_CHUNK_PARTY_GROUP3_EQUIPMENT_INDEX: break;
        case SAVE_CHUNK_PARTY_GROUP4_EQUIPMENT_INDEX: break;
        case SAVE_CHUNK_PARTY_GROUP5_EQUIPMENT_INDEX: break;
        case SAVE_CHUNK_PARTY_GROUP6_EQUIPMENT_INDEX: break;
        case SAVE_CHUNK_PARTY_GROUP7_EQUIPMENT_INDEX: break;
        case SAVE_CHUNK_PARTY_GROUP8_EQUIPMENT_INDEX: break;
        case SAVE_CHUNK_PARTY_GROUP9_EQUIPMENT_INDEX: break;
        case SAVE_CHUNK_PARTY_GROUP10_EQUIPMENT_INDEX: break;
        case SAVE_CHUNK_PARTY_GROUP1_EQUIPMENT: break;
        case SAVE_CHUNK_PARTY_GROUP2_EQUIPMENT: break;
        case SAVE_CHUNK_PARTY_GROUP3_EQUIPMENT: break;
        case SAVE_CHUNK_PARTY_GROUP4_EQUIPMENT: break;
        case SAVE_CHUNK_PARTY_GROUP5_EQUIPMENT: break;
        case SAVE_CHUNK_PARTY_GROUP6_EQUIPMENT: break;
        case SAVE_CHUNK_PARTY_GROUP7_EQUIPMENT: break;
        case SAVE_CHUNK_PARTY_GROUP8_EQUIPMENT: break;
        case SAVE_CHUNK_PARTY_GROUP9_EQUIPMENT: break;
        case SAVE_CHUNK_PARTY_GROUP10_EQUIPMENT: break;
        case SAVE_CHUNK_PARTY_GROUP1_ITEM_SLOTS: break;
        case SAVE_CHUNK_PARTY_GROUP2_ITEM_SLOTS: break;
        case SAVE_CHUNK_PARTY_GROUP3_ITEM_SLOTS: break;
        case SAVE_CHUNK_PARTY_GROUP4_ITEM_SLOTS: break;
        case SAVE_CHUNK_PARTY_GROUP5_ITEM_SLOTS: break;
        case SAVE_CHUNK_PARTY_GROUP6_ITEM_SLOTS: break;
        case SAVE_CHUNK_PARTY_GROUP7_ITEM_SLOTS: break;
        case SAVE_CHUNK_PARTY_GROUP8_ITEM_SLOTS: break;
        case SAVE_CHUNK_PARTY_GROUP9_ITEM_SLOTS: break;
        case SAVE_CHUNK_PARTY_GROUP10_ITEM_SLOTS: break;
        case SAVE_CHUNK_PARTY_GROUP1_PERSONA: break;
        case SAVE_CHUNK_PARTY_GROUP2_PERSONA: break;
        case SAVE_CHUNK_PARTY_GROUP3_PERSONA: break;
        case SAVE_CHUNK_PARTY_GROUP4_PERSONA: break;
        case SAVE_CHUNK_PARTY_GROUP5_PERSONA: break;
        case SAVE_CHUNK_PARTY_GROUP6_PERSONA: break;
        case SAVE_CHUNK_PARTY_GROUP7_PERSONA: break;
        case SAVE_CHUNK_PARTY_GROUP8_PERSONA: break;
        case SAVE_CHUNK_PARTY_GROUP9_PERSONA: break;
        case SAVE_CHUNK_PARTY_GROUP10_PERSONA: break;
        case SAVE_CHUNK_PARTY_GROUP1_SLOT_FLAGS_A: break;
        case SAVE_CHUNK_PARTY_GROUP2_SLOT_FLAGS_A: break;
        case SAVE_CHUNK_PARTY_GROUP3_SLOT_FLAGS_A: break;
        case SAVE_CHUNK_PARTY_GROUP4_SLOT_FLAGS_A: break;
        case SAVE_CHUNK_PARTY_GROUP5_SLOT_FLAGS_A: break;
        case SAVE_CHUNK_PARTY_GROUP6_SLOT_FLAGS_A: break;
        case SAVE_CHUNK_PARTY_GROUP7_SLOT_FLAGS_A: break;
        case SAVE_CHUNK_PARTY_GROUP8_SLOT_FLAGS_A: break;
        case SAVE_CHUNK_PARTY_GROUP9_SLOT_FLAGS_A: break;
        case SAVE_CHUNK_PARTY_GROUP10_SLOT_FLAGS_A: break;
        case SAVE_CHUNK_PARTY_GROUP1_SLOT_FLAGS_B: break;
        case SAVE_CHUNK_PARTY_GROUP2_SLOT_FLAGS_B: break;
        case SAVE_CHUNK_PARTY_GROUP3_SLOT_FLAGS_B: break;
        case SAVE_CHUNK_PARTY_GROUP4_SLOT_FLAGS_B: break;
        case SAVE_CHUNK_PARTY_GROUP5_SLOT_FLAGS_B: break;
        case SAVE_CHUNK_PARTY_GROUP6_SLOT_FLAGS_B: break;
        case SAVE_CHUNK_PARTY_GROUP7_SLOT_FLAGS_B: break;
        case SAVE_CHUNK_PARTY_GROUP8_SLOT_FLAGS_B: break;
        case SAVE_CHUNK_PARTY_GROUP9_SLOT_FLAGS_B: break;
        case SAVE_CHUNK_PARTY_GROUP10_SLOT_FLAGS_B: break;
        case SAVE_CHUNK_PARTY_GROUP1_SAVED_EQUIPMENT: break;
        case SAVE_CHUNK_PARTY_GROUP2_SAVED_EQUIPMENT: break;
        case SAVE_CHUNK_PARTY_GROUP3_SAVED_EQUIPMENT: break;
        case SAVE_CHUNK_PARTY_GROUP4_SAVED_EQUIPMENT: break;
        case SAVE_CHUNK_PARTY_GROUP5_SAVED_EQUIPMENT: break;
        case SAVE_CHUNK_PARTY_GROUP6_SAVED_EQUIPMENT: break;
        case SAVE_CHUNK_PARTY_GROUP7_SAVED_EQUIPMENT: break;
        case SAVE_CHUNK_PARTY_GROUP8_SAVED_EQUIPMENT: break;
        case SAVE_CHUNK_PARTY_GROUP9_SAVED_EQUIPMENT: break;
        case SAVE_CHUNK_PARTY_GROUP10_SAVED_EQUIPMENT: break;
        case SAVE_CHUNK_PARTY_GROUP1_ALT_EQUIPMENT: break;
        case SAVE_CHUNK_PARTY_GROUP2_ALT_EQUIPMENT: break;
        case SAVE_CHUNK_PARTY_GROUP3_ALT_EQUIPMENT: break;
        case SAVE_CHUNK_PARTY_GROUP4_ALT_EQUIPMENT: break;
        case SAVE_CHUNK_PARTY_GROUP5_ALT_EQUIPMENT: break;
        case SAVE_CHUNK_PARTY_GROUP6_ALT_EQUIPMENT: break;
        case SAVE_CHUNK_PARTY_GROUP7_ALT_EQUIPMENT: break;
        case SAVE_CHUNK_PARTY_GROUP8_ALT_EQUIPMENT: break;
        case SAVE_CHUNK_PARTY_GROUP9_ALT_EQUIPMENT: break;
        case SAVE_CHUNK_PARTY_GROUP10_ALT_EQUIPMENT: break;
        case SAVE_CHUNK_PARTY_GROUP1_EQUIP_PAIRS: break;
        case SAVE_CHUNK_PARTY_GROUP2_EQUIP_PAIRS: break;
        case SAVE_CHUNK_PARTY_GROUP3_EQUIP_PAIRS: break;
        case SAVE_CHUNK_PARTY_GROUP4_EQUIP_PAIRS: break;
        case SAVE_CHUNK_PARTY_GROUP5_EQUIP_PAIRS: break;
        case SAVE_CHUNK_PARTY_GROUP6_EQUIP_PAIRS: break;
        case SAVE_CHUNK_PARTY_GROUP7_EQUIP_PAIRS: break;
        case SAVE_CHUNK_PARTY_GROUP8_EQUIP_PAIRS: break;
        case SAVE_CHUNK_PARTY_GROUP9_EQUIP_PAIRS: break;
        case SAVE_CHUNK_PARTY_GROUP10_EQUIP_PAIRS: break;
        case SAVE_CHUNK_PARTY_GROUP1_EQUIP_PRESET_LEVEL: break;
        case SAVE_CHUNK_PARTY_GROUP2_EQUIP_PRESET_LEVEL: break;
        case SAVE_CHUNK_PARTY_GROUP3_EQUIP_PRESET_LEVEL: break;
        case SAVE_CHUNK_PARTY_GROUP4_EQUIP_PRESET_LEVEL: break;
        case SAVE_CHUNK_PARTY_GROUP5_EQUIP_PRESET_LEVEL: break;
        case SAVE_CHUNK_PARTY_GROUP6_EQUIP_PRESET_LEVEL: break;
        case SAVE_CHUNK_PARTY_GROUP7_EQUIP_PRESET_LEVEL: break;
        case SAVE_CHUNK_PARTY_GROUP8_EQUIP_PRESET_LEVEL: break;
        case SAVE_CHUNK_PARTY_GROUP9_EQUIP_PRESET_LEVEL: break;
        case SAVE_CHUNK_PARTY_GROUP10_EQUIP_PRESET_LEVEL: break;
        case SAVE_CHUNK_EQUIPMENT_STOCK: break;
        case SAVE_CHUNK_NAME_WORK: break;
        default: break;
    }
}

#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Retail walks the dates as gGlobalWork + i * 4 with 0x5a7 as the load displacement: that is the walk through a pointer to the whole DatGlobal
 * (`global = &gGlobalWork; global->calendarWork.dates[i]`, as datClearSocialLinkDates does), not through a pointer to the dates (which folds 0x5a7 into the base:
 * 22 edits). The final erase of the last date reads gGlobalWork directly, as the member form of the same object. */
/* Appends a scheduled social link date {month, day, link id, byte} to the first free entry of calendarWork.dates. */
// FUN_0017ac60
void datAddSocialLinkDate(DatSocialLinkDate code)
{
    DatGlobal* global;
    s32 i;
    s32 j;
    s32 b0;
    s32 b1;
    s32 b2;

    i = 0;
    b0 = code.month;
    b1 = code.day;
    b2 = code.linkId;
    global = &gGlobalWork;
    while (i < 0x100)
    {
        if (global->calendarWork.dates[i].month != 0 && global->calendarWork.dates[i].month == b0 &&
            global->calendarWork.dates[i].day == b1 && global->calendarWork.dates[i].linkId == b2)
        {
            j = i;
            while (j < 0xff)
            {
                global->calendarWork.dates[j] = global->calendarWork.dates[j + 1];
                j++;
            }
            gGlobalWork.calendarWork.dates[255].month = 0;
        }
        i++;
    }
    i = 0;
    global = &gGlobalWork;
    while (i < 0x100)
    {
        if (global->calendarWork.dates[i].month == 0)
        {
            global->calendarWork.dates[i] = code;
            break;
        }
        i++;
    }
}
#pragma opt_lifetimes reset
#pragma opt_loop_invariants reset

#pragma push
/* measured: datRemoveLastSocialLinkDate nd 21 -> 0 (the dates base is hoisted out of the scan and coloured $a0) */
#pragma opt_loop_invariants on
// FUN_0017ad90
void datRemoveLastSocialLinkDate(void)
{
    s32 i;

    for (i = 0; i < 0x100; i++)
    {
        DatSocialLinkDate* date = &gGlobalWork.calendarWork.dates[i];
        if (date->month == 0)
        {
            if (i == 0)
            {
                return;
            }
            gGlobalWork.calendarWork.dates[i - 1].month = 0;
            return;
        }
    }
}
#pragma opt_loop_invariants reset
#pragma pop

// FUN_0017adf0
void datClearSocialLinkDates(void)
{
    DatGlobal* global;
    s32 i;

    i = 0;
    global = &gGlobalWork;
    while (i < 0x100)
    {
        u8* flag = &global->calendarWork.dates[i].month;
        *flag = 0;
        i++;
    }
}

// FUN_0017ae30
DatSocialLinkDate* datGetSocialLinkDate(s32 index)
{
    return &gGlobalWork.calendarWork.dates[index];
}
/* True when the hero holds the item: id bit 15 means 'bag index'; consumables are tested by count, equipment by an
 * entry with that id in the 300-slot bag. */
// FUN_0017ae50
u32 datHeroOwnsItem(s32 id)
{
    s32 i;
    DatEquipment* entries;
    u16 target;
    u16* levels;

    if (((u16)id & 0x8000) != 0) id = gGlobalWork.heroEquip.equipments[(u16)id].id;
    target = (u16)id;
    if (target >= 4000)
    {
        levels = gGlobalWork.heroEquip.itemCounts;
        if (levels[(s16)id - 4000] != 0) return 1;
    }
    else
    {
        i = 0;
        entries = gGlobalWork.heroEquip.equipments;
        while (i < 300)
        {
            if (entries[i].id == target) return 1;
            i++;
        }
    }
    return 0;
}

// FUN_0017af20
void datGiveHeroItem(u16 id)
{
    DatEquipment record;
    u16* levels;

    if (id & 0x8000) id = gGlobalWork.heroEquip.equipments[id].id;
    if (id >= 4000)
    {
        levels = gGlobalWork.heroEquip.itemCounts;
        datSetItemCount(PC_HERO, (s16)id, levels[(s16)id - 4000] + 1);
    }
    else
    {
        datCreateEquipmentRolled((s16)id, &record);
        datAddHeroEquipment(&record);
    }
}

// FUN_0017afd0
u32 datCheckItemEquipmentSpace(u16 id)
{
    s32 i;
    DatEquipment* entries;
    if (id & 0x8000) id = gGlobalWork.heroEquip.equipments[id].id;
    if (id >= 4000) return 1;
    i = 0;
    entries = gGlobalWork.heroEquip.equipments;
    while (i < 300)
    {
        if (entries[i].id == 0) return 1;
        i++;
    }
    return 0;
}

// FUN_0017b070
void datTakeItem(u16 id)
{
    u16 value = (u16)id;

    if ((value & 0x8000) != 0)
    {
        gGlobalWork.heroEquip.equipments[value & 0x7fff].id = 0;
    }
    else
    {
        s16 signedId = (s16)id;
        s32 levelAddress;
        u16* level;
        levelAddress = signedId * 2;
        levelAddress = ((u32)gGlobalWork.heroEquip.itemCounts - 0x1f40) + levelAddress;
        level = (u16*)levelAddress;
        if (*level != 0)
        {
            datSetItemCount(PC_HERO, signedId, *level - 1);
        }
    }
}

// FUN_0017b100
const char* datGetBagItemName(u16 id)
{
    if (id & 0x8000) id = gGlobalWork.heroEquip.equipments[id].id;
    return datGetItemName(id, 2);
}

// FUN_0017b160
void datResetTotalBtl()
{
    gGlobalWork.totalBtl = 0;
}

// FUN_0017b170
s32 datGetTotalBtl(void)
{
    return gGlobalWork.totalBtl;
}

// FUN_0017b180
u32 datAddBattleCount(s32 amount)
{
    u32 totalBtl;

    totalBtl = gGlobalWork.totalBtl + amount;
    gGlobalWork.totalBtl = totalBtl;
    return totalBtl;
}

/* measured: datClearCharIdBits nd 1 -> 0 (retail adds the base first). */
#pragma push
#pragma opt_loop_invariants on
// FUN_0017b1a0
void datClearCharIdBits(void)
{
    s32 i = 0;
    DatGlobal* data = &gGlobalWork;
    for (; i < 11; i++) data->charIdBits[i] = 0;
}
#pragma pop

// FUN_0017b1e0
void datSetCharIdBit(u32 id)
{
    s32 key = id & 0xffff;
    u32 mask = 1u << (key & 31);
    s32 index = key >> 5;
    u32* bits = gGlobalWork.charIdBits;
    bits[index] |= mask;
}

// FUN_0017b220
void datClearCharIdBit(u32 charId)
{
    s32 key = charId & 0xffff;
    u32 mask = 1u << (key & 31);
    s32 index = key >> 5;
    u32* bits = gGlobalWork.charIdBits;
    bits[index] &= ~mask;
}

// FUN_0017b260
u32 datIsCharIdBitSet(u16 charId)
{
    s32 key = charId;
    s32 index = key >> 5;
    u32* bits = gGlobalWork.charIdBits;
    u32 mask = 1u << (key & 31);
    u32 result = bits[index];
    return result & mask;
}

/* measured: datClearKnownAffinityBits nd 1 -> 0 (retail adds the base first). */
#pragma push
#pragma opt_loop_invariants on
// FUN_0017b2a0
void datClearKnownAffinityBits(void)
{
    s32 i = 0;
    DatGlobal* data = &gGlobalWork;
    for (; i < 0x6a; i++) data->knownAffinityBits[i] = 0;
}
#pragma pop

// FUN_0017b2e0
void datSetAffinityKnown(u16 charId, u16 element, s32 known)
{
    u32 character = charId & 0xffff;
    u32 elementValue;
    u32 index;
    u32 wordIndex;
    u32 mask;

    if ((s32)character >= 0x150) K_Assert("g_data.c", 0x1631);
    elementValue = element & 0xffff;
    if ((s32)elementValue >= 10) K_Assert("g_data.c", 0x1632);
    index = elementValue + character * 10;
    wordIndex = index >> 5;
    mask = 1u << (index & 31);
    if (known != 0)
        gGlobalWork.knownAffinityBits[wordIndex] |= mask;
    else
        gGlobalWork.knownAffinityBits[wordIndex] &= ~mask;
}

// FUN_0017b3d0
bool datIsAffinityKnown(u16 charId, u16 element)
{
    u32 index;
    s32 wordIndex;
    u32* bits;
    u32 mask;
    u32 result;
    if ((s32)(charId & 0xffff) >= 0x150) K_Assert("g_data.c", 0x1644);
    if ((s32)(element & 0xffff) >= 10) K_Assert("g_data.c", 0x1645);
    index = (element & 0xffff) + (charId & 0xffff) * 10;
    wordIndex = index >> 5;
    bits = gGlobalWork.knownAffinityBits;
    mask = 1u << (index & 31);
    result = bits[wordIndex];
    return (result & mask) != 0;
}

// FUN_0017b480
s16 datGetSkillUseClass(u16 id)
{
    if (id >= 0x270) K_Assert("g_data.c", 0x166b);
    return gDatSkillAttrTable[id].useClass;
}

// FUN_0017B4E0
s32 datIsSkillUsableInCamp(u16 skillId) {
    return datCalcIsSkillUsableInCamp(skillId);
}

// FUN_0017b500
u16 datGetPcSkillCostType(s16 player, u16 skillId)
{
    DatUnit* record;
    if (player == 1) record = &gGlobalWork.heroUnit;
    else
    {
        if ((s32)player >= 0xb) K_Assert("g_data.c", 0x2e1);
        record = &gPartyPcs[player - 2].unit;
    }
    return datCalcGetSkillCostType(record, skillId);
}
// FUN_0017b5b0
u32 datGetPcSkillCost(s16 player, u16 skillId)
{
    DatUnit* record;
    if (player == 1) record = &gGlobalWork.heroUnit;
    else
    {
        if ((s32)player >= 0xb) K_Assert("g_data.c", 0x2e1);
        record = &gPartyPcs[player - 2].unit;
    }
    return datCalcGetSkillCost(record, skillId);
}

/* Usability code of a skill for a party member (1 = hero): ids 0x19f and 0x1a9 depend on a per-member flag, everything
 * else goes to datCalcGetSkillUsability. */
// FUN_0017b660
s32 datGetPcSkillUsability(s16 player, u16 id)
{
    DatPc* pcsNoReserved;
    DatUnit* record;
    s32 index;

    if (player == 1)
    {
        record = &gGlobalWork.heroUnit;
    }
    else
    {
        K_ASSERT(player < 11, 0x2e1);
        pcsNoReserved = &gPcs[PC_YUKARI];
        record = &pcsNoReserved[player - PC_YUKARI].unit;
    }

    K_ASSERT(record->id != 0 && record->id < 11, 0x16aa);

    switch (id)
    {
    case 0x19f:
        index = sDatPcSkillFlagIndices[record->id][0];
        return (gGlobalWork.flags[index / 32] & (1u << (index % 32))) != 0 ? 4 : 0;
    case 0x1a9:
        index = sDatPcSkillFlagIndices[record->id][1];
        return (gGlobalWork.flags[index / 32] & (1u << (index % 32))) != 0 ? 4 : 0;
    default:
        return datCalcGetSkillUsability(record, id);
    }
}

/* Applies a skill outside battle (the camp menu, pb_main and the Yajima follower aid all call it) from user `userPcId` to target `targetPcId`
 * through datCalcApplySkillOutsideBattle; ids 0x19f / 0x1a9 are decided first by per-member flags indexed by the SECOND member, the target. */
// FUN_0017b860
s32 datApplyPcSkill(s16 userPcId, s16 targetPcId, u16 id, u32 extra)
{
    s32 index;
    DatUnit* left;
    DatUnit* right;

    if (targetPcId == 0 || (s32)targetPcId >= 0xb)
        K_Assert("g_data.c", 0x16c0);

    switch (id)
    {
    case 0x19f:
        index = sDatPcSkillFlagIndices[targetPcId][0];
        if (index < 0 || index >= 0x1600)
            K_Assert("g_data.c", 0x78d);
        if (index == 0x1376) printf((char*)&gSpecialStatusMessage);
        gGlobalWork.flags[index / 32] |= 1u << (index % 32);
        return 1;
    case 0x1a9:
        index = sDatPcSkillFlagIndices[targetPcId][1];
        if (index < 0 || index >= 0x1600)
            K_Assert("g_data.c", 0x78d);
        if (index == 0x1376) printf((char*)&gSpecialStatusMessage);
        gGlobalWork.flags[index / 32] |= 1u << (index % 32);
        return 1;
    }

    if (userPcId == 1) left = &gGlobalWork.heroUnit;
    else
    {
        DatPc* pcs;
        if ((s32)userPcId >= 0xb) K_Assert("g_data.c", 0x2e1);
        pcs = &gPcs[2];
        left = &pcs[userPcId - 2].unit;
    }
    if (targetPcId == 1) right = &gGlobalWork.heroUnit;
    else
    {
        DatPc* pcs;
        if ((s32)targetPcId >= 0xb) K_Assert("g_data.c", 0x2e1);
        pcs = &gPcs[2];
        right = &pcs[targetPcId - 2].unit;
    }

    return datCalcApplySkillOutsideBattle(id, left, right, extra);
}
// FUN_0017bb40
u16 datGetSkillKind(u16 id)
{
    if (id >= 0x1d0)
        K_Assert("g_data.c", 0x16dd);
    return gBtlSkillTable[id].kind;
}

/* W357 measured opt_loop_invariants on: without nd23/object400, with nd0/object400; window 400 (exact MATCH). */
// FUN_0017bbb0
u16 datGetSkillTargetKind(u16 id)
{
    if (id >= 0x1d0)
        K_Assert("g_data.c", 0x16ec);
    return gBtlSkillTable[id].targetKind;
}

/* W357 measured optimization_level 1: without nd22/object176 (MISMATCH), with nd0/object176 (MATCH); retained. */
/* No-effect mask of using a skill from `userPcId` on `targetPcId`: 0 when the skill would apply (datApplyPcSkill's callers in the camp apply only
 * on zero), nonzero when it would change nothing. Ids 0x19f / 0x1a9 test the physical condition of the SECOND member, the target (0 for condition 5,
 * else 8); the others return datCalcGetSkillNoEffectMask's mask, which is 0 for applicable heals. Not a positive predicate. */
// FUN_0017bc20
s32 datGetPcSkillNoEffectFlags(s16 userPcId, s16 targetPcId, u16 id, u32 extra)
{
    DatUnit* left;
    DatUnit* right;
    u16 condition;

    if (targetPcId == 0 || (s32)targetPcId >= 0xb)
        K_Assert("g_data.c", 0x1702);

    switch (id)
    {
    case 0x19f:
    case 0x1a9:
        condition = targetPcId == 1
            ? gGlobalWork.heroStatus.physicalState.physicalCondition
            : gPcs[targetPcId].physicalState.physicalCondition;
        return condition == 5 ? 0 : 8;
    }

    if (userPcId == 1) left = &gGlobalWork.heroUnit;
    else
    {
        DatPc* pcs;
        if ((s32)userPcId >= 0xb) K_Assert("g_data.c", 0x2e1);
        pcs = &gPcs[2];
        left = &pcs[userPcId - 2].unit;
    }
    if (targetPcId == 1) right = &gGlobalWork.heroUnit;
    else
    {
        DatPc* pcs;
        if ((s32)targetPcId >= 0xb) K_Assert("g_data.c", 0x2e1);
        pcs = &gPcs[2];
        right = &pcs[targetPcId - 2].unit;
    }

    return datCalcGetSkillNoEffectMask(id, left, right, extra);
}
// FUN_0017be10
void datPreviewPcSkillEffect(s16 player, s16 sourcePlayer, u16 skillId, int mode, void* outPhys, void* outMagic, void* outSpecial)
{
    DatUnit* left;
    DatUnit* right;
    if (player == 1) left = &gGlobalWork.heroUnit;
    else { if ((s32)player >= 0xb) K_Assert("g_data.c", 0x2e1); left = &gPartyPcs[player - 2].unit; }
    if (sourcePlayer == 1) right = &gGlobalWork.heroUnit;
    else { if ((s32)sourcePlayer >= 0xb) K_Assert("g_data.c", 0x2e1); right = &gPartyPcs[sourcePlayer - 2].unit; }
    datCalcPreviewSkillEffect(skillId, left, right, mode, outPhys, outMagic, outSpecial);
}

// FUN_0017BF70
u32 datIsStatBoostSkill(u16 id)
{
    if (id < 0x1bf)
    {
        return 0;
    }

    return id < 0x1d0;
}

/* Amount that stat-boost skill 0x1bf..0x1cf adds to persona stat `field` (gDatEffectStatBonusRows); 0 for other ids;
 * asserts field < 5. */
// FUN_0017bfa0
u8 datGetStatBoostAmount(s32 id, s32 field)
{
    u8 checkedField = field;
    u32 inRange;
    s32 maskedId;

    if ((s32)checkedField < 0 || (s32)checkedField >= 5)
        K_Assert("g_data.c", 0x173b);
    maskedId = id & 0xffff;
    if (maskedId < 0x1bf)
    {
        inRange = 0;
    }
    else
    {
        if (maskedId > 0x1cf)
        {
            inRange = 0;
        }
        else
        {
            inRange = 1;
        }
    }
    if (inRange == 0) return 0;
    return gDatEffectStatBonusRows[maskedId - 0x1bf][field & 0xff];
}

/* Removing this loses datCountRequests (MATCH nd0 -> MISMATCH nd21) - measured W161. */
// FUN_0017c070
u32 datIsMaxPercentFullHealSkill(u16 id)
{
    u32 result;

    if ((s32)(id & 0xffff) >= 0x1d0) return 0;
    if (gBtlSkillTable[id & 0xffff].effectKind == BTL_SKILL_EFFECT_HEAL_PERCENT_MAX &&
        gBtlSkillTable[id & 0xffff].power == 100)
        result = 1;
    else
        result = 0;
    return result;
}

// FUN_0017c0e0
u32 datGetPersonaModelKind(u32 id)
{
    u16 flags;
    u32 valid = id < 0x100;

    if (valid == 0) K_Assert("g_data.c", 0x1755);
    flags = gBtlPersonaActorRecords[id].flags;
    if (flags & PERSONA_MODEL_FLAG_DIRECT_ATOMICS) return 2;
    if (flags & PERSONA_MODEL_FLAG_CLEAR_SPECIAL_TRANSPARENCY) return 4;
    if (flags & PERSONA_MODEL_FLAG_ENVMAP_PASS) return 8;
    return 0;
}

// FUN_0017C190


void datClearShopDelivery(void)



{

  memset(gGlobalWork.shopDelivery,0,0x1c);

  return;

}

// FUN_0017c1c0
void datSetShopDelivery(const void* source)
{
    if (source == NULL) K_Assert("g_data.c", 0x176d);
    memcpy(gGlobalWork.shopDelivery, source, 0x1c);
}

// FUN_0017c220
void datGetShopDelivery(void* destination)
{
    if (destination == NULL) K_Assert("g_data.c", 0x1775);
    memcpy(destination, gGlobalWork.shopDelivery, 0x1c);
}

/* W357 measured opt_lifetimes on: without nd42/object796, with nd15/object796; window 800 (under). */
/* measured: datClearRequestSlots nd 46 -> 0 with invariant motion on the typed loop.
 * Retail shares the indexed base but applies the member offset separately
 * for the clear and the sentinel store. */
#pragma push
#pragma opt_loop_invariants on
// FUN_0017C280
void datClearRequestSlots(void)
{
    s32 i;

    for (i = 0; i < (s32)(ARRAY_SIZE(gGlobalWork.requestSlots)); i++)
    {
        memset(&gGlobalWork.requestSlots[i], 0, sizeof(DatRequestSlot));
        gGlobalWork.requestSlots[i].requestId = -1;
    }
}

#pragma pop

// FUN_0017c2f0
int datCompareRequestSlots(const void* leftArg, const void* rightArg)
{
    const u32* left = leftArg;
    const u32* right = rightArg;
    const s16* leftValue = (const s16*)*left;
    const s16* rightValue = (const s16*)*right;
    return fclShopGetRequestSortKey(*leftValue) - fclShopGetRequestSortKey(*rightValue);
}

#pragma opt_loop_invariants on
/* Compacts and sorts the four request slots: copies them, collects the non-empty ones, sorts them with datCompareRequestSlots and
 * writes them back. */
// FUN_0017c350
void datSortRequestSlots(void)
{
    DatRequestSlot* source;
    DatRequestSlot** sorted;
    s32 count;
    s32 i;
    s16 empty = -1;

    count = 0;
    source = (DatRequestSlot*)RwMalloc(0x10, 0x40000);
    memcpy(source, gGlobalWork.requestSlots, 0x10);
    sorted = (DatRequestSlot**)RwMalloc(0x10, 0x40000);
    memset(sorted, 0, 0x10);
    for (i = 0; i < 4; i++)
    {
        if (source[i].requestId != empty)
            sorted[count++] = &source[i];
    }
    if (count != 0)
    {
        qsort(sorted, count, 4, datCompareRequestSlots);
        count = 0;
        while (count < 4)
        {
            if (sorted[count] != NULL)
                memcpy(&gGlobalWork.requestSlots[count], sorted[count], 4);
            else
                gGlobalWork.requestSlots[count].requestId = -1;
            count++;
        }
    }
    RwFree(sorted);
    RwFree(source);
}
#pragma opt_loop_invariants reset

/* measured: datAddRequest nd 97 -> 0 with opt_loop_invariants on at the default optimisation level: the work base is hoisted and the
   slot address is shared between the test and the found path. */
#pragma opt_loop_invariants on
static inline DatRequestSlot* datFindFreeRequestSlot(void)
{
    s32 i = 0;
    DatGlobal* work = &gGlobalWork;
    s32 empty = -1;

    while (i < 3)
    {
        if (work->requestSlots[i].requestId == empty)
        {
            DatRequestSlot* slot = &work->requestSlots[i];
            memset(slot, 0, sizeof(DatRequestSlot));
            return slot;
        }
        i++;
    }
    return NULL;
}

// FUN_0017c4e0
bool datAddRequest(s16 value)
{
    DatRequestSlot* slot = datFindFreeRequestSlot();
    if (slot == NULL) return false;
    slot->requestId = value;
    datSortRequestSlots();
    return true;
}
#pragma opt_loop_invariants reset

// FUN_0017c590
void datRemoveRequest(s16 requestId)
{
    s32 i = 0;
    s32 target = requestId;
    DatGlobal* data = &gGlobalWork;

    while (i < 3)
    {
        DatRequestSlot* slot = &data->requestSlots[i];
        if (slot->requestId == target)
        {
            slot->requestId = -1;
            break;
        }
        i++;
    }
    datSortRequestSlots();
}


/* W389 pragma: opt_loop_invariants on matches retail base-first addu in datFindRequestSlot (nd 1 -> 0 MATCH). */
#pragma push
#pragma opt_loop_invariants on
// FUN_0017c610
s16* datFindRequestSlot(s16 requestId)
{
    s32 i = 0;
    s32 target = requestId;
    DatGlobal* data = &gGlobalWork;

    for (; i < 3; i++)
    {
        if (data->requestSlots[i].requestId == target)
            return &data->requestSlots[i].requestId;
    }
    return NULL;
}
#pragma pop

// FUN_0017c670
s16* datGetRequestSlotValue(s32 index)
{
    if (gGlobalWork.requestSlots[index].requestId != -1)
        return &gGlobalWork.requestSlots[index].requestId;
    return NULL;
}

// FUN_0017c6c0
void datDrawRequestTitle(s32 x, s32 y, s32 depth, s32 color, s32 style, s32 effect, s32 slot)
{
    fclShopDrawRequestTitle(x, y, depth, color, style, effect, slot);
}

// FUN_0017c6e0
void datDrawRequestDescription(s32 x, s32 y, s32 depth, s32 color, s32 style, s32 effect, s32 slot)
{
    fclShopDrawRequestDescription(x, y, depth, color, style, effect, slot);
}

#pragma opt_loop_invariants on
// FUN_0017c700
s32 datCountRequests(void)
{
    s32 count = 0;
    s32 sentinel = -1;
    s32 i = 0;
    DatGlobal* data = &gGlobalWork;
    for (; i < 3; i++)
    {
        s32 value = data->requestSlots[i].requestId;
        if (value != sentinel) count++;
    }
    return count;
}
#pragma opt_loop_invariants reset

/* W212: first divergence is the prologue (ours 0x60-byte frame, retail 0x50).
 * Replacing the addressed u8[8] with a u64 aggregate measured identically
 * (nd228, 440/448) and was reverted; datRegisterInCompendium has no comparable date cascade. */
/* measured: opt_loop_invariants on shares the indexed base between value and counter
 * accesses, folding in the field displacements (nd 82 -> 0). */
#pragma push
#pragma opt_loop_invariants on
// FUN_0017c750
void datRequestCountEnemyDefeat(s16 charId)
{
    s32 i;
    for (i = 0; i < 3; i++)
    {
        s16 slotValue = gGlobalWork.requestSlots[i].requestId;
        if (slotValue != -1 &&
            fclShopRequestWantsEnemyDefeat(slotValue, charId) != 0)
        {
            s16* counter = &gGlobalWork.requestSlots[i].progress;
            s16 current = *counter;
            if (current < 0x7d01) *counter = current + 1;
        }
    }
}
#pragma pop

// FUN_0017c7f0
void datSetFarewellVariant(s32 index, u8 value)
{
    if (index < 0 || index >= 8) K_Assert("g_data.c", 0x180f);
    gGlobalWork.farewellVariants[index] = value;
}

// FUN_0017c860
u32 datGetFarewellVariant(s32 index)
{
    if (index < 0 || index >= 8) K_Assert("g_data.c", 0x1814);
    return gGlobalWork.farewellVariants[index];
}

// FUN_0017c8c0
DatPersonaWork* datGetPersonaByCompendium(s32 idx)
{
    K_ASSERT(idx >= 0 && idx < 256, 6177);

    if (gGlobalWork.compendium[idx].flags & PERSONA_FLAG_VALID)
    {
        return &gGlobalWork.compendium[idx];
    }

    return NULL;
}

/* W357 measured optimization_level 1: without nd12/object36 (MISMATCH), with nd0/object40 (MATCH); window 48; retained. */
// FUN_0017C960
void datSetCompendiumPersona(const DatPersonaWork* record)
{
    s32 id;

    if (record == NULL) K_Assert("g_data.c", 0x182b);
    id = record->id;
    if (id < 0 || id >= 0x100) K_Assert("g_data.c", 0x182c);
    memcpy(&gGlobalWork.compendium[record->id], record, sizeof(DatPersonaWork));
}
#pragma opt_lifetimes on
#pragma opt_loop_invariants on
/* Compares a persona record with the compendium entry of its id: -1 when the entry is not registered, 1 as soon as
 * flags, level, exp, a stat or a skill differs, else 0. */
// FUN_0017ca10
s32 datComparePersonaToCompendium(DatPersonaWork* persona)
{
    DatPersonaWork* stored;
    u16* storedSkills;
    u16* personaSkills;
    s32 id;
    s32 i;

    K_ASSERT(persona != NULL, 0x1837);
    id = persona->id;
    K_ASSERT(id >= 0 && id < 0x100, 0x1838);
    stored = &gGlobalWork.compendium[persona->id];
    if (!(stored->flags & PERSONA_FLAG_VALID))
    {
        return -1;
    }
    if (stored->flags != persona->flags)
    {
        return 1;
    }
    if (stored->level != persona->level)
    {
        return 1;
    }
    if (stored->exp != persona->exp)
    {
        return 1;
    }
    for (i = 0; i < PERSONA_STAT_MAX; i++)
    {
        if (datPersonaGetNaturalStat(stored, i) != datPersonaGetNaturalStat(persona, i))
        {
            return 1;
        }
    }
    for (i = 0; i < PERSONA_STAT_MAX; i++)
    {
        if (datPersonaGetBonusStat(stored, i) != datPersonaGetBonusStat(persona, i))
        {
            return 1;
        }
    }
    for (i = 0; i < PERSONA_STAT_MAX; i++)
    {
        if (datPersonaGetStat3(stored, i) != datPersonaGetStat3(persona, i))
        {
            return 1;
        }
    }
    storedSkills = datPersonaGetSkills(stored);
    personaSkills = datPersonaGetSkills(persona);
    for (i = 0; i < PERSONA_MAX_SKILLS; i++)
    {
        if (storedSkills[i] != personaSkills[i])
        {
            return 1;
        }
    }
    return 0;
}
#pragma opt_lifetimes reset
#pragma opt_loop_invariants reset

/* Registers a persona in the compendium when its id has no record yet (ids excluded by gPersonaTable flags bits 3 / 5
 * are skipped); returns the existing record when there is one. */
// FUN_0017cd30
DatPersonaWork* datRegisterInCompendium(DatPersonaWork* source)
{
    DatPersonaTableEntry* definition;
    DatPersonaWork* stored;
    s32 id;
    s32 storedId;
    u16 flags;

    if (source == NULL) K_Assert("g_data.c", 0x1861);
    id = source->id;
    if (id < 0 || id >= 0x100) K_Assert("g_data.c", 0x1862);
    id = source->id;
    definition = &gPersonaTable[id];
    flags = definition->flags;
    if (flags & DAT_PERSONA_DEF_SKIP_REGISTER_08) return source;
    if (flags & DAT_PERSONA_DEF_SKIP_REGISTER_20) return source;

    if (id < 0 || id >= 0x100) K_Assert("g_data.c", 0x1821);
    if ((gGlobalWork.compendium[id].flags & PERSONA_FLAG_VALID) != 0)
        stored = &gGlobalWork.compendium[id];
    else
        stored = NULL;
    if (stored != NULL) return stored;

    if (source == NULL) K_Assert("g_data.c", 0x182b);
    storedId = source->id;
    if (storedId < 0 || storedId >= 0x100)
        K_Assert("g_data.c", 0x182c);
    memcpy(&gGlobalWork.compendium[source->id], source, sizeof(DatPersonaWork));
    return NULL;
}

/* Keeping the two compendium loop invariants lets MWCC evaluate the direct global
 * access in retail order (nd 15 -> 0 with the typed definition flags). */
#pragma push
#pragma opt_propagation off
#pragma opt_loop_invariants on
/* Compendium completion percentage: registered personas * 100 / the personas gPersonaTable does not exclude. */
// FUN_0017CF00
s32 datGetCompendiumCompletionPercent(void)
{
    s32 id;
    s32 valid;
    s32 definitionId;
    s32 eligible;
    DatPersonaWork* stored;
    DatPersonaTableEntry* definitions;

    valid = 0;
    id = 0;
    while (id < 0x100)
    {
        if (id < 0 || id >= 0x100) K_Assert("g_data.c", 0x1821);
        if ((gGlobalWork.compendium[id].flags & PERSONA_FLAG_VALID) != 0)
            stored = &gGlobalWork.compendium[id];
        else
            stored = NULL;
        if (stored != NULL) valid++;
        id++;
    }

    eligible = 0;
    definitionId = 0;
    definitions = gPersonaTable;
    while (definitionId < 0x100)
    {
        u16 flags = definitions[definitionId].flags;
        if ((flags & 8) == 0 && (flags & 0x20) == 0) eligible++;
        definitionId++;
    }
    return valid * 100 / eligible;
}
#pragma pop
// FUN_0017d030
u32 datGetPairCounterSeq(void)
{
    return gGlobalWork.pairCounterSeq;
}
// FUN_0017d040
void datAdvanceReminderMessageSequence(void)
{
    gGlobalWork.pairCounterSeq = gGlobalWork.pairCounterSeq + 1;
}
static inline DatPairCounter* datFindPairCounterKey(DatPairKey key, u16 id)
{
    s32 i = 0;
    u32 keyValue = key.low;
    u32 idValue = id;
    DatGlobal* work = &gGlobalWork;

    while (i < 0x20)
    {
        if (work->pairCounters[i].key.parts.low == keyValue &&
            work->pairCounters[i].id == idValue)
        {
            return &work->pairCounters[i];
        }
        i++;
    }
    return NULL;
}

static inline DatPairCounter* datFindFreePairCounter(void)
{
    s32 j = 0;
    DatGlobal* work = &gGlobalWork;

    while (j < 0x20)
    {
        if (work->pairCounters[j].id == 0)
        {
            return &work->pairCounters[j];
        }
        j++;
    }
    return NULL;
}

/* W389 pragma: opt_loop_invariants on matches retail base-first addu in datSetPairCounter/1a0/250. */
#pragma push
#pragma opt_loop_invariants on
/* Sets the remaining count of a (key, id) shop pair counter: an existing counter whose key high part changed gets the
 * new key and count, a missing one takes a free counter; asserts a free one exists. */
// FUN_0017d060
DatPairCounter *datSetPairCounter(DatPairStoredKey key, u16 id, s16 value)
{
    DatPairCounter* found = datFindPairCounterKey(key.parts, id);
    DatPairCounter* freeEntry;

    if (found != NULL)
    {
        if (found->key.parts.high != key.parts.high)
        {
            found->key = key;
            found->remaining = value;
        }
        return found;
    }

    freeEntry = datFindFreePairCounter();
    if (freeEntry == NULL)
    {
        K_Assert("g_data.c", 0x18c5);
    }
    freeEntry->key = key;
    freeEntry->id = id;
    freeEntry->remaining = value;
    return freeEntry;
}
// FUN_0017D1A0
u32 datSubPairCounter(DatPairKey key, u16 id, s16 amount)
{
    DatPairCounter* found = datFindPairCounterKey(key, id);

    if (found != NULL)
    {
        s16 remaining = (s16)(found->remaining - amount);
        if (remaining < 0) remaining = 0;
        found->remaining = remaining;
        return found->remaining;
    }
    return 0xffffffff;
}
// FUN_0017d250
u32 datGetPairCounter(DatPairKey key, u16 id)
{
    DatPairCounter* found = datFindPairCounterKey(key, id);

    if (found != NULL) return found->remaining;
    return 0xffffffff;
}
#pragma pop
// FUN_0017d2e0
s32 datGetSkillIconIndex(u16 skillId)
{
    s32 index;

    index = datCalcGetSkillAttribute(NULL, skillId);
    {
        s8 values[0x13] = {
            0, 1, 2, 3, 4, 5, 6, 7, 8, 9,
            10, 10, 10, 10, 10, 10, 10, 10, 10
        };
        if (index == -1)
        {
            if (skillId >= 0x270)
                K_Assert("g_data.c", 0x166b);
            if (gDatSkillAttrTable[skillId].useClass == 2)
                return 0xc;
        }
        return values[index];
    }
}

// FUN_0017D3C0
void datInitShopStockHistory(void)
{
    FclShopStockResult initial[2] = { { 1, 0, 5, 0 }, { 1, 0, 5, 0 } };
    s32 i;

    i = 0;
    while (i < 9)
    {
        memcpy(&gGlobalWork.shopStockHistory[i * 2], initial, sizeof(initial));
        i++;
    }
}

/* Measured: keep the two history lookups separate (CSE off, nd 268 without),
 * and preserve their argument setup order (propagation off, nd 27 without). */
#pragma push
/* Removing this loses datCheckShopStockHistoryChange (MATCH nd0 -> MISMATCH nd268) - measured. */
#pragma opt_common_subs off
#pragma opt_propagation off
// FUN_0017D450
u32 datCheckShopStockHistoryChange(s32 index, const FclShopStockResult* fresh)
{
    FclShopStockResult saved;
    FclShopStockResult* history;
    s32 changed;

    changed = 0;
    if (fresh == NULL) {
        K_Assert("g_data.c", 0x1933);
    }
    if (index > 4) {
        return 0;
    }
    {
        const FclShopStockResult* source = &gGlobalWork.shopStockHistory[index + index];
        memcpy(&saved, source, sizeof(saved));
    }
    switch (index) {
    case 4:
        if (fresh->kind > saved.kind) {
            return 1;
        }
        break;
    case 3:
        break;
    default:
        if (fresh->count > saved.count) {
            changed = 1;
        }
        if (!changed && fresh->kind > saved.kind) {
            changed = 1;
        }
        if (!changed && fresh->value != saved.value) {
            changed = 1;
        }
        if (!changed && fresh->result != saved.result) {
            changed = 1;
        }
        if (changed) {
            if (fclShopCreateBuyListOrCheckNewRows(index, 4) != NULL) {
                return 1;
            }
            {
                s32 slot = index + index;
                DatGlobal* global;
                /* Retail scales the two slot indices separately. A nested pair scores nd 83;
                   multiplying by two or assigning global separately delays the first scale (nd 7). */
                history = &(global = &gGlobalWork)->shopStockHistory[index + index];
                memcpy(&global->shopStockHistory[slot + 1], history, sizeof(saved));
                memcpy(history, &saved, sizeof(saved));
            }
        }
        break;
    }
    return 0;
}
#pragma pop

/* Refreshes the stock history of shop `index` (0..4): builds today's stock result and, when it differs from the stored
 * one, shifts current -> previous and stores the new one. */
// FUN_0017D610
u32 datRefreshShopStock(u32 index)
{
    FclShopStockResult date;
    FclShopStockResult* history;
    u32 doubled;
    u32 result;

    if ((s32)index > 4)
    {
        result = 0;
    }
    else
    {
        fclShopFillStockSnapshot(index, &date);
        if (datCheckShopStockHistoryChange(index, &date) != 0)
        {
            doubled = index * 2;
            history = &gGlobalWork.shopStockHistory[doubled];
            memcpy(&gGlobalWork.shopStockHistory[doubled + 1], history, 8);
            memcpy(history, &date, sizeof(date));
            result = 1;
        }
        else
        {
            result = 0;
        }
    }
    return result;
}


// FUN_0017D6D0
void datGetShopStockPrevious(s32 index, FclShopStockResult* date)
{
    datGetShopStockResult(index, 1, date);
}

// FUN_0017d700
void datGetShopStockResult(s32 index, s32 slot, FclShopStockResult* date)
{
    if (date == NULL) K_Assert("g_data.c", 0x197f);
    memcpy(date, &gGlobalWork.shopStockHistory[(index << 1) + slot], 8);
}


// FUN_0017d790
s32 datGetPersonaArrivalMessage(u32 personaId)
{
    return fclCombineGetArrivalMessage(personaId);
}


// FUN_0017d7b0
u32 datGetNewGameCycle(void)
{
    return gNewGameCycleCount[0];
}

// FUN_0017d7c0
void datSetNewGameCycle(u32 value)
{
    gNewGameCycleCount[0] = value;
    if (gNewGameCycleCount[0] > 99)
        gNewGameCycleCount[0] = 99;
}


// FUN_0017d7f0
void datSetScenarioMode(u32 scenario)
{
    sScenarioMode = scenario;
}


// FUN_0017d800
u32 datGetScenarioMode(void)
{
    return sScenarioMode;
}


// FUN_0017d810
u32 datGetScenarioIndex(void)
{
    return gGlobalWork.scenarioIndex;
}

// FUN_0017d820
void datSetScenarioIndex(u32 value)
{
    gGlobalWork.scenarioIndex = value;
}


/* Camp/data bridge functions at retail 0x001675B0-0x0016C2F0. */


/* Retail globals shared by the Camp bridge state machines. */
/* Retail accesses these flag words by absolute address. */

/* Data bridge globals initialized by datPsModelLoadTable/datParseItemTblFile. */

/* Unresolved retail helpers. Old-style declarations preserve the mixed-width
 * call ABI recovered from the stripped executable. */

/* These task archive names are addressed absolutely by retail. */

/* Target entry prototypes keep all callbacks visible before their first use. */



/* Work area for the 0x14-byte state task (the first five words overlap the
 * screen work above but carry different meanings). */

/* Work area allocated by h_campFrStatusUpdatePersonaDrawTask for the persona display child. */

/* Work area allocated by h_campFrStatusCreateFrStatusFlashDrawTask (0x1c bytes). */


/* Work area used by h_campTradeUpdateEquipmentSwapDrawTask/h_campTradeDestroyEquipmentSwapDrawTask. */

/* Work area used by h_campTradeUpdateItemDiscardDrawTask/h_campTradeDestroyItemDiscardDrawTask. */

























/* opt_loop_invariants on: baseline nd1045/2096B -> on nd1038/2096B; retained. */





/* opt_loop_invariants on: baseline nd1082/1628B -> on nd1079/1628B; opt_propagation off nd1070/1600B; stacked nd1045/1596B; retained. */

/* Existing lifetime/propagation scope: baseline nd555/812B; single probes nd552/812B and nd552/808B; stacked probe nd551/808B; retained. */

/* opt_lifetimes on and opt_propagation off are both active for this draw helper. */

/* opt_lifetimes on: baseline nd1098/1576B -> on nd1087/1576B; propagation off nd1093/1576B; stacked nd1099/1576B; lifetimes retained. */



/* opt_lifetimes on: baseline nd1526/2180B -> on nd1518/2180B; retained. */

/* opt_propagation off: baseline nd1935/2576B -> off nd1912/2464B; retained. */

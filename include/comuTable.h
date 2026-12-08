#ifndef COMU_TABLE_H
#define COMU_TABLE_H

// The social link ("comu") event table: the resource "event/comuTable.bin" and the script
// "event/SiteibiEvent.bf" the scene loader (func_003bd280) keeps in one global at 0x95b070, directly after the scene
// instance (gMtSceneData, 0xb0 bytes). The loader's array stores use the table's own address as the base register
// (displacements 8 and 0x244), which a member of gMtSceneData (base 0x95afc0, displacements 0xb8 and 0x2f4) would not give.

#include "Utils.h"
#include "rw/std/stddef.h"
#include "comuSasoiData.h"

struct ScrHeader;

// 24 bytes
typedef struct SiteibiEvent
{
    u8 startMonth;      // 0x00
    u8 startDay;        // 0x01
    u8 startTime;       // 0x02
    u16 scrPrcdIdx;     // 0x04. Procedure index of the event in 'SiteibiEvent.BF' file
    u8 unk_06;          // 0x06
    u8 unk_07;          // 0x07
    u8 endMonth;        // 0x08
    u8 endDay;          // 0x09
    u8 endTime;         // 0x0a
    u8 slID;            // 0x0b. Social link ID. Is equal to 'SOCIAL_LINK_NONE' if event is unrelated to social links
    u16 slLvlReq;       // 0x0c. Social link level requirement
    u16 flagReqOn1;     // 0x0e. first 'FLG_*' that needs to be true
    u16 flagReqOn2;     // 0x10. second 'FLG_*' that needs to be true
    u16 flagReqOff1;    // 0x12. first 'FLG_*' that needs to be false
    u16 flagReqOff2;    // 0x14. second 'FLG_*' that needs to be false
    u16 flagToActivate; // 0x16. 'FLG_*' that the event needs to activate
} SiteibiEvent;

typedef struct
{
    SiteibiEvent* events;
    u32 total;
} SiteibiEventTable;

// 8-byte rows of the social-link event table (ComuTable.linkRows).
typedef struct ComuLinkRow
{
    u16 linkId;     // 0x00
    u8 level;       // 0x02: social-link level the row applies to
    u8 unk_03;      // 0x03
    u16 first;      // 0x04: dialog used when flag 0xa88 is set
    u16 second;     // 0x06
} ComuLinkRow;

// 10-byte rows of the social-link command table (ComuTable.commands).
typedef struct ComuCommandRow
{
    u8 command;     // 0x00
    u8 sub;         // 0x01
    u16 id;         // 0x02
    u8 mode;        // 0x04
    u8 unk_05;      // 0x05
    u16 value;      // 0x06
    u16 flagId;     // 0x08: while this flag is clear the row still applies
} ComuCommandRow;

// 0x20-byte record of a calendar day event (ComuTable.dayEvents, 0x40 of them). FUN_003beab0 finds the
// record of a (month, day); FUN_003beb10 returns it.
typedef struct ComuDayEvent
{
    u8 month;       // 0x00
    u8 day;         // 0x01
    u8 dueMonth;    // 0x02. With dueDay: the date datFindDueDayEvent compares with today to find the started slot that is due
    u8 dueDay;      // 0x03
    s16 entryIds[4]; // 0x04. Up to four (id, value) entries; both readers walk the first progress + 2 of them. The script reads
                     // the ids as social link ids; FUN_00173040 hands out what they name (4000 and up are items, below are equipment)
    u8 entryValues[4]; // 0x0c. The rank each link needs (script), or how many of that id to hand out (FUN_00173040)
    u32 prices[3];  // 0x10. Price of each of the three offered items (shown in message variables 5..7; datRegisterDayEvent pays it from the money)
    u16 pitchIdx;   // 0x1c. Which sales pitch text the TV shopping show reads out (comuDataGetDayEventPitch, 1..5)
    u8 unk_1e[2];   // 0x1e
} ComuDayEvent;
typedef char ComuDayEvent_sizeof[(sizeof(ComuDayEvent) == 0x20) ? 1 : -1];

/* 0x1a-byte community table record: id byte, one byte, a prompt, then nine flag ids. */
typedef struct ComuTableEntry
{
    u8 id;                  // 0x00
    u8 unk_01;              // 0x01
    ComuSasoiPrompt prompt; // 0x02. Copied into the candidate by FUN_003be2a0 (kind 2)
    u16 flags[9];           // 0x08. Flag ids; FUN_003be1c0 reads them by field number 2..10
} ComuTableEntry;
typedef char ComuTableEntry_sizeof[(sizeof(ComuTableEntry) == 0x1a) ? 1 : -1];

/* 2-byte rows of the social-link availability table: link id and the rank it needs. */
typedef struct ComuRequirementRow
{
    u8 socialLink;  // 0x00
    u8 minLevel;    // 0x01
} ComuRequirementRow;

/* 6-byte world position of a social-link spot, indexed by link id - 6. */
typedef struct ComuSpotPos
{
    s16 x;  // 0x00
    s16 y;  // 0x02
    s16 z;  // 0x04
} ComuSpotPos;

/* 5-byte rows of the dated social-link schedule: calendar date, link id and rank window. */
typedef struct ComuScheduleRow
{
    u8 month;       // 0x00
    u8 day;         // 0x01
    u8 socialLink;  // 0x02
    u8 minLevel;    // 0x03
    u8 maxLevel;    // 0x04
} ComuScheduleRow;

/* 6-byte rows that map (id, variant, subVariant) to a result; subVariant 0xff matches any. */
typedef struct ComuLookupRow
{
    u16 id;
    u8 variant;
    u8 subVariant;
    u8 result;
    u8 pad;
} ComuLookupRow;

// Header of "comuTable.bin" (comuPack.pak). Version 1 is the only one the loader accepts.
typedef struct ComuTableFileEntry
{
    u32 offset; // 0x00. From the start of the file; 0 when the resource is absent
    u32 size;   // 0x04. Bytes
} ComuTableFileEntry;

#define COMU_TABLE_FILE_ENTRIES 0x90

typedef struct ComuTableFile
{
    u16 version;                                       // 0x00
    u8 tableNo;                                        // 0x02
    u8 unk_03;                                         // 0x03
    ComuTableFileEntry directory[COMU_TABLE_FILE_ENTRIES]; // 0x04
} ComuTableFile;

// Resources the loader keeps in data[]/size[]: 0x8f slots. The loader walks all 0x90 file entries (003BD310-003BD370).
#define COMU_TABLE_DIRECTORY_SIZE 0x8f
#define COMU_TABLE_COPY_SIZE 0x1e

// A resource of unknown record type: its address and its record count
typedef struct ComuTableRef
{
    void* data;  // 0x00
    s32 count;   // 0x04
} ComuTableRef;

typedef struct ComuTable
{
    ComuTableFile* file;                       // 0x000. "comuTable.bin" found in the comuPack.pak cache
    struct ScrHeader* scriptHeader;            // 0x004. "SiteibiEvent.bf": script of the dated events (func_003bdd60 starts a task from it)
    u8* data[COMU_TABLE_DIRECTORY_SIZE];       // 0x008. file + directory[k].offset, NULL where the offset is 0. Byte addresses: a reader views one as its record type
    u32 size[COMU_TABLE_DIRECTORY_SIZE];       // 0x244. directory[k].size
    ComuSasoiRankBlock* copy0[COMU_TABLE_COPY_SIZE];   // 0x480. data[0x00..0x1d]: per-link rank tables
    ComuSasoiLevelBlock* copy1[COMU_TABLE_COPY_SIZE];  // 0x4f8. data[0x20..0x3d]: per-link level prompts
    void* copy2[COMU_TABLE_COPY_SIZE];         // 0x570. data[0x40..0x5d]
    SiteibiEventTable siteibi;                 // 0x5e8. data[0x60]: dated events (0x18 bytes each)
    ComuTableRef physicalConditions;           // 0x5f0. data[0x6a], size / 4 (func_003bd890): CalendarDateRecord {month, day, pcId, condition} rows; clndApplyScheduledConditions calls datSetPhysicalCondition(pcId, condition) on the matching date, clndPcHasEventToday tests the pcId
    ComuTableRef flagChanges;                  // 0x5f8. data[0x6b], size / 6 (func_003bd8a0): CalendarFlagRecord {month, day, setFlag, clearFlag} rows, the flag changes that apply on a calendar date
    ComuCommandRow* commands;                  // 0x600. data[0x70]
    s32 commandCount;                          // 0x604
    ComuOutingAgenda outings;                  // 0x608. data[0x63..0x66]
    ComuSasoiBlackout* blackouts;              // 0x628. data[0x68]
    s32 blackoutCount;                         // 0x62c
    ComuTableRef unk_630;                      // 0x630. data[0x69], size / 3
    ComuSasoiState sasoi;                      // 0x638. data[0x72], data[0x73]
    u8* giftPoints;                            // 0x648. data[0x74]: 0x10 gift points per social link
    s32 giftPointCount;                        // 0x64c. size / 16
    ComuSasoiSlot* slots;                      // 0x650. data[0x8b]
    s32 slotCount;                             // 0x654
    ComuRequirementRow* requirements;          // 0x658. data[0x75]
    s32 requirementCount;                      // 0x65c. size / 2
    ComuClassEvent* classEvents;               // 0x660. data[0x7d]: the class scenes of the calendar
    s32 classEventCount;                       // 0x664
    ComuScheduleRow* schedule;                 // 0x668. data[0x80]
    s32 scheduleCount;                         // 0x66c
    void* unk_670;                             // 0x670. data[0x81]
    ComuSasoiRule* rules;                      // 0x674. data[0x83]
    s32 ruleCount;                             // 0x678
    u16 (*gifts)[4];                           // 0x67c. data[0x84]: four rows of four gift item ids
    const u8* giftThresholds;                  // 0x680. data[0x86]: point limits that decide the gift outcome
    f32* arcanaBonus;                          // 0x684. data[0x85]: one f32, the social link point multiplier FUN_003bdb80 returns; g_data.c applies it when the hero owns a persona of the link's arcana (datFindHeroPersonaForSocialLink)
    ComuSasoiPrompt* promptsKind3;             // 0x688. data[0x77]: one prompt per link
    void* unk_68c;                             // 0x68c. data[0x7f]
    u8* linkFlags;                             // 0x690. data[0x7e]: one byte per social link
    ComuSasoiPrompt* promptsKind4;             // 0x694. data[0x78]: one prompt per link
    ComuSasoiPrompt* promptsKind6;             // 0x698. data[0x79]: four prompts for each of links 6 and up
    ComuSpotPos* spots;                        // 0x69c. data[0x7a]
    ComuTableEntry* records;                   // 0x6a0. data[0x7b]
    s32 recordCount;                           // 0x6a4. size / 26
    ComuDayEvent* dayEvents;                   // 0x6a8. data[0x7c]: 0x40 records
    ComuLookupRow* lookups;                    // 0x6ac. data[0x87]
    s32 lookupCount;                           // 0x6b0. size / 6
    ComuLinkRow* linkRows;                     // 0x6b4. data[0x88]
    s32 linkRowCount;                          // 0x6b8. size / 8
} ComuTable;
typedef char ComuTable_sizeof[(sizeof(ComuTable) == 0x6bc) ? 1 : -1];
typedef char ComuTable_data_at_0x08[(offsetof(ComuTable, data) == 0x08) ? 1 : -1];
typedef char ComuTable_size_at_0x244[(offsetof(ComuTable, size) == 0x244) ? 1 : -1];
typedef char ComuTable_copy0_at_0x480[(offsetof(ComuTable, copy0) == 0x480) ? 1 : -1];
typedef char ComuTable_siteibi_at_0x5e8[(offsetof(ComuTable, siteibi) == 0x5e8) ? 1 : -1];
typedef char ComuTable_outings_at_0x608[(offsetof(ComuTable, outings) == 0x608) ? 1 : -1];
typedef char ComuTable_sasoi_at_0x638[(offsetof(ComuTable, sasoi) == 0x638) ? 1 : -1];
typedef char ComuTable_gifts_at_0x67c[(offsetof(ComuTable, gifts) == 0x67c) ? 1 : -1];
typedef char ComuTable_linkRows_at_0x6b4[(offsetof(ComuTable, linkRows) == 0x6b4) ? 1 : -1];

extern ComuTable gComuTable;

ComuTable* FUN_003bd870(void);
ComuDayEvent* FUN_003beb10(int index);

#endif

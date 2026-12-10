#include "Kosaka/Field/k_fldFrame.h"
#include "Main/admini.h"
#include "h_snd.h"
#include "Script/scrScriptProcess.h"
#include "Kosaka/k_view.h"
#include "Kosaka/k_assert.h"
#include "temporary.h"
#include "temporary.h"
#include "include_asm.h"
#include "Scene/mt_sceneFunc.h"
#include "Scene/mt_scene.h"
#include "Graphics/Effect/effMisc.h"
#include "comuSasoiData.h"
#include "comuSasoi.h"
#include "comuTimerSequence.h"
#include "datCalendarCondition.h"
#include "Scene/resrcManager.h"
#include "Graphics/Model/mdlManager.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "libm.h"
#include "h_cdvd.h"
#include "Graphics/Model/mdlEffect.h"
#include "Event/Comu/comuFunction.h"
#include "Main/datSocialLink.h"
#include "Event/Fcl/fclCombineTypes.h"
#include "Script/scrTraceCode.h"
#include "g_flags.h"
#include "Kernel/Kwln/kwln.h"
#include "datCalendar.h"
#include "Kosaka/Field/k_shadow.h"
#include "Main/g_data.h"
#include "pcId.h"
#include "GameIds/socialLinkIds.h"
extern u32 DAT_007ce66c;
extern u32 datIsSocialLinkIdValid(s16 socialLink);
extern s8 datGetSocialLinkLevel(s16 socialLink);
extern u32 datSocialLinkLevelIsNotZero(s16 socialLink);
extern void datSetSocialLinkLevel(s16 socialLink,s8 level);
extern s8 func_0016dd20(s16 socialLink);
extern s32 clndGetCurrentMonth(void);
extern s32 clndGetCurrentDay(void);
extern u32 func_003c2c50(u32 comuId);
extern u32 datGetExp(s16 pcId);
extern u32 func_003c3e80(ComuSasoiCandidate* event);
extern const char* sComuPackPath;
     // "event/comuPack.pak"
extern const char* sComuTablePath;
    // "event/comuTable.bin"
extern const char* sSiteibiEventPath;
 // "event/SiteibiEvent.bf"
extern HCdvd* sComuPackCdvd;
/* Spot record filled with the position of the link picked by FUN_003be020. */
typedef struct SceneComuSpot
{
    u8 unk_00;              // 0x00
    u8 socialLink;          // 0x01
    u8 unk_02[0x28];        // 0x02
    ComuSpotPos pos;        // 0x2a
} SceneComuSpot;
/* 0x1c-byte sound request posted by the scene boot machine. */
typedef struct SceneSoundRequest
{
  u32 unk_00[3];
  u32 id;        /* 0x0c */
  u32 arg;       /* 0x10 */
  u32 flag;      /* 0x14 */
  u32 unk_18;
} SceneSoundRequest;
/* Scene boot/teleport state shared by the two state machines. */
typedef struct SceneBootState
{
  int phase;     /* 0x00 */
  int brief;     /* 0x04 */
  int briefMax;  /* 0x08 */
} SceneBootState;

/* Loader of the social link event table (comuPack.pak: comuTable.bin and SiteibiEvent.bf).
   Residual (2 of 378 instructions): the directory loop's closing compare is `slti $at` in retail, `slti $v1` here.
   measured: opt_loop_invariants on hoists the table bases out of the directory and copy loops (retail keeps &gComuTable in a
   register with displacements 8/0x244); no other opt_* knob changes the two words. */
#pragma push
#pragma opt_loop_invariants on
// FUN_003BD280
void func_003bd280(void)
{
    u32 size;
    s32 i;
    ComuTableFileEntry* entry;
    u8* fileBytes;
    s32 j;
    s32 k;
    s32 l;

    sComuPackCdvd = H_Cdvd_Request(sComuPackPath, 1);
    H_Cdvd_ReadSync(sComuPackCdvd);
    gComuTable.file = H_Cdvd_CacheFindFile(sComuTablePath, &size);
    gComuTable.scriptHeader = H_Cdvd_CacheFindFile(sSiteibiEventPath, &size);
    if (gComuTable.file->version != 1) {
        printf("error!! comuTableBinFile Version Invalid  SupportVersion=%d (%d)", 1, gComuTable.file->version);
        gComuTable.file = NULL;
        return;
    }
    entry = gComuTable.file->directory;
    /* The bound is `<=` over the 0x8f-slot tables, so the loop runs for 0x90 entries (003BD310-003BD370: slti 0x90; the `<` form gives
       `slti $v1`, retail's `<=` gives `slti $at`). The 144th entry stores its resolved offset in size[0] (0x95b2b4) and its size in
       copy0[0] (0x95b480); the copy loop below rewrites copy0[0], size[0] is never read, so the overrun is harmless and kept. */
    for (i = 0; i <= COMU_TABLE_DIRECTORY_SIZE; i++) {
        if (entry->offset != 0) {
            fileBytes = (u8*)gComuTable.file;
            gComuTable.data[i] = fileBytes + entry->offset; /* runtime-sized blobs: offsets from the file's directory */
        } else {
            gComuTable.data[i] = NULL;
        }
        gComuTable.size[i] = entry->size;
        entry++;
    }
    printf("comuTableBinFile Load version=%d tableno=%d\n", gComuTable.file->version, gComuTable.file->tableNo);
    for (j = 0; j < COMU_TABLE_COPY_SIZE; j++) {
        gComuTable.copy0[j] = (ComuSasoiRankBlock*)gComuTable.data[j];
    }
    for (k = 0; k < COMU_TABLE_COPY_SIZE; k++) {
        gComuTable.copy1[k] = (ComuSasoiLevelBlock*)gComuTable.data[0x20 + k];
    }
    for (l = 0; l < COMU_TABLE_COPY_SIZE; l++) {
        gComuTable.copy2[l] = gComuTable.data[0x40 + l];
    }
    if (gComuTable.data[0x60] != NULL) {
        gComuTable.siteibi.events = (SiteibiEvent*)gComuTable.data[0x60];
        gComuTable.siteibi.total = gComuTable.size[0x60] / 24;
    }
    if (gComuTable.data[0x6a] != NULL) {
        gComuTable.physicalConditions.data = gComuTable.data[0x6a];
        gComuTable.physicalConditions.count = gComuTable.size[0x6a] / 4;
    }
    if (gComuTable.data[0x6b] != NULL) {
        gComuTable.flagChanges.data = gComuTable.data[0x6b];
        gComuTable.flagChanges.count = gComuTable.size[0x6b] / 6;
    }
    gComuTable.commands = (ComuCommandRow*)gComuTable.data[0x70];
    gComuTable.commandCount = gComuTable.size[0x70] / 10;
    gComuTable.outings.fixedA = (const ComuFixedOuting*)gComuTable.data[0x63];
    gComuTable.outings.fixedACount = gComuTable.size[0x63] / 3;
    gComuTable.outings.fixedB = (const ComuFixedOuting*)gComuTable.data[0x64];
    gComuTable.outings.fixedBCount = gComuTable.size[0x64] / 3;
    gComuTable.outings.randomA = (const ComuRandomOuting*)gComuTable.data[0x65];
    gComuTable.outings.randomACount = gComuTable.size[0x65] / 5;
    gComuTable.outings.randomB = (const ComuRandomOuting*)gComuTable.data[0x66];
    gComuTable.outings.randomBCount = gComuTable.size[0x66] / 5;
    gComuTable.blackouts = (ComuSasoiBlackout*)gComuTable.data[0x68];
    gComuTable.blackoutCount = gComuTable.size[0x68] / 5;
    gComuTable.unk_630.data = gComuTable.data[0x69];
    gComuTable.unk_630.count = gComuTable.size[0x69] / 3;
    gComuTable.sasoi.entries = (ComuSasoiEntry*)gComuTable.data[0x72];
    gComuTable.sasoi.entryCount = gComuTable.size[0x72] / 24;
    gComuTable.sasoi.pairs = (ComuSasoiPair*)gComuTable.data[0x73];
    gComuTable.sasoi.pairCount = gComuTable.size[0x73] / 2;
    gComuTable.giftPoints = gComuTable.data[0x74];
    gComuTable.giftPointCount = gComuTable.size[0x74] / 16;
    gComuTable.slots = (ComuSasoiSlot*)gComuTable.data[0x8b];
    gComuTable.slotCount = gComuTable.size[0x8b] / 3;
    gComuTable.requirements = (ComuRequirementRow*)gComuTable.data[0x75];
    gComuTable.requirementCount = gComuTable.size[0x75] / 2;
    gComuTable.promptsKind3 = (ComuSasoiPrompt*)gComuTable.data[0x77];
    gComuTable.unk_68c = gComuTable.data[0x7f];
    gComuTable.linkFlags = gComuTable.data[0x7e];
    gComuTable.promptsKind4 = (ComuSasoiPrompt*)gComuTable.data[0x78];
    gComuTable.promptsKind6 = (ComuSasoiPrompt*)gComuTable.data[0x79];
    gComuTable.spots = (ComuSpotPos*)gComuTable.data[0x7a];
    gComuTable.records = (ComuTableEntry*)gComuTable.data[0x7b];
    gComuTable.recordCount = gComuTable.size[0x7b] / 26;
    gComuTable.schedule = (ComuScheduleRow*)gComuTable.data[0x80];
    gComuTable.scheduleCount = gComuTable.size[0x80] / 5;
    gComuTable.classEvents = (ComuClassEvent*)gComuTable.data[0x7d];
    gComuTable.classEventCount = gComuTable.size[0x7d] / 12;
    gComuTable.dayEvents = (ComuDayEvent*)gComuTable.data[0x7c];
    gComuTable.unk_670 = gComuTable.data[0x81];
    gComuTable.rules = (ComuSasoiRule*)gComuTable.data[0x83];
    gComuTable.ruleCount = gComuTable.size[0x83] / 12;
    gComuTable.gifts = (u16 (*)[4])gComuTable.data[0x84];
    gComuTable.arcanaBonus = (f32*)gComuTable.data[0x85];
    gComuTable.giftThresholds = gComuTable.data[0x86];
    gComuTable.lookups = (ComuLookupRow*)gComuTable.data[0x87];
    gComuTable.lookupCount = gComuTable.size[0x87] / 6;
    gComuTable.linkRows = (ComuLinkRow*)gComuTable.data[0x88];
    gComuTable.linkRowCount = gComuTable.size[0x88] / 8;
}
#pragma opt_loop_invariants reset
#pragma pop
// FUN_003BD870


ComuTable* FUN_003bd870(void)
{
  return &gComuTable;
}
// FUN_003BD880


SiteibiEventTable* Comu_GetSiteibiEvtTable(void)
{
  return &gComuTable.siteibi;
}
// FUN_003BD890


ComuTableRef* func_003bd890(void)
{
  return &gComuTable.physicalConditions;
}
// FUN_003BD8A0


ComuTableRef* func_003bd8a0(void)
{
  return &gComuTable.flagChanges;
}
#pragma push
/* opt_loop_invariants on: measured off nd 43, object 236/240; on nd 0, object 236/240 (MATCH); retain on. */
#pragma opt_loop_invariants on
// FUN_003BD8B0


u32 FUN_003bd8b0(u32 id, u32 variant, s32 subVariant)
{
  int index = 0;
  ComuLookupRow *entries = gComuTable.lookups;
  int count = gComuTable.lookupCount;
  u32 wildcard = 0xff;

  for (; index < count; index++) {
    ComuLookupRow *entry = &entries[index];

    if (entry->subVariant == wildcard) {
      if (id == entry->id && variant == entry->variant) {
        return entry->result;
      }
    } else if (id == entry->id && variant == entry->variant
               && subVariant == entry->subVariant) {
      return entry->result;
    }
  }

  if ((s32)id >= 0 && (s32)id < 500) {
    return 0;
  }
  if ((s32)id >= 990 && (s32)id < 1000) {
    return 0;
  }
  return (u32)-1;
}
#pragma pop
// FUN_003BD9A0
u16 FUN_003bd9a0(u32 linkId,u32 level)
{
  const ComuLinkRow* rows;
  const ComuLinkRow* row;
  s32 count;
  s32 i;

  i = 0;
  rows = gComuTable.linkRows;
  count = gComuTable.linkRowCount;
  for (; i < count; i++) {
    row = &rows[i];
    if (linkId != row->linkId) {
      continue;
    }
    if (level != row->level) {
      continue;
    }
    if (datIsFlagSet(FLG_CLND_SCHOOL_ACTIVITY_DAY) == 1) {
      const ComuLinkRow* found = gComuTable.linkRows;
      return found[i].first;
    } else {
      const ComuLinkRow* found = gComuTable.linkRows;
      return found[i].second;
    }
  }
  return 0;
}
/* Measured: opt_propagation off keeps the row offset for the value reload after the scenario flag check (nd 16 -> 0). */
#pragma push
#pragma opt_propagation off
// FUN_003BDA60
u32 FUN_003bda60(u32 command,u32 sub,u32 id,u32 mode)
{
  ComuCommandRow* rows;
  ComuCommandRow* row;
  s32 count;
  s32 i;

  count = gComuTable.commandCount;
  for (i = 0; i < count; i++) {
    rows = gComuTable.commands;
    row = &rows[i];
    if (command != row->command) {
      continue;
    }
    if (sub != row->sub) {
      continue;
    }
    if (id != row->id) {
      continue;
    }
    if (mode != row->mode) {
      continue;
    }
    if (row->flagId != 0) {
      if (datIsFlagSet(row->flagId) != 1) {
        return gComuTable.commands[i].value;
      }
    } else {
      return row->value;
    }
  }
  return 0xffffffff;
}
#pragma pop
// FUN_003BDB80


float FUN_003bdb80(void)



{

  return *gComuTable.arcanaBonus;

}
// FUN_003BDBA0


const u8* Comu_GetGiftThresholds(void)



{

  return gComuTable.giftThresholds;

}
// FUN_003BDBB0


u16 FUN_003bdbb0(void)



{

  const u16* points = (const u16*)gComuTable.data[0x89];

  return *points;

}

#pragma push
#pragma opt_propagation off
// FUN_003BDBD0
void FUN_003bdbd0(s32 socialLink)
{
    s32 i;
    u32 ready;

    if (datIsSocialLinkIdValid((s16)socialLink) != 0 && FUN_00172a50((s16)socialLink) != 0) {
        for (i = 0; i < 6; i++) {
            if (socialLink != i + 6) {
                if (datIsSocialLinkIdValid((s16)(i + 6)) == 0) {
                    K_Assert("comuFunction.c", 0x1b6);
                }
                if (datSocialLinkLevelIsNotZero((s16)(i + 6)) == 0) {
                    ready = 0;
                } else if (FUN_00172a50((s16)(i + 6)) == 0) {
                    ready = 0;
                } else if (datGetSocialLinkLevel((s16)(i + 6)) >= gComuTable.data[0x8c][i]) {
                    ready = 1;
                } else {
                    ready = 0;
                }
                if (ready) {
                    u16 points = *(const u16*)gComuTable.data[0x8a];
                    /* Retail reads these stored bits as signed at 003bdd00; a signed storage model was nd 41. */
                    datSubtractSocialLinkDaysToReverse(i + 6, (s16)points);
                }
            }
        }
    }
}
#pragma pop

// FUN_003BDD40

const ComuOutingAgenda* FUN_003bdd40(void)
{
  return &gComuTable.outings;
}

// FUN_003BDD50

ComuSasoiState* FUN_003bdd50(void)
{
  return &gComuTable.sasoi;
}

// FUN_003BDD60


KwlnTask* func_003bdd60(u32 handle,u32 value)



{

  return scrCreateTaskFromHeader(handle, gComuTable.scriptHeader, value);

}

// FUN_003BDD90


const u32* FUN_003bdd90(int index)



{

  const ComuTable* table = &gComuTable;
  const u32* result;

  

  if (0x1e < index) {

    result = 0;

  }

  else {

    /* Retail's bound admits index 0x1e, one past copy2: the read lands on the first word of the next table (siteibi.events). */
    result = table->copy2[index];

  }

  return result;

}

// FUN_003BDDD0

s16* func_003bddd0(void)
{
  return (s16*)gComuTable.data[0x82];
}

// FUN_003BDDE0


void FUN_003bdde0(void)



{
  extern u32 FUN_0016e100(s16 socialLink);
  /* This caller uses the s32 ABI; the settled callers above intentionally materialize long arguments. */
  extern s32 FUN_001717c0(s32 socialLink);
  extern s8 FUN_0016dba0(s16 socialLink);
  extern s16 datGetSocialLinkDaysToReverse(s32 socialLink);
  extern void datSetSocialLinkReversedFlag(s32 socialLink,s32 value);

  char kind;

  short rank;

  u32 flag;

  int linkId;

  

  for (linkId = 0; linkId < SOCIAL_LINK_COUNT; linkId = linkId + 1) {


    if (((((flag = FUN_0016e100((short)linkId)) != 0) &&

          ((flag = FUN_001717c0(linkId)) != 1)) &&

         ((flag = FUN_00172160(linkId)) != 1)) &&

        ((kind = FUN_0016dba0((short)linkId)) != '\n')) {

      datSubtractSocialLinkDaysToReverse(linkId,1);

      rank = datGetSocialLinkDaysToReverse(linkId);

      if (rank < 1) {

        datSetSocialLinkReversedFlag(linkId,1);

      }

    }

  }

  return;

}

// FUN_003BDED0


u32 FUN_003bded0(s32 socialLink)
{
  u32 maxLevel;
  s32 reached;

  maxLevel = datGetSocialLinkLevel((s16)socialLink);
  if (maxLevel == 10) {
    return COMU_EVENT_MAX_RANK;
  }
  reached = FUN_00172160(socialLink);
  if (reached == 1) {
    return COMU_EVENT_BROKEN;
  }
  reached = FUN_001717c0(socialLink);
  if (reached == 1) {
    return COMU_EVENT_REVERSED;
  }
  reached = FUN_00172660(socialLink);
  if (reached == 1) {
    reached = FUN_003be1c0(socialLink, maxLevel + 1);
    if (reached == 1) {
      return COMU_EVENT_RANKUP_RECORD;
    }
    return COMU_EVENT_RANKUP;
  }
  return COMU_EVENT_HANGOUT;
}

// FUN_003BDFC0


u8 FUN_003bdfc0(int linkId)



{

  u32 valid;

  

  valid = datIsSocialLinkIdValid((short)linkId);

  if (valid == 0) {

    K_Assert("comuFunction.c",0x291);

  }

  return gComuTable.linkFlags[linkId];

}

// FUN_003BE020
u32 FUN_003be020(s32 unused, void* record, u32 socialLink)
{
    SceneComuSpot* spot = record;
    ComuRequirementRow* requirements;
    s32 count;
    s32 i;
    s32 id;
    s32 level;
    s32 minLevel;
    ComuSpotPos* pos;

    requirements = gComuTable.requirements;
    count = gComuTable.requirementCount;
    for (i = 0; i < count; i++) {
        id = requirements[i].socialLink;
        if (socialLink != id) {
            continue;
        }
        minLevel = requirements[i].minLevel;
        if (FUN_00172a50((s16)id) == 0) {
            continue;
        }
        if (datSocialLinkLevelIsNotZero((s16)id) == 1) {
            level = datGetSocialLinkLevel((s16)id);
        } else {
            level = 0;
        }
        if (level < minLevel) {
            continue;
        }
        if (level > 0 && (FUN_001717c0(id) == 1 || FUN_00172160(id) == 1)) {
            continue;
        }
        pos = &gComuTable.spots[id - 6];
        spot->pos = *pos;
        spot->socialLink = id;
        return 1;
    }
    return 0;
}

// FUN_003BE1A0

u32 FUN_003be1a0(ComuSasoiCandidate* record)
{
  return record->promptCount == 3;
}

/* Measured: opt_loop_invariants on lifts the field index scale out of the record scan (nd 111 -> 0). */
#pragma push
#pragma opt_loop_invariants on
// FUN_003BE1C0
u32 FUN_003be1c0(u32 id, s32 fieldIndex)
{
  s32 count;
  s32 i;

  count = gComuTable.recordCount;
  if (fieldIndex < 2) {
    return 0;
  }

  for (i = 0; i < count; i++) {
    ComuTableEntry *rows = gComuTable.records;
    if (id == rows[i].id && rows[i].flags[fieldIndex - 2] != 0 &&
        datGetFlag(rows[i].flags[fieldIndex - 2]) == 0) {
      return 1;
    }
  }
  return 0;
}
#pragma pop

/* The prompt of a link's record in the comu table, NULL when the table has none. */
static inline ComuSasoiPrompt* comuFindRecordPrompt(u32 comuId)
{
    s32 count;
    s32 i;

    count = gComuTable.recordCount;
    for (i = 0; i < count; i++) {
        if (comuId == gComuTable.records[i].id) {
            return &gComuTable.records[i].prompt;
        }
    }
    return NULL;
}

/* Candidate record builder: fills a ComuSasoiCandidate (or the pending request's entry) with the prompts of one link for one kind
   (0..5: rank of the link; 7: pending invitation). `advance` raises the link's rank (kind 1) or picks the invitation by *choice (kind 7).
   Retail clears the third halfword's high byte only in kind 3 (ComuSasoiPrompt.flag).
   measured: opt_loop_invariants and opt_lifetimes together 22 edits; loop_invariants alone 40, lifetimes alone 24, neither 42; the kind 2
   search as an inlined find-or-NULL helper (the NULL assignment sits after the loop, where retail has it) and reading
   gComuTable.records at each use (the loop-invariant load lands after `i = 0`) closed the last 22. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
// FUN_003BE2A0
u32 FUN_003be2a0(s32 advance, s32* choice, u32 comuId, u32 kind, void* record)
{
    ComuSasoiState* state;
    s32 rank;
    s32 level;
    ComuSasoiCandidate* candidate = record;
    s32 linkIndex;
    ComuSasoiPrompt* recordPrompt;
    s32 count;
    ComuSasoiEntry* invite;
    ComuSasoiRankRow* row;
    ComuSasoiEntry* entries;
    s32 i;
    ComuSasoiPrompt* levelPrompts;
    s32 tableCount;
    s32 j;
    s32 matches;
    ComuTable* table;
    u16 list[0x20];

    table = &gComuTable;
    count = 0;
    if (datIsSocialLinkIdValid((s16)comuId) == 0) {
        K_Assert("comuFunction.c", 0x32a);
    }
    memset(candidate, 0, sizeof(ComuSasoiCandidate));
    candidate->comuId = comuId;
    candidate->kind = kind;
    level = datGetSocialLinkLevel((s16)comuId);
    if (level <= 0) {
        return 0;
    }
    switch (kind) {
    case COMU_EVENT_HANGOUT:
        if (table->copy0[comuId] == NULL) {
            K_Assert("comuFunction.c", 0x339);
        }
        rank = func_0016dd20((s16)comuId);
        if (rank > 9) {
            rank = 9;
        }
        row = &table->copy0[comuId]->rows[(level - 1) * 10 + rank];
        count += 2;
        candidate->prompts[0] = row->prompts[0];
        candidate->prompts[1] = row->prompts[1];
        if (row->spotLink != 0) {
            if (FUN_003be020(comuId, candidate, row->spotLink) == 1) {
                count++;
            }
        }
        break;
    case COMU_EVENT_RANKUP:
        if (table->copy1[comuId] == NULL) {
            K_Assert("comuFunction.c", 0x351);
        }
        levelPrompts = table->copy1[comuId]->levels[level - 1];
        candidate->prompts[0] = levelPrompts[0];
        candidate->prompts[1] = levelPrompts[1];
        candidate->prompts[2] = levelPrompts[2];
        candidate->prompts[3] = levelPrompts[3];
        count = 3;
        if (advance == 1) {
            datSetSocialLinkLevel((s16)comuId, (s8)(level + 1));
        }
        break;
    case COMU_EVENT_RANKUP_RECORD:
        recordPrompt = comuFindRecordPrompt(comuId);
        if (recordPrompt == NULL) {
            K_Assert("comuFunction.c", 0x365);
        }
        candidate->prompts[0] = *recordPrompt;
        count = 1;
        break;
    case COMU_EVENT_REVERSED:
        candidate->prompts[0] = gComuTable.promptsKind3[comuId];
        candidate->prompts[0].flag = 0;
        count = 1;
        break;
    case COMU_EVENT_BROKEN:
        candidate->prompts[0] = gComuTable.promptsKind4[comuId];
        count = 1;
        break;
    case COMU_EVENT_MAX_RANK:
        if (table->copy0[comuId] == NULL) {
            K_Assert("comuFunction.c", 0x37d);
        }
        candidate->prompts[0] = table->copy0[comuId]->closing;
        count = 1;
        break;
    case COMU_EVENT_ROMANCE_STATUS:
        if (FUN_00172a50((s16)comuId) == 0) {
            K_Assert("comuFunction.c", 0x388);
        }
        linkIndex = func_003c2570(comuId);
        candidate->prompts[0] = gComuTable.promptsKind6[(comuId - 6) * 4 + linkIndex];
        count = 1;
        break;
    case COMU_EVENT_INVITATION:
        state = &gComuTable.sasoi;
        matches = 0;
        entries = state->entries;
        tableCount = state->entryCount;
        for (i = 0; i < tableCount; i++) {
            if (comuId == entries[i].comuId) {
                if (matches >= 0x20) {
                    break;
                }
                list[matches] = i;
                matches++;
            }
        }
        if (matches == 0) {
            K_Assert("comuFunction.c", 0x3b3);
            return 0;
        }
        if (advance == 1) {
            invite = &entries[list[*choice]];
        } else {
            if (level < 2 || level >= 10) {
                K_Assert("comuFunction.c", 0x3ca);
            }
            invite = &entries[list[level - 2]];
        }
        candidate->prompts[0] = invite->prompts[0];
        candidate->prompts[1] = invite->prompts[1];
        for (j = 0; j < 5; j++) {
            candidate->values[j] = invite->values[j];
        }
        count = 2;
        break;
    default:
        break;
    }
    candidate->promptCount = count;
    return 1;
}
#pragma opt_lifetimes reset
#pragma opt_loop_invariants reset
#pragma pop

// FUN_003BE8E0
u32 FUN_003be8e0(s32 socialLink, void* entry)
{
  u32 kind;
  s32 maxLevel;
  s32 reached;

  if ((socialLink >= SOCIAL_LINK_COUNT) || (socialLink < 0)) {
    K_Assert("comuFunction.c",0x3e8);
  }

  maxLevel = datGetSocialLinkLevel((s16)socialLink);
  if (maxLevel == 10) {
    kind = COMU_EVENT_MAX_RANK;
  }
  else {
    reached = FUN_00172160(socialLink);
    if (reached == 1) {
      kind = COMU_EVENT_BROKEN;
    }
    else {
      reached = FUN_001717c0(socialLink);
      if (reached == 1) {
        kind = COMU_EVENT_REVERSED;
      }
      else {
        reached = FUN_00172660(socialLink);
        if (reached == 1) {
          reached = FUN_003be1c0(socialLink, maxLevel + 1);
          if (reached == 1) {
            kind = COMU_EVENT_RANKUP_RECORD;
          }
          else {
            kind = COMU_EVENT_RANKUP;
          }
        }
        else {
          kind = COMU_EVENT_HANGOUT;
        }
      }
    }
  }

  FUN_003be2a0(0, 0, socialLink, kind, entry);
  return 1;
}

// FUN_003BEA20
u32 FUN_003bea20(s32 promptIndex, const ComuSasoiCandidate* entry)
{
    if (promptIndex >= 4) {
        K_Assert("comuFunction.c", 0x3f9);
    }
    if ((u8)entry->prompts[promptIndex].messageId >= 0x2a) {
        K_Assert("comuFunction.c", 0x3fb);
    }
    return (u8)entry->prompts[promptIndex].messageId;
}

// FUN_003BEAB0
u32 FUN_003beab0(u32 first, u32 second, s32* outIndex)
{
  ComuDayEvent* rows;
  s32 i;

  i = 0;
  rows = gComuTable.dayEvents;
  for (; i < 0x40; i++) {
    if (first != rows[i].month) {
      continue;
    }
    if (second != rows[i].day) {
      continue;
    }
    *outIndex = i;
    return 1;
  }
  return 0;
}


// FUN_003BEB10


ComuDayEvent* FUN_003beb10(int index)



{
  if ((index < 0) || !(index < 0x40)) {

    K_Assert("comuFunction.c",0x416);

  }

  return &gComuTable.dayEvents[index];

}

// FUN_003BEB70


void FUN_003beb70(int linkId)



{

  u32 valid;

  

  valid = datIsSocialLinkIdValid((short)linkId);

  if (valid == 0) {

    K_Assert("comuFunction.c",0x422);

  }

  datSetFlag(linkId + FLG_COMU_CALLED_BASE,1);

  return;

}

/* measured: FUN_003beca0 matches only with auto_inline on here (the call form leaves nd 8); retail carries this body (K_Assert line 0x42b) inline in FUN_003beca0, and FUN_003bebd0 keeps its own copy. */
#pragma push
#pragma auto_inline on
// FUN_003BEBD0
u8 FUN_003bebd0(int socialLink)
{
    u32 flag;

    flag = datIsSocialLinkIdValid(socialLink);
    if (flag == 0) {
        K_Assert("comuFunction.c", 0x42b);
    }
    flag = datGetFlag(socialLink + FLG_COMU_CALLED_BASE);
    if (flag == 1) {
        return 1;
    }
    return 0;
}
#pragma pop

// FUN_003BEC50


void FUN_003bec50(void)



{

  int linkId;

  

  for (linkId = 0; linkId < SOCIAL_LINK_COUNT; linkId = linkId + 1) {

    datSetFlag(linkId + FLG_COMU_CALLED_BASE,0);

  }

  return;

}

// FUN_003BECA0
s32 FUN_003beca0(u32* out)
{
    ComuScheduleRow* schedule;
    s32 scheduleCount;
    s32 month;
    s32 day;
    s32 i;
    s32 found;
    s32 id;
    s32 level;
    s32 minLevel;
    s32 maxLevel;
    s32 eventMonth;
    s32 eventDay;

    found = 0;
    scheduleCount = gComuTable.scheduleCount;
    schedule = gComuTable.schedule;
    eventMonth = 0;
    eventDay = 0;
    month = clndGetCurrentMonth();
    day = clndGetCurrentDay();
    if (FUN_003c2b40(&eventMonth, &eventDay) == 0) {
        return 0;
    }
    for (i = 0; i < scheduleCount; i++) {
        if (month != schedule[i].month || day != schedule[i].day) {
            continue;
        }
        id = schedule[i].socialLink;
        minLevel = schedule[i].minLevel;
        maxLevel = schedule[i].maxLevel;
        level = datGetSocialLinkLevel((s16)id);
        if (minLevel <= level && maxLevel >= level && (level != 9 || FUN_00172660(id) != 1)) {
            if (FUN_003bebd0(id) != 1 && func_003c2c50(id) != 0) {
                out[found] = id;
                found++;
            }
        }
    }
    return found;
}

/* measured: FUN_003bee80 differing words 65 -> 0 with opt_loop_invariants on (the sort loops keep the table bases in registers). */
#pragma push
#pragma opt_loop_invariants on
// FUN_003BEE80
s16* FUN_003bee80(s32 socialLink, s32* count)
{
    extern s16 DAT_0095b730[];
    s32 arcana;
    s32 i;
    s32 sortI;
    s32 sortJ;
    s32 n;
    s32 nextIndex;
    s32 nextLevel;
    s32 level;
    s32 personaLevel;
    u16 swapA;
    u16 swapB;
    u16 flags;

    arcana = datGetSocialLinkArcana(socialLink);
    n = 0;
    level = datLevelFromExp(datGetExp(PC_HERO)) & 0xff;
    nextIndex = -1;
    nextLevel = 9999;
    for (i = 1; i < 0x100; i++) {
        if (arcana != gPersonaTable[i].arcana) {
            continue;
        }
        flags = gPersonaTable[i].flags;
        if ((flags & 0x10) || (flags & 8) || ((flags & 0x40) && datGetSocialLinkLevel(socialLink) != 10)) {
            continue;
        }
        personaLevel = gPersonaTable[i].baseLevel;
        if (personaLevel <= level) {
            if (n >= 0xf) {
                K_Assert("comuFunction.c", 0x4b2);
            }
            DAT_0095b730[n] = i;
            n++;
        } else if (personaLevel < nextLevel) {
            nextLevel = personaLevel;
            nextIndex = i;
        }
    }
    if (nextIndex != -1) {
        if (n >= 0xf) {
            K_Assert("comuFunction.c", 0x4c4);
        }
        DAT_0095b730[n] = nextIndex;
        n++;
    }
    *count = n;
    for (sortI = 0; sortI < n - 1; sortI++) {
        for (sortJ = sortI + 1; sortJ < n; sortJ++) {
            swapA = DAT_0095b730[sortI];
            swapB = DAT_0095b730[sortJ];
            if (gPersonaTable[swapB].baseLevel < gPersonaTable[swapA].baseLevel) {
                DAT_0095b730[sortI] = swapB;
                DAT_0095b730[sortJ] = swapA;
            }
        }
    }
    if (n == 0) {
        K_Assert("comuFunction.c", 0x4dd);
    }
    return DAT_0095b730;
}
#pragma pop

// FUN_003BF130


u32 FUN_003bf130(void)



{

  u32 result;

  u32 status;

  

  status = adminiGetNowSeqId();

  if ((status == 0) && ((status = adminiGetNextSeqId()) == -1)) {

    result = 1;

  }

  else {

    result = 0;

  }

  return result;

}

// FUN_003BF180


void FUN_003bf180(u32 value0,u32 value1,u32 value2)



{
  struct {
    u8 data[12];
    u32 value0;
    u32 value1;
    u32 value2;
    u32 pad;
  } packet;

  memset(packet.data,0,0x1c);

  packet.value0 = value0;
  packet.value1 = value1;
  packet.value2 = value2;

  adminiChangeSeq(ADMINI_SEQ_FIELD2,packet.data,0x1c,0);
  return;
}

// FUN_003BF200


u32 FUN_003bf200(s32 majorNo, s32 minorNo, s32 targetMajor, s32 targetMinor)



{

  u32 match;

  u32 result;

  

  if (targetMajor == 0xff) {

    result = clndIsDateConditionMet(targetMinor,majorNo,minorNo);

    match = result == 1;

  }

  else if ((majorNo == targetMajor) && (minorNo == targetMinor)) {

    match = 1;

  }

  else {

    match = 0;

  }

  return match;

}

// FUN_003BF270


u32

FUN_003bf270(s32 month, s32 day, s32 startMonth, s32 startDay, s32 endMonth, s32 endDay)



{
  if (startMonth > endMonth || ((startMonth == endMonth) && (endDay < startDay))) {
    if (startMonth <= month) {
      if (startMonth == month) {
        if (startDay <= day) {
          return 1;
        }
      } else {
        return 1;
      }
    } else {
      if (!(endMonth < month)) {
        if (endMonth == month) {
          if (!(endDay < day)) {
            return 1;
          }
        } else {
          return 1;
        }
      }
    }
  } else if ((startMonth <= month) && (month <= endMonth)) {
    if (startMonth == month) {
      if (startDay <= day) {
        return 1;
      }
    } else {
      if (endMonth == month) {
        if (!(endDay < day)) {
          return 1;
        }
      } else {
        return 1;
      }
    }
  }
  return 0;
}

// FUN_003BF370
void* FUN_003bf370(KwlnTask* task)
{
  SceneBootState* state;
  SceneSoundRequest request;
  u32 result;
  u32 triggered;
  DatSocialLinkBlock* sceneRes;
  s32 complete;
  int phase;

  state = kwlnTaskGetWorkData(task);
  sceneRes = datGetActiveSocialLinkPtr();
  phase = state->phase;

  switch (phase) {
  case 0:
    DAT_007ce66c = 0;
    state->phase = 1;
    break;
  case 1:
    result = func_003c3e80(&sceneRes->event_1e4);
    if (result == 0) {
      state->phase = 2;
    }
    break;
  case 2:
    state->brief = 0;
    state->briefMax = 2;
    state->phase = 3;
    break;
  case 3:
    if (state->brief >= state->briefMax) {
      state->brief = 0;
      state->briefMax = 0;
      triggered = 1;
    }
    else {
      state->brief = state->brief + 1;
      triggered = 0;
    }
    if (triggered == 0) {
      break;
    }
    memset(&request, 0, 0x1c);
    request.id = 0x35d;
    request.arg = 1;
    request.flag = 0;
    adminiChangeSeq(ADMINI_SEQ_FIELD2, &request, 0x1c, 0);
    state->phase = 4;
    break;
  case 4:
    if (adminiGetNowSeqId() == 0 && adminiGetNextSeqId() == -1) {
      complete = 1;
    } else {
      complete = 0;
    }
    if (complete == 1) {
      return KWLNTASK_STOP;
    }
    break;
  }
  return KWLNTASK_CONTINUE;
}

// FUN_003BF510
void* FUN_003bf510(KwlnTask* task)
{
  SceneBootState* state;
  u32 result;
  DatSocialLinkBlock* sceneRes;
  s32 complete;

  state = kwlnTaskGetWorkData(task);
  sceneRes = datGetActiveSocialLinkPtr();

  switch (state->phase) {
  case 0:
    state->phase = 1;
    break;
  case 1:
    result = func_003c3e80(&sceneRes->event_248);
    if (result == 0) {
      state->phase = 2;
    }
    break;
  case 2:
    return KWLNTASK_STOP;
  case 3:
    if (adminiGetNowSeqId() == 0 && adminiGetNextSeqId() == -1) {
      complete = 1;
    } else {
      complete = 0;
    }
    if (complete == 1) {
      return KWLNTASK_STOP;
    }
    break;
  default:
    break;
  }

  return KWLNTASK_CONTINUE;
}

// FUN_003BF610
void* FUN_003bf610(KwlnTask* task)
{
    ComuTimerWork* work;
    u32 status;
    u32 done;
    u16 packet[14];

    work = (ComuTimerWork*)kwlnTaskGetWorkData(task);
    switch (work->state) {
    case 0:
        work->timer = 0;
        work->timerMax = 2;
        work->state = 1;
        break;
    case 1:
        memset(packet, 0, 0x1c);
        packet[0] = 7;
        packet[1] = 1;
        packet[2] = 0;
        packet[4] = 0;
        adminiChangeSeq(ADMINI_SEQ_FIELD, packet, 0x1c, 0);
        work->state = 2;
        break;
    case 2:
        status = adminiGetNowSeqId();
        if ((status == 0) && ((status = adminiGetNextSeqId()) == -1)) {
            done = 1;
        }
        else {
            done = 0;
        }
        if (done == 1) {
            return KWLNTASK_STOP;
        }
        break;
    }
    return KWLNTASK_CONTINUE;
}

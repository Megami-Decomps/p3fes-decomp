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
// Only comuTimerStepRunPendingEventThenField2 phase 0 stores zero here, nothing reads it.
// Provisional name: the role of the original variable is not shown
extern u32 gComuTimerUnusedWord;
extern u32 datIsSocialLinkIdValid(s16 socialLink);
extern s8 datGetSocialLinkLevel(s16 socialLink);
extern u32 datSocialLinkLevelIsNotZero(s16 socialLink);
extern void datSetSocialLinkLevel(s16 socialLink,s8 level);
extern s8 datGetSocialLinkProgress(s16 socialLink);
extern s32 clndGetCurrentMonth(void);
extern s32 clndGetCurrentDay(void);
extern u32 comuSasoiCanInvite(u32 comuId);
extern u32 datGetExp(s16 pcId);
extern u32 comuEventExecUpdate(ComuSasoiCandidate* event);
extern const char* sComuPackPath;
     // "event/comuPack.pak"
extern const char* sComuTablePath;
    // "event/comuTable.bin"
extern const char* sSiteibiEventPath;
 // "event/SiteibiEvent.bf"
extern HCdvd* sComuPackCdvd;

/* Scene boot/teleport state shared by the two state machines (a partial ComuTimerWork: state, timer, timerMax). */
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
void Comu_LoadTableBinFile(void)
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
    gComuTable.unused0630.data = gComuTable.data[0x69];
    gComuTable.unused0630.count = gComuTable.size[0x69] / 3;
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
    gComuTable.unused068c = gComuTable.data[0x7f];
    gComuTable.linkFlags = gComuTable.data[0x7e];
    gComuTable.promptsKind4 = (ComuSasoiPrompt*)gComuTable.data[0x78];
    gComuTable.promptsKind6 = (ComuSasoiPrompt*)gComuTable.data[0x79];
    gComuTable.spots = (ComuSasoiPrompt*)gComuTable.data[0x7a];
    gComuTable.records = (ComuTableEntry*)gComuTable.data[0x7b];
    gComuTable.recordCount = gComuTable.size[0x7b] / 26;
    gComuTable.schedule = (ComuScheduleRow*)gComuTable.data[0x80];
    gComuTable.scheduleCount = gComuTable.size[0x80] / 5;
    gComuTable.classEvents = (ComuClassEvent*)gComuTable.data[0x7d];
    gComuTable.classEventCount = gComuTable.size[0x7d] / 12;
    gComuTable.dayEvents = (ComuDayEvent*)gComuTable.data[0x7c];
    gComuTable.unused0670 = gComuTable.data[0x81];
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


ComuTable* Comu_GetTable(void)
{
  return &gComuTable;
}
// FUN_003BD880


SiteibiEventTable* Comu_GetSiteibiEvtTable(void)
{
  return &gComuTable.siteibi;
}
// FUN_003BD890


ComuTableRef* Comu_GetPhysicalConditionTable(void)
{
  return &gComuTable.physicalConditions;
}
// FUN_003BD8A0


ComuTableRef* Comu_GetFlagChangeTable(void)
{
  return &gComuTable.flagChanges;
}
#pragma push
/* opt_loop_invariants on: measured off nd 43, object 236/240; on nd 0, object 236/240 (MATCH); retain on. */
#pragma opt_loop_invariants on
/* Return the first row's cue matching both event ID and variant and either the requested subvariant or a table
 * wildcard 0xff. A wildcard can win over a later exact match. On a miss return 0 for IDs 0-499 or 990-999,
 * otherwise -1. */
// FUN_003BD8B0
u32 Comu_FindEventCue(u32 id, u32 variant, s32 subVariant)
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
/* Looks up the flag an event raises while it plays in ComuTable.linkRows (event id, variant): the first flag column
 * when flag 0xa88 (day-type flag set on weekdays and three holiday ranges) is set, else the second; 0 when no row
 * matches. */
// FUN_003BD9A0
u16 Comu_FindEventFlag(u32 eventId,u32 variantId)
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
    if (eventId != row->eventId) {
      continue;
    }
    if (variantId != row->variantId) {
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
/* Looks up the date message of the day-start 'Hiduke' event in ComuTable.commands: the row with the same month, day,
 * event number and mode gives the message index (hidumes.bmd); a row with a flag id applies only while that flag is
 * clear. -1 when no row matches. */
// FUN_003BDA60
u32 Comu_FindHidukeMessage(u32 month,u32 day,u32 eventMajor,u32 eventMinor)
{
  ComuCommandRow* rows;
  ComuCommandRow* row;
  s32 count;
  s32 i;

  count = gComuTable.commandCount;
  for (i = 0; i < count; i++) {
    rows = gComuTable.commands;
    row = &rows[i];
    if (month != row->month) {
      continue;
    }
    if (day != row->day) {
      continue;
    }
    if (eventMajor != row->eventMajor) {
      continue;
    }
    if (eventMinor != row->eventMinor) {
      continue;
    }
    if (row->flagId != 0) {
      if (datIsFlagSet(row->flagId) != 1) {
        return gComuTable.commands[i].messageIndex;
      }
    } else {
      return row->messageIndex;
    }
  }
  return 0xffffffff;
}
#pragma pop
// FUN_003BDB80


float Comu_GetArcanaBonusScale(void)



{

  return *gComuTable.arcanaBonus;

}
// FUN_003BDBA0


const u8* Comu_GetGiftThresholds(void)



{

  return gComuTable.giftThresholds;

}
// Provisional name: runev2 forced live call (FORCED reachability only: gdb call on fixture gf-24308-Save0-1-31): returns 90 (0x5a), the u16 at data[0x89] of the live table; its use as the cancelled-plan penalty (HanDenwa case 24 -> datSubtractSocialLinkDaysToReverse) was not run
// FUN_003BDBB0


u16 Comu_GetCancelledPlanPenaltyDays(void)



{

  const u16* points = (const u16*)gComuTable.data[0x89];

  return *points;

}

#pragma push
#pragma opt_propagation off
// FUN_003BDBD0
void Comu_ApplyRomanceJealousy(s32 socialLink)
{
    s32 i;
    u32 ready;

    if (datIsSocialLinkIdValid((s16)socialLink) != 0 && datIsRomanceSocialLink((s16)socialLink) != 0) {
        for (i = 0; i < 6; i++) {
            if (socialLink != i + 6) {
                if (datIsSocialLinkIdValid((s16)(i + 6)) == 0) {
                    K_Assert("comuFunction.c", 0x1b6);
                }
                if (datSocialLinkLevelIsNotZero((s16)(i + 6)) == 0) {
                    ready = 0;
                } else if (datIsRomanceSocialLink((s16)(i + 6)) == 0) {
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

// Provisional name: what the lists hold (dates?) and that comuTimerFindSchoolSceneEvent reads them for the school-morning scene
// FUN_003BDD40

const ComuOutingAgenda* Comu_GetOutingAgenda(void)
{
  return &gComuTable.outings;
}

// FUN_003BDD50

ComuSasoiState* Comu_GetSasoiState(void)
{
  return &gComuTable.sasoi;
}

// FUN_003BDD60


KwlnTask* Comu_StartSiteibiEventProcedure(u32 handle,u32 value)



{

  return scrCreateTaskFromHeader(handle, gComuTable.scriptHeader, value);

}

// FUN_003BDD90


const u32* Comu_GetRankExpThresholds(int index)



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

s16* Comu_GetDaysToReverseDefaults(void)
{
  return (s16*)gComuTable.data[0x82];
}

// FUN_003BDDE0


void Comu_AdvanceReverseCountdowns(void)



{
  /* This caller uses the s32 ABI; the settled callers above intentionally materialize long arguments. */
  extern s32 datIsSocialLinkReversedOrPending(s32 socialLink);
  extern s8 FUN_0016dba0(s16 socialLink);
  extern s16 datGetSocialLinkDaysToReverse(s32 socialLink);
  extern void datSetSocialLinkReversedFlag(s32 socialLink,s32 enabled);

  char kind;

  short rank;

  u32 flag;

  int linkId;

  

  for (linkId = 0; linkId < SOCIAL_LINK_COUNT; linkId = linkId + 1) {


    if (((((flag = datSocialLinkLevelIsNotZero((short)linkId)) != 0) &&

          ((flag = datIsSocialLinkReversedOrPending(linkId)) != 1)) &&

         ((flag = datIsSocialLinkBroken(linkId)) != 1)) &&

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

/* Max rank takes priority over broken status, then datIsSocialLinkReversedOrPending. If none applies, return
 * COMU_EVENT_HANGOUT unless a rank-up is pending. A rank-up gives COMU_EVENT_RANKUP_RECORD if the next rank has a
 * pending record, otherwise COMU_EVENT_RANKUP. */
// FUN_003BDED0
u32 Comu_GetLinkEventKind(s32 socialLink)
{
  u32 maxLevel;
  s32 reached;

  maxLevel = datGetSocialLinkLevel((s16)socialLink);
  if (maxLevel == SOCIAL_LINK_MAX_LEVEL) {
    return COMU_EVENT_MAX_RANK;
  }
  reached = datIsSocialLinkBroken(socialLink);
  if (reached == 1) {
    return COMU_EVENT_BROKEN;
  }
  reached = datIsSocialLinkReversedOrPending(socialLink);
  if (reached == 1) {
    return COMU_EVENT_REVERSED;
  }
  reached = datHasPendingSocialLinkRankUp(socialLink);
  if (reached == 1) {
    reached = Comu_RankRecordPending(socialLink, maxLevel + 1);
    if (reached == 1) {
      return COMU_EVENT_RANKUP_RECORD;
    }
    return COMU_EVENT_RANKUP;
  }
  return COMU_EVENT_HANGOUT;
}

// Provisional name: runev2 forced live calls (FORCED reachability only) for links 1..23: 100 for links 1, 6, 7, 8, 10, 11, 12, 13, 14, 17, 18, 19, 23 and 0 for 2-5, 9, 15, 16, 20-22 (only 0 and 100 occur); that 100 means 'has a mail reply' in the reversed-link mail sequence is unwitnessed (comuTimerUpdateRevMailSeqTask state 6 not run)
// FUN_003BDFC0


u8 Comu_GetLinkRevMailFlag(int linkId)



{

  u32 valid;

  

  valid = datIsSocialLinkIdValid((short)linkId);

  if (valid == 0) {

    K_Assert("comuFunction.c",0x291);

  }

  return gComuTable.linkFlags[linkId];

}

/* Adds the extra link scene of a hang-out: finds the availability row (ComuTable.requirements) of the given link and,
 * when it is a romance link with rank >= the row's minimum and neither reversed nor broken, copies its spot record
 * into the candidate and stores the link id; returns 1 when added. */
// Provisional name: never ran, and the retail table never fills the spot link (every ComuSasoiRankRow.spotLink is 0): a dead feature in retail data
// FUN_003BE020
u32 Comu_FillSpotLink(s32 unused, ComuSasoiCandidate* candidate, u32 socialLink)
{
    ComuRequirementRow* requirements;
    s32 count;
    s32 i;
    s32 id;
    s32 level;
    s32 minLevel;
    ComuSasoiPrompt* pos;

    requirements = gComuTable.requirements;
    count = gComuTable.requirementCount;
    for (i = 0; i < count; i++) {
        id = requirements[i].socialLink;
        if (socialLink != id) {
            continue;
        }
        minLevel = requirements[i].minLevel;
        if (datIsRomanceSocialLink((s16)id) == 0) {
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
        if (level > 0 && (datIsSocialLinkReversedOrPending(id) == 1 || datIsSocialLinkBroken(id) == 1)) {
            continue;
        }
        pos = &gComuTable.spots[id - 6];
        candidate->prompts[2] = *pos;
        candidate->socialLink = id;
        return 1;
    }
    return 0;
}

// Provisional name: never ran, unused in retail data (promptCount == 3 never occurs)
// FUN_003BE1A0

u32 Comu_HasSpotLink(ComuSasoiCandidate* record)
{
  return record->promptCount == 3;
}

/* Measured: opt_loop_invariants on lifts the field index scale out of the record scan (nd 111 -> 0). */
#pragma push
#pragma opt_loop_invariants on
// Provisional name: what the record flags mean ('unseen' flag of the rank about to be reached), ran at rank-up flows without a value check
// FUN_003BE1C0
u32 Comu_RankRecordPending(u32 id, s32 fieldIndex)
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
/* Builds the event record (ComuSasoiCandidate) of a social link for one ComuEventKind: HANGOUT takes two prompts from
 * the link's rank table row (level, progress) and the optional spot link, RANKUP the four prompts of the level (and
 * raises the level when advance is 1), RANKUP_RECORD / REVERSED / BROKEN / MAX_RANK / ROMANCE_STATUS one prompt from
 * their tables, INVITATION the prompts and five values of the invitation entry chosen by *choice or by the level.
 * Returns 0 for a closed link. copy1 selects events, not EXP; see docs/modder-joins.md#rank-prompt. */
// FUN_003BE2A0
u32 Comu_BuildEventCandidate(s32 advance, s32* choice, u32 comuId, u32 kind, ComuSasoiCandidate* candidate)
{
    ComuSasoiState* state;
    s32 rank;
    s32 level;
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
        rank = datGetSocialLinkProgress((s16)comuId);
        if (rank > 9) {
            rank = 9;
        }
        row = &table->copy0[comuId]->rows[(level - 1) * 10 + rank];
        count += 2;
        candidate->prompts[0] = row->prompts[0];
        candidate->prompts[1] = row->prompts[1];
        if (row->spotLink != 0) {
            if (Comu_FillSpotLink(comuId, candidate, row->spotLink) == 1) {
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
        if (datIsRomanceSocialLink((s16)comuId) == 0) {
            K_Assert("comuFunction.c", 0x388);
        }
        linkIndex = comuSasoiGetRomancePromptColumn(comuId);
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

/* Builds the next event record of a link: asserts the link id, picks the kind by the state ladder (rank 10, broken,
 * reversed, rank-up pending, else hang-out) and builds the record with Comu_BuildEventCandidate; returns 1. */
// FUN_003BE8E0
u32 Comu_BuildLinkEventCandidate(s32 socialLink, ComuSasoiCandidate* candidate)
{
  u32 kind;
  s32 maxLevel;
  s32 reached;

  if ((socialLink >= SOCIAL_LINK_COUNT) || (socialLink < 0)) {
    K_Assert("comuFunction.c",0x3e8);
  }

  maxLevel = datGetSocialLinkLevel((s16)socialLink);
  if (maxLevel == SOCIAL_LINK_MAX_LEVEL) {
    kind = COMU_EVENT_MAX_RANK;
  }
  else {
    reached = datIsSocialLinkBroken(socialLink);
    if (reached == 1) {
      kind = COMU_EVENT_BROKEN;
    }
    else {
      reached = datIsSocialLinkReversedOrPending(socialLink);
      if (reached == 1) {
        kind = COMU_EVENT_REVERSED;
      }
      else {
        reached = datHasPendingSocialLinkRankUp(socialLink);
        if (reached == 1) {
          reached = Comu_RankRecordPending(socialLink, maxLevel + 1);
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

  Comu_BuildEventCandidate(0, 0, socialLink, kind, candidate);
  return 1;
}

// FUN_003BEA20
u32 Comu_GetPromptPlaceId(s32 promptIndex, const ComuSasoiCandidate* entry)
{
    if (promptIndex >= 4) {
        K_Assert("comuFunction.c", 0x3f9);
    }
    if ((u8)entry->prompts[promptIndex].placeId >= 0x2a) {
        K_Assert("comuFunction.c", 0x3fb);
    }
    return (u8)entry->prompts[promptIndex].placeId;
}

// FUN_003BEAB0
u32 Comu_FindDayEventByDate(u32 first, u32 second, s32* outIndex)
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


ComuDayEvent* Comu_GetDayEvent(int index)



{
  if ((index < 0) || !(index < 0x40)) {

    K_Assert("comuFunction.c",0x416);

  }

  return &gComuTable.dayEvents[index];

}

// FUN_003BEB70


void Comu_MarkLinkCalled(int linkId)



{

  u32 valid;

  

  valid = datIsSocialLinkIdValid((short)linkId);

  if (valid == 0) {

    K_Assert("comuFunction.c",0x422);

  }

  datSetFlag(linkId + FLG_COMU_CALLED_BASE,1);

  return;

}

/* measured: Comu_CollectCallLinks matches only with auto_inline on here (the call form leaves nd 8); retail carries this body (K_Assert line 0x42b) inline in Comu_CollectCallLinks, and Comu_IsLinkCalled keeps its own copy. */
#pragma push
#pragma auto_inline on
// Provisional name: that flag bank 0x9d0 means 'already called' (named from its two callers and the forced-night runs) | runev1 run, still open: that bank 0x9d0 means 'already called'
// FUN_003BEBD0
u8 Comu_IsLinkCalled(int socialLink)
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


void Comu_ClearLinkCalledFlags(void)



{

  int linkId;

  

  for (linkId = 0; linkId < SOCIAL_LINK_COUNT; linkId = linkId + 1) {

    datSetFlag(linkId + FLG_COMU_CALLED_BASE,0);

  }

  return;

}

/* Lists the links that may phone the hero today: for every dated schedule row of today whose rank window contains the
 * link's rank (rank 9 only when no rank-up is pending), that was not flagged as already called and may invite,
 * appends the link id to links[]; returns the count (0 when no free holiday is left). */
// Provisional name: run (c2-dayse / c2-dayja): returns count 1 with links[0] = 6 on 9/12 t7 and the invitation of link 6 is committed the same evening (event_248 filled at flip 7842, appointment 9/13), link 8 on 1/15 -> invited 1/16 for 1/17; 0 on days without a scheduled row; that the invitation reaches the hero as a phone 'call' (the word of the name) is not shown on screen
// FUN_003BECA0
s32 Comu_CollectCallLinks(u32* links)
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
    if (comuSasoiPickNextFreeHoliday(&eventMonth, &eventDay) == 0) {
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
        if (minLevel <= level && maxLevel >= level && (level != 9 || datHasPendingSocialLinkRankUp(id) != 1)) {
            if (Comu_IsLinkCalled(id) != 1 && comuSasoiCanInvite(id) != 0) {
                links[found] = id;
                found++;
            }
        }
    }
    return found;
}

/* measured: Comu_ListArcanaPersonas differing words 65 -> 0 with opt_loop_invariants on (the sort loops keep the table bases in registers). */
#pragma push
#pragma opt_loop_invariants on
/* Lists the personas of a link's arcana the hero has reached: from the persona table (ids 1..255) those of the arcana
 * without the flags 0x10 / 0x08 (and 0x40 unless the link is rank 10) with base level up to the hero's level, plus
 * the nearest higher one, sorted by base level into a static array of 15; returns the array and the count. */
// FUN_003BEE80
s16* Comu_ListArcanaPersonas(s32 socialLink, s32* count)
{
    extern s16 sComuArcanaPersonaList[];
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
        if ((flags & PERSONA_TABLE_FLAG_PARTY) || (flags & 8) || ((flags & PERSONA_TABLE_FLAG_REQUIRES_MAX_LINK) && datGetSocialLinkLevel(socialLink) != SOCIAL_LINK_MAX_LEVEL)) {
            continue;
        }
        personaLevel = gPersonaTable[i].baseLevel;
        if (personaLevel <= level) {
            if (n >= 0xf) {
                K_Assert("comuFunction.c", 0x4b2);
            }
            sComuArcanaPersonaList[n] = i;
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
        sComuArcanaPersonaList[n] = nextIndex;
        n++;
    }
    *count = n;
    for (sortI = 0; sortI < n - 1; sortI++) {
        for (sortJ = sortI + 1; sortJ < n; sortJ++) {
            swapA = sComuArcanaPersonaList[sortI];
            swapB = sComuArcanaPersonaList[sortJ];
            if (gPersonaTable[swapB].baseLevel < gPersonaTable[swapA].baseLevel) {
                sComuArcanaPersonaList[sortI] = swapB;
                sComuArcanaPersonaList[sortJ] = swapA;
            }
        }
    }
    if (n == 0) {
        K_Assert("comuFunction.c", 0x4dd);
    }
    return sComuArcanaPersonaList;
}
#pragma pop

/* Return 1 only when the current sequence ID is 0 and the next ID is -1, otherwise 0. The event runner uses this
 * test to allow answers in state 2. */
// FUN_003BF130
u32 Comu_IsSequenceIdle(void)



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


void Comu_StartFieldEventSeq(u32 eventId,u32 variantId,u32 subVariantId)



{
  ComuTimerSeqReq packet;

  memset(&packet,0,0x1c);

  packet.eventId = eventId;
  packet.variantId = variantId;
  packet.subVariantId = subVariantId;

  adminiChangeSeq(ADMINI_SEQ_FIELD2,&packet,0x1c,0);
  return;
}

/* Return 1 for an exact month/day match, else 0. Target month 0xff instead treats the target day as a calendar
 * condition ID and matches only if clndIsDateConditionMet returns exactly 1. */
// FUN_003BF200
u32 Comu_DateMatchesOrCondition(s32 month, s32 day, s32 targetMonth, s32 targetDayOrCondition)



{

  u32 match;

  u32 result;

  

  if (targetMonth == 0xff) {

    result = clndIsDateConditionMet(targetDayOrCondition,month,day);

    match = result == 1;

  }

  else if ((month == targetMonth) && (day == targetDayOrCondition)) {

    match = 1;

  }

  else {

    match = 0;

  }

  return match;

}

/* True when (month, day) lies in the inclusive range start..end; a range whose start is after its end wraps over the
 * new year. */
// FUN_003BF270
u32 Comu_IsDateInRange(s32 month, s32 day, s32 startMonth, s32 startDay, s32 endMonth, s32 endDay)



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

/* Task step: runs the pending social event record (event_1e4) until it is done, waits two frames, then requests
 * ADMINI_SEQ_FIELD2 with event 0x35d (variant 1) and stops when the sequence is idle. */
// Provisional name: never ran, the 'then Field2' sequence (event 0x35d variant 1) is read from the body
// FUN_003BF370
void* comuTimerStepRunPendingEventThenField2(KwlnTask* task)
{
  SceneBootState* state;
  ComuTimerSeqReq request;
  u32 result;
  u32 triggered;
  DatSocialLinkBlock* sceneRes;
  s32 complete;
  int phase;

  state = kwlnTaskGetWorkData(task);
  sceneRes = datGetSocialLinkBlock();
  phase = state->phase;

  switch (phase) {
  case COMU_PENDING_PHASE_INIT:
    gComuTimerUnusedWord = 0;
    state->phase = 1;
    break;
  case COMU_PENDING_PHASE_RUN_EVENT:
    result = comuEventExecUpdate(&sceneRes->event_1e4);
    if (result == 0) {
      state->phase = 2;
    }
    break;
  case COMU_PENDING_PHASE_SET_DELAY:
    state->brief = 0;
    state->briefMax = 2;
    state->phase = 3;
    break;
  case COMU_PENDING_PHASE_WAIT_DELAY:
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
    request.eventId = 0x35d;
    request.variantId = 1;
    request.subVariantId = 0;
    adminiChangeSeq(ADMINI_SEQ_FIELD2, &request, 0x1c, 0);
    state->phase = 4;
    break;
  case COMU_PENDING_PHASE_WAIT_SEQUENCE:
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

/* Task step: runs the second pending event record (event_248) until it is done, then stops. */
// FUN_003BF510
void* comuTimerStepRunSecondEvent(KwlnTask* task)
{
  SceneBootState* state;
  u32 result;
  DatSocialLinkBlock* sceneRes;
  s32 complete;

  state = kwlnTaskGetWorkData(task);
  sceneRes = datGetSocialLinkBlock();

  switch (state->phase) {
  case 0:
    state->phase = 1;
    break;
  case 1:
    result = comuEventExecUpdate(&sceneRes->event_248);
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

/* Task step of the late-night slot: after a two frame setup requests ADMINI_SEQ_FIELD to field 7 / 1 (the hero's
 * room) and stops when the sequence is idle. */
// FUN_003BF610
void* comuTimerStepLateNightEnterYourRoom(KwlnTask* task)
{
    ComuTimerWork* work;
    u32 status;
    u32 done;
    u16 packet[14];

    work = (ComuTimerWork*)kwlnTaskGetWorkData(task);
    switch (work->state) {
    case COMU_TIMER_PHASE_START:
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
    case COMU_TIMER_PHASE_WAIT_SEQUENCE:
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

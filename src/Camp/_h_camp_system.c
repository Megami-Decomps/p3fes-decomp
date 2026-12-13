#include "include_asm.h"
#include "Main/Battle/Data/datUnit.h"
#include "pcId.h"
#include "datCalendar.h"
#include "GameIds/equipTypes.h"
#include "g_flags.h"
#include "frFontIds.h"
#include "h_sfd_async.h"
#include "Camp/DrawTransition.h"
#include "nmCmdListIds.h"
#include "nmMesWindow.h"
#include "Event/Fcl/fclRound2Ids.h"
#include "Kernel/Kwln/kwlnTask.h"
/*
 * _h_camp_system.c: part of the h_camp.c translation unit, included by it (docs/tu_split.md).
 * One compile unit with one pooled-literal set: retail's pool holds one `__FILE__` literal per part,
 * and this part starts at or before the first user of its own. Cut at the function at
 * 0x14f680, the first function of the part; moving the cut moves text between two files.
 */


/* Calendar month/day match: displayable ITEMTBL event or a separate datGetSocialLinkDate entry.
 * For field NPC eligibility see K_Data_FindActiveComuRecord, not this helper. */
// FUN_0014F680
u32 h_campHasCalendarEntry(s32 first, s32 second)
{
    DatSocialLinkAvailability* entry;
    const DatSocialLinkDate* socialEntry;
    DatSocialLinkAvailability* table;
    s32 index1;
    s32 index2;

    table = gDatSocialLinkAvailability;
    for (index1 = 0; index1 < 9999; index1++) {
        entry = table + index1;
        if (entry->first == 0) {
            break;
        }
        if ((first == entry->first) && (second == entry->second)) {
            if (entry->flag == 0) {
                return 1;
            }
            if (datGetFlag(entry->flag) != 0) {
                return 1;
            }
            table = gDatSocialLinkAvailability;
            entry = table + index1;
            if ((entry->first == 3) && (entry->type == 0x13)) {
                return 1;
            }
        }
    }
    for (index2 = 0; index2 < 0x100; index2++) {
        socialEntry = datGetSocialLinkDate(index2);
        if (socialEntry->month == 0) {
            break;
        }
        if ((socialEntry->month == first) && (socialEntry->day == second)) {
            return 1;
        }
    }
    return 0;
}

extern void K_Field_RequestShutdown(void);
extern u32 clndReqStop(void);
/* nmCmdList.h also retypes 003c7e20, which changes the equipment-panel callers. */
extern u32 nmMesWindowQueueCurrentChoice(s32 string);
u32 h_campSystemUpdateMenuRecords(GsTransition* transitions, MaestroBlobNode** resources, RwTexture* texture,
                 s32 selectedRow);
u32 h_campSystemUpdateOldDocumentRecords(GsTransition* items, MaestroBlobNode** resources, const s32* unlockedDocuments,
                 s32 count, s32 page, s32 selected);
u32 h_campSystemUpdateConfigRecords(GsTransition* items, MaestroBlobNode** resources, s32 count, const s32* enabled);
u32 h_campSystemUpdateFusionSpellRecords(GsTransition* items, MaestroBlobNode** resources, s32 scroll, s32 cursor);
u32 h_campSystemUpdateQuestRecords(GsTransition* items, MaestroBlobNode** resources, s32 count);

/* The System page's root rows (CampSystemMenuWork::selectedRow). The root's switch maps each row to the page it enters: 0 the Calendar,
 * 1 the Quest page (the Elizabeth requests: datGetRequestSlotValue, FUN_00156F80), 2 Fusion Spells (FLG_FUSION_SPELL_FIRST + n,
 * gSkillNameTable[0x110 + n]: FUN_00156240), 3 Old Documents (the 'Old Document 01..09' texts, flags 0x290 + i: FUN_00155070; the w5 README
 * calls the row Dictionary), 4 Config (the FLG_OPT_* rows), 5 Back to title (a confirm window, then FLG_SUPPRESS_DATE_HUD + fade). In The
 * Answer (datGetScenarioMode() != 0) the cursor starts on row 4 and the Up / Down handlers keep it on rows 4 and 5. */
enum CampSystemRow
{
    CAMP_SYSTEM_ROW_CALENDAR = 0,
    CAMP_SYSTEM_ROW_QUEST = 1,
    CAMP_SYSTEM_ROW_FUSION_SPELLS = 2,
    CAMP_SYSTEM_ROW_OLD_DOCUMENTS = 3,
    CAMP_SYSTEM_ROW_CONFIG = 4,
    CAMP_SYSTEM_ROW_BACK_TO_TITLE = 5,
};

/* Root, page entry/exit and input phases share the same transition records. The root rows and the page they enter: Calendar,
 * Quest, Fusion Spells, Old Documents, Config (CampSystemRow); each page has an ENTER / WAIT / page / LEAVE / WAIT_LEAVE run of
 * states (the w5 README's u-camp-system route reads the work state 3 list / 8 Config / 13 Old Documents / 18 Fusion Spells / 23 Quest /
 * 28 Calendar). */
enum CampSystemMenuState
{
    CAMP_SYSTEM_REQUEST = 0,
    CAMP_SYSTEM_WAIT_DISC = 1,
    CAMP_SYSTEM_WAIT_MAESTRO = 2,
    CAMP_SYSTEM_ROOT = 3,
    CAMP_SYSTEM_CLOSE_ROOT = 4,
    CAMP_SYSTEM_WAIT_CLOSE_ROOT = 5,
    CAMP_SYSTEM_ENTER_CONFIG = 6,
    CAMP_SYSTEM_WAIT_CONFIG = 7,
    CAMP_SYSTEM_CONFIG = 8,
    CAMP_SYSTEM_LEAVE_CONFIG = 9,
    CAMP_SYSTEM_WAIT_LEAVE_CONFIG = 10,
    CAMP_SYSTEM_ENTER_OLD_DOCUMENTS = 11,
    CAMP_SYSTEM_WAIT_OLD_DOCUMENTS = 12,
    CAMP_SYSTEM_OLD_DOCUMENTS = 13,
    CAMP_SYSTEM_LEAVE_OLD_DOCUMENTS = 14,
    CAMP_SYSTEM_WAIT_LEAVE_OLD_DOCUMENTS = 15,
    CAMP_SYSTEM_ENTER_FUSION_SPELLS = 16,
    CAMP_SYSTEM_WAIT_FUSION_SPELLS = 17,
    CAMP_SYSTEM_FUSION_SPELLS = 18,
    CAMP_SYSTEM_LEAVE_FUSION_SPELLS = 19,
    CAMP_SYSTEM_WAIT_LEAVE_FUSION_SPELLS = 20,
    CAMP_SYSTEM_ENTER_QUEST = 21,
    CAMP_SYSTEM_WAIT_QUEST = 22,
    CAMP_SYSTEM_QUEST = 23,
    CAMP_SYSTEM_LEAVE_QUEST = 24,
    CAMP_SYSTEM_WAIT_LEAVE_QUEST = 25,
    CAMP_SYSTEM_ENTER_CALENDAR = 26,
    CAMP_SYSTEM_WAIT_CALENDAR = 27,
    CAMP_SYSTEM_CALENDAR = 28,
    CAMP_SYSTEM_LEAVE_CALENDAR = 29,
    CAMP_SYSTEM_WAIT_LEAVE_CALENDAR = 30,
    CAMP_SYSTEM_WAIT_CONFIRM = 31,
    CAMP_SYSTEM_START_FADE = 32,
    CAMP_SYSTEM_FADE = 33,
};

/* D-pad repeat events can come from either the raw or the virtual pad. */
static inline s32 campDirectionRepeat(u16 buttons)
{
    return (gPads[HPAD_PORT_1].btn.justPressedRepeat & buttons) != 0 ||
           (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & buttons) != 0;
}

/* First-press checks use the matching edge for each input source. */
static inline s32 campDirectionFirstPress(u16 buttons)
{
    return (gPads[HPAD_PORT_1].btn.justPressed & buttons) != 0 ||
           (gPads[HPAD_PORT_1].virtualBtn.justPressed & buttons) != 0;
}

/* Measured: 0014f7d0 nd 27 -> 0 with loop hoisting for the calendar and options. */
#pragma push
#pragma opt_propagation on
#pragma opt_lifetimes on
#pragma opt_loop_invariants on
// FUN_0014F7D0
void* h_campSystemUpdateMenuDrawTask(KwlnTask* task)
{
    u32 complete;
    s32 index;
    s32 status;
    u32 daysSinceApr5;
    s32 cell;
    s32 row;
    s32 slot;
    f32 cursorX;
    CampPair shifted;
    CampPair target;
    CampPair startPosition;
    u32 fileSize;
    u32 ready;
    CampSystemMenuWork* work = task->workData;
    switch (work->state) {
    case CAMP_SYSTEM_REQUEST:
        status = h_campRequestRootMenuTransition(sCampMenuTask, CAMP_PAGE_SYSTEM);
        if (status == 0) {
            return NULL;
        }
        status = datGetScenarioMode();
        if (status != 0) {
            work->textureRequest = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, "camp/status/AGS_i_camp_hum_blue_03.tmx", NULL, 0, NULL, NULL, 0, NULL, NULL, NULL,
                                                 "_h_camp_system.c", 0x1b3);
        } else {
            work->textureRequest = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, "camp/status/i_camp_hum_blue.tmx", NULL, 0, NULL, NULL, 0, NULL, NULL, NULL,
                                                 "_h_camp_system.c", 0x1b5);
        }
        work->transitions = h_permixefcAllocTransitions(10);
        work->entries = h_permixefcAllocTransitions(100);
        work->disc[CAMP_SYSTEM_DISC_MIXRAID_HELP] = H_Cdvd_Request("camp/datMixraidHelp.bmd", 0);
        work->disc[CAMP_SYSTEM_DISC_QUEST_MESSAGES] = H_Cdvd_Request("facility/msg_quest.bmd", 0);
        work->disc[CAMP_SYSTEM_DISC_DRAW] = H_Cdvd_Request("camp/camp_sys.pak", 1);
        work->state = CAMP_SYSTEM_WAIT_DISC;
        break;
    case CAMP_SYSTEM_WAIT_DISC:
        if (work->texture == NULL) {
            work->texture = hsfdAsyncTakeResult(work->textureRequest, &ready, NULL);
            if (ready == 0) {
                work->texture = NULL;
                return NULL;
            }
        }
        if (H_Cdvd_IsFileLoaded(work->disc[CAMP_SYSTEM_DISC_MIXRAID_HELP]) != 0 &&
            H_Cdvd_IsFileLoaded(work->disc[CAMP_SYSTEM_DISC_QUEST_MESSAGES]) != 0 &&
            H_Cdvd_IsFileLoaded(work->disc[CAMP_SYSTEM_DISC_DRAW]) != 0) {
            nmMesWindowInstallHandle(NM_HANDLE_MIXRAID_HELP, work->disc[CAMP_SYSTEM_DISC_MIXRAID_HELP]->request.fileMemory);
            nmMesWindowInstallHandle(NM_HANDLE_QUEST_MESSAGES, work->disc[CAMP_SYSTEM_DISC_QUEST_MESSAGES]->request.fileMemory);
            work->drawResources[0] =
                campD8LoadSpritePackFromMemory(H_Cdvd_ArchiveGetFile(work->disc[CAMP_SYSTEM_DISC_DRAW], 0, &fileSize));
            work->drawResources[1] =
                campD8LoadSpritePackFromMemory(H_Cdvd_ArchiveGetFile(work->disc[CAMP_SYSTEM_DISC_DRAW], 1, &fileSize));
            work->state = CAMP_SYSTEM_WAIT_MAESTRO;
        }
        break;
    case CAMP_SYSTEM_WAIT_MAESTRO:
        if (campD8IsSpritePackLoaded(&work->drawResources[0]->state) != 0 &&
            campD8IsSpritePackLoaded(&work->drawResources[1]->state) != 0) {
            h_campStartItemFrameTransitions(work);
            target.x = 47.0f;
            target.y = -14.0f;
            h_permixefcStartTransition(&work->transitions[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, target, target, 0, 0, 100.0f, 5, 5);
            work->state = CAMP_SYSTEM_ROOT;
        }
        break;
    case CAMP_SYSTEM_ROOT:
        if (work->entriesReady != 0) {
            if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) != 0) {
                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
                switch (work->selectedRow) {
                case CAMP_SYSTEM_ROW_CALENDAR:
                    work->state = CAMP_SYSTEM_ENTER_CALENDAR;
                    break;
                case CAMP_SYSTEM_ROW_QUEST:
                    work->state = CAMP_SYSTEM_ENTER_QUEST;
                    break;
                case CAMP_SYSTEM_ROW_FUSION_SPELLS:
                    work->state = CAMP_SYSTEM_ENTER_FUSION_SPELLS;
                    break;
                case CAMP_SYSTEM_ROW_OLD_DOCUMENTS:
                    work->state = CAMP_SYSTEM_ENTER_OLD_DOCUMENTS;
                    break;
                case CAMP_SYSTEM_ROW_CONFIG:
                    work->state = CAMP_SYSTEM_ENTER_CONFIG;
                    break;
                case CAMP_SYSTEM_ROW_BACK_TO_TITLE:
                    nmMesWindowRequestCurrentMessage(CAMP_SYSTEM_MSG_RETURN_TO_TITLE);
                    nmMesWindowQueueCurrentChoice(0);
                    nmMesWindowSetCurrentDefaultChoice(1);
                    work->state = CAMP_SYSTEM_WAIT_CONFIRM;
                }
            } else {
                if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) != 0) {
                    H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
                    work->state = CAMP_SYSTEM_CLOSE_ROOT;
                } else {
                    if (campDirectionRepeat(HPAD_BTN_UP)) {
                        if (datGetScenarioMode() != 0) {
                            if (work->selectedRow != CAMP_SYSTEM_ROW_CONFIG) {
                                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                                work->selectedRow--;
                            } else if (campDirectionFirstPress(HPAD_BTN_UP)) {
                                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                                work->selectedRow = CAMP_SYSTEM_ROW_BACK_TO_TITLE;
                            }
                        } else {
                            if (work->selectedRow != CAMP_SYSTEM_ROW_CALENDAR) {
                                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                                work->selectedRow--;
                            } else if (campDirectionFirstPress(HPAD_BTN_UP)) {
                                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                                work->selectedRow = CAMP_SYSTEM_ROW_BACK_TO_TITLE;
                            }
                        }
                    } else if (campDirectionRepeat(HPAD_BTN_DOWN)) {
                        if (datGetScenarioMode() != 0) {
                            if (work->selectedRow != CAMP_SYSTEM_ROW_BACK_TO_TITLE) {
                                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                                work->selectedRow++;
                            } else if (campDirectionFirstPress(HPAD_BTN_DOWN)) {
                                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                                work->selectedRow = CAMP_SYSTEM_ROW_CONFIG;
                            }
                        } else {
                            if (work->selectedRow != CAMP_SYSTEM_ROW_BACK_TO_TITLE) {
                                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                                work->selectedRow++;
                            } else if (campDirectionFirstPress(HPAD_BTN_DOWN)) {
                                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                                work->selectedRow = CAMP_SYSTEM_ROW_CALENDAR;
                            }
                        }
                    }
                }
            }
            cell = 590;
            target.x = (f32)cell;
            target.y = 124.0f + (f32)(work->selectedRow * 0x21);
            startPosition = target;
            startPosition.y -= 300.0f;
            h_permixefcStartTransition(&work->transitions[2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, startPosition, target, 0, 0, 100.0f, 0, 0);
        }
        complete =
            h_campSystemUpdateMenuRecords(work->transitions, work->drawResources, work->texture, work->selectedRow);
        work->entriesReady = complete;
        break;
    case CAMP_SYSTEM_WAIT_CONFIRM:
        h_campSystemUpdateMenuRecords(work->transitions, work->drawResources, work->texture, work->selectedRow);
        status = nmMesWindowCurrentOpenState();
        if (status == 0) {
            s32 choice = nmMesWindowGetCurrentChoice();
            switch (choice) {
            case 0:
                work->state = CAMP_SYSTEM_START_FADE;
                break;
            default:
                work->state = CAMP_SYSTEM_ROOT;
                break;
            }
            nmMesWindowCloseCurrentAndReleaseRowText();
        }
        break;
    case CAMP_SYSTEM_START_FADE:
        h_campSystemUpdateMenuRecords(work->transitions, work->drawResources, work->texture, work->selectedRow);
        work->fadeStep = 0;
        datSetFlag(FLG_SUPPRESS_DATE_HUD, 1);
        work->state = CAMP_SYSTEM_FADE;
        break;
    case CAMP_SYSTEM_FADE:
        h_campSystemUpdateMenuRecords(work->transitions, work->drawResources, work->texture, work->selectedRow);
        {
            u32 fill = (work->fadeStep * 0xff) / 10;
            fill |= 0x0f1f2800;
            H_Maestro_DrawFilledRect(0.0f, fill, 0.0f, 0.0f, 640, 448);
        }
        if (++work->fadeStep >= 10) {
            work->fadeStep = 10;
            clndReqStop();
            K_Field_RequestShutdown();
        }
        break;
    case CAMP_SYSTEM_CLOSE_ROOT:
        target = work->transitions[0].endPos;
        h_permixefcStartTransition(&work->transitions[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0, 0, 100.0f, 0, 10);
        target.x = 590.0f;
        target.y = (f32)(work->selectedRow * 0x21) + 124.0f;
        h_permixefcStartTransition(&work->transitions[2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0, 0, 100.0f, 0, 10);
        target.x = 394.0f;
        target.y = 125.0f;
        startPosition = target;
        h_permixefcStartTransition(&work->transitions[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, startPosition, target, 0, 0, 100.0f, 0, 10);
        target.x = 402.0f;
        target.y = 126.0f;
        startPosition = target;
        h_permixefcStartTransition(&work->transitions[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, startPosition, target, 0, 0, 100.0f, 0, 10);
        target.x = 321.0f;
        target.y = 15.0f;
        startPosition = target;
        work->transitions[4].fadeAmount = 0;
        h_permixefcStartTransition(&work->transitions[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, startPosition, target, 0, 0, 100.0f, 0, 10);
        target.x = 355.0f;
        target.y = 124.0f;
        startPosition = target;
        work->transitions[5].fadeAmount = 0;
        h_permixefcStartTransition(&work->transitions[5], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, startPosition, target, 0, 0, 100.0f, 0, 10);
        target.x = 47.0f;
        target.y = 385.0f;
        startPosition = target;
        work->transitions[5].fadeAmount = 0;
        h_permixefcStartTransition(&work->transitions[6], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, startPosition, target, 0, 0, 100.0f, 0, 10);
        target.x = 392.0f;
        target.y = 385.0f;
        startPosition = target;
        work->transitions[5].fadeAmount = 0;
        h_permixefcStartTransition(&work->transitions[7], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, startPosition, target, 0, 0, 100.0f, 0, 10);
        h_campSystemUpdateMenuRecords(work->transitions, work->drawResources, work->texture, work->selectedRow);
        work->state = CAMP_SYSTEM_WAIT_CLOSE_ROOT;
        break;
    case CAMP_SYSTEM_WAIT_CLOSE_ROOT:
        status = h_campSystemUpdateMenuRecords(work->transitions, work->drawResources, work->texture, work->selectedRow);
        if (status != 0) {
            return KWLNTASK_STOP;
        }
        work->transitions[0].startPos = work->transitions[0].endPos;
        break;
    case CAMP_SYSTEM_ENTER_CONFIG:
        work->configRow = 0;
        h_campSystemUpdateMenuRecords(work->transitions, work->drawResources, work->texture, work->selectedRow);
        h_campStartItemFrameFadeOut(work);
        target.x = 21.0f;
        target.y = 215.0f;
        startPosition = target;
        startPosition.y -= 600.0f;
        h_permixefcStartTransition(&work->entries[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, startPosition, target, 0, 0, 100.0f, 0, 10);
        target.x = 51.0f;
        target.y = 262.0f;
        startPosition = target;
        startPosition.y -= 600.0f;
        h_permixefcStartTransition(&work->entries[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, startPosition, target, 0, 0, 100.0f, 0, 10);
        target.x = 87.0f;
        target.y = 92.0f;
        startPosition = target;
        h_permixefcStartTransition(&work->entries[2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, startPosition, target, 0, 0, 100.0f, 0, 10);
        target.x = 87.0f;
        target.y = 92.0f;
        startPosition = target;
        startPosition.y -= 600.0f;
        h_permixefcStartTransition(&work->entries[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, startPosition, target, 0, 0, 100.0f, 0, 10);
        target.x = 388.0f;
        target.y = 92.0f;
        h_permixefcStartTransition(&work->entries[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, target, target, 0, 0, 100.0f, 0, 10);
        target.x = 388.0f;
        target.y = 92.0f;
        startPosition = target;
        startPosition.y -= 600.0f;
        h_permixefcStartTransition(&work->entries[5], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, startPosition, target, 0, 0, 100.0f, 0, 10);
        target.x = 95.0f;
        target.y = 93.0f;
        startPosition = target;
        startPosition.x += 200.0f;
        h_permixefcStartTransition(&work->entries[6], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, startPosition, target, 0, 0, 100.0f, 0, 10);
        for (index = 0; index < FLG_OPT_COUNT; index = index + 1) {
            complete = datGetFlag(index + FLG_OPT_FIRST);
            work->optionValues[index] = complete;
        }
        target.x = 392.0f;
        target.y = 385.0f;
        h_permixefcStartTransition(&work->entries[99], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, target, target, 0, 0, 100.0f, 0, 10);
        work->entriesReady = 0;
        work->state = CAMP_SYSTEM_WAIT_CONFIG;
        break;
    case CAMP_SYSTEM_WAIT_CONFIG:
        status = h_campSystemUpdateMenuRecords(work->transitions, work->drawResources, work->texture, work->selectedRow);
        if (status != 0) {
            work->state = CAMP_SYSTEM_CONFIG;
        }
        h_campSystemUpdateConfigRecords(work->entries, work->drawResources, work->configRow, work->optionValues);
        break;
    case CAMP_SYSTEM_CONFIG:
        if (work->entriesReady != 0) {
            if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) != 0) {
                if (work->configRow == CAMP_CONFIG_ROW_CONFIRM) {
                    H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
                    for (index = 0; index < FLG_OPT_COUNT; index = index + 1) {
                        if (index == 2) { /* the option that only works with voice on (panel 1): off when voice is off */
                            if (work->optionValues[1] == 0) {
                                datSetFlag(index + FLG_OPT_FIRST, 0);
                            } else {
                                datSetFlag(index + FLG_OPT_FIRST, work->optionValues[index]);
                            }
                        } else {
                            datSetFlag(index + FLG_OPT_FIRST, work->optionValues[index]);
                        }
                    }
                    status = datGetFlag(FLG_OPT_VIBRATION);
                    if (status == 0) {
                        H_Pad_StopRumble();
                    }
                    work->state = CAMP_SYSTEM_LEAVE_CONFIG;
                }
            } else {
                if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) != 0) {
                    H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
                    work->state = CAMP_SYSTEM_LEAVE_CONFIG;
                } else {
                    if (campDirectionRepeat(HPAD_BTN_UP)) {
                        if (work->configRow != 0) {
                            H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                            work->configRow = work->configRow - 1;
                        } else {
                            if (campDirectionFirstPress(HPAD_BTN_UP)) {
                                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                                work->configRow = CAMP_CONFIG_ROW_CONFIRM;
                            }
                        }
                    } else if (campDirectionRepeat(HPAD_BTN_DOWN)) {
                        if (work->configRow != CAMP_CONFIG_ROW_CONFIRM) {
                            H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                            work->configRow++;
                        } else if (campDirectionFirstPress(HPAD_BTN_DOWN)) {
                            H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                            work->configRow = 0;
                        }
                    } else if (campDirectionFirstPress(HPAD_BTN_RIGHT)) {
                        if (work->configRow != CAMP_CONFIG_ROW_CONFIRM && work->optionValues[work->configRow] != 0) {
                            H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_PAGE);
                            work->optionValues[work->configRow] = 0;
                        }
                    } else if (campDirectionFirstPress(HPAD_BTN_LEFT)) {
                        if (work->configRow != CAMP_CONFIG_ROW_CONFIRM) {
                            if (work->optionValues[work->configRow] == 0) {
                                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_PAGE);
                            }
                            if (work->configRow == 0 && work->optionValues[0] == 0) {
                                H_Pad_StartRumblePattern(10, 0x96, 10, 0);
                            }
                            work->optionValues[work->configRow] = 1;
                        }
                    }
                }
            }
        }
        complete =
        h_campSystemUpdateConfigRecords(work->entries, work->drawResources, work->configRow, work->optionValues);
        work->entriesReady = complete;
        break;
    case CAMP_SYSTEM_LEAVE_CONFIG:
        h_campSystemUpdateConfigRecords(work->entries, work->drawResources, work->configRow, work->optionValues);
        h_campStartItemFrameTransitions(work);
        target.x = 21.0f;
        target.y = 215.0f;
        startPosition = target;
        target.y += 600.0f;
        h_permixefcStartTransition(&work->entries[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, startPosition, target, 0, 0, 100.0f, 0, 10);
        target.x = 51.0f;
        target.y = 262.0f;
        startPosition = target;
        target.y += 600.0f;
        h_permixefcStartTransition(&work->entries[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, startPosition, target, 0, 0, 100.0f, 0, 10);
        target.x = 87.0f;
        target.y = 92.0f;
        h_permixefcStartTransition(&work->entries[2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0,
                      0, 100.0f, 0, 10);
        target.x = 87.0f;
        target.y = 92.0f;
        startPosition = target;
        target.y += 600.0f;
        h_permixefcStartTransition(&work->entries[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, startPosition, target, 0, 0, 100.0f, 0, 10);
        target.x = 388.0f;
        target.y = 92.0f;
        h_permixefcStartTransition(&work->entries[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target,
                      0, 0, 100.0f, 0, 10);
        target.x = 388.0f;
        target.y = 92.0f;
        startPosition = target;
        target.y += 600.0f;
        h_permixefcStartTransition(&work->entries[5], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, startPosition, target, 0, 0, 100.0f, 0, 10);
        target.x = 95.0f;
        target.y = 93.0f;
        h_permixefcStartTransition(&work->entries[6], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0,
                      0, 100.0f, 0, 10);
        work->state = CAMP_SYSTEM_WAIT_LEAVE_CONFIG;
        target.x = 392.0f;
        target.y = 385.0f;
        h_permixefcStartTransition(&work->entries[99], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0, 0, 100.0f, 0, 10);
        break;
    case CAMP_SYSTEM_WAIT_LEAVE_CONFIG:
        status = h_campSystemUpdateConfigRecords(work->entries, work->drawResources, work->configRow, work->optionValues);
        if (status != 0) {
            work->state = CAMP_SYSTEM_ROOT;
        }
        h_campSystemUpdateMenuRecords(work->transitions, work->drawResources, work->texture, work->selectedRow);
        break;
    case CAMP_SYSTEM_ENTER_OLD_DOCUMENTS:
        h_campSystemUpdateMenuRecords(work->transitions, work->drawResources, work->texture, work->selectedRow);
        h_campStartItemFrameFadeOut(work);
        work->unlockedCursor = 0;
        work->unlockedScroll = 0;
        row = 0;
        for (index = 0; index < 0x40; index = index + 1) {
            status = datGetFlag(index + 0x290);
            if (status != 0) {
                work->unlockedDocuments[row] = index;
                row = row + 1;
            }
        }
        work->unlockedCount = row;
        work->unlockedCursor = 0;
        target.x = 21.0f;
        target.y = 66.0f;
        startPosition = target;
        startPosition.x += 100.0f;
        h_permixefcStartTransition(&work->entries[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, startPosition, target, 0, 0, 100.0f, 0, 10);
        target.x = 36.0f;
        target.y = 96.0f;
        h_permixefcStartTransition(&work->entries[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, target, target, 0,
                      0, 100.0f, 0, 10);
        target.x = 33.0f;
        target.y = 134.0f;
        h_permixefcStartTransition(&work->entries[2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, target, target,
                      0, 0, 100.0f, 0, 10);
        target.x = 305.0f;
        target.y = 341.0f;
        startPosition = target;
        startPosition.y -= 600.0f;
        h_permixefcStartTransition(&work->entries[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, startPosition, target, 0, 0, 100.0f, 0, 10);
        cursorX = (f32)(work->unlockedCursor * 0x23) + 599.0f;
        target.x = cursorX;
        target.y = 87.0f;
        startPosition = target;
        startPosition.y -= 600.0f;
        h_permixefcStartTransition(&work->entries[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, startPosition, target, 0, 0, 100.0f, 0, 10);
        target.x = 355.0f;
        target.y = 95.0f;
        startPosition = target;
        startPosition.x += 600.0f;
        h_permixefcStartTransition(&work->entries[5], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, startPosition, target, 0, 0, 100.0f, 0, 10);
        target.x = 612.0f;
        target.y = 262.0f;
        h_permixefcStartTransition(&work->entries[6], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, target, target,
                      0, 0, 100.0f, 0, 10);
        target.x = 31.0f;
        target.y = 385.0f;
        h_permixefcStartTransition(&work->entries[99], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, target, target,
                      0, 0, 100.0f, 0, 10);
        work->state = CAMP_SYSTEM_WAIT_OLD_DOCUMENTS;
        break;
    case CAMP_SYSTEM_WAIT_OLD_DOCUMENTS:
        status = h_campSystemUpdateMenuRecords(work->transitions, work->drawResources, work->texture, work->selectedRow);
        if (status != 0) {
            work->state = CAMP_SYSTEM_OLD_DOCUMENTS;
        }
        h_campSystemUpdateOldDocumentRecords(work->entries, work->drawResources, work->unlockedDocuments, work->unlockedCount,
                     work->unlockedScroll, work->unlockedCursor);
        work->entriesReady = 0;
        break;
    case CAMP_SYSTEM_OLD_DOCUMENTS:
        if (work->entriesReady != 0) {
            if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) != 0) {
                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
                work->state = CAMP_SYSTEM_LEAVE_OLD_DOCUMENTS;
            } else {
                if (campDirectionRepeat(HPAD_BTN_UP)) {
                    index = work->unlockedCursor;
                    if ((index == 0) && (work->unlockedScroll == 0)) {
                        if ((campDirectionFirstPress(HPAD_BTN_UP)) &&
                            (work->unlockedCount != 0)) {
                            if (work->unlockedCount < 8) {
                                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                                work->unlockedCursor = work->unlockedCount - 1;
                                work->unlockedScroll = 0;
                            } else {
                                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                                work->unlockedCursor = 7;
                                work->unlockedScroll = work->unlockedCount - 8;
                            }
                        }
                    } else if ((index == 1) && (work->unlockedScroll != 0)) {
                        H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                        work->unlockedScroll = work->unlockedScroll - 1;
                    } else if (index != 0) {
                        H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                        work->unlockedCursor = work->unlockedCursor - 1;
                    }
                } else if (campDirectionRepeat(HPAD_BTN_DOWN)) {
                    s32 cursor = work->unlockedCursor;
                    s32 firstVisible = work->unlockedScroll;
                    row = work->unlockedCount;
                    if (firstVisible + cursor + 1 == row) {
                        if (campDirectionFirstPress(HPAD_BTN_DOWN)) {
                            H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                            work->unlockedCursor = 0;
                            work->unlockedScroll = 0;
                        }
                    } else if ((cursor == 6) && (row - 1 > firstVisible + 7)) {
                        H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                        work->unlockedScroll = work->unlockedScroll + 1;
                    } else if ((cursor != 7) && (cursor < row - 1)) {
                        H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                        work->unlockedCursor = work->unlockedCursor + 1;
                    }
                }
            }
        }
        complete = h_campSystemUpdateOldDocumentRecords(work->entries, work->drawResources, work->unlockedDocuments,
                                work->unlockedCount, work->unlockedScroll, work->unlockedCursor);
        work->entriesReady = complete;
        break;
    case CAMP_SYSTEM_LEAVE_OLD_DOCUMENTS:
        h_campSystemUpdateOldDocumentRecords(work->entries, work->drawResources, work->unlockedDocuments, work->unlockedCount,
                     work->unlockedScroll, work->unlockedCursor);
        h_campStartItemFrameTransitions(work);
        target.x = 21.0f;
        target.y = 66.0f;
        h_permixefcStartTransition(&work->entries[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0,
                      0, 100.0f, 0, 10);
        target.x = 36.0f;
        target.y = 96.0f;
        h_permixefcStartTransition(&work->entries[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0,
                      0, 100.0f, 0, 10);
        target.x = 33.0f;
        target.y = 134.0f;
        h_permixefcStartTransition(&work->entries[2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target,
                      0, 0, 100.0f, 0, 10);
        target.x = 305.0f;
        target.y = 341.0f;
        startPosition = target;
        target.y += 600.0f;
        h_permixefcStartTransition(&work->entries[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, startPosition, target, 0, 0, 100.0f, 0, 10);
        target.x = (f32)(work->unlockedCursor * 0x23) + 599.0f;
        target.y = 87.0f;
        h_permixefcStartTransition(&work->entries[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0, 0, 100.0f, 0, 10);
        target.x = 355.0f;
        target.y = 95.0f;
        h_permixefcStartTransition(&work->entries[5], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target,
                      0, 0, 100.0f, 0, 10);
        target.x = 612.0f;
        target.y = 262.0f;
        h_permixefcStartTransition(&work->entries[6], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target,
                      0, 0, 100.0f, 0, 10);
        target.x = 31.0f;
        target.y = 385.0f;
        h_permixefcStartTransition(&work->entries[99], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target,
                      0, 0, 100.0f, 0, 10);
        work->state = CAMP_SYSTEM_WAIT_LEAVE_OLD_DOCUMENTS;
        break;
    case CAMP_SYSTEM_WAIT_LEAVE_OLD_DOCUMENTS:
        status = h_campSystemUpdateOldDocumentRecords(work->entries, work->drawResources, work->unlockedDocuments,
                              work->unlockedCount, work->unlockedScroll, work->unlockedCursor);
        if (status != 0) {
            work->entriesReady = 0;
            work->state = CAMP_SYSTEM_ROOT;
        }
        h_campSystemUpdateMenuRecords(work->transitions, work->drawResources, work->texture, work->selectedRow);
        break;
    case CAMP_SYSTEM_ENTER_FUSION_SPELLS:
        h_campSystemUpdateMenuRecords(work->transitions, work->drawResources, work->texture, work->selectedRow);
        h_campStartItemFrameFadeOut(work);
        target.x = 21.0f;
        target.y = 66.0f;
        startPosition = target;
        startPosition.x += 200.0f;
        h_permixefcStartTransition(&work->entries[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, startPosition, target, 0, 0, 100.0f, 0, 10);
        target.x = 33.0f;
        target.y = 90.0f;
        h_permixefcStartTransition(&work->entries[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, target, target, 0,
                      0, 100.0f, 0, 10);
        target.x = 33.0f;
        target.y = 187.0f;
        h_permixefcStartTransition(&work->entries[2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, target, target,
                      0, 0, 100.0f, 0, 10);
        target.x = 308.0f;
        target.y = 368.0f;
        startPosition = target;
        startPosition.y -= 600.0f;
        h_permixefcStartTransition(&work->entries[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, startPosition, target, 0, 0, 100.0f, 0, 10);
        target.x = 341.0f;
        target.y = 87.0f;
        h_permixefcStartTransition(&work->entries[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, target, target,
                      0, 0, 100.0f, 0, 10);
        target.x = 599.0f;
        target.y = 87.0f;
        startPosition = target;
        startPosition.y -= 600.0f;
        h_permixefcStartTransition(&work->entries[5], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, startPosition, target, 0, 0, 100.0f, 0, 10);
        target.x = 352.0f;
        target.y = 86.0f;
        startPosition = target;
        startPosition.x += 200.0f;
        h_permixefcStartTransition(&work->entries[6], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, startPosition, target, 0, 0, 100.0f, 0, 10);
        target.x = 31.0f;
        target.y = 385.0f;
        h_permixefcStartTransition(&work->entries[99], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, target, target,
                      0, 0, 100.0f, 0, 10);
        work->state = CAMP_SYSTEM_WAIT_FUSION_SPELLS;
        break;
    case CAMP_SYSTEM_WAIT_FUSION_SPELLS:
        status = h_campSystemUpdateMenuRecords(work->transitions, work->drawResources, work->texture, work->selectedRow);
        if (status != 0) {
            work->state = CAMP_SYSTEM_FUSION_SPELLS;
        }
        h_campSystemUpdateFusionSpellRecords(work->entries, work->drawResources, work->fusionSpellScroll,
                     work->fusionSpellCursor);
        work->entriesReady = 0;
        break;
    case CAMP_SYSTEM_FUSION_SPELLS:
        if (work->entriesReady != 0) {
            if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) != 0) {
                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
                work->state = CAMP_SYSTEM_LEAVE_FUSION_SPELLS;
            } else {
                if (campDirectionRepeat(HPAD_BTN_UP)) {
                    if (work->fusionSpellScroll != 0 && work->fusionSpellCursor == 1) {
                        H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                        work->fusionSpellScroll = work->fusionSpellScroll - 1;
                    } else {
                        if (work->fusionSpellCursor != 0) {
                            H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                            work->fusionSpellCursor = work->fusionSpellCursor - 1;
                        } else {
                            if (campDirectionFirstPress(HPAD_BTN_UP)) {
                                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                                work->fusionSpellCursor = 7;
                                work->fusionSpellScroll = 10;
                            }
                        }
                    }
                } else if (campDirectionRepeat(HPAD_BTN_DOWN)) {
                    if (work->fusionSpellScroll != 10 && work->fusionSpellCursor == 6) {
                        H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                        work->fusionSpellScroll = work->fusionSpellScroll + 1;
                    } else {
                        if (work->fusionSpellCursor != 7) {
                            H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                            work->fusionSpellCursor = work->fusionSpellCursor + 1;
                        } else {
                            if (campDirectionFirstPress(HPAD_BTN_DOWN)) {
                                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                                work->fusionSpellScroll = 0;
                                work->fusionSpellCursor = 0;
                            }
                        }
                    }
                }
            }
        }
        complete = h_campSystemUpdateFusionSpellRecords(work->entries, work->drawResources, work->fusionSpellScroll,
                                work->fusionSpellCursor);
        work->entriesReady = complete;
        break;
    case CAMP_SYSTEM_LEAVE_FUSION_SPELLS:
        h_campSystemUpdateMenuRecords(work->transitions, work->drawResources, work->texture, work->selectedRow);
        h_campSystemUpdateFusionSpellRecords(work->entries, work->drawResources, work->fusionSpellScroll,
                     work->fusionSpellCursor);
        h_campStartItemFrameTransitions(work);
        target.x = 21.0f;
        target.y = 66.0f;
        h_permixefcStartTransition(&work->entries[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0,
                      0, 100.0f, 0, 10);
        target.x = 33.0f;
        target.y = 90.0f;
        h_permixefcStartTransition(&work->entries[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0,
                      0, 100.0f, 0, 10);
        target.x = 33.0f;
        target.y = 187.0f;
        h_permixefcStartTransition(&work->entries[2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target,
                      0, 0, 100.0f, 0, 10);
        target.x = 308.0f;
        target.y = 368.0f;
        startPosition = target;
        target.y += 600.0f;
        h_permixefcStartTransition(&work->entries[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, startPosition, target, 0, 0, 100.0f, 0, 10);
        target.x = 341.0f;
        target.y = 87.0f;
        h_permixefcStartTransition(&work->entries[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target,
                      0, 0, 100.0f, 0, 10);
        target.x = 599.0f;
        target.y = 87.0f;
        h_permixefcStartTransition(&work->entries[5], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target,
                      0, 0, 100.0f, 0, 10);
        target.x = 352.0f;
        target.y = 86.0f;
        h_permixefcStartTransition(&work->entries[6], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target,
                      0, 0, 100.0f, 0, 10);
        target.x = 31.0f;
        target.y = 385.0f;
        h_permixefcStartTransition(&work->entries[99], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target,
                      0, 0, 100.0f, 0, 10);
        work->state = CAMP_SYSTEM_WAIT_LEAVE_FUSION_SPELLS;
        break;
    case CAMP_SYSTEM_WAIT_LEAVE_FUSION_SPELLS:
        h_campSystemUpdateMenuRecords(work->transitions, work->drawResources, work->texture, work->selectedRow);
        status = h_campSystemUpdateFusionSpellRecords(work->entries, work->drawResources, work->fusionSpellScroll,
                              work->fusionSpellCursor);
        if (status != 0) {
            work->entriesReady = 0;
            work->state = CAMP_SYSTEM_ROOT;
        }
        break;
    case CAMP_SYSTEM_ENTER_QUEST:
        h_campSystemUpdateMenuRecords(work->transitions, work->drawResources, work->texture, work->selectedRow);
        work->selectedQuest = 0;
        h_campStartItemFrameFadeOut(work);
        target.x = 22.0f;
        target.y = 198.0f;
        startPosition = target;
        startPosition.y -= 300.0f;
        h_permixefcStartTransition(&work->entries[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, startPosition, target, 0, 0, 100.0f, 0, 10);
        target.x = 25.0f;
        cell = 0x171;
        target.y = (f32)cell;
        startPosition = target;
        startPosition.y -= 300.0f;
        h_permixefcStartTransition(&work->entries[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, startPosition, target, 0, 0, 100.0f, 0, 10);
        target.x = 0.0f;
        target.y = 49.0f;
        h_permixefcStartTransition(&work->entries[2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, target, target, 0, 0, 100.0f, 0, 3);
        target.x = 61.0f;
        target.y = 41.0f;
        startPosition = target;
        startPosition.x += 300.0f;
        h_permixefcStartTransition(&work->entries[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, startPosition, target, 0, 0, 100.0f, 0, 10);
        target.x = 272.0f;
        target.y = 41.0f;
        startPosition = target;
        startPosition.x += 300.0f;
        h_permixefcStartTransition(&work->entries[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, startPosition, target, 0, 0, 100.0f, 2, 12);
        cell = 0x229;
        target.x = (f32)cell;
        target.y = 41.0f;
        startPosition = target;
        startPosition.x += 300.0f;
        h_permixefcStartTransition(&work->entries[5], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, startPosition, target, 0, 0, 100.0f, 4, 14);
        target.x = 50.0f;
        target.y = 93.0f;
        h_permixefcStartTransition(&work->entries[6], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, target, target, 0, 0, 100.0f, 0, 10);
        target.x = 51.0f;
        target.y = 93.0f;
        startPosition = target;
        startPosition.y -= 300.0f;
        h_permixefcStartTransition(&work->entries[7], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, startPosition, target, 0, 0, 100.0f, 0, 10);
        target.x = 60.0f;
        target.y = 108.0f;
        startPosition = target;
        startPosition.x += 200.0f;
        h_permixefcStartTransition(&work->entries[8], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, startPosition, target, 0, 0, 100.0f, 5, 10);
        target.x = 50.0f;
        target.y = 249.0f;
        h_permixefcStartTransition(&work->entries[9], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, target, target, 0, 0, 100.0f, 0, 10);
        target.x = 65.0f;
        target.y = 256.0f;
        h_permixefcStartTransition(&work->entries[10], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, target, target, 0, 0, 100.0f, 0, 10);
        target.x = 619.0f;
        cell = 329;
        target.y = (f32)cell;
        startPosition = target;
        startPosition.y -= 300.0f;
        h_permixefcStartTransition(&work->entries[11], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, startPosition, target, 0, 0, 100.0f, 0, 10);
        target.x = 59.0f;
        target.y = 340.0f;
        h_permixefcStartTransition(&work->entries[12], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, target, target, 0, 0, 100.0f, 10, 15);
        target.x = 119.0f;
        target.y = 333.0f;
        h_permixefcStartTransition(&work->entries[13], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, target, target, 0, 0, 100.0f, 13, 17);
        target.x = 31.0f;
        cell = 0x181;
        target.y = (f32)cell;
        h_permixefcStartTransition(&work->entries[99], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, target, target, 0, 0, 100.0f, 0, 10);
        work->state = CAMP_SYSTEM_WAIT_QUEST;
        break;
    case CAMP_SYSTEM_WAIT_QUEST:
        h_campSystemUpdateQuestRecords(work->entries, work->drawResources, work->selectedQuest);
        status = h_campSystemUpdateMenuRecords(work->transitions, work->drawResources, work->texture, work->selectedRow);
        if (status != 0) {
            work->entriesReady = 0;
            work->state = CAMP_SYSTEM_QUEST;
        }
        break;
    case CAMP_SYSTEM_QUEST:
        if (work->entriesReady != 0) {
            if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) != 0) {
                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
                work->state = CAMP_SYSTEM_LEAVE_QUEST;
            } else {
                if (campDirectionRepeat(HPAD_BTN_UP)) {
                    if (work->selectedQuest == 0) {
                        if (campDirectionFirstPress(HPAD_BTN_UP)) {
                            H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                            work->selectedQuest = 2;
                        }
                    } else {
                        H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                        work->selectedQuest--;
                    }
                } else if (campDirectionRepeat(HPAD_BTN_DOWN)) {
                    if (work->selectedQuest == 2) {
                        if (campDirectionFirstPress(HPAD_BTN_DOWN)) {
                            H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                            work->selectedQuest = 0;
                        }
                    } else {
                        H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                        work->selectedQuest++;
                    }
                }
            }
        }
        complete = h_campSystemUpdateQuestRecords(work->entries, work->drawResources, work->selectedQuest);
        work->entriesReady = complete;
        break;
    case CAMP_SYSTEM_LEAVE_QUEST:
        h_campSystemUpdateQuestRecords(work->entries, work->drawResources, work->selectedQuest);
        h_campStartItemFrameTransitions(work);
        target.x = 22.0f;
        target.y = 198.0f;
        startPosition = target;
        target.y += 300.0f;
        h_permixefcStartTransition(&work->entries[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, startPosition, target, 0, 0, 100.0f, 0, 10);
        target.x = 25.0f;
        cell = 0x171;
        target.y = (f32)cell;
        startPosition = target;
        target.y += 300.0f;
        h_permixefcStartTransition(&work->entries[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, startPosition, target, 0, 0, 100.0f, 0, 10);
        target.x = 0.0f;
        target.y = 49.0f;
        h_permixefcStartTransition(&work->entries[2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0, 0, 100.0f, 0, 3);
        target.x = 61.0f;
        target.y = 41.0f;
        h_permixefcStartTransition(&work->entries[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0, 0, 100.0f, 0, 10);
        target.x = 272.0f;
        target.y = 41.0f;
        h_permixefcStartTransition(&work->entries[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0, 0, 100.0f, 2, 12);
        cell = 0x229;
        target.x = (f32)cell;
        target.y = 41.0f;
        h_permixefcStartTransition(&work->entries[5], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0, 0, 100.0f, 4, 14);
        target.x = 50.0f;
        target.y = 93.0f;
        h_permixefcStartTransition(&work->entries[6], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0, 0, 100.0f, 0, 10);
        target.x = 51.0f;
        target.y = 93.0f;
        startPosition = target;
        target.y += 300.0f;
        h_permixefcStartTransition(&work->entries[7], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, startPosition, target, 0, 0, 100.0f, 0, 10);
        target.x = 60.0f;
        target.y = 108.0f;
        h_permixefcStartTransition(&work->entries[8], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0, 0, 100.0f, 0, 10);
        target.x = 50.0f;
        target.y = 249.0f;
        h_permixefcStartTransition(&work->entries[9], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0, 0, 100.0f, 0, 10);
        target.x = 65.0f;
        target.y = 256.0f;
        h_permixefcStartTransition(&work->entries[10], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0, 0, 100.0f, 0, 10);
        cell = 0x26b;
        target.x = (f32)cell;
        cell = 0x149;
        target.y = (f32)cell;
        startPosition = target;
        target.y += 300.0f;
        h_permixefcStartTransition(&work->entries[11], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, startPosition, target, 0, 0, 100.0f, 0, 10);
        target.x = 59.0f;
        cell = 340;
        target.y = (f32)cell;
        startPosition = target;
        target.y += 300.0f;
        h_permixefcStartTransition(&work->entries[12], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, startPosition, target, 0, 0, 100.0f, 0, 10);
        target.x = 119.0f;
        cell = 333;
        target.y = (f32)cell;
        startPosition = target;
        target.y += 300.0f;
        h_permixefcStartTransition(&work->entries[13], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, startPosition, target, 0, 0, 100.0f, 0, 10);
        target.x = 31.0f;
        cell = 0x181;
        target.y = (f32)cell;
        h_permixefcStartTransition(&work->entries[99], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0, 0, 100.0f, 0, 10);
        work->state = CAMP_SYSTEM_WAIT_LEAVE_QUEST;
        break;
    case CAMP_SYSTEM_WAIT_LEAVE_QUEST:
        h_campSystemUpdateMenuRecords(work->transitions, work->drawResources, work->texture, work->selectedRow);
        status = h_campSystemUpdateQuestRecords(work->entries, work->drawResources, work->selectedQuest);
        if (status != 0) {
            work->entriesReady = 0;
            work->state = CAMP_SYSTEM_ROOT;
        }
        break;
    case CAMP_SYSTEM_ENTER_CALENDAR:
        complete = clndGetCurrentMonth();
        work->calendarMonth = complete;
        complete = clndGetCurrentDay();
        work->calendarDay = complete;
        h_campSystemUpdateMenuRecords(work->transitions, work->drawResources, work->texture, work->selectedRow);
        h_campStartItemFrameFadeOut(work);
        target.x = 291.0f;
        target.y = 324.0f;
        startPosition = target;
        startPosition.y -= 300.0f;
        h_permixefcStartTransition(&work->entries[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, startPosition, target, 0, 0, 100.0f, 0, 10);
        target.x = 19.0f;
        target.y = 65.0f;
        startPosition = target;
        startPosition.x += 200.0f;
        h_permixefcStartTransition(&work->entries[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, startPosition, target, 0, 0, 100.0f, 0, 10);
        target.x = 19.0f;
        target.y = 120.0f;
        h_permixefcStartTransition(&work->entries[2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, target, target, 0, 0, 100.0f, 0, 10);
        target.x = 36.0f;
        target.y = 98.0f;
        startPosition = target;
        startPosition.x += 100.0f;
        h_permixefcStartTransition(&work->entries[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, startPosition, target, 0, 0, 100.0f, 0, 10);
        target.x = 42.0f;
        target.y = 125.0f;
        startPosition = target;
        startPosition.x += 100.0f;
        h_permixefcStartTransition(&work->entries[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, startPosition, target, 0, 0, 100.0f, 0, 10);
        target.x = 325.0f;
        target.y = 50.0f;
        h_permixefcStartTransition(&work->entries[5], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, target, target, 0, 0, 100.0f, 0, 10);
        target.x = 394.0f;
        target.y = 51.0f;
        startPosition = target;
        startPosition.x += 100.0f;
        h_permixefcStartTransition(&work->entries[6], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, startPosition, target, 0, 0, 100.0f, 0, 10);
        target.x = 326.0f;
        target.y = 85.0f;
        h_permixefcStartTransition(&work->entries[7], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, target, target, 0, 0, 100.0f, 0, 10);
        for (index = 0; index < 7; index = index + 1) {
            cursorX = (f32)(index * 0x29) + 335.0f;
            target.x = cursorX;
            target.y = 80.0f;
            startPosition = target;
            startPosition.x += 100.0f;
            h_permixefcStartTransition(&work->entries[index + 8], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, startPosition, target, 0, 0, 100.0f, index * 2 + 10,
                          index * 2 + 15);
        }
        target.x = 326.0f;
        target.y = 102.0f;
        h_permixefcStartTransition(&work->entries[15], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, target, target, 0, 0, 100.0f, 0, 10);
        target.x = 327.0f;
        target.y = 103.0f;
        h_permixefcStartTransition(&work->entries[16], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, target, target, 0, 0, 100.0f, 0, 10);
        target.x = 327.0f;
        target.y = 103.0f;
        h_permixefcStartTransition(&work->entries[17], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, target, target, 0, 0, 100.0f, 0, 10);
        target.x = 327.0f;
        target.y = 103.0f;
        startPosition = target;
        startPosition.y -= 300.0f;
        h_permixefcStartTransition(&work->entries[18], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, startPosition, target, 0, 0, 100.0f, 0, 10);
        target.x = 336.0f;
        target.y = 106.0f;
        h_permixefcStartTransition(&work->entries[19], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, target, target, 0, 0, 100.0f, 0, 10);
        target.x = 336.0f;
        target.y = 116.0f;
        h_permixefcStartTransition(&work->entries[20], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, target, target, 0, 0, 100.0f, 0, 10);
        target.x = 31.0f;
        target.y = 385.0f;
        h_permixefcStartTransition(&work->entries[99], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, target, target, 0, 0, 100.0f, 0, 10);
        daysSinceApr5 = clndGetDaysSinceStartFromDate(work->calendarMonth, 1);
        index = clndGetWeekDay(daysSinceApr5);
        slot = 0;
        for (row = 1; row < gNumOfDaysInMonths[work->calendarMonth - 1] + 1; row = row + 1) {
            status = h_campHasCalendarEntry(work->calendarMonth, row);
            if (status != 0) {
                cell = index + row - 1;
                shifted.x = (f32)((cell % 7) * 0x29 + 0x147);
                shifted.y = (f32)((cell / 7) * 0x2c + 0x67);
                h_permixefcStartTransition(&work->entries[slot + 0x15], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, shifted, shifted, 0, 0, 100.0f, slot + 10,
                              slot + 15);
                slot = slot + 1;
            }
        }
        work->state = CAMP_SYSTEM_WAIT_CALENDAR;
        break;
    case CAMP_SYSTEM_WAIT_CALENDAR:
        {
            CampSystemMenuWork* view = work;
            h_campSystemUpdateCalendarRecords(view->entries, view->drawResources, view->calendarMonth, view->calendarDay);
        }
        status = h_campSystemUpdateMenuRecords(work->transitions, work->drawResources, work->texture, work->selectedRow);
        if (status != 0) {
            work->entriesReady = 0;
            work->state = CAMP_SYSTEM_CALENDAR;
        }
        break;
    case CAMP_SYSTEM_CALENDAR:
        if (work->entriesReady != 0) {
            row = clndGetDaysSinceStartFromDate(work->calendarMonth, work->calendarDay);
            index = work->calendarMonth;
            if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) != 0) {
                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
                work->state = CAMP_SYSTEM_LEAVE_CALENDAR;
            } else {
                if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_R1) != 0) {
                    if (index != CALENDAR_MONTH_MARCH) {
                        H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                        row = work->calendarMonth;
                        work->calendarMonth = row + 1;
                        if (row + 1 == 0xd) {
                            work->calendarMonth = 1;
                        }
                        if ((s32)gNumOfDaysInMonths[work->calendarMonth - 1] < work->calendarDay) {
                            work->calendarDay = (s32)gNumOfDaysInMonths[work->calendarMonth - 1];
                        }
                        if ((work->calendarMonth == 4) && (work->calendarDay < 7)) {
                            work->calendarDay = 7;
                        }
                    }
                } else {
                    if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L1) != 0) {
                        if (index != CALENDAR_DAY_THURSDAY) {
                            H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                            row = work->calendarMonth;
                            work->calendarMonth = row - 1;
                            if (row - 1 == 0) {
                                work->calendarMonth = 0xc;
                            }
                            if ((s32)gNumOfDaysInMonths[work->calendarMonth - 1] < work->calendarDay) {
                                work->calendarDay = (s32)gNumOfDaysInMonths[work->calendarMonth - 1];
                            }
                            if ((work->calendarMonth == 4) && (work->calendarDay < 7)) {
                                work->calendarDay = 7;
                            }
                        }
                    } else {
                        if (campDirectionRepeat(HPAD_BTN_UP)) {
                            if (row < 7) {
                                if (row != 2) {
                                    H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                                    row = 2;
                                }
                            } else {
                                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                                row = row - 7;
                                if (row < 2) {
                                    row = 2;
                                }
                            }
                            complete = clndGetMonthFromDaysSinceApr5(row);
                            work->calendarMonth = complete;
                            complete = clndGetDayOfMonthFromDaysSinceApr5(row);
                            work->calendarDay = complete;
                        } else {
                            if (campDirectionRepeat(HPAD_BTN_DOWN)) {
                                clndGetMonthFromDaysSinceApr5(row);
                                slot = clndGetDaysSinceStartFromDate(
                                    3, gNumOfDaysInMonths[CALENDAR_MONTH_MARCH - 1]);
                                if (slot < row + 7) {
                                    if (slot != row) {
                                        H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                                        row = slot;
                                    }
                                } else {
                                    H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                                    row += 7;
                                }
                                complete = clndGetMonthFromDaysSinceApr5(row);
                                work->calendarMonth = complete;
                                complete = clndGetDayOfMonthFromDaysSinceApr5(row);
                                work->calendarDay = complete;
                            } else {
                                if (campDirectionRepeat(HPAD_BTN_LEFT)) {
                                    if (row != 2) {
                                        H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                                        row = row - 1;
                                    }
                                    complete = clndGetMonthFromDaysSinceApr5(row);
                                    work->calendarMonth = complete;
                                    complete = clndGetDayOfMonthFromDaysSinceApr5(row);
                                    work->calendarDay = complete;
                                } else {
                                    if (campDirectionRepeat(HPAD_BTN_RIGHT)) {
                                        clndGetMonthFromDaysSinceApr5(row);
                                        slot = clndGetDaysSinceStartFromDate(
                                            3, gNumOfDaysInMonths[CALENDAR_MONTH_MARCH - 1]);
                                        if (row != slot) {
                                            H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                                            row = row + 1;
                                        }
                                        complete = clndGetMonthFromDaysSinceApr5(row);
                                        work->calendarMonth = complete;
                                        complete = clndGetDayOfMonthFromDaysSinceApr5(row);
                                        work->calendarDay = complete;
                                    }
                                }
                            }
                        }
                    }
                }
            }
            if (index != work->calendarMonth) {
                for (index = 0x15; index < 0x35; index = index + 1) {
                    work->entries[index].enabled = 0;
                }
                daysSinceApr5 = clndGetDaysSinceStartFromDate(work->calendarMonth, 1);
                index = clndGetWeekDay(daysSinceApr5);
                row = 0;
                for (slot = 1; slot < gNumOfDaysInMonths[work->calendarMonth - 1] + 1; slot = slot + 1) {
                    status = h_campHasCalendarEntry(work->calendarMonth, slot);
                    if (status != 0) {
                        cell = index + slot - 1;
                        shifted.x = (f32)((cell % 7) * 0x29 + 0x147);
                        shifted.y = (f32)((cell / 7) * 0x2c + 0x67);
                        h_permixefcStartTransition(&work->entries[row + 0x15], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, shifted, shifted, 0, 0,
                            100.0f, 1, 1);
                        row = row + 1;
                    }
                }
            }
        }
        {
            CampSystemMenuWork* view = work;
            complete = h_campSystemUpdateCalendarRecords(view->entries, view->drawResources, view->calendarMonth, view->calendarDay);
        }
        work->entriesReady = complete;
        break;
    case CAMP_SYSTEM_LEAVE_CALENDAR:
        h_campStartItemFrameTransitions(work);
        {
            CampSystemMenuWork* view = work;
            h_campSystemUpdateCalendarRecords(view->entries, view->drawResources, view->calendarMonth, view->calendarDay);
        }
        target.x = 291.0f;
        target.y = 324.0f;
        startPosition = target;
        target.y += 300.0f;
        h_permixefcStartTransition(&work->entries[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, startPosition, target, 0, 0, 100.0f, 0, 10);
        target.x = 19.0f;
        target.y = 65.0f;
        h_permixefcStartTransition(&work->entries[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0, 0, 100.0f, 0, 10);
        target.x = 19.0f;
        target.y = 120.0f;
        h_permixefcStartTransition(&work->entries[2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0, 0, 100.0f, 0, 10);
        target.x = 36.0f;
        target.y = 98.0f;
        h_permixefcStartTransition(&work->entries[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0, 0, 100.0f, 0, 10);
        target.x = 42.0f;
        target.y = 125.0f;
        h_permixefcStartTransition(&work->entries[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0, 0, 100.0f, 0, 10);
        target.x = 325.0f;
        target.y = 50.0f;
        h_permixefcStartTransition(&work->entries[5], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0, 0, 100.0f, 0, 10);
        target.x = 394.0f;
        target.y = 51.0f;
        h_permixefcStartTransition(&work->entries[6], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0, 0, 100.0f, 0, 10);
        target.x = 326.0f;
        target.y = 85.0f;
        h_permixefcStartTransition(&work->entries[7], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0, 0, 100.0f, 0, 10);
        for (index = 0; index < 7; index = index + 1) {
            target.x = (f32)(index * 0x29) + 335.0f;
            target.y = 80.0f;
            h_permixefcStartTransition(&work->entries[index + 8], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0, 0, 100.0f, 0, 10);
        }
        target.x = 326.0f;
        target.y = 102.0f;
        h_permixefcStartTransition(&work->entries[15], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0, 0, 100.0f, 0, 10);
        target.x = 327.0f;
        target.y = 103.0f;
        h_permixefcStartTransition(&work->entries[16], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0, 0, 100.0f, 0, 10);
        target.x = 327.0f;
        target.y = 103.0f;
        h_permixefcStartTransition(&work->entries[17], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0, 0, 100.0f, 0, 10);
        target.x = 327.0f;
        target.y = 103.0f;
        startPosition = target;
        target.y += 300.0f;
        h_permixefcStartTransition(&work->entries[18], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, startPosition, target, 0, 0, 100.0f, 0, 10);
        target.x = 336.0f;
        target.y = 106.0f;
        h_permixefcStartTransition(&work->entries[19], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0, 0, 100.0f, 0, 10);
        target.x = 336.0f;
        target.y = 116.0f;
        h_permixefcStartTransition(&work->entries[20], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0, 0, 100.0f, 0, 10);
        target.x = 31.0f;
        target.y = 385.0f;
        h_permixefcStartTransition(&work->entries[99], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0, 0, 100.0f, 0, 10);
        daysSinceApr5 = clndGetDaysSinceStartFromDate(work->calendarMonth, 1);
        index = clndGetWeekDay(daysSinceApr5);
        row = 0;
        for (slot = 1; slot < gNumOfDaysInMonths[work->calendarMonth - 1] + 1; slot = slot + 1) {
            status = h_campHasCalendarEntry(work->calendarMonth, slot);
            if (status != 0) {
                cell = index + slot - 1;
                shifted.x = (f32)((cell % 7) * 0x29 + 0x147);
                shifted.y = (f32)((cell / 7) * 0x2c + 0x67);
                h_permixefcStartTransition(&work->entries[row + 0x15], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, shifted, shifted, 0, 0, 100.0f, 0,
                    10);
                row = row + 1;
            }
        }
        work->state = CAMP_SYSTEM_WAIT_LEAVE_CALENDAR;
        break;
    case CAMP_SYSTEM_WAIT_LEAVE_CALENDAR:
        h_campSystemUpdateMenuRecords(work->transitions, work->drawResources, work->texture, work->selectedRow);
        {
            CampSystemMenuWork* view = work;
            status = h_campSystemUpdateCalendarRecords(view->entries, view->drawResources, view->calendarMonth, view->calendarDay);
        }
        if (status != 0) {
            work->entriesReady = 0;
            work->state = CAMP_SYSTEM_ROOT;
        }
        break;
    }
    return NULL;
}
#pragma pop

#undef campDrawEquipmentDetailListAlt
#undef h_campBuildEquipmentList
/* Destroy callback of the System page draw tasks: releases the cdvd requests, the sprite pack and the message window
 * handle, then frees the work. */
// FUN_00154770. Destroy callback of the "H_CampSystemMenuDraw" task
void h_campSystemDestroyMenuDrawTask(KwlnTask* task)
{
    CampSystemMenuWork* work;
    HCdvd** slot;
    s32 i;

    work = task->workData;
    if (work->texture != NULL) {
        RwTextureDestroy(work->texture);
    }
    if (work->drawResources[0] != NULL) {
        campD8FreeSpritePack(work->drawResources[0]);
    }
    work->drawResources[0] = NULL;
    if (work->drawResources[1] != NULL) {
        campD8FreeSpritePack(work->drawResources[1]);
    }
    work->drawResources[1] = NULL;
    if (work->transitions != NULL) {
        RwFree(work->transitions);
    }
    work->transitions = NULL;
    if (work->entries != NULL) {
        RwFree(work->entries);
    }
    work->entries = NULL;
    nmMesWindowReleaseHandle(NM_HANDLE_QUEST_MESSAGES);
    nmMesWindowReleaseHandle(NM_HANDLE_MIXRAID_HELP);
    for (i = 0; i < CAMP_SYSTEM_DISC_COUNT; i++) {
        slot = &work->disc[i];
        if (*slot != NULL) {
            H_Cdvd_Destroy(*slot);
        }
        *slot = NULL;
    }
    RwFree(work);
}

/* Creates "H_CampSystemMenuDraw" (0x17c-byte CampSystemMenuWork); in the scenario mode of The Answer the cursor
 * starts on row 4 (Config). */
// FUN_001548A0
KwlnTask *h_campSystemCreateMenuDrawTask(KwlnTask *parent, u32 priority)
{
    KwlnTask *task;
    CampSystemMenuWork *work;

    work = (CampSystemMenuWork*)RwCalloc(1, 0x17c, 0x40000);
    if (work == NULL) {
        return NULL;
    }

    task = kwlnTaskCreate(parent, "H_CampSystemMenuDraw", priority,
                        h_campSystemUpdateMenuDrawTask,
                        h_campSystemDestroyMenuDrawTask, work);
    if (task == NULL) {
        return NULL;
    }

    if (datGetScenarioMode() != 0) {
        work->selectedRow = CAMP_SYSTEM_ROW_CONFIG;
    }

    return task;
}


#define campDrawEquipmentDetailListAlt campDrawEquipmentDetailListAlt_148
#define h_campBuildEquipmentList FUN_0013cc90_148

extern s32 h_campGetEquipmentTypeIconIndex(u32 mask);
/* Typed ABI aliases keep the scale in f12 instead of treating it as a ninth integer argument. */







/* The first callback is a small jump-table dispatcher in retail.  Keeping the
 * cases explicit makes the mode contract visible while preserving the same
 * draw helpers used by the screen callbacks below. */
/* measured: opt_lifetimes 135 aligned edits -> 0 (retail colours the sprite parent first and the texture copy last). */
#pragma push
#pragma opt_lifetimes on
// FUN_00154970
void h_campSystemDrawMenuRecord(GsTransition* item, MaestroBlobNode** resources, s32 recordIndex, RwTexture* texture, s32 selectedRow)
{
    /* Retail passes the unset s0 as the sprite parent, which the draw API ignores; cases 4 and 5 build their sprite in it. */
    MaestroRenderNode* inheritedParent;

    switch (recordIndex) {
    case 0: {
        u32 color = (0xff - item->fadeAmount) | 0xffffff00u;
        H_Maestro_DrawTexturedRect(item->depth, color, item->position.x - 50.0f, item->position.y, 0x1cc, 0x399,
                      texture);
        H_Maestro_DrawTexturedRect(item->depth, color, item->position.x - 50.0f, 1000.0f + item->position.y,
                      0x1cc, 0x399, texture);
        item->endPos.y -= 1.0f;
        if (item->endPos.y < -1000.0f) {
            item->endPos.y += 1000.0f;
        }
        break;
    }
    case 2:
        campD8DrawSprite(inheritedParent, resources[0], 0xd, item->position.x, item->position.y,
                      item->fadeAmount, item->depth);
        break;
    case 1: {
        s32 row;

        for (row = 0; row < 6; row++) {
            campD8DrawSprite(inheritedParent, resources[0], 0xe, item->position.x,
                          item->position.y + (f32)(row * 33), item->fadeAmount, item->depth);
        }
        break;
    }
    case 3: {
        s32 row;

        if (datGetScenarioMode() != 0) {
            for (row = 0; row < 6; row++) {
                if (selectedRow == row) {
                    campD8DrawSprite(inheritedParent, resources[0], row, item->position.x,
                                  item->position.y + (f32)(row * 33), item->fadeAmount, item->depth);
                } else if ((u32)row < 4) {
                    campD8DrawSpriteFaded(inheritedParent, resources[0], row + 6, item->position.x,
                                  item->position.y + (f32)(row * 33), 0x80, item->fadeAmount, item->depth);
                } else {
                    campD8DrawSprite(inheritedParent, resources[0], row + 6, item->position.x,
                                  item->position.y + (f32)(row * 33), item->fadeAmount, item->depth);
                }
            }
        } else {
            for (row = 0; row < 6; row++) {
                if (selectedRow == row) {
                    campD8DrawSprite(inheritedParent, resources[0], row, item->position.x,
                                  item->position.y + (f32)(row * 33), item->fadeAmount, item->depth);
                } else {
                    campD8DrawSprite(inheritedParent, resources[0], row + 6, item->position.x,
                                  item->position.y + (f32)(row * 33), item->fadeAmount, item->depth);
                }
            }
        }
        break;
    }
    case 4:
        inheritedParent = campD8MakeSprite(NULL, resources[0], 0x19);
        inheritedParent->depth = item->depth;
        inheritedParent->x = item->position.x;
        inheritedParent->y = 200.0f + item->position.y;
        inheritedParent->alphaCutoff = (u8)item->fadeAmount;
        inheritedParent->angle = -90.0f;
        campD8DrawSpriteNode(inheritedParent, 1);
        campD8FreeSpriteNode(inheritedParent);
        break;
    case 5:
        inheritedParent = campD8MakeSprite(NULL, resources[0], 0xf);
        inheritedParent->depth = item->depth;
        inheritedParent->x = item->position.x;
        inheritedParent->y = 200.0f + item->position.y;
        inheritedParent->alphaCutoff = (u8)item->fadeAmount;
        inheritedParent->angle = -90.0f;
        campD8DrawSpriteNode(inheritedParent, 1);
        campD8FreeSpriteNode(inheritedParent);
        break;
    case 6:
        campD8DrawSprite(inheritedParent, resources[1], selectedRow + 2, item->position.x,
                      item->position.y, item->fadeAmount, item->depth);
        break;
    case 7:
        campD8DrawSprite(inheritedParent, resources[1], 0, item->position.x, item->position.y,
                      item->fadeAmount, item->depth);
        campD8DrawSprite(inheritedParent, resources[1], 1, 408.0f + item->position.x - 392.0f,
                      (f32)0x181 + item->position.y - (f32)0x181, item->fadeAmount, item->depth);
        campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_HELP06], 0, 102.0f + item->position.x,
                      (f32)0x19f + item->position.y - (f32)0x181, item->fadeAmount, item->depth);
        campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_HELP06], 1, (f32)0x231 + item->position.x - 392.0f,
                      (f32)0x19f + item->position.y - (f32)0x181, item->fadeAmount, item->depth);
        break;
    }
}
#pragma pop

/* Re-form the transition address for each read after drawing. */
static inline GsTransition* campSystemTransitionAt(GsTransition* transitions, s32 index)
{
    return &transitions[index];
}

// FUN_00154F70
u32 h_campSystemUpdateMenuRecords(GsTransition* items, MaestroBlobNode** resources, RwTexture* texture,
                 s32 selectedRow)
{
    s32 i;
    u32 complete = 1;
    for (i = 0; i < 10; i++) {
        GsTransition* item = campSystemTransitionAt(items, i);
        if (item->enabled != 0) {
            if (h_permixefcStepTransition(item) != 0) {
                h_campSystemDrawMenuRecord(item, resources, i, texture, selectedRow);
            }
            if (campSystemTransitionAt(items, i)->elapsed != campSystemTransitionAt(items, i)->end) {
                complete = 0;
            }
        }
    }
    return complete;
}

/* The Old Documents found in Tartarus: a title and six text lines each. */
typedef struct CampOldDocument
{
    const char* title;
    const char* lines[6];
} CampOldDocument;
extern const CampOldDocument gCampOldDocuments[];

/* measured: h_campSystemDrawOldDocumentRecord nd 923 -> 0 with opt_loop_invariants on (the reader's document row and text colour are
 * hoisted out of the line loops, after the counter is cleared). */
#pragma push
#pragma opt_loop_invariants on
// FUN_00155070
void h_campSystemDrawOldDocumentRecord(GsTransition* item, MaestroBlobNode** resources, s32 recordIndex, const s32* unlockedDocuments, s32 count, s32 scroll, s32 selected)
{
    /* Retail passes the unset s0 as the sprite parent, which the draw API ignores; case 3 builds its sprite in it. */
    MaestroRenderNode* inheritedParent;
    s32 i;

    switch (recordIndex) {
    case 0:
        campD8DrawSprite(inheritedParent, resources[0], 0x1b, item->position.x, item->position.y, item->fadeAmount, item->depth);
        break;
    case 1:
        campD8DrawSprite(inheritedParent, resources[0], 0x28, 236.0f + item->position.x, -9.0f + item->position.y, item->fadeAmount,
                      item->depth);
        if (scroll + selected < count) {
            u32 color = 0xff - item->fadeAmount;
            color |= 0xffffff00u;
            frFontDrawTextWidthScaled((s32)item->position.x, (s32)item->position.y + 2, item->depth, color, 6, 1,
                                 gCampOldDocuments[unlockedDocuments[scroll + selected]].title, FRFONT_ALIGN_UP_30_PERCENT_HEIGHT, 0x76);
        }
        break;
    case 2:
        if (scroll + selected < count) {
            u32 color = 0xff - item->fadeAmount;
            for (i = 0; i < 6; i++) {
                frFontDrawTextWidthScaled((s32)item->position.x, (s32)(5.0f + (f32)((s32)item->position.y + i * 24) - 5.0f - 4.0f),
                                     item->depth, color | 0xffffff00u, 10, 1,
                                     gCampOldDocuments[unlockedDocuments[scroll + selected]].lines[i], FRFONT_ALIGN_UP_30_PERCENT_HEIGHT, 0x78);
            }
        }
        break;
    case 3:
        inheritedParent = campD8MakeSprite(NULL, resources[0], 0x11);
        inheritedParent->depth = item->depth;
        inheritedParent->x = item->position.x;
        inheritedParent->y = item->position.y;
        inheritedParent->alphaCutoff = (u8)item->fadeAmount;
        inheritedParent->angle = -90.0f;
        campD8DrawSpriteNode(inheritedParent, 1);
        campD8FreeSpriteNode(inheritedParent);
        break;
    case 4:
        for (i = 0; i < 8; i++) {
            campD8DrawSprite(inheritedParent, resources[0], 0x29, (f32)0x155, (f32)(i * 35 + 0x57), item->fadeAmount,
                          item->depth);
        }
        campD8DrawSprite(inheritedParent, resources[0], 0x20, item->position.x, item->position.y + (f32)(selected * 35), item->fadeAmount,
                      item->depth);
        break;
    case 5: {
        u32 color = 0xff - item->fadeAmount;
        s32 row;
        for (row = 0; row < 8; row++) {
            if (scroll + row < count) {
                if (row == selected) {
                    frFontDrawTextWidthScaled((s32)item->position.x, (s32)item->position.y + row * 35 + 3, item->depth, color | 0xffffff00u, 6, 1,
                                         gCampOldDocuments[unlockedDocuments[scroll + row]].title, FRFONT_ALIGN_UP_30_PERCENT_HEIGHT, 0x78);
                } else {
                    frFontDrawTextWidthScaled((s32)item->position.x, (s32)item->position.y + row * 35 + 3, item->depth, color | 0xffffff00u, 10, 1,
                                         gCampOldDocuments[unlockedDocuments[scroll + row]].title, FRFONT_ALIGN_UP_30_PERCENT_HEIGHT, 0x78);
                }
            }
        }
        break;
    }
    case 6: {
        s32 overflow;
        s32 thumbY;
        campD8DrawSprite(inheritedParent, resources[0], 0x21, item->position.x, item->position.y, item->fadeAmount, item->depth);
        overflow = count - 8;
        if (overflow > 0) {
            thumbY = (scroll << 6) / overflow;
        } else {
            thumbY = 0;
        }
        campD8DrawSprite(inheritedParent, resources[0], 0x22, item->position.x, 4.0f + item->position.y + (f32)thumbY, item->fadeAmount,
                      item->depth);
        break;
    }
    case 99:
        campD8DrawSprite(inheritedParent, resources[1], 0, item->position.x, item->position.y, item->fadeAmount, item->depth);
        campD8DrawSprite(inheritedParent, resources[1], 0xc, item->position.x + 47.0f - 31.0f, item->position.y, item->fadeAmount,
                      item->depth);
        campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_HELP06], 1, (f32)0x231 + item->position.x - 31.0f,
                      item->position.y + (f32)0x19f - (f32)0x181, item->fadeAmount, item->depth);
        break;
    }
}
#pragma pop

/* Draw the Old Documents page records and report whether all have settled. */
// FUN_00155710
u32 h_campSystemUpdateOldDocumentRecords(GsTransition* items, MaestroBlobNode** resources, const s32* unlockedDocuments, s32 count,
                 s32 page, s32 selected)
{
    s32 i;
    u32 complete = 1;
    for (i = 0; i < 100; i++) {
        GsTransition* item = campMenuItemAt(items, i);
        if (item->enabled != 0) {
            if (h_permixefcStepTransition(item) != 0) {
                h_campSystemDrawOldDocumentRecord(item, resources, i, unlockedDocuments, count, page, selected);
            }
            if (campMenuItemAt(items, i)->elapsed != campMenuItemAt(items, i)->end) {
                complete = 0;
            }
        }
    }
    return complete;
}

// FUN_00155830
void h_campSystemDrawConfigRecord(GsTransition* item, MaestroBlobNode** resources, s32 recordIndex, s32 configRow, const s32* optionValues)
{
    /* Retail passes the unset s0 as the sprite parent, which the draw API ignores; cases 0 and 1 build their sprite in it. */
    MaestroRenderNode* inheritedParent;

    switch (recordIndex) {
    case 0:
        inheritedParent = campD8MakeSprite(NULL, resources[0], 0x1e);
        inheritedParent->depth = item->depth;
        inheritedParent->x = item->position.x;
        inheritedParent->y = item->position.y;
        inheritedParent->alphaCutoff = (u8)item->fadeAmount;
        inheritedParent->angle = -90.0f;
        campD8DrawSpriteNode(inheritedParent, 1);
        campD8FreeSpriteNode(inheritedParent);
        break;
    case 1:
        inheritedParent = campD8MakeSprite(NULL, resources[0], 0x14);
        inheritedParent->depth = item->depth;
        inheritedParent->x = item->position.x;
        inheritedParent->y = item->position.y;
        inheritedParent->alphaCutoff = (u8)item->fadeAmount;
        inheritedParent->angle = -90.0f;
        campD8DrawSpriteNode(inheritedParent, 1);
        campD8FreeSpriteNode(inheritedParent);
        break;
    case 2: {
        s32 row;

        for (row = 0; row < 8; row++) {
            campD8DrawSprite(inheritedParent, resources[0], 0xe, item->position.x, item->position.y + (f32)(row * 33), item->fadeAmount,
                          item->depth);
            campD8DrawSprite(inheritedParent, resources[0], 0xe, (f32)0x17b + item->position.x - 87.0f, item->position.y + (f32)(row * 33),
                          item->fadeAmount, item->depth);
        }
        break;
    }
    case 3:
        campD8DrawSprite(inheritedParent, resources[0], 0x99, item->position.x, item->position.y + (f32)(configRow * 33), item->fadeAmount,
                      item->depth);
        break;
    case 4: {
        s32 row;

        for (row = 0; row < 7; row++) {
            if (row == CAMP_CONFIG_ROW_AUTO_ADVANCE) {
                if (optionValues[1] == 0) {
                    campD8DrawSprite(inheritedParent, resources[0], 0x9b, item->position.x, item->position.y + (f32)(row * 33), item->fadeAmount,
                                  item->depth);
                } else {
                    campD8DrawSprite(inheritedParent, resources[0], 0x9a, item->position.x, item->position.y + (f32)(row * 33), item->fadeAmount,
                                  item->depth);
                }
            } else {
                campD8DrawSprite(inheritedParent, resources[0], 0x9a, item->position.x, item->position.y + (f32)(row * 33), item->fadeAmount,
                              item->depth);
            }
        }
        break;
    }
    case 5: {
        s32 row;

        for (row = 0; row < 7; row++) {
            if (row != CAMP_CONFIG_ROW_AUTO_ADVANCE || optionValues[1] != 0) {
                if (optionValues[row] == 1) {
                    campD8DrawSprite(inheritedParent, resources[0], 0x9c, item->position.x, item->position.y + (f32)(row * 33), item->fadeAmount,
                                  item->depth);
                } else {
                    campD8DrawSprite(inheritedParent, resources[0], 0x9d, 432.0f + item->position.x - 388.0f,
                                  item->position.y + (f32)(row * 33), item->fadeAmount, item->depth);
                }
            }
        }
        if (configRow != 7) {
            campD8DrawSprite(inheritedParent, resources[0], 0xa5, item->position.x, 231.0f + item->position.y, item->fadeAmount, item->depth);
        } else {
            campD8DrawSprite(inheritedParent, resources[0], 0xa6, item->position.x, 231.0f + item->position.y, item->fadeAmount, item->depth);
        }
        break;
    }
    case 6: {
        s32 row;

        for (row = 0; row < 8; row++) {
            if (configRow == row) {
                if (row == CAMP_CONFIG_ROW_BATTLE_WHEEL_DIRECTION) {
                    campD8DrawSprite(inheritedParent, resources[0], 0x95, item->position.x, item->position.y + (f32)(row * 33), item->fadeAmount,
                                  item->depth);
                    campD8DrawSprite(inheritedParent, resources[0], 0x96, 230.0f + item->position.x - 95.0f,
                                  item->position.y + (f32)(row * 33), item->fadeAmount, item->depth);
                } else if (row > 5) {
                    campD8DrawSprite(inheritedParent, resources[0], row + 0x91, item->position.x, item->position.y + (f32)(row * 33),
                                  item->fadeAmount, item->depth);
                } else {
                    campD8DrawSprite(inheritedParent, resources[0], row + 0x90, item->position.x, item->position.y + (f32)(row * 33),
                                  item->fadeAmount, item->depth);
                }
            } else if (row == CAMP_CONFIG_ROW_BATTLE_WHEEL_DIRECTION) {
                campD8DrawSprite(inheritedParent, resources[0], 0x8c, item->position.x, item->position.y + (f32)(row * 33), item->fadeAmount,
                              item->depth);
                campD8DrawSprite(inheritedParent, resources[0], 0x8d, 230.0f + item->position.x - 95.0f, item->position.y + (f32)(row * 33),
                              item->fadeAmount, item->depth);
            } else if (row > 5) {
                campD8DrawSprite(inheritedParent, resources[0], row + 0x88, item->position.x, item->position.y + (f32)(row * 33), item->fadeAmount,
                              item->depth);
            } else {
                campD8DrawSprite(inheritedParent, resources[0], row + 0x87, item->position.x, item->position.y + (f32)(row * 33), item->fadeAmount,
                              item->depth);
            }
        }
        break;
    }
    case 99:
        campD8DrawSprite(inheritedParent, resources[1], 0, item->position.x, item->position.y, item->fadeAmount, item->depth);
        campD8DrawSprite(inheritedParent, resources[1], 0xd, 408.0f + item->position.x - 392.0f, item->position.y, item->fadeAmount,
                      item->depth);
        campD8DrawSprite(inheritedParent, resources[1], configRow + 0xf, 47.0f + item->position.x - 392.0f, item->position.y, item->fadeAmount,
                      item->depth);
        campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_HELP06], 0, 102.0f + item->position.x, (f32)0x19f + item->position.y - (f32)0x181,
                      item->fadeAmount, item->depth);
        campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_HELP06], 1, (f32)0x231 + item->position.x - 392.0f,
                      (f32)0x19f + item->position.y - (f32)0x181, item->fadeAmount, item->depth);
        break;
    }
}

/* Draw the Config page records and report whether all have settled. */
// FUN_00156140
u32 h_campSystemUpdateConfigRecords(GsTransition* items, MaestroBlobNode** resources, s32 count,
                 const s32* enabled)
{
    s32 i;
    u32 complete = 1;
    for (i = 0; i < 100; i++) {
        GsTransition* item = campMenuItemAt(items, i);
        if (item->enabled != 0) {
            if (h_permixefcStepTransition(item) != 0) {
                h_campSystemDrawConfigRecord(item, resources, i, count, enabled);
            }
            if (campMenuItemAt(items, i)->elapsed != campMenuItemAt(items, i)->end) {
                complete = 0;
            }
        }
    }
    return complete;
}

/* Fusion-spell list draw callback (one mode per draw record: recipe panel, flag-gated list rows, scroll bar, cursor). scroll is
 * the first visible spell, cursor the row under it; spell n's unlock flag is FLG_FUSION_SPELL_FIRST + n and its recipe row datCalcGetFusionSpellRecipe.
 * measured: scoped opt_lifetimes 3 edits -> 0 (case 3's sprite shares the cursor's register as in retail). */
#pragma push
#pragma opt_lifetimes on
// FUN_00156240
void h_campSystemDrawFusionSpellRecord(GsTransition* item, MaestroBlobNode** resources, s32 recordIndex, s32 scroll, s32 cursor)
{
    /* Retail passes the unset s5 as the sprite parent, which the draw API ignores; case 3 builds its sprites in it. */
    MaestroRenderNode* inheritedParent;
    s32 i;
    char text[256];

    switch (recordIndex) {
    case 0:
        campD8DrawSprite(inheritedParent, resources[0], 0x1b, item->position.x, item->position.y, item->fadeAmount, item->depth);
        break;
    case 1:
        for (i = 0; i < 2; i++) {
            campD8DrawSprite(inheritedParent, resources[0], 0x2a, 23.0f + item->position.x - 33.0f,
                          117.0f + item->position.y + (f32)(i * 29) - 87.0f, item->fadeAmount, item->depth);
        }
        campD8DrawSprite(inheritedParent, resources[0], 0x28, 272.0f + item->position.x - 33.0f, 87.0f + item->position.y - 87.0f,
                      item->fadeAmount, item->depth);
        if (datGetFlag(FLG_FUSION_SPELL_FIRST + cursor + scroll) != 0) {
            u32 shade;
            u32 color;
            s32 spell;
            const DatCalcRecipeRow* recipe;
            campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_ICON01], 0x1f, item->position.x, item->position.y, item->fadeAmount, item->depth);
            shade = 0xff - item->fadeAmount;
            spell = 0x110 + scroll + cursor;
            sprintf(text, sCampHpNameFormat, gSkillNameTable[spell]);
            color = shade | 0xffffff00u;
            frFontDrawText((s32)(68.0f + item->position.x - 33.0f), (s32)(2.0f + (96.0f + item->position.y - 87.0f)), item->depth, color, 6,
                         1, text, FRFONT_ALIGN_UP_30_PERCENT_HEIGHT, 0);
            recipe = datCalcGetFusionSpellRecipe((u16)spell);
            sprintf(text, sCampHpNameFormat, datPersonaGetName(recipe->first));
            frFontDrawText((s32)(68.0f + item->position.x - 33.0f), (s32)(3.0f + (122.0f + item->position.y - 87.0f)), item->depth, color,
                         10, 1, text, FRFONT_ALIGN_UP_30_PERCENT_HEIGHT, 0);
            sprintf(text, sCampHpNameFormat, datPersonaGetName(recipe->second));
            frFontDrawText((s32)(68.0f + item->position.x - 33.0f), (s32)(3.0f + (29.0f + (122.0f + item->position.y - 87.0f))),
                         item->depth, color, 10, 1, text, FRFONT_ALIGN_UP_30_PERCENT_HEIGHT, 0);
        } else {
            campD8DrawSprite(inheritedParent, resources[0], 0x1c, 127.0f + item->position.x - 33.0f, 127.0f + item->position.y - 87.0f,
                          item->fadeAmount, item->depth);
            campD8DrawSprite(inheritedParent, resources[0], 0x1c, 127.0f + item->position.x - 33.0f,
                          28.0f + (127.0f + item->position.y - 87.0f), item->fadeAmount, item->depth);
        }
        break;
    case 2: {
        u32 color = 0xff - item->fadeAmount;
        if (datGetFlag(FLG_FUSION_SPELL_FIRST + cursor + scroll) != 0) {
            nmHelpMessageDraw((s32)item->position.x, (s32)item->position.y, item->depth, color | 0xffffff00u, 1, 10, NM_HELP_MIXRAID_HELP, cursor + scroll);
        }
        break;
    }
    case 3:
        inheritedParent = campD8MakeSprite(NULL, resources[0], 0x12);
        inheritedParent->depth = item->depth;
        inheritedParent->x = item->position.x;
        inheritedParent->y = item->position.y;
        inheritedParent->alphaCutoff = (u8)item->fadeAmount;
        inheritedParent->angle = -90.0f;
        campD8DrawSpriteNode(inheritedParent, 1);
        campD8FreeSpriteNode(inheritedParent);
        inheritedParent = campD8MakeSprite(NULL, resources[0], 0xa8);
        inheritedParent->depth = item->depth;
        inheritedParent->x = item->position.x;
        inheritedParent->y = item->position.y - 235.0f;
        inheritedParent->alphaCutoff = (u8)item->fadeAmount;
        inheritedParent->angle = -90.0f;
        campD8DrawSpriteNode(inheritedParent, 1);
        campD8FreeSpriteNode(inheritedParent);
        break;
    case 4: {
        s32 row;
        for (row = 0; row < 8; row++) {
            campD8DrawSprite(inheritedParent, resources[0], 0x29, item->position.x, item->position.y + (f32)(row * 35), item->fadeAmount,
                          item->depth);
        }
        campD8DrawSprite(inheritedParent, resources[0], 0x21, (f32)0x10f + item->position.x, 175.0f + item->position.y, item->fadeAmount,
                      item->depth);
        /* the scroll position becomes the thumb offset (64 px over the 10 scroll steps) */
        scroll = (scroll << 6) / 10;
        campD8DrawSprite(inheritedParent, resources[0], 0x22, (f32)0x10f + item->position.x,
                      179.0f + item->position.y + (f32)scroll, item->fadeAmount, item->depth);
        break;
    }
    case 5:
        campD8DrawSprite(inheritedParent, resources[0], 0x20, item->position.x, item->position.y + (f32)(cursor * 35), item->fadeAmount,
                      item->depth);
        break;
    case 6:
        for (i = 0; i < 8; i++) {
            if (datGetFlag(FLG_FUSION_SPELL_FIRST + i + scroll) != 0) {
                s32 rowY;
                u32 color;
                if (cursor == i) {
                    rowY = i * 35;
                    campD8DrawSpriteTinted(inheritedParent, gCampResources[CAMP_RES_ICON01], 0x1f, item->position.x, 1.0f + (item->position.y + (f32)rowY),
                                  item->fadeAmount, 0xff, 0xbe, 0x5f, item->depth);
                } else {
                    rowY = i * 35;
                    campD8DrawSpriteTinted(inheritedParent, gCampResources[CAMP_RES_ICON01], 0x1e, item->position.x, 1.0f + (item->position.y + (f32)rowY),
                                  item->fadeAmount, 0x20, 0x43, 0x78, item->depth);
                }
                color = 0xff - item->fadeAmount;
                sprintf(text, sCampHpNameFormat, gSkillNameTable[0x110 + scroll + i]);
                if (cursor == i) {
                    frFontDrawText((s32)(35.0f + item->position.x), (s32)(8.0f + (9.0f + item->position.y + (f32)rowY) - 3.0f - 2.0f),
                                 item->depth, color | 0xffffff00u, 6, 1, text, FRFONT_ALIGN_UP_30_PERCENT_HEIGHT, 0);
                } else {
                    frFontDrawText((s32)(35.0f + item->position.x), (s32)(8.0f + (9.0f + item->position.y + (f32)rowY) - 3.0f - 2.0f),
                                 item->depth, color | 0xffffff00u, 10, 1, text, FRFONT_ALIGN_UP_30_PERCENT_HEIGHT, 0);
                }
            } else if (cursor == i) {
                campD8DrawSprite(inheritedParent, resources[0], 0x15, 99.0f + item->position.x, 15.0f + item->position.y + (f32)(i * 35),
                              item->fadeAmount, item->depth);
            } else {
                campD8DrawSprite(inheritedParent, resources[0], 0x1c, 99.0f + item->position.x, 15.0f + item->position.y + (f32)(i * 35),
                              item->fadeAmount, item->depth);
            }
        }
        break;
    case 99:
        campD8DrawSprite(inheritedParent, resources[1], 0, item->position.x, item->position.y, item->fadeAmount, item->depth);
        campD8DrawSprite(inheritedParent, resources[1], 0xb, 47.0f + item->position.x - 31.0f, item->position.y, item->fadeAmount,
                      item->depth);
        campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_HELP06], 1, (f32)0x231 + item->position.x - 31.0f,
                      (f32)0x19f + item->position.y - (f32)0x181, item->fadeAmount, item->depth);
        break;
    }
}
#pragma pop

/* Draw the Fusion Spells page records and report whether all have settled. */
// FUN_00156E80
u32 h_campSystemUpdateFusionSpellRecords(GsTransition* items, MaestroBlobNode** resources, s32 scroll,
                 s32 cursor)
{
    s32 i;
    u32 complete = 1;
    for (i = 0; i < 100; i++) {
        GsTransition* item = campMenuItemAt(items, i);
        if (item->enabled != 0) {
            if (h_permixefcStepTransition(item) != 0) {
                h_campSystemDrawFusionSpellRecord(item, resources, i, scroll, cursor);
            }
            if (campMenuItemAt(items, i)->elapsed != campMenuItemAt(items, i)->end) {
                complete = 0;
            }
        }
    }
    return complete;
}

#include "Event/Fcl/fclPublic.h"
#include "Event/Fcl/fclShopTypes.h"

extern s16* datGetRequestSlotValue(s32 index);
extern int sprintf(char* dest, const char* format, ...);

/* Keep the three quest rows and the two reward-icon paths in retail order.
 * Mode 8 retains its branch-specific digit fades, and mode 13 draws blank
 * and earned progress separately.
 * measured: h_campSystemDrawQuestRecord nd 4,904 -> 0 (opt_loop_invariants), nd 99 -> 0 (opt_lifetimes).
 */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
// FUN_00156F80
void h_campSystemDrawQuestRecord(GsTransition* item, MaestroBlobNode** resources, s32 recordIndex, s32 questSlot)
{
    /* Retail passes saved s5 unchanged at 00157140 through 00157160. The
     * draw APIs ignore this context argument. */
    MaestroRenderNode* inheritedParent;
    s32 row;
    s32 width;
    s32 value;
    s32 spriteFrame;
    s16 requiredLevel;
    s16 requiredCount;
    s16 ownedCount;
    u32 textShade;
    const s16* slot;
    char text[256];
    switch (recordIndex) {
    case 0: {
        inheritedParent = campD8MakeSprite(NULL, resources[0], 0x13);
        inheritedParent->depth = item->depth;
        inheritedParent->x = item->position.x;
        inheritedParent->y = item->position.y;
        inheritedParent->alphaCutoff = (u8)item->fadeAmount;
        inheritedParent->angle = -90.0f;
        campD8DrawSpriteNode(inheritedParent, 1);
        campD8FreeSpriteNode(inheritedParent);
        break;
    }
    case 1: {
        inheritedParent = campD8MakeSprite(NULL, resources[0], 0x1b);
        inheritedParent->depth = item->depth;
        inheritedParent->x = item->position.x;
        inheritedParent->y = item->position.y;
        inheritedParent->alphaCutoff = (u8)item->fadeAmount;
        inheritedParent->angle = -90.0f;
        campD8DrawSpriteNode(inheritedParent, 1);
        campD8FreeSpriteNode(inheritedParent);
        break;
    }
    case 2:
        campD8DrawSprite(inheritedParent, resources[0], 0x31, item->position.x, item->position.y, item->fadeAmount, item->depth);
        break;
    case 3:
        campD8DrawSprite(inheritedParent, resources[0], 0x2e, item->position.x, item->position.y, item->fadeAmount, item->depth);
        break;
    case 4:
        campD8DrawSprite(inheritedParent, resources[0], 0x2f, item->position.x, item->position.y, item->fadeAmount, item->depth);
        break;
    case 5:
        campD8DrawSprite(inheritedParent, resources[0], 0x30, item->position.x, item->position.y, item->fadeAmount, item->depth);
        break;
    case 6:
        for (row = 0; row < 3; row++) {
            campD8DrawSprite(inheritedParent, resources[0], 0x36, item->position.x, item->position.y + (f32)(row * 35),
                          item->fadeAmount, item->depth);
            campD8DrawSprite(inheritedParent, resources[0], 0x37, 107.0f + item->position.x - 50.0f,
                          item->position.y + (f32)(row * 35), item->fadeAmount, item->depth);
            campD8DrawSprite(inheritedParent, resources[0], 0x37, 533.0f + item->position.x - 50.0f,
                          item->position.y + (f32)(row * 35), item->fadeAmount, item->depth);
            campD8DrawSprite(inheritedParent, resources[0], 0x0e, 620.0f + item->position.x - 50.0f,
                          item->position.y + (f32)(row * 35) + 1.0f, item->fadeAmount, item->depth);
        }
        break;
    case 7:
        campD8DrawSprite(inheritedParent, resources[0], 0x25, item->position.x, item->position.y + (f32)(questSlot * 0x23),
                      item->fadeAmount, item->depth);
        campD8DrawSprite(inheritedParent, resources[0], 0x26, 108.0f + item->position.x - 51.0f,
                      item->position.y + (f32)(questSlot * 0x23), item->fadeAmount, item->depth);
        campD8DrawSprite(inheritedParent, resources[0], 0x27, 534.0f + item->position.x - 51.0f,
                      item->position.y + (f32)(questSlot * 0x23), item->fadeAmount, item->depth);
        break;
    case 8: {
        u32 rowTextShade = 0xffU - item->fadeAmount;
        row = 0;
        rowTextShade |= 0xffffff00U;
        for (; row < 3; row++) {
            f32 textX = (120.0f + item->position.x) - 60.0f;
            f32 textY = ((102.0f + item->position.y) - 108.0f) + (f32)row * 35.0f - 3.0f;
            slot = datGetRequestSlotValue(row);
            if (slot != NULL) {
                if (questSlot == row) {
                    if (fclShopGetRequestState(*slot) == 2) {
                        campD8DrawSprite(inheritedParent, resources[0], 0xa3, 540.0f + item->position.x - 60.0f,
                                      101.0f + item->position.y + (f32)(row * 35) - 108.0f, item->fadeAmount, item->depth);
                    } else {
                        requiredCount = (s16)fclShopGetRequestEndMonth(*slot);
                        if (requiredCount != 0) {
                            if (requiredCount >= 10) {
                                campD8DrawSpriteTinted(inheritedParent, H_Maestro_GetCampFontSpritePack(1),
                                              requiredCount / 10 + 0xb, 544.0f + item->position.x - 60.0f,
                                              item->position.y + (f32)(row * 35), item->fadeAmount, 0xff, 0xbe, 0x5f,
                                              item->depth);
                            }
                            campD8DrawSpriteTinted(inheritedParent, H_Maestro_GetCampFontSpritePack(1), requiredCount % 10 + 0xb,
                                          16.0f + (544.0f + item->position.x - 60.0f), item->position.y + (f32)(row * 35),
                                          item->fadeAmount, 0xff, 0xbe, 0x5f, item->depth);
                            campD8DrawSpriteTinted(inheritedParent, resources[0], 0x24, (f32)575 + item->position.x - 60.0f,
                                          item->position.y + (f32)(row * 35), item->fadeAmount, 0xff, 0xbe, 0x5f,
                                          item->depth);
                            ownedCount = (s16)fclShopGetRequestEndDay(*slot);
                            if (ownedCount >= 10) {
                                campD8DrawSpriteTinted(inheritedParent, H_Maestro_GetCampFontSpritePack(1), ownedCount / 10 + 0xb,
                                              (f32)586 + item->position.x - 60.0f, item->position.y + (f32)(row * 35),
                                              item->fadeAmount, 0xff, 0xbe, 0x5f, item->depth);
                                campD8DrawSpriteTinted(inheritedParent, H_Maestro_GetCampFontSpritePack(1), ownedCount % 10 + 0xb,
                                              16.0f + ((f32)586 + item->position.x - 60.0f), item->position.y + (f32)(row * 35),
                                              item->fadeAmount, 0xff, 0xbe, 0x5f, item->depth);
                            } else {
                                campD8DrawSpriteTinted(inheritedParent, H_Maestro_GetCampFontSpritePack(1), (ownedCount % 10) + 0xb,
                                              (f32)586 + item->position.x - 60.0f, item->position.y + (f32)(row * 35),
                                              item->fadeAmount, 0xff, 0xbe, 0x5f, item->depth);
                            }
                        } else {
                            campD8DrawSprite(inheritedParent, resources[0], 0xa7, 540.0f + item->position.x - 60.0f,
                                          101.0f + item->position.y + (f32)(row * 35) - 108.0f, item->fadeAmount,
                                          item->depth);
                        }
                    }
                    requiredLevel = fclShopGetRequestSortKey(*slot);
                    if (requiredLevel >= 100) {
                        s32 levelRemainder;
                        campD8DrawSpriteTinted(inheritedParent, H_Maestro_GetCampFontSpritePack(1), requiredLevel / 100 + 0xb,
                                      item->position.x, item->position.y + (f32)(row * 35), item->fadeAmount, 0xff, 0xbe, 0x5f,
                                      item->depth);
                        levelRemainder = requiredLevel % 100;
                        campD8DrawSpriteTinted(inheritedParent, H_Maestro_GetCampFontSpritePack(1), levelRemainder / 10 + 0xb,
                                      16.0f + item->position.x, item->position.y + (f32)(row * 35), item->fadeAmount, 0xff, 0xbe,
                                      0x5f, item->depth);
                        campD8DrawSpriteTinted(inheritedParent, H_Maestro_GetCampFontSpritePack(1), levelRemainder % 10 + 0xb,
                                      32.0f + item->position.x, item->position.y + (f32)(row * 35), item->fadeAmount, 0xff, 0xbe,
                                      0x5f, item->depth);
                    } else if (requiredLevel >= 10) {
                        campD8DrawSpriteTinted(inheritedParent, H_Maestro_GetCampFontSpritePack(1), requiredLevel / 10 + 0xb,
                                      7.0f + item->position.x, item->position.y + (f32)(row * 35), item->fadeAmount, 0xff, 0xbe, 0x5f,
                                      item->depth);
                        campD8DrawSpriteTinted(inheritedParent, H_Maestro_GetCampFontSpritePack(1), requiredLevel % 10 + 0xb,
                                      16.0f + (7.0f + item->position.x), item->position.y + (f32)(row * 35), item->fadeAmount, 0xff,
                                      0xbe, 0x5f, item->depth);
                    } else {
                        campD8DrawSpriteTinted(inheritedParent, H_Maestro_GetCampFontSpritePack(1), requiredLevel + 0xb,
                                      14.0f + item->position.x, item->position.y + (f32)(row * 35), item->fadeAmount, 0xff, 0xbe,
                                      0x5f, item->depth);
                    }
                    {
                        s32 slotId = *slot;
                        datDrawRequestTitle((s32)textX, (s32)(textY - 2.0f), (s32)item->depth,
                                    rowTextShade, 1, 6, slotId);
                    }
                } else {
                    if (fclShopGetRequestState(*slot) == 2) {
                        campD8DrawSprite(inheritedParent, resources[0], 0xa3, 540.0f + item->position.x - 60.0f,
                                      101.0f + item->position.y + (f32)(row * 35) - 108.0f, item->fadeAmount, item->depth);
                    } else {
                        requiredCount = (s16)fclShopGetRequestEndMonth(*slot);
                        if (requiredCount != 0) {
                            if (requiredCount >= 10) {
                                campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2),
                                              requiredCount / 10 + 0xb, 544.0f + item->position.x - 60.0f,
                                              item->position.y + (f32)(row * 35),
                                              (u8)(255.0f - 0.6f * (f32)(s32)(0xffU - item->fadeAmount)), item->depth);
                            }
                            campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), requiredCount % 10 + 0xb,
                                          16.0f + (544.0f + item->position.x - 60.0f), item->position.y + (f32)(row * 35),
                                          (u8)(255.0f - 0.6f * (f32)(s32)(0xffU - item->fadeAmount)), item->depth);
                            campD8DrawSprite(inheritedParent, resources[0], 0x23, (f32)575 + item->position.x - 60.0f,
                                          item->position.y + (f32)(row * 35), item->fadeAmount, item->depth);
                            ownedCount = (s16)fclShopGetRequestEndDay(*slot);
                            if (ownedCount >= 10) {
                                campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), ownedCount / 10 + 0xb,
                                              (f32)586 + item->position.x - 60.0f, item->position.y + (f32)(row * 35),
                                              (u8)(255.0f - 0.6f * (f32)(s32)(0xffU - item->fadeAmount)),
                                              item->depth);
                                campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), ownedCount % 10 + 0xb,
                                              16.0f + ((f32)586 + item->position.x - 60.0f), item->position.y + (f32)(row * 35),
                                              (u8)(255.0f - 0.6f * (f32)(s32)(0xffU - item->fadeAmount)),
                                              item->depth);
                            } else {
                                campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), (ownedCount % 10) + 0xb,
                                              (f32)586 + item->position.x - 60.0f, item->position.y + (f32)(row * 35),
                                              (u8)(255.0f - 0.6f * (f32)(s32)(0xffU - item->fadeAmount)),
                                              item->depth);
                            }
                        } else {
                            campD8DrawSprite(inheritedParent, resources[0], 0xa7, 540.0f + item->position.x - 60.0f,
                                          101.0f + item->position.y + (f32)(row * 35) - 108.0f, item->fadeAmount,
                                          item->depth);
                        }
                    }
                    requiredLevel = fclShopGetRequestSortKey(*slot);
                    if (requiredLevel >= 100) {
                        s32 levelRemainder;
                        campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), requiredLevel / 100 + 0xb,
                                      item->position.x, item->position.y + (f32)(row * 35),
                                      (u8)(255.0f - 0.6f * (f32)(s32)(0xffU - item->fadeAmount)), item->depth);
                        levelRemainder = requiredLevel % 100;
                        campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), levelRemainder / 10 + 0xb,
                                      16.0f + item->position.x, item->position.y + (f32)(row * 35),
                                      (u8)(255.0f - 0.6f * (f32)(s32)(0xffU - item->fadeAmount)), item->depth);
                        campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), levelRemainder % 10 + 0xb,
                                      32.0f + item->position.x, item->position.y + (f32)(row * 35),
                                      (u8)(255.0f - 0.6f * (f32)(s32)(0xffU - item->fadeAmount)), item->depth);
                    } else if (requiredLevel >= 10) {
                        campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), requiredLevel / 10 + 0xb,
                                      7.0f + item->position.x, item->position.y + (f32)(row * 35),
                                      (u8)(255.0f - 0.6f * (f32)(s32)(0xffU - item->fadeAmount)), item->depth);
                        campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), requiredLevel % 10 + 0xb,
                                      16.0f + (7.0f + item->position.x), item->position.y + (f32)(row * 35),
                                      (u8)(255.0f - 0.6f * (f32)(s32)(0xffU - item->fadeAmount)),
                                      item->depth);
                    } else {
                        campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), requiredLevel + 0xb,
                                      14.0f + item->position.x, item->position.y + (f32)(row * 35),
                                      (u8)(255.0f - 0.6f * (f32)(s32)(0xffU - item->fadeAmount)), item->depth);
                    }
                    {
                        s32 slotId = *slot;
                        datDrawRequestTitle((s32)textX, (s32)(textY - 2.0f), (s32)item->depth,
                                     rowTextShade, 1, 10, slotId);
                    }
                }
            } else if (questSlot == row) {
                campD8DrawSprite(inheritedParent, resources[0], 0xa4, 384.0f + item->position.x - 60.0f,
                              (109.0f + item->position.y) - 108.0f + (f32)(row * 35), item->fadeAmount,
                              item->depth);
            } else {
                campD8DrawSprite(inheritedParent, resources[0], 0x1d, 384.0f + item->position.x - 60.0f,
                              (109.0f + item->position.y) - 108.0f + (f32)(row * 35), item->fadeAmount,
                              item->depth);
            }
        }
        break;
    }
    case 9:
        campD8DrawSprite(inheritedParent, resources[0], 0x2d, item->position.x, item->position.y, item->fadeAmount, item->depth);
        break;
    case 10:
        textShade = 0xffU - item->fadeAmount;
        slot = datGetRequestSlotValue(questSlot);
        if (slot != NULL) {
            s32 slotId = *slot;
            datDrawRequestDescription((s32)item->position.x, (s32)(item->position.y - 2.0f - 3.0f), (s32)item->depth,
                        textShade | 0xffffff00U, 1, 10, slotId);
        }
        break;
    case 11:
        campD8DrawSprite(inheritedParent, resources[0], 0x2c, item->position.x, item->position.y, item->fadeAmount, item->depth);
        break;
    case 12:
        campD8DrawSprite(inheritedParent, resources[0], 0x32, item->position.x, item->position.y, item->fadeAmount, item->depth);
        campD8DrawSprite(inheritedParent, resources[0], 0xa0, 424.0f + item->position.x - 59.0f, item->position.y, item->fadeAmount,
                      item->depth);
        break;
    case 13: {
        s32 progress;
        const FclShopReward* reward;
        s16 rewardId;
        s16 rewardCategory;

        textShade = 255 - item->fadeAmount;
        slot = datGetRequestSlotValue(questSlot);
        if (slot == NULL) {
            progress = 0;
            for (row = 0; row < 5; row++) {
                if (progress >= row + 1) {
                    campD8DrawSprite(inheritedParent, resources[0], 0xa1,
                                  item->position.x + 499.0f - 119.0f + (f32)(row * 23), item->position.y + 340.0f - 333.0f,
                                  item->fadeAmount, item->depth);
                } else {
                    campD8DrawSprite(inheritedParent, resources[0], 0xa2,
                                  item->position.x + 499.0f - 119.0f + (f32)(row * 23), item->position.y + 340.0f - 333.0f,
                                  item->fadeAmount, item->depth);
                }
            }
            break;
        } else {
            reward = fclShopGetRequestReward(*slot);
            switch (reward->kind) {
            case 0: {
                switch (datGetItemCategory(reward->value.item.id)) {
                case FCL_SHOP_CAT_ITEM:
                    spriteFrame = 0x1b;
                    campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_ICON01], spriteFrame, item->position.x, item->position.y,
                                  item->fadeAmount, item->depth);
                    rewardCategory = reward->value.item.rankIndex;
                    rewardId = (s16)reward->value.item.id;
                    sprintf(text, sCampHpNameFormat, datGetItemName(rewardId, rewardCategory));
                    width = frFontDrawText((s32)(154.0f + item->position.x - 119.0f), (s32)(2.0f + (9.0f + item->position.y)),
                                         item->depth, textShade | 0xffffff00u, 6, 1, text,
                                         0x11, 0);
                    campD8DrawSprite(inheritedParent, resources[0], 0x33,
                                  6.0f + (154.0f + item->position.x - 119.0f + (f32)width), 7.0f + item->position.y,
                                  item->fadeAmount, item->depth);
                    value = reward->count;
                    if (value >= 10) {
                        campD8DrawSprite(
                            inheritedParent, H_Maestro_GetCampFontSpritePack(1), value / 10 + 0xb,
                            10.0f + (5.0f + (16.0f + (6.0f + (154.0f + item->position.x - 119.0f + (f32)width)))),
                            13.0f + item->position.y - 1.0f, item->fadeAmount, item->depth);
                        campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(1), reward->count % 10 + 0xb,
                                      10.0f + (5.0f + (16.0f + (16.0f + (6.0f + (154.0f + item->position.x -
                                                                                 119.0f + (f32)width))))),
                                      13.0f + item->position.y - 1.0f, item->fadeAmount, item->depth);
                    } else {
                        campD8DrawSprite(
                            inheritedParent, H_Maestro_GetCampFontSpritePack(1), value % 10 + 0xb,
                            10.0f + (5.0f + (16.0f + (6.0f + (154.0f + item->position.x - 119.0f + (f32)width)))),
                            13.0f + item->position.y - 1.0f, item->fadeAmount, item->depth);
                    }
                    break;
                default: {
                    s32 itemCategory;
                    const void* data = datGetItemRecord(reward->value.item.id, &itemCategory);
                    u32 itemType = 0;
                    switch (itemCategory) {
                    case 0:
                        itemType = ((const DatWeaponRecord*)data)->type;
                        break;
                    case 1:
                        itemType = ((const DatArmorRecord*)data)->type;
                        break;
                    case 2:
                        itemType = ((const DatFootwearRecord*)data)->type;
                        break;
                    case 3:
                        itemType = ((const DatAccessoryRecord*)data)->type;
                        break;
                    }
                    spriteFrame = h_campGetEquipmentTypeIconIndex(itemType) * 2 + 1;
                    campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_ICON01], spriteFrame, item->position.x, item->position.y,
                                  item->fadeAmount, item->depth);
                    rewardCategory = reward->value.item.rankIndex;
                    rewardId = (s16)reward->value.item.id;
                    sprintf(text, sCampHpNameFormat, datGetItemName(rewardId, rewardCategory));
                    width = frFontDrawText((s32)(154.0f + item->position.x - 119.0f), (s32)(2.0f + (9.0f + item->position.y)),
                                         item->depth, textShade | 0xffffff00u, 6, 1, text,
                                         0x11, 0);
                    campD8DrawSprite(inheritedParent, resources[0], 0x33,
                                  6.0f + (154.0f + item->position.x - 119.0f + (f32)width), 7.0f + item->position.y,
                                  item->fadeAmount, item->depth);
                    value = reward->count;
                    if (value >= 10) {
                        campD8DrawSprite(
                            inheritedParent, H_Maestro_GetCampFontSpritePack(1), value / 10 + 0xb,
                            10.0f + (5.0f + (16.0f + (6.0f + (154.0f + item->position.x - 119.0f + (f32)width)))),
                            13.0f + item->position.y - 1.0f, item->fadeAmount, item->depth);
                        campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(1), reward->count % 10 + 0xb,
                                      10.0f + (5.0f + (16.0f + (16.0f + (6.0f + (154.0f + item->position.x -
                                                                                 119.0f + (f32)width))))),
                                      13.0f + item->position.y - 1.0f, item->fadeAmount, item->depth);
                    } else {
                        campD8DrawSprite(
                            inheritedParent, H_Maestro_GetCampFontSpritePack(1), value % 10 + 0xb,
                            10.0f + (5.0f + (16.0f + (6.0f + (154.0f + item->position.x - 119.0f + (f32)width)))),
                            13.0f + item->position.y - 1.0f, item->fadeAmount, item->depth);
                    }
                    break;
                }
                }
                break;
            }
            case FCL_REWARD_MONEY: {
                f32 x;
                f32 y;
                value = reward->value.word;
                x = (119.0f + item->position.x) - 119.0f;
                y = (346.0f + item->position.y) - 333.0f;
                sprintf(text, "%7d", value);
                width = fclDrawNumber((s32)x, (s32)y, item->depth, (u8)(255 - item->fadeAmount), 3, text, FCL_NUMBER_GROUP_THOUSANDS);
                campD8DrawSprite(inheritedParent, resources[0], 0x35, 3.0f + (x + (f32)width),
                              340.0f + item->position.y - 333.0f, item->fadeAmount, item->depth);
                break;
            }
            }
            progress = fclShopGetRequestStars(*slot);
        }
        for (row = 0; row < 5; row++) {
            if (progress >= row + 1) {
                campD8DrawSprite(inheritedParent, resources[0], 0xa1,
                              item->position.x + 499.0f - 119.0f + (f32)(row * 23), item->position.y + 340.0f - 333.0f,
                              item->fadeAmount, item->depth);
            } else {
                campD8DrawSprite(inheritedParent, resources[0], 0xa2,
                              item->position.x + 499.0f - 119.0f + (f32)(row * 23), item->position.y + 340.0f - 333.0f,
                              item->fadeAmount, item->depth);
            }
        }
        break;
    }
    case 99:
        campD8DrawSprite(inheritedParent, resources[1], 0, item->position.x, item->position.y, item->fadeAmount, item->depth);
        campD8DrawSprite(inheritedParent, resources[1], 0xa, item->position.x + 47.0f - 31.0f, item->position.y, item->fadeAmount,
                      item->depth);
        campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_HELP06], 1, (f32)0x231 + item->position.x - 31.0f,
                      item->position.y + (f32)0x19f - (f32)0x181, item->fadeAmount, item->depth);
    default:
        break;
    }
}
#pragma pop

/* Draw the Quest page records and report whether all have settled. */
// FUN_00159900
u32 h_campSystemUpdateQuestRecords(GsTransition* items, MaestroBlobNode** resources, s32 count)
{
    s32 i;
    u32 complete = 1;
    for (i = 0; i < 100; i++) {
        GsTransition* item = campMenuItemAt(items, i);
        if (item->enabled != 0) {
            if (h_permixefcStepTransition(item) != 0) {
                h_campSystemDrawQuestRecord(item, resources, i, count);
            }
            if (campMenuItemAt(items, i)->elapsed != campMenuItemAt(items, i)->end) {
                complete = 0;
            }
        }
    }
    return complete;
}



extern u8* comuGetLinkShortName(s32 socialLink);
extern u32 clndIsHolidayOrSundayAt(s16 daysSinceApr5);
extern char* strcpy(char* dest, const char* source);
extern char* strcat(char* dest, const char* source);
static const char* sCampCalendarMeetPrefix = "Go out w/";

/* measured: scoped invariants and lifetimes retain the calendar row and sprite
 * temporaries across calls (neither nd 435; invariants only 71; both 0). */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
// FUN_001599F0
void h_campSystemDrawCalendarRecord(GsTransition* item, MaestroBlobNode** resources, s32 recordIndex, s32 calendarMonth, s32 calendarDay)
{
    /* The sprite routines ignore the parent, which retail leaves in s5 (00159ac0). */
    MaestroRenderNode* parent;
    s32 i;
    char text[0x100];

    switch (recordIndex) {
    case 0: {
        parent = campD8MakeSprite(NULL, resources[0], 0x10);
        parent->depth = item->depth;
        parent->x = item->position.x;
        parent->y = item->position.y;
        parent->alphaCutoff = item->fadeAmount;
        parent->angle = -90.0f;
        campD8DrawSpriteNode(parent, 1);
        campD8FreeSpriteNode(parent);
        break;
    }
    case 1:
        campD8DrawSprite(parent, resources[0], 0x1a, item->position.x, item->position.y, item->fadeAmount, item->depth);
        break;
    case 2:
        campD8DrawSprite(parent, resources[0], 0x2a, item->position.x, item->position.y, item->fadeAmount, item->depth);
        campD8DrawSprite(parent, resources[0], 0x2a, item->position.x, item->position.y + 28.0f, item->fadeAmount, item->depth);
        campD8DrawSprite(parent, resources[0], 0x2a, item->position.x, item->position.y + 56.0f, item->fadeAmount, item->depth);
        campD8DrawSprite(parent, resources[0], 0x2a, item->position.x, item->position.y + 84.0f, item->fadeAmount, item->depth);
        campD8DrawSprite(parent, resources[0], 0x2a, item->position.x, item->position.y + 112.0f, item->fadeAmount, item->depth);
        break;
    case 3:
        campD8DrawSprite(parent, resources[0], 0x39, (f32)0x116 + item->position.x - 36.0f, item->position.y + (f32)0x57 - 98.0f,
                      item->fadeAmount, item->depth);
        if (calendarMonth >= 10) {
            campD8DrawSprite(parent, H_Maestro_GetCampFontSpritePack(1), calendarMonth / 10 + 0xb, item->position.x, item->position.y, item->fadeAmount,
                          item->depth);
            campD8DrawSprite(parent, H_Maestro_GetCampFontSpritePack(1), calendarMonth % 10 + 0xb, item->position.x + 16.0f, item->position.y,
                          item->fadeAmount, item->depth);
        } else {
            campD8DrawSprite(parent, H_Maestro_GetCampFontSpritePack(1), calendarMonth + 0xb, item->position.x + 16.0f, item->position.y, item->fadeAmount,
                          item->depth);
        }
        campD8DrawSprite(parent, resources[0], 0x44, 10.0f + (60.0f + item->position.x - 36.0f), item->position.y + (f32)0x60 - 98.0f,
                      item->fadeAmount, item->depth);
        if (calendarDay >= 10) {
            campD8DrawSprite(parent, H_Maestro_GetCampFontSpritePack(1), calendarDay / 10 + 0xb, (f32)0x58 + item->position.x - 36.0f,
                          item->position.y, item->fadeAmount, item->depth);
            campD8DrawSprite(parent, H_Maestro_GetCampFontSpritePack(1), calendarDay % 10 + 0xb,
                          item->position.x + (f32)0x58 - 36.0f + 16.0f, item->position.y, item->fadeAmount, item->depth);
        } else {
            campD8DrawSprite(parent, H_Maestro_GetCampFontSpritePack(1), calendarDay + 0xb, (f32)0x58 + item->position.x - 36.0f, item->position.y,
                          item->fadeAmount, item->depth);
        }
        campD8DrawSprite(parent, resources[0], 0x42, (f32)0x93 + item->position.x - 36.0f - 18.0f,
                      item->position.y + (f32)0x60 - 98.0f, item->fadeAmount, item->depth);
        {
            s32 weekday = clndGetWeekDay(clndGetDaysSinceStartFromDate(calendarMonth, calendarDay));
            s32 spriteType;
            /* Valid calendar dates yield [0, 6]; retail has no default sprite (0015a040-0015a120). */
            switch (weekday) {
            case CALENDAR_DAY_SUNDAY: spriteType = 0x41; break;
            case CALENDAR_DAY_MONDAY: spriteType = 0x3b; break;
            case CALENDAR_DAY_TUESDAY: spriteType = 0x3c; break;
            case CALENDAR_DAY_WEDNESDAY: spriteType = 0x3d; break;
            case CALENDAR_DAY_THURSDAY: spriteType = 0x3e; break;
            case CALENDAR_DAY_FRIDAY: spriteType = 0x3f; break;
            case CALENDAR_DAY_SATURDAY: spriteType = 0x40; break;
            }
            campD8DrawSprite(parent, resources[0], spriteType, (f32)0x9e + item->position.x - 36.0f - 18.0f,
                          item->position.y + (f32)0x60 - 98.0f, item->fadeAmount, item->depth);
            campD8DrawSprite(parent, resources[0], 0x43, 2.0f + (180.0f + item->position.x - 36.0f) - 18.0f, item->position.y + (f32)0x60 - 98.0f,
                          item->fadeAmount, item->depth);
        }
        break;
    case 4: {
        u32 alpha = 255 - item->fadeAmount;
        s32 j;
        s32 row;
        row = 0;
        j = 0;
        alpha |= 0xffffff00u;
        for (; j < 9999; j++) {
            s32 available = false;
            DatSocialLinkAvailability* event = gDatSocialLinkAvailability;
            event += j;
            if (event->first == 0) {
                break;
            }
            if (calendarMonth != event->first || calendarDay != event->second) {
                continue;
            }
            if (event->flag == 0) {
                available = true;
            } else if (datGetFlag(event->flag) != 0) {
                available = true;
            }
            event = gDatSocialLinkAvailability;
            event += j;
            if (event->first == 3 && event->type == 0x13) {
                available = true;
            }
            if (available) {
                sprintf(text, sCampHpNameFormat, gDatCalendarEventNames[event->type]->text);
                frFontDrawText((s32)item->position.x, (s32)(2.0f + (item->position.y + (f32)(row * 28))),
                             0.0f, alpha, 10, 1, text, FRFONT_ALIGN_UP_30_PERCENT_HEIGHT, 0);
                row++;
            }
        }
        for (j = 0; j < 0x100; j++) {
            const DatSocialLinkDate* event = datGetSocialLinkDate(j);
            if (event->month == 0) {
                break;
            }
            if (event->month == calendarMonth && event->day == calendarDay) {
                const char* linkName;
                strcpy(text, sCampCalendarMeetPrefix);
                linkName = (const char*)comuGetLinkShortName(event->linkId);
                strcat(text, linkName);
                frFontDrawText((s32)item->position.x, (s32)(2.0f + (item->position.y + (f32)(row * 28))),
                             0.0f, alpha, 10, 1, text, FRFONT_ALIGN_UP_30_PERCENT_HEIGHT, 0);
                row++;
            }
        }
        break;
    }
    case 5:
        campD8DrawSprite(parent, resources[0], 0x4a, item->position.x, item->position.y, item->fadeAmount, item->depth);
        campD8DrawSprite(parent, resources[0], 0x4b, (f32)0x23e + item->position.x - (f32)0x145, item->position.y, item->fadeAmount,
                      item->depth);
        break;
    case 6: {
        f32 monthX;
        f32 monthY;
        s32 monthFrame;
        if (calendarMonth < 4) {
            sprintf(text, "2010");
        } else {
            sprintf(text, "2009");
        }
        {
            f32 digitX = 65.0f + item->position.x;
            f32 digitY = item->position.y;
            for (i = 0; i < 4; i++) {
                s32 digit = -1;
                /* Retail forms the indexed character address before looking at its value. */
                const char* cell = &text[i];
                if (*cell == '0') digit = 0;
                if (*cell == '1') digit = 1;
                if (*cell == '2') digit = 2;
                if (*cell == '3') digit = 3;
                if (*cell == '4') digit = 4;
                if (*cell == '5') digit = 5;
                if (*cell == '6') digit = 6;
                if (*cell == '7') digit = 7;
                if (*cell == '8') digit = 8;
                if (*cell == '9') digit = 9;
                if (digit != -1) {
                    campD8DrawSpriteTinted(parent, resources[0], digit + 0x7c, digitX, digitY - 1.0f,
                                  item->fadeAmount, 0xdc, 0xf3, 0xff, item->depth);
                }
                digitX += 17.0f;
            }
        }
        campD8DrawSprite(parent, resources[0], 0x4c, 40.0f + item->position.x,
                      49.0f + item->position.y - 51.0f - 1.0f, item->fadeAmount, item->depth);
        if (calendarMonth >= 10) {
            monthX = item->position.x;
            monthY = item->position.y - 1.0f;
            monthFrame = calendarMonth / 10 + 0x7c;
            campD8DrawSprite(parent, resources[0], monthFrame, monthX, monthY, item->fadeAmount, item->depth);
            campD8DrawSprite(parent, resources[0], calendarMonth % 10 + 0x7c, 17.0f + monthX, monthY, item->fadeAmount, item->depth);
        } else {
            monthX = 17.0f + item->position.x;
            monthY = item->position.y - 1.0f;
            monthFrame = calendarMonth % 10 + 0x7c;
            campD8DrawSprite(parent, resources[0], monthFrame, monthX, monthY, item->fadeAmount, item->depth);
        }
        break;
    }
    case 7:
        campD8DrawSprite(parent, resources[0], 0x55, item->position.x, item->position.y, item->fadeAmount, item->depth);
        break;
    case 8:
        campD8DrawSprite(parent, resources[0], 0x54, item->position.x, item->position.y, item->fadeAmount, item->depth);
        break;
    case 9:
        campD8DrawSprite(parent, resources[0], 0x4e, item->position.x, item->position.y, item->fadeAmount, item->depth);
        break;
    case 10:
        campD8DrawSprite(parent, resources[0], 0x4f, item->position.x, item->position.y, item->fadeAmount, item->depth);
        break;
    case 11:
        campD8DrawSprite(parent, resources[0], 0x50, item->position.x, item->position.y, item->fadeAmount, item->depth);
        break;
    case 12:
        campD8DrawSprite(parent, resources[0], 0x51, item->position.x, item->position.y, item->fadeAmount, item->depth);
        break;
    case 13:
        campD8DrawSprite(parent, resources[0], 0x52, item->position.x, item->position.y, item->fadeAmount, item->depth);
        break;
    case 14:
        campD8DrawSprite(parent, resources[0], 0x53, item->position.x, item->position.y, item->fadeAmount, item->depth);
        break;
    case 15:
        for (i = 0; i < 6; i++) {
            campD8DrawSprite(parent, resources[0], 0x56, item->position.x, item->position.y + (f32)(i * 0x2c), item->fadeAmount,
                          item->depth);
            campD8DrawSprite(parent, resources[0], 0x56, item->position.x + (f32)0x265 - 326.0f, item->position.y + (f32)(i * 0x2c),
                          item->fadeAmount, item->depth);
        }
        for (i = 1; i < 0x2b; i++) {
            campD8DrawSprite(parent, resources[0], 0x58,
                          item->position.x + (f32)(((i - 1) % 7) * 0x29) + (f32)0x147 - 326.0f,
                          item->position.y + (f32)(((i - 1) / 7) * 0x2c) + 103.0f - 102.0f, item->fadeAmount, item->depth);
        }
        break;
    case 16: {
        s32 first = clndGetWeekDay(clndGetDaysSinceStartFromDate(calendarMonth, 1));
        const s16* days;
        i = 1;
        /* Month is one-based. */
        days = gNumOfDaysInMonths + calendarMonth;
        for (; i < days[-1] + 2; i++) {
            s32 cell = first + i - 1;
            f32 x = item->position.x + (f32)((cell % 7) * 41);
            f32 y = item->position.y + (f32)((cell / 7) * 44);
            if (i == days[-1] + 1) {
                campD8DrawSprite(parent, resources[0], 0x56, x - 1.0f, y - 1.0f, item->fadeAmount, item->depth);
            } else {
                campD8DrawSprite(parent, resources[0], 0x59, x, y, item->fadeAmount, item->depth);
            }
        }
        break;
    }
    case 17:
        if (calendarMonth == clndGetCurrentMonth()) {
            s32 first = clndGetWeekDay(clndGetDaysSinceStartFromDate(calendarMonth, 1));
            s32 cell = first + clndGetCurrentDay() - 1;
            campD8DrawSprite(parent, resources[0], 0x5a, item->position.x + (f32)((cell % 7) * 41),
                          item->position.y + (f32)((cell / 7) * 44), item->fadeAmount, item->depth);
        }
        break;
    case 18: {
        s32 first = clndGetWeekDay(clndGetDaysSinceStartFromDate(calendarMonth, 1));
        s32 cell = first + calendarDay - 1;
        campD8DrawSprite(parent, resources[0], 0x49, item->position.x + (f32)((cell % 7) * 41),
                      item->position.y + (f32)((cell / 7) * 44), item->fadeAmount, item->depth);
        break;
    }
    case 19: {
        s32 first = clndGetWeekDay(clndGetDaysSinceStartFromDate(calendarMonth, 1));
        const s16* days;
        i = 1;
        /* Month is one-based. */
        days = gNumOfDaysInMonths + calendarMonth;
        for (; i < days[-1] + 1; i++) {
            s32 cell = first + i - 1;
            f32 x = item->position.x + (f32)((cell % 7) * 41);
            f32 y = item->position.y + (f32)((cell / 7) * 44);
            s32 red;
            s32 green;
            s32 blue;
            if (clndGetWeekDay(clndGetDaysSinceStartFromDate(calendarMonth, i)) == CALENDAR_DAY_SUNDAY) {
                red = 148;
                green = 69;
                blue = 93;
                if (calendarDay == i) {
                    red += 100;
                    green += 100;
                    blue += 100;
                }
            } else if (clndIsHolidayOrSundayAt(clndGetDaysSinceStartFromDate(calendarMonth, i)) != 0) {
                red = 148;
                green = 69;
                blue = 93;
                if (calendarDay == i) {
                    red += 100;
                    green += 100;
                    blue += 100;
                }
            } else if (clndGetWeekDay(clndGetDaysSinceStartFromDate(calendarMonth, i)) == CALENDAR_DAY_SATURDAY) {
                red = 64;
                green = 110;
                blue = 255;
                if (calendarDay == i) {
                    red += 90;
                    green += 90;
                    blue += 100;
                }
            } else {
                red = 104;
                green = 113;
                blue = 119;
                if (calendarDay == i) {
                    red += 120;
                    green += 120;
                    blue += 120;
                }
            }
            if (red > 255) {
                red = 255;
            }
            if (green > 255) {
                green = 255;
            }
            if (blue > 255) {
                blue = 255;
            }
            if (i >= 10) {
                campD8DrawSpriteTinted(parent, resources[0], i / 10 + 0x5b, x, y,
                              item->fadeAmount, red, green, blue, item->depth);
                campD8DrawSpriteTinted(parent, resources[0], i % 10 + 0x5b, 16.0f + x, y,
                              item->fadeAmount, red, green, blue, item->depth);
            } else {
                campD8DrawSpriteTinted(parent, resources[0], i + 0x5b, 16.0f + x, y,
                              item->fadeAmount, red, green, blue, item->depth);
            }
        }
        break;
    }
    case 20: {
        s32 first = clndGetWeekDay(clndGetDaysSinceStartFromDate(calendarMonth, 1));
        const s16* days;
        i = 1;
        /* Month is one-based. */
        days = gNumOfDaysInMonths + calendarMonth;
        for (; i < days[-1] + 1; i++) {
            s32 cell = first + i - 1;
            f32 x = item->position.x + (f32)((cell % 7) * 41);
            f32 y = item->position.y + (f32)((cell / 7) * 44);
            if (clndGetMoonPhase(clndGetDaysSinceStartFromDate(calendarMonth, i)) == 0x1d) {
                campD8DrawSprite(parent, resources[0], 0x48, x, y, item->fadeAmount, item->depth);
            } else if (clndGetMoonPhase(clndGetDaysSinceStartFromDate(calendarMonth, i)) == 6) {
                campD8DrawSprite(parent, resources[0], 0x46, x, y, item->fadeAmount, item->depth);
            } else if (clndGetMoonPhase(clndGetDaysSinceStartFromDate(calendarMonth, i)) == 0x0e) {
                campD8DrawSprite(parent, resources[0], 0x45, x, y, item->fadeAmount, item->depth);
            } else if (clndGetMoonPhase(clndGetDaysSinceStartFromDate(calendarMonth, i)) == 0x16) {
                campD8DrawSprite(parent, resources[0], 0x47, x, y, item->fadeAmount, item->depth);
            }
        }
        break;
    }
    case 99:
        campD8DrawSprite(parent, resources[1], 0, item->position.x, item->position.y, item->fadeAmount, item->depth);
        campD8DrawSprite(parent, resources[1], 9, (f32)0x2f + item->position.x - (f32)0x1f, item->position.y, item->fadeAmount,
                      item->depth);
        campD8DrawSprite(parent, gCampResources[CAMP_RES_HELP06], 1, (f32)0x231 + item->position.x - (f32)0x1f,
                      item->position.y + (f32)0x19f - (f32)0x181, item->fadeAmount, item->depth);
        break;
    default:
        if (recordIndex >= 21) {
            if (recordIndex < 53) {
                campD8DrawSprite(parent, resources[0], 0x57, item->position.x, item->position.y, item->fadeAmount, item->depth);
            }
        }
        break;
    }
}
#pragma pop

#undef campDrawEquipmentDetailListAlt
#undef h_campBuildEquipmentList
#define CAMP_MENU_ENTRY_COUNT 100

/* Item-list work used by h_campSkillUseSelectedOnTarget/h_campSkillBuildEntryPool/h_campSkillDrawList. */
#define CAMP_LIST_CONST_PTR(address) ((const char *)(uintptr_t)(address))

/* Camp draw/animation work used by h_campSkillCloseListRecords..h_campSkillUpdateSkillDrawTask. */
typedef struct CampSkillEntry
{
    s32 skillId;
    u32 personaId;
    u32 personaIndex;
    s32 spCost;
    s32 hpCost;
} CampSkillEntry;

/* h_campSkillBuildEntryPool sorts this range first. The end is exclusive. */
typedef enum CampSupportSkillRange
{
    SKILL_CAMP_SORT_PRIORITY_FIRST = 0xc0,
    SKILL_CAMP_SORT_PRIORITY_END = 0x100,
} CampSupportSkillRange;

typedef struct CampSkillEntryPool
{
    u8 pad_00[0x0c];
    CampSkillEntry items[100];
    s32 itemCount;
    s32 selectedItem;
    s32 firstVisibleItem;
    u8 pad_7e8[8];
} CampSkillEntryPool;

typedef struct CampSystemDrawWork
{
    u32 state;
    u8 pad_04[8];
    s32 frame;
    u8 pad_10[8];
    s32 cursor;
    MaestroBlobNode* archives[3];
    CampSkillEntryPool* entryPool;
    u16 selectedKind;
    u16 pad_2e;
    HCdvd* cdvd;
    u32 pad_34;
    GsTransition* records;
    s32 partyIds[4];
    s32 partyCount;
} CampSystemDrawWork;
/* Record i of the skill screen's draw records: the settle checks re-form the address through this accessor after the draw callback, as
 * campMenuItemAt does for the menu items (retail adds the base before the scaled index, docs/matching-levers.md E.5). */
static inline GsTransition* campDrawRecordAt(GsTransition* records, s32 index)
{
    return &records[index];
}
typedef char CampSkillEntryPoolSizeCheck[sizeof(CampSkillEntryPool) == 0x7f0 ? 1 : -1];
typedef struct CampDrawSprite { u8 bytes[0x30]; } CampDrawSprite;
typedef char CampDrawWorkSizeCheck[(sizeof(CampSystemDrawWork) == 0x50) ? 1 : -1];
/* Skill cost / type lookups of g_data_2.c (y_stparts.c declares the same u16 view): h_campSkillBuildEntryPool passes persona skill ids. */

/* Retail globals shared by these translated slices. */

/* Explicit unresolved retail API declarations. */
/* campD8DrawSpriteFaded's value-glyph entry point uses the integer style and alpha
 * arguments after the first three integer parameters. */

void *h_campSystemUpdateConfigMenuDrawTask(KwlnTask *task);
void h_campSkillDrawBanner(CampPair position, f32 drawContext, s32 alpha);


/* Draw the Calendar page records and report whether all have settled. */
// FUN_0015B330
u32 h_campSystemUpdateCalendarRecords(GsTransition* entries, MaestroBlobNode** resources, s32 month, s32 day)
{
    GsTransition *menuEntries = entries;
    s32 index;
    u32 allReady = 1;

    for (index = 0; index < CAMP_MENU_ENTRY_COUNT; index++) {
        GsTransition *entry = campMenuItemAt(menuEntries, index);
        if (entry->enabled != 0) {
            if (h_permixefcStepTransition(entry) != 0) {
                h_campSystemDrawCalendarRecord(entry, resources, index, month, day);
            }
            if (campMenuItemAt(menuEntries, index)->elapsed != campMenuItemAt(menuEntries, index)->end) {
                allReady = 0;
            }
        }
    }
    return allReady;
}

/* measured: loop-invariant hoisting closes nd 6 -> 0 at 4,140 produced bytes. */
#pragma push
#pragma opt_loop_invariants on
/* Update of the camp Config menu task: loads its archive and textures, handles the seven option rows (direction press
 * / repeat, rumble test pattern), applies the chosen settings and animates the menu. */
// FUN_0015B430
void* h_campSystemUpdateConfigMenuDrawTask(KwlnTask* task)
{
    CampSystemMenuWork* work = task->workData;
    s32 status;
    s32 index;
    u32 fileSize;
    u32 ready;
    CampPair target;
    CampPair headingIn;
    CampPair rightPanelOut;
    CampPair leftPanelOut;
    CampPair introOut;
    CampPair headingOut;
    CampPair hintIn;
    CampPair rightPanelIn;
    CampPair leftPanelIn;
    CampPair introIn;
    u32 color = (work->optionsFadeStep * 0xff) / 10;

    color |= 0x72b5ff00u;
    H_Maestro_DrawFilledRect(100.0f, color, 0.0f, 20.0f, 640, 410);
    switch (work->state) {
    case CAMP_SYSTEM_REQUEST:
        if (gCampSpriteSetupTask == NULL) {
            status = -1;
        } else {
            CampSpriteSetupWork* setup = gCampSpriteSetupTask->workData;
            if (setup->state == CAMP_SPRITE_SETUP_READY) {
                status = 1;
            } else {
                status = 0;
            }
        }
        if (status != 1) {
            return KWLNTASK_CONTINUE;
        }
        status = datGetScenarioMode();
        if (status != 0) {
            work->textureRequest = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, "camp/status/AGS_i_camp_hum_blue_03.tmx", NULL, 0, NULL, NULL, 0, NULL, NULL, NULL,
                                                 "_h_camp_system.c", 0xef9);
        } else {
            work->textureRequest = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, "camp/status/i_camp_hum_blue.tmx", NULL, 0, NULL, NULL, 0, NULL, NULL, NULL,
                                                 "_h_camp_system.c", 0xefb);
        }
        work->transitions = h_permixefcAllocTransitions(10);
        work->entries = h_permixefcAllocTransitions(100);
        work->disc[CAMP_SYSTEM_DISC_MIXRAID_HELP] = H_Cdvd_Request("camp/datMixraidHelp.bmd", 0);
        work->disc[CAMP_SYSTEM_DISC_QUEST_MESSAGES] = H_Cdvd_Request("facility/msg_quest.bmd", 0);
        work->disc[CAMP_SYSTEM_DISC_DRAW] = H_Cdvd_Request("camp/camp_sys.pak", 1);
        work->state = CAMP_SYSTEM_WAIT_DISC;
        break;
    case CAMP_SYSTEM_WAIT_DISC:
        if (work->texture == NULL) {
            work->texture = hsfdAsyncTakeResult(work->textureRequest, &ready, NULL);
            if (ready == 0) {
                work->texture = NULL;
                return KWLNTASK_CONTINUE;
            }
        }
        if (H_Cdvd_IsFileLoaded(work->disc[CAMP_SYSTEM_DISC_MIXRAID_HELP]) != 0 &&
            H_Cdvd_IsFileLoaded(work->disc[CAMP_SYSTEM_DISC_QUEST_MESSAGES]) != 0 &&
            H_Cdvd_IsFileLoaded(work->disc[CAMP_SYSTEM_DISC_DRAW]) != 0) {
            nmMesWindowInstallHandle(NM_HANDLE_MIXRAID_HELP, work->disc[CAMP_SYSTEM_DISC_MIXRAID_HELP]->request.fileMemory);
            nmMesWindowInstallHandle(NM_HANDLE_QUEST_MESSAGES, work->disc[CAMP_SYSTEM_DISC_QUEST_MESSAGES]->request.fileMemory);
            work->drawResources[0] =
                campD8LoadSpritePackFromMemory(H_Cdvd_ArchiveGetFile(work->disc[CAMP_SYSTEM_DISC_DRAW], 0, &fileSize));
            work->drawResources[1] =
                campD8LoadSpritePackFromMemory(H_Cdvd_ArchiveGetFile(work->disc[CAMP_SYSTEM_DISC_DRAW], 1, &fileSize));
            work->state = CAMP_SYSTEM_WAIT_MAESTRO;
        }
        break;
    case CAMP_SYSTEM_WAIT_MAESTRO:
        if (campD8IsSpritePackLoaded(&work->drawResources[0]->state) != 0 &&
            campD8IsSpritePackLoaded(&work->drawResources[1]->state) != 0) {
            work->state = CAMP_SYSTEM_ENTER_CONFIG;
        }
        break;
    case CAMP_SYSTEM_ENTER_CONFIG:
        work->configRow = 0;
        target.x = 21.0f;
        target.y = 215.0f;
        headingIn = target;
        headingIn.y -= 600.0f;
        h_permixefcStartTransition(&work->entries[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, headingIn, target, 0, 0, 100.0f, 0, 10);
        target.x = 51.0f;
        target.y = 262.0f;
        introIn = target;
        introIn.y -= 600.0f;
        h_permixefcStartTransition(&work->entries[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, introIn, target, 0, 0, 100.0f, 0, 10);
        target.x = 87.0f;
        target.y = 92.0f;
        h_permixefcStartTransition(&work->entries[2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, target, target, 0, 0, 100.0f, 0, 10);
        target.x = 87.0f;
        target.y = 92.0f;
        leftPanelIn = target;
        leftPanelIn.y -= 600.0f;
        h_permixefcStartTransition(&work->entries[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, leftPanelIn, target, 0, 0, 100.0f, 0, 10);
        target.x = 388.0f;
        target.y = 92.0f;
        h_permixefcStartTransition(&work->entries[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, target, target, 0, 0, 100.0f, 0, 10);
        target.x = 388.0f;
        target.y = 92.0f;
        rightPanelIn = target;
        rightPanelIn.y -= 600.0f;
        h_permixefcStartTransition(&work->entries[5], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, rightPanelIn, target, 0, 0, 100.0f, 0, 10);
        target.x = 95.0f;
        target.y = 93.0f;
        hintIn = target;
        hintIn.x += 200.0f;
        h_permixefcStartTransition(&work->entries[6], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, hintIn, target, 0, 0, 100.0f, 0, 10);
        for (index = 0; index < FLG_OPT_COUNT; index = index + 1) {
            work->optionValues[index] = datGetFlag(index + FLG_OPT_FIRST);
        }
        target.x = 392.0f;
        target.y = 385.0f;
        h_permixefcStartTransition(&work->entries[99], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, target, target, 0, 0, 100.0f, 0, 10);
        work->entriesReady = 0;
        work->state = CAMP_SYSTEM_WAIT_CONFIG;
        break;
    case CAMP_SYSTEM_WAIT_CONFIG:
        work->state = CAMP_SYSTEM_CONFIG;
        {
            s32 selected = work->configRow;
            GsTransition* entries = work->entries;
            s32 row;
            for (row = 0; row < CAMP_MENU_ENTRY_COUNT; row++) {
                GsTransition* item = &entries[row];
                if (item->enabled != 0) {
                    if (h_permixefcStepTransition(item) != 0) {
                        h_campSystemDrawConfigRecord(item, work->drawResources, row, selected, work->optionValues);
                    }
                }
            }
        }
        break;
    case CAMP_SYSTEM_CONFIG:
        if (++work->optionsFadeStep > 10) {
            work->optionsFadeStep = 10;
        }
        if (work->entriesReady != 0) {
            if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) != 0) {
                if (work->configRow == CAMP_CONFIG_ROW_CONFIRM) {
                    H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
                    for (index = 0; index < FLG_OPT_COUNT; index = index + 1) {
                        if (index == 2) {
                            if (work->optionValues[1] == 0) {
                                datSetFlag(index + FLG_OPT_FIRST, 0);
                            } else {
                                datSetFlag(index + FLG_OPT_FIRST, work->optionValues[index]);
                            }
                        } else {
                            datSetFlag(index + FLG_OPT_FIRST, work->optionValues[index]);
                        }
                    }
                    if (datGetFlag(FLG_OPT_VIBRATION) == 0) {
                        H_Pad_StopRumble();
                    }
                    gCampKeepOptionFlags = 1;
                    work->state = CAMP_SYSTEM_LEAVE_CONFIG;
                }
            } else {
                if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) != 0) {
                    H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
                    work->state = CAMP_SYSTEM_LEAVE_CONFIG;
                } else {
                    if (campDirectionRepeat(HPAD_BTN_UP)) {
                        if (work->configRow != 0) {
                            H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                            work->configRow = work->configRow - 1;
                        } else {
                            if (campDirectionFirstPress(HPAD_BTN_UP)) {
                                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                                work->configRow = CAMP_CONFIG_ROW_CONFIRM;
                            }
                        }
                    } else if (campDirectionRepeat(HPAD_BTN_DOWN)) {
                        if (work->configRow != CAMP_CONFIG_ROW_CONFIRM) {
                            H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                            work->configRow++;
                        } else if (campDirectionFirstPress(HPAD_BTN_DOWN)) {
                            H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                            work->configRow = 0;
                        }
                    } else if (campDirectionFirstPress(HPAD_BTN_RIGHT)) {
                        if (work->configRow != CAMP_CONFIG_ROW_CONFIRM && work->optionValues[work->configRow] != 0) {
                            H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_PAGE);
                            work->optionValues[work->configRow] = 0;
                        }
                    } else if (campDirectionFirstPress(HPAD_BTN_LEFT)) {
                        if (work->configRow != CAMP_CONFIG_ROW_CONFIRM) {
                            if (work->optionValues[work->configRow] == 0) {
                                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_PAGE);
                            }
                            if (work->configRow == 0 && work->optionValues[0] == 0) {
                                H_Pad_StartRumblePattern(10, 0x96, 10, 0);
                            }
                            work->optionValues[work->configRow] = 1;
                        }
                    }
                }
            }
        }
        {
            s32 selected = work->configRow;
            GsTransition* entries = work->entries;
            s32 row;
            u32 allReady = 1;
            for (row = 0; row < CAMP_MENU_ENTRY_COUNT; row++) {
                GsTransition* item = &entries[row];
                if (item->enabled != 0) {
                    if (h_permixefcStepTransition(item) != 0) {
                        h_campSystemDrawConfigRecord(item, work->drawResources, row, selected, work->optionValues);
                    }
                    if (campMenuItemAt(entries, row)->elapsed != campMenuItemAt(entries, row)->end) {
                        allReady = 0;
                    }
                }
            }
            work->entriesReady = allReady;
        }
        break;
    case CAMP_SYSTEM_LEAVE_CONFIG:
        {
            s32 selected = work->configRow;
            GsTransition* entries = work->entries;
            s32 row;
            for (row = 0; row < CAMP_MENU_ENTRY_COUNT; row++) {
                GsTransition* item = &entries[row];
                if (item->enabled != 0) {
                    if (h_permixefcStepTransition(item) != 0) {
                        h_campSystemDrawConfigRecord(item, work->drawResources, row, selected, work->optionValues);
                    }
                }
            }
        }
        target.x = 21.0f;
        target.y = 215.0f;
        headingOut = target;
        target.y += 600.0f;
        h_permixefcStartTransition(&work->entries[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, headingOut, target, 0, 0, 100.0f, 0, 10);
        target.x = 51.0f;
        target.y = 262.0f;
        introOut = target;
        target.y += 600.0f;
        h_permixefcStartTransition(&work->entries[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, introOut, target, 0, 0, 100.0f, 0, 10);
        target.x = 87.0f;
        target.y = 92.0f;
        h_permixefcStartTransition(&work->entries[2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0,
                      0, 100.0f, 0, 10);
        target.x = 87.0f;
        target.y = 92.0f;
        leftPanelOut = target;
        target.y += 600.0f;
        h_permixefcStartTransition(&work->entries[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, leftPanelOut, target, 0, 0, 100.0f, 0, 10);
        target.x = 388.0f;
        target.y = 92.0f;
        h_permixefcStartTransition(&work->entries[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target,
                      0, 0, 100.0f, 0, 10);
        target.x = 388.0f;
        target.y = 92.0f;
        rightPanelOut = target;
        target.y += 600.0f;
        h_permixefcStartTransition(&work->entries[5], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, rightPanelOut, target, 0, 0, 100.0f, 0, 10);
        target.x = 95.0f;
        target.y = 93.0f;
        h_permixefcStartTransition(&work->entries[6], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0,
                      0, 100.0f, 0, 10);
        work->state = CAMP_SYSTEM_WAIT_LEAVE_CONFIG;
        target.x = 392.0f;
        target.y = 385.0f;
        h_permixefcStartTransition(&work->entries[99], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, target, target, 0, 0, 100.0f, 0, 10);
        break;
    case CAMP_SYSTEM_WAIT_LEAVE_CONFIG:
        if (--work->optionsFadeStep < 0) {
            work->optionsFadeStep = 0;
        }
        {
            s32 selected = work->configRow;
            GsTransition* entries = work->entries;
            s32 row;
            u32 allReady = 1;
            for (row = 0; row < CAMP_MENU_ENTRY_COUNT; row++) {
                GsTransition* item = &entries[row];
                if (item->enabled != 0) {
                    if (h_permixefcStepTransition(item) != 0) {
                        h_campSystemDrawConfigRecord(item, work->drawResources, row, selected, work->optionValues);
                    }
                    if (campMenuItemAt(entries, row)->elapsed != campMenuItemAt(entries, row)->end) {
                        allReady = 0;
                    }
                }
            }
            if (allReady != 0) {
                return KWLNTASK_STOP;
            }
        }
        break;
    }
    return KWLNTASK_CONTINUE;
}
#pragma pop

/* Creates the title screen's CONFIG task "H_ConfigMenuDraw" (called from op_root.c) with the Config update callback
 * and the System page destroy callback, and the camp sprite setup file task. */
// FUN_0015C460
KwlnTask *h_campSystemCreateConfigMenuDrawTask(KwlnTask *parent)
{
    KwlnTask *task;
    CampSystemMenuWork *work;
    KwlnTask *value;
    task = parent;
    work = (CampSystemMenuWork *)RwCalloc(1, sizeof(CampSystemMenuWork), 0x40000);
    if (work == NULL) {
        return 0;
    }
    task = kwlnTaskCreate(parent, "H_ConfigMenuDraw", KWLN_PRIO_ETC_DRAW_MINUS_1,
                        h_campSystemUpdateConfigMenuDrawTask,
                        h_campSystemDestroyMenuDrawTask,
                        work);
    if (task == NULL) {
        return 0;
    }
    value = h_perefect2CreateCampSprSetupFileTask(task, 1);
    work->taskHandle = value;
    return task;
}

/* Cast the selected skill of the Skill page on the chosen target. */
// FUN_0015C520
void h_campSkillUseSelectedOnTarget(CampSkillEntryPool* skillPool, s32 target)
{
    s32 index;
    u32 skillId;
    s16 priorPersona;
    s32 counted;
    s32 slot;

    index = skillPool->selectedItem + skillPool->firstVisibleItem;
    skillId = skillPool->items[index].skillId;
    priorPersona = gGlobalWork.heroPersona.equippedPersona;
    datPersonaSetEquippedHeroPersona((s16)skillPool->items[index].personaIndex);
    if (datGetPcSkillUsability(1, skillId) == 0) {
        if (target == -2) {
            datApplyPcSkill(1, 1, skillId, 0);
            for (slot = 0; slot < 3; slot++) {
                if (datGetPartyId(slot) != 0 && K_FldEvent_IsCharNearHeroBeforeBtl(datGetPartyId(slot)) != 0 &&
                    datGetPcSkillNoEffectFlags(1, datGetPartyId(slot), skillId, 0) == 0) {
                    datApplyPcSkill(1, datGetPartyId(slot), skillId, 0);
                }
            }
        } else if (target == 0) {
            if (K_FldEvent_IsCharNearHeroBeforeBtl(1) != 0 && datGetPcSkillNoEffectFlags(1, 1, skillId, 0) == 0) {
                datApplyPcSkill(1, 1, skillId, 0);
            }
        } else {
            counted = 0;
            for (slot = 0; slot < 3; slot++) {
                if (datGetPartyId(slot) != 0) {
                    counted++;
                    if (target == counted) {
                        if (K_FldEvent_IsCharNearHeroBeforeBtl(datGetPartyId(slot)) != 0 &&
                            datGetPcSkillNoEffectFlags(1, datGetPartyId(slot), skillId, 0) == 0) {
                            datApplyPcSkill(1, datGetPartyId(slot), skillId, 0);
                        }
                        break;
                    }
                }
            }
        }
        datSetHp(PC_HERO, datGetHp(PC_HERO) - skillPool->items[index].hpCost);
        datSetSp(PC_HERO, datGetSp(PC_HERO) - skillPool->items[index].spCost);
    }
    datPersonaSetEquippedHeroPersona(priorPersona);
}

#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Build the list of skills the Skill page shows (all usable skills of the hero's personas). */
// FUN_0015C840
void h_campSkillBuildEntryPool(CampSkillEntryPool* pool)
{
    s16 priorPersona;
    s32 slot;
    s32 count;
    s32 index;
    s32 personaIndex;
    DatPersonaWork* other;
    DatPersonaWork* persona;
    s32 found;
    CampSkillEntry candidate;
    CampSkillEntry current;

    count = 0;
    priorPersona = gGlobalWork.heroPersona.equippedPersona;
    for (personaIndex = 0; personaIndex < 12; personaIndex++) {
        if (datPersonaHeroPersonaValid(personaIndex) != 0) {
            persona = datPersonaGetHeroPersona(personaIndex);
            datPersonaSetEquippedHeroPersona(personaIndex);
            for (slot = 0; slot < 8; slot++) {
                if (persona->skills[slot] != 0) {
                    found = 0;
                    for (index = 0; index < count; index++) {
                        if (pool->items[index].skillId == persona->skills[slot]) {
                            other = datPersonaGetHeroPersona(pool->items[index].personaIndex);
                            if ((datPersonaGetStatWithEquipment(persona, 1) & 0xff) > (datPersonaGetStatWithEquipment(other, 1) & 0xff)) {
                                pool->items[index].skillId = persona->skills[slot];
                                pool->items[index].personaIndex = personaIndex;
                                pool->items[index].personaId = persona->id;
                                if (datGetSkillUseClass(persona->skills[slot]) != 2) {
                                    switch (datGetPcSkillCostType(1, persona->skills[slot]) & 0xffff) {
                                    case 1:
                                        pool->items[index].spCost = 0;
                                        pool->items[index].hpCost = datGetPcSkillCost(1, persona->skills[slot]);
                                        break;
                                    case 2:
                                        pool->items[index].spCost = datGetPcSkillCost(1, persona->skills[slot]);
                                        pool->items[index].hpCost = 0;
                                        break;
                                    }
                                } else {
                                    pool->items[index].spCost = 0;
                                    pool->items[index].hpCost = 0;
                                }
                            }
                            found = 1;
                            break;
                        }
                    }
                    if (found == 0) {
                        pool->items[count].skillId = persona->skills[slot];
                        pool->items[count].personaIndex = personaIndex;
                        pool->items[count].personaId = persona->id;
                        if (datGetSkillUseClass(persona->skills[slot]) != 2) {
                            switch (datGetPcSkillCostType(1, persona->skills[slot]) & 0xffff) {
                            case 1:
                                pool->items[index].spCost = 0;
                                pool->items[index].hpCost = datGetPcSkillCost(1, persona->skills[slot]);
                                break;
                            case 2:
                                pool->items[index].spCost = datGetPcSkillCost(1, persona->skills[slot]);
                                pool->items[index].hpCost = 0;
                                break;
                            }
                        } else {
                            pool->items[index].spCost = 0;
                            pool->items[index].hpCost = 0;
                        }
                        count++;
                    }
                }
            }
        }
    }
    pool->itemCount = count;
    for (index = 0; index < pool->itemCount; index++) {
        current = pool->items[index];
        for (slot = index + 1; slot < pool->itemCount; slot++) {
            candidate = pool->items[slot];
            if (candidate.skillId >= SKILL_CAMP_SORT_PRIORITY_FIRST && candidate.skillId < SKILL_CAMP_SORT_PRIORITY_END) {
                if (current.skillId >= SKILL_CAMP_SORT_PRIORITY_FIRST && current.skillId < SKILL_CAMP_SORT_PRIORITY_END) {
                    if (candidate.skillId < current.skillId) {
                        pool->items[index] = candidate;
                        pool->items[slot] = current;
                        current = candidate;
                    }
                } else {
                    pool->items[index] = candidate;
                    pool->items[slot] = current;
                    current = candidate;
                }
            } else if ((current.skillId < SKILL_CAMP_SORT_PRIORITY_FIRST || current.skillId > SKILL_CAMP_SORT_PRIORITY_END - 1) && current.skillId > candidate.skillId) {
                pool->items[index] = candidate;
                pool->items[slot] = current;
                current = candidate;
            }
        }
    }
    datPersonaSetEquippedHeroPersona(priorPersona);
}
#pragma pop

/* Skill list draw (record 4 of the party status page): the cursor bar, five visible skills with their type icon, name and HP/SP
 * cost (the selected row in the bright font), the selected skill's description and the scroll bar. */
/* measured: opt_loop_invariants hoists the row positions as retail (721 -> 672 words, 489 -> 165 edits); opt_lifetimes 165 -> 51
 * (-> 0 with the cursor block reading through the position pointer). */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
// FUN_0015CE50
void h_campSkillDrawList(CampPair position, f32 depth, CampSkillEntryPool* pool, s32 alpha)
{
    /* Retail passes the unset s5 as the sprite parent, which the draw API ignores. */
    MaestroRenderNode* inheritedParent;
    char text[256];
    u32 shade;
    s32 row;

    shade = 0xff - alpha;
    if (pool->itemCount != 0) {
        /* position is address-taken: retail stores the a0 pair to its home slot and reloads it here and after the loop rather
         * than reusing the entry value (direct reads let b210 load position.y once for the cursor block and the loop). */
        const CampPair* origin = &position;
        campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 6, 2.0f + origin->x,
                      6.0f + origin->y + (f32)(pool->selectedItem * 26), alpha, depth);
        campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 7, (f32)0x13d + origin->x,
                      6.0f + origin->y + (f32)(pool->selectedItem * 26), alpha, depth);
    }
    for (row = 0; row < 5; row++) {
        s32 item = row + pool->firstVisibleItem;
        s32 rowY;
        s32 cost;
        s32 drewHundreds;
        MaestroBlobNode* atlas;

        if (item >= pool->itemCount) {
            break;
        }
        if (row == pool->selectedItem) {
            atlas = gCampResources[CAMP_RES_ICON01];
            rowY = row * 26;
            campD8DrawSprite(inheritedParent, atlas, datGetSkillIconIndex((u16)pool->items[item].skillId) + 0x20,
                          15.0f + position.x, 2.0f + position.y + (f32)rowY, alpha, depth);
            sprintf(text, sCampHpNameFormat, datCalcGetSkillName(pool->items[pool->firstVisibleItem + row].skillId));
            frFontDrawTextWidthScaled((s32)(55.0f + (s32)position.x), (s32)(14.0f + (1.0f + (s32)position.y + rowY)), depth,
                                 shade | 0xffffff00u, 6, 1, text, FRFONT_ALIGN_UP_30_PERCENT_HEIGHT, 0x78);
            cost = pool->items[pool->firstVisibleItem + row].spCost;
            if (cost == 0) {
                cost = pool->items[pool->firstVisibleItem + row].hpCost;
            }
            if (cost == 0) {
                campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0x11, 249.0f + position.x, 19.0f + position.y + (f32)rowY,
                              alpha, depth);
            } else {
                drewHundreds = 0;
                if (cost >= 100) {
                    campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(1), cost / 100 + 11, 240.0f + position.x,
                                  16.0f + position.y + (f32)rowY, alpha, depth);
                    drewHundreds = 1;
                    cost %= 100;
                }
                if (cost >= 10 || drewHundreds != 0) {
                    campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(1), cost / 10 + 11, 256.0f + position.x,
                                  16.0f + position.y + (f32)rowY, alpha, depth);
                    cost %= 10;
                }
                campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(1), cost + 11, 272.0f + position.x,
                              16.0f + position.y + (f32)rowY, alpha, depth);
                if (pool->items[pool->firstVisibleItem + row].spCost != 0) {
                    campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 4, 288.0f + position.x,
                                  17.0f + position.y + (f32)rowY, alpha, depth);
                } else if (pool->items[pool->firstVisibleItem + row].hpCost != 0) {
                    campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 2, 288.0f + position.x,
                                  17.0f + position.y + (f32)rowY, alpha, depth);
                }
            }
        } else {
            atlas = gCampResources[CAMP_RES_ICON01];
            rowY = row * 26;
            campD8DrawSpriteTinted(inheritedParent, atlas, datGetSkillIconIndex((u16)pool->items[item].skillId) + 0x2f,
                          15.0f + position.x, 2.0f + position.y + (f32)rowY, alpha, 0x20, 0x43, 0x78, depth);
            sprintf(text, sCampHpNameFormat, datCalcGetSkillName(pool->items[pool->firstVisibleItem + row].skillId));
            frFontDrawTextWidthScaled((s32)(55.0f + (s32)position.x), (s32)(14.0f + (1.0f + (s32)position.y + rowY)), depth,
                                 shade | 0xffffff00u, 10, 1, text, FRFONT_ALIGN_UP_30_PERCENT_HEIGHT, 0x78);
            cost = pool->items[pool->firstVisibleItem + row].spCost;
            if (cost == 0) {
                cost = pool->items[pool->firstVisibleItem + row].hpCost;
            }
            if (cost == 0) {
                campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0x10, 249.0f + position.x, 19.0f + position.y + (f32)rowY,
                              alpha, depth);
            } else {
                drewHundreds = 0;
                if (cost >= 100) {
                    campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), cost / 100 + 11, 240.0f + position.x,
                                  16.0f + position.y + (f32)rowY, alpha, depth);
                    drewHundreds = 1;
                    cost %= 100;
                }
                if (cost >= 10 || drewHundreds != 0) {
                    campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), cost / 10 + 11, 256.0f + position.x,
                                  16.0f + position.y + (f32)rowY, alpha, depth);
                    cost %= 10;
                }
                campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), cost + 11, 272.0f + position.x,
                              16.0f + position.y + (f32)rowY, alpha, depth);
                if (pool->items[pool->firstVisibleItem + row].spCost != 0) {
                    campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 5, 288.0f + position.x,
                                  17.0f + position.y + (f32)rowY, alpha, depth);
                } else if (pool->items[pool->firstVisibleItem + row].hpCost != 0) {
                    campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 3, 288.0f + position.x,
                                  17.0f + position.y + (f32)rowY, alpha, depth);
                }
            }
        }
    }
    if (pool->items[pool->firstVisibleItem + pool->selectedItem].skillId != 0) {
        nmHelpMessageDraw((s32)(54.0f + position.x), (s32)(((210.0f + position.y) - 30.0f) - 20.0f), depth, 0xffffffffu, 1,
                     10, NM_HELP_SKILL, pool->items[pool->firstVisibleItem + pool->selectedItem].skillId);
    }
    if (pool->itemCount != 0) {
        f32 barX = (588.0f + position.x) - 247.0f;
        s32 hidden;
        campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 8, barX, (30.0f + position.y) - 24.0f, alpha, depth);
        hidden = pool->itemCount - 5;
        campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0xd, barX,
                      (34.0f + position.y + (f32)(hidden > 0 ? pool->firstVisibleItem * 89 / hidden : 0)) - 24.0f,
                      alpha, depth);
    }
}
#pragma pop

/* Draw the scrolling banner strip of the Skill page. */
// FUN_0015D8E0
void h_campSkillDrawBanner(CampPair position, f32 drawContext, s32 alpha)
{
    MaestroRenderNode *object;
    f32 x;
    f32 y;
    f32 yBase;

    yBase = position.y;
    object = campD8MakeSprite(NULL, gCampScreenSprites[0], 0x0c);
    object->depth = drawContext;
    x = 218.0f + position.x;
    object->x = x + (f32)sCampSystemScroll;
    y = 382.0f;
    y = y + yBase;
    object->y = y;
    object->alphaCutoff = alpha;
    campD8DrawSpriteNode(object, 1);
    campD8FreeSpriteNode(object);

    if (sCampSystemScroll < -200) {
        object = campD8MakeSprite(NULL, gCampScreenSprites[0], 0x0c);
        object->depth = drawContext;
        object->x = x + (f32)sCampSystemScroll + 640.0f;
        object->y = y;
        object->alphaCutoff = alpha;
        campD8DrawSpriteNode(object, 1);
        campD8FreeSpriteNode(object);
    }

    sCampSystemScroll = sCampSystemScroll - 1;
    if ((f32)sCampSystemScroll < -640.0f) {
        sCampSystemScroll += 640.0f;
    }
}
/* Set up the entrance of the Skill page records. */
// FUN_0015DA70
void h_campSkillOpenListRecords(CampSystemDrawWork* work)
{
    enum { RECORDS_PER_ROW = 10 };
    CampPair titleStart;
    CampPair position;
    CampPair rightArrowStart;
    CampPair leftArrowStart;
    CampPair rowLabelStart;
    CampPair fourthDetailStart;
    CampPair thirdDetailStart;
    CampPair secondDetailStart;
    CampPair firstDetailStart;
    CampPair captionStart;
    CampPair keyHelpStart;
    GsTransition* rowItems;
    s32 row;
    s32 index;
    f32 rowY;

    position.x = 29.0f;
    position.y = 22.0f;
    titleStart = position;
    titleStart.x += 50.0f;
    h_permixefcStartTransition(&work->records[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, titleStart, position, 0, 0, 100.0f, 6, 13);
    position.x = 0.0f;
    position.y = 0.0f;
    h_permixefcStartTransition(&work->records[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, position, position, 0, 0, 100.0f, 6, 13);
    work->records[2].enabled = 0;
    position.x = (f32)0x1bf;
    position.y = (f32)0x19b;
    keyHelpStart = position;
    keyHelpStart.x += 50.0f;
    h_permixefcStartTransition(&work->records[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, keyHelpStart, position, 0, 0, 100.0f, 6, 13);
    position.x = 247.0f;
    position.y = 24.0f;
    captionStart = position;
    captionStart.x -= 50.0f;
    h_permixefcStartTransition(&work->records[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, captionStart, position, 0, 0, 100.0f, 8, 13);
    for (row = 0; row < 4; row++) {
        if (row < work->partyCount) {
            rowY = 42.0f + (f32)(row * 85);
            position.x = 65.0f;
            position.y = 8.0f + rowY;
            firstDetailStart = position;
            firstDetailStart.x -= 50.0f;
            h_permixefcStartTransition(&work->records[(row + 1) * RECORDS_PER_ROW], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, firstDetailStart, position, 0, 0, 100.0f, 6, 13);
            position.x = 65.0f;
            position.y = 31.0f + rowY;
            secondDetailStart = position;
            secondDetailStart.x -= 50.0f;
            index = row * RECORDS_PER_ROW;
            h_permixefcStartTransition(&work->records[index + 11], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, secondDetailStart, position, 0, 0, 100.0f, 6, 13);
            position.x = 65.0f;
            position.y = 45.0f + rowY;
            thirdDetailStart = position;
            thirdDetailStart.x -= 50.0f;
            h_permixefcStartTransition(&work->records[index + 12], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, thirdDetailStart, position, 0, 0, 100.0f, 6, 13);
            position.x = 65.0f;
            position.y = 64.0f + rowY;
            fourthDetailStart = position;
            fourthDetailStart.x -= 50.0f;
            h_permixefcStartTransition(&work->records[index + 13], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, fourthDetailStart, position, 0, 0, 100.0f, 6, 13);
            position.x = 14.0f;
            position.y = 2.0f + rowY;
            rowLabelStart = position;
            rowLabelStart.x -= 50.0f;
            h_permixefcStartTransition(&work->records[index + 14], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, rowLabelStart, position, 0, 0, 100.0f, 3, 10);
            rowItems = work->records + row * RECORDS_PER_ROW;
            rowItems[15].enabled = 0;
            rowItems = work->records + row * RECORDS_PER_ROW;
            rowItems[16].enabled = 0;
        } else {
            rowItems = work->records + row * RECORDS_PER_ROW;
            rowItems[10].enabled = 0;
            rowItems = work->records + row * RECORDS_PER_ROW;
            rowItems[11].enabled = 0;
            rowItems = work->records + row * RECORDS_PER_ROW;
            rowItems[12].enabled = 0;
            rowItems = work->records + row * RECORDS_PER_ROW;
            rowItems[13].enabled = 0;
            rowItems = work->records + row * RECORDS_PER_ROW;
            rowItems[14].enabled = 0;
            rowItems = work->records + row * RECORDS_PER_ROW;
            rowItems[15].enabled = 0;
            rowItems = work->records + row * RECORDS_PER_ROW;
            rowItems[16].enabled = 0;
        }
    }
    position.x = 17.0f;
    position.y = (f32)0x19f;
    leftArrowStart = position;
    leftArrowStart.x -= 50.0f;
    h_permixefcStartTransition(&work->records[50], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, leftArrowStart, position, 0, 0, 100.0f, 8, 13);
    work->records[51].enabled = 0;
    position.x = 488.0f;
    position.y = (f32)0x19f;
    rightArrowStart = position;
    rightArrowStart.x -= 50.0f;
    h_permixefcStartTransition(&work->records[52], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, rightArrowStart, position, 0, 0, 100.0f, 8, 13);
}

// FUN_0015E150
void h_campSkillCloseListRecords(CampSystemDrawWork* work)
{
    enum { RECORDS_PER_ROW = 10 };
    GsTransition* rowItems;
    CampPair start;
    CampPair position;
    s32 row;
    s32 index;
    f32 rowY;

    position.x = 29.0f;
    position.y = 22.0f;
    h_permixefcStartTransition(&work->records[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);
    position.x = 0.0f;
    position.y = 0.0f;
    h_permixefcStartTransition(&work->records[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);
    work->records[2].enabled = 0;
    position.x = 447.0f;
    position.y = 411.0f;
    h_permixefcStartTransition(&work->records[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);
    position.x = 247.0f;
    position.y = 24.0f;
    h_permixefcStartTransition(&work->records[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);
    for (row = 0; row < 4; row++) {
        if (row < work->partyCount) {
            rowY = 42.0f + (f32)(row * 85);
            position.x = 65.0f;
            position.y = 8.0f + rowY;
            h_permixefcStartTransition(&work->records[(row + 1) * RECORDS_PER_ROW], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);
            position.x = 65.0f;
            position.y = 31.0f + rowY;
            index = row * RECORDS_PER_ROW;
            h_permixefcStartTransition(&work->records[index + 11], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);
            position.x = 65.0f;
            position.y = 45.0f + rowY;
            h_permixefcStartTransition(&work->records[index + 12], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);
            position.x = 65.0f;
            position.y = 64.0f + rowY;
            h_permixefcStartTransition(&work->records[index + 13], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);
            position.x = 14.0f;
            position.y = 2.0f + rowY;
            h_permixefcStartTransition(&work->records[index + 14], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);
            /* Re-form the row address for each active flag, as at 0015e550. */
            rowItems = work->records + row * RECORDS_PER_ROW;
            rowItems[15].enabled = 0;
            rowItems = work->records + row * RECORDS_PER_ROW;
            rowItems[16].enabled = 0;
        } else {
            rowItems = work->records + row * RECORDS_PER_ROW;
            rowItems[10].enabled = 0;
            rowItems = work->records + row * RECORDS_PER_ROW;
            rowItems[11].enabled = 0;
            rowItems = work->records + row * RECORDS_PER_ROW;
            rowItems[12].enabled = 0;
            rowItems = work->records + row * RECORDS_PER_ROW;
            rowItems[13].enabled = 0;
            rowItems = work->records + row * RECORDS_PER_ROW;
            rowItems[14].enabled = 0;
            rowItems = work->records + row * RECORDS_PER_ROW;
            rowItems[15].enabled = 0;
            rowItems = work->records + row * RECORDS_PER_ROW;
            rowItems[16].enabled = 0;
        }
    }
    position.x = 17.0f;
    position.y = 415.0f;
    h_permixefcStartTransition(&work->records[50], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);
    work->records[51].enabled = 0;
    position.x = 488.0f;
    position.y = 415.0f;
    start = position;
    position.x += 50.0f;
    h_permixefcStartTransition(&work->records[52], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, start, position, 0, 0, 100.0f, 0, 10);
}

/* Open the target list of the Skill page (party members to cast on). */
// FUN_0015E6E0
void h_campSkillOpenTargetList(CampSystemDrawWork* work)
{
    enum { RECORDS_PER_ROW = 10, SELECT_ALL_PARTY = -2 };
    CampPair titleStart;
    CampPair position;
    CampPair rowLabelStart;
    CampPair fourthDetailStart;
    CampPair thirdDetailStart;
    CampPair secondDetailStart;
    CampPair firstDetailStart;
    CampPair selectionStart;
    CampPair start;
    GsTransition* rowItems;
    s32 row;
    s32 index;
    f32 rowY;
    f32 slide;

    position.x = 29.0f;
    position.y = 22.0f;
    titleStart = position;
    position.x += 50.0f;
    h_permixefcStartTransition(&work->records[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, titleStart, position, 0, 0, 100.0f, 3, 10);
    position.x = 77.0f;
    position.y = 22.0f;
    start = position;
    start.x -= 50.0f;
    h_permixefcStartTransition(&work->records[2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, start, position, 0, 0, 100.0f, 3, 10);
    start.x = 447.0f;
    start.y = 411.0f;
    position.x = 504.0f;
    position.y = 402.0f;
    h_permixefcStartTransition(&work->records[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, start, position, 0, 0, 100.0f, 3, 7);
    start.x = 247.0f;
    start.y = 24.0f;
    position = start;
    position.x += 33.0f;
    h_permixefcStartTransition(&work->records[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, start, position, 0, 0, 100.0f, 0, 10);
    for (row = 0; row < 4; row++) {
        if (row < work->partyCount) {
            rowY = 42.0f + (f32)(row * 85);
            if (row == work->cursor || work->cursor == SELECT_ALL_PARTY) {
                slide = 48.0f;
                position.x = 14.0f;
                position.y = 2.0f + rowY;
                selectionStart = position;
                position.x += slide;
                h_permixefcStartTransition(&work->records[row * RECORDS_PER_ROW + 16], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, selectionStart, position, 0, 0, 100.0f, 0, 10);
            } else {
                slide = 27.0f;
                rowItems = work->records + row * RECORDS_PER_ROW;
                rowItems[16].enabled = 0;
            }
            position.x = 65.0f;
            position.y = 8.0f + rowY;
            firstDetailStart = position;
            position.x += slide;
            h_permixefcStartTransition(&work->records[(row + 1) * RECORDS_PER_ROW], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, firstDetailStart, position, 0, 0, 100.0f, 0, 10);
            position.x = 65.0f;
            position.y = 31.0f + rowY;
            secondDetailStart = position;
            position.x += slide;
            index = row * RECORDS_PER_ROW;
            h_permixefcStartTransition(&work->records[index + 11], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, secondDetailStart, position, 0, 0, 100.0f, 0, 10);
            position.x = 65.0f;
            position.y = 45.0f + rowY;
            thirdDetailStart = position;
            position.x += slide;
            h_permixefcStartTransition(&work->records[index + 12], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, thirdDetailStart, position, 0, 0, 100.0f, 0, 10);
            position.x = 65.0f;
            position.y = 64.0f + rowY;
            fourthDetailStart = position;
            position.x += slide;
            h_permixefcStartTransition(&work->records[index + 13], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, fourthDetailStart, position, 0, 0, 100.0f, 0, 10);
            position.x = 14.0f;
            position.y = 2.0f + rowY;
            rowLabelStart = position;
            position.x += slide;
            h_permixefcStartTransition(&work->records[index + 14], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, rowLabelStart, position, 0, 0, 100.0f, 0, 10);
            rowItems = work->records + row * RECORDS_PER_ROW;
            rowItems[15].enabled = 0;
        } else {
            rowItems = work->records + row * RECORDS_PER_ROW;
            rowItems[10].enabled = 0;
            rowItems = work->records + row * RECORDS_PER_ROW;
            rowItems[11].enabled = 0;
            rowItems = work->records + row * RECORDS_PER_ROW;
            rowItems[12].enabled = 0;
            rowItems = work->records + row * RECORDS_PER_ROW;
            rowItems[13].enabled = 0;
            rowItems = work->records + row * RECORDS_PER_ROW;
            rowItems[14].enabled = 0;
            rowItems = work->records + row * RECORDS_PER_ROW;
            rowItems[15].enabled = 0;
            rowItems = work->records + row * RECORDS_PER_ROW;
            rowItems[16].enabled = 0;
        }
    }
    position.x = 17.0f;
    position.y = 415.0f;
    h_permixefcStartTransition(&work->records[50], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);
    position.x = 17.0f;
    position.y = 415.0f;
    h_permixefcStartTransition(&work->records[51], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, position, position, 0, 0, 100.0f, 0, 10);
    position.x = 488.0f;
    position.y = 415.0f;
    h_permixefcStartTransition(&work->records[52], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, position, position, 0, 0, 100.0f, 0, 10);
}

/* Snapshot the current title and detail positions and retain draw depth at each call. */
#pragma push
#pragma opt_propagation off
#pragma opt_pulloutconstants off
/* Re-target the highlight records of the Skill page's cast-target list after the cursor moved. */
// FUN_0015EE40
void h_campSkillMoveTargetHighlight(CampSystemDrawWork* work, s32 targetSlot)
{
    enum { ROW_STRIDE = 10, FIRST_DETAIL_SLOT = 10, TITLE_SLOT = 16 };
    s32 row;
    f32 rowY;
    f32 slideX;
    f32 titleY;
    CampPair fromTitle;
    CampPair to;
    CampPair fromFifth;
    CampPair fromFourth;
    CampPair fromThird;
    CampPair fromSecond;
    CampPair fromFirst;
    CampPair fromLabel;
    GsTransition* drawItems;
    GsTransition* slot;
    GsTransition* rowItems;

    for (row = 0; row < 4; row++) {
        if (row < work->partyCount) {
            rowY = 42.0f + (f32)(row * 85);
            if (row == work->cursor) {
                slideX = 48.0f;
                to.x = 14.0f;
                titleY = 2.0f + rowY;
                to.y = titleY;
                fromTitle = to;
                fromTitle.x += 27.0f;
                to.x += slideX;
                h_permixefcStartTransition(&work->records[row * ROW_STRIDE + TITLE_SLOT], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, fromTitle, to, 0, 0, 100.0f, 0, 2);
            } else if (row == targetSlot) {
                slideX = 27.0f;
                drawItems = work->records;
                rowItems = &drawItems[row * ROW_STRIDE];
                slot = &rowItems[TITLE_SLOT];
                {
                    f32 x = slot->position.x;
                    f32 y = slot->position.y;
                    fromLabel.x = x;
                    fromLabel.y = y;
                }
                to.x = 14.0f;
                titleY = 2.0f + rowY;
                to.y = titleY;
                to.x += slideX;
                h_permixefcStartTransition(&drawItems[row * ROW_STRIDE + TITLE_SLOT], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, fromLabel, to, 0, 0, 100.0f, 0, 2);
            } else {
                continue;
            }

            drawItems = work->records;
            rowItems = &drawItems[row * ROW_STRIDE];
            slot = &rowItems[FIRST_DETAIL_SLOT];
            {
                f32 x = slot->position.x;
                f32 y = slot->position.y;
                fromFirst.x = x;
                fromFirst.y = y;
            }
            to.x = 65.0f;
            to.y = 8.0f + rowY;
            to.x += slideX;
            h_permixefcStartTransition(&drawItems[row * ROW_STRIDE + FIRST_DETAIL_SLOT], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, fromFirst, to, 0, 0, 100.0f, 0, 2);
            drawItems = work->records;
            rowItems = &drawItems[row * ROW_STRIDE];
            slot = &rowItems[11];
            {
                f32 x = slot->position.x;
                f32 y = slot->position.y;
                fromSecond.x = x;
                fromSecond.y = y;
            }
            to.x = 65.0f;
            to.y = 31.0f + rowY;
            to.x += slideX;
            h_permixefcStartTransition(&drawItems[row * ROW_STRIDE + 11], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, fromSecond, to, 0, 0, 100.0f, 0, 2);
            drawItems = work->records;
            rowItems = &drawItems[row * ROW_STRIDE];
            slot = &rowItems[12];
            {
                f32 x = slot->position.x;
                f32 y = slot->position.y;
                fromThird.x = x;
                fromThird.y = y;
            }
            to.x = 65.0f;
            to.y = 45.0f + rowY;
            to.x += slideX;
            h_permixefcStartTransition(&drawItems[row * ROW_STRIDE + 12], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, fromThird, to, 0, 0, 100.0f, 0, 2);
            drawItems = work->records;
            rowItems = &drawItems[row * ROW_STRIDE];
            slot = &rowItems[13];
            {
                f32 x = slot->position.x;
                f32 y = slot->position.y;
                fromFourth.x = x;
                fromFourth.y = y;
            }
            to.x = 65.0f;
            to.y = 64.0f + rowY;
            to.x += slideX;
            h_permixefcStartTransition(&drawItems[row * ROW_STRIDE + 13], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, fromFourth, to, 0, 0, 100.0f, 0, 2);
            drawItems = work->records;
            rowItems = &drawItems[row * ROW_STRIDE];
            slot = &rowItems[14];
            {
                f32 x = slot->position.x;
                f32 y = slot->position.y;
                fromFifth.x = x;
                fromFifth.y = y;
            }
            to.x = 14.0f;
            to.y = titleY;
            to.x += slideX;
            h_permixefcStartTransition(&drawItems[row * ROW_STRIDE + 14], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, fromFifth, to, 0, 0, 100.0f, 0, 2);
        }
    }
}
#pragma pop

/* Close the target list of the Skill page and restore the skill list. */
// FUN_0015F320
void h_campSkillCloseTargetList(CampSystemDrawWork* work)
{
    enum { RECORDS_PER_ROW = 10, SELECT_ALL_PARTY = -2 };
    CampPair titleStart;
    CampPair position;
    CampPair rowLabelStart;
    CampPair fourthDetailStart;
    CampPair thirdDetailStart;
    CampPair secondDetailStart;
    CampPair firstDetailStart;
    CampPair selectionStart;
    CampPair start;
    GsTransition* rowItems;
    s32 row;
    s32 index;
    f32 rowY;
    f32 slide;

    position.x = 29.0f;
    position.y = 22.0f;
    titleStart = position;
    titleStart.x += 50.0f;
    h_permixefcStartTransition(&work->records[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, titleStart, position, 0, 0, 100.0f, 0, 10);
    position.x = 77.0f;
    position.y = 22.0f;
    start = position;
    position.x -= 50.0f;
    h_permixefcStartTransition(&work->records[2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, start, position, 0, 0, 100.0f, 0, 10);
    position.x = 447.0f;
    position.y = 411.0f;
    start.x = 504.0f;
    start.y = 402.0f;
    h_permixefcStartTransition(&work->records[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, start, position, 0, 0, 100.0f, 3, 7);
    start.x = 280.0f;
    start.y = 24.0f;
    position = start;
    position.x -= 33.0f;
    h_permixefcStartTransition(&work->records[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, start, position, 0, 0, 100.0f, 0, 10);
    for (row = 0; row < 4; row++) {
        if (row < work->partyCount) {
            rowY = 42.0f + (f32)(row * 85);
            if (row == work->cursor || work->cursor == SELECT_ALL_PARTY) {
                slide = 48.0f;
                position.x = 14.0f;
                position.y = 2.0f + rowY;
                selectionStart = position;
                selectionStart.x += slide;
                h_permixefcStartTransition(&work->records[row * RECORDS_PER_ROW + 16], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, selectionStart, position, 0, 0, 100.0f, 0, 10);
            } else {
                slide = 27.0f;
                rowItems = work->records + row * RECORDS_PER_ROW;
                rowItems[16].enabled = 0;
            }
            position.x = 65.0f;
            position.y = 8.0f + rowY;
            firstDetailStart = position;
            firstDetailStart.x += slide;
            h_permixefcStartTransition(&work->records[(row + 1) * RECORDS_PER_ROW], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, firstDetailStart, position, 0, 0, 100.0f, 0, 10);
            position.x = 65.0f;
            position.y = 31.0f + rowY;
            secondDetailStart = position;
            secondDetailStart.x += slide;
            index = row * RECORDS_PER_ROW;
            h_permixefcStartTransition(&work->records[index + 11], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, secondDetailStart, position, 0, 0, 100.0f, 0, 10);
            position.x = 65.0f;
            position.y = 45.0f + rowY;
            thirdDetailStart = position;
            thirdDetailStart.x += slide;
            h_permixefcStartTransition(&work->records[index + 12], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, thirdDetailStart, position, 0, 0, 100.0f, 0, 10);
            position.x = 65.0f;
            position.y = 64.0f + rowY;
            fourthDetailStart = position;
            fourthDetailStart.x += slide;
            h_permixefcStartTransition(&work->records[index + 13], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, fourthDetailStart, position, 0, 0, 100.0f, 0, 10);
            position.x = 14.0f;
            position.y = 2.0f + rowY;
            rowLabelStart = position;
            rowLabelStart.x += slide;
            h_permixefcStartTransition(&work->records[index + 14], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, rowLabelStart, position, 0, 0, 100.0f, 0, 10);
            rowItems = work->records + row * RECORDS_PER_ROW;
            rowItems[15].enabled = 0;
        } else {
            rowItems = work->records + row * RECORDS_PER_ROW;
            rowItems[10].enabled = 0;
            rowItems = work->records + row * RECORDS_PER_ROW;
            rowItems[11].enabled = 0;
            rowItems = work->records + row * RECORDS_PER_ROW;
            rowItems[12].enabled = 0;
            rowItems = work->records + row * RECORDS_PER_ROW;
            rowItems[13].enabled = 0;
            rowItems = work->records + row * RECORDS_PER_ROW;
            rowItems[14].enabled = 0;
            rowItems = work->records + row * RECORDS_PER_ROW;
            rowItems[15].enabled = 0;
            rowItems = work->records + row * RECORDS_PER_ROW;
            rowItems[16].enabled = 0;
        }
    }
    position.x = 17.0f;
    position.y = 415.0f;
    h_permixefcStartTransition(&work->records[50], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, position, position, 0, 0, 100.0f, 0, 10);
    position.x = 17.0f;
    position.y = 415.0f;
    h_permixefcStartTransition(&work->records[51], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);
    position.x = 488.0f;
    position.y = 415.0f;
    h_permixefcStartTransition(&work->records[52], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, position, position, 0, 0, 100.0f, 0, 10);
}

/* Party status draw callback: records 0-4 frame the skill list, records 10..46 are four columns of member name, HP, SP,
 * level and status icon (the tens digit minus one picks the party slot), 50..52 the footer hints. */
// FUN_0015FA90
void h_campSkillDrawRecord(GsTransition* record, s32 recordIndex, CampSystemDrawWork* work)
{
    /* Retail passes the unset s0 as the sprite parent, which the draw API ignores; case 3 builds its sprite in it. */
    MaestroRenderNode* inheritedParent;
    char text[256];

    switch (recordIndex) {
    case 1:
        campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0, record->position.x, record->position.y, record->fadeAmount, record->depth);
        break;
    case 2:
        campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 1, record->position.x, record->position.y, record->fadeAmount, record->depth);
        break;
    case 3:
        inheritedParent = campD8MakeSprite(NULL, gCampScreenSprites[0], 0xe);
        inheritedParent->depth = record->depth;
        inheritedParent->x = record->position.x;
        inheritedParent->y = record->position.y;
        inheritedParent->alphaCutoff = record->fadeAmount;
        inheritedParent->angle = -45.0f;
        campD8DrawSpriteNode(inheritedParent, 1);
        campD8FreeSpriteNode(inheritedParent);
        break;
    case 4:
        h_campSkillDrawList(record->position, record->depth, work->entryPool, record->fadeAmount);
        break;
    case 0:
        h_campSkillDrawBanner(record->position, record->depth, record->fadeAmount);
        break;
    case 10:
    case 20:
    case 30:
    case 40: {
        s32 inverse = 0xff - record->fadeAmount;
        sprintf(text, sCampHpNameFormat, datPersonaGetGivenName(work->partyIds[(recordIndex - 10) / 10]));
        frFontDrawTextWidthScaled((s32)record->position.x, (s32)(3.0f + (s32)record->position.y), record->depth, inverse | 0xffffff00U, 10, 1,
                             text, FRFONT_ALIGN_UP_30_PERCENT_HEIGHT, 0x78);
        break;
    }
    case 11:
    case 21:
    case 31:
    case 41: {
        s32 slot = (recordIndex - 11) / 10;
        s32 remaining;
        s32 drewHundreds;
        s32 pcId;
        s32 fill;

        remaining = datGetHp(work->partyIds[slot]);
        drewHundreds = 0;
        if (remaining >= 100) {
            drewHundreds = 1;
            campD8DrawSpriteFaded(inheritedParent, H_Maestro_GetCampFontSpritePack(2), remaining / 100 + 11, record->position.x, record->position.y, 0x27,
                          record->fadeAmount, record->depth);
            remaining %= 100;
        }
        if (remaining >= 10 || drewHundreds != 0) {
            campD8DrawSpriteFaded(inheritedParent, H_Maestro_GetCampFontSpritePack(2), remaining / 10 + 11, 16.0f + record->position.x, record->position.y,
                          0x27, record->fadeAmount, record->depth);
            remaining %= 10;
        }
        campD8DrawSpriteFaded(inheritedParent, H_Maestro_GetCampFontSpritePack(2), remaining % 10 + 11, 32.0f + record->position.x, record->position.y, 0x27,
                      record->fadeAmount, record->depth);
        pcId = work->partyIds[slot];
        fill = 76 - datGetHp(pcId) * 76 / datGetMaxHp(pcId);
        campD8DrawSprite(inheritedParent, gCampScreenSprites[1], 0xd, 50.0f + record->position.x, 2.0f + record->position.y, record->fadeAmount,
                      record->depth);
        campD8DrawSprite(inheritedParent, gCampScreenSprites[1], 0xb, 55.0f + record->position.x, (2.0f + record->position.y) - 1.0f,
                      record->fadeAmount, record->depth);
        if (fill != 0) {
            f32 gaugeX = (56.0f + record->position.x) + (f32)(76 - fill);
            H_Maestro_DrawFilledRect(record->depth - 1.0f, 0xffffff00U, gaugeX, (2.0f + record->position.y) - 1.0f, fill, 10);
        }
        campD8DrawSprite(inheritedParent, gCampScreenSprites[1], 9, 55.0f + record->position.x, (2.0f + record->position.y) - 1.0f,
                      record->fadeAmount, record->depth);
        break;
    }
    case 12:
    case 22:
    case 32:
    case 42: {
        s32 slot = (recordIndex - 12) / 10;
        s32 drewHundreds;
        s32 remaining;
        s32 pcId;
        s32 fill;

        remaining = datGetSp(work->partyIds[slot]);
        drewHundreds = 0;
        if (remaining >= 100) {
            drewHundreds = 1;
            campD8DrawSpriteFaded(inheritedParent, H_Maestro_GetCampFontSpritePack(2), remaining / 100 + 11, record->position.x, record->position.y, 0x27,
                          record->fadeAmount, record->depth);
            remaining %= 100;
        }
        if (remaining >= 10 || drewHundreds != 0) {
            campD8DrawSpriteFaded(inheritedParent, H_Maestro_GetCampFontSpritePack(2), remaining / 10 + 11, 16.0f + record->position.x, record->position.y,
                          0x27, record->fadeAmount, record->depth);
            remaining %= 10;
        }
        campD8DrawSpriteFaded(inheritedParent, H_Maestro_GetCampFontSpritePack(2), remaining % 10 + 11, 32.0f + record->position.x, record->position.y, 0x27,
                      record->fadeAmount, record->depth);
        pcId = work->partyIds[slot];
        fill = 76 - datGetSp(pcId) * 76 / datGetMaxSp(pcId);
        campD8DrawSprite(inheritedParent, gCampScreenSprites[1], 0xd, 50.0f + record->position.x, 2.0f + record->position.y, record->fadeAmount,
                      record->depth);
        campD8DrawSprite(inheritedParent, gCampScreenSprites[1], 0xc, 55.0f + record->position.x, (2.0f + record->position.y) - 1.0f,
                      record->fadeAmount, record->depth);
        if (fill != 0) {
            f32 gaugeX = (56.0f + record->position.x) + (f32)(76 - fill);
            H_Maestro_DrawFilledRect(record->depth - 1.0f, 0xffffff00U, gaugeX, (2.0f + record->position.y) - 1.0f, fill, 10);
        }
        campD8DrawSprite(inheritedParent, gCampScreenSprites[1], 0xa, 55.0f + record->position.x, (2.0f + record->position.y) - 1.0f,
                      record->fadeAmount, record->depth);
        break;
    }
    case 13:
    case 23:
    case 33:
    case 43: {
        /* retail takes the level column from recordIndex - 12 (same slot for 13/23/33/43) */
        s32 slot = (recordIndex - 12) / 10;
        s32 remaining;
        s32 frame;

        remaining = datGetLevel(work->partyIds[slot]);
        if (remaining >= 10) {
            campD8DrawSpriteFaded(inheritedParent, H_Maestro_GetCampFontSpritePack(2), remaining / 10 + 11, record->position.x, record->position.y, 0x27,
                          record->fadeAmount, record->depth);
            remaining %= 10;
        }
        campD8DrawSpriteFaded(inheritedParent, H_Maestro_GetCampFontSpritePack(2), remaining % 10 + 11, 16.0f + record->position.x, record->position.y, 0x27,
                      record->fadeAmount, record->depth);
        if (datGetBadStatusNoDown(work->partyIds[slot]) & UNIT_BADSTATUS_DEAD) {
            frame = 0xe;
        } else if (datGetBadStatusNoDown(work->partyIds[slot]) & UNIT_BADSTATUS_POISON) {
            frame = 0xf;
        } else {
            switch (datGetPhysicalCondition(work->partyIds[slot])) {
            case PHYSICAL_CONDITION_TIRED:
                frame = 2;
                break;
            case PHYSICAL_CONDITION_SLIGHTLY_SICK:
                frame = 0;
                break;
            case PHYSICAL_CONDITION_SICK:
                frame = 1;
                break;
            default:
                frame = -1;
                break;
            }
        }
        if (frame != -1) {
            campD8DrawSprite(inheritedParent, gCampScreenSprites[1], frame, 44.0f + record->position.x, record->position.y - 6.0f, record->fadeAmount,
                          record->depth);
        }
        break;
    }
    case 14:
    case 24:
    case 34:
    case 44:
        campD8DrawSprite(inheritedParent, gCampScreenSprites[1], 3, record->position.x, record->position.y, record->fadeAmount, record->depth);
        break;
    case 15:
    case 25:
    case 35:
    case 45:
        campD8DrawSprite(inheritedParent, gCampScreenSprites[1], 3, record->position.x, record->position.y, record->fadeAmount, record->depth);
        break;
    case 16:
    case 26:
    case 36:
    case 46:
        campD8DrawSprite(inheritedParent, gCampScreenSprites[1], 4, record->position.x, record->position.y, record->fadeAmount, record->depth);
        break;
    case 50:
        campD8DrawSprite(inheritedParent, gCampScreenSprites[2], 0, record->position.x, record->position.y, record->fadeAmount, record->depth);
        campD8DrawSprite(inheritedParent, gCampScreenSprites[2], 1, 16.0f + record->position.x, record->position.y, record->fadeAmount, record->depth);
        break;
    case 51:
        campD8DrawSprite(inheritedParent, gCampScreenSprites[2], 0, record->position.x, record->position.y, record->fadeAmount, record->depth);
        campD8DrawSprite(inheritedParent, gCampScreenSprites[2], 2, 16.0f + record->position.x, record->position.y, record->fadeAmount, record->depth);
        break;
    case 52:
        campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_HELP06], 3, record->position.x, record->position.y, record->fadeAmount, record->depth);
        campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_HELP06], 1, 73.0f + record->position.x, record->position.y, record->fadeAmount,
                      record->depth);
        break;
    }
}

void h_campSkillUseSelectedOnTarget(CampSkillEntryPool* skillPool, s32 target);
void h_campSkillBuildEntryPool(CampSkillEntryPool* pool);
void h_campSkillOpenListRecords(CampSystemDrawWork* work);
void h_campSkillDrawRecord(GsTransition* record, s32 recordIndex, CampSystemDrawWork* work);
extern u32 K_FldEvent_IsCharNearHeroBeforeBtl(u32 charId);

void* h_campSkillUpdateSkillDrawTask(KwlnTask* task);

#ifdef NON_MATCHING
/* The panel-slide overlay, slid in over frames 3..8 (state 1). Retail inlines it: the s16 parameter stays unextended in its register
 * and is sign-extended at each of its three uses, which is why `fade` is passed in as a wide local, not kept as an s16 variable. */
static inline void campSkillOverlayDraw(s16 fade, f32 x, f32 y)
{
    const RwTexture* texture;
    MaestroRenderNode* sprite;

    if (sCampPersonaControlTask == NULL) {
        texture = NULL;
    } else {
        CampPersonaTextureControlWork* textureWork = sCampPersonaControlTask->workData;
        if (textureWork->state == CAMP_PERSONA_TEXTURE_FINISHED) {
            texture = textureWork->texture;
        } else {
            texture = NULL;
        }
    }
    if (texture != NULL) {
        u32 opacity = 0xffU - fade;
        u32 glow = opacity;
        if (opacity >= 25) {
            glow = 25;
        }
        H_Maestro_DrawWideTexturedBand(102.0f, opacity | 0xffffff00u, glow | 0x4fa4ff00u,
                      x, -87.0f + y, 640, 640, texture);
    }
    h_campNoopRootDrawCallback(0.0f, 0.0f, 102.0f, fade, 0);
    sprite = campD8MakeSprite(NULL, gCampResources[CAMP_RES_CHARA], 0);
    sprite->depth = 101.0f;
    sprite->x = 428.0f + x;
    sprite->y = 27.0f + y;
    sprite->alphaCutoff = fade;
    sprite->xScale = 0;
    sprite->yScale = 0;
    campD8DrawSpriteNode(sprite, 1);
    campD8FreeSpriteNode(sprite);
}

#endif

#pragma push
/* measured: edits 119 -> 41 against retail with propagation off (draw-loop addressing, per-call skill-id staging). */
#pragma opt_propagation off
/* Update of the Skill page draw task: loads the page archive, lists the member's skills, handles the cursor, the cast
 * target window and the use of a skill, and draws the page records. */
// FUN_00160800
void* h_campSkillUpdateSkillDrawTask(KwlnTask* task)
{
    CampSystemDrawWork* work = task->workData;
    s32 frame;
    u32 fileSize;

    switch (work->state) {
    case 0: {
        s32 member;
        const RwTexture* texture;
        MaestroRenderNode* sprite;

        sCampSystemScroll = 0;
        if (sCampPersonaControlTask == NULL) {
            texture = NULL;
        } else {
            CampPersonaTextureControlWork* textureWork = sCampPersonaControlTask->workData;
            if (textureWork->state == CAMP_PERSONA_TEXTURE_FINISHED) {
                texture = textureWork->texture;
            } else {
                texture = NULL;
            }
        }
        if (texture != NULL) {
            H_Maestro_DrawWideTexturedBand(102.0f, 0xffffffffu, 0x4fa4ff19u, 0.0f, -87.0f, 640, 640, texture);
        }
        h_campNoopRootDrawCallback(0.0f, 0.0f, 102.0f, 0, 0);
        sprite = campD8MakeSprite(NULL, gCampResources[CAMP_RES_CHARA], 0);
        sprite->depth = 101.0f;
        sprite->x = 428.0f;
        sprite->y = 27.0f;
        sprite->alphaCutoff = 0;
        sprite->xScale = 0;
        sprite->yScale = 0;
        campD8DrawSpriteNode(sprite, 1);
        campD8FreeSpriteNode(sprite);
        work->records = h_permixefcAllocTransitions(60);
        work->state = 1;
        work->partyIds[0] = 1;
        work->partyCount = 1;
        for (member = 0; member < 3; member++) {
            s32* idSlot;
            s32 id;

            if (datGetPartyId(member) == 0) {
                break;
            }
            id = datGetPartyId(member);
            idSlot = &work->partyIds[work->partyCount];
            *idSlot = id;
            work->partyCount++;
        }
        work->frame = 0;
        break;
    }
    case 1:
        frame = work->frame;
        if (frame == 10) {
            work->state = 2;
        } else {
            if (frame < 9) {
                f32 x;
                f32 y;
                s32 fade;

                if (frame < 3) {
                    x = 0.0f;
                    y = x;
                    fade = 0;
                } else {
                    s32 elapsed = frame - 3;
                    x = (f32)((elapsed * 400) / 5);
                    y = 0.0f;
                    fade = (elapsed * 255) / 5;
                }
                campSkillOverlayDraw(fade, x, y);
                if (work->frame == 0) {
                    CampRootDrawWork* root = sCampRootDrawTask->workData;
                    h_campStartRootMenuEntryFadeOutTwin(root, 100.0f);
                    root->state = 9;
                    root->frame = 0;
                }
                if (work->frame == 4) {
                    h_campRequestPcKaniTransition(sCampPanelTransitionTask, CAMP_PAGE_SKILL_LIST);
                    h_campRequestPersonaKaniTransition(sCampKaniControlTask, CAMP_PAGE_SKILL_LIST);
                }
            }
            work->frame++;
        }
        break;
    case CAMP_SKILL_WAIT_ARCHIVE:
        if (H_Cdvd_IsFileLoaded(work->cdvd) != 0) {
            CampSkillEntryPool* pool;
            s32 i;

            work->archives[0] = campD8LoadSpritePackFromMemory(H_Cdvd_ArchiveGetFile(work->cdvd, CAMP_PAGE_PAK_SHEET, &fileSize));
            work->archives[1] = campD8LoadSpritePackFromMemory(H_Cdvd_ArchiveGetFile(work->cdvd, CAMP_PAGE_PAK_PANEL, &fileSize));
            work->archives[2] = campD8LoadSpritePackFromMemory(H_Cdvd_ArchiveGetFile(work->cdvd, CAMP_PAGE_PAK_HELP, &fileSize));
            pool = RwCalloc(1, sizeof(*pool), 0x40000);
            for (i = 0; i < 100; i++) {
                CampSkillEntry* entry = &pool->items[i];
                entry->skillId = 0;
                entry->personaId = 0;
            }
            work->entryPool = pool;
            h_campSkillBuildEntryPool(pool);
            gCampScreenSprites[0] = work->archives[0];
            gCampScreenSprites[1] = work->archives[1];
            gCampScreenSprites[2] = work->archives[2];
            work->state = 3;
        }
        break;
    case CAMP_SKILL_WAIT_SPRITES:
        if (campD8IsSpritePackLoaded(&work->archives[0]->state) != 0 &&
            campD8IsSpritePackLoaded(&work->archives[1]->state) != 0 &&
            campD8IsSpritePackLoaded(&work->archives[2]->state) != 0) {
            work->state = 4;
        }
        break;
    case CAMP_SKILL_REQUEST_LIST:
        if (h_campRequestRootMenuTransition(sCampMenuTask, CAMP_PAGE_SKILL_LIST) != 0) {
            h_campSkillOpenListRecords(work);
            work->state = 5;
        }
        break;
    case CAMP_SKILL_LIST_ENTRANCE: {
        s32 index;
        s32 settled = 1;
        for (index = 0; index < 60; index++) {
            GsTransition* records = work->records;
            GsTransition* item = &records[index];
            if (item->enabled != 0) {
                if (h_permixefcStepTransition(item) != 0) {
                    h_campSkillDrawRecord(&work->records[index], index, work);
                }
                if (campDrawRecordAt(work->records, index)->elapsed != campDrawRecordAt(work->records, index)->end) {
                    settled = 0;
                }
            }
        }
        if (settled != 0) {
            work->state = 6;
        }
        break;
    }
    case CAMP_SKILL_LIST_INPUT: {
        s32 index;
        s32 settled = 1;
        for (index = 0; index < 60; index++) {
            GsTransition* records = work->records;
            GsTransition* item = &records[index];
            if (item->enabled != 0) {
                if (h_permixefcStepTransition(item) != 0) {
                    h_campSkillDrawRecord(&work->records[index], index, work);
                }
                if (campDrawRecordAt(work->records, index)->elapsed != campDrawRecordAt(work->records, index)->end) {
                    settled = 0;
                }
            }
        }
        if (settled != 0) {
            if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) != 0) {
                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
                h_campSkillCloseListRecords(work);
                work->state = 7;
            } else if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) != 0) {
                CampSkillEntryPool* pool = work->entryPool;
                s32 selected = pool->selectedItem;
                if (selected < pool->itemCount) {
                    s32 index = selected + pool->firstVisibleItem;
                    u32 skillId = pool->items[index].skillId;
                    s16 priorPersona = gGlobalWork.heroPersona.equippedPersona;
                    datPersonaSetEquippedHeroPersona((s16)pool->items[index].personaIndex);
                    if (datGetSkillUseClass(skillId) != 2 && datGetPcSkillUsability(1, skillId) == 0 &&
                        datIsSkillUsableInCamp(skillId) == 1) {
                        H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
                        work->selectedKind = datGetSkillKind(skillId);
                        if (work->selectedKind != 3) {
                            if (work->selectedKind == 0) {
                                work->cursor = 0;
                            } else {
                                work->cursor = -2;
                            }
                            work->state = 8;
                        }
                    } else {
                        H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_ERROR);
                    }
                    datPersonaSetEquippedHeroPersona(priorPersona);
                }
            } else {
                CampSkillEntryPool* pool = work->entryPool;
                h_campUpdatePagedCursor(pool->itemCount, 5, &pool->firstVisibleItem, &pool->selectedItem);
            }
        }
        break;
    }
    case CAMP_SKILL_LIST_EXIT: {
        s32 index;
        s32 settled = 1;
        for (index = 0; index < 60; index++) {
            GsTransition* records = work->records;
            GsTransition* item = &records[index];
            if (item->enabled != 0) {
                if (h_permixefcStepTransition(item) != 0) {
                    h_campSkillDrawRecord(&work->records[index], index, work);
                }
                if (campDrawRecordAt(work->records, index)->elapsed != campDrawRecordAt(work->records, index)->end) {
                    settled = 0;
                }
            }
        }
        if (settled != 0) {
            return KWLNTASK_STOP;
        }
        break;
    }
    case CAMP_SKILL_REQUEST_TARGETS: {
        s32 index;
        for (index = 0; index < 60; index++) {
            GsTransition* records = work->records;
            GsTransition* item = &records[index];
            if (item->enabled != 0) {
                if (h_permixefcStepTransition(item) != 0) {
                    h_campSkillDrawRecord(&work->records[index], index, work);
                }
            }
        }
        if (h_campRequestRootMenuTransition(sCampMenuTask, CAMP_PAGE_SKILL_TARGETS) != 0) {
            h_campSkillOpenTargetList(work);
            work->state = 9;
        }
        break;
    }
    case CAMP_SKILL_TARGET_INPUT: {
        s32 index;
        s32 settled = 1;
        for (index = 0; index < 60; index++) {
            GsTransition* records = work->records;
            GsTransition* item = &records[index];
            if (item->enabled != 0) {
                if (h_permixefcStepTransition(item) != 0) {
                    h_campSkillDrawRecord(&work->records[index], index, work);
                }
                if (campDrawRecordAt(work->records, index)->elapsed != campDrawRecordAt(work->records, index)->end) {
                    settled = 0;
                }
            }
        }
        if (settled != 0) {
            s32 available;
            s32 oldCursor = work->cursor;
            if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) != 0) {
                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
                work->state = 10;
            } else if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) != 0) {
                CampSkillEntryPool* pool = work->entryPool;
                u32 skillId = pool->items[pool->selectedItem + pool->firstVisibleItem].skillId;
                if (work->selectedKind == 0) {
                    s32 member = work->partyIds[oldCursor];
                    if (K_FldEvent_IsCharNearHeroBeforeBtl(member) != 0 &&
                        datGetPcSkillNoEffectFlags(1, member, skillId, 0) == 0) {
                        H_Snd_PlaySeCue(HSND_BANK_SPU_BSE, 0, 3, 1);
                        h_campSkillUseSelectedOnTarget(work->entryPool, work->cursor);
                        work->state = 10;
                    } else {
                        H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_ERROR);
                    }
                } else {
                    s32 memberIndex;

                    available = 0;
                    for (memberIndex = 0; memberIndex < work->partyCount; memberIndex++) {
                        s32* idSlot = &work->partyIds[memberIndex];
                        s32 member = *idSlot;
                        if (K_FldEvent_IsCharNearHeroBeforeBtl(member) != 0 &&
                            datGetPcSkillNoEffectFlags(1, member, skillId, 0) == 0) {
                            available = 1;
                        }
                    }
                    if (available != 0) {
                        H_Snd_PlaySeCue(HSND_BANK_SPU_BSE, 0, 3, 1);
                        h_campSkillUseSelectedOnTarget(work->entryPool, -2);
                        work->state = 10;
                    } else {
                        H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_ERROR);
                    }
                }
            } else if (campDirectionRepeat(HPAD_BTN_UP)) {
                if (oldCursor != -2) {
                    if (oldCursor != 0) {
                        H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                        work->cursor--;
                    } else if (campDirectionFirstPress(HPAD_BTN_UP)) {
                        H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                        work->cursor = work->partyCount - 1;
                    }
                }
            } else if (campDirectionRepeat(HPAD_BTN_DOWN) && oldCursor != -2) {
                if (oldCursor != work->partyCount - 1) {
                    H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                    work->cursor++;
                } else if (campDirectionFirstPress(HPAD_BTN_DOWN)) {
                    H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                    work->cursor = 0;
                }
            }
            if (oldCursor != work->cursor) {
                h_campSkillMoveTargetHighlight(work, oldCursor);
            }
        }
        break;
    }
    case CAMP_SKILL_RETURN_LIST: {
        s32 index;
        for (index = 0; index < 60; index++) {
            GsTransition* records = work->records;
            GsTransition* item = &records[index];
            if (item->enabled != 0) {
                if (h_permixefcStepTransition(item) != 0) {
                    h_campSkillDrawRecord(&work->records[index], index, work);
                }
            }
        }
        if (h_campRequestRootMenuTransition(sCampMenuTask, CAMP_PAGE_SKILL_LIST) != 0) {
            h_campSkillCloseTargetList(work);
            work->state = 6;
        }
        break;
    }
    }
    return KWLNTASK_CONTINUE;
}
#pragma pop



/* Camp/data bridge functions at retail 0x001675B0-0x0016C2F0. */
#include "h_snd.h"
#include "Script/scrTraceCode.h"





typedef u8 undefined1;
typedef u16 undefined2;
typedef u32 undefined4;
typedef u64 undefined8;
typedef unsigned long ulong;
typedef struct CampFloatPair
{
    f32 x;
    f32 y;
} CampFloatPair;
typedef struct CampHelpPaths
{
    const char* paths[8];
} CampHelpPaths;
#define CAMP_PTR64(value) ((undefined8)(uintptr_t)(value))

/* Retail globals shared by the Camp bridge state machines. */
/* Retail accesses these flag words by absolute address. */

/* Data bridge globals initialized by datPsModelLoadTable/datParseItemTblFile. */

/* Unresolved retail helpers. Old-style declarations preserve the mixed-width
 * call ABI recovered from the stripped executable. */

extern void* h_campSystemUpdateFrStatusRootTask(KwlnTask* task);
extern void* h_campFrStatusUpdatePartyStatusRootTask(KwlnTask* task);
/* These task archive names are addressed absolutely by retail. */



typedef struct CampBridgeScreenWork
{
    u32 state;                 /* 0x00 */
    CampFloatPair origin;      /* 0x04: initial pair copied by the creator (callers pass 0) */
    s16 opacity;               /* 0x0c: 0xff once the fade-in completes */
    s16 pcId;                  /* 0x0e: pc id of the shown party member (creator param4): its persona is looked up by PC, not by hero slot */
    s16 fadeTimer;             /* 0x10 */
    s16 screenMode;            /* 0x12: creator param5 */
    s32 command;               /* 0x14 */
    u32 active;                /* 0x18 */
    s16 transitionKind;        /* 0x1c: creator param6 */
    u16 pad1e;                 /* 0x1e */
    u32 pad_20;            /* 0x20 */
    u32 pad_24;            /* 0x24 */
    KwlnTask* childTask;       /* 0x28 */
} CampBridgeScreenWork;

/* Work area for the 0x14-byte state task (the first five words overlap the
 * screen work above but carry different meanings). */
typedef struct CampBridgeStateWork
{
    u32 state;          /* 0x00 */
    u32 mode;           /* 0x04 */
    u32 setupTask;      /* 0x08 */
    KwlnTask* activeTask; /* 0x0c */
    u32 screenMode;     /* 0x10 */
} CampBridgeStateWork;

/* Work area allocated by h_campFrStatusUpdatePersonaDrawTask for the persona display child. */
typedef struct CampBridgePersonaDispWork
{
    u32 state;          /* 0x00 */
    u32 personaId;      /* 0x04 */
    u32 pad_08;     /* 0x08 */
    u32 mode;           /* 0x0c */
    f32 alpha;          /* 0x10 */
    f32 slideStep;      /* 0x14 */
    f32 slidePosition;  /* 0x18 */
    f32 depth;          /* 0x1c */
    void* parseRequest; /* 0x20 */
    HCdvd* cdvd;        /* 0x24 */
    void* resource;     /* 0x28 */
} CampBridgePersonaDispWork;

/* Work area allocated by h_campFrStatusCreateFrStatusFlashDrawTask (0x1c bytes). */
typedef struct CampBridgeBlendWork
{
    u32 state;       /* 0x00 */
    s32 timer;       /* 0x04 */
    u32 command;     /* 0x08. The last command the status flash accepted (h_campFrStatusRequestFlashAnimation) */
    u32 mode;        /* 0x0c */
    HCdvd* archive;  /* 0x10 */
    KwlnTask* sourceTask; /* 0x14 */
    KwlnTask* targetTask; /* 0x18 */
} CampBridgeBlendWork;


/* Work area used by h_campTradeUpdateEquipmentSwapDrawTask/h_campTradeDestroyEquipmentSwapDrawTask. */
typedef struct CampTargetLoadWork
{
    u32 state;                 /* +0x00 */
    u32 pad_04;            /* +0x04 */
    s32 frame;                 /* +0x08 */
    s32 pcId;                  /* +0x0c. Party member whose equipment is loaded (stored widened from an s16 pcId): the equipment owner opposite PC_HERO */
    void* archive;             /* +0x10 */
    MaestroBlobNode* resources[2]; /* +0x14 */
    CampEquipmentWork* listA;     /* +0x1c */
    CampEquipmentWork* listB;     /* +0x20 */
    void* childTask;           /* +0x24 */
} CampTargetLoadWork;

/* Work area used by h_campTradeUpdateItemDiscardDrawTask/h_campTradeDestroyItemDiscardDrawTask. */
typedef struct CampTargetMenuWork
{
    u32 state;                 /* +0x00 */
    u32 pad_04;            /* +0x04 */
    s32 frame;                 /* +0x08 */
    void* archive;             /* +0x0c */
    MaestroBlobNode* resources[2]; /* +0x10 */
    CampEquipmentWork* list;      /* +0x18 */
    void* childTask;           /* +0x1c */
    KwlnTask* resultTask;      /* +0x20: battle result item task (brItemCreateStockOverBgTask) */
} CampTargetMenuWork;


#undef h_campFrStatusCreatePersonaDrawTask




typedef struct CampSkillOuterWork
{
    u32 state;            /* 0x00 */
    u32 displayMode;      /* 0x04 */
    u32 pad_08;       /* 0x08 */
    s16 pcId;             /* 0x0c */
    s16 pad_0e;       /* 0x0e */
    u32 frame;            /* 0x10 */
    KwlnTask* child;      /* 0x14 */
    u8 pad_18[4];
    void* archives[3];    /* 0x1c */
    void* entryPool;      /* 0x28 */
    u32 scrolling;        /* 0x2c */
    HCdvd* cdvd;          /* 0x30 */
    u32 pad_34;      /* 0x34 */
    void* records;       /* 0x38 */
    u8 pad_3c[0x14];  /* 0x3c */
} CampSkillOuterWork;

typedef char CampSkillOuterWorkSizeCheck[sizeof(CampSkillOuterWork) == 0x50 ? 1 : -1];

/* measured: retail forms archive slots base first (typed form nd 2 -> 0, same 244 bytes). */
#pragma push
#pragma opt_loop_invariants on
/* Destroy callback of the Skill page draw task: releases its cdvd request and sprite pack and frees the work. */
// FUN_001616d0
void h_campSkillDestroySkillDrawTask(KwlnTask* task)
{
    CampSystemDrawWork* work;
    int i;

    work = task->workData;
    if (work->records != NULL) {
        RwFree(work->records);
    }
    work->records = NULL;
    if (work->entryPool != NULL) {
        RwFree(work->entryPool);
    }
    work->entryPool = NULL;
    for (i = 0; i < 3; i++) {
        if (work->archives[i] != NULL) {
            campD8FreeSpritePack(work->archives[i]);
        }
        work->archives[i] = NULL;
        gCampScreenSprites[i] = NULL;
    }
    if (work->cdvd != NULL) {
        H_Cdvd_Destroy(work->cdvd);
    }
    work->cdvd = NULL;
    RwFree(work);
}
#pragma pop


typedef struct CampSkillInnerWork
{
    u32 state;            /* 0x00 */
    u32 displayMode;      /* 0x04 */
    s32 pcId;             /* 0x08 */
    u32 command;          /* 0x0c */
    s32 category;         /* 0x10 */
    u32 commandFlags;     /* 0x14 */
    HCdvd* archive;       /* 0x18 */
    void* archiveParser;  /* 0x1c */
    MaestroBlobNode* resource0;  /* 0x20 */
    MaestroBlobNode* resource1;  /* 0x24 */
    void* parserState;    /* 0x28 */
    GsTransition* listRecords;     /* 0x2c */
    GsTransition* detailRecords;   /* 0x30 */
    CampEquipmentWork* detailData; /* 0x34 */
} CampSkillInnerWork;

typedef struct CampSkillSelectorWork
{
    u32 state;            /* 0x00 */
    u32 displayMode;      /* 0x04 */
    s16 pcId;             /* 0x08 */
    s16 pad_0a;       /* 0x0a */
    u8 pad_0c[4];
    u32 frame;            /* 0x10 */
    KwlnTask* child;      /* 0x14 */
    u8 pad_18[0x0c];
    s16 characterIds[9];    /* 0x24 */
    s16 pad_36;         /* 0x36 */
    s16 count;              /* 0x38 */
    s16 selected;           /* 0x3a */
    u32 transition;         /* 0x3c */
    f32 scrollX;            /* 0x40 */
    f32 scrollY;            /* 0x44 */
} CampSkillSelectorWork;


extern void* h_campSkillUpdateSkillDrawTask(KwlnTask* task);
extern void h_campDestroyPcKaniControlTask(KwlnTask* task);
extern void h_campPersonaDestroyKaniControlTask(KwlnTask* task);
extern KwlnTask* h_campFrStatusCreatePersonaDrawTask(KwlnTask* parent, u32 priority, CampFloatPair origin,
                              s16 pcId, s16 screenMode, s16 transitionKind, f32 unused);
extern u32 h_campFrStatusGetFlashDrawCommand(KwlnTask* task);
extern void h_campFrStatusRequestFlashAnimation(KwlnTask* task, s32 command);

extern KwlnTask* h_campFrStatusCreatePartyStatusDrawTask(KwlnTask* parent, u32 priority, s16 pcId,
                              u32 mode, u32 displayMode);
extern s32 h_campFrStatusGetPartyStatusCommand(KwlnTask* task);
extern void h_campFrStatusBeginPartyStatusClose(KwlnTask* task);
extern void h_campFrStatusBeginPartyStatusSlideOut(KwlnTask* task);


typedef void (*CampSkillSpriteCall)(void* owner, void* atlas, s32 tile,
                                    u32 alpha, f32 x, f32 y, f32 depth);
typedef void (*CampSkillTintSpriteCall)(void* owner, void* atlas, s32 tile,
                                        u32 alpha, u32 red, u32 green,
                                        u32 blue, f32 x, f32 y, f32 depth);
typedef void (*CampSkillTextCall)(f32 depth, s32 x, s32 y, s32 color,
                                  s32 font, s32 alignment, const char* text,
                                  s32 maxWidth, s32 shadow);
typedef void (*CampSkillValueCall)(f32 depth, s32 x, s32 y, s32 color,
                                   s32 style, s32 font, s32 alignment,
                                   u32 value);


/* Retail: 9-case jump table (@542 = 0x7b6210); case bodies laid out 2,3,4,5,0,7,8
   with 1 and 6 empty. Reconstructed W297: object 4560B -> 5520B of a 5536B window.
   Residual (nd597) is one register-coloring artifact: MWCC coalesces the four
   per-case `id` locals into a single web that then wins $s0, rotating work/record
   from retail's $s0/$s1 to $s1/$s2 and cascading through every record-relative row.
   Retail keeps them separate ($s6 in cases 2/3, $s4 in cases 4/5), which per-case
   scoping alone does not reproduce. */
/* opt_lifetimes on: off nd1392/5520B -> on nd1174/5520B; retained. */
// FUN_001617D0
KwlnTask* h_campSkillCreateSkillDrawTask(KwlnTask* parent, u32 priority)
{
    KwlnTask* task;
    CampSystemDrawWork* work;

    work = (CampSystemDrawWork*)RwCalloc(1, sizeof(CampSystemDrawWork), 0x40000);
    if (work == NULL) {
        return NULL;
    }
    task = kwlnTaskCreate(parent, "H_NewCampSkillDraw", priority,
                          h_campSkillUpdateSkillDrawTask,
                          h_campSkillDestroySkillDrawTask, work);
    if (task == NULL) {
        return NULL;
    }
    work->cdvd = H_Cdvd_Request("camp/camp_skil.pak", HCDVD_FILEARCHIVE);
    return task;
}
/* Work of the status screen's per-member view task (0x30 bytes, created by the status root in mode 0; the pages are the member's status / equipment
 * and persona screens, not a social-link or hero persona list). */
typedef struct CampSocialScreenWork
{
    u32 state;            // 0x00
    u32 childKind;        // 0x04. 0: member status / equipment page (h_campFrStatusCreatePartyStatusDrawTask), 1: member persona page (h_campFrStatusCreatePersonaDrawTask); both created and polled for the same pcId
    u8 pad_08[4];     // 0x08
    u32 pcId;             // 0x0c. Party member shown (low half read as s16)
    s32 fadeFrame;        // 0x10. Banner fade-in frame, 0..10
    KwlnTask* child;      // 0x14
    u8 pad_18[0x0c];  // 0x18
    f32 bannerX;          // 0x24. Scrolling banner position
    f32 bannerY;          // 0x28
    u32 bannerVisible;    // 0x2c
} CampSocialScreenWork;

/* h_campCreatePcKaniControlTask for a given party member: the panel transition task of PCID. */
static inline KwlnTask* campCreatePanelTransitionFor(KwlnTask* parent, s16 pcId)
{
    CampPanelTransitionWork* work;
    KwlnTask* task;

    work = RwCalloc(1, sizeof(*work), 0x40000);
    if (work == NULL) {
        return NULL;
    }
    task = kwlnTaskCreate(parent, "h_camp_pc_kani_control", KWLN_PRIO_ETC_DRAW_PLUS_2,
                          h_campUpdatePanelTransition, h_campDestroyPcKaniControlTask, work);
    if (task == NULL) {
        return NULL;
    }
    work->page = 0;
    work->pcId = pcId;
    return task;
}

/* h_campPersonaCreateKaniControlTask for a given party member. */
static inline KwlnTask* campCreatePersonaKaniFor(KwlnTask* parent, DatPersonaWork* persona, s16 pcId)
{
    CampPersonaKaniWork* workData;
    KwlnTask* task;

    workData = (CampPersonaKaniWork*)RwCalloc(1, sizeof(CampPersonaKaniWork), 0x40000);
    if (workData == NULL) {
        return NULL;
    }
    task = kwlnTaskCreate(parent, "h_camp_persona_kani_control", KWLN_PRIO_ETC_DRAW_PLUS_2, h_campUpdatePersonaKaniControlTask,
                          h_campPersonaDestroyKaniControlTask, workData);
    if (task == NULL) {
        return NULL;
    }
    workData->command = 0;
    workData->persona = persona;
    workData->pcId = pcId;
    return task;
}

// FUN_001618A0
void* h_campSystemUpdateFrStatusRootTask(KwlnTask* task)
{
    CampSocialScreenWork* work;
    /* Retail passes the unset s5 as the sprite parent, which campD8DrawSprite ignores. */
    MaestroRenderNode* inheritedParent;
    s32 status;
    s32 alpha;

    work = task->workData;
    switch (work->state) {
    case 0:
        sCampPanelTransitionTask = campCreatePanelTransitionFor(task, work->pcId);
        sCampKaniControlTask = campCreatePersonaKaniFor(task, datPersonaGetByPcId(work->pcId), work->pcId);
        work->childKind = 0;
        work->child = h_campFrStatusCreatePartyStatusDrawTask(task, KWLN_PRIO_ETC_DRAW_MINUS_1, work->pcId, 0, 0);
        work->bannerX = 320.0f;
        work->bannerY = 0.0f;
        work->state = 1;
        break;
    case 1:
        if (h_campFrStatusGetFlashDrawCommand(sCampFrStatusFlashTask) != 0) {
            work->fadeFrame = 0;
            work->bannerVisible = 1;
            work->state = 2;
        }
        break;
    case CAMP_MEMBER_ROOT_POLL_CHILD:
        if (work->childKind == 0) {
            status = h_campFrStatusGetPartyStatusCommand(work->child);
        } else {
            status = h_campFrStatusGetPersonaCommand(work->child);
        }
        if (status == -1) {
            switch (work->childKind) {
            case 0:
                h_campFrStatusBeginPartyStatusClose(work->child);
                break;
            case 1:
                h_campFrStatusBeginPersonaClose(work->child);
                break;
            }
            h_campFrStatusRequestFlashAnimation(sCampFrStatusFlashTask, CAMP_MEMBER_CMD_FADE_SOURCE);
            work->bannerVisible = 0;
            work->state = 5;
        } else if (status == 1) {
            work->state = 3;
        }
        break;
    case CAMP_MEMBER_ROOT_SWITCH_PAGE:
        switch (work->childKind) {
        case 0: {
            CampFloatPair origin;
            h_campFrStatusBeginPartyStatusSlideOut(work->child);
            origin.x = 0.0f;
            origin.y = 0.0f;
            work->childKind = 1;
            work->child = h_campFrStatusCreatePersonaDrawTask(task, 0x18be, origin, work->pcId, 0, 0, 0.0f);
            break;
        }
        case 1:
            h_campFrStatusBeginPersonaSlideOut(work->child);
            work->childKind = 0;
            work->child = h_campFrStatusCreatePartyStatusDrawTask(task, KWLN_PRIO_ETC_DRAW_MINUS_1, work->pcId, 0, 1);
            break;
        }
        work->state = 2;
        break;
    case CAMP_MEMBER_ROOT_WAIT_CHILD_EXIT:
        if (kwlnTaskGetState(work->child) == KWLNTASK_STATE_DESTROY) {
            return KWLNTASK_STOP;
        }
        break;
    }
    if (work->bannerVisible != 0) {
        work->fadeFrame++;
        if (work->fadeFrame >= 10) {
            work->fadeFrame = 10;
        }
        alpha = 0xff - work->fadeFrame * 0xff / 10;
        campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_STATUS04], 0, work->bannerX, work->bannerY, alpha, 100.0f);
        if (work->bannerX < 0.0f) {
            campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_STATUS04], 0, 640.0f + work->bannerX, work->bannerY, alpha,
                          100.0f);
        }
        work->bannerX -= 1.0f;
        if (work->bannerX < -640.0f) {
            work->bannerX += 640.0f;
        }
    }
    return NULL;
}
// FUN_00161D60
void h_campSystemDestroyFrStatusRootTask(KwlnTask* task)
{
    RwFree(task->workData);
}
// FUN_00161D90
void h_campDrawFrStatusEquipmentRecord(GsTransition* record, s32 recordIndex, CampSkillInnerWork* work)
{
    char text[256];
    CampPair digits;
    /* The prologue saves but does not set s5. Retail passes it to 001159f0/00115bc0,
       both of which ignore their first argument (the sprite parent). */
    MaestroRenderNode* inheritedParent;

    switch (recordIndex) {
    case 2: {
        s32 attack = datGetEquipmentAttack(work->pcId, datGetEquipmentIdx(work->pcId, EQUIPMENT_TYPE_WEAPON));
        s32 accuracy = datGetEquipmentAccuracy(work->pcId, datGetEquipmentIdx(work->pcId, EQUIPMENT_TYPE_WEAPON));
        campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_STATUS01], 0x24, record->position.x - 15.0f,
                      4.0f + record->position.y, record->fadeAmount, record->depth);
        if (work->category == 0 && work->commandFlags == 0) {
            s32 equipment;
            s16 id;

            campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_STATUS01], 0x2a, record->position.x - 15.0f,
                          record->position.y - 3.0f, record->fadeAmount, record->depth);
            equipment = datGetEquipmentIdx(work->pcId, EQUIPMENT_TYPE_WEAPON);
            campD8DrawSpriteTinted(inheritedParent, gCampResources[CAMP_RES_ICON01], h_campGetEquipmentTypeIconIndex(datGetEquipmentType(work->pcId, equipment)) * 2,
                          record->position.x, record->position.y, record->fadeAmount, 0x20, 0x43, 0x78, record->depth);
            id = datGetEquipmentId(work->pcId, equipment);
            {
                s32 effect = datGetEquipmentRank(work->pcId, equipment);
                const char* name = datGetItemName(id, effect);
                sprintf(text, sCampHpNameFormat, name);
            }
            {
                u32 color = 0xff - record->fadeAmount;
                color |= 0xffffff00u;
                frFontDrawTextWidthScaled((s32)(40.0f + record->position.x),
                                     (s32)(11.0f + record->position.y), record->depth,
                                     color, 10, 1, text, FRFONT_ALIGN_UP_30_PERCENT_HEIGHT, 0x76);
            }
            campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_STATUS01], 0x26, 247.0f + record->position.x,
                          7.0f + record->position.y, record->fadeAmount, record->depth);
            digits.x = 284.0f + record->position.x;
            digits.y = 14.0f + record->position.y;
            h_campDrawSpriteNumber(H_Maestro_GetCampFontSpritePack(2), 0xb, digits, (s32)record->depth,
                         0xff, 0xff, 0xff, record->fadeAmount, attack, 3);
            campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_STATUS01], 0x27, 348.0f + record->position.x,
                          7.0f + record->position.y, record->fadeAmount, record->depth);
            digits.x = 385.0f + record->position.x;
            digits.y = 14.0f + record->position.y;
            h_campDrawSpriteNumber(H_Maestro_GetCampFontSpritePack(2), 0xb, digits, (s32)record->depth,
                         0xff, 0xff, 0xff, record->fadeAmount, accuracy, 3);
            return;
        }
        {
            s32 equipment;
            s16 id;

            equipment = datGetEquipmentIdx(work->pcId, EQUIPMENT_TYPE_WEAPON);
            campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_ICON01], h_campGetEquipmentTypeIconIndex(datGetEquipmentType(work->pcId, equipment)) * 2 + 1,
                          record->position.x, record->position.y, record->fadeAmount, record->depth);
            id = datGetEquipmentId(work->pcId, equipment);
            {
                s32 effect = datGetEquipmentRank(work->pcId, equipment);
                const char* name = datGetItemName(id, effect);
                sprintf(text, sCampHpNameFormat, name);
            }
            {
                u32 color = 0xff - record->fadeAmount;
                color |= 0xffffff00u;
                frFontDrawTextWidthScaled((s32)(40.0f + record->position.x),
                                     (s32)(11.0f + record->position.y), record->depth,
                                     color, 6, 1, text, FRFONT_ALIGN_UP_30_PERCENT_HEIGHT, 0x76);
            }
            campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_STATUS01], 0x20, 247.0f + record->position.x,
                          7.0f + record->position.y, record->fadeAmount, record->depth);
            digits.x = 284.0f + record->position.x;
            digits.y = 14.0f + record->position.y;
            h_campDrawSpriteNumber(H_Maestro_GetCampFontSpritePack(1), 0xb, digits, (s32)record->depth,
                         0xff, 0xff, 0xff, record->fadeAmount, attack, 3);
            campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_STATUS01], 0x21, 348.0f + record->position.x,
                          7.0f + record->position.y, record->fadeAmount, record->depth);
            digits.x = 385.0f + record->position.x;
            digits.y = 14.0f + record->position.y;
            h_campDrawSpriteNumber(H_Maestro_GetCampFontSpritePack(1), 0xb, digits, (s32)record->depth,
                         0xff, 0xff, 0xff, record->fadeAmount, accuracy, 3);
        }
        return;
    }
    case 3: {
        s32 defense = datGetEquipmentDefense(work->pcId, datGetEquipmentIdx(work->pcId, EQUIPMENT_TYPE_ARMOR));
        campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_STATUS01], 0x24, record->position.x - 15.0f,
                      4.0f + record->position.y, record->fadeAmount, record->depth);
        if (work->category == 1 && work->commandFlags == 0) {
            s32 equipment;
            s16 id;

            campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_STATUS01], 0x2a, record->position.x - 15.0f,
                          record->position.y - 3.0f, record->fadeAmount, record->depth);
            equipment = datGetEquipmentIdx(work->pcId, EQUIPMENT_TYPE_ARMOR);
            campD8DrawSpriteTinted(inheritedParent, gCampResources[CAMP_RES_ICON01], h_campGetEquipmentTypeIconIndex(datGetEquipmentType(work->pcId, equipment)) * 2,
                          record->position.x, record->position.y, record->fadeAmount, 0x20, 0x43, 0x78, record->depth);
            id = datGetEquipmentId(work->pcId, equipment);
            {
                s32 effect = datGetEquipmentRank(work->pcId, equipment);
                const char* name = datGetItemName(id, effect);
                sprintf(text, sCampHpNameFormat, name);
            }
            {
                u32 color = 0xff - record->fadeAmount;
                color |= 0xffffff00u;
                frFontDrawTextWidthScaled((s32)(40.0f + record->position.x),
                                     (s32)(11.0f + record->position.y), record->depth,
                                     color, 10, 1, text, FRFONT_ALIGN_UP_30_PERCENT_HEIGHT, 0x76);
            }
            campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_STATUS01], 0x28, 247.0f + record->position.x,
                          7.0f + record->position.y, record->fadeAmount, record->depth);
            digits.x = 284.0f + record->position.x;
            digits.y = 14.0f + record->position.y;
            h_campDrawSpriteNumber(H_Maestro_GetCampFontSpritePack(2), 0xb, digits, (s32)record->depth,
                         0xff, 0xff, 0xff, record->fadeAmount, defense, 3);
            return;
        }
        {
            s32 equipment;
            s16 id;

            equipment = datGetEquipmentIdx(work->pcId, EQUIPMENT_TYPE_ARMOR);
            campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_ICON01], h_campGetEquipmentTypeIconIndex(datGetEquipmentType(work->pcId, equipment)) * 2 + 1,
                          record->position.x, record->position.y, record->fadeAmount, record->depth);
            id = datGetEquipmentId(work->pcId, equipment);
            {
                s32 effect = datGetEquipmentRank(work->pcId, equipment);
                const char* name = datGetItemName(id, effect);
                sprintf(text, sCampHpNameFormat, name);
            }
            {
                u32 color = 0xff - record->fadeAmount;
                color |= 0xffffff00u;
                frFontDrawTextWidthScaled((s32)(40.0f + record->position.x),
                                     (s32)(11.0f + record->position.y), record->depth,
                                     color, 6, 1, text, FRFONT_ALIGN_UP_30_PERCENT_HEIGHT, 0x76);
            }
            campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_STATUS01], 0x22, 247.0f + record->position.x,
                          7.0f + record->position.y, record->fadeAmount, record->depth);
            digits.x = 284.0f + record->position.x;
            digits.y = 14.0f + record->position.y;
            h_campDrawSpriteNumber(H_Maestro_GetCampFontSpritePack(1), 0xb, digits, (s32)record->depth,
                         0xff, 0xff, 0xff, record->fadeAmount, defense, 3);
        }
        return;
    }
    case 4: {
        s32 evasion = datGetEquipmentEvasion(work->pcId, datGetEquipmentIdx(work->pcId, EQUIPMENT_TYPE_BOOTS));
        campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_STATUS01], 0x24, record->position.x - 15.0f,
                      4.0f + record->position.y, record->fadeAmount, record->depth);
        if (work->category == EQUIPMENT_TYPE_BOOTS && work->commandFlags == 0) {
            s32 equipment;
            s16 id;

            campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_STATUS01], 0x2a, record->position.x - 15.0f,
                          record->position.y - 3.0f, record->fadeAmount, record->depth);
            equipment = datGetEquipmentIdx(work->pcId, EQUIPMENT_TYPE_BOOTS);
            campD8DrawSpriteTinted(inheritedParent, gCampResources[CAMP_RES_ICON01], h_campGetEquipmentTypeIconIndex(datGetEquipmentType(work->pcId, equipment)) * 2,
                          record->position.x, record->position.y, record->fadeAmount, 0x20, 0x43, 0x78, record->depth);
            id = datGetEquipmentId(work->pcId, equipment);
            {
                s32 effect = datGetEquipmentRank(work->pcId, equipment);
                const char* name = datGetItemName(id, effect);
                sprintf(text, sCampHpNameFormat, name);
            }
            {
                u32 color = 0xff - record->fadeAmount;
                color |= 0xffffff00u;
                frFontDrawTextWidthScaled((s32)(40.0f + record->position.x),
                                     (s32)(11.0f + record->position.y), record->depth,
                                     color, 10, 1, text, FRFONT_ALIGN_UP_30_PERCENT_HEIGHT, 0x76);
            }
            campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_STATUS01], 0x29, 247.0f + record->position.x,
                          7.0f + record->position.y, record->fadeAmount, record->depth);
            digits.x = 284.0f + record->position.x;
            digits.y = 14.0f + record->position.y;
            h_campDrawSpriteNumber(H_Maestro_GetCampFontSpritePack(2), 0xb, digits, (s32)record->depth,
                         0xff, 0xff, 0xff, record->fadeAmount, evasion, 3);
            return;
        }
        {
            s32 equipment;
            s16 id;

            equipment = datGetEquipmentIdx(work->pcId, EQUIPMENT_TYPE_BOOTS);
            campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_ICON01], h_campGetEquipmentTypeIconIndex(datGetEquipmentType(work->pcId, equipment)) * 2 + 1,
                          record->position.x, record->position.y, record->fadeAmount, record->depth);
            id = datGetEquipmentId(work->pcId, equipment);
            {
                s32 effect = datGetEquipmentRank(work->pcId, equipment);
                const char* name = datGetItemName(id, effect);
                sprintf(text, sCampHpNameFormat, name);
            }
            {
                u32 color = 0xff - record->fadeAmount;
                color |= 0xffffff00u;
                frFontDrawTextWidthScaled((s32)(40.0f + record->position.x),
                                     (s32)(11.0f + record->position.y), record->depth,
                                     color, 6, 1, text, FRFONT_ALIGN_UP_30_PERCENT_HEIGHT, 0x76);
            }
            campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_STATUS01], 0x23, 247.0f + record->position.x,
                          7.0f + record->position.y, record->fadeAmount, record->depth);
            digits.x = 284.0f + record->position.x;
            digits.y = 14.0f + record->position.y;
            h_campDrawSpriteNumber(H_Maestro_GetCampFontSpritePack(1), 0xb, digits, (s32)record->depth,
                         0xff, 0xff, 0xff, record->fadeAmount, evasion, 3);
        }
        return;
    }
    case 5: {
        campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_STATUS01], 0x24, record->position.x - 15.0f,
                      4.0f + record->position.y, record->fadeAmount, record->depth);
        if (work->category == EQUIPMENT_TYPE_ACCESSORY && work->commandFlags == 0) {
            s32 equipment;
            s16 id;

            campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_STATUS01], 0x2a, record->position.x - 15.0f,
                          record->position.y - 3.0f, record->fadeAmount, record->depth);
            equipment = datGetEquipmentIdx(work->pcId, EQUIPMENT_TYPE_ACCESSORY);
            campD8DrawSpriteTinted(inheritedParent, gCampResources[CAMP_RES_ICON01], h_campGetEquipmentTypeIconIndex(datGetEquipmentType(work->pcId, equipment)) * 2,
                          record->position.x, record->position.y, record->fadeAmount, 0x20, 0x43, 0x78, record->depth);
            id = datGetEquipmentId(work->pcId, equipment);
            {
                s32 effect = datGetEquipmentRank(work->pcId, equipment);
                const char* name = datGetItemName(id, effect);
                sprintf(text, sCampHpNameFormat, name);
            }
            {
                u32 color = 0xff - record->fadeAmount;
                color |= 0xffffff00u;
                frFontDrawTextWidthScaled((s32)(40.0f + record->position.x),
                                     (s32)(11.0f + record->position.y), record->depth,
                                     color, 10, 1, text, FRFONT_ALIGN_UP_30_PERCENT_HEIGHT, 0x76);
            }
            return;
        }
        {
            s32 equipment;
            s16 id;

            equipment = datGetEquipmentIdx(work->pcId, EQUIPMENT_TYPE_ACCESSORY);
            campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_ICON01], h_campGetEquipmentTypeIconIndex(datGetEquipmentType(work->pcId, equipment)) * 2 + 1,
                          record->position.x, record->position.y, record->fadeAmount, record->depth);
            id = datGetEquipmentId(work->pcId, equipment);
            {
                s32 effect = datGetEquipmentRank(work->pcId, equipment);
                const char* name = datGetItemName(id, effect);
                sprintf(text, sCampHpNameFormat, name);
            }
            {
                u32 color = 0xff - record->fadeAmount;
                color |= 0xffffff00u;
                frFontDrawTextWidthScaled((s32)(40.0f + record->position.x),
                                     (s32)(11.0f + record->position.y), record->depth,
                                     color, 6, 1, text, FRFONT_ALIGN_UP_30_PERCENT_HEIGHT, 0x76);
            }
        }
        return;
    }
    case 0: {
        u32 color = 0xff - record->fadeAmount;
        f32 y;

        color |= 0xffffff00u;
        H_Maestro_DrawTexturedRect(record->depth, color, record->position.x, record->position.y,
                      512, 1024, work->archiveParser);
        y = record->position.y;
        if (y < -616.0f) {
            H_Maestro_DrawTexturedRect(record->depth, color, record->position.x, 40.0f + (1024.0f + y),
                          512, 1024, work->archiveParser);
        }
        record->endPos.y -= 1.0f;
        if (record->endPos.y < -1064.0f) {
            record->endPos.y = 0.0f;
        }
        break;
    }
    case 7:
        campD8DrawSprite(inheritedParent, work->resource0, 1, record->position.x, record->position.y,
                      record->fadeAmount, record->depth);
        return;
    case 8:
        if (work->commandFlags != 0) {
            campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_HELP06], 8, 182.0f + record->position.x,
                          record->position.y, record->fadeAmount, record->depth);
            campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_HELP06], 4, 342.0f + record->position.x,
                          record->position.y, record->fadeAmount, record->depth);
            campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_HELP06], 1, 561.0f + record->position.x,
                          record->position.y, record->fadeAmount, record->depth);
            return;
        }
        campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_HELP06], 4, 232.0f + record->position.x,
                      record->position.y, record->fadeAmount, record->depth);
        campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_HELP06], 2, 451.0f + record->position.x,
                      record->position.y, record->fadeAmount, record->depth);
        campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_HELP06], 1, 561.0f + record->position.x,
                      record->position.y, record->fadeAmount, record->depth);
        break;
    }
}

/* measured: h_campDrawFrStatusChangeListRecord nd 63 -> 0 (opt_loop_invariants: base-first stat-entry addresses). */
#pragma push
#pragma opt_loop_invariants on
// FUN_00163330
void h_campDrawFrStatusChangeListRecord(GsTransition* record, s32 recordIndex, CampSkillInnerWork* work)
{
    char text[256];
    CampPair digits;
    /* Case 4 builds its sprite here; the other cases pass the unset s4 to 001159f0/00115bc0,
       both of which ignore their first argument (the sprite parent). */
    MaestroRenderNode* inheritedParent;

    switch (recordIndex) {
    case 0:
        campD8DrawSprite(inheritedParent, work->resource1, 0x17, record->position.x, record->position.y,
                      (u8)record->fadeAmount, record->depth);
        break;
    case 1:
        datGetEquipmentIdx(work->pcId, work->category);
        switch (work->category) {
        case 0:
            campD8DrawSprite(inheritedParent, work->resource1, 0x12, record->position.x, record->position.y,
                          (u8)record->fadeAmount, record->depth);
            campD8DrawSprite(inheritedParent, work->resource1, 0x15, 89.0f + record->position.x, record->position.y,
                          (u8)record->fadeAmount, record->depth);
            break;
        case 1:
            campD8DrawSprite(inheritedParent, work->resource1, 0x13, 4.0f + record->position.x,
                          record->position.y, (u8)record->fadeAmount, record->depth);
            break;
        case EQUIPMENT_TYPE_BOOTS:
            campD8DrawSprite(inheritedParent, work->resource1, 0x14, 4.0f + record->position.x,
                          record->position.y, (u8)record->fadeAmount, record->depth);
            break;
        }
        break;
    case 2: {
        s32 equipment = datGetEquipmentIdx(work->pcId, work->category);
        s32 icon = h_campGetEquipmentTypeIconIndex(datGetEquipmentType(work->pcId, equipment));
        s16 id = datGetEquipmentId(work->pcId, equipment);
        {
            s32 effect = datGetEquipmentRank(work->pcId, equipment);
            const char* name = datGetItemName(id, effect);
            sprintf(text, sCampHpNameFormat, name);
        }

        switch (work->category) {
        case 0:
            campD8DrawSprite(inheritedParent, work->resource1, 0x18, record->position.x, record->position.y,
                          (u8)record->fadeAmount, record->depth);
            campD8DrawSprite(inheritedParent, work->resource1, 0, 19.0f + record->position.x, 6.0f + record->position.y,
                          (u8)record->fadeAmount, record->depth);
            campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_ICON01], icon * 2 + 1, 130.0f + record->position.x, 1.0f + record->position.y,
                          (u8)record->fadeAmount, record->depth);
            {
                u32 color = 0xff - record->fadeAmount;
                color |= 0xffffff00u;
                frFontDrawText((s32)(170.0f + record->position.x), (s32)(10.0f + record->position.y), record->depth,
                            color, 6, 1, text, FRFONT_ALIGN_UP_30_PERCENT_HEIGHT, 0);
            }
            digits.x = 434.0f + record->position.x;
            digits.y = 15.0f + record->position.y;
            h_campDrawSpriteNumber(H_Maestro_GetCampFontSpritePack(1), 0xb, digits, (s32)record->depth,
                         0xff, 0xff, 0xff, record->fadeAmount, datGetEquipmentAttack(work->pcId, equipment), 3);
            digits.x = 525.0f + record->position.x;
            digits.y = 15.0f + record->position.y;
            h_campDrawSpriteNumber(H_Maestro_GetCampFontSpritePack(1), 0xb, digits, (s32)record->depth,
                         0xff, 0xff, 0xff, record->fadeAmount, datGetEquipmentAccuracy(work->pcId, equipment), 3);
            break;
        case 1:
            campD8DrawSprite(inheritedParent, work->resource1, 0x18, record->position.x, record->position.y,
                          (u8)record->fadeAmount, record->depth);
            campD8DrawSprite(inheritedParent, work->resource1, 2, 19.0f + record->position.x, 6.0f + record->position.y,
                          (u8)record->fadeAmount, record->depth);
            campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_ICON01], icon * 2 + 1, 130.0f + record->position.x, 1.0f + record->position.y,
                          (u8)record->fadeAmount, record->depth);
            {
                u32 color = 0xff - record->fadeAmount;
                color |= 0xffffff00u;
                frFontDrawText((s32)(170.0f + record->position.x), (s32)(10.0f + record->position.y), record->depth,
                            color, 6, 1, text, FRFONT_ALIGN_UP_30_PERCENT_HEIGHT, 0);
            }
            digits.x = 434.0f + record->position.x;
            digits.y = 15.0f + record->position.y;
            h_campDrawSpriteNumber(H_Maestro_GetCampFontSpritePack(1), 0xb, digits, (s32)record->depth,
                         0xff, 0xff, 0xff, record->fadeAmount, datGetEquipmentDefense(work->pcId, equipment), 3);
            break;
        case EQUIPMENT_TYPE_BOOTS:
            campD8DrawSprite(inheritedParent, work->resource1, 0x18, record->position.x, record->position.y,
                          (u8)record->fadeAmount, record->depth);
            campD8DrawSprite(inheritedParent, work->resource1, 4, 19.0f + record->position.x, 6.0f + record->position.y,
                          (u8)record->fadeAmount, record->depth);
            campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_ICON01], icon * 2 + 1, 130.0f + record->position.x, 1.0f + record->position.y,
                          (u8)record->fadeAmount, record->depth);
            {
                u32 color = 0xff - record->fadeAmount;
                color |= 0xffffff00u;
                frFontDrawText((s32)(170.0f + record->position.x), (s32)(10.0f + record->position.y), record->depth,
                            color, 6, 1, text, FRFONT_ALIGN_UP_30_PERCENT_HEIGHT, 0);
            }
            digits.x = 434.0f + record->position.x;
            digits.y = 15.0f + record->position.y;
            h_campDrawSpriteNumber(H_Maestro_GetCampFontSpritePack(1), 0xb, digits, (s32)record->depth,
                         0xff, 0xff, 0xff, record->fadeAmount, datGetEquipmentEvasion(work->pcId, equipment), 3);
            break;
        case EQUIPMENT_TYPE_ACCESSORY:
            campD8DrawSprite(inheritedParent, work->resource1, 0x18, record->position.x, record->position.y,
                          (u8)record->fadeAmount, record->depth);
            campD8DrawSprite(inheritedParent, work->resource1, 6, 19.0f + record->position.x, 6.0f + record->position.y,
                          (u8)record->fadeAmount, record->depth);
            campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_ICON01], icon * 2 + 1, 130.0f + record->position.x, 1.0f + record->position.y,
                          (u8)record->fadeAmount, record->depth);
            {
                u32 color = 0xff - record->fadeAmount;
                color |= 0xffffff00u;
                frFontDrawText((s32)(170.0f + record->position.x), (s32)(10.0f + record->position.y), record->depth,
                            color, 6, 1, text, FRFONT_ALIGN_UP_30_PERCENT_HEIGHT, 0);
            }
            break;
        }
        break;
    }
    case 3: {
        s32 equipment;
        s32 oldAttack;
        s32 oldAccuracy;
        s32 oldDefense;
        s32 oldEvasion;
        s32 overflow;
        s32 thumbY;
        u8 red, green, blue;
        s32 rowY;
        s32 row;

        campD8DrawSprite(inheritedParent, work->resource1, 0x27, 483.0f + record->position.x,
                      1.0f + record->position.y, (u8)record->fadeAmount, record->depth);
        overflow = work->detailData->entryCount - 5;
        if (overflow > 0) {
            thumbY = work->detailData->firstVisibleEntry * 90;
            thumbY /= overflow;
        } else {
            thumbY = 0;
        }
        campD8DrawSprite(inheritedParent, work->resource1, 0x28, 483.0f + record->position.x,
                      3.0f + record->position.y + (f32)thumbY, (u8)record->fadeAmount, record->depth);
        equipment = datGetEquipmentIdx(work->pcId, work->category);
        switch (work->category) {
        case 0:
            oldAttack = datGetEquipmentAttack(work->pcId, equipment);
            oldAccuracy = datGetEquipmentAccuracy(work->pcId, equipment);
            break;
        case 1:
            oldDefense = datGetEquipmentDefense(work->pcId, equipment);
            break;
        case EQUIPMENT_TYPE_BOOTS:
            oldEvasion = datGetEquipmentEvasion(work->pcId, equipment);
            break;
        }
        for (row = 0; row < 5; row++) {
            if (work->detailData->firstVisibleEntry + row < work->detailData->entryCount) {
                s32 icon;
                s32 selected;
                s32 textMode;
                s32 iconOffset;
                s32 font;
                s32 betterTile;
                s32 worseTile;
                u8 betterRed;
                u8 betterBlue;
                u8 betterGreen;

                icon = h_campGetEquipmentTypeIconIndex(campEquipmentEntry(work->detailData, work->detailData->firstVisibleEntry + row)->categoryMaskOrIndex);
                {
                    const CampEquipmentEntry* entry = campEquipmentEntry(work->detailData, work->detailData->firstVisibleEntry + row);
                    s32 slotType;
                    u16 itemId;
                    itemId = entry->itemId;
                    slotType = entry->rank;
                    sprintf(text, sCampHpNameFormat, datGetItemName(itemId, slotType));
                }
                selected = work->detailData->selectedEntry;
                if (selected == row) {
                    textMode = 6;
                    font = 1;
                    betterTile = 0x1e;
                    worseTile = 0x20;
                    betterRed = 0xf3;
                    betterGreen = 0xb3;
                    betterBlue = 0xbd;
                    iconOffset = 1;
                } else {
                    textMode = 10;
                    font = 2;
                    betterTile = 0x1f;
                    worseTile = 0x21;
                    betterRed = 0xff;
                    betterGreen = 0xff;
                    betterBlue = 0xff;
                    iconOffset = 0;
                }
                if (selected == row) {
                    rowY = row * 26;
                    campD8DrawSprite(inheritedParent, work->resource1, 0x25, record->position.x, record->position.y + (f32)rowY,
                                  (u8)record->fadeAmount, record->depth);
                    campD8DrawSprite(inheritedParent, work->resource1, 0x26, 470.0f + record->position.x, record->position.y + (f32)rowY,
                                  (u8)record->fadeAmount, record->depth);
                }
                if (iconOffset == 0) {
                    rowY = row * 26;
                    campD8DrawSpriteTinted(inheritedParent, gCampResources[CAMP_RES_ICON01], icon * 2 + iconOffset,
                                  13.0f + record->position.x, (record->position.y - 5.0f) + (f32)rowY,
                                  (u8)record->fadeAmount, 0x20, 0x43, 0x78, record->depth);
                } else {
                    rowY = row * 26;
                    campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_ICON01], icon * 2 + iconOffset,
                                  13.0f + record->position.x, (record->position.y - 5.0f) + (f32)rowY,
                                  (u8)record->fadeAmount, record->depth);
                }
                /* The font call narrows the mode: retail spills it with sw and reloads it with lb. */
                {
                    u32 color = 0xff - record->fadeAmount;
                    color |= 0xffffff00u;
                    frFontDrawText((s32)(53.0f + record->position.x), (s32)(9.0f + record->position.y + (f32)rowY),
                                 record->depth, color, (s8)textMode, 1,
                                 text, FRFONT_ALIGN_UP_30_PERCENT_HEIGHT, 0);
                }
                switch (work->category) {
                case 0: {
                    u16 value = work->detailData->entries[work->detailData->firstVisibleEntry + row].valueA;
                    digits.x = 317.0f + record->position.x;
                    digits.y = 9.0f + record->position.y + (f32)rowY;
                    if (oldAttack == value) {
                        red = 0xff;
                        green = 0xff;
                        blue = 0xff;
                    } else if (value > oldAttack) {
                        campD8DrawSprite(inheritedParent, work->resource1, betterTile, 49.0f + digits.x,
                                      digits.y - 3.0f, (u8)record->fadeAmount, record->depth);
                        red = betterRed;
                        green = betterGreen;
                        blue = betterBlue;
                    } else {
                        campD8DrawSprite(inheritedParent, work->resource1, worseTile, 49.0f + digits.x,
                                      digits.y - 3.0f, (u8)record->fadeAmount, record->depth);
                        red = 0xff;
                        green = 0xff;
                        blue = 0xff;
                    }
                    h_campDrawSpriteNumber(H_Maestro_GetCampFontSpritePack(font), 0xb, digits, (s32)record->depth,
                                 red, green, blue, record->fadeAmount, value, 3);
                    {
                        u16 value = work->detailData->entries[work->detailData->firstVisibleEntry + row].valueB;
                        u8 red, green, blue;
                        digits.x += 91.0f;
                        if (oldAccuracy == value) {
                            red = 0xff;
                            green = 0xff;
                            blue = 0xff;
                        } else if (value > oldAccuracy) {
                            campD8DrawSprite(inheritedParent, work->resource1, betterTile, 49.0f + digits.x,
                                          digits.y - 3.0f, (u8)record->fadeAmount, record->depth);
                            red = betterRed;
                            green = betterGreen;
                            blue = betterBlue;
                        } else {
                            campD8DrawSprite(inheritedParent, work->resource1, worseTile, 49.0f + digits.x,
                                          digits.y - 3.0f, (u8)record->fadeAmount, record->depth);
                            red = 0xff;
                            green = 0xff;
                            blue = 0xff;
                        }
                        h_campDrawSpriteNumber(H_Maestro_GetCampFontSpritePack(font), 0xb, digits, (s32)record->depth,
                                     red, green, blue, record->fadeAmount, value, 3);
                    }
                    break;
                }
                case 1: {
                    u16 value = work->detailData->entries[work->detailData->firstVisibleEntry + row].valueC;
                    u8 red, green, blue;
                    digits.x = 317.0f + record->position.x;
                    digits.y = 9.0f + record->position.y + (f32)rowY;
                    if (oldDefense == value) {
                        red = 0xff;
                        green = 0xff;
                        blue = 0xff;
                    } else if (value > oldDefense) {
                        campD8DrawSprite(inheritedParent, work->resource1, betterTile, 49.0f + digits.x,
                                      digits.y - 3.0f, (u8)record->fadeAmount, record->depth);
                        red = betterRed;
                        green = betterGreen;
                        blue = betterBlue;
                    } else {
                        campD8DrawSprite(inheritedParent, work->resource1, worseTile, 49.0f + digits.x,
                                      digits.y - 3.0f, (u8)record->fadeAmount, record->depth);
                        red = 0xff;
                        green = 0xff;
                        blue = 0xff;
                    }
                    h_campDrawSpriteNumber(H_Maestro_GetCampFontSpritePack(font), 0xb, digits, (s32)record->depth,
                                 red, green, blue, record->fadeAmount, value, 3);
                    break;
                }
                case EQUIPMENT_TYPE_BOOTS: {
                    u16 value = work->detailData->entries[work->detailData->firstVisibleEntry + row].valueD;
                    u8 red, green, blue;
                    digits.x = 317.0f + record->position.x;
                    digits.y = 9.0f + record->position.y + (f32)rowY;
                    if (oldEvasion == value) {
                        red = 0xff;
                        green = 0xff;
                        blue = 0xff;
                    } else if (value > oldEvasion) {
                        campD8DrawSprite(inheritedParent, work->resource1, betterTile, 49.0f + digits.x,
                                      digits.y - 3.0f, (u8)record->fadeAmount, record->depth);
                        red = betterRed;
                        green = betterGreen;
                        blue = betterBlue;
                    } else {
                        campD8DrawSprite(inheritedParent, work->resource1, worseTile, 49.0f + digits.x,
                                      digits.y - 3.0f, (u8)record->fadeAmount, record->depth);
                        red = 0xff;
                        green = 0xff;
                        blue = 0xff;
                    }
                    h_campDrawSpriteNumber(H_Maestro_GetCampFontSpritePack(font), 0xb, digits, (s32)record->depth,
                                 red, green, blue, record->fadeAmount, value, 3);
                    break;
                }
                }
            }
        }
        break;
    }
    case 4:
        inheritedParent = campD8MakeSprite(NULL, work->resource1, 0x1b);
        inheritedParent->depth = record->depth;
        inheritedParent->x = record->position.x;
        inheritedParent->y = record->position.y;
        inheritedParent->alphaCutoff = (u8)record->fadeAmount;
        inheritedParent->angle = -45.0f;
        campD8DrawSpriteNode(inheritedParent, 1);
        campD8FreeSpriteNode(inheritedParent);
        break;
    case 6: {
        u32 color = 0xff - record->fadeAmount;
        const CampEquipmentWork* list = work->detailData;
        color |= 0xffffff00u;
        nmHelpMessageDraw((s32)record->position.x, (s32)record->position.y, record->depth,
                     color, 1, 10, NM_HELP_ITEM_WITH_EFFECT,
                     (u16)list->entries[list->selectedEntry + list->firstVisibleEntry].itemId |
                         ((list->entries[list->selectedEntry + list->firstVisibleEntry].effect << 16) & 0xffff0000u));
        break;
    }
    case 7:
        campD8DrawSprite(inheritedParent, work->resource1, 0x24, record->position.x, record->position.y,
                      record->fadeAmount, record->depth);
        campD8DrawSprite(inheritedParent, work->resource1, 0x23, 15.0f + record->position.x,
                      record->position.y - 5.0f, record->fadeAmount, record->depth);
        break;
    }
}
#pragma pop

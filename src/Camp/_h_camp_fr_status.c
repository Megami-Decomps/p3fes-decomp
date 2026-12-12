#include "include_asm.h"
#include "Main/Battle/Panel/bp_tex.h"
#include "h_perefect2.h"
#include "nmMesWindowRecord.h"
#include "Main/Battle/Result/br_item.h"
#include "Main/Battle/Data/datEquipment.h"
#include "pcId.h"
#include "g_flags.h"
#include "frFontIds.h"
#include "h_sfd_async.h"
#include "hsndIds.h"
#include "Camp/DrawTransition.h"
#include "nmCmdListIds.h"
#include "Event/Fcl/fclRound2Ids.h"
#include "Kernel/Kwln/kwlnTask.h"
/*
 * _h_camp_fr_status.c: part of the h_camp.c translation unit, included by it (docs/tu_split.md).
 * One compile unit with one pooled-literal set: retail's pool holds one `__FILE__` literal per part,
 * and this part starts at or before the first user of its own. Cut at the function at
 * 0x164920, the first function of the part; moving the cut moves text between two files.
 */



/* The command word the FR status window's draw tasks hand to their root (h_campFrStatusUpdatePartyStatusRootTask reads it through
 * h_campFrStatusGetPartyStatusCommand / h_campFrStatusGetPersonaCommand): the member status task (FUN_00164920 state 3) and the persona task set it from the pad, and the root
 * acts on it (case 2 of the root: close, swap the two pages, step the member index with a wrap). Cross (Change list) is handled by the
 * member status task itself, only when commandFlags == 0 (the single-member window). w5rev-camp checked the pad mapping mechanically. */
enum CampFrStatusCommand
{
    CAMP_FRSTATUS_CMD_CLOSE = -1,          /* Circle: the root closes the window */
    CAMP_FRSTATUS_CMD_SWITCH_PAGE = 1,     /* Right on the member status task / Left on the persona task: the root swaps the two pages (childKind 0 <-> 1) */
    CAMP_FRSTATUS_CMD_NEXT_MEMBER = 2,     /* R1: memberIndex++ with a wrap */
    CAMP_FRSTATUS_CMD_PREVIOUS_MEMBER = 3, /* L1: memberIndex-- with a wrap */
};

/* measured: invariant hoisting retains the transition row calculations
 * (off nd 6388/8276 B; on nd 0/8324 B). */
#pragma push
#pragma opt_loop_invariants on
// FUN_00164920
void* h_campFrStatusUpdatePartyStatusDrawTask(KwlnTask* task)
{
    CampSkillInnerWork* work;
    char path[0x100];
    u32 fileSize;
    u32 textureReady;
    s32 parserReady;
    s32 complete;
    /* Shared scratch positions and snapshots taken at the animation boundaries. */
    CampPair rowStart;
    CampPair position;
    CampPair closeDetailAt;
    CampPair openDetailAt;
    CampPair slidePosition;
    CampPair listAfterDetail;
    CampPair listBeforeDetail;
    CampPair helpBeforeSlide;
    CampPair hintBeforeSlide;
    CampPair listBeforeSlide;
    CampPair rowBeforeSlide;
    CampPair listAtRest;
    CampPair helpIn;
    CampPair hintIn;
    CampPair statusIn;
    s32 row;

    work = task->workData;
    switch (work->state) {
    case 0:
        if (H_Cdvd_IsFileLoaded(work->archive) != 0) {
            if (datGetScenarioMode() != 0) {
                s32 pcId = work->pcId;
                switch (pcId) {
                case PC_HERO:
                case PC_AIGIS:
                    sprintf(path, "camp/chara/AGS_i_camp_hum_blue_03.tmx");
                    break;
                case PC_SHINJIRO_OR_METIS:
                    sprintf(path, "camp/chara/AGS_i_camp_hum_blue_%02d.tmx", pcId);
                    break;
                default:
                    sprintf(path, "camp/chara/i_camp_hum_blue_%02d.tmx", pcId);
                    break;
                }
            } else {
                sprintf(path, "camp/chara/i_camp_hum_blue_%02d.tmx", work->pcId);
            }
            work->parserState = hsfdAsyncRequest(
                HSFD_ASYNC_TEXTURE, path, 0, 0, 0, 0, 0, 0, 0, 0,
                "_h_camp_fr_status.c", 0x40c);
            work->resource0 = campD8LoadSpritePackFromMemory(
                H_Cdvd_ArchiveGetFile(work->archive, 0, &fileSize));
            work->resource1 = campD8LoadSpritePackFromMemory(
                H_Cdvd_ArchiveGetFile(work->archive, 1, &fileSize));
            work->state = 1;
        }
        break;
    case 1:
        parserReady = 1;
        if (work->archiveParser == NULL) {
            work->archiveParser = hsfdAsyncTakeResult(work->parserState,
                                               &textureReady, NULL);
            if (textureReady == 0) {
                work->archiveParser = NULL;
                parserReady = 0;
            }
        }
        if (campD8IsSpritePackLoaded(&work->resource0->state) == 0) {
            parserReady = 0;
        }
        /* The second readiness test polls the same resource in retail. */
        if (campD8IsSpritePackLoaded(&work->resource0->state) == 0) {
            parserReady = 0;
        }
        if (parserReady != 0) {
            h_campFrStatusRequestFlashAnimation(sCampFrStatusFlashTask, 1);
            work->listRecords = h_permixefcAllocTransitions(10);
            work->detailRecords = h_permixefcAllocTransitions(10);
            work->state = 2;
        }
        break;
    case CAMP_MEMBER_STATUS_OPEN_LIST:
        h_campRequestPcKaniTransition(sCampPanelTransitionTask, CAMP_PAGE_STATUS);
        h_campRequestPersonaKaniTransition(sCampKaniControlTask, CAMP_PAGE_STATUS);
        {
            s32 i;
            for (i = 0; i < 4; i++) {
                position.x = 15.0f;
                position.y = 47.0f + (f32)(i * 0x24);
                rowStart = position;
                if (work->displayMode == 0) {
                    rowStart.y += 300.0f;
                } else {
                    rowStart.x -= 300.0f;
                }
                h_permixefcStartTransition(&work->listRecords[i + 2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, rowStart, position, 0, 0, 100.0f, i * 2, i * 2 + 10);
            }
            position.x = 400.0f;
            position.y = 0.0f;
            h_permixefcStartTransition(&work->listRecords[6], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, position, position, 0, 0, 100.0f, 0, 10);
            position.x = 188.0f;
            position.y = 0.0f;
            statusIn = position;
            if (work->displayMode == 0) {
                statusIn.y += 300.0f;
            } else {
                statusIn.x -= 300.0f;
            }
            h_permixefcStartTransition(&work->listRecords[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, statusIn, position, 0, 0, 100.0f, 0, 10);
            position.x = 358.0f;
            position.y = 36.0f;
            hintIn = position;
            if (work->displayMode == 0) {
                hintIn.y += 300.0f;
            } else {
                hintIn.x -= 300.0f;
            }
            h_permixefcStartTransition(&work->listRecords[7], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, hintIn, position, 0, 0, 100.0f, 0, 10);
            position.x = 0.0f;
            position.y = 415.0f;
            helpIn = position;
            if (work->displayMode == 0) {
                helpIn.y += 300.0f;
            } else {
                helpIn.x -= 300.0f;
            }
            h_permixefcStartTransition(&work->listRecords[8], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, helpIn, position, 0, 0, 100.0f, 0, 10);
        }
        work->state = 3;
        break;
    case CAMP_MEMBER_STATUS_LIST_INPUT:
        complete = 1;
        {
            s32 row;
            for (row = 0; row < 10; row++) {
                GsTransition* records = work->listRecords;
                GsTransition* record = records + row;
                if (record->enabled != 0) {
                    if (h_permixefcStepTransition(record) != 0) {
                        records = work->listRecords;
                        h_campDrawFrStatusEquipmentRecord(records + row, row, work);
                    }
                    if (work->listRecords[row].elapsed != work->listRecords[row].end) {
                        complete = 0;
                    }
                }
            }
        }
        if (complete != 0) {
            if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) != 0) {
                if (work->commandFlags == 0) {
                    sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
                    work->state = 9;
                }
            } else if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) != 0) {
                sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
                work->command = (u32)CAMP_FRSTATUS_CMD_CLOSE;
                work->state = 8;
            } else {
                u32 leave = 1;
                if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) == 0 &&
                    (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_RIGHT) == 0) {
                    leave = 0;
                }
                if (leave != 0) {
                    sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                    work->command = CAMP_FRSTATUS_CMD_SWITCH_PAGE;
                    work->state = 8;
                } else {
                    u32 up = (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_UP) != 0 ||
                        (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_UP) != 0;
                    if (up != 0 && work->commandFlags == 0) {
                        if (work->category == 0) {
                            u32 wrap = (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_UP) != 0 ||
                                (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_UP) != 0;
                            if (wrap != 0) {
                                sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                                work->category = 3;
                            }
                        } else {
                            sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                            work->category--;
                        }
                    } else {
                        u32 down = (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_DOWN) != 0 ||
                            (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_DOWN) != 0;
                        if (down != 0 && work->commandFlags == 0) {
                            if (work->category == EQUIPMENT_TYPE_ACCESSORY) {
                                u32 wrap = (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_DOWN) != 0 ||
                                    (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_DOWN) != 0;
                                if (wrap != 0) {
                                    sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                                    work->category = 0;
                                }
                            } else {
                                sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                                work->category++;
                            }
                        } else if (work->commandFlags != 0) {
                            if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L1) != 0) {
                                sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                                work->command = CAMP_FRSTATUS_CMD_PREVIOUS_MEMBER;
                                work->state = 8;
                            } else if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_R1) != 0) {
                                sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                                work->command = CAMP_FRSTATUS_CMD_NEXT_MEMBER;
                                work->state = 8;
                            }
                        }
                    }
                }
            }
        }
        break;
    case CAMP_MEMBER_STATUS_START_FADE_OUT:
        {
            s32 row;
            for (row = 0; row < 10; row++) {
                GsTransition* records = work->listRecords;
                GsTransition* record = records + row;
                if (record->enabled != 0) {
                    if (h_permixefcStepTransition(record) != 0) {
                        records = work->listRecords;
                        h_campDrawFrStatusEquipmentRecord(records + row, row, work);
                    }
                }
            }
        }
        for (row = 0; row < 4; row++) {
            position.x = 15.0f;
            position.y = 47.0f + (f32)(row * 0x24);
            h_permixefcStartTransition(&work->listRecords[row + 2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);
        }
        position.x = 400.0f;
        position.y = 0.0f;
        h_permixefcStartTransition(&work->listRecords[6], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);
        listAtRest = work->listRecords[0].endPos;
        position = listAtRest;
        h_permixefcStartTransition(&work->listRecords[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);
        position.x = 358.0f;
        position.y = 36.0f;
        h_permixefcStartTransition(&work->listRecords[7], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);
        position.x = 0.0f;
        position.y = 415.0f;
        h_permixefcStartTransition(&work->listRecords[8], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);
        h_campRequestPcKaniTransition(sCampPanelTransitionTask, CAMP_PAGE_CLOSE);
        work->state = 5;
        break;
    case CAMP_MEMBER_STATUS_FADE_OUT:
        complete = 1;
        {
            s32 row;
            for (row = 0; row < 10; row++) {
                GsTransition* records = work->listRecords;
                GsTransition* record = records + row;
                if (record->enabled != 0) {
                    if (h_permixefcStepTransition(record) != 0) {
                        records = work->listRecords;
                        h_campDrawFrStatusEquipmentRecord(records + row, row, work);
                    }
                    if (work->listRecords[row].elapsed != work->listRecords[row].end) {
                        complete = 0;
                    }
                }
            }
        }
        if (complete) {
            return KWLNTASK_STOP;
        }
        break;
    case CAMP_MEMBER_STATUS_START_SLIDE_OUT:
        {
            s32 row;
            for (row = 0; row < 10; row++) {
                GsTransition* records = work->listRecords;
                GsTransition* record = records + row;
                if (record->enabled != 0) {
                    if (h_permixefcStepTransition(record) != 0) {
                        records = work->listRecords;
                        h_campDrawFrStatusEquipmentRecord(records + row, row, work);
                    }
                }
            }
        }
        for (row = 0; row < 4; row++) {
            position.x = 15.0f;
            position.y = 47.0f + (f32)(row * 0x24);
            rowBeforeSlide = position;
            position.x -= 300.0f;
            h_permixefcStartTransition(&work->listRecords[row + 2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, rowBeforeSlide, position, 0, 0, 100.0f, 0, 10);
        }
        position.x = 400.0f;
        position.y = 0.0f;
        h_permixefcStartTransition(&work->listRecords[6], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);
        listBeforeSlide = work->listRecords[0].endPos;
        slidePosition = listBeforeSlide;
        slidePosition.x -= 300.0f;
        h_permixefcStartTransition(&work->listRecords[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, listBeforeSlide, slidePosition, 0, 0, 100.0f, 0, 10);
        slidePosition.x = 358.0f;
        slidePosition.y = 36.0f;
        hintBeforeSlide = slidePosition;
        slidePosition.x -= 300.0f;
        h_permixefcStartTransition(&work->listRecords[7], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, hintBeforeSlide, slidePosition, 0, 0, 100.0f, 0, 10);
        slidePosition.x = 0.0f;
        slidePosition.y = 415.0f;
        helpBeforeSlide = slidePosition;
        slidePosition.x -= 300.0f;
        h_permixefcStartTransition(&work->listRecords[8], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, helpBeforeSlide, slidePosition, 0, 0, 100.0f, 0, 10);
        h_campRequestPcKaniTransition(sCampPanelTransitionTask, CAMP_PAGE_CLOSE);
        work->state = 7;
        break;
    case CAMP_MEMBER_STATUS_SLIDE_OUT:
        complete = 1;
        {
            s32 row;
            for (row = 0; row < 10; row++) {
                GsTransition* records = work->listRecords;
                GsTransition* record = records + row;
                if (record->enabled != 0) {
                    if (h_permixefcStepTransition(record) != 0) {
                        records = work->listRecords;
                        h_campDrawFrStatusEquipmentRecord(records + row, row, work);
                    }
                    if (work->listRecords[row].elapsed != work->listRecords[row].end) {
                        complete = 0;
                    }
                }
            }
        }
        if (complete) {
            return KWLNTASK_STOP;
        }
        break;
    case CAMP_MEMBER_STATUS_COMMAND_READY:
        {
            s32 row;
            for (row = 0; row < 10; row++) {
                GsTransition* records = work->listRecords;
                GsTransition* record = records + row;
                if (record->enabled != 0) {
                    if (h_permixefcStepTransition(record) != 0) {
                        records = work->listRecords;
                        h_campDrawFrStatusEquipmentRecord(records + row, row, work);
                    }
                }
            }
        }
        break;
    case CAMP_MEMBER_STATUS_OPEN_EQUIPMENT: {
        CampSkillOuterWork* parent = task->parent->workData;
        CampEquipmentWork* list;
        s32 entry;

        parent->scrolling = 0;
        list = RwCalloc(1, sizeof(*list), 0x40000);
        for (entry = 0; entry < 320; entry++) {
            list->entries[entry].itemId = -1;
            list->entries[entry].unused08 = 0;
            list->entries[entry].sourceIndex = -1;
            list->entries[entry].ownedFlag = 0;
        }
        work->detailData = list;
        h_campFrStatusRequestFlashAnimation(sCampFrStatusFlashTask, 4);
        h_campBuildChangeEquipmentList(work->detailData, (s16)work->pcId, (s16)work->category);
        h_campRequestPcKaniTransition(sCampPanelTransitionTask, CAMP_PAGE_CLOSE);
        {
            s32 row;
            for (row = 0; row < 10; row++) {
                GsTransition* records = work->listRecords;
                GsTransition* record = records + row;
                if (record->enabled != 0) {
                    if (h_permixefcStepTransition(record) != 0) {
                        records = work->listRecords;
                        h_campDrawFrStatusEquipmentRecord(records + row, row, work);
                    }
                }
            }
        }
        for (row = 0; row < 4; row++) {
            position.x = 15.0f;
            position.y = 47.0f + (f32)(row * 0x24);
            h_permixefcStartTransition(&work->listRecords[row + 2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);
        }
        position.x = 400.0f;
        position.y = 0.0f;
        h_permixefcStartTransition(&work->listRecords[6], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);
        listBeforeDetail = work->listRecords[0].endPos;
        openDetailAt = listBeforeDetail;
        h_permixefcStartTransition(&work->listRecords[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, openDetailAt, openDetailAt, 0, 0, 100.0f, 0, 10);
        openDetailAt.x = 358.0f;
        openDetailAt.y = 36.0f;
        h_permixefcStartTransition(&work->listRecords[7], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, openDetailAt, openDetailAt, 0, 0, 100.0f, 0, 10);
        openDetailAt.x = 0.0f;
        openDetailAt.y = 415.0f;
        h_permixefcStartTransition(&work->listRecords[8], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, openDetailAt, openDetailAt, 0, 0, 100.0f, 0, 10);
        openDetailAt.x = 19.0f;
        openDetailAt.y = 36.0f;
        h_permixefcStartTransition(&work->detailRecords[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, openDetailAt, openDetailAt, 0, 0, 100.0f, 0, 10);
        openDetailAt.x = 419.0f;
        openDetailAt.y = 37.0f;
        h_permixefcStartTransition(&work->detailRecords[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, openDetailAt, openDetailAt, 0, 0, 100.0f, 0, 10);
        openDetailAt.x = 0.0f;
        openDetailAt.y = 60.0f;
        h_permixefcStartTransition(&work->detailRecords[2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, openDetailAt, openDetailAt, 0, 0, 100.0f, 0, 10);
        openDetailAt.x = 117.0f;
        openDetailAt.y = 108.0f;
        h_permixefcStartTransition(&work->detailRecords[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, openDetailAt, openDetailAt, 0, 0, 100.0f, 0, 10);
        openDetailAt.x = 484.0f;
        openDetailAt.y = 364.0f;
        h_permixefcStartTransition(&work->detailRecords[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, openDetailAt, openDetailAt, 0, 0, 100.0f, 0, 10);
        openDetailAt.x = 182.0f;
        openDetailAt.y = 242.0f;
        h_permixefcStartTransition(&work->detailRecords[6], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, openDetailAt, openDetailAt, 0, 0, 100.0f, 0, 10);
        openDetailAt.x = 28.0f;
        openDetailAt.y = 421.0f;
        h_permixefcStartTransition(&work->detailRecords[7], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, openDetailAt, openDetailAt, 0, 0, 100.0f, 0, 10);
        work->state = 10;
        break;
    }
    case CAMP_MEMBER_STATUS_WAIT_EQUIPMENT:
        complete = 1;
        {
            s32 row;
            for (row = 0; row < 10; row++) {
                GsTransition* records = work->listRecords;
                GsTransition* record = records + row;
                if (record->enabled != 0) {
                    if (h_permixefcStepTransition(record) != 0) {
                        records = work->listRecords;
                        h_campDrawFrStatusEquipmentRecord(records + row, row, work);
                    }
                    if (work->listRecords[row].elapsed != work->listRecords[row].end) {
                        complete = 0;
                    }
                }
            }
        }
        if (complete != 0) {
            work->state = 11;
        }
        {
            s32 row;
            for (row = 0; row < 10; row++) {
                GsTransition* records = work->detailRecords;
                GsTransition* record = records + row;
                if (record->enabled != 0) {
                    if (h_permixefcStepTransition(record) != 0) {
                        records = work->detailRecords;
                        h_campDrawFrStatusChangeListRecord(records + row, row, work);
                    }
                }
            }
        }
        break;
    case CAMP_MEMBER_STATUS_EQUIPMENT_INPUT:
        complete = 1;
        {
            s32 row;
            for (row = 0; row < 10; row++) {
                GsTransition* records = work->detailRecords;
                GsTransition* record = records + row;
                if (record->enabled != 0) {
                    if (h_permixefcStepTransition(record) != 0) {
                        records = work->detailRecords;
                        h_campDrawFrStatusChangeListRecord(records + row, row, work);
                    }
                    if (work->detailRecords[row].elapsed != work->detailRecords[row].end) {
                        complete = 0;
                    }
                }
            }
        }
        if (complete != 0) {
            u16 buttons = gPads[HPAD_PORT_1].btn.justPressed;
            if ((buttons & HPAD_BTN_CIRCLE) != 0) {
                sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
                work->state = 12;
            } else if ((buttons & HPAD_BTN_CROSS) != 0) {
                sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, 7);
                {
                    CampEquipmentWork* list;
                    s32 oldEquipment;
                    s32 equipment;
                    s32 row;
                    u16 oldId;
                    u32 oldType;
                    u8 oldColor;
                    u8 oldEffect;
                    u16 oldFirst;
                    u16 oldSecond;
                    u16 oldThird;
                    u16 oldFourth;

                    list = work->detailData;
                    row = list->selectedEntry + list->firstVisibleEntry;
                    if (row != 0) {
                        oldEquipment = datGetEquipmentIdx(work->pcId, (s16)work->category);
                        list = work->detailData;
                        equipment = list->entries[list->firstVisibleEntry + list->selectedEntry].sourceIndex;

                        oldId = datGetEquipmentId(work->pcId, oldEquipment);
                        oldType = datGetEquipmentType(work->pcId, oldEquipment);
                        oldColor = datGetEquipmentRank(work->pcId, oldEquipment);
                        oldEffect = datGetEquipmentEffect(work->pcId, oldEquipment);
                        oldFirst = datGetEquipmentAttack(work->pcId, oldEquipment);
                        oldSecond = datGetEquipmentAccuracy(work->pcId, oldEquipment);
                        oldThird = datGetEquipmentDefense(work->pcId, oldEquipment);
                        oldFourth = datGetEquipmentEvasion(work->pcId, oldEquipment);

                        datSetEquipmentId(work->pcId, oldEquipment,
                                      datGetEquipmentId(PC_HERO, equipment));
                        datSetEquipmentType(work->pcId, oldEquipment,
                                      datGetEquipmentType(PC_HERO, equipment));
                        datSetEquipmentRank(work->pcId, oldEquipment,
                                      datGetEquipmentRank(PC_HERO, equipment));
                        datSetEquipmentEffect(work->pcId, oldEquipment,
                                      datGetEquipmentEffect(PC_HERO, equipment));
                        datSetEquipmentAccuracy(work->pcId, oldEquipment,
                                      datGetEquipmentAccuracy(PC_HERO, equipment));
                        datSetEquipmentDefense(work->pcId, oldEquipment,
                                      datGetEquipmentDefense(PC_HERO, equipment));
                        datSetEquipmentEvasion(work->pcId, oldEquipment,
                                      datGetEquipmentEvasion(PC_HERO, equipment));
                        datSetEquipmentAttack(work->pcId, oldEquipment,
                                      datGetEquipmentAttack(PC_HERO, equipment));

                        datSetEquipmentId(PC_HERO, equipment, oldId);
                        datSetEquipmentType(PC_HERO, equipment, oldType);
                        datSetEquipmentRank(PC_HERO, equipment, oldColor);
                        datSetEquipmentEffect(PC_HERO, equipment, oldEffect);
                        datSetEquipmentAccuracy(PC_HERO, equipment, oldSecond);
                        datSetEquipmentDefense(PC_HERO, equipment, oldThird);
                        datSetEquipmentEvasion(PC_HERO, equipment, oldFourth);
                        datSetEquipmentAttack(PC_HERO, equipment, oldFirst);
                        datMarkPartyEquipmentPlayerSupplied(work->pcId, oldEquipment);
                    }
                }
                work->state = 12;
            } else {
                CampEquipmentWork* list = work->detailData;
                h_campUpdatePagedCursor(list->entryCount, 5, &list->firstVisibleEntry, &list->selectedEntry);
            }
        }
        break;
    case CAMP_MEMBER_STATUS_RETURN_LIST:
        h_campRequestPcKaniTransition(sCampPanelTransitionTask, CAMP_PAGE_STATUS);
        h_campFrStatusRequestFlashAnimation(sCampFrStatusFlashTask, 1);
        {
            s32 row;
            for (row = 0; row < 10; row++) {
                GsTransition* records = work->detailRecords;
                GsTransition* record = records + row;
                if (record->enabled != 0) {
                    if (h_permixefcStepTransition(record) != 0) {
                        records = work->detailRecords;
                        h_campDrawFrStatusChangeListRecord(records + row, row, work);
                    }
                }
            }
        }
        for (row = 0; row < 4; row++) {
            position.x = 15.0f;
            position.y = 47.0f + (f32)(row * 0x24);
            h_permixefcStartTransition(&work->listRecords[row + 2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, position, position, 0, 0, 100.0f, 0, 10);
        }
        position.x = 400.0f;
        position.y = 0.0f;
        h_permixefcStartTransition(&work->listRecords[6], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, position, position, 0, 0, 100.0f, 0, 10);
        listAfterDetail = work->listRecords[0].endPos;
        closeDetailAt = listAfterDetail;
        h_permixefcStartTransition(&work->listRecords[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, closeDetailAt, closeDetailAt, 0, 0, 100.0f, 0, 10);
        closeDetailAt.x = 358.0f;
        closeDetailAt.y = 36.0f;
        h_permixefcStartTransition(&work->listRecords[7], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, closeDetailAt, closeDetailAt, 0, 0, 100.0f, 0, 10);
        closeDetailAt.x = 0.0f;
        closeDetailAt.y = 415.0f;
        h_permixefcStartTransition(&work->listRecords[8], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, closeDetailAt, closeDetailAt, 0, 0, 100.0f, 0, 10);
        closeDetailAt.x = 19.0f;
        closeDetailAt.y = 36.0f;
        h_permixefcStartTransition(&work->detailRecords[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, closeDetailAt, closeDetailAt, 0, 0, 100.0f, 0, 10);
        closeDetailAt.x = 419.0f;
        closeDetailAt.y = 37.0f;
        h_permixefcStartTransition(&work->detailRecords[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, closeDetailAt, closeDetailAt, 0, 0, 100.0f, 0, 10);
        closeDetailAt.x = 0.0f;
        closeDetailAt.y = 60.0f;
        h_permixefcStartTransition(&work->detailRecords[2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, closeDetailAt, closeDetailAt, 0, 0, 100.0f, 0, 10);
        closeDetailAt.x = 117.0f;
        closeDetailAt.y = 108.0f;
        h_permixefcStartTransition(&work->detailRecords[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, closeDetailAt, closeDetailAt, 0, 0, 100.0f, 0, 10);
        closeDetailAt.x = 484.0f;
        closeDetailAt.y = 364.0f;
        h_permixefcStartTransition(&work->detailRecords[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, closeDetailAt, closeDetailAt, 0, 0, 100.0f, 0, 10);
        closeDetailAt.x = 182.0f;
        closeDetailAt.y = 242.0f;
        h_permixefcStartTransition(&work->detailRecords[6], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, closeDetailAt, closeDetailAt, 0, 0, 100.0f, 0, 10);
        closeDetailAt.x = 28.0f;
        closeDetailAt.y = 421.0f;
        h_permixefcStartTransition(&work->detailRecords[7], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, closeDetailAt, closeDetailAt, 0, 0, 100.0f, 0, 10);
        work->state = 13;
        break;
    case CAMP_MEMBER_STATUS_WAIT_RETURN: {
        s32 row;
        s32 settled;
        settled = 1;
        for (row = 0; row < 10; row++) {
            GsTransition* records = work->detailRecords;
            GsTransition* record = records + row;
            if (record->enabled != 0) {
                if (h_permixefcStepTransition(record) != 0) {
                    records = work->detailRecords;
                    h_campDrawFrStatusChangeListRecord(records + row, row, work);
                }
                if (work->detailRecords[row].elapsed != work->detailRecords[row].end) {
                    settled = 0;
                }
            }
        }
        if (settled != 0) {
            CampSkillOuterWork* parent = task->parent->workData;
            parent->scrolling = 1;
            RwFree(work->detailData);
            work->detailData = NULL;
            work->state = 3;
        }
        {
            s32 row;
            for (row = 0; row < 10; row++) {
                GsTransition* records = work->listRecords;
                GsTransition* record = records + row;
                if (record->enabled != 0) {
                    if (h_permixefcStepTransition(record) != 0) {
                        records = work->listRecords;
                        h_campDrawFrStatusEquipmentRecord(records + row, row, work);
                    }
                }
            }
        }
        break;
    }
    }
    return KWLNTASK_CONTINUE;
}
#pragma pop

// FUN_001669B0
void h_campFrStatusDestroyPartyStatusDrawTask(KwlnTask* task)
{
    CampSkillInnerWork* work;

    work = (CampSkillInnerWork*)task->workData;
    RwTextureDestroy(work->archiveParser);
    campD8FreeSpritePack(work->resource0);
    campD8FreeSpritePack(work->resource1);
    H_Cdvd_Destroy(work->archive);
    RwFree(work->listRecords);
    RwFree(work->detailRecords);
    RwFree(work);
}

/* Creates the "H_CampPartyStatusDraw" task for one party member (0x38-byte work): stores the command flags and the
 * member id and requests the member's camp_frNN.pak archive (the AGS_ variants for the scenario mode of The Answer). */
// FUN_00166A50
KwlnTask* h_campFrStatusCreatePartyStatusDrawTask(KwlnTask* parent, u32 priority, s16 pcId,
                       u32 mode, u32 displayMode)
{
    KwlnTask* task;
    CampSkillInnerWork* work;
    s32 signedPcId;
    char path[0x100];

    work = (CampSkillInnerWork*)RwCalloc(1, 0x38, 0x40000);
    if (work == NULL) {
        return NULL;
    }
    task = kwlnTaskCreate(parent, "H_CampPartyStatusDraw", priority,
                          h_campFrStatusUpdatePartyStatusDrawTask, h_campFrStatusDestroyPartyStatusDrawTask, work);
    if (task == NULL) {
        return NULL;
    }
    work->commandFlags = mode;
    signedPcId = (s32)pcId;
    work->pcId = signedPcId;
    if (datGetScenarioMode() != 0) {
        switch (signedPcId) {
        case 1:
        case 3:
            sprintf(path, "camp/AGS_camp_fr03.pak");
            break;
        case 9:
            sprintf(path, "camp/AGS_camp_fr%02d.pak", signedPcId);
            break;
        default:
            sprintf(path, "camp/camp_fr%02d.pak", signedPcId);
            break;
        }
    } else {
        sprintf(path, "camp/camp_fr%02d.pak", signedPcId);
    }
    work->archive = H_Cdvd_Request(path, HCDVD_FILEARCHIVE);
    work->displayMode = displayMode;
    return task;
}

/* measured: retail inlines these three skill-list accessors into h_campFrStatusUpdatePartyStatusRootTask (defined after them) while 001618a0, defined
 * before them, calls them; scoped auto_inline keeps the standalone copies. */
#pragma push
#pragma auto_inline on
// FUN_00166C00
s32 h_campFrStatusGetPartyStatusCommand(KwlnTask* task)
{
    CampSkillInnerWork* work;

    work = (CampSkillInnerWork*)task->workData;
    if (work->state == CAMP_MEMBER_STATUS_COMMAND_READY) {
        return (s32)work->command;
    }
    return 0;
}

// FUN_00166C30
void h_campFrStatusBeginPartyStatusClose(KwlnTask* task)
{
    ((CampSkillInnerWork*)task->workData)->state = 4;
}

// FUN_00166C50
void h_campFrStatusBeginPartyStatusSlideOut(KwlnTask* task)
{
    ((CampSkillInnerWork*)task->workData)->state = 6;
}
#pragma pop

/* Work of the status screen's skill view task (0x48 bytes, created by the status root in mode 1). */
typedef struct CampSkillScreenWork
{
    u32 state;            // 0x00
    u32 childKind;        // 0x04. 0: skill list screen (h_campFrStatusCreatePartyStatusDrawTask), 1: bridge screen (h_campFrStatusCreatePersonaDrawTask)
    s32 delay;            // 0x08. Set to 30 frames after switching to another member
    u32 screenMode;       // 0x0c
    s32 fadeFrame;        // 0x10. Banner fade-in frame, 0..10
    KwlnTask* child;      // 0x14
    u8 pad_18[0x0c];  // 0x18
    s16 members[10];      // 0x24. Party members whose skill list is unlocked (flags 0x142..0x14a)
    s16 memberCount;      // 0x38
    s16 memberIndex;      // 0x3a. Member shown
    u32 bannerVisible;    // 0x3c
    f32 bannerX;          // 0x40. Scrolling banner position
    f32 bannerY;          // 0x44
} CampSkillScreenWork;

// FUN_00166C70
void* h_campFrStatusUpdatePartyStatusRootTask(KwlnTask* task)
{
    CampSkillScreenWork* work;
    /* Retail passes the unset s5 as the sprite parent, which campD8DrawSprite ignores. */
    MaestroRenderNode* inheritedParent;
    s32 status;
    s32 alpha;

    work = task->workData;
    switch (work->state) {
    case 0:
        work->bannerX = 320.0f;
        work->bannerY = 0.0f;
        if (datGetFlag(FLG_PARTY_CHECK_YUKARI) != 0) {
            work->members[work->memberCount] = 2;
            work->memberCount++;
        }
        if (datGetFlag(FLG_PARTY_CHECK_AIGIS) != 0) {
            work->members[work->memberCount] = 3;
            work->memberCount++;
        }
        if (datGetFlag(FLG_PARTY_CHECK_MITSURU) != 0) {
            work->members[work->memberCount] = 4;
            work->memberCount++;
        }
        if (datGetFlag(FLG_PARTY_CHECK_JUNPEI) != 0) {
            work->members[work->memberCount] = 5;
            work->memberCount++;
        }
        if (datGetFlag(FLG_PARTY_CHECK_AKIHIKO) != 0) {
            work->members[work->memberCount] = 7;
            work->memberCount++;
        }
        if (datGetFlag(FLG_PARTY_CHECK_KEN) != 0) {
            work->members[work->memberCount] = 8;
            work->memberCount++;
        }
        if (datGetFlag(FLG_PARTY_CHECK_SHINJIRO_OR_METIS) != 0) {
            work->members[work->memberCount] = 9;
            work->memberCount++;
        }
        if (datGetFlag(FLG_PARTY_CHECK_KOROMARU) != 0) {
            work->members[work->memberCount] = 10;
            work->memberCount++;
        }
        if (datGetFlag(FLG_PARTY_CHECK_FUUKA) != 0) {
            work->members[work->memberCount] = 6;
            work->memberCount++;
        }
        sCampPanelTransitionTask = campCreatePanelTransitionFor(task, work->members[work->memberIndex]);
        sCampKaniControlTask = campCreatePersonaKaniFor(task, datPersonaGetByPcId(work->members[work->memberIndex]),
                                                        work->members[work->memberIndex]);
        work->childKind = 0;
        work->child = h_campFrStatusCreatePartyStatusDrawTask(task, 0x18be, work->members[work->memberIndex], 1, 0);
        work->state = 1;
        break;
    case 1:
        if (h_campFrStatusGetFlashDrawCommand(sCampFrStatusFlashTask) != 0) {
            work->bannerVisible = 1;
            work->fadeFrame = 0;
            work->state = 2;
        }
        break;
    case CAMP_MEMBER_ROOT_POLL_CHILD:
        if (work->childKind == 0) {
            status = h_campFrStatusGetPartyStatusCommand(work->child);
        } else {
            status = h_campFrStatusGetPersonaCommand(work->child);
        }
        if (status == CAMP_FRSTATUS_CMD_CLOSE) {
            switch (work->childKind) {
            case 0:
                h_campFrStatusBeginPartyStatusClose(work->child);
                break;
            case 1:
                h_campFrStatusBeginPersonaClose(work->child);
                break;
            }
            h_campFrStatusRequestFlashAnimation(sCampFrStatusFlashTask, 3);
            work->bannerVisible = 0;
            work->state = 5;
        } else if (status == CAMP_FRSTATUS_CMD_SWITCH_PAGE) {
            work->state = 3;
        } else if (status == CAMP_FRSTATUS_CMD_NEXT_MEMBER || status == CAMP_FRSTATUS_CMD_PREVIOUS_MEMBER) {
            switch (work->childKind) {
            case 0:
                h_campFrStatusBeginPartyStatusSlideOut(work->child);
                break;
            case 1:
                h_campFrStatusBeginPersonaClose(work->child);
                break;
            }
            if (status == CAMP_FRSTATUS_CMD_NEXT_MEMBER) {
                work->memberIndex++;
                if (work->memberIndex >= work->memberCount) {
                    work->memberIndex = 0;
                }
            } else {
                work->memberIndex--;
                if (work->memberIndex < 0) {
                    work->memberIndex = work->memberCount - 1;
                }
            }
            work->state = 6;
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
            work->child = h_campFrStatusCreatePersonaDrawTask(task, 0x18be, origin, work->members[work->memberIndex], 0, 1, 0.0f);
            break;
        }
        case 1:
            h_campFrStatusBeginPersonaSlideOut(work->child);
            work->childKind = 0;
            work->child = h_campFrStatusCreatePartyStatusDrawTask(task, 0x18be, work->members[work->memberIndex], 1, 1);
            break;
        }
        work->state = 2;
        break;
    case CAMP_MEMBER_ROOT_WAIT_CHILD_EXIT:
        if (kwlnTaskGetState(work->child) == KWLNTASK_STATE_DESTROY) {
            return KWLNTASK_STOP;
        }
        break;
    case CAMP_MEMBER_ROOT_CHANGE_MEMBER:
        if (kwlnTaskGetState(work->child) == KWLNTASK_STATE_DESTROY) {
            kwlnTaskDestroyWithHierarchy(sCampPanelTransitionTask);
            kwlnTaskDestroyWithHierarchy(sCampKaniControlTask);
            sCampPanelTransitionTask = campCreatePanelTransitionFor(task, work->members[work->memberIndex]);
            sCampKaniControlTask = campCreatePersonaKaniFor(task, datPersonaGetByPcId(work->members[work->memberIndex]),
                                                            work->members[work->memberIndex]);
            work->childKind = 0;
            work->child = h_campFrStatusCreatePartyStatusDrawTask(task, 0x18be, work->members[work->memberIndex], 1, 1);
            work->delay = 30;
            work->state = 2;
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
#undef h_campFrStatusCreatePersonaDrawTask
/* Target entry prototypes keep all callbacks visible before their first use. */
void h_campFrStatusDestroyPartyStatusRootTask(KwlnTask* task);
void* h_campFrStatusUpdateFrStatusDispTask(KwlnTask* task);
void h_campFrStatusDestroyFrStatusDispTask(KwlnTask* task);
void* h_campFrStatusUpdatePersonaDrawTask(KwlnTask* task);
void h_campFrStatusDestroyPersonaDrawTask(KwlnTask* task);
KwlnTask* h_campFrStatusCreatePersonaDrawTask(KwlnTask* parent, u32 priority, CampFloatPair origin, s16 personaIdx, s16 screenMode, s16 transitionKind, f32 unused);
void* h_campFrStatusUpdateFrStatusFlashDrawTask(KwlnTask* task);
u32 h_campFrStatusGetFlashDrawCommand(KwlnTask* task);
void h_campFrStatusRequestFlashAnimation(KwlnTask* task, s32 command);
void h_campFrStatusDestroyFrStatusFlashDrawTask(KwlnTask* task);
void* h_campTradeUpdateEquipmentSwapDrawTask(KwlnTask* task);
void h_campTradeDestroyEquipmentSwapDrawTask(KwlnTask* task);
void h_campTradeDestroyItemDiscardDrawTask(KwlnTask* task);
void datPsModelLoadTable(void) __attribute__((aligned(16)));
// FUN_001675b0
void h_campFrStatusDestroyPartyStatusRootTask(KwlnTask* task)
{
    RwFree(task->workData);
}

/* Update callback of the "H_FRStatusDisp" task that the status script commands start: builds the FR status window and
 * waits for it. */
// FUN_001675e0 MATCHING
void* h_campFrStatusUpdateFrStatusDispTask(KwlnTask* task)
{
    CampBridgeStateWork* work;
    s32 ready;
    work = (CampBridgeStateWork*)task->workData;
    switch (work->state) {
    case 0: {
        KwlnTask* child;
        datSetFlag(FLG_HIDE_DATE_HUD, 1);
        if (gCampSpriteSetupTask != 0) {
            child = 0;
        }
        else {
            CampSpriteSetupWork* setupWork;
            setupWork = (CampSpriteSetupWork*)RwCalloc(1, sizeof(CampSpriteSetupWork), 0x40000);
            if (setupWork == 0) {
                child = 0;
            }
            else {
                child = kwlnTaskCreate(task, "H_CampStatusSprSetupFile", KWLN_PRIO_ETC_DRAW,
                                     h_campUpdateSpriteSetupTask,
                                     h_campDestroySpriteSetupTask,
                                     setupWork);
                if (child == 0) {
                    child = 0;
                }
                else {
                    gCampSpriteSetupTask = child;
                    setupWork->archive = H_Cdvd_Request("camp/camp_status.pak", 1);
                }
            }
        }
        work->setupTask = (u32)child;
        work->activeTask = h_campFrStatusCreateFrStatusFlashDrawTask(task, 0x18bf);
        sCampFrStatusFlashTask = work->activeTask;
        work->state = 1;
        break;
    }
    case 1: {
        s16 screenMode;
        CampSkillScreenWork* skillWork;
        ready = 1;
        if (gCampSpriteSetupTask == 0) {
            ready = -1;
        }
        else if (((CampSpriteSetupWork*)gCampSpriteSetupTask->workData)->state == CAMP_SPRITE_SETUP_READY) {
            ready = 1;
        }
        else {
            ready = 0;
        }
        if ((ready != 0) && h_campFrStatusIsFlashDrawLoaded(work->activeTask)) {
            if (work->mode == 0) {
                s16 screenMode0;
                CampSocialScreenWork* socialWork;
                KwlnTask* nextTask0;
                screenMode0 = (s16)work->screenMode;
                socialWork = (CampSocialScreenWork*)RwCalloc(1, sizeof(CampSocialScreenWork), 0x40000);
                if (socialWork == 0) {
                    nextTask0 = 0;
                }
                else {
                    nextTask0 = (KwlnTask*)kwlnTaskCreate(
                        task, "H_CampFrStatusRoot", KWLN_PRIO_ETC_DRAW_MINUS_1,
                        h_campSystemUpdateFrStatusRootTask,
                        h_campSystemDestroyFrStatusRootTask,
                        socialWork);
                    if (nextTask0 == 0) {
                        nextTask0 = 0;
                    }
                    else {
                        socialWork->pcId = screenMode0;
                    }
                }
                work->activeTask = nextTask0;
            }
            else {
                KwlnTask* nextTask1;
                screenMode = (s16)work->screenMode;
                skillWork = (CampSkillScreenWork*)RwCalloc(1, sizeof(CampSkillScreenWork), 0x40000);
                if (skillWork == 0) {
                    nextTask1 = 0;
                }
                else {
                    nextTask1 = (KwlnTask*)kwlnTaskCreate(
                        task, "H_CampPartyStatusRoot", KWLN_PRIO_ETC_DRAW_MINUS_1,
                        h_campFrStatusUpdatePartyStatusRootTask,
                        h_campFrStatusDestroyPartyStatusRootTask,
                        skillWork);
                    if (nextTask1 == 0) {
                        nextTask1 = 0;
                    }
                    else {
                        skillWork->screenMode = screenMode;
                    }
                }
                work->activeTask = nextTask1;
            }
            work->state = 2;
        }
        break;
    }
    case 2:
        if (kwlnTaskGetState(work->activeTask) == KWLNTASK_STATE_DESTROY) {
            return KWLNTASK_STOP;
        }
        break;
    default:
        break;
    }
    return KWLNTASK_CONTINUE;
}

// FUN_001678e0
void h_campFrStatusDestroyFrStatusDispTask(KwlnTask* task)
{
    void* work;

    work = task->workData;
    sCampFrStatusFlashTask = 0;
    datSetFlag(FLG_HIDE_DATE_HUD, 0);
    RwFree(work);
}

/* measured: opt_lifetimes 5 edits -> 0 (retail reuses the task register for done and the case 3/5 fade level). */
#pragma push
#pragma opt_lifetimes on
/* Fade in the member's Persona before accepting input. Post Circle/Left as close/page commands and, when
 * transitionKind is set, R1/L1 as next/previous member. Stop after the exit animation. */
// FUN_00167930
void* h_campFrStatusUpdatePersonaDrawTask(KwlnTask* task)
{
    CampBridgeScreenWork* work;
    RwV2d origin;
    s32 level;
    s32 done;

    work = task->workData;
    origin.x = origin.y = 0.0f;
    switch (work->state) {
    case 0:
        h_campFrStatusRequestFlashAnimation(sCampFrStatusFlashTask, 2);
        work->childTask = h_campPersonaCreateDispCtlDrawTask(task, 0x18bf, 100.0f, datGetPersonaId(work->personaIdx), -1);
        work->state = 1;
        break;
    case 1:
        work->fadeTimer = 0;
        h_campRequestPcKaniTransition(sCampPanelTransitionTask, CAMP_PAGE_STATUS_PERSONA);
        h_campRequestPersonaKaniTransition(sCampKaniControlTask, CAMP_PAGE_STATUS_PERSONA);
        work->state = 2;
        break;
    case CAMP_MEMBER_PERSONA_ACTIVE:
        done = 0;
        h_campPersonaDispCtlDraw(work->childTask);
        if (work->screenMode == 0) {
            if (work->fadeTimer != 20) {
                work->fadeTimer++;
            } else {
                done = 1;
            }
            origin.x = origin.y = 0.0f;
            level = work->fadeTimer;
            FUN_00129b30(100.0f, origin, datPersonaGetByPcId(work->personaIdx), level);
        } else {
            if (work->opacity != 0xff) {
                work->opacity += 10;
                if (work->opacity > 0xff) {
                    work->opacity = 0xff;
                }
            } else {
                done = 1;
            }
            origin.x = origin.y = 0.0f;
            level = 0xff - work->opacity;
            FUN_0012ac60(100.0f, origin, datPersonaGetByPcId(work->personaIdx), level);
        }
        if (done != 0) {
            if (work->transitionKind == 0) {
                if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) != 0) {
                    sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
                    work->command = CAMP_FRSTATUS_CMD_CLOSE;
                } else {
                    u32 left = (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_LEFT) != 0 ||
                        (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_LEFT) != 0;
                    if (left != 0) {
                        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                        work->command = CAMP_FRSTATUS_CMD_SWITCH_PAGE;
                    }
                }
            } else if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) != 0) {
                sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
                work->command = CAMP_FRSTATUS_CMD_CLOSE;
            } else {
                u32 left = (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_LEFT) != 0 ||
                    (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_LEFT) != 0;
                if (left != 0) {
                    sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                    work->command = CAMP_FRSTATUS_CMD_SWITCH_PAGE;
                } else if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_R1) != 0) {
                    sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                    work->command = CAMP_FRSTATUS_CMD_NEXT_MEMBER;
                } else if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_L1) != 0) {
                    sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                    work->command = CAMP_FRSTATUS_CMD_PREVIOUS_MEMBER;
                }
            }
        }
        break;
    case CAMP_MEMBER_PERSONA_FADE_OUT:
        work->opacity -= 25;
        if (work->opacity < 0) {
            return KWLNTASK_STOP;
        }
        origin.x = origin.y = 0.0f;
        level = 0xff - work->opacity;
        FUN_0012ac60(100.0f, origin, datPersonaGetByPcId(work->personaIdx), level);
    case CAMP_MEMBER_PERSONA_START_SLIDE_OUT:
        origin.x = origin.y = 0.0f;
        FUN_0012ac60(100.0f, origin, datPersonaGetByPcId(work->personaIdx), 0);
        work->fadeTimer = 0;
        work->state = 5;
        break;
    case CAMP_MEMBER_PERSONA_SLIDE_OUT:
        if (work->fadeTimer == 10) {
            return KWLNTASK_STOP;
        }
        work->fadeTimer++;
        level = work->fadeTimer;
        FUN_0012a560(100.0f, origin, datPersonaGetByPcId(work->personaIdx), level);
        break;
    }
    return NULL;
}
#pragma pop

// FUN_00167ec0
void h_campFrStatusDestroyPersonaDrawTask(KwlnTask* task)
{
    RwFree(task->workData);
}

// Provisional name: page-state wording is the lane's reading of the body and its callers (Start the fade-out close of the FR status Persona page task), never executed (the screen is not reached by any route)
// FUN_00167EF0
void h_campFrStatusBeginPersonaClose(KwlnTask* task)
{
    CampBridgeScreenWork* work;

    work = task->workData;
    work->opacity = 0xff;
    work->state = 3;
}

// Provisional name: sets state 4 of the Persona bridge page task, which draws the page once and then runs h_campStatusDrawEntering with an ascending counter for 10 frames before the task stops: whether that reads as a slide-out on screen (the party sibling at 0x166c50 clearly slides, x -= 300) is not witnessed
// FUN_00167F10
void h_campFrStatusBeginPersonaSlideOut(KwlnTask* task)
{
    CampBridgeScreenWork* work;

    work = task->workData;
    work->fadeTimer = 0;
    work->state = 4;
}

// FUN_00167F30
u32 h_campFrStatusGetPersonaCommand(KwlnTask* task)
{
    return ((CampBridgeScreenWork*)task->workData)->command;
}

// FUN_00167f40
KwlnTask* h_campFrStatusCreatePersonaDrawTask(KwlnTask* parent, u32 priority, CampFloatPair origin,
                       s16 personaIdx, s16 screenMode, s16 transitionKind, f32 unused)
{
    CampBridgeScreenWork* work;
    KwlnTask* task;

    work = RwCalloc(1, sizeof(CampBridgeScreenWork), 0x40000);
    if (work == NULL) {
        return NULL;
    }
    task = kwlnTaskCreate(parent, "H_CampFrStatusPersonaDraw", priority, h_campFrStatusUpdatePersonaDrawTask, h_campFrStatusDestroyPersonaDrawTask, work);
    if (task == NULL) {
        return NULL;
    }
    work->origin = origin;
    work->active = 1;
    work->personaIdx = personaIdx;
    work->screenMode = screenMode;
    work->transitionKind = transitionKind;
    return task;
}

typedef struct CampScriptTaskWork
{
    u8 pad_00[4];   // 0x00
    u32 mode;           // 0x04
    u8 pad_08[8];   // 0x08
    u16 value;          // 0x10
    u8 pad_12[2];   // 0x12
} CampScriptTaskWork;

/* Script command 308: open the status window of one party member (task "H_FRStatusDisp", mode 0). */
// FUN_00168040
u32 h_campFrStatusScrCmd_OPEN_MEMBER_STATUS(void)
{
    s16 value;
    CampScriptTaskWork* work;
    KwlnTask* taskValue;
    value = scrGetIntPara(0);
    work = (CampScriptTaskWork*)RwCalloc(1, sizeof(CampScriptTaskWork), 0x40000);
    if (work == 0) {
        taskValue = 0;
    }
    else {
        taskValue = kwlnTaskCreate(0, "H_FRStatusDisp", KWLN_PRIO_FR_STATUS_DISP,
                                 h_campFrStatusUpdateFrStatusDispTask,
                                 h_campFrStatusDestroyFrStatusDispTask,
                                 work);
        if (taskValue == 0) {
            taskValue = 0;
        }
        else {
            work->value = value;
            work->mode = 0;
        }
    }
    sCampScriptTask = taskValue;
    return 1;
}

/* Script command 309: open the party status window (task "H_FRStatusDisp", mode 1: member list with L1 / R1). */
// FUN_00168100
u32 h_campFrStatusScrCmd_OPEN_PARTY_STATUS(void)
{
    s16 value;
    CampScriptTaskWork* work;
    KwlnTask* taskValue;
    value = (s16)scrGetIntPara(0);
    work = (CampScriptTaskWork*)RwCalloc(1, sizeof(CampScriptTaskWork), 0x40000);
    if (work == 0) {
        taskValue = 0;
    }
    else {
        taskValue = kwlnTaskCreate(0, "H_FRStatusDisp", KWLN_PRIO_FR_STATUS_DISP,
                                 h_campFrStatusUpdateFrStatusDispTask,
                                 h_campFrStatusDestroyFrStatusDispTask,
                                 work);
        if (taskValue == 0) {
            taskValue = 0;
        }
        else {
            work->value = value;
            work->mode = 1;
        }
    }
    sCampScriptTask = taskValue;
    return 1;
}

// FUN_001681d0
bool h_campFrStatusScrCmd_WAIT_STATUS_CLOSED(void)
{
    u32 state;

    state = kwlnTaskGetState(sCampScriptTask);
    if (state == KWLNTASK_STATE_DESTROY) {
        sCampScriptTask = 0;
        return 1;
    }
    return 0;
}

/* Update of "H_FrStatusFlashDraw": loads camp/anm_status.pak, then starts the maestro animation of the current mode
 * (if_c_sta_nakama01 / 07 / 09, if_c_equ_trade01), waits for it to initialise and, in mode 3, fades the source
 * animation out over 10 frames. */
// FUN_00168220
void* h_campFrStatusUpdateFrStatusFlashDrawTask(KwlnTask* task)
{
    CampBridgeBlendWork* work;
    KwlnTask* child;
    s32 frame;

    work = (CampBridgeBlendWork*)task->workData;
    switch (work->state) {
    case 0:
        work->archive = H_Cdvd_Request("camp/anm_status.pak", 1);
        work->state = 1;
        break;
    case 1:
        if (H_Cdvd_IsFileLoaded(work->archive) != 0) {
            work->state = 2;
        }
        break;
    case CAMP_MEMBER_BLEND_CREATE_TARGET:
        switch (work->mode) {
        case 0:
            child = H_Maestro_CreateTask(task, KWLN_PRIO_MAESTRO_18BD,
                                              "camp/status/anm/if_c_sta_nakama01.anm");
            work->targetTask = child;
            break;
        case 1:
            child = H_Maestro_CreateTask(task, KWLN_PRIO_MAESTRO_18BD,
                                              "camp/status/anm/if_c_sta_nakama07.anm");
            work->targetTask = child;
            break;
        case CAMP_MEMBER_BLEND_NAKAMA09:
            child = H_Maestro_CreateTask(task, KWLN_PRIO_MAESTRO_18BD,
                                              "camp/status/anm/if_c_sta_nakama09.anm");
            work->targetTask = child;
            break;
        case CAMP_MEMBER_BLEND_EQU_TRADE01:
            child = H_Maestro_CreateTask(task, KWLN_PRIO_MAESTRO_18BD,
                                              "camp/status/anm/if_c_equ_trade01.anm");
            work->targetTask = child;
            break;
        }
        work->timer = 0;
        work->state = 4;
        break;
    case CAMP_MEMBER_BLEND_WAIT_INIT:
        if (H_Maestro_FinishedInit(work->targetTask) == 1) {
            sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_PAGE);
            H_Maestro_RequestDraw(work->targetTask);
            H_Maestro_SetHoldAtEnd(work->targetTask, 1);
            work->state = 5;
        }
        break;
    case CAMP_MEMBER_BLEND_WAIT_ANIMATION:
        if (work->mode == CAMP_MEMBER_BLEND_EQU_TRADE01) {
            if (work->timer != 10) {
                work->timer++;
            }
            H_Maestro_SetAlphaMult(work->sourceTask,
                         1.0f - (f32)(s32)work->timer / 10.0f);
        }
        if (H_Maestro_IsAnimationFinished(work->targetTask) != 0) {
            if (work->mode != CAMP_MEMBER_BLEND_EQU_TRADE01) {
                if (work->sourceTask != 0) {
                    kwlnTaskDestroyWithHierarchy(work->sourceTask);
                }
                work->sourceTask = work->targetTask;
                work->targetTask = 0;
            }
            else {
                H_Maestro_SetAlphaMult(work->sourceTask, 0.0f);
            }
            work->state = 2;
        }
        break;
    case CAMP_MEMBER_BLEND_FADE_SOURCE:
        frame = (s32)work->timer - 1;
        work->timer = (u32)frame;
        if (frame != 0) {
            H_Maestro_SetAlphaMult(work->sourceTask,
                         (f32)frame / 10.0f);
        }
        else {
            return KWLNTASK_STOP;
        }
        break;
    case CAMP_MEMBER_BLEND_RESTORE_SOURCE:
        frame = (s32)work->timer - 1;
        work->timer = (u32)frame;
        if (frame != 0) {
            H_Maestro_SetAlphaMult(work->targetTask,
                         (f32)frame / 10.0f);
            H_Maestro_SetAlphaMult(work->sourceTask,
                         1.0f - (f32)frame / 10.0f);
        }
        else {
            if (work->targetTask != 0) {
                kwlnTaskDestroyWithHierarchy(work->targetTask);
            }
            H_Maestro_SetAlphaMult(work->sourceTask, 1.0f);
            work->targetTask = 0;
            work->state = 2;
        }
        break;
    }
    return KWLNTASK_CONTINUE;
}

// Provisional name: the flash draw (a screen-flash effect on the Persona page) is a transient not in the 3 shots
// FUN_001685B0
bool h_campFrStatusIsFlashDrawLoaded(KwlnTask* task)
{
    return *(u32*)task->workData == 2;
}

// Provisional name: the flash draw (a screen-flash effect on the Persona page) is a transient not in the 3 shots
// FUN_001685D0
u32 h_campFrStatusGetFlashDrawCommand(KwlnTask* task)
{
    return ((u32*)task->workData)[2];
}

/* Request the next backdrop animation (nakama = party member status, or the equipment trade view) of the
 * "H_FrStatusFlashDraw" task for a page change. */
// FUN_001685e0
void h_campFrStatusRequestFlashAnimation(KwlnTask* task, s32 command)
{
    CampBridgeBlendWork* work;
    s32 state;

    work = task->workData;
    state = (s32)work->command;
    switch (state) {
    case 0:
        if (command == 1) {
            work->mode = 0;
            work->state = 3;
            work->command = (u32)command;
        }
        break;
    case 1:
        switch (command) {
        case 1:
            break;
        case CAMP_MEMBER_CMD_PERSONA:
            work->mode = 1;
            work->state = 3;
            break;
        case CAMP_MEMBER_CMD_FADE_SOURCE:
            work->timer = 10;
            work->state = 6;
            break;
        case CAMP_MEMBER_CMD_EQUIPMENT_TRADE:
            work->mode = 3;
            work->state = 3;
            break;
        }
        work->command = (u32)command;
        break;
    case 2:
        switch (command) {
        case 1:
            work->mode = 2;
            work->state = 3;
            break;
        case CAMP_MEMBER_CMD_PERSONA:
            break;
        case CAMP_MEMBER_CMD_FADE_SOURCE:
            work->timer = 10;
            work->state = 6;
            break;
        }
        work->command = (u32)command;
        break;
    case 4:
        work->timer = 10;
        work->state = 7;
        work->command = (u32)command;
        break;
    default:
        break;
    }
}

// FUN_00168720
void h_campFrStatusDestroyFrStatusFlashDrawTask(KwlnTask* task)
{
    CampBridgeBlendWork* work;

    work = task->workData;
    if (work->archive != 0) {
        H_Cdvd_Destroy(work->archive);
    }
    work->archive = 0;
    RwFree(work);
}

/* Creates the "H_FrStatusFlashDraw" task (0x1c-byte CampBridgeBlendWork) with its update / destroy callbacks. */
// FUN_00168770
KwlnTask* h_campFrStatusCreateFrStatusFlashDrawTask(KwlnTask* parent, u32 priority)
{
    void* work;
    KwlnTask* taskValue;

    work = RwCalloc(1, 0x1c, 0x40000);
    if (work == 0) {
        return 0;
    }
    taskValue = kwlnTaskCreate(parent, "H_FrStatusFlashDraw", priority,
                             h_campFrStatusUpdateFrStatusFlashDrawTask,
                             h_campFrStatusDestroyFrStatusFlashDrawTask,
                             work);
    if (taskValue == 0) {
        return 0;
    }
    return taskValue;
}




/* measured: 0 edits with both; opt_loop_invariants off 11 (the -1 fill value is hoisted out of the list loops), opt_lifetimes
 * off 10 (retail reuses the task register for the loaded flag and a caller-saved counter for the list loops). */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Load the trade sprites and show the member's equipment. Confirming a replacement swaps IDs, effects and stats
 * with hero stock, marks the member slot and refreshes the list. Cancel backs out; stop after fading out. */
// FUN_00168810
void* h_campTradeUpdateEquipmentSwapDrawTask(KwlnTask* task)
{
    CampTargetLoadWork* work;
    CampEquipmentWork* list;
    CampPair origin;
    u32 size;
    s32 i;
    s32 loaded;
    s32 ready;
    s32 fade;

    work = task->workData;
    switch (work->state) {
    case 0:
        if (H_Cdvd_IsFileLoaded(work->archive) != 0) {
            work->resources[0] = campD8LoadSpritePackFromMemory(H_Cdvd_ArchiveGetFile(work->archive, 0, &size));
            work->resources[1] = campD8LoadSpritePackFromMemory(H_Cdvd_ArchiveGetFile(work->archive, 1, &size));
            work->childTask = h_perefect2CreateCampSprSetupFileTask(task, 1);
            gCampScreenSprites[0] = work->resources[0];
            gCampScreenSprites[1] = work->resources[1];
            work->state = 1;
        }
        break;
    case 1:
        loaded = 1;
        for (i = 0; i < 2; i++) {
            if (work->resources[i] != NULL && campD8IsSpritePackLoaded(&work->resources[i]->state) == 0) {
                loaded = 0;
            }
        }
        if (gCampSpriteSetupTask == NULL) {
            ready = -1;
        } else if (((CampSpriteSetupWork*)gCampSpriteSetupTask->workData)->state == CAMP_SPRITE_SETUP_READY) {
            ready = 1;
        } else {
            ready = 0;
        }
        if (ready == 1 && loaded != 0) {
            work->frame = 0;
            list = RwCalloc(1, sizeof(CampEquipmentWork), 0x40000);
            for (i = 0; i < 320; i++) {
                list->entries[i].itemId = -1;
                list->entries[i].unused08 = 0;
                list->entries[i].sourceIndex = -1;
                list->entries[i].ownedFlag = 0;
            }
            work->listA = list;
            list = RwCalloc(1, sizeof(CampEquipmentWork), 0x40000);
            for (i = 0; i < 320; i++) {
                list->entries[i].itemId = -1;
                list->entries[i].unused08 = 0;
                list->entries[i].sourceIndex = -1;
                list->entries[i].ownedFlag = 0;
            }
            work->listB = list;
            h_campBuildEquippedList(work->drawIdWord, work->listA);
            work->state = 2;
        }
        break;
    case CAMP_SWAP_FADE_IN:
        work->frame++;
        if (work->frame >= 10) {
            work->state = 3;
        }
        fade = 0xff - work->frame * 0xff / 10;
        origin.x = origin.y = 0.0f;
        h_campTradeDrawEquipmentList(work->drawIdWord, origin, work->listA, fade);
        break;
    case CAMP_SWAP_FIRST_LIST:
        if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) != 0) {
            sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
            work->state = 6;
        } else if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) != 0) {
            sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
            h_campBuildChangeEquipmentList(work->listB, work->drawIdWord, work->listA->selectedEntry);
            if (work->listB->entryCount != 0) {
                work->state = 4;
            } else {
                nmMesWindowRequestCurrentMessage(4);
                work->state = 5;
            }
        } else {
            h_campUpdatePagedCursor(work->listA->entryCount, 5, &work->listA->firstVisibleEntry,
                                    &work->listA->selectedEntry);
        }
        origin.x = origin.y = 0.0f;
        h_campTradeDrawEquipmentList(work->drawIdWord, origin, work->listA, 0);
        break;
    case CAMP_SWAP_SECOND_LIST:
        if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) != 0) {
            sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
            work->state = 3;
        } else if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) != 0) {
            s32 memberIdx;
            s32 heroIdx;
            u16 itemId;
            u32 value720;
            u8 value810;
            u8 effect;
            u16 value9f0;
            u16 valueae0;
            u16 valuebd0;
            u16 valuecc0;

            sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
            memberIdx = work->listA->entries[work->listA->selectedEntry].sourceIndex;
            heroIdx = work->listB->entries[work->listB->firstVisibleEntry + work->listB->selectedEntry].sourceIndex;
            itemId = datGetEquipmentId(work->drawIdWord, memberIdx);
            value720 = datGetEquipmentType(work->drawIdWord, memberIdx);
            value810 = datGetEquipmentRank(work->drawIdWord, memberIdx);
            effect = datGetEquipmentEffect(work->drawIdWord, memberIdx);
            value9f0 = datGetEquipmentAttack(work->drawIdWord, memberIdx);
            valueae0 = datGetEquipmentAccuracy(work->drawIdWord, memberIdx);
            valuebd0 = datGetEquipmentDefense(work->drawIdWord, memberIdx);
            valuecc0 = datGetEquipmentEvasion(work->drawIdWord, memberIdx);
            datSetEquipmentId(work->drawIdWord, memberIdx, datGetEquipmentId(PC_HERO, heroIdx));
            datSetEquipmentType(work->drawIdWord, memberIdx, datGetEquipmentType(PC_HERO, heroIdx));
            datSetEquipmentRank(work->drawIdWord, memberIdx, datGetEquipmentRank(PC_HERO, heroIdx));
            datSetEquipmentEffect(work->drawIdWord, memberIdx, datGetEquipmentEffect(PC_HERO, heroIdx));
            datSetEquipmentAccuracy(work->drawIdWord, memberIdx, datGetEquipmentAccuracy(PC_HERO, heroIdx));
            datSetEquipmentDefense(work->drawIdWord, memberIdx, datGetEquipmentDefense(PC_HERO, heroIdx));
            datSetEquipmentEvasion(work->drawIdWord, memberIdx, datGetEquipmentEvasion(PC_HERO, heroIdx));
            datSetEquipmentAttack(work->drawIdWord, memberIdx, datGetEquipmentAttack(PC_HERO, heroIdx));
            datSetEquipmentId(PC_HERO, heroIdx, itemId);
            datSetEquipmentType(PC_HERO, heroIdx, value720);
            datSetEquipmentRank(PC_HERO, heroIdx, value810);
            datSetEquipmentEffect(PC_HERO, heroIdx, effect);
            datSetEquipmentAccuracy(PC_HERO, heroIdx, valueae0);
            datSetEquipmentDefense(PC_HERO, heroIdx, valuebd0);
            datSetEquipmentEvasion(PC_HERO, heroIdx, valuecc0);
            datSetEquipmentAttack(PC_HERO, heroIdx, value9f0);
            datMarkPartyEquipmentPlayerSupplied(work->drawIdWord, memberIdx);
            h_campBuildEquippedList(work->drawIdWord, work->listA);
            work->state = 3;
        } else {
            h_campUpdatePagedCursor(work->listB->entryCount, 5, &work->listB->firstVisibleEntry,
                                    &work->listB->selectedEntry);
        }
        origin.x = origin.y = 0.0f;
        h_campTradeDrawEquipmentSwap(work->drawIdWord, origin, work->listA, work->listB, 0);
        break;
    case CAMP_SWAP_WAIT_MESSAGE:
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowReleaseCurrent();
            work->state = 3;
        }
        origin.x = origin.y = 0.0f;
        h_campTradeDrawEquipmentList(work->drawIdWord, origin, work->listA, 0);
        break;
    case CAMP_SWAP_FADE_OUT:
        work->frame--;
        if (work->frame <= 0) {
            work->state = 7;
        }
        fade = 0xff - work->frame * 0xff / 10;
        origin.x = origin.y = 0.0f;
        h_campTradeDrawEquipmentList(work->drawIdWord, origin, work->listA, fade);
        break;
    case CAMP_SWAP_STOP:
        return KWLNTASK_STOP;
    }
    return NULL;
}
#pragma pop

/* Destroy callback of the equipment swap screen task. */
// FUN_00169040
void h_campTradeDestroyEquipmentSwapDrawTask(KwlnTask* task)
{
    CampTargetLoadWork* work;
    MaestroBlobNode** slot;
    s32 i;

    work = task->workData;
    if (work->listA != NULL) {
        RwFree(work->listA);
        work->listA = NULL;
    }
    if (work->listB != NULL) {
        RwFree(work->listB);
        work->listB = NULL;
    }
    for (i = 0; i < 2; i++) {
        slot = &work->resources[i];
        if (*slot != NULL) {
            campD8FreeSpritePack(*slot);
        }
        gCampScreenSprites[i] = 0;
    }
    RwFree(work);
}

/* Preserve the single floating zero shared by the backdrop X and Y arguments. */
#pragma push
#pragma opt_dead_assignments off
// Provisional name: page-state wording is the lane's reading of the body and its callers (Draw the equipment swap screen with the hero's list only), never executed (the screen is not reached by any route)
// FUN_00169110
void h_campTradeDrawEquipmentList(s16 sourceId, CampPair position, CampEquipmentWork* work, s32 fade)
{
    s32 inverseFade = 255 - fade;
    CampPair panel;
    const f32* near;
    f32 depth;
    const CampPair* origin = &position;
    panel.x = 40.0f + origin->x;
    panel.y = 50.0f + origin->y;
    near = &RwIm2DGetNearScreenZ();
    depth = bpTexGetDepth(41);
    H_Maestro_DrawFilledRect(*near - depth, 0x20808000U | inverseFade, 0.0f, 0.0f, 640, 448);
    depth = bpTexGetDepth(40);
    h_campTradeDrawEquipmentRows(panel, *near - depth, work, fade);
}
#pragma pop
/* Preserve the single floating zero shared by the backdrop X and Y arguments. */
#pragma push
#pragma opt_dead_assignments off
// Provisional name: page-state wording is the lane's reading of the body and its callers (Draw the equipment swap screen with both lists (member and hero)), never executed (the screen is not reached by any route)
// FUN_001691F0
void h_campTradeDrawEquipmentSwap(s16 sourceId, CampPair position, CampEquipmentWork* primary, CampEquipmentWork* other, s32 fade)
{
    f32 y = position.y;
    s32 inverseFade = 255 - fade;
    CampPair panel;
    const f32* near = &RwIm2DGetNearScreenZ();
    f32 depth;
    f32 x;

    depth = bpTexGetDepth(41);
    H_Maestro_DrawFilledRect(*near - depth, 0x20808000U | inverseFade, 0.0f, 0.0f, 640, 448);
    {
        const CampPair* origin = &position;
        x = 40.0f + origin->x;
    }
    panel.x = x;
    panel.y = 50.0f + y;
    depth = bpTexGetDepth(40);
    h_campTradeDrawEquipmentDetail(panel, *near - depth, primary, fade);
    panel.x = x;
    panel.y = 80.0f + y;
    depth = bpTexGetDepth(40);
    h_campTradeDrawEquipmentRows(panel, *near - depth, other, fade);
}
#pragma pop

// Creates the target-list loader task (its work block is freed by h_campTradeDestroyEquipmentSwapDrawTask).
static inline KwlnTask* campCreateTargetLoadTask(s16 pcId)
{
    CampTargetLoadWork* work;
    KwlnTask* task;

    work = RwCalloc(1, sizeof(CampTargetLoadWork), 0x40000);
    if (work == NULL) {
        return NULL;
    }
    task = kwlnTaskCreate(NULL, "H_CampTradeDraw", KWLN_PRIO_ETC_DRAW, h_campTradeUpdateEquipmentSwapDrawTask, h_campTradeDestroyEquipmentSwapDrawTask, work);
    if (task == NULL) {
        return NULL;
    }
    work->drawIdWord = pcId;
    work->archive = H_Cdvd_Request("camp/camp_item.pak", 1);
    return task;
}

// FUN_00169330
u32 h_campTradeScrCmd_START_EQUIPMENT_SWAP(void)
{
    s16 pcId;

    pcId = scrGetIntPara(0);
    sCampTargetLoadTask = campCreateTargetLoadTask(pcId);
    return 1;
}

/* Script command 322: wait until the equipment swap screen has finished. */
// FUN_00169420
bool h_campTradeScrCmd_WAIT_EQUIPMENT_SWAP(void)
{
    if (kwlnTaskGetState(sCampTargetLoadTask) == KWLNTASK_STATE_DESTROY) {
        sCampTargetLoadTask = NULL;
        return 1;
    }
    return 0;
}

void h_campTradeDrawItemDiscard(MaestroBlobNode** resources, CampPair position, CampEquipmentWork* list, s32 fade);

/* measured: 0 edits with both; opt_loop_invariants off 6 (the -1 fill value is hoisted out of the list loop), opt_lifetimes
 * off 18 (retail splits the counters and the loaded flag across the case 1 and case 4 loops). */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Item discard screen task (scrComu): loads the sprite archives, lists the hero's items, and on Cross asks for confirmation;
 * a confirmed discard clears the item, rebuilds the list and keeps the cursor in range, then hands every carried equipment
 * record back to the shared inventory (datAddHeroEquipment) before closing. */
// FUN_00169470
void* h_campTradeUpdateItemDiscardDrawTask(KwlnTask* task)
{
    CampTargetMenuWork* work;
    CampEquipmentWork* list;
    DatEquipment record;
    CampPair origin;
    u32 size;
    s32 i;
    s32 loaded;
    s32 selected;
    s32 first;
    s32 fade;

    work = task->workData;
    switch (work->state) {
    case 0:
        if (H_Cdvd_IsFileLoaded(work->archive) != 0) {
            work->resources[0] = campD8LoadSpritePackFromMemory(H_Cdvd_ArchiveGetFile(work->archive, 0, &size));
            work->resources[1] = campD8LoadSpritePackFromMemory(H_Cdvd_ArchiveGetFile(work->archive, 1, &size));
            work->childTask = h_perefect2CreateCampSprSetupFileTask(task, 1);
            work->state = 1;
        }
        break;
    case 1:
        loaded = 1;
        for (i = 0; i < 2; i++) {
            if (work->resources[i] != NULL && campD8IsSpritePackLoaded(&work->resources[i]->state) == 0) {
                loaded = 0;
            }
        }
        if (loaded != 0) {
            work->frame = 0;
            list = RwCalloc(1, sizeof(CampEquipmentWork), 0x40000);
            for (i = 0; i < 320; i++) {
                list->entries[i].itemId = -1;
                list->entries[i].unused08 = 0;
                list->entries[i].sourceIndex = -1;
                list->entries[i].ownedFlag = 0;
            }
            work->list = list;
            h_campBuildDiscardList(list);
            work->state = 2;
            work->resultTask = brItemCreateStockOverBgTask(task, work->resources[1]);
        }
        break;
    case CAMP_DISCARD_FADE_IN:
        work->frame++;
        if (work->frame >= 20) {
            work->state = 3;
        }
        fade = 0xff - work->frame * 0xff / 20;
        origin.x = origin.y = 0.0f;
        h_campTradeDrawItemDiscard(work->resources, origin, work->list, fade);
        break;
    case CAMP_DISCARD_LIST_INPUT:
        if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) != 0) {
            sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
            if (work->list->entries[work->list->firstVisibleEntry + work->list->selectedEntry].availableFlag != 0) {
                nmMesWindowRequestCurrentMessage(5);
                nmMesWindowQueueCurrentChoice(0);
                nmMesWindowSetCurrentDefaultChoice(0);
                work->state = 4;
            } else {
                nmMesWindowRequestCurrentMessage(6);
                work->state = 5;
            }
        } else {
            first = work->list->firstVisibleEntry;
            selected = work->list->selectedEntry;
            h_campUpdatePagedCursor(work->list->entryCount, 6, &first, &selected);
            work->list->firstVisibleEntry = first;
            work->list->selectedEntry = selected;
        }
        origin.x = origin.y = 0.0f;
        h_campTradeDrawItemDiscard(work->resources, origin, work->list, 0);
        break;
    case CAMP_DISCARD_WAIT_CHOICE:
        if (nmMesWindowCurrentOpenState() == 0) {
            switch (nmMesWindowGetCurrentChoice()) {
            case 0: {
                s32 index = work->list->entries[work->list->firstVisibleEntry + work->list->selectedEntry].sourceIndex;
                s32 oldFirst;
                s32 oldSelected;
                if (index >= 0x1000) {
                    datSetEquipmentId(-1, index - 0x1000, 0);
                } else {
                    datSetEquipmentId(PC_HERO, index, 0);
                }
                oldFirst = work->list->firstVisibleEntry;
                oldSelected = work->list->selectedEntry;
                h_campBuildDiscardList(work->list);
                if (work->list->entryCount < 6) {
                    work->list->firstVisibleEntry = 0;
                    if (work->list->entryCount - 1 < oldSelected) {
                        work->list->selectedEntry = work->list->entryCount - 1;
                    } else {
                        work->list->selectedEntry = oldSelected;
                    }
                } else if (work->list->entryCount - 6 < oldFirst) {
                    work->list->firstVisibleEntry = work->list->entryCount - 6;
                    work->list->selectedEntry = oldSelected;
                }
                break;
            }
            case 1:
                break;
            }
            nmMesWindowReleaseCurrent();
            if (work->list->entryCount <= 300) {
                for (i = 0; i < 20; i++) {
                    if (datGetEquipmentId(-1, i) != 0) {
                        record.id = datGetEquipmentId(-1, i);
                        record.type = datGetEquipmentType(-1, i);
                        record.rank = datGetEquipmentRank(-1, i);
                        record.effect = datGetEquipmentEffect(-1, i);
                        record.attack = datGetEquipmentAttack(-1, i);
                        record.accuracy = datGetEquipmentAccuracy(-1, i);
                        record.defense = datGetEquipmentDefense(-1, i);
                        record.evasion = datGetEquipmentEvasion(-1, i);
                        datSetEquipmentId(-1, i, 0);
                        datAddHeroEquipment(&record);
                    }
                }
                brItemStartStockOverBgOutro();
                work->frame = 10;
                work->state = 6;
            } else {
                work->state = 3;
            }
        }
        origin.x = origin.y = 0.0f;
        h_campTradeDrawItemDiscard(work->resources, origin, work->list, 0);
        break;
    case CAMP_DISCARD_WAIT_MESSAGE:
        if (nmMesWindowCurrentOpenState() == 0) {
            nmMesWindowReleaseCurrent();
            work->state = 3;
        }
        origin.x = origin.y = 0.0f;
        h_campTradeDrawItemDiscard(work->resources, origin, work->list, 0);
        break;
    case CAMP_DISCARD_FADE_OUT:
        work->frame--;
        if (work->frame <= 0) {
            work->state = 7;
        }
        fade = 0xff - work->frame * 0xff / 10;
        origin.x = origin.y = 0.0f;
        h_campTradeDrawItemDiscard(work->resources, origin, work->list, fade);
        break;
    case CAMP_DISCARD_STOP:
        return KWLNTASK_STOP;
    }
    return NULL;
}
#pragma pop
/* Destroy callback of the item discard screen task. */
// FUN_00169AE0
void h_campTradeDestroyItemDiscardDrawTask(KwlnTask* task)
{
    CampTargetMenuWork* work;
    MaestroBlobNode** slot;
    s32 i;

    work = task->workData;
    if (work->list != NULL) {
        RwFree(work->list);
        work->list = NULL;
    }
    for (i = 0; i < 2; i++) {
        slot = &work->resources[i];
        if (*slot != NULL) {
            campD8FreeSpritePack(*slot);
        }
    }
    if (work->archive != NULL) {
        H_Cdvd_Destroy(work->archive);
    }
    work->archive = NULL;
    RwFree(work);
}

void h_campTradeDrawDiscardList(MaestroBlobNode** resources, CampPair position, f32 depth, CampEquipmentWork* list, s32 fade);
void h_campTradeDrawDiscardDetail(MaestroBlobNode** resources, CampPair position, f32 depth, CampEquipmentWork* list, s32 fade);

/* Item discard screen draw: the list and detail panels, the frame sprites, the item count (three tinted digits) and the
 * capacity 300 in the fixed digits. */
// Provisional name: page-state wording is the lane's reading of the body and its callers (Draw the item discard screen (list, detail, item count / 300)), never executed (the screen is not reached by any route)
// FUN_00169B90
void h_campTradeDrawItemDiscard(MaestroBlobNode** resources, CampPair position, CampEquipmentWork* list, s32 fade)
{
    f32 y;
    s32 count;
    s32 drewHundreds;
    CampPair panel;
    /* Retail passes the unset s4 as the sprite parent, which the draw API ignores. */
    MaestroRenderNode* inheritedParent;

    y = position.y;
    panel.x = position.x;
    panel.y = y;
    h_campTradeDrawDiscardList(resources, panel, RwIm2DGetNearScreenZ() - bpTexGetDepth(40), list, fade);
    panel.x = position.x;
    panel.y = y;
    h_campTradeDrawDiscardDetail(resources, panel, RwIm2DGetNearScreenZ() - bpTexGetDepth(40), list, fade);
    campD8DrawSprite(inheritedParent, resources[1], 0x31, 240.0f + position.x, 18.0f + y, fade,
                  RwIm2DGetNearScreenZ() - bpTexGetDepth(40));
    campD8DrawSprite(inheritedParent, resources[1], 0x32, 416.0f + position.x, 18.0f + y, fade,
                  RwIm2DGetNearScreenZ() - bpTexGetDepth(40));
    campD8DrawSprite(inheritedParent, resources[1], 0x38, 468.0f + position.x, 408.0f + y, fade,
                  RwIm2DGetNearScreenZ() - bpTexGetDepth(40));
    campD8DrawSprite(inheritedParent, resources[1], 0x33, 386.0f + position.x, (f32)379 + y, fade,
                  RwIm2DGetNearScreenZ() - bpTexGetDepth(40));
    count = list->entryCount;
    drewHundreds = 0;
    if (count >= 100) {
        drewHundreds = 1;
        campD8DrawSpriteTinted(inheritedParent, resources[1], count / 100 + 0x27, 468.0f + position.x, 384.0f + y, fade, 0x62,
                      0xae, 0xff, RwIm2DGetNearScreenZ() - bpTexGetDepth(40));
        count %= 100;
    }
    if (drewHundreds != 0 || count >= 10) {
        campD8DrawSpriteTinted(inheritedParent, resources[1], count / 10 + 0x27, (f32)495 + position.x, 384.0f + y, fade, 0x62,
                      0xae, 0xff, RwIm2DGetNearScreenZ() - bpTexGetDepth(40));
    }
    campD8DrawSpriteTinted(inheritedParent, resources[1], count % 10 + 0x27, (f32)522 + position.x, 384.0f + y, fade, 0x62, 0xae,
                  0xff, RwIm2DGetNearScreenZ() - bpTexGetDepth(40));
    campD8DrawSpriteTintedScaled(inheritedParent, resources[1], 0x2a, (f32)565 + position.x, 404.0f + y, 0xbae, fade, 4, 0x2a, 0x46,
                  RwIm2DGetNearScreenZ() - bpTexGetDepth(40));
    campD8DrawSpriteTintedScaled(inheritedParent, resources[1], 0x27, 584.0f + position.x, 404.0f + y, 0xbae, fade, 4, 0x2a, 0x46,
                  RwIm2DGetNearScreenZ() - bpTexGetDepth(40));
    campD8DrawSpriteTintedScaled(inheritedParent, resources[1], 0x27, (f32)603 + position.x, 404.0f + y, 0xbae, fade, 4, 0x2a, 0x46,
                  RwIm2DGetNearScreenZ() - bpTexGetDepth(40));
}
/* measured: h_campScrCmd_TRANSFER_MEMBER_COLLECTED_ITEMS opt_lifetimes off 57 edits -> on 0 (retail splits the shared loop counter and the count). */
#pragma push
#pragma opt_lifetimes on
/* Creates the item discard task (its work block is freed by h_campTradeDestroyItemDiscardDrawTask). */
static inline KwlnTask* campCreateItemDiscardTask(void)
{
    CampTargetMenuWork* work;
    KwlnTask* task;

    work = RwCalloc(1, sizeof(CampTargetMenuWork), 0x40000);
    if (work == NULL) {
        return NULL;
    }
    task = kwlnTaskCreate(NULL, "H_CampTradeDraw", KWLN_PRIO_ETC_DRAW, h_campTradeUpdateItemDiscardDrawTask, h_campTradeDestroyItemDiscardDrawTask, work);
    if (task == NULL) {
        return NULL;
    }
    work->archive = H_Cdvd_Request("camp/camp_drop.pak", 1);
    return task;
}

/* scrComu: a member hands his items over to the hero. Script parameter 0 is the member (1 for the hero's own stock): the
 * consumables (ids 4000..4299 for the hero, the 20 carried slots otherwise) are added to the hero's stack (99 at most) and
 * cleared, then the equipment goes back to the inventory, or to the discard screen when it would exceed 300 records. */
// FUN_0016A030
u32 h_campScrCmd_TRANSFER_MEMBER_COLLECTED_ITEMS(void)
{
    s32 pcId;
    s32 owner;
    s32 i;
    s32 count;
    s32 carried;
    s32 stock;
    DatEquipment record;

    pcId = scrGetIntPara(0);
    if (pcId == PC_HERO) {
        owner = -1;
    } else {
        owner = pcId + 0x100;
    }
    if (pcId == PC_HERO) {
        for (i = 0; i < 300; i++) {
            if (datGetItemCount(owner, i + 4000) != 0) {
                count = datGetItemCount(owner, i + 4000) + datGetItemCount(PC_HERO, i + 4000);
                if (count > 99) {
                    count = 99;
                }
                datSetItemCount(PC_HERO, i + 4000, count);
                datSetItemCount(owner, i + 4000, 0);
            }
        }
    } else {
        for (i = 0; i < 20; i++) {
            if (datGetEquipPairId(pcId, i) != 0 && datGetEquipPairValue(pcId, i) != 0) {
                s32 item = datGetEquipPairId(pcId, i);
                count = datGetEquipPairValue(pcId, i) + datGetItemCount(PC_HERO, item);
                if (count > 99) {
                    count = 99;
                }
                datSetItemCount(PC_HERO, item, count);
                datSetEquipPairId(pcId, i, 0);
                datSetEquipPairValue(pcId, i, 0);
            }
        }
    }
    carried = 0;
    for (i = 0; i < 20; i++) {
        if (datGetEquipmentId(owner, i) != 0) {
            carried++;
        }
    }
    stock = 0;
    for (i = 0; i < 300; i++) {
        if (datGetEquipmentId(PC_HERO, i) != 0) {
            stock++;
        }
    }
    if (carried + stock > 300) {
        if (owner != -1) {
            for (i = 0; i < 20; i++) {
                if (datGetEquipmentId(owner, i) != 0) {
                    datSetEquipmentId(-1, i, datGetEquipmentId(owner, i));
                    datSetEquipmentType(-1, i, datGetEquipmentType(owner, i));
                    datSetEquipmentRank(-1, i, datGetEquipmentRank(owner, i));
                    datSetEquipmentEffect(-1, i, datGetEquipmentEffect(owner, i));
                    datSetEquipmentAttack(-1, i, datGetEquipmentAttack(owner, i));
                    datSetEquipmentAccuracy(-1, i, datGetEquipmentAccuracy(owner, i));
                    datSetEquipmentDefense(-1, i, datGetEquipmentDefense(owner, i));
                    datSetEquipmentEvasion(-1, i, datGetEquipmentEvasion(owner, i));
                    datSetEquipmentId(owner, i, 0);
                }
            }
        }
        sCampItemDiscardTask = campCreateItemDiscardTask();
    } else {
        for (i = 0; i < 20; i++) {
            if (datGetEquipmentId(owner, i) != 0) {
                record.id = datGetEquipmentId(owner, i);
                record.type = datGetEquipmentType(owner, i);
                record.rank = datGetEquipmentRank(owner, i);
                record.effect = datGetEquipmentEffect(owner, i);
                record.attack = datGetEquipmentAttack(owner, i);
                record.accuracy = datGetEquipmentAccuracy(owner, i);
                record.defense = datGetEquipmentDefense(owner, i);
                record.evasion = datGetEquipmentEvasion(owner, i);
                datSetEquipmentId(owner, i, 0);
                datAddHeroEquipment(&record);
            }
        }
        sCampItemDiscardTask = NULL;
    }
    return 1;
}
#pragma pop

// FUN_0016A6A0
u32 h_campScrCmd_WAIT_ITEM_TRANSFER(void)
{
    if (sCampItemDiscardTask == NULL) {
        return 1;
    }
    if (kwlnTaskGetState(sCampItemDiscardTask) == KWLNTASK_STATE_DESTROY) {
        sCampItemDiscardTask = NULL;
        return 1;
    }
    return 0;
}


/* The display name of an item: ITEMID of the record kind KIND (retail loads the id as a halfword and sign-extends the kind
 * byte at each call, the parameter conversions of this helper). */
static inline const char* campItemName(u16 itemId, s32 kind)
{
    return datGetItemName(itemId, kind);
}

/* measured: opt_loop_invariants off 248 edits, opt_lifetimes off 143, both on 0 (the row positions are hoisted per loop). */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Item discard list panel: the scroll bar, six row frames (owned rows marked) and the visible items with their category icon
 * and name, the selected row in the bright font. */
// Provisional name: page-state wording is the lane's reading of the body and its callers (Draw the list panel of the item discard screen), never executed (the screen is not reached by any route)
// FUN_0016A700
void h_campTradeDrawDiscardList(MaestroBlobNode** resources, CampPair position, f32 depth, CampEquipmentWork* list, s32 fade)
{
    /* Retail passes the unset s5 as the sprite parent, which the draw API ignores. */
    MaestroRenderNode* inheritedParent;
    char text[256];
    u32 shade;
    s32 hidden;
    s32 row;

    shade = 0xff - fade;
    campD8DrawSprite(inheritedParent, resources[1], 0x44, (f32)541 + position.x, 38.0f + position.y, fade, depth);
    campD8DrawSprite(inheritedParent, resources[1], 0x45, (f32)541 + position.x, 235.0f + position.y, fade, depth);
    hidden = list->entryCount - 6;
    campD8DrawSprite(inheritedParent, resources[1], 0x46, (f32)541 + position.x,
                  43.0f + position.y + (f32)(hidden > 0 ? list->firstVisibleEntry * 151 / hidden : 0), fade, depth);
    for (row = 0; row < 6; row++) {
        if (list->selectedEntry == row) {
            if (list->entries[list->firstVisibleEntry + row].ownedFlag != 0) {
                campD8DrawSprite(inheritedParent, resources[1], 0x25, 196.0f + position.x,
                              61.0f + position.y + (f32)(row * 33), fade, depth);
            }
            campD8DrawSprite(inheritedParent, resources[1], 0x40, 246.0f + position.x,
                          43.0f + position.y + (f32)(row * 33), fade, depth);
            campD8DrawSprite(inheritedParent, resources[1], 0x41, (f32)525 + position.x,
                          43.0f + position.y + (f32)(row * 33), fade, depth);
        } else if (list->entries[list->firstVisibleEntry + row].ownedFlag != 0) {
            campD8DrawSprite(inheritedParent, resources[1], 0x25, 196.0f + position.x,
                          61.0f + position.y + (f32)(row * 33), fade, depth);
            campD8DrawSprite(inheritedParent, resources[1], 0x3e, 246.0f + position.x,
                          43.0f + position.y + (f32)(row * 33), fade, depth);
            campD8DrawSprite(inheritedParent, resources[1], 0x3f, (f32)525 + position.x,
                          43.0f + position.y + (f32)(row * 33), fade, depth);
        } else {
            campD8DrawSprite(inheritedParent, resources[1], 0x3c, 246.0f + position.x,
                          43.0f + position.y + (f32)(row * 33), fade, depth);
            campD8DrawSprite(inheritedParent, resources[1], 0x3d, (f32)525 + position.x,
                          43.0f + position.y + (f32)(row * 33), fade, depth);
        }
    }
    for (row = 0; row < 6; row++) {
        s32 item = row + list->firstVisibleEntry;
        s32 frame;

        if (item >= list->entryCount) {
            break;
        }
        if (row == list->selectedEntry) {
            frame = 9;
            switch (list->entries[item].categoryMask) {
            case CAMP_EQUIP_CATEGORY_2H_SWORD:
                frame = 0;
                break;
            case CAMP_EQUIP_CATEGORY_1H_SWORD:
                frame = 2;
                break;
            case CAMP_EQUIP_CATEGORY_BOW:
                frame = 4;
                break;
            case CAMP_EQUIP_CATEGORY_SPEAR:
                frame = 6;
                break;
            case CAMP_EQUIP_CATEGORY_AXE:
                frame = 8;
                break;
            case CAMP_EQUIP_CATEGORY_FIST:
                frame = 10;
                break;
            case CAMP_EQUIP_CATEGORY_GUN:
                frame = 12;
                break;
            case CAMP_EQUIP_CATEGORY_KNIFE:
                frame = 14;
                break;
            case CAMP_EQUIP_CATEGORY_2H_SWORD_ALT:
                frame = 0;
                break;
            case CAMP_EQUIP_CATEGORY_1H_SWORD_ALT:
                frame = 2;
                break;
            case CAMP_EQUIP_CATEGORY_BOW_ALT:
                frame = 4;
                break;
            case CAMP_EQUIP_CATEGORY_SPEAR_ALT:
                frame = 6;
                break;
            case CAMP_EQUIP_CATEGORY_AXE_ALT:
                frame = 8;
                break;
            case CAMP_EQUIP_CATEGORY_FIST_ALT:
                frame = 10;
                break;
            case CAMP_EQUIP_CATEGORY_GUN_ALT:
                frame = 12;
                break;
            case CAMP_EQUIP_CATEGORY_KNIFE_ALT:
                frame = 14;
                break;
            case CAMP_EQUIP_CATEGORY_16:
                frame = 18;
                break;
            case CAMP_EQUIP_CATEGORY_17:
                frame = 20;
                break;
            case CAMP_EQUIP_CATEGORY_18:
                frame = 22;
                break;
            case CAMP_EQUIP_CATEGORY_19:
                frame = 26;
                break;
            case CAMP_EQUIP_CATEGORY_20:
                frame = 26;
                break;
            }
            campD8DrawSprite(inheritedParent, resources[0], frame + 1, 252.0f + position.x,
                          43.0f + position.y + (f32)(row * 33), fade, depth);
            sprintf(text, sCampHpNameFormat,
                    campItemName(list->entries[list->firstVisibleEntry + row].itemId,
                                 list->entries[list->firstVisibleEntry + row].slotType));
            frFontDrawText((s32)(292.0f + (s32)position.x), (s32)(1.0f + (52.0f + (s32)position.y + (f32)(row * 33))),
                         depth, shade | 0xffffff00u, 6, 1, text, FRFONT_ALIGN_MIDDLE, 0);
        } else {
            frame = 9;
            switch (list->entries[item].categoryMask) {
            case CAMP_EQUIP_CATEGORY_2H_SWORD:
                frame = 1;
                break;
            case CAMP_EQUIP_CATEGORY_1H_SWORD:
                frame = 3;
                break;
            case CAMP_EQUIP_CATEGORY_BOW:
                frame = 5;
                break;
            case CAMP_EQUIP_CATEGORY_SPEAR:
                frame = 7;
                break;
            case CAMP_EQUIP_CATEGORY_AXE:
                frame = 9;
                break;
            case CAMP_EQUIP_CATEGORY_FIST:
                frame = 11;
                break;
            case CAMP_EQUIP_CATEGORY_GUN:
                frame = 13;
                break;
            case CAMP_EQUIP_CATEGORY_KNIFE:
                frame = 15;
                break;
            case CAMP_EQUIP_CATEGORY_2H_SWORD_ALT:
                frame = 1;
                break;
            case CAMP_EQUIP_CATEGORY_1H_SWORD_ALT:
                frame = 3;
                break;
            case CAMP_EQUIP_CATEGORY_BOW_ALT:
                frame = 5;
                break;
            case CAMP_EQUIP_CATEGORY_SPEAR_ALT:
                frame = 7;
                break;
            case CAMP_EQUIP_CATEGORY_AXE_ALT:
                frame = 9;
                break;
            case CAMP_EQUIP_CATEGORY_FIST_ALT:
                frame = 11;
                break;
            case CAMP_EQUIP_CATEGORY_GUN_ALT:
                frame = 13;
                break;
            case CAMP_EQUIP_CATEGORY_KNIFE_ALT:
                frame = 15;
                break;
            case CAMP_EQUIP_CATEGORY_16:
                frame = 19;
                break;
            case CAMP_EQUIP_CATEGORY_17:
                frame = 21;
                break;
            case CAMP_EQUIP_CATEGORY_18:
                frame = 23;
                break;
            case CAMP_EQUIP_CATEGORY_19:
                frame = 27;
                break;
            case CAMP_EQUIP_CATEGORY_20:
                frame = 27;
                break;
            }
            campD8DrawSpriteTinted(inheritedParent, resources[0], frame - 1, 252.0f + position.x,
                          43.0f + position.y + (f32)(row * 33), fade, 0x20, 0x43, 0x78, depth);
            sprintf(text, sCampHpNameFormat,
                    campItemName(list->entries[list->firstVisibleEntry + row].itemId,
                                 list->entries[list->firstVisibleEntry + row].slotType));
            frFontDrawText((s32)(292.0f + (s32)position.x), (s32)(52.0f + (s32)position.y + (f32)(row * 33)), depth,
                         shade | 0xffffff00u, 10, 1, text, FRFONT_ALIGN_MIDDLE, 0);
        }
    }
}
#pragma pop

/* opt_propagation off: baseline nd1935/2576B -> off nd1912/2464B; retained. */







/* Item discard detail panel: the frame, the selected item's category icon, its stats by equipment class (weapon: two values,
 * armour and accessory: one; dashes elsewhere) and its description. */
// Provisional name: page-state wording is the lane's reading of the body and its callers (Draw the detail panel of the item discard screen), never executed (the screen is not reached by any route)
// FUN_0016AF90
void h_campTradeDrawDiscardDetail(MaestroBlobNode** resources, CampPair position, f32 depth, CampEquipmentWork* list, s32 fade)
{
    /* Retail passes the unset s6 as the sprite parent, which the draw API ignores. */
    MaestroRenderNode* inheritedParent;
    char text[256];
    u32 shade;
    s32 item;
    s32 frame;

    shade = 0xff - fade;
    campD8DrawSprite(inheritedParent, resources[1], 0x48, 36.0f + position.x, 242.0f + position.y, fade, depth);
    campD8DrawSprite(inheritedParent, resources[1], 0x49, 348.0f + position.x, 242.0f + position.y, fade, depth);
    campD8DrawSprite(inheritedParent, resources[1], 0x4a, 55.0f + position.x, 252.0f + position.y, fade, depth);
    campD8DrawSprite(inheritedParent, resources[1], 0x4b, 55.0f + position.x, 286.0f + position.y, fade, depth);
    campD8DrawSprite(inheritedParent, resources[1], 0x4c, 198.0f + position.x, 286.0f + position.y, fade, depth);
    campD8DrawSprite(inheritedParent, resources[1], 0x4d, 55.0f + position.x, (f32)313 + position.y, fade, depth);
    campD8DrawSprite(inheritedParent, resources[1], 0x4e, 198.0f + position.x, (f32)313 + position.y, fade, depth);
    if (list->entryCount != 0) {
        item = list->firstVisibleEntry + list->selectedEntry;
        switch (list->entries[item].categoryMask) {
        case CAMP_EQUIP_CATEGORY_2H_SWORD:
            frame = 0x51;
            break;
        case CAMP_EQUIP_CATEGORY_1H_SWORD:
            frame = 0x52;
            break;
        case CAMP_EQUIP_CATEGORY_BOW:
            frame = 0x53;
            break;
        case CAMP_EQUIP_CATEGORY_SPEAR:
            frame = 0x54;
            break;
        case CAMP_EQUIP_CATEGORY_AXE:
            frame = 0x55;
            break;
        case CAMP_EQUIP_CATEGORY_FIST:
            frame = 0x56;
            break;
        case CAMP_EQUIP_CATEGORY_GUN:
            frame = 0x5b;
            break;
        case CAMP_EQUIP_CATEGORY_KNIFE:
            frame = 0x57;
            break;
        case CAMP_EQUIP_CATEGORY_2H_SWORD_ALT:
            frame = 0x51;
            break;
        case CAMP_EQUIP_CATEGORY_1H_SWORD_ALT:
            frame = 0x52;
            break;
        case CAMP_EQUIP_CATEGORY_BOW_ALT:
            frame = 0x53;
            break;
        case CAMP_EQUIP_CATEGORY_SPEAR_ALT:
            frame = 0x54;
            break;
        case CAMP_EQUIP_CATEGORY_AXE_ALT:
            frame = 0x55;
            break;
        case CAMP_EQUIP_CATEGORY_FIST_ALT:
            frame = 0x56;
            break;
        case CAMP_EQUIP_CATEGORY_GUN_ALT:
            frame = 0x5b;
            break;
        case CAMP_EQUIP_CATEGORY_KNIFE_ALT:
            frame = 0x57;
            break;
        case CAMP_EQUIP_CATEGORY_16:
            frame = 0x58;
            break;
        case CAMP_EQUIP_CATEGORY_17:
            frame = 0x59;
            break;
        case CAMP_EQUIP_CATEGORY_18:
            frame = 0x5a;
            break;
        case CAMP_EQUIP_CATEGORY_19:
            frame = 0x5a;
            break;
        case CAMP_EQUIP_CATEGORY_20:
            frame = 0x5a;
            break;
        }
        campD8DrawSprite(inheritedParent, resources[1], frame, 127.0f + position.x, 253.0f + position.y, fade, depth);
        switch (list->entries[item].equipmentClass) {
        case 0:
            sprintf(text, "%3d", list->entries[item].valueA);
            fclDrawNumber((s32)(74.0f + (55.0f + position.x)), (s32)(8.0f + (286.0f + position.y)), depth,
                         0xff - fade, 4, text, 0);
            sprintf(text, "%3d", list->entries[item].valueB);
            fclDrawNumber((s32)(74.0f + (198.0f + position.x)), (s32)(8.0f + (286.0f + position.y)), depth,
                         0xff - fade, 4, text, 0);
            campD8DrawSprite(inheritedParent, resources[1], 0x4f, 74.0f + (55.0f + position.x),
                          8.0f + ((f32)313 + position.y), fade, depth);
            campD8DrawSprite(inheritedParent, resources[1], 0x4f, 74.0f + (198.0f + position.x),
                          8.0f + ((f32)313 + position.y), fade, depth);
            break;
        case 1:
            sprintf(text, "%3d", list->entries[item].valueC);
            fclDrawNumber((s32)(74.0f + (55.0f + position.x)), (s32)(8.0f + ((f32)313 + position.y)), depth, shade,
                         4, text, 0);
            campD8DrawSprite(inheritedParent, resources[1], 0x4f, 74.0f + (55.0f + position.x),
                          8.0f + (286.0f + position.y), fade, depth);
            campD8DrawSprite(inheritedParent, resources[1], 0x4f, 74.0f + (198.0f + position.x),
                          8.0f + (286.0f + position.y), fade, depth);
            campD8DrawSprite(inheritedParent, resources[1], 0x4f, 74.0f + (198.0f + position.x),
                          8.0f + ((f32)313 + position.y), fade, depth);
            break;
        case FCL_SHOP_CAT_FOOTWEAR:
            sprintf(text, "%3d", list->entries[item].valueD);
            fclDrawNumber((s32)(74.0f + (198.0f + position.x)), (s32)(8.0f + ((f32)313 + position.y)), depth, shade,
                         4, text, 0);
            campD8DrawSprite(inheritedParent, resources[1], 0x4f, 74.0f + (55.0f + position.x),
                          8.0f + (286.0f + position.y), fade, depth);
            campD8DrawSprite(inheritedParent, resources[1], 0x4f, 74.0f + (198.0f + position.x),
                          8.0f + (286.0f + position.y), fade, depth);
            campD8DrawSprite(inheritedParent, resources[1], 0x4f, 74.0f + (55.0f + position.x),
                          8.0f + ((f32)313 + position.y), fade, depth);
            break;
        default:
            campD8DrawSprite(inheritedParent, resources[1], 0x4f, 74.0f + (55.0f + position.x),
                          8.0f + (286.0f + position.y), fade, depth);
            campD8DrawSprite(inheritedParent, resources[1], 0x4f, 74.0f + (198.0f + position.x),
                          8.0f + (286.0f + position.y), fade, depth);
            campD8DrawSprite(inheritedParent, resources[1], 0x4f, 74.0f + (55.0f + position.x),
                          8.0f + ((f32)313 + position.y), fade, depth);
            campD8DrawSprite(inheritedParent, resources[1], 0x4f, 74.0f + (198.0f + position.x),
                          8.0f + ((f32)313 + position.y), fade, depth);
            break;
        }
        nmHelpMessageDraw((s32)(55.0f + position.x), (s32)(356.0f + position.y), depth, shade | 0xffffff00u, 1, 10, NM_HELP_ITEM_WITH_EFFECT,
                     (u16)list->entries[item].itemId | ((list->entries[item].effect << 16) & 0xffff0000u));
    } else {
        campD8DrawSprite(inheritedParent, resources[1], 0x4f, 74.0f + (55.0f + position.x),
                      8.0f + (286.0f + position.y), fade, depth);
        campD8DrawSprite(inheritedParent, resources[1], 0x4f, 74.0f + (198.0f + position.x),
                      8.0f + (286.0f + position.y), fade, depth);
        campD8DrawSprite(inheritedParent, resources[1], 0x4f, 74.0f + (55.0f + position.x),
                      8.0f + ((f32)313 + position.y), fade, depth);
        campD8DrawSprite(inheritedParent, resources[1], 0x4f, 74.0f + (198.0f + position.x),
                      8.0f + ((f32)313 + position.y), fade, depth);
    }
}

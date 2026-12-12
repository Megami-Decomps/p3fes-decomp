#include "nmMesWindow.h"
#include "temporary.h"
#include "include_asm.h"
#include "comuSasoi.h"
#include "Main/Battle/Data/datCalc.h"
#include "Kosaka/Field/k_event.h"
#include "Main/Battle/Data/datUnit.h"
#include "pcId.h"
#include "GameIds/socialLinkIds.h"
#include "GameIds/itemIds.h"
#include "g_flags.h"
#include "frFontIds.h"
#include "h_sfd_async.h"
#include "hsndIds.h"
#include "Camp/DrawTransition.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "nmCmdListIds.h"
#include "Event/Fcl/fclRound2Ids.h"
/*
 * _h_camp_comu.c: part of the h_camp.c translation unit, included by it (docs/tu_split.md).
 * One compile unit with one pooled-literal set: retail's pool holds one `__FILE__` literal per part,
 * and this part starts at or before the first user of its own. Cut at the function at
 * 0x134a10, the first function of the part; moving the cut moves text between two files.
 */



/* ---- Camp slice continuation ---- */


extern void* h_campPersonaUpdateDispCtlFreeTask(KwlnTask* task);
extern void h_campPersonaDestroyDispCtlFreeTask(KwlnTask* task);

// Three portrait slots per link; retail table at 005dbb00.
static const u16 sCampLinkBustupIds[SOCIAL_LINK_COUNT][3] = {
    { 0,  0,  0},
    {68,  0,  0},
    { 0,  0,  0},
    { 0,  0,  0},
    {64,  0,  0},
    {71, 73,  0},
    { 2,  0,  0},
    { 6,  0,  0},
    { 4,  0,  0},
    { 3,  0,  0},
    {27,  0,  0},
    {65,  0,  0},
    {26,  0,  0},
    {26,  0,  0},
    {26,  0,  0},
    { 0,  0,  0},
    {74,  0,  0},
    {44,  0,  0},
    {44,  0,  0},
    {44,  0,  0},
    { 0,  0,  0},
    {72,  0,  0},
    {12,  0,  0},
    {69,  0,  0},
    {76,  0,  0},
    {81,  0,  0},
    {70,  0,  0},
    {77,  0,  0},
    {84,  0,  0},
    { 0,  0,  0},
};
extern s16 sCampSpecialBustupIds[9];


extern void h_campComuDrawLinkList(f32 depth, CampPair position, const s32* entries,
                         s32 count, s32 offset, s32 selected, s32 mode,
                         s32 frame, s32 extra);
extern void h_campComuDrawLinkDetail(f32 depth, CampPair position, const s32* entries,
                         s32 count, s32 offset, s32 selected, s32 menuFlags,
                         s32 mode, s32 frame, s32 extra0, s32 extra1);

extern void h_campComuDrawDetailEntrance(CampPair position, f32 depth, const s32* entries,
                         s32 count, s32 offset, s32 selected, s32 menuFlags,
                         s32 entranceFrame, s32 extra);
extern void h_campComuDrawDetailSteady(CampPair position, f32 alpha, const s32* entries, s32 count,
                         s32 offset, s32 selected, s32 menuFlags, s32 tickerFade);

extern const char* gCampSmallCardPaths[];
extern const char* gCampBigCardPaths[];

extern void* gCampCardTextures[0x17];
extern void* gCampComuSprites[0x0b];
extern void* sCampCardTextureA;
extern struct RwTexture* sCampCardTextureB;
extern s32 sCampCardGlowFrame;
extern s32 sCampDetailScrollFrame;
#include "Main/g_data.h"

typedef struct CampCommuPortraitWork
{
    s32 state;                           // 0x00
    s32 currentRequest;                  // 0x04
    struct HSfdAsyncEntry* requests[23];  // 0x08
    void* textures[23];                   // 0x64
    HCdvd* archive;                       // 0xc0
    u8 pad_c4[0xc];
    // Retail allocates 0xf8 bytes at 00135858, four short of the 11 pointers used at 00134dfc..00134e30.
    void* sprites[11];                    // 0xd0
} CampCommuPortraitWork;
typedef char CampCommuPortraitWorkSize[(sizeof(CampCommuPortraitWork) == 0xfc) ? 1 : -1];

static inline void h_campQueueResourceTaskForCurrent(struct HSfdAsyncEntry* entry, HCdvd* archive)
{
    CampTextureParserWork* record = RwCalloc(1, sizeof(*record), rwMEMHINTDUR_GLOBAL);
    if (record != NULL) {
        if (kwlnTaskCreate(NULL, "CampPersonaDispCtlFree", KWLN_PRIO_ETC_DRAW,
                           h_campPersonaUpdateDispCtlFreeTask, h_campPersonaDestroyDispCtlFreeTask, record) != NULL) {
            if (archive != NULL) {
                printf("*** REQ KEY RELEASE = %s \n", archive->path);
            }
            record->stream = entry;
            record->cdvd = archive;
        }
    }
}

#pragma opt_loop_invariants on
//
// FUN_00134a10
void* h_campComuUpdateFileSetupTask(KwlnTask* task)
{
    CampCommuPortraitWork* work;
    u32 archiveSize;
    s32 i;
    void* resource;
    u32 resourceSize;
    void* source;

    work = task->workData;
    switch (work->state) {
    case 0:
        work->archive = H_Cdvd_Request("camp/camp_comu.pak", 1);
        work->state = 1;
        break;
    case 1:
        if (H_Cdvd_IsFileLoaded(work->archive)) {
            {
                s32 index;
                for (index = 0; index < 0x0b; index++) {
                    source = H_Cdvd_ArchiveGetFile(work->archive,
                                                    index, &archiveSize);
                    work->sprites[index] = campD8LoadSpritePackFromMemory(source);
                }
            }
            work->state = 2;
        }
        break;
    case CAMP_COMMU_LOAD_WAIT_SPRITE_PACKS:
        {
            u32 ready;
            s32 index;
            ready = 1;
            for (index = 0; index < 0x0b; index++) {
                if (!campD8IsSpritePackLoaded(work->sprites[index])) {
                    ready = 0;
                }
            }
            if (ready != 0) {
                {
                    s32 copyIndex;
                    for (copyIndex = 0; copyIndex < 0x0b; copyIndex++) {
                        gCampComuSprites[copyIndex] =
                            work->sprites[copyIndex];
                    }
                }
                H_Cdvd_Destroy(work->archive);
                work->archive = NULL;
                work->state = 3;
            }
        }
        break;
    case CAMP_COMMU_LOAD_REQUEST_CARD_ARCHIVE:
        work->archive = H_Cdvd_Request("camp/camp_card.pak", 1);
        work->state = 4;
        break;
    case CAMP_COMMU_LOAD_WAIT_CARD_ARCHIVE:
        if (H_Cdvd_IsFileLoaded(work->archive)) {
            {
                s32 index;
                for (index = 0; index < 0x17; index++) {
                    work->requests[index] = hsfdAsyncRequest(
                        HSFD_ASYNC_TEXTURE, gCampSmallCardPaths[index], 0, 0, 0, 0, 0, 0,
                        0, 0, "_h_camp_comu.c", 0xcb);
                }
            }
            work->state = 5;
        }
        break;
    case CAMP_COMMU_LOAD_WAIT_CARD_TEXTURES:
        {
            u32 ready;
            s32 index;
            ready = 1;
            for (index = 0; index < 0x17; index++) {
                if (work->textures[index] == NULL) {
                    resource = hsfdAsyncTakeResult(work->requests[index],
                                            &resourceSize, 0);
                    work->textures[index] = resource;
                    if (resourceSize == 0) {
                        ready = 0;
                        work->textures[index] = NULL;
                        gCampCardTextures[index] = NULL;
                    } else {
                        work->requests[index] = NULL;
                        gCampCardTextures[index] =
                            work->textures[index];
                        printf("#!#!#!#! comu card tex end %d\n", index);
                    }
                }
            }
            if (ready != 0) {
                work->currentRequest = 0x17;
                printf("camp comu free\n");
                H_Cdvd_Destroy(work->archive);
                work->archive = NULL;
                printf("camp comu free end \n");
                work->state = 9;
            }
        }
        break;
    case 6:
    case 7:
    case 8:
    case CAMP_COMMU_LOAD_READY:
        break;
    }
    return KWLNTASK_CONTINUE;
}
#pragma opt_loop_invariants reset

// FUN_00134d80
void h_campComuDestroyFileSetupTask(KwlnTask* task)
{
    CampCommuPortraitWork* work = task->workData;
    s32 i;
    s32 state;

    for (i = 0; i < 23; i++) {
        void** texture = &work->textures[i];
        if (*texture != NULL) {
            RwTextureDestroy(*texture);
            *texture = NULL;
        }
        gCampCardTextures[i] = NULL;
    }
    for (i = 0; i < 11; i++) {
        void** sprite = &work->sprites[i];
        if (*sprite != NULL) {
            campD8FreeSpritePack(*sprite);
        }
        gCampComuSprites[i] = NULL;
    }
    state = work->state;
    if (state == 5) {
        for (i = 0; i < 23; i++) {
            struct HSfdAsyncEntry** entry = &work->requests[i];
            if (*entry != NULL) {
                printf("#!#!#!#! tex is active = [%d]\n", i);
                // Retail retains the archive-transfer branch at 00134e80 even though the bound is 23.
                if (i == 44) {
                    HCdvd* archive = work->archive;
                    h_campQueueResourceTaskForCurrent(*entry, archive);
                    work->archive = NULL;
                } else {
                    h_campQueueResourceTaskForCurrent(*entry, NULL);
                }
            }
        }
        printf(" comu file free \n");
        if (work->archive != NULL) {
            H_Cdvd_Destroy(work->archive);
            work->archive = NULL;
        }
    } else if (state == 9) {
        if (work->archive != NULL) {
            H_Cdvd_Destroy(work->archive);
            work->archive = NULL;
        }
    } else if (state < 6) {
        if (work->archive != NULL) {
            H_Cdvd_Destroy(work->archive);
            work->archive = NULL;
        }
    } else {
        struct HSfdAsyncEntry* entry = work->requests[work->currentRequest];
        if (entry != NULL) {
            h_campQueueResourceTaskForCurrent(entry, work->archive);
            work->archive = NULL;
        } else if (work->archive != NULL) {
            H_Cdvd_Destroy(work->archive);
            work->archive = NULL;
        }
    }
    RwFree(work);
}

/* Release the current bust-up portrait of the S.Link detail card and request the one of the selected link. */
// FUN_00135120
void h_campComuRequestPortraitTexture(KwlnTask* task)
{
    CampCommuRootWork* work = task->workData;
    struct HSfdAsyncEntry* entry;
    s32 selected;
    char path[256];

    sCampCardTextureA = NULL;
    entry = work->streamRequests[0];
    if (entry != NULL) {
        HCdvd* request = work->cardArchives[0];
        CampTextureParserWork* record = RwCalloc(1, sizeof(*record), rwMEMHINTDUR_GLOBAL);
        if (record != NULL) {
            if (kwlnTaskCreate(NULL, "CampPersonaDispCtlFree", KWLN_PRIO_ETC_DRAW,
                               h_campPersonaUpdateDispCtlFreeTask, h_campPersonaDestroyDispCtlFreeTask, record) != NULL) {
                if (request != NULL) {
                    printf("*** REQ KEY RELEASE = %s \n", request->path);
                }
                record->stream = entry;
                record->cdvd = request;
            }
        }
        work->streamRequests[0] = NULL;
        work->cardArchives[0] = NULL;
    } else {
        HCdvd* request = work->cardArchives[0];
        if (request != NULL) {
            H_Cdvd_Destroy(request);
            work->cardArchives[0] = NULL;
        }
        if (work->cardTextures[0] != NULL) {
            RwTextureDestroy(work->cardTextures[0]);
            work->cardTextures[0] = NULL;
        }
    }

    selected = work->linkIds[work->selected + work->firstVisible];
    if (selected != 0 && selected != 0x1d) {
        const u16* portraits = sCampLinkBustupIds[selected];
        if (portraits[work->portrait] != 0) {
            if (datIsSocialLinkBroken(selected) != 0 || datIsSocialLinkReversedOrPending(selected) != 0) {
                const u16* currentPortraits = sCampLinkBustupIds[work->linkIds[work->selected + work->firstVisible]];
                sprintf(path, "camp/commu/tim2_bustup/i_bust%02X_b.tmx", currentPortraits[work->portrait]);
            } else {
                const u16* currentPortraits = sCampLinkBustupIds[work->linkIds[work->selected + work->firstVisible]];
                sprintf(path, "camp/commu/tim2_bustup/i_bust%02X_a.tmx", currentPortraits[work->portrait]);
            }
            work->cardArchives[0] = H_Cdvd_Request(path, 0);
        } else {
            work->cardArchives[0] = NULL;
        }
    } else {
        if (sCampSpecialBustupIds[work->portrait] != 0) {
            if (datIsSocialLinkBroken(selected) != 0 || datIsSocialLinkReversedOrPending(selected) != 0) {
                sprintf(path, "camp/commu/tim2_bustup/i_bust%02X_b.tmx", sCampSpecialBustupIds[work->portrait]);
            } else {
                sprintf(path, "camp/commu/tim2_bustup/i_bust%02X_a.tmx", sCampSpecialBustupIds[work->portrait]);
            }
            work->cardArchives[0] = H_Cdvd_Request(path, 0);
        } else {
            work->cardArchives[0] = NULL;
        }
    }
}

/* Request the arcana card texture of the selected S.Link (by datGetSocialLinkArcana) and release the previous request
 * when the selection changed. */
// FUN_00135460
void h_campComuRequestArcanaCardTexture(KwlnTask* task)
{
    CampCommuRootWork* work;
    void* resource;
    HCdvd* oldRequest;
    s8 cardType;
    s16 selected;

    work = task->workData;
    sCampCardTextureB = NULL;
    resource = work->streamRequests[1];
    if (resource != NULL) {
        oldRequest = work->cardArchives[1];
        h_campQueueResourceTaskForCurrent(resource, oldRequest);
        work->streamRequests[1] = NULL;
        work->cardArchives[1] = NULL;
    } else {
        oldRequest = work->cardArchives[1];
        if (oldRequest != NULL) {
            H_Cdvd_Destroy(oldRequest);
            work->cardArchives[1] = NULL;
        }
        resource = work->cardTextures[1];
        if (resource != NULL) {
            RwTextureDestroy(resource);
            work->cardTextures[1] = NULL;
        }
    }
    selected = (s16)work->linkIds[work->selected + work->firstVisible];
    cardType = (s8)datGetSocialLinkArcana(selected);
    work->cardArchives[1] = H_Cdvd_Request(gCampBigCardPaths[(s32)cardType], 0);
}

void* h_campComuUpdateDrawTask(KwlnTask* task);
/* A direction is held or repeating on the digital pad or on the stick-mapped set. */
#define CAMP_PAD_REPEAT(buttons)     ((gPads[HPAD_PORT_1].btn.justPressedRepeat & (buttons)) != 0 || (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & (buttons)) != 0)

/* Creates the portrait loader child (expanded in h_campComuUpdateDrawTask at 00135854; the early returns are retail's two
 * `move v0,zero` arms). The record is four bytes short of CampCommuPortraitWork, as allocated by retail. */
static inline KwlnTask* campCommuCreateFileSetupTask(KwlnTask* parent)
{
    CampCommuPortraitWork* record;
    KwlnTask* task;

    record = RwCalloc(1, 0xf8, rwMEMHINTDUR_GLOBAL);
    if (record == NULL) {
        return NULL;
    }
    task = kwlnTaskCreateWithAutoPriority(parent, KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11, "H_CampComuFileSetup", h_campComuUpdateFileSetupTask, h_campComuDestroyFileSetupTask, record);
    if (task == NULL) {
        return NULL;
    }
    return task;
}

/* Update callback of the social-link screen ("H_CampComuDraw"): waits for the help messages, builds the list of ranked
 * links (sorted by arcana), runs the carousel (states 4-7) and the detail card with its portrait and card streams
 * (states 8-11). */
/* measured: h_campComuUpdateDrawTask draft nd 2893 -> 113 with opt_loop_invariants on (table bases hoisted) and opt_lifetimes on (the
 * counters shared by the cases take a register per case). The current link id is written out at each use in case 11:
 * retail forms its own temporaries from that (index-first row sum at 00136114, cursor loads 0x8 then 0x4). */
// FUN_001355c0 NONMATCHING
#ifdef NON_MATCHING
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
void* h_campComuUpdateDrawTask(KwlnTask* task)
{
    // Residual: nd 113, 1020 of 1020 instructions, 8 edits in the L1 handler of case 11. Retail's `== 1` test is the one read of `selected` not served by the global CSE temp @47 (loaded at 001360c0 for `current`): a fresh lw $a0,4($s1) at 001361e0, reused by the final decrement at 00136270 through backend local load forwarding, while the `== 0` test at 00136224 still tests @47 ($v0). Disassembly of mwccps2.exe IRO_CommonSubs (0x5a5060), IRO_BuildExpr (0x58bc70), IRO_CanDoCSE (0x4d06a0), IRO_ExprsEqual (0x567770) and IRO_TypesEqual (0x56f5f0) confirms that with no intervening store/call in this tree CFG, an EINDIRECT at +4 leaves @47 only via: (1) volatile (banned), (2) Q_CONST in node->qual (breaks CSE via const pointer/cast/inline but also blocks backend local load forwarding at selected--, leaving an extra lw), (3) IRO_TypesEqual mismatch (*(u32*)&work->selected == 1, 0 edits, banned pun), or (4) an ETYPCON wrapper on the base pointer (((CampCommuRootWork*)work)->selected, ((s32*)work)[1], void* copy/inline, (&work->state)[1], all 0 edits and banned). All plain spellings (field, snapshot local, *&, [0], +0, nested/sub-struct, array cursor, local s32*/Cursor* pointer, typed/pointer inline getters, unsigned/signed/range/switch comparisons) and pragma_sweep --levels --extra stay >= 8 edits (matching-levers E.3a). Compiler-proven floor.
    /* The ready flag of hsfdAsyncTakeResult; the L1 handler also stores 1 to it (sw v1,0x17C(sp) at 001361f0), a write nothing reads. */
    u32 flag;
    CampPair origin;
    char path[256];
    CampCommuRootWork* work = task->workData;
    s32 i;
    s32 count;
    s32 j;
    s32 current;
    s32 link;
    s8 cardType;

    origin.y = 0.0f;
    origin.x = 0.0f;
    switch (work->state) {
    case 0:
        if (H_Cdvd_IsFileLoaded(work->cdvd)) {
            nmMesWindowInstallHandle(NM_HANDLE_COMU_HELP, work->cdvd->fileMemory);
            count = 0;
            for (i = 0; i < 9; i++) {
                if (i == 5) {
                    if (datGetFlag(0x1a) != 0) {
                        sCampSpecialBustupIds[count] = 7;
                        count++;
                    }
                } else if (i != 7) {
                    if (datGetFlag(i + 0x150) != 0) {
                        switch (i) {
                        case 0:
                            sCampSpecialBustupIds[count] = 2;
                            break;
                        case 1:
                            sCampSpecialBustupIds[count] = 3;
                            break;
                        case 2:
                            sCampSpecialBustupIds[count] = 4;
                            break;
                        case 3:
                            sCampSpecialBustupIds[count] = 5;
                            break;
                        case 4:
                            sCampSpecialBustupIds[count] = 6;
                            break;
                        case 6:
                            sCampSpecialBustupIds[count] = 8;
                            break;
                        case 8:
                            sCampSpecialBustupIds[count] = 10;
                            break;
                        }
                        count++;
                    }
                }
            }
            if (datGetFlag(FLG_MENU_MEMBER_SHINJIRO_OR_METIS) != 0) {
                sCampSpecialBustupIds[count] = 9;
                count++;
            }
            if (count != 9) {
                sCampSpecialBustupIds[count] = 0;
            }
            work->state = 2;
        }
        break;
    case CAMP_COMMU_REQUEST_LIST:
        if (!h_campRequestRootMenuTransition(sCampMenuTask, CAMP_PAGE_SOCIAL_LIST)) {
            return NULL;
        }
        if (work->portraitTask == NULL) {
            work->portraitTask = campCommuCreateFileSetupTask(task);
            count = 0;
            for (i = 0; i < SOCIAL_LINK_COUNT; i++) {
                work->linkIds[i] = -1;
                if (datSocialLinkLevelIsNotZero(i)) {
                    work->linkIds[count] = i;
                    count++;
                }
            }
            work->linkCount = count;
            for (i = 0; i < work->linkCount; i++) {
                for (j = i + 1; j < work->linkCount; j++) {
                    s32 later = work->linkIds[j];
                    s32 earlier = work->linkIds[i];

                    if (gDatSocialLinkArcana[earlier] > gDatSocialLinkArcana[later]) {
                        work->linkIds[i] = later;
                        work->linkIds[j] = earlier;
                    }
                }
            }
        }
        work->state = 3;
        break;
    case CAMP_COMMU_WAIT_LIST:
        if (((CampMenuWork*)sCampMenuTask->workData)->transitionComplete != 0) {
            work->state = 4;
        }
        break;
    case CAMP_COMMU_LIST_ENTRANCE: {
        CampPair listOrigin;

        if (((CampCommuPortraitWork*)work->portraitTask->workData)->state < CAMP_COMMU_LOAD_REQUEST_CARD_ARCHIVE) {
            return NULL;
        }
        listOrigin.y = 0.0f;
        listOrigin.x = 0.0f;
        work->frame++;
        if (work->frame > 30) {
            work->state = 5;
        }
        h_campComuDrawLinkList(100.0f, listOrigin, work->linkIds, work->linkCount, work->firstVisible, work->selected, 0, work->frame,
                     0);
        break;
    }
    case CAMP_COMMU_LIST_INPUT: {
        CampPair listOrigin;

        if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) != 0) {
            sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
            return KWLNTASK_STOP;
        }
        if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_CROSS) != 0) {
            if (work->linkIds[work->firstVisible + work->selected] != -1) {
                sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
                sCampDetailScrollFrame = -200;
                sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
                work->state = 6;
            }
        } else {
            h_campUpdatePagedCursor(work->linkCount, 5, &work->firstVisible, &work->selected);
        }
        listOrigin.y = 0.0f;
        listOrigin.x = 0.0f;
        h_campComuDrawLinkList(100.0f, listOrigin, work->linkIds, work->linkCount, work->firstVisible, work->selected, 1, 0, 0);
        break;
    }
    case CAMP_COMMU_CLEAR_CARD_TEXTURES:
        if (gCampCardTextures[22] != NULL) {
            if (work->cardTextures[0] != NULL) {
                RwTextureDestroy(work->cardTextures[0]);
                work->cardTextures[0] = NULL;
                sCampCardTextureA = NULL;
            }
            if (work->cardTextures[1] != NULL) {
                RwTextureDestroy(work->cardTextures[1]);
                work->cardTextures[1] = NULL;
                sCampCardTextureB = NULL;
            }
            work->state = 7;
        }
        origin.y = 0.0f;
        origin.x = 0.0f;
        h_campComuDrawLinkList(100.0f, origin, work->linkIds, work->linkCount, work->firstVisible, work->selected, 2, 0, 0);
        break;
    case CAMP_COMMU_RESET_PORTRAIT:
        work->portrait = 0;
        origin.y = 0.0f;
        origin.x = 0.0f;
        h_campComuDrawLinkList(100.0f, origin, work->linkIds, work->linkCount, work->firstVisible, work->selected, 2, 0, 0);
        work->state = 8;
        break;
    case CAMP_COMMU_REQUEST_DETAIL:
        origin.y = 0.0f;
        origin.x = 0.0f;
        h_campComuDrawLinkList(100.0f, origin, work->linkIds, work->linkCount, work->firstVisible, work->selected, 2, 0, 0);
        if (!h_campRequestRootMenuTransition(sCampMenuTask, CAMP_PAGE_SOCIAL_DETAIL)) {
            return NULL;
        }
        h_campComuRequestArcanaCardTexture(task);
        h_campComuRequestPortraitTexture(task);
        work->frame = 0;
        work->state = 9;
        break;
    case CAMP_COMMU_WAIT_DETAIL:
        if (((CampCommuPortraitWork*)work->portraitTask->workData)->state < CAMP_COMMU_LOAD_READY) {
            return NULL;
        }
        if (((CampMenuWork*)sCampMenuTask->workData)->transitionComplete != 0) {
            work->state = 11;
        }
        h_campComuDrawLinkList(100.0f, origin, work->linkIds, work->linkCount, work->firstVisible, work->selected, 2, 0, 0);
        break;
    case CAMP_COMMU_DETAIL:
        if (work->frame < 20) {
            work->frame++;
        }
        if (work->cardArchives[1] != NULL) {
            if (work->streamRequests[1] == NULL) {
                if (H_Cdvd_IsFileLoaded(work->cardArchives[1])) {
                    cardType = datGetSocialLinkArcana(work->linkIds[work->selected + work->firstVisible]);
                    work->streamRequests[1] =
                        hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, gCampBigCardPaths[cardType], 0, 0, 0, 0, 0, 0, 0, 0, "_h_camp_comu.c", 0x2ea);
                }
            } else {
                work->cardTextures[1] = hsfdAsyncTakeResult(work->streamRequests[1], &flag, 0);
                if (flag != 0) {
                    work->portraitFrames[1] = 0;
                    work->streamRequests[1] = NULL;
                    sCampCardTextureB = work->cardTextures[1];
                    H_Cdvd_Destroy(work->cardArchives[1]);
                    work->cardArchives[1] = NULL;
                } else {
                    sCampCardTextureB = NULL;
                }
            }
        }
        if (work->cardArchives[0] != NULL) {
            if (work->streamRequests[0] == NULL) {
                if (H_Cdvd_IsFileLoaded(work->cardArchives[0])) {
                    link = work->linkIds[work->selected + work->firstVisible];
                    if (work->linkIds[work->selected + work->firstVisible] != 0 && work->linkIds[work->selected + work->firstVisible] != 0x1d) {
                        if (datIsSocialLinkBroken(link) != 0 || datIsSocialLinkReversedOrPending(link) != 0) {
                            sprintf(path, "camp/commu/tim2_bustup/i_bust%02X_b.tmx",
                                    sCampLinkBustupIds[work->linkIds[work->selected + work->firstVisible]][work->portrait]);
                        } else {
                            sprintf(path, "camp/commu/tim2_bustup/i_bust%02X_a.tmx",
                                    sCampLinkBustupIds[work->linkIds[work->selected + work->firstVisible]][work->portrait]);
                        }
                    } else {
                        if (datIsSocialLinkBroken(link) != 0 || datIsSocialLinkReversedOrPending(link) != 0) {
                            sprintf(path, "camp/commu/tim2_bustup/i_bust%02X_b.tmx", sCampSpecialBustupIds[work->portrait]);
                        } else {
                            sprintf(path, "camp/commu/tim2_bustup/i_bust%02X_a.tmx", sCampSpecialBustupIds[work->portrait]);
                        }
                    }
                    work->streamRequests[0] = hsfdAsyncRequest(HSFD_ASYNC_TEXTURE, path, 0, 0, 0, 0, 0, 0, 0, 0, "_h_camp_comu.c", 0x313);
                }
            } else {
                work->cardTextures[0] = hsfdAsyncTakeResult(work->streamRequests[0], &flag, 0);
                if (flag != 0) {
                    work->portraitFrames[0] = 0;
                    work->streamRequests[0] = NULL;
                    sCampCardTextureA = work->cardTextures[0];
                    H_Cdvd_Destroy(work->cardArchives[0]);
                    work->cardArchives[0] = NULL;
                } else {
                    sCampCardTextureA = NULL;
                }
            }
        }
        current = work->selected + work->firstVisible;
        if (work->linkIds[work->selected + work->firstVisible] != 0 && work->linkIds[work->selected + work->firstVisible] != 0x1d) {
            count = 0;
            for (i = 0; i < 3; i++) {
                if (sCampLinkBustupIds[work->linkIds[work->selected + work->firstVisible]][i] == 0) {
                    break;
                }
                count++;
            }
        } else {
            count = 0;
            if (work->linkIds[work->selected + work->firstVisible] == 0) {
                for (i = 0; i < 9; i++) {
                    if (sCampSpecialBustupIds[i] == 0) {
                        break;
                    }
                    count++;
                }
            } else {
                for (i = 0; i < 8; i++) {
                    if (sCampSpecialBustupIds[i] == 0) {
                        break;
                    }
                    count++;
                }
            }
        }
        if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_L1) != 0) {
            if (work->selected == 1) {
                flag = 1;
                if (work->firstVisible != 0) {
                    work->firstVisible--;
                } else {
                    work->selected--;
                }
            } else if (work->selected == 0) {
                if (work->linkCount < 5) {
                    work->firstVisible = 0;
                    work->selected = work->linkCount - 1;
                } else {
                    work->selected = 4;
                    work->firstVisible = work->linkCount - 5;
                }
            } else {
                work->selected--;
            }
            if (current != work->selected + work->firstVisible) {
                sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                work->portrait = 0;
                h_campComuRequestArcanaCardTexture(task);
                h_campComuRequestPortraitTexture(task);
                work->frame = 0;
            }
        } else if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_R1) != 0) {
            if (work->linkCount < 6) {
                work->selected++;
                if (work->selected == work->linkCount) {
                    work->firstVisible = 0;
                    work->selected = 0;
                    if (work->linkCount != 1) {
                        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                    }
                }
            } else {
                sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                if (work->selected == 3) {
                    if (work->linkCount > work->firstVisible + 5) {
                        work->firstVisible++;
                    } else {
                        work->selected++;
                    }
                } else if (work->selected == 4) {
                    work->firstVisible = 0;
                    work->selected = 0;
                } else {
                    work->selected++;
                }
            }
            if (current != work->selected + work->firstVisible) {
                sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                work->portrait = 0;
                h_campComuRequestArcanaCardTexture(task);
                h_campComuRequestPortraitTexture(task);
                work->frame = 0;
            }
        } else if (CAMP_PAD_REPEAT(HPAD_BTN_UP) != 0) {
            if (work->portrait != 0) {
                sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                work->portrait--;
                h_campComuRequestPortraitTexture(task);
            }
        } else if (CAMP_PAD_REPEAT(HPAD_BTN_DOWN) != 0) {
            if (work->portrait < count - 1) {
                sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                work->portrait++;
                h_campComuRequestPortraitTexture(task);
            }
        } else if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) != 0) {
            sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
            work->state = 2;
        }
        origin.y = 0.0f;
        origin.x = 0.0f;
        h_campComuDrawLinkDetail(100.0f, origin, work->linkIds, work->linkCount, work->firstVisible, work->selected, work->portrait, 0,
                     work->frame, work->portraitFrames[0], 0);
        if (work->frame >= 10) {
            if (work->portraitFrames[0] < 10) {
                work->portraitFrames[0]++;
            }
        }
        break;
    }
    return NULL;
}
#pragma pop
#else
INCLUDE_ASM("Camp/_h_camp_comu", h_campComuUpdateDrawTask);
#endif


/* ---- Camp slice continuation ---- */

#include "Utils.h"

/* Camp social-card carousel helpers.  The retail code uses packed f32 pairs
 * and a shared sprite queue; these layouts expose only the fields touched by
 * this module while keeping the asynchronous resource ownership explicit. */
typedef struct CampCardWork
{
    u8 opaque[0x150];
    void* iconResource;
    void* cardResources[2];
    void* archive;
    u8 pad_160[0x1a0 - 0x15c];
} CampCardWork;

extern s32 gCampBackdropScrollY __attribute__((section(".sdata")));
extern s32 gCampItemBannerScrollX;
extern const char* gCampLinkTitles[][10];

extern void sdkSndStartStream();
extern void h_campComuDestroyFileSetupTask(KwlnTask* task);
extern void h_campPersonaDestroyDispCtlFreeTask(KwlnTask* task);

extern void h_campComuDrawLinkRow(CampPair position, f32 depth, s32 id, s32 selected, s32 fade);
extern void h_campComuDrawLinkRowPortrait(CampPair position, f32 depth, s32 socialLink, s32 selected, s32 frame, s32 fade);
extern void h_campComuDrawScrollingBackdrop(CampPair position, f32 depth, u8 drawAlpha);
extern void h_campComuDrawLinkListEntrance(CampPair position, f32 depth, const s32* entries, s32 count, s32 offset, s32 selected, s32 animationFrame);
extern void h_campComuDrawLinkListSteady(CampPair position, f32 depth, const s32* entries, s32 count, s32 offset, s32 selected, s32 alpha);
extern void h_campComuDrawLinkListWithAlpha(CampPair position, f32 depth, const s32* entries, s32 count, s32 offset, s32 selected, s32 alpha);


/* measured: h_campComuDestroyDrawTask nd 130 -> 0; keep the indexed work base through cleanup. */
#pragma push
#pragma opt_loop_invariants on
/* Destroy callback of the S.Link page draw task: releases its cdvd requests and message window, hands the persona
 * display control to the "CampPersonaDispCtlFree" task and prints "*** REQ KEY RELEASE". */
// FUN_001365B0
void h_campComuDestroyDrawTask(KwlnTask* task)
{
    s32 i;
    CampCommuRootWork* work = task->workData;

    sCampCardTextureA = NULL;
    sCampCardTextureB = NULL;
    for (i = 0; i < 2; i++) {
        struct HSfdAsyncEntry* entry = work->streamRequests[i];
        if (entry != NULL) {
            HCdvd* request = work->cardArchives[i];
            CampTextureParserWork* record = RwCalloc(1, sizeof(*record), rwMEMHINTDUR_GLOBAL);
            if (record != NULL) {
                if (kwlnTaskCreate(NULL, "CampPersonaDispCtlFree", KWLN_PRIO_ETC_DRAW,
                                   h_campPersonaUpdateDispCtlFreeTask, h_campPersonaDestroyDispCtlFreeTask, record) != NULL) {
                    if (request != NULL) {
                        printf("*** REQ KEY RELEASE = %s \n", request->path);
                    }
                    record->stream = entry;
                    record->cdvd = request;
                }
            }
            work->streamRequests[i] = NULL;
            work->cardArchives[i] = NULL;
        } else {
            HCdvd* request = work->cardArchives[i];
            if (request != NULL) {
                H_Cdvd_Destroy(request);
                work->cardArchives[i] = NULL;
            }
            if (work->cardTextures[i] != NULL) {
                RwTextureDestroy(work->cardTextures[i]);
                work->cardTextures[i] = NULL;
            }
        }
    }
    if (work->cdvd != NULL) {
        H_Cdvd_Destroy(work->cdvd);
        work->cdvd = NULL;
    }
    nmMesWindowReleaseHandle(NM_HANDLE_COMU_HELP);
    RwFree(work);
}
#pragma pop
// FUN_00136750
KwlnTask* h_campComuCreateDrawTask(KwlnTask* parent, u32 priority, CampVec2 unusedOrigin)
{
    KwlnTask* task;
    CampCommuRootWork* work;

    work = RwCalloc(1, sizeof(*work), rwMEMHINTDUR_GLOBAL);
    if (work == NULL) {
        return NULL;
    }
    task = kwlnTaskCreate(parent, "H_CampComuDraw", priority,
                          h_campComuUpdateDrawTask, h_campComuDestroyDrawTask, work);
    if (task == NULL) {
        return NULL;
    }
    work->cdvd = H_Cdvd_Request("camp/comu/datComuHelp.bmd", 0);
    return task;
}

/* Draw the S.Link carousel list in the state given by mode (entrance / steady / fading). */
// FUN_00136820
void h_campComuDrawLinkList(f32 depth, CampPair position, const s32* entries, s32 count,
                  s32 offset, s32 selected, s32 mode, s32 frame, s32 extra)
{
    switch (mode) {
    case 0:
        h_campComuDrawLinkListEntrance(position, depth, entries, count, offset, selected, frame);
        break;
    case 1:
        h_campComuDrawLinkListSteady(position, depth, entries, count, offset, selected, extra);
        break;
    case 2:
        h_campComuDrawLinkListWithAlpha(position, depth, entries, count, offset, selected, extra);
        break;
    }
}


/* W373 pragma sweep: default nd22/object364/368; lifetimes on nd14/object364/368. Retained lifetimes on. */
#pragma opt_lifetimes on

/* Draw the vertically scrolling backdrop strip of the S.Link page. */
// FUN_001368A0
void h_campComuDrawScrollingBackdrop(CampPair position, f32 depth, u8 drawAlpha)
{
    MaestroRenderNode* sprite;
    f32 x;
    f32 y;
    f32 startY;

    startY = position.y;
    sprite = campD8MakeSprite(NULL, gCampComuSprites[0], 1);
    sprite->depth = depth;
    x = (position.x + 318.0f) - 100.0f;
    sprite->x = x;
    y = 20.0f + startY;
    sprite->y = y + (f32)gCampBackdropScrollY;
    sprite->alphaCutoff = drawAlpha;
    campD8SetSprite(sprite, 1);
    campD8SubmitSprite(sprite);

    sprite = campD8MakeSprite(NULL, gCampComuSprites[0], 1);
    sprite->depth = depth;
    sprite->x = x;
    y = 100.0f + (y + ((f32)0x3ee + (f32)gCampBackdropScrollY));
    sprite->y = y;
    sprite->alphaCutoff = drawAlpha;
    campD8SetSprite(sprite, 1);
    campD8SubmitSprite(sprite);

    gCampBackdropScrollY--;
    if (gCampBackdropScrollY < -0x452) {
        gCampBackdropScrollY += 0x452;
    }
}
#pragma opt_lifetimes reset

/* One carousel row: rank badge or MAX mark, the arcana name plate, the link name, then the state icon (reversed, broken)
 * or the rank pips. `selected` picks the highlighted artwork and font. */
/* measured: h_campComuDrawLinkRow nd 201 -> 0 with opt_loop_invariants on (the pip row sums are hoisted in front of the loop).
 * position.x / position.y are written at each use: retail forms its own temporaries and re-reads y from the home
 * slot where it does (00136a88, 00136b38, 00136b7c, 00136d08, 00136db8, 001371f4). */
// FUN_00136A10
#pragma push
#pragma opt_loop_invariants on
void h_campComuDrawLinkRow(CampPair position, f32 depth, s32 id, s32 selected, s32 fade)
{
    char text[0x100];
    u32 inverseFade;
    /* Never assigned: campD8DrawSprite ignores its first argument; retail forwards inherited s5 (00136ab0). */
    MaestroRenderNode* sprite;
    s32 tile;
    s32 pip;
    s32 i;

    inverseFade = 255 - fade;
    if (selected != 0) {
        if (datGetSocialLinkLevel(id) != SOCIAL_LINK_MAX_LEVEL) {
            campD8DrawSprite(sprite, gCampComuSprites[1], 0x2c, 84.0f + position.x, 34.0f + position.y, fade, depth);
            campD8DrawSprite(sprite, H_Maestro_GetCampFontSpritePack(1), datGetSocialLinkLevel(id) + 11, 146.0f + position.x,
                          35.0f + position.y, fade, depth);
        } else {
            campD8DrawSprite(sprite, gCampComuSprites[1], 0x2e, 87.0f + position.x, 29.0f + position.y, fade, depth);
        }
        campD8DrawSprite(sprite, gCampComuSprites[1], 0x2f, 83.0f + position.x, 47.0f + position.y, fade, depth);
        campD8DrawSprite(sprite, gCampComuSprites[1], (gDatSocialLinkArcana[id] - 1) * 2 + 1, 84.0f + position.x,
                      (47.0f + position.y) - 1.0f, fade, depth);
        sprintf(text, "%s", gCampLinkTitles[id][datGetSocialLinkLevel(id)]);
        frFontDrawTextSpaced((s32)position.x + 173, 2.0f + (f32)((s32)position.y + 53), 100.0f, inverseFade | 0xffffff00U, 6, 1,
                     (u8*)text, FRFONT_ALIGN_MIDDLE, -1);
    } else {
        if (datGetSocialLinkLevel(id) != SOCIAL_LINK_MAX_LEVEL) {
            campD8DrawSprite(sprite, gCampComuSprites[1], 0x2d, 84.0f + position.x, 34.0f + position.y, fade, depth);
            campD8DrawSprite(sprite, H_Maestro_GetCampFontSpritePack(2), datGetSocialLinkLevel(id) + 11, 146.0f + position.x,
                          35.0f + position.y, fade, depth);
        } else {
            campD8DrawSprite(sprite, gCampComuSprites[1], 0x2e, 87.0f + position.x, 29.0f + position.y, fade, depth);
        }
        if (datGetSocialLinkLevel(id) != SOCIAL_LINK_MAX_LEVEL) {
            campD8DrawSpriteTinted(sprite, gCampComuSprites[1], 0x30, 83.0f + position.x, 47.0f + position.y, fade, 0x4f, 0xa4, 0xff,
                          depth);
        } else {
            campD8DrawSprite(sprite, gCampComuSprites[1], 0x2f, 83.0f + position.x, 47.0f + position.y, fade, depth);
        }
        if (datGetSocialLinkLevel(id) != SOCIAL_LINK_MAX_LEVEL) {
            campD8DrawSprite(sprite, gCampComuSprites[1], (gDatSocialLinkArcana[id] - 1) * 2, 84.0f + position.x,
                          (47.0f + position.y) - 1.0f, fade, depth);
        } else {
            campD8DrawSprite(sprite, gCampComuSprites[1], (gDatSocialLinkArcana[id] - 1) * 2 + 1, 84.0f + position.x,
                          (47.0f + position.y) - 1.0f, fade, depth);
        }
        sprintf(text, "%s", gCampLinkTitles[id][datGetSocialLinkLevel(id)]);
        frFontDrawTextSpaced((s32)position.x + 173, 2.0f + (f32)((s32)position.y + 53), 100.0f, inverseFade | 0xffffff00U, 10, 1,
                     (u8*)text, FRFONT_ALIGN_MIDDLE, -1);
    }
    if (datIsSocialLinkBroken(id) != 0) {
        if (selected != 0) {
            campD8DrawSprite(sprite, gCampComuSprites[2], 0x10, 165.0f + position.x, 34.0f + position.y, fade, depth);
        } else {
            campD8DrawSprite(sprite, gCampComuSprites[2], 6, 165.0f + position.x, 34.0f + position.y, fade, depth);
        }
    } else if (datIsSocialLinkReversedOrPending(id) != 0) {
        if (selected != 0) {
            campD8DrawSprite(sprite, gCampComuSprites[2], 0xf, 165.0f + position.x, 34.0f + position.y, fade, depth);
        } else {
            campD8DrawSprite(sprite, gCampComuSprites[2], 5, 165.0f + position.x, 34.0f + position.y, fade, depth);
        }
    } else {
        if (selected != 0) {
            tile = 0x12;
            pip = 0x14;
        } else {
            tile = 0x11;
            pip = 0x13;
            if (datGetSocialLinkLevel(id) == SOCIAL_LINK_MAX_LEVEL) {
                pip = 0x14;
            }
        }
        campD8DrawSprite(sprite, gCampComuSprites[2], tile, 165.0f + position.x, 34.0f + position.y, fade, depth);
        for (i = 0; i < datGetSocialLinkLevel(id); i++) {
            campD8DrawSprite(sprite, gCampComuSprites[2], pip, 174.0f + position.x + (f32)(i * 17), 37.0f + position.y, fade,
                          depth);
        }
    }
}
#pragma pop


// FUN_00137300
void h_campComuDrawLinkRowPortrait(CampPair position, f32 depth, s32 socialLink, s32 selected, s32 frame, s32 fade)
{
    void** portrait;
    s32 opacity;
    MaestroRenderNode* inheritedParent;

    // Retail checks this flag before looking up the arcana portrait, even when the portrait is missing.
    datIsSocialLinkBroken(socialLink);
    portrait = &gCampCardTextures[gDatSocialLinkArcana[socialLink] - 1];
    if (*portrait != NULL) {
        s32 portraitSize = 64;
        opacity = 255 - fade;
        if (datIsSocialLinkReversedOrPending(socialLink) != 0) {
            f32 textureScale = 1.0f;
            H_Maestro_DrawTexturedRectOriented(2, depth, opacity | 0xffffff00U, 24.0f + position.x,
                           23.0f + position.y, textureScale, textureScale, portraitSize, portraitSize, *portrait);
        } else {
            H_Maestro_DrawTexturedRect(depth, opacity | 0xffffff00U, 24.0f + position.x,
                          23.0f + position.y, portraitSize, portraitSize, *portrait);
        }
        // Retail uses inherited s2 at 00137464, 001374c0 and 0013752c. The sprite API ignores it.
        if (datIsSocialLinkBroken(socialLink) != 0) {
            campD8DrawSprite(inheritedParent, gCampComuSprites[5], 0, 10.0f + position.x,
                         5.0f + position.y, (u8)fade, depth);
        } else if (datIsSocialLinkReversedOrPending(socialLink) != 0) {
            campD8DrawSprite(inheritedParent, gCampComuSprites[4], 0, 17.0f + position.x,
                         10.0f + position.y, (u8)fade, depth);
        } else if (datGetSocialLinkLevel((s16)socialLink) == SOCIAL_LINK_MAX_LEVEL) {
            campD8DrawSprite(inheritedParent, gCampComuSprites[3], 0, 17.0f + position.x,
                         10.0f + position.y, (u8)fade, depth);
        }
    }
}

/* Social-link carousel. Mode 0 (h_campComuDrawLinkListEntrance) is the entrance animation, modes 1 and 2 (h_campComuDrawLinkListSteady, h_campComuDrawLinkListWithAlpha) the
 * steady list; the dispatcher is h_campComuDrawLinkList. All three draw the five card backs, the centred visible cards through
 * h_campComuDrawLinkRow/h_campComuDrawLinkRowPortrait with the selected one highlighted, the scroll bar and the banner; modes 1 and 2 add the footer
 * icons. The fixed groups are static inline helpers that take their position pair by value (retail keeps one stack copy
 * per expansion). */
/* The header sprite's first argument is never assigned and never crosses a call: retail leaves a0 as it arrived. */
static inline void campListHeader(CampPair position, f32 depth)
{
    MaestroRenderNode* sprite;

    campD8DrawSprite(sprite, gCampComuSprites[2], 0, 55.0f + position.x, 36.0f + position.y, 0, depth);
}

/* One card back. A zero scale draws the plain sprite through the same local, unassigned on that path: retail forwards
 * s3, the register of the created sprite, at 001377a8 (mode 0). */
static inline void campListCardBack(CampPair position, f32 depth, s32 yScale, s32 alpha)
{
    MaestroRenderNode* sprite;

    if (yScale != 0) {
        sprite = campD8MakeSprite(NULL, gCampComuSprites[2], 0xd);
        sprite->depth = depth;
        sprite->x = position.x;
        sprite->y = (73.0f + position.y) - 49.0f;
        sprite->yScale = yScale;
        sprite->alphaCutoff = alpha;
        campD8SetSprite(sprite, 1);
        campD8SubmitSprite(sprite);
    } else {
        campD8DrawSprite(sprite, gCampComuSprites[2], 0xd, position.x, (73.0f + position.y) - 49.0f, alpha, depth);
    }
}

static inline void campListHighlight(MaestroRenderNode* sprite, CampPair position, f32 depth, s32 alpha)
{
    campD8DrawSprite(sprite, gCampComuSprites[2], 0xe, position.x, (73.0f + position.y) - 49.0f, alpha, depth);
}

/* The stretched strip that slides in during the entrance (mode 0 only; retail copies the pair to 0x100 for it). */
static inline void campListStripIntro(CampPair position, f32 depth, s32 alpha)
{
    MaestroRenderNode* sprite;

    sprite = campD8MakeSprite(NULL, gCampComuSprites[0], 1);
    sprite->depth = depth;
    sprite->x = (318.0f + position.x) - 100.0f;
    sprite->y = 20.0f + position.y;
    sprite->alphaCutoff = alpha;
    sprite->xScale = 0x1f40;
    sprite->yScale = 0x1f40;
    campD8SetSprite(sprite, 1);
    campD8SubmitSprite(sprite);
}

static inline void campListBanner(CampPair position, f32 depth, s32 alpha)
{
    MaestroRenderNode* sprite;

    sprite = campD8MakeSprite(NULL, gCampComuSprites[0], 0);
    sprite->depth = depth;
    sprite->x = (389.0f + position.x) - 100.0f;
    sprite->y = position.y - 33.0f;
    sprite->alphaCutoff = alpha;
    campD8SetSprite(sprite, 1);
    campD8SubmitSprite(sprite);
}

static inline void campListFooter(MaestroRenderNode* sprite, CampPair position, f32 depth)
{
    campD8DrawSprite(sprite, gCampComuSprites[10], 0, 36.0f + position.x, 415.0f + position.y, 0, depth);
    campD8DrawSprite(sprite, gCampComuSprites[10], 6, 52.0f + position.x, 415.0f + position.y, 0, depth);
    campD8DrawSprite(sprite, gCampResources[CAMP_RES_HELP07], 1, 465.0f + position.x, 415.0f + position.y, 0, depth);
    campD8DrawSprite(sprite, gCampResources[CAMP_RES_HELP07], 3, 561.0f + position.x, 415.0f + position.y, 0, depth);
}

/* measured: h_campComuDrawLinkListEntrance nd 2084 -> 0 (2,912 bytes) with opt_loop_invariants on: the position loads, the 49.0f / 73.0f
 * row constants and the entries + offset base are hoisted in front of the loops. The pair is the first parameter (retail
 * stores a0 before it copies f12, 001375c0). */
#pragma push
#pragma opt_loop_invariants on
/* Draw the S.Link page list while it slides in: header, banner and card-back strips, the highlighted row, each link
 * row with its portrait and the scroll bar thumb (entrance variant of h_campComuDrawLinkList). */
// FUN_00137580
void h_campComuDrawLinkListEntrance(CampPair position, f32 depth, const s32* entries, s32 count, s32 offset, s32 selected, s32 animationFrame)
{
    CampPair slot;
    s32 cardIndex;
    s32 shown;
    s32 firstSlot;
    s32 thumb;
    f32 barX;
    f32 thumbY;
    f32 thumbX;
    MaestroRenderNode* sprite;
    s32 i;
    s32 step;
    s32 scale;
    s32 fade;

    slot.y = 0.0f;
    slot.x = 0.0f;
    campListHeader(slot, depth);
    if (animationFrame < 23) {
        for (cardIndex = 0; cardIndex < 5; cardIndex++) {
            step = animationFrame - cardIndex * 3;
            if (step >= 0) {
                if (step < 8) {
                    slot.x = 0.0f;
                    slot.y = 49.0f + (position.y + (f32)(cardIndex << 6) + (f32)(((8 - step) * 200) / 8));
                    scale = (step * 0x1000) / 8;
                    campListCardBack(slot, depth, scale, 0);
                } else {
                    slot.x = position.x;
                    slot.y = 49.0f + (position.y + (f32)(cardIndex << 6));
                    campListCardBack(slot, depth, 0x1000, 0);
                }
            }
        }
    } else {
        for (cardIndex = 0; cardIndex < 5; cardIndex++) {
            slot.x = position.x;
            slot.y = 49.0f + (position.y + (f32)(cardIndex << 6));
            campListCardBack(slot, depth, 0x1000, 0);
        }
    }
    if (animationFrame < 10) {
        fade = ((10 - animationFrame) * 0xff) / 10;
        slot.x = (f32)(((10 - animationFrame) * -640) / 10);
        slot.y = 0.0f;
        campListStripIntro(slot, depth, fade);
        gCampBackdropScrollY = 0;
    } else {
        slot.y = 0.0f;
        slot.x = 0.0f;
        h_campComuDrawScrollingBackdrop(slot, depth, 0);
    }
    shown = count;
    if (count != 0) {
        switch (count) {
        case 1:
            firstSlot = 2;
            break;
        case 2:
            firstSlot = 2;
            break;
        case 3:
            firstSlot = 1;
            break;
        case 4:
            firstSlot = 0;
            break;
        default:
            firstSlot = 0;
            shown = 5;
            break;
        }
        for (i = 0; i < shown; i++) {
            step = animationFrame - ((i + firstSlot) * 3 + 8);
            if (step > 0 && step < 8) {
                fade = ((8 - step) * 0xff) / 8;
                slot.x = position.x;
                slot.y = 49.0f + (position.y + (f32)((i + firstSlot) << 6));
                if (selected == i) {
                    campListHighlight(sprite, slot, depth, fade);
                    h_campComuDrawLinkRow(slot, depth, entries[offset + i], 1, fade);
                    h_campComuDrawLinkRowPortrait(slot, depth, entries[offset + i], 1, 0, fade);
                } else {
                    h_campComuDrawLinkRow(slot, depth, entries[offset + i], 0, fade);
                    h_campComuDrawLinkRowPortrait(slot, depth, entries[offset + i], 0, 0, fade);
                }
            } else if (step >= 8) {
                slot.x = position.x;
                slot.y = 49.0f + (position.y + (f32)((i + firstSlot) << 6));
                if (selected == i) {
                    campListHighlight(sprite, slot, depth, 0);
                    h_campComuDrawLinkRow(slot, depth, entries[offset + i], 1, 0);
                    h_campComuDrawLinkRowPortrait(slot, depth, entries[offset + i], 1, 0, 0);
                } else {
                    h_campComuDrawLinkRow(slot, depth, entries[offset + i], 0, 0);
                    h_campComuDrawLinkRowPortrait(slot, depth, entries[offset + i], 0, 0, 0);
                }
            }
        }
        if (animationFrame < 10) {
            fade = ((10 - animationFrame) * 0xff) / 10;
        } else {
            fade = 0;
        }
        barX = 600.0f + position.x;
        campD8DrawSprite(sprite, gCampComuSprites[2], 0xb, barX, 308.0f + position.y, fade, depth - 1.0f);
        campD8DrawSprite(sprite, gCampComuSprites[2], 0xc, barX, 402.0f + position.y, fade, depth - 1.0f);
        if (count - 5 > 0) {
            thumb = offset * 59 / (count - 5);
        } else {
            thumb = 0;
        }
        thumbY = 311.0f + position.y;
        thumbY += (f32)thumb;
        thumbX = 597.0f + position.x;
        campD8DrawSprite(sprite, gCampComuSprites[2], 0xa, thumbX, thumbY, fade, depth - 1.0f);
        campD8DrawSprite(sprite, gCampComuSprites[2], 8, 1.0f + thumbX, 7.0f + thumbY, fade, depth - 1.0f);
        campD8DrawSprite(sprite, gCampComuSprites[2], 9, 1.0f + thumbX, 20.0f + thumbY, fade, depth - 1.0f);
        campD8DrawSprite(sprite, gCampComuSprites[2], 8, 1.0f + thumbX, 7.0f + thumbY, fade, depth - 1.0f);
        campD8DrawSprite(sprite, gCampComuSprites[2], 9, 1.0f + thumbX, 20.0f + thumbY, fade, depth - 1.0f);
    }
    if (animationFrame < 10) {
        fade = ((10 - animationFrame) * 0xff) / 10;
        slot.x = (f32)(((10 - animationFrame) * -640) / 10);
        slot.y = 0.0f;
    } else {
        fade = 0;
        slot.y = 0.0f;
        slot.x = 0.0f;
    }
    campListBanner(slot, depth, fade);
}
#pragma pop

/* measured: h_campComuDrawLinkListSteady nd 123 -> 0 (1,740 bytes) with opt_loop_invariants on: the row fade (alpha = 0) and the
 * entries + offset base are hoisted in front of the list loop. */
#pragma push
#pragma opt_loop_invariants on
// FUN_001380E0
void h_campComuDrawLinkListSteady(CampPair position, f32 depth, const s32* entries, s32 count, s32 offset, s32 selected, s32 alpha)
{
    CampPair slot;
    s32 cardIndex;
    s32 shown;
    s32 firstSlot;
    s32 thumb;
    f32 barX;
    f32 thumbY;
    f32 thumbX;
    /* Never assigned: campD8DrawSprite ignores its first argument. Retail forwards one inherited register (s6) for the
     * highlight and the scroll bar. The footer's is a second local declared ahead of the list counter: with one shared
     * local the card loop's index and sprite simplify early and the saved registers rotate (measured 77 edits). */
    MaestroRenderNode* sprite;
    MaestroRenderNode* footerSprite;
    s32 i;

    slot.y = 0.0f;
    slot.x = 0.0f;
    campListHeader(slot, depth);
    for (cardIndex = 0; cardIndex < 5; cardIndex++) {
        slot.x = position.x;
        slot.y = 49.0f + (position.y + (f32)(cardIndex << 6));
        campListCardBack(slot, depth, 0x1000, alpha);
    }
    alpha = 0;
    slot.y = 0.0f;
    slot.x = 0.0f;
    h_campComuDrawScrollingBackdrop(slot, depth, 0);
    shown = count;
    if (count != 0) {
        switch (count) {
        case 1:
            firstSlot = 2;
            break;
        case 2:
            firstSlot = 2;
            break;
        case 3:
            firstSlot = 1;
            break;
        case 4:
            firstSlot = 0;
            break;
        default:
            firstSlot = 0;
            shown = 5;
            break;
        }
        for (i = 0; i < shown; i++) {
            alpha = 0;
            slot.x = position.x;
            slot.y = 49.0f + (position.y + (f32)((i + firstSlot) << 6));
            if (selected == i) {
                campListHighlight(sprite, slot, depth, 0);
                h_campComuDrawLinkRow(slot, depth, entries[offset + i], 1, alpha);
                h_campComuDrawLinkRowPortrait(slot, depth, entries[offset + i], 1, 0, alpha);
            } else {
                h_campComuDrawLinkRow(slot, depth, entries[offset + i], 0, alpha);
                h_campComuDrawLinkRowPortrait(slot, depth, entries[offset + i], 0, 0, alpha);
            }
        }
        barX = 600.0f + position.x;
        campD8DrawSprite(sprite, gCampComuSprites[2], 0xb, barX, 308.0f + position.y, alpha, depth - 1.0f);
        campD8DrawSprite(sprite, gCampComuSprites[2], 0xc, barX, 402.0f + position.y, alpha, depth - 1.0f);
        if (count - 5 > 0) {
            thumb = offset * 59 / (count - 5);
        } else {
            thumb = 0;
        }
        thumbY = 311.0f + position.y;
        thumbY += (f32)thumb;
        thumbX = 597.0f + position.x;
        campD8DrawSprite(sprite, gCampComuSprites[2], 0xa, thumbX, thumbY, alpha, depth - 1.0f);
        campD8DrawSprite(sprite, gCampComuSprites[2], 8, 1.0f + thumbX, 7.0f + thumbY, alpha, depth - 1.0f);
        campD8DrawSprite(sprite, gCampComuSprites[2], 9, 1.0f + thumbX, 20.0f + thumbY, alpha, depth - 1.0f);
    }
    slot.y = 0.0f;
    slot.x = 0.0f;
    campListBanner(slot, depth, 0);
    slot.y = 0.0f;
    slot.x = 0.0f;
    campListFooter(footerSprite, slot, depth);
}
#pragma pop

/* measured: h_campComuDrawLinkListWithAlpha nd 122 -> 0 (1,736 bytes) with opt_loop_invariants on, as h_campComuDrawLinkListSteady. */
#pragma push
#pragma opt_loop_invariants on
// Provisional name: mode 2 of h_campComuDrawLinkList differs from the Steady variant only in that the caller's alpha reaches the card backs and rows instead of the forced 0, every caller (states 6-9 of the link-list task) passes alpha 0, so no fade is ever observed
// FUN_001387B0
void h_campComuDrawLinkListWithAlpha(CampPair position, f32 depth, const s32* entries, s32 count, s32 offset, s32 selected, s32 alpha)
{
    CampPair slot;
    s32 cardIndex;
    s32 shown;
    s32 firstSlot;
    s32 thumb;
    f32 barX;
    f32 thumbY;
    f32 thumbX;
    /* Never assigned: campD8DrawSprite ignores its first argument. Retail forwards one inherited register (s6) for the
     * highlight and the scroll bar. The footer's is a second local declared ahead of the list counter: with one shared
     * local the card loop's index and sprite simplify early and the saved registers rotate (measured 77 edits). */
    MaestroRenderNode* sprite;
    MaestroRenderNode* footerSprite;
    s32 i;

    slot.y = 0.0f;
    slot.x = 0.0f;
    campListHeader(slot, depth);
    for (cardIndex = 0; cardIndex < 5; cardIndex++) {
        slot.x = position.x;
        slot.y = 49.0f + (position.y + (f32)(cardIndex << 6));
        campListCardBack(slot, depth, 0x1000, alpha);
    }
    slot.y = 0.0f;
    slot.x = 0.0f;
    h_campComuDrawScrollingBackdrop(slot, depth, 0);
    shown = count;
    if (count != 0) {
        switch (count) {
        case 1:
            firstSlot = 2;
            break;
        case 2:
            firstSlot = 2;
            break;
        case 3:
            firstSlot = 1;
            break;
        case 4:
            firstSlot = 0;
            break;
        default:
            firstSlot = 0;
            shown = 5;
            break;
        }
        for (i = 0; i < shown; i++) {
            alpha = 0;
            slot.x = position.x;
            slot.y = 49.0f + (position.y + (f32)((i + firstSlot) << 6));
            if (selected == i) {
                campListHighlight(sprite, slot, depth, 0);
                h_campComuDrawLinkRow(slot, depth, entries[offset + i], 1, alpha);
                h_campComuDrawLinkRowPortrait(slot, depth, entries[offset + i], 1, 0, alpha);
            } else {
                h_campComuDrawLinkRow(slot, depth, entries[offset + i], 0, alpha);
                h_campComuDrawLinkRowPortrait(slot, depth, entries[offset + i], 0, 0, alpha);
            }
        }
        barX = 600.0f + position.x;
        campD8DrawSprite(sprite, gCampComuSprites[2], 0xb, barX, 308.0f + position.y, alpha, depth - 1.0f);
        campD8DrawSprite(sprite, gCampComuSprites[2], 0xc, barX, 402.0f + position.y, alpha, depth - 1.0f);
        if (count - 5 > 0) {
            thumb = offset * 59 / (count - 5);
        } else {
            thumb = 0;
        }
        thumbY = 311.0f + position.y;
        thumbY += (f32)thumb;
        thumbX = 597.0f + position.x;
        campD8DrawSprite(sprite, gCampComuSprites[2], 0xa, thumbX, thumbY, alpha, depth - 1.0f);
        campD8DrawSprite(sprite, gCampComuSprites[2], 8, 1.0f + thumbX, 7.0f + thumbY, alpha, depth - 1.0f);
        campD8DrawSprite(sprite, gCampComuSprites[2], 9, 1.0f + thumbX, 20.0f + thumbY, alpha, depth - 1.0f);
    }
    slot.y = 0.0f;
    slot.x = 0.0f;
    campListBanner(slot, depth, 0);
    slot.y = 0.0f;
    slot.x = 0.0f;
    campListFooter(footerSprite, slot, depth);
}
#pragma pop

// FUN_00138E80
void h_campComuDrawLinkDetail(f32 depth, CampPair position, const s32* entries,
                  s32 count, s32 offset, s32 selected, s32 menuFlags,
                  s32 mode, s32 frame, s32 extra0, s32 extra1)
{
    switch (mode) {
    case 0:
        h_campComuDrawDetailEntrance(position, depth, entries, count, offset, selected,
                     menuFlags, frame, extra0);
        break;
    case 1:
        h_campComuDrawDetailSteady(position, depth, entries, count, offset, selected,
                     menuFlags, extra1);
        break;
    }
}

// FUN_00138EE0
void h_campComuDrawCardFrame(CampPair position, f32 depth, s32 socialLink, s32 fade)
{
    // The sprite APIs ignore a0; retail passes inherited $s0 at 00138f68 and 001391d8.
    MaestroRenderNode* inheritedParent;
    s8 rank;

    if (datIsSocialLinkBroken(socialLink) != 0 || datIsSocialLinkReversedOrPending(socialLink) != 0) {
        campD8DrawSpriteTinted(inheritedParent, gCampComuSprites[6], 0x16, 24.0f + position.x, 37.0f + position.y,
                      (u8)fade, 0x55, 3, 0, depth);
        campD8DrawSpriteTinted(inheritedParent, gCampComuSprites[6], 0x17, 24.0f + position.x, 169.0f + position.y,
                      (u8)fade, 0x55, 3, 0, depth);
        campD8DrawSpriteTinted(inheritedParent, gCampComuSprites[6], 0x16, 34.0f + position.x, 18.0f + position.y,
                      (u8)fade, 0x55, 3, 0, depth);
        campD8DrawSpriteTinted(inheritedParent, gCampComuSprites[6], 0x17, 34.0f + position.x, 150.0f + position.y,
                      (u8)fade, 255, 255, 0, depth);
    } else {
        campD8DrawSpriteTinted(inheritedParent, gCampComuSprites[6], 0x16, 24.0f + position.x, 37.0f + position.y,
                      (u8)fade, 1, 0x2f, 0x49, depth);
        campD8DrawSpriteTinted(inheritedParent, gCampComuSprites[6], 0x17, 24.0f + position.x, 169.0f + position.y,
                      (u8)fade, 1, 0x2f, 0x49, depth);
        campD8DrawSpriteTinted(inheritedParent, gCampComuSprites[6], 0x16, 34.0f + position.x, 18.0f + position.y,
                      (u8)fade, 1, 0x2f, 0x49, depth);
        campD8DrawSpriteTinted(inheritedParent, gCampComuSprites[6], 0x17, 34.0f + position.x, 150.0f + position.y,
                      (u8)fade, 1, 0x2f, 0x49, depth);
    }
    rank = datGetSocialLinkLevel((s16)socialLink);
    if (rank == SOCIAL_LINK_MAX_LEVEL) {
        campD8DrawSprite(inheritedParent, gCampComuSprites[1], 0x2e, 51.0f + position.x,
                     23.0f + position.y, (u8)fade, depth);
    } else {
        campD8DrawSprite(inheritedParent, gCampComuSprites[1], 0x2c, 42.0f + position.x,
                     23.0f + position.y, (u8)fade, depth);
        campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(1), datGetSocialLinkLevel((s16)socialLink) + 11,
                      105.0f + position.x, 24.0f + position.y, (u8)fade, depth);
    }
}

// FUN_001392D0
void h_campComuDrawArcanaCard(CampPair position, f32 depth, s32 unusedArcana, s32 fade, s32 socialLink)
{
    s32 opacity;
    s32 glowAlpha;
    // The sprite functions ignore this argument; retail forwards inherited $s2 at 001393ec and 001394e4.
    MaestroRenderNode* inheritedParent;

    sCampCardGlowFrame++;
    if (sCampCardGlowFrame >= 20) {
        sCampCardGlowFrame = 0;
    }
    glowAlpha = sCampCardGlowFrame;
    if (glowAlpha > 10) {
        glowAlpha = 20 - glowAlpha;
    }
    glowAlpha = glowAlpha * 128 / 10;
    if (sCampCardTextureB != NULL) {
        opacity = 255 - fade;
        if (datIsSocialLinkBroken(socialLink) != 0) {
            H_Maestro_DrawTexturedRectOriented(0, depth, opacity | 0xffffff00U, 28.0f + position.x,
                          43.0f + position.y, 1.0f, 1.0f, 98, 126, sCampCardTextureB);
            campD8DrawSprite(inheritedParent, gCampComuSprites[9], 0, 15.0f + position.x,
                         33.0f + position.y, (u8)fade, depth);
            campD8DrawSprite(inheritedParent, gCampComuSprites[6], 40, 26.0f + position.x,
                         148.0f + position.y, (u8)fade, depth);
        } else if (datIsSocialLinkReversedOrPending(socialLink) != 0) {
            H_Maestro_DrawTexturedRectOriented(2, depth, opacity | 0xffffff00U, 28.0f + position.x,
                          43.0f + position.y, 1.0f, 1.0f, 98, 126, sCampCardTextureB);
            campD8DrawSpriteFaded(inheritedParent, gCampComuSprites[6], 41, 24.0f + position.x,
                         37.0f + position.y, (u8)fade, (u8)(glowAlpha + 127), depth);
            campD8DrawSpriteFaded(inheritedParent, gCampComuSprites[6], 42, 24.0f + position.x,
                         169.0f + position.y, (u8)fade, (u8)(glowAlpha + 127), depth);
            campD8DrawSpriteFaded(inheritedParent, gCampComuSprites[7], 0, position.x - 12.0f,
                         position.y - 9.0f, (u8)fade, (u8)(glowAlpha + 127), depth);
            campD8DrawSprite(inheritedParent, gCampComuSprites[6], 39, 26.0f + position.x,
                         148.0f + position.y, (u8)fade, depth);
        } else {
            H_Maestro_DrawTexturedRectOriented(0, depth, opacity | 0xffffff00U, 28.0f + position.x,
                          43.0f + position.y, 1.0f, 1.0f, 98, 126, sCampCardTextureB);
        }
    }
}

/* The persona names of a social link's detail card: nine entries for the first special link, eight for the second (both
 * from sCampSpecialBustupIds), otherwise the link's three bust-up ids; a zero id ends the list. The selected row gets
 * the highlight bar and font.
 * measured: h_campComuDrawDetailPersonaNames nd 1556 -> 50 with opt_loop_invariants on (the row origin sums, the colour word and the text
 * origin are hoisted in front of each loop) and 50 -> 0 with opt_lifetimes on (the counter shared by the three loops
 * is split per loop: s1, s0, s0 in retail). */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
// FUN_00139660
void h_campComuDrawDetailPersonaNames(CampPair position, f32 depth, s32 socialLink, s32 selected, s32 fade)
{
    char text[0x100];
    /* Never assigned: campD8DrawSprite ignores its first argument; retail forwards inherited s5 (00139798). */
    MaestroRenderNode* sprite;
    u32 color;
    s32 rowY;
    s32 i;

    color = 255 - fade;
    if (socialLink == SOCIAL_LINK_SEES) {
        for (i = 0; i < 9; i++) {
            if (sCampSpecialBustupIds[i] == 0) {
                break;
            }
            sprintf(text, "%s", datPersonaGetFullName(sCampSpecialBustupIds[i]));
            if (selected == i) {
                rowY = i * 24;
                campD8DrawSprite(sprite, gCampComuSprites[6], 0x1b, 262.0f + position.x, 189.0f + position.y + (f32)rowY, fade,
                              depth);
                campD8DrawSprite(sprite, gCampComuSprites[6], 0x1d, 35.0f + position.x, 196.0f + position.y + (f32)rowY, fade,
                              depth);
                frFontDrawText((s32)position.x + 56, 2.0f + (f32)((s32)position.y + 194 + rowY), 100.0f,
                             color | 0xffffff00U, 6, 1, text, FRFONT_ALIGN_MIDDLE, 0);
            } else {
                rowY = i * 24;
                campD8DrawSprite(sprite, gCampComuSprites[6], 0x19, 35.0f + position.x, 196.0f + position.y + (f32)rowY, fade,
                              depth);
                frFontDrawText((s32)position.x + 56, 2.0f + (f32)((s32)position.y + 194 + rowY), 100.0f,
                             color | 0xffffff00U, 10, 1, text, FRFONT_ALIGN_MIDDLE, 0);
            }
        }
    } else if (socialLink == SOCIAL_LINK_NYX_TEAM) {
        for (i = 0; i < 8; i++) {
            if (sCampSpecialBustupIds[i] == 0) {
                break;
            }
            sprintf(text, "%s", datPersonaGetFullName(sCampSpecialBustupIds[i]));
            if (selected == i) {
                rowY = i * 24;
                campD8DrawSprite(sprite, gCampComuSprites[6], 0x1b, 262.0f + position.x, 189.0f + position.y + (f32)rowY, fade,
                              depth);
                campD8DrawSprite(sprite, gCampComuSprites[6], 0x1d, 35.0f + position.x, 196.0f + position.y + (f32)rowY, fade,
                              depth);
                frFontDrawText((s32)position.x + 56, 2.0f + (f32)((s32)position.y + 194 + rowY), 100.0f,
                             color | 0xffffff00U, 6, 1, text, FRFONT_ALIGN_MIDDLE, 0);
            } else {
                rowY = i * 24;
                campD8DrawSprite(sprite, gCampComuSprites[6], 0x19, 35.0f + position.x, 196.0f + position.y + (f32)rowY, fade,
                              depth);
                frFontDrawText((s32)position.x + 56, 2.0f + (f32)((s32)position.y + 194 + rowY), 100.0f,
                             color | 0xffffff00U, 10, 1, text, FRFONT_ALIGN_MIDDLE, 0);
            }
        }
    } else {
        for (i = 0; i < 3; i++) {
            if (sCampLinkBustupIds[socialLink][i] == 0) {
                break;
            }
            sprintf(text, "%s", datPersonaGetFullName(sCampLinkBustupIds[socialLink][i]));
            if (selected == i) {
                rowY = i * 24;
                campD8DrawSprite(sprite, gCampComuSprites[6], 0x1b, 262.0f + position.x, 189.0f + position.y + (f32)rowY, fade,
                              depth);
                campD8DrawSprite(sprite, gCampComuSprites[6], 0x1d, 35.0f + position.x, 196.0f + position.y + (f32)rowY, fade,
                              depth);
                frFontDrawText((s32)position.x + 56, 2.0f + (f32)((s32)position.y + 194 + rowY), 100.0f,
                             color | 0xffffff00U, 6, 1, text, FRFONT_ALIGN_MIDDLE, 0);
            } else {
                rowY = i * 24;
                campD8DrawSprite(sprite, gCampComuSprites[6], 0x19, 35.0f + position.x, 196.0f + position.y + (f32)rowY, fade,
                              depth);
                frFontDrawText((s32)position.x + 56, 2.0f + (f32)((s32)position.y + 194 + rowY), 100.0f,
                             color | 0xffffff00U, 10, 1, text, FRFONT_ALIGN_MIDDLE, 0);
            }
        }
    }
}
#pragma pop


/* ---- Camp slice continuation ---- */

#include "Utils.h"
#include "rw/rwcore.h"







/* The six routines below are the Camp carousel renderer and its input/state
 * helpers.  Their retail call graph is intentionally kept explicit: the
 * renderer is shared by the normal and alternate carousel paths, while the
 * late routines own the cursor texture and party-selection transitions. */


extern void h_campComuDrawDetailShadeTriangle(CampPair origin, f32 alpha, s32 mode);
extern s32 sprintf(char* buffer, const char* format, ...);


/* Draw the dark corner triangle behind the S.Link detail card. */
// FUN_00139DC0
void h_campComuDrawDetailShadeTriangle(CampPair origin, f32 alpha, s32 mode)
{
    struct {
        f32 positions[6];
        RwIm2DVertex vertices[3];
    } work;
    f32 recipZ;
    f32 z;
    f32* vertex;
    f32* position;
    RwCamera* camera;
    s32 i;

    camera = kwlnGetMainCamera();
    recipZ = 1.0f / camera->nearPlane;

    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, 1);
    RwRenderStateSet(rwRENDERSTATESHADEMODE, 2);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, 1);
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, 1);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, 1);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, 6);
    RwRenderStateSet(rwRENDERSTATESRCBLEND, 5);
    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, 4);
    RpSkyRenderStateSet((RpSkyRenderState)2, (void*)0x44);
    RpSkyRenderStateSet((RpSkyRenderState)3, (void*)0x717FB);

    work.positions[0] = 319.0f;
    work.positions[1] = 448.0f;
    work.positions[2] = 640.0f;
    work.positions[3] = 328.0f;
    work.positions[4] = 640.0f;
    work.positions[5] = 448.0f;
    i = 0;
    z = RwIm2DGetNearScreenZ() - (alpha - 1.0f);
    for (; i < 3; i++)
    {
        vertex = (f32*)&work.vertices[i];
        vertex[2] = z;
        vertex[6] = recipZ;
        vertex[8] = 0.0f;
        vertex[9] = 0.0f;
        vertex[10] = 0.0f;
        vertex[11] = 0.0f;
        position = &work.positions[i * 2];
        vertex[0] = position[0];
        vertex[1] = position[1];
    }
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, 0);
    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, work.vertices, 3);
}

/* The social-link detail card. h_campComuDrawDetailEntrance draws it with its entrance animation (frame and extra are the two stage
 * counters that fade the groups in one after another), h_campComuDrawDetailSteady draws the finished state. Each group is a static
 * inline helper that takes the position pair by value (retail keeps one stack copy per expansion) and owns
 * its sprite local. That local is never assigned: campD8DrawSprite ignores its first argument and retail forwards whatever
 * the register held (inherited s5 at 0013a3c8 and s7 at 0013a9a4 in h_campComuDrawDetailEntrance, s5 at 0013b1c4 and s6 at 0013b4b0 in
 * h_campComuDrawDetailSteady). */
/* Help-message ids per social link: one per rank (1..10), then the two special states. */
extern const s16 gCampComuRankMessageIds[][12];
/* Help-message ids per bust-up id, one per rank (1..10). */
// Provisional name: the row count and which portrait ids are covered
extern const s16 gCampComuPortraitMessageIds[][10];

static inline void campDetailShade(f32 alpha, CampPair position, s32 fade)
{
    u32 opacity;

    if (sCampCardTextureA != NULL) {
        opacity = 255 - fade;
        if (opacity > 0xb2) {
            opacity = 0xb2;
        }
        H_Maestro_DrawTexturedRect(alpha, opacity, 374.0f + position.x, 109.0f + position.y, 300, 300, sCampCardTextureA);
    }
}

static inline void campDetailBadge(f32 alpha, CampPair position, s32 id, s32 fade)
{
    MaestroRenderNode* sprite;

    if (sCampCardTextureA != NULL) {
        u32 color;

        color = 255 - fade;
        color |= 0xffffff00U;
        H_Maestro_DrawTexturedRect(alpha, color, 6.0f + (354.0f + position.x), 114.0f + position.y, 300, 300,
                      sCampCardTextureA);
        if (datIsSocialLinkBroken(id) != 0) {
            campD8DrawSprite(sprite, gCampComuSprites[9], 2, 519.0f + position.x, 135.0f + position.y, fade, alpha);
        } else if (datIsSocialLinkReversedOrPending(id) != 0) {
            campD8DrawSprite(sprite, gCampComuSprites[9], 3, 519.0f + position.x, 135.0f + position.y, fade, alpha);
        }
    }
}

static inline void campDetailTitle(f32 alpha, CampPair position, s32 arcana, s32 fade)
{
    MaestroRenderNode* sprite;
    f32 rowY;

    campD8DrawSprite(sprite, gCampComuSprites[6], arcana - 1, 140.0f + position.x, 18.0f + position.y, fade, alpha);
    rowY = 40.0f + position.y;
    campD8DrawSprite(sprite, gCampComuSprites[6], 0x2b, 142.0f + position.x, rowY, fade, alpha);
    campD8DrawSprite(sprite, gCampComuSprites[6], 0x2c, 548.0f + position.x, rowY, fade, alpha);
    campD8DrawSprite(sprite, gCampComuSprites[1], arcana + 0x31, 147.0f + position.x, (41.0f + position.y) - 1.0f, fade, alpha);
    campD8DrawSprite(sprite, gCampComuSprites[6], 0x2d, 231.0f + position.x, 48.0f + position.y, fade, alpha);
}

static inline void campDetailName(CampPair position, s32 id, s32 fade)
{
    char text[0x100];
    u32 color;

    color = 255 - fade;
    sprintf(text, "%s", gCampLinkTitles[id][datGetSocialLinkLevel(id)]);
    color |= 0xffffff00U;
    frFontDrawTextSpaced((s32)position.x + 253, (s32)position.y + 48, 100.0f, color, 6, 1, (u8*)text, FRFONT_ALIGN_MIDDLE, -1);
}

static inline void campDetailLevel(f32 alpha, CampPair position, s32 id, s32 level, s32 fade)
{
    u32 opacity = 255 - fade;

    if (level != 0) {
        if (datIsSocialLinkReversedOrPending(id) != 0) {
            nmHelpMessageDraw((143.0f + position.x) - 14.0f, (73.0f + position.y) - 8.0f, alpha - 2.0f,
                         opacity | 0xffffff00U, 1, 10, NM_HELP_COMU_HELP, gCampComuRankMessageIds[id][10]);
        } else if (datIsSocialLinkBroken(id) != 0) {
            nmHelpMessageDraw((143.0f + position.x) - 14.0f, (73.0f + position.y) - 8.0f, alpha - 2.0f,
                         opacity | 0xffffff00U, 1, 10, NM_HELP_COMU_HELP, gCampComuRankMessageIds[id][11]);
        } else {
            nmHelpMessageDraw((143.0f + position.x) - 14.0f, (73.0f + position.y) - 8.0f, alpha - 2.0f,
                         opacity | 0xffffff00U, 1, 10, NM_HELP_COMU_HELP, gCampComuRankMessageIds[id][level - 1]);
        }
    }
}

static inline void campDetailFooter(f32 alpha, CampPair position, s32 fade)
{
    MaestroRenderNode* sprite;

    campD8DrawSprite(sprite, gCampComuSprites[10], 0, 36.0f + position.x, 415.0f + position.y, fade, alpha - 4.0f);
    campD8DrawSprite(sprite, gCampComuSprites[10], 7, 52.0f + position.x, 415.0f + position.y, fade, alpha - 4.0f);
    campD8DrawSprite(sprite, gCampResources[CAMP_RES_HELP07], 3, 561.0f + position.x, 415.0f + position.y, fade, alpha - 4.0f);
    campD8DrawSprite(sprite, gCampResources[CAMP_RES_HELP07], 8, 427.0f + position.x, 415.0f + position.y, fade, alpha - 4.0f);
}

static inline void campDetailPortrait(f32 alpha, CampPair position, s32 level, s32 portrait, s32 fade)
{
    MaestroRenderNode* sprite;
    u32 opacity = 255 - fade;
    f32 rowY;

    rowY = 334.0f + position.y;
    campD8DrawSprite(sprite, gCampComuSprites[6], 0x1f, 272.0f + position.x, rowY, fade, alpha - 2.0f);
    campD8DrawSprite(sprite, gCampComuSprites[6], 0x20, 607.0f + position.x, rowY, fade, alpha - 2.0f);
    if (level != 0) {
        nmHelpMessageDrawWithFlags((289.0f + position.x) - 4.0f, 2.0f + ((341.0f + position.y) - 10.0f), alpha - 2.0f,
                     opacity | 0xffffff00U, 1, 10, 0, 7, gCampComuPortraitMessageIds[portrait][level - 1]);
    }
}

static inline void campDetailTicker(f32 alpha, CampPair position, s32 fade)
{
    MaestroRenderNode* sprite;
    f32 y;
    f32 x;
    f32 rowY;

    sCampDetailScrollFrame++;
    if (sCampDetailScrollFrame > 448) {
        sCampDetailScrollFrame = 0;
    }
    y = position.y;
    rowY = 199.0f + y;
    x = 576.0f + position.x;
    campD8DrawSprite(sprite, gCampComuSprites[8], 0, x, rowY + (f32)sCampDetailScrollFrame, fade, alpha - 3.0f);
    campD8DrawSprite(sprite, gCampComuSprites[8], 1, x, y + (f32)sCampDetailScrollFrame, fade, alpha - 3.0f);
    campD8DrawSprite(sprite, gCampComuSprites[8], 0, x, (rowY + (f32)sCampDetailScrollFrame) - 448.0f, fade,
                  alpha - 3.0f);
    campD8DrawSprite(sprite, gCampComuSprites[8], 1, x, (y + (f32)sCampDetailScrollFrame) - 448.0f, fade,
                  alpha - 3.0f);
}

/* The position pair is the first parameter: retail stores a0 before it copies f12 (00139ffc). */
// FUN_00139FC0
void h_campComuDrawDetailEntrance(CampPair position, f32 depth, const s32* entries, s32 count, s32 offset, s32 selected, s32 menuFlags,
                  s32 entranceFrame, s32 extra)
{
    CampPair slot;
    s32 progressFade;
    s32 shadeFade;
    s32 badgeFade;
    s32 titleFade;
    s32 nameFade;
    s32 footerFade;
    s32 tickerFade;
    s32 level;
    s32 portrait;
    s8 arcana;
    s32 step;

    h_campComuDrawDetailShadeTriangle(position, depth, 0);
    slot.y = 0.0f;
    slot.x = 0.0f;
    h_campComuDrawScrollingBackdrop(slot, depth, 0);
    if (entranceFrame >= 8) {
        step = entranceFrame - 8;
        if (step >= 5) {
            h_campComuDrawCardFrame(position, depth, entries[offset + selected], 0);
            h_campComuDrawArcanaCard(position, depth, gDatSocialLinkArcana[entries[offset + selected]], 0, entries[offset + selected]);
        } else {
            step = 5 - step;
            slot.x = (f32)((step * 0xdc) / 5);
            slot.x = position.x - slot.x;
            slot.y = (f32)((step * 0x32) / 5);
            slot.y = slot.y + position.y;
            slot.x -= 5.0f;
            slot.y += 10.0f;
            h_campComuDrawCardFrame(slot, depth, entries[offset + selected], 0);
            slot.x += 5.0f;
            slot.y -= 10.0f;
            h_campComuDrawArcanaCard(slot, depth, gDatSocialLinkArcana[entries[offset + selected]], 0, entries[offset + selected]);
        }
    }
    if (entranceFrame >= 5) {
        step = entranceFrame - 5;
        if (step < 5) {
            progressFade = ((5 - step) * 0xff) / 5;
        } else {
            progressFade = 0;
        }
        h_campComuDrawDetailPersonaNames(position, depth, entries[offset + selected], menuFlags, progressFade);
    }
    if (extra < 2) {
        shadeFade = 0xff;
    } else if (extra >= 7) {
        shadeFade = 0;
    } else {
        shadeFade = ((7 - extra) * 0xff) / 5;
    }
    campDetailShade(depth, position, shadeFade);
    if (extra >= 5) {
        badgeFade = 0;
    } else {
        badgeFade = ((5 - extra) * 0xff) / 5;
    }
    campDetailBadge(depth, position, entries[offset + selected], badgeFade);
    if (entranceFrame >= 2) {
        step = entranceFrame - 2;
        if (step < 5) {
            titleFade = ((5 - step) * 0xff) / 5;
        } else {
            titleFade = 0;
        }
        arcana = gDatSocialLinkArcana[entries[offset + selected]];
        campDetailTitle(depth, position, arcana, titleFade);
    }
    if (entranceFrame >= 3) {
        step = entranceFrame - 3;
        if (step < 5) {
            nameFade = ((5 - step) * 0xff) / 5;
        } else {
            nameFade = 0;
        }
        campDetailName(position, entries[offset + selected], nameFade);
        level = datGetSocialLinkLevel(entries[offset + selected]);
        campDetailLevel(depth, position, entries[offset + selected], level, nameFade);
    }
    if (entranceFrame >= 5) {
        step = entranceFrame - 5;
        if (step < 5) {
            footerFade = ((5 - step) * 0xff) / 5;
        } else {
            footerFade = 0;
        }
        campDetailFooter(depth, position, footerFade);
        if (entries[offset + selected] == 0 || entries[offset + selected] == 0x1d) {
            level = datGetSocialLinkLevel(entries[offset + selected]);
            portrait = sCampSpecialBustupIds[menuFlags];
            campDetailPortrait(depth, position, level, portrait, footerFade);
        } else {
            level = datGetSocialLinkLevel(entries[offset + selected]);
            portrait = sCampLinkBustupIds[entries[offset + selected]][menuFlags];
            campDetailPortrait(depth, position, level, portrait, footerFade);
        }
    }
    if (entranceFrame < 5) {
        tickerFade = ((5 - entranceFrame) * 0xff) / 5;
    } else {
        tickerFade = 0;
    }
    campDetailTicker(depth, position, tickerFade);
}

/* Mode 1 hands the arcana, not the link id, to h_campComuDrawCardFrame (retail loads gDatSocialLinkArcana[id] into a1 at 0013b06c). */
// Provisional name: page-state wording is the lane's reading of the body and its callers (Draw the finished S.Link detail card), never executed (the screen is not reached by any route)
// FUN_0013AFD0
void h_campComuDrawDetailSteady(CampPair position, f32 alpha, const s32* entries, s32 count, s32 offset, s32 selected,
                  s32 menuFlags, s32 tickerFade)
{
    CampPair origin;
    s8 arcana;
    s32 level;
    s32 portrait;

    h_campComuDrawDetailShadeTriangle(position, alpha, 0);
    origin.y = 0.0f;
    origin.x = 0.0f;
    h_campComuDrawScrollingBackdrop(origin, alpha, 0);
    h_campComuDrawCardFrame(position, alpha, gDatSocialLinkArcana[entries[offset + selected]], 0);
    h_campComuDrawArcanaCard(position, alpha, gDatSocialLinkArcana[entries[offset + selected]], 0, entries[offset + selected]);
    h_campComuDrawDetailPersonaNames(position, alpha, entries[offset + selected], menuFlags, 0);
    h_campComuDrawDetailShadeTriangle(position, alpha, 0);
    campDetailShade(alpha, position, 0);
    campDetailBadge(alpha, position, entries[offset + selected], 0);
    arcana = gDatSocialLinkArcana[entries[offset + selected]];
    campDetailTitle(alpha, position, arcana, 0);
    campDetailName(position, entries[offset + selected], 0);
    campDetailFooter(alpha, position, 0);
    level = datGetSocialLinkLevel(entries[offset + selected]);
    campDetailLevel(alpha, position, entries[offset + selected], level, 0);
    if (entries[offset + selected] == 0 || entries[offset + selected] == 0x1d) {
        level = datGetSocialLinkLevel(entries[offset + selected]);
        portrait = sCampSpecialBustupIds[menuFlags];
        campDetailPortrait(alpha, position, level, portrait, 0);
    } else {
        level = datGetSocialLinkLevel(entries[offset + selected]);
        portrait = sCampLinkBustupIds[entries[offset + selected]][menuFlags];
        campDetailPortrait(alpha, position, level, portrait, 0);
    }
    campDetailTicker(alpha, position, tickerFade);
}

// FUN_0013BCB0
const char* h_campGetSocialLinkTitle(s32 socialLink, s32 rank)
{
    return gCampLinkTitles[socialLink][rank];
}

/* Draw the scrolling banner of the Item page (two copies of banner sprite 0x3A wrapped around
 * gCampItemBannerScrollX). */
// FUN_0013BCE0
void h_campItemDrawBanner(u32 alpha)
{
    MaestroRenderNode* firstSprite;
    MaestroRenderNode* secondSprite;
    s32 shifted;
    f32 shiftedPosition;
    f32 position;

    if (gCampItemBannerScrollX < -100) {
        shifted = gCampItemBannerScrollX + 0x2D0;
        shiftedPosition = (f32)shifted;
        firstSprite = campD8MakeSprite(0, gCampScreenSprites[0], 0x3A);
        firstSprite->depth = 104.0f;
        firstSprite->x = shiftedPosition;
        firstSprite->y = 309.0f;
        firstSprite->alphaCutoff = alpha;
        campD8SetSprite(firstSprite, 1);
        campD8SubmitSprite(firstSprite);
    }

    position = (f32)gCampItemBannerScrollX;
    secondSprite = campD8MakeSprite(0, gCampScreenSprites[0], 0x3A);
    secondSprite->depth = 104.0f;
    secondSprite->x = position;
    secondSprite->y = 309.0f;
    secondSprite->alphaCutoff = alpha;
    campD8SetSprite(secondSprite, 1);
    campD8SubmitSprite(secondSprite);

    gCampItemBannerScrollX--;
    if ((f32)gCampItemBannerScrollX < -720.0f) {
        position = (f32)gCampItemBannerScrollX;
        position += 720.0f;
        gCampItemBannerScrollX = (s32)position;
    }
}

/* The menu-list owner: 300 entries at 0x0C, then the three cursors at 0x96C. */
typedef struct CampEquipmentDetailWork CampEquipmentDetailWork;

typedef struct CampEquipmentDetailEntry
{
    u32 itemId;                 /* +0x00 */
    s32 value;                  /* +0x04 */
} CampEquipmentDetailEntry;

struct CampEquipmentDetailWork
{
    u8 pad_00[0x0c];
    CampEquipmentDetailEntry entries[0x12c];
    s32 entryCount;             /* +0x96c */
    s32 selectedEntry;          /* +0x970 */
    s32 firstVisibleEntry;      /* +0x974 */
};

/* Spend one use of the selected consumable on targetMode (-2: the whole party, 0: the hero, 1..3: that party
 * member). Returns whether the item had an effect; a used-up stack is removed from the list and the cursor
 * and scroll position are clamped to the shorter list. */
// FUN_0013BE50
u32 h_campItemUseSelectedOnTarget(CampEquipmentDetailWork* itemList, s32 targetMode)
{
    s32 selectedIndex;
    s32 itemIndex;
    const DatCalcSkillCard* card;
    u32 applied;
    s32 slot;
    s32 targetSlot;
    s32 member;

    selectedIndex = itemList->selectedEntry + itemList->firstVisibleEntry;
    itemIndex = itemList->entries[selectedIndex].itemId;
    card = datGetSkillCardRecord(itemIndex);
    if (targetMode == -2) {
        applied = 0;
        if (datCanPcSkillTakeEffect(1, 1, card->skillId, 1) == 0) {
            applied = 1;
            datApplyPcSkill(1, 1, card->skillId, 1);
        }
        for (slot = 0; slot < 3; slot++) {
            if (datGetPartyId(slot) != 0 &&
                K_FldEvent_IsCharNearHeroBeforeBtl(datGetPartyId(slot)) != 0 &&
                datCanPcSkillTakeEffect(1, datGetPartyId(slot), card->skillId, 1) == 0) {
                applied = 1;
                datApplyPcSkill(1, datGetPartyId(slot), card->skillId, 1);
            }
        }
    } else {
        applied = 0;
        if (targetMode == 0) {
            if (datCanPcSkillTakeEffect(1, 1, card->skillId, 1) == 0) {
                applied = 1;
                datApplyPcSkill(1, 1, card->skillId, 1);
            }
        } else {
            member = 0;
            for (targetSlot = 0; targetSlot < 3; targetSlot++) {
                if (datGetPartyId(targetSlot) != 0) {
                    member++;
                    if (targetMode == member) {
                        if (K_FldEvent_IsCharNearHeroBeforeBtl(datGetPartyId(targetSlot)) != 0 &&
                            datCanPcSkillTakeEffect(1, datGetPartyId(targetSlot), card->skillId, 1) == 0) {
                            applied = 1;
                            datApplyPcSkill(1, datGetPartyId(targetSlot), card->skillId, 1);
                        }
                        break;
                    }
                }
            }
        }
    }
    if (applied != 0) {
        if (itemList->entries[selectedIndex].value == 1) {
            s32 count;
            datSetItemCount(PC_HERO, itemIndex, 0);
            for (; selectedIndex < itemList->entryCount - 1; selectedIndex++) {
                CampEquipmentDetailEntry* entry = &itemList->entries[selectedIndex];
                *entry = entry[1];
            }
            itemList->entries[itemList->entryCount].itemId = -1;
            itemList->entries[itemList->entryCount].value = 0;
            count = itemList->entryCount - 1;
            itemList->entryCount = count;
            if (count == 0) {
                itemList->firstVisibleEntry = 0;
                itemList->selectedEntry = 0;
            } else if (itemList->selectedEntry >= count) {
                itemList->selectedEntry = count - 1;
                itemList->firstVisibleEntry = 0;
            } else if (count < 5) {
                itemList->firstVisibleEntry = 0;
            } else if (count - 5 < itemList->firstVisibleEntry) {
                itemList->firstVisibleEntry = count - 5;
            }
        } else {
            itemList->entries[selectedIndex].value--;
            datSetItemCount(PC_HERO, itemIndex, itemList->entries[selectedIndex].value);
        }
    }
    return applied;
}



/* Work of the "H_CampNewItem" task, the Item page: the Items, Equipment and Key Items tabs and the target list. */
typedef struct CampEquipmentPanelWork
{
    u32 state;                          /* +0x00 */
    s32 openFrame;                     /* +0x04 */
    HCdvd* cdvd;                        /* +0x08 */
    s32 partyIds[4];                   /* +0x0c */
    s32 visibleCount;                  /* +0x1c */
    s32 personaIndices[12];                 /* +0x20 */
    s32 listCount;                     /* +0x50 */
    s32 selectedSlot;                  /* +0x54 */
    s32 highlightedSlot;               /* +0x58 */
    u16 effectKind;
    u16 pad_5e;
    GsTransition title;                /* +0x60 */
    CampEquipmentDetailWork* itemList; /* +0xa4 */
    CampEquipmentWork* equipmentList; /* +0xa8 */ // Provisional name: dropping Alt is optional since the name is not wrong and the Alt may mean a second list that was never found
    CampEquipmentDetailWork* keyItemList; /* +0xac: the Key Items tab's list (key item ids 5001..5127 whose flag is set) */
    MaestroBlobNode* resources[3];      /* +0xb0 */
    u8* drawBuffer;                    /* +0xbc */
    CampMenuDrawItem* equipmentRecords;    /* +0xc0: Equipment tab draw records */
    CampMenuDrawItem* keyItemRecords;           /* +0xc4: Key Items tab draw records */
} CampEquipmentPanelWork;
typedef char CampEquipmentPanelWorkSizeCheck[(sizeof(CampEquipmentPanelWork) == 0xc8) ? 1 : -1];

/* 00141660 walks the generic draw buffer at byte stride 0x44. The hover
 * routines (00143a00, 00145350) read the same records' position pairs at +0x38. */
#define campEquipmentDrawItems(work) ((CampMenuDrawItem*)(work)->drawBuffer)

static inline CampEquipmentDetailEntry* campDetailEntry(CampEquipmentDetailWork* work, s32 index)
{
    return &work->entries[index];
}

static inline CampEquipmentEntry* campEquipmentEntry(CampEquipmentWork* work, s32 index)
{
    return &work->entries[index];
}






/* Canonical APIs recovered in Main/g_data.c and datPersona.c. */
extern void* datGetItemRecord(s16 itemId, s32* category);
extern const char* datGetItemName(s16 id, s16 rank);

extern s32 h_campGetEquipmentTypeIconIndex(u32 mask);
extern void h_campItemDrawItemList(CampPair position, f32 texture,
                                        CampEquipmentDetailWork* detail,
                                        s32 alpha);
/* Reordered ABI alias; W310 measured h_campItemOpenItemsTab nd274 -> nd0 and h_campItemMovePersonaTargetHighlight nd339 -> nd335 (canonical prototype nd274). */
extern void qsort(void* base, u32 count, u32 width,
                  int (*compare)(const void*, const void*));
/* measured: h_campBuildChangeEquipmentList nd 0 with opt_loop_invariants on (the work + outCount * 0x24 base is formed once); nd 278 without it. */
#pragma push
#pragma opt_loop_invariants on
/* Build the Change list of a party member's equipment slot (equipped piece first, then the wearable stock). */
// Provisional name: which screen builds this list (party-member equipment change: the party talk)
// FUN_0013C240
void h_campBuildChangeEquipmentList(CampEquipmentWork* work, s16 pcId, s16 equipmentType)
{
    u16 indices[300];
    s32 outCount;
    s32 count = 0;
    s32 scan = 0;
    s32 index;
    s32 selected;
    u32 categoryBit;
    s32 expectedType;
    s32 category;

    while (scan < 300) {
        if (datGetEquipmentId(PC_HERO, scan) != 0) {
            indices[count] = (u16)scan;
            count++;
        }
        scan++;
    }
    if (count > 1) {
        qsort(indices, count, 2, h_campCompareEquipmentIds);
    }

    outCount = 0;
    categoryBit = 0x20u << (pcId - 1);
    selected = datGetEquipmentIdx(pcId, equipmentType);
    work->entries[0].itemId = datGetEquipmentId(pcId, selected);
    work->entries[0].categoryMask = datGetEquipmentType(pcId, selected);
    work->entries[0].equipmentClass =
        (u8)datGetItemCategory((s16)work->entries[0].itemId);
    work->entries[0].effect = datGetEquipmentEffect(pcId, selected);
    work->entries[0].slotType = datGetEquipmentRank(pcId, selected);
    work->entries[0].sourceIndex = selected;
    switch (work->entries[0].equipmentClass) {
    case 0:
        work->entries[0].valueA = datGetEquipmentAttack(pcId, selected);
        work->entries[0].valueB = datGetEquipmentAccuracy(pcId, selected);
        break;
    case 1:
        work->entries[0].valueC = datGetEquipmentDefense(pcId, selected);
        break;
    case FCL_SHOP_CAT_FOOTWEAR:
        work->entries[0].valueD = datGetEquipmentEvasion(pcId, selected);
        break;
    case FCL_SHOP_CAT_ACCESSORY:
        break;
    }
    outCount++;

    index = 0;
    expectedType = equipmentType;
    while (index < count) {
        u32 categoryMask;

        if (datGetEquipmentId(PC_HERO, indices[index]) != 0) {
            categoryMask = datGetItemEquipMask((s16)datGetEquipmentId(PC_HERO, indices[index]));
            if ((categoryBit & categoryMask) != 0 &&
                datGetItemCategory((s16)datGetEquipmentId(PC_HERO, indices[index])) == expectedType &&
                indices[index] != datGetEquipmentIdx(PC_HERO, equipmentType)) {
                work->entries[outCount].itemId = datGetEquipmentId(PC_HERO, indices[index]);
                work->entries[outCount].categoryMask = datGetEquipmentType(PC_HERO, indices[index]);
                work->entries[outCount].equipmentClass = (u8)datGetItemCategory((s16)work->entries[outCount].itemId);
                work->entries[outCount].effect = datGetEquipmentEffect(PC_HERO, indices[index]);
                work->entries[outCount].slotType = datGetEquipmentRank(PC_HERO, indices[index]);
                work->entries[outCount].sourceIndex = indices[index];
                switch (work->entries[outCount].equipmentClass) {
                case 0:
                    work->entries[outCount].valueA = datGetEquipmentAttack(PC_HERO, indices[index]);
                    work->entries[outCount].valueB = datGetEquipmentAccuracy(PC_HERO, indices[index]);
                    break;
                case 1:
                    work->entries[outCount].valueC = datGetEquipmentDefense(PC_HERO, indices[index]);
                    break;
                case FCL_SHOP_CAT_FOOTWEAR:
                    work->entries[outCount].valueD = datGetEquipmentEvasion(PC_HERO, indices[index]);
                    break;
                case FCL_SHOP_CAT_ACCESSORY:
                    break;
                }
                outCount++;
            }
        }
        index++;
    }
    category = 0;
    while (category < CAMP_EQUIP_CATEGORY_COUNT) {
        work->categoryCounts[category] = 0;
        category++;
    }
    work->entryCount = outCount;
}
#pragma pop

#pragma push
/* opt_loop_invariants on: baseline nd15/object212/224 -> nd0/object212/224; retained W389. */
#pragma opt_loop_invariants on
/* Category index (lowest set bit of the type mask) of an equipment item. */
// Provisional name: the body returns the lowest set bit of the record's type mask, which the callers store as categoryMask: 'category index' is the lane's reading of that mask, and the function never ran
// FUN_0013c6a0
u32 h_campGetEquipmentCategoryIndex(s16 equipmentId)
{
    s32 category;
    void* resource;
    u32 mask;
    s32 bit;

    resource = datGetItemRecord(equipmentId, &category);
    switch (category) {
    case 0:
        mask = ((DatWeaponRecord*)resource)->type;
        break;
    case 1:
        mask = ((DatArmorRecord*)resource)->type;
        break;
    case 2:
        mask = ((DatFootwearRecord*)resource)->type;
        break;
    case 3:
        mask = ((DatAccessoryRecord*)resource)->type;
        break;
    default:
        return 0;
    }
    for (bit = 0; bit < 32; bit++) {
        if ((mask & (1 << bit)) != 0) {
            return bit;
        }
    }
    return 0;
}
#pragma opt_loop_invariants reset
#pragma pop
/* Keep the current output entry invariant during the slot/category scans. */
#pragma push
#pragma opt_lifetimes on
#pragma opt_loop_invariants on
/* Build the item discard screen list: the carried equipment records, then the hero's sorted stock. */
// Provisional name: page-state wording is the lane's reading of the body and its callers (Build the item discard screen list: the carried equipment records ...), never executed (the screen is not reached by any route)
// FUN_0013c780
void h_campBuildDiscardList(CampEquipmentWork* work)
{
    enum { STORAGE_OWNER = -1, STORAGE_SLOT_COUNT = 20, STORAGE_INDEX_FLAG = 0x1000 };
    u16 ownedIndices[300];
    s32 equipmentIndex;
    s32 recordCount;
    s32 ownedCount = 0;
    s32 sortedIndex;
    s32 category;

    for (equipmentIndex = 0; equipmentIndex < 300; equipmentIndex++) {
        if (datGetEquipmentId(PC_HERO, equipmentIndex) != 0) {
            ownedIndices[ownedCount++] = equipmentIndex;
        }
    }
    if (ownedCount > 1) {
        qsort(ownedIndices, ownedCount, sizeof(ownedIndices[0]), h_campCompareEquipmentIds);
    }
    recordCount = 0;
    for (equipmentIndex = 0; equipmentIndex < STORAGE_SLOT_COUNT; equipmentIndex++) {
        if (datGetEquipmentId(STORAGE_OWNER, equipmentIndex) != 0) {
            work->entries[recordCount].itemId = datGetEquipmentId(STORAGE_OWNER, equipmentIndex);
            work->entries[recordCount].categoryMask = h_campGetEquipmentCategoryIndex((s16)work->entries[recordCount].itemId);
            work->entries[recordCount].equipmentClass = datGetItemCategory((s16)work->entries[recordCount].itemId);
            work->entries[recordCount].effect = datGetEquipmentEffect(STORAGE_OWNER, equipmentIndex);
            work->entries[recordCount].slotType = datGetEquipmentRank(STORAGE_OWNER, equipmentIndex);
            work->entries[recordCount].sourceIndex = equipmentIndex + STORAGE_INDEX_FLAG;
            work->entries[recordCount].ownedFlag = 1;
            work->entries[recordCount].availableFlag = 1;
            switch (work->entries[recordCount].equipmentClass) {
            case 0:
                work->entries[recordCount].valueA = datGetEquipmentAttack(STORAGE_OWNER, equipmentIndex);
                work->entries[recordCount].valueB = datGetEquipmentAccuracy(STORAGE_OWNER, equipmentIndex);
                break;
            case 1:
                work->entries[recordCount].valueC = datGetEquipmentDefense(STORAGE_OWNER, equipmentIndex);
                break;
            case FCL_SHOP_CAT_FOOTWEAR:
                work->entries[recordCount].valueD = datGetEquipmentEvasion(STORAGE_OWNER, equipmentIndex);
                break;
            case FCL_SHOP_CAT_ACCESSORY:
                break;
            }
            recordCount++;
        }
    }
    work->categoryCounts[0] = recordCount;
    for (sortedIndex = 0; sortedIndex < ownedCount; sortedIndex++) {
        if (datGetEquipmentId(PC_HERO, ownedIndices[sortedIndex]) != 0) {
            work->entries[recordCount].itemId = datGetEquipmentId(PC_HERO, ownedIndices[sortedIndex]);
            for (category = 0; category < CAMP_EQUIP_CATEGORY_COUNT; category++) {
                if ((datGetEquipmentType(PC_HERO, ownedIndices[sortedIndex]) & (1u << category)) != 0) {
                    work->entries[recordCount].categoryMask = category;
                    break;
                }
            }
            work->entries[recordCount].equipmentClass = datGetItemCategory((s16)work->entries[recordCount].itemId);
            work->entries[recordCount].effect = datGetEquipmentEffect(PC_HERO, ownedIndices[sortedIndex]);
            work->entries[recordCount].slotType = datGetEquipmentRank(PC_HERO, ownedIndices[sortedIndex]);
            work->entries[recordCount].sourceIndex = ownedIndices[sortedIndex];
            work->entries[recordCount].ownedFlag = 0;
            if (ownedIndices[sortedIndex] == datGetEquipmentIdx(PC_HERO, EQUIPMENT_TYPE_WEAPON) ||
                ownedIndices[sortedIndex] == datGetEquipmentIdx(PC_HERO, EQUIPMENT_TYPE_ARMOR) ||
                ownedIndices[sortedIndex] == datGetEquipmentIdx(PC_HERO, EQUIPMENT_TYPE_BOOTS) ||
                ownedIndices[sortedIndex] == datGetEquipmentIdx(PC_HERO, EQUIPMENT_TYPE_ACCESSORY)) {
                work->entries[recordCount].availableFlag = 0;
            } else {
                work->entries[recordCount].availableFlag = 1;
            }
            switch (work->entries[recordCount].equipmentClass) {
            case 0:
                work->entries[recordCount].valueA = datGetEquipmentAttack(PC_HERO, ownedIndices[sortedIndex]);
                work->entries[recordCount].valueB = datGetEquipmentAccuracy(PC_HERO, ownedIndices[sortedIndex]);
                break;
            case 1:
                work->entries[recordCount].valueC = datGetEquipmentDefense(PC_HERO, ownedIndices[sortedIndex]);
                break;
            case FCL_SHOP_CAT_FOOTWEAR:
                work->entries[recordCount].valueD = datGetEquipmentEvasion(PC_HERO, ownedIndices[sortedIndex]);
                break;
            case FCL_SHOP_CAT_ACCESSORY:
                break;
            }
            recordCount++;
        }
    }
    for (category = 0; category < CAMP_EQUIP_CATEGORY_COUNT; category++) {
        work->categoryCounts[category] = 0;
    }
    work->entryCount = recordCount;
}
#pragma pop

#pragma push
/* The output-record base is loop-invariant during the category scan.
 * Scope loop invariants (nd 293 -> 0) and lifetimes (nd 6 -> 0). */
#pragma opt_lifetimes on
#pragma opt_loop_invariants on
/* Build the sorted list of the hero's owned equipment (up to 300 slots, ordered by h_campCompareEquipmentIds) with
 * each piece's id, rank, type, effect, attack, accuracy, defense and evasion. */
// FUN_0013cc90
void h_campBuildEquipmentList(CampEquipmentWork* work)
{
    u16 ownedIndices[300];
    s32 equipmentIndex;
    s32 recordCount;
    s32 ownedCount = 0;
    s32 sortedIndex;
    s32 category;

    for (equipmentIndex = 0; equipmentIndex < 300; equipmentIndex++) {
        if (datGetEquipmentId(PC_HERO, equipmentIndex) != 0) {
            ownedIndices[ownedCount++] = equipmentIndex;
        }
    }
    if (ownedCount > 1) {
        qsort(ownedIndices, ownedCount, sizeof(ownedIndices[0]), h_campCompareEquipmentIds);
    }
    recordCount = 0;
    for (sortedIndex = 0; sortedIndex < ownedCount; sortedIndex++) {
        if (datGetEquipmentId(PC_HERO, ownedIndices[sortedIndex]) != 0) {
            work->entries[recordCount].itemId = datGetEquipmentId(PC_HERO, ownedIndices[sortedIndex]);
            for (category = 0; category < CAMP_EQUIP_CATEGORY_COUNT; category++) {
                if ((datGetEquipmentType(PC_HERO, ownedIndices[sortedIndex]) & (1u << category)) != 0) {
                    work->entries[recordCount].categoryMask = category;
                    break;
                }
            }
            work->entries[recordCount].equipmentClass = datGetItemCategory((s16)work->entries[recordCount].itemId);
            work->entries[recordCount].effect = datGetEquipmentEffect(PC_HERO, ownedIndices[sortedIndex]);
            work->entries[recordCount].slotType = datGetEquipmentRank(PC_HERO, ownedIndices[sortedIndex]);
            work->entries[recordCount].sourceIndex = ownedIndices[sortedIndex];
            switch (work->entries[recordCount].equipmentClass) {
            case 0:
                work->entries[recordCount].valueA = datGetEquipmentAttack(PC_HERO, ownedIndices[sortedIndex]);
                work->entries[recordCount].valueB = datGetEquipmentAccuracy(PC_HERO, ownedIndices[sortedIndex]);
                break;
            case 1:
                work->entries[recordCount].valueC = datGetEquipmentDefense(PC_HERO, ownedIndices[sortedIndex]);
                break;
            case FCL_SHOP_CAT_FOOTWEAR:
                work->entries[recordCount].valueD = datGetEquipmentEvasion(PC_HERO, ownedIndices[sortedIndex]);
                break;
            case FCL_SHOP_CAT_ACCESSORY:
                break;
            }
            recordCount++;
        }
    }
    for (category = 0; category < CAMP_EQUIP_CATEGORY_COUNT; category++) {
        work->categoryCounts[category] = 0;
    }
    work->entryCount = recordCount;
}
#pragma pop

/* measured: h_campBuildEquippedList nd 284 -> 0 with opt_loop_invariants on (the work + recordCount * 0x24 base is formed once). */
#pragma push
#pragma opt_loop_invariants on
/* Build the list of a member's equipped pieces grouped by category for the equipment swap screen. */
// Provisional name: page-state wording is the lane's reading of the body and its callers (Build the list of a member's equipped pieces grouped by category for ...), never executed (the screen is not reached by any route)
// FUN_0013cf80
void h_campBuildEquippedList(u32 pcId, CampEquipmentWork* work)
{
    s32 equipmentType;
    s32 recordCount = 0;
    s32 category;
    u32 categoryBit;

    for (category = 0; category < CAMP_EQUIP_CATEGORY_COUNT; category++) {
        work->categoryCounts[category] = recordCount;
        categoryBit = 1u << category;
        for (equipmentType = 0; equipmentType < 4; equipmentType++) {
            if ((datGetEquipmentType(pcId, equipmentType) & categoryBit) != 0) {
                work->entries[recordCount].itemId = datGetEquipmentId(pcId, equipmentType);
                work->entries[recordCount].categoryMask = category;
                work->entries[recordCount].equipmentClass =
                    (u8)datGetItemCategory((s16)work->entries[recordCount].itemId);
                work->entries[recordCount].effect = datGetEquipmentEffect(pcId, equipmentType);
                work->entries[recordCount].slotType = datGetEquipmentRank(pcId, equipmentType);
                work->entries[recordCount].sourceIndex = equipmentType;
                switch (work->entries[recordCount].equipmentClass) {
                case 0:
                    work->entries[recordCount].valueA = datGetEquipmentAttack(pcId, equipmentType);
                    work->entries[recordCount].valueB = datGetEquipmentAccuracy(pcId, equipmentType);
                    break;
                case 1:
                    work->entries[recordCount].valueC = datGetEquipmentDefense(pcId, equipmentType);
                    break;
                case FCL_SHOP_CAT_FOOTWEAR:
                    work->entries[recordCount].valueD = datGetEquipmentEvasion(pcId, equipmentType);
                    break;
                case FCL_SHOP_CAT_ACCESSORY:
                    break;
                default:
                    break;
                }
                recordCount++;
            }
        }
    }
    work->entryCount = recordCount;
}
#pragma pop

/* Equipment list page for the primary party member: the same five-row layout as the alternate list below, with
 * the plain text font and the help line at the unscaled origin. */
// Provisional name: page-state wording is the lane's reading of the body and its callers (Draw one equipment list of the equipment swap screen (five rows ...), never executed (the screen is not reached by any route)
// FUN_0013D1A0
void h_campTradeDrawEquipmentRows(CampPair position, f32 depth, CampEquipmentWork* work, s32 alpha)
{
    /* The row pitch is written out at each use. Retail forms its own temporaries from that: it keeps row * 26 for
     * the row, and recomputes it where it saves the digit line of the second value (0013d900 and 0013e1d0). */
    char text[256];
    s32 row;
    s32 scrollRange;
    s32 thumb;
    s32 frame;
    s32 textX;
    s32 helpY;
    s32 helpX;
    u32 inverseAlpha;
    u32 color;
    f32 originY;
    f32 frameY;
    f32 frameX;
    f32 textY;
    f32 iconY;
    f32 iconX;
    f32 digitsY;
    f32 hundredsX;
    f32 tensX;
    f32 onesX;
    f32 secondIconX;
    f32 secondHundredsX;
    f32 secondTensX;
    f32 secondOnesX;
    /* The sprite emitters ignore their first argument; retail forwards inherited s5 at 0013e7e0. */
    MaestroRenderNode* inheritedParent;

    inverseAlpha = 0xff - alpha;
    if (work->entryCount != 0) {
        campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0x19, 2.0f + position.x,
                      position.y + 6.0f + (f32)(work->selectedEntry * 26), alpha, depth);
        campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0x18, 496.0f + position.x,
                      position.y + 6.0f + (f32)(work->selectedEntry * 26), alpha, depth);
    }
    campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0x1a, 511.0f + position.x, 6.0f + position.y, alpha, depth);
    scrollRange = work->entryCount - 5;
    if (scrollRange > 0) {
        thumb = (work->firstVisibleEntry * 89) / scrollRange;
    } else {
        thumb = 0;
    }
    originY = position.y;
    campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0x20, 511.0f + position.x, 4.0f + ((6.0f + position.y) + (f32)thumb), alpha, depth);
    row = 0;
    frameY = 2.0f + originY;
    frameX = 15.0f + position.x;
    color = inverseAlpha | 0xffffff00u;
    textY = 11.0f + (f32)(s32)originY;
    textX = 55.0f + (f32)(s32)position.x;
    iconY = 9.0f + originY;
    iconX = 288.0f + position.x;
    digitsY = 16.0f + originY;
    hundredsX = 325.0f + position.x;
    tensX = 341.0f + position.x;
    onesX = 357.0f + position.x;
    secondIconX = 404.0f + position.x;
    secondHundredsX = 441.0f + position.x;
    secondTensX = 457.0f + position.x;
    secondOnesX = 473.0f + position.x;
    helpY = 200.0f + originY;
    helpX = 10.0f + position.x;

    for (; row < 5; row++) {
        s32 entry = row + work->firstVisibleEntry;
        if (entry >= work->entryCount) {
            break;
        }
        if (row == work->selectedEntry) {
            CampEquipmentEntry* item;
            s32 slotType;
            u16 itemId;
            frame = 9;
            switch (campEquipmentEntry(work, entry)->categoryMask) {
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
                frame = 28;
                break;
            }
            campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_ICON01], frame + 1, frameX,
                          (frameY + (f32)(row * 26)) - 1.0f, alpha, depth);
            item = campEquipmentEntry(work, work->firstVisibleEntry + row);
            itemId = item->itemId;
            slotType = item->slotType;
            sprintf(text, "%s", datGetItemName(itemId, slotType));
            frFontDrawText(textX, 1.0f + (1.0f + (textY + (f32)(row * 26))), depth,
                                 color, 6, 1, text, FRFONT_ALIGN_MIDDLE, 0);
            switch (campEquipmentEntry(work, work->firstVisibleEntry + row)->equipmentClass) {
            case 0: {
                s32 value;
                s32 hundreds;
                s32 secondValue;
                s32 secondHundreds;
                campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0x2f, iconX,
                              iconY + (f32)(row * 26), alpha, depth);
                value = campEquipmentEntry(work, work->firstVisibleEntry + row)->valueA;
                hundreds = 0;
                if (value >= 100) {
                    hundreds = 1;
                    campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(1), value / 100 + 0xb,
                                  hundredsX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                    value %= 100;
                }
                if (hundreds || value >= 10) {
                    campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(1), value / 10 + 0xb,
                                  tensX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                }
                campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(1), value % 10 + 0xb,
                              onesX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0x35, secondIconX,
                              iconY + (f32)(row * 26), alpha, depth);
                secondValue = campEquipmentEntry(work, work->firstVisibleEntry + row)->valueB;
                secondHundreds = 0;
                if (secondValue >= 100) {
                    secondHundreds = 1;
                    campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(1), secondValue / 100 + 0xb,
                                  secondHundredsX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                    secondValue %= 100;
                }
                if (secondHundreds || secondValue >= 10) {
                    campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(1), secondValue / 10 + 0xb,
                                  secondTensX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                }
                campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(1), secondValue % 10 + 0xb,
                              secondOnesX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                break;
            }
            case 1: {
                s32 value;
                s32 hundreds;
                campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0x31, iconX,
                              iconY + (f32)(row * 26), alpha, depth);
                value = campEquipmentEntry(work, work->firstVisibleEntry + row)->valueC;
                hundreds = 0;
                if (value >= 100) {
                    hundreds = 1;
                    campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(1), value / 100 + 0xb,
                                  hundredsX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                    value %= 100;
                }
                if (hundreds || value >= 10) {
                    campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(1), value / 10 + 0xb,
                                  tensX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                }
                campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(1), value % 10 + 0xb,
                              onesX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                break;
            }
            case FCL_SHOP_CAT_FOOTWEAR: {
                s32 value;
                s32 hundreds;
                campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0x33, iconX,
                              iconY + (f32)(row * 26), alpha, depth);
                value = campEquipmentEntry(work, work->firstVisibleEntry + row)->valueD;
                hundreds = 0;
                if (value >= 100) {
                    hundreds = 1;
                    campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(1), value / 100 + 0xb,
                                  hundredsX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                    value %= 100;
                }
                if (hundreds || value >= 10) {
                    campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(1), value / 10 + 0xb,
                                  tensX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                }
                campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(1), value % 10 + 0xb,
                              onesX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                break;
            }
            case FCL_SHOP_CAT_ACCESSORY:
                break;
            }
            {
                s32 effect;
                u16 itemId;
                item = campEquipmentEntry(work, work->firstVisibleEntry + row);
                effect = item->effect;
                itemId = item->itemId;
                nmHelpMessageDraw(helpX, helpY, depth, color, 1, 10, NM_HELP_ITEM_WITH_EFFECT,
                             itemId | ((effect << 16) & 0xffff0000u));
            }
        } else {
            CampEquipmentEntry* item;
            s32 slotType;
            u16 itemId;
            frame = 9;
            switch (campEquipmentEntry(work, entry)->categoryMask) {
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
            campD8DrawSpriteTinted(inheritedParent, gCampResources[CAMP_RES_ICON01], frame - 1, frameX,
                          (frameY + (f32)(row * 26)) - 1.0f, alpha, 0x20, 0x43, 0x78, depth);
            item = campEquipmentEntry(work, work->firstVisibleEntry + row);
            itemId = item->itemId;
            slotType = item->slotType;
            sprintf(text, "%s", datGetItemName(itemId, slotType));
            frFontDrawText(textX, 1.0f + (textY + (f32)(row * 26)), depth,
                                 color, 10, 1, text, FRFONT_ALIGN_MIDDLE, 0);
            switch (campEquipmentEntry(work, work->firstVisibleEntry + row)->equipmentClass) {
            case 0: {
                s32 value;
                s32 hundreds;
                s32 secondValue;
                s32 secondHundreds;
                campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0x2e, iconX,
                              iconY + (f32)(row * 26), alpha, depth);
                value = campEquipmentEntry(work, work->firstVisibleEntry + row)->valueA;
                hundreds = 0;
                if (value >= 100) {
                    hundreds = 1;
                    campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), value / 100 + 0xb,
                                  hundredsX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                    value %= 100;
                }
                if (hundreds || value >= 10) {
                    campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), value / 10 + 0xb,
                                  tensX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                }
                campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), value % 10 + 0xb,
                              onesX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0x34, secondIconX,
                              iconY + (f32)(row * 26), alpha, depth);
                secondValue = campEquipmentEntry(work, work->firstVisibleEntry + row)->valueB;
                secondHundreds = 0;
                if (secondValue >= 100) {
                    secondHundreds = 1;
                    campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), secondValue / 100 + 0xb,
                                  secondHundredsX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                    secondValue %= 100;
                }
                if (secondHundreds || secondValue >= 10) {
                    campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), secondValue / 10 + 0xb,
                                  secondTensX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                }
                campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), secondValue % 10 + 0xb,
                              secondOnesX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                break;
            }
            case 1: {
                s32 value;
                s32 hundreds;
                campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0x30, iconX,
                              iconY + (f32)(row * 26), alpha, depth);
                value = campEquipmentEntry(work, work->firstVisibleEntry + row)->valueC;
                hundreds = 0;
                if (value >= 100) {
                    hundreds = 1;
                    campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), value / 100 + 0xb,
                                  hundredsX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                    value %= 100;
                }
                if (hundreds || value >= 10) {
                    campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), value / 10 + 0xb,
                                  tensX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                }
                campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), value % 10 + 0xb,
                              onesX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                break;
            }
            case FCL_SHOP_CAT_FOOTWEAR: {
                s32 value;
                s32 hundreds;
                campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0x32, iconX,
                              iconY + (f32)(row * 26), alpha, depth);
                value = campEquipmentEntry(work, work->firstVisibleEntry + row)->valueD;
                hundreds = 0;
                if (value >= 100) {
                    hundreds = 1;
                    campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), value / 100 + 0xb,
                                  hundredsX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                    value %= 100;
                }
                if (hundreds || value >= 10) {
                    campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), value / 10 + 0xb,
                                  tensX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                }
                campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), value % 10 + 0xb,
                              onesX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                break;
            }
            case FCL_SHOP_CAT_ACCESSORY:
                break;
            }
        }
    }
}

/* Equipment list page: the five visible rows with their category icons, names and stat digits. */
// FUN_0013E710
void h_campItemDrawEquipmentList(CampPair position, f32 depth, CampEquipmentWork* work, s32 alpha)
{
    /* The row pitch is written out at each use. Retail forms its own temporaries from that: it keeps row * 26 for
     * the row, and recomputes it where it saves the digit line of the second value (0013ee8c and 0013f75c). */
    char text[256];
    s32 row;
    s32 scrollRange;
    s32 thumb;
    s32 frame;
    s32 textX;
    s32 helpY;
    s32 helpX;
    u32 inverseAlpha;
    u32 color;
    f32 originY;
    f32 frameY;
    f32 frameX;
    f32 textY;
    f32 iconY;
    f32 iconX;
    f32 digitsY;
    f32 hundredsX;
    f32 tensX;
    f32 onesX;
    f32 secondIconX;
    f32 secondHundredsX;
    f32 secondTensX;
    f32 secondOnesX;
    /* The sprite emitters ignore their first argument; retail forwards inherited s5 at 0013e7e0. */
    MaestroRenderNode* inheritedParent;

    inverseAlpha = 0xff - alpha;
    if (work->entryCount != 0) {
        campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0x19, 2.0f + position.x,
                      position.y + 6.0f + (f32)(work->selectedEntry * 26), alpha, depth);
        campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0x18, 496.0f + position.x,
                      position.y + 6.0f + (f32)(work->selectedEntry * 26), alpha, depth);
    }
    campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0x1a, 511.0f + position.x, 6.0f + position.y, alpha, depth);
    scrollRange = work->entryCount - 5;
    if (scrollRange > 0) {
        thumb = (work->firstVisibleEntry * 89) / scrollRange;
    } else {
        thumb = 0;
    }
    originY = position.y;
    campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0x20, 511.0f + position.x, 4.0f + ((6.0f + position.y) + (f32)thumb), alpha, depth);
    row = 0;
    frameY = 2.0f + originY;
    frameX = 15.0f + position.x;
    color = inverseAlpha | 0xffffff00u;
    textY = 11.0f + (f32)(s32)originY;
    textX = 55.0f + (f32)(s32)position.x;
    iconY = 9.0f + originY;
    iconX = 288.0f + position.x;
    digitsY = 16.0f + originY;
    hundredsX = 325.0f + position.x;
    tensX = 341.0f + position.x;
    onesX = 357.0f + position.x;
    secondIconX = 404.0f + position.x;
    secondHundredsX = 441.0f + position.x;
    secondTensX = 457.0f + position.x;
    secondOnesX = 473.0f + position.x;
    helpY = (200.0f + originY) - 40.0f;
    helpX = 14.0f + (10.0f + position.x);

    for (; row < 5; row++) {
        s32 entry = row + work->firstVisibleEntry;
        if (entry >= work->entryCount) {
            break;
        }
        if (row == work->selectedEntry) {
            CampEquipmentEntry* item;
            s32 slotType;
            u16 itemId;
            frame = 9;
            switch (campEquipmentEntry(work, entry)->categoryMask) {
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
                frame = 28;
                break;
            }
            campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_ICON01], frame + 1, frameX,
                          (frameY + (f32)(row * 26)) - 1.0f, alpha, depth);
            item = campEquipmentEntry(work, work->firstVisibleEntry + row);
            itemId = item->itemId;
            slotType = item->slotType;
            sprintf(text, "%s", datGetItemName(itemId, slotType));
            frFontDrawTextWidthScaled(textX, 1.0f + (1.0f + (textY + (f32)(row * 26))), depth,
                                 color, 6, 1, text, FRFONT_ALIGN_MIDDLE, 0x78);
            switch (campEquipmentEntry(work, work->firstVisibleEntry + row)->equipmentClass) {
            case 0: {
                s32 value;
                s32 hundreds;
                s32 secondValue;
                s32 secondHundreds;
                campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0x2f, iconX,
                              iconY + (f32)(row * 26), alpha, depth);
                value = campEquipmentEntry(work, work->firstVisibleEntry + row)->valueA;
                hundreds = 0;
                if (value >= 100) {
                    hundreds = 1;
                    campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(1), value / 100 + 0xb,
                                  hundredsX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                    value %= 100;
                }
                if (hundreds || value >= 10) {
                    campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(1), value / 10 + 0xb,
                                  tensX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                }
                campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(1), value % 10 + 0xb,
                              onesX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0x35, secondIconX,
                              iconY + (f32)(row * 26), alpha, depth);
                secondValue = campEquipmentEntry(work, work->firstVisibleEntry + row)->valueB;
                secondHundreds = 0;
                if (secondValue >= 100) {
                    secondHundreds = 1;
                    campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(1), secondValue / 100 + 0xb,
                                  secondHundredsX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                    secondValue %= 100;
                }
                if (secondHundreds || secondValue >= 10) {
                    campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(1), secondValue / 10 + 0xb,
                                  secondTensX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                }
                campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(1), secondValue % 10 + 0xb,
                              secondOnesX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                break;
            }
            case 1: {
                s32 value;
                s32 hundreds;
                campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0x31, iconX,
                              iconY + (f32)(row * 26), alpha, depth);
                value = campEquipmentEntry(work, work->firstVisibleEntry + row)->valueC;
                hundreds = 0;
                if (value >= 100) {
                    hundreds = 1;
                    campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(1), value / 100 + 0xb,
                                  hundredsX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                    value %= 100;
                }
                if (hundreds || value >= 10) {
                    campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(1), value / 10 + 0xb,
                                  tensX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                }
                campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(1), value % 10 + 0xb,
                              onesX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                break;
            }
            case FCL_SHOP_CAT_FOOTWEAR: {
                s32 value;
                s32 hundreds;
                campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0x33, iconX,
                              iconY + (f32)(row * 26), alpha, depth);
                value = campEquipmentEntry(work, work->firstVisibleEntry + row)->valueD;
                hundreds = 0;
                if (value >= 100) {
                    hundreds = 1;
                    campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(1), value / 100 + 0xb,
                                  hundredsX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                    value %= 100;
                }
                if (hundreds || value >= 10) {
                    campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(1), value / 10 + 0xb,
                                  tensX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                }
                campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(1), value % 10 + 0xb,
                              onesX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                break;
            }
            case FCL_SHOP_CAT_ACCESSORY:
                break;
            }
            {
                s32 effect;
                u16 itemId;
                item = campEquipmentEntry(work, work->firstVisibleEntry + row);
                effect = item->effect;
                itemId = item->itemId;
                nmHelpMessageDraw(helpX, helpY, depth, color, 1, 10, NM_HELP_ITEM_WITH_EFFECT,
                             itemId | ((effect << 16) & 0xffff0000u));
            }
        } else {
            CampEquipmentEntry* item;
            s32 slotType;
            u16 itemId;
            frame = 9;
            switch (campEquipmentEntry(work, entry)->categoryMask) {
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
            campD8DrawSpriteTinted(inheritedParent, gCampResources[CAMP_RES_ICON01], frame - 1, frameX,
                          (frameY + (f32)(row * 26)) - 1.0f, alpha, 0x20, 0x43, 0x78, depth);
            item = campEquipmentEntry(work, work->firstVisibleEntry + row);
            itemId = item->itemId;
            slotType = item->slotType;
            sprintf(text, "%s", datGetItemName(itemId, slotType));
            frFontDrawTextWidthScaled(textX, 1.0f + (textY + (f32)(row * 26)), depth,
                                 color, 10, 1, text, FRFONT_ALIGN_MIDDLE, 0x78);
            switch (campEquipmentEntry(work, work->firstVisibleEntry + row)->equipmentClass) {
            case 0: {
                s32 value;
                s32 hundreds;
                s32 secondValue;
                s32 secondHundreds;
                campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0x2e, iconX,
                              iconY + (f32)(row * 26), alpha, depth);
                value = campEquipmentEntry(work, work->firstVisibleEntry + row)->valueA;
                hundreds = 0;
                if (value >= 100) {
                    hundreds = 1;
                    campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), value / 100 + 0xb,
                                  hundredsX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                    value %= 100;
                }
                if (hundreds || value >= 10) {
                    campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), value / 10 + 0xb,
                                  tensX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                }
                campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), value % 10 + 0xb,
                              onesX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0x34, secondIconX,
                              iconY + (f32)(row * 26), alpha, depth);
                secondValue = campEquipmentEntry(work, work->firstVisibleEntry + row)->valueB;
                secondHundreds = 0;
                if (secondValue >= 100) {
                    secondHundreds = 1;
                    campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), secondValue / 100 + 0xb,
                                  secondHundredsX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                    secondValue %= 100;
                }
                if (secondHundreds || secondValue >= 10) {
                    campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), secondValue / 10 + 0xb,
                                  secondTensX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                }
                campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), secondValue % 10 + 0xb,
                              secondOnesX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                break;
            }
            case 1: {
                s32 value;
                s32 hundreds;
                campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0x30, iconX,
                              iconY + (f32)(row * 26), alpha, depth);
                value = campEquipmentEntry(work, work->firstVisibleEntry + row)->valueC;
                hundreds = 0;
                if (value >= 100) {
                    hundreds = 1;
                    campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), value / 100 + 0xb,
                                  hundredsX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                    value %= 100;
                }
                if (hundreds || value >= 10) {
                    campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), value / 10 + 0xb,
                                  tensX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                }
                campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), value % 10 + 0xb,
                              onesX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                break;
            }
            case FCL_SHOP_CAT_FOOTWEAR: {
                s32 value;
                s32 hundreds;
                campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0x32, iconX,
                              iconY + (f32)(row * 26), alpha, depth);
                value = campEquipmentEntry(work, work->firstVisibleEntry + row)->valueD;
                hundreds = 0;
                if (value >= 100) {
                    hundreds = 1;
                    campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), value / 100 + 0xb,
                                  hundredsX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                    value %= 100;
                }
                if (hundreds || value >= 10) {
                    campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), value / 10 + 0xb,
                                  tensX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                }
                campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), value % 10 + 0xb,
                              onesX, (digitsY + (f32)(row * 26)) - 3.0f, alpha, depth);
                break;
            }
            case FCL_SHOP_CAT_ACCESSORY:
                break;
            }
        }
    }
}



/* Equipment detail preview: the selected entry's frame, name and stat digits. */
// Provisional name: page-state wording is the lane's reading of the body and its callers (Draw the detail panel (selected piece) of the equipment swap screen), never executed (the screen is not reached by any route)
// FUN_0013FCA0
void h_campTradeDrawEquipmentDetail(CampPair position, f32 depth, CampEquipmentWork* work, s32 alpha)
{
    /* position.y is written out at each use: retail keeps the icon and digit lines of the two-value class in
     * saved registers and reloads position.y where it forms the digit line (001400f8). */
    char text[256];
    s32 cursor;
    s32 frame;
    s32 slotType;
    u16 itemId;
    u32 inverseAlpha;
    const CampEquipmentEntry* entry;
    /* Retail forwards inherited s0 at 0013fe60; the emitter ignores this argument. */
    MaestroRenderNode* inheritedParent;

    inverseAlpha = 0xff - alpha;
    cursor = work->selectedEntry;
    frame = 9;
    switch (work->entries[work->firstVisibleEntry + cursor].categoryMask) {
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
    campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_ICON01], frame + 1, 15.0f + position.x,
                  (2.0f + position.y) - 1.0f, alpha, depth);
    itemId = work->entries[work->firstVisibleEntry + cursor].itemId;
    slotType = work->entries[work->firstVisibleEntry + cursor].slotType;
    sprintf(text, "%s", datGetItemName(itemId, slotType));
    frFontDrawText(55.0f + (f32)(s32)position.x, 1.0f + (11.0f + (f32)(s32)position.y), depth,
                 inverseAlpha | 0xffffff00u, 10, 1, text, FRFONT_ALIGN_MIDDLE, 0);
    switch (work->entries[work->firstVisibleEntry + cursor].equipmentClass) {
    case 0: {
        s32 value;
        s32 hundreds;
        s32 secondValue;
        s32 secondHundreds;
        campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0x2e, 288.0f + position.x,
                      9.0f + position.y, alpha, depth);
        value = work->entries[work->firstVisibleEntry + cursor].valueA;
        hundreds = 0;
        if (value >= 100) {
            hundreds = 1;
            campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), value / 100 + 0xb,
                          325.0f + position.x, (16.0f + position.y) - 3.0f, alpha, depth);
            value %= 100;
        }
        if (hundreds || value >= 10) {
            campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), value / 10 + 0xb,
                          341.0f + position.x, (16.0f + position.y) - 3.0f, alpha, depth);
        }
        campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), value % 10 + 0xb,
                      357.0f + position.x, (16.0f + position.y) - 3.0f, alpha, depth);
        campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0x34, 404.0f + position.x,
                      9.0f + position.y, alpha, depth);
        secondValue = work->entries[work->firstVisibleEntry + cursor].valueB;
        secondHundreds = 0;
        if (secondValue >= 100) {
            secondHundreds = 1;
            campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), secondValue / 100 + 0xb,
                          441.0f + position.x, (16.0f + position.y) - 3.0f, alpha, depth);
            secondValue %= 100;
        }
        if (secondHundreds || secondValue >= 10) {
            campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), secondValue / 10 + 0xb,
                          457.0f + position.x, (16.0f + position.y) - 3.0f, alpha, depth);
        }
        campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), secondValue % 10 + 0xb,
                      473.0f + position.x, (16.0f + position.y) - 3.0f, alpha, depth);
        return;
    }
    case 1: {
        s32 value;
        s32 hundreds;
        campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0x30, 288.0f + position.x,
                      9.0f + position.y, alpha, depth);
        value = work->entries[work->firstVisibleEntry + cursor].valueC;
        hundreds = 0;
        if (value >= 100) {
            hundreds = 1;
            campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), value / 100 + 0xb,
                          325.0f + position.x, (16.0f + position.y) - 3.0f, alpha, depth);
            value %= 100;
        }
        if (hundreds || value >= 10) {
            campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), value / 10 + 0xb,
                          341.0f + position.x, (16.0f + position.y) - 3.0f, alpha, depth);
        }
        campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), value % 10 + 0xb,
                      357.0f + position.x, (16.0f + position.y) - 3.0f, alpha, depth);
        return;
    }
    case FCL_SHOP_CAT_FOOTWEAR: {
        s32 value;
        s32 hundreds;
        campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0x32, 288.0f + position.x,
                      9.0f + position.y, alpha, depth);
        value = work->entries[work->firstVisibleEntry + cursor].valueD;
        hundreds = 0;
        if (value >= 100) {
            hundreds = 1;
            campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), value / 100 + 0xb,
                          325.0f + position.x, (16.0f + position.y) - 3.0f, alpha, depth);
            value %= 100;
        }
        if (hundreds || value >= 10) {
            campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), value / 10 + 0xb,
                          341.0f + position.x, (16.0f + position.y) - 3.0f, alpha, depth);
        }
        campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), value % 10 + 0xb,
                      357.0f + position.x, (16.0f + position.y) - 3.0f, alpha, depth);
        break;
    }
    case FCL_SHOP_CAT_ACCESSORY:
        return;
    }
}



/* Draw up to five item names and stock counts from firstVisibleEntry at 26-pixel intervals. Position the scrollbar
 * from the list offset and show help for the selected visible row. */
// FUN_001406d0
void h_campItemDrawItemList(CampPair position, f32 texture,
                  CampEquipmentDetailWork* detail, s32 alpha)
{
  void* parent;
  u32 packedValue;
  u32 inverseAlpha;
  const char* textValue;
  void* digitResource;
  s32 value;
  int entryIndex;
  int variant;
  int textX;
  int valueY;
  int valueX;
  float rowBaseY;
  float panelBase;
  float textBaseY;
  float panelY;
  float tensX;
  float panelX;
  float originY;
  float digitY;
  char textBuffer[256];

  inverseAlpha = 0xffU - alpha;
  if (detail->entryCount != 0) {
    campD8DrawSprite(parent, gCampScreenSprites[0], 0x17,
                    position.x + 2.0f, position.y + 6.0f +
                        (float)(detail->selectedEntry * 0x1a),
                    (u8)alpha,
                    texture);
    campD8DrawSprite(parent, gCampScreenSprites[0], 0x16,
                    position.x + 317.0f, position.y + 6.0f +
                        (float)(detail->selectedEntry * 0x1a),
                    (u8)alpha,
                    texture);
  }
  campD8DrawSprite(parent, gCampScreenSprites[0], 0x1a,
                   position.x + 331.0f, position.y + 6.0f,
                   (u8)alpha, texture);
  entryIndex = detail->entryCount + -5;
  if (entryIndex > 0) {
    entryIndex = (detail->firstVisibleEntry * 0x59) / entryIndex;
  }
  else {
    entryIndex = 0;
  }
  campD8DrawSprite(parent, gCampScreenSprites[0], 0x20, position.x + 331.0f,
                 position.y + 10.0f + (float)entryIndex,
                 (u32)alpha, texture);
  entryIndex = 0;
  originY = position.y;
  rowBaseY = originY + 2.0f;
  panelBase = position.x + 15.0f;
  packedValue = inverseAlpha | 0xffffff00;
  textBaseY = (float)(int)originY + 11.0f;
  textX = (int)((float)(int)position.x + 55.0f);
  panelY = originY + 16.0f;
  tensX = position.x + 277.0f;
  panelX = position.x + 293.0f;
  valueY = (int)((originY + 200.0f) - 40.0f);
  valueX = (int)(position.x + 10.0f + 14.0f);
  for (; entryIndex < 5; entryIndex = entryIndex + 1) {
    if (detail->entryCount <= entryIndex + detail->firstVisibleEntry) {
      break;
    }
    if (entryIndex == detail->selectedEntry) {
      variant = entryIndex * 0x1a;
      campD8DrawSprite(parent, gCampResources[CAMP_RES_ICON01], 0x1b, panelBase,
                     (rowBaseY + (float)variant) - 1.0f, (u8)alpha,
                     texture);
      textValue = datGetBagItemName(
          (u16)campDetailEntry(detail,
                               detail->firstVisibleEntry + entryIndex)->itemId);
      sprintf(textBuffer, "%s", textValue);
      frFontDrawTextWidthScaled(
          textX,
          (int)(textBaseY + (float)variant + 1.0f + 1.0f), texture,
          packedValue, 6, 1, textBuffer, FRFONT_ALIGN_MIDDLE, 0x78);
      value = campDetailEntry(
          detail, detail->firstVisibleEntry + entryIndex)->value;
      if (value >= 10) {
        digitResource = H_Maestro_GetCampFontSpritePack(1);
        campD8DrawSprite(parent, digitResource, value / 10 + 0xb,
                       tensX, (panelY + (float)variant) - 3.0f,
                       (u32)alpha, texture);
      }
      digitResource = H_Maestro_GetCampFontSpritePack(1);
      digitY = (panelY + (float)variant) - 3.0f;
      campD8DrawSprite(
          parent, digitResource,
          campDetailEntry(
              detail,
              detail->firstVisibleEntry + entryIndex)->value % 10 + 0xb,
          panelX, digitY, (u32)alpha, texture);
      nmHelpMessageDraw(
          valueX, valueY, texture, packedValue, 1, 10, NM_HELP_ITEM,
          campDetailEntry(
              detail,
              detail->firstVisibleEntry + entryIndex)->itemId);
    }
    else {
      variant = entryIndex * 0x1a;
      campD8DrawSpriteTinted(
          parent, gCampResources[CAMP_RES_ICON01], 0x1a, panelBase,
          (rowBaseY + (float)variant) - 1.0f, (u8)alpha, 0x20, 0x43,
          0x78, texture);
      textValue = datGetBagItemName(
          (u16)campDetailEntry(detail,
                               detail->firstVisibleEntry + entryIndex)->itemId);
      sprintf(textBuffer, "%s", textValue);
      frFontDrawTextWidthScaled(
          textX,
          (int)(textBaseY + (float)variant + 1.0f + 1.0f), texture,
          packedValue, 10, 1, textBuffer, FRFONT_ALIGN_MIDDLE, 0x78);
      value = campDetailEntry(
          detail, detail->firstVisibleEntry + entryIndex)->value;
      if (value >= 10) {
        digitResource = H_Maestro_GetCampFontSpritePack(2);
        campD8DrawSprite(parent, digitResource, value / 10 + 0xb,
                       tensX, (panelY + (float)variant) - 3.0f,
                       (u32)alpha, texture);
      }
      digitResource = H_Maestro_GetCampFontSpritePack(2);
      digitY = (panelY + (float)variant) - 3.0f;
      campD8DrawSprite(
          parent, digitResource,
          campDetailEntry(
              detail,
              detail->firstVisibleEntry + entryIndex)->value % 10 + 0xb,
          panelX, digitY, (u32)alpha, texture);
    }
  }
}



/* Draw the five-row window of key items with its scrollbar, count digits and selected-item help. The list builder
 * supplies a count of one for each owned key item. */
// FUN_00140e30
void h_campItemDrawKeyItemList(CampPair position, f32 texture,
                  CampEquipmentDetailWork* detail, s32 alpha)
{
  void* parent;
  u32 packedValue;
  u32 inverseAlpha;
  const char* textValue;
  void* digitResource;
  s32 value;
  int entryIndex;
  int variant;
  int textX;
  int valueY;
  int valueX;
  float rowBaseY;
  float panelBase;
  float textBaseY;
  float panelY;
  float tensX;
  float panelX;
  float originY;
  float digitY;
  char textBuffer[256];

  inverseAlpha = 0xffU - alpha;
  if (detail->entryCount != 0) {
    campD8DrawSprite(parent, gCampScreenSprites[0], 0x17,
                    position.x + 2.0f, position.y + 6.0f +
                        (float)(detail->selectedEntry * 0x1a),
                    (u8)alpha,
                    texture);
    campD8DrawSprite(parent, gCampScreenSprites[0], 0x16,
                    position.x + 317.0f, position.y + 6.0f +
                        (float)(detail->selectedEntry * 0x1a),
                    (u8)alpha,
                    texture);
  }
  campD8DrawSprite(parent, gCampScreenSprites[0], 0x1a,
                   position.x + 331.0f, position.y + 6.0f,
                   (u8)alpha, texture);
  entryIndex = detail->entryCount + -5;
  if (entryIndex > 0) {
    entryIndex = (detail->firstVisibleEntry * 0x59) / entryIndex;
  }
  else {
    entryIndex = 0;
  }
  campD8DrawSprite(parent, gCampScreenSprites[0], 0x20, position.x + 331.0f,
                 position.y + 10.0f + (float)entryIndex,
                 (u32)alpha, texture);
  entryIndex = 0;
  originY = position.y;
  rowBaseY = originY + 2.0f;
  panelBase = position.x + 15.0f;
  packedValue = inverseAlpha | 0xffffff00;
  textBaseY = (float)(int)originY + 11.0f;
  textX = (int)((float)(int)position.x + 55.0f);
  panelY = originY + 16.0f;
  tensX = position.x + 277.0f;
  panelX = position.x + 293.0f;
  valueY = (int)((originY + 200.0f) - 40.0f);
  valueX = (int)(position.x + 10.0f + 14.0f);
  for (; entryIndex < 5; entryIndex = entryIndex + 1) {
    if (detail->entryCount <= entryIndex + detail->firstVisibleEntry) {
      break;
    }
    if (entryIndex == detail->selectedEntry) {
      variant = entryIndex * 0x1a;
      campD8DrawSprite(parent, gCampResources[CAMP_RES_ICON01], 0x1d, panelBase,
                     (rowBaseY + (float)variant) - 1.0f, (u8)alpha,
                     texture);
      textValue = datGetBagItemName(
          (u16)campDetailEntry(detail,
                               detail->firstVisibleEntry + entryIndex)->itemId);
      sprintf(textBuffer, "%s", textValue);
      frFontDrawTextWidthScaled(
          textX,
          (int)(textBaseY + (float)variant + 1.0f + 1.0f), texture,
          packedValue, 6, 1, textBuffer, FRFONT_ALIGN_MIDDLE, 0x78);
      value = campDetailEntry(
          detail, detail->firstVisibleEntry + entryIndex)->value;
      if (value >= 10) {
        digitResource = H_Maestro_GetCampFontSpritePack(1);
        campD8DrawSprite(parent, digitResource, value / 10 + 0xb,
                       tensX, (panelY + (float)variant) - 3.0f,
                       (u32)alpha, texture);
      }
      digitResource = H_Maestro_GetCampFontSpritePack(1);
      digitY = (panelY + (float)variant) - 3.0f;
      campD8DrawSprite(
          parent, digitResource,
          campDetailEntry(
              detail,
              detail->firstVisibleEntry + entryIndex)->value % 10 + 0xb,
          panelX, digitY, (u32)alpha, texture);
      nmHelpMessageDraw(
          valueX, valueY, texture, packedValue, 1, 10, NM_HELP_ITEM,
          campDetailEntry(
              detail,
              detail->firstVisibleEntry + entryIndex)->itemId);
    }
    else {
      variant = entryIndex * 0x1a;
      campD8DrawSpriteTinted(
          parent, gCampResources[CAMP_RES_ICON01], 0x1c, panelBase,
          (rowBaseY + (float)variant) - 1.0f, (u8)alpha, 0x20, 0x43,
          0x78, texture);
      textValue = datGetBagItemName(
          (u16)campDetailEntry(detail,
                               detail->firstVisibleEntry + entryIndex)->itemId);
      sprintf(textBuffer, "%s", textValue);
      frFontDrawTextWidthScaled(
          textX,
          (int)(textBaseY + (float)variant + 1.0f + 1.0f), texture,
          packedValue, 10, 1, textBuffer, FRFONT_ALIGN_MIDDLE, 0x78);
      value = campDetailEntry(
          detail, detail->firstVisibleEntry + entryIndex)->value;
      if (value >= 10) {
        digitResource = H_Maestro_GetCampFontSpritePack(2);
        campD8DrawSprite(parent, digitResource, value / 10 + 0xb,
                       tensX, (panelY + (float)variant) - 3.0f,
                       (u32)alpha, texture);
      }
      digitResource = H_Maestro_GetCampFontSpritePack(2);
      digitY = (panelY + (float)variant) - 3.0f;
      campD8DrawSprite(
          parent, digitResource,
          campDetailEntry(
              detail,
              detail->firstVisibleEntry + entryIndex)->value % 10 + 0xb,
          panelX, digitY, (u32)alpha, texture);
    }
  }
}



/* Clear the selected hero equipment slot's ID and rebuild the sorted list. Clamp the five-row window to the new
 * end; an empty list leaves selectedEntry at -1. */
// Provisional name: page-state wording is the lane's reading of the body and its callers (Discard the selected equipment piece of the Equipment tab and clamp ...), never executed (the screen is not reached by any route)
// FUN_00141590
void h_campItemDiscardSelectedEquipment(CampEquipmentWork* work)
{
    s32 firstVisibleEntry;
    s32 selectedEntry;
    s32 lastEntry;
    s32 lastVisibleEntry;

    firstVisibleEntry = work->firstVisibleEntry;
    selectedEntry = work->selectedEntry;
    datSetEquipmentId(PC_HERO, work->entries[firstVisibleEntry + selectedEntry].sourceIndex, 0);
    h_campBuildEquipmentList(work);
    if (work->entryCount < 5) {
        work->firstVisibleEntry = 0;
        lastEntry = work->entryCount - 1;
        if (lastEntry < selectedEntry) {
            work->selectedEntry = lastEntry;
        } else {
            work->selectedEntry = selectedEntry;
        }
    } else {
        lastVisibleEntry = work->entryCount - 5;
        if (lastVisibleEntry < firstVisibleEntry) {
            work->firstVisibleEntry = lastVisibleEntry;
            work->selectedEntry = selectedEntry;
        }
    }
}



/* The `active` flags of the slot records are written as `[row * 10 + k]` rather than through the `index = row * 10` local the draw calls use: retail forms the
 * slot address as `row * 0x2a8` (a shift and add chain on the row, once per branch) and stores through that base; with the product held in `index` the
 * compiler multiplies by the 0x44 record size after the row (16 edits). */
/* Set up the Items tab's staggered 50-pixel slides and fades in drawBuffer. Enable five records per visible party
 * row, up to four rows, and disable unused row elements. */
// FUN_00141660
void h_campItemOpenItemsTab(CampEquipmentPanelWork* work)
{
  CampPair pairE8;
  CampPair pair;
  CampPair pairD8;
  CampPair pairD0;
  CampPair pairC8;
  CampPair pairC0;
  CampPair pairB8;
  CampPair pairB0;
  CampPair pairA8;
  CampPair pairA0;
  CampPair pair98;
  CampPair pair90;
  CampPair pair88;
  CampPair pair80;
  CampPair pair78;
  CampPair pair70;
  CampPair pair68;
  s32 index;
  s32 row;
  f32 slotX;

  pair.x = 40.0f;
  pair.y = 12.0f;
  pairE8 = pair;
  pairE8.x += 50.0f;
  h_permixefcStartTransition(work->drawBuffer, GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, pairE8, pair, 0, 0, 100.0f, 6, 13);

  pair.x = 219.0f;
  pair.y = 27.0f;
  pair68 = pair;
  pair68.x += 50.0f;
  h_permixefcStartTransition((work->drawBuffer + 0x44), GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, pair68, pair, 0, 0, 100.0f, 6, 13);
  pair.x = 318.0f;
  pair.y = 27.0f;
  pair70 = pair;
  pair70.x += 50.0f;
  h_permixefcStartTransition((work->drawBuffer + 0xcc), GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, pair70, pair, 0, 0, 100.0f, 6, 13);

  pair.x = 341.0f;
  pair.y = 27.0f;
  pair78 = pair;
  pair78.x += 50.0f;
  h_permixefcStartTransition((work->drawBuffer + 0x110), GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, pair78, pair, 0, 0, 100.0f, 6, 13);

  pair.x = 484.0f;
  pair.y = 27.0f;
  pair80 = pair;
  pair80.x += 50.0f;
  h_permixefcStartTransition((work->drawBuffer + 0x154), GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, pair80, pair, 0, 0, 100.0f, 6, 13);

  pair.x = 507.0f;
  pair.y = 27.0f;
  pair88 = pair;
  pair88.x += 50.0f;
  h_permixefcStartTransition((work->drawBuffer + 0x198), GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, pair88, pair, 0, 0, 100.0f, 6, 13);

  pair.x = 227.0f;
  pair.y = 61.0f;
  pair90 = pair;
  pair90.x -= 50.0f;
  h_permixefcStartTransition((work->drawBuffer + 0x1dc), GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, pair90, pair, 0, 0, 100.0f, 8, 13);

  pair.x = 247.0f;
  pair.y = 219.0f;
  pair98 = pair;
  pair98.x -= 50.0f;
  h_permixefcStartTransition((work->drawBuffer + 0x220), GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, pair98, pair, 0, 0, 100.0f, 8, 13);

  pair.x = 558.0f;
  pair.y = 67.0f;
  pairA0 = pair;
  pairA0.x -= 50.0f;
  h_permixefcStartTransition((work->drawBuffer + 0x7f8), GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, pairA0, pair, 0, 0, 100.0f, 8, 13);

  for (row = 0; row < 4; row = row + 1) {
    if (row < work->visibleCount) {
      slotX = (f32)(row * 0x55) + 62.0f;

      pair.x = 65.0f;
      pair.y = slotX + 8.0f;
      pairA8 = pair;
      pairA8.x -= 50.0f;
      index = row * 10;
      h_permixefcStartTransition((work->drawBuffer + (index + 0x1e) * 0x44), GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, pairA8,
                    pair, 0, 0, 100.0f, 6, 13);

      pair.x = 65.0f;
      pair.y = slotX + 31.0f;
      pairB0 = pair;
      pairB0.x -= 50.0f;
      h_permixefcStartTransition((work->drawBuffer + (index + 0x1f) * 0x44), GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, pairB0,
                    pair, 0, 0, 100.0f, 6, 13);

      pair.x = 65.0f;
      pair.y = slotX + 45.0f;
      pairB8 = pair;
      pairB8.x -= 50.0f;
      h_permixefcStartTransition((work->drawBuffer + (index + 0x20) * 0x44), GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, pairB8,
                    pair, 0, 0, 100.0f, 6, 13);

      pair.x = 65.0f;
      pair.y = slotX + 64.0f;
      pairC0 = pair;
      pairC0.x -= 50.0f;
      h_permixefcStartTransition((work->drawBuffer + (index + 0x21) * 0x44), GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, pairC0,
                    pair, 0, 0, 100.0f, 6, 13);

      pair.x = 14.0f;
      pair.y = slotX + 2.0f;
      pairC8 = pair;
      pairC8.x -= 50.0f;
      h_permixefcStartTransition((work->drawBuffer + (index + 0x22) * 0x44), GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, pairC8,
                    pair, 0, 0, 100.0f, 3, 10);
      campEquipmentDrawItems(work)[row * 10 + 0x23].active = 0;
      campEquipmentDrawItems(work)[row * 10 + 0x24].active = 0;
    } else {
      index = row * 10;
      campEquipmentDrawItems(work)[row * 10 + 0x1e].active = 0;
      campEquipmentDrawItems(work)[row * 10 + 0x1f].active = 0;
      campEquipmentDrawItems(work)[row * 10 + 0x20].active = 0;
      campEquipmentDrawItems(work)[row * 10 + 0x21].active = 0;
      campEquipmentDrawItems(work)[row * 10 + 0x22].active = 0;
      campEquipmentDrawItems(work)[row * 10 + 0x23].active = 0;
      campEquipmentDrawItems(work)[row * 10 + 0x24].active = 0;
    }
  }

  pair.x = 62.0f;
  pair.y = (f32)0x19f;
  pairD0 = pair;
  pairD0.x -= 50.0f;
  h_permixefcStartTransition((work->drawBuffer + 0x1298), GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, pairD0, pair, 0, 0, 100.0f, 8, 13);
  ((CampMenuDrawItem*)work->drawBuffer)[71].active = 0;

  pair.x = 239.0f;
  pair.y = (f32)0x19f;
  pairD8 = pair;
  pairD8.x -= 50.0f;
  h_permixefcStartTransition((work->drawBuffer + 0x1364), GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, pairD8, pair, 0, 0, 100.0f, 8, 13);
}



/* Open the target list of the Item page (party members to use the item on). */
// FUN_00141fb0
void h_campItemOpenTargetList(CampEquipmentPanelWork* work)
{
    enum { RECORDS_PER_ROW = 10, SELECT_ALL_PARTY = -2 };
    CampPair tabStart;
    CampPair position;
    CampPair titleRowStart;
    CampPair fourthRowStart;
    CampPair thirdRowStart;
    CampPair secondRowStart;
    CampPair firstRowStart;
    CampPair selectionStart;
    CampPair tooltipStart;
    CampPair detailsStart;
    CampPair panelStart;
    CampPair menuStart;
    CampMenuDrawItem* rowItems;
    s32 row;
    s32 index;
    f32 rowY;
    f32 slide;

    position.x = 40.0f;
    position.y = 12.0f;
    tabStart = position;
    position.x = 110.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, tabStart, position, 0, 0, 100.0f, 0, 10);
    position.x = 219.0f;
    position.y = 27.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);
    position.x = 219.0f;
    position.y = 27.0f;
    menuStart = position;
    position.x = 531.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, menuStart, position, 0, 0, 100.0f, 0, 10);
    position.x = 318.0f;
    position.y = 27.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);
    position.x = 341.0f;
    position.y = 27.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);
    position.x = 484.0f;
    position.y = 27.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[5], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);
    position.x = 507.0f;
    position.y = 27.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[6], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);
    position.x = 227.0f;
    position.y = 61.0f;
    panelStart = position;
    position.x = 297.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[7], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, panelStart, position, 0, 0, 100.0f, 0, 10);
    position.x = 247.0f;
    position.y = 219.0f;
    detailsStart = position;
    position.x = 297.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[8], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, detailsStart, position, 0, 0, 100.0f, 0, 10);
    position.x = 558.0f;
    position.y = 67.0f;
    tooltipStart = position;
    position.x = 708.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[30], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, tooltipStart, position, 0, 0, 100.0f, 0, 10);
    for (row = 0; row < 4; row++) {
        if (row < work->visibleCount) {
            rowY = 62.0f + (f32)(row * 85);
            if (row == work->selectedSlot || work->selectedSlot == SELECT_ALL_PARTY) {
                slide = 48.0f;
                position.x = 14.0f;
                position.y = 2.0f + rowY;
                selectionStart = position;
                position.x += slide;
                h_permixefcStartTransition(&campEquipmentDrawItems(work)[row * RECORDS_PER_ROW + 36], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, selectionStart, position, 0, 0, 100.0f, 0, 10);
            } else {
                slide = 27.0f;
                rowItems = campEquipmentDrawItems(work) + row * RECORDS_PER_ROW;
                rowItems[36].active = 0;
            }
            position.x = 65.0f;
            position.y = 8.0f + rowY;
            firstRowStart = position;
            position.x += slide;
            index = row * RECORDS_PER_ROW;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[index + 30], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, firstRowStart, position, 0, 0, 100.0f, 0, 10);
            position.x = 65.0f;
            position.y = 31.0f + rowY;
            secondRowStart = position;
            position.x += slide;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[index + 31], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, secondRowStart, position, 0, 0, 100.0f, 0, 10);
            position.x = 65.0f;
            position.y = 45.0f + rowY;
            thirdRowStart = position;
            position.x += slide;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[index + 32], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, thirdRowStart, position, 0, 0, 100.0f, 0, 10);
            position.x = 65.0f;
            position.y = 64.0f + rowY;
            fourthRowStart = position;
            position.x += slide;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[index + 33], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, fourthRowStart, position, 0, 0, 100.0f, 0, 10);
            position.x = 14.0f;
            position.y = 2.0f + rowY;
            titleRowStart = position;
            position.x += slide;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[index + 34], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, titleRowStart, position, 0, 0, 100.0f, 0, 10);
            rowItems = campEquipmentDrawItems(work) + row * RECORDS_PER_ROW;
            rowItems[35].active = 0;
        } else {
            rowItems = campEquipmentDrawItems(work) + row * RECORDS_PER_ROW;
            rowItems[30].active = 0;
            rowItems = campEquipmentDrawItems(work) + row * RECORDS_PER_ROW;
            rowItems[31].active = 0;
            rowItems = campEquipmentDrawItems(work) + row * RECORDS_PER_ROW;
            rowItems[32].active = 0;
            rowItems = campEquipmentDrawItems(work) + row * RECORDS_PER_ROW;
            rowItems[33].active = 0;
            rowItems = campEquipmentDrawItems(work) + row * RECORDS_PER_ROW;
            rowItems[34].active = 0;
            rowItems = campEquipmentDrawItems(work) + row * RECORDS_PER_ROW;
            rowItems[35].active = 0;
            rowItems = campEquipmentDrawItems(work) + row * RECORDS_PER_ROW;
            rowItems[36].active = 0;
        }
    }
    position.x = 62.0f;
    position.y = 415.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[70], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);
    position.x = 95.0f;
    position.y = 415.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[71], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, position, position, 0, 0, 100.0f, 0, 10);
    position.x = 239.0f;
    position.y = 415.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[73], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 0);
    position.x = 453.0f;
    position.y = 415.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[74], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, position, position, 0, 0, 100.0f, 0, 0);
}



/* Close the target list of the Item page and restore the Items tab. */
// FUN_00142930
void h_campItemCloseTargetList(CampEquipmentPanelWork* work)
{
    enum { RECORDS_PER_ROW = 10, SELECT_ALL_PARTY = -2 };
    CampPair tabStart;
    CampPair position;
    CampPair titleRowStart;
    CampPair fourthRowStart;
    CampPair thirdRowStart;
    CampPair secondRowStart;
    CampPair firstRowStart;
    CampPair selectionStart;
    CampPair tooltipStart;
    CampPair detailsStart;
    CampPair panelStart;
    CampPair menuStart;
    CampMenuDrawItem* rowItems;
    s32 row;
    s32 index;
    f32 rowY;
    f32 slide;

    position.x = 40.0f;
    position.y = 12.0f;
    tabStart = position;
    tabStart.x = 110.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, tabStart, position, 0, 0, 100.0f, 0, 10);
    position.x = 219.0f;
    position.y = 27.0f;
    menuStart = position;
    menuStart.x = 531.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, menuStart, position, 0, 0, 100.0f, 0, 5);
    position.x = 531.0f;
    position.y = 27.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 5);
    position.x = 318.0f;
    position.y = 27.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, position, position, 0, 0, 100.0f, 0, 5);
    position.x = 341.0f;
    position.y = 27.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, position, position, 0, 0, 100.0f, 0, 5);
    position.x = 484.0f;
    position.y = 27.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[5], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, position, position, 0, 0, 100.0f, 0, 5);
    position.x = 507.0f;
    position.y = 27.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[6], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, position, position, 0, 0, 100.0f, 0, 5);
    position.x = 227.0f;
    position.y = 61.0f;
    panelStart = position;
    panelStart.x = 297.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[7], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, panelStart, position, 0, 0, 100.0f, 0, 5);
    position.x = 247.0f;
    position.y = 219.0f;
    detailsStart = position;
    detailsStart.x = 297.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[8], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, detailsStart, position, 0, 0, 100.0f, 0, 5);
    position.x = 558.0f;
    position.y = 67.0f;
    tooltipStart = position;
    tooltipStart.x = 708.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[30], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, tooltipStart, position, 0, 0, 100.0f, 0, 5);
    for (row = 0; row < 4; row++) {
        if (row < work->visibleCount) {
            rowY = 62.0f + (f32)(row * 85);
            if (row == work->selectedSlot || work->selectedSlot == SELECT_ALL_PARTY) {
                slide = 48.0f;
                position.x = 14.0f;
                position.y = 2.0f + rowY;
                selectionStart = position;
                selectionStart.x += slide;
                h_permixefcStartTransition(&campEquipmentDrawItems(work)[row * RECORDS_PER_ROW + 36], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, selectionStart, position, 0, 0, 100.0f, 0, 5);
            } else {
                slide = 27.0f;
                rowItems = campEquipmentDrawItems(work) + row * RECORDS_PER_ROW;
                rowItems[36].active = 0;
            }
            position.x = 65.0f;
            position.y = 8.0f + rowY;
            firstRowStart = position;
            firstRowStart.x += slide;
            index = row * RECORDS_PER_ROW;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[index + 30], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, firstRowStart, position, 0, 0, 100.0f, 0, 5);
            position.x = 65.0f;
            position.y = 31.0f + rowY;
            secondRowStart = position;
            secondRowStart.x += slide;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[index + 31], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, secondRowStart, position, 0, 0, 100.0f, 0, 5);
            position.x = 65.0f;
            position.y = 45.0f + rowY;
            thirdRowStart = position;
            thirdRowStart.x += slide;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[index + 32], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, thirdRowStart, position, 0, 0, 100.0f, 0, 5);
            position.x = 65.0f;
            position.y = 64.0f + rowY;
            fourthRowStart = position;
            fourthRowStart.x += slide;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[index + 33], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, fourthRowStart, position, 0, 0, 100.0f, 0, 5);
            position.x = 14.0f;
            position.y = 2.0f + rowY;
            titleRowStart = position;
            titleRowStart.x += slide;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[index + 34], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, titleRowStart, position, 0, 0, 100.0f, 0, 5);
            rowItems = campEquipmentDrawItems(work) + row * RECORDS_PER_ROW;
            rowItems[35].active = 0;
        } else {
            rowItems = campEquipmentDrawItems(work) + row * RECORDS_PER_ROW;
            rowItems[30].active = 0;
            rowItems = campEquipmentDrawItems(work) + row * RECORDS_PER_ROW;
            rowItems[31].active = 0;
            rowItems = campEquipmentDrawItems(work) + row * RECORDS_PER_ROW;
            rowItems[32].active = 0;
            rowItems = campEquipmentDrawItems(work) + row * RECORDS_PER_ROW;
            rowItems[33].active = 0;
            rowItems = campEquipmentDrawItems(work) + row * RECORDS_PER_ROW;
            rowItems[34].active = 0;
            rowItems = campEquipmentDrawItems(work) + row * RECORDS_PER_ROW;
            rowItems[35].active = 0;
            rowItems = campEquipmentDrawItems(work) + row * RECORDS_PER_ROW;
            rowItems[36].active = 0;
        }
    }
    position.x = 62.0f;
    position.y = 415.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[70], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, position, position, 0, 0, 100.0f, 0, 5);
    position.x = 95.0f;
    position.y = 415.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[71], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 5);
    position.x = 239.0f;
    position.y = 415.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[73], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, position, position, 0, 0, 100.0f, 0, 0);
    position.x = 453.0f;
    position.y = 415.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[74], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 0);
}



/* Each slot takes its own depth argument; do not hoist the constant. */
#pragma push
#pragma opt_pulloutconstants off
/* Start the records that close the Items tab (mirror of h_campItemOpenItemsTab). */
// FUN_001432f0
void h_campItemCloseItemsTab(CampEquipmentPanelWork* work)
{
    enum { RECORDS_PER_ROW = 10 };
    CampPair position;
    CampMenuDrawItem* rowItems;
    s32 row;
    s32 index;
    f32 rowY;

    position.x = 40.0f;
    position.y = 12.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 5);
    position.x = 219.0f;
    position.y = 27.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 5);
    position.x = 318.0f;
    position.y = 27.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 5);
    position.x = 341.0f;
    position.y = 27.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 5);
    position.x = 484.0f;
    position.y = 27.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[5], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 5);
    position.x = 507.0f;
    position.y = 27.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[6], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 5);
    position.x = 227.0f;
    position.y = 61.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[7], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 5);
    position.x = 247.0f;
    position.y = 219.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[8], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 5);
    position.x = 558.0f;
    position.y = 67.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[30], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 5);
    for (row = 0; row < 4; row++) {
        if (row < work->visibleCount) {
            rowY = 62.0f + (f32)(row * 85);
            position.x = 65.0f;
            position.y = 8.0f + rowY;
            index = row * RECORDS_PER_ROW;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[index + 30], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 5);
            position.x = 65.0f;
            position.y = 31.0f + rowY;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[index + 31], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 5);
            position.x = 65.0f;
            position.y = 45.0f + rowY;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[index + 32], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 5);
            position.x = 65.0f;
            position.y = 64.0f + rowY;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[index + 33], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 5);
            position.x = 14.0f;
            position.y = 2.0f + rowY;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[index + 34], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 5);
            rowItems = campEquipmentDrawItems(work) + row * RECORDS_PER_ROW;
            rowItems[35].active = 0;
            rowItems = campEquipmentDrawItems(work) + row * RECORDS_PER_ROW;
            rowItems[36].active = 0;
        } else {
            rowItems = campEquipmentDrawItems(work) + row * RECORDS_PER_ROW;
            rowItems[30].active = 0;
            rowItems = campEquipmentDrawItems(work) + row * RECORDS_PER_ROW;
            rowItems[31].active = 0;
            rowItems = campEquipmentDrawItems(work) + row * RECORDS_PER_ROW;
            rowItems[32].active = 0;
            rowItems = campEquipmentDrawItems(work) + row * RECORDS_PER_ROW;
            rowItems[33].active = 0;
            rowItems = campEquipmentDrawItems(work) + row * RECORDS_PER_ROW;
            rowItems[34].active = 0;
            rowItems = campEquipmentDrawItems(work) + row * RECORDS_PER_ROW;
            rowItems[35].active = 0;
            rowItems = campEquipmentDrawItems(work) + row * RECORDS_PER_ROW;
            rowItems[36].active = 0;
        }
    }
    position.x = 62.0f;
    position.y = 415.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[70], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 5);
    campEquipmentDrawItems(work)[71].active = 0;
    position.x = 239.0f;
    position.y = 415.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[73], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 5);
}
#pragma pop



/* Keep the position snapshots and call-local depth; changing dead-assignment elimination leaves nd 54. */
#pragma push
#pragma opt_pulloutconstants off
#pragma opt_dead_assignments off
/* Re-target the highlight records of the Item page's target list after the cursor moved. */
// FUN_00143a00
void h_campItemMoveTargetHighlight(CampEquipmentPanelWork* work, s32 targetSlot)
{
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
    CampMenuDrawItem* drawItems;
    CampMenuDrawItem* slot;
    CampMenuDrawItem* rowItems;

    for (row = 0; row < 4; row++) {
        if (row < work->visibleCount) {
            rowY = 62.0f + (f32)(row * 85);
            if (row == work->selectedSlot) {
                slideX = 48.0f;
                to.x = 14.0f;
                titleY = 2.0f + rowY;
                to.y = titleY;
                fromTitle = to;
                fromTitle.x += 27.0f;
                to.x += slideX;
                h_permixefcStartTransition(&campEquipmentDrawItems(work)[row * 10 + 36], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, fromTitle, to, 0, 0, 100.0f, 0, 2);
            } else if (row == targetSlot) {
                slideX = 27.0f;
                drawItems = campEquipmentDrawItems(work);
                rowItems = &drawItems[row * 10];
                slot = &rowItems[36];
                {
                    f32 x = slot->x;
                    f32 y = slot->y;
                    fromLabel.x = x;
                    fromLabel.y = y;
                }
                to.x = 14.0f;
                titleY = 2.0f + rowY;
                to.y = titleY;
                to.x += slideX;
                h_permixefcStartTransition(&drawItems[row * 10 + 36], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, fromLabel, to, 0, 0, 100.0f, 0, 2);
            } else {
                continue;
            }

            drawItems = campEquipmentDrawItems(work);
            rowItems = &drawItems[row * 10];
            slot = &rowItems[30];
            {
                f32 x = slot->x;
                f32 y = slot->y;
                fromFirst.x = x;
                fromFirst.y = y;
            }
            to.x = 65.0f;
            to.y = 8.0f + rowY;
            to.x += slideX;
            h_permixefcStartTransition(&drawItems[row * 10 + 30], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, fromFirst, to, 0, 0, 100.0f, 0, 2);
            drawItems = campEquipmentDrawItems(work);
            rowItems = &drawItems[row * 10];
            slot = &rowItems[31];
            {
                f32 x = slot->x;
                f32 y = slot->y;
                fromSecond.x = x;
                fromSecond.y = y;
            }
            to.x = 65.0f;
            to.y = 31.0f + rowY;
            to.x += slideX;
            h_permixefcStartTransition(&drawItems[row * 10 + 31], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, fromSecond, to, 0, 0, 100.0f, 0, 2);
            drawItems = campEquipmentDrawItems(work);
            rowItems = &drawItems[row * 10];
            slot = &rowItems[32];
            {
                f32 x = slot->x;
                f32 y = slot->y;
                fromThird.x = x;
                fromThird.y = y;
            }
            to.x = 65.0f;
            to.y = 45.0f + rowY;
            to.x += slideX;
            h_permixefcStartTransition(&drawItems[row * 10 + 32], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, fromThird, to, 0, 0, 100.0f, 0, 2);
            drawItems = campEquipmentDrawItems(work);
            rowItems = &drawItems[row * 10];
            slot = &rowItems[33];
            {
                f32 x = slot->x;
                f32 y = slot->y;
                fromFourth.x = x;
                fromFourth.y = y;
            }
            to.x = 65.0f;
            to.y = 64.0f + rowY;
            to.x += slideX;
            h_permixefcStartTransition(&drawItems[row * 10 + 33], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, fromFourth, to, 0, 0, 100.0f, 0, 2);
            drawItems = campEquipmentDrawItems(work);
            rowItems = &drawItems[row * 10];
            slot = &rowItems[34];
            {
                f32 x = slot->x;
                f32 y = slot->y;
                fromFifth.x = x;
                fromFifth.y = y;
            }
            to.x = 14.0f;
            to.y = titleY;
            to.x += slideX;
            h_permixefcStartTransition(&drawItems[row * 10 + 34], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, fromFifth, to, 0, 0, 100.0f, 0, 2);
        }
    }
}
#pragma pop



/* Keep depth arguments with their own transitions. */
#pragma push
#pragma opt_pulloutconstants off
/* Open the Persona target list of the Item page (for items that raise a Persona's stats). */
// Provisional name: 'Open' follows the item state CAMP_ITEM_OPEN_PERSONA_TARGETS at whose end it runs: the body only starts the slide-in transitions of the target rows and tabs, it opens nothing itself
// FUN_00143ee0
void h_campItemOpenPersonaTargetList(CampEquipmentPanelWork* work)
{
    enum { RECORDS_PER_ROW = 10 };
    CampPair tabStart;
    CampPair position;
    CampPair listStart;
    CampPair titleRowStart;
    CampPair fourthRowStart;
    CampPair thirdRowStart;
    CampPair secondRowStart;
    CampPair firstRowStart;
    CampPair tooltipStart;
    CampPair detailsStart;
    CampPair panelStart;
    CampPair menuStart;
    CampMenuDrawItem* rowItems;
    s32 row;
    s32 index;
    s32 entry;
    f32 rowY;

    position.x = 40.0f;
    position.y = 12.0f;
    tabStart = position;
    position.x = 110.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, tabStart, position, 0, 0, 100.0f, 0, 10);
    position.x = 219.0f;
    position.y = 27.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);
    position.x = 219.0f;
    position.y = 27.0f;
    menuStart = position;
    position.x = 531.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, menuStart, position, 0, 0, 100.0f, 0, 10);
    position.x = 318.0f;
    position.y = 27.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);
    position.x = 341.0f;
    position.y = 27.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);
    position.x = 484.0f;
    position.y = 27.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[5], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);
    position.x = 507.0f;
    position.y = 27.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[6], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);
    position.x = 227.0f;
    position.y = 61.0f;
    panelStart = position;
    position.x = 297.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[7], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, panelStart, position, 0, 0, 100.0f, 0, 10);
    position.x = 247.0f;
    position.y = 219.0f;
    detailsStart = position;
    position.x = 297.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[8], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, detailsStart, position, 0, 0, 100.0f, 0, 10);
    position.x = 558.0f;
    position.y = 67.0f;
    tooltipStart = position;
    position.x = 708.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[30], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, tooltipStart, position, 0, 0, 100.0f, 0, 10);
    for (row = 0; row < 4; row++) {
        if (row < work->visibleCount) {
            rowY = 62.0f + (f32)(row * 85);
            position.x = 65.0f;
            position.y = 8.0f + rowY;
            firstRowStart = position;
            position.x += -100.0f;
            index = row * RECORDS_PER_ROW;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[index + 30], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, firstRowStart, position, 0, 0, 100.0f, 0, 10);
            position.x = 65.0f;
            position.y = 31.0f + rowY;
            secondRowStart = position;
            position.x += -100.0f;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[index + 31], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, secondRowStart, position, 0, 0, 100.0f, 0, 10);
            position.x = 65.0f;
            position.y = 45.0f + rowY;
            thirdRowStart = position;
            position.x += -100.0f;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[index + 32], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, thirdRowStart, position, 0, 0, 100.0f, 0, 10);
            position.x = 65.0f;
            position.y = 64.0f + rowY;
            fourthRowStart = position;
            position.x += -100.0f;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[index + 33], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, fourthRowStart, position, 0, 0, 100.0f, 0, 10);
            position.x = 14.0f;
            position.y = 2.0f + rowY;
            titleRowStart = position;
            position.x += -100.0f;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[index + 34], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, titleRowStart, position, 0, 0, 100.0f, 0, 10);
            rowItems = campEquipmentDrawItems(work) + row * RECORDS_PER_ROW;
            rowItems[35].active = 0;
        } else {
            rowItems = campEquipmentDrawItems(work) + row * RECORDS_PER_ROW;
            rowItems[30].active = 0;
            rowItems = campEquipmentDrawItems(work) + row * RECORDS_PER_ROW;
            rowItems[31].active = 0;
            rowItems = campEquipmentDrawItems(work) + row * RECORDS_PER_ROW;
            rowItems[32].active = 0;
            rowItems = campEquipmentDrawItems(work) + row * RECORDS_PER_ROW;
            rowItems[33].active = 0;
            rowItems = campEquipmentDrawItems(work) + row * RECORDS_PER_ROW;
            rowItems[34].active = 0;
            rowItems = campEquipmentDrawItems(work) + row * RECORDS_PER_ROW;
            rowItems[35].active = 0;
            rowItems = campEquipmentDrawItems(work) + row * RECORDS_PER_ROW;
            rowItems[36].active = 0;
        }
    }
    position.x = 62.0f;
    position.y = 415.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[70], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);
    position.x = 26.0f;
    position.y = 415.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[72], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, position, position, 0, 0, 100.0f, 0, 10);
    position.x = 239.0f;
    position.y = 415.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[73], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 0);
    position.x = 453.0f;
    position.y = 415.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[74], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, position, position, 0, 0, 100.0f, 0, 0);
    for (entry = 0; entry < 12; entry++) {
        if (entry < work->listCount) {
            if (entry == work->highlightedSlot) {
                position.x = 21.0f;
                position.y = 61.0f + (f32)(entry * 29);
            } else {
                position.x = 0.0f;
                position.y = 61.0f + (f32)(entry * 29);
            }
            listStart = position;
            listStart.x -= 100.0f;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[entry + 10], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, listStart, position, 0, 0, 103.0f, 0, 10);
        } else {
            campEquipmentDrawItems(work)[entry + 10].active = 0;
        }
    }
}
#pragma pop



/* Keep depth arguments with their own transitions. */
#pragma push
#pragma opt_propagation off
#pragma opt_pulloutconstants off
/* Close the Persona target list of the Item page. */
// Provisional name: 'Close' follows CAMP_ITEM_CLOSE_PERSONA_TARGETS at whose end it runs: the body starts the slide-out / fade records of the target page, it does not close the list itself
// FUN_00144910
void h_campItemClosePersonaTargetList(CampEquipmentPanelWork* work)
{
    enum { RECORDS_PER_ROW = 10 };
    CampPair tabStart;
    CampPair position;
    CampPair listStart;
    CampPair titleRowStart;
    CampPair fourthRowStart;
    CampPair thirdRowStart;
    CampPair secondRowStart;
    CampPair firstRowStart;
    CampPair tooltipStart;
    CampPair detailsStart;
    CampPair panelStart;
    CampPair menuStart;
    CampMenuDrawItem* rowItems;
    CampMenuDrawItem* drawItems;
    s32 row;
    s32 index;
    s32 entry;
    f32 rowY;

    position.x = 40.0f;
    position.y = 12.0f;
    tabStart = position;
    tabStart.x = 110.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, tabStart, position, 0, 0, 100.0f, 0, 10);
    position.x = 219.0f;
    position.y = 27.0f;
    menuStart = position;
    menuStart.x = 531.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, menuStart, position, 0, 0, 100.0f, 0, 10);
    position.x = 531.0f;
    position.y = 27.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);
    position.x = 318.0f;
    position.y = 27.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, position, position, 0, 0, 100.0f, 0, 10);
    position.x = 341.0f;
    position.y = 27.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, position, position, 0, 0, 100.0f, 0, 10);
    position.x = 484.0f;
    position.y = 27.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[5], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, position, position, 0, 0, 100.0f, 0, 10);
    position.x = 507.0f;
    position.y = 27.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[6], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, position, position, 0, 0, 100.0f, 0, 10);
    drawItems = campEquipmentDrawItems(work);
    panelStart = drawItems[7].position;
    position.x = 227.0f;
    position.y = 61.0f;
    h_permixefcStartTransition(&drawItems[7], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, panelStart, position, 0, 0, 100.0f, 0, 10);
    drawItems = campEquipmentDrawItems(work);
    detailsStart = drawItems[8].position;
    position.x = 247.0f;
    position.y = 219.0f;
    h_permixefcStartTransition(&drawItems[8], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, detailsStart, position, 0, 0, 100.0f, 0, 10);
    drawItems = campEquipmentDrawItems(work);
    tooltipStart = drawItems[30].position;
    position.x = 558.0f;
    position.y = 67.0f;
    h_permixefcStartTransition(&drawItems[30], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, tooltipStart, position, 0, 0, 100.0f, 0, 10);
    for (row = 0; row < 4; row++) {
        if (row < work->visibleCount) {
            rowY = 62.0f + (f32)(row * 85);
            position.x = 65.0f;
            position.y = 8.0f + rowY;
            firstRowStart = position;
            firstRowStart.x += -100.0f;
            index = row * RECORDS_PER_ROW;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[index + 30], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, firstRowStart, position, 0, 0, 100.0f, 0, 10);
            position.x = 65.0f;
            position.y = 31.0f + rowY;
            secondRowStart = position;
            secondRowStart.x += -100.0f;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[index + 31], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, secondRowStart, position, 0, 0, 100.0f, 0, 10);
            position.x = 65.0f;
            position.y = 45.0f + rowY;
            thirdRowStart = position;
            thirdRowStart.x += -100.0f;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[index + 32], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, thirdRowStart, position, 0, 0, 100.0f, 0, 10);
            position.x = 65.0f;
            position.y = 64.0f + rowY;
            fourthRowStart = position;
            fourthRowStart.x += -100.0f;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[index + 33], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, fourthRowStart, position, 0, 0, 100.0f, 0, 10);
            position.x = 14.0f;
            position.y = 2.0f + rowY;
            titleRowStart = position;
            titleRowStart.x += -100.0f;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[index + 34], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, titleRowStart, position, 0, 0, 100.0f, 0, 10);
            rowItems = campEquipmentDrawItems(work) + row * RECORDS_PER_ROW;
            rowItems[35].active = 0;
        } else {
            rowItems = campEquipmentDrawItems(work) + row * RECORDS_PER_ROW;
            rowItems[30].active = 0;
            rowItems = campEquipmentDrawItems(work) + row * RECORDS_PER_ROW;
            rowItems[31].active = 0;
            rowItems = campEquipmentDrawItems(work) + row * RECORDS_PER_ROW;
            rowItems[32].active = 0;
            rowItems = campEquipmentDrawItems(work) + row * RECORDS_PER_ROW;
            rowItems[33].active = 0;
            rowItems = campEquipmentDrawItems(work) + row * RECORDS_PER_ROW;
            rowItems[34].active = 0;
            rowItems = campEquipmentDrawItems(work) + row * RECORDS_PER_ROW;
            rowItems[35].active = 0;
            rowItems = campEquipmentDrawItems(work) + row * RECORDS_PER_ROW;
            rowItems[36].active = 0;
        }
    }
    position.x = 62.0f;
    position.y = 415.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[70], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, position, position, 0, 0, 100.0f, 0, 10);
    position.x = 26.0f;
    position.y = 415.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[72], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);
    position.x = 239.0f;
    position.y = 415.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[73], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, position, position, 0, 0, 100.0f, 0, 0);
    position.x = 453.0f;
    position.y = 415.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[74], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 0);
    for (entry = 0; entry < 12; entry++) {
        if (entry < work->listCount) {
            if (entry == work->highlightedSlot) {
                position.x = 21.0f;
                position.y = 61.0f + (f32)(entry * 29);
            } else {
                position.x = 0.0f;
                position.y = 61.0f + (f32)(entry * 29);
            }
            listStart = position;
            position.x -= 100.0f;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[entry + 10], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, listStart, position, 0, 0, 103.0f, 0, 10);
        } else {
            campEquipmentDrawItems(work)[entry + 10].active = 0;
        }
    }
}
#pragma pop



/* Typed buffer locals (the schedule off this note measured was later removed: no row changes); W310 with pragma on: nd338/416B, off: nd110/452B; the retained 28B over the alias-only 424B baseline are retail-aligned instructions (fndiff, no padding). */

#pragma push
/* Measured: on propagates each coordinate into its store (nd6, 452B); off keeps
 * the two current-position loads together before the two stores (nd0, 452B). */
#pragma opt_propagation off
/* Move the highlight of the Persona target list of the Item page. */
// Provisional name: page-state wording is the lane's reading of the body and its callers (Move the highlight of the Persona target list of the Item page), never executed (the screen is not reached by any route)
// FUN_00145350
void h_campItemMovePersonaTargetHighlight(CampEquipmentPanelWork* work, s32 hoverSlot)
{
    s32 index;
    f32 x;
    f32 y;
    CampPair selectedStart;
    CampPair end;
    CampPair hoverStart;

    for (index = 0; index < 0xc; index++) {
        if (index < work->listCount) {
            if (index == work->highlightedSlot) {
                CampMenuDrawItem* drawBuffer;
                f32 currentX, currentY;
                CampMenuDrawItem* rowHead;
                y = 21.0f;
                end.x = y;
                x = (f32)(index * 0x1d) + 61.0f;
                end.y = x;
                drawBuffer = campEquipmentDrawItems(work);
                rowHead = &drawBuffer[index];
                currentX = rowHead[10].x;
                currentY = rowHead[10].y;
                selectedStart.x = currentX;
                selectedStart.y = currentY;
                h_permixefcStartTransition(&drawBuffer[index + 10], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, selectedStart,
                              end, 0, 0, 103.0f, 0, 2);
            } else if (index == hoverSlot) {
                CampMenuDrawItem* drawBuffer;
                f32 currentX, currentY;
                CampMenuDrawItem* rowHead;
                y = 0.0f;
                end.x = y;
                x = (f32)(index * 0x1d) + 61.0f;
                end.y = x;
                drawBuffer = campEquipmentDrawItems(work);
                rowHead = &drawBuffer[index];
                currentX = rowHead[10].x;
                currentY = rowHead[10].y;
                hoverStart.x = currentX;
                hoverStart.y = currentY;
                h_permixefcStartTransition(&drawBuffer[index + 10], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, hoverStart,
                              end, 0, 0, 103.0f, 0, 2);
            }
        }
    }
}
#pragma pop



typedef struct CampItemInfo {
    u32 pad_00;
    s32 targetType;
    u32 effectId;
    u8 pad_0c[0x10];
} CampItemInfo;

extern s16 sCampSelectedConsumable; /* 007cdf94, shared with the item row drawer */
void h_campItemDrawRecord(CampMenuDrawItem* record, s32 recordIndex, CampEquipmentPanelWork* work);
/* Draw callback of the item screen's records: the frame pieces (0-6), the item list (7), the selectable persona rows
 * (10-21: marker, the upgrade arrow when the selected item would raise a stat that is not at 99, level and name) and,
 * per party member in steps of ten from 30, the name, HP and SP with their gauges, the level with the condition icon
 * and three fixed pieces; 70-74 are the hint strips. The party id is written as work->partyIds[(row - n) / 10] at
 * each use: retail keeps the element address (addiu s0,v0,0xC at 001457a4) rather than a pointer local. The level row
 * indexes with (row - 32), as retail does (00145dac). */
// FUN_00145520
void h_campItemDrawRecord(CampMenuDrawItem* record, s32 recordIndex, CampEquipmentPanelWork* work)
{
    CampPair position;
    char text[0x100];
    /* Never assigned: the sprite draws ignore their first argument and retail forwards inherited s5 (0014557c). */
    MaestroRenderNode* inheritedParent;
    s32 pcId;
    s32 hpValue;
    s32 hpHundreds;
    s32 spHundreds;
    s32 spValue;
    s32 level;
    s32 scaled;
    s32 barOffset;
    s32 icon;
    s32 opacity;
    s32 highlighted;
    DatPersonaWork* persona;
    s32 upgradable;
    s32 stat;
    const CampItemInfo* consumable;

    switch (recordIndex) {
    case 0:
        campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0x2b, record->x, record->y, (u8)record->alpha, record->scale);
        break;
    case 1:
        campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0x27, record->x, record->y, (u8)record->alpha, record->scale);
        break;
    case 2:
        campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0x21, record->x, record->y, (u8)record->alpha, record->scale);
        break;
    case 3:
        campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0x24, record->x, record->y, (u8)record->alpha, record->scale);
        break;
    case 4:
        campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0x22, record->x, record->y, (u8)record->alpha, record->scale);
        break;
    case 5:
        campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0x24, record->x, record->y, (u8)record->alpha, record->scale);
        break;
    case 6:
        campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0x23, record->x, record->y, (u8)record->alpha, record->scale);
        break;
    case 7:
        position.x = record->x;
        position.y = record->y;
        h_campItemDrawItemList(position, record->scale, work->itemList, record->alpha);
        break;
    case 30:
    case 40:
    case 50:
    case 60:
        opacity = 255 - record->alpha;
        sprintf(text, sCampHpNameFormat, datPersonaGetGivenName(work->partyIds[(recordIndex - 30) / 10]));
        frFontDrawTextWidthScaled(record->x, (s32)record->y + 3, record->scale, opacity | 0xffffff00U, 10, 1, text, FRFONT_ALIGN_MIDDLE, 0x78);
        break;
    case 31:
    case 41:
    case 51:
    case 61:
        hpValue = datGetHp(work->partyIds[(recordIndex - 31) / 10]);
        hpHundreds = 0;
        if (hpValue >= 100) {
            hpHundreds = 1;
            campD8DrawSpriteFaded(inheritedParent, H_Maestro_GetCampFontSpritePack(2), hpValue / 100 + 11, record->x, record->y, 0x27,
                          (u8)record->alpha, record->scale);
            hpValue %= 100;
        }
        if (hpValue >= 10 || hpHundreds != 0) {
            campD8DrawSpriteFaded(inheritedParent, H_Maestro_GetCampFontSpritePack(2), hpValue / 10 + 11, 16.0f + record->x, record->y, 0x27,
                          (u8)record->alpha, record->scale);
            hpValue %= 10;
        }
        campD8DrawSpriteFaded(inheritedParent, H_Maestro_GetCampFontSpritePack(2), hpValue % 10 + 11, 32.0f + record->x, record->y, 0x27,
                      (u8)record->alpha, record->scale);
        pcId = work->partyIds[(recordIndex - 31) / 10];
        scaled = datGetHp((s16)pcId) * 76;
        barOffset = 76 - scaled / datGetMaxHp((s16)pcId);
        campD8DrawSprite(inheritedParent, gCampScreenSprites[1], 0xd, 50.0f + record->x, 2.0f + record->y, (u8)record->alpha,
                      record->scale);
        campD8DrawSprite(inheritedParent, gCampScreenSprites[1], 0xb, 55.0f + record->x, (2.0f + record->y) - 1.0f,
                      (u8)record->alpha, record->scale);
        if (barOffset != 0) {
            H_Maestro_DrawFilledRect(record->scale - 1.0f, 0xffffff00U, 56.0f + record->x + (f32)(76 - barOffset),
                          (2.0f + record->y) - 1.0f, barOffset, 10);
        }
        campD8DrawSprite(inheritedParent, gCampScreenSprites[1], 9, 55.0f + record->x, (2.0f + record->y) - 1.0f, (u8)record->alpha,
                      record->scale);
        break;
    case 32:
    case 42:
    case 52:
    case 62:
        spValue = datGetSp(work->partyIds[(recordIndex - 32) / 10]);
        spHundreds = 0;
        if (spValue >= 100) {
            spHundreds = 1;
            campD8DrawSpriteFaded(inheritedParent, H_Maestro_GetCampFontSpritePack(2), spValue / 100 + 11, record->x, record->y, 0x27,
                          (u8)record->alpha, record->scale);
            spValue %= 100;
        }
        if (spValue >= 10 || spHundreds != 0) {
            campD8DrawSpriteFaded(inheritedParent, H_Maestro_GetCampFontSpritePack(2), spValue / 10 + 11, 16.0f + record->x, record->y, 0x27,
                          (u8)record->alpha, record->scale);
            spValue %= 10;
        }
        campD8DrawSpriteFaded(inheritedParent, H_Maestro_GetCampFontSpritePack(2), spValue % 10 + 11, 32.0f + record->x, record->y, 0x27,
                      (u8)record->alpha, record->scale);
        pcId = work->partyIds[(recordIndex - 32) / 10];
        scaled = datGetSp((s16)pcId) * 76;
        barOffset = 76 - scaled / datGetMaxSp((s16)pcId);
        campD8DrawSprite(inheritedParent, gCampScreenSprites[1], 0xd, 50.0f + record->x, 2.0f + record->y, (u8)record->alpha,
                      record->scale);
        campD8DrawSprite(inheritedParent, gCampScreenSprites[1], 0xc, 55.0f + record->x, (2.0f + record->y) - 1.0f,
                      (u8)record->alpha, record->scale);
        if (barOffset != 0) {
            H_Maestro_DrawFilledRect(record->scale - 1.0f, 0xffffff00U, 56.0f + record->x + (f32)(76 - barOffset),
                          (2.0f + record->y) - 1.0f, barOffset, 10);
        }
        campD8DrawSprite(inheritedParent, gCampScreenSprites[1], 0xa, 55.0f + record->x, (2.0f + record->y) - 1.0f,
                      (u8)record->alpha, record->scale);
        break;
    case 33:
    case 43:
    case 53:
    case 63:
        level = datGetLevel(work->partyIds[(recordIndex - 32) / 10]);
        if (level >= 10) {
            campD8DrawSpriteFaded(inheritedParent, H_Maestro_GetCampFontSpritePack(2), level / 10 + 11, record->x, record->y, 0x27,
                          (u8)record->alpha, record->scale);
            level %= 10;
        }
        campD8DrawSpriteFaded(inheritedParent, H_Maestro_GetCampFontSpritePack(2), level % 10 + 11, 16.0f + record->x, record->y, 0x27,
                      (u8)record->alpha, record->scale);
        if ((datGetBadStatusNoDown(work->partyIds[(recordIndex - 32) / 10]) & UNIT_BADSTATUS_DEAD) != 0) {
            icon = 0xe;
        } else if ((datGetBadStatusNoDown(work->partyIds[(recordIndex - 32) / 10]) & UNIT_BADSTATUS_POISON) != 0) {
            icon = 0xf;
        } else {
            switch (datGetPhysicalCondition(work->partyIds[(recordIndex - 32) / 10])) {
            case PHYSICAL_CONDITION_TIRED:
                icon = 2;
                break;
            case PHYSICAL_CONDITION_SLIGHTLY_SICK:
                icon = 0;
                break;
            case PHYSICAL_CONDITION_SICK:
                icon = 1;
                break;
            default:
                icon = -1;
                break;
            }
        }
        if (icon != -1) {
            campD8DrawSprite(inheritedParent, gCampScreenSprites[1], icon, 44.0f + record->x, record->y - 6.0f, (u8)record->alpha,
                          record->scale);
        }
        break;
    case 34:
    case 44:
    case 54:
    case 64:
        campD8DrawSprite(inheritedParent, gCampScreenSprites[1], 3, record->x, record->y, (u8)record->alpha, record->scale);
        break;
    case 35:
    case 45:
    case 55:
    case 65:
        campD8DrawSprite(inheritedParent, gCampScreenSprites[1], 3, record->x, record->y, (u8)record->alpha, record->scale);
        break;
    case 36:
    case 46:
    case 56:
    case 66:
        campD8DrawSprite(inheritedParent, gCampScreenSprites[1], 4, record->x, record->y, (u8)record->alpha, record->scale);
        break;
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
    case 20:
    case 21:
        persona = datPersonaGetHeroPersona(recordIndex - 10);
        highlighted = 0;
        if (work->highlightedSlot == recordIndex - 10) {
            highlighted = 1;
        }
        if (highlighted != 0) {
            campD8DrawSprite(inheritedParent, gCampScreenSprites[1], 8, (60.0f + record->x) - 10.0f, 3.0f + record->y,
                          (u8)record->alpha, record->scale);
        } else {
            campD8DrawSprite(inheritedParent, gCampScreenSprites[1], 7, (60.0f + record->x) - 10.0f, 3.0f + record->y,
                          (u8)record->alpha, record->scale);
        }
        upgradable = 0;
        consumable = datGetSkillCardRecord(sCampSelectedConsumable);
        if (datIsStatBoostSkill((u16)consumable->effectId) != 0) {
            for (stat = 0; stat < 5; stat++) {
                consumable = datGetSkillCardRecord(sCampSelectedConsumable);
                if (datGetStatBoostAmount((u16)consumable->effectId, (u8)stat) != 0 &&
                    (u8)datPersonaGetTotalStat(persona, (u16)stat) != 99) {
                    upgradable = 1;
                }
            }
        }
        if (upgradable != 0) {
            if (highlighted != 0) {
                campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0x26, (19.0f + record->x) - 10.0f, 9.0f + record->y,
                              (u8)record->alpha, record->scale);
            } else {
                campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0x25, (18.0f + record->x) - 10.0f, 8.0f + record->y,
                              (u8)record->alpha, record->scale);
            }
        }
        if (highlighted != 0) {
            if (persona->level >= 10) {
                campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(1), persona->level / 10 + 11, (88.0f + record->x) - 10.0f,
                              11.0f + record->y, (u8)record->alpha, record->scale);
            }
            campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(1), persona->level % 10 + 11, (104.0f + record->x) - 10.0f,
                          11.0f + record->y, (u8)record->alpha, record->scale);
        } else {
            if (persona->level >= 10) {
                campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), persona->level / 10 + 11, (88.0f + record->x) - 10.0f,
                              11.0f + record->y, (u8)record->alpha, record->scale);
            }
            campD8DrawSprite(inheritedParent, H_Maestro_GetCampFontSpritePack(2), persona->level % 10 + 11, (104.0f + record->x) - 10.0f,
                          11.0f + record->y, (u8)record->alpha, record->scale);
        }
        opacity = 255 - record->alpha;
        frFontDrawText((130.0f + (f32)(s32)record->x) - 10.0f, 10.0f + (f32)(s32)record->y, 100.0f, opacity | 0xffffff00U, 10,
                     1, func_00173220(persona->id), FRFONT_ALIGN_MIDDLE, 0);
        break;
    case 70:
        campD8DrawSprite(inheritedParent, gCampScreenSprites[2], 8, record->x - 16.0f, record->y, (u8)record->alpha, record->scale);
        campD8DrawSprite(inheritedParent, gCampScreenSprites[2], 1, record->x, record->y, (u8)record->alpha, record->scale);
        break;
    case 71:
        campD8DrawSprite(inheritedParent, gCampScreenSprites[2], 8, record->x - 16.0f, record->y, (u8)record->alpha, record->scale);
        campD8DrawSprite(inheritedParent, gCampScreenSprites[2], 2, record->x, record->y, (u8)record->alpha, record->scale);
        break;
    case 72:
        campD8DrawSprite(inheritedParent, gCampScreenSprites[2], 8, record->x, record->y, (u8)record->alpha, record->scale);
        campD8DrawSprite(inheritedParent, gCampScreenSprites[2], 3, 16.0f + record->x, record->y, (u8)record->alpha, record->scale);
        break;
    case 73:
        campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_HELP07], 0, 246.0f + record->x, record->y, (u8)record->alpha, record->scale);
        campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_HELP07], 3, 322.0f + record->x, record->y, (u8)record->alpha, record->scale);
        campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_HELP07], 5, record->x, record->y, (u8)record->alpha, record->scale);
        break;
    case 74:
        campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_HELP07], 0, 32.0f + record->x, record->y, (u8)record->alpha, record->scale);
        campD8DrawSprite(inheritedParent, gCampResources[CAMP_RES_HELP07], 3, 108.0f + record->x, record->y, (u8)record->alpha, record->scale);
        break;
    }
}



/* measured: h_campItemSwitchItemsToEquipment nd 1346 -> 0 (3,548 bytes) with opt_loop_invariants on and opt_lifetimes on (alone they leave nd 9 and 14). The closing page: the blur strip records slide out to the
 * left (the end pair moves by -100) and the list records slide in from the right (the start pair moves by +100); records
 * past the visible count are deactivated. Every call keeps its own pair copy, declared first, then the shared position,
 * then the rest in reverse call order (retail's stack slots rise with the call order). */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Start the transition records for the tab switch Items -> Equipment of the Item page (one of the six tab-switch
 * animations). */
// FUN_00146710
void h_campItemSwitchItemsToEquipment(CampEquipmentPanelWork* work)
{
    CampPair stripSlide0;
    CampPair position;
    CampPair listSlide25;
    CampPair listSlide24;
    CampPair listSlide23;
    CampPair listSlide22;
    CampPair listSlide21;
    CampPair listSlide20;
    CampPair listSlide19;
    CampPair listSlide18;
    CampPair listSlide17;
    CampPair listSlide16;
    CampPair stripSlide15;
    CampPair stripSlide14;
    CampPair rowSlide13;
    CampPair rowSlide12;
    CampPair rowSlide11;
    CampPair rowSlide10;
    CampPair rowSlide9;
    CampPair stripSlide8;
    CampPair stripSlide7;
    CampPair stripSlide6;
    CampPair stripSlide5;
    CampPair stripSlide4;
    CampPair stripSlide3;
    CampPair stripSlide2;
    CampPair stripSlide1;
    f32 rowY;
    s32 i;

    position.x = 40.0f;
    position.y = 12.0f;
    stripSlide0 = position;
    position.x += -100.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, stripSlide0, position, 0, 0, 100.0f, 0, 10);
    position.x = 219.0f;
    position.y = 27.0f;
    stripSlide1 = position;
    position.x += -100.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, stripSlide1, position, 0, 0, 100.0f, 0, 10);
    position.x = 318.0f;
    position.y = 27.0f;
    stripSlide2 = position;
    position.x += -100.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, stripSlide2, position, 0, 0, 100.0f, 0, 10);
    position.x = 341.0f;
    position.y = 27.0f;
    stripSlide3 = position;
    position.x += -100.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, stripSlide3, position, 0, 0, 100.0f, 0, 10);
    position.x = 484.0f;
    position.y = 27.0f;
    stripSlide4 = position;
    position.x += -100.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[5], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, stripSlide4, position, 0, 0, 100.0f, 0, 10);
    position.x = 507.0f;
    position.y = 27.0f;
    stripSlide5 = position;
    position.x += -100.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[6], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, stripSlide5, position, 0, 0, 100.0f, 0, 10);
    position.x = 227.0f;
    position.y = 61.0f;
    stripSlide6 = position;
    position.x += -100.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[7], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, stripSlide6, position, 0, 0, 100.0f, 0, 10);
    position.x = 247.0f;
    position.y = 219.0f;
    stripSlide7 = position;
    position.x += -100.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[8], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, stripSlide7, position, 0, 0, 100.0f, 0, 10);
    position.x = 558.0f;
    position.y = 67.0f;
    stripSlide8 = position;
    position.x += -100.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[30], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, stripSlide8, position, 0, 0, 100.0f, 0, 10);
    for (i = 0; i < 4; i++) {
        if (i < work->visibleCount) {
            rowY = 62.0f + (f32)(i * 85);
            position.x = 65.0f;
            position.y = rowY + 8.0f;
            rowSlide9 = position;
            position.x += -100.0f;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[i * 10 + 30], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, rowSlide9, position, 0, 0, 100.0f, 0, 10);
            position.x = 65.0f;
            position.y = rowY + 31.0f;
            rowSlide10 = position;
            position.x += -100.0f;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[i * 10 + 31], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, rowSlide10, position, 0, 0, 100.0f, 0, 10);
            position.x = 65.0f;
            position.y = rowY + 45.0f;
            rowSlide11 = position;
            position.x += -100.0f;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[i * 10 + 32], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, rowSlide11, position, 0, 0, 100.0f, 0, 10);
            position.x = 65.0f;
            position.y = rowY + 64.0f;
            rowSlide12 = position;
            position.x += -100.0f;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[i * 10 + 33], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, rowSlide12, position, 0, 0, 100.0f, 0, 10);
            position.x = 14.0f;
            position.y = rowY + 2.0f;
            rowSlide13 = position;
            position.x += -100.0f;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[i * 10 + 34], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, rowSlide13, position, 0, 0, 100.0f, 0, 10);
            campEquipmentDrawItems(work)[i * 10 + 35].active = 0;
            campEquipmentDrawItems(work)[i * 10 + 36].active = 0;
        } else {
            campEquipmentDrawItems(work)[i * 10 + 30].active = 0;
            campEquipmentDrawItems(work)[i * 10 + 31].active = 0;
            campEquipmentDrawItems(work)[i * 10 + 32].active = 0;
            campEquipmentDrawItems(work)[i * 10 + 33].active = 0;
            campEquipmentDrawItems(work)[i * 10 + 34].active = 0;
            campEquipmentDrawItems(work)[i * 10 + 35].active = 0;
            campEquipmentDrawItems(work)[i * 10 + 36].active = 0;
        }
    }
    position.x = 62.0f;
    position.y = 415.0f;
    stripSlide14 = position;
    position.x += -100.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[70], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, stripSlide14, position, 0, 0, 100.0f, 0, 10);
    campEquipmentDrawItems(work)[71].active = 0;
    position.x = 239.0f;
    position.y = 415.0f;
    stripSlide15 = position;
    position.x += -100.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[73], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, stripSlide15, position, 0, 0, 100.0f, 0, 10);
    position.x = 379.0f;
    position.y = 12.0f;
    listSlide16 = position;
    listSlide16.x += 100.0f;
    h_permixefcStartTransition(&work->equipmentRecords[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, listSlide16, position, 0, 0, 100.0f, 0, 10);
    position.x = 13.0f;
    position.y = 27.0f;
    listSlide17 = position;
    listSlide17.x += 100.0f;
    h_permixefcStartTransition(&work->equipmentRecords[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, listSlide17, position, 0, 0, 100.0f, 0, 10);
    position.x = 112.0f;
    position.y = 27.0f;
    listSlide18 = position;
    listSlide18.x += 100.0f;
    h_permixefcStartTransition(&work->equipmentRecords[2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, listSlide18, position, 0, 0, 100.0f, 0, 10);
    position.x = 135.0f;
    position.y = 27.0f;
    listSlide19 = position;
    listSlide19.x += 100.0f;
    h_permixefcStartTransition(&work->equipmentRecords[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, listSlide19, position, 0, 0, 100.0f, 0, 10);
    position.x = 278.0f;
    position.y = 27.0f;
    listSlide20 = position;
    listSlide20.x += 100.0f;
    h_permixefcStartTransition(&work->equipmentRecords[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, listSlide20, position, 0, 0, 100.0f, 0, 10);
    position.x = 301.0f;
    position.y = 27.0f;
    listSlide21 = position;
    listSlide21.x += 100.0f;
    h_permixefcStartTransition(&work->equipmentRecords[5], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, listSlide21, position, 0, 0, 100.0f, 0, 10);
    for (i = 0; i < 4; i++) {
        if (i <= work->visibleCount - 1) {
            position.x = 30.0f;
            position.y = 64.0f + (f32)(i * 85);
            h_permixefcStartTransition(&work->equipmentRecords[i + 10], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, position, position, 0, 0, 100.0f, 0, 10);
        } else {
            work->equipmentRecords[i + 10].active = 0;
        }
    }
    position.x = 104.0f;
    position.y = 61.0f;
    listSlide22 = position;
    listSlide22.x += 100.0f;
    h_permixefcStartTransition(&work->equipmentRecords[20], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, listSlide22, position, 0, 0, 100.0f, 0, 10);
    position.x = 124.0f;
    position.y = 219.0f;
    listSlide23 = position;
    listSlide23.x += 100.0f;
    h_permixefcStartTransition(&work->equipmentRecords[21], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, listSlide23, position, 0, 0, 100.0f, 0, 10);
    position.x = 226.0f;
    position.y = 415.0f;
    listSlide24 = position;
    listSlide24.x += 100.0f;
    h_permixefcStartTransition(&work->equipmentRecords[31], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, listSlide24, position, 0, 0, 100.0f, 0, 10);
    position.x = 439.0f;
    position.y = 415.0f;
    listSlide25 = position;
    listSlide25.x += 100.0f;
    h_permixefcStartTransition(&work->equipmentRecords[32], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, listSlide25, position, 0, 0, 100.0f, 0, 10);
}
#pragma pop




/* measured: h_campItemSwitchEquipmentToItems nd 2651 -> 0 (3,572 bytes) with opt_loop_invariants on and opt_lifetimes on (as 00146710). The opening page: the blur strip records slide in from
 * the left (the start pair moves by -100) and the list records from the right (the end pair moves by +100). */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Start the transition records for the tab switch Equipment -> Items. */
// FUN_001474F0
void h_campItemSwitchEquipmentToItems(CampEquipmentPanelWork* work)
{
    CampPair stripSlide0;
    CampPair position;
    CampPair listSlide25;
    CampPair listSlide24;
    CampPair listSlide23;
    CampPair listSlide22;
    CampPair listSlide21;
    CampPair listSlide20;
    CampPair listSlide19;
    CampPair listSlide18;
    CampPair listSlide17;
    CampPair listSlide16;
    CampPair stripSlide15;
    CampPair stripSlide14;
    CampPair rowSlide13;
    CampPair rowSlide12;
    CampPair rowSlide11;
    CampPair rowSlide10;
    CampPair rowSlide9;
    CampPair stripSlide8;
    CampPair stripSlide7;
    CampPair stripSlide6;
    CampPair stripSlide5;
    CampPair stripSlide4;
    CampPair stripSlide3;
    CampPair stripSlide2;
    CampPair stripSlide1;
    f32 rowY;
    s32 i;

    position.x = 40.0f;
    position.y = 12.0f;
    stripSlide0 = position;
    stripSlide0.x += -100.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, stripSlide0, position, 0, 0, 100.0f, 0, 10);
    position.x = 219.0f;
    position.y = 27.0f;
    stripSlide1 = position;
    stripSlide1.x += -100.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, stripSlide1, position, 0, 0, 100.0f, 0, 10);
    position.x = 318.0f;
    position.y = 27.0f;
    stripSlide2 = position;
    stripSlide2.x += -100.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, stripSlide2, position, 0, 0, 100.0f, 0, 10);
    position.x = 341.0f;
    position.y = 27.0f;
    stripSlide3 = position;
    stripSlide3.x += -100.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, stripSlide3, position, 0, 0, 100.0f, 0, 10);
    position.x = 484.0f;
    position.y = 27.0f;
    stripSlide4 = position;
    stripSlide4.x += -100.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[5], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, stripSlide4, position, 0, 0, 100.0f, 0, 10);
    position.x = 507.0f;
    position.y = 27.0f;
    stripSlide5 = position;
    stripSlide5.x += -100.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[6], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, stripSlide5, position, 0, 0, 100.0f, 0, 10);
    position.x = 227.0f;
    position.y = 61.0f;
    stripSlide6 = position;
    stripSlide6.x += -100.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[7], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, stripSlide6, position, 0, 0, 100.0f, 0, 10);
    position.x = 247.0f;
    position.y = 219.0f;
    stripSlide7 = position;
    stripSlide7.x += -100.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[8], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, stripSlide7, position, 0, 0, 100.0f, 0, 10);
    position.x = 558.0f;
    position.y = 67.0f;
    stripSlide8 = position;
    stripSlide8.x += -100.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[30], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, stripSlide8, position, 0, 0, 100.0f, 0, 10);
    for (i = 0; i < 4; i++) {
        if (i < work->visibleCount) {
            rowY = 62.0f + (f32)(i * 85);
            position.x = 65.0f;
            position.y = rowY + 8.0f;
            rowSlide9 = position;
            rowSlide9.x += -100.0f;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[i * 10 + 30], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, rowSlide9, position, 0, 0, 100.0f, 0, 10);
            position.x = 65.0f;
            position.y = rowY + 31.0f;
            rowSlide10 = position;
            rowSlide10.x += -100.0f;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[i * 10 + 31], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, rowSlide10, position, 0, 0, 100.0f, 0, 10);
            position.x = 65.0f;
            position.y = rowY + 45.0f;
            rowSlide11 = position;
            rowSlide11.x += -100.0f;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[i * 10 + 32], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, rowSlide11, position, 0, 0, 100.0f, 0, 10);
            position.x = 65.0f;
            position.y = rowY + 64.0f;
            rowSlide12 = position;
            rowSlide12.x += -100.0f;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[i * 10 + 33], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, rowSlide12, position, 0, 0, 100.0f, 0, 10);
            position.x = 14.0f;
            position.y = rowY + 2.0f;
            rowSlide13 = position;
            rowSlide13.x += -100.0f;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[i * 10 + 34], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, rowSlide13, position, 0, 0, 100.0f, 0, 10);
            campEquipmentDrawItems(work)[i * 10 + 35].active = 0;
            campEquipmentDrawItems(work)[i * 10 + 36].active = 0;
        } else {
            campEquipmentDrawItems(work)[i * 10 + 30].active = 0;
            campEquipmentDrawItems(work)[i * 10 + 31].active = 0;
            campEquipmentDrawItems(work)[i * 10 + 32].active = 0;
            campEquipmentDrawItems(work)[i * 10 + 33].active = 0;
            campEquipmentDrawItems(work)[i * 10 + 34].active = 0;
            campEquipmentDrawItems(work)[i * 10 + 35].active = 0;
            campEquipmentDrawItems(work)[i * 10 + 36].active = 0;
        }
    }
    position.x = 62.0f;
    position.y = 415.0f;
    stripSlide14 = position;
    stripSlide14.x += -100.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[70], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, stripSlide14, position, 0, 0, 100.0f, 0, 10);
    campEquipmentDrawItems(work)[71].active = 0;
    position.x = 239.0f;
    position.y = 415.0f;
    stripSlide15 = position;
    stripSlide15.x += -100.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[73], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, stripSlide15, position, 0, 0, 100.0f, 0, 10);
    position.x = 379.0f;
    position.y = 12.0f;
    listSlide16 = position;
    position.x += 100.0f;
    h_permixefcStartTransition(&work->equipmentRecords[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, listSlide16, position, 0, 0, 100.0f, 0, 10);
    position.x = 13.0f;
    position.y = 27.0f;
    listSlide17 = position;
    position.x += 100.0f;
    h_permixefcStartTransition(&work->equipmentRecords[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, listSlide17, position, 0, 0, 100.0f, 0, 10);
    position.x = 112.0f;
    position.y = 27.0f;
    listSlide18 = position;
    position.x += 100.0f;
    h_permixefcStartTransition(&work->equipmentRecords[2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, listSlide18, position, 0, 0, 100.0f, 0, 10);
    position.x = 135.0f;
    position.y = 27.0f;
    listSlide19 = position;
    position.x += 100.0f;
    h_permixefcStartTransition(&work->equipmentRecords[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, listSlide19, position, 0, 0, 100.0f, 0, 10);
    position.x = 278.0f;
    position.y = 27.0f;
    listSlide20 = position;
    position.x += 100.0f;
    h_permixefcStartTransition(&work->equipmentRecords[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, listSlide20, position, 0, 0, 100.0f, 0, 10);
    position.x = 301.0f;
    position.y = 27.0f;
    listSlide21 = position;
    position.x += 100.0f;
    h_permixefcStartTransition(&work->equipmentRecords[5], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, listSlide21, position, 0, 0, 100.0f, 0, 10);
    for (i = 0; i < 4; i++) {
        if (i <= work->visibleCount - 1) {
            position.x = 30.0f;
            position.y = 64.0f + (f32)(i * 85);
            h_permixefcStartTransition(&work->equipmentRecords[i + 10], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);
        } else {
            work->equipmentRecords[i + 10].active = 0;
        }
    }
    position.x = 104.0f;
    position.y = 61.0f;
    listSlide22 = position;
    position.x += 100.0f;
    h_permixefcStartTransition(&work->equipmentRecords[20], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, listSlide22, position, 0, 0, 100.0f, 0, 10);
    position.x = 124.0f;
    position.y = 219.0f;
    listSlide23 = position;
    position.x += 100.0f;
    h_permixefcStartTransition(&work->equipmentRecords[21], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, listSlide23, position, 0, 0, 100.0f, 0, 10);
    position.x = 226.0f;
    position.y = 415.0f;
    listSlide24 = position;
    position.x += 100.0f;
    h_permixefcStartTransition(&work->equipmentRecords[31], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, listSlide24, position, 0, 0, 100.0f, 0, 10);
    position.x = 439.0f;
    position.y = 415.0f;
    listSlide25 = position;
    position.x += 100.0f;
    h_permixefcStartTransition(&work->equipmentRecords[32], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, listSlide25, position, 0, 0, 100.0f, 0, 10);
}
#pragma pop




#ifndef UINT32_C
#define UINT32_C(x) x##u
#endif
#ifndef UINT64_C
#define UINT64_C(x) x##ull
#endif
#define h_campFrStatusCreatePersonaDrawTask FUN_00167f40_skill
#define campDrawEquipmentDetailListAlt campDrawEquipmentDetailListAlt_148

/* Camp retail slice 0x148000-0x14F7D0. */

/* Ghidra's decompiler uses fixed-width aliases for the EE types. */
typedef u8 undefined1;
typedef u16 undefined2;
typedef u32 undefined4;
typedef u64 undefined8;

#include "Main/datSocialLink.h"
extern void h_campItemDestroyNewItemTask(KwlnTask* task);

extern void campDrawEquipmentDetailListAlt(CampPair position, f32 alpha,
                                           void* work, s32 fade);
extern u32 h_campSystemUpdateMenuRecords();
extern u32 h_campSystemUpdateOldDocumentRecords();
extern u32 h_campSystemUpdateConfigRecords();
extern u32 h_campSystemUpdateFusionSpellRecords();
extern u32 h_campSystemUpdateQuestRecords();
// FUN_001482F0
void h_campItemCloseEquipmentTab(CampEquipmentPanelWork* work)
{
    CampPair overviewStart;
    CampPair position;
    CampPair confirmStart;
    CampPair valueStart;
    CampPair compareStart;
    CampPair detailStart;
    CampPair rowStart;
    CampPair skillStart;
    CampPair equippedStart;
    CampPair levelStart;
    CampPair arcanaStart;
    CampPair heroStart;
    s32 row;
    /* The other panel phases slide the X origin; this phase adds zero (0014832c-00148338). */
    f32 startOffsetX = 0.0f;

    position.x = 379.0f;
    position.y = 12.0f;
    overviewStart = position;
    overviewStart.x += startOffsetX;
    h_permixefcStartTransition(&work->equipmentRecords[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, overviewStart, position, 0, 0, 100.0f, 0, 10);
    position.x = 13.0f;
    position.y = 27.0f;
    heroStart = position;
    heroStart.x += startOffsetX;
    h_permixefcStartTransition(&work->equipmentRecords[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, heroStart, position, 0, 0, 100.0f, 0, 10);
    position.x = 112.0f;
    position.y = 27.0f;
    arcanaStart = position;
    arcanaStart.x += startOffsetX;
    h_permixefcStartTransition(&work->equipmentRecords[2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, arcanaStart, position, 0, 0, 100.0f, 0, 10);
    position.x = 135.0f;
    position.y = 27.0f;
    levelStart = position;
    levelStart.x += startOffsetX;
    h_permixefcStartTransition(&work->equipmentRecords[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, levelStart, position, 0, 0, 100.0f, 0, 10);
    position.x = 278.0f;
    position.y = 27.0f;
    equippedStart = position;
    equippedStart.x += startOffsetX;
    h_permixefcStartTransition(&work->equipmentRecords[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, equippedStart, position, 0, 0, 100.0f, 0, 10);
    position.x = 301.0f;
    position.y = 27.0f;
    skillStart = position;
    skillStart.x += startOffsetX;
    h_permixefcStartTransition(&work->equipmentRecords[5], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, skillStart, position, 0, 0, 100.0f, 0, 10);
    for (row = 0; row < 4; row++) {
        if (row <= work->visibleCount - 1) {
            position.x = 30.0f;
            position.y = 64.0f + (f32)(row * 85);
            rowStart = position;
            rowStart.x += startOffsetX;
            h_permixefcStartTransition(&work->equipmentRecords[row + 10], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, rowStart, position, 0, 0, 100.0f, 0, 10);
        } else {
            CampMenuDrawItem* item = &work->equipmentRecords[row];
            item[10].active = 0;
        }
    }
    position.x = 104.0f;
    position.y = 61.0f;
    detailStart = position;
    detailStart.x += startOffsetX;
    h_permixefcStartTransition(&work->equipmentRecords[20], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, detailStart, position, 0, 0, 100.0f, 0, 10);
    position.x = 124.0f;
    position.y = 219.0f;
    compareStart = position;
    compareStart.x += startOffsetX;
    h_permixefcStartTransition(&work->equipmentRecords[21], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, compareStart, position, 0, 0, 100.0f, 0, 10);
    position.x = 226.0f;
    position.y = 415.0f;
    valueStart = position;
    valueStart.x += startOffsetX;
    h_permixefcStartTransition(&work->equipmentRecords[31], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, valueStart, position, 0, 0, 100.0f, 0, 10);
    position.x = 439.0f;
    position.y = 415.0f;
    confirmStart = position;
    confirmStart.x += startOffsetX;
    h_permixefcStartTransition(&work->equipmentRecords[32], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, confirmStart, position, 0, 0, 100.0f, 0, 10);
}
// FUN_00148880
void h_campItemDrawEquipmentRecord(const CampMenuDrawItem* item, s32 type, CampEquipmentPanelWork* work)
{
    enum { CAMP_EQUIPMENT_HINT_ATLAS = CAMP_RES_HELP07 };
    // Sprite draws ignore a0. Retail forwards inherited $s0 at 00148944 and 00148b34.
    MaestroRenderNode* inheritedParent;

    switch (type) {
    case 0:
        campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0x2c,
                     item->x, item->y, (u8)item->alpha, item->scale);
        break;
    case 1:
        campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0x21,
                     item->x, item->y, (u8)item->alpha, item->scale);
        break;
    case 2:
        campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0x24,
                     item->x, item->y, (u8)item->alpha, item->scale);
        break;
    case 3:
        campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0x28,
                     item->x, item->y, (u8)item->alpha, item->scale);
        break;
    case 4:
        campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0x24,
                     item->x, item->y, (u8)item->alpha, item->scale);
        break;
    case 5:
        campD8DrawSprite(inheritedParent, gCampScreenSprites[0], 0x23,
                     item->x, item->y, (u8)item->alpha, item->scale);
        break;
    case 10:
    case 11:
    case 12:
    case 13:
        campD8DrawSprite(inheritedParent, gCampScreenSprites[1], 5,
                     item->x, item->y, (u8)item->alpha, item->scale);
        break;
    case 20:
        h_campItemDrawEquipmentList(item->position, item->scale, work->equipmentList, item->alpha);
        break;
    case 21:
        break;
    case 31:
        campD8DrawSprite(inheritedParent, gCampScreenSprites[2], 8,
                     item->x, item->y, (u8)item->alpha, item->scale);
        campD8DrawSprite(inheritedParent, gCampScreenSprites[2], 4,
                     16.0f + item->x, item->y, (u8)item->alpha, item->scale);
        break;
    case 32:
        campD8DrawSprite(inheritedParent, gCampResources[CAMP_EQUIPMENT_HINT_ATLAS], 5,
                     20.0f + item->x, item->y, (u8)item->alpha, item->scale);
        campD8DrawSprite(inheritedParent, gCampResources[CAMP_EQUIPMENT_HINT_ATLAS], 9,
                     97.0f + item->x, (389.0f + item->y) - 415.0f,
                     (u8)item->alpha, item->scale);
        campD8DrawSprite(inheritedParent, gCampResources[CAMP_EQUIPMENT_HINT_ATLAS], 3,
                     122.0f + item->x, item->y, (u8)item->alpha, item->scale);
        break;
    default:
        break;
    }
}

/* measured: h_campItemSwitchEquipmentToKeyItems nd 28 -> 0 (2,772 bytes) with opt_loop_invariants on. The comparison
 * page: the status records slide out to the left (the end pair moves by -100) and the Social Link records slide in from
 * the right (the start pair moves by +100), records past the visible count are deactivated. Every slide keeps its own
 * pair copy, declared first, then the shared position, then the rest in reverse call order (retail's stack slots rise
 * with the call order). */
#pragma push
#pragma opt_loop_invariants on
/* Start the transition records for the tab switch Equipment -> Key Items. */
// FUN_00148C10
void h_campItemSwitchEquipmentToKeyItems(CampEquipmentPanelWork* work)
{
    CampPair statusSlide0;
    CampPair position;
    CampPair itemSlide21;
    CampPair itemSlide20;
    CampPair itemSlide19;
    CampPair itemSlide18;
    CampPair itemSlide17;
    CampPair itemSlide16;
    CampPair itemSlide15;
    CampPair itemSlide14;
    CampPair itemSlide13;
    CampPair itemSlide12;
    CampPair itemSlide11;
    CampPair statusSlide10;
    CampPair statusSlide9;
    CampPair statusSlide8;
    CampPair statusSlide7;
    CampPair statusSlide6;
    CampPair statusSlide5;
    CampPair statusSlide4;
    CampPair statusSlide3;
    CampPair statusSlide2;
    CampPair statusSlide1;
    f32 rowY;
    s32 i;

    position.x = 379.0f;
    position.y = 12.0f;
    statusSlide0 = position;
    position.x += -100.0f;
    h_permixefcStartTransition(&work->equipmentRecords[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, statusSlide0, position, 0, 0, 100.0f, 0, 10);
    position.x = 13.0f;
    position.y = 27.0f;
    statusSlide1 = position;
    position.x += -100.0f;
    h_permixefcStartTransition(&work->equipmentRecords[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, statusSlide1, position, 0, 0, 100.0f, 0, 10);
    position.x = 112.0f;
    position.y = 27.0f;
    statusSlide2 = position;
    position.x += -100.0f;
    h_permixefcStartTransition(&work->equipmentRecords[2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, statusSlide2, position, 0, 0, 100.0f, 0, 10);
    position.x = 135.0f;
    position.y = 27.0f;
    statusSlide3 = position;
    position.x += -100.0f;
    h_permixefcStartTransition(&work->equipmentRecords[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, statusSlide3, position, 0, 0, 100.0f, 0, 10);
    position.x = 278.0f;
    position.y = 27.0f;
    statusSlide4 = position;
    position.x += -100.0f;
    h_permixefcStartTransition(&work->equipmentRecords[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, statusSlide4, position, 0, 0, 100.0f, 0, 10);
    position.x = 301.0f;
    position.y = 27.0f;
    statusSlide5 = position;
    position.x += -100.0f;
    h_permixefcStartTransition(&work->equipmentRecords[5], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, statusSlide5, position, 0, 0, 100.0f, 0, 10);
    for (i = 0; i < 4; i++) {
        if (i <= work->visibleCount - 1) {
            position.x = 30.0f;
            position.y = 64.0f + (f32)(i * 85);
            statusSlide6 = position;
            position.x += -100.0f;
            h_permixefcStartTransition(&work->equipmentRecords[i + 10], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, statusSlide6, position, 0, 0, 100.0f, 0, 10);
        } else {
            work->equipmentRecords[i + 10].active = 0;
        }
    }
    position.x = 104.0f;
    position.y = 61.0f;
    statusSlide7 = position;
    position.x += -100.0f;
    h_permixefcStartTransition(&work->equipmentRecords[20], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, statusSlide7, position, 0, 0, 100.0f, 0, 10);
    position.x = 124.0f;
    position.y = 219.0f;
    statusSlide8 = position;
    position.x += -100.0f;
    h_permixefcStartTransition(&work->equipmentRecords[21], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, statusSlide8, position, 0, 0, 100.0f, 0, 10);
    position.x = 226.0f;
    position.y = 415.0f;
    statusSlide9 = position;
    position.x += -100.0f;
    h_permixefcStartTransition(&work->equipmentRecords[31], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, statusSlide9, position, 0, 0, 100.0f, 0, 10);
    position.x = 439.0f;
    position.y = 415.0f;
    statusSlide10 = position;
    position.x += -100.0f;
    h_permixefcStartTransition(&work->equipmentRecords[32], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, statusSlide10, position, 0, 0, 100.0f, 0, 10);
    position.x = 381.0f;
    position.y = 12.0f;
    itemSlide11 = position;
    itemSlide11.x += 100.0f;
    h_permixefcStartTransition(&work->keyItemRecords[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, itemSlide11, position, 0, 0, 100.0f, 0, 10);
    position.x = 13.0f;
    position.y = 27.0f;
    itemSlide12 = position;
    itemSlide12.x += 100.0f;
    h_permixefcStartTransition(&work->keyItemRecords[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, itemSlide12, position, 0, 0, 100.0f, 0, 10);
    position.x = 112.0f;
    position.y = 27.0f;
    itemSlide13 = position;
    itemSlide13.x += 100.0f;
    h_permixefcStartTransition(&work->keyItemRecords[2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, itemSlide13, position, 0, 0, 100.0f, 0, 10);
    position.x = 135.0f;
    position.y = 27.0f;
    itemSlide14 = position;
    itemSlide14.x += 100.0f;
    h_permixefcStartTransition(&work->keyItemRecords[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, itemSlide14, position, 0, 0, 100.0f, 0, 10);
    position.x = 273.0f;
    position.y = 27.0f;
    itemSlide15 = position;
    itemSlide15.x += 100.0f;
    h_permixefcStartTransition(&work->keyItemRecords[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, itemSlide15, position, 0, 0, 100.0f, 0, 10);
    position.x = 301.0f;
    position.y = 27.0f;
    itemSlide16 = position;
    itemSlide16.x += 100.0f;
    h_permixefcStartTransition(&work->keyItemRecords[5], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, itemSlide16, position, 0, 0, 100.0f, 0, 10);
    for (i = 0; i < 4; i++) {
        if (i <= work->visibleCount - 1) {
            position.x = 610.0f;
            position.y = 64.0f + (f32)(i * 85);
            itemSlide17 = position;
            itemSlide17.x += 100.0f;
            h_permixefcStartTransition(&work->keyItemRecords[i + 10], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, itemSlide17, position, 0, 0, 100.0f, 0, 10);
        } else {
            work->keyItemRecords[i + 10].active = 0;
        }
    }
    position.x = 47.0f;
    position.y = 61.0f;
    itemSlide18 = position;
    itemSlide18.x += 100.0f;
    h_permixefcStartTransition(&work->keyItemRecords[20], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, itemSlide18, position, 0, 0, 100.0f, 0, 10);
    position.x = 67.0f;
    position.y = 219.0f;
    itemSlide19 = position;
    itemSlide19.x += 100.0f;
    h_permixefcStartTransition(&work->keyItemRecords[21], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, itemSlide19, position, 0, 0, 100.0f, 0, 10);
    position.x = 226.0f;
    position.y = 415.0f;
    itemSlide20 = position;
    itemSlide20.x += 100.0f;
    h_permixefcStartTransition(&work->keyItemRecords[30], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, itemSlide20, position, 0, 0, 100.0f, 0, 10);
    position.x = 561.0f;
    position.y = 415.0f;
    itemSlide21 = position;
    itemSlide21.x += 100.0f;
    h_permixefcStartTransition(&work->keyItemRecords[31], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, itemSlide21, position, 0, 0, 100.0f, 0, 10);
}
#pragma pop
#undef spe8
#undef spe0
#undef spd8
#undef spd0
#undef spc8
#undef spc0
#undef spb8
#undef spb0
#undef spa8
#undef spa0
#undef sp98
#undef sp90
#undef sp88
#undef sp80
#undef sp78
#undef sp70
#undef sp68
#undef sp60
#undef sp58
#undef sp50
#undef sp48
#undef start
/* measured: h_campItemSwitchKeyItemsToItems nd 2626 -> 0 (3,488 bytes) with opt_loop_invariants on and opt_lifetimes on (alone they
 * leave nd 9 and 14). The overview page: the blur strip
 * records slide in from the right (the start pair moves by +100) with the card rows drawn at their own position (frame
 * values 7..10, the last row 9..10 with its alpha cleared first), and the Social Link list slides out to the left (the
 * end pair moves by -100); records past the visible count are deactivated. Every slide keeps its own pair copy, declared
 * first, then the shared position, then the rest in reverse call order (retail's stack slots rise with the call order). */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Start the transition records for the tab switch Key Items -> Items. */
// FUN_001496F0
void h_campItemSwitchKeyItemsToItems(CampEquipmentPanelWork* work)
{
    CampPair stripSlide0;
    CampPair position;
    CampPair itemSlide21;
    CampPair itemSlide20;
    CampPair itemSlide19;
    CampPair itemSlide18;
    CampPair itemSlide17;
    CampPair itemSlide16;
    CampPair itemSlide15;
    CampPair itemSlide14;
    CampPair itemSlide13;
    CampPair itemSlide12;
    CampPair itemSlide11;
    CampPair stripSlide10;
    CampPair stripSlide9;
    CampPair stripSlide8;
    CampPair stripSlide7;
    CampPair stripSlide6;
    CampPair stripSlide5;
    CampPair stripSlide4;
    CampPair stripSlide3;
    CampPair stripSlide2;
    CampPair stripSlide1;
    f32 rowY;
    s32 i;

    position.x = 40.0f;
    position.y = 12.0f;
    stripSlide0 = position;
    stripSlide0.x += 100.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, stripSlide0, position, 0, 0, 100.0f, 0, 10);
    position.x = 219.0f;
    position.y = 27.0f;
    stripSlide1 = position;
    stripSlide1.x += 100.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, stripSlide1, position, 0, 0, 100.0f, 0, 10);
    position.x = 318.0f;
    position.y = 27.0f;
    stripSlide2 = position;
    stripSlide2.x += 100.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, stripSlide2, position, 0, 0, 100.0f, 0, 10);
    position.x = 341.0f;
    position.y = 27.0f;
    stripSlide3 = position;
    stripSlide3.x += 100.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, stripSlide3, position, 0, 0, 100.0f, 0, 10);
    position.x = 484.0f;
    position.y = 27.0f;
    stripSlide4 = position;
    stripSlide4.x += 100.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[5], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, stripSlide4, position, 0, 0, 100.0f, 0, 10);
    position.x = 507.0f;
    position.y = 27.0f;
    stripSlide5 = position;
    stripSlide5.x += 100.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[6], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, stripSlide5, position, 0, 0, 100.0f, 0, 10);
    position.x = 227.0f;
    position.y = 61.0f;
    stripSlide6 = position;
    stripSlide6.x += 100.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[7], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, stripSlide6, position, 0, 0, 100.0f, 0, 10);
    position.x = 247.0f;
    position.y = 219.0f;
    stripSlide7 = position;
    stripSlide7.x += 100.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[8], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, stripSlide7, position, 0, 0, 100.0f, 0, 10);
    position.x = 558.0f;
    position.y = 67.0f;
    stripSlide8 = position;
    stripSlide8.x += 100.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[30], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, stripSlide8, position, 0, 0, 100.0f, 0, 10);
    for (i = 0; i < 4; i++) {
        if (i < work->visibleCount) {
            rowY = 62.0f + (f32)(i * 85);
            position.x = 65.0f;
            position.y = rowY + 8.0f;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[i * 10 + 30], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, position, position, 0, 0, 100.0f, 7, 10);
            position.x = 65.0f;
            position.y = rowY + 31.0f;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[i * 10 + 31], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, position, position, 0, 0, 100.0f, 7, 10);
            position.x = 65.0f;
            position.y = rowY + 45.0f;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[i * 10 + 32], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, position, position, 0, 0, 100.0f, 7, 10);
            position.x = 65.0f;
            position.y = rowY + 64.0f;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[i * 10 + 33], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, position, position, 0, 0, 100.0f, 7, 10);
            position.x = 14.0f;
            position.y = rowY + 2.0f;
            campEquipmentDrawItems(work)[i * 10 + 34].alpha = 0;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[i * 10 + 34], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, position, position, 0, 0, 100.0f, 9, 10);
            campEquipmentDrawItems(work)[i * 10 + 35].active = 0;
            campEquipmentDrawItems(work)[i * 10 + 36].active = 0;
        } else {
            campEquipmentDrawItems(work)[i * 10 + 30].active = 0;
            campEquipmentDrawItems(work)[i * 10 + 31].active = 0;
            campEquipmentDrawItems(work)[i * 10 + 32].active = 0;
            campEquipmentDrawItems(work)[i * 10 + 33].active = 0;
            campEquipmentDrawItems(work)[i * 10 + 34].active = 0;
            campEquipmentDrawItems(work)[i * 10 + 35].active = 0;
            campEquipmentDrawItems(work)[i * 10 + 36].active = 0;
        }
    }
    position.x = 62.0f;
    position.y = 415.0f;
    stripSlide9 = position;
    stripSlide9.x += 100.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[70], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, stripSlide9, position, 0, 0, 100.0f, 0, 10);
    campEquipmentDrawItems(work)[71].active = 0;
    position.x = 239.0f;
    position.y = 415.0f;
    stripSlide10 = position;
    stripSlide10.x += 100.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[73], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, stripSlide10, position, 0, 0, 100.0f, 0, 10);
    position.x = 381.0f;
    position.y = 12.0f;
    itemSlide11 = position;
    position.x += -100.0f;
    h_permixefcStartTransition(&work->keyItemRecords[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, itemSlide11, position, 0, 0, 100.0f, 0, 10);
    position.x = 13.0f;
    position.y = 27.0f;
    itemSlide12 = position;
    position.x += -100.0f;
    h_permixefcStartTransition(&work->keyItemRecords[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, itemSlide12, position, 0, 0, 100.0f, 0, 10);
    position.x = 112.0f;
    position.y = 27.0f;
    itemSlide13 = position;
    position.x += -100.0f;
    h_permixefcStartTransition(&work->keyItemRecords[2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, itemSlide13, position, 0, 0, 100.0f, 0, 10);
    position.x = 135.0f;
    position.y = 27.0f;
    itemSlide14 = position;
    position.x += -100.0f;
    h_permixefcStartTransition(&work->keyItemRecords[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, itemSlide14, position, 0, 0, 100.0f, 0, 10);
    position.x = 273.0f;
    position.y = 27.0f;
    itemSlide15 = position;
    position.x += -100.0f;
    h_permixefcStartTransition(&work->keyItemRecords[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, itemSlide15, position, 0, 0, 100.0f, 0, 10);
    position.x = 301.0f;
    position.y = 27.0f;
    itemSlide16 = position;
    position.x += -100.0f;
    h_permixefcStartTransition(&work->keyItemRecords[5], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, itemSlide16, position, 0, 0, 100.0f, 0, 10);
    for (i = 0; i < 4; i++) {
        if (i <= work->visibleCount - 1) {
            position.x = 610.0f;
            position.y = 64.0f + (f32)(i * 85);
            itemSlide17 = position;
            position.x = -45.0f;
            work->keyItemRecords[i + 10].alpha = 0;
            h_permixefcStartTransition(&work->keyItemRecords[i + 10], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, itemSlide17, position, 0, 0, 100.0f, 0, 8);
        } else {
            work->keyItemRecords[i + 10].active = 0;
        }
    }
    position.x = 47.0f;
    position.y = 61.0f;
    itemSlide18 = position;
    position.x += -100.0f;
    h_permixefcStartTransition(&work->keyItemRecords[20], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, itemSlide18, position, 0, 0, 100.0f, 0, 10);
    position.x = 67.0f;
    position.y = 219.0f;
    itemSlide19 = position;
    position.x += -100.0f;
    h_permixefcStartTransition(&work->keyItemRecords[21], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, itemSlide19, position, 0, 0, 100.0f, 0, 10);
    position.x = 226.0f;
    position.y = 415.0f;
    itemSlide20 = position;
    position.x += -100.0f;
    h_permixefcStartTransition(&work->keyItemRecords[30], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, itemSlide20, position, 0, 0, 100.0f, 0, 10);
    position.x = 561.0f;
    position.y = 415.0f;
    itemSlide21 = position;
    position.x += -100.0f;
    h_permixefcStartTransition(&work->keyItemRecords[31], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, itemSlide21, position, 0, 0, 100.0f, 0, 10);
}
#pragma pop

/* measured: h_campItemSwitchItemsToKeyItems nd 2733 -> 0 (3,452 bytes) with opt_loop_invariants on and opt_lifetimes on (alone they
 * leave nd 9 and 15). Mirror of the overview page: the blur strip records slide in from the left (the end pair moves by
 * +100), the card rows are drawn at their own position (frames 0..4, the last row 0..2), and the Social Link list slides
 * out to the right; the list-row start pair is the row origin minus the origin x. */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_lifetimes on
/* Start the transition records for the tab switch Items -> Key Items. */
// FUN_0014A490
void h_campItemSwitchItemsToKeyItems(CampEquipmentPanelWork* work)
{
    CampPair stripSlide0;
    CampPair position;
    CampPair itemSlide21;
    CampPair itemSlide20;
    CampPair itemSlide19;
    CampPair itemSlide18;
    CampPair itemSlide17;
    CampPair itemSlide16;
    CampPair itemSlide15;
    CampPair itemSlide14;
    CampPair itemSlide13;
    CampPair itemSlide12;
    CampPair itemSlide11;
    CampPair stripSlide10;
    CampPair stripSlide9;
    CampPair stripSlide8;
    CampPair stripSlide7;
    CampPair stripSlide6;
    CampPair stripSlide5;
    CampPair stripSlide4;
    CampPair stripSlide3;
    CampPair stripSlide2;
    CampPair stripSlide1;
    f32 rowY;
    s32 i;

    position.x = 40.0f;
    position.y = 12.0f;
    stripSlide0 = position;
    position.x += 100.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, stripSlide0, position, 0, 0, 100.0f, 0, 10);
    position.x = 219.0f;
    position.y = 27.0f;
    stripSlide1 = position;
    position.x += 100.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, stripSlide1, position, 0, 0, 100.0f, 0, 10);
    position.x = 318.0f;
    position.y = 27.0f;
    stripSlide2 = position;
    position.x += 100.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, stripSlide2, position, 0, 0, 100.0f, 0, 10);
    position.x = 341.0f;
    position.y = 27.0f;
    stripSlide3 = position;
    position.x += 100.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, stripSlide3, position, 0, 0, 100.0f, 0, 10);
    position.x = 484.0f;
    position.y = 27.0f;
    stripSlide4 = position;
    position.x += 100.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[5], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, stripSlide4, position, 0, 0, 100.0f, 0, 10);
    position.x = 507.0f;
    position.y = 27.0f;
    stripSlide5 = position;
    position.x += 100.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[6], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, stripSlide5, position, 0, 0, 100.0f, 0, 10);
    position.x = 227.0f;
    position.y = 61.0f;
    stripSlide6 = position;
    position.x += 100.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[7], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, stripSlide6, position, 0, 0, 100.0f, 0, 10);
    position.x = 247.0f;
    position.y = 219.0f;
    stripSlide7 = position;
    position.x += 100.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[8], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, stripSlide7, position, 0, 0, 100.0f, 0, 10);
    position.x = 558.0f;
    position.y = 67.0f;
    stripSlide8 = position;
    position.x += 100.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[30], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, stripSlide8, position, 0, 0, 100.0f, 0, 10);
    for (i = 0; i < 4; i++) {
        if (i < work->visibleCount) {
            rowY = 62.0f + (f32)(i * 85);
            position.x = 65.0f;
            position.y = rowY + 8.0f;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[i * 10 + 30], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 4);
            position.x = 65.0f;
            position.y = rowY + 31.0f;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[i * 10 + 31], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 4);
            position.x = 65.0f;
            position.y = rowY + 45.0f;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[i * 10 + 32], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 4);
            position.x = 65.0f;
            position.y = rowY + 64.0f;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[i * 10 + 33], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 4);
            position.x = 14.0f;
            position.y = rowY + 2.0f;
            h_permixefcStartTransition(&campEquipmentDrawItems(work)[i * 10 + 34], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 2);
            campEquipmentDrawItems(work)[i * 10 + 35].active = 0;
            campEquipmentDrawItems(work)[i * 10 + 36].active = 0;
        } else {
            campEquipmentDrawItems(work)[i * 10 + 30].active = 0;
            campEquipmentDrawItems(work)[i * 10 + 31].active = 0;
            campEquipmentDrawItems(work)[i * 10 + 32].active = 0;
            campEquipmentDrawItems(work)[i * 10 + 33].active = 0;
            campEquipmentDrawItems(work)[i * 10 + 34].active = 0;
            campEquipmentDrawItems(work)[i * 10 + 35].active = 0;
            campEquipmentDrawItems(work)[i * 10 + 36].active = 0;
        }
    }
    position.x = 62.0f;
    position.y = 415.0f;
    stripSlide9 = position;
    position.x += 100.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[70], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, stripSlide9, position, 0, 0, 100.0f, 0, 10);
    campEquipmentDrawItems(work)[71].active = 0;
    position.x = 239.0f;
    position.y = 415.0f;
    stripSlide10 = position;
    position.x += 100.0f;
    h_permixefcStartTransition(&campEquipmentDrawItems(work)[73], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, stripSlide10, position, 0, 0, 100.0f, 0, 10);
    position.x = 381.0f;
    position.y = 12.0f;
    itemSlide11 = position;
    itemSlide11.x += -100.0f;
    h_permixefcStartTransition(&work->keyItemRecords[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, itemSlide11, position, 0, 0, 100.0f, 0, 10);
    position.x = 13.0f;
    position.y = 27.0f;
    itemSlide12 = position;
    itemSlide12.x += -100.0f;
    h_permixefcStartTransition(&work->keyItemRecords[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, itemSlide12, position, 0, 0, 100.0f, 0, 10);
    position.x = 112.0f;
    position.y = 27.0f;
    itemSlide13 = position;
    itemSlide13.x += -100.0f;
    h_permixefcStartTransition(&work->keyItemRecords[2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, itemSlide13, position, 0, 0, 100.0f, 0, 10);
    position.x = 135.0f;
    position.y = 27.0f;
    itemSlide14 = position;
    itemSlide14.x += -100.0f;
    h_permixefcStartTransition(&work->keyItemRecords[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, itemSlide14, position, 0, 0, 100.0f, 0, 10);
    position.x = 273.0f;
    position.y = 27.0f;
    itemSlide15 = position;
    itemSlide15.x += -100.0f;
    h_permixefcStartTransition(&work->keyItemRecords[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, itemSlide15, position, 0, 0, 100.0f, 0, 10);
    position.x = 301.0f;
    position.y = 27.0f;
    itemSlide16 = position;
    itemSlide16.x += -100.0f;
    h_permixefcStartTransition(&work->keyItemRecords[5], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, itemSlide16, position, 0, 0, 100.0f, 0, 10);
    for (i = 0; i < 4; i++) {
        if (i <= work->visibleCount - 1) {
            position.x = 610.0f;
            position.y = 64.0f + (f32)(i * 85);
            itemSlide17 = position;
            itemSlide17.x -= 610.0f;
            work->keyItemRecords[i + 10].alpha = 0;
            h_permixefcStartTransition(&work->keyItemRecords[i + 10], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, itemSlide17, position, 0, 0, 100.0f, 0, 10);
        } else {
            work->keyItemRecords[i + 10].active = 0;
        }
    }
    position.x = 47.0f;
    position.y = 61.0f;
    itemSlide18 = position;
    itemSlide18.x += -100.0f;
    h_permixefcStartTransition(&work->keyItemRecords[20], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, itemSlide18, position, 0, 0, 100.0f, 0, 10);
    position.x = 67.0f;
    position.y = 219.0f;
    itemSlide19 = position;
    itemSlide19.x += -100.0f;
    h_permixefcStartTransition(&work->keyItemRecords[21], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, itemSlide19, position, 0, 0, 100.0f, 0, 10);
    position.x = 226.0f;
    position.y = 415.0f;
    itemSlide20 = position;
    itemSlide20.x += -100.0f;
    h_permixefcStartTransition(&work->keyItemRecords[30], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, itemSlide20, position, 0, 0, 100.0f, 0, 10);
    position.x = 561.0f;
    position.y = 415.0f;
    itemSlide21 = position;
    itemSlide21.x += -100.0f;
    h_permixefcStartTransition(&work->keyItemRecords[31], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, itemSlide21, position, 0, 0, 100.0f, 0, 10);
}
#pragma pop

/* measured: h_campItemSwitchKeyItemsToEquipment nd 2051 -> 0 (2,764 bytes) with opt_loop_invariants on (without it nd 9). Each
 * slide-in call keeps its own start pair, declared first, then the shared end pair, then the rest in reverse call order
 * (retail's stack slots rise with the call order). The status records slide in from the left and the item records from
 * the right. */
#pragma push
#pragma opt_loop_invariants on
/* Start the transition records for the tab switch Key Items -> Equipment. */
// FUN_0014B210
void h_campItemSwitchKeyItemsToEquipment(CampEquipmentPanelWork* work)
{
    CampPair statusStart0;
    CampPair position;
    CampPair itemStart31;
    CampPair itemStart30;
    CampPair itemStart21;
    CampPair itemStart20;
    CampPair itemRowStart;
    CampPair itemStart5;
    CampPair itemStart4;
    CampPair itemStart3;
    CampPair itemStart2;
    CampPair itemStart1;
    CampPair itemStart0;
    CampPair statusStart32;
    CampPair statusStart31;
    CampPair statusStart21;
    CampPair statusStart20;
    CampPair statusRowStart;
    CampPair statusStart5;
    CampPair statusStart4;
    CampPair statusStart3;
    CampPair statusStart2;
    CampPair statusStart1;
    s32 i;

    position.x = 379.0f;
    position.y = 12.0f;
    statusStart0 = position;
    statusStart0.x += -100.0f;
    h_permixefcStartTransition(&work->equipmentRecords[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, statusStart0, position, 0, 0, 100.0f, 0, 10);
    position.x = 13.0f;
    position.y = 27.0f;
    statusStart1 = position;
    statusStart1.x += -100.0f;
    h_permixefcStartTransition(&work->equipmentRecords[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, statusStart1, position, 0, 0, 100.0f, 0, 10);
    position.x = 112.0f;
    position.y = 27.0f;
    statusStart2 = position;
    statusStart2.x += -100.0f;
    h_permixefcStartTransition(&work->equipmentRecords[2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, statusStart2, position, 0, 0, 100.0f, 0, 10);
    position.x = 135.0f;
    position.y = 27.0f;
    statusStart3 = position;
    statusStart3.x += -100.0f;
    h_permixefcStartTransition(&work->equipmentRecords[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, statusStart3, position, 0, 0, 100.0f, 0, 10);
    position.x = 278.0f;
    position.y = 27.0f;
    statusStart4 = position;
    statusStart4.x += -100.0f;
    h_permixefcStartTransition(&work->equipmentRecords[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, statusStart4, position, 0, 0, 100.0f, 0, 10);
    position.x = 301.0f;
    position.y = 27.0f;
    statusStart5 = position;
    statusStart5.x += -100.0f;
    h_permixefcStartTransition(&work->equipmentRecords[5], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, statusStart5, position, 0, 0, 100.0f, 0, 10);
    for (i = 0; i < 4; i++) {
        if (i <= work->visibleCount - 1) {
            position.x = 30.0f;
            position.y = 64.0f + (f32)(i * 85);
            statusRowStart = position;
            statusRowStart.x += -100.0f;
            h_permixefcStartTransition(&work->equipmentRecords[i + 10], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, statusRowStart, position, 0, 0, 100.0f, 0, 10);
        } else {
            work->equipmentRecords[i + 10].active = 0;
        }
    }
    position.x = 104.0f;
    position.y = 61.0f;
    statusStart20 = position;
    statusStart20.x += -100.0f;
    h_permixefcStartTransition(&work->equipmentRecords[20], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, statusStart20, position, 0, 0, 100.0f, 0, 10);
    position.x = 124.0f;
    position.y = 219.0f;
    statusStart21 = position;
    statusStart21.x += -100.0f;
    h_permixefcStartTransition(&work->equipmentRecords[21], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, statusStart21, position, 0, 0, 100.0f, 0, 10);
    position.x = 226.0f;
    position.y = 415.0f;
    statusStart31 = position;
    statusStart31.x += -100.0f;
    h_permixefcStartTransition(&work->equipmentRecords[31], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, statusStart31, position, 0, 0, 100.0f, 0, 10);
    position.x = 439.0f;
    position.y = 415.0f;
    statusStart32 = position;
    statusStart32.x += -100.0f;
    h_permixefcStartTransition(&work->equipmentRecords[32], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, statusStart32, position, 0, 0, 100.0f, 0, 10);
    position.x = 381.0f;
    position.y = 12.0f;
    itemStart0 = position;
    position.x += 100.0f;
    h_permixefcStartTransition(&work->keyItemRecords[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, itemStart0, position, 0, 0, 100.0f, 0, 10);
    position.x = 13.0f;
    position.y = 27.0f;
    itemStart1 = position;
    position.x += 100.0f;
    h_permixefcStartTransition(&work->keyItemRecords[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, itemStart1, position, 0, 0, 100.0f, 0, 10);
    position.x = 112.0f;
    position.y = 27.0f;
    itemStart2 = position;
    position.x += 100.0f;
    h_permixefcStartTransition(&work->keyItemRecords[2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, itemStart2, position, 0, 0, 100.0f, 0, 10);
    position.x = 135.0f;
    position.y = 27.0f;
    itemStart3 = position;
    position.x += 100.0f;
    h_permixefcStartTransition(&work->keyItemRecords[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, itemStart3, position, 0, 0, 100.0f, 0, 10);
    position.x = 273.0f;
    position.y = 27.0f;
    itemStart4 = position;
    position.x += 100.0f;
    h_permixefcStartTransition(&work->keyItemRecords[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, itemStart4, position, 0, 0, 100.0f, 0, 10);
    position.x = 301.0f;
    position.y = 27.0f;
    itemStart5 = position;
    position.x += 100.0f;
    h_permixefcStartTransition(&work->keyItemRecords[5], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, itemStart5, position, 0, 0, 100.0f, 0, 10);
    for (i = 0; i < 4; i++) {
        if (i <= work->visibleCount - 1) {
            position.x = 610.0f;
            position.y = 64.0f + (f32)(i * 85);
            itemRowStart = position;
            position.x += 100.0f;
            h_permixefcStartTransition(&work->keyItemRecords[i + 10], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, itemRowStart, position, 0, 0, 100.0f, 0, 10);
        } else {
            work->keyItemRecords[i + 10].active = 0;
        }
    }
    position.x = 47.0f;
    position.y = 61.0f;
    itemStart20 = position;
    position.x += 100.0f;
    h_permixefcStartTransition(&work->keyItemRecords[20], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, itemStart20, position, 0, 0, 100.0f, 0, 10);
    position.x = 67.0f;
    position.y = 219.0f;
    itemStart21 = position;
    position.x += 100.0f;
    h_permixefcStartTransition(&work->keyItemRecords[21], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, itemStart21, position, 0, 0, 100.0f, 0, 10);
    position.x = 226.0f;
    position.y = 415.0f;
    itemStart30 = position;
    position.x += 100.0f;
    h_permixefcStartTransition(&work->keyItemRecords[30], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, itemStart30, position, 0, 0, 100.0f, 0, 10);
    position.x = 561.0f;
    position.y = 415.0f;
    itemStart31 = position;
    position.x += 100.0f;
    h_permixefcStartTransition(&work->keyItemRecords[31], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, itemStart31, position, 0, 0, 100.0f, 0, 10);
}
#pragma pop


#pragma push
/* Measured: opt_loop_invariants on reproduces retail's row-loop setup
 * (off nd14, on nd0; both 1448B). */
#pragma opt_loop_invariants on
// FUN_0014BCE0
void h_campItemCloseKeyItemsTab(CampEquipmentPanelWork* work)
{
    CampPair entry0Start;
    CampPair position;
    CampPair entry31Start, entry30Start, entry21Start, entry20Start, rowStart;
    CampPair entry5Start, entry4Start, entry3Start, entry2Start, entry1Start;
    s32 i;
    f32 y;
    // Unlike the adjacent sliding list, this settled list has no horizontal offset.
    f32 horizontalOffset = 0.0f;

    position.x = 381.0f;
    position.y = 12.0f;
    entry0Start = position;
    entry0Start.x = entry0Start.x + horizontalOffset;
    h_permixefcStartTransition(work->keyItemRecords, GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, entry0Start, position, 0, 0, 100.0f, 0, 10);

    position.x = 13.0f;
    position.y = 27.0f;
    entry1Start = position;
    entry1Start.x = entry1Start.x + horizontalOffset;
    h_permixefcStartTransition(&work->keyItemRecords[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, entry1Start, position, 0, 0, 100.0f, 0, 10);

    position.x = 112.0f;
    position.y = 27.0f;
    entry2Start = position;
    entry2Start.x = entry2Start.x + horizontalOffset;
    h_permixefcStartTransition(&work->keyItemRecords[2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, entry2Start, position, 0, 0, 100.0f, 0, 10);

    position.x = 135.0f;
    position.y = 27.0f;
    entry3Start = position;
    entry3Start.x = entry3Start.x + horizontalOffset;
    h_permixefcStartTransition(&work->keyItemRecords[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, entry3Start, position, 0, 0, 100.0f, 0, 10);

    position.x = 273.0f;
    position.y = 27.0f;
    entry4Start = position;
    entry4Start.x = entry4Start.x + horizontalOffset;
    h_permixefcStartTransition(&work->keyItemRecords[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, entry4Start, position, 0, 0, 100.0f, 0, 10);

    position.x = 301.0f;
    position.y = 27.0f;
    entry5Start = position;
    entry5Start.x = entry5Start.x + horizontalOffset;
    h_permixefcStartTransition(&work->keyItemRecords[5], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, entry5Start, position, 0, 0, 100.0f, 0, 10);

    for (i = 0; i < 4; i++) {
        if (i <= work->visibleCount - 1) {
            y = (f32)(i * 0x55) + 64.0f;
            position.x = 610.0f;
            position.y = y;
            rowStart = position;
            rowStart.x = rowStart.x + horizontalOffset;
            h_permixefcStartTransition(&work->keyItemRecords[i + 10], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, rowStart, position, 0, 0, 100.0f, 0, 10);
        } else {
            work->keyItemRecords[i + 10].active = 0;
        }
    }

    position.x = 47.0f;
    position.y = 61.0f;
    entry20Start = position;
    entry20Start.x = entry20Start.x + horizontalOffset;
    h_permixefcStartTransition(&work->keyItemRecords[20], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, entry20Start, position, 0, 0, 100.0f, 0, 10);

    position.x = 67.0f;
    position.y = 219.0f;
    entry21Start = position;
    entry21Start.x = entry21Start.x + horizontalOffset;
    h_permixefcStartTransition(&work->keyItemRecords[21], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, entry21Start, position, 0, 0, 100.0f, 0, 10);

    position.x = 226.0f;
    position.y = 415.0f;
    entry30Start = position;
    entry30Start.x = entry30Start.x + horizontalOffset;
    h_permixefcStartTransition(&work->keyItemRecords[30], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, entry30Start, position, 0, 0, 100.0f, 0, 10);

    position.x = 561.0f;
    position.y = 415.0f;
    entry31Start = position;
    entry31Start.x = entry31Start.x + horizontalOffset;
    h_permixefcStartTransition(&work->keyItemRecords[31], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, entry31Start, position, 0, 0, 100.0f, 0, 10);
}
#pragma pop


// FUN_0014C290
void h_campItemDrawKeyItemRecord(CampMenuDrawItem* item, s32 type, CampEquipmentPanelWork* work)
{
    void* parent;

    switch (type) {
    case 0:
        campD8DrawSprite(parent, gCampScreenSprites[0], 0x2d,
                        item->x, item->y,
                        (u8)item->alpha, item->scale);
        break;
    case 1:
        campD8DrawSprite(parent, gCampScreenSprites[0], 0x21,
                        item->x, item->y,
                        (u8)item->alpha, item->scale);
        break;
    case 2:
        campD8DrawSprite(parent, gCampScreenSprites[0], 0x24,
                        item->x, item->y,
                        (u8)item->alpha, item->scale);
        break;
    case 3:
        campD8DrawSprite(parent, gCampScreenSprites[0], 0x22,
                        item->x, item->y,
                        (u8)item->alpha, item->scale);
        break;
    case 4:
        campD8DrawSprite(parent, gCampScreenSprites[0], 0x24,
                        item->x, item->y,
                        (u8)item->alpha, item->scale);
        break;
    case 5:
        campD8DrawSprite(parent, gCampScreenSprites[0], 0x29,
                        item->x, item->y,
                        (u8)item->alpha, item->scale);
        break;
    case 10:
    case 11:
    case 12:
    case 13:
        campD8DrawSprite(parent, gCampScreenSprites[1], 6,
                        item->x, item->y,
                        (u8)item->alpha, item->scale);
        break;
    case 0x14:
        h_campItemDrawKeyItemList(item->position,
                                       item->scale,
                                       work->keyItemList,
                                       item->alpha);
        break;
    case 0x15:
        break;
    case 0x1e:
        campD8DrawSprite(parent, gCampScreenSprites[2], 8,
                        item->x, item->y,
                        (u8)item->alpha, item->scale);
        campD8DrawSprite(parent, gCampScreenSprites[2], 4,
                        item->x + 16.0f,
                        item->y,
                        (u8)item->alpha, item->scale);
        break;
    case 0x1f:
        /* gCampResources[CAMP_RES_HELP07] (slot 13) is 0x00833ba4, retail's base of both sprite loads (the old spelling gCampScreenSprites[0x55] indexed the 12-entry table far outside it) */
        campD8DrawSprite(parent, gCampResources[CAMP_RES_HELP07], 3,
                        item->x, item->y,
                        (u8)item->alpha, item->scale);
        campD8DrawSprite(parent, gCampResources[CAMP_RES_HELP07], 5,
                        (item->x - 561.0f) + 459.0f,
                        item->y,
                        (u8)item->alpha, item->scale);
        break;
    default:
        break;
    }
}

extern u32 nmMesWindowQueueCurrentChoice(s32 string);
/* States of the Item page (h_campUpdateNewItemTask). The page has three tabs, Items, Equipment and Key Items (CAMP_ITEM_BUILD_LISTS
 * builds the key item list from the ids 5001..5127 whose flag id - 0x1188 is set); the tab order on Right is Items -> Equipment ->
 * Key Items -> Items and Left reverses it. A state named OPEN_X_FROM_Y / WAIT_X_FROM_Y is the switch from tab Y to tab X (the
 * animation of h_campRequestRootMenuTransition's (target, current) pair); 14 / 15 are entered by Right on the Key Items tab and 29 / 30
 * by Left on Items (their old names had the direction reversed; w5rev-camp checked all six pairs). */
enum CampItemScreenState {
    CAMP_ITEM_LOAD = 0,
    CAMP_ITEM_WAIT_RESOURCES = 1,
    CAMP_ITEM_OPEN = 2,
    CAMP_ITEM_BUILD_LISTS = 3,
    CAMP_ITEM_ITEMS = 4,
    CAMP_ITEM_CLOSE_ITEMS = 5,
    CAMP_ITEM_OPEN_TARGETS = 6,
    CAMP_ITEM_TARGETS = 7,
    CAMP_ITEM_CLOSE_TARGETS = 8,
    CAMP_ITEM_OPEN_PERSONA_TARGETS = 9,
    CAMP_ITEM_PERSONA_TARGETS = 10,
    CAMP_ITEM_CLOSE_PERSONA_TARGETS = 11,
    CAMP_ITEM_OPEN_ITEMS_FROM_EQUIPMENT = 12,
    CAMP_ITEM_WAIT_ITEMS_FROM_EQUIPMENT = 13,
    CAMP_ITEM_OPEN_ITEMS_FROM_KEY_ITEMS = 14,
    CAMP_ITEM_WAIT_ITEMS_FROM_KEY_ITEMS = 15,
    CAMP_ITEM_OPEN_EQUIPMENT = 16,
    CAMP_ITEM_WAIT_EQUIPMENT = 17,
    CAMP_ITEM_EQUIPMENT = 18,
    CAMP_ITEM_CLOSE_EQUIPMENT = 19,
    CAMP_ITEM_OPEN_EQUIPMENT_FROM_KEY_ITEMS = 20,
    CAMP_ITEM_WAIT_EQUIPMENT_FROM_KEY_ITEMS = 21,
    CAMP_ITEM_OPEN_EQUIP_PROMPT = 22,
    CAMP_ITEM_WAIT_EQUIP_NOTICE = 23,
    CAMP_ITEM_WAIT_EQUIP_PROMPT = 24,
    CAMP_ITEM_OPEN_KEY_ITEMS_FROM_EQUIPMENT = 25,
    CAMP_ITEM_WAIT_KEY_ITEMS_FROM_EQUIPMENT = 26,
    CAMP_ITEM_KEY_ITEMS = 27,
    CAMP_ITEM_CLOSE_KEY_ITEMS = 28,
    CAMP_ITEM_OPEN_KEY_ITEMS_FROM_ITEMS = 29,
    CAMP_ITEM_WAIT_KEY_ITEMS_FROM_ITEMS = 30,
};

/* measured: the scoped loop invariants, dead-assignment and lifetime settings
 * reproduce the draw loops' base reloads and counter lifetimes (nd 6263 -> 0). */
#pragma push
#pragma opt_loop_invariants on
#pragma opt_dead_assignments off
#pragma opt_lifetimes on
// FUN_0014C5C0
void* h_campUpdateNewItemTask(KwlnTask* task)
{
    CampEquipmentPanelWork* work = task->workData;
    CampMenuDrawItem* drawItems;
    CampMenuDrawItem* row;
    s32 entryIndex;
    s32 closeRow;
    u32 complete, appliedAny;
    s16 portalItem;
    s16 partyId;
    u8 currentStat;
    s32 bonus;
    u16 stock;
    s32 itemId, count, result, index, nextEntry;
    u32 fileSize;
    CampPair titleOrigin;
    CampEquipmentDetailWork* itemList;
    CampEquipmentWork* equipmentList;
    CampEquipmentDetailEntry* item;
    DatPersonaWork* persona;
    const CampItemInfo* consumable;

    if (work->title.enabled != 0 && h_permixefcStepTransition(&work->title) != 0) {
        h_campItemDrawBanner(work->title.fade);
    }
    switch (work->state) {
    case CAMP_ITEM_LOAD: {
        gCampItemBannerScrollX = 300;
        result = H_Cdvd_IsFileLoaded(work->cdvd);
        if (result != 0) {
            work->resources[0] = campD8LoadSpritePackFromMemory(H_Cdvd_ArchiveGetFile(work->cdvd, CAMP_PAGE_PAK_SHEET, &fileSize));
            work->resources[1] = campD8LoadSpritePackFromMemory(H_Cdvd_ArchiveGetFile(work->cdvd, CAMP_PAGE_PAK_PANEL, &fileSize));
            work->resources[2] = campD8LoadSpritePackFromMemory(H_Cdvd_ArchiveGetFile(work->cdvd, CAMP_PAGE_PAK_HELP, &fileSize));
            {
                s32 resourceIndex = 0;
                for (; resourceIndex < 3; resourceIndex++) {
                    gCampScreenSprites[resourceIndex] = work->resources[resourceIndex];
                }
            }
            work->state = CAMP_ITEM_WAIT_RESOURCES;
        }
        break;
    }
    case CAMP_ITEM_WAIT_RESOURCES:
        if (campD8IsSpritePackLoaded(&work->resources[0]->state) &&
            campD8IsSpritePackLoaded(&work->resources[1]->state) &&
            campD8IsSpritePackLoaded(&work->resources[2]->state)) {
            work->drawBuffer = h_permixefcAllocTransitions(80);
            work->equipmentRecords = h_permixefcAllocTransitions(40);
            work->keyItemRecords = h_permixefcAllocTransitions(40);
            itemList = RwCalloc(1, sizeof(CampEquipmentDetailWork), 0x40000);
            for (entryIndex = 0; entryIndex < 300; entryIndex++) {
                itemList->entries[entryIndex].itemId = -1;
                itemList->entries[entryIndex].value = 0;
            }
            work->itemList = itemList;
            equipmentList = RwCalloc(1, sizeof(CampEquipmentWork), 0x40000);
            for (entryIndex = 0; entryIndex < 320; entryIndex++) {
                equipmentList->entries[entryIndex].itemId = -1;
                equipmentList->entries[entryIndex].unused08 = 0;
                equipmentList->entries[entryIndex].sourceIndex = -1;
                equipmentList->entries[entryIndex].ownedFlag = 0;
            }
            work->equipmentList = equipmentList;
            itemList = RwCalloc(1, sizeof(CampEquipmentDetailWork), 0x40000);
            for (entryIndex = 0; entryIndex < 300; entryIndex++) {
                itemList->entries[entryIndex].itemId = -1;
                itemList->entries[entryIndex].value = 0;
            }
            work->keyItemList = itemList;
            work->state = CAMP_ITEM_BUILD_LISTS;
        }
        break;
    case CAMP_ITEM_OPEN: {
        s32 frame = work->openFrame;
        if (frame < 8) {
            f32 x;
            f32 baseY;
            s32 cutoff;
            s16 openingCutoff;
            CampPersonaTextureControlWork* textureWork;
            RwTexture* texture;
            if (frame > 0) {
                /* Retail repeats this bound at 0014c8a8. The outer check
                 * guarantees that both coordinates and cutoff are set. */
                if (frame < 8) {
                    x = (f32)(frame * 300 / 8);
                    baseY = 0.0f;
                    cutoff = frame * 255 / 8;
                }
            } else {
                x = 0.0f;
                baseY = x;
                cutoff = 0;
            }
            if (sCampPersonaControlTask == NULL) {
                texture = NULL;
            } else {
                textureWork = sCampPersonaControlTask->workData;
                if (textureWork->state == CAMP_PERSONA_TEXTURE_READY) {
                    texture = textureWork->archive;
                } else {
                    texture = NULL;
                }
            }
            if (texture != NULL) {
                u32 opacity;
                u32 glow;
                openingCutoff = (s16)cutoff;
                opacity = 255 - openingCutoff;
                glow = opacity;
                if (opacity >= 25) {
                    glow = 25;
                }
                H_Maestro_DrawWideTexturedBand(102.0f, opacity | 0xffffff00, glow | 0x4fa4ff00, x, -87.0f + baseY, 640, 640,
                              texture);
            }
            {
                f32 origin = 0.0f;
                f32 depth = 102.0f;
                h_campNoopRootDrawCallback(origin, origin, depth, cutoff, 0);
            }
            frame = work->openFrame;
            if (frame < 6) {
                MaestroRenderNode* sprite;
                x = (f32)(frame * 600 / 6);
                cutoff = frame * 255 / 6;
                sprite = campD8MakeSprite(NULL, gCampResources[CAMP_RES_CHARA], 0);
                sprite->depth = 101.0f;
                sprite->x = 428.0f + x;
                sprite->y = 27.0f;
                sprite->alphaCutoff = (s16)cutoff;
                sprite->xScale = 0;
                sprite->yScale = 0;
                campD8SetSprite(sprite, 1);
                campD8SubmitSprite(sprite);
            }
            if (work->openFrame == 0) {
                CampRootDrawWork* root = sCampRootDrawTask->workData;
                h_campStartRootMenuEntryFadeOutTwin(root, 100.0f);
                root->state = 9;
                root->frame = 0;
            }
            if (work->openFrame == 4) {
                h_campRequestPcKaniTransition(sCampPanelTransitionTask, CAMP_PAGE_ITEMS);
                h_campRequestPersonaKaniTransition(sCampKaniControlTask, CAMP_PAGE_ITEMS);
            }
            work->openFrame++;
        } else {
            work->state = CAMP_ITEM_LOAD;
        }
        break;
    }
    case CAMP_ITEM_BUILD_LISTS:
        result = h_campRequestRootMenuTransition(sCampMenuTask, CAMP_PAGE_ITEMS);
        if (result != 0) {
            itemList = work->itemList;
            {
                s32 inventoryId;
                s32 inventoryCount = 0;
                for (inventoryId = ITEM_FIRST; inventoryId < ITEM_END; inventoryId++) {
                    stock = datGetItemCount(PC_HERO, (s16)inventoryId);
                    if (stock != 0) {
                        itemList->entries[inventoryCount].itemId = inventoryId;
                        stock = datGetItemCount(PC_HERO, (s16)inventoryId);
                        itemList->entries[inventoryCount].value = stock;
                        inventoryCount++;
                    }
                }
                itemList->entryCount = inventoryCount;
            }
            h_campBuildEquipmentList(work->equipmentList);
            itemList = work->keyItemList;
            count = 0;
            nextEntry = KEYITEM_FIRST + 1;
            for (itemId = nextEntry; itemId < 0x1408; itemId++) {
                result = datGetFlag(itemId - 0x1188);
                if (result != 0) {
                    item = campDetailEntry(itemList, count);
                    item->itemId = nextEntry;
                    item->value = 1;
                    count = count + 1;
                }
                nextEntry = nextEntry + 1;
            }
            itemList->entryCount = count;
            work->partyIds[0] = 1;
            work->visibleCount = 1;
            for (index = 0; index < 3; index++) {
                s16 validPartyId = datGetPartyId(index);
                if (validPartyId == 0) {
                    break;
                }
                partyId = datGetPartyId(index);
                work->partyIds[work->visibleCount] = partyId;
                work->visibleCount = work->visibleCount + 1;
            }
            work->listCount = 0;
            for (index = 0; index < 12; index++) {
                if (!datPersonaHeroPersonaValid((s16)index)) {
                    break;
                }
                work->personaIndices[index] = index;
                work->listCount = work->listCount + 1;
            }
            h_campItemOpenItemsTab(work);
            titleOrigin.x = 0.0f;
            titleOrigin.y = 0.0f;
            h_permixefcStartTransition(&work->title, GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, titleOrigin, titleOrigin, 0, 0,
                          100.0f, 3, 13);
            work->state = CAMP_ITEM_ITEMS;
        }
        break;
    case CAMP_ITEM_ITEMS: {
        s32 rowIndex;
        u32 settled = true;
        {
            for (rowIndex = 0; rowIndex < 0x50; rowIndex++) {
                drawItems = campEquipmentDrawItems(work);
                row = campMenuItemAt(drawItems, rowIndex);
                if (row->active != 0) {
                    if (h_permixefcStepTransition(row) != 0) {
                        h_campItemDrawRecord(campMenuItemAt(campEquipmentDrawItems(work), rowIndex), rowIndex, work);
                    }
                    if (campMenuItemAt(campEquipmentDrawItems(work), rowIndex)->current !=
                        campMenuItemAt(campEquipmentDrawItems(work), rowIndex)->target) {
                        settled = false;
                    }
                }
            }
        }
        if (settled) {
            if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) != 0) {
                itemList = work->itemList;
                if (itemList->selectedEntry < itemList->entryCount) {
                    s16 selected = itemList->entries[itemList->selectedEntry + itemList->firstVisibleEntry].itemId;
                    sCampSelectedConsumable = selected;
                    consumable = datGetSkillCardRecord(selected);
                    if ((consumable->targetType == 0) || (consumable->targetType == 2)) {
                        u16 effectFlags = datGetSkillTargetKind((u16)consumable->effectId);
                        if ((effectFlags & 4) != 0) {
                            work->highlightedSlot = 0;
                            work->state = CAMP_ITEM_OPEN_PERSONA_TARGETS;
                        } else {
                            work->effectKind = datGetSkillKind((u16)consumable->effectId);
                            if (work->effectKind != 3) {
                                if (work->effectKind == 0) {
                                    work->selectedSlot = 0;
                                } else {
                                    work->selectedSlot = -2;
                                }
                                work->state = CAMP_ITEM_OPEN_TARGETS;
                            }
                        }
                    } else {
                        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_ERROR);
                    }
                }
            } else if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) != 0) {
                sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
                titleOrigin.x = 0.0f;
                titleOrigin.y = 0.0f;
                h_permixefcStartTransition(&work->title, GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, titleOrigin, titleOrigin,
                              0, 0, 100.0f, 0, 10);
                h_campItemCloseItemsTab(work);
                work->state = CAMP_ITEM_CLOSE_ITEMS;
            } else {
                u32 directionPressed = true;
                if (((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) == 0) &&
                    ((gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_RIGHT) == 0)) {
                    directionPressed = false;
                }
                if (directionPressed) {
                    work->state = CAMP_ITEM_OPEN_EQUIPMENT;
                } else {
                    u32 left = (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) != 0;
                    if (!left) {
                        left = (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_LEFT) != 0;
                    }
                    if (left) {
                        work->state = CAMP_ITEM_OPEN_KEY_ITEMS_FROM_ITEMS;
                    } else {
                        itemList = work->itemList;
                        h_campUpdatePagedCursor(itemList->entryCount, 5, &itemList->firstVisibleEntry,
                                                &itemList->selectedEntry);
                    }
                }
            }
        }
        break;
    }
    case CAMP_ITEM_CLOSE_ITEMS:
        complete = true;
        {
            for (closeRow = 0; closeRow < 0x50; closeRow++) {
                drawItems = campEquipmentDrawItems(work);
                row = campMenuItemAt(drawItems, closeRow);
                if (row->active != 0) {
                    if (h_permixefcStepTransition(row) != 0) {
                        h_campItemDrawRecord(campMenuItemAt(campEquipmentDrawItems(work), closeRow), closeRow, work);
                    }
                    if (campMenuItemAt(campEquipmentDrawItems(work), closeRow)->current !=
                        campMenuItemAt(campEquipmentDrawItems(work), closeRow)->target) {
                        complete = false;
                    }
                }
            }
        }
        if (complete) {
            return KWLNTASK_STOP;
        }
        break;
    case CAMP_ITEM_OPEN_TARGETS:
        for (index = 0; index < 0x50; index++) {
            drawItems = campEquipmentDrawItems(work);
            row = campMenuItemAt(drawItems, index);
            if (row->active != 0) {
                if (h_permixefcStepTransition(row) != 0) {
                    h_campItemDrawRecord(campMenuItemAt(campEquipmentDrawItems(work), index), index, work);
                }
            }
        }
        result = h_campRequestRootMenuTransition(sCampMenuTask, CAMP_PAGE_ITEM_TARGETS);
        if (result != 0) {
            h_campItemOpenTargetList(work);
            work->state = CAMP_ITEM_TARGETS;
        }
        break;
    case CAMP_ITEM_TARGETS:
        complete = true;
        {
            s32 rowIndex;
            for (rowIndex = 0; rowIndex < 0x50; rowIndex++) {
                drawItems = campEquipmentDrawItems(work);
                row = campMenuItemAt(drawItems, rowIndex);
                if (row->active != 0) {
                    if (h_permixefcStepTransition(row) != 0) {
                        h_campItemDrawRecord(campMenuItemAt(campEquipmentDrawItems(work), rowIndex), rowIndex, work);
                    }
                    if (campMenuItemAt(campEquipmentDrawItems(work), rowIndex)->current !=
                        campMenuItemAt(campEquipmentDrawItems(work), rowIndex)->target) {
                        complete = false;
                    }
                }
            }
        }
        if (complete) {
            index = work->selectedSlot;
            if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) != 0) {
                itemList = work->itemList;
                consumable = datGetSkillCardRecord(
                    itemList->entries[itemList->selectedEntry + itemList->firstVisibleEntry].itemId);
                if (consumable->effectId == 0xe9) {
                    result = K_FldDungeon_IsCurrentFloorExplorable();
                    if (result != 0) {
                        itemList = work->itemList;
                        portalItem = itemList->entries[itemList->selectedEntry + itemList->firstVisibleEntry].itemId;
                        partyId = datGetItemCount(PC_HERO, portalItem);
                        datSetItemCount(PC_HERO, portalItem, (s16)(partyId - 1));
                        datSetFlag(FLG_CAMP_PORTAL_ITEM_USED, 1);
                        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
                        return KWLNTASK_STOP;
                    }
                    sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_ERROR);
                } else if (work->effectKind == 0) {
                    result = h_campItemUseSelectedOnTarget(work->itemList, work->selectedSlot);
                    if (result != 0) {
                        sdkSndStartStream(HSND_BANK_BATTLE_SE, 0, 3, 1);
                        work->state = CAMP_ITEM_CLOSE_TARGETS;
                    } else {
                        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_ERROR);
                    }
                } else {
                    result = h_campItemUseSelectedOnTarget(work->itemList, work->selectedSlot);
                    if (result != 0) {
                        sdkSndStartStream(HSND_BANK_BATTLE_SE, 0, 3, 1);
                        work->state = CAMP_ITEM_CLOSE_TARGETS;
                    } else {
                        sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_ERROR);
                    }
                }
            } else if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) != 0) {
                sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
                work->state = CAMP_ITEM_CLOSE_TARGETS;
            } else {
                u32 directionPressed = true;
                if (((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_UP) == 0) &&
                    ((gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_UP) == 0)) {
                    directionPressed = false;
                }
                if (directionPressed) {
                    if (index != -2) {
                        if (index != 0) {
                            work->selectedSlot--;
                        } else {
                            if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_UP) != 0 ||
                                (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_UP) != 0) {
                                work->selectedSlot = work->visibleCount - 1;
                            }
                        }
                    }
                } else {
                    u32 down = (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_DOWN) != 0 ||
                                   (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_DOWN) != 0;
                    if (down && index != -2) {
                        if (index != work->visibleCount - 1) {
                            work->selectedSlot++;
                        } else {
                            if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_DOWN) != 0 ||
                                (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_DOWN) != 0) {
                                work->selectedSlot = 0;
                            }
                        }
                    }
                }
            }
            if (index != work->selectedSlot) {
                sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                h_campItemMoveTargetHighlight(work, index);
            }
        }
        break;
    case CAMP_ITEM_CLOSE_TARGETS:
        for (index = 0; index < 0x50; index++) {
            drawItems = campEquipmentDrawItems(work);
            row = campMenuItemAt(drawItems, index);
            if (row->active != 0) {
                if (h_permixefcStepTransition(row) != 0) {
                    h_campItemDrawRecord(campMenuItemAt(campEquipmentDrawItems(work), index), index, work);
                }
            }
        }
        result = h_campRequestRootMenuTransition(sCampMenuTask, CAMP_PAGE_ITEMS);
        if (result != 0) {
            h_campItemCloseTargetList(work);
            work->state = CAMP_ITEM_ITEMS;
        }
        break;
    case CAMP_ITEM_OPEN_PERSONA_TARGETS:
        for (index = 0; index < 0x50; index++) {
            drawItems = campEquipmentDrawItems(work);
            row = campMenuItemAt(drawItems, index);
            if (row->active != 0) {
                if (h_permixefcStepTransition(row) != 0) {
                    h_campItemDrawRecord(campMenuItemAt(campEquipmentDrawItems(work), index), index, work);
                }
            }
        }
        result = h_campRequestRootMenuTransition(sCampMenuTask, CAMP_PAGE_ITEM_TARGETS);
        if (result != 0) {
            h_campItemOpenPersonaTargetList(work);
            work->state = CAMP_ITEM_PERSONA_TARGETS;
        }
        break;
    case CAMP_ITEM_PERSONA_TARGETS:
        complete = true;
        {
            s32 rowIndex;
            for (rowIndex = 0; rowIndex < 0x50; rowIndex++) {
                drawItems = campEquipmentDrawItems(work);
                row = campMenuItemAt(drawItems, rowIndex);
                if (row->active != 0) {
                    if (h_permixefcStepTransition(row) != 0) {
                        h_campItemDrawRecord(campMenuItemAt(campEquipmentDrawItems(work), rowIndex), rowIndex, work);
                    }
                    if (campMenuItemAt(campEquipmentDrawItems(work), rowIndex)->current !=
                        campMenuItemAt(campEquipmentDrawItems(work), rowIndex)->target) {
                        complete = false;
                    }
                }
            }
        }
        if (complete) {
            s32 previousSlot = work->highlightedSlot;
            if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) != 0) {
                consumable = datGetSkillCardRecord(sCampSelectedConsumable);
                persona = datPersonaGetHeroPersona(work->highlightedSlot);
                appliedAny = false;
                result = datIsStatBoostSkill((u16)consumable->effectId);
                if (result != 0) {
                    s32 statIndex;
                    for (statIndex = 0; statIndex < 5; statIndex = statIndex + 1) {
                        bonus = datGetStatBoostAmount((u16)consumable->effectId, (u8)statIndex);

                        if (bonus != 0) {
                            currentStat = datPersonaGetTotalStat(persona, (u16)statIndex);
                            if (currentStat != 99) {
                                if (currentStat + bonus > 99) {
                                    /* Retail adds the excess rather than subtracting it. */
                                    bonus += currentStat - 99;
                                }
                                persona->bonusStats[statIndex] += bonus;
                                appliedAny = true;
                            }
                        }
                    }
                    if (appliedAny) {
                        s32* valueSlot;
                        CampEquipmentDetailEntry* entries;
                        itemList = work->itemList;
                        nextEntry = itemList->selectedEntry + itemList->firstVisibleEntry;
                        entries = itemList->entries;
                        valueSlot = &entries[nextEntry].value;
                        itemId = *valueSlot;
                        if (itemId == 1) {
                            datSetItemCount(PC_HERO, sCampSelectedConsumable, 0);
                            for (; nextEntry < itemList->entryCount - 1; nextEntry++) {
                                itemList->entries[nextEntry] = itemList->entries[nextEntry + 1];
                            }
                            itemList->entries[itemList->entryCount].itemId = 0xffffffff;
                            itemList->entries[itemList->entryCount].value = 0;
                            itemId = itemList->entryCount;
                            nextEntry = itemId - 1;
                            itemList->entryCount = nextEntry;
                            if (nextEntry == 0) {
                                itemList->firstVisibleEntry = 0;
                                itemList->selectedEntry = 0;
                            } else if (itemList->selectedEntry >= nextEntry) {
                                itemList->selectedEntry = nextEntry - 1;
                                itemList->firstVisibleEntry = 0;
                            } else if (nextEntry < 5) {
                                itemList->firstVisibleEntry = 0;
                            } else if (nextEntry - 5 < itemList->firstVisibleEntry) {
                                itemList->firstVisibleEntry = nextEntry - 5;
                            }
                        } else {
                            *valueSlot = itemId - 1;
                            datSetItemCount(PC_HERO, sCampSelectedConsumable, (u16)*valueSlot);
                        }
                    }
                }
                if (appliedAny) {
                    sdkSndStartStream(HSND_BANK_BATTLE_SE, 0, 3, 1);
                    work->state = CAMP_ITEM_CLOSE_PERSONA_TARGETS;
                } else {
                    sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_ERROR);
                }
            } else if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) != 0) {
                sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
                work->state = CAMP_ITEM_CLOSE_PERSONA_TARGETS;
            } else {
                u32 directionPressed = true;
                if (((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_UP) == 0) &&
                    ((gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_UP) == 0)) {
                    directionPressed = false;
                }
                if (directionPressed) {
                    if (previousSlot != 0) {
                        work->highlightedSlot = work->highlightedSlot - 1;
                    } else {
                        u32 wrap = (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_UP) != 0 ||
                                   (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_UP) != 0;
                        if (wrap) {
                            work->highlightedSlot = work->listCount - 1;
                        }
                    }
                } else {
                    u32 down = (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_DOWN) != 0 ||
                               (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_DOWN) != 0;
                    if (down) {
                        if (previousSlot != work->listCount - 1) {
                            work->highlightedSlot = work->highlightedSlot + 1;
                        } else {
                            u32 wrap = (gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_DOWN) != 0 ||
                                       (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_DOWN) != 0;
                            if (wrap) {
                                work->highlightedSlot = 0;
                            }
                        }
                    }
                }
            }
            if (work->highlightedSlot != previousSlot) {
                sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                h_campItemMovePersonaTargetHighlight(work, previousSlot);
            }
        }
        break;
    case CAMP_ITEM_CLOSE_PERSONA_TARGETS:
        for (index = 0; index < 0x50; index++) {
            drawItems = campEquipmentDrawItems(work);
            row = campMenuItemAt(drawItems, index);
            if (row->active != 0) {
                if (h_permixefcStepTransition(row) != 0) {
                    h_campItemDrawRecord(campMenuItemAt(campEquipmentDrawItems(work), index), index, work);
                }
            }
        }
        result = h_campRequestRootMenuTransition(sCampMenuTask, CAMP_PAGE_ITEMS);
        if (result != 0) {
            h_campItemClosePersonaTargetList(work);
            work->state = CAMP_ITEM_ITEMS;
        }
        break;
    case CAMP_ITEM_OPEN_ITEMS_FROM_EQUIPMENT:
        for (index = 0; index < 0x28; index++) {
            drawItems = work->equipmentRecords;
            row = campMenuItemAt(drawItems, index);
            if (row->active != 0) {
                if (h_permixefcStepTransition(row) != 0) {
                    h_campItemDrawEquipmentRecord(campMenuItemAt(work->equipmentRecords, index), index, work);
                }
            }
        }
        result = h_campRequestRootMenuTransition(sCampMenuTask, CAMP_PAGE_ITEMS);
        if (result != 0) {
            h_campItemSwitchEquipmentToItems(work);
            work->state = CAMP_ITEM_WAIT_ITEMS_FROM_EQUIPMENT;
        }
        break;
    case CAMP_ITEM_WAIT_ITEMS_FROM_EQUIPMENT:
        complete = true;
        {
            s32 rowIndex;
            for (rowIndex = 0; rowIndex < 0x28; rowIndex++) {
                drawItems = work->equipmentRecords;
                row = campMenuItemAt(drawItems, rowIndex);
                if (row->active != 0) {
                    if (h_permixefcStepTransition(row) != 0) {
                        h_campItemDrawEquipmentRecord(campMenuItemAt(work->equipmentRecords, rowIndex), rowIndex, work);
                    }
                    if (campMenuItemAt(work->equipmentRecords, rowIndex)->current !=
                        campMenuItemAt(work->equipmentRecords, rowIndex)->target) {
                        complete = false;
                    }
                }
            }
        }
        if (complete) {
            work->state = CAMP_ITEM_ITEMS;
        }
        {
            s32 rowIndex;
            for (rowIndex = 0; rowIndex < 0x50; rowIndex++) {
                drawItems = campEquipmentDrawItems(work);
                row = campMenuItemAt(drawItems, rowIndex);
                if (row->active != 0) {
                    if (h_permixefcStepTransition(row) != 0) {
                        h_campItemDrawRecord(campMenuItemAt(campEquipmentDrawItems(work), rowIndex), rowIndex, work);
                    }
                }
            }
        }
        break;
    case CAMP_ITEM_OPEN_ITEMS_FROM_KEY_ITEMS:
        for (index = 0; index < 0x28; index++) {
            drawItems = work->keyItemRecords;
            row = campMenuItemAt(drawItems, index);
            if (row->active != 0) {
                if (h_permixefcStepTransition(row) != 0) {
                    h_campItemDrawKeyItemRecord(campMenuItemAt(work->keyItemRecords, index), index, work);
                }
            }
        }
        result = h_campRequestRootMenuTransition(sCampMenuTask, CAMP_PAGE_ITEMS);
        if (result != 0) {
            h_campItemSwitchKeyItemsToItems(work);
            work->state = CAMP_ITEM_WAIT_ITEMS_FROM_KEY_ITEMS;
        }
        break;
    case CAMP_ITEM_WAIT_ITEMS_FROM_KEY_ITEMS:
        complete = true;
        {
            s32 rowIndex;
            for (rowIndex = 0; rowIndex < 0x28; rowIndex++) {
                drawItems = work->keyItemRecords;
                row = campMenuItemAt(drawItems, rowIndex);
                if (row->active != 0) {
                    if (h_permixefcStepTransition(row) != 0) {
                        h_campItemDrawKeyItemRecord(campMenuItemAt(work->keyItemRecords, rowIndex), rowIndex, work);
                    }
                    if (campMenuItemAt(work->keyItemRecords, rowIndex)->current !=
                        campMenuItemAt(work->keyItemRecords, rowIndex)->target) {
                        complete = false;
                    }
                }
            }
        }
        if (complete) {
            work->state = CAMP_ITEM_ITEMS;
        }
        {
            s32 rowIndex;
            for (rowIndex = 0; rowIndex < 0x50; rowIndex++) {
                drawItems = campEquipmentDrawItems(work);
                row = campMenuItemAt(drawItems, rowIndex);
                if (row->active != 0) {
                    if (h_permixefcStepTransition(row) != 0) {
                        h_campItemDrawRecord(campMenuItemAt(campEquipmentDrawItems(work), rowIndex), rowIndex, work);
                    }
                }
            }
        }
        break;
    case CAMP_ITEM_OPEN_EQUIPMENT:
        for (index = 0; index < 0x50; index++) {
            drawItems = campEquipmentDrawItems(work);
            row = campMenuItemAt(drawItems, index);
            if (row->active != 0) {
                if (h_permixefcStepTransition(row) != 0) {
                    h_campItemDrawRecord(campMenuItemAt(campEquipmentDrawItems(work), index), index, work);
                }
            }
        }
        result = h_campRequestRootMenuTransition(sCampMenuTask, CAMP_PAGE_ITEM_EQUIPMENT);
        if (result != 0) {
            h_campItemSwitchItemsToEquipment(work);
            work->state = CAMP_ITEM_WAIT_EQUIPMENT;
        }
        break;
    case CAMP_ITEM_WAIT_EQUIPMENT:
        complete = true;
        {
            s32 rowIndex;
            for (rowIndex = 0; rowIndex < 0x50; rowIndex++) {
                drawItems = campEquipmentDrawItems(work);
                row = campMenuItemAt(drawItems, rowIndex);
                if (row->active != 0) {
                    if (h_permixefcStepTransition(row) != 0) {
                        h_campItemDrawRecord(campMenuItemAt(campEquipmentDrawItems(work), rowIndex), rowIndex, work);
                    }
                    if (campMenuItemAt(campEquipmentDrawItems(work), rowIndex)->current !=
                        campMenuItemAt(campEquipmentDrawItems(work), rowIndex)->target) {
                        complete = false;
                    }
                }
            }
        }
        if (complete) {
            work->state = CAMP_ITEM_EQUIPMENT;
        }
        {
            s32 rowIndex;
            for (rowIndex = 0; rowIndex < 0x28; rowIndex++) {
                drawItems = work->equipmentRecords;
                row = campMenuItemAt(drawItems, rowIndex);
                if (row->active != 0) {
                    if (h_permixefcStepTransition(row) != 0) {
                        h_campItemDrawEquipmentRecord(campMenuItemAt(work->equipmentRecords, rowIndex), rowIndex, work);
                    }
                }
            }
        }
        break;
    case CAMP_ITEM_EQUIPMENT:
        complete = true;
        {
            s32 rowIndex;
            for (rowIndex = 0; rowIndex < 0x28; rowIndex++) {
                drawItems = work->equipmentRecords;
                row = campMenuItemAt(drawItems, rowIndex);
                if (row->active != 0) {
                    if (h_permixefcStepTransition(row) != 0) {
                        h_campItemDrawEquipmentRecord(campMenuItemAt(work->equipmentRecords, rowIndex), rowIndex, work);
                    }
                    if (campMenuItemAt(work->equipmentRecords, rowIndex)->current !=
                        campMenuItemAt(work->equipmentRecords, rowIndex)->target) {
                        complete = false;
                    }
                }
            }
        }
        if (complete) {
            if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) != 0) {
                sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
                titleOrigin.x = 0.0f;
                titleOrigin.y = 0.0f;
                h_permixefcStartTransition(&work->title, GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, titleOrigin, titleOrigin, 0, 0,
                              100.0f, 0, 10);
                h_campItemCloseEquipmentTab(work);
                work->state = CAMP_ITEM_CLOSE_EQUIPMENT;
            } else if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_SQUARE) != 0) {
                sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
                work->state = CAMP_ITEM_OPEN_EQUIP_PROMPT;
            } else {
                u32 left = (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) != 0;
                if (!left) {
                    left = (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_LEFT) != 0;
                }
                if (left) {
                    work->state = CAMP_ITEM_OPEN_ITEMS_FROM_EQUIPMENT;
                } else {
                    u32 right = (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) != 0 ||
                                (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_RIGHT) != 0;
                    if (right) {
                        work->state = CAMP_ITEM_OPEN_KEY_ITEMS_FROM_EQUIPMENT;
                    } else {
                        equipmentList = work->equipmentList;
                        h_campUpdatePagedCursor(equipmentList->entryCount, 5,
                                                &equipmentList->firstVisibleEntry,
                                                &equipmentList->selectedEntry);
                    }
                }
            }
        }
        break;
    case CAMP_ITEM_OPEN_EQUIP_PROMPT:
        for (index = 0; index < 0x28; index++) {
            drawItems = work->equipmentRecords;
            row = campMenuItemAt(drawItems, index);
            if (row->active != 0) {
                if (h_permixefcStepTransition(row) != 0) {
                    h_campItemDrawEquipmentRecord(campMenuItemAt(work->equipmentRecords, index), index, work);
                }
            }
        }
        equipmentList = work->equipmentList;
        result = equipmentList->entries[equipmentList->firstVisibleEntry + equipmentList->selectedEntry]
                     .sourceIndex;
        partyId = datGetEquipmentIdx(PC_HERO, EQUIPMENT_TYPE_WEAPON);
        if (result == partyId || result == datGetEquipmentIdx(PC_HERO, EQUIPMENT_TYPE_ARMOR) ||
            result == datGetEquipmentIdx(PC_HERO, EQUIPMENT_TYPE_BOOTS) || result == datGetEquipmentIdx(PC_HERO, EQUIPMENT_TYPE_ACCESSORY)) {
            nmMesWindowRequestCurrentMessage(6);
            work->state = CAMP_ITEM_WAIT_EQUIP_NOTICE;
        } else {
            nmMesWindowRequestCurrentMessage(5);
            nmMesWindowQueueCurrentChoice(0);
            nmMesWindowSetCurrentDefaultChoice(0);
            work->state = CAMP_ITEM_WAIT_EQUIP_PROMPT;
        }
        break;
    case CAMP_ITEM_WAIT_EQUIP_NOTICE:
        for (index = 0; index < 0x28; index++) {
            drawItems = work->equipmentRecords;
            row = campMenuItemAt(drawItems, index);
            if (row->active != 0) {
                if (h_permixefcStepTransition(row) != 0) {
                    h_campItemDrawEquipmentRecord(campMenuItemAt(work->equipmentRecords, index), index, work);
                }
            }
        }
        result = nmMesWindowCurrentOpenState();
        if (result == 0) {
            nmMesWindowReleaseCurrent();
            work->state = CAMP_ITEM_EQUIPMENT;
        }
        break;
    case CAMP_ITEM_WAIT_EQUIP_PROMPT:
        for (index = 0; index < 0x28; index++) {
            drawItems = work->equipmentRecords;
            row = campMenuItemAt(drawItems, index);
            if (row->active != 0) {
                if (h_permixefcStepTransition(row) != 0) {
                    h_campItemDrawEquipmentRecord(campMenuItemAt(work->equipmentRecords, index), index, work);
                }
            }
        }
        result = nmMesWindowCurrentOpenState();
        if (result == 0) {
            result = nmMesWindowGetCurrentChoice();
            switch (result) {
            case 0:
                h_campItemDiscardSelectedEquipment(work->equipmentList);
                break;
            case 1:
                break;
            }
            nmMesWindowReleaseCurrent();
            work->state = CAMP_ITEM_EQUIPMENT;
        }
        break;
    case CAMP_ITEM_CLOSE_EQUIPMENT:
        complete = true;
        {
            s32 rowIndex;
            for (rowIndex = 0; rowIndex < 0x28; rowIndex++) {
                drawItems = work->equipmentRecords;
                row = campMenuItemAt(drawItems, rowIndex);
                if (row->active != 0) {
                    if (h_permixefcStepTransition(row) != 0) {
                        h_campItemDrawEquipmentRecord(campMenuItemAt(work->equipmentRecords, rowIndex), rowIndex, work);
                    }
                    if (campMenuItemAt(work->equipmentRecords, rowIndex)->current !=
                        campMenuItemAt(work->equipmentRecords, rowIndex)->target) {
                        complete = false;
                    }
                }
            }
        }
        if (complete) {
            return KWLNTASK_STOP;
        }
        break;
    case CAMP_ITEM_OPEN_EQUIPMENT_FROM_KEY_ITEMS:
        for (index = 0; index < 0x28; index++) {
            drawItems = work->keyItemRecords;
            row = campMenuItemAt(drawItems, index);
            if (row->active != 0) {
                if (h_permixefcStepTransition(row) != 0) {
                    h_campItemDrawKeyItemRecord(campMenuItemAt(work->keyItemRecords, index), index, work);
                }
            }
        }
        result = h_campRequestRootMenuTransition(sCampMenuTask, CAMP_PAGE_ITEM_EQUIPMENT);
        if (result != 0) {
            h_campItemSwitchKeyItemsToEquipment(work);
            work->state = CAMP_ITEM_WAIT_EQUIPMENT_FROM_KEY_ITEMS;
        }
        break;
    case CAMP_ITEM_WAIT_EQUIPMENT_FROM_KEY_ITEMS:
        complete = true;
        {
            s32 rowIndex;
            for (rowIndex = 0; rowIndex < 0x28; rowIndex++) {
                drawItems = work->keyItemRecords;
                row = campMenuItemAt(drawItems, rowIndex);
                if (row->active != 0) {
                    if (h_permixefcStepTransition(row) != 0) {
                        h_campItemDrawKeyItemRecord(campMenuItemAt(work->keyItemRecords, rowIndex), rowIndex, work);
                    }
                    if (campMenuItemAt(work->keyItemRecords, rowIndex)->current !=
                        campMenuItemAt(work->keyItemRecords, rowIndex)->target) {
                        complete = false;
                    }
                }
            }
        }
        if (complete) {
            work->state = CAMP_ITEM_EQUIPMENT;
        }
        {
            s32 rowIndex;
            for (rowIndex = 0; rowIndex < 0x28; rowIndex++) {
                drawItems = work->equipmentRecords;
                row = campMenuItemAt(drawItems, rowIndex);
                if (row->active != 0) {
                    if (h_permixefcStepTransition(row) != 0) {
                        h_campItemDrawEquipmentRecord(campMenuItemAt(work->equipmentRecords, rowIndex), rowIndex, work);
                    }
                }
            }
        }
        break;
    case CAMP_ITEM_OPEN_KEY_ITEMS_FROM_EQUIPMENT:
        for (index = 0; index < 0x28; index++) {
            drawItems = work->equipmentRecords;
            row = campMenuItemAt(drawItems, index);
            if (row->active != 0) {
                if (h_permixefcStepTransition(row) != 0) {
                    h_campItemDrawEquipmentRecord(campMenuItemAt(work->equipmentRecords, index), index, work);
                }
            }
        }
        result = h_campRequestRootMenuTransition(sCampMenuTask, CAMP_PAGE_ITEM_KEY_ITEMS);
        if (result != 0) {
            h_campItemSwitchEquipmentToKeyItems(work);
            work->state = CAMP_ITEM_WAIT_KEY_ITEMS_FROM_EQUIPMENT;
        }
        break;
    case CAMP_ITEM_WAIT_KEY_ITEMS_FROM_EQUIPMENT:
        complete = true;
        {
            s32 rowIndex;
            for (rowIndex = 0; rowIndex < 0x28; rowIndex++) {
                drawItems = work->equipmentRecords;
                row = campMenuItemAt(drawItems, rowIndex);
                if (row->active != 0) {
                    if (h_permixefcStepTransition(row) != 0) {
                        h_campItemDrawEquipmentRecord(campMenuItemAt(work->equipmentRecords, rowIndex), rowIndex, work);
                    }
                    if (campMenuItemAt(work->equipmentRecords, rowIndex)->current !=
                        campMenuItemAt(work->equipmentRecords, rowIndex)->target) {
                        complete = false;
                    }
                }
            }
        }
        if (complete) {
            work->state = CAMP_ITEM_KEY_ITEMS;
        }
        {
            s32 rowIndex;
            for (rowIndex = 0; rowIndex < 0x28; rowIndex++) {
                drawItems = work->keyItemRecords;
                row = campMenuItemAt(drawItems, rowIndex);
                if (row->active != 0) {
                    if (h_permixefcStepTransition(row) != 0) {
                        h_campItemDrawKeyItemRecord(campMenuItemAt(work->keyItemRecords, rowIndex), rowIndex, work);
                    }
                }
            }
        }
        break;
    case CAMP_ITEM_KEY_ITEMS:
        complete = true;
        {
            s32 rowIndex;
            for (rowIndex = 0; rowIndex < 0x28; rowIndex++) {
                drawItems = work->keyItemRecords;
                row = campMenuItemAt(drawItems, rowIndex);
                if (row->active != 0) {
                    if (h_permixefcStepTransition(row) != 0) {
                        h_campItemDrawKeyItemRecord(campMenuItemAt(work->keyItemRecords, rowIndex), rowIndex, work);
                    }
                    if (campMenuItemAt(work->keyItemRecords, rowIndex)->current !=
                        campMenuItemAt(work->keyItemRecords, rowIndex)->target) {
                        complete = false;
                    }
                }
            }
        }
        if (complete) {
            if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CIRCLE) != 0) {
                sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
                titleOrigin.x = 0.0f;
                titleOrigin.y = 0.0f;
                h_permixefcStartTransition(&work->title, GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, titleOrigin, titleOrigin, 0, 0,
                              100.0f, 0, 10);
                h_campItemCloseKeyItemsTab(work);
                work->state = CAMP_ITEM_CLOSE_KEY_ITEMS;
            } else {
                u32 directionPressed = true;
                if (((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_LEFT) == 0) &&
                    ((gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_LEFT) == 0)) {
                    directionPressed = false;
                }
                if (directionPressed) {
                    work->state = CAMP_ITEM_OPEN_EQUIPMENT_FROM_KEY_ITEMS;
                } else {
                    u32 right = (gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_RIGHT) != 0 ||
                                 (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_RIGHT) != 0;
                    if (right) {
                        work->state = CAMP_ITEM_OPEN_ITEMS_FROM_KEY_ITEMS;
                    } else {
                        itemList = work->keyItemList;
                        h_campUpdatePagedCursor(itemList->entryCount, 5, &itemList->firstVisibleEntry,
                                                &itemList->selectedEntry);
                    }
                }
            }
        }
        break;
    case CAMP_ITEM_CLOSE_KEY_ITEMS:
        complete = true;
        {
            s32 rowIndex;
            for (rowIndex = 0; rowIndex < 0x28; rowIndex++) {
                drawItems = work->keyItemRecords;
                row = campMenuItemAt(drawItems, rowIndex);
                if (row->active != 0) {
                    if (h_permixefcStepTransition(row) != 0) {
                        h_campItemDrawKeyItemRecord(campMenuItemAt(work->keyItemRecords, rowIndex), rowIndex, work);
                    }
                    if (campMenuItemAt(work->keyItemRecords, rowIndex)->current !=
                        campMenuItemAt(work->keyItemRecords, rowIndex)->target) {
                        complete = false;
                    }
                }
            }
        }
        if (complete) {
            return KWLNTASK_STOP;
        }
        break;
    case CAMP_ITEM_OPEN_KEY_ITEMS_FROM_ITEMS:
        for (index = 0; index < 0x50; index++) {
            drawItems = campEquipmentDrawItems(work);
            row = campMenuItemAt(drawItems, index);
            if (row->active != 0) {
                if (h_permixefcStepTransition(row) != 0) {
                    h_campItemDrawRecord(campMenuItemAt(campEquipmentDrawItems(work), index), index, work);
                }
            }
        }
        result = h_campRequestRootMenuTransition(sCampMenuTask, CAMP_PAGE_ITEM_KEY_ITEMS);
        if (result != 0) {
            h_campItemSwitchItemsToKeyItems(work);
            work->state = CAMP_ITEM_WAIT_KEY_ITEMS_FROM_ITEMS;
        }
        break;
    case CAMP_ITEM_WAIT_KEY_ITEMS_FROM_ITEMS:
        complete = true;
        {
            s32 rowIndex;
            for (rowIndex = 0; rowIndex < 0x50; rowIndex++) {
                drawItems = campEquipmentDrawItems(work);
                row = campMenuItemAt(drawItems, rowIndex);
                if (row->active != 0) {
                    if (h_permixefcStepTransition(row) != 0) {
                        h_campItemDrawRecord(campMenuItemAt(campEquipmentDrawItems(work), rowIndex), rowIndex, work);
                    }
                    if (campMenuItemAt(campEquipmentDrawItems(work), rowIndex)->current !=
                        campMenuItemAt(campEquipmentDrawItems(work), rowIndex)->target) {
                        complete = false;
                    }
                }
            }
        }
        if (complete) {
            work->state = CAMP_ITEM_KEY_ITEMS;
        }
        {
            s32 rowIndex;
            for (rowIndex = 0; rowIndex < 0x28; rowIndex++) {
                drawItems = work->keyItemRecords;
                row = campMenuItemAt(drawItems, rowIndex);
                if (row->active != 0) {
                    if (h_permixefcStepTransition(row) != 0) {
                        h_campItemDrawKeyItemRecord(campMenuItemAt(work->keyItemRecords, rowIndex), rowIndex, work);
                    }
                }
            }
        }
    }
    return NULL;
}
#pragma pop

#include "Camp/_h_camp_item.h"


// workData[2] holds the "camp/camp_item.pak" cdvd handle.
// FUN_0014ed20. Destroy callback of the "H_CampNewItem" (item screen) task
void h_campItemDestroyNewItemTask(KwlnTask* task)
{
    CampEquipmentPanelWork* work;
    MaestroBlobNode** slot;
    s32 i;

    work = task->workData;
    for (i = 0; i < 3; i++) {
        slot = &work->resources[i];
        if (*slot != NULL) {
            campD8FreeSpritePack(*slot);
            *slot = NULL;
            gCampScreenSprites[i] = NULL;
        }
    }
    if (work->cdvd != NULL) {
        H_Cdvd_Destroy(work->cdvd);
        work->cdvd = NULL;
    }
    if (work->itemList != NULL) {
        RwFree(work->itemList);
    }
    if (work->equipmentList != NULL) {
        RwFree(work->equipmentList);
    }
    if (work->keyItemList != NULL) {
        RwFree(work->keyItemList);
    }
    if (work->drawBuffer != NULL) {
        RwFree(work->drawBuffer);
    }
    if (work->equipmentRecords != NULL) {
        RwFree(work->equipmentRecords);
    }
    if (work->keyItemRecords != NULL) {
        RwFree(work->keyItemRecords);
    }
    RwFree(work);
}
/* Creates the "H_CampNewItem" task (the Item page, update h_campUpdateNewItemTask), requests camp/camp_item.pak and
 * starts it at state 2 (CAMP_ITEM_OPEN). */
// FUN_0014EE80
KwlnTask* h_campCreateNewItemTask(KwlnTask* parent, u32 priority)
{
    KwlnTask* task;
    CampEquipmentPanelWork* work;
    work = (CampEquipmentPanelWork*)RwCalloc(1, sizeof(CampEquipmentPanelWork), 0x40000);
    if (work == NULL) {
        return NULL;
    }
    task = kwlnTaskCreate(parent, "H_CampNewItem", priority,
                          h_campUpdateNewItemTask,
                          h_campItemDestroyNewItemTask, work);
    if (task == NULL) {
        return NULL;
    }
    work->cdvd = H_Cdvd_Request("camp/camp_item.pak", 1);
    work->state = 2;
    return task;
}

// FUN_0014EF60
void h_campStartItemFrameTransitions(CampSystemMenuWork* work)
{
    CampPair position;
    CampPair start2;
    CampPair start5;
    CampPair start4;
    CampPair start3;
    CampPair start1;

    position.x = 47.0f;
    position.y = -14.0f;
    h_permixefcStartTransition(&work->transitions[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, position, position, 0, 0, 100.0f, 0, 10);

    position.x = 590;
    position.y = 124.0f + (f32)(work->selectedRow * 33);
    start2 = position;
    start2.y -= 300.0f;
    h_permixefcStartTransition(&work->transitions[2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, start2, position, 0, 0, 100.0f, 0, 10);

    position.x = 394.0f;
    position.y = 125.0f;
    start1 = position;
    start1.y -= 600.0f;
    h_permixefcStartTransition(&work->transitions[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, start1, position, 0, 0, 100.0f, 0, 10);

    position.x = 402.0f;
    position.y = 126.0f;
    start3 = position;
    start3.x += 300.0f;
    h_permixefcStartTransition(&work->transitions[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, start3, position, 0, 0, 100.0f, 0, 10);

    position.x = 321;
    position.y = 15.0f;
    start4 = position;
    start4.y -= 300.0f;
    work->transitions[4].fade = 0;
    h_permixefcStartTransition(&work->transitions[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_NONE, start4, position, 0, 0, 100.0f, 4, 7);

    position.x = 355;
    position.y = 124.0f;
    start5 = position;
    start5.y -= 300.0f;
    work->transitions[5].fade = 0;
    h_permixefcStartTransition(&work->transitions[5], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, start5, position, 0, 0, 100.0f, 0, 7);

    // Retail clears transition 5 alpha again at 0014f268.
    position.x = 47.0f;
    position.y = 385;
    work->transitions[5].fade = 0;
    h_permixefcStartTransition(&work->transitions[6], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, position, position, 0, 0, 100.0f, 0, 10);

    position.x = 392.0f;
    position.y = 385;
    h_permixefcStartTransition(&work->transitions[7], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_IN, position, position, 0, 0, 100.0f, 0, 10);
}

// FUN_0014F320
void h_campStartItemFrameFadeOut(CampSystemMenuWork* work)
{
    CampPair position;
    CampPair firstStart;
    CampPair secondStart;

    position = work->transitions[0].endPos;
    h_permixefcStartTransition(&work->transitions[0], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);

    position.x = 590;
    position.y = 124.0f + (f32)(work->selectedRow * 33);
    h_permixefcStartTransition(&work->transitions[2], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);

    position.x = 394.0f;
    position.y = 125.0f;
    h_permixefcStartTransition(&work->transitions[1], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);

    position.x = 402.0f;
    position.y = 126.0f;
    h_permixefcStartTransition(&work->transitions[3], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);

    position.x = 321;
    position.y = 15.0f;
    firstStart = position;
    position.y += 600.0f;
    work->transitions[4].fade = 0;
    h_permixefcStartTransition(&work->transitions[4], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, firstStart, position, 0, 0, 100.0f, 0, 10);

    position.x = 355;
    position.y = 124.0f;
    secondStart = position;
    position.y += 600.0f;
    work->transitions[5].fade = 0;
    h_permixefcStartTransition(&work->transitions[5], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, secondStart, position, 0, 0, 100.0f, 0, 10);

    // Retail clears the transition 5 alpha again at 0014f5bc and 0014f620.
    position.x = 47.0f;
    position.y = 385;
    work->transitions[5].fade = 0;
    h_permixefcStartTransition(&work->transitions[6], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);

    position.x = 392.0f;
    position.y = 385;
    work->transitions[5].fade = 0;
    h_permixefcStartTransition(&work->transitions[7], GS_TRANSITION_DRAW_NONE, GS_TRANSITION_POS_EASE_OUT, GS_TRANSITION_FADE_OUT, position, position, 0, 0, 100.0f, 0, 10);
}
#pragma schedule reset
#pragma schedule reset

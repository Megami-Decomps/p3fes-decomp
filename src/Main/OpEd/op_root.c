#include "Main/Game/game_support.h"
#include "Main/OpEd/op_root.h"
#include "Kernel/h_memcard.h"
#include "Kernel/h_fileSetup.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "include_asm.h"
#include "Kosaka/k_assert.h"
#include "Camp/h_camp.h"
#include "Main/OpEd/op_res.h"

#include "Main/Game/gm_root.h"
#include "rw/rwplcore.h"
#include "h_pad.h"
#include "Kernel/Kwln/kwln.h"
#include "h_fade.h"
#include "Kernel/h_malloc.h"
#include "h_snd.h"
#include "h_sfdply.h"
#include "Main/Battle/Panel/op_title.h"
#include "Event/Fcl/fclRound2Ids.h"
void opRootStartLoadGame(void);
void opRootStartConfigMenu(void);
void opRootEnterMainMenu(void);
u32 clndReturnZeroStub(void);
void clndBeforeGameOverCalendarRestartStub(void);
KwlnTask* bootupCheckMemcardCreateTask(KwlnTask* parentTask);
void* opRootUpdateTask(KwlnTask* task);
void* opRootUpdateDrawTask(KwlnTask* task);
void opRootDestroyTask(KwlnTask* task);
extern void opResInit(OpResWork* work);
extern void opLogoInit();      /* op logo task */
extern void opTitleInit();   /* op title task */
extern void opWaitInit();      /* op wait task */
extern void opMenuInit();      /* op menu task */
extern void opFadeInit();     /* op fade task */
extern void opFadeSetColor(const RwRGBA* color);
extern void opFadeIn();
extern void opFadeOut(void);
extern void H_Fade_SetDuration(s16 duration);


/* OpRootWork::mode: the 19-mode machine of the opening root (opRootUpdateMode is `switch (work->mode)` over exactly 0..18). 17 of the 19 modes were seen in the w5 runs
 * (modes 2 / 3, the start-up disc check task, never: gMcAllowBootCheckShortcuts was already set); the `title=N` atom of the state logs is this word (u-title shows 0, 1, 4, 5,
 * 6, 8, 17, 18, 9, 15, 14, 16, 10 in that order). gm_root reads the root's result: 0 = a new game (clndCreateNewGameTask), 1 = continue (clndCreateTask). */
typedef enum OpRootMode
{
    OPROOT_MODE_LOGO             = 0, /* waits for the logo resources then opLogoStartRaster */
    OPROOT_MODE_LOGO_WAIT        = 1, /* while opLogoIsRunning; then opFadeOut and mode 4 (or 2 when gMcAllowBootCheckShortcuts is 0) */
    OPROOT_MODE_CHECK_START      = 2, /* creates the H_TstDvdChkDraw disc check task (a drive poll and cdrom0 directory scans, h_fileSetup.c): not a memory card scan */
    OPROOT_MODE_CHECK_WAIT       = 3, /* task destroyed -> gMcAllowBootCheckShortcuts = 1 (the shared completion word, which does not make this a memory card scan) */
    OPROOT_MODE_MOVIE_START      = 4, /* opResDestroyLogo, starts the H_SfdPlay movie (ids 0x23 / 1 alternately) */
    OPROOT_MODE_MOVIE_WAIT       = 5, /* waits for the movie task, then opFadeIn + the title resources request */
    OPROOT_MODE_TITLE_LOAD       = 6, /* opResCheckRequestTitle == 0 -> opWaitStart, BGM 0x73, mode 8 */
    OPROOT_MODE_EXIT_NEW_GAME    = 7, /* waits for the fade-out and ends the root (result 0 = new game: gm_root clndCreateNewGameTask) */
    OPROOT_MODE_TITLE            = 8, /* the title screen with the wait scene; a button opens the game list (0x11) */
    OPROOT_MODE_MAIN_MENU        = 9, /* the 4-item list: 0 load, 1 new game, 2 config, 3 back to the game list */
    OPROOT_MODE_IDLE_RESTART     = 10, /* idle timeout (450 frames) after the fade to black: opRootRestartOpening */
    OPROOT_MODE_LOAD_WAIT        = 11, /* waits for the memory card window; a loaded save -> result 1 (continue), else fade in and mode 13 */
    OPROOT_MODE_LOAD_START       = 12, /* after the fade-out: opRootStartLoadGame */
    OPROOT_MODE_LOAD_RETURN      = 13, /* fade-in done -> opRootEnterMainMenu */
    OPROOT_MODE_CONFIG_WAIT      = 14, /* while OpRootWork.flags bit 4 (the config task) is set, then mode 16 */
    OPROOT_MODE_CONFIG_START     = 15, /* opRootStartConfigMenu */
    OPROOT_MODE_CONFIG_RETURN    = 16, /* opRootEnterMainMenu */
    OPROOT_MODE_GAME_SELECT      = 17, /* the 2-item list: 0 The Journey (Honpen file setup), 1 The Answer (Gojitudan) */
    OPROOT_MODE_GAME_SELECT_WAIT = 18 /* waits for the file setup task, kwlnInitGameData, back to the main menu */
} OpRootMode;

/* OpRootWork::selectedItem while the root is in OPROOT_MODE_GAME_SELECT: the row of the 2-item list. */
typedef enum OpRootGameItem
{
    OPROOT_GAME_JOURNEY = 0, /* hmallocCreateHonpenFileSetupTask -> datSetScenarioMode(0) */
    OPROOT_GAME_ANSWER  = 1 /* hmallocCreateGojitudanFileSetupTask -> datSetScenarioMode(1) */
} OpRootGameItem;

/* Work area of the opening/ending root task (0x4530 bytes, filled by opRootCreateTask). */
typedef struct OpRootWork
{
    u32 flags;             // 0x0000. 1 running, 2 waiting on memcardTask, 4 waiting on configMenuTask, 8 menu key latch
    s32 mode;              // 0x0004
    KwlnTask* task;        // 0x0008
    KwlnTask* drawTask;    // 0x000c
    KwlnTask* memcardTask; // 0x0010. The memory-card process task (mcCreateProcTask, started by opRootStartLoadGame); opRootUpdateMode waits on it with kwlnTaskExists while flags & 2
    KwlnTask* movieTask;   // 0x0014. The opening movie task (mode 4 starts it, mode 5 waits for it with kwlnTaskExists)
    KwlnTask* configMenuTask; // 0x0018. The config menu draw task (h_campSystemCreateConfigMenuDrawTask, started by opRootStartConfigMenu); waited on with kwlnTaskExists while flags & 4
    KwlnTask* fileSetupTask; // 0x001c. The HonpenFileSetup / GojitudanFileSetup task (mode 0x11 starts it, mode 0x12 waits for state 3)
    u8  resWork[0x60];     // 0x0020
    u8  logoWork[0x120];   // 0x0080
    u8  titleWork[0x1050]; // 0x01a0
    u8  waitWork[0x1180];  // 0x11f0
    u8  menuWork[0x2090];  // 0x2370
    u8  fadeWork[0x120];   // 0x4400
    s32 selectedItem;      // 0x4520. Selected menu item: the pad moves it, opRootUpdateMode switches on it (cases 0-3), opMenuSelectItem / opMenuSelectSecondItem take it as their index
    s32 idleFrames;        // 0x4524. Idle frames: counted up every frame, reset by every button use, compared with 0x1c2 (450) in three places
    u32 stage;             // 0x4528. 8 title, 9 and 0x11 menu
    KwlnTask* dvdCheckTask; // 0x452c. The H_TstDvdChkDraw task (mode 2 starts it, mode 3 waits for state 3)
} OpRootWork;              // 0x4530
static OpRootWork* sOpRoot; // 007ce388
static u8 sMovieToggle;     // 007ce384. Alternates the two opening movies

void opRootUpdateMode(void);
KwlnTask* mcCreateProcTask(KwlnTask* parentTask, u32 mode);
u8 H_Snd_PlayBgm(s16 id, s32 unused);
void opLogoDraw(void);
void opMenuDrawTitleRasters(void);
void opWaitDraw(void);
void opMenuDrawTitleSprite(void);
void opTitleDraw(void);
void opFadeDraw(void);
void H_Snd_StopBgm(void);
void opResDestroyTitle(void);
void opWaitStop(void);
void opMenuStop(void);
void opLogoShutdown(void);
void opTitleShutdown(void);
void opWaitShutdown(void);
void opMenuShutdown(void);
void opFadeShutdown(void);
void opResShutdown(void);
void H_Free(void* memory);
void opResDestroyLogo(void);
void opTitleStop(void);
u32 opLogoIsRunning(void);
void opRes00266dc0(void);
void opTitleSetup(void);
void opWaitStart(void);
u32 opWaitIsIntroRunning(void);
u32 opTitleIsTransitionActive(void);
u32 opWaitIsTimerRunning(void);
void opWaitSkipIntro(void);
void opTitleSkipIntro(void);
void opMenuStart(void);
void opWaitBeginOutro(void);
void opTitleStartOutro(void);
void gmRootSetResult(u32 result);
u32 opMenuIsIntroPlaying(void);
void opMenuShowGameList(void);
void opFadeStartIn(void);
u32 opFadeIsRunning(void);
void opMenuShowMainList(void);
void opLogoUpdate(void);
void opTitleUpdate(void);
void opWaitUpdate(void);
void opMenuUpdate(void);
void opFadeUpdate(void);
void opRootRestartOpening(void);
void opRootEnterGameSelectMenu(void);
void H_Snd_PlaySeCue(s32 bank, s32 cueSlot, s32 setNumber, s32 sequenceNumber);
/* Buttons that end the title's idle wait: every face and shoulder button, SELECT and START. */
#define OPROOT_TITLE_BUTTONS (HPAD_BTN_L2 | HPAD_BTN_R2 | HPAD_BTN_L1 | HPAD_BTN_R1 | HPAD_BTN_TRIANGLE | HPAD_BTN_CIRCLE | \
                              HPAD_BTN_CROSS | HPAD_BTN_SQUARE | HPAD_BTN_SELECT | HPAD_BTN_START)
#define OPROOT_ANY_BUTTON 0xf9ff /* every button but L3 and R3: any of them restarts the menu's idle timer */

/* The opening root's update: one case per OpRootMode (the logo, the start-up card scan, the opening movie, the title, the two menu lists
 * OPROOT_MODE_MAIN_MENU / OPROOT_MODE_GAME_SELECT, the exits and the tasks the menus start). */
// FUN_00265030
void opRootUpdateMode(void)
{
    OpRootWork* work;
    RwRGBA color;

    K_ASSERT(sOpRoot != NULL, 0x9a);
    work = sOpRoot;
    if ((~work->flags & 1) == 0)
    {
        if ((work->flags & OPROOT_FLAG_MEMCARD_TASK) && kwlnTaskExists(work->memcardTask) == 0)
        {
            work->flags &= ~2;
        }
        if ((work->flags & OPROOT_FLAG_CONFIG_TASK) && kwlnTaskExists(work->configMenuTask) == 0)
        {
            work->flags &= ~4;
        }
        switch (work->mode)
        {
        case OPROOT_MODE_LOGO:
            if (H_Fade_IsIdleOrHolding() != 0 && opResCheckRequestLogo() == 0)
            {
                opLogoStartRaster();
                work->mode = OPROOT_MODE_LOGO_WAIT;
            }
            break;
        case OPROOT_MODE_LOGO_WAIT:
            if (opLogoIsRunning() == 0)
            {
                opFadeOut();
                if (gMcAllowBootCheckShortcuts != 0)
                {
                    work->mode = OPROOT_MODE_MOVIE_START;
                }
                else
                {
                    work->mode = OPROOT_MODE_CHECK_START;
                }
            }
            break;
        case OPROOT_MODE_CHECK_START:
            work->dvdCheckTask = hmallocCreateTstDvdChkDrawTask(NULL);
            work->mode = OPROOT_MODE_CHECK_WAIT;
            break;
        case OPROOT_MODE_CHECK_WAIT:
            if (kwlnTaskGetState(work->dvdCheckTask) == KWLNTASK_STATE_DESTROY)
            {
                work->dvdCheckTask = NULL;
                gMcAllowBootCheckShortcuts = 1;
                work->mode = OPROOT_MODE_MOVIE_START;
            }
            break;
        case OPROOT_MODE_MOVIE_START:
            opRes00266dc0();
            if (sMovieToggle == 0)
            {
                work->movieTask = H_SfdPlay_CreateTask(work->task, HSFD_P3CTOP2);
                sMovieToggle = 1;
            }
            else
            {
                work->movieTask = H_SfdPlay_CreateTask(work->task, HSFD_P3CTOP);
                sMovieToggle = 0;
            }
            work->mode = OPROOT_MODE_MOVIE_WAIT;
            break;
        case OPROOT_MODE_MOVIE_WAIT:
            if (kwlnTaskExists(work->movieTask) == 0)
            {
                opFadeIn();
                opResRequestTitle();
                work->mode = OPROOT_MODE_TITLE_LOAD;
            }
            break;
        case OPROOT_MODE_TITLE_LOAD:
            if (opResCheckRequestTitle() == 0)
            {
                opFadeOut();
                opTitleSetup();
                opWaitStart();
                H_Snd_PlayBgm(HSND_BGM_MAIN_MENU, 1);
                work->idleFrames = 0;
                work->mode = OPROOT_MODE_TITLE;
            }
            break;
        case OPROOT_MODE_TITLE:
            if (opWaitIsIntroRunning() != 0 && opTitleIsTransitionActive() != 0 && opWaitIsTimerRunning() != 0)
            {
                if (HPAD_CHKBTN_JUSTPRESSED(HPAD_PORT_1, OPROOT_TITLE_BUTTONS))
                {
                    opWaitSkipIntro();
                    opTitleSkipIntro();
                }
            }
            else
            {
                if (work->idleFrames < 0x1c2)
                {
                    work->idleFrames++;
                }
                else
                {
                    color.r = 0;
                    color.g = 0;
                    color.b = 0;
                    color.a = 0xff;
                    opFadeSetColor(&color);
                    opFadeStartIn();
                    work->stage = work->mode;
                    work->mode = OPROOT_MODE_IDLE_RESTART;
                    break;
                }
                if (HPAD_CHKBTN_JUSTPRESSED(HPAD_PORT_1, OPROOT_TITLE_BUTTONS))
                {
                    opMenuStart();
                    opWaitBeginOutro();
                    opTitleStartOutro();
                    work->selectedItem = 0;
                    H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
                    opRootEnterGameSelectMenu();
                }
            }
            break;
        case OPROOT_MODE_MAIN_MENU:
        {
            s32 handled;

            if (opMenuIsIntroPlaying() != 0)
            {
                break;
            }
            if (work->idleFrames < 0x1c2)
            {
                work->idleFrames++;
            }
            else
            {
                color.r = 0;
                color.g = 0;
                color.b = 0;
                color.a = 0xff;
                opFadeSetColor(&color);
                opFadeStartIn();
                work->stage = work->mode;
                work->mode = OPROOT_MODE_IDLE_RESTART;
                break;
            }
            handled = 0;
            if (HPAD_CHKBTN_JUSTPRESSED(HPAD_PORT_1, HPAD_BTN_CROSS))
            {
                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
                switch (work->selectedItem)
                {
                case OPROOT_ITEM_NEW_GAME:
                    gmRootSetResult(0);
                    H_Fade_FadeOut();
                    H_Fade_SetType(HFADE_TRANSITION2);
                    H_Fade_SetDuration(0x14);
                    work->mode = OPROOT_MODE_EXIT_NEW_GAME;
                    break;
                case OPROOT_ITEM_LOAD_GAME:
                    H_Fade_FadeOut();
                    H_Fade_SetType(HFADE_TRANSITION2);
                    H_Fade_SetDuration(0x14);
                    H_Snd_StopBgm();
                    work->mode = OPROOT_MODE_LOAD_START;
                    break;
                case OPROOT_ITEM_CONFIG:
                    work->mode = OPROOT_MODE_CONFIG_START;
                    break;
                case OPROOT_ITEM_RETURN_TO_GAME_SELECT:
                    work->selectedItem = 0;
                    opMenuShowGameList();
                    opMenuSelectSecondItem(0);
                    work->mode = OPROOT_MODE_GAME_SELECT;
                    break;
                }
                handled = 1;
            }
            if ((gPads[HPAD_PORT_1].btn.pressed & OPROOT_ANY_BUTTON) || (gPads[HPAD_PORT_1].virtualBtn.pressed & OPROOT_ANY_BUTTON))
            {
                work->idleFrames = 0;
            }
            if (!(work->flags & OPROOT_FLAG_MENU_KEY_LATCH) ||
                (!(gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_UP) && !(gPads[HPAD_PORT_1].virtualBtn.pressed & HPAD_BTN_UP) &&
                 !(gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_DOWN) && !(gPads[HPAD_PORT_1].virtualBtn.pressed & HPAD_BTN_DOWN)))
            {
                work->flags &= ~8;
                if (handled == 0)
                {
                    if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_UP) || (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_UP))
                    {
                        if (work->selectedItem > 0)
                        {
                            work->selectedItem--;
                            if (work->selectedItem == 0)
                            {
                                work->flags |= OPROOT_FLAG_MENU_KEY_LATCH;
                            }
                        }
                        else
                        {
                            work->selectedItem = 3;
                        }
                        H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                        opMenuSelectItem(work->selectedItem);
                    }
                    else if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_DOWN) || (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_DOWN))
                    {
                        if (work->selectedItem < 3)
                        {
                            work->selectedItem++;
                            if (work->selectedItem == 3)
                            {
                                work->flags |= OPROOT_FLAG_MENU_KEY_LATCH;
                            }
                        }
                        else
                        {
                            work->selectedItem = 0;
                        }
                        H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                        opMenuSelectItem(work->selectedItem);
                    }
                }
            }
            break;
        }
        case OPROOT_MODE_IDLE_RESTART:
            if (opFadeIsRunning() == 0)
            {
                opRootRestartOpening();
            }
            break;
        case OPROOT_MODE_EXIT_NEW_GAME:
            if (H_Fade_IsIdleOrHolding() != 0)
            {
                work->flags &= ~1;
            }
            break;
        case OPROOT_MODE_LOAD_START:
            if (H_Fade_IsIdleOrHolding() != 0)
            {
                opRootStartLoadGame();
            }
            break;
        case OPROOT_MODE_LOAD_WAIT:
            if (!(work->flags & OPROOT_FLAG_MEMCARD_TASK))
            {
                if (gMcSaveLoaded != 0)
                {
                    gmRootSetResult(1);
                    work->flags &= ~1;
                }
                else
                {
                    H_Fade_FadeIn();
                    H_Fade_SetType(HFADE_TRANSITION2);
                    H_Fade_SetDuration(0x14);
                    work->mode = OPROOT_MODE_LOAD_RETURN;
                }
            }
            break;
        case OPROOT_MODE_LOAD_RETURN:
            if (H_Fade_IsIdleOrHolding() != 0)
            {
                opRootEnterMainMenu();
            }
            break;
        case OPROOT_MODE_CONFIG_START:
            opRootStartConfigMenu();
            break;
        case OPROOT_MODE_CONFIG_WAIT:
            if (!(work->flags & OPROOT_FLAG_CONFIG_TASK))
            {
                work->mode = OPROOT_MODE_CONFIG_RETURN;
            }
            break;
        case OPROOT_MODE_CONFIG_RETURN:
            opRootEnterMainMenu();
            break;
        case OPROOT_MODE_GAME_SELECT:
        {
            s32 handled;

            if (opMenuIsIntroPlaying() != 0)
            {
                break;
            }
            if (work->idleFrames < 0x1c2)
            {
                work->idleFrames++;
            }
            else
            {
                color.r = 0;
                color.g = 0;
                color.b = 0;
                color.a = 0xff;
                opFadeSetColor(&color);
                opFadeStartIn();
                work->stage = work->mode;
                work->mode = OPROOT_MODE_IDLE_RESTART;
                break;
            }
            handled = 0;
            if (HPAD_CHKBTN_JUSTPRESSED(HPAD_PORT_1, HPAD_BTN_CROSS))
            {
                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
                handled = 1;
                switch (work->selectedItem)
                {
                case OPROOT_GAME_JOURNEY:
                    work->fileSetupTask = hmallocCreateHonpenFileSetupTask();
                    break;
                default:
                    work->fileSetupTask = hmallocCreateGojitudanFileSetupTask();
                    break;
                }
                work->mode = OPROOT_MODE_GAME_SELECT_WAIT;
            }
            if ((gPads[HPAD_PORT_1].btn.pressed & OPROOT_ANY_BUTTON) || (gPads[HPAD_PORT_1].virtualBtn.pressed & OPROOT_ANY_BUTTON))
            {
                work->idleFrames = 0;
            }
            if (!(work->flags & OPROOT_FLAG_MENU_KEY_LATCH) ||
                (!(gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_UP) && !(gPads[HPAD_PORT_1].virtualBtn.pressed & HPAD_BTN_UP) &&
                 !(gPads[HPAD_PORT_1].btn.pressed & HPAD_BTN_DOWN) && !(gPads[HPAD_PORT_1].virtualBtn.pressed & HPAD_BTN_DOWN)))
            {
                work->flags &= ~8;
                if (handled == 0)
                {
                    if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_UP) || (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_UP))
                    {
                        if (work->selectedItem > 0)
                        {
                            work->selectedItem--;
                            if (work->selectedItem == 0)
                            {
                                work->flags |= OPROOT_FLAG_MENU_KEY_LATCH;
                            }
                        }
                        else
                        {
                            work->selectedItem = 1;
                        }
                        H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                        opMenuSelectSecondItem(work->selectedItem);
                    }
                    else if ((gPads[HPAD_PORT_1].btn.justPressedRepeat & HPAD_BTN_DOWN) || (gPads[HPAD_PORT_1].virtualBtn.justPressedRepeat & HPAD_BTN_DOWN))
                    {
                        if (work->selectedItem <= 0)
                        {
                            work->selectedItem++;
                            if (work->selectedItem == 1)
                            {
                                work->flags |= OPROOT_FLAG_MENU_KEY_LATCH;
                            }
                        }
                        else
                        {
                            work->selectedItem = 0;
                        }
                        H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                        opMenuSelectSecondItem(work->selectedItem);
                    }
                }
            }
            break;
        }
        case OPROOT_MODE_GAME_SELECT_WAIT:
            if (kwlnTaskGetState(work->fileSetupTask) == KWLNTASK_STATE_DESTROY)
            {
                kwlnInitGameData();
                work->selectedItem = 0;
                work->fileSetupTask = NULL;
                opMenuShowMainList();
                opMenuSelectItem(0);
                work->mode = OPROOT_MODE_MAIN_MENU;
            }
            break;
        }
        opResUpdate();
        opLogoUpdate();
        opTitleUpdate();
        opWaitUpdate();
        opMenuUpdate();
        opFadeUpdate();
    }
}

// FUN_00265b30
void opRootStartLoadGame(void)
{
    OpRootWork* work;

    K_ASSERT(sOpRoot != NULL, 0x9a);
    work = sOpRoot;
    gMcSaveLoaded = 0;
    gMcOtherGameSaveMode = 0;
    work->memcardTask = mcCreateProcTask(work->task, 0);
    work->flags |= OPROOT_FLAG_MEMCARD_TASK;
    work->mode = OPROOT_MODE_LOAD_WAIT;
}

// FUN_00265bb0
void opRootStartConfigMenu(void)
{
    OpRootWork* work;

    K_ASSERT(sOpRoot != NULL, 0x9a);
    work = sOpRoot;
    work->configMenuTask = h_campSystemCreateConfigMenuDrawTask(work->task);
    work->flags |= OPROOT_FLAG_CONFIG_TASK;
    work->mode = OPROOT_MODE_CONFIG_WAIT;
}

/* Creates the opening root: the 'op' task (update / destroy) with a 0x4530-byte work, the 'op draw' child,
 * initialises the logo, title, wait, menu and fade parts, starts the cover and requests the logo resources. */
// FUN_00265c20
KwlnTask* opRootCreateTask(KwlnTask* parent)
{
    KwlnTask* task;
    OpRootWork* work;
    OpRootWork* root;
    KwlnTask* child;
    u8 color[4];

    work = (OpRootWork*)H_Malloc(0x4530);
    task = kwlnTaskCreateWithAutoPriority(parent, KWLN_PRIO_GAME_ROOT_BASE, "op",
                        opRootUpdateTask, opRootDestroyTask, work);
    child = kwlnTaskInitEx("op draw", KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11, 1, 2,
                         opRootUpdateDrawTask, 0, 0);
    work->drawTask = child;
    kwlnTaskAddChild(task, child);
    work->flags = 0;
    work->task = task;
    opResInit((OpResWork*)work->resWork);
    opLogoInit(work->logoWork);
    opTitleInit(work->titleWork);
    opWaitInit(work->waitWork);
    opMenuInit(work->menuWork);
    opFadeInit(work->fadeWork);
    kwlnSetClearColor(0, 0, 0, 0xff);
    sOpRoot = work;
    K_ASSERT(work != NULL, 0x9a);
    root = sOpRoot;
    root->selectedItem = 0;
    color[0] = 0;
    color[1] = 0;
    color[2] = 0;
    color[3] = 0xff;
    opFadeSetColor((const RwRGBA*)color);
    opFadeIn();
    H_Fade_FadeIn();
    H_Fade_SetType(HFADE_TRANSITION2);
    H_Fade_SetDuration(10);
    opResRequestLogo();
    root->mode = OPROOT_MODE_LOGO;
    root->flags |= OPROOT_FLAG_RUNNING;
    return task;
}

// FUN_00265dc0
void* opRootUpdateTask(KwlnTask* task)
{
    opRootUpdateMode();
    K_ASSERT(sOpRoot != NULL, 0x9a);
    if ((sOpRoot->flags & OPROOT_FLAG_RUNNING) != 0) {
        return KWLNTASK_CONTINUE;
    }
    return KWLNTASK_STOP;
}

// FUN_00265e30
void* opRootUpdateDrawTask(KwlnTask* task)
{
    OpRootWork* work;

    K_ASSERT(sOpRoot != NULL, 0x9a);
    work = sOpRoot;
    if (work->mode != OPROOT_MODE_MOVIE_WAIT && (~work->flags & 1) == 0)
    {
        opLogoDraw();
        if (work->mode != OPROOT_MODE_LOAD_WAIT)
            opMenuDrawTitleRasters();
        opWaitDraw();
        if (work->mode != OPROOT_MODE_LOAD_WAIT)
        {
            opMenuDrawTitleSprite();
            opTitleDraw();
        }
        opFadeDraw();
    }
    return KWLNTASK_CONTINUE;
}
 
// FUN_00265ef0
void opRootDestroyTask(KwlnTask* task)
{

    K_ASSERT(sOpRoot != NULL, 0x9a);
    opLogoShutdown();
    opTitleShutdown();
    opWaitShutdown();
    opMenuShutdown();
    opFadeShutdown();
    opResDestroyTitle();
    opResShutdown();
    sOpRoot = NULL;
    H_Free(task->workData);
}


/* After the idle timeout: stops the BGM, frees the title resources, shuts the wait / title / menu parts down for
 * the stage the timeout happened in and restarts at the logo. */
// FUN_00265f80
void opRootRestartOpening(void)
{
    OpRootWork* root;
    s32 state;

    K_ASSERT(sOpRoot != NULL, 0x9a);
    root = sOpRoot;
    H_Snd_StopBgm();
    opResDestroyTitle();
    state = (s32)root->stage;
    switch (state)
    {
        case OPROOT_MODE_TITLE:
            opWaitStop();
            opTitleStop();
            break;
        case OPROOT_MODE_MAIN_MENU:
        case OPROOT_MODE_GAME_SELECT:
            opWaitStop();
            opTitleStop();
            opMenuStop();
            break;
        default:
            K_ASSERT(false, 0x327);
            break;
    }
    opResRequestLogo();
    root->mode = OPROOT_MODE_LOGO;
}

// FUN_00266060
void opRootEnterMainMenu(void)
{
    OpRootWork* work;

    K_ASSERT(sOpRoot != NULL, 0x9a);
    work = sOpRoot;
    if (H_Snd_GetCurrentBgmId() != HSND_BGM_ARIA_OF_THE_SOUL) {
        H_Snd_PlayBgm(HSND_BGM_ARIA_OF_THE_SOUL, 1);
    }
    work->idleFrames = 0;
    work->mode = OPROOT_MODE_MAIN_MENU;
}
















// FUN_002660d0
void opRootEnterGameSelectMenu(void)
{
    OpRootWork* work;

    K_ASSERT(sOpRoot != NULL, 0x9a);
    work = sOpRoot;
    if (H_Snd_GetCurrentBgmId() != HSND_BGM_ARIA_OF_THE_SOUL) {
        H_Snd_PlayBgm(HSND_BGM_ARIA_OF_THE_SOUL, 1);
    }
    work->idleFrames = 0;
    work->mode = OPROOT_MODE_GAME_SELECT;
}

#include "Main/Game/game_support.h"
#include "Main/OpEd/op_root.h"
#include "Kernel/h_memcard.h"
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
void opRoot00265b30(void);
void opRoot00265bb0(void);
void opRoot00266060(void);
u32 func_00188660(void);
void func_00188680(void);
KwlnTask* bootupCheckMemcardCreateTask(KwlnTask* parent);
void* opRoot00265dc0(KwlnTask* task);
void* opRoot00265e30(KwlnTask* task);
void opRoot00265ef0(KwlnTask* task);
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


/* Work area of the opening/ending root task (0x4530 bytes, filled by opRootCreateTask). */
typedef struct OpRootWork
{
    u32 flags;             // 0x0000. 1 running, 2 and 4 a task in unk_0010 / unk_0018, 8 a menu key is held
    s32 mode;              // 0x0004
    KwlnTask* task;        // 0x0008
    KwlnTask* drawTask;    // 0x000c
    KwlnTask* memcardTask; // 0x0010. The memory-card process task (FUN_00420340, started by opRoot00265b30); opRoot00265030 waits on it with kwlnTaskExists while flags & 2
    KwlnTask* unk_0014;    // 0x0014
    KwlnTask* configMenuTask; // 0x0018. The config menu draw task (h_campSystemCreateConfigMenuDrawTask, started by opRoot00265bb0); waited on with kwlnTaskExists while flags & 4
    KwlnTask* unk_001c;    // 0x001c
    u8  resWork[0x60];     // 0x0020
    u8  logoWork[0x120];   // 0x0080
    u8  titleWork[0x1050]; // 0x01a0
    u8  waitWork[0x1180];  // 0x11f0
    u8  menuWork[0x2090];  // 0x2370
    u8  fadeWork[0x120];   // 0x4400
    s32 selectedItem;      // 0x4520. Selected menu item: the pad moves it, opRoot00265030 switches on it (cases 0-3), func_0026da90 / func_0026db30 take it as their index
    s32 idleFrames;        // 0x4524. Idle frames: counted up every frame, reset by every button use, compared with 0x1c2 (450) in three places
    u32 stage;             // 0x4528. 8 title, 9 and 0x11 menu
    KwlnTask* unk_452c;    // 0x452c
} OpRootWork;              // 0x4530
static OpRootWork* sOpRoot; // 007ce388
static u8 sMovieToggle;     // 007ce384. Alternates the two opening movies

void func_00265030(void);
KwlnTask* FUN_00420340(KwlnTask* parentTask, u32 mode);
u8 H_Snd_PlayBgm(s16 id, s32 unused);
void func_00269f50(void);
void opMenuDrawTitleRasters(void);
void opWait0026e000(void);
void opMenuDrawTitleSprite(void);
void opTitleDraw(void);
void func_002720c0(void);
void H_Snd_StopBgm(void);
void opResDestroyTitle(void);
void opWait0026ebf0(void);
void opMenu0026da10(void);
void opLogo00269d10(void);
void opTitleShutdown(void);
void opWait0026dd60(void);
void opMenu0026a280(void);
void func_00271d70(void);
void opResShutdown(void);
void H_Free(void* memory);
void opResDestroyLogo(void);
void opTitle002694b0(void);
extern KwlnTask* func_001938e0(KwlnTask* parent);
extern KwlnTask* func_001928d0(void);
extern KwlnTask* func_00192aa0(void);
void func_0026a0f0(void);
u32 opLogo0026a1e0(void);
void opRes00266dc0(void);
void func_002692d0(void);
void func_0026e780(void);
u32 opWait0026ee80(void);
u32 opTitleIsReady(void);
u32 opWait0026ee30(void);
void func_00271c10(void);
void opTitle002695b0(void);
void func_0026d430(void);
void func_0026edb0(void);
void opTitle00269550(void);
void gmRootSetResult(u32 result);
u32 opMenu0026dcc0(void);
void func_0026dc20(void);
void func_0026db30(s32 index);
void func_0026da90(s32 index);
void func_00271db0(void);
u32 func_00271e70(void);
void opMenu0026dbd0(void);
void func_00269d50(void);
void opTitleUpdate(void);
void func_0026ddc0(void);
void func_0026a2c0(void);
void func_00271ec0(void);
void opRoot00265f80(void);
void opRoot002660d0(void);
void sdkSndStartStream(s32 bank, s32 stream, s32 variant, s32 pan);
/* Buttons that end the title's idle wait: every face and shoulder button, SELECT and START. */
#define OPROOT_TITLE_BUTTONS (HPAD_BTN_L2 | HPAD_BTN_R2 | HPAD_BTN_L1 | HPAD_BTN_R1 | HPAD_BTN_TRIANGLE | HPAD_BTN_CIRCLE | \
                              HPAD_BTN_CROSS | HPAD_BTN_SQUARE | HPAD_BTN_SELECT | HPAD_BTN_START)
#define OPROOT_ANY_BUTTON 0xf9ff /* every button but L3 and R3: any of them restarts the menu's idle timer */

/* The opening root's update. work->mode: 0 logo, 1 waiting for it, 2 and 3 the save step, 4 and 5 the opening movie, 6 loading the title,
 * 8 the title, 9 and 0x11 the menu lists, 10 leaving to the previous stage, 7 and 0xc to 0xf the exits chosen from the menu, 0x12 the
 * task started from the second list. */
// FUN_00265030
void opRoot00265030(void)
{
    OpRootWork* work;
    RwRGBA color;

    K_ASSERT(sOpRoot != NULL, 0x9a);
    work = sOpRoot;
    if ((~work->flags & 1) == 0)
    {
        if ((work->flags & 2) && kwlnTaskExists(work->memcardTask) == 0)
        {
            work->flags &= ~2;
        }
        if ((work->flags & 4) && kwlnTaskExists(work->configMenuTask) == 0)
        {
            work->flags &= ~4;
        }
        switch (work->mode)
        {
        case 0:
            if (H_Fade_IsFadeOutDone() != 0 && opResCheckRequestLogo() == 0)
            {
                func_0026a0f0();
                work->mode = 1;
            }
            break;
        case 1:
            if (opLogo0026a1e0() == 0)
            {
                opFadeOut();
                if (gMcSlotScanDone != 0)
                {
                    work->mode = 4;
                }
                else
                {
                    work->mode = 2;
                }
            }
            break;
        case 2:
            work->unk_452c = func_001938e0(NULL);
            work->mode = 3;
            break;
        case 3:
            if (kwlnTaskGetState(work->unk_452c) == 3)
            {
                work->unk_452c = NULL;
                gMcSlotScanDone = 1;
                work->mode = 4;
            }
            break;
        case 4:
            opRes00266dc0();
            if (sMovieToggle == 0)
            {
                work->unk_0014 = func_0010bc20(work->task, 0x23);
                sMovieToggle = 1;
            }
            else
            {
                work->unk_0014 = func_0010bc20(work->task, 1);
                sMovieToggle = 0;
            }
            work->mode = 5;
            break;
        case 5:
            if (kwlnTaskExists(work->unk_0014) == 0)
            {
                opFadeIn();
                opResRequestTitle();
                work->mode = 6;
            }
            break;
        case 6:
            if (opResCheckRequestTitle() == 0)
            {
                opFadeOut();
                func_002692d0();
                func_0026e780();
                H_Snd_PlayBgm(0x73, 1);
                work->idleFrames = 0;
                work->mode = 8;
            }
            break;
        case 8:
            if (opWait0026ee80() != 0 && opTitleIsReady() != 0 && opWait0026ee30() != 0)
            {
                if (HPAD_CHKBTN_JUSTPRESSED(HPAD_PORT_1, OPROOT_TITLE_BUTTONS))
                {
                    func_00271c10();
                    opTitle002695b0();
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
                    func_00271db0();
                    work->stage = work->mode;
                    work->mode = 10;
                    break;
                }
                if (HPAD_CHKBTN_JUSTPRESSED(HPAD_PORT_1, OPROOT_TITLE_BUTTONS))
                {
                    func_0026d430();
                    func_0026edb0();
                    opTitle00269550();
                    work->selectedItem = 0;
                    sdkSndStartStream(0, 0, 0, 1);
                    opRoot002660d0();
                }
            }
            break;
        case 9:
        {
            s32 handled;

            if (opMenu0026dcc0() != 0)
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
                func_00271db0();
                work->stage = work->mode;
                work->mode = 10;
                break;
            }
            handled = 0;
            if (HPAD_CHKBTN_JUSTPRESSED(HPAD_PORT_1, HPAD_BTN_CROSS))
            {
                sdkSndStartStream(0, 0, 0, 1);
                switch (work->selectedItem)
                {
                case 1:
                    gmRootSetResult(0);
                    H_Fade_FadeOut();
                    H_Fade_SetType(5);
                    H_Fade_SetDuration(0x14);
                    work->mode = 7;
                    break;
                case 0:
                    H_Fade_FadeOut();
                    H_Fade_SetType(5);
                    H_Fade_SetDuration(0x14);
                    H_Snd_StopBgm();
                    work->mode = 0xc;
                    break;
                case 2:
                    work->mode = 0xf;
                    break;
                case 3:
                    work->selectedItem = 0;
                    func_0026dc20();
                    func_0026db30(0);
                    work->mode = 0x11;
                    break;
                }
                handled = 1;
            }
            if ((gPads[HPAD_PORT_1].btn[0].pressed & OPROOT_ANY_BUTTON) || (gPads[HPAD_PORT_1].btn[1].justPressed & OPROOT_ANY_BUTTON))
            {
                work->idleFrames = 0;
            }
            if (!(work->flags & 8) ||
                (!(gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_UP) && !(gPads[HPAD_PORT_1].btn[1].justPressed & HPAD_BTN_UP) &&
                 !(gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_DOWN) && !(gPads[HPAD_PORT_1].btn[1].justPressed & HPAD_BTN_DOWN)))
            {
                work->flags &= ~8;
                if (handled == 0)
                {
                    if ((gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_UP) || (gPads[HPAD_PORT_1].btn[1].justReleased & HPAD_BTN_UP))
                    {
                        if (work->selectedItem > 0)
                        {
                            work->selectedItem--;
                            if (work->selectedItem == 0)
                            {
                                work->flags |= 8;
                            }
                        }
                        else
                        {
                            work->selectedItem = 3;
                        }
                        sdkSndStartStream(0, 0, 0, 0);
                        func_0026da90(work->selectedItem);
                    }
                    else if ((gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_DOWN) || (gPads[HPAD_PORT_1].btn[1].justReleased & HPAD_BTN_DOWN))
                    {
                        if (work->selectedItem < 3)
                        {
                            work->selectedItem++;
                            if (work->selectedItem == 3)
                            {
                                work->flags |= 8;
                            }
                        }
                        else
                        {
                            work->selectedItem = 0;
                        }
                        sdkSndStartStream(0, 0, 0, 0);
                        func_0026da90(work->selectedItem);
                    }
                }
            }
            break;
        }
        case 10:
            if (func_00271e70() == 0)
            {
                opRoot00265f80();
            }
            break;
        case 7:
            if (H_Fade_IsFadeOutDone() != 0)
            {
                work->flags &= ~1;
            }
            break;
        case 12:
            if (H_Fade_IsFadeOutDone() != 0)
            {
                opRoot00265b30();
            }
            break;
        case 11:
            if (!(work->flags & 2))
            {
                if (gMcSaveLoaded != 0)
                {
                    gmRootSetResult(1);
                    work->flags &= ~1;
                }
                else
                {
                    H_Fade_FadeIn();
                    H_Fade_SetType(5);
                    H_Fade_SetDuration(0x14);
                    work->mode = 0xd;
                }
            }
            break;
        case 13:
            if (H_Fade_IsFadeOutDone() != 0)
            {
                opRoot00266060();
            }
            break;
        case 15:
            opRoot00265bb0();
            break;
        case 14:
            if (!(work->flags & 4))
            {
                work->mode = 0x10;
            }
            break;
        case 16:
            opRoot00266060();
            break;
        case 17:
        {
            s32 handled;

            if (opMenu0026dcc0() != 0)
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
                func_00271db0();
                work->stage = work->mode;
                work->mode = 10;
                break;
            }
            handled = 0;
            if (HPAD_CHKBTN_JUSTPRESSED(HPAD_PORT_1, HPAD_BTN_CROSS))
            {
                sdkSndStartStream(0, 0, 0, 1);
                handled = 1;
                switch (work->selectedItem)
                {
                case 0:
                    work->unk_001c = func_001928d0();
                    break;
                default:
                    work->unk_001c = func_00192aa0();
                    break;
                }
                work->mode = 0x12;
            }
            if ((gPads[HPAD_PORT_1].btn[0].pressed & OPROOT_ANY_BUTTON) || (gPads[HPAD_PORT_1].btn[1].justPressed & OPROOT_ANY_BUTTON))
            {
                work->idleFrames = 0;
            }
            if (!(work->flags & 8) ||
                (!(gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_UP) && !(gPads[HPAD_PORT_1].btn[1].justPressed & HPAD_BTN_UP) &&
                 !(gPads[HPAD_PORT_1].btn[0].pressed & HPAD_BTN_DOWN) && !(gPads[HPAD_PORT_1].btn[1].justPressed & HPAD_BTN_DOWN)))
            {
                work->flags &= ~8;
                if (handled == 0)
                {
                    if ((gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_UP) || (gPads[HPAD_PORT_1].btn[1].justReleased & HPAD_BTN_UP))
                    {
                        if (work->selectedItem > 0)
                        {
                            work->selectedItem--;
                            if (work->selectedItem == 0)
                            {
                                work->flags |= 8;
                            }
                        }
                        else
                        {
                            work->selectedItem = 1;
                        }
                        sdkSndStartStream(0, 0, 0, 0);
                        func_0026db30(work->selectedItem);
                    }
                    else if ((gPads[HPAD_PORT_1].btn[0].justReleased & HPAD_BTN_DOWN) || (gPads[HPAD_PORT_1].btn[1].justReleased & HPAD_BTN_DOWN))
                    {
                        if (work->selectedItem <= 0)
                        {
                            work->selectedItem++;
                            if (work->selectedItem == 1)
                            {
                                work->flags |= 8;
                            }
                        }
                        else
                        {
                            work->selectedItem = 0;
                        }
                        sdkSndStartStream(0, 0, 0, 0);
                        func_0026db30(work->selectedItem);
                    }
                }
            }
            break;
        }
        case 18:
            if (kwlnTaskGetState(work->unk_001c) == 3)
            {
                kwlnInitGameData();
                work->selectedItem = 0;
                work->unk_001c = NULL;
                opMenu0026dbd0();
                func_0026da90(0);
                work->mode = 9;
            }
            break;
        }
        opResUpdate();
        func_00269d50();
        opTitleUpdate();
        func_0026ddc0();
        func_0026a2c0();
        func_00271ec0();
    }
}

// FUN_00265b30
void opRoot00265b30(void)
{
    OpRootWork* work;

    K_ASSERT(sOpRoot != NULL, 0x9a);
    work = sOpRoot;
    gMcSaveLoaded = 0;
    gMcOtherGameSaveMode = 0;
    work->memcardTask = FUN_00420340(work->task, 0);
    work->flags |= 2;
    work->mode = 0xb;
}

// FUN_00265bb0
void opRoot00265bb0(void)
{
    OpRootWork* work;

    K_ASSERT(sOpRoot != NULL, 0x9a);
    work = sOpRoot;
    work->configMenuTask = h_campSystemCreateConfigMenuDrawTask(work->task);
    work->flags |= 4;
    work->mode = 0xe;
}

// FUN_00265c20
KwlnTask* opRootCreateTask(KwlnTask* parent)
{
    KwlnTask* task;
    OpRootWork* work;
    OpRootWork* root;
    KwlnTask* child;
    u8 color[4];

    work = (OpRootWork*)H_Malloc(0x4530);
    task = kwlnTaskCreateWithAutoPriority(parent, 10, "op",
                        opRoot00265dc0, opRoot00265ef0, work);
    child = kwlnTaskInitEx("op draw", 0x106f, 1, 2,
                         opRoot00265e30, 0, 0);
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
    H_Fade_SetType(5);
    H_Fade_SetDuration(10);
    opResRequestLogo();
    root->mode = 0;
    root->flags |= 1;
    return task;
}

// FUN_00265dc0
void* opRoot00265dc0(KwlnTask* task)
{
    func_00265030();
    K_ASSERT(sOpRoot != NULL, 0x9a);
    if ((sOpRoot->flags & 1) != 0) {
        return KWLNTASK_CONTINUE;
    }
    return KWLNTASK_STOP;
}

// FUN_00265e30
void* opRoot00265e30(KwlnTask* task)
{
    OpRootWork* work;

    K_ASSERT(sOpRoot != NULL, 0x9a);
    work = sOpRoot;
    if (work->mode != 5 && (~work->flags & 1) == 0)
    {
        func_00269f50();
        if (work->mode != 0xb)
            opMenuDrawTitleRasters();
        opWait0026e000();
        if (work->mode != 0xb)
        {
            opMenuDrawTitleSprite();
            opTitleDraw();
        }
        func_002720c0();
    }
    return KWLNTASK_CONTINUE;
}
 
// FUN_00265ef0
void opRoot00265ef0(KwlnTask* task)
{

    K_ASSERT(sOpRoot != NULL, 0x9a);
    opLogo00269d10();
    opTitleShutdown();
    opWait0026dd60();
    opMenu0026a280();
    func_00271d70();
    opResDestroyTitle();
    opResShutdown();
    sOpRoot = NULL;
    H_Free(task->workData);
}


// FUN_00265f80
void opRoot00265f80(void)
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
        case 8:
            opWait0026ebf0();
            opTitle002694b0();
            break;
        case 9:
        case 0x11:
            opWait0026ebf0();
            opTitle002694b0();
            opMenu0026da10();
            break;
        default:
            K_ASSERT(false, 0x327);
            break;
    }
    opResRequestLogo();
    root->mode = 0;
}

// FUN_00266060
void opRoot00266060(void)
{
    OpRootWork* work;

    K_ASSERT(sOpRoot != NULL, 0x9a);
    work = sOpRoot;
    if (H_Snd_GetCurrentBgmId() != 0x36) {
        H_Snd_PlayBgm(0x36, 1);
    }
    work->idleFrames = 0;
    work->mode = 9;
}
















// FUN_002660d0
void opRoot002660d0(void)
{
    OpRootWork* work;

    K_ASSERT(sOpRoot != NULL, 0x9a);
    work = sOpRoot;
    if (H_Snd_GetCurrentBgmId() != 0x36) {
        H_Snd_PlayBgm(0x36, 1);
    }
    work->idleFrames = 0;
    work->mode = 0x11;
}

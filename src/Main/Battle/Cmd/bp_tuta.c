#include "Kernel/Kwln/kwlnTask.h"
#include "Main/Battle/Cmd/bpo_main.h"
#include "Kosaka/k_assert.h"
#include "Main/Battle/Cmd/bp_res.h"
#include "g_flags.h"
#include "Main/g_data.h"
#include "Main/Battle/Cmd/bp_tuta.h"
#include "nmCmdList.h"
#include "Event/Fcl/fclPublic.h"






/* Recovered battle-misc support prelude */
void bpTutaClose(void);
void nmMesWindowUpdateCurrent(s32 mode);
u32 nmMesWindowCloseCurrent(s32 close);


/* Recovered battle-misc support prelude */




// FUN_00251a70
void bpTutaInit(BpTutaWork* work)
{
    work->flags = 0;
    gBpTutaWork = work;
}

/* Per-flip state machine of the second battle tutorial window (BpTutaWork phases): waits for the tutorial archive,
 * opens message 0 (5 in The Answer) with a one-choice prompt, then steps through the pages by the player's answer
 * until the window closes and the buffers are freed. */
/* Recovered battle-misc harvest: 0x00251A80-0x00251ED0 */
// FUN_00251A80


void bpTutaUpdate(void)
{
    u32 state;
    BpTutaWork* work;
    u32 result;
    u32 selection;

    if (gBpTutaWork == NULL) {
        K_Assert("bp_tuta.c", 0x31);
    }

    work = gBpTutaWork;
    if ((~gBpTutaWork->flags & 1) == 0) {
        switch (gBpTutaWork->phase) {
        case 0:
            if (bpResIsTutorialArchiveLoading() == 0) {
                work->phase = 1;
                nmMesWindowOpenCurrent(bpResGetTutorialBuffer(2));
                result = datGetScenarioMode();
                if (result != 0) {
                    selection = 5;
                } else {
                    selection = 0;
                }
                nmMesWindowRequestCurrentMessage(selection);
                nmMesWindowQueueCurrentChoice(1);
                nmMesWindowSetCurrentDefaultChoice(0);
                work->step = 0;
            }
            break;

        case 1:
            state = gBpTutaWork->step;
            switch (state) {
            case 0:
                nmMesWindowUpdateCurrent(1);
                if (nmMesWindowCurrentOpenState() == 0) {
                    switch (nmMesWindowGetCurrentChoice()) {
                    case 0:
                        nmMesWindowCloseCurrent(1);
                        result = datGetScenarioMode();
                        if (result != 0) {
                            selection = 6;
                        } else {
                            selection = 2;
                        }
                        nmMesWindowRequestCurrentMessage(selection);
                        nmMesWindowQueueCurrentChoice(3);
                        work->step = 1;
                        break;

                    case 1:
                        nmMesWindowCloseCurrent(1);
                        result = datGetScenarioMode();
                        if (result != 0) {
                            selection = 7;
                        } else {
                            selection = 4;
                        }
                        nmMesWindowRequestCurrentMessage(selection);
                        work->step = 2;
                        break;
                    }
                }
                break;

            case 1:
                nmMesWindowUpdateCurrent(1);
                if (nmMesWindowCurrentOpenState() == 0) {
                    switch (nmMesWindowGetCurrentChoice()) {
                    case 0:
                        nmMesWindowCloseCurrent(1);
                        result = datGetScenarioMode();
                        if (result != 0) {
                            selection = 6;
                        } else {
                            selection = 2;
                        }
                        nmMesWindowRequestCurrentMessage(selection);
                        nmMesWindowQueueCurrentChoice(3);
                        nmMesWindowSetCurrentDefaultChoice(1);
                        work->step = 1;
                        break;

                    case 1:
                        nmMesWindowCloseCurrent(1);
                        result = datGetScenarioMode();
                        if (result != 0) {
                            selection = 7;
                        } else {
                            selection = 4;
                        }
                        nmMesWindowRequestCurrentMessage(selection);
                        work->step = 2;
                        break;
                    }
                }
                break;

            case 2:
                nmMesWindowUpdateCurrent(1);
                if (nmMesWindowCurrentOpenState() == 0) {
                    nmMesWindowCloseCurrent(1);
                    if (datGetScenarioMode() == 0) {
                        bpTutaClose();
                        work->flags &= ~1;
                    } else {
                        fclMiscCreatePopupWindow(bpResGetTutorialBuffer(2));
                        fclMiscShowMessage(8);
                        work->step = 3;
                    }
                }
                break;

            case 3:
                nmMesWindowUpdateCurrent(1);
                if (nmMesWindowCurrentOpenState() == 0) {
                    nmMesWindowCloseCurrent(1);
                    fclDestroyMessage();
                    bpTutaClose();
                    work->flags &= ~1;
                }
                break;
            }
            break;
        }
    }
}

// FUN_00251E10


void bpTutaStart(void)
{
    BpTutaWork* work;

    if (gBpTutaWork == NULL) {
        K_Assert("bp_tuta.c", 0x31);
    }
    work = gBpTutaWork;
    datSetFlag(FLG_BATTLE_TUTORIAL_BASIC_SEEN, 1);
    bpResRequestTutorialArchive();
    work->phase = 0;
    work->flags |= 1;
}

// FUN_00251E80


u32 bpTutaIsActive(void)
{
    if (gBpTutaWork == NULL) {
        K_Assert("bp_tuta.c", 0x31);
    }
    return gBpTutaWork->flags & 1;
}

// FUN_00251ED0


void bpTutaClose(void)
{
    if (gBpTutaWork == NULL) {
        K_Assert("bp_tuta.c", 0x31);
    }
    fclDestroyMessage();
    bpResFreeTutorialBuffers();
}




/* Recovered battle-misc harvest: 0x00251F40-0x00252340 */

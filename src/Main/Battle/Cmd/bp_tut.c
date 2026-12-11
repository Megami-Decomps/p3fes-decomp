#include "Kernel/Kwln/kwlnTask.h"
#include "Kosaka/k_assert.h"
#include "Main/Battle/Cmd/bp_res.h"
#include "g_flags.h"
#include "Main/Battle/Cmd/bp_tut.h"
#include "Main/Battle/Cmd/bp_tuta.h"
#include "Yajima/y_misc_callees.h"
#include "h_maestro.h"
#include "Event/Fcl/fclRetailCalls.h"
#include "Event/Fcl/fclPublic.h"




/* Recovered battle-misc support prelude */
void FUN_00251a20(void);

u32 H_Maestro_IsCutInLoaded(KwlnTask* task);
u32 nmMesWindowCloseCurrent(s32 param_1);
void nmMesWindowUpdateCurrent(s32 param_1);



/* Recovered battle-misc support prelude */

// FUN_00251050
void bpTutInit(BpTutWork* tutorialWork)
{
    tutorialWork->flags = 0;
    gBpTutWork = tutorialWork;
}

/* Recovered battle-misc harvest: 0x00251060-0x00251A20 */
// FUN_00251060


void bpTutShutdown(void)



{

  if (gBpTutWork == NULL) {

    K_Assert("bp_tut.c", 0x39);

  }

  if ((~gBpTutWork->flags & 1) == 0) {

    K_Assert("bp_tut.c", 0x49);

  }

  gBpTutWork = NULL;

  return;

}

/* Per-flip update of the battle tutorial (message window + movie).
 * While flags & 1 steps the tutorial phases: waits for bpRes0021c860, opens the tutorial message window and the movie
 * (H_Maestro_IsCutInLoaded/H_Maestro_StartCutIn task), advances on pad input, closes with FUN_00251A20. */
// FUN_002510D0
void bpTutUpdate(void)
{
    BpTutWork* work;
    u32 result;
    u32 value2;
    MaestroStreamDimensions dimensions;
    u32 value;

    if (gBpTutWork == NULL) {
        K_Assert("bp_tut.c", 0x39);
    }

    work = gBpTutWork;
    if ((~work->flags & 1) == 0) {
        switch (work->phase) {
        case 0:
            if ((bpRes0021c860() == 0) &&
                (H_Maestro_IsCutInLoaded(work->task) != 0)) {
                nmMesWindowOpenCurrent(func_0021c8b0(0));
                H_Maestro_StartCutIn(work->task);
                switch (work->type) {
                case 0:
                    nmMesWindowRequestCurrentMessage(0);
                    break;
                case 1:
                    nmMesWindowRequestCurrentMessage(5);
                    break;
                case 2:
                    nmMesWindowRequestCurrentMessage(0xb);
                    break;
                case 3:
                    nmMesWindowRequestCurrentMessage(0x10);
                    break;
                }
                switch (work->type) {
                case 0:
                    nmMesWindowQueueCurrentChoice(1);
                    break;
                case 1:
                    nmMesWindowQueueCurrentChoice(6);
                    break;
                case 2:
                    nmMesWindowQueueCurrentChoice(0xc);
                    break;
                case 3:
                    nmMesWindowQueueCurrentChoice(0x11);
                    break;
                }
                nmMesWindowSetCurrentDefaultChoice(0);
                work->step = 0;
                work->phase = 1;
            }
            break;

        case 1:
            switch (work->step) {
            case 0:
                nmMesWindowUpdateCurrent(1);
                if (nmMesWindowCurrentOpenState() == 0) {
                    switch (nmMesWindowGetCurrentChoice()) {
                    case 0:
                        nmMesWindowCloseCurrent(1);
                        switch (work->type) {
                        case 0:
                        case 2:
                        case 3:
                            switch (work->type) {
                            case 0:
                                nmMesWindowRequestCurrentMessage(2);
                                break;
                            case 2:
                                nmMesWindowRequestCurrentMessage(0xd);
                                break;
                            case 3:
                                nmMesWindowRequestCurrentMessage(0x12);
                                break;
                            }
                            switch (work->type) {
                            case 0:
                                nmMesWindowQueueCurrentChoice(3);
                                break;
                            case 2:
                                nmMesWindowQueueCurrentChoice(0xe);
                                break;
                            case 3:
                                nmMesWindowQueueCurrentChoice(0x13);
                                break;
                            }
                            nmMesWindowSetCurrentDefaultChoice(0);
                            work->step = 1;
                            break;
                        case 1:
                            nmMesWindowRequestCurrentMessage(7);
                            work->step = 3;
                            break;
                        }
                        break;

                    case 1:
                        nmMesWindowCloseCurrent(1);
                        switch (work->type) {
                        case 0:
                            nmMesWindowRequestCurrentMessage(4);
                            break;
                        case 1:
                            nmMesWindowRequestCurrentMessage(10);
                            break;
                        case 2:
                            nmMesWindowRequestCurrentMessage(0xf);
                            break;
                        case 3:
                            nmMesWindowRequestCurrentMessage(0x14);
                            break;
                        }
                        work->step = 2;
                        break;
                    }
                }
                break;

            case 1:
                nmMesWindowUpdateCurrent(1);
                if (nmMesWindowCurrentOpenState() == 0) {
                    switch (nmMesWindowGetCurrentChoice()) {
                    case 1:
                        nmMesWindowCloseCurrent(1);
                        switch (work->type) {
                        case 0:
                        case 2:
                        case 3:
                            switch (work->type) {
                            case 0:
                                nmMesWindowRequestCurrentMessage(2);
                                break;
                            case 2:
                                nmMesWindowRequestCurrentMessage(0xd);
                                break;
                            case 3:
                                nmMesWindowRequestCurrentMessage(0x12);
                                break;
                            }
                            switch (work->type) {
                            case 0:
                                nmMesWindowQueueCurrentChoice(3);
                                break;
                            case 2:
                                nmMesWindowQueueCurrentChoice(0xe);
                                break;
                            case 3:
                                nmMesWindowQueueCurrentChoice(0x13);
                                break;
                            }
                            nmMesWindowSetCurrentDefaultChoice(0);
                            work->step = 1;
                            break;
                        case 1:
                            nmMesWindowRequestCurrentMessage(7);
                            work->step = 3;
                            break;
                        }
                        break;

                    case 0:
                        nmMesWindowCloseCurrent(1);
                        switch (work->type) {
                        case 0:
                            nmMesWindowRequestCurrentMessage(4);
                            break;
                        case 1:
                            nmMesWindowRequestCurrentMessage(10);
                            break;
                        case 2:
                            nmMesWindowRequestCurrentMessage(0xf);
                            break;
                        case 3:
                            nmMesWindowRequestCurrentMessage(0x14);
                            break;
                        }
                        work->step = 2;
                        break;
                    }
                }
                break;


            case 2:
                nmMesWindowUpdateCurrent(1);
                if (nmMesWindowCurrentOpenState() == 0) {
                    nmMesWindowCloseCurrent(1);
                    H_Maestro_ReleaseCutInHold(work->task);
                    work->step = 7;
                }
                break;

            case 3:
                nmMesWindowUpdateCurrent(1);
                if (nmMesWindowCurrentOpenState() == 0) {
                    nmMesWindowCloseCurrent(1);
                    H_Maestro_ReleaseCutInHold(work->task);
                    fclDestroyMessage();
                    work->step = 4;
                }
                break;

            case 4:
                result = kwlnTaskExists(work->task);
                if (result == 0) {
                    fclMiscCreatePopupWindow(func_0021c8b0(1));
                    fclMiscShowMessage(0);
                    work->step = 5;
                }
                break;

            case 5:
                nmMesWindowUpdateCurrent(1);
                if (nmMesWindowCurrentOpenState() == 0) {
                    nmMesWindowCloseCurrent(1);
                    fclDestroyMessage();
                    nmMesWindowOpenCurrent(func_0021c8b0(0));
                    nmMesWindowRequestCurrentMessage(8);
                    nmMesWindowQueueCurrentChoice(9);
                    nmMesWindowSetCurrentDefaultChoice(0);
                    dimensions.values[0] = 4;
                    dimensions.values[1] = 4;
                    dimensions.values[2] = 2;
                    dimensions.values[3] = 0;
                    work->task = H_Maestro_CreateCutInPlayerTask(NULL, dimensions);
                    work->step = 6;
                }
                break;

            case 6:
                if (H_Maestro_IsCutInLoaded(work->task) != 0) {
                    H_Maestro_StartCutIn(work->task);
                    work->step = 1;
                }
                break;

            case 7:
                if (kwlnTaskExists(work->task) == 0) {
                    FUN_00251a20();
                    work->flags &= ~1;
                }
                break;
            }
            break;
        }
    }
}

/* Start the battle tutorial of the given mode (0..3).
 * Sets the tutorial-seen flag 0x1307..0x130a by mode 0..3, bpResRequestTutorialArchive and starts the movie task
 * (H_Maestro_CreateCutInPlayerTask). */
// FUN_002518B0


void func_002518b0(s32 mode)
{
    BpTutWork* work;
    MaestroStreamDimensions dimensions;

    if (gBpTutWork == NULL) {
        K_Assert("bp_tut.c", 0x39);
    }
    work = gBpTutWork;
    switch (mode) {
    case 0:
        datSetFlag(FLG_BATTLE_TUTORIAL_1_SEEN, 1);
        break;
    case 1:
        datSetFlag(FLG_BATTLE_TUTORIAL_2_SEEN, 1);
        break;
    case 2:
        datSetFlag(FLG_BATTLE_TUTORIAL_3_SEEN, 1);
        break;
    case 3:
        datSetFlag(FLG_BATTLE_TUTORIAL_4_SEEN, 1);
        break;
    }
    bpResRequestTutorialArchive();
    dimensions.values[0] = 4;
    dimensions.values[1] = 4;
    dimensions.values[2] = 2;
    dimensions.values[3] = 0;
    work->task = H_Maestro_CreateCutInPlayerTask(NULL, dimensions);
    work->phase = 0;
    work->flags |= 1;
    work->type = mode;
}

// FUN_002519D0


u32 FUN_002519d0(void)



{

  if (gBpTutWork == NULL) {
    K_Assert("bp_tut.c",0x39);

  }

  return gBpTutWork->flags & 1;

}

/* Close the tutorial message window and free its buffers.
 * Asserts gBpTutWork, closes the message window (fclDestroyMessage) and frees the tutorial buffers (bpRes0021c930). */
// FUN_00251A20


void FUN_00251a20(void)



{

  if (gBpTutWork == 0) {
    K_Assert("bp_tut.c",0x39);

  }

  fclDestroyMessage();

  bpRes0021c930();

  return;

}





/* Recovered battle-misc harvest: 0x00251A80-0x00251ED0 */

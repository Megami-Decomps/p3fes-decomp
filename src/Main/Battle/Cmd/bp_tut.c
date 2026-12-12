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
#include "Main/Battle/Panel/bp_rootIds.h"




/* Recovered battle-misc support prelude */
void bpTutClose(void);

u32 H_Maestro_IsCutInLoaded(KwlnTask* task);
u32 nmMesWindowCloseCurrent(s32 release);
void nmMesWindowUpdateCurrent(s32 release);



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
 * While flags & 1 steps the tutorial phases: waits for bpResIsTutorialArchiveLoading, opens the tutorial message window and the movie
 * (H_Maestro_IsCutInLoaded/H_Maestro_StartCutIn task), advances on pad input, closes with bpTutClose. */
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
            if ((bpResIsTutorialArchiveLoading() == 0) &&
                (H_Maestro_IsCutInLoaded(work->task) != 0)) {
                nmMesWindowOpenCurrent(bpResGetTutorialBuffer(0));
                H_Maestro_StartCutIn(work->task);
                switch (work->type) {
                case 0:
                    nmMesWindowRequestCurrentMessage(0);
                    break;
                case 1:
                    nmMesWindowRequestCurrentMessage(5);
                    break;
                case BP_TUTORIAL_TARTARUS_3:
                    nmMesWindowRequestCurrentMessage(0xb);
                    break;
                case BP_TUTORIAL_TARTARUS_4:
                    nmMesWindowRequestCurrentMessage(0x10);
                    break;
                }
                switch (work->type) {
                case 0:
                    nmMesWindowQueueCurrentChoice(1);
                    break;
                case 1:
                    nmMesWindowQueueCurrentChoice(BTUT_10S);
                    break;
                case BP_TUTORIAL_TARTARUS_3:
                    nmMesWindowQueueCurrentChoice(BTUT_20S);
                    break;
                case BP_TUTORIAL_TARTARUS_4:
                    nmMesWindowQueueCurrentChoice(BTUT_30S);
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
                        case BP_TUTORIAL_TARTARUS_3:
                        case BP_TUTORIAL_TARTARUS_4:
                            switch (work->type) {
                            case 0:
                                nmMesWindowRequestCurrentMessage(2);
                                break;
                            case BP_TUTORIAL_TARTARUS_3:
                                nmMesWindowRequestCurrentMessage(0xd);
                                break;
                            case BP_TUTORIAL_TARTARUS_4:
                                nmMesWindowRequestCurrentMessage(0x12);
                                break;
                            }
                            switch (work->type) {
                            case 0:
                                nmMesWindowQueueCurrentChoice(BTUT_01S);
                                break;
                            case BP_TUTORIAL_TARTARUS_3:
                                nmMesWindowQueueCurrentChoice(BTUT_21S);
                                break;
                            case BP_TUTORIAL_TARTARUS_4:
                                nmMesWindowQueueCurrentChoice(BTUT_31S);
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
                        case BP_TUTORIAL_TARTARUS_3:
                            nmMesWindowRequestCurrentMessage(0xf);
                            break;
                        case BP_TUTORIAL_TARTARUS_4:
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
                        case BP_TUTORIAL_TARTARUS_3:
                        case BP_TUTORIAL_TARTARUS_4:
                            switch (work->type) {
                            case 0:
                                nmMesWindowRequestCurrentMessage(2);
                                break;
                            case BP_TUTORIAL_TARTARUS_3:
                                nmMesWindowRequestCurrentMessage(0xd);
                                break;
                            case BP_TUTORIAL_TARTARUS_4:
                                nmMesWindowRequestCurrentMessage(0x12);
                                break;
                            }
                            switch (work->type) {
                            case 0:
                                nmMesWindowQueueCurrentChoice(BTUT_01S);
                                break;
                            case BP_TUTORIAL_TARTARUS_3:
                                nmMesWindowQueueCurrentChoice(BTUT_21S);
                                break;
                            case BP_TUTORIAL_TARTARUS_4:
                                nmMesWindowQueueCurrentChoice(BTUT_31S);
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
                        case BP_TUTORIAL_TARTARUS_3:
                            nmMesWindowRequestCurrentMessage(0xf);
                            break;
                        case BP_TUTORIAL_TARTARUS_4:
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
                    fclMiscCreatePopupWindow(bpResGetTutorialBuffer(1));
                    fclMiscShowMessage(0);
                    work->step = 5;
                }
                break;

            case 5:
                nmMesWindowUpdateCurrent(1);
                if (nmMesWindowCurrentOpenState() == 0) {
                    nmMesWindowCloseCurrent(1);
                    fclDestroyMessage();
                    nmMesWindowOpenCurrent(bpResGetTutorialBuffer(0));
                    nmMesWindowRequestCurrentMessage(8);
                    nmMesWindowQueueCurrentChoice(BTUT_11S);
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
                    bpTutClose();
                    work->flags &= ~1;
                }
                break;
            }
            break;
        }
    }
}

/* Mark tutorial mode 0-3 seen, request its archive and create the cut-in player. Leave the tutorial active in
 * phase 0 until loading finishes. */
// Provisional name: never ran; the 'movie' task it starts (0x00110f80) and the module's tutorial role are read from the seen flags FLG_BATTLE_TUTORIAL_1..4_SEEN and bp_tutorial.bin only
// FUN_002518B0
void bpTutStart(s32 mode)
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

// Provisional name: never ran; returns flags & 1 behind the module assert; bcmUpdate state 10 waits on it
// FUN_002519D0


u32 bpTutIsActive(void)



{

  if (gBpTutWork == NULL) {
    K_Assert("bp_tut.c",0x39);

  }

  return gBpTutWork->flags & 1;

}

/* Close the tutorial message window and free its buffers.
 * Asserts gBpTutWork, closes the message window (fclDestroyMessage) and frees the tutorial buffers (bpResFreeTutorialBuffers). */
// Provisional name: never ran; closes the message window and frees the tutorial buffers
// FUN_00251A20


void bpTutClose(void)



{

  if (gBpTutWork == 0) {
    K_Assert("bp_tut.c",0x39);

  }

  fclDestroyMessage();

  bpResFreeTutorialBuffers();

  return;

}





/* Recovered battle-misc harvest: 0x00251A80-0x00251ED0 */

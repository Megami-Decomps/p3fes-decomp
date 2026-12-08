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
void func_003c7990(s32 mode);
u32 nmMesWindowCloseCurrent(s32 close);


/* Recovered battle-misc support prelude */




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
            if (bpRes0021c860() == 0) {
                work->phase = 1;
                nmMesWindowOpenCurrent(func_0021c8b0(2));
                result = datGetScenarioMode();
                if (result != 0) {
                    selection = 5;
                } else {
                    selection = 0;
                }
                FUN_003c7430(selection);
                FUN_003c74e0(1);
                nmMesWindowSetCurrentFlag(0);
                work->step = 0;
            }
            break;

        case 1:
            state = gBpTutaWork->step;
            switch (state) {
            case 0:
                func_003c7990(1);
                if (nmMesWindowCurrentOpenState() == 0) {
                    switch (nmMesWindowCurrentAnimFlag()) {
                    case 0:
                        nmMesWindowCloseCurrent(1);
                        result = datGetScenarioMode();
                        if (result != 0) {
                            selection = 6;
                        } else {
                            selection = 2;
                        }
                        FUN_003c7430(selection);
                        FUN_003c74e0(3);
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
                        FUN_003c7430(selection);
                        work->step = 2;
                        break;
                    }
                }
                break;

            case 1:
                func_003c7990(1);
                if (nmMesWindowCurrentOpenState() == 0) {
                    switch (nmMesWindowCurrentAnimFlag()) {
                    case 0:
                        nmMesWindowCloseCurrent(1);
                        result = datGetScenarioMode();
                        if (result != 0) {
                            selection = 6;
                        } else {
                            selection = 2;
                        }
                        FUN_003c7430(selection);
                        FUN_003c74e0(3);
                        nmMesWindowSetCurrentFlag(1);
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
                        FUN_003c7430(selection);
                        work->step = 2;
                        break;
                    }
                }
                break;

            case 2:
                func_003c7990(1);
                if (nmMesWindowCurrentOpenState() == 0) {
                    nmMesWindowCloseCurrent(1);
                    if (datGetScenarioMode() == 0) {
                        bpTutaClose();
                        work->flags &= ~1;
                    } else {
                        func_003c94e0(func_0021c8b0(2));
                        func_003c9790(8);
                        work->step = 3;
                    }
                }
                break;

            case 3:
                func_003c7990(1);
                if (nmMesWindowCurrentOpenState() == 0) {
                    nmMesWindowCloseCurrent(1);
                    FUN_003c77a0();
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
    FUN_003c77a0();
    bpRes0021c930();
}

// FUN_00251f20
void bpoInit(BpoVoiceWork* work)
{
    work->flags = 0;
    gBpoMainWork = work;
}

// FUN_00251f30
void bpoShutdown(void)
{
    gBpoMainWork = NULL;
}


/* Recovered battle-misc harvest: 0x00251F40-0x00252340 */

#include "Script/scrCommonCommand.h"
#include "Script/scrTraceCode.h"
#include "Script/scrScriptProcess.h"
#include "Script/scr.h"
#include "Kosaka/k_command.h"
#include "Kosaka/k_assert.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "rw/rprandom.h"
#include "datCalendar.h"
#include "temporary.h"
#include "dds3Process.h"
#include "h_pad.h"
#include "g_flags.h"
/* Declarations the P4 twin bodies below need (tools/twin_cleanup.py). */







/* Stub only. The signed COMM operand indexes 502 retail rows at 0x7b92b0 (14 null handlers); the
 * count at 0x7ba260 follows the rows. See docs/bindings.md and docs/data/script-commands.tsv.
 * BF supplies instructions. A native zero yields without dispatcher pop or PC advance
 * (retry if unchanged); nonzero pops the stack arity and advances only if the PC is unchanged. */
// 007b92b0
ScrCommandTable gScrCmdTable =
{
    // cmds
    {
        { NULL, 0 },
    },

    ARRAY_SIZE(gScrCmdTable.cmds)
};

// FUN_0035AEB0
s32 scrCommand_IS_FLAG_SET(void) {
    s32 value;

    value = scrGetIntPara(0);
    value = datIsFlagSet(value);
    scrSetIntReturnVal(value);
    return 1;
}

// FUN_0035AEF0


u32 scrCommand_SET_FLAG_ON(void)



{

  u32 flagId;

  

  flagId = scrGetIntPara(0);

  K_ASSERT(flagId < 0x1600, 0x75);

  datSetFlagOn(flagId);

  return 1;

}

// FUN_0035AF50


u32 scrCommand_CLEAR_FLAG(void)



{

  u32 flagId;

  

  flagId = scrGetIntPara(0);

  K_ASSERT(flagId < 0x1600, 0x84);

  datClearFlag(flagId);

  return 1;

}

// FUN_0035afb0
u32 scrCommand_RAND()
{
    scrSetIntReturnVal(RpRandom() % (scrGetIntPara(0) + 1));

    return true;
}

// FUN_0035b000
u32 scrCommand_SYNC()
{
    return scrGetCmdTimer() != 0;
}

// FUN_0035b030
u32 scrCommand_WAIT()
{
    s32 cmdTimer;

    if (scrGetIntPara(0) < 1)
    {
        return true;
    }

    cmdTimer = scrGetCmdTimer();

    return scrGetIntPara(0) <= cmdTimer;
}

// FUN_0035b090
u32 scrCommand_PUT()
{
    s32 param;

    param = scrGetIntPara(0);
    printf("PUT -> %d\n", param);

    return true;
}

// FUN_0035b0d0
u32 scrCommand_PUTSTR()
{
    char* param;

    param = scrGetStrPara(0);
    printf("PUTSTR -> %s\n", param);

    return true;
}

// FUN_0035b110
u32 scrCommand_SWITCH()
{
    s32 caseIdx;
    s32 lblIdx;

    caseIdx = scrGetIntPara(0);
    if (caseIdx < 0)
    {
        return true;
    }

    K_ASSERT(caseIdx <= 6, 342);

    lblIdx = scrGetIntPara(caseIdx + 1);
    if (lblIdx < 0)
    {
        return true;
    }

    scrSetPC(scrGetLabelAddr(lblIdx));

    return true;
}

// FUN_0035B1B0
u32 scrCommand_GET_TRIGGERED_BUTTONS(void)
{
    scrSetIntReturnVal(gPads[HPAD_PORT_1].btn.justPressed & scrGetIntPara(0));

    return true;
}

// FUN_0035B1F0
u32 scrCommand_GET_HELD_BUTTONS(void)
{
    scrSetIntReturnVal(gPads[HPAD_PORT_1].btn.pressed & scrGetIntPara(0));

    return true;
}

// FUN_0035B230


u32 scrCommand_NOOP3(void)



{

  scrGetIntPara(0);

  scrGetIntPara(1);

  scrGetIntPara(2);

  return 1;

}


// FUN_0035B270
u32 scrCommand_NOOP(void)
{
  return 1;
}

// FUN_0035b280
u32 scrCommand_SCR_RUN()
{
    s32 prcdIdx;
    u32 priority;
    ScrData* scr;
    ScrContentEntry* entries;
    KwlnTask* task;

    prcdIdx = scrGetIntPara(0);

    scr = scrGetCurrent();
    if (scr == NULL)
    {
        return true;
    }

    if (scr->task == NULL)
    {
        /* Retail stores this text as EUC-JP: "※警告:SCR_RUN()このコマンドはプロセス型スクリプトでのみ有効です。" */
        printf("warning %s %d  "
               "\xa2\xa8\xb7\xd9\xb9\xf0:SCR_RUN()\xa4\xb3\xa4\xce\xa5\xb3\xa5\xde"
               "\xa5\xf3\xa5\xc9\xa4\xcf\xa5\xd7\xa5\xed\xa5\xbb\xa5\xb9\xb7\xbf"
               "\xa5\xb9\xa5\xaf\xa5\xea\xa5\xd7\xa5\xc8\xa4\xc7\xa4\xce\xa4\xdf"
               "\xcd\xad\xb8\xfa\xa4\xc7\xa4\xb9\xa1\xa3\n",
               "scrCommonCommand.c",
               459);
    
        return true;
    }

    if (prcdIdx < 0 ||
        prcdIdx >= (entries = scr->entries)[SCR_CONTENT_TYPE_PROCEDURE].elementCount)
    {
        return true;
    }

    priority = scr->task->priority + scrGetIntPara(1);

    task = scrCreateTask(priority,
                         scr->scrHeader,
                         entries,
                         scr->proceduresContent,
                         scr->labelsContent,
                         scr->instrContent,
                         scr->msgContentHeader,
                         scr->stringsContent,
                         prcdIdx);

    scrSetIntReturnVal((s32)task);

    return true;
}

// FUN_0035b390
u32 scrCommand_SCR_KILL()
{
    KwlnTask* task;

    task = (KwlnTask*)scrGetIntPara(0);

    if (!dds3ProcessExists(task))
    {
        return true;
    }

    dds3KillProcess(task, 1);

    return true;
}

/* Script command: waits until the process whose task handle is parameter 0 is ABSENT, whatever the cause (scrTraceCode.c yields without popping or
 * advancing while this returns false). The mnemonic is the upstream map's, not a retail identifier: it is not a synchronous kill (that is
 * scrCommand_SCR_KILL above) and not an exit-code query. */
// FUN_0035b400
u32 scrCommand_SCR_WAIT_EXIT()
{
    KwlnTask* task;

    task = (KwlnTask*)scrGetIntPara(0);

    return dds3ProcessExists(task) == false;
}




// 'unused1' and 'unused2' were probably 'runningDelay' and 'destroyDelay',
// but instead of using 'kwlnTaskInitEx' they used the normal one for some reason







/* ---- Recovered range 0x35AE50-0x35AFA0 (Ghidra reference, pending match) ---- */







// FUN_0035b440
u32 scrCommand_SCR_EXISTS()
{
    KwlnTask* task;

    task = (KwlnTask*)scrGetIntPara(0);

    if (dds3ProcessExists(task))
    {
        scrSetIntReturnVal(true);
    }
    else
    {
        scrSetIntReturnVal(false);
    }

    return true;
}

// FUN_0035b4a0
u32 scrCommand_SCR_GET_TIMER()
{
    KwlnTask* task;

    task = (KwlnTask*)scrGetIntPara(0);

    if (!dds3ProcessExists(task))
    {
        scrSetIntReturnVal(false);
    }
    else
    {
        scrSetIntReturnVal(dds3GetProcessTimer(task));
    }

    return true;
}

// FUN_0035b520
u32 scrCommand_SQRT()
{
    f32 param;

    param = scrGetFloatPara(0);

    scrSetFloatReturnVal(sqrtf(param));
    // BUG: no return
}

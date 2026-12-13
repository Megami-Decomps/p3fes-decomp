#include "Script/scr.h"
#include "Script/scrTraceCode.h"
#include "Script/scrScriptProcess.h"
#include "Script/scrCommonCommand.h"
#include "Kosaka/k_assert.h"
#include "Kosaka/k_data.h"
#include "h_dbprt.h"
#include "temporary.h"
#include "Main/datSocialLink.h"
#include "Script/scrTypes.h"



static ScrMemory sMemory;         // 00957c00
ScrMemory* gScrMemory = &sMemory; // 007cca5c

static ScrData* sCurrScript; // 007ce5a8. Current script being executed

static s32 sOpRightType; // 007ce5a4
static s32 sOpLeftType;  // 007ce5a0
static f32 sOpFRes;      // 007ce59c
static f32 sOpRightFVal; // 007ce598
static f32 sOpLeftFVal;  // 007ce594
static s32 sOpIRes;      // 007ce590
static s32 sOpRightIVal; // 007ce58c
static s32 sOpLeftIVal;  // 007ce588

static u32 CodeFunc_PushI(ScrData* scr);
static u32 CodeFunc_PushS(ScrData* scr);
static u32 CodeFunc_PushF(ScrData* scr);
static u32 CodeFunc_PushIX(ScrData* scr);
static u32 CodeFunc_PushIF(ScrData* scr);
static u32 CodeFunc_PushLIX(ScrData* scr);
static u32 CodeFunc_PushLFX(ScrData* scr);
static u32 CodeFunc_PushSTR(ScrData* scr);
static u32 CodeFunc_PushREG(ScrData* scr);
static u32 CodeFunc_PopIX(ScrData* scr);
static u32 CodeFunc_PopFX(ScrData* scr);
static u32 CodeFunc_PopLIX(ScrData* scr);
static u32 CodeFunc_PopLFX(ScrData* scr);
static u32 CodeFunc_Proc(ScrData* scr);
static u32 CodeFunc_Comm(ScrData* scr);
static u32 CodeFunc_End(ScrData* scr);
static u32 CodeFunc_Jmp(ScrData* scr);
static u32 CodeFunc_Call(ScrData* scr);
static u32 CodeFunc_Run(ScrData* scr);
static u32 CodeFunc_Goto(ScrData* scr);
static u32 CodeFunc_Add(ScrData* scr);
static u32 CodeFunc_Sub(ScrData* scr);
static u32 CodeFunc_Mul(ScrData* scr);
static u32 CodeFunc_Div(ScrData* scr);
static u32 CodeFunc_Minus(ScrData* scr);
static u32 CodeFunc_Not(ScrData* scr);
static u32 CodeFunc_Or(ScrData* scr);
static u32 CodeFunc_And(ScrData* scr);
static u32 CodeFunc_Eq(ScrData* scr);
static u32 CodeFunc_Neq(ScrData* scr);
static u32 CodeFunc_S(ScrData* scr);
static u32 CodeFunc_L(ScrData* scr);
static u32 CodeFunc_SE(ScrData* scr);
static u32 CodeFunc_LE(ScrData* scr);
static u32 CodeFunc_IF(ScrData* scr);

typedef u32 (*CodeFunc)(ScrData* scr);

// 0069d3e0
static const CodeFunc sCodeFuncTable[SCR_CODEFUNC_MAX] =
{
    CodeFunc_PushI, CodeFunc_PushF, CodeFunc_PushIX, CodeFunc_PushIF, CodeFunc_PushREG,
    CodeFunc_PopIX, CodeFunc_PopFX, CodeFunc_Proc, CodeFunc_Comm, CodeFunc_End,
    CodeFunc_Jmp, CodeFunc_Call, CodeFunc_Run, CodeFunc_Goto, CodeFunc_Add,
    CodeFunc_Sub, CodeFunc_Mul, CodeFunc_Div, CodeFunc_Minus, CodeFunc_Not,
    CodeFunc_Or, CodeFunc_And, CodeFunc_Eq, CodeFunc_Neq, CodeFunc_S,
    CodeFunc_L, CodeFunc_SE, CodeFunc_LE, CodeFunc_IF, CodeFunc_PushS,
    CodeFunc_PushLIX, CodeFunc_PushLFX, CodeFunc_PopLIX, CodeFunc_PopLFX, CodeFunc_PushSTR
};

static inline void PushInt(ScrData* scr, s32 val)
{
    K_ASSERT(scr->sp < SCR_STACK_RET, 43);

    scr->stackTypes[scr->sp] = SCR_STACK_TYPE_INTEGER;
    scr->stackValues[scr->sp].iVal = val;
    scr->sp++;
}

static inline void PushFloat(ScrData* scr, f32 val)
{
    K_ASSERT(scr->sp < SCR_STACK_RET, 55);

    scr->stackTypes[scr->sp] = SCR_STACK_TYPE_FLOAT;
    scr->stackValues[scr->sp].fVal = val;
    scr->sp++;
}

static inline void PushString(ScrData* scr, char* str)
{
    K_ASSERT(scr->sp < SCR_STACK_RET, 69);

    scr->stackTypes[scr->sp] = SCR_STACK_TYPE_STRING;
    scr->stackValues[scr->sp].strVal = str;
    scr->sp++;
}

static inline void PushPC(ScrData* scr, s32 val)
{
    K_ASSERT(scr->sp < SCR_STACK_RET, 111);

    scr->stackTypes[scr->sp] = SCR_STACK_TYPE_ADDR;
    scr->stackValues[scr->sp].iVal = val;
    scr->sp++;
}

static inline s32 PopInt(ScrData* scr)
{
    s32 sp;
    f32* f;

    K_ASSERT(scr->sp > 0, 122);

    sp = --scr->sp;

    switch (scr->stackTypes[sp])
    {
        case SCR_STACK_TYPE_INTEGER: // fallthrough
        case SCR_STACK_TYPE_ADDR:    return scr->stackValues[sp].iVal;
        case SCR_STACK_TYPE_FLOAT:   return (s32)scr->stackValues[sp].fVal;

        case SCR_STACK_TYPE_INT_VAR: return gScrMemory->i[scr->stackValues[sp].iVal];
        case SCR_STACK_TYPE_FLOAT_VAR:
            f = &gScrMemory->f[scr->stackValues[sp].iVal];
            return (s32)*f;
    }

    K_ABORT_STUB("PopInt(..) invalid stack type!!\n", 135);

    return 0;
}

/* Require a nonempty stack. Pop one value, converting integers to float and resolving types 2 and 3 through the
 * global script integer and float arrays. A return address or unknown type calls K_AbortStub and yields 0.0f after the
 * pop. */
static inline f32 PopFloat(ScrData* scr)
{
    s32 sp;
    f32* f;

    K_ASSERT(scr->sp > 0, 146);

    sp = --scr->sp;

    switch (scr->stackTypes[sp])
    {
        case SCR_STACK_TYPE_INTEGER: return (f32)scr->stackValues[sp].iVal;

        case SCR_STACK_TYPE_ADDR:
            K_ABORT_STUB("PopFloat(..) invalid stack type(RET)!!\n", 152);
            return 0.0f;

        case SCR_STACK_TYPE_FLOAT: return scr->stackValues[sp].fVal;

        case SCR_STACK_TYPE_INT_VAR: return (f32)gScrMemory->i[scr->stackValues[sp].iVal];
        case SCR_STACK_TYPE_FLOAT_VAR:
            f = &gScrMemory->f[scr->stackValues[sp].iVal];
            return *f;
    }

    K_ABORT_STUB("PopFloat(..) invalid stack type(?)!!\n", 161);

    return 0.0f;
}

// FUN_0035c300. Push an immediate int value 
static u32 CodeFunc_PushI(ScrData* scr)
{
    PushInt(scr, scr->instrContent[++scr->pc].iOperand);
    scr->pc++;

    return CODEFUNC_NEXTINSTR;
}

// FUN_0035c3b0. Push an immediate short value
static u32 CodeFunc_PushS(ScrData* scr)
{
    PushInt(scr, scr->instrContent[scr->pc].opOperand16.sOperand);
    scr->pc++;
    
    return CODEFUNC_NEXTINSTR;
}

// FUN_0035c450. Push an immediate float value
static u32 CodeFunc_PushF(ScrData* scr)
{
    PushFloat(scr, scr->instrContent[++scr->pc].fOperand);
    scr->pc++;

    return CODEFUNC_NEXTINSTR;
}

// FUN_0035c500. Push an int from the VM memory
static u32 CodeFunc_PushIX(ScrData* scr)
{
    PushInt(scr, gScrMemory->i[scr->instrContent[scr->pc].opOperand16.sOperand]);
    scr->pc++;

    return CODEFUNC_NEXTINSTR;
}

// FUN_0035c5b0. Push a float from the VM memory
static u32 CodeFunc_PushIF(ScrData* scr)
{
    f32* f;

    f = &gScrMemory->f[scr->instrContent[scr->pc].opOperand16.sOperand];
    PushFloat(scr, *f);
    scr->pc++;

    return CODEFUNC_NEXTINSTR;
}

// FUN_0035c660
static u32 CodeFunc_PushLIX(ScrData* scr)
{
    PushInt(scr, scr->localInt[scr->instrContent[scr->pc].opOperand16.sOperand]);
    scr->pc++;

    return CODEFUNC_NEXTINSTR;
}

// FUN_0035c710
static u32 CodeFunc_PushLFX(ScrData* scr)
{
    PushFloat(scr, scr->localFloat[scr->instrContent[scr->pc].opOperand16.sOperand]);
    scr->pc++;

    return CODEFUNC_NEXTINSTR;
}

// FUN_0035c7c0
static u32 CodeFunc_PushSTR(ScrData* scr)
{
    char* str;

    str = scr->stringsContent;
    str += scr->instrContent[scr->pc].opOperand16.sOperand;
    PushString(scr, str);
    scr->pc++;

    return CODEFUNC_NEXTINSTR;
}

// FUN_0035c870. Push return value
static u32 CodeFunc_PushREG(ScrData* scr)
{
    K_ASSERT(scr->sp < SCR_STACK_RET, 268);

    scr->stackTypes[scr->sp] = scr->stackTypes[SCR_STACK_RET];
    scr->stackValues[scr->sp] = scr->stackValues[SCR_STACK_RET];
    scr->sp++;

    scr->pc++;

    return CODEFUNC_NEXTINSTR;
}

// FUN_0035c900
static u32 CodeFunc_PopIX(ScrData* scr)
{
    gScrMemory->i[scr->instrContent[scr->pc].opOperand16.sOperand] = PopInt(scr);
    scr->pc++;

    return CODEFUNC_NEXTINSTR;
}

// FUN_0035ca70
static u32 CodeFunc_PopFX(ScrData* scr)
{
    f32 val;
    f32* f;

    val = PopFloat(scr);
    f = &gScrMemory->f[scr->instrContent[scr->pc].opOperand16.sOperand];
    *f = val;

    scr->pc++;

    return CODEFUNC_NEXTINSTR;
}

// FUN_0035cc00
static u32 CodeFunc_PopLIX(ScrData* scr)
{
    scr->localInt[scr->instrContent[scr->pc].opOperand16.sOperand] = PopInt(scr);
    scr->pc++;

    return CODEFUNC_NEXTINSTR;
}

// FUN_0035cd70
static u32 CodeFunc_PopLFX(ScrData* scr)
{
    scr->localFloat[scr->instrContent[scr->pc].opOperand16.sOperand] = PopFloat(scr);
    scr->pc++;

    return CODEFUNC_NEXTINSTR;
}

// FUN_0035cf00. Start procedure
static u32 CodeFunc_Proc(ScrData* scr)
{
    scr->pc++;

    return CODEFUNC_NEXTINSTR;
}

/* COMM: the C return controls dispatch. Zero yields without a VM pop or PC advance. Nonzero pops
 * paramCount words and advances only if the PC is unchanged. PUSHREG copies tagged slot 27, not the C
 * return; the slot need not be fresh, and even a yielding handler can publish a result. */
// FUN_0035cf20. Call a native function
static u32 CodeFunc_Comm(ScrData* scr)
{
    ScrCmdFunc cmdFunc;
    u32 savedPc;
    u32 cmdFuncRes;
    s32 cmdIdx;

    cmdIdx = scr->instrContent[scr->pc].opOperand16.sOperand;
    /* K_Assert returns: even an out-of-range signed index or null handler proceeds to the call. The third
     * test itself loads cmdFunc; keep it evaluated. The pop below has no stack check. */
    K_ASSERT(cmdIdx >= 0, 342);
    K_ASSERT(cmdIdx < gScrCmdTable.count, 343);
    K_ASSERT((cmdFunc = gScrCmdTable.cmds[cmdIdx].func) != NULL, 344);

    savedPc = scr->pc;
    sCurrScript = scr;

    if (!cmdFunc())
    {
        return CODEFUNC_YIELD;
    }

    scr->sp -= gScrCmdTable.cmds[cmdIdx].paramCount;

    if (savedPc == scr->pc)
    {
        scr->pc++;
    }

    return CODEFUNC_NEXTINSTR;
}

/* END with an empty stack stops the script (scrScriptProcess returns KWLNTASK_STOP, scheduling task
 * destruction). With a CALL address on top, resume at the saved PC + 1. */
// FUN_0035d040
static u32 CodeFunc_End(ScrData* scr)
{
    if (scr->sp == 0)
    {
        return CODEFUNC_STOP;
    }
    
    K_ASSERT(scr->stackTypes[scr->sp - 1] == SCR_STACK_TYPE_ADDR, 383);

    scr->pc = PopInt(scr);
    scr->pc++;

    return CODEFUNC_NEXTINSTR;
}

// FUN_0035d1d0. Jump to a procedure
static u32 CodeFunc_Jmp(ScrData* scr)
{
    s16 prcdIdx;

    prcdIdx = scr->instrContent[scr->pc].opOperand16.sOperand;
    scr->pc = scr->proceduresContent[prcdIdx].addr;

    return CODEFUNC_NEXTINSTR;
}

// FUN_0035d210. Call a procedure + push PC
static u32 CodeFunc_Call(ScrData* scr)
{
    PushPC(scr, scr->pc);
    scr->pc = scr->proceduresContent[scr->instrContent[scr->pc].opOperand16.sOperand].addr;

    return CODEFUNC_NEXTINSTR;
}

// FUN_0035d2c0
static u32 CodeFunc_Run(ScrData* scr)
{
    K_ABORT_STUB("CodeFunc_Run(..) Can't running command!!\n", 416);

    scr->pc++;

    return CODEFUNC_NEXTINSTR;
}

// FUN_0035d310. Jump to a label
static u32 CodeFunc_Goto(ScrData* scr)
{
    s16 lblIdx;

    lblIdx = scr->instrContent[scr->pc].opOperand16.sOperand;
    scr->pc = scr->labelsContent[lblIdx].addr;

    return CODEFUNC_NEXTINSTR;
}

// FUN_0035d350
static void scrOperation(ScrData* scr, u32 type)
{
    s32 sp;
    K_ASSERT(scr->sp >= 2, 441);
    sp = scr->sp;

    sOpLeftType = scr->stackTypes[sp - 1];
    sOpRightType = scr->stackTypes[sp - 2];

    // int
    if ((sOpLeftType == SCR_STACK_TYPE_INTEGER || sOpLeftType == 2) &&
       ((sOpRightType == SCR_STACK_TYPE_INTEGER || sOpRightType == 2)))
    {
        sOpLeftIVal = PopInt(scr);
        sOpRightIVal = PopInt(scr);

        switch (type)
        {
            case SCR_OPERATION_ADD: sOpIRes = sOpLeftIVal + sOpRightIVal; break;
            case SCR_OPERATION_SUB: sOpIRes = sOpLeftIVal - sOpRightIVal; break;
            case SCR_OPERATION_MUL: sOpIRes = sOpLeftIVal * sOpRightIVal; break;
            case SCR_OPERATION_DIV:
                K_ASSERT(sOpRightIVal != 0, 460);
                sOpIRes = sOpLeftIVal / sOpRightIVal; 
                break;

            case SCR_OPERATION_OR:
                if (sOpLeftIVal != 0 || sOpRightIVal != 0)
                {
                    sOpIRes = true;
                }
                else
                {
                    sOpIRes = false;
                }
                break;
            
            case SCR_OPERATION_AND:
                if (sOpLeftIVal != 0 && sOpRightIVal != 0)
                {
                    sOpIRes = true;
                }
                else
                {
                    sOpIRes = false;
                }
                break;
            
            case SCR_OPERATION_EQ:
                if (sOpLeftIVal == sOpRightIVal)
                {
                    sOpIRes = true;
                }
                else
                {
                    sOpIRes = false;
                }
                break;

            case SCR_OPERATION_NEQ:
                if (sOpLeftIVal != sOpRightIVal)
                {
                    sOpIRes = true;
                }
                else
                {
                    sOpIRes = false;
                }
                break;
            
            case SCR_OPERATION_S:
                if (sOpLeftIVal < sOpRightIVal)
                {
                    sOpIRes = true;
                }
                else
                {
                    sOpIRes = false;
                }
                break;
            
            case SCR_OPERATION_L:
                if (sOpLeftIVal > sOpRightIVal)
                {
                    sOpIRes = true;
                }
                else
                {
                    sOpIRes = false;
                }
                break;

            case SCR_OPERATION_SE:
                if (sOpLeftIVal <= sOpRightIVal)
                {
                    sOpIRes = true;
                }
                else
                {
                    sOpIRes = false;
                }
                break;

            case SCR_OPERATION_LE:
                if (sOpLeftIVal >= sOpRightIVal)
                {
                    sOpIRes = true;
                }
                else
                {
                    sOpIRes = false;
                }
        }

        PushInt(scr, sOpIRes);
        return;
    }

    // float

    sOpLeftFVal = PopFloat(scr);
    sOpRightFVal = PopFloat(scr);

    switch (type)
    {
        case SCR_OPERATION_ADD: sOpFRes = sOpLeftFVal + sOpRightFVal; break; // PushFloat
        case SCR_OPERATION_SUB: sOpFRes = sOpLeftFVal - sOpRightFVal; break; // PushFloat
        case SCR_OPERATION_MUL: sOpFRes = sOpLeftFVal * sOpRightFVal; break; // PushFloat
        case SCR_OPERATION_DIV:
            K_ASSERT(sOpRightFVal != 0.0f, 527);
            sOpFRes = sOpLeftFVal / sOpRightFVal; 
            break; // PushFloat

        case SCR_OPERATION_OR:
            if (sOpLeftFVal != 0.0f || sOpRightFVal != 0.0f)
            {
                sOpIRes = true;
            }
            else
            {
                sOpIRes = false;
            }

            PushInt(scr, sOpIRes);
            return;
        
        case SCR_OPERATION_AND:
            if (sOpLeftFVal != 0.0f && sOpRightFVal != 0.0f)
            {
                sOpIRes = true;
            }
            else
            {
                sOpIRes = false;
            }

            PushInt(scr, sOpIRes);
            return;

        case SCR_OPERATION_EQ:
            if (sOpLeftFVal == sOpRightFVal)
            {
                sOpIRes = true;
            }
            else
            {
                sOpIRes = false;
            }

            PushInt(scr, sOpIRes);
            return;

        case SCR_OPERATION_NEQ:
            if (sOpLeftFVal != sOpRightFVal)
            {
                sOpIRes = true;
            }
            else
            {
                sOpIRes = false;
            }

            PushInt(scr, sOpIRes);
            return;

        case SCR_OPERATION_S:
            if (sOpLeftFVal < sOpRightFVal)
            {
                sOpIRes = true;
            }
            else
            {
                sOpIRes = false;
            }

            PushInt(scr, sOpIRes);
            return;

        case SCR_OPERATION_L:
            if (sOpLeftFVal > sOpRightFVal)
            {
                sOpIRes = true;
            }
            else
            {
                sOpIRes = false;
            }

            PushInt(scr, sOpIRes);
            return;

        case SCR_OPERATION_SE:
            if (sOpLeftFVal <= sOpRightFVal)
            {
                sOpIRes = true;
            }
            else
            {
                sOpIRes = false;
            }

            PushInt(scr, sOpIRes);
            return;

        case SCR_OPERATION_LE:
            if (sOpLeftFVal >= sOpRightFVal)
            {
                sOpIRes = true;
            }
            else
            {
                sOpIRes = false;
            }

            PushInt(scr, sOpIRes);
            return;
    }

    PushFloat(scr, sOpFRes);
}

// FUN_0035dfe0
static u32 CodeFunc_Add(ScrData* scr)
{
    scrOperation(scr, SCR_OPERATION_ADD);
    scr->pc++;

    return CODEFUNC_NEXTINSTR;
}

// FUN_0035e020
static u32 CodeFunc_Sub(ScrData* scr)
{
    scrOperation(scr, SCR_OPERATION_SUB);
    scr->pc++;

    return CODEFUNC_NEXTINSTR;
}

// FUN_0035e060
static u32 CodeFunc_Mul(ScrData* scr)
{
    scrOperation(scr, SCR_OPERATION_MUL);
    scr->pc++;

    return CODEFUNC_NEXTINSTR;
}

// FUN_0035e0a0
static u32 CodeFunc_Div(ScrData* scr)
{
    scrOperation(scr, SCR_OPERATION_DIV);
    scr->pc++;

    return CODEFUNC_NEXTINSTR;
}

/* Opcode handler MINUS: negates the value on top of the script stack (integer, float, or the memory slot it names);
 * asserts on an address operand. */
// FUN_0035e0e0
static u32 CodeFunc_Minus(ScrData* scr)
{
    s32 sp;
    f32* f;

    K_ASSERT(scr->sp > 0, 642);

    sp = scr->sp;
    switch (scr->stackTypes[sp - 1])
    {
        case SCR_STACK_TYPE_INTEGER:
            scr->stackValues[sp - 1].iVal = -scr->stackValues[sp - 1].iVal;
            break;

        case SCR_STACK_TYPE_ADDR:
            K_ABORT_STUB("CodeFunc_Minus(..) invalid stack type(RET)!!\n", 648); 
            break;

        case SCR_STACK_TYPE_FLOAT:
            scr->stackValues[sp - 1].fVal = -scr->stackValues[sp - 1].fVal;
            break;

        case SCR_STACK_TYPE_INT_VAR:
            gScrMemory->i[scr->stackValues[sp - 1].iVal] = -gScrMemory->i[scr->stackValues[sp - 1].iVal];
            break;
            
        case SCR_STACK_TYPE_FLOAT_VAR:
            f = &gScrMemory->f[scr->stackValues[sp - 1].iVal];
            *f = -(*f);
            break;
        
        default: K_ABORT_STUB("CodeFunc_Minus(..) invalid stack type(?)!!\n", 662);
    }

    scr->pc++;

    return CODEFUNC_NEXTINSTR;
}

/* Opcode handler NOT: replaces the stack top by its logical negation (1 when it was 0). */
// FUN_0035e250
static u32 CodeFunc_Not(ScrData* scr)
{
    u32 res;

    K_ASSERT(scr->sp > 0, 677);

    switch (scr->stackTypes[scr->sp - 1])
    {
        case SCR_STACK_TYPE_INTEGER: // fallthrough
        case SCR_STACK_TYPE_INT_VAR:
            res = PopInt(scr) == 0;
            PushInt(scr, res);
            break;

        case SCR_STACK_TYPE_FLOAT: // fallthrough
        case SCR_STACK_TYPE_FLOAT_VAR:
            res = PopFloat(scr) == 0.0f;
            PushInt(scr, res);
            break;

        case SCR_STACK_TYPE_ADDR:
            K_ABORT_STUB("CodeFunc_Not(..) invalid stack type(RET)!!\n", 696);
            break;
        
        default:
            K_ABORT_STUB("CodeFunc_Not(..) invalid stack type(?)!!\n", 699);
    }

    scr->pc++;

    return CODEFUNC_NEXTINSTR;
}

// FUN_0035e650
static u32 CodeFunc_Or(ScrData* scr)
{
    scrOperation(scr, SCR_OPERATION_OR);
    scr->pc++;

    return CODEFUNC_NEXTINSTR;
}

// FUN_0035e690
static u32 CodeFunc_And(ScrData* scr)
{
    scrOperation(scr, SCR_OPERATION_AND);
    scr->pc++;

    return CODEFUNC_NEXTINSTR;
}

// FUN_0035e6d0. Equal
static u32 CodeFunc_Eq(ScrData* scr)
{
    scrOperation(scr, SCR_OPERATION_EQ);
    scr->pc++;

    return CODEFUNC_NEXTINSTR;
}

// FUN_0035e710. Not equal
static u32 CodeFunc_Neq(ScrData* scr)
{
    scrOperation(scr, SCR_OPERATION_NEQ);
    scr->pc++;

    return CODEFUNC_NEXTINSTR;
}

// FUN_0035e750. Smaller
static u32 CodeFunc_S(ScrData* scr)
{
    scrOperation(scr, SCR_OPERATION_S);
    scr->pc++;

    return CODEFUNC_NEXTINSTR;
}

// FUN_0035e790. Larger
static u32 CodeFunc_L(ScrData* scr)
{
    scrOperation(scr, SCR_OPERATION_L);
    scr->pc++;

    return CODEFUNC_NEXTINSTR;
}

// FUN_0035e7d0. Smaller equal
static u32 CodeFunc_SE(ScrData* scr)
{
    scrOperation(scr, SCR_OPERATION_SE);
    scr->pc++;

    return CODEFUNC_NEXTINSTR;
}

// FUN_0035e810. Larger equal
static u32 CodeFunc_LE(ScrData* scr)
{
    scrOperation(scr, SCR_OPERATION_LE);
    scr->pc++;

    return CODEFUNC_NEXTINSTR;
}

/* Opcode handler IF: pops the condition and jumps to the label when it is false (the `if !(...) goto` form of the
 * disassembly), otherwise falls through. */
// FUN_0035e850
static u32 CodeFunc_IF(ScrData* scr)
{
    u32 res;

    K_ASSERT(scr->sp > 0, 804);

    switch (scr->stackTypes[scr->sp - 1])
    {
        case SCR_STACK_TYPE_INTEGER: // fallthrough
        case SCR_STACK_TYPE_INT_VAR:
            res = PopInt(scr);
            break;

        case SCR_STACK_TYPE_FLOAT: // fallthrough
        case SCR_STACK_TYPE_FLOAT_VAR:
            if (PopFloat(scr) == 0.0f)
            {
                res = false;
            }
            else
            {
                res = true;
            }
            break;

        case SCR_STACK_TYPE_ADDR:
            K_ABORT_STUB("CodeFunc_IF(..) invalid stack type(RET)!!\n", 818);
            res = false;
            break;
        
        default:
            K_ABORT_STUB("CodeFunc_IF(..) invalid stack type(?)!!\n", 822);
            res = false;
    }

    if (res)
    {
        scr->pc++;
    }
    else
    {
        scr->pc = scr->labelsContent[scr->instrContent[scr->pc].opOperand16.sOperand].addr;
    }

    return CODEFUNC_NEXTINSTR;   
}

/* Runs the current script: fetches each instruction, dispatches its opcode through the handler table and loops until
 * a handler asks to stop (wait, end, a command that is not done). */
// FUN_0035ebf0
u32 scrExecuteUntilYieldOrStop(ScrData* scr)
{
    s16 opCode;
    u32 codeFuncRet;
    ScrInstruction* instruction;

    while (true)
    {
        opCode = scr->instrContent[scr->pc].opOperand16.opCode;
        K_ASSERT(opCode >= SCR_CODEFUNC_PUSHI, 895);
        K_ASSERT(opCode < SCR_CODEFUNC_MAX, 896);

        /* Only the 16-bit operand is logged, not the opcode, PC or script. Different sites can look
         * identical. */
        if (gTraceCode == true)
        {
            instruction = &scr->instrContent[scr->pc];
            H_Dbprt_FmtLog(">>>SCRIPT TRACE <0x%X>\n", instruction->opOperand16.sOperand);
        }

        codeFuncRet = sCodeFuncTable[opCode](scr);

        if (codeFuncRet == CODEFUNC_STOP)
        {
            scr->cmdTimer = 0;

            return SCRTRACE_STOP;
        }

        if (codeFuncRet != CODEFUNC_YIELD)
        {
            if (codeFuncRet == CODEFUNC_NEXTINSTR)
            {
                scr->cmdTimer = 0;
                continue;
            }
        }
        else
        {
            scr->cmdTimer++;
            scr->timer++;

            return SCRTRACE_YIELD;
        }
    }
}

/* Returns script command parameter `paramIdx` as an integer; parameter 0 is the LAST argument pushed by the script
 * call (the stack top). */
// FUN_0035ed20
s32 scrGetIntPara(s32 paramIdx)
{
    s32 paramSP;
    s32 varIdx;
    f32* f;

    paramSP = sCurrScript->sp - (paramIdx + 1);
    K_ASSERT((paramIdx + 1) <= sCurrScript->sp, 943);

    switch (sCurrScript->stackTypes[paramSP])
    {
        case SCR_STACK_TYPE_INTEGER: // fallthrough
        case SCR_STACK_TYPE_ADDR:    return sCurrScript->stackValues[paramSP].iVal;
        case SCR_STACK_TYPE_FLOAT:   return (s32)sCurrScript->stackValues[paramSP].fVal;

        case SCR_STACK_TYPE_INT_VAR: return gScrMemory->i[sCurrScript->stackValues[paramSP].iVal];
        case SCR_STACK_TYPE_FLOAT_VAR:
            f = &gScrMemory->f[sCurrScript->stackValues[paramSP].iVal];
            return (s32)*f;
    }

    K_ABORT_STUB("scrGetIntPara(..) invalid stack type!!\n", 956);

    return 0;
}

/* Returns script command parameter `paramIdx` as a float (an integer is converted, a memory slot is read); parameter
 * 0 is the last argument pushed. */
// FUN_0035ee60
f32 scrGetFloatPara(s32 paramIdx)
{
    s32 paramSP;
    f32* f;

    paramSP = sCurrScript->sp - (paramIdx + 1);
    K_ASSERT((paramIdx + 1) <= sCurrScript->sp, 975);

    switch (sCurrScript->stackTypes[paramSP])
    {
        case SCR_STACK_TYPE_INTEGER: // fallthrough
        case SCR_STACK_TYPE_ADDR:    return (f32)sCurrScript->stackValues[paramSP].iVal;
        case SCR_STACK_TYPE_FLOAT:   return sCurrScript->stackValues[paramSP].fVal;

        case SCR_STACK_TYPE_INT_VAR: return (f32)gScrMemory->i[sCurrScript->stackValues[paramSP].iVal];
        case SCR_STACK_TYPE_FLOAT_VAR:
            f = &gScrMemory->f[sCurrScript->stackValues[paramSP].iVal];
            return *f;
    }

    K_ABORT_STUB("scrGetFloatPara(..) invalid stack type!!\n", 988);

    return 0.0f;
}

// FUN_0035efa0
char* scrGetStrPara(s32 paramIdx)
{
    s32 paramSP;

    paramSP = sCurrScript->sp - (paramIdx + 1);
    K_ASSERT((paramIdx + 1) <= sCurrScript->sp, 1005);

    switch (sCurrScript->stackTypes[paramSP])
    {
        case SCR_STACK_TYPE_STRING:
            return sCurrScript->stackValues[paramSP].strVal;

        case SCR_STACK_TYPE_INTEGER: // fallthrough
        case SCR_STACK_TYPE_FLOAT:   // fallthrough
        case SCR_STACK_TYPE_INT_VAR:                      // fallthrough
        case SCR_STACK_TYPE_FLOAT_VAR:                      // fallthrough
        case SCR_STACK_TYPE_ADDR:    // fallthrough
        default:
            K_ABORT_STUB("scrGetStrPara(..) invalid stack type!!\n", 1016);
            return NULL;
    }
}

// FUN_0035f060. Store retVal as an int in the current script's return slot (stackTypes[SCR_STACK_RET] = INTEGER, stackValues[SCR_STACK_RET].iVal; slot 27, include/Script/scr.h), which the CALL / command handler's own C return value does not touch
void scrSetIntReturnVal(s32 retVal)
{
    sCurrScript->stackTypes[SCR_STACK_RET] = SCR_STACK_TYPE_INTEGER;
    sCurrScript->stackValues[SCR_STACK_RET].iVal = retVal;
}

// FUN_0035f080. Store retVal as a float in the current script's return slot (stackTypes[SCR_STACK_RET] = FLOAT, stackValues[SCR_STACK_RET].fVal; slot 27)
void scrSetFloatReturnVal(f32 retVal)
{
    sCurrScript->stackTypes[SCR_STACK_RET] = SCR_STACK_TYPE_FLOAT;
    sCurrScript->stackValues[SCR_STACK_RET].fVal = retVal;
}

// FUN_0035f0a0
u32 scrGetLabelAddr(s32 lblIdx)
{
    K_ASSERT(lblIdx >= 0, 1067);
    K_ASSERT(lblIdx < sCurrScript->entries[SCR_CONTENT_TYPE_LABEL].elementCount, 1068);

    return sCurrScript->labelsContent[lblIdx].addr;
}

// FUN_0035f120
void scrSetPC(u32 pc)
{
    sCurrScript->pc = pc;
}

// FUN_0035f130
u32 scrGetCmdTimer()
{
    return sCurrScript->cmdTimer;
}

// FUN_0035f140
s32 scrGetMesHandleIdx()
{
    return sCurrScript->mesHandleIdx;
}

// FUN_0035f150
ScrData* scrGetCurrent()
{
    return sCurrScript;
}

/* Returns the owner object stored in the current script task (read by the commands the task runs). */
// FUN_0035f160
void* scrGetUserData(void)
{
    return sCurrScript->userData;
}


#include "Kernel/Kwln/kwlnTask.h"



int datIsSocialLinkReversedOrPending(s32 socialLink);

void datClaimDayEventRewards(s32 slot);
















// FUN_0035f170
u32 scrComuStartSocialLink(void)
{
    s32 socialLink;

    socialLink = scrGetIntPara(0);
    datStartSocialLink(socialLink);
    return 1;
}


// 12 bytes. Wrapped so the table init compiles as mwcc's inline block copy
typedef struct
{
    s16 ids[6];
} ScrComuLinkIds;



/* Removing this loses scrComuFindBestSeesGirlLinkSlot (MATCH nd0 -> MISMATCH nd16) - measured W161. */
#pragma optimization_level 2

// 28 bytes. Payload for adminiChangeSeq(ADMINI_SEQ_COMU_EVENT?)
typedef struct
{
    u8 unkData[12]; // 0x00
    u32 eventId;    // 0x0c
    u32 variantId;  // 0x10. Variant id: the event reader's variantId (the prompt entry's arg / the output of comuTimerFindSchoolSceneEvent)
    u32 subVariantId; // 0x14. The event reader's sub-variant id
} ScrComuEventReq;








/* Removing this loses scrComuGetShoppingOfferPrice (MATCH nd0 -> MISMATCH nd7); loses scrComuRegisterShoppingOrder (MATCH nd0 -> MISMATCH nd7) - measured W161. */














typedef int code(...);
typedef struct {
  u64 xy;
  f32 z;
} EvtPosition65430;
typedef u8 bool;

typedef struct {
  u8 pad_00[0x80];
  s32 count;
  int *head;
  int *tail;
} MtEvtNodeList;
 
 
 
 


















// Transferred the matched node-walk shape: hoist the bound once, then advance
// the link before incrementing the counter. This improves nd216 -> nd189 at
// unchanged size 480/480; hidden-argument probes reached 504/480 and were reverted.
















/* W367 pragma probe: opt_loop_invariants on nd 61 -> 36; off nd 61; object 116/128. */


// Two honest branch-layout attempts were measured and reverted: an early return
// from the search loop regressed nd108 -> nd173/size260 -> 264; inverting the
// call test plus an early post-loop return regressed to nd118/size272.
#pragma opt_loop_invariants reset

















/* W367 pragma probe: opt_propagation off nd 1120 -> 1076; on nd 1120; object 1504/1584. */


#pragma opt_propagation reset






/* W367 pragma probe: opt_dead_assignments off nd 1471 -> 1426; on nd 1471; object 2220/2224. Stacked loop invariants exceeded the window (nd 1465, object 2228/2224). */


#pragma opt_dead_assignments reset
/* W367 pragma probe: opt_lifetimes on nd 1957 -> 1953; off nd 1957; object 2828/2960. */


// b210 floor: the only residual is call-argument setup order. At +0xc8/+0xcc,
// retail loads a2 before a0; at +0xec..+0x100, retail loads v0/addiu/andi,
// a3/t0 before a0, while b210 emits the independent a0 load first.
#pragma opt_lifetimes reset

// W295: the "call-argument setup order" here was fixable: retail loads the lh
// (arg3) before the stack fills and the lhu (arg1) last - two volatile-ordered
// temps reproduce it (same lever as evtUnitUpdateRotChange).


/* W367 pragma probe: opt_common_subs off nd 296 -> 280; on nd 296; object 512/528. */


#pragma opt_common_subs reset








// The first divergence suggests a 0x000ffc00 mask, but that informed spelling
// regressed nd219 -> nd224 and size392 -> 396, so it was reverted.
/* W367 pragma probe: opt_common_subs off nd 239 -> 170; on nd 239; object 400/400. */


// Corrected the case-0 byte contract to u8 (retail lbu). The seven remaining
// differing words are b210 call-argument setup order at +0x8c/+0x90 and
// +0xc8/+0xcc: retail materializes a1 before the independent a0 load.
#pragma opt_common_subs reset




// Caller-specific absolute BYTE-base loads reproduce retail's shared DAT offsets.
// A typed aggregate assignment and early stack-pointer local now reproduce
// retail's load/store staging; five reloc-masked words remain as b210 choices:
// a1 setup, v0/v1 load coloring, and independent store/call setup.
















/* W367 pragma probe: opt_loop_invariants on nd 103 -> 91; off nd 103; object 288/288. */


#pragma opt_loop_invariants reset






/* W367 pragma probe: opt_lifetimes on nd 404 -> 301; off nd 404; object 780/784. */


#pragma opt_lifetimes reset
/* W367 pragma probe: opt_lifetimes on nd 135 -> 125; off nd 135; object 300/336. */


#pragma opt_lifetimes reset
/* W367 stacked probe: opt_loop_invariants + opt_lifetimes nd 451 -> 431; singles 447/436; object 984/992. */


#pragma opt_lifetimes reset
#pragma opt_loop_invariants reset



// Removed an invented cast-only base local so the function uses param_3 directly.
// This improves nd245 -> nd244 at unchanged size348/352; the remaining first
// divergence is saved-register coloring and load/branch scheduling.
/* W367 pragma probe: opt_common_subs off nd 244 -> 212; on nd 244; object 348/352. */


#pragma opt_common_subs reset










/* W367 pragma probe: opt_common_subs off nd 836 -> 766; on nd 836; object 1388/1392. */


#pragma opt_common_subs reset














































/* W367 pragma probe: opt_loop_invariants on nd 296 -> 275; off nd 296; object 996/1024. */


#pragma opt_loop_invariants reset
/* W367 pragma probe: opt_loop_invariants on nd 886 -> 879; off nd 886; object 1396/1408. */


// Removing the decompiler's apparent t0 call-output assignment regressed
// nd224 -> nd234 at unchanged size376/384, so the assignment was restored.
#pragma opt_loop_invariants reset










/* W367 pragma probe: opt_common_subs off nd 72 -> 61; on nd 72; object 744/752. */


#pragma opt_common_subs reset








// b210 floor after an informed type attempt regressed and was reverted: all 22
// remaining words are cyclic saved-register coloring (ours s1/s0/s3/s2 versus
// retail s3/s2/s1/s0), including the dependent moves/sign extensions/branches.


/* W367 pragma probe: opt_common_subs off nd 977 -> 927; on nd 977; object 1564/1568. */


#pragma opt_common_subs reset






/* W367 pragma probe: opt_propagation off nd 1100 -> 1093; on nd 1100; object 1688/1696. */


#pragma opt_propagation reset

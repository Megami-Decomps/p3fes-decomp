#ifndef SCRTYPES_H
#define SCRTYPES_H

/* Stack tags. Slots 0..26 are ordinary; slot 27 (SCR_STACK_RET) holds the tagged command result. Tags 0/1
 * store integer/float values directly. Tags 2/3 index the global integer/float arrays in gScrMemory: pop
 * and parameter readers read through them, unary minus writes back. No producer of 2/3 found here. Tag 4
 * is the PC saved by CALL and consumed by END; 5 is a string pointer. */
typedef enum
{
    SCR_STACK_TYPE_INTEGER, // signed short or int
    SCR_STACK_TYPE_FLOAT,
    SCR_STACK_TYPE_INT_VAR = 2,   // index into gScrMemory->i
    SCR_STACK_TYPE_FLOAT_VAR = 3, // index into gScrMemory->f
    SCR_STACK_TYPE_ADDR = 4,
    SCR_STACK_TYPE_STRING
} ScrStackType;

typedef enum
{
    SCR_CONTENT_TYPE_PROCEDURE,
    SCR_CONTENT_TYPE_LABEL,
    SCR_CONTENT_TYPE_INSTR,
    SCR_CONTENT_TYPE_MSG,
    SCR_CONTENT_TYPE_STRINGS,
    SCR_CONTENT_TYPE_MAX
} ScrContentType;

typedef enum
{
    SCR_CODEFUNC_PUSHI,
    SCR_CODEFUNC_PUSHF,
    SCR_CODEFUNC_PUSHIX,
    SCR_CODEFUNC_PUSHIF,
    SCR_CODEFUNC_PUSHREG,
    SCR_CODEFUNC_POPIX,
    SCR_CODEFUNC_POPIF,
    SCR_CODEFUNC_PROC,
    SCR_CODEFUNC_COMM,
    SCR_CODEFUNC_END,
    SCR_CODEFUNC_JMP,
    SCR_CODEFUNC_CALL,
    SCR_CODEFUNC_RUN,
    SCR_CODEFUNC_GOTO,
    SCR_CODEFUNC_ADD,
    SCR_CODEFUNC_SUB,
    SCR_CODEFUNC_MUL,
    SCR_CODEFUNC_DIV,
    SCR_CODEFUNC_MINUS,
    SCR_CODEFUNC_NOT,
    SCR_CODEFUNC_OR,
    SCR_CODEFUNC_AND,
    SCR_CODEFUNC_EQ,
    SCR_CODEFUNC_NEQ,
    SCR_CODEFUNC_S,
    SCR_CODEFUNC_L,
    SCR_CODEFUNC_SE,
    SCR_CODEFUNC_LE,
    SCR_CODEFUNC_IF,
    SCR_CODEFUNC_PUSHS,
    SCR_CODEFUNC_PUSHLIX,
    SCR_CODEFUNC_PUSHLFX,
    SCR_CODEFUNC_POPLIX,
    SCR_CODEFUNC_POPLFX,
    SCR_CODEFUNC_PUSHSTR,

    SCR_CODEFUNC_MAX = 35
} ScrOpCode;

#endif
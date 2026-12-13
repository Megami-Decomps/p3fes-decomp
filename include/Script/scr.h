#ifndef SCR_H
#define SCR_H

#include "Utils.h"
#include "Script/scrTypes.h"

#define SCR_STACK_MAX 28
#define SCR_STACK_RET 27
#define SCR_STACK_USE 26

typedef struct KwlnTask KwlnTask;
typedef struct BmdHeader BmdHeader;

// 16 bytes
typedef struct
{
    u32 contentType;  // 0x00. See enum 'ScrContentType'
    u32 elementSize;  // 0x04. Bytes per element. In field BFs, MSG and strings have size 1; elementCount is the byte count.
    s32 elementCount; // 0x08
    u32 offset;       // 0x0c. To get the addr of the content: addr = header + header->entry[type].offset
} ScrContentEntry;

// 112 bytes. Use the container length (e.g. cdvd->fileSize) for the whole BF.
typedef struct ScrHeader
{
    s32 pad_0000;                                    // 0x00
    u32 preStringsSize;                                   // 0x04. Strings offset in the 122 distinct field BFs (length minus strings byte count); not read here.
    char magic[4];                                 // 0x08. "FLW0"
    u32 pad_000c;
    u32 totalEntries;                              // 0x10
    s16 localIntNum;                               // 0x14
    s16 localFloatNum;                             // 0x16
    s32 pad_0018;                                    // 0x18
    s32 pad_001c;                                    // 0x1c
    ScrContentEntry entries[SCR_CONTENT_TYPE_MAX]; // 0x20
} ScrHeader;

// 4 bytes
typedef union /* tagged: ScrData.stackTypes */
{
    s32 iVal;
    f32 fVal;
    char* strVal;
} ScrValues;

// 32 bytes. Label or procedure (this name is horrible)
typedef struct
{
    char name[24]; // 0x00
    u32 addr;      // 0x18. Instruction index, not a byte offset: fetch instrContent[pc]. File offset = instruction block start + 4 * addr.
    s32 pad_001c;    // 0x1c
} ScrLblPrcd;

/* PC counts 4-byte words from instruction data. PUSHS uses the signed halfword at +2; PUSHI and PUSHF also
 * consume the following word. PROC advances one word. */
typedef union
{
    struct
    {
        u16 opCode;
        s16 sOperand;
    } opOperand16;
    
    s32 iOperand;
    f32 fOperand;
} ScrInstruction;

// 252 bytes
typedef struct ScrData
{
    char scrName[24];                     // 0x00. Name of the ENTRY procedure the script process was started with (copied by scrScriptProcess, used to create tasks); JMP/CALL move pc without updating it, so it is not necessarily the current procedure and need not match a task
    s32 pc;                               // 0x18. Program counter
    s32 sp;                               // 0x1c. Stack pointer
    s8 stackTypes[SCR_STACK_MAX];         // 0x20. Stack tags; see ScrStackType.
    ScrValues stackValues[SCR_STACK_MAX]; // 0x3c. Values of each variables in the stack
    ScrHeader* scrHeader;                 // 0xac
    ScrContentEntry* entries;             // 0xb0
    ScrLblPrcd* proceduresContent;        // 0xb4
    ScrLblPrcd* labelsContent;            // 0xb8
    ScrInstruction* instrContent;         // 0xbc
    BmdHeader* msgContentHeader;          // 0xc0
    char* stringsContent;                 // 0xc4
    u32 prcdIdx;                          // 0xc8
    s32 mesHandleIdx;                     // 0xcc
    u32 timer;                            // 0xd0
    u32 cmdTimer;                         // 0xd4
    void* scriptMemory;                   // 0xd8
    s32* localInt;                        // 0xdc
    f32* localFloat;                      // 0xe0
    KwlnTask* task;                       // 0xe4
    struct ScrData* prev;                 // 0xe8
    struct ScrData* next;                 // 0xec
    void* userData;                       // 0xf0 owner object: scrSetUserData sets it, scrGetUserData returns it
    u8 unkData1[0x08];
} ScrData;

#endif
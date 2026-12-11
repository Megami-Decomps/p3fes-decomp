#ifndef MC_H
#define MC_H

#include "Kernel/Kwln/kwlnTask.h"

/* The rows of the memory card window's message table (gMcMenuRows, 29 rows at 0x006b3e00; w5rev-op re-read every text and kind from the executable):
 * the `messageId` argument of mcShowMessage. Each row carries its texts and a packed word: the low half is the McMessageKind, the high half the
 * default answer of a Yes / No row. Names are the retail English texts in short. Rows 22..27 are not blank (the proposal called them so): they hold Japanese notices of 3 to 5 lines (read from the retail table), and h_fileSetup.c's save task shows rows 22, 24, 26 and 27. */
typedef enum McMessageId
{
    MC_MSG_NO_CARD                = 0, /* row text 'No memory card (for PS2) inserted in MEMORY CARD slot 1.' (kind 1: Cross to close), read from the retail table at 0x006b3e00 */
    MC_MSG_FORMAT_PROMPT          = 1, /* 'The memory card ... is unformatted. Format?' (yes / no) */
    MC_MSG_FORMATTING             = 2, /* 'Formatting memory card ...' (no input) */
    MC_MSG_FORMAT_FAILED          = 3, /* 'Format failed.' */
    MC_MSG_OVERWRITE_PROMPT       = 4, /* 'Save file already exists. Previous data will be overwritten. Overwrite the file?' (yes / no) */
    MC_MSG_CREATE_FILE_PROMPT     = 5, /* 'Create a new file on memory card ... ?' (yes / no) */
    MC_MSG_NO_SPACE               = 6, /* 'Insufficient free space ... At least 78KB of free space is needed to save data.' */
    MC_MSG_SAVING                 = 7, /* 'Saving data on memory card ... Do not remove ...' (no input) */
    MC_MSG_SAVE_FAILED            = 8, /* 'Save failed.' */
    MC_MSG_SAVE_OK                = 9, /* 'Save successful.' */
    MC_MSG_EXIT_PROMPT            = 10, /* 'Exit?' (yes / no) */
    MC_MSG_LOAD_PROMPT            = 11, /* 'Load this file?' (kind 2): info 0x2, so the high half (the default choice) is 0 = Yes, unlike the rows with 0x10002 (Format?, Overwrite?, Create?, Exit?, Start anyway?, Return?), which default to No (w5rev-op read all 29 rows from the retail table) */
    MC_MSG_LOADING                = 12, /* 'Loading data...' */
    MC_MSG_LOAD_OK                = 13, /* 'Load successful.' */
    MC_MSG_LOAD_FAILED            = 14, /* 'Load failed.' */
    MC_MSG_CHECKING_CARD          = 15, /* 'Checking memory card (8MB)' */
    MC_MSG_NO_CARD_START_ANYWAY   = 16, /* 'No memory card ... Start the game anyway?' (yes / no) */
    MC_MSG_SAVE_NEW_CYCLE_PROMPT  = 17, /* 'Save new cycle data?' (datCalendar.c clndUpdateGameClearDrawTask shows 0x11) */
    MC_MSG_CYCLE_NOTICE           = 18, /* 'Some data from the previous cycle will be carried over to the new game ...' */
    MC_MSG_RETURN_TO_TITLE_PROMPT = 19, /* 'Return to the title screen without saving the new cycle data?' (datCalendar.c clndUpdateGameClearDrawTask shows 0x13) */
    MC_MSG_DATA_CORRUPT           = 20, /* 'Data is corrupt and cannot be loaded.' (the load CRC check error) */
    MC_MSG_NO_SPACE_START_ANYWAY  = 21, /* 'Insufficient free space ... Start the game anyway?' */
    MC_MSG_NOTICE_22              = 22, /* low: a row of Japanese notice text, kind 0 (no input), 5 lines, mentioning "PlayStation 2" (the retail table; the texts are in the game's own encoding and were not decoded); h_fileSetup.c's save task shows it with mcShowMessage. w6-sys proposes (low, not applied: its "blank text" reading is wrong, the retail row is not empty) MC_MSG_DISC_CHECK_START: the disc check shows it first, then polls the drive for the first disc's boot file (hmallocUpdateTstDvdChkDrawTask state 1): the start of the disc check */
    MC_MSG_NOTICE_23              = 23, /* low: a row of Japanese notice text, kind 0 (no input), 3 lines, mentioning "PlayStation 2" (the retail table; the texts are in the game's own encoding and were not decoded); no code of the tree shows it */
    MC_MSG_NOTICE_24              = 24, /* low: a row of Japanese notice text, kind 0 (no input), 5 lines, mentioning "PlayStation 2" (the retail table; the texts are in the game's own encoding and were not decoded); h_fileSetup.c's save task shows it with mcShowMessage. w6-sys proposes (low, not applied: its "blank text" reading is wrong, the retail row is not empty) MC_MSG_DISC_CHANGE_PROMPT: shown when the first disc's file was found and the task waits for the other disc (state 4 -> 5): a disc change prompt */
    MC_MSG_NOTICE_25              = 25, /* low: a row of Japanese notice text, kind 0 (no input), 4 lines, mentioning "PlayStation 2" (the retail table; the texts are in the game's own encoding and were not decoded); no code of the tree shows it */
    MC_MSG_NOTICE_26              = 26, /* low: a row of Japanese notice text, kind 0 (no input), 4 lines, mentioning "PlayStation 2" (the retail table; the texts are in the game's own encoding and were not decoded); h_fileSetup.c's save task shows it with mcShowMessage. w6-sys proposes (low, not applied: its "blank text" reading is wrong, the retail row is not empty) MC_MSG_DISC_CHECK_ERROR: shown when the drive status is an error code (5, 0x10-0x13, 0xfd-0xff) or the first disc's file is not found: a disc check error */
    MC_MSG_NOTICE_27              = 27, /* low: a row of Japanese notice text, kind 0 (no input), 5 lines, mentioning "PlayStation 2" (the retail table; the texts are in the game's own encoding and were not decoded); h_fileSetup.c's save task shows it with mcShowMessage. w6-sys proposes (low, not applied: its "blank text" reading is wrong, the retail row is not empty) MC_MSG_DISC_CHECK_ERROR_2: the same errors while waiting for the second disc's file: a second disc check error */
    MC_MSG_SAVE_VERIFY_FAILED     = 28 /* 'Data could not be saved correctly.' (shown by mcStepSaveOperation for status -7) */
} McMessageId;

/* The result of mcPollMessageAnswer(task): 0 while the open message is not answered yet, 1 when no message is open, otherwise the answered node's choice + 1 (mcStepMessageNode: Left sets choice 0,
 * Right choice 1, an OK message always 0). The callers read it after a Yes / No row (MC_MSG_FORMAT_PROMPT, MC_MSG_OVERWRITE_PROMPT, MC_MSG_LOAD_PROMPT, MC_MSG_SAVE_NEW_CYCLE_PROMPT, ..., all `(yes / no)` rows of the table). 0 stays a number. */
typedef enum McMessageAnswer
{
    MC_ANSWER_YES = 1, /* Left / the first label ('Yes'), or Cross on an OK message */
    MC_ANSWER_NO = 2   /* Right / the second label ('No') */
} McMessageAnswer;

/* The memory-card window tasks of mc.c that other units create and query. */
s32 mcIsSaveCompleted(KwlnTask* task);
KwlnTask* mcCreateWndProcTask(KwlnTask* parent, s32 mode);
void mcShowMessage(KwlnTask* task, s32 messageId);
void mcCloseMessage(KwlnTask* task);
s32 mcPollMessageAnswer(KwlnTask* task);

#endif

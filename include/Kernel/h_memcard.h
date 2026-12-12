#ifndef H_MEMCARD_H
#define H_MEMCARD_H

#include "Utils.h"

/* Set to 1 by the memory-card process (mcProc) once a save file it read passes its check and is applied; cleared before a new mcProc. */
extern u32 gMcSaveLoaded;                   // 007cdffc
/* While set, the memory-card paths name the other game's save folder (BASLUS-21569) and g_data_2 extracts through datApplySaveChunkToExternal. */
extern s32 gMcOtherGameSaveMode;            // 007ce00c

/* The slot scan has already run (h_memcard's scan sets it; op_root sets it after its save step) and is skipped afterwards. */
extern s32 gMcSlotScanDone;                 // 007ce018

/* Names and evidence: the w6-sys enum proposals and their review (docs/notes/recovery-inventory-64.md). Confidence is high unless a value says otherwise. */

/* The result of the memory-card step functions (H_Memcard_StepSave / StepLoad / StepSlotScan / StepBootAreaCheck / StepSlotAreaCheck / CheckCard): 0 while the
 * command is still running (the callers poll again next frame), positive values report progress or ask the player, negative values are errors, 100 is done.
 * The raw libmc2 result behind each error is H_MemcardIoResult. */
typedef enum H_MemcardResult
{
    H_MEMCARD_RESULT_ERROR_NEG9 = -9,  /* Neutral name, the proposed H_MEMCARD_RESULT_UNKNOWN_ERROR is low and not applied: it would be medium with a reader of the area-check default branch that shows what it stands for. the `default:` of the probe switch of the two area-check steps */
    H_MEMCARD_RESULT_FILE_NOT_FOUND = -8, /* Provisional name: returned only by StepLoad state 2 for raw result 2; one use. H_Memcard_StepLoad state 2 for the raw result 2 of the file search */
    H_MEMCARD_RESULT_ERROR_NEG7 = -7,     /* Neutral name, the proposed H_MEMCARD_RESULT_SAVE_ERROR (w6-sys: SAVE_VERIFY_FAILED, renamed by the review: no verification step exists) is low and not applied: it would be medium with the meaning of raw 0x9001 in state 1 and of the unexpected search result in state 2. StepSave for the raw result 0x9001 in state 1 and for an unexpected search result in state 2 (no verification step exists in StepSave: w6rev-sys renamed it from SAVE_VERIFY_FAILED); mc.c answers with the 'could not be saved correctly' message */
    H_MEMCARD_RESULT_NO_SPACE = -6,       /* the file command failed with the raw result 0x1c, or the area check found neither 78 KB free nor the slot file; mc.c shows 'At least 78KB of free space is needed' */
    H_MEMCARD_RESULT_CARD_ERROR = -5,     /* Provisional name: "card error" is a collective word for the probe-state results 0x6f / 0x13 / 0x16 / 0x9003. the raw results 0x6f / 0x13 / 0x16 / 0x9003 in the probe states; mc.c shows 'MEMCARD_ERROR %d' */
    H_MEMCARD_RESULT_ERROR_NEG4 = -4,   /* Neutral name, the proposed H_MEMCARD_RESULT_CARD_CHANGED is low and not applied: it would be medium with a second reader that tells -4 from -5, or the libmc2 meaning of raw 0x9001 (the only source). the raw result 0x9001 in the probe states; mc.c treats it with the other card errors */
    H_MEMCARD_RESULT_IO_ERROR = -3,       /* Provisional name: "IO error" is a collective word for five raw results (0x9003 / 0x6f / 0x13 / 0x9001 / 0x2f) seen while a file command ran. the raw results 0x9003 / 0x6f / 0x13 / 0x9001 / 0x2f seen while a file command ran */
    H_MEMCARD_RESULT_UNFORMATTED = -2,    /* Provisional name: info word 1 == 0 or raw result 0x2f is read as "unformatted"; mc.c treats it like an empty card. the info word 1 (the format flag) is 0 or the command result is 0x2f; mcStepCheckOperation logs 'MEMCARD_CHECK FORMAT' and treats it as an empty card */
    H_MEMCARD_RESULT_NOT_PS2_CARD = -1,   /* Provisional name: info word 0 != 2 is read as "not a PS2 card" (2 = SCE_MC2_TYPE_PS2 is inferred, no retail string). the info word 0 (`*sMemcardInfo`) is not 2 (SCE_MC2_TYPE_PS2) in every step function; mc.c shows 'No memory card (for PS2) inserted' */
    H_MEMCARD_RESULT_BUSY = 0,            /* every step function ends with `return 0` while its command is still running; the callers' switches have no case 0 */
    H_MEMCARD_RESULT_ASK_OVERWRITE = 1,   /* StepSave: the slot's file exists; mcStepSaveOperation logs 'MEMCARD_OVERWRITE' and shows the overwrite prompt */
    H_MEMCARD_RESULT_ASK_FORMAT = 2,      /* StepSave: an unformatted card; mcStepSaveOperation logs 'MEMCARD_FORMAT' and shows the format prompt */
    H_MEMCARD_RESULT_FORMAT_DONE = 4,     /* StepSave state 5 after the format; mc.c logs 'MEMCARD_CHECK FORMAT OK' */
    H_MEMCARD_RESULT_CREATING_FOLDER = 5, /* Provisional name: "creating folder" is read from state 6 (the mkdir); mc.c only shows the saving message for it. StepSave state 6 (mkdir of the slot folder); mc.c shows the saving message */
    H_MEMCARD_RESULT_DONE = 100           /* the operation finished: mcStepSaveOperation shows the save-OK message, mcStepCheckOperation logs 'MEMCARD_CHECK OK', bootupCheckMemcardUpdateTask closes its window */
} H_MemcardResult;

/* CheckCard only: raw probe result 0x9003. Not a general step result. */
#define H_MEMCARD_RESULT_PROBE_9003 3

/* The raw result of sceMc2CheckAsync (low 16 bits) that the step functions switch on. 0x6f is also tested next to the others and has no name. */
typedef enum H_MemcardIoResult
{
    H_MEMCARD_IO_NOT_FOUND = 0x02,      /* a failed file search for a slot that has no file: StepSlotScan marks the slot invalid, the area checks treat it as empty, StepLoad returns FILE_NOT_FOUND; POSIX ENOENT */
    H_MEMCARD_IO_ACCESS_DENIED = 13, /* Low word on a failed permission or hidden-file check. */
    H_MEMCARD_IO_UNK_13 = 0x13,      /* Neutral name, the proposed H_MEMCARD_IO_NO_DEVICE is low and not applied: it would be medium with the libmc2 documentation or a second use of raw 0x13 (only the POSIX ENODEV value match). grouped with 0x6f / 0x16 / 0x9003 as card errors in every probe state; POSIX ENODEV */
    H_MEMCARD_IO_UNK_16 = 0x16,        /* Neutral name, the proposed H_MEMCARD_IO_INVALID is low and not applied: it would be medium with the libmc2 meaning of raw 0x16 (only the POSIX EINVAL value match). the same group as 0x13; POSIX EINVAL */
    H_MEMCARD_IO_ALREADY_EXISTS = 0x11, /* mkdir / create when the folder or file exists: StepSave states 7 and 11 carry on (`case 17`); POSIX EEXIST */
    H_MEMCARD_IO_NO_SPACE = 0x1c,       /* StepSave states 7, 11 and 13 return H_MEMCARD_RESULT_NO_SPACE for it; POSIX ENOSPC */
    H_MEMCARD_IO_NOT_FORMATTED = 0x2f,  /* Provisional name: raw 0x2f answers "format?" in StepSave and "unformatted" in StepLoad: the code's libmc2 meaning is inferred. StepSave state 1 answers 'format?' and StepLoad 'unformatted' for it */
    H_MEMCARD_IO_UNK_9001 = 0x9001, /* Neutral name, the proposed H_MEMCARD_IO_CARD_CHANGED is low and not applied: it would be medium with the libmc2 meaning of raw 0x9001 (the code only shows it is its own class). its own class apart from the other card errors in the probe states */
    H_MEMCARD_IO_UNK_9003 = 0x9003     /* Neutral name, the proposed H_MEMCARD_IO_NOT_READY is low and not applied: it would be medium with the libmc2 meaning of raw 0x9003 (the code only shows a transient re-issue of the info command). the probe states of the check steps re-issue the info command instead of failing: a transient state */
} H_MemcardIoResult;

/* H_Memcard_StepSave's state machine (sMemcardSeqMode). The names are read from the code of each state (no retail string names them except the mkdir print): the ones the code shows directly are HIGH, the rest carry a
 * `Provisional name` tag with the doubtful word. */
typedef enum HMemcardSaveStep
{
    H_MEMCARD_SAVE_PROBE = 0,                 /* Provisional name: "probe" assumes FUN_005136f8 (called after the idle poll) is the card info command. waits for the idle poll, then issues the card info command and goes to 1 */
    H_MEMCARD_SAVE_CHECK_CARD = 1,            /* Provisional name: "check card" is the body's summary (type and format flag, then the folder search). evaluates the info (type, formatted flag) and starts the folder search */
    H_MEMCARD_SAVE_AWAIT_SEARCH = 2,          /* Provisional name: "search" assumes FUN_005137b8 is a folder / file search. polls the search: found -> 8 and returns ASK_OVERWRITE, not found (raw 2) -> 6 */
    H_MEMCARD_SAVE_AWAIT_FORMAT_ANSWER = 3,   /* returns ASK_FORMAT every call until H_Memcard_SetSeqMode4 (the format answer) moves it to 4 */
    H_MEMCARD_SAVE_FORMAT = 4,                /* Provisional name: "format" assumes FUN_00513598 is the format command (callee unnamed). issues the format command and goes to 5 */
    H_MEMCARD_SAVE_AWAIT_FORMAT = 5,          /* Provisional name: waits for the command of state 4; same callee assumption as FORMAT. waits for the format: success returns FORMAT_DONE */
    H_MEMCARD_SAVE_MAKE_FOLDER = 6,           /* formats the folder path and issues the mkdir ('### MKDIR = %d ###'), returns CREATING_FOLDER */
    H_MEMCARD_SAVE_AWAIT_MAKE_FOLDER = 7,     /* Provisional name: "await" is read from the poll; raw 0x11 / success -> 10 and 0x1c -> NO_SPACE are the only branches. raw 0x11 (exists) or success -> 10; raw 0x1c -> NO_SPACE */
    H_MEMCARD_SAVE_AWAIT_OVERWRITE_ANSWER = 8, /* returns ASK_OVERWRITE every call until H_Memcard_SetSeqMode9 (the overwrite answer) moves it to 9 */
    H_MEMCARD_SAVE_AFTER_OVERWRITE_ANSWER = 9, /* Provisional name: waits for the card to go idle and continues at 6: the state's purpose beyond "continue" is not shown. waits for the card to go idle and continues at 6 */
    H_MEMCARD_SAVE_CREATE_FILE = 10,          /* Provisional name: "create" assumes FUN_00513de8 is the create command (callee unnamed). builds the path of the current file kind and issues the create */
    H_MEMCARD_SAVE_AWAIT_CREATE = 11,         /* Provisional name: same as AWAIT_MAKE_FOLDER for the create. as 7 for the create */
    H_MEMCARD_SAVE_WRITE_FILE = 12,           /* Provisional name: writes the save data, icon.ico or icon.sys by file kind; the write callee is unnamed. writes the save data, the icon.ico cache entry or the built icon.sys by file kind and goes to 13 */
    H_MEMCARD_SAVE_AWAIT_WRITE = 13           /* Provisional name: wait and "next file or done" are combined in one state. after each file moves to the next kind at state 10; after the last kind returns DONE */
} HMemcardSaveStep;

/* The file H_Memcard_StepSave is writing (sMemcardFileKind): the three files of a save folder. */
typedef enum HMemcardFileKind
{
    H_MEMCARD_FILE_SAVE_DATA = 0, /* path '/BASLUS-21621Save%d/BASLUS-21621Save%d': the save data itself, written from sMemcardBuffer */
    H_MEMCARD_FILE_ICON = 1,      /* '.../icon.ico', written from the 'camp/icon.ico' cache entry */
    H_MEMCARD_FILE_ICON_SYS = 2   /* '.../icon.sys', the icon.sys record gMemcardIconSys built in the state (head 'PS2D') */
} HMemcardFileKind;

/* The boot and slot area checks (H_Memcard_StepBootAreaCheck / StepSlotAreaCheck) need `sMemcardInfo[2] >= 78` free KB on the card (the retail text of the
 * 'insufficient free space' message reads 'At least 78KB of free space is needed'). */
#define H_MEMCARD_REQUIRED_FREE_KB 78

void H_Memcard_Init();
/* The save/load transaction calls the memory-card window drives (h_memcard.c). */
void H_Memcard_BeginSave(s32 slot, void* image, s32 size);
void H_Memcard_BeginSlotScan(u32* slotTable);
s32 H_Memcard_StepSlotScan(void);
void H_Memcard_SetAbort(void);
s32 H_Memcard_CheckCard(void);
void H_Memcard_SetSlot(s32 slot);
void H_Memcard_BeginLoad(s32 slot, void* image, s32* sizeOut);
s32 H_Memcard_StepLoad(void);
s32 H_Memcard_StepSlotAreaCheck(void);
void H_Memcard_SetSeqMode9(void);
void H_Memcard_SetSeqMode4(void);
s32 H_Memcard_StepSave(void);

/* Load and slot/area checks only. StepSave interprets the same variable differently. */
typedef enum HMemcardSlotStep
{
    H_MEMCARD_SLOT_SUBMIT_FILE_COMMAND = 2,
    H_MEMCARD_SLOT_POLL_FILE_COMMAND = 3
} HMemcardSlotStep;

#endif
#include "include_asm.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "nmSequence.h"
#include "nmList.h"
#include "nmCmdList.h"
#include "Event/Fcl/fclCombineTypes.h"
#include "Event/Fcl/fclCombineList.h"
#include "Event/Fcl/fclShopPacks.h"
#include "h_cdvd.h"
#include "mc.h"
#include "datCalendar.h"
#include "h_dbprt.h"
#include "Kernel/h_memcard.h"
#include "libm.h"
#include "fr_font_internal.h"
#include "h_pad.h"
#include "h_snd.h"
#include "temporary.h"
#include "Kosaka/k_assert.h"
#include "uttmx.h"
#include "Event/Fcl/fclShopDraw.h"
#include "Main/g_data.h"
#include "frFontIds.h"
#include "Event/Fcl/fclRound2Ids.h"

/* The memory-card window ("mcWNDProc" / "mcWNDProcDraw" tasks, "facility/mc.pak", the "MEMCARD_*" log lines): first-party code
 * of the module whose __FILE__ literal is "mc.c" (0x7cdaf0). It was filed as src/sce/mc.c, a vendor path, until its
 * Yajima lmap tail (0x421760..) moved to Yajima/y_lmap.c. */

/* Work of one node of the window's list (nmListAppendNewNode with a work size of 0x1c). */
typedef struct McNodeWork
{
    s32 messageId;                       /* 0x00 the mcShowMessage argument: the message id (index into the 29 row table of McMenuRow), used for the text and the default choice; not a save slot and not the list node id */
    u32 flags;                      /* 0x04 bit 0 drawn, bit 1 reserved, bit 2 finishing (MC_NODE_FINISHING) */
    s32 phase;                      /* 0x08 state of the node's own machine (mcStepMessageNode) */
    s32 frame;                      /* 0x0c frame counter of the fade phases */
    s32 choice;                     /* 0x10 */
    NmNode* node;                   /* 0x14 the node that carries this work */
    FclPanelStream* stream;        /* 0x18 the node's own result stream */
} McNodeWork;
#define MC_NODE_FINISHING 0x4  /* McNodeWork.flags bit 2: the node is finishing (mcFindOpenNode skips it) */

/* The window's log line: "[file:line]" and then the message, to the console and to the debug log; retail's lines are the constants named here. */
#define MC_LOG(line, msg)     do     {         printf("[%s:%d]", __FILE__, (line));         printf(msg);         H_Dbprt_FmtLog(msg);     } while (0)

#define MC_LOG_VALUE(line, msg, value)     do     {         printf("[%s:%d]", __FILE__, (line));         printf(msg, (value));         H_Dbprt_FmtLog(msg, (value));     } while (0)

static const char* sMcLabelYes = "Yes";
static const char* sMcLabelNo = "No";

/* One row of the table of field locations the save slots name (19 rows at gMcLocationRows). */
typedef struct McLocationRow
{
    u32 major;                      /* 0x00 */
    u32 minor;                      /* 0x04 */
    const char* name;               /* 0x08 */
} McLocationRow;

extern McLocationRow* gMcLocationRows;  /* 007cda78 */
extern s32 gMcLocationRowCount;         /* 007cda7c */

/* One row of the window's message tables (29 rows at gMcMenuRows): the consecutive centered text lines of the message and their count (the Yes / No
 * choices are drawn separately), and a packed word (low half the kind of the message, high half a mode flag). */
typedef struct McMenuRow
{
    const char** lines;            /* 0x00. The message text lines, drawn one below the other */
    s32 lineCount;                      /* 0x04. Number of text lines, not the number of choices */
    s32 info;                       /* 0x08 */
} McMenuRow;

extern McMenuRow* gMcMenuRows;      /* 007cdac8 */
extern u32 gMcMenuRowCount;         /* 007cdacc */

/* Checked accessors of the table (retail's asserts name the lines 0x131, 0x136, 0x13b and 0x140 of mc.c, one per accessor, and each use is expanded inline). */
static inline const char** mcMenuRowLabels(u32 index)
{
    McMenuRow* rows = gMcMenuRows;
    u32 count = gMcMenuRowCount;

    K_ASSERT(index < count, 0x131);
    return rows[index].lines;
}

static inline s32 mcMenuRowCount(u32 index)
{
    McMenuRow* rows = gMcMenuRows;
    u32 count = gMcMenuRowCount;

    K_ASSERT(index < count, 0x136);
    return rows[index].lineCount;
}

static inline u16 mcMenuRowKind(u32 index)
{
    McMenuRow* rows = gMcMenuRows;
    u32 count = gMcMenuRowCount;

    K_ASSERT(index < count, 0x13b);
    return rows[index].info;
}

static inline s32 mcMenuRowFlag(u32 index)
{
    McMenuRow* rows = gMcMenuRows;
    u32 count = gMcMenuRowCount;

    K_ASSERT(index < count, 0x140);
    return rows[index].info >> 16;
}

/* Payload of the pose nodes of kinds 3 to 5 (FclPanelNode.value_storage): three halfword counters, the first stepped by mcDrawListEdgeIndicators and
 * mcDrawAnimatedRotatedSpritePair, the second by mcDrawPanelNode's kind 4, and the pair of selection pulses. */
typedef struct McPosePayload
{
    s16 frame;                      /* 0x00 */
    s16 headFadeFrames;                     /* 0x02 */ // Provisional name: only the arrow view is a head fade; the label uses a cycling phase
    s16 tailFadeFrames;                     /* 0x04 */
} McPosePayload;

/* Work object of the window's list context, created by nmListAllocContext with a work size of 0x28. */
typedef struct McListWork
{
    NmContext* context;             /* 0x00 the context that owns this work */
    u8 pad_0004[8];               /* 0x04 */
    s32 mode;                       /* 0x0c argument of the creator */
    KwlnTask* drawTask;             /* 0x10 the "mcWNDProcDraw" task */
    FclPanelStream* resultStream;  /* 0x14 */
    McNodeWork* current;            /* 0x18 the node being shown, NULL for none */
    u8 pad_001c[0xc];             /* 0x1c */
} McListWork;

/* The save image the window stages for a save or a load: its size, a pointer to the bytes and the bytes (0x20008 bytes with the header). */
typedef struct McSaveBuffer
{
    s32 size;                       /* 0x00 */
    u8* data;                       /* 0x04 */
    u8 storage[0x20000];            /* 0x08 */
} McSaveBuffer;

/* One save slot of the file list (0x34 bytes), as the two slot draws read it: the same record as DatSaveHeader (g_data_2.c), same field names. */
typedef struct McSaveSlot
{
    s16 days;                       /* 0x00 days since April 5 (the calendar helpers' argument) */
    s16 time;                       /* 0x02 time of day; 0 on the first save of a new cycle (the compact row's test) */
    u32 playFrames;                 /* 0x04 play time in frames, 30 to the second */
    u8 level;                       /* 0x08 */
    u8 difficulty;                  /* 0x09 0 normal, 1 easy, 2 hard (the mark sprite 0x2f / 0x30 / 0x3b) */
    u8 cycleCount;                  /* 0x0a New Game+ cycle count; the mark sprite 0x32 when non-zero */
    u8 unused000b;                  /* 0x0b: the DatSaveHeader byte nothing writes (non-zero in 1 of 24 retail saves) */
    u8 firstName[0x12];             /* 0x0c: DatSaveHeader.firstName, the first half of the hero's name (no slot draw reads it) */
    u8 secondName[0x12];                  /* 0x1e */
    u8 fldMajor;                    /* 0x30 field major id of the saved place (McLocationRow.major) */
    u8 fldMinor;                    /* 0x31 field minor id (McLocationRow.minor) */
    s16 checksum;                   /* 0x32 byte sum of the first 0x32 bytes of the record (DatSaveHeader.checksum) */
} McSaveSlot;

/* The sixteen slots of the list and the flag of each that holds a save: one block, cleared whole. */
typedef struct McWindowEntries
{
    u32 used[16];                   /* 0x00 */
    McSaveSlot slot[16];            /* 0x40 */
} McWindowEntries;

/* McWindowWork::operation: the memory card operation mcStartOperation started (and mcUpdateWindowSequence steps). */
typedef enum McOperation
{
    MC_OP_CHECK_CARD   = 0, /* mcStartOperation case 0: 'MEMCARD_CHECK' and the check step machine */
    MC_OP_PREPARE_SLOT = 1, /* case 1: H_Memcard_SetSlot + the free-area check ('MEMCARD AREA OK' / 'CAPACITY_SHORTAGE') */
    MC_OP_SAVE         = 2, /* case 2: 'MEMCARD_SAVE START' */
    MC_OP_LOAD         = 3 /* case 3: 'MEMCARD_LOAD START' */
} McOperation;

/* The low half of McMenuRow::info: how a message is answered (mcStepMessageNode, mcStartMessagePanels). The high half of a YES_NO row is the default answer (1 = No). */
typedef enum McMessageKind
{
    MC_MSGKIND_AUTO   = 0, /* mcStepMessageNode phase 6 case 0: no input (the message closes under the owner's control: formatting, saving, loading, checking) */
    MC_MSGKIND_OK     = 1, /* case 1: Cross answers (and mcStartMessagePanels adds the confirm triangle panel) */
    MC_MSGKIND_YES_NO = 2 /* case 2: Left / Right pick Yes / No, Cross answers; the high half of info = the default (1: No) */
} McMessageKind;

/* McWindowWork::flags (bit 0x4 is also set while the first panel-stream pass draws). */
#define MC_WIN_SHOWN     0x1      /* set by mcUpdateProcTask state 4 once the pack is ready; mcUpdateProcDrawTask draws only then */
#define MC_WIN_SAVE_MODE 0x2      /* mcCreateProcTask: mode == 1 */
#define MC_WIN_BACK_PASS 0x4      /* medium: set while the first panel-stream pass runs in mcUpdateProcDrawTask; mcDrawPanelNode panel 0 draws its frame only in that pass */
#define MC_WIN_SAVED     0x8      /* phase 11 on a finished save; read by mcIsSaveCompleted */
#define MC_WIN_REVEALING 0x400    /* fadeAlpha 255 -> 0 over 5 frames (the cover goes away) */
#define MC_WIN_COVERING  0x800    /* fadeAlpha 0 -> 255 over 5 frames (phase 1: the window leaves) */

/* Work object of the window's own state: the slots, the list context, two result streams and the resources (0x3bc bytes). */
typedef struct McWindowWork
{
    s16 state;                      /* 0x000 */
    s16 phase;                      /* 0x002 step of the window's own machine (mcUpdateWindowSequence) */
    u32 flags;                      /* 0x004 bit 0 shown, bit 1 set by mode 1 of the creator, 0x400 fading out, 0x800 fading in */
    s32 operation;                  /* 0x008 the memory-card operation mcStartOperation started */
    s32 step;                       /* 0x00c step of that operation's machine */
    u32 saveFlags;                  /* 0x010 bit 0 is set when the save prompt is shown (and stays set if the prompt is declined) and cleared after the format / save result: it selects the failure message, format versus save failure; not necessarily active formatting */
    McWindowEntries entries;        /* 0x014 indexed by the id of the list's current node, minus one */
    KwlnTask* drawTask;             /* 0x394 the "mcProcDraw" task */
    KwlnTask* messageDrawTask;             /* 0x398 the "mcWNDProcDraw" child of mcCreateWndProcTask (shares work with mcWNDProc): the handle used to show, close and poll the message; distinct from mcProcDraw (drawTask) */
    NmContext* list;                /* 0x39c */
    McSaveBuffer* saveBuffer;       /* 0x3a0 the save image: staged by the save begin and by the load begin alike (the data type, not the direction); a load verifies it, applies it and frees it */
    FclPanelStream* streamA;       /* 0x3a4 */
    s16 fadeFrame;                  /* 0x3a8 */
    s16 fadeAlpha;                  /* 0x3aa */
    FclPanelStream* streamB;       /* 0x3ac */
    HCdvd* archive;                 /* 0x3b0 */
    HCdvd* cdvd;                    /* 0x3b4 */
    s32 frame;                      /* 0x3b8 */
} McWindowWork;

/* The first node of the list whose work is not finishing (flags bit 2 clear), NULL when every node is. */
static inline McNodeWork* mcFindOpenNode(NmContext* context)
{
    NmNode* node;
    McNodeWork* entry;

    node = context->list.head;
    while (node != NULL)
    {
        entry = node->obj;
        if ((entry->flags & MC_NODE_FINISHING) == 0)
        {
            return entry;
        }
        node = node->next;
    }
    return NULL;
}

void mcDestroyWindowResources(McWindowWork* work);
s32 mcStepLoadOperation(McWindowWork* work);
s32 mcStepSaveOperation(McWindowWork* work);
void mcPlayWindowPanelMotion(McWindowWork* work, s32 kind, s32 side);
void mcStartOperation(McWindowWork* work, s32 operation);
s32 mcStepPrepareSlotOperation(McWindowWork* work);
s32 mcStepCheckOperation(McWindowWork* work);
void mcDrawPanelNode(FclPanelStream* stream, void* payload, void* context);
void mcDrawListEdgeIndicators(s32 x, s32 y, s32 alpha, McWindowWork* work, FclPanelNode* node);
void mcDrawSlotNumberGlyph(u32 x, u32 y, u8 alpha, s32 index);
void mcDrawSaveSlotRowCompact(s32 x, s32 y, s32 alpha, NmContext* context, NmNode* node, s32 selected);
void mcDrawSaveSlotRow(s32 x, s32 y, s32 alpha, NmContext* context, NmNode* node, s32 selected);
void mcDrawAnimatedRotatedSpritePair(s32 x, s32 y, s32 alpha, McWindowWork* work, FclPanelNode* node);
s32 mcUpdateWindowSequence(McWindowWork* work);
u32 mcIsCurrentSlotUsed(McWindowWork* work);
void mcListUpdateCallback(void* contextArg);
void mcListDrawNoop(s32 drawX, s32 drawY, u32 alpha, void* context);
void mcDrawListItem(s32 x, s32 y, u32 alpha, void* contextArg, void* nodeArg);
void* mcUpdateProcTask(KwlnTask* task);
void* mcUpdateProcDrawTask(KwlnTask* task);
void mcDestroyProcTask(KwlnTask* task);
void mcStartMessagePanels(McNodeWork* node, s32 panelKind, s32 leaving);
void mcDrawMessagePanel(FclPanelStream* stream, void* payload, void* context);
void mcDrawMessageText(s32 x, s32 y, s32 alpha, McNodeWork* node);
s32 mcStepMessageNode(McListWork* work, McNodeWork* node);
u32 mcOnDestroyMessageNode(void* contextArg, void* nodeArg);
void mcDestroyWndProcTask(KwlnTask* task);
void* mcUpdateWndProcTask(KwlnTask* task);
void* mcUpdateWndProcDrawTask(KwlnTask* task);

/* Starts one memory card operation (0 check the card, 1 prepare the slot, 2 save, 3 load): resets the step and
 * starts the matching card call and message. */
// FUN_0041CC70
void mcStartOperation(McWindowWork* work, s32 operation)
{
    McSaveBuffer* buffer;
    s32 slot;
    s32 size;
    void* image;
    s32 imageSize;

    work->operation = operation;
    work->step = 0;
    switch (work->operation)
    {
        case MC_OP_CHECK_CARD:
            H_Memcard_BeginSlotScan(work->entries.used);
            mcShowMessage(work->messageDrawTask, MC_MSG_CHECKING_CARD);
            MC_LOG(0x29e, "MEMCARD_CHECK\n");
            break;
        case MC_OP_PREPARE_SLOT:
            H_Memcard_SetSlot(work->list->list.cursor->id - 1);
            work->step = 0;
            break;
        case MC_OP_SAVE:
            slot = work->list->list.cursor->id - 1;
            image = datBuildSaveImage(3, &size);
            imageSize = size;
            buffer = RwCalloc(1, sizeof(McSaveBuffer), rwMEMHINTDUR_GLOBAL);
            buffer->data = buffer->storage;
            if (image != NULL && imageSize != 0)
            {
                memcpy(buffer->data, image, imageSize);
                buffer->size = imageSize;
            }
            RwFree(image);
            H_Memcard_BeginSave(slot, buffer->data, buffer->size);
            work->saveBuffer = buffer;
            mcShowMessage(work->messageDrawTask, MC_MSG_CHECKING_CARD);
            MC_LOG(0x2a9, "MEMCARD_SAVE START\n");
            work->step = 0;
            break;
        case MC_OP_LOAD:
            MC_LOG(0x2ae, "MEMCARD_LOAD START\n");
            work->step = 14;
            break;
    }
}


/* Steps the memory card check: polls the slot scan, handles an unformatted card and the error cases with their
 * messages; returns 1 when usable, 3 / 4 to re-check / give up. */
// FUN_0041CEA0
s32 mcStepCheckOperation(McWindowWork* work)
{
    s32 result;
    s32 done;

    done = 0;
    switch (work->step)
    {
        case 0:
            switch (result = H_Memcard_StepSlotScan())
            {
                case H_MEMCARD_RESULT_DONE:
                    mcCloseMessage(work->messageDrawTask);
                    MC_LOG(0x2c8, "MEMCARD_CHECK OK\n");
                    return 1;
                case H_MEMCARD_RESULT_UNFORMATTED:
                    work->step = 1;
                    MC_LOG(0x2ce, "MEMCARD_CHECK FORMAT\n");
                    memset(&work->entries, 0, sizeof(work->entries));
                    break;
                case H_MEMCARD_RESULT_NOT_PS2_CARD:
                case H_MEMCARD_RESULT_IO_ERROR:
                case H_MEMCARD_RESULT_ERROR_NEG4:
                case H_MEMCARD_RESULT_CARD_INFO_OR_LOOKUP_ERROR:
                    mcShowMessage(work->messageDrawTask, MC_MSG_NO_CARD);
                    MC_LOG_VALUE(0x2d9, "MEMCARD_ERROR %d\n", result);
                    work->step = 10;
                    break;
            }
            break;
        case MC_STEP_BEGIN_ERROR_WAIT:
            work->step = 11;
            H_Memcard_SetAbort();
        case MC_STEP_WAIT_ERROR:
            if (mcPollMessageAnswer(work->messageDrawTask) != 0)
            {
                done = 1;
            }
            result = H_Memcard_CheckCard();
            switch (result)
            {
                case H_MEMCARD_RESULT_UNFORMATTED:
                case 3:
                    return 3;
            }
            if (done != 0)
            {
                return 4;
            }
            break;
        case 1:
            work->step = 2;
            work->frame = 0;
        case MC_STEP_CHECK_WAIT_CLOSE:
            work->frame = work->frame + 1;
            if (work->frame >= 15)
            {
                mcCloseMessage(work->messageDrawTask);
                return 1;
            }
            break;
    }
    return 0;
}

/* Steps the free-area check for the chosen slot: ok -> 1, capacity shortage and card errors show their message
 * first. */
// FUN_0041D120
s32 mcStepPrepareSlotOperation(McWindowWork* work)
{
    s32 result;

    switch (work->step)
    {
        case 0:
            result = H_Memcard_StepSlotAreaCheck();
            switch (result)
            {
                case H_MEMCARD_RESULT_DONE:
                    MC_LOG(0x30a, "MEMCARD AREA OK\n");
                    return 1;
                case H_MEMCARD_RESULT_NO_SPACE:
                    mcShowMessage(work->messageDrawTask, MC_MSG_NO_SPACE);
                    MC_LOG(0x30f, "MEMCARD CAPACITY_SHORTAGE\n");
                    work->step = 10;
                    break;
                case H_MEMCARD_RESULT_NOT_PS2_CARD:
                case H_MEMCARD_RESULT_ERROR_NEG4:
                case H_MEMCARD_RESULT_CARD_INFO_OR_LOOKUP_ERROR:
                case H_MEMCARD_RESULT_ERROR_NEG9:
                    mcShowMessage(work->messageDrawTask, MC_MSG_NO_CARD);
                    MC_LOG_VALUE(0x318, "MEMCARD_ERROR %d\n", 0);
                    work->step = 10;
                    break;
            }
            break;
        case MC_STEP_BEGIN_ERROR_WAIT:
            work->step = 11;
        case MC_STEP_WAIT_ERROR:
            if (mcPollMessageAnswer(work->messageDrawTask) != 0)
            {
                work->step = 12;
            }
            break;
        case MC_STEP_SHOW_FAILURE:
            work->step = 13;
            mcShowMessage(work->messageDrawTask, MC_MSG_SAVE_FAILED);
        case MC_STEP_WAIT_FAILURE:
            if (mcPollMessageAnswer(work->messageDrawTask) != 0)
            {
                return 4;
            }
            break;
    }
    return 0;
}

/* Steps the memory card save: polls the write, asks before overwriting an existing file, offers to format an
 * unformatted card, shows the result messages; returns 1 saved, 2 declined, 4 abandoned. */
// FUN_0041D330
s32 mcStepSaveOperation(McWindowWork* work)
{
    s32 status;
    s32 error;
    McSaveBuffer* buffer;

    switch (work->step)
    {
        case 0:
            buffer = work->saveBuffer;
            switch (status = H_Memcard_StepSave())
            {
                case H_MEMCARD_RESULT_DONE:
                    RwFree(buffer);
                    break;
                case H_MEMCARD_RESULT_ASK_OVERWRITE:
                    MC_LOG(0x274, "MEMCARD_OVERWRITE\n");
                    status = H_MEMCARD_RESULT_ASK_OVERWRITE;
                    break;
                case H_MEMCARD_RESULT_ASK_FORMAT:
                    MC_LOG(0x279, "MEMCARD_FORMAT\n");
                    status = H_MEMCARD_RESULT_ASK_FORMAT;
                    break;
                case H_MEMCARD_RESULT_NOT_PS2_CARD:
                case H_MEMCARD_RESULT_IO_ERROR:
                case H_MEMCARD_RESULT_ERROR_NEG4:
                case H_MEMCARD_RESULT_CARD_INFO_OR_LOOKUP_ERROR:
                case H_MEMCARD_RESULT_NO_SPACE:
                case H_MEMCARD_RESULT_ERROR_NEG7:
                    break;
            }
            switch (status)
            {
                case H_MEMCARD_RESULT_DONE:
                    mcShowMessage(work->messageDrawTask, MC_MSG_SAVE_OK);
                    MC_LOG(0x33e, "MEMCARD_SAVE OK\n");
                    work->step = 9;
                    break;
                case H_MEMCARD_RESULT_ASK_OVERWRITE:
                    work->step = 3;
                    break;
                case H_MEMCARD_RESULT_ASK_FORMAT:
                    MC_LOG(0x345, "MEMCARD_CHECK FORMAT\n");
                    work->step = 5;
                    break;
                case H_MEMCARD_RESULT_FORMAT_DONE:
                    MC_LOG(0x349, "MEMCARD_CHECK FORMAT OK\n");
                    work->saveFlags &= ~1;
                    mcShowMessage(work->messageDrawTask, MC_MSG_SAVING);
                    break;
                case H_MEMCARD_RESULT_CREATING_FOLDER:
                    mcShowMessage(work->messageDrawTask, MC_MSG_SAVING);
                    break;
                case H_MEMCARD_RESULT_CARD_INFO_OR_LOOKUP_ERROR:
                    MC_LOG_VALUE(0x353, "MEMCARD_ERROR %d\n", status);
                    mcShowMessage(work->messageDrawTask, MC_MSG_NO_CARD);
                    work->step = 10;
                    break;
                case H_MEMCARD_RESULT_IO_ERROR:
                    MC_LOG_VALUE(0x358, "MEMCARD_ERROR %d\n", status);
                    mcShowMessage(work->messageDrawTask, MC_MSG_NO_CARD);
                    work->step = 10;
                    break;
                case H_MEMCARD_RESULT_NO_SPACE:
                    MC_LOG_VALUE(0x35d, "MEMCARD_ERROR %d\n", status);
                    mcShowMessage(work->messageDrawTask, MC_MSG_NO_SPACE);
                    work->step = 10;
                    break;
                case H_MEMCARD_RESULT_ERROR_NEG7:
                    MC_LOG_VALUE(0x362, "MEMCARD_ERROR %d\n", status);
                    mcShowMessage(work->messageDrawTask, MC_MSG_SAVE_VERIFY_FAILED);
                    work->step = 10;
                    break;
                case H_MEMCARD_RESULT_BUSY:
                    break;
            }
            break;
        case MC_STEP_SHOW_OVERWRITE:
            work->step = 4;
            mcShowMessage(work->messageDrawTask, MC_MSG_OVERWRITE_PROMPT);
            H_Memcard_SetAbort();
        case MC_STEP_WAIT_OVERWRITE:
            switch (mcPollMessageAnswer(work->messageDrawTask))
            {
                case MC_ANSWER_YES:
                    work->step = 0;
                    mcShowMessage(work->messageDrawTask, MC_MSG_SAVING);
                    H_Memcard_SetSeqMode9();
                    break;
                case MC_ANSWER_NO:
                    RwFree(work->saveBuffer);
                    return 2;
            }
            switch (error = H_Memcard_CheckCard())
            {
                case H_MEMCARD_RESULT_CARD_INFO_OR_LOOKUP_ERROR:
                case 3:
                    MC_LOG_VALUE(0x380, "MEMCARD_ERROR %d\n", error);
                    mcShowMessage(work->messageDrawTask, MC_MSG_NO_CARD);
                    work->step = 10;
                    break;
            }
            break;
        case MC_STEP_SHOW_FORMAT:
            work->step = 6;
            work->saveFlags |= 1;
            mcShowMessage(work->messageDrawTask, MC_MSG_FORMAT_PROMPT);
            H_Memcard_SetAbort();
        case MC_STEP_WAIT_FORMAT:
            switch (mcPollMessageAnswer(work->messageDrawTask))
            {
                case MC_ANSWER_YES:
                    work->step = 0;
                    mcShowMessage(work->messageDrawTask, MC_MSG_FORMATTING);
                    H_Memcard_SetSeqMode4();
                    break;
                case MC_ANSWER_NO:
                    return 2;
            }
            switch (error = H_Memcard_CheckCard())
            {
                case H_MEMCARD_RESULT_CARD_INFO_OR_LOOKUP_ERROR:
                case 3:
                    MC_LOG_VALUE(0x39b, "MEMCARD_ERROR %d\n", error);
                    mcShowMessage(work->messageDrawTask, MC_MSG_NO_CARD);
                    work->step = 10;
                    break;
            }
            break;
        case MC_STEP_WAIT_SAVE_OK:
            if (mcPollMessageAnswer(work->messageDrawTask) != 0)
            {
                return 1;
            }
            break;
        case MC_STEP_BEGIN_ERROR_WAIT:
            work->step = 11;
            H_Memcard_SetAbort();
        case MC_STEP_WAIT_ERROR:
            if (mcPollMessageAnswer(work->messageDrawTask) != 0)
            {
                work->step = 12;
            }
            switch (H_Memcard_CheckCard())
            {
                case H_MEMCARD_RESULT_UNFORMATTED:
                case H_MEMCARD_RESULT_PROBE_9003:
                    work->step = 12;
                    break;
            }
            break;
        case MC_STEP_SHOW_FAILURE:
            work->step = 13;
            H_Memcard_SetAbort();
            if ((work->saveFlags & 1) != 0)
            {
                mcShowMessage(work->messageDrawTask, MC_MSG_FORMAT_FAILED);
            }
            else
            {
                mcShowMessage(work->messageDrawTask, MC_MSG_SAVE_FAILED);
            }
            work->saveFlags &= ~1;
            RwFree(work->saveBuffer);
        case MC_STEP_WAIT_FAILURE:
            if (mcPollMessageAnswer(work->messageDrawTask) != 0)
            {
                return 4;
            }
            switch (H_Memcard_CheckCard())
            {
                case H_MEMCARD_RESULT_UNFORMATTED:
                case H_MEMCARD_RESULT_PROBE_9003:
                    return 4;
            }
            break;
    }
    return 0;
}


/* Steps the memory card load: confirms ('Load this file?'), reads the slot, verifies and applies the save image
 * (sets gMcSaveLoaded), shows success / corrupt / failed messages. */
// FUN_0041DB20
s32 mcStepLoadOperation(McWindowWork* work)
{
    McSaveBuffer* buffer;
    void* image;
    u32 type;
    s32 unused;
    s32 loaded;
    s32 status;
    s32 slot;

    switch (work->step)
    {
        case MC_STEP_SHOW_LOAD_PROMPT:
            work->step = 15;
            mcShowMessage(work->messageDrawTask, MC_MSG_LOAD_PROMPT);
            H_Memcard_SetAbort();
        case MC_STEP_WAIT_LOAD_PROMPT:
            switch (mcPollMessageAnswer(work->messageDrawTask))
            {
                case MC_ANSWER_YES:
                    mcShowMessage(work->messageDrawTask, MC_MSG_LOADING);
                    work->step = 16;
                    break;
                case MC_ANSWER_NO:
                    return 2;
            }
            switch (status = H_Memcard_CheckCard())
            {
                case H_MEMCARD_RESULT_BUSY:
                    break;
                case H_MEMCARD_RESULT_CARD_INFO_OR_LOOKUP_ERROR:
                case 3:
                    MC_LOG_VALUE(0x3eb, "MEMCARD_ERROR %d\n", status);
                    return 4;
            }
            break;
        case MC_STEP_BEGIN_LOAD:
            work->step = 17;
            slot = work->list->list.cursor->id - 1;
            buffer = RwCalloc(1, sizeof(McSaveBuffer), rwMEMHINTDUR_GLOBAL);
            buffer->data = buffer->storage;
            H_Memcard_BeginLoad(slot, buffer->data, &buffer->size);
            work->saveBuffer = buffer;
        case MC_STEP_POLL_LOAD:
            switch (H_Memcard_StepLoad())
            {
                case H_MEMCARD_RESULT_DONE:
                    buffer = work->saveBuffer;
                    type = 3;
                    /* Build and free a fresh type-3 image before reading the loaded type. No byte comparison
                     * follows, but the build writes the current location to globals even before verification. */
                    image = datBuildSaveImage(3, &unused);
                    RwFree(image);
                    memcpy(&type, buffer->data, 4);
                    if (datVerifySaveImage(type, buffer->data + 4, buffer->size - 4) == 0)
                    {
                        loaded = 0;
                    }
                    else
                    {
                        datApplySaveImage(type, buffer->data + 4, buffer->size - 4);
                        loaded = 1;
                        gMcSaveLoaded = 1;
                    }
                    RwFree(work->saveBuffer);
                    if (loaded != 0)
                    {
                        MC_LOG(0x3fb, "MEMCARD_LOAD OK\n");
                        work->step = 18;
                    }
                    else
                    {
                        MC_LOG(0x400, "MEMCARD_LOAD CRC CHECK ERROR\n");
                        work->step = 20;
                    }
                    break;
                case H_MEMCARD_RESULT_CARD_INFO_OR_LOOKUP_ERROR:
                case H_MEMCARD_RESULT_IO_ERROR:
                default:
                    MC_LOG(0x407, "MEMCARD_LOAD ERROR\n");
                    work->step = 12;
                    RwFree(work->saveBuffer);
                    break;
                case H_MEMCARD_RESULT_BUSY:
                    break;
            }
            break;
        case MC_STEP_SHOW_LOAD_OK:
            work->step = 19;
            mcShowMessage(work->messageDrawTask, MC_MSG_LOAD_OK);
        case MC_STEP_WAIT_LOAD_OK:
            if (mcPollMessageAnswer(work->messageDrawTask) != 0)
            {
                return 1;
            }
            break;
        case MC_STEP_SHOW_CORRUPT:
            work->step = 21;
            mcShowMessage(work->messageDrawTask, MC_MSG_DATA_CORRUPT);
            H_Memcard_SetAbort();
        case MC_STEP_WAIT_CORRUPT:
            if (mcPollMessageAnswer(work->messageDrawTask) != 0)
            {
                work->step = 12;
            }
            switch (H_Memcard_CheckCard())
            {
                case H_MEMCARD_RESULT_UNFORMATTED:
                case H_MEMCARD_RESULT_PROBE_9003:
                    work->step = 12;
                    break;
            }
            break;
        case MC_STEP_SHOW_FAILURE:
            work->step = 13;
            H_Memcard_SetAbort();
            mcShowMessage(work->messageDrawTask, MC_MSG_LOAD_FAILED);
        case MC_STEP_WAIT_FAILURE:
            if (mcPollMessageAnswer(work->messageDrawTask) != 0)
            {
                return 4;
            }
            switch (status = H_Memcard_CheckCard())
            {
                case H_MEMCARD_RESULT_UNFORMATTED:
                case 3:
                    MC_LOG_VALUE(0x446, "MEMCARD_ERROR %d\n", status);
                    return 4;
            }
            break;
    }
    return 0;
}

/* Runs one step of the machine of the operation the window is in and returns its verdict (the four machines are defined above mcUpdateWindowSequence; retail expands this
 * at each of the four places mcUpdateWindowSequence steps one). */
static inline s32 mcStepOperation(McWindowWork* work)
{
    s32 result = 0;

    switch (work->operation)
    {
        case MC_OP_CHECK_CARD:
            result = mcStepCheckOperation(work);
            break;
        case MC_OP_PREPARE_SLOT:
            result = mcStepPrepareSlotOperation(work);
            break;
        case MC_OP_SAVE:
            result = mcStepSaveOperation(work);
            break;
        case MC_OP_LOAD:
            result = mcStepLoadOperation(work);
            break;
    }
    return result;
}

/* Phase machine of the memory card window: card check, the slot list (confirm / cancel / sounds), then the save
 * (prepare slot, write) or load operation of the chosen slot; returns 1 when the window is done. */
// FUN_0041E010
s32 mcUpdateWindowSequence(McWindowWork* work)
{
    s32 result;
    s32 status;

    nmCmdListUpdate(work->list);
    if (nmCmdListGetMovedForward(work->list) != 0 || nmCmdListGetMovedBackward(work->list) != 0)
    {
        H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
    }
    if (nmCmdListWasPagedDown(work->list) != 0 || nmCmdListWasPagedUp(work->list) != 0)
    {
        H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_PAGE);
    }
    switch (work->phase)
    {
        case 1:
            work->flags |= MC_WIN_COVERING;
            return 1;
        case 0:
            work->phase = 2;
            work->flags |= MC_WIN_REVEALING;
            break;
        case MC_PHASE_BEGIN_CARD_CHECK:
            work->phase = 3;
            mcStartOperation(work, MC_OP_CHECK_CARD);
            mcPlayWindowPanelMotion(work, MC_MOTION_ROTATED_DATA_LABEL, 0);
        case MC_PHASE_STEP_CARD_CHECK:
            result = mcStepOperation(work);
            switch (result)
            {
                case 1:
                    work->phase = 4;
                    mcPlayWindowPanelMotion(work, MC_MOTION_ROTATED_DATA_LABEL, 1);
                    break;
                case MC_OP_RESULT_RECHECK:
                    work->phase = 2;
                    mcPlayWindowPanelMotion(work, MC_MOTION_ROTATED_DATA_LABEL, 1);
                    break;
                case MC_OP_RESULT_ERROR:
                    work->phase = 1;
                    mcPlayWindowPanelMotion(work, MC_MOTION_ROTATED_DATA_LABEL, 1);
                    break;
            }
            break;
        case MC_PHASE_OPEN_LIST:
            work->phase = 5;
            nmCmdListRequestOpen(work->list);
            nmCmdListUnlockInput(work->list);
        case MC_PHASE_ENABLE_SELECTION:
            work->phase = 6;
            H_Memcard_SetAbort();
            nmCmdListUnlockInput(work->list);
            mcPlayWindowPanelMotion(work, MC_MOTION_LIST_GROUP, 0);
            mcPlayWindowPanelMotion(work, MC_MOTION_SAVE_LOAD_LABEL, 0);
        case MC_PHASE_SELECT_SLOT:
            if (nmCmdListGetConfirmed(work->list) != 0)
            {
                if ((work->flags & MC_WIN_SAVE_MODE) != 0)
                {
                    work->phase = 7;
                    nmCmdListLockInput(work->list);
                    H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
                }
                else if (mcIsCurrentSlotUsed(work) != 0)
                {
                    work->phase = 12;
                    nmCmdListLockInput(work->list);
                    H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
                }
                else
                {
                    H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_ERROR);
                }
            }
            else if (nmCmdListIsCancelled(work->list) != 0)
            {
                mcPlayWindowPanelMotion(work, MC_MOTION_LIST_GROUP, 1);
                mcPlayWindowPanelMotion(work, MC_MOTION_SAVE_LOAD_LABEL, 1);
                work->phase = 1;
                H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CANCEL);
                break;
            }
            status = H_Memcard_CheckCard();
            switch (status)
            {
                case H_MEMCARD_RESULT_DONE:
                case H_MEMCARD_RESULT_NOT_PS2_CARD:
                case H_MEMCARD_RESULT_UNFORMATTED:
                    break;
                case 3:
                case H_MEMCARD_RESULT_ERROR_NEG4:
                case H_MEMCARD_RESULT_CARD_INFO_OR_LOOKUP_ERROR:
                    work->phase = 2;
                    nmCmdListLockInput(work->list);
                    mcPlayWindowPanelMotion(work, MC_MOTION_SAVE_LOAD_LABEL, 1);
                    break;
            }
            break;
        case MC_PHASE_BEGIN_PREPARE_SLOT:
            work->phase = 8;
            mcPlayWindowPanelMotion(work, MC_MOTION_LIST_GROUP, 1);
            mcPlayWindowPanelMotion(work, MC_MOTION_SAVE_LOAD_LABEL, 1);
            mcPlayWindowPanelMotion(work, MC_MOTION_ROTATED_DATA_LABEL, 0);
            mcStartOperation(work, MC_OP_PREPARE_SLOT);
        case MC_PHASE_STEP_PREPARE_SLOT:
            result = mcStepOperation(work);
            switch (result)
            {
                case 1:
                    work->phase = 9;
                    break;
                case MC_OP_RESULT_ERROR:
                    mcPlayWindowPanelMotion(work, MC_MOTION_ROTATED_DATA_LABEL, 1);
                    work->phase = 2;
                    break;
            }
            break;
        case MC_PHASE_BEGIN_SAVE:
            work->phase = 11;
            mcStartOperation(work, MC_OP_SAVE);
        case MC_PHASE_STEP_SAVE:
            result = mcStepOperation(work);
            switch (result)
            {
                case 1:
                    work->phase = 1;
                    work->flags |= MC_WIN_SAVED;
                    break;
                case MC_OP_RESULT_DECLINED:
                    mcPlayWindowPanelMotion(work, MC_MOTION_ROTATED_DATA_LABEL, 1);
                    work->phase = 5;
                    break;
                case MC_OP_RESULT_ERROR:
                    mcPlayWindowPanelMotion(work, MC_MOTION_ROTATED_DATA_LABEL, 1);
                    work->phase = 2;
                    break;
            }
            break;
        case MC_PHASE_BEGIN_LOAD:
            work->phase = 13;
            mcPlayWindowPanelMotion(work, MC_MOTION_LIST_GROUP, 1);
            mcPlayWindowPanelMotion(work, MC_MOTION_SAVE_LOAD_LABEL, 1);
            mcPlayWindowPanelMotion(work, MC_MOTION_ROTATED_DATA_LABEL, 0);
            mcStartOperation(work, MC_OP_LOAD);
        case MC_PHASE_STEP_LOAD:
            result = mcStepOperation(work);
            switch (result)
            {
                case 1:
                    mcPlayWindowPanelMotion(work, MC_MOTION_ROTATED_DATA_LABEL, 1);
                    work->phase = 1;
                    break;
                case MC_OP_RESULT_DECLINED:
                    mcPlayWindowPanelMotion(work, MC_MOTION_ROTATED_DATA_LABEL, 1);
                    work->phase = 5;
                    break;
                case MC_OP_RESULT_ERROR:
                    mcPlayWindowPanelMotion(work, MC_MOTION_ROTATED_DATA_LABEL, 1);
                    work->phase = 2;
                    break;
            }
            break;
    }
    return 0;
}

/* Update of the 'mcProc' task: loads facility/mc.pak and the camp icon archive, starts the window, steps
 * mcUpdateWindowSequence and the cover fade, and stops when the cover is opaque again. */
// FUN_0041E830
void* mcUpdateProcTask(KwlnTask* task)
{
    McWindowWork* work;

    work = kwlnTaskGetWorkData(task);
    switch (work->state)
    {
        case 0:
            work->state = 1;
        case 1:
            work->state = 2;
            work->cdvd = H_Cdvd_Request("facility/mc.pak", 1);
        case MC_WINDOW_WAIT_MC_PACK:
            if (H_Cdvd_IsFileLoaded(work->cdvd) != 0)
            {
                work->state = 3;
            }
            break;
        case MC_WINDOW_INIT_SPRITES:
            work->state = 4;
            fclSpritePackInit(fclMcGetSpritePackFile(), 0);
        case MC_WINDOW_LOAD_SPRITES:
            if (fclSpritePackLoadCurrent() != 0)
            {
                work->state = 5;
                work->flags |= MC_WIN_SHOWN;
            }
            break;
        case MC_WINDOW_REQUEST_ICON:
            if (datGetScenarioMode() != 0)
            {
                work->archive = H_Cdvd_Request("camp/AGS_icon.bin", 1);
            }
            else
            {
                work->archive = H_Cdvd_Request("camp/icon.bin", 1);
            }
            work->state = 6;
        case MC_WINDOW_WAIT_ICON:
            if (H_Cdvd_IsFileLoaded(work->archive) != 0)
            {
                work->state = 7;
            }
            break;
        case MC_WINDOW_START_PANEL:
            work->state = 8;
            mcPlayWindowPanelMotion(work, 0, 0);
        case MC_WINDOW_RUN_SEQUENCE:
            if (mcUpdateWindowSequence(work) != 0)
            {
                work->state = 9;
            }
            break;
        case MC_WINDOW_WAIT_COVER:
            if (work->fadeAlpha == 0xff)
            {
                work->state = 10;
            }
            break;
        case MC_WINDOW_STOP:
            return KWLNTASK_STOP;
    }
    if ((work->flags & MC_WIN_REVEALING) != 0)
    {
        work->fadeFrame = work->fadeFrame + 1;
        work->fadeAlpha = 0xff - work->fadeFrame * 0xff / 5;
        if (work->fadeFrame >= 5)
        {
            work->flags &= ~MC_WIN_REVEALING;
            work->fadeAlpha = 0;
            work->fadeFrame = 0;
        }
    }
    else if ((work->flags & MC_WIN_COVERING) != 0)
    {
        work->fadeFrame = work->fadeFrame + 1;
        work->fadeAlpha = work->fadeFrame * 0xff / 5;
        if (work->fadeFrame >= 5)
        {
            work->flags &= ~MC_WIN_COVERING;
            work->fadeAlpha = 0xff;
            work->fadeFrame = 0;
        }
    }
    fclPanelStreamUpdate(work->streamB);
    return NULL;
}

// FUN_0041EAF0
void mcDestroyProcTask(KwlnTask* task)
{
    McWindowWork* work;

    work = kwlnTaskGetWorkData(task);
    if (work->cdvd != NULL)
    {
        H_Cdvd_Destroy(work->cdvd);
    }
    fclSpritePackDestroy();
    mcDestroyWindowResources(work);
}

// FUN_0041EB50
void* mcUpdateProcDrawTask(KwlnTask* task)
{
    McWindowWork* work;

    work = kwlnTaskGetWorkData(task);
    if ((work->flags & MC_WIN_SHOWN) == 0)
    {
        return NULL;
    }
    work->flags |= MC_WIN_BACK_PASS;
    fclPanelStreamForEach(work->streamB, mcDrawPanelNode, work);
    work->flags &= ~MC_WIN_BACK_PASS;
    nmCmdListDraw(work->list);
    fclPanelStreamForEach(work->streamB, mcDrawPanelNode, work);
    if (work->fadeAlpha)
    {
        H_Maestro_DrawFilledRect(0.0f, 0x0f1f2800 | (work->fadeAlpha & 0xff), 0.0f, 0.0f, 640, 448);
    }
    return NULL;
}

// FUN_0041EC30
void mcListUpdateCallback(void* contextArg)
{
    NmContext* context = contextArg;
    McWindowWork* work;

    work = nmContextManager(context)->work;
    fclPanelStreamUpdate(work->streamA);
}

// FUN_0041EC60
void mcListDrawNoop(s32 drawX, s32 drawY, u32 alpha, void* context)
{
}

// FUN_0041EC70
u32 mcIsCurrentSlotUsed(McWindowWork* work)
{
    s32 index;

    index = work->list->list.cursor->id - 1;
    return work->entries.used[index];
}

/* Draws the slot list's scroll arrows (sprites 6-9) with a 50-frame pulse, dimming the one at the end of the list
 * the cursor is on. */
// FUN_0041ECA0
void mcDrawListEdgeIndicators(s32 x, s32 y, s32 alpha, McWindowWork* work, FclPanelNode* node)
{
    McPosePayload* payload;
    NmNode* edge;
    s32 right;
    s32 left;

    payload = node->value_storage;
    payload->frame = payload->frame + 1;
    if (payload->frame >= 50)
    {
        payload->frame = 0;
    }
    right = (f32)alpha * (0.2f + 0.8f * sinf(3.1415927f * (f32)payload->frame / 50.0f));
    edge = work->list->list.head;
    if (work->list->list.cursor == edge)
    {
        if (payload->headFadeFrames > 0)
        {
            payload->headFadeFrames = payload->headFadeFrames - 1;
        }
        left = 0.2f * (f32)alpha * (f32)payload->headFadeFrames / 10.0f;
    }
    else
    {
        payload->headFadeFrames = 10;
        left = right;
    }
    edge = work->list->list.tail;
    if (work->list->list.cursor == edge)
    {
        if (payload->tailFadeFrames > 0)
        {
            payload->tailFadeFrames = payload->tailFadeFrames - 1;
        }
        right = 0.2f * (f32)alpha * (f32)payload->tailFadeFrames / 10.0f;
    }
    else
    {
        payload->tailFadeFrames = 10;
    }
    fclDrawPackSprite(0, 0, 0.0f, alpha, 6, 0);
    fclDrawPackSprite(0, 0, 0.0f, alpha, 7, 0);
    fclDrawPackSprite(0, 0, 0.0f, left, 7, 2);
    fclDrawPackSprite(0, 0, 0.0f, alpha, 8, 0);
    fclDrawPackSprite(0, 0, 0.0f, alpha, 9, 0);
    fclDrawPackSprite(0, 0, 0.0f, right, 9, 2);
}

/* Draws the window's third rotated sprite pair (pack sprites 5 back / 2 front, -90 degrees) with an 88-frame slide
 * and fade loop. */
// FUN_0041EF40
void mcDrawAnimatedRotatedSpritePair(s32 x, s32 y, s32 alpha, McWindowWork* work, FclPanelNode* node)
{
    McPosePayload* payload;
    s32 phase;
    f32 wave;

    payload = node->value_storage;
    payload->frame = payload->frame + 1;
    if (payload->frame >= 88)
    {
        payload->frame = 0;
    }
    phase = payload->frame - 2;
    if (phase < 0)
    {
        phase += 88;
    }
    else if (phase > 88)
    {
        phase -= 88;
    }
    if (phase >= 40)
    {
        if (phase < 47)
        {
            wave = sinf(1.5707964f * (f32)(phase - 40) / 6.0f);
            y = (f32)y + 200.0f * wave;
            alpha = (f32)alpha * (255.0f + -255.0f * wave) / 255.0f;
        }
        else if (phase < 70)
        {
            alpha = 0;
        }
        else if (phase < 78)
        {
            wave = sinf(1.5707964f * (f32)(phase - 70) / 7.0f);
            y = (f32)y + (-150.0f + 150.0f * wave);
            alpha = (f32)alpha * (255.0f * wave) / 255.0f;
        }
    }
    fclDrawPackSpriteEx(x, y + 0xfa, 0.0f, alpha, 5, 0, 0, 0, -90.0f, 1.0f, 1.0f);
    phase = payload->frame;
    if (phase >= 40)
    {
        if (phase < 47)
        {
            wave = sinf(1.5707964f * (f32)(phase - 40) / 6.0f);
            y = (f32)y + 200.0f * wave;
            alpha = (f32)alpha * (255.0f + -255.0f * wave) / 255.0f;
        }
        else if (phase < 70)
        {
            alpha = 0;
        }
        else if (phase < 78)
        {
            wave = sinf(1.5707964f * (f32)(phase - 70) / 7.0f);
            y = (f32)y + (-150.0f + 150.0f * wave);
            alpha = (f32)alpha * (255.0f * wave) / 255.0f;
        }
    }
    fclDrawPackSpriteEx(x, y + 0xfa, 0.0f, alpha, 2, 0, 0, 0, -90.0f, 1.0f, 1.0f);
}

/* The search is `for (i = 1; i < count; i++)` with the fallback row after the loop, which retail reaches by falling out of the loop and skips with a jump
 * from the match (a `break` is followed by a re-test, a flag by a NULL test: 51 and 23 edits, the jump 14 -> 1 with the table pointer and count read into locals ahead
 * of the loop and the location bytes as u32 locals). The table id is passed as `(s8)ids[selected]`: retail loads it with `lb`, a signed byte (the shared prototype
 * stays u32 because an s8 parameter regresses 95 MATCH callers), 1 -> 0.
 * measured: mcDrawSaveSlotRow nd 57 -> 28 with opt_lifetimes on and opt_dead_code off (the slot and shade colours then match retail), scoped to this function. */
#pragma push
#pragma opt_lifetimes on
#pragma opt_dead_code off
// FUN_0041F370
void mcDrawSaveSlotRow(s32 x, s32 y, s32 alpha, NmContext* context, NmNode* node, s32 selected)
{
    s32 ids[2] = {5, 6};
    McSaveSlot* slot;
    s32 week;
    char text[8];
    u32 color;
    s32 index;
    const char* name;
    u32 month;
    s32 i;
    u32 day;
    u32 nameColor;
    McLocationRow* rows;
    s32 count;
    u32 locationA;
    u32 locationB;
    u32 hours;
    s32 shade;
    McWindowWork* work;
    u32 minutes;

    index = node->id - 1;
    work = nmContextManager(context)->work;
    slot = &work->entries.slot[index];
    month = clndGetMonthFromDaysSinceApr5(slot->days);
    day = clndGetDayOfMonthFromDaysSinceApr5(slot->days);
    week = clndGetWeekDay(slot->days) - 1;
    if (week < 0)
    {
        week = 6;
    }
    hours = slot->playFrames / 108000;
    minutes = slot->playFrames / 1800 % 60;
    if (selected != 0)
    {
        shade = alpha;
    }
    else
    {
        shade = 0.5f * (f32)alpha;
    }
    fclDrawPackSprite(x, y, 0.0f, alpha, selected * 2 + 0x18, 0);
    fclDrawPackSprite(x, y, 0.0f, alpha, selected * 2 + 0x15, index);
    fclDrawPackSprite(x, y, 0.0f, alpha, selected * 2 + 0x28, 0);
    if (slot->cycleCount != 0)
    {
        fclDrawPackSprite(x, y, 0.0f, alpha, selected + 0x32, 0);
    }
    fclDrawPackSprite(x, y, 0.0f, alpha, 0x1b, 0);
    fclDrawPackSprite(x - 2, y, 0.0f, shade, selected + 0x1e, 0);
    sprintf(text, "%d", month);
    color = (shade & 0xff) | 0xffffff00;
    fclDrawNumberWithGlyphCallback(x + 0x79, y + 0xe, 0.0f, color, selected, text, FCL_NUMBER_ALIGN_CENTER, 0x10, (FclShopFontCallback)mcDrawSlotNumberGlyph);
    sprintf(text, "%d", day);
    fclDrawNumberWithGlyphCallback(x + 0xa9, y + 0xe, 0.0f, color, selected, text, FCL_NUMBER_ALIGN_CENTER, 0x10, (FclShopFontCallback)mcDrawSlotNumberGlyph);
    fclDrawPackSprite(x - 0x25, y, 0.0f, shade, selected + 0x22, 0);
    fclDrawPackSprite(x - 0x25, y, 0.0f, shade, selected + 0x26, week);
    fclDrawPackSprite(x - 0x25, y, 0.0f, shade, selected + 0x24, 0);
    locationB = slot->fldMinor;
    locationA = slot->fldMajor;
    rows = gMcLocationRows;
    count = gMcLocationRowCount;
    for (i = 1; i < count; i++)
    {
        if (locationA == rows[i].major && locationB == rows[i].minor)
        {
            name = rows[i].name;
            goto located; /* shared exit: for+break+re-test 51, flag+NULL test 23, while 66 edits; the jump over the fallback row is retail's */
        }
    }
    name = rows[0].name;
located:
    nameColor = shade | 0xffffff00;
    frFontDrawText(x + 0xf4, y + 4, 0.0f, nameColor, (s8)ids[selected], 1, name, 0, 0);
    fclDrawPackSprite(x, y, 0.0f, shade, 0x2b, 0);
    sprintf(text, "%d", slot->level);
    color = (shade & 0xff) | 0xffffff00;
    fclDrawNumberWithGlyphCallback(x + 0x9b, y + 0x2d, 0.0f, color, 0, text, FCL_NUMBER_ALIGN_CENTER, 0x10, (FclShopFontCallback)mcDrawSlotNumberGlyph);
    frFontDrawTextSpaced(x + 0xbc, y + 0x1f, 0.0f, nameColor, 5, 0, slot->secondName, 1, -1);
    fclDrawPackSprite(x, y, 0.0f, shade, 0x2c, 0);
    fclDrawPackSprite(x, y, 0.0f, shade, 0x2d, 0);
    sprintf(text, "%d", hours);
    fclDrawNumberWithGlyphCallback(x + 0x119, y + 0x3f, 0.0f, color, 0, text, 1, 0x10, (FclShopFontCallback)mcDrawSlotNumberGlyph);
    fclDrawPackSprite(x - 0xc, y, 0.0f, shade, 0x2e, 0);
    sprintf(text, "%d", minutes);
    fclDrawNumberWithGlyphCallback(x + 0x15a, y + 0x3f, 0.0f, color, 0, text, 1, 0x10, (FclShopFontCallback)mcDrawSlotNumberGlyph);
    switch (slot->difficulty)
    {
        case 0:
            fclDrawPackSprite(x, y, 0.0f, shade, 0x2f, 0);
            break;
        case 1:
            fclDrawPackSprite(x, y, 0.0f, shade, 0x30, 0);
            break;
        default:
            fclDrawPackSprite(x, y, 0.0f, shade, 0x3b, 0);
            break;
    }
}

#pragma pop

/* Draws the compact filled-slot row (date, level, play time) used for a cycle-flagged save at day 2 / time 0: the
 * save written right after the New Game+ cycle reset (kwln.c sets day 2, time 0), before anything was played. */
// FUN_0041F940
void mcDrawSaveSlotRowCompact(s32 x, s32 y, s32 alpha, NmContext* context, NmNode* node, s32 selected)
{
    McWindowWork* work;
    McSaveSlot* slot;
    char text[8];
    u32 month;
    u32 day;
    s32 week;
    u32 hours;
    u32 minutes;
    s32 index;
    s32 left;
    s32 shade;
    u32 color;

    index = node->id - 1;
    work = nmContextManager(context)->work;
    slot = &work->entries.slot[index];
    month = clndGetMonthFromDaysSinceApr5(slot->days);
    day = clndGetDayOfMonthFromDaysSinceApr5(slot->days);
    week = clndGetWeekDay(slot->days);
    hours = slot->playFrames / 108000;
    minutes = slot->playFrames / 1800 % 60;
    left = x + 0x104;
    shade = 0.5f * (f32)alpha;
    fclDrawPackSprite(x, y, 0.0f, alpha, selected + 0x19, 0);
    fclDrawPackSprite(x, y, 0.0f, alpha, selected + 0x16, index);
    fclDrawPackSprite(x, y, 0.0f, alpha, selected + 0x29, 0);
    fclDrawPackSprite(x, y, 0.0f, alpha, selected + 0x32, 0);
    fclDrawPackSprite(x, y, 0.0f, alpha, 0x34, selected);
    fclDrawPackSprite(left - 2, y, 0.0f, shade, selected + 0x1e, 0);
    sprintf(text, "%d", month);
    color = (shade & 0xff) | 0xffffff00;
    fclDrawNumberWithGlyphCallback(left + 0x79, y + 0xe, 0.0f, color, selected, text, FCL_NUMBER_ALIGN_CENTER, 0x10, (FclShopFontCallback)mcDrawSlotNumberGlyph);
    fclDrawPackSprite(left, y, 0.0f, shade, selected + 0x20, 0);
    sprintf(text, "%d", day);
    fclDrawNumberWithGlyphCallback(left + 0xa9, y + 0xe, 0.0f, color, selected, text, FCL_NUMBER_ALIGN_CENTER, 0x10, (FclShopFontCallback)mcDrawSlotNumberGlyph);
    fclDrawPackSprite(left - 0x25, y, 0.0f, shade, selected + 0x22, 0);
    fclDrawPackSprite(left - 0x25, y, 0.0f, shade, selected + 0x26, week);
    fclDrawPackSprite(left - 0x25, y, 0.0f, shade, selected + 0x24, 0);
    fclDrawPackSprite(x, y, 0.0f, shade, 0x2b, 0);
    sprintf(text, "%d", slot->level);
    fclDrawNumberWithGlyphCallback(x + 0x9b, y + 0x2d, 0.0f, color, 0, text, FCL_NUMBER_ALIGN_CENTER, 0x10, (FclShopFontCallback)mcDrawSlotNumberGlyph);
    fclDrawPackSprite(x, y, 0.0f, shade, 0x2c, 0);
    fclDrawPackSprite(x, y, 0.0f, shade, 0x2d, 0);
    sprintf(text, "%d", hours);
    fclDrawNumberWithGlyphCallback(x + 0x119, y + 0x3f, 0.0f, color, 0, text, 1, 0x10, (FclShopFontCallback)mcDrawSlotNumberGlyph);
    fclDrawPackSprite(x - 0xc, y, 0.0f, shade, 0x2e, 0);
    sprintf(text, "%d", minutes);
    fclDrawNumberWithGlyphCallback(x + 0x15a, y + 0x3f, 0.0f, color, 0, text, 1, 0x10, (FclShopFontCallback)mcDrawSlotNumberGlyph);
}

/* Item callback of the slot list: draws an empty slot's frame, or a filled slot through mcDrawSaveSlotRow /
 * mcDrawSaveSlotRowCompact. */
// FUN_0041FD90
void mcDrawListItem(s32 x, s32 y, u32 alpha, void* contextArg, void* nodeArg)
{
    NmContext* context = contextArg;
    NmNode* node = nodeArg;
    McWindowWork* work;
    McSaveSlot* slot;
    s32 selected;
    s32 index;

    work = nmContextManager(context)->work;
    selected = 0;
    index = node->id - 1;
    slot = &work->entries.slot[index];
    if (node == context->list.cursor)
    {
        selected = 1;
    }
    if (work->entries.used[index] != 0)
    {
        if (slot->cycleCount != 0 && slot->days == 2 && slot->time == 0)
        {
            mcDrawSaveSlotRowCompact(x, y, alpha, context, node, selected);
            return;
        }
        mcDrawSaveSlotRow(x, y, alpha, context, node, selected);
        return;
    }
    fclDrawPackSprite(x, y, 0.0f, alpha, selected * 2 + 0x18, 0);
    fclDrawPackSprite(x, y, 0.0f, alpha, selected * 2 + 0x15, index);
    fclDrawPackSprite(x, y, 0.0f, alpha, selected * 2 + 0x28, 0);
    fclDrawPackSprite(x, y, 0.0f, alpha, selected + 0x35, 0);
    fclDrawPackSprite(x, y, 0.0f, alpha, selected + 0x37, 0);
}

/* Panel stream draw callback of the window: draws the panel by its id (frame bars, mode texts, list arrows,
 * rotated sprite pairs) from the node's animated position and alpha. */
// FUN_0041FF50
void mcDrawPanelNode(FclPanelStream* stream, void* nodeArg, void* context)
{
    FclPanelNode* node = nodeArg;
    McWindowWork* work = context;
    s32 x;
    s32 y;
    s32 alpha;
    McPosePayload* payload;

    x = node->current_x;
    y = node->current_y;
    alpha = node->alpha;
    if (alpha != 0)
    {
        switch (node->panelId)
        {
            case 0:
                if ((work->flags & MC_WIN_BACK_PASS) != 0)
                {
                    fclDrawPackSprite(0, 0, 0.0f, alpha, 0x14, 0);
                    fclDrawPackSprite(0, 0, 0.0f, alpha, 0x12, 0);
                    fclDrawPackSprite(0, 0, 0.0f, alpha, 0x13, 0);
                }
                break;
            case 1:
                if ((work->flags & MC_WIN_BACK_PASS) == 0)
                {
                    if ((work->flags & MC_WIN_SAVE_MODE) != 0)
                    {
                        fclDrawPackSprite(0, 0, 0.0f, alpha, 0xd, 0);
                        fclDrawPackSprite(0, 0, 0.0f, alpha, 0xe, 0);
                    }
                    else
                    {
                        fclDrawPackSprite(0, 0, 0.0f, alpha, 0xa, 0);
                        fclDrawPackSprite(0, 0, 0.0f, alpha, 0xb, 0);
                    }
                }
                break;
            case MC_PANEL_BUTTON_HINTS:
                if ((work->flags & MC_WIN_BACK_PASS) == 0)
                {
                    fclDrawPackSprite(0, 0, 0.0f, alpha, 0x10, 0);
                    fclDrawPackSprite(0, 0, 0.0f, alpha, 0x11, 0);
                }
                break;
            case MC_PANEL_LIST_ARROWS:
                if ((work->flags & MC_WIN_BACK_PASS) == 0)
                {
                    mcDrawListEdgeIndicators(x, y, alpha, work, node);
                }
                break;
            case MC_PANEL_SAVE_LOAD_LABEL:
                if ((work->flags & MC_WIN_BACK_PASS) == 0)
                {
                    payload = node->value_storage;
                    /* kind 4 reuses the halfword of headFadeFrames as a wrap-at-50 counter nothing reads */
                    payload->headFadeFrames = payload->headFadeFrames + 1;
                    if (payload->headFadeFrames >= 0x32)
                    {
                        payload->headFadeFrames = 0;
                    }
                    if ((work->flags & MC_WIN_SAVE_MODE) != 0)
                    {
                        fclDrawPackSpriteEx(x, y + 0xfa, 0.0f, alpha, 3, 0, 0, 0, -90.0f, 1.0f, 1.0f);
                        fclDrawPackSpriteEx(x, y + 0xfa, 0.0f, alpha, 0, 0, 0, 0, -90.0f, 1.0f, 1.0f);
                    }
                    else
                    {
                        fclDrawPackSpriteEx(x, y + 0xfa, 0.0f, alpha, 4, 0, 0, 0, -90.0f, 1.0f, 1.0f);
                        fclDrawPackSpriteEx(x, y + 0xfa, 0.0f, alpha, 1, 0, 0, 0, -90.0f, 1.0f, 1.0f);
                    }
                }
                break;
            case MC_PANEL_ROTATED_DATA_LABEL:
                if ((work->flags & MC_WIN_BACK_PASS) == 0)
                {
                    mcDrawAnimatedRotatedSpritePair(x, y, alpha, work, node);
                }
                break;
        }
    }
}

// FUN_004202E0
void mcDestroyWindowResources(McWindowWork* work)
{
    if (work->archive != NULL)
    {
        H_Cdvd_Destroy(work->archive);
    }
    fclPanelStreamDestroy(work->streamA);
    fclPanelStreamDestroy(work->streamB);
    nmCmdListDestroy(work->list);
}

/* Creates the memory card window: the 'mcProc' task and its draw child, the slot list (16 rows, 4 visible) with
 * its callbacks, and the 'mcWNDProc' message window; mode 1 = save, 0 = load. */
// FUN_00420340
KwlnTask* mcCreateProcTask(KwlnTask* parent, u32 mode)
{
    NmContext* context;
    McWindowWork* work;
    NmContext* list;
    KwlnTask* task;
    s32 i;

    context = nmCmdListCreate(0, 0x3bc, 4, 0x5a);
    work = nmContextManager(context)->work;
    work->list = context;
    work->streamA = fclPanelStreamCreate(work);
    work->streamB = fclPanelStreamCreate(work);
    nmCmdListSetUpdateCallback(context, mcListUpdateCallback);
    nmCmdListSetDrawCallback(context, mcListDrawNoop);
    nmCmdListSetItemCallback(context, mcDrawListItem);
    nmCmdListSetPosition(context, 0x4b, 0x29);
    list = work->list;
    for (i = 0; i < 0x10; i++)
    {
        nmCmdListAddItem(list, list->list.count + 1, 0, NULL);
    }
    work->state = 0;
    work->phase = 0;
    if (mode == 1)
    {
        work->flags |= MC_WIN_SAVE_MODE;
    }
    task = kwlnTaskCreate(parent, "mcProc", KWLN_PRIO_GAME_ROOT_BASE, mcUpdateProcTask, mcDestroyProcTask, work);
    work->drawTask = kwlnTaskCreate(task, "mcProcDraw", KWLN_PRIO_MC_PROC_DRAW, mcUpdateProcDrawTask, NULL, work);
    work->messageDrawTask = mcCreateWndProcTask(task, 0);
    return task;
}

// FUN_004204F0
s32 mcIsSaveCompleted(KwlnTask* task)
{
    return (((FclCombineWork*)kwlnTaskGetWorkData(task))->flags & MC_WIN_SAVED) != 0;
}

/* 006B42C0: the six poses (an entry and an exit for each of the three nodes of a message) a node's stream is given; the node id and the start delay are the
 * initializer's runtime values, as in fclCombinePlayScreenPanel. */
#define MC_NODE_TABLE     {         {value, 0, 0, 0, 540, 353, 0, 0, 255, 255, delay, 6},         {value, 0, -32768, -32768, -32768, -32768, 0, 0, -32768, 0, delay, 5},         {value, 0, 0, 0, 0, 0, 0, 0, 0, 255, delay, 4},         {value, 0, -32768, 0, 0, 0, 0, 0, -32768, 0, delay, 2},         {value, 0, 0, -10, 0, 0, 0, 0, 0, 255, delay, 4},         {value, 0, -32768, 0, 0, 10, 0, 0, -32768, 0, delay, 2},     }

#define MC_NODE_APPLY(ID, DELAY, ROW, MOTION)     do     {         FclPanelStream* stream = node->stream;         s16 delay = (DELAY);         s32 value = (ID);         FclPanelMotion presets[6] = MC_NODE_TABLE;         memcpy(&(MOTION), &presets[(ROW)], sizeof(MOTION));         fclPanelStreamApplyRecord(fclPanelStreamStartPanel(stream, (ID), (MOTION).extraSize), &(MOTION));     } while (0)

/* Starts a message node's panel poses: kind 0 the frame, kind 1 the text (and the confirm triangle for an OK
 * message), mode 0 entering, mode 1 leaving. */
// FUN_00420520
void mcStartMessagePanels(McNodeWork* node, s32 panelKind, s32 leaving)
{
    FclPanelMotion motionA, motionB, motionC, motionD, motionE, motionF;

    switch (panelKind)
    {
        case 0:
            if (leaving == 0)
            {
                MC_NODE_APPLY(0, 0, 0, motionA);
            }
            else if (leaving == 1)
            {
                MC_NODE_APPLY(0, 6, 1, motionB);
            }
            break;
        case 1:
            if (leaving == 0)
            {
                MC_NODE_APPLY(1, 6, 2, motionC);
                if (mcMenuRowKind(node->messageId) == MC_MSGKIND_OK)
                {
                    MC_NODE_APPLY(2, 10, 4, motionD);
                }
            }
            else if (leaving == 1)
            {
                MC_NODE_APPLY(1, 6, 3, motionE);
                if (mcMenuRowKind(node->messageId) == MC_MSGKIND_OK)
                {
                    MC_NODE_APPLY(2, 6, 5, motionF);
                }
            }
            break;
    }
}

/* The four label ids are passed as `(s8)ids[node->choice][n]` (retail's `lb`, as in mcDrawSaveSlotRow), and `i = 0` is set ahead of the colour word with the loop
 * written `for (; i < count; i++)`, which is where retail issues the counter's `daddu $s3,$zero,$zero` (6 -> 0). Earlier moves kept: fclDrawRect takes (x, y, depth, ...)
 * (retail's `mtc1 $zero` follows the second integer argument), the row index is read once into `slot` for the first two accessors (the third re-reads node->slot, as
 * retail), the kind switch is written `case 2` before `case 1` (retail tests 1 then 2), and `top` holds the half extent before the shade conversion and the top y after it. */
// FUN_00420A20
void mcDrawMessageText(s32 x, s32 y, s32 alpha, McNodeWork* node)
{
    s32 ids[2][2] = {{8, 7}, {7, 8}};
    u32 slot;
    s32 count;
    const char** labels;
    s32 height;
    s32 shade;
    s32 i;
    u32 color;
    s32 top;
    s32 below;
    s32 below2;

    slot = node->messageId;
    count = mcMenuRowCount(slot);
    labels = mcMenuRowLabels(slot);
    height = frFontGetHeight(1);
    top = (height * count) >> 1;
    shade = 0.6f * (f32)alpha;
    i = 0;
    color = alpha | 0xffffff00;
    top = y + 200 - top;
    for (; i < count; i++)
    {
        frFontDrawText(x + 0x160, top + i * height, 0.0f, color, 7, 1, labels[i], FRFONT_ALIGN_CENTER_X, 0);
    }
    below = (height * (count + 2)) >> 1;
    below2 = below + height;
    switch (mcMenuRowKind(node->messageId))
    {
        case MC_MSGKIND_YES_NO:
            if (node->choice == 0)
            {
                fclDrawRect(x + 0xf0, y + 0xb4 + below2, 0.0f, 0x50, 4, (shade & 0xff) | 0xffffff00);
                frFontDrawText(x + 0xfc, y + 0xb4 + below, 0.0f, color, (s8)ids[node->choice][0], 0, sMcLabelYes, 0, 0);
                frFontDrawText(x + 0x192, y + 0xb6 + below, 0.0f, shade | 0xffffff00, (s8)ids[node->choice][1], 1, sMcLabelNo, 0, 0);
            }
            else
            {
                fclDrawRect(x + 0x17c, y + 0xb4 + below2, 0.0f, 0x50, 4, (shade & 0xff) | 0xffffff00);
                frFontDrawText(x + 0xfc, y + 0xb6 + below, 0.0f, shade | 0xffffff00, (s8)ids[node->choice][0], 1, sMcLabelYes, 0, 0);
                frFontDrawText(x + 0x192, y + 0xb4 + below, 0.0f, color, (s8)ids[node->choice][1], 0, sMcLabelNo, 0, 0);
            }
            break;
        case MC_MSGKIND_OK:
            break;
    }
}

/* Panel stream draw callback of one message node: the frame rectangle, the text and the confirm triangle. */
// FUN_00420DA0
void mcDrawMessagePanel(FclPanelStream* stream, void* payload, void* context)
{
    FclPanelNode* node = payload;
    McListWork* work = context;
    s32 x;
    s32 y;
    s32 alpha;
    McNodeWork* owner;

    x = node->current_x;
    y = node->current_y;
    alpha = node->alpha;
    if (alpha != 0)
    {
        switch (node->panelId)
        {
            case 0:
                switch (work->mode)
                {
                    case 0:
                        fclDrawRect(0x54, 0x30, 0.0f, x, y, (alpha & 0xff) | 0x0e8bec00);
                        break;
                    case 1:
                        fclDrawRect(0x30, 0x30, 0.0f, x, y, (alpha & 0xff) | 0x0e8bec00);
                        break;
                }
                break;
            case 1:
                owner = stream->work;
                switch (work->mode)
                {
                    case 0:
                        mcDrawMessageText(x, y, alpha, owner);
                        break;
                    case 1:
                        mcDrawMessageText(x - 0x24, y, alpha, owner);
                        break;
                }
                break;
            case MC_MESSAGE_PANEL_DOWN_TRIANGLE:
                switch (work->mode)
                {
                    case 0:
                        fclDrawTriangle(x + 0x226, y + 0x17c, 0.0f, 10, 7, 7, alpha | 0xffffff00, 180, 0);
                        break;
                    case 1:
                        fclDrawTriangle(x + 0x202, y + 0x17c, 0.0f, 10, 7, 7, alpha | 0xffffff00, 180, 0);
                        break;
                }
                break;
        }
    }
}

// FUN_00420F60
u32 mcOnDestroyMessageNode(void* contextArg, void* nodeArg)
{
    NmNode* node = nodeArg;
    fclPanelStreamDestroy((FclPanelStream*)nmNodeObject(node)->params[0]);
    return 0;
}

// FUN_00420F90
void mcDestroyWndProcTask(KwlnTask* task)
{
    McListWork* work;

    work = kwlnTaskGetWorkData(task);
    fclPanelStreamDestroy(work->resultStream);
    nmListDestroyContext(work->context);
}

/* Per-frame machine of one message: enter animation, wait for the answer (OK, or Yes / No with Left / Right) and
 * the exit animation; returns 1 when the message is gone. */
// FUN_00420FE0
s32 mcStepMessageNode(McListWork* work, McNodeWork* node)
{
    switch (node->phase)
    {
        case 0:
            node->phase = 2;
            node->flags |= 1;
            mcStartMessagePanels(node, 0, 0);
            mcStartMessagePanels(node, 1, 0);
            switch (mcMenuRowFlag(node->messageId))
            {
                case 1:
                    node->choice = 1;
                    break;
            }
        case MC_NODE_PHASE_BEGIN_OPEN_DELAY:
            node->phase = 3;
            node->frame = 0;
        case MC_NODE_PHASE_OPEN_DELAY:
            node->frame = node->frame + 1;
            if (node->frame >= 10)
            {
                node->frame = 0;
                node->phase = 6;
            }
            break;
        case MC_NODE_PHASE_ACTIVE:
            switch (mcMenuRowKind(node->messageId))
            {
                case MC_MSGKIND_AUTO:
                    break;
                case MC_MSGKIND_OK:
                    if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) != 0 || (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_CROSS) != 0)
                    {
                        node->flags |= MC_NODE_FINISHING;
                        H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
                    }
                    break;
                case MC_MSGKIND_YES_NO:
                    if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_LEFT) != 0 || (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_LEFT) != 0)
                    {
                        node->choice = 0;
                        H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                    }
                    else if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_RIGHT) != 0 || (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_RIGHT) != 0)
                    {
                        node->choice = 1;
                        H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CURSOR);
                    }
                    else if ((gPads[HPAD_PORT_1].btn.justPressed & HPAD_BTN_CROSS) != 0 || (gPads[HPAD_PORT_1].virtualBtn.justPressed & HPAD_BTN_CROSS) != 0)
                    {
                        node->flags |= MC_NODE_FINISHING;
                        H_Snd_PlaySeCue(HSND_BANK_COMMON_SE, 0, 0, NMUI_SOUND_CONFIRM);
                    }
                    break;
            }
            if ((node->flags & MC_NODE_FINISHING) != 0)
            {
                node->phase = 4;
                mcStartMessagePanels(node, 0, 1);
                mcStartMessagePanels(node, 1, 1);
            }
            break;
        case MC_NODE_PHASE_BEGIN_CLOSE_DELAY:
            node->phase = 5;
            node->frame = 0;
        case MC_NODE_PHASE_CLOSE_DELAY:
            node->frame = node->frame + 1;
            if (node->frame >= 10)
            {
                node->frame = 0;
                node->phase = 1;
                node->flags &= ~1;
                return 1;
            }
            break;
    }
    fclPanelStreamUpdate(node->stream);
    return 0;
}

/* Update of the 'mcWNDProc' task: steps every answered node's exit and the first open node, removing nodes that
 * finish. */
// FUN_00421330
void* mcUpdateWndProcTask(KwlnTask* task)
{
    McListWork* work;
    NmNode* node;
    NmNode* next;
    McNodeWork* entry;

    work = kwlnTaskGetWorkData(task);
    for (node = work->context->list.head; node != NULL; node = next)
    {
        entry = node->obj;
        next = node->next;
        if ((entry->flags & MC_NODE_FINISHING) != 0 && mcStepMessageNode(work, entry) != 0)
        {
            if (work->current == entry)
            {
                work->current = NULL;
            }
            nmListRemoveAndFreeNode(work->context, &work->context->list, entry->node);
        }
    }
    entry = mcFindOpenNode(work->context);
    if (entry != NULL && mcStepMessageNode(work, entry) != 0)
    {
        if (work->current == entry)
        {
            work->current = NULL;
        }
        nmListRemoveAndFreeNode(work->context, &work->context->list, entry->node);
    }
    return KWLNTASK_CONTINUE;
}

// FUN_00421460
void* mcUpdateWndProcDrawTask(KwlnTask* task)
{
    McListWork* work;
    NmNode* node;
    McNodeWork* entry;

    work = kwlnTaskGetWorkData(task);
    for (node = work->context->list.head; node != NULL; node = node->next)
    {
        entry = node->obj;
        if ((entry->flags & 1) != 0)
        {
            fclPanelStreamForEach(entry->stream, mcDrawMessagePanel, work);
        }
    }
    return KWLNTASK_CONTINUE;
}

// FUN_004214E0
KwlnTask* mcCreateWndProcTask(KwlnTask* parent, s32 mode)
{
    NmContext* context;
    McListWork* work;
    KwlnTask* drawTask;

    context = nmListAllocContext(0x28, NULL, mcOnDestroyMessageNode, NULL);
    work = context->work;
    work->context = context;
    work->resultStream = fclPanelStreamCreate(work);
    work->mode = mode;
    drawTask = kwlnTaskCreate(kwlnTaskCreate(parent, "mcWNDProc", KWLN_PRIO_GAME_ROOT_BASE, mcUpdateWndProcTask, mcDestroyWndProcTask, work),
                              "mcWNDProcDraw", KWLN_PRIO_MC_WND_PROC_DRAW, mcUpdateWndProcDrawTask, NULL, work);
    work->drawTask = drawTask;
    return drawTask;
}

// FUN_004215B0
void mcShowMessage(KwlnTask* task, s32 messageId)
{
    McListWork* work;
    McNodeWork* node;
    NmNode* created;

    work = kwlnTaskGetWorkData(task);
    if (work->current != NULL)
    {
        mcCloseMessage(task);
    }
    created = nmListAppendNewNode(work->context, work->context->list.count + 1, 0x1c);
    node = created->obj;
    node->node = created;
    node->messageId = messageId;
    node->stream = fclPanelStreamCreate(node);
    node->phase = 0;
    node->frame = 0;
    work->current = node;
}

// FUN_00421650
void mcCloseMessage(KwlnTask* task)
{
    McListWork* work;
    McNodeWork* entry;

    work = kwlnTaskGetWorkData(task);
    entry = mcFindOpenNode(work->context);
    if (entry != NULL && (entry->flags & MC_NODE_FINISHING) == 0)
    {
        mcStartMessagePanels(entry, 0, 1);
        mcStartMessagePanels(entry, 1, 1);
        entry->flags |= MC_NODE_FINISHING;
    }
}

// FUN_00421700
s32 mcPollMessageAnswer(KwlnTask* task)
{
    McListWork* work;
    McNodeWork* node;

    work = kwlnTaskGetWorkData(task);
    node = work->current;
    if (node != NULL)
    {
        if ((node->flags & MC_NODE_FINISHING) != 0)
        {
            return node->choice + 1;
        }
        return 0;
    }
    return 1;
}

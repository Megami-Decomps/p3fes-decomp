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

/* The memory-card window ("mcWNDProc" / "mcWNDProcDraw" tasks, "facility/mc.pak", the "MEMCARD_*" log lines): first-party code
 * of the module whose __FILE__ literal is "mc.c" (0x7cdaf0). It was filed as src/sce/mc.c, a vendor path, until its
 * Yajima lmap tail (0x421760..) moved to Yajima/y_lmap.c. */

/* Work of one node of the window's list (nmListAppendNewNode with a work size of 0x1c). */
typedef struct McNodeWork
{
    s32 slot;                       /* 0x00 argument of the creator (index into the table at gp-0x145c) */
    u32 flags;                      /* 0x04 bit 0 drawn, bit 1 reserved, bit 2 finishing */
    s32 phase;                      /* 0x08 state of the node's own machine (FUN_00420fe0) */
    s32 frame;                      /* 0x0c frame counter of the fade phases */
    s32 choice;                     /* 0x10 */
    NmNode* node;                   /* 0x14 the node that carries this work */
    FclPanelStream* stream;        /* 0x18 the node's own result stream */
} McNodeWork;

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

/* One row of the window's message tables (29 rows at gMcMenuRows): the list of choice labels, their count and a packed word (low half the kind
 * of the message, high half a mode flag). */
typedef struct McMenuRow
{
    const char** labels;            /* 0x00 */
    s32 count;                      /* 0x04 */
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
    return rows[index].labels;
}

static inline s32 mcMenuRowCount(u32 index)
{
    McMenuRow* rows = gMcMenuRows;
    u32 count = gMcMenuRowCount;

    K_ASSERT(index < count, 0x136);
    return rows[index].count;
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

/* Payload of the pose nodes of kinds 3 to 5 (FclPanelNode.value_storage): three halfword counters, the first stepped by FUN_0041eca0 and
 * FUN_0041ef40, the second by FUN_0041ff50's kind 4, and the pair of selection pulses. */
typedef struct McPosePayload
{
    s16 frame;                      /* 0x00 */
    s16 unk_02;                     /* 0x02 */
    s16 unk_04;                     /* 0x04 */
} McPosePayload;

/* Work object of the window's list context, created by nmListAllocContext with a work size of 0x28. */
typedef struct McListWork
{
    NmContext* context;             /* 0x00 the context that owns this work */
    u8 reserved04[8];               /* 0x04 */
    s32 mode;                       /* 0x0c argument of the creator */
    KwlnTask* drawTask;             /* 0x10 the "mcWNDProcDraw" task */
    FclPanelStream* resultStream;  /* 0x14 */
    McNodeWork* current;            /* 0x18 the node being shown, NULL for none */
    u8 reserved1c[0xc];             /* 0x1c */
} McListWork;

/* The save image the window writes: its size, a pointer to the bytes and the bytes (0x20008 bytes with the header). */
typedef struct McSaveBuffer
{
    s32 size;                       /* 0x00 */
    u8* data;                       /* 0x04 */
    u8 storage[0x20000];            /* 0x08 */
} McSaveBuffer;

/* One save slot of the file list (0x34 bytes), as the two slot draws read it. */
typedef struct McSaveSlot
{
    s16 day;                        /* 0x00 days since April 5 (the calendar helpers' argument) */
    s16 unk_02;                     /* 0x02 */
    u32 playFrames;                 /* 0x04 play time in frames, 30 to the second */
    u8 level;                       /* 0x08 */
    u8 mode;                        /* 0x09 */
    u8 flag;                        /* 0x0a */
    u8 reserved0b[0x13];            /* 0x0b */
    u8 name[0x12];                  /* 0x1e */
    u8 locationA;                   /* 0x30 */
    u8 locationB;                   /* 0x31 */
    u8 reserved32[2];               /* 0x32 */
} McSaveSlot;

/* The sixteen slots of the list and the flag of each that holds a save: one block, cleared whole. */
typedef struct McWindowEntries
{
    u32 used[16];                   /* 0x00 */
    McSaveSlot slot[16];            /* 0x40 */
} McWindowEntries;

/* Work object of the window's own state: the slots, the list context, two result streams and the resources (0x3bc bytes). */
typedef struct McWindowWork
{
    s16 state;                      /* 0x000 */
    s16 phase;                      /* 0x002 step of the window's own machine (FUN_0041e010) */
    u32 flags;                      /* 0x004 bit 0 shown, bit 1 set by mode 1 of the creator, 0x400 fading out, 0x800 fading in */
    s32 operation;                  /* 0x008 the memory-card operation FUN_0041cc70 started */
    s32 step;                       /* 0x00c step of that operation's machine */
    u32 saveFlags;                  /* 0x010 bit 0 set while the format that precedes the save runs */
    McWindowEntries entries;        /* 0x014 indexed by the id of the list's current node, minus one */
    KwlnTask* drawTask;             /* 0x394 the "mcProcDraw" task */
    KwlnTask* listTask;             /* 0x398 the list task of func_004214e0 */
    NmContext* list;                /* 0x39c */
    McSaveBuffer* saveBuffer;       /* 0x3a0 the image being saved */
    FclPanelStream* streamA;       /* 0x3a4 */
    s16 fadeFrame;                  /* 0x3a8 */
    s16 fadeAlpha;                  /* 0x3aa */
    FclPanelStream* streamB;       /* 0x3ac */
    HCdvd* archive;                 /* 0x3b0 */
    HCdvd* cdvd;                    /* 0x3b4 */
    s32 frame;                      /* 0x3b8 */
} McWindowWork;

/* Work object of the task that follows a nm node: the node's work head sits at 0x18. */
typedef struct McTaskWork
{
    u8 reserved00[0x18];            /* 0x00 */
    FclCombineWork* node;           /* 0x18 */
} McTaskWork;

/* The first node of the list whose work is not finishing (flags bit 2 clear), NULL when every node is. */
static inline McNodeWork* mcFindOpenNode(NmContext* context)
{
    NmNode* node;
    McNodeWork* entry;

    node = context->list.head;
    while (node != NULL)
    {
        entry = node->obj;
        if ((entry->flags & 4) == 0)
        {
            return entry;
        }
        node = node->next;
    }
    return NULL;
}

void FUN_004202e0(McWindowWork* work);
s32 FUN_0041db20(McWindowWork* work);
s32 FUN_0041d330(McWindowWork* work);
void FUN_0041c180(McWindowWork* work, s32 kind, s32 side);
void FUN_0041cc70(McWindowWork* work, s32 operation);
s32 FUN_0041d120(McWindowWork* work);
s32 FUN_0041cea0(McWindowWork* work);
void FUN_0041ff50(FclPanelStream* stream, void* payload, void* context);
void FUN_0041eca0(s32 x, s32 y, s32 alpha, McWindowWork* work, FclPanelNode* node);
void FUN_0041c140(u32 arg0, u32 arg1, u8 arg2, s32 index);
void FUN_0041f940(s32 x, s32 y, s32 alpha, NmContext* context, NmNode* node, s32 selected);
void FUN_0041f370(s32 x, s32 y, s32 alpha, NmContext* context, NmNode* node, s32 selected);
void FUN_0041ef40(s32 x, s32 y, s32 alpha, McWindowWork* work, FclPanelNode* node);
s32 FUN_0041e010(McWindowWork* work);
u32 FUN_0041ec70(McWindowWork* work);
void FUN_0041ec30(void* contextArg);
void FUN_0041ec60(s32 drawX, s32 drawY, u32 alpha, void* context);
void FUN_0041fd90(s32 x, s32 y, u32 alpha, void* contextArg, void* nodeArg);
void* mcUpdateProcTask(KwlnTask* task);
void* FUN_0041eb50(KwlnTask* task);
void mcDestroyProcTask(KwlnTask* task);
void FUN_00420520(McNodeWork* node, s32 kind, s32 mode);
void FUN_00420da0(FclPanelStream* stream, void* payload, void* context);
void FUN_00420a20(s32 x, s32 y, s32 alpha, McNodeWork* node);
s32 FUN_00420fe0(McListWork* work, McNodeWork* node);
u32 FUN_00420f60(void* contextArg, void* nodeArg);
void mcDestroyWndProcTask(KwlnTask* task);
void* mcUpdateWndProcTask(KwlnTask* task);
void* mcUpdateWndProcDrawTask(KwlnTask* task);

// FUN_0041CC70
void FUN_0041cc70(McWindowWork* work, s32 operation)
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
        case 0:
            func_00190cb0(work->entries.used);
            func_004215b0(work->listTask, 15);
            MC_LOG(0x29e, "MEMCARD_CHECK\n");
            break;
        case 1:
            H_Memcard_SetSlot(work->list->list.cursor->id - 1);
            work->step = 0;
            break;
        case 2:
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
            func_0018f170(slot, buffer->data, buffer->size);
            work->saveBuffer = buffer;
            func_004215b0(work->listTask, 15);
            MC_LOG(0x2a9, "MEMCARD_SAVE START\n");
            work->step = 0;
            break;
        case 3:
            MC_LOG(0x2ae, "MEMCARD_LOAD START\n");
            work->step = 14;
            break;
    }
}


// FUN_0041CEA0
s32 FUN_0041cea0(McWindowWork* work)
{
    s32 result;
    s32 done;

    done = 0;
    switch (work->step)
    {
        case 0:
            switch (result = func_00190cd0())
            {
                case 100:
                    func_00421650(work->listTask);
                    MC_LOG(0x2c8, "MEMCARD_CHECK OK\n");
                    return 1;
                case -2:
                    work->step = 1;
                    MC_LOG(0x2ce, "MEMCARD_CHECK FORMAT\n");
                    memset(&work->entries, 0, sizeof(work->entries));
                    break;
                case -1:
                case -3:
                case -4:
                case -5:
                    func_004215b0(work->listTask, 0);
                    MC_LOG_VALUE(0x2d9, "MEMCARD_ERROR %d\n", result);
                    work->step = 10;
                    break;
            }
            break;
        case 10:
            work->step = 11;
            H_Memcard_SetAbort();
        case 11:
            if (func_00421700(work->listTask) != 0)
            {
                done = 1;
            }
            result = H_Memcard_CheckCard();
            switch (result)
            {
                case -2:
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
        case 2:
            work->frame = work->frame + 1;
            if (work->frame >= 15)
            {
                func_00421650(work->listTask);
                return 1;
            }
            break;
    }
    return 0;
}

// FUN_0041D120
s32 FUN_0041d120(McWindowWork* work)
{
    s32 result;

    switch (work->step)
    {
        case 0:
            result = func_00191660();
            switch (result)
            {
                case 100:
                    MC_LOG(0x30a, "MEMCARD AREA OK\n");
                    return 1;
                case -6:
                    func_004215b0(work->listTask, 6);
                    MC_LOG(0x30f, "MEMCARD CAPACITY_SHORTAGE\n");
                    work->step = 10;
                    break;
                case -1:
                case -4:
                case -5:
                case -9:
                    func_004215b0(work->listTask, 0);
                    MC_LOG_VALUE(0x318, "MEMCARD_ERROR %d\n", 0);
                    work->step = 10;
                    break;
            }
            break;
        case 10:
            work->step = 11;
        case 11:
            if (func_00421700(work->listTask) != 0)
            {
                work->step = 12;
            }
            break;
        case 12:
            work->step = 13;
            func_004215b0(work->listTask, 8);
        case 13:
            if (func_00421700(work->listTask) != 0)
            {
                return 4;
            }
            break;
    }
    return 0;
}

// FUN_0041D330
s32 FUN_0041d330(McWindowWork* work)
{
    s32 status;
    s32 error;
    McSaveBuffer* buffer;

    switch (work->step)
    {
        case 0:
            buffer = work->saveBuffer;
            switch (status = func_0018f2c0())
            {
                case 100:
                    RwFree(buffer);
                    break;
                case 1:
                    MC_LOG(0x274, "MEMCARD_OVERWRITE\n");
                    status = 1;
                    break;
                case 2:
                    MC_LOG(0x279, "MEMCARD_FORMAT\n");
                    status = 2;
                    break;
                case -1:
                case -3:
                case -4:
                case -5:
                case -6:
                case -7:
                    break;
            }
            switch (status)
            {
                case 100:
                    func_004215b0(work->listTask, 9);
                    MC_LOG(0x33e, "MEMCARD_SAVE OK\n");
                    work->step = 9;
                    break;
                case 1:
                    work->step = 3;
                    break;
                case 2:
                    MC_LOG(0x345, "MEMCARD_CHECK FORMAT\n");
                    work->step = 5;
                    break;
                case 4:
                    MC_LOG(0x349, "MEMCARD_CHECK FORMAT OK\n");
                    work->saveFlags &= ~1;
                    func_004215b0(work->listTask, 7);
                    break;
                case 5:
                    func_004215b0(work->listTask, 7);
                    break;
                case -5:
                    MC_LOG_VALUE(0x353, "MEMCARD_ERROR %d\n", status);
                    func_004215b0(work->listTask, 0);
                    work->step = 10;
                    break;
                case -3:
                    MC_LOG_VALUE(0x358, "MEMCARD_ERROR %d\n", status);
                    func_004215b0(work->listTask, 0);
                    work->step = 10;
                    break;
                case -6:
                    MC_LOG_VALUE(0x35d, "MEMCARD_ERROR %d\n", status);
                    func_004215b0(work->listTask, 6);
                    work->step = 10;
                    break;
                case -7:
                    MC_LOG_VALUE(0x362, "MEMCARD_ERROR %d\n", status);
                    func_004215b0(work->listTask, 28);
                    work->step = 10;
                    break;
                case 0:
                    break;
            }
            break;
        case 3:
            work->step = 4;
            func_004215b0(work->listTask, 4);
            H_Memcard_SetAbort();
        case 4:
            switch (func_00421700(work->listTask))
            {
                case 1:
                    work->step = 0;
                    func_004215b0(work->listTask, 7);
                    func_0018f2a0();
                    break;
                case 2:
                    RwFree(work->saveBuffer);
                    return 2;
            }
            switch (error = H_Memcard_CheckCard())
            {
                case -5:
                case 3:
                    MC_LOG_VALUE(0x380, "MEMCARD_ERROR %d\n", error);
                    func_004215b0(work->listTask, 0);
                    work->step = 10;
                    break;
            }
            break;
        case 5:
            work->step = 6;
            work->saveFlags |= 1;
            func_004215b0(work->listTask, 1);
            H_Memcard_SetAbort();
        case 6:
            switch (func_00421700(work->listTask))
            {
                case 1:
                    work->step = 0;
                    func_004215b0(work->listTask, 2);
                    func_0018f2b0();
                    break;
                case 2:
                    return 2;
            }
            switch (error = H_Memcard_CheckCard())
            {
                case -5:
                case 3:
                    MC_LOG_VALUE(0x39b, "MEMCARD_ERROR %d\n", error);
                    func_004215b0(work->listTask, 0);
                    work->step = 10;
                    break;
            }
            break;
        case 9:
            if (func_00421700(work->listTask) != 0)
            {
                return 1;
            }
            break;
        case 10:
            work->step = 11;
            H_Memcard_SetAbort();
        case 11:
            if (func_00421700(work->listTask) != 0)
            {
                work->step = 12;
            }
            switch (H_Memcard_CheckCard())
            {
                case -2:
                case 3:
                    work->step = 12;
                    break;
            }
            break;
        case 12:
            work->step = 13;
            H_Memcard_SetAbort();
            if ((work->saveFlags & 1) != 0)
            {
                func_004215b0(work->listTask, 3);
            }
            else
            {
                func_004215b0(work->listTask, 8);
            }
            work->saveFlags &= ~1;
            RwFree(work->saveBuffer);
        case 13:
            if (func_00421700(work->listTask) != 0)
            {
                return 4;
            }
            switch (H_Memcard_CheckCard())
            {
                case -2:
                case 3:
                    return 4;
            }
            break;
    }
    return 0;
}


// FUN_0041DB20
s32 FUN_0041db20(McWindowWork* work)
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
        case 14:
            work->step = 15;
            func_004215b0(work->listTask, 11);
            H_Memcard_SetAbort();
        case 15:
            switch (func_00421700(work->listTask))
            {
                case 1:
                    func_004215b0(work->listTask, 12);
                    work->step = 16;
                    break;
                case 2:
                    return 2;
            }
            switch (status = H_Memcard_CheckCard())
            {
                case 0:
                    break;
                case -5:
                case 3:
                    MC_LOG_VALUE(0x3eb, "MEMCARD_ERROR %d\n", status);
                    return 4;
            }
            break;
        case 16:
            work->step = 17;
            slot = work->list->list.cursor->id - 1;
            buffer = RwCalloc(1, sizeof(McSaveBuffer), rwMEMHINTDUR_GLOBAL);
            buffer->data = buffer->storage;
            func_00190700(slot, buffer->data, &buffer->size);
            work->saveBuffer = buffer;
        case 17:
            switch (func_00190720())
            {
                case 100:
                    buffer = work->saveBuffer;
                    type = 3;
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
                case -5:
                case -3:
                default:
                    MC_LOG(0x407, "MEMCARD_LOAD ERROR\n");
                    work->step = 12;
                    RwFree(work->saveBuffer);
                    break;
                case 0:
                    break;
            }
            break;
        case 18:
            work->step = 19;
            func_004215b0(work->listTask, 13);
        case 19:
            if (func_00421700(work->listTask) != 0)
            {
                return 1;
            }
            break;
        case 20:
            work->step = 21;
            func_004215b0(work->listTask, 20);
            H_Memcard_SetAbort();
        case 21:
            if (func_00421700(work->listTask) != 0)
            {
                work->step = 12;
            }
            switch (H_Memcard_CheckCard())
            {
                case -2:
                case 3:
                    work->step = 12;
                    break;
            }
            break;
        case 12:
            work->step = 13;
            H_Memcard_SetAbort();
            func_004215b0(work->listTask, 14);
        case 13:
            if (func_00421700(work->listTask) != 0)
            {
                return 4;
            }
            switch (status = H_Memcard_CheckCard())
            {
                case -2:
                case 3:
                    MC_LOG_VALUE(0x446, "MEMCARD_ERROR %d\n", status);
                    return 4;
            }
            break;
    }
    return 0;
}

/* Runs one step of the machine of the operation the window is in and returns its verdict (the four machines are defined above FUN_0041e010; retail expands this
 * at each of the four places FUN_0041e010 steps one). */
static inline s32 mcStepOperation(McWindowWork* work)
{
    s32 result = 0;

    switch (work->operation)
    {
        case 0:
            result = FUN_0041cea0(work);
            break;
        case 1:
            result = FUN_0041d120(work);
            break;
        case 2:
            result = FUN_0041d330(work);
            break;
        case 3:
            result = FUN_0041db20(work);
            break;
    }
    return result;
}

// FUN_0041E010
s32 FUN_0041e010(McWindowWork* work)
{
    s32 result;
    s32 status;

    FUN_003c6270(work->list);
    if (FUN_003c6ce0(work->list) != 0 || FUN_003c6d10(work->list) != 0)
    {
        sdkSndStartStream(0, 0, 0, 0);
    }
    if (FUN_003c6ca0(work->list) != 0 || FUN_003c6cc0(work->list) != 0)
    {
        sdkSndStartStream(0, 0, 0, 5);
    }
    switch (work->phase)
    {
        case 1:
            work->flags |= 0x800;
            return 1;
        case 0:
            work->phase = 2;
            work->flags |= 0x400;
            break;
        case 2:
            work->phase = 3;
            FUN_0041cc70(work, 0);
            FUN_0041c180(work, 5, 0);
        case 3:
            result = mcStepOperation(work);
            switch (result)
            {
                case 1:
                    work->phase = 4;
                    FUN_0041c180(work, 5, 1);
                    break;
                case 3:
                    work->phase = 2;
                    FUN_0041c180(work, 5, 1);
                    break;
                case 4:
                    work->phase = 1;
                    FUN_0041c180(work, 5, 1);
                    break;
            }
            break;
        case 4:
            work->phase = 5;
            FUN_003c6ee0(work->list);
            FUN_003c6ec0(work->list);
        case 5:
            work->phase = 6;
            H_Memcard_SetAbort();
            FUN_003c6ec0(work->list);
            FUN_0041c180(work, 6, 0);
            FUN_0041c180(work, 4, 0);
        case 6:
            if (FUN_003c6c50(work->list) != 0)
            {
                if ((work->flags & 2) != 0)
                {
                    work->phase = 7;
                    FUN_003c6ea0(work->list);
                    sdkSndStartStream(0, 0, 0, 1);
                }
                else if (FUN_0041ec70(work) != 0)
                {
                    work->phase = 12;
                    FUN_003c6ea0(work->list);
                    sdkSndStartStream(0, 0, 0, 1);
                }
                else
                {
                    sdkSndStartStream(0, 0, 0, 8);
                }
            }
            else if (FUN_003c6c80(work->list) != 0)
            {
                FUN_0041c180(work, 6, 1);
                FUN_0041c180(work, 4, 1);
                work->phase = 1;
                sdkSndStartStream(0, 0, 0, 2);
                break;
            }
            status = H_Memcard_CheckCard();
            switch (status)
            {
                case 100:
                case -1:
                case -2:
                    break;
                case 3:
                case -4:
                case -5:
                    work->phase = 2;
                    FUN_003c6ea0(work->list);
                    FUN_0041c180(work, 4, 1);
                    break;
            }
            break;
        case 7:
            work->phase = 8;
            FUN_0041c180(work, 6, 1);
            FUN_0041c180(work, 4, 1);
            FUN_0041c180(work, 5, 0);
            FUN_0041cc70(work, 1);
        case 8:
            result = mcStepOperation(work);
            switch (result)
            {
                case 1:
                    work->phase = 9;
                    break;
                case 4:
                    FUN_0041c180(work, 5, 1);
                    work->phase = 2;
                    break;
            }
            break;
        case 9:
            work->phase = 11;
            FUN_0041cc70(work, 2);
        case 11:
            result = mcStepOperation(work);
            switch (result)
            {
                case 1:
                    work->phase = 1;
                    work->flags |= 8;
                    break;
                case 2:
                    FUN_0041c180(work, 5, 1);
                    work->phase = 5;
                    break;
                case 4:
                    FUN_0041c180(work, 5, 1);
                    work->phase = 2;
                    break;
            }
            break;
        case 12:
            work->phase = 13;
            FUN_0041c180(work, 6, 1);
            FUN_0041c180(work, 4, 1);
            FUN_0041c180(work, 5, 0);
            FUN_0041cc70(work, 3);
        case 13:
            result = mcStepOperation(work);
            switch (result)
            {
                case 1:
                    FUN_0041c180(work, 5, 1);
                    work->phase = 1;
                    break;
                case 2:
                    FUN_0041c180(work, 5, 1);
                    work->phase = 5;
                    break;
                case 4:
                    FUN_0041c180(work, 5, 1);
                    work->phase = 2;
                    break;
            }
            break;
    }
    return 0;
}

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
        case 2:
            if (H_Cdvd_IsFileLoaded(work->cdvd) != 0)
            {
                work->state = 3;
            }
            break;
        case 3:
            work->state = 4;
            fclSpritePackInit(FUN_003efef0(), 0);
        case 4:
            if (FUN_0040e390() != 0)
            {
                work->state = 5;
                work->flags |= 1;
            }
            break;
        case 5:
            if (datGetScenarioMode() != 0)
            {
                work->archive = H_Cdvd_Request("camp/AGS_icon.bin", 1);
            }
            else
            {
                work->archive = H_Cdvd_Request("camp/icon.bin", 1);
            }
            work->state = 6;
        case 6:
            if (H_Cdvd_IsFileLoaded(work->archive) != 0)
            {
                work->state = 7;
            }
            break;
        case 7:
            work->state = 8;
            FUN_0041c180(work, 0, 0);
        case 8:
            if (FUN_0041e010(work) != 0)
            {
                work->state = 9;
            }
            break;
        case 9:
            if (work->fadeAlpha == 0xff)
            {
                work->state = 10;
            }
            break;
        case 10:
            return KWLNTASK_STOP;
    }
    if ((work->flags & 0x400) != 0)
    {
        work->fadeFrame = work->fadeFrame + 1;
        work->fadeAlpha = 0xff - work->fadeFrame * 0xff / 5;
        if (work->fadeFrame >= 5)
        {
            work->flags &= ~0x400;
            work->fadeAlpha = 0;
            work->fadeFrame = 0;
        }
    }
    else if ((work->flags & 0x800) != 0)
    {
        work->fadeFrame = work->fadeFrame + 1;
        work->fadeAlpha = work->fadeFrame * 0xff / 5;
        if (work->fadeFrame >= 5)
        {
            work->flags &= ~0x800;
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
    FUN_004202e0(work);
}

// FUN_0041EB50
void* FUN_0041eb50(KwlnTask* task)
{
    McWindowWork* work;

    work = kwlnTaskGetWorkData(task);
    if ((work->flags & 1) == 0)
    {
        return NULL;
    }
    work->flags |= 4;
    fclPanelStreamForEach(work->streamB, FUN_0041ff50, work);
    work->flags &= ~4;
    FUN_003c6380(work->list);
    fclPanelStreamForEach(work->streamB, FUN_0041ff50, work);
    if (work->fadeAlpha)
    {
        func_00113a30(0.0f, 0x0f1f2800 | (work->fadeAlpha & 0xff), 0.0f, 0.0f, 640, 448);
    }
    return NULL;
}

// FUN_0041EC30
void FUN_0041ec30(void* contextArg)
{
    NmContext* context = contextArg;
    McWindowWork* work;

    work = nmContextManager(context)->work;
    fclPanelStreamUpdate(work->streamA);
}

// FUN_0041EC60
void FUN_0041ec60(s32 drawX, s32 drawY, u32 alpha, void* context)
{
}

// FUN_0041EC70
u32 FUN_0041ec70(McWindowWork* work)
{
    s32 index;

    index = work->list->list.cursor->id - 1;
    return work->entries.used[index];
}

// FUN_0041ECA0
void FUN_0041eca0(s32 x, s32 y, s32 alpha, McWindowWork* work, FclPanelNode* node)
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
        if (payload->unk_02 > 0)
        {
            payload->unk_02 = payload->unk_02 - 1;
        }
        left = 0.2f * (f32)alpha * (f32)payload->unk_02 / 10.0f;
    }
    else
    {
        payload->unk_02 = 10;
        left = right;
    }
    edge = work->list->list.tail;
    if (work->list->list.cursor == edge)
    {
        if (payload->unk_04 > 0)
        {
            payload->unk_04 = payload->unk_04 - 1;
        }
        right = 0.2f * (f32)alpha * (f32)payload->unk_04 / 10.0f;
    }
    else
    {
        payload->unk_04 = 10;
    }
    fclDrawPackSprite(0, 0, 0.0f, alpha, 6, 0);
    fclDrawPackSprite(0, 0, 0.0f, alpha, 7, 0);
    fclDrawPackSprite(0, 0, 0.0f, left, 7, 2);
    fclDrawPackSprite(0, 0, 0.0f, alpha, 8, 0);
    fclDrawPackSprite(0, 0, 0.0f, alpha, 9, 0);
    fclDrawPackSprite(0, 0, 0.0f, right, 9, 2);
}

// FUN_0041EF40
void FUN_0041ef40(s32 x, s32 y, s32 alpha, McWindowWork* work, FclPanelNode* node)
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
 * measured: FUN_0041f370 nd 57 -> 28 with opt_lifetimes on and opt_dead_code off (the slot and shade colours then match retail), scoped to this function. */
#pragma push
#pragma opt_lifetimes on
#pragma opt_dead_code off
// FUN_0041F370
void FUN_0041f370(s32 x, s32 y, s32 alpha, NmContext* context, NmNode* node, s32 selected)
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
    month = clndGetMonthFromDaysSinceApr5(slot->day);
    day = clndGetDayOfMonthFromDaysSinceApr5(slot->day);
    week = clndGetWeekDay(slot->day) - 1;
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
    if (slot->flag != 0)
    {
        fclDrawPackSprite(x, y, 0.0f, alpha, selected + 0x32, 0);
    }
    fclDrawPackSprite(x, y, 0.0f, alpha, 0x1b, 0);
    fclDrawPackSprite(x - 2, y, 0.0f, shade, selected + 0x1e, 0);
    sprintf(text, "%d", month);
    color = (shade & 0xff) | 0xffffff00;
    FUN_0040ec20(x + 0x79, y + 0xe, 0.0f, color, selected, text, 2, 0x10, (FclShopFontCallback)FUN_0041c140);
    sprintf(text, "%d", day);
    FUN_0040ec20(x + 0xa9, y + 0xe, 0.0f, color, selected, text, 2, 0x10, (FclShopFontCallback)FUN_0041c140);
    fclDrawPackSprite(x - 0x25, y, 0.0f, shade, selected + 0x22, 0);
    fclDrawPackSprite(x - 0x25, y, 0.0f, shade, selected + 0x26, week);
    fclDrawPackSprite(x - 0x25, y, 0.0f, shade, selected + 0x24, 0);
    locationB = slot->locationB;
    locationA = slot->locationA;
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
    FUN_003b2cb0(x + 0xf4, y + 4, 0.0f, nameColor, (s8)ids[selected], 1, name, 0, 0);
    fclDrawPackSprite(x, y, 0.0f, shade, 0x2b, 0);
    sprintf(text, "%d", slot->level);
    color = (shade & 0xff) | 0xffffff00;
    FUN_0040ec20(x + 0x9b, y + 0x2d, 0.0f, color, 0, text, 2, 0x10, (FclShopFontCallback)FUN_0041c140);
    FUN_003b2f90(x + 0xbc, y + 0x1f, 0.0f, nameColor, 5, 0, slot->name, 1, -1);
    fclDrawPackSprite(x, y, 0.0f, shade, 0x2c, 0);
    fclDrawPackSprite(x, y, 0.0f, shade, 0x2d, 0);
    sprintf(text, "%d", hours);
    FUN_0040ec20(x + 0x119, y + 0x3f, 0.0f, color, 0, text, 1, 0x10, (FclShopFontCallback)FUN_0041c140);
    fclDrawPackSprite(x - 0xc, y, 0.0f, shade, 0x2e, 0);
    sprintf(text, "%d", minutes);
    FUN_0040ec20(x + 0x15a, y + 0x3f, 0.0f, color, 0, text, 1, 0x10, (FclShopFontCallback)FUN_0041c140);
    switch (slot->mode)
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

// FUN_0041F940
void FUN_0041f940(s32 x, s32 y, s32 alpha, NmContext* context, NmNode* node, s32 selected)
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
    month = clndGetMonthFromDaysSinceApr5(slot->day);
    day = clndGetDayOfMonthFromDaysSinceApr5(slot->day);
    week = clndGetWeekDay(slot->day);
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
    FUN_0040ec20(left + 0x79, y + 0xe, 0.0f, color, selected, text, 2, 0x10, (FclShopFontCallback)FUN_0041c140);
    fclDrawPackSprite(left, y, 0.0f, shade, selected + 0x20, 0);
    sprintf(text, "%d", day);
    FUN_0040ec20(left + 0xa9, y + 0xe, 0.0f, color, selected, text, 2, 0x10, (FclShopFontCallback)FUN_0041c140);
    fclDrawPackSprite(left - 0x25, y, 0.0f, shade, selected + 0x22, 0);
    fclDrawPackSprite(left - 0x25, y, 0.0f, shade, selected + 0x26, week);
    fclDrawPackSprite(left - 0x25, y, 0.0f, shade, selected + 0x24, 0);
    fclDrawPackSprite(x, y, 0.0f, shade, 0x2b, 0);
    sprintf(text, "%d", slot->level);
    FUN_0040ec20(x + 0x9b, y + 0x2d, 0.0f, color, 0, text, 2, 0x10, (FclShopFontCallback)FUN_0041c140);
    fclDrawPackSprite(x, y, 0.0f, shade, 0x2c, 0);
    fclDrawPackSprite(x, y, 0.0f, shade, 0x2d, 0);
    sprintf(text, "%d", hours);
    FUN_0040ec20(x + 0x119, y + 0x3f, 0.0f, color, 0, text, 1, 0x10, (FclShopFontCallback)FUN_0041c140);
    fclDrawPackSprite(x - 0xc, y, 0.0f, shade, 0x2e, 0);
    sprintf(text, "%d", minutes);
    FUN_0040ec20(x + 0x15a, y + 0x3f, 0.0f, color, 0, text, 1, 0x10, (FclShopFontCallback)FUN_0041c140);
}

// FUN_0041FD90
void FUN_0041fd90(s32 x, s32 y, u32 alpha, void* contextArg, void* nodeArg)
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
        if (slot->flag != 0 && slot->day == 2 && slot->unk_02 == 0)
        {
            FUN_0041f940(x, y, alpha, context, node, selected);
            return;
        }
        FUN_0041f370(x, y, alpha, context, node, selected);
        return;
    }
    fclDrawPackSprite(x, y, 0.0f, alpha, selected * 2 + 0x18, 0);
    fclDrawPackSprite(x, y, 0.0f, alpha, selected * 2 + 0x15, index);
    fclDrawPackSprite(x, y, 0.0f, alpha, selected * 2 + 0x28, 0);
    fclDrawPackSprite(x, y, 0.0f, alpha, selected + 0x35, 0);
    fclDrawPackSprite(x, y, 0.0f, alpha, selected + 0x37, 0);
}

// FUN_0041FF50
void FUN_0041ff50(FclPanelStream* stream, void* nodeArg, void* context)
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
                if ((work->flags & 4) != 0)
                {
                    fclDrawPackSprite(0, 0, 0.0f, alpha, 0x14, 0);
                    fclDrawPackSprite(0, 0, 0.0f, alpha, 0x12, 0);
                    fclDrawPackSprite(0, 0, 0.0f, alpha, 0x13, 0);
                }
                break;
            case 1:
                if ((work->flags & 4) == 0)
                {
                    if ((work->flags & 2) != 0)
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
            case 2:
                if ((work->flags & 4) == 0)
                {
                    fclDrawPackSprite(0, 0, 0.0f, alpha, 0x10, 0);
                    fclDrawPackSprite(0, 0, 0.0f, alpha, 0x11, 0);
                }
                break;
            case 3:
                if ((work->flags & 4) == 0)
                {
                    FUN_0041eca0(x, y, alpha, work, node);
                }
                break;
            case 4:
                if ((work->flags & 4) == 0)
                {
                    payload = node->value_storage;
                    payload->unk_02 = payload->unk_02 + 1;
                    if (payload->unk_02 >= 0x32)
                    {
                        payload->unk_02 = 0;
                    }
                    if ((work->flags & 2) != 0)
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
            case 5:
                if ((work->flags & 4) == 0)
                {
                    FUN_0041ef40(x, y, alpha, work, node);
                }
                break;
        }
    }
}

// FUN_004202E0
void FUN_004202e0(McWindowWork* work)
{
    if (work->archive != NULL)
    {
        H_Cdvd_Destroy(work->archive);
    }
    fclPanelStreamDestroy(work->streamA);
    fclPanelStreamDestroy(work->streamB);
    FUN_003c5a20(work->list);
}

// FUN_00420340
KwlnTask* FUN_00420340(KwlnTask* parent, u32 mode)
{
    NmContext* context;
    McWindowWork* work;
    NmContext* list;
    KwlnTask* task;
    s32 i;

    context = FUN_003c58f0(0, 0x3bc, 4, 0x5a);
    work = nmContextManager(context)->work;
    work->list = context;
    work->streamA = fclPanelStreamCreate(work);
    work->streamB = fclPanelStreamCreate(work);
    FUN_003c5e80(context, FUN_0041ec30);
    FUN_003c5e20(context, FUN_0041ec60);
    FUN_003c5ee0(context, FUN_0041fd90);
    FUN_003c6d40(context, 0x4b, 0x29);
    list = work->list;
    for (i = 0; i < 0x10; i++)
    {
        FUN_003c5a40(list, list->list.count + 1, 0, NULL);
    }
    work->state = 0;
    work->phase = 0;
    if (mode == 1)
    {
        work->flags |= 2;
    }
    task = kwlnTaskCreate(parent, "mcProc", 10, mcUpdateProcTask, mcDestroyProcTask, work);
    work->drawTask = kwlnTaskCreate(task, "mcProcDraw", 0x1cc4, FUN_0041eb50, NULL, work);
    work->listTask = func_004214e0(task, 0);
    return task;
}

// FUN_004204F0
s32 func_004204f0(KwlnTask* task)
{
    return (((FclCombineWork*)kwlnTaskGetWorkData(task))->flags & 8) != 0;
}

/* 006B42C0: the six poses (an entry and an exit for each of the three nodes of a message) a node's stream is given; the node id and the start delay are the
 * initializer's runtime values, as in fclCombinePlayScreenPanel. */
#define MC_NODE_TABLE     {         {value, 0, 0, 0, 540, 353, 0, 0, 255, 255, delay, 6},         {value, 0, -32768, -32768, -32768, -32768, 0, 0, -32768, 0, delay, 5},         {value, 0, 0, 0, 0, 0, 0, 0, 0, 255, delay, 4},         {value, 0, -32768, 0, 0, 0, 0, 0, -32768, 0, delay, 2},         {value, 0, 0, -10, 0, 0, 0, 0, 0, 255, delay, 4},         {value, 0, -32768, 0, 0, 10, 0, 0, -32768, 0, delay, 2},     }

#define MC_NODE_APPLY(ID, DELAY, ROW, MOTION)     do     {         FclPanelStream* stream = node->stream;         s16 delay = (DELAY);         s32 value = (ID);         FclPanelMotion presets[6] = MC_NODE_TABLE;         memcpy(&(MOTION), &presets[(ROW)], sizeof(MOTION));         fclPanelStreamApplyRecord(fclPanelStreamStartPanel(stream, (ID), (MOTION).extraSize), &(MOTION));     } while (0)

// FUN_00420520
void FUN_00420520(McNodeWork* node, s32 kind, s32 mode)
{
    FclPanelMotion motionA, motionB, motionC, motionD, motionE, motionF;

    switch (kind)
    {
        case 0:
            if (mode == 0)
            {
                MC_NODE_APPLY(0, 0, 0, motionA);
            }
            else if (mode == 1)
            {
                MC_NODE_APPLY(0, 6, 1, motionB);
            }
            break;
        case 1:
            if (mode == 0)
            {
                MC_NODE_APPLY(1, 6, 2, motionC);
                if (mcMenuRowKind(node->slot) == 1)
                {
                    MC_NODE_APPLY(2, 10, 4, motionD);
                }
            }
            else if (mode == 1)
            {
                MC_NODE_APPLY(1, 6, 3, motionE);
                if (mcMenuRowKind(node->slot) == 1)
                {
                    MC_NODE_APPLY(2, 6, 5, motionF);
                }
            }
            break;
    }
}

/* The four label ids are passed as `(s8)ids[node->choice][n]` (retail's `lb`, as in FUN_0041f370), and `i = 0` is set ahead of the colour word with the loop
 * written `for (; i < count; i++)`, which is where retail issues the counter's `daddu $s3,$zero,$zero` (6 -> 0). Earlier moves kept: fclDrawRect takes (x, y, depth, ...)
 * (retail's `mtc1 $zero` follows the second integer argument), the row index is read once into `slot` for the first two accessors (the third re-reads node->slot, as
 * retail), the kind switch is written `case 2` before `case 1` (retail tests 1 then 2), and `top` holds the half extent before the shade conversion and the top y after it. */
// FUN_00420A20
void FUN_00420a20(s32 x, s32 y, s32 alpha, McNodeWork* node)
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

    slot = node->slot;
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
        FUN_003b2cb0(x + 0x160, top + i * height, 0.0f, color, 7, 1, labels[i], 8, 0);
    }
    below = (height * (count + 2)) >> 1;
    below2 = below + height;
    switch (mcMenuRowKind(node->slot))
    {
        case 2:
            if (node->choice == 0)
            {
                fclDrawRect(x + 0xf0, y + 0xb4 + below2, 0.0f, 0x50, 4, (shade & 0xff) | 0xffffff00);
                FUN_003b2cb0(x + 0xfc, y + 0xb4 + below, 0.0f, color, (s8)ids[node->choice][0], 0, sMcLabelYes, 0, 0);
                FUN_003b2cb0(x + 0x192, y + 0xb6 + below, 0.0f, shade | 0xffffff00, (s8)ids[node->choice][1], 1, sMcLabelNo, 0, 0);
            }
            else
            {
                fclDrawRect(x + 0x17c, y + 0xb4 + below2, 0.0f, 0x50, 4, (shade & 0xff) | 0xffffff00);
                FUN_003b2cb0(x + 0xfc, y + 0xb6 + below, 0.0f, shade | 0xffffff00, (s8)ids[node->choice][0], 1, sMcLabelYes, 0, 0);
                FUN_003b2cb0(x + 0x192, y + 0xb4 + below, 0.0f, color, (s8)ids[node->choice][1], 0, sMcLabelNo, 0, 0);
            }
            break;
        case 1:
            break;
    }
}

// FUN_00420DA0
void FUN_00420da0(FclPanelStream* stream, void* payload, void* context)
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
                        FUN_00420a20(x, y, alpha, owner);
                        break;
                    case 1:
                        FUN_00420a20(x - 0x24, y, alpha, owner);
                        break;
                }
                break;
            case 2:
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
u32 FUN_00420f60(void* contextArg, void* nodeArg)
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

// FUN_00420FE0
s32 FUN_00420fe0(McListWork* work, McNodeWork* node)
{
    switch (node->phase)
    {
        case 0:
            node->phase = 2;
            node->flags |= 1;
            FUN_00420520(node, 0, 0);
            FUN_00420520(node, 1, 0);
            switch (mcMenuRowFlag(node->slot))
            {
                case 1:
                    node->choice = 1;
                    break;
            }
        case 2:
            node->phase = 3;
            node->frame = 0;
        case 3:
            node->frame = node->frame + 1;
            if (node->frame >= 10)
            {
                node->frame = 0;
                node->phase = 6;
            }
            break;
        case 6:
            switch (mcMenuRowKind(node->slot))
            {
                case 0:
                    break;
                case 1:
                    if ((gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CROSS) != 0 || (gPads[HPAD_PORT_1].btn[1].released & HPAD_BTN_CROSS) != 0)
                    {
                        node->flags |= 4;
                        sdkSndStartStream(0, 0, 0, 1);
                    }
                    break;
                case 2:
                    if ((gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_LEFT) != 0 || (gPads[HPAD_PORT_1].btn[1].released & HPAD_BTN_LEFT) != 0)
                    {
                        node->choice = 0;
                        sdkSndStartStream(0, 0, 0, 0);
                    }
                    else if ((gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_RIGHT) != 0 || (gPads[HPAD_PORT_1].btn[1].released & HPAD_BTN_RIGHT) != 0)
                    {
                        node->choice = 1;
                        sdkSndStartStream(0, 0, 0, 0);
                    }
                    else if ((gPads[HPAD_PORT_1].btn[0].justPressed & HPAD_BTN_CROSS) != 0 || (gPads[HPAD_PORT_1].btn[1].released & HPAD_BTN_CROSS) != 0)
                    {
                        node->flags |= 4;
                        sdkSndStartStream(0, 0, 0, 1);
                    }
                    break;
            }
            if ((node->flags & 4) != 0)
            {
                node->phase = 4;
                FUN_00420520(node, 0, 1);
                FUN_00420520(node, 1, 1);
            }
            break;
        case 4:
            node->phase = 5;
            node->frame = 0;
        case 5:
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
        if ((entry->flags & 4) != 0 && FUN_00420fe0(work, entry) != 0)
        {
            if (work->current == entry)
            {
                work->current = NULL;
            }
            nmListRemoveAndFreeNode(work->context, &work->context->list, entry->node);
        }
    }
    entry = mcFindOpenNode(work->context);
    if (entry != NULL && FUN_00420fe0(work, entry) != 0)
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
            fclPanelStreamForEach(entry->stream, FUN_00420da0, work);
        }
    }
    return KWLNTASK_CONTINUE;
}

// FUN_004214E0
KwlnTask* func_004214e0(KwlnTask* parent, s32 mode)
{
    NmContext* context;
    McListWork* work;
    KwlnTask* drawTask;

    context = nmListAllocContext(0x28, NULL, FUN_00420f60, NULL);
    work = context->work;
    work->context = context;
    work->resultStream = fclPanelStreamCreate(work);
    work->mode = mode;
    drawTask = kwlnTaskCreate(kwlnTaskCreate(parent, "mcWNDProc", 10, mcUpdateWndProcTask, mcDestroyWndProcTask, work),
                              "mcWNDProcDraw", 0x1cc9, mcUpdateWndProcDrawTask, NULL, work);
    work->drawTask = drawTask;
    return drawTask;
}

// FUN_004215B0
void func_004215b0(KwlnTask* task, s32 slot)
{
    McListWork* work;
    McNodeWork* node;
    NmNode* created;

    work = kwlnTaskGetWorkData(task);
    if (work->current != NULL)
    {
        func_00421650(task);
    }
    created = nmListAppendNewNode(work->context, work->context->list.count + 1, 0x1c);
    node = created->obj;
    node->node = created;
    node->slot = slot;
    node->stream = fclPanelStreamCreate(node);
    node->phase = 0;
    node->frame = 0;
    work->current = node;
}

// FUN_00421650
void func_00421650(KwlnTask* task)
{
    McListWork* work;
    McNodeWork* entry;

    work = kwlnTaskGetWorkData(task);
    entry = mcFindOpenNode(work->context);
    if (entry != NULL && (entry->flags & 4) == 0)
    {
        FUN_00420520(entry, 0, 1);
        FUN_00420520(entry, 1, 1);
        entry->flags |= 4;
    }
}

// FUN_00421700
s32 func_00421700(KwlnTask* task)
{
    McTaskWork* work;
    FclCombineWork* node;

    work = kwlnTaskGetWorkData(task);
    node = work->node;
    if (node != NULL)
    {
        if ((node->flags & 4) != 0)
        {
            return node->unk_10 + 1;
        }
        return 0;
    }
    return 1;
}

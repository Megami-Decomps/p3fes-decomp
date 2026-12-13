#include "rw/rwcore.h"
#include "Yajima/y_misc_callees.h"
#include "include_asm.h"
#include "itfMesCallees.h"
#include "temporary.h"
#include "Kernel/h_memcard.h"
#include "sce/libmc2.h"
#include "sce/libdbc.h"
#include "g_flags.h"
#include "Main/g_data.h"
#include "h_cdvd.h"




static SceMc2SocketParam sSocketParam; // 00846eb0
static u_long128 sAddr[SCE_MC2_DMA_BUFFER_MAX] __attribute__((aligned(64))); // 00846b80

static s32 sMemcardAbort;        // 007ce01c
static s32 sMemcardSeqMode;      // 007ce03c
static s32 sSocketNo;            // 007ce024
static s32 sMemcardFileKind;     // 007ce038
static s32 sMemcardSlot;         // 007ce034
static void* sMemcardBuffer;     // 007ce028
static s32 sMemcardBufferSize;   // 007ce030
static s32* sMemcardResult;      // 007ce02c

/* The memory-card UI and allocator entry points are function tables in the
 * retail image.  Keep these as opaque calls: their concrete implementations
 * live in the SDK/game support objects. */
extern s32 FUN_00514900();
extern u32 FUN_005136f8(u64 socketNo, u32 infoBuffer);
extern s32 FUN_005137b8();
extern s32 FUN_00513968();
static s32 sMemcardInfo[4]; // 00846ea0
static u8 sMemcardFileInfo[16]; // 00846c80
static u32 sMemcardEntryInfo[68]; // 00846c90
static char sMemcardPath[256]; // 00846da0

/* PS2 memory-card icon.sys header written with the save data (sceMcIconSys, 0x3C4 bytes). */
typedef struct MemcardIconSys
{
    char head[4];           /* 0x00 "PS2D" */
    u8 pad_04[2];
    s16 lineBreak;          /* 0x06 offset of the line break in the title */
    u8 pad_08[4];
    s32 transparency;       /* 0x0c */
    u8 bgColor[0x40];       /* 0x10 */
    u8 lightDir[0x30];      /* 0x50 */
    u8 lightColor[0x30];    /* 0x80 */
    u8 ambient[0x10];       /* 0xb0 */
    char title[0x44];       /* 0xc0 */
    char view[0x40];        /* 0x104 */
    char copy[0x40];        /* 0x144 */
    char del[0x40];         /* 0x184 */
    u8 pad_1c4[0x200];
} MemcardIconSys;
typedef char MemcardIconSysSizeCheck[(sizeof(MemcardIconSys) == 0x3c4) ? 1 : -1];

extern MemcardIconSys gMemcardIconSys;
static const s32 sMemcardIconBgColor[4][4] = // 005e46c0
{
    { 128, 0, 0, 0 },
    { 0, 128, 0, 0 },
    { 0, 0, 128, 0 },
    { 128, 128, 128, 0 },
};
static const f32 sMemcardIconLightDir[3][4] = // 005e4700
{
    { 0.5f, 0.5f, 0.5f, 0.0f },
    { 0.0f, -0.4f, -0.1f, 0.0f },
    { -0.5f, -0.5f, 0.5f, 0.0f },
};
static const f32 sMemcardIconLightColor[3][4] = // 005e4730
{
    { 0.48f, 0.48f, 0.48f, 0.0f },
    { 0.5f, 0.5f, 0.5f, 0.0f },
    { 0.14f, 0.14f, 0.14f, 0.0f },
};
static const f32 sMemcardIconAmbient[4] = // 005e4760
{
    0.5f, 0.5f, 0.5f, 0.0f,
};
static char * sMemcardIconFiles[3] = // 005e4780
{
    "icon.ico",
    "icon.ico",
    "icon.ico",
};
static const char sMemcardSlotLabels[16][8] = // 005e4790
{
    "\202P\201j",
    "\202Q\201j",
    "\202R\201j",
    "\202S\201j",
    "\202T\201j",
    "\202U\201j",
    "\202V\201j",
    "\202W\201j",
    "\202X\201j",
    "\202P\202O\201j",
    "\202P\202P\201j",
    "\202P\202Q\201j",
    "\202P\202R\201j",
    "\202P\202S\201j",
    "\202P\202T\201j",
    "\202P\202U\201j",
};
extern s32 FUN_00513598();
extern s32 FUN_00513cc8(s32 socket, const char* path, const void* data, s32 offset, u32 size);
extern s32 FUN_00513de8();
extern s32 FUN_005140f8();

#define MEMCARD_ALLOC(size, flags) \
    RwMalloc((size), (flags))
#define MEMCARD_FREE(memory) \
    RwFree((memory))

/* The save-slot scanner has a separate work area in the original small-data
 * section.  These names describe the state represented by the GP-relative
 * fields used by the retail routines. */
static s32 sSlotScanMode;    // 007ce010
static s32 sSlotScanResult;  // 007ce014
typedef struct MemcardSlotTable MemcardSlotTable;
static MemcardSlotTable* sSlotScanTable;  // 007ce020

/* Save-slot scan table: one valid flag per slot, then the 0x34-byte slot records. */
typedef struct MemcardSlotRecord
{
    u8 data[0x32];
    u16 checksum;           /* 0x32 */
} MemcardSlotRecord;

struct MemcardSlotTable
{
    u32 used[16];          /* 0x00. Slot occupancy: 1 when a save file exists (also stored after a checksum mismatch cleared its record), 0 when the file is missing; not an integrity flag */
    MemcardSlotRecord record[16];   /* 0x40 */
};

// FUN_0018f100
void H_Memcard_Init()
{
    sceDbcInit();
    sceMc2Init(0);

    sSocketParam.option = SCE_MC2_TYPE_PS2;
    sSocketParam.port = SCE_MC2_PORT_1;
    sSocketParam.slot = 0;

    sSocketNo = sceMc2CreateSocket(&sSocketParam, sAddr);
}

// FUN_0018f170
void H_Memcard_BeginSave(s32 slot, void* image, s32 size)
{
    sMemcardSeqMode = H_MEMCARD_SAVE_PROBE;
    sMemcardFileKind = H_MEMCARD_FILE_SAVE_DATA;
    sMemcardSlot = slot;
    sMemcardBuffer = image;
    sMemcardBufferSize = size;
    gMcOtherGameSaveMode = 0;
}

/* Pass through the poll status (-1 idle, 0 pending, 1 complete). Only on completion, set *succeeded for modes 5
 * and 6 to whether the signed result is nonnegative; in other modes set it to 1 only for zero and otherwise leave
 * it alone. Reduce negative results to their low 16 bits. */
// FUN_0018F190
s32 H_Memcard_PollCommand(s32* mode, u32* result, s32* succeeded)
{
    s32 status;

    /* Retail forwards incoming mode/result pointers in a0/a1 despite the empty call here. Idle (-1) writes
     * neither; pending (0) can publish mode; completion (1) publishes result and refreshes mode. succeeded is
     * handled by this caller and need not be written on every error path. */
    status = FUN_00514900();
    switch (status)
    {
        case -1:
            return -1;
        case 0:
            return 0;
        case 1:
            switch (*mode)
            {
                case 5:
                case 6:
                    if ((s32)*result < 0)
                    {
                        *succeeded = 0;
                        if ((s32)*result < 0)
                        {
                            *result &= 0xffff;
                        }
                    }
                    else
                    {
                        *succeeded = 1;
                    }
                    break;

                default:
                    if (*result == 0)
                    {
                        *succeeded = 1;
                    }
                    if ((s32)*result < 0)
                    {
                        *result &= 0xffff;
                    }
                    break;
            }

            return 1;
    }
    return status;
}

// FUN_0018f2a0
void H_Memcard_SetSeqMode9(void)
{
    sMemcardSeqMode = H_MEMCARD_SAVE_AFTER_OVERWRITE_ANSWER;
}

// FUN_0018f2b0
void H_Memcard_SetSeqMode4(void)
{
    sMemcardSeqMode = H_MEMCARD_SAVE_FORMAT;
}

// FUN_0018F2C0
s32 H_Memcard_StepSave(void)
{
    s32 command;
    u32 result;
    s32 succeeded;
    u32 fileSize;
    s32 size;
    u32 status;
    void* data;

    printf(" ### MemcardSeqMode = %d ###\n", sMemcardSeqMode);
    switch (sMemcardSeqMode)
    {
        case H_MEMCARD_SAVE_PROBE:
            command = 0;
            result = 0;
            if (H_Memcard_PollCommand(&command, &result, &succeeded) == -1)
            {
                FUN_005136f8(sSocketNo, (u32)sMemcardInfo);
                sMemcardSeqMode = H_MEMCARD_SAVE_CHECK_CARD;
            }
            break;
        case H_MEMCARD_SAVE_CHECK_CARD:
            if (H_Memcard_PollCommand(&command, &result, &succeeded) == 1)
            {
                if (succeeded == 0)
                {
                    switch (result)
                    {
                        case H_MEMCARD_IO_UNK_9003:
                            return H_MEMCARD_RESULT_IO_ERROR;
                        case 0x6f:
                            return H_MEMCARD_RESULT_CARD_INFO_OR_LOOKUP_ERROR;
                        case H_MEMCARD_IO_UNK_13:
                            return H_MEMCARD_RESULT_CARD_INFO_OR_LOOKUP_ERROR;
                        case H_MEMCARD_IO_UNK_9001:
                            return H_MEMCARD_RESULT_ERROR_NEG7;
                        case H_MEMCARD_IO_NOT_FORMATTED:
                            sMemcardSeqMode = H_MEMCARD_SAVE_AWAIT_FORMAT_ANSWER;
                            return H_MEMCARD_RESULT_ASK_FORMAT;
                        default:
                            printf(" ERROR = %d \n", result);
                            break;
                    }
                }
                if (*sMemcardInfo != 2)
                {
                    return H_MEMCARD_RESULT_NOT_PS2_CARD;
                }
                if (sMemcardInfo[1] == 0)
                {
                    sMemcardSeqMode = H_MEMCARD_SAVE_AWAIT_FORMAT_ANSWER;
                    return H_MEMCARD_RESULT_ASK_FORMAT;
                }
                if (gMcOtherGameSaveMode != 0)
                {
                    sprintf(sMemcardPath, "/BASLUS-21569Save%d/BASLUS-21569Save%d", sMemcardSlot, sMemcardSlot);
                }
                else if (datGetScenarioMode() != 0)
                {
                    sprintf(sMemcardPath, "/BASLUS-21621SaveG%d/BASLUS-21621SaveG%d", sMemcardSlot, sMemcardSlot);
                }
                else
                {
                    sprintf(sMemcardPath, "/BASLUS-21621Save%d/BASLUS-21621Save%d", sMemcardSlot, sMemcardSlot);
                }
                status = FUN_005137b8(sSocketNo, sMemcardPath, sMemcardFileInfo);
                if (status != 0)
                {
                    printf(" ERROR = %d \n", status);
                }
                sMemcardSeqMode = H_MEMCARD_SAVE_AWAIT_SEARCH;
            }
            break;
        case H_MEMCARD_SAVE_AWAIT_FORMAT_ANSWER:
            switch (H_Memcard_PollCommand(&command, &result, &succeeded))
            {
                case 1:
                    if (succeeded == 0 && result != H_MEMCARD_IO_NOT_FORMATTED)
                    {
                        switch (result)
                        {
                            case H_MEMCARD_IO_UNK_9003:
                                return H_MEMCARD_RESULT_IO_ERROR;
                            case 0x6f:
                                return H_MEMCARD_RESULT_IO_ERROR;
                            case H_MEMCARD_IO_UNK_13:
                                return H_MEMCARD_RESULT_IO_ERROR;
                            case H_MEMCARD_IO_UNK_9001:
                                return H_MEMCARD_RESULT_IO_ERROR;
                        }
                    }
                    break;
                case -1:
                    FUN_005136f8(sSocketNo, (u32)sMemcardInfo);
                    break;
            }
            return H_MEMCARD_RESULT_ASK_FORMAT;
        case H_MEMCARD_SAVE_FORMAT:
            switch (H_Memcard_PollCommand(&command, &result, &succeeded))
            {
                case 1:
                    if (result == 0 && result != H_MEMCARD_IO_NOT_FORMATTED)
                    {
                        switch (result)
                        {
                            case H_MEMCARD_IO_UNK_9003:
                            case 0x6f:
                            case H_MEMCARD_IO_UNK_13:
                            case H_MEMCARD_IO_UNK_9001:
                                return H_MEMCARD_RESULT_IO_ERROR;
                        }
                    }
                    break;
                case -1:
                    FUN_00513598(sSocketNo);
                    sMemcardSeqMode = H_MEMCARD_SAVE_AWAIT_FORMAT;
                    break;
            }
            break;
        case H_MEMCARD_SAVE_AWAIT_FORMAT:
            switch (H_Memcard_PollCommand(&command, &result, &succeeded))
            {
                case 1:
                    if (succeeded != 0)
                    {
                        sMemcardSeqMode = H_MEMCARD_SAVE_MAKE_FOLDER;
                        return H_MEMCARD_RESULT_FORMAT_DONE;
                    }
                    return H_MEMCARD_RESULT_IO_ERROR;
                case -1:
                    sMemcardSeqMode = H_MEMCARD_SAVE_MAKE_FOLDER;
                    break;
            }
            break;
        case H_MEMCARD_SAVE_AWAIT_SEARCH:
            if (H_Memcard_PollCommand(&command, &result, &succeeded) == 1)
            {
                if (succeeded == 0)
                {
                    switch (result)
                    {
                        case H_MEMCARD_IO_UNK_9003:
                            return H_MEMCARD_RESULT_CARD_INFO_OR_LOOKUP_ERROR;
                        case 0x6f:
                            return H_MEMCARD_RESULT_CARD_INFO_OR_LOOKUP_ERROR;
                        case H_MEMCARD_IO_UNK_16:
                            return H_MEMCARD_RESULT_CARD_INFO_OR_LOOKUP_ERROR;
                        case H_MEMCARD_IO_UNK_13:
                            return H_MEMCARD_RESULT_CARD_INFO_OR_LOOKUP_ERROR;
                        case H_MEMCARD_IO_NOT_FOUND:
                            sMemcardSeqMode = H_MEMCARD_SAVE_MAKE_FOLDER;
                            break;
                        default:
                            printf("error = %d\n", result);
                            sMemcardSeqMode = H_MEMCARD_SAVE_MAKE_FOLDER;
                            return H_MEMCARD_RESULT_ERROR_NEG7;
                    }
                }
                else
                {
                    sMemcardSeqMode = H_MEMCARD_SAVE_AWAIT_OVERWRITE_ANSWER;
                    return H_MEMCARD_RESULT_ASK_OVERWRITE;
                }
            }
            break;
        case H_MEMCARD_SAVE_AWAIT_OVERWRITE_ANSWER:
            switch (H_Memcard_PollCommand(&command, &result, &succeeded))
            {
                case 1:
                    if (succeeded == 0)
                    {
                        switch (result)
                        {
                            case H_MEMCARD_IO_UNK_9003:
                                return H_MEMCARD_RESULT_IO_ERROR;
                            case 0x6f:
                                return H_MEMCARD_RESULT_IO_ERROR;
                            case H_MEMCARD_IO_UNK_13:
                                return H_MEMCARD_RESULT_IO_ERROR;
                            case H_MEMCARD_IO_UNK_9001:
                                return H_MEMCARD_RESULT_IO_ERROR;
                            case H_MEMCARD_IO_NOT_FORMATTED:
                                return H_MEMCARD_RESULT_IO_ERROR;
                        }
                    }
                    break;
                case -1:
                    FUN_005136f8(sSocketNo, (u32)sMemcardInfo);
                    break;
            }
            return H_MEMCARD_RESULT_ASK_OVERWRITE;
        case H_MEMCARD_SAVE_AFTER_OVERWRITE_ANSWER:
            switch (H_Memcard_PollCommand(&command, &result, &succeeded))
            {
                case 1:
                    if (succeeded != 0)
                    {
                        sMemcardSeqMode = H_MEMCARD_SAVE_MAKE_FOLDER;
                        break;
                    }
                    switch (result)
                    {
                        case H_MEMCARD_IO_UNK_9003:
                            return H_MEMCARD_RESULT_IO_ERROR;
                        case 0x6f:
                            return H_MEMCARD_RESULT_IO_ERROR;
                        case H_MEMCARD_IO_UNK_13:
                            return H_MEMCARD_RESULT_IO_ERROR;
                        case H_MEMCARD_IO_UNK_9001:
                            return H_MEMCARD_RESULT_IO_ERROR;
                        case H_MEMCARD_IO_NOT_FORMATTED:
                            return H_MEMCARD_RESULT_IO_ERROR;
                    }
                    break;
                case -1:
                    sMemcardSeqMode = H_MEMCARD_SAVE_MAKE_FOLDER;
                    break;
            }
            break;
        case H_MEMCARD_SAVE_MAKE_FOLDER:
            if (gMcOtherGameSaveMode != 0)
            {
                sprintf(sMemcardPath, "/BASLUS-21569Save%d", sMemcardSlot);
            }
            else if (datGetScenarioMode() != 0)
            {
                if (datGetFlag(FLG_MC_ALT_SAVE_ID) == 0)
                {
                    sprintf(sMemcardPath, "/BASLUS-21621SaveG%d", sMemcardSlot);
                }
                else
                {
                    sprintf(sMemcardPath, "/BASLUS-99999Save%d", sMemcardSlot);
                }
            }
            else if (datGetFlag(FLG_MC_ALT_SAVE_ID) == 0)
            {
                sprintf(sMemcardPath, "/BASLUS-21621Save%d", sMemcardSlot);
            }
            else
            {
                sprintf(sMemcardPath, "/BASLUS-99998Save%d", sMemcardSlot);
            }
            printf("### MKDIR = %d ###\n", FUN_005140f8(sSocketNo, sMemcardPath));
            sMemcardSeqMode = H_MEMCARD_SAVE_AWAIT_MAKE_FOLDER;
            return H_MEMCARD_RESULT_CREATING_FOLDER;
        case H_MEMCARD_SAVE_AWAIT_MAKE_FOLDER:
            if (H_Memcard_PollCommand(&command, &result, &succeeded) == 1)
            {
                if (succeeded != 0)
                {
                    sMemcardSeqMode = H_MEMCARD_SAVE_CREATE_FILE;
                    break;
                }
                switch (result)
                {
                    case H_MEMCARD_IO_ALREADY_EXISTS:
                        sMemcardSeqMode = H_MEMCARD_SAVE_CREATE_FILE;
                        break;
                    case H_MEMCARD_IO_NO_SPACE:
                        return H_MEMCARD_RESULT_NO_SPACE;
                    default:
                        return H_MEMCARD_RESULT_IO_ERROR;
                }
            }
            break;
        case H_MEMCARD_SAVE_CREATE_FILE:
            switch (sMemcardFileKind)
            {
                case H_MEMCARD_FILE_SAVE_DATA:
                    if (gMcOtherGameSaveMode != 0)
                    {
                        sprintf(sMemcardPath, "/BASLUS-21569Save%d/BASLUS-21569Save%d", sMemcardSlot, sMemcardSlot);
                    }
                    else if (datGetScenarioMode() != 0)
                    {
                        if (datGetFlag(FLG_MC_ALT_SAVE_ID) == 0)
                        {
                            sprintf(sMemcardPath, "/BASLUS-21621SaveG%d/BASLUS-21621SaveG%d", sMemcardSlot, sMemcardSlot);
                        }
                        else
                        {
                            sprintf(sMemcardPath, "/BASLUS-99999Save%d/BASLUS-99999Save%d", sMemcardSlot, sMemcardSlot);
                        }
                    }
                    else if (datGetFlag(FLG_MC_ALT_SAVE_ID) == 0)
                    {
                        sprintf(sMemcardPath, "/BASLUS-21621Save%d/BASLUS-21621Save%d", sMemcardSlot, sMemcardSlot);
                    }
                    else
                    {
                        sprintf(sMemcardPath, "/BASLUS-99998Save%d/BASLUS-99998Save%d", sMemcardSlot, sMemcardSlot);
                    }
                    break;
                case H_MEMCARD_FILE_ICON:
                    if (gMcOtherGameSaveMode != 0)
                    {
                        sprintf(sMemcardPath, "/BASLUS-21569Save%d/icon.ico", sMemcardSlot);
                    }
                    else if (datGetScenarioMode() != 0)
                    {
                        if (datGetFlag(FLG_MC_ALT_SAVE_ID) == 0)
                        {
                            sprintf(sMemcardPath, "/BASLUS-21621SaveG%d/icon.ico", sMemcardSlot);
                        }
                        else
                        {
                            sprintf(sMemcardPath, "/BASLUS-99999Save%d/icon.ico", sMemcardSlot);
                        }
                    }
                    else if (datGetFlag(FLG_MC_ALT_SAVE_ID) == 0)
                    {
                        sprintf(sMemcardPath, "/BASLUS-21621Save%d/icon.ico", sMemcardSlot);
                    }
                    else
                    {
                        sprintf(sMemcardPath, "/BASLUS-99998Save%d/icon.ico", sMemcardSlot);
                    }
                    break;
                case H_MEMCARD_FILE_ICON_SYS:
                    if (gMcOtherGameSaveMode != 0)
                    {
                        sprintf(sMemcardPath, "/BASLUS-21569Save%d/icon.sys", sMemcardSlot);
                    }
                    else if (datGetScenarioMode() != 0)
                    {
                        if (datGetFlag(FLG_MC_ALT_SAVE_ID) == 0)
                        {
                            sprintf(sMemcardPath, "/BASLUS-21621SaveG%d/icon.sys", sMemcardSlot);
                        }
                        else
                        {
                            sprintf(sMemcardPath, "/BASLUS-99999Save%d/icon.sys", sMemcardSlot);
                        }
                    }
                    else if (datGetFlag(FLG_MC_ALT_SAVE_ID) == 0)
                    {
                        sprintf(sMemcardPath, "/BASLUS-21621Save%d/icon.sys", sMemcardSlot);
                    }
                    else
                    {
                        sprintf(sMemcardPath, "/BASLUS-99998Save%d/icon.sys", sMemcardSlot);
                    }
                    break;
            }
            FUN_00513de8(sSocketNo, sMemcardPath);
            sMemcardSeqMode = H_MEMCARD_SAVE_AWAIT_CREATE;
            break;
        case H_MEMCARD_SAVE_AWAIT_CREATE:
            if (H_Memcard_PollCommand(&command, &result, &succeeded) == 1)
            {
                if (succeeded != 0)
                {
                    sMemcardSeqMode = H_MEMCARD_SAVE_WRITE_FILE;
                    break;
                }
                switch (result)
                {
                    case H_MEMCARD_IO_ALREADY_EXISTS:
                        sMemcardSeqMode = H_MEMCARD_SAVE_WRITE_FILE;
                        break;
                    case H_MEMCARD_IO_NO_SPACE:
                        return H_MEMCARD_RESULT_NO_SPACE;
                    default:
                        return H_MEMCARD_RESULT_IO_ERROR;
                }
            }
            break;
        /* SAVE_DATA writes from offset 0. Other-game mode takes priority (21569). Otherwise slot 0 uses
         * 21621Save0 / 21621SaveG0, alternate IDs 99998 / 99999 (Journey / Answer). A successful write
         * advances to the icon files. */
        case H_MEMCARD_SAVE_WRITE_FILE:
            switch (sMemcardFileKind)
            {
                case H_MEMCARD_FILE_SAVE_DATA:
                    if (gMcOtherGameSaveMode != 0)
                    {
                        sprintf(sMemcardPath, "/BASLUS-21569Save%d/BASLUS-21569Save%d", sMemcardSlot, sMemcardSlot);
                    }
                    else if (datGetScenarioMode() != 0)
                    {
                        if (datGetFlag(FLG_MC_ALT_SAVE_ID) == 0)
                        {
                            sprintf(sMemcardPath, "/BASLUS-21621SaveG%d/BASLUS-21621SaveG%d", sMemcardSlot, sMemcardSlot);
                        }
                        else
                        {
                            sprintf(sMemcardPath, "/BASLUS-99999Save%d/BASLUS-99999Save%d", sMemcardSlot, sMemcardSlot);
                        }
                    }
                    else if (datGetFlag(FLG_MC_ALT_SAVE_ID) == 0)
                    {
                        sprintf(sMemcardPath, "/BASLUS-21621Save%d/BASLUS-21621Save%d", sMemcardSlot, sMemcardSlot);
                    }
                    else
                    {
                        sprintf(sMemcardPath, "/BASLUS-99998Save%d/BASLUS-99998Save%d", sMemcardSlot, sMemcardSlot);
                    }
                    FUN_00513cc8(sSocketNo, sMemcardPath, sMemcardBuffer, 0, sMemcardBufferSize);
                    break;
                case H_MEMCARD_FILE_ICON:
                    if (gMcOtherGameSaveMode != 0)
                    {
                        sprintf(sMemcardPath, "/BASLUS-21569Save%d/icon.ico", sMemcardSlot);
                    }
                    else if (datGetScenarioMode() != 0)
                    {
                        if (datGetFlag(FLG_MC_ALT_SAVE_ID) == 0)
                        {
                            sprintf(sMemcardPath, "/BASLUS-21621SaveG%d/icon.ico", sMemcardSlot);
                        }
                        else
                        {
                            sprintf(sMemcardPath, "/BASLUS-99999Save%d/icon.ico", sMemcardSlot);
                        }
                    }
                    else if (datGetFlag(FLG_MC_ALT_SAVE_ID) == 0)
                    {
                        sprintf(sMemcardPath, "/BASLUS-21621Save%d/icon.ico", sMemcardSlot);
                    }
                    else
                    {
                        sprintf(sMemcardPath, "/BASLUS-99998Save%d/icon.ico", sMemcardSlot);
                    }
                    data = H_Cdvd_CacheFindFile("camp/icon.ico", &fileSize);
                    size = fileSize; /* measured: H_Memcard_StepSave nd 5 -> 0; retail loads the size into $t0 straight after the cache lookup */
                    FUN_00513cc8(sSocketNo, sMemcardPath, data, 0, size);
                    break;
                case H_MEMCARD_FILE_ICON_SYS:
                    if (gMcOtherGameSaveMode != 0)
                    {
                        sprintf(sMemcardPath, "/BASLUS-21569Save%d/icon.sys", sMemcardSlot);
                    }
                    else if (datGetScenarioMode() != 0)
                    {
                        if (datGetFlag(FLG_MC_ALT_SAVE_ID) == 0)
                        {
                            sprintf(sMemcardPath, "/BASLUS-21621SaveG%d/icon.sys", sMemcardSlot);
                        }
                        else
                        {
                            sprintf(sMemcardPath, "/BASLUS-99999Save%d/icon.sys", sMemcardSlot);
                        }
                    }
                    else if (datGetFlag(FLG_MC_ALT_SAVE_ID) == 0)
                    {
                        sprintf(sMemcardPath, "/BASLUS-21621Save%d/icon.sys", sMemcardSlot);
                    }
                    else
                    {
                        sprintf(sMemcardPath, "/BASLUS-99998Save%d/icon.sys", sMemcardSlot);
                    }
                    memset(&gMemcardIconSys, 0, sizeof(gMemcardIconSys));
                    strcpy(gMemcardIconSys.head, "PS2D");
                    if (datGetScenarioMode() == 0)
                    {
                        if (sMemcardSlot >= 0 && sMemcardSlot < 0x10)
                        {
                            strcpy(gMemcardIconSys.title, "\201@\201@\202o\202R\202e\202d\202r\201|\201@\202i\202n\202t\202q\202m\202d\202x\201i");
                            strcat(gMemcardIconSys.title, sMemcardSlotLabels[sMemcardSlot]);
                        }
                    }
                    else
                    {
                        if (sMemcardSlot >= 0 && sMemcardSlot < 0x10)
                        {
                            strcpy(gMemcardIconSys.title, "\201@\201@\202o\202R\202e\202d\202r\201|\201@\202`\202m\202r\202v\202d\202q\201i");
                            strcat(gMemcardIconSys.title, sMemcardSlotLabels[sMemcardSlot]);
                        }
                    }
                    gMemcardIconSys.lineBreak = 0x12;
                    gMemcardIconSys.transparency = 0x60;
                    memcpy(gMemcardIconSys.bgColor, sMemcardIconBgColor, sizeof(gMemcardIconSys.bgColor));
                    memcpy(gMemcardIconSys.lightDir, sMemcardIconLightDir, sizeof(gMemcardIconSys.lightDir));
                    memcpy(gMemcardIconSys.lightColor, sMemcardIconLightColor, sizeof(gMemcardIconSys.lightColor));
                    memcpy(gMemcardIconSys.ambient, sMemcardIconAmbient, sizeof(gMemcardIconSys.ambient));
                    strcpy(gMemcardIconSys.view, sMemcardIconFiles[0]);
                    strcpy(gMemcardIconSys.copy, sMemcardIconFiles[1]);
                    strcpy(gMemcardIconSys.del, sMemcardIconFiles[2]);
                    FUN_00513cc8(sSocketNo, sMemcardPath, &gMemcardIconSys, 0, sizeof(gMemcardIconSys));
                    break;
            }
            sMemcardSeqMode = H_MEMCARD_SAVE_AWAIT_WRITE;
            break;
        case H_MEMCARD_SAVE_AWAIT_WRITE:
            if (H_Memcard_PollCommand(&command, &result, &succeeded) == 1)
            {
                if (succeeded != 0)
                {
                    if (sMemcardFileKind == H_MEMCARD_FILE_ICON_SYS)
                    {
                        return H_MEMCARD_RESULT_DONE;
                    }
                    sMemcardFileKind = sMemcardFileKind + 1;
                    sMemcardSeqMode = H_MEMCARD_SAVE_CREATE_FILE;
                    break;
                }
                switch (result)
                {
                    case H_MEMCARD_IO_ALREADY_EXISTS:
                        sMemcardSeqMode = H_MEMCARD_SAVE_WRITE_FILE;
                        break;
                    case H_MEMCARD_IO_NO_SPACE:
                        return H_MEMCARD_RESULT_NO_SPACE;
                    default:
                        return H_MEMCARD_RESULT_IO_ERROR;
                }
            }
            break;
    }
    return H_MEMCARD_RESULT_BUSY;
}

// FUN_00190580
void H_Memcard_SetAbort(void)
{
    sMemcardAbort = 1;
}

// Poll cancellation or error status for a transaction.
// FUN_00190590
s32 H_Memcard_CheckCard(void)
{
    s32 status;
    s32 cardMode;
    u32 cardCode;
    s32 cardError;

    if (sMemcardAbort != 0)
    {
        status = H_Memcard_PollCommand(&cardMode, &cardCode, &cardError);
        if (status == -1)
        {
            sMemcardAbort = 0;
            FUN_005136f8(sSocketNo, (u32)sMemcardInfo);
        }
    }
    else
    {
        status = H_Memcard_PollCommand(&cardMode, &cardCode, &cardError);
        if (status == 1)
        {
            FUN_005136f8(sSocketNo, (u32)sMemcardInfo);
            if (cardError == 0)
            {
                switch (cardCode)
                {
                    case H_MEMCARD_IO_UNK_9003:
                        return 3;
                    case 0x6f:
                        return H_MEMCARD_RESULT_CARD_INFO_OR_LOOKUP_ERROR;
                    case H_MEMCARD_IO_UNK_13:
                        return H_MEMCARD_RESULT_CARD_INFO_OR_LOOKUP_ERROR;
                    case H_MEMCARD_IO_UNK_9001:
                        return H_MEMCARD_RESULT_ERROR_NEG4;
                    case H_MEMCARD_IO_NOT_FORMATTED:
                        return H_MEMCARD_RESULT_UNFORMATTED;
                }
            }
            if (*sMemcardInfo != 2)
            {
                return H_MEMCARD_RESULT_NOT_PS2_CARD;
            }
            if (sMemcardInfo[1] == 0)
            {
                return H_MEMCARD_RESULT_UNFORMATTED;
            }
        }
    }
    return H_MEMCARD_RESULT_BUSY;
}
// FUN_00190700
void H_Memcard_BeginLoad(s32 slot, void* image, s32* sizeOut)
{
    sMemcardSeqMode = 0;
    sMemcardFileKind = 0;
    sMemcardSlot = slot;
    sMemcardBuffer = image;
    sMemcardResult = sizeOut;
}

/* Poll the load started by H_Memcard_BeginLoad: check the card, find the slot file and read into the supplied
 * buffer. Return 0 while busy, a negative code for recognized errors or 100 when done. Only a successful read
 * stores the byte count; an unlisted read error also reaches 100. */
// FUN_00190720
s32 H_Memcard_StepLoad(void)
{
    s32 command;
    u32 result;
    s32 succeeded;

    printf(" ### MemcardSeqMode = %d ###\n", sMemcardSeqMode);
    switch (sMemcardSeqMode)
    {
        case 0:
            command = 0;
            result = 0;
            if (H_Memcard_PollCommand(&command, &result, &succeeded) == -1)
            {
                FUN_005136f8(sSocketNo, (u32)sMemcardInfo);
                sMemcardSeqMode = 1;
            }
            break;
        case 1:
            if (H_Memcard_PollCommand(&command, &result, &succeeded) == 1)
            {
                if (succeeded == 0)
                {
                    switch (result)
                    {
                        case H_MEMCARD_IO_UNK_9003:
                            return H_MEMCARD_RESULT_IO_ERROR;
                        case 0x6f:
                            return H_MEMCARD_RESULT_CARD_INFO_OR_LOOKUP_ERROR;
                        case H_MEMCARD_IO_UNK_13:
                            return H_MEMCARD_RESULT_CARD_INFO_OR_LOOKUP_ERROR;
                        case H_MEMCARD_IO_UNK_9001:
                            return H_MEMCARD_RESULT_ERROR_NEG4;
                        case H_MEMCARD_IO_NOT_FORMATTED:
                            return H_MEMCARD_RESULT_UNFORMATTED;
                    }
                }
                if (*sMemcardInfo != 2)
                {
                    return H_MEMCARD_RESULT_NOT_PS2_CARD;
                }
                if (sMemcardInfo[1] == 0)
                {
                    return H_MEMCARD_RESULT_UNFORMATTED;
                }
                if (gMcOtherGameSaveMode != 0)
                {
                    sprintf(sMemcardPath, "/BASLUS-21569Save%d/BASLUS-21569Save%d", sMemcardSlot, sMemcardSlot);
                }
                else
                {
                    if (datGetScenarioMode() != 0)
                    {
                        if (datGetFlag(FLG_MC_ALT_SAVE_ID) == 0)
                        {
                            sprintf(sMemcardPath, "/BASLUS-21621SaveG%d/BASLUS-21621SaveG%d", sMemcardSlot, sMemcardSlot);
                        }
                        else
                        {
                            sprintf(sMemcardPath, "/BASLUS-99999Save%d/BASLUS-99999Save%d", sMemcardSlot, sMemcardSlot);
                        }
                    }
                    else
                    {
                        if (datGetFlag(FLG_MC_ALT_SAVE_ID) == 0)
                        {
                            sprintf(sMemcardPath, "/BASLUS-21621Save%d/BASLUS-21621Save%d", sMemcardSlot, sMemcardSlot);
                        }
                        else
                        {
                            sprintf(sMemcardPath, "/BASLUS-99998Save%d/BASLUS-99998Save%d", sMemcardSlot, sMemcardSlot);
                        }
                    }
                }
                FUN_005137b8(sSocketNo, sMemcardPath, sMemcardFileInfo);
                sMemcardSeqMode = 2;
            }
            break;
        case H_MEMCARD_SLOT_SUBMIT_FILE_COMMAND:
            if (H_Memcard_PollCommand(&command, &result, &succeeded) == 1)
            {
                if (succeeded == 0)
                {
                    switch (result)
                    {
                        case 0x6f:
                            return H_MEMCARD_RESULT_CARD_INFO_OR_LOOKUP_ERROR;
                        case H_MEMCARD_IO_UNK_16:
                            return H_MEMCARD_RESULT_CARD_INFO_OR_LOOKUP_ERROR;
                        case H_MEMCARD_IO_NOT_FOUND:
                            return H_MEMCARD_RESULT_FILE_NOT_FOUND;
                        case H_MEMCARD_IO_UNK_13:
                            return H_MEMCARD_RESULT_CARD_INFO_OR_LOOKUP_ERROR;
                    }
                }
                if (gMcOtherGameSaveMode != 0)
                {
                    sprintf(sMemcardPath, "/BASLUS-21569Save%d/BASLUS-21569Save%d", sMemcardSlot, sMemcardSlot);
                }
                else
                {
                    if (datGetScenarioMode() != 0)
                    {
                        if (datGetFlag(FLG_MC_ALT_SAVE_ID) == 0)
                        {
                            sprintf(sMemcardPath, "/BASLUS-21621SaveG%d/BASLUS-21621SaveG%d", sMemcardSlot, sMemcardSlot);
                        }
                        else
                        {
                            sprintf(sMemcardPath, "/BASLUS-99999Save%d/BASLUS-99999Save%d", sMemcardSlot, sMemcardSlot);
                        }
                    }
                    else
                    {
                        if (datGetFlag(FLG_MC_ALT_SAVE_ID) == 0)
                        {
                            sprintf(sMemcardPath, "/BASLUS-21621Save%d/BASLUS-21621Save%d", sMemcardSlot, sMemcardSlot);
                        }
                        else
                        {
                            sprintf(sMemcardPath, "/BASLUS-99998Save%d/BASLUS-99998Save%d", sMemcardSlot, sMemcardSlot);
                        }
                    }
                }
                /* Retail lookup writes the length at destination +0x10 (0x846c80 to 0x846c90), modeled here
                 * as another static. This read request does not check it against the normal caller buffer
                 * capacity of 0x20000. */
                FUN_00513968(sSocketNo, sMemcardPath, sMemcardBuffer, 0, sMemcardEntryInfo[0]);
                sMemcardSeqMode = 3;
            }
            break;
        case H_MEMCARD_SLOT_POLL_FILE_COMMAND:
            if (H_Memcard_PollCommand(&command, &result, &succeeded) == 1)
            {
                if (succeeded != 0)
                {
                    *sMemcardResult = result;
                }
                else
                {
                    switch (result)
                    {
                        case 0x6f:
                            return H_MEMCARD_RESULT_IO_ERROR;
                        case H_MEMCARD_IO_UNK_16:
                            return H_MEMCARD_RESULT_IO_ERROR;
                        case H_MEMCARD_IO_ACCESS_DENIED:
                            return H_MEMCARD_RESULT_IO_ERROR;
                        case H_MEMCARD_IO_NOT_FOUND:
                            return H_MEMCARD_RESULT_IO_ERROR;
                        case H_MEMCARD_IO_UNK_13:
                            return H_MEMCARD_RESULT_IO_ERROR;
                    }
                }
                printf("MEMCARD READ SIZE = %d\n", result);
                return H_MEMCARD_RESULT_DONE;
            }
            break;
    }
    return H_MEMCARD_RESULT_BUSY;
}

// FUN_00190cb0
void H_Memcard_BeginSlotScan(u32* slotTable)
{
    sMemcardSeqMode = 0;
    sSlotScanTable = (MemcardSlotTable*)slotTable;
    sMemcardFileKind = 0;
    sMemcardSlot = 0;
}

/* Steps the slot scan: for each of the 16 slots reads the first 0x38 bytes of its save file, keeps the 0x34-byte slot
 * record, clears it when its byte-sum checksum is wrong and marks the slot valid; returns 100 after the last slot. */
// FUN_00190cd0
s32 H_Memcard_StepSlotScan(void)
{
    s32 command;
    s32 result;
    s32 succeeded;
    u32 checksum;
    u32 i;
    MemcardSlotRecord* record;

    switch (sMemcardSeqMode)
    {
        case 0:
            if (H_Memcard_PollCommand(&command, (u32*)&result, &succeeded) == -1)
            {
                printf(" i = %d\n", FUN_005136f8(sSocketNo, (u32)sMemcardInfo));
                sMemcardSeqMode = 1;
            }
            break;
        case 1:
            if (H_Memcard_PollCommand(&command, (u32*)&result, &succeeded) != 1)
            {
                break;
            }
            if (succeeded == 0)
            {
                switch (result)
                {
                    case H_MEMCARD_IO_UNK_9003:
                        break;
                    case 0x6f:
                        return H_MEMCARD_RESULT_CARD_INFO_OR_LOOKUP_ERROR;
                    case H_MEMCARD_IO_UNK_13:
                        return H_MEMCARD_RESULT_CARD_INFO_OR_LOOKUP_ERROR;
                    case H_MEMCARD_IO_UNK_9001:
                        return H_MEMCARD_RESULT_ERROR_NEG4;
                    case H_MEMCARD_IO_NOT_FORMATTED:
                        return H_MEMCARD_RESULT_UNFORMATTED;
                }
            }
            if (*sMemcardInfo != 2)
            {
                return H_MEMCARD_RESULT_NOT_PS2_CARD;
            }
            if (sMemcardInfo[1] == 0)
            {
                return H_MEMCARD_RESULT_UNFORMATTED;
            }
            sMemcardSeqMode = 2;
            break;
        case H_MEMCARD_SLOT_SUBMIT_FILE_COMMAND:
            sMemcardBuffer = MEMCARD_ALLOC(0x38, 0x40000);
            if (gMcOtherGameSaveMode != 0)
            {
                sprintf(sMemcardPath, "/BASLUS-21569Save%d/BASLUS-21569Save%d", sMemcardSlot, sMemcardSlot);
            }
            else
            {
                if (datGetScenarioMode() != 0)
                {
                    if (datGetFlag(FLG_MC_ALT_SAVE_ID) == 0)
                    {
                        sprintf(sMemcardPath, "/BASLUS-21621SaveG%d/BASLUS-21621SaveG%d", sMemcardSlot, sMemcardSlot);
                    }
                    else
                    {
                        sprintf(sMemcardPath, "/BASLUS-99999Save%d/BASLUS-99999Save%d", sMemcardSlot, sMemcardSlot);
                    }
                }
                else
                {
                    if (datGetFlag(FLG_MC_ALT_SAVE_ID) == 0)
                    {
                        sprintf(sMemcardPath, "/BASLUS-21621Save%d/BASLUS-21621Save%d", sMemcardSlot, sMemcardSlot);
                    }
                    else
                    {
                        sprintf(sMemcardPath, "/BASLUS-99998Save%d/BASLUS-99998Save%d", sMemcardSlot, sMemcardSlot);
                    }
                }
            }
            FUN_00513968(sSocketNo, sMemcardPath, sMemcardBuffer, 0, 0x38);
            printf("file = %s  size = %d\n", sMemcardPath, 0x38);
            sMemcardSeqMode = 3;
            break;
        case H_MEMCARD_SLOT_POLL_FILE_COMMAND:
            if (H_Memcard_PollCommand(&command, (u32*)&result, &succeeded) != 1)
            {
                break;
            }
            printf("rslt = %d \n", result);
            if (succeeded == 0)
            {
                switch (result)
                {
                    case 0x6f:
                        MEMCARD_FREE(sMemcardBuffer);
                        return H_MEMCARD_RESULT_IO_ERROR;
                    case H_MEMCARD_IO_UNK_16:
                        MEMCARD_FREE(sMemcardBuffer);
                        return H_MEMCARD_RESULT_IO_ERROR;
                    case H_MEMCARD_IO_ACCESS_DENIED:
                        MEMCARD_FREE(sMemcardBuffer);
                        return H_MEMCARD_RESULT_IO_ERROR;
                    case H_MEMCARD_IO_NOT_FOUND:
                        MEMCARD_FREE(sMemcardBuffer);
                        sSlotScanTable->used[sMemcardSlot] = 0;
                        break;
                    case H_MEMCARD_IO_UNK_13:
                        MEMCARD_FREE(sMemcardBuffer);
                        return H_MEMCARD_RESULT_IO_ERROR;
                }
            }
            else
            {
                memcpy(&sSlotScanTable->record[sMemcardSlot],
                             (u8*)sMemcardBuffer + 4, 0x34);
                MEMCARD_FREE(sMemcardBuffer);
                if (result >= 0)
                {
                    record = &sSlotScanTable->record[sMemcardSlot];
                    checksum = 0;
                    for (i = 0; i < 0x32; i++)
                    {
                        checksum = (u16)((checksum + record->data[i]) & 0xff);
                    }
                    if (record->checksum != (checksum & 0xff))
                    {
                        memset(record, 0, 0x34);
                    }
                    sSlotScanTable->used[sMemcardSlot] = 1;
                }
                else
                {
                    sSlotScanTable->used[sMemcardSlot] = 0;
                }
            }
            sMemcardSlot++;
            if (sMemcardSlot == 0x10)
            {
                return H_MEMCARD_RESULT_DONE;
            }
            sMemcardSeqMode = 2;
            break;
    }
    return H_MEMCARD_RESULT_BUSY;
}

// FUN_00191240
void H_Memcard_Reset(void)
{
    sMemcardSeqMode = 0;
    sMemcardFileKind = 0;
    sMemcardSlot = 0;
}

/* Set gMcAllowBootCheckShortcuts on entry. Return 0 while busy, 100 on probe code 0x2f or if a type-2 card has at least 78 KB
 * free and the flag remains set. Otherwise scan that card for a save (SaveG then Save, or the other game's path
 * twice), returning 100 on a match. Errors including insufficient space with no match are negative. */
// FUN_00191260
s32 H_Memcard_StepBootAreaCheck(void)
{
    s32 command;
    u32 result;
    s32 succeeded;

    printf(" ### ChkMemcardAreaSeq = %d ###\n", sMemcardSeqMode);
    switch (sMemcardSeqMode)
    {
        case 0:
            sSlotScanResult = -1;
            gMcAllowBootCheckShortcuts = 1;
            command = 0;
            result = 0;
            sSlotScanMode = 0;
            if (H_Memcard_PollCommand(&command, &result, &succeeded) == -1)
            {
                FUN_005136f8(sSocketNo, (u32)sMemcardInfo);
                sMemcardSeqMode = 1;
            }
            break;
        case 1:
            if (H_Memcard_PollCommand(&command, &result, &succeeded) == 1)
            {
                if (succeeded == 0)
                {
                    switch (result)
                    {
                        case 0x6f:
                            return H_MEMCARD_RESULT_CARD_INFO_OR_LOOKUP_ERROR;
                        case H_MEMCARD_IO_UNK_13:
                            return H_MEMCARD_RESULT_CARD_INFO_OR_LOOKUP_ERROR;
                        case H_MEMCARD_IO_UNK_9003:
                            FUN_005136f8(sSocketNo, (u32)sMemcardInfo);
                            break;
                        case H_MEMCARD_IO_UNK_9001:
                            return H_MEMCARD_RESULT_ERROR_NEG4;
                        case H_MEMCARD_IO_NOT_FORMATTED:
                            return H_MEMCARD_RESULT_DONE;
                        default:
                            return H_MEMCARD_RESULT_ERROR_NEG9;
                    }
                }
                else
                {
                    if (*sMemcardInfo == 2)
                    {
                        if (sMemcardInfo[2] >= H_MEMCARD_REQUIRED_FREE_KB)
                        {
                            if (gMcAllowBootCheckShortcuts != 0)
                            {
                                return H_MEMCARD_RESULT_DONE;
                            }
                            sSlotScanResult = 100;
                            sMemcardSeqMode = 2;
                        }
                        else
                        {
                            sMemcardSeqMode = 2;
                        }
                    }
                    else
                    {
                        return H_MEMCARD_RESULT_NOT_PS2_CARD;
                    }
                }
            }
            break;
        case H_MEMCARD_SLOT_SUBMIT_FILE_COMMAND:
            if (H_Memcard_PollCommand(&command, &result, &succeeded) == -1)
            {
                if (gMcOtherGameSaveMode != 0)
                {
                    sprintf(sMemcardPath, "/BASLUS-21569Save%d/BASLUS-21569Save%d", sMemcardSlot, sMemcardSlot);
                }
                else
                {
                    if (sSlotScanMode == 0)
                    {
                        sprintf(sMemcardPath, "/BASLUS-21621SaveG%d/BASLUS-21621SaveG%d", sMemcardSlot, sMemcardSlot);
                    }
                    else
                    {
                        sprintf(sMemcardPath, "/BASLUS-21621Save%d/BASLUS-21621Save%d", sMemcardSlot, sMemcardSlot);
                    }
                }
                FUN_005137b8(sSocketNo, sMemcardPath, sMemcardFileInfo);
                sMemcardSeqMode = 3;
            }
            break;
        case H_MEMCARD_SLOT_POLL_FILE_COMMAND:
            if (H_Memcard_PollCommand(&command, &result, &succeeded) == 1)
            {
                if (succeeded == 0)
                {
                    switch (result)
                    {
                        case H_MEMCARD_IO_UNK_9003:
                            return H_MEMCARD_RESULT_CARD_INFO_OR_LOOKUP_ERROR;
                        case 0x6f:
                            return H_MEMCARD_RESULT_CARD_INFO_OR_LOOKUP_ERROR;
                        case H_MEMCARD_IO_UNK_16:
                            return H_MEMCARD_RESULT_CARD_INFO_OR_LOOKUP_ERROR;
                        case H_MEMCARD_IO_UNK_13:
                            return H_MEMCARD_RESULT_CARD_INFO_OR_LOOKUP_ERROR;
                        case H_MEMCARD_IO_NOT_FOUND:
                            sMemcardSlot++;
                            if (sMemcardSlot == 0x10)
                            {
                                if (sSlotScanMode == 1)
                                {
                                    if (sSlotScanResult != 100)
                                    {
                                        return H_MEMCARD_RESULT_NO_SPACE;
                                    }
                                    return H_MEMCARD_RESULT_DONE;
                                }
                                sMemcardSlot = 0;
                                sSlotScanMode = 1;
                            }
                            sMemcardSeqMode = 2;
                            break;
                    }
                }
                else
                {
                    gMcAllowBootCheckShortcuts = 1;
                    return H_MEMCARD_RESULT_DONE;
                }
            }
            break;
    }
    return H_MEMCARD_RESULT_BUSY;
}

// FUN_00191640
void H_Memcard_SetSlot(s32 slot)
{
    sMemcardSeqMode = 0;
    sMemcardFileKind = 0;
    sMemcardSlot = slot;
}

/* Poll the selected slot: 0 while busy, 100 on probe code 0x2f or for a type-2 card with at least 78 KB free or an
 * existing slot file. With less space a missing file gives -6. Other errors are negative. The search ignores
 * FLG_MC_ALT_SAVE_ID. */
// FUN_00191660
s32 H_Memcard_StepSlotAreaCheck(void)
{
    s32 command;
    u32 result;
    s32 succeeded;

    printf(" ### ChkMemcardAreaSeq = %d ###\n", sMemcardSeqMode);
    switch (sMemcardSeqMode)
    {
        case 0:
            command = 0;
            result = 0;
            if (H_Memcard_PollCommand(&command, &result, &succeeded) == -1)
            {
                FUN_005136f8(sSocketNo, (u32)sMemcardInfo);
                sMemcardSeqMode = 1;
            }
            break;
        case 1:
            if (H_Memcard_PollCommand(&command, &result, &succeeded) == 1)
            {
                if (succeeded == 0)
                {
                    switch (result)
                    {
                        case 0x6f:
                            return H_MEMCARD_RESULT_CARD_INFO_OR_LOOKUP_ERROR;
                        case H_MEMCARD_IO_UNK_13:
                            return H_MEMCARD_RESULT_CARD_INFO_OR_LOOKUP_ERROR;
                        case H_MEMCARD_IO_UNK_9003:
                            FUN_005136f8(sSocketNo, (u32)sMemcardInfo);
                            break;
                        case H_MEMCARD_IO_UNK_9001:
                            return H_MEMCARD_RESULT_ERROR_NEG4;
                        case H_MEMCARD_IO_NOT_FORMATTED:
                            return H_MEMCARD_RESULT_DONE;
                        default:
                            return H_MEMCARD_RESULT_ERROR_NEG9;
                    }
                }
                else
                {
                    if (*sMemcardInfo == 2)
                    {
                        if (sMemcardInfo[2] >= H_MEMCARD_REQUIRED_FREE_KB)
                        {
                            return H_MEMCARD_RESULT_DONE;
                        }
                        sMemcardSeqMode = 2;
                    }
                    else
                    {
                        return H_MEMCARD_RESULT_NOT_PS2_CARD;
                    }
                }
            }
            break;
        case H_MEMCARD_SLOT_SUBMIT_FILE_COMMAND:
            if (H_Memcard_PollCommand(&command, &result, &succeeded) == -1)
            {
                if (gMcOtherGameSaveMode != 0)
                {
                    sprintf(sMemcardPath, "/BASLUS-21569Save%d/BASLUS-21569Save%d", sMemcardSlot, sMemcardSlot);
                }
                else
                {
                    if (datGetScenarioMode() != 0)
                    {
                        sprintf(sMemcardPath, "/BASLUS-21621SaveG%d/BASLUS-21621SaveG%d", sMemcardSlot, sMemcardSlot);
                    }
                    else
                    {
                        sprintf(sMemcardPath, "/BASLUS-21621Save%d/BASLUS-21621Save%d", sMemcardSlot, sMemcardSlot);
                    }
                }
                FUN_005137b8(sSocketNo, sMemcardPath, sMemcardFileInfo);
                sMemcardSeqMode = 3;
            }
            break;
        case H_MEMCARD_SLOT_POLL_FILE_COMMAND:
            if (H_Memcard_PollCommand(&command, &result, &succeeded) == 1)
            {
                if (succeeded == 0)
                {
                    switch (result)
                    {
                        case H_MEMCARD_IO_UNK_9003:
                            return H_MEMCARD_RESULT_CARD_INFO_OR_LOOKUP_ERROR;
                        case 0x6f:
                            return H_MEMCARD_RESULT_CARD_INFO_OR_LOOKUP_ERROR;
                        case H_MEMCARD_IO_UNK_16:
                            return H_MEMCARD_RESULT_CARD_INFO_OR_LOOKUP_ERROR;
                        case H_MEMCARD_IO_UNK_13:
                            return H_MEMCARD_RESULT_CARD_INFO_OR_LOOKUP_ERROR;
                        case H_MEMCARD_IO_NOT_FOUND:
                            return H_MEMCARD_RESULT_NO_SPACE;
                    }
                }
                else
                {
                    return H_MEMCARD_RESULT_DONE;
                }
            }
            break;
    }
    return H_MEMCARD_RESULT_BUSY;
}



#include "Kernel/h_malloc.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "h_cdvd.h"
#include "Kosaka/k_assert.h"
#include "temporary.h"






typedef void* (*HmallocAllocator)(u32, u32, u32);
typedef void (*HmallocReleaser)(void*);
typedef s32 (*HmallocStepCallback)(void);

#define HMALLOC_ENGINE_ALLOC(count, size, flags) RwCalloc((count), (size), (flags))
#define HMALLOC_ENGINE_FREE(memory) RwFree((memory))
#define HMALLOC_STEP_TABLE ((HmallocStepCallback*)0x005e4d00)
#define HMALLOC_GLOBAL_FLOAT_VALUES ((const f32*)0x007cc0d8)
#define HMALLOC_GLOBAL_IMAGE_VALUES ((const f32*)0x007cc0e0)


extern s32 strcmp(const char* path, const char* name);

























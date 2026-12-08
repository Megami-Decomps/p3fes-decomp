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
static s32 sMemcardMode;         // 007ce038
static s32 sMemcardFile;         // 007ce034
static void* sMemcardBuffer;     // 007ce028
static s32 sMemcardBufferSize;   // 007ce030
static s32* sMemcardResult;      // 007ce02c

/* The memory-card UI and allocator entry points are function tables in the
 * retail image.  Keep these as opaque calls: their concrete implementations
 * live in the SDK/game support objects. */
extern s32 FUN_00514900();
extern u32 FUN_005136f8(u64 param_1, u32 param_2);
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
static u32* sSlotScanTable;  // 007ce020

/* Save-slot scan table: one valid flag per slot, then the 0x34-byte slot records. */
typedef struct MemcardSlotRecord
{
    u8 data[0x32];
    u16 checksum;           /* 0x32 */
} MemcardSlotRecord;

typedef struct MemcardSlotTable
{
    u32 valid[16];          /* 0x00 */
    MemcardSlotRecord record[16];   /* 0x40 */
} MemcardSlotTable;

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
void func_0018f170(s32 file, void* buffer, s32 size)
{
    sMemcardSeqMode = 0;
    sMemcardMode = 0;
    sMemcardFile = file;
    sMemcardBuffer = buffer;
    sMemcardBufferSize = size;
    gMcOtherGameSaveMode = 0;
}

// FUN_0018F190 Poll the memory-card socket and normalize errors.
s32 func_0018f190(s32* mode, u32* result, s32* error)
{
    s32 status;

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
                        *error = 0;
                        if ((s32)*result < 0)
                        {
                            *result &= 0xffff;
                        }
                    }
                    else
                    {
                        *error = 1;
                    }
                    break;

                default:
                    if (*result == 0)
                    {
                        *error = 1;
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
    sMemcardSeqMode = 9;
}

// FUN_0018f2b0
void H_Memcard_SetSeqMode4(void)
{
    sMemcardSeqMode = 4;
}

// FUN_0018F2C0
s32 func_0018f2c0(void)
{
    s32 cardMode;
    u32 cardCode;
    s32 cardError;
    u32 fileSize;
    s32 size;
    u32 status;
    void* data;

    printf(" ### MemcardSeqMode = %d ###\n", sMemcardSeqMode);
    switch (sMemcardSeqMode)
    {
        case 0:
            cardMode = 0;
            cardCode = 0;
            if (func_0018f190(&cardMode, &cardCode, &cardError) == -1)
            {
                FUN_005136f8(sSocketNo, (u32)sMemcardInfo);
                sMemcardSeqMode = 1;
            }
            break;
        case 1:
            if (func_0018f190(&cardMode, &cardCode, &cardError) == 1)
            {
                if (cardError == 0)
                {
                    switch (cardCode)
                    {
                        case 0x9003:
                            return -3;
                        case 0x6f:
                            return -5;
                        case 0x13:
                            return -5;
                        case 0x9001:
                            return -7;
                        case 0x2f:
                            sMemcardSeqMode = 3;
                            return 2;
                        default:
                            printf(" ERROR = %d \n", cardCode);
                            break;
                    }
                }
                if (*sMemcardInfo != 2)
                {
                    return -1;
                }
                if (sMemcardInfo[1] == 0)
                {
                    sMemcardSeqMode = 3;
                    return 2;
                }
                if (gMcOtherGameSaveMode != 0)
                {
                    sprintf(sMemcardPath, "/BASLUS-21569Save%d/BASLUS-21569Save%d", sMemcardFile, sMemcardFile);
                }
                else if (datGetScenarioMode() != 0)
                {
                    sprintf(sMemcardPath, "/BASLUS-21621SaveG%d/BASLUS-21621SaveG%d", sMemcardFile, sMemcardFile);
                }
                else
                {
                    sprintf(sMemcardPath, "/BASLUS-21621Save%d/BASLUS-21621Save%d", sMemcardFile, sMemcardFile);
                }
                status = FUN_005137b8(sSocketNo, sMemcardPath, sMemcardFileInfo);
                if (status != 0)
                {
                    printf(" ERROR = %d \n", status);
                }
                sMemcardSeqMode = 2;
            }
            break;
        case 3:
            switch (func_0018f190(&cardMode, &cardCode, &cardError))
            {
                case 1:
                    if (cardError == 0 && cardCode != 0x2f)
                    {
                        switch (cardCode)
                        {
                            case 0x9003:
                                return -3;
                            case 0x6f:
                                return -3;
                            case 0x13:
                                return -3;
                            case 0x9001:
                                return -3;
                        }
                    }
                    break;
                case -1:
                    FUN_005136f8(sSocketNo, (u32)sMemcardInfo);
                    break;
            }
            return 2;
        case 4:
            switch (func_0018f190(&cardMode, &cardCode, &cardError))
            {
                case 1:
                    if (cardCode == 0 && cardCode != 0x2f)
                    {
                        switch (cardCode)
                        {
                            case 0x9003:
                            case 0x6f:
                            case 0x13:
                            case 0x9001:
                                return -3;
                        }
                    }
                    break;
                case -1:
                    FUN_00513598(sSocketNo);
                    sMemcardSeqMode = 5;
                    break;
            }
            break;
        case 5:
            switch (func_0018f190(&cardMode, &cardCode, &cardError))
            {
                case 1:
                    if (cardError != 0)
                    {
                        sMemcardSeqMode = 6;
                        return 4;
                    }
                    return -3;
                case -1:
                    sMemcardSeqMode = 6;
                    break;
            }
            break;
        case 2:
            if (func_0018f190(&cardMode, &cardCode, &cardError) == 1)
            {
                if (cardError == 0)
                {
                    switch (cardCode)
                    {
                        case 0x9003:
                            return -5;
                        case 0x6f:
                            return -5;
                        case 0x16:
                            return -5;
                        case 0x13:
                            return -5;
                        case 2:
                            sMemcardSeqMode = 6;
                            break;
                        default:
                            printf("error = %d\n", cardCode);
                            sMemcardSeqMode = 6;
                            return -7;
                    }
                }
                else
                {
                    sMemcardSeqMode = 8;
                    return 1;
                }
            }
            break;
        case 8:
            switch (func_0018f190(&cardMode, &cardCode, &cardError))
            {
                case 1:
                    if (cardError == 0)
                    {
                        switch (cardCode)
                        {
                            case 0x9003:
                                return -3;
                            case 0x6f:
                                return -3;
                            case 0x13:
                                return -3;
                            case 0x9001:
                                return -3;
                            case 0x2f:
                                return -3;
                        }
                    }
                    break;
                case -1:
                    FUN_005136f8(sSocketNo, (u32)sMemcardInfo);
                    break;
            }
            return 1;
        case 9:
            switch (func_0018f190(&cardMode, &cardCode, &cardError))
            {
                case 1:
                    if (cardError != 0)
                    {
                        sMemcardSeqMode = 6;
                        break;
                    }
                    switch (cardCode)
                    {
                        case 0x9003:
                            return -3;
                        case 0x6f:
                            return -3;
                        case 0x13:
                            return -3;
                        case 0x9001:
                            return -3;
                        case 0x2f:
                            return -3;
                    }
                    break;
                case -1:
                    sMemcardSeqMode = 6;
                    break;
            }
            break;
        case 6:
            if (gMcOtherGameSaveMode != 0)
            {
                sprintf(sMemcardPath, "/BASLUS-21569Save%d", sMemcardFile);
            }
            else if (datGetScenarioMode() != 0)
            {
                if (datGetFlag(FLG_MC_ALT_SAVE_ID) == 0)
                {
                    sprintf(sMemcardPath, "/BASLUS-21621SaveG%d", sMemcardFile);
                }
                else
                {
                    sprintf(sMemcardPath, "/BASLUS-99999Save%d", sMemcardFile);
                }
            }
            else if (datGetFlag(FLG_MC_ALT_SAVE_ID) == 0)
            {
                sprintf(sMemcardPath, "/BASLUS-21621Save%d", sMemcardFile);
            }
            else
            {
                sprintf(sMemcardPath, "/BASLUS-99998Save%d", sMemcardFile);
            }
            printf("### MKDIR = %d ###\n", FUN_005140f8(sSocketNo, sMemcardPath));
            sMemcardSeqMode = 7;
            return 5;
        case 7:
            if (func_0018f190(&cardMode, &cardCode, &cardError) == 1)
            {
                if (cardError != 0)
                {
                    sMemcardSeqMode = 10;
                    break;
                }
                switch (cardCode)
                {
                    case 17:
                        sMemcardSeqMode = 10;
                        break;
                    case 28:
                        return -6;
                    default:
                        return -3;
                }
            }
            break;
        case 10:
            switch (sMemcardMode)
            {
                case 0:
                    if (gMcOtherGameSaveMode != 0)
                    {
                        sprintf(sMemcardPath, "/BASLUS-21569Save%d/BASLUS-21569Save%d", sMemcardFile, sMemcardFile);
                    }
                    else if (datGetScenarioMode() != 0)
                    {
                        if (datGetFlag(FLG_MC_ALT_SAVE_ID) == 0)
                        {
                            sprintf(sMemcardPath, "/BASLUS-21621SaveG%d/BASLUS-21621SaveG%d", sMemcardFile, sMemcardFile);
                        }
                        else
                        {
                            sprintf(sMemcardPath, "/BASLUS-99999Save%d/BASLUS-99999Save%d", sMemcardFile, sMemcardFile);
                        }
                    }
                    else if (datGetFlag(FLG_MC_ALT_SAVE_ID) == 0)
                    {
                        sprintf(sMemcardPath, "/BASLUS-21621Save%d/BASLUS-21621Save%d", sMemcardFile, sMemcardFile);
                    }
                    else
                    {
                        sprintf(sMemcardPath, "/BASLUS-99998Save%d/BASLUS-99998Save%d", sMemcardFile, sMemcardFile);
                    }
                    break;
                case 1:
                    if (gMcOtherGameSaveMode != 0)
                    {
                        sprintf(sMemcardPath, "/BASLUS-21569Save%d/icon.ico", sMemcardFile);
                    }
                    else if (datGetScenarioMode() != 0)
                    {
                        if (datGetFlag(FLG_MC_ALT_SAVE_ID) == 0)
                        {
                            sprintf(sMemcardPath, "/BASLUS-21621SaveG%d/icon.ico", sMemcardFile);
                        }
                        else
                        {
                            sprintf(sMemcardPath, "/BASLUS-99999Save%d/icon.ico", sMemcardFile);
                        }
                    }
                    else if (datGetFlag(FLG_MC_ALT_SAVE_ID) == 0)
                    {
                        sprintf(sMemcardPath, "/BASLUS-21621Save%d/icon.ico", sMemcardFile);
                    }
                    else
                    {
                        sprintf(sMemcardPath, "/BASLUS-99998Save%d/icon.ico", sMemcardFile);
                    }
                    break;
                case 2:
                    if (gMcOtherGameSaveMode != 0)
                    {
                        sprintf(sMemcardPath, "/BASLUS-21569Save%d/icon.sys", sMemcardFile);
                    }
                    else if (datGetScenarioMode() != 0)
                    {
                        if (datGetFlag(FLG_MC_ALT_SAVE_ID) == 0)
                        {
                            sprintf(sMemcardPath, "/BASLUS-21621SaveG%d/icon.sys", sMemcardFile);
                        }
                        else
                        {
                            sprintf(sMemcardPath, "/BASLUS-99999Save%d/icon.sys", sMemcardFile);
                        }
                    }
                    else if (datGetFlag(FLG_MC_ALT_SAVE_ID) == 0)
                    {
                        sprintf(sMemcardPath, "/BASLUS-21621Save%d/icon.sys", sMemcardFile);
                    }
                    else
                    {
                        sprintf(sMemcardPath, "/BASLUS-99998Save%d/icon.sys", sMemcardFile);
                    }
                    break;
            }
            FUN_00513de8(sSocketNo, sMemcardPath);
            sMemcardSeqMode = 11;
            break;
        case 11:
            if (func_0018f190(&cardMode, &cardCode, &cardError) == 1)
            {
                if (cardError != 0)
                {
                    sMemcardSeqMode = 12;
                    break;
                }
                switch (cardCode)
                {
                    case 17:
                        sMemcardSeqMode = 12;
                        break;
                    case 28:
                        return -6;
                    default:
                        return -3;
                }
            }
            break;
        case 12:
            switch (sMemcardMode)
            {
                case 0:
                    if (gMcOtherGameSaveMode != 0)
                    {
                        sprintf(sMemcardPath, "/BASLUS-21569Save%d/BASLUS-21569Save%d", sMemcardFile, sMemcardFile);
                    }
                    else if (datGetScenarioMode() != 0)
                    {
                        if (datGetFlag(FLG_MC_ALT_SAVE_ID) == 0)
                        {
                            sprintf(sMemcardPath, "/BASLUS-21621SaveG%d/BASLUS-21621SaveG%d", sMemcardFile, sMemcardFile);
                        }
                        else
                        {
                            sprintf(sMemcardPath, "/BASLUS-99999Save%d/BASLUS-99999Save%d", sMemcardFile, sMemcardFile);
                        }
                    }
                    else if (datGetFlag(FLG_MC_ALT_SAVE_ID) == 0)
                    {
                        sprintf(sMemcardPath, "/BASLUS-21621Save%d/BASLUS-21621Save%d", sMemcardFile, sMemcardFile);
                    }
                    else
                    {
                        sprintf(sMemcardPath, "/BASLUS-99998Save%d/BASLUS-99998Save%d", sMemcardFile, sMemcardFile);
                    }
                    FUN_00513cc8(sSocketNo, sMemcardPath, sMemcardBuffer, 0, sMemcardBufferSize);
                    break;
                case 1:
                    if (gMcOtherGameSaveMode != 0)
                    {
                        sprintf(sMemcardPath, "/BASLUS-21569Save%d/icon.ico", sMemcardFile);
                    }
                    else if (datGetScenarioMode() != 0)
                    {
                        if (datGetFlag(FLG_MC_ALT_SAVE_ID) == 0)
                        {
                            sprintf(sMemcardPath, "/BASLUS-21621SaveG%d/icon.ico", sMemcardFile);
                        }
                        else
                        {
                            sprintf(sMemcardPath, "/BASLUS-99999Save%d/icon.ico", sMemcardFile);
                        }
                    }
                    else if (datGetFlag(FLG_MC_ALT_SAVE_ID) == 0)
                    {
                        sprintf(sMemcardPath, "/BASLUS-21621Save%d/icon.ico", sMemcardFile);
                    }
                    else
                    {
                        sprintf(sMemcardPath, "/BASLUS-99998Save%d/icon.ico", sMemcardFile);
                    }
                    data = H_Cdvd_CacheFindFile("camp/icon.ico", &fileSize);
                    size = fileSize; /* measured: func_0018f2c0 nd 5 -> 0; retail loads the size into $t0 straight after the cache lookup */
                    FUN_00513cc8(sSocketNo, sMemcardPath, data, 0, size);
                    break;
                case 2:
                    if (gMcOtherGameSaveMode != 0)
                    {
                        sprintf(sMemcardPath, "/BASLUS-21569Save%d/icon.sys", sMemcardFile);
                    }
                    else if (datGetScenarioMode() != 0)
                    {
                        if (datGetFlag(FLG_MC_ALT_SAVE_ID) == 0)
                        {
                            sprintf(sMemcardPath, "/BASLUS-21621SaveG%d/icon.sys", sMemcardFile);
                        }
                        else
                        {
                            sprintf(sMemcardPath, "/BASLUS-99999Save%d/icon.sys", sMemcardFile);
                        }
                    }
                    else if (datGetFlag(FLG_MC_ALT_SAVE_ID) == 0)
                    {
                        sprintf(sMemcardPath, "/BASLUS-21621Save%d/icon.sys", sMemcardFile);
                    }
                    else
                    {
                        sprintf(sMemcardPath, "/BASLUS-99998Save%d/icon.sys", sMemcardFile);
                    }
                    memset(&gMemcardIconSys, 0, sizeof(gMemcardIconSys));
                    strcpy(gMemcardIconSys.head, "PS2D");
                    if (datGetScenarioMode() == 0)
                    {
                        if (sMemcardFile >= 0 && sMemcardFile < 0x10)
                        {
                            strcpy(gMemcardIconSys.title, "\201@\201@\202o\202R\202e\202d\202r\201|\201@\202i\202n\202t\202q\202m\202d\202x\201i");
                            strcat(gMemcardIconSys.title, sMemcardSlotLabels[sMemcardFile]);
                        }
                    }
                    else
                    {
                        if (sMemcardFile >= 0 && sMemcardFile < 0x10)
                        {
                            strcpy(gMemcardIconSys.title, "\201@\201@\202o\202R\202e\202d\202r\201|\201@\202`\202m\202r\202v\202d\202q\201i");
                            strcat(gMemcardIconSys.title, sMemcardSlotLabels[sMemcardFile]);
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
            sMemcardSeqMode = 13;
            break;
        case 13:
            if (func_0018f190(&cardMode, &cardCode, &cardError) == 1)
            {
                if (cardError != 0)
                {
                    if (sMemcardMode == 2)
                    {
                        return 100;
                    }
                    sMemcardMode = sMemcardMode + 1;
                    sMemcardSeqMode = 10;
                    break;
                }
                switch (cardCode)
                {
                    case 17:
                        sMemcardSeqMode = 12;
                        break;
                    case 28:
                        return -6;
                    default:
                        return -3;
                }
            }
            break;
    }
    return 0;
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
        status = func_0018f190(&cardMode, &cardCode, &cardError);
        if (status == -1)
        {
            sMemcardAbort = 0;
            FUN_005136f8(sSocketNo, (u32)sMemcardInfo);
        }
    }
    else
    {
        status = func_0018f190(&cardMode, &cardCode, &cardError);
        if (status == 1)
        {
            FUN_005136f8(sSocketNo, (u32)sMemcardInfo);
            if (cardError == 0)
            {
                switch (cardCode)
                {
                    case 0x9003:
                        return 3;
                    case 0x6f:
                        return -5;
                    case 0x13:
                        return -5;
                    case 0x9001:
                        return -4;
                    case 0x2f:
                        return -2;
                }
            }
            if (*sMemcardInfo != 2)
            {
                return -1;
            }
            if (sMemcardInfo[1] == 0)
            {
                return -2;
            }
        }
    }
    return 0;
}
// FUN_00190700
void func_00190700(s32 file, void* buffer, s32* result)
{
    sMemcardSeqMode = 0;
    sMemcardMode = 0;
    sMemcardFile = file;
    sMemcardBuffer = buffer;
    sMemcardResult = result;
}

// FUN_00190720 Advance the load transaction state machine.
s32 func_00190720(void)
{
    s32 cardMode;
    u32 cardCode;
    s32 cardError;

    printf(" ### MemcardSeqMode = %d ###\n", sMemcardSeqMode);
    switch (sMemcardSeqMode)
    {
        case 0:
            cardMode = 0;
            cardCode = 0;
            if (func_0018f190(&cardMode, &cardCode, &cardError) == -1)
            {
                FUN_005136f8(sSocketNo, (u32)sMemcardInfo);
                sMemcardSeqMode = 1;
            }
            break;
        case 1:
            if (func_0018f190(&cardMode, &cardCode, &cardError) == 1)
            {
                if (cardError == 0)
                {
                    switch (cardCode)
                    {
                        case 0x9003:
                            return -3;
                        case 0x6f:
                            return -5;
                        case 0x13:
                            return -5;
                        case 0x9001:
                            return -4;
                        case 0x2f:
                            return -2;
                    }
                }
                if (*sMemcardInfo != 2)
                {
                    return -1;
                }
                if (sMemcardInfo[1] == 0)
                {
                    return -2;
                }
                if (gMcOtherGameSaveMode != 0)
                {
                    sprintf(sMemcardPath, "/BASLUS-21569Save%d/BASLUS-21569Save%d", sMemcardFile, sMemcardFile);
                }
                else
                {
                    if (datGetScenarioMode() != 0)
                    {
                        if (datGetFlag(FLG_MC_ALT_SAVE_ID) == 0)
                        {
                            sprintf(sMemcardPath, "/BASLUS-21621SaveG%d/BASLUS-21621SaveG%d", sMemcardFile, sMemcardFile);
                        }
                        else
                        {
                            sprintf(sMemcardPath, "/BASLUS-99999Save%d/BASLUS-99999Save%d", sMemcardFile, sMemcardFile);
                        }
                    }
                    else
                    {
                        if (datGetFlag(FLG_MC_ALT_SAVE_ID) == 0)
                        {
                            sprintf(sMemcardPath, "/BASLUS-21621Save%d/BASLUS-21621Save%d", sMemcardFile, sMemcardFile);
                        }
                        else
                        {
                            sprintf(sMemcardPath, "/BASLUS-99998Save%d/BASLUS-99998Save%d", sMemcardFile, sMemcardFile);
                        }
                    }
                }
                FUN_005137b8(sSocketNo, sMemcardPath, sMemcardFileInfo);
                sMemcardSeqMode = 2;
            }
            break;
        case 2:
            if (func_0018f190(&cardMode, &cardCode, &cardError) == 1)
            {
                if (cardError == 0)
                {
                    switch (cardCode)
                    {
                        case 0x6f:
                            return -5;
                        case 0x16:
                            return -5;
                        case 2:
                            return -8;
                        case 0x13:
                            return -5;
                    }
                }
                if (gMcOtherGameSaveMode != 0)
                {
                    sprintf(sMemcardPath, "/BASLUS-21569Save%d/BASLUS-21569Save%d", sMemcardFile, sMemcardFile);
                }
                else
                {
                    if (datGetScenarioMode() != 0)
                    {
                        if (datGetFlag(FLG_MC_ALT_SAVE_ID) == 0)
                        {
                            sprintf(sMemcardPath, "/BASLUS-21621SaveG%d/BASLUS-21621SaveG%d", sMemcardFile, sMemcardFile);
                        }
                        else
                        {
                            sprintf(sMemcardPath, "/BASLUS-99999Save%d/BASLUS-99999Save%d", sMemcardFile, sMemcardFile);
                        }
                    }
                    else
                    {
                        if (datGetFlag(FLG_MC_ALT_SAVE_ID) == 0)
                        {
                            sprintf(sMemcardPath, "/BASLUS-21621Save%d/BASLUS-21621Save%d", sMemcardFile, sMemcardFile);
                        }
                        else
                        {
                            sprintf(sMemcardPath, "/BASLUS-99998Save%d/BASLUS-99998Save%d", sMemcardFile, sMemcardFile);
                        }
                    }
                }
                FUN_00513968(sSocketNo, sMemcardPath, sMemcardBuffer, 0, sMemcardEntryInfo[0]);
                sMemcardSeqMode = 3;
            }
            break;
        case 3:
            if (func_0018f190(&cardMode, &cardCode, &cardError) == 1)
            {
                if (cardError != 0)
                {
                    *sMemcardResult = cardCode;
                }
                else
                {
                    switch (cardCode)
                    {
                        case 0x6f:
                            return -3;
                        case 0x16:
                            return -3;
                        case 0xd:
                            return -3;
                        case 2:
                            return -3;
                        case 0x13:
                            return -3;
                    }
                }
                printf("MEMCARD READ SIZE = %d\n", cardCode);
                return 100;
            }
            break;
    }
    return 0;
}

// FUN_00190cb0
void func_00190cb0(u32* table)
{
    sMemcardSeqMode = 0;
    sSlotScanTable = table;
    sMemcardMode = 0;
    sMemcardFile = 0;
}

// FUN_00190cd0
s32 func_00190cd0(void)
{
    s32 cardMode;
    s32 cardCode;
    s32 cardError;
    u32 checksum;
    u32 i;
    MemcardSlotRecord* record;

    switch (sMemcardSeqMode)
    {
        case 0:
            if (func_0018f190(&cardMode, (u32*)&cardCode, &cardError) == -1)
            {
                printf(" i = %d\n", FUN_005136f8(sSocketNo, (u32)sMemcardInfo));
                sMemcardSeqMode = 1;
            }
            break;
        case 1:
            if (func_0018f190(&cardMode, (u32*)&cardCode, &cardError) != 1)
            {
                break;
            }
            if (cardError == 0)
            {
                switch (cardCode)
                {
                    case 0x9003:
                        break;
                    case 0x6f:
                        return -5;
                    case 0x13:
                        return -5;
                    case 0x9001:
                        return -4;
                    case 0x2f:
                        return -2;
                }
            }
            if (*sMemcardInfo != 2)
            {
                return -1;
            }
            if (sMemcardInfo[1] == 0)
            {
                return -2;
            }
            sMemcardSeqMode = 2;
            break;
        case 2:
            sMemcardBuffer = MEMCARD_ALLOC(0x38, 0x40000);
            if (gMcOtherGameSaveMode != 0)
            {
                sprintf(sMemcardPath, "/BASLUS-21569Save%d/BASLUS-21569Save%d", sMemcardFile, sMemcardFile);
            }
            else
            {
                if (datGetScenarioMode() != 0)
                {
                    if (datGetFlag(FLG_MC_ALT_SAVE_ID) == 0)
                    {
                        sprintf(sMemcardPath, "/BASLUS-21621SaveG%d/BASLUS-21621SaveG%d", sMemcardFile, sMemcardFile);
                    }
                    else
                    {
                        sprintf(sMemcardPath, "/BASLUS-99999Save%d/BASLUS-99999Save%d", sMemcardFile, sMemcardFile);
                    }
                }
                else
                {
                    if (datGetFlag(FLG_MC_ALT_SAVE_ID) == 0)
                    {
                        sprintf(sMemcardPath, "/BASLUS-21621Save%d/BASLUS-21621Save%d", sMemcardFile, sMemcardFile);
                    }
                    else
                    {
                        sprintf(sMemcardPath, "/BASLUS-99998Save%d/BASLUS-99998Save%d", sMemcardFile, sMemcardFile);
                    }
                }
            }
            FUN_00513968(sSocketNo, sMemcardPath, sMemcardBuffer, 0, 0x38);
            printf("file = %s  size = %d\n", sMemcardPath, 0x38);
            sMemcardSeqMode = 3;
            break;
        case 3:
            if (func_0018f190(&cardMode, (u32*)&cardCode, &cardError) != 1)
            {
                break;
            }
            printf("rslt = %d \n", cardCode);
            if (cardError == 0)
            {
                switch (cardCode)
                {
                    case 0x6f:
                        MEMCARD_FREE(sMemcardBuffer);
                        return -3;
                    case 0x16:
                        MEMCARD_FREE(sMemcardBuffer);
                        return -3;
                    case 0xd:
                        MEMCARD_FREE(sMemcardBuffer);
                        return -3;
                    case 2:
                        MEMCARD_FREE(sMemcardBuffer);
                        ((MemcardSlotTable*)sSlotScanTable)->valid[sMemcardFile] = 0;
                        break;
                    case 0x13:
                        MEMCARD_FREE(sMemcardBuffer);
                        return -3;
                }
            }
            else
            {
                memcpy(&((MemcardSlotTable*)sSlotScanTable)->record[sMemcardFile],
                             (u8*)sMemcardBuffer + 4, 0x34);
                MEMCARD_FREE(sMemcardBuffer);
                if (cardCode >= 0)
                {
                    record = &((MemcardSlotTable*)sSlotScanTable)->record[sMemcardFile];
                    checksum = 0;
                    for (i = 0; i < 0x32; i++)
                    {
                        checksum = (u16)((checksum + record->data[i]) & 0xff);
                    }
                    if (record->checksum != (checksum & 0xff))
                    {
                        memset(record, 0, 0x34);
                    }
                    ((MemcardSlotTable*)sSlotScanTable)->valid[sMemcardFile] = 1;
                }
                else
                {
                    ((MemcardSlotTable*)sSlotScanTable)->valid[sMemcardFile] = 0;
                }
            }
            sMemcardFile++;
            if (sMemcardFile == 0x10)
            {
                return 100;
            }
            sMemcardSeqMode = 2;
            break;
    }
    return 0;
}

// FUN_00191240
void H_Memcard_Reset(void)
{
    sMemcardSeqMode = 0;
    sMemcardMode = 0;
    sMemcardFile = 0;
}

// FUN_00191260. Scan slot records until a valid card is found.
s32 func_00191260(void)
{
    s32 cardMode;
    u32 cardCode;
    s32 cardError;

    printf(" ### ChkMemcardAreaSeq = %d ###\n", sMemcardSeqMode);
    switch (sMemcardSeqMode)
    {
        case 0:
            sSlotScanResult = -1;
            gMcSlotScanDone = 1;
            cardMode = 0;
            cardCode = 0;
            sSlotScanMode = 0;
            if (func_0018f190(&cardMode, &cardCode, &cardError) == -1)
            {
                FUN_005136f8(sSocketNo, (u32)sMemcardInfo);
                sMemcardSeqMode = 1;
            }
            break;
        case 1:
            if (func_0018f190(&cardMode, &cardCode, &cardError) == 1)
            {
                if (cardError == 0)
                {
                    switch (cardCode)
                    {
                        case 0x6f:
                            return -5;
                        case 0x13:
                            return -5;
                        case 0x9003:
                            FUN_005136f8(sSocketNo, (u32)sMemcardInfo);
                            break;
                        case 0x9001:
                            return -4;
                        case 0x2f:
                            return 100;
                        default:
                            return -9;
                    }
                }
                else
                {
                    if (*sMemcardInfo == 2)
                    {
                        if (sMemcardInfo[2] >= 0x4e)
                        {
                            if (gMcSlotScanDone != 0)
                            {
                                return 100;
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
                        return -1;
                    }
                }
            }
            break;
        case 2:
            if (func_0018f190(&cardMode, &cardCode, &cardError) == -1)
            {
                if (gMcOtherGameSaveMode != 0)
                {
                    sprintf(sMemcardPath, "/BASLUS-21569Save%d/BASLUS-21569Save%d", sMemcardFile, sMemcardFile);
                }
                else
                {
                    if (sSlotScanMode == 0)
                    {
                        sprintf(sMemcardPath, "/BASLUS-21621SaveG%d/BASLUS-21621SaveG%d", sMemcardFile, sMemcardFile);
                    }
                    else
                    {
                        sprintf(sMemcardPath, "/BASLUS-21621Save%d/BASLUS-21621Save%d", sMemcardFile, sMemcardFile);
                    }
                }
                FUN_005137b8(sSocketNo, sMemcardPath, sMemcardFileInfo);
                sMemcardSeqMode = 3;
            }
            break;
        case 3:
            if (func_0018f190(&cardMode, &cardCode, &cardError) == 1)
            {
                if (cardError == 0)
                {
                    switch (cardCode)
                    {
                        case 0x9003:
                            return -5;
                        case 0x6f:
                            return -5;
                        case 0x16:
                            return -5;
                        case 0x13:
                            return -5;
                        case 2:
                            sMemcardFile++;
                            if (sMemcardFile == 0x10)
                            {
                                if (sSlotScanMode == 1)
                                {
                                    if (sSlotScanResult != 100)
                                    {
                                        return -6;
                                    }
                                    return 100;
                                }
                                sMemcardFile = 0;
                                sSlotScanMode = 1;
                            }
                            sMemcardSeqMode = 2;
                            break;
                    }
                }
                else
                {
                    gMcSlotScanDone = 1;
                    return 100;
                }
            }
            break;
    }
    return 0;
}

// FUN_00191640
void H_Memcard_SetSlot(s32 slot)
{
    sMemcardSeqMode = 0;
    sMemcardMode = 0;
    sMemcardFile = slot;
}

// FUN_00191660. Scan one slot and report card status.
s32 func_00191660(void)
{
    s32 cardMode;
    u32 cardCode;
    s32 cardError;

    printf(" ### ChkMemcardAreaSeq = %d ###\n", sMemcardSeqMode);
    switch (sMemcardSeqMode)
    {
        case 0:
            cardMode = 0;
            cardCode = 0;
            if (func_0018f190(&cardMode, &cardCode, &cardError) == -1)
            {
                FUN_005136f8(sSocketNo, (u32)sMemcardInfo);
                sMemcardSeqMode = 1;
            }
            break;
        case 1:
            if (func_0018f190(&cardMode, &cardCode, &cardError) == 1)
            {
                if (cardError == 0)
                {
                    switch (cardCode)
                    {
                        case 0x6f:
                            return -5;
                        case 0x13:
                            return -5;
                        case 0x9003:
                            FUN_005136f8(sSocketNo, (u32)sMemcardInfo);
                            break;
                        case 0x9001:
                            return -4;
                        case 0x2f:
                            return 100;
                        default:
                            return -9;
                    }
                }
                else
                {
                    if (*sMemcardInfo == 2)
                    {
                        if (sMemcardInfo[2] >= 0x4e)
                        {
                            return 100;
                        }
                        sMemcardSeqMode = 2;
                    }
                    else
                    {
                        return -1;
                    }
                }
            }
            break;
        case 2:
            if (func_0018f190(&cardMode, &cardCode, &cardError) == -1)
            {
                if (gMcOtherGameSaveMode != 0)
                {
                    sprintf(sMemcardPath, "/BASLUS-21569Save%d/BASLUS-21569Save%d", sMemcardFile, sMemcardFile);
                }
                else
                {
                    if (datGetScenarioMode() != 0)
                    {
                        sprintf(sMemcardPath, "/BASLUS-21621SaveG%d/BASLUS-21621SaveG%d", sMemcardFile, sMemcardFile);
                    }
                    else
                    {
                        sprintf(sMemcardPath, "/BASLUS-21621Save%d/BASLUS-21621Save%d", sMemcardFile, sMemcardFile);
                    }
                }
                FUN_005137b8(sSocketNo, sMemcardPath, sMemcardFileInfo);
                sMemcardSeqMode = 3;
            }
            break;
        case 3:
            if (func_0018f190(&cardMode, &cardCode, &cardError) == 1)
            {
                if (cardError == 0)
                {
                    switch (cardCode)
                    {
                        case 0x9003:
                            return -5;
                        case 0x6f:
                            return -5;
                        case 0x16:
                            return -5;
                        case 0x13:
                            return -5;
                        case 0x2:
                            return -6;
                    }
                }
                else
                {
                    return 100;
                }
            }
            break;
    }
    return 0;
}



#include "Kernel/h_malloc.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "h_cdvd.h"
#include "Kosaka/k_assert.h"
#include "temporary.h"






// FUN_001919c0. Initialize the retail heap allocation table.
void H_Malloc_Init(void* table, u32 size)
{
    u32 i;
    HHeapAlloc* entries;

    gHeapAllocs = (HHeapAlloc*)table;
    gHeapEnd = (u32)table + size;
    gHeapAllocCount = 500;
    entries = (HHeapAlloc*)table;
    for (i = 0; i < gHeapAllocCount; i++)
    {
        entries[i].memory = NULL;
        entries[i].size = 0;
    }
    gHeapCursor = 0;
}
typedef void* (*HmallocAllocator)(u32, u32, u32);
typedef void (*HmallocReleaser)(void*);
typedef s32 (*HmallocStepCallback)(void);

#define HMALLOC_ENGINE_ALLOC(count, size, flags) RwCalloc((count), (size), (flags))
#define HMALLOC_ENGINE_FREE(memory) RwFree((memory))
#define HMALLOC_STEP_TABLE ((HmallocStepCallback*)0x005e4d00)
#define HMALLOC_GLOBAL_FLOAT_VALUES ((const f32*)0x007cc0d8)
#define HMALLOC_GLOBAL_IMAGE_VALUES ((const f32*)0x007cc0e0)


extern s32 strcmp(const char* path, const char* name);

























#ifndef BRP_PARAM_H
#define BRP_PARAM_H

#include "Utils.h"
#include "rw/rwplcore.h"
#include "fr_font_internal.h"

// 0x110 bytes. Skill/parameter list row with a quad and font handle.
typedef struct BrpParamListItem
{
    RwIm2DVertex quad[4];       // 0x000
    FrFontLineLayout* fontHandle; // 0x100
    u8 pad_104[0x0c];           // 0x104
} BrpParamListItem;

// 0x720 bytes. Per-character parameter bar entry.
typedef struct BrpParamEntry
{
    u32 statNumber;             // 0x000. The stat number the entry displays (brpParamSetStatNumber; the callers pass datPersonaGetTotalStat), the value argument of the number layout calls bpIFontSetNumber / bpIFontLayoutNumberCentered
    u8 pad_004[0x0c];           // 0x004
    RwIm2DVertex draw[2][4];    // 0x010
    s32 statValue;              // 0x210. Stat value 0..99 of the bar (brpParamSetStatValue, datPersonaGetTotalStat): width 2 + 225 * value / 98 px, 0 empty, 99 full
    s32 statGain;               // 0x214. Stat gain of the bar tip (brpParamSetStatGain, the initial bonus stat): tip width 3 + 224 * gain / 98 px, 0 none, 1 four px
    u8 pad_218[0x08];           // 0x218
    RwIm2DVertex panel18[4];    // 0x220
    RwIm2DVertex panel1b[4];    // 0x320
    RwIm2DVertex panel14[4];    // 0x420
    RwIm2DVertex panel14Alt[4]; // 0x520
    RwIm2DVertex panel15[4];    // 0x620
} BrpParamEntry;

// 0x3c70 bytes. Battle-result parameter / level-up panel work area (gBrpParamWork).
typedef struct BrpParamWork
{
    u32 flags;                      // 0x0000
    u8 pad_004[0x0c];               // 0x0004
    BrpParamListItem list12[8];     // 0x0010
    BrpParamEntry entries[5];       // 0x0890
    RwIm2DVertex panel13[4];        // 0x2c30
    RwIm2DVertex panel15[4];        // 0x2d30
    RwIm2DVertex panel15Alt[4];     // 0x2e30
    RwIm2DVertex panel17[4];        // 0x2f30
    RwIm2DVertex list14[7][4];      // 0x3030
    s32 furtherUpcomingSkillCount;         // 0x3730. Skills still to come after the next one (max(total - cursor - 1, 0) computed in brp_seq); brp_param loops over that many count markers
    u32 nextSkillLevel;         // 0x3734. Level at which the next skill is learned (labelled in brp_root)
    s32 fontCount;                  // 0x3738
    s32 statGainFadeFrame;          // 0x373c
    s32 frame;                      // 0x3740
    s32 timer;                      // 0x3744
    u8 pad_3748[0x08];              // 0x3748
    RwIm2DVertex draw[2][4];        // 0x3750
    FrFontLineLayout* labelFontHandle; // 0x3950
    u8 pad_3954[0x0c];              // 0x3954
    RwIm2DVertex texture1[4];       // 0x3960
    RwIm2DVertex texture0[4];       // 0x3a60
    s32 cursorCol;                  // 0x3b60
    s32 cursorRow;                  // 0x3b64
    u8 pad_3b68[0x08];              // 0x3b68
    RwIm2DVertex texture0Alt[4];    // 0x3b70
} BrpParamWork;

typedef char BrpParamEntry_size_must_be_0x720[sizeof(BrpParamEntry) == 0x720 ? 1 : -1];
typedef char BrpParamWork_size_must_be_0x3c70[sizeof(BrpParamWork) == 0x3c70 ? 1 : -1];

// 0x1c bytes. Binary header for ending credits data.
typedef struct EdCreditsHeader
{
    u32 flags;          // 0x00
    u32 commandOffset;     // 0x04. Command byte stream (decoded by ed_scroll)
    u32 commandSize;       // 0x08. Command stream size
    u32 lineCount;      // 0x0c
    u32 lengthsOffset;  // 0x10
    u32 lineTextOffset;    // 0x14. Line text block (starts with the director line)
    u32 lineTextSize;      // 0x18. Line text block size
} EdCreditsHeader;

// 0x14 bytes. Unpacked ending credits container.
typedef struct EdCreditsData
{
    u32 flags;          // 0x00
    u32 lineCount;      // 0x04
    u32* lineAddresses;   // 0x08. Absolute address of each line (advanced by the lengths)
    void* lineText;        // 0x0c. Copied line text block
    void* commands;         // 0x10. Copied command byte stream (edCreditsGetCommandStreamAddress)
} EdCreditsData;
EdCreditsData* edCreditsBuildData(const EdCreditsHeader* header);
void edCreditsFreeData(void* data);

// 0x90 bytes. Active line record in ending credits scroll.
typedef struct EdScrollRecord
{
    u32 flags;          // 0x00
    u8 unk_04[0x8c];    // 0x04
} EdScrollRecord;

// 0x1230 bytes. Ending credits scroll work area (gEdScrollWork).
typedef struct EdScrollWork
{
    u32 flags;                      // 0x0000
    EdScrollRecord records[0x20];   // 0x0004
    u8 unk_1204[0x28];              // 0x1204
    RwRGBA color;                   // 0x122c
} EdScrollWork;

typedef char EdScrollRecord_size_must_be_0x90[sizeof(EdScrollRecord) == 0x90 ? 1 : -1];
typedef char EdScrollWork_size_must_be_0x1230[sizeof(EdScrollWork) == 0x1230 ? 1 : -1];
void brpParamStartSkillTimer(void);
void brpParamStartStatGainFade(void);
u32 brpParamIsStatGainFadeActive(void);
u32 brpParamIsSkillTimerRunning(void);
void brpParamEnableSkillCursor(void);
void brpParamSetCursor(u32 column, u32 row);
void brpParamHide(void);
void brpParamReleaseSkillTexts(void);
void brpParamAddSkillText(u32 id);
void brpParamReleaseLabel(void);
void brpParamSetLabel(u32 id);
void brpParamSetNextSkillLevel(u32 level);
void brpParamSetFurtherUpcomingSkillCount(u32 index);
void brpParamSetStatNumber(s32 index, u32 value);
void brpParamSetStatValue(s32 index, u32 value);
void brpParamSetStatGain(s32 index, u32 value);
void brpParamShowStatGains(void);
void brpParamDisableSkillCursor(void);

/* The skill the cursor of the persona birth screen is on, -1 for none (brp_seq writes it, brp_param reads it) */
extern s32 gBrpCursorSkillId; // 007cc4dc

u32 edCreditsGetLineCount(const u32* work);

u32 edCreditsGetCommandStreamAddress(const u32* work);

#endif

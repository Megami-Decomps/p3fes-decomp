#ifndef BP_PANELWORK_H
#define BP_PANELWORK_H

#include "Utils.h"
#include "rw/rwplcore.h"

struct FrFontLineLayout;

// 0x100 bytes. Render record the panel hands to the bp texture helpers: four Im2D vertices drawn as two triangles
/* pack(4): the panel work embeds slots at 4-byte offsets (the overlay starts at 0x6080 in retail, `addiu $s2,$s3,0x6080`); the vertex type's
 * own 16-byte alignment would move every later member (0x6090). The pragma covers this definition only. */
#pragma push
#pragma pack(4)
typedef struct BcmPanelSlot
{
    RwIm2DVertex vertices[4];
} BcmPanelSlot;
#pragma pop
typedef char BcmPanelSlotSizeCheck[(sizeof(BcmPanelSlot) == 0x100) ? 1 : -1];

// 0x200 bytes. Two render records drawn together
typedef struct BcmPanelSlotPair
{
    BcmPanelSlot a; // 0x000
    BcmPanelSlot b; // 0x100
} BcmPanelSlotPair;

// 0x510 bytes. Command panel record of the first layout
typedef struct BcmPanelRecordA
{
    u32 flags;             // 0x000. Row flags copied from BcmRow.flags: bit 1 cannot be used, bit 2 not available; the Skill list draw reads bit 1.
    struct FrFontLineLayout* label;            // 0x004
    u32 state;             // 0x008
    s32 costValue;         // 0x00c
    BcmPanelSlot icon;     // 0x010
    BcmPanelSlot cost[3];  // 0x110
    BcmPanelSlot badge;    // 0x410
} BcmPanelRecordA;

// 0x410 bytes. Command panel record of the second layout
typedef struct BcmPanelRecordB
{
    struct FrFontLineLayout *label; // 0x000
    s32 itemCount;          // 0x004
    u8 pad_0008[8];          // 0x008
    BcmPanelSlot icon;     // 0x010
    BcmPanelSlot text;     // 0x110
    BcmPanelSlot value;    // 0x210
    BcmPanelSlot badge;    // 0x310
} BcmPanelRecordB;

// 0x420 bytes. Command panel record of the third layout
typedef struct BcmPanelRecordC
{
    u32 type;              // 0x000
    u32 pad_0004;            // 0x004
    struct FrFontLineLayout *label; // 0x008
    struct FrFontLineLayout *description; // 0x00c
    BcmPanelSlot slots[4]; // 0x010
    u32 selected;          // 0x410
    u8 pad_0414[0x0c];      // 0x414
} BcmPanelRecordC;

// 0x310 bytes. Command panel record of the fourth layout
typedef struct BcmPanelRecordD
{
    union
    {
        struct
        {
            BcmPanelSlot icon;     // 0x000
            BcmPanelSlot text;     // 0x100
            BcmPanelSlot slot200;  // 0x200
        };
        BcmPanelSlot slots[3];
    };
    struct FrFontLineLayout* label; // 0x300
    u32 level;             // 0x304
    u8 pad_0308[8];         // 0x308
} BcmPanelRecordD;

// 0x110 bytes. Overlay entry
typedef struct BcmPanelOverlayEntry
{
    u32 kind;                    // 0x00
    struct FrFontLineLayout* label; // 0x04
    u8 pad_0008[8];                 // 0x08
    BcmPanelSlot slot;     // 0x10
} BcmPanelOverlayEntry;

// 0x570 bytes. Overlay shown on top of the records
typedef struct BcmPanelOverlay
{
    BcmPanelOverlayEntry entries[5]; // 0x000
    s32 progress;                    // 0x550
    s32 selected;                     // 0x554
    s32 offset;                      // 0x558
    s32 count;                       // 0x55c
    struct FrFontLineLayout *detailLabel;       // 0x560
    struct FrFontLineLayout *detailDescription; // 0x564
    u8 pad_0568[8];                              // 0x568
} BcmPanelOverlay;

// flags2 selects the layout: a=2, b=1, c=4, d=8. The tail belongs to c.
typedef union BcmPanelRecords /* tagged: BcmPanel.flags2 */
{
    BcmPanelRecordA a[4];
    BcmPanelRecordB b[4];
    BcmPanelRecordC c[4];
    BcmPanelRecordD d[6];
    struct
    {
        u8 unk_0000[0x18c0];   // 0x000
        u32 current;           // 0x18c0
        u32 labelColor;        // 0x18c4
        u32 descriptionColor;  // 0x18c8
        u32 iconColor;         // 0x18cc
        RwV2d labelOrigin;     // 0x18d0
        RwV2d descriptionOrigin; // 0x18d8
        struct FrFontLineLayout *description; // 0x18e0
        u8 pad_18e4[0x0c];     // 0x18e4
        BcmPanelSlot slot;     // 0x18f0
    } tail;
    u8 unk[0x19f0];
} BcmPanelRecords;
typedef char BcmPanelRecordsSizeCheck[(sizeof(BcmPanelRecords) == 0x19f0) ? 1 : -1];

// The single detail uses layout a at state 3 and b at state 4.
typedef union BcmPanelSingle /* tagged: BcmPanel.overlayKind */
{
    BcmPanelRecordA a;
    BcmPanelRecordB b;
} BcmPanelSingle;

// Work area of the battle command panel (bp_tex). Only the fields the panel state routines touch are named.
typedef struct BcmPanel
{
    u32 flags;             // 0x0000
    u32 flags2;            // 0x0004
    u8 pad_0008[8];        // 0x0008
    BcmPanelSlot slot0010; // 0x0010
    BcmPanelSlot slot0110; // 0x0110
    BcmPanelSlot slot0210; // 0x0210
    BcmPanelSlot slot0310; // 0x0310
    BcmPanelSlot slotsF[7]; // 0x0410
    BcmPanelSlot slotsG[7]; // 0x0b10
    u32 itemFlags[7];      // 0x1210. Bit 0: item enabled
    u32 pad_122c;          // 0x122c
    BcmPanelSlot slotA;    // 0x1230
    BcmPanelSlot slotB;    // 0x1330
    BcmPanelSlot slot1430; // 0x1430
    BcmPanelSlot slots1530[9]; // 0x1530
    BcmPanelSlot slots1e30[3]; // 0x1e30
    BcmPanelSlot slot2130; // 0x2130
    BcmPanelSlotPair pairs[6];  // 0x2230
    BcmPanelSlot slots2e30[6]; // 0x2e30
    BcmPanelSlot slots3430[3]; // 0x3430
    BcmPanelSlot slot3730; // 0x3730
    BcmPanelSlotPair pairs3830[5]; // 0x3830
    BcmPanelSlot slotC;    // 0x4230
    BcmPanelSlot slotD;    // 0x4330
    BcmPanelSlot slot4430; // 0x4430
    BcmPanelSlot slot4530; // 0x4530
    u32 mode;              // 0x4630
    s32 curSel;            // 0x4634
    s32 prevSel;           // 0x4638
    u32 curTab;            // 0x463c
    u32 prevTab;           // 0x4640
    u32 overlayKind;       // 0x4644. Kind of the extra panel drawn over the list: 0 none (or the overlay closing), 1 overlay list (tactics / support), 3 confirmed skill bar, 4 confirmed item bar; the value 2 is only compared, never stored; it is also the tag of the BcmPanelSingle union.
    u32 overlayCloseState;          // 0x4648 // Provisional name: only -1 and 1 are ever stored while 2 is tested but never stored, so 'close state' is a reading of the tests
    u32 cursorFrame;       // 0x464c. Frame of the selection cursor move (modes 1, 2 and 8): bcmPanelDraw counts it up to 4, the cursor moves (bcmPanelMoveCursorDown / 002227b0 / 00222870) reset it to 0; motion = frame / 4
    u32 transitionFrame;   // 0x4650. Frame of a tab/panel transition (mode 3): bcmPanelDraw counts it up to 3, every transition start (bcmPanelOpenItemList / 00222a60 / 00222ed0 / 00222fa0 / 00224660) resets it to 0; fade = frame / 3
    u32 pad_4654;          // 0x4654
    u32 overlayFrame;      // 0x4658. Frame counter 0..6 of the overlay's open/close animation (bcmPanelDraw counts it up and clears flag 8 at 6).
    u8 pad_465c[4];        // 0x465c
    BcmPanelRecords records; // 0x4660
    RwV2d detailOrigin;    // 0x6050
    RwV2d rowOrigin;       // 0x6058
    u8 pad_6060[8];        // 0x6060
    s32 listSelected;      // 0x6068. Selected row of the active list (copy of BpListWork.selected of the row, item, persona, action, tactics or target list); the visible row is listSelected - listScroll
    s32 listScroll;        // 0x606c. Scroll of the active list (copy of BpListWork.scroll)
    s32 recordCount;       // 0x6070
    s32 listTotal;         // 0x6074. Total rows of the active list (copy of BpListWork.total: rowTotal, itemTotal, personaCount, actionCount ...); the draw code shows the scroll bar above 4
    u8 pad_6078[8];        // 0x6078
    BcmPanelOverlay overlay; // 0x6080
    BcmPanelSlot slotsE[3]; // 0x65f0
    struct FrFontLineLayout* ownedLayout;          // 0x68f0
    u32 skillIconIndex;    // 0x68f4. Index returned by datGetSkillIconIndex for the highlighted usable skill / skill-card row; the draw uses atlas 6 frame (index + 0x20).
    u32 skillIconVisible;          // 0x68f8 // Provisional name: 'visible' is the reading of one drawing function, the flag is set only when the highlighted item is usable
    u8 pad_68fc[4];        // 0x68fc
    BcmPanelSlot slot6900; // 0x6900
    BcmPanelSlot slot6a00; // 0x6a00
    BcmPanelSlot slot6b00; // 0x6b00
    BcmPanelSlot slot6c00; // 0x6c00
    BcmPanelSingle single; // 0x6d00
    u32 extraRowCount;          // 0x7210 // Provisional name: only the operation list stores a nonzero value, so 'extra rows' is the reading of one list
    f32 weight;            // 0x7214
} BcmPanel;

#endif

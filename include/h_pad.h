#ifndef H_PAD_H
#define H_PAD_H

#include "Utils.h"
#include "rw/rwplcore.h"
#include "sce/libpad.h"

#define HPAD_BTN_L2       SCE_PADL2     // 0x01
#define HPAD_BTN_R2       SCE_PADR2     // 0x02
#define HPAD_BTN_L1       SCE_PADL1     // 0x04
#define HPAD_BTN_R1       SCE_PADR1     // 0x08
#define HPAD_BTN_TRIANGLE SCE_PADRup    // 0x10
#define HPAD_BTN_CIRCLE   SCE_PADRright // 0x20
#define HPAD_BTN_CROSS    SCE_PADRdown  // 0x40
#define HPAD_BTN_SQUARE   SCE_PADRleft  // 0x80
#define HPAD_BTN_SELECT   SCE_PADselect // 0x100
#define HPAD_BTN_L3       SCE_PADi      // 0x200
#define HPAD_BTN_R3       SCE_PADj      // 0x400
#define HPAD_BTN_START    SCE_PADstart  // 0x800
#define HPAD_BTN_UP       SCE_PADLup    // 0x1000
#define HPAD_BTN_RIGHT    SCE_PADLright // 0x2000
#define HPAD_BTN_DOWN     SCE_PADLdown  // 0x4000
#define HPAD_BTN_LEFT     SCE_PADLleft  // 0x8000
#define HPAD_BTN_DIRECTIONS (HPAD_BTN_UP | HPAD_BTN_RIGHT | HPAD_BTN_DOWN | HPAD_BTN_LEFT) // 0xf000

#define HPAD_CHKBTN_PRESSED(port, btns)     ((gPads[(port)].btn.pressed & (btns)) != 0)
#define HPAD_CHKBTN_JUSTPRESSED(port, btns) ((gPads[(port)].btn.justPressed & (btns)) != 0)
#define HPAD_CHKBTN_PREVPRESSED(port, btns) ((gPads[(port)].btn.previousPressed & (btns)) != 0)

typedef enum
{
    HPAD_PORT_1,
    HPAD_PORT_2,
    HPAD_PORT_MAX
} HPadPort;

typedef enum
{
    HPAD_STATE_INITIALIZING,
    HPAD_STATE_WAITING_FOR_MODE,
    HPAD_STATE_UNUSED_2, /* ordinal 2, kept: nothing stores or dispatches it in this polling machine (a successful mode request writes state 1; retail dispatches only 5 / 4 / 3 / 1 / 0) */
    HPAD_STATE_CONFIGURING_ACTUATORS,
    HPAD_STATE_WAITING_FOR_ACTUATORS,
    HPAD_STATE_READY
} HPadState;

// 8 bytes: the button sets of one pad (HPad.btn)
typedef struct HPadButtons
{
    u16 pressed;           // 0x00: buttons held this frame
    u16 justPressed;       // 0x02: buttons that became held this frame: pressed & (pressed ^ previousPressed)
    u16 previousPressed;   // 0x04: held set of the previous frame (H_Pad_Poll copies pressed here before it reads the report)
    u16 justPressedRepeat; // 0x06: justPressed plus the auto-repeat of the directions and the face / shoulder buttons (7 frames, then every 3)
} HPadButtons;

// 8 bytes: the virtual button sets of one pad (HPad.virtualBtn): the face buttons plus the left stick as directions.
// Same shape as HPadButtons shifted by one word: HPad.virtualPreviousPressed stands in for HPadButtons.previousPressed.
typedef struct HPadVirtualButtons
{
    u16 unused;            // 0x00: never read
    u16 pressed;           // 0x02: virtual buttons held this frame (face buttons and the stick as directions)
    u16 justPressed;       // 0x04: virtual buttons that became held: pressed & (pressed ^ HPad.virtualPreviousPressed)
    u16 justPressedRepeat; // 0x06: justPressed plus auto-repeat
} HPadVirtualButtons;

/* HPad::mainMode / requestedMainMode (H_Pad_Poll's INITIALIZING state switches on the requested one). Names and evidence: the w6-sys enum proposals and their review
 * (docs/notes/recovery-inventory-64.md); the scePadSetMainMode arguments are the libpad ones (mode 0 digital / 1 analog, lock 3 = SCE_PAD_MMODE_LOCK). */
typedef enum HPadMainMode
{
    HPAD_MODE_AS_IS = 0,          /* straight on to CONFIGURING_ACTUATORS without any scePadSetMainMode call */
    HPAD_MODE_DIGITAL = 1,        /* scePadSetMainMode(port, slot, 0, 0): digital, not locked */
    HPAD_MODE_DIGITAL_LOCKED = 2, /* scePadSetMainMode(port, slot, 0, 3): digital with the lock */
    HPAD_MODE_ANALOG_LOCKED = 3   /* scePadSetMainMode(port, slot, 1, 3): analog (DUALSHOCK) with the lock; H_Pad_Init requests it for both ports */
} HPadMainMode;

// 54 bytes
typedef struct HPad
{
    u16 mainMode;                    // 0x00: last requested pad main mode
    u16 state;                       // 0x02: HPadState
    u16 requestedMainMode;           // 0x04
    u16 pad_0006;                   // 0x06
    u16 port;                        // 0x08
    u16 slot;                        // 0x0a
    HPadButtons btn;                 // 0x0c: raw button state
    HPadVirtualButtons virtualBtn;   // 0x14: virtual button state
    u16 virtualPreviousPressed;      // 0x1c
    u8 lstickX;                      // 0x1e. 0..255, 128 centred
    u8 lstickY;                      // 0x1f
    u8 rstickX;                      // 0x20
    u8 rstickY;                      // 0x21
    u8 repeatTimer[12];              // 0x22
    u16 actuator0;                   // 0x2e
    u16 actuator1;                   // 0x30
    u16 lastRequestedActuator0;      // 0x32. Last attempted actuator value (0xffff sentinel from the init), cached before the request is submitted; the result is ignored, so no hardware acknowledgement is implied
    u16 lastRequestedActuator1;      // 0x34
} HPad;

typedef char HPadButtons_size_must_be_8[sizeof(HPadButtons) == 8 ? 1 : -1];
typedef char HPadVirtualButtons_size_must_be_8[sizeof(HPadVirtualButtons) == 8 ? 1 : -1];
typedef char HPad_size_must_be_0x36[sizeof(HPad) == 0x36 ? 1 : -1];

extern HPad gWorkPads[HPAD_PORT_MAX];
extern HPad gPads[HPAD_PORT_MAX];

void H_Pad_Init(void);
void H_Pad_Poll(HPad* pad);
void H_Pad_Update(void);
void H_Pad_UpdateButtonStates(HPadPort port);
void H_Pad_UpdatePhysicalButtonRepeat(HPadPort port, u16 buttons, s32 repeatIndex);
void H_Pad_UpdateDirectionalButtonRepeat(HPadPort port, u16 buttons, s32 repeatIndex);
void H_Pad_UpdateRumble(void);
void H_Pad_StartRumblePattern(s16 duration, s16 intensity, s16 onExtraTicks, s16 offExtraTicks);
void H_Pad_StopRumble(void);
void H_Pad_IgnoreRumbleCallback(s32 a, s32 b, s32 c, s32 d);

// 0x10 bytes. Raw allocation header preceding an aligned RW block.
typedef struct HPadRwAllocation
{
    u32 size;      // 0x00
    u32 alignment; // 0x04
    u32 serial;    // 0x08
    u32 hint;      // 0x0c
} HPadRwAllocation;

typedef char HPadRwAllocation_size_must_be_0x10[sizeof(HPadRwAllocation) == 0x10 ? 1 : -1];

// Four bytes immediately before an aligned RW allocation: the owning raw block.
typedef struct HPadRwAlignedPrefix
{
    void* allocation; // 0x00
} HPadRwAlignedPrefix;

typedef char HPadRwAlignedPrefix_size_must_be_0x04[sizeof(HPadRwAlignedPrefix) == 0x04 ? 1 : -1];

/* The RenderWare allocator's live byte count (H_ChkMem_RwAllocateRaw adds, H_ChkMem_RwFreeRaw subtracts). */
extern s32 gRwAllocatedBytes;               // 007cdeac

void H_ChkMem_RwFreeRaw(void* memory);
void* H_ChkMem_RwAllocateRaw(size_t size, RwUInt32 hint);
void* H_ChkMem_RwRealloc(void* memory, RwUInt32 newSize, RwUInt32 hint);
void* H_ChkMem_RwCalloc(RwUInt32 elementCount, RwUInt32 elementSize, RwUInt32 hint);
RwMemoryFunctions* H_ChkMem_GetRwMemoryFunctions(void);
void* H_ChkMem_RwMalloc(RwUInt32 size, RwUInt32 hint);
void H_ChkMem_RwFree(void* memory);

#endif
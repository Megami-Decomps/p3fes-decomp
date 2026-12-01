#include "h_pad.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Kernel/h_malloc.h"
#include "Kosaka/k_assert.h"
#include "Main/g_data.h"
#include "temporary.h"

#define HPAD_PAD_STATE_FIND_CTP1 2
#define HPAD_PAD_STATE_STABLE    6

extern s32 scePadGetState(s32 port, s32 slot);
extern s32 scePadSetMainMode(s32 port, s32 slot, s32 mode, s32 lock);
extern s32 scePadInfoAct(s32 port, s32 slot, s32 actuator, s32 command);
extern s32 scePadSetActAlign(s32 port, s32 slot, u8* align);
extern s32 scePadGetReqState(s32 port, s32 slot);
extern s32 scePadRead(s32 port, s32 slot, u8* data);
extern s32 scePadSetActDirect(s32 port, s32 slot, u8* data);
extern void func_00520748(void* memory);
extern s32 printf(const char* format, ...);
extern const char D_005CEAE0_sda[] __attribute__((section(".sdata")));

HPad gWorkPads[HPAD_PORT_MAX]; // 007e09b0
HPad gPads[HPAD_PORT_MAX];     // 007e0940

static u_long128 sAddrPort1[scePadDmaBufferMax] __attribute__((aligned(64))); // 007e0840
static u_long128 sAddrPort2[scePadDmaBufferMax] __attribute__((aligned(64))); // 007e0740
static u8 sRDataPort1[32]; // 007e0700
static u8 sActAlign[6] = { 0, 1, 0xff, 0xff, 0xff, 0xff }; // 007cb270. Actuator alignment table for scePadSetActAlign

static s16 sRumbleState;
static s16 sRumbleIntensity; // low byte is the motor strength
static s16 sRumblePhase;
static s16 sRumbleOffFrames;
static s16 sRumbleOnFrames;
static s16 sRumbleCadence;
static s16 sRumbleDuration;

/* Removing this loses FUN_00103000 (MATCH nd0 -> MISMATCH nd48) - measured W161. */
#pragma opt_loop_invariants on
// FUN_00103000 MATCHING
void H_Pad_Init(void)
{
    s32 i;

    memset(((HPad*)gWorkPads) + HPAD_PORT_1, 0, sizeof(HPad));
    memset(((HPad*)gWorkPads) + HPAD_PORT_2, 0, sizeof(HPad));
    memset(((HPad*)gPads) + HPAD_PORT_1, 0, sizeof(HPad));
    memset(((HPad*)gPads) + HPAD_PORT_2, 0, sizeof(HPad));

    scePadInit(0);
    scePadPortOpen(HPAD_PORT_1, 0, (u_long128*)sAddrPort1);
    scePadPortOpen(HPAD_PORT_2, 0, (u_long128*)sAddrPort2);
    i = 0;

    for (; i < HPAD_PORT_MAX; i++)
    {
        ((HPad*)gWorkPads)[i].port = i;
        ((HPad*)gWorkPads)[i].slot = 0;
        ((HPad*)gWorkPads)[i].state = HPAD_STATE_INITIALIZING;
        ((HPad*)gWorkPads)[i].mainMode = 0;
        ((HPad*)gWorkPads)[i].requestedMainMode = 3;
    }
}
#pragma opt_loop_invariants reset

/* Residual (11 edit instructions, 283/283 instructions): retail stores the two inverted button bytes into a two-byte stack object
 * (`sb 0x40($sp)`, `sb 0x41($sp)`) and reloads it with one `lhu`; the arithmetic assembly below keeps them in registers (sll/or)
 * and shifts the locals' stack slots by 8 bytes. The 0-edit spelling was a local `union { u16 value; u8 bytes[2]; }` written
 * through `bytes[1]`/`bytes[0]` and read through `value`: a byte/halfword dual view of one object, so it is not the honest body. */
// FUN_00103110 NONMATCHING
void H_Pad_Poll(HPad* pad)
{
    u16 mainMode;
    s32 padState;
    s32 requestState;
    s32 port;
    s32 slot;
    s32 hasDigitalInput;
    s32 hasAnalogSticks;
    u16 actuator0;
    u16 actuator1;

    sRDataPort1[0] = 0xFF;
    port = pad->port;
    slot = pad->slot;
    padState = scePadGetState(port, slot);

    switch (pad->state)
    {
    case HPAD_STATE_INITIALIZING:
        if (padState == HPAD_PAD_STATE_FIND_CTP1 || padState == HPAD_PAD_STATE_STABLE)
        {
            pad->appliedActuator0 = 0xFFFF;
            pad->appliedActuator1 = 0xFFFF;
            mainMode = pad->requestedMainMode;
            pad->mainMode = mainMode;
            switch (mainMode)
            {
            case 0:
                pad->state = HPAD_STATE_CONFIGURING_ACTUATORS;
                break;

            case 1:
                if (padState == HPAD_PAD_STATE_STABLE)
                {
                    if (scePadSetMainMode(port, slot, 0, 0) == 1)
                    {
                        pad->state = HPAD_STATE_WAITING_FOR_MODE;
                    }
                }
                else
                {
                    pad->state = HPAD_STATE_CONFIGURING_ACTUATORS;
                }
                break;

            case 2:
                if (padState == HPAD_PAD_STATE_STABLE)
                {
                    if (scePadSetMainMode(port, slot, 0, 3) == 1)
                    {
                        pad->state = HPAD_STATE_WAITING_FOR_MODE;
                    }
                }
                else
                {
                    pad->state = HPAD_STATE_CONFIGURING_ACTUATORS;
                }
                break;

            case 3:
                if (padState == HPAD_PAD_STATE_STABLE)
                {
                    if (scePadSetMainMode(port, slot, 1, 3) == 1)
                    {
                        pad->state = HPAD_STATE_WAITING_FOR_MODE;
                    }
                }
                else
                {
                    pad->state = HPAD_STATE_CONFIGURING_ACTUATORS;
                }
                break;
            }
        }
        break;

    case HPAD_STATE_WAITING_FOR_MODE:
        if (padState == HPAD_PAD_STATE_STABLE)
        {
            pad->state = HPAD_STATE_CONFIGURING_ACTUATORS;
        }
        else if (padState != 5)
        {
            pad->state = HPAD_STATE_INITIALIZING;
        }
        break;

    case HPAD_STATE_CONFIGURING_ACTUATORS:
        if (scePadInfoAct(port, slot, -1, 0) == 0)
        {
            pad->state = HPAD_STATE_READY;
        }
        else if (scePadSetActAlign(port, slot, sActAlign) != 0)
        {
            pad->state = HPAD_STATE_WAITING_FOR_ACTUATORS;
        }
        break;

    case HPAD_STATE_WAITING_FOR_ACTUATORS:
        requestState = scePadGetReqState(port, slot);
        switch (requestState)
        {
        case 1:
            pad->state = HPAD_STATE_CONFIGURING_ACTUATORS;
            break;
        case 0:
            pad->state = HPAD_STATE_READY;
            break;
        }
        break;

    case HPAD_STATE_READY:
        if (padState != HPAD_PAD_STATE_FIND_CTP1 && padState != HPAD_PAD_STATE_STABLE)
        {
            pad->state = HPAD_STATE_INITIALIZING;
        }
        else if (pad->mainMode != pad->requestedMainMode)
        {
            pad->state = HPAD_STATE_INITIALIZING;
        }
        else
        {
            scePadRead(port, slot, sRDataPort1);
            actuator0 = pad->actuator0;
            actuator1 = pad->actuator1;
            if (actuator0 != pad->appliedActuator0 || actuator1 != pad->appliedActuator1)
            {
                u8 actuatorData[6];

                pad->appliedActuator0 = actuator0;
                pad->appliedActuator1 = actuator1;
                actuatorData[0] = actuator0;
                actuatorData[1] = actuator1;
                scePadSetActDirect(port, slot, actuatorData);
            }
        }
        break;
    }

    hasAnalogSticks = 0;
    hasDigitalInput = 0;
    if (sRDataPort1[0] == 0)
    {
        switch (sRDataPort1[1])
        {
        case 'A':
            hasDigitalInput = 1;
            break;

        case 's':
            hasDigitalInput = 1;
            hasAnalogSticks = 1;
            break;

        case 'y':
            hasDigitalInput = 1;
            hasAnalogSticks = 1;
            break;
        }
    }
    pad->btn[0].released = pad->btn[0].pressed;
    pad->virtualPreviousPressed = pad->btn[1].justPressed;

    if (hasDigitalInput != 0)
    {
        pad->btn[0].pressed = (u8)~sRDataPort1[2] << 8 | (u8)~sRDataPort1[3];
    }
    else
    {
        pad->btn[0].pressed = 0;
        pad->btn[0].released = 0;
    }

    if (hasAnalogSticks != 0)
    {
        pad->rstickX = sRDataPort1[4];
        pad->rstickY = sRDataPort1[5];
        pad->lstickX = sRDataPort1[6];
        pad->lstickY = sRDataPort1[7];
    }
    else
    {
        pad->rstickX = 128;
        pad->rstickY = 128;
        pad->lstickX = 128;
        pad->lstickY = 128;
        pad->btn[1].justPressed = 0;
        pad->virtualPreviousPressed = 0;
    }
}

// FUN_00103580
void H_Pad_Update(void)
{
    HPadPort port;

    for (port = HPAD_PORT_1; port < HPAD_PORT_MAX; port++)
    {
        H_Pad_Poll(&gWorkPads[port]);
        H_Pad_UpdateButtonStates(port);
    }

    gWorkPads[HPAD_PORT_2].btn[0].pressed = 0;
    gWorkPads[HPAD_PORT_2].btn[0].justPressed = 0;
    gWorkPads[HPAD_PORT_2].btn[1].justPressed = 0;
    gWorkPads[HPAD_PORT_2].btn[1].released = 0;
    gWorkPads[HPAD_PORT_2].btn[0].justReleased = 0;
    gWorkPads[HPAD_PORT_2].lstickX = 0x80;
    gWorkPads[HPAD_PORT_2].lstickY = 0x80;
    gWorkPads[HPAD_PORT_2].rstickX = 0x80;
    gWorkPads[HPAD_PORT_2].rstickY = 0x80;
    H_Pad_UpdateRumble();
}

// FUN_00103650
void H_Pad_UpdateButtonStates(HPadPort port)
{

    gWorkPads[port].btn[1].justPressed = gWorkPads[port].btn[0].pressed & 0xF0;
    if ((u8)gWorkPads[port].lstickX > 0xC0)
    {
        gWorkPads[port].btn[1].justPressed |= HPAD_BTN_RIGHT;
    }
    if ((u8)gWorkPads[port].lstickX < 0x40)
    {
        gWorkPads[port].btn[1].justPressed |= HPAD_BTN_LEFT;
    }
    if ((u8)gWorkPads[port].lstickY > 0xC0)
    {
        gWorkPads[port].btn[1].justPressed |= HPAD_BTN_DOWN;
    }
    if ((u8)gWorkPads[port].lstickY < 0x40)
    {
        gWorkPads[port].btn[1].justPressed |= HPAD_BTN_UP;
    }

    gWorkPads[port].btn[0].justPressed =
        gWorkPads[port].btn[0].pressed &
        (gWorkPads[port].btn[0].pressed ^ gWorkPads[port].btn[0].released);
    gWorkPads[port].btn[1].released =
        gWorkPads[port].btn[1].justPressed &
        (gWorkPads[port].btn[1].justPressed ^ gWorkPads[port].virtualPreviousPressed);
    gWorkPads[port].btn[0].justReleased = gWorkPads[port].btn[0].justPressed;
    gWorkPads[port].btn[1].justReleased = gWorkPads[port].btn[1].released;

    H_Pad_UpdateDirectionalButtonRepeat(port, HPAD_BTN_UP, 0);
    H_Pad_UpdateDirectionalButtonRepeat(port, HPAD_BTN_DOWN, 1);
    H_Pad_UpdateDirectionalButtonRepeat(port, HPAD_BTN_LEFT, 2);
    H_Pad_UpdateDirectionalButtonRepeat(port, HPAD_BTN_RIGHT, 3);
    H_Pad_UpdateFaceButtonRepeat(port, HPAD_BTN_L1, 4);
    H_Pad_UpdateFaceButtonRepeat(port, HPAD_BTN_L2, 5);
    H_Pad_UpdateFaceButtonRepeat(port, HPAD_BTN_R1, 6);
    H_Pad_UpdateFaceButtonRepeat(port, HPAD_BTN_R2, 7);
    H_Pad_UpdateFaceButtonRepeat(port, HPAD_BTN_CROSS, 8);
    H_Pad_UpdateFaceButtonRepeat(port, HPAD_BTN_CIRCLE, 9);
    H_Pad_UpdateFaceButtonRepeat(port, HPAD_BTN_TRIANGLE, 10);
    H_Pad_UpdateFaceButtonRepeat(port, HPAD_BTN_SQUARE, 11);
}

// FUN_001038D0
void H_Pad_UpdateFaceButtonRepeat(HPadPort port, u16 buttons, s32 repeatIndex)
{
    if ((gWorkPads[port].btn[0].justPressed & buttons) != 0)
    {
        gWorkPads[port].repeatTimer[repeatIndex] = 7;
    }
    else if ((gWorkPads[port].btn[0].pressed & buttons) != 0)
    {
        gWorkPads[port].repeatTimer[repeatIndex]--;
        if (gWorkPads[port].repeatTimer[repeatIndex] == 0)
        {
            gWorkPads[port].btn[0].justReleased |= buttons;
            gWorkPads[port].repeatTimer[repeatIndex] = 3;
        }
    }
}

// FUN_00103990
void H_Pad_UpdateDirectionalButtonRepeat(HPadPort port, u16 buttons, s32 repeatIndex)
{
    if ((gWorkPads[port].btn[0].justPressed & buttons) != 0)
    {
        gWorkPads[port].repeatTimer[repeatIndex] = 7;
    }
    else if ((gWorkPads[port].btn[0].pressed & buttons) != 0)
    {
        gWorkPads[port].repeatTimer[repeatIndex]--;
        if (gWorkPads[port].repeatTimer[repeatIndex] == 0)
        {
            gWorkPads[port].btn[0].justReleased |= buttons;
            gWorkPads[port].repeatTimer[repeatIndex] = 3;
        }
    }

    if ((gWorkPads[port].btn[1].released & buttons) != 0)
    {
        gWorkPads[port].repeatTimer[repeatIndex] = 7;
    }
    else if ((gWorkPads[port].btn[1].justPressed & buttons) != 0)
    {
        gWorkPads[port].repeatTimer[repeatIndex]--;
        if (gWorkPads[port].repeatTimer[repeatIndex] == 0)
        {
            gWorkPads[port].btn[1].justReleased |= buttons;
            gWorkPads[port].repeatTimer[repeatIndex] = 3;
        }
    }
}

/* measured: H_Pad_UpdateRumble 23 -> 0 edits with a signed byte local read from the s16 and stored through (u8): retail loads the byte
 * into $v1 and copies it to $a0 before the two motor stores (an unsigned byte local, a u16/u32 local, the union view and every pragma
 * fold the copy away). */
// FUN_00103B10
void H_Pad_UpdateRumble(void)
{
    switch (sRumbleState)
    {
    case 0:
        sRumbleDuration = 0;
        sRumbleOnFrames = 0;
        sRumbleIntensity = 0;
        ((HPad*)gWorkPads)[HPAD_PORT_1].actuator0 = 0;
        ((HPad*)gWorkPads)[HPAD_PORT_1].actuator1 = 0;
        sRumbleState++;
        break;

    case 1:
        ((HPad*)gWorkPads)[HPAD_PORT_1].actuator0 = 0;
        ((HPad*)gWorkPads)[HPAD_PORT_1].actuator1 = 0;
        break;

    case 2:
        if (sRumbleDuration == 0)
        {
            sRumbleState = 1;
            break;
        }
        if (sRumbleCadence == 0)
        {
            if (sRumblePhase == 0)
            {
                s8 intensity;

                intensity = sRumbleIntensity;
                ((HPad*)gWorkPads)[HPAD_PORT_1].actuator0 = (u8)intensity;
                ((HPad*)gWorkPads)[HPAD_PORT_1].actuator1 = (u8)intensity;
                sRumbleCadence = sRumbleOnFrames;
                sRumblePhase = 1;
            }
            else
            {
                ((HPad*)gWorkPads)[HPAD_PORT_1].actuator0 = 0;
                ((HPad*)gWorkPads)[HPAD_PORT_1].actuator1 = 0;
                sRumbleCadence = sRumbleOffFrames;
                sRumblePhase = 0;
            }
        }
        else
        {
            sRumbleCadence--;
        }
        sRumbleDuration--;
        break;
    }
}

// FUN_00103C30
void H_Pad_StartRumblePattern(s16 duration, s16 intensity, s16 onFrames, s16 offFrames)
{
    if (datGetFlag(0x183) == 1)
    {
        sRumbleDuration = duration;
        sRumbleCadence = 0;
        sRumbleOnFrames = onFrames;
        sRumbleOffFrames = offFrames;
        sRumbleIntensity = intensity;
        sRumbleState = 2;
        sRumblePhase = 0;
    }
}

// FUN_00103CB0
void H_Pad_StopRumble(void)
{
    sRumbleDuration = 0;
    sRumbleCadence = 0;
    sRumbleOnFrames = 0;
    sRumbleOffFrames = 0;
    sRumbleIntensity = 0;
    sRumbleState = HPAD_STATE_WAITING_FOR_MODE;
    sRumblePhase = 0;
    gWorkPads[HPAD_PORT_1].actuator0 = 0;
    gWorkPads[HPAD_PORT_1].actuator1 = 0;
}

// FUN_00103CF0
void H_Pad_IgnoreRumbleCallback(s32 a, s32 b, s32 c, s32 d)
{
}

// FUN_00103D00
void H_Pad_RwFreeRaw(void* memory)
{
    HPadRwAllocation* allocation;
    u32 size;
    u32 hint;
    s32 intrState;

    if (memory == NULL)
    {
        return;
    }

    allocation = (HPadRwAllocation*)memory - 1;
    size = allocation->size;
    hint = allocation->hint;
    gRwAllocatedBytes -= size;
    intrState = func_0050d3a0();
    if (hint != 0)
    {
        memset(allocation, 0, size);
    }
    func_00520748(allocation);
    if (intrState != 0)
    {
        func_0050d3f0();
    }
}


/* W389 residual: callee-saved register-coloring cycle (retail keeps intrState in $s1/copySize in $s0; candidate swaps them). Baseline nd=6/object=228/window=240; propagation off worsened nd=13, the other singles and all pairs were neutral; declaration and type swaps were neutral. */


// Previous body omitted retail's debug-name checks (two kwlnTaskGetUpdating
// + strcmp guards bracketing the allocation) and the interrupt-disable
// pair around H_Pad_RwAllocateRaw. That callee was also missing its real
// second parameter (hint) - added as an unused param (its body never
// reads it) since the caller passes it in $a1 per retail. obj 88B->312B/
// 320B; residual is a small OR-condition register-choice floor.


#include "h_pad.h"
#include "Kernel/Kwln/kwlnTask.h"
#include "Kernel/h_malloc.h"
#include "Kosaka/k_assert.h"
#include "Main/g_data.h"
#include "temporary.h"
#include "sceCalls.h"
#include "g_flags.h"

#define HPAD_PAD_STATE_FIND_CTP1 2
#define HPAD_PAD_STATE_STABLE    6

extern s32 scePadGetState(s32 port, s32 slot);
extern s32 scePadSetMainMode(s32 port, s32 slot, s32 mode, s32 lock);
extern s32 scePadInfoAct(s32 port, s32 slot, s32 actuator, s32 command);
extern s32 scePadSetActAlign(s32 port, s32 slot, u8* align);
extern s32 scePadGetReqState(s32 port, s32 slot);
extern s32 scePadRead(s32 port, s32 slot, u8* data);
extern s32 scePadSetActDirect(s32 port, s32 slot, u8* data);
extern s32 printf(const char* format, ...);

HPad gWorkPads[HPAD_PORT_MAX]; // 007e09b0
HPad gPads[HPAD_PORT_MAX];     // 007e0940

static u_long128 sAddrPort1[scePadDmaBufferMax] __attribute__((aligned(64))); // 007e0840
static u_long128 sAddrPort2[scePadDmaBufferMax] __attribute__((aligned(64))); // 007e0740
static u8 sPadReportBuffer[32]; // 007e0700. Shared scratch buffer of the pad report for the port / slot being polled (decoded after scePadRead); the DMA buffers are sAddrPort1 / sAddrPort2
static u8 sActAlign[6] = { 0, 1, 0xff, 0xff, 0xff, 0xff }; // 007cb270. Actuator alignment table for scePadSetActAlign

static s16 sRumbleState;
static s16 sRumbleIntensity; // low byte is the motor strength
static s16 sRumblePhase;
static s16 sRumbleOffExtraTicks; // extra updates of the off phase: a phase of N >= 0 lasts N + 1 updates (the cadence counts down N, then switches), cut short by the duration
static s16 sRumbleOnExtraTicks;  // extra updates of the on phase, the same rule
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
    scePadPortOpen(HPAD_PORT_1, 0, sAddrPort1);
    scePadPortOpen(HPAD_PORT_2, 0, sAddrPort2);
    i = 0;

    for (; i < HPAD_PORT_MAX; i++)
    {
        ((HPad*)gWorkPads)[i].port = i;
        ((HPad*)gWorkPads)[i].slot = 0;
        ((HPad*)gWorkPads)[i].state = HPAD_STATE_INITIALIZING;
        ((HPad*)gWorkPads)[i].mainMode = HPAD_MODE_AS_IS;
        ((HPad*)gWorkPads)[i].requestedMainMode = HPAD_MODE_ANALOG_LOCKED;
    }
}
#pragma opt_loop_invariants reset

/* The inverted button bytes of the pad report (rdata[2] high, rdata[3] low) as the halfword the pad state keeps. */
typedef union HPadButtonPair /* packed: sb .bytes[1] at 0x1034d4 and .bytes[0] at 0x1034e4; lhu .word at 0x1034e8 (H_Pad_Poll) */ {
    u16 word;
    u8 bytes[2];
} HPadButtonPair;

/* Polls one pad: runs the connection state machine (find controller, request main mode, configure actuators, ready)
 * and, once ready, reads the report, applies changed rumble values, stores the held buttons (keeping the previous
 * set) and the stick bytes or neutral values. */
// FUN_00103110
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

    sPadReportBuffer[0] = 0xFF;
    port = pad->port;
    slot = pad->slot;
    padState = scePadGetState(port, slot);

    switch (pad->state)
    {
    case HPAD_STATE_INITIALIZING:
        if (padState == HPAD_PAD_STATE_FIND_CTP1 || padState == HPAD_PAD_STATE_STABLE)
        {
            pad->lastRequestedActuator0 = 0xFFFF;
            pad->lastRequestedActuator1 = 0xFFFF;
            mainMode = pad->requestedMainMode;
            pad->mainMode = mainMode;
            switch (mainMode)
            {
            case HPAD_MODE_AS_IS:
                pad->state = HPAD_STATE_CONFIGURING_ACTUATORS;
                break;

            case HPAD_MODE_DIGITAL:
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

            case HPAD_MODE_DIGITAL_LOCKED:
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

            case HPAD_MODE_ANALOG_LOCKED:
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
            scePadRead(port, slot, sPadReportBuffer);
            actuator0 = pad->actuator0;
            actuator1 = pad->actuator1;
            if (actuator0 != pad->lastRequestedActuator0 || actuator1 != pad->lastRequestedActuator1)
            {
                u8 actuatorData[6];

                pad->lastRequestedActuator0 = actuator0;
                pad->lastRequestedActuator1 = actuator1;
                actuatorData[0] = actuator0;
                actuatorData[1] = actuator1;
                scePadSetActDirect(port, slot, actuatorData);
            }
        }
        break;
    }

    hasAnalogSticks = 0;
    hasDigitalInput = 0;
    if (sPadReportBuffer[0] == 0)
    {
        switch (sPadReportBuffer[1])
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
    pad->btn.previousPressed = pad->btn.pressed;
    pad->virtualPreviousPressed = pad->virtualBtn.pressed;

    if (hasDigitalInput != 0)
    {
        HPadButtonPair buttons;

        buttons.bytes[1] = ~sPadReportBuffer[2];
        buttons.bytes[0] = ~sPadReportBuffer[3];
        pad->btn.pressed = buttons.word;
    }
    else
    {
        pad->btn.pressed = 0;
        pad->btn.previousPressed = 0;
    }

    if (hasAnalogSticks != 0)
    {
        pad->rstickX = sPadReportBuffer[4];
        pad->rstickY = sPadReportBuffer[5];
        pad->lstickX = sPadReportBuffer[6];
        pad->lstickY = sPadReportBuffer[7];
    }
    else
    {
        pad->rstickX = 128;
        pad->rstickY = 128;
        pad->lstickX = 128;
        pad->lstickY = 128;
        pad->virtualBtn.pressed = 0;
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

    gWorkPads[HPAD_PORT_2].btn.pressed = 0;
    gWorkPads[HPAD_PORT_2].btn.justPressed = 0;
    gWorkPads[HPAD_PORT_2].virtualBtn.pressed = 0;
    gWorkPads[HPAD_PORT_2].virtualBtn.justPressed = 0;
    gWorkPads[HPAD_PORT_2].btn.justPressedRepeat = 0;
    gWorkPads[HPAD_PORT_2].lstickX = 0x80;
    gWorkPads[HPAD_PORT_2].lstickY = 0x80;
    gWorkPads[HPAD_PORT_2].rstickX = 0x80;
    gWorkPads[HPAD_PORT_2].rstickY = 0x80;
    H_Pad_UpdateRumble();
}

/* Builds the frame's button events of one port: the virtual set (face buttons plus the LEFT stick as directions), the new
 * presses of the held set and of the virtual set, then the auto-repeat for the four directions and eight face /
 * shoulder buttons. */
// FUN_00103650
void H_Pad_UpdateButtonStates(HPadPort port)
{

    gWorkPads[port].virtualBtn.pressed = gWorkPads[port].btn.pressed & 0xF0;
    if ((u8)gWorkPads[port].lstickX > 0xC0)
    {
        gWorkPads[port].virtualBtn.pressed |= HPAD_BTN_RIGHT;
    }
    if ((u8)gWorkPads[port].lstickX < 0x40)
    {
        gWorkPads[port].virtualBtn.pressed |= HPAD_BTN_LEFT;
    }
    if ((u8)gWorkPads[port].lstickY > 0xC0)
    {
        gWorkPads[port].virtualBtn.pressed |= HPAD_BTN_DOWN;
    }
    if ((u8)gWorkPads[port].lstickY < 0x40)
    {
        gWorkPads[port].virtualBtn.pressed |= HPAD_BTN_UP;
    }

    gWorkPads[port].btn.justPressed =
        gWorkPads[port].btn.pressed &
        (gWorkPads[port].btn.pressed ^ gWorkPads[port].btn.previousPressed);
    gWorkPads[port].virtualBtn.justPressed =
        gWorkPads[port].virtualBtn.pressed &
        (gWorkPads[port].virtualBtn.pressed ^ gWorkPads[port].virtualPreviousPressed);
    gWorkPads[port].btn.justPressedRepeat = gWorkPads[port].btn.justPressed;
    gWorkPads[port].virtualBtn.justPressedRepeat = gWorkPads[port].virtualBtn.justPressed;

    H_Pad_UpdateDirectionalButtonRepeat(port, HPAD_BTN_UP, 0);
    H_Pad_UpdateDirectionalButtonRepeat(port, HPAD_BTN_DOWN, 1);
    H_Pad_UpdateDirectionalButtonRepeat(port, HPAD_BTN_LEFT, 2);
    H_Pad_UpdateDirectionalButtonRepeat(port, HPAD_BTN_RIGHT, 3);
    H_Pad_UpdatePhysicalButtonRepeat(port, HPAD_BTN_L1, 4);
    H_Pad_UpdatePhysicalButtonRepeat(port, HPAD_BTN_L2, 5);
    H_Pad_UpdatePhysicalButtonRepeat(port, HPAD_BTN_R1, 6);
    H_Pad_UpdatePhysicalButtonRepeat(port, HPAD_BTN_R2, 7);
    H_Pad_UpdatePhysicalButtonRepeat(port, HPAD_BTN_CROSS, 8);
    H_Pad_UpdatePhysicalButtonRepeat(port, HPAD_BTN_CIRCLE, 9);
    H_Pad_UpdatePhysicalButtonRepeat(port, HPAD_BTN_TRIANGLE, 10);
    H_Pad_UpdatePhysicalButtonRepeat(port, HPAD_BTN_SQUARE, 11);
}

/* Auto-repeat of one PHYSICAL button (the shoulder buttons and the four face buttons of H_Pad_UpdateButtonStates): 7 updates after the press, then every
 * 3; touches only the real set (btn), unlike the virtual path of H_Pad_UpdateDirectionalButtonRepeat. */
// FUN_001038D0
void H_Pad_UpdatePhysicalButtonRepeat(HPadPort port, u16 buttons, s32 repeatIndex)
{
    if ((gWorkPads[port].btn.justPressed & buttons) != 0)
    {
        gWorkPads[port].repeatTimer[repeatIndex] = 7;
    }
    else if ((gWorkPads[port].btn.pressed & buttons) != 0)
    {
        gWorkPads[port].repeatTimer[repeatIndex]--;
        if (gWorkPads[port].repeatTimer[repeatIndex] == 0)
        {
            gWorkPads[port].btn.justPressedRepeat |= buttons;
            gWorkPads[port].repeatTimer[repeatIndex] = 3;
        }
    }
}

/* Auto-repeat of one direction for both the real and the virtual button set (the virtual set derives its directions from the LEFT stick,
 * independently of the real buttons). For one source the repeat bit is set 7 updates after the first press, then every 3 updates; the two sets
 * share one timer, so both held together decrement it twice per update (7, 5, 3, 1, then repeat): not invariant frame counts. */
// FUN_00103990
void H_Pad_UpdateDirectionalButtonRepeat(HPadPort port, u16 buttons, s32 repeatIndex)
{
    if ((gWorkPads[port].btn.justPressed & buttons) != 0)
    {
        gWorkPads[port].repeatTimer[repeatIndex] = 7;
    }
    else if ((gWorkPads[port].btn.pressed & buttons) != 0)
    {
        gWorkPads[port].repeatTimer[repeatIndex]--;
        if (gWorkPads[port].repeatTimer[repeatIndex] == 0)
        {
            gWorkPads[port].btn.justPressedRepeat |= buttons;
            gWorkPads[port].repeatTimer[repeatIndex] = 3;
        }
    }

    if ((gWorkPads[port].virtualBtn.justPressed & buttons) != 0)
    {
        gWorkPads[port].repeatTimer[repeatIndex] = 7;
    }
    else if ((gWorkPads[port].virtualBtn.pressed & buttons) != 0)
    {
        gWorkPads[port].repeatTimer[repeatIndex]--;
        if (gWorkPads[port].repeatTimer[repeatIndex] == 0)
        {
            gWorkPads[port].virtualBtn.justPressedRepeat |= buttons;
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
        sRumbleOnExtraTicks = 0;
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
                sRumbleCadence = sRumbleOnExtraTicks;
                sRumblePhase = 1;
            }
            else
            {
                ((HPad*)gWorkPads)[HPAD_PORT_1].actuator0 = 0;
                ((HPad*)gWorkPads)[HPAD_PORT_1].actuator1 = 0;
                sRumbleCadence = sRumbleOffExtraTicks;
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
void H_Pad_StartRumblePattern(s16 duration, s16 intensity, s16 onExtraTicks, s16 offExtraTicks)
{
    if (datGetFlag(FLG_OPT_VIBRATION) == 1)
    {
        sRumbleDuration = duration;
        sRumbleCadence = 0;
        sRumbleOnExtraTicks = onExtraTicks;
        sRumbleOffExtraTicks = offExtraTicks;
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
    sRumbleOnExtraTicks = 0;
    sRumbleOffExtraTicks = 0;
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


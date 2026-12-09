/* Stick heading of the field pad (K_FldStick_GetHeading), 0x001b02c0..0x001b0710.
 * Split from k_fldFrame.c: retail reads 57.295776f (radians to degrees) from its own pool slot, 0x007cb114, while the mover code
 * of k_fldFrame.c (K_FldFrame_UpdateCollisMoverTask) reads the same value from 0x007cafa0. A translation unit pools one slot per value, so the two functions
 * are in different units (docs/tu_split.md, section 9). The retail file name is not known; P4 has the twin FldEvent_GetStickHeading. */
#include "rw/rwplcore.h"
#include "rw/rwcore.h"
#include "libm.h"
#include "h_pad.h"

/* The lstickY and button reads go through an unsigned copy of the pad index (`port`, retail's P4 sibling FldEvent_GetStickHeading keeps an unsigned
 * offset for those two reads), the lstickX read through `padIndex` itself: the signedness keeps the two `padIndex * 0x36` products apart, so retail's
 * button word reuses the first product's register and the lstickX product is formed again (17 -> 0 edit instructions). */
// FUN_001b02c0
f32 K_FldStick_GetHeading(s32 padIndex, s32 stickIndex)
{
    RwV3d normalized;
    RwV3d input = {0};
    u16 buttons;
    u32 port;
    f32 result;

    result = 0.0f;
    if (stickIndex == 0)
    {
        port = padIndex;
        input.z = (f32)gPads[port].lstickY - 128.0f;
        buttons = gPads[port].btn[0].pressed;
        if (buttons & HPAD_BTN_UP)
        {
            input.z = -128.0f;
        }
        else if (buttons & HPAD_BTN_DOWN)
        {
            input.z = 128.0f;
        }
        if ((buttons & (HPAD_BTN_LEFT | HPAD_BTN_RIGHT)) && !(input.z < -48.0f) && (input.z <= 48.0f))
        {
            input.z = 0.0f;
        }
        input.x = (f32)gPads[padIndex].lstickX - 128.0f;
        if (buttons & HPAD_BTN_LEFT)
        {
            input.x = -128.0f;
        }
        else if (buttons & HPAD_BTN_RIGHT)
        {
            input.x = 128.0f;
        }
        if ((buttons & (HPAD_BTN_UP | HPAD_BTN_DOWN)) && !(input.x < -48.0f) && (input.x <= 48.0f))
        {
            input.x = 0.0f;
        }
    }
    else
    {
        input.z = (f32)gPads[padIndex].rstickY - 128.0f;
        if (!(input.z < -48.0f) && (input.z <= 48.0f))
        {
            input.z = 0.0f;
        }
        input.x = (f32)gPads[padIndex].rstickX - 128.0f;
        if (!(input.x < -48.0f) && (input.x <= 48.0f))
        {
            input.x = 0.0f;
        }
    }
    if ((input.z < -48.0f) || !(input.z <= 48.0f) || (input.x < -48.0f) || !(input.x <= 48.0f))
    {
        RwV3dNormalize(&normalized, &input);
        result = acosf(normalized.z / sqrtf(normalized.x * normalized.x + normalized.z * normalized.z));
        result *= 57.295776f;
        if (normalized.x < 0.0f)
        {
            result = 360.0f - result;
        }
        result += 180.0f;
        if (!(result <= 360.0f))
        {
            result -= 360.0f;
        }
    }
    return result;
}

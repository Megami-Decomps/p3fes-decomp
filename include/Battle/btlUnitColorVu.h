#ifndef BTLUNITCOLORVU_H
#define BTLUNITCOLORVU_H

#include "effect_vu0_internal.h"

extern f32 gColorByteToUnitScale;  // 1/255 channel normalization

/* fixed-register idiom: the packed RGBA pipelines at 00285A7C and 00285BAC
 * use $2 for every unpack and pack transfer; constrained GPRs left nd 124.
 * Share the VU0 blend between the independently timed RGB and alpha passes. */
static inline u32 btlUnitBlendPacketColor(const u32* from, const u32* to, f32 factor)
{
    u32 target = *to;
    const u32* targetColor = &target;
    u32 start;
    u32 result;
    f32 channelScale = gColorByteToUnitScale;

    __asm__ volatile(
        "lw $2, 0(%0)\n"
        "pextlb $2, $zero, $2\n"
        "pextlh $2, $zero, $2\n"
        "qmtc2.ni $2, $vf11\n"
        "vitof0.xyzw $vf11, $vf11\n"
        "mfc1 $2, %2\n"
        "nop\n"
        "qmtc2.ni $2, $vf2\n"
        "vmulx.xyzw $vf11, $vf11, $vf2x\n"
        : : "r"(targetColor), "m"(target), "f"(channelScale) : "$2", "$vf2", "$vf11");
    start = *from;
    __asm__ volatile(
        "lw $2, 0(%0)\n"
        "pextlb $2, $zero, $2\n"
        "pextlh $2, $zero, $2\n"
        "qmtc2.ni $2, $vf10\n"
        "vitof0.xyzw $vf10, $vf10\n"
        "mfc1 $2, %2\n"
        "nop\n"
        "qmtc2.ni $2, $vf2\n"
        "vmulx.xyzw $vf10, $vf10, $vf2x\n"
        : : "r"(&start), "m"(start), "f"(channelScale) : "$2", "$vf2", "$vf10");
    effectVuScaleFloat10(1.0f - factor);
    effectVuScaleFloat11(factor);
    __asm__ volatile("vadd.xyzw $vf10, $vf10, $vf11" : : : "$vf10", "$vf11");
    effectVuScale10(255.0f);
    __asm__ volatile(
        "vftoi0.xyzw $vf10, $vf10\n"
        "qmfc2.ni $2, $vf10\n"
        "ppach $2, $zero, $2\n"
        "ppacb $2, $zero, $2\n"
        "sw $2, result\n"
        : "=m"(result) : : "$2", "$vf10", "memory");
    return result;
}

#endif

#ifndef EFFECT_VU0_INTERNAL_H
#define EFFECT_VU0_INTERNAL_H

#include "type.h"

/* Ordered VU0 operations used by the Effect geometry and color passes.
 * Inputs and outputs name complete C objects; the compiler owns GPRs, FPRs,
 * and local storage. VF10/VF11 remain live between these volatile operations.
 */
typedef struct EffectVuVector {
    f32 lane[4];
} __attribute__((aligned(16))) EffectVuVector;

/* fixed-register idiom: the packed-colour unpack of retail's colour-modulate callbacks (flash tint 0033A220
 * and its seven twins, ring tint 00338360, blur 00349870): the word's address is formed first, then
 *   lw $2,0($2); pextlb $2,$0,$2; pextlh $2,$0,$2; qmtc2.ni $2,$vf10; vitof0.xyzw $vf10,$vf10;
 *   mfc1 $2,$f; nop; qmtc2.ni $2,$vf2; vmulx.xyzw $vf10,$vf10,$vf2x
 * with $v0 as the one scratch. The sampler result stays live in $v1 across it. With compiler-allocated
 * operands the result is coalesced into $v0 and every transfer moves to $v1 (measured nd 66-143 on
 * 0033A220). The word and the scale are C operands, so a macro keeps the scale load behind the address,
 * as in retail; WORD is an lvalue, the scale any f32 expression. Leaves the unpacked, scaled colour in
 * vf10. */
#define EFFECT_VU_UNPACK_SCALED_V0(word, scale) \
    __asm__ volatile( \
        "lw $2, 0(%0)\n" \
        "pextlb $2, $zero, $2\n" \
        "pextlh $2, $zero, $2\n" \
        "qmtc2.ni $2, $vf10\n" \
        "vitof0.xyzw $vf10, $vf10\n" \
        "mfc1 $2, %2\n" \
        "nop\n" \
        "qmtc2.ni $2, $vf2\n" \
        "vmulx.xyzw $vf10, $vf10, $vf2x\n" \
        : : "r"(&(word)), "m"(word), "f"(scale) : "$2", "$vf2", "$vf10")

/* fixed-register idiom: the first unpack of a callback that reuses the scale in later unpacks (thunder
 * row writers 00335180, 00336630, 003377f0): the V0 unpack above, with the scale read from SOURCE into
 * the variable SCALE as the asm's own operand, i.e. after the word's address and in the register the
 * later unpacks (a loop with calls) keep it in. A plain assignment before the macro puts the `lwc1`
 * ahead of the address (measured nd 6 / 2 edits on 00335180). */
#define EFFECT_VU_UNPACK_SCALED_V0_LOADING(word, scale, source) \
    __asm__ volatile( \
        "lw $2, 0(%0)\n" \
        "pextlb $2, $zero, $2\n" \
        "pextlh $2, $zero, $2\n" \
        "qmtc2.ni $2, $vf10\n" \
        "vitof0.xyzw $vf10, $vf10\n" \
        "mfc1 $2, %2\n" \
        "nop\n" \
        "qmtc2.ni $2, $vf2\n" \
        "vmulx.xyzw $vf10, $vf10, $vf2x\n" \
        : : "r"(&(word)), "m"(word), "f"((scale) = (source)) : "$2", "$vf2", "$vf10")

/* fixed-register idiom: the first unpack of the model-tint callbacks (mdlEffectApplyPackedColor): the ring-style unpack
 * (chain in $2, scale transfer in $3) with the scale read from SOURCE into SCALE as the asm's own operand,
 * for a scale the later unpacks keep in a saved FPR (see EFFECT_VU_UNPACK_SCALED_V0_LOADING). */
#define EFFECT_VU_UNPACK_SCALED_V0_SCALE_V1_LOADING(word, scale, source) \
    __asm__ volatile( \
        "lw $2, 0(%0)\n" \
        "pextlb $2, $zero, $2\n" \
        "pextlh $2, $zero, $2\n" \
        "qmtc2.ni $2, $vf10\n" \
        "vitof0.xyzw $vf10, $vf10\n" \
        "mfc1 $3, %2\n" \
        "nop\n" \
        "qmtc2.ni $3, $vf2\n" \
        "vmulx.xyzw $vf10, $vf10, $vf2x\n" \
        : : "r"(&(word)), "m"(word), "f"((scale) = (source)) : "$2", "$3", "$vf2", "$vf10")

/* fixed-register idiom: the height lane of the child-placement callbacks (mdlEffectSetChildPositions, mdlEffectSetChildScales):
 * `mfc1 $2,$f; nop; qmtc2.ni $2,$vf2; vaddx.y $vf10,$vf0,$vf2x` sets vf10.y. Retail takes $v0 for it and
 * $v1 for the neighbouring scale transfers; a compiler-allocated transfer takes $v1 (measured nd 2 on both). */
#define EFFECT_VU_SET_Y10_V0(value) \
    __asm__ volatile( \
        "mfc1 $2, %0\n" \
        "nop\n" \
        "qmtc2.ni $2, $vf2\n" \
        "vaddx.y $vf10, $vf0, $vf2x\n" \
        : : "f"(value) : "$2", "$vf2", "$vf10")

/* fixed-register idiom: the quad copy of the tree-update callbacks (mdlEffectFlushTreeFrame's orientation restore):
 * `lq $2,<src>; sq $2,<dst>` through $v0 with the source address formed in $v0 as well. A compiled
 * 16-byte struct copy takes $v1 for both (measured nd 3 on mdlEffectFlushTreeFrame). */
#define EFFECT_VU_COPY_QUAD_V0(dst, src) \
    __asm__ volatile( \
        "lq $2, %1\n" \
        "sq $2, %0\n" \
        : "=m"(dst) : "m"(src) : "$2")

/* fixed-register idiom: the offset resolver (mdlEffectResolveChildOffset) restores the y lane from the node's own offset as
 * a raw word: `lw $2,<word>; nop; qmtc2.ni $2,$vf2; vaddx.y $vf10,$vf0,$vf2x`. $v0, where a compiler-
 * allocated transfer takes $v1 (measured nd 4 on mdlEffectResolveChildOffset). */
#define EFFECT_VU_SET_Y10_WORD_V0(word) \
    __asm__ volatile( \
        "lw $2, %0\n" \
        "nop\n" \
        "qmtc2.ni $2, $vf2\n" \
        "vaddx.y $vf10, $vf0, $vf2x\n" \
        : : "m"(word) : "$2", "$vf2", "$vf10")

/* fixed-register idiom: the length of the xyz part of vf10 through the VU0 square-root unit, as the offset
 * resolver reads it back: `vsqrt $Q,$vf2x; vwaitq; cfc2.ni $2,$vi22; mtc1 $2,$f0`. BITS receives the
 * float's bits in $v0; $f0 gets the same value (retail leaves it dead). */
#define EFFECT_VU_LENGTH3_BITS_V0(bits) \
    __asm__ volatile( \
        "vmul.xyz $vf2, $vf10, $vf10\n" \
        "vaddy.x $vf2, $vf2, $vf2y\n" \
        "vaddz.x $vf2, $vf2, $vf2z\n" \
        "vsqrt $Q, $vf2x\n" \
        "vwaitq\n" \
        "cfc2.ni %0, $vi22\n" \
        "mtc1 %0, $f0\n" \
        : "=r"(bits) : : "$f0", "$vf2", "Q")

/* fixed-register idiom: the length of an xyz vector read through the VU0 square-root unit (direction
 * initialiser mdlEffectInitDirectionEntry): `lqc2 $vf10,0(<vector>); vmul.xyz; vaddy.x; vaddz.x; vsqrt $Q,$vf2x; vwaitq;
 * cfc2.ni $2,$vi22; mtc1 $2,<length>`. Retail forms the vector address in $v1 and the transfer in $v0; the
 * compiler-allocated form (effectVuLength3) takes the address first and swaps them (measured nd 5). */
#define EFFECT_VU_LENGTH3_V0(length, vector) \
    __asm__ volatile( \
        "lqc2 $vf10, 0(%1)\n" \
        "vmul.xyz $vf2, $vf10, $vf10\n" \
        "vaddy.x $vf2, $vf2, $vf2y\n" \
        "vaddz.x $vf2, $vf2, $vf2z\n" \
        "vsqrt $Q, $vf2x\n" \
        "vwaitq\n" \
        "cfc2.ni $2, $vi22\n" \
        "mtc1 $2, %0\n" \
        : "=f"(length) : "r"(&(vector)), "m"(vector) : "$2", "$vf2", "$vf10", "Q")

/* fixed-register idiom: the length of the xyz part of vf10 through the VU0 square-root unit, stored as its raw
 * bits from the bridge register (Bezier emitter update, EffBezierEmitterUpdate 0032EB40): `vmul.xyz; vaddy.x;
 * vaddz.x; vsqrt $Q,$vf2x; vwaitq; cfc2.ni $2,$vi22; mtc1 $2,$f0; sw $2,<slot>`. Retail leaves the `$f0` copy dead.
 * SLOT is a pointer-based field, so the "=m" operand adds no operand address. */
#define EFFECT_VU_LENGTH3_STORE_V0(slot) \
    __asm__ volatile( \
        "vmul.xyz $vf2, $vf10, $vf10\n" \
        "vaddy.x $vf2, $vf2, $vf2y\n" \
        "vaddz.x $vf2, $vf2, $vf2z\n" \
        "vsqrt $Q, $vf2x\n" \
        "vwaitq\n" \
        "cfc2.ni $2, $vi22\n" \
        "mtc1 $2, $f0\n" \
        "sw $2, %0\n" \
        : "=m"(slot) : : "$2", "$f0", "$vf2", "Q")

/* fixed-register idiom: the y lane of vf10 moved to an FPU register through the bridge register (floor emitter update,
 * mdlEffectUpdateFloorEmitter 0032F910): `qmfc2.ni $2,$vf10; prot3w $2,$2; mtc1 $2,<out>; nop`. */
#define EFFECT_VU_GET_Y10_V0(out) \
    __asm__ volatile( \
        "qmfc2.ni $2, $vf10\n" \
        "prot3w $2, $2\n" \
        "mtc1 $2, %0\n" \
        "nop\n" \
        : "=f"(out) : : "$2")

/* fixed-register idiom: the length of the offset vf10 - vf11 through the VU0 square-root unit (orbiting thunder
 * strip update, ThunderOrbitBoltUpdateStrip 00335A70): `vsub.xyzw $vf10,$vf10,$vf11; vmul.xyz; vaddy.x; vaddz.x;
 * vsqrt $Q,$vf2x; vwaitq; cfc2.ni $2,$vi22; mtc1 $2,<length>`. The bridge is $v0, where a compiler-allocated one
 * takes $v1 (the same measurement as EFFECT_VU_LENGTH_NORMALIZE_V0); no "=m" is used because it adds an
 * `addiu $v1,$sp,N` operand address. */
#define EFFECT_VU_SUB_LENGTH3_V0(length) \
    __asm__ volatile( \
        "vsub.xyzw $vf10, $vf10, $vf11\n" \
        "vmul.xyz $vf2, $vf10, $vf10\n" \
        "vaddy.x $vf2, $vf2, $vf2y\n" \
        "vaddz.x $vf2, $vf2, $vf2z\n" \
        "vsqrt $Q, $vf2x\n" \
        "vwaitq\n" \
        "cfc2.ni $2, $vi22\n" \
        "mtc1 $2, %0\n" \
        : "=f"(length) : : "$2", "$vf2", "$vf10", "Q")

/* fixed-register idiom: the length and the unit direction of the xyz part of vf10 (thunder strip update,
 * ThunderPairedUpdateStrip 00336E80): `vmove.xyzw $vf11,$vf0`, the square-root length read back with
 * `vsqrt $Q,$vf2x; vwaitq; cfc2.ni $2,$vi22; mtc1 $2,<length>`, then the reciprocal-square-root
 * normalisation of vf10. The bridge register is $v0, where a compiler-allocated one takes $v1 (measured
 * nd 829 on that function). */
#define EFFECT_VU_LENGTH_NORMALIZE_V0(length)     __asm__ volatile(         "vmove.xyzw $vf11, $vf0\n"         "vmul.xyz $vf2, $vf10, $vf10\n"         "vaddy.x $vf2, $vf2, $vf2y\n"         "vaddz.x $vf2, $vf2, $vf2z\n"         "vsqrt $Q, $vf2x\n"         "vwaitq\n"         "cfc2.ni $2, $vi22\n"         "mtc1 $2, %0\n"         "vmul.xyz $vf2, $vf10, $vf10\n"         "vmulax.w $ACC, $vf0, $vf2x\n"         "vmadday.w $ACC, $vf0, $vf2y\n"         "vmaddz.w $vf2, $vf0, $vf2z\n"         "vrsqrt $Q, $vf0w, $vf2w\n"         "vwaitq\n"         "vmulq.xyz $vf10, $vf10, $Q\n"         : "=f"(length) : : "$2", "$vf2", "$vf10", "$vf11", "Q")

/* fixed-register idiom: the dot product of vf10 and vf11 (xyz) as a float (ThunderPairedUpdateStrip): the
 * x lane of vf2 goes through $v0 (`qmfc2.ni $2,$vf2; mtc1 $2,<dot>`). */
#define EFFECT_VU_DOT3_V0(dot)     __asm__ volatile(         "vmul.xyz $vf2, $vf10, $vf11\n"         "vaddy.x $vf2, $vf2, $vf2y\n"         "vaddz.x $vf2, $vf2, $vf2z\n"         "qmfc2.ni $2, $vf2\n"         "mtc1 $2, %0\n"         : "=f"(dot) : : "$2", "$vf2")

/* fixed-register idiom: the unpack of the particle-stream colour (DistortParticleProjectRecords): the V0 unpack chain in $2
 * with the scale as a raw integer word (the float's bits, loaded before the chain) instead of a float
 * transfer: `nop; qmtc2.ni <bits>,$vf2`. The compiler-allocated unpack takes $a0 for the chain (measured
 * nd 11). */
#define EFFECT_VU_UNPACK_BITS_V0(word, bits) \
    __asm__ volatile( \
        "lw $2, 0(%0)\n" \
        "pextlb $2, $zero, $2\n" \
        "pextlh $2, $zero, $2\n" \
        "qmtc2.ni $2, $vf10\n" \
        "vitof0.xyzw $vf10, $vf10\n" \
        "nop\n" \
        "qmtc2.ni %2, $vf2\n" \
        "vmulx.xyzw $vf10, $vf10, $vf2x\n" \
        : : "r"(&(word)), "m"(word), "r"(bits) : "$2", "$vf2", "$vf10")

/* fixed-register idiom: the blend of two packed colours in vf10 and vf11 (palette callback mdlEffectMultiplyPaletteColorVU,
 * 0034D4C0 branch): the first colour unpacks into vf11 with the V0 chain, scale transfer in $2 and the
 * scale float loaded after the word's address (retail `addiu $2,$sp,N; lwc1 $f0; lw $2,0($2)`).
 * Compiler-allocated operands floor at nd 60+ (chain in $v1). */
#define EFFECT_VU_UNPACK_SCALED_V0_TO11(word, scale) \
    __asm__ volatile( \
        "lw $2, 0(%0)\n" \
        "pextlb $2, $zero, $2\n" \
        "pextlh $2, $zero, $2\n" \
        "qmtc2.ni $2, $vf11\n" \
        "vitof0.xyzw $vf11, $vf11\n" \
        "mfc1 $2, %2\n" \
        "nop\n" \
        "qmtc2.ni $2, $vf2\n" \
        "vmulx.xyzw $vf11, $vf11, $vf2x\n" \
        : : "r"(&(word)), "m"(word), "f"(scale) : "$2", "$vf2", "$vf11")

/* fixed-register idiom: the single-colour branch of the palette callback (mdlEffectMultiplyPaletteColorVU at 0034D4C0): the
 * V0 chain into vf11 with the scale as a raw integer word, as EFFECT_VU_UNPACK_BITS_V0. */
#define EFFECT_VU_UNPACK_BITS_V0_TO11(word, bits) \
    __asm__ volatile( \
        "lw $2, 0(%0)\n" \
        "pextlb $2, $zero, $2\n" \
        "pextlh $2, $zero, $2\n" \
        "qmtc2.ni $2, $vf11\n" \
        "vitof0.xyzw $vf11, $vf11\n" \
        "nop\n" \
        "qmtc2.ni %2, $vf2\n" \
        "vmulx.xyzw $vf11, $vf11, $vf2x\n" \
        : : "r"(&(word)), "m"(word), "r"(bits) : "$2", "$vf2", "$vf11")

/* fixed-register idiom: the blend of the palette callback (mdlEffectMultiplyPaletteColorVU): vf10 *= inverse, vf11 *=
 * fraction, vf10 += vf11, then the live colour saved in vf12 multiplies in. Both scale transfers use $3. */
#define EFFECT_VU_BLEND_TAIL_V1(inverse, fraction) \
    __asm__ volatile( \
        "mfc1 $3, %0\n" \
        "nop\n" \
        "qmtc2.ni $3, $vf2\n" \
        "vmulx.xyzw $vf10, $vf10, $vf2x\n" \
        "mfc1 $3, %1\n" \
        "nop\n" \
        "qmtc2.ni $3, $vf2\n" \
        "vmulx.xyzw $vf11, $vf11, $vf2x\n" \
        "vadd.xyzw $vf10, $vf10, $vf11\n" \
        "vmove.xyzw $vf11, $vf12\n" \
        "vmul.xyzw $vf10, $vf10, $vf11\n" \
        : : "f"(inverse), "f"(fraction) : "$3", "$vf2", "$vf10", "$vf11")

/* fixed-register idiom: the tail of the colour callbacks (flash 0033A220): scale vf10 by 255.0f
 * (`lui $2,0x437F`), convert, pack (`qmfc2.ni/ppach/ppacb $2`) and `sw $2,<slot>`; the packed word comes
 * back reloaded from the slot. Floor with C operands: nd 66-143. A "=m" operand would print `addiu $v1,$sp,N`
 * first, one instruction too many, so the template names the helper's own slot local. */
static __inline u32 effectVuPackColorViaSlotV0(void)
{
    u32 packedSlot;
    __asm__ volatile(
        "lui $2, 0x437F\n"
        "qmtc2.ni $2, $vf2\n"
        "vmulx.xyzw $vf10, $vf10, $vf2x\n"
        "vftoi0.xyzw $vf10, $vf10\n"
        "qmfc2.ni $2, $vf10\n"
        "ppach $2, $zero, $2\n"
        "ppacb $2, $zero, $2\n"
        "sw $2, packedSlot\n"
        : "=m"(packedSlot) : : "$2", "$vf2", "$vf10");
    return packedSlot;
}

/* fixed-register idiom: the tail of the child-colour loops of the particle projection (ParticleProjectVertices, cases 5 and 6): the packed word
 * goes into the loop's own stack local (`sw $2,<local>`) and comes back through a register output (`lw %0,<local>`), so the call
 * argument is loaded first and the object pointer second, as in retail (`sw $2,0x1B0($sp); lw $a1,0x1B0($sp); lw $a0,0($s3)`). The
 * assembler parser reads every adjacent literal as its own line, so the store and the reload are passed as literals naming the local
 * (TAIL = `"sw $2, <local>
" "lw %0, <local>
"`). With the word read back from C instead, the compiler loads the object first. */
#define EFFECT_VU_PACK_COLOR_RELOAD_V0(slot, out, tail) \
    __asm__ volatile( \
        "lui $2, 0x437F\n" \
        "qmtc2.ni $2, $vf2\n" \
        "vmulx.xyzw $vf10, $vf10, $vf2x\n" \
        "vftoi0.xyzw $vf10, $vf10\n" \
        "qmfc2.ni $2, $vf10\n" \
        "ppach $2, $zero, $2\n" \
        "ppacb $2, $zero, $2\n" \
        tail \
        : "=r"(out), "=m"(slot) : : "$2", "$vf2", "$vf10")

/* fixed-register idiom: the second colour unpack of the ring and trail callbacks (ring tint 00338360,
 * 00339200, RingUpdateLineTintAndQueue 00338AC0, mdlEffectUpdateParticleTrail 0032A890): the same unpack chain
 * in $2, followed by compiler-allocated effectVuScale10(scale) so the scale transfer takes the free
 * scratch register ($v1) without clobbering $3 across neighbouring webs. Compiler-allocated operands for
 * the unpack chain move the whole chain to $v1 and reorder the sample copy (measured nd 66-143 on
 * 0033A220's twin). */
#define EFFECT_VU_UNPACK_SCALED_V0_SCALE_V1(word, scale) \
    do { \
        __asm__ volatile( \
            "lw $2, 0(%0)\n" \
            "pextlb $2, $zero, $2\n" \
            "pextlh $2, $zero, $2\n" \
            "qmtc2.ni $2, $vf10\n" \
            "vitof0.xyzw $vf10, $vf10\n" \
            : : "r"(&(word)), "m"(word) : "$2", "$vf10"); \
        effectVuScale10(scale); \
    } while (0)

/* fixed-register idiom: the tail of the ring callbacks, the V0 tail with every scratch in $3 (slot named by
 * symbol as in effectVuPackColorViaSlotV0). */
static __inline u32 effectVuPackColorViaSlotV1(void)
{
    u32 packedSlot;
    __asm__ volatile(
        "lui $3, 0x437F\n"
        "qmtc2.ni $3, $vf2\n"
        "vmulx.xyzw $vf10, $vf10, $vf2x\n"
        "vftoi0.xyzw $vf10, $vf10\n"
        "qmfc2.ni $3, $vf10\n"
        "ppach $3, $zero, $3\n"
        "ppacb $3, $zero, $3\n"
        "sw $3, packedSlot\n"
        : "=m"(packedSlot) : : "$3", "$vf2", "$vf10");
    return packedSlot;
}

/* fixed-register idiom: the scale and lane transfers of the aged-box flash emit (FlashAgedBoxEmitQuads 0033F860, six sites): the transfer word is `$2`
 * (`lw $2,<field>` or `mfc1 $2,<float>`, nop, `qmtc2.ni $2,$vf2`, then the vf10 operation), so the address of the vector held in a register across them
 * takes `$v1`. With the compiler-allocated transfers (effectVuScale10, effectVuSetX10 ...) the address takes `$v0` and every transfer `$v1` (measured nd 16).
 * MEM is the particle length and width, FLOAT is the distance scale and the three lane sets (OPERATION is the vf10 line). */
#define EFFECT_VU_SCALE10_MEM_V0(mem) \
    __asm__ volatile( \
        "lw $2, %0\n" \
        "nop\n" \
        "qmtc2.ni $2, $vf2\n" \
        "vmulx.xyzw $vf10, $vf10, $vf2x\n" \
        : : "m"(mem) : "$2", "$vf2", "$vf10")
#define EFFECT_VU_FLOAT_TRANSFER_V0(value, operation) \
    __asm__ volatile( \
        "mfc1 $2, %0\n" \
        "nop\n" \
        "qmtc2.ni $2, $vf2\n" \
        operation \
        : : "f"(value) : "$2", "$vf2", "$vf10")

static inline void effectVuUnpackColor10(const u32 *word, f32 scale)
{
    u32 transfer = (u32)word;
    __asm__ volatile(
        "lw %0, 0(%0)\n"
        "pextlb %0, $zero, %0\n"
        "pextlh %0, $zero, %0\n"
        "qmtc2.ni %0, $vf10\n"
        "vitof0.xyzw $vf10, $vf10\n"
        : "+r"(transfer) : "m"(*word) : "$vf10");
    __asm__ volatile(
        "qmtc2.ni %0, $vf2\n"
        "vmulx.xyzw $vf10, $vf10, $vf2x\n"
        : : "r"(scale) : "$vf2", "$vf10");
}

/* The unpack as one statement: the scale reaches the transfer through the
 * same asm, so its load is issued with the other operands. */
static inline void effectVuUnpackColor10Scaled(const u32 *word, f32 scale)
{
    u32 bits;
    __asm__ volatile(
        "lw %0, 0(%1)\n"
        "pextlb %0, $zero, %0\n"
        "pextlh %0, $zero, %0\n"
        "qmtc2.ni %0, $vf10\n"
        "vitof0.xyzw $vf10, $vf10\n"
        "mfc1 %0, %3\n"
        "nop\n"
        "qmtc2.ni %0, $vf2\n"
        "vmulx.xyzw $vf10, $vf10, $vf2x\n"
        : "=&r"(bits) : "r"(word), "m"(*word), "f"(scale) : "$vf2", "$vf10");
}

/* vf11 = vf10, vf10 *= vf11, and the pack of vf10 to four bytes: the
 * remaining steps of the packed-colour modulate (unpack, unpack, multiply,
 * scale to 0..255, convert, pack). */
static inline void effectVuCopy10To11(void)
{
    __asm__ volatile("vmove.xyzw $vf11, $vf10" : : : "$vf10", "$vf11");
}

static inline void effectVuMultiply10By11(void)
{
    __asm__ volatile("vmul.xyzw $vf10, $vf10, $vf11" : : : "$vf10", "$vf11");
}

static inline void effectVuScale10Bits(u32 bits)
{
    __asm__ volatile(
        "qmtc2.ni %0, $vf2\n"
        "vmulx.xyzw $vf10, $vf10, $vf2x\n"
        : : "r"(bits) : "$vf2", "$vf10");
}

static inline u32 effectVuPack10(void)
{
    u32 packed;
    __asm__ volatile(
        "vftoi0.xyzw $vf10, $vf10\n"
        "qmfc2.ni %0, $vf10\n"
        "ppach %0, $zero, %0\n"
        "ppacb %0, $zero, %0\n"
        : "=r"(packed) : : "$vf10");
    return packed;
}

/* Length of the xyz part of a vector, via the VU0 square-root unit (result read back through vi22). */
static inline f32 effectVuLength3(const EffectVuVector *value)
{
    f32 length;
    u32 bits;
    __asm__ volatile(
        "lqc2 $vf10, 0(%2)\n"
        "vmul.xyz $vf2, $vf10, $vf10\n"
        "vaddy.x $vf2, $vf2, $vf2y\n"
        "vaddz.x $vf2, $vf2, $vf2z\n"
        "vsqrt $Q, $vf2x\n"
        "vwaitq\n"
        "cfc2 %0, $vi22\n"
        "mtc1 %0, %1\n"
        : "=&r"(bits), "=f"(length) : "r"(value), "m"(*value) : "$vf2", "$vf10", "Q");
    return length;
}

/* Normalizes the vector in vf10 (left there by effectVuLength3) and stores it. */
static inline void effectVuNormalizeStore10(EffectVuVector *value)
{
    __asm__ volatile(
        "vmul.xyz $vf2, $vf10, $vf10\n"
        "vmulax.w $ACC, $vf0, $vf2x\n"
        "vmadday.w $ACC, $vf0, $vf2y\n"
        "vmaddz.w $vf2, $vf0, $vf2z\n"
        "vrsqrt $Q, $vf0w, $vf2w\n"
        "vwaitq\n"
        "vmulq.xyz $vf10, $vf10, $Q\n"
        "sqc2 $vf10, 0(%0)\n"
        : "=m"(*value) : "r"(value) : "$vf2", "$vf10", "ACC", "Q");
}

/* Distance from vf10 to `origin`: vf10 -= origin, then the xyz length through the VU0 square-root unit. */
static inline f32 effectVuDistance3(const EffectVuVector *origin)
{
    f32 length;
    u32 bits;
    __asm__ volatile(
        "lqc2 $vf11, 0(%2)\n"
        "vsub.xyzw $vf10, $vf10, $vf11\n"
        "vmul.xyz $vf2, $vf10, $vf10\n"
        "vaddy.x $vf2, $vf2, $vf2y\n"
        "vaddz.x $vf2, $vf2, $vf2z\n"
        "vsqrt $Q, $vf2x\n"
        "vwaitq\n"
        "cfc2.ni %0, $vi22\n"
        "mtc1 %0, %1\n"
        : "=&r"(bits), "=f"(length) : "r"(origin), "m"(*origin) : "$vf2", "$vf10", "$vf11", "Q");
    return length;
}

/* vf10 -= vf11, and the vf12 accumulator moves used by the spline evaluators. */
static inline void effectVuSubtract10By11(void)
{
    __asm__ volatile("vsub.xyzw $vf10, $vf10, $vf11" : : : "$vf10");
}

static inline void effectVuCopy10To12(void)
{
    __asm__ volatile("vmove.xyzw $vf12, $vf10" : : : "$vf10", "$vf12");
}

static inline void effectVuAdd12(void)
{
    __asm__ volatile("vadd.xyzw $vf12, $vf12, $vf10" : : : "$vf10", "$vf12");
}

static inline void effectVuAdd10(void)
{
    __asm__ volatile("vadd.xyzw $vf10, $vf10, $vf12" : : : "$vf10", "$vf12");
}

static inline void effectVuLoad10(const EffectVuVector *value)
{
    __asm__ volatile("lqc2 $vf10, %0" : : "m"(*value) : "$vf10");
}

static inline void effectVuLoadAddress10(const EffectVuVector *value)
{
    __asm__ volatile("lqc2 $vf10, 0(%0)" : : "r"(value), "m"(*value) : "$vf10");
}

/* Float scale transfer through COP1, with the interlock before COP2 reads the GPR. */
static inline void effectVuScaleFloat10(f32 scale)
{
    u32 bits;
    __asm__ volatile(
        "mfc1 %0, %1\n"
        "nop\n"
        "qmtc2.ni %0, $vf2\n"
        "vmulx.xyzw $vf10, $vf10, $vf2x\n"
        : "=r"(bits) : "f"(scale) : "$vf2", "$vf10");
}

static inline void effectVuScaleFloat11(f32 scale)
{
    u32 bits;
    __asm__ volatile(
        "mfc1 %0, %1\n"
        "nop\n"
        "qmtc2.ni %0, $vf2\n"
        "vmulx.xyzw $vf11, $vf11, $vf2x\n"
        : "=r"(bits) : "f"(scale) : "$vf2", "$vf11");
}

static inline void effectVuLoad11(const EffectVuVector *value)
{
    __asm__ volatile("lqc2 $vf11, %0" : : "m"(*value) : "$vf11");
}

static inline void effectVuLoad12(const EffectVuVector *value)
{
    __asm__ volatile("lqc2 $vf12, %0" : : "m"(*value) : "$vf12");
}

static inline void effectVuStore10(EffectVuVector *value)
{
    __asm__ volatile("sqc2 $vf10, 0(%1)" : "=m"(*value) : "r"(value) : "memory");
}

/* fixed-register idiom: stores the constant vector $vf0 = (0, 0, 0, 1), the zero/identity result of retail's VU0 placement routines (btlFormation btlFormationGetEntryRotation, the identity quads of the Effect state initialisers).
 * $vf0 is hardwired, so no register is named in a C body. */
static inline void effectVuStore0(EffectVuVector *value)
{
    __asm__ volatile("sqc2 $vf0, 0(%1)" : "=m"(*value) : "r"(value) : "memory");
}

static inline void effectVuStore11(EffectVuVector *value)
{
    __asm__ volatile("sqc2 $vf11, 0(%1)" : "=m"(*value) : "r"(value) : "memory");
}

static inline void effectVuStore12(EffectVuVector *value)
{
    __asm__ volatile("sqc2 $vf12, 0(%1)" : "=m"(*value) : "r"(value) : "memory");
}

static inline void effectVuScale10(f32 scale)
{
    __asm__ volatile(
        "qmtc2.ni %0, $vf2\n"
        "vmulx.xyzw $vf10, $vf10, $vf2x\n"
        : : "r"(scale) : "$vf2", "$vf10");
}

static inline void effectVuScale11(f32 scale)
{
    __asm__ volatile(
        "qmtc2.ni %0, $vf2\n"
        "vmulx.xyzw $vf11, $vf11, $vf2x\n"
        : : "r"(scale) : "$vf2", "$vf11");
}

/* Scales vf10 by the float whose bits are SCALEBITS (255.0f), converts to integers and packs the four colour bytes, as the ribbon colour
 * interpolation does: the packed word goes through a stack slot named by symbol and comes back reloaded. */
static inline u32 effectVuPackColorBits(u32 scaleBits)
{
    u32 packedSlot;
    u32 transfer;
    __asm__ volatile(
        "qmtc2.ni %2, $vf2\n"
        "vmulx.xyzw $vf10, $vf10, $vf2x\n"
        "vftoi0.xyzw $vf10, $vf10\n"
        "qmfc2.ni %0, $vf10\n"
        "ppach %0, $zero, %0\n"
        "ppacb %0, $zero, %0\n"
        "sw %0, packedSlot\n"
        : "=&r"(transfer), "=m"(packedSlot) : "r"(scaleBits) : "$vf2", "$vf10");
    return packedSlot;
}

/* Converts vf10 (already scaled to 0..255) to integers and packs the four colour bytes, through a stack slot named by symbol. */
static inline u32 effectVuPackColorAfterScale(void)
{
    u32 packedSlot;
    u32 transfer;
    __asm__ volatile(
        "vftoi0.xyzw $vf10, $vf10\n"
        "qmfc2.ni %0, $vf10\n"
        "ppach %0, $zero, %0\n"
        "ppacb %0, $zero, %0\n"
        "sw %0, packedSlot\n"
        : "=&r"(transfer), "=m"(packedSlot) : : "$vf10");
    return packedSlot;
}

/* Stores the four VU0 basis registers vf28..vf31 (the matrix built by effMiscBuildRotationVU) as four quadwords. */
static inline void effectVuStoreBasis(EffectVuVector *basis)
{
    __asm__ volatile(
        "sqc2 $vf28, 0(%4)\n"
        "sqc2 $vf29, 16(%4)\n"
        "sqc2 $vf30, 32(%4)\n"
        "sqc2 $vf31, 48(%4)\n"
        : "=m"(basis[0]), "=m"(basis[1]), "=m"(basis[2]), "=m"(basis[3]) : "r"(basis));
}

/* Loads vf28..vf31 from four quadwords. */
static inline void effectVuLoadBasis(const EffectVuVector *basis)
{
    __asm__ volatile(
        "lqc2 $vf28, 0(%4)\n"
        "lqc2 $vf29, 16(%4)\n"
        "lqc2 $vf30, 32(%4)\n"
        "lqc2 $vf31, 48(%4)\n"
        : : "m"(basis[0]), "m"(basis[1]), "m"(basis[2]), "m"(basis[3]), "r"(basis) : "$vf28", "$vf29", "$vf30", "$vf31");
}

static inline void effectVuLoad31(const EffectVuVector *value)
{
    __asm__ volatile("lqc2 $vf31, %0" : : "m"(*value) : "$vf31");
}

static inline void effectVuScale12(f32 scale)
{
    __asm__ volatile(
        "qmtc2.ni %0, $vf2\n"
        "vmulx.xyzw $vf12, $vf12, $vf2x\n"
        : : "r"(scale) : "$vf2", "$vf12");
}

/* vf10 = vf10 * (1 - w) + vf11 * w for the weight W (vf2x), as the Bezier emitter blends its control points (at w = 0 the vf10 start survives). */
static inline void effectVuBlend10With11(f32 weight)
{
    __asm__ volatile(
        "qmtc2.ni %0, $vf2\n"
        "vsubx.w $vf3, $vf0, $vf2x\n"
        "vmulax.xyzw $ACC, $vf11, $vf2x\n"
        "vmaddw.xyzw $vf10, $vf10, $vf3w\n"
        : : "r"(weight) : "$vf2", "$vf3", "$vf10", "ACC");
}

static inline f32 effectVuGetX10(void)
{
    f32 value;
    __asm__ volatile("qmfc2.ni %0, $vf10" : "=r"(value));
    return value;
}

static inline f32 effectVuGetZ10(void)
{
    f32 value;
    u32 transfer;
    __asm__ volatile(
        "qmfc2.ni %0, $vf10 \n"
        "pexew %0, %0 \n"
        "mtc1 %0, %1 \n"
        "nop \n"
        : "=&r"(transfer), "=f"(value));
    return value;
}

static inline void effectVuSetX10(f32 value)
{
    u32 transfer;
    __asm__ volatile(
        "mfc1 %0, %1 \n"
        "nop \n"
        "qmtc2.ni %0, $vf2 \n"
        "vaddx.x $vf10, $vf0, $vf2x \n"
        : "=r"(transfer) : "f"(value) : "$vf2", "$vf10");
}

static inline void effectVuSetZ10(f32 value)
{
    __asm__ volatile("qmtc2.ni %0, $vf2\nvaddx.z $vf10, $vf0, $vf2x"
        : : "r"(value) : "$vf2", "$vf10");
}

static inline void effectVuSetY10(f32 value)
{
    u32 transfer;
    __asm__ volatile(
        "mfc1 %0, %1 \n"
        "nop \n"
        "qmtc2.ni %0, $vf2 \n"
        "vaddx.y $vf10, $vf0, $vf2x \n"
        : "=r"(transfer) : "f"(value) : "$vf2", "$vf10");
}

static inline void effectVuSetZ10FromFloat(f32 value)
{
    u32 transfer;
    __asm__ volatile(
        "mfc1 %0, %1 \n"
        "nop \n"
        "qmtc2.ni %0, $vf2 \n"
        "vaddx.z $vf10, $vf0, $vf2x \n"
        : "=r"(transfer) : "f"(value) : "$vf2", "$vf10");
}

#endif

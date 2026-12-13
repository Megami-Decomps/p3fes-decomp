#include "Main/OpEd/op_fade.h"
#include "Kernel/Kwln/kwln.h"
#include "Kosaka/k_assert.h"
#include "rw/rwplcore.h"
#include "Main/Battle/Panel/bp_tex.h"
#include "Main/Battle/Result/br_item.h"




typedef void (*OpFadeSetRenderState)(u32 state, u32 value);
typedef void (*OpFadeRenderQuad)(void* quad, u32 layer, u32 group, u32 pass, u32 blend);

extern f32 sqrtf(f32 value);



#include "Kernel/Kwln/kwlnTask.h"
#include "Main/Battle/Data/datPersona.h"
#include "Main/g_data.h"
extern void brpParamStartStatGainFade(void);
extern u32 brpParamIsStatGainFadeActive(void);
extern u32 brpParamIsSkillTimerRunning(void);
extern void brpParamEnableSkillCursor(void);
extern void brpParamSetCursor(u32 column, u32 row);
extern u32 brpPersonaIsLoading(void);
extern void brLvpnlDisableDrawing(void);
extern void brLvpnlEnableDrawing(void);
#include "Main/OpEd/op_fade_mid.h"
#include "Main/Battle/Result/br_res.h"
#include "libc.h"
#define OP_MATCH_ASSERT(condition, line) \
    do {                                 \
        if (!(condition)) {              \
            K_Assert(__FILE__, (line));  \
        }                                \
    } while (0)
#define opTexW(resource, frame) \
    ((s32)maestroBlobGetEntryWidth((u32 *)(uintptr_t)(resource), (frame)))
#define opTexH(resource, frame) \
    ((s32)maestroBlobGetEntryHeight((u32 *)(uintptr_t)(resource), (frame)))
#define opTexFrame(resource, frame) \
    (maestroBlobGetEntryRaster((u32 *)(uintptr_t)(resource), (frame)))






/* Initialises the opening fade cover: a 640 x 448 quad, state START, black cover colour, gOpFadeWork = work. */
// FUN_00271CD0
void opFadeInit(OpFadeWork* work)
{
    f32 layout[8];

    work->flags = 0;

    layout[0] = 0.0f;
    layout[1] = 0.0f;
    layout[2] = 0.0f;
    layout[3] = 0.0f;
    bpTexSetQuadUvRect(&work->vertices[0], layout);
    layout[0] = 0.0f;
    layout[1] = 0.0f;
    layout[2] = 640.0f;
    layout[3] = 448.0f;
    bpTexSetQuadRect(&work->vertices[0], layout);
    work->state = OPFADE_STATE_START;
    work->timer = 0;
    work->duration = 0;
    work->color.r = 0;
    work->color.g = 0;
    work->color.b = 0;
    work->color.a = 0xff;
    gOpFadeWork = work;
}

// FUN_00271D70
void opFadeShutdown(void)
{
    K_ASSERT(gOpFadeWork != NULL, 31);
    gOpFadeWork = NULL;
}

// FUN_00271DB0
void opFadeStartIn(void)
{
    OpFadeWork* work;

    K_ASSERT(gOpFadeWork != NULL, 31);
    work = gOpFadeWork;

    work->timer = 0;
    work->state = OPFADE_STATE_IN;
    work->flags |= OP_FADE_RUNNING;
}

// FUN_00271E10
void opFadeStartOut(void)
{
    OpFadeWork* work;

    K_ASSERT(gOpFadeWork != NULL, 31);
    work = gOpFadeWork;

    work->timer = 0;
    work->state = OPFADE_STATE_OUT;
    work->flags |= OP_FADE_RUNNING;
}

// FUN_00271E70
u32 opFadeIsRunning(void)
{
    K_ASSERT(gOpFadeWork != NULL, 31);
    return gOpFadeWork->flags & OP_FADE_RUNNING;
}

/* Advances the fade timer toward its duration (clearing flag 1 at the end) and sets the cover quad's alpha from
 * the state: 0 (START), timer / duration (IN), 1 - timer / duration (OUT) times the colour alpha. */
// FUN_00271EC0
void opFadeUpdate(void)
{
    OpFadeWork* work;
    f32 alphaScale;
    f32 ratio;
    u8 color[4];

    K_ASSERT(gOpFadeWork != NULL, 31);
    work = gOpFadeWork;
    if ((s32)work->timer < (s32)work->duration)
    {
        work->timer++;
    }
    else
    {
        work->flags &= ~1u;
    }

    switch (work->state)
    {
        case OPFADE_STATE_START:
            alphaScale = 0.0f;
            break;
        case OPFADE_STATE_IN:
            alphaScale = work->duration
                ? (f32)(s32)work->timer / (f32)(s32)work->duration
                : 1.0f;
            break;
        case OPFADE_STATE_OUT:
            if (work->duration != 0)
            {
                ratio = (f32)(s32)work->timer / (f32)(s32)work->duration;
            }
            else
            {
                ratio = 1.0f;
            }
            alphaScale = 1.0f - ratio;
            break;
    }

    color[0] = work->color.r;
    color[1] = work->color.g;
    color[2] = work->color.b;
    color[3] = (u8)((f32)work->color.a * alphaScale);
    bpTexSetQuadColor(&work->vertices[0], color);
}

// FUN_002720C0
void opFadeDraw(void)
{
    OpFadeWork* work;

    K_ASSERT(gOpFadeWork != NULL, 31);
    work = gOpFadeWork;
    RwRenderStateSet(8, 0);
    RwRenderStateSet(6, 0);
    RwRenderStateSet(9, 2);
    RpSkyRenderStateSet(rpSKYRENDERSTATEATEST_1, (void*)0x717fb);
    RpSkyRenderStateSet(rpSKYRENDERSTATEALPHA_1, (void*)0x44);
    RwRenderStateSet(1, 0);
    RwIm2DRenderTriangle(&work->vertices[0], 4, 0, 1, 2);
    RwIm2DRenderTriangle(&work->vertices[0], 4, 0, 2, 3);
}

/* Writes both fields: the state becomes OPFADE_STATE_START (a zero-alpha state for the draw) and the duration is stored. It does not start the
 * transition: opFadeStartIn / opFadeStartOut reset the timer and set the running flag. */
// FUN_002721d0
void opFadeSetStartStateAndDuration(u32 duration)
{
    OpFadeWork* work;

    K_ASSERT(gOpFadeWork != NULL, 31);
    work = gOpFadeWork;

    work->state = OPFADE_STATE_START;
    work->duration = duration;
}

// FUN_00272220
void opFadeSetColor(const RwRGBA* color)
{
    OpFadeWork* work;

    K_ASSERT(gOpFadeWork != NULL, 31);
    work = gOpFadeWork;

    work->color = *color;
}

// FUN_00272290
void opFadeIn()
{
    OpFadeWork* work;

    K_ASSERT(gOpFadeWork != NULL, 31);
    work = gOpFadeWork;

    work->state = OPFADE_STATE_IN;
    work->timer = work->duration;
}

// FUN_002722e0
void opFadeOut()
{
    OpFadeWork* work;

    K_ASSERT(gOpFadeWork != NULL, 31);
    work = gOpFadeWork;

    work->state = OPFADE_STATE_OUT;
    work->timer = work->duration;
}

extern void brpPersonaSetStateBit10(void);
extern void brpPersonaSetStateBit8(void);
extern void brpParamHide(void);
#define brpSeqBytes() work
#define brpSeqU32(offset) (*(u32*)(work + (offset)))
#define brpSeqS32(offset) (*(s32*)(work + (offset)))
#define brpSeqU16(offset) (*(u16*)(work + (offset)))
#define brpSeqS16(offset) (*(s16*)(work + (offset)))
#define brpSeqU8(offset) (*(u8*)(work + (offset)))
#define brpSeqPutU32(offset, value) (*(u32*)(work + (offset)) = (value))
#define brpSeqPutU16(offset, value) (*(u16*)(work + (offset)) = (value))
#define brpSeqPutU8(offset, value) (*(u8*)(work + (offset)) = (value))
/* SocialBig W419 negatives: named equal=slot==last probe (without scoped slot/last locals) was nd2332/3912B, 93 worse than the retained scoped shape nd2239/3912B; removing last and re-reading brpSeqU32(0x2c) regressed nd2460/3924B. */
#undef brpSeqBytes
#undef brpSeqU32
#undef brpSeqS32
#undef brpSeqU16
#undef brpSeqS16
#undef brpSeqU8
#undef brpSeqPutU32
#undef brpSeqPutU16
#undef brpSeqPutU8
/* Removing this loses brpSeqHasBirthReward (MATCH nd0 -> MISMATCH nd51) - measured W161. */
#pragma opt_loop_invariants reset

/* W418 cast probe: (u32)randomValue reduced nd689/1644B (0.4191) to nd688/1644B (0.4185); declaration move stayed nd689/1644B. */
/* SocialA W417 negative: moving rankMap after skillCount was byte-identical (nd 689, object 1644/1648); retained source order. */
/* Removing this loses brpSeqUpdateParamPanel (MATCH nd0 -> MISMATCH nd8) - measured W161. */
#pragma optimization_level 2

/* Retail helpers used by the opening/ending result state. */




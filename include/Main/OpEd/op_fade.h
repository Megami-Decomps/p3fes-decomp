#ifndef OP_FADE_H
#define OP_FADE_H

#include "Utils.h"
typedef struct KwlnTask KwlnTask;
#include "rw/rwplcore.h"
#include "Main/Battle/Result/brp_param.h"
#include "Main/Battle/Result/br_res.h"
#include "Main/OpEd/op_fade_mid.h"

typedef enum BrpRootFlag
{
    BRP_ROOT_RUNNING = 0x1,
    BRP_ROOT_LEVEL_MESSAGE_PENDING = 0x2
} BrpRootFlag;

typedef enum
{
    OPFADE_STATE_START,
    OPFADE_STATE_IN,
    OPFADE_STATE_OUT
} OpFadeState;

// 276 bytes
typedef struct OpFadeWork
{
    u32 flags;                // 0x00
    s32 state;                // 0x04. See enum 'OpFadeState'
    u32 duration;             // 0x08
    u32 timer;                // 0x0c
    RwIm2DVertex vertices[4]; // 0x10
    RwRGBA color;             // 0x110
} OpFadeWork;

/* The opening fade's work: opFadeInit stores it (op_root.c calls it with the root's fadeWork), opFadeShutdown clears it, and the fade functions of
 * op_fade.c assert and use it. op_wait.c initializes its own sOpWait instead. */
extern OpFadeWork* gOpFadeWork;             // 007ce3bc

// 0x4510 bytes. Persona grow scene work allocated by brpCreatePersonaGrowTasks.
typedef struct BrpRootWork
{
    BrpSeqWork seq;       // 0x0000 (func_00272330 initialises it)
    u8 pad_020c[4];       // 0x020c
    BrRes res;            // 0x0210
    BrLvpnlWork lvpnl;    // 0x0260
    BrpPersonaWork persona; // 0x0880
    u8 pad_088c[4];       // 0x088c
    BrpParamWork brpParam; // 0x0890. Battle-result parameter panel work (brpParamInit initialises it)
    u32 flags;            // 0x4500. 1 the grow flow runs, 2 its pending start
    KwlnTask* growTask;   // 0x4504. "persona grow", its update is brpRootUpdatePersonaGrowTask
    KwlnTask* growDrawTask; // 0x4508. "persona grow draw"
    u32 pad_4504;     // 0x450c
} BrpRootWork;

typedef char BrpRootWork_size_must_be_0x4510[
    sizeof(BrpRootWork) == 0x4510 ? 1 : -1];

/* The persona grow scene (brp_seq.c brpCreatePersonaGrowTasks allocates it, brp_root.c works on it) */
extern BrpRootWork* gBrpRootWork;     // 007ce3c4

/* Writes the START state (a zero-alpha fade state) and the duration; the timer reset and the running flag come from opFadeStartIn / opFadeStartOut. */
void opFadeSetStartStateAndDuration(u32 duration);
void opFadeSetColor(const RwRGBA* color);
void opFadeIn();
void opFadeOut();

u32 opFadeIsRunning(void);

typedef enum OpFadeFlags
{
    OP_FADE_RUNNING = 0x1
} OpFadeFlags;

#endif
#ifndef EFFAFTERIDS_H
#define EFFAFTERIDS_H

/* Ids of the after-image effect (eff_after.c, eff_afpack.c): the opcodes of the command streams inside the AfPack resources, the AfPack resource kinds and the ribbon layouts.
 * Names and evidence: the w6-eff enum proposals and their review (docs/notes/recovery-inventory-64.md); effAfterRunCommands, AfPackBindResource, effAfterCreateRibbon and
 * effAfterRebuildTrailMesh are the readers. */

/* The u16 opcode effAfterRunCommands switches on (the command streams of AfPackSectionRecord; the operand follows the opcode). */
typedef enum AfterImageCommand
{
    AFTER_CMD_END = 0,              /* stops the interpreter for this frame */
    AFTER_CMD_WAIT = 1,             /* operand u32 frames: waits that many frames (elapsed counter), then moves on */
    AFTER_CMD_TRAIL_ON = 0x100,     /* Provisional name: entry flag 2 is read as the trail switch (AfPackUpdate pushes samples only while it is set). sets entry flag 2; AfPackUpdate pushes a trail sample each frame only while it is set */
    AFTER_CMD_TRAIL_OFF = 0x101,    /* Provisional name: the clear of entry flag 2; see TRAIL_ON. clears entry flag 2 */
    AFTER_CMD_CLEAR_TRAIL = 0x102,  /* target->completedFlags = 0 and target->state = 0 (the same fields as effAfterResetTrail: empties the history) */
    AFTER_CMD_FADE_START = 0x200,   /* when the fade delay is 0 and a duration is set: effAfterStartFade(duration / 30.0, target) */
    AFTER_CMD_SET_FADE_DELAY = 0x201, /* Provisional name: the u16 operand is stored in the entry's delay: "fade" is assumed from AFTER_CMD_FADE_START's test of it. operand u16 stored in the entry's delay */
    AFTER_CMD_SET_FADE_DURATION = 0x202, /* operand u32 stored in the entry's duration (frames; / 30 = seconds at the fade start) */
    AFTER_CMD_MODEL_SPACE = 0x400   /* Provisional name: entry flag 8 is read as "endpoints are already in model space" from one reader (AfPackUpdate). sets entry flag 8: AfPackUpdate then pushes the stored endpoint pair as is; without it each pair is transformed by the model matrix */
} AfterImageCommand;

/* AfPackHeader::kind: the layout of the resource's section records. */
typedef enum AfPackKind
{
    AFPACK_KIND_BASIC = 0x64,    /* 0x18-byte section records (mode forced 0, width 10.0) */
    AFPACK_KIND_EXTENDED = 0x65  /* 0x20-byte section records carrying a layout mode and a width */
} AfPackKind;

/* EffAfterQueue::mode (the ribbon layout) and AfPackSection::mode. */
typedef enum AfterRibbonLayout
{
    AFTER_RIBBON_STRIP = 0,    /* Provisional name: "strip" describes the 2n + 1 vertex count (a two-edge strip), not a retail name. sections * 2 + 1 vertices (a two-edge strip) */
    AFTER_RIBBON_TRIPLE = 1,   /* Provisional name: "triple" describes the 3n + 6 vertex count (three edges), not a retail name. sections * 3 + 6 vertices with the third edge */
    AFTER_RIBBON_LAYOUT_2 = 2  /* Neutral name, the proposed AFTER_RIBBON_TRIPLE_B is low and not applied: it would be medium with the difference of layout 2 from layout 1 in effAfterCreateRibbon / RebuildTrailMesh (the vertex counts are equal). the same vertex count as TRIPLE; the difference is not read */
} AfterRibbonLayout;

/* RuntimeCommandWork.flags: the waiting interpreter and its per-entry trail controls. */
#define AFTER_COMMAND_WAITING          0x1
#define AFTER_COMMAND_PUSH_TRAIL       0x2
#define AFTER_COMMAND_DIRECT_ENDPOINTS 0x8

/* RuntimeInterpolation.flags: request and colour-table state. */
#define AFTER_INTERP_REQUESTED    0x1
#define AFTER_INTERP_COLORS_BUILT 0x2

/* RuntimeListNode.flags / RuntimeWork.flags, not the command flags of individual entries. */
#define AFTER_NODE_REQUEST_UPDATE 0x2
#define AFTER_NODE_REQUEST_DRAW   0x4
#define AFTER_NODE_RELEASED       0x8
#define AFTER_NODE_OVERRIDE_COLOR 0x10

#define AFTER_RIBBON_TEXTURED 0x1

#endif

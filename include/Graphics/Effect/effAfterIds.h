#ifndef EFFAFTERIDS_H
#define EFFAFTERIDS_H

/* Ids of the after-image effect (eff_after.c, eff_afpack.c): the opcodes of the command streams inside the AfPack resources, the AfPack resource kinds and the ribbon layouts.
 * Names and evidence: the w6-eff enum proposals and their review (docs/notes/recovery-inventory-64.md); effAfterRunCommands, AfPackBindResource, effAfterCreateRibbon and
 * effAfterRebuildTrailMesh are the readers. */

/* The u16 opcode effAfterRunCommands switches on (the command streams of AfPackSectionRecord; the operand follows the opcode). */
typedef enum AfterImageCommand
{
    AFTER_CMD_END = 0,              /* stops the interpreter: the cursor stays on END, so it is terminal until the stream is rewound (the pack retires when no section has further commands) */
    AFTER_CMD_WAIT = 1,             /* operand u32 frames: waits that many frames (elapsed counter), then moves on */
    AFTER_CMD_TRAIL_ON = 0x100,
    AFTER_CMD_TRAIL_OFF = 0x101,
    AFTER_CMD_CLEAR_TRAIL = 0x102,  /* target->count = 0 and target->writeIndex = 0 (the same fields as effAfterResetTrail: empties the history) */
    AFTER_CMD_FADE_START = 0x200,   /* when the fade delay is 0 and a duration is set: effAfterStartFade(duration / 30.0, target) */
    AFTER_CMD_SET_FADE_GATE = 0x201,
    AFTER_CMD_SET_FADE_DURATION = 0x202, /* operand u32 stored in the entry's duration (frames; / 30 = seconds at the fade start) */
    AFTER_CMD_DIRECT_ENDPOINTS = 0x400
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
    AFTER_RIBBON_STRIP = 0,
    AFTER_RIBBON_TRIPLE = 1,
    AFTER_RIBBON_LAYOUT_2 = 2  /* Same vertex counts as TRIPLE (effAfterCreateRibbon); effAfterRebuildTrailMesh offsets the first path by a camera/tangent cross product scaled by the width instead of using paired endpoints and a midpoint like layout 1. Neutral numeric name kept. */
} AfterRibbonLayout;

/* RuntimeResetEntry.flags: the waiting interpreter and its per-entry trail controls. */
#define AFTER_COMMAND_WAITING          0x1
#define AFTER_COMMAND_PUSH_TRAIL       0x2
#define AFTER_COMMAND_DIRECT_ENDPOINTS 0x8

/* RuntimeInterpolation.flags: temporal-fade mode (set while a fade is active, cleared at trail reset) and colour-table state. */
#define AFTER_INTERP_FADE_ACTIVE    0x1
#define AFTER_INTERP_COLORS_BUILT 0x2

/* RuntimeListNode.flags / RuntimeWork.flags, not the command flags of individual entries. */
#define AFTER_NODE_REQUEST_UPDATE 0x2
#define AFTER_NODE_REQUEST_DRAW   0x4
#define AFTER_NODE_RELEASED       0x8
#define AFTER_NODE_OVERRIDE_COLOR 0x10

#define AFTER_RIBBON_TEXTURED 0x1

#endif

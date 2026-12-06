# Recovery inventory 19

This batch continues the earlier batch (the batch list: op_menu.c, op_title.c, bcm_panel.c, brp_param.c, h_perefect2.c, sfl_psel.c,
sfl_ground.c) on a work branch.

## Recoveries

| Address | File | Reconstruction |
|---|---|---|
| `00217780` `func_00217780` | `Main/Social/sfl_psel.c` | Persona list draw, **2,352 B**, new draft (was assembly-only). Panel loop with the E.5 element-pointer idiom (`orderSlot`, `entryIndex`, `entry`); `SflPselWork.header[2]`/`footer[2]` replace the four named sprites so the colour loops index them. `sflPselSetColor(color, r, g, b, alpha)` (static inline, 7 uses) takes the alpha by value, so retail's order "load `listAlpha`, three `sb`, then the constant" appears (written in the caller, the constant loads first). The scroll thumb converts and scales in place (`travel = (f32)scroll; travel *= 214.0f`, var-first `mul.s`; a named local alone or `x = x * c` in one expression was not enough). The locals `rect[4]`, `origin[2]`, `color[4]` sit in one scratch struct (rect +0, origin +0x20, colour +0x2c, as the matched `func_00218b20`): retail keeps a 0x10-byte slot between rect and origin that separate arrays do not reproduce. `func_00218810`/`func_00218b20`/`func_00219370` take `const SflPselEntry*` (their callers lose the `(u32*)` casts, the raw `entry[n]` reads become fields). |
| `00219370` `func_00219370` | `Main/Social/sfl_psel.c` | List panel draw, **1,536 B**, new draft; exact on the first typed draft. Three render-state pointer locals (retail forms the second and third right after the frame lookup, the first serves the lvLabel/digit/equip raster sets), the triangle pointer re-formed per block, the second frame id kept in its own local across the calls. Takes `SflPselPanel*`. |
| `002168f0` `func_002168f0` | `Main/Social/sfl_psel.c` | List screen draw, **2,000 B**, new draft. Same style; a separate `thumbTriangle` local (retail copies the CSE'd address into another register); one counter per digit loop and the second loop's digit pointer is a function-scope local declared before its counter (retail swaps their saved registers between the two loops); `activeCount > 8` for the `$at` compare, which needs `SflPselWork.activeCount` to be `s32` (`slti`, not `sltiu`). |
| `00215fc0` `func_00215fc0` | `Main/Social/sfl_psel.c` | List update state machine, **2,112 B**, new draft. Pad reads are `gPads[HPAD_PORT_1].btn[0].justReleased` (0x007e0952, the repeat word, as `sfl_card.c`). `refresh |= 3` (retail `ori`), the removal loop writes `slot[0] = slot[1]` through an element pointer (base-first `addu`), the entry pointers are taken first, and the cursor-up scroll test reads `previous <= scroll && scroll > 0` (the other operand order made `slt` a value, retail forms it as a branch with `$at`). |

| `0023b990` `func_0023b990` | `Main/Social/sfl_ground.c` | Ground screen draw, **2,288 B**, new draft (was assembly-only). Banner state pointer formed inside the one-case switch, triangle pointers re-formed per block and in the strips' `0x10` arms (not the `0x8` ones), a ribbon pointer feeding the quad pointers, one counter per loop; declaration order from the hill climb (4 -> 0). `SflGroundVertex` is now `RwIm2DVertex` (the file-local struct was a second spelling of the RwSky2DVertex union and kept the render hooks from taking it without a cast); the `.depth/.invW/.color/.u/.v/.x/.y` accesses read the real fields. |

Prep, all status-identical (every includer of `sfl_psel.h` verified): `SflPselCursor` is `BpListWork` (`bp_list.h`, 0x34 bytes: its
`colors[8][4]` were the eight `BpListSound` requests; `func_00215b00` zeroes them as sounds), `FUN_003c74e0`'s stale `void` local
declaration is dropped for `nmCmdList.h`'s real prototype, `sflPselDrawScreen`/`sflPselAdvanceOpenFrames`/`sflPsel00260c70`/
`sflPsel00260cd0` are declared in `sfl_psel2.h`.

## op_menu.c: `opMenu0026a2c0` (9,296 B), draft 135 edits -> 11 (NONMATCHING)

Landed at 0 edits in a7c21eb66, then demoted at 6b4dca866: the 0-edit form hand-expanded one of the three `opMenuFade(frame, 0, 0)`
ladders in the caller, which is a steering spelling of the helper. What closed 135 -> 11 and is kept:
- gp float slots written as literals (`3.1415927f`, `1.1f`, `0.45f`, `0.2f`, `1.7f`, `1.35f`, `0.35f`, `313.90002f`, `403.12503f`, `178.5f`).
- **Retail's `K * (1.0f - ease)` constant-first order is a register leaf.** With the ease inline (`1100.0f * (1.0f - (f32)x / 1300.0f)`) mwcc
  evaluates the right subtree first; a function-scope multi-definition local (`ease = 2.0f * t - t * t; slideX = 750 * (1.0f - ease)`)
  makes `1.0f - ease` a leaf, so the constant converts first. Seven sites (bar slide, title, item slides, the unfused scale arm).
  A single-definition local does not work (propagated), and a memory-reading expression stays unpropagated across a `sinf` call, which
  is why `barX` keeps its early evaluation.
- Unfused `scale = 1.1f + growth` needs the multiply in an earlier statement into a multi-definition local (constant-first `add.s`).
- The five-arm chain `< 0x41 / 0x5f / 0x73 / 0x91 / else`: mwcc merges the 0x91 arm into the else but keeps the 0x73 compare and the
  separate arm, which is retail's shape (two identical `lwc1`).
- Rotation loops as `*qx * cosf(a) - *qy * sinf(a)` / `*qx * sinf(a) + *qy * cosf(a)`: no named sine/cosine temporaries; the loads land
  after the calls and the temporaries are numbered after them.
- Per-loop row locals (`rowFade`, `rowSlide`, `rowX`) with a different declaration order per loop: retail swaps the fade/slide
  registers between the two item loops.
- Declaration order by a hill climb over single moves (`build/s24_hill.py`, 17 locals in about 20 s).
- Residual (11 edits, colouring only, four FPR webs): retail colours the second `opMenuFade(.., 0, 0)` web `$f22` and scaleX plus the
  third rotation loop's py/px `$f20`. The helper's return temporaries are numbered after every declared local, so this body colours that
  web first. Writing that single ladder out in the caller gives 0 edits (`build/s24_op_menu_0edit.c`), but it is the same computation
  as the helper's other two uses. Writing all six out, a single-return helper and a separate `bandFade` local were measured at 11-17.

## Drafts (typed, NONMATCHING)

- `00278550` `func_00278550` (`Main/Battle/Result/brp_param.c`, 3,024 B, was assembly-only): 133 edits, colouring only (`arm_edits --noregs --nosp` is 0 apart
  from the allocator slot). State/triangle pointers are formed where retail forms them (a second state pointer after the first sprite lookup of the
  `flags & 2` block and of the entry loop, triangle pointers re-formed in loops after the item pointer), `opt_lifetimes` takes 171 -> 133. `tools/ra_want.py`
  wants the entry loop's counter numbered above a triangle-pointer web and the first state pointer below it; no declaration order or scoping measured
  reaches that. Prep, status-identical: the font handles are `FrFontLineLayout*` and the file's `func_003b0970/0d70/0e54/19d0` second names are gone
  for frFont.h, `unlockedSkillIndex` is `s32` (`slt`), `sflPsel00260940` returns `RwRaster*`.
- `00269690` `opTitle00269690` (`Main/Battle/Panel/op_title.c`, 784 B, was assembly-only): 59 edits, structure exact. `OpTitleMesh` is one allocation
  (header, vertices, indices; `size` accumulated as retail does), the `columns + 1/2/3` constants are locals with the counters zeroed before them,
  `~row & 1` once per row, `indices += 6; value++` inside each arm. Per-case block locals; the quad grid's loop variables match with the declaration
  order column, row, value, indices. Residual: the temporaries/constants' registers.

- `00227f30` `FUN_00227F30` (`Main/Battle/Panel/bcm_panel.c`, 2,688 B, was assembly-only): 66 edits, 13 structural instructions. `BcmPanel`'s opaque
  `unk_2e30`/`unk_3830` arrays are `slots2e30[6]`, `slots3430[3]` (retail addresses the frame slots from 0x3430) and `pairs3830[5]`. Scoped
  `opt_lifetimes` + **`opt_foldconstants off`**: retail computes `237.0f + 4.0f` (and `43.0f + 237.0f`) at run time with the 237.0f in `$f23`; with
  folding on the sums vanish (`pragma_sweep --extra` lists the knob; 61 -> 13 structural instructions). The jump-table switches follow the
  reverse-label rule for their compare chains (`case 2: case 1: case 3:` ... `case 0:`), the dead colour stores before the 0xff overwrite are
  in the source. Residual: retail keeps the opacity in `$f25` and the row base in `$f23` across both loops (a `mov.s $f0, $f23` copies it into
  y); this body rematerialises the constant after each sprite lookup. Scalar origin locals, a literal 237.0f (the front end folds literal sums
  whatever the pragma says) and `opt_loop_invariants on` (hoists too much: 654 instructions) were measured worse.

- `002265d0` `FUN_002265D0` (`Main/Battle/Panel/bcm_panel.c`, 4,656 B, was assembly-only): 31 edits, structure exact. Tab-bar sibling of `00227F30`
  (nine corner slots, frame, thumb, six two-part rows). `BcmPanel.slots1530[13]` is split at retail's 0x1e30 base (`slots1530[9]`, `slots1e30[3]`,
  `slot2130`): the frame loops address it from there, an offset `9 + i` emits an extra `addiu`. Levers measured on this one:
  `case 3:` plus `default:` (not `if (curTab == 3)`) gives retail's `beq body; b else` pair; the jump-table label order is the reverse of the compare
  chain (`case 2: case 1: case 0: break; case 3:`); **one function-level `u8 bright` assigned twice** (a block-local one is propagated into its use and the
  `0xff` stores move above the conversion; 113 -> 87); the float locals' declaration order by `build/s24_perm.py` (all 120 orders of five locals,
  87 -> 31: slide, fade, shiftUp, shiftDown, weight); `y = baseY; y += 4.0f` (a constant-first `baseY + 4.0f` flips the `add.s` operands);
  `f32 rect[4]` (not the 8-float `BpTexGeometry`; the colour sits at 0x9C, not 0xAC). Residual: retail keeps an empty `switch` on `unk_4644` (a three-way
  compare chain whose targets are all the next statement) that no spelling reproduces (the compiler drops an empty switch and keeps dead stores of
  a live variable), `i = 0` before the loop-invariant `75.0f + shiftDown`, and one float register pair.
- `002771f0` `func_002771f0` (`Main/Battle/Result/brp_param.c`, 4,960 B, was assembly-only): **MATCH**. Levers: `x` / `y` float locals before the `rect[]` stores
  (retail computes both grid coordinates before either store); `(f32)411`-style int constants stay run-time `cvt.s.w`; `(s32)` of a float *local*
  keeps the `cvt.w.s` where a literal argument folds to an integer; scoped `opt_lifetimes on` (82 -> 0); the four-channel label blend is an inline
  helper `from + (to - from) * t` because retail's alpha channel keeps an unfolded `t * 0.0f` delta (`adda.s`/`madd.s` with a zero multiplicand) that a
  literal expression folds away; `BrpParamEntry.statValue/statGain` and `BrpParamWork.cursorCol/cursorRow` are `s32`.
- Tooling: `build/s24_perm.py FILE FUNC MARKER --vars a,b,c [--random K]` tries every (or K random) declaration orders of the listed locals on the fnalign edit count.
  It found nothing for `func_00278550` (133 in all 300 orders) or `FUN_00227F30` (66).

## Frame layout lever

`BpTexGeometry` (`f32[8]`, bp_tex.h) is the rect local of the panel draw/layout functions: retail's frame keeps a 0x10-byte gap after a `rect[4]`
(`func_00217780`'s rect at 0x50 and origin at 0x70, `func_00278550`'s rect at 0xa0 and quad at 0xc0). Declaring `BpTexGeometry rect` reproduces it and
replaces the scratch struct `func_00218b20` carried (macros included).

## Measured, not closed

- `002392d0` `func_002392d0` (sfl_ground.c, 9,920 B, 2477/2477 words, 361 edits). Facts measured this batch:
  - With `opt_loop_invariants` on the alpha chain `(f32)(u32)(u8)(u32)layerOpacity` is hoisted out of both grid loops (`andi $s0` outside,
    `bltz` inside), which costs a callee-saved GPR (the extra `$s6`) and an FPR spill of the diagonal constant. Retail keeps the whole
    chain in the column loop, hoists only the `610304.0f` sqrt operand (`$f28`) and `row * 11` (`$s5`). Every spelling tried (named
    local, expression in the loop, `u8` local, store after the calls, inline helper) hoists it; mini cases reproduce the hoist.
  - With the pragma off the structural diff drops 74 -> 47 instructions but the constant is no longer hoisted.
  - Structure fixes that held: the inner background fade is its own local and `backgroundFade` a copy (retail `mov.s $f22, $f24`,
    which mwcc coalesces away), one function-scope `fade` for the bg/flashA/flashB ladders (retail `$f24`), `row * 11` inline (355 edits).
    A declaration-order hill climb reached 335 edits.
  - Retail's three spilled floats (`dy * dy`, `waveAngle`, `frameAngle`) are not register pressure: `$f20/21/23/24` are free in the
    grid loops, so they are chosen spills.
- `00239170` `func_00239170` (sfl_ground.c, 272 B, 10 edits): the second store base `work + index * 2` (`addu $a2,$s0,$v1`) is
  formed before `vertex + 1` in retail and base-first; direct expressions, a `u16* cell = &work->cellIndex[index]` pointer and a
  hoisted `nextVertex` were measured (10, 59, 11 edits).
- `00117540` `func_00117540` (h_perefect2.c, 114 edits): the remaining differences are caller-saved GPR colouring plus the
  `age -= 10; age -= 30` pair, which mwcc folds into `age - 40` where retail keeps two in-place `addiu $v1,$v1`.
- Assembly-only and not started: `opTitle00267430`, `opTitle00269690` (op_title.c), `func_002771f0`/`func_00278550` (brp_param.c),
  `FUN_002265D0`/`FUN_00227F30` (bcm_panel.c), `func_0023b990` (sfl_ground.c; m2c draft is in `build/m2c/`; its `SflGroundWork` quads are a
  file-local vertex type that does not match `RwIm2DVertex*` for the render hooks, so it needs the quad arrays retyped first).

## Tools and levers

- `build/s24_hill.py FILE FUNC MARKER --vars a,b,c [--apply]`: hill-climbs the declaration order of the listed locals on the fnalign
  edit count, two compiles in parallel. A function's own locals only; keep the other declarations where they are.
- `build/s24_try.py`, `build/s24_edit2.py` (byte-level substitutions that keep each region's line endings), `build/s24_mini.py`
  (compile a scratch file with a unit's flags and print the disassembly) and `build/s24_gp.py` (value of a gp-relative literal: gp is
  0x7d2cf0) are the scratch helpers.
- `tools/ra_want.py --search` gave the exact renumbering for op_menu's colouring: its "vN above vM" moves translate to making a
  value a stand-in temporary (single definition, evaluated after) or a declared local (multiple definitions, used in a loop).
  Declared locals are numbered before block locals, which are numbered before inline return temporaries.
- A compare whose operand order matters: `previous <= scroll && scroll > 0` made `slt $at` (branch) where `scroll >= previous` made
  a value (`func_00215fc0`).

## Gates

Merge of p3fes-complete `2096c6b11`, second batch (`0023b990` and the drafts above; the first batch's sfl_psel gates were on `718fdaaaa`):
full verify against `merged449.json` changes, from this batch, only `0023b990`; 10,147 MATCH; plausibility + callcast + unions + puns 0, name gate clean,
reloc 0 wrong targets, literal 0 mismatches (3,519), configure + ninja both SHA-1 OK, link 26 demotions, nulscan 0.

First batch: merge of p3fes-complete `718fdaaaa`: full verify against `merged446.json` changes, from this batch, only the four sfl_psel
functions (NONMATCHING -> MATCH); the other ten moves are the merged batches'. 10,130 MATCH. Plausibility + callcast + unions + puns
0, name gate clean, reloc audit 0 wrong targets, literal audit 0 mismatches (3,444), def-use 0, `link_report --explain` clean for
sfl_psel.c, configure + ninja both SHA-1 OK, link report 26 demotions, nulscan 0.

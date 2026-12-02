# Recovery inventory 29: an earlier batch: game-code floors, original form first

Edits are `tools/fnalign.py` edit instructions (scored with a scratch
splice-and-compile of the part, `build/try.py`).

## Landed

| function | file | edits | form |
|---|---|---|---|
| `bppMain0020edf0` | `bpp_main.c` | 2 -> 0, MATCH | plain field reads at level 2: `(work->flags & 1) != 0 && action->unit->id != work->selectedId`, then `if ((work->flags & 4) != 0)` and `func_001ff430(work->selectedId)`. The `flags`/`actionId` assignment-in-condition locals and the function's `#pragma optimization_level 1` were left from an earlier body (the note said removing level 1 cost nd 135 -> 794; on the current body level 2 is the better setting). The global CSE keeps the flags word and the selected id in `$a1`/`$a0` across the test and the call, which is what the locals were imitating; the compare's operand order gives retail's load order and `beq $v1,$a0`. File 20/20. |
| `func_001cf940` | `k_unit.c` | 11 -> 11 | the three function pragmas (`opt_propagation off`, `opt_dead_assignments off`, `opt_pulloutconstants off`) no longer change a byte; removed, Residual re-measured. |

Lesson: on a NONMATCHING row with a function-level `optimization_level` or several `opt_*` pragmas and odd
assignment-in-condition locals, re-measure the plain body with no pragma first; the pragma may have been tuned to a
body that has since changed.

## Measured, not landed

- **`FUN_00401a00` / `FUN_00401de0` (45 / 181)**, the open-card list frame order. Reduced units (`build/m*.c`, the unit's
  flags): b210 gives the outermost function's declared locals the top frame slots in declaration order (block-scope
  locals included, even when an inline call comes first in the text), then every inline-created variable (an inline's
  locals and by-value parameters) below them, in creation order. Retail's literal (0x60) below the by-value copy (0x70)
  therefore means the literal is created after `fclShopIdAt`'s parameter. A halfword `lh/sh` copy loop needs a
  pointer-reached source (passing `cards` directly copies with `lq/sq`). With a struct-returning
  `fclShopOpenCards` as the argument and `opt_loop_invariants on` the order and the loop head (`i = 0; andi; lui; lq;
  sq 0x60`) are retail's, but three return temporaries and an `lq/sq` copy remain (51). The pragma also turns
  `fclShopIdAt`'s range test into `sltiu $at; beqz` (retail `sltiu $v0; bnez`). 20 at/list/pragma combinations: 43-54.
- **`FUN_004064e0` (2)**: `s32` and `s16` parameters on `FUN_003f1ba0`, an `s16` `FclShopSlotItem.id` alone: all 2; only
  both together reach 0 (and regress three callee-side functions). The conversion of a `u16`/`s16` field to the
  parameter type is what makes the argument evaluate first.
- **`FUN_00405f70` (4)**: `FUN_00403760` as a K&R definition (as `FUN_00402800` is) with a plain call: 29; an `s32 slot`
  on `FUN_00403130`: 40. The `(long)slot` casts stay.
- **`FUN_003f3fc0` / `4350` / `45e0` (3)**: retail's `sq/lq` of `y + tilt` is a spilled vreg, not a home slot. An inline
  slider helper (params spill with `sw`) 23; the sum written at both uses with `opt_common_subs on` 29; level-1 knob
  sweep (11 singles, 10 pairs): 3 best; level 2 with plain calls 52.
- **`func_002eba50` (4)**: 48 arm-form x pragma-subset combinations; `opt_lifetimes on` changes nothing (4 either way);
  the natural `pair[0] = dead[0]; pair[1] = dead[1]; first = ...` arms are worse (11+).
- **`func_002ecc60` (3)**: five spellings of the first direction block (y first, negated sum, `-=`, `RwV2dSub`) 7-43.
- **`func_00271230` (26)**: rewriting it in its MATCH sibling `func_002716d0`'s form (`centerX/centerY`, `dx/dy`) 28; the
  `-primaryClock` CSE survives `-(x)`, `0.0f - x` (26) and `-1.0f * x` (36).
- **`FUN_0036e2f0` (11)**: the `node = NULL` arm is the inlined early return of `FUN_00361ca0`; a shared
  `evtNodeCreate` inline does not expand `evtInitNode` inside it (27).
- **`func_002c0ac0`**: the 0-edit form is the ruled `(base + 0x1c) + offset` integer sum; not retried.

## Second round

### Pragma-removal sweep (every first-party NONMATCHING row under a pragma)

`build/psweep.py` simulates push/pop/reset in the defining file, then scores the body with all active pragma lines
removed and with each removed singly (edit instructions; base = as committed). No row reached 0; the pragmas are
all load-bearing except where noted.

| row | base | none | single removals |
|---|---|---|---|
| `func_002c0ac0` | 17 | 44 | `opt_common_subs on` 16, `opt_lifetimes on` 46 |
| `func_002eba50` | 4 | 40 | `opt_loop_invariants` 29, `opt_lifetimes` 4 (no effect), `opt_propagation off` 11, `opt_pulloutconstants off` 63 |
| `func_002ecc60` | 3 | 134 | `opt_propagation on` 37, `opt_loop_invariants off` 77 |
| `func_002f14a0` | 14 | 18 | `opt_propagation on` 27, `opt_loop_invariants on` 18 |
| `func_00185980` | 7 | 22 | `opt_common_subs off` 37, `opt_propagation off` 15 |
| `FUN_003d5510` / `fclCombineList003dd260` | 2 / 32 | 95 / 59 | `opt_loop_invariants on` 95 / 59 |
| `FUN_003f3fc0` / `4350` / `45e0` | 3 | 73 / 52 / 52 | `optimization_level 1` same |
| `FUN_00401a00` | 45 | 44 | `opt_propagation off` 44 |
| `FUN_00403970` / `FUN_004064e0` | 19 / 2 | 63 / 20 | the one pragma each |
| `FUN_0036e2f0` | 11 | 89 | `opt_common_subs off` 89, `opt_loop_invariants on` 13 |
| `FUN_00389b50` | 25 | 55 | `opt_lifetimes on` 39, `opt_common_subs off` 50 |
| `FUN_003aea50` | 7 | 127 | `opt_dead_assignments off` 22, `opt_common_subs off` 44 |
| `mdlEffectUpdateShakeFrame` | 25 | 30 | `intrinsic fabsf` 25, `tailcall off` 25, `opt_rotateloops off` 26, the rest 37-121 |
| `func_0010c5f0` | 1 | 25 | `opt_loop_invariants on` 25 |
| `func_001cf940` | 11 | 11 | (file-level `opt_loop_invariants off`) 11 |
| `effAfterRunCommands` | 72 | 74 | `opt_propagation off` 72, `opt_loop_invariants on` 74, `opt_pulloutconstants off` 149 |
| `FUN_001729d0` / `FUN_00173040` | 4 / 2 | 4 / 2 | `optimization_level 2` same |
| `func_001779a0` | 2 | 48 | `opt_loop_invariants on` 48, `opt_lifetimes on` 21 |
| `func_00271230` | 26 | 40 | `opt_lifetimes on` 40 |
| `FUN_003bb620` | 14 | 14 | `opt_propagation off` 14 |
| `FUN_00447f90` | 2 | 30 | `opt_loop_invariants on` 8, `opt_propagation off` 28 |

### Landed

| function | edits | form |
|---|---|---|
| `func_002ba3a0` (`btlFormation.c`) | 8 -> 0 | the P4 twin `btlFormationUpdateAttachments` (P4 0x001D53E0, `C:/p4w/base/src/Battle/btlFormation_inferred.c`) reads the counter into `frame` for the refresh test and gives the entry loop its own `now = (u32)frame`. Here `s32 counter` and `u32 now = counter` before the loop; u32 counter with `now` 8, s32 without `now` 8, both 0 |
| `effAfterRunCommands` (`k_vpad.c`) | 72 -> 0 | the P4 twin (P4 0x004BAED0, `eff_after.c`): at each of the three duration reads, `if ((u32)(cursor + 1) >> 1 & 1) { durationParts = duration.halves; durationParts[0] = cursor[1]; durationParts[1] = cursor[2]; } else duration.value = ((RuntimeDurationCommand *)cursor)->duration;` with `RuntimeDurationWord` a `/* packed: */` union (lw 0x4c at 0x1ebbd8, sh through `$a0` at 0x1ebb50). Writing `duration.halves[i]` directly is 31 (retail forms `addiu $a0,$sp,0x4c`). The three pragmas stay (31 / 4 / 116 without one) |
| `FUN_003f39a0`, `FUN_003f33d0` (`fclShopMisc.c`) | 37 -> 0, 9 -> 0 | the catalogue step takes `void *cursor` read as `s32` (project-ruled): retail's catalogue cursor sits in a stack slot no addiu forms. Reduced units: b210 promotes an address-taken local to a register when every access through the pointer has the variable's own type (`s32 *`, `u32 *` with a `u32` variable, a one-member struct, a pointer local all promote) and keeps it in memory with direct `lw/sw` when the access type differs (`void *` read as `s32`, or a cast at the call); a `cursor != NULL` test keeps it but leaves an `addiu`/`bnez`. 33d0: three cursors (`index` stock/tier 0x13C, `firstIndex` 0x138, `catalogIndex` 0x134); landed after merging a work branch (per-slot Nm callback types, so its callback tables carry no casts). 39a0: `index > date.dateIndex`, `count = date.offerRank` before the tier loop, `index = 0` before `queryFlags`, `if (shop->regularStock.count <= date.stockIndex) stock = NULL; else ...` |
| `FUN_00403970` | 19 -> 17 | the item-count switch moved into `fclShopOwnsEnoughItems` (retail's case-4 failure branches to the scan's `return 0`) |

P4 twins live in the P4 worktree `C:/p4w/base` (`git worktree list` from the P4 checkout); search by distinctive
constants and flag masks, not names. Not found or not usable: `func_002ba0f0` (P4 uses a byte cursor),
`mdlEffectUpdateShakeFrame` (P4 byte offsets), btlVoice's boss rows, datCalendar `func_00185980`, k_unit.

### Measured, not landed (second round)

- `func_002f14a0` (14): 52 count/limit type and copy combinations and a shared `i` with `opt_lifetimes`: 14 or worse.
- `FUN_003aea50` (7): five `itfMesCmdArg` calls in four spellings x 16 pragma subsets: best 25.
- `func_00239170` (10): no-local, `(cellIndex + index)[k]`, a row pointer: 10 / 10 / 40.
- `FUN_001729d0` (4): `FUN_00172990->prompts[1]` (a real call) 13; a shared `_impl` inline for `&event_1e4` 4.
- `FUN_00403970`: `(s16)id` at the func_00170760 call 16 (it then shares the narrowing with the first call); a
  shared owned-stock inline 17-19; `opt_common_subs off` 46.

### Systematic P4-twin search (every remaining first-party NONMATCHING row)

`build/twins.py` ranks the 13,102 P4 functions (`C:/p4w/base/tools/slus21782_functions.json`, `image.bin`, base
0x100000) against each P3 row by 4-gram Jaccard of the opcode stream (length 0.6x-1.6x), then difflib ratio, and maps
the P4 address to its `// FUN_` marker in `C:/p4w/base/src`. Twins found (ratio >= 0.67) and what their C says:

| P3 row | P4 twin | ratio | usable? |
|---|---|---|---|
| `mdlEffectUpdateShakeFrame` | 004a7830 `mdlEffect_inferred_004a77b0.c` | 0.99 | no: byte-offset casts (`(u8 *)delta + axisOffset`) |
| `func_002ba0f0` | 001d5130 `btlFormation_inferred.c` | 0.99 | no: `lookupBase += 0x290` byte cursor |
| `FUN_003bb620` | 0026c190 `Scene/mt_sceneFunc.c` | 0.98 | P4's draft uses a hand-written word-pair copy. Superseded on P3 (astra62b): `MT_Scene_BuildResMatrix` returns `RwMatrix`; initializing a block-local matrix from the result emits that loop in both `003bb620` and `003b7460`. No pun or pointer alias. |
| `func_0010c5f0` | 00466c60 `sdkWrap.c` | 0.92 | no: retail's un-inverted `beqz; b top` is a `switch ((uintptr_t)request) { case 0: goto next_queue; }` (a switch on the pointer is not branch-inverted; the `if` spelling is, 13 edits with for(;;) + one label); laundering cast |
| `func_002c0ac0` | 001d8e50 `btlEffect_inferred_001d8e50.c` | 0.89 | no: the same `MEMBER_OFFSET` integer sums already ruled out |
| `FUN_003aea50` | 002704f0 `frFont_inferred_00270100.c` | 0.88 | no: comma-operator reloads and `opt_rebuildconditionals off` (12 here); its per-argument `s16` locals 75-89 |
| `func_001cf940` | 00163990 `Kosaka/Field/k_fldUnit.c` | 0.73 | no: P4 reaches the per-iteration `unitData` reload only through `volatile` |
| `FUN_003d5510` | 00311b90 `unplaced_inferred_00311900.c` | 0.67 | no: the dummy `one = 1` local already refused here |

Every other row's best candidate is below 0.6 and unrelated (different callees and constants); constant searches
(`0x384`/`0xc00` for `FUN_0036e2f0`, `289.0f` for `func_00185980`, the btlMain colour bytes) found no twin.
Also measured: `func_001779a0` with the house `pc = &gPcs[2]; pc[i - 2]` idiom 14, `gPcs[i]` for i in 2..11 4.
`FUN_00403970` with `(s16)id` at the func_00170760 call (retail narrows there with dsll32/dsra32) is 16, not 0, so not landed.

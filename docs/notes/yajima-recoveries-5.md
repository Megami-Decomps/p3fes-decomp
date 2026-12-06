# Yajima recoveries 5

an earlier batch's inventory (`yajima-recoveries-4.md`, batches 9 and 10) holds the earlier state of these
units; this file starts at its "Open, with what was measured" list. After this batch: `y_timeLimit.c` 34/34,
`y_misc.c` 228/228, `y_stparts.c` 120/121 (`00447F90` is a ruled floor).

## Batch 1: the Yajima open list

| Address | Unit | Bytes | Before | What closed it |
|---|---|---|---|---|
| `0045CE90` | y_timeLimit | 2,816 | assembly-only | Name-entry keyboard draw (Persona 4's `yTimeNameDrawKeyboard`), written from the disassembly: 157 edit instructions on the first compile, 0 after (1) the inline sprite wrappers (below), (2) the font prototype (`fr_font_internal.h`; without it the float went out as a double), (3) `progress` and `alpha` locals for the plate fade (`255.0f` is loaded before `1.0f`), (4) `x` reused as the grid column, (5) an index and an x of its own for each of the two name loops with a shared `total`, (6) `opt_loop_invariants on` + `opt_lifetimes on` (40 / 36 without). |
| `0045D990` | y_timeLimit | 1,392 | 94 edits | Reveal draw. The wrappers alone: 94 -> 54 and the frame 0xC0 -> 0xB0. Then `x`/`y` ints ahead of the alpha conversion, `frame = character + 0x20` first, `y = nameEntryCellY(row); ... y += (s32)position[1];` (operand order and the colour of the two hoisted row values), `x` shared between the plate's screen x and the grid column, `opt_lifetimes on` (16 without). |
| `0045C8C0` | y_timeLimit | 1,296 | assembly-only | One selection button. `NameEntryButton buttons[6] = { ... }` is a local initialiser (word-copy loop, 12 iterations of two words = six 16-byte records at `0x006b4e00`); `status` / `shown` are `s16 *` into `YNameEntrySlot` (retail reads with `lh`; the fields were `u16 a, b`); the half-strength alpha is `(u8)((u32)(255.0f * (1.0f - progress)) / 2)` in a ternary (conversion without the byte mask in its arms = a 32-bit conversion; `srl; andi` in the arm, `andi` again at the join); `opt_lifetimes on` (35 without: `x`/`y` are `$s2/$s5` around one tween and `$s5/$s6` around the other). |
| `0042BD80` | y_misc | 592 | 15 edits | The unused cell pointer `cell = &K_Field_Get->dungeonCells[row][column];` under a scoped `opt_dead_assignments off` (project ruling: retail carries the trace). See "Dead code that retail still shows". |
| `0042AA40` | y_misc | 544 | 39 edits | Plain `sSmapFloors[mapIndex]` at every use under `opt_loop_invariants on` (the three `(YSmapFloor *)(offset + (s32)sSmapFloors)` sums are gone: the hoisted scaled index is added index first by itself), one counter for both section loops under `opt_lifetimes on` (24 without), `for (j = 0, count = 0; ...)`. Its buffer and format are not `FUN_0042ac60`'s: `"smap/s%03d_%03d.tmx"` (`0x006b4490`) into `0x0095bee0` (`sSmapFloorFilePath`, registered). `verify.py` reported `WRONG_SYMBOL` the moment the body matched. |
| `0042BA50` | y_misc | 448 | 49 edits | `opt_loop_invariants on` (67 without) for the base-first `work + i * 8` shared by the tile offset and the tile; the colour as one assignment `color.r = color.b = color.g = color.a = 0xff` (four statements are hoisted out of the loop behind a count test, 96 edits; retail stores a, g, b, r inside the loop, the order y_stparts.c's colour fills have); the floor entry spelled at each use (an `entry` pointer local computes `id - 31` before the multiply, retail folds it into the displacement). |
| `0041ABC0` | y_misc | 528 | 12 edits | Scoped `opt_rebuildconditionals off`: with it on, the if/else that sets `item` becomes a conditional value whose join temporary is numbered after `cmd`'s initialiser (an earlier batch's v63 / v41), exchanging `$s0/$s1`. |

MATCH bytes gained: 2,816 + 1,392 + 1,296 + 592 + 544 + 448 + 528 = 7,616 B.

Status-identical clean-ups in the same batch:

- `FUN_0042ac60` (MATCH) rewritten like `0042aa40`: no integer pointer sums, no `addu order` notes.
- `sSmapFloorTexturePathFormat` retired; both floor formats are string literals (literal gate clean).
- `Y_UnitRow_IsActive` is one predicate macro in `y_misc_internal.h` (it was a macro in y_misc.c and an inline function in
  y_stparts.c). `FUN_0044ffb0`, `FUN_00458cb0` and `FUN_00459790` lose their free-standing `active = (...) ? 1 : 0` locals.
  The last two sit under `dont_inline on` (retail calls `FUN_0044f1c0` there, which is defined with a callee-scoped
  `auto_inline on`): an inline function stays a call there (94 / 56 edits), and `always_inline on`, `inline_max_size`,
  `inline_max_total_size`, `inline_depth` and a caller-scoped `auto_inline off` change nothing. A macro expands. Parent
  ruling: a predicate macro is ordinary game-code C.
- `FUN_0045c8c0` takes the task pointer (`FUN_0045cdd0` loses five casts); stale declarations of `FUN_0045c8c0` /
  `FUN_0045ce90` / `FUN_0045d990` removed from y_misc.c, y_stparts.c and y_timeLimit.c; `gNameEntryGlyphText`
  (`0x007ce6fc`) registered.

## The inline sprite wrappers (three functions)

Retail passes a never-set value as the first argument of `func_001159f0` / `func_00115bc0`, and **a different one per
call site**: `$s6` and `$s7` in `0045c8c0`; the incoming `$a0`, `$s7` and the stack words `0xB4, 0xB0, 0xAC, 0xA8, 0xA4,
0xA0($sp)` in `0045ce90`; `$s3` and `0xA4($sp)` in `0045d990`. One function-scope `unused` local (datCalendar.c's
spelling) is one saved register and a larger frame (53 edits on `0045d990`). The reading that fits all three:

```c
static inline void nameEntryDrawSprite(s32 frame, f32 x, f32 y, u8 alpha)
{
    MaestroRenderNode *sprite;                      /* never set: the callee allocates the node itself */

    func_001159f0(sprite, DAT_007ce718, frame, x, y, 0xff - alpha, 0.0f);
}
```

Why the registers come out that way: an uninitialised local has no definition, so it interferes with nothing at its
"definition" and only with what is defined while it is live (from function entry to its call). Two such locals never
interfere with each other, so the first dozen share `$s7`; the first one of `0045ce90` is coalesced with the incoming
`$a0` (no instruction at all); the ones first used inside the loops, where `$s0..$s7` and `$fp` are all defined, are
spilled, one 4-byte slot each, in expansion order from the top of the frame down. That slot list **is** the list of
expansions.

Other evidence the wrapper explains: `0xff - alpha` is computed once per pair of draws that share an alpha (a CSE
temporary, formed at the start of the first statement) and narrowed for `$a3` at each call (`andi $a3,$s3,0xFF`): a
`u8` parameter. `(f32)0x141` is a run-time conversion beside the literal `4.0f`: the x parameter is a float and the
source converted an integer expression.

## Levers of this batch (all measured)

1. **A never-set argument that changes register from call to call is one uninitialised local per call**, i.e. an
   inline wrapper. Count the distinct registers and spill slots.
2. **A single-definition local is substituted into its use; one with a second real definition stays at its statement.**
   `0045d990`'s plate `x`/`y` are computed before the alpha conversion and converted after it. With locals of their own
   both sink into the call (52 to 63 edits); they stay put when `y` is also the glyph's y and `x` is also the grid
   column of the next loop. An inline's return value does not count as a second definition (the copy is propagated).
3. **Under `opt_lifetimes on`, which variable is reused decides the colours.** Each live range after the first gets a new
   virtual register: numbered after the declared locals and the frontend's hoisted invariants, before the statement
   temporaries; variables are taken in the order of their first definition in the code, so `total = 0; x = ..; n = 0`
   numbers the three second ranges in that order. Saved registers are then handed out in descending number. Consequences
   used here: `x` (plate x, then grid column) is coloured ahead of the row's track address in `0045d990`; in `0045ce90`
   the two name loops need an index and an x that are first ranges (`firstIndex`/`firstX`, `lastIndex`/`lastX`, declared
   index before x) with a shared `total`; in `0042aa40` the second loop's counter must be a second range (`j` reused).
   `tools/rareduce.py --pcode` shows the numbers (`r93..r101` in `0045ce90`).
4. **`y = f(row); ...; y += g;`** gives `addu $v0, rowY, $v0` and creates the hoisted `f(row)` ahead of the grid row
   address; `y = f(row) + g` gives the other operand order and the other two colours.
5. **A float-to-integer conversion whose two arms lack the narrow mask is a 32-bit conversion.** `(u8)(255.0f * p)` masks
   in both arms of the `2147483648.0f` test; `(u32)(...) / 2` masked afterwards is `srl; andi`.
6. **A word-copy loop's count is in pairs of words**: 12 iterations = 0x60 bytes = six 16-byte records; read the stride
   from the uses (`sll 4`), not from the count.
7. **CSE temporaries are per expression *and type*.** `(u32)column << 4` and `column << 4` are different temporaries.
   Used only as a probe (`0042bd80`: 15 -> 2 with casts in the tail, which told me the tail's index was a new temporary).
8. **Four equal constant stores to a local struct are loop-invariant under `opt_loop_invariants on`** and leave the loop
   behind a guard; one chained assignment stays where it is written. The store order (innermost first) tells which.
9. **`sSmapFloors[k]` with `k` loop-invariant, under the pragma: the scaled index is hoisted and added index first.**
   The E.5a integer-sum idiom was standing in for that in `0042aa40` / `0042ac60`.
10. **`opt_rebuildconditionals off`** when an if/else that assigns one variable in both arms is coloured as a temporary
    created later than a neighbouring initialiser (two saved registers exchanged, everything else identical). It is not
    in `probe_subs --pragmas`; try it by hand.
11. **`dont_inline on` also stops `static inline` helpers; a macro still expands.**
12. **`verify.py`'s `WRONG_SYMBOL` appears when a NONMATCHING body turns MATCH**: until then a wrong buffer or format
    name is invisible. `link_report --explain` names the references.

## Dead code that retail still shows (`FUN_0042bd80`)

Retail: `sll $s5,$s3,4` at `0x0042be40`, then a `jal K_Field_Get` whose result nothing reads (`0x0042be44`), then the
`patternId < 5` test and both arms using `$s5`; the first two cell tests use another copy in `$s0`.

- A bare `K_Field_Get;` statement: 15 edits (the first copy is reused by the test, each arm forms its own).
- A dead local assignment, an expression statement, an empty `if`, a folded `markerId >= 0 &&`, an inline helper with an
  unused `Field *` parameter: 15. The optimiser deletes the dead expression before the index temporaries are placed.
- With `#pragma opt_dead_assignments off` the assignment survives until the temporaries are placed (so the index is
  formed at the start of *that* statement, ahead of its call) and the backend then drops the unused address arithmetic
  and keeps the call: 0 edits, with `cell = &K_Field_Get->dungeonCells[row][column];` or with an unused `patternId`
  read. Landed as the cell pointer, both addresses in the comment (project ruling; it needs this kind of trace each time).

## Pragma semantics measured (scratch `build/f3/prag1.c`..`prag4.c`, default flags)

- `push / opt_loop_invariants on / pop` restored the state before the push in every case tried, also with
  `opt_propagation off`, `opt_lifetimes on` or `opt_dead_assignments off` inside the block.
- `reset` is **not** "the unit default": after a push/pop pair it returns to the value the knob had at the most recent
  push. A bare (unpushed) `on` followed later by `push/on/pop` and `reset` is still on; only an explicit `off` clears it.
- `auto_inline on` is an attribute of the callee's definition; a caller-scoped `auto_inline off` or `on` changes nothing.

The four blocks of this batch end with explicit resets before their pops.

## Tools (scratch, `build/f3/`, untracked)

- `try.py WORK.c REAL.c FUNC... [--side|--quiet]`: compile a scratch copy as the real unit and align functions (also for
  assembly-only functions: the address comes from the name).
- `var.py WORK.c REAL.c FUNC[,FUNC] SPEC.py [--save]`: text-replacement variants, one line of edit counts each.
- `land.py WORK.c REAL.c`: write the scratch copy back with the unit's line ending.

## Gates

Batch 1 at the commit that adds this file (on top of `f4e15fc86`, merged with `p3fes-complete` `73fe63f45`):
full verify 14,047 rows, 10,193 MATCH, 0 status differences against `merged463.json` (the seven recoveries were merged
upstream before that gate); plausibility `--callcast --unions --puns --launder` 0, name_audit and name_dupes clean,
reloc 0, literals 0 mismatches (3,760 distinct), defuse 0, protos_lint exit 0 (326 calls), nulscan 0, both checksums OK,
9,318 functions from C, 26 demotions; `link_report --explain` clean for y_misc.c, y_timeLimit.c and y_stparts.c.

## Batch 2: `btlActionUpdateStateSkill` and the u16 skill-id family

| Address | Unit | Bytes | Before | What closed it |
|---|---|---|---|---|
| `00290BE0` | btlAction | 16,688 | 301 edits | `btlActionUpdateStateSkill`. Body errors read from retail (list below), then the frame-slot order, then the `u16` prototype of `FUN_003082f0`. |
| `0028EB50` | btlAction | ~8,316 | 4 edits (ruled floor) | `btlActionUpdateStateAttack`: `FUN_0028a540` and `FUN_003082f0` take `u16`; `opt_pulloutconstants off` no longer changes anything and is gone. |
| `002D6620` | btlTarget | 3,904 | nd ~2900 | The u16 family, a six-parameter `FUN_00306510`, the target loop reusing the search loop's `index`, `hpDelta`/`spDelta` rescaled in place, `opt_lifetimes on` (216 -> 0). |
| `0030AF00` | datCalc | 560 | nd 232 | `FUN_003082f0` keeps the id in a `u16 index`: its three inlined copies stop re-deriving the record offset. |

Commits: `39663e423` (FUN_002fdcb0 returns u32, the drain fields are s16), `d54faba88` (Skill 301 -> 15), `4e9745881` (the family).

### A u16 parameter (the family rule)

MWCC does not trust a `u16` parameter register. The **callee** masks it (`andi 0xFFFF`) wherever it *widens* it (a compare,
an index, an assignment to a wider local) and passes it **unmasked** (`daddu $aN, $sM`) to another `u16` parameter; the
**caller** narrows at the call unless its argument already is a `u16`. So the three patterns the older notes describe as
"the definition takes u32 and masks itself", "callers narrow at each call" and "the id is passed raw down the chain" are
one thing: `u16 skillId`. The `u32`/`s32` prototypes needed `(u16)skillId` in one place and `(s32)(skillId & 0xffff)` in
another only to keep the two widenings apart; with `u16` the plain `skillId < 0x1d0` / `gBtlSkillTable[skillId]` does it.

- An old-style (K&R) definition is not the explanation: with the `u16` prototype visible it is rejected ("redeclared ...
  now declared as 'short (...)'"), and a K&R `u16` parameter is not narrowed at entry either.
- A widening for a compare (`int`) and one for an index are different temporaries; `id * 2 + 1` over a byte table shares
  the compare's (one mask where retail has two), a typed `table[id].field` does not. The byte-stride table in g_data_2.c
  was hiding `DatCalcSkillAttr`.
- An inlined callee widens its own copy of the parameter. `FUN_003082f0` matches alone with `s32 index = skillId`, but its
  inlined copies (`0030a740`, `00309490`, `0030af00`) need `u16 index`: the callee's compare then shares the caller's
  assert temporary and the index is masked again from the raw register, as retail does.
- `tools/arg_width.py ADDR:K [-v]` prints the callee and caller evidence for one parameter; `--closure` follows the raw
  pass-throughs to the whole family. An `andi $aK, $v0, 0xFFFF` after another call is that call's u16 *result* being
  normalised, not evidence for this parameter (`bcmIsItemUsable(func_0030bc20(...))`).

Converted, all status-identical or better (full verify, 0 MATCH lost): the twenty datCalc functions, eleven in g_data_2.c,
`FUN_0028a540`, `func_002e32a0`, `FUN_002fd220`; `func_003082f0` (btlAICommand, btlEffect), `func_0030af00`
(btlBossElizabeth) and the unprototyped `FUN_00306510` (btlTarget) folded into the canonical names. Callers that held
the id in an `s32`/`u32` local needed `u16` (`func_002c48a0`, `FUN_0043c180`, `FUN_0043c340`, `func_001fc980`).

Project rulings recorded with the code: `FUN_00306510` has six parameters (its one out-of-line caller sets them; the two
values its inlined callers pass are unrecoverable and written `0, 0`), `func_001fcb30` copies the card's skill into an
`s32` local as its sibling does (retail evaluates that argument before copying the second), `002D6620` runs under
`opt_lifetimes on`.

### Skill: body errors found by reading retail

- `leadPacket->parentUID = cutInEffect->uid` (`0x00292004` reads `0x58` of the `func_002e3f20` packet in `$s2`).
- The persona cut-in packet's parent is the **uninitialised** `leadUID` (retail bug): `0x00292838` is a bare `sd $s3`
  (a pointer stored to a u64 field is `dsll32/dsrl32`, an `(s32)` is `dsll32/dsra32`), and the block is reached only from
  `0x002924c8`/`0x002924d4`, before `$s3`'s first definition at `0x002913dc`.
- `iGpffffb710[skillId].flags` read at each use, `s16 castDelay`, `totalFrames = 0; totalFrames += f` in the cut-in arm,
  `usesWeapon == 1 || FUN_002d6370(skillId) != 0` (a second call), the down test on `results[resultCount - 1]`,
  `results[resultIndex].callbackResult != -1`, `guardFlag` from the party record, one `leadPacket` for the lead and hit
  packets, `modelPacket` assigned by if/else, `btlMainCreateFadePacket(0x10, hitFlag20 != 0 ? 2 : 0)` with `u16 flags`.
- Struct facts: `BtlEnemyRecord.flags18` is s16, `BtlPartyRecord.flags` is u8, `BtlTargetResult.drainHp/drainSp` (then unk_14/unk_16) are s16
  (`lh` at `0x00293dac`, `0x00293e00`, `0x00293dbc`, `0x00293e08`), `FUN_002fdcb0` returns an int-width value.

### Lever: the frame-slot order is the vreg order (`tools/ra_slots.py`)

Spill slots are handed out in ascending vreg number from the top of the frame down, and vregs are numbered: declared
locals in declaration order; then the front end's temporaries (hoisted invariants, common subexpressions; typed, so
`sw`/`sh` homes); then, under `opt_lifetimes on`, the later live ranges of reused variables, grouped per variable in the
order of the variables' first definitions and, inside one variable, last range first; then the backend's temporaries
(`sq`/`lq`). Once every register matched, Skill still had ten homes in the wrong order, and each misplaced one was a
source fact:

- two `u16` homes *among* the hoisted temporaries: not variables. `skillId` is passed directly and the compiler makes the
  two `(u16)skillId` temporaries itself (the `colorSkillId` / `skillIdEffect` locals went);
- three packet homes *below* the hoisted temporaries, last first: plain `packet` (`personaCutIn`, `stepPacket`,
  `waitPacket` went);
- an `s16` home after them: a later range of the animation id (`anim`, `swingAnim`, `chargeAnimId` are one `animId`);
- an `s32` home last: the colour reuses an earlier scratch local (`work`).

The same reading closed `002D6620` (no lifetimes pragma there before): the `u16` loop counter and the two deltas sat
below five hoisted temporaries, so the loop reuses `index`, the deltas are `hpDelta = (s32)((f32)hpDelta * rate)`, and the
function is compiled with `opt_lifetimes on`.

Other levers from this function:

- **A reused local does not sink into its use; a single-definition local does.** `work = totalFrames + 6;` before
  `func_002bb2f0(gBtl->effectFormations[0x38], ..., work, ...)` computes `$a2` before the `gBtl` load (retail); a fresh
  local or the inline expression loads `gBtl` first.
- **Converting arguments are evaluated before plain ones**, then the plain ones in order. A `u16` field passed to a
  `u16` parameter is plain (after the register copies); through an `s32` local it is converted (before them).
- **Which variable a value reuses decides the colours** (as in batch 1): the wrong uid variable in the
  `skillClass == 1` arm cost a register and 16 bytes of frame.
- Register replays (`tools/ra_whatif.py`) were only useful once the instruction counts matched; until then a tolerant
  vreg-to-retail-register map (`build/f3/vmap.py`, scratch) showed which vregs differed and the source did the rest.

### Next family items (stopped, not forced)

- The item-id family in bcm_main: `bcmIsItemUsable` masks before `FUN_0017d2e0`, so its parameter is wide and its
  `(u32)id` is steering; converting it needs the canonical `u16 FUN_0030bc20(s16)` instead of bcm_main's
  `u32 func_0030bc20(u16)` view (then `FUN_00207960`'s `opt_common_subs off` can be re-measured).
- `FUN_0017bb40`'s result is masked by its caller (pb_main `(u16)FUN_0017bb40(skill)`): probably returns `u16`.
- `FUN_0017b500` / `FUN_0017b5b0` are defined `void` while every caller uses the result.
- Second spellings left: `extern u64 func_003086f0` (seven battle units), the bcm_main / bp_root `FUN_003086F0` /
  `func_003083f0` views, datScript.c's old-style block, frTagTable.c's `FUN_003082f0(s32 font, u16 glyph)`.
- The Camp caller-view block (h_camp.c) can include `Main/datSkill.h`.

### Gates (batch 2, `4e9745881`, then merged with `p3fes-complete` `715ce0aa4`)

Full verify 14,047 rows, 10,215 MATCH against `merged468.json` = +4 and 0 MATCH lost (10,221 after the merge, the fifth is
the tip's); plausibility `--gate --callcast --unions --puns --launder --pragmas` 0; name gate clean; reloc exit 0;
literals 0 mismatches (3,824 distinct); defuse 0; protos_lint exit 0 (317 calls, 326 before); nulscan 0; both checksums
OK, 9,340 functions from C, 26 demotions; `link_report --explain` clean for btlAction.c, btlTarget.c, datCalc.c, g_data.c.

## Batch 3: the family's return types and second spellings (status-identical)

- `FUN_003086c0` returns `u16` and `FUN_0017b500` returns it (all nine callers mask the result with `andi 0xFFFF`, and the
  wrapper has no instruction between its `jal` and its epilogue); `FUN_0017b5b0` returns `FUN_003083f0`'s `u32`;
  `FUN_0017bb40` / `FUN_0017bbb0` return `u16` (pb_main's `(u16)` on the result is gone). One prototype each in
  `Main/datSkill.h`; the local views in y_misc.c, y_stparts.c, y_timeLimit.c and y_misc_callees.h are removed.
  `tools/arg_width.py --ret ADDR -v` lists how each caller first reads `$v0`.
- `FUN_0030fc40` (the calculation-script runner) has one prototype in `datScript.h` (`s32`, the type of the published result
  it returns); the definition is no longer spelled `func_0030fc40`, and datCalc.c's and btlSupport.c's local declarations
  are gone.
- `func_003086f0` (unused old-style externs in six battle units), bcm_main's `func_003086f0` / `func_003083f0` and the
  unused upper-case views in bcm_main and bp_root, frTagTable.c's `FUN_003082f0(s32 font, u16 glyph)` (it is the skill
  element query; the unit now includes datCalc.h), and sixteen unused Ghidra-style declarations in datScript.c are folded
  or removed.
- **Kept, with retail evidence**: btlAIScript.c's unprototyped `u64 func_003086f0` / `func_003005e0`. In
  `func_002c2b20` retail widens the id once (`andi $s1, $a1`) and passes that copy to both calls, and tests the result as a
  64-bit value (`xor $v0, $v0, $zero; sltiu`): the caller really saw no prototype there (11 edits with the canonical one,
  2 with an int local). datScript.c's `s32 FUN_003082f0(DatUnit*, u16)` view also stays: the `s16` return is 21 edits in
  `FUN_0030fdf0` (the unit's documented full-word view of datCalc's results).
- Residuals elsewhere that read like the same rule for other narrow parameters (not mine, listed for their owners):
  g_data.c:1650 (`socialLink` passed unextended to `FUN_00172200` / `func_0016e5f0`: an `s16` parameter, as here),
  _h_camp_system.c:3314, fclShopMisc.c:7780/8100, fclCombineMisc.c:100/771/1067/1109, btlFormation.c:1103,
  btlMain.c:528 (an unmasked u16 result: check the callee's return type as with `FUN_003086c0`).

Gates (batch 3, on top of the merge with `p3fes-complete` `8f5375c43`): full verify 10,222 MATCH, 0 status
differences against the tip apart from the renamed `FUN_0030fc40` row; plausibility with all six switches 0; name gate
clean; reloc exit 0; literals 0 mismatches (3,903); defuse 0; protos_lint exit 0 (311 calls); nulscan 0; both checksums
OK, 9,347 functions from C, 26 demotions.

## Notes: the item-id piece in bcm_main (measured, reverted, not committed)

- `bcmIsItemUsable(u32 id) { return FUN_0017d2e0(id) != 0xc; }` with the canonical `FUN_0030bc20` (returning `u16`) in
  place of bcm_main's `u32 func_0030bc20(u16)` view, and `FUN_00207960(FUN_0030bc20(...))` without its `(u16)`: bcm_main.c
  stays 101/101 and bp_root.c 82/82. What blocks landing it is the canonical parameter of `FUN_0030bc20`: six callers hand
  it `lhu` loads unextended (a `u16` parameter), but with `u16 itemId` the definition gives `andi` where retail has
  `dsll32/dsra32 $a0, 16` before `jal FUN_00170e90` (3 edits). By the family rule that is a `u16` being converted to an
  `s16` parameter: try `FUN_00170e90(s16 itemId)` (it is declared with a wide parameter today) and then
  `u16 FUN_0030bc20(u16 itemId)`, and fold the `func_0030bc20` views (btlAICommand, btlAIScript, btlEffect, btlTarget,
  bp_root; unused in btlEfficacy, btlFormation, btlSupport; stale in datScript.c). Afterwards re-measure
  `FUN_00207960`'s `opt_common_subs off`.
- The scratch tools of this batch are in `build/f3/` (untracked): `try.py`, `var.py`, `ap.py`, `land.py`, `edit.py`
  (multi-file exact replacements that keep line endings), `site.py` (one replacement kept only if the function stays at
  0 edits), `natfn.py` (drop `(u16)id` / `& 0xffff` steering per function), `fnbody.py`, `encl.py`, `cmp.py` (status
  differences between two verify reports), `homes.py`, `vmap.py`, `dsearch.py`.

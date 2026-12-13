# Recovering a near-miss `NONMATCHING` function

Use this when the current body makes sense and almost matches retail. Your job
is to find ordinary C that emits the retail code, not to make a score go down at
any price. Read [Before you demote](matching-levers.md#before-you-demote) first.
Use a function that is **not already MATCH**. The examples below describe
previous recoveries; do not apply their changes again.

## The loop

1. **Save a baseline.** Run `python tools/verify.py FILE --json build/before.json`.
   Verify all affected files, including users of any header you may change.
   Read the whole function, its `Residual:` comment, the relevant declarations,
   the callers, and any matched sibling. Treat a residual as a starting guess,
   not proof. A supposed branch-order problem can be a wrong load or store.
2. **Read the first difference.** Run `python tools/fndiff.py FILE C_SYMBOL`.
   The left column is the compiled object, right is retail, `!` marks a differing
   word. If a row has moved, compare the nearby instructions rather than counting
   every later `!`. If lengths differ, run `python tools/fnalign.py FILE C_SYMBOL`
   for an aligned edit script. If an entry ends mid-loop or the prologues disagree
   on compiler conventions, settle boundaries or toolchain before looking for C
   spellings. `python tools/diagnose.py FILE FUNC --spec build/starter.json`
   points out common shapes and gives you substitutions to review.
3. **Write a small hypothesis.** Say which instruction you need and which C
   choice can cause it: for example, “retail adds the base before the scaled
   index; form the element address as a pointer value before dereferencing.”
   Check the offset, width, signedness, callee and side effects in retail before
   trying variants. Keep known-true types and field offsets fixed unless you have
   evidence the current declaration is wrong.
4. **Probe two or three independent choices.** Write a JSON spec under `build/`.
   Its shape is `{ "group": { "variant": [["old", "new"]] } }`. An edit in the
   whole translation unit is `{"file":["old", "new"]}` (e.g. a real prototype).
   Use unique anchors: each edit replaces **all** occurrences of its `old`
   string. Put new locals at the start of their block for b210's C mode. Run:

   ```sh
   python tools/probe_subs.py FILE 0xADDRESS --spec build/spec.json --json build/scores.json
   python tools/probe_subs.py FILE 0xADDRESS --spec build/spec.json --product --cap 40
   ```

   Without `--product`, groups are independent; with it, one variant from each
   selected group is applied in sequence. Add an unchanged variant if you want
   the product to include the old form for that group. Rank `nd` alongside the
   instruction window and the aligned edit count; a shorter, incomplete body is
   not a win. Prefer targeted C changes. Try `--pragmas` after those changes, not
   before auditing semantics. If a knob only works in combination with a C shape,
   compare that **same** C shape with and without it and record `measured: ... nd
   X -> 0` in a function-scoped bracket. Do not turn it on across the unit.
5. **Accept with the verifier, not the score table.** Inspect the exact candidate
   before using `--apply GROUP:VARIANT` with the same spec (or apply the smallest
   edit by hand). An exact score can still hide a wrong relocation or a banned
   spelling. `STALE_NONMATCHING` from `verify.py` means the verifier found a
   match but the tag remains. Remove `NONMATCHING` and the old `Residual:` only
   for a verified recovery. In a guarded unit, remove the dead `#ifdef
   NON_MATCHING` / `#else INCLUDE_ASM(...)` / `#endif` wrapper using
   `tools/guard_nonmatching.py --unguard` as documented in [Linking](linking.md).
   Re-run `tools/verify.py` on the whole unit and header users; no other status
   should change. Preserve the original per-line CRLF/LF; compare the diff before
   saving any generated whole-file candidate.
6. **Check the repository gates.** Run `python tools/plausibility_audit.py --gate --unions --unions2 --puns --launder --argcast --pragmas`,
   full `tools/verify.py --json build/after.json`, `tools/reloc_audit.py
   --report build/after.json --gate` and `tools/literal_audit.py --report build/after.json --gate`
   (a matched function's strings and tables must be retail's bytes, which the byte
   comparison masks). Compare against the full baseline. Run
   `python configure.py --no-split` and `ninja`; checksum success does not show
   that any individual function came from C. If you cannot recover a function,
   leave it marked and record what you measured, not “impossible” without proof.

## Instruction symptom → edits to try, in order

Read registers on **both** sides. When a later row is displaced by the first,
fix the first row and recompile before probing the later row.

| Instruction diff | First candidates, then next step | Example |
| --- | --- | --- |
| Same loads, swapped (`lw`/`lh`/`lwc1`); retail loads values before storing | 1. Try independent load initialisers in both orders. 2. Stage all values used by a real copy in typed locals before storing. 3. If it is one arithmetic expression, try the truthful signedness or operand grouping. Check aliasing before making a snapshot. | `003C5BB0` signed key/count sum; `0035A290` translation snapshot |
| `addu dst,index,base` vs `addu dst,base,index` | 1. Try `T* slot = &work->slots[index];` immediately before its first use; in the reverse direction try direct `work->slots[index]`. 2. If all fields share the same sum, use a pointer at the first access and subscripts for the rest (E.7). 3. Try a typed array-base local or a scoped invariant/propagation pragma. Do not replace the sum with a byte stride on a typed object. | `003968A0`, `003BC730`, `0027D020` |
| `lw` before `sll`, retail `sll` before `lw`, or `lui` + `addiu` vs `lui` + folded `lw` | 1. Try an element pointer, array base, or advance from an already loaded base (`entry = table->records; entry += i;`). 2. Check that you named the real global and used an array when retail materialises its address. 3. Try staged loads only when retail actually keeps them separate. | `0038D980` index before table load; `003B18C0` real absolute font-list table |
| `$s0`/`$s1` swapped consistently (same frame and instructions) | 1. Swap the real declarations. 2. Test a natural block scope for a genuine loop/arm local. 3. Check what is live across calls, then measure `opt_lifetimes` if needed. | `00314730` item vs sequence; `002BC480` bank vs index |
| Extra `dsll32`/`dsra32`, `dsrl32`, `andi` or `lh` vs `lhu` | 1. Check actual load width in retail and where the value is used. 2. Match the signed/unsigned local with a real role and check the true parameter/return types. 3. Make a genuine narrow conversion when there is family/ABI evidence. Do not add a no-op mask or a cast that merely re-normalises a boolean. | `003AFFD0` and `003B0170` signed-byte fade result, also seen in P4 |
| Same value, different `addiu`/`daddiu`, `lui`/`mtc1` vs pooled `lwc1` | 1. Read the actual pool bits and call signature. 2. Use the literal's true width (`1`, `1.0f`, or a true 64-bit flag), or a typed real global if it owns the value. 3. Try a named constant when it is reused and retail holds it. | `003B18C0` real absolute symbol, not a gp scalar; `002B21F0` width-sensitive call remains blocked (M.2) |
| Frame ±`0x10`, one extra `sq`/`lq` pair, or a different stack slot | 1. Count named values used after calls. 2. Compare real stack aggregate sizes and alignment; take a member address where it is genuinely needed. 3. Check nearby function frames and compiler conventions before altering flags. Never add an unused scalar or an invented padding array. | `0039D550` saved work pointer plus separately addressed window, section P; not recovered |
| Branch blocks are reordered, result blocks merged, or switch test order reversed | 1. Try `if/break`, early return, or a joined real result. 2. For a switch, test written case order (b210 often tests cases in reverse). 3. If two operations produce a live completion state, an explicit `if/else` result can match a later test. | `003E94F0` switch compare order; `003BF370`/`003BF510` completion flag; `002E2920` duplicate real success exits |
| Extra/missing NULL test (`beqz`/`bnez` after a lookup) | 1. Check whether the two branches really test the same pointer or a reload. 2. Look for an inlined pointer query with its own guard. 3. If no distinct API responsibility or real reload explains the test, leave it demoted. | `003B95A0`: the ID lookup and nullable resource flag query each guard the result |
| Wrong argument register or argument loads in the wrong order | 1. Check the **definition** and retail callees: integer and FP registers are assigned independently, not in Ghidra's displayed parameter order. 2. Restore the one real prototype and direct named call. 3. Stage actual field/address arguments using their real types where retail computes them; verify every caller. | `00365CD0` effect table and staged colour duration; `003B2940` direct call with byte style fields; `0031F5C0` misleading width-only candidate rejected |
| A word changes but only a relocation field differs | 1. Identify symbol + addend and verify retail target/data. 2. Check own data and real global fields. 3. Run `reloc_audit.py`, not just an opcode diff. | `00365CD0` two typed retail string symbols, not `_abs` aliases |

## Reading retail before changing a type or value

* Search the address and label, not just a Ghidra name. For example:

  ```sh
  rg -n -i '003b46f0|func_003b46f0' asm/code1.s asm/code2.s config/symbol_addrs.txt
  rg -n 'fmGslContPushNode' src include
  ```

  Read the whole routine and its call sites. `$4..$7` are `$a0..$a3`; `$28` is
  `$gp`, `$29` is `$sp`, `$31` is `$ra`. In `003B46B0` retail returns the linked
  node **plus eight bytes**. `003B46F0` accepts that payload, uses a field at
  `-4`, and links the header at `-8`. That proves the correct declaration is a
  payload pointer with a two-pointer prefix, not a pointer to the whole node.
  `lb`/`lh` vs `lbu`/`lhu` show load extension, not necessarily the C field type
  on their own. Check every read/write of that field. Inspect caller `jal`,
  argument setup and callee reads together; a function that happens to ignore a
  register on one path does not prove the parameter is absent.
* `image.bin` is a flat loadable image starting at virtual `0x100000`. Use
  `address - 0x100000` for an image offset, **not** for an ELF file offset. Use
  little-endian unpacking, and check what object or symbol boundary the bytes sit
  in. For the strings in `00365CD0`:

  ```sh
  python -c "from pathlib import Path; d=Path('image.bin').read_bytes(); a=0x0069d738-0x100000; print(repr(d[a:a+0x20]))"
  ```

  This gives `b'p3 eff create\n\x00\x00effect move\n\x00\x00\x00\x00'`: real strings at
  `0x0069D738` and `0x0069D748`, declared as `const char[15]` and `[13]`
  respectively. For a numeric value use `struct.unpack_from('<I', d, offset)`
  or `'<f'`; inspect the underlying bits when zeros or NaNs are significant.
  For `%hi`/`%lo`, the low 16 bits of an `addiu`/load are signed. For a gp load
  use recovered `_gp` plus the signed displacement. `tools/fnasm.py` can produce
  the retail per-function window when the body has an `INCLUDE_ASM` fallback.
* Confirm a recurring record from its **allocator**, its users, and its retail
  index scale. Find a shared header, give it named fields or offset-commented
  `unk_` bytes, and size-check a known extent. Read P4 twins as reference, not
  as a substitute for checking P3 addresses and sizes. A name in a data export
  may be an alias inside an object; do not declare overlapping extern views to
  coax instruction order.

## Exact-looking changes to reject

* **One-use boolean normalization.** `u8 isOpen = window->opened != 0; if
  (isOpen == 0) ...` gives the exact extra `sltu` in `0039F6E0` and `0039F710`.
  The local has no job except narrowing a comparison already used as a test.
  Both were later recovered through `evtMessageWindowOpenTest`. A flag set by
  real control flow and then consumed, as in the scene boot machines, is not
  that trick.
* **Paired-word type pun.** The position in `002F6510` contains floats, not a
  64-bit number. batch 8 recovered the `ld`/`sd` plus scalar tail with a real
  `BtlCameraKeyFrame` and an eight-byte-aligned `RwV3d` source. Do not turn the
  original `volatile u64*` read into a permanent type pun.
* **TU-local narrower prototype.** `0031F5C0` reaches zero if its sound thunk is
  declared `(s16, s32, s32, s32)` to coax late `$a0`. Its real definition in
  `src/h_snd.c` takes four `s32`. Do not add a local exception, cast a function
  pointer, or use `#pragma alias`. Conversely `003B2940` needed its true byte
  arguments and return value unified across declarations and consumers.
* **One-off inline helper.** Do not hide a single-use expression in an inline
  wrapper to shift registers. An inline helper needs a distinct semantic job
  and retail evidence, not just a useful effect on register allocation.

## Levers that worked in batch 8

- **Order a real record argument first.** `h_permixefcStartTransition` takes `CampPair`
  before the depth float. Both source orders place the pair in `a0` and depth
  in `f12`, but record-first reproduces the caller's setup order. Restore the
  frame bounds from the callers' stack writes; use one shared prototype, not a
  `u64` pack or argument-order macro. See [§ VI.4](matching-levers.md#vi4-the-completed-pair-migration-uses-one-call-shape).
- **Check getter return widths across the API.** The preceding signed-ID
  cleanup (`82b267d73`) widened `adminiGetNowSeqId` and `adminiGetNextSeqId`
  from `s8` to `s32` throughout the API. Verify the producing instruction and consumer
  tests before changing the return width; don't narrow one call declaration.
- **Recover stub prototypes from retail callers.** A stub may read none of its
  incoming registers. The callers of `003B4E90` set up seven arguments; that
  evidence carries more weight than an empty body. Compare multiple call sites
  and siblings and distinguish fresh setup from live-through registers.
- **Cache the real loop bound, then measure level 2 and invariants together.**
  The six `bpp_main` lookup callers keep `entryCount = work->entryCount` as the
  typed loop bound. Scoped `optimization_level 2` plus `opt_loop_invariants
  on` keeps the count live and hoists the inferred `0x1690` stride, where the
  earlier level-1 forms failed. See [G.1](matching-levers.md#g1-preheader-constants-and-table-bases-new).
- **Explain both guards.** In `003B95A0`, retail checks the same pointer twice:
  the ID-based wrapper checks the lookup, then an inlined nullable pointer
  query tests `RESRC_FLAG_MOVING`. This matches without a duplicated check in
  one body or an artificial helper whose only role is code generation.

## Six worked examples

Use the snippets against the historical bodies. `EXACT` below names a probe
result before landing; every listed winner also passed `tools/verify.py` on its
whole file with no sibling status change.

### 1. `003968A0` (`mt_misc.c`): type the slot array, not its byte address

Residual: the slot displacement folded into the sum differently. `fndiff`
showed only one operand swap at `+0x50` (then `lhu $v0, 0x170($v0)`):

```text
object: addu $v0, $s1, $v0     retail: addu $v0, $v0, $s1
```

`EvtEffectTable.slots` is a `u16[16]` at `+0x170`. Keep the table layout; try
putting the array base in a local before indexing. The old pair is unique:

```json
{"slot": {"array_local": [
  "        u8* base = (u8*)(uintptr_t)tableAddress + slotIndex * 2;\n        return ((EvtEffectTable*)base)->slots[0];",
  "        const u16 *slots = ((EvtEffectTable*)tableAddress)->slots;\n        return slots[slotIndex];"
]}}
```

Winner: `slot:array_local` (nd 2 → 0); direct typed subscript and element pointer
on the full member expression both left the swap. The integer address is the
existing API parameter; no byte-offset arithmetic remains.

### 2. `0038D980` (`mt_evtMisc.c`): form the element address as a value

Residual: table load came before the shift. Retail shifts the index first:

```text
object: lw  $v1, gp(table)     retail: sll $v1, $s0, 2
        sll $v0, $s0, 2                lw  $v0, gp(table)
```

The field type is `EvtMenuData.values`, ten `u32` values. Try the pointer at the
actual first use, not above the call that obtains/validates the index:

```json
{"address": {"slot": [
  "    value = PTR_DAT_007cca5c->values[index];",
  "    const u32* slot = &PTR_DAT_007cca5c->values[index];\n    value = *slot;"
]}}
```

Winner: `address:slot` (nd 6 → 0). The same shape works for `0038D6F0`; declare
its local at the top because its early return is already an executable statement.
For the store `0038D6B0`, combine the typed pointer with the two-sided OR guard.

### 3. `00314730` (`mdlManager.c`): colour genuine live values by declaration order

Residual: after correcting the float/pointer argument order, the bytes differed
only by saved-register assignments. The first row:

```text
object: lw $s2, 8($v0)         retail: lw $s1, 8($v0)
        daddu $a0,$s2,$zero           daddu $a0,$s1,$zero
```

Do not change the working prototype again. Both `sequence` and `item` are used
across calls. Try declaring the iterator first:

```json
{"decl": {"item_first": [
  "    u32 sequence;\n    u32* item;",
  "    u32* item;\n    u32 sequence;"
]}}
```

Winner: `decl:item_first` (nd 9 → 0); equivalent block scopes tied with it.
No dummy values or explicit register bindings were needed.

### 4. `003E94F0` (`fclShop.c`): reverse the empty switch case and `case -1`

Residual: two switches emitted the zero comparison first, while retail tested
`-1` first. There was no special `goto` layout needed:

```text
object: beqz $v0,...           retail: addiu $v1,$zero,-1
        ...                            beq   $v0,$v1,...
        beq $v0,$v1,...                ...
                                       beqz  $v0,...
```

Move the empty zero case before `-1` in **both** switches. In the first, the
statement names make the two anchors unique:

```json
{"dispatch": {"zero_first_both": [
  ["        case -1:\n            if ((work->flags & 2) != 0)",
   "        case 0:\n            break;\n        case -1:\n            if ((work->flags & 2) != 0)"],
  ["                work->result = 4;\n            }\n            break;\n        case 0:\n            break;",
   "                work->result = 4;\n            }\n            break;"],
  ["        case -1:\n            work->flags |= 2;\n            break;\n        case 0:\n            break;",
   "        case 0:\n            break;\n        case -1:\n            work->flags |= 2;\n            break;"]
]}}
```

Winner: `dispatch:zero_first_both` (nd 26 → 0). Neither case falls through;
branch semantics are unchanged.

### 5. `0035A290` (`primitive.c`): staged translation plus one measured pragma

Residual: retail snapshots three translation values before storing any. Object
reloaded into one FPR between stores:

```text
object: lwc1 $f0,0x18($s1)     retail: lwc1 $f2,0x18($s1)
        swc1 $f0,0x30($s0)             lwc1 $f1,0x1c($s1)
        lwc1 $f0,0x1c($s1)             lwc1 $f0,0x20($s1)
```

Use the known input and destination types. Stage the translation, and keep the
first diagonal sum as a real local: it keeps the earlier matrix scheduling
unchanged when propagation is switched off. The core edits were:

```json
{"translation": {"snapshot": [
  ["    matrix.m00 = 1.0f - (yy + zz) * 2.0f;",
   "    {\n        f32 diagonalSum = yy + zz;\n        matrix.m00 = 1.0f - diagonalSum * 2.0f;\n    }"],
  ["    instance->x = frame->values[0];\n    instance->y = frame->values[1];\n    instance->z = frame->values[2];",
   "    {\n        f32 xPos = frame->values[0];\n        f32 yPos = frame->values[1];\n        f32 zPos = frame->values[2];\n\n        instance->x = xPos;\n        instance->y = yPos;\n        instance->z = zPos;\n    }"]
]}}
```

Snapshot alone: nd 6. `--pragmas` against that body finds `opt_propagation off`
(nd 6 → 0). The knob alone on the original body was not exact. The landed
bracket explains the measured difference; no load is forced with `volatile`.

### 6. `003AFFD0` / `003B0170` (`frFont.c`): a genuine signed-byte result

Residual: retail sign-extends the fade result to the low signed byte before
branching. The call target itself is correct:

```text
object: jal frFontFadeNodes     retail: jal frFontFadeNodes
        nop                             nop
        bnez $v0,...                    dsll32 / dsra32 (signed low byte)
                                        bnez ...
```

Three P3 `frFontEx.c` siblings assign the `u32` fade result to `s8 faded` before
using it; P4's twin explicitly converts to `char`. That is independent evidence
for narrowing the API result, not re-normalising a condition:

```json
{"fade_result": {"signed_local": [
  "    if (frFontFadeNodes(list) != 0)",
  "    s8 fading = frFontFadeNodes(list);\n    if (fading != 0)"
]}}
```

Winner: `fade_result:signed_local` (nd 39 → 0 in each). The shared function's
return type stays as it is; an invented char-returning alias is unnecessary.

## Shared field-unit layout in Yajima

`y_misc.c` and `y_stparts.c` now use Kosaka's `FldUnit` for the PC, enemy,
and alternate party tables (stride `0x1c0`). The five bytes at `+0x198`
are the state saved by `00455B50` and cleared by the field-unit reset;
`+0x19d` is not part of the clear. `YUnitWork.body` also points to a
`FldUnit`, so Yajima's distance, visibility, step-sound and battle-task
calls can pass the unit directly.

`0042BFD0` now calls `K_FldUnit_HasResources`, preserving the read of
`genusBase` (`+0x48`) before `resrc` (`+0x54`). The three sites in the
assembly-only `004281F0` remain for that function's recovery. Other
Yajima routines keep their short-circuit expression where the shared
helper changes the branch/boolean instruction sequence.

## Deferred ABI migration: persona lookup (`001749A0`)

The matching definition in `src/Main/Battle/Data/datPersona.c` is
`DatPersonaWork* FUN_001749a0(s16 personaId)`. Eight matching callers rely on
local `u32` or `u16` declarations: `bpPersonaLoad`, `bpPersonaSetPersona`,
`brPersonaLoad`, `brPersonaSetPersona`, `sflPersonaLoad`, `sflPersonaSetPersona`,
and `brp_seq.c` functions `00272400` and `00274030`.

Switching those sites directly to the signed-halfword prototype loses all eight
matches. For example, `tools/fnalign.py` shows `brPersonaLoad` passing its ID
with retail's `daddu $a0, $s1, $zero`, while the truthful prototype with the
existing caller type produces `dsll32 $a0, $s1, 16` / `dsra32 $a0, $a0, 16`.
The likely fix is to retype the persona IDs in the callers and their callers to
`s16`, verifying the full call chain before sharing the declaration and dropping
the remaining alias. Only unused declarations were removed for now; the live
local declarations and symbol alias are unchanged.

## Deferred prototype unification: `datGetMaxHp` in `y_misc.c` (`0016C5F0`)

The definition is `u16 datGetMaxHp(s16 pcId)` (`src/Main/g_data.c`, prototype now in
`include/Main/g_data.h`); every other local declaration was removed and its calls renamed (second
spellings `FUN_0016c5f0`, `func_0016c5f0`, `datGetMaxHp_y2`, `FUN_0016c5f0_typed/_u32` included).
One unit keeps its own `extern u32 FUN_0016c5f0(s16 pcId);`:

- `src/Yajima/y_misc.c`, `FUN_0043c910` (MATCH). With the `u16` prototype mwcc inserts
  `andi $v0, $v0, 0xffff` after the `jal` (`result = datGetMaxHp(1);`, `u32 result`); retail has
  none and the whole function shifts by one word (`tools/fndiff.py src/Yajima/y_misc.c FUN_0043c910`:
  offset 36 `andi` against retail's `b 0x43ca18`). Retail's caller therefore saw a full-width result
  from `0016c5f0`, not a `u16`. The plain `u32 result` assignment and an explicit `(u32)datGetMaxHp(1)`
  both keep the `andi` (nd 173 for the shifted body), so the declaration stays local until a spelling of
  the call is found that drops it.

Same cause, NONMATCHING only (landed, floor moved): `func_001d3ce0` in `k_unit.c` nd 567 -> 580;
`btlEfficacyGetResultIndexOnCommandIdle` in `btlEfficacy.c` nd 1981 -> 1978.

## Deferred ABI migration: message-frame trim draw (`003B4D10`)

`003AA370` is exact in isolation with typed RGBA records and rectangle edges
computed as a top plus height, but it and matching sibling `003AC500` disagree
with the full trim-draw prototype. Retail callers use a late signed `lw` for
`layer`; declaring the callee's existing `u64 layer` makes MWCC eagerly widen
`frame->color` with `lwu` (nd 20 and 76 respectively). This is consistent with
unprototyped original callers. The matching callee passes `layer` onward as
`u64`; narrowing its parameter to `u32` introduces a `dsll32`/`dsrl32` widening
pair and changes the saved registers (nd 247). Keep its existing declarations
and `003AA370`'s `NONMATCHING` until there is a single truthful ABI that keeps
all three windows exact. The independent seven-argument no-op `003B4E90`
can use a shared prototype without losing matches.

## Resolved ABI: `btlUnitAnimate` (`00282D40`)

The single declaration in `include/Battle/btlUnit.h` is
`void btlUnitAnimate(BtlUnit* unit, s16 id, u16 blendFrameCount, f32 speed, u16 mode)`.
The callee produces identical 1,140-byte code with `s16`, `s32`, or `u32` ID (nd 0); `u16` differs.
The caller evidence settles the ABI: the retail image contains 19 direct `jal` words to this address in 13 callers, no direct `j`, no aligned absolute pointer, and no named address-takes in the split assembly. Every ID is loaded as a signed halfword or comes from the listed small constants. The unextended move at `002834c0` forwards only `0, 3, 9, 17, 18`, not an arbitrary word.

| Caller | Retail call site(s) and ID origin | `s32` versus canonical `s16` measurement |
|---|---|---|
| `002826d0` | `00282818`, `00282864`, `002829a4`, `00282a84`, `00282ad8`, `00282b2c`, `00282b80`; constants `1, 13, 15, 24, 25` and two `lh` from unit +`9e0` | Typed draft nd 22 → 0 (1,252 B); both `lh` loads move after mode/unit setup. |
| `002831c0` | `002834c0`: move from the bounded selector above | Old `s32` exact; unchanged source under `s16` nd 65. A real `s16` selector without the redundant stored copy stays exact. |
| `00284190` | `002841c4`: `lh` from packet +4, checked against `[0, 26)` | Exact with either declaration. |
| `00284350` | `002843a0`: `lh` from unit +`9e0` before the active-ID comparison | Exact with either declaration. |
| `00284e10` | `00284eb8`: `lh` from unit +`9ce` before the unit argument move | Old `s32` exact; raw `s16` nd 8. Unsigned halfword storage for the logical ID supplies the real signed conversion and the `s16` call stays exact. |
| `002850f0` | `002854f0`: `lb` mode, unit move, `lh` from +`9e0`, zero blend, `lwc1` speed | Assembly-only body; the reduced typed resume call reproduces this preparation under `s16`, not `s32`. |
| `00294d40` | `00294f04`: same +`9e0` resume sequence | an earlier batch's typed draft nd 8 → 0 (1,028 B). |
| `0029b280` | `0029b3b0`: same +`9e0` resume sequence | Assembly-only body; reduced typed resume call selects `s16` as at `002850f0`. |
| `002eaa40` | `002eab30`: same +`9e0` resume sequence | Legacy alias exact. Canonical `s32` nd 8; canonical `s16` stays exact without the alias. |
| `002faab0` | `002fac30`: same +`9e0` resume sequence | Existing draft stays nd 342 after alias removal with canonical `s16`; retail setup is the measured resume sequence. |
| `003569e0` | `00356aa0`: `lh` from packed motion command +4 before the unit argument move | Old `s32` exact; raw `s16` nd 8. The unsigned halfword command field gives the signed conversion and stays exact. |
| `00356c70` | `00356d80`: same +`9e0` resume sequence | an earlier batch's typed draft nd 8 → 0 (860 B). |
| `00357550` | `003576cc`: same +`9e0` resume sequence | Legacy alias exact. Canonical `s32` nd 11; canonical `s16` stays exact without the alias. |

The reduced resume probe calls `btlUnitUpdateIdleAnimFromStatus(unit, 0)` and then `btlUnitAnimate(unit, unit->idleAnimId, 0, unit->idleAnimSpeed, unit->idleAnimMode)`.
It produces `lb a3, 9e8; move a0, unit; lh a1, 9e0; move a2, zero; lwc1 f12, 9e4` with `s16`; `s32` loads the ID first. Old-style declarations instead promote the `f32` speed to double (tested on the resume probe and motion command), unlike the approved old-style cases with only integer arguments. No split declaration, wrapper, or per-call alias is needed.

## Caller disagreement: `datGetEquipmentId` (`0016F630`)

The installed declaration in `include/Main/g_data.h` stays
`u16 datGetEquipmentId(s16 pcId, s32 equipmentIdx)`. The definition itself
matches with either the original `u16` or a widened `s32`/`u32` result:
retail already returns the ID with `lhu $v0` at `0016F65C`, `0016F68C`,
`0016F6D4`, and `0016F710`. The callers do not agree. In Fcl `003F9B20`,
a call at `003F9C38` tests full `$v0` at `003F9C40`; a visible `u16`
prototype inserts an extra `andi` (nd 68). Fcl keeps the approved local
old-style `s32 datGetEquipmentId();` in `fclRetailCalls.h`, with its normal
argument conversions expressed in C. Do not include the conflicting
`g_data.h` declaration in the Fcl unity.

Changing the shared definition and header to either `s32` or `u32`, and
updating the independent Yajima declarations to agree, changed these
previously exact functions when compiled in their real units:

| Caller | Unit | nd with widened return |
|---|---|---:|
| `0013C240` | `h_camp.c` | 718 |
| `0013C780` | `h_camp.c` | 851 |
| `0013CC90` | `h_camp.c` | 450 |
| `0013CF80` | `h_camp.c` | 250 |
| `001830C0` | `datCalendar.c` | 171 |
| `001C3B00` | `k_command.c` | 161 |
| `001C4E50` | `k_command.c` | 118 |
| `001C5180` | `k_command.c` | 256 |
| `001FA4F0` | `br_friend.c` | 754 |
| `00173C60` | `g_data.c` unity (`datPersona.c`, inline lookup) | 1514 |
| `004245C0` | `y_misc.c` | 4 |

The other audited units (`btlTarget`, `datCalc`, `datScript`, `y_stparts`,
and `nmCmdList`) do not change. The Fcl-only declaration preserves all
636 prior Fcl MATCHes, including the full-width `003F9B20` test.

## Deferred prototype unification: remaining local declarations

One entry per function whose prototype now lives in a header but where a unit keeps its own
declaration because the caller's types, not the callee, are wrong. Evidence is the compile error or
the instruction that moves; the likely real fix is retyping the caller's variables.

- `RwMatrixDestroy` / `func_004c3880` (`include/rw/rwplcore.h`, `RwBool RwMatrixDestroy(RwMatrix*)`):
  - `src/Yajima/y_stparts.c`, `Y_StParts_UpdateIconVertices` (MATCH) holds the matrix as a `u32` and passes it on as
    `(void *)matrix`; with the real prototype mwcc rejects `unsigned int` -> `RwMatrix *`. The local
    `extern void FUN_004c3880(u32 matrix);` stays. Fix: type the local `RwMatrix *` together with
    `FUN_004c31b0` (RwMatrixRotate) and `FUN_004c6be0` (RwV3dTransformPoint), which that body also
    calls through `u32`/`float *`.
  - `src/Kosaka/k_vpad.c`, `effAfterDestroyTrail` (MATCH) destroys `work->next`, a `RuntimeListNode *`, while
    the init function stores the matrix from `func_004c38c0()` into the path object's `matrix`
    member and the lines after the call treat the same work as a path object
    (`(RuntimePathWork *)work->renderData`). The local `extern s32 func_004c3880(void *matrix);`
    stays. Fix: give the path object a file-scope type and use its `matrix` member here.

## Deferred prototype unification, batch 2 (auto driver)

Generated from `build/proto_deferred.json` by the unification driver: each entry is a function whose
definition prototype could not be shared without moving a MATCH (instruction evidence) or without the
callers' variables/fields being retyped (the compile error is the evidence). Landed functions are not
listed. Evidence format: `offset ! object-bytes object-instruction retail-bytes retail-instruction` (first
differing words of the first broken caller, from `tools/fndiff.py`).

### A MATCH depends on the local declaration

- `00108e50` `H_Snd_GetCurrentBgmId` (1 TUs): `opRoot00266060` (Main/OpEd/op_root.c) MATCH -> MISMATCH; 56 ! 3c1c0200 dsll32 $v1, $v0, 0x10 36000424 addiu $a0, $zero, 0x36 // 60 ! 3f1c0300 dsra32 $v1, $v1, 0x10 04004410 beq $v0, $a0, 0x2660b0 | `opRoot002660d0` (Main/OpEd/op_root.c) MATCH -> MISMATCH; 56 ! 3c1c0200 dsll32 $v1, $v0, 0x10 36000424 addiu $a0, $zero, 0x36 // 60 ! 3f1c0300 dsra32 $v1, $v1, 0x10 04004410 beq $v0, $a0, 0x266120
- `001099d0` `H_Snd_PlayBgm` (5 TUs): `mtMiscPlayCue` (Event/mt_misc.c) MATCH -> MISMATCH; 8 ! 01000524 addiu $a1, $zero, 1 3c240400 dsll32 $a0, $a0, 0x10 // 16 ! 00000000 nop 01000524 addiu $a1, $zero, 1
- `0010a4e0` `func_0010a4e0` (35 TUs): `FUN_0031f6d0` (Graphics/Model/mdlFile.c) MATCH -> MISMATCH; 12 ! 0e000011 beqz $t0, 0x31f718 11000011 beqz $t0, 0x31f724 // 28 ! 0a006010 beqz $v1, 0x31f718 0d006010 beqz $v1, 0x31f724
- `0016c920` `datGetPhysicalCondition` (15 TUs): `FUN_003005a0` (Main/Battle/Data/datCalc.c) MATCH -> MISMATCH; 28 ! 05000010 b 0x3005d4 04000010 b 0x3005d0 // 48 ! ffff4230 andi $v0, $v0, 0xffff 0000bfdf ld $ra, ($sp)
- `00173220` `datPersonaGetRow` (31 TUs): `FUN_00249420` (Main/Battle/Cmd/bpe_main.c) MATCH -> MISMATCH; 300 ! ffff2432 andi $a0, $s1, 0xffff 2d202002 move $a0, $s1 // 328 ! ffff0432 andi $a0, $s0, 0xffff 2d200002 move $a0, $s0 | `scrComuGetPersonaSkills` (Script/scrComuCommand.c) MATCH -> MISMATCH; 164 ! 2d200002 move $a0, $s0 ffff0432 andi $a0, $s0, 0xffff
- `001b9120` `K_Field_Get` (27 TUs): `FUN_003b58c0` (Scene/mt_scene.c) MATCH -> MISMATCH; 28 ! 21006010 beqz $v1, 0x3b5964 1f006010 beqz $v1, 0x3b595c // 48 ! 0d006210 beq $v1, $v0, 0x3b5928 0b006210 beq $v1, $v0, 0x3b5920 | `MT_Scene_SetAltMinorId` (Scene/mt_scene.c) MATCH -> MISMATCH; 28 ! 17006010 beqz $v1, 0x3b59fc 15006010 beqz $v1, 0x3b59f4 // 48 ! 1300a310 beq $a1, $v1, 0x3b5a00 1100a310 beq $a1, $v1, 0x3b59f8
- `0021cca0` `func_0021cca0` (39 TUs): `brHero00262790` (Main/Battle/Result/br_hero.c) MATCH -> MISMATCH; 940 ! 1012658e lw $a1, 0x1210($s3) 2d202002 move $a0, $s1 // 944 ! 2d202002 move $a0, $s1 1012658e lw $a1, 0x1210($s3)
- `00238980` `bpIFont00238980` (18 TUs): `FUN_00222b90` (Main/Battle/Panel/bcm_panel.c) MATCH -> MISMATCH; 276 ! 0c00068e lw $a2, 0xc($s0) 10010426 addiu $a0, $s0, 0x110 // 280 ! 10010426 addiu $a0, $s0, 0x110 03000524 addiu $a1, $zero, 3 | `FUN_00222d60` (Main/Battle/Panel/bcm_panel.c) MATCH -> MISMATCH; 200 ! 0400a68e lw $a2, 4($s5) 1001a426 addiu $a0, $s5, 0x110 // 204 ! 1001a426 addiu $a0, $s5, 0x110 02000524 addiu $a1, $zero, 2 | `FUN_00224860` (Main/Battle/Panel/bcm_panel.c) MATCH -> MISMATCH; 144 ! 0403468c lw $a2, 0x304($v0) 00014424 addiu $a0, $v0, 0x100 // 148 ! 00014424 addiu $a0, $v0, 0x100 02000524 addiu $a1, $zero, 2
- `00269c80` `opTitle00269c80` (13 TUs): `FUN_0044a790` (Yajima/y_stparts.c) MATCH -> MISMATCH; 304 ! 2d204000 move $a0, $v0 a043023c lui $v0, 0x43a0 // 312 ! 00000000 nop 00088044 mtc1 $zero, $f1
- `00269ca0` `opTitle00269ca0` (13 TUs): `FUN_0044a790` (Yajima/y_stparts.c) MATCH -> MISMATCH; 340 ! 2d204000 move $a0, $v0 6043033c lui $v1, 0x4360 // 348 ! 00000000 nop 00088044 mtc1 $zero, $f1
- `003082f0` `FUN_003082f0` (16 TUs): `FUN_003aec20` nd 7 -> 93
- `0030b5a0` `datCalcIsDead` (18 TUs): `func_002ce4e0` (Battle/btlAICommand.c) MATCH -> MISMATCH; 40 ! 20000010 b 0x2ce58c 1e000010 b 0x2ce584 // 56 ! 1b004010 beqz $v0, 0x2ce588 19004010 beqz $v0, 0x2ce580 | `func_002cfa40` (Battle/btlAICommand.c) MATCH -> MISMATCH; 40 ! 1f000010 b 0x2cfae8 1d000010 b 0x2cfae0 // 56 ! 1a004010 beqz $v0, 0x2cfae4 18004010 beqz $v0, 0x2cfadc
- `00321120` `FUN_00321120` (114 TUs): `btlFormationDrawEntries` (Battle/btlFormation.c) MATCH -> MISMATCH; 44 ! 54009194 lhu $s1, 0x54($a0) 54009294 lhu $s2, 0x54($a0) // 60 ! 2d900000 move $s2, $zero 2d980000 move $s3, $zero
- `003a25f0` `FUN_003a25f0` (2 TUs): `evtMessageWindowUpdate` (Event/mt_evtMessage.c) MATCH -> MISMATCH; 28 ! a900c010 beqz $a2, 0x39f6d4 a500c010 beqz $a2, 0x39f6c4 // 48 ! a4002010 beqz $at, 0x39f6d4 a0002010 beqz $at, 0x39f6c4
- `003b2c60` `frFontSetTextScale` (15 TUs): `FUN_002024B0` (Main/Battle/Cmd/bcm_main.c) MATCH -> MISMATCH; 172 ! 2d204002 move $a0, $s2 00608044 mtc1 $zero, $f12 // 176 ! 2d280000 move $a1, $zero 2d204002 move $a0, $s2 | `FUN_00203030` (Main/Battle/Cmd/bcm_main.c) MATCH -> MISMATCH; 272 ! 2d200002 move $a0, $s0 00608044 mtc1 $zero, $f12 // 276 ! 2d280000 move $a1, $zero 2d200002 move $a0, $s0 | `FUN_00203410` (Main/Battle/Cmd/bcm_main.c) MATCH -> MISMATCH; 428 ! 2d200002 move $a0, $s0 00608044 mtc1 $zero, $f12 // 432 ! 2d280000 move $a1, $zero 2d200002 move $a0, $s0
- `003b2cb0` `FUN_003b2cb0` (13 TUs): `K_FldEvent_UpdateDrawCmdTask` (Kosaka/Field/k_event.c) MATCH -> MISMATCH; 8 ! 6043023c lui $v0, 0x4360 00608044 mtc1 $zero, $f12 // 12 ! 00608244 mtc1 $v0, $f12 3c00828c lw $v0, 0x3c($a0) | `FUN_003c6120` (nmCmdList.c) MATCH -> MISMATCH; 72 ! 37000010 b 0x3c6248 36000010 b 0x3c6244 // 104 ! 2f000010 b 0x3c6248 2e000010 b 0x3c6244
- `003b5d10` `MT_Scene_GetRes` (21 TUs): `evtUnitUpdateModelAttach` (Event/mt_evtMain.c) MATCH -> MISMATCH; 44 ! 0c00c594 lhu $a1, 0xc($a2) 0c00c494 lhu $a0, 0xc($a2) // 56 ! 2418a300 and $v1, $a1, $v1 24188300 and $v1, $a0, $v1
- `003b7090` `MT_Scene_DestroyRes` (13 TUs): `evtCustomEventReleaseReservedNpcSlots` (Event/mt_evtCustomEvent.c) MATCH -> MISMATCH; 20 ! 0d000010 b 0x39ebdc 0e000010 b 0x39ebe0 // 36 ! 000c5034 ori $s0, $v0, 0xc00 000c4234 ori $v0, $v0, 0xc00
- `003c7430` `FUN_003c7430` (22 TUs): `brRewardAnimateCurrentEntry` (Main/Social/sfl_result.c) MATCH -> MISMATCH; 320 ! 3c280200 dsll32 $a1, $v0, 0 2d200000 move $a0, $zero // 324 ! 3e280500 dsrl32 $a1, $a1, 0 2d284000 move $a1, $v0 | `brRewardShowDismissedPersonaMessage` (Main/Social/sfl_result.c) MATCH -> MISMATCH; 60 ! 3c280200 dsll32 $a1, $v0, 0 2d200000 move $a0, $zero // 64 ! 3e280500 dsrl32 $a1, $a1, 0 2d284000 move $a1, $v0 | `brRewardShowObtainedPersonaMessage` (Main/Social/sfl_result.c) MATCH -> MISMATCH; 60 ! 3c280200 dsll32 $a1, $v0, 0 2d200000 move $a0, $zero // 64 ! 3e280500 dsrl32 $a1, $a1, 0 2d284000 move $a1, $v0

### Callers pass handles/values of the wrong type (compile error with the real prototype)

- `00100d80` `H_Cdvd_Request` (35 TUs, 7 unit(s) fail): Battle/btlEffect.c: 1289: H_Cdvd_Destroy(gBtl->effectResource);  ^ illegal implicit conversion from 'struct BtlE; Event/mt_evtCustomEvent.c: 211: work->archive = H_Cdvd_Request(DAT_006a12b0, 1);  ^ illegal implicit convers
- `00100ec0` `H_Cdvd_Destroy` (24 TUs, 7 unit(s) fail): Battle/btlEffect.c: 1289: H_Cdvd_Destroy(gBtl->effectResource);  ^ illegal implicit conversion from 'struct BtlE; Event/mt_evtCardEffect.c: 207: H_Cdvd_Destroy(work->handle10);  ^ illegal implicit conversion from 'int' to 'struct HCdvd *
- `001016b0` `H_Cdvd_IsFileLoaded` (35 TUs, 5 unit(s) fail): Battle/btlEffect.c: 1289: H_Cdvd_Destroy(gBtl->effectResource);  ^ illegal implicit conversion from 'struct BtlE; Event/mt_evtCustomEvent.c: 215: if (H_Cdvd_IsFileLoaded(work->archive) == 1) {  ^ illegal implicit conversion from 'in
- `00102100` `H_Cdvd_ArchiveGetFile` (21 TUs, 2 unit(s) fail): Battle/btlEffect.c: 1289: H_Cdvd_Destroy(gBtl->effectResource);  ^ illegal implicit conversion from 'struct BtlE; Main/OpEd/ed_res.c: 169: data = H_Cdvd_ArchiveGetFile((void*)(uintptr_t)work[2], i, &size);
- `001021c0` `H_Cdvd_CacheFindFile` (22 TUs, 3 unit(s) fail): Event/mt_evtCustomEvent.c: 216: streamId = H_Cdvd_CacheFindFile(DAT_006a12d0, loadBuffer);  ^ i; Scene/mt_sceneFunc.c: 1929: return H_Cdvd_CacheFindFile(*icons, size);  ^ illegal implicit conversion from 'unsigned char *'
- `001023a0` `H_Cdvd_ReadSync` (23 TUs, 5 unit(s) fail): Battle/btlEffect.c: 1289: H_Cdvd_Destroy(gBtl->effectResource);  ^ illegal implicit conversion from 'struct BtlE; Scene/mt_sceneFunc.c: 1906: H_Cdvd_ReadSync(slot[i]);  ^ illegal implicit conversion from 'int' to 'struct HCdvd *'
- `00108570` `H_Fade_FadeOut` (20 TUs, 1 unit(s) fail): Main/Battle/Result/brp_birth.c: 122: extern void H_Fade_SetType(s32 type);  ^ identifier 'H_Fade_SetType(short)' redeclare
- `001085c0` `H_Fade_FadeIn` (15 TUs, 1 unit(s) fail): Main/Battle/Result/brp_birth.c: 122: extern void H_Fade_FadeOut(void);  ^ identifier 'H_Fade_FadeOut(...)' redeclared was
- `00108670` `H_Fade_SetType` (17 TUs, 3 unit(s) fail): Kosaka/Field/k_field.c: 165: extern void H_Fade_FadeOut(void);  ^ identifier 'H_Fade_FadeOut(...)' redeclared was declared as: 'un; Main/Battle/Result/brp_birth.c: 122: extern void H_Fade_FadeOut(void);  ^ identifier 'H_Fade_FadeOut(...)' redeclared was
- `0010a370` `func_0010a370` (13 TUs, 3 unit(s) fail): Event/mt_misc.c: 532: func_0010a370(slot,name);  ^ illegal implicit conversion from 'unsigned char[32]' to 'const char *'; Main/Battle/Result/br_root.c: 435: extern void H_Snd_PlayBgm(s32 id, s32 restart);  ^ identifier 'H_Snd_PlayBgm(sh
- `0010c3a0` `func_0010c3a0` (13 TUs, 8 unit(s) fail): Battle/btlVoice.c: 43: MaestroBlobNode* blob; // 0x08  ^^^^^^^^^^^^^^^ declaration syntax error (included from:; Camp/h_camp.c: 43: MaestroBlobNode* blob; // 0x08  ^^^^^^^^^^^^^^^ declaration syntax error (included from: h_
- `001158b0` `func_001158b0` (13 TUs, 8 unit(s) fail): Camp/h_camp.c: ; Event/Fcl/fclMisc.c: 680: sprite = FUN_001158b0(0, work->slots[slot].sprite, frame);  ^ illegal implicit
- `00115980` `func_00115980` (13 TUs, 7 unit(s) fail): Camp/h_camp.c: 43: MaestroBlobNode* blob; // 0x08  ^^^^^^^^^^^^^^^ declaration syntax error (included from: ut; Yajima/y_misc.c: 43: MaestroBlobNode* blob; // 0x08  ^^^^^^^^^^^^^^^ declaration syntax error (included from:
- `0016f190` `datGetFlag` (31 TUs, 6 unit(s) fail): Event/mt_misc.c: 460: return (s32)(datGetFlag() != 0);  ^ function call 'datGetFlag()' does not match 'datGetFlag(int)'; Main/Battle/Data/datCalc.c: 2507: if (record->unk_34 != 0 && record->unk_32 != 0 && datGetFlag() != 0 &&
- `0016f1f0` `datSetFlag` (20 TUs, 2 unit(s) fail): Event/mt_misc.c: 448: datSetFlag(camera, 1);  ^ illegal implicit conversion from 'void *' to 'int'; Scene/mt_sceneFunc.c: 40: extern s32 clndGetCurrentMonth(void);  ^ identifier 'clndGetCurrentMonth(...)' redeclared was declare
- `0017d800` `datGetScenarioMode` (81 TUs, 1 unit(s) fail): Main/Game/gm_root.c: 38: u32 clndCreateTask(void);  ^ identifier 'clndCreateTask(...)' redeclared was declared as: 'struct KwlnTask * (...)'
- `0017d920` `clndGetCurrentMonth` (9 TUs, 1 unit(s) fail): Scene/mt_sceneFunc.c: 40: extern s32 clndGetCurrentDay(void);  ^ identifier 'clndGetCurrentDay(...)' redeclared was declared as:
- `0017da40` `clndGetCurrentDay` (10 TUs, 1 unit(s) fail): Scene/mt_sceneFunc.c: 40: extern s32 clndGetCurrentMonth(void);  ^ identifier 'clndGetCurrentMonth(...)' redeclared was declare
- `0017fb90` `clndCreateTask` (2 TUs, 1 unit(s) fail): Main/Game/gm_root.c: 107: work->unk_10 = clndCreateTask();  ^ illegal impl
- `001831e0` `func_001831e0` (15 TUs, 12 unit(s) fail): Battle/battle.c: 200: u32 func_001831e0(s16 pcId, s16 slot, const DatEquipment* record);; Battle/btlAction.c: 200: u32 func_001831e0(s16 pcId, s16 slot, const DatEquipment* record);
- `00194b20` `kwlnTaskCreate` (18 TUs, 1 unit(s) fail): Event/mt_misc.c: 562: kwlnTaskCreate(parent,DAT_006a0ea0,0x106f,FUN_003953b0,0,0);  ^ illegal implicit conv
- `00194e10` `kwlnTaskInitEx` (16 TUs, 4 unit(s) fail): Graphics/Effect/eff_afpack.c: 350: arent, s32 priority, const char* name, void* update, void* destroy, void* work);; Main/OpEd/brp_seq.c: 1068: 1, 2, (void *)func_002757a0, NULL, 0);
- `00195460` `kwlnTaskExists` (29 TUs, 3 unit(s) fail): Battle/btlAICommand.c: 1168: if (kwlnTaskExists(work->procedureTask) == 0) {  ^ illegal implicit conversion from 'unsigned; Event/mt_evtMain.c: 
- `00195540` `kwlnTaskGetWorkData` (12 TUs, 2 unit(s) fail): Event/mt_misc.c: 1173: slots = (EvtEffectSlot *)kwlnTaskGetWorkData();  ^ function call 'kwlnTaskGetWorkData()' does not; Scene/mt_sceneFunc.c: 2904: state = (SceneBootState*)kwlnTaskGetWorkData();  ^ function call 'kwlnTaskGetWorkData()' doe
- `00195550` `kwlnTaskAddChild` (16 TUs, 2 unit(s) fail): Graphics/Effect/eff_afpack.c: 350: arent, s32 priority, const char* name, void* update, void* destroy, void* work);; Main/OpEd/op_root.c: 184: kwlnTaskAddChild(task, child);  ^ illegal implicit conversion from 'unsigned int' to 'struct KwlnTask *
- `00198590` `kwlnGetMainCamera` (56 TUs, 10 unit(s) fail): Battle/btlCamera.c: 958: FUN_004c9d70(kwlnGetMainCamera(),35.0f);  ^ illegal implicit conversion from 'struct RwCamera *' to; Event/mt_evtMain.c: 
- `0019d3f0` `K_Assert` (36 TUs, 4 unit(s) fail): Event/mt_evtMain.c: ; Main/Battle/Data/datCalc.c: 978: K_Assert((u32)D_0069aa80, 0x46d);  ^ illegal implicit conversion from 'unsigned in
- `0021c3f0` `func_0021c3f0` (28 TUs, 8 unit(s) fail): Main/Battle/Cmd/bpc_main.c: 554: tex1 = func_0021c3f0(1);  ^ illegal implicit conversion from 'void *' to 'unsigned int' D:; Main/Battle/Cmd/bpm_main.c: 145: texture = func_0021c3f0(1);  ^ illegal implicit conversion from 'void *' to 'unsigned int'
- `0021c9f0` `bpTex0021c9f0` (3 TUs, 2 unit(s) fail): Main/Battle/Result/br_res.c: 11: extern u32 bpTexCreateTmxRaster(void* data);  ^ identifier 'bpTexCreateTmxRaster(voi; Main/Social/sfl_res.c: 61: extern void* bpTexCreateTmxRaster(void* tmxMemory);  ^ identifier 'bpTexCreateTmxRaster(v
- `0021cce0` `func_0021cce0` (24 TUs, 8 unit(s) fail): Main/Battle/Cmd/bp_rush.c: 233: value = func_0021cce0(value);  ^ illegal implicit conversion from 'unsigned int' to; Main/Battle/Cmd/bpm_main.c: 17: extern u32 func_0021cca0(u32 texture, s32 frame);  ^ identifier 'func_0021cca0(vo
- `0021d3b0` `func_0021d3b0` (26 TUs, 12 unit(s) fail): Main/Battle/Cmd/bp_rush.c: 86: func_0021d3b0(dialog + 4, image);  ^ illegal implicit conversion from 'int' to 'void *'; Main/Battle/Cmd/bpc_main.c: 36: extern u32 func_0021cca0(u32 texture, s32 frame);  ^ identifier 'func_0021cca0(vo
- `0021d8e0` `func_0021d8e0` (27 TUs, 9 unit(s) fail): Main/Battle/Cmd/bpd_main.c: 189: func_0021d8e0(&entry->slot, &layout.rect);  ^ illegal implicit co; Main/Battle/Panel/baus_main.c: 54: extern void* func_0021cca0(u32 texture, s32 frame);  ^ identifier 'func_0
- `0021d950` `func_0021d950` (24 TUs, 12 unit(s) fail): Main/Battle/Cmd/bp_rush.c: 180: func_0021d950(work->mainQuad.words, &color);  ^ illegal implicit conversion from; Main/Battle/Cmd/bpd_main.c: 194: func_0021d950(&entry->slot, &layout.color);  ^ illegal implicit
- `0021e380` `func_0021e380` (19 TUs, 5 unit(s) fail): Main/Battle/Cmd/bpm_main.c: 17: extern u32 func_0021cca0(u32 texture, s32 frame);  ^ identifier 'func_0021cca0(vo; Main/Battle/Panel/bcm_panel.c: 820: func_0021e380(&panel->slotD, frame, 1);  ^ illegal implicit conversion from 'u
- `0021ec40` `bpTexCreateTmxRaster` (3 TUs, 1 unit(s) fail): Main/Battle/Result/br_res.c: 11: extern u32 bpTex0021c9f0(void* data);  ^ identifier 'bpTex0021c9f0(void *)' redeclared
- `003174e0` `mdlDestroy` (17 TUs, 4 unit(s) fail): Battle/btlEffect.c: 815: mdlDestroy(*(int *)&((BtlEffectNode *)(node))->model);  ^ illegal implicit conversion; Graphics/Model/mdlEffect.c: 13849: mdlDestroy();  ^ function call 'mdlDestroy()' does not match 'mdlDestroy(struct Model *)'
- `0034fd70` `FUN_0034fd70` (14 TUs, 5 unit(s) fail): Graphics/Model/mdlFile.c: 868: FUN_0034fd70((void *)payload, color);  ^ illegal implicit conversion from 'int *' to 'unsigned s; Kosaka/Field/k_sceneDraw.c: 418: FUN_0034fd70(modelFld2->mdl, 3);  ^ illegal implicit conversion from 'struc
- `0034fdf0` `mdlEffectSetChildPositionVec` (14 TUs, 1 unit(s) fail): Scene/mt_scene.c: 640: mdlEffectSetChildPositionVec(res->handle, &offset);  ^ illegal implicit conv
- `0035bb40` `scrCreateTaskFromHeader` (15 TUs, 1 unit(s) fail): Scene/mt_sceneFunc.c: 2199: scrCreateTaskFromHeader(handle, gMtSceneData.unk_b4, value);  ^ illegal implici
- `0035f160` `scrGetUserData` (22 TUs, 4 unit(s) fail): Battle/btlAICommand.c: 1182: action = scrGetUserData();  ^ illegal implicit conversion from 'int' to 'struct BtlAction *'; Battle/btlTarget.c: 414: action = scrGetUserData();  ^ illegal implicit conversion from 'int' to 'struct BtlAction *'
- `003a2d80` `itfMesMngInitialize` (5 TUs, 3 unit(s) fail): Event/mt_evtMessage.c: 28: void FUN_003a25f0(s32 stream, s32 enable);  ^ identifier 'FUN_003a25f0(int, unsigned char)' redecl; Main/Battle/Cmd/bcm_main.c: 87: u32 FUN_00177790(u32);  ^ identifier 'FUN_00177790(int)' redeclared was declared as: 'unsigned int (int)
- `003c72d0` `nmMesWindowOpenCurrent` (18 TUs, 1 unit(s) fail): Main/Battle/Panel/bp_root.c: 148: u32 itfMesMngInitialize(void*);  ^ identifier 'itfMesMngInitialize(struct BmdHeader *)' redeclare
- `003c77a0` `FUN_003c77a0` (17 TUs, 7 unit(s) fail): Main/Battle/Cmd/bp_tut.c: 34: void nmMesWindowOpenCurrent(s32 handle);  ^ identifier 'nmMesWindowOpenCurrent(struct BmdHeade; Main/Battle/Cmd/bp_tuta.c: 67: nmMesWindowOpenCurrent(FUN_0021c8b0(2));  ^ illegal implicit

### Not attempted

- `001192b0` `func_001192b0` (1 TUs): no-header: no include/ header pairs with src/h_perefect2.c
- `00119380` `h_perefect2IsPerEfect2Ready` (1 TUs): no-header: no include/ header pairs with src/h_perefect2.c
- `001193a0` `h_perefect2StartPerEfect2` (1 TUs): no-header: no include/ header pairs with src/h_perefect2.c
- `001193c0` `func_001193c0` (1 TUs): no-header: no include/ header pairs with src/h_perefect2.c
- `003951a0` `FUN_003951a0` (112 TUs): no-header: no include/ header pairs with src/Event/mt_misc.c
- `003b0170` `FUN_003b0170` (29 TUs): no-header: no include/ header pairs with src/_frFont.c
- `003b0d70` `FUN_003b0d70` (22 TUs): no-header: no include/ header pairs with src/_frFont.c
- `003b0e20` `thunk_FUN_003b0e54` (23 TUs): no-header: no include/ header pairs with src/_frFont.c
- `003b0e70` `frFontSetFlagBits` (23 TUs): no-header: no include/ header pairs with src/_frFont.c
- `003b0e90` `frFontClearFlagBits` (19 TUs): no-header: no include/ header pairs with src/_frFont.c

KwlnTask handle family (`kwlnTaskDestroyWithHierarchy`): the Yajima units (`y_stparts.c`, `y_misc.c`, `y_timeLimit.c`,
`y_misc_callees.h`) and `sfl_persona.c` keep `FUN_00195020`/`func_00195020` with a `u32` task because they hold the tasks in
`u32` fields (`YRuntimeUnitRow.ctl`, `fxHandle`, `SflPersonaWork.resource`) that also feed unrelated u32-typed callees; retype
those fields together with `FUN_001b0260`/`001b0240`/`001a5320..57a0` (note `func_001a57a0` is defined `(f32, f32, KwlnTask*)`
while its callers pass the task first) and the destroy declarations follow.

## Deferred prototype unification, batch 3-4 (auto driver)

Generated from `build/proto_deferred.json` by the unification driver: each entry is a function whose
definition prototype could not be shared without moving a MATCH (instruction evidence) or without the
callers' variables/fields being retyped (the compile error is the evidence). Landed functions are not
listed.

### A MATCH depends on the local declaration

(none)

### Callers pass handles/values of the wrong type (compile error with the real prototype)

(none)

### Not attempted

(none)

Manual notes from the same batches:

- `0034fdf0` `mdlEffectSetChildPositionVec`: `src/Scene/mt_scene.c` keeps `FUN_0034fdf0(res->handle, &offset)` (implicit declaration): `ResrcEffect.handle` is `s32` (effect object) and mwcc rejects int -> void*; retype it with `FUN_0034fcd0`/`FUN_0034ff70`/`FUN_0034fd70`/`mdlEffectBuildObjectMatrix` (effect-object family).
- `004cb750` `RwFrameTranslate`: `src/Graphics/Model/mdlEffect.c` keeps `extern u64 FUN_004cb750(u32, void*, u32)` (resolved later in `690bc1d95`: `DAT_007ce560` is an `RwFrame*` now); `src/Event/Fcl/fclCombineEffect.c` keeps its own declaration (Fcl lane); `src/rw/rwcore.c` `FUN_004cb750(undefined8)` is a NONMATCHING Ghidra body (vendor tree) that still drops a1/a2.

## Deferred prototype unification, batch 5 (effect wrappers, vendor mode)

Generated from `build/proto_deferred.json` by the unification driver: each entry is a function whose
definition prototype could not be shared without moving a MATCH (instruction evidence) or without the
callers' variables/fields being retyped (the compile error is the evidence). Landed functions are not
listed.

### A MATCH depends on the local declaration

(none)

### Callers pass handles/values of the wrong type (compile error with the real prototype)

- `00488f30` `RpRandom` (22 TUs, 1 unit(s) fail): Main/Battle/Cmd/bpe_main.c: 28: extern void RwMatrixScale(void* matrix, const void* scale, s32 combine);
- `0048ee70` `RpMaterialAddUserDataArray` (2 TUs, 1 unit(s) fail): Kosaka/Field/k_fldrc.c: 899: value = RpMaterialAddUserDataArray((u32)color, D_00678F90, 1, 1);
- `0048eed0` `RpMaterialGetUserDataArray` (2 TUs, 1 unit(s) fail): Kosaka/Field/k_fldrc.c: 900: value = RpMaterialGetUserDataArray((u32)color, value);  ^ illegal imp
- `004be1e0` `RtQuatTransformVectors` (6 TUs, 1 unit(s) fail): Battle/btlCamera.c: 
- `004c2f10` `RwMatrixUpdate` (6 TUs, 1 unit(s) fail): Kosaka/Field/k_unit.c: 875: RwMatrixUpdate((u64)func_00318b60(*model));  ^ illegal implicit conversion
- `004c31b0` `RwMatrixRotate` (25 TUs, 2 unit(s) fail): Battle/btlCamera.c: ; Kosaka/Field/k_sceneDraw.c: 1026: RwMatrixRotate(-180.0f, directionalMatrix, &axis, rwCOMBINEPOSTCONCAT);
- `004c33d0` `RwMatrixScale` (8 TUs, 1 unit(s) fail): Graphics/primitive.c: 721: RwMatrixScale(buffer, &frame->values[3], 0);  ^ illegal implicit conversion from 'unsigned char[64]'
- `004c38c0` `func_004c38c0` (190 TUs, 1 unit(s) fail): Yajima/y_stparts.c: 4154: matrix = RwMatrixCreate();  ^ illegal implicit conversion from 'struct RwMatrixTag *' to 'unsigned int'
- `004c69f0` `RwV3dNormalize` (29 TUs, 1 unit(s) fail): Kosaka/k_vpad.c: 2374: RwV3dNormalize(&sideDelta, &sideDelta);  ^ illegal implicit conversion from 'struct RuntimeVec3 *'
- `004c6ac0` `RwV3dLength` (28 TUs, 2 unit(s) fail): Battle/btlTarget.c: 1048: RwV3dLength(delta);  ^ illegal implicit conversion from 'float[3]' to 'const struct RwV3d *'; Kosaka/k_vpad.c: 2152: total += RwV3dLength(&delta);  ^ illegal implicit conversion from 'struct RuntimeVec3 *' to 'const struct RwV3d
- `004c6b20` `RwV2dNormalize` (6 TUs, 1 unit(s) fail): Battle/btlCamera.c: 
- `004c9d00` `RwCameraEndUpdate` (14 TUs, 2 unit(s) fail): Event/mt_misc.c: 896: RwCameraEndUpdate(frame);  ^ illegal implicit conversion from 'int' to 'struct RwCamera *'; Main/OpEd/ed_sr.c: 252: RwCameraEndUpdate(func_00198590());  ^ illegal implicit conversion from 'unsigned int' to 'str
- `004c9d10` `RwCameraBeginUpdate` (15 TUs, 2 unit(s) fail): Event/mt_misc.c: 879: if (RwCameraBeginUpdate(frame) != 0) {  ^ illegal implicit conversion from 'int' to 'struct RwCamera *'; Main/OpEd/ed_sr.c: 241: if (RwCameraBeginUpdate(func_00198590()) != 0) {  ^ illegal implicit conversion from 'unsigned int'
- `004cb2f0` `func_004cb2f0` (158 TUs, 2 unit(s) fail): Graphics/Model/mdlManager.c: 2337: matrix = *(RwMatrix*)RwFrameGetLTM(found);  ^ illegal implicit; Main/Battle/Cmd/bpe_main.c: 28: extern void RwMatrixScale(void* matrix, const void* scale, s32 combine);
- `004d7f60` `RpSkyRenderStateSet` (54 TUs, 12 unit(s) fail): Event/mt_evtMisc.c: 773: RpSkyRenderStateSet(2,0x44);  ^ illegal implicit conversion from 'int' to 'void *'; Kosaka/Field/k_sceneDraw.c: 2201: RpSkyRenderStateSet(2, 0x44);  ^ illegal implicit conversion from 'int' to 'void *' D:

### Retail callers of one function disagree on the argument width

- `00174800` `datPersonaGetByPcId`: the callee narrows its own argument (`andi $s0, $a0, 0xffff`), and
  it is exactly `DatPersonaWork* datPersonaGetByPcId(s32 id) { u16 pcId = id; ... }` or
  `(u16 pcId)`. The callers split: `g_data.c` (`datGetExp`, `datGetExpUntilNextLevel`,
  `datPersonaGetLevelByPcId`, ...) and `btlUnit.c` `btlActionCreateWithUnit` carry the call-site `andi $a0, $a0, 0xffff`
  of a `u16` prototype, so with an `s32` prototype nine `g_data.c` functions and `btlActionCreateWithUnit`
  stop matching (nd 19..416); `br_friend.c` `func_001fb130` / `func_001fb1b0` / `FUN_001f9e90` pass the
  full register (`daddu`, an untouched `$a0`), so with the `u16` prototype they stop matching.
  No single prototype reproduces both, and a `(u16)` cast at ten call sites would be a steering cast.
  `u16 pcId` stays canonical (11 units unified), and its prototype is the only thing in
  `Main/Battle/Data/datPersonaGetByPcId.h`, split out of `datPersona.h`. `br_friend.c` is the model of
  the original: it never saw the prototype, so it includes `datPersona.h` and `g_data.h` in full but
  not that header, and declares `DatPersonaWork* datPersonaGetByPcId();` old-style under the canonical
  name, with a comment at the declaration. A K&R declaration after the prototype would not work (the
  composite type keeps the prototype and the call sites narrow), so a unit with full-width retail calls
  must stay out of that one header. The ten units that call the getter with a u16 argument include it.
  The two second names `FUN_00174800` / `func_00174800` and the `FUN_00174800` symbol registration are
  gone.

### The packed colour word is passed as s32* / u32* / RwRGBA* / void*

- `0034ff90` / `00350040` `mdlEffectSetPackedColor(void*, s32*)` / `mdlEffectGetPackedColor(void*, s32*)` and the model colour
  pair `mdlSetColor(Model*, const RwRGBA*)` / `mdlGetColor`: the same four-byte colour is typed `s32*` in mdlFile.c's list
  walkers, `u32 EvtEventWork::packedColor` (passed to the effect wrappers AND to the model colour setter),
  `RwRGBA` in `mt_sceneFunc.c` (it reads `.a`) and `(s32*)&eplColor` in h_fade.c. One prototype needs the colour typed once
  (a union or `RwRGBA` in the effect wrappers, with the pun inside their bodies), and that moves the definitions'
  bodies. `mt_evtMenu.c` keeps `FUN_00318ad0` / `FUN_00318b00` and a local `mdlEffectGetPackedColor`, `mt_sceneFunc.c` a
  local `mdlEffectGetPackedColor(void*, void*)`, until that is decided. The handle side is done: `ResrcEffect::handle`,
  `EvtEventWork::colorHandle` / `packedHandle` and the effect-object helpers are real `void*` / `RwMatrix*`.
- `mt_evtMenu.c` `evtMenuResourcePickDrawRow` reads `res->handle` of a type-10 resource (`ResrcModelFld`, `mdl` at 0x104) through
  `ResrcEffect*`: same offset, wrong struct; it needs a `ResrcModelFld*` view in that branch once `colorHandle` is a `Model*`.

### Text pointers held as u32 around the font-line creator (003b0970)

- `003b0970` `FUN_003b0970` (`FrFontLineLayout* (u8* text, int slot, int palette, int style, FrFontLineLayout* line)`, 17 TUs): nine units keep a
  shadow declaration because they hold the text pointer and the returned layout in `u32`: bcm_main.c (about 28 calls; `DAT_007cc414`, `DAT_007cc410`,
  `D_00684F00[]` and the `datPersonaGetRow` result are `u32` text pointers), bpc_main.c, bpm_main.c, br_hero.c, br_panel.c, br_res.c, brp_param.c,
  ed_scroll.c, sfl_psel.c. `func_00177790` / `func_00177670` (`u8* (s16 pcId)`, landed in datPersona.h) feed it: bcm_main.c's six calls cast the
  result `(u32)` and br_res.c's shadow takes `u8* text`, both as the boundary until the text-pointer tables and the layout handles are retyped.

### Retail callers narrow an argument the callee takes at full width (Fcl)

- `003b32d0` `frFontDrawTextEffect` (`int (s32 x, s32 y, f32 scale, u32 color, u32 character, u32 fontId, const char* text, u32 flags, u32 effect)`,
  `frTagTable.h`; the seventh parameter is the text pointer, not a slot number): the callee does not narrow `character` (an `s8` parameter adds
  `dsll32/dsra32` before the inner `FUN_003b0970` call: MISMATCH), and Camp's calls match with it. Fcl's `FUN_003f5830` calls it with the
  `s32 font` local narrowed to `s8` at the call (`dsll32 $a3, $s5, 24` / `dsra32` before the jal, i.e. an `s8` parameter at that call site), so
  that unit keeps its own `s8 font` declaration (`fclShopDraw.h`) and the `#pragma alias FUN_003b32d0_f32 / _i` pair in `fclShop.c` (second
  names, unused); `DAT_007ce4e4` is also declared as `FclGlyphSet*` there although the argument is a text row, so the Fcl call needs
  `(const char*)` until the table is typed. Camp's calls were written `(x, scale, y)` against a permuted declaration; they now follow the
  prototype's `(x, y, scale)` order and still match.

### One function, the callee's return width and its callers' disagree (Comu_IsLinkCalled)

- `003bebd0` `Comu_IsLinkCalled` (`u8 Comu_IsLinkCalled(int socialLink)`, mt_sceneFunc.c): retail inlines its body into `Comu_CollectCallLinks` as `u8` (an `s32` definition leaves
  `Comu_CollectCallLinks` at nd 94), and `comuFunction.c` / the defining unit's own caller match with `u8`; `comuSasoi.c`'s caller (`comuSasoiPickRandomInviter`) takes the full
  word (a `u8` prototype adds an `andi`, nd 161). `comuSasoi.h` therefore no longer declares it (so `mt_sceneFunc.c` can include the header), and
  `comuSasoi.c` calls it with no prototype in scope, as the original source did (C89 implicit int, the br_friend model): the one call is counted in
  `config/protos_lint_baseline.json` for that unit (`src/comuSasoi.c`: 1) and is intentional, not a debt to retire.

### H_Cdvd request / file handles held in integer fields

- `00100d80` `H_Cdvd_Request`, `001016b0` `H_Cdvd_IsFileLoaded`, `001021c0` `H_Cdvd_CacheFindFile`, `00100ec0` `H_Cdvd_Destroy`, `001023a0` `H_Cdvd_ReadSync`,
  `00102100` `H_Cdvd_ArchiveGetFile` (h_cdvd.h, `HCdvd*` handles): 79 units use them with the real types and have dropped their copies. Thirteen units keep
  their own declarations because the callers hold the request handle in an `s32`/`u32` field and the loaded-file pointer in a `u32`, with the size out-parameter
  as a `u8[4]` scratch: mt_evtPMFileReader.c (`dirA`/`dirB`/`dirC`), mt_evtCustomEvent.c (`archive` and `textHandle` fields of the give-task/movie-task works;
  `streamId` is the loaded BMD pointer passed on to `evtMessageWindowOpenType0(EvtMessageWindow*, u32 resource)`, whose `u32` parameter and the `stream` fields are the next
  retype), mt_evtCardEffect.c, mt_misc.c, k_fldrc.c, k_unit.c, k_vpad.c, ed_res.c, mt_sceneFunc.c, y_misc.c, y_stparts.c, comuTimerSequence.c, fmGslCont.c.

### Fold `YajimaVec3` into `RwV3d` (and why the `*(YajimaVec3*)&pos` copies exist)

- `include/Yajima/y_misc_internal.h` declares `YajimaVec3 { f32 x, y, z; }`, layout-identical to `RwV3d` (12 bytes, no packing or alignment attribute). Folding it into `RwV3d` is a
  type retire like `RuntimeVec3` and `RuntimeMatrix`, still to do across the Yajima units (`YSmapDrawWork::position` is already `RwV3d`).
- The four copies `saved = *(YajimaVec3 *)&pos;` in `FUN_00429ef0`, `FUN_00429fe0`, `FUN_0042a230` and `FUN_0042a310` (y_misc.c) are not a type difference at work. Measured with a
  reduced test in the project compiler: copying a 12-byte three-float struct **through a pointer** (`*a = *b`, either struct type) compiles to `lwc1 / lwc1 / lwc1 / swc1 x3`, and
  copying one **named object** to another (`t = g1; g2 = t;`, either struct type) compiles to `ld + lwc1 / sd + swc1` (it assumes the 8-byte alignment of a named object). The retail callers
  of `K_FldFrame_CtlGetPos` copy the returned struct with `lwc1/swc1`, which only the pointer form reproduces: with `RwV3d saved; saved = pos;` the four functions go to nd 102..107 (`ld/sd`
  and the two following instructions move). The cast is therefore a pointer dereference that stands in for the original's pointer-shaped copy (the original most likely copied through a
  pointer, or from an object whose alignment mwcc could not assume), not a pun between two vector types; replacing it needs the original's shape, not a type fold.

### SDK math calls on raw stack scratch (btlCamera.c, primitive.c)

- `RwV2dNormalize`, `RtQuatTransformVectors`, `RwMatrixScale` (rw shim prototypes) are unified in the units whose callers hold real types. `src/Battle/btlCamera.c` keeps its copies: its stack
  scratch structs hold `RwV3d` / `RtQuat` / `RwV2d` data as `float[3]` / `float[4]` / `u8[]` arrays (`scratch.sourceFirst`, `scratch.quat`, `(u8*)&unit->rot`, `(f32*)&work.horizontal`, ...), so
  every call needs the array members retyped, not cast. `src/Graphics/primitive.c` passes a `u8[64]` buffer as the matrix of `RwMatrixScale` (`FUN_004c2f30((int)instance, buffer, ...)` reads it
  back); the buffer is an `RwMatrix` that has to be typed together with its other uses.

### Not attempted

(none)

## Candidate fourth union rule: float/integer bit views

`plausibility_audit.py --unions` flags three dual views (`int_ptr`, `wide_int`, `sign_twin`, see
[CONTRIBUTING](CONTRIBUTING.md#the-plausibility-gate-and-the-grandfathered-list)). It deliberately does
**not** flag a float and an integer of the same width over the same bytes (`union { f32 f; u32 bits; }`,
`union { f32 scalar; s32 signedValue; }`, `{ f32 value; u32 word; }`): that was outside the first brief, and
it is the classic bit-reinterpretation idiom, so some sites may be honest (a value that really is stored as a
float in one state and as an integer id in another). It is still the same pun the other three rules remove:
one field read under two types to steer a load or a store, with no discriminant.

A census over first-party `include/` and `src/` (untagged unions only, same offset and size, one `float`
leaf and one `int` leaf) finds **56** such unions, so a fourth rule is not free. Largest groups:

- `include/Graphics/Model/mdlEffectInstanceTypes.h`: the BlurFilter/Distort/Ring/Instance
  `{ f32 scalar; s32 signedValue; ... }` parameter words (documented there as mode-dependent per effect kind, so
  most are probably tagged unions awaiting a named discriminant).
- `src/Battle/btlVoice.c`: eight local `{ raw; vec }` scene unions; `btlBossElizabeth.c`, `datCalendar.c`,
  `_h_camp_system.c`, `mdlEffectEffTypes.h`, `polygon_thunder_internal.h`: `{ f32 value; u32 bits; }` words.
- Event/Fcl: `mt_evtNode.h` `valueNN/wordNN` pairs, `EvtMenuSoundCurve`, `fclShopMisc.c` `FclShopFloatPair`,
  `FclMisc9570SpecialValues`, `fclShopBGManager.c` `{ f; i; }`.
- Singles: `Script/scr.h` `ScrInstruction` (`iOperand`/`fOperand`, tagged by the opcode), `fr_font_internal.h`
  (`scale` / `scaleFixed`), `h_fileSetup.c`, `sfl_ground.c`, `resrcManager.h`.

If the rule is adopted, the route is the same as for the others: tag a union whose members serve different kinds
of object (`ScrInstruction`, the per-kind effect parameter words), and give every other field the one type
retail's loads show (`lwc1` against `lw`), converting at the callee with a real cast or an `RwV3d`/`CampPair`
copy instead of a reinterpretation.

## Open data ownership: `gPcs` and the pcId -1 equipment bag (`0x00833948`)

`gPcs` is declared `DatPc gPcs[PC_MAX]` at `0x00833948` (`DatPc` is `0x364` bytes), but the data around it is not a uniform array of
`DatPc`. Evidence for the data-layout pass that owns this range; `gPcs` itself was left unchanged:

- The pcId -1 equipment accessors (`datGetEquipmentId` and its siblings in `g_data.c`, `datCountEquipments`, `datClaimDayEventRewards`, the save reader that
  loads a 400-byte chunk) all address one table of 20 `DatEquipment` (`0x14` bytes each) at `0x00833E80`, now `gEquipmentStock`.
  `0x00833E80 + 20 * 0x14 = 0x00834010`, which is `&gPcs[2]`, the first real party member (the `0x6c8` base every `pcs = &gPcs[2]` form materialises).
- `0x00833E80 = gPcs[1] + 0x1d4`, and `gPcs[1] + 0x364 = 0x00834010`: the bag fills exactly the tail of the `gPcs[1]` record. The typed
  `DatPc` view of that tail is `unk_1d0[0x190]` plus `equipPresetLevel` (`datSetEquipPresetLevel` / `datGetEquipPresetLevel`, MATCH), so `DatPc.equipPresetLevel` aliases the last
  two bytes of bag slot 19 (`unk_10`/`unk_12`). PC slot 1 is the hero (`IS_HERO(pcId)` reads `gGlobalWork.heroEquip` instead), so
  `gPcs[1]` is unused as a party member and its storage is reused by a separate object.
- The nominal `gPcs[0]` span (`0x00833948..0x00833CAC`) contains the separate `gCampResources[14]` array at `0x00833B70..0x00833BA8`.
  Retail `00119a20` zeros all fourteen pointer slots, `00119a60`/`00119a80` read/write the array by index, and the Camp archive loader populates it.
  The social-stat atlas at `0x00833B94` is slot 9, not a `DatPc` member. `D_00833A78`, `D_00833C58`, `D_00833C5A` and `D_008339F4..`
  are other symbols inside this nominal record; the surrounding ownership remains open.
- The same tail-of-record trick appears for the party: `DatPc + 0x310` holds 20 `{u16 id; u16 value}` pairs (`0x7FD858 + pcId * 0x364` in
  retail's address arithmetic, `datGetItemCount` / `datSetItemCount` / `datAddItemCount`), and `slotFlags` at `DatPc + 0x110` is addressed through a
  folded base `0x00834120 = &gPcs[2] + 0x110` that no typed `gPcs[i].slotFlags[k]` spelling reproduces (`func_00177c10/c50/ca0`, nd 2-4).

Either `DatPc` is not `0x364` bytes / `gPcs` has fewer or different elements over this range, or the party records are separate
objects that the linker placed back to back. Settle that (symbol sizes from retail's data section, the save-chunk sizes
`400` and the party record copy) before renaming more of the `D_008339xx` byte symbols.

## Deferred type migration: Yajima's nm list model (protos)

`include/Yajima/y_misc_internal.h` carries its own `NmlistNode` / `NmlistList` / `NmlistManager` for the objects that
`include/nmList.h` / `nmSequence.h` call `NmNode` / `NmList` / `NmContext` (same layout: node `+0x14` payload against
`NmNode.obj`, list head/tail/cursor/count, manager callbacks). The comuData.c list calls (`nmListAllocContext`, `4910`, `4b50`,
`45f0`, `49e0`, `4a90`) are therefore declared once more in `include/Yajima/y_misc_callees.h` with the Yajima types
(they were declared separately in `y_misc.c` and `y_stparts.c` before 3293bd59a). Consequences:

- `y_misc.c` cannot include `nmList.h`/`nmCmdList.h` (the same names would be redeclared with different parameter types), which
  is why a game-side prototype such as `FUN_003c7070` has to live in a header with no `nmList.h` include.
- The real fix is a type migration, not a prototype fix: retype the fusion player's pool/command/request payload holders to
  `NmContext*`/`NmNode*` (payload through `NmNode.obj`/`work`), delete the `Nmlist*` types and the six Yajima declarations,
  then use `nmList.h` from `y_misc.c`/`y_stparts.c`/`y_timeLimit.c`. Verify those three units plus `fclCombineEffect.c`
  (off limits, still spells the calls through `#pragma alias`).

# Camp recoveries 6

Takeover of an earlier batch's batch (`src/Camp/_h_camp_comu.c`, `_h_camp_status.c`), Open work and
hazards are in `camp-open-work-notes.md`; this file lists what closed after it and how.

## Batch 1

| Address | Source | Result |
|---|---|---|
| `0012e3b0` | `_h_camp_status.c` | **MATCH 4,896 B** (nd 4). Case 4's item word masks both halves: `(datGetEquipmentId(...) & 0xffffU) \| ((datGetEquipmentEffect(...) << 16) & 0xffff0000U)`, the same pack the shop code writes as `FCL_SHOP_PACK_WORD`. Retail keeps the high mask (`lui 0xffff; and`), the low one folds into the `u16` return's `andi`. With a mask on each side neither operand is heavier, so b210 evaluates the id call first while `x`, `y` and the colour are plain call arguments: three temporaries created in source order (colour, x, y), coloured in descending number, which is retail's `s5/s4/s3`. The earlier draft kept `x`/`y` as locals (surviving copies numbered below the colour temporary) because the unmasked `id \| (effect << 16) & mask` evaluated the effect call first when everything was inline. |
| `0012f6d0` | `_h_camp_status.c` | **MATCH 5,988 B** (nd 459). Three facts, each read from retail: (1) case 4's sprite lives in the inherited-argument register (`s4`), so it is the same variable as the uninitialised first draw argument, as in `0012e3b0` (448 -> 93 edits: the node gets a definition, 20 physical neighbours, and is no longer simplified ahead of `betterRed`); (2) retail's spill frame lists the named spills in declaration order (`0x190..0x160` the four old values, `0x150/0x140` case 0's green/blue, `0x130` textMode, `0x12C` iconOffset, `0x110/0x100` betterBlue/betterGreen), and the last simplify pass needs `rowY` and case 0's colour bytes numbered below `row`: they are declared at the case-3 scope ahead of `row`, the per-row locals end `iconOffset, betterBlue, betterGreen, betterRed` (93 -> 7 edits); (3) the seven per-row `inventorySlots[firstVisibleEntry + row]` reads add the base first (E.5): function-scoped `opt_loop_invariants on` (7 -> 0; an element-address accessor also gives 0, the pragma is the smaller change). Case 6 uses the same two-mask item word. |

## Method notes (new here)

- **Colour what-if without compiling.** `build/batch_ra.py` loads a `*-after_colorgraph_assignment.json` snapshot and replays both the F.10
  simplify passes and the colour choice (lowest free ordinary register, else the first free callee-saved register); it reproduces the
  compiler's colours for every node of both rounds of `0012f6d0` (748 and 796 nodes, 0 mismatches). Renumbering the named locals in the model
  (`build/batch-f6d0-whatif.py`, hill climb, 3,000 orders in 16 s) says whether any declaration order reaches retail's registers at all:
  for `0012f6d0` it could not move the inherited argument past `betterRed`, which pointed at the missing definition; after that fix it
  found an order in seven steps and named the constraint (`rowY`, `red` below `row`).
- **`build/batch-rr.py PART NAME ADDR [candidate.c]`** captures a candidate body without editing the source (scratch copy of the unity
  unit, `tools/rareduce.py` prune, debugger run, last-round push trace with pass numbers and spill picks from `build/batch-ratrace.py`).
  About 18 s per capture.
- **Spill slots are handed out in vreg order within a colouring round**, 16 bytes each from the top (named locals first, then the `sq`
  temporaries), so the retail frame gives the relative declaration order of the spilled locals directly.
- **An uninitialised local has 17 physical neighbours, a defined one 20** (an earlier batch). When retail's inherited register is also used for a
  real sprite in another case, they are one variable; the extra three neighbours keep it from simplifying early.
- **Operand weight decides call order inside one expression**: `A | ((B << 16) & m)` evaluates B first; `(A & m1) | ((B << 16) & m2)`
  evaluates A first (left operand, equal weight).
- `MSYS_NO_PATHCONV=1` is needed for script arguments that start with `//`.

## Gates (merge `6ce3bf610` of p3fes-complete `afc98b162`)

Full verify against `merged420.json`: only the two tuples above change, **+10,884 MATCH bytes** (10,016 MATCH, 4,028 NONMATCHING, 2 STUB,
the known CRI size mismatch). plausibility (callcast, unions) 0, name_audit and name_dupes pass, reloc 0 wrong targets, literals 0
mismatches, defuse 0, protos_lint 354 (= baseline), configure + ninja both checksums OK, link_report 247 units, 9,141 from C, 26 demotions.

## Batch 2: the social-link carousel and detail card (`_h_camp_comu.c`)

| Address | Result |
|---|---|
| `001380e0` | **MATCH 1,740 B** (nd 123). Carousel mode 1. |
| `001387b0` | **MATCH 1,736 B** (nd 122). Carousel mode 2 (mode 1 only adds `alpha = 0` before the strip). |
| `00139fc0` | **MATCH 4,108 B** (asm-only draft, 1027/1028 instructions, nd 1596). Detail card with its entrance animation. No pragma. |
| `0013afd0` | **MATCH 3,296 B** (nd 681). Detail card, finished state. No pragma. |

One finding closed all four: **a group that forwards a never-assigned sprite pointer owns that local.** The old drafts
passed one or two caller-level `parent` locals into every `static inline` group, and the residual was a rotation of the saved
registers that no declaration order reached (measured with the model below: all 40,320 orders of the eight locals of
`001387b0` leave at least eight nodes wrong). With the uninitialised `MaestroRenderNode* sprite` declared inside each group
(`campListHeader`, `campListHighlight`, `campDetailBadge`, `campDetailTitle`, `campDetailFooter`, `campDetailPortrait`,
`campDetailTicker`) every expansion gets its own node; they do not interfere with each other, so they share registers the
way retail does (`s5`/`s7` in `00139fc0`, `s5`/`s6` in `0013afd0`, `s6` in the carousel), and the long-lived parameters keep
retail's colours. The asm-only mode 0 (`00137580`) shows the same variable holding a created sprite in one branch and being
forwarded uninitialised in the other, which is the retail evidence that it is a sprite local and not a parameter. In the
carousel the footer's is a second caller-level local declared ahead of the list counter (one shared local: 77 edits).

Other facts, each read from retail:

- **Position-first prototypes.** All four store `a0` before copying `f12` in the prologue, so the pair is the first
  parameter (`FUN_001380e0`, `FUN_001387b0`, `FUN_00139FC0`, `FUN_0013AFD0`; `FUN_00136a10` loads the pair first at its call
  sites). The dispatchers `FUN_00136820` / `FUN_00138E80` only forward registers and stay MATCH.
- **A coordinate that retail reloads from the stack copy at every call is written at every call**
  (`415.0f + position.y` four times in the two footers); a `rowY` local kept it in a saved float.
- **`opt_loop_invariants on` (carousel only, function-scoped)** hoists the row fade `alpha = 0` and the `entries + offset`
  base out of the list loop, which is retail's `daddu s2,zero,zero` / `addu fp,s7,v0` preheader; the loop body is the plain
  `entries[offset + i]`.
- **Help-message tables are rows indexed by `rank - 1`**: `D_005D6FF0[link][12]` (ten ranks, then the two special
  states at `[10]` / `[11]`) and `D_005D72AC[bustup][10]`. Retail's `0x5D6FEE + id * 24 + level * 2` is the folded
  `[id][level - 1]`; the old drafts spelled it as `D_005D6FEE[id * 12 + level]`, a flat index into the word before the table.
- **Raw `entries[offset + selected]` at every use** in the detail card (retail re-forms the address after each join); an
  `item` pointer or an `id` local kept an extra saved register (20 edits in `0013afd0`).
- **`255 - fade` evaluated before a call and OR-ed after it** (`campDetailName`: around `sprintf`) is the file's two-statement
  colour idiom (`color = 255 - fade; ...; color |= 0xffffff00`), a real second definition, so the subtraction is not sunk
  past the call.
- Mode 1 passes the arcana (`D_005E3220[id]`), not the link id, to `FUN_00138EE0` (retail `lb a1` at `0013b06c`); kept as is.
- Cleanups measured at nd 0 on both detail functions and applied: no `(s16)` / `(u8)` argument casts (the prototypes
  convert), `s32 level` everywhere, uniform `(alpha, position, ...)` group parameters.
- `FUN_003b2f90` (MATCH in `_frFontEx.c`, `u8* text`) has no header declaration; `_h_camp_comu.c` declares it with the
  definition's signature. Its owner header `fr_font_internal.h` belongs to another batch:.

## Tools added in this batch

- `build/batch-whatif.py SNAPDIR CONFIG.py` (hill climb) and `build/batch-whatif-all.py` (exhaustive up to nine locals,
  generator): renumber the named locals in the colouring model and report whether any declaration order reaches the
  retail registers. A negative answer in seconds is what pointed away from declaration order and at the node set.
- `build/batch_detail.py` / `build/batch-detail-apply.py`: splice harness and CRLF-preserving installer for a function
  pair that shares helpers (work files in `build/`), `build/batch-shape.py` (opcode-shape diff with registers and
  relocated immediates normalised), `build/batch-show.py` (hunks plus a retail/object register-pair census).
- `build/batch-integrity.py`: hashes every tracked file against the index (see below).

## Unclean restart (between batch 1 and the batch 2 gates)

The machine restarted while the installer was writing. Found afterwards: `src/Camp/_h_camp_comu.c` and the installer
script were all NUL bytes (284,710 and 3,542 zeros); nothing else. `git status` only showed the source because its size
had changed, so stat data was not trusted: `build/batch-integrity.py` re-hashed all 1,214 tracked files against the
index (one difference, the zeroed file), no `MERGE_HEAD` / `index.lock`, and my three earlier commits were ancestors of
`HEAD`. The zeroed file was restored from `HEAD` (it held no data), the unit re-verified identical to the pre-restart
report (242 MATCH / 39), the two candidates re-scored nd 0 from the intact work files, and the installer was rewritten.
Lesson kept in the installer: read back and compare after writing, and commit as soon as the unit verify is clean.

## Gates (merge `e109bfc56` of p3fes-complete `899a3c074`)

Full verify against `merged423.json`: only `00139fc0` and `0013afd0` change, **+7,404 MATCH bytes** (10,028 MATCH, 4,016
NONMATCHING, 2 STUB, the known CRI size mismatch); `001380e0` / `001387b0` (+3,476 B) went in with. plausibility
(callcast, unions) 0, name_audit and name_dupes pass, reloc 0 wrong targets (44,103 calls), literals 0 mismatches / 0
unresolved (3,232 literals), defuse 0, protos_lint 349 (= baseline), configure + ninja both checksums OK, link_report 247
units, 9,153 from C, 26 demotions.

## Batch 3: carousel mode 0, the name list, the row draft (`_h_camp_comu.c`)

| Address | Result |
|---|---|
| `00137580` | **MATCH 2,912 B** (asm only before). Carousel mode 0 (entrance animation) written on the shared list groups on the first compile: the card back gained a `yScale` parameter whose zero branch draws the plain sprite through the same never-assigned local (retail forwards `s3`, the register of the created sprite, at `001377a8`), the highlight and the banner gained `alpha`, the entrance strip is its own group (retail copies the pair to `0x100` for it). Modes 1/2 and the dispatcher stay MATCH on the generalised helpers. Function-scoped `opt_loop_invariants on` (nd 2084 -> 0). |
| `00139660` | **MATCH 1,888 B** (asm only before). Persona-name list of the detail card: three loops (nine or eight special bust-up ids, or the link's three) sharing one function-scope counter. `opt_loop_invariants on` hoists the row origin sums, the colour word and the text origin (nd 1556 -> 50, opcode-identical); `opt_lifetimes on` closes the registers (50 -> 0). |
| `00136a10` | Typed guarded draft, **NONMATCHING nd 60, 572 of 572 instructions, 69 register-only edits** (asm only before). One carousel row. The banned `#pragma alias` / `#define D_00833B44` scaffolding around its `INCLUDE_ASM` is gone. Residual below. |

New levers and facts:

- **`opt_lifetimes on` splits a reused variable per lifetime, and the later lifetimes are numbered late.** In `00139660` retail
  colours the counter `s1` in the first loop and `s0` in the other two, with the hoisted colour word the other way round
  (`s0`, then `s1`/`s2`). One node cannot do that, and three block-scoped counters cannot either: declared locals are
  always numbered below the hoisted temporaries, so each would be coloured after its loop's colour word. The what-if model
  on the capture gave the constraint (`i1 < color1`, `i2 > color2`, `i3 > x56_3 > color3`), which is exactly one
  variable whose second and third lifetimes become new late-numbered variables. Read the symptom as: a loop counter that
  changes register between sibling loops while everything else is opcode-identical.
- **Loop-invariant temporaries are numbered right after the declared locals, last loop first** (capture of `00139660`:
  loop 3's colour word and text origin are v44/v46, loop 2's v47/v49, loop 1's v50/v52), not in codegen order.
- **A constant hoisted from two sibling loops stays hoisted only for a third user** (`00137580`: `49.0f` / `73.0f` are
  loaded in both card-loop preheaders but the card loops rematerialise them; only the list loop reads `f21`/`f20`).
  Plain source plus `opt_loop_invariants on` does this by itself: one temporary per constant, propagated back where a
  single definition reaches, kept where two do.
- **A by-value pair travels in the register** (`ld a0,slot(sp)` at every caller, `sd a0,home(sp)` in the callee); it is
  never a pointer parameter. The pair's members are read from the home slot. *Corrected in batch 4:* the re-reads of
  `y` after calls in `00136a10`, `00138EE0` and `001392D0` do **not** mean the original took the pair's address. They
  fall out of `position.y` written at each use; the `const CampPair* origin = &position;` reads are gone from all three.
- **Position-first for `FUN_00137580` and `FUN_00136a10`** as for the rest of the family (`sd a0` before `mov.s f12`).
- `FUN_003b2f90` now has its one declaration in `include/fr_font_internal.h` (definition's signature, `u8* text`);
  the private copies in `frTagTable.c` and `_h_camp_comu.c` are gone (1,020 rows of the nine including units
  status-identical).

Residual of `00136a10`: closed in batch 4. The analysis that stood here (a declared colour local that copy propagation
turned into a late temporary) was a consequence of the named `y` / `rowY` / `font` locals, not a property of the
colour; see batch 4.

## Gates (merge `b37becfab` of p3fes-complete `5ea469914`)

Full verify against `merged427.json`: only `00139660` (MATCH, **+1,888 B**) and the `00136a10` draft tuple change
(10,043 MATCH, 4,001 NONMATCHING, 2 STUB, the known CRI size mismatch); `00137580` (+2,912 B) was already taken into
the/427 baseline. plausibility (callcast, unions) 0, name_audit and name_dupes pass, reloc 0 wrong targets
(44,499 calls), literals 0 mismatches / 0 unresolved (3,239), defuse 0, protos_lint 346 (= baseline), configure +
ninja both checksums OK, link_report 247 units, 9,168 from C, 26 demotions.

## Batch 4: write the expression at each use (`_h_camp_comu.c`)

| Address | Result |
|---|---|
| `0013d1a0` | **MATCH 5,480 B** (guarded, nd 2712). Equipment list page, primary member. |
| `0013e710` | **MATCH 5,508 B** (guarded, nd 2714). Equipment list page, alternate member. |
| `0013fca0` | **MATCH 2,604 B** (guarded, nd 1159). Equipment preview of the selected entry. |
| `00136a10` | **MATCH 2,288 B** (guarded, nd 60). Carousel row; keeps its function-scoped `opt_loop_invariants on` (nd 201 without). |
| `00138EE0`, `001392D0` | Still MATCH, now without the `origin` pointer reads (plain `position.x` / `position.y`). |
| `001355c0` | Typed guarded draft, **NONMATCHING nd 113, 1020 of 1020 instructions, 8 edits** (asm only before; 4,080 B). Social-link screen update. One residual, below. |
| `0014c290` and three unused inlines | Pun cleanup, status-identical: `FUN_00140e30(item->position, ...)` instead of `*(CampPair*)&item->x`; `campPackedX` / `campPackedY` / `campPackPosition` had no caller and are deleted. |

**The lever: no named local for a value retail recomputes.** All four closes are the same change. The drafts held a
row value in a local (`offset = row * 26`, `rowIconY`, `rowDigitY`, `originY`, `y`, `rowY`, `nameY`, `pipY`, `font`)
and used the local everywhere. Retail does something a named local cannot do: it keeps the value in a register for some
uses and **recomputes it from scratch at one site**, namely where it saves a larger expression for later uses.

- List pages: `row * 26` lives in `s3` for the frame, the name, the icon and the hundreds/tens digits, but the ones
  digit of the first value recomputes it (`sll/addu` x5 + `mtc1` at `0013ee8c`, `0013f75c`, `0013d900`, `0013e1d0`)
  and saves `(digitsY + (f32)(row * 26)) - 3.0f` in `f31` for the three digits of the second value. `s3` is then reused
  for the second value.
- Preview: `position.y` is reloaded from the home slot at `001400f8`, where the digit line is saved.
- Carousel row: `y` is re-read from the home slot at six sites.

Written with the full expression at every use (`(digitsY + (f32)(row * 26)) - 3.0f`, `iconY + (f32)(row * 26)`,
`34.0f + position.y`), b210's own common-subexpression pass reproduces every one of these: which uses share a
temporary, which temporary is saved across calls, and which site recomputes. A named local is forwarded into every
later use, so the recompute can never appear; the earlier notes on these functions (a "steering" `(row * 13) << 1`
spelling, an address-taken pair, a colour local numbered too late) were all symptoms of that.

How to recognise it: a subexpression that is cheap (`row * K`, a member load) is recomputed at exactly the site where
a larger expression containing it first goes into a callee-saved register, while earlier uses read a register. Delete
the locals for that value and for the larger expression and write both out.

Two related results from `001355c0`, same cause:

- **Index-first `addu` on a hoisted row** (`addu a0,a0,a1` at `00136114` for `sCampLinkBustupIds[link][i]`): every
  spelling with a `link` local gives base first once `opt_loop_invariants on` hoists the row. Writing
  `sCampLinkBustupIds[work->linkIds[work->selected + work->firstVisible]][i]` in the loop, with the same full expression
  in the tests around it, gives retail's order and still hoists the whole row address.
- **Reversed member loads** (`lw 0x8; lw 0x4; addu d,v0,v1` for `work->selected + work->firstVisible`): the sum is the
  defining use of a temporary that a later expression reuses. At the cur site that is the full expression in the tests
  plus `current = work->selected + work->firstVisible;`. At the archive site it is
  `link = work->linkIds[sum]; if (work->linkIds[sum] != 0 && work->linkIds[sum] != 0x1d)`: the tests repeat the
  expression although `link` holds it (the calls after them need the local, they survive two calls). Two explicit
  `first` / `selected` locals reproduce the order only while another site also assigns them, which is why the earlier
  draft needed them at both sites.

Other facts measured while looking for the residual (all on reduced units compiled with the unit's command line,
`build/batch_mini.py`):

- The IR-level pass forwards a member load into later reads across loops, into loop bodies, through a block-local or
  function-scope copy of the base pointer, through an inline's pointer or by-value parameters and through single-use
  pointer locals. Only a call or a store to an address-taken object ends it. A local whose address reaches only an
  inlined callee stays in a register and does not end it.
- The read inside `x->f--`, `x->f -= 1` and `x->f = x->f - 1` is never taken from an earlier read by that pass; the
  backend merges it with a load in the same extended block.
- The backend loop-invariant step (snapshot `after_loop_invariants`) moves `la` out of loops; row arithmetic is moved
  by the IR-level pass, which is what `#pragma opt_loop_invariants on` switches.
- `static inline` bodies that end their loops with `break` and assign the result in both arms were not expanded in the
  reduced unit (a `jal` remained); the same body with early `return`s was.

Residual of `001355c0` (8 edits, one instruction): in the L1 handler of case 11 retail reads `work->selected` again for
the `== 1` test (`lw a0,0x4(s1)` at `00136184`) and reuses that load for the decrement in the last arm
(`addiu v0,a0,-1`), while the `== 0` test in between uses the value loaded for `current` 70 instructions earlier (`v0`).
There is no call or store between the two reads. Here the first test is forwarded from the earlier read, so the load
moves to the last arm. Measured without effect: field or local at either test, a `cursor` local for the handler, a
one- and two-case `switch`, the handler or the whole step as an inline (pointer or value parameters), non-compound
decrements, a second base-pointer local, `u32` / `s64` locals, the count loops as an inline. `flag = 0` before the pad
tests gives retail's read but adds the store. `optimization_level 1` or `opt_common_subs off` give the read and lose
the reuse. What would settle it: whatever makes the first test's read a new definition while the middle test still
reads the old one.

## Gates (merge `7132187cf` of p3fes-complete `f1bca3f9a`)

Full verify against `merged434.json`: the only differing row is the `001355c0` draft tuple (nd 114 -> 113); the four
MATCHes above (**+15,880 B**) were already taken into the baseline. 10,071 MATCH, 3,973 NONMATCHING, 2 STUB,
the known CRI size mismatch. plausibility (callcast, unions) 0, name_audit and name_dupes pass, reloc 0 wrong targets,
literals 0 mismatches / 0 unresolved, defuse 0, protos_lint 343, configure + ninja both checksums OK, link_report 247
units, 9,196 from C, 26 demotions. The pun cleanup after it leaves all 281 rows of the Camp unit identical.

## Batch 5: the status-page group (`_h_camp_status.c`)

| Address | Result |
|---|---|
| `00124370` `h_campStatusDrawStatusTransition` | **MATCH 1,972 B** (guarded draft, nd 1365). Rewritten on the `sliding` / `header` / `levelPanel` pair locals of its matched sibling `FUN_00125740`. No pragma; the old `opt_dead_assignments off` bracket is gone. |
| `00124fd0` | **MATCH 1,900 B** (asm only). Persona name line and the ring effect (ring, glow, two sparks). No pragma. |
| `00125d70` | **MATCH 2,412 B** (asm only). Update of the `H_PcStatusParts00` task; new `CampPcStatusPartsWork` (0xc bytes). Function-scoped `opt_lifetimes on` (nd 115 without). |
| `001269a0` `h_campStatusUpdatePartsTask` | **MATCH 2,564 B** (asm only). Status page task; the child task comes from a `static inline` creator. No pragma; the stale `opt_common_subs off` / `opt_lifetimes on` bracket around the `INCLUDE_ASM` is gone. |

Two preparation commits outside the two batch files, both:

- `1d18c4057`: **`h_campNoopRootDrawCallback(f32 x, f32 y, f32 depth, s16 cutoff, s32 scale)`**, floats first (was
  `(s16 cutoff, f32 x, f32 y, s32 scale, f32 depth)`). Prototype in `include/Camp/h_camp.h`, definition in `h_camp.c`,
  arguments reordered at the four call sites (`h_camp.c`, `_h_camp_system.c` x2, `_h_camp_comu.c`). Camp unit
  status-identical except `FUN_00160800` nd 1318 -> 1294; the eight other includers of the header are row-identical.
- `11f7e02fe`: `CampStatusPartsWork.partsTask` at 0x24 (was `reserved20[1]`), layout-identical.

New levers and facts:

- **An empty function's parameter order is fixed by its callers' argument evaluation, not by its registers.** On EE the
  integer and float argument registers are assigned independently, so any interleaving of `(cutoff, scale)` with
  `(x, y, depth)` gives the same `a0`/`a1`/`f12`/`f13`/`f14`. b210 evaluates arguments in parameter order. Retail
  `00125fa8` materialises `y` and `depth` before the cutoff ternary and copies `x` afterwards; `00125e50` emits
  `mov.s f13,f12` before `daddu a0`. With the cutoff declared first, the ternary is always evaluated first; no local,
  block or pragma form changes that (all measured, nd 59). The workarounds in the other callers (`origin` / `depth`
  block locals, `opt_propagation off`) were compensating for the wrong order. Read the symptom as: the constant float
  arguments of a call are set up before a branchy integer argument that the prototype lists first.
- **A float literal whose low 16 bits are not zero is materialised through an integer.** `415.0f`, `561.0f`, `449.0f`
  and `3096.0f` compile to `addiu v0,zero,N; mtc1; cvt.s.w`, exactly like `(f32)N`. So a `cvt.s.w` of a constant in
  retail is not evidence of an integer in the source.
- **`x += c` puts the variable first, `x = c + x` is rewritten to the same thing.** For the sparks' scale retail has
  `add.s f23,f1,f0` (converted expression, then the constant): `scale = (f32)(...); scale += 3096.0f;`. Any single
  expression (`e + c`, `c + e`, explicit conversions) gave the other order. For `256.0f + x` retail has the constant
  first and reuses the sum three times: written out at each use (the batch 4 lever), with no update of `x`.
- **A `void*` parameter copied into a typed local moves the prologue copy.** `DatPersonaWork* work = persona;` put the
  `daddu s3,a1` after the first float load (nd 12); reading through a cast of the parameter keeps it in the prologue.
  The prototype (`void* persona`) is declared twice outside the batch, so the cast is the form used.
- **Two bars, two sets of locals.** HP: ratio `a0`, offset `v1`. SP: ratio `v1`, offset `a0`. One shared pair cannot do
  both; `hpRatio`, `hpOffset` and `spOffset`, `spRatio` declared in that order can (nd 8 -> 0).
- **Where the sign extension sits tells the type.** `fade` of the entrance mode is `s32` assigned from an `s16` step
  (three `dsll32`/`dsra32` pairs around one subtraction); the cutoff of the two fade modes is `s16` (one pair at the
  assignment); the sprite scale is `s32` (none). In `001269a0` the fade passed to `h_campStatusDrawPanelFrame` is an
  `s32` local assigned through an `(s16)` cast (`daddu a2,s0` at the call, not an extension).
- **`opt_lifetimes on` for one local with a different register per branch** (`00125d70`: sprite `s3` / `s0` / `s2`,
  cutoff `s0` / `s3` / `s0` over the three modes), together with the declaration order `work, parent, elapsed, sprite,
  scale, fade, cutoff, step`.
- **Retail quirks kept as they are, each with a comment at the line:** the level-digit and ailment fades of `00124370`
  subtract from the previous `fade` instead of `phase` (`addiu a0,s1,-4` at `0012468c`, `addiu v1,s1,-0x10` at
  `00124ab0`); the slide offset is computed for three windows where nothing reads it; the backdrop wrap of state 5 in
  `001269a0` is `-1064.0f` where the other six copies have `-1104.0f` (`00127088`); the footer fade of the entrance
  mode is `255 - (elapsed - 10)` with no scaling.
- The unit had no prototype in scope for `func_00173220`; it now comes from `Battle/btlEffect.h`, where its only
  declaration lives (protos_lint stays at baseline).

## Gates (merge `ffa74e52e` of p3fes-complete `932f52d05`)

Full verify against `merged437.json`: the only differing row is `001269a0` (MATCH, **+2,564 B**); the other three
MATCHes of this batch (**+6,284 B**) and the prototype commit were already taken into the baseline. 10,083
MATCH, 3,961 NONMATCHING, 2 STUB, the known CRI size mismatch. plausibility (callcast, unions) 0, name_audit and
name_dupes pass, reloc 0 wrong targets, literals 0 mismatches / 0 unresolved (3,322), defuse 0, protos_lint 340 (=
baseline), configure + ninja both checksums OK, link_report 247 units, 9,205 from C, 29 demotions (the three new ones
are's, outside this batch).

## Batch 6: the item-screen record callback (`_h_camp_comu.c`)

| Address | Result |
|---|---|
| `00145520` | **MATCH 4,584 B** (asm only). Draw callback of the item screen's records, a sibling of `h_campDrawListEntry` and `h_campDrawSocialEntry`. No pragma; the stale `opt_loop_invariants on` / `opt_propagation off` bracket around the `INCLUDE_ASM` is gone. `CampItemInfo` and the `sCampSelectedConsumable` declaration moved up in front of it. |

What it took, all of it already in the lever list:

- **No pointer local for the party slot.** Retail keeps `&work->partyIds[n]` in `s0` (`addu v0,v0,s2; addiu s0,v0,0xC`,
  index first) and reads the id through it after the calls. A `s32* slot = &work->partyIds[n]` local gives the base-first
  sum; `work->partyIds[(row - 31) / 10]` written at each use gives retail's, and the compiler keeps the address itself.
- **Twin blocks, separate locals, opposite declaration order.** HP: value `s2`, hundreds flag `s1`. SP: value `s1`, flag
  `s2`. `hpValue, hpHundreds, spHundreds, spValue, level`. The level digits need their own local as well (`s1`); with
  it the function matches without `opt_lifetimes on` (nd 6 when the level reuses the HP local).
- `highlighted` declared before `persona` (persona `s0`, flag `s1`).
- The item list pair is copied field by field into a stack local before the call (`lwc1`/`swc1` x2, then `ld a0`), so
  it is a `CampPair position` local, not `entry->position` passed directly (that gives `ldr`/`ldl`).
- Narrowing casts where retail narrows: `(u16)consumable->effectId` (`lhu`), `(u8)datPersonaGetTotalStat(...)`.
- Kept as retail has it: the level row indexes the party with `(row - 32) / 10` like the SP row (`00145dac`), and the
  digit draws pass `0x27` as the cutoff and the record's alpha as the loss.

Two stale residual comments on matched functions (`W389` in the status file, `W414` in front of
`h_campDrawListEntry`) are removed.

## Gates (same merge `ffa74e52e` of p3fes-complete `932f52d05`)

Full verify against `merged437.json`: `001269a0` and `00145520` differ (MATCH, **+7,148 B**). 10,084 MATCH, 3,960
NONMATCHING, 2 STUB, the known CRI size mismatch. plausibility (callcast, unions) 0, name_audit and name_dupes pass,
reloc 0 wrong targets, literals 0 mismatches / 0 unresolved, defuse 0, protos_lint 340 (= baseline), configure + ninja
both checksums OK, link_report 247 units, 9,206 from C, 29 demotions ('s, none in Camp);
`link_report --explain src/Camp/h_camp.c`: nothing to explain.

## State of the batch

`_h_camp_status.c`: every function is MATCH. `_h_camp_comu.c`: one function is left, `001355c0` (4,080 B, nd 113, 1020
of 1020 instructions, 8 edits, one residual described under batch 4). Batch total over the six batches: 17 functions
turned into MATCH, 55,876 B.

# Batch an earlier batch (battle, model and field units)

Batch file the batch list: 40 functions, 73,360 B, in `datCalc.c`, `btlTarget.c`, `btlUnit.c`, `btlCamera.c`,
`mdlFile.c`, `k_fldrc.c`, `btlMain.c`, `btlBossElizabeth.c`. continued after merging p3fes-complete.

Tools for standalone units (the Camp harnesses compile the `h_camp.c` unity unit and do not apply here):

- `build/batch_unit.py`: `read` / `write` (keeps the file's line endings), `score(unit, text, names)`, `show`,
  `shape`, `streams`, `retail(addr)`, `span(text, name)`, `dump_retail(name)`. Addresses come from the per-unit
  reports `build/batch-<unit>-0.json` (`python tools/verify.py <unit> --json ...`).
- `build/batch_fn.py UNIT NAME BODY.c [pragmas|-] [show N | shape N]`: replaces the function's `INCLUDE_ASM` line by
  a candidate body and scores it.
- `build/batch-status.py [tag]`: the batch table from the per-unit reports.

## Batch 1

| Address | Result |
|---|---|
| `0031e310` `mdlFileSelectCacheSlot` (`mdlFile.c`) | **MATCH 264 B** (guarded, nd 7). One `u16` counter for both loops plus `opt_lifetimes on` next to the existing `opt_loop_invariants on` (the Camp batch 3 lever: a counter that changes register between sibling loops). The two-counter form stays at nd 7 under all 24 declaration orders. |
| `0029d1f0` `btlMainInitStateCondition` (`btlMain.c`) | **MATCH 1,252 B** (asm only). After-battle condition update. Function-scoped `opt_lifetimes on` (nd 70 without). |

What `0029d1f0` needed, as type evidence read off the masks:

- **`daddiu reg,zero,N` is a constant stored to a `u16` local, `addiu` to an `s32` local** (`next` and `odds` are `u16`,
  `message` and `cue` are `s32`).
- **A `u16` local is masked when it is written and again when it is read in an expression; an `s32` local that was
  assigned from a `u16` is masked once, at the assignment.** That separates the condition of the first loop (`u16`,
  re-masked at every compare) from the one of the second loop (`s32 condition = next;`, switched on and compared
  without a mask, while `next` is masked in `next != condition`). The inner switch result goes through a `u16 rate`
  (`daddiu` constants) into an `s32 chance` (one `andi`, then `blez` / `slt` directly).
- The six-entry jump table needs the empty `case PHYSICAL_CONDITION_SICK:`.
- `datCalcRand` returns `u32`; retail compares signed (`slti`, `slt`), so the calls are cast to `s32`.
- `btlVoice002e2be0` / `func_002db740` take `s32`; retail narrows the `s32` locals at the call (`andi a1,s7,0xFFFF`):
  `(u16)cue`, `(u16)message`.
- Both party loops read `id = unit->datUnit->id; pcId = id;` (the first loop's copy survives as `daddu s4,v0`).
- Colouring: a second pc id local for the second loop (`memberId`), found by scanning its declaration position; a
  separate unit cursor did not help.
- `FUN_002bc7e0` and `func_002db740` are declared in `Battle/btlCalls.h`, which `btlMain.c` cannot include (it
  redeclares `btlMainCreateUnitTintPacket`, `FUN_00284200`, `FUN_002b8d60` with other parameter lists). The two
  prototypes are repeated in front of the function with that note; a job for the prototype batch.

Not started, with what I found while looking:

- `0029b760` `btlMainUpdateStateUnitCreate` (1,760 B): readable from m2c, but about twenty of its callees have no
  prototype in scope in `btlMain.c` (`func_002d3e00`, `btlUnit0027f7c0`, `func_00280870`, `func_00287490`,
  `func_002dd960`, `func_002dd8e0`, `btlUnit00284d80`, `func_00302380`, `func_002bfc70`, ...), so it is a prototype
  job first. The float passed to `btlUnitCreateMovePacket` is a gp-relative literal (`-0x7F78(gp)`).
- `00305970` (`datCalc.c`, nd 9): the two residual hunks are the `(table + 0x18) + offset` byte read and one `mul.s`
  operand order; the body is built on `datCalcAddOffsetFirst` and an assignment inside a condition, so a clean match
  needs the whole skill-table access rewritten, not a local fix.
- `002b0280` (`btlCamera.c`, nd 62, register-only): fourteen named float locals; the Camp batch 4 lever (write the
  expression at each use, let the compiler form the temporaries) has not been tried on it and is the first thing to try.

## Gates (merge `db930647b` of p3fes-complete `acd1fff70`)

Full verify against `merged438.json`: `0031e310` and `0029d1f0` differ (MATCH, **+1,516 B**). 10,092 MATCH, 3,952
NONMATCHING, 2 STUB, the known CRI size mismatch. plausibility (callcast, unions) 0, name_audit and name_dupes pass,
reloc 0, literals 0, defuse 0, protos_lint 339 (= baseline), configure + ninja both checksums OK, link_report 248
units, 9,217 from C, 26 demotions; `link_report --explain src/Battle/btlMain.c`: nothing to explain.

## Batch 2 (an earlier batch)

| Address | Result |
|---|---|
| `002b0280` (`btlCamera.c`) | **MATCH 3,488 B** (recorded floor: nd 62, register-only, "700 random declaration orders"). No pragma. |
| `002facc0` (`btlBossElizabeth.c`) | **MATCH 2,500 B** (guarded, nd 650). No pragma. |
| `002f9c10` (`btlBossElizabeth.c`) | **MATCH 1,584 B** (guarded, nd 964). No pragma. |

`002b0280`, in the order the pieces fell:

1. **Read the registers as variables first.** A table of every definition of a callee-saved float register in retail
   against ours showed that retail's nine registers each hold a fixed *group* of values (f20 targetTop / baseY / speed,
   f21 distance / baseZ, f22 forwardDot / viewRadius, f26 limit, f27 side / reach, f28 liftedY / angleScale, ...), and
   that the draft had merged other pairs into one local (`geometry` held targetTop and the side dot, `distance` the
   normalize length and the reach). With wrongly merged locals no declaration order can match, which is why the
   random search failed.
2. **The limit is the second parameter.** Retail's prologue saves `a0`, then `f12`, then `a1`, `a2`
   (`mov.s f26,f12` at `002b02c4`): `(BtlCamera* camera, float angleLimit, long reverse, long preserveSide)`. The local
   copy `angleLimit = suppliedLimit;` gave the move two instructions late. The one caller in the unit is updated;
   `btlVoice.c` / `btlFormation.c` keep their own (different) local declarations.
3. **Retail's values, one local each.** `baseY = center.y;` and `liftedY = heightBonus + baseY;` are two values (retail
   loads `center.y` into `f20` and adds into `f28`); the scaled limit is a new value (`limit = 0.017453292f *
   angleLimit`, constant first: `x = c * x` would be rewritten to variable-first); the final speed needs
   `scale *= 0.85f; speed = scale;` (`mul.s f20,f1,f0`; `scale * 0.85f` and `0.85f * scale` both put the literal
   first, the extern the draft used did not).
4. **The declaration order from the colouring model, not from a search.** `build/batch-capture.py` (generic capture
   for standalone units) plus `build/batch-whatif.py` (either register class): the model reproduced the captured
   float colours with 0 mismatches and found an order for the nineteen float locals in 151 steps; the first compile
   with it was nd 2 (the `mul.s` above), then 0.
5. The eight gp-relative floats are literals (`0.35f`, `0.3f`, `0.05f`, `0.017453292f`, `1.15f`, `0.6f`, `0.85f`,
   and `gBtlCameraFovDefault` is `1.2f`); `link_report --explain src/Battle/btlCamera.c`: nothing to explain.

The method for any register-only residual: tabulate retail's definitions per callee-saved register, group the values,
make one local per value, capture, give the model the target register of every vreg, compile the order it returns.

`002facc0` / `002f9c10` (boss encounter dispatchers):

- **Arms that jump to the function's last `return 0` are `break;` arms.** In `002facc0` the three encounters 0x1a9,
  0x1aa and 0x1ab are three separate arms, each expanding the inline once and then `break`ing (16 expansions in
  retail, 14 with the merged `case 0x1a9: case 0x1aa: case 0x1ab:` arm; the expansions cannot be merged by the
  compiler because each has its own stack temporary). The same shape closes the `return 0` arms of `002f9c10`.
- **A one-case switch for every id test** (`beq x; nop; b skip`, an earlier batch's lever), and **the unit is read inside each
  arm** after the flag test (`lw a0,0x30(a0)` per arm), as a block-local `BtlUnit* unit = action->unit;`.
- **b210 emits the compares of a small sparse switch in the reverse of the source order of the labels**: retail's
  `0x118, 0x117, 0x116, 0x10d` is `case 0x10d: ... case 0x116: case 0x117: case 0x118:` in source, and its
  `0x102, 0x101` is `case 0x101: case 0x102:`. An instruction-level diff that masks immediates hides this; the unit
  report showed MISMATCH nd 4 (the harness filter now only masks fields that are still zero in the object).
- The three persona arms test the boss id twice (flags in the first switch, `btlUnitInitPersona` in a second one).
- A register that retail keeps free tells an argument: in the 0x1ac arm the unit is in `a1` because `a0` still holds
  the action for the call: `btlOrderAddAction(action)` (0029a2c0), declared in `Battle/btlOrder.h`; the unit's local
  `extern void func_0029a2c0(void);` was hiding the parameter.

## Gates (merge `2d08a7823` of p3fes-complete `e18abd25c`)

Full verify against `merged441.json`: `002b0280`, `002facc0`, `002f9c10` differ (MATCH, **+7,572 B**). 10,106 MATCH,
3,938 NONMATCHING, 2 STUB, the known CRI size mismatch. plausibility (callcast, unions) 0, name_audit and name_dupes
pass, reloc 0, literals 0, defuse 0, protos_lint 339 (= baseline), configure + ninja both checksums OK, link_report
248 units, 9,231 from C, 26 demotions.

Batch an earlier batch so far: 5 functions, 9,088 B. Left: 35 functions. What I know about the next ones:

- `002fa510` (1,344 B, asm only) and `002fb860` (2,992 B, asm only) are siblings of the two dispatchers above (same
  flag test, block-local unit, id switches); `002fa510` registers pairs of callbacks through `func_002e4220` after
  `func_002e4250` checks.
- `0029b760` waits for the prototype split (`Battle/btlCallsCommon.h`).
- `00305970` and the other `datCalc.c` drafts need the skill-table access rewritten first.

## Batch 3 (an earlier batch)

| Address | Result |
|---|---|
| `002fb860` (`btlBossElizabeth.c`) | **MATCH 2,992 B** (asm only; an older draft was recorded at 2980/2992 B). No pragma. |
| `002fa510` (`btlBossElizabeth.c`) | **MATCH 1,344 B** (asm only, nd 871 recorded). No pragma. The unit is 45/45 MATCH. |
| `0029b760` `btlMainUpdateStateUnitCreate` (`btlMain.c`) | typed guarded draft, nd 344 = three instructions, one cause (below). |

`002fb860` (the animation a boss unit plays for a unit animation id):

- **Every arm is an inline function with early returns.** Retail's arms end on their own jump to the shared exit, and
  inside an arm every `-1` / table read / constant jumps to the arm's end first: the shape of an expanded function whose
  `return`s all go to one label. Encounter 0x1a5 cannot be written as one `result` chain at all (it returns `0xf` from
  inside a switch on the id and falls out of the switch otherwise), and it expands `func_002ec590` (btlVoice.c) twice,
  re-using the encounter id and `gBtl` loaded at the function's entry. One `static inline s16
  btlBoss<enc>GetAnimation(BtlUnit* unit, u16 id)` per encounter and a dispatcher of `return` arms was nd 0 on the first
  compile. The `u16 id` parameter of the inlines gives retail's `andi id,0xFFFF` at every use while the dispatcher's
  `s32 id` arrives unextended.
- **if or switch per id test is readable from the branch**: `beq id; nop; b default` is `switch (unit->charId) { case
  X: return table[id]; } return -1;`, `beq id,+5; li -1; b end` is `if (unit->charId != X) return -1;` (0x1a3, 0x1ad,
  0x1a5). The arms appear in retail in source order (0x1a0, 0x1a2, 0x1a1, 0x1a3 ... 0x1ac, 0x1ad, 0x1a9 ...), label
  compares in reverse source order as before.
- The 28 tables are `const u8 [26]` (the same 26 unit animation ids as `DAT_00693290`), lying in the scenes' read-only
  data and read only here.
- **A caller's view of a callee, read from two uses.** `FUN_00301750` (datCalc.c, returns s8) is tested raw at
  `002fbfcc` (`jal; bnez v0`) and narrowed by the caller at `002fbf94` (`dsll32/dsra32 24; blez`). With the s8
  prototype both uses are extended (two extra instructions), with the unit's old `u8 (int, u32)` view the raw one is
  masked. This file does not include the header that carries the s8 prototype, so its own declaration now reads
  `s32 FUN_00301750(DatUnit* unit, u32 buffIndex);` with the evidence, and `(s8)FUN_00301750(...) > 0` at the narrowed
  use (the `(int)` pointer cast at its other call went with it).

`002fa510` (registers a boss encounter's voice scene):

- Same arm shape as `002f9c10`; `phase` is tested three ways (`== 1`, `== 0`, `!= 0`), each as written.
- Encounter 0x1a8 stores the action in the next free boss slot: retail reads the count once (`lhu` at `002fa854`),
  stores, and writes count + 1 through a re-read `gBtl`. `gBtl->bossSlots[gBtl->bossSlots[3].count++].object = action`
  stores the incremented count first; a block-local `u16 count` read once is nd 0.
- Prototype work this needed, all status-identical: `func_002e4220` / `func_002e4250` in `Battle/btlVoice.h` with
  **typed callbacks** (`void (*)(BtlAction*)`, `u32 (*)(BtlAction*)`, `BtlAction*`), the three `Battle` fields they
  fill typed the same way, every registration in `btlVoice.c` without its `(u32)` casts or K&R alias, the nineteen
  scene callbacks plus `BtlVoiceBossForm` / `D_0069A1D0` declared in the header (`btlBoss.c` lost 22 dead local
  externs, one of which contradicted its definition). `btlVoice.c` 220 rows and `btlBoss.c` 9 rows identical.

`0029b760` `btlMainUpdateStateUnitCreate` (1,760 B):

- Settled: `opt_lifetimes on` (the unit cursor and the side counter take a register per loop; 70 edits without it);
  `list = &gBtl->unitLists[genus];` before each per-side walk gives retail's base-first sum (`sll; lw gBtl; addu` in
  that order needs the index scaled before the base is read); `gBtl->partyCount > 1` gives `slti $at` where `>= 2` gives
  `slti $v0`; `hasAttack` declared before `hasGuard`.
- **Not settled, by ruling:** retail does not mask the result of `datCalcCountEquipmentWithEffect` at its three calls
  here (`jal; bnez v0` at `0029bc58`, `0029bca8`, `0029bcf8`) although the definition returns u16 (measured: a u32
  definition loses its own MATCH, `daddu v0,s2` becomes `andi`). So retail compiled `btlMain.c` without that prototype.
  With an int-returning view the body is nd 0 (439/439, measured); `btlMain.c` includes `datCalc.h`, so the view is not
  available and the draft stays guarded with its three extra `andi`.
- Prototype work, status-identical: `FUN_002d1a70` in `btlTarget.h`, `btlUnit00284d80` in `btlUnit.h`,
  `u32 bpRoot001fec30(void) { return func_0021bb50; }` (its caller tests the result at `0029b798`; `func_0021bb50`
  is u32 too), `void func_002bfc70(s32 mode)` forwarding its argument (`a0 = 0` at `0029bdec`),
  `BtlEncountTable.rewardId / rewardCount` at +4 / +6.

## Gates (merge `c285dc664` of p3fes-complete `c2f52175a`)

Full verify against `merged445.json`: `002fa510` and `002fb860` differ (MATCH, **+4,336 B**). 10,114 MATCH, 3,930
NONMATCHING, 2 STUB, the known CRI size mismatch. plausibility (callcast, unions, puns) 0, name_audit and name_dupes
pass, reloc 0, literals 0, defuse 0, protos_lint 338 (baseline), configure + ninja both checksums OK, link_report
249 units, 9,239 from C, 26 demotions. `link_report --explain src/Battle/btlBossElizabeth.c`: nothing to explain.

Batch an earlier batch so far: 7 functions, 13,424 B. Left: 33 (one of them the `0029b760` draft).

## Batch 4 (an earlier batch)

| Address | Result |
|---|---|
| `00309490` (`datCalc.c`) | **MATCH 4,784 B** (nd 3146, recorded as register colouring with 195 orders tried). No pragma. |
| `0030a740` (`datCalc.c`) | **MATCH 1,984 B** (nd 986). No pragma. |
| `00305970` (`datCalc.c`) | **MATCH 1,708 B** (nd 9). `opt_loop_invariants on` only. |
| `003083f0` (`datCalc.c`) | **MATCH 712 B** (guarded, nd 501). No pragma. |
| `002835e0`, `00283750`, `002838d0` (`btlUnit.c`) | **MATCH 356 + 376 + 412 B** (an earlier batch's three guarded drafts). |
| `00284040` `btlCommandGetPlacementCategory` (`btlUnit.c`) | **MATCH 300 B** (guarded, nd 130). |
| `0030af00` (`datCalc.c`) | typed guarded draft, nd 390 -> 232, four extra instructions, one cause. |

The skill table (`gBtlSkillTable[(u16)skillId].member` at every use; no `offset` / `record` / `mode` / `accuracy` locals,
no `datCalcAddOffsetFirst`, no `(&table->member)[offset]`):

- **Retail's `lw base; addiu t,base,OFF; addu t,t,index; lbu v,0(t)` is the CSE of a member address that is written
  out twice**: `type == 1 || type == 3` (`00305970`), accuracy `== 0` and `>= 100` (`00309490`), critical rate `== 0`
  and `== 100` (`0030a740`), `flags & 0x200` and `flags & 1` (`00284040`). A local for the value or for the record
  gives `addu t,index,base; lbu v,OFF(t)`. The compiler keeps `index * sizeof` in a saved register by itself and
  re-reads the global after calls.
- **`(u16)x` and `x & 0xffff` are different expressions to the CSE, in one direction**: a `& 0xffff` after a `(u16)` of
  the same value is shared with it, a `(u16)` after a `& 0xffff` is not. Retail's `FUN_003082f0` range check is the
  asserts' own spelling (`(s32)(skillId & 0xffff) < 0x1d0`) next to `index = (u16)skillId`: standalone it is one
  `andi`; expanded into `0030a740` the check takes the caller's assert value (`s0`) while the index is computed again
  (`andi a0,s2`). 86 register edits were this one line.
- **`FUN_003082f0` returns s16.** Its result reaches `element` with no extension in `0030a740` (`lh s1` at `0030a8a0`),
  and every caller in the other units already narrows it with a cast. Header changed; btlAction, btlAICommand,
  btlAIScript, btlEffect, btlVoice, btlUnit, g_data_2, bpc_main, bsa_main, datScript are row-identical.
- **An inline with by-value parameters shows as "argument first, offset again".** In `003083f0` retail calls
  `datCalcGetMaxHp` first, then computes the record offset again although the caller's copy sits in `s0`: the cost
  formula is `static inline u32 datCalcSkillRateCost(s32 amount, u16 skillId)`. The division is signed (`div`), from the
  `s32 amount`; `cost = amount * rate / 100; cost += base;` gives `addu quot,base` where the one-expression form gives
  `addu base,quot`.
- **`if (c) return A; return B;` joins its two returns** (the first jumps to the second's jump, `b .+3`). Retail's
  direct jump to the exit at `0030954c` is a switch on the test: `switch (datCalcChkBadStatus(target, 8)) { case 0:
  break; default: return 1; } return 4;`. Found with a twelve-function micro file (`build/batch-mini-ret*.c`,
  `batch_mini.py`), not on the 1,196-instruction function.
- **`daddiu r,zero,1` in an expanded u8 function** (`0030ae04`): `FUN_00308f80` with a `u32 weaponType` local between
  the call and the table read. The same function with the read in the return expression expands to `addiu`. Its old
  body called a zero-argument K&R alias of `datCalcGetHeldWeaponType` and read the table through
  `((u8*)&gp0xffff9d08)[...]`; the table is `u8 gp0xffff9d08[8]` (03 03 03 03 03 03 01 01).
- Switch labels in reverse of retail's compares again (`0x200, 0x400, 0x100, 2, 4`; `0x20, 0x40, 2, 0x200`);
  `base += 50` where retail adds to a register it has just zeroed; `rate > 99` for `slti $at`; the two float locals
  swapped (`defenseRate` before `attackRate`); the six gp-relative floats of `00309490` are literals.

`btlUnit.c`, the animation id (an earlier batch's "cross-unit u16 / f32 conflict"):

- **The id is a u16 from the helpers down to `func_002fb860`.** Retail passes the incoming register on unextended
  (`jal` at `0028362c` with `a1` untouched) and masks where it indexes. With `s32 id` in `func_00283510` /
  `func_002fb860` the u16 helpers mask before the call. `func_00283510`, `func_002fb860`, `func_00283a70`,
  `func_00283750`, `func_002812d0` take `u16 id`; `func_00288da0` / `func_002fc5d0` are declared with their definitions'
  u16; `btlUnitComputePlacement`'s `tableIndex` is the `s32` of its prototype (the `andi` before `func_002812d0` is the
  conversion to its u16 parameter, which the K&R `u16` had imitated).
- **A narrow parameter passed on to a parameter of the same type is passed raw**: `btlCommandGetPlacementCategory(...,
  s16 commandId, ...)` gives retail's one sign extension for its own tests and `daddu a0,s2` for `FUN_002d6370(s16)`.

`0030af00`: the expanded `FUN_003082f0` computes the record offset again where retail adds the offset its condition
left in `a1` to the table in `a0`. With one record access in front the expansion shares the whole record address;
with three it shares only the table load (nested ifs, a switch, a record pointer in three spellings, an id local,
`& 0xffff` indexes measured).

## Gates (merge `d3a3bd21c` of p3fes-complete `2096c6b11`, base)

Full verify against `merged448.json` (which already holds this batch up to `0cbdcad68`): `00309490` and `003083f0`
MATCH (**+5,496 B**), `0030af00` nd 390 -> 232. Three rows differ that are not this batch's and come with
p3fes-complete after: `fclFacility 0040d640` MATCH -> NONMATCHING nd 2 (reported), `sfl_root 001f4a00` and
`g_data 0017ad90` drafts. 10,141 MATCH. plausibility (callcast, unions, puns) 0, name_audit and name_dupes pass,
reloc 0, literals 0, defuse 0, protos_lint 338, configure + ninja both checksums OK, link_report 249 units, 9,266 from
C, 26 demotions. `link_report --explain` on `datCalc.c` and `btlUnit.c`: nothing to explain.

Batch an earlier batch so far: 15 functions, 26,336 B. Left: 25 (two of them drafts with one named cause: `0029b760`, `0030af00`).

## Batch 5 (an earlier batch)

| Address | Result |
|---|---|
| `0031e4d0` (`mdlFile.c`) | **MATCH 1,024 B** (guarded, nd 415; its body was exact, the residual was a declaration). |
| `0031be80` (`mdlFile.c`) | **MATCH 376 B** (guarded, nd 146). No pragma. |
| `FUN_00303130` (`datCalc.c`) | stays MATCH without `datCalcAddOffsetFirst` (the integer pointer sum is deleted from the unit). |

- **Argument emission order tells whether the callee had a prototype.** For `f(reg, stackVar)` b210 emits
  `lw a1,OFF(sp); daddu a0,s0; jal` with a prototype (memory arguments first, register moves last) and
  `daddu a0,s0; lw a1,OFF(sp); jal` (source order) for an old-style or missing declaration. Measured on
  `build/batch-mini-arg.c`. `0031be80`'s last two instructions were this: `func_0031b820` is declared old-style in
  the unit, with retail's address in the comment. A later `void f;` overrides an earlier header prototype in b210,
  and `protos_lint` still counts the header's .
- **The not-found flag written on both loop exits is an inline's return value** (`mdlFileFindListedCategory`), and its
  table is a local initialised `u16 ids[10]`: the halfword copy loop (`lh/lh/sh/sh`) is the initialiser copy, where a
  struct-typed extern assigned by `=` copies with `lq/sq`. The data matches retail's rodata by content
  (`link_report --explain` clean). `ids[index]` at both uses gives the `(sp + 0x20) + index` address again.
- **A sized extern of a small-data object is gp-relative; retail's absolute `lui/addiu` is the unsized declaration**
  (`extern char DAT_007cca10[];`, "model/"). The draft had needed an alias only because the unit declared it `[1]`.
  The five `sprintf` formats are literals now.
- Not closed, measured: `0031f870` / `0031f9d0` (the two blend functions). `mdlSampleTrackScalar` can be written as a
  function that calls `mdlFindTrackKeyIndex` (callee-scoped auto_inline, standalone still nd 0), but b210 does not
  auto-inline it into the blend functions, and an explicit `inline` drops its out-of-line copy (its address is only
  taken from a data table that is still retail's bytes) and still folds the returned pointer into gp-relative stores
  (the same nd 90 / 142 as the hand-expanded drafts). Retail keeps `&sample` in `v0` and stores through it.

## Gates (p3fes-complete `46c21df2e`, which holds this batch up to `274e3840d`; base)

Full verify against `merged450.json`: `0031be80` and `0031e4d0` MATCH (+1,400 B) plus four rows of other batches
(`003a0e90`, `00177db0`, `0023b990` MATCH, `002b7c50` draft); no MATCH lost; 10,151 MATCH. plausibility (callcast,
unions, puns) 0, name_audit and name_dupes pass, reloc 0, literals 0, defuse 0, configure + ninja both checksums OK,
link_report 249 units, 9,276 from C, 26 demotions. protos_lint fails at this tip on two units of other batches
(`mt_evtCardEffect.c` 5 calls, `g_data.c` 1; reported), none of this batch's units is listed.

Batch an earlier batch so far: 17 functions, 27,736 B. Left: 23 (drafts with one named cause: `0029b760`, `0030af00`).

## Batch 6 (continuing an earlier batch)

| Item | Result |
|---|---|
| `0031be80` (`mdlFile.c`) | ruling applied: the one truthful `void func_0031b820;` lives in `mdlFile.h` with the retail evidence, the duplicate in `mdlFile.c` is gone; the nine includers of `mdlFile.h` are row-identical. |
| `00288da0` (`btlUnit.c`) | typed: `BtlUnitAnimBounds` is folded into `BtlActorGeometry` (the records' `unk_0a[0x0a]` is a second sphere, the one used for animation 9), returns `const BtlActorGeometry*`, `iGpffffb718` is `gBtlPlayerActorRecords`. Retail tests the enemy arm's `func_002fc410` result as a one-case switch; mwcc rejects a switch on a pointer, so it is NONMATCHING (nd 43 words) with a Residual. 31 includer units row-identical. |
| `002d6620` (`btlTarget.c`) | asm-only -> typed NONMATCHING body (976 instructions; structural distance 25; with u16 views of every callee 43 words, all spill-slot order). Levers below. |
| abs fold | `func_0051e0e0` is libc `abs(int)`, registered, ten units row-identical; `btlAIScript` needed `s32 distance, best` instead of `s64` (no K&R view). |
| launder items | `btlTarget 002d1d00`, `datCalc 0030c0c0`, `k_fldrc 001b5b50`, Camp `00141590` typed (MATCH kept); `btlMain 0029ec00` demoted (typed `record[i].tint` folds the +4 into the displacement, nd 47). |

Findings on `002d6620`, the ones that generalise:

- **Reading the spill frame.** Retail's frame lists, from the top, the memory-resident named locals in declaration order (16 bytes each; words
  pack by 4), then the IR-level temporaries (CSE/LICM, `sw`), then the isel-level temporaries (`sq`). `build/batch-capture.py` plus
  `build/s28_named.py SNAPDIR ROUND --all` list every vreg with its flags: **vregs below ~r112 are named locals (`0x40`) and IR temps and spill with
  their type width (`sb`/`sh`/`sw`); the higher ones are isel temps and spill with `sq`.** A variable that retail shows as `sq` is therefore not
  a named local: a named single-def local that is only copied disappears into the call result's temp. That is how `u32 dead` (one multi-def temp)
  and two named locals for the call results (`hpRaw`, `spRaw`, propagated away, which makes both FUN_00303130 calls run before the conversions)
  were found.
- **`opt_loop_invariants on`** is what hoists `flags | 2` and the widened skill id (the retail preheader holds exactly those two); nd 2927 -> 80.
- **A named pointer to a record merges the address groups.** `hit = &target->results[hitIndex]` made the compiler share `target + hitIndex * 28`
  across all statements (structural 60); the same expression written at each use gives retail's block-local groups (28).
- **`x > 1` for a count test** gives `slti $at` (an earlier batch's lever), `>= 2` gives `slti $v0`.
- **Prototype views per translation unit.** Retail's btlTarget.c passes the u16 skill id, outcome and hit kind raw and sets more argument registers
  than the datCalc definitions read; the callee definitions need u32 (a u16 skill id turns 11 datCalc functions MISMATCH). With real prototypes the id
  gets a zero-extended copy per call (20 uses) that takes a callee-saved register from `skillId`, and no declaration order restores it (the
  colouring model says so). Passing a u16 *parameter* to a u32 parameter masks, a clean u16 *local* usually does not; an s16/s32 parameter always
  re-extends. An unprototyped callee promotes u16 arguments with an andi.
- **Unused trailing parameters carry the retail argument registers**: each definition names them and cites the call site (datCalc, btlBossElizabeth,
  btlVoice). FUN_00306510 is the one function whose datCalc callers pass four while btlTarget passes six: a file-local K&R declaration is the form
  defuse_check exempts.
- Tools: `build/s28_t.py` (score a body against the unit with a scratch prelude), `build/s28_shape.py` / `s28_hunks.py` (register- and slot-blind
  structural diff; edits that survive are real), `build/s28_var.py` (apply text variants), `build/s28_named.py`, `build/s28-whatif.py` (the colouring
  model without the spill-set term), `build/s28_real.py` (structural diff of the function in the real unit).

Gates (merge `bc0590e7b` of p3fes-complete, full verify `build/s28-full3.json`): MATCH 7,987 of 8,227 first-party; the only status change of this
batch against the previous report is `btlMain 0029ec00` (demoted). plausibility (callcast, unions, puns) 0, launder findings in my files 0, name_audit and
name_dupes clean, defuse_check 0, reloc 0, literals 0 mismatches / 0 stale, configure + ninja both checksums OK, link_report 249 units, 9,301 from C,
26 demotions, `--explain` clean on btlTarget, btlMain, datCalc, btlUnit, k_fldrc, h_camp.

## Batch 7 (an earlier batch)

- **btlMain 002a0440 MATCH** (palette fade packet update, 3,136 B). Same named first/second shape as 0029faa0, with `opt_loop_invariants on` and
  `opt_lifetimes on` inside a push/pop (nd 1900 -> 0). Two levers worth keeping: the 1/255 factor is the float literal (an `fGpffff8218` global reads
  it once per loop, retail reloads it before every multiply), and the loop's alpha blend must be `secondA = target.a * ratio; color.a = firstA + secondA`
  (the other forms hoist the zero constant first and the three hoisted constants take the wrong registers). `DAT_007cc970`/`DAT_007ce4f8` are RwRGBA.
- **btlUnit 00286540 typed, NONMATCHING nd 1 of 944** (the per-frame unit update: fade alpha, fade-colour interpolation, quaternion model placement, colour
  modulation by cols[1]/[3]/[4], model test register with its weapon models, effect-handle refresh). Residual: the weapon loop's `addu` operand order
  (mwcc puts the scaled array index first). BtlUnit gained `fadeTarget`/`fadeStart`/`fadeFrames`/`drawColor`/`effectHandle`; btlPacketSetValue/GetValue
  take the BtlEffectHandle they always addressed (the BtlEffectPlacement twin is gone); btlPacketSetTag is old-style in the header because the caller
  passes an RwRGBA by value (lwr/lwl) to a u32 parameter.
- **Register-allocation lever (general)**: the colouring pushes the persistent nodes in vreg-number order and colours in reverse, and a value only
  used as a call argument is replaced by an argument temporary numbered after every named local (and after the inline-helper locals). Declaring that
  local with the callee's parameter type (`s32 mask` for `func_002bbfa0(s32)`, instead of `u32`) keeps it a named local at its declared position, so
  declaration order then moves it (nd 11 -> 1 here). Check the argument type before permuting declarations.
- Pragma practice (settled by batch-1): per-function settings in push/pop, no `reset`; my earlier explicit resets were removed.
- btlUnit.c calls with no prototype 12 -> 2 (the remaining two are memset and qsort).

Gates (merge of p3fes-complete + afd86106c, full verify `build/s28-full6.json`): MATCH 8,009 of 8,227 first-party, the only status change of this batch is
`btlUnit 00286540` (asm-only -> typed NONMATCHING nd 1) and `btlMain 002a0440` (NONMATCHING -> MATCH); plausibility (callcast, unions, puns, launder,
pragmas) 0, name_audit/name_dupes clean, protos_lint pass (btlUnit.c below its baseline), defuse 0, reloc 0, literals 0 mismatches / 0 stale, configure +
ninja both checksums OK, link_report 249 units, 9,323 from C, 26 demotions.

## Batch 8 (an earlier batch)

- **btlTarget 002d32b0 typed NONMATCHING nd 29 of 688** (navigation-graph build: party nodes at the grid corners, nearest visible facing corner per obstacle corner and party node, neighbour lists) and **002d41c0 typed NONMATCHING, register-blind distance 9** (route smoother: thinned node chain, rounding points at sharp corners, four-point interpolation into cubic curve points).
- **Stack-residency lever** (general): a struct local that is only ever read and written field by field is promoted to registers, so it takes no frame space and no stores. Assigning it as a whole from a 4-byte-aligned source (`corner = node->corner`, `path[0] = node->pos` where the member is an RwV2d) compiles to lwc1/swc1 pairs and keeps the destination in memory, which is what retail does with the corner pair (stores both floats, reloads one per use). Scalar `x`/`z` members of the node could not do this: BtlTargetNode now holds `RwV2d corner` and `RwV2d pos`. Stack-to-stack struct copies of plain locals use ld/sd; copies out of arrays or heap nodes use float pairs.
- **Declaration order sets the frame**: the first declared local sits at the highest address. With the right order the whole frame equals retail and nd falls from thousands to the register names. `build/s28_hill.py` (random swap/move of declaration lines scored by nd) took 002d32b0 from 202 to 29 in a few hundred runs, 2 s each.
- **Loop shape**: retail's curve loop is a `do { } while (j > 0)` (no entry test), the thinning loop a `while` whose entry test mwcc drops here because the start node is a known non-null address (the one residual). `if (count > 1)` gives `slti $at`; a dot product used in a later condition is its own statement (`dot = ...; if (count > 1 && dot <= K)`) so it is computed before the count test.
- **Float constants**: a literal whose low 16 bits are zero is built with lui/mtc1, any other is loaded from the gp pool, so `0.226563f` (pooled) and `0.2265625f` (lui) in the same function are two different literals in the source, as retail has them.

## Batch 9 (an earlier batch)

- **mdlFile 0031c820 MATCH 3,280 B** (path builder), **0031c1d0 MATCH 1,552 B** (`opt_common_subs off`, nd 34 -> 0; returns `u32`), **0031ef80 MATCH 1,600 B** (cue table lookup; `MdlCueRow` 12-byte rows type the four cue tables; `opt_loop_invariants on`), **0031b820 typed NONMATCHING nd 34** (K&R definition: a prototype-style one puts a prototype in scope for 0031be80 and turns it into a MISMATCH).
- **btlCamera 002b64d0 typed NONMATCHING nd 207 of 445** (preset key interpolation; `index` must stay live to the final store), **002a4c70 typed NONMATCHING (register-blind distance 24)** (action-unit framing: one 0.5 constant is built fresh in retail while ours shares it) and **002ae740 MATCH 2,112 B** (tracked-action framing, no pragmas).
- **btlMain 0029b760 MATCH 1,768 B.** The callee `datCalcCountEquipmentWithEffect` returns u16 (the count is masked and returned as `daddu v0,s2`; every wider return type makes the definition mismatch), yet retail's three btlMain callers read $v0 unmasked while its datCalc.c callers mask. So the u16 prototype is private to datCalc.c and btlMain.c declares the old-style `s32 f`; the `(u16)` and `& 0xFFFF` masks in datCalc.c are redundant under the u16 prototype and are gone (bytes identical). Lesson: when the definition is `u16` but a caller does not mask, look for a caller file that never saw the header.
- **Levers**: (1) separate live ranges need separate locals: the three copies of the camera side offset in 002ae740 are three variables, because retail gives the first one the second float register (the distance is still live) and the others the first; a single `offset` local forces one register for all. (2) A statement `x = a * b; x = x * K;` instead of `a * b * K` fixes the operand order of the last multiply when the constant would otherwise come first. (3) Two scales of one length (`0.95f * length`, `0.5f * length`) are two products of the same value, not a chain. (4) A MATCH function's integer parameter that is a camera pointer (`FUN_002a3850(int cameraAddress)`) can be retyped without changing bytes.
- **Stack frames from declaration order**: `RwV3d` locals take 16-byte slots; two `BtlCameraKeyFrame[2]` arrays were needed in 002ae740 because the retail frames sit at 0xA0/0xBC and 0xE0/0xFC with 8 spare bytes between.

Gates (merge of p3fes-complete 40f358415, full verify `build/s28-full12.json`): MATCH 10,224, plausibility (callcast, unions, puns, launder, pragmas) 0, protos_lint/name_audit/defuse 0, reloc 0, literals 0 mismatches / 0 stale, checksum OK, link_report 26 demotions.

## Batch 10 (an earlier batch)

- **btlCamera**: 002ae740 and 002aef80 MATCH (the two framing functions for the tracked action, 2,112 and 2,160 B, no pragmas); 002a8150 typed NONMATCHING nd 80 of 755 (register names only), 002a4c70 nd 27 of 493 (register names only). **btlMain 0029b760 MATCH** (see Batch 9: `datCalcCountEquipmentWithEffect` is u16 in datCalc.c only). **mdlFile 0031b820 MATCH** (`opt_propagation off`, old-style definition kept).
- **k_fldrc**: all four batch functions MATCH, k_fldrc.c 51/51: K_Fldrc_001b0a20 (field resource selection), K_Fldrc_GetAltMinorId (was FUN_001b6eb0, scene alt minor id by time of day and season), K_Fldrc_DrawOpaque (was FUN_001b3e50, opaque field draw into a camera), K_Fldrc_ApplyEnv (was FUN_001b61f0, the .ENV record applier, 3,264 B).
- **Levers measured**:
  - *Branch form*: `x <= 0x3A` / `x > 0x10003` give mwcc's `slti $at; bnez $at` / `sltu $at` pseudo-branch (a `blt`/`bltu` with an immediate), `x < 0x3B` / `x >= 0x10004` a materialised compare (`slti $v0`). Pick the spelling that matches the retail register.
  - *Clamp shape*: `d = (d > m) ? d : m` gives `c.le.s / bc1t / b / mov.s` with the raw value and the result in one register; `m > d ? m : d` splits them into two registers (and a different register assignment for every later use).
  - *u16 member*: the ten identical queue stores of K_Fldrc_001b0a20 take one `andi 0xFFFF` of an s16 id and no sign extension only if the member is u16 (the loads stay `lh`); FieldRcQueueEntry is u16/u16.
  - *`const` pointer parameter*: a `const T*` record pointer makes mwcc hoist every member's address into saved registers (K_Fldrc_ApplyEnv nd 361 -> 224 without `const`).
  - *Struct pad position*: a size check hides a misplaced pad: retail copied the 64-byte matrix from +0x40, ours from +0x3C until the 4-byte pad moved in front of it.
  - *Raw pointer parameter on the helper*: converting `void* file` to the typed record inside the inlined helper gives the extra pointer copy retail has for the cached path (the same code with a typed argument or an explicit alias changed the register order).
  - *RwV2d array*: two RwV2d locals are always placed above the RwV3d locals; one `RwV2d axes[2]` (16-byte class) is placed with them, which is how btlCameraFrameActionPersona gets retail's frame (0x110/0x118 below the anchors).
  - *Dot product*: `a.x*b.x + a.y*b.y` emits the second product first (mula), so retail's `y` first is `a.x*b.x + a.y*b.y`.
  - *Element address as a value* (E.5): `void** render = &resource->entryRender[i];` gives retail's base-first `addu` in the entry loop of K_Fldrc_DrawOpaque.
  - *Separate live ranges need separate variables*: three offset locals in 002ae740 (one per branch), one `j` for the second loop in K_Fldrc_ApplyEnv.
  - *Return type*: a u16 return makes mwcc mask an int result (`andi v0,s3,0xFFFF`); retail returns the register as is, so K_Fldrc_GetAltMinorId is s32 (three disagreeing local declarations are gone).
- **Names**: K_Fldrc_GetAltMinorId, K_Fldrc_DrawOpaque, K_Fldrc_ApplyEnv registered (symbols_recovered, name_sources, splat lines retired); func_001e7470, func_001a7b50 and func_0049a250 got header prototypes (k_vpad.h, k_clump.h, rpworld.h).

Gates (merge of p3fes-complete 941d4ac41-era tip, full verify `build/s28-full13.json`): MATCH 8,069 of 8,227 first-party (98.1%), plausibility (callcast, unions, puns, launder, pragmas) 0, protos_lint/name_audit/name_dupes/defuse 0, reloc 0, literals 0 mismatches / 0 stale, checksum OK, link_report 26 demotions. Remaining batch residuals (all typed NONMATCHING): btlUnit 00286540 nd 1, btlCamera 002a8150 nd 80 and 002a4c70 nd 27 (register names), btlTarget 002d32b0 nd 29 and 002d41c0, btlCamera 002b64d0 nd 207, btlMain 0029ec00 nd 47.


## Batch 11 (other)

- **btlCamera 002b64d0 MATCH** (camera script player, 445 words; was nd 207). Four small levers, found in this order with a register-blind structural diff (opcodes with registers, stack slots and branch targets masked) so that the register names did not hide the shape:
  - `s16 next; next = index; next++;` instead of `next = (s16)(index + 1)` followed by a store of `index + 1`. With the cast form mwcc CSEs the raw sum into a saved register and lets `index` die in `$a0`; the stepped copy keeps `index` live in `$s1` and the final `work->index = index + 1` is recomputed (`addiu $v0,$s1,1; sh`). A mini file with an `int` index showed the same recompute, but the `s16` index is what gives retail's `dsll32/dsra32`.
  - `f32 unitScale = unit->scale;` before `length = radius * unitScale` in both arms of target mode 2: retail loads the scale first and multiplies `radius * scale`; reusing `length` for the scale gives `scale * radius` (the 2 words left, measured).
  - `if ((geometry = func_002fc520(unit)) == NULL)`: retail tests the call result register, the stored-then-tested form tests the saved copy.
  - `unit` declared after `geometry` (the declaration order decides which of the two takes the register `script` frees).
- **btlCamera 002a8150 nd 80 -> 13** (`btlCameraFrameActionPersona`, still NONMATCHING). `if (radius2 > half)` gives retail's arm order (the `!(a <= b)` spelling swaps the two arms), the persona-arm distance and the second-pose offset are their own locals (`viewDistance`, `startOffset`), and the declaration order (`reach, radius2, distance, offset, viewDistance, radius1, dot, top1, f, top2, half, startOffset, distance1, distance2`) came from an in-process colouring model (`build/s34_perm.py`: a random swap/move search over the declaration numbers that replays `ra_whatif`'s push order, 2 s for 1,500 steps). Residual: the second distance wants `$f20` and the re-read midpoint height/depth `$f22/$f21`; the model shows that a permutation of the named locals reaches 265 of 268 retail colours and that the remaining three need the second distance numbered after the midpoint re-reads. Measured not to do it: a block-scoped declaration (with or without initialiser), an array element or a promoted struct member, a single-definition sum local, an inlined max helper, an inlined measure helper (it loads `mid` through its pointer: 286 edits), `opt_*` pragmas.
- **Numbering facts re-measured** (mini files, `build/s34_mini2.c`): vreg numbers follow the declaration order for every declared local, nested blocks included; the first use does not matter. So a residual that the model closes only by numbering a named local after a temporary (002a8150 second distance, 002d32b0 loop index versus the group-address temporary, 002a4c70 unit extent versus the shared 0.5) needs a value that is a temporary in retail's source.
- **btlUnit 00286540 (nd 1)**: element pointer, accessor (`static inline MdlAttachedWpn* f(Model*, u32)`), `+ i`, `&a[0] + i`, a held `mdl` local, the doubled expression, 60 declaration orders, the pragma sweep with pairs and 2,200 permuter compiles: every form that gives retail's base-first `addu` also moves the `lw unit->mdl` after the index chain (blind 2); the plain form keeps the lw first and has the operands the other way round.
- **btlTarget 002d41c0**: the whole structural difference is two words: retail's `bnez` targets a separate `b TEST` at the beginning of the else arm, ours threads the branch to the test. Mini files with the same if/else/while shape always thread; a re-assignment of `node` at the top of the else arm keeps the entry `b` but adds its own instructions. `while (1) { if (!node) break;`, `for (;;)` and 91 pragma combinations do not move it.
- **btlMain 0029ec00**: a pointer to the member (`u32* tint = &records[i].tint; *tint`) and `(&record->tint)[0]` fold the 4 into the displacement like the record form; only `tints[(index & 0xffff) * 7]` (a stride over a word array) reproduces retail's own `addiu`, which the puns gate forbids.
- Scratch tools (`build/`, not committed): `s34_score.py` (splices candidates in place and restores; fnalign edits plus the register-blind count), `s34_var.py`, `s34_decl.py` (declaration-order variants), `s34_ra.py`, `s34_pipe.py`, `s34_perm.py` (capture, `ra_want` JSON, permutation search against retail colours), `s34_chk.py`, `s34_extract.py`.

Gates (merge of p3fes-complete 3b3ed9c46, full verify `build/s34-full1.json`): 14,047 rows, MATCH 10,266 (only change against: 002a8150 nd 80 -> 13); plausibility (callcast, unions, puns, launder, pragmas) 0, name_audit and name_dupes 0, defuse 0, protos_lint 307, reloc 0, literals 0 mismatches, configure --force-split + ninja both checksums OK, link_report 26 demotions.

## Batch 12 (other)

- **Lever (general): under `opt_lifetimes on`, a variable that is reused for several unrelated values gets one web per live range, the first web keeps the
  declared number and every later web is numbered after the shared temporaries.** That is how retail gets "a named local coloured before a CSE shadow"
  (the floors that needed a vreg above the frontend shadows `@N`): merge the disjoint values into one declared local and compile the function with
  `#pragma opt_lifetimes on`. A separate declared local stays one web numbered with the declared locals, whatever its definitions (block scope, array element,
  promoted struct member, inlined helper, single-definition form: all measured flat). Read the shadows with `tools/irdump.py` and the numbering with
  `tools/ra_want.py --search` after each merge; the search names the web that is still low ("v40 above v42"), the next merge goes there.
  - **btlCamera `btlCameraFrameActionPersona` (002a8150, 3,020 B, 11 words -> MATCH):** the second distance lives in `f` (`f = f + radius2;` after the second
    centre length, the second length of the pair is its own local `topLength`) with `opt_lifetimes on`. btlCamera.c is 125/125.
  - **btlTarget `FUN_002d32b0` (2,752 B, nd 29 -> MATCH):** `opt_lifetimes on` with one `i` for the corner and party-link loops, one `obstacle` cursor for the extent
    scan and the obstacle loop, and `best` shared by the nearest distance of both link passes (the GPR roles were the first two, the party pass's float registers
    the third; nothing else of the 23 locals moved). Four merges are enough, dropping any one gives 10-59 edits.
- **Twin shapes close what the typed rewrite does not:** `mdlEffect` `FUN_003542a0` (2,172 B) and `FUN_003505d0` (3,200 B) MATCH once written as their Persona 4 twins
  (separate from/to vectors, eight named batch locals, bytes in memory order; the projection block with its own local block, offsets converted x then y before the
  depth). `FUN_00347d60` is byte-exact only with the twin's `(f32 *)((u8 *)delta + axisOffset)` (banned form, recorded in its Residual). `mdlEffectUpdateParticleTrail`
  (0032a890): `const f32 one3 = 1.0f` in the linear-blend branch gives retail's fresh 1.0f, block-level `packedTmp`/`colorTransfer` give retail's frame, a separate
  counter for the call-free loop makes it caller-saved: 21 edits left (nd 24), all register naming in that branch.
- **Duplicate gp float slots are named small-data objects, not a unit boundary** (btlCamera.c: pi/180 in three slots, the sine coefficients in two or three; the
  readers are interleaved in address): `sBtlCameraDegToRadA/B/C`, `sBtlCameraSinC9A/B`, `sBtlCameraSinC13A/B/C`, registered with name_sources lines (docs/tu_split.md
  section 11). `FUN_002a4c70` is MATCH through batch-1's `half` (one 0.5 variable with two reaching definitions, retail's per-arm `lui 0x3F00`).
- Remaining unmatched in my files: btlMain `0029ec00` (retail's own `addiu` of the member address needs a word-array stride), btlUnit `00286540` (weapon loop `addu`
  operand order against the `lw` position; `opt_lifetimes on` measured flat), btlTarget `002d41c0` (the thinning loop's entry `b` stays threaded in ours; 5 edits, `opt_lifetimes
  on` flat), mdlEffect `00347d60` and `0032a890`.

Gates (merge of p3fes-complete, full verify `build/s34-full6.json`): 8,106 first-party MATCH; plausibility (callcast, unions, puns, launder, pragmas) 0, name_audit and
name_dupes 0, defuse 0, protos_lint 260, reloc 0, literals 0 mismatches, configure --force-split + ninja -j2 both checksums OK, link_report 27 demotions (the extra one is
`k_encount.c func_001d7d40`, `sEncountAxis`, from the merge, not this batch), `--explain` clean on btlCamera, btlTarget, mdlEffect, nulscan 0.

## Batch 13 (other)

- **btlTarget `FUN_002d41c0` MATCH** (1,588 B, was 5 edits and a threaded loop entry): the goal node in its own local (`goal = &gBtl->routeGoal;` before the call, `node = goal;` at the head of the else arm), the Persona 4 twin's shape (matching-levers G.2: a loop pointer separate from its source keeps retail's unthreaded entry `b`); the pooled 0.35 is retail's `0x3EB33334` (`0.35000002f`; verify said MISMATCH nd 2 until the literal was right). btlTarget.c 88/88, btlCamera.c 125/125.
- **matching-levers F.19** (opt_lifetimes web numbering, the ra_want recipe) written.
- Taken over from an earlier batch, measured without a source change: `func_002ba3a0` (counter is a single-definition backend temporary, v58; moving its load to the top, `s32` typing and a `(u32)` cast: 8-11 edits), `func_002f14a0` (lifetimes on with the two indexes merged, or swapped: 14), `func_002ecc60` (all 24 orders of the four direction blocks: identity is the best, 3), `func_002c0070` (merging `j` into `i`/`k` under the lifetimes it already has: 25, worse than 20), `func_002f2b90` (ra_want wants the parameter copy above a packet temporary: needs the parameter itself to be a later web), `func_002eba50` (`second` has to be numbered below the formation call temporary). The P4 "sibling" listed for `func_002e58a0` (`FUN_00229020`) is `btlCameraFramePair`, not a twin.

## Batch 14 (other): the Fcl unit and mdlManager

- **Tooling.** `build/s34_cap3.py` / `build/s34_ra3.py` capture the colouring of a function in a *unity* unit (fclFacility.c) with the pragma state that is live at each kept definition put back (the `-E` output drops pragmas; rareduce on the unity did not reproduce the unit's colours). ra_want works on Fcl this way when the function has no spill pair (`sq`/`lq` rewrites the PCode length: `FUN_003d74f0` is one). `build/s34_filescore.py` scores whole-file candidates; `build/s34_minifcl.py` compiles a standalone text with the Fcl flags for reduced experiments.
- **FUN_00412bc0 MATCH** (fclShopBGManager.c, 6 -> 0): the rotate loop adds the literal `1.5707964f` (F.23). **Fcl is 686 / 16.**
- **func_00318b90 MATCH** (mdlManager.c, nd 1 -> 0): the child clip through a pointer advanced in place (F.20). mdlManager.c 114/116 (func_00311730 nd 5 and func_0031aad0 left).
- **FUN_003dd260** 49 -> 32 edits, structure closed (`if (selected)`, F.21): the remainder is the colour order of `selected` / the y offset / the alpha copy; alpha through a second variable (51-53), hill-climbed declaration order (flat) and every permutation of the declared locals reach at best 71 of 75 colours.
- **FUN_00405f70** nd 48 -> 14 (4 edits): `FUN_00403760` reads into a local so the nested query expands as a statement before the call (F.22), standalone bytes unchanged. Left: the table pointer is loaded after the slot sign extension in ours (before it in retail) and the two operands of the address add; the forms that move the base load (pointer local, `&table[slot]`, `table + slot`) change `FUN_00403760` itself (nd 1-3).
- **Measured floors (no source change):** `FUN_004044c0` (retail scales the narrowed slot at once and keeps the offset in `$s1`; `index`/`entry`/`row` locals 7-11), `FUN_004064e0` (u32 prototype, see its Residual), `btlUnit00286540` (the weapon loop: `p += i` needs the array-member address, which adds an `addiu`; a `Model*` local, `+ i`, `&[i]` all keep `addu scaled, base`; no pragma changes it, `pragma_sweep --extra`), `func_00239170` (sfl_ground: retail forms the shared address `work + 2*index` before `nextVertex` and as `addu work, scaled`), `func_0031aad0` (the base load of `tracks->entries` is shared with the body, which makes the base come first; `body_idx_same` in a reduced copy reverses it, the real body uses other indexes), `func_00117540` (h_perefect2: the SDK macro in place of the slot pointer is flat, 17).
- **FUN_003d74f0** (8): register-only, the function has an `sq`/`lq` spill pair so ra_want cannot read it; i and j merged (either way), flat.

## Batch 15 (other): H003 in fclShopMisc.c, op_wait / k_unit / Fcl floors

- **fclShopMisc.c H003 (commit 2b942e855).** `opt_common_subs off` around `FUN_0040b910` was redundant (still MATCH without it, unit 686): deleted. The `optimization_level 1` slider panels (003f3fc0 / 003f4350 / 003f45e0 / 003f4870) now carry `measured:` notes; evidence: with the level-1 pragma removed from `FUN_003f4870`, `tools/pragma_sweep.py --levels --extra` and `--pairs --extra` (105 level-2 combinations, every documented knob singly and in pairs, levels 3 and 4) give best nd 322 (baseline 355) and level 1 alone nd 0 at 135/135 instructions (level 2 gives 133/134: a structural difference); level 2 on the three NONMATCHING clones gives nd 634 / 440 / 440 against 3 each at level 1.
- **op_wait func_00271230 (26 edits, unchanged).** Superseded: landed as two role clocks, `ea42c133a`. A second clock local read from `counters[8]` makes the opcode stream exact (blind 0) and a declaration-order climb reaches 22, but retail reads `counters[8]` once (`lwc1 0x2C($s0)` 0x27127c, `cvt.s.w` 0x271280, div into `$f21`) and forms `neg.s` three times from registers (0x271300 from `$f21`, 0x27138c from `$f23`, 0x271464 from `$f21`); the second local is a copy that only stops IRO_CommonSubs: not landed. An inline `opWaitPhase(clock, radius, period)` helper keeps the merge (params are propagated first; 26), `opt_lifetimes` is already on, `pragma_sweep --levels --extra` (16 combinations) has nothing, declaration climb on the plain body 26 -> 26.
- **k_unit func_001cf940 (10-11 edits, unchanged).** Retail reloads `unit->genusBase` in the level-sum loop (0x1cf9d8 area: `lw $a0,0x48($s1)` per iteration, then the scaled index, then `lw 4($a0)`); ours shares it with the count read. Measured flat or worse: an `(DatUnitEc*)` cast in the loop (11), `units[index]` (20), a `u16`/`s32` index (14/11), a level local (11), the loop bound as `unit->genusBase->count` each time (19), `curr` for the loop or the count (42-47: a second pointer gets its own register), `pragma_sweep --extra --levels` (14 combinations: nothing; `opt_propagation off`, `opt_dead_assignments off`, `opt_pulloutconstants off` already in force).
- **Fcl FUN_003d6f80 (4 edits)**: `pragma_sweep --extra --levels` (17 combinations) has nothing (level 1: 12). **FUN_003d5510 (23)**: `bit = 1 << j` without `one` is 23, `1 << (u16)j` 18 (a steering cast). **FUN_00403970 (21)**: the structural difference is retail's masked `u16` copy of the packed id in `$s3` (`andi $s3,$s5,0xFFFF` at 0x4039c8, then a separate `dsll32/dsra32` of it for each of the two calls) and the `enough` tail; unchanged.
- **Open-card stack order (00401a00 / 00401de0): mini-study.** In mwcc's frame, the outer function's declared locals are placed first (highest), then each inline expansion's objects in creation order (an inline's by-value parameter slot, then its body locals); compiler temporaries come after all declared locals. Retail has the open-card list's copy at the *higher* address (0x90 / 0x70) and the initialised list at the lower (0x80 / 0x60): the by-value slot of `fclShopIdAt` would have to be created before the initialised `cards` local. Forms measured (reduced copies with the Fcl flags, `build/s34_mini_slots*.py`): pointer local over `&cards`, direct `at(cards, i)`, the list as the outer function's local, a by-value parameter of the outer inline, a returned struct, a compound literal, a `static const` source, a declared `list` slot assigned in the loop (it puts the slot below `cards` too unless declared before it): all give cards higher. No honest form found.

## Batch 16 (other): yajima-handlers's queue (eff_afpack, k_fldFrame, btlAction, k_shadow, h_sndcom), Fcl lint

- **Fcl lint (commit `b50ec06f4`).** `include/Event/Fcl/fclShop.h` uniform CRLF (C002), the trailing `#pragma schedule off` in `fclShop.c` deleted (removing it changes no function's nd in the unit: 702/702 identical; P002), one `sinf` declaration in `fclMisc.c` (S005). `ninja lint` (a work branch's gate, merged) is 0 errors in 526 files.
- **eff_afpack `func_001ee2e0` MATCH** (2,220 B, was 16 edits): `switch (materialRecords[recordIndex]->colorKind)` (F.16, F.24). eff_afpack.c 9/9.
- **k_fldFrame `func_001abd20` MATCH** (2,588 B, was 10 edits): the correction written at its three uses. `FldFrame_SphereSweepWorld` 80 -> 5 edits (locals in retail's frame order, wrapper struct, three uses, idiomatic dot/accumulate spelling, the old `opt_propagation off` no longer needed); k_fldFrame.c is 79/80. Left: retail keeps the member displacement (`addiu $v0,$v0,0x60; lwc1 0x600($v0)`), b210 folds `0x660`; `func_001abd20` gets retail's form because other arrays share its `&collector + i*4` base, this function has no second occurrence (opt_loop_invariants / opt_lifetimes: worse, a `collector` pointer local: a saved base).
- **btlAction `btlActionInitStateMoveTarget`** 203 -> 37 edits (526/526 instructions, structure closed to 10 blind): own packet tail per camera arm, `moveSlot` and `unitId` formed before the genus switch, `moveFlags |= 8`, the radius chains as statements, then a 400-step declaration climb. Left: retail spills `usesUnit` (stack slot 0xCC) and keeps the placement mode in `$fp`; ours reverses them (spill choice).
- **k_shadow `K_FldShadow_CreateRenderTexTask`** 64 -> 3 edits (F.24). Left: the third argument. With the parameter `u8` the callee re-masks (`andi 0xFF; sh`); with any wider type (`u16`, `u32`, `s32`, `s64`) the function is **0 edits**, and `mt_scene.c`'s two callers stay MATCH when their own parameter is widened too, but `k_unit.c func_001ce960` then changes (nd 1 with `s32`/`u32 adult`: retail loads the constant 1 with `daddiu $a1,$zero,1` straight into the argument register, which a `u8 adult` produces and an `s32` does not; `u8 adult` with a wide parameter gives nd 2616). Not landed: the u8 pair is what the callers want and the wide type is what the callee wants; the caller's `daddiu` needs a u8 constant that is passed unmasked, which only a u8 parameter gives.
- **h_sndcom `func_0010cdd0`** (29 edits): unchanged, the documented exact form needs the banned `(u8*)slotBase + index * sizeof` and `(u32*)&size`.

## Batch 17 (other): spill and CSE floors, type hill

- **h_perefect2 `func_00117540`** 17 -> 12 edits (registers only): the record pointer written through `work->recordPointers[i]` at each use (the `slot` pointer local is gone). Left: `task` (first virtual register) takes $s3 where retail has $s4 and the short-lived row pointer the reverse (push order, not numbering).
- **btlAction `btlActionInitStateMoveTarget`** 37 -> 32: the skill id as `s16`. `build/s34_typehill.py UNIT MARKER FUNC auto` (greedy search over the declared types of the integer locals, scored by fnalign) found 18-21 edits with `usesUnit` or `doMove` as `u16` (the allocator then spills the flag instead of the mode, as retail does) but the spill slot is a halfword where retail's is a word, so it is not kept. The same search found nothing on `func_002ba3a0`, `func_002f14a0`, `func_002eba50`, `func_002ecc60`, `func_002c0070`, Fcl 003dd260 / 003d74f0, `func_001cf940`, `FldFrame_SphereSweepWorld`, `func_00117540`.
- **Fcl `FUN_003f39a0` / `FUN_003f33d0` cursor (reading of the retail bytes):** the catalogue cursor at sp+0x7C is never address-taken in retail's code (no `addiu aX,$sp,0x7C` anywhere; only `lw/sw 0x7C($sp)`), it is a memory-resident local that serves both loops (the date stamp at sp+0x70 is passed by address). With the global `FUN_003f0350` inlined (auto_inline at its definition) the cursor stays in memory (30 edits) but b210 does not fold the assert's `&index != NULL` (`addiu $v0,$sp,0x7C; bnez $v0; ... K_Assert` stays, 5 extra instructions), and retail's 003f39a0 has no jal to 0x3f0350 and no assert code, so retail inlined a helper without the assert (the static helper's shape) and still kept the cursor in memory; the cause of that difference is still open.
- **mdlEffect `mdlEffectUpdateParticleTrail`** (21): the function has a spill pair, ra_want cannot read it.

## Batch 18 (other): data phase, gate holes, literals

- **Dead externs, per translation unit.** 2,162 `DAT_`/`D_` extern declarations deleted in 86 files (a name is dead only when no part of its unit uses it; a unity part counts with its includer): status-identical, no function touched. (A tree-wide mechanical sweep collided with the other batches; those go through the parent now.)
- **Typed dispatch tables, one object each (mdlEffect.c).** `gEffTrackKinds`, `gEffThunderKinds`, `gEffRingKinds`, `gEffFlashQuadKinds`, `gEffWindKinds`, `gEffBlurFilterKindsA/B`, `gEffLineNovaKinds`, `gEffKindBlockKinds`: the 24 per-column stride-cast views and 19 per-column externs are gone. The three row shapes are `MdlTypeDispatch` (setup, create, release, advance, update, size), `MdlExtendedDispatch` (+ clone-from-record) and `MdlKindDispatch` (blur: create, destroy, advance, update, shares flag, size). A struct with a flexible array declared as a plain extern lands in small data (gp-relative, 393 diffs): declare such objects as unsized arrays.
- **gp small data: merging twin spellings is not always free.** `DAT_x` and `iGp...` for one address in one unit are two symbols to the optimiser; merging them changed three mdlEffect functions in one batch (a hoisted load), so `build/s34_dataren.py` has an `S34_NOTWIN` mode. In the shake state (mdlEffect) the merge was neutral and the eight objects are named by role.
- **Pooled floats are literals (H.10), except where the slot has two retail addresses.** A float written as a literal compiles to a `.lit4` slot the linker merges; `link_report --explain` reports "its references imply different retail addresses" when retail holds the same value at several slots (1/3 at 0x7cad30, 0x7cae88, 0x7cafb8; -1/6 and 1.5897e-10 in btlMain's two sine copies; 2*pi and -pi in mdlEffect): those stay objects named by role (`gSinPolyC13A/B`, `gSinPolyC3A/B`, `gBtlCurveKeyPeriod`, `gEffectArc*`, ...). A literal in a product loads constant-first; `x = a; x *= K;` (H.11) and `nextTime = (f32)(i + 1); nextTime *= 0.05f;` give retail's operand order, and one product (`resourceRadius * 1.35f`, a radius-first `madd.s`) needs the slot kept as a variable (`gBtlCameraResRadiusScale`). `tools/float_inline.py` and `tools/lit_accept.py` do the rest per file.
- **Offset-sum, stride and byte-cursor gates (plausibility_audit.py, never grandfathered).** `sum_deref`: a pointer cast over a sum with a literal offset or a literal-scaled index, dereferenced (`*(T *)(g + i * 8 + 0x150)`, `((T *)(p + 0x20))->x`); `byte_cursor`: a byte-pointer local assigned a raw sum and dereferenced through a cast (`entry = base + 8; entry += offset; *(u32 *)entry`), with `config/byte_cursor_allowlist.txt` for runtime-data parsers. They found and closed: btlMain/btlVoice `gBtl` raw reads (`bossFadeIn[2]` for encounter 0x1a8), battle.c's scenario blocks (records 0, 3 and 9 of `gBtlPartyActorRecords`), g_data/g_data_2 `gGlobalWork` views, mt_scene `K_Field_Get->rcLoadState`, k_dungeon/k_fldFrame/k_command/k_vpad typed members. When the typed spelling measures differently the function is demoted with the raw 0-edit spelling in its Residual: `FUN_00141660` (16 edits), `mtMiscAppendEntry`, `func_001a9500`, `FUN_00173040` (addu operand order of a typed subscript: scaled index first, retail base first), `FUN_0029ea60` / `FUN_0029ec80` (retail forms `table + 8` in its own addiu; 10 edits, the sibling `FUN_0029ec00` rests on the same measurement).
- **One record, one declaration.** `ComuDayEvent` (entryIds / entryValues: two readers walk the same `progress + 2` entries, one as link ids and ranks, one as item ids and counts); `BtlPartyActorRecord` (0x10a) is the table behind `gBtlPartyActorRecords`; `BtlBossScript` is 0x414 bytes (`gBtlBossScripts[k]` replaces 21 `DAT_007ce4bc + k * 0x414`); the shake record at 0x957bc0 is `gEffectShakeSequence`.
- **Tables with real structure (after the first batch-18 pass).** `gBtlAiConditionTable[72]` (0x6971b0, `{test, name, flag}`: the record names read MYHP, FRHP, ENID, ESCAPE, SUMMON, ..., so the registry name `gFormationDispatchTable` was a misnomer; 74 stride-by-3 calls and eleven cast column calls are `table[kind].test(action, value)`, and btlTarget's two callback-slot externs are records 19 and 45 of it); `gBtlWeaponTable` (one record: `hitRates[8][3]` read by btlTarget, `animation[8][3]` at +0x18 read by btlAction; the 0x18-byte "header" was the hit rates); `gBtlPartyActorRecords` (records 0, 3 and 9 are battle.c's scenario blocks); the 28 boss animation tables `kBtlBossAnimsChar<id>` named from the charId case that returns each; battle.c's scenario-mode `memcpy`s over four byte-offset placeholders are row copies over `gMdlWeaponCueRows[8][26]` and `gMdlVoiceCueRows[][23]` (the offsets are `7 * 26 * 12`, `10 * 23 * 12`, `20 * 12`, `22 * 12`). Lever for such offsets: divide them by the row and set sizes of the typed tables that already exist in another unit.
- **A checker that cannot see a compile error is worse than none.** `build/s34_vcmp.py` (scratch) reported 0 differences while btlAICommand did not compile, because it compared only the rows the new report had. It now reports missing and empty rows; every batch was also confirmed by a full `tools/verify.py` row comparison.
- **name_audit "stale" for a name only a NONMATCHING function uses.** A new name that no MATCH function references is listed as "no longer exists" until the placeholder registration of the same address is retired; `tools/name_dupes.py --plan` lists the pairs.

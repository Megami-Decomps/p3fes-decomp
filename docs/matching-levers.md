# Matching levers

What to change in the source when a function is close but not exact, indexed by what the residual looks like in `python tools/fndiff.py <file>
<fn>`. It distils the Persona 4 decompilation's matching record for the compiler P3 shares (MWCCPS2 3.0.1 build 210, `-O2 -Iinclude`) and
filters it through the Megami-Decomps matching rules (`dds-decomp/docs/CONTRIBUTING.md`, "Matching rules"). [`docs/matching.md`](matching.md)
is the older, shorter page; each lever here is tagged **[in matching.md]**, **[new]**, or **[corrects matching.md]**.

Several entries cite traces from `mwccps2-debugger`, an optional external tool (<https://github.com/Raikaru/mwccps2-debugger>, the same
author's compiler-stage debugger). It is not included in this repository and nothing here needs it to build or verify; see
[`mwccps2-debugger.md`](mwccps2-debugger.md).

Read the retail instructions first and ask which symptom this is; guessing at source shapes costs more than reading. Every lever is
per-function: it helped the cited P4 function and can hurt the next one. Only `tools/verify.py` reporting `MATCH` for the whole owning file
counts.

Citations: `func_XXXXXXXX` and curated names are **Persona 4** functions. "matching.md" and "handoff 7x" are P4's `docs/matching.md` and
`docs/first_party_matching_handoff.md` (section keys are stable there). `FUN_XXXXXXXX` names are P3 functions. P3's `nd` is `normalized_diff`
in bytes; P4's `fnalign` counts edits, so do not compare the numbers.

## Before you demote

For the short loop from instruction diff to verified fix, see the [recovery
playbook](recovery_playbook.md). `tools/diagnose.py` can suggest a starter spec.

A demotion says "no plausible spelling reproduces these bytes". Prove it: the GPT
trial workers recovered 52 of 67 near-miss demotions by batch-testing the
dimensions below instead of hand-trying them. Write the variants into
`tools/probe_subs.py` (see `docs/toolchain.md`, "Probing variant groups") and read
the `nd` table before touching the marker.

| Dimension | Try | Worked example |
| --- | --- | --- |
| Local width / signedness | `s32` vs `u32` vs `s16` vs `u8` for a value that only feeds a width-sensitive op | `0016c1d0` (`u32 copySize` → `s32`), `00454400` |
| Initialiser vs assignments | `T v = 0;` at the declaration vs `v = 0;` where retail writes it, and where the clear sits relative to other init | `0044f060` (`inside = 0;` moved into the loop) |
| Element pointer at first access vs subscript | `Elem* e = &arr[i];` at the first use, subscript for the rest (E.7) | `003deb20` (`slot` / `dst`), `003a4a70` |
| Return the stored value vs its address | `return &resources[i];` vs `return resources[i];` (and a local handle in between) | `0021b3a0`, `0021b420`, `0021a590` |
| Load and declaration order | swap two loads, or the two declarations that own them | `004343d0` (`loadswap` / `declswap`), `0016ebe0` |
| Comparison spelling | `a <= b`, `!(b < a)`, `!(a > b)`, signed casts, `a > b - 1` | `002b6cd0` (five spellings), `00405db0` (`b - a` vs `-a + b`) |
| Staging a value in a named local | bind the call result to a local, then store it (or take `&` of the slot first) | `003858c0` (`u32 handle` + `u32* slot`), `002a54f0` |
| The callee's real prototype / argument order / width | replace the cast call with the callee that really matches, and let its prototype drive the argument order and widths | `00459e80` (`FUN_0035bc00` → `scrCreateTaskFromScriptMemory`), `00454400` |
| The real struct field vs a cast view | declare the field once on the struct and read it, instead of casting an overlapping view | `0016e7a0` (`DatSocialLinkGlobalView` → named `dates` local), `002b1e00` |
| A scoped pragma with a measured reason | push/one knob/pop around the body, and keep the `nd` improvement in a comment | `003b9320` (`opt_rebuildconditionals off`, nd 34 → 0), `003b41a0` (`opt_loop_invariants on`, nd 182 without it) |
| An uninitialised local (M.6) | declare the local with no initialiser where retail reads an inherited saved register | `00366ac0` (mt_evtMain, `window`) |

Two of these are cheap and often enough on their own: the element pointer at the
first access (E.7) and the real struct field instead of a cast view. If a variant
wins, land it, delete the demotion marker, and confirm with `tools/verify.py` on
the whole file — `probe_subs`'s `nd` is a proposal, not a MATCH.

## 0. Ground rules

### 0.1 Status tags
| Tag | Meaning |
| --- | --- |
| ALLOWED | Ordinary C: truthful types and prototypes, declaration and statement order, locals with real roles, natural loops and switches, struct assignment, real helpers. |
| CONDITIONAL | Allowed only with the named evidence, written in a comment beside the code. |
| BANNED | Never lands, whatever the bytes say (section L). |

The Megami bans, restated for MWCC: dummy variables or `volatile` added to steer codegen; one-off wrappers whose only job is to change
codegen; register bindings; fake arithmetic (`x + 0`, `x * 1`, `^ 0`, full-width masks); self-cancelling statements; chained assignments that
only share a register; dead stores and dead variables; a typed struct read through a flat word array or cursor; permuter output landed as
found. P3's `AGENTS.md` adds: no inline assembly for ordinary computation. Megami's exceptions that can apply to MWCC work: an **unused local
that explains a frame gap** (retail frame larger by exactly its aligned size, no retail instruction touches it, and a twin or second function
shows the same gap) and **dead code that retail still shows** (retail has the trace, no live form produces it, the dead code has the shape of
live code beside it or in a twin, a comment names the trace). **Scratch scalar reuse across disjoint phases** is allowed when every value has
real consumers, lifetimes are disjoint, the type is truthful, and a trace of the real compiler explains the dependency (F.4, F.5). "Compiler
flags need evidence": a pragma or unit flag lands for a contiguous run of functions that needs it, or with a measured before/after; one
function matching under an option is not evidence for the whole file.

### 0.2 P3's lint and tooling
`tools/decomp_lint.py` errors on `volatile` on ordinary data (H001), zero-width asm barriers (H002), `optimization_level 0/1`, `schedule off`,
`opt_common_subs off`, `opt_rebuildconditionals` (H003), no-op identities (H004), hand-expanded float-to-unsigned (H005), dead stores (H007),
`register` (H008). A comment containing `measured` waives H001-H003. **That waiver is weaker than the Megami rule**: `measured` does not make
`volatile` steering or a dummy local acceptable; use it only for the CONDITIONAL pragma levers. `tools/verify.py` compiles everything with
`mwccps2 -O2 -Iinclude` and has no per-unit compiler or flag selection (P4 has three more configurations, section K). `fndiff.py` compares
word N with word N, so a candidate one instruction short reports hundreds of differing words: judge by the first `!` row and the instruction
count. `#pragma alias` is inert in b210 (P4 removed 109 with object sizes and both link hashes unchanged; P3 has about 6,400); never credit a
match to one. To the compiler `FOO_ret` declared by `#pragma alias FOO_ret FOO` is a distinct extern (no P3 tool interprets the pragma), which
also hides same-file callee knowledge (C.7).

### 0.3 Already in matching.md and unchanged
Not repeated below: per-`if` branch polarity and early-return inversion; `return (x == 0)` as a branch; `!(...)` vs `== 0`; `(~x & N) == 0`
stays literal; `K_ASSERT(0, line)`; reading signedness from `lb`/`lbu`/`lh`/`lhu`/`div`/`divu`/`slt`/`sltu` (P4 `tools/solve_signedness.py`
automates it); `u32`/`s32` return instead of `u8`; natural `while` for bottom-test loops; a loop-invariant mask in an explicit local; `*p |=
a; *p |= b;` as two statements; the `u16`/`short` load-width and prototype-width notes; absolute `extern T X[]` for `lui`/`lw` globals.

## 1. Triage procedure

Work top to bottom; stop at the first step that explains the residual.

1. **Window** (A.1): a window that ends mid-loop, or starts with an unconditional `b` into an unreferenced entry, cannot match.
2. **Unit** (section K): filled delay slots, `sd` saves of `$s` registers, `movz`/`movn`, `beql` and alignment nops after a back-edge are unit
   signatures, not source shapes.
3. **Body** (A.2-A.4): compare every `lui`/`lw` immediate and every callee signature (argument count, order, widths, return type) with retail.
   A constant on one side only is a bug, not a colouring floor.
4. **Count**: within about 3% of retail's instructions with equal `jal` counts. Outside that band the diff score means nothing; find the
   missing arm, dropped `else`, wrong-width local or hand-expanded idiom first. Never sweep pragmas on an incomplete body.
5. **Frame** (C.1; `tools/regsave_scan.py`, `tools/frameslots.py`): compare `addiu $sp,-N` and the saved set. A short frame aliases two locals onto one slot and corrupts every later offset
   while keeping the count exact.
6. **First `!` row** -> section 2. The first row is the cause; later rows are usually displacement. `tools/fnalign.py` gives the aligned view when the count differs.
7. **Ordinary-C lever** for that symptom, one hypothesis at a time (`tools/probe_variants.py` scores 10-50 spellings in one command). Keep a change only if the first divergence moves later or the `!` count
   falls without the instruction count moving the wrong way.
8. **Scoped pragma** (section J), one at a time, re-reading the listing after each (`tools/pragma_sweep.py`); wins are often two pragmas deep.
9. **Search last.** `tools/permute_ast.py` hits are hints: reduce to the smallest change a person would write, name what it gives the
   compiler, re-verify. Spend budget only on nd <= 40; text-mode `tools/permute.py` converges inside a minute (P4: 420 s sweeps cracked none).

**When to stop**, keeping `NONMATCHING`: the residual is a section M floor; or two independent register or commutative-order rows remain after
every lever for that symptom was tried at its natural site; or nd > 25 after a body audit (missing logic, not a lever away). Write what was
tried, with scores, next to the marker, and re-measure old notes: P4 found `nd` notes off by up to 744 words and floor claims wrong on
functions that later matched; in P3 the "Confirmed b210 floor" note on `FUN_003f0d60` was refuted by C.5.

## 2. Symptom index

| First diff in fndiff | Go to |
| --- | --- |
| window looks wrong, first insn is `b` into nowhere | A.1 |
| right-looking `lui`/GP access names the wrong global | A.3 |
| `addiu $sp` frame differs, count equal; saved `$s` set or count differs | C.1, F.1-F.3 |
| extra or missing `dsll32`/`dsra32`; `addiu` vs `daddiu`; `lb`/`lbu`, `lh`/`lhu`; `andi 0xffff` count | B.1, B.2, B.3 |
| `andi` at each call vs one `move` of a hoisted mask | B.4 |
| `cvt.s.w`/`mtc1` around a call; `sd` surplus before a `jal` | B.5, B.6 |
| call arguments materialise in a different order; extra `move` at entry | C.2-C.4, C.6 |
| conditional branch immediates differ, conditions identical | C.5, D.1-D.3 |
| compare order `beq` 2,1,0 vs 0,1,2, or bodies in a different order | D.4-D.7 |
| `slti $at` vs `slti $vN` | D.8 |
| a `$s0`/`$s1` pair exchanged, rest identical | F.10 (read the order with `tools/regalloc_order.py`), then F.4-F.8 |
| `$v0`/`$v1`/`$a1`/`$a2` caller-saved temps exchanged | F.9 |
| `addu a,b` vs `addu b,a` | E.5 (typed element address), then E.1 |
| load before or after `sll`/`addiu`; address computed early or late; `lui`+`lw` per use vs hoisted | E.2, E.3, E.4 |
| constant rematerialised per use vs hoisted in the preheader | G.1 |
| `lwc1` literal vs inline `lui`+`mtc1`; `adda.s`/`madd.s`/`mula.s`; `add.s`/`mul.s` order | H.1, H.4-H.7 |
| `ld`+`lwc1`/`sd`+`swc1` vs three `lwc1`; `lq`/`sq`; `$f12` held vs `$f20` saved | H.9, H.3 |
| reload after a store in retail, forwarded in ours | I.1 |
| `beql`/`bnel` in ours where retail has `beqz`/`bnez` | J |
| one `nop` short before `jr`; delay slots filled; `movz`/`movn`; `sd` saves | K.1-K.3 |
| an object-only `lui` run | E.4, G.1 |

## A. The body, before levers

### A.1 Wrong window **[new]**
Symptom: the parent window stops mid-loop, or a window starts with an unconditional `b` into another entry that nothing references (`jal`,
`j`, data word, or `lui`/`%lo` pair). Change: withdraw the landing entry via the boundary reconciler (P3 has
`tools/reconcile_function_boundaries.py`) so the loop belongs to its parent. Do not use "no references" alone: P4 measured 554 of 2,495
reference-free entries as already MATCH. P4: `0x00272B34`, `0x00272BD4`, `0x0027A350` (matching.md "wrong WINDOW"). ALLOWED.

### A.2 Audit the inherited body against retail **[new]**
Symptom: a "floor" at nd > 25, or a note citing many failed spellings. Change: re-derive from the disassembly. Typical hidden defects:
constants on one side only; stores to wrong fields; a fabricated call argument; a `default:` the switch does not have; array index width; m2c
typing a base `s16 *` so every stride doubles; Ghidra reusing one local for unrelated values. P4: `func_0027d970` 510 -> 0; `func_001dea90`
passed a record pointer where retail passes the summed weights; `func_0047e0f0` had an invented 5-argument RNG call. ALLOWED.

### A.3 A reloc-masked MATCH can name the wrong global **[new]**
`verify.py` masks relocations, so any symbol of the right kind compares equal. For each GP-relative symbol, the suffix must equal the retail
immediate (gp base for P3 is `0x7d2cf0`; absolute = gp + signed imm). Check absolute `lui` pairs the same way. P4: 26 wrong symbols across 24
MATCH functions; `effBlurFilterTickSlots*` (wrong GP datum after a sibling transfer); matching.md "A MATCH does not prove the right global".
ALLOWED (it is a correctness check).

### A.4 Defensive C is the commonest self-inflicted residual **[new]**
Do not add an initialiser retail lacks (`float alpha = 1.0f` added `lui`/`mtc1`), and do not add guards retail lacks (a bounds check, a `NULL`
test). A local left unwritten on a path that never reads it is ordinary C. P4: `func_0020bff0`, `func_0020c680`, `func_0020ce60`. ALLOWED. An
uninitialised *read* is not acceptable even when the bytes match (P4 `func_001d8cb0` order `(d < best)
|| first` is evidence of compare order only).

## B. Types, widths, signedness, return values

### B.1 `dsll32`/`dsra32` surplus or deficit **[new]**
Object has a `dsll32`/`dsra32` pair retail lacks: a local or parameter is too wide (`s64` holding 32 bits, shift 0) or too narrow (`s8`/`s16`
holding 32 bits, shift 0x18/0x10). Retail has the pair and ours does not: the opposite. Change the declaration to the width retail keeps. The
tell that a narrow type is real is a retail `andi 0xff`/`0xffff` on the same value. Read the paired deficit: a surplus here with an equal
`mtc1`/`lui` deficit elsewhere is one mechanism. P4: `func_001a2d70` 231 -> 25; `func_001f3bb0` `s16 i` -> `s32 i`, 12 insns long -> exact;
`func_003146f0`. P3 evidence: FUN_003fc540 757 -> 96 (W463, `tools/width_census.py`). ALLOWED. A shrink that deletes needed code is not a fix;
check the instruction count before and after. `dsll32 $r,$r,0x18/0x10` right after a `jal` is an `s8`/`s16` callee return; at entry it is a
narrow parameter; before a call it is a narrow callee *parameter*; all reachable with truthful prototypes (`func_003146f0`, the "s64
normalisation" family in `y_fclCombineDraw.c`). Closing it with a conflicting block-scope redeclaration is BANNED.

### B.2 `addiu $r,$zero,K` where retail has `daddiu` **[new]**
A constant that fits a signed 16-bit immediate, assigned to an **unsigned destination narrower than 32 bits** (`u8`, `u16`, unsigned
bitfield), emits `daddiu`. Signed narrow types, `u32` and 64-bit types do not. Detection: a repeated `andi $r,$r,0xffff` after every
arithmetic op is a `u16` local. Sub-rules: a `u16` counter with `sp60[n++] = v` keeps the mask on the index only (fused post-increment); the
unconditional-increment form is `for (...; n++)`; colour bytes in consecutive argument registers as `daddiu a2,zero,0xff` are `u8` components;
packed GS/GIF words are bitfields in a 64-bit word. Micro-test: `daddiu $sN,$zero,k` also appears with `opt_propagation off` and a copy
through another local. P4: `func_001e7ab0`, `func_001932f0`, `func_00209870`, `func_0038b1c0`, `func_0015d310` (hand-expanded signed modulo;
write `(s32)v % 2`); `docs/open_question_daddiu.md`. ALLOWED.

### B.3 Per-use masks: `andi` count and where it sits **[new]**
The number of `andi 0xffff` per iteration is a source choice: `u16 i; for (...; i++) sink(i)` gives two; `s32 i` with `sink((u16)i)` gives
one; `u32 i` with `sink(i & 0xffff)` gives one and `sltu`. Count retail's and note which operands carry them, then choose the counter type and
loop form. P4: matching.md "u16-mask propagation". `% 0x10000U` survives CSE separately from `& 0xFFFF` (`func_0023dff0`). ALLOWED.

### B.4 Retail re-masks at each call; ours hoists the mask into a saved register **[new]**
Retail: `move $s5,$a0` once, then `andi $a0,$s5,0xffff` before every call. Ours: `andi $s1,$a0,0xffff` once, `move $a0,$s1` per call, one
saved register more, frame one slot larger. Writing `f(arg & 0xffff)` or `f((u16)arg)` never fixes it. Declare the **callee's** parameter
narrow (`u16`/`u8`/`s16`/`s8`) and keep the caller's value wide: the mask becomes an argument conversion that is re-emitted at each call and
never enters CSE. Check retail's callee for a prologue extension; that is the evidence. Mirror rule: a *caller* parameter that is narrow gives
one hoisted mask. P4: `func_00311930`, `func_001de000` (`func_001dd1c0` count `u16`), `func_0012d630`, `TrackUpdateSlots` (`func_004938e0`,
needs `opt_common_subs off` as well). ALLOWED when the narrow prototype matches the callee's definition and every caller (lint H011 class);
BANNED when done with a conflicting block-scope redeclaration.

### B.5 Extern declared with the wrong return type **[new]**
A callee returning `f32` but declared `s32`, or with an empty parameter list (so `int` by default), makes b210 emit `mtc1`/`cvt.s.w` after
every call. P4: `extern f32 func_0044b868()` cost 171 words on `func_001c5500` (249 -> 78 once declared truthfully). When the census shows
`cvt.s.w` surplus, audit every extern the body calls against the callee's return register. ALLOWED (prototype audit). Unprototyped callers
also promote `f32` to `double`: 329 words on `func_00354ba0`. A K&R *definition* is acceptable only when it is the real signature of the only
definition and callers pass heterogeneous types (`func_001dbba0`, 222/222; CONDITIONAL). An old-style declaration that passes whatever is left
in a register is a fake ABI and BANNED.
Measured on b210 with a two-function test (`int f();` and `extern int f(float, float);`, each called `f(a, b)` with two `f32` arguments):
the prototyped call is a bare `jal` (the values are already in `$f12`/`$f13`), while the unprototyped call emits `swc1`/`mov.s` and passes
the promoted `double` in `$a0`/`$a1` - the floats leave the `$f12`- series entirely and a conversion runs first. So a K&R declaration is
truthful only for float-free calls; a callee that takes floats needs its typed prototype, and in a unity build one declaration per name
means the K&R form cannot be scoped to the call sites that leave extra registers unset (the Camp sprite fade views are the worked example:
making `FUN_001159f0` K&R flipped the 10 MATCH callers for exactly this reason).

### B.6 `sd` surplus before a `jal` **[new]**
Cause one: a callee with no visible prototype. Stack-passed arguments are stored 64 bits wide by default promotion. P4: `func_00263cb0` `sd
+42` -> `+6` by declaring the 14-argument `func_0025f430`. Cause two: `ld`/`sd` pairs walking a pointer are a copy loop with the wrong
aggregate width. Include header declarations when searching for a missing prototype (a scan that ignored headers reported 17 false positives).
ALLOWED. Integer arguments five to eight arrive in `$t0`-`$t3` (MIPS EABI), so a function can take eight int parameters without touching the
incoming stack; count `$t` registers read before they are written.

### B.7 Halfword/byte loads folded to a 31-bit range **[new]**
b210 proves an `lhu`/`lbu` value fits in 31 bits and deletes the `bltz` guard of `(f32)(u32)v`. No cast, local or helper brings it back (P4
`mdlAdvanceLayer` `func_00473b20`, `func_0019c0d0`, five spellings). If retail has the full unsigned recipe on a halfword load, the field in
retail's struct is a genuine `u32` and the `lhu` comes from elsewhere; start from the struct. ALLOWED (diagnosis).

## C. Calls and frames

### C.1 Frame first, registers second **[new]**
Compare the prologue: `addiu $sp,-N`, the `sq`/`sd` save set, and where `$ra` sits. P4 `tools/regsave_scan.py` found 39 of the top 60 floors
differed in the saved set. Cases: retail saves registers the body holds in memory (a value reloaded after each call); the body saves registers
retail recomputes at each use; a local array larger than its loop needs (`u8[20][4]` for 16 entries put the next local at `0xC0` and the frame
at `0x140` in `func_00256460`); a packet array `u8[48]` where stride is `0x40` (`func_0021a7b0`, `u8[64]`); a scalar written past its size
(undefined behaviour deletes the stores; declare the real aggregate: `func_002b0b10` 235 -> 358 insns). An exact frame struct at retail
offsets took `func_00330060` 726 -> 146 edits, **but** P4's own review note rejects placeholder `pad` members. ALLOWED for real aggregate
extents; CONDITIONAL for an unused local: needs the Megami frame-gap evidence (0.1). P3 candidate: FUN_00136750 (`-0x40` vs `-0x50`, identical
saved set). A spilled parameter lands at `+0xc`, `+8`, `+4`, `+0` packed from the top of a quadword in parameter order; a compiler temporary
or the root of a coalesced copy is a 16-byte object at `+0`. A lone `sw $a3,0x140($sp)` where ours is `0x14c` means retail copied the
parameter into a local that survived to the backend (`mdlUpdateHierarchyPose`, `parentMatrix = param_4;` before the node loop). A
struct-returning call inside an argument list gets a hidden slot between locals: assign each result to a named function-scope local declared
before the object that retail places it after (`func_002ba080`).

### C.2 Arguments materialise strictly left to right in parameter order **[new]**
Loads, constants, GP globals and saved values fill `$a0`, `$a1`... in the order of the callee's parameter list. Wrong order means the
**prototype's** parameter order is wrong: reorder the declaration (and the definition and every caller), not the call site. Integer and float
registers are independent, so moving one float parameter changes emission order without changing registers (`func_0025dd30`, moving exactly
one float closed it; groups of floats scored 14 and 20). A matched caller pins a callee's order only where the caller's own code would change.
Measure it. P4: matching.md "Argument materialisation", handoff 7a-bis, 7p. ALLOWED. **[in matching.md: only the pointer-first float case]** A
call inside an argument is evaluated first and parked in a saved register; an argument sharing operands with another is computed early
(`func_0033cc40`); an inline helper whose body declares and assigns a local forces its argument into the early loop (`func_001a7720`). A
constant both stored and passed is built once, early, in the argument register; if retail loads the argument first, its store used its own
literal (`func_00398350`).

**P3: the 5th-7th integer arguments travel in `$t0`-`$t2`.** Both sides of the call agree on it, so a callee that stores an incoming
`$t0` is reading argument 5, not a decompiler gem: `FUN_00115bc0` (`0x115bc0`) stores `$a3`->`+0x18`, `$t0`->`+0x30`, `$t1`->`+0x31`,
`$t2`->`+0x32`, and its caller at `0x12e850` sets `$t0=0x20, $t1=0x43, $t2=0x78` before the `jal`; `FUN_00115ad0` (`0x115ad0`) reads
`$t0` the same way (caller `0x11bc6c` does `andi $t0,$s0,0xFF` first). Integer and float registers stay independent, so a prototype may
hold seven integer parameters and three floats with no stack slot. The converse also holds: a callee that never reads `$a0`-`$a2` does
not prove those parameters are absent - `FUN_001159f0`/`FUN_00115ad0`/`FUN_00115bc0` overwrite `$a0` with 0 before their first `jal` and
never touch `$a1`/`$a2`, so `parent`/`resource`/`frame` are unconstrained by the body; settle them from the callers. Do not infer a
prototype's parameter count from one side of the call.

### C.3 Address and narrowing arguments are hoisted **[new]**
An argument expression with a conversion is evaluated before plain arguments: `(s32)&buf` and `(u32)p` land before the register moves; a
narrowing lvalue (`((u8 *)&x)[0]` into an `s32` slot) is a `u8->s32` conversion and is hoisted ahead of constants unless the callee parameter
has the same narrow type. Declare the slot with the type retail loads (`pointer`, `u8`) and drop the cast. P4: `func_002782c0` (nd 10 -> 0,
`char *` third parameter), `func_001c79f0` (7 -> 2), `func_0046ec70`, `func_002cacd0` (4 -> 0). ALLOWED. Making the other slots narrow costs
`andi` on `s32` values: narrow only the slot retail loads narrow.

### C.4 A cast at the call site moves one load **[new]**
`s32 sp4C` passed as `(u32)sp4C` is a conversion expression and is evaluated eagerly; declaring the local with the callee's type and passing
it bare restores retail's late `lw $t0`. Also `(u8 *)((u32)arg0 + 0x2D0)` puts `addiu $a0` first. P4: `mdlAdvanceAuxLoad` (`func_0047ce00`).
`schedule off` made it 2 -> 120. ALLOWED.

### C.5 Join copy keeps an unthreaded exit block **[new]; validated on P3**
Symptom: every conditional branch present and correct, but several `b` targets point at the final join in ours and at a shared `b` in retail;
ours is shorter by the dead blocks. b210 threads jump-to-jump. It does not thread through a block that holds a copy the allocator later
coalesces away. Change: let the inner switch or arms assign a join value and copy it into the live variable after the construct (`value =
joined;`), or walk a block-local pointer copy (`scan = node;`) instead of the source. Do it at the construct that owns the extra block.
Variants: separate `work` from `result`, assign `result = work` at the tail of every arm, return once (`EffBattleCreateFromRecord`
`func_004b53c0`, 2 -> MATCH). Diagnostic: putting a `return` in one arm fixes targets but adds a `move` and a `b`; the extra `move` means both
arms must assign the same variable. Inverse: if retail duplicates the suffix, do not factor it into a common tail. P4: `func_00162e10` (9 ->
1), `func_0028ad90` (matching.md "branch-only block is a coalesced copy"). **P3: `FUN_003f0d60` (`fclShopMisc.c`) MATCH** (commit a8a4fb11d).
CONDITIONAL: both names must carry real roles (arm value vs final value) and no dead store; cite the retail block that proves it. A pure alias
with no role is a dummy variable.

### C.6 Entry parks and prologue copy order **[new]**
Parameter copies are emitted in ABI spill/first-use order and no spelling moves them (`func_0028fc40`: five `move`s in the wrong order,
colouring exact: floor). But `move $s6,$a0 / mov.s $f21,$f12 / mov.s $f20,$f13 / move $v1,$a1` interleaving is not a floor: it is the
**declared parameter order** `(ctx, x, y, text, ...)` (`func_0020e420`). Callee prologue copy order equals declaration order (`func_002ba080`:
move `f32 depth` ahead of `s32 layer`). ALLOWED. Named copies (`context = arg0`) turn a park into a statement and lose its position.

### C.7 Keep a known local callee static; `auto_inline` **[new]**
An `extern` declaration makes b210 preserve every live caller-saved value across the call. A `static` callee in the same TU lets register-use
analysis keep untouched `$t`/FPU argument registers: `mdlBlendVec4Tracks` (`func_0047f4d0`), `$s0`/`$f20`/`$f21` saves removed, frame `0x50`
-> `0x30`. Move the whole helper/caller cluster; never `static` a symbol another object references. `#pragma auto_inline on` kept a standalone
copy while inlining into its caller (`func_001b13c0`/`func_001b1450`); restore `off` after the cluster. CONDITIONAL (evidence: retail frame
and saved set of the caller). P3 negative: marking `evtMenuMoveListCursor` static did not make `$a2` survive for `evtMenuChoicePage`.

**Keep a deliberately out-of-line call with scoped `#pragma dont_inline on`.** The model packet update (`002850f0`) calls the animation table resolver at `00285534`, while other functions in the same unit inline it. The typed body with `auto_inline off` or `inline_depth 0` still inlines the resolver (nd 1,200 / 1,548 bytes). `dont_inline on` scoped to the caller retains the `jal` and matches the 1,404-byte body, without changing the callee or neighboring functions.

### C.8 `-inline auto` as a unit flag: measured on `nmCmdList.c` (adopted) and `comuData.c` (not adopted) **[new; measured P3]**
Retail inlines a callee only when it is defined EARLIER in the same unit and is small; a later-defined callee stays a `jal`. That is what
`-inline auto` does (`config/cflags.txt`, unit flag, not `#pragma auto_inline`, which changed nothing here). Measure it per unit with every
function compiled both ways (`tools/verify.py FILE --json`, with and without the cflags entry) and diff status per address; `-inline smart`,
`deferred`, `all` and `auto,level=8` gave the same result as the default or as `auto`, `auto,deferred` lost 19 MATCH.
- **`src/nmCmdList.c`: adopted.** 56 MATCH default, 56 with `-inline auto`, no function lost, and the plain-call spelling of three functions
  matches only with it: `FUN_003c6e10` (`FUN_003c6d80(ctx) & 0xfffffff`; the default needs a duplicated body with a second temporary),
  `nmMesWindowLatchAnimAux` (calls `nmMesWindowCurrentAnim`, defined earlier) and `FUN_003c7990` (inlines `nmMesWindowLatchAnimAux` and
  `nmMesWindowCloseCurrent`; 260 -> 500 of 512 bytes, still NONMATCHING: retail keeps a separate branch stub for `case 0`). The negative
  controls agree: callees defined later (`FUN_003c7d50`, `nmMesWindowCurrentAnim` from `FUN_003c74e0`, `FUN_003c6f80` from `FUN_003c6b70`) and
  large earlier callees (`FUN_003c6b70` from `FUN_003c7000`) stay `jal` in retail and in ours. Inlined early-return callees must be written
  with early `return`s: a `result` variable merges the exits and the object comes out 76 bytes short.
- **`src/comuData.c`: not adopted** (measured on the unit as it was: its nm list half, 30 of the 38 functions, is `src/nmlist.c` since boundary-1). 38 MATCH default, 37 with `-inline auto`: `nmListAppendNewNode` is lost (it calls `nmListAllocNode` with a `jal` in
  retail, ours inlines it). Yet `FUN_003c4650` contains `nmListAllocNode`'s body inline (same `K_Assert` line 0x60), so the retail unit is not
  uniform: keep the default flags there and write the body out in `FUN_003c4650`.
- **`src/Main/Battle/Data/datCalc.c`: not adopted.** 120 MATCH default, 117 with `-inline auto`: `FUN_00301690`, `FUN_00302c50` and `FUN_00302d40` are lost because
  they call `datCalcSetPackedBuffLevel`/`datCalcSetPackedBuffTurns` (defined earlier) with a `jal` in retail and ours inlines them. Retail inlines those same two callees into
  `datCalcAddBuffLevel` and `FUN_00301540` (the assert lines 0x438/0x455 of the callees appear inside them) but only through a first-level call; the nested copy in
  `FUN_00301690` keeps the `jal`, which fits the auto-inline depth limit only if `FUN_00301690` calls `FUN_00301540` and not the callees. Written that way
  (`FUN_00301540(unit, i)` in `FUN_00301690`) `FUN_00301690` still matches under the flag, `FUN_00301540` reaches nd 8 and `FUN_00301750` nd 27, but the
  large NONMATCHING functions grow 2-3x (`FUN_00303130` 10272 -> 23724 bytes against retail 10304), so the unit as a whole is not compiled with the flag. The inlined
  callee bodies stay hand-expanded in `datCalcAddBuffLevel`, `FUN_00301540` and `FUN_00301750`. `inline` on the callee itself makes it vanish (`NO_SYMBOL`).
- **`src/nmSequence.c`: not adopted.** 19 MATCH default and with `-inline auto` (no function lost, none gained). Retail inlines `FUN_003c53e0` into `FUN_003c5490` once (the
  finished-node move) and calls it once (`FUN_003c5240` and the delayed-to-running move); under the flag `FUN_003c5490` inlines both sites (752 bytes against retail 720,
  default 576). The callee is defined before `FUN_003c5490` in both cases, so the flag does not explain the mixed result.
- **`src/comuSasoi.c`: not adopted.** 11 MATCH default, 10 with the flag (`comuSasoiMakeInvitation` lost: it calls `comuSasoiIsDateTaken` in retail). `comuSasoiPickNextFreeHoliday` and `comuSasoiPickRandomInviter` contain
  `comuSasoiIsDateTaken`'s loop inline; a `static inline` copy of the loop gives 280 bytes for `comuSasoiPickNextFreeHoliday` against retail 272, not a match.

### C.9 `$v0` untouched from a call to the `jr`: the function returns that result **[measured P3]**
Symptom in a `void` draft: retail keeps a call's result in `$v0` across branches, uses it from there (`sw $v0,..`), and copies it into
another register only where a loop starts to modify it; ours copies it right after the call and uses the copy. Check retail from the call
to the `jr $ra`: if nothing writes `$v0` again, the result is the function's return value, the allocator keeps it in the return register
and the loop needs a cursor of its own. `FUN_003c5fa0` (`nmCmdList.c`): `NmNode*` return, `return next;`, separate `cursor`, 6 -> 0;
the callers ignore the result. Declaration orders and every knob leave a `void` draft where it is.

### C.10 An argument loaded ahead of the ones before it has a conversion: a typed local, not a cast **[measured P3]**
C.3 for a plain value: `FUN_003c53e0(&ctx->list, delayedNode->id, node)` loads the id after `&ctx->list` in one caller (MATCH) and
before it in another. The second caller passes the id through a local of the other signedness (`s32 id = delayedNode->id;`), which
makes the argument a conversion and hoists it (`FUN_003c5490`, 2 edits). Look for the local before reaching for a `(s32)` cast at the call.

## D. Control flow

### D.1 Where the early `return` goes decides the layout **[new]**
Retail's `bne` lands on a `b`/`move $v0,$zero` pair after the inner test, not first and not last. Trailing `return 0` puts it last; early `if
(x != 1) return 0;` puts it first; the shape that matched is an `else` on the **outer** test with the inner test nested above it. A residual
called "branch layout" is usually arm placement. P4: `func_003c1bd0` 20 words -> 0 (measured: trailing 20, early 10, `goto zero` 20, result
variable 29). ALLOWED.

### D.2 `break` vs `return` at the final switch **[new]**
When the function ends `switch (...) { ... } return 0;`, early exits written as `break` branch to the shared `move $v0,$zero`; each `return
0;` emits its own `move; b`. Only where nothing follows the switch but the return. P4: `func_0018a200` 733 -> 706, `func_0017f490` 847 -> 837.
ALLOWED.

### D.3 Condition shape: nested `if` vs `&&`, ranges, two tests **[new]**
b210 CSEs an `&&` chain into one test but does not merge nested `if`s; retail's doubled `beqz` comes from nested `if`s. `x == -1 || x == 0`
(any adjacent pair `K`, `K+1`) is folded to `addiu; sltiu $at,2; beqz` (3 insns); retail's four (`beq`, `nop`, `bnez`) need two separate tests
branching to a shared body (needs `goto`: CONDITIONAL, one per site, cite the retail four). A boolean computed as a value (`sltu` on each
operand, one `beqz`) is a small `static inline` returning `a != 0 && b != 0`. P4: `TrackUpdateSlots` (`func_004938e0`), `func_0018a200`.
ALLOWED / CONDITIONAL (goto).

### D.4 Switch test order is REVERSE written order **[corrects matching.md]**
matching.md says mwcc emits compares in numeric-ascending order and a higher-case-first dispatch is unreachable. Measured against b210: **the
last-written case is tested first**; numeric value has no effect; a `default:` between cases does not change it. Retail testing 2,1,0 means
the source wrote `case 0` before `case 1` before `case 2`. An `if/else if` chain tests in written order with `bne` fall-throughs; the two are
distinguishable in the object. `case a: case b:` shares a body (an `||` of two equalities is two fall-through cases, not a compound test;
`func_001d1f30` 413 -> 399). The reversal covers every label, including those inside a group (`func_00463930` 182 -> 155). P4:
`func_0019fc70`, `func_00198dd0`, `func_00287360` (573 -> 163). ALLOWED.

### D.5 Descending compares with ascending bodies is a `switch` **[new]**
`beq 2; beq 1; beqz 0; b default` then bodies in ascending order is switch lowering; no chain reproduces it. If reversing a chain helps but
does not close, it is a switch. Arm count is not the discriminator: a three-way with a default appears at two arms. P4: `func_00288af0` 409 ->
104; `func_001441e0` 47 -> 34 (exact 567/567); `func_001fc630` 446 -> 311. Not universal: `func_001b2380` got worse. Measure both directions
with the instrument that produced the positive. ALLOWED.

### D.6 Jump-table switch: match the table's layout order **[new]**
For a table switch, retail's case order is the order of the entries' arm addresses, not ascending. P4: `func_0023a6b0`, reordering cases 8-15
to 9, 8, 10, 13, 11, 15, 14, 12 per `jtbl_00747C40` was worth 824 edits alone. Read the table (`sltiu` bound = entry count; sort case values
by arm address; the most common address is the default). An empty `case 8: break;` shows as a table entry equal to the default and a bound one
larger. A matching body does not prove a matching table; relocation masking hides permuted `R_MIPS_32` entries. Blanket-sorting a switch that
is already in the body is a loser. P4 `tools/table_order.py`. **[in matching.md: only the "table not proven by body" half]** ALLOWED.

### D.7 Switch details **[new]**
`if (v >= 0) { switch (v) {...} }` keeps retail's `bltz` before the dispatch (handoff 7a micro-tests `f_guard`; no operand type or
optimisation level produces it alone). If retail's dispatch is an inline `bne` after each arm with arms sharing a return, it is an `if/else
if` chain, not a table (`jtbl_` in the retail asm tells). A `default` body that retail places between the chain and the first case conflicts
with reverse-order emission: that is the residual, not a lever. `case 1: default: return;` folds an early-return arm into the trampoline
(`func_001b1280`). ALLOWED; confirm the signed type and range from retail before adding the guard.

### D.8 `slti $at` vs `slti $vN` **[in matching.md, as a wall; corrects matching.md]**
It is reachable. The register is chosen by the spelling and by whether the branch is an `if` skip or a loop back-edge / early return:

| written | `if (c) body` | back-edge, `if (c) return` |
| --- | --- | --- |
| `x < k` | `slti $at`, `beqz` | `slti $vN`, `bnez` |
| `x >= k` | `slti $vN`, `bnez` | `slti $at`, `beqz` |
| `x <= k-1` | `slti $at`, `beqz` | `slti $at`, `bnez` |
| `x > k-1` | `slti $at`, `bnez` | `slti $at`, `beqz` |

`<=` and `>` always use `$at`; `$vN + beqz` is the only combination never observed. Apply to the single comparison feeding the differing row:
P4 applied `>= K` -> `> K-1` to eight other bodies and made five worse. Operand swap (`a < b` as `b > a`) is a separate lever. Unsigned forms:
`< 1U`. Not for the register-register `slt $at,$zero,$aN` loop guard. P4: `func_0025d7e0`, `func_002480e0`, `func_00356870` (10 -> 0),
`func_0018c7e0` (`dungeon <= 5`), `func_001dea90` (`random <= (s32)total`). ALLOWED. P3 residual: `datSocial` `datRegisterDayEvent` (documented as a
wall).

### D.9 Boolean-result tail layout **[corrects matching.md]**
matching.md calls "0-block before the 1-block" a wall. It is reachable: it appears when the `1` return is a labelled block written after
`return 0`, reached by `goto`; `return` inside the loop inlines the constant at the branch site. Block order follows written order.
CONDITIONAL (`goto`, one per site, cite retail's block order).

### D.10 Statement-level order **[new]**
A compound assignment evaluates its right side first (`*(s16*)(p+0x35A) -= *(s16*) (p+0x35C)` loads 0x35C first; `func_00454640`). Writing the
field then testing the field keeps `subu; sh; dsll32; dsra32; bgez`; testing a local first extends early. `goto` out of a case puts a store on
the branch path (`if (state == 3) { p->state = 3; goto do_state3; }`). Compare operand order decides load order (`*(u16 *)(unit+0x728) !=
*(s32 *)(work+j*4+4)` loads the word first; `func_001679d0`). ALLOWED. Float: `!(ang <= 180.0f)` and `ang > 180.0f` give different polarity
(`c.ole.s`/`bc1t` vs `c.olt.s`/`bc1f`); keep the NaN-safe double negation when retail has the former (`func_0046a7f0`, `func_0016bdd0`).

### D.11 A two-way constant result: one result variable, not a `return` per arm **[measured P3]**
Retail: `beqz $v0,L; move $v0,$zero; b EXIT; L: li $v0,1; b EXIT` for every "A or B" choice of a selector function. A source with a
`return` in each arm does not give that: MWCC rewrites `if (c) return A; return B;` (also with `else`, a ternary, or an inline helper with two
returns) into a conditional value, which for an integer result is `sltu`/`xori` (or `xori`/`sltiu`) and for an enum, pointer or float result
is the two constants joined ahead of a second jump (`b JOIN; ...; JOIN: b EXIT`). It leaves the pair alone only when the block holding the
test has exactly two predecessors (after `if (a && b) return 0;`, or as the body of `if (x || y)`; one, three or twenty predecessors are
rewritten), so such a function looks half right and no pragma changes it (22 tried). Write what the siblings do: one `result` local,
`if (c) { result = A; } else { result = B; } break;` in each arm and a single `return result;` after the `switch`. `K_Support_GetIdleAnimId`
(`k_support.c`) 461 edits -> 0 and `K_Support_GetFidgetAnimId` 291 -> 0 with this and direct `gMtScene->fldMajorId` reads per term (retail reloads the
pointer after each call and the minor id in every `&&` term; `major`/`minor` locals fold the repeated tests). The standalone harness is
`build/f2c/lab.py` (compile a scratch file with a unit's flags and print each function).

### D.12 A direct jump is a jump of the source: b210 does not thread through a test **[measured P3]**
Symptom: retail branches from inside one region straight into another (a test in the middle of a block that jumps into a later block; a loop
body that leaves to a label beyond the loop's own exit), or repeats a loop's test after the loop with a branch that can never be taken. b210
chains a branch to an unconditional branch (C.5) and nothing more: it never folds a test along an incoming edge. `python
tools/jump_thread_lab.py` checks it on the compiler with pairs of functions (structured form / the same flow with the direct jump): a state
value assigned per arm, a flag set in one arm and an inline predicate with an early return each keep the store and the test at the join (+6
instructions), a second test of the guarding condition is a second branch on the shared `andi` (+2), and a `break` followed by a re-test of
the loop condition lands on a recomputed `sltu` (+1), while a jump out of the body plus the re-test gives `sltu; bnez back; bnez forward` on
one compare. So do not look for the structured form the compiler "would have turned into" the jump: there is none. First rule out the three
structured sources of a direct jump, each visible in retail: a backward branch enclosing the site (a loop and a `break`/`continue`, even one
that cannot repeat), a jump-table entry at the target (a `case` and a fallthrough), and an inline's `return` (it jumps to the statement after
the call, and a returned value is tested there). What is left is a `goto`: the shared-exit label when one is enough, and a reviewed second
label otherwise (CONTRIBUTING.md, `config/goto_allowlist.txt`). A test retail repeats is written as a test, with its address.
`K_FldEvent_UpdateFldEventTask` (`k_event.c`, 20,304 B) 24 edits -> 0: `goto swing` from the target test (0x001C8DCC -> 0x001CA5A8) and
`if (flagIndex < flagCount) goto noFldHit;` after the required-flag loop (the never-taken `bnez` at 0x001C9DF0). Measured there: the `||`
block with a second pad test 17 edits, a state value 648, a per-arm flag 22, an inline predicate 20, a loop `break` 27, no re-test 28, a `!=`
re-test 1, a visibility flag for the third guard 34.

**Extension: the back edge of an irreducible loop.** A backward direct jump is normally a loop statement (`00438010`). It is a `goto`
only when the loop it closes has two entries, which no C loop can express: `mdlStreamAdvance` (mdlManager.c, nd 1 -> 0) is a state machine
whose decode retry jumps back to the wait inside the state-1 block (0x0031B3C0 -> 0x0031B378) while case 2's jump-table target (0x0031B394)
lies inside that loop; `state = 1; continue;` re-enters the dispatch instead (b210 does not thread through a jump table either). The entry
in `config/goto_allowlist.txt` names both loop entries. Show the two entries from the binary (a jump-table target, a label reached from
outside) before proposing this; a backward jump with one entry still needs its loop (project ruling).

### D.13 `x == 0 || x-- == 0`: a direct jump into the body plus a written second test, without a goto **[measured P3]**
Symptom: `beqz T, BODY; addiu v0,T,-1; sh v0,..; bnez T, SKIP; BODY:`. The zero test jumps straight into the block and a second test
of the *same register* follows the decrement. `if (t != 0) t--; if (t == 0) {..}` branches to the retest instead (D.12), if/else
has no second test. The short circuit `if (timer == 0 || timer-- == 0)` is exactly retail: the first operand's true edge enters the
body, the post-decrement stores `old - 1` and tests the old value. `FUN_003c5490` (`nmSequence.c`), both countdown loops, 4 -> 0 with no
goto. Try the `||`/`&&` spelling of a D.12 site before asking for a label.

## E. Addressing and operand order

### E.1 Commutative `addu` operand order **[in matching.md, partly; corrects matching.md]**
For a typed array or record element address (`p->arr[i]`, `p->rows[i].f`) read E.5 first: the cause and the plain-C fix are measured there. The levers below are the older, broader list:
1. **Route through the file's existing inline helper** that the sibling sites already use (`static inline u32 f(u32 offset, u32 base) { return
   offset + base; }`). A call boundary fixes which operand is live first; ten single-expression respellings could not. P4: `func_00242990`
   (813 insns, one word) MATCH. P3 evidence: `tools/residual_classify.py` COMMUTATIVE_SWAP -> helper, four MATCHes (W445-W446). ALLOWED when
   the helper already exists with real uses; CONDITIONAL for a new helper (must be reusable and defined once, with a `measured` note; a helper
   created for one site is a one-off wrapper).
2. Raw byte-offset form `*(T*)((int)base + i*4 + off)` gives `base + index`. **[in matching.md]**
3. Name the scaled offset: `s32 off = index * 12; p = (u8 *)(off + (s32)base);` gives `index + base` (`h_campStatusUpdatePersonaListRecords`,
   `mdlSetAttachedSlotValue` `func_0047adf0`, both 1 -> 0). **[new]**
4. Hold the base as `u32`/integer so the offset is the first operand; spell `(u32)base + j * 12 + 0x290` (`func_0019c0d0`, `func_001265a0`).
   **[new]**
5. Pointer-typed base plus subscript (`u8 *base; base[i*0x14+9]`). **[in matching.md]**
6. Inline pointer copy `(m = mdl)->attachedWpns[i]`. **[in matching.md]** CONDITIONAL: a self-assigned copy with no role is a dummy variable.
7. Named temp for the scaled index. **[in matching.md]** BANNED: comma struct-copy `(0, p[i].u).member` (comma trick; listed in matching.md as
   a lever). When both operands are already in fixed registers it is a floor.

### E.5 Typed element address: base first only when the address is a value **[new]; compiler-traced**
Symptom: retail has `sll v0,i,N; addu v0,base,v0; lw/sw/lhu D(v0)`; ours has `addu v0,v0,base` for the same typed `p->arr[i]`, `p->rows[i].f`,
`*(p->arr + i)` or `rowList[i]`. **Rule (b210 `-O2`): a member array or record array at a nonzero offset, indexed and dereferenced in one
expression, is selected as `ADD(ADD(p, disp), scaled)`; the left operand is a register-plus-displacement descriptor and the selector emits the swapped
`addu D, scaled, base`. If the same address is first a standalone pointer value it is built as `ADD(ADD(p, scaled), disp)`, both operands are plain
registers and the selector emits `addu D, base, scaled` with the displacement folded into the access.** Signedness, width, `for`/`while`,
counting direction, parameter vs local vs global base, `#pragma` and `*(a + i)` / `i[a]` spellings do not change it; only whether the sum is a value does.

**Trace (b210, `mwccps2-debugger` experiment `experiments/p3_addu_member_offset`, GDB breakpoints on `SelectAddOrAddressExpression` 0x004a3610).**
The ADD subtree the selector receives, and the branch that emits the `addu`:

| source | tree at the selector | branch | emitted |
| --- | --- | --- | --- |
| `p->arr[i]` (`arr` at 0x24) | `ADD(ADD(p,C), SHL(i,2))` | left tag 2 (reg + 0x24), right tag 0 -> `direct-fallback` 0x4a3e02 = `emit(addu, D, right, left)` | `addu D, idx, base` |
| `u32 *q = &p->arr[i]; *q`, `u32 *q = p->arr + i;`, `return &p->arr[i]`, `f(&p->arr[i])` | `ADD(ADD(p, SHL(i,2)), C)` | both tag 0 -> `BuildThreeOperandPCode(addu, left, right)`, then tag 3 folds `C` | `addu D, base, idx` |
| `p->arr0[i]` (`arr0` at 0) | `ADD(p, SHL(i,2))` | both tag 0 | `addu D, base, idx` |
| `static inline u32 *slotOf(Work *p, s32 i) { return &p->arr[i]; }` with `*slotOf(p, i)` | as the pointer-local row | both tag 0 | `addu D, base, idx` |

The tag-2 path takes the structured (base-first) form only when the tag-2 register is a *physical* register other than `$sp` (id < 32 and != 29,
`[0x635b34]=32`, `[0x63731e]=29`); a parameter copy (`dmove r32,$a0`) or an `$sp` array is always the swapped fallback. All stages after `codegen_entry`
keep the order (the debugger's `earliest_pcode_divergence` is `codegen_entry`; allocation only renames).

**Source spellings** (each measured on a reduced `Work { u32 flags; u32 pad[0x1d]; u32 handles[5]; s32 n; }` unit and on the functions below):

| spelling | result | status |
| --- | --- | --- |
| `u32 *slot = &w->arr[i]; ... *slot` / `slot->field` (element pointer local, declared next to its use) | base first | ALLOWED when the pointer reaches more than one access or a real record role (`BcmPersonaRow *row`); CONDITIONAL when it is a single-use handle: cite retail's base-first `addu` and this trace in the comment |
| `T *e = w->arr + i;` | base first | same as above |
| `static inline T *rowAt(W *w, s32 i) { return &w->rows[i]; }` and `rowAt(w, k)->f` at each use | base first, address recomputed per use (no CSE across stores, as retail) | CONDITIONAL, E.1 helper rule: defined once, used by several functions, real name; needed when the address must be formed *inside* an argument list or reloaded at every use |
| `w->arr[i]`, `*(w->arr + i)`, `*(&w->arr[i])`, `(&w->arr[i])[0]`, `s = &w->arr[0]; s[i]` (the displacement stays on the base value), `i[w->arr]`, `u16`/`s16`/`u32` index, `T = p->arr[i]` into a local | index first | n/a |
| `(u8 *)p + 0x24 + i*4`, flat `u8` cursors, `((T *)p)[...]` over raw bytes | base first | BANNED (raw offsets) |
| `T *hs = w->arr; hs[i]` hoisted outside the loop | base first but adds a saved register and a hoisted `addiu`; not retail | n/a |
| pragma sweep over `opt_strength_reduction`, `opt_common_subs`, `opt_propagation`, `opt_lifetimes`, `opt_unroll_loops`, `opt_dead_assignments`, `opt_cse`, `peephole`, `scheduling` | no change | n/a |
| `#pragma opt_loop_invariants on` | flips the load-in-loop `addu` only by hoisting the invariant (`addiu`), changing the instruction count; stores outside loops unchanged | CONDITIONAL (section J), rarely exact |

**Placement caveat.** The pointer must be defined where retail forms the sum. In `FUN_002024B0` the row id is an argument of a nested call after the
`(s8)(i == 0 ? 6 : 0)` argument is evaluated, so `BcmRow *row = &p->rows[i];` at the top of the loop body materialises early (`addiu`, nd 151) and the
accessor form `func_0030bb40(bcmListRow(p, i)->id)` is the one that matches. Order of two element-pointer statements can matter (`FUN_00203C30`: `row`,
`handle`, store, then `persona`, store; the other order scored nd 33).

**Results.** Reducer and trace: `experiments/p3_addu_member_offset` and `selector_trace_gdb.py` in the `mwccps2-debugger` checkout. Every rewrite below was probed with `tools/probe_variants.py`, landed only on `tools/verify.py` MATCH with no sibling changing status, and passes
`python tools/plausibility_audit.py --gate`:

| file | functions (retail address) restored |
| --- | --- |
| `src/Main/Battle/Cmd/bcm_main.c` | 0x00202A10, 0x00202BC0, 0x00203030, 0x00203360, 0x00203410 (plus `(u16)` item id: retail `lhu`), 0x00203850, 0x00203990, 0x00203B70, 0x00203C30, 0x00203DE0, 0x002060B0, 0x00206170, 0x00206310, 0x00206EB0, 0x00206F70, 0x00207010 (element pointers); 0x002024B0, 0x002025E0 (`bcmListRow` accessor + `record[3]` for `DAT_007ce3f8`); file 70 -> 88 MATCH |
| `src/Main/Battle/Panel/bp_tex.c` | 0x0021F0C0, 0x0021F150 |
| `src/Event/Fcl/fclCombine.c` | 0x003D4CD0 |
| `src/Event/Fcl/fclShopMisc.c` | 0x003F5AB0, 0x003F5D10 |
| `src/Script/scrComuCommand.c` | 0x0035FDB0, 0x00360110 |

`datClaimDayEventRewards`: two single-use element pointers (entry id and count slots) landed under the CONDITIONAL row: retail adds base-first at 0x001730f4 and 0x001730fc.

**Not closed (measured).** These carry a different residual and keep `NONMATCHING`:
- *Reverse direction (retail index first, typed source base first):* `btlVoiceInitMixRaidPacket` (`btlVoiceInitMixRaidPacket`: `voiceId + entry` then `entry[-272]`; four respellings nd 15-59), `FUN_003F5830` offset 252 and
  `FUN_0040B3A0` offset 512 (`((FclShopSkillRow *)gp_ptr + idx)->element`: retail is the flat `u8 *` form `g[idx*14 + 2]` where the displacement sits on the index side; typed cast
  subscript, `+`, a row pointer and an operand swap all stay at nd 3 / 1). A typed spelling puts the displacement outermost, which is exactly the base-first form, so these need the raw byte Same floor in `datCalc.c`: `datCalcRollCureBadStatus`, `FUN_003086f0`, `datCalcGetPhysicalAttackStat`, `datCalcGetWeaponAttackVariant` (`((BtlSkillData *)DAT_007ce3f8)[(u16)id].f`, `table[id].stats[..]` through `iGpffffb720`: retail `addu idx, base`, typed source `addu base, idx`; nd 1-6).
  form and stay a floor.
- *Partly closed:* `fclShopMiscBgManagerSetLayout` (retail base first on both reads of `layout->def[i]`, base reloaded and the scaled index held in `$s0`): a `def = &layout->def[i]` pointer for the call argument
  takes nd 4 -> 2; the second read re-derives `layout->def[i]` after the call and has no single-use pointer to hang the rule on without a duplicate local, so it stays `NONMATCHING`.
- *Integer add canonicalisation:* `FUN_003F5830` offset 464 (`node->element * 2 + row`: retail `addu t0,v0,s1`; both operand orders compile the same).
- *Different residual:* `FUN_00203630` (constant argument placement after an `lh`, addu already equal), `FUN_00202010` (nd 216), `fclShopCompleteRequest` (offset kept in a register), `func_00221b60`.

### E.5a Index-first `addu`: the integer address is the original idiom **[measured P3; project decision]**
Symptom: retail `addu D, offset, base` (offset or index operand first) where every typed spelling (`p + i`, `i + p`, `&p[i]`, `&p->arr[i]`,
an element-pointer local, any pragma) compiles `addu D, base, offset`. MWCC canonicalises a typed pointer sum to base-first; only an
integer sum keeps the source operand order. Measured on the `itfMesCmdData` stream helper (`ctx->pos + (s32)ctx->stream`, 24 MATCH consumers
in `itfMesManager.c`, both typed orders lose all of them) and the koma walks in `mt_misc.c`; P4 uses the same spelling in `cmmScript.c`,
`cmmMisc.c` and the `cmp*` units. So the integer form `(T *)(offset + (s32)base)` is accepted as the original source when:
1. the integer operand comes first and the cast pointer second (retail's operand order; `(T *)((s32)p + off)` stays banned, because the typed form
   reproduces that order);
2. the result is a typed pointer and the offset is one real index or offset variable, not a constant (a constant is `raw_offset`);
3. the line carries a same-line `/* addu order: <typed spellings tried, nd> */` comment. `plausibility_audit` flags the form without it.
The E.5 "reverse direction" floors above (`btlVoiceInitMixRaidPacket`, `FUN_003F5830` offset 252, `FUN_0040B3A0`, the four `datCalc.c` readers) are
recovery candidates under this rule.

### E.9 A global pointer to records is a typed pointer: index it directly **[new; measured P3]**
Symptom: a Residual says retail "keeps the record offsets as integers across the loop and re-reads the file base per cell" and the typed spelling
(`current = &((Record*)file)[index]; current->field[i][j]`) hoists neither. The base was declared `void* file` (or a byte buffer) and cast at every use. Declare it as
`Record* file` and write every access as `file[index].field[i][j]` with no record pointer local: b210 then re-reads the global pointer at each access and keeps
`index * sizeof(Record)` as an integer (`K_FldFilter_Main`, `k_fldFilter.c`, 183 -> 92 edits from this alone, 0 with the rest of the order levers). A local record
pointer caches the pointer across the calls, which retail does not. Check this before calling an offset form raw.

### E.6 Kosaka field units: E.5 results, size-argument order, `-inline auto` **[measured P3]**
`src/Kosaka` restored with element-pointer locals (`void** slot = &work->queuedStreams[i];`, `FldrcRes::entries[i]`, `ResrcVecParam* chosen = &output[j]`) closes the base-first `addu` in
`FUN_001a9470`, `FUN_001a8db0`, `FldRc_ScaleSurfaceProps`, `FldRc_ScaleMaterialColors`, `K_FldUnit_PickPartySpawnMarkers`. When the pointer has several uses the compiler keeps `base + disp` as one value (`addiu a0,v0,0x11c`) where retail folds the displacement into each access
(`FldRc_Destroy`, `FldRc_RotateY`, `K_FldUnit_ShortenReaperLimit` keep `NONMATCHING` for that).
- **Size arguments**: retail loads a size argument *before* the constant ones (`lw a1,size` ahead of `addiu a0,1`; `lw a2,size` ahead of the pointer arguments) for `memcpy`/`RwCalloc`/`scrCreateTaskFromScriptMemory`. That is the
  hoist of a conversion expression (C.3): the callee parameter is signed in retail. Measured: `func_00521250(void*, const void*, s32)` (k_unit/k_fldCamera local declaration) matches `func_001d4290`; `gFldScrSize` as `s32` matches
  `func_001c5d80`; `RwCalloc(RwUInt32, RwInt32, RwUInt32)` and `memcpy(.., s32)` match the k_data pack loaders, but the global `memcpy` change regresses `FUN_0035bc00` (register swap) and the `RwCalloc` change breaks
  `h_camp`/`h_dbprt`/`k_draw`/`k_sceneDraw`/`k_sequence`, which store `&rwGlobals.memFuncs.RwCalloc` in `u32`-typed pointers. Neither landed; `func_001b81f0/8710/8960`, `func_001b8b40`, `func_001d7260`, `func_001e6d50`, `func_001e7290` stay `NONMATCHING`.
- **`-inline auto` on `k_sceneDraw.c`**: 60 of 61 MATCH functions are unchanged, `sdkLboxSetRequest` is lost (it keeps the `jal` to the earlier `K_SceneDraw_SetKskWindowRequest`), so the unit is not uniform and the flag is not adopted.
- **Rotated tail**: two separate compares sharing a body (`type == 3`, then `type != 4`; `rcResCount > 0` tested below its body) need `goto` (D.3); b210 folds the `||` form to `sltiu`. `K_Cmd_CREATE_FLD_MDL_SYNC` and `K_FldCamera_SetType` stay `NONMATCHING`.
- **Wrong globals behind `_abs` aliases**: `K_FldFrame_DrawSortedTransNodes` read `D_007D2D60_abs` but retail loads `rwGlobals.currCamera` (0x960070) and keeps `&rwGlobals.device.setRenderState` in a register; typed it matches (A.3).

### E.7 Element address with several accesses: form it as a value at the first access only **[new; measured P3]**
Symptom: retail `sll; addu D, base, scaled` (base first) and then two or more accesses that fold their own displacement into `D`
(`lbu 0x3b4(D)`, `lw 0x3b8(D)`), with no `addiu` for the element address. The plain subscript at every access gives index first (E.5);
an element pointer used for every access gives base first but materialises `base + scaled + disp` as one `addiu` and loads at offset 0
(the E.6 "several uses" residual). **Change:** form the element address as a value at the first access only and keep the subscript
for the later ones; the later subscripts CSE onto the base-first `base + scaled` and fold their displacements:
```c
MdlAttachedWpn* wpn = &mdl->attachedWpns[i];      /* first access */
if ((wpn->flags & 1) != 0 && mdl->attachedWpns[i].wpnMdl != NULL)
```
Measured: `mdlDestroy` (`FUN_003174E0`), `mdlAnimSet` (`FUN_003182D0`), `mdlSetEffectLayer`, `evtEffectTableRelease` (`mt_misc.c`) MATCH; on `mdlSetEffectLayer` the
pointer for every access scored nd 54 (one extra `addiu`), an accessor for every access nd 68. For a copy loop `dst[i] = src[i]` over two
member arrays of one record the address is CSE'd from the *source* access: the element pointer must be on the load
(`BtlAction** entry = &action->selection.entries[index]; action->target.targetedActions[index] = *entry;`), a pointer on the destination
leaves nd 2 (`btlEffect.c` `func_002c3ce0`, `func_002c4200`, `func_002c42c0`, `func_002c4760` MATCH). The rule does not reach a later *address*
use: `found = &sel->bindings[i]` after a pointer-formed test CSEs with the pointer (`FUN_003a4a70`, nd 90), and a slot re-formed after an
intervening call is merged with the first pointer (`h_campUpdateStatusExitTransition`, nd 2; only an accessor at all six sites matched,
not landed as a single-function helper). CONDITIONAL as E.5: cite the retail `addu` in a comment next to the pointer.

Reverse case: retail index first (`addu D, scaled, base`) on a member array at a nonzero offset means the source subscripted the array
directly; a cleanup that introduced `slot = &table->slots[index]; slot->flags |= m` turned it base first. `FUN_003cf240` (`fclMisc.c`):
`table->slots[index].flags |= flagMask;` MATCH. This does not apply to a record table reached through a global pointer
(`((BtlSkillData *)DAT_007ce3f8)[id].f`): the array is at offset 0 of the pointee, every typed spelling is base first (`(id + table)->f`,
element pointer, `s32`/`u16` index all nd 1 on `datIsFullHealSkill`), so those remain the E.5 floor.

### E.8 Float/pointer argument order is the callee's parameter order, not Ghidra's **[new; measured P3]**
Ghidra lists `f32` parameters first because `$f12` is assigned independently of `$a0`, so local `extern` declarations copied from it put
the float ahead of a pointer the real function takes first. C.2 then emits the float move or load first where retail materialises the
pointer first. Read the order off retail (the earlier of `addiu/lw $a0` and `lwc1/mov.s/mtc1 $f12`) or off the definition, and fix the
prototype and its callers (registers do not change):
- `primAxisLine3D(const RwMatrix*, f32, u32)` and `primSphereLine3D(const RwV3d*, f32, const RwRGBA*, u32)` (`include/Graphics/primitive.h`),
  declared in `mt_misc.c` as `FUN_00359380(f32, void*, int)` / `FUN_00359b40(f32, ...)`: `mtMiscDrawDebugAxes`, `FUN_003962C0` MATCH.
- `FUN_004b74c0` is `RtAnimInterpolatorSetCurrentTime(interpolator, time)`: `(RtAnimInterpolator*, f32)` in `mdlManager.c` makes
  `mdlAnim00318770` MATCH, `FUN_00314170`'s bytes match and `FUN_00314730` drop nd 25 -> 9.
- `FUN_0025cdb0(FrFontGlyphData* node, f32 x, f32 y)` (`bp_dialog.c`, callee still MATCH): `FUN_0025c220` nd 10 -> 2.
- `fclDrawNumber(s32 x, s32 y, f32 depth, ...)` (`fclShopDraw.h`) closes `fclShopMoneyNodeDraw`'s argument rows; not landed because the same body
  keeps a float-first block-scope `fclDrawPackSprite` whose header order scores nd 69.
The C.3 hoist has the same tell for integer arguments: retail loading a narrow field ahead of a constant argument means the argument
expression is converted. `s32 selectedId` passed to `datGetItemCount(s16, s16)` (`bcm_main.c` `FUN_00203630`, `FUN_002031C0` MATCH; the
`s16` local scored nd 6) and `Comu_StartSiteibiEventProcedure(u32, u32)` as defined in `mt_sceneFunc.c` instead of a `u16` procedure parameter
(`datCalendar.c` `func_00181950` MATCH, no other function changed).

### E.2 Subscript form decides `lw`/`sll` order **[new]**
`P[i]` fuses index and load; `((s32 *)P)[i + 26]` folds the constant; `off = i * 4; P + off` emits a separate early `sll`. Never hoist what
retail re-reads: hoisting the base cost 21 -> 257 and the count 21 -> 535. P4: `func_00153d60` 538 -> MATCH. ALLOWED. b210 evaluates the left
child of a binary operation first unless `right.cost > left.cost + 2`; swapping operands moves registers, not which subtree runs first. To
move evaluation order make one side heavier or lighter: `(u8)(alpha & 0xFF) * (255 - fade)` reproduces retail's double `andi`
(`func_0046b380`).

### E.3 Recompute vs CSE **[new]**
Retail recomputes an address or load that b210 would CSE. Spellings that break the CSE without changing meaning: `base + (u32)i * N` against
the earlier `s32` form (`func_002b9e10` nd 15 -> 3); `*(s16 *)((u32)p + 8)` against `*(s16 *)(p + 8)` (`mdlTickMotionState` `func_0047ed60`);
`(u32)arg0 + idx` and `arg0 + (u32)idx` (post-colouring CSE signature `move $v1,$s2`, `func_00375f00`); integer-cast field bases `((u8
*)(u32)base + off)` (`func_001a59a0` 521 -> 453); reassigning the variable to end availability (`func_00222210`). A single-use temp is folded
into the address tree and rescheduled; a variable with two definitions is pinned (`entry = (col*3)*4; entry = base + ... + (u32)entry;`,
`func_0047e0f0`). CONDITIONAL: the cast must be a real conversion; identity casts added only to break CSE are fake arithmetic and BANNED.

### E.3a Two forwarding mechanisms: the global CSE temp and local load forwarding **[measured P3]**
A memory read is reused in two different ways, and telling them apart explains most "retail re-reads X here but not there" residuals.
- **G, the global common-subexpression temp** (frontend): flow-sensitive over `if`/`else`, carried across loops and blocks, keyed on the
  expression tree. It serves plain reads only. It never serves the read of a read-modify-write: `x--`, `x = x - 1` and `x += k` reload even with
  the temp at hand. Any store ends it, including a store to an address-taken local: `flag = 1` moved ahead of a test makes every later read of
  an unrelated field fresh. A snapshot local (`sel = work->selected;`), `*&x`, `(&x)[0]`, `p[0].x`, a constant index that folds to the same
  offset, a typed second pointer (`w2 = work`) and a typed inline getter are all the same tree and are all served.
- **L, local load forwarding** (backend, by base register and offset): reuses the register of an earlier load in the same straight-line region
  while no store intervenes, whatever the source spelling, and it does serve a read-modify-write (`lw $a1,4($s1); ...; addiu $v0,$a1,1; sw
  $v0,4($s1)`).
- **A cast node on the base pointer takes a read out of G**: `((T *)work)->f` even to the same type, `((s32 *)work)[1]`, a `void *` copy cast at
  the use, an inline taking `void *`, another struct's member at the same offset. Two casted reads common with each other; a casted read and a
  plain one never do. This is what E.3's cast spellings act on, and why an identity cast "works"; it stays banned.

Reading a residual with this: a fresh load that a later `x--` reuses is L behind a read G did not serve; a later test that still uses the
*old* register is G. `FUN_001355c0` (`_h_camp_comu.c`, 8 edits, floor): the `== 1` test loads fresh (0x00136184), the `== 0` test uses the
temp loaded at 0x00136110 and the final decrement uses the fresh load, so exactly one read of `selected` went through a cast in the original.
Field, snapshot, `*&`, `[0]`, typed pointer copy, typed getter, statement order, `switch` and a non-compound decrement all stay at 8; the
same-type cast is 0 and banned, and retail shows no materialised pointer that would give a second variable a role (project ruling).

### E.4 Folded displacement vs materialised address; globals **[in matching.md, partly]**
`value = arr[i].member` folds the offset; if retail has `addiu tmp,base,off; lw 0(tmp)`, keep an address value (`p = &arr[i].member`). A
scalar `extern` is gp-relative (small data); an array `extern T X[]` with `X[0]` is `lui`/`lw` absolute. The array's *declared size*
decides it: an unsized `extern char s[];` is absolute, `extern char s[4];` (at or under the `-G` threshold) is `addiu a,gp,-off`.
So a short format string retail reaches through `$gp` is declared with its real size, not cast from a neighbouring global
(P3 `sfl_psel` 00218250/00218370/00218570, `"%d"` at 0x007cc424: unsized nd>0, `[4]` MATCH). ALLOWED. Inside a loop the array form hoists
the whole load, a struct member of a prefix global hoists only the `lui`. P4: `func_00452870` 265 -> 15; `func_00103f00`. `u32 *base` with
`base + 1` represents a four-byte allocation header directly (`func_0026e010`, 11 words). ALLOWED. Record arrays as fixed-size elements (`((T
*)base)[i]`, `func_001265a0` 261 -> 217): ALLOWED when `T` is the real record. Cache the base pointer (`work = sG;` after the first assert)
when retail loads a global once; a fresh temp for a final one-shot result stays in `$v0` **[in matching.md]**.
For a scalar that really is in BSS, `__attribute__((section(".bss")))` on its `extern` declaration retains the absolute load without declaring a fake array. In `003bdbd0`, the pointer slots at `0095b2a0` and `0095b2a8` are in retail's zero-filled BSS; scalar declarations without the section scored nd 93, while the explicit section keeps both `lui`/`lw` pairs and matches.

### E.6 RenderWare globals are `rwGlobals` fields, not loose data **[new]**
`D_00960088`, `D_00960090`, `D_00960094`, `D_009600A0`, `D_00960178`, `D_0096017C` and `D_00960184` (and their `DAT_` spellings) are
`rwGlobals.device.zBufferNear` / `.setRenderState` / `.getRenderState` / `.fpIm2DRenderPrimitive` and `rwGlobals.memFuncs.RwMalloc` / `.RwFree` /
`.RwCalloc`. Declaring them as separate arrays with `#pragma alias X_abs X` (mwcc ignores the pragma) is a typed alias; use the real object.
Measured byte-identical in `h_maestro.c` (all 92 MATCH kept) and `btlMain.c`: `RwIm2DGetNearScreenZ()`, `RwMalloc`/`RwCalloc`/`RwFree`,
`RwIm2DRenderPrimitive(...)`, and for repeated state calls a local `RwRenderStateSetFunc* setRenderState = &rwGlobals.device.setRenderState;`
with `(*setRenderState)(state, (void*)value)`. The `RwRenderStateSet(a, b)` macro re-materialises the hook for every call (btlMainDrawColorOverlay nd 997)
and a `RwDevice*` local shares one base register (nd 33): retail holds the hook address in its own local. Plugin data at a runtime offset
(`*(Node**)((u8*)obj + gOffset)`) is `*RWPLUGINOFFSET(Node*, obj, gOffset)` from `rw/rwplugin.h` (bpe_main `func_002496e0`, exact).
A `#pragma alias nicer FUN_xxxxxxxx` for a function defined in the same file only renames it: delete the pragma and register the name in
`config/symbols_recovered.txt` (sfl_res.c 23 entries, frTagTable.c 6, no status change). ALLOWED.

## F. Register allocation

First verify the frame and saved-register set (C.1). Only then read the colours.

### F.1 Saved-register count is the number of named values live across a call **[new]**
A parameter pointer counts. Re-reading a field after the call keeps the pointer in a register; recomputing keeps the pointer; copying a global
pointer to a local makes the local survive. Reading through a **global** on both sides drops the save entirely (`sink(g_p->b); call();
sink(g_p->b);`, frame 16, no `$s`). If retail is N saves smaller, retail had N fewer names live across that call; look for `sw $a0,gp` before
the first call. P4: matching.md "saved-register COUNT rule" (probes `m1`-`m6`), `mdlBlendVec4Tracks` (`func_0047f4d0`). ALLOWED.

### F.2 Declaration order sets saved-register colours **[in matching.md, partly; corrects matching.md]**
Measured rule (b210): list parameters in parameter order, then locals in declaration order; drop values that do not survive a call; assign
`$s` from the **highest** register down (first listed gets the top). Does not depend on first-use order, calls survived, type, nesting or
load-vs-call origin. Preconditions: every local must still exist after the frontend (F.4); frame size, saved count and lifetimes must already
match; a value first live after an intermediate call cannot outrank one assigned before it. matching.md calls the parameter-versus-local fight
a wall; under the rule a parameter always precedes locals, so retail showing a local above a parameter means the "parameter" is dead before
the call, the signature is wrong, or it is re-read from memory. Float locals follow the same rule for `$f20`-`$f31`; the first declared spill
gets the highest address. P4: `func_001f4e50`, `frFont` `func_002739e0` (nd 0), `func_0048cdf0` (58 -> 0), `func_004a3640`. ALLOWED.
This is the numbering of the vregs, not the colour order itself: with more than six persistent values or single-definition locals that
vanish into temporaries the rule above stops predicting; F.10 gives the order and a way to read it.

### F.3 What number a local gets **[new]**
b210 numbers parameter copies first, then declared locals in declaration order, block-scoped after function-scope ones, then frontend
temporaries (CSE shadows, conversion temporaries), then codegen temporaries. Colouring gives each virtual the lowest colour no coloured
neighbour holds; simplifiable virtuals are coloured in **descending** virtual number; call-crossing virtuals first. A `local = expr` is a
temporary plus a copy; propagation removes the local when the copy source is single-defined and no use is itself a copy, a physical register
or a call argument. So a swap between a temporary and a surviving local is not reachable by declaration order: the value that retail colours
later must be a surviving local (F.4). P4 tools: `regalloc_whatif.py`, `regalloc_order_search.py`, `b210_irdump.py`, `b210_micro.py` (need the
mwccps2-debugger checkout). P4: matching.md "Read a colouring residual as an ordering problem" (`func_001b11c0`, `func_001d53e0`,
`func_0024be40`, `func_004a7830`). ALLOWED (diagnosis).

### F.4 Keep a value alive as a low-numbered local **[new]**
Ordinary-C ways to stop propagation folding a local into a temporary, each with retail evidence:
- **A real second definition** in another path or loop (a single-definition local is substituted into its use by expression propagation,
  moving a load after a call; `func_00263cb0`, `func_00282250` 69 -> 0).
- **A real copy use**: passing it as a call argument keeps it. A later alias that is *used* (`cursor = pointer`, loop walks `cursor`) keeps
  the source low while the alias coalesces (`func_0024be40`, `func_001b05d0`, `func_00148280`).
- **A conversion definition**: type the field `u32` while the local stays `s32` so the definition is a conversion (`func_0029fbb0`); parameter
  typed `void *` so `p = arg0` survives (`004b6030`).
- **Function-scope `s32`** keeps a low number where a block local or `u32` folds into its `& 0xFFFFF` temporary (`func_0019c0d0`).
- **Repeated conversion**: reading `x` as `(s32)x` or `(u32)x` more than once, first in a later block than its assignment, creates a CSE copy
  use (`func_00323d00` 29 -> 0, `func_002e5ae0`, `func_0036ee60`, `func_00283490`). Not in the same block, not `(u8)`, not under
  `opt_common_subs off`. CONDITIONAL for the alias and the repeated conversion: they add a name or cast with no new meaning, which the Megami
  standard treats as a steering variable unless retail evidence (IR dump, saved-register map from `regalloc_whatif`) names the required
  numbering. A real second definition or real copy use is ALLOWED.

### F.5 Split one value into per-phase locals, or merge disjoint ones **[in matching.md, partly]**
Ghidra and m2c reuse one variable for unrelated values; b210 numbers and colours each declared local once. Give each repeated code group its
own locals (`func_00183b80` 201 -> 0, four blocks of `fhi/flo/fdiff/fhalf`; `func_003599c0` 128 -> 16; `func_0027f6f0` separate X/Y locals per
phase, 103 -> 12). The inverse: merge disjoint same-typed locals when the earlier is dead and the later first use is a plain assignment
(`func_00263cb0`, `func_001ed700`; an unchecked merge scored better and changed behaviour in `func_004a7830`). Retail used separate locals for
"call result vs final holder": `allocated = f(); new_node = allocated;` took 19 words of `$s0`/`$s1` swap to MATCH (`func_0020e250`). A
counter shared by a call-free loop and a later loop with calls forces a callee-saved register: give the first loop its own (`func_0013fb50` 34
-> 28). Two passes over a grid want two counters. ALLOWED when each local has a real role and lifetime; a pure rename with no role is
CONDITIONAL; "choose which dead variable holds the value" sweeps (`tools/varchoice.py`) are BANNED as a way to pick names.

### F.6 Block-scope counters and induction variables **[new]**
A function-scope `i` takes `$v0` before the loop's hoisted `lui`/`andi`/pointer temporaries are allocated; declaring `{ s32 i; u8 *quad; for
(...) }` inside the owning block rotates them back (`func_00103f00`, 58 of 96 edits). Retail zeroes the induction variable before computing
row invariants; putting the invariants in the `for` header (`for (c = 0, row = shape + r * 5, ry = y + r; ...)`) reproduces the order
(`func_00156cf0`, last 68 words). ALLOWED.

### F.7 Exchanged register pair: statement order and initialisers **[new]**
Signature: differing words equal the number of instructions naming the two registers, otherwise identical. Declaration order alone usually
ties. What closed `func_001eca10`: pointer at function scope declared between the two counters, the other pointer declared without an
initialiser, both assigned as statements in retail's computation order. All three were needed. Reversing the assignment order is always a
large regression; if it improves, something new has been found. Seven further floors tied. ALLOWED.

### F.8 Spill choice is a ratio tie; spill slots name variables **[new]**
Retail's spill slots tell the variable types: `sw` s32 local, `sh` u16 local, `sq` a temporary. Equal score/degree ties spill the higher
virtual number; a local that folds into its `zext` temporary loses; `k < (s32)bCount` keeps `bCount` below the cursor so the cursor spills
(`func_0036ee60`, `func_001e9950` 92 -> 0). A parameter copied after the first test (`mode = arg1;`) and the dead parameter reused for an
index (`arg1 = i;`) gives retail's word spill (`func_00320b80` 3 -> 0). CONDITIONAL (the alias/reuse needs the allocator evidence per F.4).

### F.9 Caller-saved temporaries pool **[new]**
Pure computations sink to their point of use; the pool fills lowest-free in the order `$v1`, `$v0`, `$a1`, `$a2`, `$a3`, `$t0`, skipping `$aN`
that still hold parameters; a binary result lands in its first operand's register; commutative expressions are canonicalised, so written order
does not choose the register. Two temporaries swapped against retail mean a different **number or order of simultaneously live values**.
Levers change liveness: sink or hoist a computation, split or merge live values. Loop-bound temporaries are coloured after the body's
temporaries when hoisted by `opt_loop_invariants on` (`i < count - 1` fresh bound, `func_00275a60`). Genuine floors: two independent adjacent
instructions. ALLOWED. P3 residuals in this class: `FUN_00401170` (`$a1`/`$a2` pair; declaration order and four alias spellings tied, see
section N).

### F.10 Saved-register colours are the simplify-stack order: read them with the debugger capture **[measured P3]**
Symptom: `fndiff` shows two or three `$s` registers exchanged, otherwise identical bytes, and declaration order, scopes and pragmas do not move
them. F.2/F.3 say "declaration order", but that is only the *numbering* of virtual registers (vregs); the colour order is something else, and
for a reduced function it can be read directly instead of guessed. **Recipe**
1. Reduce the function into a standalone `.c` (typedefs and `extern` prototypes it needs; offsets and field widths must match). Real `P3`
   units also work but a whole unit under GDB takes about a minute.
2. `python tools/regalloc_order.py FUNC reduced.c [variant.c ...] [--pcode]` (needs a checkout of the optional external `mwccps2-debugger`, `--debugger DIR` or
   `P3_MWCC_DEBUGGER`; the experiment runner is `mwccps2_experiment.py`, the colour replay `decomp/register_allocation.py`). Every variant must
   define `FUNC` with the same signature. It prints the colouring order with each vreg's register, and for the call-crossing nodes the
   interference degree, `spill_score` and owner flag (`0x42` = declared local with an owner, `0x02` = temporary).
3. Compute the order retail needs from its registers (`$s0` is coloured first), decide which vreg must be higher or lower, and change the
   source so that the *vreg creation order* changes (see the levers). Confirm with `probe_subs`/`verify.py`; the capture only explains.

**Model** (b210 `-O2`, GPR class; `colorgraph` 0x004c1c20, simplify stack 0x004c1de0; fits all captured functions, including `FUN_003204a0`,
`mdlFile.c`, `h_cutin.c`, `datCalendar.c`):
- Colouring order is the reverse of the push order; the first call-crossing node coloured takes the first free fallback register `$s0`, the
  next `$s1`, and so on. Temporaries that do not cross a call are pushed first (coloured last, they land in `$v0`, `$v1`, `$a*`, `$t*`).
- Every call-crossing ("persistent") node interferes with the 19-20 physical registers (all caller-saved, `$0`, `$sp`, `$ra`), so with `n`
  mutually interfering persistent nodes its degree is about `19 + (n - 1)` and it only simplifies when the degree is at most 24. While more than
  six persistent nodes remain, one node is pushed as a spill candidate: **lowest `spill_score`, ties broken by the highest vreg number**; the
  picked node is coloured last (it gets the highest `$s`). Once at most six remain, all are pushed in **ascending vreg number**.
  So with `n <= 6` the highest vreg number is `$s0`, the next `$s1`, ...; with `n = 7` the lowest-score highest-numbered node ends up in `$s6`,
  with `n = 8` two such picks end up in `$s6`/`$s7`. Persistent nodes that do not interfere (disjoint branches) can share a colour.
- Vreg numbers: parameter copies first (parameter order, dead ones included), then the declared locals that survive propagation (those with more
  than one definition, or defined by `dmove rN, $v0` after a call), then temporaries in the order the C source creates them. A single-definition
  local assigned from an expression does not exist as a vreg: the temporary that holds the expression stands in for it, so its position in the
  source (not its declaration) decides its number. This is why declaration permutations move nothing for such values.
- `spill_score` is a loop-depth-weighted use count (a counter touched in the innermost loop scores 10, a value used once at depth 1 scores 2-3).

**Refinement (`mdlEffectDrawLayer`: replays the whole 278-node push order exactly).** The push order is not "ascending vreg once six remain": it
is repeated *passes* over the unsimplified nodes in ascending vreg order; within a pass a node is pushed when its **current** degree is below 25 and
every push lowers its neighbours' degrees at once, so a node later in the pass can qualify where an earlier one did not. A pass that pushes nothing
pushes the node with the lowest `spill_score / current degree` (ties: highest vreg). A low-numbered node with a high degree can therefore be
pushed (coloured) after higher-numbered ones: `test`/`alpha` (numbered 47/48) were pushed after `setState`/`offset` (82/114) because the item
pointers numbered 50-57 had to go first. The lever is to give the value a number above the nodes whose removal frees it (here: declare the item
pointers at function scope before `alpha`/`test`; `nd 56 -> 7`), and to give a value that retail colours from a register released by another a
local of its own (`secondaryItem`, `nd 7 -> 0`). FPR and caller-saved temporaries all have degree far below 25, so they are one pass: coloured in
descending vreg number with the lowest free colour.

**Tools for the model .** `python tools/rareduce.py SRC.c FUNC [--pcode]` preprocesses the unit with its own flags (`-DNON_MATCHING` included), keeps only FUNC 
and the `static inline` helpers and runs `regalloc_order.py` on the reduced file (about a minute even for a 27,000-line unit; no hand-made header-free file). 
`python tools/ra_sim.py <snapshots dir|*-after_colorgraph_assignment.json> [--class gpr|fpr] [--nodes 47,48]` replays the simplify order above for the 
snapshot (GPR K=25, FPR K=32 read from the capture), says whether the model reproduces the compiler's push order, and prints the push position, degree, spill 
score and register of the persistent nodes or the vregs asked for. Read the PCode (`--pcode`) to see which vreg is which value; a late-numbered `la` of a local 
is coloured before every frontend temporary (the aged-box flash `$v0`/`$v1` swap, closed by fixed-`$2` transfer macros).

**Declaration order sets the numbering (`FlashTexturedStripEmitQuads`).** A local variable's vreg is created when its declaration is processed, so vreg numbers follow the declaration order (constants with initialisers are created at their first use instead). Since the colours of the high-degree/saved nodes are handed out in descending vreg order, the retail registers of a function's long-lived floats and integers dictate the declaration order: `$f20` = highest vreg = declared last, and so on down; the stack frame is laid out the same way (first declared = highest address), so a retail frame reads as a declaration list. A hill-climb over the declaration lines (`build/batch_shuf.py HILL=1`, single moves, one `type name;` per line) is cheap and, on a function whose opcodes already agree, drove nd 3,591 to 13; a variable that retail colours differently in two live ranges has to be split into two locals. `python tools/decl_order.py FILE.c FUN_XXXXXXXX [--steps N] [--seed S] [--top K]` is that hill-climb as a tool: one compile at a time on the real unit path, the file restored afterwards, only the K best candidates written to `build/decl_order/`. Put aggregates in reverse stack order first (first declared = highest address), then let it move the scalars; measured on `nmCmdList` `FUN_003c5fa0` 16 -> 6, `btlEffect` `btlTargetSelectionStepWithDpad` 85 -> 46 (80 steps), `k_dungeon` `func_001bc630` 23 -> 14 (the rest closed by `while` increments in retail order), `mt_scene` `MT_Scene_MatrixToPlacement` 46 -> 27.

**Levers this explains** (all closed by `tools/verify.py`, each with a measured `nd x -> 0`):
- *A second row pointer created after the call* (`mdlMatAnimApplyScaled` 00320380, `mdlMatAnimApplyWithPivot` 00320640, nd 7 -> 0 each;
  `mdlMatAnimBlendNode`, nd 13 -> 0, together with the next item). `dispatch = &table[i]` is used for the test and the `begin`/`create` call, and
  `entry = &table[i]` is assigned right before the per-entry loop, as the Persona 4 twin `FUN_0047FBF0` writes it. CSE folds the second address
  into the first, but the surviving value now lives in the declared local `entry`, which is numbered *below* the later temporary of
  `collector`, so retail's `collector=$s0, dispatch=$s1` order appears. Without it the dispatch temporary is numbered last and takes `$s0`.
- *One work local per branch* (`mdlMatAnimBlendNode`): a single `work` assigned in two disjoint branches is one node with two definitions (score 4) and
  becomes the second spill pick of an eight-node function; two locals (`blendWork`, `createWork`) are non-interfering, share `$s6`, and the
  picks become `other`, `blendWork`, `createWork` in retail's order.
- *A dead first parameter reused as the result variable* (`func_00115de0`, nd 16 -> 0): the parameter copy is the lowest vreg, so the call
  result `node` is coloured between `scale` and `blue` as in retail (`$s0..$s5` = green, red, alpha, scale, node, blue). Only for a function
  whose first argument is genuinely ignored by the body and unused by its callers.
- *Declaration order of two loop variables* (`clndFindAndExecSiteibiEvents`, `datCalendar.c`): when both are surviving locals (multiple
  definitions) their numbers are the declaration numbers, so `u32 enabled; u32 i;` swaps `$s3`/`$s4`. This one is *not* closed (below).

**Other measured facts from the same recoveries**
- *A static same-unit callee keeps argument registers live across the call* (C.7): `evtNodeSortChildren` holds `node`, the cursor and the list pointer in
  `$a0`/`$a1`/`$a3` across `jal evtNodeInsertChildSorted`; this needs `evtNodeInsertChildSorted` to be `static` (its only retail callers, here and `evtNodeCreateChild`, are in the
  same original unit; nd 170 without it) and the other call in the loop expanded inline. `static` alone does not help while a `jal` to a
  non-static callee remains in the caller.
- *A callee-scoped `#pragma auto_inline on`* expands the unlink body of `evtNodeDetachChild` into `evtNodeSortChildren` and leaves the standalone function
  (called by `evtMenuDeleteSelectedChild` in another file); the hand-copied body gives the same bytes.
- *Compare operand order picks the first load*: retail loads `cur->start` first and compares `later->start < cur->start` with `slt`; write it as
  `cur->start > later->start` (`evtNodeSortChildren`, the loads were the only diff).
- *An empty `case 0:` that retail keeps as its own `b END` stub* is `case 0: x = 0; break;` when `x` is already 0 from an initialiser (`evtChildNodeCompFlagHolds`):
  the redundant store is removed but the block is not merged. Return tails: `if (call() == 1) return 1; return 0;` compiled to the same
  `xori`/`sltiu` as `return call() == 1;` but kept the branch to the shared exit that retail has and `return x == 1;` loses (nd 1 -> 0).

**Not closed with this tool** (floors to re-measure): `func_00279940` (alignment cursor temporaries, nd 22: retail's cursor is a temporary, not a
declared local; an inline `edAlign4` helper and per-phase locals tied), `func_001779a0` (hoisted `&gPcs[2]` base lands in `$a1`, retail `$a0`; 360
declaration/scope variants give only nd 25/30), `clndFindAndExecSiteibiEvents` (the swap above closes the saved registers, nd 175 -> 33 with
`event = &events[i]` ahead of the `slID` test; retail reads `slID` through a cached index but computes a fresh `i * 24` for `slLvlReq`).

### F.11 Read a colouring residual as roles; a variable recoloured per loop is `opt_lifetimes on` **[measured P3]**
Symptom: the opcodes agree with retail (`tools/arm_edits.py --noregs --nosp` is 0 apart from relocations) and hundreds of instructions
name another register. **Recipe**
1. `python tools/reg_webs.py FILE FUNC` builds the live ranges (webs) of both streams and lists the retail webs ("roles") whose register
   differs in ours. `FUN_0022fa80` (13 KB): 493 edits were 105 roles. `(ours: K webs)` on a line means a split or merged variable, not a colour.
2. If one source variable (a counter, a frame pointer, a coordinate) has a different retail register in each loop or switch arm while the loop
   bodies agree, the function was compiled with `opt_lifetimes on` and the variable is **one function-scope local**: the allocator splits its
   live ranges itself. Block-scoped copies per loop do not reproduce it (20 block counters: 493 edits before and after), and the pragma changes
   nothing while the scalars are still block-scoped; both together took 75 roles to 46. Siblings share the setting (`FUN_0022f3b0`).
3. `python tools/rareduce.py FILE FUNC --tag T`, then `python tools/ra_want.py FILE FUNC T --search`: the capture's PCode is aligned with the
   object, every virtual register gets its retail register, and a greedy search over single renumberings (replay of `tools/ra_whatif.py`)
   prints moves such as "v33 above v36". Declared locals are numbered by declaration, so the moves are declaration reorders
   (`FUN_0022fa80`: 46 -> 22 -> 12 roles in two reorders; the remaining 12 were a variable-identity choice the roles named).
Related facts from the same function: a value loaded from a `const` global survives calls in a saved register, a non-`const` one is reloaded;
a by-value inline parameter evaluates (loads) its arguments first and leaves a copy at the statement, a by-pointer one loads inside the
inline's expression; `x = y + c` puts the constant first, `x += c` the variable first; `cosf`/`sinf` operand order (`x*sin + y*cos`) only
shows in the call relocations. Details: docs/notes/yajima-recoveries-4.md. ALLOWED (diagnosis; the pragma needs its measured note).

### F.12 A case's variable in another case's register is that case's local **[measured P3]**
Without `opt_lifetimes` a local has one colour for the whole function. When two saved registers are exchanged inside one `switch` case only
(`btlFormationUpdateStepPacket`: the genus-1 actor in `$s1` and the `moved` flag in `$s2`, ours the reverse), the value is not held in the
variable the draft uses: find the local of another case that owns retail's register (here the enemy-list cursor of case 0's second arm,
`lw $s1,0x15C($v0)` at 0x002B83A4) and hold the value in it, if the two uses are one role. `enemyUnit = action->unit;` in the genus-1 case
closed 11 of 22 edits; the draft's `unit` 11, two other unit locals 119, a third 34, and a new variable was worse (a new local gets a new
number). Try every existing local of the right type before touching declaration order. ALLOWED when the shared name is truthful for both
uses; a variable recruited only for its register is a dummy.

### F.13 Single-definition locals at their declared colours: the optimisation level is a lever **[measured P3]**
Symptom: instructions equal, only saved registers differ, and the order retail needs (F.10: `$s0` is the highest virtual register) puts
values that are single-definition locals in our source (`slot = &work->field`) *below* locals defined by a call result. No level-2 source
gets there: at level 2 the backend replaces a single-definition local by the temporary that holds its expression and deletes the copy, so
the value is numbered where the expression is generated, after every declared local, and is coloured first (F.3).
`tools/rareduce.py FILE FUNC --pcode` shows it: `addiu r48,r36,0xc` with the declared `r34` unused at level 2; `addiu r47,r36,0xc /
dmove r34,r47` at level 1, coalesced into `r34`.
That replacement is gated by the optimisation level, not by a knob: `FUN_001d5a90` (`k_fldCamera.c`) is 20 edits under every level-2
setting tried (31 documented knobs singly, all subsets of `opt_common_subs` / `opt_propagation` / `opt_dead_assignments` /
`opt_dead_code` / `opt_strength_reduction` off, 35 undocumented `opt_*` names) and 0 edits under `optimization_level 1` +
`opt_common_subs on` (level 1 alone: 1 edit, a reload that retail forwards across a block); level 1 with those five knobs back on is still 0.
Use it only as that function did: `push` / `optimization_level 1` / `opt_common_subs on` / function / `opt_common_subs reset` / `pop`,
after the level-2 scan is exhausted, with the declared order read from retail's colours, and with the neighbours checked: the pair at
file scope broke 9 of that unit's 19 other functions and the functions next to it by address got worse, so it was one function, not a
region (a run of adjacent functions that all want it would be stronger evidence, and a unit question, section K). The `measured` note
must sit within three lines above the pragma for `decomp_lint` H003. Do not scan the undocumented knobs with `on`: several loop forever
in the compiler (kill the hung compiler by its PID, never by image name: other compiles are running).

### F.14 Read the frontend IR: `tools/irdump.py` **[measured P3]**
`python tools/irdump.py UNIT.c [--candidate CAND.c] --func func_XXXXXXXX [--after PASS]` compiles the unit (or an edited whole-file
copy) under gdb with b210's IR-dump gates set and lists the IRO passes dumped for the function; `--after IRO_ExpressionPropagation` or
`--after IRO_CommonSubs` prints that pass's trace and the IR after it (`--reuse` reads the last dump, build/irdump/<unit>.log). Use it when
a value is a temporary in one build and a named local in the other, or when retail recomputes what ours keeps in a register.
- **IRO_ExpressionPropagation** substitutes a single-use `local = expr` into its use. The trace lists the candidates (`Found propagatable
  expression assignment at: N`) and the reached uses (`Found expression propagation at U from D`). An applied substitution replaces the use
  by a clone of the expression with new node numbers (the trace then names the clone, e.g. `at 418 from 295`, and the IR shows `EASS ...
  418`); an unapplied one still reads `Operand local` at node U after the pass. Seen blocking it: a store between definition and use that
  may alias the expression's memory operand, a second use, a flow-graph join between them (any `if`, even one dead-store elimination
  removes later: `func_002716d0`'s sibling copy), and a redefinition of an operand (`texU = x / 640` stays put once `x` is reassigned).
  Signature in the asm: retail computes a value early into a register, ours at its single use after the intervening code.
- **IRO_CommonSubs** introduces `@NNNN` temporaries (`Operand @1068 <assigned>`) for an expression available on every path, and reuses
  them across calls and blocks: `-primaryClock` in `func_00271230`, `unit->genusBase` shared by a pre-loop count and the loop body in
  `K_FldUnit_CreateEnemy`, `&gFldUnitsPc[i]` reused at a later site in `func_001d0e50` (closed by direct subscripts with no record-pointer local).
  Signature: ours keeps a value in a register where retail recomputes or reloads it. The `@` temporaries are numbered after the declared
  locals (F.3) and, under `opt_lifetimes`, before the split webs of a local, which are numbered last; read colour orders with that.
ALLOWED (diagnosis).


### F.15 A conversion's target type is part of the CSE key; a typed accessor forces it **[measured P3]**
Symptom: an `s16` (or `u16`) local is narrowed (`dsll32`/`dsra32`) at a compare and again, later, at an index use; retail recomputes the second
narrowing (a caller-saved temporary) where ours keeps the first one in a saved register across a call. `tools/irdump.py` after `IRO_CommonSubs`
shows ours sharing one `ETYPCON` temporary (`@780 = entryIndex` at the compare, reused at `D_00694F10[entryIndex]` after `memset`). Both uses
convert to the same type, so they are one expression; retail's second conversion is to a different type (unsigned), so it is a different expression and
is recomputed. A cast at the index (`D_00694F10[(u32)entryIndex]`) measures 0 but is a steering cast; the plain-C reason is an accessor with an
unsigned parameter, `static inline const BtlFormationEntry* btlFormationEntryAt(u32 index) { return &D_00694F10[index]; }`, which the unit's other
row readers (the row search loops, `btlFormationPlaceNewUnit`) share: the `s16` converts to `u32` at the call (`btlFormationPlaceUnits` 8 edits -> 0, `btlFormation.c`).
Check this when a Residual says "retail narrows again after the call" or "the compare's temporary is not kept". The accessor needs real second users
(E.1 helper rule); a `u16` parameter is a different conversion (`andi`, 4 edits there).

### F.16 A record pointer local shares one temporary across every arm; spelling the fields out gives per-node temporaries **[measured P3]**
Symptom: a colouring residual in a big loop whose body reads one record in several arms (`uttmxDrawCutInFrame`, `func_0010f6c0`, `uttmx.c`, 155/159 edits): ours keeps
the scaled index `recordIndex * 0x12` in one saved register across the whole body (`$s6`, taking the colour of `tail`), retail spills it once (`sq`/`lq`) and
recomputes it in other arms (`sll; addu; sll` inline, or into a register `anyDrawn` shares). `tools/irdump.py --after IRO_DoTransformations` shows why:
IRO_CommonSubs makes a **local** temporary only for an expression that occurs **two or more times inside one flow-graph node** (its definition is inserted before the
first occurrence's statement), and a **global** temporary (defined in the dominating node) for the singletons below it. A `record = ptr + recordIndex;` local makes
every arm contain one occurrence of the product, so they all become singletons dominated by the first one and share its temporary. Writing the field accesses in
full, `work->resources[i][recordIndex].x` and `.y` at each use, gives each arm two occurrences, so each node gets its own short temporary and the global one only
reaches the nodes with a single use (`@306` in node 33 and 58, `@308` in the type-0 arm, one per type-1 branch, `@322` in the type-2 arm: retail's exact set).
No `record` local at all, and the pointer array typed (`MaestroFrameRecord* resources[40]`, E.9). Check this when retail recomputes an address product in some arms
and spills or shares it in others. The load-first/product-first order follows the form: `ptr + idx` evaluates the scaled index first, `ptr[idx].f` loads the
pointer first.

### F.17 Narrow colour channels: `c > 0xff`, and `+=` for the sum **[measured P3]**
An `s16` channel `red = (c > 0xff) ? 0xff : (c & 0xff); red = red + off;` converts once in the arm and again at the join (read conversion in the sum).
- `if (c > 0xff) red = 0xff; else red = c & 0xff;` is `slti $at,c,0x100; bnez $at`; `c >= 0x100` is `slti $vN` (D.8 table, `x > k-1` row).
- `red += coordinates0[i];` (compound) reads `red` with no conversion and converts the sum once; `red = red + coordinates0[i];` adds a read conversion at the join. With
  both spellings the else-arm conversion is the assignment's, so retail's pattern (one conversion in the else arm, none at the join, one after the sum) is the
  `s16` local with `+=`, not an `s32` local with `(s16)` casts (those measured 86-125 edits and are steering). The alpha channel stays a ternary (one conversion at
  the join), as retail's. Found with a 40-line standalone probe compiled with the unit's flags (`mini`-style: `lever_lib.compile_text` on a scratch file beside the unit).

### F.18 Declaration order by real compile: `tools/decl_order.py` with every declaration movable **[measured P3]**
After the structure is right (F.16) a colouring residual that `ra_whatif` models (F.10: a capture script + a replay of the first, failing, colouring round,
checking the spill set as well as the colours) can be closed by moving declarations. `tools/decl_order.py FILE FUN_XXXXXXXX --steps 2000 --budget 560` is one compile
per candidate (about 1.3 s); the search needs arrays and aggregates movable (`--fixed '^$x'`) because they set the spill-slot and frame order, and it stops at 0. Measured on
`uttmxDrawCutInFrame` (155 -> 0 together with F.16/F.17, 400 steps) and `func_0010f6c0` (96 -> 29 in 690 steps, then 0 in 830 more from the first run's best). A model of the
colouring finds an order satisfying the register target but not the spill-slot order (slots follow declaration order among the spilled locals), so use it to explain
a residual and the compile to close it.
`decl_order.py` leaves an initialised declaration (`T x = expr;`, which executes at the declaration) where it is and still moves the plain scalars around it (`FUN_003abb10`: 34 -> 0 in 148 steps with `opt_lifetimes on`).

### F.19 A declared local numbered after the shared temporaries: reuse one variable under `opt_lifetimes on` **[measured P3]**
Symptom: instructions equal, only register names differ, and `tools/ra_want.py FILE FUNC TAG --search` answers "v45 above v56" or "v73 above v42" where `v45`/`v73` is a
declared local (a counter, a distance, a cursor) and `v56`/`v42` a frontend temporary (a CSE shadow `@N` of F.14, a re-read of a stack-resident field, the
group address of a record array). F.3 says declared locals are numbered before every temporary, and a block-scoped declaration, an array element, a promoted
struct member, an inlined helper and a single-definition rewrite all keep that number (measured flat). What does move it is **opt_lifetimes**: with
`#pragma opt_lifetimes on` a declared local that is *reused for unrelated values* is split into one web per live range, the first web keeps the declared
number and **every later web is numbered after the shared temporaries**, so retail's "named local coloured before a shadow" is one variable in a few roles.
Recipe: (1) `python build/s34_ra.py`-style capture or `tools/rareduce.py FILE FUNC --tag T` then `tools/ra_want.py FILE FUNC T --search` (add `--class gpr|fpr`);
(2) merge the value ra_want names with an earlier, disjoint value of the same type (`f` for a second distance; the loop index of an earlier loop for the
obstacle loop's index; the cursor of an earlier scan for a later cursor; one `best` for both nearest-distance passes), (3) turn on `opt_lifetimes` for the function
only (`#pragma push` / `#pragma opt_lifetimes on` / function / `#pragma pop`, with a `measured:` note within three lines above, decomp_lint H003), (4) re-run
`ra_want --search`; it names the web that is still low, merge the next one there. The merged variable must have disjoint live ranges (the second distance
and the second length overlap, so the length is its own local), and without the pragma the merge is one web and changes nothing.
Measured: `btlCameraFrameActionPersona` (`btlCamera.c` 002a8150, 11 words -> 0: the second distance in `f`), `btlTargetBuildRouteGraph` (`btlTarget.c`, nd 29 -> 0: one `i` for the
corner and party-link loops, one `obstacle` for the extent scan and the obstacle loop, one `best` for both link passes; any one of the four merges dropped
gives 10-59 edits). With lifetimes on, a call-free loop's counter that shares a variable with a loop that has calls is still caller-saved (the web is), which
is what a shared `k` looks like in retail (`mdlEffectUpdateParticleTrail`). ALLOWED when each reuse is a real reuse of a general-purpose local (a counter, a
cursor, a scratch distance) with the ra_want answer as the measured evidence; a merge that no residual asks for is a steering variable.
### F.20 A subscript's address add is (scaled, base) with a displacement and (base, scaled) when the pointer is advanced in place **[measured P3]**
Symptom: one `addu` differs only in the order of its two source registers (`addu $v0,$v1,$v0` in retail, `addu $v0,$v0,$v1` here, or the reverse), same registers,
same loads, and every spelling of the subscript (`&p[i]`, `p + i`, `i + p`, a pointer local, an accessor) gives the same bytes as before. The order is a property
of the expression, not of the registers. Measured in a reduced copy (`E *p; p[i].field`): **a subscript whose access carries a non-zero displacement (a member after the
array, an array member inside the struct) emits `addu scaled, base`; a zero displacement emits `addu base, scaled`; and a pointer variable advanced in place
(`es = t->entries; es += i; clip = es->rtAnim;`, or `es = es + i`) emits `addu base, scaled` whatever the displacement of the final access** (base evaluated first as
well). Retail's `addu base, scaled` where the typed subscript gives the other order is therefore a pointer local that is stepped to the element and then read.
The pointer must be a pointer to the element type with a zero displacement of its own (`es = table->entries`, not the address of an array member: that costs an
extra `addiu` for the member offset, as `btlUnitUpdateAll`'s weapon loop shows). Measured: `func_00318b90` (`mdlManager.c`, nd 1 -> 0: `childEntries = childTable->entries;
childEntries += childIndex; clip = childEntries->rtAnim;`). Not a fix for `FUN_00403760` (`fclShopMisc.c`), where the same pointer-step form puts the order right but
changes the standalone bytes of a function that already matches.

### F.21 Comparing an `s16` with `!= 0` adds a sign extension that `if (x)` does not **[measured P3]**
Symptom: an `s16` local (or `s16` parameter) tested against zero with one `dsll32`/`dsra32` pair more than retail, and the later reads of the variable use the other
register. `if (selected != 0)` converts the operand to `int` first (a `sext` node that is not folded into the branch), `if (selected)` branches on the register. Measured:
`FUN_003dd260` (`fclCombineList.c`, 49 -> 32 edit instructions, structure closed: the case-8 test of `selected`). Try both spellings of every zero test of a narrow variable
before looking at the allocator.

### F.22 An inlined one-return function expands as an expression; give it a local and it expands as a statement before the call's arguments **[measured P3]**
Symptom: retail loads the inlined helper's result *before* the call's other arguments are formed (its `lh` sits in front of `addiu $a0,...`), ours forms the arguments first
and the helper's loads after. A helper whose body is `return expr;` inlines as an expression, evaluated at its position in the argument list; a helper whose body assigns a
local and returns it inlines as statements, which come before the whole call. The standalone bytes of the helper do not change (`FUN_00403760`: `s16 value; value =
gFclShopSlots[slot].reward.stat[0]; return value;`, `FUN_00405f70` 48 -> 14).

### F.23 A pooled float written as a global is a literal to the optimiser; write the literal when retail hoists it **[measured P3]**
Symptom: a loop invariant float (`gHalfPi`-style, "the pooled float behind gp-0x7ef0") is loaded into a named local before the loop, the loop-invariant pass hoists the other
constants (the `0.0f` of a compare) after it, and retail's float colours are the reverse. The global is a variable to the optimiser (the stores in the loop may alias it) and
its load stays where it was written; the same value as a literal in the loop body is a constant, hoisted by `opt_loop_invariants` in loop order (the compare's zero first,
then the literal), which is how retail numbers them. Measured: `FUN_00412bc0` (`fclShopBGManager.c`, 6 -> 0: `key->angle += 1.5707964f` in the rotate loop instead of
`wrap = gHalfPi`). Check `ra_want --class fpr --search` first: the symptom is a declared float numbered *before* the hoisted constants where retail has it after.

### F.24 Per-node temporaries (F.16) again, and four small shape levers from the Fcl/Kosaka/Battle batch **[measured P3]**
- **A cached local that is used once keeps a shared address; write the expression at each use.** `AfPackBindResource` (`eff_afpack.c`): `switch (materialRecords[recordIndex]->colorKind)` instead of the `record` cached for the texture-kind switch gave the block a second occurrence of `recordIndex * 4`, so it formed its own temporary after the assert call (16 edits -> 0). `FldFrame_ResolveSphereMove` (`k_fldFrame.c`): the correction `radius - distances[i]` written at each of its three uses (not one cached `correction`) -> 10 edits -> 0. The same recipe moved `FldFrame_SphereSweepWorld` 80 -> 5.
- **A switch tests its labels in the reverse of the written order.** Retail compared 3, 4, 1; the source order that reproduces it is `case 1: ... case 4: case 3:` (`K_FldShadow_CreateRenderTexTask`).
- **Statements after an if/else join are shared; put the same statements in each arm to keep retail's duplicated tail.** `btlActionInitStateMoveTarget`: `packet->actionUID = ...; btlPacketRegister(...)` inside both camera-state arms (retail has the pair twice).
- **A fused chain (`a - b*c - d*e` -> adda/msuba/msub) loads each pair of operands right before its fused op only when it is written as separate statements:** `gap = distance - a; gap -= b;` (one expression hoisted the second pair's loads above the first's). For `+` chains `gap += a; gap += b;` / `scale = 300.0f; scale += a; scale += b;`. Measured per chain; one of the three chains was better as a single expression.
- **[measured on NONMATCHING drafts; needs retail evidence before it goes into a MATCH]** **Pointer locals over member addresses are retail's `addiu rX, $s3, K` registers.** (These are the same alias-temporary class as the rwGlobals slot locals: acceptable in a MATCH only with evidence that the original held the address, e.g. it is passed to a call or is a real out-parameter.) `K_FldShadow_CreateRenderTexTask`: `u16* mode = &shadow->mode`, `RwTexture** texture`, `RwRaster** raster`, `RwCamera** camera`, `f32** radius` and `void** cameraParent = &camera->object.object.parent` (assigned after the call that precedes the first parent read, which itself stays a direct read) took it from 64 to 3 edits together with one forward shared exit for the three failure tests (the destroy call). Retail reads some uses through the pointer and others directly (the two `filterAddressing` statements keep `shadow->texture->`): copy that per use.
- **[measured on NONMATCHING drafts; needs evidence before a MATCH: a steering typedef unless the collector really is a struct member in the original, check its other users or the P4 twin]** **A wrapper struct keeps a member displacement apart from the frame offset.** `{ collector; zero; } work` (as in `FldFrame_ResolveSphereMove`) gives `addiu 0x60; lwc1 0x600(...)`; a bare `FldFrameCollisionCollector collector` folds both into `addiu 0x660`. Locals in retail's frame order (the aligned `query` and `input` as separate objects) also give the `lq/sq` sphere copy.

### F.25 A data block retail loads from inside a loop behind hoisted `lui`s is one object read through typed views **[measured P3]**
Symptom (`FUN_0038a180`, `mt_evtMisc.c`): a copy loop whose invariant source fields retail keeps INSIDE the loop (`lh t3,-0x7688($a3)` with four separate hoisted `lui`s) while ours hoists the loads too (typed table element) or keeps them in the loop only with four separate global scalars. Neither is the cause: declare the clipboard as **one object** (`extern EvtEaseTableEntry gEvtChildClipboard;`, not an array: an array of one element hoisted the loads), copy the four halfword bounds as a **struct** (`dest->bounds = clip.ease.bounds`, an `EvtEaseBounds` of four `s16`: loads all four, then stores all four), and let `opt_loop_invariants on` hoist only the address materialisations. Four separate globals also fit the loads but never the register colours (20 -> 12), and they split an object the other function (`FUN_0038a140`) copies as one 0x54-byte block.

### F.26 `a[i] = b[i]` of a one-word aggregate forms both addresses before the load **[measured P3]**
A float element assignment emits `sll; addu src; lwc1; addu dst; swc1` (source address, load, destination address, store). Retail's `sll; addu src; addu dst; lwc1; swc1` is the element copy of an aggregate (struct copy: both addresses first, then load and store). When the element is a real kind-selected value, type it as the tagged union (`union EvtEaseWord /* tagged: EvtChildNode.kind */ { f32 value; u32 word; }`), not a one-member wrapper struct (a steering typedef): `FUN_0038a180` 4 -> 0 edits. Pointer locals for the two addresses are propagated away and change nothing; a `u32` index changes the scale chain (5).

### F.27 Check the registry before declaring a global **[self-correction]**
`evtMenuBezierEditPage` first declared `DAT_00958840` / `DAT_00958830` for addresses already registered as `gEvtSavedPosition` / `gEvtSavedTarget` (declared at the top of the same file). `rg -n ADDR config/symbols_recovered.txt config/name_sources.txt` before writing a `DAT_` extern, and register role names (`symbols_recovered.txt` line plus a `name_sources.txt` provenance line) when a recovery names a block (`gEvtChildClipboard`, `gEvtChildClipboardKind`); the stale `DAT_`/`uGpffff` externs of other units go in the same commit.

### F.28 A float numerator that retail keeps in its own register is a named variable assigned twice **[measured P3]**
`func_00110650` (`uttmx.c`) computed `right = (src.x + src.width - dst.x) * width / dst.width;` and the same for `bottom`. Retail forms both numerators first (`sub.s $f4,...`, `sub.s $f3,...`) into their own registers and then runs the two multiplies and divides back to back, the result in the numerator's register (`div.s $f4,$f2,$f7`). The fused expression made the subtraction a temporary that b210 colours into the multiply's scratch register (`sub.s $f2,$f2,$f12; mul.s $f2,$f1,$f2`: also the commutative swap of the multiply). The honest form that gives retail's shape is two statements on the same variable: `right = src.x + src.width - dst.x; ... right = right * width / dst.width;`. With it, the float colouring floor (28 edits, five declaration-order climbs and 270 statement variants) fell to 0 once `opt_pulloutconstants off` joined `opt_propagation off` (either pragma alone: 7 and 46). Try this before a colouring search whenever retail's first operation of a float chain lands in a register that survives the whole chain.

### F.29 A `void*` field read through a cast at every use makes the displacement come first; type the field **[measured P3]**
`MaestroBlobNode.output` was `void*` (commented `MaestroOutputRecord*`), so every record field was read as `((MaestroOutputRecord*)node->blob->output)[i].f` or through a local `record = (T*)output + i`. b210 then forms `(output + disp) + scaled` for every field (`addiu $v0,$a0,0x74; addu $v0,$v0,$a1; lh $v0,0($v0)`) instead of folding the displacement into the access, the shape retail has only where the pointer is genuinely typed. That was the whole "override halfword at +0x74 is a second view of the record" floor in `func_001126b0` / `func_00112740` (19 edits, the dual view in `YSpriteTable { pad[0x72c]; slot[] }`, no honest way to say it) and ten hunks of `campD8DrawSpriteNode`. Typing the field `MaestroOutputRecord* output` and reading `node->blob->output[node->outputIndex].field` at each use (no record pointer local, F.16) closed both small functions at 0 edits and took `campD8DrawSpriteNode` from 826 to 116 (casts gone) with nothing else changed. The typed field also turned the `YSpriteTable` view in `y_stparts.c` into a compile error; the four sites are `sprite->blob->output[unk_ae + 0xe].renderStateFlags = 1` (the table's slot offset 0x72c is record 14's field 0x2c), byte-identical, and the view struct is gone. Check a `void*` field that a comment says is typed before writing a view struct over it.

### F.30 A call argument that needs a conversion loads first; a narrow field read as the parameter's type removes the conversion **[measured P3]**
Symptom: retail loads the first argument into `$a0` and then the second into `$a1` (`lh $a0,0xc(p); lh $a1,0x10(p)`), ours loads the second first (`lh $a1,0x10(p); lh $a0,0xc(p)`), nothing else differs (`FUN_001FFC60`/`FUN_00204AF0`, 4 edits each). The argument that needs a conversion node (an `s32` field passed to an `s16` parameter) is the heavier tree and is evaluated first; two plain loads (or two conversions) go left to right. The field `id` was `s16`, so only the `s32 value` converted. Declaring the id field `u16` (a `u16` loaded as an `s16` parameter is the same `lh`, but now a conversion node too) gave retail's order with no other change; it moved `FUN_00204760`/`FUN_00205000` only because their `static inline s16` helper added a temporary, and calling the callee directly closed them. Check this before declaring the 0-edit union spelling the only one: a retail `lh` does not prove the field is `s16`, it proves the load is signed at the parameter's width (`lhu`/`lh` with a narrower prototype are equivalent loads).

### F.31 A `long`/`u64` local or cast in a body is the Ghidra spelling of an implicit declaration; declare the callee and the long goes **[measured P3]**
Symptom: a body matches only with `long` locals, `(s64)` casts or a `long` return (`FUN_003f0d60`: `(s16)socialLink`, `(s64)amount`, `long` locals, nd 23 with the honest `s32` return, 0 with the 64-bit spelling). In `fclShopMisc.c` (a unity unit) the callee `datAddSocialLinkExp` had no prototype in scope, so the call was K&R: no argument conversion, a `long` argument passes in a full register, and the explicit casts were the only way to get retail's `dsll32/dsra32` at the call. With the one-line declaration `void datAddSocialLinkExp(s16 socialLink, s32 amount);` the same bytes come from `s32` locals and plain arguments, and the function returns `s32 amount`. Related finds from the same batch: bitfield members the header already had replace a hand-written shift (`((long)endDate << 0x34) >> 0x3a` is `end.month`, `((long)(s8)endDate << 0x3a) >> 0x3a` is `end.day`: mwcc extracts a bitfield with `lh; dsll32 N; dsra32 M` itself and the `s32` return adds nothing), and a `long closingSide = 1` left from a `long` callee parameter is just the literal. Look for an implicit declaration (`protos_lint`) and for bitfields in the struct before keeping a 64-bit spelling in a Residual.

### F.32 Sweep scoped pragma pairs with a batch scorer before anything else on a colouring residual **[measured P3]**
`build/vs.py`-style scoring (splice N candidate bodies, `fnalign` each; about 0.8 s a candidate for a 200-instruction function) makes the scoped-pragma sweep cheap enough to run first: every single `opt_*` knob and every pair from `opt_lifetimes on`, `opt_pulloutconstants off`, `opt_loop_invariants on`, `opt_propagation off`, `opt_common_subs off`, `opt_dead_assignments off`, `opt_strength_reduction off`, `opt_dead_code off`. It found two combinations that no hand edit reached: `H_Chrdsp_UpdateWork` (`h_dbprt.c`) 41 edits with `opt_lifetimes on` and 14 with `opt_pulloutconstants off` added (the 512.0f/2.0f/64.0f constants are formed where retail forms them); `FUN_0041f370` (`mc.c`) 57 -> 28 with `opt_lifetimes on` + `opt_dead_code off`. Run the sweep after the structure is right (it did nothing on the structurally open `campD8DrawSpriteNode`, `FUN_00422ce0`, `FUN_00423790`, `FUN_00421770`, nor on the floors), re-run it after each structural change (a pragma that did nothing on one body fixed the next), and keep each winner scoped with a `measured:` note (`#pragma push` ... `pop`).

### F.33 A float term retail keeps at `+ 0.0f` is a non-const variable; a literal, a const, a static const and an enum cast all fold **[measured P3, an earlier batch; parent-ruled]**
Symptom: retail adds a compile-time zero (`mtc1 $zero,$fN; add.s`, hoisted out of a loop by `opt_loop_invariants`) to a coordinate, and `... + 0.0f` compiles without the add. Measured on a reduced function: `y + 256.0f - h + 0.0f`, `+ kShift` (`static const f32 kShift = 0.0f`), a `const f32 z = 0.0f` local and `(f32)(1 - 1)` are all folded; a plain `f32 z = 0.0f;` local added in the same expression (or an inline function's parameter bound to `0.0f`) keeps the add. `H_Chrdsp_UpdateWork`: `f32 shiftY = 0.0f;` before the quad loop, `+ shiftY` at the y of the main quads and after `+ overlayYOffset` in the middle layer: 60 -> 0 edits (the top layer's `+ 155.0f + 64.0f` stays literal: the 64.0f is retail's one constant register shared with the half-height multiply). Accepted by the parent as a constant-valued tuning variable of the allowed class (`amplitude = 1.0f`); keep it at every real use, name it for its role, and cite retail's surviving add in a one-line comment.

### F.34 An argument that retail evaluates after the integer arguments is a float that Ghidra listed first: the prototype order is the callee's, not the decompiler's **[measured P3]**
`FUN_00420a20` (`mc.c`) called `fclDrawRect(0.0f, x, y, w, h, color)` and retail's `mtc1 $zero,$f12` sat after the second integer argument, three instructions later than ours. The callee forwards `(x, y, depth, ...)` to `FUN_0040d610`, so `fclDrawRect(s32 x, s32 y, f32 depth, s32 w, s32 h, u32 color)` is the real prototype (header, definition and every caller are one edit; 10 -> 6 edits for that change, after the `slot` local 36 -> 23, `case 2` before `case 1` 23 -> 16 and `top` assigned twice 16 -> 10; E.8 has the same tell). Check the position of the `mtc1`/`lwc1 $f12` of every call a residual touches before reaching for statement order.

### F.35 `if (s16)` and `if (s16 != 0)` differ by a sign extension that survives to a later mask; a variable reused for each end of a list fixes `bne` operand order **[measured P3]**
- `FUN_0041eb50` (`mc.c`): `if (work->fadeAlpha != 0) { ... (work->fadeAlpha & 0xff) ... }` has one `dsll32/dsra32` fewer than retail between the test and the `& 0xff`; `if (work->fadeAlpha)` gives retail's second extension (F.21 from the other side: the plain test branches on the loaded register and the later read converts again). 5 -> 0.
- `FUN_0041eca0` (`mc.c`): retail loads the list head, then the cursor, and branches `bne $cursor,$head`; `head == cursor` gives the load order and the opposite operands, `cursor == head` the reverse, and `edge = list.head; if (list.cursor == edge)` gives both. The second test needs the same variable (`edge = list.tail; if (list.cursor == edge)`): two locals measured 6 edits, one reused local 0. The mechanism was not traced; the evidence is the 0 against 2/6 edits. 2 -> 0.

### F.36 An inline helper's arguments are evaluated at the call; read them into locals first when retail loads them ahead of the inline body, and use a typed arm pointer when a field address is shared across nodes **[measured P3]**
`evtApplyLightSlotToResource` (`mt_evtMisc.c`, 214 -> 0 over two changes). (1) The three light arms expand `evtBuildLightMatrix(out, pitch, yaw)`; with `gSceneLightSlots[found].angles.x/y` as arguments the yaw load sinks to the first rotation call (propagation moves the single-use argument past the identity stores), retail loads both angles before the inline body (`lwc1 $f20`/`$f12` ahead of the `sw` run). `pitch = slot.angles.x; yaw = slot.angles.y;` then the call: 96 -> 0 (yaw first: 30). (2) The NPC arm's stores (`resource->ambientColor.r` at `resource + 0x12C`) and the reload block's struct copy (`*ambient = resource->ambientColor`) are one expression in two flow nodes, so IRO_CommonSubs makes a global temporary (`addiu $s2,$s0,0x12C`, callee-saved across the three calls) where retail reads `0x12C($s3)` off the resource; an arm-local `npc = (ResrcModelNpc*)resource;` used for the whole arm removes it: 214 -> 96, and the remaining 96 were the angle loads.

### F.37 A search with a fallback that retail reaches by falling out of the loop is `for` + one forward jump over the fallback; read the table words ahead of the loop into locals **[measured P3]**
`FUN_0041f370` (`mc.c`): retail's location search is `for (i = 1; i < count; i++) { if (match) { name = rows[i].name; b done } } name = rows[0].name; done:` with the table pointer and count loaded before `i = 1` and the fallback reusing the pointer register. `break` plus a re-test (`if (i >= count)`) is 51 edits, a NULL flag 23, an infinite `for` with the bound test inside 28 (the earlier form), the jump 21; adding `rows = gMcLocationRows; count = gMcLocationRowCount;` ahead of the loop and typing the location bytes `u32` (an `u8` local copies the `lbu` result into another register) took it to 1 (the table id's `lb`, F.30 territory: an s8 parameter on the shared callee regresses four Fcl functions). The single forward `goto` carries the `shared exit:` note. A single-use `static inline` early-return lookup reproduces the same loop shape but is a one-off helper, so it was not kept.

### F.38 A named single-definition bound is a codegen temporary; the same expression in the loop test, hoisted by `opt_loop_invariants`, is a frontend one **[measured P3]**
Symptom (`btlTargetSelectionStepWithDpad`, `btlEffect.c`): two caller-saved temporaries exchanged in each of two bubble sorts (retail index `$v0`, bound `$v1`; ours the reverse), the opcode stream identical, 20 edits, `ra_want` unreadable (a spill pair), every declaration order flat. Caller-saved temporaries are coloured in descending vreg number, so retail's index has the higher number. `tools/rareduce.py --pcode` shows why ours cannot: `last = count - 1` (a named single-definition local) is the codegen temporary `addiu r243,r86,-1`, created after every web and every frontend temporary, while the index is a declared local (`r45`). Two changes together fix it, neither alone: (1) write the bound in the loop test (`j < count - 1`, no `last` local; `opt_loop_invariants` hoists it as an IRO temporary, numbered with the frontend temporaries), and (2) reuse an earlier loop's counter as the sort index (`for (i = 0; i < count - 1; i++)` after the entry-building loop), so under `opt_lifetimes on` the sort's index is a later web, numbered after those temporaries (F.19). With `last` kept the merge measured 25, the inline bound without the merge 23, the merge on one sort only 18-20; both sorts, both changes: 2. The last two edits were the early return `if (selection->count < 2)`: `<= 1` is the `slti $at` spelling of the return column (D.8): 0. Try this whenever a Residual says two plain loop temporaries (index and a hoisted bound or flag) are exchanged and a sibling counter of the same type exists in the function.

### F.39 Two flags set to one constant: the later initialisation is the register copy, so it is the one retail spills; a local stays in memory when its address, or an aggregate member's, reaches a real call **[measured P3]**
Symptom (`btlActionInitStateMoveTarget`, 32 edits): retail keeps one flag in a saved register and the other in a stack word (`addiu $s3,$zero,1; sw $s3,0xCC($sp)`), ours the reverse. `usesUnit = 1; doMove = 1;` compiles the first to the constant and the second to `dmove`, and the allocator spills the copy's partner by degree: swapping the two statements (`doMove = 1; usesUnit = 1;`) put the copy on the variable retail spills: 32 -> 9. The fresh m2c draft showed it (`var_s3 = 1; spCC = 1;`: the register variable first). With it, a four-term chain written as one expression (`a * b + c * d + reach + 50.0f`) loaded both radius pairs ahead of the fused ops; the accumulate statements `scale = a * b; scale += c * d; scale += reach; scale += 50.0f;` give retail's `mula.s`/`madd.s` and variable-first adds: 9 -> 2.
Second finding (`fclShopCreateBuyList`, 64 -> 9 edits, `FUN_003f39a0`): retail keeps a scan cursor in a stack slot although no `addiu $a,$sp,slot` takes its address. In b210 an address-taken scalar that only an *inline* step reads is promoted to a register (a static inline, an `auto_inline` function and a one-element array all promote), and a pointer compare inside the step (`cursor != NULL`) keeps the slot but leaves its `addiu`/`bnez`. The slot stays, with no address instruction, in two cases: the same local's address also reaches a real call (here the stock step passes `cursor` to `FUN_003f00d0`; one cursor shared by the catalogue, stock and tier scans did 64 -> 19, with `opt_loop_invariants` and `opt_lifetimes` on 11), and a local struct whose other member's address is passed (a `{ FclShopDateStamp date; u32 reserved; s32 index; }` wrapper: 37 -> 14 in `FUN_003f39a0`, a steering struct, not landed). Check for a shared cursor variable before calling a memory-resident scalar a floor; the assignment-in-condition form (`if ((other = f()) != NULL)`) compares the call's `$v0` as retail does (11 -> 9).

### F.40 "Retail keeps `base + i` in a register and loads the field at a displacement" is `opt_loop_invariants on` with the plain subscript, not a pointer or a cast; reach a field through the OWNER object, not a pointer to the member **[measured P3]**
Symptom (`func_00272400` 6 edits, `func_00273e90` 10 edits, `brp_seq.c`): retail adds the index to the work pointer (`addu $v1,$s1,$a1`, base in `rs`) and loads at the field displacement (`lhu 0x60($a1)`, `lbu 0x5a`, `sh 0x1c4($a1)`); ours adds the scaled index first, or folds the field offset into the address (`addiu $a1,$v1,0x60`) and loads at 0. An element pointer (`u16 *p = &work->workingSkills[i]`) always folds the offset first (10 edits at every `opt_*` setting), and the only 0-edit spelling that looked available was `(BrpSeqWork *)((u8 *)work + i)`, a banned byte cursor. The plain subscript `work->workingSkills[i]` written out at each use, under `#pragma push` / `opt_loop_invariants on` / `#pragma pop`, is 0 on both: the pragma hoists the invariant `work + i` of the inner scan and keeps the field as the displacement. Without the pragma the plain subscript recomputes the base per iteration (20).
Second finding (`datAddSocialLinkDate`, `g_data_2.c`, 22 edits -> 0): retail walks `gGlobalWork + i * 4` with 0x5a7 as the displacement. A pointer to the member (`DatSocialLinkDate *work = gGlobalWork.calendarWork.dates; work[i]`) folds the 0x5a7 into the base register. A pointer to the whole owner (`DatGlobal *global = &gGlobalWork;`, `global->calendarWork.dates[i]`, the form `datClearSocialLinkDates` already uses) keeps it a displacement. The same shape answered an earlier batch's `datGetPcSkillUsability`: read the element directly (`gGlobalWork.flags[index / 32] & ...`) instead of forming `flags + index / 32`.
Sweep order for this residual: plain subscript at every use; the owner pointer; then `opt_loop_invariants on` alone, with `opt_lifetimes on`, with `opt_pulloutconstants off`. It was neutral on `datClaimDayEventRewards`, `FUN_0029ea60`/`ec00`, `fclShopCompleteRequest`, `func_00185980` and took `func_0017fd30`/`func_0017fe10` from 13 to 8, so test each.

## G. Loops

### G.1 Preheader constants and table bases **[new]**
Signature: retail materialises a constant right after the counter initialisation and before the `b` to the bottom test (`addiu $v1,$zero,4`);
ours rematerialises it in the body, swaps the two compare operands and is two words short. Lever: `#pragma opt_loop_invariants on` (scoped
push/pop). Closed `func_00161bb0` (nd 45 -> 0), `func_0045b430` (8 -> 0), `func_0028fc40` (14 -> 5), `func_0047e0f0` (166 -> 10, the
"rotation" was its shadow), and six more (`0012d410 0012dea0 00359400 002b7f20 0016f3b0 00473870`). Not everywhere: `func_001400f0` wants it
for loop 2 but not loop 1. Pair with natural vertex assignment order and `opt_propagation off` (`func_001604a0`), or explicit `dst = table +
i*84; src = defaults + i*20` inside the loop (`effBlurFilterDirectAdvance`, 212/224 B). A named hoisted integer constant orders the preheader
(`ThunderPairedUpdateStrip` `func_00497ce0`). CONDITIONAL (section J). Never hoist what retail reloads: if retail re-reads a base or count
every iteration, re-read it in source (`func_00153d60`: hoisting the base cost 21 -> 257, the count 21 -> 535); the tell is an object shorter
than retail inside the loop and longer in the preheader.

**Typed record-array search: hoist the bound at the call sites' optimization level.** In `src/Main/Battle/Cmd/bpp_main.c`, `bppMainLookupEntry` now captures the table's count before the search, using ordinary typed array access:

```c
work = (BppMainWork*)sBppMain;
i = 0;
id = pcId;
entryCount = work->entryCount;
for (; i < entryCount; i++) {
    entry = &work->entries[i];
    if (entry->pcId == id) {
        return entry;
    }
}
```

The helper is inlined into six functions (`bppMain0020f720/f7d0/f8b0/f9a0/fa80/fb60`). Scope `optimization_level 2` and `opt_loop_invariants on` to **each of those functions**. Retail loads the count and materializes the `0x1690` record size once in the preheader, before the branch to the loop test; `mult` starts the body. At level 2 the compiler can hoist the size inferred from `work->entries[i]`. Keeping the count in a bound local gives the same live values and register assignment as retail. `tools/verify.py` reports MATCH for all six, from nd 55, 59, 59, 55, 55 and 55 respectively.

The earlier matrix varied count and id locals, declaration order, loop spelling and address expressions, or enabled `opt_loop_invariants` while **leaving the callers at level 1**. Those variants did not jointly hoist the inferred size and keep the count live; adding the bound alone still misses. Statement order matters too: moving the index initialization from before the id and count into the `for` initializer moves the preheader instructions (nd 12 in each caller). The earlier exact raw-stride spelling is unnecessary. Do not expose `i * sizeof(T)` or a hard-coded stride when typed indexing and the compiler settings reproduce retail.

### G.2 Loop-exit and entry shape **[new]**
Code reached by falling out of a loop belongs after the function's other `return` (`func_00156cf0` 248 -> 68 words of displacement). A loop
pointer separate from its source keeps retail's unthreaded entry `b` (C.5). `u16` loop counters give `andi`/`daddiu` shapes (B.2, B.3).
`(s64)0 < count` fixes `slt $at,$zero,$aN` entry guards with the init hoisted into the delay slot (`func_003bcd50`; regressed on four
siblings). A hoisted bound coloured late: C.7/F.9. ALLOWED / CONDITIONAL for `(s64)0` (needs the retail `slt $at,$zero` evidence).

### G.3 A "local set before the loop" that retail colours among the body's temporaries is a hoisted invariant **[measured P3]**
Symptom: `columns + 1`, `columns + 2` computed before a loop, opcodes equal, but retail's registers interleave them with the body's
temporaries (`$a3 value+1`, `$a2 columns+1`, `$a1 sum`, `$a0 columns+2`, `$v1 sum`) where named locals are coloured first. Temporaries are
numbered where the body evaluates them and a hoisted invariant keeps its number. So delete the locals, write `value + (columns + 2)` at
each use and scope `opt_loop_invariants on` to the function: `opTitle00269690`, 59 -> 0 (79 without the pragma). The parentheses
matter: `value + columns + 2` is `(value + columns) + 2` and is not hoisted, and retail has both spellings in that function.
The reverse also holds: an invariant retail computes *after* the counter's `= 0` is either this hoist or, when the hoist changes
more than it fixes, a plain `k = 0; radians = ...; for (; k < 4; k++)` (`FUN_00252340`, in-loop form 87 edits).

## H. Floating point

### H.1 Literal pools and inline constants **[in matching.md, partly]**
A `float` constant with zero low half (`100.0f` = `0x42c80000`) materialises as `lui`/`mtc1` with no rodata load. A GP float symbol may be a
literal-pool entry: `fGpffff81f4` = 1/255 (`0x3B808081`); write `0.003921569f` (the shortest literal that round-trips; read the value from the
ELF) and b210 reloads it per use as retail does (`func_0019c0d0` 222 -> 10 with the old `opt_common_subs off`/ `opt_propagation off` removed).
Unsuffixed literals promote to software double (P3 lint S006). `opt_pulloutconstants off` restores a re-materialised `1.0f` (`func_004941f0`,
CONDITIONAL; it un-hoists other constants where retail pulls them out). A constant stored in a local that retail re-materialises per use
should be written at the use (`func_0032e570`). ALLOWED / CONDITIONAL.

### H.2 Float to unsigned and unsigned to float are casts **[in matching.md via H005, partly]**
`(u8)f` emits the full `c.le.s 2^31 / cvt.w.s / sub.s / or 0x80000000` itself and its temporary takes retail's register; hand expansion
colours it the other way. A constant converted at runtime is a named `f32` local holding the constant. Six for six closures (`func_0011ae90`,
`func_00348330` 15 -> 0). `(f32)(u32)x` costs about fifteen instructions where `(f32)(s32)x` costs four: when float-heavy bodies are 10% out,
count the conversions and read `bltz`/`srl`/`or` in retail (`EffSpriteUpdate` `func_004a5fc0`: 81 of 87 surplus instructions). Widths can be
mixed within one function. ALLOWED.

### H.3 Saved-float count and aggregates **[new]**
`$f20`-`$f23` are allocated only when a float survives a call. Retail's saved-float count says how many floats were variables. Address-taken
scalars and plain arrays do not drop callee-saved floats; **aggregates do**: collecting 26 `f32` intermediates into one address-taken struct
cut the saved set from 12 to 6 and took `effAfterRebuildTrailMesh` (`func_004b8f40`) 2907 -> 1716 edits and exact 1932/1932. Matching the
saved set is not the goal by itself (two routes to the exact set were both worse). Two `Pair` snapshots reproduce a `0x20` frame
(`func_0047f040`). CONDITIONAL: the struct must be the real layout. Do not copy a float parameter into a local: b210 propagates the copy and
keeps the value in `$f12` where retail has `$f20` (`func_002161d0` 21 -> 18). Saved FPR colours follow declaration order like GPRs
(`func_0048cdf0` 58 -> 0).

### H.4 FPU accumulator chains are plain C **[corrects matching.md]**
Do not treat `adda.s`/`madd.s`/`msub.s`/`mula.s` as an inline-asm or floor class (41 P4 archives carried that label; the first four re-opened
all closed). b210 forms the chain whenever a float multiply feeds an add or subtract; write the arithmetic naturally. Rabbitizer prints these
as INVALID `.word 0x46...` with float registers named like integer ones (`$a2` = `$f6`): function field 0x18 ADDA, 0x19 SUBA, 0x1A MULA, 0x1C
MADD, 0x1D MSUB, 0x1E MADDA, 0x1F MSUBA. P4: `func_0035bad0`, `func_0026bfc0`, `PrimInterpDelta` (`func_00480f20`, all 25 ops). ALLOWED.

### H.5 What the accumulator shape says about the source **[new]**
`a*b + c` always emits `mtc1 $zero,$fN; nop; adda.s; madd.s` (4), whatever the spelling. `a*b + c*d` emits `mula.s; madd.s` (2). A product
used twice emits one `mul.s` and `add.s` per use, no accumulator. So extra `mtc1 $zero` pairs in ours means retail's expression has a second
product or a shared product; look in the surrounding retail code. Dot products accumulate x, y, z where Ghidra prints z, x, y. P4: handoff 7r,
`func_00479100`. ALLOWED (diagnosis).

### H.6 Unfused `add.s` after `mul.s` **[new]**
`t = 108.0f * (f32)j; y = t; z = -99.0f + y;` (a copy through a fresh name blocks `c + a*b` fusion, constant first). `y = t; y = -99.0f + y`
is variable-first. Per-axis `px = delta.x; px *= scale;` with all loads first. `func_002b2290` nd 409 -> 0; `func_00225ec0`. CONDITIONAL (the
copy is a name with no new role unless retail shows the separate value; measure `opt_propagation off` as the alternative).

### H.7 Operand order of `add.s`, `mul.s`, `madd.s` **[in matching.md, partly]**
`x + c` puts the variable first when assigned back to `x`; the constant first when assigned to a different variable even if it inherits `x`'s
register (assign to a dead float name: `func_00135520`). `madd.s`/`msub.s` operand order follows the multiply operand order (`c + a*b` vs `c +
b*a`); `adda.s` order is invariant. When a `madd.s` slot resists, the freshly computed operand wins the slot: inline the helper call at the
multiply site so the call result is fresh (`func_0035bad0`). Splitting an accumulate (`x = a; x = x * b;`) puts `a` in `rs`; commuting inside
one expression is inert. `iGpffff8094 * (f32)i` in one expression puts the GP constant first; a named cast local puts it second. `fresh *
invariant` canonicalises invariant-first; when only that remains it is a floor (`gc_pose 250a30` in P3 docs). ALLOWED.

### H.8 Field vs global load order **[new]**
A global versus a field at nonzero offset loads the field first under default propagation, for every spelling. `opt_propagation off` **plus**
both operands read into named locals immediately before the consuming expression anchors the order (`func_0034ac00` nd 2 -> 0; naming only the
global hoisted it above a flag test and cost five words). Spill read-backs use the same pair instead of `volatile` (`func_0019df20`).
CONDITIONAL (section J).

### H.9 Aggregate copies **[in matching.md, partly]**
A 12-byte copy where retail loads all three then stores all three is struct assignment of an existing `{f32 x, y, z}` (`RwV3d`). The
`ld`/`lwc1`/`sd`/`swc1` form appears only when b210 knows the slot is 8-aligned: struct locals (each top-level local gets its own 16-byte
slot), element 0 of a local array, or a global declared `union { Vec3 value; s64 align; }`; a member of a packed frame struct gives three
`lwc1`. A `{u64; f32}` struct copies 16 bytes. Dissolve a packed frame struct into separate locals when slot spacing says so (`func_001cff00`,
`func_0017ea10`). 64-byte struct copies are b210's own expansion (`*(T *)d = *(T *)s`). A global-to-global `g_dst = g_src` of 16 bytes is
`lq`/`sq`. `__int128` is a real type that lowers to `lq`/`sq` (`effBlurFilter` `func_004ab3f0`); no comparisons. `lq`/`sq` is a block move;
compare a narrower reload. ALLOWED. P3 negative: `evtMainUpdateUnitNodes` with `{f32,f32,f32}` emits three `lwc1`, worse than `{u64; f32}`. An
eight-byte position argument is a two-float aggregate by value (retail `ld` vs ours `ldr`/`ldl`; `func_0032f4d0`); colour bytes from an
integer argument are a 4-byte `RGBA` struct by value with the bytes in `s32` locals (`func_002cacd0`).

### H.10 A gp-relative float load is usually a literal, not a variable **[measured P3]**
A float constant whose low 16 bits are not zero cannot be built with `lui`; MWCC emits an `R_MIPS_LITERAL` slot for it
(`@N` symbol, one per value per unit) and the linker merges equal slots program-wide. A static or global is an
`R_MIPS_GPREL16` reference instead; both are the same `lwc1 $fN,off($gp)` in the image, so `verify.py` and the checksum
cannot tell a literal from an `extern f32`/`static f32` that was invented for the slot. `python build/f2c/gpmap.py LO HI`
(scratch) lists, per word of the gp area, its value and every instruction that touches it: the pool is the run where
every slot is read by `lwc1` only, never written, has a non-zero low half, and equal values are shared by unrelated
units (`0x007cb0c0..0x007cb150`: `0.1f` by `btlUnit.c` and `mt_evtMenu.c`, `0.0125f` by `k_support.c` and
`btlFormation.c`). Spell such a slot as the literal (`0.12f`, `57.295776f`); names like `DAT_007cb110`, `fGpffff8398`
or `gPI2` for slots in that run are literals with a symbol name. A real small-data float has a `lui`-encodable value
somewhere in its neighbourhood, is written, or is read with a non-float load (`gBppPanelSpark*` at `0x007cc448`).
Whether a literal is loaded once or per use is the statement form, not literal-versus-variable: `printf(fmt, a * K,
b * K, c * K)` reloads `K` for each argument with `K` as first operand; `a *= K; b *= K; c *= K;` before the call loads
it once and multiplies variable-first (`func_001dfa70`).

### H.11 Operand order of a float product or sum is set by statement shape **[measured P3]**
- `x = a * K` emits `mul.s x, K, a` when `a` is a call result or a register value; `x = a; x *= K;` emits `mul.s x, a, K`
  (`reach = RwV3dLength(&dir); reach *= half;`, `side *= 0.21875f`, `reach = distance1; reach *= 1.75f`: btlCamera `FUN_002a4c70`,
  `FUN_002a8150`).
- A ratio written inside a sum (`1.8f + 1.2f * (1.0f - (f32)timer / 30.0f)`) loads the constant factor *after* `1.0 - ratio`; with the
  ratio in a local first (`t = (f32)timer / 30.0f;`) the factor is loaded ahead of it, as retail does after its `div.s`. The local must
  have more than one definition in the function (one `t` shared by the sites): a single-definition ratio is sunk back into its use by
  expression propagation and nothing moves (`FUN_00252340`, 43 -> 28 with one site, -> 4 with the shared `t`).
- `mula y; madda x; madd z` is the plain `x*x + y*y + z*z`; when retail *reads* the operands in another order (y, then a computed z,
  then x) the early ones are locals set before the sum (`func_00249c10`).
- `A * cosf(r) + B * sinf(r)`: the first call is the *left* product's and the `mula` is the right product; for `-` the first call is the
  right product's. Two rotated coordinates that both call `sinf` first are `x*cos - y*sin` and `x*sin + y*cos`. The reloc-masked edit
  count does not see swapped `jal` targets (`tools/verify.py` does; `build/f3/try.py --side` marks them `J`).

### H.12 A float constant in a callee-saved register coloured after a declared local is a declared local **[measured P3]**
`tools/rareduce.py` + `tools/ra_sim.py --class fpr`: a float local is computed straight into its declared vreg (no temporary and copy as
for a GPR `addiu`, F.13), and a literal shared across blocks becomes the first frontend temporary after the last declared local. The
last pass is ascending vreg, so that temporary is always coloured before every declared local. When retail has the literal's holder in the
*higher* register (`extent $f20`, `0.5 $f21`), the holder is a declared local numbered below the other one, and it survives constant
propagation only with two reaching definitions (assigned in both arms of the `if` that precedes its first use; one assignment or an
initialiser is propagated away: measured 26 -> 26). btlCamera `FUN_002a4c70`, 26 -> 0 with `half` declared before `extent`.

## I. Stores, reloads, dead code

### I.1 Reload after a store **[new]**
`sw v,0xc($s2); lw $s3,0xc($s2)` where ours forwards the register: b210's peephole. `#pragma peephole off` reproduces it (`func_003c3e90`,
`func_003e2570`, `func_003e8080`) instead of ordinary-memory `volatile`. It also removes the `dsll32/dsra32` after a fresh `lw`, so a body
needing both a reload and the 64-bit guard cannot have both (`func_003bcd50`, `func_003d0460`: floor). CONDITIONAL (section J).

### I.2 Dead compare with no branch **[new]**
Retail `c.lt.s; nop` with no `bc1`: an `if` whose result is unread. The frontend deletes the assignment and the `if`; `opt_dead_assignments
off` lets the backend drop the branch but keep the compare (`func_00174e10`). Five source spellings failed. CONDITIONAL (Megami dead-code
exception: retail trace, no live form, comment names the trace).

### I.3 A trailing dead arm must carry its dead store **[new]**
Retail ends an if/else-if chain with a compare nothing consumes. An empty arm is deleted with its compare; `else if (x < 0xA0) { res = 0; }`
with `res` already zero keeps the compare (`func_0018c7e0` 40 -> 2; `func_001fbb50` two insns short -> exact). Signature: object 1-4
instructions short. CONDITIONAL, strict: this is a dead store, allowed only under the Megami dead-code exception.

### I.4 An emptied arm with its own `b` stub: what leaves it, and what does not **[measured P3]**
Retail: `c.lt.s; bc1f BODY; nop; b END; BODY:` (or `beqz; b`) where an `if` gives one inverted branch. The then-arm existed and b210 emptied
it after the branches were laid out. Measured on `btlFormationUpdateStepPacket` (stub at 0x002B80DC / 0x002B80E4):
- The arm survives only when it assigns a variable that the else arm also assigns (b210 keeps an if/else whose two arms assign one variable)
  and the assignment leaves no code, i.e. a copy the allocator coalesces. A self-assignment of any such variable measures 0 edits; a
  self-assignment of a variable the else arm does not assign folds.
- An empty arm, a null statement, `(void)x;`, a dead block local and an empty inline (with or without parameters) fold to the single branch.
- A redundant constant store (`x = 0.0f;` where `x` is 0) also leaves the stub, but it is a definition: it ends the live range of the value
  `x` held before, and the registers show it (retail kept the earlier zero in `$f22` through the arm and reused it as an `adda.s` operand;
  291 edits). Check the registers before proposing one.

So the acceptable sources of such a stub are a redundant store with a meaning of its own whose registers agree (`FUN_0022c8a0`, `FUN_002265D0`,
`K_FldEvent_IsPcNearSceneModel`) and a copy between two real variables that the allocator coalesced (`header = file`, `K_FldFBN_PlaceNpcModels`). When
retail shows neither, it is a floor: a bare self-assignment is a self-cancelling placeholder chosen for its codegen and stays banned
(project ruling; `002b7c50` rests at 11 edits with the measurements in its Residual).

**The recipe that closes most of these: give the looked-up value its own variable and assign the result variable in every arm.**
`special = btlBossGetUnitGeometryOverride(unit); if (special != NULL) { result = special; } else { result = <table entry>; }` (`btlUnitGetActorGeometry`, btlUnit.c,
nd 43 -> 0: the Residual had read retail's `jal; beqz BODY; nop; b END` as "a one-case switch on a pointer"); `next = resource->next; if (next
== NULL) { if (type == 3) { resource = head(1); ... } else { resource = next; } } else { resource = next; }` (`FUN_0037b5d0`, mt_evtMenu.c, 18
edits -> 0: its "three unconditional jumps" were one real arm exit and one stub per copy). The test-and-overwrite form on one variable
(`result = f(); if (result == NULL) result = ...;`) is the same program and folds every stub. Signature to search for: retail has `b END`
instructions that ours lacks, each right after a conditional branch that skips exactly it or at the tail of an if/else chain. The second
variable must be a real value of the code (a lookup result, a successor); the declaration position did not matter in either function.

## J. Pragmas (CONDITIONAL, last resort)

A per-function toggle is a last resort: look for plain C first, state unit-wide settings once at the top of the file, use scoped `push`/`pop`,
and write what was measured (symptom, residual before and after, nd, instruction count). One function matching under a pragma is not unit
evidence. b210 reads the state in force at the function's **opening brace**, so a pragma bracketed inside a body does nothing; a file-position
pragma stays on for every later function (P4 `tools/pragma_scope_audit.py`, P3 lint P003). An unknown pragma is silently ignored: verify a new
spelling changes the object bytes.

| Pragma | Signature in the fndiff | P4 anchor | Caveats |
| --- | --- | --- | --- |
| `opt_loop_invariants on` | constant or table base in the preheader; compare operands swapped; object short | G.1 | opposite where retail rematerialises |
| `opt_propagation off` | retail keeps a named copy or staged load; masks written `(u16)call()` | F.4, H.8, C.2 | hoists `0xffff` into a register unless the other masks are per-use `u16` conversions |
| `opt_common_subs off` | retail reloads an address or constant | `func_001a2d70`, `func_00165380` | P3 lint H003; moves the `cvt.w.s` destination to `cvt.w.s $f1,$f1`, so a residual there may be pragma-induced |
| `opt_lifetimes on` | retail reuses a variable across two loops; Ghidra-split variables | `func_001b11c0`, `func_00283490` (485 -> 82) | only where retail visibly reuses a variable |
| `opt_dead_assignments off` | compare without branch; constant rebuilt in a loop | I.2, `func_001b1020`, `func_001dbba0` | file-wide it cost a match in `btlOrder_grouped.c` |
| `opt_pulloutconstants off` | `1.0f` rematerialised in the preheader | `func_004941f0` | un-hoists constants retail pulls out (`0048b340` 54 -> 82) |
| `peephole off` | reload after a store | I.1 | removes the 64-bit extension after a fresh `lw` |
| `no_branch_likely on` | `beql`/`bnel` in ours, plain branch in retail | `func_003bd560`, `func_003bd680`, `func_003be910`, `func_003d81a0` | scan retail for opcodes `0x14`-`0x17` first; none there and one in ours means the likely form is wrong. P3 (tools/regsave_scan.py decode): 0 game-group functions contain branch-likely, matched or not; `rw/` NONMATCHING 45, `cri/` 753, sce/libc 234, so this knob is for those units, not game code |
| `auto_inline on` | standalone copy must survive | C.7 | restore `off` after the cluster |
| `optimization_level 3/4`, `tailcall on` | object size wrong; frameless `j` | exhausted on close floors; `func_00512b90` | level 0/1 move the float-to-unsigned temporary; `tailcall` also removes the frame |
| `optimization_level 1` + `opt_common_subs on` | only `$s` colours differ and retail's order needs single-definition locals at their declared numbers | `FUN_001d5a90` (20 -> 0) | F.13: the level itself is the lever; H003, so only with the exhaustive level-2 scan and the neighbour check recorded |

Measured, not levers: `opt_repositioncode on` and `opt_rotateloops on` moved nd by -12..-42 on some functions and +20..+235 on others.
`optimize_for_size`, `inline_depth`, `register`, `#pragma alias`, `opt_cse` are inert. `opt_pointer_analysis on` crashes `mwccgap`;
`opt_generateconditionalassignments on` and `opt_markcounterloops on` can hit internal compiler errors. 120 spellings of 60 further knobs
against eight representative floors closed none (P4): do not re-sweep. Get the structure right first, then one pragma at a time; a pair sweep
misses wins that are two pragmas deep (`func_00413640`, `func_003d2240`).

## K. Wrong compiler or flags for the unit

b210 `-O2` is right for Atlus code. The signatures below belong to the translation unit, not to the source; recognise them before grinding.

### K.1 Scheduled delay slots; the missing `nop` before `jr` **[new]**
`#pragma schedule on` fills delay slots and removes nops. In P4, 212 byte-exact first-party MATCH functions held 2,909 branches and zero
filled slots; in guarded bodies the pragma only deleted nops and hid a 6-14% instruction surplus (five bodies). P4 fixed "one word short
before `jr`" with it only in vendor code (`func_003c4bc0`, `func_003b6da0`: 54.7% -> 95.3% on decomp.me). **P3 measurement** (baseline report
plus `image.bin`, branches/jumps/calls whose delay slot is not a `nop`):

| group | MATCH: functions, sites, filled | NONMATCHING: functions, sites, filled |
| --- | --- | --- |
| game (first-party paths) | 6,938, 62,658, **0** | 1,253, 76,824, **0** |
| `rw/` | 306, 480, 294 | 1,434, 24,904, 15,682 |
| `cri/` | 797, 1,566, 1,331 | 2,705, 19,034, 17,171 |
| sce, libc, libgcc, crt0 | 65, 145, 50 | 554, 9,032, 7,086 |

(Recomputed with `tools/regsave_scan.py`'s decoder; regenerate with `python tools/regsave_scan.py --report build/baseline_complete.json --status NONMATCHING`.) Game code is unscheduled: a missing `nop` there is not fixed by `schedule on` (BANNED in game units). `tools/regsave_scan.py` also flags the reverse: `FUN_0040a7f0` in `fclShopMisc.c` sits under a leaked `#pragma schedule on` (object has 71 filled delay slots, retail has none); `tools/pragma_sweep.py ... --only --knob 'schedule off'` takes it from 1130 to 387 edits and 698 to 762 instructions (retail 745-748), the P4 "count manipulation" pattern. `rw/`, `cri/` and the SDK/libc units are
scheduled builds; CONDITIONAL there, only where the retail window itself shows filled slots, and better as a unit setting.

### K.2 `movz`/`movn` **[new]**
b210 never emits conditional moves at any `-O` level, with or without `,p` (P4: ten idioms, five levels, both pragmas; zero in 6,104 matched
functions). Builds 74, 119 and 151 emit them from a plain ternary. Retail `movz`/`movn` therefore means a different unit build or inline asm
in the original, never a source lever. **P3**: 0 game-group functions contain them; `rw/` NONMATCHING has 72, `cri/` 263, sce/libc 76. Matching one with
`asm volatile` or `.word` in a first-party body is BANNED.

### K.3 `sd` saves of `$s` registers: ee-gcc **[new]**
b210 saves callee-saved registers with `sq`; ee-gcc units use `sd` (P4 `config/gcc_units.txt`; P4 found none unmatched in first-party code). **P3**
(prologue decode, `$ra` excluded): no game-group function, matched or not, saves an `$s` register with `sd`; `rw/` NONMATCHING 107, `cri/` NONMATCHING
1,686 (28 matched), sce/libc/libgcc 336. An earlier count of "five game functions" was wrong: those `sd $sN, 0($sp)` rows are outgoing stack
arguments (B.6), not saves. Absolute getters (`lui $v1; jr $ra; lw $v0,%lo($v1)`) and framed tail jumps (`addiu $sp; sd $ra; ld $ra; j; addiu
$sp`) are ee-gcc shapes too. `python tools/regsave_scan.py --retail FILE` lists these signatures per function.

### K.4 Alignment `nop` after a filled back-edge: `-O2,p`; other prologue floors **[new]**
An alignment `nop` after a back-edge delay slot so the next forward target is 8-aligned never comes from plain `-O2`. `,p` is command-line
state: no pragma reaches it and it survives `optimization_level`; a whole-tree `-O2,p` loses most matches, so it is a per-unit decision (P4
`config/speed_units.txt`). It also keeps a real divide where `-O2` strength-reduces to a multiply (`func_00413290`). P3 cannot test this class
until `verify.py` and `build.py` carry per-unit flags. Open floors across every cached MWCC build and flag set: `lw` before `sd $ra` (22
windows, `func_003cc250` nd 4) and a parameter `move` between `sq` saves (`func_003c47c0`).

### K.5 RenderWare 3.7 block: b119 `-O4,p -inline auto` **[new]**
P4's middleware block is RenderWare Graphics 3.7 built with MWCCPS2 3.0.1 **build 119** `-O4,p -inline auto -DRWBUILDNUMBER=55`: `-O2` inverts
a plain `while` to bottom-tested, retail's loops are top-tested, and levels 3/4 keep verbatim SDK source exact. 360 functions fingerprinted
byte-exact against the 3.7.0.2 sources at `-O4,p` (259 at `-O3,p`, 130 at `-O2,p`). P3's `rw/` group shows the same signatures (K.1-K.3), so a
top-tested loop or filled slot in `src/rw/` is a unit property. P4's caution: b119 prologue scheduling is unit-state dependent; keep whole
units rather than carving single functions. Status here: the RenderWare 3.7 library functions are `INCLUDE_ASM` pending a clean-room
decompilation from the binary ([vendor-code.md](vendor-code.md)); these findings are the starting point for it.

## L. Do not port (BANNED constructs found in P4 bodies)

Do not copy these from P4 sources, notes or archives even where they carry a P4 `MATCH`:

- Ordinary-memory `volatile` as steering: a volatile lvalue to delay an address across a call (`br_res`, and P3's old matching.md), `volatile
  u8 *` to keep reloads (`func_0045ed60`), `*(volatile f32 *)&angle` read-backs (`func_0019df20`). P3 has these in `itfMesManager.c`,
  `mt_evtMain.c`.
- `lq $2`/`sq $2` inline asm to avoid `$v0` (`func_00485630`, `func_00485870`, `func_0048d8c0`, `func_0048cdf0`, `func_00497ce0`); `.word` or
  asm bodies for ordinary computation (about a third of the P3 donors P4 found were `asm __volatile__`: classify a donor before copying).
- `COPY_VEC4` with reversed declarations (`float w, z, y, x;`) to rotate loads; one-element-array copies `*(f32 (*)[1])&pos[0] = ...`
  (`func_004aed70`); comma struct-copy `(0, p[i].u).member`.
- Identity casts, `& 0xFFFF` on a narrow value, `(u32)` on a `u32`, or a self-assignment added only to create a copy use or break CSE (F.4
  without retail evidence; P4 "identity-conversion sweeps"); `tools/varchoice.py` style "pick another dead variable" renames.
- Placeholder frame structs with `pad00[0x90]` members (`func_00330060`); a dummy `else` store outside the dead-code exception (I.3).
- Conflicting block-scope prototypes to change mask or promotion order (`func_00178870`, `func_00232c70`, `func_003146f0`), old-style `func()`
  calls passing whatever is in a register, `extern` omitting parameters the caller keeps live (`func_0048aff0` declared with one of three).
- Uninitialised reads (`(first != 0) || (d < best)` reversed to read `best` early).
- Hand-expanded float-to-unsigned, align-up shifts (`>> 6` branch for `/ 64 * 64`) or signed modulo (`x & 1` plus correction): write the
  operator.
- `register` on locals (ignored at `-O2`; lint H008) and `#pragma alias`; raw permuter output with `new_var` temporaries, self-assignments,
  mask or comma tricks; `schedule on` in a game unit (K.1); a per-function pragma justified by one function.
- Flat word-array, cursor or raw-offset reads of a typed struct (`MEMBER()` rebuilds, `u8 *` plus offsets once the layout is proven): type the
  access first, then one access at a time (b210 treats `u8 *` as aliasing everything). P3 lint S001 reports them as info.

## M. Known b210 floors (measured)

A floor is measured, not proven. Keep the best C behind `NONMATCHING` with the residual and the scores of the variants tried, and re-check
when a new source shape, hypothesis or unit configuration appears.

| Floor | Evidence | Check before accepting |
| --- | --- | --- |
| Parameter-to-saved-register `move` order at entry, colouring exact | `func_0028fc40`: five spellings, all pragmas tied | C.6: is it really parameter declaration order? |
| Adjacent independent loads or stores swapped | `func_003b7ca0` (16 spellings) | H.9; snapshot placement (`func_001c79f0` was called source-invariant, then closed) |
| `adda.s` operand fields | six spellings, order invariant | H.7: the field order, not the value |
| `mul.s` `fresh * invariant` canonicalised invariant-first | P3 `gc_pose 250a30` | H.7 |
| Both operands of a commutative op already live in fixed registers | many `addu` | E.5 (element address as a value), then the E.1 helper boundary |
| `lw` before `sd $ra`; parameter `move` between `sq` saves; framed tail jump; absolute getter | 22 windows, every build/flag; ee-gcc exact | K.3, K.4 |
| Halfword-load unsigned guard folded | `mdlAdvanceLayer` family | B.7 |
| Reload after store together with the 64-bit guard | `func_003bcd50`, `func_003d0460` | I.1 |
| Retail rematerialises where b210 CSEs (non-argument cases) | `func_002e5000`, `func_00169780`, `func_00164230`, `func_003742b0` | E.3 |
| Call result in `$v0` for the first uses, copy in `$s` for the rest (two names, one allocation) | mdlEffect constructors; trace in M.1 | flat header-pointer aliases fail; use the real header-plus-payload allocation type where known |
| `slti $vN` + `beqz` | never observed | D.8 |

### M.1 Two names for one call result: model the enclosing allocation **[traced P3]**
Retail (`FlashDirectionalCloneBlock` and 14 sibling constructors in `mdlEffect.c`): `jalr; move $s2,$v0; addiu $v1,$v0,0x10; sw $v1,0($v0); sw $v0,8($v0)`,
then every later use of the block through `$s2`. The original sequential spellings with flat header pointer aliases give `addiu $v1,$s2,0x10; sw $s2,8($v0)` (nd 2-3).
Trace: `mwccps2-debugger` experiment `experiments/p3_alloc_chain_v0` (run `build/alloc-chain-v1`, direct and instrumented objects equal).
The first PCode divergence is `codegen_entry`, one instruction. With the call result in the frontend temporary `r48` (`dmove r48,r2`, r2 = `$v0`)
and the locals `tmp` = r35, `raw` = r37:

| source | codegen_entry | before register allocation |
| --- | --- | --- |
| `raw = (u32)(tmp = alloc(...));` | `tmp = r48; raw = r48` | header stores use `$v0` (r48 propagated, `tmp` gone), `raw = $v0` |
| `tmp = alloc(...); raw = (u32)tmp;` | `tmp = r48; raw = tmp` | header stores use `tmp`, which becomes `raw`'s register |
| `raw = (u32)alloc(...); tmp = (T *)raw;` | `raw = r48; tmp = raw` | header stores use `raw` |
| `raw = (u32)initHeader((T *)alloc(...))` (inline returning its parameter) | `param = r48; ...; ret = param; raw = ret` | header stores use the inline parameter, coalesced with `raw` |

Copy propagation replaces a single-definition local by its copy source only when none of the local's uses is itself a copy (F.3). The
header pointer has to be such a local *and* the long-lived handle has to be a second, direct copy of the same frontend temporary; in every
sequential form one name is defined as a copy of the other, so the copied-from name keeps a copy use, is not propagated, and is coalesced with
the handle into `$s2`. Only an assignment expression used as a value (`raw = (u32)(tmp = call())`) makes the frontend copy one temporary
into two locals in the flat-header experiment. Do not use that assignment chain to get a match.

**Typed allocation, measured in `mdlEffect.c`:** `003398c0`, `0033a4d0` and `0033b1c0` allocate a state header and a flexible array of their actual particle type. Allocate the enclosing type, take the header address, initialize its array pointer from the member and its owner from the allocation, then publish the live state. Scoped `opt_propagation off` preserves the initialization and live views (nd 3 → 0 each). `00332070` closes the same two-word floor with its typed header and sample array; only the descriptor-sized parameter and work blobs that follow use byte storage.

### M.2 One callee, two argument widths: the alias family was the ABI **[new]**

`FUN_002a3e80` (btlCamera.c, `0x002a3e80`) exists in the tree under six names: the real one plus
`_ab330`, `_side`, `_action`, `_b280`, `_call`, each a `#pragma alias` with a different parameter list.
The *order* differences are harmless — a `f32` argument travels in `$f12` whatever its position, so
`f(action, pos, target, mode, distance)` and `f(distance, action, pos, target, flags)` fill the same
registers. The **width** of the 5th argument is not harmless, and it is caller-specific:

| single prototype | failing caller | retail | object |
| --- | --- | --- | --- |
| `(f32, u8*, u8*, u8*, u16 flags)` | `002b2060` (passes `u32 uVarMode`) | `daddu $a3, $s0, $zero` | `andi $a3, $s0, 0xffff` |
| `(f32, u8*, u8*, u8*, u32 flags)` | `002b21f0` (passes `u16 mode`) | `daddu $a3, $s0, $zero` | `andi $a3, $s0, 0xffff` |
| `(…, u32 flags)` and `u32 mode` in `002b21f0` | `002b21f0` | `daddiu $a3, $zero, 0x3` | `addiu $a3, $zero, 0x3` |
| `(…, long flags)` / `(…, u64 flags)` (with matching local) | `002b2060` **and** `002b21f0` | as above | both drift |

Retail passes the 5th argument untruncated at every site, so the callee reads it as ≥32-bit; but one
caller hands over a 16-bit value and another a value whose constant is materialised with `daddiu`
(a 64-bit immediate). Five alias spellings are the only source that expresses all three callers at
once. Collapsing the family costs exactly one match, at whichever end is changed: demote
`002b21f0` (its `mode` is the smallest body of the three) or keep the family. Floor as of this run.

Check before accepting: whether `002b21f0`'s `daddiu` really wants a 64-bit `mode` (B.2 lists
`daddiu` as *not* a floor) — if a 64-bit local plus a `u64` parameter can be made to match both
callers, this closes.

**E.8 applied to the whole family, measured:** the true parameter order read off retail is
`(action, unitPos, targetPos, distance, flags)` — the float is the **4th** argument, not the 1st, and
`002b1cf0`'s `addiu $a1 / addiu $a2 / lwc1 $f12 / addiu $a3` sequence says so. Moving the prototype
to that order and re-ordering all 47 call sites (registers unchanged) was tried:

| function | before | after float-4th prototype |
| --- | --- | --- |
| `002b1cf0` | 4 edits, demoted | **MATCH** |
| `002b2060` | MATCH | MISMATCH — still `andi`, its `u32 uVarMode` meets a `u16` parameter |
| `002b4bc0` (`btlCameraInitStateAssist`) | MATCH | MISMATCH, 1 instruction: retail issues `lw $a0,0xE0($a0)` *after* the constant-float argument, the float-4th form issues it before |

Net −1 (`105` vs `106` MATCH for the file), so the change was reverted. The order fix is real and
closes `002b1cf0`, but the width and the constant-float scheduling are separate floors; the family
needs all three settled together before it can be collapsed. Recorded rather than landed.

### M.4 Per-arm epilogues: the goto is the shared-exit spelling **[new]**

`func_002facc0` (`btlBoss.c`, the boss-mode packet factory) is a 21-arm `switch` over the encounter id
where most arms are `return btlBossCreateModePacket(n);`, three arms call the packet builder, discard
the result, and share the `return 0` at the end. C.5's result-variable spelling (assign the arm's value,
`break`, one `return result;`) does **not** close it here, because retail keeps a *separate epilogue per
arm* instead of merging the tails:

| source shape | object | retail | edits |
| --- | --- | --- | --- |
| `goto btlBossReturnZero` for the three discard arms + `default:` label (HEAD) | 625 | 625 | **0 — MATCH** |
| `result = X; break;` per arm, single `return result;` (the `btlBossCheckDefeat` C.5 shape) | 562 | 624 | 96 |
| `return X;` per arm, arms ungrouped, no goto | 694 | 628 | — (reshapes the binary search) |
| `return X;` per arm, HEAD's `0x1b1/0x1b2/0x1b3` grouping kept | 628 | 624 | 35 |

C.5's inline-helper trick also fails to transfer: the arms already call the inline
`btlBossCreateModePacket`, so there is no helper `return` to steer onto the shared block — the
difference is purely in the arm *tail*. The goto is the only source shape tested that keeps retail's
per-arm epilogue; treat it as the floor for this family and do not "clean" it away.

Check before accepting: whether an arm-local `result` copy that the allocator later coalesces (C.5's
"inverse" case) can be forced by making the discard arms call a helper that returns the value into a
second name — not tried.

### M.3 A callee whose callers pass a stale register **[new]**

`btlCameraRoundupUpdateFrame` (`btlCamera.c:8842`) is defined `(int cameraAddress, float scaleFactor)` and reads
parameter 1 as a `BtlCamera *` (`camera->focus.position.x`, `camera->fovRad`,
`btlMainCurveReset(camera, …)`), and it matches. Both of its callers pass **one `f32`**:

| site | source | what lands in `$a0` |
| --- | --- | --- |
| `btlCamera.c:8895` (`FUN_002b4fd0`) | `btlCameraRoundupUpdateFrame(DAT_007cad94)` | nothing — the stale register |
| `btlVoice.c:3730` | `btlCameraRoundupUpdateFrame(uGpffff8108)` | nothing — declared `extern void btlCameraRoundupUpdateFrame(float)` in that unit |
| `btlVoice.c:543` | `extern void btlCameraRoundupUpdateFrame(float);` | the declaration itself says one argument |

Re-deriving the definition as `(f32 scaleFactor)` forces the body to fetch the camera some other way
(`&gBtl->camera`), which adds the `lw`/`addiu` retail does not have; making the callers pass a camera
adds an argument retail does not have. The retail bytes are consistent with the game calling the
function with a **stale camera register** at both sites, which no single plausible prototype can
state. Floor until someone is willing to demote one end.

Check before accepting: whether the callers' `$a0` is really unset. If one of them is reachable only
through a dead path, demote that one.

Not floors (P4 closed each after calling it one): saved-register rotation (G.1; `func_0047e0f0` was a pragma shadow), commutative `addu`
(E.1), `slti $at` (D.8), switch order (D.4), boolean tail layout (D.9), COP1 accumulators (H.4), 128-bit copies (H.9), `daddiu` (B.2),
float-to-byte tail colour (H.2), float global/field order (H.8), forwarded reloads (I.1), the s64 normalisation family (B.1). A sub-50-word
tail is mostly allocator noise (work above 100 edits first); an opcode-class fix that shrinks the object is not a fix (`func_00308f40` 402 ->
378 of 427 insns); a word score outside the 3% instruction-count gate is not comparable to one inside it (`func_0035fd60`).

## N. P3 validation log

Run with `tools/fndiff.py` and `tools/verify.py` (file-level status counts before and after):

| Function | Lever | Result |
| --- | --- | --- |
| `FUN_003f0d60` (`src/Event/Fcl/fclShopMisc.c`) | C.5 join copy | **MATCH**, nd 0, 340 B in 352 B; file 196 -> 197 MATCH, no other status changed; refutes the "confirmed b210 floor" note (commit a8a4fb11d) |
| `evtMenuChoicePage` (`mt_evtMenu.c`) | C.7 `static` callee for `move $v0,$a2` | no change (nd 2); `evtMenuMoveListCursor` is already defined in the same file |
| `evtMainUpdateUnitNodes` (`mt_evtMain.c`) | H.9 `{f32,f32,f32}` copy | worse: three `lwc1`/`swc1` instead of `ld`+`lwc1`; reverted |
| `evtEffectTableUpdateLoad` (`mt_misc.c`) | E.3 recompute vs CSE for `addiu $a0,$a1,0x14` | not closed: retail reuses the head's `param_1 + idx*0xb` in `$a1` for both `addiu $s0,$a1,0x38` and `$a0,$a1,0x14`; the current `entryResult - 9` is the best of six spellings (1 row; direct, `(u32)` and reordered forms 7-22 rows) |
| `FUN_00401170` (`fclShopMisc.c`) | F.2/F.4: four declaration orders, four conversion or alias spellings | all tied at 5 words, flag-first compare 9; reverted. Single-definition locals fold to temporaries, so F.4 needs a real second definition or copy use |
| `FUN_00202A10` ... `FUN_00207010` (`bcm_main.c`, 16 functions), `FUN_0021F0C0`/`FUN_0021F150` (`bp_tex.c`), `FUN_003D4CD0` (`fclCombine.c`), `FUN_003F5AB0`/`FUN_003F5D10` (`fclShopMisc.c`), `scrComu0035fdb0`/`scrComu00360110` (`scrComuCommand.c`) | E.5 element pointer in a local | **MATCH** for all 23 (`probe_variants` nd 0, then `verify.py` on the whole file with no sibling changing status); `bcm_main.c` 70 -> 88 MATCH, `bp_tex.c` 48 -> 50, `fclCombine.c` 27 -> 28, `fclShopMisc.c` 180 -> 182, `scrComuCommand.c` +2 |
| `FUN_002024B0`, `FUN_002025E0` (`bcm_main.c`) | E.5 accessor `bcmListRow` (address as a value inside an argument list / reloaded per use) | **MATCH**; element pointer at the loop head scored nd 151 (address materialised early) |
| `FUN_00203630`, `btlVoiceInitMixRaidPacket`, `FUN_003F5830`, `FUN_0040B3A0` | E.5 and the reverse direction | not closed; reverse-direction and argument-order residuals are listed in E.5 (`FUN_00203630` later closed by E.8) |
| `h_campSystemUpdateMenuRecords`, `h_campSystemUpdateOldDocumentRecords`, `h_campSystemUpdateConfigRecords`, `h_campSystemUpdateFusionSpellRecords`, `h_campSystemUpdateQuestRecords` (`h_camp.c`) | E.5 accessor `campMenuItemAt(items, i)` (one helper, five functions; the settle check re-forms the address after the draw callback) | **MATCH**; a second element pointer at the check scored nd 70 (CSE with the loop's pointer) |
| mdlEffect geometry-block constructors | allocation result in `$v0` for the header stores, copy in `$s` | Flat aliases give nd 2-3 (M.1). The real enclosing allocation type closes the rotating and radial flash trio without a chained assignment. The remaining variants need their own measured layouts. |
| `func_001ce880` (`k_unit.c`) | E.7 first-access pointer | the `addu` closes, but retail's `sltu $v1,$zero,$a1; beqz` needs the boolean re-normalised (`active = active != 0` or `if (active ? 1 : 0)`, both banned); an inline `IsLoaded` helper and the value form `active = a && b` score nd 130. Kept NONMATCHING |
| `btlEfficacyGetResultIndexOnEscapeFailed` (`btlTarget.c`), `btlVoiceSelectPersonaChange` (`btlSound.c`), `func_0018f190` (`h_memcard.c`) | shared exit blocks read as switch layout (D.4/D.5): `case 0` written before `case 1` (retail tests 1 first); a switch arm that only `return`s plus a fall-out `return -1`; the main work inside `case 1:` of the status switch with `return status` after it | **MATCH**; the demoted nested-`if` forms scored nd 1-12 |
| `btlBossCheckDefeat` (`btlBoss.c`) | C.5 via inlined callees: encounters 0x1a4/0x1b4 run the same "boss unit still up" loop that 0x1a0/0x1a8 call out of line (`func_002e97e0`, `btlBossCheck1A8`); as `static inline` siblings the inner `return 0` lands on the copy-to-`result` block that retail keeps | **MATCH** (the inline `return` keeps the unthreaded block; the written-out loops threaded it, nd 2) |
| `evtEventViewerUpdateExit` (`mt_evtMain.c`) | D.1 arm placement: `else if (flag != 0 && call() != 1) result = 0; else result = -1;` puts the `-1` block last as retail does | **MATCH** (the `||` form with `-1` first scored nd 10) |
| RwCalloc size family (`func_001d7260`, `func_001b8b40`, `func_001e6d50`, `func_001e7290`) | C.3 hoist of the size argument | not closed. Retail loads the size ahead of the constant count for `RwCalloc` *and* ahead of the destination for the following `memcpy`, so the size is a converted expression in both calls. `HCdvd.fileSize` as `s32` takes `func_001b8b40` nd 8 -> 1 and the three `k_data` pack loaders 36 -> 18, but loses `K_Data_CreateFldBaseMdl` (MATCH; it passes `fileSize` to `mdlCreateFromRmdMemory` unconverted) and worsens `k_fldCamera`/`k_vpad`, whose local `memcpy` declarations take `s32`. `(s32)` casts at both call sites match `func_001d7260` (nd 0) but are steering casts on a `u32` value; not landed. The field's real type and the `memcpy`/`RwCalloc` size types have to be settled together |
| `mdlAnimLoopCallback` (`FUN_00314170`, `mdlManager.c`) | one typed control view and a shared rewind guard | **NONMATCHING** (nd 12): retail loads the signed index before testing the resource, without a second null-control check. Block-scoped locals reproduce the reloads but leave a second branch. The exact comma form is not used. |
| `Y_Misc_FindFollowerUnvisitedDirection` (`y_misc.c`) | C.5 result variable | not closed: retail sets `result` in `$s3` on every early exit and joins once; `result = 2; return result;` folds to `return 2` (nd 4 unchanged) and the reload of `mapX`/`mapY` between the tests blocks an `else if` chain without a comma expression |

Census (`tools/lever_census.py`, report `merged3.json`: 8,172 MATCH, first-party NONMATCHING with nd <= 40 outside `rw/`, `cri/`, `sce/`, `lib/`):
85 functions, 5,987 variants (pragma singles for 83 and pairs for 83, declaration orders for 71, `unset:` for pragmas in force). Three functions reach
EXACT, all by pragma alone, confirmed with `tools/verify.py` on a scratch copy of the whole file with no sibling changing status:
`func_001f0ad0` (`br_root.c`, nd 23) and `FldFrame_SectorSphereHit` (`k_fldFrame.c`, nd 16) with `opt_loop_invariants on`; `FUN_00245420`
(`bpc_main.c`, nd 8) only with the pair `opt_propagation off` + `opt_pulloutconstants off` (neither alone helps: weak evidence). Two more drop nd
by 2-3 (`func_00176210`, `FUN_00417030`). No declaration order and no `unset:` variant helped any function. Adding the missing prototype for
14 calls found no gain; two real prototypes made the function much worse (`evtMainUpdateWaitFlags` 31 -> 465, `FUN_003bf720` 11 -> 78), i.e. retail's callers use
the default `int` convention there, which is an ABI fact to record, not a prototype to add. `tools/pragma_leaks.py`: no unpopped `push`; the only
`schedule on` is the single-function wrap in `fclShopMisc.c` (`FUN_0040a7f0`), the only span to end of file is `tailcall on` in `bp_list.c`.

Other sub-nd-12 first-party residuals and the lever they point at: `FUN_00136750` frame `-0x40` vs `-0x50`, saved set equal (C.1 frame-gap
evidence); `evtEffectTableUpdateLoad` `addiu $a0,$s0,-0x24` vs `$a1,0x14` (E.3); `h_campUpdateRootMenuSelectionEffect` `$v0` vs `$t0` (F.9);
`FUN_003ada00`, `FUN_003aa720` register exchanges (F.7); `fclShopRefreshSellRow` `dsll32`/`dsra32` around `move $s5,$zero` (F.6, G.2).

## O. P4 tools: ported and still to port

Ported (this repository, `tools/`; they import `tools/verify.py` and never modify it; shared code in `tools/lever_lib.py`):

1. **`fnalign.py`** (ported): `python tools/fnalign.py FILE FUNC [--candidate BODY.c] [--quiet] [--levenshtein] [--dump JSON]`. Aligned edit script
   with registers, stack and relocations handled as in P4; EE-aware decode (rabbitizer R5900, so `sq`/`lq`/`adda.s` rows are compared, not `??`);
   caches the repo-wide marker scan (about 0.9 s per run against about 5 s for `fndiff`).
2. **`probe_variants.py`** (ported; replaces `probe_search.py` and `multiscore.py`): `python tools/probe_variants.py FILE FUNC (--dir D | --variants F |
   --subs J | --sub 'old=>new' | --decl-orders [N]) [--jobs 4] [--batch 16] [--sort nd|edits] [--json OUT] [--save-best PATH]`. Splices each variant
   into a scratch copy of the real unit, compiles with the project flags and prints nd, aligned edits, first-diff offset and instruction counts;
   about 0.6 s per variant, `--jobs` parallelises, `--batch` packs renamed copies into one unit (identical scores in the checks run).
3. **`pragma_sweep.py`** (ported): `python tools/pragma_sweep.py FILE FUNC [--pairs] [--levels] [--extra] [--knob 'NAME VAL'] [--only] [--jobs 4]`.
   Scoped `push`/`pop` wrap per knob (and pair), pragmas already in force at the marker are printed and skipped, illegal spellings are dropped
   (`warn_illpragma`), a count-gate warning fires when the baseline is more than ~3% off retail, and lint-H003 or `schedule on` winners are flagged.
4. **`regsave_scan.py`** (ported): frame size, saved GPR/FPR set, `$ra` slot and filled-delay-slot count, object against retail, for the
   NONMATCHING functions of a file; `--retail FILE...` and `--report JSON` give retail-only unit signatures (`sd` saves, `movz`/`movn`,
   branch-likely, filled slots) with no compile.
5. **`frameslots.py`** (ported): object stack offset -> retail offset map; flags moved, split (frame too short) and merged slots.
6. **`missing_prototypes.py`** (ported): calls with no visible prototype (headers counted), real signature from the definition, ranked by the
   argument count and by return types that would default to `int`.
7. **`pragma_leaks.py`** (new, covers P4's `pragma_scope_audit.py`): `python tools/pragma_leaks.py [--measure] [--json OUT] [--files F...]`. Tracks
   `push`/`pop`/`reset` down every first-party file, reports non-default pragma spans that run to end of file, cover two or more functions, or are
   `schedule on`, and with `--measure` scores every NONMATCHING function under each span before and after neutralising it in a scratch copy.
   Its model (and `pragma_sim.py`'s) is the one `tools/pragma_lab.py` checks against the compiler: `on`/`off` push, `reset` pops, `push`/`pop`
   restore values and the level but not those stacks, `optimization_level N`/`reset` re-apply the level's defaults to every knob.
   `tools/pragma_scope.py` (gate: `plausibility_audit.py --pragmas`) turns it into the check that no setting outlives the functions it is
   written around, across a unit's `#include`d parts.
8. **`lever_census.py`** (new): `python tools/lever_census.py --report REPORT.json --jobs 5 --json build/census_hits.json --md build/census_hits.md`
   runs the pragma singles and pairs, declaration orders, `unset:` variants for pragmas already in force, `regsave_scan` and `missing_prototypes` over
   every small first-party NONMATCHING function, lists each variant that reaches EXACT or lowers nd with its Megami status, and (`--protos-from`) scores
   the missing prototypes. Result of the first run: see section N.

Still to port: per-unit compiler and flag plumbing in `verify.py`/`build.py` (another contributor owns those files; P3's census shows 1,434 `rw/`
and 2,705 `cri/` NONMATCHING functions with unit-level signatures); `pragma_audit.py`/`pragma_scope_audit.py` (leaked-pragma audit; `pragma_sweep.py`
prints the in-force state per function); `opclass.py`, `tail_classify.py`, `switch_probe.py`, `table_order.py`, `solve_signedness.py`,
`gate_audit.py`, `floorboard.py`. Not ported on purpose (they need the optional external `mwccps2-debugger`, which is not part of this repository; see `docs/mwccps2-debugger.md`):
`regalloc_whatif.py`, `regalloc_order_search.py`, `spill_costs.py`, `b210_irdump.py`, `b210_micro.py`.

## P. Plausible-source cleanups: measured findings

Measured on `btlSound.c`, `mt_evtLoadSave.c`, `fclMisc.c`, `fclShopMisc.c` and `h_camp.c` while rewriting grandfathered bodies. `mwccps2 -O2 -S` prints the
object's disassembly, which is the fastest loop for a reduced test.

- **Pointer advance from a loaded base.** `record = source->records + i;` and `&source->records[i]` scale the index first and load `source->records`
  second; `record = source->records; record += i;` loads first (retail `lw base; sll/subu/sll; addu`). Closed `evtLoadUnitChildren` (nd 15 -> 0). It did not help the
  element address re-formed after a call (`h_camp` `h_campStatusUpdatePersonaListRecords`, `h_campSystemUpdateCalendarRecords`: retail adds the base first, the typed form index-first, nd 2).
- **A local array with a constant initializer is the `lw/lw/sw/sw` x 63 copy loop** (`lui/addiu @N; li 63; ...`): that is how `fclShopMisc`
  `FUN_00404750` and `FUN_004072d0` build their 18 and 28 entry key tables. A struct assignment from an `extern` struct uses `lq/sq` instead, and
  `memcpy` of the table is a call. The initializer then makes the unit own the data (`D_006AF3E0`, `D_006AF620` are the compiler's merged image).
- **Stack order of block locals.** The first declared local gets the highest address and sizes are not sorted: per-expansion block locals interleave
  (`table1, out1, table2, out2, ...`). Retail kept the 16 (30) output records above all tables, which is function-level `out0..outN` declared first, tables
  as block locals. Saved-register colours followed one set of loop link/result variables per branch (declaration order `rowLink, rowResult, ...`).
- **`s8` instead of `u8` for a field stored with -1** let `node->byte22 = -1` share the `-1` register (`mt_evtMain.c` `evtNodeCreate`, was nd 40, stale tag removed).
- **Struct copy width follows the member alignment.** A 20-byte key record of `u8/s16` copies as halfwords (`lh/sh`); one `u32` member makes it the word
  loop retail has.
- **A switch over a state word goes through a local pointer when retail biases one register.** `mt_evtMessage.c` `FUN_003a0b50` matched
  `addiu $s0,$a0,0xc0` (state at `0xc0`, other fields still at `4/8($a0)`) only after the body read and wrote the state through
  `u32 *phase = &work->dialogPhase;`; `switch (work->dialogPhase)` / `work->dialogPhase = n` alone fold to `sw ... 0xc0($a0)`.
- **Two pointers into one work block cannot be re-derived from a single typed base.** `mt_evtCustomEvent.c` `FUN_0039d550` (MATCH only as the
  decompiler body) keeps `work` in `$s1` and `&work->window` in `$s0` (frame `0x60`); every typed spelling with `work->window` lets b210
  rematerialise `work+0x20` from one saved base (frame `0x50`) and every later word shifts. `evtCustomEventAttachModel` is the same picture one level down:
  retail materialises the `started` flag as a real 0/1 variable and biases the slot base into a second register, b210 folds the flag to
  `sltu` and the `0x3b4` into the load. Both are demoted with residuals rather than reverted to the decompiler body. Recovered layouts are in
  `include/Event/mt_evtCustomEvent.h`: `EvtCustomMovieTaskWork` (phase/config/archive/stream/texture/fade/toggle/window at 0x20) and
  `EvtModelSlot` (`flags`, `model` at +4, 0xc bytes, five at work+0x3b4; the 0x78c list is `MtEvtCustomList10`).
- **A `u8`-returning predicate that retail compares against 1 is an `int`.** `evtMessageWindowIsDone` masked the result (`andi $v1,$v0,0xff; bne`)
  until its declaration and definition both returned `s32`; retail's `addiu $v1,$zero,1; bne` has no mask (its bytes were unchanged).
- **A new data symbol at an object's real start address resolves, so `X - 4` can be deleted.** `fclShopBGManager.c` `FUN_00413010` copied its layout
  table with `*(FclShopBgLayoutTable *)(DAT_006b0e64 - 4)` because the project's symbol sat four bytes into the record. The build links a *new*
  name there: `extern FclShopBgLayoutTable DAT_006b0e60[];` plus `layout.table = DAT_006b0e60[0];` is byte-identical to the `- 4` form and removes
  both the cast and the raw offset (`00395e20` used the same trick in reverse: its three texts are fields of `EvtCurveTextRecord`, not
  `(char *)base + 0x10`). The same reasoning replaces `u8 X[]` + record casts with one declaration per real record type
  (`FclShopBgRects10 DAT_006b0de0[]`, `…Rects6 DAT_006b0e30[]`).
- **A call through a `FUN_xxxxxxxx_suffix` name counts as `typed_alias`.** The audit's own `typed_alias` pattern matches any
  `(FUN|func)_[0-9A-Fa-f]{8}_\w+`, not just `#pragma alias` names, so `FUN_0016dd40_d010()` keeps a body flagged even after every pragma and cast
  is gone. `mt_evtCustomEvent.c` `FUN_003998b0` only audited clean once it called `FUN_0016dd40()` — the two spellings emit the same call, so the
  real name is free. Delete the `_suffix` helper and its `extern` with it.
- **A 16-bit field read with `lh` is `s16`, even where its name says event number.** `EvtMessageWork.eventNo` is `s16`: `FUN_003a0b50` stores it
  doubled plus a constant, and retail loads `lh`, not `lhu`. Changing `u16` to `s16` moved nothing else in the unit.
- **Dispatch through a function-pointer macro emits `jalr`.** `#define f(...) ((T (*)(...))f)(...)` over a function defined in the same unit calls
  indirectly (`lui/addiu/jalr`); `#undef` the macro around the definition and its direct callers instead of calling through an alias.

## Q. Model files: measured findings (`mdlFile.c`, `mdlManager.c`, `mdlEffect.c`)

- **Operand-order and temp lever for twin ports.** A named `difference` temp, or `record = base; record += i;`, fixed several `mdlFile` ports where
  the twin's expression order loaded or scaled in the other order (`probe_variants --subs` finds it in one run).
- **`(u32)` on a pointer passed to a K&R `memset` is not a steer cast here.** `FUN_00521408(vertices, 0, n)` with `RpMorphTarget::vertices` typed `f32 *` scores
  nd 17; `FUN_00521408((u32)geometry->morphTarget->vertices, 0, n)` is exact (retail loads the vertex pointer as an integer before forming the byte count).
  That replaces the old `volatile u32 *` read in the 9 wind/flash geometry-clear callbacks (`FlashRotatingResetGeometry`, `FlashRadialResetGeometry` ... `FlashTexturedStripResetGeometry`).
- **A 4-byte aggregate assignment is the compiler-opaque copy that keeps the reload.** `material->color = *(EffMeshColor *)&colour` after
  `colour.c3 = 0xfe` reloads the four bytes like retail; four scalar `u8` reads get the `0xfe` forwarded. This removed the `volatile u8 *` globals from
  `RingCircleResetTint`, `RingScaledCircleResetTint` and `RingWriteLineColour` (the colour global already exists as `iGpffffb854`, `LineNovaColor`; the duplicate `static u8 bGpffffb854..857`
  were deleted).
- **Integer pointer math is banned even when it matches.** `00318b90` (`mdlManager`) matched only as `(T *)((u32)entries + (u32)(i * 0x50))`; the
  typed `entries[i].rtAnim` and `entry = entries + i; clip = entry->rtAnim;` score nd 213 (retail forms `(entries + 0x40) + i*0x50` and loads through the sum).
  Demoted with a residual comment.
- **Packed-colour modulate (COP2 + MMI) as shared helpers.** `effectVuUnpackColor10Scaled`, `effectVuCopy10To11`, `effectVuMultiply10By11`,
  `effectVuScale10Bits`, `effectVuPack10` (`effect_vu0_internal.h`) reproduce retail's whole unpack-modulate-pack sequence, including the per-statement placement of the
  second spill and the `lui 0x437F` constant. Twenty callbacks (8 `FlashRotating`-family, 2 ring, 8 blur-filter, 2 thunder row writers) now read as typed C. All still miss (nd 135-388 with the compiler-owned transfer) for three reasons that are not source-expressible without naming `$sp` slots or GPRs:
  1. retail stores the packed result at `0x40($sp)` and reloads it before the copy (typed locals forward the register; a memory operand makes the compiler form the
     address in a register first, `addiu $v0,$sp,N; sw $v1,0($v0)`);
  2. the scale `lwc1` is scheduled before the first colour address (`addiu $v0,$sp,0x48`), retail has it after;
  3. the second unpack's transfers use `$v1` in the `V1` variants (the original asm hard-coded the register).
  They are demoted with residual comments (nd 37 to 161); a nested `static inline` helper that calls other inline helpers is not inlined (`jal`), so the
  sequence stays at the call site.
- **Frame-matrix setters have a real 4-argument signature.** `FUN_003238D0`/`FUN_003244C0` take `(block, translation, basis, scale ptr)` and `FUN_00324470` takes
  `(scale, block, translation, basis)`. The old 1-argument definition matched because the callee passes its own `a1..a3` through; a K&R `void FUN_003238d0();`
  declaration in front of a prototyped definition does not let a 1-argument caller compile (the definition's prototype wins), so the two NONMATCHING callers were updated.
- **An empty-asm barrier can be a plain widening cast.** `TrackRefresh`/`TrackApplyWidth` carried `asm("" : "+r"(value))` to make the final call load its
  `u16` argument first (retail `lhu $a1` before `daddu $a0`). `FUN_003342c0((int)ribbons, (u32)parameters->unk54)` is exact with no barrier and no temporary
  (a named `u16` local scored nd 8, the same as the plain call); `probe_variants --subs` found it in one run. The `EffTrack*` layouts from `polygon_track_internal.h`
  type the whole body.
- **A pointer passed to a `u64` parameter is zero-extended (`dsll32/dsrl32`) in every spelling** (`(u64)p`, `(u64)(u32)p`, `(long)p`, `(u64)(u8 *)p`, all nd 24), while
  retail passes `daddu $a0,$s1,$zero`. `FUN_00325D60`'s first parameter is `u64` because the MATCH `mdlEffectSetEulerRotation` forwards a `u64`; the one caller that
  holds a pointer (`FUN_0034FE80`) is therefore demoted with the typed body. Retyping the callee needs an edit to the MATCH caller.
- **`#pragma opt_propagation off` + a typed quad copy** reproduces the `lui; addiu; lq $v0,0($v0)` address-first form of the particle initial-state writer
  (`FUN_00324B50`): with propagation on, the global address folds into the `lq` (nd 13). Its return type is `u_long128` (retail returns the loaded quad); a `u32`
  return adds `dsll32/dsra32`.
- **VU0 length/normalise/distance kernels as shared helpers.** `effectVuLength3` (load, xyz length via `vsqrt`, `cfc2; mtc1` through a compiler-allocated transfer),
  `effectVuNormalizeStore10` (`vrsqrt` normalise + store) and `effectVuDistance3` (`vf10 - origin`, then the length) made `mdlEffectAnchorScreenScale` **MATCH** with a typed body and
  no hard-coded register or stack-offset asm. `FUN_0034D150` (direction initialiser) misses by 5 instructions with the same helpers: retail takes `$v1` for the vector address and `$v0` for the
  transfer (the original asm named `$v0`), the compiler allocates the address first. An early version of these helpers clobbered `$2` to get exactly that and matched, but a hard-register name
  in a helper makes the caller a gate-flagged claim; `FUN_0034D150` is demoted instead. Details that mattered: the zero-length test is `if (length != 0.0f) { normalise } else { (0,1,0) }`
  (the `== 0` form lays the zero block first, 18 instruction edits), and constant-address float words must be read through the array symbol (`DAT_0069c4d0_f32a[1]`), because
  `((EffectVuVector *)sym)->lane[1]` or a local pointer CSEs the address into `$s0/$s1` and grows the frame by 0x20.
- **Compiler-allocated colour transfers cost about 100 nd on the 20 colour-modulate callbacks** (nd 37-185 -> 135-388): retail keeps the sampled value in `$v1` and names `$v0` for every
  transfer, the compiler takes `$v1` for the transfers. The residual comments say so.
- **`m` operands give retail's two load forms.** `__asm__ volatile("lqc2 $vf10, %0" : : "m"(*value) : "$vf10")` prints `lqc2 vf10,16(a0)` for an element of a pointer parameter and
  `addiu v1,sp,N; lqc2 vf11,0(v1)` for a stack object, which is exactly how the original VU sequences address their inputs; a template with `0(%0)` and an `"r"` address always
  forms the address first. Switching `effectVuLoad10/11` to `m` operands changed no status in `mdlEffect.c`. With four more single-instruction helpers (`vsub`, `vmove vf12`, two `vadd`)
  `mdlEffectCatmullRomVU` (two COP2 sequences that named `$a0/$a1/$a2/$v1` and `$sp` slots) is **exact** as a typed body: seven `EffectVuVector work[7]` slots, `points[i]` loads, nothing named.
- **A thunk whose arity is unknown is called through a truthful block-scope K&R declaration.** `FUN_003243D0` forwards its arguments to `initBootChainStart` but is defined `(void)`; `FUN_003342C0` declares
  `extern void FUN_003243d0();` inside its body and calls it with 1 and 2 arguments. The second parameter of `FUN_003342C0` has to be `int`: with `u16` the K&R call promotes it (`andi $a1,$s0,0xFFFF`).
  The `(u32)` widening cast in `TrackRefresh`/`TrackApplyWidth` is then unnecessary.
- **`mdlEffect.c` has no grandfathered entries left.** The 20 colour-modulate callbacks and `FUN_0034D150`/`FUN_0034FE80` are NONMATCHING with plausible bodies.

## R. Panel files: offset macros to structs (`bp_tex.c`, `bcm_main.c`)

- **A quad of 0x40-byte vertices is `BpTexVertex quad[4]`** (`include/Main/Battle/Panel/bp_tex.h`): `BP_TEX_F32(dst, 0x40 + 0x10)` is `quad[1].u`. All 11 vertex writers, the
  texture accessors (`BpTexTexture`, `BpTexFrameData`) and the two `BcmPanel` field stores went exact with no temporaries. Two details: the colour copies must stay unrolled (a loop
  over the four vertices compiles to a loop, 78 instructions instead of 258), and a named `converted` temporary around each `(f32)color[i]` is not needed.
- **Keep an address in a register with a pointer local, assigned where retail forms it.** `FUN_0021D3B0`/`FUN_0021E380` hold the shared screen-depth word as `f32* screenDepth = (f32*)D_00960088_abs;`
  *between* the `u/v/reciprocalDepth` stores and the first `depth` store (retail's `lui/addiu $v1` sits there); assigned at the top it moves ahead of the call (4 instruction edits);
  reading `D_00960088_abs[0]` four times folds the address into each `lwc1` (nd 90).
- **A pointer field read through `(u32)` schedules differently from a `u32` field.** `FUN_00202830` passes `(u32)bpMisc001ff500(1)->datUnit` and retail's `lw $a0,0xA2C($v0)` comes *after* the
  selected-row address; the typed form loads it first (7 edits, every temporary or statement order the same). With the field declared `u32` the function is exact, but the callee
  (`FUN_003083F0`) takes `DatUnit*`, and the MATCH caller at `bcmPanel` still passes `(u32)unit->datUnit`, so the demotion stays.
- **`BpMiscNode` in `bp_misc.c` is `BtlUnit`** (`flags 0x9C`, `datUnit 0xA2C`, `next 0xA34`); a header for it would just duplicate `btlUnit.h`.
- **Integer pointer math in `h_camp.c` (new gate rule).** `*(int*)((int)workData + i * 4 + 0x58)` is `workData[0x16 + i]` on the `int*` work area; when the index form leaves only the commutative
  `addu` operand order different (`addu $v0,$s0,$v0` wanted), an element pointer written `slot = workData + 22 + i;` (not `&workData[22 + i]`, 13 edits, and not a hoisted `workData + 22`, 160) is exact
  (`h_campStatusDestroyPersonaDrawTask`, `h_campItemDestroyNewItemTask`). `h_campSkillDestroySkillDrawTask` stays 1 instruction off with every spelling (nd 2) and is demoted. A `void*`
  persona read as `*((u8*)p + 4)` is `((DatPersonaWork*)p)->level`.
- **Cleared from the `h_camp.c` grandfathered list (6):** `FUN_00133780`, `h_campPersonaDispCtlDraw`, `FUN_00141590`, `h_campItemOpenItemsTab`, `FUN_00145350`, `FUN_001548a0`
  were cleaned without splitting the unit: one full-shape `FUN_00114450` declaration for the 7-argument callers, one `h_permixefcStartTransition` prototype for about 440
  call sites, and the per-unit `#define`/`_buffirst_subb` scaffolding removed. The record is in the
  [census appendix](tu_census.md#appendix-a-h_campc-unit-shape-and-per-callee-prototypes).

## S. Twin-port findings: `k_clump.c`, `btlTarget.c`

- **Local RW layouts for a unit that includes only the thin `rw/rpworld.h`.** `RpAtomic` (`object` 0x00, `geometry` 0x18, `renderCallBack` 0x48) and `RpWorld` (`matList` at 0x10) are declared at the top of
  `k_clump.c` "with the fields this unit touches", like its existing `RpMaterial`; the callback contexts become `KClumpAtomicSearch` / `KClumpIntSearchContext`. `*(void**)(o + 4)` is `((RwObject*)o)->parent`.
  All eleven grandfathered functions are MATCH with those types (nine were pure type changes).
- **A `goto` ladder is a nested `if` with a duplicated-case `switch`.** `K_Clump_UpdateObjectCb`: `if (check != 0) { state = ...; if (state != 0 && state != 3) switch (state) { case 1: break; case 2: f(); break; default: f(); break; } g(); } else h();`
  is exact (early returns 13 edits, merged `case 2/default` and a flat `&&` chain 15-37). An early `return item` for the false branch matches the `bnez … process` layout of `K_Clump_RenderAtomicIfVisibleCb`.
- **Absolute-address globals as arrays of the right type.** `*(RwCamera**)0x00960070` is `D_00960070_abs[0]` with `#pragma alias D_00960070_abs D_00960070` and `extern RwCamera* D_00960070_abs[]`;
  the render-state call table keeps its byte-array symbol for the cached-address calls (`renderState = (void (**)(u32, ...))D_00960090_abs`, the cast stops the address folding into each `lw`) and gets a second
  function-pointer-array alias (`D_00960090_fn[0](0xe, 0)`) for the one-shot calls.
- **The state-flag globals are separate externs, not `&D + n`.** `*(u32*)((u8*)&D_007CC1E4 + 0x10)` is `D_007CC1F4`; `+ 0x14` is `D_007CC1F8`; `D_007CC1F8 + 4` is a new `D_007CC1FC`.
- **`btlTarget.c`**: `*(u16*)(packet + 0x48)` is `BtlPacket::preUpdateDelay` and `func_0027ed20` is `btlPacketRegister`; the AI pick action reads `BtlAiWeightedCommand` (`command`, `targetCondition`) and `&action->target`;
  `BtlTarget` gained `procedureTask` (0x4C) and `BtlTargetRoute` `cursor` (0x402). A boolean-returning `btlTargetCrossSign` is `if (cross > 0.0f) return 1; return -(cross < 0.0f);` (the `goto nonpositive` is not needed).
- **Demoted with typed bodies:** `btlTargetSpawnActionProc` (retail shares one `result = 0` block between the first-call return and the final test, 10 edits), `btlTargetSmoothStep` (retail loads in source order; without
  `volatile` the scheduler moves the first load, 2 edits), `btlTargetFindInRange` (`&camera->viewMatrix` is scheduled after the other two arguments, the integer form `(uintptr_t)camera + 0x20` before them, 2 edits).

## T. Retiring `#pragma alias` second names (gate rule: any use of an alias name is `typed_alias`)

mwcc ignores `#pragma alias X Y`; `X` is only a second extern for the same retail object with a different declared type. The 25 MATCH claims in
`k_clump`, `mdlManager`, `mdlFile` and `mdlEffect` that leaned on one are now clean, and so are 130 more grandfathered entries in the same files,
`bp_tex.c`, `bcm_main.c` and `btlTarget.c` (the gate listed them as alias-only). What replaced each family, with the byte result:

- **`rwGlobals` members are the real objects behind 0x00960070..0x009601a0.** `D_00960070` is `rwGlobals.currCamera` (`RwCameraGetCurrentCamera()`), `D_00960088/8c` are
  `device.zBufferNear/Far` (`RwIm2DGetNearScreenZ()`), `D_00960090` is `device.setRenderState` (macro `RwRenderStateSet(state, value)`, or a cached
  `RwRenderStateSetFunc *p = &rwGlobals.device.setRenderState;` with `(*p)(rwRENDERSTATE..., (void *)value)` where retail keeps the address in a saved register),
  `D_00960094` is `getRenderState`, `D_0096009C/A0/A4` are `fpIm2DRenderTriangle/Primitive/IndexedPrimitive` (cached pointer form `&rwGlobals.device.fpIm2D...`), and
  `0x00960178/7c/80/84` are `memFuncs.RwMalloc/RwFree/RwRealloc/RwCalloc` (`RwMalloc(size, 0x40000)`, `RwFree(p)`). `RwDevice` in `rwplcore.h` gained
  `fpIm2DRenderLine` (0x18), `fpIm2DRenderTriangle` (0x1c) and `fpIm2DRenderIndexedPrimitive` (0x24) in place of unnamed bytes; its size is unchanged.
  Every MATCH kept its bytes; a loop-hoisted `lui/addiu $s0,0x96/0x90` comes out of a pointer to the member, the per-call `lui/lw 0x90($v0)` out of the member itself (E.4).
  `RwMalloc` returns `void *`: an integer receiver needs `(u32)`, a `u64` receiver `(u64)` (a `(u32)` there adds `dsll32/dsrl32`).
  The no-argument `effBlurFilterFreeSlots() { free(); }` family were really `void f(void *instance) { RwFree(instance); }` tail calls (the argument was already in `$a0`).
- **Contiguous scalars at consecutive addresses are one object.** `0x00957bd0..0x00957be0` is `BtlEplUnit *table[5]` (anchors `[0]`,`[1]`, selectable `[2..4]`);
  `0x00957ba8` is `{raster, width, height}`; `0x00957270..0x00957320` is the light state (`matrix`, `colors[2]`, update flag, `frameMatrix` at +0x70); `0x0069c4d0` is the
  `EffectVuVector` every `sqc2` is read back from (its lanes were `DAT_0069c4d0/d4/d8`); `0x00957240..0x0095726f` are three `Code47Vec4` track results;
  `0x00957140..0x0095717f` are four 16-byte camera points. A struct bigger than 8 bytes is addressed absolutely, exactly as retail does.
- **Table aliases collapse into one declaration.** `PTR_LAB_0069be20` is `MdlDispatch13[]` (13 callbacks per record type; the ghidra `(&PTR)[type*0xc + type]` is
  `PTR[type].callbacks[0]`); `DAT_0069ba18` is `s32[]`; `DAT_0069ccc0/ccd0` need no `_abs` twin; `LAB_00314020/60/a0/b0` are the functions defined in the same file
  (`mdlKeyFrameBlendCopy`, `FUN_00314060`, ...).
- **`#pragma alias nicename FUN_xxxx` over a function defined under `nicename` is purely cosmetic**: deleting the line changes no object byte and clears the flag
  (16 `bcm_main` and 6 `mdlEffect`/`btlTarget` entries).
- **`RpSkyRenderStateSet` steer macro.** `#define RpSkyRenderStateSet(n,p) ((void)RpSkyRenderStateSet((n),(void *)(u32)(p)))` moved the final argument load in three MATCH
  functions (nd 8, `lw $a1` after the constant `addiu $a0` in retail). The macro `RpSkyRenderStateSet((n),(void *)(p))` (real prototype, no `(void)`, no `(u32)`) kept every
  other function and fixed those; the `_u32` second prototype is gone.
- **`FUN_003a5540(100, 100, 0.0f, -1, 2, 6, handle, record)` is the real call.** In this ABI a float argument goes to `$f12` without taking an integer slot, so the
  header prototype `(x, y, scale, color, style, effect, handle, record)` produces `mtc1 $zero,$f12; a0=100; a1=100; a2=-1; a3=2; t0=6; t1; t2` exactly. The `bcm_main` copy
  `(p1, p2, int p3, f32 angle, ...)` only reordered the same registers. Two callers match through the real prototype; the three that pass a `BcmWork` field as the handle
  load it earlier (`lw $t1` before the constant moves, nd 21-35) and keep the second prototype, so three entries stay grandfathered.
- **Left alone on purpose:** the `_y2` function-prototype aliases (`datGetUnit_y2`, `FUN_..._y2`, ...) and the remaining ghidra-style `_abs` byte arrays are used only by
  NONMATCHING bodies; they do not reach the gate until one of those is matched. `002d2c10` in `btlTarget.c` belongs to ds3.

### M.5 Label blocks over a dispatch switch collapse into the switch itself

A decompiled state machine often looks like a dispatch switch whose only job is to jump to
labels, followed by one labelled block per case, each ending in `goto` a shared exit:

```c
    switch (id) { case 0x1a0: goto block_1a0; ... default: goto block_done; }
block_1a0:
    ...
    goto block_done;
block_done:
```

When every labelled block ends in the same `goto` and the dispatch switch contains no other
statement, delete the dispatch and turn each label into a `case` of that switch, replacing the
trailing `goto` with `break;` (and the shared exit label with the closing brace). The case order
must stay the order the labels appeared in: MWCC emits the compare chain in reverse case order,
so reordering the source changes the chain. `FUN_002f6e00` (btlVoice, 45 gotos, 1006
instructions) converted this way at 0 edits.

The transform does not apply when a block falls into the shared exit from *inside* the body
rather than from its end (btlPacket `FUN_0027ee00`): those blocks need the fall-through switch
form and a `return` per exit, which costs a few instructions against retail's separate exits.

### M.6 A local the source never initialises reproduces an inherited saved register

When retail reads a callee-saved register (`$s2`) *before* any instruction writes it, the cause is
usually a local the original source uses uninitialised on the first pass: MWCC parks it in that
`s`-register and the first read returns whatever the register already held. Declare the local
without an initialiser and assign it only where retail writes the register; the declaration's
type decides the load width (`s32` + a `s16` field read gives the single sign-extending `lh` that
retail has, while `s16` forces an extra `dsll32`/`dsra32` pair per use). `evtMainEvaluateFrame` (mt_evtMain)
is the worked example: `window` is assigned only in the second loop, and the first loop's test
reads the register — that is a real bug in the game's code, so reproduce it rather than "fix" it.

## U. Call-order aliases, `_abs` handles and short strings (`btlSound.c`, `fclMisc.c`, `fclShopMisc.c`, `h_camp.c`)

50 more grandfathered entries are gone (`btlSound` 12, `fclMisc` 10, `fclShopMisc` 8, `h_camp` 20), and two `fclShopMisc` near-misses became MATCH. What replaced each family of second names, with the byte result:

- **A second prototype that only reorders the arguments is a statement about evaluation order, so the real prototype's order is the order retail evaluates in.** `h_camp.c` carried a
  dozen names for `FUN_001159f0` (`campStatusDrawSpriteCall`, `...CallXY`, `...PackedCall`, `campPersonaDrawSprite`, `campDrawSprite_subb`, `campDrawSpriteX/XY`). In this ABI floats take `$f12..`
  and integers `$a0..` independently, so every variant fills the same registers; they differ only in where an argument's load/`andi` is scheduled. The prototype that all of them
  agree with is `(u32 parent, void *resource, s32 frame, f32 x, f32 y, u8 alpha, f32 scale)`: with `(…, alpha, x, y, …)` the persona functions (`h_campStatusDrawPersonaLevel`) lose their late `andi $a3,..,0xff`,
  with `(x, y, alpha)` the status functions (whose alpha is a constant or a cheap cast) keep their bytes. Same story for `FUN_00115bc0` = `(parent, res, frame, x, y, u8 alpha, r, g, b, scale)` and
  `FUN_003c7e20` = `(s32 x, s32 y, f32 scale, color, font, alignment, style, value)`. Re-spelling about 230 call sites by a mechanical argument permutation kept all 152 MATCH functions of `h_camp.c`;
  the `u8 alpha` parameter supplies the `andi` that the call sites had spelled `(u8)`. A NONMATCHING near-miss that was written in the odd order on purpose (`h_campItemDrawEquipmentRecord`, nd 18) went to nd 87 with the
  real order, so it keeps its alias; aliases used only by NONMATCHING bodies do not reach the gate.
- **`parent` first parameter.** The status unit passes `(u32)task`, the equipment units pass a `void *parent` local; the prototype takes `u32` and the 8 equipment macros cast `(u32)parent`.
- **Pointer handles read through a `u8 X_abs[]` byte array become `extern void *X[];` and `X[0]`** when every scalar use of the address is in a NONMATCHING function (retail loads them with `lui/lw`;
  a `void *` scalar would be `$gp`-relative). `DAT_00833B70/88/90/98` (the Camp resource handles) moved this way: the MATCH functions are unchanged, 13 NONMATCHING functions shifted by -34..+160 nd
  (5 better, 8 worse). A block-scope `extern void *X[];` inside one function does not work: mwcc rejects it against the file-scope scalar (`identifier 'X' redeclared`), so an address used both ways in
  one file needs the unit split.
- **A short format string at an sdata address is a string literal.** Retail has `"%s\0\0"` at 0x007cb66c; `sprintf(buf, "%s", text)` produces the `addiu $a1,$gp,N` and replaces the `char campDetailFormat`
  byte alias (`char DAT_007cb66c[]` is the absolute `lui/addiu` form and breaks both equipment detail lists).
- **A 48-byte lookup table copied to the stack is a local array with a constant initializer.** `s16 table[24] = {0x13, 0x14, ...}` gives the `lh/sh` x12 copy loop; an `extern struct { s16 id[24]; }` gives `lq/sq`.
  The same table appears in the `static inline` search helper and in `FUN_00401800`, which is now `return fclShopFindFusionWeaponReceiptFlag((u16)id);`.
- **Pad state is `gPads`.** `DAT_007e094e/0952/0958/095a` in `fclShopMisc.c` are `gPads[HPAD_PORT_1].btn.justPressed`, `.btn.justPressedRepeat`, `.virtualBtn.justPressed`, `.virtualBtn.justPressedRepeat`.
- **Struct-by-value helpers.** The `CampStatusPackedPosition` union (a `u64` and two floats) existed to call `h_campStatusDrawPersonaStatPanel`, `h_campStatusDrawPersonaStatPanelNoValues` and `FUN_0012bfb0`, and `h_campStatusDrawPersonaLevel` and `h_campStatusDrawPersonaNameAndRing` under second prototypes; the three status task
  functions take `CampVec2 position` and call the real functions. The header prototypes say `u8 alpha` but the definitions pass `s32`; making the header `s32` moved `h_campStatusDrawPersonaStatPanel` and `FUN_0012bfb0` from 57 to 49 edits.
- **`alias_prune2.py`-style pruning.** After every rewrite, drop any `#pragma alias A B` whose name `A` has no remaining use outside its own pragma/extern lines (40 in `h_camp.c`, 92 in `btlSound.c`).
  Do it with an index of identifiers per line; a per-pragma rescan of a 29k-line file takes minutes.
- **Typed table pointers fix `addu` operand order.** `iGpffffb730` (skill rows), `DAT_007ce420` (skill rows) and `DAT_007ce4e4` (17-byte names) were `u8 *`/`u32` with `(T *)` casts at each use; declared as
  `FclShopSkillRow *`, `FclShopSkillRow *` and `char (*)[17]` and indexed (`rows[index].element`, `names[index]`), the `lw base; addu` order comes out as retail's and `FUN_0040b3a0`/`FUN_003f5830` match.
  `(node->element << 1) + row` instead of `node->element * 2 + row` fixed the last `addu $t0,$v0,$s1` operand order in `FUN_003f5830`. `fclShopMiscBgManagerSetLayout`'s two `addu` orders only match through an identity cast
  `((FclShopBgLayerDef *)(layout->def + i))->extraSize`, a steering cast that is not used (nd 4, noted in the source).
- **A call-cast macro scoped over one function can be dropped around it.** `fclMiscUpdateMsgAssistTask` (`fclMisc.c`) called `fclMiscUpdateSlotLoads` and `fclMiscPendingIsEmpty` through second names to avoid the unit's
  `((u64 (*)(...))f)(...)` call-cast macros; `#undef` before the function and calling the real definitions is byte-identical.
- **Left grandfathered, with the reason.** `h_camp.c` `00133a80`, `00141660`, `00145350`, `001548a0`: `h_permixefcStartTransition` is called ~440 times in two argument orders (depth first, buffer first) by units that
  differ in other ways (system menu prelude, `_persona` externs); one prototype means re-spelling every call and measuring each (the TU-boundary note). `bcm_main.c` `00201880/00206170/00207010`: with
  the real `FUN_003a5540` prototype the two argument loads (`lw $t1,0x7790($s0); lw $t2,0x24($s0)`) are scheduled ahead of the constant moves instead of after them (nd 25), with or without a local for the handle.

## W. One unit, several call shapes (`h_camp.c`)

`h_camp.c` is one retail translation unit (`docs/tu_split.md`), so the last three grandfathered entries cleared by giving each callee one prototype, not by splitting.

- `FUN_00114450` takes eight parameters `(f32 depth, u32 mode, u32 color, f32 x, f32 y, u32 width, u32 height, void *resource)`. `u32 mode` matters: `s32` schedules `lw $a0` ahead of the first
  `lwc1`. The seven-argument callers leave `$t0` untouched in retail, which no single C prototype can say, so those NONMATCHING bodies keep their own names.
- `h_permixefcStartTransition (void *transition, f32 depth, ...)` is the order `h_campItemOpenItemsTab` and `FUN_00145350` need; another unit's order (`datCalendar.c` defines it depth-first) is not evidence for this one.
- mwcc passes floats of a K&R call as doubles (`fptodp`) and floats of a variadic call as doubles in integer registers, so neither shape can stand in for a typed prototype.
- A mid-file `#include` of a header that declares a callee in another shape is a redeclaration error; drop the include and declare what the unit uses.

## V. `opt_loop_invariants` is per function, not per unit

The GPT-6.2-sol trial recovered 10 of 35 near-miss demotions with a function-scoped
`#pragma opt_loop_invariants on` (one also needed `opt_propagation off`), each fixing a
base-first vs index-first `addu` residual. The hypothesis was that those translation units were
built with loop-invariant optimisation on, so the flag belongs in `config/cflags.txt`.

**It is not expressible as a unit flag, and the unit was not built that way.**

1. mwccps2 3.0.1 b210 has no per-feature command-line switch. `-opt` accepts exactly
   `off`, `on`, `all|full`, `l[evel]`, `[no]intrinsics`, `display|dump`; `-opt loop_invariants`
   is rejected with `Unknown option 'loop_invariants'; expected one of 'off, on, all|full,
   l[evel], [no]intrinsics, or display|dump'`. The pragma is the only mechanism the compiler
   offers, at file scope or bracketed.
2. Hoisting every `opt_loop_invariants` bracket in a unit to one file-scope `#pragma
   opt_loop_invariants on` never gains a function and loses matches in five of eight files.

Measured per file (baseline = the file as committed, with its per-function brackets; hoist =
brackets removed, one file-scope `on`; default = brackets removed, nothing added):

| unit | brackets | hoist: gain / hold / lose | default: MATCHes lost | verdict |
|---|---|---|---|---|
| `src/Battle/btlFormation.c` | 3 | 0 / 45 / 0 | **0** | pragmas redundant |
| `src/Event/mt_evtMenu.c` | 10 | 0 / 94 / 0 | 1 (`003858c0`) | keep brackets |
| `src/Event/Fcl/fclCombineMisc.c` | 6 | 0 / 24 / 0 | 2 (`003d5a40`, `003d9ea0`) | keep brackets |
| `src/Event/Fcl/fclCombineList.c` | 4 | 0 / 48 / 3 | 1 (`003ddb90`) | keep brackets |
| `src/Event/Fcl/fclShopMisc.c` | 20 | 0 / 181 / 4 | 1 (`00401420`) | keep brackets |
| `src/Camp/h_camp.c` | 30 | 0 / 153 / 4 | 5 | keep brackets |
| `src/itfMesManager.c` | 7 | 0 / 179 / 5 | 6 | keep brackets |
| `src/datCalendar.c` | 9 | 0 / 119 / 7 | 9 | keep brackets |

The default state is therefore *off* for these units, and each bracket is doing real work on its
own function: removing them loses 1-9 `MATCH`es per file while adding a file-scope `on` loses
3-7 in the files that also need it off elsewhere. Nothing gained a function from the unit-wide
form, so no `cflags.txt` entry was added and every bracket stays.

`btlFormation.c` is the exception: its three brackets can be deleted with no change to any
function's status (`MATCH` 45 before and after), so they are dead weight rather than evidence.
They were left in place only because removing them is a separate cleanup.

### V.1 The family does exist, per function

Scanning every `NONMATCHING` function in those units for a material improvement under the
unit-wide form found exactly one at `normalized_diff 0`:

- `fclCombineList.c` `FUN_003e0a10`: nd 58 -> 0. Its residual said retail forms the request slot
  as `base + i*8` and then adds `0x60`, while the typed `requests[]` array addresses
  `base + 0x60` first - the same base-first/index-first family as E.5. A function-scoped
  `#pragma opt_loop_invariants on` hoists the base and reproduces retail's order; the function is
  now `MATCH` (0 edits, 174/174). This is the sanctioned form: bracket the function, do not flag
  the unit.

Two more improved but stayed `NONMATCHING`: `itfMesManager.c` `003a37c0` (nd 327 -> 152) and
`fclShopMisc.c` `003f7390` (631 -> 620), both worth a bracket when someone works them.

**Rule.** An `addu` base-first/index-first residual is a per-function `opt_loop_invariants`
question. Bracketing the function is the fix; the unit-wide flag does not exist in this compiler
and, measured, is wrong for most of these files.

### V.1b The Kosaka units, measured the same way 

The Kosaka library carries 64 `on` brackets in 24 units, which looked like a library-level setting. It is not one that can be claimed:
P4 has no flag for its Kosaka units either (it brackets per function, 37 lines in 23 of 71 files against 574 lines tree-wide), the compiler
has no switch, and a file-scope `on` gains nothing. It does lose far less here than in the units above (6 of 772 matches, in 4 units; the
default state loses 58), so a new Kosaka function with a loop over a global table is worth trying with the bracket first.

| unit | functions | `on` brackets | hoist: gain / hold / lose | default: MATCHes lost |
|---|---|---|---|---|
| `Field/k_dungeon.c` | 46 | 7 | 0 / 43 / 2 | 6 |
| `Field/k_encount.c` | 5 | 2 | 0 / 4 / 0 | 2 |
| `Field/k_enemy.c` | 60 | 0 | 0 / 45 / 0 | 0 |
| `Field/k_event.c` | 33 | 5 | 0 / 30 / 2 | 4 |
| `Field/k_field.c` | 16 | 2 | 0 / 15 / 0 | 2 |
| `Field/k_fldCamera.c` | 20 | 2 | 0 / 18 / 0 | 2 |
| `Field/k_fldFilter.c` | 8 | 2 | 0 / 6 / 0 | 1 |
| `Field/k_fldFrame.c` | 81 | 4 | 0 / 77 / 0 | 4 |
| `Field/k_fldrc.c` | 51 | 12 | 0 / 47 / 0 | 12 |
| `Field/k_sceneDraw.c` | 68 | 2 | 0 / 65 / 0 | 2 |
| `Field/k_shadow.c` | 11 | 0 | 0 / 9 / 0 | 0 (no pragma) |
| `Field/k_unit.c` | 60 | 6 | 0 / 45 / 0 | 4 |
| `k_assert.c` | 2 | 0 | 0 / 2 / 0 | 0 (no pragma) |
| `k_battle.c` | 11 | 3 | 0 / 11 / 0 | 3 |
| `k_clump.c` | 31 | 1 | 0 / 31 / 0 | 1 |
| `k_command.c` | 100 | 0 | 0 / 98 / 1 | 0 (no pragma) |
| `k_data.c` | 28 | 4 | 0 / 28 / 0 | 4 |
| `k_draw.c` | 37 | 2 | 0 / 37 / 0 | 2 |
| `k_lbox.c` | 15 | 0 | 0 / 15 / 0 | 0 (no pragma) |
| `k_misc.c` | 12 | 0 | 0 / 12 / 0 | 0 (no pragma) |
| `k_sequence.c` | 9 | 0 | 0 / 9 / 0 | 0 |
| `k_spipe.c` | 16 | 2 | 0 / 14 / 0 | 1 |
| `k_support.c` | 28 | 2 | 0 / 23 / 0 | 2 |
| `k_vpad.c` | 89 | 6 | 0 / 82 / 1 | 6 |
| total (24 units) | 837 | 64 | 0 / 766 / 6 | 58 |

File-scope `on` loses `001bf570` (nd 2) and `001c0110` (nd 1) in `k_dungeon.c`, `001c3fe0` (nd 5) in `k_command.c`, `001c5ee0` (285) and
`001c7b30` (254) in `k_event.c`, `001e2430` (563) in `k_vpad.c`; no `NONMATCHING` function reaches 0 (five move by 4-15 nd, four get
worse). Scratch: `build/kosaka_probe.py` (one unit at a time, file restored from the bytes read).

**What the bracket does to a table access.** With it, `gTable[i].member` in a loop forms the element address first and adds the member
offset to that pointer (`lui/addiu sym; addu; lw 0x48($v0)`, `addiu $s0,$v0,0x1a8` for a member pointer kept across calls); without it the
offset is folded into the symbol (`addiu $v0,$v0,%lo(sym+0x48)`). An accessor inline returning `&gTable[i]` imitates the first form
without the pragma and should not be used for that (`k_battle.c` `001d9310`/`94d0`/`96a0` were first matched that way and respelled).

### V.2 The repo-wide sweep: 7 of 96 near-misses, and the residual text is a poor filter

`tools/probe_subs.py FILE ADDR --pragmas` scores every scoped `opt_*` knob against retail and
names the exact winner; `--apply WINNER` lands it wrapped in `push`/knob/`pop` + `reset` with a
`measured:` comment and drops the `NONMATCHING` tag and residual. Two sweeps:

1. **By residual text** - the 20 functions whose `// Residual:` mentions base-first, index-first,
   `addu` or address/operand order (excluding `mdlEffect.c` and the benchmark functions):
   **0 recovered**. Ten of the 20 were already `MATCH` 0 (their residual was stale text left by an
   earlier fix), and the ten that were really non-matching did not improve under any knob -
   `itfMesManager 003ace60/003ad030/003ade70` stay at nd 123/104/77, `datCalendar 0018db20` at 2
   with `opt_propagation off` making it far worse (480).
2. **By near-miss, regardless of residual** - every `NONMATCHING` function with nd <= 10 outside
   the CRI/gcc units and the files then under edit: 96 probed, **7 recovered**.

| unit | function | winner | nd |
|---|---|---|---|
| `src/Battle/btlCamera.c` | `btlCameraSetState` `002a38f0` | `opt_loop_invariants on` | 2 -> 0 |
| `src/rw/rprandom.c` | `00489020` | `no_branch_likely on` | 3 -> 0 |
| `src/rw/rpworld.c` | `004959e0` | `no_branch_likely on` | 5 -> 0 |
| `src/rw/rpworld.c` | `004ae900` | `no_branch_likely on` | 7 -> 0 |
| `src/rw/rt2d.c` | `004b2e20` | `opt_rebuildconditionals off` + `no_branch_likely on` | 5 -> 0 |
| `src/rw/rt2d.c` | `004b3440` | `no_branch_likely on` | 5 -> 0 |
| `src/rw/rt2d.c` | `004b4790` | `no_branch_likely on` | 5 -> 0 |

Two lessons:

- **The residual text does not predict which knob helps.** The `addu` family that E.5 and V.1
  describe is real (V.1's `003e0a10` was one) but it is already swept out of the tree; what is left
  in `NONMATCHING` bodies is dominated by shape problems no pragma reaches. Filtering by near-miss
  nd finds seven times as much.
- **`no_branch_likely` is the RenderWare signature, not a per-function accident.** All six RW
  recoveries take the same knob, and they sit in three different RW units - consistent with the
  b119 `-O4,p` build described in `docs/toolchain.md`, where the vendor's own source has no
  `__builtin_expect`. A unit-level answer may exist for `src/rw/**`; the per-function brackets are
  the safe form until someone measures a whole RW unit with and without it.

`--apply` replaces an existing bracket on the same function, so a function that already carries a
`push`/knob pair (e.g. `rt2d 004b2e20`'s `opt_rebuildconditionals off`) must get the new knob
*inside* that bracket by hand; applying twice leaves an unbalanced pop.

## VI. h_camp `h_permixefcStartTransition`: a `CampPair` migration needs one canonical type

Attempted: turn `h_permixefcStartTransition`'s `u64 start, u64 end` into `CampPair start, CampPair end`
and re-spell the ~160 call sites (317 argument positions across `h_camp.c`,
`_h_camp_comu.c`, `_h_camp_status.c`, `_h_camp_system.c`). Abandoned before landing; the
working tree was restored and the unit is back at its 157/124 baseline.

What breaks, in the order it showed up:

1. **`CampPair` is not visible where the prototype lives.** The struct is defined inside
   `_h_camp_comu.c`, but the first declaration is at `h_camp.c:321`, before that part is
   included. Moving the typedef into `include/Camp/h_camp.h` fixes the declaration.
2. **`CampVec2` is the same type under another name.** `_h_camp_status.h` already defines
   `struct CampVec2 { f32 x, y; }`, and the status part passes those objects
   (`zero`, `position`, `start`, `positions[i]`) to the same callee. Aliasing the two
   (`#define CampPair CampVec2`) does not work: other locals of that type are assigned from
   differently-typed structs (`position = value`, `CampMainQuadPosition`), and the alias turns
   those into hard errors - 628 of them in the first full compile.
3. **A few call sites load the pair through an address, not a variable**:
   `*(u64*)((u8*)work[0xb0] + 0x38)` in `_h_camp_status.c:3115-3116`. Those need their own
   typed load (`*(CampVec2*)(...)`), not a cast strip.
4. The struct-field sites (`pos.startX` / `pos.endX`, 48 calls in `h_camp.c`) do convert
   cleanly: give the local `pos` unions with `CampPair start/end` views over
   `startX/startY` and `endX/endY`, then pass `pos.start` / `pos.end`.

The lesson for the next attempt: pick **one** name for the two-float pair and use it
everywhere in the unit (`CampPair` is the clearer one; then `CampVec2` becomes
`typedef CampPair CampVec2;` in `_h_camp_status.h`), fix the four `CampMainQuadPosition`
assignments it will surface, and only then strip the casts. Doing it the other way (alias
first) produces a cascade that looks structural but is just the two types colliding.

### VI.1 Second attempt: the pair type is unified, the call sites are not

Stage 1 landed (`CampPair` declared once in `include/Camp/h_camp.h`,
`typedef CampPair CampVec2;` in `_h_camp_status.h`, duplicate definitions removed from
`_h_camp_comu.c`): the unit stayed at **157 MATCH / 124**, so the type unification is safe and
committed. Stages 2-4 were attempted and reverted; the blocker is no longer the type, it is the
*shape of the pair arguments*, which comes in four flavours:

1. **Plain variables** (`pair`, `position`, `start`, `pair0`) - stripping `*(u64*)&` works.
2. **Struct-field views** (`pos.startX` / `pos.endX`) - convert by giving the local `pos` unions
   with `CampPair start/end` over `startX/startY` and `endX/endY`; verified to compile.
3. **Address loads** (`*(u64*)((u8*)work[0xb0] + 0x38)`, 2 sites) - need
   `((CampVec2*)((u8*)work[0xb0] + 0x38))[0]`.
4. **Computed 64-bit literals**: 131 call arguments are hex `0xHHHHHHHHLLLLLLLL` pairs
   (48 `CAMP_SUBB_PAIR_FLOAT*` macro uses and 131 raw literals across `_h_camp_comu.c` and
   `_h_camp_system.c`). These need a `CampPair`-returning helper
   (`campSubbPairBits(f32 high, u32 lowBits)`, with the macro rewritten to call it) and the raw
   literals rewritten as `campSubbPairBits(<x>, <ybits>)`.

Two traps worth recording:

- A blanket `sed`-style strip of every `*(u64*)&` in the unit is wrong: the same cast idiom is
  used to pass a packed pair to *other* callees (`h_campComuDrawScrollingBackdrop(local, 0, alpha)`), and stripping
  there produces 600+ type errors that look like a structural problem but are just collateral.
  Strip only inside the argument lists of the draw calls.
- When converting literals to floats, emit a value with a decimal point: `f'{v:.6g}' + 'f'`
  turns `415.0` into `415f`, which is an integer suffix, not a float literal.

### VI.2 The C89 constraint decides the pair shape

The packed-pair arguments cannot become a `CampPair x = {...};` line placed just before
the call: mwcc is in C89 mode for this unit, and a declaration is only legal at the start of
a block (`expression syntax error` otherwise). Every site therefore has exactly two legal
shapes, and the census matters because they are not interchangeable:

- **Nested block**: `{ CampPair p = {x, y}; h_permixefcStartTransition(..., p, ...); }` - legal, but it
  opens a new scope per call, which can change the frame. Use for the single-statement sites.
- **Hoisted declaration + field assignments**: declare `CampPair p;` in the function's
  declaration block (or at the top of the enclosing block) and write `p.x = ...; p.y = ...;`
  before the call. This matches retail's shape when the same pair is reused by several calls
  in the function (`spriteTopLeft`, the `t0..t10` temporaries and `pair0/pair1` are already
  reused that way).

Census of the packed-pair call arguments in the camp unit (76 calls):

| shape | count | notes |
|---|---|---|
| single-line call, literal pairs | 67 | nested block or hoisted local both work |
| multi-line call, literal pairs | 9 | wrap the whole call span |
| literals written with a `ULL` suffix | 9 | a `0x...` regex without the suffix silently misses them |
| `CAMP_SUBB_PAIR_*` assigned to a local, then passed | 16 | becomes two field assignments; the macro's `low` word is a float's bits, decode it |
| plain variables / struct views / address loads | rest | `*(u64*)&` strip, `pos` unions, `((CampVec2*)(...))[0]` |

Two practical notes from this attempt: a regex that inserts the declaration at "the start of
the call's first line" is wrong for multi-line calls (it lands inside the argument list), and a
blanket strip of `*(u64*)&` in the unit is wrong because the same idiom feeds other callees
(`h_campComuDrawScrollingBackdrop(local, 0, alpha)`).

### VI.3 Third pass: what the migration still needs, measured

Re-ran the full pipeline with the census fixes (ULL literals, whole-call spans, nested blocks,
`CampBits` locals retyped, member accesses scoped per function). The unit went from 469 compile
errors to 175 before the pass was stopped and reverted; stage 1 (the unified pair type) stays.
The residue is small and fully characterised — **441 `h_permixefcStartTransition` calls in the unit, of which
only 9 are still un-migratable by machine**:

| residue | count | what it needs |
|---|---|---|
| pair loaded through an address: `*(u64*)((u8*)work[0xb0] + 0x38)`, `*(u64 *)(work->drawBuffer + row + 0x830)` | 9 calls | the real type of the pointed-to record. `drawBuffer + 0x830` is buffer-relative with no named type in reach, so this needs the record type recovered first |
| a call that takes `0` for both pair slots | 0 in the pristine tree | - |
| depth-first argument order `h_permixefcStartTransition(100.0f, record, ...)` | 30 calls in `_h_camp_system.c` | these are the pre-macro callers; the canonical prototype puts the transition first, so they must be re-spelled as `(record, 100.0f, ...)` when the prototype changes |

Everything else converted mechanically and compiled: literals (with and without `ULL`), the 16
`CAMP_SUBB_PAIR_*` assignment sites, `CampBits`/multi-name `CampBits t0, t1, ...` locals, the
`pos.startX/endX` unions, and the plain-variable `*(u64*)&` strips.

Two traps added to the list:

- A member-access rewrite must not use `name\.x`: in `scratch.pair.x` the `pair` is preceded by
  a dot, which *is* a word boundary, so the rewrite corrupts `CampMenuAnimPair` members. Anchor
  with `(?<![.\w])name\.x`.
- `CampBits` locals are declared in multi-name lists (`CampBits t0, t1, ..., tl;`); a
  pattern that expects `CampBits NAME;` converts none of them and the errors look like a type
  mismatch rather than a missed declaration.

### VI.4 The completed pair migration uses one call shape

The earlier two-prototype interpretation was wrong. In the EE EABI used here, a
prototyped `f32` uses the FP argument bank; it does not take a general register
slot. Literal depths in the existing callers do not distinguish the parameter
position. In all three calls in `0018e5c0`, retail moves the live depth to `$f12`
after preparing the eighth integer-register argument (`tile`). Probes put depth
between `tile` and the two stack arguments; moving it across those stack arguments
produced the same instructions, but putting it before `tile` did not. The
canonical prototype in `include/Camp/DrawTransition.h` places `f32 depth` after
`tile` and before `startFrame` and `endFrame`.

- At `0x0018bc10` the record is in `$a0`, depth in `$f12`, and the three modes in
  `$a1`-`$a3`. `sd $t0, 0($sp)` and `sd $t1, 8($sp)` spill the by-value start and
  end pairs; each low/high word is copied with `lwc1`/`swc1` to the record's
  x/y members. The typed struct assignments reproduce that sequence.
- The callee reads the sprite and tile words from `$t2`/`$t3` and the frame
  arguments from the caller's stack at `+0` and `+8` (`+0x10` and `+0x18` after
  the callee's prologue). Retail `jal` instructions at `0x0014bd60`,
  `0x0015b7e0`, and `0x00164c8c` all target `0x0018bc10` and use the same ABI.
  For example, the last site stores `i * 2` and `i * 2 + 10` to the two stack
  slots. The 99 previously nine-argument calls had dropped these operands in
  the C drafts, not in retail. All 11 sites spelled `campListAnimate` in
  `0x0015da70` (`jal` at `0x0015daf8` through `0x0015e128`) also target
  `0x0018bc10` and supply the two frame arguments. No block-scope alternate
  declarations or aliases are needed.
- The equipment blur slots are `CampMenuBlurItem` records at `drawBuffer + row
  + 0x7fc`, each 0x44 bytes with the pair at `+0x34`. The other position loads
  use the named `CampMenuDrawItem.position` (`+0x38`) or
  `GsTransition.endPos` (`+0x30`) field. The subrecord address may come from a
  byte buffer, but the member load is typed. A compound literal of `CampPair`
  works for literal or computed coordinates under b210, even though locals
  still cannot be declared after statements in this build.

## VII. Raw-body recovery levers (`btlEfficacy.c`, `btlUnit.c`, `bcm_*`, `h_sfdply.c`, `mdlFile.c`, `gc_res.c`)
Measured with `tools/probe_subs.py` and landed on `tools/verify.py` MATCH, plausibility gate clean. Each lever names the function that proved it.

- **A narrow `-G` array is a *small* array at the real base.** `btlUnitGetAttackPartCount` indexed `gp0xffff9828[id]` (id 4..6) and retail reached it with
  `addiu $v0,$gp,-0x67d8`. No sized declaration at `0x9828` can be small data (`s16[7]` is over the 8-byte limit), but retail's table is three
  entries at `0x9830` indexed `[id - 4]`: `extern s16 gp0xffff9830[3]; return gp0xffff9830[id - 4];` folds the `-8` into the gp displacement.
  Non-`const` (a `const` array goes to rodata and is absolute). Check the first element's real address before declaring a size.
- **Inlined helpers with early returns reproduce retail's shared-exit shape.** `daddu $v1,$zero,$zero; b END` per return path and one `li $v1,1` fall-through is
  the signature of an inlined function with several `return`s: `btlUnitUpdateIdleAnimFromStatus` (`btlUnitHasUsableAnimEntry`, two users), `func_0031b4a0`
  (`mdlNpcRemapModel`: loop exit and early `return to` merge in one register), `FUN_002db480`'s `mdlSkipsEnemyCueLoad`, `hsfdAllocEntry` (`b` to the exit after
  `memset`, `entry = NULL` on loop exit). Write the early returns; a `result` variable or nested ifs collapses the exits.
- **Make a same-file callee inlinable with `#pragma auto_inline on` at the *callee*, scoped by push/pop** (`btlUnitIsPlayingIdleAnim` into `btlUnitUpdateIdleAnimFromStatus`, measured note
  above the pragma); the pragma at the caller does nothing. A whole-unit `-inline auto` is needed only when retail inlines several callees
  (`bcm_main.c`: `FUN_00201AF0` into two functions; `btlEfficacy.c`: `btlTargetKillOrEndureUnit` into `btlTargetUpdateResultPacket`, the other 62 MATCH functions unchanged).
  Retail with both a standalone function and an expanded copy of it (two jump tables): `datCalcIsDiaOrMediaSkill` (`FUN_00308860`) into `datCalcPickRandomDiaOrMediaSkill` (`FUN_00308a80`), scoped
  `#pragma auto_inline on` at the callee (same shape: `datCalcGetWeaponHitCountForKind` (`FUN_00308fd0`) into `datCalcRollHitCount` (`FUN_0030b9a0`), `datCalcRollCureBadStatus` into `datCalcPreviewSkillEffect` and `datCalcWouldSkillHaveEffect`, `datCalcChkBadStatus` into
  `datCalcWouldSkillHaveEffect`; the tell is the callee's own assert/guard appearing twice in the caller, or a `sltu` boolean from a `(x & y) != 0` helper); `-inline auto` on `datCalc.c` loses `FUN_00301690`, `FUN_00302c50` and `FUN_00302d40`. A non-static `inline` keyword keeps the
  out-of-line copy (and its symbol) only when a call *earlier in the same unit* references it (`itfMesRecordTextAt`); with only later callers and other-unit users the
  symbol vanishes (`NO_SYMBOL`), which is why `inline` and `extern inline` failed here. A `static inline` body with an extern wrapper also works (two users) but adds a name.
- **A parameter's width decides who masks.** If retail's *caller* passes the raw register and the callee indexes without `andi`, the id is a full-width int in
  both (`btlUnitInitFromCharId`/`btlUnitInitPersona`: `u16` made the callee mask every index; `u32` in both closed it and kept `btlAction.c`/`btlVoice.c`
  unchanged). A helper's `u32 id` (not `u16`) removed the extra saved register in `mdlNpcRemapModel`.
- **A local `const char* x[2] = {"A", "B"}` is retail's pointer-pair copy.** Retail copies `.sdata` pointer-pair images with `lwc1 $f1; lwc1 $f0; swc1; swc1` (nothing is
  stored through a struct): one local array per pair, declared before the other address-taken locals (the first declared gets the highest slot), format strings as
  literals. Measured: `evtMenuMotionChangeDrawRow` (three arrays at `0xB0`/`0xA8`/`0xA0` replaced a `RwV2d` union whose chunk at offset 0 compiled to `ld/sd`; nd 30 -> 0 together with the
  block counters below) and `evtMenuCardEffectDrawRow`/`evtMenuSpuSeDrawRow` (the `*(RwV4d*)` and `((u32*)&choices)[i]` puns became `names[4]`/`choices[2]`, both nd 0 with `opt_lifetimes on`).
  Read the literals from the retail bytes (`rodata` is not compared by `verify.py`; `evtMenuSpuSeDrawRow` first carried a wrong string and still reported MATCH).
- **Retail's expanded callees show as a duplicated assert or an `sltu` boolean: put `#pragma auto_inline on` at each callee** (push/pop around the definition), once no later
  caller in the unit expects the out-of-line copy. Measured: `datCalcApplySkillOutsideBattle` (nd 0 after `datCalcRollCureBadStatus`, `datCalcAddHp`, `datCalcAddSp`, `datCalcSetBadStatus` and
  `datCalcClearBadStatus` were expanded; with the hand-copied bodies it was an `INCLUDE_ASM`), `datCalcWouldSkillHaveEffect` (`datCalcRollCureBadStatus` and `datCalcChkBadStatus`), `datCalcRollHitCount`
  (`datCalcGetWeaponHitCountForKind`), `datCalcRollStumbleOnMiss` (a `static inline` equipment-effect test with three expansions). `datCalcCanKnockDown` (`FUN_003082f0`, `FUN_003080c0`) is still NONMATCHING
  for the register assignment, not the expansion.
- **A register permutation of two loop-local webs (counter and counter-derived result) moves with the scope, not the declaration order.** When the probe shows only
  `$s4`/`$s5` swapped between `i` and a running count, declare both in a block (`{ s32 i; s32 matches = 0; ... }`, the print inside the block) or in an inline helper
  with the same two locals. Measured: `evtMenuMotionChangeDrawRow` nd 5 -> 0 (declaration orders, `j`/`k` renames, `for` init forms and pragmas all stayed at nd 5-7); the same loop pair
  is `evtMenuCountAnims`, shared by `evtMenuMotionChangeDrawRow` and `FUN_00382f30` (nd 9 -> 0 with `opt_propagation off` for the in-place `row *= 12`).
- **`andi $v0,$s1,0xFFFF` on both operands plus `slt $at` is a compare of two `u16` locals.** Reading `unit->sp`/`unit->hp` straight (even with `(u16)` or `& 0xFFFF`) folds the
  mask away; assigning the field and the `u16` max-function result to `u16` locals keeps both `andi`, and writing the guard as `max <= current` gives the fused `slt $at`
  form (`current >= max` and early-return forms produce `slt $v0; bnez`). Measured: `datCalcWouldSkillHaveEffect` nd 124 -> 4 (locals) -> 0 (swapped compare).
- **A `switch` for the `break` after `return`.** An unreachable `b END; nop` after a `return 1` is the `break` of a `case` (`mdlCueOwnerPoll`: case 1, case 2, `default: return 1`
  instead of an if chain); a one-line `case 0: break;` is what gives `beq 1; beqz; b` (`func_0010c7d0`). The compare-chain order and the `case 3:` that jumps
  straight to the tail are retail too (`btlUnitInitFromCharId`).
- **Pool slots: model the slot, not a byte view.** `HSfdPoolEntry { s32 state; HSfdAsyncEntry entry; }` (the old `(HSfdPoolEntry*)sSfdEntries` cast hid that the
  pool is slot-first), `entry->queue` is a pointer-to-link (`HSfdAsyncEntry**`), `resultC` is an `RpClump*` (`func_004cb270(clump->object.parent)`).
- **A repeated `slot->entry->field` with calls between is a reload, not a local** (`func_0010c7d0`: no `entry` local; `lw` per statement, the first block
  CSE'd until the first call).
- **Records that open with a shared header.** The player/party/enemy/persona records all start with the same ten bytes (`BtlActorGeometry`: centre `s16[3]` and two radii); the
  persona record starts it at `+2` after its flags. Genus 0/charId 1 is the weapon record, genus 0 otherwise the party record, genus 1 the *enemy* record (`btlUnitInitFromCharId`
  had the roles wrong in its Ghidra form; `(f32)rec->scale / 100.0f` is the unsigned-convert idiom, not a `* 2.0f`).
- **`~flags & mask` and `K_ASSERT`.** `K_ASSERT((~work->loadedFlags & 4) != 0, ...)` (a `nor`) and `if (~request->flags & 1) continue;` are what retail's `not; andi; bnez` is
  (`gc_res.c`, `bcm_main.c`, `bcm_panel.c`).
- **`__FILE__` as `K_ASSERT`.** `K_Assert((const char*)DAT_00697880 + 0x60, n)` was `__FILE__` in the unit's own rodata: `K_ASSERT(cond, n)` (`btlTargetAddEnemyRewards`).
- **Narrowing a call result into a `u8`/`u16` local** (`u8 roll = datCalcRand(100); if (roll < chance)`, `u16 mode = flags >> 8`) is the natural spelling of retail's `andi 0xff` + signed compare,
  where a cast is a steering cast.
- **Arm-scoped locals fix the frame.** Four near-identical arms that each declare their own `RtQuat`/`RwV3d` give retail's 0x10 larger frame and the per-arm stack offsets
  (`btlUnitUpdateMoveToUnitPacket`); one set of locals at the top cannot.
- **An if/else chain on one field is a `switch` when retail tests `beq X,1; beqz X; b END`.** `FUN_0022BF60` (`resource = ...` for `state == 1`, then `state == 0`, nothing for
  any other value) measured nd 121 with `if (state == 1) ... else if (state == 0) ...` (`bne` chain, the note said only labelled jumps could do it) and nd 0 with
  `switch (slot->state) { case 0: ...; break; case 1: ...; break; }`. The case labels are written in value order; mwcc emits the highest first and `beqz` for 0.
  A second switch on the same field later in a function (`sflPanelDraw`: `beq 2; beq 1; b`) is a second `switch`, not a ternary (`bne`).
- **Device slots held by address are per-group locals, not the RW macro.** `RwRenderStateSet(...)` / `RwIm2DRenderTriangle(...)` expand to `rwGlobals.device.* (...)`, which mwcc
  compiles as `lui; lw off(v0); jalr` at every call (`FUN_00226040` nd 366, `FUN_00225040` nd 578). Retail instead keeps `lui/addiu` of the slot's *address* in a saved register per
  draw group and does `lw 0($s); jalr`. Spell that as `RwRenderStateSetFunc* setState = &rwGlobals.device.setRenderState; (*setState)(...)` /
  `RwIm2DRenderTriangleFunction* setQuad = &rwGlobals.device.fpIm2DRenderTriangle; (*setQuad)(...)`. The variable's scope is the group's block: one pair for the function block
  (groups outside any loop share it), one declared in each loop body (`setRecordState`, `setRecordQuad`), one in an inner loop (`setSlotQuad`). Assign the address *before* the
  `texture = FUN_0021cce0(...)` call retail steps over, or it is rematerialised after the call. One variable reused across loops merges the address webs (nd 705).
- **A by-value struct parameter is a callee-side copy loop.** Retail's `lw/sw` pairs of 8 bytes into the frame at entry (`K_FldFrame_Raycast`: `addiu $a2,$sp,0xE0; lw/lw/sw/sw` x3) means
  the parameter is a 24-byte struct (`FldFrameLine line`), and callers pass a *local* struct by address with no copy of their own. Callers that declared `RwV3d line[2]` become
  `FldFrameLine line` (`line.start`/`line.end`); the callee also reads `line.start.z` before `.x` when retail does.
- **Index-first `addu` over a `u8*` base: type the base, do not cast the sum.** `keys[mid]`, `keys + mid` and `mid + keys` on `u8 *keys` all emit base-first; a typed local
  view (`MdlFileScalarKey *scalar = (MdlFileScalarKey *)keys; scalar[mid].value`, `Code47Vec4 *points`) emits retail's `sll; addu v0,v0,base` with no integer sum (`mdlSampleTrackScalar`,
  `mdlBlendTrackSamples`, `mdlSampleVec4Track`). Keep the byte-stride search on the `u8 *`; typing the pointer itself forces a `(u8 *)` cast inside the stride expression, which the gate flags.
- **Per-case locals decide which registers a case gets.** `K_Cmd_END_STATUS_CHECK` case 1's `slot` lives in `$a1` (no call in its loop) while case 0's is `$s1`: two variables (block-local) not one.
  Measured nd 503 -> 472 only; a live `valid` flag and the rest are still open.
- **Floor, with numbers:** `FUN_0031e4d0` reaches nd 0 only with the unsized `%s` prefix alias; the six absolute `lui/addiu` against 89 gp-relative sites elsewhere in `mdlFile.c`
  is TU-boundary evidence (docs/tu_census.md, fourteenth pass addendum), not a source spelling.

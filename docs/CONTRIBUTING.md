# Contributing

This is the single contributor guide for the Persona 3 FES matching decompilation. Read it
before your first change; everything else in `docs/` is a reference it links to.

The project reconstructs the retail executable (`SLUS_216.21`, NTSC-U) from split assembly,
data and C, and checks the rebuilt image byte for byte against the original. A function counts
as decompiled only when **plausible, ordinary source** compiles to exactly the retail bytes —
exact bytes alone do not prove that the recovered source spelling, names or types are the
original ones.

## Getting set up

Full prerequisites, the FLEXlm workaround, binutils and the toolchain table are in
[Building](building.md) and [Toolchain](toolchain.md). In short:

- Metrowerks CodeWarrior PS2 `mwcps2-3.0.1b210-060308` (`mwccps2.exe`, `mwldps2.exe`), used
  with `-O2 -Iinclude`. The suite is not stored in this repository.
- GNU MIPS little-endian binutils with R5900 support (`mipsel-linux-gnu-as`,
  `mipsel-linux-gnu-objcopy`).
- Python 3.10+, `git`, `ninja`, and `python -m pip install -r requirements.txt`.
- Your own retail `SLUS_216.21` (SHA-1 `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb`,
  9,096,860 bytes). It is copyrighted, is not committed, and must come from your copy.

Create the machine-local config (gitignored) at `tools/verify_config.local.json`:

```json
{
  "mwcc": "<path>/mwccps2.exe",
  "retail_elf": "<path>/SLUS_216.21"
}
```

`P3_MWCC` and `P3_RETAIL_ELF` override the same two paths. A few units were built by another
compiler (the CRI ADX middleware with ee-gcc 2.96);
they are listed with their evidence in `config/compilers.txt`; on a machine that lacks that
compiler `python tools/verify.py` reports their functions `SKIPPED` (not a failure, never a match). The RenderWare 3.7 library functions (`src/rw/b119`) are `INCLUDE_ASM` pending a
clean-room decompilation from the binary ([vendor-code.md](vendor-code.md)); no unit is built
with their compiler.

```sh
python configure.py    # extracts image.bin, runs splat, writes build.ninja
ninja                  # compile, link, splice, check the retail checksum
```

Re-run `python configure.py` after adding or removing a source file, or after changing a
function's `NONMATCHING` tag: it decides which units are candidates for linking as C.

## Matching rules

The canonical rules are the Megami matching rules, adopted with the local additions recorded
in [matching.md](matching.md). The short version:

- **No fakematches.** No instruction-emitting inline asm for computation the compiler can
  express, no register bindings outside a documented compiler constraint, no computed gotos
  standing in for a `switch`, no dummy variables, `volatile` or one-off wrappers added only to
  steer codegen, and no permuter output landed as it came out of the search.
- **COP2/VU0/MMI asm: operands from C, unless the idiom hard-codes them** (dds-decomp's rule).
  VU0 and MMI asm takes its operands through constraints. A fixed-register idiom, i.e. a
  retail sequence that always uses the same scratch GPR (the colour unpack `lw $2` /
  `pextlb $2,$0,$2` / `qmtc2.ni $2,$vf10`, like SDK macros that hard-code registers), may name
  that GPR, but only inside one shared `static __inline` helper or macro in `include/`. That
  helper must have more than one user or mirror a known SDK macro, and must be preceded by
  `/* fixed-register idiom: <the retail pattern it reproduces, an example address; the measured
  floor with C operands> */`. It may never name `$sp`, `$gp`, `$fp` or `$ra`, or a stack offset,
  and C bodies never contain asm naming a GPR. The plausibility gate enforces all of this.
- **Truthful types and values.** Types, lifetimes, ABI and memory effects must be the real
  ones. A typed struct member replaces a byte cursor; a named object replaces an offset.
- **Documented levers only.** When a residual comes from a scheduler or allocation decision,
  the fix is a source shape recorded in [matching-levers.md](matching-levers.md) with the
  measurement that justifies it, not an artificial statement.
- **Integer pointer sums are banned, with one measured exception.** `(T *)(offset + (s32)base)`
  is allowed only where retail adds index-first, which no typed spelling reproduces, and only with a
  same-line `/* addu order: ... */` note ([matching-levers.md E.5a](matching-levers.md)).
- **Runtime-sized blobs, byte-addressed.** Where a single allocation holds blobs whose sizes are
  runtime values (descriptor-table lengths, not fixed types), a `u8*` cursor may step over them
  by those lengths after the typed parts (`&storage->samples[n]`) end. Every advance must be a
  runtime length or `count * sizeof(T)`, never a fixed offset standing in for a field, and the line
  carries `/* runtime-sized blobs: lengths from <table address> */` (mdlEffect `00332070`).
- **One shared-exit label, measured.** Forward `goto`s to a single label per function, named for its
  meaning (`done`, `fail`, `notFound`, `draw`), when plain `return`s, `break`s and flags measurably differ (a
  multi-level exit from nested loops, or several guards reaching one exit), is ordinary C (as in
  dds-decomp's idioms). Each such `goto` line carries `/* shared exit: <forms tried, nd> */`; the gate
  flags any other `goto`. Use as few jumps as the control flow allows (`H_Fade_Anim` needs two:
  its two fade-in cases are separated by a returning case).
- **A direct jump is a jump of the source; a second label is a reviewed exception.** b210 chains a branch to an
  unconditional branch and never threads a jump through a test (`python tools/jump_thread_lab.py` checks it on the
  compiler; [matching-levers.md D.12](matching-levers.md)): a constant assigned in an arm and tested at the join
  stays a store and a test, an inline's `return 1` is materialised and tested at the call, and a `break` followed by a
  re-test lands on a recomputed compare. A branch that retail takes from inside one region straight into another was
  therefore written as a jump, and a test retail repeats after a loop (a second, never-taken branch on the loop's own
  compare) was written as a test. The shared-exit label covers this when one label is enough. A second label is granted
  per function by a maintainer ruling only, when both targets are literal jumps in retail and every structured form was
  measured: forward, never into a loop or into a case body from outside it; the `goto` line carries
  `/* direct jump: retail <from> -> <to>; b210 does not thread (tools/jump_thread_lab.py); structured forms measured: ... */`;
  the facts go in the function's comment block; and `config/goto_allowlist.txt` (file | function | label | reason) lists
  the label. The gate takes a `goto L;` off its count only with that same-line note and that entry
  (`K_FldEvent_UpdateFldEventTask`, the attack test's jump into the swing). A backward jump is a loop statement, with one
  reviewed extension: the back edge of a provably irreducible loop (two entries, e.g. a `case` label inside it), whose
  entry names both loop entries (`func_0031b220`, the decode retry).
- **One real type per field: no dual views.** A `union` that overlays one field under two types
  is banned: an integer handle and a pointer (`union { u32 handles[60]; Foo *objects[60]; }`), a
  `u64` or `u_long128` over narrower or float members used to pass or copy by-value data, or a signed
  and an unsigned twin of one width. Give the field the one type retail's loads show (`lh`/`lhu`,
  `slt`/`sltu`), cast at the callee boundary where an integer is really passed, and pass a real struct
  by value where a packed doubleword stood (`MaestroStreamDimensions`, `RwV2d`, `CampPair`). A union
  stays when its members serve different kinds of object and a discriminant field selects the member
  (per-command payloads, per-state reuse): mark its opening line `/* tagged: <field> */` and name the
  field, or a path such as `EvtNode.kind`, nothing else inside the comment.
- **No comma operator in a MATCH body.** `(a = x, b = y)`, `if ((t = p->a, t < n))`, `return a, b;`
  and `a = 1, b = 2;` sequence loads inside one expression to pin codegen. Write the statements; an
  assignment inside a condition (`(x = f()) != 0`) is ordinary C. Commas in call arguments, `for (...)`
  headers, declarations and initialisers are not comma operators.
- **Only `tools/verify.py` proves a match.** A green `ninja` proves the image is
  byte-identical; it does not prove that this function's C produced its bytes.

Before you demote a near-miss to `NONMATCHING`, work the checklist at the top of
[matching-levers.md](matching-levers.md#before-you-demote) — it is the difference between a
floor and an unfinished conversion. [matching.md](matching.md) covers the compiler and ABI
background (types, control flow, loops, allocation, `addu`/`mul.s` walls) and
[recovery_playbook.md](recovery_playbook.md) the loop for a function that is close.

## The plausibility gate and the grandfathered list

`tools/plausibility_audit.py --gate` fails when a function that claims `MATCH` still reads like
decompiler output: raw offsets (`*(u32*)((u8*)p + 0x18)`, or spelled as an index, `work[0x2a5c / 4]`),
flat byte cursors and stride maths,
Ghidra names (`iVar1`, `param_1`), role-less temporaries (a copy into a second named local with a role of its own, such as a loop bound, a previous value or a working copy, is allowed: see AGENTS.md), steering casts (not a value-converting integer cast that retail visibly performs at that site, such as `(s8)` read back with `lb`: see AGENTS.md), `#pragma alias`/typed alias names, `goto`
where a loop or switch exists, `volatile` used to pin codegen, asm barriers naming GPRs, and
`comma_expr`, a comma operator in a body (grouping parentheses, a condition, an index, `return`, an
expression statement; call arguments, `for` headers, declarators and initialisers are not). The comma check
tokenizes the body (strings, character constants, comments and preprocessor lines are never code) and
tracks the bracket stack, and it also counts a use of a first-party macro whose expansion holds one; unlike
the other kinds it is never grandfathered. It audits only the marked function's own definition, with
comments blanked, plus every unmarked helper.

`--unions` (part of the gate when given as `--gate --unions`; alone it lists the findings and writes
`build/union_findings.json`) reads every union in first-party `include/` and `src/` (the vendor trees,
libgcc's `src/_divdi3.c`/`src/_moddi3.c` and the SDK compat header `include/mw_harvest_compat.h` are
skipped), lays its members out (natural alignment, 4-byte pointers, nested structs and unions flattened) and
compares the leaves that share bytes: `int_ptr` (an integer and a pointer of different members overlap),
`wide_int` (a 64- or 128-bit integer overlaps a narrower, float or pointer leaf of another member) and
`sign_twin` (two integers of one width and offset, one signed and one unsigned). A union whose opening line
(the `union` keyword's or the `{`'s) carries `/* tagged: <field> */` is exempt. The union gate has no
grandfathered list: the tree must have zero unexempted findings. Float/integer bit views of one width
(`union { f32 f; u32 bits; }`) are not flagged.

`--unions2` is the second pass over the same unions (alone it prints the findings by owner share and writes
`build/union2_findings.json`; inside `--gate` it fails on any finding, and `--gate --unions` runs it too: the tree is at zero). It adds the kinds the first pass does not
compare: `float_int` (an f32 over an integer, e.g. an f32 table read as sprite ids), `float_ptr` and `int_width` (integers of
different widths over the same bytes: `u32` over `u16[2]`), and it looks at the code. A union counts when a function claimed as
`MATCH` reaches two of its members through one base expression (`pose.state.position` and `pose.state.rotation`; a union held
under a member name must be reached through that name, and one-letter member names are never matched by name), and a
`/* tagged: <field> */` comment only counts when the field is a member of the enclosing struct (or an ancestor of it) and that
function reads the field. Findings are `dual_access` (untagged), `tag_field` (no such field in the enclosing struct; a union local
to a function has no enclosing struct) and `tag_unread`. Exempt without a tag: a union of exactly one 32-bit integer word and one
4-byte colour view (`RwRGBA`, `u8[4]` or a struct of four `u8` channels), the packed-colour idiom the pun gate already accepts; a
float, a pointer, a 16-bit view or a third member in the union ends the exemption. Fix a finding by giving the field its one real
type (the body then keeps MATCH or is demoted with a `Residual:` that names the 0-edit spelling), by deleting an unused member, or,
when the code really selects the member by a field it tests, by the tag comment.

`--puns` (part of the gate as `--gate --puns`; alone it lists the findings and writes `build/pun_findings.json`)
flags, in a claimed-MATCH body, an inline helper or a macro it uses, `*(T *)&lvalue` (the object viewed as another
type) and byte-stride indexing `table[i * 0xNN]`. It exempts by type and nothing else: the RwRGBA packed-word idiom
(a view AS `RwRGBA` of any word, or a 32-bit integer view of an lvalue declared `RwRGBA`: RenderWare treats RwRGBA
as a packed `RwUInt32`), real qword transfers through `u_long128`/`long128`, an array-size declaration
(`static u8 buf[0x34 * 0x100];`) and a stride over an array whose declared element type is not a byte (the
flattened grid `path[x + y * 0x10]` is an element index). Any other site is retyped (the field's real type, or a
struct copy of the same type; a float-bit store is the float literal, a copied initializer table is the local's
aggregate initializer), or the function is demoted to `NONMATCHING` with a `// Residual:` note naming the measured
honest form; the few reviewed sites that need neither live in `config/pun_allowlist.txt` (file | function | snippet
| reason; it only shrinks). A pun is never grandfathered.

`--argcast` (alone it lists the findings with a count by kind and file and writes `build/argcast_findings.json`; with `--gate` it fails the
gate, never grandfathered) flags a pointer cast, or a cast between a pointer and an integer, on a call argument or a returned value in a
claimed-MATCH body, an inline helper or a macro it uses: `f((DatUnit*)unit)` where `unit` is a `u32`, `return (NmContext*)task;`, `g((void*)0x44)`,
`h((u32)&x)`, `g((A*)b)` with a `B* b`. The cast makes the one call compile against a callee whose declared type is not the value's: the
parameter, the local that carries the value, the field or the callee's return type is typed wrongly, or the value really is another type and
the cast hides it. Exempt: a value-converting integer cast (`(u8)x`, `(s16)y`: the operand is no pointer), the cast of NULL/0, and a `void *`
viewed as a struct pointer (a work area or a payload read as its real struct: a `void *` has no type of its own), and an integer handed to a
`void *` parameter a vendor header declares, whether the SDK function is called by name (`RpSkyRenderStateSet`) or through a variable of the
vendor function-pointer typedef `RwRenderStateSetFunc` (`(*setState)(rwRENDERSTATEZTESTENABLE, (void*)TRUE)` is the SDK's `RwRenderStateSet`
macro written out; the slot locals that stay are the `--rwslots` allowlist's measured sites). A `void *` cast to a byte or
scalar pointer is not exempt, nor is an identity cast. The honest forms: type the parameter or the local as the pointer it is (and the
caller's `(u32)` casts go with it), give the callee its pointer return type, make the field the pointer it holds, hold the work area as `void *`
and view it as its struct. A cast that stays has a reason in `config/argcast_allowlist.txt` (file | function | cast expression | reason): what the
compiler said when the cast was removed, or that the bytes change; a line whose cast is gone fails the gate and the list only shrinks.

`--launder` (alone it lists the findings and writes `build/launder_findings.json`; with `--gate` it fails the gate, never
grandfathered) flags pointer/integer laundering in a claimed-MATCH body, an inline helper or a macro it uses: `(uintptr_t)x`,
`(int)(uintptr_t)&arr[i]` and `(u32)&x` hold, compute or pass an address through an integer. It exempts a use that only masks
or reduces the address (`(u32)p & 0xf`, `(uintptr_t)p % 16`, `(u32)&x >> 4`: alignment tests, hashing). The honest forms: a
pointer stored in an int local or field gets the pointer type, an int-returning wrapper that really returns a pointer gets its
pointer prototype, a `(int)&arr[i]` selection becomes a pointer-typed local, an address argument gets a pointer parameter. The
few genuine address-as-integer uses (DMA and hardware registers, SDK APIs that take u32 addresses, alignment arithmetic, an
address read out of a data word, printing) are listed one per line in `config/launder_allowlist.txt` (file | function | snippet |
reason); the list only shrinks.

The `sum_deref` check is always part of `--gate` (`--sumderef` alone lists the findings and writes `build/sum_deref_findings.json`; never
grandfathered): a pointer cast over a sum that holds a nonzero literal and a non-literal term, dereferenced with `*`, `->`, `[ ]` or `.`
(`*(BtlUnit **)(gBtl + i * 8 + 0x150)`, `*(u32 *)(((c != 0x119) << 2) + gBuf + 0xb58)`, `((T *)(p + 0x20))->x`). The `raw_offset` pattern only
sees `base + 0x18`; this one sees the same offset behind a stride, a shift, a function result or an integer global that holds an address. The
honest forms are the members and subscripts of the object's struct (`gBtl->unitLists[i].head`, an element pointer local `list = &gBtl->unitLists[i]`
where the typed subscript measures differently). A body that does not match with the typed form is demoted to `NONMATCHING` with a
`// Residual:` note that names the measured edits and the raw 0-edit spelling it did not use. The check also flags pure stride math with
no literal offset: a non-literal base plus at least one term scaled by a literal (`*(u16 *)(gTable + pcId * 0x364 + slot * 0x14)`,
`*(u32 *)(p + (i << 2))`); an index scaled by a name (`i * stride`) is left alone.

The `byte_cursor` check (always part of `--gate`, never grandfathered; `--bytecursor` lists it) flags a byte-pointer local
(`u8`/`s8`/`char`/`void *`) that is assigned a raw sum (a nonzero literal term, or an index scaled by a literal) and then dereferenced
through a pointer cast: `entry = base + 8; entry += offset; v = *(u32 *)entry;` hides the offset in a local where the offset-sum and
stride checks cannot see it. The honest form is the struct and a subscript. A parser of runtime data (a variable-length blob whose
offsets are read from the data, so no fixed struct exists) is listed one per line in `config/byte_cursor_allowlist.txt` (file | FUN
address | reason); the list may only shrink, and a line whose function no longer has a cursor fails the gate.

The `byte_index` check (always part of `--gate`, never grandfathered; `--byteindex` lists it) flags a literal index over a byte cast of a
typed object or a `void *`: `((u8 *)panel)[0x17] = 0`, `((u8 *)unit->mdl)[0x388] |= 0x20`, `((s8 *)first)[0x19] = -1`. It is the same field
offset the raw-offset checks catch, written one bracket pair away; the honest form is the struct member. A byte buffer (`u8 *`, a `char`
array) is no typed object, and index 0 is a pun (`--puns`). A function that really reads a byte where the struct has no byte member, or walks a
byte stream, is listed in `config/byte_index_allowlist.txt` (file | FUN address | reason; may only shrink, stale lines fail). The scan also
reaches an unmarked helper that follows a `#define` or `#pragma` line, which the helper scan used to skip.

The `word_work` check (repo-level, always part of `--gate`, never grandfathered; `--wordwork` lists it) flags a file-scope declaration of a
word, halfword or int pointer whose name ends in Work, Task, Panel, Root, Ctx or Manager (`extern u32* gBpResWork;`): a shared work pointer
whose functions cast it to the real struct. Declare it as a pointer to that struct. One whose struct is not recovered yet is listed in
`config/word_work_allowlist.txt` (file | name | reason; may only shrink).

The `fnptr_call` check (always part of `--gate`, never grandfathered) flags a call through a cast function pointer, `((void (*)(s32, void *))callFunc)(isRestored, data)` or
`((void* (*)(u8, u32))rwGlobals.memFuncs.RwMalloc)(size, hint)`: the cast re-types the callee for that one call (an argument not narrowed to the callee's `u8`, a result read at
another width) and hides that the pointer, the table field or the callee carries the wrong type. `--callcast` never saw it (it reads self-calling cast macros). Declare the real
type; a reviewed site is one line in `config/fnptr_call_allowlist.txt` (file | FUN address | reason; may only shrink, stale lines fail). A function pointer passed as an argument
(`(void (*)())fn` to RpClumpForAllAtomics) is a callback type and is not flagged.

The `fnptr_cast` check (always part of `--gate`, never grandfathered) flags a function or local cast to a callback type, `(KwlnTaskUpdateFunc)func_00183410`,
`(void (*)())FldRc_ScaleAtomicMaterialColors`: the callee is defined with a type the API's callback type does not have, and the cast hides it at the one place the pointer is handed over. The callback
types are the function-pointer typedefs of the first-party headers; a cast of NULL, of a call result or of a member is not flagged. A cast whose callee already has the callback's
signature converts nothing and is deleted (38 were). The rest are one line each in `config/fnptr_cast_allowlist.txt` (file | FUN address | reason: the callee's signature against
the callback's; the list may only shrink, stale lines fail). It is the work list for retyping the callees (e.g. the 87 `FormationPredicate` casts of the `btlCond_*` conditions:
a `u8` result and a `short` parameter against `u32 (BtlAction*, u32)`).

The `wide_sig` check (always part of `--gate`, never grandfathered; `--widesig` lists it) flags a `u64`, `s64` or `long` (all one 64-bit
register type in mwcc) in the signature of a MATCH definition, as a return or a parameter. A decompiler gives that spelling to every
register-wide return and every argument it cannot name; the source did not, and the u64 view changes bytes (a zero-extension, a
doubleword move) that the real narrow type would not, so a body can measure better under it. Find the real type from the callers (a
result only tested against 0 is an `int` or `u32`, an unused first argument of a callback is the pointer the table passes, a handle is a
pointer) and keep the function MATCH, or demote it with a `// Residual:` note that records the u64 spelling and the bytes. A value that
really is 64 bits wide is listed one per line in `config/wide_sig_allowlist.txt` (file | FUN address | reason); the list may only shrink,
and a line whose function no longer has a wide signature fails the gate. `u_long128`/`u128` qword idioms are not flagged.

`--rwslots` (alone it lists the findings and writes `build/rwslot_findings.json`; with `--gate` it fails the gate) flags the pointer
locals that hold the address of an `rwGlobals.device` or `rwGlobals.memFuncs` member (`setState = &rwGlobals.device.setRenderState;
(*setState)(...)`) and the identifiers that name an address inside `rwGlobals` a second time (`D_0096009C`, `DAT_009600a0`). The game
called the SDK macros, so the honest spelling is `RwRenderStateSet`, `RwRenderStateGet`, `RwIm2DRenderTriangle`,
`RwIm2DRenderPrimitive`, `RwIm2DRenderIndexedPrimitive`, `RwIm2DGetNearScreenZ`/`RwIm2DGetFarScreenZ`, `RwMalloc`, `RwFree`,
`RwCalloc` (include/rw/rwplcore.h); with them the compiler forms the slot address and keeps it in a saved register by itself, and
a record argument is passed as its `RwIm2DVertex` array (`slot->vertices`), not through a function-pointer typedef. A site in a MATCH
function, or a second name declared at file scope, fails the gate unless `config/rwslots_allowlist.txt` lists it (file | function |
name | `measured: macro form nd N`, a function the macro form moves off nd 0, or `pending: <lane>`); a line whose site is gone fails
too, so the list only shrinks. NONMATCHING functions are not gated.

`--pragmas` (`tools/pragma_scope.py`; alone it lists the findings and writes `build/pragma_scope.json`) checks that an optimisation
pragma acts only on the functions it is written around. b210's model, measured on a micro file by `tools/pragma_lab.py`: `on`/`off`
push the knob's old value on a stack of its own and `reset` pops it; `#pragma push`/`pop` save and restore the knob values (and the
optimisation level) but not those stacks; `optimization_level N` re-applies that level's defaults to every knob (a bare `opt_X on`
before it is gone) and leaves the stacks alone. So `on ... reset` and `push ... pop` pairs are fine, but a `reset` after a
`push`/`on`/`pop` block pops the block's dead entry and can re-expose an `on` (reported as `leak`), a bare `on` that nothing closes runs
to the end of the file or into the next part (`open`), and a push without its pop is `unbalanced`. Fix by scoping the setting to the
functions that need it (`#pragma push` / knob / `#pragma pop`), deleting the stray `reset`, or writing the explicit value
(`#pragma opt_loop_invariants off`) where `reset` was meant as "the default". A reviewed exception goes in
`config/pragma_scope_allowlist.txt` with the measurement; there is no baseline.

`--rawaddr` adds the raw-address checks, which read what a spelling means after the file's own macros
are expanded: `literal_deref` (`*(T*)0x0083aa98`, `((T*)0x0083aa98)[i]`, and the same through a macro
that casts its parameter, `U32(0x0083a730)`), `literal_ptr` (an image address cast to a pointer and held
or passed), `byte_offset` (`(u8*)obj + k`, `(char*)&gObj - k` over a declared, non-byte object) and
`macro_raw` (a raw offset or steering cast that exists only once a macro is expanded), `call_offset`
(`(u8*)CALL() + k` where the callee does not return a byte pointer or `void*`: the object comes back
through a call and the caller walks into it) and `byte_view` (a function that returns a byte cast of a
typed object, `return (u8*)gBtl;`, and the callers that add an offset to that result). An address is a
literal in RAM below 0x02000000 and its cached/uncached aliases; hardware registers, the scratchpad,
small numbers and offsets over byte buffers, `void *` or integer variables are not flagged. The checks
run as part of `--gate` for first-party code; alone,
`python tools/plausibility_audit.py --rawaddr [--report R]` writes `build/rawaddr_findings.json` (every
flagged MATCH function, per file, with the offending source, vendor trees apart). The honest
forms are: declare the object at its real start address (a new data symbol, `symbols_recovered.txt`),
or use the struct and its field.

Findings that predate the rule live in `config/plausibility_grandfathered.txt`, one
`<address> <file> <flags>` line each. **The list may only shrink.** When you clean a function,
or demote one that cannot be cleaned, delete its line in the same change. Never add one.

Demotion is a legitimate outcome and is preferred to a grandfathered raw body: a plausible
`NONMATCHING` implementation with a `// Residual:` note explaining the measured floor is
useful source; a byte-cursor body is not. Record the floor in the note (`nd`, edits,
instruction counts) and in [matching-levers.md](matching-levers.md) if it is a new class.

## One name per address

A function or data object has one name. `config/symbol_addrs.txt` (splat's map) and
`config/symbols_recovered.txt` (what first-party C links against) register names at addresses; an address
registered under two names (`H_Cdvd_Destroy`, `func_00100ec0` and `FUN_00100ec0`) lets source spell the
same object two ways. `python tools/name_dupes.py --gate`, part of `python tools/name_audit.py --gate`
(`ninja names`), fails when:

- an address has more than one registered name across the two files (`_gp` and `_mips_gp0_value`, the linker's
  spelling of the global pointer, are the one allowed pair), or a name is registered at two addresses;
- a file-local `static` of one name, type and size is declared in two translation units (a unit and the `.c` parts it includes are one) that
  both use it, and the declarations name no different retail addresses: one retail object, two C objects, whatever the trailing comment
  says (`python tools/name_dupes.py --statics` lists them). Twin units that each really link their own copy are listed one name per line in
  `config/static_twins_allowlist.txt` (name | reason; may only shrink, stale lines fail);
- an `extern` object is declared twice in one translation unit (a `.c`, the `.c` parts it includes, the first-party headers they include):
  `extern u8 gFrFontCurrentSlot;` in the unity head and again in its `_frFont.c` part, `extern f32 gHalfPi;` in a `.c` and in `kwln.h`.
  One retail object is one declaration: keep the header's, else the first in include order, and delete the rest
  (`python tools/name_dupes.py --externs` lists them; no allowlist);
- a *named* `extern` object is declared in the `.c` files of two or more units, or in a `.c` while a first-party header declares it: the object has no
  owner header. Declare it once, in the header of the module that owns it, and include that header (`python tools/name_dupes.py --owners` lists them;
  `config/extern_owner_allowlist.txt`, name | reason, holds the reviewed exceptions and may only shrink). Placeholder spellings are the census's;
- a non-static global is defined in two or more translation units (`python tools/name_dupes.py --definitions`; no allowlist): define it in the
  unit that owns it and declare it extern through the owner's header;
- `config/name_dupes_allowlist.txt` lists a (file, legacy spelling) pair the file no longer spells (stale: delete the
  line), a line has no reason, or a file spells a listed legacy name without a line;
- two address-spelled names of the code differ only in letter case or placeholder prefix (`FUN_00171B50` beside `FUN_00171b50`: both resolve
  to one address through their digits, so the second is a second declaration, usually with other parameter types,
  that no registry line shows; likewise `FUN_001a7020` beside `func_001a7020` and `D_0068f0f0` beside `DAT_0068f0f0`).
  `python tools/name_dupes.py --twins` lists them, `--fold-twins` renames the less used spelling (a registered one
  wins); comments, strings and the `// FUN_XXXXXXXX` marker line do not count. The groups a unit still needs two
  spellings of are listed in `config/name_twins_allowlist.txt` (one address per line; it may only shrink).

Rules for a change:

- Register a name once. A name with a real meaning replaces the `func_`/`FUN_`/`DAT_`/`D_` line instead of
  sitting beside it: rename every use in `src/` and `include/` (code, `#define` bodies and comments; never the
  `// FUN_XXXXXXXX` marker, which is the address) and delete the old line. The address-spelled placeholders resolve
  through their own digits (`tools/symnames.py`), so a deleted `FUN_`/`func_`/`DAT_` line needs no replacement.
- A splat-map line (`symbol_addrs.txt`) of a second name may go: with the first-party name registered, splat carves the
  same function boundaries (measured: 403 such lines deleted, same asm line counts, only label spellings differ).
  Never add a first-party name to `symbol_addrs.txt`; that file is the upstream decomp's map (Persona 3 retail has no
  symbols) and `name_audit.py` reads it as `upstream-map` provenance.
- `python tools/name_dupes.py` prints the census (canonical name per address and why), `--plan` the renames,
  `--apply ADDR...` does them in `src/` and `include/` with the line endings kept, `--spellings` lists address-spelled
  names still used at an address registered under another name. The canonical name is the real name with the
  strongest `config/name_sources.txt` provenance, then the one splat's map names, then the one a definition uses, then
  the most used; address-spelled placeholders pick the one a definition uses. Several real names at one address
  is a naming decision (`OVERRIDES` in the tool records the ones already decided).
- Where the canonical prototype does not fit a unit's raw-int or K&R call (the unit includes the real declaration, or
  declares the function twice with two shapes), the unit keeps the old spelling and the pair is listed in
  `config/name_dupes_allowlist.txt` with the reason. That list may only shrink: retype the call (the prototype debt is
  in [notes/one-name-per-address.md](notes/one-name-per-address.md)), rename, delete the line. `src/Event/Fcl` takes pure
  renames only unless the Fcl lane agrees.

## Merge gates

Every change must pass all of these. Run them before you report a function as matched.
Run verification while that checkout is stable: `verify.py` rejects a report if its
source, configuration or header inputs change during the scan. Other worktrees can
verify concurrently; each run uses separate temporary object files.

| Gate | Command | What it proves |
|---|---|---|
| Per-function | `python tools/verify.py [file.c]` | the function's C compiles to the retail bytes, padding included |
| Plausibility | `python tools/plausibility_audit.py --gate --callcast --unions --unions2 --puns --launder --argcast --pragmas --rwslots` (`ninja plausibility`) | no `MATCH` claim reads like decompiler output or carries a comma operator, and no union overlays one field under two types |
| Source lint | `ninja lint` (`python tools/decomp_lint.py --severity error`) | no error-tier finding of `tools/decomp_lint.py` in `src/` and `include/`: a banned pragma (`optimization_level 0/1`, `schedule off`, `opt_common_subs off`, `opt_rebuildconditionals`) or a `volatile` with no `measured` note within three lines (or above the marker), a pragma state left on or off at the end of a unit, an `INCLUDE_ASM` fallback behind a `MATCH` marker, a symbol declared twice with different signatures, mixed line endings |
| Relocations | `ninja reloc` | masked relocation fields name the right symbols, including `lui`/`addiu` function-address pairs |
| Literals | `ninja literals` | the strings, floats, tables and statics a matched function reads, and the strings its pointer tables name, are retail's bytes at the address retail's instruction reaches |
| Data tables | `ninja data` (`python tools/data_audit.py --gate`, after the objects are built) | every initialised `static` table with a retail address in its comment, as the compiler laid it out, equals retail's bytes: relocated words resolve to the retail address of their targets, pooled strings are compared by text, the extent is retail's; this reaches tables only another table points to, which the literal audit cannot |
| Call shapes | `ninja defuse` | every call site passes the argument count its matched definition takes and only uses a value the definition returns (a K&R `f();` declaration is the truthful form when retail leaves the extra registers unset; a narrower local prototype is not; calls and definitions are compared by retail address, so spelling `FUN_` against `func_` does not dodge it; reviewed exceptions: `config/defuse_allowlist.txt`, which may only shrink) |
| Prototypes | `ninja protos` (`python tools/proto_conflicts.py --gate --lint`) | no call has no prototype (`protos_lint.py`), and every declaration and definition of a function, read from the preprocessed text of every first-party unit, has one signature (baseline `config/proto_conflicts_baseline.txt`, `function \| disagreeing sites`, may only shrink) |
| Results | `ninja returns` (`python tools/return_audit.py --gate`) | no result is passed through by accident: no non-void definition has a path to its closing brace (mwcc's own flow analysis, `-w on`), and no `void` definition has a result a retail caller reads (the retail executable decoded for readers of `$v0`/`$f0` after each call, through chains of pass-throughs and callback tables); reviewed exceptions `config/return_audit_allowlist.txt` (with a reason, frozen seed `config/return_audit_seed.txt`) and the third-party baseline `config/return_audit_vendor.txt`, which may only shrink |
| Image | `python configure.py && ninja` | the spliced `build/SLUS_216.21` matches the retail SHA-1 |
| Readability | `ninja readability` (`python tools/readability.py --gate`) | no readability count rose: placeholder names, unnamed or untouched struct fields, untyped pointers, magic numbers, raw offsets, uncommented long functions, weak name provenance, per category and per module directory (baseline `config/readability_baseline.json`, may only shrink; needs the python `clang` package, `pip install -r requirements.txt`) |
| Stale names | `ninja stalenames` (`python tools/stale_names.py --check`) | no identifier renamed away (`config/rename_history.tsv` and, from git, every rename since its `mined-through` revision) is still written in the docs, the data-table templates, tool docstrings or the comments of `src/` and `include/`; a line that says it is history, or a reviewed row of `config/stale_names_allow.txt`, is exempt |
| Parameter names | `ninja protonames` (`python tools/proto_names.py lint --gate`) | every parameter of a prototype that is nameless or `arg0` / `param_1` takes the name another declaration or the definition of the same function has (`proto_names.py apply --write` does it, prototypes only), and no function has two different real names at one parameter position beyond `config/proto_names_baseline.txt` (may only shrink); needs python `clang` |

The reloc gate exists because `verify.py` masks relocation fields: a function can be
byte-identical and still call the wrong function or build the wrong callback address. Third-party
library findings are printed but do not fail it.

The literal gate exists for the same reason: the masked `lui`/`addiu` and gp-relative fields are what
name a string, a float or a table, so a function that loads its own wrong literal still compares
equal, and the checksum cannot see it because the link takes data from retail.
`python tools/literal_audit.py --report build/verify.json` recompiles every unit with a matched function,
resolves each reference to data the object defines through retail's immediates and `_gp`, and compares
the bytes (words with a relocation of their own are skipped; pointer tables are followed to the literals
they name). A finding reads `file function @addr: literal <sym> differs at +off (ours ... retail ...)`.
Fix the source to retail's bytes (`python tools/link_report.py --retail ADDR LEN` prints them): the
exact text with its escapes, trailing spaces and encoding, or the table with retail's real extent and
start; a table that retail indexes from `base - 4` is a table whose real first element is at `base`.
`ninja literals` also runs `--unmarked`: that audit reaches only data a matched function relocates to, so
a string in a `static` helper or a context function with no verify row, or a message table nothing
matched reads, escaped it (a Persona 4 error string survived in `src/cri/libadxe/lsc_svr.c` that way).
`--unmarked` compiles every unit of the report and requires every NUL-terminated printable string
its object defines (relocated words and the float pools are skipped) to exist in retail's loadable
image; a suffix-merged tail counts. A finding reads `unit section+off symbol: string "..." is not in the
retail image`: fix the text to retail's, delete the dead copy, or, for a string whose retail
counterpart is not found yet, list it in `config/literal_unmarked_allowlist.txt`
(`unit | escaped string | reason`; the list may only shrink and a stale line fails the gate).

A table `tools/data_define.py` wrote (a `static` with the retail address in its trailing comment) is reached by those audits only
through the function that reads it: a list-entry array behind a stock row behind the shop entry table is not. `python
tools/data_audit.py [--gate]` (after `ninja`) closes that gap: it takes every such table as the compiler laid it out, resolves the
relocated words to the retail addresses of their targets (another audited table, a registered name, a pooled string whose text is
compared with the text retail's pointer reaches) and compares the bytes with the retail image. A mismatch, a wrong extent or an
unresolvable pointer is reported; the tree is at zero (346 tables).
The same gate (`--dead`) fails a first-party file `static` that nothing in its translation unit names (the unit, the `.c` parts it
includes, their headers; comments do not count) and whose comment names no retail address. The link drops such an object
(`tools/elfstrip.py`), so it occupies no retail bytes: it is a leftover copy of an object another file owns, a Ghidra temporary, or a
placeholder for data nobody located. Delete it. One that stands for a retail table keeps its address (`// 005d53a0`, on the first line of a
multi-line initialiser) and is then audited like any table. The sweep that added the gate removed 131 of them (21 Camp animation
pointers, the SFD queue state of four sound units, the `h_malloc` input arrays copied into `h_fileSetup` and `h_memcard`, ...).
The same gate also fails an `extern` object a `.c` declares that nothing in its unit reads (276 deleted in the sweep), and a `static` function or static
prototype of a `.c` that nothing in its unit calls and whose doc block above carries no retail marker or address (209 deleted, in 74 files, to a fixed point: a deleted
caller exposes its callees). A `static` that carries a `// FUN_` marker is a verified retail function and stays; `static inline` helpers in headers are not scanned.
**One prototype per function.** mwcc rejects two disagreeing declarations of one function inside a unit, so a disagreement can only live across units: `battle.c` declares
`datSetFatigueCounter(s16, s64)` for itself while `g_data.h` and the definition say `u16`, and every call site compiles against its own private idea of the callee (an argument
widened, a return value sign-extended or not). `python tools/proto_conflicts.py` preprocesses every first-party unit exactly as the build compiles it (`mwcc -E`, the flags of
`tools/toolchain.py`), reads the declarations with a small C declaration parser (typedefs resolved, parameter names and top-level parameter qualifiers dropped, arrays and functions
decayed, pointee qualifiers kept, K&R definitions promoted, block-scope `extern`s included) and merges them by function (`FUN_00169AE0`, `func_00169ae0` and a registered name
for that address are one function; static functions are local and skipped). A function whose prototyped signatures differ is a conflict: the reference is the definition's
signature (else the owner header's, else the most common one), every other site is a disagreeing site with its file:line, and an unprototyped `int f();` agrees with any parameter
list but not with another return type. `--list [NAME ...]` prints the sites, `--split N` deals the directories out to N workers by site count, and the summary breaks the sites
down by directory and by kind (pointee, pointer/int, width, signedness, qualifiers, arity, return type, K&R promotion). To fix one: make the local prototype the header's
(declare it once in the owner's header and include it); a second declaration is never kept to steer a call. The one exception is a **retail view**: a MATCH caller whose
retail translation unit visibly saw another declaration of the callee (`andi 0xffff` on a result the callee already narrowed, float registers into an integer callee, no
sign-extension, a size loaded before the pointer moves) keeps it as a per-file prototype in its own `.c` (never a header, never a second spelling) and lists it in
`config/retail_view_allowlist.txt`: `function | caller file | view | evidence`, where the evidence has a `true:` part (the true type, proved by the callee's own body) and a
`retail:` part (the caller's instruction(s)), and the owner header carries the true type. A listed declaration is not a disagreeing site; the gate fails a malformed or
evidence-less line, a view in a header or under a second spelling, a stale line (the declaration is gone, the caller agrees now, nothing else carries the true type) and, once
`--close-views` froze the seeded set (`config/retail_view_seed.txt`), a line that was not in it, so the list only shrinks. Then `python
tools/proto_conflicts.py --update` ratchets the baseline down (it refuses to add a line or raise a count). `--vendor` also preprocesses src/rw, src/sce, src/lib (their definitions
then count as references); the default scope is the first-party units.
`python tools/proto_unify.py` does the mechanical part of a fix (`base` once on a committed tree, `base --stale` after a merge, then `apply NAME... --owner src/X`): it declares the definition's prototype in the
owner header, deletes the local declarations, includes the header, compiles every touched unit and keeps the edit only if each function's bytes and relocations equal the pristine
object (`--variants` also tries retyping the definition to a disagreeing caller's types); anything else is rolled back with the first reason. For a function with no C definition (retail asm, a vendor library) `apply --owner X --header H --proto "RET NAME(PARAMS);"` takes the typed prototype as the reference. A result is only `same` with evidence: a unit with no baseline, a baseline taken from a modified tree or older than a committed change of the unit, and a compile that fails or writes no object are failures, and `check` compiles every edited unit and every includer of an edited header on top of the units named. `tools/verify.py` stays the authority. Tests: `tests/test_proto_unify.py`.
`--gate` also fails a function prototype of a `.c` that nothing in its unit mentions again (`--dead` lists them): the first sweep deleted 7,927 of them in 150 files, the
P4-twin and Ghidra preludes, which was 1,300 of the 2,224 disagreeing sites. A prototype is dead when the unit (and its parts) mentions the name no more often than the parser found
declaration sites for it and no header of the unit mentions it.
Both `ninja reloc` and `ninja literals` read a current `build/verify.json`
(`python tools/verify.py --json build/verify.json`).

**Results the C never returns.** MWCC leaves `$v0` (`$f0`) as the last call left it, so a matching function can end a path without a `return`, or be declared `void`
although its last statement is a call whose value retail hands on to a caller that reads it; the bytes match because nothing touches the register. As C that is
undefined behaviour, and a port that compiles the same source returns whatever the register holds (the calendar task's successor task was lost that way,
`docs/notes/recovery-inventory-31.md`). `python tools/return_audit.py` (`ninja returns`) has two sources: mwcc's own flow analysis (`-w on` says "return value expected" at a
non-void function's closing brace or bare `return;`; every unit the default compiler builds is compiled once with its own flags, cached per unit under `build/`)
and the retail executable decoded with rabbitizer (for every function: the callers that read `$v0`/`$f0` after the call, those that return it on, and whether a table or a
`lui`/`addiu` pair makes it a callback). `FALL-OFF` (a non-void definition with a path off its end: `-CB` a callback, `-PASSIVE` nobody reads it) and `VOID` (a `void`
definition a retail caller reads) and `NARROW-CB` (a definition returning `u8`/`s8`/`u16`/`s16`/`char`/`short`, or `bool` where the unit's typedef makes it a byte, whose
address a retail data word or `lui`/`addiu` pair takes: a function-pointer table slot or a callback is read through the whole register, so the definition returns `s32`/`u32` and
the slot type agrees; the third-party ones are listed with `--all` and never fail) fail the gate. The fix is the plausible source: `return callee(...)` and the callee's true type in the one header that declares it
(`func_0017fe10` returns `KwlnTask*`, its caller returns it; a call result held across a store is a real local, `task = f(); work->x = 0; return task;`), or `void` where nothing
reads the result. A function whose retail code itself relies on the accident (the original source has no `return`, and `return x;` measurably costs bytes) is listed in
`config/return_audit_allowlist.txt` with the measurement; a line must also be in the frozen `config/return_audit_seed.txt` and a line whose finding is gone fails, so the list only
shrinks. Third-party units (RenderWare, CRI ADX, SCE, the C runtime) hold Ghidra-typed stubs whose results retail's callers read: their findings are a baseline
(`config/return_audit_vendor.txt`, `python tools/return_audit.py --update` ratchets it down and never adds). `--all` lists the soft classes (`VOID-CHAIN`, `VOID-CB`,
`VOID-N`: a result read only behind a pass-through, by indirect callers, or a reader that sees the caller's own `$v0` across a same-unit callee that never writes it).

`ninja verify`, `ninja plausibility`, `ninja reloc`, `ninja literals`, `ninja defuse`, `ninja lint`, `ninja protos`, `ninja returns` and
`ninja test` run the same checks; see [building.md](building.md) for every target and for checksum
troubleshooting.

## The readability ratchet

Matching bytes is half of the goal; the other half is that the source reads like source, because a mod API is going to be built on it.
`python tools/readability.py` measures how far the first-party tree is from that (every category has an exact definition in the tool's
docstring; the numbers, the per-module tables and the 50 worst source units are in [readability.md](readability.md), generated by
`python tools/readability.py --write-docs`), and `ninja readability` (`--gate`) fails when any count rises above
`config/readability_baseline.json`, per category in total and per module directory (a move between two units of one directory passes;
a unit that gets worse while its directory does not is only a warning). The rules:

- A change that touches code leaves every count where it was or lower. A new function is named for what it does (no `FUN_`/`func_`, no
  `<module><address>`), its parameters and locals have real names, it uses an enumerator or a macro for an id, a state or a flag that
  already has one, its fields are named, and a function of 25 lines or more says in a comment what it is for.
- `python tools/readability.py --update` ratchets the baseline down after a lane lowered a count (never up: it refuses when a count is
  higher); `--list CATEGORY [--unit FILE]` lists the sites of one category; `--unit FILE` prints one unit's counts; `--adopt CATEGORY` enters a category
  that did not exist when the baseline was written at its current counts (refused for a category the baseline has).
- Provenance counts (`prov_*`) come from `config/name_sources.txt` and `config/name_reviewed.txt` (`name addr verdict confidence lane`): a
  review lane appends its verdicts, and an `upstream-map` name leaves the unreviewed count when the ledger says `right`; a name judged
  `wrong` or `partly` is counted until it is renamed.
- A **provisional** name (a reviewed MEDIUM function name applied for readability: class `provisional`, a `// Provisional name:` tag above the
  function's marker, `provisional medium <lane>` in the ledger; [naming.md](naming.md#provisional-names)) is a real name and no longer a
  placeholder: it counts in `fn_provisional`, not in `fn_placeholder`. `fn_placeholder` may only fall; **`fn_provisional` may rise only by converting
  placeholders** (never above its baseline plus the placeholders that left `fn_placeholder` in the same total, directory or unit) and falls when a
  later lane promotes a name to HIGH (`python tools/provisional.py promote`). After a baseline conflict, `--update` on the merged tree still gives
  the right `fn_provisional`. The same class exists for **data objects** (registry class `provisional`, ledger row, a tag line directly
  above one declaration; counted in `data_provisional`, converting `data_placeholder` / `data_addr_named`) and **struct fields** (a line in
  `config/field_sources.txt` and a trailing `// Provisional name:` comment on every copy of the declaration; counted in `field_provisional`,
  converting `field_unk_touched` / `field_unk_untouched` / `field_pad_touched`); the three provisional counts follow the rule above, and
  `python tools/provisional.py promote` / `promote-field` settles one. Apply them with `tools/rename_data.py`, `tools/rename.py` and
  `tools/rename_fields.py` (never by hand: the gate checks that the registry line, the ledger row and the tag agree). An `unk_` field that no code
  reads is not named at all: it becomes `pad_XXXX` (a layout gap), `raw_XXXX` (the raw view of a union slot whose typed views are named) or `unusedXXXX` (only written, with a comment naming the writer, or only copied with its struct), XXXX being its
  hex byte offset (two or more digits, no forced four); that is resolved (it leaves `field_unk_untouched` / `field_unk_touched`, which only fall, and is counted in the
  informational `field_pad_untouched` / `field_unused_untouched`), never provisional; only a `pad_` / `unused` member that some code READS is flagged (`field_pad_touched`, `field_unused_touched`)
  ([naming.md](naming.md#fields-nothing-reads-pad_xxxx-and-unusedxxxx-resolved-not-provisional)).
- The libclang version is pinned (`libclang==18.1.1`): the counts are identical on Windows and on the Linux CI container (measured).
- The baseline has one line per category, directory and unit so that lanes lowering different counts merge cleanly; after a conflict in it take
  either side and run `python tools/readability.py --update` on the merged tree (the baseline is only ever lowered to what the source says).

## The loop for one function

1. **Pick a function.** A `func_XXXXXXXX` in `asm/` or a marked body in `src/`. `XXXXXXXX` is
   the retail address.
2. **Write the C** in the right `src/` unit and its prototype in the matching `include/`
   header. Search first (`git ls-files`, then grep for the address) — a new file for an
   existing subsystem causes duplicate definitions.
3. **Add the marker**, exactly one per function, immediately above the definition, with no
   intervening comment, and `NONMATCHING` on the same line while the bytes still differ:

   ```c
   // FUN_XXXXXXXX
   ReturnType functionName(...)
   {
   }
   ```

   With no useful C draft, put `INCLUDE_ASM("path/to/unit", functionName);` immediately after the
   `NONMATCHING` marker. Keep a readable non-matching C attempt, with a measured `// Residual:`
   note, under `#ifdef NON_MATCHING` with `INCLUDE_ASM` in the `#else` branch. The linked image
   takes retail bytes in either case (`tools/build.py`). See [linking.md](linking.md) for the
   format, how to regenerate a draft, and how to read `python tools/link_report.py`.
4. **Compare** with `python tools/fndiff.py src/path/file.c functionName`; `differing words
   (reloc-masked): 0` in the body means the body agrees.
5. **Close it** with `python tools/verify.py src/path/file.c` reporting `MATCH` for that
   function, then run the other gates.

Never edit a function that already reports `MATCH` except to make it *more* plausible without
changing a byte.

## Recovering a near-miss

[recovery_playbook.md](recovery_playbook.md) is the loop, indexed by the instruction symptom.
Two tools shorten it:

- `python tools/diagnose.py FILE FUNC` classifies the residual and suggests a starter probe spec.
- `python tools/probe_subs.py FILE ADDR --pragmas` scores every scoped `opt_*` knob against
  retail and names the exact winner; `--apply WINNER` lands it as a `#pragma push`/knob/`pop`
  bracket with a `measured:` comment and drops the tag and residual.

A scoped pragma is a legitimate answer only when a measurement shows it is the unit's real
shape — see sections V and VI of [matching-levers.md](matching-levers.md) for what has been
falsified and what a pragma can and cannot fix.

## Linking and translation units

Not every file links as C, and one retail "unit" is not always one source file:

- [linking.md](linking.md) — the model: when a unit links as a real C object with its own
  `.rodata`/`.data`/`.sdata`/`.bss`, what blocks it, and how `NONMATCHING` bodies stay on the
  assembly fallback.
- [tu_split.md](tu_split.md) — how to prove where a translation unit's boundaries and parts are (pooled
  literals, file-name strings, `tools/tu_pools.py`), and why one unit can carry more than one
  prototype for the same callee.
- The per-range prototype evidence: [h_camp and mt_evt](tu_census.md#appendix-a-h_campc-unit-shape-and-per-callee-prototypes)
  in the census appendices, plus [mdlEffect](mdlEffect_tu_boundary_evidence.md) and
  [y_misc](y_misc_tu_boundary_evidence.md).

## Code style

Use the project types, macros and naming conventions of the surrounding file. Remove casts and
`goto`s that a decompiler introduced whenever ordinary C expresses the same behaviour.
`docs/prefixes.md` lists the naming conventions. Retail assembly settles signedness and width:

- `lb`/`lh` are signed loads, `lbu`/`lhu` unsigned; `div`/`slt` signed, `divu`/`sltu` unsigned.
- `bgez`, `bltz`, `blez` expose signed branches.
- `dsll32` followed by `dsra32` is an `s16` sign extension.

Per-unit compilers and flags belong in `config/compilers.txt` and `config/cflags.txt`, each
with an evidence comment — never in a stray `#pragma` at file scope without a measurement.

Name the values the game passes around: a skill, persona, item, enemy, element, status bit, battle or camera state, calendar slot,
field id or AI condition is written with its enumerator (`datCalcHasSkill(unit, SKILL_FIRE_BOOST)`, `unit->genus == UNIT_GENUS_EC`,
`datCalcChkBadStatus(unit, UNIT_BADSTATUS_DOWN)`), not as a literal. The enums live in `include/GameIds/` (generated from the retail name
tables by `tools/gen_game_ids.py`; [naming.md](naming.md#game-ids-the-enums-of-includegameids)) and next to the structs that hold them. A
replacement is by value, so it cannot change a match; `python tools/enum_sites.py` finds and rewrites the literals of a site class, and a
value with no real name (a placeholder row, `0` meaning "none") stays a number.

## Permuter and m2c

```sh
python tools/permute.py src/path/file.c functionName --time 60      # source mutation
python tools/permute_ast.py src/Battle/btlMain.c btlMainUpdateStateLose --time 120
python tools/m2c_decompile.py src/Battle/btlVoice.c func_002e3d50   # first-pass draft
python tools/m2c_decompile.py - func_002e3d50                         # same, without the C context
python tools/fn_splice.py score src/Battle/btlVoice.c FUN_002E3D50 func_002e3d50 cands/   # whole-definition candidates
```

`m2c_decompile.py` reads the jump tables of a `switch` out of the retail executable and labels the case
targets, so functions that print `jr` with "jump table is not provided" decompile; pass `-` (or
`--no-context`) for units whose headers m2c's parser rejects. `fn_splice.py put|score` replaces a function
from its `// FUN_XXXXXXXX` marker to its closing brace (an `INCLUDE_ASM` stub counts as one statement), which
is the way to try a changed signature or declaration order; `score` prints fnalign's edit-instruction count
per candidate and restores the file.

Treat both as evidence, not finished source: a permuter hit is a hint to reduce to the smallest
change a person would write, and an m2c draft needs real names, project types and hand-written
control flow. Only `tools/verify.py` establishes a match.

## Submitting

Keep changes small and coherent, one function or one family per change. Report a function as
matched only when `tools/verify.py` says `MATCH` for it, and say which gates you ran. Never
commit local-only or copyrighted files: `tools/verify_config.local.json`, `image.bin`,
`SLUS_216.21`, `build/`. AGENTS.md holds the extra rules for automated contributors.

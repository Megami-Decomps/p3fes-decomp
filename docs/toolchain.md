# Toolchain

A matching decompilation reconstructs readable C that reproduces the original
machine code byte for byte when compiled with the original compiler and flags.
The recovered source describes the implementation; it is not the original
source text.

The retail executable is a **mixed-toolchain build**: one compiler per
translation unit, identified from the binary, not guessed.

| Code | Toolchain |
|---|---|
| Atlus game and engine code | MWCCPS2 3.0.1 b210 (060308), `-O2 -Iinclude` (the default) |
| RenderWare Graphics 3.7 library (`src/rw/b119/**`) | MWCCPS2 3.0.1 b119 (040914), `-O4,p -inline auto -DRWBUILDNUMBER=55` (evidence below). Its functions are `INCLUDE_ASM` (retail's bytes) pending a clean-room decompilation from the binary: [vendor-code.md](vendor-code.md) |
| CRI ADX / Sofdec middleware (`src/cri/**`) | ee-gcc 2.96 (`2.96-ee-001003-1`), `-O2 -G0`, assembled by GNU as (R5900, EABI64) |
| Sony SDK libraries, libc | prebuilt archives, identified by signature matching |
| `.vutext` | VU1 microcode, kept as binary |

Evidence (measured on this repository's retail image, `image.bin`):

- **CRI is not Metrowerks code.** In the CRI/ADX span `0x530000-0x5a0000`, 1733
  of 3408 functions save callee-saved `$s` registers with `sd`, and **none**
  with `sq`. MWCCPS2 emits `sq` for every one of its saves at every
  optimisation level in every build tried, and in the game's own code (`0x100000-0x2e0000`)
  2679 functions use `sq` against 4 that use `sd`. ee-gcc 2.96 emits `sd`
  (e.g. `ACSSBADX_CreateHndl` at `0x5321a8` opens `sd $s0,($sp); sd $s1,8($sp);
  sd $ra,0x10($sp)`, byte-exact under `-O2 -G0`).
- **ee-gcc 2.96 specifically.** The same pin as Persona 4's: 2.95.3 emits `sq`
  for callee-saved registers and 3.2 colours a scratch base `$t7` where retail
  has `$v0`. Persona 4's CRI units are byte-exact under 2.96 and are twins of
  the P3 functions below (the address-masked bytes are equal).
- **`move` is encoded `daddu`.** GNU `as` expands the `move` macro to `or`; the
  shim (`tools/eegcc_shim.py`) rewrites it to `daddu rd,rs,$0` before assembling.
- **RenderWare is a different MWCCPS2 build.** `movz`/`movn` conditional moves
  occur in 23 functions of the RW span (`0x45e000-0x4c0000`) and in none of the
  7,000-odd functions of the game code. b210 never emits them at any option; the
  2003-2005 builds (b74, b119, b151) emit them from a plain ternary.
- **b119 flags.** `-O4,p`: a plain `while` stays top-tested only from `-O3` up and
  `,p` adds the alignment `nop` after a filled back-edge delay slot; `-inline
  auto` reproduces inlined same-unit callees; `-DRWBUILDNUMBER=55` is the build
  number written into every chunk header (`addiu $t0, 0x37` before
  `_rwStreamWriteVersionedChunkHeader`). These are Persona 4's measured values
  (its `config/version_flags.txt`). No unit here is built with b119 while the library functions are
  `INCLUDE_ASM`; the values are kept for the clean-room decompilation.
- **Twins.** A P3 function is a *twin* of a P4 function when their bytes are equal
  after masking J/JAL targets, LUI immediates, GP-relative immediates and the
  low halves paired with a LUI. Persona 4 matched its twins with the vendor's own
  compilers, so a P4 body is a worked solution for the P3 window.

The assembler matters too: modern GNU as encodes `move` differently and expands
some word arithmetic, so the gcc output is normalised before assembling (see the
shim's docstring).

## How units get a non-default compiler

Two plain-text tables in `config/` name the exceptions, one line per unit, each
with an **evidence comment** (a line without one is rejected):

```text
config/compilers.txt   <unit path>  <compiler id>  # evidence     (default: mwcc-b210)
config/cflags.txt      <unit path>  <flags>        # evidence     (default: -O2 -Iinclude)
```

A unit path is repo-relative with forward slashes (`src/cri/re4/adx_bsc.c`). An
entry ending in `/` covers every unit below that directory (`src/cri/libadxe/`),
an exact entry beats a directory entry, and flags from every matching entry are
added. A unit in neither table compiles exactly as before.

| Compiler id | Binary | Used for |
|---|---|---|
| `mwcc-b210` | `mwcc` (`P3_MWCC`) | default |
| `mwcc-b119` | `compilers["mwcc-b119"]` / `P3_CC_MWCC_B119` | no unit at present: the RenderWare library functions are `INCLUDE_ASM`; the id is kept for their clean-room decompilation |
| `ee-gcc2.96` | `compilers["ee-gcc2.96"]` / `P3_CC_EE_GCC2_96` (the root holding `bin/` and `lib/`) | CRI |

The id -> binary mapping lives in one place, `tools/toolchain.py`, and the
binaries in the machine-local `tools/verify_config.local.json` (gitignored):

```json
{
  "mwcc": "<path>/mwcps2-3.0.1b210-060308/mwccps2.exe",
  "retail_elf": "<path>/SLUS_216.21",
  "compilers": {
    "ee-gcc2.96": "<path>/ee-gcc-2.96"
  }
}
```

A unit that names a compiler with no configured binary is never compiled with b210 (that would
score its functions against the wrong compiler): `tools/toolchain.py` raises `CompilerNotConfigured`
when asked to compile it, and `tools/verify.py` reports its functions `SKIPPED` (not a failure, never a
match). `python tools/verify.py --skip-nondefault-units` leaves such units out of the report
instead. Neither extra compiler is distributed with or linked from this repository (the toolchain table in [ci-byte-match.md](ci-byte-match.md) names the public release the CI
draft downloads its pinned copies from), and the default
`ninja` build does not need them: only mwcc units link as C (see
[Building](building.md#gates-on-a-clone-without-the-extra-compilers)); only verifying and auditing the CRI
units does.

* **b119** (unused at present) needs the FLEXlm DLLs next to it on Windows (copy `LMGR326B.DLL` and
  `LMGR8C.DLL` from the b210 install).
* **ee-gcc 2.96** is a 32-bit Linux binary. On Windows it runs in WSL (Debian by
  default, `P3_WSL_DISTRO`); `tools/eegcc_shim.py` stages the toolchain and the
  headers inside the WSL filesystem, because cc1 cannot read across `/mnt/c`.
  GNU `mipsel-linux-gnu-as`/`objcopy` come from `tools/asm.py`.

### Flag semantics

Tokens in `cflags.txt` are appended to the unit's defaults, except an
`-O<n>[,p]` token, which **replaces** the default `-O2` (`-O2,p` makes a speed
unit, `-O4,p` is the RenderWare level). ee-gcc units get no implicit
`-Iinclude`: vendor code must not see the game's own `include/Utils.h` or
`include/type.h`, whose names collide with the vendor's, so every header root is
listed (`-Iinclude/cri/p4` carries Persona 4's top-level `include/`). Only
`-I -D -U -f -O` reach cc1; the shim pins `-O2 -G0 -ffunction-sections`.

### Compiler flags need evidence

An entry goes into `cflags.txt` or `compilers.txt` only with evidence: a retail
signature (`sd` saves for ee-gcc, `movz` for b119, the alignment `nop` for `,p`)
or the measured configuration of the Persona 4 twin, named in the comment. One
function that matches under some option is not evidence; a contiguous run of
functions in one unit that needs it is.

### What `verify`, `fndiff`, `permute` and `build` do

`tools/toolchain.py::compile_unit` is the single compile entry point.
`tools/verify.py`, `tools/fndiff.py`, `tools/permute.py` and every census tool that
calls `verify.compile_object` use it, so a unit is compiled the same way
everywhere. `tools/permute_ast.py` supports mwcc units only. `tools/build.py` keeps
units with a non-default compiler **out of the link-eligible set**: they are
verified per function, but their address ranges stay on the retail-assembly
baseline, so the link is unaffected. (`-O2,p` units are still b210 and stay
eligible; their flags reach the cc edge and the link object like any other unit's.)

Check the tables with `python tools/toolchain.py --check`; print one unit's
resolution with `python tools/toolchain.py src/cri/re4/adx_bsc.c`.

### Diagnosing a near miss (`tools/diagnose.py`)

```bash
python tools/diagnose.py src/Graphics/Effect/effMisc.c effMiscRotateXVU
python tools/diagnose.py FILE 0xADDRESS --spec build/starter.json
python tools/probe_subs.py FILE 0xADDRESS --spec build/starter.json
```

`diagnose.py` uses the same object/retail comparison as `fndiff.py` and the
R5900 decoder/alignment from `fnalign.py`. It reports likely symptoms with
example instructions and matching-lever references on stderr. It writes JSON
on stdout, or into `--spec` without changing the source. A guard around the C
body is fine: the analysis compiler (and the link) defines `NON_MATCHING` and suggestions do
not touch an `INCLUDE_ASM` fallback.

Read and edit the spec before probing. It suggests only edits for which it can
find literal anchors and plausible C declarations (for example, declaration
order, same-type element addresses, staged named fields, or simple switch
cases). It does not know register-to-local ownership, pointer aliasing, the
proven prototype of an external function, or which reordered load is safe.
Symptoms with no trustworthy concrete edit are reported as diagnostics, and
an empty `{}` means write your own spec rather than running `probe_subs` on it.
Use [the recovery playbook](recovery_playbook.md) to go from a symptom to a
hypothesis. `verify.py` remains the acceptance check.

### Probing variant groups (`tools/probe_subs.py`)

Near-miss demotions are usually one plausible spelling away from matching. The
GPT trial workers recovered 52 of 67 by batch-testing variants instead of
hand-trying them; `tools/probe_subs.py` is that method as a shared CLI. It scores
named substitution groups through `tools/lever_lib.py` (one compile per
candidate, `verify.py`'s own comparison, an instruction-aligned edit count) and
writes the exact winners.

A spec maps **group -> variant -> edits**. An edit is `[old, new]` (in the
function definition) or `{"file": [old, new]}` (in the whole unit, for a callee
prototype or a global's declaration). `[old, new]` on its own is shorthand for a
one-edit variant. Within a variant the edits run in order and an `old` that does
not occur is reported per candidate, never skipped:

```json
{
  "spelling": {
    "slot":   [["work->values[i] = src[i];",
                "s32* value = &work->values[i];\n*value = src[i];"]],
    "direct": [["work->values[i] = src[i];", "work->values[i] = *src;"]]
  },
  "prototype": {
    "real_callee": [{"file": ["void gcResGetPersonaCardRaster(u8* p);",
                              "void gcResGetPersonaCardRaster(Panel* panel);"]}]
  }
}
```

```bash
python tools/probe_subs.py src/Scene/mt_sceneFunc.c 003bbd40 --spec spec.json
python tools/probe_subs.py FILE FUNC --spec spec.json --group spelling --group prototype
python tools/probe_subs.py FILE FUNC --spec spec.json --product --cap 200 --jobs 4 --batch 8
python tools/probe_subs.py FILE FUNC --spec spec.py        # a module exposing GROUPS
python tools/probe_subs.py FILE FUNC --pragmas             # diagnostic scoped opt_* sweep
python tools/probe_subs.py FILE FUNC --asm-operands        # asm operand shapes
```

* Groups are tried independently on top of the file as it stands; `--product`
  takes one variant per selected group and tries the combinations, capped by
  `--cap`. A spec written as a Python module is the same mapping under `GROUPS`.
* Candidates that only edit the function body go through
  `lever_lib.score_candidates`, so `--batch` works; a candidate with a file-wide
  edit is compiled on its own (the batched copies share one unit).
* The table's `current` row is the file as it stands. Exact winners are written to
  `--out` (default `build/probe_wins/`) as `<addr>_<name>.c`: the whole unit with
  that variant applied, so `diff` against the tracked file shows every edit,
  including the file-wide ones.
* The tool prints the `nd` table and reports exact candidates, but only
  `python tools/verify.py FILE` reporting `MATCH` accepts a function. Land the
  winner, then delete the demotion marker and the grandfathered line.
* A variant that scores well by adding a dummy local, `volatile`, an identity cast
  or a self-assignment is BANNED however low its `nd` (section L of
  `docs/matching-levers.md`, and the "Before you demote" list at its top).
* `--apply WINNER` writes that exact candidate back into the unit instead of only into
  `build/probe_wins/`: a substitution winner is written whole-file, a pragma winner is
  wrapped in place as `/* measured: default nd X -> nd 0 with <knob>. */`, `#pragma push`,
  the knob and a closing `#pragma pop` + `#pragma <knob> reset`, and its `NONMATCHING` tag
  and `Residual:` comments are dropped (`--keep-marker` leaves them for a diagnostic run).
  If the function already sits inside a `#pragma push … pop` bracket (a previous win),
  the knob joins that bracket after the ones already there, the `measured:` comment is
  extended with `+ <knob>` and the new `#pragma <knob> reset` joins the existing resets —
  a second push/pop pair would leave the unit unbalanced.
  The write is byte-faithful — latin-1 and no newline translation, so a CRLF unit stays
  CRLF — and it refuses a candidate that is not exact. Confirm with `tools/verify.py`
  and `tools/plausibility_audit.py --gate` afterwards.
* `--asm-operands` derives variants for every `__asm__` statement in the body:
  `asm<n>_clobber_normal` / `_clobber_early` (drop or add the `&` early-clobber
  marker on the outputs), `asm<n>_reuse<k>` (write a later output over the first
  same-class output), `asm<n>_stage<k>` (hoist a compound input such as `&x` or a
  global into a typed local, `void *` for an address) and `asm<i>_<j>_shared` (two
  consecutive single-output statements share one scratch, only when the second
  output is dead afterwards). The asm templates themselves are never edited. A
  winning shape still has to pass section L: no register bindings, no dummy
  locals.
* `--pragmas` wraps the current body in `#pragma push` / one scoped `opt_*` knob /
  `#pragma pop` and reports each; it is a diagnostic (what would change), so it
  writes no winners on its own. A knob that wins needs a `measured:` comment with
  the nd it improved.

## Porting twins from Persona 4

`tools/port_p4.py` automates the port (the method of dds-decomp's
`shared_funcs.py port --greedy`): for every P3 function that is not `MATCH` and
whose twin in the Persona 4 checkout is matched C, it lifts the P4 function and the
declarations it needs, retargets every retail symbol to the paired P3 address
through the relocations of that pair, compiles the unit with its own toolchain,
and keeps only functions `tools/verify.py` reports `MATCH`.

```sh
export P4_ROOT=<Persona4 checkout>                  # read only
python tools/verify.py --json build/before.json     # statuses to pick candidates from
python tools/port_p4.py --p3-report build/before.json --src src/cri/cri_adx.c \
    --family gcc --register --vendor-headers          # CRI units, ee-gcc 2.96
python tools/verify.py src/cri/re4/adx_bsc.c        # the claim is verify's, not the tool's
python tools/verify.py --json build/after.json      # zero-regression check
python tools/port_p4.py --prune-headers             # drop vendored headers nothing reaches
```

* `--family gcc|b119|default|any` picks which P4 twins to take: units P4 builds with
  ee-gcc, with b119, or with b210 (`default`, where P4's speed units become `-O2,p`
  units); `--range LO-HI` and `--limit N` bound a batch. Do not land `--family b119` output: it lifts P4's
  RenderWare sources, which are in the vendor's own source style ([vendor-code.md](vendor-code.md)); the
  RenderWare library functions stay `INCLUDE_ASM` until a clean-room decompilation.
* The P3 unit mirrors the P4 source path (`src/cri/re4/adx_bsc.c` stays, P4's
  `src/renderware/core/baframe.c` becomes `src/rw/b119/core/baframe.c`: RenderWare lives
  under `src/rw`); P4's `promoted` and `middleware` units land in `src/cri/p4/`,
  `src/rw/b119/promoted/` or `src/rw/p4/` by toolchain. `--unit PATH` puts everything in
  one file.
* `--register` appends the unit's `compilers.txt` / `cflags.txt` entries
  (a directory entry when every P4 unit of that directory shares a toolchain),
  copying P4's flags; `--vendor-headers` copies the include closure the unit
  reaches from the P4 checkout; `--dry-run` verifies and leaves the tree alone.
* Each kept function's old body in the source it came from is replaced by a
  prototype, so every retail address keeps exactly one marker. Re-running is
  idempotent: a unit is re-derived whole from the P4 twins of its markers plus the
  new candidates, and falls back to adding new functions one at a time if an
  existing one would flip.
* Retargeting: callees through `jal`/`j` references, data through `hi_lo` and
  `gp_relative` ones (`tools/map_shared_p3.py`'s decoder); a placeholder symbol that
  cannot be resolved skips the function. P4's `volatile` and `register` qualifiers are
  dropped (verify decides whether the plain form matches); bodies with `asm`, `.word`
  or register bindings, and bodies under `#if`, are skipped. gcc 2.96 never inlines
  a function not declared `inline`, so callees become prototypes; a function that
  fails that way is retried with its callees' definitions in the unit, as P4's
  source has them.
* Plausibility screen. A body is refused (the function stays `NONMATCHING`) unless it is
  plausible source in the dds-decomp sense: no raw-offset access (`*(T *)((u8 *)p + 0x18)`,
  `*(T *)(p + 0xe8)`, the address of a global as `(u8 *)&gObj + 0x12a`), no steering cast (a
  pointer cast straight onto a cast through `u8`/`char`/`void`, `*(float **)(u8 *)gX`, which only
  hides the object's declared type: declare the object with its real type instead), no byte cursors, no `#pragma alias`/typed aliases, no Ghidra or m2c
  machine names (`iVar1`, `param_2`, `arg0`, `temp_3`), no `goto`, and no multi-byte
  scalar pointer indexed by a non-zero constant (a structure read through a flat word
  array). `tools/plausibility_audit.py`'s patterns are used first; the screen adds the
  `((u8 *)(p) + 0x7C)` spelling and m2c names, which the audit misses.
* `tools/c_items.py` is the (comment/string aware) top-level item scanner behind
  it; it is deliberately not a C parser.

Skipped or dropped functions stay `NONMATCHING` where they were.

### Pilot results (P4 `363eab8a`)

| Family | Candidates | Matched-C twin and plausible | `verify.py` MATCH | Units |
|---|---|---|---|---|
| CRI, ee-gcc 2.96 (`src/cri/cri_adx.c`) | 2690 | 814 (first pass) | **768**, then **851** after the repairs below | 150 (`src/cri/{libadxe,re4,p4}`) |
| RenderWare, mwcc b119 (`src/rw/*.c`) | 1436 | 200 | **157**, since replaced by `INCLUDE_ASM` ([vendor-code.md](vendor-code.md)) | 40 (`src/rw/b119/**`) |
| RenderWare, b210 `-O2,p` / default | 1436 | 18 | **9** | 11 (`src/rw/p4/*`) |

Full verify: MATCH 8233 -> 9167, no function lost. Not landed: 1786 CRI functions and
1019 RW functions have no matched-C twin in P4 yet; 130 RW twins live in P4 b210 units
(P4 promoted code, mostly m2c-shaped); 59 RW twins sit under `#if` groups; about 200 more
were refused by the plausibility screen (raw offsets, flat word arrays, m2c names; most of
them P4 promoted code); 46 CRI, 43 b119 and 9 b210 lifted bodies did not verify (compile
errors from missing context, or a delay slot / prologue difference).

### Repairs for twins that did not verify first time

The first CRI pass left 46 lifted twins unverified and refused about 73 for plausibility. A
second pass (`port_p4.py`) recovered 83 of them; CRI now stands at 851 verified functions
(+82 in the full verify). What fixed them, so the next family starts with all of it:

* **Assembler.** gcc's `break 7` is encoded `break 0,7` by Sony's assembler (GNU as puts the
  code in the first field); the shim rewrites it. Every division-checked function was failing.
* **Declarations carry their types.** An `extern T x;` whose `T` is a P4-file typedef, a
  prototype's parameter types, and a file's own struct definitions (context mode) come with
  the function; an exact `hi_lo` reference names a data symbol outright.
* **Constants.** A twin that differs only by a constant (Sofdec/ADX error codes differ between
  the games) gets the literal rewritten and re-verified; struct offsets are never patched.
* **Recovered structs.** Raw-offset bodies (`*(T *)((Uint8 *)p + 0x48)`, `Uint32 *p; p[3]`)
  get one struct per parameter name (`pad_NN` / `field_NN` with offset comments); a small
  constant-indexed `Sint16 *p` becomes the array parameter `Sint16 p[2]`. A body outside
  those forms (vtable calls, indexed record arrays) stays refused.
* **Whole-unit mode.** ee-gcc's output for a function depends on what the unit compiled
  before it, so a function that fails alone can match inside the whole P4 file (markers only
  on the ports; the rest is context under P4 names). Context is stripped of
  `volatile`/`register`; a port that needs them stays NONMATCHING (`SVM_Init`,
  `SVM_Finish`, the four `cri_srd_control` wrappers).
* **False twins.** `normalize_mips` also masks a load/store offset when its base register was
  recently the target of a `lui` (e.g. `$a0` reused after an error-string load), so two
  getters of *different* fields pair up: `func_00549568` (`lh 0x40($a0)`) is not P4's
  `adxt->outbal` (`lh 0x46`). Twins whose only difference is such an offset are unfixable
  and are left alone (about a dozen in `adx_tlk.c`, `lsc.c`).

### Call targets are part of acceptance

`verify.py` masks relocation fields, so a MATCH can still call the wrong function. Every
port therefore also passes `tools/reloc_audit.py` (all parties, not just first-party) before
it is kept, inside `Settler._fixpoint`:

* a `jal` whose symbol resolves to an address other than retail's target is **re-pointed**:
  the call (in this body only, in call position) names the P3 function at retail's target,
  and that function is declared with the prototype of the one it replaces (from the port's
  own declarations or the headers the unit reaches). Nothing is aliased. The name is the
  marker/symbol name there unless the audit would resolve that name to a different address
  (P3's C reuses `RwMatrixMultiply` for 0x4c2200; retail calls 0x4c2f30), else `func_<addr>`.
* a symbol the audit cannot place (a library API name P3 has no function of) is checked for
  consistency instead: one name reaching several retail targets (P4's `__svfscanf_r` for 95
  wrapper callees, `SJCRS_Lock` for eight copies) is wrong at all but at most one site, so
  each is re-pointed the same way. Section-relative calls to a function of the same unit have
  no name and are not checked.
* P4 names are adopted for a retargeted callee only if P3 does not already bind them to another
  address; identical twins whose alias macros (`#define _rwFoo func_X`) disagree get their
  target spelled out per body.
* a port that cannot be re-pointed (no declaration to copy) is dropped, and a unit whose
  existing functions cannot all be re-derived is left untouched: their old bodies are gone.

`python tools/reloc_audit.py --report <full verify json> --gate` exits 1 on any finding and is the
check for the whole tree.

### Data symbols are part of acceptance

The same masking hides which object a `%hi`/`%lo` or gp-relative access names, so `verify.py`
itself (not a separate audit) demotes a MATCH to `WRONG_SYMBOL` when a relocation cannot encode
retail's immediate from symbol address + addend. A ported body is therefore never kept with a
P4 address leaking in as a P3 name (`D_0078e8b4` for the object at `0x7ce8b4`).
`python tools/fix_data_symbols.py --report <full verify json> [--write]` repairs the mechanical
cases: an address-named symbol (`D_`/`DAT_`/`PTR_LAB_`/`xGp`, `_abs` kept) with one consistent
wrong delta is renamed to the object at retail's address, simultaneously, so a permutation of
names cannot chain, and every file it touches is re-verified and reverted if any function stops
matching. What it leaves for hand work is a symbol used both rightly and wrongly in one
function, a named global (`gGlobalWork`, `gPcs`) whose member or index is wrong rather than the
object, a use hidden in a macro, or a type that cannot be reconciled.

### Blockers and caveats

* ee-gcc 2.96 output can depend on the C library it runs against and on include
  path strings (P4 found a delay slot that depends on them). The shim reproduces
  P4's staging; a different WSL image may flip a function.
* b119's prologue scheduling is unit-state dependent (measured on the P4 twins, and relevant to the
  clean-room decompilation of the RenderWare library): the same body can match in a
  whole unit and not in a fresh one. Whole-unit ports are more reliable than
  carving single functions.
* ee-gcc units are never link-eligible yet: their retail assembly stays
  in the image until they can be placed (data placement, gcc object sections).

## Cleaning grandfathered functions from their twins

`config/plausibility_grandfathered.txt` lists first-party functions that were MATCH
before the plausibility rule (`tools/plausibility_audit.py`) came in and whose source is
decompiler output. When such a function has a **matched-C twin in the Persona 4
checkout** (same retail bytes once addresses are masked, the same MWCCPS2 b210), the
twin's C is normally plain typed source that compiles to the same bytes.
`tools/twin_cleanup.py` swaps the body in place:

```sh
export P4_ROOT=<Persona4 checkout>                       # read only
python tools/twin_cleanup.py --src src/Graphics/primitive.c --dry-run -v
python tools/twin_cleanup.py --all --twins build/grandfathered_twins.json --passes 2 --commit \
    --report build/twin_cleanup.json --minimal-in 'y_misc.c' --minimal-in 'fclShop*.c'
python -m unittest discover -s tests -p "test_twin_cleanup.py"
```

Per file the tool

1. pairs each grandfathered function with its P4 twin and lifts the twin and the
   declarations its file defines with `port_p4`'s `Pairing` / `Lifter` / `c_items`; every
   retail symbol is retargeted through the *relocations of that pair* (callees by
   `jal`/`j`, data by `hi_lo`/`gp_relative`). Callees and data the twin names but its own
   file does not declare are re-pointed the same way (P4 headers and other P4 units are
   indexed line by line) and their P4 declarations come along. A twin whose body has
   `.word`/`INCLUDE_ASM`, asm that names a hard register (`$2`, `$sp`), a plausibility
   issue (`port_p4.plausibility_issues`) or an `#if` dependency is skipped;
2. brings in what the unit lacks. Struct/typedef layouts are probed against the unit with
   `sizeof` (an unknown typedef name whose struct tag the unit knows becomes a
   `typedef struct Tag Name;`) and the rest go to a generated
   `include/<dir>/<Unit>TwinTypes.h`, included after the unit's last `#include`. A callee
   prototype replaces the unit's own one-line declaration of that function (callers that
   are themselves grandfathered or not MATCH get their arguments cast to the new parameter
   types and the result cast back to the old return type, the conversions the compiler made
   implicitly) or is added when the unit has none. Where the unit's definition has to stay
   (a callee that is not a twin, or a declaration whose replacement broke an untouched
   caller) the twin's own calls are cast to the unit's prototype instead;
3. replaces the body (marker through closing brace; the old function's own
   `#pragma push`/`pop` pair goes with it, the twin's pragma runs are not copied because
   they hold its neighbours' toggles), gives a `FUN_xxxxxxxx`/`func_xxxxxxxx` name the P4
   name when nothing else in the tree uses it (one name per P4 function: several P3
   functions can share one twin), and rewrites the function's prototype;
4. compiles and verifies the whole unit with its toolchain and drops ports until the set is
   stable. A port stays only if

   * `tools/verify.py` still reports the function `MATCH`;
   * no other function of the file changed status. A regression caused by a replaced
     declaration bans that replacement first (the unit's own declaration stays) before any
     port is dropped for it;
   * `tools/reloc_audit.py` finds no wrong call target. A twin can name two callees the
     other way round from P3 (`mdlEffectStoreQuadA`/`B`): the `jal` is re-pointed to the
     symbol at the retail target and re-checked, otherwise the port goes;
   * `tools/plausibility_audit.py` finds nothing in the body (raw offsets, flat cursors,
     aliases, Ghidra names, goto, volatile, register-naming asm);

   A compile error is attributed to the port whose function holds the line (or whose
   imported declaration is on it); a generated-header error bans the offending block;
5. deletes the grandfathered line of every kept port, and removes `NONMATCHING` from a
   neighbour that now matches when its body is clean.

Nothing is claimed by the tool: run `python tools/verify.py <file>` for the MATCH claim.
A dropped function keeps its old body and its line, so re-running is safe; `--passes N`
re-tries a file's leftovers while ports keep landing (a landed port fixes the prototype
its neighbours were refused over). `--commit` commits each file that kept ports;
`--minimal-in GLOB` is for files someone else is editing (no rename, no re-cast of other
functions); `--dump DIR` writes each round's assembled unit and compiler log; `--addr`,
`--range` and `--limit` narrow a run; SIGTERM or Ctrl-C restores the tree.

Types and declarations, in the order the tool resolves them:

* A type the unit lacks is probed with `sizeof` and imported from the twin's file or from P4's
  headers, dependencies first (a struct body names the typedefs of its members); a full definition
  always wins over a forward `typedef struct X X;`. A struct the unit declares but never defines is
  completed with the twin's body (`struct Tag { ... };`). `bool`, `true`, `false` and the like are
  never imported; object-like `#define` constants the twin uses and the unit lacks are imported.
* Declarations the ports need (callee prototypes, data externs, hoisted block-scope externs) go just
  above the first function, after the unit's own typedefs and prototypes, not after the last
  `#include`: they may name a file-local typedef (`typedef u8 bool;` in `btlEffect.c`).
* A callee declared only in a header the unit includes is the unit's prototype (the Battle headers were
  reconciled by hand): the twin's calls are cast to it instead of redeclaring it.
* `tools/c_layout.py` computes struct layouts from source text (natural alignment, 4-byte pointers,
  nested and anonymous members, macro and enum array bounds). It maps a P4 member the unit's struct lacks
  (`x->flags` where P3 spells it `unk_6a`) to the P3 member at the same offset and size, respelled on the
  failing line, and reuses a P3 type of equal layout (same size, every member by offset and size, at least
  half the names shared, unique) instead of importing a P4 type under a new name.
* When a compile error names no port and no declaration, the tool finds the first port whose prefix breaks
  the unit by bisection instead of dropping the file.

`tools/c_items.py` reads K&R definitions as one item.

A twin whose body reads raw offsets goes through `port_p4.structify_unit` (one recovered
struct per parameter name, fields `field_XX` at their offsets, one batch per P4 file) and is
refused if it stays raw; block-scope `extern` declarations in a twin's body are hoisted to file
scope (matching-levers L: a prototype that only the body sees can disagree with the unit's).
When a port misses by a constant only (`MISMATCH`, nd <= 12) the twin's literal belongs to the
other game: `port_p4.immediate_patch` (integers) and `float_patch` (a float built by `lui`) respell
the one literal that differs, and the next round re-verifies. A literal that occurs several times
in the source and maps to different retail constants is not patched.

The `addu` operand-order rule (matching-levers E.5) is not needed here: a twin's bytes already
carry retail's operand order and the P4 body produced it under the same compiler, and `structify`
emits only constant-offset members. The `MISMATCH` residuals measured on twin ports were float
literals, not `addu` order.

What it does not do yet: callees that are not twins keep their Ghidra signature (the
twin's call is cast instead), a twin that needs an `opt_*` pragma bracket fails verify and
stays, and a type P4 defines differently from P3 (field names, a `struct` the unit knows
only as `int`) stops the port at the compiler. The main refusal reasons are in the report
(`--report`): no matched-C twin, asm that names a hard register, plausibility issues in
the twin itself, compile errors against the unit's prototypes, and MISMATCH.

### Whole-file pass on a unit nobody else is editing (`btlEffect.c`)

Run without `--minimal-in` the tool also retypes what its twins need, and four helpers keep the
result readable and correct:

* **A callee that returns a pointer is retyped, not cast.** When a twin's prototype returns a pointer
  where the unit's returns an integer (`scrGetUserData`, `scrGetAiState` in P4: `u64` here), the
  unit's callers' locals take the pointer type (`cast_polish`-style retyping in
  `twin_cleanup.retype_assigned_locals`, used by `adapt_calls`) instead of every call getting a
  `(u64)`/`(BtlAction *)` pair that moves the code. A prototype that differs only in the pointee
  (`u8 *` against `BtlAction *`) is kept as the unit has it (`pointer_compatible`); the twin's calls
  take a pointer cast, which generates nothing. When the callee is shared with other units, put the
  real prototype in the header they include (`include/Battle/btlAction.h`) and delete the K&R
  `u64` copies; the other units' locals are retyped by a compile-and-fix loop.
* **Goto diamonds become `if`/`else`.** `if (c) goto L1; A goto L2; L1: B L2:` is rewritten by
  `c_items.structure_gotos` (condition flipped, a bare `{ }` that only held it dropped) before the
  plausibility screen, so a twin written with the compiler-friendly labels is no longer refused for
  `goto`. Where the original needed `#pragma opt_rebuildconditionals off`, the unit already carries it
  around the function.
* **A constant built by `lui` alone** (`lui $a3, 0x18` for `0x180000`) is repaired like the `lui`/`ori`
  pairs by `immediate_patch`.
* **Function pointers are audited.** `tools/reloc_audit.py --pointers` checks every `lui`/`addiu` pair
  that builds the address of a function (a callback, a table slot) against retail, with the symbols of
  `config/symbol_addrs.txt`; an undefined name no table can place is reported. The twin tool gates on
  it: a twin lifted from a P4 file names a predicate by the **P4** name, which exists nowhere in P3, and
  because `verify.py` masks relocations the body still matched (`btlCond_MYHANSYA` for four different
  predicates). A port that fails the check is re-pointed to the symbol retail names (`fix_swaps`); the
  prototype of the P4 name is dropped.
* `tools/cast_polish.py FILE --from-report REPORT` removes the casts a lifted body carries that change
  nothing (`(u32)0`, `(int)((int)x)`, `(T *)((s32)x)`, `(u32)flags` for a `u32 flags`, `(u8)x->unit->genus`)
  and gives a `u8 *x` parameter whose every use is `(S *)x` the type `S *`, updating the unit's prototype;
  each function is kept only if the unit still compiles and the function still reports `MATCH`.

A typed element-pointer spelling (`BtlAction **slot = &action->selection.entries[i];`) fixed the
`addu` operand order of `btlAICommandSelectCandidates` exactly as matching-levers E.5 predicts; a
function that needs the scaled index held across a call (`func_002bc2f0`) stays `NONMATCHING`.

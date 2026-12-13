# Linking C into the image

`ninja` ends with a checksum on `build/SLUS_216.21`. That checksum proves the linked image is
retail's, nothing more. This page is the model that decides which functions of the image come from
the repository's C, how that is counted, and what keeps a unit out.

**A unit links as one C object. A function in it is either its compiled C or retail's own bytes.**
The image stays identical because the retail bytes are retail's; the C is what is counted.

## The model in four lines

1. The unit is compiled exactly as `tools/verify.py` compiles it (`-DNON_MATCHING`), so any
   C we retain is visible to the compiler and a matched function compiles to the same bytes
   it has in the report.
2. Per marker: a `NONMATCHING` or `STUB` function's code is replaced by its **retail window**
   (its code and the padding up to the next function). So is a function the link checks fault
   (below, "demotion"). Every other function stays what the compiler made.
3. The code is placed by retail address: sections sorted by address, each run of consecutive
   functions in a section of its own, the linker command file puts every run at its address.
4. Data is not placed at all. The data the kept code refers to is *found* at its retail address
   (the code's own relocations, compared with retail's instructions, vote for it) and its symbols
   become absolute symbols at those addresses; the data sections are removed from the object.
   Retail's bytes stay in the image around the objects.

### Unfinished functions in source

A function without a useful C attempt uses the Megami-Decomps source form, with our address tag:

```c
// FUN_00123450 NONMATCHING
INCLUDE_ASM("Module/unit", func_00123450);
```

The folder is the source's path without `src/` and `.c`. Add a truthful declaration above the
marker only if callers in the unit need it and an earlier declaration does not already exist.
`include/include_asm.h` supplies an empty macro: MWCC has no GNU file-scope `__asm__`. The analysis
object has no function definition; `verify.py` still compiles the whole unit, validates the retail
window, and reports `NONMATCHING` (not a stub or a comparison score). The link object inserts the
retail window under the marker's name, including when a same-unit caller references that symbol.
Neither a generated stub nor an external `.s` file is needed by this build.

Keep a cleaned, readable C attempt with a measured `// Residual:` note behind
`#ifdef NON_MATCHING ... #else INCLUDE_ASM(...) ... #endif`. `tools/guard_nonmatching.py --unguard`
can unwrap it once it matches. Run `verify.py` on the **owning unit** before and after dropping a
body: MWCC can compile a same-unit caller differently when it sees the callee (register-clobber
knowledge or inlining, for example). Keep a guarded analysis body if removing it would lose a
match or a C link. The link still takes retail bytes for that function while the tag is present.
Existing unguarded `NONMATCHING` C also links this way; `tools/mwccgap` is not used by this link.

To recover a draft for an assembly-only function, locate the conversion in
`git log -p -- src/Module/unit.c` and use `git show <conversion-commit>^:src/Module/unit.c`
for the pre-conversion body and declarations,
or use `python tools/m2c_decompile.py src/Module/unit.c <asm-label>` for a first draft from the
retail assembly. The assembly label need not be the C name; find it by the marker address in
`asm/` or pass `--asm` with the appropriate dump. Replace the plain macro with the draft (keep
`NONMATCHING`), restore only the declarations it needs, and verify the unit before restarting
`tools/diagnose.py` or `tools/probe_subs.py`; neither compares a function without a C body.
`python tools/asmify.py` writes a per-file classification/pruning dry run to
`build/asmify_report.json`. It treats Ghidra-style names, raw offset/stride accesses, `goto`,
and alternate typed views as raw-draft evidence. A readable body also needs a residual to be
kept; a measured legacy note can supply it. The plan is lexical and intentionally conservative
about declarations shared with other parts; per-unit verification and the link gates are still
required.

### Converting a newly released lane

1. Merge the lane's final changes, then update `build/active_lane_files.txt` to list the lanes
   still editing. `asmify.py` expands each listed path to its owning unit and all included `.c`
   parts via `tools/srcunits.py`. Run `python tools/asmify.py` and review `build/asmify_report.json`.
   `src/Event/Fcl/` is separately excluded until the unity work is released; lift that exclusion
   explicitly when it is safe to convert those units.
2. For each file, save `python tools/verify.py <owning-unit.c> --json build/before.json`, run
   `python tools/asmify.py --apply <file.c>`, then verify the owning unit again. Compare status
   by address, not just aggregate counts. If removing a body changes a caller's match or a C
   link, retry from the original file with `--retain ADDR` (repeat as needed) and record why
   the analysis build still needs that body. Commit each file only after verification agrees.
3. After roughly ten files, run `python configure.py && ninja`, `python tools/plausibility_audit.py --gate --unions --unions2 --puns --launder --argcast --pragmas`,
   `ninja defuse`, `ninja reloc` (with a current `build/verify.json`), and
   `python tools/name_audit.py --gate`. Compare `python tools/link_report.py` against the merged
   baseline, including the demotions, not just the checksum. At the end, repeat the gates with a
   fresh full verifier report and compare all rows to the baseline.

The units the model applies to are the ones an mwcc built: the b210 default (`link_supported` also
accepts the b119 RenderWare id, which no unit uses while the library functions are `INCLUDE_ASM`). An ee-gcc unit (the CRI ADX middleware, `src/cri/libadxe`) compiles to one
`.text` for the whole file and stays on retail's assembly; its functions are verified but not linked.

## What a unit needs to link

`python configure.py` makes every unit with marked functions a candidate; `ninja` writes the
verdict of each to `build/elig/<unit>.json` (`eligible`, the `reason` when not, `funcs` with
`asm`/`demoted`, `runs`, `notes`). The steps (`tools/build.py`: `link_object_bytes`, then
`tu_eligibility`), in order:

1. **the object** (`link_object_bytes`): the analysis object from the cc edge; retail windows
   swapped in; code retail does not have and data nothing kept refers to dropped
   (`tools/elfstrip.py`); the code arranged by address (below); every data section named
   separately (`.data__0`, `.sdata__3`, ...);
2. **bytes**: every marked function that stayed C equals retail's (relocation fields masked as in
   `verify.py`, pooled-float loads value-checked);
3. **names**: every symbol the code leaves undefined is one the linker can be given
   (`tools/symnames.py`, below);
4. **layout**: the object's code sections are exactly the functions of its runs, in address order,
   landing where retail has them (`text_layout_reason`). A function that something kept calls and no
   marker names (a static helper retail does not have as such) keeps the unit out: give it a marker
   or call the marked function (`h_malloc`, `bi_main` and `sfl_card` had a duplicate static of a
   marked function, fixed that way);
5. **splat edges**: every run starts and ends on a splat asm block boundary or a code segment edge.
   The carve step removes whole blocks;
6. **data**: every data section the code refers to gets a retail address (below);
7. **reference audit** (`reference_audit`): every kept function's code, relocated against those
   addresses and the address of every name it calls, equals retail's words. `verify.py` masks
   relocation fields, so a function can match while its assert's `__FILE__` names the wrong file or
   its string is the wrong one of two; this is the check that catches it.

### Runs, gap functions and source order

A unit's functions need not be one block of the image, and the source need not list them in address
order. `link_object_bytes` adds a section `gap_<address>` holding retail's bytes for every function
window inside the unit's range that **no marker names** (a function nobody has written C for: the
unit has "functions with no C" in between), unless another unit's marker owns it. Then all the code
sections are sorted by retail address and grouped into *runs* of consecutive windows; run `k`
becomes section `.text__k` and `build/plan.json` places each run at its own address
(`cobjs[].runs`). `y_misc.c` (two runs around `mc.c` and `Yajima/y_lmap.c`), the RenderWare files whose functions
interleave and `cri_adx.c` (2635 functions, 795 of them C) link this way. Two units whose runs
overlap are both set aside by the plan (`dropped`).

### Demotion: a function that fails alone does not fail its unit

If a function fails a check that concerns only it, it is linked from retail's bytes instead of
keeping its unit out, and is *not counted* as linked C:

- its compiled bytes differ from retail's (the report and the link disagree);
- a name it calls cannot be resolved;
- a reference of it lands elsewhere than retail's (the audit);
- it calls a function no marker names (a static helper retail has as a function of its own, or not at
  all): the callers go to retail's bytes and the helper, with no reference left, is dropped;
- it names the wrong one of two statics: the references to a static section disagree with each other
  and this function's is the minority (a tie blames every voter).

`tu_eligibility(demote_out=...)` collects the failures, `stage_eligibility` links them from retail and
asks again, up to eight rounds. The verdict lists them (`funcs[].demoted` with the reason); the report
counts them (`demoted_function_count`). They are real source faults and worth fixing: the ones the
audit found in `mt_evtMenu`, `kwln`, `h_fade`, `h_memcard`, `k_draw`, `k_misc`, `primitive`,
`k_sceneDraw`, `y_misc` were fixed byte-neutrally (the code is the same; the name or the order of two
statements was wrong).

### Names (`tools/symnames.py`)

mwcc ignores `#pragma alias`, so an object references the name the source wrote. `name_address(name)`
says where retail has it, from: the registered tables (`config/symbols_recovered.txt`,
`symbol_addrs.txt`) and `config/symbol_aliases.txt` (`alias = existing name`, for a second name a source
needs for an address that has one, e.g. a K&R prototype that reads another return type);
the marked functions of every unit in `src/`; `#pragma alias nickname real` lines; names that spell
an address (`FUN_0019d3f0`, `PTR_LAB_0069be40`, `DAT_007ce3d0_abs`, `s_text_006837af`, with the *last*
address when a Ghidra string name contains another); gp-relative names (`iGpffffb730`, `gp0xffffb714` are
`_gp` plus a signed offset); and globals defined in a unit with their retail address in a trailing
comment (`f32 gPI = 3.14159274; // 007cae58`). The link defines every such name absolute unless an object
already defines it, including the splat names the assembly uses for functions a C object now holds.
`python tools/infer_symbols.py` proposes registrations for the SDK names nothing else knows, from the
retail bytes the matched functions reference (`--apply` appends them). Every `lui`/`ld`/`lwc1`/`lw` reference to
`name + K` carries K as its REL addend, so all of an object's references vote for its lower address, and the
unit's declared size is appended as `size:0x..`; a function that loads a pooled float (`lwc1 $fN, lit(gp)`) is
value-checked against retail's pool first, as `verify.py` does, so it still votes (before this, such a function
was silently dropped: `sEncountAxis` / `sEncountForward` of `k_encount.c` `K_Encount_UpdateBattleTask` got no proposal).
`tests/test_infer_symbols.py` covers both.

A function or data symbol whose source name is *another address's registered name* (a marker at
`0x4c2200` called `RwMatrixMultiply`, which is `0x4c2f30`) would take that name's place in the link and
capture every call the assembly makes to it; the linked object renames it to `FUN_<address>` /
`DAT_<address>`.

### What the object keeps (`tools/elfstrip.py`)

- **Code retail does not have** (an inlined static helper, `mwVecZero` from `mw_harvest_compat.h`) is
  removed when no kept section refers to it.
- **Data is not placed.** A static, a string, a table, a jump table or a pooled float only a replaced
  function reads (or nothing) is already in the image. The data the kept code refers to is located:
  the voted base of a section (a `lui`/`addiu` pair, a gp-relative `lw`, an `R_MIPS_LITERAL` pool
  entry, each compared with retail's instruction), a pointer table's retail words placing the strings
  it points at, or a unique content match. Its symbols become *absolute symbols at those addresses*
  and the sections are removed, so nothing can overlap, misalign or differ from retail's data in a way
  that changes the image. A C definition that differs from retail's bytes is noted in the verdict
  (`notes`) and does not block: retail's bytes stay. Because the link never reads that data, neither
  the checksum nor the reference audit can say that a matched function's own string or table is wrong
  (the audit sees only which address a reference reaches). `tools/literal_audit.py` (`ninja literals`)
  is the gate for it: it compares each such literal's bytes in the compiled object with retail's at the
  address retail's instruction reaches, and fails on any difference in a `MATCH` function.
- `R_MIPS_LITERAL` against an absolute symbol is rewritten to `R_MIPS_GPREL16` (the linker computes the
  same thing and crashes on the first form).
- A global data symbol two units declare for one retail variable is defined once, by the link, at its
  address (`globals` in the plan).

## Why is it not linked, and what fixes it

After `python configure.py && ninja`:

```
python tools/link_report.py                          # the picture: units that do not link, demoted functions
python tools/link_report.py --explain src/h_snd.c    # the evidence behind one unit's demotions (compiles the unit)
python tools/link_report.py --splat-edges            # marked functions that start inside a splat block
python tools/link_report.py --retail 7cb538 32       # retail's bytes at an address, words and text
python tools/fndiff.py src/h_snd.c func_0010a240 --addr 0010a240   # the two instruction streams
```

The report has two lists. A **unit that does not link** keeps all of its code on retail's assembly. A
**demoted function** is one `verify.py` calls `MATCH` whose C the link checks refused: its unit still
links and the function comes from retail's bytes. A demotion is a statement about the *source*. The
compiled code equals retail's up to the fields a relocation fills in (`lui`/`addiu` immediates, `jal`
targets, gp offsets), and the link found one of those fields pointing somewhere retail's does not.
`verify.py` masks exactly those fields, so it cannot see this; the reference audit can.

To fix one: take the reason from the report, find it below, apply the fix. After the fix `verify.py
<file.c>` must show the same `MATCH` and `normalized_diff` (these fixes are byte-neutral), `ninja` must end
with both checksums `OK`, and the function must be gone from the report. A demotion never loses the match:
the function stays `MATCH` and the image stays retail's; it only does not count as linked C.

### Units that do not link

| reason in the report | what it means | fix |
| --- | --- | --- |
| `splat block: a run of the unit starts at 0xADDR, inside a splat asm block` (or `ends at`) | A function of the unit begins (or the unit ends) where splat has no function start, so the carve step would leave half of an asm block beside the C. `--splat-edges` lists every marked function in that state; only those at the edge of a unit's run matter. | Add `Name = 0xADDR; // type:func` (the marker's name) to `config/symbol_addrs.txt` and run `python configure.py --force-split` (about 2.5 minutes). `crt0` and `h_cursor` needed `H_Cursor_UpdateTask = 0x00100230`: splat saw one function from `0x100220`. |
| `code layout: code the markers do not name (...)` | The object holds a function no marker names, or an inlined helper that survived stripping. | Give the function a marker at its retail address, or call the marked function instead of keeping a duplicate static (`h_malloc`, `bi_main`, `sfl_card`). |
| `code layout: X would land at A, retail has it at B` or `... not on the N-byte alignment` | The functions before X do not add up to retail's spacing, or X's marker address is wrong. | Fix the marker address. A function whose size differs from its retail window cannot be `MATCH`; mark it `NONMATCHING` (its window is swapped in). |
| `an owned data section cannot be placed byte-exact (...)` | A data object that kept code refers to has no retail address: its references disagree and retail has no copy of its bytes. | Make the object's value retail's (read it with `--retail`), or fix the reference that points at the wrong static (below). |
| `X: no symbol in the object`, `no plausible function window at A` | A marker names a function that is not defined under that name, or sits outside the mapped code. | Fix the marker. |
| `overlaps ...` (printed as "set aside by the plan") | Two units' runs cover the same addresses; both are dropped. | A function belongs to one file: delete the duplicate marker, or finish splitting the merged unit. |
| `not a candidate`, `no marked functions` | No `// FUN_XXXXXXXX` marker in the file. | Nothing to link yet. |
| *(ee-gcc units)* | `src/cri/libadxe` compiles to one `.text` per file, so its functions cannot be laid out one by one. | Not linkable; they stay on assembly. |

### Demoted functions

`python tools/link_report.py --explain <unit>` prints, for each static whose references disagree, the retail
address each referencing function implies and how many references vote for it, and every reference of a kept
function that lands somewhere retail's does not.

**`its reference to a static disagrees with the others`**: the unit's references to one static point at
different retail addresses (`0x7e4430: 71 reference(s)`, `0x7e4436: 4 reference(s) from func_0010a240, ...`)
and this function is in the minority. A relocation is `symbol + offset`: retail's word minus the C's offset
gives the symbol's address, so every reference to one static must give the same base. A minority function
reaches a *different byte* of retail than its C does while compiling to the same instructions. Causes found
here, all fixed without a byte changing:

- a field at the wrong offset: `h_snd` wrote `startMode` (`+0x0E`) where retail writes `requestType`
  (`+0x14`), and `previousId` (`+0x0A`) where retail writes `priorRawBgmId` (`+0x130`); `h_sndcom`'s
  `H_SndCom_ReleaseBankSlot` (`0x0010d950`) used to free the field at `+0x3C` (now `sqSource`)
  where retail frees `hdAddress` (`+0x1C`). In `fndiff.py` the
  retail word's offset minus the object's is constant over one static; the reference that breaks it names
  the field;
- the wrong static: `h_sfdply`'s init call passed the decode slot array where retail passes the cue table;
  `h_campDestroyTask` cleared the control task where retail clears `sCampSelectedEntry`;
- two stores in the wrong order (`h_pad`'s `H_Pad_Update`): which retail address a store pairs with shifts
  when the order differs.

**`it refers to a static retail has no single address for`**: the references give no consistent address:
the static has one definition in the source and several retail copies, or its bytes are not retail's.

- a string that is not retail's (`h_snd`: `"%s"` where retail has `"BGM:%s"`; `h_cdvd`: `"VOL:\\"` where
  retail has `"pfs0:"`, and log lines that were paraphrased). Read retail's bytes with `--retail` and write
  them. The audit compares the string itself; `verify.py` only sees that a string is loaded;
- a static retail has twice (`h_cdvd`: a `static const char*` that each of two functions has its own copy
  of, two words apart): declare a second static next to the first. mwcc pools equal string literals, so two
  identical strings cannot be spelled in one file; where retail has such a pair, keep the second spelling
  distinct and say why (`h_cdvd`'s `rtFSInitError` format).

**`reference: <function>+0xOFF: linked X but retail has Y`**: with the layout known, the function's code at
that offset links to a different word than retail's. The text after the words says what retail's refers to.

- `b` against `j` (`frFont`, `itfMesManager`): retail has a PC-relative `b` where mwcc writes `j target`.
  This is a rotated loop (`b test; body; test: bnez ...`) that Ghidra's boundary pass cut into three
  functions: the "thunk" is the loop's entry and the "callee" its test. Merge the windows in
  `tools/slus21621_functions.json` (as `af7aba196` did for `0x3a6310`: sum the windows, drop the interior
  entries, lower `function_count`), write the whole loop as one `for`, and delete the fragments with their
  prototypes. `frFont` (`0x3b0dd0`, `0x3b0e20`) and `itfMesManager` (`0x3a6280`) are done; all three compile
  at `-O2` and are `MATCH` over the whole 48 or 80 bytes.
- a data reference at the wrong address: as for "disagrees" above.

**`unresolvable external NAME`**: the object refers to a name nothing can turn into an address.

- an invented name for a retail function or variable: register it in `config/symbols_recovered.txt`
  (`name = 0xADDR; // type:func|data`; `python tools/infer_symbols.py` proposes the address from the matched
  functions' own instructions), or call the registered name;
- one name for several retail addresses (`initBootChainStart` in `mdlEffect.c` is called for nine different
  functions; `textureTKList`, `sectorTKList`, `cameraTKList` and the like in the RenderWare library sources (before
  they became `INCLUDE_ASM`) were each a `static` registry of a different retail unit that the merged file calls by one name): there is no
  address to register. Give each retail function its real name, or split the file by retail unit so each
  static is defined where retail defines it;
- a compiler built-in (`__builtin_unreachable`): the source should not contain the call; leave the
  function `NONMATCHING` or write what the compiler turns into it.

**`calls NAME, a function no marker names`**: the function calls a static helper that exists in the C and
that retail has under no marker (an inlined helper, or a function nobody has marked). The callers are
demoted so the helper can be dropped. Mark the helper at its retail address, or write it inline
(`ImageConvertDepth` and `PluginDefaultConstructor` in the RenderWare files are examples).

**`bytes differ from retail`**: the function matched in `verify.py` but the linked object differs, or retail's
window holds more than the function and its padding. A window that holds data after the code (`fndiff.py`
shows the words after the last instruction) is a boundary fault, not a function fault: give the data its own
window in `tools/slus21621_functions.json` (the function's window ends where its code does, `function_count`
follows) and its own assembly-only marker (`// FUN_xxxxxxxx NONMATCHING` plus `INCLUDE_ASM`), which the link
swaps for retail's bytes. `uty_tmr` did it for `FUN_00780a20` (104 bytes of code, then the 88-byte
`FUN_00780A88`) and `FUN_00780ae0` (a 20-byte trampoline, then the 1,292-byte `FUN_00780AF4` up to the end of the
code segment at 0x781000): both now match at their real size. The window of a unit's last function must end on a splat
block edge (here the segment end), so the data after the last C function needs its marker too; data between two of a
unit's windows would be carried as a `gap_<address>` window without one. Otherwise the cause is a pooled float or an
`R_MIPS_LITERAL` value, which the link value-checks and `verify.py` masks: compare the two literal pools.

## Counting linked C

A function counts as linked C if and only if **its C is in the linked image**:

- it is a marked function of a unit that linked as C (`plan.json` `cobjs`), and
- it is neither `NONMATCHING`/`STUB` (retail's bytes) nor demoted.

`build/linked_report.json` (`ninja`, `ninja report`) lists exactly those functions and is what
`tools/progress.py --linked-report` publishes as the `linked` metric, which it validates against the
verifier's MATCH set (a function linked from retail is never MATCH-and-linked). The report carries:

| field | meaning |
| --- | --- |
| `linked_function_count` | functions whose C is linked (the progress figure) |
| `linked_tu_count` | units contributing at least one such function |
| `linked_object_count` | all C objects in the image |
| `asm_fallback_function_count` | functions of linked units that come from retail's bytes (NONMATCHING, STUB, demoted) |
| `demoted_function_count` | of those, matched functions the link checks found a fault in |

`ninja` prints the same on its last line.

Two numbers answer different questions. **MATCH** (`verify.py`) says the compiled C equals retail
modulo relocations. **Linked** says that C is what the image contains, and the reference audit has
also confirmed that every name and address it uses is retail's. A MATCH function is linked unless its
unit does not link or the audit demoted it; the gap between the two is the work list.

## Results

| step | C objects | functions from C |
| --- | --- | --- |
| before this work | 7 | 45 |
| first slice (5 units guarded, names resolvable) | 21 | 153 |
| `INCLUDE_ASM` guards, six batches | 161 | 3754 |
| retail-byte swap, literals, runs, gap functions, demotion, data absolutized | 214 | 7831 |
| mwcc b119 (RenderWare) units, inferred RenderWare names, helper demotion | 252 | 7969 |
| `#line` anchors for merged retail units, byte-neutral source fixes (`btlUnit`, `k_fldFrame`, `btlCamera`) | 252 | 7991 |
| statics, strings and fields fixed in `h_snd`/`h_cdvd`/`h_pad`/`h_sndcom`/`h_sfdply`/`h_camp`; three rotated loops merged (`frFont`, `itfMesManager`); splat edge at `0x100230` | 259 | 8030 |

(The last row also counts the units merged from other branches since the previous one: `h_perefect2`,
`h_sndcom`, `uttmx`, and the split of `bp_tex`/`op_title`. The b119 row is the point at which the
RenderWare library units linked as C; their 157 functions are `INCLUDE_ASM` now, pending a clean-room
decompilation from the binary, see [vendor-code.md](vendor-code.md).)

`python tools/link_report.py` prints the current picture from `build/elig/*.json` and `build/plan.json`:
how many units link, which do not and why, and every demoted function with its reason (the field guide
above says what each reason means and what fixes it). All 256 candidate units link (251 before the boundary-1 cuts: `nmlist.c`, `fclCombineEffect.c`, `comuFunction.c`, `itfPanel.c` and `eff_after.c` became units of their own). Of the matched
functions, 3 are demoted (linked from retail). What is left out of the image:

- **demoted matched functions** (3): `uty_tmr` (a bogus callee name; one) and `rwplcore.c`
  (`__builtin_unreachable`; two);
- **code retail has and no C**: functions with no marker (`gap_<address>`), the ee-gcc CRI units.

## Working with it

- A `NONMATCHING` function links from retail, whether it has a guarded C draft or a plain
  `INCLUDE_ASM` line.
- Before a batch: `python configure.py && ninja`, then read `build/elig/<unit>.json`. `ninja -d explain`
  must print nothing to rebuild when nothing changed (the eligibility edge always writes its two
  outputs).
- `build/plan.json` lists the linked objects, their runs, the global data symbols and (under `dropped`)
  the units set aside.
- `python tools/infer_symbols.py` lists the registrations an unresolved SDK name needs.

## Next steps

- Fix the remaining 35 demoted functions' sources (the field guide above; the RenderWare registries need
  each file split by retail unit, `mdlEffect.c` needs its nine callees named).
- Split the merged retail translation units (`bp_tex`, `op_fade`, `bs_root`). Until then each one carries
  `#line 1 "<retail file>.c"` anchors before the functions of each retail unit, so `__FILE__` (every
  `K_ASSERT`) is the string retail has: `bs_root.c` holds `bp_persona`, `bs_root` and `op_title`, `op_fade.c` holds
  `op_fade` and `brp_seq`, `bp_tex.c` holds `bp_tex` and `bcm_panel`. The anchors go when the file is split.
- If recording a previously unmarked function (`gap_<address>`), use a `NONMATCHING` marker and
  a plain `INCLUDE_ASM` entry until there is useful C. It will be listed by the verifier but will
  not count toward matching or linked-C progress.
- Unity-build parts (`#include "_x.c"`) can use the same fallbacks. Verify the enclosing unit;
  `h_camp`, for example, links as one object.

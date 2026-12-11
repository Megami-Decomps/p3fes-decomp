# Translation units: how to find them, what proves them, and what to do with them

Written during the `h_camp.c` split phase (`0x0011a050`..`0x0016ba00`). The finding there was the opposite of the
working assumption: the range is **one** translation unit, assembled from several source files. This page records
the method that showed it, the retail facts it rests on, and the rules for the general split phase.

Tool: `python tools/tu_pools.py LO HI [--functions] [--context N]` (needs `asm/code1.s` and the retail ELF from
`tools/verify_config.local.json`). Everything below was produced with it or with the scripts it was distilled from.

## 1. What decides "same unit"

The retail ELF has one `main` PT_LOAD segment and no section table, so sections are inferred from addresses:
strings and tables `0x5a2000`..`0x7b0000` (rodata), switch tables `0x7b5420`.., small strings and globals
`0x7c0000`..`0x7e0000` (sdata/sbss, `_gp = 0x007d2cf0`), larger objects `0x83xxxx`.

### Proof that two functions are in one unit

- **A pooled literal used by both.** The compiler emits one copy of each string literal per TU; the linker does not
  merge copies across objects. Retail has 180 duplicate rodata strings (`"H_CutInDraw"` twice, ...) and 17 separate
  `"%s"` copies in sdata, so a literal address used by two functions can only mean one TU. TU text is contiguous, so
  every function between the two users is in the same TU as well (interval union of the sharers).
- **A static or file-scope object they both use** when no other unit could name it (only usable after checking that
  the symbol is not a global defined elsewhere: `0x5e3220` is used all over `h_camp.c` but is `g_data.c`'s table).

### Proof that a range is *not* one unit

Nothing in the data proves a boundary directly, because pools of adjacent units abut with no padding (every pooled
string observed is 8-aligned and units add nothing more). What you get is:

- **File-name literals.** An assert or log macro that prints `__FILE__` leaves one literal per *source file*
  (`"g_data.c"`, `"h_camp.c"`). The first function using one is an anchor: that source file starts at or before it.
  `g_data.c`'s literal (`0x5e3098`) is used from `0x16ba00` on, which is the exact upper end of the camp range.
- **A pool that jumps.** Two text-adjacent functions whose pools are far apart in rodata (the string of `0x119960`
  is at `0x5d6fe0`, the next function that uses one, `0x119f10`, is at `0x5dac00`) have other units' rodata between
  them, so a boundary lies between them.
- **A gap crossed by no shared literal** is only a *candidate* boundary: a function that uses only literals of its own
  is normal inside a unit.

### What is NOT evidence (all four were assumed at some point)

| claim | why it fails |
| --- | --- |
| "the same callee is called with different prototypes, so the callers are in different units" | one unit can declare a callee per block (a block-scope `extern` with a different shape compiles when no file-scope declaration exists), through included headers, or with a different argument order; the call shape only fixes registers and scheduling |
| function alignment padding | every function starts 16-aligned in every unit (all 281 in `h_camp.c`), so no padding sits at a boundary |
| switch tables | packed in function order, each 16-aligned, across unit boundaries (61 tables from `0x7b5420` to `0x7b6454` for the whole camp range) |
| float constants | the linker merges `.lit4` entries across objects (`0x7cad78` is used by 20 functions all over the game) |

## 2. The `h_camp.c` result

```
python tools/tu_pools.py 0x11a050 0x16ba00
  281 functions; 98 pooled literals, 21 shared by 2+ functions
  same-TU spans forced by shared literals: 0x11b0b0..0x16a700  271 functions
  first-use order violations: 6 (static const char[] initialisers and pointer tables)
  file-name literals: h_camp.c 0x5dacd0, _h_camp_status.c 0x5db080, _h_camp_persona.c 0x5db170,
                      _h_camp_comu.c 0x5dba38, _h_camp_system.c 0x5dbc80, _h_camp_fr_status.c 0x5dbe30
```

Examples of literals shared across the whole span: sdata `"%s"` `0x7cb66c` (24 functions from `0x1236a0` to `0x16a700`,
none outside the camp range), `"%d"` `0x7cb668`, rodata `0x5dafd0` (users `0x122660`, `0x1618a0`, `0x166c70`),
`0x5db050` (`0x1269a0`, `0x14f7d0`, `0x15b430`), `0x5dacb0` (`0x11b0b0`, `0x133780`).

Six different file-name literals in one pool means a **unity build**: `h_camp.c` textually includes underscore-prefixed
`.c` files (`__FILE__` inside an included file is that file's name). The repository already follows that naming:
`include/Camp/_h_camp_{status,persona,comu,skill,item}.h` and the stub `src/Camp/_h_camp_comu.c`.

### Anchors and approximate ranges

Only the anchors are exact; a part starts at or before its anchor. The ranges are read off the function names and the
order of the anchors; each boundary needs its own evidence before a part is cut there.

| source file (from `__FILE__`) | exact anchor (first user of the literal) | approximate range by function names |
| --- | --- | --- |
| `h_camp.c` | `0x11b0b0` | `0x11a050`..`0x122fd0`: task create/update/destroy, root menu, menu animations, panel transition |
| `_h_camp_status.c` | `0x1269a0` | `0x1230c0`..`0x12c430`: `h_campStatus*`, stat/skill/rank/equipment draws |
| (no assert, name only) equipment/item/skill sprite parts | none | `0x12dc20`..`0x131090`, `0x13be50`..`0x14c290` |
| `_h_camp_persona.c` | `0x133780` | `0x133180`..`0x133d30`: persona draw and `DispCtl` tasks |
| `_h_camp_comu.c` | `0x134a10`, `0x1355c0` | `0x133d30`..`0x13bcb0` (`H_CampComu*` strings, `camp comu free end`) |
| `_h_camp_system.c` | `0x14f7d0`, `0x15b430` | `0x14f7d0`..`0x15b430`: system menu |
| `_h_camp_fr_status.c` | `0x164920` | `0x160800`..`0x16a700`: skill and FR-status screens |

### The ten functions outside the proven span (`0x11b0b0`..`0x16a700`)

No unit other than the camp one claims them, and nothing moves yet.

- `0x11a050`..`0x11abd0` (nine functions): between the proven span and the neighbouring unit. Their pool abuts the camp
  pool (`h_campCreateTask` uses `"H_CampDraw"` at `0x5dac58`, the first string of the span's pool) and they use the
  camp globals `0x7cdf44`..`0x7cdf5c`. They belong to the camp unit and stay in `h_camp.c`.
- `0x16af90`: its only literal is sdata `"%3d"` `0x7cb688`, the last entry of the camp sdata pool in first-use order
  (`"%d"`, `"%s"`, `"%7d"`, `"2010"`, `"2009"`, `"%3d"`, used from `0x11bbb0`, `0x1236a0`, `0x156f80`, `0x1599f0`,
  `0x16af90`). The next unit, `g_data.c`, starts at `0x16ba00` (anchor above) and keeps its sdata far away (`0x7cbfa8`).
  It belongs to the camp unit.
- The lower neighbour is the **tail of `src/h_maestro.c`**: `func_00119f10` (`campDataCreateTask`) uses
  `"H_CampSprSetupFile"`, `"camp/camp_all2.pak"` and `"camp/camp_all.pak"` at `0x5dac00`..`0x5dac40`, directly in front of the
  camp pool, while `func_00119960` (`0x5d6fe0`) is 15 KB of rodata earlier. The camp unit therefore starts somewhere in
  `0x119a20`..`0x119f10`, and `h_perefect2ClearCampResources/a60/a80/aa0/e00/f10`, now in `h_maestro.c`, probably belong to its first
  part (`func_00119aa0/e00/f10` use the camp globals `0x7cdf48`/`0x7cdf4c`). Needs a second kind of evidence before moving.

## 3. Data ownership rules (what a unit owns)

- **String literals** (rodata `0x5d....`, sdata `0x7cb...`): owned by the unit, emitted in order of first use in source
  order, 8-aligned, no padding between units. A `static const char x[]` is emitted where it is *defined*, so it can
  precede its first user by far (`"H_CampStatusSprSetupFile"` `0x5dac70` is used at `0x1675e0`); these are the
  first-use-order violations and are not boundaries.
- **sdata strings** (8 bytes or less) form their own pool. The camp unit's is `0x7cb668`..`0x7cb68c`.
- **Float constants**: merged by the linker across all objects; a function's `lwc1 off($gp)` says nothing about its unit.
- **Switch tables**: `.data`/rodata objects packed in function order, 16-aligned, across units.
- **Globals** in sdata/sbss (`0x7cdf44`..): defined by exactly one unit but used by many; sharing one is not proof of
  a common unit (`0x7cdf48` is used by the camp unit and by the `h_maestro.c` tail).
- **Tables of other units** that a function reads (`0x5e3220`, a byte table inside `g_data.c`'s rodata) do not extend the unit.
- `tools/verify.py` compares each function's own relocations (`compare_owned_data_relocations` works per function
  window); nothing in it checks that a literal is shared between functions. Not tested with a real split, but a split
  that cuts through a shared pool should therefore still report MATCH while no longer matching retail's single copy:
  **do not use the verifier to approve a split; use `tools/tu_pools.py` (check 4 of section 6).**

## 4. Declarations inside one unit (measured on `h_camp.c`)

- A **K&R** `extern T f();` promotes `f32` arguments to `double` (`fptodp` calls, doubles in `$a0..`): never right for a
  callee that takes floats.
- A **variadic** prototype does not help either: mwcc passes every float argument of a variadic call, fixed parameters
  included, as a double in integer registers.
- Floats take `$f12..` independently of the integer slots, so argument *order* in a prototype only moves where each load or
  `andi` is scheduled. The prototype that gives the retail order is the one to keep per unit: `FUN_001159f0
  (parent, resource, frame, x, y, u8 alpha, scale)`, `FUN_00115bc0 (..., x, y, u8 alpha, r, g, b, scale)`,
  `FUN_003c7e20 (x, y, scale, color, font, alignment, style, value)`, `h_permixefcStartTransition (transition, depth, ...)`,
  `FUN_00114450 (depth, mode, color, x, y, width, height, resource)` (eight parameters; the 7-argument callers are
  NONMATCHING bodies that keep their own names).
- A block-scope `extern` with a different prototype in two functions compiles when no file-scope declaration exists; with
  one, mwcc reports `identifier 'f' redeclared`. A mid-file `#include` of a header that declares the same callee in
  another order (`game_support.h` in `h_camp.c`, which declares `h_permixefcStartTransition` depth-first) is the same conflict: drop
  the include and declare what the unit uses.
- Another unit's call shape for the same callee proves nothing about this one (`datCalendar.c` defines
  `h_permixefcStartTransition` depth-first, `game_support_late.c` calls it depth-last, `h_camp.c` calls it transition-first).

## 5. Unity builds: parts of a unit (implemented)

When `tu_pools.py` shows several file-name literals inside one forced span, the sources are one TU: a unit `.c` plus
`#include`d part `.c` files. The repository mirrors that, and the tools know the difference:

```
src/Camp/h_camp.c               the unit: the file the compiler runs on; ends with the includes
src/Camp/_h_camp_status.c       a part
    ...
#include "../src/Camp/_h_camp_status.c"      <- how the unit spells the include
```

- **Include spelling.** mwcc only searches `-Iinclude` for quoted includes (not the including file's directory), so a part is
  included relative to `include/`: `#include "../src/Camp/_h_camp_status.c"`. `srcunits.include_name(path)` writes it.
- **What a part is.** Any `.c` under `src/` that another source includes by quoted name. `tools/srcunits.py` has the helpers
  (`include_parts`, `parts`, `unit_sources`, `unit_of`, `unit_files`); the source list and include map are cached per process
  (`srcunits.invalidate()` after adding files).
- **Walk units to compile, files to edit.** Everything that compiles, links, counts or reports uses `unit_sources()`
  (`verify.py`, `configure.py` `sources()`, `build.eligible_c_objects`). Everything that edits or lints text walks `all_sources()`.
  A part passed on a command line is mapped to its unit (`verify.py`, `fndiff.py`, `fnalign.py`, `probe_variants.py`, `probe_subs.py`).
- **Markers.** `verify.scan_markers(unit)` follows the parts and returns their markers at the position of the include; a marker from
  a part has `source` (the part's repo-relative path) and its `line` counts in that file. `scan_markers(path, follow_parts=False)`
  gives one file's own markers (used wherever `line` indexes that file's text: `lever_lib.file_index`, `decomp_lint`, `fix_data_symbols`,
  `guard_nonmatching`, `tu_audit`, `reconcile_function_boundaries`, `missing_prototypes`). `verify.py` results keep `file` = the unit and add
  `source` for functions that live in a part; the report-based censuses (`chain_`, `frame_`, `literal_`, `twin_census`, `call_arity`,
  `residual_classify`) read `source or file`.
- **Splicing.** `lever_lib.find_function(unit_or_part, name)` returns a `Site` whose `path` is the file holding the function (the part)
  and whose `unit` is the compile unit; `compile_text(part, text, ...)` writes a scratch part (`.permute_lever_*_<part>`), copies the
  includer with its include pointed at the scratch, and recurses up to the unit. `fnalign`, `probe_variants` and `probe_subs`
  (including `--apply`, which writes into the part) work through it. `permute.py` refuses functions that live in a part.
- **Gates.** `plausibility_audit` scans every file and reads aliases and macros from the whole unit text (a part uses what its unit
  declares); `decomp_lint` judges pragma balance (P001-P003) over the expanded unit and skips parts alone.
- **Linking.** Parts are not units: `configure.py` does not list them, the unit's marker cache and c-object edge depend on them, and the cc
  depfile (mwcc `-make`) names them. The link no longer uses `INCLUDE_ASM` at all (retail's bytes replace a `NONMATCHING` function's section in the object), so a part needs no guard.
  s1's constraints for a linked unit (docs/linking.md) apply to the *whole* unit: its range starts and ends on splat block boundaries, its
  `.text` is exactly its marked functions, and no `.sbss`/`.data` claim overlaps another unit's.
- **Merging a branch that still edits the old single file.** The text moved, so merge on the expanded text with `tools/unit_parts.py`
  (`expand` splices the parts in, exactly the text before the split; `split --text FILE` cuts it back at each part's current first function):
  ```
  git show BASE:src/Camp/h_camp.c > /tmp/base.c ; git show THEIRS:src/Camp/h_camp.c > /tmp/theirs.c
  python tools/unit_parts.py expand src/Camp/h_camp.c -o /tmp/ours.c
  git merge-file /tmp/ours.c /tmp/base.c /tmp/theirs.c      # resolve in /tmp/ours.c
  python tools/unit_parts.py split src/Camp/h_camp.c --text /tmp/ours.c
  ```
  The first split of a unit is `unit_parts.py split UNIT --text UNIT --part src/Camp/_x.c:0xADDR ...` (parts in address order; the includes go at
  the end of the unit). It assumes the layout `unit text, then the includes`; a unit that includes a part in the middle of its own code needs the
  parts cut by hand.
- **Check a restructure with byte identity, not with the verifier.** Compiling `h_camp.c` before and after moving 29k lines into five parts
  gives the same 522312-byte object (`cmp` equal) and the same 157 MATCH / 124 NONMATCHING with identical normalized diffs.
  - **Pruning a moved preamble: drop only complete statements.** After a split, a unit keeps declarations its text no longer uses.
    Remove an `extern` or `#pragma alias` only when the statement is complete on one line (it ends in `;`) and its name appears
    nowhere else in the file. Dropping just the first line of a wrapped declaration leaves the continuation behind and the next
    statement fails (`illegal name overloading` on the orphaned parameters); the same rule applies to a wrapped `#pragma alias`.
    A statement whose name still occurs elsewhere (a call, a macro, another declaration) stays. On `btlTarget.c` the rule removed
    608 declarations and alias pragmas with the unit MATCH count unchanged - the compiler accepts the remaining implicit
    declarations, so the verifier, not the compiler, is what proves the prune harmless.

### The `h_camp` parts

Cut rule: a part starts on the first line after the closing brace of the function that precedes the part's first function, so the
declarations, types and pragmas that lead into that function belong to the part. The first functions are the *latest* evidence-based
starts (anchor or first function carrying part-exclusive data, see the table in section 2); the preceding part absorbs the rest of the gap.
Each cut has an interval inside which it could equally sit; moving a cut is moving text between two files.

| part | first function | evidence for the start (the part starts at or before it) | interval for the cut |
| --- | --- | --- | --- |
| `h_camp.c` | `0x11a050` | `__FILE__` `h_camp.c` first used at `0x11b0b0`; pool abuts the `h_maestro.c` tail | lower end `0x119a20`..`0x119f10` (section 2) |
| `_h_camp_status.c` | `0x1230c0` `h_campStatusUpdatePcStatusRootTask` | `__FILE__` `_h_camp_status.c` at `0x1269a0`; sdata singletons used only by `0x1230c0`, `0x124090`, `0x124fd0` | after `0x11dfe0` (last use of root-draw statics), up to `0x1230c0` |
| `_h_camp_persona.c` | `0x133780` | `__FILE__` `_h_camp_persona.c` at `0x133780` (its only user); `CampPersonaDispCtlWork` is defined right before it | after `0x1269a0`, up to `0x133780` |
| `_h_camp_comu.c` | `0x134a10` | `__FILE__` `_h_camp_comu.c` at `0x134a10` and `0x1355c0`; statics `0x7cdf6c`..`0x7cdf74` used only by `0x1355c0`..`0x13afd0` | after `0x133780`, up to `0x134a10` |
| `_h_camp_system.c` | `0x14f680` `h_campIsSocialLinkAvailable` | `__FILE__` `_h_camp_system.c` at `0x14f7d0` and `0x15b430`; static `0x7cdfb8` shared by `0x14f680` and `0x1599f0` | after `0x13afd0`, up to `0x14f680` |
| `_h_camp_fr_status.c` | `0x164920` | `__FILE__` `_h_camp_fr_status.c` at `0x164920` (its only user) | after `0x15b430`, up to `0x164920` |

The code between the anchors that has no `__FILE__` of its own (equipment, item and skill screens, `0x12dc20`..`0x14ee80`,
`0x15c460`..`0x164920`) is carried by the preceding part until an anchor or other evidence says otherwise; `_h_camp_item.h` and
`_h_camp_skill.h` hint at more parts there, but no literal proves them.

## 6. Checklist for the next unit

1. `python tools/tu_pools.py LO HI` for the file's address range: forced spans, file-name literals, pool neighbours.
2. If the file-name literals show several source files in one forced span: unity build, section 5.
3. If one span is cut by a pool jump or by a file-name literal of a different file at its end: that is a real boundary;
   cut there and give each side its own includes and declarations.
4. Check every shared literal after the cut (no function on the other side may use it).
5. Do not use prototype differences, alignment, switch tables or float constants as boundary evidence.
6. Run the full verify, the gate and `ninja`, and compare per-function statuses with the pre-split report; the number of
   functions must be unchanged.

### `tools/protos.py` (and `tools/unit_protos.py`)

`protos.py UNIT PART...` canonicalises a unity build: it drops from every part each top-level
prototype whose name a part defines, writes one prototype per such name into the unit, and moves a
typedef that appears in more than one part into the unit. It scans the **unit** as well as the
parts, so `tools/unit_protos.py` is now a thin, optional subset (same CLI, still works).

The shared block is **marker-delimited** (`canonical prototypes` … `end canonical prototypes`) and is
inserted at the first position where every type it names is already declared: before the unit's first
function definition if the unit's own typedefs cover them, otherwise immediately before its first
part include. A unit that keeps all its includes late (the Fcl shelf) needs the second position, and
an include-anchored insertion inside the code turns the calls above it into implicit `int f()`
declarations that the block then contradicts. Rerunning the tool is idempotent; `tests/test_protos.py`
covers the tokenizer and the placement.


## 7. Measured: `btlAICommand.c` and `btlTarget.c` are not one TU

The census lists them together because they share callees, not because retail built them as one
unit. The pooled-literal evidence separates them:

- `btlAICommand.c` covers `0x2c2b20..0x2d09d0` and `btlTarget.c` `0x2d0a30..0x2d6620`; the spans
  are contiguous and do not interleave.
- The only shared-literal span that crosses the join is `0x2c70d0..0x2d0af0`, and its top is the
  `__FILE__` literal at `0x697720`, which reads **`btlAIScript.c`**, not `btlTarget.c`. The
  nearest `btlAICommand.c` literal (`0x696f88`) is used only by `0x2c2b20..0x2c5fc0`.
- So the first function of the repo's `btlTarget.c` (`0x2d0a30`) belongs to retail
  `btlAIScript.c`: the repo file already mixes two retail sources. The correct restructure is to
  split `btlTarget.c` at the `btlAIScript.c`/`btlTarget.c` literal boundary and then re-run
  `tu_pools.py` on both halves, not to merge `btlAICommand.c` with it.

**Outcome (boundary-1).** The source files were named the wrong way round, not cut in the wrong place. `src/Battle/btlAIScript.c` held `0x2c2b20..0x2c5fc0` (62 functions, 66 uses of the
`btlAICommand.c` literal) and `src/Battle/btlAICommand.c` held `0x2c6300..0x2d09d0` (219 functions, 218 of them AI script bindings that call `scrGetIntPara` / `scrSetIntReturnVal` / `scrGetUserData`,
the way the three functions at `0x2d0a30`, `0x2d0ac0`, `0x2d0af0` do; those three use the `btlAIScript.c` literal and sat at the end of the other file). Merging the two files into one unit was tried:
with the two typed-alias declarations of `btlAICommandNomalCheck` and `btlAICommandPickSkillOfElement` unified, 283 of 284 functions match and `btlAICommandPickItemOfElement` (the first function of the second half) does not, which fits
the shared-literal span above: the second half and the `btlAIScript.c` literal are one TU, the first half (the `btlAICommand.c` literal) another. The files and their headers (`btlAICommand.h` held
the second half's declarations, `btlAIScript.h` the first half's) were renamed with `git mv` so that each carries the name of the retail unit it holds, and the three `btlAIScript.c` functions moved to the end
of the second half. Names are untouched: the second half's functions are still spelled `btlAICommand*` (`btlAICommandScriptQuery*`, `btlAICommandSideIdQuery*`), a naming follow-up.

Both files still declare a few symbols twice; those are cross-unit callees whose file-scope K&R
stub and typed prototype differ, and the typed one cannot be chosen until the call sites carry
the argument types (an `int` today where the callee takes `DatUnit*`).

## 8. Measured: the field editor tools in `k_vpad.c` are separate units

`tu_pools.py 0x1e05b0 0x1e7800` finds no literal shared by two functions in the whole range, and three string
literals exist twice with one user each:

| literal | copy 1 | copy 2 |
|---|---|---|
| `"NO"` / `"YES"` (sdata) | `0x007cc328` / `0x007cc32c`, `func_001e4bc0` | `0x007cc340` / `0x007cc344`, `func_001e60b0` |
| `"create Npc list"` | `0x00684310`, `func_001e5850` | `0x006843f0`, `func_001e6a70` |
| `"already exist resource ID"` | `0x00684270`, `func_001e3f10` | `0x00684380`, `func_001e58d0` |

So the NPC tools (`0x1e3f10`..`0x1e5850`) and the position-marker tools (`0x1e58d0`..`0x1e6a70`) are not one unit. The
verifier did not see it (it compares each function on its own); `link_report --explain src/Kosaka/k_vpad.c` did, as
"static section `@860`: its references imply different retail addresses", the moment both functions used the literal.
The position-marker tools moved to `src/Kosaka/k_fldPosEdit.c` (retail name unknown), where the strings that the old
unit had to spell as extern symbols (`D_00684380`, `D_006843A0`, `D_006843F0`) are plain literals. Each tool (update,
destroy, create) is probably a file of its own, and the tail from `0x1e6af0` (`field/data/f%03d_%03d.HBN`) another;
nothing forces those cuts yet.

**Routine:** after matching a function that uses string literals, run `python tools/link_report.py --explain <unit>`.

## 9. Measured: the stick heading is not in `k_fldFrame.c`

Retail holds the float `57.295776f` (`0x42652ee0`, 180/pi) twice: at `0x007cafa0`, read by `func_001ae580` (in the same pool run as that
unit's other slots `0x007cada4`, `0x007caee8`, `0x007caefc`, `0x007cafa4`), and at `0x007cb114`, read by `K_FldStick_GetHeading` (the last
function of the old unit, `0x001b02c0..0x001b0710`; `k_encount.c` and `k_fldCamera.c` read the same slot). With the literal spelled once
in `k_fldFrame.c`, `link_report` demoted both functions ("it refers to a static retail has no single address for"; `--explain`:
"`.lit4__3`: no address"), and a registered name for `0x007cb114` only hid it (`matching-levers.md` H.10 withdrew that name: the slot is
pool, not a variable). Two retail slots for one value are the float counterpart of the duplicate strings in section 8, so
`K_FldStick_GetHeading` moved to `src/Kosaka/Field/k_fldStick.c` (retail name unknown; P4 has the twin `FldEvent_GetStickHeading`) with the
literal spelled in each unit. 81 functions before and after, statuses identical, both units clean in `link_report --explain`, 26
demotions as before, no splat entry needed (as for `k_fldPosEdit.c`).

Section 3 says float constants are merged across objects; that holds for most values, but **two retail slots of one value inside one
unit's reach are a boundary**. After matching a function that reads a pooled float, run `link_report --explain <unit>` as for strings.

## 10. Measured: auto-inlining is boundary evidence (`btlFormation.c` starts at `0x2b6de0`)

`tools/tu_pools.py 0x2b6000 0x2b8000` finds one file-name literal (`"btlFormation.c"`, first user `0x2b7060`) and no shared literal across
`0x2b6de0..0x2b7060`, so by section 1 the cut between `btlCamera.c` and `btlFormation.c` could sit anywhere in that gap. The inlining
decides it: MWCC inlines only a callee whose definition is in the caller's translation unit, and retail expands `func_002b7000` (the occupancy
store, a standalone function that `btlUnit.c` calls with `jal`) into `btlFormationPlaceUnits` (twice) and `btlFormationPlaceNewUnit`, and `btlFormationFindEntryIndex` (the row
search) into `btlFormationSelectEnemyEntry`, while `btlFormationPlaceUnits` calls `btlFormationFindEntryIndex` with `jal`. Both callees were hand-expanded in `btlFormation.c` while
their definitions sat in `btlCamera.c` (`slot & 0xffff` masks for the narrow parameter). `btlFormationCountEnemySizes`, `btlFormationFindEntryIndex` and `func_002b7000`
moved to `src/Battle/btlFormation.c` (splat: `Battle/btlFormation` now starts at `0x1B6DE0`; prototypes moved from `btlCamera.h` to
`btlFormation.h`); `FUN_002b7000` is defined under function-scoped `auto_inline on` with a `u16 slot` and a plain body, and the three expanded
switches are calls again. statuses unchanged (`btlFormation.c` and `btlCamera.c` units clean in `link_report --explain`, 26 demotions as before).

`btlFormationFindEntryIndex` could not take the same treatment: with `auto_inline on` it is expanded in `btlFormationPlaceUnits` as well (8 -> 57 edit instructions
there; retail calls it), and no pragma tried separates the two callers (`inline_max_total_size`, `inline_depth`, `inline_max_auto_size`, a
statement-scoped `dont_inline`). `btlFormationSelectEnemyEntry` keeps one `static inline` copy of the search; the standalone body needs `opt_loop_invariants on`.

## 11. Measured: the duplicate float slots in `btlCamera.c` are interleaved, not a boundary

`FUN_002a4c70` and `btlCameraAttackLongBuildFrames` both read pi/180 (`0x3C8EFA35`). Retail holds it in three slots of this unit's reach: `0x007CADD8` (read only by
`btlCameraFrameAction`, `0x002A54F0`), `0x007CADF4` (`btlCameraAttackLongBuildFrames`) and `0x007CAE1C` (`FUN_002a4c70`). With the literal spelled in both,
`link_report` demoted both ("static section `.lit4__27`: its references imply different retail addresses"). Section 9 reads two slots of one value
as a unit boundary, so every gp-relative float slot read by a function of this unit was listed (`lwc1 off($gp)`, `_gp` = `0x7D2CF0`) and grouped
by the functions that share a copy:

| value | slot (readers) |
|---|---|
| pi/180 `0x3C8EFA35` | `7CADD8` (`002A54F0`), `7CADF4` (`002B0280`), `7CAE1C` (`002A4C70`) |
| 1/11! `0x2F2EC9D3` | `7CADDC` (`002A54F0`, `002AF960`), `7CAE04` (`002AE740`, `002AEF80`, `002B2EB0`), `7CAE20` (`002A4C70`, `002A5FD0`, `002A65F0`, `002A7390`, `002B41E0`) |
| 1/9! `0x3638EF1B` | `7CAD3C` (`002A54F0`, `002AF960`), `7CAE08` (`002A4C70`, `002A5FD0`, `002A65F0`, `002A7390`, `002AE740`, `002AEF80`, `002B2EB0`, `002B41E0`) |

The copies cannot be translation units: `002A4C70` and `002A5FD0` share a slot while `002A54F0`, which lies between them, has its own, and the
same holds for `002AF960` between `002AEF80` and `002B2EB0`. A cut that explains one value splits another (`4C70 | 54F0 | 5FD0 .. 7390 | .. 
AE740, AEF80 | AF960 | B0280 | B2EB0 | B41E0` would need at least eight pieces and still leaves the shared `7CAD38..7CAD48` series read by all of them), so
no boundary is proven and the unit stays whole. What the pattern is (sdata floats of other objects, or a pool flushed per function group) is not
known; the copies are separate small-data const objects of the original, not the compiler's literal pool, so each is a named object in
`btlCamera.c` (registered in `symbols_recovered.txt` with `name_sources.txt` lines): `sBtlCameraDegToRadA/B/C` (`0x7CADD8`, `0x7CADF4`, `0x7CAE1C`),
`sBtlCameraSinC9A/B` (`0x7CAD3C`, `0x7CAE08`) and `sBtlCameraSinC13A/B/C` (`0x7CADDC`, `0x7CAE04`, `0x7CAE20`), the coefficients of the sine polynomial
the slerp functions evaluate; they replace the placeholder `fGpffff....` names and the pooled literals of those values. All functions link from C
(`link_report --explain src/Battle/btlCamera.c`: nothing to explain, 26 demotions).

The same value (the x^13 sine coefficient `0x2F2EC9D3`, 1.589691e-10) recurs in `mdlManager.c`: `func_00311730` evaluates two from/to weight pairs and reads
`0x007CAE3C` for the first and `0x007CAE48` for the second, `mdlDrawPlanarShadow` reads `0x007CAF10`; the pooled literal made `link_report` demote both ("static section
`.lit4__10`: its references imply different retail addresses"). They are `sMdlManagerSinC13A/B/C` (registered like the btlCamera copies, declared once in
`mdlManager.c`, each reader using its own); `link_report --explain src/Graphics/Model/mdlManager.c` is clean and the link is back to 4 demotions. The other coefficients of
that polynomial are shared slots of the unit (`0x7CAD38`, `0x7CAD40`, `0x7CAD44`, `sBtlCameraSinC9B`, `gSinPolyC3A`) and stay as they were.

Routine addition: when `--explain` reports `.lit4__N: its references imply different retail addresses`, list the slots with
`lwc1 off($gp)` per function and compare the reader groups before cutting; a cut is justified only if the groups are contiguous in address.

String copies follow the same rule. The Fcl unity (`fclFacility.c` and its nine parts) reads the 3-byte format `"%d"` at `0x007CD7C8` (the shop
drawing in `fclShop.c`: `sFclShopDateNumber`, a named `static char[4]` that its other readers already used) and again at `0x007CDA50`
(`FUN_004163F0`, `FUN_004167D0` in `fclShopBGManager.c`, retail's second copy: `sFclShopBgNumberFormat`). Spelled as the literal `"%d"` in both
parts, mwcc pools the two into one `.sdata` object and `link_report --explain` demotes the readers of the second copy ("static section
`.sdata__31`: its references imply different retail addresses"; the link went from 3 to 5 demotions). Each retail copy is its own named object, a
`static char NAME[4] = "%d"; // 007CD7C8` declared once in the part that owns its readers; a literal is only right where the text sits at one
retail address of the whole unit. `tools/lit_accept.py FILE` (instead of `lit_inline.py --apply` followed by anything else) applies the inline and
runs this check, on objects it rebuilds; run `ninja` and `link_report --explain` on the unit again before a commit, and on every unity unit after
inlining a string in one of its parts. A string that gp-relative code reads at an address a named static of the unit already holds is that static, not a
second object: `fclShop.c`'s `"%s"` at `0x007CD7D8` is `sShopLoadFileFormat`.

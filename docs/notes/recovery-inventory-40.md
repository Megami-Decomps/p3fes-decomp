# Recovery inventory 40: readcensus-1: how readable the decomp is, measured, and a ratchet so it never regresses

(from `p3fes-complete` `f91da3a73` =; status reference `build/base545.json`, the full verify of that tree on the
build host). Tools, tests, config and docs only: no `src/` or `include/` file changed, so the gates are the status-identical kind. Nothing is merged
or published (the branch is pushed to epyc's bare repo and to `history` as a backup). Started 15:46 (clock of this machine), commits 17:16 and the
last one below.

Owner's goal (12/7): the P3 FES decomp must be COMPLETELY READABLE before a mod API is designed (the API will be built on Orpheus's own readable
source). The decomp matched 8,238 of 8,245 first-party functions; this batch measures the other half.

## What was built

| file | what |
| --- | --- |
| `tools/readability.py` | the census: libclang over the first-party units, per unit / module directory / domain, exact category definitions in its docstring; `--gate`, `--update`, `--init`, `--write-docs`, `--list CATEGORY [--unit FILE]`, `--from-raw`, `--report` |
| `docs/readability.md` | the generated dashboard: totals, what is already good, structs with the most unnamed fields, domains, module directories, the 50 worst source units, all units, unit boundaries against retail, vendor trees apart, reading notes, the effort model |
| `config/readability_baseline.json` | the ratchet: totals, per module directory, per unit (warnings only); `ninja readability` (55 s on epyc) fails when a count rises in total or in one directory |
| `config/name_reviewed.txt` | new review ledger (`name addr verdict confidence batch`): a name leaves the unreviewed count when a reviewer says `right`; 185 lines (honesty-1's 140 sampled names + the 39 names namerev1 found contradicted that are still in the tree + header) |
| `tests/test_readability.py` | 27 tests: name shapes (and parity of `is_placeholder` with `name_audit.py` on every registry name), the libclang walker on a synthetic unit (every category), the comment census, the ratchet arithmetic (a move inside one directory passes, a rise fails, `--update` never raises) |
| `configure.py`, `requirements.txt`, `docs/building.md`, `docs/CONTRIBUTING.md`, `docs/naming.md`, `AGENTS.md` | `ninja readability`; `libclang==18.1.1` pinned; the gate row and a short "readability ratchet" section; the ledger |
| <worktree> (and the appendix below) | the plan: estimates per category from the pipeline's measured rates, the order, batches, wall clock, blind spots |

## The census in numbers ( tree, 180 first-party units, 352,708 lines, 215 headers)

Full tables are in `docs/readability.md`; the headline (counts of sites, definitions in the tool's docstring):

| category | count | est. hours |
| --- | ---: | ---: |
| `fn_placeholder` (FUN_/func_ definitions) | 4,504 of 8,682 | 375 |
| `fn_addr_named` (`<module><address>`) | 609 | 36 |
| `fn_ph_refs` / `data_placeholder` / `data_ph_refs` | 20,914 / 390 / 790 | 17 / 26 / 1 |
| `data_addr_named` / `type_addr_named` | 82 / 50 | 3 / 3 |
| `field_unk_touched` (17,239 bytes) / `field_unk_untouched` (104,385 bytes) / `field_pad_touched` | 554 / 1,542 / 6 | 37 / 39 / 0 |
| `param_ph_def` / `local_ph_def` / `param_ph_proto` / `param_unnamed_proto` | 78 / 81 / 410 / 349 | 5 |
| `untyped_decl` (+ 302 callback payloads, not ratcheted) | 629 | 52 |
| `magic_key` / `magic_site` | 1,829 / 28,919 | 244 / 72 |
| `raw_*` (byte+literal 158, cast+literal 5, int-sum cast 1, byte-cast subscript 1, literal address 0) | 165 | 17 |
| `fn_nocomment` (>= 25 lines, of 3,184) | 2,376 | 119 |
| `unit_findings` / `grandfathered` | 81 / 0 | 27 / 0 |
| `prov_upstream_unreviewed` / `prov_known_wrong` / `prov_inferred_weak` | 1,468 / 43 / 2 | 54 / 4 / 0 |
| **total** | | **1,132 contributor-hours** |

Already good: 3,569 functions (41%) with a real name; 13,136 of 16,235 fields (81%) named; 1,636 named data objects; 3,712 integer sites already
use an enumerator or macro (3,934 of the magic sites sit on keys that already have named constants); plausibility grandfather list 0; raw literal
addresses 0; 16 of 180 units under half an hour of estimated debt. By domain (hours): battle 293, persona/skill/item data 184, calendar/social 92,
field/event 267, UI 128, engine 166. Worst units: `fclFacility.c` (the whole Fcl unity, 30,531 lines, 669 unnamed functions) 121 h,
`mdlEffect.c` 71 h, `h_camp.c` 59 h, `g_data.c` 33 h, `y_misc.c` 29 h, `mt_evtMenu.c` 26 h, `itfMesManager.c` 25 h, `btlVoice.c` 25 h.
Data in C: 383 first-party tables with a retail address, 83,399 bytes, at most 2.6% of the 3.19 MB retail read-only/initialised data region (informational, not
ratcheted; the tables a mod API edits are mostly still retail bytes: the plan's biggest blind spot). Retail names 174 source files; 9 first-party ones (`eff_after.c`, `itfPanel.c`, `comuFunction.c`, `nmlist.c`, `mt_evtPolygonMovie.c`, `h_chkmem.c`,
`h_chrdsp.c`, `k_epl.c`, `mt_evtEffect.c`) have no file of that name here: their code sits in other files (the dashboard says which).

## How the numbers were checked

* **Against the verifier's own rows** (`merged545.json`, independent of the AST): 8,245 first-party rows, 4,504 placeholder-named and 609
  address-named, exactly the census's `fn_placeholder` and `fn_addr_named`; every first-party row's name is an AST function definition (0 missing).
  The census has 437 more definitions than retail functions: unmarked statics and header inlines.
* **Windows against Linux**: the census on this PC (libclang 18.1.1 wheel) and in the epyc `p3decomp-ci` container (the same wheel on
  `PYTHONPATH`) produces identical totals, per-unit rows and the same generated `docs/readability.md` (diff empty). The container has libclang
  19 (system) but no python bindings; `pip install --target ~/p3decomp/pylibs libclang==18.1.1` was enough (the image needs the same line).
* **Precision by reading** (22 / 14 / 16 sites): `magic_site` 22 of 22 are literals where a name, enumerator or flag belongs (a third of them layout
  and drawing constants); `untyped_decl` 13 of 16 real (the rest callback payloads not told apart); `raw_byte_offset` about half structure offsets,
  half byte-stream parsers (`cursor + 4`), which CONTRIBUTING allows. Name, field, parameter and provenance counts are exact (a name shape or a line).
* **Negative test of the gate**: a `func_00999999(s32 param_1)` with a local `iVar1` added to `btlMain.c` made `--gate` fail with 8 lines
  (totals and the `Battle` directory: `fn_placeholder`, `param_ph_def`, `local_ph_def`, `data_ph_refs`) and warn on the unit; reverted.
* **Quadratic trap found on the way**: tokenising a whole binary-operator node made `fclFacility.c` (a ~1,000-term expression chain) take minutes;
  the operator is now read from the gap between the operands (22 s -> bounded; whole tree 55 s on 4 cores).
* A literal from a macro body is detected by the source text at the cursor location (libclang puts macro-expanded expressions at the macro's use
  site, so a literal whose text is not at its own location came from a macro); the first version used `clang_getSpellingLocation` and counted
  `Y_LMAP_MENU_DRAW_BACKDROP`'s constants as written literals.

## Choices worth knowing

* **Scope** is `tools/progress.py`'s vendor list (RenderWare, CRI, SCE, `src/lib`, libc, crt0, libcdvd, libgcc); the vendor trees get a census apart
  (names, fields, locals only): `src/cri` 3,090 of 3,477 functions are `FUN_`/`func_`, `src/rw` 1,541 of 1,627.
* **Ratchet granularity**: totals and module directories fail, single units only warn, so splitting or moving code inside a directory is free, and a
  batch cannot hide a rise by lowering the total elsewhere in the same directory. `--update` refuses to raise a count and never adds an entry.
* **Magic numbers are counted per key** (field / global / callee argument position / a function's local, at least 3 literal sites, |value| > 1,
  `0xFF..` truncation masks and `K_Assert`/`memcpy` size arguments excluded; ordering tests of locals excluded as loop bounds): the cost model
  charges 8 min per key (writing the constants) and 0.15 min per replacement.
* **Callback payload `void *` parameters** (a function whose address is taken: task update/destroy, table slots) are reported but not ratcheted:
  the callback type fixes the signature and the cast is idiomatic C.
* **`prov_known_wrong`** reads the ledger: namerev1's 39 still-present contradicted names and honesty-1's `partly`/`wrong` verdicts (43 in all);
  they stay counted until renamed.

## Gates (epyc `~/p3decomp/r1`, p3decomp-ci; run twice: at `0e463c3ab` 16:49-17:16 and at the branch tip `dd46e7359` 17:33-17:56 local, container clock +5 h)

Both runs, same results. Full `tools/verify.py` against `build/base545.json` (same tree): `14049 14049 differences: []` (first-party MATCH 8,238 +
NONMATCHING 7, 0 COMPILE_ERROR); `reloc_audit --gate` 0 functions; `name_audit --gate` rc 0 (name truth: no finding beyond the baseline, 86 on the debt
list); `name_dupes`, `return_audit` (0 new), `defuse` rc 0; `ninja protos lint literals data reloc defuse` rc 0 (`decomp_lint`: 532 files, 0 findings);
`proto_conflicts --gate --lint` rc 0; eol 0 wrong (12 changed files against); plausibility (all flags) rc 0; `readability --gate` rc 0 and `ninja
readability` rc 0 (55 s); `pytest tests`: 1,230 passed, 4 skipped (1,229 at the first run, before the data-table test); `configure.py --force-split` +
`ninja`: both checksums OK (loadable image 9203646d..., SLUS_216.21 3929cd7c...); link_report unchanged (251 units, 9,396 functions from C, 3,797 from
retail's bytes). Logs: <worktree>, `gates-dd46e7359.log` (and the two scripts that ran them).

## Recommendations for the parent

1. Merge a work branch, add `ninja readability` to <worktree>, and put `libclang==18.1.1` in the p3decomp-ci image (until then
   `~/p3decomp/pylibs` + `PYTHONPATH=/pylibs`, as <worktree> run` does). Every batch that lowers a count runs `--update` on its merge tip.
2. Start waves with unit boundaries and touched fields (cheap, they make later names right), then names with the existing namer/namerev/apply
   pipeline, then constants (with enums1), then retypes and comments: the plan has the batches.
3. Author routes for the Velvet Room fusion, the shops and the social-link events before wave 2/3: only 39 of the 669 unnamed Fcl functions ever
   ran in a trace.
4. A readcensus2 for data coverage (how many retail data bytes are typed C tables with named columns): the largest blind spot for a mod API.

## Appendix: the plan (also <worktree>)

Author: readcensus1. Census: `tools/readability.py` on (from p3fes-complete =), numbers below are the census of
that tree (`docs/readability.md`, `config/readability_baseline.json`; identical on Windows and in the epyc CI container). Nothing here was applied
to the decomp; the branch is tools, tests, config and docs only (full verify status-identical to).

### 1. Where the tree is

First-party scope: 180 compiled source units (`.c` plus parts), 352,708 non-blank lines in `src/`, 215 first-party headers, 8,682 function
definitions (8,245 of them are the retail functions the project counts as matched game code at 99.79%; the other 437 are unmarked static helpers and
header inlines). Vendor trees (RenderWare, CRI, SCE, libc) are out of the goal: 3,090 of their 3,477 functions are `FUN_`/`func_` and they stay so.

| what a reader meets | count | est. contributor-hours |
| --- | ---: | ---: |
| functions named `FUN_xxxxxxxx` / `func_xxxxxxxx` | 4,504 of 8,682 (52%) | 375 |
| functions named `<module><address>` (`bpRoot001ff350`, a module claim and nothing else) | 609 | 36 |
| references to placeholder functions (renamed for free once the function is) | 20,914 | 17 |
| placeholder data objects (`D_`, `DAT_`, gp-based) and their references | 390 + 790 | 27 |
| address-suffixed data / type names | 82 + 50 | 6 |
| `unk_` fields that code touches (nameable from the C) | 554 (17,239 bytes) | 37 |
| `unk_` fields no code touches (layout gaps; need retail data / P4 twins / traces) | 1,542 (104,385 bytes) | 39 |
| `void *` / integer declarations that every use views as one struct pointer (callback payloads excluded: 302 more) | 629 | 52 |
| magic-number keys (a field, global, argument or local compared/switched/masked/passed with literals at >= 3 sites) / their sites | 1,829 / 28,919 | 244 + 72 |
| raw offset arithmetic left (byte pointer + literal, cast + literal, int sum cast, byte-cast subscript) | 165 | 17 |
| functions >= 25 lines with no comment (of 3,184) | 2,376 | 119 |
| unit-boundary findings (`name_truth` unit/outlier baseline) | 81, plus 9 retail source files our tree has merged into other files | 27 |
| `upstream-map` names not yet reviewed (somebody else's naming) / names a review found wrong | 1,468 / 43 | 54 + 4 |
| placeholder parameters, locals, prototype parameters | 78 + 81 + 410 + 349 | 5 |
| **total** | | **~1,130 contributor-hours** |

What is already good (the inverse): 3,569 functions (41%) have a real name; 13,136 of 16,235 struct fields (81%) are named; 1,636 named data
objects; 3,712 integer sites already use an enumerator or a macro (3,934 of the 28,919 magic sites sit on a key that already has named constants,
so those are mechanical); Ghidra-style locals/parameters are nearly gone in definitions (159); no function in the plausibility grandfather list
(0 left); raw literal addresses 0. The gap is names (462 h of the 1,130), constants (316 h), and comments (119 h); the type work is small.

### 2. The estimate and where it comes from

Hours are `count x minutes-per-site / 60` with the weights in `tools/readability.py WEIGHT_MIN` (the dashboard prints them). Each weight is
derived from a rate the pipeline batches measured; the figures are estimates (plan on -30% / +60%), not measurements.

| stage | measured rate | source |
| --- | --- | --- |
| namer (propose from runtime traces + code facts) | 707 rows in one 3.0 h round (08:41-11:40) = 236 rows/h | `names/SUMMARY.md` (442 high / 250 medium / 15 low) |
| namerev (review a proposal) | ~430 rows between 09:10 and 11:08 = ~216 rows/h machine-assisted | review-*.tsv headers, SUMMARY.md |
| apply (rename.py, one defining file per run, verify the touched units) | ~130 rows per 1.5 h batch = 87 rows/h | parent's figure; names-batch2/3/4 notes (277 / 148 / 59 renames) |
| fieldnamer (propose) | 78 fields in ~75 min where a dossier decides (~1/min); 5-10 min where the function must be decoded | fieldnamer1 pilot report |
| fields apply (scan + rewrite + full verify) | ~180 fields per 45 min = 240/h | parent's figure; fields-1/2 notes (63 / 123 rows) |
| name review with a dossier (honesty-1) | 2.3 min per name (120 person-hours for 3,200 names); machine floor ~0.5 min | honesty-1-REPORT section 4 |
| full gate on the build host | 27 min wall when the host is busy (verify 2 min, pytest 6 min, force-split + ninja 2 min, the rest audits); the readability gate itself 55 s | measured today on epyc (<worktree>) |

Derivations of the big weights:

* **A function name, 5.0 min** (`fn_placeholder`; 3.5 for `<module><address>`, which already has the module). 2,306 of the 5,113 unnamed
  functions ran in the 10 route traces of `names/trace/profile.tsv` (so a runtime witness exists); 2,807 never ran. Trace-backed: namer 0.25 +
  review 0.28 + apply 0.69 = 1.2 min, times 2 because the first 650 proposals were the easiest high-evidence rows = 2.4 min x 2,306 = 92 h.
  Static-only: reading 5 min (fieldnamer's decode case) + review 0.5 + apply 0.7 = 6.2 min x 2,807 = 290 h. Cross-check 382 h against the tool's
  411 h (5.0/3.5): within 8%.
* **A touched `unk_` field, 4.0 min**: 60% dossier-decided at 1 min + 40% decode at 7 min = 3.4, plus review 0.5 + apply 0.25. **An untouched one,
  1.5 min**: nothing in the C reads it, so the name comes from retail data layout, a P4 twin struct or a trace; many will stay `unknown_XX` with a
  one-line comment saying why, which still counts as done (see section 3).
* **A magic key, 8 min; a site, 0.15 min**: reading ~16 use sites to name one constant set and write the enum (8 min), then a mechanical replacement
  with the same value (0.15 min a site, verify batches of 1 min 40 s). This overlaps `enums1` (skill/item/persona/enemy ids from the retail name
  tables): its replacements lower `magic_site` and `magic_key` in the same ratchet.
* **An untyped declaration or raw offset, 5-6 min**: retype the field/parameter, fix the callers' casts, re-verify the includers (a header change
  re-verifies 20-50 units: that is the cost, not the typing).
* **A long function with no comment, 3 min**: read it (2) and write 2-4 lines of what it is for. Only the 2,376 of 3,184 functions that have none
  are counted; "done" is a short role comment, not a tutorial.
* **A weak provenance line, 2.2 min**: honesty-1's own review rate. The sample says about 1.2% of claim-bearing names are wrong and ~4.8% wrong or
  partly wrong, clustered by module (bpTex, camera states, packets, Vpad), so budget +10% of every naming wave for corrections.

### 3. What "completely readable" means for the ratchet (targets per category)

| category | target | note |
| --- | --- | --- |
| `fn_placeholder`, `fn_addr_named` | 0 | every function has a name that says what it does; a name that cannot be proven is `inferred` with a stated reason, never `FUN_` |
| `data_placeholder`, `type_addr_named`, `data_addr_named` | 0 | strings are literals (done: `lit_inline`); tables get a role name |
| `field_unk_touched`, `field_pad_touched` | 0 | |
| `field_unk_untouched` | named where retail data / P4 / traces give a role; the rest renamed `unknownXX` with a comment `never read by the game's code` | the census counts `unk*`/`unknown*` alike, so the ratchet target is "documented", tracked as a follow-up refinement (section 7) |
| `param_*`, `local_*` | 0 | |
| `untyped_decl` | 0 except callback payloads (reported, not ratcheted) | |
| `magic_key` / `magic_site` | 0 for ids, states and flags; layout and drawing constants may stay if a comment gives the unit | an exact zero is not realistic for drawing coordinates: the goal is every id/state/flag named |
| `raw_*` | 0, except byte-stream parsers of runtime data (CONTRIBUTING allows them with the length source named) | about half of today's 158 are parsers |
| `fn_nocomment` | 0 for functions >= 25 lines | |
| `unit_findings`, retail units merged | 0 | wrong module names mislead every later name: do first |
| `prov_upstream_unreviewed`, `prov_known_wrong`, `prov_inferred_weak` | 0 | reviewed means a `right` line in `config/name_reviewed.txt` |

Ratchet protocol: after every merged batch run `python tools/readability.py --update` on the merge tip (it lowers the baseline, refuses to raise
it); the gate is `ninja readability` (55 s) and fails any rise in total or in one module directory. Milestone targets are the sums of the waves
below.

### 4. Order: highest modder value first

Estimated hours by domain (`tools/readability.py DOMAINS`, first match wins; every source unit is in exactly one; Camp is UI here, the Velvet Room
and shops are persona data):

| wave | domain | units | lines | unnamed functions (ran in traces) | names | fields | consts | types | docs | provenance + units | hours | cumulative |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| 1 | battle | 61 | 101,930 | 1,370 (707) | 116 | 17 | 92 | 11 | 33 | 24 | **293** | 293 |
| 2 | persona / skill / item data (Velvet Room, shops, `g_data`, `datCalc`) | 6 | 48,257 | 1,012 (205) | 91 | 7 | 53 | 6 | 16 | 11 | **184** | 477 |
| 3 | calendar / social links | 23 | 24,936 | 375 (181) | 33 | 3 | 18 | 6 | 9 | 22 | **92** | 569 |
| 4 | field / event scripting (Kosaka, Yajima, Event, Scene, Script) | 45 | 95,437 | 1,152 (532) | 111 | 28 | 74 | 12 | 31 | 12 | **267** | 836 |
| 5 | UI / menus (Camp, itf*, fr*, nm*, OpEd) | 21 | 45,239 | 566 (253) | 52 | 5 | 48 | 6 | 12 | 6 | **128** | 964 |
| 6 | engine / graphics / kernel | 24 | 60,734 | 638 (428) | 60 | 16 | 31 | 33 | 18 | 7 | **166** | 1,130 |

Waves 1-3 (569 h) are the surface a mod API starts from (battle, persona/skill/item, calendar/social); waves 4-6 are the rest. Inside a wave run
the stages in this order, because each makes the next cheaper:

1. **Unit boundaries and wrong prefixes** (27 h total, 81 `unit`/`outlier` findings + 9 retail files merged into others: `eff_after.c` (14
   functions in `k_vpad.c`), `itfPanel.c` (46 in `itfMesManager.c`), `comuFunction.c` (22 in `mt_sceneFunc.c`), `nmlist.c` (11 in `comuData.c`),
   `mt_evtPolygonMovie.c` (9 in `mt_misc.c`), `h_chkmem.c`, `h_chrdsp.c`, `k_epl.c`, `mt_evtEffect.c`). A name with the wrong module prefix misleads
   the reviewer of every later wave; do the wave's own findings first (battle 7 h: the 29 `bpTex*` names in `sfl_card.c`, 8 `sflRes*`, 8
   `fclCombine003cf*`).
2. **Touched struct fields** (`field_unk_touched`, 37 h, 17 of them battle + field): they give function bodies words before the functions are named.
   Pipeline: fieldnamer (xref DB) -> fieldrev -> apply, as fields-1/2 (63 + 123 rows applied).
3. **Function names**: namer (runtime + dossier) -> namerev -> apply batches of ~130 rows. Trace-backed units first (cheap, reviewable by profile),
   static-only after. Data/type names ride the same batches (`tools/rename_data.py`).
4. **Constants** (`magic_key`): one enum/constant header per key family with names from retail tables (as `enums1`), replace where the value and
   the parameter type agree, MATCH preserved. Order of keys by sites: `K_Assert`-style line numbers are excluded; the heads of the list are
   `BtlUnit.charId` (820 sites), `func_0018bc10` argument 10/2/3 (the Camp/menu draw call), `func_0021cca0:1`, `FUN_0040e3c0:4`, `EvtNode.kind`
   (321), `MtScene.fldMajorId` (303), `datGetFlag:0` / `datSetFlag:0` (flag ids, 261 + 252), `Battle.flags` (196).
5. **Untyped declarations and raw offsets** (`untyped_decl`, `raw_*`, 69 h): header retypes; each re-verifies its includers. Schedule inside the
   wave's last day, after the names stop moving declarations around.
6. **Comments** (`fn_nocomment`, 119 h): last, because names and constants make most of the function self-describing; comment the ones that remain
   unclear after waves 1-4, not blindly all 2,376 (the target is "the role is stated", which also fixes the 3 min/function estimate).
7. **Provenance** (`prov_*`, 58 h): the namerev/review pass of stage 3 appends `right` lines to `config/name_reviewed.txt`; the remaining
   unreviewed `upstream-map` names (1,468, Battle 233, `(top)` 124, Main 118, Fcl 101, Kosaka/Field 102) get the dossier review at the end
   of the wave, 2.2 min each, and a stratified honesty audit (n = 60 per class, seed recorded) closes the wave: its wrong rate decides whether
   the next wave needs extra review.

#### Wave 1 (battle, 293 h) in batches

| batch | scope | unnamed functions (ran) | size |
| --- | --- | ---: | --- |
| B0 | unit boundaries: the `bpTex*`/`sflRes*` clusters, `btlCamera` states, the 24 battle `unit`/`outlier` findings | 24 findings | 7 h, 1 batch |
| B1 | fields: `BtlUnit`, `BtlAction`, `BtlPacket`, `Battle` leftovers, `Bcm*`/`Bpp*`/`Br*` work structs (battle `unk_` touched 118 fields) | 118 fields | 8 h, 2 batches |
| B2 | names: `btlAICommand.c` + `btlAIScript.c` (152/17 ran; the AI condition table gives 20 names already), `btlVoice.c` (161/19 ran: no retail unit; the retail asserts say `btlSupport.c` / `btlBossElizabeth.c`), static-only | ~330 | 25 h namer/static + 4 h review/apply, 3 batches |
| B3 | names, trace-backed: `bp_root` 74/46, `bcm_main` 70/36, `btlEffect` 60/34, `btlTarget` 59/38, `btlUnit` 57/46, `btlSupport` 56/32, `btlEfficacy` 53/30, `bcm_panel` 47/36, `btlBossElizabeth` 35/30 | ~510 | 4 batches |
| B4 | the remaining battle units (`gc_pose`, `br_*`, `btlCamera`, `btlOrder`, `btlFormation`, ...) | ~530 | 4 batches |
| B5 | constants: `BtlUnit.charId`, battle action/packet states, `Battle.flags` bits, AI condition ids, skill/item ids (with `enums1`) | 92 h | 3 batches |
| B6 | untyped payloads (`BtlPacket.workData` families), then comments for the 485 uncommented long battle functions | 10 + 33 h | 2 batches |

The same shape applies to waves 2-6 with the unit lists of section 5. Batches per wave at 130 names per apply batch: battle 11, persona 8,
calendar/social 3, field/event 9, UI 5, engine 5 = 41 apply batches for the 5,113 unnamed functions (5,113 x 0.69 min apply = 59 h of the total is
apply alone; the rest of the name hours is reading).

### 5. Unit lists to start from (unnamed functions / ran in the traces)

* **battle**: `btlVoice.c` 161/19, `btlAICommand.c` 152/17, `bp_root.c` 74/46, `bcm_main.c` 70/36, `btlEffect.c` 60/34, `btlTarget.c` 59/38,
  `btlUnit.c` 57/46, `btlSupport.c` 56/32, `btlEfficacy.c` 53/30, `bcm_panel.c` 47/36, `gc_pose.c` 40/8, `btlBossElizabeth.c` 35/30, `br_root.c` 33/22.
* **persona / skill / item data**: `fclFacility.c` (the whole Fcl unity: fusion, shops, facilities) **669/39**, `g_data.c` 230/108, `datCalc.c` 105/53.
  Only 39 of 669 Fcl functions ever ran in a trace: the Velvet Room and shop routes do not exist yet, so either author them first (fusion of one
  recipe, buying in one shop, equipping from the shop list; Orpheus has `Camp/menus.route` and the field routes, none for the Velvet Room or the shops) or accept the static-only
  rate (6.2 min x ~630 = 65 h for Fcl alone). Recommendation: author the routes (they also feed the Orpheus port's coverage).
* **calendar / social**: `datCalendar.c` 78/37, `comuData.c` 30/7, `sfl_psel.c` 28/4, `comuTimerSequence.c` 27/21, `sfl_result.c` 22/16, `gc_res.c`
  22/13, `sfl_card.c` 22/1, `sfl_ground.c` 20/10, `bi_main.c` 19/16, `scrComuCommand.c` 17/4.
* **field / event**: `y_misc.c` 194/81, `mt_evtMenu.c` 150/4 (the event menu: static-only), `mt_evtMain.c` 116/43, `y_stparts.c` 92/37, `mt_sceneFunc.c`
  69/46, `mt_evtMisc.c` 54/20, `k_command.c` 47/19, `mt_misc.c` 46/29, `k_vpad.c` 44/18.
* **UI / menus**: `itfMesManager.c` 188/83, `h_camp.c` 128/35, `frTagTable.c` 59/32, `nmCmdList.c` 49/29, `brp_seq.c` 31/19.
* **engine**: `mdlEffect.c` 341/217 (71 h on its own; the effect class names are P4/decomp inventions, per SUMMARY), `uttmx.c` 66/50, `mdlManager.c` 47/38.

### 6. Wall clock and cost of the gate

Hours are contributor-hours. With 20% added for gate cycles, merge conflicts and rework: 6 contributors ~235 h wall (10 days), 12 contributors ~118 h (5 days), 24
contributors ~60 h. The limiting resources are not the contributors: (a) epyc builds (one full gate is 27 min when busy; every apply batch needs a full
verify, 1 min 40 s of CPU on 4 cores, so ~40 apply batches plus ~25 constants/type batches = ~65 gated batches ~ 30 h of host time, serial per branch,
parallel across checkouts), (b) the trace coverage (new routes for fusion, shops, social-link events, Camp skill/persona screens, event menus), and
(c) merge conflicts: two batches in one file conflict; `config/rename_exclude.txt` already lists files a batch is editing, and a wave should hand
out whole units, not shared files (the unity units `fclFacility.c` 30,531 lines, `h_camp.c`, `mdlEffect.c` 25,712 lines are single-batch units each).

Minimal path to an API-ready core: waves 1-3, 569 contributor-hours and 22 of the 41 apply batches (battle 11 + persona 8 + calendar/social 3), with the
constants for skills/items/personas/ailments/affinities. About half the total.

### 7. What the census cannot see (follow-ups I recommend)

* **Wrong but real-looking names.** 1.2% of claim-bearing names are wrong and ~4.8% wrong or partly wrong (honesty-1 audit; 92 wrong rows in the
  modules namerev1 read). The census counts provenance, not truth. Every wave closes with a stratified audit; `config/name_reviewed.txt` records it.
* **Data not in C.** The linked image still takes data tables from retail's bytes except the tables `data_audit` compares (`static` with a
  retail address): the census counts 383 first-party tables of 83,399 bytes, 2.6% of the 3.19 MB retail read-only/initialised data region (a lower
  bound: the region also holds strings, vendor tables and padding). The persona/skill/item/enemy/shop/calendar tables a mod API edits are mostly such blobs. A **readcensus2** should count, per
  data region of `config/slus21621.yaml`, the bytes that are a typed C table with named columns versus bytes taken from the image, and rank the
  tables by modder value. This is the largest blind spot, and for "persona/skills/items" the more important half.
* **Floating-point and string magic.** `0.75f`, `100.0f`, text offsets: not counted (only integer literals are). Add a float-key census if the
  constants waves find them mattering (battle damage formulas).
* **Type names that lie.** `s32 state` that is an enum; `u32` that is a flag set: the census sees literals compared with them (the magic keys), not
  their declared types. After enums land, a check "every switch/compare of an enum-typed key uses enumerators" is cheap in the same walker.
* **`unk_` vs documented unknowns.** The ratchet counts `unk*` and `unknown*` alike; once a batch renames an unread field `unknownXX` with a comment,
  split the category (`unknown_documented`) so the number can reach zero honestly.
* **Comment quality.** `fn_nocomment` counts presence only.
* **Unit boundaries in the retail sense.** 9 retail source files are merged into other files; the 81 findings are name-vs-unit contradictions. A
  full unit-boundary pass (`tools/tu_census.py`, docs/tu_split.md) would split `itfMesManager.c`, `k_vpad.c`, `mt_misc.c`, `comuData.c` along retail's
  units; weigh it against the batch cost (each split is verified by `ninja` checksums, ~1 h).

### 8. First five batches to start (in this order)

1. **merge + wire** (0.5 h): merge a work branch; add `ninja readability` to <worktree> and `pip install libclang==18.1.1` to the
   p3decomp-ci image (until then `~/p3decomp/pylibs` + `PYTHONPATH`, as `rc1-ep.sh` does); every batch's final report quotes `--update`'s totals.
2. **battle B0 + B1** (unit boundaries, touched fields): 15 h, 3 batches, no dependencies.
3. **battle B2/B3 names** with the existing namer/namerev/apply pipeline (the new part is only the unit list and `config/name_reviewed.txt`).
4. **routes for fusion, shops, camp menus, social-link events** (unblocks 630 + 100 + 60 functions of wave 2/3/5 from static-only naming).
5. **constants B5 with enums1** (the same ratchet counts it).

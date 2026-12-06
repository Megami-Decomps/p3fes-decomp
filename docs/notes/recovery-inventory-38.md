# Recovery inventory 38: names-batch4: namerev3's reviewed renames, class fixes and reasons (APPLY-LIST-3)

(from `p3fes-complete` `861d472c5`; status reference the baseline report). Input: <worktree> (namerev3,
from `review-3.tsv`): **131 required rows in 14 groups**, applied in the apply order of the list, one commit per group, plus the 3 optional medium rows
(`btlCameraNoop002adc70`, `btlCameraNoop002adcc0`, `btlCameraNoOp`: the empty camera updaters), **which are not applied** as instructed. Nothing is merged or published.

| kind | rows | applied |
| --- | ---: | ---: |
| function renames (placeholders are not involved: every row renames an existing real name) | 59 | 59 |
| data rename (`gEffectPoolFonts` -> `gEffectPoolDistortParticles`) | 1 | 1 |
| reason fixes (name stays, `config/name_sources.txt` evidence replaced: 44 reasons, 20 `btlCond_*` table rows) | 64 | 64 |
| class fixes (`p4-twin` -> `inferred`, name stays) | 7 | 7 |
| **required** | **131** | **131** |
| optional medium renames (the empty camera update handlers) | 3 | 0 (as instructed) |

No required row was skipped: I re-read every function and its callers (and every table the evidence names, from the retail ELF) and none overclaimed. What I changed against
the list, and what the gates made me do, is under "Differences from the list" below. Class of the 60 new names: `inferred` 57, `p4-twin` 3 (`mdlEffectDrawModelChildren`,
`AfPackRefreshEndpoints`, `MT_Scene_SetResScale`: twin pair in `build/grandfathered_twins.json` and the P4 name shares the words).

## Commits

| commit | group | content |
| --- | --- | --- |
| `8e1c91759` | tool | `tools/rename.py`: config lists follow every spelling of a renamed address (below), `--no-unit-check`; test |
| `939d8c1f0` | G01 | mdlEffect.c: the effect tree pair |
| `3fb5b6f82` | G02 | mdlEffect.c: 13 function names and `gEffectPoolDistortParticles` |
| `aa2b259cd` | G03 | k_vpad.c: five `Vpad_*` -> `AfPack*` |
| `51fe64dea` | G04 | h_pad.c + h_dbprt.c: seven `H_Pad_Rw*` -> `H_ChkMem_*` |
| `c22492cef` | G05 | btlCamera.c: three camera state update handlers |
| `d8eabc53e` | G06 | btlAIScript.c: `btlAICommandPickMine` |
| `02d4eee08` | G07 | mt_scene.c: `MT_Scene_SetResScale`, `MT_Scene_GetResTail` class |
| `5ab0accf1` | G08 | h_malloc.c + h_fileSetup.c: 20 task callbacks |
| `b0085bb5d` | G09 | fclMisc.c: three names, two retypes |
| `23fc3b6d1` | G10 | name_sources: 20 `btlCond_*` table rows |
| `eae8afade` | G11 | name_sources: 44 reasons |
| `4cef7a672` | G12 | btlEffect.c: three `btlEffectHandle*` accessors |
| `bf6632d50` | G13 | name_sources: six classes |
| `259e7eda2` | G14 | gc_model.c: `sflResSetCameraFrame` (retype) |
| `6f7386e05` | ratchet | `config/protos_lint_baseline.json`: `mdlEffect.c` 2 -> 1 |

## Method

- **Tool**: `tools/rename.py` (batch 2/3 version, `old` renames of existing names: swaps and chains are one pass). Two changes, commit `8e1c91759` (test in `tests/test_rename.py`):
  1. the config lists (allowlists, baselines, the reasons of other name_sources lines) now follow **every spelling of a renamed address** (`FUN_`/`func_`, any hex case), not only
     the spellings the code used; `config/proto_conflicts_baseline.txt` keeps its sort order after a re-key. (Batch 3 had to re-key four baseline lines by hand: a unit spelled `FUN_`
     while the baseline said `func_`.) The one baseline line this batch re-keyed (`MT_Scene_SetResAngles` -> `MT_Scene_SetResScale`) came out sorted without a hand edit.
  2. `--no-unit-check` skips step 4 (the unit compare with the baseline report): this PC does not build; the units were verified on the build host instead (next point).
- **Build host (epyc-vps, the CI container, nice 19, 4 CPUs)**: after every group `qv.sh` pushed the branch and compared the touched units there with the baseline report (rows by
  address: status, normalized_diff, object size, window, relocation offset/type/retail target); the whole tree was compared at the end (Gates). The first run of `mdlEffect.c` after
  G01/G02 found the one compile error of the batch (below), which is why the unit check matters even though the rename tool's own check was off.
- **Truth gate**: `name_audit --gate` (it runs `name_truth`) with the retail ELF and the Persona 4 checkout (the p4-* checks need it: `P3_RETAIL_ELF`, `P3_P4_ROOT`; the host has no P4
  checkout, so there the p4-* checks are skipped and the baseline's p4-body line count is not tested; I ran the full check, p4 included, on this PC after each group, 12 s per run).
  A vanished finding is removed from `config/name_truth_baseline.txt` (`name_truth.py --prune-stale`).
- **Evidence**: `evidence_for_name_sources` of the list is the reason of the new line, with these edits: placeholders stay as spelled (rename.py rewrites the reason of other lines
  when a placeholder gets a name); `;size=0x100` stays on the pool line; the old line's `unit witnessed: assert X.c` note is kept on the reason-fixed lines that had it (all but
  `frFontSetTextScale`, whose body carries `frFontEx.c`).
- **What I read myself, beyond the functions and their callers** (the reviewer's numbers were not taken on trust):
  - the camera state table at `0x006939f0` (20-byte rows `{init, update, flags, flags, name}`): `0x00693b30` `{002a5ee0, 002a5f40} "SKILL_RECITE_P"`, `0x00693b44` `{002a5fd0, 002a6560} "SKILL_RECITE_E"`,
    `0x00693af4` `{002b2800, 002b2880} "ATTACK_DOWN_E"` (G05);
  - the pick table at `0x00697600` (8-byte rows): `0x00697618` `{002c3ee0, "MINE"}` (G06);
  - the AI condition table at `0x006971bc` (12-byte rows `{function, keyword string, 0}`): all 20 rows (3, 6, 7, 8, 9, 11, 12, 20, 36, 39, 42, 43, 45, 54, 58, 60, 62, 63, 65, 66) have the function
    address and the keyword the name suffix says (G10);
  - the admini sequence table row 7 (`0x0068f020 + 7 * 12`): call handler `0027cb10` (G11); the retail bytes of the seven thunks of G11: one `j target` + `nop` each, targets equal the names;
  - the twin pairs (`build/grandfathered_twins.json`): `0034cf30`<->`004ade80`, `001eda90`<->`004b5800`, `003b7930`<->`00146ee0` exist; `0034cc00`, `0010a4e0`, `002a3e80`, `00322ab0` have none;
    `sflResSet*` have pairs whose P4 names (`SecondaryVector`, `PrimaryVector`, `Vector`) share no word with ours (G13);
  - the P4 sources of the two G01 names (P4's own inferred names; `mdlEffectCommitTreeFrame` / `...FlushTreeFrame` are P4's names of the *other* functions at `0x00485630`/`0x00485870`);
  - `FUN_003b7460`'s four parameters (G07), `func_001ef340`'s body and callers (G03: `AfPackRelease` frees the packs of the model), the `h_chkmem.c` assert in `H_ChkMem_RwAllocateRaw` (G04),
    the creators' task strings and callbacks in h_malloc.c / h_fileSetup.c (G08).

## Differences from the list (and why)

1. **G01 `mdlEffectDrawModelChildren` takes the instance pointer.** Renaming `FUN_0034cf30` and the registered `mdlEffectFlushTreeFrame` joined two spellings that were two declarations: the call in
   `mdlEffectAdvanceAndDrawChildren` went through the undeclared name (an implicit declaration), the header declared `FUN_0034cf30(int)`. The joined prototype rejected the call (614 `COMPILE_ERROR`s,
   the whole `mdlEffect.c` unit). The parameter is `MdlEffectSpriteInstance *effect` now (header: `struct MdlEffectSpriteInstance *`), the `int` -> pointer cast of the first line of the body is gone. Unit
   status-identical. (The registry comment "inferred from ...mdlEffectAdvanceAndDrawChildren" on the two `symbols_recovered.txt` lines went too: the inference was the wrong one.)
2. **G02 locals follow the data name**: the locals `fontRow` / `fontItem` of the draw walk are `distortRow` / `distortItem` (they hold the distort particle pool now), and the one
   `config/argcast_allowlist.txt` line keyed on the cast text `(DistortParticleInstance*)fontItem` follows (the plausibility gate found it).
3. **G03** the comment after the marker of `AfPackRelease` said "Activate a field runtime node": it says what the function does now.
4. **G08 `hmallocCreate{Honpen,Gojitudan}FileSetupTask` / `hmallocCreateTstDvdChkDrawTask` are `static`** and `src/Main/OpEd/op_root.c` reaches them by their placeholders `func_001928d0`,
   `func_00192aa0`, `func_001938e0` (extern declarations resolved by address). The rename run rewrote those six spellings and `ninja` failed to link (`Undefined: hmallocCreate...`, referenced from `opRoot00265030`): a
   static is not a symbol another unit can name. `op_root.c` is back at its text; the three statics are named in their own file. (A rename of a function that is static in its defining
   file while other files spell its placeholder cannot reach those files; `tools/rename.py` does not warn about it; the unit check cannot see it either, only the link does.)
5. **G09 `fclMiscSetStateFlags` / `fclMiscSetBmdSource`** (the list's retype notes): the store is `iGpffffb98c->stateFlags = flags` (`FclAssistManager.stateFlags`, offset 0x14, the word
   `fclMiscOrStateFlags` ORs) instead of `((SceneContext *)iGpffffb98c)->sortCharacters = value`; the parameter of `fclMiscSetBmdSource` is `source`. Both stay MATCH. `SceneContext` is no longer used
   (a leftover of the generated twin header `fclMiscTwinTypes.h`; not removed).
6. **G11 reasons**: the list's reasons with the `unit witnessed` note kept (above). Seven of the 44 old reasons stated something false: "empty body (installed as a no-op hook)" for `sflResGetSpritePosition`,
   `bpTexSetTransitionPending`, `mdlFileEffectListClear`, `mdlEffectListClear` and `mdlEffectStoreWord`; "a script command that does nothing" for `scrComu0035f170` (it calls `func_0016dfb0`); "reports the previous state"
   for `MT_Scene_SetResActive` (it returns 1). The review's pattern 12 counts six.
7. **G14 `sflResSetCameraFrame`**: `SflResource` (`gc_modelTwinTypes.h`) gains `struct RwFrame* cameraFrame; // 0x38`; the definition takes `(void *work, RwFrame *frame)` and stores it; the
   `config/fnptr_cast_allowlist.txt` line of `gc_model.c | 0020c7a0` is gone (the cast to `KwlnTaskDestroyFunc` no longer exists); the declaration `func_0020c7a0(void *, RwFrame *)` of y_misc.c is the
   definition's now (a rename joined it). MATCH kept.
8. **Truth baseline: two places where a correct rename adds a finding** (the gate is the check; these are the two decisions to look at):
   - **G09** `fclCombine003cf160` -> `fclBankManager003cf160`: the `unit` finding (the name said fclCombine, the code asserts `fclBankManager.c`) goes; the name is right now but sits in `fclMisc.c`, so the
     `outlier` check (a module claimed by <= 3 names in a file of another module) fires on it: `outlier fclBankManager003cf160 003cf160` replaces `unit fclCombine003cf160 003cf160` (a swap, no net line).
     Moving the function to `fclBankManager.c` is the real fix (a unit-layout change, not done here).
   - **G12** the three `btlPacket*` accessors leave `btlEffect.c`, which leaves it with **three** other `btlPacket*` names (`btlPacketCreateUnitCounter`, `btlPacketCreateHpRatio`,
     `btlPacketCreateCastMessage`: right names, they create packets), and a module claimed by three names or fewer is flagged: **+3 lines** in `config/name_truth_baseline.txt`, not offset by a vanished
     finding of the same commit. It is one commit (`4cef7a672`): dropping it drops the rename and its three lines together. The alternative is to leave the three wrong names until the check's
     threshold is revisited (the review's pattern 8 suggests exempting functions within 0x140 bytes before a unit's first literal use; a file whose module count falls through the threshold by a rename is a
     second way the check fires on right names).
9. G07 `MT_Scene_SetResScale`'s evidence keeps the old line's `unit witnessed: assert mt_scene.c`; G01 `mdlEffectUpdateModelChildTransforms`'s reason says "same function as P4 ... (P4's own inferred name, no
   twin pair)" instead of "same body and doc comment" (the P3 source has the doc comment; the pair does not exist in the twin map); G08's six creator reasons say "the retail string it passes to
   kwlnTaskCreateWithAutoPriority" instead of "arg creator".

## Truth baseline

`config/name_truth_baseline.txt`: **132 -> 86 lines**. 50 findings resolved and removed (43 `reason`, 4 `outlier`, 2 `p4-body`, 1 `unit`), 4 `outlier` lines added (the three of G12 and
`fclBankManager003cf160` of G09, which replaced the removed `unit` line), 1 line re-keyed in place (`unit sflResSetCameraFrame 0020c7a0`: the name is the sfl_res module's like its siblings in gc_model.c;
the `outlier` line of `kwlnTaskSetValue38` is gone). The two `reason` findings that remain are `bcmDestroyOwnedResourceCallback` and `mdlEffectSetUnitWeight` (not in the list: they need another name).

## Registry

- `config/name_sources.txt`: 136 lines changed: 60 old-name lines replaced by the new-name lines (appended at the end of the file, as `rename.py` does), 71 reason and class lines (64 + 7) rewritten in place,
  5 other lines whose reasons spelled a renamed name (`gEffectSelectedUnits`, `gRwAllocatedBytes`, `gMcSlotScanDone`, ...). Class counts of the 60 new lines: `inferred` 57, `p4-twin` 3.
- `config/symbols_recovered.txt` (8 lines) and `config/symbol_addrs.txt` (16 lines): the registrations of the renamed real names move to the new names (`rename.py` does it for `old` entries). Note: the 7
  `H_Pad_*` lines (G04) and the `fclCombine003cf160` line (G09) of `symbol_addrs.txt` were the upstream map's names (`upstream-map` class lines before); they are our `inferred` names now.
- `config/proto_conflicts_baseline.txt`: one key (`MT_Scene_SetResAngles` -> `MT_Scene_SetResScale`). `config/argcast_allowlist.txt`: one line (the G02 cast text). `config/fnptr_cast_allowlist.txt`: one line removed (G14).
- no `config/name_twins_allowlist.txt` line of these addresses existed.

## Orpheus (read-only `git grep` of `origin/main` `9cb421b` and `fix/stack-layout` `ddd2891` in <local checkout>, excluding `parked/p4` and the `decomp` submodule)

The 60 old names (59 functions, 1 data) and the `FUN_`/`func_` spellings (any case) of the 60 addresses. The placeholder spellings: no hit that is ours (`func_003c8dd0` in `overrides/00499320.c:1`, `tools/mipsdiff/cases.py:6026`,
`sigs.txt:238`, `override_map.tsv:317` is Persona 4's / Izanagi's `003c8dd0` of another game; `config/port0_views.tsv:85` spells `FUN_0034cf30`, listed below).

**Things a submodule bump has to follow** (code or config keyed by the decomp's names or text):

- `config/mirror_fixes_late.txt:162` (`fix/stack-layout`: 168): the row on `src/Graphics/Model/mdlFile.c` whose `old` text is `        Vpad_SetColor(effect);` and `new` text `        Vpad_SetColor(effect, model);` (the
  `func_0031e240` pass-through of `a1`): the decomp spells `AfPackSetColor(effect);` now, so **the row stops matching** (<worktree> over the 484 rows of `mirror_fixes.txt`, `mirror_fixes_late.txt`, `mirror_zero_init.txt` against this branch: exactly this one row is
  affected); update both columns (`AfPackSetColor`).
- `config/mirror_fixes_late.txt:5` (both refs): the `mdlEffect.c` row still matches (its `old` text is the include pair), but its `new` text declares `void mdlEffectCommitTreeFrame;` for a call "before its definition":
  the function is `mdlEffectUpdateModelChildTransforms` now and is defined above its call; the row is unnecessary (or its declaration needs the new name). `:8`: the reason column spells `hmallocCreateTaskA/B`
  (-> `hmallocCreateHonpenItemTblDataReadTask` / `hmallocCreateGojitudanItemTblDataReadTask`), text only.
- `config/port0_views.tsv:11, 67, 85` (rows keyed by the callee's name and quoting the prototype text of the decomp header): `fclMiscSetStatusCode` -> `fclMiscSetBmdSource` (prototype text
  `void fclMiscSetBmdSource(BmdHeader* source);` in `include/Event/Fcl/fclPublic.h`: the parameter is `source` now), `MT_Scene_SetResAngles` -> `MT_Scene_SetResScale`, and row 85
  `mdlEffectFlushTreeFrame` / `FUN_0034cf30` / `void FUN_0034cf30(int instance);` -> `mdlEffectDrawModelChildren`, `void mdlEffectDrawModelChildren(struct MdlEffectSpriteInstance *instance);`
  (the parameter type changed: G01 above).
- `tools/p3/data/override_map.tsv` P3-name column (`p3name`): line 22 `hmallocTaskUpdateA` -> `hmallocUpdateHonpenItemTblDataReadTask`, line 622 `mdlEffectCommitTreeFrame` -> `mdlEffectUpdateModelChildTransforms`.
- `tools/p3/data/twinmap.tsv` P3-name column: **44 rows** (lines 35, 355, 357, 358, 464, 505, 763, 804, 1449, 1927, 1990, 2006, 2117, 2118, 2120, 2239, 2816, 2817, 3674, 4627, 4628, 5068, 5250, 5293,
  7988, 7990, 8023, 8592, 8692, 8694, 8704, 8705, 8776, 8826, 9036, 9058, 9096, 9097, 9180, 9182, 9184, 9186, 9190, 9216 on `origin/main`; line numbers of `fix/stack-layout` are in
  <worktree>; the `old -> new` of each row is the table below, by address). The decomp bump note of 2026-12-06 (UPSTREAM.md) says this column was empty for the 148
  addresses of names-batch3; it holds names now, so a bump that does not rewrite it leaves them stale (the column is read by the tools that print the twin map, not by the build).
- `config/port_symbols_manual.txt:39`: a comment, `hmallocTaskUpdateF` -> `hmallocUpdateHikitugiDataProcTask`.

**Prose, left to the owner of the doc** (no code reads them): `UPSTREAM.md:117` (`hmallocCreateTaskE`), `docs/p3/M2-REPORT.md:114` (`hmallocTaskUpdateC`), `docs/p3/M3-REPORT.md:388` (`Vpad_SetColor`; `fix/stack-layout`: 304),
`docs/p3/bug-classes.md:61, 78, 107, 384, 395, 398` (`H_Pad_RwRealloc`, `mdlEffectSetGeometryPairResource`, `Vpad_SetColor`, `H_Pad_RwMalloc`; `fix/stack-layout`: 76, 105), `docs/p3/override-failed.tsv:24, 26, 28`
(`mdlEffectCopyCameraOrigin`: a failed override attempt, history), `tools/gen_port.py:3816, 3875` (`frFontDrawListDefault`, a docstring example; `fix/stack-layout`: 3828, 3887).

**Persona 4's names, not ours** (the P4-name columns): `tools/mipsdiff/sigs.txt` (every hit: P4 address + P4 name), `override_map.tsv` 527/528 and `docs/p3/override-worklist.md:270-271`
(`mdlEffectCommitTreeFrame` / `mdlEffectFlushTreeFrame` are P4's names of `0x00485630` / `0x00485870`: the old P3 registration took them from there).

No `overrides/*.c` or `src/` file spells an old name (the only `overrides/` hit is the `func_003c8dd0` comment above). Nothing in Orpheus spells `gEffectPoolFonts` (the data name).

## Cautions and loose ends

- The statics-by-placeholder hazard of G08 (above) is real for any future rename of a `static` function that another file reaches by address: link before you trust a rename.
- The remaining `reason` findings (`bcmDestroyOwnedResourceCallback`, `mdlEffectSetUnitWeight`) and the 51 `unit` findings are the boundary batch's.
- `tools/name_truth.py`'s docstring and `docs/naming.md` quote `frFontDrawListDefault` / `btlCameraResetToDefault` as examples of what the `outlier` check finds: both names are gone (history, not changed);
  `tests/test_name_truth.py::TreeTests::test_the_known_wrong_names_are_caught` still passes (it only asserts the findings for names that still exist).
- `docs/notes/*` that quote an old spelling are unchanged (history).
- The three optional rows would drop the `(void(*)(BtlCamera*))` casts of the empty update slots of `sCameraStateEntries`; not applied.

## Gates

All on the Linux build host (the CI recipe container, nice 19, 4 CPUs), tip `259e7eda2` (14 group commits + the tool commit), run at 20:55-21:15 UTC (15:55-16:15 EST); the baseline the baseline report is the report of
 (`p3fes-complete`). <worktree>. A first run of the same list (20:44 UTC, before the G08 fix) failed `ninja` at the link (`op_root.c`, above) and was stopped; everything below is from the second run.

| gate | result |
| --- | --- |
| full `tools/verify.py` vs the baseline report (all 14,049 rows by address: status, normalized_diff, object size, window, relocation offset / type / retail target) | **`differences: []`** (status-identical and byte-identical); first-party 8,238 MATCH + 7 NONMATCHING of 8,245; 0 COMPILE_ERROR; 59 rows differ in the function's name (the 59 function renames), 77 rows carry a renamed relocation symbol |
| `reloc_audit.py --report ... --gate` | rc 0, 55,591 R_MIPS_26 relocations compared (2 unresolved symbols skipped), 0 wrong call targets |
| `name_audit.py --gate` (includes `name_dupes` and the truth gate) | rc 0: 5,428 first-party names, 0 unsourced; truth gate "no finding beyond the baseline (86 on the debt list)" (on the host without the P4 checkout: p4-* skipped; with the P4 checkout, on this PC after every group and on the final tree: also rc 0) |
| `name_dupes.py --gate` | rc 0: every registered address has one name |
| `return_audit.py --gate` | rc 0: 2,907 findings, 152 hard (9 first-party, 143 third-party), 0 new |
| `defuse_check.py --gate` | rc 0: conflicts 0, sites 0, allowed 33, stale 0 |
| `ninja protos lint literals data reloc defuse` | rc 0: literal audit 3,508 functions / 401 units / 5,850 distinct literals, 0 mismatches; data audit 367 tables, 0 problems; dead-static / dead-extern / dead-function 0; `decomp_lint` 532 files 0 findings; `protos lint` 176 units, 33 with an undeclared call, **118 calls (was 119)**: `config/protos_lint_baseline.json` `mdlEffect.c` 2 -> 1 (the G01 retype gave a call its prototype; the last commit ratchets it) |
| `proto_conflicts.py --gate --lint` | rc 0: 230 functions, 314 disagreeing sites (the baseline's totals; one key renamed in place) |
| `plausibility_audit.py --gate --callcast --unions --unions2 --puns --launder --pragmas --rwslots --argcast` | rc 0: 0 new flagged MATCH claims, every sub- (the first local run found the stale `argcast_allowlist.txt` text of the renamed local, fixed in G02) |
| `eol_check.py 861d472c5` | 51 changed files, 0 with a wrong line ending |
| `link_report.py` | unchanged: 251 candidate units, 9,396 functions from C, 3,797 from retail's bytes, 3 demoted; `build/linked_report.json` after the build: same addresses and files for the 9,396 linked functions as's, 59 `name` fields differ (the renames), `plan_sha1` differs (`a5808cb5...` -> `a8bd095f...`), every other field equal |
| `python -m pytest -q tests` | 1,203 passed, 4 skipped, 12 subtests passed (356.91 s; includes the new `test_rename.py` test and the truth-gate tree tests with the retail ELF) |
| `configure.py --force-split && ninja` | loadable image `9203646d9aa48ff24eb4ba4b328b02df468a9483` OK, `SLUS_216.21` `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb` OK (both as on `p3fes-complete`) |
| `progress.py --check-dir progress --readme README.md` | passes: game code 99.79% (8,238 of 8,245 functions), whole executable 74.80% |

Per-group unit compares on the host (`qv.sh`, before the full run; same rows and fields): G01+G02 `mdlEffect.c` 614 rows 0 differences (after the prototype fix), G03 165, G04 62, G05 345, G06 65, G07 178, G08 71, G09 1,314,
G12 343, G14 252 rows, all 0 differences.

## Applied

One table per group (the commit hash is the group's); the `class` column is the class of the new `config/name_sources.txt` line (reason and class fixes: the name does not change).

### G01 `939d8c1f0` the effect tree pair (`mdlEffect.c`; the registered-but-undefined names of mdlAdvanceAndDrawChildren's callees) (2 rows)

| address | old name | new name | class | kind |
| --- | --- | --- | --- | --- |
| 0034cc00 | `mdlEffectCommitTreeFrame` | `mdlEffectUpdateModelChildTransforms` | inferred | rename |
| 0034cf30 | `mdlEffectFlushTreeFrame` | `mdlEffectDrawModelChildren` | p4-twin | rename |

### G02 `3fb5b6f82` mdlEffect.c names and the pool data name (14 rows)

| address | old name | new name | class | kind |
| --- | --- | --- | --- | --- |
| 00321a60 | `TnTaskUpdate` | `mdlEffectUpdateProgramTask` | inferred | rename |
| 00323860 | `FldBootChain_Start` | `mdlEffectQueueGeometryBlock` | inferred | rename |
| 00329350 | `ParticleReleaseEmitterAndUpdate` | `ParticleAdvanceEmitterAndUpdate` | inferred | rename |
| 003293d0 | `ParticleReleaseEmitterAndProject` | `ParticleAdvanceEmitterAndProject` | inferred | rename |
| 00329740 | `mdlEffectCopyCameraOrigin` | `mdlEffectCopyCameraAt` | inferred | rename |
| 003297a0 | `mdlEffectCopyCameraAim` | `mdlEffectCopyCameraPosition` | inferred | rename |
| 003342c0 | `mdlEffectSetGeometryPairResource` | `mdlEffectQueueGeometryPair` | inferred | rename |
| 003396d0 | `mdlAdvanceStateCallback` | `RingInstanceAdvanceAndUpdate` | inferred | rename |
| 0034c650 | `EffModelSetLookupIndex` | `EffModelSetTint` | inferred | rename |
| 0034fb40 | `frFontDrawListDefault` | `DistortParticleDrawPass0` | inferred | rename |
| 0034fb70 | `btlCameraResetToDefault` | `DistortParticleDrawPass1` | inferred | rename |
| 00352c30 | `mdlSetFileStatePair` | `mdlEffectSetSelectedUnitsPair` | inferred | rename |
| 00352c50 | `mdlSetFileStateTriple` | `mdlEffectSetSelectedUnitsTriple` | inferred | rename |
| 00957420 | `gEffectPoolFonts` | `gEffectPoolDistortParticles` | inferred | rename (data) |

### G03 `aa2b259cd` the Vpad_* functions of k_vpad.c are the AfPack node functions (5 rows)

| address | old name | new name | class | kind |
| --- | --- | --- | --- | --- |
| 001ed9e0 | `Vpad_HasEntries` | `AfPackHasEntries` | inferred | rename |
| 001eda90 | `Vpad_RefreshSelection` | `AfPackRefreshEndpoints` | p4-twin | rename |
| 001eded0 | `Vpad_MarkDirty` | `AfPackMarkDirty` | inferred | rename |
| 001ee1d0 | `Vpad_Activate` | `AfPackRelease` | inferred | rename |
| 001ee230 | `Vpad_SetColor` | `AfPackSetColor` | inferred | rename |

### G04 `51fe64dea` the RenderWare allocator wrappers (h_pad.c, h_dbprt.c) (7 rows)

| address | old name | new name | class | kind |
| --- | --- | --- | --- | --- |
| 00103d00 | `H_Pad_RwFreeRaw` | `H_ChkMem_RwFreeRaw` | inferred | rename |
| 00103da0 | `H_Pad_RwAllocateRaw` | `H_ChkMem_RwAllocateRaw` | inferred | rename |
| 00103f50 | `H_Pad_RwRealloc` | `H_ChkMem_RwRealloc` | inferred | rename |
| 00104040 | `H_Pad_RwCalloc` | `H_ChkMem_RwCalloc` | inferred | rename |
| 001040f0 | `H_Pad_GetRwMemoryFunctions` | `H_ChkMem_GetRwMemoryFunctions` | inferred | rename |
| 00104140 | `H_Pad_RwMalloc` | `H_ChkMem_RwMalloc` | inferred | rename |
| 00104280 | `H_Pad_RwFree` | `H_ChkMem_RwFree` | inferred | rename |

### G05 `c22492cef` camera state table update handlers (3 rows)

| address | old name | new name | class | kind |
| --- | --- | --- | --- | --- |
| 002a5f40 | `btlCameraFrameActionClose` | `btlCameraUpdateStateSkillReciteP` | inferred | rename |
| 002a6560 | `btlCameraFrameActionQuarter` | `btlCameraUpdateStateSkillReciteE` | inferred | rename |
| 002b2880 | `btlCameraSelectPreset` | `btlCameraUpdateStateAttackDownE` | inferred | rename |

### G06 `d8eabc53e` pick table row MINE (1 rows)

| address | old name | new name | class | kind |
| --- | --- | --- | --- | --- |
| 002c3ee0 | `btlEffectSelectSelfTarget` | `btlAICommandPickMine` | inferred | rename |

### G07 `02d4eee08` MT_Scene_SetResScale, MT_Scene_GetResTail class (2 rows)

| address | old name | new name | class | kind |
| --- | --- | --- | --- | --- |
| 003b5da0 | `MT_Scene_GetResTail` | (unchanged) | inferred | class fix |
| 003b7930 | `MT_Scene_SetResAngles` | `MT_Scene_SetResScale` | p4-twin | rename |

### G08 `5ab0accf1` the 20 task callbacks of h_malloc.c / h_fileSetup.c (20 rows)

| address | old name | new name | class | kind |
| --- | --- | --- | --- | --- |
| 001923b0 | `hmallocTaskUpdateA` | `hmallocUpdateHonpenItemTblDataReadTask` | inferred | rename |
| 00192480 | `hmallocTaskDestroyA` | `hmallocDestroyHonpenItemTblDataReadTask` | inferred | rename |
| 001924d0 | `hmallocCreateTaskA` | `hmallocCreateHonpenItemTblDataReadTask` | inferred | rename |
| 00192570 | `hmallocTaskUpdateB` | `hmallocUpdateGojitudanItemTblDataReadTask` | inferred | rename |
| 001926a0 | `hmallocTaskDestroyB` | `hmallocDestroyGojitudanItemTblDataReadTask` | inferred | rename |
| 00192710 | `hmallocCreateTaskB` | `hmallocCreateGojitudanItemTblDataReadTask` | inferred | rename |
| 001927b0 | `hmallocTaskUpdateC` | `hmallocUpdateHonpenFileSetupTask` | inferred | rename |
| 001928a0 | `hmallocTaskDestroyC` | `hmallocDestroyHonpenFileSetupTask` | inferred | rename |
| 001928d0 | `hmallocCreateTaskC` | `hmallocCreateHonpenFileSetupTask` | inferred | rename |
| 00192980 | `hmallocTaskUpdateD` | `hmallocUpdateGojitudanFileSetupTask` | inferred | rename |
| 00192a70 | `hmallocTaskDestroyD` | `hmallocDestroyGojitudanFileSetupTask` | inferred | rename |
| 00192aa0 | `hmallocCreateTaskD` | `hmallocCreateGojitudanFileSetupTask` | inferred | rename |
| 00192b50 | `hmallocTaskUpdateE` | `hmallocUpdateChoiceDataFileSetupTask` | inferred | rename |
| 00192db0 | `hmallocTaskDestroyE` | `hmallocDestroyChoiceDataFileSetupTask` | inferred | rename |
| 00192de0 | `hmallocCreateTaskE` | `hmallocCreateChoiceDataFileSetupTask` | inferred | rename |
| 00193020 | `hmallocTaskUpdateF` | `hmallocUpdateHikitugiDataProcTask` | inferred | rename |
| 00193320 | `hmallocTaskDestroyF` | `hmallocDestroyHikitugiDataProcTask` | inferred | rename |
| 001934f0 | `hmallocTaskUpdateG` | `hmallocUpdateTstDvdChkDrawTask` | inferred | rename |
| 001938b0 | `hmallocTaskDestroyG` | `hmallocDestroyTstDvdChkDrawTask` | inferred | rename |
| 001938e0 | `hmallocCreateTaskG` | `hmallocCreateTstDvdChkDrawTask` | inferred | rename |

### G09 `b0085bb5d` fclMisc.c (3 rows)

| address | old name | new name | class | kind |
| --- | --- | --- | --- | --- |
| 003c8dc0 | `fclMiscSetWord14` | `fclMiscSetStateFlags` | inferred | rename |
| 003c8dd0 | `fclMiscSetStatusCode` | `fclMiscSetBmdSource` | inferred | rename |
| 003cf160 | `fclCombine003cf160` | `fclBankManager003cf160` | inferred | rename |

### G10 `23fc3b6d1` 20 btlCond_* evidence notes (20 rows)

| address | name | retail table row (0x006971bc, 12-byte rows) |
| --- | --- | --- |
| 002c1490 | `btlCond_ENHP` | row 3 `ENHP` |
| 002c1590 | `btlCond_FRLV_O` | row 6 `FRLV_O` |
| 002c15e0 | `btlCond_ENLV_O` | row 7 `ENLV_O` |
| 002c1650 | `btlCond_FRCNT` | row 8 `FRCNT` |
| 002c16a0 | `btlCond_ENCNT` | row 9 `ENCNT` |
| 002c1740 | `btlCond_FRBAD` | row 11 `FRBAD` |
| 002c17b0 | `btlCond_ENBAD` | row 12 `ENBAD` |
| 002c1d90 | `btlCond_SENSEI` | row 20 `SENSEI` |
| 002c22d0 | `btlCond_MYUSESKIL` | row 36 `MYUSESKIL` |
| 002c23c0 | `btlCond_MYGROUP` | row 39 `MYGROUP` |
| 002c24d0 | `btlCond_TURN` | row 42 `TURN` |
| 002c24f0 | `btlCond_TURN_O` | row 43 `TURN_O` |
| 002c25d0 | `btlCond_MORE` | row 45 `MORE` |
| 002c28a0 | `btlCond_MYID` | row 54 `MYID` |
| 002c2be0 | `btlCond_ENWEAK_PAI` | row 58 `ENWEAK_PAI` |
| 002c2ca0 | `btlCond_ENWEAK_DW_PAI` | row 60 `ENWEAK_DW_PAI` |
| 002c30f0 | `btlCond_MYNOMAL` | row 62 `MYNOMAL` |
| 002c3150 | `btlCond_ENNOMAL` | row 63 `ENNOMAL` |
| 002c3210 | `btlCond_ENNOMAL_DW` | row 65 `ENNOMAL_DW` |
| 002c3270 | `btlCond_ANALYZE` | row 66 `ANALYZE` |

### G11 `eae8afade` 44 reasons (44 rows)

| address | name | class | confidence in the name |
| --- | --- | --- | --- |
| 001956d0 | `kwlnTaskEnableFlags` | inferred (reason replaced) | high |
| 00195710 | `kwlnTaskDisableFlags` | inferred (reason replaced) | high |
| 0020d670 | `sflResGetSpritePosition` | inferred (reason replaced) | high |
| 0020ed70 | `bppMain0020ed70` | inferred (reason replaced) | high |
| 0020fce0 | `bppMain0020fce0` | inferred (reason replaced) | high |
| 0020fd30 | `bppMain0020fd30` | inferred (reason replaced) | high |
| 0020fd80 | `bppMain0020fd80` | inferred (reason replaced) | high |
| 002551b0 | `bpTexSetTransitionPending` | inferred (reason replaced) | high |
| 0026dc20 | `opMenu0026dc20` | inferred (reason replaced) | high |
| 0026edb0 | `opWait0026edb0` | inferred (reason replaced) | high |
| 0027cb10 | `adminiSeqCallFacility` | inferred (reason replaced) | high |
| 002dcf80 | `btlSound002dcf80` | inferred (reason replaced) | medium |
| 002dd180 | `btlSoundStopChannel` | inferred (reason replaced) | medium |
| 0031d7d0 | `mdlFileEffectListClear` | inferred (reason replaced) | high |
| 00322d10 | `mdlEffectEvalSubPose` | inferred (reason replaced) | medium |
| 00326190 | `mdlEffectCopyRecord` | inferred (reason replaced) | high |
| 00329430 | `ParticleSetEmitterPosition` | inferred (reason replaced) | medium |
| 00333020 | `TrackSetPosition` | inferred (reason replaced) | medium |
| 00348100 | `mdlEffectListClear` | inferred (reason replaced) | high |
| 003482b0 | `mdlEffectAdvanceSequenceCallback` | inferred (reason replaced) | medium |
| 0034e420 | `ObjectParticleStorePosition` | inferred (reason replaced) | medium |
| 0034fc30 | `DistortParticleStorePosition` | inferred (reason replaced) | medium |
| 0034ff90 | `mdlEffectSetPackedColor` | inferred (reason replaced) | medium |
| 00351280 | `mdlEffectStoreWord` | inferred (reason replaced) | high |
| 0035f170 | `scrComu0035f170` | inferred (reason replaced) | high |
| 003afc30 | `frFontSlotFree` | inferred (reason replaced) | high |
| 003b0030 | `frFontListRelease` | inferred (reason replaced) | high |
| 003b2c60 | `frFontSetTextScale` | inferred (reason replaced) | high |
| 003b3770 | `frFontRasterEvictExpired` | inferred (reason replaced) | high |
| 003b3dd0 | `frFontRasterLookup` | inferred (reason replaced) | high |
| 003b3e00 | `frFontRasterFindEntry` | inferred (reason replaced) | high |
| 003b9500 | `MT_Scene_SetResActive` | inferred (reason replaced) | high |
| 003c4040 | `comuDataGetLinkPairEntry` | inferred (reason replaced) | high |
| 003c40f0 | `comuDataGetLinkType` | inferred (reason replaced) | high |
| 003c4110 | `comuDataGetLinkResourceId` | inferred (reason replaced) | high |
| 003c4270 | `comuDataGetNextMeetingDayString` | inferred (reason replaced) | high |
| 003c4390 | `comuDataGetUltimatePersonaName` | inferred (reason replaced) | high |
| 00474630 | `thunk_FUN_00491a80` | inferred (reason replaced) | high |
| 004ace60 | `thunk_FUN_004accc0` | inferred (reason replaced) | high |
| 004ace70 | `thunk_FUN_0046bab0` | inferred (reason replaced) | high |
| 004b2c70 | `thunk_FUN_004c21b0` | inferred (reason replaced) | high |
| 004c2fb0 | `thunk_FUN_004c2330` | inferred (reason replaced) | high |
| 004c3b60 | `thunk_FUN_004c3970` | inferred (reason replaced) | high |
| 0050d998 | `thunk_FUN_0050ce00` | inferred (reason replaced) | high |

### G12 `4cef7a672` BtlEffectHandle accessors (3 rows)

| address | old name | new name | class | kind |
| --- | --- | --- | --- | --- |
| 002bbdc0 | `btlPacketSetValue` | `btlEffectHandleSetFormationId` | inferred | rename |
| 002bbdf0 | `btlPacketGetValue` | `btlEffectHandleGetFormationId` | inferred | rename |
| 002bbf80 | `btlPacketSetTag` | `btlEffectHandleSetAlphaColor` | inferred | rename |

### G13 `bf6632d50` six provenance classes (6 rows)

| address | old name | new name | class | kind |
| --- | --- | --- | --- | --- |
| 0010a4e0 | `sdkSndStartStream` | (unchanged) | inferred | class fix |
| 0020d630 | `sflResSetSpriteScale` | (unchanged) | inferred | class fix |
| 0020d650 | `sflResSetSpritePosition` | (unchanged) | inferred | class fix |
| 0020d690 | `sflResSetSpriteRotation` | (unchanged) | inferred | class fix |
| 002a3e80 | `btlCameraSetupActionGeometry` | (unchanged) | inferred | class fix |
| 00322ab0 | `mdlEffectAdvanceTrackQuad` | (unchanged) | inferred | class fix |

### G14 `259e7eda2` sflResSetCameraFrame (1 rows)

| address | old name | new name | class | kind |
| --- | --- | --- | --- | --- |
| 0020c7a0 | `kwlnTaskSetValue38` | `sflResSetCameraFrame` | inferred | rename |

## Tools

<worktree>: `mkplan.py` (list -> `plan_<group>.json` for `tools/rename.py`, `overrides.json` = my evidence edits), `lineedit.py` (the in-place `name_sources.txt` edits of the reason and class rows),
`qv.sh` / `rv.sh` (push, compare the touched units / the whole tree on the build host), `n4-gates.sh` (the gate list run in the container), `n4_cmp.py` (the compare: status, nd, size, window, relocation target),
`show.py` (a function, its name_sources line), `orpheus_grep.py` / `orpheus_cols.py` / `orph_md.py` (the Orpheus search, with its outputs `orph_*.txt`), `mknotes_tables.py`, `cc.py` (the whole compiler log of a unit).

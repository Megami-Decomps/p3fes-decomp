# Recovery inventory 37: honesty-1: provenance relabel, truth gate, error-rate audit

(from p3fes-complete a3f9fd732). Config, docs, tools and tests only: no `src/` or `include/` file
changed, so the gates are the status-identical kind (results at the end). Full numbers and the audit: <worktree>,
`honesty-audit-1.tsv`, `honesty-truth-findings.tsv`.

## 1. `retail-symbol` is `upstream-map`

Persona 3 retail has no symbols. `config/symbol_addrs.txt` is the upstream P3 decomp's map (Ghidra export plus its authors' own names), so
the class that said "retail symbol" was a claim by someone else, not a witness. Renamed everywhere (`tools/name_audit.py`, `tools/name_dupes.py`,
`docs/naming.md`, `docs/CONTRIBUTING.md`, tests, 1,506 lines; the old label is still read by `name_audit.py`, `LEGACY_CLASSES`).

New witnesses come from the retail binary: `tools/retail_evidence.py` (`P3_RETAIL_ELF`) lists, per function window of
`tools/slus21621_functions.json`, the strings whose address the code forms (lui/addiu/ori with a linear register tracker), the calls, and
function addresses passed as call arguments (task callbacks). `classify` consults it and the C body before the map. Rules after the parent's
review (10:58):

* `file-literal`: the function's own assert file IS the identifier (`H_Malloc`/`h_malloc.c`) or the data object is the literal.
* `debug-string`: the whole name is inside a string the function references.
* `sdk`: vendor tree / vendor name; a map name that is only *spelled* like an SDK name stays `upstream-map` with the note
  `SDK-named, binding from the map`.
* an assert file that only starts a longer name is `unit witnessed: assert <file> (retail 0x...)` in the evidence of the name's class.

Result on the 1,506 map lines: 1,503 `upstream-map` (361 with the unit note incl. 33 from the demotion, 74 with the SDK note), 2 `debug-string`
(`itfMesMngInitialize`, `itfMesMngChangeWindowType`), 1 `file-literal` (`scrTraceCode`), 0 `sdk`. Commands (rerunnable):

```sh
python tools/name_audit.py --refresh-class --from retail-symbol,upstream-map                 # relabel + witnesses/notes
python tools/name_audit.py --refresh-class --from file-literal --demote-prefix-only          # 55 prefix-only file-literal function lines
```

The second command is its own commit (`name_sources: 55 file-literal function lines ...`) and can be dropped without touching the first.
248 `inferred` names whose name starts with an assert file stem were left alone (hand-written reasons). A reason line with a raw newline
(`gFrFontLineSpacing`) was joined, which removes the bogus `'` entry from the stale list. Not touched: `src/` comments that say "retail symbols"
(`datCalendar.c`, `h_permixefc.c`: comments about names kept from the map) and `config/symbol_addrs.txt`'s own header.

## 2. Truth gate (`tools/name_truth.py`, in `name_audit.py --gate`)

Checks and counts (132 findings, all on `config/name_truth_baseline.txt`): unit 52, outlier 30, reason 45, role 1, p4-body 2, p4-weak 1,
witness 1. The baseline is a debt list keyed `check name addr`; a new finding fails `name_audit.py --gate`, a vanished one is reported
(`--prune-stale`). The P4 checks need `P3_P4_ROOT`/the P4 checkout and are skipped, with a note, in the container (which has only the retail
ELF); they cannot make the gate fail there. Runtime ~15 s.

### The 52 `unit` findings (for a later rename / unit-boundary batch)

The name claims the module of one retail assert-file unit, the function's own `__FILE__` literal (or the unit range around it) is another one.

| claimed -> actual unit | n | addresses | names (class) |
| --- | ---: | --- | --- |
| `bp_tex.c` -> `sfl_card.c` | 29 | 00254b90-00257f10 | bpTexSortVisibleNodes (00254b90, inferred), bpTexFinishNodeStreams (00254e10, inferred), bpTexIsReady (00254f20, inferred), bpTexBeginRender (00254f70, inferred), bpTexEndRender (002550b0, inferred), bpTexResetNodes (00255130, inferred) ... |
| `sfl_res.c` -> `gc_model.c` | 8 | 0020d500-0020d770 | sflResDrawIndexedMesh (0020d500, inferred), sflResSetSpriteScale (0020d630, p4-twin), sflResSetSpritePosition (0020d650, p4-twin), sflResGetSpritePosition (0020d670, inferred), sflResSetSpriteRotation (0020d690, p4-twin), sflRes0020d6c0 (0020d6c0, inferred) ... |
| `fclCombine.c` -> `fclBankManager.c` | 8 | 003cf160-003cfac0 | fclCombine003cf160 (003cf160, upstream-map), fclCombine003cf3a0 (003cf3a0, upstream-map), fclCombine003cf440 (003cf440, upstream-map), fclCombine003cf520 (003cf520, upstream-map), fclCombine003cf5d0 (003cf5d0, upstream-map), fclCombine003cf630 (003cf630, upstream-map) ... |
| `sfl_result.c` -> `br_friend.c` | 2 | 001f9d70-001f9e90 | sflResult001f9d70 (001f9d70, inferred), sflResult001f9e90 (001f9e90, inferred) |
| `comuData.c` -> `nmlist.c` | 2 | 003c49e0-003c4a90 | comuDataRemoveAndReleaseNode (003c49e0, p4-twin), comuDataClearList (003c4a90, p4-twin) |
| `kwlnRoot.c` -> `k_spipe.c` | 1 | 00199440-00199440 | kwlnRootCreate3DDrawTask (00199440, inferred) |
| `kwlnTask.c` -> `gc_model.c` | 1 | 0020c7a0-0020c7a0 | kwlnTaskSetValue38 (0020c7a0, inferred) |
| `br_persona.c` -> `br_hero.c` | 1 | 00264ca0-00264ca0 | brPersonaGetPortraitFrame (00264ca0, inferred) |

The `outlier` findings (30: `frFontDrawListDefault`, `btlCameraResetToDefault` in mdlEffect.c, `kwlnRootCreate3DDrawTask` in k_spipe.c,
`sflScriptInit` in sfl_card.c, `btlCameraSampleKeyframes` in btlMain.c ...) and the 45 `reason` findings (`hmallocTaskDestroyC..G`, `forwards to
K_ASSERT`, `thunk_FUN_*` ...) are in `honesty-truth-findings.tsv`. Nothing was renamed.

## 3. Error-rate audit

Seed 20261206; 60 inferred / 60 upstream-map / 20 p4-twin from the 3,200 function names with a function-level claim. Wrong: inferred 1/59
(1.7%, 95% CI 0.3-9.0%), upstream-map 0/60 (0-6.0%), p4-twin 1/19 (5.3%, 0.9-24.6%); wrong-or-partly 7/138 (5.1%, 2.5-10.1%); population-weighted
~1.2% wrong (~40 names), ~4.8% wrong-or-partly. Wrong names: `frFontDrawListDefault` (mdlEffect code), `MT_Scene_SetResEnabled` (the flag is
'paused'; `resrcManager.h` calls bit 8 DIRTY: unresolved, a decision for the Resrc flag owner). Whole-population review: ~120 person-hours
(~95 with the mechanical re-checks), cluster-first. See the report for the model and the caveats (one judge, targeted review found more).

## Gates (epyc ~/p3decomp/h1, p3decomp-ci container)

Run with `build/h1-gates.sh` (the fields batches' gate list) in `p3decomp-ci`, 16:16-16:35 container clock (11:17-11:37 local), tip 9e77704
plus this notes file:

* full `verify.py` vs the baseline report: `14049 14049 differences: []`; MATCH 8238, NONMATCHING 7 (unchanged); 0 COMPILE_ERROR.
* `reloc_audit --gate` 0 functions with a wrong call target; `name_audit --gate` rc 0 (every name has a line, one name per address,
  truth gate "no finding beyond the baseline (132 on the debt list)"; in the container the P4 checks are skipped, 129 findings seen);
  `name_dupes --gate` rc 0; `return_audit --gate` 0 new; `defuse_check --gate` rc 0; `ninja protos lint literals data reloc defuse` rc 0
  (decomp_lint 0 findings; protos lint 176 units / 33 with an undeclared call / 119 calls, the committed baseline); `proto_conflicts --gate --lint` rc 0.
* `eol_check` 11 changed files, 0 wrong line endings; plausibility `--gate` with every flag rc 0, all gates 0.
* `pytest tests`: 1187 passed, 4 skipped (the new `tests/test_name_truth.py` and the extended `tests/test_name_audit.py` included).
* `configure.py --force-split` + `ninja`: loadable image sha1 9203646d9aa48ff24eb4ba4b328b02df468a9483 OK, SLUS_216.21 sha1 3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb OK;
  `link_report` before and after: 251 units, 9396 functions from C, 3797 from retail's bytes (unchanged).

Role check detail: 426 function addresses are registered as task callbacks by `kwlnTaskCreate*`/`kwlnTaskInit*`; 365 of them are named functions,
350 of those carry exactly one `Update`/`Destroy` word and all 350 agree with the argument position retail registers them in (0 disagree); the
single `role` finding is the reverse direction (`K_Clump_CreateMetricsDrawTask` creates no task).


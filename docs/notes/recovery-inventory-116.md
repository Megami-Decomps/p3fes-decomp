# Recovery inventory 116: Train 601 integration

Green 600 `8f57ca02eb` (`p3fes-complete`), then five merges (merge commits, no squash) in this order. The batch tips are the second parents. No new name, value, approval or exemption was introduced by the integration; the one constant that two batches defined is reduced to one definition below.

| Batch | Input | Merge | Source conflicts |
| --- | --- | --- | --- |
| med-field | `2cf21bdcf7` | `f1ae9498` | none |
| med-battle | `062a738c5c` | `34f8fd8e` | none (config and generated docs only) |
| med-engine | `4d6a3c2706` | `db9635ad` | none (config and generated docs only) |
| med-ui | `0d9e40ce2a` (`8a50919a` plus its batch-notes commit) | `b03f6992` | none (config and generated docs only) |
| a9-walkfix | `ceaeff50f9` | `d3854edc` | `btlAIScript.c`, `btlAction.c`, `datCalc.c` (+ `datUnit.h`, no textual conflict) |

The three med batches and med-ui share base `6cf50c3c1c` (rtools4), which is an ancestor of green 600. a9-walkfix merged into itself and shares an older base with green 600 (`1c38afbda2`). Work was done in one epyc scratch checkout (`~/p3decomp/integ601`, ).

## Conflicts and how each was resolved

### Source files (a9-walkfix, the only batch with source conflicts)

| File | Conflict | Resolution |
| --- | --- | --- |
| `src/Battle/btlAIScript.c` | a9: `scrSetIntReturnVal(context->id | 0x80000000)` with an explanatory comment. med-battle: `... | BTLAI_RETURN_ACTION_ID_TAG`. | Both intents: a9's comment line kept verbatim, med-battle's provisional constant kept (value `0x80000000`; definition `include/Battle/btlAICommand.h`, registry line and ratchet unchanged). |
| `src/Battle/btlAction.c` | a9: `action->flags |= 2;` with a comment that the AI completion sets flags mask 2, not `activeFlags` FINISHED. med-battle: `BTLACTION_FLAG_COMMAND_DECIDED`. | Same: a9's comment kept verbatim, med-battle's named flag (value `0x2`) kept. `BTLACTION_ACTIVE_FINISHED` (a9, also `0x2`) is the different `activeFlags` word, as a9's comment says; both stay. |
| `src/Main/Battle/Data/datCalc.c`, `include/Main/Battle/Data/datUnit.h` | **Same constant defined twice** (below). | One definition. |

### A constant defined by two batches

`BtlEnemyData.flags` bit `0x20` ("datCalcCalcDamage multiplies an enemy attacker's damage / the attack term by 0.75"):

- med-ui defined `#define BTL_ENEMY_FLAG_WEAK_ATTACK 0x20` in `datUnit.h` with a `// Provisional name:` tag, a registry line in `config/enum_sources.txt`, and a typed site in its exact proof (`datCalc.c`, the `attack *= 0.75f` guard).
- a9-walkfix added the enumerator `BTLENEMY_FLAG_ATTACK_SCALE_75 = 0x20` to its `BtlEnemyFlag` enum in the same header for the same bit, same site, untagged.

Kept the owner domain's definition: the `BTL_ENEMY_FLAG_*` family of `datUnit.h` (provisional, registered, in med-ui's exact proof). Removed a9's enumerator `BTLENEMY_FLAG_ATTACK_SCALE_75` (one line in `datUnit.h`) and pointed a9's use in `datCalc.c` at `BTL_ENEMY_FLAG_WEAK_ATTACK`. a9's other enumerators (`BTLENEMY_FLAG_POISON_50/100/150/200`, used in `btlSupport.c`) stay; they are different bits. No other reference to `BTLENEMY_FLAG_ATTACK_SCALE_75` exists (tree grep clean). These two are the only two a9 added lines that are not verbatim in the merged tree (see "Batch-line check").

Searched every constant (`#define` and enumerator with a numeric value) added by any batch against the others by (file, value) and by name: three same-file-same-value pairs, two of them not duplicates:
`BTLACTION_FLAG_COMMAND_DECIDED` (`BtlAction.flags`) vs `BTLACTION_ACTIVE_FINISHED` (`BtlAction.activeFlags`) are different words; `DAT_NOEFFECT_HP` (result word of `datCalcWouldSkillHaveEffect`) vs `DAT_DAMAGE_SKIP_MODIFIERS` (an `options` argument of `datCalcCalcDamage`) are different value spaces. No name was added by two batches. `provisional.py check` finds no duplicate or untagged constant.

### Configuration

- `config/enum_sources.txt` (registry, one unique row per name): pure line union. 206 rows at green 600 + 139 med-field + 89 med-battle + 9 med-engine + 96 med-ui = **539**, multiset-equal to the batch union (the merge had conflicts at med-battle, med-engine and med-ui because each batch appended at the same place).
- `config/enum_rules.txt`: pure line union of med-battle (683 non-blank added lines), med-engine (98) and med-ui (230); med-field adds none. 15,038 → 16,192 lines, 953 families / 1,181 rules. med-ui's `skip: PERSONA_FLAG_HEART_ITEM_ROLLED` at family `r5e3-personaflag` is kept (line 1671), next to med-ui's own `med-ui-heart-roll` family (`PERSONA_FLAG_HEART_ITEM_ROLLED=8`).
  **Self-inflicted error, found and fixed:** the first union helper dropped lines that were identical to a line already in the same hunk, which is wrong for this file (it removed 143 blank and repeated `include:`/`kind:`/`member:` lines of med-engine and med-ui rules). `enum_sites.py --check` caught it (`rule med-ui-skill-sort: family ... neither declared ...`). Restored with `git merge-file --union` from the batch bases (commit `f14e80c3`); verified by multiset arithmetic: the final file lacks only two blank separator lines of the sum "green 600 + each batch's additions" and has no extra line. `enum_sources.txt` was rechecked the same way (identical to the `--union` result). Readability was regenerated after the fix.
- Generated files, taken from our side during the merges and regenerated once from the merged tree (see below): `docs/provisional-enums.md` (conflicted at med-battle, med-engine and med-ui), `docs/data-tables-battle.md` (med-ui), `docs/data-tables-ai.md`, `-battle.md`, `-executable.md`, `config/readability_baseline.json` and `docs/readability.md` (a9-walkfix, whose baseline was cut from 599).

## Regenerated once from the merged tree

1. `tools/provisional.py enums` → `docs/provisional-enums.md` (`2f832268`; 537 provisional constants).
2. `tools/gen_data_tables_doc.py` → five pages, 1,288 rows, four updated (`2b9eee89`; `--check` clean).
3. `tools/readability.py --update --write-docs --enum-base 8f57ca02eb -j4` (`dee6d937`, and the baseline column refresh `c8e8a5f3` after the `enum_rules.txt` fix). It did not refuse: four totals fell: `magic_key` 344 → 272, `magic_site` 3,542 → 2,884, `param_ph_def` 7 → 5, `untyped_decl` 274 → 273 (a9-walkfix's reductions; no med batch touched the baseline). `enum_provisional_defs` 204 → 537, `enum_provisional` 1,292 → 2,059 (the four med batches). Final: functions provisional 761, data provisional 84, fields provisional 180, `fn_placeholder` 1.
4. `tools/gen_binding_index.py` (offline, `P3_RETAIL_ELF` set; no file changed; `--check` clean) and `tools/gen_script_commands.py` (`--check` clean).

## Batch-line check

For each batch: every non-blank line the batch added (against its own merge base, over all files except generated docs and batch notes) must appear verbatim in the merged tree, per file, as a multiset.

| Batch | Added lines | Not verbatim in the merge |
| --- | ---: | ---: |
| med-field | 455 | 0 |
| med-battle | 1,335 | 0 |
| med-engine | 143 | 0 |
| med-ui | 637 | 0 |
| a9-walkfix | 2,270 | 2 (the two lines of the duplicate constant above) |

## Exact site proof (manifest_sites, merged tree)

Each batch's own manifest and census pair, replayed with `tools/manifest_sites.py` of the merged tree.

*Paired*: `MS.verify` on the batch's saved before/after census, with the batch's base and tip read from git (a batch's own transaction, including the check that nothing else changed or appeared).
*Assembled*: every approved position of the batch, translated with the same `Index.select`, `Projection.point`, `_matches` spelling and mask-mirror checks, from the batch's base source onto the **merged working tree** (so any later edit of another batch or my conflict resolutions on those lines would show).

| Batch (manifest, before census) | Paired | Assembled |
| --- | --- | --- |
| med-field (`combined.jsonl`, `extended.json` with the eight 0/1 points) | 164 converted, 33 without a named census record, 0 problems | 164/164 positions in 28 files, 0 problems |
| med-battle (`guarded2.jsonl`, `pre.json` + the three E1 `case 1` supplement points) | 393 converted, 167 without a named record, 0 problems | 393/393 in 26 files, 0 problems |
| med-engine (`plan.jsonl`, `before.json`) | 24 converted, 12 without a named record, 0 problems | 24/24 in 8 files, 0 problems |
| med-ui (`exec.jsonl`, `before-plus01.json`) | 186 converted, 19 without a named record, 0 problems | 186/186 in 18 files, 0 problems |

All numbers equal the batches' own reports. The datCalc site at `BTL_ENEMY_FLAG_WEAK_ATTACK` is one of med-ui's 186. a9-walkfix has no literal manifest; it is covered by the batch-line check and by the identical verify result.

## Gates on the merged tree

Epyc, `p3decomp-ci` container, four CPUs; 12 Dec 2026 12:15 to 12:46 UTC on tip `c8e8a5f3` (this note is the only later commit). `configure.py --force-split` succeeded.

- Full `verify.py` rc 1 (NONMATCHING exist), fresh report, against `merged600.json` (SHA-256 `2b1024d7f4f35aabc9bded3f3f129d50eb61faf473a35f5d90f54a0e0389e4f2`): 14,049 addresses on both sides, identical sets, status, normalized diff, object size, window, first differences and compiler; names unchanged; 10,247 MATCH / 3,800 NONMATCHING / 2 STUB, no compile errors; first party 8,238 MATCH / 7 NONMATCHING.
- `provisional.py check`: 844 names, 166 fields, 537 constants, 0 problems; `provisional.py enums --check` up to date. `enum_sites.py --check`: 953 families, 1,181 rules, 488 Python rules, 0 problems and warnings.
- `readability.py --gate`: no count above the baseline (unit-level warnings only, as at 597). `plausibility_audit --gate --callcast --unions --unions2 --puns --launder --pragmas --rwslots --argcast`: zero findings. `proto_names lint --gate`: 451 baseline disagreements, 0 new. `proto_conflicts --gate --lint`: 186 units, 175 functions / 242 sites, 0 parse errors (the train script refreshes its baseline).
- `reloc_audit --gate`: 55,591 call relocations compared, 0 wrong, 2 unresolved skipped. `name_audit`, `name_dupes`, `name_truth`, `return_audit` (0 new), `defuse_check` (0 conflicts, 0 stale) all `--gate`: pass. `eol_check 8f57ca02eb`: 183 files, 0 wrong. Data tables, binding index and script-command index `--check`: clean.
- `ninja protos lint literals data reloc defuse` (needs `build/verify.json`, copied from the full report): literal audit 5,875 distinct literals, 0 mismatches; lint 586 files, 0 findings. Full `ninja`: `SLUS_216.21 sha1 3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb OK` and `loadable image sha1 9203646d9aa48ff24eb4ba4b328b02df468a9483 OK`.
- `pytest -q tests`: 1,699 passed, 5 skipped, 16 subtests passed (547 s).

Not run here (the parent's train gate does them): progress snapshot refresh, linked-image release checks, publication.

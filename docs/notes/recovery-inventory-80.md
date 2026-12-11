# Recovery inventory 80: r5-tools2: parameter-name tooling (T3), review tooling (T4) and the copyable parameter names applied (R5-P's mechanical part)

epyc scratch `~/p3decomp/r5t2`, podman `localhost/p3decomp-ci`), from `p3fes-complete` `1184e4ec1b`. Inputs: <worktree> sections 2.4, 2.5, 2.9, 4 (T3, T4), <worktree>. Nothing is merged or published.

## What was built

| tool | what | tests |
| --- | --- | --- |
| `tools/review_dossier.py` (T4) | per name: identity, registry class + evidence, every ledger row, signature / header comment / callees and callers with class and verdict, C strings, retail strings, struct fields and globals, body; retail callers and callback registrations (`kwlnTaskCreate(arg 3)`), P4 twin pair(s) + P4 name + P4 C body, the function-run profile of every `profile.tsv` under <worktree>, a table of where each word of the name is witnessed, neighbours, `--truth` (name_truth findings), prior proposals / reviews that cite the address; sets `upstream-unreviewed` (722) / `known-wrong` (9) / `provisional` / `upstream` / `all`, `--group`, `--file`, `--split K/N`, `--template`; `verdict` validates a verdict TSV and appends `name addr verdict confidence batch [-> new (evidence)]` rows to `config/name_reviewed.txt` and writes `tools/rename.py` plan entries for the `wrong` / `partly` rows with a replacement | `tests/test_review_dossier.py` (26) |
| `tools/proto_names.py` (T3) | copies parameter names between the declarations of one function (libclang, both arms, grouped by USR, block-scope externs included), classes `copy-from-declaration` / `partly-named-elsewhere` / `none-named-elsewhere`; `report [--tsv]`, `apply [--write] [--partial]`, `lint [--gate|--update|--init]`; `ninja protonames` | `tests/test_proto_names.py` (22: insertion shapes, decisions, token proof, view rewrite, a libclang end-to-end on a synthetic tree) |

Docs: `docs/naming.md` ("Review dossiers and verdict rows"), `docs/CONTRIBUTING.md` (gate row), `AGENTS.md` (gate line), module docstrings. `configure.py` gets the `protonames` ninja target. T4 was usable at the first commit (<worktree>), <worktree> is the frozen snapshot the reviewers use.

## T4: how the 722 + 9 reproduce, and the design choices

* `list --set upstream-unreviewed` = 722 (battle 199, engine 79, field 250, uicalpers 194; the readability census says 722 too), `known-wrong` = 9, `provisional` = 1,099 registry names. The set rules are the ones of `tools/readability.py` (`upstream-map` and no `right` as the LAST ledger row; the last row of a name is its verdict). The engine 79 are `libc_core.c` (42) and the other SDK-named upstream names (they have a definition in `src/`, so no name is "nounit" today; the group exists for names the map carries without a definition).
* A dossier lists what a reviewer can cite and never says right or wrong; the `kinds` line names which independent evidence kinds exist (body, callers, callees, strings, p4-twin, trace, unit-assert) so the "two kinds" rule is quick to check. The earlier proposals / reviews that cite the address come last and `--no-prior` hides them (the reviewers' discipline: form your own reading first).
* The ledger writer refuses what the gates would refuse later: a provisional name (its ledger row is `tools/provisional.py`'s), an unknown / placeholder name, an address that disagrees with the registry, `right` with `low` (that is `unverifiable`), too short an evidence statement for right / partly / wrong, a repeated name. Parallel reviewers keep their own verdict TSV and one run of `verdict` per TSV appends them on the merged tree (three branches appending to one ledger would conflict).
* Inputs that are not in a batch worktree (the untracked twin map `build/grandfathered_twins.json`, the Persona 4 checkout, the retail image) are found by fallback on the owner's PC: the main worktree's twin map, `Persona4-Decompilation/build/DecompUpstream2`, and the main worktree's linked image when its SHA-1 is retail's. A missing input shows as "not available".
* Known limits: callers / callees are source identifier references (a call through a function-pointer table shows as the table's owner; the retail callers line covers the bytes); the P4 body needs a `// FUN_` marker in the P4 checkout; the trace profiles key by address ( profiles, same address = same function); "never ran" is a lower bound (a static helper inlined into its caller has no counter).

## T3: the numbers and the rules

Census cross-check: the tool's own count of nameless / placeholder prototype parameters is **683 = 339 `param_ph_proto` + 344 `param_unnamed_proto`**, exactly the census (the first version, which parsed with `PARSE_SKIP_FUNCTION_BODIES`, mistook definitions for declarations: libclang reports `is_definition` false then; bodies are parsed now).

| | declarations | parameters |
| --- | ---: | ---: |
| copy-from-declaration (every nameless parameter has a real name in another declaration or the definition) | 292 | 520 |
| partly-named-elsewhere | 3 | 10 (3 copyable, 7 not) |
| none-named-elsewhere | 75 | 153 |
| **applied** (`apply --write --partial`) | 243 functions in 62 files | **523** (ph 249, unnamed 274; 469 `exact` types, 54 `compatible`; 501 from a definition, 22 from another declaration; battle 122, engine 118, field 127, uicalpers 156) |

(The inventory's heuristic said 534 copyable sites; it only asked that some declaration have some real name. The tool copies a name only when it is certain, so it finds 523 and says why for the rest.)

Rules: same number of parameters; per-parameter type `exact` (same canonical type) or `compatible` (both pointers, both integers, both floats: a `u32` where the header says `u16`, a `void *` where it says `Foo *`: one parameter declared two ways; `--strict-types` takes only `exact`); the definition's real name wins over the declarations' names, two different real names without a definition are a `conflict` (nothing is copied; 3 are left: `FUN_0016dba0` index / socialLink, `RpClumpForAllAtomics` clump / collisionWorld and data / param); never a C keyword, a type word, a typedef, an enumerator, a macro of the tree, the function's own name, or a name another parameter of the list has; definitions are never edited; vendor trees (`src/rw` ...) are only a source; an unnamed parameter of an SDK-named function is left alone (readability does not count it). Edits are bytes at libclang's extents (line endings kept; `u8 [4]`, `void (*)(int)`, `const f32 (*)[4]` are named inside the declarator) and each file passes a token diff proof (only inserted identifiers, or a placeholder replaced by one) before it is written.

## What was applied (commits)

| commit | what |
| --- | --- |
| `c3bdf91b8c`, `f353629f3c`, `ab41a25451` | T4 and its follow-ups (fallbacks for the untracked inputs, utf-8 output, `--truth`) |
| `22b538bb77` | T3 tool + tests + docs + `ninja protonames` |
| `a9967ecc30` | the 523 names in 62 files (10 headers, 52 `.c`), `config/proto_names_baseline.txt` |
| `2e43b8ba3c` | readability baseline lowered (`param_ph_proto` 339 -> 90, `param_unnamed_proto` 344 -> 70; estimated effort 401 -> 398 h), `docs/readability.md` regenerated |
| `16008c4c..` | `apply` keeps `config/retail_view_allowlist.txt` in step: a retail view line is matched by its declaration TEXT (`tools/proto_conflicts.py`), so naming 8 view declarations made their lines stale and the protos gate fail (first gate run, see below); the lines now carry the new text; CRLF restored in `AGENTS.md` / `docs/CONTRIBUTING.md` |

The regenerated `docs/readability.md` also shows two numbers that moved for a reason other than this batch: first-party headers 219 -> 218 and battle lines 103,860 -> 103,834: the committed document was generated at the merge and not refreshed at (the baseline JSON the gate reads was unaffected: only the two param totals fell, "2 totals fell"). Whoever merges after other r5 batches: re-run `python tools/readability.py --update --write-docs` on the merged tree (the baseline merge conflicts are mechanical).

## What is left (and where the lists are)

* <worktree> (`python tools/proto_names.py report --tsv ...`): **160 parameters** in 78 declarations of 74 functions that no other declaration names (90 placeholder-named, 70 unnamed; the R5-P proposer's list: file, line, function, position, type), led by `sfl_card.c` 23, `mdlManager.c` 14, `h_camp.c` 12, `mdlEffect.c` 12, `y_misc_callees.h` 11, `h_cutin.c` 10. Only 9 of the 74 functions have a P4 twin, so the P4 names do not help much here.
* `config/proto_names_baseline.txt`: **761 positions of 522 functions where two declarations give two different REAL names** (`Comu_DateMatchesOrCondition`: header `(month, day, targetMonth, targetDay)`, definition `(majorNo, minorNo, targetMajor, targetMinor)`; `AfPackUpdate` pack / work ...). That is a readability finding the census does not count: one of the two is wrong or says another thing. The tool does not touch them (which one is right needs a reading); `lint --gate` only forbids new ones; `lint --update` drops fixed ones.
* A candidate follow-up (not done): when the definition's names are themselves placeholders (`param_ph_def`, 32), naming the definition's parameters would let `apply` name every prototype of that function.

## Gates (epyc `~/p3decomp/r5t2`, <worktree>; epyc logs are UTC, the batch's clock is EST = UTC-5)

First run (tree `2e43b8ba3c`, 09:44-10:12 EST): verify status-identical against the published `merged584.json` (14,049 functions, 0 status differences, 0 `normalized_diff` differences, MATCH 8,238 of 8,245), reloc, name_audit / name_dupes / name_truth, return_audit, defuse, plausibility (all flags), `proto_names lint --gate`, readability, link_report, both checksums (`SLUS_216.21 sha1 3929cd7c... OK`) and progress passed; **`ninja protos` / `proto_conflicts --gate --lint`, the eol check (2 files with LF lines in CRLF files) and `tests/test_proto_conflicts.py::test_the_tree_is_at_or_below_the_baseline` failed**: the retail-view allowlist (above) and the CRLF lines. Fixed in `16008c4c`; re-run of those three: rc 0, 0 wrong line endings, 98 passed.

Final full run (tree `e8fad9674a` = `16008c4c` + `ab41a25451` (T4 `--truth`) + the `--files` fix and these notes; 15:20-15:48 EST):

| gate | result |
| --- | --- |
| `verify.py` full vs the published `merged584.json` | 14,049 functions, **0 status differences, 0 `normalized_diff` differences**; first-party MATCH 8,238 of 8,245, 0 COMPILE_ERROR |
| `reloc_audit --gate` | rc 0 |
| `name_audit --gate` / `name_dupes --gate` / `name_truth --gate` | rc 0 each (name truth: no finding beyond the baseline of 9) |
| `return_audit --gate` | rc 0 (0 new) |
| `defuse_check --gate` | rc 0 |
| `ninja protos lint literals data reloc defuse` | rc 0 |
| `proto_conflicts --gate --lint` | rc 0 (after the view-line fix) |
| `eol_check 1184e4ec1b` | 75 changed files, 0 with a wrong line ending |
| `plausibility_audit --gate` with `--callcast --unions --unions2 --puns --launder --pragmas --rwslots --argcast` | rc 0 |
| `proto_names lint --gate` (`ninja protonames`) | rc 0: 0 copyable, 761 disagreements all on the baseline, 160 with no name anywhere |
| `ninja readability` | rc 0, no count above the baseline (`param_ph_proto` 90, `param_unnamed_proto` 70) |
| `pytest tests` | 1,489 passed, 4 skipped, 12 subtests passed (7 min) |
| `gen_game_ids.py --check` | rc 1 on epyc only: it needs the game ISO (as in every batch since provisional-1) |
| `configure.py --force-split` + `ninja` | rc 0, loadable image sha1 `9203646d...` OK, `SLUS_216.21` sha1 `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb` OK |
| `link_report` | 258 candidate units, 258 eligible, 0 not linked; 9,396 functions from C, 3,797 from retail's bytes (3 demoted by the link checks): unchanged |
| `progress --check-dir` | game code 99.79% (8,238 of 8,245 functions), whole executable 74.80% |

## For the owner / parent

* The retail-view allowlist is a "may only shrink" list: the rewrite changes the `view` text of 8 existing lines (function | file unchanged), adds none.
* `ninja protonames` is a new gate (needs python clang, like `ninja readability`); the baseline is a debt list, not an approval.
* The P4 twin's parameter names were NOT used as a source (a different game's declaration is evidence about a name, not a copy source).
* Orpheus references: parameter names of prototypes are not identifiers any other repository reads; nothing to grep.

# Recovery inventory 121: rerev3-apply: the four HIGH re-review verdicts

Batch `rerev3-apply`, (epyc checkout `~/p3decomp/rerev3-apply`). Input: <worktree> and `rerev3.md` (reviewer rerev3, 12 Dec 2026, read against green). Base: a work branch `74051aeb94`, then green (`p3fes-complete` `d2b9fbd9b5`) merged in before the final gates (`2b29ab22`, a clean automatic merge; only `docs/readability.md` and `progress/metrics.json` differ between the two).

## What was applied

| Row | Old (in the tree) | New | Sites | Commit |
| --- | --- | --- | --- | --- |
| `BtlEnemyData.flags` 0x20 (#593 / a9 R-K07) | `BTL_ENEMY_FLAG_WEAK_ATTACK` (provisional macro) | `BTLENEMY_FLAG_ATTACK_SCALE_75` (enumerator of `BtlEnemyFlag`, `datUnit.h`) | 1: `datCalc.c` `datCalcCalcDamage` | `15927c6f` |
| `CalendarTimeChgWork.state` 2 (#737) | none: `case 2:` | `CLND_TIMECHG_STATE_FADE_IN_LABEL` | 1 case label | `e175cf6e` |
| `CalendarTimeChgWork.state` 6 (#741) | none: `case 6:` | `CLND_TIMECHG_STATE_RAMP_LOWER_ROW_ALPHA` | 1 case label | `e175cf6e` |
| `CalendarTimeChgWork.state` 8 (#743) | none: `case 8:` | `CLND_TIMECHG_STATE_FADE_OUT_BEFORE_TIME25` | 1 case label | `e175cf6e` |

Further commits: `2b29ab22` merge of green; `4720776e` data-tables docs regenerated (line anchors only).

### Enemy flag (promote under a9's spelling)

- `include/Main/Battle/Data/datUnit.h`: `BTLENEMY_FLAG_ATTACK_SCALE_75 = 0x20` is the first enumerator of `BtlEnemyFlag` (a9-walkfix's spelling and place; integ601 had removed it in favour of the provisional macro). The enum's header comment now says what the bit does: the physical or magic attack term of an enemy attacker is multiplied by 0.75f, not a weakness hit, not a base-stat edit, not 75% of the final damage. The `#define BTL_ENEMY_FLAG_WEAK_ATTACK 0x20` with its `// Provisional name:` tag is gone.
- `config/enum_sources.txt`: the `BTL_ENEMY_FLAG_WEAK_ATTACK` row is removed (not rewritten as an `inferred` row: the spelling changed, so `provisional.py promote`, which keeps the name, was not the tool). `provisional.py check`: 537 → 536 constants, 0 problems; `docs/provisional-enums.md` regenerated.
- `src/Main/Battle/Data/datCalc.c:2052` uses the enumerator (`flags & BTLENEMY_FLAG_ATTACK_SCALE_75`). Only user of the bit; one site, as the review says.
- Added a scoped enum rule so the bit cannot silently return as a literal (the review's note that `r5e3-enemyflag` only scans `BTL_ENEMY_FLAG_` macros): family `rerev3-enemyflag-attack-scale` (`values: BTLENEMY_FLAG_ATTACK_SCALE_75=0x20`, `include: Main/Battle/Data/datUnit.h`) and rule `rerev3-enemyflag-attack-scale` (`kind: flagbits`, `member: flags`, receiver `gBtlEnemyDataTable[...]`, file `datCalc.c`, function `datCalcCalcDamage`), appended to `config/enum_rules.txt`. Proof: with the literal `0x20` put back into a scratch copy of `datCalc.c` (`--src`) the rule finds exactly 1 site (`datCalc.c:2052  0x20 -> BTLENEMY_FLAG_ATTACK_SCALE_75`); on the real tree it finds 0. The local `tableFlags` poison selector (`r5e1-enemyflag-poison`) is not extended.

### Time-change states

The three names did not exist in the tree (the review's `current` column is the withheld proposal, as `rerev3.md` says), so they are three new plain enumerators (HIGH: no tag, no registry row), not renames:

- `CalendarTimeChangeState` (`src/datCalendar.c`) gains `FADE_IN_LABEL = 0x2`, `RAMP_LOWER_ROW_ALPHA = 0x6`, `FADE_OUT_BEFORE_TIME25 = 0x8`, each with a one-line comment of the numbers the review derived (cutoff 204, 153, 102, 51, 0; vertex alpha 25 .. 255 by tick 10 held to tick 20; cutoff 25 .. 255 over ten updates then state 9).
- The three `case 2:` / `case 6:` / `case 8:` labels of `clndUpdateTimeChgDrawTask` use them (the extent was bounded by `// FUN_001868F0`; the day-parts switch in the same file has its own `case 2/6/8` and is untouched). The existing rule `med-ui-timechg` (`enum:` rule over the enum) now covers the three values; `enum_sites.py --check` reports 0 problems and `--list med-ui-timechg` 0 remaining sites.
- Comments stating the direction: the enum gets a block comment that the `alpha` argument of `clndDrawTimeChgLabelUpper/Lower` is `campD8DrawSprite`'s `alphaCutoff`, subtracted (saturating) from the vertex alpha (`h_cutin.c:1870-1881`), so a falling cutoff fades IN and a rising one fades OUT; the header comment of `clndUpdateTimeChgDrawTask` says what states 2, 6 and 8 do and that the US lower crops are fully transparent (the review's caution: no claim of a visible lower caption). No comment in the tree stated the old wrong direction (the wrong names had been withheld, so they never reached the source or the registry); the historical batch notes (`recovery-inventory-120.md` etc.) are not rewritten.

## Not converted (and why)

- `work->state = 2;`, `work->state = 6;` and `work->state = 8;` (stores, in `WAIT_SPRITES`, `SLIDE_IN` and `HOLD`) stay numeric, like the stores of every other state of this task (`work->state = 1/3/4/5/7/9/0xa/0xb`): the review approves only the switch labels ("scope the three names to the `CalendarTimeChangeState` switch ... No other sites approved"). `if (work->targetValue == 8)` stays: it is a time (`CALENDAR_TIME_DARK_HOUR`), not a state.
- The helper parameter `alpha` was not renamed (not one of the four rows); the enum comment explains it.

## Ratchet

No ratchet correction: nothing was reverted to a literal and no count rose. `readability.py --update` lowered `enum_provisional` 2,059 → 2,058, `enum_provisional_defs` 537 → 536 (the flag), `magic_key` 272 → 271 (identity `F:CalendarTimeChgWork.state`, 3 sites gone) and `magic_site` 2,884 → 2,881. No `--rekey` was needed: the old identities vanish, the new names are not counted constants. Baseline, identities and `docs/readability.md` were regenerated without `P3_RETAIL_ELF` after the merge, to match's own regeneration (which dropped the "Unit boundaries against retail" section).

## Gates (epyc, `p3decomp-ci`, tip `4720776e`)

All gates passed (`failures=0`, 13:30-13:53 UTC); the table is that run (`build/gates-rerev3.sh`, in the checkout).

| Gate | Result |
| --- | --- |
| full `verify.py` vs `merged601.json` (newest) and `merged600.json` | 14,049 addresses both sides, identical row set; status, `normalized_diff`, `obj_size` differ in 0 rows (only the `\` / `/` file-path spelling differs, as for every epyc run); 8,238 MATCH first party, 7 NONMATCHING; no compile error |
| `provisional.py check` / `enums --check` | 844 names, 166 fields, 536 constants, 0 problems / up to date |
| `enum_sites.py --check` | 954 families, 1,182 rules, 488 Python rules, 0 problems, 0 warnings |
| `readability.py --gate -j4` | no count above the baseline |
| `proto_names lint --gate` | 451 disagreements, 0 new |
| `name_audit`, `name_dupes`, `name_truth`, `return_audit`, `defuse_check` (`--gate`) | pass (return_audit 0 new; defuse 0 conflicts) |
| `plausibility_audit --gate --callcast --unions --unions2 --puns --launder --pragmas --rwslots --argcast` | 0 findings |
| `reloc_audit --report build/full.json --gate` | 0 wrong |
| `eol_check 74051aeb94` | 13 changed files, 0 wrong line endings |
| data tables / binding index / script commands `--check` | clean (data tables were stale after the first edit, regenerated in `4720776e`) |
| `ninja protos lint literals data reloc defuse`, `proto_conflicts --gate --lint`, full `ninja` | pass; `SLUS_216.21` sha1 `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb` OK, loadable image `9203646d9aa48ff24eb4ba4b328b02df468a9483` OK |
| `link_report` | identical to integ601's (258 candidates, 9,396 functions from C, 3,797 from retail bytes) |
| `pytest -q tests` | 1,699 passed, 5 skipped, 16 subtests passed (540 s) |

The first full gate run (tip `e175cf6e`, before the merge) caught the stale data-tables pages and was stopped (my own container) when turned green; the run above is the repeat on the merged tree.

## For the next train

- Conflict-prone generated files, all regenerated here (take the tip side and regenerate): `config/readability_baseline.json`, `config/readability_identities.txt`, `docs/readability.md`, `docs/provisional-enums.md`, `docs/data-tables-{ai,battle,executable}.md`.
- `config/enum_rules.txt` gains 15 lines at the end (pure addition).
- Every other file: `datUnit.h`, `datCalc.c`, `datCalendar.c`, `config/enum_sources.txt` (one row removed).

## Orpheus references

`git grep -w` of `BTL_ENEMY_FLAG_WEAK_ATTACK`, `BTLENEMY_FLAG_ATTACK_SCALE_75` and `CLND_TIMECHG_STATE_*` on Orpheus `origin/main` `e39299a78c` (excluding `parked` and `third_party`): no references.

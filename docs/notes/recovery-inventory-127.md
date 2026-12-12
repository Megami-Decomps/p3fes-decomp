# Recovery inventory 127: Walk 6: battle, field and event joins

Base: (`6d26ba971a`), US disc, Reviewed all nine Stops against the readers before comparing the proposals. **7 accepted, 2 edited, none held.** The checks below are static. No gameplay observations, name promotions, ABI edits or patches to retail data. No identifier changes for Orpheus to migrate.

`aa3b9aea` corrects comments line for line, retaining source anchors and the existing field/type names. `e119836a` adds [three examples](../modder-joins.md), generated [coordinates](../data/modder-joins.tsv) and checks. The [binding guide](../bindings.md) points to the new paths.

| Stop | Verdict | Evidence and scope |
|---|---|---|
| W6-02a | Edit | `btlVoiceSelectAnalyzeLine` indexes ten affinity elements. Multiple eligible weaknesses select a navigator-specific override, not a track common to both. `btlVoiceStartAnalyzeVoice` uses an AFS track ID; no subtitle or playback claim. |
| W6-03a | Accept | `K_FldDungeon_GenerateLayout` counts occupied cells, not placements. The footprint writer can add four cells for one 2×2; the inclusive test, start check and exit count can force another layout. No outer retry bound. |
| W6-04a | Accept | [Medicine](../modder-joins.md#medicine): 15 Journey item references to skills 400 and 401, two HP effect/power sites. `datGetSkillCardRecord` and the battle/camp consumers distinguish item and skill IDs. Physical references don't imply availability. |
| W6-05a | Accept | [Desk study](../modder-joins.md#desk-study): 13 links from proc 112 to 122 and event 829 variant 2, including both award records and six condition targets. Not a promise both awards run. |
| W6-05b | Accept | `evtCustomEventUpdateParamUdTask` checks the event play flag through `config[1]` apart from mode and roll filters. Mode 1 rejects Persona stats, not social stats. The desk records themselves are mode 0. |
| W6-08a | Accept | `btlFadeAllowsBattleTransition` returns 1; EC setup can fail. Four delay states precede battle creation. UnitCreate and boss Start drive the fade separately. |
| W6-09a | Edit | [Monorail](../modder-joins.md#monorail-timer): 46 rows. Verified one BF digest across seven packs but seven different hit digests. 005 and 007 are worked hit examples, not exclusive: 006 row 1 also selects proc 13. COMM 166 may divert before 487. IF jumps when the VM result is **not** 2. |
| W6-09b | Accept | Field states 29 and 30 distinguish timeout without a battle task from timeout after a field battle. Non-timeout hero defeat in state 15 starts the shared script directly. |
| W6-09c | Accept | `btlCheckBattleEnd` checks zero seconds before scanning live units. `btlCanReviveOnDefeat` tests the clock again; loss need not mean a wipe. |

## Reproduction

`tools/gen_modder_joins.py --check` verifies source and dispatch anchors, index coordinates and the public digest offline. `P3_RETAIL_ELF` adds the executable checks. `--iso` recomputes the full index and both [digests](../data/modder-joins-summary.tsv). The prior 291 rows are unchanged; 17 + 13 + 46 new rows bring the total to 367. Decoded powers, amount buckets, seconds and generic arguments are excluded from public fields; only `--details` writes them under ignored `build/`. No message text or asset export. Focused pytest: 10 passed and 2 skipped without retail inputs; 12 passed with ELF and disc, including offline one-byte drift checks.

## Gates on epyc

- `verify.py` against the baseline report: all 14,049 (file, address, status) tuples identical, 10,247 MATCH, 3,800 NONMATCHING and 2 STUB. First-party: 8,238 MATCH, 7 NONMATCHING. No wrong relocation targets.
- `configure.py --force-split`, `ninja -j4`: loadable `9203646d9aa48ff24eb4ba4b328b02df468a9483` and SLUS `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb` both OK. 258 eligible units, 9,396 functions from C, 3,797 from retail including the same three library demotions. Progress and README check passed.
- Readability: no count above baseline; unit warnings are advisory. Name audit: no new findings (6 on the debt list; P4 body/weak comparisons skipped, no P4 checkout). No registry or baseline changes. Duplicate gate passed. Protonames: 451 baseline disagreements, 0 new, 0 copyable.
- Plausibility passed including callcast, unions, unions2, puns, launder, argcast, pragmas and rwslots. Defuse: 0 conflicts or stale entries. Return audit: 0 new. `ninja protos lint literals data` passed: 0 decomp lint findings, no literal mismatches, 367 data tables checked without problems. The prototype report still lists 85 calls with no prototype in 22 units; no declaration changes here.
- Data pages current (1,288 rows); binding check passed (919 slots); disc joins check passed (367 rows). EOL and whitespace checks passed against.

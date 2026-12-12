# Recovery inventory 94: Walkthrough fixes and data-table index (a6walkfix)

a work branch started from green 593 (`00bb3aec7f`) and merged green 594 (`a24935d3aa`) before final gates. Review: `names/a6rev-walkfix.tsv` and `.md` against `names/a6-walkfix.tsv`, plus `names/a6-data-tables-doc.md`. The `final` column wins. This is a source/readability change, not a new gameplay run or a claim that the original source spelling is known.

## All 66 uncovered Stops

40 ACCEPT + 25 EDIT + 1 REJECT. **54 implemented** (31 comment, 2 scoped name, 9 magic/size, 5 type/layout, 7 index), **2 comment-only in place of names**, **2 KEEP**, **4 LOW list-only**, **1 ABI hold**, **1 failed MATCH trial**, **1 trial not approved to land**, **1 rejected**. The separate coverage and prior-review corrections below are not extra uncovered Stops.

| Stops | Disposition |
| --- | --- |
| K04.02, K04.04, K06.03, K07.04, K07.05 | Separate kind from outcome, exclusive hit-count upper bound, formula context and HP/SP channels, guard return vs survival, and local multipliers. Keep measured scheduling notes. |
| S03.02, S04.03, S08.01 | Header sum includes unassigned byte; mode priority and fixture-only trailer offsets; day-2 START override and load vs later field repair. |
| A02.06, A05.03, A06.01, A07.01, A07.02, A07.04, A08.04, A09.02, A09.04 | Encounter intercept, inclusive weighted draw, instruction PCs, fall-throughs and native returns, different selection lists, selection flag writes and unchecked empty paths. |
| F01.01, F02.04, F02.06, F03.03, F06.01, F06.03, F07.01, F07.05, F08.01, F09.06, F10.05, F10.06, F12.01, F12.03 | Fusion entry, descriptor copy, payloads, picker, both fallback searches, definition vs instance data, stat layers, signed rank divisor, confirmation, accident carry, session flags and link EXP. Kept's `unused` names in the one merge conflict (`datPersona.c`). |
| A03.03, F06.02 | In `btlAICommandSetUnitAction` only: `baseActionId` → `charId`, `actionId` → `procedureOrGroup`, `actionWord` → `packedTargetCondition`. `party` in InParty and both PickResult helpers and `partyIds` in FuseNormal → `ingredientIds`; sync the two `fclFacility.c` prototypes. Local/parameter scope via `tools/txn.py` with token counts and explicit paths. No registered symbol, provisional tag or field renamed. |
| K03.04, K08.02, A01.02 | Six cost/error banner IDs, skill-name base plus Raging Tiger and both decoder sites, four order continuations. No change to the DIZZY check or the skill-name mask. |
| F01.04, F05.02, F07.03, F08.02, F09.02, F11.02 | Context size and initial state, greeting only (shop 7 remains provisional); rule count and masks; level-zero learning and empty instance slots, not a global zero-skill rewrite; signed inheritance arithmetic; three confirmation copy/clear sizes; registration definition load and two masks. |
| K01.02, S01.01, A02.03, A05.02, F08.05 | `const DatCalcRecipeRow*` result and six readers (mutable global, scoped pragma); roster layout assertions only; actual `u32(void)` event callbacks and START; typed eight-byte AI fallback extern, no storage; use the existing RenderWare declaration throughout the Fcl aggregate. |
| K02.01, K06.02, A04.01, A04.02, A06.02, F02.01, F06.04 | [Index](../data-tables.md): eight descriptors, AICALC power slots and AI banks, predicate/pick dispatch, COMM, fusion templates and biased pair reads. No new initializer or rebased symbol. |
| K03.07, K04.03 | Comment only. Skill `baseValue` carries a mask or zero; other producers/overlays unproved. The reviewer explicitly withheld the meaning of outcome 2. Per parent, no number-only `BTL_HIT_OUTCOME_02` without a reviewed provisional rationale. Keep the four tests numeric (593: `btlTarget.c:3236,3282`, `datCalc.c:2521,4614`). The existing hitoutcome rule would also rewrite `datCalc.c:4874` in `datCalcRollStumbleOnMiss`: same domain, pending review. No new rule coverage there. |
| K05.03, K08.04 | KEEP documented full-word returns in `datScript.c` and extra live register at the old-style unusable-message call. Neither is a new ABI prescription. |
| K03.06, A08.05, F07.02, F06.05 | LOW, list only. Action +0xcb[1]/+0x47a[10], selection +0x3d..3f and positive flag semantics need readers/traces. Persona +5/+0x2c/+0x30 copy/reset does not prove a use or padding. Pair arithmetic is known, not the three physical extents; need relocation, neighbor and maximum-index evidence. |
| F09.05, A06.03 | Hold Fcl message ABI pending all 82 call lines. REJECT homogeneous COMM `u32(void)`: VM stack arity is not C return type (486 is `void`). No new command identifiers from this rejected row. |
| F03.04, F10.01 | Experiments only, not in the branch; see below. |

Four `config/name_sources.txt` evidence corrections keep their classes: `gDatScriptTierPower21` (20 halfwords; index 20 outside payload), `gBtlAiDefaultCommand` (first word `0x80000064`, target condition zero), `datCalcCalcDamage` (HP/SP, not physical/magic), `datCalcRollHitCount` (unequal increasing maximum exclusive).

## Coverage corrections and site checks

* K01.05 overturns `r5erev-e1:814–817`. The outer `calcState` cases are TARGET 3, READY 5, ANALYZE 7 and AUTO 8. The absent-task fallback is READY. Inner ATTACK/SKILL/ITEM and MoveHome command IDs are unchanged. Reused battle's shared `BtlMenuState` via `16d689ab2c` (cherry-pick `630d6264ef`). Tier-B battle owns the `BtlMenuTask.state` polls and stores, including rows 545–549; this batch does not apply them. No sitesfix site changed. `r5e1-cmd-local` now selects only MoveHome's local `commandId`. Replacing just the four outer labels and the fallback by literals in scratch and rerunning the three rules reproduced both files byte for byte.
* K09.05: after HAS_UNIT, Battle mask 0x10 gates HP/SP and negative PC flash, 0x20 gates status changes. Nonzero `baseValue` applies buffs outside both. Comment only, not a change to tier-B masks.
* A08.03: `btlSkillGetUnusableReasonCommand` now provides a real `BtlTargetSelection`, not a 0x3a-byte prefix. Assert size 0x40 and count/selected/flags offsets 0x38/3a/3c. Retail frame 0x70 at 0x2e4430; argument SP+0x30 at 0x2e4494, call at 0x2e44a0, count read SP+0x68. The object fits exactly. No cast, shared prototype or NULL-policy change.
* The walkfix TSV is not a tier-B manifest. Scratch `walk.jsonl` rendered the six banner enumerators and four families/five rules. Final reconciliation 24 records = 22 applied + two held outcome keys. Normalized the renderer's leading comma and placed the six rows in numeric order. Two selector warnings are the calc rules: the old labels were already names, and a return is not a census literal. The scratch regeneration test above covers both. Existing-rule narrowing, macros, named-to-named edits, sizes, bounds, ternaries and arithmetic were reviewed by exact source diff.
* `enum_sites --check --rows`: 7/7. `manifest_render verify-sites`: seven automatic census conversions, zero problems with manual-only census differences isolated. The before-census source stamp differs by design (pre vs post). On the combined pass the four diagnostics are F01.04 `nmSeqAllocContext` 0xe0 → `sizeof(FclCombineMain)` (gone), F07.03 two type-1 comparisons → `PERSONA_LEARN_SKILL` (one group appears) and two Slash enum tests → empty-slot macros (two disappear). The census does not count these representations alike. No other changed or missing site.

Manual proof for the non-census substitutions (rows refer to the review):

| Row | Evidence and restriction |
| --- | --- |
| K03.04 | MSG #4 offsets `73fc/743c/747c/74bc/74fc/7540` distinguish the PC/EC pairs at 0x3a–3f. All three ternaries preserved, including the EC-only DIZZY path. No mapping for cost reason 3. |
| K08.02 | `0x121f = 0x1000 + 0x21f` (Raging Tiger). The decoder compares, subtracts, then masks to 16 bits. The threshold isn't a BMD directory index. |
| A01.02 | The four `btlOrderUpdate` stores are 9/5/8/8 in the existing action-state enum. Continuation can change on entering START. |
| F01.04 | Fcl context size assertion 0xe0, initial state 1. Greeting only: shop 7 and its alternate entry 16 select CombineJourneyData. |
| F05.02 | SLUS `0x6a5410`: 67 eight-byte rows (one require, 66 unlock); both scans retain the order, declaration and limits use the same count. |
| F07.03 | Party offset 0xc0 and learn capacities 32/16 match the two record shapes. The level-zero type-1 rows name skills, whereas the zero test in the instance is an empty slot, including reset and insertion. |
| F08.02 | SLUS `0x6a48f0` is 18 × 19 signed halfwords. Column 18 also covers attr −1. Signed multiplication by 10 still precedes division. |
| F09.02 | Selection, fusion and detail sizes asserted 0xa8/0x54/0x34. The clear and both copies stay distinct; only detail backs out statGain. |
| F11.02 | `DatPersonaTableEntry.flags` is the first u16. Both masks return the original source before registration. The typed load passed the initial unit trial before the separate mask conversions. |

## Trials and documentation

`tools/verify.py` on epyc against `merged593.a4.json`: initial nine units 1,927 functions (1,925 MATCH, two NONMATCHING), zero status or normalized-diff changes. AI fallback remains `R_MIPS_GPREL16` at +0x90 in 0x2c6e30 (288 bytes); removed one obsolete argcast allowance. Voice 0x2e4430 remains MATCH, 240 bytes. The two MEDIUM experiments were run separately in the full 702-function `fclFacility.c` aggregate and restored:

* F03.04: reuse typed `fclCombineListGetPicked`, retire integer helper and declaration → `fclCombineListFindPicked` 0x3da470 MATCH → MISMATCH, normalized diff 0 → 9. Retain the original.
* F10.01: `u16 *ingredientIds` in declaration/definition and unsigned recipe `selected_values[12]` → 700 MATCH, two NONMATCHING, no differences. Review explicitly says trial only, not cleared to land. No signedness change shipped.

The five [data-table pages](../data-tables.md) apply all eight doc-audit edits. The original draft was aligned to the merged tree by statement and function VA rather than blanket offsets. The resulting inventory has 1,261 substantive + 27 navigation rows, 21 banks, 12 LOW locators, 126 navigation links, 2,355 source links in 119 files and 667 checked handler labels. No script bodies, message inventories or asset dumps.

**Refresh after source merges:** run `python tools/gen_data_tables_doc.py` then `python tools/gen_data_tables_doc.py --check`. The reviewed inputs live in `config/data_tables/*.md.in`, not in an external draft. Source anchors use FUN addresses, code tokens and explicit occurrence counts; inspect the reader if a selector fails. Both the link and visible line or range are regenerated. The generator also checks handler names, table widths and counts, navigation, COMM coverage and bank destinations. No Git history, timestamps, host paths or game files required. Before regenerating on epyc, `--check` correctly rejected all five older pages. A second run with a different hash seed was byte-identical. `tests/test_gen_data_tables_doc.py` enforces this check in the regular suite.

## Orpheus references

`git grep -I -w` at Orpheus `origin/main` `79c3f3b9e`, excluding `parked/p4` and `decomp`. **Two bump actions**: `config/mirror_zero_init.txt:4` must follow `u16 actionId` → `u16 procedureOrGroup` in `btlAIScript.c` (the `bcm_main.c` s32 rule is unrelated). `config/mirror_fixes_late.txt:161` already replaces the old voice scratch with exactly `BtlTargetSelection target;`; retire the redundant port fix. See also `docs/p3/bug-classes.md:110–111` and `M3-REPORT.md` for the port symptom, not retail corruption.

No hits for `baseActionId`, `actionWord`, `gBtlAiDefaultCommand`, `datCalcGetAvailableFusionSpell` or the four old outer command tokens. `partyIds` is an unrelated oracle field. Generic local words `party`, `command`, `special`, `values`, `unit` have 522/1,377/155/1,166/1,505 matching lines respectively; no exported name changes. AI/action and PickResult function references in maps/signatures keep their names. No Orpheus edits.

## and train notes

Clock (`date`, Fri Dec 11 2026 EST): start 22:43, green 594 merged 23:01, final verify 23:02–23:05, linked 23:14. Parent fixed the cutoff at 594. Source and headers were stable from `72094ac028`; the subsequent generator, templates, doc refresh and test did not change compiled inputs. Checks on `epyc-vps` in `~/p3decomp/a6walkfix` under `prun_pl.sh`:

| Check | Result |
| --- | --- |
| Full verify vs `merged594.json` | 14,049/14,049 functions, **0 status changes, 0 normalized-diff changes**. MATCH 10,247, NONMATCHING 3,800, STUB 2. First-party 8,238 MATCH, 7 NONMATCHING. |
| `configure.py --force-split`, `ninja -j4` | Image SHA-1 `9203646d9aa48ff24eb4ba4b328b02df468a9483` OK; SLUS SHA-1 `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb` OK. |
| Link / progress | 258/258 eligible, none unlinked. Unchanged 9,396 functions from C, 3,797 from retail including the usual three demotions. `progress --check-dir` + README passed, game code 99.79%, whole executable 74.80%. |
| Relocations / plausibility | 55,591 calls compared, two unresolved skipped, no wrong targets. All flags passed: callcast, unions, unions2, puns, launder, argcast, pragmas, rwslots. |
| Names / enums | Audit, dupes, truth and provisional passed (six existing truth findings, no P4 checkout for twin checks). 163 families / 222 file rules, 488 Python rules, zero errors or warnings, 7/7 reviewed enum rows. |
| Table docs | `--check` and the dedicated pytest (1 passed) succeeded, including the encounter selector scoped to the function and table instead of depending on the current parameter spelling. |
| Readability / prototypes | `--gate` passed at 23:26, no count above baseline. Unit warnings only; 1,227 keys / 16,038 magic sites unchanged. The raw site changes above do not lower the thresholded totals. `proto_names lint --gate` passed at 23:28 (751 existing disagreements, 0 new). |
| EOL / whitespace | 54 changed files, 0 wrong line endings; `git -c core.whitespace=cr-at-eol diff --check` clean. |

At 23:22 the parent switched this batch to the train's reduced final checklist because epyc was overloaded. The generic job was stopped during `return_audit`; return, defuse, prototype conflicts, Ninja lint/literals/data and the full pytest suite are left for the train, **not claimed as batch passes**. The train also owns the single merged `readability.py --update --write-docs` and table-link refresh. Optional `gen_game_ids.py --check` unavailable on epyc (no ISO); no generated game-ID header changed. `hitIds.h` is hand-maintained.

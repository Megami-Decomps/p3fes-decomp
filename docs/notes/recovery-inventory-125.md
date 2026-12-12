# Recovery inventory 125

Base:, `035cf54366`. [Guide](../modder-joins.md) · [Generated index](../data/modder-joins.tsv) · [Checksums](../data/modder-joins-summary.tsv). `9a008469` corrects the reader contracts (comments, header text, three source-name lines); `4c433071` adds the five guide sections, the generator, tests and generated metadata, and connects the data-table templates. Review Dec 12, 2026; apply and gates on the epyc scratch checkout `s13-walkfix5` .

Read the five source slices before the proposed fixes. Cross-checked against the US disc and executable with an independent reader. **1 accepted, 4 edited, none held.** These are static worked examples, not playthroughs. No run observations, forced states or assumptions about visit frequency. No script or asset patches.

| Example | Review | What to follow | Generated rows |
|---|---|---|---:|
| W5.3A | Edit | Elizabeth request: the physical slot, not a price tier or the cursor. Signed printed number versus slot, two quantities, help versus current versus loose camp copy; the ordinary consumable cap of 99. Keep the post-removal warning | 24 |
| W5.4A | Edit | Tired recovery: NORMAL versus GOOD, the battle dead-check order, the saved roll versus current stamina, rollover gates and overrides (modulo comparisons, not exact probabilities) | 4 |
| W5.7A | Edit | Shuffle Time: trigger, normal level window, rank action, white versus suit cards, the conditional extra Persona test (positive kill-count division, `0x2000` mode 2, match ordinal; `0x200` is a different bit). Setup copies no killCount or flags | 7 |
| W5.8A | Accept | Tactic label: raw glyphs, a separate tag interpreter for messages, one worked pointer, initial metrics and a synthetic shorter label only | 3 |
| W5.9A | Edit | Field schedule: `h_campIsSocialLinkAvailable` tests a calendar date, not NPC availability. March flag bypass, bounded zero-month probe, Talk B veto versus the FBN anchor and BF | 13 |

`tools/gen_modder_joins.py --check` checks the committed metadata offline (291 rows). `P3_RETAIL_ELF` adds the executable anchors and coordinate checks. With `--iso` it recomputes all 291 rows and both TSV digests, including the private one; the prior 240 rows are unchanged and the 51 new rows carry the `W5.` ticket prefix (24 + 4 + 7 + 3 + 13). Only `--iso ... --details` writes decoded values to ignored `build/bindings/modder-joins.tsv`. The public output admits identifiers, coordinates, record counts and digests only: public fields are an allow-list of identifier and coordinate names, so the decoded values (quantities, printed numbers, seeds, bounds, chances, levels, thresholds, averages, heights, advance widths) exist only in the `--details` output. A test checks that none appear in the public rows and that an injected `quantity=` field fails validation offline; the validator also checks each new row's coordinates against its slot, record or operand arithmetic, and a second test shows a one-byte shift of seven representative rows is rejected. No message text, raw asset dumps or hand-edited index rows. The data-tables generator validates links to the new guide headings.

## Contract corrections

Comment, header-text and source-line edits only, line for line within each of the 14 files (equal insertions and deletions); no marker, identifier or source link moved.

- Request slot: `FclShopReward.stat[]` slot roles, `FclShopRequirement` flag 0 gates consumption not eligibility; `gFclShopSlots` / `gFclShopSlotCount` carry the SLUS pointer and the 100 physical slots.
- Condition: `g_flags.h` help flags say what the code selects (NORMAL, 0) instead of GOOD; `datSetPhysicalCondition` and `btlMainInitStateCondition` comments state the real order and the NORMAL/GOOD split.
- Shuffle: `SflCardRank`, `SflCardRange`, `SflBlankRanges`, `SflSpanWeights` and `BrCardWork.enemyLevel/level` describe the suit ranks, the extra Persona test and the average/maximum levels; the picker comment separates the trigger, rank rolls and extra test, and the comments say suit cards where they said blank cards.
- Labels and fonts: tactic table comment in `bcm_main.c`; `frFontCreateTextList` is raw NUL-terminated text.
- Calendar: `DatSocialLinkAvailability` is month, day, display flag and type; `h_campIsSocialLinkAvailable` is a calendar date test (callers pass month and day); `socialLinkIds.h` no longer lists `gDatSocialLinkAvailability` among the per-link arrays; `config/name_sources.txt` reasons for `h_campIsSocialLinkAvailable` and `gDatSocialLinkAvailability` corrected. Names kept; a rename needs a separate reviewed list.
- Reviewer-agreed factual fix: `sflRootStoreSetupParams` copies only `level`, `enemyLevel` and `requestCode` (not `killCount` or `flags`), and only code `0x1d5` also looks for Pixie in the hero stock. The function comment, the provisional-name tag in `sfl_root.c` and the `config/name_sources.txt` registry line (why/unsure/missing) now say so. The name stays **provisional**: `SetupParams` may suggest a full copy, and a retail symbol or a trace of the three requestCode paths is still missing.

## Gates

- Full `verify.py` versus the baseline report: **14,049 identical (file, address, status) tuples**, 0 removed, 0 added. 10,247 MATCH, 3,800 NONMATCHING, 2 STUB; first-party 8,238 MATCH and 7 NONMATCHING. Relocations: zero wrong call targets.
- `configure.py --force-split` and `ninja -j4`: loadable `9203646d9aa48ff24eb4ba4b328b02df468a9483` and SLUS `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb` both OK. Link report unchanged: 258 eligible units, 9,396 functions from C, 3,797 from retail, the same three library link demotions. Progress snapshot and README check passed (game code 99.79%, 8,238 of 8,245 functions).
- Readability gate: no count above the baseline (the area/total check decides; the unit-level warnings are the existing ones). Name audit: no finding beyond the baseline (6 on the debt list); P4 checkout comparisons unavailable on this host. Duplicate gate passed. Protonames: 451 baseline disagreements, 0 new, 0 copyable. Plausibility including callcast, unions, puns, launder, argcast, pragmas and rwslots passed; defuse, returns (0 new), protos, lint (0 findings), literal audit (0 mismatches) and data audit (367 tables, 0 problems) passed.
- Data-page, binding and joins checks passed (`--iso`: 291 rows, both digests). `tests/test_gen_modder_joins.py`: 10 passed with the disc and ELF; 8 passed and 2 retail-only skips without any inputs. Full pytest with retail inputs: 1,731 passed, 4 skipped, 23 subtests passed. EOL check against `035cf54366` passed.

## Orpheus references and limitations

No C identifier, prototype, layout, alias, enum, name registry entry or provisional status changed; no old names to migrate. The guide describes paths, operands and bounded static facts, not guarantees about interaction availability, awards, probabilities or save compatibility. Open items for a runtime test: whether the `0x2000` extra-Persona path is reachable and what writes it (the ordinal read is retail's, the source keeps it); a payout that does not fit under the 99 item cap; the message refresh and slot reuse after `datRemoveRequest`; a Monday Tanaka route with the veto removed on an equivalent save.

# Recovery inventory 118: med-engine: reviewed provisional constants

a work branch, 2026-12-12 06:15–07:07 EST through gates. Base `c076279b7346` (green 598 `148e2de019` + a work branch `6cf50c3c1c`), source and generated docs `18c6346913`. One epyc checkout, `~/p3decomp/med-engine`, `prun_pl.sh`. Per train instructions no readability baseline, identities or dashboard change in the batch. Regenerate the provisional index and data table links after integration.

## Scope and reconciliation

Review sheets under <worktree>. The 46 MEDIUM rows / 100 sites in `a6rev-tierb-engine.jsonl` join by prior ID to 48 decisions in `a7rev-raise-uiengine.jsonl` (e371 and e372 split). Use A7's **final** spelling and scope, not a union of the two sheets.

- **36 / 71 already raised and applied** (checked final spellings by file on the base): e73–74, 97, 100, 106, 110, 114, 120–125, 214, 241–242, 253–255, 268, 270–272, 275, 277–279, 285, 366, 371.env, 372.defaults, 418, 445, 447, 449–450. This includes the two explicit complement expressions. No duplicate aliases, no promotions of existing provisional declarations.
- **2 / 6 HIGH held for channel policy**, not MEDIUM: e364/367. The battle busy tests and AFS starts stay numeric.
- **10 / 23 still MEDIUM**: 7 / 20 applied, 3 / 3 left numeric. e370 `btlSupport.c:870` and e371.sweep `k_field.c:810` stop groups of slots at shutdown. Slot 4 has several occupants; neither the battle voice fade nor the direct ENV stop identifies the last one there. e372.param `h_snd.c:683` chooses backend class 2 under SE-with-param / stream-fade; the known voice AFS start does not establish that path.
- `r5erev-e4.tsv:38` `PSS_PAK_EXTRA_SHEET` (3 sites): superseded by A6 engine #486 HIGH. Already used three times in `psStatusSpriteInit`; the name describes an additional sprite sheet in all five archives, not its artwork. `a8rev-names.jsonl` has **zero MEDIUM rows**; the held HIGH definitions, visibility and ABI issues are not this decision.
- By agreement with med-battle, include `a7rev-raise-gameplay.jsonl` b733–736, **4 / 4 MEDIUM**, the icon view of the engine PTank plugin. Same declaration for the active count in both views. No other gameplay rows taken.

**Result: 11 typed rows, 24 literals, nine new provisional definitions and two uses of the existing tagged voice channel. Zero MATCH skips.** No LOW, numeric-candidate or accepted-key change.

| A7 | Before coordinates (lines on the base) | Reading and limits |
| --- | --- | --- |
| e51, b733–736 | `mdlEffect.c:2513,5077,5227`; `bpe_main.c:320,330,334,340` | Both views use the same PTank plugin. Bit 23 accompanies writes of activeCount, including zero and 0x80. The other three icon flags follow dimensions, white and blend writes. No isolated consumer proof. |
| e107 | `k_encount.c:399,406,432`; `y_stparts.c:4124,4405,6480,6487,6872,6931,6990` | BSE group 3 only, replacement slot 8 and the reviewed sequences. `FIELD_AND_CAMP` reflects callers, not an exclusive field encounter role. No extension to other banks or to unlisted camp calls. |
| e213, e215 | `mdlFile.c:2072,2111,2115` | Non-sentinel animation rows: mask 0x20000000 selects bank 0; the enemy branch next tests 0x40000000 for bank 1 before its cached fallback. The delayed call uses `rampFrom` as bank. No claim that an authored enemy override played. |
| e273 | `mdlEffect.c:2166` | Track mask 4 selects mode 3 only with mask 2 clear. No new name for the output assignment. |
| e284 | `h_permixefc.c:1829` | `work->transitionState` case 2 resets to zero. The nested `partySize` cases are unrelated. Owner is `h_permixefc.h` beside A7 e285, not the earlier proposed `h_maestro.h`. |
| e368 | `fclMisc.c:531`, `itfMesManager.c:2322` | Assisted message cancellation and page advance. `fclMiscCloseActiveHandle` closes an ITF assist request; `itfMesUpdateFrames` runs the voice tags on page open, whose ITF handlers start channel 2. Stop the message voice slot even on a silent page; no claim that playback is active. Reuse tagged `HSND_CHANNEL_VOICE` with the same evidence, no new alias. |

### Existing names

Joined MEDIUM final names from the four R5 sheets, A6 tier B, A7 and A8 against the tree's declarations and registry. **No engine adoption correction required.** The formerly MEDIUM untagged model macros for cached bank, effect node flags, pair mask, frame values and output mode 2 are A7 e214, e241–242, e268 and e271–272 HIGH. `HSND_CHANNEL_EVENT_ADX` is A6 engine #365/369 HIGH for file-backed streams. `HSND_CHANNEL_BATTLE_VOICE` is A7 smallnames M1 HIGH for the fade wrapper only. `HSND_CHANNEL_AMBIENCE` is HIGH in the ENV selector (e371.env); the unresolved sweep is a different site, not contrary evidence about that name. `PSS_PAK_EXTRA_SHEET` as above. The two `mc.h` motion names are A7 u871/873 HIGH. The R5 e2 `PC_HERO` through `PC_KOROMARU` concern reuse as field model IDs, not confidence in the PcIds. `NMUI_SOUND_CUE_3` reuse is A7 e277; Fcl owners and flag IDs belong to med-ui and med-field. Already tagged entries, including voice, draw-band priority and model shadow flags, retained their tags.

## Proof and gates

- Reviewed positions translated from 596 with `manifest_sites.Index`. Two e107 lines now end in `HSND_BSE_ENEMY_SIDESTEP_START` instead of `6` (A7 e106); rechecked the bank, slot, group and argument index. The other 22 applied lines are unchanged apart from line offsets. Frozen execution subset, scripts and logs: <worktree> (`plan.jsonl`, `plan.py`, `prove.py`, `gates.sh`). Original sheets unchanged.
- `manifest_render.py expect`, dry render then write with `--provisional-held`: 25/25 records (11 typed, seven scoped families and seven rules), no errors or warnings. The actual header, registry and rule outputs match preview. `enum_sites.py` selected exactly 20 automatic sites. Its unconditional `_COUNT` suffix exclusion also skips a bit named `EFF_PTANK_UPDATE_ACTIVE_COUNT`; applied those four by exact coordinates, only beside activeCount stores. No tool change. Independent byte replay: 24 substitutions plus two `hsndIds.h` includes across eight files, nothing else. `verify-sites`: 24 converted, 12 without a named census record, zero problems. `enum_sites.py --check --rows ... --raw ...`: 11/11, no rule errors or warnings.
- `provisional.py check` and `enums --check` passed. `readability.py --enum-base c076279b7346 --gate`: provisional definitions 204 → 213, uses 1,292 → 1,316. Thresholded `magic_site` 9,340 → 9,318; `magic_key` 618 → 615 (before tier C acceptance). No new caps committed.
- Full `verify.py`: 14,049 results, zero status or normalized-diff differences vs `merged598.json` and `merged599.json` after normalizing Windows path separators. `merged600.json` has the same SHA-256 as both. MATCH 10,247, NONMATCHING 3,800, STUB 2; first-party 8,238 MATCH / 7 NONMATCHING, no compile errors. No demotions. Full plausibility including `--argcast`: zero new findings, zero grandfathered.
- Force-split, ninja and both SHA-1s OK (`9203646d9aa48ff24eb4ba4b328b02df468a9483`, `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb`). Link: 258 eligible, 9,396 functions from C, 3,797 retail including the same three demotions. Progress check passed. Reloc, names, dupes, truth (P4 checkout unavailable), protos, protonames (454 existing disagreements, zero new), lint, literals, data, defuse, returns and EOL passed.
- Initial pytest found only stale source links from the two includes. Regenerated `data-tables-{ai,battle,executable}.md` with `gen_data_tables_doc.py`; `--check` clean. Full rerun: 1,690 passed, four skipped, 16 subtests passed.

## Orpheus references

No identifier renamed. `git grep -w -F` on Orpheus `origin/main` `e39299a78`, excluding `parked/p4`, found no references to any of the ten spellings in the applied subset. No Orpheus edits.

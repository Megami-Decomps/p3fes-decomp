# Recovery inventory 120: med-ui: reviewed provisional UI, calendar and data constants

Dec 12, 2026, 06:15–07:14 EST. a work branch from green 598 plus rtools4 (`6cf50c3c1c`), per the train coordinator. One epyc checkout, `~/p3decomp/med-ui`, `prun_pl.sh`. `e33f0f34` establishes the declarations, registry and scoped rules; `8a50919a` applies **186 operands in 18 C files**, refreshes the use index and regenerates four data-table pages for shifted line links. **96 new definitions**, no reclassification of existing names, no MATCH skips, no baseline commit. No gameplay run or HIGH claim.

## Review reconciliation

Line references are to the original review files under <worktree>, counting the header. The execution manifest, scripts, frozen hashes and site receipts are in <worktree> (`exec.jsonl`, `plan.py`, `all-sites.tsv`, `apply.log`, `proof1.log`).

- `a6rev-tierb-ui.jsonl`: all 82 MEDIUM inputs have a matching `prior_id` in `a7rev-raise-uiengine.jsonl`. **74** were raised and applied in A7, not new permissions. The **8** still ACCEPT-MEDIUM, A7 lines **28, 44, 92–93, 144, 161, 181–182** (u344, u414, u739–740, u876, u915, u1032–1033), account for nine operands. Replayed the A7 coordinates only over unchanged source lines. Used the revised activation latch and intro spellings, not the earlier animation or first-visit interpretations. No companion stores. `a8rev-names.jsonl` has no MEDIUM rows.
- `r5erev-e3.tsv`: 98 ACCEPT-MEDIUM constant rows, **76 applied** (including partially selected rows 763–764), 22 excluded below. #929 supplies sixteen explicit state names for zero and one. Combined: **177 operands**. The two other ACCEPT-MEDIUM rows, #921 and #923, are organizational/prototype findings, not constant approvals. #700 and #751 are RENAME, not ACCEPT-MEDIUM, and lack missing-evidence statements.

| e3 rows | Operands | Scope |
| --- | ---: | --- |
| 574–576, 582–583, 589–590, 593, 595–596 | 13 | Skill no-effect results and enemy table vs runtime unit flags. Two paired assignments have two distinct meanings and tokens per line. |
| 697 | 2 | Only the two `br_root.c` buffer-0 learned-persona message requests. Which BR_LEVEL bank is active remains unobserved. |
| 729–736, 738–740, 742, 744–749, 752–762 + 929 | 71 | Day change, time labels, Time25, HUD and five MixWord switches. Leave existing IDLE out of the new selector. |
| 763–786 + 929 | 72 | Common timer, pending-event and reversal-mail switch arms only. No state stores. |
| 824, 826 | 6 | Three positive roll-bit sites and three combined `&= 0xc` masks. The inverted `brp_seq.c` test is outside the reviewed three positives. |
| 860–861 | 5 | Bounds of the sorted Dia block in `h_campSkillBuildEntryPool` only. The local range enum avoids changing generated SkillId. |
| 869, 875, 887–892 | 8 | Shop handle, help category, three label setters and the three matching display arms. |

**Timer exceptions.** `comuTimerStepHiruSasoi` starts an event at 2 and waits at 3; applying the shared names there would be wrong. Only #765, its stop at 4, was applied by hand with a separate one-value guard. For #929 the selected starts initialize the timer and selected delays actually call `ComuTimerWork_Tick`. No delay name for the immediate AppointmentCancelEvent / LateNightEnterYourRoom dispatches, no mapping of direct field-entry waits, no lunch 0/1, no nested link-type switch.

**Excluded e3 constants.**

- #457–462, 586–588, 827 are complement spellings of existing settled flags, not provisional definitions. #828 `(u16)~PERSONA_FLAG_HEART_ITEM_ROLLED` and #862 `SKILL_SUPPORT_END - 1` have no credit in rtools4 for those expression forms; neither was respelled or tested as a MATCH claim.
- #602–604 `CHAR_0C2/3/4` are generated ID-only placeholders with no name attribution. The row says the identities are not known. Leave `btlEfficacy.c` numeric. #872 `BPE_VALUE_SLOT_RESULT` is local to `bpe_main.c` for two actual skill-result calls. The proposed `fclShopMisc.c:9252` operand is an item ID in a different context. Do not export the macro or retag its unrelated definition.
- #737, 743: reviewed name contradicts the alpha direction; needs re-review. `clndDrawTimeChgLabelLower` skips 255. State 2 decreases alpha to zero; 8 increases it to 255. #741 describes a crossfade but 4 fades away the previous lower label, 5 draws only the upper label, and 6 fades in one lower label before holding. No simultaneous crossfade established.
- #798 assigned to med-field (`g_flags.h`). #899 `NMUI_SOUND_CUE_3` raised by A7 e277, which identifies the record, not its timbre. #902 `HSND_CHANNEL_VOICE` already tagged; no numeric start sites remain. The separate stop calls belong to med-engine.

**Existing name review.** Of 39 matched pre-existing identifiers, four were tagged (`HSND_CHANNEL_VOICE`, `FCL_SHOP_LOT`, `FCL_SHOP_ROW_CURRENT`, `FCL_SHOP_ROW_DIM`). Thirty untagged exact spellings are raised by A7 UI lines 4–5, 8–11, 29, 33, 41–42, 59–60, 63–64, 88–91, 94–95, 129, 131, 149–151, 162, 169–170, 172–173, 175–176, 179–180 (some rows reuse a name). The other five are the three generated IDs, BPE macro and cue discussed above. The secondary cross-sheet join found the same cue in A6 engine and separate battle-source candidates owned by med-battle. No provisional adoption correction required.

## Exact proof and gates

- `manifest_render.py expect` and dry render with `--provisional-held`; nine new enum anchors first, then a fresh census and remap on unchanged lines. Render: 129 records = 128 applied + one checked expression (#826), no errors or warnings. Ordered inserted members by value, added the explicit bounds, excluded IDLE, split out the positive Heart Item and lunch scopes. `apply.py` independently compared all 27 active selectors to the reviewed coordinates before writing: 182 locations, plus one result-bit read and three hand masks. The separately checked lunch arm is included in the 182. `enum_sites.py --check --rows`: 99/99 identifiers OK, zero rule problems or warnings.
- #697 and #929 are below the normal census threshold (2 + 46 sites). For exact proof only, `extra.py` runs a second libclang walk accepting zero and one too. It asserts full equality to the normal census after removing only those extra literal records: +23,330 before, +23,282 after, no other differences. Standard literals 11,961 → 11,823, named 22,613 → 22,780. `manifest_render.py verify-sites build/exec.jsonl --provisional-held --before build/before-plus01.json --after build/after-plus01.json --before-ref 6cf50c3c1c` using unmodified `manifest_sites.py`: **186 approved conversions, 19 without named census records, zero problems**.
- Standard `readability.py --from-raw build/after.json --enum-base 6cf50c3c1c --gate`: passed. `magic_key` 618 → 606, `magic_site` 9,340 → 9,208; provisional definitions 204 → 300 and uses 1,292 → 1,478. `provisional.py check` and `enums --check` passed. The train refreshes the ratchet and docs on its assembled tree.
- Full `verify.py` vs `merged598.json`: **14,049 results, zero status or normalized-diff differences**, no compile errors. MATCH 10,247 / NONMATCHING 3,800 / STUB 2; first-party MATCH 8,238 / NONMATCHING 7. Relocation, plausibility (including `--argcast`), names, duplicates, truth, lint, literals, data, prototypes/conflicts, protonames, returns, defuse, EOL and progress passed. P4 checkout unavailable for body/weak checks. The initial Ninja audit needed the same full JSON at `build/verify.json`; copied and compared before rerunning. `pytest -q tests`: 1,690 passed, 4 skipped, 16 subtests passed.
- `configure.py --force-split` + Ninja: both SHA-1 checks OK, loadable `9203646d9aa48ff24eb4ba4b328b02df468a9483`, SLUS `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb`. Link report: 258/258 eligible, 9,396 functions from C, 3,797 retail including the same three external-symbol demotions. Logs: `verify1.log`, `build1.log`, `targets1.log` under the evidence path above.

## Orpheus references

No symbol renamed or ABI changed. `git grep -wF` of the 96 new names on Orpheus `origin/main` `e39299a78`, excluding `parked/p4` and `third_party`, found no references.

# Recovery inventory 119: med-field: provisional field, event and flag constants

a work branch on `148e2de019` plus a work branch `6cf50c3c1c`. One EPYC checkout, `~/p3decomp/med-field`, `prun_pl.sh`. 12 December 2026, 06:15–06:54 EST. The train merges Tier C and regenerates the baseline; no batch baseline, tooling or general rewrite-rule changes.

**139 new provisional names, 164 literal replacements in 28 C files.** Definitions carry the doubt; [the index](../provisional-enums.md) gives the evidence, what would settle it and every use. Existing enum members retain their values. No ABI changes, implicit renumbering, new flag index, or changes to state transitions, stores outside the reviewed positions, or switch order.

| Declaration owners | New definitions | Written uses |
| --- | ---: | ---: |
| Event headers (custom event phases and message sets, loader, card, editor) | 55 | 57 |
| Kosaka headers and private enums/macros (field root, resources, movement, editor, material, shadow, floor and scene range) | 22 | 33 |
| Yajima headers and local map states (including separate grid/open-field interpretations) | 37 | 44 |
| `Scene/mt_scene.h` and `comuTimerSequence.h` | 2 | 2 |
| `g_flags.h`: 22 flag IDs, one word mask | 23 | 28 |

## Review and reconciliation

Line numbers include the sheet headers. `fN` is `a7rev-raise-gameplay.jsonl`'s reference to line N of `a6rev-tierb-field.jsonl`. These are not two votes for two applications. All 188 A6 MEDIUM rows have a later field decision: 52 HIGH and 136 HOLD-MEDIUM. Applied 134 of the latter (154 sites, 133 definitions; `FLG_UWAKI_LINK_PENDING` is shared). Includes the four manual position rows `f956`, `f962–963`, `f1013`: list callbacks only, and the animation-page wrap check only. No companion edits from prose. `f494` uses the actual shared `FldShadowMode` owner in `k_shadow.h`, not the proposed unrelated C unit. Local dark-hour bounds describe only the scene test.

* **Not applied:** `f450` (`K_Footstep_Update`, one case) is a doubtful use of an existing HIGH model ID (`f449,451–453` in A6). The sound path does not prove a producer of that ID. `f850` (two flag tests) expressly says not to use the prior name, but its final name is that same `FLG_BATTLE_TUTORIAL_GATE`. The round-up title and item-transfer paths contradict the narrow reading. No replacement guessed.
* **Superseded by A7 HIGH:** A6 42, 52–53, 225–228, 437, 634–651, 655, 657, 664, 684, 687, 690, 693, 721–723, 736, 739, 741, 743–746, 751, 823, 830, 833, 836–837, 847, 869, 874. No reclassification. No A7 LOW rows or A8 (`a8rev-names.jsonl`: no MEDIUM) rows applied.
* **Flag ownership:** `r5erev-e1.tsv` 973–974 and 976–986 overlap `f858–868,870–871`; rows 975 and 987 are superseded by A6 HIGH 857 and 855/875 (`FLG_BTL_KILLED_REAPER`, `FLG_EREBUS_VOICE_SCENE_SEEN`). `r5erev-e3.tsv` 798 adds only `FLG_MASK_COMU_HERO_CONDITION_FORCED` at the setter and getter of word `0x4c` (two sites). No conversion of the reset group; no literal flag index exists here to fund a provisional index or an extra use in a mask/index check. Each new flag ID's index and bit were checked against the A7 guard and `divmod(id,32)`.

`r5erev-e2.tsv` and `r5erev-e2-rules-medium.txt`: all 40 final-MEDIUM rows accounted for below. Of the earlier proposals only five additional definitions (eight 0/1 sites) are independent of A7. The existing-untagged join found **no adoption correction**: existing names in these reviewed rows have HIGH support or only the proposed site is in doubt. This is a review-sheet join, not a conversion of every historical comment containing “medium”.

| E2 rows | Disposition |
| --- | --- |
| 15, 64, 81, 214 | Use the newer field reviews (`f454–455,502,476,491`). The collision fallback includes an empty-entry case, not just a static alias. |
| 23, 31, 76 | A6 474 / A8 T43: Answer lounge. The named Answer majors are already HIGH (E2 6–7); unnamed major 16 and ignored chunk `0x1e` are later LOW (`f975` and `f970`). |
| 62–63, 77 | A6 504–505 HIGH render flags; A6 501 HIGH `GLOBAL_MODEL` replaces `MODEL_2`. Its companion suggests `FIELD_MODEL` rather than the older generic `MODEL` for 0; no new approval of a spelling for 0 inferred. Applied `EFFECT` only to the four reviewed member tests; no local `type` tests. |
| 147, 151, 178/180/182/184/186, 192 | A6 59, 878, 881–907, 545–546 HIGH: event channel, root priority base, existing PC identifiers in model switches and script stack references. No demotions or expansions. |
| 196 | A6 43–44,47–51,56 HIGH. A7 `f52` changed the supposed floor limit to `DATAUX_DUNGEON_COMMENT_LEVEL`. |
| 203–213, 215–219, 220 | A6 477–490,492–493 HIGH. No application to additional stores of these HIGH states. E2 220: applied the root's two opening case labels only (event field read and sound/effect wait). |
| 259, 263, 264 | A6 461–462,795–796 HIGH FBN custom light, field edit and STOPPED. |
| 271 | A6 782–783 HIGH straight-first preferences. Applied the two hand-rule comparisons only, not initial stores or XOR flips. |

## Site controls and gates

Derived a held, coordinate-only subset; kept original holds and review provenance. Translated unchanged lines with `manifest_sites.Index`. For `f747` rechecked both half-open intervals: the adjacent 2 and 12 became named bounds since review. Verified each old line equals the new one after that single adjacent substitution and that the same typed `7` remains. No value-based sweep. On the stamped before census, `manifest_render.py expect` and dry-run then allowlisted `render --provisional-held`: 135 rows = 123 rendered + 12 check-only (new families without anchors or a private high-bit macro, installed manually), zero errors/warnings. Matched preview bytes before inserting manual groups and formatting by owner. The new high bits stay unsigned.

The normal census omits non-mask 0/1 literals but records the new enum names. For **site proof only** an independent in-memory `Walker` on the three affected units also collected those old literals, retaining just the eight reviewed coordinates. `manifest_render.py verify-sites --provisional-held` with this before supplement and the unmodified after census: **164 converted, 33 without named records, 0 problems**. Replayed the reviewed replacements independently on all edited C lines; only local declarations remain in the diff. The renderer and readability gate used stock, stamped censuses, not the supplement. Evidence: <worktree> (`prepare.py`, `combined.jsonl`, `zero-points.json`, `proof.py`, `regate.log`, `gates.log`).

`enum_sites.py --check` passed. The optional `--check --rows` selector diagnostic on the rendered subset returned nonzero (114/123 covered). Five hand-position names are absent from rule families (room copy/fallback, VPad list and both position-list states). Three lack a rule for the reviewed key (timer major, animation wrap, condition mask). The ninth is `fldmovepoint-assign`: adding a member to the parsed enum makes the existing Python selector offer the `AddPushPoint` store too. Left that store numeric: it is outside `f464`. Do not apply selectors broadly. No missing approved position in the exact check.

* `8c3a006e`: full verify versus `merged598.json` and `merged599.json`: 14,049 addresses, **0 status, normalized-diff or object-size changes**, 0 compile errors. First-party 8,238 MATCH of 8,245. No MATCH skips. Ninja: 258 eligible of 258, 9,396 functions from C and 3,797 from retail bytes. Both loadable-image `9203646d...` and `SLUS_216.21` `3929cd7c...` checksums OK. Linked progress check passed.
* `provisional.py check`, `enums --check` and `readability.py --gate --enum-base 6cf50c3c1c` passed. plus tooling: magic sites 9,340 → 9,216, keys 618 → 601; provisional definitions 204 → 343, uses 1,292 → 1,456. These counts precede the Tier C exclusions. Raw nontrivial literals 11,961 → 11,805. No credit from the extra before points: the ratchet reads the real source diff.
* Plausibility including `--argcast`, `proto_names` (454 baseline disagreements, 0 new), relocation, names/dupes/truth, return, def-use, proto conflicts, lint, literals, data and EOL passed. Name audit lacked the optional P4 checkout. First Ninja audit invocation expected `build/verify.json`; repeated all six targets successfully after putting a byte-identical copy of the full report there (`ninja-recheck.log`).
* `python3 -m pytest -q tests`: 1,689 passed, 4 skipped, 16 subtests passed; one stale generated-page test failed. Regenerated the 11 shifted executable-table links (`72cba774`). `gen_data_tables_doc.py --check` and the failed test both passed standalone (`tables-pass.log`); no second full suite.

## Orpheus references

No existing identifier was renamed or removed. `git grep -w -F` for all 139 new names on Orpheus `origin/main` `e39299a78c` excluding `parked/p4`: zero hits. No changes to Orpheus.

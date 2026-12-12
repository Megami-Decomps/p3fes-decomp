# Recovery inventory 117: Battle: reviewed MEDIUM constants

a work branch, 12 December 2026, EPYC `~/p3decomp/med-battle`, CI image via `prun_pl.sh`. Based on green 598 `148e2de019` plus a work branch `6cf50c3c1c`, as requested for this train. The 598 and 599 verify reports compare byte-for-byte equal. No baseline update here: regenerate on the assembled tree, including [the provisional index](../provisional-enums.md).

**89 new provisional declarations, 393 reviewed literal conversions in 26 C files** (289 Battle, 103 Main/Battle and one `BtlUnit.animFlags` write in `mdlEffect.c`). No promotion, name change, struct edit or numeric exception. Each new constant has a declaration tag and a `config/enum_sources.txt` entry; the index gives the evidence, uncertainty, missing observation and every written use. These are reviewed interpretations, not new runtime evidence.

## Reconciliation

Input references below are under <worktree>. `bN` means `a7rev-raise-gameplay.jsonl`'s battle `source_row`, originally line N of `a6rev-tierb-battle.jsonl`. E1 = physical line of `r5erev-e1.tsv`, not the proposer row.

* All 227 A6 battle MEDIUM rows reappear in A7: 78 became HIGH (already owned by the earlier batch), **149 still MEDIUM / 434 positions**. No A7 LOW was applied. Of the 149, applied **129 / 390**; the remaining 20 / 44 are itemized below. `a8rev-names.jsonl` contains **zero** MEDIUM conversions; its visibility and placement holds are not provisional permissions.
* E1's 135 MEDIUM rows include 103 linked to A6: 79 now HIGH, 22 covered by the A7 MEDIUM review (including E1 699/705 superseded below), 2 LOW (895/941). Used the later reading and scope, never the old `-m` families wholesale. Of the other 32, **one applied: E1 1153**, `BTL_SKILL_KIND_ALL_OF_SIDE` at the three `case 1` labels next to b591's `case 2`. The `r5erev-e1-rules-medium.txt` `r5e1-skillkind-m` switch expression has exactly those six labels. There is no matching `case 0` for E1 1152. No widening to local aliases, tests or the default case.
* Remaining E1: 642's old shared TOWARD_HOME reading was split into ordinary rotate versus target-home (A6 696/698); no new alias or application at the two old wrong-site exclusions. 939, 943–946, 1156: the channel names belong to the sound owner; no new name for a shutdown sweep, model poll or voice call. 973–987 belong to the field batch (`g_flags.h`); 994–998 and 1157 are the command-memory slots already covered by `DATAUX_BATTLE_COMMAND_MEMORY_*`. 1158: RESET was already applied at HIGH (`R5-APPLY-e1.tsv` W227), REFORM is a placeholder rename, not a literal conversion. 1159 is a module-definition proposal for `BTLPACKET_MAKE_ID` expressions, not a reviewed raw literal site. No speculative unused definitions or renames.

| A7 exclusions | Sites | Reason |
| --- | ---: | --- |
| b179,181,197,199,205 | 5 | BOTTOM and TOP_RIGHT are HIGH in the panel helpers (b185/187/191/193). Reusing them at the Maestro positions is the disputed part. A provisional declaration must not demote an established meaning. |
| b455,457,460,461 | 4 | A8 T13 supplied the geometry mask definitions (`KEEP_REVEALED_ALPHA`, `KEEP_HIDDEN_ALPHA`, `REVEAL_LIST_HEAD`, `CLEAR_HIDDEN_OVERRIDE`); no parallel set for the receiver. |
| b617,625,636,656 | 28 | The later `BTLUNIT_ANIM_MODE_ONCE_NO_IDLE` and `BTLUNIT_ANIM_MODE4_FOLLOWUP` cover the playback mode and follow-up ID. No duplicate `ONCE_STAY` or broader `CAST_LOOP` claim. |
| b689 | 1 | All component names now HIGH. No provisional leaf to carry a site-only doubt. |
| b733–736 | 4 | Engine owns all four PTank updates, including their `bpe_main.c` sites. |
| b759,760 | 2 | Keep `0xe2` and `0xeb`: the reviewer requires byte narrowing. The credit checker supports `(u32)` but not `(u8)~`; no bare word complement, baseline exemption or MATCH claim for those alternatives. |

## Proof of scope

* Replayed the old positions against `677f38ec62` and the before source using `manifest_sites.Index`. The only hand-reconciled lines were b525/526 (three `rowCount` → `formationFlags` uses in `btlActionUpdateStateSkill`, identical after the local rename and line drift) and b739 (the other `pose->flags` operand was already `GC_POSE_DIRTY`; kept that name). Rechecked the typed key, byte column and literal, and froze exact coordinate sets. No substitution by matching an integer alone.
* Established new family anchors first. Dry render and `manifest_render.py render --provisional-held` on the 129 A7 rows plus the explicit `BTLUNIT_MODEL_LOAD_DEFER_REQUEST` owner: 130 = 121 applied + nine check-only expressions, zero preflight errors/warnings. The E1 `case 1` name was separately anchored. Replayed the expanded plan with 43 value families and 55 guarded rules: 229 = 220 + nine expressions. Verified **311** automatic positions in 117 typed rows by comparing each selector and its actual replacement against the independent receipt. The five direct includes are the exact missing owners.
* **82 manual positions**: b446's 32 script return tags, not stored IDs; b669/670/673's 37 `flags3` occurrences including three unsigned `(u32)` tests; 13 expressions (b502,526,683–688,764). Reused `RANDOM_IDLE_FRAME`, not a duplicate RANDOM_IDLE; the reviewed 0x10 model leaf skips the initialization request, then the update can clone or request. No change to the separate cue/model receiver exclusions. The script tag remains `0x80000000`, and the title clear is explicitly word-wide.
* The legacy `btlactionflag` enum selector and `brcardflag` macro selector initially acquired two unreviewed clears in `btlAction.c` and `br_root.c`. Neither clear was touched. Placed the new action flags with their macro peers, and FIRST_UPDATE in `BrCardFlag` instead. Rechecked the 55 new rules and all six older rules exposing any of the new names; zero extra rewrites. The one data-table anchor formerly looking for `gBtlCommandRecords+0x100` now follows its named bit at the same reader; regenerated the linked pages.
* `manifest_sites.verify` checks both the expected spellings and the entire remaining before/after census. The normal census omits `case 1`. For the proof only, an extra libclang walk of `btlAction.c` recorded the omitted 0/1 switch labels of `F:BtlSkillData.kind`: exactly three ones, all inside the E1 guard. Supplemented the before set with just those records; no code or ratchet-tool change. Independently reconstructed every changed C file byte-for-byte from the before revision, the 393 token receipts, whitespace for the long ORs and the five includes.

## Existing untagged names

No adoption correction. Cross-checked the MEDIUM final identifiers in R5 E1–4, A6, A7 and A8 against existing untagged declarations. The following are HIGH elsewhere, not unregistered provisional declarations. The line numbers for A6 and A7 here are **physical JSONL lines**; an older MEDIUM use does not override the definition's later proof.

| Header | HIGH review | Constants (line) |
| --- | --- | --- |
| `battle.h` | A6 | `BTL_FLAG_APPLY_HP_SP` (495), `BTL_FLAG_APPLY_STATUS` (498), `BTL_FLAG_SHOW_RESULT` (501), `BTL_FLAG_REVIVAL_OFFER` (504), `BTL_FLAG_COMBO_ATTACKS` (499), `BTL_SCRIPT_FLAG_NO_ONE_MORE_POPUP` (570), `BTL_RESULT_BONUS_KILLED_0C2` (567), `BTL_RESULT_BONUS_KILLED_0C3` (568), `BTL_RESULT_BONUS_KILLED_0C4` (569), `BTL_UIDMAX` (615) |
| `battle.h` | A7 | `BTL_FLAG_COMBAT_ACTIVE` (165), `BTL_FLAG_RUSH_TOGGLE_ENABLED` (163), `BTL_FLAG_SOUND_BANK_READY` (160) |
| `btlAction.h` | A6 | `BTLACTION_ACTIVE_REWARDED` (428) |
| `btlCamera.h` | A8 | `BTLCAMERA_GEOMETRY_REVEAL_LIST_HEAD` (7) |
| `btlEffect.h` | A6 | `BTLMESSAGE_PACKET_UNITCOUNTER` (550), `BTLMESSAGE_PACKET_HPRATIO` (551), `BTLMESSAGE_PACKET_HITPOPUP` (552) |
| `btlEfficacy.h` | A7 | `BTL_TARGET_CD_WAIT_FILE` (199), `BTL_TARGET_CD_MARK_BANK` (200), `BTL_TARGET_CD_READY` (201) |
| `btlFormation.h` | A6 | `BTLFORMATION_STATE_FLAG_LOADING` (515), `BTLFORMATION_STATE_FLAG_LOADED` (516), `BTLEFFECT_PACKET_DISPATCH` (486) |
| `btlUnit.h` | A6 | `BTLUNIT_FLAG3_DEAD_POSE` (671), `BTLUNIT_COLORFADE_RGB_THEN_ALPHA` (660), `BTLUNIT_ROTATE_FLAG_SNAP` (697), `BTLUNIT_ANIM_IDLE_AILMENT` (641), `BTLUNIT_ANIM_ATTACK_1` (635), `BTLUNIT_ANIM_ATTACK_2` (638), `BTLUNIT_ANIM_ATTACK_3` (639), `BTLUNIT_ANIM_IDLE_DOWN` (642), `BTLUNIT_ANIM_IDLE_LOWHP` (640), `BTLUNIT_ANIM_MODE_ONCE_FREEZE` (620), `BTLUNIT_ANIM_MODE_ONCE_THEN_13` (618), `BTLUNIT_ANIM_MODE_ONCE_THEN_15` (619), `BTLUNIT_ANIM_MODE_ONCE_THEN_24` (623), `BTLUNIT_ANIM_MODE_ONCE_THEN_25` (624) |
| `bcm_ids.h` | A7 | `BCM_SKILL_ROW_FUSION_SPELL` (19), `BCM_ACTION_ROW_TACTIC_ASSIGNED` (11) |
| `datScript.h` | A6 | `DATFORMULA_AILMENT_RATE` (728) |
| `bp_rootIds.h` | A7 | `BPP_MAIN_FLAG_HAS_SELECTED_UNIT` (80), `BPP_MAIN_FLAG_ENTRIES_CREATED` (81), `BPP_MAIN_FLAG_DETAIL_ACTIVE` (82), `BPP_MAIN_FLAG_ENABLED` (83), `BCM_PANEL_FLAG_DRAW_OPERATION_TAIL` (14), `BP_ROOT_FLAG_INTRO_CONFIGURED` (63), `BCM_WHEEL_DRAW_SLOT_A` (22), `BCM_WHEEL_DRAW_SLOT_B` (23), `BP_QUAD_EDGE_BOTTOM` (39), `BP_QUAD_EDGE_TOP_RIGHT` (41) |
| `br_cardIds.h` | A7 | `BR_ROOT_FLAG_LEVEL_PANEL_CREATED` (101), `BR_PERSONA_PHASE_OPEN_PERSONA` (96), `BR_PERSONA_PHASE_WAIT_PORTRAIT` (97), `BR_PERSONA_PHASE_START_LEVEL_MESSAGE` (98), `BR_PERSONA_PHASE_WAIT_SEQUENCE` (99), `BRP_BIRTH_FLAG_TRANSITIONING` (110), `BRP_BIRTH_FLAG_LOADING` (112), `BRP_BIRTH_FLAG_HAS_MODEL_TASK` (115), `BRP_BIRTH_STATE_FADE_CARD_IN` (121), `BRP_BIRTH_STATE_TURN_CARD` (122), `BRP_BIRTH_STATE_WAIT_PERSONA_EFFECT` (123), `BRP_BIRTH_STATE_FADE_CARD_OUT` (124), `BRP_BIRTH_STATE_WAIT_COMBINE_MESSAGES` (127), `BRP_PARAM_FLAG_ACTIVE` (130), `BRP_PARAM_FLAG_HAS_LABEL` (132), `BRP_PARAM_FLAG_STAT_GAIN_FADE` (134), `BRP_PARAM_FLAG_SHOW_STAT_GAINS` (135), `BRP_PARAM_FLAG_SKILL_TIMER` (129), `BRP_PARAM_FLAG_SKILL_CURSOR` (131), `BRP_PARAM_FLAG_HIDDEN` (133) |

`BPE_VALUE_SLOT_RESULT` in `bpe_main.c`: **no adoption: site-only doubt**. E3 872 doubts using this local result-slot name for an unrelated item ID in `fclShopMisc.c`, not the two existing result writers. The existing `HSND_CHANNEL_EVENT_ADX` uses refer to a sound-owner definition. `PERSONA_LEARN_UNUSED_2/3`, `PERSONA_LEARN_BIRTH` and `BTLUNIT_ANIM_RESNULLIFIED` have older comments, not reviewed MEDIUM declaration rows in the supplied sheets. No reclassification by comment text alone.

## Gates

Source commit `9dc21d88cf`. Final run on the actual batch sources; there were no MATCH skips and no demotions.

* `tools/verify.py` versus green 598/599 and `merged600.json` (all three reports have the same SHA-256): all **14,049** `(address, status, normalized_diff)` identical. 10,247 MATCH, 3,800 NONMATCHING, two STUB; first party 8,238 MATCH / seven NONMATCHING. Zero compile errors. Relocation gate: 55,591 calls checked, two unresolved symbols skipped, zero wrong targets. `ninja -j2`: image `9203646d9aa48ff24eb4ba4b328b02df468a9483` and ELF `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb` both OK. Linked progress unchanged: 99.79% game, 74.80% whole.
* `readability.py --gate --enum-base 6cf50c3c1c`: keys 618 → 578, sites 9,340 → 8,962 on the pre-tier-C baseline. Of 393 conversions, three are `case 1` and 23 were below the three-site threshold; another 11 untouched literals on six keys now fall below it (393 − 3 − 23 + 11 = 378). `voiceFadeElapsed`'s two anonymous-key locations shifted with `battle.h`, not new literals. Provisional uses 1,292 → 1,685 and definitions 204 → 293. No adoption credit, baseline edit or new allowance.
* `manifest_sites.verify`: 393 projected, 167 without a named census record, zero problems. Source round trip: all 26 files. `enum_sites.py --check --rows` 117/117; 0 rule problems or warnings. `provisional.py check` and `enums --check`: 293 constants, zero problems, index current. Data tables: 1,288 rows on five pages current.
* `proto_names.py lint --gate`: zero copyable names or new disagreements. `plausibility_audit.py --gate` with argument, call, union, pun, laundering, pragma and RW slot checks: passed (zero argument casts). Name audit, prototype conflicts, duplicate names, name truth, lint and progress passed. No Persona 4 checkout in the CI container; the optional P4 name-truth witnesses were skipped.
* `ninja protos lint literals data`: passed. 5,875 distinct literals checked and 367 tables compared to retail, zero mismatches. `defuse_check.py --gate --report build/full.json` found zero conflicts and zero stale entries. Return audit zero new and zero allowance problems. `python3 -m pytest -q tests`: **1,690 passed, four skipped, 16 subtests passed** in 818.78 seconds. Changed files passed the EOL and CRLF-aware diff checks.

The initial verification attempt refused a partial report because the data-table template changed during verification. Reran the full check on stable inputs after the template edit and legacy selector fix. The literal audit requires `build/verify.json`; reran it with a copy of the final the baseline report. Censuses and verify inputs are retained under <worktree>, the guarded manifest and receipts under <worktree>.

## Orpheus references

No old identifier was removed or renamed; the changes at use sites replace numeric tokens only. No Orpheus edits or runtime tests.

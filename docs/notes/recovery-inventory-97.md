# Recovery inventory 97: a6field: field and event tier-B literals

a work branch, <worktree>, Dec 11, 2026, 22:38-23:30 EST. Tested on epyc `~/p3decomp/a6tf` and `~/p3decomp/a6tfmerged` in the p3decomp-ci image. Review: <worktree> and `.md` (`00bb3aec7f`). `input_line` below always identifies a line of the proposal, including its header. The field batch owns flag and aux indices, the opening bitmask, the auto-priority base argument and the **numeric** disposition of `sdkSndStartStream:1`, including uses outside field code. No blanket numeric acceptance or provisional constants.

## Accounting

| Review disposition | Rows | Sites | Result |
|---|---:|---:|---|
| approved HIGH enum | 677 | 998 | 997 rule matches, one nested case by hand (608) |
| HIGH manual | 73 | 84 | 84 by hand |
| numeric candidates | 36 | 360 | 2-37 unchanged, including 45 stream indices |
| MEDIUM | 188 | 223 | held |
| LOW / rejected | 20 | 26 | held |
| other owners | 27 | - | 908-934, ownership checks only |
| total | 1,021 | 1,691 | 750 rows applied, 271 explained, no MATCH skips |

MEDIUM: 42, 52-53, 115-116, 132-133, 136-137, 144-145, 149, 166-170, 179-191, 203-207, 225-228, 243-244, 253, 261, 272-274, 340-341, 355-356, 360, 411-414, 418-423, 429, 437, 450, 454-455, 464-466, 476, 491, 494, 498-500, 502-503, 512-513, 533, 604, 609-610, 621, 634-651, 653, 655, 657, 664, 677, 684, 687, 690, 693, 708-716, 721-726, 730, 733-734, 736, 739-741, 743-751, 755, 758-759, 762, 767, 771-773, 776, 791, 819, 823, 827, 830-831, 833-838, 841, 845, 847, 850, 856, 858-871, 874, 876, 956, 962-963, 1013.

LOW: 473, 521, 601-603, 605, 611, 732, 781, 943-944, 970, 975-982. In particular, `YUnitWork.phase ^= 1` toggles a side preference and is not a comparison. No sibling, assignment or zero-case sweep.

## Definitions and scope

`c5effd29ea` adds or reuses 612 simple identifiers (550 newly spelled, including the two scene renames). `Y_TIME_LIMIT_STATE_FINISHED` is hoisted, not duplicated. `FldShadowRenderTex` has two private definitions; 495-496 belong in their common `Kosaka/Field/k_shadow.h`, not in `k_shadow.c` as suggested: all six callers are in `k_spipe.c`. The `MTSCENE_FLAG_UNK02` / `MTSCENE_FLAG_UNK04` definitions and existing combined test became `MTSCENE_FLAG_FIELD_VARIANT_CHANGED` / `MTSCENE_FLAG_ALT_MINOR_CHANGED` together. No alias. Original casts, widths and assignment forms retained.

| Domain | Evidence and restriction |
|---|---|
| `g_flags.h` and `Main/datAuxData.h` | 25 flag macros with word/bit comments; retail BF set/test/clear sequences and C readers (e.g. Velvet introductions, exam credit, Time25 fade). The existing flag API rule selected exactly the 47 reviewed positions. Floor effect slots follow the weighted draw order in `K_FldDungeon_RollFloorEffect`, **not** slot order. Shuffle counter and limit have their own guards. |
| `BtlStartInfo`, `kwlnTask`, ADX | Bits 1/2 can coexist. Existing skirmish and failed engagement have separate bits, not guaranteed initiative. The 54 auto-priority arguments are bases, not resolved priorities. The 16 SECH0 calls reuse engine's `HSND_CHANNEL_EVENT_ADX`; SECH1 is local to the event wrapper. |
| Event, custom tasks and editor | Phase selectors are callback- and receiver-specific. The message choice sources are distinct from condition sources. PM1 and PM2 rules check the record directory before the switch, not just `section->code`. Page labels, draw rows and per-page commits are not a global cursor enum. |
| Field loading and drawing | Keep table slots, pattern IDs and door ordinals separate. Major guards for F004_010 and F010_002. Character switches separate party PCs from model 13. Only curve-first `FUN_0048d480` calls take the spline time mode in argument 1. FBN editor model `0xffff` remains positive. The high render bit is unsigned; no controller-flag substitutions. |
| Yajima and script | Separate model, process, timer and map states; separate eight-way wander and escape directions. Open-field empty wander labels name grid slots, not actions. Stack tags 2 and 3 index script integer and float variables, unlike immediate values. |

`8b51c4e1b0` / `81dc6c56a4`: opt-in right context `after` before choosing competing rules (paired `evtGetMinorNo` tests), and honor `guard` for bounds as for comparisons (multi-dimensional dungeon cells). Tests include wrong neighbors and the wrong relation. `3a191d74ae`: 111 families / 136 new rules plus the existing `flag-call`; engine's `positive_only` avoids complement and clear companions. The scratch executable manifest adds 612 definition checks and 247 family/rule records to the 1,021 reviewed rows. Dry-run and allowlisted render: 1,880 = 1,536 applied + 344 explained (including all manual rows), zero preflight errors or warnings. Render used the stamped epyc census explicitly as the before-image on the PC; all 677 reviewed site hashes and literal coordinates matched. Output only `config/enum_rules.txt`, identical to the dry run. `1306dd9324`: apply just those selectors.

## Hand sites and proof

`ff5c2f8126`, in the reviewed coordinates:

* 608: `y_misc.c:887` is a case nested **inside** the stream-ready `if` of the previous case. Keep the brace-depth rule unchanged; the other two ready tests were automatic.
* 935-942: 15 `MT_Scene_GetRes` calls, `RESRC_MAKE_TYPEID(id, type)` with ten low ID bits, including explicit 1023. 945, 968, 969: unsigned `~0x100u` equivalent, the OR of both render bits, and `&= ~2u` equivalent. No long-form narrow complements.
* 946-950: SLIGHT byte22, UNIT/PACK_UNIT motion change, B_UP operation bound, C_EVENT command and POS_CHANGE_D byte04Unit only. 951-955, 957-961, 964-967: NPC and position create/list callbacks reuse the same work with different state numbers.
* 971-974: `K_FldDungeon_PlaceRoomsFrom` line 883 tests pattern **slots**; 969/972 switch on door **indices**, despite reuse of `i` and value 2.
* 983-1012 and 1014-1022: selected field and choice dispatch only under the reviewed page/outer kind, including separate UNIT and P3EFF choices.

Independent check: reconstruct every source byte from the pre-substitution tree with the 1,082 reviewed coordinate/token pairs and only 31 owner includes. Exactly 62 units changed and no difference from the reconstruction. All simple identifiers and composite operands resolve to the reviewed values. raw AST literal multiset by file, typed key, context and value: 18,590 -> 17,508; subtract the reviewed positions and there is **no extra or missing literal**.

Stock `manifest_render.py verify-sites` verifies enum rows only: 998 converted, 87 diagnostics. 84 are the manual positions above, one is the ordinal shift of the retained `0x2` at `k_fldrc.c:1998` after row 968, and two are the unchanged named `MdlRuntimeData.mode` test at `mdlManager.c:3378`: the engine prerequisite inserted two defines before its anonymous header tag (277:5 -> 279:5). The source unit and the declaration match byte-for-byte. Recheck through `verify_sites` with manual **coordinates** included and that tag aligned: 1,082 converted, 185 no longer single census records, **0 problems**. Scratch <worktree>: `reconcile.tsv` by input row, `approved.json` by coordinate, `hand.tsv`, `diagnostics.tsv` by diagnostic and `oracle.py`. No verifier exemption or accepted-key entry was added to the tree.

## Gates

* `a24935d3aa`, reference `merged594.json`. Field with only the engine header/tool prerequisites (`ed0ebe938f`) and again with the engine batch through `cd25b8bdde` (`286a30c8e0`): full `tools/verify.py`, **14,049 functions, 0 status, normalized-diff or object-size differences**, 8,238/8,245 first-party MATCH and seven NONMATCHING. No MATCH skips. `enum_sites.py --check --rows` on the renderer's complete enum TSV: 677/677 ok on both trees.
* The merge at `f34326f864` resolved the rule-file append and nine shared units. Verified the union of both source diffs against the common + `2837a28b4c` tree: 62 field units, 80 engine, 32 shared, every output byte accounted for (deduplicated shared includes). `286a30c8e0` also takes engine's SIF declaration alignment.
* Merged recheck on the engine census for 594: all 677 original site hashes still match, and every reviewed line can be mapped unchanged to that base. Raw literals **17,768 -> 16,686**, again exactly 1,082 removed by file/key/context/value. `verify_sites` with the exact manual locations: **1,082 converted, 0 diagnostics**, no header alignment needed (`reproof.py`). `readability.py --gate` passed: `magic_site` **15,208 -> 14,089**, `magic_key` **1,146 -> 1,032** relative to engine (594 alone: 16,038 and 1,227). Besides the 1,082 replacements, 37 remaining literals left the counted set when their keys fell below three sites. EOL check clean. `proto_names.py lint --gate`: 751 baseline disagreements, zero new.
* Three targeted tests passed: the two new guard tests and the engine wave-6 header check. The earlier trial predating engine's `2837a28b4c` failed that header check; rerun with engine's correction passed. Standalone 594 also passed force-split configuration, relocation, name audit/dupes/truth, return and def-use gates. At the lead's request to reduce epyc load, stopped that run during `ninja` and left the remaining generic audits, full pytest, link and checksums to the integration train. The train regenerates the ratchet and dashboard once; no baseline change in this branch.

## Orpheus references

`git grep` on Orpheus `origin/main` (`79c3f3b9e`), excluding `parked/p4`, found no references to `MTSCENE_FLAG_UNK02`, `MTSCENE_FLAG_UNK04` or the hoisted `Y_TIME_LIMIT_STATE_FINISHED`. No game function, data symbol or member renamed.

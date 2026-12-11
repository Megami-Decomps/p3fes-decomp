# Recovery inventory 72: r2-btlb: R2 apply, src/Main/Battle/{Cmd,Panel,Result}

Batch `r2apply-btlb` (batch id `r2btlb`), base `p3fes-complete` aed118bad3, merged with `fecb869d6e` (, the enum batch) and later with `e96734196d` (: r2-calgd, r2-btla, r2-field, r2-fcl, r2-engui) before the final gates. Input: <worktree>
(reviewed by `r2rev-btlb`, <worktree>). HIGH names are `inferred`, MEDIUM names are PROVISIONAL (rename.py plan entries with
`"source": "provisional"`, `"batch": "r2btlb"`: registry line, ledger row and the `// Provisional name:` tag from one entry), fields/data/types
at HIGH only, comments last.

## What was applied

| group | what | commits |
| --- | --- | --- |
| H01-H22 (H06 is all G-FUSION) | 145 HIGH function names by unit (incl. the existing-name rename `bpmUpdate` -> `bpmHide`) | one commit per unit |
| P01-P32 | 182 PROVISIONAL names by unit (P11: 15 of 24, see the skipped table) (tag above the `// FUN_` marker, registry class `provisional`, ledger row `provisional medium r2btlb`) | one commit per unit |
| G-FUSION | `bcmStartFusionSpellMessage`, `bpeStartFusionSpellMessage`, `bpeIsFusionSpellMessagePending`, `bpRootStartFusionSpellMessage`, `bpRootIsFusionSpellMessageActive`, `bpResGetFusionSpellMessage` + the existing `bcmIsCurrentUnitTutorialPending` / `bpRootIsCurrentUnitTutorialPending` -> `bcmIsFusionSpellMessagePending` / `bpRootIsFusionSpellMessagePending` (+ the `BcmWork.tutorialFlags` comment and the two batch-note mentions) | ONE commit across four units |
| G-GIFT | `brDataRollGiftItem`, `brDataCountGiftItemPool`, `brDataGetGiftItemPoolEntry` | ONE commit |
| F1 | 8 HIGH fields (libclang, struct-scoped) + their comments | one commit |
| T1 / T1b | type rows (MATCH-gated), 7 of 8 | two commits |
| D1 | 2 data names | one commit |
| L1 / L1b | 30 ledger rows (33 listed, the three `partly low` rows left out on the project ruling) + 3 `right high` rows for the renamed existing names | two commits |
| C1 | 52 header comments | one commit |
| readability | `tools/readability.py`: `fn_provisional` may also convert `fn_addr_named` (project ruling), with a test; then the baseline lowered | two commits |

Totals: **338 function names applied** (151 HIGH `inferred` = 145 in the H groups + 6 in the two set groups; 187 PROVISIONAL = 182 in the P groups + 5 in
the set groups) of the list's 355 (151 HIGH + 204 provisional); 17 provisional rows are NOT applied (below), no HIGH row was skipped. The 187 provisional names have their
registry line, ledger row (`provisional medium r2btlb`) and tag from the plan entries (`python tools/provisional.py list`, `name_audit.py --gate`). Nothing was moved between units.

Every group was applied with `tools/rename.py` on the epyc build host (container `localhost/p3decomp-ci`), each run verifying every touched unit
through its including unit against `merged571.json` (copied to epyc as `build/base571.json`; MATCH rows status-identical, `--baseline`), then `name_audit --gate`, `name_dupes --gate`,
`defuse_check --gate`, and (my addition, after each commit) `name_truth --gate`. Plans: one JSON per group and file (<worktree> is not touched;
the plans are in <worktree>). A reason / why / unsure / missing that quoted a placeholder name quotes the final name of this batch
(or the plain address when the callee is not renamed here), so no registry line names a placeholder.

## Skipped rows (kept their placeholder / spelling, needs a prototype job or an owner decision)

| addr | row | why it is not applied |
| --- | --- | --- |
| 0024f2c0 | P11 `gcPose0024f2c0` -> `gcPoseSetRandomPositionScale` | the rename joins two spellings of one address with conflicting prototypes: `gc_pose.h` declares `(GcPoseController*, f32)`, `src/Main/Social/sfl_card.c` declares `func_0024f2c0(void*, f32)` and passes `&node->posRandom` (a `GcPosePositionController*`): MWCC `illegal implicit conversion`, `sfl_card.c` COMPILE_ERROR |
| 0024fd10 | P11 `gcPose0024fd10` -> `gcPoseSetFixedPositionMode` | same: `src/Main/Battle/Result/br_root.c` declares `func_0024fd10(void *)` and passes `work->cameraFrom` / `cameraTo`, `gc_pose.h` says `GcPoseController*`: COMPILE_ERROR in `br_root.c` |
| 00269a10 | P18 `opTitle00269a10` -> `opTitleUpdateMesh` | `op_title.h` declares `(OpTitleMesh*, OpTitleMeshCallback*)`, `include/Yajima/y_misc_callees.h` declares `FUN_00269a10(void*, void*)` and `src/Yajima/y_stparts.c` calls it with an untyped callback: conflicting prototypes in one unit (found by the preflight, not applied) |
| 001feea0 | P15 `bpRoot001feea0` -> `bpRootRequestPartyPanelHide` | RETRIED after the merge of (`P15-retry` plan): the same check failed again: `src/Battle/btlEfficacy.c` (r2-btla) still calls `FUN_001feea0(unit->charId)` through an implicit declaration; the typed `bp_root.h` prototype changes the argument extension: `btlTargetUpdateResultPacket` (002d79a0) MATCH nd0 -> MISMATCH nd1 |
| 00260430 00260900 00260920 00260940 | P23 `sflPsel0026xxxx` -> `maestroBlobGetEntryUv / Width / Height / Raster` | unit-boundary Maestro blob helpers in `br_item.c` (the list said: no moves; keep the placeholder if the truth gate trips). Renaming these four leaves `sflPselOverlayInit` (00260970) as the only `sflPsel` name in `br_item.c`: `name_truth` outlier finding not in the baseline. The three `func_/FUN_` Maestro helpers of the same file (`maestroBlobSetQuad`, `maestroBlobGetEntryUvRect`, `maestroBlobSetQuadEdge`) and `brItemSetupQuads` are applied and clean |
| 0024f210 0024f410 0024fd20 0024fd40 0024fd80 0024fdc0 0024fe20 0024ff10 002503f0 | P11 `gcPoseSetRandomPositionParams`, `gcPoseSampleRandomPosition`, `gcPoseSetRandomPositionMode`, `gcPoseSetCompositePositionMode`, `gcPoseSetTranslationPositionMode`, `gcPoseSetCompositeRotationMode`, `gcPoseSetRandomRotationMode`, `gcPoseSampleRandomRotation`, `gcPoseSetCompositeSource` | found by the final gates, applied first (commit `P11`), then taken out again (`P11 revert`) and the other 15 re-applied: the rename joins spellings of one address that unit code declares with different prototypes (`sfl_card.c`, `br_root.c`, `br_friend.c`, `sfl_result.h`: `void*`; `gc_pose.h`, `sfl_camera.c`: `GcPoseController*`): `tools/proto_conflicts` baseline gets seven new disagreeing names (`pytest tests/test_proto_conflicts.py::TreeTests::test_the_tree_is_at_or_below_the_baseline`). `gcPoseSampleRandomPosition` / `gcPoseSampleRandomRotation` are `static` in `gc_pose.c` and called from `sfl_card.c` through their placeholder symbols (`func_0024f410` / `func_0024ff10` in `config/symbol_addrs.txt`): the rename left `Undefined "gcPoseSample..."` at the link. All need a prototype / call-site typing job in Social (the callers pass `GcPosePositionController*`) |
| T1 row 3 | `bpRootGetCommandResult(void* out)` -> `BpRootCommandResult* out` | first attempt: `src/Battle/btlEffect.c` passed its local `FormationUpdateResult*` (COMPILE_ERROR, 171 functions). RETRIED after the merge of: with btlEffect.c's local `FormationUpdateResult` (same 0x14 layout, `value4` = `unitId`) replaced by `BpRootCommandResult` the typed prototype compiles and 13 units / 1,058 functions stay status-identical, but both files then share the key `BpRootCommandResult.flags` (masks 1 / 2): `magic_site` +4, `Main/Battle/Panel` 864 > 862 (the ratchet fails), so the row is still not applied. A batch that names the two bits (`flags & 1` / `& 2` = the tactics selection mode of `bpRootGetCommandResult`) can land it |

(Total of the table: 8 rows of the first attempt + the P11 nine = 17 provisional rows; r2-calgd withdrew one name for the readability reason below, it can be re-applied later.) The unit-boundary items of the review were all applied where the truth gate allows it: `sflEffIcon*` (6, in `bpe_main.c`), `sflReward*Rows` (4, in `baus_main.c`),
`edCredits*` was LOW (not in the list), `opTitleSinf` / `opTitleCosf` (in `op_title.c`), `brpBirthCreate` (in `bas_main.c`), `maestroBlob*` (3 of 7, see above). No
function was moved.

## Differences from the list

* **D1 prefix**: the list's `sSflRewardPaymentRowsJourney / Answer`; applied as `gSflRewardPaymentRowsJourney / Answer`: the header note says the `s` prefix only
  when the tables become C-defined statics, and they are `extern const ...[]` retail data (the sibling tables in the file are the C-defined `static const s...`).
  `size 0x18c0` registered. `sflRewardGetPaymentRows`'s provisional line / tag quoted the two `D_` names (`unsure: the tables are still D_ placeholders (...)`): after
  the data rename the statement was false, so its `why`, `unsure` (registry and tag, kept equal) and `missing` now quote the new names and say "the tables (g...)".
* **T1**: 7 of 8 applied (above). `bcmPanelInit(BcmPanel*)` needs `struct BcmPanel;` in `bp_tex.h` where it is declared; `brpRootLoadResources(BrpResourceHeader*)` needs the
  header type, so `BrpResourceEntry` / `BrpResourceHeader` moved from `brp_root.c` into the new `include/Main/Battle/Result/brp_resource.h` (named structs, same layout; `op_fade_mid.h` includes it: T1b, first put into `op_fade_mid.h` the untouched `unk0` field raised the OpEd area's `field_unk_untouched` 23 -> 24) and the byte view is an explicit
  `(u8*)resource`; `BpRootWork.dialog` is a `BpDialogWork` (`bp_root.h` includes `bp_dialog.h`; `bpDialogInit(&workData->dialog)`); `bpmSetLabel`'s parameter is also renamed
  `label` (the row's new name); `bcmPanelRefreshOverlay`'s local `frame` is the `BpTexFrameData*`. All 65 units that include a changed header: 1,878 functions status-identical.
* **F1**: struct-scoped libclang rename (`build`-side tools of the fields batches), 8 fields, 117 uses in 4 files; the declaration comments are the list's text with the offset
  (`// 0x0014. ...`); the union tag comment `tagged: BcmPanel.overlayKind`, the stale mentions in two source comments (`bcmConfirmTactic`, `bcmPanelHideConfirmedSkill`) and one
  `name_sources` reason (`BcmPanel.skillIconIndex`) follow. `docs/notes/*` historical tables keep the old field names.
* **G-FUSION**: besides the eight renames the `BcmWork.tutorialFlags` comment (`1 a fusion spell message is to be shown (bcmIsFusionSpellMessagePending)`) and the two batch-note
  mentions (`recovery-inventory-35.md`, `recovery-inventory-42.md`) were fixed in the same commit. Call sites in other batches' files changed by name only: `src/Battle/btlEffect.c`
  (`bpRootIsFusionSpellMessagePending`, `bpRootStartFusionSpellMessage` ...), `src/Battle/btlAction.c` (`bpRootStartTurnPopup`): r2apply-btla edits the same lines: whoever lands later
  merges name-only conflicts.
* **G-GIFT**: `BrDataSkillLottery.skillId` (br_data.c) holds an item id and the in-tree type `BrDataArcanaRangeEntry` ('Arcana' unproven): not renamed, a field/type owner should
  (the list said so).
* **L1 / L1b**: 33 rows as listed minus the three `partly low` rows (`bppPanelCancelStatusRefresh 002337b0`, `bppPanelRequestHide 002338f0`, `bcmPanelDraw 0021f410`: recording them as `partly` raises `prov_known_wrong` 11 -> 14, Panel area 0 -> 3; project ruling: a later batch records them together with a better name), plus three `right high r2rev-btlb` rows for the HIGH renames of existing names (`bpmHide`, `bcmIsFusionSpellMessagePending`,
  `bpRootIsFusionSpellMessagePending`): the last row of a name is its verdict, and `bcmIsFusionSpellMessagePending` carried `unverifiable low honesty-1`.
* **C1**: 52 comments; six stale descriptions of the same functions were REPLACED (`bpListUpdate`, `bpTutStart`, `sflEffIconBuild`, `bpoStartTurnPopup`,
  `brDataFindLearnRange`, `brDataFindEquipmentPresetRange`), three `measured` / provenance notes were kept (the new comment sits above them: `bcmPlayRandomPartyVoice`,
  `bcmPanelRefreshOperationRows`, `bpTutaUpdate`), `brRootUpdateBattleResultDraw0Task`'s marker line `// FUN_001F07A0. Apply field render channels ...` became `// FUN_001F07A0` plus the new comment,
  the comment goes above the `// Provisional name:` tag when there is one.
* **Merge of** (enum batch): `p3fes-complete` `fecb869d6e` was merged before F1 / T1 / D1 / L1 / C1 and the final gates. Seven files conflicted (`btlAction.c`, `btlMain.c`,
  `fclCombineEffect.c`, `bcm_main.c`, `bp_root.c`, `br_root.c`, `sfl_root.c`: the enum batch replaced numbers by enumerators on lines my renames also touched). Resolution: each conflict hunk
  takes the enum batch's text, then every rename of this batch is re-applied over `src/` and `include/` (token rewrite, name-only, `tools/rename.py`'s own scanner) and the provisional tags are re-set
  (idempotent); full verify after the merge commit: 14,049 functions status-identical to `merged572.json`, name gates clean.

## Merge of (the other r2 batches)

`p3fes-complete` `e96734196d` was merged after the gates above: 32 paths conflicted (sources and headers where btla / calgd / engui / field / fcl renamed or retyped next to this batch's renames, plus the append-only config lists and the readability baseline).
Plain "take theirs, re-apply my renames" would have lost F1 / T1 / C1 edits, so the merge was done **rename-normalised**: base and theirs were put through this batch's renames first (the old / placeholder spellings of every plan entry), then
`git merge-file` for sources (3 real overlaps, all comment text next to a tag: `bp_tut.c`, `bp_ifont.c`, `brp_birth.c`, resolved by hand), a line-set merge for the config lists (theirs + the lines this batch added - the lines it removed), theirs for
`readability_baseline.json` / `docs/readability.md` (regenerated). A global rename pass over `src/` and `include/` found nothing left to rename; the provisional tags were re-set from the plans (the one tag whose `unsure:` had been edited by hand,
`sflRewardGetPaymentRows`, was put back). After the merge commit a full verify against `merged577.json`: 14,049 functions, 0 differences; `name_audit --gate` clean (truth baseline 9 findings).
Retries after the merge: see the two rows of the skipped table; the only code change they led to is `btlEffect.c`'s `switch (result.state)` using `BTL_COMMAND_ATTACK / SKILL / ITEM / TACTICS / PERSONA_CHANGED / ESCAPE / WAIT / ANALYZE / RUSH` (same values; it lowers `magic_site`).

## Readability ratchet (`tools/readability.py`)

* **`fn_provisional` converts `fn_addr_named` too** (project ruling, own commit `readability ratchet: ...`, test `test_an_address_named_function_may_become_provisional`, `docs/naming.md`):
  `CONVERTS = {"fn_provisional": ("fn_placeholder", "fn_addr_named")}`; the cap of a total / area / unit is its baseline plus the functions that left `fn_placeholder` AND `fn_addr_named`.
  Without it the area `Main/Battle/Result` failed (78 provisional names > 0 + 73 converted `FUN_`/`func_`): five provisional names there replaced address-named functions (`brPanel...`, `brRes...`).
  r2-calgd withdrew one such name for the same reason; it can be re-applied now.
* Other counts that rose and how they were fixed: `prov_known_wrong` (the three `partly low` ledger rows, left out), `untyped_decl` in `Main/Battle/Cmd` (22 > 20 only while the nine P11 names were applied: named functions with a `void*` parameter viewed as a struct count, placeholders do not; 19 after the P11 re-apply),
  `field_unk_untouched` in `Main/OpEd` (T1b above). After the fixes `ninja readability` passes and `--update --write-docs` lowered nine totals (baseline + `docs/readability.md` in the last commit).
* `fn_provisional` (this batch): 187; `fn_placeholder` 1919 -> 1682, `fn_addr_named` 265 -> 167 (`prov_upstream_unreviewed` 1065 -> 957) in the whole tree.

## Findings worth keeping (next rounds)

1. A rename merges every spelling of an address. Two spellings with different prototypes in one unit (a local `extern void func_xxxxxxxx(void*)` next to the header's typed
   `...(Struct*)`) break the unit: `rename.py`'s unit check catches it (restores the tree), the cause is a prototype job. The tool the batch used to find them beforehand
   (<worktree>: declarations of every spelling with normalised parameter lists, visible together through the include graph; `preflight2.py`: addresses spelled with
   more than one identifier in code) found all five real cases; the fix belongs to the unit that owns the call (here Social / Yajima / r2-btla).
2. A call through an IMPLICIT declaration (`FUN_001feea0(x)` in another unit) is changed by the rename once the typed prototype is visible: a one-instruction difference in the caller.
3. A rename of a `static` function that another unit calls through its placeholder symbol (`extern void func_0024f410(void*)` + the `func_` line of `config/symbol_addrs.txt`) leaves that symbol undefined at the link, and the unit check / name gates do not see it: only `ninja` / `configure.py --force-split` do. The cross-unit prototype disagreements the rename creates are counted by `tools/proto_conflicts` (a test of the tree, not a gate of `rename.py`). Both showed up only in the final gates: run `ninja` and `pytest tests/test_proto_conflicts.py` after each P group of a unit that other units call through local `extern` lines.
4. `name_truth`'s outlier count is per file and per claimed module: renaming `sflPsel0026xxxx` away from `br_item.c` created a finding on the sibling that stayed.
5. A provisional tag / registry `unsure:` that quotes a data placeholder goes false when the data is named: rename the data first, then fix the statement in both places.
6. The apply lists' `why` texts end with ` ...` (cut by the review); they are registered as written.

## Gates (epyc `localhost/p3decomp-ci`, `~/p3decomp/r2bb`, final run on the tree merged with; log `build/batch.log` there)

Baseline: `merged577.json` (<local checkout>, copied to epyc as `build/base577.json`). The first full gate run (before the merge) had the same results against `merged572.json`; this is the final one.

| gate | result |
| --- | --- |
| full `verify.py` vs `merged577.json` (status AND normalized_diff) | 14,049 functions compared, **0 differences**; MATCH 10,247, NONMATCHING 3,800, STUB 2; 0 COMPILE_ERROR (first-party 8,238 of 8,245 MATCH) |
| `reloc_audit --gate` | 0 functions reference a call target that is not the address retail calls |
| `name_audit --gate` (registry / ledger / tag agreement), `name_dupes --gate`, `name_truth --gate`, `provisional.py list` | pass (truth: no finding beyond the baseline, 9 on the debt list; 187 provisional names of this batch tagged and registered) |
| `return_audit --gate`, `defuse_check --gate` | pass (0 new; 0 conflicts / sites, 33 allowed) |
| `ninja protos lint literals data reloc defuse`, `proto_conflicts --gate --lint` | pass |
| `plausibility_audit --gate` with `--callcast --unions --unions2 --puns --launder --pragmas --rwslots --argcast` | pass |
| `ninja readability` (ratchet) | pass: no count above the baseline (after the `fn_addr_named` conversion fix and the three fixes above); `readability.py --update --write-docs` lowered nine totals (committed) |
| `pytest tests` | 1340 passed, 4 skipped, 12 subtests (includes `test_proto_conflicts::test_the_tree_is_at_or_below_the_baseline` and the new readability test) |
| `configure.py --force-split` + `ninja` | pass; `loadable image sha1: 9203646d9aa48ff24eb4ba4b328b02df468a9483 OK`, `SLUS_216.21 sha1: 3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb OK` |
| `link_report` vs `merged577`'s `linked_report.json` | scalar fields equal; 9,396 functions from C, 3,797 from retail bytes, same addresses and files linked; `name` fields that differ: 338 (exactly the applied names); `plan_sha1` differs because the plan carries the names |
| `eol_check e96734196d` | pass (137 changed files, 0 wrong line endings) after one fix made earlier: `include/Main/Battle/Panel/bp_root.h` had no line ending after its last line (the renamed declaration counted as an added LF line): CRLF added, 0 of 137 changed files with a wrong line ending |
| `gen_game_ids.py --check` | not run: needs the retail ISO at `D:\Shin Megami Tensei - Persona 3 FES (USA)\...` (environmental on epyc, as for the other batches) |
| `progress.py --report ... --check-dir progress --readme README.md` | pass: game code 99.79% (8,238 of 8,245 functions), whole executable 74.80%, 8,241 essential functions linked from C (unchanged) |

Every rename group was also verified unit by unit while it was applied (`tools/rename.py` checks each touched unit against the baseline), the merge commit was verified with a full verify before F1 / T1 / D1 / L1 / C1 were applied
(14,049 functions status-identical), F1 (54 units), T1 (65 units), T1b (134 functions), C1 (491 functions) each against `merged572.json`.

## Commits (`git log --reverse p3fes-complete..a work branch)

* `bc2a903826 r2btlb H01 bcm_main.c: 37 HIGH function names`
* `a4fccf7a2b r2btlb H02 bp_dialog.c: 5 HIGH function names`
* `150b0900bb r2btlb H03 bp_list.c: 1 HIGH function names`
* `9808f98870 r2btlb H04 bp_rush.c: 1 HIGH function names`
* `26be403eba r2btlb H05 bpc_main.c: 2 HIGH function names`
* `71cf612be6 r2btlb H07 bpm_main.c: 7 HIGH function names`
* `73aa3879ae r2btlb H08 bpo_main.c: 2 HIGH function names`
* `886875a4e8 r2btlb H09 bpp_main.c: 3 HIGH function names`
* `0ed8f411e7 r2btlb H10 baus_main.c: 9 HIGH function names`
* `ea6e446702 r2btlb H11 bcm_panel.c: 27 HIGH function names`
* `a1ecf379d5 r2btlb H12 bp_root.c: 19 HIGH function names`
* `0843260582 r2btlb H13 bpp_panel.c: 5 HIGH function names`
* `83c36d7aca r2btlb H14 op_title.c: 3 HIGH function names`
* `5fbc5b6d90 r2btlb H15 br_data.c: 3 HIGH function names`
* `ac83556974 r2btlb H16 br_friend.c: 1 HIGH function names`
* `53baa22ce2 r2btlb H17 br_hero.c: 2 HIGH function names`
* `b6de8f35d8 r2btlb H18 br_panel.c: 2 HIGH function names`
* `a1446bede5 r2btlb H19 br_root.c: 4 HIGH function names`
* `3a591832e0 r2btlb H20 brp_param.c: 1 HIGH function names`
* `798aca9792 r2btlb H21 brp_res.c: 2 HIGH function names`
* `7cde7490fc r2btlb H22 sfl_root.c: 9 HIGH function names`
* `2dc45fc2b9 r2btlb P01 bai_main.c: 2 PROVISIONAL function names`
* `078db93aa8 r2btlb P02 bas_main.c: 1 PROVISIONAL function names`
* `0d0f918cd3 r2btlb P03 bcm_main.c: 7 PROVISIONAL function names`
* `5c4fce8b09 r2btlb P04 bp_res.c: 10 PROVISIONAL function names`
* `a1ac0c03db r2btlb P05 bp_tut.c: 3 PROVISIONAL function names`
* `a976c59cd8 r2btlb P06 bpc_main.c: 2 PROVISIONAL function names`
* `01162c9cf7 r2btlb P07 bpd_main.c: 1 PROVISIONAL function names`
* `3babde5dc1 r2btlb P08 bpe_main.c: 6 PROVISIONAL function names`
* `f4e4c7d02d r2btlb P09 bpp_main.c: 4 PROVISIONAL function names`
* `5813f55309 r2btlb P10 bsa_main.c: 3 PROVISIONAL function names`
* `4fe9e868be r2btlb P11 gc_pose.c: 24 PROVISIONAL function names`
* `296f2e70af r2btlb P12 baus_main.c: 4 PROVISIONAL function names`
* `22ce770078 r2btlb P13 bcm_panel.c: 7 PROVISIONAL function names`
* `f38b59020c r2btlb P14 bp_misc.c: 2 PROVISIONAL function names`
* `cc7e495334 r2btlb P15 bp_root.c: 16 PROVISIONAL function names`
* `00684a6938 r2btlb P16 bp_tex.c: 8 PROVISIONAL function names`
* `9ed732948a r2btlb P17 bpp_panel.c: 2 PROVISIONAL function names`
* `feb1e133ed r2btlb P18 op_title.c: 3 PROVISIONAL function names`
* `d170fafef3 r2btlb P19 sfl_data.c: 10 PROVISIONAL function names`
* `775324f6f2 r2btlb P20 bp_ifont.c: 5 PROVISIONAL function names`
* `122b2ce5b9 r2btlb P21 br_data.c: 5 PROVISIONAL function names`
* `bd7466d4c0 r2btlb P22 br_friend.c: 3 PROVISIONAL function names`
* `a21624330e r2btlb P23 br_item.c: 4 PROVISIONAL function names`
* `c7b01ea883 r2btlb P24 br_lvpnl.c: 3 PROVISIONAL function names`
* `8840f516e5 r2btlb P25 br_panel.c: 6 PROVISIONAL function names`
* `1dfccb8454 r2btlb P26 br_res.c: 6 PROVISIONAL function names`
* `13bb43f0cf r2btlb P27 br_root.c: 10 PROVISIONAL function names`
* `fd74d9b1a8 r2btlb P28 brp_birth.c: 6 PROVISIONAL function names`
* `50abfde06e r2btlb P29 brp_param.c: 13 PROVISIONAL function names`
* `e8c3c4111c r2btlb P30 brp_res.c: 6 PROVISIONAL function names`
* `3b7581a7f7 r2btlb P31 brp_root.c: 4 PROVISIONAL function names`
* `930ea2d762 r2btlb P32 sfl_root.c: 5 PROVISIONAL function names`
* `123fc3e1ee r2btlb G-FUSION: 8 fusion spell message names across units (bcm_main, bp_res, bpe_main, bp_root)`
* `b0115fbd79 r2btlb G-GIFT: 3 gift item names (br_data)`
* `6b168a47f6 Merge p3fes-complete fecb869d6e into a work branch
* `c0b7e677d1 r2btlb F1: 8 HIGH fields (BcmWork 4, BcmPanel 3, BcmPanelRecordA 1) + their comments`
* `b7c8051cf8 r2btlb T1: 7 of 8 HIGH type rows (MATCH-gated, 65 units verified status-identical)`
* `ad1b886b02 r2btlb L1: 33 ledger rows of weak names + 3 'right high' rows for the renamed existing names`
* `655602d862 r2btlb D1 baus_main.c: 2 HIGH data names (Shuffle Time reward payment tables; g prefix: extern retail data, n`
* `33c93d83cb r2btlb C1: 52 header comments (41 as written, 11 corrected by the review)`
* `5e9cce9154 r2btlb P11 revert: take the gc_pose.c provisional names back out (re-applied without nine of them in the next`
* `b4d3bbc8b0 r2btlb P11 gc_pose.c: 15 PROVISIONAL function names (P11 without the nine names that join conflicting prototy`
* `4ad899ffb3 r2btlb L1b: leave the three 'partly low' ledger rows out of L1 (project ruling)`
* `665bac1490 readability ratchet: fn_provisional may also convert fn_addr_named (project ruling), with a test`
* `0badac072b r2btlb T1b: BrpResourceEntry / BrpResourceHeader live in include/Main/Battle/Result/brp_resource.h (not op_fa`
* `26e60533c2 r2btlb: readability baseline lowered (--update --write-docs), name_truth baseline pruned of the finding that `
* `284fec0a52 r2btlb: bp_root.h's last line (the renamed bpRootStartFusionSpellMessage declaration) gets its CRLF`
* `d7b3751a52 Merge p3fes-complete e96734196d into a work branch
* `cee75f0164 r2btlb: btlEffect.c's command switch uses the BTL_COMMAND_* names (retry of the T1 bpRootGetCommandResult row`
* `c74c94a8ee r2btlb: readability baseline regenerated for the merge (--update --write-docs)`

## Name tables

(`was`: the placeholder / address-spelled name; the class is `inferred` for HIGH and `provisional` for MEDIUM; the evidence is in `config/name_sources.txt`.)

### H01 - bcm_main.c (37 names, HIGH (inferred))

| addr | was | now | class |
| --- | --- | --- | --- |
| 00201880 | `FUN_/func_00201880` | `bcmRefreshCommandWheel` | inferred |
| 00201a50 | `FUN_/func_00201a50` | `bcmOpenCommandWheel` | inferred |
| 00201af0 | `FUN_/func_00201af0` | `bcmIsInputLocked` | inferred |
| 00201c30 | `FUN_/func_00201c30` | `bcmSuspendCommandInput` | inferred |
| 00201d10 | `FUN_/func_00201d10` | `bcmUnlockCommandInput` | inferred |
| 00201e00 | `FUN_/func_00201e00` | `bcmResumeCommandInput` | inferred |
| 002025e0 | `FUN_/func_002025e0` | `bcmUpdateSkillListPanel` | inferred |
| 00202a10 | `FUN_/func_00202a10` | `bcmRefreshSkillRowTexts` | inferred |
| 00202c90 | `FUN_/func_00202c90` | `bcmCheckItemCommandUsable` | inferred |
| 002031c0 | `FUN_/func_002031c0` | `bcmUpdateItemListPanel` | inferred |
| 00203410 | `FUN_/func_00203410` | `bcmRefreshItemRowTexts` | inferred |
| 00203b70 | `FUN_/func_00203b70` | `bcmDestroyPersonaList` | inferred |
| 00203c30 | `FUN_/func_00203c30` | `bcmUpdatePersonaListPanel` | inferred |
| 00203de0 | `FUN_/func_00203de0` | `bcmRefreshPersonaRowTexts` | inferred |
| 00204480 | `FUN_/func_00204480` | `bcmCreateOperationList` | inferred |
| 00204760 | `FUN_/func_00204760` | `bcmCreateOperationRowTexts` | inferred |
| 00204af0 | `FUN_/func_00204af0` | `bcmCommitTactics` | inferred |
| 00204be0 | `FUN_/func_00204be0` | `bcmDestroyOperationList` | inferred |
| 00204cc0 | `FUN_/func_00204cc0` | `bcmUpdateOperationListPanel` | inferred |
| 00205000 | `FUN_/func_00205000` | `bcmRefreshOperationRowTexts` | inferred |
| 00205410 | `FUN_/func_00205410` | `bcmCancelConfirmedCommand` | inferred |
| 002056a0 | `FUN_/func_002056a0` | `bcmCheckAttackCommandUsable` | inferred |
| 00205700 | `FUN_/func_00205700` | `bcmCheckEscapeCommandUsable` | inferred |
| 00205760 | `FUN_/func_00205760` | `bcmCheckWaitCommandUsable` | inferred |
| 00205d60 | `FUN_/func_00205d60` | `bcmReturnToOperationList` | inferred |
| 002060b0 | `FUN_/func_002060b0` | `bcmUpdateTacticsListPanel` | inferred |
| 00206170 | `FUN_/func_00206170` | `bcmRefreshTacticsRowTexts` | inferred |
| 00206310 | `FUN_/func_00206310` | `bcmDestroyTacticsList` | inferred |
| 002063f0 | `FUN_/func_002063f0` | `bcmConfirmTactic` | inferred |
| 00206e40 | `FUN_/func_00206e40` | `bcmCloseSupportList` | inferred |
| 00206eb0 | `FUN_/func_00206eb0` | `bcmDestroySupportList` | inferred |
| 00206f70 | `FUN_/func_00206f70` | `bcmUpdateSupportListPanel` | inferred |
| 00207010 | `FUN_/func_00207010` | `bcmRefreshSupportRowTexts` | inferred |
| 00207340 | `FUN_/func_00207340` | `bcmConfirmSupportCommand` | inferred |
| 00207960 | `FUN_/func_00207960` | `bcmGetSkillIconIndex` | inferred |
| 00207f70 | `FUN_/func_00207f70` | `bcmIsAllOutAttackRequested` | inferred |
| 00207fc0 | `FUN_/func_00207fc0` | `bcmIsWaitRequested` | inferred |

### H02 - bp_dialog.c (5 names, HIGH (inferred))

| addr | was | now | class |
| --- | --- | --- | --- |
| 0025c1e0 | `bpDialog0025c1e0` | `bpDialogGetSelection` | inferred |
| 0025cd30 | `FUN_/func_0025cd30` | `bpDialogReleaseTexts` | inferred |
| 0025cdb0 | `FUN_/func_0025cdb0` | `bpDialogSetLinePosition` | inferred |
| 0025ce30 | `FUN_/func_0025ce30` | `bpDialogSetLineCenter` | inferred |
| 0025ceb0 | `FUN_/func_0025ceb0` | `bpDialogCountTitleRows` | inferred |

### H03 - bp_list.c (1 names, HIGH (inferred))

| addr | was | now | class |
| --- | --- | --- | --- |
| 0024a630 | `FUN_/func_0024a630` | `bpListPlaySound` | inferred |

### H04 - bp_rush.c (1 names, HIGH (inferred))

| addr | was | now | class |
| --- | --- | --- | --- |
| 0025cf20 | `FUN_/func_0025cf20` | `bpRushSetup` | inferred |

### H05 - bpc_main.c (2 names, HIGH (inferred))

| addr | was | now | class |
| --- | --- | --- | --- |
| 002441b0 | `FUN_/func_002441b0` | `bpcStartSelection` | inferred |
| 00244a00 | `FUN_/func_00244a00` | `bpcCancelSelection` | inferred |

### H07 - bpm_main.c (7 names, HIGH (inferred))

| addr | was | now | class |
| --- | --- | --- | --- |
| 00248500 | `FUN_/func_00248500` | `bpmShowMessage` | inferred |
| 00248580 | `FUN_/func_00248580` | `bpmShowArchiveMessage` | inferred |
| 00248620 | `FUN_/func_00248620` | `bpmUpdateLayout` | inferred |
| 00248f40 | `FUN_/func_00248f40` | `bpmCreateLabel` | inferred |
| 00248fc0 | `FUN_/func_00248fc0` | `bpmSetLabel` | inferred |
| 00249180 | `bpmUpdate` | `bpmHide` | inferred |
| 002491f0 | `FUN_/func_002491f0` | `bpmReleaseLabel` | inferred |

### H08 - bpo_main.c (2 names, HIGH (inferred))

| addr | was | now | class |
| --- | --- | --- | --- |
| 00251f40 | `FUN_/func_00251f40` | `bpoStartTurnPopup` | inferred |
| 00252340 | `FUN_/func_00252340` | `bpoAnimateQuads` | inferred |

### H09 - bpp_main.c (3 names, HIGH (inferred))

| addr | was | now | class |
| --- | --- | --- | --- |
| 0020f680 | `bppMain0020f680` | `bppMainDestroyEntries` | inferred |
| 0020fd80 | `bppMain0020fd80` | `bppMainHideForAction` | inferred |
| 0020fdd0 | `bppMain0020fdd0` | `bppMainShowForAction` | inferred |

### H10 - baus_main.c (9 names, HIGH (inferred))

| addr | was | now | class |
| --- | --- | --- | --- |
| 00208b30 | `FUN_/func_00208b30` | `bausBuildRows` | inferred |
| 00208f60 | `FUN_/func_00208f60` | `bausLayoutRows` | inferred |
| 002094f0 | `FUN_/func_002094f0` | `bausHide` | inferred |
| 00209540 | `FUN_/func_00209540` | `bausUpdate` | inferred |
| 002095a0 | `FUN_/func_002095a0` | `bausDraw` | inferred |
| 00209940 | `FUN_/func_00209940` | `bausSetNumber` | inferred |
| 00209a00 | `FUN_/func_00209a00` | `bausLayoutNumber` | inferred |
| 00209ba0 | `FUN_/func_00209ba0` | `bausSetDigitSprite` | inferred |
| 00209c00 | `FUN_/func_00209c00` | `bausGetDigitRaster` | inferred |

### H11 - bcm_panel.c (27 names, HIGH (inferred))

| addr | was | now | class |
| --- | --- | --- | --- |
| 0021f150 | `FUN_/func_0021f150` | `bcmPanelOpen` | inferred |
| 0021f3c0 | `FUN_/func_0021f3c0` | `bcmPanelClose` | inferred |
| 00222fa0 | `bcmPanel00222fa0` | `bcmPanelOpenOperationList` | inferred |
| 00223290 | `FUN_/func_00223290` | `bcmPanelDrawOperationList` | inferred |
| 00224150 | `FUN_/func_00224150` | `bcmPanelDrawOperationTexts` | inferred |
| 00224940 | `FUN_/func_00224940` | `bcmPanelDrawPersonaList` | inferred |
| 00225040 | `FUN_/func_00225040` | `bcmPanelDrawPersonaTexts` | inferred |
| 002254a0 | `FUN_/func_002254a0` | `bcmPanelOpenOverlay` | inferred |
| 002255f0 | `FUN_/func_002255f0` | `bcmPanelCloseOverlay` | inferred |
| 00225670 | `FUN_/func_00225670` | `bcmPanelRefreshOverlay` | inferred |
| 002257f0 | `FUN_/func_002257f0` | `bcmPanelDrawOverlayList` | inferred |
| 00226040 | `FUN_/func_00226040` | `bcmPanelDrawOverlayTexts` | inferred |
| 00226320 | `FUN_/func_00226320` | `bcmPanelInitListFrameQuads` | inferred |
| 002265d0 | `FUN_/func_002265d0` | `bcmPanelDrawListFrame` | inferred |
| 00227800 | `FUN_/func_00227800` | `bcmPanelDrawListFrameQuads` | inferred |
| 00227d10 | `FUN_/func_00227d10` | `bcmPanelInitOverlayFrameQuads` | inferred |
| 00227f30 | `FUN_/func_00227f30` | `bcmPanelDrawOverlayFrame` | inferred |
| 002289b0 | `FUN_/func_002289b0` | `bcmPanelDrawOverlayFrameQuads` | inferred |
| 00228e40 | `FUN_/func_00228e40` | `bcmPanelDrawSkillList` | inferred |
| 00229b40 | `FUN_/func_00229b40` | `bcmPanelDrawSkillTexts` | inferred |
| 0022a2b0 | `FUN_/func_0022a2b0` | `bcmPanelDrawItemList` | inferred |
| 0022ae80 | `FUN_/func_0022ae80` | `bcmPanelDrawItemTexts` | inferred |
| 0022b530 | `bcmPanel0022b530` | `bcmPanelIsOverlayAnimating` | inferred |
| 0022c0a0 | `FUN_/func_0022c0a0` | `bcmPanelHideConfirmedSkill` | inferred |
| 0022c210 | `FUN_/func_0022c210` | `bcmPanelInitConfirmedQuads` | inferred |
| 0022c2d0 | `FUN_/func_0022c2d0` | `bcmPanelDrawConfirmedPanelLayout` | inferred |
| 0022c5a0 | `FUN_/func_0022c5a0` | `bcmPanelDrawConfirmedPanel` | inferred |

### H12 - bp_root.c (19 names, HIGH (inferred))

| addr | was | now | class |
| --- | --- | --- | --- |
| 001fdec0 | `bpRoot001fdec0` | `bpRootCancelCommandDecision` | inferred |
| 001fe120 | `bpRoot001fe120` | `bpRootSuspendCommandPanels` | inferred |
| 001fe1a0 | `bpRoot001fe1a0` | `bpRootResumeCommandPanels` | inferred |
| 001fe220 | `FUN_/func_001fe220` | `bpRootIsInputReady` | inferred |
| 001fe3b0 | `bpRoot001fe3b0` | `bpRootCompleteSelection` | inferred |
| 001fe510 | `bpRoot001fe510` | `bpRootRequestSelection` | inferred |
| 001fe920 | `bpRoot001fe920` | `bpRootCancelTargetSelection` | inferred |
| 001fe9b0 | `bpRoot001fe9b0` | `bpRootShowActionNameBanner` | inferred |
| 001fea10 | `bpRoot001fea10` | `bpRootShowActionNameBannerFromArchive` | inferred |
| 001fef30 | `bpRoot001fef30` | `bpRootStartTurnPopup` | inferred |
| 001fef50 | `bpRoot001fef50` | `bpRootEnableDownMarkers` | inferred |
| 001fef70 | `bpRoot001fef70` | `bpRootDisableDownMarkers` | inferred |
| 001fef90 | `FUN_/func_001fef90` | `bpRootShowRoundUpDialog` | inferred |
| 001ff100 | `bpRoot001ff100` | `bpRootIsRoundUpDialogAnswered` | inferred |
| 001ff120 | `bpRoot001ff120` | `bpRootGetRoundUpDialogSelection` | inferred |
| 001ff140 | `bpRoot001ff140` | `bpRootCloseRoundUpDialog` | inferred |
| 001ff310 | `bpRoot001ff310` | `bpRootShowRushSpinner` | inferred |
| 001ff390 | `FUN_/func_001ff390` | `bpRootHidePartyPanelsForAction` | inferred |
| 001ff3b0 | `FUN_/func_001ff3b0` | `bpRootShowPartyPanelsAfterAction` | inferred |

### H13 - bpp_panel.c (5 names, HIGH (inferred))

| addr | was | now | class |
| --- | --- | --- | --- |
| 0022df10 | `FUN_/func_0022df10` | `bppPanelRenderQuads` | inferred |
| 0022e850 | `FUN_/func_0022e850` | `bppPanelGetConditionFrame` | inferred |
| 0022ea40 | `FUN_/func_0022ea40` | `bppPanelSetDigits` | inferred |
| 0022eb30 | `FUN_/func_0022eb30` | `bppPanelLayoutDigits` | inferred |
| 0022fa80 | `FUN_/func_0022fa80` | `bppPanelAnimateParameterLayout` | inferred |

### H14 - op_title.c (3 names, HIGH (inferred))

| addr | was | now | class |
| --- | --- | --- | --- |
| 00269500 | `opTitle00269500` | `opTitleStartIntro` | inferred |
| 00269550 | `opTitle00269550` | `opTitleStartOutro` | inferred |
| 002695b0 | `opTitle002695b0` | `opTitleSkipIntro` | inferred |

### H15 - br_data.c (3 names, HIGH (inferred))

| addr | was | now | class |
| --- | --- | --- | --- |
| 001fb1f0 | `FUN_/func_001fb1f0` | `brDataGetUpcomingSkills` | inferred |
| 001fc230 | `FUN_/func_001fc230` | `brDataHasUpcomingSkill` | inferred |
| 001fc3c0 | `FUN_/func_001fc3c0` | `brDataGetNextSkillLevel` | inferred |

### H16 - br_friend.c (1 names, HIGH (inferred))

| addr | was | now | class |
| --- | --- | --- | --- |
| 001fa4f0 | `FUN_/func_001fa4f0` | `brfApplyEquipmentPresets` | inferred |

### H17 - br_hero.c (2 names, HIGH (inferred))

| addr | was | now | class |
| --- | --- | --- | --- |
| 00262790 | `brHero00262790` | `brHeroCreate` | inferred |
| 00263170 | `brHero00263170` | `brHeroUpdate` | inferred |

### H18 - br_panel.c (2 names, HIGH (inferred))

| addr | was | now | class |
| --- | --- | --- | --- |
| 00236280 | `brPanel00236280` | `brPanelStartSlideIn` | inferred |
| 002362e0 | `brPanel002362e0` | `brPanelStartSlideOut` | inferred |

### H19 - br_root.c (4 names, HIGH (inferred))

| addr | was | now | class |
| --- | --- | --- | --- |
| 001f0ab0 | `FUN_/func_001f0ab0` | `brRootStartRewardPhase` | inferred |
| 001f1b20 | `FUN_/func_001f1b20` | `brRootBeginFadeOut` | inferred |
| 001f1b40 | `FUN_/func_001f1b40` | `brRootIsFadeOutPending` | inferred |
| 001f30b0 | `FUN_/func_001f30b0` | `brRootIsCardActive` | inferred |

### H20 - brp_param.c (1 names, HIGH (inferred))

| addr | was | now | class |
| --- | --- | --- | --- |
| 00276d10 | `FUN_/func_00276d10` | `brpParamInit` | inferred |

### H21 - brp_res.c (2 names, HIGH (inferred))

| addr | was | now | class |
| --- | --- | --- | --- |
| 0024bf80 | `FUN_/func_0024bf80` | `brpResRequestCombineMessages` | inferred |
| 0024c090 | `brpRes0024c090` | `brpResGetCombineMessages` | inferred |

### H22 - sfl_root.c (9 names, HIGH (inferred))

| addr | was | now | class |
| --- | --- | --- | --- |
| 001f4750 | `FUN_/func_001f4750` | `sflRootShowPickedCardMessage` | inferred |
| 001f4910 | `FUN_/func_001f4910` | `sflRootIsCardLoading` | inferred |
| 001f4930 | `FUN_/func_001f4930` | `sflRootBeginCardFadeOut` | inferred |
| 001f4970 | `FUN_/func_001f4970` | `sflRootIsCardFadeOutPending` | inferred |
| 001f4990 | `FUN_/func_001f4990` | `sflRootIsTutorialPending` | inferred |
| 001f53a0 | `FUN_/func_001f53a0` | `sflRootBeginReward` | inferred |
| 001f5510 | `FUN_/func_001f5510` | `sflRootEndShuffle` | inferred |
| 001f55e0 | `FUN_/func_001f55e0` | `sflRootStartCardSelection` | inferred |
| 001f5760 | `FUN_/func_001f5760` | `sflRootHasHeroPersona` | inferred |

### P01 - bai_main.c (2 names, provisional)

| addr | was | now | class |
| --- | --- | --- | --- |
| 0024c100 | `FUN_/func_0024c100` | `baiMainInit` | provisional |
| 0024cf00 | `FUN_/func_0024cf00` | `baiMainBegin` | provisional |

### P02 - bas_main.c (1 names, provisional)

| addr | was | now | class |
| --- | --- | --- | --- |
| 0024a7f0 | `FUN_/func_0024a7f0` | `brpBirthCreate` | provisional |

### P03 - bcm_main.c (7 names, provisional)

| addr | was | now | class |
| --- | --- | --- | --- |
| 002055f0 | `FUN_/func_002055f0` | `bcmIsSkillUsableInBattle` | provisional |
| 002065a0 | `FUN_/func_002065a0` | `bcmConfirmTacticTarget` | provisional |
| 002085e0 | `FUN_/func_002085e0` | `bcmSetPanelFadeOutRequest` | provisional |
| 00208630 | `FUN_/func_00208630` | `bcmClearPanelFadeOutRequest` | provisional |
| 00208680 | `FUN_/func_00208680` | `bcmSetPanelFadeOutHold` | provisional |
| 002086d0 | `FUN_/func_002086d0` | `bcmClearPanelFadeOutHold` | provisional |
| 00208860 | `FUN_/func_00208860` | `bcmPlayPartyVoiceForUnit` | provisional |

### P04 - bp_res.c (10 names, provisional)

| addr | was | now | class |
| --- | --- | --- | --- |
| 0021bab0 | `bpRes0021bab0` | `bpResIsLoading` | provisional |
| 0021c450 | `FUN_/func_0021c450` | `bpResGetPartyTexture` | provisional |
| 0021c640 | `FUN_/func_0021c640` | `bpResGetCommandMessage` | provisional |
| 0021c6b0 | `FUN_/func_0021c6b0` | `bpResGetActionMessage` | provisional |
| 0021c720 | `FUN_/func_0021c720` | `bpResGetSupportMessage` | provisional |
| 0021c790 | `FUN_/func_0021c790` | `bpResGetIntroRaster` | provisional |
| 0021c7e0 | `FUN_/func_0021c7e0` | `bpResNoOp` | provisional |
| 0021c860 | `bpRes0021c860` | `bpResIsTutorialArchiveLoading` | provisional |
| 0021c8b0 | `FUN_/func_0021c8b0` | `bpResGetTutorialBuffer` | provisional |
| 0021c930 | `bpRes0021c930` | `bpResFreeTutorialBuffers` | provisional |

### P05 - bp_tut.c (3 names, provisional)

| addr | was | now | class |
| --- | --- | --- | --- |
| 002518b0 | `FUN_/func_002518b0` | `bpTutStart` | provisional |
| 002519d0 | `FUN_/func_002519d0` | `bpTutIsActive` | provisional |
| 00251a20 | `FUN_/func_00251a20` | `bpTutClose` | provisional |

### P06 - bpc_main.c (2 names, provisional)

| addr | was | now | class |
| --- | --- | --- | --- |
| 00243150 | `FUN_/func_00243150` | `bpcDrawEntries` | provisional |
| 00245e00 | `FUN_/func_00245e00` | `bpcSetFlag80` | provisional |

### P07 - bpd_main.c (1 names, provisional)

| addr | was | now | class |
| --- | --- | --- | --- |
| 00253410 | `bpd00253410` | `bpdLoadSlots` | provisional |

### P08 - bpe_main.c (6 names, provisional)

| addr | was | now | class |
| --- | --- | --- | --- |
| 00249680 | `FUN_/func_00249680` | `sflEffIconInit` | provisional |
| 00249690 | `FUN_/func_00249690` | `sflEffIconDestroy` | provisional |
| 002496e0 | `FUN_/func_002496e0` | `sflEffIconBuild` | provisional |
| 00249c10 | `FUN_/func_00249c10` | `sflEffIconUpdate` | provisional |
| 0024a180 | `FUN_/func_0024a180` | `sflEffIconDraw` | provisional |
| 0024a230 | `FUN_/func_0024a230` | `sflEffIconSetColor` | provisional |

### P09 - bpp_main.c (4 names, provisional)

| addr | was | now | class |
| --- | --- | --- | --- |
| 0020fc40 | `bppMain0020fc40` | `bppMainHideForCommand` | provisional |
| 0020fc90 | `bppMain0020fc90` | `bppMainShowForCommand` | provisional |
| 0020fce0 | `bppMain0020fce0` | `bppMainHideForAnalyze` | provisional |
| 0020fd30 | `bppMain0020fd30` | `bppMainShowForAnalyze` | provisional |

### P10 - bsa_main.c (3 names, provisional)

| addr | was | now | class |
| --- | --- | --- | --- |
| 0020fe20 | `bsaMain0020fe20` | `bsaMainInit` | provisional |
| 00210d60 | `bsaMain00210d60` | `bsaMainBeginClose` | provisional |
| 00215830 | `bsaMain00215830` | `bsaMainGetTypeIconFrame` | provisional |

### P11 - gc_pose.c (15 names, provisional)

| addr | was | now | class |
| --- | --- | --- | --- |
| 0024db90 | `FUN_/func_0024db90` | `gcPoseAdvanceAll` | provisional |
| 0024dc10 | `FUN_/func_0024dc10` | `gcPoseUpdateAll` | provisional |
| 0024dc90 | `FUN_/func_0024dc90` | `gcPoseUpdate` | provisional |
| 0024f090 | `gcPose0024f090` | `gcPoseStart` | provisional |
| 0024f350 | `gcPose0024f350` | `gcPoseInitRandomPositionDefaults` | provisional |
| 0024f780 | `gcPose0024f780` | `gcPoseInitTranslationPosition` | provisional |
| 0024fe00 | `gcPose0024fe00` | `gcPoseSetMotionRotationMode` | provisional |
| 0024fe40 | `gcPose0024fe40` | `gcPoseInitRandomRotationDefaults` | provisional |
| 00250480 | `gcPose00250480` | `gcPoseStopTranslation` | provisional |
| 00250500 | `gcPose00250500` | `gcPoseStartLinearTranslation` | provisional |
| 00250b90 | `gcPose00250b90` | `gcPoseIsTranslating` | provisional |
| 00250c70 | `gcPose00250c70` | `gcPoseStopMotion` | provisional |
| 00250e70 | `gcPose00250e70` | `gcPoseIsMoving` | provisional |
| 00250ef0 | `gcPose00250ef0` | `gcPoseSetRandomRotationScale` | provisional |
| 00251010 | `gcPose00251010` | `gcPoseAdvance` | provisional |

### P12 - baus_main.c (4 names, provisional)

| addr | was | now | class |
| --- | --- | --- | --- |
| 00209c40 | `FUN_/func_00209c40` | `sflRewardGetEquipmentRows` | provisional |
| 00209c80 | `FUN_/func_00209c80` | `sflRewardGetPaymentRows` | provisional |
| 00209cc0 | `FUN_/func_00209cc0` | `sflRewardGetStatRows` | provisional |
| 00209d00 | `FUN_/func_00209d00` | `sflRewardGetConditionRows` | provisional |

### P13 - bcm_panel.c (7 names, provisional)

| addr | was | now | class |
| --- | --- | --- | --- |
| 00221b60 | `FUN_/func_00221b60` | `bcmPanelDrawTexts` | provisional |
| 00222870 | `bcmPanel00222870` | `bcmPanelResetCursor` | provisional |
| 0022b580 | `bcmPanel0022b580` | `bcmPanelInitHintIconQuads` | provisional |
| 0022b630 | `FUN_/func_0022b630` | `bcmPanelDrawHints` | provisional |
| 0022bcf0 | `FUN_/func_0022bcf0` | `bcmPanelDrawHintTexts` | provisional |
| 0022c0e0 | `FUN_/func_0022c0e0` | `bcmPanelShowConfirmedItem` | provisional |
| 0022c1d0 | `FUN_/func_0022c1d0` | `bcmPanelHideConfirmedItem` | provisional |

### P14 - bp_misc.c (2 names, provisional)

| addr | was | now | class |
| --- | --- | --- | --- |
| 001ff630 | `FUN_/func_001ff630` | `bpMiscGetPartyUnitCharId` | provisional |
| 001ff7f0 | `bpMisc001ff7f0` | `bpMiscHasPartyMember` | provisional |

### P15 - bp_root.c (16 names, provisional)

| addr | was | now | class |
| --- | --- | --- | --- |
| 001fdd20 | `bpRoot001fdd20` | `bpRootCreatePartyPanels` | provisional |
| 001fdd40 | `bpRoot001fdd40` | `bpRootRebuildPartyPanels` | provisional |
| 001fe270 | `bpRoot001fe270` | `bpRootBeginAnalyze` | provisional |
| 001fe2e0 | `bpRoot001fe2e0` | `bpRootBeginFullAnalysis` | provisional |
| 001fe350 | `bpRoot001fe350` | `bpRootEndAnalyze` | provisional |
| 001fe430 | `bpRoot001fe430` | `bpRootCancelSelection` | provisional |
| 001fea70 | `bpRoot001fea70` | `bpRootHideActionNameBanner` | provisional |
| 001feb70 | `bpRoot001feb70` | `bpRootIsAnalyzeActive` | provisional |
| 001febb0 | `bpRoot001febb0` | `bpRootIsAnalyzeTransitioning` | provisional |
| 001febf0 | `bpRoot001febf0` | `bpRootSetIntroMode` | provisional |
| 001fec50 | `bpRoot001fec50` | `bpRootStartIntroEffect` | provisional |
| 001fecc0 | `bpRoot001fecc0` | `bpRootIsIntroEffectActive` | provisional |
| 001ff330 | `bpRoot001ff330` | `bpRootHideRushSpinner` | provisional |
| 001ff3d0 | `FUN_/func_001ff3d0` | `bpRootShowSelectCursor` | provisional |
| 001ff3f0 | `FUN_/func_001ff3f0` | `bpRootHideSelectCursor` | provisional |
| 001ff410 | `FUN_/func_001ff410` | `bpRootSetSelectCursorPosition` | provisional |

### P16 - bp_tex.c (8 names, provisional)

| addr | was | now | class |
| --- | --- | --- | --- |
| 0021c9f0 | `bpTex0021c9f0` | `bpTexCreateFromSpr` | provisional |
| 0021cc20 | `FUN_/func_0021cc20` | `bpTexDestroy` | provisional |
| 0021cec0 | `FUN_/func_0021cec0` | `bpTexGetFrameUvMode` | provisional |
| 0021e170 | `FUN_/func_0021e170` | `bpTexSetQuadRotated` | provisional |
| 0021e380 | `FUN_/func_0021e380` | `bpTexSetQuadFrameMode` | provisional |
| 0021ea00 | `FUN_/func_0021ea00` | `bpTexGetDepth` | provisional |
| 0021eae0 | `FUN_/func_0021eae0` | `bpTexSetQuadUvCorners` | provisional |
| 0021eb80 | `FUN_/func_0021eb80` | `bpTexSetQuadUvRect` | provisional |

### P17 - bpp_panel.c (2 names, provisional)

| addr | was | now | class |
| --- | --- | --- | --- |
| 0022c8a0 | `FUN_/func_0022c8a0` | `bppPanelUpdateLayout` | provisional |
| 0022f3b0 | `FUN_/func_0022f3b0` | `bppPanelBuildParameterLayout` | provisional |

### P18 - op_title.c (3 names, provisional)

| addr | was | now | class |
| --- | --- | --- | --- |
| 002692d0 | `opTitle002692d0` | `opTitleSetup` | provisional |
| 00269c80 | `opTitle00269c80` | `opTitleSinf` | provisional |
| 00269ca0 | `opTitle00269ca0` | `opTitleCosf` | provisional |

### P19 - sfl_data.c (10 names, provisional)

| addr | was | now | class |
| --- | --- | --- | --- |
| 00209dc0 | `FUN_/func_00209dc0` | `sflDataGetCardRankRows` | provisional |
| 00209dd0 | `FUN_/func_00209dd0` | `sflDataGetCardRanges` | provisional |
| 00209e10 | `FUN_/func_00209e10` | `sflDataGetRewardRows` | provisional |
| 00209e20 | `FUN_/func_00209e20` | `sflDataGetBlankRanges` | provisional |
| 00209e60 | `FUN_/func_00209e60` | `sflDataGetSpanWeights` | provisional |
| 00209e70 | `FUN_/func_00209e70` | `sflDataGetActionRows` | provisional |
| 00209e80 | `FUN_/func_00209e80` | `sflDataGetShuffleRates` | provisional |
| 00209e90 | `FUN_/func_00209e90` | `sflDataGetShuffleSpeeds` | provisional |
| 0020ac80 | `FUN_/func_0020ac80` | `sflDataNoOp` | provisional |
| 0020ac90 | `FUN_/func_0020ac90` | `sflDataUpdatePanelModel` | provisional |

### P20 - bp_ifont.c (5 names, provisional)

| addr | was | now | class |
| --- | --- | --- | --- |
| 00238a50 | `bpIFont00238a50` | `bpIFontLayoutNumber` | provisional |
| 00238bf0 | `bpIFont00238bf0` | `bpIFontLayoutNumberRight` | provisional |
| 00238dc0 | `bpIFont00238dc0` | `bpIFontLayoutNumberCentered` | provisional |
| 00238fd0 | `bpIFont00238fd0` | `bpIFontSetDigitQuad` | provisional |
| 00239140 | `FUN_/func_00239140` | `bpIFontGetTexture` | provisional |

### P21 - br_data.c (5 names, provisional)

| addr | was | now | class |
| --- | --- | --- | --- |
| 001fb3f0 | `FUN_/func_001fb3f0` | `brDataFindEquipmentPresetRange` | provisional |
| 001fb4b0 | `FUN_/func_001fb4b0` | `brDataFindLearnRange` | provisional |
| 001fb560 | `FUN_/func_001fb560` | `brDataChooseShiftPersona` | provisional |
| 001fbfa0 | `FUN_/func_001fbfa0` | `brDataAdjustPersonaExperience` | provisional |
| 001fc1f0 | `FUN_/func_001fc1f0` | `brDataGiveHeroStartExp` | provisional |

### P22 - br_friend.c (3 names, provisional)

| addr | was | now | class |
| --- | --- | --- | --- |
| 001f9d70 | `brf001f9d70` | `brfFlagEquipmentChanged` | provisional |
| 001fa0d0 | `FUN_/func_001fa0d0` | `brfInitFriendEquipment` | provisional |
| 001fb130 | `FUN_/func_001fb130` | `brfEvolvePartyPersona` | provisional |

### P23 - br_item.c (4 names, provisional)

| addr | was | now | class |
| --- | --- | --- | --- |
| 0025d8a0 | `brItem0025d8a0` | `brItemSetupQuads` | provisional |
| 0025f5d0 | `FUN_/func_0025f5d0` | `maestroBlobSetQuad` | provisional |
| 0025fb60 | `FUN_/func_0025fb60` | `maestroBlobGetEntryUvRect` | provisional |
| 0025fc50 | `FUN_/func_0025fc50` | `maestroBlobSetQuadEdge` | provisional |

### P24 - br_lvpnl.c (3 names, provisional)

| addr | was | now | class |
| --- | --- | --- | --- |
| 00275a80 | `FUN_/func_00275a80` | `brLvpnlShutdown` | provisional |
| 00275a90 | `FUN_/func_00275a90` | `brLvpnlCreate` | provisional |
| 002760f0 | `FUN_/func_002760f0` | `brLvpnlLayout` | provisional |

### P25 - br_panel.c (6 names, provisional)

| addr | was | now | class |
| --- | --- | --- | --- |
| 00234a00 | `brPanel00234a00` | `brPanelSetRewards` | provisional |
| 00235010 | `brPanel00235010` | `brPanelUpdate` | provisional |
| 00235f30 | `brPanel00235f30` | `brPanelSetNumber` | provisional |
| 00235ff0 | `brPanel00235ff0` | `brPanelLayoutNumber` | provisional |
| 002361d0 | `brPanel002361d0` | `brPanelSetDigitFrame` | provisional |
| 00236340 | `brPanel00236340` | `brPanelIsSliding` | provisional |

### P26 - br_res.c (6 names, provisional)

| addr | was | now | class |
| --- | --- | --- | --- |
| 00233d70 | `brRes00233d70` | `brResGetPanelTexture` | provisional |
| 00233df0 | `brRes00233df0` | `brResGetPanelRaster` | provisional |
| 002345d0 | `brRes002345d0` | `brResGetBuffer` | provisional |
| 00234690 | `brRes00234690` | `brResSetIconTexture` | provisional |
| 00234710 | `brRes00234710` | `brResCopyData` | provisional |
| 002347e0 | `brRes002347e0` | `brResGetData` | provisional |

### P27 - br_root.c (10 names, provisional)

| addr | was | now | class |
| --- | --- | --- | --- |
| 001f0a60 | `FUN_/func_001f0a60` | `brRootDestroyCardTask` | provisional |
| 001f10b0 | `FUN_/func_001f10b0` | `brRootAdvanceLevelUpMessage` | provisional |
| 001f10f0 | `FUN_/func_001f10f0` | `brRootFadeOutLevelUp` | provisional |
| 001f1140 | `FUN_/func_001f1140` | `brRootStartLearnedSkillMessage` | provisional |
| 001f1aa0 | `FUN_/func_001f1aa0` | `brRootReadShuffleResult` | provisional |
| 001f1c20 | `FUN_/func_001f1c20` | `brRootDestroyBattleResult` | provisional |
| 001f1c50 | `brRoot001f1c50` | `brRootGetWork` | provisional |
| 001f1c90 | `FUN_/func_001f1c90` | `brRootShowRewardPanel` | provisional |
| 001f30d0 | `FUN_/func_001f30d0` | `brRootDestroyTaskHierarchy` | provisional |
| 001f30f0 | `FUN_/func_001f30f0` | `brRootInitShuffleCamera` | provisional |

### P28 - brp_birth.c (6 names, provisional)

| addr | was | now | class |
| --- | --- | --- | --- |
| 0024ab10 | `FUN_/func_0024ab10` | `brpBirthStartPersona` | provisional |
| 0024abd0 | `brpBirth0024abd0` | `brpBirthStartSuitCard` | provisional |
| 0024ac40 | `brpBirth0024ac40` | `brpBirthIsLoading` | provisional |
| 0024ac90 | `FUN_/func_0024ac90` | `brpBirthDestroy` | provisional |
| 0024adf0 | `FUN_/func_0024adf0` | `brpBirthUpdate` | provisional |
| 0024b8a0 | `FUN_/func_0024b8a0` | `brpBirthDraw` | provisional |

### P29 - brp_param.c (13 names, provisional)

| addr | was | now | class |
| --- | --- | --- | --- |
| 00276d90 | `FUN_/func_00276d90` | `brpParamCreate` | provisional |
| 00277070 | `FUN_/func_00277070` | `brpParamReleaseTexts` | provisional |
| 002771f0 | `FUN_/func_002771f0` | `brpParamLayout` | provisional |
| 00279120 | `FUN_/func_00279120` | `brpParamReleaseSkillTexts` | provisional |
| 002791b0 | `FUN_/func_002791b0` | `brpParamAddSkillText` | provisional |
| 002792c0 | `FUN_/func_002792c0` | `brpParamReleaseLabel` | provisional |
| 00279330 | `FUN_/func_00279330` | `brpParamSetLabel` | provisional |
| 00279750 | `FUN_/func_00279750` | `brpParamStartSkillTimer` | provisional |
| 002797a0 | `FUN_/func_002797a0` | `brpParamIsSkillTimerRunning` | provisional |
| 002797f0 | `FUN_/func_002797f0` | `brpParamEnableSkillCursor` | provisional |
| 00279840 | `FUN_/func_00279840` | `brpParamDisableSkillCursor` | provisional |
| 00279890 | `FUN_/func_00279890` | `brpParamSetCursor` | provisional |
| 002798f0 | `FUN_/func_002798f0` | `brpParamHide` | provisional |

### P30 - brp_res.c (6 names, provisional)

| addr | was | now | class |
| --- | --- | --- | --- |
| 0024ba30 | `brpRes0024ba30` | `brpResInit` | provisional |
| 0024ba50 | `FUN_/func_0024ba50` | `brpResShutdown` | provisional |
| 0024bb30 | `FUN_/func_0024bb30` | `brpResUpdate` | provisional |
| 0024bed0 | `brpRes0024bed0` | `brpResIsBirthArchiveLoading` | provisional |
| 0024bf20 | `brpRes0024bf20` | `brpResGetArchiveData` | provisional |
| 0024c040 | `brpRes0024c040` | `brpResIsCombineMessagesLoading` | provisional |

### P31 - brp_root.c (4 names, provisional)

| addr | was | now | class |
| --- | --- | --- | --- |
| 00275520 | `FUN_/func_00275520` | `brpRootDestroy` | provisional |
| 002755d0 | `FUN_/func_002755d0` | `brpRootStart` | provisional |
| 002757e0 | `FUN_/func_002757e0` | `brpRootLoadResources` | provisional |
| 002758e0 | `FUN_/func_002758e0` | `brpRootSetupPersonaDisplay` | provisional |

### P32 - sfl_root.c (5 names, provisional)

| addr | was | now | class |
| --- | --- | --- | --- |
| 001f3270 | `FUN_/func_001f3270` | `sflRootBuildCardList` | provisional |
| 001f4650 | `FUN_/func_001f4650` | `sflRootStoreSetupParams` | provisional |
| 001f54a0 | `FUN_/func_001f54a0` | `sflRootShowCardWarning` | provisional |
| 001f56b0 | `FUN_/func_001f56b0` | `sflRootAdvancePickCounter` | provisional |
| 001f5810 | `FUN_/func_001f5810` | `sflRootIsCardSceneIdle` | provisional |

### G-FUSION - bcm_main.c, bp_res.c, bpe_main.c, bp_root.c (8 names, mixed)

| addr | was | now | class |
| --- | --- | --- | --- |
| 002078a0 | `FUN_/func_002078a0` | `bcmStartFusionSpellMessage` | inferred |
| 00208010 | `bcmIsCurrentUnitTutorialPending` | `bcmIsFusionSpellMessagePending` | inferred |
| 0021c550 | `FUN_/func_0021c550` | `bpResGetFusionSpellMessage` | provisional |
| 00249420 | `FUN_/func_00249420` | `bpeStartFusionSpellMessage` | inferred |
| 00249650 | `FUN_/func_00249650` | `bpeIsFusionSpellMessagePending` | inferred |
| 001fea90 | `bpRootIsCurrentUnitTutorialPending` | `bpRootIsFusionSpellMessagePending` | inferred |
| 001feab0 | `FUN_/func_001feab0` | `bpRootStartFusionSpellMessage` | provisional |
| 001feb30 | `bpRoot001feb30` | `bpRootIsFusionSpellMessageActive` | provisional |

### G-GIFT - br_data.c (3 names, mixed)

| addr | was | now | class |
| --- | --- | --- | --- |
| 001fba70 | `FUN_/func_001fba70` | `brDataRollGiftItem` | inferred |
| 001fbca0 | `FUN_/func_001fbca0` | `brDataCountGiftItemPool` | provisional |
| 001fbd50 | `FUN_/func_001fbd50` | `brDataGetGiftItemPoolEntry` | provisional |

### D1 - baus_main.c (2 names, HIGH (inferred))

| addr | was | now | class |
| --- | --- | --- | --- |
| 006892c0 | `FUN_/func_006892c0` | `gSflRewardPaymentRowsJourney` | inferred |
| 0068ab80 | `FUN_/func_0068ab80` | `gSflRewardPaymentRowsAnswer` | inferred |


## Orpheus references (read-only `git grep` in Orpheus `origin/main`, excluding `parked/p4` and the decomp submodule)

```
REF origin/main 35fe3a8f5
old names: 18 hits in 5 files
  UPSTREAM.md: lines [16, 30] :: ['bpRoot001fecc0', 'brf001f9d70', 'gcPose00251010']
  config/mirror_fixes_late.txt: lines [73] :: ['bpRoot001fe9b0']
  docs/decomp_followups.md: lines [586] :: ['bpRoot001fecc0']
  docs/p3/bug-classes.md: lines [89, 190] :: ['bpRoot001fe9b0', 'bpRoot001fecc0']
  tools/p3/data/twinmap.tsv: lines [424, 778, 1399, 1829, 1849, 3976, 5268, 5289, 5401, 5445, 5562, 8309] :: ['bcmIsCurrentUnitTutorialPending', 'bcmPanel00222fa0', 'bpMisc001ff7f0', 'bpRoot001fdec0', 'bpRoot001fe270', 'bpRoot001fe2e0', 'bpRoot001fec50', 'brRes00233d70', 'brRes00233df0', 'brRoot001f1c50', 'brpRes0024c090', 'gcPose0024fe00']
placeholder spellings of the renamed addresses: 31 hits in 11 files
  config/bounds_ledger.tsv: lines [32, 34, 35] :: ['fun_00204480', 'func_001f3270', 'func_001fb560']
  config/mirror_fixes_late.txt: lines [73, 74, 163] :: ['fun_001ff410', 'fun_00248500', 'func_001fe9b0', 'func_002441b0']
  config/widescreen_sites.tsv: lines [33, 34, 35, 94] :: ['fun_0022c8a0']
  docs/p3/INPUT-SCRIPTS.md: lines [116] :: ['fun_00201af0']
  docs/p3/M3-REPORT.md: lines [414, 423] :: ['fun_0024c100', 'func_002441b0']
  docs/p3/ORACLE.md: lines [288] :: ['func_001f3270']
  docs/p3/WIDESCREEN-ROWS.tsv: lines [170, 178, 186, 187, 195] :: ['fun_0022c8a0', 'func_0022c8a0']
  docs/p3/WIDESCREEN.md: lines [73, 137] :: ['func_0022c8a0']
  docs/p3/bug-classes.md: lines [89, 112, 141, 302, 411, 442, 483, 534] :: ['fun_001ff410', 'fun_00201af0', 'fun_00204480', 'func_001f3270', 'func_001fb130', 'func_001fb560', 'func_002441b0', 'func_002496e0']
  src/platform/pad/input_script.c: lines [1620] :: ['fun_00201af0']
  tools/p3/data/override_map.tsv: lines [64] :: ['func_002055f0']
```

The Orpheus hits are comments, mirrors and twin maps keyed by the old names (`tools/p3/data/twinmap.tsv` carries 16 old names, `config/widescreen_sites.tsv` and
`docs/p3/WIDESCREEN*` the `FUN_0022c8a0`, `src/platform/pad/input_script.c:1603` spells `FUN_00201af0` = `bcmIsInputLocked`): they follow with the next decomp submodule bump; nothing
in the decomp reads them.

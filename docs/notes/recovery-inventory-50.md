# Recovery inventory 50: w3-social: the reviewed readability-wave-3 names, fields, enum and header comments for Shuffle Time, the battle panels and the social link scripts

(from `p3fes-complete` `d2da04afe0` =; status reference the baseline report; the branch merged `p3fes-complete` twice: `3a431038a3` (the w3-cal batch landed, before) and `ff48bc1d78` (, status reference the baseline report; the final gates ran against it)). Input: <worktree> (w3rev-social's final answer on the batch's proposals: 109 HIGH
names in G01-G20, 12 HIGH field rows, 118 comments) and `w3rev-social.tsv` (reasons, pattern notes). One commit per group, then the field, enum and comment commits.
Nothing is merged or published. the gates ran on epyc (`~/p3decomp/w3s`, podman image `localhost/p3decomp-ci`).

| kind | rows in the list | applied |
| --- | ---: | ---: |
| function renames (G01 11, G03 1, G04 1, G05 8, G06 5, G07 6, G08 4, G09 6, G10 2, G11 10, G12 11, G13 9, G14 8, G15 3, G16 6, G17 1, G18 4, G19 2, G20 11) | 109 | **109** |
| of which replaced an address-spelled module name (32) or a wrong real name (11) | 43 | 43 |
| parameter / local rows (`params_locals` column, old != new) | 19 (22 pairs) | **16 rows (19 pairs)**; 3 pairs skipped (below) |
| field rows (SflCardNode retype: 3 rows, one commit; SflResultWork 7; ComuDayEvent 2) | 12 | 12 |
| enum fix (FLD_MAJOR_CITY used as the Shuffle Time suit label) | 1 | 1 (three sites) |
| header comments (111 as written, 7 corrected in the list) | 118 | **118** |
| enums / flags proposals of the review | - | not applied, by instruction |

Class of the 109 new `config/name_sources.txt` lines: `inferred` 109 (the list: no whole-identifier retail string exists for any of them; `nmlist.c`, `bpm_main.c`, `sfl_card.c` are unit witnesses only). Of the 109, 43 replaced an existing spelling: 32 address-spelled module names (`sflResult001f9170`, `bppMain0020ed50`, `sflCard00253560`, `scrComu00360280`, `ComuData_FUN_003c4210`, ...) and 11 wrong real names (`scrComuGetCommunityId`,
`scrComuCreateMessageWindow`, `scrComuCreateSecondWindow`, `Day_GetCurrentDayString`, `comuDataRemoveAndReleaseNode`, `comuDataClearList`, `bpTexSortVisibleNodes`, `bpTexResetNodes`, `bpTexStartShuffle` / `bpTexStopShuffle`, and `bpcInit`, swapped into `bpmInit`); the other 66 were `FUN_` / `func_` placeholders.

## Commits

| commit | group | what |
| --- | --- | --- |
| `732ccaa127` | G01 | sfl_result.c: 11 names (brReward*: init/shutdown/start/update/draw/IsActive, the card-suit and persona-list helpers) + 1 param |
| `a47dcee0d2` | G03 | gc_model.c: pscModelDraw |
| `a3d41e29c7` | G04 | sfl_res.c: bppMainInit |
| `8f0b5d25a8` | G05 | sfl_psel.c: 8 names (sflPsel*) + 4 params/locals |
| `037d2cf92d` | G06 | gc_res.c: 5 names (gcRes*) + 2 params |
| `01a1d795a9` | G07 | sfl_ground.c: 6 names (sflGround*, sflPanelInit), sflGroundInit is NONMATCHING (renamed in the draft and the INCLUDE_ASM branch) |
| `f98153e50e` | G08 | sfl_panel.c: 4 names (sflPanel*) + 1 local |
| `52a7da6d81` | G09 | bi_main.c: 6 names (biMain*, biSlotSetUnit) |
| `8658933c2d` | G10 | bpc_main.c / bi_main.c: 00248490 bpcInit -> bpmInit (bpm_main.c's init), then 00242c40 takes bpcInit; one commit |
| `36d44013ce` | G11 | sfl_camera.c: 10 names (sflCamera*, gcPoseInit) |
| `e0e1cd282c` | G12 | sfl_card.c / bpd_main.c: 11 names (sflCard*; the bpTex amendments sflCardDraw, sflCardStartSelection, sflCardStopSelection; sflCardInit) + 4 params, sflCardGetRootCount prototype unified in bp_tex.h |
| `48386f1803` | G13 | sfl_cursor.c / sfl_script.c: 9 names (sflCursor*, datInitShufflePickCounter) + 2 locals |
| `0b419de40d` | G14 | sfl_count.c / sfl_cursor.c: 8 names (sflCount*, bpDialogInit) |
| `b47f5483fa` | G15 | br_item.c / sfl_psel2.c: 3 names (sflPselOverlay*) |
| `badec7641f` | G16 | scrComuCommand.c: 6 names (scrComu* wrong-existing renames + 3 handlers, evtWorkSetJumpFrame) + 1 param |
| `5f4948108f` | G17 | comuSasoi.c: comuSasoiGetCandidates |
| `5779817587` | G18 | comuEventExec.c: 4 names (comuEventExecStep, comuGetEventPlaceName / LinkTitle / LinkShortName) + 1 param |
| `80c6f71425` | G19 | comuData.c: comuDataGetWeekdayName (wrong-existing Day_GetCurrentDayString), comuDataGetDayEventPitch + 1 param |
| `90a867c319` | G20 | comuData.c: nmlist.c library, 11 names (nmList*; nmListRemoveAndFreeNode / nmListClear rename the comuData-named ones) |
| `2a3d0060e9` | F1 | SflCardNode: unk_0x618[0x994] + spreadOffset + unk_0xfb8[8] -> embedded PanelTileMesh tileMesh (PanelTileVertex / PanelTileMesh moved from gc_model.c to gc_model.h, sizeof 0x9a8 check); MATCH unchanged |
| `c99dab5042` | F2 | SflResultWork: unkIds1/2 -> dismissedIds/obtainedIds, unkCount1/2 -> dismissedCount/obtainedCount, unkCursor1/2 -> dismissedCursor/obtainedCursor, bonusRate -> expPercent (23 uses) |
| `a7a2c2ec57` | F3 | ComuDayEvent: nameIdx -> pitchIdx, values -> prices; static unkStrings1 -> sDayEventPitches |
| `1df855b85c` | E1 | SflSuit enum (sfl_suit.h): FLD_MAJOR_CITY was the label of Shuffle Time suit 1 in sfl_result.c, sfl_root.c and gc_res.c; the suit switches use SFL_SUIT_SWORD/COIN/WAND/CUP (byte-identical) |
| `4f9d5d997e` | C1 | header comments: 118 functions (111 as written, 7 corrected), above the FUN_ marker |
| `ae7fbf1e52` | merge | Merge p3fes-complete (3a431038a3: w3-cal lands, before) into a work branch: conflicts were the name_sources tail (both batches' lines kept) and one extern pair in _h_camp_system.c (comuGetLinkShortName + clndIsHolidayOrSundayAt) |
| `716ddfd727` | - | w3-social: name_truth_baseline: 6 resolved findings pruned (sflCardDraw, sflCardGetRootCount, sflCardStartSelection/StopSelection, nmListRemoveAndFreeNode, nmListClear: the names now sit in their own units), 4 outlier lines added (sflPanelInit, gcPoseInit, sflCursorShutdown, sflCountInit: unit-boundary functions by address, ... |
| `4a43ac16ec` | - | w3-social: placeholder spellings of the 109 renamed addresses respelled in docs/matching-levers.md, recovery_playbook.md and tu_census.md |
| `74c8d2a8e0` | merge | Merge p3fes-complete (ff48bc1d78) into a work branch: progress/metrics.json only |
| `598d623742` | - | readability baseline lowered (fn_placeholder 3,548 -> 3,482, fn_addr_named 374 -> 342, fn_ph_refs 14,469 -> 14,277, fn_nocomment 1,599 -> 1,512, field_unk_touched 530 -> 529, field_unk_untouched 1,527 -> 1,526, param_unnamed_proto 348 -> 347, unit_findings 74 -> 72, prov_upstream_unreviewed 1,266 -> 1,237, prov_known_wrong ... |

## What I skipped, and what I changed against the list

1. **Three parameter / local pairs are not applied**: `001f9680 req->request` (brRewardHasEntry: the parameter is already called `request`; the local `req` is its alias, so the row would redeclare it), `0025a110 cursor->work`
   (sflCursorInit: the function already has a local `SflCursorWork* work = cursor;`; the tool refuses a redeclaration) and `003604a0 value->points` (scrComuAddSocialLinkExp: applied first, then reverted by hand: the one local `value`
   first holds the result of `datIsSocialLinkIdValid` and is asserted, then the experience; `points` would mislabel the first use and splitting the local changes the register use). The 5 other rows whose old name is a
   **local** rename the local (the param tool reports it): `personaCount` (00215b00), `refresh` (00215fc0), `panel` (0023e970), `a` / `b` (00253920), `voiceId` (0025b440).
2. **Reasons**: 13 of the 109 `name_sources` reasons were written by hand (the list's cells were clipped at 410 characters or quoted placeholder functions, "the batch" or "own read": 00248490, 002534d0, 00254b90, 00255130, 00255f80,
   00255fe0, 0035fd80, 00360a40, 00360b00, 003c4130, 003c49e0, 003c4a90, 00260970). `nmListClear`'s list reason said it calls `nmListRemoveAndFreeNode`; the body inlines the same steps (onDestroy, memset, RwFree per node) and
   then resets head, tail, cursor and count: the reason says that. Nothing in a reason quotes the community table (the review dropped it).
3. **G10 (one commit, in the list's order)**: `00248490` `bpcInit` -> `bpmInit` first (`tools/rename.py` run on bpc_main.c, where the function is defined by address), then `00242c40` takes `bpcInit` (run on bi_main.c). The
   `name_sources` reasons of `sBpc324` ("used by bpcInit" -> `bpmInit`), `gBpcWork` ("FUN_00242c40 stores it" -> `bpcInit`) and `bpcShutdown` ("pairs with bpcInit": the tool's one-pass rewrite turned it into `bpmInit`; fixed by
   hand to `bpcInit`) and the comment in bpc_main.h follow. The prototype of `bpmInit` moved from bp_root.c's local `FUN_00248490(void*)` to **bpm_main.h**, typed with `BpcPanelWork *`; the typed prototype needs the
   argument typed: `BpRootWork.messagePanel` was `u8[0x610]`, now `BpcPanelWork messagePanel` (same offset 0x32910 and size 0x610; `bpmInit(&workData->messagePanel)`; the `void*` prototype was a `proto_conflicts` gate
   failure: "bpmInit: 1 disagreeing site"). Both fixes were folded into the G10 commit. The optional follow-ups (`BpcPanelWork` -> `BpmWork`, `sBpc324` -> `gBpmWork`) are **not done**.
4. **G12**: `sflCardGetRootCount` joined `bpTexResetNodes` (`s32 ...(void)` in bp_tex.h) with two local declarations of `func_00255130` (`u32 sflCardGetRootCount;` in sfl_panel.c, `extern u32 ...(void)` in sfl_root.c):
   `COMPILE_ERROR` of 29 functions (redeclared). Both local declarations are removed (the units include bp_tex.h); the units are status-identical. The four `config/name_reviewed.txt` lines of the renamed
   prefix-slip names (`namerev1 wrong ... -> sflCardResetNodes` etc.) became `right high w3rev-social` (`sflCardGetRootCount`, `sflCardDraw`, `sflCardStartSelection`, `sflCardStopSelection`).
5. **G07**: `sflGroundInit` (00239170) is NONMATCHING; the tool renamed it in the `#ifdef NON_MATCHING` body and in the `INCLUDE_ASM("Main/Social/sfl_ground", sflGroundInit)` branch; the unit status is identical (7 NONMATCHING
   in the tree before and after).
6. **F1, the SflCardNode retype** (`unk_0x618[0x994]` + `spreadOffset` + `unk_0xfb8[8]` -> `PanelTileMesh tileMesh`): done, as the list's first choice. `PanelTileVertex` / `PanelTileMesh` moved from gc_model.c to
   `include/Main/Social/gc_model.h` (with a `sizeof == 0x9a8` check), `sfl_card.h` includes it, `leaf->tileMesh.lightPosition = spread`, `func_0020cd50(&node->panel, &node->tileMesh)`. Codegen re-check on epyc: the 581 functions of
   the includers (br_root, sfl_root, brp_birth, eff_afpack, sfl_card, gc_model, ...) all MATCH / NONMATCHING as before, normalized_diff unchanged. The three-field rename fallback was not needed. `sizeof(SflCardNode) == 0x1264` still holds.
7. **F2/F3**: `SflResultWork` seven renames (23 uses in sfl_result.c / .h) with new field comments; `ComuDayEvent.nameIdx` -> `pitchIdx` (reader `scrComuStartDayEventForLink`), `values[3]` -> `prices[3]` (3 uses), the static `unkStrings1` ->
   `sDayEventPitches` (comuData.c; the comment above it said "Will see were those strings are used": now says what they are). `sflResult001f9100` / `001f9770` reach the fields by raw offsets today: left alone, as the list says.
8. **E1, the enum false hit**: `FLD_MAJOR_CITY` was the case label of Shuffle Time suit 1 in **three** places: sfl_result.c (the reward switch; the list named this one), sfl_root.c (the repeat-pick switch; the list named this one) and
   **gc_res.c** (the texture file prefix switch `sord / coin / wand / cup`, which the list did not name). New `include/Main/Social/sfl_suit.h`: `SFL_SUIT_SWORD 0 / COIN 1 / WAND 2 / CUP 3` (retail `sSflSuitNames` 0x684610); the
   switches use the enumerators for all four cases (and the three assigned suit values of the sfl_root.c switch); the `k_majorIds.h` includes of the three files went (nothing else used them). Byte-identical (69 functions).
9. **Comments (118)**: inserted above each `// FUN_` marker (below any pragma / measured-note block), wrapped at 118 columns, line endings kept. The list's rule "functions that have no comment today": 20 of them have only lever / matching notes
   *inside* the body (`/* Lever E.5 ... */`, `// measured: ...`, `// Residual: ...`) and 4 have a measured note above the marker; these are not descriptions, so the header comment was added (same reading as w2-fclshop's note). One
   respelling the list did not carry: the comment of 001f6a60 quotes `func_001f99f0`, which the tree spells `sflResult001f99f0` (not renamed by this batch). Two placeholders stay on purpose: `func_0020c660` (00258b40, the list's own rule) and
   `FUN_003bffa0` (0035f7a0: w3-cal's `comuTimerFindSchoolSceneEvent` lands first: w3-cal did not apply its `comuTimerFindSchoolSceneEvent` name (the function is still `FUN_003bffa0` at, only its header comment was added there), so the comment quotes the placeholder, which exists; if the name lands later the comment follows with the usual respelling).
10. **Truth gate**: `name_audit --gate` (truth gate) first failed with **4 new `outlier` findings**: `sflPanelInit` (0023d7a0, the last function of sfl_ground.c by address; retail unit sfl_panel.c), `gcPoseInit` (0024da00, sfl_camera.c; unit gc_pose.c),
   `sflCursorShutdown` (0025a120, sfl_script.c; unit sfl_cursor.c) and `sflCountInit` (0025b4a0, sfl_cursor.c; unit sfl_count.c): the unit-boundary names the list asks for ("the retail unit of 0020ed50 is bppMain", "0023d7a0 is the last function of
   sfl_ground.c"). The truth baseline is a shrink-only debt list, so I weighed w1-cmd's choice (skip the three unit-boundary names) against the list: here the batch's own renames also **resolved** 6 baseline findings (`sflCardDraw`,
   `sflCardGetRootCount`, `sflCardStartSelection`, `sflCardStopSelection`: the `bpTex*` names claimed bp_tex.c inside sfl_card.c's code; `nmListRemoveAndFreeNode`, `nmListClear`: `comuData*` names inside the nmlist.c range), so the net is
   **79 -> 77** lines (6 pruned, 4 added) and `unit_findings` falls 74 -> 72 in the ratchet (the totals ratchet passes; per-unit warnings `sfl_camera.c`, `sfl_cursor.c`, `sfl_ground.c` +1 and `sfl_script.c` +1 are area warnings only). The four names
   are applied and listed; they leave the list when the boundary batch moves the functions into their own units. (The commit message of `716ddfd727` says "78 -> 76": the baseline had 79 lines at/555, 77 after the commit.)
11. **Not applied by design**: the 134 medium and 41 low rows, the prefix-slip block rows 50-78 except the three amendments, the wrong-existing rows 00258140 / 00360ab0 / 00360250, the enums / flags proposals.


## Gates (epyc, `~/p3decomp/w3s`, tip `74c8d2a8e0` = the merge of; `batch.out` in the evidence folder)

Quoted from the run (clock times are epyc UTC; started 20:59:05, done 21:23:25). A first full run on the preview merge with w3-cal (`3a431038a3`, `716ddfd727`, 20:14-20:37) had the same results; the run is the one below.

| gate | result |
| --- | --- |
| full `tools/verify.py` vs the baseline report | `first-party functions scanned: 8245`, `MATCH 8238 (99.9%)`, `NONMATCHING 7`, `COMPILE_ERROR=0`; `14049 14049 differences: []` (status-identical) |
| `reloc_audit --gate` | rc=0, "0 functions reference at least one call target that is not the address retail calls" |
| `name_audit --gate` (truth gate) | rc=0, "name truth gate: no finding beyond the baseline (77 on the debt list)" (79 at: 6 pruned, 4 added, see 10). The Persona 4 checkout is not mounted in the container: p4-body / p4-weak are skipped, as in the other epyc runs |
| `name_dupes --gate` | rc=0, "every registered address has one name" |
| `return_audit --gate` | rc=0, "2907 finding(s): 152 hard (9 first-party, 143 third-party), 0 new, 0 allowlist/baseline problem(s)" |
| `defuse_check --gate` | rc=0, "conflicts: 0 \| sites: 0 \| allowed: 33 \| stale: 0" |
| `ninja protos lint literals data reloc defuse` | rc=0 (`decomp_lint: 549 files, 0 findings`) |
| `proto_conflicts --gate --lint` | rc=0 (the first run of the pre-merge tree failed: "bpmInit: 1 disagreeing site(s), not in the baseline", fixed in the G10 commit, see 3) |
| `eol_check ff48bc1d78` | "96 changed file(s); 0 with a wrong line ending" |
| `plausibility_audit --gate --callcast --unions --unions2 --puns --launder --pragmas --rwslots --argcast` | rc=0, every findings |
| `ninja readability` / `readability.py --gate` | rc=0, "no count above the baseline" (`btlEffect.c magic_key 33 > 32` is an area warning that exists without this batch; the four per-unit `unit_findings` warnings are the four outlier names, see 10); the baseline was lowered with `--update --write-docs` (10 totals fell) |
| `pytest -q tests` | 1256 passed, 4 skipped, 12 subtests passed in 402.85s (the first run of the pre-merge tree: `test_name_truth` and `test_proto_conflicts` failed on the two findings above) |
| `configure.py --force-split` + `ninja` | rc=0, `loadable image sha1: 9203646d9aa48ff24eb4ba4b328b02df468a9483  OK`, `SLUS_216.21 sha1: 3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb  OK`, `check config/checksum.sha1` ran |
| `link_report` vs a fresh base build of `ff48bc1d78` (`~/p3decomp/w3sb`, `linked_report.base555.json`) | scalar fields equal: True; `linked_functions 9396 9396`; same addresses and files linked: True; name fields that differ: **108** (the 109 renames minus `sflGroundInit`, which is NONMATCHING and linked from retail's bytes); `plan_sha1` differs, as in the other batches (it hashes names) |
| `progress.py --check-dir progress` | "game code 99.79% (8,238 of 8,245 functions, 3,525,924 of 3,533,252 bytes), whole executable 74.80%" (unchanged) |

Readability counts ( baseline -> now): `fn_placeholder` 3,548 -> 3,482, `fn_addr_named` 374 -> 342, `fn_ph_refs` 14,469 -> 14,277, `fn_nocomment` 1,599 -> 1,512, `field_unk_touched` 530 -> 529,
`field_unk_untouched` 1,527 -> 1,526, `param_unnamed_proto` 348 -> 347, `unit_findings` 74 -> 72, `prov_upstream_unreviewed` 1,266 -> 1,237, `prov_known_wrong` 40 -> 36.
Functions with a real name 4,760 (54.8%) -> 4,858 (56.0%), with a comment 2,138 (24.6%) -> 2,227 (25.7%).

## The merges

a work branch was the batch that landed first. `p3fes-complete` was merged twice: at `3a431038a3` (**2 conflicts**: `config/name_sources.txt`, one hunk at the tail where both batches appended their lines: both sides kept, 109 + 75 lines;
`src/Camp/_h_camp_system.c`, one hunk of two `extern` lines where cal respelled `func_0017db40` -> `clndIsHolidayOrSundayAt` and this batch `FUN_003c3fe0` -> `comuGetLinkShortName`: both kept) and at `ff48bc1d78` (: only
`progress/metrics.json`, no conflict). The cal batch's `subVariantId` rename in all views of the +0x14 payload (`mt_evtPMFileReader.*`, `scrComuCommand.h`) merged without a conflict: this batch touches no line of those views. After the first
merge a scan of the placeholders and old spellings this batch renamed against the lines cal added found none that needed a respelling (cal's text quotes none of the 109 addresses); three docs
(`matching-levers.md`, `recovery_playbook.md`, `tu_census.md`) that spell renamed placeholders were respelled by `tokren.py --docs` (9 lines).


## Orpheus references (`git grep` in Orpheus `origin/main` `3526c9b`, excluding `parked/p4` and the decomp submodule: `orpheus_refs.txt`)

- the old names (the module-address spellings, the wrong real names, the `bpTex*` prefix-slip names, `comuData*` list names): **25 hits in 8 files**: `UPSTREAM.md:16,73` and `docs/decomp_followups.md:578,595` (`bpTexResetNodes`),
  `config/bounds_ledger.tsv:32` (`bpTexSortVisibleNodes`), `docs/p3/INPUT-SCRIPTS.md:176` (`sflCount0025b640`), `docs/p3/bug-classes.md` (`bpTexResetNodes`, `bpTexSortVisibleNodes`, `comuDataClearList`), `docs/platform/crt_callers.tsv:2118-2119` and
  `tools/mipsdiff/sigs.txt:3989` (`comuDataClearList`, `comuDataRemoveAndReleaseNode`), and `tools/p3/data/twinmap.tsv` (10+ rows: `ComuData_FUN_003c4210`, `bpcInit`, `comuDataClearList`, `comuDataRemoveAndReleaseNode`,
  `scrComu003604a0`, `scrComuCreateSecondWindow`, `scrComuGetCommunityId`, `sflCamera0024d110`, ...). Two of these are **address-keyed rows whose decomp name changed meaning**: `twinmap.tsv:8426` pairs P4 `mdlSetDrawCallback` with the decomp
  `00248490 bpcInit` (now `bpmInit`; `bpcInit` is `00242c40`), and `twinmap.tsv:3466-3576` pair five P4 functions with `0035fd80 scrComuGetCommunityId` (now `scrComuGetEquippedPersonaId`; the P4 names `cmmGetTableHead`,
  `scrGetLeadPersonaId` ... suggest those are another family, the rows are `norm-exact` byte twins of a 48-byte accessor only). `twinmap.tsv:4732-4733` pair P4 `comuDataRemoveAndReleaseNode` / `comuDataClearList` (`002e2240`, `002e22f0`) with
  `003c49e0` / `003c4a90`, which are now `nmListRemoveAndFreeNode` / `nmListClear`: the P4 side keeps its names (the class of the new names is `inferred`, the p4-twin witness is the family evidence only).
- the field spellings (`unkIds1/2`, `unkCount1/2`, `unkCursor1/2`, `bonusRate`, `nameIdx`, `spreadOffset`, `unk_0x618`, `unk_0xfb8` as `->x` / `.x`): **0 hits**.
- the `func_` / `FUN_` spellings of the 109 renamed addresses: **17 hits in 7 files** (`config/bounds_ledger.tsv:33`, `config/mirror_fixes_late.txt:179`, `config/port_symbols_manual.txt:32-33`, `docs/p3/M3-REPORT.md:367`,
  `docs/p3/ORACLE.md:287-288`, `docs/p3/bug-classes.md`, `tools/p3/data/override_map.tsv:9`): placeholder names of the decomp as Orpheus pinned it; they follow when the submodule pin moves to this branch's merge.

## Appendix: the 109 renames

### G01: sfl_result.c (brReward*) (11 names)

| address | was | now |
| --- | --- | --- |
| 001f58f0 | `func_001f58f0` | `brRewardInit` |
| 001f5950 | `func_001f5950` | `brRewardShutdown` |
| 001f59b0 | `func_001f59b0` | `brRewardStart` |
| 001f5b20 | `func_001f5b20` | `brRewardUpdate` |
| 001f64c0 | `func_001f64c0` | `brRewardDraw` |
| 001f65e0 | `func_001f65e0` | `brRewardIsActive` |
| 001f7170 | `func_001f7170` | `brRewardOpenPersonaList` |
| 001f7210 | `func_001f7210` | `brRewardApplySuitCard` |
| 001f9170 | `sflResult001f9170` | `brRewardCupCardIsUseful` |
| 001f9680 | `sflResult001f9680` | `brRewardHasEntry` |
| 001f9890 | `sflResult001f9890` | `brRewardGetExpPercent` |

### G03: gc_model.c (1 names)

| address | was | now |
| --- | --- | --- |
| 0020b250 | `func_0020b250` | `pscModelDraw` |

### G04: sfl_res.c (1 names)

| address | was | now |
| --- | --- | --- |
| 0020ed50 | `bppMain0020ed50` | `bppMainInit` |

### G05: sfl_psel.c (8 names)

| address | was | now |
| --- | --- | --- |
| 00215a50 | `func_00215a50` | `sflPselInit` |
| 00215aa0 | `func_00215aa0` | `sflPselShutdown` |
| 00215b00 | `func_00215b00` | `sflPselOpen` |
| 00215fc0 | `func_00215fc0` | `sflPselUpdate` |
| 00216800 | `func_00216800` | `sflPselClose` |
| 002168f0 | `func_002168f0` | `sflPselDraw` |
| 00217590 | `func_00217590` | `sflPselAddIncomingPersona` |
| 002180b0 | `func_002180b0` | `sflPselGetArcanaFrame` |

### G06: gc_res.c (5 names)

| address | was | now |
| --- | --- | --- |
| 00219c90 | `func_00219c90` | `gcResInit` |
| 00219d90 | `func_00219d90` | `gcResUpdate` |
| 0021a120 | `func_0021a120` | `gcResHasPendingRequests` |
| 0021a670 | `func_0021a670` | `gcResReleaseSuitCardTexture` |
| 0021a760 | `func_0021a760` | `gcResReleasePersonaCardTexture` |

### G07: sfl_ground.c (6 names)

| address | was | now |
| --- | --- | --- |
| 00239170 | `func_00239170` | `sflGroundInit` |
| 00239280 | `sflGround00239280` | `sflGroundShutdown` |
| 002392d0 | `func_002392d0` | `sflGroundUpdate` |
| 0023b990 | `func_0023b990` | `sflGroundDraw` |
| 0023d2a0 | `func_0023d2a0` | `sflGroundInitParticles` |
| 0023d7a0 | `func_0023d7a0` | `sflPanelInit` |

### G08: sfl_panel.c (4 names)

| address | was | now |
| --- | --- | --- |
| 0023d7b0 | `func_0023d7b0` | `sflPanelShutdown` |
| 0023d8f0 | `func_0023d8f0` | `sflPanelUpdate` |
| 0023e970 | `func_0023e970` | `sflPanelDraw` |
| 0023f390 | `sflPanel0023f390` | `sflPanelIsAnimating` |

### G09: bi_main.c (6 names)

| address | was | now |
| --- | --- | --- |
| 0023f480 | `func_0023f480` | `biMainInit` |
| 0023f500 | `func_0023f500` | `biMainShutdown` |
| 0023f540 | `func_0023f540` | `biMainUpdate` |
| 00241910 | `func_00241910` | `biMainDraw` |
| 00242260 | `func_00242260` | `biMainAllocSlot` |
| 00242a50 | `func_00242a50` | `biSlotSetUnit` |

### G10: bpc_main.c / bi_main.c (2 names)

| address | was | now |
| --- | --- | --- |
| 00248490 | `bpcInit` | `bpmInit` |
| 00242c40 | `FUN_00242c40` | `bpcInit` |

### G11: sfl_camera.c (10 names)

| address | was | now |
| --- | --- | --- |
| 0024d110 | `sflCamera0024d110` | `sflCameraInit` |
| 0024d160 | `sflCamera0024d160` | `sflCameraShutdown` |
| 0024d1c0 | `sflCamera0024d1c0` | `sflCameraUpdate` |
| 0024d280 | `sflCamera0024d280` | `sflCameraSetCamera` |
| 0024d2e0 | `sflCamera0024d2e0` | `sflCameraRegisterNode` |
| 0024d4c0 | `func_0024d4c0` | `sflCameraActivateNode` |
| 0024d8d0 | `func_0024d8d0` | `sflCameraInitNode` |
| 0024d940 | `sflCamera0024d940` | `sflCameraSetPositionPose` |
| 0024d9a0 | `sflCamera0024d9a0` | `sflCameraSetTargetPose` |
| 0024da00 | `func_0024da00` | `gcPoseInit` |

### G12: sfl_card.c / bpd_main.c (11 names)

| address | was | now |
| --- | --- | --- |
| 002534d0 | `FUN_002534d0` | `sflCardInit` |
| 00253560 | `sflCard00253560` | `sflCardShutdown` |
| 002536b0 | `sflCard002536b0` | `sflCardAddSuitNode` |
| 002537f0 | `sflCard002537f0` | `sflCardAddPersonaNode` |
| 00253920 | `sflCard00253920` | `sflCardAddBlankNode` |
| 00253a40 | `FUN_00253a40` | `sflCardUpdate` |
| 00254b90 | `bpTexSortVisibleNodes` | `sflCardDraw` |
| 00255130 | `bpTexResetNodes` | `sflCardGetRootCount` |
| 00255f80 | `bpTexStartShuffle` | `sflCardStartSelection` |
| 00255fe0 | `bpTexStopShuffle` | `sflCardStopSelection` |
| 002582b0 | `sflCard002582b0` | `sflCardIsBusy` |

### G13: sfl_cursor.c / sfl_script.c (9 names)

| address | was | now |
| --- | --- | --- |
| 0025a110 | `sflCursor0025a110` | `sflCursorInit` |
| 0025a120 | `FUN_0025a120` | `sflCursorShutdown` |
| 0025a130 | `FUN_0025a130` | `sflCursorUpdate` |
| 0025a440 | `FUN_0025a440` | `sflCursorDraw` |
| 0025a7d0 | `FUN_0025a7d0` | `sflCursorStart` |
| 0025aa70 | `sflCursor0025aa70` | `sflCursorHide` |
| 0025aad0 | `FUN_0025aad0` | `sflCursorLayout` |
| 0025b300 | `sflCursor0025b300` | `sflCursorMoveTo` |
| 0025b440 | `FUN_0025b440` | `datInitShufflePickCounter` |

### G14: sfl_count.c / sfl_cursor.c (8 names)

| address | was | now |
| --- | --- | --- |
| 0025b4a0 | `sflCount0025b4a0` | `sflCountInit` |
| 0025b4b0 | `sflCount0025b4b0` | `sflCountShutdown` |
| 0025b4f0 | `FUN_0025b4f0` | `sflCountStart` |
| 0025b5f0 | `sflCount0025b5f0` | `sflCountFadeOut` |
| 0025b640 | `sflCount0025b640` | `sflCountIsActive` |
| 0025b690 | `FUN_0025b690` | `sflCountUpdate` |
| 0025bbf0 | `FUN_0025bbf0` | `sflCountDraw` |
| 0025bdf0 | `bpDialog0025bdf0` | `bpDialogInit` |

### G15: br_item.c / sfl_psel2.c (3 names)

| address | was | now |
| --- | --- | --- |
| 00260970 | `sflPsel00260970` | `sflPselOverlayInit` |
| 00260a10 | `sflPsel00260a10` | `sflPselOverlayShutdown` |
| 00260cd0 | `sflPsel00260cd0` | `sflPselOverlayIsAnimating` |

### G16: scrComuCommand.c (6 names)

| address | was | now |
| --- | --- | --- |
| 0035fd80 | `scrComuGetCommunityId` | `scrComuGetEquippedPersonaId` |
| 00360280 | `scrComu00360280` | `scrComuGetSocialLinkLevel` |
| 003604a0 | `scrComu003604a0` | `scrComuAddSocialLinkExp` |
| 00360a40 | `scrComuCreateMessageWindow` | `scrComuStartRevMailSeq` |
| 00360b00 | `scrComuCreateSecondWindow` | `scrComuStartHanDenwaTask` |
| 00361050 | `FUN_00361050` | `evtWorkSetJumpFrame` |

### G17: comuSasoi.c (1 names)

| address | was | now |
| --- | --- | --- |
| 003c2770 | `FUN_003c2770` | `comuSasoiGetCandidates` |

### G18: comuEventExec.c (4 names)

| address | was | now |
| --- | --- | --- |
| 003c33c0 | `FUN_003c33c0` | `comuEventExecStep` |
| 003c3f40 | `FUN_003c3f40` | `comuGetEventPlaceName` |
| 003c3f80 | `FUN_003c3f80` | `comuGetLinkTitle` |
| 003c3fe0 | `FUN_003c3fe0` | `comuGetLinkShortName` |

### G19: comuData.c (2 names)

| address | was | now |
| --- | --- | --- |
| 003c4130 | `Day_GetCurrentDayString` | `comuDataGetWeekdayName` |
| 003c4210 | `ComuData_FUN_003c4210` | `comuDataGetDayEventPitch` |

### G20: comuData.c (nmlist.c library) (11 names)

| address | was | now |
| --- | --- | --- |
| 003c4430 | `FUN_003c4430` | `nmListAllocNode` |
| 003c44d0 | `FUN_003c44d0` | `nmListAllocContext` |
| 003c45f0 | `FUN_003c45f0` | `nmListDestroyContext` |
| 003c4710 | `FUN_003c4710` | `nmListInsertAfter` |
| 003c4820 | `FUN_003c4820` | `nmListUnlinkNode` |
| 003c4910 | `FUN_003c4910` | `nmListAppendNewNode` |
| 003c49e0 | `comuDataRemoveAndReleaseNode` | `nmListRemoveAndFreeNode` |
| 003c4a90 | `comuDataClearList` | `nmListClear` |
| 003c4b50 | `FUN_003c4b50` | `nmListFindNodeById` |
| 003c4e70 | `FUN_003c4e70` | `nmListRemoveCheckedNodes` |
| 003c4fc0 | `FUN_003c4fc0` | `nmListSort` |


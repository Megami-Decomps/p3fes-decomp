# Recovery inventory 54: w4-kos: the reviewed wave-4 names, struct fields, data names and header comments of the Kosaka field/script units and the scene resource manager

(from `p3fes-complete` `8dc2c59aae` =; merged `p3fes-complete` twice: `b3fb847faa` (w4-evt landed, before) and `a0bc51d5d6` ( published; only `progress/metrics.json` differs from the first); status reference of the final gates the baseline report, 14,049 rows). Input: <worktree> (w4rev-kos's final answer on the batch's
proposals: 106 HIGH function names in G01-G10, 2 data names, F01: 7 struct-field rows + 1 flag-macro row (8 at HIGH) + 1 comment row, 117 comments + 9 description corrections) and `w4rev-kos.tsv` (reasons, 12 pattern notes). One commit per group, then
data, fields, comments, then (last) the one wide rename. Nothing of this batch is merged into `p3fes-complete` or published. the gates ran on epyc (`~/p3decomp/w4s`, podman image `localhost/p3decomp-ci`).

| kind | rows in the list | applied |
| --- | ---: | ---: |
| function renames (G01 36, G02 11, G03 7, G04 4, G05 8, G06 1, G07 11, G08 24, G09 1, G10 3) | 106 | **103** (3 deferred: difference 1) |
| of which replaced an address-spelled module name (13) or a wrong / vague real name (9) | 22 | 22 (none of the 3 deferred) |
| parameter / local pairs (`params_locals` column of `w4-kos-functions.tsv`, old != new) of the applied rows | 80 pairs in 44 functions | **80** (79 as listed, 1 reworded: difference 2) |
| data names (`gKClumpBlendList`, `gMtSceneEaseCurves`) | 2 | 2 |
| struct field rows (KClumpMaterialNode 2, KClumpFreeState 2, KCmdValueList 1, ResrcType07 2) | 7 | 7 (struct-wide: 7 declarations, 54 uses in 9 files) |
| flag macro `RESRC_FLAG_UNK_2000` -> `RESRC_FLAG_MOTION_QUEUED` + the `RESRC_FLAG_DIRTY` comment | 2 | 2 |
| header comments (C01: 117 rows besides the 4 owned by w4-evtedit; D02: 4 rows for functions renamed here) | 117 + 4 | **116** (114 C01 + 2 D02-only; D02's text replaces C01's for 001c5180, C01's is kept for 001c4c50; 3 C01 rows skipped: difference 5) |
| X01 rows (10 `k_draw.c` names owned by w4-evtedit), enum rows (review only), medium / low rows | - | not applied, by instruction |

Class of the 105 new `config/name_sources.txt` lines (103 functions + 2 data): `inferred` with the review's evidence condensed to one line (no whole-identifier retail string exists for any of them: the script command table
rows, retail task / message / procedure names and the P4 `sdkClump*` / `effAfPack*` look-alikes are witnesses, not class). Of the 103 renames 84 replaced a `FUN_` / `func_` placeholder, 13 an address-spelled
module name (`K_Cmd_001c2580` x12, `scrComu0035f170`; these were `upstream-map` lines, now `inferred`) and 9 a wrong or vague real name (`K_Cmd_SET_CALENDAR_SEQUENCE`, `K_Cmd_SET_EVENT_CAMERA`, `K_Cmd_GET_FIELD_VALUE`,
`K_Cmd_SET_FIELD_VALUE`, `K_Cmd_GET_EQUIPMENT_VALUE`, `K_Cmd_GET_FIELD_OBJECT_FLAG`, `Cmd_TestResourceValue`, `MT_Scene_SetResColorParamById`, `scrGetUnkF0`).

## Commits

| commit | group | what |
| --- | --- | --- |
| `c5cbeee561` | G01 | k_command.c: 36 script command names (K_Cmd_*): the report-message pair (`K_Cmd_QUEUE_REPORT_MESSAGE` / `K_Cmd_REPORT_MESSAGE_DONE`) in this one commit; 13 functions' parameters |
| `f12a5e4f10` | G02 | k_support.c: 11 names (K_Support_*: field icon, party panel, area name, animation ids) + 5 functions' parameters |
| `f4d22f4851` | G03 | k_clump.c: 7 names (K_Clump_*) + parameters |
| `25fd7fde68` | G04 | k_data.c: 4 names (K_Data_*) + parameters |
| `4f5aaedae6` | G05 | k_vpad.c: 6 names (K_VPad_*, AfPack*; the after-effect trail pack stays in k_vpad.c: boundary note) + parameters |
| `d89410567c` | G06 | k_spipe.c: `FldShadow_ProjectOntoWorld` + `shadowCamera` / `shadowRaster` |
| `a27b325767` | G07 | mt_scene.c: 11 names (MT_Scene_*) + parameters |
| `55fad57f76` | G08 | mt_sceneFunc.c: 24 names (MT_Scene_BeginRes*, ChangeResMotion, QueueResMotion, UpdateRes, EvalEasing, UpdateShake, ...) + parameters |
| `a837aba5d5` | G10 | scrScriptProcess.c / scrTraceCode.c: `scrSetUserData`, `scrComuStartSocialLink` + parameters (G09 = the deferred `MT_Scene_GetEaseCurve`) |
| `579f0fe601` | D01 | data names `gKClumpBlendList` (008668f0), `gMtSceneEaseCurves` (006a2af0) |
| `5f40cf2d49` | F01 | struct fields `KClumpMaterialNode.enabled/flags` -> `fogDisabled/transWall`, `KClumpFreeState.active/unk04` -> `nodeCount/fogDisabledCount`, `KCmdValueList.items` -> `ids`, `ResrcType07.value100/active108` -> `fov/isActive`; `RESRC_FLAG_UNK_2000` -> `RESRC_FLAG_MOTION_QUEUED`; `RESRC_FLAG_DIRTY` comment; field comments |
| `c60381db27` | C01 / D02 | 116 header comments above the `// FUN_` markers |
| `2936c84f7b` | docs | the placeholder / old spellings of the renamed addresses respelled in `docs/*.md` (not batch notes) and in the reasons of other `name_sources.txt` lines |
| `5425627b37` | ratchet | `config/readability_baseline.json` + `docs/readability.md` lowered with `tools/readability.py --update --write-docs` (before the merge) |
| `8079bf802b` | merge | `p3fes-complete` `b3fb847faa` (w4-evt landed): see "Merge with the other wave-4 batches" |
| `6d211ef484` | ratchet | the baseline lowered again on the merged tree |
| `62623a16e6` | merge | `p3fes-complete` `a0bc51d5d6` ( published: `progress/metrics.json` only) |
| (next) | notes | this file |
| (last) | `scrGetUnkF0` | **`scrGetUnkF0` -> `scrGetUserData`** (210 lines in btlAIScript.c, btlTarget.c, k_command.c, y_misc.c and three headers; the `ScrData.userData` comment; three docs lines): the last commit of the branch, on its own |

## What I did differently from the list (and what I skipped)

1. **Three names are not applied (deferred)**: `001ed0f0 effAfterGetBlendedColor`, `001ed8a0 effAfterClearGeometry` (G05) and `003b55b0 MT_Scene_GetEaseCurve` (G09), with their parameter rows (`interp->trail`, `index->easeMode`). The
   truth gate (`name_audit --gate`) reports each as an `outlier`: "name claims effafter (eff_after.c) but is one of 2 such name(s) in k_vpad.c" / "name claims mtscene (mt_scene.c) but is one of 1 such name(s) in resrcManager.c". Adding the three
   lines to `config/name_truth_baseline.txt` passes `name_audit`, but **`ninja readability` then fails**: `total unit_findings: 14 > baseline 11`, `area Kosaka unit_findings: 2 > baseline 0`, `area Scene unit_findings: 1 > baseline 0`
   (`unit_findings` = the `unit` + `outlier` lines of that baseline, so a debt line costs the ratchet). I first applied all three (tip `6a2ff86d66`, kept as the local not pushed), found the failure in the gate run and
   rebuilt the series from G05 without them (the other groups were redone with the same plans, F01 / C01 cherry-picked). The three keep their placeholders (`func_001ed0f0`, `func_001ed8a0`, `FUN_003b55b0`) until the boundary batch
   puts the code in a unit that matches the prefix (the effAfter* pair belong to eff_after.c, 0x001e7f90-0x001ecec0 by the retail assert literals; the ease-curve getter / setter / HasFieldModelFile sit in resrcManager.c's range but their
   neighbours at 0x003b5980 and after are mt_scene.c), or until the owner accepts +3 `unit_findings`. The rows are in the appendix (and in the scratch folder, <worktree>). What quoted them:
   `MT_Scene_EvalEasing`'s and `gMtSceneEaseCurves`'s `name_sources` reasons cite the getter by address (`0x003b55b0`), the C01 comment of 001ed8a0 (`func_001ed8a0`) is applied (it quotes no name of its own).
2. **Parameter rows**: 79 of the 80 pairs as listed (the exceptions the list asked for: `value->mode` for 001c4c50, `intersection->hitData` dropped for 0019ab80, the `hit->marker, marker->markerParam` of 001c4120 and
   `position->worldPos, view->viewPos, viewMatrix->view` of 001dd530 as simultaneous mappings, 001c5340 / 001c5400 not applied because medium). One pair reworded: `K_Clump_AddAtomicCategory`'s `enabled -> hasSpecialData`
   became **`enabled -> fogDisabled`** (the parameter is stored as `node->fogDisabled` and counts `fogDisabledCount`: `hasSpecialData` would contradict the F01 field rows), and its `flags` parameter follows the field as `transWall` (not a
   list row; the same value). All other rows were checked by name against the function extent after the run (`chk_params.py`: 79 of 80 present as listed, the 80th is the reworded one).
3. **Reasons**: the 103 `name_sources` reasons are the reviewer's own text (`w4rev-kos.tsv` column 9, which is not clipped like the list's note column) with the callee placeholders respelled (final names of this batch, else the bare address) and 31 of them
   rewritten by hand: the review's working notes ("ACCEPT name", "the proposal's DESCRIPTION has them inverted", "check collision with ...", "promoted medium->high", truncated cells such as `001e1590` / `003b5e90` / `003bb060`) are not evidence.
   Nothing in a reason quotes another batch's not-yet-applied name (`DAT_007ce24c` -> `0x007ce24c`, `Field.footstepOwner` -> "the area-name banner task").
4. **001c3790** is `K_Cmd_GET_FIELD_SCRIPT_PHASE` as the list says; w4-kfld's `sFieldScriptPhase` data name is applied on its branch, the getter `func_001b9130` is not named there yet (no rename to follow).
5. **Comments**: 116 applied above the `// FUN_` markers (below any pragma / measured-note block; `/* ... */`, wrapped at 118 columns, line endings kept): the 4 rows owned by w4-evtedit (001a4940, 001a5000, 001a50f0, 001a57a0) are skipped;
   **three functions already carry a descriptive comment and keep it**: `K_VPad_InstallFieldScript` (001e7290: "Load the current field archive into the global field buffer."), `K_Cmd_END_STATUS_CHECK` (001c5980: its own comment above the
   `#pragma` block says what the three states do; it quoted the parameter by its old name `requestedId`, now `pcId`; I had inserted the C01 text under the pragmas and took it out again after a scan for a second comment above each
   insertion) and `MT_Scene_SamplePath` (003bc220: the list's CORRECTED text
   says the function returns 1.0 and writes the end point when `totalDistance <= elapsedDistance`; the existing comment says nothing about the return value: the parent may want to merge that sentence in). Two functions have stray, unrelated comment
   blocks above their marker (`001c5040`: a GP-relocation note for statics, `003b88c0`: "Region call-cast macros"): the new comment sits directly above the marker, below them. **D02**: 001c5180's comment is D02's text ("nothing is removed from him"),
   001c4c50 keeps C01's (the same reading, with the task name), and 001c4d10 / 001c3790 (renamed here, D02 text, no C01 row) got their D02 text as header comments; the D02 rows of 001c4d90 / 001c4df0 (names medium, not applied) and of the
   "(medium, not applied)" rows are not applied. 13 identifier-like words of the comment texts are not in the tree (file-name patterns `nMMM_NNN`, `fobjNNN`, `fMMM`, a `_init` suffix, SDK names such as `RwIm2D` / `RwFrameForAllChildren`, the `datGet...Level` family spelled `CharmLevel` / `CourageLevel`): all deliberate.
6. **`KCmdValueList`** (k_command.c): renamed `items -> ids`, not retyped to `EncounterRecord` (the list offers both); the comment says what it holds.
7. **`scrGetUnkF0 -> scrGetUserData`** is the last commit and a plain rename (the tool: 210 lines in src/include, 197 of them in btlAIScript.c, 4 in btlTarget.c, 4 in k_command.c, 1 each in scrTraceCode.c, y_misc.c and the three headers; the `scr.h` comment of `ScrData.userData` now reads "scrSetUserData sets it, scrGetUserData returns it").
   `scrSetUserData` / `scrComuStartSocialLink` are in G10's commit as the list's G10 note says. No other wave-4 batch edits a `scrGetUnkF0` line (`git log -S` over the three batch branches: 0 commits; their y_misc.c edits are other lines): see "Merge with the other wave-4 batches".
8. **Not applied by design**: the 47 medium and 2 low function rows of `w4rev-kos.tsv` (K_Cmd_SET_MINIMAP_VISIBLE 001c3df0 with the corrected polarity note, the datGet* forwarders, the sound / time-limit / fatigue / saved-equipment commands,
   `K_Support_IsSupporterReady` / `K_Support_FieldHasMinimap`, the boot sound-stream pair, `K_Data_ReleaseModelDescriptor` / `K_Data_EvaluateNpcConditions`, `K_Clump_StateHasEntries` and the three draw passes, `MT_Scene_SetEaseCurve` /
   `HasFieldModelFile` / `SetFieldVariant` / `SkipAllResFrames` / `SetResEnabled*` / the camera-follow trio / `SetResShadowMode*` / `DrawEffectsSorted` / `GetCurveLengthLimited`, 003bc8f0), the 3 medium `ResrcType07` field rows,
   the sound-statics data rows, the enums (FldPartySpread, FldPartyCombat, MtSceneEaseMode: the enums batch; FldLoadStage = w4-kfld's FldScriptPhase), the 10 w4-evtedit `k_draw.c` rows (X01).
9. **The k_vpad.c tail** (001e7ce0..001ee230) stays where it is (boundary note, no move): three of its rows are applied (`AfPackCreate`, `AfPackUpdate`, `AfPackDraw`; the truth check has no finding for the `AfPack` prefix), the two
   `effAfter*` rows are the deferred ones (difference 1), and the list's corrected comments of `func_001ed8a0` / `AfPackUpdate` are in.
10. **Process notes**: an early run of G04, G05 and G06 in one shell loop hit the truth gate in G05; `tools/rename.py` restored the files it had touched (including `name_sources.txt`, which dropped G04's lines) and the next group ran over the result: I
    reset the working tree with `git checkout -- .`, redid G04 alone and made `grp.sh` stop at the first failing rename. The `ep.sh` helper synced only the diff against HEAD to epyc for the first groups (G02-G06) while epyc's checkout was
    still at the base commit (a `COMPILE_ERROR` in `k_fldFBN.c` at G07 exposed it): from G07 on every commit is pushed and checked out on epyc before its verify, and the full verify of the final tip covers every group.

## Method

- **Functions**: `tools/rename.py` with `--no-unit-check` (this PC does not build), one plan per group (<worktree> from the TSV and the reviewer's reasons; `mkover.py` has the 31 hand-written reasons), entries with an existing
  name carry `old` (the 12 `K_Cmd_<addr>` names, `scrComu0035f170`, the 9 wrong or vague names), so the registrations in `symbols_recovered.txt` / `symbol_addrs.txt`, `proto_conflicts_baseline.txt` and the
  name lines follow. The tool renamed the definition, every declaration (`k_command.h`, `k_support.h`, `k_clump.h`, `k_data.h`, `k_vpad.h`, `mt_scene.h`, `mt_sceneFunc.h`, `resrcManager.h`, the local externs in `y_misc.c`, `y_stparts.c`, `k_unit.c`,
  `h_fileSetup.c`, ...) and the call sites of other units (`mt_ev*.c`, `mt_misc.c`, `k_*.c`, `btl*.c`, `itfPanel.c`, `kwln.c`, ...). The command table `gScrCmdTable` is retail data, so no table site exists.
- **Parameters** (`params.py G --apply`): the TSV's `params_locals` column, word-bounded inside the function extent (marker to next marker), never a member access; chains are one simultaneous mapping; prototypes of the final name take the same names.
- **Fields** (F01): the scoped libclang renamer of fields-1/2/w2-data (`f1_scan.py` on epyc, struct-scoped, spelling locations, both arms of `NON_MATCHING`, `f1_apply.py` here); `tokren.py` for the comment / reason spellings of `value100`,
  `active108`, `RESRC_FLAG_UNK_2000`.
- **Comments** (`c01.py`): above the marker, 118 columns, every code-like identifier of the texts checked against the tree; a second scan (`chk_dbl.py`) looked above every inserted block (past pragma lines) for another comment: the only descriptive one was 001c5980's.
- **Verification**: every group tip was verified on epyc (`~/p3decomp/w4s`, the CI container, nice 19) against the baseline report by address (status, normalized_diff, object size, window, relocations): no difference once the checkout was current (see 10); the full verify of the final tip is in the gate table.

## Gates (epyc, `~/p3decomp/w4s`, tip `e3e0f22ad8` = the final tree without `progress/metrics.json`; `build/batch.out`)

Quoted from the run (clock times are epyc UTC; started 10:11:42, done 10:36:40). The final tip (`e532bf75ce`) differs from it only by the merge of `a0bc51d5d6` ( published: `progress/metrics.json`, one line): the gates that read it
(`eol_check`, `name_audit`, `name_dupes`, `readability --gate`, `progress.py --check-dir`) were run again on the final tip (`build/g_batch.log`, `final_sub.sh`: same results). Status reference the baseline report.
Two earlier full gate runs are not the evidence: 08:46 on `6a2ff86d66` (the first series, with the three deferred names): `ninja readability` failed (difference 1), the run was stopped at `force_split`; 09:19 on the rewritten series (`2e5294a0b1`, before the merges):
every gate passed against `merged558.json` (full verify `14049 14049 differences: []`, readability rc=0, plausibility rc=0, pytest 1261 passed), superseded by this run after the w4-evt merge.

| gate | result |
| --- | --- |
| full `tools/verify.py` vs the baseline report | `first-party functions scanned: 8245`, `MATCH 8238 (99.9%)`, `NONMATCHING 7`, `COMPILE_ERROR` none; `14049 14049 differences: []` (status, normalized_diff, object size, window and relocations identical by address) |
| `reloc_audit --gate` | rc=0, "0 functions reference at least one call target that is not the address retail calls" |
| `name_audit --gate` (truth gate) | rc=0, "name truth gate: no finding beyond the baseline (16 on the debt list)" (16 at too: this batch adds no line; the Persona 4 checkout is not mounted: p4-body / p4-weak skipped, as in the other epyc runs) |
| `name_dupes --gate` | rc=0, "every registered address has one name" |
| `return_audit --gate` | rc=0, "2907 finding(s): 152 hard (9 first-party, 143 third-party), 0 new, 0 allowlist/baseline problem(s)" |
| `defuse_check --gate` | rc=0, "conflicts: 0 \| sites: 0 \| allowed: 33 \| stale: 0" |
| `ninja protos lint literals data reloc defuse` | rc=0 (`decomp_lint: 560 files, 0 findings`; `data audit: 367 table(s) compared with retail, 0 problem(s)`; dead-static / extern / function gates 0) |
| `proto_conflicts --gate --lint` | rc=0 |
| `ninja readability` / `readability.py --gate` | rc=0, "readability gate: no count above the baseline" (the unit-level warnings listed, `fclCombineEffect.c`, `btlEffect.c magic_key 33 > 32` and others, exist without this batch: area warnings only); the baseline was lowered twice with `--update --write-docs` (before and after the merge, numbers below) |
| `eol_check` (vs `b3fb847faa`; vs `a0bc51d5d6` on the final tip) | "73 changed file(s); 0 with a wrong line ending" |
| `plausibility_audit --gate --callcast --unions --unions2 --puns --launder --pragmas --rwslots --argcast` | rc=0, every findings (offset-sum, byte-cursor, byte-index, word-work, wide-signature, call-through-cast, callback-cast, self-cast, offset-view, union (0 unexempted, 2467 tagged), union2, pragma scope) |
| `pytest -q tests` | 1261 passed, 4 skipped, 12 subtests passed in 398.62s |
| `configure.py --force-split` + `ninja` | rc=0, `loadable image sha1: 9203646d9aa48ff24eb4ba4b328b02df468a9483  OK`, `SLUS_216.21 sha1: 3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb  OK`, `check config/checksum.sha1` ran |
| `link_report` vs a fresh base build of `b3fb847faa` (`linked_report.base559.json`) | scalar fields equal except `plan_sha1` (it hashes names: `fa39767d...` -> `db91c5ec...`, as in the other batches): `linked_functions 9396 9396`, `asm_fallback 3797`, `demoted 3`, `linked_objects 258`, `linked_tu 206`, `image_sha1` same; the same addresses and files linked: True. The report's own `name` column is read from `build/verify.json`, so it cannot show the renames; the two verify reports (`merged559.json` vs the final one) differ in exactly **103 function names** and nothing else |
| `progress.py --check-dir progress` | "game code 99.79% (8,238 of 8,245 functions, 3,525,924 of 3,533,252 bytes), whole executable 74.80%, 8,241 essential functions linked from C" (unchanged) |

Readability counts ( baseline `a0bc51d5d6` -> the final tree): `fn_placeholder` 3,125 -> 3,044, `fn_addr_named` 342 -> 329, `fn_ph_refs` 12,534 -> 12,208, `fn_nocomment` 1,303 -> 1,217, `data_addr_named` 80 -> 79,
`data_placeholder` 368 -> 367, `data_ph_refs` 741 -> 739, `field_unk_touched` 522 -> 521, `prov_upstream_unreviewed` 1,230 -> 1,218 (the twelve `K_Cmd_<addr>` lines and `scrComu0035f170` were `upstream-map`, now `inferred`; lowered in the first ratchet commit,
carried through the merge); `unit_findings` stays 11 (the three deferred names would have made it 14). (The first ratchet commit, before the merge, had lowered the baseline: `fn_placeholder` 3,478 -> 3,397, `fn_nocomment` 1,512 -> 1,425, ...)

## Merge with the other wave-4 batches

a work branch had landed (`p3fes-complete` `b3fb847faa`, "before") while this batch ran, and the lead asked every apply batch to merge it before the final gates: **merged** (`8079bf802b`; the second merge, `62623a16e6` of the published `a0bc51d5d6`, added only `progress/metrics.json`), gates against the baseline report. Conflicts and how they
were resolved: `config/name_sources.txt` (both tails kept); `src/Event/mt_evtMain.c` (15 hunks), `mt_evtMenu.c` (2), `mt_evtCustomEvent.c` (3), `mt_evtLoadSave.c` (1), `src/Kosaka/k_fldPosEdit.c` (1): the w4-evt batch renamed
fields and callees on the same lines where this batch renamed the callee placeholders (`FUN_003b91c0(work->resourceId, ...)` vs `MT_Scene_ChangeResMotionById(work->resourceId, ...)`): their side taken for every conflict hunk, then this batch's callee names applied
by token (`tokren.py`, 24 replacements in 5 files: `FUN_003b7090`, `FUN_003b8b30`, `FUN_003b91c0`, `FUN_003b9550`, `func_003bb010`, `FUN_003bb1d0`, ...) and the two new `ResrcType07.value100` uses their F-rows added (`mt_evtMain.c`, `mt_evtMenu.c`) renamed
to `fov` by hand (the libclang scan finds no member that no longer exists); `config/readability_baseline.json` / `docs/readability.md` (theirs, then lowered again on the merged tree: second ratchet commit); `docs/matching-levers.md`,
`docs/recovery_playbook.md` (theirs, then the placeholder respelling repeated). Full verify of the merge against `merged559.json`: `14049 14049 differences: []`.

Still open (`git merge-tree --write-tree`, snapshot 10:11 UTC, tips a work branch `d062086e3c`, a work branch `200e23e342`; nothing was merged): 

| batch | conflicts with this branch's tip |
| --- | --- |
| a work branch | `config/name_sources.txt`, `config/proto_conflicts_baseline.txt`, `docs/matching-levers.md`, `include/Kosaka/Field/k_field.h`, `include/Kosaka/k_clump.h`, `include/Scene/mt_scene.h`, `src/Event/mt_evtMain.c`, `src/Kosaka/Field/k_event.c`, `k_field.c`, `k_fldrc.c`, `k_sceneDraw.c`, `src/Kosaka/k_clump.c`, `k_command.c`, `k_data.c`, `k_spipe.c`, `k_support.c`, `k_vpad.c` |
| a work branch | `config/name_sources.txt`, `src/Kosaka/Field/k_unit.c`, `src/Kosaka/k_command.c`, `src/Yajima/y_misc.c`, `src/Yajima/y_stparts.c` |

The same places as in the evt merge: two batches rename or comment neighbouring lines (the callers of the renamed functions, the `name_sources.txt` tail, the struct fields of `k_clump.h` / `mt_scene.h` / `k_field.h` that w4-kfld renames beside mine). The **last
commit** (`scrGetUnkF0 -> scrGetUserData`) adds no conflict file of its own to either list (the lists are identical without it), and no other batch changes a `scrGetUnkF0` line; if it ever conflicts, it can be re-created with `tools/rename.py` on the merged tree (plan:
`old: scrGetUnkF0`, `new: scrGetUserData`, address 0035f160) and `tokren.py --docs` instead of merged.

## Orpheus references (`git grep` in Orpheus `origin/main` `8c43b2a`, excluding `parked/p4` and the decomp submodule: <worktree>)

- the old names of the 22 renamed addresses that had one (`K_Cmd_<addr>` x12, `K_Cmd_SET_CALENDAR_SEQUENCE`, `K_Cmd_SET_EVENT_CAMERA`, `K_Cmd_GET_FIELD_VALUE`, `K_Cmd_SET_FIELD_VALUE`, `K_Cmd_GET_EQUIPMENT_VALUE`,
  `K_Cmd_GET_FIELD_OBJECT_FLAG`, `Cmd_TestResourceValue`, `MT_Scene_SetResColorParamById`, `scrComu0035f170`, `scrGetUnkF0`) and `RESRC_FLAG_UNK_2000`: **25 hits in 2 files**: `tools/mipsdiff/sigs.txt:3433` (`MT_Scene_SetResColorParamById`)
  and `tools/p3/data/twinmap.tsv` (24 rows of the decomp-C <-> P4 twin map, address-keyed: `001c2580`, `001c28d0`, `001c2ed0`, `001c2fa0`, `001c3460`, `001c3c40` / `001c3c80`, `001c3f60` / `001c3f90`, `001c58d0` pair P4 functions of other
  names (`Cmd_LoadTableWord`, `scrGetFlag`, `scrSetTableValue`, `scrGetTimeSlot`, ...) with the decomp's `K_Cmd_<addr>`; `001c3d60` pairs P4 `Cmd_TestResourceValue` (00178970, `norm-exact`, high) with the decomp's old
  `Cmd_TestResourceValue`: **the P4 name for the same bytes is the old, wrong-by-review name**: the new name's class is `inferred`, the twin row is not a witness for it; the rows `001c2500 K_Cmd_SET_CALENDAR_SEQUENCE` <-> P4 `Cmd_SetSceneResourceParam`,
  `001c2830 K_Cmd_SET_EVENT_CAMERA` <-> P4 `scrRumbleOrDrawEntry` (near, medium), `0035f170 scrComu0035f170` <-> P4 `K_Cmd_BGM` (near, medium) are address-keyed rows whose decomp-side name changed meaning).
  `scrGetUnkF0`, `RESRC_FLAG_UNK_2000`: 0 hits.
- the field spellings (`->value100`, `->active108`): **0 hits**; the old data spellings (`gUnk_008668f0`, `DAT_006a2af0`): **0 hits**.
- the `func_` / `FUN_` spellings of the renamed addresses: **2 hits in 2 files** (`docs/p3/bug-classes.md:420` `func_001a7710`, `tools/mipsdiff/sigs.txt:182` `func_003b88c0`): placeholder names of the decomp as Orpheus pinned it;
  they follow when the submodule pin moves to this branch's merge.

## Leftovers (owner stop order: nothing was deleted or moved)

<worktree>: the two untracked `*.new` files in it, the ignored `build/_w4/`, the scratch folder, the two superseded local branches (a work branch, a work branch) and the epyc checkout `~/p3decomp/w4s` (with its gate outputs).

## Function renames (appendix)


### G01: k_command.c (36 names)

| address | was | now |
| --- | --- | --- |
| 001c2500 | `K_Cmd_SET_CALENDAR_SEQUENCE` | `K_Cmd_SET_RESRC_VISIBLE` |
| 001c2580 | `K_Cmd_001c2580` | `K_Cmd_ADVANCE_DUNGEON_FLOOR` |
| 001c2830 | `K_Cmd_SET_EVENT_CAMERA` | `K_Cmd_START_RUMBLE` |
| 001c28d0 | `K_Cmd_001c28d0` | `K_Cmd_STOP_RUMBLE` |
| 001c2ed0 | `K_Cmd_001c2ed0` | `K_Cmd_GET_LEVEL` |
| 001c2fa0 | `K_Cmd_001c2fa0` | `K_Cmd_GET_HP` |
| 001c3460 | `K_Cmd_001c3460` | `K_Cmd_GET_PHYSICAL_CONDITION` |
| 001c3590 | `K_Cmd_GET_FIELD_VALUE` | `K_Cmd_GET_ITEM_COUNT` |
| 001c3600 | `K_Cmd_SET_FIELD_VALUE` | `K_Cmd_SET_ITEM_COUNT` |
| 001c3690 | `K_Cmd_GET_EQUIPMENT_VALUE` | `K_Cmd_GET_EQUIPPED_ID` |
| 001c3790 | `K_Cmd_001c3790` | `K_Cmd_GET_FIELD_SCRIPT_PHASE` |
| 001c3aa0 | `K_Cmd_GET_FIELD_OBJECT_FLAG` | `K_Cmd_GET_FIELD_OBJECT_COUNT` |
| 001c3c40 | `K_Cmd_001c3c40` | `K_Cmd_GET_AUX_DATA` |
| 001c3c80 | `K_Cmd_001c3c80` | `K_Cmd_SET_AUX_DATA` |
| 001c3cd0 | `FUN_001C3CD0` | `K_Cmd_QUEUE_REPORT_MESSAGE` |
| 001c3d60 | `Cmd_TestResourceValue` | `K_Cmd_REPORT_MESSAGE_DONE` |
| 001c3eb0 | `FUN_001C3EB0` | `K_Cmd_SET_PARTY_SPREAD_OUT` |
| 001c3f10 | `FUN_001C3F10` | `K_Cmd_SET_PARTY_AVOID_COMBAT` |
| 001c3f60 | `K_Cmd_001c3f60` | `K_Cmd_GET_SUPPORT_MEMBER_COUNT` |
| 001c3f90 | `K_Cmd_001c3f90` | `K_Cmd_GET_SUPPORT_MEMBER_ID` |
| 001c4080 | `FUN_001C4080` | `K_Cmd_GET_PC_RESRC_ID` |
| 001c4120 | `FUN_001C4120` | `K_Cmd_PLACE_RESRC_AT_MARKER` |
| 001c4700 | `FUN_001C4700` | `K_Cmd_CREATE_FLD_MDL_SYNC` |
| 001c4c50 | `func_001c4c50` | `K_Cmd_PLAY_TRAEST_EFFECT_AND_WAIT` |
| 001c4d10 | `func_001c4d10` | `K_Cmd_HAS_SAVED_EQUIPMENT` |
| 001c4e50 | `func_001c4e50` | `K_Cmd_MOVE_SAVED_EQUIPMENT_TO_STOCK` |
| 001c4f70 | `func_001c4f70` | `K_Cmd_COUNT_ARAGAKI_EQUIPMENT` |
| 001c5040 | `func_001c5040` | `K_Cmd_GET_ARAGAKI_EQUIPMENT_ID` |
| 001c5180 | `func_001c5180` | `K_Cmd_COPY_ARAGAKI_EQUIPMENT_TO_STOCK` |
| 001c5600 | `func_001c5600` | `K_Cmd_IS_FOLLOWER_IN_BATTLE` |
| 001c5670 | `K_Cmd_001c5670` | `K_Cmd_GET_ENCOUNTER_RESULT` |
| 001c5700 | `func_001c5700` | `K_Cmd_GET_NPC_PC_ID` |
| 001c57b0 | `func_001c57b0` | `K_Cmd_PC_HAS_SKILL` |
| 001c58d0 | `K_Cmd_001c58d0` | `K_Cmd_GET_MOON_PHASE` |
| 001c5900 | `func_001c5900` | `K_Cmd_BEGIN_STATUS_CHECK` |
| 001c5980 | `func_001c5980` | `K_Cmd_END_STATUS_CHECK` |

### G02: k_support.c (11 names)

| address | was | now |
| --- | --- | --- |
| 001dd530 | `func_001dd530` | `K_Support_ProjectFieldIcon` |
| 001dd5e0 | `func_001dd5e0` | `K_Support_SetFieldIconVisible` |
| 001dd5f0 | `func_001dd5f0` | `K_Support_SetFieldIconModel` |
| 001dd600 | `func_001dd600` | `K_Support_FieldHasPartyPanel` |
| 001dd8e0 | `func_001dd8e0` | `K_Support_RefreshPartyPanel` |
| 001ddb30 | `func_001ddb30` | `K_Support_GetCurrentAreaName` |
| 001ddca0 | `func_001ddca0` | `K_Support_ShowAreaName` |
| 001dde00 | `func_001dde00` | `K_Support_GetIdleAnimId` |
| 001de630 | `func_001de630` | `K_Support_GetWalkAnimId` |
| 001ded40 | `func_001ded40` | `K_Support_GetRunAnimId` |
| 001df450 | `func_001df450` | `K_Support_GetFidgetAnimId` |

### G03: k_clump.c (7 names)

| address | was | now |
| --- | --- | --- |
| 001a7170 | `func_001a7170` | `K_Clump_UpdateObjects` |
| 001a71a0 | `func_001a71a0` | `K_Clump_AddAtomicCategory` |
| 001a7370 | `func_001a7370` | `K_Clump_CollectMaterialFlags` |
| 001a74e0 | `func_001a74e0` | `K_Clump_CollectAtomic` |
| 001a7570 | `func_001a7570` | `K_Clump_CreateBuckets` |
| 001a7710 | `func_001a7710` | `K_Clump_FreeState` |
| 001a7910 | `func_001a7910` | `K_Clump_ApplyMaterialColorScale` |

### G04: k_data.c (4 names)

| address | was | now |
| --- | --- | --- |
| 001b80c0 | `func_001b80c0` | `K_Data_CreateReadStartupDataAnswerTask` |
| 001b83f0 | `func_001b83f0` | `K_Data_FindCurrentPackRecord` |
| 001b85a0 | `func_001b85a0` | `K_Data_GetNpcTalkGroup` |
| 001b8db0 | `func_001b8db0` | `K_Data_FindActiveComuRecord` |

### G05: k_vpad.c (6 names)

| address | was | now |
| --- | --- | --- |
| 001e1360 | `func_001e1360` | `K_VPad_SetControlFlags` |
| 001e1590 | `func_001e1590` | `K_VPad_StartRotate` |
| 001e6ea0 | `func_001e6ea0` | `K_VPad_CreateHbnResources` |
| 001eda00 | `func_001eda00` | `AfPackCreate` |
| 001edbe0 | `func_001edbe0` | `AfPackUpdate` |
| 001edf10 | `func_001edf10` | `AfPackDraw` |

### G06: k_spipe.c (1 names)

| address | was | now |
| --- | --- | --- |
| 0019ab80 | `func_0019ab80` | `FldShadow_ProjectOntoWorld` |

### G07: mt_scene.c (11 names)

| address | was | now |
| --- | --- | --- |
| 003b5980 | `FUN_003b5980` | `MT_Scene_SetAltMinorId` |
| 003b5e90 | `FUN_003b5e90` | `MT_Scene_CreateResType08` |
| 003b7090 | `FUN_003b7090` | `MT_Scene_DestroyRes` |
| 003b7460 | `FUN_003b7460` | `MT_Scene_ApplyResTransform` |
| 003b7ac0 | `func_003b7ac0` | `MT_Scene_MatrixToPlacement` |
| 003b8210 | `FUN_003b8210` | `MT_Scene_UpdateIconEplDestroyDellTask` |
| 003b8270 | `FUN_003b8270` | `MT_Scene_DestroyIconEplDestroyDellTask` |
| 003b8470 | `FUN_003b8470` | `MT_Scene_CopyResPosition` |
| 003b86c0 | `FUN_003b86c0` | `MT_Scene_BeginResMove` |
| 003b8730 | `FUN_003b8730` | `MT_Scene_BeginResMoveById` |
| 003b87f0 | `FUN_003b87f0` | `MT_Scene_BeginResTimedMoveById` |

### G08: mt_sceneFunc.c (24 names)

| address | was | now |
| --- | --- | --- |
| 003b88c0 | `FUN_003b88c0` | `MT_Scene_BeginResPathAnim` |
| 003b8a60 | `FUN_003b8a60` | `MT_Scene_BeginResRotate` |
| 003b8b30 | `FUN_003b8b30` | `MT_Scene_BeginResRotateById` |
| 003b8c30 | `FUN_003b8c30` | `MT_Scene_BeginResScaleById` |
| 003b8ce0 | `FUN_003b8ce0` | `MT_Scene_BeginResFade` |
| 003b8e10 | `MT_Scene_SetResColorParamById` | `MT_Scene_BeginResFadeById` |
| 003b8e80 | `FUN_003b8e80` | `MT_Scene_BeginCameraFovById` |
| 003b8f30 | `FUN_003b8f30` | `MT_Scene_StopResAnimsById` |
| 003b8ff0 | `FUN_003b8ff0` | `MT_Scene_ChangeResMotion` |
| 003b91c0 | `FUN_003b91c0` | `MT_Scene_ChangeResMotionById` |
| 003b9260 | `FUN_003b9260` | `MT_Scene_QueueResMotion` |
| 003b9320 | `FUN_003b9320` | `MT_Scene_QueueResMotionById` |
| 003b9550 | `FUN_003b9550` | `MT_Scene_SetResActiveById` |
| 003b9610 | `FUN_003b9610` | `MT_Scene_UpdateRes` |
| 003bb010 | `func_003bb010` | `MT_Scene_SetModelIconById` |
| 003bb060 | `FUN_003bb060` | `MT_Scene_SetNpcModelIconById` |
| 003bb1d0 | `FUN_003bb1d0` | `MT_Scene_SetResFootsteps` |
| 003bb280 | `FUN_003bb280` | `MT_Scene_SetActiveCameraRes` |
| 003bb340 | `FUN_003bb340` | `MT_Scene_ClearActiveCameraRes` |
| 003bbed0 | `FUN_003bbed0` | `MT_Scene_EvalEasing` |
| 003bc940 | `FUN_003bc940` | `MT_Scene_UpdateShake` |
| 003bcda0 | `FUN_003bcda0` | `MT_Scene_CompareEffectDistance` |
| 003bd130 | `func_003bd130` | `MT_SceneFunc_LoadIconEffects` |
| 003bd230 | `FUN_003bd230` | `MT_SceneFunc_CmdSetHeroIcon` |

### G10: scrScriptProcess.c / scrTraceCode.c (3 names)

| address | was | now |
| --- | --- | --- |
| 0035c1a0 | `func_0035c1a0` | `scrSetUserData` |
| 0035f160 | `scrGetUnkF0` | `scrGetUserData` |
| 0035f170 | `scrComu0035f170` | `scrComuStartSocialLink` |

### Deferred (3 names of the list, see difference 1)

| address | was | list name | file |
| --- | --- | --- | --- |
| 001ed0f0 | `func_001ed0f0` | `effAfterGetBlendedColor` | Kosaka/k_vpad.c |
| 001ed8a0 | `func_001ed8a0` | `effAfterClearGeometry` | Kosaka/k_vpad.c |
| 003b55b0 | `FUN_003b55b0` | `MT_Scene_GetEaseCurve` | Scene/resrcManager.c |


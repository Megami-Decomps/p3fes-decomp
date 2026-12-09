# Recovery inventory 53: w4-evt: the reviewed readability-wave-4 names, fields, data and comments of the event player and the event / field debug editor

(from `p3fes-complete` `8dc2c59aae` =; status reference the baseline report, 14,049 rows). Inputs: <worktree> (w4rev-evtcore's final list: 151 function names in G01-G08, 18 field renames F01, 137 comments C01) and
<worktree> (w4rev-evtedit's: 8 data rows D01, 41 field rows F01/F02, 203 function renames A02-A05 + 3 parameter-only rows, 141 comments), with `w4rev-evtcore.tsv` / `w4rev-evtedit.tsv` (reasons, pattern notes), `w4-evt*-functions.tsv` (the proposers' evidence) and
<worktree>. One commit per group, in the order the task gave: evtcore G01-G08, evtcore F01, evtedit D01, F01/F02, A02-A05, then both comment groups. Nothing is merged or published; the branch is pushed to epyc's bare repo only (`~/p3decomp/w4e`, podman image `localhost/p3decomp-ci`).
Enums are not in these lists (an enums batch applies them later).

| kind | rows in the lists | applied |
| --- | ---: | ---: |
| function renames (G01 51, G02 22, G03 11, G04 24, G05 8, G06 5, G07 9, G08 21; A02 135, A03 44, A04 8, A05 16) | 151 + 203 = 354 | **354** (one replaces an existing name: `evtMainSetFlag` -> `evtMainSetKeyfree`; the 4 `static` helpers stay `static`) |
| parameter / local rows (evtcore `params_locals` column, evtedit `params` column, 3 parameter-only rows) | - | 82 functions (evtcore 36, evtedit 46); 8 pairs skipped (a name collision), 4 `colorValue -> color` dropped by the list (details below) |
| data names (D01) | 8 | **7**; `sKskWindowColors[4][2]` not applied (below) |
| struct fields: evtcore F01 | 18 | **18** (18 declarations, 146 uses, 9 files) |
| struct fields: evtedit F01/F02 (41 rows = 104 member renames, the rows list ranges) | 41 | **41** (104 declarations, 429 uses, 9 files) + 3 view merges / retypes |
| header comments (C01) | 137 + 141 = 278 | **260** (126 + 134); 18 functions already carry a descriptive comment |
| enums / flags / medium / low rows | - | not applied, by instruction |

Class of the 361 new `config/name_sources.txt` lines (354 functions, 7 data names; `evtMainSetFlag`, `gEvtMenuPageHandlers` and `gEvtMenuPickRows` replaced their old lines): `inferred` everywhere except `evtEventViewerProcessSceneRead` (`debug-string`: the whole identifier is the prefix of the retail printf strings `[evtEventViewerProcessSceneRead] data create!` / `scene read`, printed by states 3 and 4 of this function only).
The reason of each of the 356 lines made from the lists (354 functions + 2 data names; the other 5 data reasons are hand-written) is the review's reason (or, where the review's cell is empty or generic, the proposer's evidence column), condensed to at most 420 characters; the placeholders in it are spelled with the final names of this batch (143 of those 356 still carry a bare `0x00xxxxxx` address of a callee/caller that no list renamed) and one katakana character of a quoted title string (`evtMenuChildListPage`) became `?` because `name_sources.txt` is latin-1.

## Commits

| commit | group | what |
| --- | --- | --- |
| `e66b4aeaa3` | keyfree | `mt_evtMain.c` declared the same two retail words (gp - 0x4700 / 0x46fc) as `DAT_007ce5f0/f4` and as `uGpffffb900/b904`: one spelling now (the reviewer's note); 117/117 MATCH |
| `9abedb09a9` | G01 | mt_evtMain.c player part: 51 names (`evtNode*`, `evtWorkUnlinkNode`, `evtUnitUpdate*` x10, `evtMainUpdate*Nodes`, `evtEventViewer*`, `evtMainIsKeyfreeSet`, `evtMainSetFlag` -> `evtMainSetKeyfree`, ...) + 6 functions' parameters |
| `f5dd994b1e` | G02 | mt_evtMisc.c: 22 names + 5 functions' parameters; the three cut-flag functions read `gScrMemory` instead of the `EvtMenuData` view (below) |
| `d310dcf70f` | G03 | mt_evtLoadSave.c: 11 names + 2 functions' parameters |
| `e6536c2740` | G04 | mt_misc.c (no file rename: two retail units): 24 names + 9 functions' parameters |
| `fc838f41f0` | G05 | mt_evtCutin.c: 8 names + 1 function's parameters |
| `ba8f5caf4c` | G06 | mt_evtPMFileReader.c: 5 names (+ `k_field.c` call site) |
| `42fd986ba0` | G07 | mt_evtCustomEvent.c: 9 names + 4 functions' parameters (`evtCustomEventStart` partly) |
| `d4820c2a15` | G08 | mt_evtMessage.c / mt_evtCardEffect.c: 21 names + 9 functions' parameters (118 units re-verified: `fclShopTypes.h` declares the callbacks) |
| `96239658b0` | F01 evtcore | 18 field renames (`EvtEventWork` x6, `EvtWorkSlots` x2, `EvtLoadControl` x2, `EvtPollState` x2, `EvtPollEntry` x2, `EvtNode.param04` -> `slot`, `EvtMessageWindow`, `EvtCutinPair` x2) + the header comments the list asks for |
| `eb4e2700b9` | D01 | 7 data names (below) |
| `0c1f296997` | F01/F02 evtedit | 104 member renames (below) + the view merges and retypes |
| `bb71a9aa41` | A02 | mt_evtMenu.c: 135 names (page update / title / row / helper / window openers) + parameters of 10 functions |
| `1445933003` | A03 | mt_evtMain.c editor part: 44 names (`evtNodeDetachChild`, `evtWorkCountNodes*`, 40 page-commit handlers, `evtMenuUpdateState`) + parameters of 34 functions |
| `176bd03dfd` | A04 | k_vpad.c: 8 names (`K_VPad_*FieldEditorNodes`, `Find/Alloc/Free` of the resource and task nodes) |
| `a93bb0b388` | A05 | k_sceneDraw.c / k_lbox.c: 16 names (`K_SceneDraw_*KskWindow`, `sdkLbox*`) + the `width -> x`, `height -> y` parameters of `sdkLboxCreate` / `K_SceneDraw_CreateKskListBoxTask` |
| `89003ee970` | C01 evtcore | 126 header comments |
| `cc2e1715e5` | C01 evtedit | 134 header comments |
| `eb977b76c7` | docs | the placeholder / old spellings of the renamed addresses respelled in `docs/matching-levers.md`, `recovery_playbook.md`, `tu_census.md`, `tools/branch_census.py`, the reasons of other `name_sources` lines and one comment |
| `233abf326e` | ratchet | `config/readability_baseline.json` + `docs/readability.md` lowered with `tools/readability.py --update --write-docs` (9 totals fell) |

Every group tip was verified on epyc against the baseline report with `tools/verify.py` on the changed units plus every unit that includes a changed header (`units.py`: 16 to 118 units, 349 to 6,870 functions per group, status / `normalized_diff` / `object_size` / `window` / relocation targets identical each time); the final full verify is in the gate table.

## What I did differently from the lists, and what I skipped

1. **`sKskWindowColors[4][2]` (D01, `007cc150`) not applied.** The eight `RwRGBA` objects `gp0xffff9460..947c` are 4-byte sdata objects read gp-relative; as one 32-byte array the access stops being gp-relative (`k_sceneDraw.c` `001a2a80`: MISMATCH, 3,076 words differ, object 4,052 -> 4,336 bytes). The eight stay as they were; the other 7 data rows are applied: `DAT_006a0270` -> `gEvtMenuPageUpdateHandlers`,
   `gEvtMenuPageHandlers` -> `gEvtMenuPageCommitHandlers`, `PTR_s_START_0069e100` -> `gEvtFieldKindLabels` (a `PTR_` spelling that `tools/rename_data.py` does not match: renamed by hand, registered `type:data size:0x78` with its `name_sources` line), `gEvtMenuPickRows` -> `gEvtNodeOffsetParts`, `DAT_006a0730` -> `gEvtUnitPickWindowDescriptors`, `DAT_007cce48/4c` -> `sEvtResPickModelFlashColor` / `sEvtResPickEffectFlashColor` (size 4).
   The rename tool was run without its unit check (no toolchain on this PC) by a 3-line wrapper (`rd.py`); the units were verified on epyc afterwards.
2. **Cut flags (G02).** The list lets the cut-flag functions (`evtSetCutFlag`, `evtGetCutFlag`, `evtGetCutFlagCommand`) retype to `gScrMemory` "in the same commit or in the enum batch commit": done here. `&gScrMemory->i[200 + index]` is 4 bytes longer (the compiler adds 200 before the shift: `evtSetCutFlag` 21 words differ); `&(gScrMemory->i + EVT_CUT_FLAG_FIRST_SCR_INT)[index]` matches (`fnalign` edit instructions 0).
   `EVT_CUT_FLAG_FIRST_SCR_INT = 200` is an anonymous enum next to the existing `EVT_POOL_MISC` (the enum batch can fold it); `EvtMenuData` and `PTR_DAT_007cca5c` are gone (`mt_evtMiscTwinTypes.h`, `mt_evtMisc.c`). The `0xa` bounds stay literals (enum batch).
3. **Parameter pairs skipped** (the new name is already an identifier of the function): `evtEventViewerUpdateNpcLoad` `key -> resId`; `evtCutinGetSequenceValue/Byte/Pair/Quad` `subIndex -> index` (4: `index` is the first parameter); `evtCustomEventStart` `event -> work` (each case has a task-work local `work`; `command -> child` applied);
   evtedit: `evtMenuNameKeyboardDrawRow` `item -> index`, `evtMenuRotChangePage` `work -> menu`. Dropped by the list's own exceptions: the four `colorValue -> color` of the 2D draw helpers and `mtMiscRequestBustUp`'s three names (medium). How the evtedit `params` column was read: `a -> b` pairs by name; the page-commit handlers by position (`mode -> pageResult`, `arg` / `key -> prevPageId`: the dispatcher calls every
   handler as `handler(result, previousPage, menu)`; six of the 40 already used these names); `menu = the event work` renames a parameter `work` of an `EvtEventWork*` (`evtMenuPosChangePage`, `evtMenuEventSelectCommit`); `x, y / column, row` renames the `x, y` of `evtMenuChoicePage` / `evtMenuProjectPage`; `index / page` renames a third parameter `item` of `evtMenuIconDrawRow` / `evtMenuKubiDrawRow` to `index`;
   `evtMenuLoadPathEditor`'s "path, target -> start position, origin -> start rotation" is `target -> startPosition`, `origin -> startRotation`. `evtMenuDrawList` is a K&R definition: the parameter list, the declaration lines and the body all follow.
4. **Struct views (F01/F02 evtedit).** Done as the review asked: `EvtPayload00367A20` (the editor's POS CHANGE D view) merged into `EvtPayload00364B10` (the player's): its users now read `h00364b10` (`operation`, `moveType` (was `gate`), `speed`, `position`, `loop`, `updateNode`, `skipHeading`, `secondary`, `footstep*`), `h00367a20` and its typedef are gone;
   `EvtPayload0037BAF0` had no user (only the union member): renamed as listed, then dropped with its member `h0037baf0`. `EvtPayload003670F0.word04` is an `EvtPositionPageSelection` now (the union moved above it; the commit copies `.word`: the union assignment itself costs 4 words in `003670f0`). `EvtPayload003688D0.unk_0c` (`u8[2]`) -> `u16 recipientResId` (no accesses).
   **Not done:** the `h00366eb0` -> `slotPlay` retype of the note: the commit stores one packed word at +4 and `EvtPayloadMotion` has no view of it (it names bytes 5..7 only), so the retype would need a new union in a shared type; `h00366eb0` stays, spelled as before (no row of the list renames it). `EvtNode.byte22` is **not** renamed (three meanings), `EvtNode.flags` -> `resTypeId` only through `EvtNode` accesses
   (the scoped renamer resolves the owning struct: `EvtEventWork.flags` and `ResrcBase.flags` are untouched; 48 uses). The footstep locals of `evtUnitUpdateRotChange` (`blinkMode/On/Off`) are `stream` / `period` / `delay` now. Header comments added for every renamed field of the evtcore group and for the footstep, `moveType`, `nameIndex`, `resTypeId`, `frameOffset`, column / row, `projectCursor` / `choiceCursor`, `FieldRuntimeResourceNode` fields;
   `EvtEventWorkCloseTaskOffsetCheck` -> `EvtEventWorkMovieTaskOffsetCheck` (a size-check typedef that spelled the old field). Medium rows (`EvtPayload00368440`, `EvtPayload00368830`, `EvtPayload00367190`, `nodeNameColumn/Row`, `word114`, the `loadDirectory` comment row, the enum retypes) are not applied.
5. **Collision handling as the notes ask:** `FUN_00361200` is `evtNodeDetachChild` (the static inline `evtNodeUnlinkChild` stays); `evtNodeBindResource` sits next to the static inline `evtNodeSetResource` (both names stay); `evtCardEffectCreateEffTask` keeps its name (rejected), `evtCardEffectCreateTask` / `DestroyTask` are new beside it; the static helpers (`evtNodeInsertChildSorted`, `evtWorkUnlinkNode`, `evtUnitFindMotionChild`, `evtNodeSortChildren`) keep `static`;
   the old-style declaration `extern u32 evtCustomEventStart;` in `mt_evtMain.c` stays old-style (the list's note); the k_draw / k_sceneDraw rows of the other batches (`001a4b40`, `001a50f0`, `001a5280`, `001a5320`, `001a56b0-001a57a0`, `001a5000`, `001a11d0`, `001a1540`) are not touched; `mt_misc.c` is not renamed or split.
6. **Comments.** Inserted above the `// FUN_` marker (below any `#pragma` / measured-note block), wrapped at 118 columns, the file's line ending. The list says the batch checks that the function still has no comment; the check (`cmt.py`): a descriptive comment above the marker or between the marker and the opening brace is a skip; measured / lever notes (`measured: ...`, `W367 pragma probe`, `nd N -> M`) and inline notes in the body are not descriptions (65 functions with such a note above the marker and 16 with only inline notes got the header comment, the same reading as w2-fclshop / w3-social).
   18 skips: evtcore `00365f80 00366660 0038e860 003942f0 003a0220` (classifier) and `0038dad0 00395950 00398530 0039a8a0 0039b950 003a05b0` (read by hand); evtedit `003628f0 00368f20` (classifier), `00369a20 00373700 0037cfe0 0037d5d0` (by hand) and `001e58d0` (its header comment sits after the marker). `001a1550` has a retail-quirk note above the marker and got its description.
   The evtedit texts quoted pre-rename field spellings in 6 places (`menu->cursor104`, `menu->cursor118`, `node->half20`): respelled; `K_VPad_SaveFieldEditorNodes` (a medium name nobody applied) is quoted as `func_001e2bd0`.
7. **Comment rows of functions that keep their names.** 24 of the evtedit and 52 of the evtcore comment rows are for functions no list renamed (medium names not applied: `evtWorkInsertNode`, `evtMenuEditWindowCommit`, `evtMenuControlCameraPage`, `K_VPad_UpdateFieldEditorTask` (high, name unchanged), the `CustomEvent*Task` callbacks, ...): the lists accept the comments independently of the names, so they are applied as listed (subject to the skip rule above). `cmt.py` respells a proposed but unapplied name to the spelling the tree has
   (only `K_VPad_SaveFieldEditorNodes` -> `func_001e2bd0` needed it).
8. **Docs.** `tokren.py --docs --config` respelled the 354 placeholders and the old names in 3 docs, `tools/branch_census.py` and the reasons of other lines (46 lines in 6 files: the 3 docs, `tools/branch_census.py`, the reasons of other `name_sources` lines and one comment in `mt_evtMenu.c`; `docs/batch-notes` are history and untouched).


## Gates (epyc, `~/p3decomp/w4e`, tip `eb977b76c7` = the last code / docs commit; `233abf326e` only lowers the readability baseline: its gate is re-run below)

Quoted from `batch.out` (evidence folder <worktree>; clock times are epyc UTC, started 08:51:25, done 09:25:16).

| gate | result |
| --- | --- |
| full `tools/verify.py` vs the baseline report | `first-party functions scanned: 8245`, `MATCH 8238 (99.9%)`, `NONMATCHING 7`, `COMPILE_ERROR=0`; `compare vs merged558: 14049 14049 status differences: 0 [] | normalized_diff/object_size/window differences: 0 []` (status-identical, and the three numbers per row too) |
| `reloc_audit --gate` | rc=0, "**0 functions reference at least one call target that is not the address retail calls.**" |
| `name_audit --gate` (truth gate) | rc=0, "name truth gate: no finding beyond the baseline (16 on the debt list)" (the list is unchanged: this batch neither resolves nor adds a finding; the Persona 4 checkout is not mounted: p4-body / p4-weak skipped, as in the other epyc runs) |
| `name_dupes --gate` | rc=0, "every registered address has one name" |
| `name_truth --gate` | rc=0, same line |
| `return_audit --gate` | rc=0, "2907 finding(s): 152 hard (9 first-party, 143 third-party), 0 new, 0 allowlist/baseline problem(s)" |
| `defuse_check --gate` | rc=0, "conflicts: 0 \| sites: 0 \| allowed: 33 \| stale: 0" |
| `ninja protos lint literals data reloc defuse` | rc=0 (`decomp_lint: 560 files, 0 findings`) |
| `proto_conflicts --gate --lint` | rc=0 |
| `eol_check 8dc2c59aae` | "56 changed file(s); 0 with a wrong line ending" |
| `plausibility_audit --gate --callcast --unions --unions2 --puns --launder --pragmas --rwslots --argcast` | rc=0, every findings |
| `ninja readability` | rc=0, "readability gate: no count above the baseline" (unit-level warnings that exist without this batch: `btlAction.c`, `btlEffect.c`, `fclCombineEffect.c` ...); then `readability.py --update --write-docs`: "baseline lowered (9 totals fell)" |
| `pytest -q tests` | 1261 passed, 4 skipped, 12 subtests passed in 399.87s |
| `configure.py --force-split` + `ninja` | rc=0, `loadable image sha1: 9203646d9aa48ff24eb4ba4b328b02df468a9483  OK`, `SLUS_216.21 sha1: 3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb  OK`, `check config/checksum.sha1` ran |
| `link_report` vs the base `8dc2c59aae` (same checkout, `linked_report.base558.json`) | every scalar field equal (`linked_function_count 9396`, `linked_object_count 251`, `linked_tu_count 199`, `asm_fallback_function_count 3797`, `demoted_function_count 3`, `image_sha1`, `plan_sha1`): `scalar fields that differ: []` |
| `progress.py --check-dir progress` | "game code 99.79% (8,238 of 8,245 functions, 3,525,924 of 3,533,252 bytes), whole executable 74.80%, 8,241 essential functions linked from C" (unchanged) |
| `gen_game_ids.py --check` | not applicable here: it reads the disc image (`D:\Shin Megami Tensei - Persona 3 FES (USA)...iso`), which the container does not have; no id header is touched by this batch |

Re-run at tip `9adc723149` (the baseline commit and this note in the tree; the commit after it changes only this paragraph; `gates_final.out`, 09:35-09:50 UTC): `readability.py --gate` / `ninja readability` rc=0 "no count above the baseline"; `name_audit --gate` "no finding beyond the baseline (16 on the debt list)"; `eol_check 8dc2c59aae` "59 changed file(s); 0 with a wrong line ending"; `pytest -q tests` 1261 passed, 4 skipped, 12 subtests passed in 429.16s.

Readability counts ( baseline -> now): `fn_placeholder` 3,478 -> 3,125, `fn_ph_refs` 14,256 -> 12,534, `fn_nocomment` 1,512 -> 1,303, `data_placeholder` 376 -> 368, `data_ph_refs` 749 -> 741, `field_unk_untouched` 1,519 -> 1,513, `param_ph_def` 68 -> 64, `param_ph_proto` 396 -> 392, `type_addr_named` 49 -> 47 (the two merged / dropped payload views); the Event area's `fn_nocomment` falls 208 -> 12 and `fn_placeholder` 432 -> 103.

## Orpheus references (`git grep` in Orpheus `origin/main` `8c43b2a`, excluding `parked/p4` and the decomp submodule: `orpheus_refs.txt` in the evidence folder)

- the old names of the 3 renamed existing objects / functions (`evtMainSetFlag`, `gEvtMenuPageHandlers`, `gEvtMenuPickRows`) and the 5 data placeholders: **3 hits in 3 files**: `config/bounds_ledger.tsv:19` (an IR row of `FUN_0036fa80` = `evtMenuNodeOffsetDrawRow`: `gEvtMenuPickRows[node->kind]`), `tools/p3/data/twinmap.tsv:4093` (`0028b270 evtMainSetFlag` (P4) <-> `0036f490 evtMainSetFlag` (decomp), `norm-exact`: the decomp name column changes to `evtMainSetKeyfree`, the P4 side keeps its own name; the byte twin stays one) and `tools/mipsdiff/sigs.txt:3624` (that P4 function `0028b270 evtMainSetFlag` itself: nothing to change).
- the old field spellings (`flag24`, `value28`, `mode77c`, `value8d0`, `value8dc`, `closeTask`, `resetPending`, `resumeTask`, `eventTask`, `cursor104`, `cursor118`, `ownedBlock40`, `half20`, `blink*`, ... as `->x` / `.x`; the generic ones (`flags`, `kind`, `value`, `first`, `second`, `state`, `angle`, `scale`, `byteNN`/`halfNN`, ...) are not searchable): **0 hits**.
- the `FUN_` / `func_` spellings of the renamed addresses: **49 hits in 18 files** (placeholder names of the decomp as Orpheus pinned it; they follow when the pin moves): `UPSTREAM.md`, `config/bounds_ledger.tsv` (4: `FUN_00363030`, `FUN_0036fa80`, `FUN_00386430`, `FUN_0038ca80`), `config/mirror_fixes_late.txt` (4), `config/port0_views.tsv` (4), `docs/asm_worklist_retail.md` (5), `docs/p3/M3-REPORT.md`, `docs/p3/bug-classes.md` (9),
  `docs/retail_untaken_paths.md`, `overrides/00469b50.c` / `0046a9e0.c` / `0046ea80.c`, `tools/mipsdiff/{cases.py,harness.c,sigs.txt}`, `tools/p3/audit_arity.py`, `audit_returns.py`, `call_arity_audit.py`, `tools/p3/data/override_map.tsv` (4: `func_00394e70` -> `evtPMBuildHddFilePaths`, `func_0039a8a0` -> `evtCustomEventUpdateHanDenwaTask`, `func_0039b830` -> `evtCustomEventDestroyHanDenwaTask`, `func_0039f050` -> `evtMessageWindowSetLinkLevelArg`).

## Appendix: the 354 function renames

### G01: mt_evtMain.c (event player) (51 names)

| address | was | now |
| --- | --- | --- |
| 00361140 | `FUN_00361140` | `evtNodeInsertChildSorted` |
| 00361350 | `FUN_00361350` | `evtNodeCreateChild` |
| 00361890 | `FUN_00361890` | `evtNodeDeleteChild` |
| 00361c30 | `FUN_00361c30` | `evtWorkUnlinkNode` |
| 00361ca0 | `FUN_00361ca0` | `evtNodeCreate` |
| 00361d60 | `FUN_00361d60` | `evtNodeBindResource` |
| 00361dd0 | `FUN_00361dd0` | `evtNodeCreateBound` |
| 00361fe0 | `FUN_00361fe0` | `evtFindOrAddShortName` |
| 00363030 | `FUN_00363030` | `evtMainPlayInstantChild` |
| 003638e0 | `FUN_003638e0` | `evtMainPlayKeyedNode` |
| 00364470 | `FUN_00364470` | `evtUnitUpdateRotChange` |
| 003645c0 | `FUN_003645c0` | `evtUnitUpdateScaleChange` |
| 003646d0 | `FUN_003646d0` | `evtUnitUpdatePosChange` |
| 003648e0 | `FUN_003648e0` | `evtUnitUpdateDisp` |
| 00364a30 | `FUN_00364a30` | `evtUnitUpdateShadowOnOff` |
| 00364b10 | `FUN_00364b10` | `evtUnitUpdatePosChangeD` |
| 00364e40 | `FUN_00364e40` | `evtUnitUpdateKubi` |
| 003650c0 | `FUN_003650c0` | `evtUnitUpdateModelAttach` |
| 00365250 | `FUN_00365250` | `evtUnitUpdateIconDisp` |
| 00365360 | `FUN_00365360` | `evtUnitUpdateAlphaChange` |
| 00365430 | `FUN_00365430` | `evtMainUpdateUnitNodes` |
| 003655f0 | `FUN_003655f0` | `evtCtlCamUpdate` |
| 003657e0 | `FUN_003657e0` | `evtMainUpdateCtlCamNodes` |
| 003658b0 | `FUN_003658b0` | `evtMainUpdateFieldObjNodes` |
| 00365a40 | `FUN_00365a40` | `evtMainUpdateFieldEffNodes` |
| 00365b70 | `FUN_00365b70` | `evtMainUpdateBustUpNodes` |
| 00365cd0 | `FUN_00365cd0` | `evtMainUpdateP3EffNodes` |
| 00365f80 | `FUN_00365f80` | `evtMainUpdateMessageNodes` |
| 00366210 | `FUN_00366210` | `evtMainUpdateWaitNodes` |
| 00366330 | `FUN_00366330` | `evtMainUpdateJumpNodes` |
| 003663f0 | `FUN_003663f0` | `evtMainUpdateRanJumpNodes` |
| 00366540 | `FUN_00366540` | `evtUnitFindMotionChild` |
| 00366660 | `FUN_00366660` | `evtUnitUpdateMotionChange` |
| 00366970 | `FUN_00366970` | `evtMainUpdateUnitMotions` |
| 00366ac0 | `FUN_00366ac0` | `evtMainEvaluateFrame` |
| 0036d030 | `FUN_0036d030` | `evtMainUpdateWaitFlags` |
| 0036da10 | `FUN_0036da10` | `evtMainLoadEventField` |
| 0036db20 | `FUN_0036db20` | `evtEventViewerProcessSceneRead` |
| 0036e260 | `FUN_0036e260` | `evtEventViewerUpdateExit` |
| 0036e2f0 | `FUN_0036e2f0` | `evtEventViewerUpdateNpcLoad` |
| 0036e690 | `FUN_0036e690` | `evtEventViewerUpdatePlay` |
| 0036ed30 | `FUN_0036ed30` | `evtEventViewerUpdateSetup` |
| 0036edd0 | `FUN_0036edd0` | `evtEventViewerUpdateWaitLoad` |
| 0036ee30 | `FUN_0036ee30` | `evtEventViewerUpdateStart` |
| 0036f000 | `FUN_0036f000` | `evtMainReleaseEvent` |
| 0036f260 | `FUN_0036f260` | `evtEventViewerDestroyTask` |
| 0036f3b0 | `func_0036f3b0` | `evtEventViewerCreateTask` |
| 0036f480 | `func_0036f480` | `evtMainIsKeyfreeSet` |
| 0036f490 | `evtMainSetFlag` | `evtMainSetKeyfree` |
| 0036f4c0 | `func_0036f4c0` | `evtMainGetKeyfreeStartPos` |
| 0036f4d0 | `FUN_0036f4d0` | `evtMainResetKeyfree` |

### G02: mt_evtMisc.c (22 names)

| address | was | now |
| --- | --- | --- |
| 00386ae0 | `FUN_00386ae0` | `evtAllocPooled` |
| 00386b70 | `FUN_00386b70` | `evtFreePooled` |
| 00386c40 | `FUN_00386c40` | `evtPoolBytesAdd` |
| 00386e10 | `FUN_00386e10` | `evtGetMajorNo` |
| 00386e20 | `FUN_00386e20` | `evtSetMajorNo` |
| 00386e30 | `FUN_00386e30` | `evtGetMinorNo` |
| 00386e40 | `FUN_00386e40` | `evtSetMinorNo` |
| 00386f70 | `FUN_00386f70` | `evtDrawRect2D` |
| 003877c0 | `FUN_003877c0` | `evtDrawTexturedQuad2D` |
| 00388000 | `FUN_00388000` | `evtDrawTexturedRect2D` |
| 00388a40 | `FUN_00388a40` | `evtDrawLine2D` |
| 00388df0 | `FUN_00388df0` | `evtPickWeightedIndex` |
| 0038a220 | `FUN_0038a220` | `evtMenuLayerDepth` |
| 0038a480 | `FUN_0038a480` | `evtClampAdd` |
| 0038a4b0 | `FUN_0038a4b0` | `evtMessageChildGetValue` |
| 0038c460 | `FUN_0038c460` | `evtNodeFindChildrenAround` |
| 0038ca80 | `FUN_0038ca80` | `evtApplySceneLightSlots` |
| 0038cc10 | `FUN_0038cc10` | `evtApplyLightSlotToResource` |
| 0038d6b0 | `FUN_0038d6b0` | `evtSetCutFlag` |
| 0038d6f0 | `FUN_0038d6f0` | `evtGetCutFlag` |
| 0038d790 | `FUN_0038d790` | `evtChildEnsurePathBlock` |
| 0038d980 | `FUN_0038d980` | `evtGetCutFlagCommand` |

### G03: mt_evtLoadSave.c (11 names)

| address | was | now |
| --- | --- | --- |
| 0038f440 | `FUN_0038f440` | `evtLoadChildFromRecord` |
| 0038f8c0 | `FUN_0038f8c0` | `evtLoadUnitChildren` |
| 0038ffb0 | `FUN_0038ffb0` | `evtLoadBustUpNodes` |
| 003902c0 | `FUN_003902c0` | `evtLoadKomaNodes` |
| 003905f0 | `FUN_003905f0` | `evtLoadP3EffNodes` |
| 00390920 | `FUN_00390920` | `evtLoadCEventNodes` |
| 00390c90 | `FUN_00390c90` | `evtLoadFieldObjNodes` |
| 00390ef0 | `FUN_00390ef0` | `evtLoadPackUnitModel` |
| 00391080 | `FUN_00391080` | `evtLoadPackUnitNodes` |
| 003912f0 | `FUN_003912f0` | `evtLoadSceneNodes` |
| 00393e30 | `FUN_00393e30` | `evtRequestLoad` |

### G04: mt_misc.c (24 names)

| address | was | now |
| --- | --- | --- |
| 00394070 | `FUN_00394070` | `mtMiscLerpMotionMatrix` |
| 00394270 | `FUN_00394270` | `evtSceneSourceCreate` |
| 003942f0 | `FUN_003942f0` | `evtSceneSourceBind` |
| 00394c30 | `FUN_00394c30` | `evtSceneSourceRelease` |
| 00394e70 | `FUN_00394e70` | `evtPMBuildHddFilePaths` |
| 00395000 | `FUN_00395000` | `evtPMBuildFilePaths` |
| 00395230 | `FUN_00395230` | `mtMiscRandomPercentBelow` |
| 00395550 | `FUN_00395550` | `mtMiscRequestDebugQuad` |
| 00395570 | `FUN_00395570` | `mtMiscDrawDebugQuad` |
| 003957d0 | `FUN_003957d0` | `mtMiscRequestDebugAxes` |
| 00395810 | `FUN_00395810` | `mtMiscDrawDebugAxes` |
| 00395930 | `FUN_00395930` | `mtMiscRequestDebugPath` |
| 00395950 | `FUN_00395950` | `mtMiscDrawDebugPath` |
| 00395e20 | `FUN_00395e20` | `mtMiscDrawCurvePreview` |
| 00396250 | `FUN_00396250` | `mtMiscRequestCurvePreview` |
| 00396410 | `FUN_00396410` | `mtMiscCreateEventDrawTasks` |
| 003964c0 | `FUN_003964c0` | `evtEffectTableCreate` |
| 00396530 | `FUN_00396530` | `evtEffectTableRelease` |
| 003965f0 | `FUN_003965f0` | `evtEffectTableUpdateLoad` |
| 00396c70 | `FUN_00396c70` | `mtMiscStartKoma` |
| 00396e30 | `FUN_00396e30` | `mtMiscShowKoma` |
| 00396ed0 | `FUN_00396ed0` | `mtMiscGetKomaState` |
| 00396f50 | `func_00396f50` | `mtMiscEndKoma` |
| 003970d0 | `FUN_003970d0` | `mtMiscDestroyAllKomaSlots` |

### G05: mt_evtCutin.c (8 names)

| address | was | now |
| --- | --- | --- |
| 003971a0 | `FUN_003971a0` | `evtCutinPlayKomaCommand` |
| 003973e0 | `FUN_003973e0` | `evtCutinEndKomaCommand` |
| 00397520 | `FUN_00397520` | `evtCutinGetSequenceCount` |
| 00397580 | `FUN_00397580` | `evtCutinGetSequenceValue` |
| 00397630 | `FUN_00397630` | `evtCutinGetSequenceByte` |
| 003976f0 | `FUN_003976f0` | `evtCutinGetSequencePair` |
| 003977c0 | `FUN_003977c0` | `evtCutinGetSequenceIds` |
| 00397870 | `FUN_00397870` | `evtCutinGetSequenceQuad` |

### G06: mt_evtPMFileReader.c (5 names)

| address | was | now |
| --- | --- | --- |
| 00397950 | `FUN_00397950` | `evtPMFileReaderUpdateTask` |
| 00397d60 | `FUN_00397d60` | `evtPMFileReaderDestroyTask` |
| 00397ec0 | `FUN_00397ec0` | `evtPMFileReaderCreateTask` |
| 00398060 | `func_00398060` | `evtPMFileReaderIsReady` |
| 003980e0 | `FUN_003980e0` | `evtPMFileReaderGetWork` |

### G07: mt_evtCustomEvent.c (9 names)

| address | was | now |
| --- | --- | --- |
| 0039a8a0 | `FUN_0039a8a0` | `evtCustomEventUpdateHanDenwaTask` |
| 0039b830 | `FUN_0039b830` | `evtCustomEventDestroyHanDenwaTask` |
| 0039e1b0 | `FUN_0039e1b0` | `evtCustomEventStart` |
| 0039e700 | `FUN_0039e700` | `evtCustomEventLoadAttachModelList` |
| 0039e820 | `FUN_0039e820` | `evtCustomEventDetachAllModels` |
| 0039e880 | `FUN_0039e880` | `evtCustomEventAttachModel` |
| 0039ea20 | `FUN_0039ea20` | `evtCustomEventDetachModel` |
| 0039eaa0 | `FUN_0039eaa0` | `evtCustomEventLoadPackModelList` |
| 0039ec10 | `FUN_0039ec10` | `evtCustomEventGetPackModel` |

### G08: mt_evtMessage.c / mt_evtCardEffect.c (21 names)

| address | was | now |
| --- | --- | --- |
| 0039ec70 | `func_0039ec70` | `evtMessageWindowOpenType0` |
| 0039ed20 | `FUN_0039ed20` | `evtMessageWindowOpenType1` |
| 0039edd0 | `func_0039edd0` | `evtMessageWindowOpenType2` |
| 0039ee80 | `FUN_0039ee80` | `evtMessageWindowClose` |
| 0039eef0 | `FUN_0039eef0` | `evtMessageWindowSetNumberArg` |
| 0039ef30 | `FUN_0039ef30` | `evtMessageWindowSetTextArg` |
| 0039ef70 | `FUN_0039ef70` | `evtMessageWindowSetLinkTitleArg` |
| 0039efd0 | `FUN_0039efd0` | `evtMessageWindowSetLinkArcanaNameArg` |
| 0039f050 | `FUN_0039f050` | `evtMessageWindowSetLinkLevelArg` |
| 0039f0c0 | `FUN_0039f0c0` | `evtMessageWindowSetEventPlaceArg` |
| 0039f190 | `FUN_0039f190` | `evtMessageWindowSetUltimatePersonaNameArg` |
| 0039f210 | `FUN_0039f210` | `evtMessageWindowRequest` |
| 0039f410 | `FUN_0039f410` | `evtMessageWindowUpdate` |
| 0039f7c0 | `FUN_0039f7c0` | `evtMessageWindowSetHiddenMask` |
| 0039f800 | `FUN_0039f800` | `evtMessageWindowGetResult` |
| 0039f850 | `FUN_0039f850` | `evtMessageCardTexturesReady` |
| 0039f950 | `FUN_0039f950` | `evtMessageSaveSceneModelStates` |
| 0039fb10 | `FUN_0039fb10` | `evtMessageFreezeSceneModels` |
| 0039ffc0 | `FUN_0039ffc0` | `evtMessageDrawCardFlip` |
| 003a1f30 | `FUN_003a1f30` | `evtCardEffectDestroyTask` |
| 003a2090 | `FUN_003a2090` | `evtCardEffectCreateTask` |

### A02: mt_evtMenu.c (event debug editor) (135 names)

| address | was | now |
| --- | --- | --- |
| 0036f500 | `FUN_0036f500` | `evtNodeKindHasConditionColumn` |
| 0036f5f0 | `FUN_0036f5f0` | `evtMenuPushPage` |
| 0036f640 | `FUN_0036f640` | `evtMenuPopPage` |
| 0036f680 | `FUN_0036f680` | `evtMenuMoveListCursor` |
| 0036f900 | `FUN_0036f900` | `evtMenuDrawList` |
| 0036fa40 | `FUN_0036fa40` | `evtMenuGetSelectedOffsetPart` |
| 0036fa80 | `FUN_0036fa80` | `evtMenuNodeOffsetDrawRow` |
| 0036fda0 | `FUN_0036fda0` | `evtMenuNodeOffsetPage` |
| 00370230 | `FUN_00370230` | `evtMenuMotionChangeDrawTitle` |
| 003702a0 | `FUN_003702a0` | `evtMenuMotionChangeDrawRow` |
| 003709d0 | `FUN_003709d0` | `evtMenuMotionChangePage` |
| 00371350 | `FUN_00371350` | `evtMenuSlightTargetDrawRow` |
| 003715b0 | `FUN_003715b0` | `evtMenuSlightTargetPage` |
| 00371710 | `FUN_00371710` | `evtMenuMessageDrawTitle` |
| 00371790 | `FUN_00371790` | `evtMenuMessageDrawRow` |
| 00371dd0 | `FUN_00371dd0` | `evtMenuMessagePage` |
| 00372260 | `FUN_00372260` | `evtMenuConditionDrawTitle` |
| 003722d0 | `FUN_003722d0` | `evtMenuConditionDrawRow` |
| 00372790 | `FUN_00372790` | `evtMenuConditionPage` |
| 00372c40 | `FUN_00372c40` | `evtMenuEditSpriteChild` |
| 003747a0 | `FUN_003747a0` | `evtMenuResourcePickDrawRow` |
| 00374af0 | `FUN_00374af0` | `evtMenuResourcePickPage` |
| 00374c90 | `FUN_00374c90` | `evtMenuEventSelectDrawTitle` |
| 00374d30 | `FUN_00374d30` | `evtMenuEventSelectDrawRow` |
| 00375000 | `FUN_00375000` | `evtMenuEventSelectPage` |
| 00375350 | `FUN_00375350` | `evtMenuFloatValueDrawTitle` |
| 003753c0 | `FUN_003753c0` | `evtMenuFloatValueDrawRow` |
| 00375590 | `FUN_00375590` | `evtMenuFloatValuePage` |
| 003756e0 | `FUN_003756e0` | `evtMenuIntValueDrawTitle` |
| 00375750 | `FUN_00375750` | `evtMenuIntValueDrawRow` |
| 00375900 | `FUN_00375900` | `evtMenuIntValuePage` |
| 00375a40 | `FUN_00375a40` | `evtMenuFrameValueDrawTitle` |
| 00375ab0 | `FUN_00375ab0` | `evtMenuFrameValueDrawRow` |
| 00375d70 | `FUN_00375d70` | `evtMenuFrameValuePage` |
| 00375f30 | `FUN_00375f30` | `evtMenuChildListDrawTitle` |
| 003760a0 | `FUN_003760a0` | `evtMenuDrawChildRow` |
| 003797b0 | `FUN_003797b0` | `evtMenuChildListDrawRow` |
| 003798f0 | `FUN_003798f0` | `evtMenuChildListPage` |
| 00379c30 | `FUN_00379c30` | `evtMenuNodeListDrawRow` |
| 00379f30 | `FUN_00379f30` | `evtMenuNodeListPage` |
| 0037a150 | `FUN_0037a150` | `evtMenuNameKeyboardDrawTitle` |
| 0037a1e0 | `FUN_0037a1e0` | `evtMenuNameKeyboardDrawRow` |
| 0037a2b0 | `FUN_0037a2b0` | `evtMenuNameKeyboardPage` |
| 0037a4d0 | `FUN_0037a4d0` | `evtMenuChoiceDrawTitle` |
| 0037a560 | `FUN_0037a560` | `evtMenuChoiceDrawRow` |
| 0037a640 | `FUN_0037a640` | `evtMenuChoicePage` |
| 0037a790 | `FUN_0037a790` | `evtMenuProjectDrawRow` |
| 0037abd0 | `FUN_0037abd0` | `evtMenuProjectPage` |
| 0037acc0 | `FUN_0037acc0` | `evtMenuPosChangeDrawTitle` |
| 0037ad30 | `FUN_0037ad30` | `evtMenuPosChangeDrawRow` |
| 0037afc0 | `FUN_0037afc0` | `evtMenuPosChangePage` |
| 0037ba80 | `FUN_0037ba80` | `evtMenuRotChangeDrawTitle` |
| 0037baf0 | `FUN_0037baf0` | `evtMenuRotChangeDrawRow` |
| 0037be50 | `FUN_0037be50` | `evtMenuRotChangePage` |
| 0037c2e0 | `FUN_0037c2e0` | `evtMenuDirectMoveDrawTitle` |
| 0037c350 | `FUN_0037c350` | `evtMenuDirectMoveDrawRow` |
| 0037caf0 | `FUN_0037caf0` | `evtMenuDirectMovePage` |
| 0037cf50 | `FUN_0037cf50` | `evtMenuLoadPathEditor` |
| 0037cfe0 | `FUN_0037cfe0` | `evtMenuAppendBezierSegment` |
| 0037d4d0 | `FUN_0037d4d0` | `evtMenuBezierEditDrawTitle` |
| 0037d540 | `FUN_0037d540` | `evtMenuBezierEditDrawRow` |
| 0037d5d0 | `FUN_0037d5d0` | `evtMenuBezierEditPage` |
| 0037df50 | `FUN_0037df50` | `evtMenuIconDrawTitle` |
| 0037dfc0 | `FUN_0037dfc0` | `evtMenuIconDrawRow` |
| 0037e1b0 | `FUN_0037e1b0` | `evtMenuIconPage` |
| 0037e3f0 | `FUN_0037e3f0` | `evtMenuKomaDrawTitle` |
| 0037e460 | `FUN_0037e460` | `evtMenuKomaDrawRow` |
| 0037ead0 | `FUN_0037ead0` | `evtMenuKomaPage` |
| 0037f050 | `FUN_0037f050` | `evtMenuKubiDrawTitle` |
| 0037f0c0 | `FUN_0037f0c0` | `evtMenuKubiDrawRow` |
| 0037f3d0 | `FUN_0037f3d0` | `evtMenuKubiPage` |
| 0037f5e0 | `FUN_0037f5e0` | `evtMenuRandomJumpDrawTitle` |
| 0037f650 | `FUN_0037f650` | `evtMenuRandomJumpDrawRow` |
| 0037fae0 | `FUN_0037fae0` | `evtMenuRandomJumpPage` |
| 0037ff10 | `FUN_0037ff10` | `evtMenuCustomEventDrawTitle` |
| 0037ff80 | `FUN_0037ff80` | `evtMenuCustomEventDrawRow` |
| 00380200 | `FUN_00380200` | `evtMenuCustomEventPage` |
| 00380310 | `FUN_00380310` | `evtMenuCondJumpDrawTitle` |
| 00380380 | `FUN_00380380` | `evtMenuCondJumpDrawRow` |
| 003806f0 | `FUN_003806f0` | `evtMenuCondJumpPage` |
| 003809c0 | `FUN_003809c0` | `evtMenuAttachModelDrawTitle` |
| 00380a30 | `FUN_00380a30` | `evtMenuAttachModelDrawRow` |
| 00380d70 | `FUN_00380d70` | `evtMenuAttachModelPage` |
| 003810a0 | `FUN_003810a0` | `evtMenuComuLvRandomJumpDrawTitle` |
| 00381110 | `FUN_00381110` | `evtMenuComuLvRandomJumpDrawRow` |
| 00381280 | `FUN_00381280` | `evtMenuComuLvRandomJumpPage` |
| 003814d0 | `FUN_003814d0` | `evtMenuParamUpDownDrawTitle` |
| 00381540 | `FUN_00381540` | `evtMenuParamUpDownDrawRow` |
| 003819b0 | `FUN_003819b0` | `evtMenuParamUpDownPage` |
| 00381bf0 | `FUN_00381bf0` | `evtMenuCountJumpDrawTitle` |
| 00381c60 | `FUN_00381c60` | `evtMenuCountJumpDrawRow` |
| 003820e0 | `FUN_003820e0` | `evtMenuCountJumpPage` |
| 00382320 | `FUN_00382320` | `evtMenuHolidayJumpDrawTitle` |
| 00382390 | `FUN_00382390` | `evtMenuHolidayJumpDrawRow` |
| 00382500 | `FUN_00382500` | `evtMenuHolidayJumpPage` |
| 003826f0 | `FUN_003826f0` | `evtMenuFunctionCurveDrawTitle` |
| 00382760 | `FUN_00382760` | `evtMenuFunctionCurveDrawRow` |
| 00382840 | `FUN_00382840` | `evtMenuFunctionCurvePage` |
| 00382c10 | `FUN_00382c10` | `evtMenuPresentReceiveDrawTitle` |
| 00382c80 | `FUN_00382c80` | `evtMenuPresentReceiveDrawRow` |
| 00382d60 | `FUN_00382d60` | `evtMenuPresentReceivePage` |
| 00382ec0 | `FUN_00382ec0` | `evtMenuFieldObjAnimDrawTitle` |
| 00383360 | `FUN_00383360` | `evtMenuFieldObjAnimPage` |
| 00383810 | `FUN_00383810` | `evtMenuPresentGiveDrawTitle` |
| 00383880 | `FUN_00383880` | `evtMenuPresentGiveDrawRow` |
| 00383d80 | `FUN_00383d80` | `evtMenuPresentGivePage` |
| 00384060 | `FUN_00384060` | `evtMenuDebugDrawTitle` |
| 003840d0 | `FUN_003840d0` | `evtMenuDebugDrawRow` |
| 00384370 | `FUN_00384370` | `evtMenuDebugPage` |
| 003844b0 | `FUN_003844b0` | `evtMenuCardEffectDrawTitle` |
| 00384520 | `FUN_00384520` | `evtMenuCardEffectDrawRow` |
| 00384780 | `FUN_00384780` | `evtMenuCardEffectPage` |
| 003849e0 | `FUN_003849e0` | `evtMenuFootstepDrawTitle` |
| 00384a50 | `FUN_00384a50` | `evtMenuFootstepDrawRow` |
| 00384d30 | `FUN_00384d30` | `evtMenuFootstepPage` |
| 003851f0 | `FUN_003851f0` | `evtMenuSpuSeDrawTitle` |
| 00385260 | `FUN_00385260` | `evtMenuSpuSeDrawRow` |
| 00385520 | `FUN_00385520` | `evtMenuSpuSePage` |
| 00385860 | `FUN_00385860` | `evtMenuRunPage` |
| 003858c0 | `FUN_003858c0` | `evtMenuCreatePanels` |
| 00385b20 | `FUN_00385b20` | `evtMenuHidePanels` |
| 00385ba0 | `FUN_00385ba0` | `evtMenuWindowDebugCallback` |
| 00385bd0 | `FUN_00385bd0` | `evtMenuOpenBustupWindow` |
| 00385cd0 | `FUN_00385cd0` | `evtMenuOpenLightWindow` |
| 00385e20 | `FUN_00385e20` | `evtMenuOpenFieldNoWindow` |
| 00385f00 | `FUN_00385f00` | `evtMenuOpenPcControlWindow` |
| 00385f90 | `FUN_00385f90` | `evtMenuOpenEffectCreateWindow` |
| 00386060 | `FUN_00386060` | `evtMenuOpenEffectMoveWindow` |
| 00386430 | `FUN_00386430` | `evtMenuOpenUnitPickWindow` |
| 003865f0 | `FUN_003865f0` | `evtMenuOpenUseCounterWindow` |
| 00386680 | `FUN_00386680` | `evtMenuOpenPadActWindow` |
| 00386780 | `FUN_00386780` | `evtMenuOpenUnitAlphaWindow` |
| 00386860 | `FUN_00386860` | `evtMenuOpenEffectAlphaWindow` |
| 00386940 | `FUN_00386940` | `evtMenuOpenUnitScaleWindow` |
| 00386a00 | `FUN_00386a00` | `evtMenuOpenSpuFileWindow` |

### A03: mt_evtMain.c (editor part) (44 names)

| address | was | now |
| --- | --- | --- |
| 00361200 | `FUN_00361200` | `evtNodeDetachChild` |
| 00361270 | `FUN_00361270` | `evtNodeSortChildren` |
| 00361830 | `FUN_00361830` | `evtMenuGetSelectedChild` |
| 00361980 | `FUN_00361980` | `evtMenuDeleteSelectedChild` |
| 00361ee0 | `func_00361ee0` | `evtWorkCountNodesOfKind` |
| 00361f20 | `func_00361f20` | `evtWorkCountNodes` |
| 00362290 | `FUN_00362290` | `evtWorkFindNextCameraChild` |
| 00362310 | `FUN_00362310` | `evtWorkFindPrevCameraChild` |
| 003628f0 | `FUN_003628f0` | `evtMenuUpdateDebugCamera` |
| 00366eb0 | `FUN_00366eb0` | `evtMenuMotionChangeCommit` |
| 00366f90 | `FUN_00366f90` | `evtMenuSlightTargetCommit` |
| 003670f0 | `FUN_003670f0` | `evtMenuPosChangeCommit` |
| 00367230 | `FUN_00367230` | `evtMenuRotChangeCommit` |
| 00367390 | `FUN_00367390` | `evtMenuConditionCommit` |
| 00367a20 | `FUN_00367a20` | `evtMenuDirectMoveCommit` |
| 00367cb0 | `FUN_00367cb0` | `evtMenuBezierEditCommit` |
| 00367d70 | `FUN_00367d70` | `evtMenuIconCommit` |
| 00367e00 | `FUN_00367e00` | `evtMenuKomaCommit` |
| 00367ec0 | `FUN_00367ec0` | `evtMenuKubiCommit` |
| 00368020 | `FUN_00368020` | `evtMenuRandomJumpCommit` |
| 003680e0 | `FUN_003680e0` | `evtMenuCustomEventCommit` |
| 003682f0 | `FUN_003682f0` | `evtMenuCondJumpCommit` |
| 003683a0 | `FUN_003683a0` | `evtMenuAttachModelCommit` |
| 00368440 | `FUN_00368440` | `evtMenuComuLvRandomJumpCommit` |
| 003684d0 | `FUN_003684d0` | `evtMenuParamUpDownCommit` |
| 003685c0 | `FUN_003685c0` | `evtMenuCountJumpCommit` |
| 00368680 | `FUN_00368680` | `evtMenuHolidayJumpCommit` |
| 00368710 | `FUN_00368710` | `evtMenuFunctionCurveCommit` |
| 003687b0 | `FUN_003687b0` | `evtMenuPresentReceiveCommit` |
| 00368830 | `FUN_00368830` | `evtMenuFieldObjAnimCommit` |
| 003688d0 | `FUN_003688d0` | `evtMenuPresentGiveCommit` |
| 00368a30 | `FUN_00368a30` | `evtMenuCardEffectCommit` |
| 00368b00 | `FUN_00368b00` | `evtMenuFootstepCommit` |
| 00368c10 | `FUN_00368c10` | `evtMenuSpuSeCommit` |
| 00368cb0 | `FUN_00368cb0` | `evtMenuMessageCommit` |
| 00368d70 | `FUN_00368d70` | `evtMenuEventSelectCommit` |
| 00368f20 | `FUN_00368f20` | `evtMenuResourcePickCommit` |
| 00369320 | `FUN_00369320` | `evtMenuValueCommit` |
| 003698a0 | `FUN_003698a0` | `evtMenuFrameValueCommit` |
| 00369a20 | `FUN_00369a20` | `evtMenuChildListCommit` |
| 0036be10 | `FUN_0036be10` | `evtMenuNodeListCommit` |
| 0036be60 | `FUN_0036be60` | `evtMenuChoiceCommit` |
| 0036cc30 | `FUN_0036cc30` | `evtMenuProjectCommit` |
| 0036d5f0 | `FUN_0036d5f0` | `evtMenuUpdateState` |

### A04: k_vpad.c (field editor) (8 names)

| address | was | now |
| --- | --- | --- |
| 001e1840 | `func_001e1840` | `K_VPad_GetFieldEditorNodes` |
| 001e2430 | `func_001e2430` | `K_VPad_BuildFieldEditorNodes` |
| 001e2810 | `func_001e2810` | `K_VPad_FindFieldResourceNode` |
| 001e2850 | `func_001e2850` | `K_VPad_AllocFieldResourceNode` |
| 001e28a0 | `func_001e28a0` | `K_VPad_FreeFieldResourceNode` |
| 001e29e0 | `func_001e29e0` | `K_VPad_FindFieldTaskNode` |
| 001e2a20 | `func_001e2a20` | `K_VPad_AllocFieldTaskNode` |
| 001e2a70 | `func_001e2a70` | `K_VPad_FreeFieldTaskNode` |

### A05: k_sceneDraw.c / k_lbox.c (16 names)

| address | was | now |
| --- | --- | --- |
| 001a23d0 | `func_001a23d0` | `K_SceneDraw_SetKskWindowRequest` |
| 001a23e0 | `func_001a23e0` | `K_SceneDraw_LayoutKskWindow` |
| 001a2720 | `func_001a2720` | `K_SceneDraw_DrawKskListBoxEntries` |
| 001a3bf0 | `func_001a3bf0` | `sdkLboxSetRequest` |
| 001a3c30 | `func_001a3c30` | `sdkLboxFitToEntries` |
| 001a3f20 | `func_001a3f20` | `sdkLboxAddEntry` |
| 001a4010 | `func_001a4010` | `sdkLboxGetEntryName` |
| 001a4090 | `func_001a4090` | `sdkLboxSetEntryText` |
| 001a4110 | `func_001a4110` | `sdkLboxSetEntryInt` |
| 001a41f0 | `func_001a41f0` | `sdkLboxSetEntryToggle` |
| 001a4260 | `func_001a4260` | `sdkLboxSetEntryFloat` |
| 001a42f0 | `func_001a42f0` | `sdkLboxGetFloatValuePtr` |
| 001a4330 | `func_001a4330` | `sdkLboxFindEntry` |
| 001a4380 | `func_001a4380` | `sdkLboxRemoveEntry` |
| 001a44a0 | `func_001a44a0` | `sdkLboxClearEntries` |
| 001a4510 | `func_001a4510` | `sdkLboxGetSelectedId` |


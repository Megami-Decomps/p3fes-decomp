# Recovery inventory 89

Batch `r5-s` (apply contributor r5sapply, 12/11), epyc scratch `~/p3decomp/r5sa` (build cache warm from the r5-e4 checkout).
Input: <worktree> (reviewer r5srev, 243 data rows, groups P1A..G05, notes N1-N16), `r5srev.tsv` (verdicts / reasons), `r5srev-plans/`, `r5srev-exps/`.
Base: `p3fes-complete` (`0d37e0012c`), then merged: tip `1bed0ab69e` (`3572291bd9`, r5-e2) (`a2f805bf98`, r5-e1) before the final gates.
Every tool run was on epyc (`localhost/p3decomp-ci`); **every rename.py / rename_data.py / rename_fields.py run was committed at once** (N14: a failed run restores uncommitted work).

## 1. What landed

| group | what | result |
| --- | --- | --- |
| P1A | `func_003af770` moved from `frTagTable.c` to the head of `_frFont.c`, `frFontSlotLoadResource` (provisional) | applied (the moved lines were LF in a CRLF file: fixed, eol gate) |
| P1B | `FUN_003b55b0 / 55d0 / 5620` moved from `resrcManager.c` to the head of `mt_scene.c`: `MT_Scene_GetEaseCurve / SetEaseCurve / HasFieldModelFile` (inferred) | applied; the `#undef` lines of the moved block and the two now dead declarations in `resrcManager.c` removed |
| P1C | `sflPselOverlayInit` moved from `br_item.c` to `sfl_psel2.c`; `sflPsel0026xxxx` -> `maestroBlobGetEntryEdgeUv / Width / Height / Raster` (provisional) | applied; the moved `bpTexGetDepth(10)` would have raised `Main/Social` `magic_site` by one: named `SFL_PSEL_FADE_QUAD_DEPTH_SLOT` |
| P1D | `func_0010cac0` moved from `h_sfdply.c` to `h_sndcom.c` with its glue statics: `H_SndCom_InitBankSlots` (provisional) | applied; link gates after the move (checksum OK, `link_report` 258 / 258, 9,396 from C, 3 demoted unchanged, `ninja data` clean); `sceCalls.h` included for `func_0051db00` |
| P2E | the `gc_pose` setters: prototypes unified with the real types (position setters take `GcPosePositionController*`, rotation setters `GcPoseController*`; the callers' own `void*` externs and the casts of `sfl_camera.c` are gone), then 9 of 12 names: `gcPoseSetRandomPositionParams / Scale / Mode`, `SetCompositePositionMode`, `SetTranslationPositionMode`, `SetCompositeRotationMode`, `SetRandomRotationMode`, `gcPoseSetRotationVectorElement -> gcPoseSetCompositeRotationSource` (X01), `gcPoseSampleRandomRotation` (provisional; the sampler is made global and declared in `gc_pose.h`: a static function with an extern user in another unit does not link under a new name) | applied (3 held: section 3) |
| P2F | `bpRoot` | `bpRootIsStartBlocked` -> `bpRootReturn0` (row 46); row 34 stale (section 2) |
| P2G | `opTitleForEachMeshVertex` | **not applied** (section 3; `FUN_00269a10` / `opTitle00269a10` keep their names) |
| R01-R25 | 16 rename.py runs, one per defining file: 1 + 4 + 1 + 7 (the five `effAfter*` + `K_BuildRotatedXzQuad` + `AfPackNoop` in ONE run) + 1 + 2 + 1 + 1 + 1 + 2 + 1 + 1 + 1 + 1 + 1 + 1 names | applied (R06 / R12 / R13 superseded, R15 re-targeted: section 2) |
| D1 | `fclDestroyMessage\n` inlined in `nmCmdList.c` (`tools/lit_accept.py`: verify, `link_report --explain`, literal / reloc audits) | applied; `uttmx.c` `battle/cutin/` rejected by the same checks |
| D2 | `sBtlRevivalMessageBmd`, `gFrFontUnusedColumnWidth`, `gYSmapStairsUnusedFlag` (`rename_data.py`), `gItfMesTag16UnusedArg0 / 1` (`rename.py` data plan: `gp0x` spellings) | applied |
| D3 | `gFclFieldVisibleLog / Text / File / Format`, `gTraceLineFormat`, `gFclMiscSourceFile` | applied as data names (section 3 for the difference from the review) |
| D4 | the three doubles at `0x7cad00..0x7cad10` | applied as names `gMdlEffectPiDoubleA / InvPiDouble / PiDoubleB`, not as literals (section 3) |
| D5 | 16 provisional objects (`rename_data.py`) + 4 (`rename.py` data plans: `FUN_` / `PTR_DAT_` spellings) | applied |
| D6 | dead extern `DAT_007ce308` of `sfl_card.c` (and its unused `BP_PANEL_GLOBAL`) | applied |
| T1 / T2 | 10 type renames (whole word over `src/ include/ config/`; the two `config/field_sources.txt` keys re-sorted); 6 dead typedefs deleted | applied |
| F1 | 10 `unusedXXXX` field conversions (`rename_fields.py`, 20 occurrences) | applied; `field_unk_touched` 26 -> 16 |
| F2 | `Model.unk_35c` alias removal | **not applied** (section 3) |
| L01-L23 | the parameter / local renames of the L rows in 19 commits (a scripted, scope-checked edit: each name inside ONE function body / block, the declarations in headers in the same commit) | applied |
| C | comments (`evtCutinDeleteHaitiNpcs`, `K_BuildRotatedXzQuad`, `DAT_007caf08`), the `lit_inline.py` guard + test, `docs/naming.md` (stub name rule; the btlVoice module word / accepted unit findings) | applied |
| G01 / G04 | ledger rows `right medium r5srev` (`btlVoiceUpdatePerEfect2Packet`, `btlActionFindByCharIdAndStatus`, `btlAICommandAnySideUnitMatches`, `effMiscMatrixToQuatVU`) | applied |

## 2. Rows that were stale at this base (r5-uapply landed after the review's tree)

The review was made on; `r5-uapply` (gates 587 and later) had meanwhile renamed several of the same functions. Checked word by word against the tree:

* **row 34** `bpRoot001feea0 -> bpRootRequestPartyPanelHide`: the function is already `bpRootStartPanelDamageFlash` (HIGH, `right high r5uapply`). Not applied; the prep edit exp_F (drop the header declaration) is moot: btlEfficacy.c already calls it as `FUN_001feea0`.
* **rows 8 / 10** (R06): `h_campStartItemFrameTransitions` / `h_campStartItemFrameFadeOut` exist (r5uapply, HIGH) instead of `...SlideIn` / the proposed `...FadeOut` pairing; not applied.
* **R12 / R13**: `brpSeqStartBirthPrompt` and `scrComuSetLinkReversed` are already in the tree under the reviewed names (r5uapply, the second one even HIGH). Nothing to do.
* **rows 44 / 45 / 46** were re-targeted to the current names: `bpResSetIntroMode -> bpResSetUnused006c` and `bpRootIsStartBlocked -> bpRootReturn0` replace r5-uapply's provisional (role-claiming) names with the neutral stub names (the parent's stub rule), `func_0021bb50 -> bpResReturn0`; plans built with `old` (`rename.py` handles provisional -> provisional in place: tag text, registry, ledger).
* The `mt_scene.c` conflict of the merge: `Vpad_BuildRotatedQuad` of e2's new `RESRC_FLAG_DIRTY` line is `K_BuildRotatedXzQuad` now; the merge brought `btlUnit.c` / `btlFormation.c` / `btlVoice.c` conflicts of the same kind (e1's enum constants next to my type / local renames): resolved by taking e1's text and re-applying the names; `config/enum_rules.txt` of e1 named `btlFormationIsReady` in a `func:` rule: now `btlFormationUpdatePacket`.

## 3. Differences from the review (and why)

* **exp_E2 / exp_G2 (void* prototype unification) replaced by a typed unification.** The reviewer ran every plausibility gate on them but not the readability ratchet: the 12 `void* poseWork` parameters of `gc_pose` and the `void* callbackWork` of `opTitleForEachMeshVertex` are counted `untyped_decl` (+22 in `Main/Battle/Cmd`, +1 in `Main/Battle/Panel`; the ratchet allows no rise). A rename-only version joins the typed definitions with the callers' own `void*` / differently typed local externs (the old spellings hid that: `func_0024f2c0` vs `gcPose0024f2c0`) and creates `proto_conflicts` sites that are not on the baseline (which may only shrink). What landed instead, without `void*` and without a cast: the position setters (`SetRandomPositionParams / Scale / Mode`, `SetCompositePositionMode`, `SetTranslationPositionMode`) take the 0x64-byte `GcPosePositionController` that `SflCardNode` / `SflCameraNode` keep (the body reads `pose->mode` / `pose->data.random` as `gcPoseStopTranslation` already does), the rotation setters (`SetCompositeRotationMode`, `SetRandomRotationMode`, `gcPoseSetRotationVectorElement`) the full `GcPoseController` the callers keep; `gc_pose.h` declares them, the callers' externs (`sfl_card.c` 8, `sfl_camera.c` 2, `sfl_result.h` 1, `br_friend.c` 1) are deleted, the two `(GcPoseController*)&node->...` casts of `sfl_camera.c` disappear (two `argcast_allowlist.txt` lines deleted). `rename.py` reports the five units unchanged. **Held (3)**: `gcPoseSampleRandomPosition` (`gcPose0024f410`: static in `gc_pose.c`, its internal callers pass `GcPoseController*`, `sfl_card.c` passes `GcPosePositionController*`: no one type fits both, and a static with an extern user does not link under a new name), `gcPoseSetFixedPositionMode` (`br_root.c` passes the `u8 cameraFrom[0x64]` / `cameraTo[0x64]` byte arrays of `br_card.h`: the members need the position-controller type first) and `gcPoseSetCompositePositionSource` (its `value` is a position controller from `sfl_card.c` but a `GcPoseController*` from `sfl_camera.c`, and `GcPosePositionVectorData.values[]` is `GcPoseController*`: the member type decides). **`opTitleForEachMeshVertex` (P2G) is not applied**: `y_stparts.c` passes its own callback struct (`YParticleArg` view of `OpTitleMeshArgs`) through the untyped `FUN_00269a10` prototype of `y_misc_callees.h`; renaming joins that prototype with the typed definition (a `proto_conflicts` site not on the baseline) and the void* unification is `untyped_decl`.
* **D1 `battle/cutin/` (`uttmx.c`, row 57)**: `lit_accept.py` rejects it (`link_report --explain`: a second reference at `0x5d6e00` from `H_Maestro...CutInPlayerTask`): kept as `D_005D6B50`. Row 97 (`fclDestroyMessage\n`) was accepted.
* **D3 fclCombine (rows 58-61)**: the review wanted the `fclCombine.c` statics made non-static and shared; that makes `fclCmbEffCmdMusicAndSkip` read a `.rodata` object of `fclCombine.o` instead of retail's `.data` array at `0x7bb740`, and `link_report` demotes it (9,396 -> 9,395 from C). Done instead: the four retail `.data` arrays are named where they are read (`rename_data.py`: `gFclFieldVisibleLog / Text / File / Format`), `fclCombine.c` keeps its own statics.
* **D3 fclMisc (rows 62-65)**: `tools/lit_pool.py` cannot plan a unity part (`fclMisc.c`): it reads the unit's functions from `build/verify.json` by the part's file name, while verify labels the rows with the unit file `fclFacility.c`. Driven with `unit_functions` patched in a script (plan = the tool's, checks = `lit_accept.A.accept`: verify, `link_report --explain`, literal / reloc audits): the four pool offsets `DAT_006a3e18 + 0xc8 / 0xe8 / 0x108 / 0x128` became their literals, then `gFclMiscSourceFile` and `gTraceLineFormat` (`gp0xffffaa08`) were named through ONE owner header `include/Event/Fcl/fclTrace.h` (name_audit's cross-unit extern gate: a named object declared in `fclMisc.c` and `nmCmdList.c` needs one). Rows 64 / 65 are the `gTraceLineFormat` pair, 62 / 63 `gFclMiscSourceFile`.
* **D4 (rows 67-69)**: the three `uGpffff80xx` doubles as float literals demote `effBlurFilterTickSlotsA / B` ("it refers to a static retail has no single address for"); two named statics with address comments do the same (the pooled pi). So the retail objects keep their `extern` and get the names: `gMdlEffectPiDoubleA` (`0x7cad00`), `gMdlEffectInvPiDouble` (`0x7cad08`), `gMdlEffectPiDoubleB` (`0x7cad10`) (`rename.py` data plan, `old` = the gp spelling). `link_report` back to 9,396 / 3 demoted.
* **F2 (`Model.unk_35c`)**: not applied. The union slot at `0x35c` is read as an `MdlAnimEntryTable*` by `mdlDestroy` (`mdlReleaseAnimEntryTable(mdl->unk_35c)`, a refcount table) and as an `MdlTrackTable*` everywhere else: using only the typed `trackTable` member needs `(MdlAnimEntryTable*)mdl->trackTable` on a call argument (a pointer cast on a call argument fails `plausibility_audit --argcast`).
* **L rows**: applied: 116-119, 120-122, 124-127 (+ the optional X02 for the sibling's first parameter only: `handle -> majorNo`, its second parameter keeps `id`), 129-133, 138-140, 148-167 (the blend locals `a0..a3` of `mdlEffect.c` in the six blocks + `btlEplStepColorFade`; the `b0..b3` partners are not rows and stay), 190-191, 193-211. `mdlEffect.c`'s `a0..a3` keep their `invPartR/G/B/A` names although some statements add the other partner to them (the reviewer's names). Not applied as the review said: 123, 128, 134-137, 141-144, 192. The three `BtlFormationDispatchWork` copies (`btlEffect.c`, `btlAIScript.c`, `btlAICommand.c`) got `first / second / third` members (the review's "follow as a field rename").
* **fields 212-214** (Battle `raw_0b5c / 0b62 / 0b64`): held (the `union2` gate finds a new `tag_unread` finding after them: N16); their comment row of the C group is therefore not applied either. Documented keeps (G02): 16 rows, no edit.
* **vendor data names (G03, 7 rows)**: wait-owner, no edit.
* `lit_inline.py` guard: the reviewer's wording ("refuse a placeholder whose object is larger than the string it starts with") needs an object size the registry does not have; implemented as: a text whose FIRST byte is a control character other than tab / newline / return is the header of a binary object (the BMD file starts `07 00 00 00`), never a string; test `BinaryObjectTests`.

## 4. Fix-ups the gates asked for (not in the review)

* `config/protos_lint_baseline.json`: `h_sfdply.c` 1 -> 0, `h_sndcom.c` 2 -> 3 (the moved initialiser's calls; `sceCalls.h` gives `func_0051db00` its prototype, so the shift is net 0).
* `tests/test_proto_conflicts.py::test_no_function_prototype_of_the_tree_is_dead`: the moved functions left dead declarations behind (`resrcManager.c` 2, `h_sfdply.c` 5): removed.
* `config/name_truth_baseline.txt`: `--prune-stale` (the three accepted findings that were renamed away); `config/proto_names_baseline.txt` / `config/proto_conflicts_baseline.txt` re-keyed by `rename.py`, the extern spellings of `frFontSlotLoadResource` (`ed_res.c`) and `MT_Scene_HasFieldModelFile` (`mt_evtMain.c`) now use the definitions' parameter names (757 -> 753 disagreements).
* `config/argcast_allowlist.txt`: re-keyed by `rename.py` (the `gp0xffffaa08` lines), nothing added.

## 5. Gates

Final tree = (`302883bc01`) merged (after 589 / 590 / 591), run on epyc `~/p3decomp/r5sa` (one container run at a time; the first attempt of the final gates was killed after a stale run kept writing the same logs), reference `merged592.a2.json` (copied to `build/base592.json`):

| gate | result |
| --- | --- |
| full `tools/verify.py` (14,049 rows; 8,245 first-party functions) vs `merged592.a2.json` | MATCH 8,238 / NONMATCHING 7; `cmp_r4.py`: **0 differences in any field**, 0 status differences, 0 COMPILE_ERROR |
| `reloc_audit --gate`, `name_audit --gate` (registry / ledger / tags; name_truth: no finding beyond the baseline, 6 on the debt list, was 9), `name_dupes --gate`, `return_audit --gate`, `defuse_check --gate` | rc 0 each |
| `ninja protos lint literals data reloc defuse protonames`, `proto_conflicts --gate --lint`, `proto_names lint --gate` | rc 0 (`proto_names`: 0 new disagreement, 753 -> 751 on the baseline) |
| `eol_check` (134 changed files), `plausibility_audit --gate` with `--callcast --unions --unions2 --puns --launder --pragmas --rwslots --argcast` | 0 wrong line endings, 0 findings |
| `provisional.py check` (1,138 names, 245 fields), `enum_sites.py --check` | 0 problems, ok |
| `readability.py --gate`, then `--update --write-docs` on the merged tree | rc 0; baseline lowered (15 totals): `fn_placeholder` 21 -> 1, `fn_addr_named` 18 -> 4, `data_placeholder` 47 -> 10, `data_ph_refs` 114 -> 43, `type_addr_named` 13 -> 0, `param_ph_def` 32 -> 13, `param_ph_proto` 90 -> 75, `local_ph_def` 64 -> 1, `field_unk_touched` 26 -> 16, `unit_findings` 5 -> 3, `prov_inferred_weak` 1 -> 0, `prov_known_wrong` 8 -> 7, `magic_site` 16,041 -> 16,038; risen only by converted unknowns: `fn_provisional` 959 -> 983, `data_provisional` 77 -> 98; `untyped_decl` 479 (unchanged) |
| `configure.py --force-split` + `ninja` | `loadable image sha1 9203646d9a...  OK`, `SLUS_216.21 sha1 3929cd7c02...  OK`; `link_report` 258 / 258 eligible, 0 not linked, **9,396 functions from C (unchanged), 3 demoted (unchanged: `uty_tmr.c`, `rwplcore.c` x2)**; `ninja data`: 367 tables compared with retail, 0 problems, dead-static / dead-extern / dead-function gates 0; `progress.py --check-dir progress --readme README.md` ok (99.79%, 8,238 of 8,245) |
| `pytest -q tests` | 1,547 passed, 4 skipped, 12 subtests |

Counts of the apply (from the diff of `config/name_sources.txt` / `config/name_reviewed.txt` against): **46 provisional rows of batch `r5s`** = 26 functions (frFont / 4 maestroBlob / H_SndCom / the bp stubs / the Y_StParts, itf, clnd, evt stubs / 8 gc_pose setters) + 20 data objects (the 16 of `data_prov.json` + the 4 `FUN_` / `PTR_DAT_` spellings); the rest are HIGH (`inferred`): the 16 rename.py runs (btlCamera / btlFormation x4 / btlTarget / `K_BuildRotatedXzQuad` + the five `effAfter*` / `pscModelSetAxisScale` / `PrimGetSerializedEntriesSize` / `evtCutinDeleteHaitiNpcs` / `K_CameraLookAtBasis` / `btlEffectPoolClearFlag200` / `bcmDestroyOwnedResourceThunk` / `opTitle..` not), the three `MT_Scene_*`, `gcPoseSetCompositeRotationSource`, the 3 + 6 + 2 data names (`sBtlRevivalMessageBmd`, the write-only words, `gFclFieldVisible*`, `gTraceLineFormat`, `gFclMiscSourceFile`, `gMdlEffectPiDouble*`); registry lines +106 inferred / +191 provisional, -29 inferred / -213 provisional / -1 p4-twin (rename.py replaces the line of a renamed name in place). 10 type renames and 6 dead typedefs, 10 fields to `unusedXXXX`, 4 ledger rows `right medium`.

## 6. Orpheus references (`git grep` of every old name in Orpheus `origin/main` `df67e2592`, excluding parked / p4 / third_party / decomp; <worktree>)

The Orpheus port still spells these OLD names (follow-up for the port, not part of this branch):

* `tools/p3/data/twinmap.tsv` (P3 name column): `btlCameraNoOp` (:1975), `btlFormationGetIndex` / `GetEntry` / `IsReady` / `HasEntry` (:2070 / 2071 / 2096 / 2097), `btlUnitResourceClearFlag` (:2114), `btlTargetVectorDistance` (:2568), `pscModelSetSpriteScale` (:5258), `K_ClumpLookAtBasis` (:8120), `LAB_0035a850` (:8572), `Vpad_BuildRotatedQuad` (:1020), `gcPose0024ff10` / `gcPose0024f410` (:5344 / 5346, now `gcPoseSampleRandomRotation` / `gcPoseSampleRandomPosition`), `gcPose0024fe20` (:1846, now `gcPoseSetRandomRotationMode`); `gcPose002503f0` (:3977) is held and keeps its name.
* `tools/mipsdiff/sigs.txt` (name column): `Vpad_BuildRotatedQuad` (:2135), `btlFormationGetIndex` (:2768), `btlFormationHasEntry` (:2788), `btlUnitResourceClearFlag` (:2801), `btlTargetVectorDistance` (:2853), `K_ClumpLookAtBasis` (:4805).
* `config/printf_formats.tsv`: `DAT_007bb740` / `DAT_007bb760` / `DAT_007bb790` (:4 / 5 / 6; now `gFclFieldVisibleLog / Text / Format`) and `gp0xffffaa08` (:18; now `gTraceLineFormat`).
* `overrides/003b3f90.c:23`: `DAT_006a2130` (now `sFrFontRasterPalettes`): an override C file that spells the decomp's name, it stops compiling against the new decomp until it is re-spelled.
* `config/port0_views.tsv:7` `bpRoot001feea0` (r5-uapply's rename, already recorded in its notes); `config/port_symbols_manual.txt:56-58` (`func_0010cac0`, now `H_SndCom_InitBankSlots`, in comments and in the `sSfdDecodeSlots` row); prose: `docs/p3/M3-REPORT.md:414` (`sflPsel00260940`), `docs/p3/bug-classes.md:511` (`func_0010cac0`), `docs/porting.md:97` and `tools/gen_port.py:2480` (`btlFormationHasEntry`), `tools/p3/audit_nofmt.py:83` (a comment listing the `uGpffff...` spellings).
* No hit for the other names (the effAfter five, the `frFontSlotLoadResource` / `MT_Scene_*` / `maestroBlob*` / `bp*` / `itf*` / `Y_StParts_*` / `clnd*` names, the types, `H_NoopOneArg`, ...).

## 7. Merge notes

* Shared files: `config/name_reviewed.txt` / `name_sources.txt` (appended at the tail: a later batch keeps both blocks), `config/protos_lint_baseline.json`, `config/readability_baseline.json` / `docs/readability.md` (re-run `readability.py --update --write-docs` after the merge), `config/enum_rules.txt` (`btlFormationUpdatePacket` in one `func:` rule), `include/Event/Fcl/fclTrace.h` (new), `docs/naming.md` (two paragraphs).
* The moves P1A-P1D change which file defines the four function groups: a batch that has the old `frTagTable.c` tail / `resrcManager.c` tail / `br_item.c` / `h_sfdply.c` open must re-merge by function.
* `include/Battle/btlCameraTwinTypes.h` lost the four `P4*` structs, `fclFacility.c` the `DAT_006af9c0_abs_t` typedef (nothing used them).

## 8. Commits (`git log --no-merges a2f805bf98..`, this batch only)

| commit | subject |
| --- | --- |
| `f87bb4e838` | R5-S P1A: move the frFontSlotLoad wrapper to the head of _frFont.c; func_003af770 -> frFontSlotLoadResource (provisional) |
| `89be94ad33` | R5-S P1B: move the three MT_Scene_* functions from resrcManager.c to the head of mt_scene.c; FUN_003b55b0/55d0/5620 -> MT_Scene_GetEaseCurve/SetEaseCurve/HasFieldModel... |
| `1cfeb756a0` | R5-S P1C: move sflPselOverlayInit from br_item.c to the head of sfl_psel2.c; the four sflPsel0026xxxx helpers -> maestroBlobGetEntry* (provisional) |
| `15c9d36d52` | R5-S P1D: move func_0010cac0 (with its glue statics) from h_sfdply.c to the head of h_sndcom.c; -> H_SndCom_InitBankSlots (provisional) |
| `23f0c37dc1` | R5-S P2E: gc_pose setters take the untyped controller pointer (void*), 2 Sample* functions made global; gcPose00* -> gcPoseSet*/Sample* (provisional), gcPoseSetRotatio... |
| `57809a2739` | R5-S P2G: opTitle callback parameter void* (y_misc_callees.h declaration removed); opTitle00269a10 -> opTitleForEachMeshVertex |
| `a39bcd9e00` | R5-S R15: bpResSetIntroMode -> bpResSetUnused006c, func_0021bb50 -> bpResReturn0 (provisional; r5-uapply's intro-mode name replaced by the neutral one) |
| `817945e82e` | R5-S P2F: bpRootIsStartBlocked -> bpRootReturn0 (provisional; bpRoot001feea0 was already named bpRootStartPanelDamageFlash by r5-uapply: row 34 stale, not applied) |
| `aa640410f2` | R5-S R01: src/Battle/btlCamera.c: 1 spellings -> 1 names; 3 occurrences in 1 files |
| `a3b2fcd62f` | R5-S R02: src/Battle/btlFormation.c: 4 spellings -> 4 names; 13 occurrences in 2 files |
| `8e0053bfd5` | R5-S R03: src/Battle/btlTarget.c: 1 spellings -> 1 names; 10 occurrences in 3 files |
| `207d55ce38` | R5-S R05: src/Kosaka/k_vpad.c: 7 spellings -> 7 names; 46 occurrences in 8 files |
| `d7ca3a7d0c` | R5-S R07: src/Main/Social/gc_model.c: 1 spellings -> 1 names; 13 occurrences in 8 files |
| `806c481892` | R5-S R10: src/Graphics/primitive.c: 2 spellings -> 2 names; 8 occurrences in 4 files |
| `cae289192b` | R5-S R14: src/Battle/btlEfficacy.c: 1 spellings -> 1 names; 1 occurrences in 1 files |
| `8a14158465` | R5-S R17: src/Event/mt_evtMain.c: 1 spellings -> 1 names; 3 occurrences in 2 files |
| `9cb56e2bb6` | R5-S R18: src/Event/mt_evtCutin.c: 1 spellings -> 1 names; 4 occurrences in 3 files |
| `f1264ae467` | R5-S R19: src/Yajima/y_stparts.c: 2 spellings -> 2 names; 9 occurrences in 4 files |
| `a104872092` | R5-S R20: src/datCalendar.c: 1 spellings -> 1 names; 6 occurrences in 5 files |
| `f83ffb4dda` | R5-S R21: src/itfMesManager.c: 1 spellings -> 1 names; 3 occurrences in 2 files |
| `12bbc89584` | R5-S R22: src/itfPanel.c: 1 spellings -> 1 names; 3 occurrences in 1 files |
| `1872504ba9` | R5-S R23: src/Kosaka/Field/k_sceneDraw.c: 1 spellings -> 1 names; 10 occurrences in 4 files |
| `73bf3ba785` | R5-S R24: src/Battle/btlEffect.c: 1 spellings -> 1 names; 3 occurrences in 3 files |
| `1d998ead7f` | R5-S R25: src/Main/Battle/Cmd/bcm_main.c: 1 spellings -> 1 names; 9 occurrences in 2 files |
| `1a6503be8f` | R5-S D2: data: sBtlRevivalMessageBmd (BMD message file, not a literal), gFrFontUnusedColumnWidth, gYSmapStairsUnusedFlag (rename_data.py) |
| `6072a6127f` | R5-S D2: data: gItfMesTag16UnusedArg0/1 (the two gp0x-spelled write-only words, rename.py data plan) |
| `e5b1f8869a` | R5-S D5: data: 16 provisional objects (rename_data.py) |
| `59757628a5` | R5-S D5: data: sItfPnlTintScaleDark / sItfPnlTintScaleBright (itfMesFrame.h; rename.py data plan) |
| `f09ccb7468` | R5-S D5: data: sFclShopTradeOfferConfig (rename.py data plan) |
| `e32c2a8b09` | R5-S D5: data: gComuLinkPairNames (rename.py data plan) |
| `79bb08b69d` | R5-S D6: dead extern DAT_007ce308 of sfl_card.c removed |
| `9d10bf45ce` | R5-S F1: fields: 10 unusedXXXX conversions (rename_fields.py) |
| `f1efd167bb` | R5-S T1: types: BtlUnitPacket0028xxxx -> BtlUnitPacket<Role> (7), BtlFormationPacket002b8d60/8f40 -> BtlFormationResetWork / BtlFormationPacketUnk04Work, EvtPayload003... |
| `d0f2465cdf` | R5-S T2: dead types deleted: P4Vec4_001EC2B0 / P4Vec4Holder_001EC2B0 / P4CameraFrame / P4CameraBlend, DAT_006af9c0_abs_t |
| `e4015b3f6b` | R5-S C: tools/lit_inline.py: a text whose first byte is a control character is the header of a binary object, never a string (DAT_006935c0, the BMD message file) |
| `5fc5df8776` | R5-S L01: params / locals: btlCamera BtlCamera* retype; btlFormationDispatchPacketNew first/second/third (+ the work members) |
| `e145656784` | R5-S L02+L13: params / locals: btlVoice: CreateRequestPacket selectorArg0/1, PerEfect0 cutInVoice, PerEfect2 first/second/thirdCharId; btlBossStart1A0/1A1 firstSelecte... |
| `c70763c660` | R5-S L03: params / locals: mtMiscAdxBgmMode3Noop / mtMiscAdxBgmMode1ReturnZero: majorNo |
| `e8a37f1ae2` | R5-S L04: params / locals: H_NoopOneArg: unused |
| `423ead942a` | R5-S L05: params / locals: gsBuildTextureUploadFixedStride: the seven forwarded parameters named after gsBuildTextureUploadPacket |
| `1a583ff26f` | R5-S L06: params / locals: K_Field_CreateRootTask: fieldVariant |
| `bd111ee64b` | R5-S L07: params / locals: brpRootSetupPersonaDisplay: statusTask / personaId |
| `9bf973bad0` | R5-S L09: params / locals: Y_StParts_CreateSmapSymbolDirpTask: depth |
| `45cc734b96` | R5-S L10: params / locals: comuDataGetNextMeetingDayString: month / day |
| `e43d3d318c` | R5-S L12: params / locals: btlUpdateTableReloadTask: allLoaded |
| `d0bf3bf743` | R5-S L14: params / locals: evtCutinPlayKomaCommand: x / y / packA..D |
| `a57f09c230` | R5-S L15: params / locals: effAfterQueueSectionOffsets: alpha0 / alpha1 |
| `714e758e4d` | R5-S L16: params / locals: mdlEffect.c: the a0..a3 blend locals -> invPartR/G/B/A (six blocks + btlEplStepColorFade) |
| `da08f96f39` | R5-S L17: params / locals: kwlnResetGameDataForNewCycle: carriedFlagId0 / carriedFlagId1 |
| `38b56000ba` | R5-S L19: params / locals: K_FldFilter_Main: red/green/blue/alpha0..3 |
| `f7dc0d3ceb` | R5-S L20: params / locals: K_Scene_InitCharLight / InitNpcLight: secondDirMat |
| `98d7300d38` | R5-S L21: params / locals: K_Cmd_START_RUMBLE duration/intensity/onFrames/offFrames; K_Cmd_CREATE_NPC_SYNC shadowParam |
| `cd99d6a2f7` | R5-S L22: params / locals: opTitleForEachMeshVertex: column / row / stripColumn / vertexIndex |
| `a0acb56d64` | R5-S L23: params / locals: comuTimerStepAsaSchoolScene / comuTimerStepClass: variantId / subVariantId |
| `5527d3386c` | R5-S G01/G04: ledger rows right medium (btlVoiceUpdatePerEfect2Packet, btlActionFindByCharIdAndStatus, btlAICommandAnySideUnitMatches, effMiscMatrixToQuatVU); docs/nam... |
| `4eb5eddd8a` | R5-S C: comments: evtCutinDeleteHaitiNpcs (haiti = placement), K_BuildRotatedXzQuad (XZ plane, the P4 spelling is a hint), DAT_007caf08 (the u32 view of gColorByteToUn... |
| `7889585607` | R5-S D1: data: fclDestroyMessage trace text inlined (nmCmdList.c, DAT_006a3e30; tools/lit_accept.py: verify, link_report --explain, literal_audit, reloc_audit). uttmx.... |
| `f5a982cd28` | R5-S D3: data: gFclFieldVisibleLog / Text / File / Format name the four retail .data objects at 0x7bb740..0x7bb790 (rename_data.py; sharing them with fclCombine.c's st... |
| `7499ebb37b` | R5-S D3: data: gTraceLineFormat names the [%s:%d] trace format object at 0x7cd6f8 (gp0xffffaa08; one owner header include/Event/Fcl/fclTrace.h for fclMisc.c and nmCmdL... |
| `c399bafc29` | R5-S D4: data: gMdlEffectPiDoubleA / gMdlEffectInvPiDouble / gMdlEffectPiDoubleB name the three retail doubles at 0x7cad00..0x7cad10 (rename.py data plan; inlining the... |
| `1cf7e40032` | Revert R5-S P2E (prototype unification of the gc_pose setters with void* parameters): untyped_decl +22 in Main/Battle/Cmd breaks the readability ratchet; the names are... |
| `e5ba2f2c21` | R5-S fix-ups: opTitleForEachMeshVertex keeps its typed parameter (y_misc_callees.h keeps its untyped declaration, as before the rename), dead declarations of the moved... |
| `3d127c70f6` | R5-S P2E: the two typed gc_pose.h declarations of gcPose0024fd10 / gcPose0024f2c0 leave the header (the callers' own void* externs name the same functions after the re... |
| `16fd0d72a8` | R5-S P2E: gcPose0024f210..gcPose002503f0 -> gcPoseSet*/Sample* (provisional), gcPoseSetRotationVectorElement -> gcPoseSetCompositeRotationSource; rename only, no proto... |
| `399fd71a9f` | Revert the rename-only P2E (gcPose00* -> gcPoseSet*): five of the twelve names (SetRandomPositionScale, SetTranslationPositionMode, SetCompositePositionSource, SetComp... |
| `bd5cf9f636` | R5-S P2E: seven gcPose00* names (SetRandomPositionParams, SampleRandomPosition, SetFixedPositionMode, SetRandomPositionMode, SetCompositePositionMode, SetCompositeRota... |
| `23c203dcab` | Revert R5-S P2G (opTitle00269a10 -> opTitleForEachMeshVertex): the rename joins the typed definition with y_stparts.c's untyped FUN_00269a10 prototype (its callback is... |
| `a23f0207ee` | R5-S P1D: h_sndcom.c includes sceCalls.h (the prototype of func_0051db00 that the moved initialiser calls) |
| `cbe0ebc88f` | R5-S P1D: protos_lint_baseline: the moved initialiser's unprototyped calls follow it (h_sfdply.c 1 -> 0, h_sndcom.c 2 -> 3) |
| `481660bf7c` | R5-S P1C: the moved sflPselOverlayInit names its bpTexGetDepth slot (SFL_PSEL_FADE_QUAD_DEPTH_SLOT): the magic site would otherwise move from Main/Battle/Result to Mai... |
| `b1f9495cc1` | Revert the seven-name P2E rename: five of them (SetRandomPositionParams, SetFixedPositionMode, SetRandomPositionMode, SetCompositePositionMode, SetCompositeRotationMod... |
| `fb84bb1793` | R5-S: the extern prototypes of frFontSlotLoadResource (ed_res.c) and MT_Scene_HasFieldModelFile (mt_evtMain.c) use the definitions' parameter names |
| `2fa83bc04a` | R5-S: baselines moved by hand / pruned: name_truth (3 stale lines of the renamed findings), proto_names (the two re-keyed extern spellings agree now), proto_conflicts ... |
| `8d5b329304` | R5-S D3: data: the four offset uses of the fclMisc.c literal pool (DAT_006a3e18 + 0xc8..0x128) become their literals (tools/lit_pool.py plan, tools/lit_accept.py check... |
| `94f1213c71` | R5-S D3: data: gFclMiscSourceFile names the fclMisc.c file literal object at 0x6a3e18 (fclMisc.c, nmCmdList.c; the owner header fclTrace.h; rename.py data plan) |
| `edc253e46f` | R5-S: batch notes (draft) |
| `fe472f0aa8` | R5-S P2E: prototype unification of the card-scene pose setters with real types (no void*, no casts): the position setters take GcPosePositionController* (the 0x64-byte... |
| `9d4c73aaee` | R5-S P2E: eight gc_pose setters named (gcPoseSetRandomPositionParams / Scale / Mode, SetCompositePositionMode, SetTranslationPositionMode, SetCompositeRotationMode, Se... |
| `d1d02d364f` | R5-S P2E: argcast_allowlist: the two sfl_camera.c casts of the position setters are gone (the setters take GcPosePositionController*) |
| `3078e584b2` | R5-S P2E: gcPose0024f410 / gcPose0024ff10 -> gcPoseSampleRandomPosition / gcPoseSampleRandomRotation (provisional, rename only; re-applied after the sync that dropped ... |
| `22c8c1a7c1` | R5-S: two registry reasons follow the renamed names (btlFormationIsDurationElapsed, sKwlnSecondaryDirectionalLightColor) |
| `7a9ba73f39` | Revert the sampler rename (gcPoseSampleRandomPosition / Rotation): a static function with an extern user in another unit does not link under its new name; re-applied f... |
| `7669126bd2` | R5-S P2E: gcPose0024ff10 (the rotation sampler) is global and declared in gc_pose.h (sfl_card.c's void* extern goes); the position sampler gcPose0024f410 stays static ... |
| `2526d55b4d` | R5-S P2E: gcPose0024ff10 -> gcPoseSampleRandomRotation (provisional, rename.py) |
| `a508814576` | R5-S: readability baseline and docs lowered on the merged tree (readability.py --update --write-docs: fn_placeholder 21 -> 1, fn_addr_named 18 -> 4, data_placeholder 4... |

## 9. Merge of (`p3fes-complete` `00bb3aec7f`, 12/11 evening; contributors r5smerge)

* `git merge p3fes-complete` into a work branch (merge commit `56f65c5628`): 27 commits of the gate side, conflicts only in `config/readability_baseline.json` and `docs/readability.md` (both taken from's side; `config/readability_identities.txt` and the tools of 593 came in without a conflict). `docs/readability.md` was regenerated on the merged tree.
* **`readability.py --update` refused on the merged tree** (6 per-object credits of, `tools/magic_owner.py object_credits`; no hand edit of the baseline was made). Causes, all in the identity bookkeeping, none in the code:
  * `data_provisional data:007cd8dc` (`gFclShopStageRowCount`, was `uGpffffabec`) and `data:007cd8e4` (`gFclShopSlotRowCount`, was `uGpffffabf4`): the baseline held the old objects as `data_placeholder data:name:uGpffffabec` / `data:name:uGpffffabf4` (a gp spelling has no address: identity keyed by name); the renamed objects are keyed by address.
  * `field_provisional field:EvtControlCameraCommitPayload+0x4` / `+0x8`: my T1 renamed the struct `EvtPayload00367190`; the baseline keyed the two provisional fields by struct name.
  * `data_provisional data:007cd8d8` (`gFclShopStageRows`, was `pbGpffffabe8`) and `data:007cd8e0` (`gFclShopSlotRows`, was `psGpffffabf0`): **never counted as placeholders** at the baseline: the census `PLACEHOLDER` rule knew `iGp|uGp|fGp|sGp` only.
* Fixed in four labelled commits (project ruling 12/11), no force:
  1. **RENAME MIGRATION** (`c5c42e10d0`): `readability.py --rekey OLD=NEW` now also renames tracked `fn:` / `data:` / `field:` identities (repeatable; refuses a merge of two objects, a changed site count, an unknown identity; prints its proof; `tests/test_magic_owner.py RenameMigrationTests`), and the gate's credit failure says "a rename of X? `--rekey`". The four baseline identity rows rekeyed: `field:EvtPayload00367190+0x4/+0x8 -> field:EvtControlCameraCommitPayload+0x4/+0x8`, `data:name:uGpffffabec -> data:007cd8dc`, `data:name:uGpffffabf4 -> data:007cd8e4`. Proof: 2,638 rows before and after, the multiset of (category, owner, count) unchanged, the baseline JSON untouched.
  2. **CENSUS CORRECTION** (`4097b1e9ac`, a measurement fix, the same class as the owner-map migration of; not new debt): `PLACEHOLDER` (`tools/readability.py`, kept in step in `tools/name_audit.py`) takes `[a-z]{1,3}Gp<hex>`; the gp prefixes the tree uses: `iGp uGp fGp sGp` (counted), `pbGp psGp` (first-party, newly counted), `puGp pcGp piGp bGp lGp cGp` (vendor `src/rw` and comments only: outside the goal's scope, they move the vendor appendix of the docs, nothing ratcheted). `readability.py --migrate-census` recounts a tree under the rule (`PLACEHOLDER_GATE593`) and the new one, refuses unless only placeholder-rule categories move, lists the newly counted objects and writes `committed + (new - old)`; run on's tree (`00bb3aec7f`): the tool's own census equals the reconstruction (rows, totals, identities, sites), moves `data_placeholder` +2 (47 -> 49), `data_ph_refs` +2 (114 -> 116), `data_named` -2 (informational); the two objects: `pbGpffffabe8` (`fclShop.c:46`) and `psGpffffabf0` (`fclShopMisc.c:203`), unit `src/Event/Fcl/fclFacility.c`; baseline slack before: none; the tree under the corrected baseline: `--gate` rc 0.
  3. **RENAME MIGRATION** of those two objects (`736c441b12`): `data:name:pbGpffffabe8 -> data:007cd8d8`, `data:name:psGpffffabf0 -> data:007cd8e0` (the renamed pointers are keyed by address).
  4. **READABILITY UPDATE**: `readability.py --update --write-docs` on the merged tree passes (15 totals lowered: the list of section 5, with `data_placeholder` 49 -> 10 and `data_ph_refs` 116 -> 43 now that the two pointers are counted), docs regenerated once more so that the baseline column shows the new baseline; `readability.py --gate` rc 0.

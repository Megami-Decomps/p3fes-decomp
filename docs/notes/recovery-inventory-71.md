# Recovery inventory 71: r2-engui apply: the reviewed engine / UI names, fields, data, types and comments

from `p3fes-complete` `aed118bad3` =, then `p3fes-complete` `fecb869d6e` = and `c804469281` = (r2-btla with the btlFormation typing, r2-field, r2-calgd, r2-fcl) merged in, status reference the baseline report).
Inputs: <worktree> (725 rows, commit-ordered groups) + <worktree> (the review: reasons, corrections) + `r2-engui-comments.tsv` (comment texts).
Batch id `r2engui` (ledger rows of provisional names), reviewer batch `r2rev-engui` (ledger rows `right ...`). Nothing is merged or published.

## Result by group

| group | rows | applied | commit | notes |
| --- | ---: | ---: | --- | --- |
| E01 | 3 | 3 | `cb03e8e94f` | `func_001e7ce0` / `func_001e7de0` / `Vpad_GetSegmentLength` moved from `k_vpad.c` into `eff_after.c` (before `effAfterSectionFraction`), named `effAfterCreatePathWork` / `effAfterDestroyPathWork` (provisional) / `effAfterGetSegmentLength` (high); the `argcast_allowlist` line `001e7e30` is re-keyed to `eff_after.c`; the unused `FIELD_RUNTIME_PRIMARY_ALLOCATOR` define of `k_vpad.c` is gone |
| H01 | 7 | 7 | `97b0f51103` | `h_campRequestMenuTransition` -> `h_campRequestPcKaniTransition` + `h_campRequestPersonaKaniTransition` and the five `h_campFrStatus*` names in one commit |
| H08 | 3 | 3 | `64705edc0d` | `h_camp_get*LevelString` -> `h_campGet*LevelString` (registry class `inferred`, the `unit witnessed: assert h_camp.c` note kept, ledger `right medium`) |
| H02 | 19 | 19 | `70412f0329` | Tlp*, Geometry*, Track*, primitive default callbacks and dispatchers...; the stale `'Tlp' vocabulary is P4's` comment of `mdlEffectIds.h` now names the P4 `effTLP.c` literal |
| H04 | 3 | 3 | `ea53d4e279` | `mdlCueOwnerRequestFile`, `mdlMatAnimChannel2BeginStub` / `ApplyNoop` |
| H05 | 50 | 50 | `03eddb6b26` | `H_Maestro_*`, `H_CutIn*`, `H_PerEfect*`, `uttmx*`, `h_perefect2*`, `h_permixefc*` |
| H06 | 7 | 7 | `322ef8e95d` | incl. `opMenuStartEntrance` (the `op_menu.c:49` OPMENU_ENTRANCE comment follows) and `H_Cdvd_HddFileIsEof` |
| H03 | 5 | 5 | `7e4b3c4476` | `mdlEffectBuildFromResource`, `mdlEffectDestroyWithNodes`, `mdlEffectCloneWithNodes`, `mdlEffectSetChildPositions`, `mdlEffectSetChildRotations` (after the merge, with `0x3252a0`; below) |
| P01 | 27 | 27 | `224f35c5d4` | PROVISIONAL (plan entries with `"source": "provisional"`: registry line, ledger row `provisional medium r2engui`, `// Provisional name:` tag) |
| P02 | 76 | 76 | `ce2189bb71` + `7e4b3c4476` | `FUN_003252a0` -> `mdlEffectCommitTreeFrame` applied with H03 (below) |
| P03 | 36 | 36 | `f0dc1bb9fb` | |
| P04 | 58 | 57 | `3922acc080` | `func_003af770` -> `frFontSlotLoadData` not applied (below) |
| P05 | 13 | 13 | `e83625d238` | + the `h_permixefcGetBtlEscEfectEndFrame` prototype (below) |
| P06 | 19 | 18 | `14bb99ddae` | `brpSeq00273c70` -> `brpSeqStartBirthPrompt` was applied and reverted again (readability ratchet, below) |
| P07 | 14 | 12 | `fb5e369424` | `func_0010cac0` -> `H_SndCom_InitBankSlots` not applied (below); `LAB_0035a850` -> `PrimEntryTableBytes` applied and reverted again (readability ratchet, below) |
| F01 | 2 | 2 | `62909fcf39` | `HMaestro.unk_120` -> `holdAtEnd`, `unk_124` -> `rewindAtEnd` |
| F02 | 4 | 4 | `237126df8e` | `MaestroStreamWork.complete` -> `holdReached`, `stopAtFrame` -> `holdReleased` (the old name said the opposite), `MaestroPartWork.unk_6c` / `MaestroBlobTaskWork.unk_0c` -> `endRequested`; declaration comments say what the field holds |
| D01 | 10 | 9 | `f2877a2b21` | below |
| D02 | 18 | 17 | `b75954f155` + registry `5fb2c62ad3` | below |
| D04 | 10 | 5 | `bc77aab72b` | below |
| T01 | 77 | 46 | `2e8a9235fb` | below (table); row 59 not applicable (below) |
| T02 | 3 | 0 | owner r2-btla | listed for the dependency order only |
| L01 | 120 | 116 | `d6e619fd70` | `config/name_reviewed.txt`: 24 `right high`, 92 `right medium` (batch `r2rev-engui`); the 4 `partly medium` rows (h_campDrawRootMenuEntries, ...Alternate, ...Closing, ...FadeOut) are not entered: `prov_known_wrong` would rise 11 -> 14 and the ratchet refuses (the verdict is in this note) |
| C01 | 141 | 141 | `d254a2d33c` | 140 accepted + the corrected `h_permixefcStepTransition` text; 5 functions already had a measurement note above them: the doc comment goes above the note |
| merge 2 | | | `f22cdceea0` | `p3fes-complete` `c804469281`: 23 conflicted files. Config lists (`name_sources`, `name_reviewed`, `symbols_recovered`, the allowlists) merged as sets (their added lines, my added lines, lines either side removed), `readability_baseline.json` / `docs/readability.md` taken from theirs and regenerated; 14 source files token-merged as before; `mdlEffect.c` 4 hunks by hand (r2-btla typed `mdlEffectCopyRecord` param 0 and `mdlEffectResolveChildOrientation` param 1 the same way as T01 rows 60 / 61: theirs taken). 4 placeholder spellings of renamed addresses that the merged batches introduced were respelled (`FUN_00325500`, `FUN_0034fcf0`, `func_00109f60`) and three registry reasons; two stale config lines removed. Verify of the merge commit: 14,049 rows, 0 differences vs `merged576.json` |
| merge 1 | | | `fbeee1dcc0` | `p3fes-complete` `fecb869d6e` (, enums-7): 28 conflict hunks in 9 files, every one "enum constant of theirs, rename of mine on the same line"; resolved by token merge (theirs' text, my identifier spellings), 0 old spellings left |

Applied: 240 PROVISIONAL function names (ledger `provisional medium r2engui`), 90 HIGH function names (ledger `right high r2rev-engui`; 83 from placeholders, 7 from other names: `Vpad_GetSegmentLength`, `h_campRequestMenuTransition`, the three `h_camp_get*LevelString`, `kwln00197fb0`, `opMenu0026dc70`), 22 data objects, 6 struct fields (+ 2 member replacements and 2 deleted alias declarations), 46 retypes, 141 comments, 116 ledger rows. Readability baseline after this batch ( merge, `--update`): `fn_placeholder` 377, `fn_provisional` 766 (240 of them this batch's), `fn_addr_named` 140, `fn_nocomment` 234, `data_placeholder` 198, `fn_ph_refs` 2,670, `untyped_decl` 491, `prov_upstream_unreviewed` 842, `prov_known_wrong` 9 (at the baseline: 1,919 / 0 / 265 / 564 / 331 / 7,515 / 617 / 1,065 / 11).

Commits after the merge (`fbeee1dcc0`): `22e1477949` (D04 follow-up: `proto_conflicts_baseline` loses `K_Clump_MatUsrDataGetInt`), `eb66afb974` (T01 follow-up: two `argcast_allowlist` lines re-keyed), `8a4bae9ccb` (the four `partly` ledger rows and the two provisional ledger rows go), `8c6a718bf0` + `fbfb6d5c50` (`PrimEntryTableBytes` back to `LAB_0035a850`; the first is a temporary ledger row the rename tool needed), `edf3b94176` (`brpSeqStartBirthPrompt` back to `brpSeq00273c70`), `c33fee57f2` (the hand-carried area baseline value), `02c5f6f3bb` (readability `--update` + `docs/readability.md`).

## Not applied / differences from the list (every one measured)

1. **P04 `frFontSlotLoadData` (0x3af770)**: `name_truth` finds `outlier 003af770 frFontSlotLoadData: name claims frfont (_frFont.c) but is one of 1 such name(s) in frTagTable.c`; a new finding fails the gate. Left `func_003af770`. Needs the unit layout looked at (the function sits in `frTagTable.c`) or another name.
2. **P07 `H_SndCom_InitBankSlots` (0x10cac0)**: same, `outlier ... hsndcom name in h_sfdply.c`. Left `func_0010cac0`.
3. **P02 `mdlEffectCommitTreeFrame` (0x3252a0)**: was deferred (`btlFormation.c` declared `void mdlEffectCommitTreeFrame(u32 effect)`: 56 `COMPILE_ERROR`s once joined); applied with H03 after r2-btla's typing landed. `FUN_00325500` -> `mdlEffectFlushTreeFrame` (P02) compiles: btlFormation.c keeps its old-style `extern void mdlEffectFlushTreeFrame;`.
4. **P05 `h_permixefcGetBtlEscEfectEndFrame` (0x18f0a0)**: the joined spellings exposed `u32 f(void)` (game_support.h, h_permixefc.c) against `s32 f(KwlnTask*)` (btlVoice.c extern): 220 compile errors. One prototype now: `u32 h_permixefcGetBtlEscEfectEndFrame(KwlnTask* voiceMovie)` (the siblings take the movie task; retail's caller passes it, the callee ignores it), the btlVoice.c extern, the `defuse_allowlist` line and the `proto_conflicts_baseline` line go. btlVoice.c / h_permixefc.c stay MATCH.
5. **D01 `DAT_007caf08`**: the u32 spelling of `gColorByteToUnitScale` is read by `EFFECT_VU_UNPACK_BITS_V0*` through an integer-word `"r"` operand; folding it into the f32 declaration moves `0x34d3a0`, `0x34eae0`, `0x34f910` off MATCH (measured). The f32 spelling (`fGpffff8218`) is renamed, `DAT_007caf08` stays. The two spellings of `gEffectCustomLayerMatrixRequested` (u8 pointer / u32) fold into one `u32` declaration (MATCH kept). `DAT_009571c0` / `DAT_009571c4` are `gMdlHierarchyScale.unk_10` / `unk_14` (MATCH kept).
6. **D02 `gp0xffffaa08` -> `sTraceLineFormat`**: the object is declared in `fclMisc.c` (inside the `fclFacility.c` unity) and `nmCmdList.c`: `name_dupes` reports a named extern in two units with no owner header, and `config/extern_owner_allowlist.txt` may only shrink. Left as `gp0xffffaa08` (needs the owner header and the `(char*)&` casts of fclMisc.c / the allowlist lines retyped). `DAT_007cdf3c_sda`: the two unused alias declarations (`h_perefect2.c`, `h_sndcom.c`) are deleted as the row says.
7. **D01 / D02 registry**: the build resolves a named object through `config/symbols_recovered.txt`, not through its `DAT_` spelling: `lit_accept` said `no address for sImageFormatTmx`. `tools/rename.py` with an `old` entry does not write the registry line of a data object (`tools/rename_data.py` does, but always runs the local unit check): 17 `name = 0x...; // type:data` lines added by hand (commit `5fb2c62ad3`).
8. **D04**: applied: the three `CDV:*.cvm` literals (`tools/lit_accept.py`: all 3 accepted), `per3modelMatColor` in `mdlFile.c` (via the one prototype `K_Clump_MatUsrDataGetInt(const RpMaterial*, const char*)`: the old local `FUN_001a6400(u32, u8*)` declaration and the `(u32)` cast are gone), the dead `MDL_PATH_FORMAT` pool-base macro (`DAT_0069b210`). Not applied: `D_005D6B50` "battle/cutin/" (`lit_accept`: the unit's own literal would pool at 0x5d6e00, retail reads 0x5d6b50); the pi / 1-over-pi doubles `uGpffff8010` / `8018` / `8020` (inlined with the corrected bit patterns they MATCH, but `link_report` then demotes `effBlurFilterTickSlotsA` / `B` ("a static retail has no single address for"): the link plan changes, so reverted; the externs stay); `DAT_006a3e18` (read by two units, a pool base with offsets, not one reader as the row says).
9. **T01**: MATCH-gated: each row was applied alone on a scratch tree and verified (`tools/verify.py` on the touched units, the whole tree when a header changes; 3 epyc scratch checkouts in parallel), the 46 that keep every row identical were applied together (full verify: 0 differences). The prototypes of a retyped function follow, the casts of the retyped value that became identities are removed. The 31 others are not applied: table below. The verify report keeps only the first 400 characters of a compile error, so for most of them the cause is the unit's first message and was **not analysed further**.
10. **H03 / 0x3252a0 / T01 row 59**: see the section after the ratchet notes.
11. Registry reasons: the list's `inferred: X., evidence: Y` became `inferred: X; evidence: Y`; the reviewer-internal phrase "body + callers re-read, the proposal's second kind (string / table / task) checked against the tree" became "body and callers re-read by the reviewer"; reasons the review file cut with a trailing ` ..` are cut at the last complete clause; a provisional `why` loses its trailing full stop (it is followed by `; unsure:`). The `unsure:` / `missing:` parts and the tag text are the review's, unchanged (some quote a truncated description in parentheses, as the review wrote them).
12. HIGH names get the ledger row `<name> <addr> right high r2rev-engui` (the w6 convention); H08 `right medium`.

13. **Readability ratchet** (`python tools/readability.py --gate`, the first run on the merged tree failed on 5 counts; fixed in the commits after the merge):
    * `prov_known_wrong` 11 -> 14 (area Camp 1 -> 5): the four L01 `partly medium` ledger rows are not entered (above).
    * `fn_provisional` may only replace a *placeholder* (`FUN_` / `func_`): two provisional names replaced other names and were **reverted**: `LAB_0035a850` (it was an `inferred` name; `PrimEntryTableBytes` was a downgrade to provisional) and `brpSeq00273c70` (an upstream-map address-named name; `brpSeqStartBirthPrompt`). Both are back (`rename.py` with `old` entries, the provisional ledger rows and tags removed). The eight `mdl0031xxxx` / `mdlAnim0031xxxx` address-named functions of P03 and `thunk_FUN_003a6360` of P04 stay provisional: their areas (Graphics/Model, `(top)`) have enough converted placeholders for the cap.
    * **area Graphics/Effect `fn_provisional` 0 -> 2 by hand in `config/readability_baseline.json`**: `effAfterCreatePathWork` / `effAfterDestroyPathWork` are provisional names of two placeholders that E01 moved from `src/Kosaka/k_vpad.c` (area Kosaka, where the placeholders were counted: the area falls by 2) to `eff_after.c` (area Graphics/Effect); the area cap cannot see a move. This is the one baseline raise of the batch: it carries the two moved functions, it is not new debt. **Accepted (12/10)**; the landing order is 574 field, 575 calgd, then this batch as 576; H03 / `0x3252a0` / T01 row 59 become a small follow-up after r2-btla lands (recipe above).
    * then `readability.py --update --write-docs`: "baseline lowered (11 totals fell)", gate passes.

## H03, `mdlEffectCommitTreeFrame`, T01 row 59 (after the merge)

* **H03 + P02 `0x3252a0`** (commit `7e4b3c4476`): `btlFormation.c` lost its local declarations of the five functions (btla's typing left them typed `MdlEffectRoot*`) and of the two `func_00325c10` / `func_00325d60` views; `mdlEffect.h` is the one prototype set (`MdlEffectRoot* mdlEffectBuildFromResource(void*)`, `mdlEffectCloneWithNodes(const MdlEffectRoot*)`, `mdlEffectDestroyWithNodes(void*)`, `mdlEffectSetChildPositions(void*, f32*)`, `mdlEffectSetChildRotations(void*, const EffectVuVector*)`, `mdlEffectCommitTreeFrame(void*)`); the one adaptation is the position argument of `btlFormation.c`: `placement.batch` (same address, an `f32*`) instead of `&placement`. The rename joined the spellings without a compile error: **14,049 rows, 0 differences**. The `name_twins_allowlist` lines of the five addresses and the four `proto_conflicts_baseline` lines go.
  The typed first parameter of the dispatchers is not applied: `mdlEffect.c` still holds child handles as `u8*` / `u32` (`EffParticleInstance.children`, `quadHandles`, `list[]`), so `MdlEffectRoot*` parameters would need casts that the argcast gate refuses.
* **T01 row 59** (`mdlEffectSetChildScales` param 0 -> `MdlEffectRoot*`): **not applied**, for the same reason (its callers in `mdlEffect.c` pass `u8*` children: `*objects`, `*child`); it needs `EffParticleInstance.children` and the child handles typed first. btla's typing already folded the declaration into the header and made the call two-argument.

## T01 rows

| # | key (at) | retype | result |
| ---: | --- | --- | --- |
| 1 | `include/Graphics/Effect/effAfpackRenderTypes.h AfPack.timing` | `void *` -> `AfPackTiming` | NOT applied: compile errors in the unit (cause not analysed: the report keeps the first 400 characters) |
| 2 | `include/Graphics/Effect/effAfpackRenderTypes.h RuntimeRenderBinding.entries` | `void *` -> `RuntimeResetEntry` | NOT applied: compile errors in the unit (cause not analysed: the report keeps the first 400 characters) |
| 3 | `include/Graphics/Effect/eff_afterTypes.h RuntimeWork.selection` | `void *` -> `RuntimeSelectedPair` | NOT applied: compile errors in the unit (cause not analysed: the report keeps the first 400 characters) |
| 4 | `src/Camp/_h_camp_status.c:1686 h_campStatusRenderMode param 2` | `void *` -> `DatPersonaWork*` | applied |
| 5 | `src/Camp/_h_camp_status.c:1765 h_campStatusDrawStatLabels param 2` | `void *` -> `DatPersonaWork*` | applied |
| 6 | `src/Camp/_h_camp_status.c:4849 h_campStatusDrawPersonaCardNoValues param 2` | `void *` -> `CampStatPreview*` | applied |
| 7 | `src/Camp/_h_camp_status.c:611 h_campStatusDrawPersona param 3` | `void *` -> `DatPersonaWork*` | applied |
| 8 | `src/Camp/_h_camp_status.c:625 h_campStatusDrawPersonaLevel param 2` | `void *` -> `DatPersonaWork*` | applied |
| 9 | `src/Camp/_h_camp_status.c:652 h_campStatusDrawPersonaNameAndRing param 2` | `void *` -> `DatPersonaWork*` | applied |
| 10 | `src/Graphics/Effect/eff_after.c:222 effAfterSideAxis param 0` | `void *` -> `RuntimeSurfaceQueue*` | NOT applied: compile error, measured: eff_after.c hands the queue on as `RuntimeSurfaceWork*` (`data = queue`: illegal implicit conversion) |
| 11 | `src/Graphics/Effect/eff_after.c:2278 effAfterSideSegmentLength param 0` | `void *` -> `RuntimeSurfaceQueue*` | NOT applied: compile errors in the unit (cause not analysed: the report keeps the first 400 characters) |
| 12 | `src/Graphics/Effect/eff_after.c:2318 effAfterSectionTurnFactor param 0` | `void *` -> `RuntimeSurfaceQueue*` | NOT applied: compile errors in the unit (cause not analysed: the report keeps the first 400 characters) |
| 13 | `src/Graphics/Model/mdlEffect.c MdlEffectClumpOwner.clump` | `u32` -> `RpClump` | NOT applied: compile errors in the unit (cause not analysed: the report keeps the first 400 characters) |
| 14 | `src/Graphics/Model/mdlEffect.c:10352 FUN_00332470 created` | `void *` -> `MdlEffectEntryRef` | applied |
| 15 | `src/Graphics/Model/mdlEffect.c:10400 TrackCreateFromScriptWithResource instance` | `u32` -> `EffTrackInstance` | NOT applied: compile errors in the unit (cause not analysed: the report keeps the first 400 characters) |
| 16 | `src/Graphics/Model/mdlEffect.c:10542 FUN_00332990 created` | `void *` -> `MdlEffectEntryRef` | applied |
| 17 | `src/Graphics/Model/mdlEffect.c:13955 RingInstanceAdvanceAndUpdate address` | `int` -> `MdlCallbackState` | NOT applied: compile errors in the unit (cause not analysed: the report keeps the first 400 characters) |
| 18 | `src/Graphics/Model/mdlEffect.c:14003 FlashRotatingResetGeometry instance` | `int` -> `MdlEffectVectorInstance` | applied |
| 19 | `src/Graphics/Model/mdlEffect.c:15188 FlashDirectionalInitQuadUvs param 0` | `void *` -> `FlashDirectionalState*` | NOT applied: compile error, measured: the prototype comes before the typedef (`')' expected`: FlashDirectionalState is declared later in mdlEffect.c) |
| 20 | `src/Graphics/Model/mdlEffect.c:15297 FlashDirectionalCloneBlock object` | `int` -> `MdlEffectBillboardOwner` | applied |
| 21 | `src/Graphics/Model/mdlEffect.c:15636 FlashTexturedInitQuadUvs param 0` | `void *` -> `FlashTexturedDirectionalState*` | NOT applied: same as row 19 (FlashTexturedDirectionalState) |
| 22 | `src/Graphics/Model/mdlEffect.c:15719 FlashTexturedCloneBlock object` | `int` -> `MdlEffectFlashOwner` | applied |
| 23 | `src/Graphics/Model/mdlEffect.c:16055 FlashCenteredStripInitQuadUvs param 0` | `void *` -> `FlashCenteredStripState*` | NOT applied: same as row 19 (FlashCenteredStripState) |
| 24 | `src/Graphics/Model/mdlEffect.c:16138 FlashCenteredStripCloneBlock object` | `int` -> `MdlEffectFlashOwner` | applied |
| 25 | `src/Graphics/Model/mdlEffect.c:16870 FlashAgedBoxInitQuadUvs param 0` | `void *` -> `FlashAgedBoxState*` | NOT applied: same as row 19 (FlashAgedBoxState) |
| 26 | `src/Graphics/Model/mdlEffect.c:16953 FlashAgedBoxCloneBlock object` | `int` -> `MdlEffectFlashOwner` | applied |
| 27 | `src/Graphics/Model/mdlEffect.c:17328 FlashTexturedStripInitQuadUvs param 0` | `void *` -> `FlashCenteredStripState*` | NOT applied: same as row 19 (FlashCenteredStripState) |
| 28 | `src/Graphics/Model/mdlEffect.c:17465 FlashTexturedStripCloneBlock object` | `int` -> `MdlEffectFlashOwner` | applied |
| 29 | `src/Graphics/Model/mdlEffect.c:18316 FunnelWindResetEntries object` | `int` -> `MdlEffectMultipartOwner` | applied |
| 30 | `src/Graphics/Model/mdlEffect.c:18461 FunnelWindAllocFromParent object` | `int` -> `MdlEffectMultipartOwner` | applied |
| 31 | `src/Graphics/Model/mdlEffect.c:18816 FallingFunnelWindResetEntries object` | `int` -> `MdlEffectMultipartOwner` | applied |
| 32 | `src/Graphics/Model/mdlEffect.c:18969 FallingFunnelWindAllocFromParent object` | `int` -> `MdlEffectMultipartOwner` | applied |
| 33 | `src/Graphics/Model/mdlEffect.c:19329 SpiralWindResetEntries object` | `int` -> `MdlEffectMultipartOwner` | applied |
| 34 | `src/Graphics/Model/mdlEffect.c:19473 SpiralWindAllocFromParent object` | `int` -> `MdlEffectMultipartOwner` | applied |
| 35 | `src/Graphics/Model/mdlEffect.c:20005 mdlEffectDestroyInstance instance` | `void *` -> `MdlEffectSpriteInstance` | applied |
| 36 | `src/Graphics/Model/mdlEffect.c:20647 mdlEffectIncrementAndRender instance` | `int` -> `MdlEffectFlareInstance` | NOT applied: compile errors in the unit (cause not analysed: the report keeps the first 400 characters) |
| 37 | `src/Graphics/Model/mdlEffect.c:20757 mdlEffectCreateShakeRecord raw` | `u32` -> `MdlEffectCopyBlock` | NOT applied: compile errors in the unit (cause not analysed: the report keeps the first 400 characters) |
| 38 | `src/Graphics/Model/mdlEffect.c:21135 mdlEffectBuildDirectRectQuad param 0` | `void *` -> `RwRGBA*` | NOT applied: compile errors in the unit (cause not analysed: the report keeps the first 400 characters) |
| 39 | `src/Graphics/Model/mdlEffect.c:21534 effBlurFilterDrawRefPass object` | `int` -> `MdlEffectDrawOwnerC4` | applied |
| 40 | `src/Graphics/Model/mdlEffect.c:21664 effBlurFilterSubmitZeroTimerSlots object` | `int` -> `MdlEffectChainOwner` | applied |
| 41 | `src/Graphics/Model/mdlEffect.c:21968 effBlurFilterSubmitZeroTimerSlotsChecked object` | `int` -> `MdlEffectChainOwner` | applied |
| 42 | `src/Graphics/Model/mdlEffect.c:22117 effBlurFilterDrawPassB object` | `int` -> `MdlEffectDrawOwnerCC` | applied |
| 43 | `src/Graphics/Model/mdlEffect.c:22204 effBlurFilterCopiedDestroy object` | `void *` -> `BlurFilterNode` | applied |
| 44 | `src/Graphics/Model/mdlEffect.c:22265 effBlurFilterCopiedAdvance object` | `void *` -> `BlurFilterNode` | applied |
| 45 | `src/Graphics/Model/mdlEffect.c:22371 effBlurFilterDirectDestroy object` | `void *` -> `BlurFilterNode` | applied |
| 46 | `src/Graphics/Model/mdlEffect.c:22433 effBlurFilterDirectAdvance object` | `void *` -> `BlurFilterNode` | applied |
| 47 | `src/Graphics/Model/mdlEffect.c:22669 EffModelFree effect` | `void *` -> `MdlEffectInstance` | applied |
| 48 | `src/Graphics/Model/mdlEffect.c:22912 EffHelperClone source` | `void *` -> `EffHlpWork` | applied |
| 49 | `src/Graphics/Model/mdlEffect.c:24729 mdlEffectScreenSpriteRelease sprite` | `void *` -> `MdlEffectGlowWork` | applied |
| 50 | `src/Graphics/Model/mdlEffect.c:24772 mdlEffectScreenSpriteCopyResource destination` | `int` -> `MdlEffectGlowWork` | NOT applied: compile error, measured: the prototype comes before the typedef (`')' expected`, MdlEffectGlowWork) |
| 51 | `src/Graphics/Model/mdlEffect.c:24772 mdlEffectScreenSpriteCopyResource source` | `int` -> `MdlEffectGlowWork` | NOT applied: same as row 50 (the first message differs: the other parameter is still `int`) |
| 52 | `src/Graphics/Model/mdlEffect.c:25801 LineNovaCreateInstanceForRecord source` | `int` -> `MdlEffectKindSource20` | applied |
| 53 | `src/Graphics/Model/mdlEffect.c:25836 LineNovaInstanceAdvance instance` | `void *` -> `MdlEffectLineNovaInstance` | applied |
| 54 | `src/Graphics/Model/mdlEffect.c:27523 btlEplStepCameraFov object` | `int` -> `MdlEffectTimelineOwner` | applied |
| 55 | `src/Graphics/Model/mdlEffect.c:27838 mdlEffectQueueGeometryBlock param 0` | `void *` -> `EffGeometryBlock*` | NOT applied: compile errors in the unit (cause not analysed: the report keeps the first 400 characters) |
| 56 | `src/Graphics/Model/mdlEffect.c:2948 FUN_003244c0 param 1` | `void *` -> `MdlEffectVectorInstance*` | applied |
| 57 | `src/Graphics/Model/mdlEffect.c:3077 mdlEffectReleasePrimarySource instance` | `void *` -> `MdlEffectSource` | applied |
| 58 | `src/Graphics/Model/mdlEffect.c:3092 mdlEffectReleaseSecondarySource instance` | `void *` -> `MdlEffectSource` | applied |
| 59 | `src/Graphics/Model/mdlEffect.c:3918 mdlEffectSetChildScales param 0` | `void *` -> `MdlEffectRoot*` | NOT applied: the btlFormation typing landed, but mdlEffect.c passes `u8*` children (`*objects`, `*child`) to it: needs the child handles typed first (casts are refused by the argcast gate) |
| 60 | `src/Graphics/Model/mdlEffect.c:4061 mdlEffectCopyRecord param 0` | `void *` -> `MdlEffectNode*` | applied |
| 61 | `src/Graphics/Model/mdlEffect.c:4179 mdlEffectResolveChildOrientation param 1` | `void *` -> `EffectVuVector*` | applied |
| 62 | `src/Graphics/Model/mdlEffect.c:4622 ParticleResetEmitterTicks particle` | `int` -> `EffParticleInstance` | applied |
| 63 | `src/Graphics/Model/mdlEffect.c:5599 mdlEffectSetScaleAndNotify instance` | `int` -> `EffParticleInstance` | applied |
| 64 | `src/Graphics/Model/mdlEffect.c:5950 mdlEffectAnchorScreenScale camera` | `s32` -> `MdlEffectCamera` | NOT applied: compile errors in the unit (cause not analysed: the report keeps the first 400 characters) |
| 65 | `src/Graphics/Model/mdlFile.c:2792 mdlMatAnimReadChunk param 3` | `void *` -> `RpClump*` | applied |
| 66 | `src/Graphics/Model/mdlManager.c:1947 mdlComputeAttachMatrix entry` | `void *` -> `MdlMatrixEntry` | NOT applied: compile error, measured: mdlManager.c passes the entry to `FUN_004c2f30(destination, entry, ...)`, whose parameter is another type |
| 67 | `src/Main/OpEd/op_menu.c:75 opMenuColor param 0` | `void *` -> `BcmPanelSlot*` | applied |
| 68 | `src/dds3Process.c:7 dds3InitProcess param 6` | `void *` -> `ScrData*` | NOT applied: compile errors in the unit (cause not analysed: the report keeps the first 400 characters) |
| 69 | `src/fmGslCont.c:584 FUN_003b4eb0 param 1` | `void *` -> `ItfMesRgba*` | NOT applied: compile errors in the unit (cause not analysed: the report keeps the first 400 characters) |
| 70 | `src/fmGslCont.c:596 FUN_003b4ec0 param 0` | `void *` -> `ItfMesPoint*` | NOT applied: compile errors in the unit (cause not analysed: the report keeps the first 400 characters) |
| 71 | `src/fmGslCont.c:596 FUN_003b4ec0 param 1` | `void *` -> `ItfMesRgba*` | NOT applied: compile errors in the unit (cause not analysed: the report keeps the first 400 characters) |
| 72 | `src/frTagTable.c:450 itfMesCmdHideChoiceIf context` | `void *` -> `ItfMesCmdCtx` | applied |
| 73 | `src/h_cutin.c:1461 func_001124b0 node` | `void *` -> `MaestroBlobNode` | NOT applied: MISMATCH / compile errors in the h_camp.c unity (func_001124b0 retyped: 296 rows); cause not analysed |
| 74 | `src/h_cutin.c:1461 func_001124b0 param 0` | `void *` -> `MaestroBlobNode*` | NOT applied: same as row 73 (MISMATCH nd 2 measured) |
| 75 | `src/h_cutin.c:787 func_00111260 param 2` | `void *` -> `HCdvd*` | applied |
| 76 | `src/itfMesManager.c:2021 itfMesReleaseFrames handle` | `u32` -> `ItfMesFrameTask` | NOT applied: compile error, measured: itfMesManager.c `handle = (u32)box->frame[0]` (illegal implicit conversion int to pointer) |
| 77 | `src/uttmx.c:1036 func_00110650 param 0` | `void *` -> `MaestroResourceWork*` | NOT applied: compile errors in the unit (cause not analysed: the report keeps the first 400 characters) |

## Method and tools

* `build/_r2e/rg.py GROUP[,GROUP] [--skip ADDR] [--add FILE] [--commit MSG]`: builds one `tools/rename.py` plan from the TSV (file and current name found from the `// FUN_` marker; an `old` entry only when the TSV names a real current name, checked against the definition), runs rename.py's own steps in ONE pass over several files (`scan`, `rewrite`, provisional tags per defining file, `retarget_config`, `register`, ledger rows), then `name_audit --gate` (with the truth gate: `P3_RETAIL_ELF`), `name_dupes --gate`, `defuse_check --gate`, and commits. `grp.sh` pushes and runs the full `tools/verify.py` on epyc after every group, compared by address (status + normalized_diff) with `merged571.json`: **every group tip: 14049 / 14049, 0 differences** (the runs that failed are described above; each failed group was reset and redone).
* A first H05 run renamed every identifier `a0` of the tree: the marker parser of the inventory took `a0` from the comment `$a0` between a marker and its definition (`func_00111500`). The run was reset (never committed); `inv.py` strips comments now and `rg.py` aborts when a spelling is shorter than 8 characters or the mapping is three times the plan.
* `c01.py` (comments: wrapped at 118 columns above the provisional tag / marker), `t01.py` (retype engine) and the per-row scratch verification (`tw.sh`), `resolve.py` (token merge of the 28 conflict hunks of the merge).
* The scripts live in <worktree> (git-ignored) and are copied to <worktree>. E: was extremely slow (a 1 kB write took ~10 s, python hung on new `.pyc` writes): all hot work stayed on C: and epyc.

## Gates

Tree = a work branch `a51902b5d5` (code identical to the notes commits after it), merged with `p3fes-complete` `c804469281` (, `merged576.json` the status reference); epyc `~/p3decomp/r2e` (p3decomp-ci container, nice 19), 21:48-22:07 EST on the final tree (an earlier full run at the merge, 17:41-18:05 EST, passed the same gates). Load average on the host was 25-28 (other batches), hence the slow gates.

| gate | result |
| --- | --- |
| `verify.py` full | 14,049 rows, MATCH 8,238 / NONMATCHING 7 of 8,245 first-party, **0 differences vs `merged576.json` (status + normalized_diff, by address)**, 0 COMPILE_ERROR. Also 0 differences after every group commit against `merged571.json` (the table above) |
| `reloc_audit --gate` | rc 0, 0 functions with a wrong call target |
| `name_audit --gate` (registry / ledger / tag agreement, truth gate with the retail ELF) | rc 0: `provisional gate: 240 provisional name(s), registry line, ledger row and tag agree`; name truth: no finding beyond the baseline (15 on the debt list; the p4-* checks need the P4 checkout, absent on epyc: run locally without them too) |
| `name_dupes --gate`, `name_truth --gate`, `return_audit --gate`, `defuse_check --gate` | rc 0 (return_audit: 0 new; defuse: conflicts 0, stale 0) |
| `ninja protos lint literals data reloc defuse`, `proto_conflicts --gate --lint` | rc 0 (decomp_lint 572 files, 0 findings; data audit 367 tables, 0 problems) |
| `eol_check fecb869d6e` | 0 changed files with a wrong line ending (the range now includes the other batches'..576 changes) |
| `plausibility_audit --gate` (callcast unions unions2 puns launder pragmas rwslots argcast) | rc 0, 0 new flagged MATCH claims (two `argcast_allowlist` lines of mdlEffect.c are re-keyed to the cast texts after the T01 retypes) |
| `readability.py --gate` | rc 0, "no count above the baseline"; `--update --write-docs` lowered the baseline (11 totals); the area Graphics/Effect `fn_provisional` 0 -> 2 hand carry (difference 13) was applied again on the baseline and is **accepted** |
| `pytest tests` | 1,339 passed, 4 skipped, 12 subtests passed (on the final tip; intermediate runs failed `test_proto_conflicts` / `test_readability` on stale baseline lines of the merge, fixed in the commits after the merge) |
| `gen_game_ids.py --check` | not run on epyc (it needs the game ISO, as in provisional-1); no `include/GameIds` file is touched by this batch |
| `configure.py --force-split` + `ninja` | rc 0, `SLUS_216.21` sha1 `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb` OK, loadable image `9203646d9aa48ff24eb4ba4b328b02df468a9483` OK |
| `link_report.py` | **unchanged**: 258 candidate units, 258 eligible, 0 not linked; 9,396 functions from C, 3,797 from retail's bytes (3 demoted by the link checks); both checksums OK on the final tree. `build/plan.json` embeds the function names, so its sha1 changes with every rename by construction (a rename batch's plan sha1 is not comparable); the plan diff of two names (the two reverted renames) showed only name differences |
| `progress.py --check-dir progress --readme README.md` | consistent: game code 99.79% (8,238 of 8,245), whole executable 74.80% |

One intermediate finding worth knowing: the first D04 attempt (pi doubles inlined) passed verify but **`link_report` demoted `effBlurFilterTickSlotsA` / `B`** (9,394 from C instead of 9,396): verify alone does not see a pooled-literal change, always run `link_report` after a data / literal edit.


## Orpheus references (`git grep` of `origin/main` `dad603721`, excluding `parked/p4` and `decomp`)

Every old name of this batch (real old names, data placeholders, and the `FUN_` / `func_` spellings of the 340 function addresses, any case) was searched: **63 names have a hit**. Things a submodule bump has to follow (all text keyed by decomp names; no code of Orpheus calls a renamed function by name):

* `config/bounds_ledger.tsv`: D_00823650 (53)
* `config/mirror_fixes.txt`: FUN_0031f5c0 (19), FUN_0034fd30 (31,32), func_00314d30 (19), func_0034fd70 (31,32)
* `config/mirror_fixes_late.txt`: FUN_003243d0 (121), FUN_00324680 (61,62,63,64), func_0031be80 (174), mdlAnim003185b0 (71)
* `config/port0_views.tsv`: FUN_003a5210 (32)
* `config/port_symbols_manual.txt`: func_0010cac0 (56,58)
* `config/printf_formats.tsv`: D_007CD524 (12), gp0xffffaa08 (26)
* `config/widescreen_sites.tsv`: FUN_001140D0 (27), FUN_00114E70 (28), FUN_0013AFD0 (50), func_001140d0 (79,80,81,82,83,84), func_00114e70 (87,88,91), func_001159f0 (89), func_00115ad0 (90)
* `docs/p3/FRAMERATE.md`: func_00313490 (88)
* `docs/p3/INPUT-SCRIPTS.md`: FUN_003a2440 (209), FUN_003a3530 (209)
* `docs/p3/M2-REPORT.md`: func_0010e630 (110,119)
* `docs/p3/M3-REPORT.md`: FUN_00324680 (412), PTR_LAB_0069bb10 (387)
* `docs/p3/ORACLE.md`: func_0031be80 (170), func_0031ef80 (242,243,248,270)
* `docs/p3/WIDESCREEN-ROWS.tsv`: FUN_001140d0 (121), FUN_00114e70 (151), FUN_001387b0 (150), func_001140d0 (121,127,129,131,133,135), func_00114e70 (151,157,158,161), func_001159f0 (159), func_00115ad0 (160)
* `docs/p3/WIDESCREEN.md`: FUN_0013afd0 (82,123), func_001140d0 (68,122), func_00114e70 (69,122)
* `docs/p3/bug-classes.md`: D_00823650 (558), FUN_0034bd60 (88), FUN_00357550 (90), func_0010a240 (319), func_0010cac0 (509,798), func_0031be80 (460,462,540)
* `overrides/0010e630.c`: func_0010e630 (2,5)
* `tools/mipsdiff/sigs.txt`: Vpad_GetSegmentLength (5461)
* `tools/p3/audit_nofmt.py`: gp0xffffaa08 (83)
* `tools/p3/data/override_map.tsv`: func_0010e630 (521), func_00324bd0 (526), func_003252a0 (527), func_00325500 (528), func_00325920 (529), func_00325c10 (530), func_00325d60 (531), func_00332070 (562), func_003387c0 (575), func_00345cf0 (596), func_0034c390 (619), func_0034f910 (627), func_00357770 (634), h_camp_getAcademicLevelString (13)
* `tools/p3/data/twinmap.tsv`: H_Maestro_00111c50 (943), H_Maestro_00111f20 (880), H_Maestro_00111f30 (8308), H_Maestro_001120a0 (3998), LAB_0035a850 (8572), Vpad_GetSegmentLength (9196), h_camp_getAcademicLevelString (155), h_camp_getCharmLevelString (4584), h_camp_getCourageLevelString (4756), kwln00197fb0 (11,3525,3972,4357,4389,5243), mdl00311610 (8362), mdl003164c0 (8405), mdl003191b0 (3363), mdl003196d0 (8483), mdl00319770 (8485), mdlAnim003185b0 (8436), mdlAnim00318770 (8439), opMenu0026dc70 (3033), thunk_FUN_003a6360 (3947)

Hits on names this batch did NOT rename (`func_0010cac0`, `gp0xffffaa08`, `DAT_007caf08`) stay valid; the six mdl tree addresses (`override_map.tsv` 526-531: `func_00324bd0` / `func_003252a0` / `func_00325500` / `func_00325920` / `func_00325c10` / `func_00325d60`) are renamed now (H03, P02) and follow the pin bump like the others. The decomp-name columns of `tools/p3/data/twinmap.tsv` and `override_map.tsv` follow the renames by address; the `mirror_fixes*.txt` rows are keyed by the spelling in the decomp text (`FUN_0031f5c0`, `FUN_0034fd30`, `func_0034fd70`, `FUN_00324680`, `FUN_003243d0`, `func_0031be80`, `mdlAnim003185b0`): they stop matching when the pin is bumped (check them with `names/_fields_apply2/mirror_check.py`).

## Leftovers (nothing deleted on this PC)

<worktree>: the scratch directories of this batch (scripts, logs) and, on epyc, `~/p3decomp/r2e`, `r2e_t1`, `r2e_t2` (1.7 GB each, the parallel T01 scratch checkouts).

# Recovery inventory 75: r4-uicalpers apply: the reviewed round-4 UI / calendar / persona-data list

Batch `r4apply-uicalpers` (batch id `r4uicalpers`, Sonnet contributor), base `p3fes-complete` `5930906c10` (: the provisional
fields / data tooling of a work branch). Input: `names/R4-APPLY-uicalpers.tsv` (reviewer `r4rev-uicalpers`, reasons in `names/r4rev-uicalpers.tsv`) plus the earlier rounds' reviewed
MEDIUM rows of this group in `names/R4-inventory.tsv` (status `reviewed-MEDIUM`, owner batch group `R4-A-uicalpers` / `R4-A-rename-uicalpers`: 37 rows, and one reviewed-HIGH row of the same
group, `S2125`). Rules: `docs/naming.md` "Provisional struct fields" / "Provisional data objects" / "Fields nothing reads"; the apply tools `tools/rename_fields.py`,
`tools/rename_data.py`, `tools/rename.py` (data entries with `"old"`). One commit per group; the status reference is the baseline report (full verify of `5930906c10`).
Not merged, not published (pushed to epyc's bare repo only, for the gates).

## What was applied

| group | commit subject | content |
| --- | --- | --- |
| FS1 | mc.c retype | `McTaskWork` dropped, `mcPollMessageAnswer` reads the list task's `McListWork` (`current`, `McNodeWork.choice`); `MC_NODE_FINISHING` replaces the literal `4` of the node flags (9 sites: the typed `flags & 4` would have raised `magic_site`) |
| FS5 | fclCombineLoadNodeInit | `FclCombineLoadWork` (step / phase) moves to `fclCombineTypes.h` (fclBankManager.c precedes fclCombine.c in the unity unit), the init stores `step`, `unused08`, `phase` |
| FS2 | item record splits | weapon `rankScaleTable` (s16) + `attr`, `tradeValue`; armor / boots `rankScaleTable`, `pad_1a[2]`, `tradeValue`; accessory `pad_18[4]`, `skillId`, `tradeValue`; `DatCalcEquipmentEffect.unk_20 -> tradeValue` (both copies) |
| FS3 | skill-card split | `DatCalcSkillCard`: `pad_00`, `price`, `unk_10` (-> `tierFlags` in FP1), `unused12`, `unused14`, `tradeValue`; `FclShopConsumableDef.useClass / skillId` |
| FS4 | FclShopData | `unk_00[8]` -> `unused00` + `tierCount`; the 14 initializers lose the byte-array braces |
| FH1 | datCalendar | both anonymous dungeon payload locals are `SeqDungeon` (`entryId`), `Kosaka/k_sequence.h` included |
| FH5 | Social / panel model | `SflResource.rotation / position / axisScale`, `PscModel.rotationW` |
| FH7 | OpEd | `OpResWork.titleSprites` |
| FH9 | frame / raster views | `BpSelectFrame` / `OpMenuFrame` `texture / id / rasterIndex`; `SflCountFrame` / `SflGroundViewport` (RwRaster views) `parent / cpPixels / palette`; `PanelCameraFrame.objectHeader`; the dead `SflGroundViewport` copy of bpe_main.c deleted |
| FH10 | ADMINI_SEQ_FIELD payload | word 0x06 `fieldVariant` in `CalendarFieldSequenceData`, `ComuFieldSeqReq` and `FieldSequenceData` (k_dungeon.c, owner batch r4-field; its `unkData` -> `unused0a` in the same commit) |
| FP1 | provisional | `FrFontGlyphData.skipRasterRelease`, `DatCalcSkillCard.tierFlags` |
| FM1 | provisional (earlier MEDIUM rows) | 16 font / message / nm fields: `FrFontLineLayout.revealStep / waitTag / waitFrames`, `FrFontDrawParams.revealStep`, `ItfMesCmdCtx.revealStep / x / y / layout`, `FrFontSlot.glyphData`, `ItfMesSelection.widestRowWidth / confirmFade`, `ItfMesPlacement.drawMask`, `ItfMesRow.endBits / fontSlot / revealSpeed`, `NmManager.fadeFrame` |
| FM2 | provisional | `EdResTailWork.frame`, `OpMenuItem.deselectFrame`, `OpMenuWork.bgClocks / clocks` |
| FM3 | provisional | `FclCombineItemWork.resultPreview`, `FclList.picked / confirm`, `FclMiscEffectWork.placementGroup`, `FclMiscRequest.bmd`, `FclMiscScreenWork.drawAlpha`, `FclShopMain.skippedRequestIds`, `FclShopRequirement.acceptedFlagId`, `FclShopSlotNode.requestId` |
| FM4 | provisional | `GsTransition.fade` (shared struct: most of the 190 occurrences of the four entries), `CampEquipmentPanelWork.equipmentList`, `CampPanelTransitionWork.page` (was `unused_0c`, which the code reads), `CampPersonaDispCtlWork.slideX` |
| FU-admini / cal / comu / social / data / fcl / camp / oped / itf | pad_ / unused | 3 / 25 / 14 / 23 / 32 / 123 / 73 / 18 / 22 never-touched members -> `pad_XX` / `unusedXX` (the proposer's widths, two or more digits); the write-only ones carry the writer comment of the list |
| DH1 | HIGH data | `gFrFontDrawListUnusedArg`, the four itfPanel quad tables, the six scrComuCommand statics, `gScrComuSeesGirlLinkId0..3`, `gDatNameWork` views in `datPersonaClearHeroName`, the two dead `jtbl_*` externs deleted |
| DP1 | provisional data | 12 objects (`gEdScrollFinalHoldFrames`, `sItfPnlGradient1SideVertexOrder`, `sItfPnlGradient2SideVertexOrder`, `sItfPnlBandVertexOrder`, `sItfPnlBandColorOrder`, `gItfMesTriangleSkipBlocked`, `gItfMesDebugOutlineEntry`, `sDatScriptCurrent`, `sClndDayPartsResource`, `gComuTimerSchoolMorningSceneGate`, `gComuTimerUnusedWord`, `gSharedItemCounts`); band / gradient tables retyped `u8[4]` / `u8[6]` (MATCH) |
| C1 | comments | `SflResultPanel.pad_54` comment, the tier-bit sentence on the four `equipMask` comments |

Provisional registry: 35 fields (`config/field_sources.txt`: 2 FP1 + 33 FM) and 12 data objects (`config/name_sources.txt` + ledger rows `provisional medium r4uicalpers`); `provisional.py check`:
1033 names, 35 fields, 0 problems. FU-camp (1/2) deletes the dead camp typedef block of `g_data.c` (7 typedefs) and `CampEquipmentRecord24` / `CampEquipmentWork24View` of `_h_camp_comu.c`.

## Differences from the review list

* **FS1**: `McTaskWork` is replaced by `McListWork` (the review's preferred form); `MC_NODE_FINISHING` is new (the retyped `flags & 4` was a new magic site: `readability --gate` caught `magic_site 19960 > 19959`).
* **FS5**: the proposed `FclCombineLoadWork.reserved08 -> pad_08` became `s32 unused08` (the init writes it: a layout gap that code stores to is write-only, not padding), so that FU-fcl row is not applied as listed.
* **FH1**: retyped to `SeqDungeon` (the better form of the row), not renamed in the anonymous structs.
* **FH10**: also `FieldSequenceData.unkData -> unused0a` (k_dungeon.c), as the row's note asks.
* **DH1 composites**: `gScrComuSeesGirlLinkIds[4]` is NOT built: one `const s16[4]` (loop or indexed locals) turns `scrComuFindBestForwardLink` (0035f360) into a MISMATCH (nd 248 / 214): retail addresses the four words as separate symbols. The four words are named `gScrComuSeesGirlLinkId0..3` (HIGH, same evidence).
* **DH1 `sSflCardTurnAxis`**: not applied (see skips). The four `gDatNameWork` member views of `datPersonaClearHeroName` are applied (MATCH).
* **DP1**: `gItfMesDebugOutlineEntry` keeps its array type (the single-pointer retype loses `itfMesDrawFrames`, nd 47).
* **Write-only rows of the earlier MEDIUM list follow the project ruling** instead of becoming provisional names: `FclShopDrawWork.unk_24` (`compendiumPercent` -> `unused24`: the percent is stored once and
  the count text calls `datGetCompendiumCompletionPercent` again), `FrFontSlot.flags` (`glyphTable` -> `unused18`: stored by `frFontSlotLoad`, zeroed by `frFontReleaseSlots`, copied with the slot),
  `ItfMesSelection.unk_1c` (`widestRowPosition` -> `unused1c`: only stored). Each carries the writer comment.
* **FU-data**: `DatPc.unk_00` and `DatHeroStatus.unk_51c` stay `unk_` although the list renames them `unused00` / `unused51c`: `SAVE_CHUNK(.., &x.unk_00, ..)` and `memcpy(x.unk_51c, ..)` take the member's
  address, which `tools/readability.py` counts as a READ (`field_unused_touched` would rise by two). The project ruling for the two save pass-through words cannot be honoured with the tool as built
  (docs/naming.md says the same); they are listed here as the residue.
* **FU-camp**: the proposer's rows on the dead copies (g_data.c block, the two `_h_camp_comu.c` views, `CampBridgeBlendWork.command`) were deleted instead of renamed (the review's note 4);
  `CampTargetMenuWork +0x8` existed only in the dead copy.
* **Macro bodies**: libclang reports a member used inside a macro body at the macro invocation, so `rename_fields.py` refuses (`the text at offset .. is not ..`). `FclMiscScreenWork.drawColor`
  (S2110) was renamed with the scan's invocation hits dropped (<worktree>) and the 8 `work->drawColor` of the `FCL_MISC_DRAW_STATUS_PREVIEW` / `FCL_DRAW_STATUS_TABS` bodies edited by hand.

## Skipped / stale rows

| row | reason |
| --- | --- |
| S2122 `CampEquipmentPanelWork.drawBuffer -> itemRecords` | the member is used through the `campEquipmentDrawItems` macro (the rename tool cannot place the hit) and the review itself calls the old name generic, not wrong: left |
| S2125 `CampPersonaDispCtlWork.depth -> y` (reviewed HIGH) | stale: the word at 0x1c is already `y` (`depth` is the field at 0x10) |
| `sSflCardTurnAxis` composite (DH1) | `local.origin = sSflCardTurnAxis` (typed `RwV3d`, an extern const at 0x68eab0) loses `sflCardInitNodePose` (nd 549): the u64 + f32 load pair is how b210 compiled the old copy; the two `DAT_0068eab0` / `DAT_0068eab8` externs stay |
| DP1 `gItfMesDebugOutlineEntry` single-pointer retype | MATCH break (above) |
| `D-NOT-APPLIED` `gComuLinkPairTexts` (LOW) | as listed |
| FU-fcl `FclCombineLoadWork +0x8`, FU-camp 3 dead-copy rows | see above |

## Orpheus references (git grep of each old name in Orpheus `origin/main` `728528ff3`, src / include / config / docs, excluding parked/p4)

Generic old names (`unk_*`, `reserved*`, `unknown*`: 366) and the common words `frame / group / object / style / target / values / slot / enabled / depth / flags / alpha / extra / resource / links / selection / scale`
were not searched (hundreds of unrelated hits). Hits for the rest:

* `config/port_symbols_statics.txt:37-42`: `sDat007ce5ac .. sDat007ce5c4` (the six scrComuCommand statics) and `config/port_symbols_manual.txt:29`, `docs/p3/bug-classes.md:61,797`: `sUnk_007ce514` (now `sDatScriptCurrent`).
* `UPSTREAM.md:29,228`: `DAT_007ce670` / `uGpffffb980` (now `gComuTimerSchoolMorningSceneGate`).
* `config/widescreen_sites.tsv:67`, `docs/p3/WIDESCREEN-ROWS.tsv:83`: `slidePosition` (now `CampPersonaDispCtlWork.slideX`).

## Gates (epyc `~/p3decomp/r4uic`, p3decomp-ci container, reference `merged580.json`)

Tree = a work branch tip before this notes commit (`f57ee67819`), base `5930906c10`; epyc log times are UTC (EST + 5), 10:22-10:51 UTC = 05:22-05:51 EST.

| gate | result |
| --- | --- |
| `verify.py` full | 14,049 rows, MATCH 8,238 / NONMATCHING 7 of 8,245 first-party; **0 differences** vs `merged580.json` (status and normalized_diff) |
| `reloc_audit --gate` | rc 0, 0 functions with a wrong call target |
| `name_audit --gate`, `name_dupes`, `name_truth` | rc 0; name truth: no finding beyond the baseline (9) |
| `provisional.py check` | rc 0: 1,033 provisional function / data names, 35 fields, 0 problems |
| `return_audit`, `defuse_check`, `proto_conflicts --gate --lint` | rc 0 (return_audit: 0 new; defuse 0 conflicts) |
| `ninja protos lint literals data reloc defuse` | rc 0 (`decomp_lint` 573 files, 0 findings) |
| `eol_check 5930906c10` | 96 changed files, 0 wrong line endings (the first run found 4 mixed-ending files from my comment helper: fixed into their groups) |
| `plausibility_audit --gate` (callcast, unions, unions2, puns, launder, pragmas, rwslots, argcast) | rc 0 |
| `ninja readability` | rc 0: no count above the baseline (unit-level warnings are the unchanged tree's: `fclCombineEffect.c`, `eff_after.c`, `mt_evtMain.c`); `--update --write-docs` lowered it (below) |
| `pytest tests` | 1,441 passed, 4 skipped |
| `configure.py --force-split` + `ninja` | rc 0, `SLUS_216.21 sha1 3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb OK`, loadable image sha1 `9203646d..` OK |
| `link_report` | 258 candidates, 0 not linked; 9,396 from C / 3,797 from retail's bytes (unchanged) |
| `progress.py --check-dir progress --readme README.md` | consistent: game code 99.79% (8,238 of 8,245), whole executable 74.80% |
| `gen_game_ids.py --check` | not run (needs the game ISO, which the epyc host does not have; as in every batch since provisional-1) |

Readability baseline (`config/readability_baseline.json`, regenerated `docs/readability.md`): `field_unk_untouched` 1,460 -> 1,097, `field_unk_touched` 353 -> 323, `field_unused_touched` 2 -> 1,
`field_provisional` 0 -> 35, `data_provisional` 0 -> 12, `data_placeholder` 191 -> 168, `data_addr_named` 17 -> 8, `data_ph_refs` 380 -> 345, `magic_site` 19,959 -> 19,950, `magic_key` 1,438 -> 1,437.
The rise of `field_provisional` is covered by the unknowns that left `field_unk_*` in the same totals; the 33 FM names rename already-named fields (not unknowns): a manual review point of the count-based ratchet.

Method notes: the field renames ran locally through `tools/rename_fields.py` (libclang, 30-60 s per plan); the data renames through `tools/rename_data.py` / `tools/rename.py` on epyc (they verify the
touched units there); every MATCH-gated edit (FS1-FS5, FH1, the DH / DP composites and retypes) was verified on epyc before its commit; two full verifies (FS4 tip, FM4 tip) were identical to `merged580.json` before the final one.

## Notes for the merge

* The other r4 apply batches (battle / engine / field) edit disjoint units; `k_dungeon.c` (`FieldSequenceData`) and `br_panel.h` are the cross-batch files of the review: only the former is touched here (FH10, two members).
* `GsTransition.alpha -> fade` renames most of FM4's 190 occurrences, in `src/Camp/*`, `h_permixefc.c`, `h_cutin.c`: a later batch that edits those lines will conflict textually on the name only.
* Scratch and leftovers: <worktree> (plans, scripts), epyc `~/p3decomp/r4uic` (a copy of r3low, 2.2 GB); see <worktree>.

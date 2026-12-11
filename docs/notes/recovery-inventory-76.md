# Recovery inventory 76: r4-field apply: R4-APPLY-field.tsv + the earlier reviewed MEDIUM rows of the field group (struct fields and data of Event, Kosaka, Scene, Script, Yajima)

Batch `r4apply-field` (contributor, Sonnet), id `r4field`, in <worktree>, base `p3fes-complete` 5930906c10 (: the provisional fields / data tooling; merged580.json). Not merged, not published.
Inputs: <worktree> (599 rows: TT 4, FH 28, FP 21, FU 486, DH / DP 31 data rows, C 8) + the review `r4rev-field.tsv` + the earlier reviewed MEDIUM rows of
`R4-inventory.tsv` that are the field group's (62 fields `R4-A-field`, 22 renames of existing names `R4-A-rename-field`, 17 data rows and 2 literal rows of the field domain; stale rows listed below).
Method (r2apply-common.md / r4apply-common.md): `tools/rename_fields.py` plans per group (libclang scan of every unit, both `NON_MATCHING` arms, struct-scoped; the macro field list `Y_UNIT_WORK_FIELDS` is one edit with an
entry per struct) and `tools/rename.py` data entries (`"old"`, `--no-unit-check`; the units were verified on epyc, see Gates), one commit per group; the write-only `unused` rows carry the writer comment of the list on the declaration
line (`unusedc.py` of the batch: it replaces the trailing offset comment and keeps any other text as `(was: ...)`); retypes first, comments last. Every group was applied locally and verified on epyc
(`~/p3decomp/r4field`, container `p3decomp-ci`, full `verify.py` compared with the baseline report, status AND normalized_diff of all 14,049 rows) at six checkpoints (after TT, FH, FP, FU, DH / DP, the comments): **0 differences each time**.
Texts of the earlier MEDIUM rows (why / unsure / missing) were drafted from the review chain: the `UNSURE:` part of the r2-field proposer row where there is one, else hand-written from the proposer evidence and the reviewer's reservations;
placeholder function names inside them were replaced by the registry's current names, old `unk_` names by the new ones.


## Commits (`git log --first-parent 5930906c10..a work branch, oldest first)

| commit | message |
| --- | --- |
| `9716136219` | r4-field TT: retypes (MATCH-gated, full verify 0 differences): HbnHeader / FldrcFieldConfig / FieldNpcFileHeader unread u8[4] members -> u32, FldFrameResourceCollision pad (two void* -> u8 pad_0000[8]), Y_Misc_ScrCmd_GET_OPENED_BOX_KIND reads FldUnit (YScrUnk deleted; its provisional tag re-written) |
| `0d24d34a22` | r4-field FH1: 1 HIGH field renames in include/Event/mt_evtMovie.h (EvtMovieSection) |
| `f982f9e3c9` | r4-field FH2: 4 HIGH field renames in include/Event/mt_evtNode.h (EvtSceneInfo, EvtSceneKey, MtEvtCustomEntry) |
| `b1d53150fc` | r4-field FH3: 2 HIGH field renames in include/Kosaka/Field/k_field.h (FldRootWork) |
| `02a8262d21` | r4-field FH4: 10 HIGH field renames in include/Kosaka/Field/k_fldrc.h (FldrcFieldConfig, HbnHeader) |
| `ea9723052b` | r4-field FH5: 1 HIGH field renames in include/Script/scr.h (ScrContentEntry) |
| `002d433a5e` | r4-field FH6: 8 HIGH field renames in include/Yajima/y_misc_internal.h (YMarkerWork, YNpcThinkWork, YTimerWork, YUnitData, YUnitFxConfig, YUnitWork) |
| `2763da05d5` | r4-field FH7: 2 HIGH field renames in src/Kosaka/Field/k_fldFBN.c (FieldNpcFileHeader) |
| `e49e7b38bf` | r4-field FM1: 18 provisional field renames (earlier reviewed MEDIUM rows) in earlier MEDIUM rows (EvtCutinSequenceEntry, EvtEventWork, EvtPMReaderWork, EvtPayload00367190, MtEvtCustomEntry) |
| `1c4fc75212` | r4-field FM2: 5 provisional field renames (earlier reviewed MEDIUM rows) in earlier MEDIUM rows (EncounterAreaData, FldEvent, FldUnit) |
| `d4a678ecda` | r4-field FM3: 2 provisional field renames (earlier reviewed MEDIUM rows) in earlier MEDIUM rows (ResrcType07) |
| `d0183daf04` | r4-field FM4: 28 provisional field renames (earlier reviewed MEDIUM rows) in earlier MEDIUM rows (YIconWork, YMapMemberWork, YStratumCfg, YTimerWork, YUnitCtlWork, YUnitFxConfig, ...) |
| `c4c5ce5997` | r4-field FM5: 27 provisional field renames (earlier reviewed MEDIUM rows) in earlier MEDIUM rows (YNpcThinkWork, YSmapDrawWork, YSpriteWork, YUnitWork) |
| `c60fd88faa` | r4-field FM6: 3 provisional field renames (earlier reviewed MEDIUM rows) in earlier MEDIUM rows (YLmapMenuWork, YScrCmdState) |
| `a7a54f83fb` | r4-field FM7: wording of provisional texts that quoted renamed fields: YUnitWork.enemyDetectDisabled (alias of YUnitCtlWork.detectDisabled), five function registry lines / tags (unk_b0b / b0c / 1226 / 1237 / 17c -> the new names) |
| `870a3e2ca5` | r4-field FP1: 1 provisional field renames in include/Event/mt_evtNode.h (EvtSceneFile) |
| `66eb5afc47` | r4-field FP2: 2 provisional field renames in include/Kosaka/Field/k_field.h (Field) |
| `84cd2dc4e3` | r4-field FP3: 1 provisional field renames in include/Kosaka/Field/k_unit.h (FldReaperWork) |
| `50cc7c57e6` | r4-field FP4: 15 provisional field renames in include/Yajima/y_misc_internal.h (YMapMemberWork, YScrCmdState, YStratumCfg, YTimerWork, YUnitCtlWork, YUnitFxConfig, ...) |
| `3334236dc2` | r4-field FP5: 2 provisional field renames in include/Yajima/y_nameEntry.h (YNameEntryWork) |
| `8a753f440a` | r4-field FU1: 27 pad_ / unused / raw_ conversions in include/Event/mt_evtCustomEvent.h (EvtCustomDialogTaskWork, EvtCustomGiveRecord, EvtCustomItemChoices, EvtCustomMessageTaskWork, EvtCustomModelWork, EvtCustomMovieTaskWork, ...) |
| `819f9e1077` | r4-field FU2: 6 pad_ / unused / raw_ conversions in include/Event/mt_evtCutin.h (EvtCutinSequenceEntry, EvtCutinSequenceTable) |
| `3bb8b0b91f` | r4-field FU3: 1 pad_ / unused / raw_ conversions in include/Event/mt_evtMenu.h (EvtMenuIconDesc) |
| `ee26a57781` | r4-field FU4: 9 pad_ / unused / raw_ conversions in include/Event/mt_evtMessage.h (EvtMessageCard, EvtMessageWork) |
| `6afc17334b` | r4-field FU5: 6 pad_ / unused / raw_ conversions in include/Event/mt_evtMiscTwinTypes.h (EvtCustomRecord, EvtLightBurst, EvtRenderFrame, SceneLightSlot) |
| `af6fecbba7` | r4-field FU7: 11 pad_ / unused / raw_ conversions in include/Kosaka/Field/k_dungeon.h (DungeonMdlData, DungeonNode, DungeonNodeFadeWork, DungeonPatternCell, FldDungeon) |
| `1c73251418` | r4-field FU8: 6 pad_ / unused / raw_ conversions in include/Kosaka/Field/k_encount.h (EncountTable, EncounterAreaData, EncounterGroupEntry) |
| `cbbe5be151` | r4-field FU9: 2 pad_ / unused / raw_ conversions in include/Kosaka/Field/k_event.h (FldEvent) |
| `2af802de30` | r4-field FU10: 14 pad_ / unused / raw_ conversions in include/Kosaka/Field/k_field.h (Field, FieldDungeonCell, FldHitRecord, FldPackHeader, FldPackRecord, FldRootWork) |
| `392b05568a` | r4-field FU11: 5 pad_ / unused / raw_ conversions in include/Kosaka/Field/k_fieldRuntime.h (FieldRuntimeResourceNode, FieldRuntimeTaskNode) |
| `4d36afc2ed` | r4-field FU6: 192 pad_ / unused / raw_ conversions in include/Event/mt_evtNode.h (EvtAgeruPresentPayload, EvtAnimParamsRowPayload, EvtAttachModelCommitPayload, EvtCardEffectCommitPayload, EvtChildBlock48, EvtChildNode, ...) |
| `e8264f518f` | r4-field FU12: 2 pad_ / unused / raw_ conversions in include/Kosaka/Field/k_fldCamera.h (CmrFile, FldCameraRuntimeCmr) |
| `612974d3f6` | r4-field FU13: 1 pad_ / unused / raw_ conversions in include/Kosaka/Field/k_fldFilter.h (FldFilterWork) |
| `539552f467` | r4-field FU14: 1 pad_ / unused / raw_ conversions in include/Kosaka/Field/k_fldFrame.h (CollisCtl) |
| `a4c89c18ff` | r4-field FU15: 3 pad_ / unused / raw_ conversions in include/Kosaka/Field/k_fldObject.h (FldObject, FldObjectWork) |
| `b6671032c1` | r4-field FU16: 5 pad_ / unused / raw_ conversions in include/Kosaka/Field/k_fldrc.h (FldrcFieldConfig, FldrcModelRec, FldrcPayload, HbnPoint) |
| `088a6d1a24` | r4-field FU17: 3 pad_ / unused / raw_ conversions in include/Kosaka/Field/k_shadow.h (FldShadowField, FldShadowMap) |
| `ce0a460ff8` | r4-field FU18: 5 pad_ / unused / raw_ conversions in include/Kosaka/Field/k_unit.h (FldEnemyMaterialAnimWork, FldUnit, FldUnitData, FldUnitStatusWork) |
| `23f1a548aa` | r4-field FU19: 1 pad_ / unused / raw_ conversions in include/Kosaka/k_clump.h (KClumpMaterialNode) |
| `e550b9ec32` | r4-field FU20: 8 pad_ / unused / raw_ conversions in include/Kosaka/k_data.h (FldDungeonFloorData, FldModelDescriptor, FldNpcDef) |
| `c92caccb97` | r4-field FU21: 1 pad_ / unused / raw_ conversions in include/Kosaka/k_window.h (KWindowColorData) |
| `ded3ebf957` | r4-field FU22: 1 pad_ / unused / raw_ conversions in include/Scene/mt_scene.h (MtScene) |
| `77b1e17945` | r4-field FU23: 20 pad_ / unused / raw_ conversions in include/Scene/resrcManager.h (MtSceneCurve, Resrc, ResrcEffect, ResrcFootsteps, ResrcModelChar, ResrcModelFld, ...) |
| `47cbd5adda` | r4-field FU24: 5 pad_ / unused / raw_ conversions in include/Script/scr.h (ScrHeader, ScrLblPrcd) |
| `a6c31d58ac` | r4-field FU25: 1 pad_ / unused / raw_ conversions in include/Script/scrComuCommand.h (ScrComuEventReq) |
| `6edcf0521a` | r4-field FU26: 47 pad_ / unused / raw_ conversions in include/Yajima/y_misc_internal.h (FclCmbEffCameraRes, FclCmbEffVertex, NmlistManager, NmlistNode, YIconWork, YMapMemberWork, ...) |
| `7bc99ae7b3` | r4-field FU27: 1 pad_ / unused / raw_ conversions in include/Yajima/y_nameEntry.h (YNameEntryWork) |
| `52fd21149b` | r4-field FU28: 9 pad_ / unused / raw_ conversions in src/Event/mt_evtMain.c (MtEvtMain, MtEvtResEntry) |
| `eebec07d6b` | r4-field FU29: 1 pad_ / unused / raw_ conversions in src/Event/mt_evtMenu.c (EvtMenuResource) |
| `d909965cd5` | r4-field FU30: 2 pad_ / unused / raw_ conversions in src/Event/mt_evtMisc.c (EvtMiscWork) |
| `d958ed220d` | r4-field FU31: 4 pad_ / unused / raw_ conversions in src/Event/mt_misc.c (MtMiscMovieEntry, MtMiscMovieList) |
| `5f3f8dad76` | r4-field FU32: 1 pad_ / unused / raw_ conversions in src/Graphics/Effect/eff_afpack.c (RuntimeControllerWork) |
| `8e3862667f` | r4-field FU33: 4 pad_ / unused / raw_ conversions in src/Kosaka/Field/k_dungeon.c (DungeonModelFadeWork, FieldSequenceData, SocialLinkSequenceData, TransWallCtlWork) |
| `6a596a44cf` | r4-field FU34: 1 pad_ / unused / raw_ conversions in src/Kosaka/Field/k_enemy.c (FldMarkerListNode) |
| `b440bd0200` | r4-field FU35: 1 pad_ conversion in src/Kosaka/Field/k_fldFilter.c (the anonymous scratch struct of FldCamera_FindNearestPathPoint: reserved_0c -> pad_000c, by hand: libclang names no owner) |
| `01bc9babde` | r4-field FU36: 17 pad_ / unused / raw_ conversions in src/Kosaka/Field/k_fldFrame.c (FldFrameAtomic, FldFrameAtomicQuery, FldFrameCollisionTriangle, FldFrameGeometry, FldFrameMaterialIndex, FldFrameMaterialLink, ...) |
| `46271a21b5` | r4-field FU37: 1 pad_ / unused / raw_ conversions in src/Kosaka/Field/k_fldrc.c (FldrcLightParam) |
| `b98dab5208` | r4-field FU38: 2 pad_ / unused / raw_ conversions in src/Kosaka/Field/k_sceneDraw.c (KWindowRenderData) |
| `ea90b7cce1` | r4-field FU39: 6 pad_ / unused / raw_ conversions in src/Kosaka/Field/k_shadow.c (FldShadowProjectionWork, FldShadowRenderTex, FldShadowTriangle) |
| `991866f686` | r4-field FU40: 1 pad_ / unused / raw_ conversions in src/Kosaka/k_fldPosEdit.c (FieldPlaceWork) |
| `3447746094` | r4-field FU41: 1 pad_ / unused / raw_ conversions in src/Kosaka/k_misc.c (RmdFadeWork) |
| `5941db5b5e` | r4-field FU42: 3 pad_ / unused / raw_ conversions in src/Kosaka/k_spipe.c (FldShadowProjectionTail) |
| `63235e6322` | r4-field FU43: 8 pad_ / unused / raw_ conversions in src/Kosaka/k_vpad.c (RuntimeCameraState, RuntimeColorWork, RuntimePathHeader, RuntimePathParams) |
| `18706c4f7a` | r4-field FU44: 23 pad_ / unused / raw_ conversions in src/Yajima/y_lmap.c (YBoxFillWork, YLmapMenuAnim, YLmapMenuEntry, YLmapMenuWork, YLmapProcWork) |
| `b068556b34` | r4-field FU45: 2 pad_ / unused / raw_ conversions in src/Yajima/y_timeLimit.c (YNameEntryLauncher) |
| `54ce7be3ef` | r4-field DH12 (list row C3 delete-dead-externs): 40 dead 'extern u32 DAT_...' declarations of the Y_Misc smap-flag / follower-flag / name-entry objects in src/rw/rpusrdat.c, rprandom.c, rpworld.c, rtanim.c (no use; the same 10 addresses in each file) so the data renames do not rewrite them |
| `5cf4d36e51` | r4-field DH1: 1 data name(s) (inferred) in src/Event/mt_evtMisc.c: sEvtWeightedPickEntries |
| `6bd9a858f8` | r4-field DP2: 1 data name(s) (provisional) in src/Event/mt_evtMisc.c: sEvtLightBurstRowCount |
| `de240a2d3d` | r4-field DH2: 3 data name(s) (inferred/provisional) in src/Event/mt_misc.c: sFunctionCurveDefaultX, sFunctionCurveDefaultY, sFunctionCurveTexts |
| `5b9d9193bb` | r4-field DH5: 4 data name(s) (inferred/provisional) in src/Kosaka/Field/k_sceneDraw.c: sKskWindowQuadColor, sKskCursorBarColor, sKskListL2HoldFrames, sKskListR2HoldFrames |
| `d8adc383a8` | r4-field DH8: 1 data name(s) (inferred) in src/Scene/mt_scene.c: sSegmentHeadingReference |
| `9c95d7501f` | r4-field DH9: 4 data name(s) (inferred) in src/Scene/mt_sceneFunc.c: sOffsetPointAxisX, sOffsetPointAxisY, sOffsetPointAxisZ, sDirectionYawReference |
| `9097204303` | r4-field DP5: 2 data name(s) (provisional) in src/Scene/mt_sceneFunc.c: sOffsetPointForward, gMtSceneIconEffectFiles |
| `7175da9e8b` | r4-field DM: 1 data name(s) (provisional) in src/Event/mt_evtCustomEvent.c: gEvtDebugKeysEnabled |
| `5cdab15118` | r4-field DM: 1 data name(s) (provisional) in src/Event/mt_evtMain.c: gEvtMotionLerpResult |
| `ac48ee5c70` | r4-field DP1: 9 data name(s) (provisional) in src/Event/mt_evtMain.c: sEvtPcControlModel, sEvtPcControlModelResId, sEvtBlur2ParamBlock, sEvtMBlurParamBlock, ... |
| `cc0c84073a` | r4-field DM: 5 data name(s) (provisional) in src/Event/mt_evtMenu.c: gEvtMovePosWindowDescriptors, gEvtKubiRotWindowDescriptors, gEvtCameraMoveWindowDescriptors, gEvtWindowTarget, ... |
| `dff3d36bc2` | r4-field DM: 1 data name(s) (provisional) in include/Kosaka/k_vpad.h: gFldTalkModelSupplied |
| `5aa755cce6` | r4-field DM: 1 data name(s) (provisional) in include/h_cdvd.h: gHCdvdArchiveFsReady |
| `0e26bc5eb2` | r4-field DP3: 1 data name(s) (provisional) in src/Kosaka/Field/k_event.c: gFldDebugInstantKill |
| `7762e90d21` | r4-field DP4: 1 data name(s) (provisional) in src/Kosaka/Field/k_field.c: sSmapWindowOrigin |
| `e8f70d2ecf` | r4-field DM: 1 data name(s) (provisional) in include/Yajima/y_misc_internal.h: gYFollowerCombatOrder |
| `4989d9e28a` | r4-field DP6: 2 data name(s) (provisional) in include/Yajima/y_misc_internal.h: gYSmapStairsFound, gYSmapEscapeFound |
| `f53741645d` | r4-field DP6: 1 data name(s) (provisional) in src/Yajima/y_misc.c: gYFollower1HasCollected |
| `42c92e56e1` | r4-field DM: 3 data name(s) (provisional) in src/Yajima/y_misc.c: gYFollower2HasCollected, gYFollower3HasCollected, gYFollowerQueue |
| `303309bb29` | r4-field DP7: 4 data name(s) (provisional) in src/Yajima/y_timeLimit.c: sNameEntryUnused, sNameEntryUnused2A, sNameEntryUnused2B, sNameEntryUnused2C |
| `5229fc9ba0` | r4-field DH3: delete the unused extern s__field_script_reserve_xxx_006837af (k_event.h; no use anywhere; the address starts one byte before the party script path literal of sFldPartyScriptPaths) |
| `a90a2649e4` | r4-field DH4: merge the alias iGpffffb470 into sFldFpcCdvd (k_fldrc.c: one word at 0x007ce160; the three readers test sFldFpcCdvd == NULL) |
| `cd703f1d1c` | r4-field DH6: delete the unused extern D_00882204 (k_shadow.c; no use in the tree, bss) |
| `032b31a786` | r4-field DH7: K_Support_GetCurrentAreaName returns gFldAreaNames[72] / [73] instead of the externs D_00679A30 / D_00679A4A (rows 72 and 73 of the 26-byte table) |
| `7f6e3c5d7b` | r4-field DH10: delete the three tentative definitions LAB_00417fb0 / LAB_0041b798 / LAB_00425aec (Ghidra jump labels: instruction addresses inside Y_Misc / Y_StParts functions, no use) from y_misc.c and y_stparts.c |
| `2c26e155e7` | r4-field DH11: the blank-cell glyph of the name entry rows is the literal "\200\200" at its 16 uses (gp0xffffae24 deleted; tools/lit_accept.py: verify, link_report --explain, literal_audit and reloc_audit accept) |
| `01f7b9aa59` | r4-field DH2b: the seven event file path formats of evtPMBuildFilePaths / evtPMBuildHddFilePaths (DAT_006a0d70 / 0da0 / 0dd0 / 0e00 / 0e20 / 0e40 / 0e60) are literals at their uses (five HIGH rows + the two earlier MEDIUM literal rows); lit_accept: verify, link_report --explain, literal_audit, reloc_audit accept |
| `c3da8f8d78` | r4-field DH5b: 8 data name(s) (inferred) in src/Kosaka/Field/k_sceneDraw.c: sKskWindowColor0A, sKskWindowColor0B, sKskWindowColor1A, sKskWindowColor1B, ... |
| `0d14580490` | r4-field C1: FldReaperWork.halted is the scripted-sequence twin of paused; the K_FldUnit_SetEnemyPopHalted tag and registry line quote the field name (the odd traced values stay in the field's tag) |
| `e302001c17` | r4-field C2: EvtMovieSection / ScrContentEntry elementSize (one element; blob sections count 1), HbnHeader record-size words (version gates) and magic, FieldNpcFileHeader (the editor writes the same header) |
| `18aae4d886` | r4-field C3: EvtSceneInfo.pcControl / useCounterNo (retail menu labels and values), Y_UNIT_WORK_FIELDS enemyMode / unitSlot comments |
| `76ad17d115` | r4-field FM8: 10 provisional field renames (earlier reviewed MEDIUM rows) in earlier MEDIUM rows (EvtComuLvRandomJumpCommitPayload, EvtFieldObjAnimCommitPayload, EvtMessageCommitPayload) |
| `475ea32612` | Merge p3fes-complete 3ad50077b0 (batch updates before: r4-uicalpers) into a work branch |
| `40babfadcb` | r4-field: readability baseline lowered on the-batch merge (field_unk_touched 323 -> 190, field_unk_untouched 1097 -> 630, field_provisional 35 -> 149, data_placeholder 168 -> 100, data_provisional 12 -> 49) and docs/readability.md regenerated |
| `4c989c4405` | Merge branch 'p3fes-complete' into a work branch |

## Fields

### FH: HIGH renames (plain, no tag)

| group | struct.old | offset | new | note |
| --- | --- | --- | --- | --- |
| FH1 | `EvtMovieSection.unk04` | 0x4 | `elementSize` | copies: single declaration |
| FH2 | `MtEvtCustomEntry.unk_14` | 0x14 | `dataSize` | copies: MtEvtCustomEntry (mt_evtNode.h: the 0x14 word is a union with kind / value, which other entry types ... |
| FH2 | `EvtSceneKey.unk_02` | 0x2 | `sentinel` | copies: EvtSceneKey (mt_evtNode.h) only |
| FH2 | `EvtSceneInfo.unk_44` | 0x18 | `pcControl` | copies: EvtSceneInfo (mt_evtNode.h); evtEventViewer copies all 0x24 bytes into EvtEventWork.sceneInfo (twin: ... |
| FH2 | `EvtSceneInfo.unk_45` | 0x19 | `useCounterNo` | copies: EvtSceneInfo (mt_evtNode.h); EvtEventWork.sceneInfo is the same type |
| FH3 | `FldRootWork.unk_52` | 0x52 | `transitionFieldVariant` | copies: FldRootWork (k_field.h) only; same payload layouts: ComuFieldSeqReq (comuTimerSequence.h), ... |
| FH3 | `FldRootWork.unk_54` | 0x54 | `transitionAltMinorId` | copies: FldRootWork (k_field.h) only; same payload layouts as 0x52 |
| FH4 | `FldrcFieldConfig.reserved00` | 0x0 | `magic` | copies: single declaration; RETYPE u8[4] -> u32 (unread member: codegen neutral, MATCH-gate the units that ... |
| FH4 | `HbnHeader.unk_00` | 0x0 | `magic` | copies: single declaration |
| FH4 | `HbnHeader.unk_0c` | 0xc | `lightRecordSize` | copies: single declaration; RETYPE u8[4] -> u32 (unread member: codegen neutral, MATCH-gate the units that ... |
| FH4 | `HbnHeader.unk_14` | 0x14 | `pointRecordSize` | copies: single declaration; RETYPE u8[4] -> u32 (unread member: codegen neutral, MATCH-gate the units that ... |
| FH4 | `HbnHeader.unk_1c` | 0x1c | `pointAltRecordSize` | copies: single declaration; RETYPE u8[4] -> u32 (unread member: codegen neutral, MATCH-gate the units that ... |
| FH4 | `HbnHeader.unk_24` | 0x24 | `pointExtraRecordSize` | copies: single declaration; RETYPE u8[4] -> u32 (unread member: codegen neutral, MATCH-gate the units that ... |
| FH4 | `HbnHeader.unk_2c` | 0x2c | `pointExtendedRecordSize` | copies: single declaration; RETYPE u8[4] -> u32 (unread member: codegen neutral, MATCH-gate the units that ... |
| FH4 | `HbnHeader.unk_34` | 0x34 | `lightExtendedRecordSize` | copies: single declaration; RETYPE u8[4] -> u32 (unread member: codegen neutral, MATCH-gate the units that ... |
| FH4 | `HbnHeader.unk_3c` | 0x3c | `pointLateRecordSize` | copies: single declaration; RETYPE u8[4] -> u32 (unread member: codegen neutral, MATCH-gate the units that ... |
| FH4 | `HbnHeader.unk_44` | 0x44 | `pointFinalRecordSize` | copies: single declaration; RETYPE u8[4] -> u32 (unread member: codegen neutral, MATCH-gate the units that ... |
| FH5 | `ScrContentEntry.unk_04` | 0x4 | `elementSize` | copies: single declaration |
| FH6 | `YUnitWork.unk_02` | 0x2 | `enemyMode` | copies: YUnitWork and YNpcThinkWork are ONE field list (macro Y_UNIT_WORK_FIELDS, y_misc_internal.h:201): a ... |
| FH6 | `YUnitWork.unk_04` | 0x4 | `unitSlot` | copies: YUnitWork and YNpcThinkWork are ONE field list (macro Y_UNIT_WORK_FIELDS, y_misc_internal.h:201): a ... |
| FH6 | `YMarkerWork.unk_7d` | 0x7d | `wide` | copies: YMarkerWork / YMapFrameWork (same block, y_misc_internal.h:627 and :1002) |
| FH6 | `YTimerWork.unk_48` | 0x48 | `scaleBits` | copies: YTimerWork (y_misc_internal.h) only |
| FH6 | `YUnitData.unk_10c` | 0x10c | `facing` | copies: YUnitData (y_misc_internal.h) / FldUnitData (k_unit.h): same record, FldUnitData.facing |
| FH6 | `YUnitFxConfig.unk_16` | 0x16 | `turnFrames` | copies: YUnitFxConfig (y_misc_internal.h); the table sUnitFxConfigs |
| FH6 | `YNpcThinkWork.unk_02` | 0x2 | `enemyMode` | copies: YUnitWork and YNpcThinkWork are one field list (macro Y_UNIT_WORK_FIELDS, y_misc_internal.h): the ... |
| FH6 | `YNpcThinkWork.unk_04` | 0x4 | `unitSlot` | copies: YUnitWork and YNpcThinkWork are one field list (macro Y_UNIT_WORK_FIELDS, y_misc_internal.h): the ... |
| FH7 | `FieldNpcFileHeader.unk_00` | 0x0 | `magic` | copies: single declaration |
| FH7 | `FieldNpcFileHeader.unk_14` | 0x14 | `markerRecordSize` | copies: single declaration; RETYPE u8[4] -> u32 (unread member: codegen neutral, MATCH-gate the units that ... |

### FP + FM: PROVISIONAL field names (registry `config/field_sources.txt`, tag on every declaration)

FP = the R4-APPLY-field list, FM = the earlier reviewed MEDIUM rows (FM1 Event, FM2 Kosaka field, FM3 Scene, FM4 y_stparts, FM5 y_misc work, FM6 y_lmap, FM8 the three payload types whose r4-inventory rows were `stale`: the struct was renamed by r2-field T01).

| group | struct.old | offset | new | unsure (the doubt in the tag) |
| --- | --- | --- | --- | --- |
| FM1 | `MtEvtCustomEntry.unk_10` | 0x10 | `imageOffset` | the pointer sum in two functions is the only use: that the offset is relative to the primary image (not to the section) is read from the sum; 5 entries do not start with ... |
| FM1 | `EvtCutinSequenceEntry.values00` | 0x0 | `messageOffset` | the retail string labels the table 'gaibu Ref Table' (external reference), so the offsets may serve more than message records |
| FM1 | `EvtCutinSequenceEntry.idA` | 0xa | `npcModelIdA` | the row renames idA only (idB / idC stay as they are); 'npcModelId' is the reading of the streamed model type, not a name seen in the code |
| FM1 | `EvtCutinSequenceEntry.byteArr16` | 0x16 | `iconId` | the only reader passes the byte to a scene icon setter whose other callers pass 0, 1, 2, 0x11: the byte may be an icon / emote kind rather than an icon id |
| FM1 | `EvtCutinSequenceEntry.quads34` | 0x34 | `komaPacks` | the four halfwords are the file name selectors of one pack, so komaPacks is the role (one pack per entry), not the pack data |
| FM1 | `EvtEventWork.nodeNameColumn` | 0x20 | `pageColumnShift` | the second use (the node short name) shows the old name is half right: which of the two roles is the primary one is not settled |
| FM1 | `EvtEventWork.nodeNameRow` | 0x22 | `pageRowBase` | as pageColumnShift: the node-name use is the second role and which one is primary is not settled |
| FM1 | `EvtEventWork.wordEC` | 0xec | `blur2Active` | the word is written only and never read in the tree, so the name states what the writing case means, not a use; the blended block it tests is a never-written static (the ... |
| FM1 | `EvtEventWork.wordF0` | 0xf0 | `mblurActive` | the word is written only and never read in the tree, so the name states what the writing case means, not a use; the blended block it tests is a never-written static (the ... |
| FM1 | `EvtEventWork.wordF4` | 0xf4 | `dblurActive` | the word is written only and never read in the tree, so the name states what the writing case means, not a use; the blended block it tests is a never-written static (the ... |
| FM1 | `EvtEventWork.wordF8` | 0xf8 | `filterActive` | the word is written only and never read in the tree, so the name states what the writing case means, not a use; the blended block it tests is a never-written static (the ... |
| FM1 | `EvtEventWork.wordFC` | 0xfc | `mfilterActive` | the word is written only and never read in the tree, so the name states what the writing case means, not a use; the blended block it tests is a never-written static (the ... |
| FM1 | `EvtEventWork.word100` | 0x100 | `rblurActive` | the word is written only and never read in the tree, so the name states what the writing case means, not a use; the blended block it tests is a never-written static (the ... |
| FM1 | `EvtEventWork.word114` | 0x114 | `d3pSlotIndex` | the page it selects (12) has no handler in the tables, so the slot-index reading comes from the array access alone |
| FM1 | `EvtEventWork.word278` | 0x278 | `hblurActive` | the word is written only and never read in the tree, so the name states what the writing case means, not a use; the blended block it tests is a never-written static (the ... |
| FM1 | `EvtPMReaderWork.completionFlag` | 0x18 | `eventFlag` | it is an event-active flag raised while the event's files are loaded, not a completion flag; eventFlag is vague (the reviewer suggested eventActiveFlag) |
| FM1 | `EvtPayload00367190.word04` | 0x4 | `cameraSelection` | the page (slot 24) is never pushed, so no opener confirms the layout; EvtCameraMenuSelection is a layout of the page itself |
| FM1 | `EvtPayload00367190.half08` | 0x8 | `viewLength` | the page (slot 24) is never pushed, so no opener confirms the layout of the halfword |
| FM2 | `EncounterAreaData.unk_02` | 0x2 | `floorEnemyMinCount` | the word 'floorEnemyMinCount' (value 2 in the traced area records, no behaviour traced) |
| FM2 | `FldEvent.unk_10` | 0x10 | `heroDeathHandled` | the role is read from one place (the game-over start): it may be a game-over-started latch more than 'the death was handled' |
| FM2 | `FldEvent.unk_e8` | 0xe8 | `swingEffectStarted` | the role rests on two writes and one compare in the Answer swing path of scenario mode 1; whether other scenario modes use the word is unknown |
| FM2 | `FldUnit.unk_44` | 0x44 | `ownsModel` | one consumer only (Destroy): 1 reads as 'no longer held by the PC model cache', so ownsModel is the effect of the flag, not a name seen in the code |
| FM2 | `FldUnit.unk_17c` | 0x17c | `markerTask` | nothing in the recovered code stores a task there, so markerTask names the intent of the poll (the function rows are named ...MarkerTasksDone); the earlier proposal ... |
| FM3 | `ResrcType07.value104` | 0x104 | `followDistance` | one consumer: the distance-behind reading comes from the scale argument of the offset routine |
| FM3 | `ResrcType07.value10c` | 0x10c | `followResId` | one consumer: that the resource is 'followed' is the reading of the lookup |
| FM4 | `YIconWork.unk_128` | 0x128 | `depth` | the name word 'depth' (role read from the uses; no retail or traced witness of the values) |
| FM4 | `YMapMemberWork.unk_250` | 0x250 | `mode` | the name word 'mode' (role read from the uses; no retail or traced witness of the values) |
| FM4 | `YMapMemberWork.unk_251` | 0x251 | `reuseCfg` | the name word 'reuseCfg' (role read from the uses; no retail or traced witness of the values) |
| FM4 | `YMapMemberWork.unk_258` | 0x258 | `choiceMade` | the name word 'choiceMade' (role read from the uses; no retail or traced witness of the values) |
| FM4 | `YMapMemberWork.unk_49b` | 0x49b | `previousBlock` | the name word 'previousBlock' (role read from the uses; no retail or traced witness of the values) |
| FM4 | `YMapMemberWork.unk_49c` | 0x49c | `previousFloor` | the name word 'previousFloor' (role read from the uses; no retail or traced witness of the values) |
| FM4 | `YMapMemberWork.unk_950` | 0x950 | `scrollBarStep` | the name word 'scrollBarStep' (role read from the uses; no retail or traced witness of the values) |
| FM4 | `YStratumCfg.unk_ae` | 0xae | `previousBlock` | the name word 'previousBlock' (role read from the uses; no retail or traced witness of the values) |
| FM4 | `YStratumCfg.unk_af` | 0xaf | `newBlockFlag` | the name word 'newBlockFlag' (role read from the uses; no retail or traced witness of the values) |
| FM4 | `YStratumCfg.unk_b0` | 0xb0 | `leftBarDelay` | the name word 'leftBarDelay' (role read from the uses; no retail or traced witness of the values) |
| FM4 | `YStratumCfg.unk_b4` | 0xb4 | `rightBarDelay` | the name word 'rightBarDelay' (role read from the uses; no retail or traced witness of the values) |
| FM4 | `YUnitCtlWork.unk_07` | 0x7 | `alertTimer` | the name word 'alertTimer' (role read from the uses; no retail or traced witness of the values) |
| FM4 | `YUnitCtlWork.unk_08` | 0x8 | `chaseTimer` | the name word 'chaseTimer' (role read from the uses; no retail or traced witness of the values) |
| FM4 | `YUnitCtlWork.unk_44` | 0x44 | `targetDistance` | the name word 'targetDistance' (role read from the uses; no retail or traced witness of the values) |
| FM4 | `YUnitCtlWork.unk_50` | 0x50 | `goalPosition` | the name word 'goalPosition' (role read from the uses; no retail or traced witness of the values) |
| FM4 | `YUnitCtlWork.unk_60` | 0x60 | `wanderOrigin` | the name word 'wanderOrigin' (role read from the uses; no retail or traced witness of the values) |
| FM4 | `YUnitCtlWork.unk_6c` | 0x6c | `wanderTarget` | the name word 'wanderTarget' (role read from the uses; no retail or traced witness of the values) |
| FM4 | `YUnitFxConfig.unk_00` | 0x0 | `circleRadius` | the name word 'circleRadius' (role read from the uses; no retail or traced witness of the values) |
| FM4 | `YUnitFxConfig.unk_0c` | 0xc | `catchDistance` | the name word 'catchDistance' (role read from the uses; no retail or traced witness of the values) |
| FM4 | `YUnitFxWork.unk_06` | 0x6 | `round` | the name word 'round' (role read from the uses; no retail or traced witness of the values) |
| FM4 | `YUnitFxWork.unk_14` | 0x14 | `waiting` | the name word 'waiting' (role read from the uses; no retail or traced witness of the values) |
| FM4 | `YUnitFxWork.unk_16` | 0x16 | `waitFrames` | the name word 'waitFrames' (role read from the uses; no retail or traced witness of the values) |
| FM4 | `YUnitRadius.unk_04` | 0x4 | `detectRadius` | the meaning rests on callee arguments without parameter names: 'detect' is the reading of 'distance within which the target is noticed' |
| FM4 | `YUnitRadius.unk_08` | 0x8 | `wanderSpeed` | the name follows the callee's role (walk speed of a kind-0 point) and the steps it is used in; no unit of the value was recorded |
| FM4 | `YUnitRadius.unk_0c` | 0xc | `chaseSpeed` | as wanderSpeed: the name follows the callee's role (walk speed of a kind-0 point) and the pursuit steps |
| FM4 | `YUnitRadius.unk_24` | 0x24 | `alertDelayFrames` | the name word 'alertDelayFrames' (role read from the uses; no retail or traced witness of the values) |
| FM4 | `YUnitRadius.unk_28` | 0x28 | `chaseWaitFrames` | the name word 'chaseWaitFrames' (role read from the uses; no retail or traced witness of the values) |
| FM4 | `YTimerWork.stopTime` | 0x58 | `lastTickFrame` | the name 'stopTime' says stop; the word is the frame of the last one-second step, and the freeze code reuses it (the value is saved relative to it) |
| FM5 | `YNpcThinkWork.unk_41` | 0x41 | `enemyDetectDisabled` | the name word 'enemyDetectDisabled' (role read from the uses; no retail or traced witness of the values) |
| FM5 | `YNpcThinkWork.unk_100` | 0x100 | `exploreDirection` | the name word 'exploreDirection' (role read from the uses; no retail or traced witness of the values) |
| FM5 | `YNpcThinkWork.unk_1219` | 0x1219 | `soloBattleFoeRow` | the name word 'soloBattleFoeRow' (role read from the uses; no retail or traced witness of the values) |
| FM5 | `YNpcThinkWork.unk_1222` | 0x1222 | `chestSighted` | the name word 'chestSighted' (role read from the uses; no retail or traced witness of the values) |
| FM5 | `YNpcThinkWork.unk_1226` | 0x1226 | `targetSlot` | the name word 'targetSlot' (role read from the uses; no retail or traced witness of the values) |
| FM5 | `YNpcThinkWork.unk_1228` | 0x1228 | `nearestMarkerPosition` | the name word 'nearestMarkerPosition' (role read from the uses; no retail or traced witness of the values) |
| FM5 | `YNpcThinkWork.unk_1235` | 0x1235 | `routeViaStairs` | the name word 'routeViaStairs' (role read from the uses; no retail or traced witness of the values) |
| FM5 | `YNpcThinkWork.unk_1237` | 0x1237 | `aidStep` | the name word 'aidStep' (role read from the uses; no retail or traced witness of the values) |
| FM5 | `YNpcThinkWork.unk_123b` | 0x123b | `cureWaitFrames` | the name word 'cureWaitFrames' (role read from the uses; no retail or traced witness of the values) |
| FM5 | `YSmapDrawWork.unk_9fc` | 0x9fc | `enemyPulseFrame` | the name word 'enemyPulseFrame' (role read from the uses; no retail or traced witness of the values) |
| FM5 | `YSmapDrawWork.unk_b08` | 0xb08 | `teleportColumn` | the name word 'teleportColumn' (role read from the uses; no retail or traced witness of the values) |
| FM5 | `YSmapDrawWork.unk_b09` | 0xb09 | `teleportRow` | the name word 'teleportRow' (role read from the uses; no retail or traced witness of the values) |
| FM5 | `YSmapDrawWork.unk_b0b` | 0xb0b | `stairsEntranceColumn` | the name word 'stairsEntranceColumn' (role read from the uses; no retail or traced witness of the values) |
| FM5 | `YSmapDrawWork.unk_b0c` | 0xb0c | `stairsEntranceRow` | the name word 'stairsEntranceRow' (role read from the uses; no retail or traced witness of the values) |
| FM5 | `YSmapDrawWork.unk_b28` | 0xb28 | `visibleCells` | the name word 'visibleCells' (role read from the uses; no retail or traced witness of the values) |
| FM5 | `YSmapDrawWork.unk_ba4` | 0xba4 | `focusPosition` | the name word 'focusPosition' (role read from the uses; no retail or traced witness of the values) |
| FM5 | `YSpriteWork.unk_140` | 0x140 | `flip` | the name word 'flip' (role read from the uses; no retail or traced witness of the values) |
| FM5 | `YSpriteWork.unk_14c` | 0x14c | `scale` | the name word 'scale' (role read from the uses; no retail or traced witness of the values) |
| FM5 | `YUnitWork.unk_41` | 0x41 | `enemyDetectDisabled` | the name word 'enemyDetectDisabled' (role read from the uses; no retail or traced witness of the values) |
| FM5 | `YUnitWork.unk_100` | 0x100 | `exploreDirection` | the name word 'exploreDirection' (role read from the uses; no retail or traced witness of the values) |
| FM5 | `YUnitWork.unk_1219` | 0x1219 | `soloBattleFoeRow` | the name word 'soloBattleFoeRow' (role read from the uses; no retail or traced witness of the values) |
| FM5 | `YUnitWork.unk_1222` | 0x1222 | `chestSighted` | the name word 'chestSighted' (role read from the uses; no retail or traced witness of the values) |
| FM5 | `YUnitWork.unk_1226` | 0x1226 | `targetSlot` | the name word 'targetSlot' (role read from the uses; no retail or traced witness of the values) |
| FM5 | `YUnitWork.unk_1228` | 0x1228 | `nearestMarkerPosition` | the name word 'nearestMarkerPosition' (role read from the uses; no retail or traced witness of the values) |
| FM5 | `YUnitWork.unk_1235` | 0x1235 | `routeViaStairs` | the name word 'routeViaStairs' (role read from the uses; no retail or traced witness of the values) |
| FM5 | `YUnitWork.unk_1237` | 0x1237 | `aidStep` | the name word 'aidStep' (role read from the uses; no retail or traced witness of the values) |
| FM5 | `YUnitWork.unk_123b` | 0x123b | `cureWaitFrames` | the name word 'cureWaitFrames' (role read from the uses; no retail or traced witness of the values) |
| FM6 | `YLmapMenuWork.unk_160` | 0x160 | `slideInFrame` | the name word 'slideInFrame' (role read from the uses; no retail or traced witness of the values) |
| FM6 | `YScrCmdState.unk_06` | 0x6 | `moveTarget` | the name word 'moveTarget' (role read from the uses; no retail or traced witness of the values) |
| FM6 | `YScrCmdState.phase` | 0x8 | `moveDone` | 'moveDone' is read from one script command and the move task; the 0 / 1 values were not traced |
| FM8 | `EvtComuLvRandomJumpCommitPayload.half00` | 0x0 | `jumpComuLv` | which halfword is the comuLv-weighted frame is read from the order of the row labels, no node was played |
| FM8 | `EvtComuLvRandomJumpCommitPayload.half02` | 0x2 | `jumpElse` | which halfword is the comuLv-weighted frame is read from the order of the row labels, no node was played |
| FM8 | `EvtFieldObjAnimCommitPayload.byte04` | 0x4 | `motionNo` | the order of the labels against the payload words is not unambiguous in the shared draw rows; the last three names are label readings |
| FM8 | `EvtFieldObjAnimCommitPayload.byte05` | 0x5 | `loop` | the order of the labels against the payload words is not unambiguous in the shared draw rows; the last three names are label readings |
| FM8 | `EvtFieldObjAnimCommitPayload.half06` | 0x6 | `hokanNo` | the order of the labels against the payload words is not unambiguous in the shared draw rows; the last three names are label readings |
| FM8 | `EvtFieldObjAnimCommitPayload.half08` | 0x8 | `offsetNo` | the order of the labels against the payload words is not unambiguous in the shared draw rows; the last three names are label readings |
| FM8 | `EvtFieldObjAnimCommitPayload.half0a` | 0xa | `speed` | the order of the labels against the payload words is not unambiguous in the shared draw rows; the last three names are label readings |
| FM8 | `EvtMessageCommitPayload.half00` | 0x0 | `recordAndLink` | recordAndLink names two packed values in one halfword; source / displayType follow the editor row labels |
| FM8 | `EvtMessageCommitPayload.byte05` | 0x5 | `source` | recordAndLink names two packed values in one halfword; source / displayType follow the editor row labels |
| FM8 | `EvtMessageCommitPayload.byte06` | 0x6 | `displayType` | recordAndLink names two packed values in one halfword; source / displayType follow the editor row labels |
| FP1 | `EvtSceneFile.unk_00` | 0x0 | `fileNo` | no code reads it; the data only shows a 1-based ordinal, so `fileNo` vs an index or id is the wording |
| FP2 | `Field.unk_10d4` | 0x10d4 | `unitTasksPc` | no writer anywhere in the tree and never non-zero in the 159 field-trace runs the proposer logged, so which task kind is stored per unit is unknown; the PC / EC split is ... |
| FP2 | `Field.unk_10e4` | 0x10e4 | `unitTasksEc` | as unitTasksPc: the task kind and the per-enemy indexing are inferred from the array sizes only |
| FP3 | `FldReaperWork.unk_08` | 0x8 | `halted` | r2-field logged odd whole-word values (0x15, 0x2e, 0x20015) in Tartarus runs: either its object window followed a freed work block (r4-field read it as misaligned) or a ... |
| FP4 | `YScrCmdState.unk_0a` | 0xa | `queuedPlaceId` | no shipped script calls command 206 and no trace ran it, so the value range is not observed |
| FP4 | `YMapMemberWork.unk_252` | 0x252 | `exitFrameCount` | the 20-frame hold has no visible purpose (the entry script runs meanwhile); `exit` follows the task stopping |
| FP4 | `YMapMemberWork.unk_254` | 0x254 | `visibleSlotCount` | what slotFlag 1 / 2 mean in the scripts is unnamed; blockCount counts the same slots but is forced to slotCount when that is 6, this counter is not |
| FP4 | `YMapMemberWork.unk_499` | 0x499 | `markerFromBlock` | the same value is kept in previousBlock (0x49b): this pair feeds the slide animation, previousBlock / previousFloor is the comparison key; `marker` is the sprite at cell ... |
| FP4 | `YMapMemberWork.unk_49a` | 0x49a | `markerToBlock` | as markerFromBlock |
| FP4 | `YStratumCfg.unk_ac` | 0xac | `screenMode` | it is a copy of the mode argument stored in YMapMemberWork.mode (itself a provisional name); 0 / 1 = block tabs / floor list is read from the two branches |
| FP4 | `YStratumCfg.unk_b8` | 0xb8 | `listRowsDelay` | which sprite cell the delay was meant for is read from the loop it gates |
| FP4 | `YStratumCfg.unk_bc` | 0xbc | `scrollBarDelay` | the three cells are called a scroll bar from the listCount > 6 condition and scrollBarStep; no picture was taken |
| FP4 | `YStratumCfg.unk_c0` | 0xc0 | `tabDelayStep` | nothing ever writes a non-zero value (the cfg block starts zeroed), so every delay is 0 on this path; the name follows the multiplication only |
| FP4 | `YStratumCfg.unk_c4` | 0xc4 | `blockTabsDelay` | which tabs are meant is read from the loop it gates |
| FP4 | `YTimerWork.unk_5c` | 0x5c | `frozenElapsedFrames` | the type is s8 (frames beyond 127 would wrap; the step is at 30 so it never does); depends on the role of lastTickFrame (itself a provisional name) |
| FP4 | `YUnitCtlWork.unk_34` | 0x34 | `stairsBlockCellPosition` | four loops store it and the last match wins; the 5-frame turn is the only reader |
| FP4 | `YUnitFxConfig.unk_14` | 0x14 | `postIconWaitFrames` | the sequence of the found-phases is read from the code; no picture of the scene |
| FP4 | `YUnitFxConfig.unk_18` | 0x18 | `beatFrames` | only the two waits name it; `beat` is a wording for a short pause |
| FP4 | `YUnitFxWork.unk_18` | 0x18 | `queuedPointCount` | nothing consumes the count (read-modify-write only): under the project ruling for write-only fields this could be spelled unused0018; kept as a name because the increment ... |
| FP5 | `YNameEntryWork.unk_1c30` | 0x1c30 | `idleFrames` | the 90-frame pulse restart is the only consumer; the name entry screen is not part of any traced route |
| FP5 | `YNameEntryWork.unk_1c34` | 0x1c34 | `rowTransitionMode` | the two-rows-of-eight name box is read from the cursor thresholds; no picture of the screen |

### FU: pad_ / unused / raw_ (resolved spellings: no tag, no registry line)

| group | pad_ | unused | raw_ | structs |
| --- | ---: | ---: | ---: | --- |
| FU1 | 24 | 3 | 0 | EvtCustomDialogTaskWork, EvtCustomGiveRecord, EvtCustomItemChoices, EvtCustomMessageTaskWork, EvtCustomModelWork, ... |
| FU2 | 5 | 0 | 1 | EvtCutinSequenceEntry, EvtCutinSequenceTable |
| FU3 | 1 | 0 | 0 | EvtMenuIconDesc |
| FU4 | 9 | 0 | 0 | EvtMessageCard, EvtMessageWork |
| FU5 | 2 | 4 | 0 | EvtCustomRecord, EvtLightBurst, EvtRenderFrame, SceneLightSlot |
| FU6 | 56 | 90 | 46 | EvtAgeruPresentPayload, EvtAnimParamsRowPayload, EvtAttachModelCommitPayload, EvtCardEffectCommitPayload, EvtChildBlock48, ... |
| FU7 | 9 | 2 | 0 | DungeonMdlData, DungeonNode, DungeonNodeFadeWork, DungeonPatternCell, FldDungeon |
| FU8 | 1 | 5 | 0 | EncountTable, EncounterAreaData, EncounterGroupEntry |
| FU9 | 2 | 0 | 0 | FldEvent |
| FU10 | 13 | 1 | 0 | Field, FieldDungeonCell, FldHitRecord, FldPackHeader, FldPackRecord, ... |
| FU11 | 5 | 0 | 0 | FieldRuntimeResourceNode, FieldRuntimeTaskNode |
| FU12 | 2 | 0 | 0 | CmrFile, FldCameraRuntimeCmr |
| FU13 | 1 | 0 | 0 | FldFilterWork |
| FU14 | 0 | 1 | 0 | CollisCtl |
| FU15 | 3 | 0 | 0 | FldObject, FldObjectWork |
| FU16 | 5 | 0 | 0 | FldrcFieldConfig, FldrcModelRec, FldrcPayload, HbnPoint |
| FU17 | 1 | 2 | 0 | FldShadowField, FldShadowMap |
| FU18 | 4 | 1 | 0 | FldEnemyMaterialAnimWork, FldUnit, FldUnitData, FldUnitStatusWork |
| FU19 | 1 | 0 | 0 | KClumpMaterialNode |
| FU20 | 6 | 2 | 0 | FldDungeonFloorData, FldModelDescriptor, FldNpcDef |
| FU21 | 1 | 0 | 0 | KWindowColorData |
| FU22 | 1 | 0 | 0 | MtScene |
| FU23 | 20 | 0 | 0 | MtSceneCurve, Resrc, ResrcEffect, ResrcFootsteps, ResrcModelChar, ... |
| FU24 | 5 | 0 | 0 | ScrHeader, ScrLblPrcd |
| FU25 | 0 | 1 | 0 | ScrComuEventReq |
| FU26 | 10 | 37 | 0 | FclCmbEffCameraRes, FclCmbEffVertex, NmlistManager, NmlistNode, YIconWork, ... |
| FU27 | 0 | 1 | 0 | YNameEntryWork |
| FU28 | 9 | 0 | 0 | MtEvtMain, MtEvtResEntry |
| FU29 | 1 | 0 | 0 | EvtMenuResource |
| FU30 | 2 | 0 | 0 | EvtMiscWork |
| FU31 | 4 | 0 | 0 | MtMiscMovieEntry, MtMiscMovieList |
| FU32 | 1 | 0 | 0 | RuntimeControllerWork |
| FU33 | 2 | 2 | 0 | DungeonModelFadeWork, FieldSequenceData, SocialLinkSequenceData, TransWallCtlWork |
| FU34 | 1 | 0 | 0 | FldMarkerListNode |
| FU35 | 1 | 0 | 0 |  |
| FU36 | 17 | 0 | 0 | FldFrameAtomic, FldFrameAtomicQuery, FldFrameCollisionTriangle, FldFrameGeometry, FldFrameMaterialIndex, ... |
| FU37 | 1 | 0 | 0 | FldrcLightParam |
| FU38 | 2 | 0 | 0 | KWindowRenderData |
| FU39 | 6 | 0 | 0 | FldShadowProjectionWork, FldShadowRenderTex, FldShadowTriangle |
| FU40 | 1 | 0 | 0 | FieldPlaceWork |
| FU41 | 1 | 0 | 0 | RmdFadeWork |
| FU42 | 3 | 0 | 0 | FldShadowProjectionTail |
| FU43 | 8 | 0 | 0 | RuntimeCameraState, RuntimeColorWork, RuntimePathHeader, RuntimePathParams |
| FU44 | 15 | 8 | 0 | YBoxFillWork, YLmapMenuAnim, YLmapMenuEntry, YLmapMenuWork, YLmapProcWork |
| FU45 | 1 | 1 | 0 | YNameEntryLauncher |
| total | 263 | 161 | 47 | 45 groups, 471 plan entries |

## Data

| group | address | was | now | class | file of the tag / run |
| --- | --- | --- | --- | --- | --- |
| DH1 | 009589e0 | `DAT_009589e0` | `sEvtWeightedPickEntries` | inferred | `src/Event/mt_evtMisc.c` |
| DH2 | 006a0ef0 | `DAT_006a0ef0` | `sFunctionCurveDefaultX` | inferred | `src/Event/mt_misc.c` |
| DH2 | 006a0f00 | `DAT_006a0f00` | `sFunctionCurveDefaultY` | inferred | `src/Event/mt_misc.c` |
| DH2 | 006a0f10 | `DAT_006a0f10` | `sFunctionCurveTexts` | provisional | `src/Event/mt_misc.c` |
| DH5 | 007cc14c | `gp0xffff945c` | `sKskWindowQuadColor` | provisional | `src/Kosaka/Field/k_sceneDraw.c` |
| DH5 | 007cc1b0 | `gp0xffff94c0` | `sKskCursorBarColor` | provisional | `src/Kosaka/Field/k_sceneDraw.c` |
| DH5 | 007ce140 | `uGpffffb450` | `sKskListL2HoldFrames` | inferred | `src/Kosaka/Field/k_sceneDraw.c` |
| DH5 | 007ce144 | `uGpffffb454` | `sKskListR2HoldFrames` | inferred | `src/Kosaka/Field/k_sceneDraw.c` |
| DH5b | 007cc150 | `gp0xffff9460` | `sKskWindowColor0A` | inferred | `src/Kosaka/Field/k_sceneDraw.c` |
| DH5b | 007cc154 | `gp0xffff9464` | `sKskWindowColor0B` | inferred | `src/Kosaka/Field/k_sceneDraw.c` |
| DH5b | 007cc158 | `gp0xffff9468` | `sKskWindowColor1A` | inferred | `src/Kosaka/Field/k_sceneDraw.c` |
| DH5b | 007cc15c | `gp0xffff946c` | `sKskWindowColor1B` | inferred | `src/Kosaka/Field/k_sceneDraw.c` |
| DH5b | 007cc160 | `gp0xffff9470` | `sKskWindowColor2A` | inferred | `src/Kosaka/Field/k_sceneDraw.c` |
| DH5b | 007cc164 | `gp0xffff9474` | `sKskWindowColor2B` | inferred | `src/Kosaka/Field/k_sceneDraw.c` |
| DH5b | 007cc168 | `gp0xffff9478` | `sKskWindowColor3A` | inferred | `src/Kosaka/Field/k_sceneDraw.c` |
| DH5b | 007cc16c | `gp0xffff947c` | `sKskWindowColor3B` | inferred | `src/Kosaka/Field/k_sceneDraw.c` |
| DH8 | 006a2dc8 | `DAT_006a2dc8` | `sSegmentHeadingReference` | inferred | `src/Scene/mt_scene.c` |
| DH9 | 006a2ee8 | `DAT_006a2ee8` | `sOffsetPointAxisX` | inferred | `src/Scene/mt_sceneFunc.c` |
| DH9 | 006a2ef8 | `DAT_006a2ef8` | `sOffsetPointAxisY` | inferred | `src/Scene/mt_sceneFunc.c` |
| DH9 | 006a2f08 | `DAT_006a2f08` | `sOffsetPointAxisZ` | inferred | `src/Scene/mt_sceneFunc.c` |
| DH9 | 006a2f48 | `DAT_006a2f48` | `sDirectionYawReference` | inferred | `src/Scene/mt_sceneFunc.c` |
| DM | 007ce618 | `DAT_007ce618` | `gEvtDebugKeysEnabled` | provisional | `src/Event/mt_evtCustomEvent.c` |
| DM | 00958440 | `D_00958440` | `gEvtMotionLerpResult` | provisional | `src/Event/mt_evtMain.c` |
| DM | 006a06b0 | `DAT_006a06b0` | `gEvtMovePosWindowDescriptors` | provisional | `src/Event/mt_evtMenu.c` |
| DM | 006a06d0 | `DAT_006a06d0` | `gEvtKubiRotWindowDescriptors` | provisional | `src/Event/mt_evtMenu.c` |
| DM | 006a06f0 | `DAT_006a06f0` | `gEvtCameraMoveWindowDescriptors` | provisional | `src/Event/mt_evtMenu.c` |
| DM | 00958890 | `DAT_00958890` | `gEvtWindowTarget` | provisional | `src/Event/mt_evtMenu.c` |
| DM | 009588a0 | `DAT_009588a0` | `gEvtWindowPosition` | provisional | `src/Event/mt_evtMenu.c` |
| DM | 007ce2c0 | `D_007CE2C0` | `gFldTalkModelSupplied` | provisional | `include/Kosaka/k_vpad.h` |
| DM | 007cdf38 | `D_007CDF38` | `gHCdvdArchiveFsReady` | provisional | `include/h_cdvd.h` |
| DM | 007ce6d0 | `DAT_007ce6d0` | `gYFollower2HasCollected` | provisional | `src/Yajima/y_misc.c` |
| DM | 007ce6d4 | `DAT_007ce6d4` | `gYFollower3HasCollected` | provisional | `src/Yajima/y_misc.c` |
| DM | 007ce6e8 | `DAT_007ce6e8` | `gYFollowerQueue` | provisional | `src/Yajima/y_misc.c` |
| DM | 007cdb10 | `DAT_007cdb10` | `gYFollowerCombatOrder` | provisional | `include/Yajima/y_misc_internal.h` |
| DP1 | 007ce5e8 | `pGpffffb8f8` | `sEvtPcControlModel` | provisional | `src/Event/mt_evtMain.c` |
| DP1 | 007ce5ec | `uGpffffb8fc` | `sEvtPcControlModelResId` | provisional | `src/Event/mt_evtMain.c` |
| DP1 | 00958470 | `DAT_00958470` | `sEvtBlur2ParamBlock` | provisional | `src/Event/mt_evtMain.c` |
| DP1 | 009584a4 | `DAT_009584a4` | `sEvtMBlurParamBlock` | provisional | `src/Event/mt_evtMain.c` |
| DP1 | 009584d0 | `DAT_009584d0` | `sEvtFilterParamBlock` | provisional | `src/Event/mt_evtMain.c` |
| DP1 | 009584fc | `DAT_009584fc` | `sEvtMFilterParamBlock` | provisional | `src/Event/mt_evtMain.c` |
| DP1 | 0095852c | `DAT_0095852c` | `sEvtDBlurParamBlock` | provisional | `src/Event/mt_evtMain.c` |
| DP1 | 0095855c | `DAT_0095855c` | `sEvtRBlurParamBlock` | provisional | `src/Event/mt_evtMain.c` |
| DP1 | 00958580 | `DAT_00958580` | `sEvtHBlurParamBlock` | provisional | `src/Event/mt_evtMain.c` |
| DP2 | 007ce610 | `iGpffffb920` | `sEvtLightBurstRowCount` | provisional | `src/Event/mt_evtMisc.c` |
| DP3 | 007ce210 | `D_007CE210` | `gFldDebugInstantKill` | provisional | `src/Kosaka/Field/k_event.c` |
| DP4 | 007cc2a0 | `vGpffff95b0` | `sSmapWindowOrigin` | provisional | `src/Kosaka/Field/k_field.c` |
| DP5 | 006a2ed8 | `DAT_006a2ed8` | `sOffsetPointForward` | provisional | `src/Scene/mt_sceneFunc.c` |
| DP5 | 0095b000 | `DAT_0095b000` | `gMtSceneIconEffectFiles` | provisional | `src/Scene/mt_sceneFunc.c` |
| DP6 | 007ce6cc | `DAT_007ce6cc` | `gYFollower1HasCollected` | provisional | `src/Yajima/y_misc.c` |
| DP6 | 007ce6c4 | `DAT_007ce6c4` | `gYSmapStairsFound` | provisional | `include/Yajima/y_misc_internal.h` |
| DP6 | 007ce6c8 | `DAT_007ce6c8` | `gYSmapEscapeFound` | provisional | `include/Yajima/y_misc_internal.h` |
| DP7 | 007ce70c | `DAT_007ce70c` | `sNameEntryUnused` | provisional | `src/Yajima/y_timeLimit.c` |
| DP7 | 0095c258 | `DAT_0095c258` | `sNameEntryUnused2A` | provisional | `src/Yajima/y_timeLimit.c` |
| DP7 | 0095c25c | `DAT_0095c25c` | `sNameEntryUnused2B` | provisional | `src/Yajima/y_timeLimit.c` |
| DP7 | 0095c260 | `DAT_0095c260` | `sNameEntryUnused2C` | provisional | `src/Yajima/y_timeLimit.c` |

## Skipped, changed or left for later (and why)

| row(s) | what | reason |
| --- | --- | --- |
| TT `FldFrameResourceCollision.unk_00 + unk_04` and the two FU36 rows | one edit: `u8 pad_0000[8]; void* collisionWorld;` | the two pointer-typed members are a layout gap (a pad must not be a pointer): the FU36 rows `pad_0000` / `pad_0004` are the same bytes, so they are not applied separately. Full verify: 0 differences |
| TT `YScrUnk -> FldUnit*` | applied, `YScrUnk` deleted | `Y_Misc_ScrCmd_GET_OPENED_BOX_KIND` reads `heldItemId` / `heldItemAmount` of the unit; byte-identical. Its provisional tag and registry line (which quoted `YScrUnk.unk_1aa / unk_1ac`) were rewritten to the FldUnit members (still provisional: what 0xfb5 and bit 0 stand for on an opened object is unknown) |
| FU35 `(anon@k_fldFilter.c:404).reserved_0c`, FU36 `(anon@k_fldFrame.c:2423).reserved` | by hand | libclang names no owner for a function-local anonymous struct (`scratch`, `resources`): `u8 pad_000c[4]` / `u32 pad_0030`; neither member is used |
| FU6 `ResrcMenuPayload.unk_00` / `unk_20` (nested anonymous structs `ambient`) | by hand: `raw_0100[0x2c]` (the `effect` view overlays it) and `pad_014c[4]` | `rename_fields.py` refuses the struct: its anonymous `effect` and `ambient` records repeat `colour` / `extra` / `block`, which its duplicate-member check reads as one record |
| FU33 `FieldSequenceData.unk_06 -> unused0006` | superseded at the merge | r4-uicalpers named the word `fieldVariant` (the same payload word as my FH3 `FldRootWork.transitionFieldVariant`): theirs kept at the conflict, my `unused0006` conversion dropped |
| DH5 `sKskWindowColors[4][2]` (row: "keep eight symbols if the array form leaves gp-relative addressing") | the eight objects `sKskWindowColor0A` .. `3B` (HIGH, inferred) | the array form was tried: `K_SceneDraw_UpdateKskListBoxTask` (0x001a2a80) became MISMATCH (3,076 normalized-diff lines: a 32-byte object is not small data). `sKskWindowQuadColor` / `sKskCursorBarColor` (the MEDIUM rows D1946 / D1955) are provisional |
| DH2 the seven file path formats of mt_misc.c (`DAT_006a0d70 .. 0e60`: five HIGH rows + the earlier MEDIUM rows D1902 / D1905) | literals at their uses (`lit_accept.py`: verify, link_report --explain, literal_audit, reloc_audit accept) | the tool only qualifies `extern char X[]` with a plain use: the `u8 [0x20]` externs became `char []` and the `&X` uses `X` first (codegen identical), then the tool inlined all seven and removed the externs |
| DH11 `gp0xffffae24` -> `"\200\200"` | literal at its 16 uses | accepted by `lit_accept.py` (the literal stays in small data) |
| DH12 (the C3 row "delete dead externs") | 40 lines deleted in `src/rw/rpusrdat.c`, `rprandom.c`, `rpworld.c`, `rtanim.c` | the list named rtanim.c only: the same ten dead `extern u32 DAT_...` lines (the follower / smap flags, `DAT_007ce6e8` = gYFollowerQueue, `DAT_007ce70c` and the three name entry words `DAT_0095c258 / 5c / 60`) sit in all four vendor files; left alone the data renames would have rewritten them to `extern u32 gYSmapStairsFound;` etc. (no use anywhere) |
| DH4 `iGpffffb470` | merged into `sFldFpcCdvd` | the three readers test `sFldFpcCdvd == NULL`; byte-identical |
| DH7 `D_00679A30` / `D_00679A4A` | `gFldAreaNames[72]` / `[73]` | MATCH, reloc_audit accepts |
| DH10 the three `LAB_` tentative definitions | deleted | MATCH and the final `ninja` checksum OK (see Gates): the unit's .bss does not shrink |
| DM `D_007CE2C0` (`gFldTalkModelSupplied`) and `D_007CDF38` (`gHCdvdArchiveFsReady`) | declared once in an owner header (`Kosaka/k_vpad.h` next to the `K_FldFBN_*` prototypes, `h_cdvd.h`), the externs of the two units removed | `name_audit --gate` refuses a named extern object declared in the .c files of two units ("no owner header"); `h_cdvd.c` is an engine unit (one extern line removed there) |
| D1906 `DAT_006a0ef0 -> sFunctionCurveBase` (earlier MEDIUM) | not applied | superseded by the HIGH row DH2 `sFunctionCurveDefaultX` (the list's own ADDED ROW) |
| S2080 `EvtNode.byte22 -> targetMode` (earlier MEDIUM) | not applied | the reviewer (w4rev-evtedit) found it is only the SLIGHT view of a byte that is also the path apply mode and the pack model index: "NO struct-wide rename" |
| F1247 `FldUnit.unk_17c -> fadeTask` | applied as `markerTask` | the review's own note (r2rev-field): the function rows are named `...MarkerTasksDone` and nothing stores a fade task there |
| S2298 / S2300 / S2302 (stale in the inventory: structs `EvtPayload00368440 / 00368830 / 00368CB0`) | applied under the current struct names (FM8: ten fields) | r2-field T01 renamed them (`EvtComuLvRandomJumpCommitPayload`, `EvtFieldObjAnimCommitPayload`, `EvtMessageCommitPayload`; checked in commit 2351d512e3): the rows are MEDIUM and the members still `half00` / `byte04` ... |
| stale / superseded earlier MEDIUM rows not applied | S2161 `EvtEventWork.word12c` (tree name differs), S2168 `YSmapDrawWork.startColumn / startRow / startPos`, S2169 `YUnitWork 0x18` (`pad_0018` now, the review's `enemyTargetPc` exists as `enemyPaused` / `enemyTargetPc` precedent), S2265-S2267 `EncounterMapData` (offsets inside `areas`), S2240 / S2241 / S2353 / S2354 (`YSmapCfg` is `YStratumCfg`: `unk_ac` is FP4 `screenMode`, `unk_ae` is `previousBlock` F1442), S2183-S2185, S2194 (data renamed since), S2361 `YUnitRadius` (a struct + global rename the review did not put in the list) | nothing to apply |
| write-only existing-name flags `EvtEventWork.blur2Active` ... `hblurActive` (S2072-S2079) | applied provisional as the rows say | these seven fields are written and never read: the 12/11 ruling for `unk_` fields would make them `unusedXXXX`; the rows are renames of existing names, so the `unsure` text says "written only, never read" and the parent can convert them (`rename_fields.py` entry per field) |
| macro twins | one edit per member in `Y_UNIT_WORK_FIELDS`, an entry per struct (`YUnitWork` + `YNpcThinkWork`) | as the list's note 1; the tag is one `/* Provisional name: .. */` before the backslash, two registry lines |

## Differences from the review

* Texts: the rows' `why / unsure / missing` went in as written, with the old spellings replaced by the final names (`stopTime -> lastTickFrame`, `unk_250 -> mode`, `D_00958440 -> gEvtMotionLerpResult`, `work->wordEC -> work->blur2Active`, ...);
  `YStratumCfg.screenMode`'s unsure (which said `mode` was pending in another batch), `YTimerWork.frozenElapsedFrames`' ("a reviewed MEDIUM name is pending") and `YMapMemberWork.markerFromBlock`'s were reworded to say the other field is provisional / applied.
* The earlier MEDIUM rows had no `unsure` / `missing` text: they were drafted (see Method). `YUnitWork` / `YNpcThinkWork.enemyDetectDisabled` carries the alias reservation of the review (the same byte is `YUnitCtlWork.detectDisabled`, HIGH) in its `unsure`.
* Five function registry lines + tags that quoted renamed fields (`Y_Misc_FindSmapStairsEntrance`, `Y_Misc_UpdateFollowerAid`, `Y_StParts_GetFollowerAidTarget`, `K_FldUnit_ArePcMarkerTasksDone`, `Y_Misc_ScrCmd_GET_OPENED_BOX_KIND`) and `K_FldUnit_SetEnemyPopHalted` (C1 row) were respelled together (registry line AND tag), as r3-low did.
* No name, class or confidence of the list was changed otherwise. FP names are all provisional (21), FH all plain (28).

## Ratchet and counts

`tools/readability.py` after the-batch merge, before -> after this batch (`--update` committed): `field_unk_touched` 323 -> 190, `field_unk_untouched` 1,097 -> 630, `field_provisional` 35 -> 149 (+114 = 21 FP + 93 FM,
62 FM + the 21 FP rows convert `unk_` fields; the 31 FM rows that rename an existing name (21 S rows + the 10 of FM8) only raise unit-level warnings: the total / area caps pass), `data_provisional` 12 -> 49 (+37), `data_placeholder` 168 -> 100, `data_addr_named` 8 -> 2.
`field_pad_touched` 1 and `field_unused_touched` 1 are unchanged / lower (the census counts only READS of a `pad_` / `raw_` / `unused` member): **none of the 474 conversions is read**, so no conversion was skipped for a read and no `--adopt` was needed
(the list's note 2 predates the read / write rule). Save pass-through words (a struct whose address goes to `SAVE_CHUNK` / `memcpy`): none of this batch's conversions is one (the census lists no converted member as read).

## Comments (C1 ... C3)

* C1: `FldReaperWork.halted` ("the scripted-sequence twin of `paused`, written only by K_FldUnit_SetEnemyPopHalted"); the function's registry line and tag now say it writes `FldReaperWork.halted` and point to the field tag for the odd traced values.
* C2: `EvtMovieSection.elementSize` / `ScrContentEntry.elementSize` (one element; blob sections count 1), the `HbnHeader` magic and record-size words (version gates), `FieldNpcFileHeader` (K_VPad_SaveFieldEditorNodes writes the same header).
* C3: `EvtSceneInfo.pcControl` / `useCounterNo` (retail labels and values), `Y_UNIT_WORK_FIELDS` `enemyMode` / `unitSlot` comments (the write-only members carry the writer comments of the FU rows); the dead externs of the row are DH12 above.

## Orpheus references (`git grep` in Orpheus `origin/main` 728528ff3, excluding parked/p4, decomp, third_party; <worktree>)

Old spellings the port still uses (follow-up for the port, not part of this branch): data placeholders `DAT_009589e0` (config/bounds_ledger.tsv:50, docs/p3/bug-classes.md:558), `DAT_006a0f10` (config/mirror_fixes_late.txt:186-188, docs/decomp_followups.md:646),
`iGpffffb470` (docs/p3/M3-REPORT.md:377, tools/p3/audit_statics_xunit.py:139, tools/p3/commented_statics.py:6-7); `tools/p3/oracle/fields.json` lists `FldUnit.unk_17c` (now `markerTask`), `FldUnit.unk_19d`, `FldUnit.unk_1bc` (lines 6371, 6461, 6551: this batch's members; the oracle table keys them by the old names) and
`BtlCamera.unk_114`, `BtlStartInfo.reserved02` (other batches' structs). The 117 short `unk_XX` names cannot be looked up by spelling alone. No hit for the other 70 data spellings or for the existing-name renames.


## Gates (epyc `~/p3decomp/r4field`, container `p3decomp-ci`; tree = a work branch after the merge of p3fes-complete 3ad50077b0 and the readability baseline commit `40babfadcb`; times UTC, 11:03-11:32; the merge of `df3401d0a2` (progress/metrics.json only) was checked apart)

Earlier checkpoints on the unmerged batch (base 5930906c10): full verify after TT, FH, FP, FU, the data / deletion block and the comments (tip `18aae4d886`), each against `merged580.json` (= `base580.json`, 14,049 rows, status AND normalized_diff): **0 differences**; a first full gate run
of the batch tip `76ad17d115` passed every gate down to pytest (stopped there when the merge was requested: the second run below is the final one).

| gate | result |
| --- | --- |
| `verify.py` full vs the baseline report and vs the baseline report (status AND normalized_diff, every address) | 14,049 rows, first-party 8,245: MATCH 8,238 / NONMATCHING 7; **0 differences** against both, 0 COMPILE_ERROR |
| `reloc_audit --gate` | rc 0, 0 functions with a wrong call target |
| `name_audit --gate` (registry / ledger / tag agreement, truth) | rc 0: no finding beyond the baseline (9 on the debt list); `provisional gate`: 1,070 provisional function / data names, 149 provisional fields; registry line, ledger row and tag agree |
| `name_dupes --gate`, `name_truth --gate`, `provisional.py check` (1,070 names, 149 fields, 0 problems), `defuse_check --gate` (conflicts 0, allowed 31, stale 0) | rc 0 |
| `return_audit --gate` | rc 0, 0 new |
| `ninja protos lint literals data reloc defuse` | rc 0 (decomp_lint 573 files, 0 findings) |
| `proto_conflicts --gate --lint` | rc 0 |
| `eol_check 5930906c10` | 166 changed files, 0 wrong line endings |
| `plausibility_audit --gate` (callcast unions unions2 puns launder pragmas rwslots argcast) | rc 0, every flag 0 findings |
| `ninja readability` | rc 0: no count above the baseline (unit-level warnings are the pre-existing ones: `fclCombineEffect.c`, `btlPacket.c`, ... and the new unit rows of the 31 existing-name provisional renames, which the area / total caps accept); `--update --write-docs` lowered the baseline (committed `40babfadcb`): `field_unk_touched` 323 -> 190, `field_unk_untouched` 1,097 -> 630, `data_placeholder` 168 -> 100, `data_addr_named` 8 -> 2; `field_provisional` 35 -> 149 and `data_provisional` 12 -> 49 rise by converted unknowns |
| `pytest tests` | 1,441 passed, 4 skipped, 12 subtests (435 s) |
| `configure.py --force-split` + `ninja` | rc 0, `SLUS_216.21 sha1 3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb OK`, loadable image sha1 `9203646d9aa48ff24eb4ba4b328b02df468a9483` OK (the three deleted `LAB_` tentative definitions and the lit_accept literals change no byte of the image) |
| `link_report` | 258 candidates, 0 not linked; 9,396 from C / 3,797 from retail's bytes (3 demoted: unchanged) |
| `progress.py --check-dir progress --readme README.md` (also on the merged tree with the metrics) | consistent: game code 99.79% (8,238 of 8,245 functions, 3,525,924 of 3,533,252 bytes), whole executable 74.80%, 8,241 essential functions linked from C |
| `gen_game_ids.py --check` | not run (needs the game ISO, which the host does not have; no `include/GameIds` file was changed) |

Scripts (scratch, <worktree>): `mkplans.py` (rename_fields plans per group from the TSV), `mkmed.py` / `manual_fm.py` (the earlier MEDIUM field rows and their drafted texts), `mkdata.py` / `manual_data.py` (data plans), `fgrp.py` / `dgrp.py` (apply + commit per group),
`unusedc.py` (writer comments), `ed.py`, `ep.sh` / `bgverify.sh` / `fullverify.sh` / `gates.sh` (epyc), `mknotes.py` (these notes), `orpheus_grep.py`.

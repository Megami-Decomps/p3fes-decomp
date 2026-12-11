# Recovery inventory 73: r3-low apply: R3-APPLY-low.tsv, all 160 reviewed round-3 LOW rows (batch 1: fcl / field / calgd / btla; batch 2: engui / btlb, P15 re-applied)

Batch `r3apply-low` (contributor, Sonnet), id `r3low`, in the base `p3fes-complete` 015753fe53 (: r2-fcl, r2-field, r2-calgd), merged twice:
c804469281 (: r2-btla; `ceb6f7808f`: three conflict hunks, all the same comment line `datCalcIsDiaOrMediaSkill, btlSoundArmRecordRequest, ...` in `btlEfficacy.c` / `btlSupport.c` /
`btlTarget.c`) and 573c67baa9 (: r2-engui 577, r2-btlb 578; `19a289682a`, see "The merge"). Final gates compare with the baseline report.
Input: <worktree> (160 rows: 139 function renames, 5 fields, 5 data, 11 comment rows) + the review `r3rev-low.tsv` (final comment texts, patterns).
Method (r2apply-common.md): `tools/rename.py` plan entries per group (HIGH = class `inferred`, the row's why with `inferred:` prefixed; PROVISIONAL = `"source": "provisional", "batch": "r3low"` with the row's
why / unsure / missing), `--no-unit-check` locally, every group verified on epyc (`~/p3decomp/r3low`, a copy of `r2fld`, container `p3decomp-ci`: `tools/verify.py` on the changed units, status AND
normalized_diff identical to the gate base), then one commit per group. Fields: the struct-scoped libclang scan of fields-apply2 (`build/f1_scan.py`), one commit per field. Data: `tools/rename_data.py`
logic without its local unit check (`rd.py`) for the four gp-relative pointer objects, `rename.py` with `old` for the fifth (its registry line already existed).
Texts that went into the registry were normalised: the registry file is latin-1 (an en dash U+2013 in a row's text crashed `rename.py` in `register`, leaving the touched sources modified: restored by hand,
files reverted, then the dashes replaced by `-`); placeholder function names inside a why / reason (`FUN_001FE650`, `func_0023d650`, ...) were replaced by the final name when that address is renamed in
this batch, else by `0x<address>`, so no evidence line goes stale at the next rename.

Result: **139 function names applied** (71 HIGH `inferred` + 68 PROVISIONAL, registry line + ledger row + `// Provisional name:` tag from the row; every row of the list except the 21 field / data /
comment rows), **5 field renames** (one with the `u8[4]` -> `u32` retype), **5 data names**, **10 comment rows** (C1-C3, C4 of btlb = `brRootDispatchPostExp`; C5 was already in the tree) plus 3 consistency edits
(C4 fcl, C6, C7 below), and the quote updates of every placeholder spelling of a renamed address (automatic, `rename.py` rewrites code, macros, comments and the other registry reasons) and three by-hand
quote updates of other batches' evidence texts. No code byte changed: every unit stayed status- and normalized_diff-identical (full verify: 14,049 rows, 0 differences from `merged578.json`).

## Commits (`git log --first-parent 015753fe53..a work branch, oldest first)

| commit group | content |
| --- | --- |
| H14 ... H18 | datCalc.c (3: `datCalcIsSpecialItem` -> `datCalcIsDiaOrMediaSkill` with the parameter `item` -> `skillId`, applied before `datCalcPickRandomDiaOrMediaSkill`), datPersona.c, bi_main.c, sfl_result.c, comuSasoi.c |
| H21 ... H23 | fcl: fclDrawSprite.c (4), fclShopBGManager.c (18), fclShopMisc.c (1) |
| H24 ... H26 | field: mt_evtMenu.c, mt_evtMisc.c, y_misc.c (2) |
| P13 ... P19 | calgd provisional: datPersona.c, bi_main.c (+ enumerator), gc_model.c (P15: applied, reverted at, re-applied after 578), sfl_ground.c, g_data.c, g_data_2.c, datCalendar.c (+ gate comment) |
| P26 ... P29 | fcl provisional: fclCombineEffect.c, fclShop.c, fclShopBGManager.c (9), fclShopMisc.c |
| P30 ... P34 | field provisional: mt_evtMain.c, mt_evtMenu.c, mt_evtMisc.c, mt_misc.c (4), y_misc.c |
| F1, F2, F4, F3 | `DatCalcSkillAttr.unk_01`, `DatCalcSkillCard.unk_04` (+ retype), `DatPersonaTableEntry.unk_0a`, `DatUnitPc.unk_0a` |
| D1 | 5 datCalc.c globals |
| C1 ... C4 | comments (last of batch 1) |
| merge | `ceb6f7808f` |
| H1 ... H4, P1 ... P4, F5 | btla: btlBossElizabeth.c, btlEffect.c (2), btlEfficacy.c (7), btlTarget.c (7); btlCamera.c (4), btlEfficacy.c, btlMain.c, btlSupport.c (2); `BtlSkillData.unk_24` |
| revert of P15 | readability ratchet at (see Skipped) |
| docs / baseline / C6 | `docs/matching-levers.md` respelled, `protos_lint_baseline.json` br_friend.c 2 -> 1, readability baseline lowered, C6 comment; batch notes (batch 1) |
| merge | `19a289682a` (r2-engui, r2-btlb) |
| H5 ... H13 | btlb: bcm_main.c, gc_pose.c (3 static / address-named), bp_root.c (3), op_title.c, sfl_data.c, br_panel.c, br_root.c, brp_param.c (5), brp_root.c |
| H19, H20 | engui: itfPanel.c (2), mc.c |
| P5 ... P12 | btlb provisional: gc_pose.c (3), br_data.c, br_friend.c, br_item.c (4), br_root.c (6), brp_birth.c (3), brp_param.c, sfl_root.c |
| P5b | the fixed-vector pose controller as a type (see Parameter / type edits) |
| P20 ... P25 | engui provisional: mdlEffect.c, primitive.c, dds3Process.c (2), fmGslCont.c, h_snd.c, itfMesManager.c |
| P15 (again) | `pscModelSetPersonaSpriteRange` |
| C7, quotes | `brRootDispatchPostExp` header (btlb C4 row); three by-hand quote updates |
| docs / baseline | readability baseline lowered on the merge; these notes |

## Function names (H = inferred, P = provisional)

| group | file | addr | was | now | class | owner |
| --- | --- | --- | --- | --- | --- | --- |
| H14 | `datCalc.c` | 00308860 | `datCalcIsSpecialItem` | `datCalcIsDiaOrMediaSkill` | inferred | calgd |
| H14 | `datCalc.c` | 00308a80 | `FUN_00308a80` | `datCalcPickRandomDiaOrMediaSkill` | inferred | calgd |
| H14 | `datCalc.c` | 00308fd0 | `FUN_00308fd0` | `datCalcGetWeaponHitCountForKind` | inferred | calgd |
| H15 | `datPersona.c` | 001770d0 | `FUN_001770D0` | `datPersonaGetLevelLearnedSkillOrder` | inferred | calgd |
| H16 | `bi_main.c` | 00242c20 | `func_00242c20` | `biSlotSetMultiHitTiming` | inferred | calgd |
| H17 | `sfl_result.c` | 001f9c60 | `sflResult001f9c60` | `brRewardDrawCupCardEffect` | inferred | calgd |
| H18 | `comuSasoi.c` | 003c2570 | `func_003c2570` | `comuSasoiGetRomancePromptColumn` | inferred | calgd |
| H21 | `fclDrawSprite.c` | 0040fb90 | `FUN_0040fb90` | `fclShopBgAdvanceAccessoryDiscQuadrants` | inferred | fcl |
| H21 | `fclDrawSprite.c` | 004101b0 | `FUN_004101b0` | `fclShopBgDrawAccessoryDiscQuadrants` | inferred | fcl |
| H21 | `fclDrawSprite.c` | 004105e0 | `FUN_004105e0` | `fclShopBgAdvanceAccessoryBeadedRing` | inferred | fcl |
| H21 | `fclDrawSprite.c` | 00410a10 | `FUN_00410a10` | `fclShopBgDrawAccessoryBeadedRing` | inferred | fcl |
| H22 | `fclShopBGManager.c` | 004131a0 | `FUN_004131a0` | `fclShopBgAdvanceAntiqueTitleGlyphs` | inferred | fcl |
| H22 | `fclShopBGManager.c` | 00413680 | `FUN_00413680` | `fclShopBgDrawAntiqueTitleGlyphs` | inferred | fcl |
| H22 | `fclShopBGManager.c` | 00413b70 | `FUN_00413b70` | `fclShopBgAdvanceAntiqueSubmenuDecorations` | inferred | fcl |
| H22 | `fclShopBGManager.c` | 00414100 | `FUN_00414100` | `fclShopBgDrawAntiqueFusionBaseItemHeading` | inferred | fcl |
| H22 | `fclShopBGManager.c` | 00414320 | `FUN_00414320` | `fclShopBgDrawAntiqueFusionCandidateColumns` | inferred | fcl |
| H22 | `fclShopBGManager.c` | 00414500 | `FUN_00414500` | `fclShopBgDrawAntiqueFusionResultHeading` | inferred | fcl |
| H22 | `fclShopBGManager.c` | 004145f0 | `FUN_004145f0` | `fclShopBgDrawAntiqueFusionPersonaHeading` | inferred | fcl |
| H22 | `fclShopBGManager.c` | 004146b0 | `FUN_004146b0` | `fclShopBgDrawAntiqueFusionMaterialHeading` | inferred | fcl |
| H22 | `fclShopBGManager.c` | 00414ad0 | `FUN_00414ad0` | `fclShopBgDrawAntiqueItemTradeHeading` | inferred | fcl |
| H22 | `fclShopBGManager.c` | 00414bd0 | `FUN_00414bd0` | `fclShopBgDrawAntiqueItemTradeLowerFlourish` | inferred | fcl |
| H22 | `fclShopBGManager.c` | 00414c70 | `FUN_00414c70` | `fclShopBgDrawAntiqueCardTradeHeading` | inferred | fcl |
| H22 | `fclShopBGManager.c` | 00414d70 | `FUN_00414d70` | `fclShopBgDrawAntiqueCardTradeLowerFlourish` | inferred | fcl |
| H22 | `fclShopBGManager.c` | 00414e10 | `FUN_00414e10` | `fclShopBgDrawAntiqueSubmenuDecorations` | inferred | fcl |
| H22 | `fclShopBGManager.c` | 00414fe0 | `FUN_00414fe0` | `fclShopBgAdvanceAntiqueBackdropGroups` | inferred | fcl |
| H22 | `fclShopBGManager.c` | 004157c0 | `FUN_004157c0` | `fclShopBgDrawAntiqueFusionSpiralBackdrop` | inferred | fcl |
| H22 | `fclShopBGManager.c` | 00415a70 | `FUN_00415a70` | `fclShopBgDrawAntiqueTradeSpiralBackdrop` | inferred | fcl |
| H22 | `fclShopBGManager.c` | 00415b70 | `FUN_00415b70` | `fclShopBgDrawAntiqueFusionConfirmScrollwork` | inferred | fcl |
| H22 | `fclShopBGManager.c` | 00415c30 | `FUN_00415c30` | `fclShopBgDrawAntiqueBackdropGroups` | inferred | fcl |
| H23 | `fclShopMisc.c` | 0040b3a0 | `FUN_0040b3a0` | `fclShopBookDrawPersonaInfoPanel` | inferred | fcl |
| H24 | `mt_evtMenu.c` | 003863c0 | `FUN_003863c0` | `evtMenuGetUnitPickRow` | inferred | field |
| H25 | `mt_evtMisc.c` | 0038a620 | `FUN_0038a620` | `evtRestoreDebugCameraSnapshot` | inferred | field |
| H26 | `y_misc.c` | 004252d0 | `FUN_004252d0` | `Y_Misc_ScrCmd_START_STRATUM_PARTS_MODE0` | inferred | field |
| H26 | `y_misc.c` | 00425320 | `FUN_00425320` | `Y_Misc_ScrCmd_WAIT_STRATUM_PARTS_MODE0` | inferred | field |
| P13 | `datPersona.c` | 00176d10 | `FUN_00176d10` | `datPersonaCopyEvolutionBonusStats` | provisional | calgd |
| P14 | `bi_main.c` | 00242540 | `func_00242540` | `biSlotFinishInit` | provisional | calgd |
| P14 | `bi_main.c` | 00242a30 | `func_00242a30` | `biSlotEnableGlyphOverlay` | provisional | calgd |
| P15 | `gc_model.c` | 0020d710 | `pscModel0020d710` | `pscModelSetPersonaSpriteRange` | provisional (reverted at, re-applied in batch 2) | calgd |
| P16 | `sfl_ground.c` | 0023d240 | `sflGround0023d240` | `sflGroundStartBackdrop` | provisional | calgd |
| P17 | `g_data.c` | 001720c0 | `FUN_001720c0` | `datGetSocialLinkStatusAndDate` | provisional | calgd |
| P17 | `g_data.c` | 00172860 | `FUN_00172860` | `datIsHeroConditionFlagSet` | provisional | calgd |
| P18 | `g_data_2.c` | 00177c10 | `func_00177c10` | `datMarkPartyEquipmentPlayerSupplied` | provisional | calgd |
| P18 | `g_data_2.c` | 00177c50 | `func_00177c50` | `datClearPartyEquipmentPlayerSupplied` | provisional | calgd |
| P18 | `g_data_2.c` | 00177ca0 | `func_00177ca0` | `datIsPartyEquipmentPlayerSupplied` | provisional | calgd |
| P19 | `datCalendar.c` | 00188650 | `func_00188650` | `clndTartarusEntranceLoadStub` | provisional | calgd |
| P19 | `datCalendar.c` | 00188680 | `func_00188680` | `clndBeforeGameOverCalendarRestartStub` | provisional | calgd |
| P26 | `fclCombineEffect.c` | 0041c140 | `FUN_0041c140` | `mcDrawSlotNumberGlyph` | provisional | fcl |
| P26 | `fclCombineEffect.c` | 0041c180 | `FUN_0041c180` | `mcPlayWindowPanelMotion` | provisional | fcl |
| P27 | `fclShop.c` | 003ea560 | `FUN_003ea560` | `fclShopBuyNodeResume` | provisional | fcl |
| P28 | `fclShopBGManager.c` | 004141e0 | `FUN_004141e0` | `fclShopBgDrawAntiqueFusionBaseRightFlourish` | provisional | fcl |
| P28 | `fclShopBGManager.c` | 00414280 | `FUN_00414280` | `fclShopBgDrawAntiqueFusionBaseLowerFlourish` | provisional | fcl |
| P28 | `fclShopBGManager.c` | 004148b0 | `FUN_004148b0` | `fclShopBgDrawAntiqueFusionCandidateNotch` | provisional | fcl |
| P28 | `fclShopBGManager.c` | 00414950 | `FUN_00414950` | `fclShopBgDrawAntiqueFusionConfirmLowerFlourish` | provisional | fcl |
| P28 | `fclShopBGManager.c` | 004149f0 | `FUN_004149f0` | `fclShopBgDrawAntiqueBuyLayoutItemHeading` | provisional | fcl |
| P28 | `fclShopBGManager.c` | 004154e0 | `FUN_004154e0` | `fclShopBgDrawAntiqueMenuShadedPanels` | provisional | fcl |
| P28 | `fclShopBGManager.c` | 00415650 | `FUN_00415650` | `fclShopBgDrawAntiqueFusionShadedPanels` | provisional | fcl |
| P28 | `fclShopBGManager.c` | 00415880 | `FUN_00415880` | `fclShopBgDrawAntiqueTradeShadedPanels` | provisional | fcl |
| P28 | `fclShopBGManager.c` | 00415b30 | `FUN_00415b30` | `fclShopBgDrawAntiqueTradeSideScrollwork` | provisional | fcl |
| P29 | `fclShopMisc.c` | 00409e90 | `FUN_00409e90` | `fclShopHasChangedRegisteredPersona` | provisional | fcl |
| P30 | `mt_evtMain.c` | 00362110 | `FUN_00362110` | `evtMenuBeforeDeleteBedChildNoop` | provisional | field |
| P31 | `mt_evtMenu.c` | 00385b90 | `FUN_00385b90` | `evtMenuViewerTeardownNoop` | provisional | field |
| P32 | `mt_evtMisc.c` | 0038d720 | `FUN_0038d720` | `evtClearQueuedSounds` | provisional | field |
| P33 | `mt_misc.c` | 003952a0 | `FUN_003952a0` | `mtMiscAdxBgmMode3Noop` | provisional | field |
| P33 | `mt_misc.c` | 003952b0 | `FUN_003952b0` | `mtMiscAdxBgmMode1ReturnZero` | provisional | field |
| P33 | `mt_misc.c` | 003952c0 | `FUN_003952c0` | `mtMiscQueuedSoundNoop` | provisional | field |
| P33 | `mt_misc.c` | 00395420 | `FUN_00395420` | `mtMiscEventReleaseNoop` | provisional | field |
| P34 | `y_misc.c` | 004244a0 | `FUN_004244a0` | `Y_Misc_ScrCmd_LMAP_QUEUE_PLACE_CHOICE` | provisional | field |
| H1 | `btlBossElizabeth.c` | 002f9690 | `func_002f9690` | `btlBossGetEnemySkillLeadBlendFrames` | inferred | btla |
| H2 | `btlEffect.c` | 002be2e0 | `FUN_002BE2E0` | `btlEffectListMenuRootOnOpen` | inferred | btla |
| H2 | `btlEffect.c` | 002be9d0 | `FUN_002BE9D0` | `btlEffectListMenuItemOnOpen` | inferred | btla |
| H3 | `btlEfficacy.c` | 002d8cf0 | `func_002d8cf0` | `btlEfficacyGetResultIndexForConditionSick` | inferred | btla |
| H3 | `btlEfficacy.c` | 002d8db0 | `func_002d8db0` | `btlEfficacyGetResultIndexForEvent17None` | inferred | btla |
| H3 | `btlEfficacy.c` | 002d8dc0 | `func_002d8dc0` | `btlEfficacyGetResultIndexForConditionTired` | inferred | btla |
| H3 | `btlEfficacy.c` | 002da930 | `FUN_002da930` | `btlEfficacyGetResultIndexForNyxSceneCue` | inferred | btla |
| H3 | `btlEfficacy.c` | 002db480 | `FUN_002db480` | `btlActionGetReinforcementRosterState` | inferred | btla |
| H3 | `btlEfficacy.c` | 002db650 | `FUN_002db650` | `btlSetPreloadTarget` | inferred | btla |
| H3 | `btlEfficacy.c` | 002dbac0 | `FUN_002dbac0` | `btlSoundCloseRecord` | inferred | btla |
| H4 | `btlTarget.c` | 002d0b90 | `func_002d0b90` | `btlScrCmdQueueMoonlessGownApplyScene` | inferred | btla |
| H4 | `btlTarget.c` | 002d0bd0 | `func_002d0bd0` | `btlScrCmdQueueMoonlessGownClearScene` | inferred | btla |
| H4 | `btlTarget.c` | 002d0c10 | `func_002d0c10` | `btlScrCmdGetTurnsSinceMoonlessGownMark` | inferred | btla |
| H4 | `btlTarget.c` | 002d0c80 | `func_002d0c80` | `btlScrCmdQueueNyxScene` | inferred | btla |
| H4 | `btlTarget.c` | 002d1260 | `func_002d1260` | `btlScrCmdShowPartyPanels` | inferred | btla |
| H4 | `btlTarget.c` | 002d12a0 | `func_002d12a0` | `btlScrCmdHidePartyPanels` | inferred | btla |
| H4 | `btlTarget.c` | 002d5b50 | `FUN_002d5b50` | `btlSkillGetOracleSoundRecordEventId` | inferred | btla |
| P1 | `btlCamera.c` | 002a32f0 | `FUN_002a32f0` | `btlCameraHasSkillFramingException` | provisional | btla |
| P1 | `btlCamera.c` | 002a3380 | `FUN_002a3380` | `btlCameraAllowsSkillSideView` | provisional | btla |
| P1 | `btlCamera.c` | 002a3420 | `FUN_002a3420` | `btlCameraPrefersSkillSideView` | provisional | btla |
| P1 | `btlCamera.c` | 002a4c70 | `FUN_002a4c70` | `btlCameraBuildActorFacingFrames` | provisional | btla |
| P2 | `btlEfficacy.c` | 002d8a80 | `func_002d8a80` | `btlEfficacyGetResultIndexForAnalyzeUnavailable` | provisional | btla |
| P3 | `btlMain.c` | 0029dfb0 | `btlMain0029dfb0` | `btlMainTeardownNoop` | provisional | btla |
| P4 | `btlSupport.c` | 002dcd20 | `func_002dcd20` | `btlSupportTeardownNoop` | provisional | btla |
| P4 | `btlSupport.c` | 002ddba0 | `func_002ddba0` | `btlVoicePlayActionVoice` | provisional | btla |
| H5 | `bcm_main.c` | 00205650 | `FUN_00205650` | `bcmIsItemBattleListEligible` | inferred | btlb |
| H6 | `gc_pose.c` | 0024f7f0 | `gcPose0024f7f0` | `gcPoseBuildRandomPositionControlPoints` | inferred | btlb |
| H6 | `gc_pose.c` | 00250280 | `gcPose00250280` | `gcPoseBuildRandomRotationControlPoints` | inferred | btlb |
| H6 | `gc_pose.c` | 00251030 | `gcPose00251030` | `gcPoseMarkDirty` | inferred | btlb |
| H7 | `bp_root.c` | 001fe650 | `FUN_001FE650` | `bpRootCreateUnitHitPopup` | inferred | btlb |
| H7 | `bp_root.c` | 001feb50 | `bpRoot001feb50` | `bpRootHasUnitHitPopup` | inferred | btlb |
| H7 | `bp_root.c` | 001fef10 | `bpRoot001fef10` | `bpRootGetUnitHudScreenPosition` | inferred | btlb |
| H8 | `op_title.c` | 002694b0 | `opTitle002694b0` | `opTitleStop` | inferred | btlb |
| H9 | `sfl_data.c` | 00209d40 | `func_00209d40` | `sflDataDecodeCoinOptionKind` | inferred | btlb |
| H10 | `br_panel.c` | 00236390 | `brPanel00236390` | `brPanelUpdateLayout` | inferred | btlb |
| H11 | `br_root.c` | 001f0d70 | `func_001f0d70` | `brRootDispatchPostExp` | inferred | btlb |
| H12 | `brp_param.c` | 002796b0 | `func_002796b0` | `brpParamStartStatGainFade` | inferred | btlb |
| H12 | `brp_param.c` | 00279700 | `func_00279700` | `brpParamIsStatGainFadeActive` | inferred | btlb |
| H12 | `brp_param.c` | 00279940 | `func_00279940` | `edCreditsBuildData` | inferred | btlb |
| H12 | `brp_param.c` | 00279ac0 | `func_00279ac0` | `edCreditsFreeData` | inferred | btlb |
| H12 | `brp_param.c` | 00279b30 | `func_00279b30` | `edSrInitScrollWork` | inferred | btlb |
| H13 | `brp_root.c` | 00275670 | `func_00275670` | `brpRootIsGrowSequenceRunning` | inferred | btlb |
| H19 | `itfPanel.c` | 003acab0 | `FUN_003acab0` | `itfMesCmdEndOrNewLine` | inferred | engui |
| H19 | `itfPanel.c` | 003ad360 | `FUN_003ad360` | `itfMesCmdMarkPendingCommand` | inferred | engui |
| H20 | `mc.c` | 0041ef40 | `FUN_0041ef40` | `mcDrawAnimatedRotatedSpritePair` | inferred | engui |
| P5 | `gc_pose.c` | 0024faa0 | `gcPose0024faa0` | `gcPoseGetVectorPtr` | provisional | btlb |
| P5 | `gc_pose.c` | 0024faf0 | `gcPose0024faf0` | `gcPoseSetVector` | provisional | btlb |
| P5 | `gc_pose.c` | 0024fda0 | `gcPose0024fda0` | `gcPoseSetFixedVectorMode` | provisional | btlb |
| P6 | `br_data.c` | 001fc590 | `func_001fc590` | `brDataApplyFieldAutoAttack` | provisional | btlb |
| P7 | `br_friend.c` | 001fb1b0 | `func_001fb1b0` | `brfGetPersonaLearnedSkillOrder` | provisional | btlb |
| P8 | `br_item.c` | 0025d9e0 | `brItem0025d9e0` | `brItemStartStockOverBgIntro` | provisional | btlb |
| P8 | `br_item.c` | 0025da30 | `FUN_0025da30` | `brItemUpdateStockOverBg` | provisional | btlb |
| P8 | `br_item.c` | 0025ed40 | `FUN_0025ed40` | `brItemDrawStockOverBg` | provisional | btlb |
| P8 | `br_item.c` | 0025f570 | `brItem0025f570` | `brItemStartStockOverBgOutro` | provisional | btlb |
| P9 | `br_root.c` | 001f0eb0 | `func_001f0eb0` | `brRootApplyFuukaLearnedSkills` | provisional | btlb |
| P9 | `br_root.c` | 001f0f40 | `func_001f0f40` | `brRootRequestArchiveOrStartHeroLevelUp` | provisional | btlb |
| P9 | `br_root.c` | 001f0fd0 | `func_001f0fd0` | `brRootReleaseHeroPanel` | provisional | btlb |
| P9 | `br_root.c` | 001f1210 | `func_001f1210` | `brRootClosePersonaLevelUpDisplay` | provisional | btlb |
| P9 | `br_root.c` | 001f1e90 | `brRoot001f1e90` | `brRootRequestFuukaLevelArchive` | provisional | btlb |
| P9 | `br_root.c` | 001f1f40 | `func_001f1f40` | `brRootCanPrefetchFieldArchives` | provisional | btlb |
| P10 | `brp_birth.c` | 0024a870 | `func_0024a870` | `brpBirthStartScene` | provisional | btlb |
| P10 | `brp_birth.c` | 0024aa90 | `brpBirth0024aa90` | `brpBirthBeginExit` | provisional | btlb |
| P10 | `brp_birth.c` | 0024b9e0 | `brpBirth0024b9e0` | `brpBirthIsTransitioning` | provisional | btlb |
| P11 | `brp_param.c` | 00279660 | `func_00279660` | `brpParamShowStatGains` | provisional | btlb |
| P12 | `sfl_root.c` | 001f5650 | `func_001f5650` | `sflRootBeginReshuffle` | provisional | btlb |
| P20 | `mdlEffect.c` | 00326490 | `FUN_00326490` | `mdlEffectCreateEntryHeader` | provisional | engui |
| P21 | `primitive.c` | 0035ac50 | `FUN_0035ac50` | `H_PrintMessageForever` | provisional | engui |
| P22 | `dds3Process.c` | 0035ae90 | `FUN_0035ae90` | `dds3ShouldKeepPendingFontMark` | provisional | engui |
| P22 | `dds3Process.c` | 0035aea0 | `FUN_0035aea0` | `dds3GetFontReleaseListIndex` | provisional | engui |
| P23 | `fmGslCont.c` | 003b4ed0 | `FUN_003b4ed0` | `fmGslContMessageBandDrawNoop` | provisional | engui |
| P24 | `h_snd.c` | 00109170 | `func_00109170` | `H_SndFieldTeardownNoop` | provisional | engui |
| P25 | `itfMesManager.c` | 003a8260 | `FUN_003a8260` | `itfMesMeasureCenteredChoiceRows` | provisional | engui |

## Parameter / type edits that rode with a row

* `datCalcIsDiaOrMediaSkill` (00308860, H14): parameter `item` -> `skillId` (header prototype + definition), as the row asks; the comment of `datCalcPickRandomDiaOrMediaSkill` and the measured note above the pair say "Dia / Media" now instead of "special-item".
* `func_001fb1b0` (br_friend.c, btlb's row P7, now `brfGetPersonaLearnedSkillOrder`): its call `func_001770d0(persona->id, amount)` was an IMPLICIT declaration (the lowercase `func_` spelling is not the `FUN_001770D0` of the header), which is
  why it matched with an unmasked second argument. The H15 rename joins the two spellings, the header prototype `(u16, u16)` applies and the caller gains an `andi a1, a1, 0xffff` (MISMATCH, 2 instructions). Fix: the wrapper's
  second parameter is typed like the callee's, `s32 func_001fb1b0(u32 source, u16 skillId)` (`amount` -> `skillId`: it is the skill id; header `br_friend.h` + definition). Both callers (`br_root.c:561/:617`) stay MATCH; the btlb P7 rename of batch 2 is a pure rename on top.
  Side effect: `config/protos_lint_baseline.json` `src/Main/Battle/Result/br_friend.c` 2 -> 1 (one call lost its "no prototype" finding).
* `gcPose0024faf0` / `gcPose0024fda0` (btlb P5, now `gcPoseSetVector` / `gcPoseSetFixedVectorMode`): sfl_card.c carried retail-view externs of the `func_` spellings (`void*` arguments) next to the typed header prototypes;
  the rename made them one identifier and 61 functions of the unit stopped compiling (redeclaration). The two externs are gone and the callee takes a real type: the object is `SflCardWork.globalPosPose`, a `u8[0x2c]` blob
  that is the first 0x2c bytes of a pose controller (type 1, mode 0: list header, vector, mode word). New type `GcPoseVectorController` (0x2c, size check) in `gc_pose.h`; the field is typed with it; `gcPoseSetVector(GcPoseVectorController*, const RwV3d*)` /
  `gcPoseSetFixedVectorMode(GcPoseVectorController*)` (bodies now read `pose->mode` / `pose->value` / `pose->type`, same offsets); the call site's `origin` is an `RwV3d`. 13 units (every includer of `sfl_card.h` / `gc_pose.h`) MATCH,
  status and normalized_diff identical. The first version of this fix (commit P5) used `void*` parameters like `gcPoseSetPosition`; the readability ratchet refused it (`untyped_decl` +3 in `Main/Battle/Cmd`), P5b replaced it.
* `BI_SLOT_ALT_STYLE` (bi_main.c enumerator, 1 definition + 7 uses) -> `BI_SLOT_GLYPH_OVERLAY` in the P14 commit, as the review's apply note asks ("rename the flag with the function"); a MEDIUM enumerator carries the doubt as a
  trailing comment (`Provisional name: ...`, no registry line). The row's `unsure` text for `biSlotEnableGlyphOverlay` said "the tree flag is still called BI_SLOT_ALT_STYLE": rewritten (registry `unsure:`, ledger row and tag
  agree) so that it does not describe a name that no longer exists.
* F2 `DatCalcSkillCard.unk_04` `u8[4]` -> `u32 useClass` (struct size check 0x1c unchanged; no source reads the field). F1 / F2 / F3 / F4 / F5: struct-scoped, header comments rewritten with the row's evidence.

## Fields (F1 ... F5)

| group | struct.field (offset) | -> | sites | notes |
| --- | --- | --- | --- | --- |
| F1 | `DatCalcSkillAttr.unk_01` (s8, 0x01) | `useClass` | g_data_2.c x2 + the header comment | only `== 2` is tested by code (passives); 0 / 1 / -1 rest on the SKILL.TBL block (said in the comment) |
| F2 | `DatCalcSkillCard.unk_04` (`u8[4]` -> `u32`, 0x04) | `useClass` | header only | 55 units verified (datCalc.c, g_data.c, pb_main.c, _h_camp_comu.c, bcm_main.c among them): 0 differences |
| F4 | `DatPersonaTableEntry.unk_0a` (u16, 0x0a) | `skillInheritanceWeightRow` | fclCombineMisc.c x1 + the header comment | row of `sFclCombineSkillWeights` (0-17) |
| F3 | `DatUnitPc.unk_0a` (u16, 0x0a) | `battleParticipationFlags` | btlAction.c, btlEfficacy.c x3, k_event.c x3 + the header comment | field-owned row with btla sites: applied in the first batch (before the merge, which brought no conflict at these sites); `DatUnitEc.unk_0a` (another struct) untouched; the header comment no longer quotes the placeholder `FUN_002db480` |
| F5 | `BtlSkillData.unk_24` (u8, 0x24) | `specialRule` | datCalc.c x3, btlTarget.c, btlVoice.c, btlAction.c + the header comment | cross-owner (btla header, calgd datCalc.c): one commit after both batches were in the tree; the selector enum 1..10 is the enums batch's; same-named `unk_24` of other structs untouched |

## Data (D1)

All with class `inferred`; the reasons were rewritten as standalone evidence (the old spelling replaced by the new name, no instructions to the apply batch). Registry: `symbols_recovered.txt` has the 4 new `type:data` lines (`gDatEnemyAffinityRows`, ... : none existed
for the gp placeholders) and the existing `gp0xffff9d08` line carries the new name.

| addr | was | now | notes |
| --- | --- | --- | --- |
| 007cc9f8 | `gp0xffff9d08` | `gDatWeaponHitCounts` | `u8[8] {3,3,3,3,3,3,1,1}`; the `rename.py` `old` mode (the gp spelling with `0x` is not a `rename_data` placeholder pattern) |
| 007ce414 | `iGpffffb724` | `gDatEnemyAffinityRows` | pointer object (4 bytes), the pointee is not registered; also in the comment of `include/GameIds/elementIds.h` |
| 007ce48c | `iGpffffb79c` | `gDatWeaponAttackVariants` | |
| 007ce494 | `iGpffffb7a4` | `gDatGetsuEiPhasePowerRates` | |
| 007ce498 | `iGpffffb7a8` | `gDatZanEiPhasePowerRates` | |

## Comments (C1 ... C4, C6, C7)

* C1 `datCalc.c`: `datCalcRand` (corrected: "adds two 12-bit draws modulo 4096 and divides by 41, rerolls once within 3 of the previous percent roll"), `datCalcPreviewSkillEffect` (new header: not read-only, clears both units' buff-clear queues), `datCalcGetWeaponHitCount`
  and `datCalcGetWeaponHitCountForKind` (corrected texts: the table value IS the hit count btlAction loops over; the measured auto_inline notes kept).
* C2 `datPersona.c`: `datPersonaCopyBonusStats`, `datPersonaCopyEvolutionBonusStats`, `datPersonaCollectInnateSkills` (replaces the misleading "learnable skills" header), `datPersonaGetLevelLearnedSkillOrder`.
* C3 `datScript.c`: `datScriptRunFormula`: the row's two sentences on top, the detailed text kept with the final table names `gDatFormulaTableEasy / Hard / Normal` (the comment still states the table addresses).
* C4 `fclShopBGManager.c`: the two "menu plates" comments of the submenu advance / draw pair now say "submenu decorations and headings" (+ the six layout meanings): H22 asked to keep the file comment consistent.
* C5 (`btlCameraFrameActionTargeting`, row 002a79f0): r2-btla's commit 5cffb8fb20 already carries the corrected text with the final names; unchanged here.
* C6 `comuSasoi.c`: the header of `comuSasoiGetRomancePromptColumn` names `datGetSocialLinkStatusAndDate` instead of "the status getter at 0x001720c0" (R2-APPLY-calgd C1 row 526's quote). C6 is a one-line comment, verified on its unit only.
* C7 `br_root.c` (btlb row C4, 001f0d70): the header of `brRootDispatchPostExp` states the flag meanings (4 Fuuka has skills to learn, 8 hero level-up, 0x20 persona learned skills: the old text said "4 hero level-up archive, 8 level-up panels").
* By-hand quote updates of other batches' evidence (registry reason AND, for a provisional name, the tag text together, so that `name_audit` keeps them equal): `bcmPlayPartyVoiceForUnit` (r2-btlb P03) quoted `0x002ddba0(id)` and now names
  `btlVoicePlayActionVoice`; `biSlotFinishInit`'s why quotes `bpRootCreateUnitHitPopup` instead of `0x001fe650`; `btlVoicePlayActionVoice`'s own why names its caller `bcmPlayPartyVoiceForUnit`.

## Skipped, changed or left for later (and why)

| row(s) | what | reason |
| --- | --- | --- |
| P15 0020d710 `pscModelSetPersonaSpriteRange` | applied at, reverted (the address-spelled `pscModel0020d710` stayed), **re-applied after** | at the readability cap counted only `FUN_` / `func_` placeholders as converted: area `Main/Social` `fn_provisional` 16 > 12 + 3. (r2-btlb) counts converted address-named functions too: the cap passes. The name's unit-boundary caveat stays in its `unsure` text (sibling 0020d6c0 `sflResSetPersonaSpriteLocked` of r2-calgd has the same `unit` / `outlier` problem: the gate accepts both at the current baseline) |
| 0038a590 -> `evtSaveDebugCameraSnapshot` | not applied | companion rename suggested by the review (pair of H25 `evtRestoreDebugCameraSnapshot`); the address currently carries r2-field's provisional `evtCameraSnapshotSave`: the pair reads `evtCameraSnapshotSave` / `evtRestoreDebugCameraSnapshot` until the owner decides |
| 00414770 -> `fclShopBgDrawAntiqueFusionItemNameBox` | not applied | companion of H22; r2-fcl P6 queues `...Layer1ItemNameBox` for the same layout (owner decision) |
| `btlFormationCreate050aPacket` parameter order | not applied | review cleanup: its parameters are named `hitCount, hitIndex` but the callers pass `(resultIndex, resultCount)` (`biSlotSetMultiHitTiming` H16 documents it); outside the list |
| `BTLAI_ACTION_SPECIAL_ITEM` (`aiActionWords.h`) | enumerator kept | enums batch; its trailing comment now quotes `datCalcPickRandomDiaOrMediaSkill` |
| H23 `FclShopSkillPickNode` | misnomer of the persona info node | type row for the fcl owner, not applied |
| H8 `opTitleStop` | sibling `opTitle002692d0` (start) | could become `opTitleStart` in a later round (review note), not in the list |
| H12 `edCreditsBuildData` | defined in brp_param.c, consumed by ed_res.c | rename only, no move (the row asks the ed_* owner to confirm the placement before any move) |
| P19 00188650 `clndTartarusEntranceLoadStub` | applied with a one-line comment | the row asks for a comment naming the gate `FLD_MINOR_DUNGEON_FIRST_FLOOR` (the enum label vs fixture conflict stays in the `unsure` text) |

## The merge (`19a289682a`)

Conflicts: five source files and twelve config / doc files. Registry-style files (`name_reviewed.txt`, `name_sources.txt`, `name_twins_allowlist.txt`, `proto_conflicts_baseline.txt`, `symbols_recovered.txt`) were merged by a whole-file
line-set three-way merge (`merge3.py`: ours minus the lines removed, plus the lines added after their predecessor; no duplicate name or address was created, the pre-existing 8 duplicate names / 10 double-named addresses of
`name_sources.txt` are the same on both parents); `proto_conflicts_baseline.txt` stayed sorted. `config/readability_baseline.json` / `docs/readability.md` took's side and were regenerated at the end. Sources: `btlEffect.c` (`case BTL_COMMAND_ANALYZE:` of r2-btlb
+ `btlSetPreloadTarget`), `btlEfficacy.c` (`battleParticipationFlags` + `bpRootRebuildPartyPanels`), `_h_camp_fr_status.c` (`datMarkPartyEquipmentPlayerSupplied` + `h_campBuildEquippedList`), `bcm_main.c` (four hunks: `btlVoicePlayActionVoice` /
`bcmPlayPartyVoiceForUnit`, `btlSetPreloadTarget(work->analyzeTargetUnitId)`, `btlSoundCloseRecord` next to `bcmPanelResetCursor`, the tag above `bcmPlayPartyVoiceForUnit`), `mc.c` (`mcDrawPanelNode` / `mcDrawListArrows` + `mcDrawSlotNumberGlyph`).
A re-spell pass over the merged tree (`respell.py`: every `FUN_` / `func_` spelling of an address this batch renamed, code and config) found nothing left. The merge was verified on its own before any row was applied: full verify vs `merged578.json`, 0 differences.

## Differences from the review

* No differences in names, classes or confidence. All provisional rows carry the review's `unsure` and `missing`; the `why` is the combined text of the row (proposer / reviewer), as r2-field did.
* P14 `biSlotEnableGlyphOverlay`: the `unsure` text rewritten (see above), enumerator renamed in the same commit.
* P5: the two sfl_card.c callees got a type (see above) because the rename joined a retail-view declaration with the header prototype.
* Text normalisation of the registry texts (en dashes, placeholder names): see the header.

## Orpheus references (`git grep` in Orpheus `origin/main` 728528ff3, excluding parked/p4 and the decomp submodule)

Names the Orpheus port still spells with the OLD names (follow-up for the port, not part of this branch):

* old names: `datCalcIsSpecialItem` (tools/mipsdiff/sigs.txt:3300, tools/p3/data/twinmap.tsv:3332); `gcPose00250280`, `opTitle002694b0` (tools/p3/data/twinmap.tsv:3030 / :5343); `iGpffffb724` (config/p3_literals.tsv:832,
  docs/p3/INPUT-SCRIPTS.md:37, src/platform/pad/input_script.c:68: probably the port's own use of the gp spelling, to be checked);
* placeholder spellings of renamed addresses: `func_001770d0` (UPSTREAM.md, config/mirror_fixes_late.txt, docs/decomp_followups.md), `func_001fb1b0` (UPSTREAM.md, docs/decomp_followups.md, docs/p3/bug-classes.md:191),
  `func_0020d710` (UPSTREAM.md), `fun_0041c140` (config/mirror_fixes_late.txt, config/port0_views.tsv, docs/p3/M3-REPORT.md), `fun_00385b90` (docs/p3/M2-REPORT.md), `func_00279b30` (config/port0_views.tsv:90),
  `func_004141e0` / `func_00414e10` (overrides/004f5b80.c, overrides/004f67b0.c, tools/mipsdiff/sigs.txt, tools/p3/data/override_map.tsv). No hit for the btla rows.

## Gates (epyc `~/p3decomp/r3low`, container `p3decomp-ci`, tree = a work branch tip after the merge, compared with the baseline report; times UTC)

| gate | result |
| --- | --- |
| `verify.py` full vs the baseline report (status AND normalized_diff, every address) | 14,049 rows, first-party 8,245: MATCH 8,238 / NONMATCHING 7; **0 differences**, 0 COMPILE_ERROR (06:37-06:39, tip `4260441bfb`). The merge `19a289682a` alone (before any batch-2 row) and the batch-1 tip at (`3338ea8a68`) had the same result |
| per-group verification while applying | the changed units (+ every includer of a changed header for F1-F5 and P5b, 13 to 6,923 functions per group): all `differences: []` (the only exception was P5's first run: 61 COMPILE_ERRORs, see Parameter / type edits) |
| `reloc_audit --gate` | rc 0, 0 functions with a wrong call target |
| `name_audit --gate` (registry / ledger / tag agreement, name truth) | rc 0: no finding beyond the baseline (9 on the debt list); `provisional.py check`: 1,021 provisional names, 0 problems (the tree had 953 at, +68 of this batch) |
| `name_dupes --gate`, `name_truth --gate`, `defuse_check --gate` | rc 0 (defuse: conflicts 0, allowed 31, stale 0) |
| `return_audit --gate` | rc 0, 0 new |
| `ninja protos lint literals data reloc defuse` | rc 0 (decomp_lint 573 files, 0 findings) |
| `proto_conflicts --gate --lint` | rc 0 |
| `eol_check 573c67baa9` | 127 changed files, 0 wrong line endings |
| `plausibility_audit --gate` (callcast unions unions2 puns launder pragmas rwslots argcast) | rc 0, every flag 0 findings |
| `ninja readability` | first run (tip `bc6e89181a`, P5 with `void*` parameters): **FAILED**, `untyped_decl` 485 > 482 (area `Main/Battle/Cmd` 22 > 19): P5b typed the pose controller; second run rc 0: no count above the baseline (unit-level warnings: `fclCombineEffect.c` (no baseline row at the base either), `mt_evtMain.c` magic_key 29 > 28, `eff_after.c` fn_provisional 3 > 1 (engui's file, r2 rows) and 14 more: not caused by this batch). P15 passes the area cap now. `readability.py --update --write-docs`: baseline lowered, committed: `fn_placeholder` 140 -> 21 (-119), `fn_addr_named` 42 -> 23 (-19), `fn_ph_refs` 1,984 -> 1,773, `fn_provisional` 953 -> 1,021 (+68 <= the converted placeholders and address-named names), `data_placeholder` 196 -> 191, `data_ph_refs` 386 -> 380, `field_unk_touched` 357 -> 353, `field_unk_untouched` 1,461 -> 1,460, `prov_upstream_unreviewed` 734 -> 722 |
| `pytest tests` | 1,340 passed, 4 skipped, 12 subtests (440 s) |
| `configure.py --force-split` + `ninja` | rc 0, `SLUS_216.21 sha1 3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb OK`, loadable image sha1 `9203646d9aa48ff24eb4ba4b328b02df468a9483` OK |
| `link_report` | 258 candidates, 0 not linked; 9,396 from C / 3,797 from retail's bytes / 3 demoted: **unchanged** |
| `progress.py --check-dir progress --readme README.md` | consistent: game code 99.79% (8,238 of 8,245 functions, 3,525,924 of 3,533,252 bytes), whole executable 74.80%, 8,241 essential functions linked from C |
| after the gate run | the readability baseline / doc commit and these notes only |
| `gen_game_ids.py --check` | not run (needs the game ISO, which the host does not have; no `include/GameIds` file changed beyond the `BTLAI_ACTION_SPECIAL_ITEM` / elementIds.h comment respells) |

Scripts (scratch, <worktree>): `mkplan.py` (rename.py plans per group from the TSV), `merge3.py` / `respell.py` (the merge), `grp.py` (rename.py + epyc verify + commit), `fgrp.py` / `mkfedit.py` / `fplan.json` (field renames from a libclang scan), `rd.py`
(rename_data without the local unit check), `mkdplan.py`, `capply*.py` (comments), `ep.sh` (sync / verify on epyc), `cmp2.py` (status + normalized_diff comparison over every address of the new report), `gates.sh`, `orpheus_grep.py`.
Note on `build/cmp_units.py` of earlier batches: it compares `status` only and filters by the file the unit was named after; `verify.py` of a split unit (datPersona.c) reports under the unit that includes it (g_data.c), so this batch's `cmp2.py`
compares every address the new report contains, status and normalized_diff.

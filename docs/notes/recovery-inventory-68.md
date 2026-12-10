# Recovery inventory 68: r2-field apply: R2-APPLY-field.tsv (names, parameters, fields, data, types, comments of the field / event / Yajima / Scene batch)

Batch `r2apply-field` (contributor, Sonnet), id `r2field`, in the base `p3fes-complete` aed118bad3; merged with `p3fes-complete` fecb869d6e (, enums-7: ~2,550 enum constants) and then 691e483318 (, r2-fcl); the final gates compare with the baseline report. The merge (r2-fcl) conflicted only in names and config: `mt_evtMain.c` (`fclMiscShowMessage` extern + the `evtWorkInsertNode` comment), `g_flags.h` (`evtEventViewerBeginSession` + `fclBankManagerCloseAllAndFlush`), the registry / ledger / name_sources / symbols_recovered files (union of both batches' lines), `proto_conflicts_baseline.txt` (`evtStartNpcLoad` kept, fcl's line gone, re-sorted) and the readability baseline / doc (regenerated). The 34 conflict hunks of the merge (y_misc.c, y_stparts.c, mt_evtMain.c, mt_evtLoadSave.c, mt_evtMenu.c, k_unit.c, y_misc.h, y_misc_internal.h) were resolved token-wise: this batch's names (functions, parameters, fields, data) and's enum constants (`Y_ENE_MODE_*`, `EVT_CAMERA_MODE_*`, `EVT_CAMERA_RES_*`, `EVT_MOVIE_FORMAT_*`, `Y_FOLLOWER_FORMATION_*`); no stale placeholder spelling of a renamed address is left in src/ or include/.
Input: <worktree> (142 H, 143 P function rows, 268 N parameter / local renames, 50 F, 18 D, 73 T, 50 C) + the review `r2rev-field.tsv`.
Method: `tools/rename.py` plan entries per group (HIGH = class `inferred`; PROVISIONAL = `"source": "provisional", "batch": "r2field"` with the row's why / unsure / missing),
`--no-unit-check` locally, every group verified on epyc (`~/p3decomp/r2fld`, container `p3decomp-ci`: `tools/verify.py` on the changed units and every unit
that includes a changed header, status AND normalized_diff identical to `build/base571.json`), then one commit per group. Parameter / local renames (N) ride in the commit of
their function row (H or P). Fields were renamed with the struct-scoped libclang renamer of fields-apply2 (`f1_scan.py`: member declarations and uses by owner struct,
so `unk_65c` of another struct is untouched).

Result: **275 function names applied** (134 HIGH `inferred` + 141 PROVISIONAL, registry line + ledger row + `// Provisional name:` tag from the row), **262 parameter / local renames**
in 122 functions, **50 field renames** (49 scoped renames + the 4-row `Y_UNIT_WORK_FIELDS` macro edit), **22 data names** (21 rows renamed + the merged `sEvtDefaultUnitScale`),
**34 EvtPayload view types** renamed, **25 MATCH-gated retypes**, **44 header comments**. No code byte changed: every unit stayed status- and normalized_diff-identical.

## Commits (`git log aed118bad3..a work branch, oldest first; the and merges are the last code commits)

| commit group | content |
| --- | --- |
| H18, H17 | mt_scene.c / mt_sceneFunc.c first (note (c): `MT_Scene_SetResEnabled*` -> `MT_Scene_SetResPaused*` before `evtMainSetResourcesRunning`) |
| H04 ... H16 | evt* (mt_evtMisc, mt_evtMain, mt_evtMenu, mt_evtLoadSave, mt_evtMessage, mt_evtPMFileReader), k_command, k_vpad (2 of 7: see skips), k_draw, k_clump, k_data, k_field, k_misc |
| H01, H03, H02 | y_misc (39), y_lmap (2 + F11 `YLmapMenuWork.confirmed` -> `slideInStarted` in the same commit as `Y_Misc_StartLMapMenuSlideIn`), y_stparts (25) |
| P01 ... P22 | the 141 provisional names per unit (P12 without `AfPackNoop`, `MT_Scene_BuildRotatedQuad`) |
| F01 ... F16 | struct fields (F11 inside H03, F17 inside F14) |
| D01 | data names |
| T01 | 34 `EvtPayload<addr>` types |
| T02 / T03 (5 commits) | MATCH-gated retypes (list below) |
| C01 | comments (last) |

## Function names (H, P)

Existing-name renames (`old` in the plan): `MT_Scene_SetResEnabled` -> `MT_Scene_SetResPaused`, `MT_Scene_SetResEnabledById` -> `MT_Scene_SetResPausedById` (every caller in evtMain /
evtMisc / evtMessage / evtCardEffect / evtCustomEvent / resrcManager / k_event / k_field / datCalendar), 18 `K_Cmd_<addr>` / `K_Draw_<addr>` / `K_Encount_<addr>` / `MT_Scene_<addr>`
address-spelled names. The ledger row `MT_Scene_SetResPaused 003b82c0 wrong medium honesty-1` (the old inverted name) now carries the new name, so a `right high r2rev-field` row was appended
(`name_reviewed.txt`: the last row of a name is its verdict). The old `p4-twin` name_sources line of the pair (`mtSceneSetResourcePaused`) is replaced by the `inferred` line of the list.

| group | file | addr | was | now | class |
| --- | --- | --- | --- | --- | --- |
| H01 | `y_misc.c` | 00424880 | `FUN_00424880` | `Y_Misc_ScrCmd_GET_MEMBER_COLLECTED_ITEM_RANK` | inferred |
| H01 | `y_misc.c` | 004250b0 | `FUN_004250b0` | `Y_Misc_ScrCmd_STRATUM_CFG_SET_SLOT_COUNT` | inferred |
| H01 | `y_misc.c` | 004250e0 | `FUN_004250e0` | `Y_Misc_ScrCmd_STRATUM_CFG_SET_SLOT` | inferred |
| H01 | `y_misc.c` | 00425220 | `FUN_00425220` | `Y_Misc_ScrCmd_STRATUM_CFG_SET_SELECTION` | inferred |
| H01 | `y_misc.c` | 004254c0 | `FUN_004254c0` | `Y_Misc_ScrCmd_IS_TIME_LIMIT_LOADED` | inferred |
| H01 | `y_misc.c` | 00425530 | `FUN_00425530` | `Y_Misc_ScrCmd_START_TIME_LIMIT` | inferred |
| H01 | `y_misc.c` | 00425580 | `FUN_00425580` | `Y_Misc_ScrCmd_STOP_TIME_LIMIT` | inferred |
| H01 | `y_misc.c` | 00425d10 | `FUN_00425d10` | `Y_Misc_SetLmapModelProcLocation` | inferred |
| H01 | `y_misc.c` | 00425d30 | `FUN_00425d30` | `Y_Misc_SetLmapModelProcRoute` | inferred |
| H01 | `y_misc.c` | 00426040 | `FUN_00426040` | `Y_Misc_SetLmapModelProcHighlight` | inferred |
| H01 | `y_misc.c` | 00426050 | `FUN_00426050` | `Y_Misc_ConfirmLmapModelProc` | inferred |
| H01 | `y_misc.c` | 00426070 | `FUN_00426070` | `Y_Misc_IsLmapModelProcBusy` | inferred |
| H01 | `y_misc.c` | 00427e60 | `FUN_00427e60` | `Y_Misc_SetTmxDispRenderMode` | inferred |
| H01 | `y_misc.c` | 00427e70 | `FUN_00427e70` | `Y_Misc_DrawTmxQuad` | inferred |
| H01 | `y_misc.c` | 00429ef0 | `FUN_00429ef0` | `Y_Misc_GetSmapPartyCellOffsetX` | inferred |
| H01 | `y_misc.c` | 00429fe0 | `FUN_00429fe0` | `Y_Misc_GetSmapPartyCellOffsetZ` | inferred |
| H01 | `y_misc.c` | 0042a0d0 | `FUN_0042a0d0` | `Y_Misc_GetSmapPosCellOffsetX` | inferred |
| H01 | `y_misc.c` | 0042a180 | `FUN_0042a180` | `Y_Misc_GetSmapPosCellOffsetZ` | inferred |
| H01 | `y_misc.c` | 0042a230 | `FUN_0042a230` | `Y_Misc_GetSmapEnemyCellOffsetX` | inferred |
| H01 | `y_misc.c` | 0042a310 | `FUN_0042a310` | `Y_Misc_GetSmapEnemyCellOffsetZ` | inferred |
| H01 | `y_misc.c` | 0042a3f0 | `FUN_0042a3f0` | `Y_Misc_GetSmapPosCellOffsetXExact` | inferred |
| H01 | `y_misc.c` | 0042a4a0 | `FUN_0042a4a0` | `Y_Misc_GetSmapPosCellOffsetZExact` | inferred |
| H01 | `y_misc.c` | 0042ba30 | `FUN_0042ba30` | `Y_Misc_IsSmapDrawReady` | inferred |
| H01 | `y_misc.c` | 0042cd80 | `FUN_0042cd80` | `Y_Misc_DrawSmapPartySparkles` | inferred |
| H01 | `y_misc.c` | 00430220 | `FUN_00430220` | `Y_Misc_SetStaireDispPosition` | inferred |
| H01 | `y_misc.c` | 004302a0 | `FUN_004302a0` | `Y_Misc_HideStaireDisp` | inferred |
| H01 | `y_misc.c` | 00430630 | `FUN_00430630` | `Y_Misc_CreateSmapCornerSprites` | inferred |
| H01 | `y_misc.c` | 00432bb0 | `FUN_00432bb0` | `Y_Misc_PickFollowerDirectionStraightThenLeft` | inferred |
| H01 | `y_misc.c` | 004334d0 | `FUN_004334d0` | `Y_Misc_MarkFollowerRoomVisited` | inferred |
| H01 | `y_misc.c` | 004343d0 | `FUN_004343d0` | `Y_Misc_BuildFollowerRoute` | inferred |
| H01 | `y_misc.c` | 00434770 | `FUN_00434770` | `Y_Misc_MoveFollowerTowardTarget` | inferred |
| H01 | `y_misc.c` | 00434920 | `FUN_00434920` | `Y_Misc_MoveFollowerToFormation` | inferred |
| H01 | `y_misc.c` | 00434f60 | `func_00434f60` | `Y_Misc_SetFollowerFormation` | inferred |
| H01 | `y_misc.c` | 00435260 | `FUN_00435260` | `Y_Misc_IsFollowerPaused` | inferred |
| H01 | `y_misc.c` | 00435370 | `FUN_00435370` | `Y_Misc_SetFollowersCombatOrder` | inferred |
| H01 | `y_misc.c` | 00437e80 | `FUN_00437e80` | `Y_Misc_FindNearestStairsPos` | inferred |
| H01 | `y_misc.c` | 0043a1a0 | `FUN_0043a1a0` | `Y_Misc_RequestFollowerSoloBattle` | inferred |
| H01 | `y_misc.c` | 0043c7a0 | `FUN_0043c7a0` | `Y_Misc_SetFollowerMode` | inferred |
| H01 | `y_misc.c` | 0043c7f0 | `FUN_0043c7f0` | `Y_Misc_GetThinkModeBySlot` | inferred |
| H02 | `y_stparts.c` | 00448060 | `FUN_00448060` | `Y_StParts_DrawFloorListRow` | inferred |
| H02 | `y_stparts.c` | 00448cf0 | `FUN_00448cf0` | `Y_StParts_DrawFloorListRowFading` | inferred |
| H02 | `y_stparts.c` | 00449c90 | `FUN_00449c90` | `Y_StParts_GetEntryScriptIndex` | inferred |
| H02 | `y_stparts.c` | 00449d60 | `FUN_00449d60` | `Y_StParts_MoveCursorToSelectedFloor` | inferred |
| H02 | `y_stparts.c` | 00449fe0 | `FUN_00449fe0` | `Y_StParts_SlideSprite0` | inferred |
| H02 | `y_stparts.c` | 0044a110 | `FUN_0044a110` | `Y_StParts_SlideSprite1` | inferred |
| H02 | `y_stparts.c` | 0044a790 | `FUN_0044a790` | `Y_StParts_WaveVertexCallback` | inferred |
| H02 | `y_stparts.c` | 0044a990 | `FUN_0044a990` | `Y_StParts_DrawWaveBackground` | inferred |
| H02 | `y_stparts.c` | 0044e530 | `FUN_0044e530` | `Y_StParts_RequestEneEngageFollower` | inferred |
| H02 | `y_stparts.c` | 0044f060 | `FUN_0044f060` | `Y_StParts_IsWithinRadiusOfSpawn` | inferred |
| H02 | `y_stparts.c` | 004533e0 | `FUN_004533e0` | `Y_StParts_SetEnemiesDetectDisabled` | inferred |
| H02 | `y_stparts.c` | 00453460 | `FUN_00453460` | `Y_StParts_GetEngagingEnemyRow` | inferred |
| H02 | `y_stparts.c` | 00453470 | `FUN_00453470` | `Y_StParts_SetEngagingEnemyRow` | inferred |
| H02 | `y_stparts.c` | 00453480 | `FUN_00453480` | `Y_StParts_GetEngagingTargetPc` | inferred |
| H02 | `y_stparts.c` | 00453d90 | `FUN_00453d90` | `Y_StParts_BuildEneRoute` | inferred |
| H02 | `y_stparts.c` | 00454620 | `FUN_00454620` | `Y_StParts_MoveEneToSpawnRadiusEdgeTowardTarget` | inferred |
| H02 | `y_stparts.c` | 00454d00 | `FUN_00454d00` | `Y_StParts_IsOpenPassagePos` | inferred |
| H02 | `y_stparts.c` | 00457340 | `FUN_00457340` | `Y_StParts_StartFollowerAid` | inferred |
| H02 | `y_stparts.c` | 00457390 | `FUN_00457390` | `Y_StParts_GetFollowerAidKind` | inferred |
| H02 | `y_stparts.c` | 00457410 | `FUN_00457410` | `Y_StParts_FindFreeKyotoNpcRow` | inferred |
| H02 | `y_stparts.c` | 004589d0 | `FUN_004589d0` | `Y_StParts_SetKyotoNpcPaused` | inferred |
| H02 | `y_stparts.c` | 004589e0 | `FUN_004589e0` | `Y_StParts_AreKyotoNpcsIdle` | inferred |
| H02 | `y_stparts.c` | 00458cb0 | `FUN_00458cb0` | `Y_StParts_CheckKyotoNpcNotice` | inferred |
| H02 | `y_stparts.c` | 00459e00 | `FUN_00459e00` | `Y_StParts_AreOtherKyotoNpcsWaiting` | inferred |
| H02 | `y_stparts.c` | 0045a3b0 | `FUN_0045a3b0` | `Y_StParts_IsTimeLimitLoaded` | inferred |
| H03 | `y_lmap.c` | 00423bf0 | `FUN_00423bf0` | `Y_Misc_IsLMapMenuReady` | inferred |
| H03 | `y_lmap.c` | 00423fc0 | `FUN_00423fc0` | `Y_Misc_StartLMapMenuSlideIn` | inferred |
| H04 | `mt_evtMisc.c` | 00386d50 | `FUN_00386d50` | `evtFormatMemoryTotal` | inferred |
| H04 | `mt_evtMisc.c` | 003897f0 | `FUN_003897f0` | `evtResourceBackupRestore` | inferred |
| H04 | `mt_evtMisc.c` | 0038a0c0 | `FUN_0038a0c0` | `evtSetCameraMode` | inferred |
| H04 | `mt_evtMisc.c` | 0038c830 | `FUN_0038c830` | `evtResetCutFlags` | inferred |
| H04 | `mt_evtMisc.c` | 0038d910 | `FUN_0038d910` | `evtNpcDeactivateIfHidden` | inferred |
| H05 | `mt_evtMain.c` | 00361b60 | `FUN_00361b60` | `evtWorkInsertNode` | inferred |
| H05 | `mt_evtMain.c` | 00362120 | `FUN_00362120` | `evtMainSetResourcesRunning` | inferred |
| H05 | `mt_evtMain.c` | 00362240 | `FUN_00362240` | `evtMainRefreshResourcesPaused` | inferred |
| H05 | `mt_evtMain.c` | 00362ff0 | `FUN_00362ff0` | `evtMainFormatMemoryTotalIfPaused` | inferred |
| H05 | `mt_evtMain.c` | 0036e140 | `FUN_0036e140` | `evtEventViewerUpdateCustomEvent` | inferred |
| H05 | `mt_evtMain.c` | 0036f370 | `FUN_0036f370` | `evtEventViewerBeginSession` | inferred |
| H06 | `mt_evtMenu.c` | 0037b2e0 | `FUN_0037b2e0` | `evtMenuControlCameraDrawTitle` | inferred |
| H06 | `mt_evtMenu.c` | 0037b350 | `FUN_0037b350` | `evtMenuControlCameraDrawRow` | inferred |
| H06 | `mt_evtMenu.c` | 00382f30 | `FUN_00382f30` | `evtMenuAnimParamsDrawRow` | inferred |
| H07 | `mt_evtLoadSave.c` | 0038e860 | `FUN_0038e860` | `evtSaveScene` | inferred |
| H07 | `mt_evtLoadSave.c` | 0038f0f0 | `FUN_0038f0f0` | `evtLoadSceneResourceNodes` | inferred |
| H07 | `mt_evtLoadSave.c` | 0038fa10 | `FUN_0038fa10` | `evtLoadCtlCamNode` | inferred |
| H07 | `mt_evtLoadSave.c` | 00393f30 | `FUN_00393f30` | `evtStartNpcLoad` | inferred |
| H08 | `mt_evtMessage.c` | 0039f120 | `FUN_0039f120` | `evtMessageWindowSetLinkRankTitleArg` | inferred |
| H08 | `mt_evtMessage.c` | 0039f750 | `FUN_0039f750` | `evtMessageWindowGetRecordKind` | inferred |
| H09 | `mt_evtPMFileReader.c` | 00398140 | `func_00398140` | `evtPMFileReaderGetEventField` | inferred |
| H09 | `mt_evtPMFileReader.c` | 00398390 | `FUN_00398390` | `evtPMCounterStart` | inferred |
| H09 | `mt_evtPMFileReader.c` | 003983a0 | `FUN_003983a0` | `evtPMCounterStep` | inferred |
| H10 | `k_command.c` | 001c30a0 | `K_Cmd_001c30a0` | `K_Cmd_GET_SP` | inferred |
| H10 | `k_command.c` | 001c3370 | `K_Cmd_001c3370` | `K_Cmd_GET_FATIGUE_COUNTER` | inferred |
| H10 | `k_command.c` | 001c33c0 | `K_Cmd_001c33c0` | `K_Cmd_GET_OLD_FATIGUE_COUNTER` | inferred |
| H10 | `k_command.c` | 001c3410 | `K_Cmd_001c3410` | `K_Cmd_GET_EXP` | inferred |
| H10 | `k_command.c` | 001c3540 | `K_Cmd_001c3540` | `K_Cmd_GET_BAD_STATUS_NO_DOWN` | inferred |
| H10 | `k_command.c` | 001c3dc0 | `K_Cmd_001c3dc0` | `K_Cmd_CLOSE_REPORT_MESSAGE` | inferred |
| H10 | `k_command.c` | 001c3df0 | `FUN_001C3DF0` | `K_Cmd_SET_MINIMAP_VISIBLE` | inferred |
| H10 | `k_command.c` | 001c3fe0 | `FUN_001C3FE0` | `K_Cmd_HAS_SUPPORT_MEMBER` | inferred |
| H10 | `k_command.c` | 001c4990 | `func_001c4990` | `K_Cmd_SET_FLD_MDL_OVERLAY` | inferred |
| H10 | `k_command.c` | 001c4d90 | `func_001c4d90` | `K_Cmd_GET_SAVED_EQUIPMENT_RANK` | inferred |
| H10 | `k_command.c` | 001c4df0 | `func_001c4df0` | `K_Cmd_GET_SAVED_EQUIPMENT_ID` | inferred |
| H10 | `k_command.c` | 001c5340 | `func_001c5340` | `K_Cmd_PLAY_COMMON_SE` | inferred |
| H10 | `k_command.c` | 001c5400 | `func_001c5400` | `K_Cmd_PLAY_BATTLE_BANK_SE_8` | inferred |
| H10 | `k_command.c` | 001c5550 | `func_001c5550` | `K_Cmd_QUEUE_SOUND` | inferred |
| H10 | `k_command.c` | 001c55b0 | `func_001c55b0` | `K_Cmd_PLAY_ENV_SOUND` | inferred |
| H10 | `k_command.c` | 001c5d30 | `func_001c5d30` | `K_Cmd_START_TIME_LIMIT_CHECK` | inferred |
| H10 | `k_command.c` | 001c5d80 | `func_001c5d80` | `K_Cmd_WAIT_TIME_LIMIT_GAME_OVER` | inferred |
| H10 | `k_command.c` | 001c5eb0 | `func_001c5eb0` | `K_Cmd_ROLL_PARTY_FATIGUE` | inferred |
| H11 | `k_vpad.c` | 001e7540 | `func_001e7540` | `K_VPad_DumpImageToHost` | inferred |
| H11 | `k_vpad.c` | 001e7720 | `func_001e7720` | `K_VPad_CaptureScreenshotToHost` | inferred |
| H12 | `k_draw.c` | 001a4b40 | `K_Draw_001a4b40` | `K_Draw_DestroyColorBoxTask` | inferred |
| H12 | `k_draw.c` | 001a50f0 | `func_001a50f0` | `K_Draw_UpdateCircleTask` | inferred |
| H12 | `k_draw.c` | 001a5280 | `func_001a5280` | `K_Draw_DestroyCircleTask` | inferred |
| H12 | `k_draw.c` | 001a5320 | `func_001a5320` | `K_Draw_CreateCircleTask` | inferred |
| H12 | `k_draw.c` | 001a56b0 | `func_001a56b0` | `K_Draw_SetCircleDrawEnabled` | inferred |
| H12 | `k_draw.c` | 001a56c0 | `func_001a56c0` | `K_Draw_SetCircleModel` | inferred |
| H12 | `k_draw.c` | 001a56d0 | `func_001a56d0` | `K_Draw_SetCircleCenter` | inferred |
| H12 | `k_draw.c` | 001a5700 | `func_001a5700` | `K_Draw_SetCircleColor` | inferred |
| H12 | `k_draw.c` | 001a57a0 | `func_001a57a0` | `K_Draw_SetCircleArc` | inferred |
| H13 | `k_clump.c` | 001a7660 | `func_001a7660` | `K_Clump_HasBlendPassEntries` | inferred |
| H13 | `k_clump.c` | 001a7b50 | `func_001a7b50` | `K_Clump_DrawPrimaryPass` | inferred |
| H13 | `k_clump.c` | 001a7fc0 | `func_001a7fc0` | `K_Clump_DrawSecondaryPass` | inferred |
| H13 | `k_clump.c` | 001a8140 | `func_001a8140` | `K_Clump_DrawBlendPass` | inferred |
| H14 | `k_data.c` | 001b7d00 | `func_001b7d00` | `K_Data_StartSoundStreamLoad` | inferred |
| H14 | `k_data.c` | 001b7d60 | `func_001b7d60` | `K_Data_IsSoundStreamLoaded` | inferred |
| H14 | `k_data.c` | 001b8cf0 | `func_001b8cf0` | `K_Data_ReleaseModelDescriptor` | inferred |
| H15 | `k_field.c` | 001bab40 | `func_001bab40` | `K_Field_GetFieldVariant` | inferred |
| H16 | `k_misc.c` | 001a5cd0 | `func_001a5cd0` | `K_Misc_UpdateDayTypeFlags` | inferred |
| H17 | `mt_sceneFunc.c` | 003bb0c0 | `FUN_003bb0c0` | `MT_Scene_SetResRenderTexShadowMode` | inferred |
| H17 | `mt_sceneFunc.c` | 003bb390 | `FUN_003bb390` | `MT_Scene_LinkCameraRes` | inferred |
| H17 | `mt_sceneFunc.c` | 003bb400 | `FUN_003bb400` | `MT_Scene_UnlinkCameraRes` | inferred |
| H18 | `mt_scene.c` | 003b58c0 | `FUN_003b58c0` | `MT_Scene_SetFieldVariant` | inferred |
| H18 | `mt_scene.c` | 003b82c0 | `MT_Scene_SetResEnabled` | `MT_Scene_SetResPaused` | inferred |
| H18 | `mt_scene.c` | 003b8310 | `MT_Scene_SetResEnabledById` | `MT_Scene_SetResPausedById` | inferred |
| H18 | `mt_scene.c` | 003b83d0 | `FUN_003b83d0` | `MT_Scene_SkipAllResFrames` | inferred |
| P01 | `y_misc.c` | 00424f10 | `FUN_00424f10` | `Y_Misc_ScrCmd_GET_OPENED_BOX_KIND` | provisional |
| P01 | `y_misc.c` | 00425270 | `FUN_00425270` | `Y_Misc_ScrCmd_STRATUM_CFG_SET_PREVIOUS_BLOCK` | provisional |
| P01 | `y_misc.c` | 004252a0 | `FUN_004252a0` | `Y_Misc_ScrCmd_STRATUM_CFG_SET_NEW_BLOCK_FLAG` | provisional |
| P01 | `y_misc.c` | 0042fd80 | `FUN_0042fd80` | `Y_Misc_FindSmapStairsEntrance` | provisional |
| P01 | `y_misc.c` | 00430270 | `FUN_00430270` | `Y_Misc_GetStaireDispBox` | provisional |
| P01 | `y_misc.c` | 00431880 | `FUN_00431880` | `Y_Misc_CountFollowerCellVisit` | provisional |
| P01 | `y_misc.c` | 004332f0 | `FUN_004332f0` | `Y_Misc_FlipFollowerHandAfterRoomSteps` | provisional |
| P01 | `y_misc.c` | 004333d0 | `FUN_004333d0` | `Y_Misc_FlipFollowerStraightSideAfterRoomSteps` | provisional |
| P01 | `y_misc.c` | 004339d0 | `FUN_004339d0` | `Y_Misc_PickFollowerLeastVisitedDirection` | provisional |
| P01 | `y_misc.c` | 004344f0 | `FUN_004344f0` | `Y_Misc_ComputeFollowerFormationPoint` | provisional |
| P01 | `y_misc.c` | 00434c90 | `FUN_00434c90` | `Y_Misc_AssignFollowerQueueIndex` | provisional |
| P01 | `y_misc.c` | 00435440 | `FUN_00435440` | `Y_Misc_CountHurtMembersNear` | provisional |
| P01 | `y_misc.c` | 00437e00 | `FUN_00437e00` | `Y_Misc_RequestFollowerEndGatherReport` | provisional |
| P01 | `y_misc.c` | 00437e20 | `FUN_00437e20` | `Y_Misc_IsFollowerNotGathered` | provisional |
| P01 | `y_misc.c` | 0043a0b0 | `FUN_0043a0b0` | `Y_Misc_FollowerSeesFoeNearHero` | provisional |
| P01 | `y_misc.c` | 0043a960 | `FUN_0043a960` | `Y_Misc_UpdateFollowerAid` | provisional |
| P01 | `y_misc.c` | 0043a9d0 | `FUN_0043a9d0` | `Y_Misc_ChooseFollowerHealSkill` | provisional |
| P01 | `y_misc.c` | 0043bf50 | `FUN_0043bf50` | `Y_Misc_UpdateFollowerReviveApproach` | provisional |
| P01 | `y_misc.c` | 0043c730 | `FUN_0043c730` | `Y_Misc_IsFollowerFree` | provisional |
| P01 | `y_misc.c` | 0043c910 | `FUN_0043c910` | `Y_Misc_GetFieldUnitHp` | provisional |
| P02 | `y_stparts.c` | 00447f90 | `FUN_00447f90` | `Y_StParts_GetEntryCursorPos` | provisional |
| P02 | `y_stparts.c` | 0044a420 | `FUN_0044a420` | `Y_StParts_DrawBlockTabFadeIn` | provisional |
| P02 | `y_stparts.c` | 0044f300 | `FUN_0044f300` | `Y_StParts_RetargetNearerPartyMember` | provisional |
| P02 | `y_stparts.c` | 004501b0 | `FUN_004501b0` | `Y_StParts_UpdateEneChaseStates` | provisional |
| P02 | `y_stparts.c` | 00450b30 | `FUN_00450b30` | `Y_StParts_UpdateEneChaseStatesAlt` | provisional |
| P02 | `y_stparts.c` | 004514a0 | `FUN_004514a0` | `Y_StParts_FindEneChasePath` | provisional |
| P02 | `y_stparts.c` | 00451d70 | `FUN_00451d70` | `Y_StParts_PlanEneReturnRoute` | provisional |
| P02 | `y_stparts.c` | 004523c0 | `FUN_004523c0` | `Y_StParts_SwitchRouteChaseTarget` | provisional |
| P02 | `y_stparts.c` | 00452a70 | `FUN_00452a70` | `Y_StParts_ReplanRouteChase` | provisional |
| P02 | `y_stparts.c` | 00452f70 | `FUN_00452f70` | `Y_StParts_FindStairsEntrancePos` | provisional |
| P02 | `y_stparts.c` | 00454110 | `FUN_00454110` | `Y_StParts_UpdateEneThinkOpenField` | provisional |
| P02 | `y_stparts.c` | 00454400 | `FUN_00454400` | `Y_StParts_IsStandablePos` | provisional |
| P02 | `y_stparts.c` | 00454a70 | `FUN_00454a70` | `Y_StParts_MoveEneToSpawnRadiusEdgeToward` | provisional |
| P02 | `y_stparts.c` | 00454f50 | `FUN_00454f50` | `Y_StParts_StepEneAroundTarget` | provisional |
| P02 | `y_stparts.c` | 004573d0 | `FUN_004573d0` | `Y_StParts_GetFollowerAidTarget` | provisional |
| P02 | `y_stparts.c` | 00458870 | `FUN_00458870` | `Y_StParts_BeginKyotoNpcFoundSequence` | provisional |
| P02 | `y_stparts.c` | 00458920 | `FUN_00458920` | `Y_StParts_EndKyotoNpcFoundSequence` | provisional |
| P02 | `y_stparts.c` | 00458a80 | `FUN_00458a80` | `Y_StParts_IsKyotoPauseWaypoint` | provisional |
| P02 | `y_stparts.c` | 00458b00 | `FUN_00458b00` | `Y_StParts_NextKyotoNpcRound` | provisional |
| P02 | `y_stparts.c` | 00458b60 | `FUN_00458b60` | `Y_StParts_FinishKyotoNpcSearch` | provisional |
| P02 | `y_stparts.c` | 00459790 | `FUN_00459790` | `Y_StParts_CheckKyotoNpcSightWhileHiding` | provisional |
| P03 | `y_lmap.c` | 00423ba0 | `FUN_00423ba0` | `Y_Misc_ReleaseLMapMenuSelection` | provisional |
| P03 | `y_lmap.c` | 00423fe0 | `func_00423fe0` | `Y_Misc_GetCenteredOffset` | provisional |
| P04 | `mt_evtMisc.c` | 00386e50 | `FUN_00386e50` | `evtDrawResourceAxes` | provisional |
| P04 | `mt_evtMisc.c` | 00388ff0 | `FUN_00388ff0` | `evtResourceBackupFree` | provisional |
| P04 | `mt_evtMisc.c` | 003890e0 | `FUN_003890e0` | `evtResourceBackupSave` | provisional |
| P04 | `mt_evtMisc.c` | 00389b50 | `FUN_00389b50` | `evtChildTemplateCopy` | provisional |
| P04 | `mt_evtMisc.c` | 00389d80 | `FUN_00389d80` | `evtChildTemplatePaste` | provisional |
| P04 | `mt_evtMisc.c` | 00389f40 | `FUN_00389f40` | `evtChildTemplateFree` | provisional |
| P04 | `mt_evtMisc.c` | 0038a0b0 | `FUN_0038a0b0` | `evtGetCameraMode` | provisional |
| P04 | `mt_evtMisc.c` | 0038a140 | `FUN_0038a140` | `evtEaseClipboardCopy` | provisional |
| P04 | `mt_evtMisc.c` | 0038a180 | `FUN_0038a180` | `evtEaseClipboardPaste` | provisional |
| P04 | `mt_evtMisc.c` | 0038a590 | `FUN_0038a590` | `evtCameraSnapshotSave` | provisional |
| P04 | `mt_evtMisc.c` | 0038a6c0 | `FUN_0038a6c0` | `evtCameraEnterEditor` | provisional |
| P04 | `mt_evtMisc.c` | 0038a730 | `FUN_0038a730` | `evtCameraApplySelection` | provisional |
| P04 | `mt_evtMisc.c` | 0038a7c0 | `FUN_0038a7c0` | `evtGetCameraFlatAxes` | provisional |
| P04 | `mt_evtMisc.c` | 0038a920 | `FUN_0038a920` | `evtLightBurstSaveRow` | provisional |
| P04 | `mt_evtMisc.c` | 0038ab00 | `FUN_0038ab00` | `evtLightBurstCreate` | provisional |
| P04 | `mt_evtMisc.c` | 0038af70 | `FUN_0038af70` | `evtLightBurstRestoreRow` | provisional |
| P04 | `mt_evtMisc.c` | 0038b140 | `FUN_0038b140` | `evtLightBurstRelease` | provisional |
| P04 | `mt_evtMisc.c` | 0038b2c0 | `FUN_0038b2c0` | `evtLightBurstApplyRow` | provisional |
| P04 | `mt_evtMisc.c` | 0038b550 | `FUN_0038b550` | `evtLightBurstApply` | provisional |
| P04 | `mt_evtMisc.c` | 0038b600 | `FUN_0038b600` | `evtBuildLightDirMatrix` | provisional |
| P04 | `mt_evtMisc.c` | 0038b6e0 | `FUN_0038b6e0` | `evtEditResizeTimeline` | provisional |
| P04 | `mt_evtMisc.c` | 0038b960 | `FUN_0038b960` | `evtEditInsertFrames` | provisional |
| P04 | `mt_evtMisc.c` | 0038bc70 | `FUN_0038bc70` | `evtEditShiftJumpFrames` | provisional |
| P04 | `mt_evtMisc.c` | 0038c540 | `FUN_0038c540` | `evtSlightSampleAtFrame` | provisional |
| P04 | `mt_evtMisc.c` | 0038da10 | `FUN_0038da10` | `evtChildHasPathBlock` | provisional |
| P05 | `mt_evtMain.c` | 00361f60 | `func_00361f60` | `evtWorkCountChildrenByGroup` | provisional |
| P05 | `mt_evtMain.c` | 00362390 | `FUN_00362390` | `evtMainStepFrameByPad` | provisional |
| P05 | `mt_evtMain.c` | 003625e0 | `FUN_003625e0` | `evtMenuFlyCameraStep` | provisional |
| P05 | `mt_evtMain.c` | 00362f20 | `FUN_00362f20` | `evtMainToggleCameraMode` | provisional |
| P05 | `mt_evtMain.c` | 00362fa0 | `FUN_00362fa0` | `evtWorkResetOpenMessageWindow` | provisional |
| P05 | `mt_evtMain.c` | 00366ea0 | `FUN_00366ea0` | `evtMenuNodeOffsetCommit` | provisional |
| P05 | `mt_evtMain.c` | 00367190 | `FUN_00367190` | `evtMenuControlCameraCommit` | provisional |
| P05 | `mt_evtMain.c` | 00367440 | `FUN_00367440` | `evtMenuSpriteCommit` | provisional |
| P05 | `mt_evtMain.c` | 003674b0 | `FUN_003674b0` | `evtMenuEditWindowCommit` | provisional |
| P05 | `mt_evtMain.c` | 003689c0 | `FUN_003689c0` | `evtMenuDebugCommit` | provisional |
| P05 | `mt_evtMain.c` | 0036d320 | `FUN_0036d320` | `evtMenuDrawsStackedPages` | provisional |
| P05 | `mt_evtMain.c` | 0036d470 | `FUN_0036d470` | `evtMenuGetPageColumnShift` | provisional |
| P05 | `mt_evtMain.c` | 0036d500 | `FUN_0036d500` | `evtMenuUpdateFieldEditorWaitState` | provisional |
| P05 | `mt_evtMain.c` | 0036efb0 | `FUN_0036efb0` | `evtMenuDestroyPcModelRes` | provisional |
| P06 | `mt_evtMenu.c` | 00373590 | `FUN_00373590` | `evtMenuSpritePage` | provisional |
| P06 | `mt_evtMenu.c` | 00373700 | `FUN_00373700` | `evtMenuEditWindowPage` | provisional |
| P06 | `mt_evtMenu.c` | 0037b5d0 | `FUN_0037b5d0` | `evtMenuControlCameraPage` | provisional |
| P06 | `mt_evtMenu.c` | 00385990 | `FUN_00385990` | `evtMenuPlacePanel` | provisional |
| P06 | `mt_evtMenu.c` | 00386110 | `FUN_00386110` | `evtMenuGetMovePosWindowVectors` | provisional |
| P06 | `mt_evtMenu.c` | 00386130 | `FUN_00386130` | `evtMenuOpenMovePosWindow` | provisional |
| P06 | `mt_evtMenu.c` | 00386210 | `FUN_00386210` | `evtMenuGetKubiWindowVectors` | provisional |
| P06 | `mt_evtMenu.c` | 00386230 | `FUN_00386230` | `evtMenuOpenKubiRotWindow` | provisional |
| P06 | `mt_evtMenu.c` | 00386310 | `FUN_00386310` | `evtMenuOpenCameraMoveWindow` | provisional |
| P06 | `mt_evtMenu.c` | 00386390 | `FUN_00386390` | `evtMenuGetUnitPickState` | provisional |
| P07 | `mt_evtLoadSave.c` | 0038dad0 | `FUN_0038dad0` | `evtSaveWriteSectionTable` | provisional |
| P07 | `mt_evtLoadSave.c` | 0038e660 | `FUN_0038e660` | `evtSaveWriteRecords` | provisional |
| P08 | `mt_evtMessage.c` | 0039fbd0 | `FUN_0039fbd0` | `evtMessageDrawCardSplit` | provisional |
| P08 | `mt_evtMessage.c` | 003a05b0 | `FUN_003a05b0` | `evtMessageCreateCardSceneEffect` | provisional |
| P08 | `mt_evtMessage.c` | 003a0b50 | `FUN_003a0b50` | `evtMessageUpdateCardDialog` | provisional |
| P09 | `mt_evtPMFileReader.c` | 00397f80 | `FUN_00397f80` | `evtPMFileReaderCreateTaskForViewer` | provisional |
| P09 | `mt_evtPMFileReader.c` | 003982d0 | `func_003982d0` | `evtPMFileReaderIsKnownEventKey` | provisional |
| P10 | `mt_evtCustomEvent.c` | 003983e0 | `FUN_003983e0` | `evtCustomEventHiruSasoiMessageIndex` | provisional |
| P10 | `mt_evtCustomEvent.c` | 0039d1c0 | `FUN_0039d1c0` | `evtCustomEventDrawGameOverChoices` | provisional |
| P10 | `mt_evtCustomEvent.c` | 0039e6f0 | `FUN_0039e6f0` | `evtIsDebugKeysEnabled` | provisional |
| P10 | `mt_evtCustomEvent.c` | 0039e7c0 | `FUN_0039e7c0` | `evtCustomEventDetachAllNpcModels` | provisional |
| P11 | `mt_misc.c` | 00394ce0 | `FUN_00394ce0` | `evtPMCreateDefaultPm1` | provisional |
| P11 | `mt_misc.c` | 00394d60 | `FUN_00394d60` | `evtPMCreateDefaultPm2` | provisional |
| P11 | `mt_misc.c` | 00394df0 | `FUN_00394df0` | `evtPMCreateDefaultPm3` | provisional |
| P11 | `mt_misc.c` | 00395200 | `FUN_00395200` | `mtMiscRandomRange` | provisional |
| P11 | `mt_misc.c` | 00395430 | `FUN_00395430` | `mtMiscRequestBustUp` | provisional |
| P11 | `mt_misc.c` | 003954e0 | `FUN_003954e0` | `mtMiscDismissBustUp` | provisional |
| P11 | `mt_misc.c` | 00395910 | `FUN_00395910` | `mtMiscRequestResourceAxes` | provisional |
| P11 | `mt_misc.c` | 00396270 | `FUN_00396270` | `mtMiscRequestEffectAtPosition` | provisional |
| P11 | `mt_misc.c` | 00397030 | `FUN_00397030` | `mtMiscDestroyKomaSlot` | provisional |
| P12 | `k_vpad.c` | 001e2930 | `func_001e2930` | `K_VPad_FreeAllFieldResourceNodes` | provisional |
| P12 | `k_vpad.c` | 001e2b10 | `func_001e2b10` | `K_VPad_FreeAllFieldTaskNodes` | provisional |
| P12 | `k_vpad.c` | 001e2bd0 | `func_001e2bd0` | `K_VPad_SaveFieldEditorNodes` | provisional |
| P12 | `k_vpad.c` | 001e75b0 | `func_001e75b0` | `K_VPad_RenderCaptureFrame` | provisional |
| P12 | `k_vpad.c` | 001e78c0 | `func_001e78c0` | `K_SceneDraw_CreateScreenQuads` | provisional |
| P12 | `k_vpad.c` | 001e7a60 | `func_001e7a60` | `K_SceneDraw_DestroyScreenQuads` | provisional |
| P12 | `k_vpad.c` | 001e7aa0 | `func_001e7aa0` | `K_SceneDraw_SetScreenQuadMaterial` | provisional |
| P12 | `k_vpad.c` | 001e7b10 | `func_001e7b10` | `K_SceneDraw_ProjectScreenQuad` | provisional |
| P12 | `k_vpad.c` | 001e7c20 | `func_001e7c20` | `K_SceneDraw_DepthToViewZ` | provisional |
| P13 | `k_draw.c` | 001a5000 | `func_001a5000` | `K_Draw_SnapPositionToGround` | provisional |
| P14 | `k_data.c` | 001b8fd0 | `func_001b8fd0` | `K_Data_SelectNpcTalkMessage` | provisional |
| P15 | `k_support.c` | 001d9fd0 | `func_001d9fd0` | `K_Support_IsSupporterReady` | provisional |
| P15 | `k_support.c` | 001ddd30 | `func_001ddd30` | `K_Support_FieldHasMinimap` | provisional |
| P16 | `k_sceneDraw.c` | 001a01c0 | `func_001a01c0` | `K_Scene_IsDarkHourField` | provisional |
| P16 | `k_sceneDraw.c` | 001a0310 | `func_001a0310` | `K_Scene_IsHeroAloneField` | provisional |
| P16 | `k_sceneDraw.c` | 001a2390 | `func_001a2390` | `K_SceneDraw_IsKskWindowAnimating` | provisional |
| P16 | `k_sceneDraw.c` | 001a3be0 | `func_001a3be0` | `K_SceneDraw_SetKskListBoxFlags` | provisional |
| P17 | `k_unit.c` | 001d1a90 | `func_001d1a90` | `K_FldUnit_ArePcMarkerTasksDone` | provisional |
| P17 | `k_unit.c` | 001d1ce0 | `func_001d1ce0` | `K_FldUnit_AreEcMarkerTasksDone` | provisional |
| P17 | `k_unit.c` | 001d3810 | `func_001d3810` | `K_FldUnit_SetEnemyPopHalted` | provisional |
| P18 | `k_dungeon.c` | 001c20b0 | `FUN_001c20b0` | `K_Cmd_CHANGE_FIELD_CLEAR_VARIANT` | provisional |
| P19 | `k_fldCamera.c` | 001d76e0 | `K_Encount_001d76e0` | `K_Encount_GetFloorEnemyMinCount` | provisional |
| P20 | `k_fldFrame.c` | 001afd40 | `func_001afd40` | `K_FldFrame_AddPushPoint` | provisional |
| P21 | `mt_sceneFunc.c` | 003bb180 | `FUN_003bb180` | `MT_Scene_SetResRenderTexShadowModeById` | provisional |
| P21 | `mt_sceneFunc.c` | 003bb620 | `FUN_003bb620` | `MT_Scene_GetCameraResPosition` | provisional |
| P21 | `mt_sceneFunc.c` | 003bc730 | `FUN_003bc730` | `MT_Scene_GetCurveLengthLimited` | provisional |
| P21 | `mt_sceneFunc.c` | 003bc8f0 | `FUN_003bc8f0` | `MT_Scene_GetPathLastSegmentIndex` | provisional |
| P21 | `mt_sceneFunc.c` | 003bceb0 | `FUN_003bceb0` | `MT_Scene_DrawEffectsSorted` | provisional |
| P22 | `mt_scene.c` | 003b6000 | `MT_Scene_003b6000` | `MT_Scene_CreateResModelCharDefault` | provisional |


## Parameter / local renames (N01, 262 pairs in 122 functions)

Applied by <worktree>: word-bounded, code only (strings, comments, `.x` / `->x` members untouched), all pairs of one function in ONE pass (swaps and chains safe),
over the function's extent (marker to next marker) plus the bodies of the `#define` macros the function uses (`Y_HEAL_CASE` spells `skills` / `bestIndex`: renamed with the function or the
unit does not compile). The 3 `stateData` -> `state` rows of `K_Clump_Draw*Pass` went in with the parameter retype and the removal of the cast local (T03). Siblings of 00424880
(`type` -> `memberId`): `GET_MEMBER_COLLECTED_ITEM_COUNT` `type` and `_ID` `pcId` became `memberId` too.

* H01 `Y_Misc_ScrCmd_GET_MEMBER_COLLECTED_ITEM_RANK` (00424880): `type` -> `memberId`
* H01 `Y_Misc_ScrCmd_STRATUM_CFG_SET_SLOT` (004250e0): `flag` -> `slotFlag`, `slot` -> `slotIndex`, `value` -> `slotValue`
* H01 `Y_Misc_SetLmapModelProcRoute` (00425d30): `unk` -> `destination`
* H01 `Y_Misc_DrawTmxQuad` (00427e70): `color` -> `packedRgba`
* H01 `Y_Misc_GetSmapPartyCellOffsetX` (00429ef0): `base` -> `cellOrigin`, `delta` -> `offsetInCell`, `pos` -> `position`, `size` -> `cellSize`, `slot` -> `partySlot`
* H01 `Y_Misc_GetSmapPartyCellOffsetZ` (00429fe0): `base` -> `cellOrigin`, `delta` -> `offsetInCell`, `pos` -> `position`, `size` -> `cellSize`, `slot` -> `partySlot`
* H01 `Y_Misc_GetSmapPosCellOffsetX` (0042a0d0): `base` -> `cellOrigin`, `delta` -> `offsetInCell`, `position` -> `worldPosition`, `size` -> `cellSize`
* H01 `Y_Misc_GetSmapPosCellOffsetZ` (0042a180): `base` -> `cellOrigin`, `delta` -> `offsetInCell`, `position` -> `worldPosition`, `size` -> `cellSize`
* H01 `Y_Misc_GetSmapEnemyCellOffsetX` (0042a230): `base` -> `cellOrigin`, `delta` -> `offsetInCell`, `pos` -> `position`, `size` -> `cellSize`, `slot` -> `enemySlot`
* H01 `Y_Misc_GetSmapEnemyCellOffsetZ` (0042a310): `base` -> `cellOrigin`, `delta` -> `offsetInCell`, `pos` -> `position`, `size` -> `cellSize`, `slot` -> `enemySlot`
* H01 `Y_Misc_GetSmapPosCellOffsetXExact` (0042a3f0): `base` -> `cellOrigin`, `delta` -> `offsetInCell`, `position` -> `worldPosition`, `size` -> `cellSize`
* H01 `Y_Misc_GetSmapPosCellOffsetZExact` (0042a4a0): `base` -> `cellOrigin`, `delta` -> `offsetInCell`, `position` -> `worldPosition`, `size` -> `cellSize`
* H01 `Y_Misc_DrawSmapPartySparkles` (0042cd80): `delay` -> `delayCounter`, `frame` -> `frameCounter`, `strip` -> `sparkleIndex`
* H01 `Y_Misc_SetStaireDispPosition` (00430220): `position` -> `screenPosition`
* H01 `Y_Misc_BuildFollowerRoute` (004343d0): `found` -> `routeComplete`
* H01 `Y_Misc_MoveFollowerTowardTarget` (00434770): `reached` -> `arrived`, `target` -> `targetPosition`, `threshold` -> `replanDistance`
* H01 `Y_Misc_MoveFollowerToFormation` (00434920): `limit` -> `arrivalRadius`, `reach` -> `catchUpRadius`, `target` -> `heroPosition`
* H01 `Y_Misc_SetFollowerFormation` (00434f60): `value` -> `formation`
* H01 `Y_Misc_IsFollowerPaused` (00435260): `active` -> `rowActive`
* H01 `Y_Misc_SetFollowersCombatOrder` (00435370): `value` -> `combatOrder`
* H01 `Y_Misc_FindNearestStairsPos` (00437e80): `nearest` -> `bestDistance`, `output` -> `outPosition`
* H01 `Y_Misc_RequestFollowerSoloBattle` (0043a1a0): `slot` -> `followerSlot`, `value` -> `enemyRow`
* H01 `Y_Misc_SetFollowerMode` (0043c7a0): `slot` -> `followerSlot`, `value` -> `mode`
* H01 `Y_Misc_GetThinkModeBySlot` (0043c7f0): `slot` -> `unitSlot`
* H02 `Y_StParts_DrawFloorListRow` (00448060): `ease` -> `easedX`, `flag` -> `markersEnabled`, `hundreds` -> `hundredsDigit`, `id` -> `block`, `index` -> `rowIndex`, `ones` -> `onesDigit`, `position` -> `rowPosition`, `tens` -> `tensDigit`, `value` -> `floor`
* H02 `Y_StParts_DrawFloorListRowFading` (00448cf0): `fade` -> `fadeAlpha`, `flag` -> `markersEnabled`, `id` -> `block`, `index` -> `rowIndex`, `position` -> `rowPosition`, `value` -> `floor`
* H02 `Y_StParts_GetEntryScriptIndex` (00449c90): `def` -> `tableRow`, `index` -> `entryIndex`
* H02 `Y_StParts_MoveCursorToSelectedFloor` (00449d60): `found` -> `rowFound`, `position` -> `cursorPos`
* H02 `Y_StParts_SlideSprite0` (00449fe0): `duration` -> `frames`, `fromX` -> `startX`, `fromY` -> `startY`, `running` -> `moving`, `toX` -> `endX`, `toY` -> `endY`
* H02 `Y_StParts_SlideSprite1` (0044a110): `duration` -> `frames`, `fromX` -> `startX`, `fromY` -> `startY`, `running` -> `moving`, `toX` -> `endX`, `toY` -> `endY`
* H02 `Y_StParts_WaveVertexCallback` (0044a790): `arg` -> `particleArg`, `dist` -> `distanceFromCentre`, `phase` -> `wavePhase`, `radius` -> `warpedRadius`, `wave` -> `waveOffset`
* H02 `Y_StParts_DrawWaveBackground` (0044a990): `texture` -> `backgroundTexture`
* H02 `Y_StParts_RequestEneEngageFollower` (0044e530): `row` -> `enemyRow`, `value` -> `followerSlot`
* H02 `Y_StParts_IsWithinRadiusOfSpawn` (0044f060): `inside` -> `within`, `position` -> `candidatePoint`, `radius` -> `spawnRadius`
* H02 `Y_StParts_SetEnemiesDetectDisabled` (004533e0): `value` -> `detectDisabled`
* H02 `Y_StParts_SetEngagingEnemyRow` (00453470): `value` -> `enemyRow`
* H02 `Y_StParts_BuildEneRoute` (00453d90): `slot` -> `enemyRow`
* H02 `Y_StParts_MoveEneToSpawnRadiusEdgeTowardTarget` (00454620): `slot` -> `enemyRow`
* H02 `Y_StParts_IsOpenPassagePos` (00454d00): `column` -> `cellColumn`, `localX` -> `xInCell`, `localZ` -> `zInCell`, `row` -> `cellRow`
* H02 `Y_StParts_StartFollowerAid` (00457340): `slot` -> `followerSlot`, `unk` -> `targetSlot`, `value` -> `aidKind`
* H02 `Y_StParts_GetFollowerAidKind` (00457390): `slot` -> `followerSlot`
* H02 `Y_StParts_FindFreeKyotoNpcRow` (00457410): `entry` -> `row`, `result` -> `freeRow`, `units` -> `rowTable`
* H02 `Y_StParts_SetKyotoNpcPaused` (004589d0): `value` -> `paused`
* H02 `Y_StParts_CheckKyotoNpcNotice` (00458cb0): `config` -> `npcConfig`, `cue` -> `cueProcedure`, `peerWork` -> `otherNpcWork`, `slot` -> `npcSlot`
* H02 `Y_StParts_AreOtherKyotoNpcsWaiting` (00459e00): `slot` -> `npcSlot`
* H02 `Y_StParts_IsTimeLimitLoaded` (0045a3b0): `active` -> `loaded`
* H07 `evtStartNpcLoad` (00393f30): `pending` -> `nextState`
* H08 `evtMessageWindowSetLinkRankTitleArg` (0039f120): `arcana` -> `rank`, `channel` -> `slot`, `eventNo` -> `socialLink`
* H08 `evtMessageWindowGetRecordKind` (0039f750): `arg` -> `recordIndex`
* H09 `evtPMFileReaderGetEventField` (00398140): `outByte` -> `outFieldArg2`, `outFirst` -> `outFieldMajor`, `outHalf` -> `outFieldArg3`, `outSecond` -> `outFieldMinor`
* H10 `K_Cmd_HAS_SUPPORT_MEMBER` (001c3fe0): `found` -> `hit`, `value` -> `pcId`
* H10 `K_Cmd_SET_FLD_MDL_OVERLAY` (001c4990): `resourceId` -> `resTypeId`, `value` -> `overlay`
* H10 `K_Cmd_GET_SAVED_EQUIPMENT_RANK` (001c4d90): `item` -> `savedEquipment`
* H10 `K_Cmd_GET_SAVED_EQUIPMENT_ID` (001c4df0): `item` -> `savedEquipment`
* H10 `K_Cmd_PLAY_COMMON_SE` (001c5340): `mode` -> `pan`
* H10 `K_Cmd_PLAY_BATTLE_BANK_SE_8` (001c5400): `command` -> `variant`, `mode` -> `pan`
* H13 `K_Clump_DrawPrimaryPass` (001a7b50): `stateData` -> `state`
* H13 `K_Clump_DrawSecondaryPass` (001a7fc0): `stateData` -> `state`
* H13 `K_Clump_DrawBlendPass` (001a8140): `stateData` -> `state`
* H17 `MT_Scene_LinkCameraRes` (003bb390): `resId` -> `cameraResId`, `scalar` -> `distance`, `value` -> `targetResId`
* H17 `MT_Scene_UnlinkCameraRes` (003bb400): `resId` -> `cameraResId`
* H18 `MT_Scene_SetFieldVariant` (003b58c0): `value` -> `variant`
* H18 `MT_Scene_SkipAllResFrames` (003b83d0): `value` -> `frames`
* P01 `Y_Misc_ScrCmd_GET_OPENED_BOX_KIND` (00424f10): `result` -> `kind`, `state` -> `userData`
* P01 `Y_Misc_FindSmapStairsEntrance` (0042fd80): `startColumn` -> `stairsBlockColumn`, `startRow` -> `stairsBlockRow`
* P01 `Y_Misc_GetStaireDispBox` (00430270): `output` -> `outBox`
* P01 `Y_Misc_CountFollowerCellVisit` (00431880): `count` -> `visitsHere`
* P01 `Y_Misc_FlipFollowerHandAfterRoomSteps` (004332f0): `pattern` -> `cellPattern`
* P01 `Y_Misc_FlipFollowerStraightSideAfterRoomSteps` (004333d0): `pattern` -> `cellPattern`
* P01 `Y_Misc_PickFollowerLeastVisitedDirection` (004339d0): `best` -> `lowestVisitCount`
* P01 `Y_Misc_ComputeFollowerFormationPoint` (004344f0): `gap` -> `distanceToCover`, `mode` -> `formationSlot`, `point` -> `resultPoint`
* P01 `Y_Misc_AssignFollowerQueueIndex` (00434c90): `member` -> `queuedId`, `used` -> `idUsed`
* P01 `Y_Misc_CountHurtMembersNear` (00435440): `limit` -> `maxHp`, `self` -> `selfRow`, `wounded` -> `hpBelowMax`
* P01 `Y_Misc_RequestFollowerEndGatherReport` (00437e00): `mode` -> `unused`, `slot` -> `followerSlot`
* P01 `Y_Misc_IsFollowerNotGathered` (00437e20): `phase` -> `followState`
* P01 `Y_Misc_FollowerSeesFoeNearHero` (0043a0b0): `other` -> `nearestUnit`
* P01 `Y_Misc_ChooseFollowerHealSkill` (0043a9d0): `bestIndex` -> `bestSkillIndex`, `skills` -> `skillList`, `target` -> `targetSlot`, `user` -> `casterSlot`
* P01 `Y_Misc_UpdateFollowerReviveApproach` (0043bf50): `aim` -> `approachPoint`, `from` -> `followerPosition`, `hero` -> `targetPosition`
* P01 `Y_Misc_GetFieldUnitHp` (0043c910): `index` -> `slotIndex`
* P02 `Y_StParts_GetEntryCursorPos` (00447f90): `selected` -> `block`, `slot` -> `entryIndex`, `spriteY` -> `cursorY`
* P02 `Y_StParts_DrawBlockTabFadeIn` (0044a420): `duration` -> `fadeFrames`, `entry` -> `slotEntry`, `slot` -> `blockSlot`
* P02 `Y_StParts_RetargetNearerPartyMember` (0044f300): `direction` -> `nearestPcIndex`, `distance` -> `distanceToTarget`, `id` -> `newTargetSlot`, `slot` -> `enemyRow`
* P02 `Y_StParts_UpdateEneChaseStates` (004501b0): `delay` -> `waitFrames`, `line` -> `groundProbeLine`, `slot` -> `enemyRow`
* P02 `Y_StParts_UpdateEneChaseStatesAlt` (00450b30): `delay` -> `waitFrames`, `line` -> `groundProbeLine`, `slot` -> `enemyRow`
* P02 `Y_StParts_FindEneChasePath` (004514a0): `slot` -> `enemyRow`
* P02 `Y_StParts_PlanEneReturnRoute` (00451d70): `startColumn` -> `startX`
* P02 `Y_StParts_SwitchRouteChaseTarget` (004523c0): `gridX` -> `memberColumn`, `gridZ` -> `memberRow`, `slot` -> `enemyRow`
* P02 `Y_StParts_ReplanRouteChase` (00452a70): `delta` -> `movement`, `pcSlot` -> `partySlot`, `playerX` -> `memberColumn`, `playerZ` -> `memberRow`, `slot` -> `enemyRow`
* P02 `Y_StParts_FindStairsEntrancePos` (00452f70): `blockCol` -> `blockColumn`, `startCol` -> `stairsBlockColumn`, `startRow` -> `stairsBlockRow`
* P02 `Y_StParts_IsStandablePos` (00454400): `ray` -> `probeRay`
* P02 `Y_StParts_MoveEneToSpawnRadiusEdgeToward` (00454a70): `slot` -> `enemyRow`, `target` -> `targetPosition`
* P02 `Y_StParts_StepEneAroundTarget` (00454f50): `coin` -> `randomRoll`, `slot` -> `enemyRow`
* P02 `Y_StParts_GetFollowerAidTarget` (004573d0): `slot` -> `followerSlot`
* P02 `Y_StParts_IsKyotoPauseWaypoint` (00458a80): `row` -> `npcSlot`
* P02 `Y_StParts_NextKyotoNpcRound` (00458b00): `work` -> `npcWork`
* P02 `Y_StParts_CheckKyotoNpcSightWhileHiding` (00459790): `closePosition` -> `partyPosition`, `config` -> `npcConfig`, `cue` -> `cueProcedure`, `slot` -> `npcSlot`
* P03 `Y_Misc_GetCenteredOffset` (00423fe0): `a` -> `areaWidth`, `b` -> `areaHeight`, `c` -> `boxWidth`, `d` -> `boxHeight`
* P04 `evtEaseClipboardPaste` (0038a180): `dest` -> `child`
* P04 `evtLightBurstSaveRow` (0038a920): `res` -> `resource`
* P04 `evtLightBurstApply` (0038b550): `list` -> `burst`
* P05 `evtMenuControlCameraCommit` (00367190): `arg` -> `prevPageId`, `mode` -> `pageResult`
* P05 `evtMenuSpriteCommit` (00367440): `arg` -> `prevPageId`, `mode` -> `pageResult`
* P05 `evtMenuEditWindowCommit` (003674b0): `key` -> `prevPageId`, `mode` -> `pageResult`
* P05 `evtMenuDebugCommit` (003689c0): `arg` -> `prevPageId`, `mode` -> `pageResult`
* P06 `evtMenuPlacePanel` (00385990): `z` -> `depth`
* P06 `evtMenuGetUnitPickState` (00386390): `outFirst` -> `outCount`, `outSecond` -> `outSelected`
* P08 `evtMessageUpdateCardDialog` (003a0b50): `phase` -> `dialogPhase`
* P10 `evtCustomEventHiruSasoiMessageIndex` (003983e0): `index` -> `comuId`, `kind` -> `messageSet`
* P11 `evtPMCreateDefaultPm1` (00394ce0): `outBlock` -> `outTable`
* P11 `evtPMCreateDefaultPm2` (00394d60): `outBlock` -> `outTable`
* P11 `evtPMCreateDefaultPm3` (00394df0): `outBlock` -> `outTable`
* P12 `K_VPad_FreeAllFieldResourceNodes` (001e2930): `enabled` -> `releaseResources`
* P12 `K_VPad_FreeAllFieldTaskNodes` (001e2b10): `enabled` -> `releaseResources`
* P12 `K_SceneDraw_CreateScreenQuads` (001e78c0): `count` -> `quadCount`
* P12 `K_SceneDraw_SetScreenQuadMaterial` (001e7aa0): `index` -> `quadIndex`
* P12 `K_SceneDraw_ProjectScreenQuad` (001e7b10): `scale` -> `depth`
* P15 `K_Support_IsSupporterReady` (001d9fd0): `task` -> `supporterTask`
* P15 `K_Support_FieldHasMinimap` (001ddd30): `major` -> `majorId`
* P21 `MT_Scene_SetResRenderTexShadowModeById` (003bb180): `enabled` -> `enable`
* P21 `MT_Scene_GetCameraResPosition` (003bb620): `anchor` -> `cameraRes`, `camera` -> `linkTarget`, `outVec` -> `outPosition`, `scale` -> `distance`
* P21 `MT_Scene_GetPathLastSegmentIndex` (003bc8f0): `code` -> `path`
* P21 `MT_Scene_DrawEffectsSorted` (003bceb0): `res` -> `resListHead`
* H01 `Y_Misc_ScrCmd_GET_MEMBER_COLLECTED_ITEM_COUNT` (00424730): `type` -> `memberId` (sibling of 00424880, same commit); `Y_Misc_ScrCmd_GET_MEMBER_COLLECTED_ITEM_ID` (004245c0): `pcId` -> `memberId`


## Fields (F01 ... F16; 50 rows)

Scoped rename of every member declaration and use of the owner struct (libclang, both preprocessor arms, spelling locations); verification: the changed units + every includer of the changed headers
(14 to 3,799 functions per group), 0 status differences each.

| group | struct.field (offset) | -> | notes |
| --- | --- | --- | --- |
| F01 | `EvtSceneSource` 30 pointer / count fields (0x20 ... 0x110) | `pm1Section02`, `pm1Section02Count`, ... `pm2Section25Count` | mt_misc.c loader + the header (one commit) |
| F02 | `EvtChildNode.unk_02` | `duration` | |
| F03 | `EvtEventWork.unk_65c` | `cameraMode` | |
| F04 | `Field.unk_34` | `fldHidden` | |
| F05 | `FldEvent.unk_f8` | `resumeTimer` | |
| F06 | `FldRootWork.unk_18` | `fieldVariant` | |
| F07 | `FldUnit.unk_188` | `lastLevel` | |
| F08 | `MtScene.unk_14` | `fieldVariant` | |
| F09, F10 | `ResrcLightChar.unk_170`, `ResrcLightNpc.unk_170` | `secondDirMat` | two commits (one per struct view) |
| F11 | `YLmapMenuWork.confirmed` (0x95) | `slideInStarted` | in the H03 commit (4 sites in y_lmap.c); the same-named `datCalendar.c` work is another struct and untouched |
| F12 | `YLmapModelWork.unk_02`, `unk_03` | `destinationIdx`, `highlightIdx` | |
| F13 | `YMapMemberWork.unk_253`, `unk_256` | `blockCount`, `stateFrame` | |
| F14 (+F17) | `YNpcThinkWork` / `YUnitWork` `unk_01`, `unk_1216` | `mode`, `combatOrder` | ONE commit and ONE edit of the `Y_UNIT_WORK_FIELDS` macro lines (the scanner cannot see a macro-body declaration: edited by hand, the 4 scan rows `decl 0` are the macro) + the header comments that quoted `unk_01` / `unk_1216` |
| F15 | `YSpriteWork.unk_18c` | `renderMode` | |
| F16 | `YUnitCtlWork.unk_41` | `detectDisabled` | PARTIAL, see skips |

## Data (D01, 18 rows -> 22 names)

All through `tools/rename.py` with `"old"` (the placeholder spelling), class `inferred`, reasons written from the ELF bytes / code (the review's text was only "verified: code + callers").

`gYFollowerFormation` 007ce6c0, `gYEngagingEnemyRow` 007ce6f4, `gYEngagingTargetPc` 007ce6f0, `gEvtKeyfreeActive` 007ce5f0, `gEvtKeyfreeStartPos` 007ce5f4, `sEvtDefaultUnitScale` 0069d6e8,
`sParamUpDownStatNames` 006a1320 (Academics / Charm / Courage / Strength / Magic / Endurance), `sDefaultPmd1Header` 006a0cd0, `sDefaultPmd2Header` 006a0cf0, `sDefaultPmd3Header` 006a0d50,
`gFldObjScrSize` 007ce238, `gFldObjScrMemory` 007ce23c, `sSoundStreamTask` 007ce214, `sSoundStreamWork` 007ce218, `sHexFormatString` 007cc348 ("0x%x\n"), `sIntPairFormatString` 007cc350 ("%d %d\n"),
`sChoiceNoText` 007cc300 ("NO"), `sChoiceYesText` 007cc304 ("YES"), `sInvalidEffectDataMessage` 006a2c00 ("invalid efeect data!\n", spelled `D_006A2C00_abs`),
`sMdlHandleNotFoundMessage` 006a2d60, `sEffectHandleNotFoundMessage` 006a2d80 (spelled `DAT_006a2d60_str` / `DAT_006a2d80_str`), `sNullText` 007cce78 ("NULL").

**Registry**: `tools/rename.py` with `old` moves an existing registration only. 17 of the data names had none (the address-spelled placeholders resolved by their spelling): without a `name = 0x...; // type:data` line in `config/symbols_recovered.txt` the link checks demoted 16 more units' functions to retail bytes (`link_report`: 9,380 from C / 3,813 from retail bytes, 19 demoted, vs the unchanged 9,396 / 3,797 / 3). The 18 lines were added (D01 commit, like `tools/rename_data.py` does) and the stale `uGpffffba00 = 0x007ce6f0` line removed (it would have been a second name of 007ce6f0); link_report is back to 9,396 / 3,797 / 3. Use `rename_data.py` (or add the lines) for data placeholders without a registry line.

Things the plain rename could not do (hand edits in the same commit, all MATCH):
* **three shared Y globals**: `gYFollowerFormation`, `gYEngagingEnemyRow`, `gYEngagingTargetPc` were declared `extern` in y_misc.c and y_stparts.c (the name_dupes extern-owner gate flags a named
  object declared in two .c files): now declared once in `include/Yajima/y_misc_internal.h` (`s8` / `s16` / `s8`, next to `DAT_007cdb10`). The two spellings of 007ce6f0 (`DAT_007ce6f0` `u8` and the gp
  placeholder `uGpffffba00` `s8`) are ONE `s8` declaration now: both spellings compile to the same accesses (units MATCH).
* four dead `extern u32 DAT_007ce6c0;` lines of the vendor units `src/rw/rpusrdat.c`, `rprandom.c`, `rpworld.c`, `rtanim.c` (never used) removed: renamed, they would have been four more
  declarations of `gYFollowerFormation` as `u32` in vendor code.
* **`sEvtDefaultUnitScale`**: the two decompiler symbols `DAT_0069d6e8` (`u64[]`) and `DAT_0069d6f0` (`f32[]`) are one (1.0, 1.0, 1.0) object (ELF re-read): one `extern const EvtPosition65430`
  (the file's `{u64 xy; f32 z;}` view) and the two reads `.xy` / `.z`: MATCH kept, so the merge is applied.

## Types (T)

* **T01** (34): `EvtPayload<addr>` -> `EvtMessagePayload`, `EvtUnitPosChangeDPayload`, `EvtUnitKubiPayload`, ... (rename only, layout unchanged; 104 occurrences in `mt_evtNode.h` and the reasons of
  `name_sources.txt`; the union members `h<addr>` keep their address spelling: not on the list). 26 units verified.
* **T02 / T03 applied (25)**: `EvtRecordTable.entries` -> `EvtChildNode*`; `YArgTaskWork.resource` -> `ResrcModelChar*` (casts and the `(u32)` store gone in y_misc.c); the `material` local of eight `k_clump.c`
  callbacks -> `RpUserDataArray*` / `RpMaterial*`; `K_Clump_GeometryHasMatUsrData(RpWorld*)`; `K_Clump_CreateBuckets` / `FindIntUsrDataFrame` / `RenderVisibleAtomics` (`RpClump*`),
  `K_Clump_UpdateObjects(RpClump*, RpHAnimHierarchy*)`, `K_Clump_DrawPrimaryPass` / `DrawSecondaryPass` / `DrawBlendPass(KClumpFreeState* state, ...)` (the three `stateData` -> `state` rows with the
  cast local removed; prototypes folded into `k_clump.h`, the local externs of mdlManager.c / k_fldrc.c removed); `evtPMFileReaderUpdateTask`'s `file` local -> `EvtMovieFile*`;
  `Y_StParts_FollowerCureSelf` / `Y_Misc_FollowerSeesFoeNearHero` (`KwlnTask*`); `K_FldFrame_FindTransWallsInClump(RpClump*)`; `K_SceneDraw_SetScreenQuadMaterial(..., KWindowColorData*)`;
  `MT_Scene_CreateResFld(u16, FldrcRes*)`.

## Skipped or changed (and why)

| row(s) | what | reason |
| --- | --- | --- |
| H11 001ed080 / 001ed0b0 / 001ed0d0 / 001ed0f0 / 001ed8a0, P12 001ee220, 4 N rows, C row 001ee230 `AfPackSetColor` | six `eff_after` helpers of the k_vpad.c tail | r2-engui's (they move with the `k_vpad.c` -> `eff_after.c` move): not touched |
| H19 003b55b0 / 003b55d0 / 003b5620 (`MT_Scene_GetEaseCurve`, `MT_Scene_SetEaseCurve`, `MT_Scene_HasFieldModelFile`) + 2 N rows (`index` -> `easeMode`, `color` -> `controlPoints`) | | `name_audit --gate` (name truth `outlier`): three names claiming `mtscene` live in `resrcManager.c` (the unit boundary keeps them there). Kept as placeholders; the owner may instead take unit-conforming names (`resrcMngGetEaseCurve`, `resrcMngSetEaseCurve`, `resrcMngHasFieldModelFile`) |
| P12 001e6af0 `Vpad_BuildRotatedQuad` -> `MT_Scene_BuildRotatedQuad` | existing-name rename | same outlier finding (one `mtscene` name in `k_vpad.c`): not applied, old name kept |
| F16 `YUnitCtlWork.unk_41` | partial | the rename is applied (declaration + the two readers `y_stparts.c:5025 / :5115`); the setter `Y_StParts_SetEnemiesDetectDisabled` keeps its `YUnitWork` alias and `unk_41` (the row asked for the cast fix to `YUnitCtlWork*`): measured, the cast fix costs 94 words (`char` field stored from a `u8` parameter sign-extends: `dsll32 / dsra32`; with a `u8` field the two readers go `lb` -> `lbu`, 2 functions MISMATCH). The YUnitWork 0x41 row stays unapplied as the list says |
| T02 `EvtEventWork.editWindow` -> `KwlnTask*` | | cascade: 41 `func_001a41b0` + `sdkLboxGetFloatValuePtr` calls, a dozen `evtMenuOpen*Window` returns and `s32 window` locals (268 compile errors): not applied |
| T02 `FclCmbEffWork.sceneHandle` -> `KwlnTask*` | | the field is shared with `fclCombineEffect.c` (r2apply-fcl's file, `psModel*` handle API): cross-batch |
| T02 `FldrcRes.collisionWorld` / `shadowCollision` -> `RwObject*` | | the RW callees (`RpWorldAddCamera`, `RpClumpDestroy`, `func_00464020`, ...) take `RpWorld*` / `RpClump*` / `void*`: a vendor-type cascade of ~40 sites |
| T02 `KWindowManagerWork.renderData`, `KWindowTaskWork.renderData` -> `KWindowRenderData*` | | the type is local to k_sceneDraw.c and `K_SceneDraw_*ScreenQuad*` take `RuntimeWork*`: needs the type moved and the callee signatures changed |
| T02 `ResrcEffect.handle` -> `Model*` | | the callees (`mdlEffectSetMatrixPose`, ...) take `MdlEffect*`, not `Model*`: the row's type is wrong for this handle |
| T02 `K_Clump_ApplyMaterialColorScale` local `material` -> `RpMaterial*` | | its callee `K_Fldrc_EnsureMaterialColorBackup(u8*)` takes raw bytes: a cast would only move the cast |
| T02 `mtMiscClearSlotRes` local `value` -> `EvtEffectTable*` | | the local is `slotIndex * 2 + tableAddress` (integer arithmetic): a pointer type would hide the address math, not remove it |
| T03 `K_FldFrame_CreateCollisMoverTask` (param 1), `SetEplSlotStatus` / `StartEplSlot` (param 0, 1) / `StopEplSlot` (param 0) | | the definitions in k_fldFrame.c already have `KwlnTask*` / `ResrcModelChar*`; the rows ask to fold six divergent per-file externs (`void*` / `u32` / `s32` returns, k_unit.c, k_event.c, k_encount.c, k_dungeon.c, k_support.c, y_misc_callees.h) into one header prototype: the callers store the handle in `void*` / `s32` fields, so a real prototype needs those fields retyped first. `StartEplSlot`'s second parameter is passed to a `void*` callee. Not applied |
| C01 (5 rows) | `evtMenuMoveListCursor`, `evtMenuDrawText`, `MT_Scene_WrapAngles`, `MT_Scene_GetAngleDelta`, `Y_Misc_ScrCmd_GET_MEMBER_COLLECTED_ITEM_COUNT` | the accepted text is already in the tree |

## Differences from the review

* Order: H18 / H17 first (note (c)), F11 inside H03, F14 + F17 one commit (macro), `00424880` family in H01, the `stateData` rows with T03.
* C01 texts: the parameter names the N group renamed were quoted in their final form (`003bb620`: `outVec` -> `outPosition`, `scale` -> `distance`; `00434920`: `reach` / `limit` -> `catchUpRadius` /
  `arrivalRadius`). Where a function already had a description block the description part was replaced and the `measured:` notes kept; otherwise a block was added above the function's pragma / tag group.
* Classes: all HIGH names `inferred` (the `reason` is the row's `why`, with `inferred:` prefixed); the data reasons were rewritten from the ELF (see above).
* One extra header edit family: `y_misc_internal.h` comments that quoted `unk_01` / `unk_1216` / `YUnitWork::unk_1216`, the `y_misc.c` comment of the follower state byte, the `y_stparts.c` `unk_41` comment.

## Orpheus references (`git grep` in Orpheus `origin/main` dad603721, excluding parked/p4 and the decomp submodule)

Names the Orpheus port still spells with the OLD names (follow-up for the port, not part of this branch):

* data names: `D_007CC350` (UPSTREAM.md, config/abi_ledger.tsv, config/printf_formats.tsv, docs/decomp_followups.md, docs/p3/bug-classes.md), `D_007CC348`, `D_006A2C00_abs`, `DAT_006a2d60_str`,
  `DAT_006a2d80_str` (config/printf_formats.tsv), `D_007CE238` / `D_007CE23C` (config/port_symbols_manual.txt, docs/p3/M3-REPORT.md);
* functions: `K_Cmd_001c30a0`, `K_Cmd_001c3370`, `K_Cmd_001c33c0`, `K_Cmd_001c3410`, `K_Cmd_001c3540`, `K_Cmd_001c3dc0`, `MT_Scene_003b6000`, `MT_Scene_SetResEnabled`, `MT_Scene_SetResEnabledById`
  (tools/p3/data/twinmap.tsv); type `EvtPayload00364B10` (UPSTREAM.md);
* placeholder spellings of renamed addresses (14 files): UPSTREAM.md (`fun_0038a920`, `func_001a5000`, `func_001a7660`), config/abi_ledger.tsv (`func_001e75b0`), config/mirror_fixes_late.txt
  (`fun_0038a920`, `fun_0038ab00`), config/mirror_zero_init.txt (`fun_003b58c0`), config/port0_views.tsv (`fun_0044f300`, `fun_004501b0`, `fun_00450b30`, `fun_004523c0`, `fun_00458cb0`),
  config/return_ledger.tsv (`func_001a5000`), config/uninit_expected.txt (`func_00423fe0`), config/widescreen_sites.tsv / docs/p3/WIDESCREEN*.{tsv,md} (`fun_0044a420`),
  docs/decomp_followups.md, docs/p3/bug-classes.md (`fun_001c20b0`, `fun_0038a920`, `fun_003b58c0`, `fun_00437e00`, `func_001e75b0`, `func_001e7aa0`), tools/mipsdiff/sigs.txt (`func_00430630`),
  tools/p3/data/override_map.tsv (`func_00424880`, `func_00449c90`).

Struct field names (`unk_65c`, `unk_188`, ...) are too generic to grep; the field renames are by owner struct.

## Gates (epyc `~/p3decomp/r2fld`, container `p3decomp-ci`, tree = a work branch after the merge, compared with the baseline report; times UTC; the numbers below are of the run, the run had the same results)

| gate | result |
| --- | --- |
| `verify.py` full vs the baseline report (status AND normalized_diff) | 14,049 rows, first-party 8,245: MATCH 8,238 / NONMATCHING 7; **0 differences**, 0 COMPILE_ERROR (also 0 against merged571 / merged572 on the earlier tips) |
| per-group verification while applying | the changed units + every includer of a changed header: all `differences: []` |
| `reloc_audit --gate` | rc 0, 0 functions with a wrong call target |
| `name_audit --gate` (registry / ledger / tag agreement, name truth) | rc 0: `provisional gate: 141 provisional name(s), registry line, ledger row and tag agree`; name truth: no finding beyond the baseline (15 on the debt list); every registered address has one name |
| `name_dupes --gate`, `name_truth --gate`, `defuse_check --gate` | rc 0 (defuse: conflicts 0, allowed 33, stale 0) |
| `return_audit --gate` | rc 0, 0 new |
| `ninja protos lint literals data reloc defuse` | rc 0 (data audit: 367 tables, 0 problems; dead-static / dead-extern / dead-function gates 0; decomp_lint 572 files, 0 findings) |
| `proto_conflicts --gate --lint` | rc 0 |
| `eol_check 691e483318` | 88 changed files, 0 wrong line endings |
| `plausibility_audit --gate` (callcast unions unions2 puns launder pragmas rwslots argcast) | rc 0, every flag 0 findings |
| `ninja readability` | rc 0: no count above the baseline (unit-level warnings: only `fclCombineEffect.c`, which has no baseline row at the base either). `readability.py --update --write-docs`: baseline lowered, committed: `fn_placeholder` 1,919 -> 1,655 (-264: 266 placeholder / address-spelled functions named, of which 9 were `fn_addr_named`), `fn_provisional` 0 -> 141 (<= the converted placeholders), `fn_ph_refs` 7,515 -> 6,789, `data_placeholder` 331 -> 305, `field_unk_touched` 433 -> 396, `type_addr_named` 47 -> 13, `fn_nocomment` 563 -> 539, `untyped_decl` 617 -> 588 |
| `pytest tests` | 1,339 passed, 4 skipped, 12 subtests (416 s) |
| `configure.py --force-split` + `ninja` | rc 0, `SLUS_216.21 sha1 3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb OK`, loadable image sha1 `9203646d9aa48ff24eb4ba4b328b02df468a9483` OK |
| `link_report` | 258 candidates, 0 not linked; 9,396 from C / 3,797 from retail's bytes / 3 demoted: **unchanged** (it was 9,380 / 3,813 / 19 until the 18 data registry lines were added, see Data) |
| `progress.py --check-dir progress --readme README.md` | consistent: game code 99.79% (8,238 of 8,245 functions, 3,525,924 of 3,533,252 bytes), whole executable 74.80%, 8,241 essential functions linked from C |
| `gen_game_ids.py --check` | not run (needs the game ISO, which the host does not have; no `include/GameIds` file is touched) |

Scripts (scratch, <worktree>): `mkplan.py` (rename.py plans per group), `grp.py` (rename.py + parameter renames + epyc verify + commit), `nparam.py`, `fgrp.py` / `fapply.py` (field renames from a libclang scan),
`capply.py` (comments), `vh.py` (verify the includers of a header), `gates.sh`, `resolve.py` (the token-wise merge resolver).

# Recovery inventory 137: s16-field: apply the reviewed s15 established-name audit (Kosaka / Yajima / Event + Fcl)

from a work branch (`2b3035a83f`), merged with `p3fes-complete` (`4c73ff43b3`, two docs/progress files only) before the final gates.
One epyc scratch checkout (`~/p3decomp/s16-field`, CI image). Inputs: <worktree> (138 rows: 92 ACCEPT-HIGH, 9 EDIT, 36 COMMENT-ONLY, 1 REJECT), with the
auditor's detail in `s15-audit-field.tsv/.md`, plus the late row at the end of `s15-rev-engine.tsv` (`001ce880;FldUnit.wpnAnimId`, field file). Only the REVIEWER's verdicts were applied.
Ownership is by definition file; every row of this sheet is defined under `src/Kosaka`, `src/Yajima`, `src/Event` (`mt_*`, `Fcl`) or their headers.

## How it was applied

Commits (families are atomic: no family spans two commits; the plans are batched so each tool ran once per batch):

| commit | content |
| --- | --- |
| `k_command.c script command names` | 001c2f20 / 001c37c0 / 001c5400 / 001c5550 / 001c5670 / 001c5870 (six `K_Cmd_*`) |
| `FldDungeonFloorData ...` | `minOccupiedCells` / `maxOccupiedCells` (+ `Field.dungeonMin/MaxOccupiedCells`), `dungeonScriptId` + `K_FldDungeon_RequestNumberedScript` + `FldRootWork.numberedScriptRequest`, `dungeonEplId` |
| `K_Encount follower HP list scripts` | 001d9310 / 001d94d0 / 001d96a0 |
| `K_Clump_CreateMetricsDrawTask -> K_Clump_MetricsDrawReturnNull`, `K_Abort -> K_AbortStub` (+ `K_ABORT_STUB`) | single-family commits |
| batch b1 (9 families) | portal item floor range, `FLD_MAJOR_ANSWER_DUNGEON_41..47`, `DUNGEON_CELL_PATTERN_DEAD_END` + `Y_NpcCellProbeReturn0`, FldrcRes worlds, surface props/scales, requested distance, poison baseline, `K_SceneDraw_DebugTextReturnNull`, `AfPackSectionHasPendingCommands` |
| batch b2 (11 families) | Yajima: inactive follower slot, follower heals (2), engage candidate, `gStratumPartsTask`, `followerModeOrEnemyIndex`, `reaperSeTask`, Nmlist `id` / `onCheck`, YTimer fields, the name-entry `yTimeName*` family, `NameTweenEntry`, `K_FldUnit_RestorePcAttachmentEffectLayers` |
| batch b3 (22 families) | Fcl: task link, spread preview, `psStatusSetSlideTo15Frames`, PS yaw axis, view offsets, shop Nihil bases, persona weapons, fusion weapon flags, result/picker rows, `gFloat0p001`, rank index, deadline reminder rows, money slides, shared shop rows |
| batch b4 + b4f (29 families) | Event: payload members, custom-event work, readers, flags, memory stats, pool counters, clipboard, backup resources, menu cursors, offset commit stub |
| manual | `ResrcMenuPayload.payload.fieldLight` (the field tool refuses the anonymous-union member), `FclTaskLink.itemText` retyped `char*`, the three use-site rows, `FLDRC_FLAG_RENDER_*` sites, parameter / local renames |
| comment commits | the COMMENT-ONLY rows and the prose notes of the ACCEPT rows |
| generated docs | `gen_data_tables_doc.py`, `gen_script_commands.py`, `gen_binding_index.py` re-run; `name_truth.py --prune-stale` |

Tools: `tools/rename.py` (registered functions and data: ledger row `right high s16-field` appended first, name_sources line replaced by the reviewer's evidence), `tools/rename_fields.py`
(members, libclang), and a collision-checked word-boundary substitution for identifiers with no registry row (static inline helpers, file-local statics, constants, macros; the s14 method).
The tool runs used `--no-unit-check`; the status check is the full verify below.


## Hand edits beyond the tools

* `K_Fldrc_DrawOpaque` (site rows): the 14 uses of `COLLISCTL_FLAG_DEBUGDRAW` / `GROUNDSNAP` on `FldrcRes::flags` became `FLDRC_FLAG_RENDER_STATIC` / `FLDRC_FLAG_RENDER_SHADOW` inside that function only (`FLDRC_FLAG_RENDER_STATIC` is `0x80000000u`; MATCH kept).
* Use-site rows: `mt_evtCustomEvent.c` MORAU_PRESENT reads `payload.h003687b0.jumpNotAccepted`; `mt_evtLoadSave.c` PACK_UNIT test reads `payload->kindPackUnit.byte20`; `evtMainUpdateRanJumpNodes` reads `payload.h00368020.probability0..3` (the jump-frame reads keep the `choices` view).
* `FclTaskLink::itemText` is now `char*` (no code reads it); `FclTaskLink::prev` keeps its type.
* Parameters and locals that spelled a renamed member: `minOccupiedCells` / `maxOccupiedCells` (k_sequence.c, k_field.c, k_dungeon.c/.h), `scriptId`, `occupiedCells` / `deadEnds` (locals of `K_FldDungeon_GenerateLayout`), `inactiveSlot` (two follower modes), `K_SceneDraw_DebugTextReturnNull(value, unused, number, message)`.
* `config/argcast_allowlist.txt` keys of the two `(u32)resource->primaryWorldOrClump` casts follow the member rename.
* Prose: every COMMENT-ONLY row and the "fix this comment" notes of the other rows were applied as comments/registry text (name_sources lines of `K_Cmd_GET_FIELD_OBJECT_KIND`, `psModelIsReady`, `psModelIsAnimEnded`, `fclShopGetPersonaStatMask`, `fclShopPickLine`, `Y_Misc_PickFollowerLeastVisitedDirection`, the Fldrc field mentions).

## Skipped / superseded / not done (and why)

* `EvtCustomHolyHogoWork+0x38` (REJECT): nothing renamed; the phantom member `itemIndex` is untouched (layout correction needs its own MATCH check, docs/naming.md:250-63).
* `EvtMessageCard+0x18 depth -> rotationDegrees`: already `rotationZDegrees` at the 608 base (renamed by an earlier batch); left as is.
* `EVT_CARD_PHASE_ADVANCE_TO_SLIDE_OUT` (provisional phase 30): the reviewer said to flag its stale wording separately; not touched.
* `include/Main/datPsModel.h:24-25` (`viewWidth` / `viewHeight` of the same 0x20-byte record, another batch's file): not changed here, coordinate with the owner of `Main/datPsModel.h` (the FclMiscEffectRecord view is `viewOffsetX/Y`).
* `MT_Scene_IsResEnabled` (Scene, returns the pause bit; name inverted): only mentioned in the `EvtMessageResState` comment, rename belongs to its owner.
* `FclShopPersonaSkill` (the struct type) was not renamed to `FclShopPersonaWeapon`; only its `weaponId` member.
* `config/magic_accepted.txt:70` (`A:K_SceneDraw_DebugTextReturnNull:2`, owner-accepted text "baseline positions 180-400") still describes the numbers as screen positions; the reviewer found no proved coordinates, the accepted key is the owner's and was left.
* Not stale: every `current` of the review matched the registry at the 608 base except the `depth` member above.

## Names applied (old -> new)


### Functions and data (tools/rename.py, ledger rows `right high s16-field`)

| kind | old | new |
| --- | --- | --- |
| function 001c2f20 | `K_Cmd_REVIVE_FROM_DOWN` | `K_Cmd_REVIVE_DEAD_PC` |
| function 001c37c0 | `K_Cmd_SET_CAMERA_FOCUS` | `K_Cmd_ROTATE_CAMERA_RELATIVE_TO_PLAYER` |
| function 001c5400 | `K_Cmd_PLAY_BATTLE_BANK_SE_8` | `K_Cmd_PLAY_SPU_BSE_CUE_SLOT_8` |
| function 001c5550 | `K_Cmd_QUEUE_SOUND` | `K_Cmd_REQUEST_BGM` |
| function 001c5670 | `K_Cmd_GET_ENCOUNTER_RESULT` | `K_Cmd_GET_DUNGEON_FLOOR_EFFECT` |
| function 001c5870 | `Cmd_SetResourceValueByte` | `K_Cmd_SET_MODELCHAR_ICON` |
| function 001c0330 | `K_FldDungeon_RequestBlockScript` | `K_FldDungeon_RequestNumberedScript` |
| function 001d9310 | `K_Encount_ListPartyBelow30PercentHp` | `K_Encount_ListFollowersBelow30PercentHp` |
| function 001d94d0 | `K_Encount_ListPoisonedPartyAbove30PercentHp` | `K_Encount_ListPoisonedFollowersAtLeast30PercentHp` |
| function 001d96a0 | `K_Encount_ListPartyBetween30And60PercentHp` | `K_Encount_ListFollowersFrom30ToUnder60PercentHp` |
| function 001a7020 | `K_Clump_CreateMetricsDrawTask` | `K_Clump_MetricsDrawReturnNull` |
| function 0019d400 | `K_Abort` | `K_AbortStub` |
| function 001bff50 | `K_FldDungeon_IsCurrentFloorExplorable` | `K_FldDungeon_IsInPortalItemFloorRange` |
| function 001ad930 | `K_FldFrame_CtlGetTotalDist` | `K_FldFrame_CtlGetRequestedDistTotal` |
| function 001a1540 | `K_SceneDraw_ShowDebugText` | `K_SceneDraw_DebugTextReturnNull` |
| function 001ed9e0 | `AfPackHasEntries` | `AfPackSectionHasPendingCommands` |
| function 0043a9d0 | `Y_Misc_ChooseFollowerHealSkill` | `Y_Misc_TryCastFollowerHeals` |
| function 00424b60 | `Y_Misc_ScrCmd_PARTY_TALK_ASK_HEAL` | `Y_Misc_ScrCmd_PARTY_TALK_TRY_HEAL` |
| function 00439f60 | `Y_Misc_FollowerSeesFoe` | `Y_Misc_CanEngageNearestVisibleFoe` |
| data 007ce6ac | `gSmapTask` | `gStratumPartsTask` |
| function 0045e7e0 | `yTimeLimitReset` | `yTimeNameReset` |
| function 0045b620 | `yTimeLimitDrawScaledSprite` | `yTimeNameDrawScaledSprite` |
| function 0045b830 | `yTimeLimitStartRowTransition` | `yTimeNameStartRowTransition` |
| function 0045b8f0 | `yTimeLimitMoveGridCursor` | `yTimeNameMoveGridCursor` |
| function 0045bcb0 | `yTimeLimitInsertGlyph` | `yTimeNameInsertGlyph` |
| function 0045bd90 | `yTimeLimitUpdateInput` | `yTimeNameUpdateInput` |
| function 0045c530 | `yTimeLimitDrawIdlePulse` | `yTimeNameDrawIdlePulse` |
| function 0045c8c0 | `yTimeLimitDrawButton` | `yTimeNameDrawButton` |
| function 001ce880 | `K_FldUnit_ApplyPcWeaponAnims` | `K_FldUnit_RestorePcAttachmentEffectLayers` |
| function 003d5850 | `fclCombineGetSpreadName` | `fclCombineGetSpreadPreviewNameOrNull` |
| function 003c9fb0 | `psStatusSetSlideFrames` | `psStatusSetSlideTo15Frames` |
| function 003f3e60 | `fclShopHasNewRows` | `fclShopConsumeMatchesUntilNewRow` |
| data 007caf24 | `gFldShadowFarScale` | `gFloat0p001` |
| data 006aedc0 | `sFclShopWeightedMessageRows` | `sFclShopDeadlineReminderRows` |
| function 003eec60 | `fclShopMoneyNodeFade` | `fclShopMoneyNodeRequestSlide` |
| data 007ce5d8 | `gEvtPausedFlag` | `gEvtMemoryStatsEnabled` |
| function 00362ff0 | `evtMainFormatMemoryTotalIfPaused` | `evtMainFormatMemoryTotalIfEnabled` |
| function 00386aa0 | `evtMenuClearSlots` | `evtResetNonWorkPoolByteCounts` |
| function 00386cd0 | `evtSlotTableIdle` | `evtPoolByteCountsZeroExceptWorkAndPm` |
| function 00366ea0 | `evtMenuNodeOffsetCommit` | `evtMenuNodeOffsetCommitReturn0` |
| data 00958970 | `gEvtEaseClipboard` | `gEvtChildClipboard` |
| data 007ce614 | `gEvtEaseClipboardKind` | `gEvtChildClipboardKind` |
| function 0039eb90 | `evtCustomEventReleaseRes` | `evtCustomEventReleaseReservedNpcSlots` |

### Identifiers without a registry row (word-boundary substitution, collision-checked)

| kind | old | new |
| --- | --- | --- |
| identifier | `K_Cmd_REVIVE_FROM_DOWN` | `K_Cmd_REVIVE_DEAD_PC` |
| identifier | `K_Cmd_SET_CAMERA_FOCUS` | `K_Cmd_ROTATE_CAMERA_RELATIVE_TO_PLAYER` |
| identifier | `K_Cmd_PLAY_BATTLE_BANK_SE_8` | `K_Cmd_PLAY_SPU_BSE_CUE_SLOT_8` |
| identifier | `K_Cmd_QUEUE_SOUND` | `K_Cmd_REQUEST_BGM` |
| identifier | `K_Cmd_GET_ENCOUNTER_RESULT` | `K_Cmd_GET_DUNGEON_FLOOR_EFFECT` |
| identifier | `Cmd_SetResourceValueByte` | `K_Cmd_SET_MODELCHAR_ICON` |
| identifier | `K_ABORT` | `K_ABORT_STUB` |
| identifier | `FLD_MAJOR_ANSWER_BLOCK_1` | `FLD_MAJOR_ANSWER_DUNGEON_41` |
| identifier | `FLD_MAJOR_ANSWER_BLOCK_2` | `FLD_MAJOR_ANSWER_DUNGEON_42` |
| identifier | `FLD_MAJOR_ANSWER_BLOCK_3` | `FLD_MAJOR_ANSWER_DUNGEON_43` |
| identifier | `FLD_MAJOR_ANSWER_BLOCK_4` | `FLD_MAJOR_ANSWER_DUNGEON_44` |
| identifier | `FLD_MAJOR_ANSWER_BLOCK_5` | `FLD_MAJOR_ANSWER_DUNGEON_45` |
| identifier | `FLD_MAJOR_ANSWER_BLOCK_6` | `FLD_MAJOR_ANSWER_DUNGEON_46` |
| identifier | `FLD_MAJOR_ANSWER_BLOCK_7` | `FLD_MAJOR_ANSWER_DUNGEON_47` |
| identifier | `DUNGEON_CELL_PATTERN_EXIT` | `DUNGEON_CELL_PATTERN_DEAD_END` |
| identifier | `Y_NpcCellBlocked` | `Y_NpcCellProbeReturn0` |
| identifier | `Y_FindNearbyFoe` | `Y_FindNearbyInactiveFollowerSlot` |
| identifier | `sTimeLimitMaestro` | `sNameEntrySpritePack` |
| identifier | `sTimeLimitTask` | `sNameEntryTask` |
| identifier | `sFclMiscAssistAxis` | `sPsModelYawAxis` |
| identifier | `fclShopLandmarkId` | `fclShopNihilBaseId` |
| identifier | `fclShopOwnsLandmark` | `fclShopOwnsNihilBase` |
| identifier | `fclShopIsOpenCard` | `fclShopIsNihilBase` |
| identifier | `gFclShopPersonaSkills` | `gFclShopPersonaWeapons` |
| identifier | `gFclShopPersonaSkillCount` | `gFclShopPersonaWeaponCount` |
| identifier | `fclShopFindPersonaSkill` | `fclShopFindPersonaWeapon` |
| identifier | `fclShopFindSkillFlag` | `fclShopFindFusionWeaponReceiptFlag` |
| identifier | `fclShopSkillFlagUnset` | `fclShopFusionWeaponFlagUnset` |
| identifier | `fclShopHasCompendiumPersona` | `fclShopHasStockPersonaDifferingFromCompendium` |
| identifier | `fclShopHasLink` | `fclShopIsRequestSkipped` |
| identifier | `FCL_REQUEST_SLOT_REQUIREMENT_CATEGORY` | `FCL_REQUEST_SLOT_REQUIREMENT_NAME_COLUMN` |
| identifier | `fclShopRandomIndex` | `fclShopAdvanceRngReturnZero` |
| identifier | `FCL_MONEY_FADE_IN_FIRST` | `FCL_MONEY_SLIDE_IN_FIRST` |
| identifier | `FCL_MONEY_FADE_OUT_FIRST` | `FCL_MONEY_SLIDE_OUT_FIRST` |
| identifier | `FCL_MONEY_FADE_IN_SECOND` | `FCL_MONEY_SLIDE_IN_SECOND` |
| identifier | `FCL_MONEY_FADE_OUT_SECOND` | `FCL_MONEY_SLIDE_OUT_SECOND` |
| identifier | `FCL_MONEY_CMD_FADE_IN_SECOND` | `FCL_MONEY_CMD_SLIDE_IN_SECOND` |
| identifier | `FCL_MONEY_CMD_FADE_OUT_SECOND` | `FCL_MONEY_CMD_SLIDE_OUT_SECOND` |
| identifier | `sFclShopDateNumber` | `sFclShopDecimalFormat` |
| identifier | `sFclShopLotJourneyRegularStockRow0Entries` | `sFclShopLotSharedRegularStockRow0Entries` |
| identifier | `sFclShopLotJourneyRegularStockRow1Entries` | `sFclShopLotSharedRegularStockRow1Entries` |
| identifier | `sFclShopLotJourneyRegularStockRows` | `sFclShopLotSharedRegularStockRows` |
| identifier | `sFclShopLotJourneyLineARows` | `sFclShopLotSharedLineARows` |
| identifier | `sFclShopLotJourneyLineBRows` | `sFclShopLotSharedLineBRows` |
| identifier | `sFclShopLotJourneyData` | `sFclShopLotSharedData` |
| identifier | `sFclShopSouvenirJourneyRegularStockRow0Entries` | `sFclShopSouvenirSharedRegularStockRow0Entries` |
| identifier | `sFclShopSouvenirJourneyRegularStockRow1Entries` | `sFclShopSouvenirSharedRegularStockRow1Entries` |
| identifier | `sFclShopSouvenirJourneyRegularStockRows` | `sFclShopSouvenirSharedRegularStockRows` |
| identifier | `sFclShopSouvenirJourneyTiers` | `sFclShopSouvenirSharedTiers` |
| identifier | `sFclShopSouvenirJourneyLineARows` | `sFclShopSouvenirSharedLineARows` |
| identifier | `sFclShopSouvenirJourneyLineBRows` | `sFclShopSouvenirSharedLineBRows` |
| identifier | `sFclShopSouvenirJourneyData` | `sFclShopSouvenirSharedData` |
| identifier | `sFclShopElevatorGirlJourneyTiers` | `sFclShopElevatorGirlSharedTiers` |
| identifier | `sFclShopElevatorGirlJourneyLineARows` | `sFclShopElevatorGirlSharedLineARows` |
| identifier | `sFclShopElevatorGirlJourneyLineBRows` | `sFclShopElevatorGirlSharedLineBRows` |
| identifier | `sFclShopElevatorGirlJourneyData` | `sFclShopElevatorGirlSharedData` |
| identifier | `sFclShopCombineJourneyLineARows` | `sFclShopCombineSharedLineARows` |
| identifier | `sFclShopCombineJourneyLineBRows` | `sFclShopCombineSharedLineBRows` |
| identifier | `sFclShopCombineJourneyData` | `sFclShopCombineSharedData` |
| identifier | `EVT_CARD_PHASE_SLIDE_IN` | `EVT_CARD_PHASE_DIM_BACKGROUND` |
| identifier | `EVT_CARD_PHASE_SLIDE_OUT` | `EVT_CARD_PHASE_RESTORE_BACKGROUND` |
| identifier | `EVT_FLAG_QUAKE_ACTIVE` | `EVT_FLAG_QUAKE_STARTED_THIS_FRAME` |
| identifier | `EvtMiscFindNode` | `evtFindResourceBackup` |

### Struct members (tools/rename_fields.py)

| kind | old | new |
| --- | --- | --- |
| member | `FldDungeonFloorData.minRooms` | `minOccupiedCells` |
| member | `FldDungeonFloorData.maxRooms` | `maxOccupiedCells` |
| member | `FldDungeonFloorData.blockId` | `dungeonScriptId` |
| member | `FldDungeonFloorData.effectId` | `dungeonEplId` |
| member | `Field.dungeonMinRooms` | `dungeonMinOccupiedCells` |
| member | `Field.dungeonMaxRooms` | `dungeonMaxOccupiedCells` |
| member | `FldRootWork.blockScriptRequest` | `numberedScriptRequest` |
| member | `FldrcRes.collisionWorld` | `primaryWorldOrClump` |
| member | `FldrcRes.staticCollision` | `staticWorldOrBuckets` |
| member | `FldrcRes.shadowCollision` | `shadowWorldOrClump` |
| member | `FldrcLightParam.color` | `surfaceProps` |
| member | `FldrcFieldConfig.resourceColor` | `resourceSurfaceScale` |
| member | `FldrcFieldConfig.modelColor` | `modelSurfaceScale` |
| member | `FldrcRes.colorA` | `resourceSurfaceScale` |
| member | `FldrcRes.colorB` | `modelSurfaceScale` |
| member | `CollisCtl.totalDist` | `requestedDistTotal` |
| member | `FldUnitStatusWork.lastDamage` | `poisonDistanceBaseline` |
| member | `YUnitWork.mode` | `followerModeOrEnemyIndex` |
| member | `YNpcThinkWork.mode` | `followerModeOrEnemyIndex` |
| member | `YUnitCtlWork.ctlTask` | `reaperSeTask` |
| member | `NmlistNode.owner` | `id` |
| member | `NmlistManager.onUpdate` | `onCheck` |
| member | `YTimerWork.spriteVariant` | `clockAlphaCutoff` |
| member | `YTimerWork.pulseFrame` | `growFrameCounter` |
| member | `NameTweenEntry.startX` | `currentX` |
| member | `NameTweenEntry.startY` | `currentY` |
| member | `NameTweenEntry.stepX` | `stepOrOriginX` |
| member | `NameTweenEntry.stepY` | `stepOrOriginY` |
| member | `FldUnit.wpnAnimId` | `savedWpnEffectLayer` |
| member | `FclTaskLink.secondary_next` | `prev` |
| member | `FclTaskLink.tail_next` | `itemText` |
| member | `FclMiscEffectRecord.viewWidth` | `viewOffsetX` |
| member | `FclMiscEffectRecord.viewHeight` | `viewOffsetY` |
| member | `FclShopPersonaSkill.skill` | `weaponId` |
| member | `FclShopKeyRule.skill` | `weaponId` |
| member | `FclShopSkillNode.elementBits` | `resultItemAttrs` |
| member | `FclShopSkillNode.element` | `resultIconIndex` |
| member | `FclShopSkillNode.amount` | `resultItemId` |
| member | `FclShopSkillInfo.index` | `personaId` |
| member | `FclShopSkillInfo.cost` | `level` |
| member | `FclShopSkillPickNode.info` | `persona` |
| member | `FclShopSlotRow.slot` | `personaId` |
| member | `FclShopSlotItem.category` | `rankIndex` |
| member | `FclShopMoneyWork.targetMoney` | `lastSettledMoney` |
| member | `FclShopMoneyWork.alpha0` | `balanceSlide` |
| member | `FclShopMoneyWork.alpha1` | `priceSlide` |
| member | `FclShopMoneyWork.alphaTimer0` | `balanceSlideTimer` |
| member | `FclShopMoneyWork.alphaTimer1` | `priceSlideTimer` |
| member | `EvtMessageResState.enabled` | `wasPaused` |
| member | `EvtUnitPosChangeDPayload.footstepStream` | `footstepCueSlotMinusOne` |
| member | `EvtPayloadAngle.footstepStream` | `footstepCueSlotMinusOne` |
| member | `EvtFootstepCommitPayload.rotFootstepStream` | `rotFootstepCueSlotMinusOne` |
| member | `EvtFootstepCommitPayload.moveFootstepStream` | `moveFootstepCueSlotMinusOne` |
| member | `EvtPayloadMotion.secondLoop` | `secondNoLoop` |
| member | `EvtUnitModelAttachPayload.text` | `attachPosId` |
| member | `EvtMessageCard.slide` | `dimmerAlpha` |
| member | `EvtCustomWorkB830.skillCount` | `personaCount` |
| member | `EvtCustomWorkB830.skillIndex` | `personaIndex` |
| member | `EvtCustomWorkB830.skills` | `personaIds` |
| member | `EvtCustomWorkB830.activeLink` | `previouslyScheduledLink` |
| member | `EvtCustomGiveRecord.itemId` | `actorResourceId` |
| member | `EvtCustomHolyHogoWork.itemId` | `scheduledLinkId` |
| member | `EvtCustomBasho2SasoiWork.itemIndex` | `secondPlaceId` |
| member | `EvtCustomMessageTaskWork.characterId` | `socialLinkId` |
| member | `EvtCustomMovieTaskWork.stream` | `textureRequest` |
| member | `EvtCustomWorkA560.roll` | `rolledAmount` |
| member | `EvtPMReaderWork.loadDirectory` | `loadPak` |
| member | `EvtPMReaderWork.dirA` | `pm1OrPakRequest` |
| member | `EvtPMReaderWork.dirB` | `pm2Request` |
| member | `EvtPMReaderWork.dirC` | `pm3Request` |
| member | `EvtSceneSource.dirA` | `pm1OrPakRequest` |
| member | `EvtSceneSource.dirB` | `pm2Request` |
| member | `EvtSceneSource.dirC` | `pm3Request` |
| member | `EvtCutinSlot.active` | `startRequested` |
| member | `MtMiscKomaEntry.visible` | `startRequested` |
| member | `EvtEffectSlot.active` | `startRequested` |
| member | `EvtCtlCamPayload.effectBits` | `followResId` |
| member | `EvtCtlCamPayload.effectParam` | `followDistance` |
| member | `EvtCtlCamPayload.scale` | `fov` |
| member | `EvtUnitPosChangeDPayload.updateNode` | `ignoreStop` |
| member | `EvtScenePackedRecord.id` | `startFrame` |
| member | `EvtSceneRecord.id` | `startFrame` |
| member | `EvtSceneSource.pathBlocks` | `slightBlocks` |
| member | `EvtEventWork.paused` | `memoryStatsEnabled` |
| member | `EvtRenderFrame.scale` | `nearPlane` |
| member | `EvtEventWork.type` | `allocationAddress` |
| member | `EvtWorkSlots.parentWindow` | `viewerTask` |
| member | `EvtWorkSlots.windowTask` | `fieldEditorTask` |
| member | `EvtWorkSlots.resourceHandles` | `panelHandles` |
| member | `EvtMenuState.resourceHandles` | `panelHandles` |
| member | `EvtEventWork.nodePageTop` | `nodeCursorRow` |
| member | `EvtEventWork.scroll` | `childCursorRow` |
| member | `EvtEventWork.cursor` | `childListTop` |
| member | `EvtEventWork.editedPage` | `motionCursorRow` |
| member | `EvtEventWork.effectPending` | `markerSphereRequested` |
| member | `EvtEventWork.effectOffset` | `markerSphereCenter` |
| member | `EvtEventWork.effectScale` | `markerSphereRadius` |
| member | `EvtChildPayload.ease` | `ctlCamPayloadWords` |
| member | `EvtMiscWork.nodeCount` | `backupResourceCount` |
| member | `EvtMiscWork.nodeTable` | `backupResources` |
| member | `ResrcMenuPayload.effect` | `fieldLight` |
| member | `EvtPayloadPlacement.entry` | `moveFramesOrAlpha` |
| member | `EvtPayloadPlacement.mode` | `effectEntryIndex` |
| member | `EvtPayloadPlacement.colorParam` | `fadeFrames` |
| member | `EvtPayloadPlacement.target` | `rotation` |
| member | `EvtUnitKubiPayload.position` | `aimAngles` |
| member | `EvtMessagePayload.index` | `displayType` |
| member | `MtEvtMain.sceneId` | `startFrame` |


## Gates (epyc, base the baseline report)

All on epyc after merging `p3fes-complete` (4c73ff43b3), tip below:
* full verify (build/batch.sh): 14,049 results, `build/equal608.py` finds 0 status differences against `merged608.json` (rows 14,049 = 14,049, none added or removed); MATCH 10,247 / NONMATCHING 3,800 / STUB 2; first-party 8,238 MATCH, 7 NONMATCHING. The same equality was measured earlier on the tree before the comment commits.
* `reloc_audit --gate`: 0 functions with a wrong call target; `ninja`: `SLUS_216.21 sha1 3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb OK` (both checksums via the lint/literals/data targets); `link_report.py` unchanged (same unresolvable externals as before); `progress.py --check-dir progress --readme README.md` passes (8,238 of 8,245, 99.79%).
* `readability.py --gate`: no count above the baseline (the baseline was not lowered here); `name_audit --gate` (registry, ledger, tags, truth: the stale `K_Clump_CreateMetricsDrawTask` role finding was pruned, 5 left on the debt list), `name_dupes --gate`, protonames (422 on the baseline, 0 new).
* plausibility with `--callcast --unions --unions2 --puns --launder --argcast --pragmas --rwslots`: pass (the first run flagged `(void*)work->type` at 0036f260: the argcast allowlist key now spells `work->allocationAddress`; the two `(u32)resource->collisionWorld` keys were updated before the run), `defuse_check --gate` (0 conflicts), `return_audit --gate` (0 new), `ninja protos lint literals data`: decomp_lint 590 files, 0 findings.
* `provisional.py check`: 10 names, 13 fields, 1 constant, 0 problems; `provisional.py enums --check`: up to date. `gen_data_tables_doc.py --check`, `gen_binding_index.py --check`, `gen_modder_joins.py --check`, `gen_script_commands.py --check`: current.
* pytest: 1733 passed, 4 skipped, 31 subtests; `eol_check.py`: 443 files changed against the base, 0 with a wrong line ending.


## Orpheus references (git grep -w origin/main of the private Orpheus repo, read-only, excluding parked/)

Renamed decomp identifiers that Orpheus mentions (the decomp-name -> port-name maps must be updated when Orpheus next moves its decomp submodule):

* `config/port_symbols_manual.txt:84-85`: `gFclShopPersonaSkills` -> `gFclShopPersonaWeapons`, `gFclShopPersonaSkillCount` -> `gFclShopPersonaWeaponCount` (data symbols the port binds by name).
* `config/port_symbols_statics.txt:66` and `config/printf_formats.tsv:48`: `sFclShopDateNumber` -> `sFclShopDecimalFormat`.
* `config/mirror_fixes.txt:25-26`: source-text keys of `src/Kosaka/Field/k_fldFrame.c` contain `ctl->totalDist` (now `ctl->requestedDistTotal`): the mirror fix will stop matching until re-keyed.
* `tools/mipsdiff/sigs.txt`: `evtMenuClearSlots`, `evtCustomEventReleaseRes`, `yTimeLimitStartRowTransition`, `yTimeLimitMoveGridCursor`, `yTimeLimitUpdateInput`, `yTimeLimitDrawIdlePulse`, `yTimeLimitDrawButton`, `yTimeLimitReset`.
* `tools/p3/data/twinmap.tsv`: `K_Cmd_SET_CAMERA_FOCUS`, `K_FldDungeon_RequestBlockScript`, `Cmd_SetResourceValueByte`, `K_Cmd_REVIVE_FROM_DOWN`, `evtMenuClearSlots`, `evtSlotTableIdle`, `evtCustomEventReleaseRes`, `yTimeLimit*` (as above), `AfPackHasEntries`.
* `tools/p3/oracle/fields.json:6539`: the `wpnAnimId` member (now `FldUnit.savedWpnEffectLayer`); the oracle file is keyed by member name and must be re-keyed if regenerated (the other renamed members have generic names: `text`, `scale`, `mode`, `index`, `slot`, `skill`, `type`, `id` ...: not searched).
* Prose only: `docs/p3/M3-REPORT.md:447` (`yTimeLimitUpdateInput`, `yTimeLimitMoveGridCursor`), `docs/p3/FRAMERATE.md:85` (`totalDist`), `docs/decomp_followups.md:615-621`, `docs/p3/bug-classes.md:72,691,698` (`gFclShopPersonaSkills`), `docs/platform/crt_callers.tsv` (`yTimeLimitReset`, `yTimeLimitUpdateInput`), `docs/retail_untaken_paths.md:44`.

## Hazards for the train

* Cross-batch one-token edits (all name substitutions): `K_ABORT` / `K_Abort` in `src/Script/scr*.c`, `src/Kernel/Kwln/kwln.c` and `kwlnTask.c`, `src/Battle/btlFormation.c`, `src/_frFont.c`; `gFldShadowFarScale -> gFloat0p001` in `src/Scene/mt_scene.c`; `FclShopSlotItem::rankIndex` in `src/Camp/_h_camp_system.c`; `tools/enum_sites.py` and `tests/test_enum_sites.py` (the `FLD_MAJOR_ANSWER_*` names).
* `config/readability_baseline.json` was not regenerated (the train does it).
* Stop-order note: before the final gate run I ran `rm -f build/s16f-*.log` in my own epyc scratch checkout (untracked batch/verify logs of this batch, i.e. gate output); nothing tracked was deleted or moved, on any host. The scratch checkout `~/p3decomp/s16-field` (a copy of `s14f`) and the local stay for the lead's TO-DELETE review.

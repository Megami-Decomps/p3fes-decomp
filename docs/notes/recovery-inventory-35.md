# Recovery inventory 35: fields-2: the reviewed struct-field names, round 2

(from `p3fes-complete` `ba1d088e8` =; status reference the baseline report). Input: <worktree>
(123 rows at final confidence `high`, fieldrev2's `review-fields-2.tsv`, groups G01..G21). **All 123 rows are applied**, in 23 commits (one per group; G17's
`enemyPaused` row and the `EncounterMapData` retype are their own commits), plus six extra renames the same families need (below). Nothing is merged or published.

Struct fields still have no provenance file (`config/name_sources.txt` and `docs/naming.md` cover functions and globals), so the evidence for a field is the
declaration's own comment (offset, what it holds, the writer and the reader) and the table below, which quotes those comments, as in fields-1.

## Method

- Same tool as round 1 (<worktree>, copied and extended into <worktree>): a libclang 18 scan of all 206 first-party
  translation units (with and without `-DNON_MATCHING`) records the spelling location of every `FIELD_DECL` / `MEMBER_REF_EXPR` of the planned `struct.member`, and
  the rewrite replaces exactly those byte offsets (line endings are never touched; same-named members of other structs, the many `unk_xx`, `kind`, `flag`, `id`,
  `value`, `radius` ..., are not hit). Counts equal the `refs` of the fieldnamer2 xref DB (<worktree>) for every row.
  A re-scan with the old names after each group finds 0 member hits (`f1_left.py`), `f2_stale.py` finds and fixes the `Struct.old` / `Struct->old` spellings in
  comments, docs and config.
- **One new limit**: libclang reports a field declared inside a macro expansion (`Y_UNIT_WORK_FIELDS` in `y_misc_internal.h`, which defines `YUnitWork` and
  `YNpcThinkWork`) at the macro's use site, not in the macro body. `f1_apply.py --allow-decl-mismatch` skips such declaration hits, the macro body lines are edited
  by hand (comments included: the continuation backslashes would be lost by the header rewriter), the uses (outside any macro) are renamed by the scan. Both
  structs get the new name.
- **Every group is verified on the Linux build host** (not on the development PC): `rverify.sh` pushes the branch to the host's bare repo, resets the scratch
  checkout, runs the full `tools/verify.py` in the CI-recipe container (nice 19, 4 CPUs, about 1 min 40 s) and compares **all 14,049 functions by address** with
  the baseline report (`status-identical`, first-party 8,238 MATCH + 7 NONMATCHING of 8,245, 0 COMPILE_ERROR). Result for every group tip: `14049 14049
  differences: []`. For the retypes, `qverify.sh` first verified the including units alone (G07 retype 9 units, G12 50 units / 4,176 functions, G14 55 units /
  3,028 functions, G17 22 units / 1,283 functions).
- I re-read the writers and readers of each field (the producer, the consumer, the callee parameter) before accepting the row; the comments say what I read. No
  row was skipped. Where my reading adds to or differs from the review text, the list at the end says so.

## Commits

| group | commit | content |
| --- | --- | --- |
| G01 | `a08fd4d78` | fldunit-handles: FldUnit task handles, placement, enemyKind, scrMemory (8 fields, 437 uses) |
| G02 | `b848a3610` | field-handles: Field transWallTask, supporterTask, partyPanelTask (3 fields, 92 uses) |
| G03 | `4d166196c` | alt-minor-id: majorId/minorId/altMinorId of the ADMINI_SEQ_FIELD payload views, FldRootWork/MtScene altMinorId, comment swaps |
| G04 | `92fbe9d22` | event-reader-args: eventId / variantId of the ADMINI_SEQ_FIELD2 payload views and FldRootWork.eventId |
| G05 | `5da761195` | dungeon-floor-data: FldDungeonFloorData teleportChance, minRooms, maxRooms, blockId |
| G06 | `2c1a8056a` | fld-event-reaper: FldEvent scriptRequest, talkCooldown; FldReaperWork paused |
| G07 | `659283378` | calendar-comu-encount: ComuSasoiCandidate.socialLink, ComuTable physicalConditions/flagChanges/arcanaBonus, DatGlobal.scenarioIndex, EncounterAreaData.objectGroupId |
| G07 | `1c216d716` | retype: EncounterMapData is twenty EncounterAreaData rows |
| G08 | `efb8ed60e` | bcm-lists: BcmWork/BcmPanel/BcmActionEntry list counters, frames and flags; rowCount -> rowShown, itemCount -> itemShown (19 fields, 264 uses) |
| G09 | `e2e4d1a48` | battle-result: BrCardSetupParams.killCount, BrCardWork.enemyLevel, BrpParamEntry statValue/statGain |
| G10 | `53c34f4a4` | btl-skill-enemy: BtlEnemyData special spoil / attack fields; BtlSkillData hitRate, minHits, maxHits, critRate splits |
| G11 | `c511967fc` | anim-blend-packet: BtlUnitPacket00284f50 blendFrameCount/speed/mode in its three views |
| G12 | `4091a6b8a` | model-shadow-clump: Model shadowAlpha/Target/Step, clumpState (void* -> KClumpFreeState*), MdlAnimEntryTable.refCount |
| G13 | `4ff988b25` | shadow-render-tex: FldShadowRenderTex.largestAtomic in both local definitions |
| G14 | `0a3627b7a` | root-works: KwlnRootWork.hmallocTask (u32 -> KwlnTask*), OpRootWork tasks/selection/idleFrames, ResrcFld.fieldData |
| G15 | `8bee8c6bb` | event-editor: EvtChildNode.value, EvtEventWork.resAxisRequest |
| G16 | `1c97663f5` | shop-trade-row: FclShopListRow costItem1/costAmount1/costItem2/costAmount2 |
| G17 | `f2979425e` | yunit-work-macro: YUnitWork/YNpcThinkWork (Y_UNIT_WORK_FIELDS) treasureFreeTask, dash, paused, scriptRequested, scriptProcIndex |
| G17b | `acb47b579` | yunit-work-enemy-paused: YUnitWork/YNpcThinkWork.enemyPaused (0x40, the YUnitWork alias of the enemy task) |
| G18 | `c4255d0cc` | yunit-ctl-work: YUnitCtlWork mode/waitTask/targetPc/paused/wanderDir/wanderDistance, FldUnitSavedState targetPc/paused (8 fields, 142 uses) |
| G19 | `46264faa9` | yunit-radius: YUnitRadius sightFov, sightDist, waitMin, waitMax, turnMode |
| G20 | `4a9dd0418` | yunit-fx: YCueWork.delayFrames (+ Y_StParts_CreateWaitTask's parameter), YUnitFxConfig sightDist/sightFov/cueDelayFrames/noticeWaitFrames, YUnitFxWork.waitTask |
| G21 | `2977f11eb` | sprite-quad: YSmapCfgSlot.frame, YSmapFloorEntry width/height, YSpriteWork u0/v0/u1/v1/width/height |

## Applied (123 rows + 6 extra renames of the same families)

"Occurrences" are declarations plus uses (every `decl` and `MEMBER_REF_EXPR` of the scan). The comment column is the comment now on the declaration.

| group | struct | offset | type | old | new | occurrences | header comment (evidence) |
| --- | --- | --- | --- | --- | --- | ---: | --- |
| G01 | `FldUnit` | 0x168 | `void *` | `unk_168` | `placement` | 35 | Placement record: the unit's own 'data' (enemies, reapers), the scene spawn marker (party units) or a scene resource (Kyoto NPCs). Readers cast it to FldUnitData* (spawnPos, facing; k_unit.c) or YUnitData* (y_stparts.c), two views of one 0x110 record |
| G01 | `FldUnit` | 0x16c | `KwlnTask *` | `unk_16c` | `thinkTask` | 103 | Think-proc task of the unit: Y_Misc_CreateNpcThinkProcTask (party), Y_StParts_CreateEneThinkProcTask (enemy), Y_StParts_CreateKyotoNpcThinkProcTask (Kyoto NPC); destroyed with the unit. Its workData is a YUnitWork/YNpcThinkWork, a YUnitCtlWork or a YUnitFxWork, by creator |
| G01 | `FldUnit` | 0x170 | `KwlnTask *` | `unk_170` | `moverTask` | 205 | Collision mover task (K_FldFrame_CreateCollisMoverTask on resrc); the task argument of K_FldFrame_ClearMovePoints / AddMovePoint / SetMoverUpdateMode |
| G01 | `FldUnit` | 0x174 | `KwlnTask *` | `unk_174` | `iconTask` | 21 | Field icon draw task (K_Support_CreateFieldIconDrawTask), attached to the model and shown/positioned by func_001dd5f0 / func_001dd5e0 / func_001dd530 |
| G01 | `FldUnit` | 0x178 | `KwlnTask *` | `unk_178` | `materialAnimTask` | 10 | Enemy material animation task (K_FldUnit_CreateEnemyMaterialAnimTask, enemy kind 2 only) |
| G01 | `FldUnit` | 0x180 | `KwlnTask *` | `unk_180` | `badstatTask` | 15 | Bad status control task of a party unit (K_FldUnit_CreateBadstatCtlTask); its workData is a FldUnitStatusWork |
| G01 | `FldUnit` | 0x18c | `s32` | `unk_18c` | `enemyKind` | 45 | Enemy kind: 0 for party units, 1/2/3/5 written by the enemy creator from the encounter mode, 4 by K_FldUnit_CreateReaper; the row of gUnitRadiusTable that the enemy think code reads |
| G01 | `FldUnit` | 0x1b4 | `void *` | `unk_1b4` | `scrMemory` | 11 | Copy of the unit's script file (RwCalloc(fileSize) + memcpy of scrCdvd's file memory, freed with the unit); the script memory handed to scrCreateTaskFromScriptMemory / scrCreateTaskFromHeader |
| G02 | `Field` | 0x1c | `KwlnTask *` | `unk_1c` | `transWallTask` | 10 | Dungeon transparent-wall control task (K_FldDungeon_CreateTransWallCtlTask); the task argument of K_FldDungeon_SetTransWallCollisionTask |
| G02 | `Field` | 0x20 | `KwlnTask *` | `unk_20` | `supporterTask` | 25 | Supporter process task (K_Support_CreateSupporterProcTask); the task argument of K_Support_SetPeriodicDisabled |
| G02 | `Field` | 0x28 | `KwlnTask *` | `unk_28` | `partyPanelTask` | 60 | Party panel draw process task (h_permixefcCreatePartyPanelDrawProcTask); shown/hidden per character by func_0018c0c0 / func_0018bee0, destroyed in K_FldEvent_UpdateFldEventTask |
| G03 | `CalendarFieldSequenceData` | 0x0 | `u16` | `unk_00` | `majorId` | 3 | Field major id (gGlobalWork.savedFldMajorId) |
| G03 | `CalendarFieldSequenceData` | 0x2 | `u16` | `unk_02` | `minorId` | 3 | Field minor id (gGlobalWork.savedFldMinorId) |
| G03 | `CalendarFieldSequenceData` | 0x8 | `u16` | `unk_08` | `altMinorId` | 3 | Alternate minor id, 0: the field root derives it with K_Fldrc_GetAltMinorId |
| G03 | `ComuFieldSeqReq` | 0x8 | `u16` | `unk_08` | `altMinorId` | 5 | Alternate minor id, always 0 here (the field root then derives it with K_Fldrc_GetAltMinorId) |
| G03 | `FieldSequenceData` | 0x0 | `u16` | `unk_00` | `majorId` | 3 | Field major id (K_Seq_CallField reads it as func_001ba5f0's majorId) |
| G03 | `FieldSequenceData` | 0x2 | `u16` | `unk_02` | `minorId` | 3 | Field minor id |
| G03 | `FieldSequenceData` | 0x8 | `u16` | `unk_08` | `altMinorId` | 3 | Alternate minor id (script parameter 3; the field root derives it when 0) |
| G03 | `FldRootWork` | 0x1a | `s16` | `unk_1a` | `altMinorId` | 8 | Alternate minor id of the field (MINORID, or MINORID + 100..700 for time of day and season): the event reader's out value, func_001ba5f0's last field parameter or K_Fldrc_GetAltMinorId; handed to FUN_003b5980 (MtScene.altMinorId), returned by func_001bab50 |
| G03 | `MtScene` | 0x16 | `s16` | `unk_16` | `altMinorId` | 10 | Alternate minor id: starts as fldMinorId in MT_Scene_Load, FUN_003b5980 overwrites it with FldRootWork.altMinorId; the key K_Fldrc_Init gives FUN_001b6100 for the environment file |
| G04 | `ComuTimerSeqReq` | 0x10 | `u32` | `unk_10` | `variantId` | 14 | Variant id: the event reader's variantId (writers store 1, 2, 4 or a prompt argument) |
| G04 | `FldRootWork` | 0xc | `s32` | `unk_0c` | `eventId` | 2 | Event id handed to the event reader FUN_00397ec0(eventId, variantId, field14, useAllocatedTables) by func_001ba5f0 (its param11); stored only, never read back |
| G04 | `ScrComuEventReq` | 0x10 | `u32` | `unk_10` | `variantId` | 4 | Variant id: the event reader's variantId (the prompt entry's arg / the output of FUN_003bffa0) |
| G04 | `SocialLinkSequenceData` | 0xc | `u32` | `unk_0c` | `eventId` | 3 | Event id: the event reader's eventId (SeqField2.eventId in k_sequence.c) |
| G04 | `SocialLinkSequenceData` | 0x10 | `u32` | `unk_10` | `variantId` | 3 | Variant id: the event reader's variantId |
| G04 | `SeqField2` | 0x0c | `s32` | `eventParam0` | `eventId` | 3 | Event id: func_001ba5f0's param eventId, FUN_00397ec0's eventId |
| G04 | `SeqField2` | 0x10 | `s32` | `eventParam1` | `variantId` | 2 | Variant id: FUN_00397ec0's variantId |
| G04 | `ScrComuEventReq` | 0x0c | `u32` | `unk_0c` | `eventId` | 1 | Extra row (not in the list): the scrTraceCode.c copy of the struct still spelled 0x0c unk_0c; the header copy already said eventId |
| G05 | `FldDungeonFloorData` | 0x4 | `s16` | `unk_04` | `teleportChance` | 3 | Percent chance of a teleport marker on the floor: K_FldDungeon_UpdateTask passes it as func_001ba5f0's param10, stored as Field.teleportChance |
| G05 | `FldDungeonFloorData` | 0x6 | `u8` | `unk_06` | `minRooms` | 3 | Minimum room count the generated floor must have (func_001ba5f0 param8, stored as Field.dungeonMinRooms; the generator retries outside the range) |
| G05 | `FldDungeonFloorData` | 0x7 | `u8` | `unk_07` | `maxRooms` | 3 | Maximum room count of the generated floor (func_001ba5f0 param9, stored as Field.dungeonMaxRooms) |
| G05 | `FldDungeonFloorData` | 0xc | `u8` | `unk_0c` | `blockId` | 2 | Tartarus block id: K_Field_UpdateRootTask passes it to K_FldDungeon_RequestBlockScript, which loads field/script/dungeonat%02d.bf |
| G06 | `FldEvent` | 0x70 | `s32` | `unk_70` | `scriptRequest` | 4 | Pending field script request: K_VPad_RequestFieldScript(majorId) result, handed to K_VPad_InstallFieldScript and cleared once that returns nonzero (like FldRootWork.scriptRequest) |
| G06 | `FldEvent` | 0xfc | `s32` | `unk_fc` | `talkCooldown` | 7 | Talk cooldown in ticks: set to 10 when the event state returns to eventType 1, counted down every tick; the 0x40 button press only talks to an interactable NPC when it is 0 |
| G06 | `FldReaperWork` | 0x4 | `s32` | `unk_04` | `paused` | 3 | Countdown paused (1): written only by K_FldUnit_SetEnemyPopPaused, K_FldUnit_UpdateEnemyPopSchedulerTask returns early while it is 1 |
| G07 | `ComuSasoiCandidate` | 0x1 | `u8` | `unk_01` | `socialLink` | 6 | Social link of the spot FUN_003be020 picked (kind 0): FUN_003c33c0 passes it to datSetActiveSocialLink / datSocialLinkLevelIsNotZero |
| G07 | `ComuTable` | 0x5f0 | `ComuTableRef` | `unk_5f0` | `physicalConditions` | 4 | data[0x6a], size / 4 (func_003bd890): CalendarDateRecord {month, day, event, condition} rows; func_00180030 calls datSetPhysicalCondition(event, condition) on the matching date, clndPcHasEventToday tests event == pcId |
| G07 | `ComuTable` | 0x5f8 | `ComuTableRef` | `unk_5f8` | `flagChanges` | 4 | data[0x6b], size / 6 (func_003bd8a0): CalendarFlagRecord {month, day, setFlag, clearFlag} rows, the flag changes that apply on a calendar date |
| G07 | `ComuTable` | 0x684 | `f32 *` | `unk_684` | `arcanaBonus` | 3 | data[0x85]: one f32, the social link point multiplier FUN_003bdb80 returns; g_data.c applies it when the hero owns a persona of the link's arcana (func_0016dbc0) |
| G07 | `DatGlobal` | 0x44f8 | `u32` | `unk_44f8` | `scenarioIndex` | 5 | 0083a6f8. Index into gCalendarScenarioTable (FUN_0017d810; set by func_0017d820, the debug pad); saved as memory card chunk 0x24 (4 bytes) |
| G07 | `EncounterAreaData` | 0x6 | `u16` | `unk_06` | `objectGroupId` | 3 | Index of the object group (gFldEncountGroups) of the area: K_Encount_001d78c0 picks a weighted entry whose only caller (func_001d1fa0) uses it as a FldObjectWork pickup (type/variant); the enemy group is groupId |
| G08 | `BcmActionEntry` | 0x14 | `u32` | `unk_14` | `selection` | 5 | Selection result of the action (BcmWork.selectionResult, copied by FUN_002065A0 into the tactics row); passed as the second argument of func_002c0a50 with the unit at the end of the input |
| G08 | `BcmPanel` | 0x464c | `u32` | `unk_464c` | `cursorFrame` | 15 | Frame of the selection cursor move (modes 1, 2 and 8): bcmPanelDraw counts it up to 4, the cursor moves (bcmPanel002226f0 / 002227b0 / 00222870) reset it to 0; motion = frame / 4 |
| G08 | `BcmPanel` | 0x4650 | `u32` | `unk_4650` | `transitionFrame` | 63 | Frame of a tab/panel transition (mode 3): bcmPanelDraw counts it up to 3, every transition start (bcmPanel00222930 / 00222a60 / 00222ed0 / 00222fa0 / 00224660) resets it to 0; fade = frame / 3 |
| G08 | `BcmPanel` | 0x6068 | `s32` | `unk_6068` | `listSelected` | 31 | Selected row of the active list (copy of BpListWork.selected of the row, item, persona, action, tactics or target list); the visible row is listSelected - listScroll |
| G08 | `BcmPanel` | 0x606c | `s32` | `unk_606c` | `listScroll` | 33 | Scroll of the active list (copy of BpListWork.scroll) |
| G08 | `BcmPanel` | 0x6074 | `s32` | `unk_6074` | `listTotal` | 15 | Total rows of the active list (copy of BpListWork.total: rowTotal, itemTotal, personaCount, actionCount ...); the draw code shows the scroll bar above 4 |
| G08 | `BcmWork` | 0x4 | `u32` | `unk_0004` | `pendingDestroy` | 13 | Teardowns waiting for the panel transition to end: bit 1 skill list (bcmDestroySkillList), 2 command resources (bcmDestroyCommandResources), 4 FUN_00204BE0; set by bcmFinishPanelTransition / FUN_00204AF0, bcmUpdate acts on each bit and clears it once bcmPanel0022b4e0 is 0; the input state waits for 0 |
| G08 | `BcmWork` | 0x8 | `u32` | `unk_0008` | `tutorialFlags` | 11 | Tutorials pending when the command input begins (bcmBeginCommandInput): 1 a fusion spell message is to be shown (bcmIsFusionSpellMessagePending; r2-btlb renamed it from bcmIsCurrentUnitTutorialPending), 2 tactics (bcmIsTacticsTutorialPending), 4 basic (bcmCanStartBasicTutorial); bcmUpdate reads it again when a tutorial ends |
| G08 | `BcmWork` | 0x74 | `u32` | `unk_0074` | `rowTotal` | 7 | Rows of the skill list in total (bcmCreateSkillList; rowList.total, BcmPanel.listTotal) |
| G08 | `BcmWork` | 0x260 | `s32` | `unk_0260` | `itemTotal` | 11 | Usable items in total (FUN_00202D70 counts them; itemList.total, BcmPanel.listTotal) |
| G08 | `BcmWork` | 0x400 | `s32` | `unk_0400` | `tacticsShown` | 15 | Tactics rows shown, min(tacticsTotal, 4) (FUN_002057C0; tacticsList.shown) |
| G08 | `BcmWork` | 0x404 | `s32` | `unk_0404` | `tacticsTotal` | 9 | Tactics in total (FUN_002057C0; tacticsList.total) |
| G08 | `BcmWork` | 0x420 | `s32` | `unk_0420` | `targetTotal` | 6 | Targets in total (FUN_00206740; targetList.total) |
| G08 | `BcmWork` | 0x424 | `s32` | `unk_0424` | `targetShown` | 9 | Target rows shown, min(targetTotal, 4) (targetList.shown) |
| G08 | `BcmWork` | 0x428 | `u32` | `unk_0428` | `selectionResult` | 4 | Result of the selection (bseGetSelectionResult once bseIsSelectionPending is 0); FUN_002065A0 copies it into BcmActionEntry.selection |
| G08 | `BcmWork` | 0x77a8 | `FrFontLineLayout *` | `unk_77A8` | `detailLabel` | 8 | Detail label of the open tactics/target list (FUN_003b0970 layout, copied to panel.overlay.detailLabel); released with frFontListReleaseWhenFaded |
| G08 | `BcmWork` | 0x77ac | `FrFontLineLayout *` | `unk_77AC` | `detailDescription` | 6 | Detail description of the open tactics list (from sBcmTacticNames, copied to panel.overlay.detailDescription); released with frFontListReleaseWhenFaded when set |
| G08 | `BcmWork` | 0x70 | `s32` | `rowCount` | `rowShown` | 13 | Rows of the skill list that are shown, min(rowTotal, 4) (rowList.shown) |
| G08 | `BcmWork` | 0x25c | `s32` | `itemCount` | `itemShown` | 9 | Item rows shown, up to 4 (FUN_00203030 sets it to the labels it created; itemList.shown) |
| G09 | `BrCardSetupParams` | 0x8 | `u32` | `unk_08` | `killCount` | 2 | Enemies defeated in the battle: func_001f0ad0 copies the setup block's killCount (BtlResult.killCount); never read in the decomp |
| G09 | `BrCardWork` | 0x54 | `s32` | `unk_54` | `enemyLevel` | 6 | Enemy level of the battle (func_001f4650 stores BrCardSetupParams.enemyLevel): func_001f3270 keeps the card ranges whose min..max contain it |
| G09 | `BrpParamEntry` | 0x210 | `s32` | `unk_210` | `statValue` | 6 | Stat value 0..99 of the bar (func_00279580, datPersonaGetTotalStat): width 2 + 225 * value / 98 px, 0 empty, 99 full |
| G09 | `BrpParamEntry` | 0x214 | `s32` | `unk_214` | `statGain` | 4 | Stat gain of the bar tip (func_002795f0, the initial bonus stat): tip width 3 + 224 * gain / 98 px, 0 none, 1 four px |
| G10 | `BtlEnemyData` | 0x32 | `u16` | `unk_32` | `specialSpoilFlag` | 3 | Flag the special spoil needs: FUN_0030bde0 only rolls it when this flag is set (datGetFlag) |
| G10 | `BtlEnemyData` | 0x34 | `u16` | `unk_34` | `specialSpoilId` | 3 | The special spoil: a reward persona/card id (FUN_0030bde0 returns it, btlEfficacy stores it as result.rewards[].personaId), 0 for none |
| G10 | `BtlEnemyData` | 0x36 | `u8` | `unk_36` | `specialSpoilChance` | 2 | Percent chance of the special spoil (datCalcRand(100) < this) |
| G10 | `BtlEnemyData` | 0x38 | `u8` | `unk_38` | `attackHitRate` | 2 | Hit rate percent of the enemy's physical attack: FUN_00309080(unit, 1) returns it, damage term 17 uses it instead of the skill's hitRate |
| G10 | `BtlEnemyData` | 0x3a | `u16` | `unk_3a` | `attackPower` | 2 | Power of the enemy's physical attack: FUN_00309080(unit, 0) returns it, damage term 19 uses it instead of the skill's power |
| G10 | `BtlSkillData` | 0xe | `u8[3] unk_0e [0]` | `unk_0e[0]` | `hitRate` | 3 | Percent: 0 never hits, 100 or more always hits (FUN_00309490), damage term 17 for non-physical skills |
| G10 | `BtlSkillData` | 0xf | `u8[3] unk_0e [1]` | `unk_0e[1]` | `minHits` | 1 | Fewest hits (FUN_0030b9a0 local minHits: a random count from minHits to maxHits) |
| G10 | `BtlSkillData` | 0x10 | `u8[3] unk_0e [2]` | `unk_0e[2]` | `maxHits` | 1 | Most hits (local maxHits) |
| G10 | `BtlSkillData` | 0x25 | `u8[3] unk_25 [0]` | `unk_25[0]` | `critRate` | 4 | Percent chance of a critical: 0 never rolls one, 100 always (FUN_0030a740), damage term 20; unk_25[1..2] stay as unk_26[2] (term 21 reads the first) |
| G11 | `BtlUnitPacket00284f50` | 0x4 | `u16` | `unk_4` | `blendFrameCount` | 3 | Blend frame count handed to btlUnitAnimate (same slot as BtlUnitSpeedWork.blendFrameCount) |
| G11 | `BtlUnitPacket00284f50` | 0x8 | `f32` | `unk_8` | `speed` | 3 | Playback speed handed to btlUnitAnimate |
| G11 | `BtlUnitPacket00284f50` | 0xc | `u16` | `unk_c` | `mode` | 3 | Animation mode handed to btlUnitAnimate (BtlUnit.animMode) |
| G11 | `BtlUnitSpeedWork` | 0x4 | `u16` | `value` | `blendFrameCount` | 2 | Blend frame count handed to btlUnitAnimate by btlUnitUpdate00284f50Packet (the packet's own view is BtlUnitPacket00284f50) |
| G12 | `MdlAnimEntryTable` | 0x6 | `u16` | `unk_06` | `refCount` | 7 | Reference count: mdlCreateAnimEntryTable sets 1, mdlCopy adds one, func_003132c0 / mdlReleaseAnimEntryTable subtract one and release the table at 0 |
| G12 | `Model` | 0xe0 | `void *` | `unk_e0` | `clumpState` | 15 | Clump render state (func_001a7570(clump), NULL when the clump has nothing to track; freed in mdlDestroy): func_003151d0 (planar shadow) and func_00315c20 pick the alpha test from its material lists, k_sceneDraw tests it with func_001a7660 / K_Clump_StateFlagIsSet |
| G12 | `Model` | 0x3a8 | `u8` | `unk_3a8` | `shadowAlpha` | 17 | Current alpha of the planar black shadow (func_003151d0 steps it toward shadowAlphaTarget by shadowAlphaStep each frame and scales the shadow colour alpha by it / 255); mdlInit sets 0xa0 |
| G12 | `Model` | 0x3a9 | `u8` | `unk_3a9` | `shadowAlphaTarget` | 14 | Alpha the shadow fades to (mdlInit 0xa0; btlMainUpdateColorWorkPacket / FadePacket set it) |
| G12 | `Model` | 0x3aa | `u8` | `unk_3aa` | `shadowAlphaStep` | 13 | Alpha change per frame of the shadow fade, never stepping past the target (btlMainUpdateFadePacket sets alpha / totalFrames) |
| G13 | `FldShadowRenderTex` | 0x14 | `void *` | `unk_14` | `largestAtomic` | 3 | Largest atomic of the shadow model (FldShadowBoundsAccum.largestAtomic from FldShadow_AccumulateAtomicBounds, stored in K_SPipe_UpdateRenderTexForShadowTask next to boundsCenter/boundsRadius); never read. FldShadowRenderTex is declared in both k_shadow.c and k_spipe.c with different splits of 0x1c-0x3b |
| G14 | `KwlnRootWork` | 0x4 | `u32` | `unk_04` | `hmallocTask` | 8 |  |
| G14 | `OpRootWork` | 0x10 | `KwlnTask *` | `unk_0010` | `memcardTask` | 3 | The memory-card process task (FUN_00420340, started by opRoot00265b30); opRoot00265030 waits on it with kwlnTaskExists while flags & 2 |
| G14 | `OpRootWork` | 0x18 | `KwlnTask *` | `unk_0018` | `configMenuTask` | 3 | The config menu draw task (h_campSystemCreateConfigMenuDrawTask, started by opRoot00265bb0); waited on with kwlnTaskExists while flags & 4 |
| G14 | `OpRootWork` | 0x4520 | `s32` | `unk_4520` | `selectedItem` | 27 | Selected menu item: the pad moves it, opRoot00265030 switches on it (cases 0-3), func_0026da90 / func_0026db30 take it as their index |
| G14 | `OpRootWork` | 0x4524 | `s32` | `unk_4524` | `idleFrames` | 12 | Idle frames: counted up every frame, reset by every button use, compared with 0x1c2 (450) in three places |
| G14 | `ResrcFld` | 0x160 | `void *` | `unk_160` | `fieldData` | 18 | The field data MT_Scene_CreateResFld was given: read through views by its users (FldrcRes in K_Fldrc_DrawOpaque / func_001b4720, FldFrameResourceCollision in k_fldFrame.c, FldShadowField), passed as func_001b56f0's fieldData |
| G15 | `EvtChildNode` | 0x4 | `s32` | `unk_04` | `value` | 19 | : kind-dependent value, -1 on create; saved as EvtSceneRecord.value by FUN_0038e660 and restored by FUN_003912f0 (the editor also copies menu->cursor118 into it); duration (0x02) is a different slot |
| G15 | `EvtEventWork` | 0x67c | `u32` | `unk_67c` | `resAxisRequest` | 4 | : one-shot request, set to 1 by FUN_00395910; mtMiscUpdateEventDraw3DTask then calls FUN_00386e50 (axes at every resource of list 8, mt_evtMisc.c) and clears it |
| G16 | `FclShopListRow` | 0x14 | `s16` | `unk_14` | `costItem1` | 2 | First item the trade takes from the player (FUN_003ebcb0 calls FUN_003f1720(costItem1, -costAmount1) after giving the row's item id once) |
| G16 | `FclShopListRow` | 0x16 | `s16` | `unk_16` | `costAmount1` | 2 | Amount of costItem1 taken |
| G16 | `FclShopListRow` | 0x18 | `s16` | `unk_18` | `costItem2` | 2 | Second item the trade takes (FUN_003f1720(costItem2, -costAmount2)) |
| G16 | `FclShopListRow` | 0x1a | `s16` | `unk_1a` | `costAmount2` | 2 | Amount of costItem2 taken |
| G17 | `YUnitWork + YNpcThinkWork` | 0x2c | `struct KwlnTask *` | `unk_2c` | `treasureFreeTask` | 7 | Pickup effect task: Y_Misc_CreateTreasureFreeProcTask, stored and cleared by FUN_00438010 (YNpcThinkWork side: no use) |
| G17 | `YUnitWork + YNpcThinkWork` | 0x1214 | `s8` | `unk_1214` | `dash` | 25 | Follower dash: 1 runs (the think task, FUN_00434d30 with gYFollowerDash = 1), 0 walks (FUN_00434e60); FUN_00439520 switches on it |
| G17 | `YUnitWork + YNpcThinkWork` | 0x1215 | `s8` | `unk_1215` | `paused` | 14 | 1 while the unit is stopped (FUN_00435060 / FUN_004350e0, K_FldFrame_SetMoverUpdateMode): the think task returns before its AI; saved as FldUnitSavedState.paused |
| G17 | `YUnitWork + YNpcThinkWork` | 0x1217 | `s8` | `unk_1217` | `scriptRequested` | 15 | 1 when a script procedure was requested (FUN_00456410..FUN_00456620 set it with scriptProcIndex), FUN_0043a2f0 starts it and clears it |
| G17 | `YUnitWork + YNpcThinkWork` | 0x1260 | `s8` | `unk_1260` | `scriptProcIndex` | 19 | Procedure index FUN_0043a2f0 passes to scrCreateTaskFromHeader / scrCreateTaskFromScriptMemory (0 to 7 set by the request functions) |
| G17b | `YUnitWork + YNpcThinkWork` | 0x40 | `u8` | `unk_40` | `enemyPaused` | 3 | Enemy think task paused: FUN_004532d0 writes it on every active enemy task through the YUnitWork alias (YUnitCtlWork.paused is the same byte); no use in the party task |
| G18 | `FldUnitSavedState` | 0x0 | `s8` | `spawnType` | `targetPc` | 5 | in FldUnit (retail loads it signed). Party slot the enemy was following: FUN_00455b50 saves YUnitCtlWork.targetPc here and Y_StParts_CreateEneThinkProcTask restores it |
| G18 | `FldUnitSavedState` | 0x4 | `s8` | `flag` | `paused` | 9 | Paused when saved: YUnitWork.paused (party) or YUnitCtlWork.paused (enemy) was 1 (FUN_00455b50); restored by Y_Misc_CreateNpcThinkProcTask / Y_StParts_CreateEneThinkProcTask |
| G18 | `YUnitCtlWork` | 0x2 | `char` | `kind` | `mode` | 12 | Mode of the enemy think task: 3 pursuit (FUN_0044beb0), 4 wander (FUN_0044af60), 5 FUN_0044dfc0, 6 none; Y_StParts_UpdateEneThinkProcTask switches on it, FUN_004543c0 writes it, saved as FldUnitSavedState.mode (the enemy kind is FldUnit.enemyKind) |
| G18 | `YUnitCtlWork` | 0x14 | `KwlnTask *` | `unk_14` | `waitTask` | 5 | Wait task of the pursuit step (Y_StParts_CreateWaitTask in FUN_0044beb0), tested with kwlnTaskExists |
| G18 | `YUnitCtlWork` | 0x18 | `char` | `unk_18` | `targetPc` | 89 | Party slot the enemy follows (index into gFldUnitsPc, set by the detectors and FUN_0044beb0; saved as FldUnitSavedState.targetPc) |
| G18 | `YUnitCtlWork` | 0x40 | `char` | `unk_40` | `paused` | 5 | Enemy think task paused: Y_StParts_UpdateEneThinkProcTask returns before any AI while 1 (set at the end of the create, FUN_004532d0 through the YUnitWork alias; saved as FldUnitSavedState.paused) |
| G18 | `YUnitCtlWork` | 0x8a | `char` | `unk_8a` | `wanderDir` | 3 | Wander direction FUN_0044e560 picked: 0 to 3 move along -z, -x, +z, +x, higher values half steps on both axes (FUN_0044af60 switches on it) |
| G18 | `YUnitCtlWork` | 0x92 | `u16` | `unk_92` | `wanderDistance` | 22 | Free run length found in the wander direction (FUN_0044e560), added to or subtracted from the x/z of the wander target |
| G19 | `YUnitRadius` | 0x10 | `f32` | `unk_10` | `sightFov` | 21 | Sight field of view: the fov argument of FldEvent_HasLineOfSight (it goes to K_FldEvent_IsPosWithinFov) |
| G19 | `YUnitRadius` | 0x14 | `f32` | `unk_14` | `sightDist` | 34 | Sight distance: the maxDist argument of FldEvent_HasLineOfSight and of the nearby-unit searches (func_001c6720 / func_001c7270) |
| G19 | `YUnitRadius` | 0x18 | `s32` | `unk_18` | `waitMin` | 3 | Shortest wait in frames between wander steps (waitMin + RpRandom % (waitMax - waitMin), FUN_0044af60 / FUN_0044b7d0) |
| G19 | `YUnitRadius` | 0x1c | `s32` | `unk_1c` | `waitMax` | 3 | Longest wait in frames between wander steps |
| G19 | `YUnitRadius` | 0x20 | `u32` | `unk_20` | `turnMode` | 3 | Turn mode of the wander steps: K_FldFrame_SetMoveTurnMode(mover, turnMode), 0 turns at once, otherwise the frames the turn takes (k_fldFrame.c) |
| G20 | `YCueWork` | 0x00 | `s16` | `id` | `delayFrames` | 3 | Frames to wait before the cue starts: Y_StParts_UpdateWaitTask counts timer up to it, then starts script procedure arg |
| G20 | `YUnitFxConfig` | 0x4 | `f32` | `unk_04` | `sightDist` | 6 | Sight distance: maxDist of FldEvent_HasLineOfSight and the radius of the sight cone func_001a57a0 draws (rows hold 300 and 750) |
| G20 | `YUnitFxConfig` | 0x8 | `f32` | `unk_08` | `sightFov` | 4 | Sight field of view in degrees: fov of FldEvent_HasLineOfSight and the angle of the cone func_001a57a0 draws (rows hold 30 and 40) |
| G20 | `YUnitFxConfig` | 0x10 | `s16` | `cueId` | `cueDelayFrames` | 5 | Frames to wait before the cue starts: the delay of Y_StParts_CreateWaitTask(task, cueDelayFrames, cue), the cue (script procedure) is its third argument (rows hold 30) |
| G20 | `YUnitFxConfig` | 0x12 | `s16` | `unk_12` | `noticeWaitFrames` | 3 | Frames to wait after the hero entered the notice zone: Y_StParts_CreateWaitTask(task, noticeWaitFrames, 0) in FUN_00458cb0 (rows hold 60) |
| G20 | `YUnitFxWork` | 0x10 | `KwlnTask *` | `unk_10` | `waitTask` | 41 | Wait task: written only with Y_StParts_CreateWaitTask or NULL; kwlnTaskExists on it gates each step of Y_StParts_UpdateKyotoNpcThinkProcTask |
| G21 | `YSmapCfgSlot` | 0x2 | `s16` | `unk_02` | `frame` | 41 | Frame counter of the slot's animation: the time argument of the ease functions FUN_00421fe0 / FUN_004222d0 (value is the duration), counted up by the stratum task and cleared by FUN_004250e0; negative values are tested apart (slot not running yet) |
| G21 | `YSmapFloorEntry` | 0x8 | `f32` | `unk_08` | `width` | 3 | Width of the section's tile: FUN_0042ba50 passes it as FUN_00427bf0's width (YSpriteWork.width) and divides it by the texture width for u1 |
| G21 | `YSmapFloorEntry` | 0xc | `f32` | `unk_0c` | `height` | 3 | Height of the section's tile: passed as FUN_00427bf0's height (YSpriteWork.height) and divided by the texture height for v1 |
| G21 | `YSpriteWork` | 0x174 | `f32` | `unk_174` | `u1` | 9 | Right texture coordinate u of the quad (vertices 1 and 3, batch[4]); the sheet cell or FUN_00427bf0's u1 argument |
| G21 | `YSpriteWork` | 0x178 | `f32` | `unk_178` | `v1` | 9 | Bottom texture coordinate v (vertices 2 and 3, batch[5]); FUN_00427bf0's v1 argument |
| G21 | `YSpriteWork` | 0x17c | `f32` | `unk_17c` | `u0` | 5 | Left texture coordinate u (vertices 0 and 2, batch[4]); the creators set 1/64 or 1/32 |
| G21 | `YSpriteWork` | 0x180 | `f32` | `unk_180` | `v0` | 5 | Top texture coordinate v (vertices 0 and 1, batch[5]) |
| G21 | `YSpriteWork` | 0x184 | `f32` | `unk_184` | `width` | 4 | Quad width in pixels of the explicit-size path (vertex x = position.x + width; FUN_00427bf0's width); rect.width is the other path |
| G21 | `YSpriteWork` | 0x188 | `f32` | `unk_188` | `height` | 4 | Quad height in pixels of the explicit-size path (vertex y = position.y + height) |
129 rows


Groups: G01 `FldUnit` handles, G02 `Field` handles, G03 field-sequence payload ids + `altMinorId`, G04 event-reader arguments, G05 `FldDungeonFloorData`, G06
`FldEvent` / `FldReaperWork`, G07 calendar / comu / encounter, G08 battle command menu, G09 battle result screens, G10 `BtlEnemyData` and the `BtlSkillData`
splits, G11 `BtlUnitPacket00284f50` (three views), G12 model shadow / clump state, G13 `FldShadowRenderTex` (two definitions), G14 root works, G15 event editor,
G16 shop trade row, G17 / G17b `Y_UNIT_WORK_FIELDS`, G18 `YUnitCtlWork` / `FldUnitSavedState`, G19 `YUnitRadius`, G20 `YUnitFxConfig` / `YCueWork`, G21 sprite quad.

Extra renames (not rows of the list, forced by the families): `SeqField2.eventParam0/1` -> `eventId` / `variantId` (the fourth view of the FIELD2 payload),
`ScrComuEventReq.unk_0c` -> `eventId` (the `scrTraceCode.c` copy of the struct; the header copy already said it), `BcmWork.rowCount` -> `rowShown`,
`BcmWork.itemCount` -> `itemShown`, `BtlUnitSpeedWork.value` -> `blendFrameCount`, and the `YNpcThinkWork` twin of each `Y_UNIT_WORK_FIELDS` row (same macro line).

## Splits and retypes (all stay MATCH)

- **`BtlSkillData.unk_0e[3]`** -> `u8 hitRate; u8 minHits; u8 maxHits;` and **`unk_25[3]`** -> `u8 critRate; u8 unk_26[2];` (same bytes at 0xe/0xf/0x10 and
  0x25/0x26/0x27, `unk_25[1]` becomes `unk_26[0]`). The 4 + 5 uses are in `datCalc.c` and `datScript.c`; no positional initialiser of `BtlSkillData` exists
  (searched `src`, `include`, `tools`, `config`).
- **`EncounterMapData`** (0xc8 bytes) is now `EncounterAreaData areas[20]` (G07 retype commit): the view `k_encount.c` and `k_fldCamera.c` already took with
  `(EncounterAreaData (*)[20])gFldEncountMaps`. The casts and the two `rows` locals are gone (`gFldEncountMaps[map - 31].areas[(flag & 0xffff) - 1].groupId`
  / `.objectGroupId`), the three scalar readers read `areas[0].unk_02/03/04` (the medium names `maxEnemies`, `initialEnemies`, `objectCount` are not applied).
  `k_encount.c` (with its `opt_lifetimes` block) and `k_fldCamera.c` stay MATCH.
- **`Model.clumpState`** (was `void* unk_e0`) is `struct KClumpFreeState*`: `func_001a7570` returns that type and `func_003151d0` / `func_00315c20` /
  `FUN_00317a20` already assigned the field to such a local. The two readers in `k_sceneDraw.c`, `func_001a7660` and `K_Clump_StateFlagIsSet`, took `const u32*`;
  they now take `const KClumpFreeState*` and read `->active` / `->lists[n]` instead of `state[0]`, `state[3]` ... (the same words). `k_dungeon.c` still casts the
  field to `DungeonMdlData*` (a second view of the same node-list heads); the plausibility gate has no finding for it. 50 units verified, no difference.
- **`KwlnRootWork.hmallocTask`** (was `u32 unk_04`) is `KwlnTask*`: `hmallocCreateTaskE` returns `void*`. The `(u32)` and the two `(KwlnTask*)` casts of
  `kwlnRoot.c` and the matching line of `config/argcast_allowlist.txt` are gone; the compares use `NULL`. `kwlnRoot.c` stays MATCH.
- `FldUnit.placement`, `FldUnit.scrMemory`, `ResrcFld.fieldData` and the two `FldShadowRenderTex.largestAtomic` stay `void*` as the review said.

## Comment fixes the review asked for

- The `ADMINI_SEQ_FIELD` / `ADMINI_SEQ_FIELD2` comments were swapped on `ComuFieldSeqReq` (is FIELD: `K_Seq_CallField` reads five `u16` into `func_001ba5f0`),
  `ComuTimerSeqReq` and `ScrComuEventReq` (are FIELD2: `K_Seq_CallField2` reads 0x0c/0x10/0x14 as the event reader's arguments; `ADMINI_SEQ_FIELD` = 2 in
  `admini.h`, `adminiChangeSeq(3, ...)` in `scrComuCommand.c`). The two `FieldSequenceData` / `CalendarFieldSequenceData` payload structs got a comment too.
- `YUnitFxConfig`: 0x04 was "trigger radius", 0x08 "sight distance". They are `sightDist` (maxDist) and `sightFov` (the fov): `FldEvent_HasLineOfSight(..., fov,
  maxDist)` is called with `unk_08, unk_04`, the table rows hold 300/750 and 30/40.
- `BtlEnemyData`: the special spoil is a reward persona/card id (`btlEfficacy.c` stores `FUN_0030bde0`'s result as `result.rewards[].personaId`), not an item;
  the `entries[]` comment says so too.
- `func_001ba5f0`'s parameters `param11..14` (definition in `k_field.c`, declaration in `k_dungeon.c`) and the `eventParam0..3` of the declaration in
  `k_sequence.c` are named `eventId`, `variantId`, `field14`, `useAllocatedTables` like `FUN_00397ec0`'s; `Y_StParts_CreateWaitTask`'s `id` is `delayFrames`;
  `FUN_00427bf0`'s `unk184/unk188/unk174/unk178` are `width/height/u1/v1`; `btlUnit00284f50`'s `value` is `blendFrameCount`.

## Not applied (not in the list, medium or low in the review)

All medium and low rows, in particular the `spawnMarkerId` set (the five payload slots at 0x04 of `FieldSequenceData`, `CalendarFieldSequenceData`,
`ComuFieldSeqReq`, `FldDungeon.unk_08`, `DungeonSeq.unk_04`, and `FldRootWork.archiveId`, which stays under its old name: its only consumer is
`K_FldUnit_CreatePcUnits(charId)`), `YUnitWork.unk_01` (`mode`, alias hazard: 9 enemy uses of the party layout), `unk_41`, `unk_18`, `DatEquipment.unk_08`,
`EvtChildNode.unk_02`, the 0x14 slot of `SocialLinkSequenceData` / `ComuTimerSeqReq` / `ScrComuEventReq`, `FldFrameMovePoint` (comment only),
`EncounterAreaData` 0x02/0x03/0x04 and `EncounterMapData` scalars, `YUnitFxConfig` 0x00 / 0x0c and its `unk_14/16/18` (also delays handed to
`Y_StParts_CreateWaitTask`, not in the list), the `YUnitRadius` / `YUnitKindParams` struct and global rename, the `YUnitWork` struct comment.

## Differences from the review

- `EncounterMapData` is retyped (see above); the review had it medium and "not applied", the batch brief lists it as a special case, so it is its own commit
  and can be dropped without touching the renames.
- `YUnitWork.enemyPaused` is the only G17 row that exists because of the enemy alias; as the review asked it is its own commit (G17b). `YNpcThinkWork` gets the
  field too (macro), with no use.
- G11: the dead `BtlUnitPacket00284f50` typedef in `btlPacket.c` is renamed like the others, not deleted. The `btlAction.c` extern of `btlUnit00284f50` (parameters
  `first`, `second`) is **not** touched: it is a recorded retail view (`config/retail_view_allowlist.txt:17` quotes the declaration text), and renaming its
  parameters made `proto_conflicts --gate` report "not in the baseline" / "stale" (found by the first gate run, see Gates). The creator's parameter is renamed.
- `DatGlobal.scenarioIndex`: the review said `func_0017d820` is set from the debug pad. Both: `datCalendar.c` state 5 adds one when a scenario action finishes,
  state 10 steps it by one from the debug pad; the comment says both.
- `BcmPanel.cursorFrame` is advanced in modes 1, 2 and 8 and `transitionFrame` in mode 3 (`bcmPanelDraw`); the comments name the modes the review did not.
- `FldEvent.talkCooldown`, `FclShopListRow` costs, `BrCardSetupParams.killCount` (a copy never read), `FldShadowRenderTex.largestAtomic` (never read) and the
  `ComuTable` calendar tables are named from a producer, a callee parameter or a record type, not a second consumer: the comments say "never read" where that is
  the case.
- The scan cannot find a macro-declared field (above); everything else in the apply matched the xref DB's counts.

## Outside src and include

- `config/name_sources.txt`: three evidence lines (`unit->unk_18c` -> `unit->enemyKind`; `FldReaperWork.unk_04` -> `paused`; the `gFldEncountAreas` line says "object
  group index" for `EncounterAreaData` 0x06).
- `config/argcast_allowlist.txt`: the `kwlnRoot.c` line (the cast it allowed is gone).
- Batch notes that quote an old spelling of a renamed field (an earlier batch, an earlier batch, an earlier batch, an earlier batch, an earlier batch; 6 files, 9 lines): the spelling follows the rename.
  Quotations of old compile errors (`docs/recovery_playbook.md:521`, `unk_34` / `unk_32` of a call without arguments) are history and unchanged.

## Orpheus references

`git grep -w` of the 91 distinct old spellings (123 rows; `unk_00`, `unk_02`, `unk_04`, `unk_06`, `unk_08`, `unk_10`, `unk_14`, `unk_18`, `unk_1c`, `unk_20`,
`kind`, `flag`, `id`, `value` ... are shared by many structs) over Orpheus `origin/main` (`45f7aff`), excluding `parked/`, `p4` and the `decomp` submodule:

- **No code, config or tool of `origin/main` refers to any old field name of the decomp.** The only non-generic hits: `itemCount` (`config/mirror_zero_init.txt:267`,
  the *local* `s32 itemCount;` of `sfl_result.c`, not `BcmWork.itemCount`) and `unk_34` (`config/mirror_fixes_late.txt:91`, `YUnitCtlWork.unk_34`, a different field,
  unchanged). The generic words (`flag`, `id`, `kind`, `value`) occur in hundreds of unrelated places; none names `FldUnitSavedState.flag`, `YUnitCtlWork.kind`,
  `YCueWork.id` or `BtlUnitSpeedWork.value` (searched by struct name: `FldUnitSavedState`, `YUnitCtlWork`, `YCueWork`, `BtlUnitSpeedWork`, `YUnitFxConfig`,
  `YUnitFxWork`, `YSpriteWork`, `YNpcThinkWork`, `YUnitWork`: 0 hits).
- The port's text replacements on the decomp source (`config/mirror_fixes.txt`, `mirror_fixes_late.txt`, `mirror_zero_init.txt`, 482 rows) are keyed on exact
  source text: `build/_f2/mirror_check.py` tests, for the 127 rows of units this branch changes, that the `old` text occurs in the unit exactly when it did at:
  **0 rows affected**. `config/port0_views.tsv` and `tools/p3/data/twinmap.tsv` are keyed by function names (`FldEvent_HasLineOfSight` keeps `fov`, `maxDist`;
  `btlUnit00284f50`, `K_Clump_StateFlagIsSet` are names only). `src/platform/pad/input_script.c` and `p3_addr.c` read `gMtScene` / `gBcmWork` by raw address
  and offset ("major +0, minor +4", "flags +0, state +0x10"), not by member names. The submodule bump needs no Orpheus edit for this branch.
- `dev/fieldtrace2` and `dev/fntrace` (fieldnamer's branches, not on `origin/main`): the old spellings occur only as data of the proposal tables
  (`tools/p3/fieldtrace/pilot/entries_battle1.py`, `entries_wrong1.py`, `entries_evt1.py`, `tools/p3/fntrace/pilot/pilot_entries.py`,
  `tools/p3/fntrace/naming/entries/ent_*.py`, `patch_lines.py`) and as prose (`docs/p3/FIELDTRACE.md:46`, `tools/p3/fieldtrace/objs-field.txt:2`: "FldUnit =
  0x1c0 bytes: unk_16c (KwlnTask*) at +0x16c"); their object paths use raw offsets (`/+0x16c*+0x3c*/size`). They list struct, offset, old name and proposal and
  do not read the decomp.

## Gates

All gates were run on the Linux build host (not on the development PC), in the container built from the CI's own recipe (`.github/workflows/byte-match.yml`: Debian
13, Python 3.13, ninja 1.12, `binutils-mipsel-linux-gnu`, wibo 1.2.0 with the pinned `mwccps2.exe` / `mwldps2.exe` b210 and ee-gcc 2.96), nice 19, 4 CPUs. The tree
gated is the tip with all 23 code commits (`2977f11eb`) plus the first version of this note (the notes commit was amended afterwards with this Gates section only). **Run 1** (07:29 to 07:45 UTC, 02:29 to 02:45 EST, tip before the retail-view fix) failed
`protos` / `proto_conflicts` and the `test_the_tree_is_at_or_below_the_baseline` pytest: my rename of the parameters of the `btlAction.c` extern of
`btlUnit00284f50` (a recorded retail view) was "not in the baseline" and left `retail_view_allowlist.txt:17` stale; the rename was dropped (G11 amended, history
rebased, tree otherwise identical), everything else of run 1 already passed. **Run 2** (07:47 to 08:05 UTC, 02:47 to 03:05 EST) on the final tree; every gate
passes. Quoted numbers are from run 2.

| gate | result |
| --- | --- |
| full `tools/verify.py` vs the baseline report (`build/cmp_units.py`, by address) | 14,049 / 14,049 functions, **differences: []** (status-identical); first-party 8,238 MATCH, 7 NONMATCHING of 8,245; 0 COMPILE_ERROR. The same compare after every group tip (G01 .. G21 and the intermediate tips): `14049 14049 differences: []` |
| `reloc_audit.py --report ... --gate` | rc 0, 55,591 R_MIPS_26 relocations compared (2 unresolved symbols skipped), 0 wrong call targets |
| `name_audit.py --gate`, `name_dupes.py --gate` | rc 0, rc 0 (5,428 first-party names, 0 unsourced) |
| `return_audit.py --gate` | rc 0, 2,907 findings, 152 hard (9 first-party), 0 new |
| `defuse_check.py --gate` | rc 0, conflicts 0, sites 0, allowed 33, stale 0 |
| `ninja protos lint literals data reloc defuse` | rc 0: literal audit 3,508 functions / 401 units / 5,850 distinct literals, 0 mismatches; data audit 367 tables, 0 problems; `decomp_lint` 532 files, 0 findings |
| `proto_conflicts.py --gate --lint` | rc 0 (230 functions, 314 disagreeing sites, equal to the baseline `config/proto_conflicts_baseline.txt`, which this branch does not touch) |
| `plausibility_audit.py --gate --callcast --unions --unions2 --puns --launder --pragmas --rwslots --argcast` | rc 0: 0 new flagged MATCH claims, every sub- (type-pun 0, laundering 0, argument-cast 0, union 0 + 2,467 in tagged unions, rwslots 0 un-allowlisted) |
| `python tools/eol_check.py ba1d088e8` (the whole branch) | 83 changed files, 0 with a wrong line ending |
| `python -m pytest -q tests` | 1,162 passed, 4 skipped, 12 subtests passed (292.78 s) |
| `configure.py --force-split && ninja` | loadable image `9203646d9aa48ff24eb4ba4b328b02df468a9483` OK, `SLUS_216.21` `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb` OK |
| `link_report.py` | unchanged: 251 candidate units, 9,396 functions from C, 3,797 from retail's bytes, 3 demoted; `linked_report.json` identical to the tree's (`plan_sha1` a5808cb5...) |
| `progress.py --check-dir progress --readme README.md` | passes: game code 99.79% (8,238 of 8,245 functions), whole executable 74.80% |


## Tools

<worktree>: `mkplan.py` (list -> `all.json`, with the extras and the `G17b` split), `f1_scan.py` / `f1_apply.py` (scan and rewrite;
`--allow-decl-mismatch` for macro declarations), `f2_group.py` (apply / units), `f1_hdr.py` (comment rewrite) with the `G*.comments.json`, `f2_stale.py`,
`f2_cfg.sh`, `f2_uses.py` (uses by function, writers first), `rverify.sh` / `qverify.sh` (push or copy to the build host and verify), `mirror_check.py`,
`orpheus_grep.py`, `mktable.py`, `counts.py`, and `nf2-gates.sh` (the gate script run in the container). The scripts expect the `build/` layout of the worktree.

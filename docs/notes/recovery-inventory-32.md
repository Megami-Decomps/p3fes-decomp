# Recovery inventory 32: names-batch2: the reviewed batch-2 names and the high-confidence corrections of wrong existing names

(from a work branch `b46c23e3e`, fast-forwarded to `fec640dcc`, merged with
`p3fes-complete` `e4afa25e7`; status reference the baseline report). Inputs (<worktree>): the 15 review
files of namerev1 (`review-battle-2..9`, `kosaka-1..5`, `graphics-1..2`; `kosaka-5` was reviewed only up to its first 16 rows)
over the proposals of namer1, and `wrong-existing-names.tsv` (100 rows, 28 of them `high`).

**277 renames applied, plus a type + header rename and a struct-field rename; 3 of the 253 reviewed `high` rows not applied.**

| input | rows | applied | not applied |
| --- | ---: | ---: | --- |
| reviewed rows, verdict ACCEPT or RENAME and final confidence `high` | 253 (247 ACCEPT, 6 RENAME) | 250 | 3 (below) |
| wrong-existing-names rows, `high`, functions and statics and the table | 27 (13 camera inits, 11 functions, 2 statics, 1 table) | 27 | 0 |
| wrong-existing-names rows, `high`, struct fields (`FldrcFilterWork`) | 1 | 1 | 0 |
| wrong-existing-names rows, `high (name) / medium (split)`: the `btlVoice.c` unit | 1 | 0 | out of scope, as instructed |

Not applied, as instructed: every `medium`/`low` row, REJECT and DOWNGRADE of the review files (432 rows in all: ACCEPT high 247, ACCEPT medium 123,
RENAME high 6, RENAME medium 39, RENAME low 6, REJECT 6, DOWNGRADE 5) and the `medium`/`low` rows of wrong-existing-names (57 + 6, among them the six
camera *update* functions: only the 13 camera *init* rows are `high`).

## Method

Every row was read in the C (the function body, its callers, the callee names) before it was applied; the reviewers' verdicts were
used as the shortlist, not as proof. Beyond the read:

- **Table-backed names were checked against the retail image** (`build/SLUS_216.21`), not against the reviewers' text:
  - 20 `btlAICommand{Script,SideId,Actor}Query<Name>` names: the kind constant OR'd into the selector in each body (`| 0x01000000` ...)
    is the index of the row of the AI condition table at `0x006971b0` ({test, name, flag}, 12 bytes), and the row's name string is
    the name's suffix in every case (MYHP, MYMP, FRLV_O, FRCNT, ENCNT, ENBAD, FRID, FRHOJO, ENHANSYA, MYUSESKIL, MYLV_O, MYABLESKIL,
    ENWEAK_PAI, MYATTRSKIL, ENOVERLV, MYHOJO, MYNOMAL ...); `btlCond_MYHOJO` (`002c3400`) is the test function of row 71.
  - 18 `btlBossCamera{Init,Update}State<Name>` names: each address was looked up in the 3 x 40 x 20-byte table at `0x00699280`; the row
    index is the camera state index + 1 (row 0 is the NULL row before `NOP`), and the state names are the strings of the state table at
    `0x00693a04` (39 states). All 18 addresses sit in the rows of the state they are named for (`btlBossCameraInitStateCommand` is the
    init of ten states of the third set and the first named one; `btlBossCameraInitStateFree` serves FREE and RESET; the name picks the
    first state of the table and the registered reason lists the others).
  - 13 `btlCameraInitState<Name>` corrections: each address is the `init` slot of its row of the camera state table at `0x00693a04`
    (`ASSIST 2b4bc0`, `REINFORCE 2b41e0`, `ATTACK_LONG 2b1020`, `SKILL_RECITE_P 2a5ee0`, `SKILL_RECITE_E 2a5fd0`, `MOVE_TARGET 2a65f0`,
    `MOVE_TARGET_A 2a6ee0`, `MOVE_HOME 2a7390`, `SKILL_EXEC_EC 2ad680`, `SKILL_EXEC_ONE 2adc30`, `PERSONA 2ae260`, `OVERLIMIT 2ae4d0`,
    `ALL 2b58f0`); each old name occurred on three lines of `btlCamera.c` (prototype, definition, table row) and nowhere else: no direct caller.
  - `btlAICommandPickAi`: row 0 of the AI pick table at `0x006975e0` is `{0x002c3770, "AI"}`.
  - `fclBankManagerSetState` (`003cf240`): the function prints `fclBankManagerSetState:Bank Hit[%d]!!!` and asserts with
    `fclBankManager.c` (0x7e/0x83): class `debug-string`, `string:"fclBankManagerSetState:Bank Hit[%d]!!!\n"`.
  - The command-name packet: the string table at `0x00696dd0` is {Attack, Skill, Item, Tactics, Persona changed, Escape, Wait, Wait,
    Summon, Analyze, Wait, Escape, Rush}, read from the image.
- The `old` names of the corrections were checked against the body or the code that sets them (`sFilter*` against `K_FldFilter_Main`
  and `fldFilterBeginTransition`; the cue-flag pair against the update functions: `002dd8e0` creates the packet whose update ORs `0x20`,
  `002dd960` the one that clears it; `btlFormationIsLoaded` against where flag 2 is set: `btlFormationCopyRecord` and the named-formation
  load task).
- Collisions: every final name was looked up (case-insensitively) in `src`, `include`, `config`, `tools`, `tests`, `docs`; the only code
  use of a final name was `K_Scene_GetCharAmbLightColor` (the old name of `001a0a10`, see the order below).

### Applied order notes

- `001a0a10` took `K_Scene_GetCharDirLightColor` first (own commit `945d36ad1`; its `symbol_addrs.txt` and `symbols_recovered.txt` lines
  moved with it); `001a09d0` took `K_Scene_GetCharAmbLightColor` afterwards (in the `k_sceneDraw` batch commit).
- The `sFilter*` statics: `sFilterPrevious` -> `sFilterDuration` and `sFilterBlendDuration` -> `sFilterPreviousIndex` are one commit
  (`ff15b4e16`); no name is reused, so no temporary name was needed.
- The cue-flag pair `002dd8e0` / `002dd960` is one commit (`b2a37eec6`), as are the three message packet creators (`f054880c4`).

## Tool change: `tools/rename.py` renames existing names (`0b1512c50`)

`tools/rename.py` only knew placeholders (`FUN_`/`func_`). A plan entry may now carry `"old"`, the real name the function, object or type
has now: every spelling of it (code, `#define` bodies, comments, one pass over the tokens, so a swap or a chain is fine and the `old` of
one entry may be the `new` of another) becomes the new name together with the placeholder spellings of the address. The registry follows:
the `old` registration moves to the new name in `config/symbols_recovered.txt` and `config/symbol_addrs.txt` (the splat map keeps its
`func_` placeholder lines; only a real name that was in it is renamed), the placeholder registration of a renamed address leaves
`symbols_recovered.txt` (CONTRIBUTING), the `name_sources.txt` line of the old name is replaced, the reasons of other lines and the
allowlists and baselines that spell a renamed identifier (`proto_conflicts_baseline.txt`, `retail_view_allowlist.txt`) are rewritten, and
the twin-group line of a renamed address leaves `name_twins_allowlist.txt`. Tests in `tests/test_rename.py` (chain, config rewrite);
`docs/naming.md` describes it. Every other run is the batch-1 method: one defining file per commit, every touched unit re-verified
against the baseline report (a MATCH row must stay MATCH at the same `normalized_diff`), then `name_audit`, `name_dupes` and
`defuse_check` gates before the commit.

## Applied (277 renames)

Classes: `inferred` throughout (`inferred: runtime: Orpheus fntrace (N routes, T flips traced): ran in A flips (B calls), first flip C,
situation:...; code: ...` for the 250 new names, the table or the body for the corrections) except `fclBankManagerSetState`
(`debug-string`). The runtime half of the evidence is the Orpheus native port (which functions run at which flips), not the PS2
binary. `docs/naming.md` offers no `retail-table` class, so table-backed names say `retail table ...` inside an `inferred` reason.

### New names from the reviewed rows (250)


`src/Battle/battle.c` (4)

| address | name |
| --- | --- |
| 0027dcd0 | `btlLoadResourceDesc` |
| 0027e1d0 | `btlUpdateTableReloadTask` |
| 0027e270 | `btlCreateTableReloadTask` |
| 0027e310 | `btlPacketFindWaitingByUid` |

`src/Battle/btlAICommand.c` (25)

| address | name |
| --- | --- |
| 002c76b0 | `btlAICommandScriptQueryMyHp` |
| 002c7760 | `btlAICommandScriptQueryMyMp` |
| 002c7ad0 | `btlAICommandScriptQueryFrLvO` |
| 002c7c30 | `btlAICommandScriptQueryFrCnt` |
| 002c7ce0 | `btlAICommandScriptQueryEnCnt` |
| 002c7ef0 | `btlAICommandScriptQueryEnBad` |
| 002c8050 | `btlAICommandScriptQueryFrId` |
| 002c81b0 | `btlAICommandScriptQueryFrHojo` |
| 002c8770 | `btlAICommandScriptQueryEnHansya` |
| 002c8e50 | `btlAICommandScriptQueryMyUseSkil` |
| 002c9ab0 | `btlAICommandSideIdQueryMyLvO` |
| 002ca250 | `btlAICommandSideIdQueryMyUseSkil` |
| 002cb3d0 | `btlAICommandScriptQueryMyAbleSkil` |
| 002cb480 | `btlAICommandScriptQueryEnWeakPai` |
| 002cb690 | `btlAICommandScriptQueryMyAttrSkil` |
| 002cbaf0 | `btlAICommandScriptQueryEnOverlv` |
| 002cc190 | `btlAICommandScriptQueryMyHojo` |
| 002cc240 | `btlAICommandSideIdQueryMyAttrSkil` |
| 002cdb70 | `btlAICommandScriptCountOwnHojo` |
| 002cdcc0 | `btlAICommandScriptCountOppHojo` |
| 002cdda0 | `btlAICommandScriptCountOwnHp` |
| 002cdf40 | `btlAICommandActorQueryMyHp` |
| 002ce2b0 | `btlAICommandActorQueryMyNomal` |
| 002ce4e0 | `btlAICommandScriptPickLowestHpEc` |
| 002cfa40 | `btlAICommandScriptPickLowestHpPc` |

`src/Battle/btlAIScript.c` (2)

| address | name |
| --- | --- |
| 002c3400 | `btlCond_MYHOJO` |
| 002c3770 | `btlAICommandPickAi` |

`src/Battle/btlBoss.c` (2)

| address | name |
| --- | --- |
| 002f8790 | `btlBossReleasePak` |
| 002f87e0 | `btlBossGetPakFile` |

`src/Battle/btlBossElizabeth.c` (5)

| address | name |
| --- | --- |
| 002fa240 | `btlBossPlaceUnits` |
| 002faab0 | `btlBossOnUnitLoad` |
| 002fb690 | `btlBossRunEnemyDeadHook` |
| 002fd2e0 | `btlBossStartScriptProcedure` |
| 002fd500 | `btlBossHasPakTask` |

`src/Battle/btlCamera.c` (1)

| address | name |
| --- | --- |
| 002a3a90 | `btlCameraClearActionRefs` |

`src/Battle/btlEffect.c` (17)

| address | name |
| --- | --- |
| 002bb7d0 | `btlEffectAllocPool` |
| 002bb8f0 | `btlEffectFreePool` |
| 002bbc00 | `btlEffectCreateHandle` |
| 002bbd00 | `btlEffectDestroyHandle` |
| 002bbfa0 | `btlEffectGetSlotIdFromMask` |
| 002bc6d0 | `btlEffectLoadShadowFormations` |
| 002bccd0 | `btlEffectShowSkillCastMessage` |
| 002bcde0 | `btlEffectInitUnitGauges` |
| 002bce10 | `btlEffectDrawUnitHpGauge` |
| 002bd4f0 | `btlEffectUpdateSkillNameMessagePacket` |
| 002bd6f0 | `btlEffectUpdateCommandNameMessagePacket` |
| 002bd7e0 | `btlEffectUpdateCastMessagePacket` |
| 002bdbd0 | `btlFormationCreate050aPacket` |
| 002becc0 | `btlEffectGetBattleCommandCalcState` |
| 002bf9b0 | `btlEffectDrawAllUnitHpGauges` |
| 002c0970 | `btlTargetSelectionSelectByUid` |
| 002c0e30 | `btlActionFindByCharIdAndStatus` |

`src/Battle/btlEfficacy.c` (5)

| address | name |
| --- | --- |
| 002d8070 | `btlTargetRecordPacketReleaseUnitRef` |
| 002d80f0 | `btlTargetHitPacketAddUnitRef` |
| 002d8310 | `btlTargetHitPacketReleaseUnitRef` |
| 002db800 | `btlTargetCreateSimplePacket` |
| 002db980 | `btlReleaseSoundBank` |

`src/Battle/btlFormation.c` (3)

| address | name |
| --- | --- |
| 002b7000 | `btlFormationSetSlotOccupancy` |
| 002b8f90 | `btlFormationAllocState` |
| 002b9600 | `btlFormationSetDrawMatrix` |

`src/Battle/btlMain.c` (2)

| address | name |
| --- | --- |
| 002a10e0 | `btlMainUpdateTintPacket` |
| 002a1400 | `btlMainUpdateColorFadePacket` |

`src/Battle/btlOrder.c` (4)

| address | name |
| --- | --- |
| 0029a380 | `btlOrderAppendAction2` |
| 0029a470 | `btlOrderMoveActionToFront` |
| 0029a570 | `btlOrderSortByAgility` |
| 0029a690 | `btlOrderMoveGenusFirst` |

`src/Battle/btlSupport.c` (3)

| address | name |
| --- | --- |
| 002dc550 | `btlSupportClearBadStatusTurns` |
| 002dc5e0 | `btlSupportBumpBadStatusTurns` |
| 002ddc10 | `btlSupportIsCharEventFlagSet` |

`src/Battle/btlTarget.c` (6)

| address | name |
| --- | --- |
| 002d1e70 | `btlTargetGetPointDistance` |
| 002d2a00 | `btlTargetSegmentHitsObstacle` |
| 002d2f50 | `btlTargetCollectNodeNeighbors` |
| 002d4cf0 | `btlTargetGetAverageLevel` |
| 002d5dc0 | `btlActionResolutionReset` |
| 002d5eb0 | `btlActionAnyTargetResultHasDownStatus` |

`src/Battle/btlUnit.c` (3)

| address | name |
| --- | --- |
| 00282130 | `btlUnitCreateBackstepPacket` |
| 00288fe0 | `btlUnitFindByGenusAndCharId` |
| 002890a0 | `btlUnitCompareCameraDistance` |

`src/Battle/btlVoice.c` (44)

| address | name |
| --- | --- |
| 002e2f80 | `btlVoiceFreePlaybackBuffers` |
| 002e3560 | `btlVoiceInitPerEfect0Packet` |
| 002e35a0 | `btlVoiceUpdatePerEfect0Packet` |
| 002e35d0 | `btlVoiceCreatePerEfect0Packet` |
| 002e3650 | `btlVoiceUpdatePerEfect0PlayPacket` |
| 002e36f0 | `btlVoiceCreatePerEfect0PlayPacket` |
| 002e3740 | `btlVoiceUpdatePerEfect0EndPacket` |
| 002e37e0 | `btlVoiceCreatePerEfect0EndPacket` |
| 002e3830 | `btlVoiceInitPerEfect1Packet` |
| 002e3870 | `btlVoiceUpdatePerEfect1Packet` |
| 002e38a0 | `btlVoiceCreatePerEfect1Packet` |
| 002e3900 | `btlVoiceUpdatePerEfect1PlayPacket` |
| 002e3990 | `btlVoiceCreatePerEfect1PlayPacket` |
| 002e39e0 | `btlVoiceUpdatePerEfect1EndPacket` |
| 002e3a90 | `btlVoiceCreatePerEfect1EndPacket` |
| 002e3ae0 | `btlVoiceInitPerEfect2Packet` |
| 002e3b20 | `btlVoiceUpdatePerEfect2Packet` |
| 002e3b50 | `btlVoiceCreatePerEfect2Packet` |
| 002e3be0 | `btlVoiceUpdatePerEfect2EndPacket` |
| 002e3c80 | `btlVoiceCreatePerEfect2EndPacket` |
| 002e4720 | `btlSkillGetUnusableMessageId` |
| 002e4a40 | `btlBossCameraInitStateOwn` |
| 002e4f50 | `btlBossCameraInitStateSkillReciteP` |
| 002e5040 | `btlBossCameraUpdateStateSkillReciteP` |
| 002e5060 | `btlBossCameraInitStateSkillReciteE` |
| 002e58a0 | `btlBossCameraInitStateMoveTarget` |
| 002e70b0 | `btlBossCameraInitStateAttackShort` |
| 002e71c0 | `btlBossCameraUpdateStateAttackShort` |
| 002e7210 | `btlBossCameraInitStateAttackLong` |
| 002e7320 | `btlBossCameraUpdateStateAttackLong` |
| 002e76a0 | `btlBossCameraInitStateAttackDownE` |
| 002e7710 | `btlBossCameraUpdateStateAttackDownE` |
| 002e7890 | `btlBossCameraInitStateSkillExecPc` |
| 002e82b0 | `btlBossCameraInitStateSkillExecEc` |
| 002e87b0 | `btlBossCameraUpdateStateSkillExecEc` |
| 002e8820 | `btlBossCameraInitStateCommand` |
| 002e8a40 | `btlBossCameraInitStateTarget` |
| 002e8c80 | `btlBossCameraUpdateStateTarget` |
| 002e8c90 | `btlBossCameraInitStateFree` |
| 002e9170 | `btlBossPlaceUnits1C8` |
| 002e92c0 | `btlBossPlaceUnits1A0` |
| 002e9450 | `btlBossStart1A0` |
| 002e95f0 | `btlBossEnemyDead1A0` |
| 002e97e0 | `btlBossCheck1A0` |

`src/Graphics/Effect/eff_afpack.c` (1)

| address | name |
| --- | --- |
| 001ef500 | `brRootCreateBattleResultTask` |

`src/Graphics/Model/mdlEffect.c` (2)

| address | name |
| --- | --- |
| 00322010 | `mdlEffectInit` |
| 00351bb0 | `mdlEffectStartCrossfade` |

`src/Graphics/Model/mdlFile.c` (11)

| address | name |
| --- | --- |
| 0031b4a0 | `mdlFileFormatNpcModelPath` |
| 0031d6b0 | `mdlEffectListCreate` |
| 0031d700 | `mdlEffectListCopy` |
| 0031dd40 | `mdlEffectListSetColor` |
| 0031dff0 | `mdlCreateSharedWrapper` |
| 0031e0b0 | `mdlCloneSharedWrapper` |
| 0031ee80 | `mdlCueRetain` |
| 0031eeb0 | `mdlCueOwnerInit` |
| 0031eee0 | `mdlCueRelease` |
| 003210a0 | `mdlEffectGetTexture` |
| 003210c0 | `mdlFileCreateTmxTexture` |

`src/Graphics/Model/mdlManager.c` (5)

| address | name |
| --- | --- |
| 00318d10 | `mdlGetHelperMatrix` |
| 00318ed0 | `mdlGetHelperPosition` |
| 00318fc0 | `mdlGetHelperCount` |
| 003196f0 | `mdlDestroyAttachedWpn` |
| 0031b470 | `mdlClearListTails` |

`src/Kosaka/Field/k_dungeon.c` (12)

| address | name |
| --- | --- |
| 001bd8c0 | `K_FldDungeon_InitCells` |
| 001bf220 | `K_FldDungeon_GetCellMarkerPos` |
| 001c0040 | `K_FldDungeon_GetEncounterResult` |
| 001c00d0 | `K_FldDungeon_StopEffectEpl` |
| 001c0110 | `K_FldDungeon_StartEffectEpl` |
| 001c03b0 | `K_FldDungeon_IsRequestLoaded` |
| 001c07f0 | `K_FldDungeon_DestroyBattleEffectTasks` |
| 001c0880 | `K_FldDungeon_UpdateAtomicFadeCtlTask` |
| 001c0960 | `K_FldDungeon_UpdateRmdFadeCtlTask` |
| 001c0d30 | `K_FldDungeon_DestroyRmdFadeCtlTask` |
| 001c1e20 | `K_FldDungeon_DestroyTransWallCtlTask` |
| 001c2000 | `K_FldDungeon_SetTransWallCollisionTask` |

`src/Kosaka/Field/k_event.c` (3)

| address | name |
| --- | --- |
| 001c7e70 | `K_FldEvent_RequestTableData` |
| 001c7f20 | `K_FldEvent_InstallTableData` |
| 001c80c0 | `K_FldEvent_ReleaseTableData` |

`src/Kosaka/Field/k_fldCamera.c` (7)

| address | name |
| --- | --- |
| 001d5f90 | `K_FldCamera_UpdateFieldCameraRotationTask` |
| 001d6240 | `K_FldCamera_DestroyFieldCameraRotationTask` |
| 001d68e0 | `K_FldCamera_SaveCmr` |
| 001d69e0 | `K_FldCamera_RestoreCmr` |
| 001d6b10 | `K_FldCamera_RequestCmr` |
| 001d6bc0 | `K_FldCamera_ReadCmr` |
| 001d7260 | `K_FldCamera_LoadOpmap` |

`src/Kosaka/Field/k_fldFBN.c` (2)

| address | name |
| --- | --- |
| 001e2da0 | `K_FldFBN_RequestFbn` |
| 001e2e50 | `K_FldFBN_StartNpcModels` |

`src/Kosaka/Field/k_fldFrame.c` (15)

| address | name |
| --- | --- |
| 001a8920 | `K_Clump_AddMaterialNode` |
| 001a89c0 | `K_FldFrame_CompareNodeCameraDistance` |
| 001a8db0 | `K_FldFrame_UpdateEplTask` |
| 001a9390 | `K_FldFrame_SetEplSlotStatus` |
| 001a9400 | `K_FldFrame_StopEplSlot` |
| 001a9470 | `K_FldFrame_StopAllEplSlots` |
| 001a9500 | `K_FldFrame_UpdateEplDelayTask` |
| 001a9690 | `K_FldFrame_DestroyEplDelayTask` |
| 001a96c0 | `K_FldFrame_CreateEplDelayTask` |
| 001adc20 | `K_FldFrame_CtlSetPosition` |
| 001add40 | `K_FldFrame_UpdateCollisGrid` |
| 001b0220 | `K_FldFrame_GetMovePointCount` |
| 001b0240 | `K_FldFrame_SetMovePathMode` |
| 001b0250 | `K_FldFrame_SetMoveTurnMode` |
| 001b0260 | `K_FldFrame_SetMoverUpdateMode` |

`src/Kosaka/Field/k_fldrc.c` (3)

| address | name |
| --- | --- |
| 001b09b0 | `K_Fldrc_IsFpcLoaded` |
| 001b5a00 | `K_Fldrc_SetFilterAlpha` |
| 001b5ae0 | `K_Fldrc_SetMaterialColorUserData` |

`src/Kosaka/Field/k_sceneDraw.c` (7)

| address | name |
| --- | --- |
| 0019e1f0 | `K_SceneDraw_CompareCharCameraDistance` |
| 0019fd70 | `K_Scene_GetFldDirLightColor` |
| 0019fda0 | `K_Scene_GetFldDirLightMat` |
| 0019fec0 | `K_Scene_SetFilterAlpha` |
| 001a0040 | `K_Scene_SetFieldResVisible` |
| 001a09d0 | `K_Scene_GetCharAmbLightColor` |
| 001a13b0 | `K_Scene_AppendTextureToList` |

`src/Kosaka/Field/k_unit.c` (18)

| address | name |
| --- | --- |
| 001cd8e0 | `K_FldUnit_ResetPcModelSlots` |
| 001cd9a0 | `K_FldUnit_LoadPcModel` |
| 001ce880 | `K_FldUnit_ApplyPcWeaponAnims` |
| 001ce960 | `K_FldUnit_SetupPcUnits` |
| 001cfdd0 | `K_FldUnit_SetupEcUnit` |
| 001d00b0 | `K_FldUnit_SetupAllEcUnits` |
| 001d03f0 | `K_FldUnit_CreatePcUnits` |
| 001d0e50 | `K_FldUnit_RestorePcUnits` |
| 001d11b0 | `K_FldUnit_CreateEcModels` |
| 001d12d0 | `K_FldUnit_AreAllEcModelsStreamed` |
| 001d1360 | `K_FldUnit_RestoreEcUnits` |
| 001d1640 | `K_FldUnit_ReleaseSceneRes` |
| 001d1780 | `K_FldUnit_ReleasePcSceneRes` |
| 001d17f0 | `K_FldUnit_ReleaseEcSceneRes` |
| 001d37f0 | `K_FldUnit_SetEnemyPopPaused` |
| 001d3830 | `K_FldUnit_GetReaperCountdownStage` |
| 001d4180 | `K_FldUnit_DestroyPcBadstatTasks` |
| 001d4290 | `K_FldUnit_LoadEnemyTable` |

`src/Kosaka/k_battle.c` (4)

| address | name |
| --- | --- |
| 001d8c60 | `K_Encount_SetPaused` |
| 001d8cf0 | `K_Encount_DestroyTasks` |
| 001d9310 | `K_Encount_ListPartyBelow30PercentHp` |
| 001d96a0 | `K_Encount_ListPartyBetween30And60PercentHp` |

`src/Kosaka/k_clump.c` (2)

| address | name |
| --- | --- |
| 001a88e0 | `K_Clump_RenderVisibleAtomics` |
| 001a8910 | `K_Clump_ClearNodeList` |

`src/Kosaka/k_data.c` (16)

| address | name |
| --- | --- |
| 001b7bb0 | `K_Data_LoadFukaScript` |
| 001b7e60 | `K_Data_UpdateReadStartupDataTask` |
| 001b8000 | `K_Data_DestroyReadStartupDataTask` |
| 001b8030 | `K_Data_CreateReadStartupDataTask` |
| 001b8160 | `K_Data_RequestPackData` |
| 001b81f0 | `K_Data_InstallPackData` |
| 001b8600 | `K_Data_ReleasePackData` |
| 001b8680 | `K_Data_RequestNmScript` |
| 001b8710 | `K_Data_InstallNmScript` |
| 001b8870 | `K_Data_ReleaseNmScript` |
| 001b88d0 | `K_Data_RequestNsScript` |
| 001b8960 | `K_Data_InstallNsScript` |
| 001b8ae0 | `K_Data_ReleaseNsScript` |
| 001b8b40 | `K_Data_LoadComuTable` |
| 001b8c40 | `K_Data_LoadNpcComuScript` |
| 001b8d60 | `K_Data_GetEmptyComuRecord` |

`src/Kosaka/k_misc.c` (4)

| address | name |
| --- | --- |
| 001a5f30 | `K_Misc_UpdateRmdFadeTask` |
| 001a60a0 | `K_Misc_DestroyRmdFadeTask` |
| 001a60d0 | `K_Misc_CreateRmdFadeTask` |
| 001a6350 | `K_Misc_FindMaterialUserDataByName` |

`src/Kosaka/k_support.c` (2)

| address | name |
| --- | --- |
| 001da000 | `K_Support_SetPeriodicDisabled` |
| 001dca10 | `K_Support_LoadFieldIconTextures` |

`src/Kosaka/k_vpad.c` (10)

| address | name |
| --- | --- |
| 001e1300 | `K_VPad_SetControlMode` |
| 001e13c0 | `K_VPad_GetMoveSpeed` |
| 001e6cb0 | `K_VPad_RequestHbn` |
| 001e6d50 | `K_VPad_ReadHbn` |
| 001e7200 | `K_VPad_RequestFieldScript` |
| 001e7290 | `K_VPad_InstallFieldScript` |
| 001e7410 | `K_VPad_ReleaseFieldBuffer` |
| 001e7470 | `K_VPad_RequestMap` |
| 001e74e0 | `K_VPad_IsRequestLoaded` |
| 001e7520 | `K_VPad_DestroyRequest` |

### Corrections of wrong existing names (27) and the structural renames


`src/Battle/btlAICommand.c` (1)

| address | name | was |
| --- | --- | --- |
| 006975e0 | `gBtlAiPickTable` | `gFormationActionTable` |

`src/Battle/btlCamera.c` (13)

| address | name | was |
| --- | --- | --- |
| 002a5ee0 | `btlCameraInitStateSkillReciteP` | `btlCameraFrameActionDefault` |
| 002a5fd0 | `btlCameraInitStateSkillReciteE` | `btlCameraFrameActionPair` |
| 002a65f0 | `btlCameraInitStateMoveTarget` | `btlCameraFrameActionDuel` |
| 002a6ee0 | `btlCameraInitStateMoveTargetA` | `btlCameraFrameActionSide` |
| 002a7390 | `btlCameraInitStateMoveHome` | `btlCameraFrameActionTarget` |
| 002ad680 | `btlCameraInitStateSkillExecEc` | `btlCameraDispatchFrameMode` |
| 002adc30 | `btlCameraInitStateSkillExecOne` | `btlCameraFrameOrbitTight` |
| 002ae260 | `btlCameraInitStatePersona` | `btlCameraFrameActionUnitPose` |
| 002ae4d0 | `btlCameraInitStateOverlimit` | `btlCameraFrameActionUnitPoseMirror` |
| 002b1020 | `btlCameraInitStateAttackLong` | `btlCameraSetDefaultLimit` |
| 002b41e0 | `btlCameraInitStateReinforce` | `btlCameraFrameActionFocus` |
| 002b4bc0 | `btlCameraInitStateAssist` | `btlCameraSetVisibility` |
| 002b58f0 | `btlCameraInitStateAll` | `btlCameraFrameAllUnits` |

`src/Battle/btlEffect.c` (3)

| address | name | was |
| --- | --- | --- |
| 002bd590 | `btlEffectCreateSkillNameMessagePacket` | `btlEffectCreateSpriteFramePacket` |
| 002bd690 | `btlEffectCreateTextMessagePacket` | `btlPacketCreateSpriteStep` |
| 002bd780 | `btlEffectCreateCommandNameMessagePacket` | `btlPacketCreateSpriteTable` |

`src/Battle/btlFormation.c` (2)

| address | name | was |
| --- | --- | --- |
| 002b9030 | `btlFormationReleaseState` | `btlFormationSetPlacement` |
| 002b9350 | `btlFormationIsLoaded` | `btlFormationGetCount` |

`src/Battle/btlSupport.c` (2)

| address | name | was |
| --- | --- | --- |
| 002dd8e0 | `btlSoundCreateSetCueFlag20Packet` | `btlSoundCreateUnitFlagClearPacket` |
| 002dd960 | `btlSoundCreateClearCueFlag20Packet` | `btlSoundCreateUnitFlagSetPacket` |

`src/Battle/btlTarget.c` (1)

| address | name | was |
| --- | --- | --- |
| 002d1600 | `btlTargetGetGenusMask` | `btlTargetGetUnitIndex` |

`src/Event/Fcl/fclMisc.c` (1)

| address | name | was |
| --- | --- | --- |
| 003cf240 | `fclBankManagerSetState` | `fclCombine003cf240` |

`src/Graphics/Model/mdlEffect.c` (1)

| address | name | was |
| --- | --- | --- |
| 0034b690 | `effBlurFilterCopiedSetColor` | `effBlurFilterCopiedSetCount` |

`src/Kosaka/Field/k_fldFilter.c` (2)

| address | name | was |
| --- | --- | --- |
| 007ce2a4 | `sFilterPreviousIndex` | `sFilterBlendDuration` |
| 007ce2ac | `sFilterDuration` | `sFilterPrevious` |

`src/Kosaka/Field/k_sceneDraw.c` (1)

| address | name | was |
| --- | --- | --- |
| 001a0a10 | `K_Scene_GetCharDirLightColor` | `K_Scene_GetCharAmbLightColor` |

Structural, not in the registry:

- `include/Battle/btlFormationActions.h` -> `include/Battle/btlAIPickTable.h`, `BtlFormationActionRow` -> `BtlAiPickEntry`, guard
  `BTL_AI_PICK_TABLE_H` (commit `074a00744`; `gBtlAiPickTable` is the table the previous `gFormationActionTable` row of the corrections
  renamed: rows are {callback, AI script pick keyword}, nothing is a formation).
- `FldrcFilterWork.red / .green / .blue` (`k_fldrc.c`, +0x04, +0x08, +0x10) -> `filterIndex / filterType / duration` (`a10552c3f`): the three
  setters pass them as the arguments of `fldFilterBeginTransition(index, type, duration)`. The `K_Scene_SetFilter*` / `K_Fldrc_SetFilter*`
  wrappers the review mentions do not exist in the tree (the setters are still `func_001b5950/5990/59c0`, `func_0019fdd0/fe20/fe70`), so
  nothing else followed. The second model of the block, `FldFilterWork` in `k_fldFilter.h` (`unk_08` is the type, `unk_0c` the alpha), was
  not touched.

Side effects of the renames, each committed with the rename that caused it:

- `include/Kosaka/Field/k_unit.h` carried identity macros `#define func_001d03f0 func_001d03f0` for 12 of the renamed functions; they are
  no-ops and would have become `#define K_FldUnit_X K_FldUnit_X`, so they were deleted (`80a76d146`).
- `src/Battle/btlAIScript.c`: the comment above `btlEffectAddFloatFirst` cited `func_002bce10`, which `data_audit`'s dead-function gate
  counted as that helper's retail mention; the rename made it `btlEffectDrawUnitHpGauge` and the gate failed, so the comment now also
  carries the address (`002bce10`; comment only).
- `tests/test_linking.py` and `tools/symnames.py` named `btlFormationSetPlacement` (now `btlFormationReleaseState`); `docs/matching-levers.md`
  named `btlCameraSetVisibility`.
- `config/proto_conflicts_baseline.txt`: ten keys moved to the new names and the file is in sort order again (same sites, same counts);
  `config/retail_view_allowlist.txt`: 7 lines whose prose or key spelled a renamed function; `config/name_twins_allowlist.txt`: the
  `002db980` group line left (both spellings are one name now).

## Not applied

Three of the 253 reviewed `high` rows:

- **`001a7660` `K_Clump_HasBucketEntries`** (reviewer: ACCEPT high). The body (`k_clump.c`) returns 0 for a NULL state, for `state[0] == 0` and
  when the five lists `state[3]`, `[4]`, `[5]`, `[9]`, `[10]` (the per-kind material node lists of kinds 5, 6, 2, 3, 4) are all empty. "Bucket" is
  a word of the proposal only (nothing in `k_clump.c` or its header says it), and the name says neither which of the ten kind lists
  it tests nor what the entries are. Left to a pass that names the kinds.
- **`002c6f50` `btlAICommandStartProcedure`** and **`001ba5f0` `K_Field_CreateRootTask`** (both ACCEPT high; the names are right). Both
  addresses are address-spelling twins in `config/name_twins_allowlist.txt` (`FUN_002C6F50` beside `func_002c6f50`; `FUN_001ba5f0` beside
  `func_001ba5f0`): another unit declares the function with its own, different types. Renaming both spellings joins the declarations, and
  that is a prototype job, not a naming one: `002c6f50` turned `btlTarget.c` `002d1c20` MATCH nd0 into MISMATCH nd 8 (its call
  `FUN_002C6F50(work->action, &work->action->target, ...)` needs the unit's own declaration), `001ba5f0` made four functions of
  `k_sequence.c` (`001b79f0`, `001b7a50`, `001b7a90`, `001b7ac0`) COMPILE_ERROR (`extern u32 FUN_001ba5f0(u32 parentTask, ...)`). The tool restored
  both runs; the twin-group lines and the placeholder registrations stay.

Left alone on purpose:

- the `btlVoice.c` unit/file rename (out of scope per the task). 44 of the new names are defined in that file: 20 carry the `btlVoice` prefix
  (`btlVoiceCreatePerEfect0Packet` ... `btlVoiceFreePlaybackBuffers`), 23 are `btlBoss*` (the boss camera and per-encounter sequences) and one is
  `btlSkillGetUnusableMessageId`. The review calls the unit name wrong (retail has `btlSupport.c` and `btlBossElizabeth.c`, no `btlVoice.c`) and the
  `btlVoice` prefix with it ("needs a second look, not urgent"); the 20 `btlVoice*` names follow the unit's current name and may change with it;
- the `BtlAction *formation` parameter names of the 50 `btlAICommandPick*` declarations and definitions (the review calls them P4-era
  leftovers): a parameter rename touches every body, left for a pass of its own;
- all `medium`/`low` rows, including the six camera update functions of `rename-queue-camera.tsv` and the `btlCameraNoOp*` unification.

Judgement calls kept (applied, but worth a second look): `btlReleaseSoundBank` keeps the field word `soundBank` of
`gBtl->soundBankCdvd`, whose file table is the `BSV40x.BVP` pack (the reviewer's pattern 1: a name that inherits a field word);
`btlEffectGetSlotIdFromMask` (`002bbfa0`) maps a bad-status mask to an effect id (0x24..0x2d) and "slot" is the decomp's own word for it in `btlUnit.c`;
`K_Misc_FindMaterialUserDataByName` leaves the last array when nothing matches (the loop has no NULL path), the name says what it is for;
`K_Encount_ListPartyBelow30PercentHp` also skips downed members (its comment says so); `btlSkillGetUnusableMessageId` maps the reasons 2..7
of the skill checks `func_002e4430`/`func_002e47a0` (target count 0, condition not met, ...).

## Registry

- `config/name_sources.txt`: +277 lines (`tools/rename.py`), the 27 lines of the old names gone (one of them, `K_Scene_GetCharAmbLightColor`, was
  class `retail-symbol`, `fclCombine003cf240` too: both new lines are our own), 11 lines of other names whose reason spelled a renamed
  identifier now spell the new one (e.g. `sBtlCameraSinC13C`). No reason names a placeholder function: callee placeholders in the code facts became
  the callee's new name when the callee is in the batch, else `the function at <address>`.
- `config/symbols_recovered.txt`: 38 lines removed (placeholder registrations of renamed addresses), 5 lines renamed (`K_Scene_GetCharDirLightColor`,
  `btlCameraInitStateAll`, `sFilterDuration`, `sFilterPreviousIndex`, `gBtlAiPickTable`).
- `config/symbol_addrs.txt`: two real names renamed in the splat map (`K_Scene_GetCharAmbLightColor` -> `K_Scene_GetCharDirLightColor` at `001a0a10`,
  `fclCombine003cf240` -> `fclBankManagerSetState` at `003cf240`); its `func_` lines are untouched. `configure.py --force-split` re-split cleanly.

## Gates (this worktree, tip of a work branch)

| gate | result |
| --- | --- |
| full `verify.py` vs the baseline report | 14049 rows, **0** status / normalized_diff / size / window changes (10247 MATCH, 3800 NONMATCHING, 2 STUB; 8238 MATCH / 7 NONMATCHING first-party as before); 274 rows differ in the function's *name* (250 + 13 + 11), 431 rows only in a relocation's symbol *name* (1307 relocations, same offset, type, retail target and symbol index) |
| plausibility `--gate --callcast --unions --unions2 --puns --launder --pragmas --rwslots --argcast` | rc 0, no PLAUSIBILITY line |
| `name_audit --gate` (includes `name_dupes --gate`, one name per address) | rc 0: 0 unsourced, every registered address has one name |
| `reloc_audit --report build/batch_full.json --gate` | rc 0 |
| `return_audit --gate` | rc 0: 2907 findings, 0 new, 0 allowlist/baseline problems |
| `defuse_check --gate`, `ninja protos`, `proto_conflicts --gate` | rc 0 (conflicts 0, allowed 33) |
| `ninja lint` / `ninja literals` / `ninja data` | rc 0 each (0 findings; 3508 functions, 5850 literals, 0 mismatches; 367 tables, 0 problems, dead-function 0) |
| `configure.py --force-split && ninja` | loadable image sha1 `9203646d...` OK, `SLUS_216.21` sha1 `3929cd7c...` OK |
| `link_report.py` | identical to `p3fes-complete` `e4afa25e7` (251 units, 9396 from C, 3797 from retail bytes, 3 demoted) |
| `eol_check.py` | 0 files with a wrong line ending |
| `pytest tests` | 1162 passed, 4 skipped, 12 subtests passed (7:30); the first run had one failure, a test that named `btlFormationSetPlacement`, fixed in `b394756e0` |

## Orpheus (read-only `git grep` of `origin/main` `eb917c1` and `fix/stack-layout` `ba02daf` in <local checkout>, pinned decomp `8bbffd94`)

The old names and placeholders below are what the submodule bump has to follow. The two refs hit the same files and the same lines
(`docs/p3/M3-REPORT.md` is 4 lines earlier on `fix/stack-layout`). Nothing under `overrides/`, `src/` (outside `parked/p4`) or
`config/*.tsv` other than the files below spells a renamed name.

**Spelled by the placeholder of a renamed function (these break or go stale at the bump; same files and lines on both refs except `docs/p3/M3-REPORT.md`, 285 on `origin/main`, 281 on `fix/stack-layout`):**

- `config/mirror_fixes_late.txt`: lines 84 (`func_001bf220` -> `K_FldDungeon_GetCellMarkerPos`), 85 (`func_001bf220` -> `K_FldDungeon_GetCellMarkerPos`), 86 (`func_001bf220` -> `K_FldDungeon_GetCellMarkerPos`), 87 (`func_001bf220` -> `K_FldDungeon_GetCellMarkerPos`), 88 (`func_001bf220` -> `K_FldDungeon_GetCellMarkerPos`), 89 (`func_001bf220` -> `K_FldDungeon_GetCellMarkerPos`), 90 (`func_001bf220` -> `K_FldDungeon_GetCellMarkerPos`), 91 (`func_001bf220` -> `K_FldDungeon_GetCellMarkerPos`)
- `config/port0_views.tsv`: lines 86 (`func_001a9400` -> `K_FldFrame_StopEplSlot`)
- `config/port_symbols_manual.txt`: lines 21 (`func_001b8c40` -> `K_Data_LoadNpcComuScript`), 23 (`func_001b8c40` -> `K_Data_LoadNpcComuScript`), 24 (`func_001b8c40` -> `K_Data_LoadNpcComuScript`)
- `docs/p3/M3-REPORT.md`: lines 285 (`func_001b8c40` -> `K_Data_LoadNpcComuScript`)
- `docs/p3/bug-classes.md`: lines 72 (`func_001bf220` -> `K_FldDungeon_GetCellMarkerPos`), 73 (`func_002e82b0` -> `btlBossCameraInitStateSkillExecEc`), 74 (`func_002c3400` -> `btlCond_MYHOJO`), 146 (`func_0027e310` -> `btlPacketFindWaitingByUid`)
- `tools/p3/data/override_map.tsv`: lines 38 (`func_0027dcd0` -> `btlLoadResourceDesc`)

**Spelled by an old real name that this batch renamed (same hits on both refs; `docs/p3/M3-REPORT.md` is line 300 on `origin/main`, 296 on `fix/stack-layout`):**

- `docs/p3/M3-REPORT.md`: lines 300 (`btlEffectCreateSpriteFramePacket`)
- `docs/platform/crt_callers.tsv`: lines 4103, 4104, 4105, 4106, 4115 (`btlCameraFrameActionFocus`, `btlCameraFrameActionSide`, `btlCameraFrameActionTarget`, `btlCameraFrameActionUnitPose`, `btlCameraFrameActionUnitPoseMirror`)
- `parked/p4/config/mirror_fixes.txt`: lines 909 (`btlEffectCreateSpriteFramePacket`)
- `parked/p4/docs/golden_mode/specs/re/l1-image-literals-archive.jsonl`: lines 163 (`btlPacketCreateSpriteTable`)
- `parked/p4/docs/golden_mode/specs/re/l1-image-literals-triage.jsonl`: lines 425, 426 (`btlPacketCreateSpriteTable`)
- `parked/p4/docs/golden_mode/specs/re/l1-image-literals.jsonl`: lines 425, 426 (`btlPacketCreateSpriteTable`)
- `parked/p4/src/platform/golden/golden_mode_literal_manifest.inc`: lines 7679, 7702 (`btlPacketCreateSpriteTable`)
- `parked/p4/tests/tests/golden_skill_flags_fixture.c`: lines 29, 31 (`btlEffectCreateSpriteFramePacket`, `btlPacketCreateSpriteStep`)
- `parked/p4/tests/tests/item_use_consumer_test.c`: lines 158 (`btlPacketCreateSpriteTable`)
- `tools/mipsdiff/sigs.txt`: lines 2645, 2649, 2651, 2664, 2667, 2677, 2679, 2690, 2721, 2724, 2764, 2847, 2989, 2990, 2991, 5333 (`btlCameraDispatchFrameMode`, `btlCameraFrameActionFocus`, `btlCameraFrameActionPair`, `btlCameraFrameActionSide`, `btlCameraFrameActionTarget`, `btlCameraFrameActionUnitPose`, ...)
- `tools/p3/data/twinmap.tsv`: lines 815, 1926, 1928, 1930, 1932, 1946, 1949, 1960, 1962, 1974, 2005, 2008, 2025, 2065, 2069, 2559, 2732, 2734, 2881, 2883, 2885, 9002 (`K_Scene_GetCharAmbLightColor`, `btlCameraDispatchFrameMode`, `btlCameraFrameActionDuel`, `btlCameraFrameActionFocus`, `btlCameraFrameActionPair`, `btlCameraFrameActionSide`, ...)

What each hit is:

- `config/mirror_fixes_late.txt:84-91` are **mirror-fix rules whose source text contains `func_001bf220(`** (`src/Yajima/y_stparts.c`, eight rules of the
  struct-return fix): after the bump the decomp text says `K_FldDungeon_GetCellMarkerPos(`, so these rules stop matching. Update both columns.
- `config/port0_views.tsv:86` (`src/Kosaka/Field/k_dungeon.c`, `func_001a9400` and its prototype text) names `K_FldFrame_StopEplSlot` after the bump. (Line 16 names
  `FUN_002C6F50` / `func_002c6f50`, which this batch did *not* rename.)
- `config/port_symbols_manual.txt:21,23,24` and `tools/p3/data/override_map.tsv:38` are comments / the `p3name` column; `docs/p3/*.md` is prose.
- `tools/p3/data/twinmap.tsv` rows carry the P3 name in column 8 (`retarget.py` reads it as `f[7]`) and the P4 name in column 4: the P3 column is stale
  after the bump (`K_Scene_GetCharAmbLightColor` at 815 is the one whose meaning changed: `001a0a10` now `K_Scene_GetCharDirLightColor`); the P4 names are P4's.
- `tools/mipsdiff/sigs.txt` rows are keyed by **P4 address** with P4's own names (the same spelling as the old P3 names because the old names were P4 twin names);
  unaffected. The same holds for everything under `parked/p4/` (P4 sources, literal manifests, tests that define their own
  `btlEffectCreateSpriteFramePacket` stubs).
- `docs/platform/crt_callers.tsv:4103-4106,4115` is a generated table of P3 function names per file (`btlCamera.c`): regenerate.

## Clock (EST, 2026-12-05)

Worktree and configure 09:42-09:45; reading and table checks to 09:55; `tools/rename.py` extension 09:57; corrections plan 09:58-10:12; new-name plan 10:12-11:08 (34 runs, ~1.5 min each, one defining file per commit; 2 runs failed their unit check and were restored); merged 11:09; full verify 11:11-11:16; ninja, plausibility and the other gates 11:16-11:30; pytest and plausibility re-run on the final tree 11:42-11:50.

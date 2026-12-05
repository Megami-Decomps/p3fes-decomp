# Recovery inventory 33: names-batch3: the reviewed names batch 2 did not cover

(from `p3fes-complete` `e0d5ed4bd`; status reference the baseline report). Input
(<worktree>, namerev1 round 4): the 149 rows whose last column says `no` (not covered by names-apply2): the 19 review files
battle-10, battle-11, calendar-1/2, chrdsp-1, debugstr-1, event-1, frfont-1, gdata-1, graphics-3, kosaka-6, loaders-1, maestro-1, main-1, misc-1,
scene-1, tasks-1, yajima-1/2 (all `ACCEPT`/`RENAME` at final confidence `high`).

**148 renames applied, 1 not applied** (`00358460` `effMiscDrawScreenColor`: a twin address, below). 30 rename commits (one defining file each, the
two `fclBankManager` runs squashed into one as group G6 asks), one evidence-wording commit, one `proto_conflicts` baseline commit and this note. Nothing is merged or published.

| review file | rows | applied | not applied |
| --- | ---: | ---: | --- |
| tasks-1 | 14 | 14 | |
| gdata-1 | 14 | 14 | |
| scene-1 | 14 | 14 | |
| battle-10 | 12 | 12 | |
| debugstr-1 | 11 | 11 | |
| frfont-1 | 11 | 11 | |
| yajima-1 | 11 | 11 | |
| loaders-1 | 10 | 10 | |
| calendar-1 | 8 | 8 | |
| misc-1 | 8 | 8 | |
| battle-11 | 8 | 8 | |
| yajima-2 | 8 | 8 | |
| kosaka-6 | 6 | 6 | |
| chrdsp-1 | 4 | 4 | |
| maestro-1 | 2 | 2 | |
| main-1 | 2 | 2 | |
| calendar-2 | 2 | 2 | |
| event-1 | 2 | 2 | |
| graphics-3 | 2 | 1 | `00358460` `effMiscDrawScreenColor` |
| **total** | **149** | **148** | **1** |

Name classes in `config/name_sources.txt`: `inferred` 126, `debug-string` 13, `file-literal` 8, `p4-twin` 1 (see Method). Every row is a
placeholder (`FUN_`/`func_`) becoming a name: no existing name was renamed, so no old name is left behind in the tree.

## Method

`tools/rename.py` (batch-2 version: plan with `file`, `source`, `reason`), one run per defining file, each run verifying every touched unit
against `build/verify.json` (a copy of `merged537.json`: a MATCH row must stay MATCH at the same `normalized_diff`), then `name_audit`,
`name_dupes` and `defuse_check --gate` before the commit. I read every row myself (the function body, its callers in `src/`, the callee names) and
used the reviewers' verdicts as the shortlist, not as proof. The reasons are built from the proposals' evidence (`inferred: runtime: Orpheus
fntrace (N routes, T flips traced): ran in A flips ..., situation:...; code: ...`, the runtime half being the Orpheus native port, not the PS2
binary); callee placeholders in a reason became the callee's name (this batch's new name, or the existing name) or `the function at <address>`.

Beyond the read:

- **Table-backed rows were checked against the retail image** (`build/SLUS_216.21`), not against the reviewers' text:
  - 12 `btlBossCamera{Init,Update}State<Name>` names of group G2 (`btlVoice.c`, one commit with the `gBtlBossCameraStateEntries` rows of `btlBoss.c`):
    each address was looked up in the 3 x 40 x 20-byte table at `0x00699280`; the row index k is the state at row k of the camera state table at
    `0x00693a18` counted from its NULL and NOP rows, whose name strings give the state names. All 12 sit in the rows they are named for:
    `002e7330`/`002e7680` ATTACK_DOWN_P (set 0, init/update), `002e77c0`/`002e7810` ATTACK_SLIP (set 0), `002e8d20`/`002e8d40` ROUNDUP (set 0),
    `002e7880` MOVE_HOME (set 0, empty body), `002e4a30` MOVE_TARGET / MOVE_TARGET_A / MOVE_HOME init of set 2 (one empty function, hence
    `MoveSet2`), `002e9060` ATTACK_SHORT..ATTACK_COMB init of set 2 (six rows, `AttackSet2`), `002e8d70` ORDER (all three sets), `002e8e20` ALL and
    `002e8f40` ENEMY_ALL (sets 0 and 1). `Set2` is the set index of the table, not a camera set name.
  - the four sequence-table names: `gAdminiSeqTable` at `0x0068f020` is 8 rows x {call, exit, check} (12 bytes); row 2 (FIELD) is
    `{001b77b0, 001b7850, 001b78a0}` (`K_Seq_CallField`, beside the named `K_Seq_ExitField` / `K_Seq_CheckField`), row 4 (MAP) is
    `{004241e0, 00424230, 004242b0}` (`Y_Misc_SeqCallMap`, `Y_Misc_SeqExitMap`, `Y_Misc_SeqCheckMap`). The proposals counted words from `0x68f02c`
    (`row 3`, `row 9`, `row 10`, `row 11`); the registered evidence now says the real row.
  - the two message tag handlers: entries 53 and 54 of the table at `0x006a2378` are `003ae870` and `003ae8d0`, entry 10 is `003ac900` (the
    reviewer's FullName row, medium, not in this batch). The font engine indexes the table from `0x006a2370` and asserts command >= 2, so the retail command
    ids are entry + 2 (month 55 = 0x37, day 56 = 0x38); the names do not depend on it.
- **Classes**: `name_audit`'s classifier scans 400 lines after a definition, which can reach the next function's literals; I classified on the
  function's own text (marker to next marker). `debug-string` (13): the whole name is inside a literal the function itself prints
  (`brfUpdateFriendEquip`, `itfMesMngRequestMessage`, `itfPnlRegist2`, `itfPnlRelease`, `itfPnlSetPosition`, `itfPnlSetPositionOffset`,
  `itfPnlSetColor`, `psStatusStart`, `psStatusSetStateON`, `psStatusSetStateOFF`, `psStatusSpriteInit`, `fclBankManagerRequest`,
  `fclCombineRootListStart`); `fclBankManagerRequest` and `fclCombineRootListStart` also carry the unit literal, but the debug string is the
  stronger class (batch 2 did the same for `fclBankManagerSetState`). `file-literal` (8): the unit's assert literal is in the body and its stem is the
  module prefix of the name (`datCalcGetUnitSkills`, `datCalcGetSkillName`, `datCalcGetArcanaName` with `datCalc.c`; `frFontSetListMode`,
  `frFontEnableList`, `frFontSetListSlot`, `frFontSetLinePosition` with `frFont.c`; `fclBankManagerUpdateTask` with `fclBankManager.c`).
  `p4-twin` (1): `mdlEffectCaptureCrossfadeDisplay` is in `build/grandfathered_twins.json` (`00351290` <-> P4 `004b2780`, reloc-masked bytes
  identical) and the P4 map names it `effCrossfadeCaptureDisplay` (shares the words `Crossfade`, `Capture`, `Display`); the body agrees (it
  captures the display into the crossfade camera texture). The two other rows whose proposal says "P4 twin ... norm-exact" (`datLevelFromExp`,
  `datPersonaGetArcana`) are not in that map, which only lists grandfathered functions, so they stay `inferred` with the P4 name in the reason
  as corroboration, not as the class.
- The SWAP of the apply list (`001a0a10` -> `K_Scene_GetCharDirLightColor` before `001a09d0` takes `K_Scene_GetCharAmbLightColor`) was already
  done by batch 2 (both registered, `symbols_recovered.txt` has `K_Scene_GetCharDirLightColor = 0x001a0a10`); nothing to do here.
- Collisions: every final name was searched case-insensitively in `src`, `include`, `config`, `tools`, `tests`, `docs`; the only hits are the
  debug-string names inside the string literals of their own functions and `itfMesMngRequestMessage` inside the evidence text of the data name
  `sItfMesRequestTypeLog`.

## Not applied

- **`00358460` `effMiscDrawScreenColor`** (graphics-3, ACCEPT high; the name is right: the body is a full-screen 640x448 quad of one colour, and the P4
  map names the twin `effMiscDrawScreenColor`). The address is a twin in `config/name_twins_allowlist.txt` (`FUN_00358460` x2, `func_00358460` x6):
  `mdlEffect.c` declares it as the K&R alias `extern u64 FUN_00358460;` (with the comment "Typed aliases preserve the floating-point ABI") and
  calls it with a `u8[4]` colour (`FUN_00358460(color,0)`), `effMisc.h` declares the real `void func_00358460(const RwRGBA*, u32)`. Renaming
  both spellings joins the two declarations and every function of `mdlEffect.c` becomes `COMPILE_ERROR` (`rename.py` stopped at the unit check,
  `00357450` .. `003243d0` MATCH nd0 -> COMPILE_ERROR, and restored the tree). That is a prototype job (retype `color` and drop the alias), not a
  naming one, the same case as `002c6f50` / `001ba5f0` of batch 2. The twin-group line and the placeholder registration stay.

No other row was skipped on reading: none overclaimed on the body or the callers.

Applied, but worth a second look (each is true of the body; the retail name may differ):

- `psStatusUpdateTask` (`003ca230`): the body itself logs `psStatusCalc START` / `LOAD` / `LOAD_SYNC`, so the retail name may be `psStatusCalc`; the
  name states the role (update callback of the `psStatus` task) and the registered reason says so.
- `clnd<Slot>Seq` (`clndAsaSeq` ... `clndSinyaSeq`) are composed from the `!!!!!!!<slot> seq` log strings and the time-slot atom; the time slots
  0 and 8 have no such string and stay unnamed.
- the `Y_Misc_` prefix of the `y_lmap proc` / `y_boxfill proc` / `y_LMapMenu proc` / `lmap_model_move` task functions follows the existing
  family (`y_lmap.c` and `y_misc.c` are decomp file names; the task strings would suggest `Y_Lmap_` if the family is ever split); `Lmap` against
  `LMap` follows the strings.
- `frFontListReleaseWhenFadedAlt` (`003affd0`) and `frFontListReleaseWhenFaded` (`003b0170`) are byte-identical copies with different callers; `Alt`
  marks the second copy.
- the `ItemSlot`/`EquipPair` `Value` accessors (`datGetItemSlotValue`, `datSetItemSlotValue`, `datGetEquipPairValue`, `datSetEquipPairValue`) follow the
  struct field `value`, which is an item count by behaviour: rename the four with the field if it is ever renamed.
- `H_Chrdsp_RequestBust` (`00106860`) prints `!!! READ DISP2  %d`, so the retail name may be `ReadDisp2`; `itfPnlSetColor` (`003a8fb0`) stores four values
  typed as coordinates in the decomp (the caller passes red/green/blue/0), the retail string wins over the field typing.
- `datGetRankWeightRow` returns the row's `weights` array: the row is the 16 bytes of `weights`, so the address is the row's.
- the four stray `extern code FUN_004229d0;`-style lines of `src/rw/{rprandom,rpusrdat,rpworld,rtanim}.c` (two blocks each, names `Y_Misc_CreateBoxfillProcTask`,
  `Y_Misc_SetBoxfillDepth`, `Y_Misc_SetBoxfillRect`, `Y_Misc_SetBoxfillColor`) were declarations in vendor files that nothing uses; they follow the rename
  (8 lines per file), they are not part of this batch's judgement.

## Applied (148 renames)

`src/Battle/btlEffect.c` (1)

| address | name | class |
| --- | --- | --- |
| 002bfc00 | `btlEffectCreateBattlePanelLoadPacket` | inferred |

`src/Battle/btlVoice.c` (12)

| address | name | class |
| --- | --- | --- |
| 002e4a30 | `btlBossCameraInitStateMoveSet2` | inferred |
| 002e7330 | `btlBossCameraInitStateAttackDownP` | inferred |
| 002e7680 | `btlBossCameraUpdateStateAttackDownP` | inferred |
| 002e77c0 | `btlBossCameraInitStateAttackSlip` | inferred |
| 002e7810 | `btlBossCameraUpdateStateAttackSlip` | inferred |
| 002e7880 | `btlBossCameraInitStateMoveHome` | inferred |
| 002e8d20 | `btlBossCameraInitStateRoundup` | inferred |
| 002e8d40 | `btlBossCameraUpdateStateRoundup` | inferred |
| 002e8d70 | `btlBossCameraInitStateOrder` | inferred |
| 002e8e20 | `btlBossCameraInitStateAll` | inferred |
| 002e8f40 | `btlBossCameraInitStateEnemyAll` | inferred |
| 002e9060 | `btlBossCameraInitStateAttackSet2` | inferred |

`src/Event/Fcl/fclBankManager.c` (1)

| address | name | class |
| --- | --- | --- |
| 003cfe50 | `fclBankManagerUpdateTask` | file-literal |

`src/Event/Fcl/fclCombine.c` (1)

| address | name | class |
| --- | --- | --- |
| 003d2f00 | `fclCombineRootListStart` | debug-string |

`src/Event/Fcl/fclMisc.c` (9)

| address | name | class |
| --- | --- | --- |
| 003c9850 | `psStatusStart` | debug-string |
| 003c9d00 | `psStatusSetStateON` | debug-string |
| 003c9d80 | `psStatusSetStateOFF` | debug-string |
| 003c9fe0 | `psStatusSpriteInit` | debug-string |
| 003ca230 | `psStatusUpdateTask` | inferred |
| 003ca610 | `psStatusUpdateDrawLowTask` | inferred |
| 003ca660 | `psStatusUpdateDrawHighTask` | inferred |
| 003ca6b0 | `psStatusDestroyTask` | inferred |
| 003cf960 | `fclBankManagerRequest` | debug-string |

`src/Event/mt_evtCardEffect.c` (1)

| address | name | class |
| --- | --- | --- |
| 003a0e90 | `evtCardEffectUpdateEffTask` | inferred |

`src/Event/mt_misc.c` (1)

| address | name | class |
| --- | --- | --- |
| 003952d0 | `mtMiscPlayEventAdx` | inferred |

`src/Graphics/Model/mdlEffect.c` (1)

| address | name | class |
| --- | --- | --- |
| 00351290 | `mdlEffectCaptureCrossfadeDisplay` | p4-twin |

`src/Kosaka/Field/k_dungeon.c` (2)

| address | name | class |
| --- | --- | --- |
| 001bb090 | `K_FldDungeon_PlacePattern` | inferred |
| 001bc630 | `K_FldDungeon_FindPatternPlacement` | inferred |

`src/Kosaka/Field/k_event.c` (1)

| address | name | class |
| --- | --- | --- |
| 001c8120 | `K_FldEvent_PlaceExtraPartyInHeroCell` | inferred |

`src/Kosaka/Field/k_fldFrame.c` (3)

| address | name | class |
| --- | --- | --- |
| 001a91b0 | `K_FldFrame_StartEplSlot` | inferred |
| 001afa20 | `K_FldFrame_AddMovePoint` | inferred |
| 001b00c0 | `K_FldFrame_ClearMovePoints` | inferred |

`src/Kosaka/k_sequence.c` (1)

| address | name | class |
| --- | --- | --- |
| 001b77b0 | `K_Seq_CallField` | inferred |

`src/Main/Battle/Data/datCalc.c` (7)

| address | name | class |
| --- | --- | --- |
| 003005a0 | `datCalcGetUnitPhysicalCondition` | inferred |
| 003083f0 | `datCalcGetSkillCost` | inferred |
| 003086c0 | `datCalcGetSkillCostType` | inferred |
| 00308bb0 | `datCalcGetUnitSkills` | file-literal |
| 0030bb40 | `datCalcGetSkillName` | file-literal |
| 0030bbb0 | `datCalcGetArcanaName` | file-literal |
| 0030bc20 | `datCalcGetSkillCardSkillId` | inferred |

`src/Main/Battle/Data/datPersona.c` (3)

| address | name | class |
| --- | --- | --- |
| 00173280 | `datPersonaGetArcana` | inferred |
| 001749a0 | `datPersonaGetHeroPersonaById` | inferred |
| 001779a0 | `datClearPartySavedEquipments` | inferred |

`src/Main/Battle/Result/br_friend.c` (1)

| address | name | class |
| --- | --- | --- |
| 001fa450 | `brfUpdateFriendEquip` | debug-string |

`src/Main/Social/gc_res.c` (3)

| address | name | class |
| --- | --- | --- |
| 0021a840 | `gcResRequestMiscCardTexture` | inferred |
| 0021a920 | `gcResRequestSuitCardTexture` | inferred |
| 0021ab80 | `gcResRequestPersonaCardTexture` | inferred |

`src/Main/g_data.c` (11)

| address | name | class |
| --- | --- | --- |
| 0016c1d0 | `datLoadHelpAndItemTables` | inferred |
| 0016d280 | `datLevelFromExp` | inferred |
| 0016dce0 | `datIsSocialLinkIdValid` | inferred |
| 00170670 | `datGetItemSlotId` | inferred |
| 001706c0 | `datGetItemSlotValue` | inferred |
| 00170710 | `datSetItemSlotValue` | inferred |
| 00170ab0 | `datGetEquipPairValue` | inferred |
| 00170b20 | `datSetEquipPairId` | inferred |
| 00170b90 | `datSetEquipPairValue` | inferred |
| 001714b0 | `datGetRankWeightRow` | inferred |
| 001714d0 | `datGetStatRangeRow` | inferred |

`src/Main/g_data_2.c` (3)

| address | name | class |
| --- | --- | --- |
| 0017b1a0 | `datClearCharIdBits` | inferred |
| 0017b260 | `datIsCharIdBitSet` | inferred |
| 0017b2a0 | `datClearPersonaSlotBits` | inferred |

`src/Scene/mt_scene.c` (14)

| address | name | class |
| --- | --- | --- |
| 003b5f70 | `MT_Scene_CreateResType07` | inferred |
| 003b6180 | `MT_Scene_CreateResModelUnk` | inferred |
| 003b64c0 | `MT_Scene_CreateResType06` | inferred |
| 003b66b0 | `MT_Scene_CreateResType11` | inferred |
| 003b6790 | `MT_Scene_CreateResFld` | inferred |
| 003b6870 | `MT_Scene_CreateResFldHit` | inferred |
| 003b69a0 | `MT_Scene_CreateResType21` | inferred |
| 003b6ad0 | `MT_Scene_CreateResType14` | inferred |
| 003b6b90 | `MT_Scene_CreateResType15` | inferred |
| 003b6c50 | `MT_Scene_CreateResType16` | inferred |
| 003b6d10 | `MT_Scene_CreateResType17` | inferred |
| 003b6dd0 | `MT_Scene_CreateResType18` | inferred |
| 003b6e90 | `MT_Scene_CreateResType19` | inferred |
| 003b6f50 | `MT_Scene_CreateResType20` | inferred |

`src/Yajima/y_lmap.c` (14)

| address | name | class |
| --- | --- | --- |
| 00421770 | `Y_Misc_UpdateLmapProcTask` | inferred |
| 00421d70 | `Y_Misc_DestroyLmapProcTask` | inferred |
| 00421de0 | `Y_Misc_CreateLmapProcTask` | inferred |
| 00421f10 | `Y_Misc_GetLmapProcDataRequest` | inferred |
| 00422670 | `Y_Misc_UpdateBoxfillProcTask` | inferred |
| 004229a0 | `Y_Misc_DestroyBoxfillProcTask` | inferred |
| 004229d0 | `Y_Misc_CreateBoxfillProcTask` | inferred |
| 00422c10 | `Y_Misc_SetBoxfillDepth` | inferred |
| 00422c30 | `Y_Misc_SetBoxfillRect` | inferred |
| 00422c90 | `Y_Misc_SetBoxfillColor` | inferred |
| 00422cd0 | `Y_Misc_SetBoxfillShown` | inferred |
| 00422ce0 | `Y_Misc_UpdateLMapMenuProcTask` | inferred |
| 00423790 | `Y_Misc_DestroyLMapMenuProcTask` | inferred |
| 004238b0 | `Y_Misc_CreateLMapMenuProcTask` | inferred |

`src/Yajima/y_misc.c` (7)

| address | name | class |
| --- | --- | --- |
| 004241e0 | `Y_Misc_SeqCallMap` | inferred |
| 00424230 | `Y_Misc_SeqExitMap` | inferred |
| 004242b0 | `Y_Misc_SeqCheckMap` | inferred |
| 004260a0 | `Y_Misc_UpdateLmapModelMoveTask` | inferred |
| 004264a0 | `Y_Misc_DestroyLmapModelMoveTask` | inferred |
| 0042aa40 | `Y_Misc_RequestSmapFloorFiles` | inferred |
| 004302b0 | `Y_Misc_LoadSmapTextures` | inferred |

`src/Yajima/y_stparts.c` (3)

| address | name | class |
| --- | --- | --- |
| 004561d0 | `Y_StParts_SetIconPosition` | inferred |
| 004563b0 | `Y_StParts_SetIconRotation` | inferred |
| 0045a3e0 | `Y_StParts_RequestTimerStop` | inferred |

`src/Yajima/y_timeLimit.c` (1)

| address | name | class |
| --- | --- | --- |
| 0045e8c0 | `Y_TimeLimit_UpdateMNameEntryTask` | inferred |

`src/_frFont.c` (11)

| address | name | class |
| --- | --- | --- |
| 003affd0 | `frFontListReleaseWhenFadedAlt` | inferred |
| 003b0170 | `frFontListReleaseWhenFaded` | inferred |
| 003b0bb0 | `frFontSetListMode` | file-literal |
| 003b0c70 | `frFontEnableList` | file-literal |
| 003b0ce0 | `frFontSetListSlot` | file-literal |
| 003b0d70 | `frFontSetLinePosition` | file-literal |
| 003b1300 | `frFontDrawList` | inferred |
| 003b18c0 | `frFontUpdateFontManTask` | inferred |
| 003b1a70 | `frFontResetLineSpacing` | inferred |
| 003b1a80 | `frFontSetLineSpacing` | inferred |
| 003b2a10 | `frFontSetTextSlot` | inferred |

`src/datCalendar.c` (16)

| address | name | class |
| --- | --- | --- |
| 0017fc70 | `clndSinyaSeq` | inferred |
| 00180c40 | `clndAsaSeq` | inferred |
| 00180ee0 | `clndGozenSeq` | inferred |
| 00181010 | `clndHiruyasumiSeq` | inferred |
| 00181170 | `clndGogoSeq` | inferred |
| 00181310 | `clndHoukagoSeq` | inferred |
| 00181430 | `clndYoruSeq` | inferred |
| 00181950 | `clndExecSiteibiEvent` | inferred |
| 001832c0 | `clndUpdateDayPartsPosTask` | inferred |
| 00183410 | `clndUpdateDayPartsDrawTask` | inferred |
| 00184f00 | `clndUpdateDayChgDrawTask` | inferred |
| 00185830 | `clndDestroyDayChgDrawTask` | inferred |
| 00186190 | `clndUpdateTimeChgDrawTask` | inferred |
| 00186d50 | `clndUpdateTime25ChgDrawTask` | inferred |
| 00187050 | `clndDestroyTime25ChgDrawTask` | inferred |
| 001871a0 | `clndUpdateConditionHelpDrawTask` | inferred |

`src/frTagTable.c` (2)

| address | name | class |
| --- | --- | --- |
| 003ae870 | `itfMesCmdInsertCurrentMonth` | inferred |
| 003ae8d0 | `itfMesCmdInsertCurrentDay` | inferred |

`src/h_cutin.c` (4)

| address | name | class |
| --- | --- | --- |
| 001107d0 | `H_Maestro_UpdateCutInPlayerTask` | inferred |
| 00111f50 | `H_Maestro_LoadCampFontSprites` | inferred |
| 001167a0 | `H_Maestro_RequestEndPerEfect0` | inferred |
| 00116f20 | `H_Maestro_GetPerEfect1Frame` | inferred |

`src/h_dbprt.c` (4)

| address | name | class |
| --- | --- | --- |
| 00106730 | `H_Chrdsp_Release` | inferred |
| 00106860 | `H_Chrdsp_RequestBust` | inferred |
| 00106e90 | `H_Chrdsp_SetAlpha` | inferred |
| 00106fb0 | `H_Chrdsp_SetPosition` | inferred |

`src/h_permixefc.c` (2)

| address | name | class |
| --- | --- | --- |
| 0018bc80 | `h_permixefcLoadPartyPanelResources` | inferred |
| 0018e4a0 | `h_permixefcLoadAreaPanelResource` | inferred |

`src/itfMesManager.c` (6)

| address | name | class |
| --- | --- | --- |
| 003a30c0 | `itfMesMngRequestMessage` | debug-string |
| 003a8b00 | `itfPnlRegist2` | debug-string |
| 003a8d60 | `itfPnlRelease` | debug-string |
| 003a8dc0 | `itfPnlSetPosition` | debug-string |
| 003a8ea0 | `itfPnlSetPositionOffset` | debug-string |
| 003a8fb0 | `itfPnlSetColor` | debug-string |

`src/mc.c` (2)

| address | name | class |
| --- | --- | --- |
| 0041e830 | `mcUpdateProcTask` | inferred |
| 0041eaf0 | `mcDestroyProcTask` | inferred |

Commits (oldest first):

- `7fa6a6b5f` h_dbprt.c: 4 names (names-batch3: H_Chrdsp slot release, bust request, alpha and position)
- `2a7be9fd4` h_cutin.c: 4 names (names-batch3: H_Maestro cut-in player update task, camp font sprite loader, PerEfect0 end request and PerEfect1 frame)
- `fd22d88a9` g_data.c: 11 names (names-batch3: dat accessors (item slots, equipment pairs, social-link id check, level from exp, rank-weight and stat-range rows, help and item table loader))
- `ddb0c15d9` datPersona.c: 3 names (names-batch3: datPersonaGetArcana, datPersonaGetHeroPersonaById, datClearPartySavedEquipments)
- `5dbb8cdfb` g_data_2.c: 3 names (names-batch3: character id and persona slot bitmaps)
- `b32254537` datCalendar.c: 16 names (names-batch3: calendar time-slot sequences, Siteibi event execution and the calendar draw task callbacks)
- `0097d05be` h_permixefc.c: 2 names (names-batch3: party and area panel resource loaders)
- `554d58e5b` k_fldFrame.c: 3 names (names-batch3: EPL slot start and mover point add/clear)
- `f925c5c49` k_sequence.c: 1 names (names-batch3: K_Seq_CallField, the FIELD row of the admini sequence table)
- `45c5b81d2` k_dungeon.c: 2 names (names-batch3: dungeon pattern placement and search)
- `59dc56c79` k_event.c: 1 names (names-batch3: extra party placement in the hero cell)
- `d23f8f071` br_friend.c: 1 names (names-batch3: brfUpdateFriendEquip, named by its own debug string)
- `c3866edf8` gc_res.c: 3 names (names-batch3: card texture requests)
- `1be439107` btlEffect.c: 1 names (names-batch3: battle panel load packet creator)
- `0d01b4bc5` btlVoice.c: 12 names (names-batch3: boss camera state table roles (gBtlBossCameraStateEntries in btlBoss.c follows, one commit))
- `105aedc31` datCalc.c: 7 names (names-batch3: skill cost, skill list, skill/arcana names, skill-card skill id, unit physical condition)
- `0e5d824af` mdlEffect.c: 1 names (names-batch3: mdlEffectCaptureCrossfadeDisplay)
- `067b0e612` mt_misc.c: 1 names (names-batch3: mtMiscPlayEventAdx)
- `7155ac99b` mt_evtCardEffect.c: 1 names (names-batch3: evtCardEffectUpdateEffTask)
- `dfd8f106e` itfMesManager.c: 6 names (names-batch3: itfMesMngRequestMessage and the itfPnl frame panel functions, named by their own debug strings)
- `f77fcd4de` frTagTable.c: 2 names (names-batch3: message tag handlers for the current month and day)
- `0ddf89408` _frFont.c: 11 names (names-batch3: frFont list and line accessors and the fontMan update task)
- `7e40be2e5` mt_scene.c: 14 names (names-batch3: MT_Scene_CreateRes* resource creators)
- `285eea8f9` fclMisc.c, fclBankManager.c: 10 names (names-batch3: psStatus screen functions and fclBankManagerRequest/fclBankManagerUpdateTask (group G6: fclMisc.c and fclBankManager.c in one commit))
- `57f7ca1f2` fclCombine.c: 1 names (names-batch3: fclCombineRootListStart, named by its own debug string)
- `f22af334d` mc.c: 2 names (names-batch3: mcProc task callbacks)
- `0f89c6e2c` y_lmap.c: 14 names (names-batch3: y_lmap proc, y_boxfill proc and y_LMapMenu proc task callbacks, boxfill and lmap accessors)
- `2bc56fed4` y_misc.c: 7 names (names-batch3: MAP sequence table row, lmap_model_move task callbacks, smap floor/texture loaders)
- `057109c54` y_stparts.c: 3 names (names-batch3: icon position and rotation, timer stop request)
- `75490023f` y_timeLimit.c: 1 names (names-batch3: Y_TimeLimit_UpdateMNameEntryTask)
- `fe65af4c0` name_sources: evidence wording of 19 names-batch3 lines (the admini sequence and boss camera table positions as read from the retail image, the psStatusCalc soft point, the P4 twin said once)
- `b163cc935` proto_conflicts baseline: the keys of datPersonaGetHeroPersonaById, frFontSetListSlot, MT_Scene_CreateResType06 and K_FldFrame_StartEplSlot follow the renames (same sites, same counts; file in sort order)

## Registry

- `config/name_sources.txt`: +148 lines (`tools/rename.py`; 19 lines hand-edited afterwards, commit `name_sources: evidence wording ...`: the table positions
  of the boss camera and sequence rows, the `psStatusCalc` soft point, the P4 twin stated once), 8 lines of other names whose reason spelled a renamed
  placeholder now spell the new name (`gFrFontTextSlots`, `sSmapFloorFilePath`, `gSkillNameTable`, `gDatStatRangeRows`, `gDatArcanaNames`,
  `gYLmapQuitRequest`, `gMcSpritePackFile`, `gFrFontLineSpacing`).
- `config/symbols_recovered.txt`: 22 lines removed (the placeholder registrations of renamed addresses); `config/symbol_addrs.txt` untouched (the splat map keeps its
  `func_` lines).
- `config/proto_conflicts_baseline.txt`: one key renamed in place (`func_001a91b0 | 3` -> `K_FldFrame_StartEplSlot | 3`); `config/retail_view_allowlist.txt`: 11 lines
  whose key or prose spelled a renamed function (`FUN_001749a0`, `FUN_003952d0`, `datGetPhysicalCondition`'s line, `func_001afa20`, `func_0021ab80` x4, ...).
- `config/name_twins_allowlist.txt`: untouched (none of the 148 addresses had a group line; the one of `00358460` stays).

## Gates (this worktree, tip of a work branch)

| gate | result |
| --- | --- |
| full `verify.py --json build/n3_full.json` vs the baseline report | 14049 rows, **0** status / normalized_diff / size / window changes, both summaries equal (10247 MATCH, 3800 NONMATCHING, 2 STUB; first-party 8238 MATCH / 7 NONMATCHING as before), 0 COMPILE_ERROR; 148 rows differ in the function's *name* (the 148 renames), 309 rows differ only in a relocation's symbol *name* (721 relocations, 132 distinct old/new symbol pairs: same offset, type, retail target and symbol index, checked field by field) |
| baseline | `n3_base.json` (this worktree before the first rename) equals `merged537.json` on every row (0 differences), so the reference is reproduced here |
| plausibility `--gate --callcast --unions --unions2 --puns --launder --pragmas --rwslots --argcast` | rc 0, no PLAUSIBILITY line (union findings, union2, pragma scope) |
| `name_audit --gate` (includes `name_dupes --gate`, one name per address) | rc 0: every first-party name has a provenance line, every registered address has one name |
| `reloc_audit --report build/n3_full.json --gate` | rc 0: 0 functions reference a call target that is not the address retail calls |
| `return_audit --gate` | rc 0: 2907 findings (152 hard: 9 first-party, 143 third-party), 0 new, 0 allowlist/baseline problems |
| `defuse_check --gate` | rc 0: conflicts 0, sites 0, allowed 33, stale 0 |
| `ninja protos`, `proto_conflicts --gate --lint` | rc 0 after one fix (below): 230 functions / 314 sites, the same counts as the baseline; protos lint 176 units, 33 with an undeclared call, 119 calls |
| `ninja lint` / `ninja literals` / `ninja data` | rc 0 each: 532 files 0 findings; 3508 functions in 401 units, 5850 distinct literals, 0 unresolved, 0 stale, 0 mismatches; 367 tables 0 problems, dead-static / dead-extern / dead-function 0 |
| `configure.py --force-split && ninja` | loadable image sha1 `9203646d9aa48ff24eb4ba4b328b02df468a9483` OK, `SLUS_216.21` sha1 `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb` OK (both as on `p3fes-complete`) |
| `link_report.py` | 251 candidate units, 9396 functions from C, 3797 from retail bytes, 3 demoted: identical to `build/linked_report.json` of `p3fes-complete` (same addresses and files in `linked_functions`; only the 148 `name` fields and `plan_sha1` differ) |
| `eol_check.py` | 0 files with a wrong line ending |
| `pytest tests` | 1162 passed, 4 skipped, 12 subtests passed (4:19; run on the final tree, after the baseline fix; the first run before it had the one failure above) |

Two things the gates found and this branch fixed (both after the rename commits, each its own commit):

- the first full-gate run failed `proto_conflicts --gate` and `tests/test_proto_conflicts.py::test_the_tree_is_at_or_below_the_baseline`: `tools/rename.py` re-keys
  `config/proto_conflicts_baseline.txt` only for the spellings the code has, and the baseline lines of three addresses were keyed `func_001749a0`,
  `func_003b0ce0`, `func_003b64c0` while the code spelled `FUN_` for them; the renamed functions then looked like new keys and `--update` refused to
  add them. The four keys (those three plus `K_FldFrame_StartEplSlot`, which was re-keyed in place) now sit under the new names in sort order with the same
  counts (5, 1, 1, 3) and the same totals (230 functions, 314 sites). `tools/rename.py` should re-key such lines by address; not changed here.
- `ninja literals` reads `build/verify.json` as the fresh report: after the full verify it has to be copied from the new report (`gate.sh` does).

The first gate run's `verify.py` refused to write a report ("inputs changed during verification: config/name_sources.txt") because the evidence-wording
commit landed while it ran; the whole gate list was rerun from the start on the committed tree, which is the run reported above.


## Orpheus (read-only `git grep` of `origin/main` `ddd2891` in <local checkout>, excluding `parked/p4`)

All 148 names replace placeholders, so what the submodule bump has to follow is the Orpheus files that spell `func_xxxxxxxx` / `FUN_xxxxxxxx` of one of
the 148 addresses (any case; one hit per line, several placeholders on one line are listed together):

- `config/mirror_fixes_late.txt`: lines 177 (func_00180c40 -> clndAsaSeq), 179 (func_00180c40 -> clndAsaSeq)
- `config/port0_views.tsv`: lines 3 (func_001afa20 -> K_FldFrame_AddMovePoint), 27 (FUN_003a30c0 -> itfMesMngRequestMessage), 75 (FUN_003a30c0 -> itfMesMngRequestMessage)
- `config/return_ledger.tsv`: lines 3 (func_00180c40 -> clndAsaSeq)
- `config/uninit_expected.txt`: lines 19 (func_00180c40 -> clndAsaSeq)
- `docs/decomp_followups.md`: lines 572 (func_00180c40 -> clndAsaSeq), 581 (func_00180c40 -> clndAsaSeq), 582 (func_00180c40 -> clndAsaSeq)
- `docs/p3/M2-REPORT.md`: lines 51 (func_001afa20 -> K_FldFrame_AddMovePoint)
- `docs/p3/WINDOWS.md`: lines 150 (func_00180c40 -> clndAsaSeq)
- `docs/p3/bug-classes.md`: lines 135 (func_00180c40 -> clndAsaSeq), 142 (func_00180c40 -> clndAsaSeq), 156 (func_00180c40 -> clndAsaSeq), 158 (func_00180c40 -> clndAsaSeq), 159 (func_00180c40 -> clndAsaSeq), 165 (func_00180c40 -> clndAsaSeq), 211 (func_00180c40 -> clndAsaSeq)
- `docs/p3/override-worklist.md`: lines 185 (func_003b64c0 -> MT_Scene_CreateResType06)
- `tools/mipsdiff/sigs.txt`: lines 170 (func_003b64c0 -> MT_Scene_CreateResType06), 557 (func_00421770 -> Y_Misc_UpdateLmapProcTask)
- `tools/p3/audit_returns.py`: lines 7 (func_00180c40 -> clndAsaSeq), 61 (FUN_00180C40 -> clndAsaSeq)
- `tools/p3/data/override_map.tsv`: lines 10 (func_00170b90 -> datSetEquipPairValue), 15 (func_00170ab0 -> datGetEquipPairValue), 16 (func_00170b20 -> datSetEquipPairId), 19 (func_00106e90 -> H_Chrdsp_SetAlpha), 73 (func_0030bb40 -> datCalcGetSkillName), 128 (func_00187050 -> clndDestroyTime25ChgDrawTask), 253 (func_003b64c0 -> MT_Scene_CreateResType06)


What the hits are: `config/mirror_fixes_late.txt:177,179` are **mirror-fix rules whose source text contains `func_00180c40(`** (the `datCalendar.c`
`clndAsaSeq` body): after the bump the decomp text says `clndAsaSeq(`, so those two rules stop matching; update both columns. `config/port0_views.tsv:3,27,75`
name the function and its prototype text (`src/Yajima/y_stparts.c`, `src/Event/Fcl/fclFacility.c`, `src/Event/mt_evtMessage.c`); the other `config/*` hits
(`return_ledger.tsv`, `uninit_expected.txt`) and `tools/p3/audit_returns.py` key on the function name and follow it; `docs/*` is prose;
`tools/mipsdiff/sigs.txt` and `tools/p3/data/override_map.tsv` carry the P3 name as text or in the `p3name` column. Nothing under `overrides/` or
`src/` outside `parked/p4` spells one of the 148 placeholders. No old *real* name was renamed (only placeholders), so no other spelling is affected.

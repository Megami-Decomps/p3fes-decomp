# Recovery inventory 46: w2-data: the reviewed readability names of the persona / skill / item data units (W2-APPLY-data)

(from `p3fes-complete` `1642927ed7` =; status reference the baseline report, 14,049 rows). Input: <worktree> (w2rev-data: 112 function
renames at HIGH in G01-G05, field and type groups F01-F06, the cross-batch correction X01, 63 comments in C01) and `w2rev-data.tsv` (reasons, patterns), plus one extra row the parent handed
over mid-run (`W2-APPLY-fclshop.tsv` X01 `xlane-rename`, reviewed HIGH by w2rev-fclshop: `FUN_0017c750` -> `datRequestCountEnemyDefeat`). Nothing is merged or published.

| kind | rows | applied |
| --- | ---: | ---: |
| function renames (G01-G05) | 112 | 112 |
| function renames, F06 (`datGetNextExp` family, optional) | 3 | 3 |
| function renames, X01 (w1-core corrections) | 2 | 2 |
| function rename, the parent's extra row (`FUN_0017c750`) | 1 | 1 |
| static inline renames (`datGetEquipmentField_impl`, `datFindFreeCalendarSlot`, `datGetNextExp_impl`) | 3 | 3 |
| parameter / local renames | 65 parameters of 47 functions (G01-G05, the TSV's `params:` column) + 1 local (X01) + the parent's row (`value -> charId`) | all |
| type renames (`DatResource0..3`, `CampDataBridge*` x3, `DatCalendarSlot`, `DatPersonaSkillRow`, `DatPersonaInitBonus`) | 10 | 10 |
| global renames (`gCampDataBridge`, `gDatPersonaSkillRows`) | 2 (+4 optional `gDatResource0..3Table`) | 2 + 4 |
| field renames, retypes (F01-F06, X01 comment) | 33 rows | 33 |
| header comments (C01) | 63 | 61 (2 functions already carry a descriptive comment) |

Of the 118 function renames, 106 are `FUN_`/`func_` placeholders, 7 are module-plus-address names (`dat0016f450`, `dat00171360`, `datPersona00173340`, `dat00177ce0`, `dat00177d10`, `dat0017b4e0`,
`dat0017d790`), 3 are `upstream-map` names that said the opposite of the value (`datGetNextExp`, `datSetNextExp`, `datPersonaGetNextExp`: F06) and 2 are wave-1 `inferred` names that were wrong
(`btlActionAnyTargetCountered`, `btlActionHasKnockdownOrCounter`: X01). Class of every new `config/name_sources.txt` line: `inferred` with the review's evidence condensed to one line
(<worktree> has the texts; the callee placeholders of the review's text are spelled with their final names, other batches' not-yet-applied names are not quoted).

## Commits

| commit | group | content |
| --- | --- | --- |
| `1831f957da` | F01 | `DatEquipment` `rank/attack/accuracy/defense/evasion` (5 members, 18+18+15+15+41 uses), `DatResource0.firstStat/secondStat -> attack/accuracy`, `DatResource1.stat -> defense`, `DatResource2.stat -> evasion`; `DatResource0..3 -> DatWeaponRecord/DatArmorRecord/DatFootwearRecord/DatAccessoryRecord`; the optional table pointers `gDatResource0..3Table -> gDatWeaponRecords/gDatArmorRecords/gDatFootwearRecords/gDatAccessoryRecords` (rename.py, `old` plan) |
| `9a0fd9dc14` | F02 | `campDataBridge.h -> datPsModel.h` (git mv), `CampDataBridgeRoot/Group/Record -> DatPsModelTable/Group/Record`, `gCampDataBridge -> gDatPsModelTable`, the record members (`offsetX/Y/Z`, `startAnimationId`, `scale`, `angle`, `opacity`, `lightRotationIdx`, `ambientColor`, `directionalColor`, `viewWidth`/`viewHeight` as two `s16`), the group's `lightRotationCount/lightRotations`; header comments rewritten |
| `3386adca0a` | F03 | `DatCalendarSlot -> DatRequestSlot {requestId, progress}`, `DatGlobal.calendarSlots -> requestSlots`, `unk_44fc -> shopDelivery`, `DatPc.unk_360 -> equipPresetLevel`, static inline `datFindFreeCalendarSlot -> datFindFreeRequestSlot` |
| `527c84ba52` | F04 | `DatSocialLinkBlock.points -> daysToReverse` (comment: days until the link reverses), `DatSocialLinkGlobalView.dates -> lastMetDay` |
| `2ed7fadaea` | F05 | `DatPersonaSkillRow -> DatPersonaAffinityRow` (`skills -> elements`), `gDatPersonaSkillRows -> gDatPersonaAffinityRows` (reason: packed affinity words), `DatPersonaInitBonus -> DatPersonaLevelUpResult` (`bonusLevel -> levelsGained`, `bonusNaturalStats -> statGains`) |
| `01518b719e` | F06 | `DatPersonaWork.nextExp` / `DatHeroStatus.nextExp -> exp`, `datGetNextExp/datSetNextExp/datPersonaGetNextExp -> datGetExp/datSetExp/datPersonaGetExp`, `datGetNextExp_impl -> datGetExp_impl` |
| `b3af5bbc69` | G01 | g_data.c: 59 function names, `datGetEquipmentField_impl -> datGetItemCount_impl`, parameter renames, one prototype fix in `mt_evtCustomEvent.c` (below) |
| `fcedf5beb9` | G02 | datPersona.c: 13 function names, parameter renames |
| `ce4a50097c` | G03 | g_data_2.c: 33 function names + `datRequestCountEnemyDefeat` (`FUN_0017c750`), parameter renames |
| `af3b7de434` | G04 | datCalc.c: 6 function names, parameter renames |
| `b63617a380` | G05 | datUnit.c: `datUnitIsGenusDefeated` |
| `69c64166fd` | X01 | `btlActionAnyTargetResultHasStumble` (002d5e10), `btlActionHasKnockdownOrStumble` (0028a3e0), local `counter -> stumbles` in `btlTargetCalcActionResults`, the `BtlTargetResult.flags` bit 2 comment, `config/name_reviewed.txt` rows (`right high w2rev-data`) |
| `e363998853` | C01 | 61 header comments, after the renames |
| `8ac47156f3` | docs | docs and tools that spelled a renamed identifier (`tools/enum_sites.py`, `tools/gen_game_ids.py`, `docs/matching-levers.md`, `recovery_playbook.md`, `tu_census.md`, `y_misc_tu_boundary_evidence.md`, `naming.md`, `AGENTS.md`) |
| `dd88ae650f` | ratchet | `config/readability_baseline.json` + `docs/readability.md` lowered with `tools/readability.py --update --write-docs` (7 totals fell) |
| `b8e099453c` | reason | the `name_sources.txt` line of `datRequestCountEnemyDefeat` lacked the `inferred:` prefix of its reason (found after the gate run; `name_audit.py --gate` passes both ways; no code change) |
| (this note) | notes | `docs/notes/recovery-inventory-46.md` |

## Method

- **Functions**: `tools/rename.py` with `--no-unit-check` (this PC does not build), one plan per group (<worktree> from the TSV and the reasons of `w2rev-data.tsv`,
  `reasons_data.py` for the condensed texts); entries with an existing name carry `old` (the seven module-address names, the three `NextExp` names, the two X01 names, the four `gDatResource*Table`
  pointers, `gCampDataBridge`, `gDatPersonaSkillRows`), so the registrations in `symbols_recovered.txt` / `symbol_addrs.txt`, the allowlists and `proto_conflicts_baseline.txt` follow. G01 touched 72 files
  (the local re-declarations in `y_stparts.c`, `y_misc.c`, `fclMisc.c`, `fclShop*.c`, `_h_camp_*.c`, `br_*.c`, `kwln.c`, ... and the config lists), G02 27, G03 28; every prototype moves with its function.
- **Parameters** (`parms.py G`): the TSV's `params:` column, word-bounded inside the function extent (marker to next marker), never a member access; the prototypes spelled with the final function name
  (header and `.c` forward declarations) take the same parameter names; a collision with an existing identifier of the extent aborts that function (none after the member-access exemption).
- **Fields** (F01, F03-F06): the scoped libclang renamer of fields-1/2 (`f1_scan.py` on epyc, `f1_apply.py` here): every `FIELD_DECL` and `MEMBER_REF_EXPR` of the named struct, spelling locations, both arms of
  `NON_MATCHING`; counts: `DatEquipment.unk_08 -> rank` 1 decl + 41 uses, `firstStat` 1 + 18, `secondStat` 1 + 18, `unk_0e` 1 + 15, `unk_10` 1 + 15, `DatResource0.firstStat/secondStat` 3 + 3, `DatResource1.stat` 3, `DatResource2.stat` 3; F03 5 decl + 41 uses; F04 2 + 7; F05 3 + 24; F06 2 + 13. Types and file-local names (`tokren.py`): identifier tokens of `src/` and `include/` (code and
  comments, not strings or markers), plus the reason text of `config/name_sources.txt`.
- **Comments** (`c01.py`): above the `// FUN_xxxxxxxx` marker (after any pragma, before the marker), ` // ` in the row text separates the sentences of one block, wrapped at 120 columns in the file's line ending;
  every code-like identifier of the 63 texts was checked against the tree (one unknown word: `gDatChunkDest*` is a family prefix of four real names).
- **Verification**: every group tip was verified on epyc (`~/p3decomp/w2d`, the CI container, nice 19) with the full `tools/verify.py` and compared by address with the baseline report: F01, F02, F06 and X01b (the X01 tip after the `mt_evtCustomEvent.c` fix, difference 7)
  `14049 14049 differences: []`, 0 `COMPILE_ERROR`; the first run of the X01 tip had 42 COMPILE_ERROR rows (`mt_evtCustomEvent.c`, difference 7); F03-F05 are covered by the F06 run, G01-G05 by the X01b run, and the final run is the gate run below.

## Function renames

| addr | old name | new name | group |
| --- | --- | --- | --- |
| 0016c7e0 | `datGetNextExp` | `datGetExp` | F06 |
| 0016d230 | `datSetNextExp` | `datSetExp` | F06 |
| 00173330 | `datPersonaGetNextExp` | `datPersonaGetExp` | F06 |
| 0016ba00 | `FUN_0016ba00` | `datPsModelGetScale` | G01 |
| 0016ba80 | `FUN_0016ba80` | `datPsModelGetOffsetX` | G01 |
| 0016bb00 | `FUN_0016bb00` | `datPsModelGetOffsetY` | G01 |
| 0016bb80 | `FUN_0016bb80` | `datPsModelGetOffsetZ` | G01 |
| 0016bc00 | `FUN_0016bc00` | `datPsModelGetStartAnimation` | G01 |
| 0016bc80 | `FUN_0016bc80` | `datPsModelGetAmbientColor` | G01 |
| 0016bdb0 | `FUN_0016bdb0` | `datPsModelGetDirectionalColor` | G01 |
| 0016bee0 | `FUN_0016bee0` | `datPsModelGetLightRotation` | G01 |
| 0016bf80 | `FUN_0016bf80` | `datPsModelGetRecord` | G01 |
| 0016c010 | `FUN_0016c010` | `datPsModelLoadTable` | G01 |
| 0016c2f0 | `FUN_0016c2f0` | `datParseItemTblFile` | G01 |
| 0016c670 | `func_0016c670` | `datGetMaxSp` | G01 |
| 0016ca90 | `FUN_0016ca90` | `datAddFatigueCounter` | G01 |
| 0016cc00 | `func_0016cc00` | `datGetBaseMaxHp` | G01 |
| 0016ccb0 | `func_0016ccb0` | `datGetBaseMaxSp` | G01 |
| 0016dbc0 | `func_0016dbc0` | `datFindHeroPersonaForSocialLink` | G01 |
| 0016deb0 | `func_0016deb0` | `datFindSocialLinkByArcana` | G01 |
| 0016df30 | `func_0016df30` | `datGetSocialLinkArcana` | G01 |
| 0016e2b0 | `func_0016e2b0` | `datAddSocialLinkExp` | G01 |
| 0016e410 | `func_0016e410` | `datSetSocialLinkLevel` | G01 |
| 0016f320 | `func_0016f320` | `datInitDefaultOptions` | G01 |
| 0016f450 | `dat0016f450` | `datClearAuxData` | G01 |
| 0016f490 | `func_0016f490` | `datCountEquipments` | G01 |
| 0016f720 | `func_0016f720` | `datGetEquipmentType` | G01 |
| 0016f810 | `func_0016f810` | `datGetEquipmentRank` | G01 |
| 0016f9f0 | `func_0016f9f0` | `datGetEquipmentAttack` | G01 |
| 0016fae0 | `func_0016fae0` | `datGetEquipmentAccuracy` | G01 |
| 0016fbd0 | `func_0016fbd0` | `datGetEquipmentDefense` | G01 |
| 0016fcc0 | `func_0016fcc0` | `datGetEquipmentEvasion` | G01 |
| 0016fea0 | `func_0016fea0` | `datSetEquipmentId` | G01 |
| 0016ff90 | `func_0016ff90` | `datSetEquipmentType` | G01 |
| 00170080 | `func_00170080` | `datSetEquipmentRank` | G01 |
| 00170170 | `func_00170170` | `datSetEquipmentEffect` | G01 |
| 00170260 | `func_00170260` | `datSetEquipmentAttack` | G01 |
| 00170350 | `func_00170350` | `datSetEquipmentAccuracy` | G01 |
| 00170440 | `func_00170440` | `datSetEquipmentDefense` | G01 |
| 00170530 | `func_00170530` | `datSetEquipmentEvasion` | G01 |
| 00170620 | `func_00170620` | `datGetItemSlotPtr` | G01 |
| 00170760 | `func_00170760` | `datGetItemCount` | G01 |
| 00170860 | `func_00170860` | `datSetItemCount` | G01 |
| 00170c00 | `func_00170c00` | `datAddItemCount` | G01 |
| 00170d60 | `func_00170d60` | `datGetWeaponRecord` | G01 |
| 00170da0 | `func_00170da0` | `datGetArmorRecord` | G01 |
| 00170df0 | `func_00170df0` | `datGetFootwearRecord` | G01 |
| 00170e40 | `func_00170e40` | `datGetAccessoryRecord` | G01 |
| 00170e90 | `func_00170e90` | `datGetSkillCardRecord` | G01 |
| 00170ed0 | `func_00170ed0` | `datGetItemRecord` | G01 |
| 00171060 | `func_00171060` | `datGetItemIndexInCategory` | G01 |
| 00171110 | `func_00171110` | `datGetItemName` | G01 |
| 00171250 | `func_00171250` | `datGetItemCategory` | G01 |
| 00171360 | `dat00171360` | `datIsKeyItemId` | G01 |
| 00171390 | `func_00171390` | `datAddKeyItem` | G01 |
| 00171550 | `func_00171550` | `datRollRank` | G01 |
| 00171960 | `FUN_00171960` | `datSubtractSocialLinkDaysToReverse` | G01 |
| 00171ac0 | `FUN_00171ac0` | `datGetSocialLinkDaysToReverse` | G01 |
| 00171b50 | `func_00171b50` | `datResetSocialLinkDaysToReverse` | G01 |
| 00171c40 | `FUN_00171c40` | `datSetSocialLinkReversedFlag` | G01 |
| 001729a0 | `FUN_001729a0` | `datHasPendingComuEvent` | G01 |
| 00172f70 | `FUN_00172f70` | `datFindDueDayEvent` | G01 |
| 00173340 | `datPersona00173340` | `datPersonaGetExpForNextLevel` | G02 |
| 001733b0 | `FUN_001733b0` | `datPersonaGetAffinity` | G02 |
| 00173460 | `FUN_00173460` | `datPersonaGetAffinityByPcId` | G02 |
| 00173660 | `FUN_00173660` | `datPersonaGetStatWithEquipment` | G02 |
| 00174b40 | `FUN_00174b40` | `datPersonaRemoveHeroPersonaById` | G02 |
| 00174c10 | `FUN_00174c10` | `datPersonaRemoveHeroPersona` | G02 |
| 00174e20 | `FUN_00174e20` | `datPersonaAddHeroPersona` | G02 |
| 00174fb0 | `FUN_00174fb0` | `datPersonaAddHeroPersonaCopy` | G02 |
| 00175ce0 | `func_00175ce0` | `datPersonaRollLevelUps` | G02 |
| 00176100 | `func_00176100` | `datPersonaApplyLevelUps` | G02 |
| 00176da0 | `FUN_00176da0` | `datPersonaInitSkills` | G02 |
| 001773d0 | `func_001773d0` | `datPersonaClearHeroName` | G02 |
| 001778b0 | `func_001778b0` | `datPersonaGetBattleName` | G02 |
| 00177ce0 | `dat00177ce0` | `datSetEquipPresetLevel` | G03 |
| 00177d10 | `dat00177d10` | `datGetEquipPresetLevel` | G03 |
| 00177d40 | `func_00177d40` | `datAllocHeroEquipmentBag` | G03 |
| 00177db0 | `FUN_00177db0` | `datBuildSaveImage` | G03 |
| 00179030 | `FUN_00179030` | `datApplySaveImage` | G03 |
| 001791d0 | `FUN_001791d0` | `datVerifySaveImage` | G03 |
| 00179360 | `FUN_00179360` | `datApplySaveChunk` | G03 |
| 0017adf0 | `func_0017adf0` | `datClearSocialLinkDates` | G03 |
| 0017b100 | `FUN_0017b100` | `datGetBagItemName` | G03 |
| 0017b220 | `FUN_0017b220` | `datClearCharIdBit` | G03 |
| 0017b2e0 | `FUN_0017b2e0` | `datSetAffinityKnown` | G03 |
| 0017b3d0 | `FUN_0017b3d0` | `datIsAffinityKnown` | G03 |
| 0017b4e0 | `dat0017b4e0` | `datIsSkillUsableInCamp` | G03 |
| 0017b500 | `FUN_0017b500` | `datGetPcSkillCostType` | G03 |
| 0017b5b0 | `FUN_0017b5b0` | `datGetPcSkillCost` | G03 |
| 0017b660 | `FUN_0017b660` | `datGetPcSkillUsability` | G03 |
| 0017b860 | `FUN_0017b860` | `datApplyPcSkill` | G03 |
| 0017bb40 | `FUN_0017bb40` | `datGetSkillKind` | G03 |
| 0017bbb0 | `FUN_0017bbb0` | `datGetSkillTargetKind` | G03 |
| 0017bc20 | `FUN_0017bc20` | `datCanPcSkillTakeEffect` | G03 |
| 0017c190 | `func_0017c190` | `datClearShopDelivery` | G03 |
| 0017c1c0 | `FUN_0017c1c0` | `datSetShopDelivery` | G03 |
| 0017c220 | `FUN_0017c220` | `datGetShopDelivery` | G03 |
| 0017c280 | `func_0017c280` | `datClearRequestSlots` | G03 |
| 0017c590 | `FUN_0017c590` | `datRemoveRequest` | G03 |
| 0017c610 | `FUN_0017c610` | `datFindRequestSlot` | G03 |
| 0017c670 | `FUN_0017c670` | `datGetRequestSlotValue` | G03 |
| 0017c700 | `FUN_0017c700` | `datCountRequests` | G03 |
| 0017c960 | `FUN_0017c960` | `datSetCompendiumPersona` | G03 |
| 0017cf00 | `FUN_0017cf00` | `datGetCompendiumCompletionPercent` | G03 |
| 0017d2e0 | `FUN_0017d2e0` | `datGetSkillIconIndex` | G03 |
| 0017d3c0 | `func_0017d3c0` | `datInitShopStockHistory` | G03 |
| 0017d790 | `dat0017d790` | `datGetPersonaArrivalMessage` | G03 |
| 00300700 | `func_00300700` | `datCalcUnitHasItem` | G04 |
| 00300750 | `FUN_00300750` | `datCalcPcHasEquipmentEffect` | G04 |
| 00300af0 | `FUN_00300af0` | `datCalcIsSkillUsableInCamp` | G04 |
| 003068d0 | `FUN_003068d0` | `datCalcWouldSkillHaveEffect` | G04 |
| 00306d90 | `func_00306d90` | `datCalcUnpackAffinity` | G04 |
| 0030b210 | `FUN_0030b210` | `datCalcRollStumbleOnMiss` | G04 |
| 002ff790 | `func_002ff790` | `datUnitIsGenusDefeated` | G05 |
| 002d5e10 | `btlActionAnyTargetCountered` | `btlActionAnyTargetResultHasStumble` | X01 |
| 0028a3e0 | `btlActionHasKnockdownOrCounter` | `btlActionHasKnockdownOrStumble` | X01 |
| 0017c750 | `FUN_0017c750` | `datRequestCountEnemyDefeat` | G03 (project's extra row) |

(`datPsModel*` row order is the file order; `datGetItemCount_impl` = the former `datGetEquipmentField_impl`, `datFindFreeRequestSlot` = the former `datFindFreeCalendarSlot`, `datGetExp_impl` = the former `datGetNextExp_impl`.)

## Struct fields, types and globals

| struct | old -> new | rows |
| --- | --- | ---: |
| `DatEquipment` | `unk_08 -> rank`, `firstStat -> attack`, `secondStat -> accuracy`, `unk_0e -> defense`, `unk_10 -> evasion` | 5 |
| `DatResource0/1/2` (now `DatWeaponRecord/DatArmorRecord/DatFootwearRecord`) | `firstStat -> attack`, `secondStat -> accuracy`; `stat -> defense`; `stat -> evasion` | 4 |
| `DatPsModelRecord` | `axis0..2 -> offsetX/Y/Z`, `axis3 -> startAnimationId`, `value -> scale`, `reserved0c -> angle`, `reserved10 -> opacity`, `helpIndex -> lightRotationIdx`, `color0/1 -> ambientColor/directionalColor`, `reserved1c (u32) -> viewWidth + viewHeight (two s16)` | 10 |
| `DatPsModelGroup` | `auxiliaryCount/auxiliaryData -> lightRotationCount/lightRotations` | 1 |
| `DatPc` / `DatGlobal` | `unk_360 -> equipPresetLevel`, `unk_44fc -> shopDelivery`, `calendarSlots -> requestSlots` | 3 |
| `DatRequestSlot` (was `DatCalendarSlot`) | `value -> requestId`, `counter -> progress` | 2 |
| `DatSocialLinkBlock` / `DatSocialLinkGlobalView` | `points -> daysToReverse`, `dates -> lastMetDay` | 2 |
| `DatPersonaAffinityRow` / `DatPersonaLevelUpResult` | `skills -> elements`; `bonusLevel -> levelsGained`, `bonusNaturalStats -> statGains` | 3 |
| `DatPersonaWork` / `DatHeroStatus` | `nextExp -> exp` | 2 |
| `BtlTargetResult.flags` | comment: bit 2 (value 4) = the attacker stumbles after missing this target (`datCalcRollStumbleOnMiss`), camera state ATTACK_SLIP | 1 |

## Differences from the review (and why)

1. **F01 optional rename applied**: the four table pointers `gDatResource0..3Table` became `gDatWeaponRecords .. gDatAccessoryRecords` with the type renames (the row says "optional"): a `DatWeaponRecord*` stored in `gDatResource0Table`
   read as two unrelated spellings. `docs/naming.md` follows. The static inlines `datGetResource0..4_impl` keep their names (the review's note).
2. **F06 applied** (it stayed clean: the two members have 2 declarations and 13 uses in five files, the three functions are renamed by `rename.py` with `old` entries like any existing name (docs/naming.md "Giving placeholders names"); the
   three `upstream-map` lines became `inferred` lines whose reason says "named the opposite of the value"). `datSetExp`'s parameter is `exp`.
3. **The parent's extra row** `FUN_0017c750 -> datRequestCountEnemyDefeat` (param `value -> charId`) is in the G03 commit; its reason quotes `FUN_00403920` (the callee the shop batch renames) by its current spelling.
   The medium rows of that X01 group (`datRequestAdd/Remove/Find/GetAt/GetCount`, `DatCalendarSlot` field names) were not applied; the G03 names of the request accessors (`datRemoveRequest`, `datFindRequestSlot`,
   `datGetRequestSlotValue`, `datCountRequests`, `datClearRequestSlots`) are the list's rows.
4. **`datGetPersonaArrivalMessage`** (0017d790): applied as listed; its registered reason quotes the wrapped function by its current spelling `fclCombineMisc003d74b0` (w2-fclcomb's
   `fclCombineGetArrivalMessage` is not applied yet): that batch's rename will re-spell the reason when it lands (rename.py rewrites reasons of other lines that spell a renamed name).
5. **Reasons** are the review's texts condensed to 100-530 characters: process words ("raised from medium", "RECONCILED with w1rev-cmd", "kept at high as proposed", "Param name: ...") dropped, placeholders spelled
   with their final names, the 0017c750 text rewritten around the parameter charId.
6. **C01: two comments not added** because the function already has a descriptive comment right above it that says the same: `003083f0` (`datCalcGetSkillCost`: "The HP or SP a skill costs the unit ...") and
   `00177db0` (`datBuildSaveImage`: "Builds the save image in a fresh 0x20000 byte buffer ..."). **Ten comment texts changed** after checking them against the code (the other 51 held):
   `0016c010` (the table global is `gDatPsModelTable`), `00171110` (the column parameter is `rank`), `00171390` (the assert is `id < 0x1408`: 5000..5127), `00171f50` (the label "pending" for bank 0x920 is the reviewer's
   medium-confidence reading, w2rev-data pattern 2: the text says what the code does), `0017b860` (the callee `FUN_00306610` is not named in this list: the review's `datCalcApplySkillOutsideBattle` does not exist in
   the tree), `0017bc20` (ids 0x19f / 0x1a9 test the SOURCE member's physical condition, SICK gives 0, else 8: "compare the physical conditions" was loose), `00170860` (the pair is found or created, its id is only
   cleared for a zero count), `00300870` / `003009a0` (the body counts the worn weapon, armor and boots: three items, not four) and `002ff890` (enemy skills only set the counter flag; they are not copied).
   The same "three items" correction is in the registered reason of `datCalcPcHasEquipmentEffect`. `c01_override.py` has the texts.
7. **`mt_evtCustomEvent.c`**: it re-declared `int FUN_0016dbc0;` (an unprototyped form); renaming joined it with the header's prototype `datFindHeroPersonaForSocialLink(s16, u32*)` and the unit stopped compiling
   (`identifier redeclared`, 42 rows COMPILE_ERROR on the first G01 run). The local declaration is deleted (the header already declares it) and `EvtCustomMessageTaskWork.row` is `u32` (it receives the persona id
   through that `u32*` parameter; the member was `s32`, and `&work->row` (`s32*`) is an illegal implicit pointer conversion in this compiler). All 42 functions of the unit are MATCH again. This is the "rename joins two spellings" hazard of `tools/rename.py`'s docs; the full
   verify found it, the `--no-unit-check` renames could not.
8. **`DatPersonaLevelUpResult` comments**: the type is "what a persona's stored experience would give it" (the roll `datPersonaRollLevelUps`, applied by `datPersonaApplyLevelUps`), not a "result buffer filled by func_00175ce0".
9. **`gDatPersonaAffinityRows`**: the line's reason now says "packed affinity words, not skill ids" (F05 note); the table pointer is 0 in the ELF (filled at runtime), the reviewer could not read its words.
10. **Name smells left alone** (the review's note): `datGetEquipmentIdx` (slot of the worn item of a type) vs `datGetEquipmentId` (item id); `Footwear` (record names) vs `BOOTS_*` (ids).

## Not applied

Nothing else was skipped: every HIGH row of the list is applied. Not in the list (medium/low in the review): the script command mnemonics (`datScrCmd_ADD_PARTY_ID` / `REMOVE_PARTY_ID` stay `func_0016ea80` / `func_0016ecd0`),
the social link rank / event / pending / broken flag-bank accessors (`FUN_00171f50`, `FUN_00172200`, banks 0x920 / 0x940), day events, the stock capacity tier (`func_001755c0`),
and `DatPersonaTableEntry.accidentRate -> heartItemChance` / `unk_0d -> arrivalLine` (w2-fclcomb's list).

## Gates (epyc-vps, `~/p3decomp/w2d`, tip `dd88ae650f`; 05:50-06:12 EST)

| gate | result |
| --- | --- |
| full `verify.py` vs the baseline report | `14049 14049 differences: []`; MATCH 8238, NONMATCHING 7, 0 `COMPILE_ERROR` |
| `reloc_audit.py --gate` | rc 0: "0 functions reference at least one call target that is not the address retail calls" |
| `name_audit.py --gate` (truth gate) | rc 0: "no finding beyond the baseline (82 on the debt list)" (also run on this PC with the P4 checkout: same, the P4 checks included) |
| `name_dupes.py --gate` | rc 0: "every registered address has one name" |
| `return_audit.py --gate` | rc 0: "2907 finding(s): 152 hard (9 first-party, 143 third-party), 0 new, 0 allowlist/baseline problem(s)" |
| `defuse_check.py --gate` | rc 0: "conflicts: 0 \| sites: 0 \| allowed: 33 \| stale: 0" |
| `ninja protos lint literals data reloc defuse` | rc 0; "decomp_lint: 548 files, 0 findings"; protos lint "176 units, 32 with an undeclared call, 117 call(s)" |
| `proto_conflicts.py --gate --lint` | rc 0 |
| `ninja readability` | rc 0: "readability gate: no count above the baseline" (the ratchet baseline was lowered first: commit `dd88ae650f`; one per-unit warning, `src/Battle/btlEffect.c magic_key 33 > baseline 32`: naming `func_00171110` made its three `datGetItemName(.., 0)` call sites in that unit a counted magic key; the totals did not rise, the unit warning is not a gate failure, and the literal is the name column (rank) 0) |
| `eol_check.py 1642927ed7` | "111 changed file(s); 0 with a wrong line ending" |
| plausibility, all flags (`--callcast --unions --unions2 --puns --launder --pragmas --rwslots --argcast`) | rc 0, every gate line 0 |
| pytest | rc 0: "1256 passed, 4 skipped, 12 subtests passed" |
| `link_report.py` | "251 candidate units: 251 eligible ... 9396 from C, 3797 from retail's bytes (3 of them matched functions demoted by the link checks)": unchanged vs |
| `configure.py --force-split` + `ninja` | rc 0: "loadable image sha1: 9203646d9aa48ff24eb4ba4b328b02df468a9483  OK", "SLUS_216.21 sha1: 3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb  OK" |
| `progress.py --check-dir progress` | "game code 99.79% (8,238 of 8,245 functions, 3,525,924 of 3,533,252 bytes), whole executable 74.80%, 8,241 essential functions linked from C" (the same figures as) |

`config/name_truth_baseline.txt` is unchanged (82 findings before and after: no renamed name was on the list, none of the new names creates a finding). The `b8e099453c` commit (one `name_sources.txt` line) came after the gate run;
`name_audit.py --gate` was re-run on it (rc 0).

## Orpheus references

`git grep` in Orpheus `origin/main` (`339c476`), excluding `parked/p4` and the decomp submodule, for the 31 old identifiers, nine old member spellings and the placeholder spellings of every renamed address
(<worktree>):

- **old names**: 8 hits in 2 files: `tools/p3/data/twinmap.tsv` (lines 108, 121, 152, 230, 231: `dat0016f450`, `datGetNextExp`, `datPersona00173340`, `datPersonaGetNextExp`, `datSetNextExp`) and
  `tools/p3/oracle/fields.json` (4560, 4872, 4875: `DatCalendarSlot`).
- **old member spellings** (member access): 6 hits: `nextExp` in `config/p3_literals.tsv:1030`, `docs/p3/INPUT-SCRIPTS.md:101`, `docs/p3/M3-REPORT.md:261`, `docs/p3/ORACLE.md:261`, `src/platform/pad/input_script.c:76`;
  `calendarSlots` in `docs/p3/bug-classes.md:663`.
- **placeholder spellings** of the renamed addresses: 27 hits in 10 files: `UPSTREAM.md:16`, `config/port0_views.tsv` (18-20, 56-60, 101: `FUN_0017c590`, `0017c700`, `0017c960`, `func_0016e2b0`, `0016f490`, `0016f720`, `0016fea0`,
  `00170760`, `00170e90`), `config/port_symbols_manual.txt:80` (`fun_0017c750`), `docs/decomp_followups.md` (578, 595), `docs/p3/M3-REPORT.md:277`, `docs/p3/SAVE-IMPORT.md` (23, 34, 168), `docs/p3/bug-classes.md` (81, 192, 663, 671),
  `src/platform/pad/input_script.c` (53, 1965: `func_00170760`), `tools/p3/data/override_map.tsv` (12, 14, 18), `tools/p3/saveimport.py:19`.
  These are Orpheus-side spellings of the decomp's names at the time (the port keys by address through `config/port0_views.tsv` / `override_map.tsv`): they keep working until Orpheus re-pins the decomp submodule; the
  `src/platform/pad/input_script.c` `nextExp` use (76) is Orpheus's own struct member, not a decomp field.

## Cross-batch notes

- **w2-fclshop** (next): `FUN_00403920` is not renamed here; the reasons of `datRequestCountEnemyDefeat` and the `DatRequestSlot.progress` comment name it by its current spelling; `rename.py` rewrites the reason when that
  batch renames it. `FclShopDelivery` (the 0x1c-byte type `DatGlobal.shopDelivery` copies) is theirs.
- **w2-fclcomb**: `datGetPersonaArrivalMessage` wraps `fclCombineMisc003d74b0`; `DatPersonaTableEntry.accidentRate` / `unk_0d` and the datPersonaTypes.h comments of those two members stay theirs (this batch only
  rewrote the comments of `DatPersonaLevelUpResult`; the `unk_0d` comment still says "Index into the fusion result table (fclCombineMisc003d74b0)").
- **shared headers that will merge later**: `g_data.h`, `datPersona.h`, `datPersonaTypes.h`, `datEquipment.h`, `datSocialLink.h`, `datCalc.h`, `datPsModel.h` (new name), `mt_evtCustomEvent.h`, `fclMiscTypes.h`, `fclShopTypes.h`,
  `config/name_sources.txt`, `config/symbols_recovered.txt`, `config/symbol_addrs.txt`, `config/proto_conflicts_baseline.txt`, `config/readability_baseline.json` (re-run `readability.py --update --write-docs` after the merge).

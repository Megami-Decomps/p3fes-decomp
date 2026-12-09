# Recovery inventory 55: w4-kfld: the reviewed readability-wave-4 names, fields, data and header comments for the Kosaka field units (k shadow, k sceneDraw, k fldFrame, k fldrc, k field, k dungeon, k event, k unit, k enemy, k fldFilter, k fldCamera, k encount, k fldFBN), plus the gFldEnemyTableBuffer type fix

(from `p3fes-complete` `8dc2c59aae` =; status reference the baseline report; merged with a work branch and `p3fes-complete`, see "The merges"). Input: <worktree>
(w4rev-kfld's final answer on the batch's proposals: 6 data rows D01, 19 field rows F01-F08, 158 function names G01-G14, 118 comments C01) with `w4rev-kfld.tsv` (reasons, pattern notes) and
`W4REV-kfld-BUG.md` (the `gFldEnemyTableBuffer` write-up). One commit per group. Nothing is merged to `p3fes-complete` or published. the gates ran on epyc
(`~/p3decomp/w4k`, podman image `localhost/p3decomp-ci`).

| kind | rows in the list | applied |
| --- | ---: | ---: |
| data names (D01) | 6 | **6** (1 global renamed, 5 turned into file-local statics with the retail address in the comment) |
| field rows (F01-F08: 18 member renames in 11 structs, the `FldDrawCmd` retype, two struct merges) | 19 | **19** |
| function renames (G01-G14) | 158 | **158** (3 of them with another prefix than the list, see "Differences") |
| header comments (C01) | 118 | **117** (`K_FldEvent_PlaceExtraPartyInHeroCell` already carries a descriptive comment) |
| extra: `gFldEnemyTableBuffer` real type (`FldEnemyTable`, 0x240) | 1 | **1** (no assert: it changes MATCH code) |
| enums / flags proposals of the review | - | not applied, by instruction |

Class of the 158 new `config/name_sources.txt` lines: `inferred` with the review's reason (the batch's own reading plus a second kind of evidence: trace, retail string, table or enum, cross-unit use; placeholders in a reason are
spelled with their final names, other batches' placeholders as `0xADDR`). 12 of the 158 replaced an existing spelling: `K_Scene_001a0250`, `K_Fldrc_001b0a20`, `K_FldDungeon_FUN_001c03f0`, `K_Encount_001d7300`,
`K_Encount_001d75f0`, `K_Encount_001d77d0`, `K_Encount_001d78c0` (address-spelled names), `K_FldDungeon_GetEncounterResult` (wrong: the value is the floor effect), `K_FldEvent_001cd650` / `001cd670`
(address-spelled) and the two `K_FldFilter_*FieldCameraControlerTask` names (wrong prefix).


## Commits

| commit | what |
| --- | --- |
| `c5cbeee561` | w4-kos G01: k_command.c: 36 script command names (K_Cmd_*; the report-message pair in one commit) + parameter names |
| `f12a5e4f10` | w4-kos G02: k_support.c: 11 names (K_Support_*: field icon, party panel, area name, animation ids) + parameter names |
| `fa317536ee` | k_*: data names D01 (gFldWeaponTimings; sDungeonHeroGridX/Z, sFieldScriptPhase, sFldEventGameOverTimer, sFldFilterAlpha) |
| `f4d22f4851` | w4-kos G03: k_clump.c: 7 names (K_Clump_*) + parameter names (AddAtomicCategory's enabled -> fogDisabled, matching the KClumpMaterialNode field row, not hasSpecialData) |
| `9efe894ef6` | k_field/k_dungeon: field names F01 (FldRootWork entryId, fadeInHold, transitionEntryId; FieldSequenceData.entryId) |
| `25fd7fde68` | w4-kos G04: k_data.c: 4 names (K_Data_*) + parameter names |
| `f2ea75ea54` | k_dungeon/k_sequence: field names F02 (FldDungeon entryId, floorEffect; DungeonSeq.entryId) |
| `10504a6d40` | k_fldrc: field name F03 (FldrcRes.shadowCollision) |
| `99137db073` | k_shadow/k_spipe: field names F04 (FldShadowRenderTex paused, projectionWork in both declarations) |
| `050a67ab0e` | k_unit.h: field name F05 (FldUnit.aiLevel) |
| `ffabbd4192` | k_encount.h: field names F06 (EncounterAreaData enemyCount, objectCount) |
| `5b425adc0b` | k_field/k_event/k_data: field names F07 (FldDrawCmd.text, Field.areaPanelTask, FldPackRecord month/day/timeOfDay) |
| `2d9c75ff76` | mt_scene.h: field name F08 (MtScene.envCmrRequest) |
| `1b111585b4` | k_fldFilter/k_fldCamera/k_fldrc: field merges F08 (FldFilterWork = FldrcFilterWork; FldFilterCameraWork = FldCamera) |
| `b7f6a00836` | k_shadow: 4 function names (K_FldShadow_SetRenderTexPaused / GetRenderTexMode / SetRenderTexMode / GetRingRadius) |
| `62e001a0ff` | k_sceneDraw: 20 function names (K_SceneDraw_*, K_Scene_Set*/Get*/Is*, K_Scene_DestroyTextureList) |
| `389df87557` | k_fldFrame: 26 function names (K_FldFrame_* epl / move-point / trans-wall helpers, FldFrame_* callbacks) |
| `fbf06395fc` | k_fldStick: K_FldStick_GetHeading |
| `fbcbd789a7` | k_fldrc: 27 function names (FldRc_* resource-set helpers, K_Fldrc_* filter / env / draw) |
| `a2305d6d65` | k_field: 8 function names (K_Field_CreateRootTask, K_Field_RequestShutdown, K_Field_RequestTransition, K_FldDungeon_RotatePattern, ...) |
| `0d282dafe9` | k_dungeon: 17 function names (K_FldDungeon_*, K_Cmd_CHANGE_FIELD / CALL_EVENT / CALL_LINK_EVENT / CHANGE_DUNGEON_FLOOR / CHANGE_DUNGEON_FLOOR_AT_ENTRY) |
| `cb5e0b29f8` | k_event: 13 function names (K_FldEvent_Find*, WillEnemyEngage, AreOrdersAllowed, FillBtlStartInfo, Set*Locked, SetDrawCmdText, ClearFieldGlobals) + const char* text parameter |
| `18329400de` | k_unit: 22 function names (K_FldUnit_*, K_FldObject_*, K_FldDungeon_PlaceTeleportPad) |
| `3c31ba337d` | k_enemy: K_FldEnemy_InstallTable |
| `55a105a112` | k_fldFilter: 4 function names (K_FldFilter_SetAlpha; K_FldCamera_FindNearestPathPoint / UpdateFieldCameraControlerTask / DestroyFieldCameraControlerTask: the camera controller's callbacks, 3 outlier lines in name_truth_baseline.txt until a boundary batch moves them to k_fldCamera.c) |
| `163043ce63` | k_fldCamera: 8 function names (K_FldCamera_*, K_Encount_PickEnemyEncounter / GetFloorEnemyCount / GetFloorObjectCount) |
| `4f5aaedae6` | w4-kos G05: k_vpad.c: 6 names (K_VPad_*, AfPack*: the after-effect trail pack tail stays in k_vpad.c for the boundary batch) + parameter names; effAfterGetBlendedColor / effAfterClearGeometry deferred (name_truth outliers) |
| `4fdabb4fe3` | k_encount: 5 function names (K_Encount_PickWeightedObjectEntry, GetCombatantUnit / GetCombatantFldUnit, UpdateBattleTask, DestroyBattleTask) |
| `d89410567c` | w4-kos G06: k_spipe.c: FldShadow_ProjectOntoWorld + parameter names (shadowCamera, shadowRaster) |
| `a27b325767` | w4-kos G07: mt_scene.c: 11 names (MT_Scene_*: resource create/destroy/transform/move) + parameter names |
| `55fad57f76` | w4-kos G08: mt_sceneFunc.c: 24 names (MT_Scene_BeginRes*, ChangeResMotion, QueueResMotion, UpdateRes, EvalEasing, UpdateShake, ...) + parameter names |
| `a837aba5d5` | w4-kos G10: scrScriptProcess.c / scrTraceCode.c: scrSetUserData, scrComuStartSocialLink + parameter names (scrGetUnkF0 -> scrGetUserData is the last commit of the batch) |
| `50614a7b10` | k_shadow / k_fldFBN: K_FldShadow_SetRingRadius, K_FldFBN_PlaceNpcModels (after the merge of w4-evt's F02: they use FieldRuntimeResourceNode fields) |
| `579f0fe601` | w4-kos D01: data names gKClumpBlendList (008668f0), gMtSceneEaseCurves (006a2af0) |
| `5f40cf2d49` | w4-kos F01: struct fields and flag names (KClumpMaterialNode fogDisabled/transWall, KClumpFreeState nodeCount/fogDisabledCount, KCmdValueList ids, ResrcType07 fov/isActive, RESRC_FLAG_MOTION_QUEUED, RESRC_FLAG_DIRTY comment) |
| `36e5a4169f` | k_*: header comments C01 (117 functions, as accepted by the review; 1 already documented) |
| `9161859290` | k_enemy.h: gFldEnemyTableBuffer is a FldEnemyTable (6 YUnitRadius + 8 FldEventWeaponTiming = 0x240), symbol size 0x240 |
| `4690d4a296` | docs, tools, config: placeholder and old spellings of the renamed addresses respelled |
| `3d5fa189de` | k_fldrc.h: line endings back to CRLF (the F03 comment edit had turned the file to LF) |
| `c60381db27` | w4-kos C01/D02: 116 header comments above the // FUN_ markers (3 corrected in the list; D02 texts for K_Cmd_COPY_ARAGAKI_EQUIPMENT_TO_STOCK, K_Cmd_HAS_SAVED_EQUIPMENT, K_Cmd_GET_FIELD_SCRIPT_PHASE) |
| `2936c84f7b` | w4-kos docs: respell the placeholder and old spellings of the renamed addresses in docs/*.md (not batch notes) and in the reasons of other name_sources lines |
| `5425627b37` | w4-kos: readability baseline lowered (fn_placeholder 3,478 -> 3,397, fn_addr_named 342 -> 329, fn_ph_refs 14,256 -> 13,930, fn_nocomment 1,512 -> 1,425, data_addr_named 80 -> 79, data_placeholder 376 -> 375, data_ph_refs 749 -> 747, field_unk_touched 522 -> 521, prov_upstream_unreviewed 1,230 -> 1,218) |
| `36ba64bd2f` | k_fldFilter: the three camera-controller callbacks take the FldCamera_ prefix (no K_), no name_truth outlier lines |
| `6d211ef484` | w4-kos: readability baseline lowered on the merged tree (fn_placeholder 3,125 -> 3,044, fn_addr_named 342 -> 329, fn_ph_refs 12,534 -> 12,208, fn_nocomment 1,303 -> 1,217, data_addr_named 80 -> 79, data_placeholder 368 -> 367, data_ph_refs 741 -> 739, field_unk_touched 522 -> 521) |
| `a0bc51d5d6` | Progress snapshots and README figures at: game code 99.79% (8,238 of 8,245 functions), whole executable 74.80% |
| `1818a8ce43` | k_*: readability baseline lowered (12 totals fell) |
| `f11754a4b8` | w4-kos: batch notes (docs/notes/recovery-inventory-54.md) |
| `45d018e21a` | w4-kos: scrGetUnkF0 -> scrGetUserData (the last commit of the batch: about 200 call sites in btlAIScript.c, btlTarget.c, k_command.c, y_misc.c; scr.h comment of ScrData.userData; docs) |
| `8610c06986` | w4-kfld: batch notes (docs/notes/recovery-inventory-55.md) |
| `19a15ed10f` | k_*: readability baseline lowered again after the w4-kos merge (12 totals fell) |
| `dcaab42d8c` | Progress snapshots and README figures at: game code 99.79% (8,238 of 8,245 functions), whole executable 74.80% |
| `9e920d06c5` | Merge a work branch up to its F01/F02 (evtedit) commit 0c1f296997: the FieldRuntimeResourceNode renames K_FldFBN_PlaceNpcModels needs |
| `b3fb847faa` | Merge 931136fed5 (batch updates before) |
| `d062086e3c` | Merge a work branch (931136fed5: its D01 / F / A / C01 groups and notes) |
| `8079bf802b` | Merge p3fes-complete (b3fb847faa: w4-evt landed, before) into a work branch |
| `586b49e41e` | Merge p3fes-complete (a0bc51d5d6) |
| `62623a16e6` | Merge p3fes-complete (a0bc51d5d6: published) into a work branch |
| `0ec16b6792` | Merge 45d018e21a (batch updates before) |
| `8a1f0e59b1` | Merge p3fes-complete 0ec16b6792 (w4-kos, before) |
| `43046e7c60` | Merge p3fes-complete (dcaab42d8c) |

The first merge of a work branch (`9e920d06c5`, its F01/F02 commit `0c1f296997`) came after G13; `50614a7b10` (G14) and the rest of the table use its renames. The `w4-evt` commits themselves are that batch's and arrive
through the merges (not listed).

## Method

- **Functions**: `tools/rename.py` with `--no-unit-check` (this PC does not build; the units are verified on epyc), one plan per group (<worktree> from the TSV; the reason is the review's, cleaned of process
  words, placeholders spelled with their final names), entries with an existing name carry `old` so the registry lines, the allowlists and `proto_conflicts_baseline.txt` follow. The rename is repo-wide (definition,
  every declaration, every call site, comments, the reasons of other `name_sources` lines). After every group: `rename.py`'s own `name_audit --gate` / `name_dupes --gate` / `defuse_check --gate`, the static/inline check, and
  `tools/verify.py` of every unit that includes a touched file, compared with `merged558.json` by address (`ep.sh v`: status, normalized_diff, object_size, window and relocation offsets/types/targets): `differences: []` for every group.
- **Fields**: the scoped libclang renamer of fields-2 (<worktree> / `f1_apply.py`: struct-owned members only, spelling locations, line endings untouched), scanned on epyc (libclang 18 in
  `~/p3decomp/pylibs`), applied here; the headers' comments were written by hand. The struct tag matters (`DungeonSeq`, the tag of the typedef `SeqDungeon`: a first run under the typedef name found nothing and was redone).
- **Data**: `gFldWeaponTimings` through `rename.py` (global: declared once in `k_event.h`, as `name_dupes` demands); the other five are file-local statics (`static T sName; // <retail address>`, the form of docs/naming.md; statics have no
  `name_sources` line); `sFldFilterAlpha` also drops its `gp0xffff95d8` registry line.
- **Comments** (<worktree>, adapted from the w4-evt batch's): above the `// FUN_` marker (below pragma lines), `/* */` wrapped at 118 columns, placeholders / old names / renamed fields respelled with the final
  names (`unk_08` -> `entryId`, `unk_184` -> `aiLevel`); a function that already has a descriptive comment is skipped.
- Verification host: `~/p3decomp/w4k` (a copy of the w4-evt checkout, reset to the branch tip with `ep.sh reset`; uncommitted changes synced with `ep.sh sync`).

## What was applied

### D01: data (6)

| address | was | now | where | evidence |
| --- | --- | --- | --- | --- |
| 007ce294 | `DAT_007ce294` | `gFldWeaponTimings` | declared once in `k_event.h` as `FldEventWeaponTiming*` (k_event.c, k_unit.c, k_enemy.c users) | the eight 0x18-byte swing timings behind the six `YUnitRadius` rows of ENEMY.BIN; k_event.c indexes it with the held weapon type; k_unit.c / k_enemy.c declared it `YUnitRadius*` (wrong view, now a cast at the two stores) |
| 007ce250 / 007ce254 | `DAT_007ce250` / `DAT_007ce254` | `sDungeonHeroGridX` / `sDungeonHeroGridZ` | static in k_dungeon.c | the hero's collision controller grid, stored every update in K_FldDungeon_UpdateCellVisibility, read back as the centre of the visible-cell loop; no other unit |
| 007ce24c | `DAT_007ce24c` | `sFieldScriptPhase` | static in k_field.c | states 3 / 5 / 8 / 11 / 15 of K_Field_UpdateRootTask write 0 / 3 / 1 / 2 / 1, K_Field_GetScriptPhase returns it (script command 215); the phase values are not named (the review's enum names are medium) |
| 007ce27c | `D_007CE27C` | `sFldEventGameOverTimer` | static in k_event.c | cleared when the battle was lost (FLG_HERO_DIED), counted to 90 with Y_TimeLimit_Stop each tick before the died-in-Tartarus script |
| 007cc2c8 | `gp0xffff95d8` (macro `FLDFILTER_ALPHA`) | `sFldFilterAlpha` | static in k_fldFilter.c (`// 007cc2c8 / GP -0x6A28`), registry line dropped | K_FldFilter_SetAlpha stores it, K_FldFilter_Main scales the corner colours by it / 255 unless it is 255; no other unit |

The statics stay MATCH (the unit's own .bss/.sbss symbol instead of the registered address: verify identical, 735 functions of the including units).

### F01-F08: struct fields

| group | struct | offset | old | new | decl / use | note |
| --- | --- | --- | --- | --- | ---: | --- |
| F01 | `FldRootWork` | 0x14 | `archiveId` | `entryId` | 1 / 4 | arrival entry marker (K_FldUnit_CreatePcUnits matches it against the RESRC_TYPE_14 markers); params `K_FldUnit_CreatePcUnits(charId)` -> `entryId`, `K_Field_CreateRootTask` param 4 -> `entryId` in all four declarations, `K_Field_RequestTransition` params -> `majorId, minorId, entryId` |
| F01 | `FldRootWork` | 0x04 | `unk_04` | `fadeInHold` | 1 / 3 | param of `K_Field_SetFadeInHold` `enabled` -> `hold` |
| F01 | `FldRootWork` | 0x50 | `transitionParam` | `transitionEntryId` | 1 / 1 | 0x52 / 0x54 stay `unk_` (medium) |
| F01 | `FieldSequenceData` | 0x04 | `unk_04` | `entryId` | 1 / 2 | k_dungeon.c's local struct only (see follow-ups) |
| F02 | `FldDungeon` | 0x08 | `unk_08` | `entryId` | 1 / 4 | param of `K_FldDungeon_CreateTask` `unk08Value` -> `entryId` |
| F02 | `DungeonSeq` (`SeqDungeon`) | 0x04 | `unk_04` | `entryId` | 1 / 3 | k_sequence.h / k_sequence.c / k_dungeon.c |
| F02 | `FldDungeon` | 0x28 | `encounterResult` | `floorEffect` | 1 / 4 | also the local in `K_FldDungeon_GetExpMultiplier` |
| F03 | `FldrcRes` | 0x10 | `unk_10` | `shadowCollision` | 1 / 28 | the world `K_Clump_GeometryHasMatUsrData(.., 'per3ShadowCollis')` routes there; the "ground snapping" claim in K_Fldrc_DrawOpaque's comment is gone |
| F04 | `FldShadowRenderTex` | 0x04 | `unk_04` | `paused` | 2 / 2 | both declarations (k_shadow.c, k_spipe.c) |
| F04 | `FldShadowRenderTex` | 0x48 | `unk_48` | `projectionWork` | 2 / 5 | both declarations; retyped `void*` -> `struct FldShadowProjectionWork*` (verify unchanged) |
| F05 | `FldUnit` | 0x184 | `unk_184` | `aiLevel` | 1 / 16 | k_unit.c, k_event.c, k_encount.c, k_support.c, y_stparts.c |
| F06 | `EncounterAreaData` | 0x03 / 0x04 | `unk_03` / `unk_04` | `enemyCount` / `objectCount` | 2 / 4 | |
| F07 | `FldDrawCmd` | 0x00 | `u8 unk_00..unk_03` | `const char* text` | - | retype; `K_FldEvent_UpdateDrawCmdTask` loses its `*(char**)` cast; verify unchanged |
| F07 | `Field` | 0x2c | `footstepOwner` | `areaPanelTask` | 1 / 45 | the area-panel draw task (`h_permixefcCreateAreaPanelDrawProcTask`) |
| F07 | `FldPackRecord` | 0x00 / 0x02 / 0x04 | `majorId` / `minorId` / `day` | `month` / `day` / `timeOfDay` | 3 / 10 | one pass of the scoped renamer (`day` -> `timeOfDay` and `minorId` -> `day` in the same scan); `func_001b83f0`'s three `fallback*` locals follow; `0xffff` = empty record kept in the comment |
| F08 | `MtScene` | 0x10 | `cmrCdvd` | `envCmrRequest` | 1 / 10 | the wrong comment replaced: the field holds the ENV request, then is reused for the CMR request |
| F08 | `FldFilterWork` / local `FldrcFilterWork` | 0x00..0x14 | `unk_08` / `unk_0c` / `unk_10` | `filterType` / `alpha` / `duration` | - | merged: the header's `FldFilterWork` has the layout of k_fldrc.c's local copy (which is gone); verify 918 functions identical |
| F08 | `FldFilterCameraWork` x2 / `FldCamera` | - | - | - | - | merged: the two local copies (k_fldFilter.c, k_fldCamera.c) are replaced by `FldCamera`; its `deadZonePath[9]` is `cameraPoints[9]` now (the controller callbacks' name for the nine sampled curve points; see Differences) |

### G01-G14: function names

158 names in 14 groups (appendix). The 12 replaced address-spelled / wrong names are listed in the head. Notes of the list that were handled:

- `001ba5f0` `K_Field_CreateRootTask`: all 14 spellings (`FUN_` x3, `func_` x11 in 7 files) in one commit. `k_sequence.c` declared it twice with different types (`FUN_001ba5f0`: `u32` return, `s16` params 5 / 6; `func_001ba5f0`: `KwlnTask*`,
  `u16` params 5 / 6): two spellings of one name in one unit cannot survive a rename, so there is one declaration now (`KwlnTask*` return, `s16 param5, s16 altMinorId` as `K_Seq_CallField` passes them) and `K_Seq_CallField` stores the
  result with `K_Field_Get->rootTask = task` instead of the `u32*` alias; `k_field.c`'s definition and `k_dungeon.c`'s declaration take the same `s16` types (byte-identical: k_sequence.c, k_field.c, k_dungeon.c, datCalendar.c and every
  other unit of the group verified). The parameters that are plain stores got names (`altMinorId`, `minRooms`, `maxRooms`, `teleportChance`); `config/proto_conflicts_baseline.txt` `K_Field_CreateRootTask | 2` -> `| 1`
  (datCalendar.c's variadic declaration is the remaining site); `name_twins_allowlist.txt` loses the line.
- `001c0070` `K_FldDungeon_GetExpMultiplier`: `FUN_001c0070` x2 (btlEfficacy.c extern + call) and `func_001c0070` in one commit; the local `timeScale` of `btlTargetAddEnemyRewards` -> `expMultiplier`, the local `encounterResult` of
  `K_FldDungeon_GetExpMultiplier` -> `floorEffect`.
- Script commands `001c2010 .. 001c23b0`: `K_Cmd_CHANGE_FIELD`, `K_Cmd_CALL_EVENT`, `K_Cmd_CALL_LINK_EVENT`, `K_Cmd_CHANGE_DUNGEON_FLOOR`, `K_Cmd_CHANGE_DUNGEON_FLOOR_AT_ENTRY` (role names, not mnemonics from a community list).
  The two `k_command.c` wrappers (`K_Cmd_001c2580`, `K_Cmd_001c3790`) belong to the k_command.c owner: not renamed.
- `001a11d0` `K_Scene_IsCameraResFixed` and `001a1540` `K_SceneDraw_ShowDebugText` (duplicates of the w4-evt lists) are applied here.
- `K_FldShadow_SetRingRadius` (0019c320) and `K_FldFBN_PlaceNpcModels` (001e3940) came after the merge of w4-evt's F02 (their call site in k_fldFBN.c sits on the `FieldRuntimeResourceNode` lines F02 renames).
- Optional retype `K_FldEvent_SetDrawCmdText(KwlnTask*, const char* text)` done (callers pass `NULL`; verify unchanged).

### C01: comments (117 of 118)

Added above the `// FUN_` marker of 117 functions in the 11 units (text as accepted or corrected by the review, respelled with the final names; 34 of them sit above a measured / lever note that is not a description).
`K_FldEvent_PlaceExtraPartyInHeroCell` (001c8120) already carries a descriptive comment: skipped.

### Extra: `gFldEnemyTableBuffer` (W4REV-kfld-BUG.md)

`typedef struct FldEnemyTable { YUnitRadius radius[6]; FldEventWeaponTiming weapon[8]; }` in `k_enemy.h`, size check 0x240; `extern FldEnemyTable gFldEnemyTableBuffer; // 00871ec0` replaces k_unit.c's `extern YUnitRadius gFldEnemyTableBuffer[8];`
(8 x 0x40 = 0x200: wrong); `config/symbols_recovered.txt` `size:0x240`; the `name_sources` note ("eight 0x40-byte YUnitRadius rows") rewritten (6 rows of 0x40, then 8 rows of 0x18); the declarations of `gFldWeaponTimings` in k_unit.c / k_enemy.c
are the typed one of `k_event.h` (see D01). `K_FldUnit_LoadEnemyTable` and `K_FldEnemy_InstallTable` now `gUnitRadiusTable = gFldEnemyTableBuffer.radius; memcpy(&gFldEnemyTableBuffer, ...)`: byte-identical.
Tried and rejected: `gFldWeaponTimings = gFldEnemyTableBuffer.weapon;` (the "real" form) changes both functions (normalized_diff 0 -> 2: the compiler forms the address from the symbol instead of adding 0x180 to the
pointer it just loaded), so the store keeps `(FldEventWeaponTiming*)&gUnitRadiusTable[6]`. No `K_ASSERT(fileSize <= sizeof(gFldEnemyTableBuffer))`: it adds code to two MATCH functions (the instruction said not to add it if it changes bytes).

## Differences from the list, skips, follow-ups

1. **`FldCamera_` instead of `K_FldCamera_` for three names.** `001d5140`, `001d5220` and `001d59e0` sit in k_fldFilter.c but are the camera controller's callbacks; the list names them `K_FldCamera_FindNearestPathPoint` /
   `UpdateFieldCameraControlerTask` / `DestroyFieldCameraControlerTask` and says the unit boundary is open. With the `K_` prefix they claim the retail unit `k_fldCamera.c` while they live in k_fldFilter.c: three
   `name_truth` outlier lines, which raises the readability ratchet (`unit_findings` 11 -> 14, area Kosaka/Field 1 -> 4) and fails `ninja readability`. The G11 commit (`55a105a112`) applied the list's names with the 3 baseline lines;
   `36ba64bd2f` replaced them by `FldCamera_*` (no `K_`: the name claims no unit, as `FldFrame_*` in k_fldFrame.c) and dropped the baseline lines. A boundary batch that moves the three to k_fldCamera.c can add the `K_` back.
2. **`FldCamera.deadZonePath` -> `cameraPoints`** (F08 merge): the merged `FldCamera` needs one name for the nine points; the controller callbacks (20 uses) and the accepted comment of `FldCamera_FindNearestPathPoint` say `cameraPoints`, the header's
   `deadZonePath` had one use and described them as a dead-zone path although they are sampled from the camera curve.
3. **`K_Field_CreateRootTask` prototypes folded in k_sequence.c** (the review said not to fold the prototypes): not possible in one unit, see above; the other units' declarations are unchanged.
4. **Parameter names**: only the ones the list's notes name (F01 / F02 rows, `K_FldEvent_SetDrawCmdText`) plus the plain-store parameters of `K_Field_CreateRootTask`. The proposals' `params_locals` column (79 rows) was not part of the reviewed list: not applied.
5. **Optional retypes not done**: `K_FldFrame_GetMovePoint` returning `FldFrameMovePoint*` (the type is local to k_fldFrame.c; the header would need it).
6. **Not applied by instruction (medium / low)**: `K_Cmd_ChangeFieldResetSceneKey`, `K_Encount_GetFloorEnemyMinCount`, `K_Field_GetSetupId`, `K_FldFrame_AddPushPoint`, `K_FldUnit_AreEcFadesDone`, `K_FldUnit_ArePcFadesDone`,
   `K_FldUnit_SetEnemyPopHalted`, `K_Scene_IsDarkHourField`, `K_Scene_IsHeroAloneField`; the enums / flags proposals (`FldEnemyKind`, `FldDungeonFloorEffect`, `FldEventType`, ...: the enums batch applies them; the FldDungeon.floorEffect comment
   names the values in words).
7. **Follow-ups for the owners of the other views of the 28-byte field payload**: `CalendarFieldSequenceData.unk_04` (datCalendar.c) and `ComuFieldSeqReq.unk_04` (comuTimerSequence.h) are `entryId` too (the review: rename with their owners; `unk_06` stays).
   `K_Fldrc_ApplyEnv`'s `archiveEntry` parameter receives `MtScene.altMinorId`, not an archive entry (fldrc owner). The three camera-controller callbacks belong in k_fldCamera.c (boundary).
8. **Merge conflicts were name-only** (both batches renamed different tokens of the same lines), see "The merges".

## The merges

a work branch was merged twice: at its F01/F02 commit `0c1f296997` (the `FieldRuntimeResourceNode` renames `K_FldFBN_PlaceNpcModels` needs; 6 conflicts: `config/name_sources.txt` (both tails kept), `k_field.h` / `k_sequence.c` comments
(`evtPMFileReaderCreateTask` + `K_Field_CreateRootTask`), `k_field.c` (`evtMainGetKeyfreeStartPos`, `entryId`, `K_FldCamera_ApplySceneCameraResource`), `mt_evtMisc.c` (`sourceResource` + `K_Scene_GetNpc*LightColor/Mat`), `k_vpad.c` (`shadowType` /
`shadowRadius` + `K_FldShadow_GetRenderTexMode` / `GetRingRadius`)) and at its tip `931136fed5` (3 conflicts: `name_sources.txt`, `docs/matching-levers.md`, `include/Kosaka/Field/k_sceneDraw.h`: w4-evt's prototypes with this batch's names).
Then `p3fes-complete` `a0bc51d5d6` (, `progress/metrics.json` only), then `0ec16b6792` (: the w4-kos batch, 19 conflicts, all name-only: both batches renamed different tokens of the same lines; resolved token-wise, ours where this batch changed the token and theirs
otherwise, by <worktree> for 14 files and 2 of the 3 `name_sources.txt` hunks; by hand: `config/name_sources.txt` tail (both kept), `proto_conflicts_baseline.txt` (`AfPackCreate` / `AfPackUpdate` from w4-kos, no `func_001ba5f0` / `func_001eda00` /
`func_001edbe0` line), the readability baseline and `docs/readability.md` (theirs, then lowered again), `k_data.c`: `func_001b83f0`'s three locals take w4-kos's names `lastMonth` / `lastDay` / `lastTime` with this batch's `FldPackRecord`
fields) and finally `dcaab42d8c` (`progress/metrics.json` only). After each merge a scan of the 158 addresses' placeholder spellings (and of the other batch's renamed addresses) in src/include/config/docs found one leftover
(`func_0019c320` in a w4-kos comment of k_command.c, fixed), and the full verify was status-identical (`merged558` / `merged560`). The final gates ran against the baseline report.


## Gates (epyc, `~/p3decomp/w4k`, tip `19a15ed10f`, status reference the baseline report; <worktree>; the final merge of `dcaab42d8c` adds only `progress/metrics.json`)

Quoted from the run (clock times are epyc UTC; 10:53:46 - 11:18:40). Earlier full runs at `4690d4a296` (against `merged558.json`) and at `1818a8ce43` (against `merged559.json`, before the w4-kos merge; all green) had the same verify result and found two things that are fixed in the tip: `eol_check`
("include/Kosaka/Field/k_fldrc.h: CRLF file gains LF lines": a `sed -i` on the F03 comment had turned the CRLF header to LF; `3d5fa189de` restores it) and `ninja readability` (the three outlier lines, difference 1 above).

| gate | result |
| --- | --- |
| full `tools/verify.py` vs the baseline report | `first-party functions scanned: 8245`, `MATCH 8238 (99.9%)`, `NONMATCHING 7`, `COMPILE_ERROR=0`; `compare vs merged560: 14049 14049 status differences: 0 [] \| normalized_diff/object_size/window differences: 0 []` |
| `reloc_audit --gate` | rc=0, "0 functions reference at least one call target that is not the address retail calls" |
| `name_audit --gate` (truth gate) | rc=0, "name truth gate: no finding beyond the baseline (16 on the debt list)" (the Persona 4 checkout is not mounted: p4-body / p4-weak skipped, as in the other epyc runs; `name_truth.py --gate` the same) |
| `name_dupes --gate` | rc=0, "every registered address has one name" |
| `return_audit --gate` | rc=0, "2907 finding(s): 152 hard (9 first-party, 143 third-party), 0 new, 0 allowlist/baseline problem(s)" |
| `defuse_check --gate` | rc=0, "conflicts: 0 \| sites: 0 \| allowed: 33 \| stale: 0" |
| `ninja protos lint literals data reloc defuse` | rc=0 (`decomp_lint: 560 files, 0 findings`) |
| `proto_conflicts --gate --lint` | rc=0 (the `K_Field_CreateRootTask` baseline line is 1 now: the first run said "stale baseline line (2), 1 site(s) left" and the baseline was lowered by hand) |
| `eol_check 8dc2c59aae` | "80 changed file(s); 0 with a wrong line ending" |
| `plausibility_audit --gate --callcast --unions --unions2 --puns --launder --pragmas --rwslots --argcast` | rc=0, every findings |
| `ninja readability` / `readability.py --gate` | rc=0, "no count above the baseline" (the area warnings of btlAction.c / btlEffect.c / fclCombineEffect.c exist without this batch); the baseline was lowered with `--update --write-docs` (12 totals fell; `1818a8ce43`, again `19a15ed10f` after the w4-kos merge) |
| `pytest -q tests` | 1261 passed, 4 skipped, 12 subtests passed in 387.79s |
| `gen_game_ids.py --check` | rc=0 on this PC (the epyc container has no ISO: rc=1 there, "FileNotFoundError ... Persona 3 FES (USA).iso") |
| `configure.py --force-split` + `ninja` | rc=0, `loadable image sha1: 9203646d9aa48ff24eb4ba4b328b02df468a9483  OK`, `SLUS_216.21 sha1: 3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb  OK`, `check config/checksum.sha1` ran |
| `link_report` vs a fresh base build of `0ec16b6792` (the merge) | scalar fields equal (`linked_function_count 9396 9396`, `asm_fallback_function_count 3797`, `demoted_function_count 3`, `linked_tu_count 206`, `plan_sha1`, `image_sha1` same) |
| `progress.py --check-dir progress` | "game code 99.79% (8,238 of 8,245 functions, 3,525,924 of 3,533,252 bytes), whole executable 74.80%" (unchanged) |

Readability counts ( baseline -> now): `fn_placeholder` 3,044 -> 2,898, `fn_ph_refs` 12,208 -> 11,825, `fn_nocomment` 1,217 -> 1,100, `fn_addr_named` 329 -> 320, `field_unk_touched` 521 -> 507,
`field_unk_untouched` 1,513 -> 1,504, `data_placeholder` 367 -> 360, `data_ph_refs` 739 -> 703, `param_ph_def` 64 -> 56, `param_ph_proto` 392 -> 378, `prov_upstream_unreviewed` 1,218 -> 1,209, `magic_key` 1,681 -> 1,680
(against the baseline the same batch measured 3,125 -> 2,979 for `fn_placeholder` and 1,303 -> 1,186 for `fn_nocomment`).


## Orpheus references (`git grep` in Orpheus `origin/main` `8c43b2a`, excluding `parked/p4` and the decomp submodule: <worktree>, `orpheus_grep.py`)

- the old names (12 address-spelled / wrong function names, the 7 data spellings, the 3 local-struct names): **4 hits in 2 files**: `tools/p3/data/twinmap.tsv:986,1132,5124` (`K_FldDungeon_FUN_001c03f0`, `K_FldEvent_001cd670`,
  `K_FldFilter_DestroyFieldCameraControlerTask`: address-keyed twin rows, the decomp names changed) and `tools/p3/oracle/rngpass1.py:54` (`K_Encount_001d7300`, `K_Encount_001d78c0`).
- the field spellings (`archiveId`, `footstepOwner`, `encounterResult`, `cmrCdvd`, `transitionParam`, `deadZonePath`, ... as `->x` / `.x`; the generic `unk_xx` and `day` / `majorId` / `minorId` not searched): **1 hit**: `config/mirror_fixes_late.txt:103` (`deadZonePath`).
- the `func_` / `FUN_` spellings of the 158 renamed addresses: **24 hits in 14 files** (the script's count; the ledger's second line is one more) (`UPSTREAM.md` x2 `func_001ba5f0`; `config/bounds_ledger.tsv:28,43` (`func_001bcac0`, `func_001d43e0`); `config/mirror_fixes_late.txt` `func_001aca40` / `func_001ace90` / `func_001ad120`; `config/port0_views.tsv`
  `func_001b0020`; `docs/p3/INPUT-SCRIPTS.md` `func_001ba8d0` / `func_001c6080` / `func_001d38d0`; `docs/p3/M2-REPORT.md`, `M3-REPORT.md`, `bug-classes.md` (`FUN_001c2010`, `func_001ba5f0`, `func_001c0920`, `func_001b02c0`);
  `tools/p3/matrix-routes.tsv`, `tools/p3/oracle/rngpass1.py` (`func_001bcac0`, `func_001bd450`, `func_001d2610`), `tools/p3/routes/README.md` and four `.route` files): placeholder names of the decomp as Orpheus pinned it; they follow when
  the submodule pin moves to this branch's merge. `config/bounds_ledger.tsv` keys its rows by function name and address (`K_FldUnit_LoadEnemyTable@001d4290`, `func_001d43e0`): the second row's name is `K_FldEnemy_InstallTable@001d43e0` now,
  the global in the row's kind (`memcpy:gFldEnemyTableBuffer`) is unchanged.

### Orpheus: `gFldEnemyTableBuffer` is a real 0x40-byte overrun in any compiler-placed build

`field/table/ENEMY.BIN` / `ENEMY_AEGIS.BIN` are 0x240 bytes; the object was typed `YUnitRadius[8]` (0x200). Both readers (`K_FldUnit_LoadEnemyTable` at boot, `K_FldEnemy_InstallTable` for every field load) copy `cdvd->fileSize` bytes into it, so a build
whose layout is chosen by the compiler / linker writes 0x40 bytes past the object at every load and reads the knife / bow / gun swing timings (`gFldWeaponTimings[5..7]`, bytes 0x1f8..0x23f) out of bounds. The retail address map is not hurt
(nothing is addressed between 0x8720c0 and `sFilterGrid` at 0x872240; the retail `.bss` there is file-backed zeros), and Orpheus' own measurement (`docs/p3/bug-classes.md`, enemytbl1: absolute-address symbols from `gen_port.py tables`, 0x380 bytes of room,
0x872100..0x872240 still zero after all three copies) shows it benign on Linux, win32 and win64: no port fix. The decomp now says the truth: `FldEnemyTable` (`k_enemy.h`, 0x240, size check), `symbol size:0x240`, the weapon rows typed. What
is *not* done here: a bound on the copy (`K_ASSERT(fileSize <= sizeof(gFldEnemyTableBuffer))` adds code to two MATCH functions); a port that places the object by the compiler needs it (or the typed object plus a size check at the call), and
`config/bounds_ledger.tsv`'s two `COPY` rows can quote `max=0x240` against the 0x240 room once the pin reaches this branch.

## Appendix: the 158 renames

### G01: src/Kosaka/Field/k_shadow.c (5 names)

| address | was | now |
| --- | --- | --- |
| 0019c2f0 | `func_0019c2f0` | `K_FldShadow_SetRenderTexPaused` |
| 0019c300 | `func_0019c300` | `K_FldShadow_GetRenderTexMode` |
| 0019c310 | `func_0019c310` | `K_FldShadow_SetRenderTexMode` |
| 0019c320 | `func_0019c320` | `K_FldShadow_SetRingRadius` |
| 0019c490 | `func_0019c490` | `K_FldShadow_GetRingRadius` |

### G02: src/Kosaka/Field/k_sceneDraw.c (20 names)

| address | was | now |
| --- | --- | --- |
| 0019db10 | `func_0019db10` | `K_SceneDraw_DrawTransFldObjects` |
| 0019de80 | `func_0019de80` | `K_SceneDraw_DrawTransFldObjPreChar` |
| 0019f8f0 | `func_0019f8f0` | `K_Scene_SetFieldColorScale` |
| 0019fdd0 | `func_0019fdd0` | `K_Scene_SetFilterIndex` |
| 0019fe20 | `func_0019fe20` | `K_Scene_SetFilterType` |
| 0019fe70 | `func_0019fe70` | `K_Scene_SetFilterDuration` |
| 0019ff10 | `func_0019ff10` | `K_Scene_SetDefaultFieldLight` |
| 001a0250 | `K_Scene_001a0250` | `K_Scene_IsRandomDungeonFloor` |
| 001a02c0 | `func_001a02c0` | `K_Scene_IsBossFloor` |
| 001a0700 | `func_001a0700` | `K_Scene_GetResAmbLightColor` |
| 001a08e0 | `func_001a08e0` | `K_Scene_GetResDirLightMat` |
| 001a0a50 | `func_001a0a50` | `K_Scene_GetCharDirLightMat` |
| 001a0d00 | `func_001a0d00` | `K_Scene_GetNpcAmbLightColor` |
| 001a0d40 | `func_001a0d40` | `K_Scene_GetNpcDirLightColor` |
| 001a0d80 | `func_001a0d80` | `K_Scene_GetNpcDirLightMat` |
| 001a1150 | `func_001a1150` | `K_Scene_GetCameraResMatrix` |
| 001a1190 | `func_001a1190` | `K_Scene_GetCameraResFov` |
| 001a11d0 | `func_001a11d0` | `K_Scene_IsCameraResFixed` |
| 001a14c0 | `func_001a14c0` | `K_Scene_DestroyTextureList` |
| 001a1540 | `func_001a1540` | `K_SceneDraw_ShowDebugText` |

### G03: src/Kosaka/Field/k_fldFrame.c (26 names)

| address | was | now |
| --- | --- | --- |
| 001a8b10 | `func_001a8b10` | `K_FldFrame_DrawSortedTransNodes` |
| 001a8fe0 | `func_001a8fe0` | `K_FldFrame_DestroyEplTask` |
| 001a9080 | `func_001a9080` | `K_FldFrame_CreateEplTask` |
| 001a9180 | `func_001a9180` | `K_FldFrame_IsEplLoaded` |
| 001a92d0 | `func_001a92d0` | `K_FldFrame_SetEplSlotPosition` |
| 001a9330 | `func_001a9330` | `K_FldFrame_SetEplSlotMatrix` |
| 001a93d0 | `func_001a93d0` | `K_FldFrame_GetEplSlotFrame` |
| 001a9760 | `func_001a9760` | `K_FldFrame_QueueEplSound` |
| 001a9850 | `func_001a9850` | `K_FldFrame_StartFieldBgm` |
| 001aa1b0 | `func_001aa1b0` | `K_FldFrame_StartFieldAmbience` |
| 001aaac0 | `func_001aaac0` | `K_FldFrame_SetDeathSeRunning` |
| 001abd20 | `func_001abd20` | `FldFrame_ResolveSphereMove` |
| 001aca40 | `func_001aca40` | `FldFrame_RaycastHitCallback` |
| 001acb20 | `func_001acb20` | `FldFrame_RaycastAtomicCallback` |
| 001ace90 | `func_001ace90` | `FldFrame_TransWallClumpTriangleCallback` |
| 001acfc0 | `func_001acfc0` | `FldFrame_TransWallAtomicCallback` |
| 001ad050 | `func_001ad050` | `K_FldFrame_FindTransWallsInClump` |
| 001ad120 | `func_001ad120` | `FldFrame_TransWallAtomicTriangleCallback` |
| 001ad220 | `func_001ad220` | `K_FldFrame_FindTransWallsInAtomic` |
| 001ae0d0 | `func_001ae0d0` | `K_FldFrame_SnapToGround` |
| 001ae480 | `func_001ae480` | `K_FldFrame_PopMovePoint` |
| 001aff70 | `func_001aff70` | `K_FldFrame_AddWaitPoint` |
| 001b0020 | `func_001b0020` | `K_FldFrame_AddTurnPoint` |
| 001b01b0 | `func_001b01b0` | `K_FldFrame_GetMovePoint` |
| 001b01d0 | `func_001b01d0` | `K_FldFrame_SetMovePoint` |
| 001b0230 | `func_001b0230` | `K_FldFrame_SetMovePointCount` |

### G04: src/Kosaka/Field/k_fldStick.c (1 names)

| address | was | now |
| --- | --- | --- |
| 001b02c0 | `func_001b02c0` | `K_FldStick_GetHeading` |

### G05: src/Kosaka/Field/k_fldrc.c (27 names)

| address | was | now |
| --- | --- | --- |
| 001b07d0 | `func_001b07d0` | `K_Fldrc_ArePacksLoaded` |
| 001b0a20 | `K_Fldrc_001b0a20` | `K_Fldrc_QueueFieldResources` |
| 001b2b30 | `FUN_001b2b30` | `FldRc_IsPayloadLoaded` |
| 001b2b90 | `FUN_001b2b90` | `FldRc_QueuePackChunks` |
| 001b2f00 | `FUN_001b2f00` | `FldRc_PollPayloadReaders` |
| 001b32f0 | `FUN_001b32f0` | `FldRc_FindObjectFrame` |
| 001b3480 | `FUN_001b3480` | `FldRc_CreateObjectModels` |
| 001b3c90 | `func_001b3c90` | `FldRc_Destroy` |
| 001b4720 | `func_001b4720` | `K_Fldrc_DrawTransparent` |
| 001b4e00 | `FUN_001b4e00` | `FldRc_Translate` |
| 001b5200 | `FUN_001b5200` | `FldRc_RotateY` |
| 001b5380 | `FUN_001b5380` | `FldRc_CloneRoom` |
| 001b5610 | `FUN_001b5610` | `FldRc_ScaleSurfaceProps` |
| 001b56f0 | `func_001b56f0` | `FldRc_ScaleMaterialColors` |
| 001b5950 | `func_001b5950` | `K_Fldrc_SetFilterIndex` |
| 001b5990 | `func_001b5990` | `K_Fldrc_SetFilterType` |
| 001b59c0 | `func_001b59c0` | `K_Fldrc_SetFilterDuration` |
| 001b5a30 | `FUN_001b5a30` | `K_Fldrc_EnsureMaterialColorBackup` |
| 001b5b50 | `FUN_001b5b50` | `FldRc_ScaleMaterialColor` |
| 001b5df0 | `FUN_001b5df0` | `FldRc_ScaleAtomicMaterialColors` |
| 001b5e30 | `FUN_001b5e30` | `FldRc_ScaleClumpMaterialColors` |
| 001b5e60 | `FUN_001b5e60` | `FldRc_ScaleWorldMaterialColors` |
| 001b5e90 | `FUN_001b5e90` | `FldRc_ScaleMaterialSurfaceProps` |
| 001b6060 | `FUN_001b6060` | `FldRc_ScaleAtomicSurfaceProps` |
| 001b60a0 | `FUN_001b60a0` | `FldRc_ScaleClumpSurfaceProps` |
| 001b60d0 | `FUN_001b60d0` | `FldRc_ScaleWorldSurfaceProps` |
| 001b6100 | `FUN_001b6100` | `K_Fldrc_RequestEnv` |

### G06: src/Kosaka/Field/k_field.c (8 names)

| address | was | now |
| --- | --- | --- |
| 001b9130 | `func_001b9130` | `K_Field_GetScriptPhase` |
| 001b9140 | `func_001b9140` | `K_Field_SetPadMoveSpeed` |
| 001ba5f0 | `func_001ba5f0` | `K_Field_CreateRootTask` |
| 001ba8d0 | `func_001ba8d0` | `K_Field_RequestShutdown` |
| 001baa50 | `func_001baa50` | `K_Field_SetFadeInHold` |
| 001baaa0 | `func_001baaa0` | `K_Field_RequestTransition` |
| 001bab50 | `func_001bab50` | `K_Field_GetAltMinorId` |
| 001bab60 | `func_001bab60` | `K_FldDungeon_RotatePattern` |

### G07: src/Kosaka/Field/k_dungeon.c (17 names)

| address | was | now |
| --- | --- | --- |
| 001bb300 | `func_001bb300` | `K_FldDungeon_BuildCellRoom` |
| 001bcac0 | `func_001bcac0` | `K_FldDungeon_PlaceRoomsFrom` |
| 001bd450 | `func_001bd450` | `K_FldDungeon_GenerateLayout` |
| 001bd950 | `func_001bd950` | `K_FldDungeon_UpdateCellVisibility` |
| 001bf340 | `func_001bf340` | `K_FldDungeon_RollFloorEffect` |
| 001bfcc0 | `func_001bfcc0` | `K_FldDungeon_BeginNextFloor` |
| 001c0040 | `K_FldDungeon_GetEncounterResult` | `K_FldDungeon_GetFloorEffect` |
| 001c0070 | `func_001c0070` | `K_FldDungeon_GetExpMultiplier` |
| 001c03f0 | `K_FldDungeon_FUN_001c03f0` | `K_FldDungeon_RequestBattleEffectArchive` |
| 001c0440 | `func_001c0440` | `K_FldDungeon_CreateBattleEffectTasks` |
| 001c0740 | `func_001c0740` | `K_FldDungeon_AreBattleEffectTasksLoaded` |
| 001c0920 | `func_001c0920` | `K_FldDungeon_DestroyAtomicFadeCtlTask` |
| 001c2010 | `FUN_001c2010` | `K_Cmd_CHANGE_FIELD` |
| 001c2160 | `FUN_001c2160` | `K_Cmd_CALL_EVENT` |
| 001c2240 | `FUN_001c2240` | `K_Cmd_CALL_LINK_EVENT` |
| 001c2340 | `FUN_001c2340` | `K_Cmd_CHANGE_DUNGEON_FLOOR` |
| 001c23b0 | `FUN_001c23b0` | `K_Cmd_CHANGE_DUNGEON_FLOOR_AT_ENTRY` |

### G08: src/Kosaka/Field/k_event.c (13 names)

| address | was | now |
| --- | --- | --- |
| 001c6080 | `func_001c6080` | `K_FldEvent_AreOrdersAllowed` |
| 001c65e0 | `func_001c65e0` | `K_FldEvent_WillEnemyEngage` |
| 001c6720 | `func_001c6720` | `K_FldEvent_FindNearestVisibleEnemy` |
| 001c6a20 | `func_001c6a20` | `K_FldEvent_FindNearestVisibleEnemyInFov` |
| 001c6d70 | `func_001c6d70` | `K_FldEvent_FindNearestPcUnit` |
| 001c6dd0 | `func_001c6dd0` | `K_FldEvent_FindNearestPcIndex` |
| 001c6f50 | `func_001c6f50` | `K_FldEvent_FindNearestPcInFov` |
| 001c7270 | `func_001c7270` | `K_FldEvent_FindObjectWithinDist` |
| 001c7830 | `func_001c7830` | `K_FldEvent_FillBtlStartInfo` |
| 001cd650 | `K_FldEvent_001cd650` | `K_FldEvent_SetInputLocked` |
| 001cd670 | `K_FldEvent_001cd670` | `K_FldEvent_SetInteractionLocked` |
| 001cd790 | `func_001cd790` | `K_FldEvent_SetDrawCmdText` |
| 001cd7a0 | `func_001cd7a0` | `K_FldEvent_ClearFieldGlobals` |

### G09: src/Kosaka/Field/k_unit.c (22 names)

| address | was | now |
| --- | --- | --- |
| 001cf940 | `func_001cf940` | `K_FldUnit_CreateEnemy` |
| 001d0270 | `func_001d0270` | `K_FldUnit_SuspendThinkTasks` |
| 001d0720 | `func_001d0720` | `K_FldUnit_SpawnEnemies` |
| 001d0880 | `func_001d0880` | `K_FldUnit_PickEnemySpawnMarker` |
| 001d0bc0 | `func_001d0bc0` | `K_FldUnit_PickPartySpawnMarkers` |
| 001d0e40 | `func_001d0e40` | `K_FldUnit_GetEnemyCount` |
| 001d1860 | `func_001d1860` | `K_FldUnit_SetPcShadowsPaused` |
| 001d1910 | `func_001d1910` | `K_FldUnit_HidePcModels` |
| 001d19d0 | `func_001d19d0` | `K_FldUnit_ShowPcModels` |
| 001d1b60 | `func_001d1b60` | `K_FldUnit_HideEcModels` |
| 001d1c20 | `func_001d1c20` | `K_FldUnit_ShowEcModels` |
| 001d1db0 | `func_001d1db0` | `K_FldObject_CreateModel` |
| 001d1fa0 | `func_001d1fa0` | `K_FldObject_PlaceFloorObjects` |
| 001d2210 | `func_001d2210` | `K_FldObject_RecreateModels` |
| 001d22a0 | `func_001d22a0` | `K_FldObject_Destroy` |
| 001d2300 | `func_001d2300` | `K_FldObject_PickSpawnMarker` |
| 001d2610 | `func_001d2610` | `K_FldDungeon_PlaceTeleportPad` |
| 001d2a10 | `func_001d2a10` | `K_FldUnit_RebuildEventGrid` |
| 001d3790 | `func_001d3790` | `K_FldUnit_IsEnemyPopReady` |
| 001d38a0 | `func_001d38a0` | `K_FldUnit_GetReaperSecondsRemaining` |
| 001d38d0 | `func_001d38d0` | `K_FldUnit_ShortenReaperLimit` |
| 001d39c0 | `func_001d39c0` | `K_FldUnit_SummonReaperNow` |

### G10: src/Kosaka/Field/k_enemy.c (1 names)

| address | was | now |
| --- | --- | --- |
| 001d43e0 | `func_001d43e0` | `K_FldEnemy_InstallTable` |

### G11: src/Kosaka/Field/k_fldFilter.c (4 names)

| address | was | now |
| --- | --- | --- |
| 001d5130 | `FUN_001d5130` | `K_FldFilter_SetAlpha` |
| 001d5140 | `FUN_001d5140` | `FldCamera_FindNearestPathPoint` |
| 001d5220 | `K_FldFilter_UpdateFieldCameraControlerTask` | `FldCamera_UpdateFieldCameraControlerTask` |
| 001d59e0 | `K_FldFilter_DestroyFieldCameraControlerTask` | `FldCamera_DestroyFieldCameraControlerTask` |

### G12: src/Kosaka/Field/k_fldCamera.c (8 names)

| address | was | now |
| --- | --- | --- |
| 001d5c10 | `func_001d5c10` | `K_FldCamera_SetType` |
| 001d5e30 | `func_001d5e30` | `K_FldCamera_RotateAroundUp` |
| 001d6270 | `func_001d6270` | `K_FldCamera_CreateRotationToPlayerHeadingTask` |
| 001d6630 | `func_001d6630` | `K_FldCamera_CreateRotationToHeadingTask` |
| 001d70a0 | `func_001d70a0` | `K_FldCamera_ApplySceneCameraResource` |
| 001d7300 | `K_Encount_001d7300` | `K_Encount_PickEnemyEncounter` |
| 001d75f0 | `K_Encount_001d75f0` | `K_Encount_GetFloorEnemyCount` |
| 001d77d0 | `K_Encount_001d77d0` | `K_Encount_GetFloorObjectCount` |

### G13: src/Kosaka/Field/k_encount.c (5 names)

| address | was | now |
| --- | --- | --- |
| 001d78c0 | `K_Encount_001d78c0` | `K_Encount_PickWeightedObjectEntry` |
| 001d7b70 | `func_001d7b70` | `K_Encount_GetCombatantUnit` |
| 001d7c60 | `func_001d7c60` | `K_Encount_GetCombatantFldUnit` |
| 001d7d40 | `func_001d7d40` | `K_Encount_UpdateBattleTask` |
| 001d89b0 | `func_001d89b0` | `K_Encount_DestroyBattleTask` |

### G14: src/Kosaka/Field/k_fldFBN.c (1 names)

| address | was | now |
| --- | --- | --- |
| 001e3940 | `func_001e3940` | `K_FldFBN_PlaceNpcModels` |

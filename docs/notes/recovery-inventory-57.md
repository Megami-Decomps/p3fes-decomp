# Recovery inventory 57: enums-4: the reviewed enum proposals of wave 4 (event player and editor, field, followers)

(from `p3fes-complete` `507f6aeab6` =; status reference `build/base562.json`: 14,049 functions, 8,238 MATCH + 7
NONMATCHING of 8,245 first-party). Nothing is merged or published. Fourth enums batch: `recovery-inventory-41.md` .. `recovery-inventory-51.md` have the method
(`tools/enum_sites.py` rule table, replacement by value only where the site really is that kind, evidence per rule).

Inputs (proposals + the reviewers' verdicts, <worktree>): `w4-evtcore-enums.tsv` (69 rows) + `w4rev-evtcore.tsv`; `w4-evtedit-enums.tsv` (145: `EvtNodeKind` 51,
`EvtFieldKind` 30, `EvtMenuPage` 44, `EvtEditWindow` 16, `EvtOffsetPart` 4) + `w4rev-evtedit.tsv`; `w4-kos-enums.tsv` (10) + `w4rev-kos.tsv`; `w4-kfld-enums.tsv` (66) +
`w4rev-kfld.tsv`; `w4-yaj-enums.tsv` (25) + `w4rev-yaj.tsv`. The reviewers accepted every enum row (evtcore 69 ACCEPT; evtedit 145: 29 UPGRADE to high, 1 DOWNGRADE (page 24); kos 4 ACCEPT +
2 + 4 DUPLICATE; kfld 2 RENAME, 1 DOWNGRADE (`FLDFRAME_MOVEPOINT_PUSH`), 1 DOWNGRADE (the Dark Hour range); yaj 25 ACCEPT); everything accepted was applied except the items
under "Differences from the review". No existing identifier is renamed by this batch (the review's rename rows of the event / field units were applied by the
`w4-*` batches before): the enums are new, the two local enums of `mt_evtMisc.c` moved into the header with the same names and values.

## What exists now

* `include/Event/mt_evtIds.h` (new): `EvtNodeKind` (51 + `_COUNT`: the rows of the retail label table `gEvtNodeKindLabels` 0x0069f1b0, indexed by `node->kind` in the editor, so every
  enumerator is the game's own label), `EvtUnitMode` (11 = `sUnitModeNames`), `EvtCustomEventKind` (14 = `gEvtCEventModeNames`, the cases of `evtCustomEventStart`), the `EVT_FLAG_*`
  bits of `EvtEventWork::flags` (17), `EvtPool` (12 + `_COUNT`; the two local enums of `mt_evtMisc.c` moved here), `EvtPm1Section` / `EvtPm2Section` / `EvtPm3Section` (the section codes
  `evtSceneSourceBind` stores) and `EVT_CUT_FLAG_FIRST_SCR_INT` / `_COUNT`.
* `include/Event/mt_evtMenuIds.h` (new): `EvtMenuPage` (44 named slots of the 48-entry page tables 0x006a0270 / 0x0069de40), `EvtFieldKind` (the 30 labels of the column table 0x0069e100), `EvtEditWindow`
  (16), `EvtOffsetPart` (4).
* Field: `FldDungeonFloorEffect` (`k_dungeon.h`), `FldEnemyKind` (`k_unit.h`; kind 2 is `CRIMSON`), `FldEncountKind` (`k_encount.h`), `FldScriptPhase` + `FldBattleEffect` (10) + the `DUNGEON_CELL_OPEN_*` /
  `DUNGEON_CELL_PATTERN_*` macros (`k_field.h`), `FldEventType` extended to 31 named states (`k_event.h`; 6 were named and unused), `FldCameraType` 2..5 (`k_fldCamera.h`), the
  `FLD_MAJOR_*_FIRST / _LAST` range ends (`k_majorIds.h`), `FldFrameMovePointKind` (`k_fldFrame.c`, unit-local).
* Followers and the scene mover: `FldPartySpread`, `FldPartyCombat`, `YFollowerMode`, `YFollowerReportProc`, `YFollowerAidKind`, `YFollowerDirection` (`Yajima/y_misc_internal.h`), `MtSceneEaseMode`
  (`Scene/mt_scene.h`).
* `include/g_flags.h`: 4 flags (below) and a comment on `FLG_HERO_DIED`.
* `tools/enum_sites.py`: 73 new rules, 31 new families, two new site kinds (`switchexpr`: `switch (EXPR)` over an expression the name finder cannot spell, `*part` / `gEvtFieldKinds[k][col]`;
  and the first `count` entries of the editor's label-row tables, `table_sites`), the `member=` option of `flagbits` for locals, and families defined in the unit itself (`include = None`).
  `tests/test_enum_sites.py`: 2 new tests (33 in the file): the header shapes (`EvtNodeKind` 0..50 = the 51-row tables, pages = the 0x30-entry tables minus the null slots, the battle effects = the EPL
  file names `K_FldDungeon_CreateBattleEffectTasks` loads in index order, field event states 0..32 minus 22) and the new finders.
* `sNodeKindOrder` (`mt_evtMain.c`): the sort priority of each kind, written as kinds (identity except FIELDOBJ / FIELDEFF -> ADX_SE and SPU_SE -> FADE).
* `docs/naming.md` (the unit-local ids section), `AGENTS.md` (the tool row), this note.

## Counts

Net new uses of a name in `src/` against `507f6aeab6` (`tools/enum_sites.py --report 507f6aeab6`; added minus removed identifier occurrences of `git diff -U0`): **2,130**.

| family | net new uses | enum / macros |
| --- | ---: | --- |
| evtnode | 644 | `EvtNodeKind`: `node->kind` / `child->kind` tests and the case labels of the player and editor switches (344), the `kind` locals of the editor commits and draw rows (161), `nodeKind` of `evtMainEvaluateFrame` (17), the `evtNodeCreate*` / `evtWorkCountNodesOfKind` / `evtWriteChildBlocks` arguments (43), the scene record `type` tests of the loaders (28), the 51 entries of `sNodeKindOrder` (hand edit) |
| evtfield | 276 | `EvtFieldKind`: `menu->fieldKind` (39), the switches over `gEvtFieldKinds[..][..]` / `*part` / `*partCode` (49), the label rows of `gEvtMenuLabelRows` (188 entries) |
| evtpage | 205 | `EvtMenuPage`: `evtMenuPushPage` first arguments (137), `menu->state` tests (44) and stores (8), the stack entries (4), `menuId` tests (4), `FUN_0036d320`'s page ladder (8) |
| dungeoncellopen | 108 | `DUNGEON_CELL_OPEN_*`: `FieldDungeonCell::connections & 1 / 2 / 4 / 8` of the follower and enemy path code (84 in `y_misc.c`, the rest in `y_stparts.c`) |
| evtflag | 107 | `EVT_FLAG_*`: `work->flags` tests / sets / clears in `mt_evtMain.c` (62 + 25 through the `flags` / `flagsNow` locals + 11 hand edits: the `~` masks, `\| 0x40000`, `^ 1`), the load starters (4: `evtRequestLoad`, `FUN_00393f30`, the bust-up request of `mt_misc.c`) and the custom event tasks (5) |
| ydirection | 90 | `YFollowerDirection`: the results of the four `Y_Misc_PickFollowerDirection*` functions (64), the direction switches (16), stores (6 + 4) |
| evtpool | 81 | `EvtPool`: `evtAllocPooled` / `evtFreePooled` / `evtPoolBytesAdd` pool arguments (66), the accounting switch and tests of `mt_evtMisc.c` (16) |
| fldevent | 73 | `FldEventType`: the 31 cases and the 42 stores of `K_FldEvent_UpdateFldEventTask` |
| fldbtleff | 61 | `FldBattleEffect`: `battleEffectTasks[N]` (57; the creation of the ten tasks in `K_FldDungeon_CreateBattleEffectTasks` names each by its EPL file) and `K_FldFrame_QueueEplSound`'s value (4) |
| fldmajorrange | 48 | `FLD_MAJOR_*_FIRST / _LAST`: the range tests whose two ends both have a name (`k_fldrc.c`, `k_spipe.c`, `K_Scene_IsRandomDungeonFloor` / `K_Scene_IsBossFloor`) |
| evtwindow | 47 | `EvtEditWindow`: the two window-kind switches (36), the three stores, `FUN_0036d320`'s window cases (8) |
| evtcevent | 46 | `EvtCustomEventKind`: `evtCustomEventStart`'s 14 cases, the frame shifter's two, the editor's switches (29), the default (1) |
| yfollowermode | 45 | `YFollowerMode`: `FUN_0043c7a0(slot, mode)` (27), the dispatcher switch and tests (6), stores (7), `Y_Misc_GetUnitThinkMode(..)` tests (3), `FUN_0043c7f0` (2) |
| fldenemy | 44 | `FldEnemyKind`: `enemyKind` tests (24), the creator's stores (5), the `kind` locals of the think procs and the symbol model switch (12), `gUnitRadiusTable[1]` (3) |
| evtunitmode | 40 | `EvtUnitMode`: the ten updaters' own mode (11), the editor's switches (27), the defaults (2) |
| fldfloor | 30 | `FldDungeonFloorEffect`: `K_FldDungeon_GetFloorEffect` compares and switches (21), `K_FldDungeon_RollFloorEffect`'s results (7), the experience multiplier (2) |
| dungeoncellpattern | 20 | `DUNGEON_CELL_PATTERN_*`: `patternId == 8` / `4` |
| flag | 19 | `FLG_*` at the flag API: the four new flags (19 sites incl. the 13 other sites of the enums-1 rule now found in `k_support.c`) |
| mtsceneease | 18 | `MtSceneEaseMode`: the two ease switches (12), the bound (1), the arguments of the begin-move / rotate calls (5) |
| skill | 17 | `SKILL_*` at the follower's skill picks (`FUN_0043a9d0`: Dia .. Mediarahan; Posumudi / Amrita; Recarm / Samarecarm) |
| yreportproc | 15 | `YFollowerReportProc`: the eight `scriptProcIndex` stores and the tests of `Y_Misc_UpdateFollowerReport` |
| evtoffsetpart | 14 | `EvtOffsetPart`: the two switches (8) and the `gEvtNodeOffsetParts` rows (6) |
| fldmovepoint | 14 | `FldFrameMovePointKind`: `points[i].kind` tests and the queue functions' stores |
| fldmajor | 13 | `FldMajorId` (the enums-1 rule): `majorId == N` in `k_support.c`, found now because the names were added after that rule ran |
| fldcamtype | 20 | `FldCameraType`: `K_FldCamera_SetType`, the three type switches of `k_fldCamera.c` and `FldCamera_UpdateFieldCameraControlerTask` (k_fldFilter.c, 9) |
| fldencount | 7 | `FldEncountKind`: the rate buckets of `K_Encount_PickEnemyEncounter` and the switch of `K_FldUnit_CreateEnemy` |
| evtpm1 / evtpm2 / evtpm3 | 6 / 5 / 1 | the section codes `evtSceneSourceBind` stores |
| yaidkind | 6 | `YFollowerAidKind`: `FUN_00457340(slot, kind, target)` and the helpers' `FUN_00457390(i) == kind` tests |
| fldphase | 5 | `FldScriptPhase`: the five writes of `K_Field_UpdateRootTask` |
| fldpartycombat / fldpartyspread / adminiseq | 3 / 1 / 1 | the combat order tests, `K_Cmd_SET_PARTY_SPREAD_OUT`'s `value == 0`, `adminiChangeSeq(ADMINI_SEQ_MAP, ..)` |

| module (`src/`) | net new uses |
| --- | ---: |
| Event: `mt_evtMain.c` 805, `mt_evtMenu.c` 446, `mt_evtLoadSave.c` 93, `mt_evtMisc.c` 54, `mt_evtCustomEvent.c` 50, `mt_misc.c` 24, `mt_evtPMFileReader.c` 12, `Fcl/fclBankManager.c` 2 | 1,486 |
| Yajima: `y_misc.c` 261, `y_stparts.c` 84 | 345 |
| Kosaka: `Field/k_event.c` 93, `k_unit.c` 44, `k_fldrc.c` 36, `k_dungeon.c` 31, `k_fldCamera.c` 16, `k_fldFrame.c` 14, `k_support.c` 13, `k_sceneDraw.c` 8, `k_fldFilter.c` 9, `k_encount.c` 7, `k_field.c` 6; `k_spipe.c` 4, `k_command.c` 3 | 284 |
| Scene: `mt_sceneFunc.c` | 13 |
| Main: `Game/gm_root.c`, `Battle/Result/sfl_root.c` | 2 |

## Flags named (`g_flags.h`)

| flag | name | confidence | evidence |
| --- | --- | --- | --- |
| 0x1419 (5145) | `FLG_EVENT_PLAYING` | high | set by `FUN_0036f370` (the event viewer's session start, `datSetFlagOn`), cleared by the shutdown that destroys the work (`datClearFlag`); `fclBankManager003cf440` ends the bust-up slots only while it is clear (2 reads in `fclBankManager.c`) |
| 0x1413 (5139) | `FLG_EVENT_GAMEOVER_CHOICE` | medium | `evtCustomEventUpdateGameOverTask` clears it for the first choice (the choice screen's toggle, or the message window's answer 0) and sets it for the second; `gmRootUpdate` state 2 restarts the calendar when it is set and the opening when it is clear (the review raised it from low: it has a reader) |
| 0xc65 (3173) | `FLG_FIELD_ENEMY_ENGAGE_ANY_LEVEL` | medium | `K_FldEvent_WillEnemyEngage` returns true at once while it is set; the enemy think procs of `y_stparts.c` test it (4 sites); the setter is outside the recovered code |
| 0x1411 (5137) | `FLG_FIELD_SHORTEN_REAPER_LIMIT` | medium | `K_FldEvent_UpdateFldEventTask` after a battle shortens the Reaper limit and clears it; `K_Field_UpdateRootTask` clears it at every field load; **also written by a second unit**: the Shuffle Time result (`func_001f5510` in `sfl_root.c`) sets it when the card work's flag 0x1000 is set (the enums-3 note listed `sfl_root.c`'s bare 0x1411 as unnamed: now `FLG_FIELD_SHORTEN_REAPER_LIMIT`) |

`FLG_HERO_DIED` (5149) keeps its name and gets the yaj review's comment (medium): like `FLG_HIDE_DATE_HUD` it slides the date HUD off screen (`datCalendar.c` reads both); the hero-death paths set it
(`battle.c`, `k_event.c`, the time limit of `k_command.c`) and so do the Terminal Point screen (`y_stparts.c`, cleared when it exits), the camp fade and the scenario starts (`kwln.c`): a general "hide the date
HUD" bit more than a death marker. The flag at 0x1416 (`br_root.c`) and the other bare flag numbers of the Event units are not in the proposals and stay numeric.

## Site classes of this batch and their evidence

Sites = what the rule found on the base tree. The full evidence text of each rule is in `tools/enum_sites.py` (`python tools/enum_sites.py --rules`); the short form:

| rule | sites | evidence |
| --- | ---: | --- |
| `evtnode-cmp` / `-local` / `-nodekind` | 344 / 161 / 17 | `EvtNode::kind` and `EvtChildNode::kind` (a child copies its node's kind): the retail label table is indexed by `node->kind`; the locals of the editor commits (`kind = menu->node->kind`) are scoped by function (other `kind` locals there are resource types, message sources or scene message sets) |
| `evtnode-call` / `-record-type` | 43 / 28 | the loaders: `evtNodeCreate(K, work)` is followed by the loop over the records with `type == K`; the saver writes `record.type = node->kind` (`mt_evtLoadSave.c:619`), so a record's type is a node kind |
| `evtunit-op` / `-kind` / `-editor` / `-assign` | 7 / 4 / 27 / 2 | each `evtUnitUpdate*` body compares the operation (or the payload view's `kind`) with the index of its own `sUnitModeNames` entry (w4rev-evtcore checked all ten); the editor's switches over `kindUnit.mode` / `kindPackUnit.mode` list the same strings |
| `evtcevent-kind` / `-editor` / `-assign` | 16 / 29 / 1 | `evtCustomEventStart` creates the task named like `gEvtCEventModeNames[kind]` in each case 0..13 |
| `evtflag-bits` / `-local` / `-now` / `-loaders` / `-custom` | 62 / 15 / 10 / 4 / 5 | `EvtEventWork::flags` (`work` / `menu` receivers of `mt_evtMain.c` and its two snapshots): each bit's setter and clearer is in the player (see the header's per-bit comments) |
| `evtpool-call` / `-case` / `-cmp` / `-bound` | 66 / 8 / 5 / 3 | the pool argument of the three accounting functions; the pool switch of `evtFreePooled` / `evtPoolBytesAdd` (0, 4, 5, 6 store, the others add) and the idle test |
| `evtpage-call` / `-state` / `-assign` / `-stack` / `-menuid` | 137 / 44 / 8 / 4 / 4 | `evtMenuPushPage(menuId, ..)` stores the id in `EvtEventWork::state` and the stack; every page's update function starts with `if (menu->state != <its id>)` and the id is the slot of the page tables (0x30 entries, asserted in `evtMenuUpdateState`) |
| `evtfield-cmp` / `-switch` / `-label-row` | 39 / 49 / 188 | `fieldKind = gEvtFieldKinds[node kind][column]` is the index of the column label table; `gEvtMenuLabelRows[kind].parts[0 .. count - 1]` are the same indices (the entries past `count` are padding and stay 0) |
| `evtoffset-switch` / `-parts-row` | 8 / 6 | the node offset page's switches over `gEvtNodeOffsetParts[kind].parts[subIndex]`; the row entries (D3P, BED, EPL = PATH, LIGHT = OFFSET, SLIGHT = SLIGHT_TYPE, PACK-UNIT = IDX) |
| `evtwindow-switch` / `-local` | 16 / 20 | `switch (menu->value16c)` of `FUN_003674b0` (commit) and `switch (page)` of `FUN_00373700` (preview, `page = menu->value16c`) while the EDIT_WINDOW page runs |
| `fldfloor-getcmp` / `-ret` / `-local` | 21 / 7 / 2 | `K_FldDungeon_GetFloorEffect` and `K_FldDungeon_RollFloorEffect`'s returns; the behaviours per value are the ones the cases implement (double enemy count, no enemies, gold bucket, party split) |
| `fldenemy-*` / `fldencount-*` | 24 + 5 + 12 / 4 + 3 | `FldUnit::enemyKind` is the row of `gUnitRadiusTable`; `K_FldUnit_CreateEnemy` maps the encounter's rate bucket (`(kind << 16) \| id`) to it (1 -> 1 or 5 in the Thebel boss field, 2 -> 2, 4 -> 3) |
| `fldphase-assign` | 5 | the writes of `K_Field_UpdateRootTask` states 3 / 5 / 8 / 11 / 15 |
| `fldcamtype-*` | 2 / 9 / 9 (`-cmp` / `-switch` / `-update`) | the type switches re-aim 0 and 5 with rotation 0 and 2 at the frame's position |
| `fldevent-cmp` / `-assign` | 31 / 42 | the field event machine (each case names its successor) |
| `fldbtleff-index` / `-call` | 57 / 4 | `K_FldDungeon_CreateBattleEffectTasks` creates `battleEffectTasks[N]` from the N-th EPL file: the enumerator is the file name; `K_FldFrame_QueueEplSound(.., value, ..)` hands `value` to `battleEffectTasks[]` |
| `fldmovepoint-cmp` / `-assign` | 6 / 5 | `FldFrameMovePoint::kind`: 0 walk, 1 wait, 2 turn (the queue functions store them) |
| `dungeoncell-open` / `-pattern` | 108 / 20 | `connections` bits 1 / 2 / 4 / 8 = the direction codes 1..4; `patternId == 8` = the stairs block, 4 = the pattern the path code refuses |
| `fldmajor-range` | 50 (2 reverted) | both ends of a range test have a name (21 / 28, 41 / 48, 51 / 58, 71 / 78) |
| `fldparty-*` / `yfollower-*` / `yreport-*` / `yaid-*` / `ydirection-*` | 1 + 3 / 6 + 7 + 27 + 3 / 8 + 7 / 3 + 3 / 16 + 6 + 64 + 4 | the follower code of `y_misc.c` (the `unk_01` byte is the follower's mode; enemies reuse the byte in `y_stparts.c`, which is why the field keeps its name); the report procedures are the member scripts' labels |
| `yskill-id` | 17 | the skill ids a follower looks for in the member's skill list |
| `mtscene-ease-*` | 12 / 1 / 5 | `Resrc::moveFlag` / `rotMode` index the retail easing table; `MT_Scene_EvalEasing` asserts `< 6` |

## What the code showed on the way

* **The ten battle effects are named by their files.** `K_FldDungeon_CreateBattleEffectTasks` loads `ENCONT_N`, `F_MOUDOK`, `F_SAISEI`, `F_DAMEJI`, `F_SIBOU`, `F_HAKEN`, `F_KAIFKU`, `AEGIS_MAZ`, `AEGIS_R`, `IMPACT_F` into
  slots 0..9 (the Answer's three only outside the Journey); `tests/test_enum_sites.py` asserts the enumerators equal that order. Two reviewed-medium rows gained a user the proposal did not find: `F_SAISEI` is
  queued by `Y_StParts_FollowerReviveMember` (`K_FldFrame_QueueEplSound(.., 2, ..)`; `FUN_0043a9d0`'s revive helper) and `F_HAKEN` is started 100 units above an enemy when its pursuit begins
  (`Y_StParts_UpdateEnePursuitMode` and `...OpenField` case 0, with a sound): the cue that an enemy noticed the party (hakken = discovery). Both stay at the review's medium in the header.
* **`QueueEplSound`'s `value` is a battle effect.** `K_FldFrame_UpdateEplDelayTask` hands it to `battleEffectTasks[]`, so the follower heal / cure / revive queue calls (6, 6, 2) and `y_misc.c`'s 6 are
  `FLDBATTLEEFFECT_F_KAIFKU` / `F_SAISEI`.
* **Record types are node kinds.** The PM2 records' `type` is the node kind (the saver stores `record.type = node->kind`), so the 28 `type == 0x..` tests of the loaders became node kinds without a row of the proposals.
* **Flag 0x1411 has a second writer** (Shuffle Time, above); the Reaper's shortened limit is therefore not only a field event.

## Differences from the review (and why)

* **`FLDENEMY_KIND_PULSING` -> `FLDENEMY_KIND_CRIMSON`** (and `FLDENCOUNT_KIND_PULSING` -> `_CRIMSON`), the review's rename: the material task tints the symbol purple-pink and the community guide calls
  those Shadows Crimson. `FldEnemyKind::GOLD` is raised to high by the review (think state 0xc always flees, floor effect 3, the guide).
* **`FLDFRAME_MOVEPOINT_PUSH` not applied** (the review's DOWNGRADE: a name for "a queue that `K_FldFrame_ClearMovePoints` keeps" is a guess; the proposal's word is the single caller's use). Kinds 3, 4 and 5 stay
  numbers; the comment of `FldFrameMovePointKind` says why.
* **The Dark Hour range 30..39 is not minted** (the review: `K_Scene_IsDarkHourField` tests 30..38, other code 30..39; the label is a gloss). The other three range families (Journey blocks, Answer blocks, bosses) became
  macros of `k_majorIds.h`, **applied only where both ends of a test have a name**: `0x14 <= map && map < 0x1d` (a 20 and an exclusive 29) and `>= 0x14 .. <= 0x1c` keep their numbers, so no test reads half named
  (the rule first named `k_fldrc.c:2429`'s upper ends, which was reverted by hand). The Journey range starts at 21 (Thebel), not 20: the proposal said "20 or 21".
* **`FldLoadStage` (w4-kos) is not a second enum**: the review marked all four rows DUPLICATE of kfld's `FldScriptPhase` (the same `DAT_007ce24c`); the kfld names are used.
* **`YEnemyKind` (w4-yaj) is `FldEnemyKind`**: `Y_ENEMY_KIND_REAPER` would be a second name for `FldUnit::enemyKind == 4`; the Yajima sites use `FLDENEMY_KIND_REAPER`.
* **`MtSceneEaseMode` has neutral names for rows 2..5** (`MT_SCENE_EASE_CURVE_2` .. `_5`) next to the proposed `LINEAR` / `CURVE_1`: a switch that names `case 1:` and leaves `case 2 .. 5` numbers reads oddly, and
  the bound `easeMode < 6` needs `MT_SCENE_EASE_COUNT`. The comment carries the review's correction (rows 1 and 2 have the same Y controls; the proposal called row 2 linear).
* **`FLG_HERO_DIED`**: a comment, no rename (the yaj review: medium, a general hide-date-HUD bit; raise it with two kinds before renaming).
* **Low rows applied with their confidence in the comment**: `EVT_FLAG_SUPPRESS_COMMANDS`, `EVT_MENU_PAGE_UNUSED_12` / `_UNUSED_21`, `FLDEVENT_TYPE_BATTLE_DELAY_0..3`, `FLDEVENT_TYPE_CAMP_RESUME`,
  `FLDCAMERA_TYPE_TRACK_FRAME` / `_CURVE_3` / `_CURVE_4` / `_5` (the reviews ACCEPTed them as proposals); the five `EvtFieldKind` labels no row of `gEvtMenuLabelRows` selects (`VOLUME`, `SOFTEN_BIAS`, `INT`,
  `CAMERA_PARAM`, `AMB`) are named from the label alone and the comment says so.
* **Sites beyond the proposals' wording** (same evidence, same rule): the 28 loader `type` tests, `FUN_0036d320`'s page / window ladders (hand edit: its local `state` holds a page id and then a window
  kind), 11 flag-bit forms the finder cannot see (`x = x & ~BIT`, `| 0x40000`, `^ 1`, the inverted masks), the `fldmajor-cmp` rule of enums-1 now finds 13 more `majorId == N` sites in `k_support.c`, and
  the three `FieldDungeonCell` bit / pattern families in `y_misc.c` / `y_stparts.c`. `adminiChangeSeq`'s other literal callers (`comuFunction.c`, `comuTimerSequence.c`, `fclShop.c`, `k_field.c`,
  `scrComuCommand.c`: 24 sites) are left numeric: the row names only `ADMINI_SEQ_MAP` in `y_misc.c` and those files belong to other batches.

## What stays numeric

| class | left | reason |
| --- | ---: | --- |
| `EvtEditWindow` 1, 5, 18 (switch labels of `FUN_003674b0` / `FUN_00373700`) | 5 | read by the switches, set by no opener |
| editor pages 18..20, 22 (`state == 0x13` in `FUN_0036d320`) | 1 | null slots of both page tables |
| `EvtEventWork::flags` bit 0x100 (`menu->flags`, `work->flags & 0xfffffeff`) | 3 | not in the proposals |
| project-menu row indices (`switch` of the project commit), the editor's per-kind mode names other than the unit and C-EVENT ones (`sBUpModeNames`, `sP3effModeNames`, ...) | ~80 | no proposal |
| the `pool = count * sizeof(*records)` block of `FUN_00389f40` (`mt_evtMisc.c`) | 1 | a mis-recovered inline of `evtFreePooled` whose "pool" is a byte count: naming it would claim a meaning it does not have |
| `FldEventType` 22 | 3 | the review: low, its body is state 27's resume block |
| `FldFrameMovePointKind` 3, 4, 5 | 6 | see the differences |
| `FieldDungeonCell::patternId` other values (`y_misc.c:3985..4004`: 1 and 3) | 4 | no proposal |
| range ends 20 / 29 / 40 / 49 and the `200` thresholds | 12 | no block id has these values |
| `YFollowerDirection` 0 (the results `0` of the pick functions) | 5 | "no direction" has no name |
| `FldBattleEffect` indices passed as variables (`battleEffectTasks[work->values[0]]`) | 1 | not a literal |
| the symbol model ids of `mdlCreateAndResolvePath(8, N)` in `K_FldUnit_CreateEcModels` (1 normal / crimson 2 / reaper 3 / gold 4) | 5 | model ids, not enemy kinds |
| `adminiChangeSeq` literals outside `y_misc.c` | 24 | see the differences |
| script command ids, the FIELD.BF order scripts' own values | | data, not C |

## Verification

Per group: `tools/verify.py` on the touched units on epyc (`build/base562.json`), with the epyc checkout reset to the committed tip first (`en4-ep.sh reset`; `sync` only sends the diff to HEAD): E1 9 units / 1,174
functions, E2 `mt_evtMenu.c` + `ninja data reloc` (data audit: 367 tables, 0 problems; both image checksums OK), K1 15 units / 828 functions, Y1 and the scene ease 5 units; then one full verify of the committed
tip: 14,049 functions, 0 differences.

Final gates on the tip `c48b491` (the commit after it is the baseline lowering; log <worktree>; <worktree> in the `p3decomp-ci` container; the runs on `e79831c` and `1292731` (`batch.log`, `batch.log`) agreed):

| gate | result |
| --- | --- |
| full `tools/verify.py` against the report | 14,049 functions, **0 differences**; 8,238 MATCH + 7 NONMATCHING of 8,245 first-party |
| `reloc_audit.py --gate` | rc 0: 0 functions reference a call target other than retail's |
| `name_audit.py --gate` / `name_dupes.py --gate` / `name_truth.py --gate` | rc 0 / 0 / 0 (16 on the truth-gate debt list, none new) |
| `return_audit.py --gate`, `defuse_check.py --gate`, `proto_conflicts.py --gate --lint` | rc 0; 0 conflicts, 33 reviewed sites |
| `ninja protos lint literals data reloc defuse` | rc 0 (lint: 562 files, 0 findings; data audit: every static table with a retail address equals retail's bytes, including `sNodeKindOrder` and the two label-row tables) |
| `plausibility_audit.py --gate --callcast --unions --unions2 --puns --launder --pragmas --rwslots --argcast` | rc 0, every findings |
| `ninja readability` | rc 0; totals `magic_key` 1,627 < 1,679, `magic_site` 24,346 < 25,731 (baseline lowered with `readability.py --update --write-docs`: -1,385 sites, -52 keys); the 36 unit-level rises it lists (`btlAI*.c`, `btlAction.c`, `btlEffect.c`, `fclCombineEffect.c` ...) are the same 36 as on the unchanged tree (measured on a second checkout of `507f6aeab6`): the area / total check decides |
| `eol_check.py 507f6aeab6` | 45 changed files, 0 with a wrong line ending |
| `pytest -q tests` | 1,263 passed, 4 skipped (`tests/test_enum_sites.py`: 33 tests, 2 new; 6.5 min) |
| `gen_game_ids.py --check` | rc 0 (run on the PC with the disc; on epyc it stops at the missing ISO; no generated header changed) |
| `configure.py --force-split` + `ninja` | rc 0, image SHA-1 `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb` **OK**, loadable image `9203646d9aa48ff24eb4ba4b328b02df468a9483` OK |
| `link_report.py` | identical to: 258 candidate units, 9,396 functions from C, 3,797 from retail bytes, 3 matched functions demoted by the link checks |
| `progress.py --check-dir` | game code 99.79% (8,238 of 8,245), whole executable 74.80% |

Readability, per unit (`magic_site`, baseline before -> after; the ratchet only lowers a unit): `mt_evtMain.c` 1,119 -> 434 (keys 49 -> 29), `mt_evtMenu.c` 691 -> 494, `y_misc.c` 362 -> 220,
`mt_evtLoadSave.c` 308 -> 234, `y_stparts.c` 856 -> 790, `mt_evtCustomEvent.c` 354 -> 305, `k_event.c` 224 -> 191, `mt_evtMisc.c` 110 -> 67, `k_unit.c` 106 -> 85, `mt_misc.c` 67 -> 49,
`k_support.c` 319 -> 306, `mt_sceneFunc.c` 38 -> 30, `k_spipe.c` 27 -> 23, `mt_evtPMFileReader.c` 24 -> 15, `k_fldCamera.c` 13 -> 4 (33+ per-unit entries fell, none rose). One bookkeeping effect worth knowing: a
magic key is attributed to the first file that writes it, so after `k_fldCamera.c` stopped spelling `FldCamera.type` as numbers the key moved to `k_fldFilter.c` (its copy of the camera controller
update switches on the same field); naming the nine literals there (`fldcamtype-update`) removed it again. The unit-level warnings the gate prints are the 36 of the unchanged tree.

## Orpheus references

No identifier of the tree was renamed by this batch, so there is nothing to look up in Orpheus: the new names (enumerators, macros, four `FLG_*`) are additions.

## Commits

* `3848b5cf25` E1: event player and editor ids (`mt_evtIds.h`, `mt_evtMenuIds.h`), 28 rules, 2 flags
* `a2d80a3e1e` E2: the label-row and offset-part tables
* `80716e2001` K1: field (w4-kfld)
* `d8559ac7a5` Y1: followers (w4-yaj) and the scene ease mode (w4-kos)
* `e79831c24c` the loader record types, the stratum floor comment, tests, `naming.md`, `AGENTS.md`
* `74c2ebb` the load-starter / custom-event flag bits, `sNodeKindOrder`, comments name the functions the tree has; `1292731` `gUnitRadiusTable[FLDENEMY_KIND_NORMAL]`, counts; `fe342f2` `FldCameraType` in `k_fldFilter.c`
* the readability baseline commit and this note

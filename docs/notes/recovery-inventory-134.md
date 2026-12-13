# Recovery inventory 134: Train 609 integration

Green 608 `4c73ff43b3` (`p3fes-complete`), then four merges (merge commits, no squash) in this order; the batch tips are the second parents. All four batches share base `4c73ff43b3` (each had already merged). No new name, value, approval or exemption was introduced by the integration beyond the rows listed under "Rows no batch applied" and "Integration fixups".

| Step | Input | Merge / commit | Conflicting files |
| --- | --- | --- | ---: |
| 1 | a work branch `83a0983dbe` | `5339fbbc` | 0 |
| 2 | a work branch `9e89b7d1a7` | `5cf756c8` | 8 |
| 3 | a work branch `c389eb63bf` | `f16c1386` | 10 |
| 4 | a work branch `a579c89194` | `40a25796` | 12 |
| 5 | integration fixups (prose and registry text that spells a name another batch renamed; one tool rule; two `member:` selectors) | `1ae30b27` | |
| 6 | the type no batch applied: `FclShopPersonaSkill` -> `FclShopPersonaWeapon` | `8eb6cbc5` | |
| 7 | regenerated files (once, from the merged tree) | `eb9f5495` | |

Work was done in one epyc scratch checkout (`~/p3decomp/integ609`, tools in `~/p3decomp/integ609-tools/`, review sheets in `~/p3decomp/integ609-names/`, batch-tip trees for the per-batch replay in `~/p3decomp/integ609-lanetips/`). The integ608 tools (`kmerge.py`, `hunkmerge.py`, `dupkeys.py`, `droprows.py`, `lanecheck.py`) were reused; `coverage609.py`, `fieldprose609.py`, `deadrules609.py`, `hunks609.py`, `fix609a.py` are new (not committed; copies in <worktree>).

## Method

* Registry-style files (one independent row per line): `config/name_sources.txt` (key = address), `config/name_reviewed.txt` (ledger), `config/symbols_recovered.txt`: a **line-multiset three-way merge** (merge base from the index, ours' order, theirs-only rows anchored after the preceding kept row; a row both sides added or removed counts once; a row both sides rewrote under one key is first merged word by word). A key that both sides rewrote differently and that is not word-mergeable is reported and decided by hand (below). A duplicate-key check (`dupkeys.py`) followed every merge.
* Source, header, `.md.in` and doc conflicts (diff3 hunks): a **token-level three-way merge of each hunk** (`hunkmerge.py`): both batches' renames of different tokens of one line survive. Two different edits of the SAME token stay a conflict and were decided by hand. Every resolved hunk was read in the diff against `ours`. Result: every hunk but one merged by tokens.
* Generated files (`docs/data-tables*.md`, `docs/data/binding-summary.tsv`, `docs/data/script-commands.tsv`, `docs/provisional-enums.md`, readability baseline/identities/docs) were taken from our side in the merges and regenerated once at the end (commit `eb9f5495`).
* After the four merges the **first full verify was already status-identical** against `merged608.json` (0 differing rows, 0 `COMPILE_ERROR`), i.e. the two known join hazards (`rename.py` joining two spellings of one function) did not survive the merge: `btlAction.c` keeps its separate `func_002d63b0` alias, `mdlManager.c` its single `mdlMatAnimBlendTowardBaseColor` prototype, and `proto_conflicts --gate --lint` / `proto_names lint --gate` agree (gates below).

## Conflicts and how each was resolved

### Source, header and doc conflicts (diff3 hunks; every one resolved by tokens unless said)

| Step | File | Conflict | Resolution |
| --- | --- | --- | --- |
| 2 field | `src/Camp/_h_camp_comu.c` | main `CampItemInfo.effectId` -> `skillId` and field `K_FldDungeon_IsCurrentFloorExplorable` -> `K_FldDungeon_IsInPortalItemFloorRange` on adjacent lines | both: `consumable->skillId == 0xe9` / `K_FldDungeon_IsInPortalItemFloorRange` |
| 2 field | `src/Event/mt_evtMenu.c` | main `H_Cursor_GetShouldDraw` -> `H_Cursor_GetShouldDrawPtr`; field `resourceHandles` -> `panelHandles`, `parentWindow` -> `viewerTask` (same statement) | both: `work->slots.panelHandles[i] = FUN_001005b0(2.0f, work->slots.viewerTask, ...)`; `(u32 *)H_Cursor_GetShouldDrawPtr(work->slots.panelHandles[i])` |
| 2 field | `src/Event/mt_evtMessage.c` (2 hunks) | main `MT_Scene_IsResEnabled` -> `MT_Scene_IsResPaused`; field `EvtMessageResState.enabled` -> `wasPaused` | both: `work->resStates[index].wasPaused = MT_Scene_IsResPaused(&resA->base);` (and `resB`) |
| 3 battle | `include/Script/scrCommonCommand.h` | main `btlAICommandScriptSetAttackSkill` -> `btlAIScriptSetAttackSkill` (comment of constant 385); battle `btlScrCmdFirstEnemyHasBuff` -> `btlScrCmdFirstEnemyHasMoonlessGown` (the next line) | both |
| 3 battle | `src/Battle/btlVoice.c` | main `h_permixefcIsBtlEscEfectHeld` -> `h_permixefcHasBtlEscEfectReachedHoldFrame`; battle `voiceMovie` -> `battleEffectDrawTask` (same call) | both: `h_permixefcHasBtlEscEfectReachedHoldFrame(gBtl->battleEffectDrawTask)` |
| 3 battle | `src/Main/OpEd/brp_seq.c` (3 hunks) | main `BrpSeqWork` members (`initialSkills` -> `workingSkills`, `unlockedSkills`/`Cursor` -> `upcomingSkills`/`Cursor`, `BrpSeqParam.unitId` -> `suppressBirthReward`); battle `datPersonaGetRow` -> `datPersonaGetName` on the neighbouring lines | both |
| 3 battle | `src/Main/g_data_2.c` | **not token-mergeable**: main rewrote the whole comment of `datGetPcSkillNoEffectFlags` (no-effect mask, `userPcId` / `targetPcId`); battle changed one word of the old comment (`datCalcWouldSkillHaveEffect` -> `datCalcGetSkillNoEffectMask`) | main's rewritten comment with battle's callee name (`datCalcGetSkillNoEffectMask's mask, which is 0 for applicable heals`); the body call was merged automatically |
| 3 battle | `config/data_tables/data-tables-ai.md.in` | field `K_Cmd_PLAY_BATTLE_BANK_SE_8` -> `K_Cmd_PLAY_SPU_BSE_CUE_SLOT_8`; battle respelled the neighbouring handler rows | both |
| 4 engine | `src/Battle/btlUnit.c` (2 hunks) | battle `BTLUNIT_MODEL_CUE_HOLD` -> `BTLUNIT_MODEL_ENABLE_ANIM_CUES`; engine `runtimeData.cueState` -> `cueAndEffectState` (same statements) | both |
| 4 engine | `src/Event/mt_evtCustomEvent.c` (2 hunks) | field `work->skillIndex` -> `personaIndex`; engine `nmMesWindowReleaseCurrent` -> `nmMesWindowCloseCurrentAndReleaseRowText` (adjacent lines) | both |
| 4 engine | `src/Kosaka/Field/k_unit.c` | field `wpnAnimId` -> `savedWpnEffectLayer` (the late row, `K_FldUnit_RestorePcAttachmentEffectLayers`); engine `runtimeData.cueState.mode` -> `cueAndEffectState.effectLayer` (same statement) | both: `gFldUnitsPc[i].savedWpnEffectLayer[j] = ...runtimeData.cueAndEffectState.effectLayer;` |
| 4 engine | `src/Main/OpEd/op_root.c` (2 hunks) | main rewrote the `OPROOT_MODE_*` comments ("disc check task"); engine `gMcSlotScanDone` -> `gMcAllowBootCheckShortcuts` in the same comments and code | main's wording with engine's name |
| 4 engine | `src/datCalendar.c` | main `campD8SetSprite` -> `campD8DrawSpriteNode` in a comment; engine `kwlnDegreesWithinHalfTurn` -> `kwlnDegreesNotOver180` and its reworded gloss | both |
| 4 engine | `docs/matching-levers.md` | battle `btlUnitAnimPending` -> `btlUnitHasUsableAnimEntry`; engine `mdlCueIsStreamedOnly` -> `mdlSkipsEnemyCueLoad` (one line of a lesson text) | both |

The cross-batch one-token edits the batch notes warned about merged without a textual conflict and are consistent in the merged tree: `K_ABORT` / `K_Abort` -> `K_ABORT_STUB` / `K_AbortStub` (field) in `src/Script/scr*.c`, `kwln.c`, `kwlnTask.c`, `btlFormation.c`, `_frFont.c`; `gFldShadowFarScale` -> `gFloat0p001` (field) next to engine's `gFloat0p4`, `gFloat1p2`, `gFloat0p9`, `gFloat1p1`, `gFloat1p6`, `gFloat0p99` (all distinct, `name_dupes --gate` clean); `FclShopSlotItem::rankIndex`; `FLG_SUPPRESS_DATE_HUD` (main) in `battle.c`, `k_event.c`, `k_command.c`, `kwln.c`, `y_stparts.c`; the proto labels of `H_Pad_StartRumblePattern` (`k_command.c`) and `H_Chrdsp_RequestBust` (`fclMisc.c`) (`proto_names lint --gate`: 0 new).

### Registry and configuration

* `config/name_sources.txt`, `config/name_reviewed.txt`, `config/symbols_recovered.txt`: multiset merges as above. Same address, two rows (decided by hand; the loser is dropped from the registry, **never from the ledger**):
  * `0017bc20` (main renamed the function `datCanPcSkillTakeEffect` -> `datGetPcSkillNoEffectFlags`; battle only respelled its callee in the row's text) and `003068d0` (battle renamed `datCalcWouldSkillHaveEffect` -> `datCalcGetSkillNoEffectMask`; main only respelled the caller `datCanPcSkillTakeEffect` -> `datGetPcSkillNoEffectFlags` in the text): each batch's row for the function it renamed was kept, main's row now says `datCalcGetSkillNoEffectMask` in its evidence; the two prose-only rows were dropped.
  * `007caf24` (field renamed `gFldShadowFarScale` -> `gFloat0p001` with new evidence; engine only changed the text of the old row, `gFldShadowViewScale` -> `gFloat1p1`, its own rename): field's row kept.
  * `001fc230` `brDataHasUpcomingSkill` and `001fc3c0` `brDataGetNextSkillLevel` (battle rewrote the evidence, main changed members named in it): word-merged by `kmerge.py`.
  * `config/symbols_recovered.txt` (2,317 rows): ours added two, engine rewrote renamed symbols; no address has more than one name that it did not have at 608 (`_gp` / `_mips_gp0_value` and `RwStreamSkip` twice are the 608 rows).
* Generated pages from our side, regenerated at the end: five `docs/data-tables*.md` pages (1,288 rows, 4 updated), `docs/data/script-commands.tsv`, `docs/data/binding-summary.tsv` (`gen_script_commands.py` first, then `gen_binding_index.py --iso`: the disc-sites digest depends on the command names), `docs/readability.md`, `config/readability_baseline.json` (`--update --write-docs --enum-base 4c73ff43b3`: two totals fell (`fn_ph_refs` 1217 -> 1211, `prov_upstream_unreviewed` 2 -> 0), none rose), `docs/provisional-enums.md` (unchanged: no constant was promoted or tagged).

## Integration fixups (commit `1ae30b27`)

Found by three scans over the merged tree: (a) `stale609`: identifiers a batch removed from the whole tree that the merged tree still has (only generated pages, and one prose hit: `footstepStream` in `mt_sceneFunc.c`); (b) `fieldprose609.py`: `Struct.old` / `Struct::old` / `Struct->old` spellings, and old identifiers that no longer exist in code but are still in prose or registries; (c) `deadrules609.py`: `member:` / `names:` / `func:` selectors of `config/enum_rules.txt` and `tools/enum_sites.py` keyed on a renamed name.

* **`tools/enum_sites.py:1452`**: `BTL_EPL_FADES` listed `btlEplStepColorValueTargetFade`, which s16-engine renamed to `btlEplStepFieldLightPairFade`: the `btleplfade-*` rules silently stopped covering that function. Respelled; `enum_sites.py --check` stays at 954 families / 1,182 rules, 0 problems.
* **`config/enum_rules.txt`**: the rules `r5e1-voiceplayback-id` and `r5e1-voiceplayback-id-clear` select `member: idFlags`, which s16-battle renamed `navigatorLoadFlags` (the rules matched nothing since); both selectors and the two evidence texts now spell the new member.
* **Registry evidence text (`config/name_sources.txt`)** that still read the old member names the batches renamed (a batch renames its own rows' text only): `viewWidth / viewHeight` -> `viewOffsetX / viewOffsetY` (`datPsModelGetRecord`, which main's batch note flagged), `bossVoiceActionId/Target` -> `bossEventActionId/bossEventActionTurnCount` (`btlBossStartScriptProcedure`), `damageType` -> `skillElement` (`btlTargetResultReset`), `idBuffer` -> `navigatorBuffer`, `voiceFadeDuration` -> `boss1A6SpinPhase` (`btlBossVoiceScene1A6AttackStep`: the +0xb56 alias that batch added), `rewardAction` / `rewardRow` / `rewardPoints` -> `shuffleProfileIndex` / `shuffleProfileColumn` / `shuffleSpeedIndex`, `initialSkills(Count)` -> `workingSkills(Count)`, `unlockedSkill*` -> `upcomingSkill*` (six rows), `unlockedSkillIndex` / `unlockedSkillLevel` -> `furtherUpcomingSkillCount` / `nextSkillLevel` (`brpParamInit`), `preloadSlots` -> `supportRecordSlots`, `soundBank` -> `supportMessageSlotIndex` (four rows), `voiceMovie2` -> `perEfect2DrawTask` (six rows). Every substitution asserts its exact count.
* **Comments**: `BtlVoicePlayback.idFlags` (`battle.h`), `EvtSceneSource.pathBlocks` -> `slightBlocks` (`mt_evtNode.h`), the `FlashStripParameters.bottomU` / `.flip` and `topU` glosses in `mdlEffect.c` (`bottomV`, `useFullTextureWidth`, `topV`), `footstepStream + 1` -> `footstepCueSlotMinusOne + 1` (`mt_sceneFunc.c`).
* **`MT_Scene_IsResEnabled`** (known gap): main renamed the function `MT_Scene_IsResPaused` (`003b83a0`); field's `EvtMessageResState` comment in `include/Event/mt_evtMessage.h` still called it "inverted ... `MT_Scene_IsResEnabled`": now describes `MT_Scene_IsResPaused`.
* **`fclBankManager.c`** (main's batch note: "the `layer` local / comment that feeds `H_Chrdsp_RequestBust`"): the local `layer` and the two comments are `bustFileGroup` (`HChrdspWork.bustFileGroup`, s15-rev-main row `HChrdspWork.layer`); no code change.
* **`datCalc.c` stumble gloss** (main's row `EQUIP_EFFECT_STUMBLE_REDUCE_*` -> `EQUIP_EFFECT_STUMBLE_CHANCE_80/_50`: "conditional on reaching this roll, not per attack; correct generator and datCalc.c:4842"; the generator was done by main, the gloss by neither batch): the comment of `datCalcRollStumbleOnMiss` now says the effects replace the 70 / 100 threshold with 80 / 50 / 0, that enemies never have equipment effects, and that "Reduce Stumble (low)" actually raises a party member's chance.
* `viewWidth` / `viewHeight` (known gap): both copies are renamed in the merged tree (`DatPsModelRecord` by main, `FclMiscEffectRecord` by field) and the readers at `fclMisc.c:1944-45` read `record.viewOffsetX/Y`; only the registry text above was left.

Not touched, as before: `docs/matching-levers.md`, `docs/recovery_playbook.md`, `docs/tu_census.md`, `docs/naming.md`, `tests/` fixtures and `build/an earlier batch-recoveries.md` keep the names they used at the time (history), and `config/magic_accepted.txt:70` (`A:K_SceneDraw_DebugTextReturnNull:2`, the owner's accepted text).

## Rows no batch applied (commit `8eb6cbc5`)

* `FclShopPersonaSkill` -> `FclShopPersonaWeapon` (the struct type of `gFclShopPersonaWeapons`; the reviewer's note on row `007cd8e8,007cd8ec,fclShopFindPersonaSkill,FclShopPersonaSkill+0x02`: "FclShopPersonaWeapon would align type"; s16-field applied the two data symbols, the function and `weaponId` and said it left the type). Four occurrences in `fclShopTypes.h` and `fclShopMisc.c`, collision check clean, no registry row; the data-tables page follows from the regeneration. Orpheus (`d0a3ddbb3`) has no hit.
* No other row: every `ACCEPT-HIGH` / `EDIT` row of the four sheets is applied at its own batch's tip (below), and the one row that crosses a batch boundary (`001ce880;FldUnit.wpnAnimId`, the late row at the end of `s15-rev-engine.tsv`) was applied by s16-field.

## Coverage check (<worktree>{battle,field,main,engine}.tsv`)

Tool: `coverage609.py` (not committed; the result table is committed as `docs/notes/integ609-coverage.tsv`, one line per renamed identifier pair). For each row the auditor's `current` names (`s15-audit-<P>.tsv`) are zipped with the reviewer's `final_name`; a pair is OK when the final name is present in code (comments and strings stripped) and the old name is gone from code, from the keys of `name_sources.txt` / `enum_sources.txt`, and, for members, from the candidate structs (the struct is read from the key, and the check is made on the parsed struct bodies, so a generic old name like `state` that other structs keep is not a false hit); the registry must name the address with the final name. Replayed on the merged tree and on each batch tip.

| Sheet | Rows | ACCEPT-HIGH | EDIT | COMMENT-ONLY | REJECT | Applied at the sheet's own batch tip | Applied on the merged tree |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `s15-rev-battle` | 152 | 109 | 11 | 32 | 0 | 152 | 152 |
| `s15-rev-field` | 138 | 92 | 9 | 36 | 1 | 137 (+ the REJECT skipped) | 137 |
| `s15-rev-main` | 106 | 71 | 10 | 25 | 0 | 106 | 106 |
| `s15-rev-engine` | 244 (243 + the late field row) | 151 | 10 | 83 | 0 | 243 (the late row at the field batch's tip) | 244 |
| **Total** | **640** | **423** | **40** | **176** | **1** | | **639 of 639 reviewed rows** |

By identifier pair (1,117 pairs, grouped rows split): 857 OK (renamed: final present, old gone), 240 SAME (COMMENT-ONLY and unchanged-name rows: the identifier exists), 6 SITE (use-site rows: `btlUnit.c` `CHAR_LOSS_GIANT` -> `PERSONA_CERBERUS` at that one site, five `K_Fldrc_DrawOpaque` / payload use-site aliases: the final is in place and the old constant or member stays elsewhere by design), 6 SWAP (the `FlashEvolvingRadialParticle` / `FlashEvolvingRadialConfig` angular/vertical permutation: both names present, the row is a swap), 6 NOTE, 1 DEVIATION, 1 SKIP (the REJECT). **0 MISSING, 0 STALE.**

* **Every row of the four sheets is applied at its own batch's tip** (replayed with the same tool on `git archive` trees of the four batch tips: battle 152/152, field 137/137, main 106/106, engine 243/243; the late engine-sheet row at the field tip); none is complete only by the merge, none was applied by two batches.
* Rows applied where another batch might also have touched the name: `SKILL_FUSION_RANGE_END` (battle, owner of `include/GameIds`), `EQUIP_EFFECT_STUMBLE_CHANCE_80/_50` (main, used in battle's `datCalc.c`: both present), `FLG_SUPPRESS_DATE_HUD` (main, used in four other batches' files), `K_Cmd_PLAY_SPU_BSE_CUE_SLOT_8` (field, table row regenerated), `MT_Scene_IsResPaused` (main) and `wasPaused` (field) together in `mt_evtMessage.c`.
* The six NOTE rows (checked by hand): `BtlUnit.targetRot;BtlUnitPacketRotate.rot` (the tool sees an unrelated member `rot` of `BtlUnit`; `targetPos` / `turnTargetPos` are in place), `Y_UNIT_WORK_FIELDS.mode` (another struct in `y_misc_internal.h` has its own `mode` at 0x250; the macro member is `followerModeOrEnemyIndex`), `HCDVD_READ_FINALIZING;HCDVD_READ_COMPLETE.poll` (two pairs: the row renames only the ADXF poll-result uses, `HCDVD_ADXF_POLL_FINISH` / `_REQUEUE`; the request-state constants keep their names, s16-engine r28), `AfPack.timing;AfPackTiming.start;AfPackTiming.end` (two pairs: the type `AfPackTiming` no longer exists; `firstHelperKey` / `secondHelperKey` are members of `AfPackEndpointKeys` / `AfPackSectionRecord`).
* **Deviation from the reviewer's spelling (1):** `EvtMessageCard+0x18` `depth` -> `rotationDegrees` (s15-rev-field): the member was already `rotationZDegrees` at the 608 base (an earlier batch applied a better name); not renamed again (s16-field notes). Other batch-documented deviations: `Battle.voiceFade*` is the CONDITIONAL row 64 (done with the three 1A6 aliases), row 134 `btlCommandIsMovement` -> `btlSkillAllowsPersonaApproach` keeps the retail alias `func_002d63b0` separate in `btlAction.c`, and the row `EvtCustomHolyHogoWork+0x38` is the one REJECT.
* **Comment-only text is not machine-checkable.** The batch-line check below proves that every comment line a batch wrote is in the merged tree; what the batches themselves say they did not write is listed under "Batch-reported leftovers".

## Batch-line check

For each batch: every non-blank line the batch added against `4c73ff43b3` (all files except generated docs and batch notes) must appear verbatim in the merged tree, per file, as a multiset (`lanecheck609.py`, run on the tree before the notes commit).

| Batch | Added lines | Not verbatim |
| --- | ---: | ---: |
| s16-battle | 2,002 | 7 |
| s16-field | 1,520 | 8 |
| s16-main | 1,626 | 14 |
| s16-engine | 1,989 | 8 |

Every one of the 37 is accounted for: lines where another batch renamed a token of the same line (`h_permixefcHasBtlEscEfectReachedHoldFrame(gBtl->battleEffectDrawTask)`, `H_Cursor_GetShouldDrawPtr(work->slots.panelHandles[i])`, `wasPaused = MT_Scene_IsResPaused(...)` x2, `savedWpnEffectLayer[j] = ...cueAndEffectState.effectLayer`, the four `op_root.c` comment lines (two per batch) with `gMcAllowBootCheckShortcuts`, the `g_data_2.c` comment x2, `footstepCueSlotMinusOne`), registry rows replaced by the other batch's row or word-merged (`0017bc20`, `003068d0`, `007caf24`, `001fc230`, `001fc3c0`: above), registry text respelled by the fixup commit (`sflDataGetRewardRows`, the `enum_rules.txt` `idFlags` evidence), `mdlEffect.c` glosses respelled by the fixup commit (3), `FclShopPersonaSkill` (2 lines, the type rename), the `mt_evtMessage.h` getter comment, and the digests of `docs/data/binding-summary.tsv` (4, one per batch but battle).

## Regenerated once from the merged tree

1. `tools/provisional.py enums` -> `docs/provisional-enums.md`: up to date (no change).
2. `tools/gen_data_tables_doc.py` -> five pages, 1,288 rows, 4 updated.
3. `tools/gen_script_commands.py --iso`, then `tools/gen_binding_index.py --iso` (919 slots, 38 value joins) and `tools/gen_modder_joins.py --check --iso` (367 disc rows): `script-commands.tsv` and `binding-summary.tsv` changed.
4. `tools/readability.py --update --write-docs --enum-base 4c73ff43b3 -j4`: it did not refuse; two totals fell (`fn_ph_refs` 1,217 -> 1,211, `prov_upstream_unreviewed` 2 -> 0).

## Batch-reported leftovers (not applied by any batch; comment text, not names)

* **s16-battle**: comment prose in function bodies and file-local comments that the review cites by line (`btlPacket.c`, `btlAIScript.c`, `btlEffect.c`, `btlFormation.c`, `btlUnit.c`, `btlSupport.c`, `btlEfficacy.c`, `btlTarget.c`, `btlCamera.c`, `btlMain.c`, `btlVoice.c`, `battle.c`, `br_root.c`, `brp_*.c`, `sfl_*.c`, bsa / bcm / bp prose), the `BTLUNIT_ANIM_FLAG_HOLD_END` and `btlUnitUpdateIdleAnimFromStatus` body comments, three local-variable / parameter renames that no tool covers (`childKey`, `requireOrder`, `hasLeader`, `personaId`/MixRaid locals, `level`/`countArg`, `commandId` -> `skillId` parameters of `btlSkillGetPersonaAnimAndPlacementKind` / `btlSkillAllowsPersonaApproach`, the `element` parameter of `btlAICommandNomalCheckIgnoreKarn`). The registry-reason prose of the rows that mention renamed members is done here (fixup commit above).
* **s16-field**: `EVT_CARD_PHASE_ADVANCE_TO_SLIDE_OUT` (stale wording, flagged by the reviewer for a separate pass), the `EvtCustomHolyHogoWork+0x38` REJECT, `config/magic_accepted.txt:70` (owner's accepted text).
* **s16-main**: `fclBankManager.c` `layer` (done here), `datCalc.c` stumble gloss (done here), `datCalcWouldSkillHaveEffect` comment (battle: done), `include/GameIds/equipEffectIds.h` carries names only (the retail help text still says "Reduce Stumble").
* **s16-engine**: local-variable renames that rows mention in their notes (`vertexCount` / `indexCount` locals of the multipart block constructor, the `alphas` local of the ribbon helper) and "update local ... if appropriate" suggestions; per-row prose in the generated docs follows the generators.

## Gates on the merged tree

Epyc, `p3decomp-ci` container, four CPUs, 13 Dec 2026 01:55 to 02:22 UTC (`build/batch.sh` = the integ608 gate script with `merged608.json`, `eol_check 4c73ff43b3` and `gen_game_ids --check --iso` added), on tip `eb9f5495` (the notes commit that follows is the only later one, plus the coverage table it commits). `configure.py --force-split` succeeded. The earlier full verify on the merged tree (before the fixups and the regeneration, `build/v1.sh`) gave the same result.

* Full `verify.py` rc 0 against `merged608.json` (SHA-256 `708f65ac8b64acac42f7c230a7cd23a54feae6670f142401bd29ce45bcc688c6`, the copy from the main PC): 14,049 rows on both sides, identical sets; **0 rows differ** in status, normalized diff, object size, window, first differences or compiler (my comparator), and `report_cmp.py` prints `differences: 0`; 10,247 MATCH / 3,800 NONMATCHING / 2 STUB, first party 8,238 MATCH / 7 NONMATCHING, 0 COMPILE_ERROR. 247 verify rows differ in name (the function and data renames).
* `reloc_audit --gate`: 55,591 call relocations compared, 0 wrong, 2 unresolved skipped. Full `ninja`: `SLUS_216.21 sha1 3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb OK`, loadable image `9203646d9aa48ff24eb4ba4b328b02df468a9483 OK`; `link_report` shows only the three known external-symbol notes; `progress.py --check-dir progress --readme README.md`: consistent (99.79 %, 8,238 of 8,245; whole executable 74.80 %).
* `provisional.py check`: 10 functions/data, 13 fields, 1 constant, 0 problems; `enums --check` up to date; `enum_sites.py --check`: 954 families, 1,182 rules, 488 Python rules, 0 problems, 0 warnings.
* `readability.py --gate -j4`: no count above the baseline (unit-level owner-drift warnings only). `name_audit`, `name_dupes`, `name_truth` (the same 5 on the debt list), `return_audit` (0 new), `defuse_check` (0 conflicts, 0 stale) all `--gate`: pass. `plausibility_audit --gate --callcast --unions --unions2 --puns --launder --pragmas --rwslots --argcast`: zero findings in every sub-gate. `proto_names lint --gate`: 422 on the baseline, 0 new (the two proto labels in `k_command.c` / `fclMisc.c` agree). `proto_conflicts --gate --lint`: pass (its `protos_lint` baseline reports one unit below its count: a ratchet that may be written down, not a failure). `eol_check 4c73ff43b3`: 352 changed files, 0 wrong. `gen_data_tables_doc`, `gen_binding_index --iso`, `gen_modder_joins --iso`, `gen_script_commands`, `gen_game_ids --iso` all `--check`: clean.
* `ninja protos lint literals data reloc defuse`: pass (literal audit 5,876 distinct literals, 0 mismatches; data audit 367 tables, 0 problems; decomp_lint 590 files, 0 findings).
* **`pytest -q tests` (full): 1,733 passed, 4 skipped, 31 subtests passed (8 min 58 s)**, including `test_enum_sites.py` with the `btleplfade` rules respelled and `test_gen_data_tables_doc`.

Not run here (the parent's train gate does them): progress snapshot refresh, linked-image release checks, publication.


## Orpheus references (union of the four batches; private Orpheus `origin/main` d0a3ddbb3)

The two integration-only changes are not in Orpheus: `FclShopPersonaSkill` (the type rename of commit `8eb6cbc5`) has no `git grep -w` hit on `origin/main`, and the fixup commit's respellings are prose, registry text, a decomp tool rule and a local variable. Each batch's section follows verbatim (entries repeat where two batches renamed names that Orpheus spells in the same files, mostly `tools/p3/data/twinmap.tsv`, `tools/mipsdiff/sigs.txt` and `tools/p3/oracle/fields.json`). **Code dependencies that must follow in the Orpheus repin** (a repin that skips them breaks the port or the oracle):

* port-placed statics and data symbols bound by name: `config/port_symbols_statics.txt` (`sBtlUnitNullifyScale` -> `sBtlUnitShakeDecay`, `sIsDead` -> `sTartarusHeroDeathHandled`, `sRushRaster` -> `sRushTexture`, `sRDataPort1` -> `sPadReportBuffer`, `sFclShopDateNumber` -> `sFclShopDecimalFormat`), `config/port_symbols_manual.txt` (`gFclShopPersonaSkills` / `...SkillCount` -> `gFclShopPersonaWeapons` / `...WeaponCount`; `sSfdCueTable` -> `sSndAllocatorRecords`, `sSfdDecodeSlots` -> `sSndBankSlots`, `gSfdUnusedWord` -> `gSndCue6ActiveAlias`), `src/platform/kernel_heap.c` (`gHeapAllocCount` -> `gHeapAllocSlotCount`);
* the oracle keys struct + member: regenerate `tools/p3/oracle/fields.json` with `gen_fields.py` (every batch), `tools/p3/oracle/btl_state.py:77` (`formResult`), the `FLG_COND_HELP_*` / `FLG_HERO_DIED` keys (main);
* name tables keyed by function name: `tools/p3/data/twinmap.tsv`, `tools/mipsdiff/sigs.txt`, `tools/p3/data/override_map.tsv`, `config/port0_views.tsv` (`H_Cursor_GetShouldDraw` -> `H_Cursor_GetShouldDrawPtr`, `nmCmdListSetExitCallback`, `nmMesWindowReleaseCurrent`), `overrides/00155830.c` (`campD8SetSprite` / `campD8SubmitSprite`), `overrides/004b78b0.c` (`mdlReleaseBlendTrack`), `config/mirror_fixes*.txt` (source-text keys: `ctl->totalDist`, `angleStep`, `cueState`, `motionData`, `trackAnim`, `exitCallback`, `effBlurFilterAllocSlotsSmall`), `config/mirror_zero_init.txt` (`indexCount`, `vertexCount`).

### s16-battle: Orpheus references

Identifiers renamed here that Orpheus spells; generic words (`frame`, `state`, `text`, `value`, `slot`, `mode`, `table`, `command`, `action`, `param`, `message`, `active`, `date`, `voice`, `points`, `variant`, `direction`, `pan`, `ailment`, `actor`, `speed`, `age`, `cue`, `rot`, `sentinel`, `bonus`, `experience`, `rand`, `target`, `result`) give only prose/other-struct hits and are omitted.

* **Code dependencies** (the port places or keys these by name): `config/port_symbols_statics.txt`: `sBtlUnitNullifyScale` -> `sBtlUnitShakeDecay`, `sIsDead` -> `sTartarusHeroDeathHandled`, `sRushRaster` -> `sRushTexture` (the three statics at 0x007cae10, 0x007ce3f0, 0x007ce3a8). `tools/p3/oracle/fields.json` (struct + field name keys of the state diff) and `tools/p3/oracle/btl_state.py:77` (`formResult`): `BtlAction.rand` is not listed there but `commandTimer` -> `commandErrorDelay`, `roundUpTarget` -> `roundUpVoiceLead`, `passiveSkillsFlags` -> `pendingRecoveryPassiveFlags`, `winWaitFrames`/`winAnimFrame` -> `winInputDelayFrames`/`winAnimFrameCount`, `damageType` -> `skillElement`, `otherStatusFlags` -> `clearStatusFlags`, `fadeTarget`/`fadeStart` -> `statusFadeFrom`/`statusFadeTo`, `targetRot` -> `turnTargetPos` (two entries), `blendFrameCount` (`BtlUnitPacketBackstep`) -> `stepTimeDivisor`, `bossFlag` -> `bossStateValue`, `bossVoiceActionId`/`bossVoiceActionTarget` -> `bossEventActionId`/`bossEventActionTurnCount`, `preloadTarget`/`preloadCharId`/`preloadSlots`/`soundBank`/`formResult` -> `analyzeTargetUnitId`/`analyzeTargetCharId`/`supportRecordSlots`/`supportMessageSlotIndex`/`aliveEnemyCountAtPlacement`, `voiceMovie`/`voiceMovie2` -> `battleEffectDrawTask`/`perEfect2DrawTask`, `idBank`/`idFlags`/`idBuffer` -> `navigatorBank`/`navigatorLoadFlags`/`navigatorBuffer`.
* **Name tables keyed by function name** (twin map and signature lists; renamed spellings must be re-keyed there): `tools/p3/data/twinmap.tsv` and `tools/mipsdiff/sigs.txt` hold, among others, `datPersonaGetRow`, `btlCameraIsEnabled`/`btlCameraResetWork`/`btlCameraClampOffsetToLimit`, `btlCreateTimingPacket`, `btlFormation{CopyDefault,ResetState,SetSlot,CurrentEntry,EntrySetSelected,EntryCopySelected,InitTurnPacket,CreateTurnPacket,DestroyTurnPacket,PlaceStep}`, `btlTarget{ClearWork,CreateActionPacket,CreateRecordPacket,CreateSimplePacket,CreateTargetPacket,SimpleCommand,StatePacketUpdate}`, `btlSoundCreateCueQueuePacket`, `btlVoiceCreateIdPacket`, `btlUnit{CreateResNullifiedAnimPacket,InitResNullifiedAnimPacket,DestroyResNullifiedAnimPacket,UpdateResNullifiedAnimPacket,IsModelShown,IsPlayingIdleAnim}`, `btlScriptIsSideUnit{Hit,Landed,Critical}Flagged`, `btlAICommand{NomalCheckNoGate,PickWeakCandidate(Gated),PickNormalCandidate{Gated,Alt},ScriptCollectSkills,ScriptHasCommandOfType,ScriptSpawnChild}`, `btlBossUnitsSameGenus`, `btlGetBossFlag`, `btlGetPreloadTarget`, `btlPacket{DestroyAll,FindFirstByActionUID,RequestDestroyAutoDestroy}`, `brpParam{GetEntry,ReadWord1,ReadWord4}`, `btlCommand{GetPlacementCategory,IsMovement}` (code-name column of the Orpheus twin map; the map's "game" name is the Orpheus side and is unaffected).
* Prose/docs: `docs/p3/bug-classes.md` (`btlPacketFindFirstByActionUID`, `btlPacketFindWaitingByUid`, `btlVoiceIsActionStartEventRunning`), `docs/porting.md:368` (`btlPacketFindFirstByActionUID`), `docs/p3/ORACLE.md:271` (`preloadSlots[2]`), `docs/platform/crt_callers.tsv` (`btlCameraClampOffsetToLimit`, `btlCameraResetWork`), `src/platform/pad/input_script.c:1515` (comment, `opTitleIsReady`).
* No constant, macro, enum or type of this batch appears in Orpheus code.

### s16-field: Orpheus references

Renamed decomp identifiers that Orpheus mentions (the decomp-name -> port-name maps must be updated when Orpheus next moves its decomp submodule):

* `config/port_symbols_manual.txt:84-85`: `gFclShopPersonaSkills` -> `gFclShopPersonaWeapons`, `gFclShopPersonaSkillCount` -> `gFclShopPersonaWeaponCount` (data symbols the port binds by name).
* `config/port_symbols_statics.txt:66` and `config/printf_formats.tsv:48`: `sFclShopDateNumber` -> `sFclShopDecimalFormat`.
* `config/mirror_fixes.txt:25-26`: source-text keys of `src/Kosaka/Field/k_fldFrame.c` contain `ctl->totalDist` (now `ctl->requestedDistTotal`): the mirror fix will stop matching until re-keyed.
* `tools/mipsdiff/sigs.txt`: `evtMenuClearSlots`, `evtCustomEventReleaseRes`, `yTimeLimitStartRowTransition`, `yTimeLimitMoveGridCursor`, `yTimeLimitUpdateInput`, `yTimeLimitDrawIdlePulse`, `yTimeLimitDrawButton`, `yTimeLimitReset`.
* `tools/p3/data/twinmap.tsv`: `K_Cmd_SET_CAMERA_FOCUS`, `K_FldDungeon_RequestBlockScript`, `Cmd_SetResourceValueByte`, `K_Cmd_REVIVE_FROM_DOWN`, `evtMenuClearSlots`, `evtSlotTableIdle`, `evtCustomEventReleaseRes`, `yTimeLimit*` (as above), `AfPackHasEntries`.
* `tools/p3/oracle/fields.json:6539`: the `wpnAnimId` member (now `FldUnit.savedWpnEffectLayer`); the oracle file is keyed by member name and must be re-keyed if regenerated (the other renamed members have generic names: `text`, `scale`, `mode`, `index`, `slot`, `skill`, `type`, `id` ...: not searched).
* Prose only: `docs/p3/M3-REPORT.md:447` (`yTimeLimitUpdateInput`, `yTimeLimitMoveGridCursor`), `docs/p3/FRAMERATE.md:85` (`totalDist`), `docs/decomp_followups.md:615-621`, `docs/p3/bug-classes.md:72,691,698` (`gFclShopPersonaSkills`), `docs/platform/crt_callers.tsv` (`yTimeLimitReset`, `yTimeLimitUpdateInput`), `docs/retail_untaken_paths.md:44`.

### s16-main: Orpheus references

Code or keyed data that must follow in the repin:
* `src/platform/dt.c`, `config/mirror_fixes.txt`, `config/p3_literals.tsv`, `UPSTREAM.md`: mention the struct `HPad` only; `appliedActuator0/1` itself does not occur (`git grep -w appliedActuator0` is empty).
* `overrides/00155830.c`: `campD8SetSprite` x2 (-> `campD8DrawSpriteNode`) and `campD8SubmitSprite` x2 (-> `campD8FreeSpriteNode`); `docs/p3/WIDESCREEN-ROWS.tsv` / `WIDESCREEN.md` spell `campD8SetSprite` too.
* `config/widescreen_sites.tsv:9` and `docs/p3/WIDESCREEN-ROWS.tsv` (rows 13-18) / `WIDESCREEN.md:65`: the member `layerWidth` / `layerHeight` of the bust-up work (`HChrdspWork.layerScaleX/Y`; the row key text is a description, the site addresses are unchanged).
* `config/port_symbols_statics.txt:127`: `sRDataPort1` (-> `sPadReportBuffer`).
* `config/port0_views.tsv:66`: `H_Cursor_GetShouldDraw` (-> `H_Cursor_GetShouldDrawPtr`; the row's view prototype is the pointer-returning form).
* `tools/p3/oracle/fields.json`: `FLG_COND_HELP_SICK_TO_GOOD`, `FLG_COND_HELP_TIRED_TO_GOOD`, `FLG_COND_HELP_GOOD_TO_GREAT`, `FLG_COND_HELP_GREAT_TO_GOOD`, `FLG_HERO_DIED` (also `docs/p3/INPUT-SCRIPTS.md`, `tools/p3/routes/README.md`, `tools/p3/routes/lib/w4_system_title.route`).
* `tools/p3/data/twinmap.tsv` (function names): `datSetLevel`, `datSetExp`, `datGetEquippedPersona` (x3), `MT_Scene_IsResEnabled`, `MT_Scene_SetResActive`, `MT_Scene_SetResActiveById`, `MT_Scene_SetResMotionSlot`, `MT_Scene_GetCurveSegmentLength`, `scrCommand_SCR_KILL_SYNC`, `opFadeStart`, `sflCardSetNodePos`, `frFontEnableList`, `itfMesListEnableVisible`, `H_Fade_IsFadeOutDone`, `H_Cursor_GetShouldDraw`, `H_Pad_UpdateFaceButtonRepeat`, `campD8SetSprite`; `tools/mipsdiff/sigs.txt`: `MT_Scene_IsResEnabled`, `MT_Scene_SetResMotionSlot`, `MT_Scene_GetCurveSegmentLength`, `frFontEnableList`, `itfMesListEnableVisible`.
* Prose only: `config/bounds_ledger.tsv`, `docs/p3/bug-classes.md`, `docs/decomp_followups.md` (`totalPersonaCount`, `totalCountDigits` of `SflPselWork` -> `stockCapacity`, `stockCapacityDigits`), `UPSTREAM.md` (`nonPersona*`), `docs/p3/INPUT-SCRIPTS.md` (`McWindowWork.listTask`), `config/mirror_zero_init.txt` (struct name only).
* The oracle keys members by struct + member (`gen_fields.py`): the distinctive old member names (`cursorIndex`, `rootNodes`, `rootCount`, `initialSkills`, `unlockedSkills`, `flushCount`, `personaIdx`, `drawIdWord`, `pendingCount`, `currentHeight`, `targetType`, `appliedActuator0`, ...) do not occur in Orpheus (`git grep -w` is empty); `viewWidth`/`viewHeight`, `character`, `labels`, `shown`, `extent`, `dimensions`, `glyphs` match unrelated Orpheus identifiers (Android pad code, movie player, docs).

### s16-engine: Orpheus references

`git grep -w -F` of the specific old identifiers on the private Orpheus `origin/main` (`d0a3ddbb3`), excluding `parked/p4`, `third_party` and `*.md`; generic member names (`count`, `width`, `mode`, `left`, ...) are not attributable by text and were not searched. Orpheus must follow these names in its next decomp bump (old name | files x hits; mostly `tools/mipsdiff/sigs.txt`, `tools/p3/data/twinmap.tsv`, `config/mirror_fixes*.txt`, `config/port_symbols_manual.txt`):

* FallingFunnelWindInitEntries | docs/platform/crt_callers.tsv x1, tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* FlashEvolvingRadialEmitQuads | docs/platform/crt_callers.tsv x2, tools/mipsdiff/sigs.txt x2, tools/p3/data/override_map.tsv x2, tools/p3/data/twinmap.tsv x2
* FlashRadialEmitQuads | docs/platform/crt_callers.tsv x2, tools/gen_port.py x1, tools/mipsdiff/sigs.txt x2, tools/p3/data/override_map.tsv x2, tools/p3/data/twinmap.tsv x2
* GeometryBlockSetTextureFromHandle | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* ObjectParticleShareClump | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* ParticleSetAuxResource | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* ParticleSetLinkedGroup | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* ParticleSetMaterialSlot | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* ParticleSetTextureFromHandle | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* RingRebuildCircleScaled | docs/platform/crt_callers.tsv x3, tools/mipsdiff/sigs.txt x2, tools/p3/data/override_map.tsv x2, tools/p3/data/twinmap.tsv x2
* RingScaledCircleUpdateColor | tools/p3/data/override_map.tsv x2
* RingUpdateLineSegment | tools/mipsdiff/sigs.txt x2, tools/p3/data/override_map.tsv x2, tools/p3/data/twinmap.tsv x2
* RingWriteLineColour | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* SpiralWindInitEntries | docs/platform/crt_callers.tsv x1, tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* ThunderBoltWriteRows | docs/platform/crt_callers.tsv x1, tools/mipsdiff/sigs.txt x2, tools/p3/data/override_map.tsv x2, tools/p3/data/twinmap.tsv x2
* ThunderOrbitBoltWriteRows | docs/platform/crt_callers.tsv x1, tools/mipsdiff/sigs.txt x2, tools/p3/data/override_map.tsv x2, tools/p3/data/twinmap.tsv x2
* ThunderPaddedGeometryDestroy | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* ThunderPairedWriteRows | docs/platform/crt_callers.tsv x1, tools/mipsdiff/sigs.txt x2, tools/p3/data/override_map.tsv x2, tools/p3/data/twinmap.tsv x2
* angleStep | config/mirror_fixes.txt x2
* blendTrack | tools/p3/oracle/fields.json x2
* btlEplAllocColorValueTarget | docs/platform/crt_callers.tsv x1, tools/p3/data/twinmap.tsv x2
* btlEplFreeColorValueTarget | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* btlEplFreeIdHandle | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* btlEplFreeWideIdHandle | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* btlEplFreeZeroedIdHandle | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* btlEplNewIdHandle | docs/platform/crt_callers.tsv x1, tools/p3/data/twinmap.tsv x2
* btlEplNewIdHandleFromUnit | docs/platform/crt_callers.tsv x1, tools/p3/data/twinmap.tsv x2
* btlEplNewWideIdHandle | docs/platform/crt_callers.tsv x1, tools/p3/data/twinmap.tsv x2
* btlEplNewWideIdHandleFromUnit | docs/platform/crt_callers.tsv x1, tools/p3/data/twinmap.tsv x2
* btlEplNewZeroedIdHandle | docs/platform/crt_callers.tsv x1, tools/p3/data/twinmap.tsv x2
* btlEplNewZeroedIdHandleFromUnit | docs/platform/crt_callers.tsv x1, tools/p3/data/twinmap.tsv x2
* btlEplStepColorValueTargetFade | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* cueState | config/mirror_fixes.txt x1
* effBlurFilterAllocSlotsSmall | config/mirror_fixes_late.txt x1, docs/platform/crt_callers.tsv x1, tools/p3/data/twinmap.tsv x2
* effBlurFilterFreeSlotsSmall | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* effBlurFilterSubmitZeroTimerSlotsChecked | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* exitCallback | config/mirror_fixes_late.txt x1, tools/p3/audit_indirect.py x2, tools/p3/callshape.py x8, tools/p3/check_abi.py x2
* fmGslContFreeNode | tools/p3/data/twinmap.tsv x2
* gHeapAllocCount | src/platform/kernel_heap.c x2
* identityMat | tools/p3/oracle/fields.json x2
* indexCount | config/mirror_zero_init.txt x1
* mdlAnimLoopRewind | tools/p3/data/twinmap.tsv x2
* mdlDoubleAtomicEntryW | tools/p3/data/twinmap.tsv x2
* mdlEffectCloneHelperInstance | docs/platform/crt_callers.tsv x1, tools/p3/data/twinmap.tsv x2
* mdlEffectCopyRecord | docs/platform/crt_callers.tsv x1, tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* mdlEffectEvalSubPose | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* mdlEffectFindNodeById | tools/p3/data/twinmap.tsv x2
* mdlEffectInitParticleState | docs/p3/override-failed.tsv x1, docs/platform/crt_callers.tsv x1, tools/mipsdiff/sigs.txt x2, tools/p3/data/override_map.tsv x2, tools/p3/data/twinmap.tsv x2
* mdlEffectResetEmitterTicks | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x4
* mdlEffectSetAllColors | tools/p3/data/twinmap.tsv x2
* mdlMatAnimApplyScaled | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* mdlMatAnimApplyWithPivot | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* mdlMatAnimCountAtomicMatch | docs/platform/crt_callers.tsv x1, tools/p3/data/twinmap.tsv x2
* mdlMatAnimCountClumpMatches | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* mdlMatAnimFlagMatchedAtomic | tools/p3/data/twinmap.tsv x2
* mdlReleaseAnimEntryTable | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* mdlReleaseBlendTrack | overrides/004b78b0.c x1, tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* mdlSetObjectHeaderValue | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* mdlSetWrapperValue | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* mdlSetupAtomicMatFX | tools/p3/data/twinmap.tsv x2
* mdlSetupMatFXMaterials | tools/p3/data/twinmap.tsv x2
* motionData | config/mirror_fixes.txt x1, tools/p3/oracle/fields.json x2
* nmCmdListSetExitCallback | config/port0_views.tsv x1
* nmMesWindowReleaseCurrent | config/port0_views.tsv x1, tools/p3/data/twinmap.tsv x2
* sSfdCueTable | config/bounds_ledger.tsv x2, config/port_symbols_manual.txt x3, tools/p3/audit_statics_xunit.py x2
* sSfdDecodeSlots | config/port_symbols_manual.txt x2
* shadowLightBlend | tools/p3/oracle/fields.json x2
* shadowLightMaxAngle | tools/p3/oracle/fields.json x2
* timeCopy | tools/p3/oracle/fields.json x2
* tmxImageWriteCallback | tools/p3/data/twinmap.tsv x2
* trackAnim | config/mirror_fixes.txt x1, tools/p3/oracle/fields.json x2
* vertexCount | config/mirror_zero_init.txt x1, src/render/p4gl.h x1, src/render/p4gl_im2d.c x4

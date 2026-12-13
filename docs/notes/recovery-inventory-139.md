# Recovery inventory 139: s17-gameplay: comment / prose / local-name sweep (Battle, Main/Battle, Kosaka, Yajima, Event)

on a work branch (`8c2740cc8e`), epyc checkout `~/p3decomp/s17-gameplay` (p3decomp-ci container). had not turned green when this ran (`gate-last-green` said 608), so every verification is against the baseline report (the integ609 notes show the merged tree is status-identical to it). Scope: `src/Battle`, `src/Main/Battle`, `src/Kosaka`, `src/Yajima`, `src/Event` and their headers under `include/`, plus the registry prose of the rows defined there.

Nothing but comments, parameter names, scope-local variable names and registry text changed. No global symbol, struct member, constant, type or layout was renamed; no `.c` statement was touched except the replaced identifier inside the function it is local to. Full verify is status-identical (below).

## How the work list was built

* Inputs read: the "not applied" / "left" / "skipped" lists of `s14-{battle,field,ui,engine}`, `s16-{battle,field,main,engine}`, `integ608` and `integ609` notes; the reviewer sheets `s15-rev-{battle,field,main,engine}.tsv` (COMMENT-ONLY rows and the prose / local / parameter requests in the notes column), `s14-hirev.tsv` and `s13-runqrev.tsv`. Rows were assigned to this batch by the file that defines the key (function marker, struct header, constant header).
* `s16-field` and `s16-engine` had already applied every COMMENT-ONLY row of their sheets (their notes say so), and `s16-battle` had applied the header comments of its COMMENT-ONLY rows, so the open part of this batch is the Battle **function-body prose**, the **local and parameter renames** that no tool covers, and **stale spellings of renamed members** inside comments and registry text.
* To find the stale spellings mechanically: every identifier replaced between (`634a5dcf2a`) and this base was collected from `git diff --word-diff` of `src` and `include` (1,929 old -> new pairs), the specific ones (camelCase / underscore, not a generic word) were searched in the comments and registry lines of this batch's files, and each hit was read against the code before it was changed. Generic member names (`skillId`, `personaId`, `startX`, ...) that are still valid names of other structs were left.

## Local and parameter renames (scope-local, MATCH unchanged)

Each is a rename inside one function (`tools`-free: a small word-boundary rename limited to the function extent, never after `.` or `->`) plus the prototypes that spell the parameter, so `proto_names lint` agrees (its baseline fell by one).

| function | old -> new | review row |
| --- | --- | --- |
| `btlUnitCreateBackstepPacket` | `blendFrameCount` -> `stepTimeDivisor` (+ `btlUnit.h`) | s15-rev-battle 132 |
| `btlUnitCreateRotatePacket` | `rot` -> `targetPos` (+ header; the doc comment now says "face the world position") | 124 |
| `btlUnitCreateReturnToIdleAnimPacket`, `btlUnitUpdateReturnToIdleAnimPacket` | `frame` -> `blendFrameCount` (+ header; the packet-struct comment said "frame to start from") | 131 |
| `btlSkillGetPersonaAnimAndPlacementKind` | `commandId` -> `skillId` (+ `btlAction.h`; the gloss was rewritten) | 133 |
| `btlSkillAllowsPersonaApproach` | `commandId` -> `skillId`, `third` -> `paired` (header said `allowMove`; both now `paired`; the proto_names baseline line for it is gone) | 133 |
| `btlCond_MYNOMAL`, `btlAICommandNomalCheckIgnoreKarn` | `skillId` -> `element` (+ `btlAICommand.h`) | 57 |
| `btlAICommandSelectCandidates` | `requireFlag` / `requireActive` / `requireOrder` -> `requireDown` / `requireKnownWeakness` / `requireAttackAgainstCandidate` | 55 |
| `btlAICommandScriptInitPersonaAndSetCommand` | `childKey` -> `personaId` | 54 |
| `btlAICommandScriptPickAttackSkill` | `unit`, `selector`, `actionId`, `mode` -> `action`, `targetId`, `mode`, `filter` (they are the arguments of `btlAICommandPickAttackSkill(action, target, mode, flag)`) | 53 |
| `btlBossVoiceScene1A6AttackUpdate` | `hasLeader` -> `strengthAlive` | 138 |
| `btlVoiceCreatePerEfect1Packet`, `btlVoiceCreateEscEfectPacket` | `voiceId` -> `charId` (+ header) | 113 |
| `btlVoiceCreateMixRaidPacket` | `voiceId, param` -> `sourceCharId, fusionSkillId` (+ header) | 113 |
| `btlVoiceInitMixRaidPacket` | local `voiceId` (a skill id) -> `skillId` | 113 |
| `btlFormationCreatePlacePersonaPacket` | `targetAction, partnerAction, action` -> `casterAction, firstTargetAction, skillId` (+ header) | 151 |
| `btlFormationUpdatePlacePersonaPacket` | locals `mode`, `actionBits` -> `skillId`, `rawSkillId` | 151 |
| `btlFormationUpdateEntryEffects` | locals `fadeMode`, `fadeScale` -> `unitScaleMode`, `unitScale` | 84 |
| `btlTargetAddEnemyRewards` | local `personaId` -> `dropItemId` | s14-hirev A70-73 |
| `btlTargetUpdateCommandCostPacket` | local `personaId` (it holds a skill id) -> `skillId` | (same family; the old name was wrong) |
| `btlCameraFrameAction` | local `hasNoTargetClass` (holds `btlActionUsesSingleTargetKind`) -> `usesSingleTargetKind` | s14-hirev A6 |
| `brRootDistributeBattleExperience` | local `sixthPersona` -> `fuukaPersona` | s14-hirev A80-83 |
| `brpParamSetFurtherUpcomingSkillCount` | `index` -> `count` (+ header) | 26 |
| `bpeStartFusionSpellMessage` | `actor, target` -> `firstPersonaId, secondPersonaId` (+ header and the doc comment) | 17 |
| `gcPoseStartRotation` | `target` -> `axis` (+ header and comment) | 20 |
| `brpBirthStartPersonaShift` | `date` -> `personaId` (+ header, the `brpBirthStartScene` comment, a new doc comment) | 25 |

## Prose corrected to say what the code does

Function-body and file-local comments the reviewers cited by line (the batch notes of s16-battle list them as not applied):

* `btlPacket.c`: `btlPacketFindWaitTargetByUid` (the wait flag is an eligibility flag, set at creation and cleared by btlAction), `btlPacketRequestExitCancellationAtHeads` (sets DESTROY_REQUESTED on a flagged head only, no "auto-destroy").
* `btlAIScript.c`: the critical / weak side-unit hit-flag commands carried each other's wrong glosses; `btlAICommandScriptFindNomalActionIdByLevelAndHp` and `...FindHighestLevelNonNomalIgnoringKarnActionId` (tagged action id, the level / HP rule, counter and unknown-enemy rules).
* `btlEffect.c` / `btlEffect.h`: `btlTargetSelectionCollectForSkill` returns the skill kind, not a count; the `btlAICommandSelectCandidates` option bits (opposing-side collection, the early return before any filter).
* `btlFade.c` / `btlFade.h`: `btlFadeBlocksMenuAndHpGauges` is a constant 0 hook, unlike `btlFadeIsActive`.
* `btlFormation.c`: `btlFormationUpdateMovePacket` (signed reach, which side moves, zero direction exit), anchor `+4` is a helper id or radius override, the unit-scale helper comment.
* `btlSupport.c`: `btlVoiceUpdateRequestPacket` (one-shot, no retry loop, which conditions end it), `btlVoiceUpdateLoadPacket` (new), `btlVoiceSelectRoundUpGo` (saved prompt lead, not the executing action).
* `btlEfficacy.c`: the one-more-count update (flag 2 wins; the default clears any positive count), the Nyx cue selector (support message slot, not a sound bank), the Analyze target comment (not asset preloading), `result.buffMask`.
* `btlTarget.c`, `btlAction.c`: `skillUnusable`, `lethalResult`, `allOutKillCount`, `roundUpNoLethalResults` in comments.
* `btlUnit.c` / `btlUnit.h`: the backstep creator, rotate creator, return-to-idle struct comment, `btlSkillGetPersonaAnimAndPlacementKind`, `btlUnitUpdateIdleAnimFromStatus` (selection versus immediate change), `BTLUNIT_ANIM_FLAG_HOLD_END` (at or past the configured frame).
* `btlVoice.c`: the boss camera inits (`btlBossCameraInitStateSkillReciteE` is the enemy variant and its fallback is not distance-only; `...AttackShort` branches; `...SkillExecEc` separates the Persona setup from the shot choice; `...Command` scans every EC unit), the two scene inits (no direct voice ADX claim), `btlBossUpdateUnit1B4` (Erebus fade of the 0xf2 model, not a "voice overlay"), `btlBossCameraApplyKey` ("no audio"), the two boss event polls, `navigatorBank`.
* `btlCamera.c`: `btlCameraUpdate` (the curve `timeDivisor`), `btlCameraInFusionSpellIdRange`; the obsolete "datCalc.h declares u8" claim in `btlCamera.c` and `btlVoice.c` (the prototype is `s32` now).
* `Main/Battle`: `br_root.c` (the state-0 / state-1 gloss of `brRootUpdateBattleResultTask` names the intro flag, `brRootInitShuffleCamera`), `bcm_main.h` (`supportTotal`), `bpe_main.c`, `gc_pose.c`, `brp_birth.c`.
* Stale member names in comments of other directories of this batch: `k_unit.c` (`freeModelOnDestroy`), `k_dungeon.c` (`dungeonEplId`), `mt_evtMenu.c` (`motionCursorRow`), `mt_evtNode.h` (`panelHandles`), `battle.h` (`supportRecordSlots`), `btlBoss.c` / `btlBossElizabeth.c` (`bossStateValue`).

Registry text: 22 `config/name_sources.txt` reasons that still spelled `voiceMovie`, `baseValue`, `otherStatusFlags`, `destroyFlags`, `idBank`, `roundUpTarget`, `bossFlag`, `hitClass`, `weaknessKillCount`, `slots.parentWindow`, `slots.resourceHandles`, `blendFrameCount` (backstep) were respelled; `config/enum_rules.txt`: two evidence texts (`targetRange`, `targetSurvived`) and the rule `a6b-209-BpResourceReady`, whose `member:` selector still named `destroyFlags` (the member is `readyFlags` since s16-battle row 15, so the rule matched nothing; its evidence text now says "ready mask"). `proto_names_baseline.txt` fell by one line.

## Not done, and why

* Rows or lines I did not get to in the time box (prose, no code risk): `btlMain.c` field-light-blend timing reference (row 88), the `btlFormation.c` radius-override prose near the helper-id placers (row 85), `battle.c` prose, the `sfl_*.c` / `bsa_main.c` / `bp_*.c` / `bcm_main.c` body prose of rows 16, 22, 38, 39, the `ok` local of `btlSkillGetUnusableReasonTargets` in `btlVoice.c` (reviewer: describe the `datCalcGetSkillNoEffectMask` result there; the local also holds the `datCalcHasBuffStates` result earlier in the function, so it was not renamed and no comment was added).
* The long "Required symbol/type notes" scaffolding blocks at the bottom of `btlEfficacy.c`, `btlTarget.c` and `btlSupport.c` still describe the original reconstruction (they are not review rows).
* `s14-hirev` B85-89 (`level` / `countArg` timing parameters) live in `bi_main.c` (Main/Social, s17-system) and `bp_root.h`; not touched. The `h_permixefcGetBtlEscEfectFrame` and `H_Maestro_GetPerEfect0EndFrame` registry lines (`name_sources.txt`) still say `voiceMovie`: both functions are in `src/Main` / `src/Kernel` (s17-system).
* Kosaka, Yajima, Event: `s16-field` applied every COMMENT-ONLY row of its sheet and the prose requests of the other rows; this batch only fixed the stale member spellings the scan found and did not re-audit those comments against the code. `EVT_CARD_PHASE_ADVANCE_TO_SLIDE_OUT` (the reviewer asked for a separate pass on its stale wording), the `EvtCustomHolyHogoWork+0x38` REJECT and `magic_accepted.txt:70` are unchanged on purpose.
* No generated file was edited by hand; `gen_data_tables_doc` and the other generators are listed under the gates.

## Orpheus references

No global symbol, struct member, constant or type was renamed: only parameters and scope-local variables, which Orpheus cannot reference. `git grep` of the touched function names on the private Orpheus `origin/main` (`d0a3ddbb3`, excluding `parked/p4` and `third_party`) finds only `tools/p3/data/twinmap.tsv` rows keyed by the unchanged function names (`btlUnitCreateRotatePacket`, `btlUnitCreateReturnToIdleAnimPacket`, `btlCond_MYNOMAL`). Nothing in Orpheus needs to follow.

## Gates

Epyc, `p3decomp-ci` container (4 CPUs, the disc image mounted for the `--iso` checks), 13 Dec 2026 03:15 to 03:40 UTC, on the tip that includes the merge of green (`p3fes-complete` `46f32e77c8`, report `merged609.json` copied from the main PC). Script `build/batch.sh` = the integ609 gate script with `merged609.json` and `eol_check 46f32e77c8`. `failures=0`.

* Full `verify.py` vs `merged609.json`: 14,049 rows, **0 rows differ** in status, normalized diff, object size, window, first differences or compiler (`report_cmp.py`: `differences: 0`; 0 names differ); 10,247 MATCH / 3,800 NONMATCHING / 2 STUB, first party 8,238 MATCH / 7 NONMATCHING, 0 COMPILE_ERROR. An earlier full run on the pre-merge base (vs `merged608.json`) was also identical (0 rows differ; 247 name differences = the 609 renames).
* `reloc_audit --gate`: 0 wrong call targets. `ninja`: `SLUS_216.21` sha1 `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb` OK, loadable image `9203646d9aa48ff24eb4ba4b328b02df468a9483` OK. `progress.py --check-dir`: consistent (99.79 %, 8,238 of 8,245).
* `provisional.py check` (10 / 13 / 1, 0 problems), `enums --check`, `enum_sites.py --check` (954 families, 1,182 rules, 0 problems, including the corrected `a6b-209-BpResourceReady` selector), `readability.py --gate -j4` (no count above the baseline; the `sdkLboxGetValuePtr` owner-drift warning is the one the integ609 run also printed), `name_audit`, `name_dupes`, `name_truth` (same 5 on the debt list), `return_audit` (0 new), `defuse_check`, `plausibility_audit --gate --callcast --unions --unions2 --puns --launder --pragmas --rwslots --argcast` (no PLAUSIBILITY line), `proto_names lint --gate` (**421 on the baseline, 0 new**; was 422, the baseline file lost the `btlSkillAllowsPersonaApproach` line), `eol_check 46f32e77c8` (46 changed files, 0 wrong line endings): all pass.
* `gen_data_tables_doc.py` and `gen_binding_index.py --iso` were stale after the edits (anchors of moved declarations; the `btlCond_MYNOMAL` signature column spells the renamed parameter) and were regenerated in one commit; then `--check` of data tables, binding index, modder joins (`--iso`), game ids (`--iso`) and script commands are clean. `ninja protos lint literals data reloc defuse` pass; `proto_conflicts --gate --lint` passes (it reports one unit below its baseline, the same ratchet note as integ609: not a failure).
* `pytest -q tests` (full): **1,733 passed, 4 skipped, 31 subtests passed** (8 min 49 s).

## Commits (a work branch)

`b7917035` local and parameter renames and the hit-flag / persona-kind glosses; `6ea65a62` Battle body prose and stale member names in comments; `70f6ba2a` Main/Battle names, registry prose, `enum_rules.txt`; `7ba9233d` `proto_names` baseline; `108f9ab3` remaining local names, idle / hold-end / NOMAL prose and these notes; the merge of green; the regenerated data-tables and binding pages.

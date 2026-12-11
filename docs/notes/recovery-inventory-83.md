# Recovery inventory 83: r5-e3: data / calendar / UI group, tier A magic numbers (apply batch)

on `p3fes-complete` (`e88769c185`), merged with `p3fes-complete` `71fa044561` (batch updates before: r5-e4, which owns `CampResourceSlot`,
`KWLN_PRIO_ETC_DRAW_PLUS_1`, `PcAltEquipmentId` and `McMessageAnswer`). Inputs: the REVIEWED list <worktree> with `R5-APPLY-e3-rules.txt` / `R5-APPLY-e3-headers.txt` and the reviewer's
sheet `r5erev-e3.tsv` (933 rows: 536 ACCEPT-HIGH, 254 + 2 RENAME, 101 ACCEPT-MEDIUM, 16 AGREE-NUMERIC, 7 AGREE-LOW, 2 DOWNGRADE-LOW, cross-batch rows). **HIGH rows only**: every MEDIUM constant
(M1..M24) and the accept-line candidates (C1..C14) are held for the owner's decision and listed in section 3. Every build, verify and gate ran on epyc (`~/p3decomp/r5e3`, podman image
`localhost/p3decomp-ci`); the status reference is the baseline report (the parent's published report, scp'd from the PC; the interim runs used the equivalent `base584.json`). Scratch and scripts:
<worktree> (`hdr1.py` / `hdr2.py` / `hdr3.py` write the headers, `rules_build.py` filters the reviewer's rule file, `r5erev-e3-high.tsv` is the HIGH-only row file the `--check` ran on).
Nothing is merged or published.

## 1. What was applied (one commit per group)

| group | commit | what | sites |
| --- | --- | --- | --- |
| H0 + N6 | `e0c6e805ce` | `CharacterPhysicalCondition` = `NORMAL 0 / GOOD 1 / GREAT 2 / TIRED 3 / SLIGHTLY_SICK 4 / SICK 5` (names agreed with r5erev-e2): old `GOOD` -> `NORMAL`, `UNK1` -> `GOOD`, `UNK2` -> `SLIGHTLY_SICK` in ONE pass by identifier (a sequential sed would collide on `GOOD`) over `g_data.h`, `btlMain.c` (9), `g_data.c` (1), `datCalendar.c` (9), the `btlVoice.h` comment; the "not in final game" comments dropped; `mt_evtMain.c` COND_ON local `pcId` -> `condition`. Case labels keep their order and values: 670 functions of the four units, 0 differences | 19 + 1 comment |
| H0b | `d684d2c4a4` | `SKILL_POISON_MED / POISON_HIGH / INFLICT_ALL_LOW / _MED / _HIGH` (rows 0xb0..0xb4): `tools/gen_game_ids.py` `SKILL_ID_NAMES` override (the retail name text is the placeholder `0x0B0`), `skillIds.h` regenerated (`gen_game_ids.py --check` clean; only those 5 lines change) | 5 names |
| H1-H21 | `ad8e9f8af6` | headers, HIGH constants only (section 2): new `g_dataSaveIds.h` (`SaveChunkId` 158), `datBuffIds.h` (`DatBuffIndex` + `DAT_BUFFMASK_*` + `DAT_BUFF_BIT`), `brp_ids.h`, `br_ids.h`; appended `elementIds.h` (`AFFINITY_RATE_*`), `equipTypes.h` (`WEAPON_CATEGORY_*`), `btlSkillData.h` (`BTL_SKILL_RULE_*`), `datCalc.h`, `datUnit.h`, `sfl_ids.h` (`SflMessage` 51), `bcm_ids.h`, `mt_evtIds.h`, `nmMesWindow.h`, `nmCmdListIds.h`, `g_flags.h` (`FLG_WORD` / `FLG_MASK` / `FLG_MASK_*` + a compile-time check of every mask against its `FLG_*` index), `datSocialLink.h` (`SOCIAL_LINK_MAX_LEVEL`); local enums `CampAffinityRow`, `BootupCheckMemcardState`, `GameClearDrawState` | - |
| R1-R61 | `f1ea199e02` + `f54bff2def` | `config/enum_rules.txt`: 38 families, 51 rules (50 + the McMessageAnswer rule added after the merge of r5-e4's constant); 10 of the reviewer's 61 rules are not added (section 2) | - |
| S1 | `9f1850f9fc` | `SAVE_CHUNK_*`: the case labels of `datApplySaveChunk` and `datApplySaveChunkToExternal` (`g_data_2.c`) | 158 + 158 |
| S2 | `44d651eb93` | `DAT_BUFF_*` for the buff index argument of the packed buff accessors (datCalc 129, btlAction 16, btlVoice 6, btlAIScript 4, btlBossElizabeth 3, btlAICommand 2, btlEffect 2, btlTarget 1) and the two `datCalc.c` switches; `DAT_BUFFMASK_*` for the skill buff masks of `datCalcAddBuffLevelsByMask` / `datCalcHasBuffStates` | 163 + 7 + 3 + 27 + 27 |
| S3 | `93ea3144fe` | datCalc names: `AFFINITY_*` passive collection 52 + 4, `EQUIP_EFFECT_INFLICT_*` 21, `ELEMENT_*` 10 + 21 + 18, `UNIT_BADSTATUS_*` case labels 13, `SKILL_*` of the Dia / Media test 6, `PersonaStats` of the `datScriptEvalTerm` stat terms 120, `WEAPON_CATEGORY_*` 16, the weapon `attr` `ElementId` 7, `BTL_SKILL_RULE_*` 12, `DAT_DAMAGE_CHANNEL_*` 14 (datCalc / btlAICommand / btlTarget / btlAIScript / br_data), `DAT_NOEFFECT_ALL` 1 | 315 |
| S4 | `432f3461fa` | `PHYSICAL_CONDITION_*` (getter compares and switches 31, `datSetPhysicalCondition` arguments 10, the 3 scheduled-condition records), `AdminiSeqId` 4 + 3, `ArcanaId` of `sflPselGetArcanaFrame` 22, `ItemId` of `datGetItemCount` 4, `PersonaStats` of the equipment bonus switch 5, `SOCIAL_LINK_MAX_LEVEL` 15, the item category getter 1 | 98 |
| S5 | `f2cbb9f9fb` | `UNIT_FLAG_*` for `DatUnit.flags` 27, `BTL_ENEMY_FLAG_*` for `BtlEnemyData.flags` 4, `PERSONA_FLAG_VALID` / `HEART_ITEM` 7, `FLG_MASK_*` for the persona stock word of `datPersona.c` 20 | 58 |
| S6 | `293d79f4b3` | message banks of `nmMesWindowRequestCurrentMessage`: `SflMessage` 43 + 4, `BrpMessage` 16, `BcmSupportMessage` 12, `BrLevelMessage` 3, `BrFukaMessage` 3; `NmMessageHandle` 9; `NmHelpCategory` 32; `CampAffinityRow` 10 | 132 |
| S7 | `36602ee95b` | `NMUI_SOUND_*` for `sdkSndStartStream(HSND_BANK_COMMON_SE, 0, 0, N)` (tree-wide, 229: camp 166, mc.c 10, bcm_main 9, op_root 7, Yajima 15, brp_seq 5, sfl_psel 5, sfl_card 3, itfMesManager 3, bp_* / bse_main 5, k_event 1); `EvtFlagBank` 6; `NmMesWindowState` of fclMisc 4; `CalendarDays` weekday switch 9; `BootupCheckMemcardState` 6; `GameClearDrawState` 6 | 260 |
| X5 | `f1291e4c67`, `a15cd76a81` | hand sites (section 4): `AFFINITY_RATE_*` 15 + 3 masks, `DAT_BUFF_BIT(DAT_BUFF_*)` 4, `FLG_MASK_*` 25, `PERSONA_FLAG_VALID` 1, the five `SKILL_POISON_*` / `SKILL_INFLICT_ALL_*` through the existing rule `skill-call` | 53 |
| N2 | `0184ee9b8e` | `FCL_SHOP_MAX_SOCIAL_LEVEL` is an alias of `SOCIAL_LINK_MAX_LEVEL` (`fclShopTypes.h` includes `datSocialLink.h`: every unit that includes it re-verified) | alias |
| N3 | `c8561dcb2f` | `BtlSkillData.conditions` -> `buffMask` (`rename_fields.py`, 7 occurrences); the wrong field comment ("checked against each target's resist flags") now says it is the buff mask | 7 |
| merge | `4b17596061` | `p3fes-complete` `71fa044561`; conflicts: four `#include` lines (kept both) and `config/enum_rules.txt` (kept both sections) | - |
| S8 | `f54bff2def` | `MC_ANSWER_YES / MC_ANSWER_NO` in `datCalendar.c` (rule `r5e3-mcanswer-status`, after the merge) | 7 |

Sites by rules: 1,413 (the sum of the per-rule counts below); with the 53 hand sites and the 19 + 1 of H0, the batch rewrote about 1,490 numbers. Object code did not change anywhere: the tools replace by value.

Per-rule site counts (`enum_sites.py --apply`; "left" = the value has no HIGH name, the site stays a number): savechunk 158 + 158; buffidx-call 163, -multiplier 7, -expired 3; buffmask-add 27, -has 27; affinity-passive 52 / -test 4;
effect-inflict 21; element-badstatus 10, -hitoutcome 21, -calcdamage 18; status-mask-case 13; diamedia 6; admini-change 4, -now 3 (left 6); evalterm-stat 120; arcana-frame 22; physcond-get 31 (left 5: the `0xffff` sentinel), -set 10;
weapon-category 16; weapon-attr 7; specialrule 12; damage-channel 14; noeffect 1 (left 3: HP / SP / STATUS held); unitflags 27 (left 7); enemy-flags 4 (left 5); itemcount 4; msg-sfl 43, msg-sfl-brroot 4, msg-brp 16, msg-bcm 12, msg-brlevel 3 (left 1),
msg-brfuka 3 (left 1); nm-handle 9 (left 1); help-category 32 (left 1); camp-affinity-row 10; uisound 229 (left 32: the reviewer's 16 plus the held cue-3 sites); mcanswer-status 7 (left 2: task states); bootcheck-state 6; gameclear-state 6;
evtbank-cmp 6; nmwin-openstate 4 (left 1); weekday 9; datecond 3; flg-modeflags 20; personaflags 7 (left 8); equipstat 5; linkmax 15 (left 6); itemcategory 1.

## 2. Headers: HIGH only

The reviewer's header file mixes HIGH and MEDIUM constants. Only constants whose rows are HIGH (or that the reviewer declared without a MEDIUM row: the 0 / 1 values of `BootupCheckMemcardState` and `GameClearDrawState`, which the bodies make as certain
as their 2..5, and the structural `_COUNT` / `FIRST_FLAG` ends) were declared. Left out, with the effect on the rules:

| held constant (r5erev-e3 row) | effect |
| --- | --- |
| `UNIT_FLAG_ALWAYS_HIT` 0x80, `UNIT_FLAG_NO_CRITICAL` 0x100 (M3) and the `(u16)~` complement masks (M4) | 4 + 3 sites stay numbers |
| `BTL_ENEMY_FLAG_FREE_SP_COST / STORY_BOSS / WEAK_ATTACK / ALWAYS_HIT / NO_CRITICAL` (M5) | 5 sites stay numbers; the HIGH ones (`NO_KNOCKDOWN`, `NO_STUMBLE`, `TREASURE`) are declared |
| `DAT_NOEFFECT_HP / SP / STATUS` (M2) | `DAT_NOEFFECT_ALL` (HIGH) only |
| `AFFINITY_` complement masks (M1) | the 6 `~(...)` expressions of `datCalcGetUnitAffinity` stay hex |
| `CHAR_0C2 / 0C3 / 0C4` (M6), `BR_MSG_PERSONA_LVUP0` (M7), `BR_FUKA_MSG_GETSKILL2_AEGIS / 4_AEGIS`, `NM_HANDLE_SHOP_9` (M19), `NM_HELP_CATEGORY_4` (M21), `NMUI_SOUND_CUE_3` (M23, existing enumerator: the family `skip`s it), `HSND_CHANNEL_VOICE` (M24), `BPE_VALUE_SLOT_RESULT` (M20) | their sites stay numbers |
| `PsStatusLabelMode` (M22) | whole enum, rules `r5e3-pslabel-call / -cmp` not added |
| `CalendarDateTransitionState` (M8), `CalendarTimeChangeState` (M9), `CalendarTime25State` (M10), `CLND_DAYPARTS_STATE_*` (M11), `MixWordFlightState` (M12), `ComuTimerPhase` (M13), `ComuRunPendingPhase` (M14), `RevMailSeqState` (M15) | whole enums (every value is MEDIUM), rules `r5e3-daychg / timechg / time25 / dayparts / mixword / comutimer / runpending / revmail` not added: 10 records |
| `FLG_COMU_HERO_CONDITION_FORCED` + its mask (M16), `PERSONA_FLAG_HEART_ITEM_ROLLED` and its masks (M17), `SKILL_SUPPORT_FIRST / END` (M18, `gen_game_ids.py` not extended) | the 2 `flags[0x4c]` sites, `datPersona.c` 742 / 766 / 1058 / 1404, `_h_camp_system.c` 3396-3408 stay numbers |

## 3. Held for the owner (not applied) and rows not applied

* **MEDIUM rows M1..M24** and the 101 ACCEPT-MEDIUM rows of the sheet: sections above; the proposed spellings are in <worktree> (apply as provisional only if the owner rules so).
* **Accept-lines C1..C14** (16 AGREE-NUMERIC rows, 14 keys: `L:datApplySaveChunk:size`, `L:datApplySaveChunkToExternal:size`, `L:clndDrawGojituDayParts:day`, `F:CalendarMoveSpriteWork.frame`, `L:clndUpdateDayChgDrawTask:frame`, `L:comuEventExecStep:step`,
  `A:mtMiscRandomPercentBelow:0`, `A:nmMesWindowSetCurrentString:0`, `A:nmHelpMessageDraw:5 / :0 / :1`, `F:FclShopBgMessage.type`, `A:fclShopPlayScreenPanel:2`, `A:gcPoseStartEaseOutTranslation:2`): `config/magic_accepted.txt` is untouched.
* **N4 not applied** (`L:fclShopUpdateSequence:messageId` -> `choice`): the same local is also assigned `fclShopPickWeightedMessageId` at state 0x10 and passed to `nmMesWindowRequestCurrentMessage`, so `choice` is wrong for that use; a second
  local would change the register allocation of a 3,000-line function. The 12 numeric `case` labels of the root-node result stay numbers (row says so).
* **N5 not applied** (hoist `NmUiSound` / `FclShopItemCategory` to `include/GameIds`): organisational, MEDIUM, owner decision.
* **N6 follow-ups left to other batches**: the COND_ON switch of `mt_evtMain.c` (`condition = 5 / 4 / 3 / 0 / 1 / 2`) belongs to e2's PHYSICAL_CONDITION rules (the local is renamed here); `datSetHeroConditionAndFlag(s32 pcId)` in `g_data.c` / `g_data.h` also holds a condition
  in a parameter called `pcId` (its provisional tag already says so; the parameter was not in the sheet and is not renamed).
* **Cross-batch rows**: `F:DatUnit.id` `CHAR_COUNT` / `CHAR_THE_REAPER` (HIGH, "cross-batch with r5e-e1 (PC_ rule); not re-judged") are e1's rule; `CLND_DAYPARTS_STATE_IDLE` is an existing enumerator ("keep"); the `CAMP_RES_*` rows of
  `h_perefect2SetCampResource` (X3) were already covered by r5-e4's `campresourceslot-call` (its S13: `fclMisc.c` 6) so the rule gap noted by the reviewer does not exist on the merged tree.
* **DOWNGRADE-LOW**: `UNIT_FLAG` bit 0x40 is not named (it forces the guard branch of `datCalcRollInstantKillGuard`).

## 4. Differences from the review, and what the checks say

* **Hand sites (X5)**: `AFFINITY_RATE_RESIST / NEUTRAL / WEAK / WEAK_HARD` at the 15 `| 0x32 / 0x64 / 0x7d / 0x96 / 100` writes of `datCalcUnpackAffinity` and `datCalcGetUnitAffinity`; `AFFINITY_WEAK`, `AFFINITY_NULL | REPEL | ABSORB | UNK_29`
  and `AFFINITY_RESIST` for the three masks of `datCalcUnpackAffinity`; `DAT_BUFF_BIT(DAT_BUFF_POWER_CHARGE / MIND_CHARGE / TETRAKARN / MAKARAKARN)` for `buffClearFlags` (`0x80000 / 0x100000 / 0x20000 / 0x40000`);
  `FLG_MASK_*` for `gGlobalWork.flags[0x90]` (20: the five clears and the fifteen sets of `datPersonaSetStockCapacityTier`; the sheet counted the sets), `flags[12]` (3) and `flags[152]` (2); `PERSONA_FLAG_VALID` in `datComparePersonaToCompendium`.
  The tool cannot write these (a `| 0x64` after the merge of passives, a `FLG_MASK(...)` macro, a bit expression), so `enum_sites.py --check` lists their rows as `no-rule-for-key` / `no-constant`: 21 + 6 rows, all hand-applied, nothing literal left.
* **`enum_sites.py --check --rows r5erev-e3-high.tsv`** (the HIGH `constant` rows of the sheet, 782 rows): 755 ok; the 27 others are those hand-site rows plus the three cross-batch / existing rows of section 3; **0 `literal-left`, 0 `census-left`**.
* The sheet's two `SaveChunk` helpers `SavePcChunkKind` / `SAVE_CHUNK_PC(group, kind)` are declared as the reviewer wrote them (for new code, no site uses them).
* `FCL_SHOP_MAX_SOCIAL_LEVEL` (N2): the include of `datSocialLink.h` from `fclShopTypes.h` changed no unit (full verify).
* The Python helper <worktree> replaces text with the file's own line ending (the tree mixes CRLF and LF files); no `sed -i` was used on the tree.

## 5. Gates (epyc `~/p3decomp/r5e3`, container `localhost/p3decomp-ci`, 12/11)

Run on the tree merged with `p3fes-complete` `71fa044561` (`build/e3_batch.log`; the later `69df558ebd` adds only `progress/metrics.json`, merged afterwards: `76b66347`); the interim run at the pre-merge tip is `build/e3_batch.log` (same results against `base584.json`).

| gate | result |
| --- | --- |
| full `tools/verify.py` (14,049 rows, 8,245 first-party functions) vs `merged588.json` (`cmp_r4.py`) | MATCH 10,247 / NONMATCHING 3,800 / STUB 2 (first-party MATCH 8,238, NONMATCHING 7): **0 differences in any field**, 0 status differences, 0 COMPILE_ERROR; also 0 differences after every group of section 1 (per-unit verifies) and at the interim tip |
| `reloc_audit --gate`, `name_audit --gate` (truth gate: no finding beyond the baseline, 9 on the debt list), `name_dupes --gate`, `return_audit --gate` (0 new), `defuse_check --gate` | rc 0 each |
| `ninja protos lint literals data reloc defuse protonames`, `proto_conflicts --gate --lint` | rc 0 (`decomp_lint: 578 files, 0 findings`; `proto_names gate: ok`) |
| `eol_check`, `plausibility_audit --gate` (all flags incl. `--argcast`) | 0 findings, rc 0 |
| `enum_sites.py --check --rows r5erev-e3-high.tsv` (782 HIGH `constant` rows) | 755 ok; the 27 others are the hand-site rows and the cross-batch / existing rows of section 4; 0 `literal-left`, 0 `census-left`; the rule file: 48 families, 65 rules (this batch 51), 0 problems |
| `readability.py --gate`, `ninja readability` | rc 0, no count above the baseline; then `--update --write-docs` on the merged tree: **`magic_site` 19,866 -> 18,748 (-1,118), `magic_key` 1,431 -> 1,375 (-56)**; every other total unchanged (the 19 unit-level warnings are the pre-existing ones, e.g. `fclCombineEffect.c`) |
| `pytest -q tests` | 1,543 passed, 4 skipped, 12 subtests |
| `configure.py --force-split` + `ninja` | `loadable image sha1 9203646d9a...  OK`, `SLUS_216.21 sha1 3929cd7c02...  OK`, `check config/checksum.sha1` ok; `link_report` 258 / 258 eligible, 0 not linked, 9,396 functions from C (unchanged) |

## 6. Orpheus references (`git grep` in Orpheus `origin/main` `df67e2592`, excluding parked/ and third_party/)

* No hit for any renamed identifier: `PHYSICAL_CONDITION_UNK1 / UNK2 / GOOD`, `CharacterPhysicalCondition`, `SKILL_0B0` .. `SKILL_0B4`, `BtlSkillData.conditions` (the field), `FCL_SHOP_MAX_SOCIAL_LEVEL`, `SAVE_CHUNK*`. The save chunk loader is
  mentioned in prose only (`docs/p3/SAVE-IMPORT.md`, `config/port_symbols_manual.txt:38`: `datApplySaveChunkToExternal`, not renamed).
* The port rewrites decomp text through `config/mirror_fixes.txt` / `mirror_fixes_late.txt` / `mirror_zero_init.txt` (file, old text, new text): all 347 rows whose file this branch touches were tested against the changed sources
  (the old text is still present in each): none broken; no row names an `include/` file this branch changed.

## 7. Merge notes

* `config/enum_rules.txt`: this batch's block sits above r5-e4's section (a merge of either order conflicts at the tail: keep both); `config/readability_baseline.json` / `docs/readability.md` were lowered on the merged tree.
* Batch e1 / e2 reuse `PHYSICAL_CONDITION_*` (commit `e0c6e805ce`, pushed early), `DatBuffIndex` / `DAT_BUFFMASK_*` and its whole-skill aliases (`DAT_BUFFMASK_ATTACK_UP` 0x5, `_ATTACK_DOWN` 0xa, `_HIT_EVASION_UP` 0x110, `_HIT_EVASION_DOWN` 0x220).
* `include/Main/Social/sfl_ids.h`, `bcm_ids.h`, `nmMesWindow.h`, `nmCmdListIds.h`, `g_flags.h`, `elementIds.h`, `equipTypes.h`, `datUnit.h`, `datCalc.h` were appended at the end: a batch that appends there merges with a tail conflict.

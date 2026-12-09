# Recovery inventory 56: w4-yaj: the reviewed readability-wave-4 names, data, fields and header comments for src/Yajima (y lmap.c, y misc.c, y stparts.c, y timeLimit.c)

from `p3fes-complete` `8dc2c59aae` =; `p3fes-complete` was merged five times while w4-evt, w4-kos and w4-kfld landed (gates 559-561); the final gates ran on the tip against the baseline report, see "The merges" and "Gates"). Input: <worktree>
(w4rev-yaj's final answer on the batch's proposals: 145 function names in G01-G04 + the wrong-existing `Y_StParts_RequestTimerStop`, 3 data names + 4 string literals to inline, the optional `gYSmapCfg` rename, 25 field rows in G07-G11,
116 comments in G12) and `w4rev-yaj.tsv` (reasons, pattern notes). One commit per group; the retype commits and a few follow-ups are separate (table below). Nothing is merged or published. The units were verified, and the gates ran, on epyc
(`~/p3decomp/w4y`, podman image `localhost/p3decomp-ci`, scripts and logs in <worktree>).

| kind | rows in the list | applied |
| --- | ---: | ---: |
| function renames (G01 10, G02 77, G03 43, G04 15) | 145 | **145** |
| wrong-existing function name (`Y_StParts_RequestTimerStop` -> `Y_StParts_RequestTimeLimitStart`) | 1 | 1 |
| data names (`gYFollowerDash` -> `gYFollowersDispersed`, `gp0xffffb9b4` -> `gYLmapProcTask`, three C spellings of 007ce6dc -> `gSmapDrawReady`) | 3 | 3 |
| string literals inlined (`y_staire_disp_proc`, `y_smap mask draw `, `ene think proc`, `smap_symbol_dirp`) | 4 | 4 |
| type / global rename `gYSmapCfg` -> `gYStratumCfg` (optional G06) | 1 | 1 (+ the 3 types, + 1 static, below) |
| field rows (G07 5, G08 12, G09 2, G10 4, G11 2) | 25 | **25** |
| header comments | 116 | **115** (1 skipped, below) |
| parameter / local rows (`params_locals`) | optional | **not applied** (below) |
| `YUnitWork.unk_01` -> `mode` (reviewer note) | 1 | **not applied** (the retype does not hold MATCH for two helpers, below) |
| enums, the medium / low function names | - | not applied, by instruction |

Class of the 150 new `config/name_sources.txt` lines: `inferred` (146 functions, 4 data); no name qualifies as debug-string / file-literal / p4-twin (the report procedure names come from retail script procedure names and the task names from
retail task strings, but none is a whole C identifier). The reasons are the review's reason column condensed: process words ("upgraded from medium", "own read", line numbers) dropped, community-table wording dropped, the placeholders of renamed
addresses spelled with their final names, the placeholders of callees that stay medium kept; 27 reasons were rewritten by hand (the follower dispersion pair, the time limit clock, the `gYStratumCfg` ones, ...). 4 lines replaced an existing
line (`Y_StParts_RequestTimerStop`, `gYFollowerDash`, `gp0xffffb9b4`, `gYSmapCfg`). `config/name_reviewed.txt` got 150 `right high w4rev-yaj` lines.

## Commits

| commit | group | what |
| --- | --- | --- |
| `8d139100b6` | prep | the unused `u32` externs of `gYFollowerDash`, `DAT_007ce6f0`, `DAT_007ce6f4` (twice), `uGpffffba00`, `gp0xffffae24` removed from src/rw/{rtanim,rpworld,rpusrdat,rprandom}.c (24 lines; 678 rows status-identical) |
| `18a6d21234` | G01 | y_lmap.c: 10 names (`Y_Misc_GetLmapProcTaskSlot`, `Y_Misc_EaseValue`, `Y_Misc_EaseVec2`, the lmap menu helpers, ...) |
| `2acb222512` | G02 | y_misc.c: 77 names (script commands `Y_Misc_ScrCmd_*`, tmx / boxfill / smap drawers, `Y_Misc_DisperseFollowers` / `Y_Misc_GatherFollowers`, the follower AI) |
| `bf1bf968bc` | G03 | y_stparts.c: 44 names (stratum parts, `Y_StParts_UpdateEne*Mode`, the eight `Y_StParts_RequestReport*`, follower cure / revive, Kyoto NPC rows; `RequestTimerStop` -> `RequestTimeLimitStart`) |
| `c9f315ff3a` | G04 | y_timeLimit.c: 15 names (`Y_TimeLimit_*`, `yTimeLimit*`, `yTimeName*`); btlEffect.c keeps two old-style views (below) |
| `da5c3e4c33` | G05 | data: `gYFollowersDispersed`, `gYLmapProcTask`, `gSmapDrawReady` |
| `4caad7e974` | G05 | the four literals (`tools/lit_accept.py` on epyc: "all 2 strings accepted" for y_misc.c and for y_stparts.c) |
| `01b7841048` | G06 | `gYSmapCfg` -> `gYStratumCfg`, `YSmapCfg` / `YSmapCfgEntry` / `YSmapCfgSlot` -> `YStratumCfg*`, static `sSmapCfgEntryTable` -> `sStratumCfgEntryTable` (335 occurrences in 3 files) |
| `719f54c6f5` | retype | the 12 `YUnitWork` casts / locals of the Kyoto NPC work in y_stparts.c -> `YUnitFxWork` (the 6 `work->cueTask` uses of FUN_00459790 are `waitTask`: same offset 0x10) |
| `452bec036c` | retype | six enemy helpers -> `YUnitCtlWork` (below) |
| `dadd0d3786` | G07 | `YSmapDrawWork.visible` / `partyShown`, `YMarkWork.shown`, `YSpriteWork.hidden`, `YIconWork.visible` |
| `d036e66e56` | G08 | `Y_UNIT_WORK_FIELDS` (YUnitWork + YNpcThinkWork) 9 fields, `YUnitCtlWork.chaseState` / `wanderState` / `engageState` |
| `f8d4a4f959` | G09 | `YUnitFxWork.phase` / `paused` |
| `9dd526da45` | G10 | `YStratumCfgEntry.block` / `floor`, `YStratumCfg.selectedFloor` / `selectedBlock` |
| `38ae6ce7c4` | G11 | `YTimerWork.startRequested` / `frozen` (+ the parameter of `Y_TimeLimit_SetFrozen`) |
| `fd3a8f7df3` | G12 | 115 header comments + the respelling of 6 placeholders in three docs and one registry comment |
| `bc8ad491a5` | - | the 150 `name_reviewed.txt` lines |
| `3e302439b7` | - | one bare LF in a CRLF header (my G06 comment) found by `decomp_lint` C002 / `eol_check` |
| `2cd2bb0b4e` | - | readability ratchet after the retypes (below) |

Every group tip was verified on epyc against the baseline report (all 14,049 functions by address): `first-party functions scanned: 8245, MATCH 8238, NONMATCHING 7, COMPILE_ERROR 0`, `14049 14049 differences: []` for G01, G02,
G03, G04 (after the btlEffect fix), G05, G06, G07, G08, G09, G10, G11 and G12.

## Differences from the list, skips, and what the gates made me do

1. **G04 / btlEffect.c**: the first G04 run had **171 COMPILE_ERRORs** in `src/Battle/btlEffect.c`. It declares `extern void func_0045a430;` and `func_0045af70;` old-style on purpose ("retail calls these two without
   narrowing or, for func_0045a430, without an argument"; `config/name_twins_allowlist.txt` listed the two address groups). The rename joined those spellings with `y_timeLimit.h`'s prototypes (`char` / `u8` parameters) and the unit
   redeclared them. btlEffect.c keeps `func_0045a430` / `func_0045af70` for those two views (comment extended; the third call there, `Y_TimeLimit_GetSeconds`, is renamed); the two twin-allowlist lines went with the rename (only one
   address-spelled identifier of each remains). Folded into the G04 commit.
2. **Stale externs (prep)**: only the five Yajima *globals* named in the review were removed from the four vendor units; the `extern code fclEaseInterpolate;` / `FUN_00421fe0;` style function externs there stay (the rename tool respells
   them; `fclEaseInterpolate` itself is not renamed: its wrong-existing row is LOW).
3. **007ce6dc (G05)**: `char cGpffffb9ec;` / `u8 uGpffffb9ec;` (two tentative definitions in y_misc.c) and `extern s8 DAT_007ce6dc;` (header) were one retail byte under three types. One `s8 gSmapDrawReady;` definition in y_misc.c and one
   extern in y_misc_internal.h; status-identical (the `== '\x01'` test is `== 1`). It is registered by hand (`symbols_recovered.txt`, `name_sources.txt`) because the placeholder spellings were gone before `rename_data.py` ran.
   `gp0xffffb9b4` and `gYFollowerDash` are *registered* names, so they went through `tools/rename.py` with `"old"` (not `rename_data.py`). The header comments of `gYFollowersDispersed`, `YUnitWork.dispersed` are rewritten (no more "dash").
4. **Literals (G05)**: `tools/lit_inline.py` found 0 names first: the four task-name strings were also quoted by `DAT_...` in comments of y_misc_internal.h ("Work of the marker task named DAT_006b44f0") and in the reasons of 12
   name_sources lines; those say the literal now, then `lit_accept.py` accepted all four.
5. **G06** is applied (optional commit). Extras: the static `sSmapCfgEntryTable` (the default `{block, 0, floor}` table; the `{1,0,1}, {1,0,5}, ... {2,0,25}` rows are the proof of the field order) became `sStratumCfgEntryTable`; the
   header comment of the struct no longer says "Smap/lmap event configuration".
6. **The two retypes** (the reviewer's notes):
   - Kyoto NPC work: the 12 sites -> `YUnitFxWork` as listed, then `unk_07` / `unk_08` -> `phase` / `paused` (G09). One more field followed: FUN_00459790's `work->cueTask` (6 uses) is YUnitFxWork's `waitTask` (offset 0x10, `KwlnTask*`; nothing
     else used `YUnitWork.cueTask`). y_stparts.c: 121 rows status-identical.
   - Enemy helpers -> `YUnitCtlWork`: six hold MATCH (FUN_0044e530, FUN_0044f060, FUN_00454110, `Y_StParts_SetEneMode`, FUN_00454400, `Y_StParts_IsWithinSpawnRadius`: `unk_01` -> `unitIndex`, `unk_02` -> `mode`, `unk_18` ->
     `targetPc`). **Two do not**: `Y_StParts_SetEnemiesPaused` (10 edit instructions) and FUN_004533e0 (14): retail stores the incoming `u8` register unchanged into byte 0x40 / 0x41, the `YUnitCtlWork` fields `paused` / `unk_41` are signed
     `char` and the store narrows (`dsll32` / `dsra32`, then `sb` of the narrowed copy). They stay on the `YUnitWork` alias (`enemyPaused`, `unk_41`), which keeps two enemy-slot-index uses of `YUnitWork.unk_01` in
     `Y_StParts_SetEnemiesPaused`. **So `YUnitWork.unk_01` -> `mode` is NOT applied** (as the note said: "if that retype doesn't hold MATCH, skip the rename and say so"). The two `unk_02` reads of enemy rows in y_misc.c (`Y_UnitRowMode`,
     FUN_0043c7f0) also stay on `YUnitWork.unk_02` (`u8`; the `char` `mode` would load signed).
   - `YUnitCtlWork.unk_03/04/05` are renamed in `YUnitCtlWork` only, as the list says; the `YUnitWork` view of the same bytes keeps its names except in the six retyped helpers.
7. **Readability ratchet** (`ninja readability` failed on the first gate run: `field_unk_untouched` 1519 -> 1522, `magic_site` +2, Yajima area +3 / +2). Both were effects of the retypes, not new debt: (a) `YUnitWork.unk_03 / 05 / 06 / 07 / 08 /
   18` lost their last user (the macro fields are shared with `YNpcThinkWork`, which had them untouched already): they are `pad_0003` ... `pad_0018` in the macro now (same offsets and sizes), `YNpcThinkWork` gets the same names; (b) the
   five compares of `YUnitFxWork.phase` with 8 joined the key of the earlier sites (the key needs >= 3 literal sites): the eight literals are `#define Y_KYOTO_NPC_PHASE_WAIT 8` (FUN_00459e00 returns 1 only when every other Kyoto NPC is
   in phase 8, and the notice check puts the patrolling peers into it). Commit `2cd2bb0b4e`; the readability baseline was lowered at the end (below).
8. **Truncated comment texts**: the list's G12 texts were cut off mid-sentence in seven rows (the cut sits at a `.` of an identifier path, `...savedY.x`, `...(func_001c6d70.`): 0042a550 (RevealSmapCells), 0042c0a0 (DrawSmapPartySymbol,
   the poison symbol), 00431aa0 (LeftHand), 00439f60 (FollowerSeesFoe), 0043b980 (ChooseFollowerCureSkill), 0044fab0 (DetectParty), 00459790 (the hiding sight check). I re-read the bodies and completed them with what the code shows.
   Two callees that stay medium are spelled as placeholders (`FUN_00452f70` instead of `Y_StParts_FindStairsEntrancePos`, `FUN_004343d0` instead of `Y_Misc_BuildFollowerRoute`), and the renamed fields follow (`phase`, `chaseState` twice).
   **Skipped**: 0045afd0 (`yTimeTrackAppendKey`): its description is already above the marker. The comments sit directly above the `// FUN_` marker (below pragma / measured-note blocks), 118 columns, line endings kept. Where an older note
   also sits there (FUN_00457a40, `Y_StParts_StepEneAroundTarget`) both stay; the note of FUN_00457a40 says `phase` now.
9. **Header comments of the new fields** (25 rows): each declaration in y_misc_internal.h carries a comment saying what the code does with it (writers, readers, values), e.g. `YUnitWork.soloBattleState` (0 look for a foe, 1 walk to 200 units
   from it, 2 start / join, 3 and 6 wait for the battle task, 4 afterwards), `aidKind` (2 cure itself, 3 cure another member, 4 revive: the three callers of FUN_00457340), `YStratumCfg.selectedBlock` / `selectedFloor`. The comment of
   `gYFollowersDispersed` and of the macro field say "dispersed" (the retail labels DISPERSION / GATHER), not "dash".
10. **Parameters / locals not applied**: the review screened the 256 `params_locals` pairs mechanically only (it read none of them); 120 of the 174 HIGH rows carry some. The one concrete note (`floorNumber` for 00448060 / 00448cf0) belongs
    to two functions whose names stay medium. I did not apply unreviewed parameter names. One parameter was renamed with its field: `Y_TimeLimit_SetFrozen(char frozen)` (it was `enabled`).
11. **Files outside src/Yajima touched by call-site respelling** (the rename tool rewrites every spelling): `src/Kosaka/Field/k_event.c` (130 lines), `k_field.c`, `k_fldFrame.c`, `k_unit.c`, `src/Kosaka/k_battle.c`, `src/Kosaka/k_command.c` (the
    kos batch's file: 14 call sites only: `Y_Misc_SetSmapDrawVisible`, `Y_Misc_DisperseFollowers` / `GatherFollowers`, `Y_Misc_IsFollowerInSoloBattle`, `Y_StParts_SaveThinkStates`, `Y_TimeLimit_GetSeconds`), `include/Kosaka/Field/k_unit.h`
    (two comments), `src/Battle/btlEffect.c`, the four `src/rw` units, `docs/matching-levers.md`, `recovery_playbook.md`, `y_misc_tu_boundary_evidence.md`. Expect trivial conflicts with a work branch / a work branch where they
    rename or touch the same lines.
12. **Medium names whose comments are applied**: a comment above a function that keeps `FUN_` (e.g. FUN_00458cb0 `CheckKyotoNpcNotice`, FUN_0043bf50 `UpdateFollowerReviveApproach`, FUN_00448060 `DrawFloorListRow`) describes the body and does not
    claim the unapplied name.
13. **Boundary note (nothing moved)**: the hero name-entry screen (M_NameEntry / M_Name_KeyProc, `camp/i_nameent01.spr`, `datSetHeroNameParts`, events 447/448) is about 70% of y_timeLimit.c (0x45afd0 onward) and shares only the file with
    the clock; `Y_StParts_UpdateTimeLimitDrawTask` / `Create...` / `Destroy...` / `RequestTimeLimitStart` (0x45a020-0x45a400) sit at the end of y_stparts.c with a `Y_StParts_` prefix while their helpers open y_timeLimit.c with `Y_TimeLimit_`.
    Both are the boundary batch's: the prefix split is a symptom. `YUnitWork.cueTask` has no user left (its comment still describes the old alias).

## The merges and the readability baseline

The batch ran while w4-evt, w4-kos (560) and w4-kfld (561) landed; `p3fes-complete` was merged five times, the final gates ran on the tip against the baseline report.

| merge | what | conflicts and how they were resolved |
| --- | --- | --- |
| `200e23e342` | `b3fb847faa` (w4-evt, before) | the tails of `config/name_sources.txt` (150 lines of this batch + 361 of w4-evt) and `config/symbols_recovered.txt`: both sides kept; `k_event.c` / `k_field.c` / the docs merged without a conflict |
| `8c40a0b09c` | `a0bc51d5d6` | `progress/metrics.json` only |
| `f62c024cb4` | `0ec16b6792` (w4-kos, before) | `name_sources.txt` tail (both), `readability_baseline.json` + `docs/readability.md` (theirs, regenerated after), `y_misc.c` / `y_stparts.c` / `k_unit.c` (this batch's side, then the callee names the kos batch gave: `K_VPad_SetControlFlags`, `MT_Scene_SetModelIconById`, `K_Support_GetIdleAnimId`, `MT_Scene_DestroyRes`), `k_command.c` (their side, then `FUN_0043a230` -> `Y_Misc_IsFollowerInSoloBattle`) |
| `293c58e1fe` | `353ee8a0bb` (w4-kfld merged with, "batch updates before"; the commit message says `dcaab42d8c`, the tip I read when I started the merge: `git merge` took the tip that existed minutes later) | 8 files: `name_sources.txt` (both), readability files (theirs), `retail_view_allowlist.txt` (theirs, then this batch's names), `y_misc_internal.h` / `y_misc.c` / `y_stparts.c` (this batch's side, then the other batches' 162 callee names: 28 respellings), `k_event.c` (their side, then 6 of this batch's names). <worktree> does this resolution mechanically |
| `f17be0ce2a` | `794b142c03` | `progress/metrics.json` only |
| `56087ee462` | (fix) | `K_Scene_001a0250` -> `K_Scene_IsRandomDungeonFloor` in y_misc.c (6 call sites): the kfld batch renamed a *module-address* name; my side kept the old spelling and the placeholder respelling of the merge only knows `FUN_` / `func_`. `reloc_audit` ("no address" for `K_Scene_001a0250`) and `proto_conflicts` ("y_misc.c: 1 call(s) with no prototype, baseline allows 0") found it; the first verify had not (the call linked by name only) |

The readability baseline was lowered at each merge with `python tools/readability.py --update --write-docs` (`adc27002f5` at, `d951261040` at the first merge, `9568ef194a` at the second): at the last one `fn_placeholder` 3,044 -> 2,899 (the baseline of
the other batches already contained their own gains), `fn_ph_refs` 12,208 -> 11,583, `fn_nocomment` 1,217 -> 1,110, `field_unk_touched` 521 -> 491, `field_unk_untouched` 1,513 -> 1,505, `data_placeholder` 367 -> 360, `data_ph_refs` 739 -> 729, `magic_key` 1,681 -> 1,680,
`magic_site` 25,734 -> 25,731.

## Gates (epyc, `~/p3decomp/w4y`, tip `56087ee462`; `batch.out`)

Quoted from the final run (epyc UTC clock, 12:00:08 - 12:21:22). Earlier full runs found three things this batch then fixed: `decomp_lint` C002 + `eol_check` (one bare LF in y_misc_internal.h: `3e302439b7`), `ninja readability` (item 7 above: `2cd2bb0b4e`), and at the
 merge `reloc_audit` + `proto_conflicts` (the `K_Scene_001a0250` spelling: `56087ee462`). Full passing runs on the intermediate trees: merge `batch.out`, `batch.out`; merge `batch.out`.

| gate | result |
| --- | --- |
| full `tools/verify.py` vs the baseline report | `first-party functions scanned: 8245`, `MATCH 8238 (99.9%)`, `NONMATCHING 7`, `COMPILE_ERROR` 0; `14049 14049 differences: []` (status-identical) |
| `reloc_audit --gate` | rc=0, "0 functions reference at least one call target that is not the address retail calls." |
| `name_audit --gate` (truth gate, retail ELF mounted) | rc=0, "name truth gate: no finding beyond the baseline (16 on the debt list)"; p4-body / p4-weak skipped (no Persona 4 checkout in the container) |
| `name_dupes --gate` / `name_truth --gate` | rc=0 / rc=0, "every registered address has one name" |
| `return_audit --gate` | rc=0, "2907 finding(s): 152 hard (9 first-party, 143 third-party), 0 new, 0 allowlist/baseline problem(s)" |
| `defuse_check --gate` | rc=0, "conflicts: 0 \| sites: 0 \| allowed: 33 \| stale: 0" |
| `ninja protos lint literals data reloc defuse` | rc=0 (`decomp_lint: 560 files, 0 findings`) |
| `proto_conflicts --gate --lint` | rc=0 |
| `eol_check 794b142c03` | "34 changed file(s); 0 with a wrong line ending" |
| `plausibility_audit --gate --callcast --unions --unions2 --puns --launder --pragmas --rwslots --argcast` | rc=0, every findings |
| `ninja readability` | rc=0, "readability gate: no count above the baseline" (the baseline was lowered with `--update --write-docs` first; the unit-level warnings, e.g. `fclCombineEffect.c` / `btlAction.c`, are area warnings that exist at the base) |
| `gen_game_ids.py --check` | rc=0 on this PC (it needs the ISO, which epyc has not; the batch touches no game-id header) |
| `configure.py --force-split` + `ninja` | rc=0, `loadable image sha1: 9203646d9aa48ff24eb4ba4b328b02df468a9483  OK`, `SLUS_216.21 sha1: 3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb  OK`, `check config/checksum.sha1` ran |
| `link_report` vs a fresh base build of `353ee8a0bb` (`~/p3decomp/w4yb`, `linked_report.base561pre.json`; `794b142c03` differs from it by `progress/metrics.json` only) | "258 candidate units: 258 eligible, 0 not linked; 9396 from C, 3797 from retail's bytes (3 of them matched functions demoted by the link checks)" on both sides; scalar fields equal except `plan_sha1` (it hashes names); `linked_functions` 9396 / 9396, same addresses; **146 entries differ, all in the `name` field** (the 146 renames) |
| `progress.py --check-dir progress` | "game code 99.79% (8,238 of 8,245 functions, 3,525,924 of 3,533,252 bytes), whole executable 74.80%" (unchanged) |
| `pytest -q tests` | 1261 passed, 4 skipped, 12 subtests passed in 391.00s |

The first runs' failures, for the record: `decomp_lint` C002 "mixed line endings: 952 CRLF and 1 bare LF" in include/Yajima/y_misc_internal.h (my two-line header comment, G06; `eol_check` too); `ninja readability`: `field_unk_untouched` 1,522 > 1,519, `magic_site` 25,736 > 25,734
(item 7); `gen_game_ids.py --check` cannot run on epyc (no ISO); at `reloc_audit` and `proto_conflicts` (the `K_Scene_001a0250` spelling).

## Orpheus references (`git grep` in Orpheus `origin/main`, excluding parked / p4 / the decomp submodule: <worktree>)

- the old spellings of the 146 renamed addresses (`FUN_` / `func_`, any hex case): **8 hits in 6 files**: `UPSTREAM.md:18` (prose of the pin entry), `config/mirror_fixes_late.txt:69` (a text-keyed fix of `src/Battle/btlEffect.c`: `func_0045a430;`, **still matches**: btlEffect.c keeps that spelling,
  item 1) and **`:75` (keyed on the text `FUN_00456410;` of `src/Yajima/y_misc.c`: the call reads `Y_StParts_RequestReportEndGather;` after this branch, so the mirror fix needs respelling when the submodule pin moves)**, `docs/p3/M3-REPORT.md:447` (prose),
  `tools/mipsdiff/sigs.txt:556` and `:635` (address-keyed rows `00421760 func_00421760`, `0043c180 func_0043c180`), `tools/p3/routes/README.md:127` and `kyoto-hotspring-hide.route:2` (route comments quoting `FUN_00424f80`).
- the old names, globals, types and fields (`gYFollowerDash`, `gp0xffffb9b4`, `cGpffffb9ec`, `uGpffffb9ec`, `DAT_007ce6dc`, `gYSmapCfg`, `YSmapCfg*`, `Y_StParts_RequestTimerStop`, `sSmapCfgEntryTable`, `stopRequested`, `unk_1218` ..., `unk_938`, `unk_864`,
  `flag18`, the four `DAT_006b...` strings, `->dash` / `.dash`): **0 hits**.


## Appendix: the renames

### G01: y_lmap.c (10 names)

| address | was | now |
| --- | --- | --- |
| 00421760 | `FUN_00421760` | `Y_Misc_GetLmapProcTaskSlot` |
| 00421ef0 | `FUN_00421ef0` | `Y_Misc_IsLmapProcDone` |
| 00421f20 | `FUN_00421f20` | `Y_Misc_InitScrCmdState` |
| 00421fb0 | `FUN_00421fb0` | `Y_Misc_FreeScrCmdState` |
| 00421fe0 | `FUN_00421fe0` | `Y_Misc_EaseValue` |
| 004222d0 | `FUN_004222d0` | `Y_Misc_EaseVec2` |
| 00423b50 | `FUN_00423b50` | `Y_Misc_GetLMapMenuSelectedPlace` |
| 00423b70 | `FUN_00423b70` | `Y_Misc_IsLMapMenuPlaceChosen` |
| 00423c10 | `FUN_00423c10` | `Y_Misc_SelectLMapMenuPlace` |
| 00423cd0 | `FUN_00423cd0` | `Y_Misc_PlaceLMapMenuSprites` |

### G02: y_misc.c (77 names)

| address | was | now |
| --- | --- | --- |
| 00424310 | `FUN_00424310` | `Y_Misc_ScrCmd_CALL_LMAP` |
| 00424370 | `FUN_00424370` | `Y_Misc_ScrCmd_LMAP_START_MODEL_MOVE` |
| 004243d0 | `FUN_004243d0` | `Y_Misc_ScrCmd_LMAP_SET_AVAILABLE_PLACES` |
| 00424470 | `FUN_00424470` | `Y_Misc_ScrCmd_LMAP_REQUEST_QUIT` |
| 00424480 | `FUN_00424480` | `Y_Misc_ScrCmd_LMAP_WAIT_MODEL_MOVE` |
| 004244e0 | `FUN_004244e0` | `Y_Misc_ScrCmd_COUNT_MEMBER_COLLECTED_ITEMS` |
| 004245c0 | `FUN_004245c0` | `Y_Misc_ScrCmd_GET_MEMBER_COLLECTED_ITEM_ID` |
| 00424730 | `FUN_00424730` | `Y_Misc_ScrCmd_GET_MEMBER_COLLECTED_ITEM_COUNT` |
| 004249b0 | `FUN_004249b0` | `Y_Misc_ScrCmd_CLEAR_MEMBER_COLLECTED_ITEMS` |
| 00424b60 | `FUN_00424b60` | `Y_Misc_ScrCmd_PARTY_TALK_ASK_HEAL` |
| 00424f80 | `FUN_00424f80` | `Y_Misc_ScrCmd_CLEAR_FOLLOWER_MOVE_POINTS` |
| 00425020 | `FUN_00425020` | `Y_Misc_ScrCmd_START_STRATUM_PARTS` |
| 00425070 | `FUN_00425070` | `Y_Misc_ScrCmd_WAIT_STRATUM_PARTS` |
| 00425190 | `FUN_00425190` | `Y_Misc_ScrCmd_STRATUM_CFG_ADD_ENTRY` |
| 00425360 | `FUN_00425360` | `Y_Misc_ScrCmd_START_KYOTO_NPC_PATROL` |
| 004253d0 | `FUN_004253d0` | `Y_Misc_ScrCmd_SET_SMAP_MARKER` |
| 00425480 | `FUN_00425480` | `Y_Misc_ScrCmd_CREATE_TIME_LIMIT` |
| 004255d0 | `FUN_004255d0` | `Y_Misc_ScrCmd_FREEZE_TIME_LIMIT` |
| 00425640 | `FUN_00425640` | `Y_Misc_ScrCmd_GET_TIME_LIMIT_SECONDS` |
| 00425d50 | `FUN_00425d50` | `Y_Misc_GetLmapModelTransitionAnim` |
| 00426090 | `FUN_00426090` | `Y_Misc_GetLmapMoveTaskSlot` |
| 004264d0 | `FUN_004264d0` | `Y_Misc_CreateLmapModelMoveTask` |
| 00426590 | `FUN_00426590` | `Y_Misc_UpdateTmxDispProcTask` |
| 00427640 | `FUN_00427640` | `Y_Misc_DestroyTmxDispProcTask` |
| 00427830 | `FUN_00427830` | `Y_Misc_CreateTmxDispExProcTaskAutoPriority` |
| 00427a10 | `FUN_00427a10` | `Y_Misc_CreateTmxDispExProcTask` |
| 00427bf0 | `FUN_00427bf0` | `Y_Misc_CreateTmxDispExSizedProcTask` |
| 00427db0 | `FUN_00427db0` | `Y_Misc_SetTmxDispPosition` |
| 00427de0 | `FUN_00427de0` | `Y_Misc_SetTmxDispColor` |
| 00427e20 | `FUN_00427e20` | `Y_Misc_SetTmxDispSize` |
| 00427e50 | `FUN_00427e50` | `Y_Misc_SetTmxDispHidden` |
| 00429e80 | `FUN_00429e80` | `Y_Misc_SetSmapDrawVisible` |
| 00429e90 | `FUN_00429e90` | `Y_Misc_SetSmapDrawFixedPosition` |
| 0042a550 | `FUN_0042a550` | `Y_Misc_RevealSmapCells` |
| 0042ac60 | `FUN_0042ac60` | `Y_Misc_LoadSmapFloorTextures` |
| 0042adb0 | `FUN_0042adb0` | `Y_Misc_UpdateSmapFloorTilePositions` |
| 0042b050 | `FUN_0042b050` | `Y_Misc_DrawSmapFloorPartyArrows` |
| 0042b540 | `FUN_0042b540` | `Y_Misc_DrawSmapFloorEnemyArrows` |
| 0042ba50 | `FUN_0042ba50` | `Y_Misc_CreateSmapFloorTileSprites` |
| 0042bc10 | `FUN_0042bc10` | `Y_Misc_CreateSmapFloorCursor` |
| 0042bd80 | `FUN_0042bd80` | `Y_Misc_CreateSmapCellTileSprites` |
| 0042bfd0 | `FUN_0042bfd0` | `Y_Misc_CreateSmapCursor` |
| 0042c0a0 | `FUN_0042c0a0` | `Y_Misc_DrawSmapPartySymbol` |
| 0042cfc0 | `FUN_0042cfc0` | `Y_Misc_DrawSmapEnemySymbols` |
| 0042dd90 | `FUN_0042dd90` | `Y_Misc_DrawSmapMarkers` |
| 0042ea60 | `FUN_0042ea60` | `Y_Misc_DrawSmapObjects` |
| 0042f440 | `FUN_0042f440` | `Y_Misc_DrawSmapTeleportMarker` |
| 00430780 | `func_00430780` | `Y_Misc_DrawSmapPartySparkle` |
| 00430a40 | `FUN_00430a40` | `Y_Misc_ResetSmapPartySparkles` |
| 00431aa0 | `FUN_00431aa0` | `Y_Misc_PickFollowerDirectionLeftHand` |
| 00432050 | `FUN_00432050` | `Y_Misc_PickFollowerDirectionRightHand` |
| 00432600 | `FUN_00432600` | `Y_Misc_PickFollowerDirectionStraightThenRight` |
| 00433160 | `FUN_00433160` | `Y_Misc_FindFollowerUnvisitedDirection` |
| 00433810 | `FUN_00433810` | `Y_Misc_GetSmapRoomAnchor` |
| 00433de0 | `FUN_00433de0` | `Y_Misc_ExpandFollowerPathSearch` |
| 00434d30 | `FUN_00434d30` | `Y_Misc_DisperseFollowers` |
| 00434e60 | `FUN_00434e60` | `Y_Misc_GatherFollowers` |
| 00434f70 | `FUN_00434f70` | `Y_Misc_ResetFollowerAndSmapState` |
| 00435060 | `FUN_00435060` | `Y_Misc_SetFollowersPaused` |
| 004350e0 | `FUN_004350e0` | `Y_Misc_SetFollowersPausedExcept` |
| 004352e0 | `FUN_004352e0` | `Y_Misc_IsAnyFollowerPaused` |
| 004353f0 | `FUN_004353f0` | `Y_Misc_GetUnitThinkMode` |
| 00435660 | `FUN_00435660` | `Y_Misc_FindPoisonedMemberNear` |
| 00435810 | `FUN_00435810` | `Y_Misc_FindBestStatusCureMember` |
| 004359f0 | `FUN_004359f0` | `Y_Misc_PlanFollowerRoute` |
| 00435c00 | `FUN_00435c00` | `Y_Misc_UpdateFollowerFollowMode` |
| 00438010 | `FUN_00438010` | `Y_Misc_UpdateFollowerExploreMode` |
| 00439400 | `FUN_00439400` | `Y_Misc_CheckFollowerChestSight` |
| 00439520 | `FUN_00439520` | `Y_Misc_UpdateFollowerSoloBattleMode` |
| 00439f60 | `FUN_00439f60` | `Y_Misc_FollowerSeesFoe` |
| 0043a230 | `FUN_0043a230` | `Y_Misc_IsFollowerInSoloBattle` |
| 0043a2f0 | `FUN_0043a2f0` | `Y_Misc_UpdateFollowerReport` |
| 0043b980 | `FUN_0043b980` | `Y_Misc_ChooseFollowerCureSkill` |
| 0043bc20 | `FUN_0043bc20` | `Y_Misc_CountMemberBadStatuses` |
| 0043bda0 | `FUN_0043bda0` | `Y_Misc_ChooseFollowerReviveSkill` |
| 0043c180 | `FUN_0043c180` | `Y_Misc_FindSamarecarmUser` |
| 0043c340 | `FUN_0043c340` | `Y_Misc_FindRecarmUser` |

### G03: y_stparts.c (44 names)

| address | was | now |
| --- | --- | --- |
| 00449d10 | `FUN_00449d10` | `Y_StParts_ClearSpriteCounters` |
| 00449ed0 | `FUN_00449ed0` | `Y_StParts_InitStratumCfg` |
| 00449fa0 | `FUN_00449fa0` | `Y_StParts_FreeStratumCfg` |
| 0044a240 | `FUN_0044a240` | `Y_StParts_DrawSprite` |
| 0044a330 | `FUN_0044a330` | `Y_StParts_DrawSprite2` |
| 0044a630 | `FUN_0044a630` | `Y_StParts_HideAllSprites` |
| 0044af60 | `FUN_0044af60` | `Y_StParts_UpdateEneWanderMode` |
| 0044b7d0 | `FUN_0044b7d0` | `Y_StParts_UpdateEneWanderModeOpenField` |
| 0044beb0 | `FUN_0044beb0` | `Y_StParts_UpdateEnePursuitMode` |
| 0044d600 | `FUN_0044d600` | `Y_StParts_UpdateEnePursuitModeOpenField` |
| 0044dfc0 | `FUN_0044dfc0` | `Y_StParts_UpdateEneEngageMode` |
| 0044e560 | `FUN_0044e560` | `Y_StParts_PickEneWanderDirection` |
| 0044f1c0 | `FUN_0044f1c0` | `Y_StParts_IsWithinDistance` |
| 0044f270 | `FUN_0044f270` | `Y_StParts_GetDistance` |
| 0044fab0 | `FUN_0044fab0` | `Y_StParts_DetectParty` |
| 0044ffb0 | `FUN_0044ffb0` | `Y_StParts_DetectHeroOpenField` |
| 00452010 | `func_00452010` | `Y_StParts_FindReaperSpawnPos` |
| 004532d0 | `FUN_004532d0` | `Y_StParts_SetEnemiesPaused` |
| 004534b0 | `FUN_004534b0` | `Y_StParts_ExpandEnePathSearch` |
| 00453ed0 | `FUN_00453ed0` | `Y_StParts_PlanEneRoute` |
| 004543c0 | `FUN_004543c0` | `Y_StParts_SetEneMode` |
| 00454520 | `FUN_00454520` | `Y_StParts_IsWithinSpawnRadius` |
| 00455b50 | `FUN_00455b50` | `Y_StParts_SaveThinkStates` |
| 00455cf0 | `FUN_00455cf0` | `Y_StParts_ClearSavedThinkStates` |
| 004561f0 | `FUN_004561f0` | `Y_StParts_UpdateIconVertices` |
| 00456400 | `FUN_00456400` | `Y_StParts_SetIconVisible` |
| 00456410 | `FUN_00456410` | `Y_StParts_RequestReportEndGather` |
| 00456450 | `FUN_00456450` | `Y_StParts_RequestReportFindStair` |
| 00456490 | `FUN_00456490` | `Y_StParts_RequestReportFindEscape` |
| 004564e0 | `FUN_004564e0` | `Y_StParts_RequestReportTired` |
| 00456530 | `FUN_00456530` | `Y_StParts_RequestReportFindDeath` |
| 00456580 | `FUN_00456580` | `Y_StParts_RequestReportStartBattle` |
| 004565d0 | `FUN_004565d0` | `Y_StParts_RequestReportCatchCold` |
| 00456620 | `FUN_00456620` | `Y_StParts_RequestReportOpenBox` |
| 00456670 | `FUN_00456670` | `Y_StParts_FollowerCureSelf` |
| 00456a90 | `FUN_00456a90` | `Y_StParts_FollowerCureMember` |
| 00456ea0 | `FUN_00456ea0` | `Y_StParts_FollowerReviveMember` |
| 00457470 | `FUN_00457470` | `Y_StParts_SetupKyotoNpcRow` |
| 00458850 | `FUN_00458850` | `Y_StParts_StartKyotoNpcPatrol` |
| 00458890 | `FUN_00458890` | `Y_StParts_PauseKyotoNpcs` |
| 00458930 | `FUN_00458930` | `Y_StParts_ResumeKyotoNpcs` |
| 00458bb0 | `FUN_00458bb0` | `Y_StParts_DestroyKyotoNpcRows` |
| 00459d60 | `FUN_00459d60` | `Y_StParts_DestroyKyotoNpcFxTasks` |
| 0045a3e0 | `Y_StParts_RequestTimerStop` | `Y_StParts_RequestTimeLimitStart` |

### G04: y_timeLimit.c (15 names)

| address | was | now |
| --- | --- | --- |
| 0045a430 | `FUN_0045a430` | `Y_TimeLimit_SetFrozen` |
| 0045a490 | `FUN_0045a490` | `Y_TimeLimit_DrawClock` |
| 0045ace0 | `FUN_0045ace0` | `Y_TimeLimit_UpdateCountdown` |
| 0045af40 | `FUN_0045af40` | `Y_TimeLimit_GetSeconds` |
| 0045af70 | `FUN_0045af70` | `Y_TimeLimit_SetPaused` |
| 0045b620 | `FUN_0045b620` | `yTimeLimitDrawScaledSprite` |
| 0045b8f0 | `FUN_0045b8f0` | `yTimeLimitMoveGridCursor` |
| 0045bcb0 | `FUN_0045bcb0` | `yTimeLimitInsertGlyph` |
| 0045bd90 | `FUN_0045bd90` | `yTimeLimitUpdateInput` |
| 0045c530 | `FUN_0045c530` | `yTimeLimitDrawIdlePulse` |
| 0045c8c0 | `FUN_0045c8c0` | `yTimeLimitDrawButton` |
| 0045cdd0 | `FUN_0045cdd0` | `yTimeNameDrawSelections` |
| 0045ce90 | `FUN_0045ce90` | `yTimeNameDrawKeyboard` |
| 0045d990 | `FUN_0045d990` | `yTimeNameDrawReveal` |
| 0045eba0 | `FUN_0045eba0` | `Y_TimeLimit_IsMNameEntryDone` |

### Fields (25 rows)

| group | struct (offset) | was | now |
| --- | --- | --- | --- |
| G07 | YSmapDrawWork 0x864 | `unk_864` | `visible` |
| G07 | YSmapDrawWork 0x938 | `unk_938` | `partyShown` |
| G07 | YMarkWork 0x18 | `flag18` | `shown` |
| G07 | YSpriteWork 0x150 | `unk_150` | `hidden` |
| G07 | YIconWork 0x148 | `unk_148` | `visible` |
| G08 | YUnitWork/YNpcThinkWork 0x1214 | `dash` | `dispersed` |
| G08 | YUnitWork/YNpcThinkWork 0x1218 | `unk_1218` | `soloBattleState` |
| G08 | YUnitWork/YNpcThinkWork 0x1220 | `unk_1220` | `exploreState` |
| G08 | YUnitWork/YNpcThinkWork 0x1223 | `unk_1223` | `followState` |
| G08 | YUnitWork/YNpcThinkWork 0x1236 | `unk_1236` | `reportState` |
| G08 | YUnitWork/YNpcThinkWork 0x1238 | `unk_1238` | `aidActive` |
| G08 | YUnitWork/YNpcThinkWork 0x1239 | `unk_1239` | `aidKind` |
| G08 | YUnitWork/YNpcThinkWork 0x1254 | `unk_1254` | `reviveApproachActive` |
| G08 | YUnitWork/YNpcThinkWork 0x1255 | `unk_1255` | `reviveApproachStep` |
| G08 | YUnitCtlWork 0x03 | `unk_03` | `chaseState` |
| G08 | YUnitCtlWork 0x04 | `unk_04` | `wanderState` |
| G08 | YUnitCtlWork 0x05 | `unk_05` | `engageState` |
| G09 | YUnitFxWork 0x07 | `unk_07` | `phase` |
| G09 | YUnitFxWork 0x08 | `unk_08` | `paused` |
| G10 | YSmapCfgEntry 0x00 | `id` | `block` |
| G10 | YSmapCfgEntry 0x02 | `value` | `floor` |
| G10 | YSmapCfg 0xa2 | `unk_a2` | `selectedFloor` |
| G10 | YSmapCfg 0xa4 | `unk_a4` | `selectedBlock` |
| G11 | YTimerWork 0x05 | `stopRequested` | `startRequested` |
| G11 | YTimerWork 0x4c | `enabled` | `frozen` |

### Comments (115 applied, 1 skipped)

004245c0, 00424730, 00424880, 004249b0, 00424b60, 00425690, 004260a0, 00426590, 00427670, 00427830, 00427a10, 00427bf0, 00427e70, 004281f0, 0042a550, 0042aa40, 0042adb0, 0042b050, 0042b540, 0042bc10, 0042c0a0, 0042cd80, 0042cfc0, 0042dd90, 0042ea60, 0042f440, 004302b0, 00430630, 00430780, 00430bb0, 004312b0, 00431670, 00431880, 00431aa0, 00432050, 00432600, 00432bb0, 004339d0, 00433de0, 004343d0, 004344f0, 00434d30, 00434f70, 00435440, 00435660, 00435810, 004359f0, 00435c00, 00437e80, 00439520, 00439f60, 0043a2f0, 0043a9d0, 0043b980, 0043bda0, 0043bf50, 0043c180, 0043c340, 0043c500, 00447ad0, 00447e70, 00448060, 00448cf0, 00449d60, 00449fe0, 0044a110, 0044a420, 0044a630, 0044a790, 0044a990, 0044aaf0, 0044ad20, 0044b7d0, 0044d600, 0044dfc0, 0044e560, 0044fab0, 0044ffb0, 004501b0, 00450b30, 00452010, 004523c0, 004534b0, 00453d90, 00454d00, 00454f50, 00455b50, 004561f0, 00456670, 00456a90, 00456ea0, 00457470, 00457a40, 00458630, 00458bb0, 00458cb0, 00459790, 0045a280, 0045a490, 0045ace0, 0045b4e0, 0045b620, 0045b8f0, 0045d990, 0045df00, 0045e3e0, 0045e8c0, 00421de0, 00422670, 004229d0, 00422ce0, 00423790, 004238b0, 00423c10, 00423cd0

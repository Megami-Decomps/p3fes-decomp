# Recovery inventory 44: w1-ai: readability wave 1, the AI / voice / boss / effect / camera batch (apply)

(from `p3fes-complete` `59188ce24` =; status reference the baseline report). Input: <worktree> (w1rev-ai's accepted list: 418 rows in
groups G01-G10, reasons and pattern notes in <worktree>). Applied in group order, one commit per group (plus four small follow-up commits, below). Nothing is merged or published.

| kind | rows | applied |
| --- | ---: | ---: |
| function renames (181 placeholders, 14 existing names: the wrong-existing rows and the `btl<Unit><addr>` module+address names) | 195 | **194** (`002c0f40` skipped, Differences 3) |
| header comments (accepted 171, corrected 9, accepted with a low-confidence name 15) | 195 | 195 (5 reworded, Differences 5) |
| field renames (9 members of 6 structs) + one type merge | 9 + 1 | 9 + 1 |
| data renames | 8 | 8 |
| parameter / local names | 10 | 10 |
| class of every new name | `inferred` | all 194 function names + `btlBossHasEventTask` + 8 data names carry a reason in `config/name_sources.txt` |

Every unit is status- and byte-identical: the full `tools/verify.py` against the baseline report has `differences: []` over all 14,049 rows after every group and at the tip (first-party
8,238 MATCH + 7 NONMATCHING of 8,245, 0 `COMPILE_ERROR`).

## Commits

| commit | group | content |
| --- | --- | --- |
| `13699cfe4` | G01 | `btlAICommand.c`: 108 AI script commands / helpers named after the retail AI tables, 43 comments; `btlAICommandScriptPickHpMin` replaces the reviewed row |
| `dc203631f` | G02 | `btlAIScript.c`: `btlAICommandNomalCheck`, 4 comments |
| `72765342a` | G03 | `btlEffect.c`: 15 effect / target-selection / AI helper names, 30 comments |
| `be235b454` | G04 | `btlCamera.c`: 6 camera names, 40 comments; the two `name_reviewed` `wrong` rows flip to `right` |
| `5d22b6d58` | G05 | `btlBoss.c`: 2 names, 2 comments |
| `77e4973ba` | G06 | `btlBossElizabeth.c`: the five boss dispatchers, 4 comments |
| `2311e41dc` | G07 | `btlVoice.c`: 58 voice / per-encounter boss hook names, 72 comments |
| `31591339a` | G08 | 9 struct fields (+ `btlBossHasPakTask` -> `btlBossHasEventTask`) |
| `f31794641` | G08 | retype: `BtlVoicePacket002e2be0` is `BtlVoiceRequest`, one definition in `btlVoice.h` |
| `beaabcd49` | G09 | 8 data names, `gBtlAiRecords` retyped, `protos_lint_baseline.json` `btlTarget.c` 1 -> 0 |
| `bd4db9b61` | G10 | 9 prototype / local names |
| `c9a5bbf4f` | G09 fix | the eight data names registered as `type:data` lines (Differences 4) |
| `64af0f29f` | G03 skip | `btlAICommandCollectSideUnits` goes back to `func_002c0f40` (Differences 3) |
| `8e01c3379` | eol | `btlVoice.h` ends with a newline (Differences 7) |
| `36744fff0` | ratchet | `config/readability_baseline.json`, `docs/readability.md`: 16 totals fell |

## Method

- **Tools**: `tools/rename.py` (functions, existing-name renames, all spellings repo-wide; its unit check needs the toolchain, which this PC does not have, so `--no-unit-check` through the wrapper
  `rn.py`, and the gates it runs were run separately with their whole output); the scoped libclang member renamer of <worktree> (`f1_scan.py` over all 206 units in 18 s, `f1_apply.py`:
  decl 9, uses 23, the counts of my `rg` of every field); a comment inserter (`comments.py`) that puts the text as a `/* ... */` block **directly above the `// FUN_` marker** (below any `#pragma` /
  measurement comments of the function, so `tools/readability.py`'s "comment block above the marker" sees it), keeps each file's line endings, and refuses a text that names an identifier the tree lacks
  (`ctokens.py`: it found the seven G07 comments that name `btlBossStart` / `btlBossOnActionCreate`, which G06 provides; the group order is what makes them true).
- **Build host (epyc-vps, the CI container, nice 19, 4 CPUs)**: `wai-ep.sh reset` pushes the branch and resets `~/p3decomp/wai`; `wai-full.sh` runs the full verify (1 min 47 s) and the compare with
  the baseline report (status, normalized_diff, object size, window, relocation offset / type / retail target of all 14,049 rows) after every group. Local gates after every group: `name_audit --gate`
  (with the retail ELF and the Persona 4 checkout, the truth gate's p4-* checks included), `name_dupes --gate`, `defuse_check --gate`.
- **What I read or decoded myself beyond the functions** (the reviewer's numbers were not taken on trust):
  - the AI condition table `0x006971b0` (72 records `{test, word, flag}`) and the pick table `0x006975e0` (37 rows `{callback, word}`) against the 90 G01 wrapper bodies (`chk_tables.py`: the selector literal, or the
    `gBtlAiPickTable[k]` index, or the `btlCond_*` predicate of each wrapper, read from the tree, against the retail word and the name suffix: all agree; the `ExcludingDown` names are the `*_ST` rows 21-28, the
    `Not*` names the `NOT*` rows, as the review says);
  - the camera state table `0x006939f0` (20-byte rows `{init, update, reenter, checksUnitFade, name}`): rows 23 / 24 `SKILL_EXEC_ONE` / `SKILL_EXEC_REC` update slots `0x2adc70` / `0x2adcc0` (G04), and the whole fourth
    column for the `checksUnitFade` comment (0 in the NULL, NOP, SKILL_EXEC_ONE, SKILL_EXEC_REC, WIN, CONDITION, ALL, ENEMY_ALL and TARGET_ONLY rows);
  - the data tables of G09: `0x696dcc` (14 command words, index 0 empty, 1 Attack .. 13 Rush), `0x696d90` (Attack, Skill, Item, Escape, Wait), `0x696c80` (60 `battle/effect/*.BED` paths), `0x696f30`
    (`{0x696e40, 0x696ed0, 0x696f00, 0x696e70, 0x696ea0}`), `0x696fb0` (`{50, 30, 10, 5, 5}`), `0x696fa0` (`64 00 00 00 | 3c 28 00 00 | 3c 1e 0a 00 | 28 1e 14 0a`), the list-menu root record `0x696e10`;
  - the 43 per-encounter hook call sites of G07 (`PlaceUnits`, `Start`, `OnActionCreate`, `EnemyDead`, `OnUnitLoad`): each sits under the `case 0x1xx:` its name carries (`1B1To1B3` under 1B1..1B3), 0 mismatches;
  - for the comments: the `btlAICommandSelectCandidates` flag words (`options & 1` = require a downed unit, `excludedFlags` 0x100000 = `UNIT_BADSTATUS_DOWN`) behind "only standing / only down" of G01's `...WeakSt/Dw`, `...NomalSt/Dw`.
  Bodies I read myself (the rest of the 195 rest on the review's reading, the mechanical checks above, and the fact that a rename or comment cannot change a byte): `btlAICommandSelectCandidates`, `btlAICommandStartScriptProcedure`,
  `btlAICommandSetUnitAction`, a sample of the G01 wrappers (`SideIdQueryMyHp`, `SideSwitchIdQueryMyWeak`, `002d0760`, the three `LowestHpWeak*` searches), `btlTargetSpawnActionProc`, `btlBossStartScriptProcedure` / `btlBossIsEventTaskRunning` / `btlBossInitEncounter` for the two `Battle` fields, the `BTLCAMERA_FLAG_UNK02` branch of `btlCameraUpdate` for `checksUnitFade`, `btlAnalyzeMarkElementKnown` /
  `btlAnalyzeIsElementKnown` and their callers for G10, `btlCameraInitStateWin` for its local.

## Differences from the list (and why)

1. **G01 `btlAICommandStartScriptProcedure(.., s32 procedureId)`** (it was `u32`): renaming `FUN_002c6f50` and `func_002c6f50` joined two declarations (btlTarget.c called the K&R spelling with `s32 work->procedureIndex`).
   With the prototype's `u32` the call changed argument order (`btlTargetSpawnActionProc` nd 8, `fnalign`: one `lw $a3` earlier); `s32` is the type the callers have (the unit-action setup passes a `u16`), every unit MATCH again
   (matching-levers E.6: the callee's parameter type decides argument materialisation). Same class as names-batch4's difference 1.
2. **Three `name_reviewed.txt` rows**: `btlAICommandAiUnlessHpMin 002cc450 right medium honesty-1` is replaced by `btlAICommandScriptPickHpMin 002cc450 right high w1rev-ai`; the two namerev1 `wrong` rows of the camera
   no-ops become `btlCameraUpdateStateSkillExecOne 002adc70 right high w1rev-ai` / `btlCameraUpdateStateSkillExecRec 002adcc0 right high w1rev-ai` (the tool had respelled them as `wrong ... -> <the same name>`).
   The two `name_sources` reasons lose "config/name_reviewed.txt has it as wrong".
3. **`002c0f40` -> `btlAICommandCollectSideUnits` is not applied** (commit `64af0f29f` puts it back; the G03 commit still has it). The truth gate's `outlier` check flags a name that claims another module
   (`btlTarget`, `btlAICommand`) while it sits in `btlEffect.c`: G03's `btlTargetSelectionCollectUnits`, `btlTargetSelectionCollectForSkill`, `btlAICommandCollectSideUnits`, `btlAICommandAnySideUnitMatches` add four
   lines to `config/name_truth_baseline.txt`, and three `btlPacketCreateUnitCounter / CreateHpRatio / CreateCastMessage` lines vanish (the two G03 `btlPacket*` renames give `btlEffect.c` five `btlPacket*` names, past the
   check's three-name threshold): net +1, and `unit_findings` (the `unit` + `outlier` lines of that file) is a `ninja readability` ratchet (82 > 81, area Battle 15 > 14: the first gate run failed on it). Keeping one of
   the four as a placeholder makes it net 0 (86 lines before and after); I kept three and left the one with the fewest callers (eight; `AnySideUnitMatches` has 33, `CollectForSkill` 14, `CollectUnits` 8 as well). The real fix is the
   boundary batch's (the functions belong to the units their names say); then `002c0f40` can take its name.
4. **G09 data names need their `type:data` line** (commit `c9a5bbf4f`). `tools/rename.py` renames the spellings and records the evidence, but the linker only knows a data symbol by its line in
   `config/symbols_recovered.txt` (docs/naming.md, "Giving data placeholders names": `tools/rename_data.py` writes it, and does not take the `PTR_...` spellings three of the eight carry). Without the lines the full
   build linked 9,386 functions from C and demoted 13 (ten matched functions that read the renamed tables: `002bc480`, `002bd6f0`, `002be2f0`, `002be390`, `002bf3f0`, `002c3770`, ...); the progress check and `link_report` said
   so. With the eight lines (`size:` where the table's length is certain: 0x30, 0x14, 0x38, 0x4, 0x14, 0x10) the build is back to 9,396 / 3,797 / 3 demoted, as. The verify/compare of a rename never sees this: only
   the link does (names-batch4's difference 4 was the same kind of blind spot).
5. **Comments**: five G01 texts name `func_...` neighbours instead of the proposer's names that are not in this list (`as PickLowestHpWeakUnitId` -> `as func_002cf450 (the lowest-HP unit weak to the given element)`: rows 002cf580,
   002cf6b0, 002cfc50, 002cfd80, 002d0150). 68 of the 195 comments sit on functions that are still placeholders (the medium / low renames of the review are not in this list: the 17 `ScriptFind...UnitId`,
   `btlCamera*` frame builders, the voice scene inits, ...); the comment states what the body does and quotes no name that is not in the tree. 44 targets have `#pragma` lines above the marker (and often a measurement comment): the
   new block goes between them and the marker (the function then counts as documented). Where a function already had a doc sentence (`btlAISelectWeightedEntry`, `btlBossCameraBuildSkillExecEcFrames`) both stay.
6. **Reasons**: G07's mechanical hook reasons said `the func_002f9c10 = btlBossOnActionCreate (high) arm` / `btl002facc0 = btlBossStart`: written with the final names (G06 provides them), `btlBoss002f6e00` in
   `btlVoiceStartBattleStartEvent`'s reason became `btlBossInitEncounter`; G08 respells `bossPakTask` / `bossFile` in the reasons that quote them; `btlAnalyzeMarkElementKnown`'s reason said its caller "passes ... the
   skill element": the caller (btlTarget.c) passes the skill id, which `func_003082f0` maps to the element index (G10's parameter is `skillId` for that reason); `gBtlAiRecords`' reason lost its process note ("retype in the
   same commit") and names the three readers. `btlBossHasEventTask` keeps the old line's runtime evidence (Orpheus fntrace) with the field name updated.
7. **`btlVoice.h` has no final newline at** and G07 renamed its last line (`func_002f5980` -> `btlBossOnActionCreate1B4`): `eol_check` read the changed line as an LF line in a CRLF file. The file ends with CRLF now.
8. **G08 type merge** (`BtlVoiceRequest`): `u16 index` (btlSupport.c's reader needs `lhu`; the creator's store is a halfword either way), `s16 unk_10` + 2 pad bytes kept (the creator's fourth argument is a halfword store; the
   reader never touches it; the list's "s32" would widen the store), `s32 state`. `btlSupport.c` includes `btlVoice.h` now and its local copy is gone; `btlVoice.c` and `btlSupport.c` byte-identical.
9. **G08 header comments** say what the member holds (offset, writer, reader): `BtlCameraStateEntry.checksUnitFade` lists its zero rows (read from the table), `Battle.bossEventProcedure` / `bossEventTask` the `AI_EVENT_%03X_*`
   script procedures and task, `B64CameraWork.elapsedFrames` (cleared by `btlCameraB64InitWork`, +1 per update), `BtlVoiceCameraWork.animId` gets `// 0x124. Mirrors BtlCamera.animId` (the list's "better fix: use
   BtlCamera instead of the mirror" is a retype I did not do).
10. **G10** `002e30a0`'s parameter and work-field rows were applied to `func_002e30a0` (still a placeholder: the review's `btlVoiceCreatePlayChannelPacket` is a medium row outside this list); `002c5fc0`'s row names the
    parameters of btlAICommand.c's extern (`u32 action, u32 target, short element, int flag`: the types are retail's view there; the definition in btlAIScript.c has the pointer types).
11. G06's `btlBossIsEventTaskRunning` reason keeps `gBtl->bossPakTask` at G06 time; G08 respells it.
12. `tools/protos_lint` ratchet (`config/protos_lint_baseline.json`, `btlTarget.c` 1 -> 0): G03 joined the `FUN_002bff60` / `func_002bff60` spellings, which gave btlTarget.c's call a prototype; it is in the G09 commit.

## Truth baseline, ratchets

- `config/name_truth_baseline.txt`: 86 lines before and after (+3 `outlier` lines of the three kept G03 names, -3 `btlPacket*` lines that no longer fire).
- `config/readability_baseline.json` / `docs/readability.md` (commit `36744fff0`, `readability.py --update --write-docs`, 16 totals fell): `fn_placeholder` 4,504 -> 4,324, `fn_ph_refs` 20,914 -> 20,743, `fn_nocomment` 2,376 -> 2,197,
  `data_placeholder` 390 -> 382, `param_ph_proto` 410 -> 400, `prov_known_wrong` 43 -> 41, `prov_upstream_unreviewed` 1,468 -> 1,467, `type_addr_named` 50 -> 49, `local_ph_def` 81 -> 80, `param_ph_def` 78 -> 77,
  `field_unk_touched` 554 -> 547; `magic_key` 1,829 -> 1,746 and `magic_site` 28,919 -> 27,019 fell too, which is not this batch's (areas this batch never touches fell too, `Camp` `magic_site` 4,385 -> 4,356: the committed baseline is older than the tree, the update picks up other batches' work). `unit_findings` unchanged (81).
- `config/protos_lint_baseline.json`: `btlTarget.c` 1 -> 0. `config/proto_conflicts_baseline.txt`: `func_002bfcb0` / `func_002bff60` re-keyed to `btlTargetSelectionCollectUnits` / `...CollectForSkill`; totals unchanged (230 functions, 314 sites).
- `config/name_dupes_allowlist.txt`: the `btlTarget.c FUN_002bff60 func_002bff60` line goes (the unit spells one name now); `config/name_twins_allowlist.txt`: the twin-group lines of `002bfcb0`, `002bff60`, `002c6f50`, `002fa510`
  and the other joined addresses go; `config/retail_view_allowlist.txt` follows `func_002c2ed0` -> `btlAICommandNomalCheck`.

## Registry

- `config/name_sources.txt`: 195 function lines (194 renames and `btlBossHasEventTask`) + 8 data lines appended (class `inferred`, the list's evidence with the substitutions above), the old lines of the 14 existing-name renames replaced, `btlBossHasEventTask` replacing `btlBossHasPakTask`.
- `config/symbols_recovered.txt`: 8 `type:data` lines added (G09 fix); the registrations of `btlCamera002a4a70`, `btlVoice002e2be0`, `btlVoice002e2f30`, `btl002facc0` and `btlBoss002f6e00` move to the new names (`btlCameraInit`, `btlVoiceCreateRequestPacket`, `btlVoiceInit`,
  `btlBossStart`, `btlBossInitEncounter`; `symbol_addrs.txt` takes `btlVoiceCreateRequestPacket` too), the `FUN_002fd4a0` line goes (the marker names the address; the splat map keeps its `func_` lines).

## Orpheus (read-only `git grep` of `origin/main` `f702059` in <local checkout>, excluding `parked/p4` and the `decomp` submodule)

Old names that Orpheus spells (none in `src/`): `docs/platform/crt_callers.tsv` 3474, 3494 (`btlFormationFormatName`); `tools/mipsdiff/sigs.txt` 2797, 2812, 3729 (`btlEffectCreateMessagePacket`, `btlFormationFormatName`, `timeLimitTaskDestroy`);
`tools/p3/data/twinmap.tsv` 210, 1915, 1950, 2107, 2131, 2287, 2409, 2767, 2773, 2892, 2894, 4366 (`btlAICommandAiUnlessHpMin`, `btlAICommandScriptSetSkillAction`, `btlCamera002a4a70`, `btlCameraNoop002adc70`,
`btlEffectCreateMessagePacket`, `btlFormationDestroy0501Packet`, `btlFormationFormatName`, `btlFormationInit0501Packet`, `btlVoice002e2be0`, `btlVoice002e2f30`, `timeLimitTaskDestroy`); `tools/p3/oracle/fields.json` 664, 674
(`Battle.bossFile`, `Battle.bossPakTask`). Placeholder spellings of renamed addresses: `config/mirror_fixes_late.txt` 163 (`fun_002bfcb0`), `config/port0_views.tsv` 8, 16 (`func_002c6f50`, `func_002fa510`),
`docs/p3/M3-REPORT.md` 423 and `docs/p3/bug-classes.md` 106 (`fun_002bfcb0`). They are Orpheus's own generated maps / reports keyed by decomp names: the next decomp submodule bump needs `twinmap.tsv`, `sigs.txt` and
`oracle/fields.json` regenerated. Nothing in Orpheus's `src/` spells an old name, a field, a data name or a placeholder of this batch.

## Cautions and loose ends

- **Merge with** (`w1-cmd` landed first): see "Merge with" and "Merge with" below.
- `002c0f40` (above) and the three kept `btlTarget*` / `btlAICommand*` names in `btlEffect.c` are unit-boundary debt: `name_truth` names them (`outlier`).
- The G10 `func_002e30a0` and the 43 commented placeholders are waiting for the medium renames of the review (not in this list).
- `tools/rename.py` does not write a data symbol's registration (Differences 4); `rename_data.py` does but ignores `PTR_...` spellings: a tool gap for the next data batch (the verify and the plausibility gates cannot see it).
- Epyc scratch: `~/p3decomp/wai` (removed at the end), nothing else.

## Gates

All on the Linux build host (the CI recipe container, nice 19, 4 CPUs), tip `8e01c3379` (the ratchet commit after it only changes `config/readability_baseline.json` and `docs/readability.md`; `ninja readability` and `progress`
were re-checked on it), <worktree>, run 02:39-03:00 UTC (21:39-22:00 EST); reference the baseline report.

| gate | result |
| --- | --- |
| full `tools/verify.py` vs the baseline report (14,049 rows by address: status, normalized_diff, object size, window, relocation offset / type / retail target) | **`differences: []`**; first-party 8,238 MATCH + 7 NONMATCHING of 8,245; 0 `COMPILE_ERROR` |
| `reloc_audit.py --report ... --gate` | rc 0: 55,591 R_MIPS_26 relocations compared (2 unresolved symbols skipped), 0 wrong call targets |
| `name_audit.py --gate` (incl. `name_dupes` and the truth gate) | rc 0: 5,616 first-party names, 0 unsourced; truth gate "no finding beyond the baseline (86 on the debt list)" (85 findings on the host without the Persona 4 checkout; the local runs with it: 86, also rc 0) |
| `name_dupes.py --gate` | rc 0: every registered address has one name |
| `return_audit.py --gate` | rc 0: 2,907 findings, 152 hard (9 first-party, 143 third-party), 0 new |
| `defuse_check.py --gate` | rc 0: conflicts 0, sites 0, allowed 33, stale 0 |
| `ninja protos lint literals data reloc defuse` | rc 0: literal audit 3,508 functions / 401 units / 5,850 distinct literals, 0 mismatches; data audit 367 tables, 0 problems; dead-static / dead-extern / dead-function 0; `decomp_lint` 543 files 0 findings; `protos lint` 176 units, 32 with an undeclared call, **117 calls (was 118)** |
| `proto_conflicts.py --gate --lint` | rc 0: 230 functions, 314 disagreeing sites (the baseline's totals) |
| `ninja readability` | rc 0 after `readability.py --update --write-docs` (the first run, before the skip of `002c0f40`, failed on `unit_findings` 82 > 81) |
| `plausibility_audit.py --gate --callcast --unions --unions2 --puns --launder --pragmas --rwslots --argcast` | rc 0: every sub- |
| `eol_check.py 59188ce24` | 34 changed files, 0 with a wrong line ending (the first run found `btlVoice.h`, Differences 7) |
| `link_report.py` | 251 candidate units, **9,396 functions from C, 3,797 from retail's bytes, 3 demoted** (as; the run without the data registration said 9,386 / 3,807 / 13) |
| `python -m pytest -q tests` | 1,243 passed, 4 skipped, 12 subtests passed (360 s) |
| `configure.py --force-split && ninja` | loadable image `9203646d9aa48ff24eb4ba4b328b02df468a9483` OK, `SLUS_216.21` `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb` OK |
| `progress.py --check-dir progress --readme README.md` | passes: game code 99.79% (8,238 of 8,245 functions), whole executable 74.80%, 8,241 essential functions linked from C |

## Merge with (`2dd8d9699`, `p3fes-complete` `64aa58e2b`)

`git merge p3fes-complete` conflicted in seven files, all of them two batches touching the same lines:

- `src/Battle/btlAIScript.c` (2 places), `btlAction.c` (3), `btlEffect.c` (1), `btlVoice.c` (1): w1-cmd renamed `func_003082f0` (`datCalcGetSkillAttribute`), `func_001fe8d0` (`bpRootConfirmTargetSelection`),
  `func_0021cca0` / `func_0021cce0` (`bpTexGetFrame` / `bpTexGetFrameRaster`) on lines where this batch had renamed `func_002c2ed0`, `timeLimitTaskDestroy`, `btlVoice002e2be0`, `func_002bc9c0`, `id`: both renames kept on each line (the
  CRLF files `btlAIScript.c` / `btlEffect.c` keep CRLF).
- `config/name_sources.txt`: both batches append at the end: union (the two duplicate names `RwStreamSkip` and `h_perefect2CreateCampSprSetupFileTask` are's, not new). Two of this batch's reasons spelled `func_003082f0`: respelled
  `datCalcGetSkillAttribute` (a scan of src / include / config for the 289 placeholders w1-cmd named found nothing else of this batch's).
- `config/readability_baseline.json`, `docs/readability.md`: regenerated after the merge (`readability.py --update --write-docs`, 14 totals fell).
- No address is in both batches' lists (checked), so no comment or rename collided; `config/name_truth_baseline.txt` merged without a conflict (85 lines).

Gates on epyc at `2dd8d9699` against the baseline report (03:17-03:38 UTC): full verify **`differences: []`** (8,238 MATCH + 7 NONMATCHING of 8,245, 0 COMPILE_ERROR); `reloc_audit` rc 0 (55,591 relocations, 0 wrong targets);
`name_audit --gate` rc 0 ("no finding beyond the baseline (85 on the debt list)"); `name_dupes` rc 0; `return_audit` rc 0 (0 new); `defuse` rc 0; `ninja protos lint literals data reloc defuse` rc 0 (data audit 367 tables / 0 problems, `protos lint`
117 calls); `proto_conflicts` rc 0; `plausibility` (all flags incl. `--argcast`) rc 0; `eol_check 64aa58e2b` 0 wrong; `link_report` 9,396 from C / 3,797 from retail's bytes / 3 demoted; `pytest` 1,243 passed, 4 skipped (338 s);
`configure.py --force-split && ninja`: image `9203646d9aa48ff24eb4ba4b328b02df468a9483` OK, `SLUS_216.21` `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb` OK; `progress --check-dir`: game code 99.79%, whole executable 74.80%;
`ninja readability` rc 0 after the regeneration.

## Merge with (`072d6b0db`, `p3fes-complete` `ea02aa8c1`; `w1-core` landed in between)

`git merge p3fes-complete` conflicted in 12 files (the 6 config / header and 8 source files w1-core's notes predicted, minus two that merged cleanly): both batches renamed neighbouring or identical lines.

- **Sources / headers** (`battle.c` 2 places, `btlAction.c` 3, `btlCamera.c` 1, `btlMain.c` 2, `btlSupport.c`, `btlSupport.h`, `btlUnit.h`): both renames kept on every line (`btlUnitReleaseAll` + `btlEffectReleaseAllNodes`, `btlSoundReset` + `btlCameraInit` + `btlVoiceInit`,
  `btlUnitGetModelAnimFrameCount` + `btlVoiceCreateRequestPacket`, `btlActionAnyTargetNullifiedAbsorbedOrRepelled` + `btlVoiceCreateRequestPacket`, `btlUnitGetGroupBounds` + `btlCameraAnyTargetIsDead`, `btlSoundStopBgmFade` +
  `btlBossInitEncounter`, `btlBossGetUnitAnimation` + `btlUnitGetAnimFrameCount`, ...). `btlSupport.c` keeps this batch's removal of the local `BtlVoiceRequest` copy (the type lives in `btlVoice.h`) and w1-core's `btlVoiceUpdateLoadPacket`
  declaration; w1-core's `btlVoiceUpdateRequestPacket(void* workData)` reads a `BtlVoiceRequest*` local, which is the `btlVoice.h` type. CRLF files keep CRLF.
- `config/symbols_recovered.txt`: w1-core's `btlVoiceUpdateRequestPacket` data line + this batch's `btlVoiceCreateRequestPacket` line.
- `config/name_sources.txt`: a three-way merge by line (the two batches edit lines in place as well as appending: base =, w1-core's file, plus every line this batch added or changed, minus every line it removed). One line both
  batches edited: `gBtlVoiceAfsLoaded` (w1-core: `btlVoiceLoadAfs`; this batch: `btlVoiceUpdateIdPacket`): both respellings. Reasons that spelled the other batch's old names are respelled: w1-core's `btlVoice002e2be0` (10 reasons ->
  `btlVoiceCreateRequestPacket`) and `FUN_002fa510` (-> `btlBossRegisterVoiceScene`); this batch's `FUN_002e2a60` (-> `btlVoiceUpdateRequestPacket`), `FUN_00289650` (-> `btlActionCreateWithUnit`), `func_002d6620` (-> `btlTargetCalcActionResults`);
  `btlVoice.h`'s `FUN_002e2a60` comments and one `symbols_recovered.txt` note likewise. A scan of src / include / config for every old name and placeholder spelling of an address either batch renamed found nothing else.
  (Note for the batch that owns it:'s `name_sources.txt` has two lines for `002b8c00`, `btlFormation002b8c00` and `btlFormationUpdateResetPacket`; `name_dupes` accepts it, I left it.)
- `config/name_truth_baseline.txt`: w1-core's file, plus this batch's three `outlier` lines (`btlTargetSelectionCollectUnits`, `btlTargetSelectionCollectForSkill`, `btlAICommandAnySideUnitMatches`: the `btlEffect.c` names that claim another module); the
  `btlPacket*` lines and the `btlAction*` ones w1-core handled stay as in: the gate prints "no finding beyond the baseline (82 on the debt list)", the same count as's.
- `config/readability_baseline.json`, `docs/readability.md`: regenerated after the merge (`readability.py --update --write-docs`, 14 totals fell).

Gates on epyc at `072d6b0db` against the baseline report (04:24-04:47 UTC): full verify **`differences: []`** (8,238 MATCH + 7 NONMATCHING of 8,245, 0 COMPILE_ERROR); `reloc_audit` rc 0; `name_audit --gate` rc 0 (82-line debt list);
`name_dupes` rc 0; `return_audit` rc 0 (0 new); `defuse` rc 0; `ninja protos lint literals data reloc defuse` rc 0 (data audit 367 tables / 0 problems, `protos lint` 117 calls, decomp_lint 0 findings); `proto_conflicts` rc 0; `plausibility` (all flags
incl. `--argcast`) rc 0; `eol_check ea02aa8c1` 35 files, 0 wrong; `link_report` 9,396 from C / 3,797 from retail's bytes / 3 demoted; `pytest` 1,243 passed, 4 skipped (353 s); `configure.py --force-split && ninja`: image
`9203646d9aa48ff24eb4ba4b328b02df468a9483` OK, `SLUS_216.21` `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb` OK; `progress --check-dir`: game code 99.79%, whole executable 74.80%; `ninja readability` rc 0 before and after the regeneration.

## Applied

One table per group (the commit is the group's; `class` is the class of the new `config/name_sources.txt` line, always `inferred`); the evidence text of every row is in `config/name_sources.txt` and in <worktree>.

### G01 `13699cfe4` btlAICommand.c: AI script commands and helpers (108 renames, 43 comments)

| address | old name | new name | class | note |
| --- | --- | --- | --- | --- |
| 002c6f50 | `func_002c6f50` | `btlAICommandStartScriptProcedure` | inferred |  |
| 002c73e0 | `btlAICommandScriptSetSkillAction` | `btlAICommandScriptSetItemAction` | inferred | existing name wrong (commandId 3 = Item) |
| 002c7810 | `func_002c7810` | `btlAICommandScriptQueryFrHp` | inferred |  |
| 002c78c0 | `func_002c78c0` | `btlAICommandScriptQueryEnHp` | inferred |  |
| 002c7970 | `func_002c7970` | `btlAICommandScriptQueryEnHpO` | inferred |  |
| 002c7a20 | `func_002c7a20` | `btlAICommandScriptQueryMyLvO` | inferred |  |
| 002c7b80 | `func_002c7b80` | `btlAICommandScriptQueryEnLvO` | inferred |  |
| 002c7d90 | `func_002c7d90` | `btlAICommandScriptQueryMyBad` | inferred |  |
| 002c7e40 | `func_002c7e40` | `btlAICommandScriptQueryFrBad` | inferred |  |
| 002c7fa0 | `func_002c7fa0` | `btlAICommandScriptQueryEnBadAll` | inferred |  |
| 002c8100 | `func_002c8100` | `btlAICommandScriptQueryEnId` | inferred |  |
| 002c8260 | `func_002c8260` | `btlAICommandScriptQueryEnHojo` | inferred |  |
| 002c8360 | `func_002c8360` | `btlAICommandScriptQuerySummon` | inferred |  |
| 002c83b0 | `func_002c83b0` | `btlAICommandScriptQuerySensei` | inferred |  |
| 002c8400 | `func_002c8400` | `btlAICommandScriptQueryMyHansya` | inferred |  |
| 002c84b0 | `func_002c84b0` | `btlAICommandScriptQueryMyKyusyu` | inferred |  |
| 002c8560 | `func_002c8560` | `btlAICommandScriptQueryMyMukou` | inferred |  |
| 002c8610 | `func_002c8610` | `btlAICommandScriptQueryMyWeak` | inferred |  |
| 002c86c0 | `func_002c86c0` | `btlAICommandScriptQueryFrHansya` | inferred |  |
| 002c8820 | `func_002c8820` | `btlAICommandScriptQueryFrKyusyu` | inferred |  |
| 002c88d0 | `func_002c88d0` | `btlAICommandScriptQueryEnKyusyu` | inferred |  |
| 002c8980 | `func_002c8980` | `btlAICommandScriptQueryFrMukou` | inferred |  |
| 002c8a30 | `func_002c8a30` | `btlAICommandScriptQueryEnMukou` | inferred |  |
| 002c8ae0 | `func_002c8ae0` | `btlAICommandScriptQueryFrWeak` | inferred |  |
| 002c8b90 | `func_002c8b90` | `btlAICommandScriptQueryEnWeak` | inferred |  |
| 002c8c40 | `func_002c8c40` | `btlAICommandScriptQueryMyUseAttr` | inferred |  |
| 002c8cf0 | `func_002c8cf0` | `btlAICommandScriptQueryFrUseAttr` | inferred |  |
| 002c8da0 | `func_002c8da0` | `btlAICommandScriptQueryEnUseAttr` | inferred |  |
| 002c8f00 | `func_002c8f00` | `btlAICommandScriptQueryFrUseSkil` | inferred |  |
| 002c8fb0 | `func_002c8fb0` | `btlAICommandScriptQueryEnUseSkil` | inferred |  |
| 002c9060 | `func_002c9060` | `btlAICommandScriptQueryMyGroup` | inferred |  |
| 002c90b0 | `func_002c90b0` | `btlAICommandScriptQueryFrGroup` | inferred |  |
| 002c9100 | `func_002c9100` | `btlAICommandScriptQueryEnGroup` | inferred |  |
| 002c9150 | `func_002c9150` | `btlAICommandScriptQueryTurn` | inferred |  |
| 002c9200 | `func_002c9200` | `btlAICommandScriptQueryTurnO` | inferred |  |
| 002c92b0 | `func_002c92b0` | `btlAICommandScriptQueryMyHrec` | inferred |  |
| 002c9300 | `func_002c9300` | `btlAICommandScriptQueryMore` | inferred |  |
| 002c9350 | `func_002c9350` | `btlAICommandScriptQueryFrHansyaSt` | inferred |  |
| 002c9400 | `func_002c9400` | `btlAICommandScriptQueryEnHansyaSt` | inferred |  |
| 002c94b0 | `func_002c94b0` | `btlAICommandScriptQueryFrKyusyuSt` | inferred |  |
| 002c9560 | `func_002c9560` | `btlAICommandScriptQueryEnKyusyuSt` | inferred |  |
| 002c9610 | `func_002c9610` | `btlAICommandScriptQueryFrMukouSt` | inferred |  |
| 002c96c0 | `func_002c96c0` | `btlAICommandScriptQueryEnMukouSt` | inferred |  |
| 002c9770 | `func_002c9770` | `btlAICommandScriptQueryFrWeakSt` | inferred |  |
| 002c9820 | `func_002c9820` | `btlAICommandScriptQueryEnWeakSt` | inferred |  |
| 002c99c0 | `func_002c99c0` | `btlAICommandSideIdQueryMyMp` | inferred |  |
| 002c9da0 | `func_002c9da0` | `btlAICommandSideIdQueryMyHansya` | inferred |  |
| 002c9e90 | `func_002c9e90` | `btlAICommandSideIdQueryMyKyusyu` | inferred |  |
| 002c9f80 | `func_002c9f80` | `btlAICommandSideIdQueryMyMukou` | inferred |  |
| 002ca070 | `func_002ca070` | `btlAICommandSideIdQueryMyWeak` | inferred |  |
| 002ca160 | `func_002ca160` | `btlAICommandSideIdQueryMyUseAttr` | inferred |  |
| 002ca3e0 | `func_002ca3e0` | `btlAICommandSideIdQueryMyHrec` | inferred |  |
| 002ca590 | `func_002ca590` | `btlAICommandOppSideIdQueryMyMp` | inferred |  |
| 002ca6a0 | `func_002ca6a0` | `btlAICommandOppSideIdQueryMyLvO` | inferred |  |
| 002ca9d0 | `func_002ca9d0` | `btlAICommandOppSideIdQueryMyHansya` | inferred |  |
| 002caae0 | `func_002caae0` | `btlAICommandOppSideIdQueryMyKyusyu` | inferred |  |
| 002cabf0 | `func_002cabf0` | `btlAICommandOppSideIdQueryMyMukou` | inferred |  |
| 002cad00 | `func_002cad00` | `btlAICommandOppSideIdQueryMyWeak` | inferred |  |
| 002cae10 | `func_002cae10` | `btlAICommandOppSideIdQueryMyUseAttr` | inferred |  |
| 002caf20 | `func_002caf20` | `btlAICommandOppSideIdQueryMyUseSkil` | inferred |  |
| 002cb0e0 | `func_002cb0e0` | `btlAICommandOppSideIdQueryMyHrec` | inferred |  |
| 002cb270 | `func_002cb270` | `btlAICommandScriptQueryFrAllHp` | inferred |  |
| 002cb320 | `func_002cb320` | `btlAICommandScriptQueryEnAllHp` | inferred |  |
| 002cb530 | `func_002cb530` | `btlAICommandScriptQueryEnWeakStPai` | inferred |  |
| 002cb5e0 | `func_002cb5e0` | `btlAICommandScriptQueryEnWeakDwPai` | inferred |  |
| 002cb740 | `func_002cb740` | `btlAICommandScriptQueryMyNomal` | inferred |  |
| 002cb7f0 | `func_002cb7f0` | `btlAICommandScriptQueryEnNomal` | inferred |  |
| 002cb8a0 | `func_002cb8a0` | `btlAICommandScriptQueryEnNomalSt` | inferred |  |
| 002cb950 | `func_002cb950` | `btlAICommandScriptQueryEnNomalDw` | inferred |  |
| 002cba00 | `func_002cba00` | `btlAICommandScriptQueryAnalyze` | inferred |  |
| 002cba50 | `func_002cba50` | `btlAICommandScriptQueryDown` | inferred |  |
| 002cbaa0 | `func_002cbaa0` | `btlAICommandScriptQuerySlip` | inferred |  |
| 002cc0a0 | `func_002cc0a0` | `btlAICommandSideIdQueryMyAbleSkil` | inferred |  |
| 002cc450 | `btlAICommandAiUnlessHpMin` | `btlAICommandScriptPickHpMin` | inferred | replaces reviewed row right/medium honesty-1 (family consistency, name was not wrong) |
| 002cc4c0 | `func_002cc4c0` | `btlAICommandScriptPickLvMin` | inferred |  |
| 002cc530 | `func_002cc530` | `btlAICommandScriptPickMpMax` | inferred |  |
| 002cc5a0 | `func_002cc5a0` | `btlAICommandScriptPickMyBad` | inferred |  |
| 002cc650 | `func_002cc650` | `btlAICommandScriptPickNotMyBad` | inferred |  |
| 002cc700 | `func_002cc700` | `btlAICommandScriptPickId` | inferred |  |
| 002cc7b0 | `func_002cc7b0` | `btlAICommandScriptPickMine` | inferred |  |
| 002cc820 | `func_002cc820` | `btlAICommandScriptPickMyAi` | inferred |  |
| 002cc890 | `func_002cc890` | `btlAICommandScriptPickMyHansya` | inferred |  |
| 002cc940 | `func_002cc940` | `btlAICommandScriptPickMyKyusyu` | inferred |  |
| 002cc9f0 | `func_002cc9f0` | `btlAICommandScriptPickMyMukou` | inferred |  |
| 002ccaa0 | `func_002ccaa0` | `btlAICommandScriptPickMyWeak` | inferred |  |
| 002ccb50 | `func_002ccb50` | `btlAICommandScriptPickNotMyHansya` | inferred |  |
| 002ccc00 | `func_002ccc00` | `btlAICommandScriptPickNotMyKyusyu` | inferred |  |
| 002cccb0 | `func_002cccb0` | `btlAICommandScriptPickNotMyMukou` | inferred |  |
| 002ccd60 | `func_002ccd60` | `btlAICommandScriptPickNotMyWeak` | inferred |  |
| 002cce10 | `func_002cce10` | `btlAICommandScriptPickAppoint` | inferred |  |
| 002cce80 | `func_002cce80` | `btlAICommandScriptPickMyDown` | inferred |  |
| 002ccef0 | `func_002ccef0` | `btlAICommandScriptPickNotMyDown` | inferred |  |
| 002ccf60 | `func_002ccf60` | `btlAICommandScriptPickMyHansyaExcludingDown` | inferred |  |
| 002cd010 | `func_002cd010` | `btlAICommandScriptPickMyKyusyuExcludingDown` | inferred |  |
| 002cd0c0 | `func_002cd0c0` | `btlAICommandScriptPickMyMukouExcludingDown` | inferred |  |
| 002cd170 | `func_002cd170` | `btlAICommandScriptPickMyWeakExcludingDown` | inferred |  |
| 002cd220 | `func_002cd220` | `btlAICommandScriptPickNotMyHansyaExcludingDown` | inferred |  |
| 002cd2d0 | `func_002cd2d0` | `btlAICommandScriptPickNotMyKyusyuExcludingDown` | inferred |  |
| 002cd380 | `func_002cd380` | `btlAICommandScriptPickNotMyMukouExcludingDown` | inferred |  |
| 002cd430 | `func_002cd430` | `btlAICommandScriptPickNotMyWeakExcludingDown` | inferred |  |
| 002cd570 | `func_002cd570` | `btlAICommandScriptPickNotId` | inferred |  |
| 002cd620 | `func_002cd620` | `btlAICommandScriptPickRnd` | inferred |  |
| 002cd690 | `func_002cd690` | `btlAICommandScriptPickHojo` | inferred |  |
| 002cd740 | `func_002cd740` | `btlAICommandScriptPickNotHojo` | inferred |  |
| 002cdc50 | `func_002cdc50` | `btlAICommandScriptCountOwnBad` | inferred |  |
| 002cf7e0 | `func_002cf7e0` | `btlAICommandScriptFindSkillOfElement` | inferred |  |
| 002cf890 | `func_002cf890` | `btlAICommandScriptFindItemOfElement` | inferred |  |
| 002cf9f0 | `func_002cf9f0` | `btlAICommandScriptGetWeaponElement` | inferred |  |

Comments (43: ): 002c65d0 002c6e30 002c70d0 002c98d0 002c99c0 002c9ab0 002c9ba0 002c9ce0 002c9da0 002c9e90 002c9f80 002ca070 002ca160 002ca250 002cbba0 002cbcd0 002cbd90 002cbe50 002cbf10 002cbfd0 002cc0a0 002cc240 002cdf40 002ce2b0 002ce5c0 002ceb20 002ced60 002cef10 002cf070 002cf1d0 002cf450 002cf580 002cf6b0 002cfb20 002cfc50 002cfd80 002cfeb0 002cffc0 002d0150 002d0270 002d03e0 002d05c0 002d0760

### G02 `dc203631f` btlAIScript.c (1 renames, 4 comments)

| address | old name | new name | class | note |
| --- | --- | --- | --- | --- |
| 002c2ed0 | `func_002c2ed0` | `btlAICommandNomalCheck` | inferred |  |

Comments (4: ): 002c3300 002c3f00 002c5030 002c59d0

### G03 `72765342a` btlEffect.c: effect, target-selection and AI helpers (15 renames, 30 comments)

| address | old name | new name | class | note |
| --- | --- | --- | --- | --- |
| 002bb6f0 | `btlFormationFormatName` | `btlEffectFormatSkillBedPath` | inferred | from wrong-existing-names.tsv (not a placeholder row) |
| 002bb770 | `func_002bb770` | `btlEffectReleaseAllNodes` | inferred |  |
| 002bc2f0 | `func_002bc2f0` | `btlEffectReleaseFormationSlots` | inferred |  |
| 002bc420 | `func_002bc420` | `btlEffectInitLoadPacket` | inferred |  |
| 002bc480 | `func_002bc480` | `btlEffectUpdateLoadPacket` | inferred |  |
| 002bc830 | `func_002bc830` | `btlEffectUpdateFadeOutPacket` | inferred |  |
| 002bc890 | `btlEffectCreateMessagePacket` | `btlEffectCreateFadeOutPacket` | inferred | existing name wrong (screen fade, no message) |
| 002bc9c0 | `func_002bc9c0` | `btlEffectDrawQuad2D` | inferred |  |
| 002bd2c0 | `btlFormationInit0501Packet` | `btlPacketInitHpRatio` | inferred | from wrong-existing-names.tsv (not a placeholder row) |
| 002bd460 | `btlFormationDestroy0501Packet` | `btlPacketDestroyHpRatio` | inferred | from wrong-existing-names.tsv (not a placeholder row) |
| 002bf650 | `timeLimitTaskDestroy` | `btlEffectDestroyBattleCommandCalcTaskByName` | inferred | existing name wrong; final name differs from the proposal (near-collision with btlEffectDestroyBattleCommandCalcTask) |
| 002bfcb0 | `func_002bfcb0` | `btlTargetSelectionCollectUnits` | inferred |  |
| 002bff60 | `func_002bff60` | `btlTargetSelectionCollectForSkill` | inferred |  |
| 002c0f40 | `func_002c0f40` | `btlAICommandCollectSideUnits` | inferred | **skipped** (see Differences 3); stays `func_002c0f40` |
| 002c1080 | `func_002c1080` | `btlAICommandAnySideUnitMatches` | inferred |  |

Comments (30: ): 002bb610 002bb7d0 002bb9c0 002bbac0 002bbc00 002bbe00 002bbfa0 002bc2f0 002bc480 002bc9c0 002bccd0 002bce10 002bd080 002bd8e0 002bdcd0 002be390 002be720 002bea80 002bed10 002bf2b0 002bf3f0 002bf690 002bf9b0 002c0070 002c0ac0 002c0e30 002c1080 002c1850 002c1a30 002c1bf0

### G04 `be235b454` btlCamera.c (6 renames, 40 comments)

| address | old name | new name | class | note |
| --- | --- | --- | --- | --- |
| 002a3520 | `FUN_002a3520` | `btlCameraActionIsItem` | inferred |  |
| 002a3850 | `FUN_002a3850` | `btlCameraAnyTargetIsDead` | inferred |  |
| 002a4a70 | `btlCamera002a4a70` | `btlCameraInit` | inferred |  |
| 002a4c20 | `FUN_002a4c20` | `btlCameraFreeCurveSpline` | inferred |  |
| 002adc70 | `btlCameraNoop002adc70` | `btlCameraUpdateStateSkillExecOne` | inferred | reviewed wrong row of config/name_reviewed.txt (namerev1): same target name |
| 002adcc0 | `btlCameraNoop002adcc0` | `btlCameraUpdateStateSkillExecRec` | inferred | reviewed wrong row of config/name_reviewed.txt (namerev1): same target name |

Comments (40: ): 002a31b0 002a3420 002a3590 002a3ba0 002a3e80 002a46e0 002a5fd0 002a65f0 002a6ee0 002a7390 002a7830 002a8d20 002ab330 002ac540 002acf90 002ad680 002ad770 002ad880 002ae150 002af850 002af960 002b1060 002b17a0 002b1bc0 002b1cf0 002b1e00 002b2060 002b21f0 002b2eb0 002b3340 002b3980 002b3c60 002b3f80 002b41e0 002b4c00 002b4db0 002b5000 002b56e0 002b5cd0 002b6bf0

### G05 `5d22b6d58` btlBoss.c (2 renames, 2 comments)

| address | old name | new name | class | note |
| --- | --- | --- | --- | --- |
| 002f8460 | `func_002f8460` | `btlBossReleaseEncounterResources` | inferred |  |
| 002f8a40 | `func_002f8a40` | `btlBossUnitIsBoss` | inferred |  |

Comments (2: ): 002f8460 002f8a40

### G06 `77e4973ba` btlBossElizabeth.c: boss dispatchers (5 renames, 4 comments)

| address | old name | new name | class | note |
| --- | --- | --- | --- | --- |
| 002f9c10 | `func_002f9c10` | `btlBossOnActionCreate` | inferred | dispatcher: apply before the per-encounter hook comments (group order) |
| 002fa510 | `func_002fa510` | `btlBossRegisterVoiceScene` | inferred |  |
| 002facc0 | `btl002facc0` | `btlBossStart` | inferred | dispatcher: apply before the per-encounter hook comments (group order) |
| 002fb860 | `func_002fb860` | `btlBossGetUnitAnimation` | inferred |  |
| 002fd4a0 | `FUN_002fd4a0` | `btlBossIsEventTaskRunning` | inferred |  |

Comments (4: ): 002f9560 002faab0 002fcf50 002fd060

### G07 `2311e41dc` btlVoice.c: voice and per-encounter boss hooks (58 renames, 72 comments)

| address | old name | new name | class | note |
| --- | --- | --- | --- | --- |
| 002e2be0 | `btlVoice002e2be0` | `btlVoiceCreateRequestPacket` | inferred |  |
| 002e2d70 | `func_002e2d70` | `btlVoiceUpdateIdPacket` | inferred |  |
| 002e2f30 | `btlVoice002e2f30` | `btlVoiceInit` | inferred |  |
| 002e32a0 | `func_002e32a0` | `btlAnalyzeMarkElementKnown` | inferred |  |
| 002e3350 | `func_002e3350` | `btlAnalyzeIsElementKnown` | inferred |  |
| 002e4220 | `func_002e4220` | `btlVoiceQueueScene` | inferred |  |
| 002e4250 | `func_002e4250` | `btlVoiceHasQueuedScene` | inferred |  |
| 002e4290 | `func_002e4290` | `btlVoiceStartBattleStartEvent` | inferred |  |
| 002e42e0 | `func_002e42e0` | `btlVoiceStartActionStartEvent` | inferred |  |
| 002e4330 | `func_002e4330` | `btlVoiceStartActionEndEvent` | inferred |  |
| 002e43a0 | `func_002e43a0` | `btlVoiceUpdateActionEndEvent` | inferred |  |
| 002e9950 | `func_002e9950` | `btlBossPlaceUnits1A1` | inferred |  |
| 002e9ac0 | `func_002e9ac0` | `btlBossStart1A1` | inferred |  |
| 002e9c20 | `func_002e9c20` | `btlBossVoiceScene1A1Init` | inferred |  |
| 002e9f10 | `func_002e9f10` | `btlBossVoiceScene1A1Update` | inferred |  |
| 002ea060 | `func_002ea060` | `btlBossPlaceUnits1A2` | inferred |  |
| 002ea210 | `func_002ea210` | `btlBossEnemyDead1A2` | inferred |  |
| 002ea400 | `func_002ea400` | `btlBossPlaceUnits1A3` | inferred |  |
| 002ea590 | `func_002ea590` | `btlBossEnemyDead1A3` | inferred |  |
| 002ea780 | `func_002ea780` | `btlBossOnActionCreate1A4` | inferred |  |
| 002ea860 | `func_002ea860` | `btlBossPlaceUnits1A4` | inferred |  |
| 002eaa40 | `func_002eaa40` | `btlBossOnUnitLoad1A4` | inferred |  |
| 002ec000 | `func_002ec000` | `btlBossPlaceUnits1A5` | inferred |  |
| 002ec2c0 | `func_002ec2c0` | `btlBossEnemyDead1A5` | inferred |  |
| 002ec5c0 | `func_002ec5c0` | `btlBossPlaceUnits1A6` | inferred |  |
| 002ec790 | `func_002ec790` | `btlBossStart1A6` | inferred |  |
| 002ecac0 | `func_002ecac0` | `btlBoss1A6IsStrengthAlive` | inferred |  |
| 002eeb70 | `func_002eeb70` | `btlBossOnActionCreate1A7` | inferred |  |
| 002eec60 | `func_002eec60` | `btlBossPlaceUnits1A7` | inferred |  |
| 002ef360 | `func_002ef360` | `btlBossPlaceUnits1A8` | inferred |  |
| 002ef5a0 | `func_002ef5a0` | `btlBossOnUnitLoad1A8` | inferred |  |
| 002ef670 | `func_002ef670` | `btlBossStart1A8` | inferred |  |
| 002ef7e0 | `func_002ef7e0` | `btlBossEnemyDead1A8` | inferred |  |
| 002f1680 | `func_002f1680` | `btlBossPlaceUnits1A9` | inferred |  |
| 002f1810 | `func_002f1810` | `btlBossEnemyDead1A9` | inferred |  |
| 002f19d0 | `func_002f19d0` | `btlBossPlaceUnits1AA` | inferred |  |
| 002f1d40 | `func_002f1d40` | `btlBossEnemyDead1AA` | inferred |  |
| 002f1f00 | `func_002f1f00` | `btlBossPlaceUnits1AB` | inferred |  |
| 002f2090 | `func_002f2090` | `btlBossEnemyDead1AB` | inferred |  |
| 002f2250 | `func_002f2250` | `btlBossPlaceUnits1AC` | inferred |  |
| 002f3670 | `func_002f3670` | `btlBossOnActionCreate1AD` | inferred |  |
| 002f3760 | `func_002f3760` | `btlBossPlaceUnits1AD` | inferred |  |
| 002f3840 | `func_002f3840` | `btlBossEnemyDead1AD` | inferred |  |
| 002f4490 | `func_002f4490` | `btlBossOnActionCreate1AE` | inferred |  |
| 002f4540 | `func_002f4540` | `btlBossPlaceUnits1AE` | inferred |  |
| 002f46d0 | `func_002f46d0` | `btlBossEnemyDead1AE` | inferred |  |
| 002f4890 | `func_002f4890` | `btlBossOnActionCreate1AF` | inferred |  |
| 002f4950 | `func_002f4950` | `btlBossPlaceUnits1AF` | inferred |  |
| 002f4a40 | `func_002f4a40` | `btlBossEnemyDead1AF` | inferred |  |
| 002f4c00 | `func_002f4c00` | `btlBossOnActionCreate1B0` | inferred |  |
| 002f4ce0 | `func_002f4ce0` | `btlBossPlaceUnits1B0` | inferred |  |
| 002f4e70 | `func_002f4e70` | `btlBossEnemyDead1B0` | inferred |  |
| 002f5330 | `func_002f5330` | `btlBossOnActionCreate1B1To1B3` | inferred |  |
| 002f5490 | `func_002f5490` | `btlBossPlaceUnits1B1To1B3` | inferred |  |
| 002f5980 | `func_002f5980` | `btlBossOnActionCreate1B4` | inferred |  |
| 002f5a70 | `func_002f5a70` | `btlBossPlaceUnits1B4` | inferred |  |
| 002f6120 | `func_002f6120` | `btlBossEnemyDead1B4` | inferred |  |
| 002f6e00 | `btlBoss002f6e00` | `btlBossInitEncounter` | inferred |  |

Comments (72: ): 002e2d70 002e33f0 002e4520 002e4910 002e70b0 002e7210 002e7330 002e7db0 002e82b0 002e8820 002e8a40 002e9170 002e92c0 002e95f0 002e9950 002e9ac0 002e9c20 002e9f10 002ea060 002ea210 002ea400 002ea590 002ea780 002ea860 002eaa40 002eabf0 002eb2c0 002eba50 002ebec0 002ec000 002ec190 002ec2c0 002ec4b0 002ec5c0 002ee640 002eea10 002eeb70 002eec60 002eee20 002ef000 002ef360 002efb40 002efe50 002f05f0 002f1680 002f1810 002f19d0 002f1b60 002f1d40 002f1f00 002f2090 002f2250 002f2550 002f3760 002f3a80 002f46d0 002f4890 002f4950 002f4a40 002f4c00 002f4ce0 002f5330 002f5490 002f5660 002f5980 002f6120 002f6330 002f6510 002f6840 002f6ab0 002f6c50 002f6e00


### G08 `31591339a` fields (+ `f31794641` the type merge)

| struct | offset | old | new | uses | note |
| --- | --- | --- | --- | ---: | --- |
| `BtlVoicePacket002e2be0` -> `BtlVoiceRequest` | 0x04 | `unk_04` | `index` | 1 + decl | selector of `DAT_00697c10[index](action, arg0, arg1)` (FUN_002e2a60); `u16` after the merge |
| same | 0x08 | `unk_08` | `arg0` | 1 + decl | second selector argument |
| same | 0x0c | `unk_0c` | `arg1` | 1 + decl | third selector argument |
| same | 0x14 | `unk_14` | `state` | 1 + decl | 0 pending, 1 playing |
| `BtlCameraStateEntry` | 0x0c | `unk_0c` | `checksUnitFade` | 1 + decl | nonzero: `btlCameraSetState` sets `BTLCAMERA_FLAG_UNK02`, `btlCameraUpdate` runs `btlCameraCheckUnitFade` |
| `B64CameraWork` | 0x08 | `unk_08` | `elapsedFrames` | 3 + decl | cleared by `btlCameraB64InitWork`, +1 per update |
| `BtlVoiceCameraWork` (btlVoice.c) | 0x124 | `unk_124` | `animId` | 1 + decl | mirror of `BtlCamera.animId` |
| `Battle` | 0xb28 | `bossPakTask` | `bossEventTask` | 5 + decl | the `AI_EVENT_*` task of `btlBossStartScriptProcedure`; `btlBossHasPakTask` -> `btlBossHasEventTask` in the same commit |
| `Battle` | 0xb1c | `bossFile` | `bossEventProcedure` | 9 + decl | `scrFindPrcdIdxByName` results for `AI_EVENT_%03X_BTLSTART / ACTSTART / ACTEND`; type unchanged (`u32`, -1 compares) |

### G09 `beaabcd49` data (8 rows; registered by `c9a5bbf4f`)

| address | old name | new name | class |
| --- | --- | --- | --- |
| 00696e10 | `D_00696E10` | `gBtlEffectListMenuRoot` | inferred |
| 00696f30 | `PTR_DAT_00696f30` | `gBtlEffectListMenuChildren` | inferred |
| 00696d90 | `D_00696D90` | `gBtlEffectListMenuLabels` | inferred |
| 00696dcc | `PTR_s_N_00646555_0x12_00696dcc` | `gBtlCommandNames` | inferred |
| 00696c80 | `PTR_s_battle_effect_ATC_D_BED_00696c80` | `gBtlEffectBedPaths` | inferred |
| 007ce41c | `DAT_007ce41c` | `gBtlAiRecords` (`extern u8*` -> `BtlAiRecord*`, the three casts gone) | inferred |
| 00696fb0 | `DAT_00696fb0` | `gBtlAiInjuryRankWeights` | inferred |
| 00696fa0 | `D_00696FA0` | `gBtlAiCandidateRankWeights` | inferred |

### G10 `bd4db9b61` parameters and locals (10 rows, 9 edits: the two `002e30a0` rows are one)

| function | old | new | where |
| --- | --- | --- | --- |
| 002e3350 `btlAnalyzeIsElementKnown` | `index` | `element` | btlVoice.c, btlVoice.h |
| 002e32a0 `btlAnalyzeMarkElementKnown` | `id` | `skillId` | btlVoice.c, btlVoice.h |
| 002e2be0 `btlVoiceCreateRequestPacket` | `value, value2, value3, value4` | `index, arg0, arg1, unused` | btlVoice.c, btlVoice.h |
| 002e30a0 `func_002e30a0` | `arg0, arg1, arg2` (+ `BtlVoicePacketA04Work` members) | `bank, channel, voiceId` | btlVoice.c, btlVoice.h |
| 002c5fc0 `func_002c5fc0` | `param_1..param_4` | `action, target, element, flag` | btlAICommand.c extern |
| 002bff60 `btlTargetSelectionCollectForSkill` | `commandId, param_4` | `skillId, keepSides` | btlCamera.c extern |
| 002a3590 `btlCameraClampOffsetToLimit` | `param_1, param_2` | `offset, destination` | btlCamera.c prototype |
| 002a3110 `btlCameraSetCurveDuration` | `param_1, param_2` | `camera, duration` | btlVoice.c extern |
| 002b3980 `btlCameraInitStateWin` | local `var_17` | `recordIndex` | btlCamera.c |

## Tools

<worktree>: `mkplan.py` (list -> `plan_<group>__<file>.json` for `tools/rename.py`, with the reason substitutions), `rn.py` (rename.py wrapper: `--no-unit-check`, optional `--nogate`), `comments.py` / `ctokens.py` /
`comment_overrides.json` (the comment inserter, the identifier check, the five reworded texts), `chk_tables.py` (the AI table check), `fields_plan.json` + `_w1tools/f1_scan.py` / `f1_apply.py` (the member renamer), `g10.py` (the G10 edits),
`addbase.py` (sorted insertion into the truth baseline), `statics.py` (a rename of a `static` function reached by placeholder from another unit: none here), `orpheus_grep.py` + `orph_main.txt`, `gates.sh` (local name gates),
`cc.py` / `rowdiff.py` (compiler log of a unit, row diff of two verify reports on the host), <worktree> / `wai-full.sh` / `wai-gates.sh` (the host scripts).

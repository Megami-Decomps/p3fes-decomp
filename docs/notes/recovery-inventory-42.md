# Recovery inventory 42: w1-cmd: the reviewed readability-wave-1 names, fields and header comments for src/Main/Battle/{Cmd,Panel,Result,Data}

(from `p3fes-complete` `59188ce24` =; status reference the baseline report). Input: <worktree> (w1rev-cmd's final answer
on w1-cmd's proposals: 292 function renames at HIGH in groups G01-G09, 26 field rows in F01-F05, 285 comments in C01) and `w1rev-cmd.tsv` (reasons) with the proposer's
`w1-cmd-functions.tsv` (evidence). One commit per group, comments last. Nothing is merged or published.

| kind | rows in the list | applied |
| --- | ---: | ---: |
| function renames (G01-G09) | 292 | **289** (3 skipped: below) |
| field renames (F01-F05: 25 member rows) + the `BppMainWork` comment row | 26 | 26 |
| header comments (C01) | 285 | **218** (67 skipped: the function already has a comment) |

Class of the 289 new `config/name_sources.txt` lines: `inferred` 289 (no P4 twin pair, no retail string carries a whole name). One rename replaced an existing real name
(`datCalcFormulaRatioOfProducts` -> `datCalcFormulaAilmentRate`), 103 replaced module-address names (`bcmPanel002226f0`, `datScript003111f0`, ...: `upstream-map` lines of the splat map),
the other 185 were `FUN_`/`func_` placeholders.

## What I skipped, and what I changed against the list

1. **Three renames are not applied: `bppPanelInit` (0022c720), `bpRushInit` (0025cf00), `bpRushShutdown` (0025cf10).** They are the list's "unit-boundary" names (the function sits in the
   neighbouring file of the unit it belongs to: `bcm_panel.c` holds the head of the bpp_panel unit, `bp_dialog.c` the head of the bp_rush unit; the list says keep each function in its
   file). The names are right, but the truth gate (`name_truth`, `outlier`: a module claimed by <= 3 names in a file of another module) flags each of them as a **new** finding, and
   `ninja readability`'s ratchet counts the truth gate's `unit/outlier` findings: `total unit_findings 84 > baseline 81`, `area Main/Battle/Cmd 6 > 4`, `area Main/Battle/Panel 1 > 0`
   (the first full gate run, with the three names applied and added to `config/name_truth_baseline.txt`). The ratchet "may only fall", so the three stay `func_0022c720`, `FUN_0025cf00`,
   `FUN_0025cf10` until the functions move into their own units (`bpp_panel.c`, `bp_rush.c`: a unit-layout change the list excludes); then apply them (their comment rows C01 are applied
   under the placeholder name). The other unit-boundary names (`bpeInit`, `bpdInit/Shutdown`, `bpoInit/Shutdown`, `bpTutInit`, `bpResInit`, `brPanelInit`, `brLvpnlInit`) are applied: they
   replaced module-address names the truth gate already counted (the two baseline lines `brPanel00234820`, `bpTut00251050` were re-keyed in place) or sit in files with enough names of their module.
2. **Prototype fixes that renaming forced** (a rename joins the spellings of one address; when the two spellings were two declarations with different types the unit stops compiling; the
   unit check cannot see it, the full verify did: every case was `COMPILE_ERROR` of a whole unit, fixed in the group commit, unit status-identical afterwards):
   - G02 `src/Battle/btlAIScript.c` (65 functions): `extern u32 datCalcGetSkillUsability;` (the K&R twin `func_003086f0`, address 003086f0 was in `config/name_twins_allowlist.txt`)
     redeclared the header's prototype. Deleting the K&R line alone made `btlCond_MYABLESKIL` MISMATCH nd 139 (the prototyped call passes the raw `u16` parameter register where retail
     passes the narrowed copy); `btlCond_MYABLESKIL` now takes its condition value as `u32 option` (the registered `BtlAiConditionTest` shape, like `btlCond_MYATTRSKIL`) and narrows it
     into `u16 skill`: MATCH again (`include/Battle/btlAIScript.h` follows).
   - G07 `src/Main/Social/sfl_card.c` (62 functions): `extern void gcPoseSetRotation(void*, void*)` (was `func_0024fc40`) redeclared `gc_pose.h`'s `(GcPoseController*, RtQuat*)`, and its one
     call passed a `float[4]`. The local declaration goes; `SflCardDrawFrame.transformed` is an `RtQuat` (same 16 bytes) and the unit's `FUN_004bdde0` (RtQuatRotate) takes the `RtQuat*` output,
     which also removes the `(f32*)` cast of `config/argcast_allowlist.txt` (that line is deleted: **the list shrinks by one**). **Orpheus effect**: three mirror rows (below).
   - G08 `include/Yajima/y_misc_callees.h` (121 functions of `y_stparts.c`): `void opTitleDrawMesh(void *);` (was `FUN_002699d0`) redeclared `op_title.h`'s `(OpTitleMesh*)`; the duplicate goes.
3. **Truth baseline** (`config/name_truth_baseline.txt`, 86 -> 85 lines): `outlier brPanel00234820` -> `brPanelInit` and `outlier bpTut00251050` -> `bpTutInit` re-keyed in place (still outliers
   by unit boundary); `unit sflResult001f9e90` is gone (`brfAddFriendExperience` sits in `br_friend.c`, and its name says so) and was pruned. No line added.
4. **Evidence**: the list has no evidence column; the reason of each new `name_sources` line is composed from the proposer's description + CODE/DATA/TABLE/STRING clauses + `runtime: ran N flips`
   (<worktree>), with the old line's `unit witnessed: assert X.c (retail 0x...)` note kept, placeholders and old field names respelled to the final names, and
   by hand for the three names the reviewer changed (`bpRootHasCommandResult`, `bpResGetTacticsMessage`, `brpParamSetStatNumber`: the reviewer's own reading). 14 reasons were cleaned afterwards
   (process notes such as "see wrong-existing-names.tsv", a local path, `review: ... family consistency`): the 11 `bpRoot*Command` forwarders now say which `panelFlags` bit the bcm routine sets or
   clears and that the retail printf names it.
5. **F02**: the optional retype of `BpRootWork.dialog[0x530]` to `BpDialogWork` is not done (the init is `FUN_0025bdf0(void*)` in `bp_root.c` and `bpDialog0025bdf0(BpDialogWork*)` in `sfl_count.c`:
   a prototype job). The swap `counter` -> `dialog`, `dialog` -> `rush` is one pass of the offset-scoped renamer (both members changed in the same edit).
6. **F04**: the static inlines are `datCalcGetBuffTurns` / `datCalcSetBuffTurns` (the list's suggestion); the extern setter `FUN_00301150` (medium) keeps its placeholder, so no collision.
   **G02**: `datCalcGetBuffLevel` (extern 00301750) and the static inline `datCalcGetBuffLevelOrFlag` coexist as the list says; `datCalcFormulaRatioOfProducts` -> `datCalcFormulaAilmentRate`.
7. **C01**: 218 of 285 inserted; **67 skipped** because the function already has a comment (the list's rule): 39 with a comment inside the body, 28 with a comment block directly above the marker
   (list in the appendix). A comment goes directly above the `// FUN_xxxxxxxx` marker (below any `#pragma` lines, which end the "block above the marker" for `tools/readability.py`), as
   `/* summary` + ` * detail */` wrapped at 118 columns; the `Summary. // detail` rows keep their words, with the first letter of the detail capitalised and a final period where missing.
   The texts use the final names; the one stale placeholder (`FUN_00222b90`) is respelled `bcmPanelRefreshSkillRows`, and the `bppPanelInit` of one text is back to `func_0022c720` (skipped rename).
8. **Not applied by design** (the list's medium/low rows): `datPersonaFindFreeHeroSlot` (the extern copy of the static inline `datFindFreeHeroSlot`), `datPersonaSetStockCapacityMode`,
   `datPersonaRollLevelUpGains`, `datPersonaApplyLevelUpGains`, `datCalcSetBuffTurns` (`FUN_00301150`), the two NoOp table entries, `bpRootUpdateActionNameBanner`, `bpResGetCommandMessage`,
   `bpResGetActionMessage`, `opTitleSinf`, `opTitleCosf`, `brRootIsResultFinished`, `brRootIsFadeOutPending`, `brRootGetWork` (the inline `brRoot001f1c50`), and the medium BcmWork field family.
   Left alone beside the rename: the data object `gBppPanelCommandColors` (its reason now says `BppPanelWork.condition`; the name still says "command").

## Method

- **Functions**: `tools/rename.py` with `--no-unit-check` (this PC does not build) from plans made by `mkplan.py` (one JSON per group; entries with an `old` name for the module-address and existing names;
  the multi-file groups G07-G09 as one run with the `file` keys dropped, which makes every entry apply). Each run rewrote every spelling (`FUN_`/`func_` in any hex case, the old module-address
  name) in `src/`, `include/` and comments, moved the registry lines, re-keyed the other config lists and ran `name_audit --gate` (with the Persona 4 checkout: the full truth gate, p4-* checks
  included), `name_dupes --gate`, `defuse_check --gate`. A truth-gate failure restores the touched files and `config/`: a baseline edit has to be staged (`git add`) before the rerun.
- **Verification**: after each group (or two) on epyc-vps (the CI container, nice 19, 4 CPUs): push, reset `~/p3decomp/wc`, full `tools/verify.py`, compare **all 14,049 rows by address** with the baseline report
  (status, normalized_diff, object size, window, relocation offset/type/retail target: <worktree>). The three prototype fixes above came from here; every tip ended `differences: []`.
  `statics.py` checked that no renamed definition is `static`/`inline` (the names-batch4 hazard: another file reaching a static by its placeholder).
- **Fields**: the struct-scoped libclang renamer of fields-2 (`build/f1_scan.py` / `f1_apply.py` / `f2_stale.py`): a scan of all 206 first-party units in both `NON_MATCHING` arms records the spelling location of
  every `FIELD_DECL` / `MEMBER_REF_EXPR` of the planned `struct.member` and the rewrite replaces exactly those offsets; a rescan with the old names finds 0 hits; text mentions (`name_sources` reasons) fixed by hand.
  Offsets and meanings are in the header comments (table below).
- **Comments**: `cmt_apply.py` finds each marker, skips functions that already have a comment by the same rule as `tools/readability.py _documented`, inserts the block (CRLF kept).

## Commits (on `p3fes-complete` `59188ce24`)

| commit | content |
| --- | --- |
| `415c4f34e` | G01 datPersona.c: 15 persona functions named |
| `eab9171b4` | G02 datCalc.c, datScript.c: 72 battle calculation functions named (buffs, hit rolls, formula tables) |
| `3732f7ab7` | G03 bcm_main.c: 24 command-menu functions named (bcmEnable/Disable*Command, list builders) |
| `2dd238aa6` | G04 bcm_panel.c, bpp_panel.c: 18 command-panel and party-panel functions named |
| `d1c494b55` | G05 bp_root.c, bp_misc.c: 36 battle panel root functions named (bpRoot*Command forwarders, escape dialog, bpMisc lookups) |
| `7d57ab30f` | G06 bpp_main.c: 12 party status panel functions named (bppMain*) |
| `91f89bc9f` | G07 bai/bas/bp_dialog/bp_list/bp_res/bp_tut/bpc/bpd/bpe/bpm/bpo/bsa/bse/gc_pose: 46 battle command module functions named |
| `5fda648b2` | G08 bp_tex/bp_ifont/baus_main/op_title: 19 panel texture, number font and title functions named |
| `2fd465d6c` | G09 Result/: 47 battle result screen functions named (br_root, br_res, br_hero, brp_param, ...) |
| `f9fc54eae` | F01 BcmWork: availableCommands, supportKind, tacticIds, supportTypes, tacticsArchive |
| `f56351759` | F02 BpRootWork: partyPanels, resources, dialog, rush (the counter/dialog swap in one edit) |
| `834d84b30` | F03 BppMainEntry, BppPanelWork: HP/SP/condition names (14 fields), offsets, party status panel comments |
| `626059809` | F04 DatUnit.buffTurns (was secondaryLevels) and the datCalc turn-counter inlines |
| `179f3ebb8` | F05 BrpParamEntry.statNumber (was drawHandle) |
| `2c76dcc6d` | C01 header comments: 218 long uncommented battle command/panel/result/data functions |
| `c14ef9f84` | w1-cmd: name_sources reasons say the evidence, not the process (14 lines) |
| `90266508e` | w1-cmd: readability baseline lowered and census regenerated (10 totals fell) |

## Gates

All on the Linux build host (epyc-vps, the CI recipe container, nice 19, 4 CPUs) at tip `2c76dcc6d` (the code of the final tip: the later commits change `config/name_sources.txt` reasons, the readability baseline and docs), except where noted;
the status reference is the baseline report. <worktree>. Run 02:22-02:46 UTC (21:22-21:46 EST); a first run of the same list at 01:43-02:08 UTC on the first version of the branch (the three
outlier names applied) failed only the readability ratchet and is not used.

| gate | result |
| --- | --- |
| full `tools/verify.py` vs the baseline report (all 14,049 rows by address: status, normalized_diff, object size, window, relocation offset / type / retail target) | **`14049 14049 differences: []`**; first-party 8,238 MATCH + 7 NONMATCHING of 8,245; 0 COMPILE_ERROR; 289 rows differ in the function's name, 499 rows carry a renamed relocation symbol |
| `reloc_audit.py --report ... --gate` | rc 0: 55,591 R_MIPS_26 relocations compared (2 symbols skipped), 0 functions with a wrong call target |
| `name_audit.py --gate` (includes the truth gate) | rc 0 on the host (p4-* checks skipped: no Persona 4 checkout there) and on this PC with the checkout (`P3_P4_ROOT`) on the final tree: 5,612 first-party names, all with a provenance line; "no finding beyond the baseline (85 on the debt list)" (was 86) |
| `name_dupes.py --gate` | rc 0: every registered address has one name |
| `return_audit.py --gate` | rc 0: 2,907 findings, 152 hard (9 first-party, 143 third-party), 0 new |
| `defuse_check.py --gate` | rc 0: conflicts 0, sites 0, allowed 33, stale 0 |
| `ninja protos lint literals data reloc defuse` | rc 0: literal audit 3,508 functions / 401 units / 5,850 distinct literals, 0 mismatches; data audit 367 tables, 0 problems; dead-static / dead-extern / dead-function 0; `decomp_lint` 543 files 0 findings; `protos lint` 176 units, 33 with an undeclared call, **118 calls (unchanged)** |
| `proto_conflicts.py --gate --lint` | rc 0: 230 functions, 314 disagreeing sites (the baseline's totals) |
| `plausibility_audit.py --gate --callcast --unions --unions2 --puns --launder --pragmas --rwslots --argcast` | rc 0: 0 new flagged MATCH claims, 0 grandfathered, every sub- |
| `ninja readability` (`readability.py --gate`) | rc 0 on the tip: no count above `config/readability_baseline.json`; then `--update --write-docs` lowered 10 totals (the last commit): `fn_placeholder` 4,504 -> 4,319, `fn_addr_named` 609 -> 506, `fn_ph_refs` 20,914 -> 17,990, `fn_nocomment` 2,376 -> 2,206, `field_unk_touched` 554 -> 552, `magic_key` 1,829 -> 1,746, `magic_site` 28,919 -> 27,019, `param_unnamed_proto` 349 -> 348, `unit_findings` 81 -> 80, `prov_upstream_unreviewed` 1,468 -> 1,390; the gate passes on the lowered baseline |
| `eol_check.py 59188ce24` | 157 changed files, 0 with a wrong line ending (155 on the gate tip) |
| `link_report.py` after the build | unchanged: 251 candidate units, 9,396 functions from C, 3,797 from retail's bytes, 3 demoted; the 9,396 linked functions have the same addresses and files; 289 `name` fields differ (the renames); `plan_sha1` differs (`a8bd095f...` -> `6afe3532...`: it hashes the plan with the names), every scalar field equal |
| `python -m pytest -q tests` | 1,243 passed, 4 skipped, 12 subtests passed (355.46 s); the name/rename/eol tests also re-run on this PC on the final tree (147 passed) |
| `configure.py --force-split && ninja` | loadable image `9203646d9aa48ff24eb4ba4b328b02df468a9483` OK, `SLUS_216.21` `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb` OK (both as on `p3fes-complete`) |
| `progress.py --check-dir progress --readme README.md` | passes: game code 99.79% (8,238 of 8,245 functions), whole executable 74.80%, 8,241 essential functions linked from C |

Per-group full verifies of the first version of the branch (every tip `differences: []`; the final tip above is the one that counts): G01 15 name changes, G02-G04 130, G05-G06 178, G07-G09 292, F01-F05 and C01 unchanged.
Three groups first came back with `COMPILE_ERROR` (the prototype fixes of "What I skipped, and what I changed" 2: G02 `btlAIScript.c` 65 functions, G07 `sfl_card.c` 62, G08 `y_stparts.c` 121) and were fixed inside their group commit.

## Applied: function renames (all `inferred`; the evidence is the new line of `config/name_sources.txt`)

### G01 `415c4f34e` (15 rows)

| address | old name | new name | file |
| --- | --- | --- | --- |
| 001738d0 | `func_001738d0` | `datPersonaGetStatWithEquipmentByPcId` | `Data/datPersona.c` |
| 00173c60 | `FUN_00173c60` | `datPersonaGetEquipmentStatBonus` | `Data/datPersona.c` |
| 00175130 | `FUN_00175130` | `datPersonaEquipHeroPersonaById` | `Data/datPersona.c` |
| 00175200 | `FUN_00175200` | `datPersonaSetEquippedHeroPersona` | `Data/datPersona.c` |
| 001752b0 | `FUN_001752B0` | `datPersonaGetEquippedHeroPersonaId` | `Data/datPersona.c` |
| 00175360 | `FUN_00175360` | `datPersonaGetEquippedHeroPersonaSlot` | `Data/datPersona.c` |
| 00175410 | `FUN_00175410` | `datPersonaGetHeroStockCapacity` | `Data/datPersona.c` |
| 001756f0 | `FUN_001756F0` | `datPersonaCountHeroPersonas` | `Data/datPersona.c` |
| 00175820 | `func_00175820` | `datPersonaSetPcPersona` | `Data/datPersona.c` |
| 00175ca0 | `FUN_00175CA0` | `datPersonaIsPartyPersona` | `Data/datPersona.c` |
| 00176210 | `func_00176210` | `datPersonaGetExpForLevel` | `Data/datPersona.c` |
| 00176680 | `func_00176680` | `datPersonaInit` | `Data/datPersona.c` |
| 001775a0 | `func_001775A0` | `datPersonaGetFullName` | `Data/datPersona.c` |
| 00177670 | `func_00177670` | `datPersonaGetFamilyName` | `Data/datPersona.c` |
| 00177790 | `func_00177790` | `datPersonaGetGivenName` | `Data/datPersona.c` |

### G02 `eab9171b4` (72 rows)

| address | old name | new name | file |
| --- | --- | --- | --- |
| 00300c90 | `FUN_00300c90` | `datCalcGetTotalStat` | `Data/datCalc.c` |
| 00301540 | `FUN_00301540` | `datCalcClearBuff` | `Data/datCalc.c` |
| 00301690 | `FUN_00301690` | `datCalcClearAllBuffs` | `Data/datCalc.c` |
| 00301750 | `FUN_00301750` | `datCalcGetBuffLevel` | `Data/datCalc.c` |
| 00302c50 | `FUN_00302c50` | `datCalcApplyBuffClearQueue` | `Data/datCalc.c` |
| 00302d40 | `FUN_00302D40` | `datCalcAdvanceBuffTurns` | `Data/datCalc.c` |
| 00302f50 | `FUN_00302F50` | `datCalcFindExpiredBuff` | `Data/datCalc.c` |
| 00303130 | `FUN_00303130` | `datCalcCalcDamage` | `Data/datCalc.c` |
| 00305970 | `FUN_00305970` | `datCalcRollBadStatus` | `Data/datCalc.c` |
| 00306e80 | `FUN_00306e80` | `datCalcGetUnitAffinity` | `Data/datCalc.c` |
| 003080c0 | `FUN_003080C0` | `datCalcGetElementBit` | `Data/datCalc.c` |
| 003082f0 | `func_003082f0` | `datCalcGetSkillAttribute` | `Data/datCalc.c` |
| 003086f0 | `FUN_003086F0` | `datCalcGetSkillUsability` | `Data/datCalc.c` |
| 003088b0 | `FUN_003088B0` | `datCalcIsWeaponSkill` | `Data/datCalc.c` |
| 00308930 | `FUN_00308930` | `datCalcGetAttackSkillId` | `Data/datCalc.c` |
| 00308a50 | `FUN_00308a50` | `datCalcIsFusionSpell` | `Data/datCalc.c` |
| 00308ed0 | `func_00308ed0` | `datCalcGetWeaponId` | `Data/datCalc.c` |
| 00309490 | `FUN_00309490` | `datCalcRollHitOutcome` | `Data/datCalc.c` |
| 0030a740 | `FUN_0030a740` | `datCalcRollHitKind` | `Data/datCalc.c` |
| 0030b130 | `FUN_0030b130` | `datCalcCheckKnockDown` | `Data/datCalc.c` |
| 0030b9a0 | `FUN_0030b9a0` | `datCalcRollHitCount` | `Data/datCalc.c` |
| 0030bc50 | `FUN_0030bc50` | `datCalcGetEnemyExperience` | `Data/datCalc.c` |
| 0030bde0 | `FUN_0030bde0` | `datCalcRollEnemySpoils` | `Data/datCalc.c` |
| 0030c0c0 | `FUN_0030c0c0` | `datCalcGetAvailableFusionSpell` | `Data/datCalc.c` |
| 0030c520 | `FUN_0030c520` | `datCalcFormulaPhysicalDamage` | `Data/datCalc.c` |
| 0030c930 | `FUN_0030c930` | `datCalcFormulaMagicDamage` | `Data/datCalc.c` |
| 0030cb90 | `FUN_0030cb90` | `datCalcFormulaHealing` | `Data/datCalc.c` |
| 0030cc40 | `FUN_0030cc40` | `datCalcFormulaHitRate` | `Data/datCalc.c` |
| 0030cdb0 | `FUN_0030cdb0` | `datCalcFormulaCriticalRate` | `Data/datCalc.c` |
| 0030cf00 | `FUN_0030cf00` | `datCalcFormulaEscapeChance` | `Data/datCalc.c` |
| 0030d000 | `FUN_0030d000` | `datCalcFormulaCharmRecovery` | `Data/datCalc.c` |
| 0030d0e0 | `FUN_0030d0e0` | `datCalcFormulaDistressRecovery` | `Data/datCalc.c` |
| 0030d1c0 | `FUN_0030d1c0` | `datCalcFormulaDizzyRecovery` | `Data/datCalc.c` |
| 0030d2a0 | `FUN_0030d2a0` | `datCalcFormulaFearRecovery` | `Data/datCalc.c` |
| 0030d380 | `FUN_0030d380` | `datCalcFormulaRageRecovery` | `Data/datCalc.c` |
| 0030d460 | `FUN_0030d460` | `datCalcFormulaFreezeRecovery` | `Data/datCalc.c` |
| 0030d4a0 | `FUN_0030d4a0` | `datCalcFormulaShockRecovery` | `Data/datCalc.c` |
| 0030d4e0 | `FUN_0030d4e0` | `datCalcFormulaAllOutDamage` | `Data/datCalc.c` |
| 0030d610 | `datCalcFormulaRatioOfProducts` | `datCalcFormulaAilmentRate` | `Data/datCalc.c` |
| 0030d760 | `FUN_0030d760` | `datCalcFormulaPhysicalDamageFlag1311` | `Data/datCalc.c` |
| 0030db80 | `FUN_0030db80` | `datCalcFormulaMagicDamageFlag1311` | `Data/datCalc.c` |
| 0030ddf0 | `FUN_0030ddf0` | `datCalcFormulaHealingFlag1311` | `Data/datCalc.c` |
| 0030dec0 | `FUN_0030dec0` | `datCalcFormulaHitRateFlag1311` | `Data/datCalc.c` |
| 0030e030 | `FUN_0030e030` | `datCalcFormulaCriticalRateFlag1311` | `Data/datCalc.c` |
| 0030e180 | `FUN_0030e180` | `datCalcFormulaEscapeChanceFlag1311` | `Data/datCalc.c` |
| 0030e280 | `FUN_0030e280` | `datCalcFormulaCharmRecoveryFlag1311` | `Data/datCalc.c` |
| 0030e360 | `FUN_0030e360` | `datCalcFormulaDistressRecoveryFlag1311` | `Data/datCalc.c` |
| 0030e440 | `FUN_0030e440` | `datCalcFormulaDizzyRecoveryFlag1311` | `Data/datCalc.c` |
| 0030e520 | `FUN_0030e520` | `datCalcFormulaFearRecoveryFlag1311` | `Data/datCalc.c` |
| 0030e600 | `FUN_0030e600` | `datCalcFormulaRageRecoveryFlag1311` | `Data/datCalc.c` |
| 0030e6e0 | `FUN_0030e6e0` | `datCalcFormulaFreezeRecoveryFlag1311` | `Data/datCalc.c` |
| 0030e720 | `FUN_0030e720` | `datCalcFormulaShockRecoveryFlag1311` | `Data/datCalc.c` |
| 0030e760 | `FUN_0030e760` | `datCalcFormulaAllOutDamageFlag1311` | `Data/datCalc.c` |
| 0030e8a0 | `FUN_0030e8a0` | `datCalcFormulaAilmentRateFlag1311` | `Data/datCalc.c` |
| 0030ea00 | `FUN_0030ea00` | `datCalcFormulaPhysicalDamageFlag1319` | `Data/datCalc.c` |
| 0030ee10 | `FUN_0030ee10` | `datCalcFormulaMagicDamageFlag1319` | `Data/datCalc.c` |
| 0030f070 | `FUN_0030f070` | `datCalcFormulaHealingFlag1319` | `Data/datCalc.c` |
| 0030f120 | `FUN_0030f120` | `datCalcFormulaHitRateFlag1319` | `Data/datCalc.c` |
| 0030f290 | `FUN_0030f290` | `datCalcFormulaCriticalRateFlag1319` | `Data/datCalc.c` |
| 0030f3e0 | `FUN_0030f3e0` | `datCalcFormulaEscapeChanceFlag1319` | `Data/datCalc.c` |
| 0030f4e0 | `FUN_0030f4e0` | `datCalcFormulaCharmRecoveryFlag1319` | `Data/datCalc.c` |
| 0030f5c0 | `FUN_0030f5c0` | `datCalcFormulaDistressRecoveryFlag1319` | `Data/datCalc.c` |
| 0030f6a0 | `FUN_0030f6a0` | `datCalcFormulaDizzyRecoveryFlag1319` | `Data/datCalc.c` |
| 0030f780 | `FUN_0030f780` | `datCalcFormulaFearRecoveryFlag1319` | `Data/datCalc.c` |
| 0030f860 | `FUN_0030f860` | `datCalcFormulaRageRecoveryFlag1319` | `Data/datCalc.c` |
| 0030f940 | `FUN_0030f940` | `datCalcFormulaFreezeRecoveryFlag1319` | `Data/datCalc.c` |
| 0030f980 | `FUN_0030f980` | `datCalcFormulaShockRecoveryFlag1319` | `Data/datCalc.c` |
| 0030f9c0 | `FUN_0030f9c0` | `datCalcFormulaAllOutDamageFlag1319` | `Data/datCalc.c` |
| 0030faf0 | `FUN_0030faf0` | `datCalcFormulaAilmentRateFlag1319` | `Data/datCalc.c` |
| 0030fc40 | `FUN_0030fc40` | `datScriptRunFormula` | `Data/datScript.c` |
| 0030fdf0 | `FUN_0030fdf0` | `datScriptEvalTerm` | `Data/datScript.c` |
| 003111f0 | `datScript003111f0` | `datScriptIsSourcePc` | `Data/datScript.c` |

### G03 `3732f7ab7` (24 rows)

| address | old name | new name | file |
| --- | --- | --- | --- |
| 00201b50 | `FUN_00201B50` | `bcmLockCommandInput` | `Cmd/bcm_main.c` |
| 00201ef0 | `FUN_00201EF0` | `bcmCheckSkillCommandUsable` | `Cmd/bcm_main.c` |
| 00202d70 | `FUN_00202D70` | `bcmCreateItemList` | `Cmd/bcm_main.c` |
| 00203030 | `FUN_00203030` | `bcmCreateItemRowTexts` | `Cmd/bcm_main.c` |
| 00203760 | `FUN_00203760` | `bcmCheckPersonaCommandUsable` | `Cmd/bcm_main.c` |
| 00203850 | `FUN_00203850` | `bcmCreatePersonaList` | `Cmd/bcm_main.c` |
| 00203990 | `FUN_00203990` | `bcmCreatePersonaRowTexts` | `Cmd/bcm_main.c` |
| 00204000 | `FUN_00204000` | `bcmBuildOperationRows` | `Cmd/bcm_main.c` |
| 002057c0 | `FUN_002057C0` | `bcmCreateTacticsList` | `Cmd/bcm_main.c` |
| 00206740 | `FUN_00206740` | `bcmCreateSupportList` | `Cmd/bcm_main.c` |
| 002079c0 | `FUN_002079C0` | `bcmDisableAttackCommand` | `Cmd/bcm_main.c` |
| 00207a10 | `bcm00207a10` | `bcmDisableSkillCommand` | `Cmd/bcm_main.c` |
| 00207a60 | `FUN_00207A60` | `bcmDisableItemCommand` | `Cmd/bcm_main.c` |
| 00207ab0 | `FUN_00207AB0` | `bcmDisablePersonaCommand` | `Cmd/bcm_main.c` |
| 00207b00 | `FUN_00207B00` | `bcmDisableEscapeCommand` | `Cmd/bcm_main.c` |
| 00207b50 | `FUN_00207B50` | `bcmDisableWaitCommand` | `Cmd/bcm_main.c` |
| 00207ba0 | `FUN_00207BA0` | `bcmDisableOperationCommand` | `Cmd/bcm_main.c` |
| 00207bf0 | `bcm00207bf0` | `bcmEnableAttackCommand` | `Cmd/bcm_main.c` |
| 00207c40 | `func_00207c40` | `bcmEnableSkillCommand` | `Cmd/bcm_main.c` |
| 00207c90 | `func_00207c90` | `bcmEnableItemCommand` | `Cmd/bcm_main.c` |
| 00207ce0 | `func_00207ce0` | `bcmEnablePersonaCommand` | `Cmd/bcm_main.c` |
| 00207d30 | `func_00207d30` | `bcmEnableEscapeCommand` | `Cmd/bcm_main.c` |
| 00207d80 | `func_00207d80` | `bcmEnableWaitCommand` | `Cmd/bcm_main.c` |
| 00207dd0 | `func_00207dd0` | `bcmEnableOperationCommand` | `Cmd/bcm_main.c` |

### G04 `2dd238aa6` (18 rows)

| address | old name | new name | file |
| --- | --- | --- | --- |
| 002226f0 | `bcmPanel002226f0` | `bcmPanelMoveCursorDown` | `Panel/bcm_panel.c` |
| 002227b0 | `bcmPanel002227b0` | `bcmPanelMoveCursorUp` | `Panel/bcm_panel.c` |
| 00222930 | `bcmPanel00222930` | `bcmPanelOpenItemList` | `Panel/bcm_panel.c` |
| 00222a60 | `bcmPanel00222a60` | `bcmPanelOpenSkillList` | `Panel/bcm_panel.c` |
| 00222b90 | `bcmPanel00222b90` | `bcmPanelRefreshSkillRows` | `Panel/bcm_panel.c` |
| 00222d60 | `FUN_00222D60` | `bcmPanelRefreshItemRows` | `Panel/bcm_panel.c` |
| 00222ed0 | `bcmPanel00222ed0` | `bcmPanelCloseList` | `Panel/bcm_panel.c` |
| 002230e0 | `FUN_002230E0` | `bcmPanelRefreshOperationRows` | `Panel/bcm_panel.c` |
| 00224660 | `bcmPanel00224660` | `bcmPanelOpenPersonaList` | `Panel/bcm_panel.c` |
| 00224860 | `FUN_00224860` | `bcmPanelRefreshPersonaRows` | `Panel/bcm_panel.c` |
| 0022b4e0 | `bcmPanel0022b4e0` | `bcmPanelIsTransitioning` | `Panel/bcm_panel.c` |
| 0022bf60 | `FUN_0022BF60` | `bcmPanelShowConfirmedSkill` | `Panel/bcm_panel.c` |
| 0022c850 | `func_0022c850` | `bppPanelDestroy` | `Panel/bpp_panel.c` |
| 0022e780 | `func_0022e780` | `bppPanelSetCondition` | `Panel/bpp_panel.c` |
| 0022e900 | `func_0022e900` | `bppPanelSetHp` | `Panel/bpp_panel.c` |
| 0022e9a0 | `func_0022e9a0` | `bppPanelSetSp` | `Panel/bpp_panel.c` |
| 0022ecb0 | `FUN_0022ECB0` | `bppPanelSetGaugeFill` | `Panel/bpp_panel.c` |
| 0022f1c0 | `func_0022f1c0` | `bppPanelSetBadStatus` | `Panel/bpp_panel.c` |

### G05 `d1c494b55` (36 rows)

| address | old name | new name | file |
| --- | --- | --- | --- |
| 001fdd60 | `bpRoot001fdd60` | `bpRootBeginCommandInput` | `Panel/bp_root.c` |
| 001fdda0 | `FUN_001FDDA0` | `bpRootEndCommandInput` | `Panel/bp_root.c` |
| 001fddf0 | `FUN_001FDDF0` | `bpRootHasCommandResult` | `Panel/bp_root.c` |
| 001fe5f0 | `bpRoot001fe5f0` | `bpRootRequestResources` | `Panel/bp_root.c` |
| 001fe630 | `bpRoot001fe630` | `bpRootIsLoadingResources` | `Panel/bp_root.c` |
| 001fe7f0 | `bpRoot001fe7f0` | `bpRootAddSelectedUnit` | `Panel/bp_root.c` |
| 001fe810 | `FUN_001FE810` | `bpRootBeginTargetSelection` | `Panel/bp_root.c` |
| 001fe8d0 | `bpRoot001fe8d0` | `bpRootConfirmTargetSelection` | `Panel/bp_root.c` |
| 001fe970 | `bpRoot001fe970` | `bpRootSelectTargetUnit` | `Panel/bp_root.c` |
| 001fe990 | `bpRoot001fe990` | `bpRootGetSelectedTargetUnitId` | `Panel/bp_root.c` |
| 001fea90 | `bpRoot001fea90` | `bpRootIsFusionSpellMessagePending` (r2-btlb; was `bpRootIsCurrentUnitTutorialPending`) | `Panel/bp_root.c` |
| 001fece0 | `bpRoot001fece0` | `bpRootDisableAttackCommand` | `Panel/bp_root.c` |
| 001fed00 | `bpRoot001fed00` | `bpRootEnableAttackCommand` | `Panel/bp_root.c` |
| 001fed20 | `bpRoot001fed20` | `bpRootDisableSkillCommand` | `Panel/bp_root.c` |
| 001fed40 | `bpRoot001fed40` | `bpRootEnableSkillCommand` | `Panel/bp_root.c` |
| 001fed60 | `bpRoot001fed60` | `bpRootDisableItemCommand` | `Panel/bp_root.c` |
| 001fed80 | `bpRoot001fed80` | `bpRootEnableItemCommand` | `Panel/bp_root.c` |
| 001feda0 | `bpRoot001feda0` | `bpRootDisablePersonaCommand` | `Panel/bp_root.c` |
| 001fedc0 | `bpRoot001fedc0` | `bpRootEnablePersonaCommand` | `Panel/bp_root.c` |
| 001fede0 | `bpRoot001fede0` | `bpRootDisableEscapeCommand` | `Panel/bp_root.c` |
| 001fee00 | `bpRoot001fee00` | `bpRootEnableEscapeCommand` | `Panel/bp_root.c` |
| 001fee20 | `bpRoot001fee20` | `bpRootDisableWaitCommand` | `Panel/bp_root.c` |
| 001fee40 | `bpRoot001fee40` | `bpRootEnableWaitCommand` | `Panel/bp_root.c` |
| 001fee60 | `bpRoot001fee60` | `bpRootDisableOperationCommand` | `Panel/bp_root.c` |
| 001fee80 | `bpRoot001fee80` | `bpRootEnableOperationCommand` | `Panel/bp_root.c` |
| 001feec0 | `FUN_001FEEC0` | `bpRootIsAnyTutorialPending` | `Panel/bp_root.c` |
| 001ff160 | `FUN_001FF160` | `bpRootShowEscapeDialog` | `Panel/bp_root.c` |
| 001ff2b0 | `bpRoot001ff2b0` | `bpRootIsEscapeDialogAnswered` | `Panel/bp_root.c` |
| 001ff2d0 | `bpRoot001ff2d0` | `bpRootGetEscapeDialogSelection` | `Panel/bp_root.c` |
| 001ff2f0 | `bpRoot001ff2f0` | `bpRootCloseEscapeDialog` | `Panel/bp_root.c` |
| 001ff350 | `bpRoot001ff350` | `bpRootRequestRushSecondaryHide` | `Panel/bp_root.c` |
| 001ff370 | `FUN_001FF370` | `bpRootClearRushSecondaryHideRequest` | `Panel/bp_root.c` |
| 001ff430 | `func_001ff430` | `bpMiscFindUnitById` | `Panel/bp_misc.c` |
| 001ff500 | `bpMisc001ff500` | `bpMiscFindPartyUnitByCharId` | `Panel/bp_misc.c` |
| 001ff5b0 | `bpMisc001ff5b0` | `bpMiscCountPartyUnits` | `Panel/bp_misc.c` |
| 001ff740 | `bpMisc001ff740` | `bpMiscGetSupportKind` | `Panel/bp_misc.c` |

### G06 `7d57ab30f` (12 rows)

| address | old name | new name | file |
| --- | --- | --- | --- |
| 0020ed70 | `bppMain0020ed70` | `bppMainEnable` | `Cmd/bpp_main.c` |
| 0020edc0 | `bppMain0020edc0` | `bppMainShutdown` | `Cmd/bpp_main.c` |
| 0020edf0 | `bppMain0020edf0` | `bppMainUpdate` | `Cmd/bpp_main.c` |
| 0020f260 | `bppMain0020f260` | `bppMainDraw` | `Cmd/bpp_main.c` |
| 0020f3b0 | `bppMain0020f3b0` | `bppMainCreateEntries` | `Cmd/bpp_main.c` |
| 0020f570 | `bppMain0020f570` | `bppMainRebuildEntries` | `Cmd/bpp_main.c` |
| 0020f720 | `bppMain0020f720` | `bppMainGetEntry` | `Cmd/bpp_main.c` |
| 0020f7d0 | `bppMain0020f7d0` | `bppMainRequestStatusRefresh` | `Cmd/bpp_main.c` |
| 0020f8b0 | `bppMain0020f8b0` | `bppMainCancelStatusRefresh` | `Cmd/bpp_main.c` |
| 0020f9a0 | `bppMain0020f9a0` | `bppMainRequestHide` | `Cmd/bpp_main.c` |
| 0020fa80 | `bppMain0020fa80` | `bppMainEnableActionOverlay` | `Cmd/bpp_main.c` |
| 0020fb60 | `bppMain0020fb60` | `bppMainDisableActionOverlay` | `Cmd/bpp_main.c` |

### G07 `91f89bc9f` (46 rows)

| address | old name | new name | file |
| --- | --- | --- | --- |
| 00210d90 | `bsaMain00210d90` | `bsaMainUpdate` | `Cmd/bsa_main.c` |
| 00213e80 | `bsaMain00213e80` | `bsaMainDraw` | `Cmd/bsa_main.c` |
| 0021b920 | `func_0021b920` | `bpResInit` | `Cmd/bse_main.c` |
| 0021b940 | `func_0021b940` | `bpResRequestPanelArchive` | `Cmd/bp_res.c` |
| 0021bb60 | `bpRes0021bb60` | `bpResShutdown` | `Cmd/bp_res.c` |
| 0021bcb0 | `func_0021bcb0` | `bpResUpdate` | `Cmd/bp_res.c` |
| 0021c5d0 | `func_0021c5d0` | `bpResGetTacticsMessage` | `Cmd/bp_res.c` |
| 0021c7f0 | `func_0021c7f0` | `bpResRequestTutorialArchive` | `Cmd/bp_res.c` |
| 00242c60 | `FUN_00242c60` | `bpcShutdown` | `Cmd/bpc_main.c` |
| 002449d0 | `FUN_002449D0` | `bpcConfirmSelection` | `Cmd/bpc_main.c` |
| 002484a0 | `FUN_002484A0` | `bpmShutdown` | `Cmd/bpm_main.c` |
| 00248bb0 | `FUN_00248BB0` | `bpmDraw` | `Cmd/bpm_main.c` |
| 00249130 | `func_00249130` | `bpmIsActive` | `Cmd/bpm_main.c` |
| 00249240 | `bpe00249240` | `bpeInit` | `Cmd/bpm_main.c` |
| 00249250 | `bpe00249250` | `bpeShutdown` | `Cmd/bpe_main.c` |
| 002492b0 | `func_002492b0` | `bpeUpdate` | `Cmd/bpe_main.c` |
| 00249600 | `bpe00249600` | `bpeIsActive` | `Cmd/bpe_main.c` |
| 0024a260 | `func_0024a260` | `bpListUpdate` | `Cmd/bp_list.c` |
| 0024c110 | `func_0024c110` | `baiMainUpdate` | `Cmd/bai_main.c` |
| 0024cca0 | `FUN_0024CCA0` | `baiMainDraw` | `Cmd/bai_main.c` |
| 0024da20 | `func_0024da20` | `gcPoseShutdown` | `Cmd/gc_pose.c` |
| 0024da60 | `func_0024da60` | `gcPoseRegister` | `Cmd/gc_pose.c` |
| 0024daf0 | `func_0024daf0` | `gcPoseUnregister` | `Cmd/gc_pose.c` |
| 0024f960 | `gcPose0024f960` | `gcPoseGetPosition` | `Cmd/gc_pose.c` |
| 0024f9f0 | `gcPose0024f9f0` | `gcPoseSetPosition` | `Cmd/gc_pose.c` |
| 0024fba0 | `gcPose0024fba0` | `gcPoseGetRotation` | `Cmd/gc_pose.c` |
| 0024fc40 | `gcPose0024fc40` | `gcPoseSetRotation` | `Cmd/gc_pose.c` |
| 00251050 | `bpTut00251050` | `bpTutInit` | `Cmd/gc_pose.c` |
| 00251060 | `FUN_00251060` | `bpTutShutdown` | `Cmd/bp_tut.c` |
| 002510d0 | `func_002510D0` | `bpTutUpdate` | `Cmd/bp_tut.c` |
| 00251f20 | `bpo00251f20` | `bpoInit` | `Cmd/bp_tuta.c` |
| 00251f30 | `bpo00251f30` | `bpoShutdown` | `Cmd/bp_tuta.c` |
| 00252060 | `bpo00252060` | `bpoUpdate` | `Cmd/bpo_main.c` |
| 002520f0 | `FUN_002520F0` | `bpoDraw` | `Cmd/bpo_main.c` |
| 00252e60 | `bpd00252e60` | `bpdInit` | `Cmd/bpo_main.c` |
| 00252e80 | `FUN_00252E80` | `bpdShutdown` | `Cmd/bpo_main.c` |
| 00252e90 | `bpd00252e90` | `bpdEnable` | `Cmd/bpd_main.c` |
| 00252ee0 | `bpd00252ee0` | `bpdDisable` | `Cmd/bpd_main.c` |
| 00252f30 | `FUN_00252F30` | `bpdUpdate` | `Cmd/bpd_main.c` |
| 002532b0 | `FUN_002532B0` | `bpdDraw` | `Cmd/bpd_main.c` |
| 0025be00 | `bpDialog0025be00` | `bpDialogShutdown` | `Cmd/bp_dialog.c` |
| 0025be60 | `FUN_0025BE60` | `bpDialogOpen` | `Cmd/bp_dialog.c` |
| 0025c110 | `bpDialog0025c110` | `bpDialogClose` | `Cmd/bp_dialog.c` |
| 0025c190 | `bpDialog0025c190` | `bpDialogIsAnswered` | `Cmd/bp_dialog.c` |
| 0025c220 | `func_0025c220` | `bpDialogUpdate` | `Cmd/bp_dialog.c` |
| 0025c9c0 | `FUN_0025C9C0` | `bpDialogDraw` | `Cmd/bp_dialog.c` |

### G08 `5fda648b2` (19 rows)

| address | old name | new name | file |
| --- | --- | --- | --- |
| 00208ad0 | `func_00208ad0` | `bausInit` | `Panel/baus_main.c` |
| 00208b20 | `func_00208b20` | `bausShutdown` | `Panel/baus_main.c` |
| 0021cca0 | `func_0021cca0` | `bpTexGetFrame` | `Panel/bp_tex.c` |
| 0021cce0 | `func_0021cce0` | `bpTexGetFrameRaster` | `Panel/bp_tex.c` |
| 0021cd00 | `func_0021cd00` | `bpTexGetFrameUv` | `Panel/bp_tex.c` |
| 0021d3b0 | `func_0021d3b0` | `bpTexSetQuadFrame` | `Panel/bp_tex.c` |
| 0021d890 | `func_0021d890` | `bpTexSetQuadCorners` | `Panel/bp_tex.c` |
| 0021d8e0 | `func_0021d8e0` | `bpTexSetQuadRect` | `Panel/bp_tex.c` |
| 0021d950 | `func_0021d950` | `bpTexSetQuadColor` | `Panel/bp_tex.c` |
| 0021dd60 | `func_0021dd60` | `bpTexSetQuadCornerColors` | `Panel/bp_tex.c` |
| 0021eac0 | `func_0021eac0` | `bpTexSetQuadDepth` | `Panel/bp_tex.c` |
| 00238980 | `bpIFont00238980` | `bpIFontSetNumber` | `Result/bp_ifont.c` |
| 002673f0 | `opTitle002673f0` | `opTitleShutdown` | `Panel/op_title.c` |
| 00267430 | `opTitle00267430` | `opTitleUpdate` | `Panel/op_title.c` |
| 00268e20 | `opTitle00268e20` | `opTitleDraw` | `Panel/op_title.c` |
| 00269640 | `opTitle00269640` | `opTitleIsReady` | `Panel/op_title.c` |
| 00269690 | `opTitle00269690` | `opTitleCreateMesh` | `Panel/op_title.c` |
| 002699a0 | `opTitle002699a0` | `opTitleFreeMesh` | `Panel/op_title.c` |
| 002699d0 | `opTitle002699d0` | `opTitleDrawMesh` | `Panel/op_title.c` |

### G09 `2fd465d6c` (47 rows)

| address | old name | new name | file |
| --- | --- | --- | --- |
| 001f0990 | `func_001f0990` | `brRootShutdownSubsystems` | `Result/br_root.c` |
| 001f0ad0 | `func_001f0ad0` | `brRootInitFromBattleResult` | `Result/br_root.c` |
| 001f0c40 | `func_001f0c40` | `brRootAddRewardItems` | `Result/br_root.c` |
| 001f0ff0 | `func_001f0ff0` | `brRootStartHeroLevelUp` | `Result/br_root.c` |
| 001f1240 | `func_001f1240` | `brRootCalcExperienceReward` | `Result/br_root.c` |
| 001f13b0 | `func_001f13b0` | `brRootApplyHeroExperience` | `Result/br_root.c` |
| 001f1ae0 | `func_001f1ae0` | `brRootStartBattleResult` | `Result/br_root.c` |
| 001f1b00 | `func_001f1b00` | `brRootIsResultActive` | `Result/br_root.c` |
| 001f1b60 | `brRoot001f1b60` | `brRootBeginResult` | `Result/br_root.c` |
| 001f1df0 | `brRoot001f1df0` | `brRootGetPartyIds` | `Result/br_root.c` |
| 001f2080 | `func_001f2080` | `brRootCreateShuffleRootTask` | `Result/br_root.c` |
| 001f2ff0 | `func_001f2ff0` | `brRootShutdownShuffleSubsystems` | `Result/br_root.c` |
| 001f48d0 | `func_001f48d0` | `sflRootRequestGroundArchive` | `Result/sfl_root.c` |
| 001f4a00 | `func_001f4a00` | `sflRootCreateShuffleCommand` | `Result/sfl_root.c` |
| 001f9e90 | `sflResult001f9e90` | `brfAddFriendExperience` | `Result/br_friend.c` |
| 001faea0 | `func_001faea0` | `brfEvolvePartyPersonaCommand` | `Result/br_friend.c` |
| 001fbdf0 | `func_001fbdf0` | `brDataAdjustExperience` | `Result/br_data.c` |
| 00233970 | `brRes00233970` | `brResInit` | `Result/br_res.c` |
| 002339d0 | `brRes002339d0` | `brResRequestBaseArchive` | `Result/br_res.c` |
| 00233ad0 | `brRes00233ad0` | `brResIsBaseArchiveLoading` | `Result/br_res.c` |
| 00233b20 | `brRes00233b20` | `brResRequestLevelArchive` | `Result/br_res.c` |
| 00233bb0 | `brRes00233bb0` | `brResIsLevelArchiveLoading` | `Result/br_res.c` |
| 00233c00 | `brRes00233c00` | `brResRequestLvhArchive` | `Result/br_res.c` |
| 00233d20 | `brRes00233d20` | `brResIsLvhArchiveLoading` | `Result/br_res.c` |
| 00233e70 | `brRes00233e70` | `brResShutdown` | `Result/br_res.c` |
| 00234070 | `brRes00234070` | `brResUpdate` | `Result/br_res.c` |
| 00234570 | `brRes00234570` | `brResGetTexture` | `Result/br_res.c` |
| 00234630 | `brRes00234630` | `brResGetIcon` | `Result/br_res.c` |
| 00234820 | `brPanel00234820` | `brPanelInit` | `Result/br_res.c` |
| 00234960 | `brPanel00234960` | `brPanelShutdown` | `Result/br_panel.c` |
| 002350f0 | `brPanel002350f0` | `brPanelDraw` | `Result/br_panel.c` |
| 0024be40 | `func_0024be40` | `brpResRequestBirthArchive` | `Result/brp_res.c` |
| 0025f4a0 | `brItem0025f4a0` | `brItemUpdateStockOverBgTask` | `Result/br_item.c` |
| 0025f510 | `brItem0025f510` | `brItemDestroyStockOverBgTask` | `Result/br_item.c` |
| 002626e0 | `brHero002626e0` | `brHeroInit` | `Result/br_hero.c` |
| 00262730 | `brHero00262730` | `brHeroShutdown` | `Result/br_hero.c` |
| 002630e0 | `brHero002630e0` | `brHeroRelease` | `Result/br_hero.c` |
| 00263db0 | `brHero00263db0` | `brHeroDraw` | `Result/br_hero.c` |
| 00275a70 | `func_00275a70` | `brLvpnlInit` | `Result/brp_root.c` |
| 00275bc0 | `func_00275bc0` | `brLvpnlUpdate` | `Result/br_lvpnl.c` |
| 00275cb0 | `func_00275cb0` | `brLvpnlDraw` | `Result/br_lvpnl.c` |
| 00276d30 | `func_00276d30` | `brpParamShutdown` | `Result/brp_param.c` |
| 002770f0 | `func_002770f0` | `brpParamUpdate` | `Result/brp_param.c` |
| 00278550 | `func_00278550` | `brpParamDraw` | `Result/brp_param.c` |
| 00279510 | `func_00279510` | `brpParamSetStatNumber` | `Result/brp_param.c` |
| 00279580 | `func_00279580` | `brpParamSetStatValue` | `Result/brp_param.c` |
| 002795f0 | `func_002795f0` | `brpParamSetStatGain` | `Result/brp_param.c` |

## Fields (F01-F05; "occurrences" = declarations + uses of the scan, both `NON_MATCHING` arms)

| group | struct | offset | old | new | occurrences | evidence (what I read; the header comment says it) |
| --- | --- | --- | --- | --- | ---: | --- |
| F01 | `BcmWork` | 0x0c | `unk_000C` | `availableCommands` | 1 + 17 | bit mask, one bit per wheel button (0x20 attack, 1 skill, 2 item, 4 persona, 8, 0x10 escape, 0x40 wait), set while the command's `panelFlags` bit is clear (`FUN_002056A0` / `FUN_00205700` / `FUN_00205760`, the list builders), read by the button loop of `bcmUpdate` and the L1 (needs 4) / Square (needs 0x40) shortcuts |
| F01 | `BcmWork` | 0x20 | `unk_0020` | `supportKind` | 1 + 14 | `bcmInit` stores `bpMiscGetSupportKind` (0/1 by flags 0x141/0x140, else 2); 2 asserts out of the Support list builders, 1 adds the Oracle row |
| F01 | `BcmWork` | 0x3b0 | `ids3b0` | `tacticIds` | 1 + 10 | ids 1..10 of the Tactics list, `sBcmTacticNames[id - 1]` labels them (`bcmCreateTacticsList`) |
| F01 | `BcmWork` | 0x408 | `types408` | `supportTypes` | 1 + 7 | row types 0 Analyze / 1 Request Help / 2 Oracle of the Support list (`bcmCreateSupportList`) |
| F01 | `BcmWork` | 0x7794 | `itemArchive` | `tacticsArchive` | 1 + 3 | its only use is the tactic description text (`bcmRefreshTacticsRowTexts`); item and skill descriptions come from `FUN_003c7d60(5)` / `(7)`; pairs with `bpResGetTacticsMessage` (G07) |
| F02 | `BpRootWork` | 0xbf40 | `personaMenu` | `partyPanels` | 1 + 1 | type-driven: a `BppMainWork` (the party status panels) |
| F02 | `BpRootWork` | 0x1c08c | `selectionEffect` | `resources` | 1 + 1 | type-driven: a `BpResWork` (panel textures and message archives) |
| F02 | `BpRootWork` | 0x341b0 | `counter` | `dialog` | 1 + 1 | the 0x530 work area handed to the dialog init (`bpDialog0025bdf0` stores it in `gBpDialogWork`) |
| F02 | `BpRootWork` | 0x346e0 | `dialog` | `rush` | 1 + 1 | a `BpRushWork`, installed into `gBpRushWork` by `FUN_0025cf00` (the swap with the row above is one edit) |
| F03 | `BppMainEntry` | 0x10 | `value10` | `lastHp` | 1 + 3 | `bppMainUpdate` compares it with `datGetHp` and calls `bppPanelSetHp` when it differs; `bppMainCreateEntries` sets it to -1 |
| F03 | `BppMainEntry` | 0x14 | `value14` | `lastSp` | 1 + 3 | same for `datGetSp` / `bppPanelSetSp` |
| F03 | `BppMainEntry` | 0x18 | `value18` | `lastBadStatus` | 1 + 3 | same for the masked bad-status word / `bppPanelSetBadStatus` |
| F03 | `BppMainEntry` | 0x1c | `value1c` | `lastCondition` | 1 + 3 | same for `datGetPhysicalCondition` / `bppPanelSetCondition` |
| F03 | `BppPanelWork` | 0x528 | `commandId` | `condition` | 1 + 5 | `bppPanelSetCondition` stores the physical condition 1..5 (0 none) and selects the icon frame from it |
| F03 | `BppPanelWork` | 0x530 | `commandQuad` | `conditionQuad` | 1 + 5 | the condition icon quad (`gBppPanelCommandColors` rows are indexed by `condition`) |
| F03 | `BppPanelWork` | 0x834 | `firstValue` | `hp` | 1 + 3 | `bppPanelSetHp(value)`; `BrHeroWork` already uses hp/maxHp/sp/maxSp/hpDigits/spDigits; offsets 0x830..0x854 added to the declarations |
| F03 | `BppPanelWork` | 0x838 | `firstMax` | `maxHp` | 1 + 3 | the HP gauge scale (`datGetMaxHp` in `bppMainCreateEntries`) |
| F03 | `BppPanelWork` | 0x83c | `secondValue` | `sp` | 1 + 3 | `bppPanelSetSp(value)` |
| F03 | `BppPanelWork` | 0x840 | `secondMax` | `maxSp` | 1 + 3 | the SP gauge scale |
| F03 | `BppPanelWork` | 0x860 | `firstDigits` | `hpDigits` | 1 + 9 | the HP number digits |
| F03 | `BppPanelWork` | 0xb60 | `secondDigits` | `spDigits` | 1 + 9 | the SP number digits |
| F03 | `BppPanelWork` | 0xe60 | `firstGauge` | `hpGauge` | 1 + 4 | the HP gauge quad |
| F03 | `BppPanelWork` | 0xf60 | `secondGauge` | `spGauge` | 1 + 5 | the SP gauge quad |
| F03 | `BppMainWork` / `BppMainEntry` | - | (comments) | "party status panel(s)" | 2 | the headers said "battle-order panel" |
| F04 | `DatUnit` | 0x29 | `secondaryLevels` | `buffTurns` | 1 + 16 | 4-bit turn counters per buff index: `datCalcAdvanceBuffTurns` adds 1 per finished action (cap 15), `datCalcFindExpiredBuff` reads them (3 turns, indices 8 and 9 at > 0), `datCalcClearBuff` zeroes them; plus the inlines `datCalcGetSecondaryLevel` / `datCalcSetSecondaryLevel` -> `datCalcGetBuffTurns` / `datCalcSetBuffTurns` |
| F05 | `BrpParamEntry` | 0x0 | `drawHandle` | `statNumber` | 1 + 3 | the value argument of the number layout calls (`bpIFontSetNumber`, `bpIFont00238dc0`); both callers pass `datPersonaGetTotalStat`; pairs with `brpParamSetStatNumber` (G09) |

## Orpheus (read-only `git grep` of `origin/main` `f702059` and `fix/stack-layout` `ddd2891` in <local checkout>, excluding `parked/p4` and the `decomp` submodule; <worktree>, outputs `orph_main.txt` / `orph_stack.txt`)

Searched: the 104 old names (module-address names and the one existing real name), the `FUN_`/`func_` spellings (any hex case) of the 289 renamed addresses, the 23 old field names as `->x` / `.x`, the two renamed inlines.
**Field names: 0 hits** (nothing in Orpheus spells a renamed member). What a submodule bump has to follow:

- **Code-visible: the three mirror rows** (<worktree> over the 491 / 509 rows of `mirror_fixes.txt`, `mirror_fixes_late.txt`, `mirror_zero_init.txt`; exactly these three rows are affected):
  `config/mirror_fixes_late.txt` rows **106, 107, 108** (`src/Main/Social/sfl_card.c`; on `fix/stack-layout` the same rows now, 112-114 earlier): their `old` text is `extern void FUN_004bdde0(f32, f32*, const f32*, u32);`,
  `FUN_004bdde0(180.0f, (f32 *)&node->panel.rotation, local.rotation, 0);` and `FUN_004bdde0(180.0f, local.transformed, local.origin, 0);`; the decomp has `extern void FUN_004bdde0(f32, RtQuat*, const f32*, u32);`,
  `FUN_004bdde0(180.0f, &node->panel.rotation, local.rotation, 0);` and `FUN_004bdde0(180.0f, &local.transformed, local.origin, 0);` now (the G07 prototype fix), so the rows stop matching; update both columns
  (`new` text: `FUN_004bdde0(&node->panel.rotation, local.rotation, 180.0f, 0);` and so on).
- `config/port0_views.tsv:6, 89` (rows keyed by the callee's placeholder `FUN_00302d40` -> `datCalcAdvanceBuffTurns`, `func_00176210` -> `datPersonaGetExpForLevel`, quoting the header prototype text);
  `tools/p3/data/override_map.tsv` p3-name column: line 83 `datCalcFormulaRatioOfProducts` -> `datCalcFormulaAilmentRate` and the placeholder spellings of lines 65, 67, 70, 74-78, 80-82, 84, 85 (13 rows: the datCalc functions);
  `tools/p3/data/twinmap.tsv` p3-name column: 15 rows with module-address names (lines 484, 528, 779, 780, 3104, 3380, 3384, 3522, 3657, 4776, 5126, 5199, 8322, 8427, 8975; the `old -> new` of each is the table by address below).
- Comment/evidence text only (no code reads it): `src/platform/pad/input_script.c` (comments naming `opTitle00269640` :1453 -> `opTitleIsReady`, `FUN_00306e80` :541 and :1913 -> `datCalcGetUnitAffinity`), `cmake/p3/900-link.cmake:116` (`FUN_00206740` ->
  `bcmCreateSupportList`), `config/p3_literals.tsv:832` (evidence text, `FUN_00306e80`), `config/uninit_expected.txt:9` (`FUN_00303130` -> `datCalcCalcDamage`), `config/bounds_ledger.tsv:26` (`func_00175410` -> `datPersonaGetHeroStockCapacity`),
  `tools/mipsdiff/sigs.txt:36`, `docs/p3/bug-classes.md`, `docs/p3/override-worklist.md:88`, `docs/p3/INPUT-SCRIPTS.md:36`, `docs/p3/M3-REPORT.md:349`; `config/mirror_fixes_late.txt:176` on `fix/stack-layout` (reason column spells `gcPose0024f9f0`).

## Registry

- `config/name_sources.txt`: 289 old lines replaced / new lines appended (`inferred`), 14 reasons rewritten afterwards (the cleanup in the list above: 11 forwarders, `datCalcFormulaAilmentRate`, `bppPanelSetCondition`, `brfEvolvePartyPersonaCommand`), and the reasons of five other names edited by hand for the renamed fields (`bcmInit`, `gBpRushWork`, `gBppPanelCommandColors`, `datCalcAdvanceBuffTurns`, `datCalcFindExpiredBuff`).
- `config/symbols_recovered.txt` / `config/symbol_addrs.txt`: the registrations of the renamed real names moved to the new names (`rename.py`); `config/name_twins_allowlist.txt`: the `003086f0` line left (both spellings are one name now);
  `config/proto_conflicts_baseline.txt`, `config/retail_view_allowlist.txt`, `config/defuse_allowlist.txt`: keys re-spelled by `rename.py`; `config/argcast_allowlist.txt`: one line removed (G07); `config/name_truth_baseline.txt`: above.
- `config/name_reviewed.txt`: no line mentions any old or new name of this batch (nothing to re-key).

## Appendix: C01 rows not applied (67: the function already has a comment)

With a comment inside the body (39): 001f1c90 `func_001f1c90`, 001f1f40 `func_001f1f40`, 001fa0d0 `func_001fa0d0`, 001faea0 `brfEvolvePartyPersonaCommand`, 001fba70 `func_001fba70`, 00204760 `FUN_00204760`, 00205000 `FUN_00205000`, 0020f3b0 `bppMainCreateEntries`, 00210d90 `bsaMainUpdate`, 00213e80 `bsaMainDraw`, 0021b940 `bpResRequestPanelArchive`, 00223290 `func_00223290`, 00224150 `func_00224150`, 00224940 `func_00224940`, 00228e40 `func_00228e40`, 00229b40 `func_00229b40`, 0022a2b0 `func_0022a2b0`, 0022ae80 `func_0022ae80`, 0022c8a0 `func_0022c8a0`, 0022f3b0 `FUN_0022f3b0`, 00236390 `brPanel00236390`, 00243150 `func_00243150`, 00249c10 `func_00249c10`, 0024adf0 `func_0024adf0`, 002520f0 `bpoDraw`, 0025da30 `FUN_0025da30`, 0025ed40 `FUN_0025ed40`, 0025f5d0 `func_0025f5d0`, 00262790 `brHero00262790`, 00267430 `opTitleUpdate`, 002760f0 `func_002760f0`, 00279940 `func_00279940`, 00300750 `FUN_00300750`, 00300b60 `FUN_00300b60`, 00300c90 `datCalcGetTotalStat`, 00301230 `FUN_00301230`, 00309080 `FUN_00309080`, 001ffc60 `bcmEndCommandInput`, 001fff40 `bcmUpdate`

With a comment block directly above the marker (28): 001754a0 `func_001754a0`, 001f2080 `brRootCreateShuffleRootTask`, 002025e0 `FUN_002025E0`, 00202a10 `FUN_00202A10`, 00203030 `bcmCreateItemRowTexts`, 00203410 `FUN_00203410`, 00203850 `bcmCreatePersonaList`, 00203990 `bcmCreatePersonaRowTexts`, 00203c30 `FUN_00203C30`, 00203de0 `FUN_00203DE0`, 002060b0 `FUN_002060B0`, 00206170 `FUN_00206170`, 00207010 `FUN_00207010`, 0021f150 `func_0021f150`, 00222fa0 `bcmPanel00222fa0`, 002230e0 `?`, 00224660 `bcmPanelOpenPersonaList`, 00225040 `FUN_00225040`, 002350f0 `brPanelDraw`, 00248620 `func_00248620`, 00251060 `?`, 002771f0 `func_002771f0`, 00306020 `FUN_00306020`, 00306bc0 `?`, 00309490 `datCalcRollHitOutcome`, 0030a740 `datCalcRollHitKind`, 0030b130 `?`, 001ff890 `bcmBeginCommandInput`


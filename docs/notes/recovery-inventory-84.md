# Recovery inventory 84: r5-e2: tier A magic numbers of the field / event group (R5 phase 2, apply batch E2)

from `p3fes-complete` (`e88769c185`). Input: <worktree> (the reviewed list of `r5erev-e2`, 12/11, written on) with its rules (`r5erev-e2-rules.txt`, the MEDIUM ones are
`r5erev-e2-rules-medium.txt`, held), the physical condition names (`r5erev-e2-physcond.txt`) and the reviewer's rows (`r5erev-e2.tsv`). Only HIGH rows were applied: **48 HIGH rules of the review (793 sites on) plus 4 rules, 2 rule edits and the hand sites below**.
Scratch: <worktree> (scripts, `rows-e2.tsv` = the reviewed HIGH rows expanded to one constant per row for `enum_sites.py --check`, the census `raw_e2.json`); epyc `~/p3decomp/r5e2` (podman `localhost/p3decomp-ci`).

## 1. What was applied (one commit per group)

| commit | content |
| --- | --- |
| T | `tools/enum_sites.py`: `MINOR_OF_MAJOR` gains the Tartarus block majors (`FLD_MAJOR_THEBEL` .. `ADAMAH`, `JOURNEY_BLOCK_7`, `ANSWER_BLOCK_1..7` -> `minor_block`), `FLD_MAJOR_ABYSS_OF_TIME` -> `minor_abyss`, `FLD_MAJOR_ANSWER_PAULOWNIA_MALL` -> `minor_mall`; the families `minor_block` (`FldMinorIdBlock`) / `minor_abyss` (`FldMinorIdAbyss`) are registered and mapped to `k_minorIds.h`; the major side of the pair pattern accepts the locals `major` / `mapMajor` (word-boundary guarded; R10 adds `fldMajor` and the negated pair). The `minor_answerdorm` family of the review is MEDIUM and not registered |
| A | headers (names final): `k_majorIds.h` (`FLD_MAJOR_ANSWER_DORM` 4, `ANSWER_PAULOWNIA_MALL` 5, `JOURNEY_BLOCK_7` 27, `LOVE_HOTEL` 34, `UNDERGROUND` 35, `ANSWER_BLOCK_1..7` 41..47; macros `FLD_MAJOR_BATTLE_FIELD_BASE` 200 and `FLD_MAJOR_NONE` (-1)), `k_minorIds.h` (`FldMinorIdBlock`, `FldMinorIdAbyss`; `FLD_MINOR_THEBEL_FINAL` / `ARQA_FINAL` and their two empty enums deleted), `resrcManager.h` (`RESRC_FLAG_VISIBLE` / `PERSONA` / `DRAW_BASE` / `DIRECTIONAL_ONLY` / `CUSTOM_LIGHT`, `RESRC_TYPE_07` -> `RESRC_TYPE_CAMERA`), `mdlManager.h` (`MDL_RMD_CHUNK_WORLD` / `SPLINE`), `mt_evtIds.h` (PM1 / PM2 section ids with the element sizes, `EvtPmFile`, `EvtAdxBgmMode`, `EvtAdxSeCommand`, `EvtBustUpMode`, `EvtP3effMode`, `EvtCondOnMode`, `EvtParamUdStat`, `EVT_SCENE_OPTION_*`; `EVT_PM2_SECTION_PATH_BLOCKS` -> `SLIGHT_BLOCKS`), `k_data.h` (`FldSupportScriptProc`, `FldFieldScriptProc` with the existing `FLDSCR_DIED_IN_TARTAROS` as its enumerator, `FldDungeonScriptProc`), `y_misc_internal.h` (`Y_REPORT_PROC_LV_UP` / `PARTY_TALK`, `YFollowerHealSkill`), `k_field.h` (`DUNGEON_CELL_DOOR_*`, `FldHitAreaPoint`), `k_lbox.h` (`KlboxEntryType`), `h_snd.h` (`HSND_BGM_ABYSS_*` 94..101), `kwlnTask.h` (`KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11`, decimal 4207 = 0x106f in the style of the neighbours), `datAuxData.h` (`DatAuxSlot`); the two enumerator renames at their 8 uses (W2, W3, W4). `g_data.h` (A15 / W1, the physical condition names) is batch e3's commit `e0c6e805ce`, merged here, not redone; its `pcId` -> `condition` local rename (H8) is part of it |
| R0 | the families and rules of the review in `config/enum_rules.txt` (see section 2), not yet applied |
| R1 / R1b / R1c | `e2-major-cmp` 138, `e2-major-none` 2, `e2-major-battle-bound` 8; then the pair rule `fldminor-pair` (156 sites), then the 2 `(4, 10)` pairs of `k_field.c` through the existing `fldmajor-cmp` |
| R2 | `e2-restype-call` 47, `-cmp` 11, `-backup` 10, `e2-resrc-flags-scene` 57 / `-field` 28 / `-btl` 1 / `-fldrc` 1, `e2-modeltype-footstep` 30 / `-fbn` 3, `e2-rwchunk-switch` 7, `e2-collisctl-call` 11; the private `SCENEDRAW_RESRC_FLAG_*` (k_sceneDraw.c, 5 macros, ~50 uses) and `FLDSHADOW_RESOURCE_FLAGS_*` (k_shadow.c, 2 macros, 4 uses) replaced by the shared `RESRC_FLAG_*` (H9; `FLDSHADOW_..._MATRIX` is the same bit as `CUSTOM_LIGHT`) |
| R3 | `e2-pmsection-table` 28, `-scene` 17, `e2-pmfile-mode` 23, `e2-sceneopt-bits` 24 |
| R4 | `e2-script-fuka` 6, `-field-header` 2, `-field-memory` 5, `-dungeon` 3, `-member-lvup` 2 |
| R5 | `e2-bgm-play` 48, `e2-channel-ambience` 13, `e2-month-call` 68, `e2-adxbgm-mode` 7, `-adxse-mode` 8, `-bup-mode` 6, `-condon-mode` 6 |
| R6 | `e2-physcond-jump` 6, `-hirusasoi` 4, `e2-paramud-stat` 32, `e2-personastat-call` 5, `e2-datclear-call` 4, `e2-unitop-footstep` 4 / `-commit` 2, `e2-cevent-commit` 6, `e2-p3eff-mode` 13, `e2-padbtn-listcursor` 16, `e2-vpad-input` 14, `e2-dataux-high` 13 |
| R7 | `e2-lbox-type` 50, `e2-areapoint-switch` 5, `e2-im3d-flags` 3, `e2-primtype-call` 3, `e2-adminiseq-cmp` 3, `e2-ydir-switch` 4, `e2-dungeon-door` 24, `e2-heal-skill-switch` 3 |
| R8 | `e2-prio-2d` 37 (+ the `#include "Kernel/Kwln/kwlnTask.h"` of `_h_camp_comu.c`, a unity part with its own include block) |
| R9 | `e2-physcond-condon` 6 (new rule), the Python rule `dungeoncell-pattern` widened to `k_dungeon.c` (H7, 2 sites) |
| T2 | `enum_sites.py --check`: the `minor_*` families are covered by `fldminor-pair` (a minor id row needs no rule of its own) |
| H | the hand sites: `0x20003` -> `rwMATRIXINTERNALIDENTITY \| rwMATRIXTYPEORTHONORMAL` (17), `k_fldFrame.c` boss range (2), the four `+ 0xc8` / `221` battle arena sums, `evtChildHasPathBlock` (3), `FldrcRes::flags & 1` -> `FLDFRAME_COLLIS_FLAG_STATICWORLD` (5), the `Y_HEAL_CASE(Y_HEAL_SKILL_*)` macro arguments (6), `K_FldFrame_CreateEplTask(.., state, ..)` -> `duration` (H11) |
| R10 | the leftovers the census check found: `fldminor-pair` also reads the local `fldMajor` and the negated pair `major != X \|\| minor != N` (4 sites), `e2-major-battle-bound` also covers `k_support.c` (1 site) |

## 2. Differences from the review (all kept inside HIGH: the value-to-name map of an existing constant, or a rule the review's own table names)

* **Family `e2major` is the whole `FldMajorId` enum** (`enum:` instead of `values:` of the 12 new ids). With `values:` the rule spelled the new ids next to literals of the same variable (`major == FLD_MAJOR_ANSWER_DORM || ... || major == 6`) and the pair rule could not see
  `major == 0x1A` (Adamah) of `K_FldEvent_AreOrdersAllowed`; with the enum the same rule also spells the 38 existing names (`FLD_MAJOR_SCHOOL`, `DORM`, `GODAIGO`, `FOREST`, `ADAMAH`, ...) of the same variables in the same seven files (138 sites instead of 100; 8 left = ids without a name). Same value, same variable.
* **`e2-dungeon-door`** (24 sites): `r5erev-e2.tsv` lists the rule for the two `DUNGEON_CELL_DOOR_*` rows but neither rule file contains it. Written here as `kind: mask`, `ands: connections`, file `k_dungeon.c` (the flagbits chain cannot read `cells[r][c].connections`).
  The 24 sites are the edge tests of `K_FldDungeon_FindPatternPlacement` and the neighbour tests at 852..867 / 915..939; the `(1 << (i + 4)) & ...connections` at 958 stays.
  I also rewrote the claim of `DUNGEON_CELL_OPEN_*`'s comment ("not the door bits ... a different byte"): the door bits are the high nibble of the same byte (`k_dungeon.c:156` copies the whole byte, `k_field.c:1010..1013` composes `lowNibble | highNibble << 4`).
* **`e2-p3eff-mode`** (13) and **`e2-heal-skill-switch`** (3): the review's row 63 asks for them at apply ("no rule yet"). `names: mode` with `recv: kindP3eff\.$` covers the `== 2 / 3` tests and both switches (so the `case 0` / `case 1` rows of the same two switches get `EVT_P3EFF_CREATE` / `MOVE_DIRECT`, 13 sites instead of the 5 listed).
* **`e2-physcond-condon`** (6): the COND_ON switch of `evtMainPlayKeyedNode` assigns `condition = 5 / 4 / 3 / 0 / 1 / 2`; H8 says the local holds a physical condition, so the assigns take the `PHYSICAL_CONDITION_*` names (the `-1` default stays).
* `fldminor-pair` (existing Python rule): the new majors made 156 sites visible; `k_fldrc.c`'s `(majorId == 0x10 && minorId == 4)` etc. stay numbers (major 16 is MEDIUM). `fldmajor-cmp` (existing) spelled the two `(4, 10)` pairs of `k_field.c`.
* `KWLN_PRIO_2D_DRAW_BEGIN_PLUS_11` is written `4207` (decimal, the style of `KWLN_PRIO_ETC_DRAW_PLUS_1`); the literal at the sites was `0x106f`.
* `FLD_MAJOR_NONE` is `(-1)` and the rule family value is `0xffffffff`: MATCH verified (`k_fldCamera.c`, `k_fldrc.c`).

## 3. Held / not applied

* **MEDIUM rows (owner decision pending), listed in `R5-APPLY-e2.tsv` group M and `r5erev-e2-rules-medium.txt` (13 rules, 197 sites on): not applied**: `KWLN_PRIO_UPDATE` 10, `HSND_CHANNEL_EVENT_ADX` 3, the floor-effect `DATAUX_*` slots, `FldRootState`, `FLDRC_FLAG_RENDER_*` /
  `FldrcModelType`, `MDL_RMD_CHUNK_DELTA_MORPH_ANIMATION`, `SCR_STACK_TYPE_*_VAR`, `YFollowerExplorePolicy`, `FLD_MAJOR_DARK_HOUR_*` / `FLD_MAJOR_16` / `FLD_MINOR_ANSWER_DORM_10`, `FLDFRAME_MOVER_FLAG_DEBUG_POINTS`, `EVT_FLAG_FIELD_EDIT_GO` (and the H5 site
  `mt_evtMain.c`'s `& 0xfffffeff`), `FLDFBN_NPC_FLAG_CUSTOM_LIGHT`, the `PC_*` charId switches of the field helpers, and the W5 comment of `HsndChannelIndex`.
* **Accept lines** (`r5erev-e2-accept-lines.txt`, 98 lines) and **W6** (`FldHitTable::bgmId` is an area-name index; rename / `FldAreaName` enum): owner decisions, not applied.
* W7 (`PC_ALT_EQUIPMENT_BASE` at the 7 sites of `y_misc.c`) belongs to batch e4's rule; the notes N5 (`EvtMovieSection.code` of `mt_misc.c`, tier B) and N6 (`FUN_0017e480` alias, R5-X) are not this batch's.
* Left as numbers on purpose: `mdlEffect.c`'s `mask = 0x20003` (a mask variable, not in the review's 17), `k_fldrc.c:1414` `models[j].flags & 1` (another struct), `RESRC_TYPE_06 / 08 / 11 / 14..21` (placeholders: `enum_sites` refuses them), the 54 `kwlnTaskCreateWithAutoPriority` priorities 10 / 0x83d, `kindBUp.mode == 0 / 1`.

## 4. Merge points (three merges, all resolved by union)

* `e0c6e805ce` (batch e3's `PHYSICAL_CONDITION_*` commit, before the rules that use it): no conflict.
* (`71fa044561` / `69df558ebd`, batch e4): `config/enum_rules.txt` (every batch appends its block after the closing comment: both blocks kept), `tests/test_enum_sites.py` `test_wave6_header_shapes` (the `kwlnprio` list gets both new values 4207 and 6336), `y_stparts.c` (both includes).
* (`0d37e0012c`, batch e3): include blocks of `_h_camp_comu.c`, `fclShop.c`, `y_stparts.c`, `y_timeLimit.c` (both sets of includes kept), `k_event.c` (e3's `NMUI_SOUND_CURSOR` and e2's `FLDSCR_ORDER_PARTY` on the two adjacent lines of the party order press), the readability baseline / docs (regenerated on the merged tree by `readability.py --update --write-docs`).

After the merges the inventory (`enum_sites.py` with every rule of the three batches) lists no site of any e2 rule, of `fldminor-pair`, `fldmajor-cmp` or `dungeoncell-pattern` (the leftovers it prints are older debt: `fldmajor-range` k_fldrc.c:2427 with one unnamed end, etc.).

## 5. Orpheus references (`git grep` in Orpheus `origin/main` `df67e2592`, excluding parked, decomp and third_party)

No hit for any renamed or deleted name: `RESRC_TYPE_07`, `EVT_PM2_SECTION_PATH_BLOCKS`, `FLD_MINOR_THEBEL_FINAL` / `ARQA_FINAL` / `_NORMAL`, `FldMinorIdThebel` / `FldMinorIdArqa`, `SCENEDRAW_RESRC_FLAG_*`, `FLDSHADOW_RESOURCE_FLAGS_*`,
`PHYSICAL_CONDITION_UNK1 / UNK2`, `FLDSCR_DIED_IN_TARTAROS` (the macro is now an enumerator), `K_FldFrame_CreateEplTask`.

## 6. Gates

All gates on epyc (`~/p3decomp/r5e2`, container `localhost/p3decomp-ci` with the libclang of `~/p3decomp/pylibs`), run on the final tree = `p3fes-complete` (`1bed0ab69e`) + this branch; the first full pass ( merged) gave the same results.

| gate | result |
| --- | --- |
| `tools/verify.py` vs `merged587.json` (my own run of the tree is identical to it: 0 differences; `merged588.json` / `merged589.json` are identical to `merged587.json` too) | **status-identical**: 14,049 rows, 0 differences in any field (status, normalized diff, object size, window); 10,247 MATCH, 3,800 NONMATCHING, 2 STUB, 0 compile errors; first-party 8,238 MATCH / 7 NONMATCHING of 8,245. The MATCH-sensitive spellings (`FLD_MAJOR_NONE` `(-1)` against the unsigned `0xffffffff`, `< FLD_MAJOR_ANSWER_BOSS_LAST + 1`, `& ~RESRC_FLAG_VISIBLE`, the enumerator OR `rwMATRIXINTERNALIDENTITY \| rwMATRIXTYPEORTHONORMAL`, `rwIM3D_VERTEXUV \| ...`) all compile to the same bytes: no site had to be reverted |
| `enum_sites.py --check --rows rows-e2.tsv --raw raw_e2m.json` (the 100 HIGH constants of `r5erev-e2.tsv` expanded to one row each, <worktree>; census of the merged tree) | 100 rows ok: every constant is in a header with the review's value, a rule selects its key, no literal left (before R10 the census found three: `k_support.c:341`, `k_event.c:1029`, `k_event.c:1985`). The review's own file cannot be fed to `--check` as is (its columns are `proposed` / `final`, free text) |
| `enum_sites.py --check` | rule file clean: 89 families, 117 rules (all three batches), 488 Python rules, 0 problems |
| `reloc_audit --gate`, `name_audit --gate`, `name_dupes --gate`, `return_audit --gate`, `defuse_check --gate` | all pass (name truth gate: nothing beyond the 9 on the debt list; return_audit 0 new; defuse 0 conflicts) |
| `ninja protos lint literals data reloc defuse protonames`, `proto_conflicts --gate --lint` | pass: `decomp_lint` 573 files 0 findings; proto_names gate ok (757 disagreements, all on the baseline) |
| `eol_check`, `link_report` | 0 files with a wrong line ending; link report unchanged: 258 candidate units, 258 eligible, 9,396 functions from C, 3,797 from retail's bytes |
| `plausibility_audit --gate` with `--callcast --unions --unions2 --puns --launder --pragmas --rwslots --argcast` | pass |
| `readability.py --gate`, then `--update --write-docs`, then `ninja readability` | no count above the baseline; the update lowered 2 totals on the merged tree: **`magic_key` 1,375 -> 1,320, `magic_site` 18,748 -> 17,838** (this batch alone on the tree: 1,431 -> 1,374 and 19,866 -> 18,948); `docs/readability.md` regenerated |
| `pytest tests` | 1,545 passed, 4 skipped, 12 subtests (libclang present); new tests: the pair-minor test, the `--check` minor-family test, the `kwlnprio` / `MdlRmdChunk` shape updates |
| `configure.py --force-split` + `ninja` | both checksums OK (loadable image `9203646d9aa4...`, `SLUS_216.21` `3929cd7c02be...`) |

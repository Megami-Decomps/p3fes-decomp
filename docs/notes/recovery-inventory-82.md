# Recovery inventory 82: r5-e4: engine group, tier A magic numbers (apply batch; first of the R5 phase 2 batches)

on `p3fes-complete` (`e88769c185`; the batch started on `b4e70706a3`, the commit before it, and merged the gate's progress snapshot). Input: the REVIEWED list
`R5-APPLY-e4.tsv` (+ rules / headers / `h_cdvdFiles.h` / subscript-test patch; the reviewer's `r5erev-e4`). HIGH rows only; the MEDIUM row and the accept-line are held (section 3).
This batch lands first and owns the shared constants the other R5 batches reuse: `CampResourceSlot` (all its Get / Set accessor and `gCampResources[N]` sites too), `KWLN_PRIO_ETC_DRAW_PLUS_1`,
`PcAltEquipmentId`, and the one `McMessageAnswer`.

## 1. What was applied (one commit per group)

| group | commit | what | sites |
| --- | --- | --- | --- |
| T0 | `cc3f995bdf` | `tools/enum_sites.py` `find_cmp`: a member name read through one subscript (`work->effectIds[i] == 9`); new test `test_a_subscripted_member_is_a_site_of_its_member_name` | tool, 12 sites reachable |
| H1 | `963ea1d4f1` | `include/h_cdvdFiles.h` (new, CRLF, no includes): `HsndBankFile` 3, `CampResourceSlot` 14, `CampStatusPakFile` 8, `CampPagePakFile` 3, `PsStatusPakFile` 4, `MaestroSceneFile` 2, `YStratumDatFile` 3, `YLmapDatFile` 1 = 38 constants | - |
| H2 | `5b8a9d895c` | `include/pcId.h`: `PcAltEquipmentId` (`PC_ALT_EQUIPMENT_BASE = 0x100` and the nine sets 0x102 .. 0x10a) | - |
| H3 | `606f675c80` | `include/Kernel/Kwln/kwlnTask.h`: `KWLN_PRIO_ETC_DRAW_PLUS_1 6336` (a `_PLUS_n` name states arithmetic only, said in the block preface); `tests/test_enum_sites.py::test_wave6_header_shapes` lists 6336 | - |
| H4 | `2e1160641e` | `include/mc.h`: `McMessageAnswer { MC_ANSWER_YES = 1, MC_ANSWER_NO = 2 }` (the one enum for e3 and e4; `src/mc.c` has none) | - |
| R1 | `a735ddbb5f` | `config/enum_rules.txt`: 10 families, 14 rules (the optional tier-B `engine-equipmentplain-call` is not added) | - |
| S1 | `77cf926396` | `HSND_BANK_FILE_HD / BD / SQ` (`btlSoundUpdateSkillSEPacket`, `mdlCueOwnerPoll`) | 6 |
| S2 | `0d1a831d50` | `CAMP_RES_*` for the camp_all.pak / camp_all2.pak loader (`h_perefect2UpdateCampSprSetupFileTask`) | 14 |
| S3 + N2 | `46f3ad75d4` | `CAMP_STATUS_PAK_*` (`h_campUpdateSpriteSetupTask`); the stale "camp_all.pak" comments (`h_camp.c:474`, `h_camp.h:30`) now say camp_status.pak and name the slot enums | 8 + 2 comments |
| S4 | `545ad12beb` | `CAMP_PAGE_PAK_SHEET / PANEL / HELP` (the item, persona and skill page tasks) | 9 |
| S5 | `ee971ed0d7` | `PSS_PAK_MAIN03 / MAIN05 / STATUS02 / ALL_STATUS` (`psStatusSpriteInit`); `fclFacility.c` includes `h_cdvdFiles.h` after `h_cdvd.h` | 4 |
| S6 | `58ecf3c467` | `MAESTRO_SCENE_FILE_EPL_1 / EPL_2` (`h_cutin.c`) | 2 |
| S7 | `ad48c47e7f` | `YSTRATUM_DAT_TERMINAL / FONT / BLOCK` (`y_stparts.c`) | 3 |
| S8 | `a1d35a3847` | `YLMAP_DAT_MAP_SPRITE` (`y_lmap.c`) | 1 |
| S9 | `4a1f15d923` | `PC_ALT_EQUIPMENT_YUKARI .. KOROMARU` for `datSetEquipmentId:0` (`kwln.c`, 2 functions x 9) | 18 |
| S10 | `48844f2751` | `PC_SHINJIRO_OR_METIS` for `work->effectIds[i] == 9` (`h_perefect2.c`; needs T0) | 12 |
| S11 | `842d3aa55c` | `KWLN_PRIO_ETC_DRAW` (`h_permixefc.c` 3) / `KWLN_PRIO_ETC_DRAW_PLUS_1` (`h_perefect2.c` 6) for the cut-in player's task priority | 9 |
| S12 | `37a549c83a` | `MC_ANSWER_YES / MC_ANSWER_NO` in the three `switch (mcPollMessageAnswer(...))` of `mc.c` | 6 |
| S13 | `0d46d5d739` | `CAMP_RES_MAIN03 / MAIN05 / STATUS02` for `h_perefect2GetCampResource:0` AND `h_perefect2SetCampResource:0` (`fclMisc.c` Set 3 + Get 3, `brp_param.c` Get 6; the two cross-batch keys of E1 / E3) | 12 |
| S14 | `c31dfeeb65` | `CAMP_RES_*` for the literal `gCampResources[N]` subscripts of `src/Camp` (status 139, system 57, h_camp 29, comu 21, persona 5, fr_status 2) and the 3 comments that name a slot (`gCampResources[8]` / `[10]` / `[13]`) | 253 + 3 comments |
| N1 | `b15e6d55a6` | field `MaestroPerEffectWork.effectIds` -> `memberCharIds` (`rename_fields.py`, source `reviewed`; 53 occurrences in `h_perefect2.c`; the ids are the party members' charIds / PcIds that `btlVoiceCreatePerEfect2Packet` gets from `btlAction.c`'s `partyIds[i] = unit->charId`, not effect ids) | 1 field |
| N3 | `c58a14e6e7` | the file-local `CAMP_ATLAS_STATUS_FOOTER` / `CAMP_ATLAS_SOCIAL_STATS` / `CAMP_EQUIPMENT_HINT_ATLAS` are defined as `CAMP_RES_MAIN05` / `CAMP_RES_STATUS01` / `CAMP_RES_HELP07` (one slot, one retail name; the usage names stay) | 3 enumerators |
| baseline | `dca4be6f3d` | `config/readability_baseline.json` + `docs/readability.md` (`--update --write-docs` on the merge) | magic_key 1,437 -> 1,431, magic_site 19,949 -> 19,866 |

Totals: 92 literals of the call / cmp / switch rules (S1 to S12, incl. the 0 / 1 values the census does not list) + 12 accessor sites (S13) + 253 index sites (S14) = 357 rewritten by `enum_sites.py --apply` (the rules replace by value:
no MATCH-sensitive spelling, every replacement is an int constant; `u32 == enum` and `case ENUM:` compare the same ints). The census fell by 6 keys / 83 sites (the review counted 71 HIGH census sites + the 12 accessor sites of the two cross-batch keys = 83);
`A:hsfdAsyncRequest:11` (66 sites, numeric) is the only engine key left (held, section 3).

Include fix-ups the tool cannot place (done by hand, as the review said): `#include "h_cdvdFiles.h"` only in `h_camp.c` (tool placed it) and `fclFacility.c` (after `h_cdvd.h`); the lines `--apply` added to the unity parts
(`fclMisc.c`, `Camp/_h_camp_{comu,status,system,persona,fr_status}.c`) were removed: those parts compile only through their parent. `btlSupport.c`, `mdlFile.c`, `h_perefect2.c`, `brp_param.c`, `y_lmap.c`, `y_stparts.c`, `h_cutin.c` got
their include from the tool.

## 2. Differences from the review

* **`PSS_PAK_EXTRA_SHEET` is not in the header.** The reviewed header has it as the MEDIUM enumerator of `PsStatusPakFile` (value 4, 3 sites in `fclMisc.c:1020 / 1025 / 1031`). The round's rule is that MEDIUM rows are held for the owner's ruling,
  so the enumerator is left out (the `PsStatusPakFile` comment says entry 4 is a different retail sheet per facility and unnamed, and that the provisional name was proposed and held) and the three `4`s stay literals. If the owner accepts MEDIUM enumerators:
  add `PSS_PAK_EXTRA_SHEET = 4, /* Provisional name: ... */` (the tag text is in `R5-APPLY-e4-h_cdvdFiles.h` / `R5-APPLY-e4.tsv` M1) and run `enum_sites.py --apply pssstatuspakfile-call`; if ruled out, nothing to do.
  `enum_sites.py --check --rows r5e-e4.tsv`: 54 rows, **52 ok, 1 no-constant (that row), 1 skipped (numeric)**; the family rules are otherwise complete (`--check` without rows: ok).
* `h_cdvdFiles.h`: 38 constants (the review's 39 minus the held one). All other header texts are the reviewed ones (HsndBankFile paragraph, `PcAltEquipmentId` with the item-count accessors, `KWLN_PRIO_ETC_DRAW_PLUS_1` comment, `McMessageAnswer` in `mc.h`).
* N1: the `memberCharIds` declaration also gets a short comment (the field name was the only documentation).
* The rename plan used `"source": "reviewed"` (`rename_fields.py` accepts `inferred` / `reviewed` / `provisional`; the review's `real-name` label is not a tool value).

## 3. Held / not applied (owner decision or another batch)

* **M1** `PSS_PAK_EXTRA_SHEET = 4`: MEDIUM, held (above); 3 sites.
* **A1** `config/magic_accepted.txt` line for `A:hsfdAsyncRequest:11` (66 sites, the `__LINE__` argument): owner's allowlist decision.
* **B1** the optional tier-B rule `engine-equipmentplain-call` (12 sites, `datCreateEquipmentPlain:0`, existing `itemIds.h` constants): not added to `config/enum_rules.txt`.
* **B2** `CAMP_RES_COUNT = 14` (the table size, `gCampResources[14]` and the `i < 14` loops): not defined; stays numeric.
* **N4** the expression sites `pcId + 0x100` (`y_misc.c` 336 / 364 / 366 / 398 / 434 / 436 / 469, `_h_camp_fr_status.c:2148`) belong to the e2 / field / uicalpers batches; they must spell `PC_ALT_EQUIPMENT_BASE + pcId` (e2's rows say `PC_ALT_EQUIP_BASE`: wrong, the header has `PC_ALT_EQUIPMENT_BASE`).
* **N5** e3's `McAnswer` rows: use `McMessageAnswer` from `mc.h` (its family `mcanswer` = `enum: include/mc.h McMessageAnswer`); `datCalendar.c` is not touched here.
* The 7 `KWLN_PRIO_ETC_DRAW_PLUS_1` sites of e2 (`mt_evtCustomEvent.c`) / e3 (`datCalendar.c`) and the `h_mix_word*_draw` tasks of `h_permixefc.c` (key `A:kwlnTaskCreate:2`, tier B) reuse the macro: other batches.

## 4. Gates (epyc `~/p3decomp/r5e4`, container `localhost/p3decomp-ci`, 12/11; a copy of the r5ua checkout so the build cache was warm)

Run on the tree before the merge (the merge only changes `progress/metrics.json`), `build/e4_batch.log`; the post-merge steps are listed after the table.

| gate | result |
| --- | --- |
| full `tools/verify.py` (14,049 rows; 8,245 first-party functions) vs `build/base584.json` (= `merged584.json`; the r5-uapply full verify at gates 586 / 587 equals it) | MATCH 8,238 / NONMATCHING 7 (first-party), `cmp_r4.py`: **0 differences in any field**, 0 status differences, 0 COMPILE_ERROR |
| quick check before the full run: `verify.py` of the 12 touched units (btlSupport, h_camp, fclFacility, mdlFile, kwln, brp_param, y_lmap, y_stparts, h_cutin, h_perefect2, h_permixefc, mc) vs the baseline | 0 differences each |
| `reloc_audit --gate`, `name_audit --gate` (registry / ledger / tags; truth gate: no finding beyond the baseline, 9 on the debt list), `name_dupes --gate`, `return_audit --gate`, `defuse_check --gate` | rc 0 each |
| `ninja protos lint literals data reloc defuse protonames`, `proto_conflicts --gate --lint` (`proto_names gate: ok`) | rc 0 |
| `eol_check`, `plausibility_audit --gate` (all flags incl. `--argcast`; union / union2 / pragma scope gates) | 0 findings, rc 0 |
| `readability.py --gate`, `ninja readability` | rc 0; then `--update --write-docs` on the merged tree: `magic_key` 1,437 -> 1,431, `magic_site` 19,949 -> 19,866 (the other totals did not move); gate rc 0 again |
| `pytest -q tests` | 1,543 passed, 4 skipped, 12 subtests (1,542 + the new test) |
| `configure.py --force-split` + `ninja` | `loadable image sha1 9203646d9a...  OK`, `SLUS_216.21 sha1 3929cd7c02...  OK`; `link_report` 258 / 258 eligible, 0 not linked, 9,396 functions from C (unchanged) |
| `enum_sites.py --check` | ok (10 families, 14 rules, 0 problems, 0 warnings); `--check --rows r5e-e4.tsv`: 52 ok / 1 no-constant (the held MEDIUM) / 1 numeric skipped |

After the merge (`4bcc745903`) and the baseline commit: `progress.py --check-dir progress --readme README.md` ok (99.79%, 8,238 of 8,245), `ninja readability` rc 0, `tests/test_readability.py tests/test_enum_sites.py tests/test_magic_dossier.py` 145 passed,
`name_audit --gate` ok. (the baseline report was not in any tree this contributor could read: the reference is `merged584.json` / the r5-uapply verify, which are status-identical to.)

## 5. Orpheus references (`git grep` in Orpheus `origin/main` `879997018`, excluding parked / p4 / third_party)

The only name this batch removes is the field `effectIds` (`MaestroPerEffectWork`): no hit in Orpheus. `memberCharIds`, `MaestroPerEffectWork`, `h_perefect2GetCampResource`, `h_cdvdFiles` have no hit either; `gCampResources` appears only as the comment of
`config/port_symbols_manual.txt:35` (`sCampSpriteResources`, a data symbol: unchanged) and in prose docs (`docs/p3/M3-REPORT.md`, `UPSTREAM.md`). The enumerators are new names.

## 6. Merge notes

* Shared headers other R5 batches also edit: `include/Kernel/Kwln/kwlnTask.h` (e2: `KWLN_PRIO_UPDATE`, `KWLN_PRIO_2D_DRAW`), `include/pcId.h` (e2), `include/mc.h` (e3), `tools/enum_sites.py` and `tests/test_enum_sites.py` (this batch's patch + test),
  `config/enum_rules.txt` (every batch appends at the tail: a later batch merging this branch resolves a tail conflict by keeping both blocks), `config/readability_baseline.json` / `docs/readability.md` (re-run `readability.py --update --write-docs` after the merge).
* `src/Camp/*`, `fclMisc.c`, `brp_param.c`, `y_misc.c` are files of other batches' domains: this batch touched only the CampResourceSlot sites there (by the batch's ownership of that family); `enum_sites.py --apply RULE --files ...` on a later batch finds nothing left for these rules.
* The `CAMP_RES_*` names in `src/Camp` make the later `gCampResources` work (B2 `CAMP_RES_COUNT`) a pure naming step.

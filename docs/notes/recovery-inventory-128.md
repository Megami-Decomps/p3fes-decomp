# Recovery inventory 128: Train 608 integration

Green 607 `634a5dcf2a` (`p3fes-complete`), then five merges (merge commits, no squash), in this order; the batch tips are the second parents.
No new name, value, approval or exemption was introduced by the integration beyond the two reviewed rows listed under "Rows no batch applied".

| Step | Input | Merge / commit | Conflicting files |
| --- | --- | --- | ---: |
| 1 | a work branch `fa52e15d60` | `4e6f82a6` | 0 |
| 2 | a work branch `20d6eaa77c` | `6918653a` | 7 |
| 3 | a work branch `1b57138973` | `984cd817` | 18 |
| 4 | a work branch `3d7fbce8f6` | `a8caaaa7` | 20 |
| 5 | a work branch `847c743f3d` | `b3c20679` | 22 |
| 6 | integration fixups (registry rows two batches left behind; two prose spellings) | `11d517bd` | |
| 7 | the two reviewed rows no batch applied | `3c1d2f00` | |
| 8 | member-qualified prose and two rule members that other batches renamed | `1d789930` | |
| 9 | regenerated files (once, from the merged tree) | `56f02071` | |

All five batches share base 607. Work was done in one epyc scratch checkout (`~/p3decomp/integ608`, tools in `~/p3decomp/integ608-tools/`, review sheets in `~/p3decomp/integ608-names/`).

## Method

* Registry-style files (one independent row per line): `config/name_sources.txt` (key = address), `name_reviewed.txt` (ledger), `field_sources.txt`, `enum_sources.txt`, `symbols_recovered.txt`, `argcast_allowlist.txt`, `proto_conflicts_baseline.txt`: a **line-multiset three-way merge** (merge base from the index, ours' order, theirs-only rows anchored after the preceding kept row; a row both sides added or removed counts once). A row that BOTH sides rewrote (same key, different text) is first merged word-by-word; a real conflict is reported and decided by hand (below). Then a duplicate-key check (a key with more rows than any input) caught every case where two batches rewrote one entity differently.
* Source, header, `.md.in` and rule conflicts (diff3 hunks): a **token-level three-way merge of each hunk** (identifier / space / punctuation tokens): both batches' renames of different tokens of one line survive (`H_Snd_PlaySeCue(HSND_BANK_SPU_BSE ...)` + `swingEffectTriggered`; `fclShopSubtitleNodeRequestTransition` next to `H_Snd_PlaySeCue`; ...). Two different edits of the SAME token stay a conflict and were decided by hand (below). Every resolved hunk was read in the diff against `ours`.
* Generated files (`docs/data-tables*.md`, `docs/data/binding-summary.tsv`, `docs/data/script-commands.tsv`, `docs/provisional-enums.md`, readability baseline/identities/docs) were taken from our side in the merges and regenerated once at the end (commit `56f02071`).
* A check of **stale spellings**: for every batch, the identifiers that exist in the 607 tree but not in the batch tip at all ("eliminated"), intersected with the merged tree (outside `docs/batch-notes`); and, for every reviewed member rename, `Struct.old` / `Struct::old` / `Struct->old` spellings in prose, rules and tools.

## Conflicts and how each was resolved

### Source and header conflicts

| File | Conflict | Resolution |
| --- | --- | --- |
| `src/Graphics/Model/mdlFile.c` (engine) | `// Provisional name: 'OnLoop' ...` comment: field respelled `AfPackNoop` inside it, engine deleted it (promoted `mdlAttachmentOnLoopHook`) | engine's deletion (the field edit was inside the removed tag); field's `AfPackOnAttachmentLoopNoop` spelling kept at the extern and the call |
| `src/Kosaka/Field/k_event.c` (engine) | field `swingEffectStarted` -> `swingEffectTriggered`; engine `sdkSndStartStream(HSND_BANK_BATTLE_SE` -> `H_Snd_PlaySeCue(HSND_BANK_SPU_BSE` on adjacent lines | both: `H_Snd_PlaySeCue(HSND_BANK_SPU_BSE, 9, 2, HSND_BSE_AEGIS_SWING_EFFECT); work->swingEffectTriggered = 1;` |
| `src/Yajima/y_stparts.c` (engine) | field `choiceMade` -> `fadeOutStarted`; engine `sdkSndStartStream` -> `H_Snd_PlaySeCue` | both |
| `include/g_flags.h`, `src/Kosaka/Field/k_unit.c` (ui) | **the same rename done twice**: `FLG_REAPER_SPAWNED` -> `FLG_REAPER_TIMED_SPAWN_ATTEMPTED` (s14-hirev A24-25, owner ui for the constant, field for its users) with different prose | field's version (it also rewrote the comment to the "attempted; the spawn can fail" meaning and renamed `FldReaperWork.spawned` -> `spawnAttempts`); one definition, one rename |
| `src/Camp/_h_camp_comu.c`, `_h_camp_fr_status.c`, `src/Event/Fcl/fclShop.c`, `src/Kosaka/Field/k_field.c`, `src/Main/Social/sfl_result.c` (ui) | engine's `sdkSndStartStream` -> `H_Snd_PlaySeCue` / `H_SndFieldTeardownNoop` -> `H_SndFieldTeardownReturnFalse` on the same lines as ui's member / function renames | token merge (both) |
| `include/Main/Battle/Data/datCalc.h`, `src/Main/Battle/Data/datCalc.c`, `src/Main/Social/pb_main.c`, `src/Main/Battle/Cmd/bcm_main.c`, `bp_root.c`, `br_root.c`, `src/Main/Social/sfl_result.c`, `include/Script/scrCommonCommand.h` (battle) | the consumable family split across batches: battle `DatCalcSkillCard` -> `DatCalcConsumable`, `gDatSkillCardTable` -> `gDatConsumableTable`, `datCalcGetSkillCardSkillId` -> `datCalcGetConsumableSkillId`; ui `datGetSkillCardRecord` -> `datGetConsumableRecord`, `pbUse*`, `FLG_BATTLE_TUTORIAL_*`, `BiSlot` members, `SflResultEntryPayload` members | token merge; the family is consistent in the merged tree (`(DatCalcConsumable*)datGetConsumableRecord(...)`, `gDatConsumableTable`, `FLG_BATTLE_TUTORIAL_ORGIA_SEEN` with `BCM_TUTORIAL_ORGIA`, `bcmStartOrgiaTutorial`, `suitCard`/`personaCard`/`suit`/`rank`) |
| `include/Script/scrCommonCommand.h` (battle) | seven hunks: ui promoted six `BTLSCR_CMD_*` constants (tag dropped, two renamed: `SET_KNOCKDOWN_ENABLED`, `SET_STUMBLE_ENABLED`, `QUEUE_CHARIOT_JUSTICE_SEPARATION`); battle only respelled the wrapper function in the provisional tag text | ui (tag gone); the three battle-only registry rows of the old constant names were dropped (below) |
| `include/Main/g_data.h` (fixspecs) | ui: name-only `altEquipmentTail[0x140]` (+0x1d0); fixspecs item 9: `altEquipments[20]` replaces `altEquipments[4]` + `unused1d0[0x140]` | fixspecs' layout (project policy); `altEquipmentTail` no longer exists (hirev A47 shows as a deviation below); `sizeof(DatPc)` and its compile-time checks are fixspecs'; the readability baseline was regenerated |
| `include/itfMesManager.h` (fixspecs) | ui `itfMesCreateChoiceFrameType3` -> `itfMesCreateCenteredChoiceFrame`; fixspecs removed the `itfMesMngDestroyHandle` declaration (now in the new `itfMesHandle.h`) | both |
| `src/Battle/btlEfficacy.c` (fixspecs) | ui `fclMiscPruneRequests` -> `fclMiscPruneAssistLists`; fixspecs removed the `fclMiscSetDoneFlag` extern (now `Event/Fcl/fclMisc.h`) | both |
| `src/Main/g_data.c`, `src/comuData.c` (fixspecs), `src/h_sfdply.c` | the batch that promoted the name removed the tag, fixspecs also removed or reworded the extern | fixspecs' form (same identifier on both sides) |
| `include/Battle/btlVoice.h`, `Graphics/Model/mdlManager.h`, `include/nmCmdList.h`, `src/Camp/_h_camp_system.c`, `src/Event/mt_evtMessage.c` (fixspecs) | adjacent renames | token merge (`FUN_0016dba0(work->eventNo)` -> `datGetSocialLinkLevel(work->socialLinkId)`: fixspecs' function, ui's member) |

### Registry and configuration

* `config/name_sources.txt` (10,287 lines), `name_reviewed.txt` (5,362), `enum_sources.txt` (538), `field_sources.txt` (15 rows after the later promotions), `symbols_recovered.txt`, `argcast_allowlist.txt`, `proto_conflicts_baseline.txt`: multiset merges as above. One row of `name_sources.txt` was rewritten word-by-word by two batches (`evtMainPlayInstantChild`: engine `sdkSndStartStream` -> `H_Snd_PlaySeCue`, ui `mtMiscPlayCue` rename).
* Same entity, two different rows (decided by hand; the loser is dropped from the registry, **never from the ledger**):
  * ui promoted / renamed, battle only respelled prose: `datGetConsumableRecord` (`00170e90`, ui's row), the six `BTLSCR_CMD_*` enum rows (`FIND_LOWEST_HP_PC_IN_RANGE_UNIT_ID`, `FIND_SELECTED_OR_RANDOM_EC_UNIT_ID`, `GET_AFFINITY_ID`, `GET_SKILL_ELEMENT`, `GET_UNIT_ID_BY_SIDE`, `IS_PLAYING_ACTION_UNIT`: ui's `inferred` rows) and the three old-name rows `BTLSCR_CMD_QUEUE_BOSS_1A4_CHAR115_SCENE`, `SET_UNIT_FLAG10/20` (dropped: `provisional.py check` flagged them);
  * the other batch promoted, this one respelled prose: `datPersonaCollectInnateSkills` (`00176fb0`) and `btlSoundUpdateUnitCuePacket` (`002dd7d0`): battle's `inferred` rows; `gDatSkillCardTable` -> `gDatConsumableTable` (`007cdfcc`, battle's row); the stale `DatCalcSkillCard.tierFlags` field row (battle promoted it and renamed the struct) dropped;
  * the **same row applied by a domain batch and by fixspecs**: `comuDataGetLinkPairEntry` (`003c4040`; fixspecs' evidence kept: ui only respelled the old name), `btlVoiceSelectOrgiaOverheat` (`002e22a0`), `Y_Misc_ScrCmd_GET_OPENED_BOX_KIND` (`00424f10`), `gSharedItemCountsByIdBase` (`00831ce0`), `sHsfdAsyncInitialized` (`007cdf24`), `gComuUwakiPairTextBase` (`006a38e8`): the domain batch's row (the reviewer's evidence) kept, fixspecs' row dropped. Eight `enum_sources.txt` rows the same way (`BTLVOICE_SELECT_BAD_OVERHEAT`, `MDL_SHADOW_FLAG_OVERRIDE_MATERIAL_ALPHA`, `_PRIMARY_LIGHT`, `_STRAIGHT_DOWN`, `_SKIP_FADE_IN_SETUP`, `PERSONA_FLAG_HEART_ITEM_GIFT`, `SKILL_CAMP_SORT_PRIORITY_FIRST`, `_END`): the batch's row kept, the `(s13fixspecs)` row dropped. The ledger keeps both `right high` rows of these names (`s13fixspecs` and the domain batch): history, `name_audit` accepts it.
  * `mdlAttachmentOnLoop` (`0031e210`): field's prose edit of the old provisional row dropped; engine's promoted row kept, its `AfPackNoop` spelling changed to `AfPackOnAttachmentLoopNoop`.
* `config/enum_rules.txt`: battle's hunk was token-merged (`values: BTLENEMY_FLAG_...`, the `func:` lists respelled for both batches). `config/retail_view_allowlist.txt`: token-merged rows. `config/data_tables/*.md.in`: token-merged (handler/anchor names of both batches).
* Generated pages from our side, regenerated at the end: five `docs/data-tables*.md` pages (1,288 rows, 5 updated), `docs/data/binding-summary.tsv` (with `--iso`), `docs/data/script-commands.tsv`, `docs/provisional-enums.md` (1 provisional constant left), `docs/readability.md`, `config/readability_baseline.json` / `readability_identities.txt` (`--update --write-docs --enum-base 634a5dcf2a`: five totals fell, none rose).

### Stale spellings found by the pass (and fixed in commits `11d517bd`, `1d789930`)

* `config/name_sources.txt`: `mdlCueOwnerStartStream` in `btlSoundCreateUnitCuePacket`'s row -> `mdlCueOwnerPlayBankCue`; `AfPackNoop` in `mdlAttachmentOnLoopHook`'s row; `BcmWork.commandMessageIndex` (two rows) -> `wheelIndex`.
* `src/Yajima/y_misc.c:7197`: `(UNIT_BADSTATUS_DIZZY)` in a comment field wrote before battle renamed the constant -> `UNIT_BADSTATUS_PANIC`.
* `src/Main/Battle/Cmd/bcm_main.c` comment `commandMessageIndex`; `include/Battle/btlSkillData.h` `BtlSkillData::targetRange`; `include/Main/Social/sfl_suit.h` `SflResultBlankData.majorId` / `header.data.blank.majorId`; `config/enum_rules.txt` evidence `BtlSkillData.targetRange`.
* Two rule definitions keyed on a member name that a batch renamed: `tools/enum_sites.py` rule `bcm-wheel-*` (`names=["commandMessageIndex"]` -> `["wheelIndex"]`) and `a7uie-e214-MdlCueRowFlag` in `config/enum_rules.txt` (`member: flags` -> `packedSeCue`, `MdlCueRow.flags` -> engine's `packedSeCue`). `enum_sites.py --check` is clean with both.
* Left as prose (not name rows): `docs/matching-levers.md:1595` still says `EvtMessageWork.eventNo` (a lesson text), `docs/naming.md:160` lists `AfPackNoop` as a historical example, and the registry evidence of old rows keeps the words of the reviewers.

## Coverage check (every reviewed row applied exactly once)

`tools` (not committed; `~/p3decomp/integ608-tools/coverage.py`): functions/data: the registry name at the address equals the final name (after any s14-hirev rename of that final name), the class is `provisional` only for ACCEPT-MEDIUM, no `// Provisional name:` tag otherwise; fields: the struct (and its twin copies) has the final member, no old member, a registry line only for MEDIUM; constants: final declared, old gone, registry class by verdict, no tag; s14-hirev members: final present, old gone (by address, by owner struct, or by declaration). Replayed on every batch tip and on the merged tree.

| Sheet | Rows | OK | Deviation | Not a name row / overridden |
| --- | ---: | ---: | ---: | ---: |
| `s13-provrev` (844 functions/data, 166 fields) | 1,010 | 1,010 | 0 | 0 |
| `s13-provrev-addendum` | 6 | 6 | 0 | 0 |
| `s13-enumrev` (pass 1) | 536 | 415 | 3 | 118 (115 ACCEPT-MEDIUM + 3 EDIT overridden by pass 2) |
| `s13-enumrev-pass2` | 118 | 117 | 1 | 0 |
| `s14-hirev` (124 groups: 102 ACCEPT-HIGH = 336 members, 13 EDIT = 26 members, 5 REJECT, 4 COMMENT-ONLY = 7 members; REJECT counted once per group) | 374 | 361 | 1 | 12 (7 COMMENT-ONLY members, 5 REJECT groups) |

Who applied the rows (each row replayed at that batch's own tip; `s13-provrev`): ui 389, battle 287, engine 202, field 91, satisfied at every tip (the 21 ACCEPT-MEDIUM rows that stay provisional under an unchanged name) 21, domain batch + fixspecs 5 (`007cdf24`, `006a38e8`, `00831ce0`, `002e22a0`, `00424f10`), **complete only in the merge 15**: thirteen rows where the batch's own tip still had the name inside a `// Provisional name:` tag of ANOTHER batch (twelve are `btlAICommandScript*` / `btlScrCmd*` wrappers and `fmGslContDrawQuadSidesNoop`, whose names are spelled in ui's `BTLSCR_CMD_*` constant tags and `itfPanel.c` tags that ui promoted or kept, and `AfPackOnAttachmentLoopNoop`, spelled in engine's `mdlAttachmentOnLoop` tag), and the **two rows below**. Addendum: ui 3, engine 2, battle 1. `s13-enumrev`: ui 164, battle 122, engine 89, field 34, engine + fixspecs 4, battle + fixspecs 1, all batches 1 (`MDL_TRACK_SELECT_OUTPUT_MODE_3`, MEDIUM, stays provisional), merge only 3 (the deviations). Pass 2: ui 54, battle 25, field 25, engine 10, ui + fixspecs 2, battle + fixspecs 1. `s14-hirev`: ui 207, engine 70, battle 62, field 12, ui + field 1 (`A24-25`), fixspecs 1. 36 rows are OK at more than one batch tip: the MEDIUM rows (unchanged at every tip) and the fixspecs overlaps listed under Registry.

### Rows no batch applied (applied here, commit `3c1d2f00`)

* `NmManager.fadeFrame` (s13-provrev ACCEPT-HIGH, name unchanged): `provisional.py promote-field NmManager fadeFrame` (registry line and the tag in `nmSequence.h` gone), batch `integ608`.
* `HSfdAsyncEntry.waitFrames` -> `workerWaitFrames` (ACCEPT-HIGH): promoted under the old name, then `tools/rename_fields.py` (struct-scoped; 6 occurrences in 4 files: `h_sfdply.c` and the three files that mirror the struct, `h_perefect2.c`, `h_sndcom.c`, `uttmx.c`). The rename tool reported `name_audit` rc 0.
* Everything the parent listed as "left to its owner" (`CampPersonaDispCtlWork.slideX`, `CampEquipmentPanelWork.equipmentList`, `CampPanelTransitionWork.page`, `GsTransition.fade`, `McSaveSlot.secondName`, `EdResTailWork.frame`, `McPosePayload.headFadeFrames/tailFadeFrames`, the `h_camp.c` functions) is applied: by ui (the Camp/OpEd/mc rows) and by battle (gc_pose); the 155 mixed-group members s14-ui left to their owners are all applied by those owners (the coverage replay finds every s14-hirev member; for example the consumable family, `BiSlot`, `BpRootEffectDesc` and the `bcmStartBasicTutorial` family by battle, `FldReaperWork.spawned` by field).

### Deliberate deviations from a reviewer's final spelling

* `BTL_ENEMY_FLAG_ALWAYS_HIT`, `_FREE_SP_COST`, `_NO_CRITICAL` (pass 1) and `BTL_ENEMY_FLAG_STORY_BOSS` -> `BTL_ENEMY_FLAG_BOSS_CAMERA` (pass 2): s14-battle moved the seven `BTL_ENEMY_FLAG_*` masks into the existing `BtlEnemyFlag` enum, spelled `BTLENEMY_FLAG_*` (values unchanged), because of the enum hazard in `s13-enumrev-report.md`; the suffixes are the reviewer's. `BTL_ENEMY_FLAG_WEAK_ATTACK` is the one macro of that family left (med-ui, train 601).
* hirev A47 `DatPc.unused1d0` -> `altEquipmentTail` (name-only, s14-ui): superseded by s14-fixspecs item 9 (`altEquipments[20]`, the `+0x1d0` field is gone).
* Comment-only hirev groups (A10, A27, B35-38, B72) and the "limits the reviewer asks for" comments were applied by the batches as comment edits; they are not machine-checkable here, but the batch-line check below proves each batch's comment lines are in the merged tree.

## Batch-line check

For each batch: every non-blank line the batch added against 607 (all files except generated docs and batch notes) must appear verbatim in the merged tree, per file, as a multiset.

| Batch | Added lines | Not verbatim |
| --- | ---: | ---: |
| s14-field | 658 | 4 |
| s14-battle | 2,189 | 31 |
| s14-engine | 2,106 | 5 |
| s14-ui | 4,013 | 21 |
| s14-fixspecs | 263 | 14 |

Every one of the 75 is accounted for: lines where the other batch renamed a token of the same line (`datGetSkillCardRecord`/`datGetConsumableRecord`, the `DatCalcConsumable*` casts, `FUN_0016dba0(work->socialLinkId)`, bcm_main/k_unit/g_flags prose), registry rows the other batch's row replaced (the lists above), the six wrapper-function tag lines in `scrCommonCommand.h` that ui promoted, `altEquipmentTail`, the generated `binding-summary.tsv` digests, and `config/data_tables/data-tables-data.md.in` rows respelled by the other batch.

## Gates on the merged tree

Epyc, `p3decomp-ci` container, four CPUs; 12 Dec 2026 22:28 to 22:54 UTC (`build/batch.sh`), on tip `56f02071` (the notes commit that follows is the only later one). One earlier attempt of the same script was stopped after two minutes and restarted from scratch: I ran a `git checkout 634a5dcf2a` in the gated checkout by mistake while it was running (restored at once, branch and files verified at the tip); nothing from that attempt is used.

* Full `verify.py` rc 0 against `merged607.json` (SHA-256 `963e85f51d7722d0c638058eb04280bb41c80f3d567ec4e5f70581acd5743aa1`, the copy from this PC): 14,049 rows on both sides, identical sets; **0 rows differ** in status, normalized diff, object size, window, first differences or compiler (my comparator) and `report_cmp.py` prints `differences: 0`; 10,247 MATCH / 3,800 NONMATCHING / 2 STUB, first party 8,238 MATCH / 7 NONMATCHING, 0 COMPILE_ERROR. 387 names differ (the renames).
* `reloc_audit --gate`: 0 wrong call targets. Full `ninja`: `SLUS_216.21 sha1 3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb OK`, loadable image `9203646d9aa48ff24eb4ba4b328b02df468a9483 OK`; `link_report` shows only the three known external-symbol notes; `progress.py --check-dir progress --readme README.md`: consistent (99.79 %, 8,238 of 8,245; whole executable 74.80 %).
* `provisional.py check`: 10 functions/data, 13 fields, 1 constant, 0 problems; `enums --check` up to date; `enum_sites.py --check`: 954 families, 1,182 rules, 488 Python rules, 0 problems, 0 warnings.
* `readability.py --gate -j4`: no count above the baseline. `name_audit`, `name_dupes`, `name_truth` (the same 6 on the debt list), `defuse_check` (0 conflicts, 0 stale), `return_audit` (0 new) all `--gate`: pass. `plausibility_audit --gate --callcast --unions --unions2 --puns --launder --pragmas --rwslots --argcast`: zero findings. `proto_names lint --gate`: 422 on the baseline, 0 new. `proto_conflicts --gate --lint`: pass. `eol_check 634a5dcf2a`: 376 changed files, 0 wrong. `gen_data_tables_doc`, `gen_binding_index --iso`, `gen_modder_joins --iso`, `gen_script_commands` all `--check`: clean.
* `ninja protos lint literals data reloc defuse`: pass (decomp_lint 590 files, 0 findings).
* **`pytest -q tests` (full): 1,733 passed, 4 skipped, 31 subtests passed (9 min 23 s)**, including `test_enum_sites.py` with fixspecs' `KWLN_PRIO` value set and the engine/ui/battle edits together.


## Orpheus references (union of the five batches; private Orpheus `origin/main` d0a3ddbb3)

The two integration-only renames (`HSfdAsyncEntry.waitFrames` -> `workerWaitFrames`, `NmManager.fadeFrame` promotion) and the prose respellings above do not occur in Orpheus (`git grep -w` of `waitFrames`, `NmManager`, `fadeFrame` in `tools/p3/oracle`, `config`, `src`, `overrides`: no hit). Each batch's section follows verbatim (entries repeat where two batches renamed names that Orpheus spells in the same files, mostly `tools/p3/data/twinmap.tsv`, `tools/mipsdiff/sigs.txt` and `tools/p3/oracle/fields.json`). **Code dependencies that must follow in the Orpheus repin** (a repin that skips them breaks the port or the oracle): `sDatScriptCurrent` -> `sDatScriptReleaseCheckPtr` (port-placed static, battle); `datCalcFormulaDizzyRecovery` -> `datCalcFormulaPanicRecovery` and `bcmIsSkillUsableInBattle` / `btlAICommandScriptGetUnitIdBySide` (`override_map.tsv`, battle); the `fields.json` member keys of every batch (the oracle keys by struct + member; regenerate with `gen_fields.py`); `overrides/00155830.c` (`FRFONT_ALIGN_MIDDLE` -> `FRFONT_ALIGN_UP_30_PERCENT_HEIGHT`, `sdkSndStartStream` -> `H_Snd_PlaySeCue` x7; ui + engine); `config/port0_views.tsv` (`datGetSkillCardRecord` -> `datGetConsumableRecord`; `FUN_003a3060` rows retired: fixspecs C37); `config/mirror_fixes*.txt` (`clndCreateSkipMessageTaskStub`, `gKwlnTimerReprogramPending`, `mdlFileAttachWeaponsForPcModel`, `mdlLookAtSetTargetPosXY`, fixspecs C09c stale `FUN_004c31b0` rows); `tools/p3/oracle/state_diff.py:47` (fixspecs hazard: `gPcs[0].unused1d0` stops existing); `FLG_*` oracle keys (ui, field).

### s14-fixspecs: Orpheus references (`git grep -w NAME origin/main`, Orpheus `d0a3ddbb3`, `parked/` excluded)

Searched: every old identifier and its `FUN_`/`func_` spelling of the 44 alias refs, `sSfdResumePending`, `sSfdResumeThreadId`,
`sHsfdAsyncInitialized`, `gComuLinkPairNames`, `gSharedItemCounts`, `heldItemAmount`, `btlVoiceSelectBadOverheat`, `D_00847F00..F50`,
the old constants, `unused1d0`, `altEquipments`. No hit: `sSfdResumePending`, `sSfdResumeThreadId`, `sHsfdAsyncInitialized`, `gComuLinkPairNames`,
`gSharedItemCounts`, `btlVoiceSelectBadOverheat`, `MDL_SHADOW_FLAG_*`, `PERSONA_FLAG_HEART_ITEM_ROLLED`, `SKILL_SUPPORT_*`, and every alias address except the three below.
The hits, and what each needs on the repin (none is a decomp edit):

| Orpheus place | identifier | what to do |
|---|---|---|
| `config/port_symbols_manual.txt:65` (+ comment :60-62), `docs/p3/bug-classes.md`, `UPSTREAM.md`, `tools/p3/audit_statics_xunit.py:315` | `sSfdCueTable` (name kept) | line :65 -> `sSfdCueTable 0x008338B0 data  # h_sndcom.c: 33 x 12 bytes of allocator work for FUN_0051d5b0`; `src/platform/sound/ps2_sndcom.c:144-154` uses a port-owned heap, not evidence of a host overwrite. The local type is now `HSndAllocBlock[33]` (the `HSfdCueEntry` copies elsewhere are unchanged) |
| `tools/p3/oracle/fields.json:6569` | `heldItemAmount` | regenerate with `gen_fields.py` (field is `heldItemFlags`, same offset 0x1ac, u16) |
| `tools/p3/oracle/fields.json:5499-5517` | `altEquipments` count 4 + `unused1d0` | regenerate: one `DatEquipment[20]` count=20 esize=20 size=400 at decimal 384; the next field starts at 784 |
| **`tools/p3/oracle/state_diff.py:47`** | `"gPcs[0].unused1d0": "inputs: the hero's name (second copy)"` | **HAZARD (item 9)**: the key stops existing. **Do not** rename it to `gPcs[0].altEquipments`: `state_diff.py:184-192` normalizes indices to `[*]`, so a blanket exception would hide genuine party equipment changes. Restrict the exception to the proven bytes of the nominal pcId-0 alias (`datApplySaveImage`, `g_data_2.c:400-405`, retail 00179118..ac clears/copies `[00833bb0,00833bc2)` and `[00833bd0,00833be2)`, clears `[00833bf0,00833c14)`) or leave the difference visible. Verify that a real pcId 2 equipment mismatch still reports DIFF |
| `config/port0_views.tsv:23,102` | `FUN_003a3060` (fclFacility.c, nmCmdList.c rows) | the exact-text rows no longer match (C37 uses `itfMesMngDestroyHandle(s32 mesHandleIdx)`); retire the rows, check the `windowIndex` vs `mesHandleIdx` header spelling |
| `config/mirror_fixes_late.txt:129-130`, `tools/p3/callshape.py`, `docs/decomp_followups.md:637` | `FUN_004c31b0` (float-first spelling) | the decomp now calls `RwMatrixRotate(&work->matrix40, &translation, 180.0f, rwCOMBINEREPLACE)` (C09c): the two late rows that make the mirror spell it matrix-first are stale (retire, prove with `mirrorequiv.py`); the `rt2d.c` float-first callers in `docs/decomp_followups.md:650` are not touched |
| `tools/port64/gptr_rewrite.py:1323`, `docs/p3/WINDOWS.md:99` | `D_00847F00` (`extern void D_00847F00(void)` used as an address) | **HAZARD (item 6)**: the decomp now declares `KwlnRofsInitParams` / `KwlnAdxInitParams` structs with target-sized pointer members (`void* work`, `const char* root`) and `sizeof == 0x10 / 0x14` guards. On a 64-bit mirror the guards fail unless the pointer rewrite maps those members to 32-bit EE words; check the mirror's pointer conversion and its manual symbol generation (`gKwlnRofsInitParams`, `gKwlnAdxInitParams`, `gKwlnRofsWork` at 00847f00/10/50). `src/platform/files/sce_rofs.c:7-11` documents `{6, 4, 0x3D2, work buffer}`, which is not the retail tuple `{6, 3, 0x344, 00847f50}`: fix separately |
| (no hit, but the item-3B hazard) | `gSharedItemCountsByIdBase` (00831ce0) | **HAZARD**: the name is a *biased base*: element `itemId` for pcId -1 lands at 0x00831ce0 + 2*itemId, so item IDs 4000..4299 start at **0x00833c20 = `gDatNameWork.saveBlock`** (the 0x258-byte save chunk 0x1001). Never allocate a second array under this name or rebase it: on the repin verify that the shared counts round-trip through the save chunk (`datBuildSaveImage` 00177db0, `datApplySaveChunk` 00179360) |
| (no hit, item-3A) | `gComuUwakiPairTextBase` (006a38e8) | biased base = `gComuLinkTitles + 2 pointers`; the (6,6) entry is 0x006a3990. A mirror that sizes the symbol from its name would misplace it |
| (port behaviour, item 2B) | `sHsfdAsyncInitialized`, `sSfdThreadIds[0]` | source-built mirrors previously saw two separate zero-initialised statics, so the contributor suspend/resume never ran; now it runs. Run the port threading regression check on repin |

Also on the repin: `src/platform/sound/ps2_sndcom.c` and the `HSfdCueEntry` rows in `tools/p3/diffbuild/ubsan_bounds.py` are unaffected (name and bounds of the 16-entry `sSndCueTable` unchanged).

### s14-engine: Orpheus references

`git grep -w -F` of every identifier renamed in this batch (functions, data, members, constants; 150 distinct old names) on the private Orpheus `origin/main` (`d0a3ddbb3`), excluding `parked/p4`, `third_party` and `*.md`. The generic member names (`alpha`, `angle`, `animation`, `channel`, `completion`, `drawable`, `flags`, `mode`, `origin`, `scale`, `slot`, `spacing`, `state`) are not attributable by text and were not searched; specific ones follow (old name | files x hits). Orpheus must follow these names in its next decomp bump (the files are address/ABI tables, overrides and the port mirror fixes):

* EffModelDrawableReset | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x2
* EffModelFindOrCreate | tools/p3/data/twinmap.tsv x1
* EffModelInit | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x1
* EffModelRollAndUpdate | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x1
* EffModelRollCycle | tools/lockstep_battle.py x1, tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x2
* EffModelUpdate | tools/mipsdiff/sigs.txt x1, tools/p3/data/override_map.tsv x1, tools/p3/data/twinmap.tsv x1
* FlashQuadStop | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x1
* H_SndCom_InitBankSlots | config/abi_ledger.tsv x1, config/port_symbols_manual.txt x3
* H_Snd_StreamTaskIsFinished | tools/p3/data/twinmap.tsv x1
* H_Snd_StreamTaskUpdate | tools/p3/data/twinmap.tsv x1
* LineNovaInstanceStop | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x2
* ParticleRebuildSubtypeChain | docs/platform/crt_callers.tsv x1, tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x1
* ParticleRebuildSubtypeChainAlt | docs/platform/crt_callers.tsv x1, tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x1
* RingInstanceStop | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x2
* ThunderInstanceStop | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x2
* TrackApplyWidth | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x2
* TrackReleaseSubobject | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x2
* effAfterFrameNormal | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x1
* effBlurFilterCreateRefObj | docs/platform/crt_callers.tsv x2, tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x1
* effBlurFilterDrawSlotPass | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x1
* effBlurFilterReleaseRefObj | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x1
* effBlurFilterRetainRefObj | tools/p3/data/twinmap.tsv x1
* gKwlnTimerReprogramPending | config/mirror_fixes.txt x2
* hsndQueueSound | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x2
* mdlAtomicSetSkinHierarchy | tools/p3/data/twinmap.tsv x1
* mdlAttachedWpnIsLoaded | tools/p3/data/twinmap.tsv x1
* mdlEffectAdvanceHelper | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x2
* mdlEffectAdvanceSequenceCallback | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x2
* mdlEffectCommitChild | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x1
* mdlEffectCopyOriginAndLockGeometry | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x2
* mdlEffectFlushChild | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x1
* mdlEffectIncrementHelperAge | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x2
* mdlEffectListClear | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x2
* mdlEffectListCopy | docs/platform/crt_callers.tsv x2, tools/p3/data/twinmap.tsv x1
* mdlEffectReleaseSequenceFrame | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x2
* mdlEffectResetHelperAge | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x2
* mdlEffectResetSequenceFrame | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x1
* mdlEffectSeqStart | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x2
* mdlEffectSeqStep | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x2
* mdlEffectSeqStop | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x1
* mdlEffectSequenceFlushNoop | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x1
* mdlEffectShareTrackInstance | docs/platform/crt_callers.tsv x1, tools/p3/data/twinmap.tsv x1
* mdlEffectStart | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x1
* mdlEffectStartChild | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x1
* mdlEffectStartChildren | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x1
* mdlEffectStepSequenceCallback | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x1
* mdlFileAttachWeaponsForPcModel | config/mirror_fixes_late.txt x2
* mdlFileSelectCacheSlot | tools/p3/data/twinmap.tsv x1
* mdlLookAtDisableTarget | tools/p3/data/twinmap.tsv x1
* mdlLookAtSetTargetPosXY | config/mirror_fixes.txt x2, tools/p3/data/twinmap.tsv x1
* mdlLookAtSetTargetPosXYZCS | tools/p3/data/twinmap.tsv x1
* rampActive | tools/p3/oracle/fields.json x1
* rampDelay | tools/p3/oracle/fields.json x1
* rampFlags | tools/p3/oracle/fields.json x1
* rampFrom | tools/p3/oracle/fields.json x1
* rampTime | tools/p3/oracle/fields.json x1
* rampTo | tools/p3/oracle/fields.json x1
* sdkSndStartStream | config/mirror_fixes_late.txt x1, include/p4pc/cfgmenu.h x1, overrides/00155830.c x7, tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x1
* startType | tools/p3/oracle/fields.json x1
* targetPos | config/port0_views.tsv x2, tools/p3/oracle/fields.json x1

### s14-battle: Orpheus references (private Orpheus `origin/main` d0a3ddbb3, `git grep -w`, excluding `parked/p4`, `third_party`)

Identifiers renamed here that Orpheus spells (generic words like `level`, `count`, `progress`, `paused` give only prose hits and are omitted):
* `config/port_symbols_named_statics.txt:10`, `config/port_symbols_manual.txt:29`, `docs/p3/bug-classes.md`: `sDatScriptCurrent` -> `sDatScriptReleaseCheckPtr` (a static the port places by name: **code dependency**).
* `tools/p3/data/twinmap.tsv`: `btlFormationSetState` -> `btlFormationUnloadState`, `datCalcInitializeCharacters/Character` -> `datCalcRestoreAllPcVitals/PcVitals`, `btlAICommandScriptSetCommandOverride` -> `btlAICommandScriptSetItemDropOverride`, `btlActionHasNoTargetClass` -> `btlActionUsesSingleTargetKind`, `bcmIsItemUsable` -> `bcmShouldShowSkillIcon`, `brRootGetPartyIds` -> `brRootGetHeroAndSurvivingAllyIds`, `gcPoseSampleRandomRotation` -> `gcPoseSampleRandomRotationEndpoints`, `bpMiscHasPartyMember` -> `bpMiscHasPartyMemberByDatId`; `tools/mipsdiff/sigs.txt`: `btlFormationSetState`, `datCalcInitializeCharacters/Character`.
* `tools/p3/data/override_map.tsv`: `btlAICommandScriptGetUnitIdBySide` -> `btlAICommandScriptGetActionIdBySideAndCharId`, `bcmIsSkillUsableInBattle` -> `bcmIsBattleSkillListEntry`, `datCalcFormulaDizzyRecovery` -> `datCalcFormulaPanicRecovery` (override map: **code dependency**).
* `tools/p3/oracle/fields.json` (field names): `bossCameraFallback` -> `useRegularAttackShortCamera`, `weaknessKillCount` -> `allOutKillCount`, `partyCount` -> `alivePartyCount`, `rageTurnsLeft` -> `rageActionsLeft`, `hitClass` -> `strikeCount`, `targetSurvived` -> `lethalResult`, `unusableReason` -> `skillUnusable`, `movedAwayFromHome` -> `stateLatch`, `roundUpNoSurvivors` -> `roundUpNoLethalResults`, `rewardPersonaId` -> `dropOverrideItemId`, `rewardPersonaChance` -> `dropOverrideChance`, `baseValue` -> `buffMask`, two `personaId` entries (`BtlResultReward` -> `dropItemId`, `BrPersonaWork` -> `initialPersonaId`): the oracle keys by struct+field name (**code dependency**, state_diff key).
* `src/platform/pad/input_script.c:685` (comment) and `docs/p3/INPUT-SCRIPTS.md:116`, `docs/p3/M3-REPORT.md:277`: `BcmWork.commandMessageIndex` -> `wheelIndex`; `docs/p3/bug-classes.md:531`, `config/bounds_ledger.tsv:33`: `BcmWork.targetTotal` -> `supportTotal` (text/ledger rows keyed by the old name).
* `config/mirror_fixes_late.txt:60`: `skillId` is a different struct's parameter (no change). No constant, type or `HSND`/`BCM_*`/`BTL_*` identifier of this batch appears in Orpheus code.

### s14-ui: Orpheus references (private Orpheus `origin/main` d0a3ddbb3, `git grep -w`, excluding `parked/p4`, `third_party`)

Code that must follow (all others in the list are file-name or comment mentions): `overrides/00155830.c` (`FRFONT_ALIGN_MIDDLE` -> `FRFONT_ALIGN_UP_30_PERCENT_HEIGHT`, 3 uses); `config/port0_views.tsv` (`datGetSkillCardRecord` -> `datGetConsumableRecord`); `config/mirror_fixes_late.txt` (`clndCreateSkipMessageTaskStub` -> `clndCreateSkipTaskStub`); `config/port_symbols_manual.txt`, `docs/p3/SAVE-IMPORT.md`, `tools/p3/routes/probe-transfer.route` (`datApplySaveChunkToExternal` -> `datApplyOtherGameSaveChunk`); `tools/p3/data/override_map.tsv` (`fclCombinePickResultAbove/Below` -> `fclCombinePickAtOrAbove/BelowWithTopFallback`); `tools/p3/data/twinmap.tsv` (`evtCardEffectCreateEffTask`, `evtCommandParamF32`, `h_campBeginRootClose`, `h_campStatusGetPanelMode`, `mtMiscPlayCue`, `scrComuGetPersonaSkills`, `scrComuRestartLinkEvent`, `scrComuSetDayEventValue`, `scrTraceCode`, `sflCardIsShuffleSpinning`, `sflScriptQueueSetCardValueCommand`); `tools/mipsdiff/sigs.txt` (`evtCommandParamF32`, `mtMiscPlayCue`); `tools/p3/oracle/fields.json` and `state_diff.py` (FLG_* names `FLG_REAPER_SPAWNED`, `FLG_COMU_ANY_LINK_BROKEN/REVERSED`, `FLG_COMU_PENDING_BASE`, `FLG_UWAKI_LINK_PENDING`, `FLG_SHOP_MEMBER_152_AVAILABLE`, `FLG_SHOP_MENU_4_ALT_PRESET`, `FLG_PARAM_UD_STAT_UPDATE`, `FLG_MORNING_SKIP_DAYPART_GATE`, `FLG_CAMP_COMU_INCLUDE_BUSTUP_7`, `FLG_BATTLE_TUTORIAL_BASIC_SEEN`; fields `DatSocialLinkBlock.eventProgress/meetMonth/meetDay`, `DatGlobal.personaSlotBits`, `ScrHeader.scrSize`, `DatPc.unused1d0` (state_diff key)); `docs/p3/bug-classes.md`, `docs/p3/INPUT-SCRIPTS.md`, `docs/decomp_followups.md` (`fclShopFindFusionResult`, `itfMesCreateChoiceFrameType3`, `sFunctionCurveTexts`, `FLG_REAPER_SPAWNED`: prose). Orpheus code that uses generic struct member names (`frame`, `layout`, `loop`, `fade`, `depth`, `stream`, `archive`, ...) matches too many unrelated identifiers to list; no Orpheus source was seen accessing the renamed decomp structs by those names.

### s14-field: Orpheus references (git grep -w origin/main, read-only)

Renamed identifiers that Orpheus mentions (all in data/docs, no C code):
* `FLG_REAPER_SPAWNED` -> `FLG_REAPER_TIMED_SPAWN_ATTEMPTED`: `tools/p3/oracle/fields.json:264` (flag 5155), `docs/p3/INPUT-SCRIPTS.md:195` region.
* `ownsModel` (FldUnit, now `freeModelOnDestroy`), `packedSpawnParams` (now `packedRouteCell`), `pad_0000` (generic): `tools/p3/oracle/fields.json` (6329, 6683, 2310, 4428).
* `K_Cmd_GET_FIELD_OBJECT_ACTIVE` / `K_Cmd_GET_FIELD_OBJECT_VARIANT`: `tools/p3/data/twinmap.tsv:1279, 3471`.
* `Y_Misc_GetCenteredOffset`: `config/uninit_expected.txt:11`; `Y_StParts_DrawBlockTabFadeIn`: `docs/p3/WIDESCREEN-ROWS.tsv:133`, `WIDESCREEN.md:85`; `Y_StParts_RetargetNearerPartyMember`, `Y_StParts_SwitchRouteChaseTarget`, `Y_StParts_UpdateEneChaseStates`: `config/port0_views.tsv`.
The generic words (`blend`, `flip`, `variant`, `spawned`, `round`) match thousands of unrelated lines; the oracle `fields.json` is keyed by struct member name and must be re-keyed if regenerated.


## Notes for the train

* Ready for `bash <worktree> 608 a work branch (the tip is the commit named in the report; this note is the only commit after the gated one).
* Not run here (the train does them): progress snapshot refresh, linked-image release checks, publication.
* `build/` of the checkout holds the gate logs (`build/g-*.log`), the comparison scripts, and the baseline report (the merged-tree verify report).

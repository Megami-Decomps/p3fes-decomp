# Recovery inventory 131: s14-field: apply the reviewed s13/s14 naming rows (Kosaka / Yajima / encount)

from (`634a5dcf2a`). One epyc checkout (`~/p3decomp/s14f`, CI image). Domain: rows whose definition lives in
`src/Kosaka/**`, `src/Yajima/**`, `include/Kosaka/**`, `include/Yajima/**` and `include/GameIds/encountIds.h`. Classification scripts:
<worktree>, `cf2.py`, `ce.py`, `genplan.py` (plans under <worktree>).

## What was applied

| Sheet | Rows in domain | Result |
| --- | ---: | --- |
| `s13-provrev` functions + data | 61 (52 fn, 9 data) | 29 renamed (23 fn, 6 data) via `tools/rename.py`, 29 promoted unchanged (`provisional.py promote`), 3 ACCEPT-MEDIUM kept provisional with refreshed why/unsure/missing |
| `s13-provrev` fields | 39 | 12 renamed (`rename_fields.py`, plain HIGH), 23 promoted (`promote-field`), 4 ACCEPT-MEDIUM refreshed (focusPosition, markerTask, unitTasksPc, unitTasksEc) |
| `s13-enumrev` (+pass2 overlay) | 59 | 17 renamed to the reviewer final names, all 59 promoted to `inferred` (536 -> 477 provisional constants tree-wide) |
| `s13-runqrev` | 87 field rows not covered by the other sheets; 4 in domain | 3 comment changes (`YUnitFxWork.round`, `YScrCmdState.queuedPlaceId`, `enemyDetectDisabled` alias note); `Field.unitTasksPc` AGREE needed nothing |
| `s14-hirev` | A24-25, A26, A27, A56, A57, A62-65, A66-69 | all applied (see below); A1 left to s14-fixspecs |

Renames of provisional names append `NEW addr right high s13-provrev` to `config/name_reviewed.txt` before the run (`rename.py` rewrites the old
ledger row to the new name but does not write the `right high` row, so `name_audit` refuses). Constants have no rename tool: each old identifier was replaced
by word-boundary text substitution over `src include config tests tools docs` (collision-checked first), then promoted. The two fields with the macro
tag (`nearestMarkerPosition`, tag text contains the old name) were `promote-field`ed first and then renamed.

### s14-hirev (established names, separate commits)
* A24-25 `FLG_REAPER_SPAWNED` -> `FLG_REAPER_TIMED_SPAWN_ATTEMPTED` (g_flags.h, k_unit.c, sfl_root.c reader) and `FldReaperWork.spawned` -> `spawnAttempts`; prose of both fixed. `src/Main/Battle/Result/sfl_root.c` is a one-token change owned by s14-ui/battle: merge note.
* A26 `Y_Misc_ScrCmd_COUNT_MEMBER_COLLECTED_ITEMS` -> `..._ENTRIES`; A62-65 `K_Cmd_GET_FIELD_OBJECT_ACTIVE/VARIANT`, `ADD`/`RESET` -> `..._MODEL_INDEX`, `..._EQUIPMENT_RANK`, `K_Cmd_COLLECT_FIELD_OBJECT`, `K_Cmd_DESTROY_FIELD_OBJECT` (command indices unchanged).
* A27 comment-only on `Y_Misc_CountMemberBadStatuses` (seven counted bits; Rage read but not counted). The `UNIT_BADSTATUS_DIZZY` identifier is not renamed here (battle domain); the comment says "panic 0x04 (UNIT_BADSTATUS_DIZZY)".
* A56 `YSpriteWork.blend` -> `geometryMode` (+ the two creator parameters `blend`); A57 `FldUnitSavedState.packedSpawnParams` -> `packedRouteCell` (+ comment); A66-69 `FldObjectWork.pad_0000`/`variant`, `EncounterGroupEntry.unused0004`/`unused0008` -> `selectionWeightBytes`, `equipmentEffectOverride`, `objectParamBytes`, `cashParamBytes` (names only, storage unchanged).
* A1 `FldUnit.heldItemAmount` -> `heldItemFlags`: spec item of s14-fixspecs, NOT done here.
* The generated docs (`docs/data-tables-*.md`, `docs/data/script-commands.tsv`, `docs/data/binding-summary.tsv`, `docs/provisional-enums.md`) were regenerated; `config/data_tables/*.md.in` carry the new handler names.

## Skipped / stale
No row of the domain was stale against gates 604-607 (every `current` in the review matched the registry at 607). Not applied: A1 (s14-fixspecs), and anything outside the domain. `config/readability_baseline.json` was NOT updated (the train regenerates; four batches would conflict on it): readability --gate passes unchanged.

## Gates (epyc, base merged607.json)
* full verify: 14,049 results, `build/equal.py` (status) and `tools/report_cmp.py` (status + normalized_diff) differ in 0 functions vs `merged607.json`; MATCH 10,247 / NONMATCHING 3,800 / STUB 2; first-party 8,238 MATCH, 7 NONMATCHING.
* reloc_audit --; ninja checksum OK (`SLUS_216.21 sha1 3929cd7c... OK`); `progress.py --check-dir` passes; link report unchanged.
* readability --gate, name_audit, name_dupes, protonames, plausibility (+callcast/unions/puns/launder/argcast/pragmas/rwslots), defuse, returns, protos/lint/literals/data: all pass.
* `provisional.py check`: 786 names, 131 fields, 477 constants, 0 problems; `enums --check` up to date.
* pytest 1733 passed, 4 skipped; eol_check 0 wrong endings; gen_data_tables_doc / binding / joins checks pass.

## Orpheus references (git grep -w origin/main, read-only)
Renamed identifiers that Orpheus mentions (all in data/docs, no C code):
* `FLG_REAPER_SPAWNED` -> `FLG_REAPER_TIMED_SPAWN_ATTEMPTED`: `tools/p3/oracle/fields.json:264` (flag 5155), `docs/p3/INPUT-SCRIPTS.md:195` region.
* `ownsModel` (FldUnit, now `freeModelOnDestroy`), `packedSpawnParams` (now `packedRouteCell`), `pad_0000` (generic): `tools/p3/oracle/fields.json` (6329, 6683, 2310, 4428).
* `K_Cmd_GET_FIELD_OBJECT_ACTIVE` / `K_Cmd_GET_FIELD_OBJECT_VARIANT`: `tools/p3/data/twinmap.tsv:1279, 3471`.
* `Y_Misc_GetCenteredOffset`: `config/uninit_expected.txt:11`; `Y_StParts_DrawBlockTabFadeIn`: `docs/p3/WIDESCREEN-ROWS.tsv:133`, `WIDESCREEN.md:85`; `Y_StParts_RetargetNearerPartyMember`, `Y_StParts_SwitchRouteChaseTarget`, `Y_StParts_UpdateEneChaseStates`: `config/port0_views.tsv`.
The generic words (`blend`, `flip`, `variant`, `spawned`, `round`) match thousands of unrelated lines; the oracle `fields.json` is keyed by struct member name and must be re-keyed if regenerated.

## Hazards
* Constants were renamed by text substitution; any batch that edited those constants meanwhile must rebase (names in `config/enum_sources.txt`, `config/enum_rules.txt`, `config/readability_identities.txt` moved with them).
* `src/Graphics/Model/mdlFile.c` (engine batch) and `src/Main/Battle/Result/sfl_root.c` contain renamed uses.

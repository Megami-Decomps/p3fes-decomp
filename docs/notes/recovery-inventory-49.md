# Recovery inventory 49: w3-cal: the reviewed readability-wave-3 names, fields, data and header comments for the calendar (src/datCalendar.c, src/comuTimerSequence.c)

(from `p3fes-complete` `d2da04afe0` =; status reference the baseline report). Input: <worktree> (w3rev-cal's final answer on w3-cal's proposals:
166 rows in G01-G08) and `w3rev-cal.tsv` (reasons, pattern notes) with the proposer's `w3-cal-functions.tsv` / `-fields.tsv` / `-comments.tsv` (evidence, comment texts). One commit per group (G01..G08), then
three housekeeping commits. Nothing is merged or published. the gates ran on epyc (`~/p3decomp/w3c`, podman image `localhost/p3decomp-ci`). Run output cited below:
<worktree> (the full gate run at the tip before this notes commit; `gates_run1.out` is the first run, which stopped at the readability ratchet: below) and `orpheus_refs.txt`.

| kind | rows in the list | applied |
| --- | ---: | ---: |
| function renames (G01 17, G02 6, G03 21, G04 8, G05 6, G06 14) | 72 | **71** (G06 `FUN_003c23f0` skipped: below) |
| type / field rows (G01 3, G03 9, G04 4, G05 1, G06 3) | 20 | **20** |
| data rows (G07) | 2 | **2** |
| header comments (G08) | 72 | **72** (3 of them above or inside functions that already carried a retail note) |
| enums, medium rows | - | not in the list (the enums batch has the CLNDTASK / CalendarTime / flag enumerators) |

Class of the new `config/name_sources.txt` lines: `inferred` 75 (71 function renames + `datRollEquipmentEffect` + `gDatEffectRollRows` + the two data names); evidence is the proposer's description and evidence column (STRING /
TABLE / STEP first, then CODE, clipped at 400 characters, `WHY medium` / review-speak removed, placeholders and proposed names respelled to the final names), 8 reasons written by hand (00180a20, 00184d90, 00185980,
001875f0, 00187be0, 00187e20, 00187ea0, 00188690: the proposer's text quoted old type / field names or review wording). Lines removed: the five `clnd<addr> upstream-map` placeholder lines (001833e0, 00184d90, 00187520,
00187df0, 00187ea0), `datRollRank`, `gDatRankRollRows`; 16 other lines only had a placeholder or old name in their reason respelled.

## Commits

| commit | group | what |
| --- | --- | --- |
| `6aa2d28a11` | G01 | 17 names (calendar clock, day sequences, Aiges calendar task), `CalendarDateRecord.pcId`, `CalendarTaskWork.dayPartsTask` / `advanceTime`, header and `comuTable.h` comments, the `clndReqStop` launder reason |
| `c672506c15` | G02 | 6 equipment-constructor names + `datRollRank` -> `datRollEquipmentEffect` with its table (`gDatEffectRollRows`, `DatEffectRollRow.effect`) |
| `bec3427315` | G03 | 21 date HUD names, six local work types, three fields, the retyped cast + `CLND_DAYPARTS_STATE_IDLE` |
| `611f646774` | G04 | 8 names (NOW LOADING, BootupCheckMemcard), `NowLoadingWork` (`spinPhase` / `tilt` swap with the callee's parameters), `FldRootWork.nowLoadingTask` |
| `5c60fce6b8` | G05 | 6 names (the five `h_mix_word<N>_draw` tasks and their destroy callback), `CalendarMoveSpriteWork.texture`, six historical comment blocks reflowed |
| `aba7bc39e7` | G06 | 13 names, `subVariantId` in all views of the ADMINI_SEQ_FIELD2 payload, `ComuSasoiTimeEvent` -> `ComuClassEvent` (`afternoon`, `ComuTable.classEvents` / `classEventCount`) |
| `c24bd9f29e` | G07 | `sClndDayPartsOffsetX`, `sGameClearDrawTask`; one spelling for the object at 007ce670 |
| `5111638289` | G08 | 72 header comments |
| `fe6788e2e8` | - | five prose references (`the function at ADDR`) in other `name_sources` reasons respelled |
| `6644803256` | - | readability baseline lowered + docs/readability.md |

## What I skipped, and what I changed against the list

1. **G06 `FUN_003c23f0` -> `comuSasoiIsLinkBlackedOut` is NOT applied** (project decision). The truth gate (`name_audit --gate`) reports it as a new `outlier` finding: the name claims `comuSasoi` while the definition sits in
   `comuTimerSequence.c`'s retail range (0x3c23f0 is 0x180 bytes before `comuSasoi.c`'s first function 0x3c2570; `docs/tu_census.md` has the literal ranges), and `config/name_truth_baseline.txt` is a shrink-only debt list. It stays
   `FUN_003c23f0` (callers `FUN_003c28a0` in comuSasoi.c keep that spelling). **Boundary-batch item**: the function belongs to comuSasoi; the boundary batch moves it and then names it (the name, evidence and reason are in the
   list row and in `w3rev-cal.tsv`: high, comuTable.bin section 0x68, 819 rows). Its G08 header comment IS applied (it quotes no name). The truth baseline is unchanged (79 on the debt list, as at).
2. **The review's ADDED row, at the parent's request: `datRollRank` -> `datRollEquipmentEffect`** in G02, next to `datRollEquipmentRank`. The function returns the roll that `datCreateEquipmentRolled` stores in `DatEquipment.effect`
   (`out->effect = datRollEquipmentEffect(out->rank, out->type, resource->tableIndex)`, three sites), and the other reader of the table (`func_001715f0`, whose result `fclShopMisc.c` keeps in a local named `effect`, 0xff meaning
   "use the entry's own effect") says the same. The review's "follow" names are applied with it: table `gDatRankRollRows` -> `gDatEffectRollRows` (007cdfb4), type `DatRankRollRow` -> `DatEffectRollRow`, entry field `rank` -> `effect`
   (struct-scoped scan: 1 declaration, 3 uses), and the two comments that said "rank" (g_data.h, the `func_001715f0` header). Class `inferred`, medium by the review's own rating; the reasons say "renamed from datRollRank".
3. **`subVariantId` in every view of the payload (the G06 row's note)**: `ComuTimerSeqReq.unk_14` (13 uses), both `ScrComuEventReq` definitions (scrComuCommand.h and the local copy in scrTraceCode.c), `SocialLinkSequenceData.unk_14`
   (k_dungeon.c), `SeqField2.eventParam2` (k_sequence.c) and `EvtPMReaderWork.field14` (7 uses), with the `field14` parameters of `FUN_00397ec0` / `FUN_00397f80` and of the three prototypes / the definition of
   `func_001ba5f0` (k_field.c, k_dungeon.c, k_sequence.c) and the k_field.h comment. One scan, one commit. `EvtPMReaderWork.field14` is also read by `mt_evtMain.c` as the cutin sequence index (four uses); the name still holds:
   the same value is the third key of `FUN_003bd8b0` (parameter `subVariant`, `ComuLookupRow.subVariant`), and the field's comment says so. The social batch may touch `mt_evtPMFileReader.*` / `scrComuCommand.h`: merge there.
4. **Struct-scoped use counts differ from the list's text counts**: `CalendarTaskWork.confirmationTask` 24 uses (the list says 12), `validateSkipTarget` 5 (the list says 8). The libclang scan counts spelled uses in both `NON_MATCHING` arms; the
   scan is the truth for what changed.
5. **The retype of `clndDayPartsIsIdle` moved a literal into the magic-number ratchet**: with the cast `(CalendarDayPartsWork*)` the `state == 2` site left the key `CalendarTaskWork.state` (one site, not flagged) and joined
   `CalendarDayPartsWork.state` (nine sites, flagged): `ninja readability` failed at `total magic_site: 26139 > baseline 26138` in the first full run (`gates_run1.out`). The literal is now the local enumerator
   `CLND_DAYPARTS_STATE_IDLE = 2` (the idle display state of `clndUpdateDayPartsDrawTask`; unit status-identical; the other states are the enums batch's) and the fix is folded into G03 (`--fixup` + autosquash over G04-G08, no
   conflict).
6. **G07**: `tools/rename_data.py` does not recognise the `gp0xffffb308` spelling (its `DATA_PLACEHOLDER` regex matches `fGpffff81f8`-style names only), so 007cdff8 was renamed by hand with the tool's own registry and
   `name_sources` lines; the `CLND_CALENDAR_X` macro is gone and its 23 uses spell `sClndDayPartsOffsetX`. 007ce004 went through the tool (its unit check runs the local toolchain, so a wrapper skipped it; the units were verified on
   epyc instead). The two spellings of 007ce670 (`DAT_007ce670` / `uGpffffb980`, review pattern 10) are unified on the registered `uGpffffb980` (one extern, four uses); the object is not renamed (medium row).
7. **Also from the review's patterns**: the `launder_allowlist.txt` reason of `clndReqStop` now says the Answer branch writes the Aiges task's own timer (offset 8) and stop state (pattern 5c), and the
   `CalendarTaskWork.debugCursorBg` comment says so; the prototype of `clndDrawDayChgYearAndMonth` names its fourth parameter `month`; `nowLoadingDrawIcon`'s parameters are `(tilt, spinPhase)`; both `CalendarTaskWork` casts of
   the HUD / NOW LOADING works became `CalendarDayPartsWork` / `NowLoadingWork` (offset 0: same code).
8. **G08**: 72 of 72, inserted above the `// FUN_` marker below any `#pragma` / measured-note block. 00184f00 (a retail-quirk note above the marker), 00186190 and 003bffa0 (a retail note inside the body) got the description
   anyway, as in w2. Applied names are quoted by name, names that stay placeholders by their spelling; `cmt_apply` found no unknown identifier.
9. **Not applied by design**: every medium row (`gClndDayPartsResource`, `sMemcardSaveWindowTask`, `sComuTimerNoMorningEventYet`, `sComuTimerCancelSubVariant`, `gComuTimerPendingEvent`, `CalendarTimeChgWork`'s `currentValue` /
   `selectedValue` / `targetValue`, the GsCommandWork / MixWordDrawWork unification), the 47 medium functions (quoted by address in the comments), the enums.

## Tables

### Function renames (71 of 72 list rows, plus the ADDED row)

| group | address | was | now |
| --- | --- | --- | --- |
| G01 | 0017db40 | `func_0017db40` | `clndIsHolidayOrSundayAt` |
| G01 | 0017ddf0 | `func_0017ddf0` | `clndFindNextHolidayOrSunday` |
| G01 | 0017e050 | `func_0017e050` | `clndIsDateConditionMet` |
| G01 | 0017f990 | `func_0017f990` | `clndReqStop` |
| G01 | 0017fad0 | `func_0017fad0` | `clndCreateNewGameTask` |
| G01 | 0017fd30 | `func_0017fd30` | `datScrCmd_RESET_PARTY_ITEM_SLOTS` |
| G01 | 0017fe10 | `func_0017fe10` | `clndStartDay` |
| G01 | 00180030 | `func_00180030` | `clndApplyScheduledConditions` |
| G01 | 00180220 | `func_00180220` | `clndUpdatePartyConditions` |
| G01 | 00180a20 | `func_00180a20` | `clndSouchouSeq` |
| G01 | 00180e60 | `func_00180e60` | `clndResetDailyGuards` |
| G01 | 00181580 | `func_00181580` | `clnd25Seq` |
| G01 | 00181b70 | `func_00181b70` | `clndEnterSavedLocation` |
| G01 | 00181c20 | `func_00181c20` | `clndScrCmd_SKIP_TIME_SLOTS` |
| G01 | 00181cc0 | `func_00181cc0` | `clndUpdateAigesCalendarTask` |
| G01 | 00182720 | `func_00182720` | `clndDestroyAigesCalendarTask` |
| G01 | 00182750 | `func_00182750` | `clndCreateAigesCalendarTask` |
| G02 | 00182810 | `func_00182810` | `datRollEquipmentRank` |
| G02 | 001828d0 | `func_001828d0` | `datCreateEquipmentRolled` |
| G02 | 00182c50 | `func_00182c50` | `datCreateEquipmentPlain` |
| G02 | 00182d90 | `func_00182d90` | `datCreateEquipmentWithRank` |
| G02 | 001830c0 | `func_001830c0` | `datAddHeroEquipment` |
| G02 | 001831e0 | `func_001831e0` | `datSetEquipmentRecord` |
| G03 | 001833e0 | `clnd001833e0` | `clndDestroyDayPartsPosTask` |
| G03 | 00183840 | `func_00183840` | `clndDrawMoonPhase` |
| G03 | 00183be0 | `func_00183be0` | `clndDrawDateAndWeekday` |
| G03 | 00183f60 | `func_00183f60` | `clndDrawTimeOfDay` |
| G03 | 001842c0 | `func_001842c0` | `clndDrawDayParts` |
| G03 | 00184890 | `func_00184890` | `clndDestroyDayPartsDrawTask` |
| G03 | 00184d90 | `clnd00184d90` | `clndDayPartsIsIdle` |
| G03 | 00184db0 | `func_00184db0` | `clndCreateDayPartsDrawTask` |
| G03 | 00185880 | `func_00185880` | `clndCreateDayChgDrawTask` |
| G03 | 00185980 | `func_00185980` | `clndDrawDayChgYearAndMonth` |
| G03 | 00185b40 | `func_00185b40` | `clndDrawDayChgDayStrip` |
| G03 | 001868f0 | `func_001868f0` | `clndDestroyTimeChgDrawTask` |
| G03 | 00186960 | `func_00186960` | `clndCreateTimeChgDrawTask` |
| G03 | 001870e0 | `func_001870e0` | `clndCreateTime25ChgDrawTask` |
| G03 | 00187520 | `clnd00187520` | `clndDestroyConditionHelpDrawTask` |
| G03 | 00187550 | `func_00187550` | `clndCreateConditionHelpDrawTask` |
| G03 | 00187ec0 | `func_00187ec0` | `clndDrawGojituDayParts` |
| G03 | 00188250 | `func_00188250` | `clndUpdateGojituDayPartsDrawTask` |
| G03 | 001883d0 | `func_001883d0` | `clndDestroyGojituDayPartsDrawTask` |
| G03 | 00188420 | `func_00188420` | `clndSetGojituDayPartsDate` |
| G03 | 00188440 | `func_00188440` | `clndCreateGojituDayPartsDrawTask` |
| G04 | 001875f0 | `func_001875f0` | `nowLoadingDrawIcon` |
| G04 | 00187be0 | `func_00187be0` | `nowLoadingUpdateTask` |
| G04 | 00187df0 | `clnd00187df0` | `nowLoadingDestroyTask` |
| G04 | 00187e20 | `func_00187e20` | `nowLoadingCreateTask` |
| G04 | 00187ea0 | `clnd00187ea0` | `nowLoadingRequestFadeOut` |
| G04 | 00188690 | `func_00188690` | `bootupCheckMemcardUpdateTask` |
| G04 | 00188830 | `func_00188830` | `bootupCheckMemcardDestroyTask` |
| G04 | 00188860 | `func_00188860` | `bootupCheckMemcardCreateTask` |
| G05 | 00188c30 | `func_00188c30` | `h_permixefcUpdateMixWord1DrawTask` |
| G05 | 00189230 | `func_00189230` | `h_permixefcUpdateMixWord2DrawTask` |
| G05 | 00189810 | `func_00189810` | `h_permixefcUpdateMixWord3DrawTask` |
| G05 | 00189df0 | `func_00189df0` | `h_permixefcUpdateMixWord4DrawTask` |
| G05 | 0018a3f0 | `func_0018a3f0` | `h_permixefcUpdateMixWord5DrawTask` |
| G05 | 0018a9c0 | `func_0018a9c0` | `h_permixefcDestroyMixWordDrawTask` |
| G06 | 003bf720 | `FUN_003bf720` | `comuTimerStepStartInvitation` |
| G06 | 003bfae0 | `FUN_003bfae0` | `comuTimerStepAsaHolidayMeeting` |
| G06 | 003bfc50 | `FUN_003bfc50` | `comuTimerStepAppointmentCancelEvent` |
| G06 | 003bff40 | `FUN_003bff40` | `comuTimerStepAsaHoliday` |
| G06 | 003c0570 | `FUN_003c0570` | `comuTimerStepAsaAprilAssemblies` |
| G06 | 003c0bd0 | `FUN_003c0bd0` | `comuTimerStepAsaSchoolDay` |
| G06 | 003c0c30 | `FUN_003c0c30` | `comuTimerStepEnterYourRoom` |
| G06 | 003c0d20 | `FUN_003c0d20` | `comuTimerStepGogoHoliday` |
| G06 | 003c0db0 | `FUN_003c0db0` | `comuTimerFindClassEvent` |
| G06 | 003c0f20 | `FUN_003c0f20` | `comuTimerStepClass` |
| G06 | 003c1150 | `FUN_003c1150` | `comuTimerStepHiruSasoi` |
| G06 | 003c1340 | `FUN_003c1340` | `comuTimerStepEnterClassroom2F` |
| G06 | 003c18c0 | `FUN_003c18c0` | `comuTimerStepYoruEnterDorm` |
| G02 | 00171550 | `datRollRank` | `datRollEquipmentEffect` (review pattern 7, added) |
| G02 | 007cdfb4 (data) | `gDatRankRollRows` | `gDatEffectRollRows` (follows datRollRank) |
| G06 | 003c23f0 | `FUN_003c23f0` | **not applied** (boundary-batch item, above) |

### Types, fields and data (all 22 rows applied)

| group | struct / object | offset | was | now |
| --- | --- | --- | --- | --- |
| G01 | `CalendarDateRecord` | 0x02 | `event` | `pcId` |
| G01 | `CalendarTaskWork` | 0x10 | `confirmationTask` | `dayPartsTask` |
| G01 | `CalendarTaskWork` | 0x24 | `validateSkipTarget` | `advanceTime` |
| G03 | types (src/datCalendar.c) | - | `CalendarConfirmWork`, `CalendarMoonWork`, `CalendarTransitionWork`, `CalendarRecoveredColdWork`, `CalendarTransitionMessageWork`, `CalendarXWork` | `CalendarDayPartsWork`, `CalendarTimeChgWork`, `CalendarTime25ChgWork`, `CalendarConditionHelpWork`, `CalendarGojituDayPartsWork`, `CalendarDayPartsPosWork` |
| G03 | `CalendarTimeChgWork` | 0x18 / 0x1c | `transitionTask` / `eventTask` | `time25Task` / `conditionHelpTask` |
| G03 | `CalendarDateTransitionWork` | 0x18 | `eventTask` | `conditionHelpTask` |
| G04 | `NowLoadingWork` (was `CalendarSkipDrawWork`) | 0x0c / 0x10 | `angle` / `scaleAngle` | `spinPhase` / `tilt` (swap, one pass) |
| G04 | `FldRootWork` | 0x44 | `calendarTask` | `nowLoadingTask` (7 uses; the header comment names the NOW LOADING icon task) |
| G05 | `CalendarMoveSpriteWork` | 0x0c | `textureState` | `texture` |
| G06 | `ComuTimerSeqReq` and the other views | 0x14 | `unk_14` / `eventParam2` / `field14` | `subVariantId` |
| G06 | `ComuSasoiTimeEvent` -> `ComuClassEvent` | 0x04 | `evening` | `afternoon` (0 = the morning period, nonzero = afternoon) |
| G06 | `ComuTable` | 0x660 / 0x664 | `timeEvents` / `timeEventCount` | `classEvents` / `classEventCount` (the row's note) |
| G07 | data 007cdff8 (f32) | - | `gp0xffffb308` (`CLND_CALENDAR_X`) | `sClndDayPartsOffsetX` |
| G07 | data 007ce004 (`KwlnTask*`) | - | `uGpffffb314` | `sGameClearDrawTask` |

### Header comments (G08)

72 comments, the review's final texts (6 corrected for content by the reviewer: 0017f8d0, 00181010, 003c09a0, 001875f0, 003c1ab0, 003c1d20; 0017db40 wording only): 54 in `datCalendar.c`, 18 in `comuTimerSequence.c`. Each one sits above the
`// FUN_xxxxxxxx` marker (below any `#pragma` / measured note), wrapped at 118 columns, `' // '` in the list = a second paragraph of the same comment. I read `comuTimerCreateProcessTask`'s comment against the body (the case
table of the slots, the holiday tests, the Saturday afternoon skip) and the `evening` / `afternoon` and `condition` wording against `comuTimerFindClassEvent` / `clndIsDateConditionMet`: they agree; I did not re-derive the disc facts
the review reproduced.

## Method

- **Functions**: `tools/rename.py` with `--no-unit-check` from plans made by <worktree> (one JSON per group and defining file; entries with `old` for the five `clnd<addr>` spellings and for `datRollRank` /
  `gDatRankRollRows`), then the unit verify on epyc before each commit (`ep.sh v`: the diff against HEAD synced to `~/p3decomp/w3c`, `tools/verify.py` of the touched units, status compared with `merged554.json`:
  every group status-identical, `cmp_nv.py`). **A slip, repaired**: `ep.sh v` syncs only the diff against HEAD, so after a commit the epyc checkout must be reset first (`ep.sh reset`); the G02 unit check ran on a half-stale tree,
  was repeated on the reset tree (2,143 functions, status-identical) and the full verify at the tip is the final witness.
- **Fields**: the libclang scoped renamer of the other batches (`f1_scan.py` / `f1_apply.py`, struct-scoped, spelling locations, both `NON_MATCHING` arms; one scan per group on the tree after that group's function renames).
  Types, enumerator and the `DatRankRollRow` family: `tokren.py` (identifier tokens in src / include code and comments, `--config`, `--docs`). Parameters of `nowLoadingDrawIcon`, the `field14` chain and the
  prototype of `clndDrawDayChgYearAndMonth` by small exact-text edits (`edlib.py`: single occurrence, file EOL kept).
- **Data**: `rename_data.py` for 007ce004, by hand for 007cdff8 (above).
- **Comments**: `cmt_apply3.py` (the w2 `cmt_apply.py` with the list's columns): insertion above the marker, line endings kept.
- **History**: the branch was rewritten twice, both times before the final gates: G06 lost the `FUN_003c23f0` row (fixup + autosquash, two trivial `name_sources.txt` conflicts at the end of the file: the G07 lines), and G03
  took the `CLND_DAYPARTS_STATE_IDLE` fix (no conflict). The commits above are the rewritten ones.

## Gates (epyc `~/p3decomp/w3c`, tip `b342053485`; run 19:38:31-20:06:26 UTC, `gates.out` in the evidence folder)

| gate | result |
| --- | --- |
| full `tools/verify.py` vs the baseline report | `first-party functions scanned: 8245`, `MATCH 8238 (99.9%)`, `NONMATCHING 7`, `COMPILE_ERROR=0`; `14049 14049 differences: []` (status-identical) |
| `reloc_audit --gate` | rc=0, "0 functions reference at least one call target that is not the address retail calls" |
| `name_audit --gate` (truth gate) | rc=0, "name truth gate: no finding beyond the baseline (79 on the debt list)" (unchanged; the Persona 4 checkout is not mounted in the container: p4-body / p4-weak skipped, as in the other batches' epyc runs) |
| `name_dupes --gate` | rc=0, "every registered address has one name" |
| `return_audit --gate` | rc=0, "2907 finding(s): 152 hard (9 first-party, 143 third-party), 0 new, 0 allowlist/baseline problem(s)" |
| `defuse_check --gate` | rc=0, "conflicts: 0 \| sites: 0 \| allowed: 33 \| stale: 0" |
| `ninja protos lint literals data reloc defuse` | rc=0 (`decomp_lint: 548 files, 0 findings`) |
| `proto_conflicts --gate --lint` | rc=0 |
| `eol_check d2da04afe0` | "53 changed file(s); 0 with a wrong line ending" |
| `plausibility_audit --gate --callcast --unions --unions2 --puns --launder --pragmas --rwslots --argcast` | rc=0, every findings |
| `ninja readability` / `readability.py --gate` | rc=0, "no count above the baseline" (`btlEffect.c magic_key 33 > 32` is the area warning that exists without this batch). The first run of the gates failed here (`magic_site 26139 > 26138`, above); the baseline was then lowered with `--update --write-docs` (commit `b342053485`: `fn_placeholder` 3,614 -> 3,548, `fn_addr_named` 379 -> 374, `fn_ph_refs` 14,649 -> 14,469, `fn_nocomment` 1,668 -> 1,599, `field_unk_touched` 533 -> 530, `field_unk_untouched` 1,528 -> 1,527, `data_placeholder` 381 -> 378, `data_ph_refs` 775 -> 749, `prov_upstream_unreviewed` 1,271 -> 1,266) and the gate re-run on it: rc=0 twice |
| `pytest -q tests` | 1256 passed, 4 skipped, 12 subtests passed in 366.96s |
| `configure.py --force-split` + `ninja` | rc=0, `SLUS_216.21 sha1: 3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb  OK`, `check config/checksum.sha1` ran |
| `link_report` vs the report (`linked_report.base554.json`, taken from the build) | scalar fields equal: True; `linked_functions 9396 9396`; same addresses and files linked: True; name fields that differ 72 (the renamed linked functions); `plan_sha1` differs (it hashes names) |
| `progress.py --check-dir progress` | "game code 99.79% (8,238 of 8,245 functions, 3,525,924 of 3,533,252 bytes), whole executable 74.80%, 8,241 essential functions linked from C" (unchanged) |

## Orpheus references (`git grep` in Orpheus `origin/main` `3526c9b`, excluding `parked/p4` and the decomp submodule: `orpheus_refs.txt`)

- the old names (the `clnd<addr>` spellings, `datRollRank`, `gDatRankRollRows`, `DatRankRollRow`, `CLND_CALENDAR_X`, `gp0xffffb308`, `uGpffffb314`, the six local type names, `ComuSasoiTimeEvent`): **3 hits in 1 file**, the spellings
  `clnd00184d90` / `clnd00187df0` / `clnd00187ea0` in `tools/p3/data/twinmap.tsv` (lines 491, 1321, 9159);
- the field spellings: `->validateSkipTarget` in `docs/decomp_followups.md:583` and `docs/p3/bug-classes.md:207,212` (prose); the generic words (`event`, `unk_14`, `angle`, `evening`, ...) match other structs, none is these
  fields except `config/mirror_zero_init.txt:313-314` / `docs/p3/bug-classes.md:878` (`->unk_14`, not checked against `ComuTimerSeqReq`);
- the `func_` / `FUN_` spellings of the 71 renamed addresses: 21 hits in 13 files (`UPSTREAM.md`, `config/port0_views.tsv`, `config/uninit_expected.txt`, `docs/decomp_followups.md`, `docs/p3/bug-classes.md`,
  `docs/p3/override-worklist.md`, `docs/retail_untaken_paths.md`, `overrides/004920a0.c`, `tools/mipsdiff/cases.py`, `tools/mipsdiff/sigs.txt`, `tools/p3/audit_returns.py`, `tools/p3/data/override_map.tsv`,
  `tools/p3/routes/README.md`): placeholder names of the decomp as Orpheus pinned it; they follow when the submodule pin moves to this branch's merge.

## Left behind

<worktree> (gates.out, gates_run1.out, orpheus_refs.txt, RESUME.md): cited evidence. The plans and scripts (`ep.sh`, `gates.sh`, `mkplan.py`, `cmt_apply3.py`, the scoped field renamer, `orpheus_grep3.py`) are copied to <worktree>; the scratch dir <worktree> (with the two
readability raw files), the epyc checkout `~/p3decomp/w3c` and the local are removed after the final push (the branch stays in the repo and on `history`).

# Recovery inventory 51: enums-3: the reviewed enum proposals of waves 2 and 3 applied

(from `p3fes-complete` `5a63df4bae` =; status reference `build/base556.json`: 14,049 functions, 8,238 MATCH + 7
NONMATCHING of 8,245 first-party). Nothing is merged or published. Third enums batch: `recovery-inventory-41.md` / `recovery-inventory-45.md` have the method
(`tools/enum_sites.py` rule table, replacement by value only where the site really is that kind, evidence per rule).

Inputs (the reviewed proposals): `w2-fclcomb-enums.tsv` (145 rows) with the ENUM section of `w2rev-fclcomb.tsv`; `w3-cal-enums.tsv` (35 rows)
with `w3rev-cal.tsv`; `w3-social-enums.tsv` (29) + `w3-social-flags.tsv` (8) with `w3rev-social.tsv`; the enum rows of `wrong-existing-names.tsv`
(`CLNDTASK_STATE_SKIP` -> `_ADVANCE_TIME` high, `CALENDAR_TIME_NULL` -> `_SOUCHOU` medium; the three fusion rows were already applied by `w2-fclcomb`
G11: `FLG_FUSION_HEART_ITEM_EXPLAINED`, `sFclCombineArrivalMessageIds`, `itemId == 6`). Every row the reviewers accepted was applied except the ones
listed under "Differences from the review" and "What stays numeric". `w3-social` had already applied `SflSuit` (its E1 commit), so that enum is not touched here.

## What exists now

* `include/Event/Fcl/fclCombineIds.h` (new): `FclCombineMessage` (the record indices of `msg_combine.bmd`: 0, 2..20, arrival lines 21..58, `HELP_0..8` 59..67,
  `LINK_PROMPT_LV1..10` 68..77, `_NONE` 78), `FclCombineSpread`, `FclCombineMenuEntry`, `FclCombineFuseResult`, `FclCombineNodeKind`, `FclPanelPhase`,
  `FclPanelNodePhase`, `FclCombineSpreadState` (1..39), `FclCombineState` (1..17) and the flag-bit macros `FCL_LIST_*`, `FCL_CONFIRM_*`, `FCL_COMBINE_MAIN_*`
  (the review's rename of `FCL_BANK_*`: the screen's work is `FclCombineMain`), `FCL_RESULT_*`, `FCL_SESSION_*`. Included by `fclCombineTypes.h`; the field
  comments of `FclList`, `FclSelection`, `FclCombineResult`, `FclCombineMain`, `FclCombineSpreadWork`, `FclPanelNode` name the type of their word
  (`FclCombineResult::flags` said "4: skill-inheriting fusion"; the review's reading is "special-recipe result" and the comment now agrees).
* `include/datCalendar.h`: `CALENDAR_TIME_NULL` -> `CALENDAR_TIME_SOUCHOU`; `CalendarTaskState` renames `_SKIP` -> `_ADVANCE_TIME` (22), `_DEBUG_WAIT_CLOSE` ->
  `_START` (3), `_APPLY_SKIP` -> `_AFTER_LOAD` (21), `_RESTART_SKIP` -> `_START_LOADED` (23), each with a comment; new `CalendarAigesState` (the Answer's calendar
  task). `include/datCalendarCondition.h`: `CalendarCondition`. `include/g_flags.h`: 14 flags (below).
* `include/Main/Social/sfl_ids.h` (new): `SflCardType`, `SflCardState`, `SflPanelMode`, `SflGroundMode`. `include/comuSasoiData.h`: `ComuEventKind`, `ComuEventState`.
* `tools/enum_sites.py`: 54 new rules (table below), 24 new families, two new finder kinds (`flagbits`: `x->flags & BIT` / `|= BIT` / `&= ~BIT` / the inverted mask
  `&= 0xfffeffff` -> `~NAME`; `ret`: `return N;` inside the named functions) and two rule options (`argpat`: a call argument must match a pattern; `usuffix`: `x = 4U` names
  the `4U`); `func=` / `recv=` scoping as before. `tests/test_enum_sites.py`: 5 new tests (31 in the file).
* `docs/naming.md` ("Unit-local ids"), `AGENTS.md` (tool row), this note.

## Counts

Net new uses of a name in `src/` against `5a63df4bae` (`tools/enum_sites.py --report 5a63df4bae`; added minus removed identifier occurrences of `git diff -U0`): **1,026**.

| family | net new uses | enum / macros |
| --- | ---: | --- |
| fclpanel | 283 | `FclPanelPhase` (`FCL_PANEL_ENTER` / `_EXIT`): third argument of `fclCombineListStartPanel` / `fclCombinePlayScreenPanel` / `fclCombineListPlayPanelGroup`, the `phase == 0` tests, the `FCL_BANK_APPLY_MOTION` side argument |
| fclspreadstate | 86 | `FclCombineSpreadState`: the 39 case labels and 47 stores of `fclCombineSpreadNodeUpdate` |
| caltime | 68 | `CalendarTime`: the HUD draw switches, `(time - CALENDAR_TIME_MORNING) < 4`, the Gojitsu dates, `comuTimerCreateProcessTask`'s switch (incl. the 8 uses of the renamed `SOUCHOU`) |
| sflgroundmode | 61 | `SflGroundMode`: 55 case labels / tests of `sfl_ground.c`, 6 stores |
| comukind | 58 | `ComuEventKind`: 35 in `comuEventExecStep`, 8 `FUN_003be2a0` case labels, 12 for the ladder results of `FUN_003bded0` / `FUN_003be8e0`, 3 invitation calls |
| fcllist | 50 | `FCL_LIST_*` (`FclList::flags`) in the picker's functions |
| flag | 39 | `FLG_CLND_*`, `FLG_COMU_*`, `FLG_NOW_LOADING_HIDDEN` at the flag API (32 sites) + 3 bank sites |
| fclstate | 38 | `FclCombineState`: 17 case labels, 21 stores of `fclCombineUpdateSequence` |
| moonphase | 36 | `MoonPhases` in `clndDrawMoonPhase` (35 case labels / tests, one bound) and the glow test of `clndDrawDayParts` |
| fclspread | 31 | `FclCombineSpread` (17 compares / case labels, 6 bounds, 2 calls, the `for (spread = 2; ...)` loop, the `spreads[]` / `choices[]` initialisers) |
| sflcardtype | 31 | `SflCardType` (`header.type` switches and stores of sfl_card.c, sfl_result.c, sfl_root.c, br_root.c) |
| fclmsg | 27 | `FclCombineMessage`: 15 `FUN_003c7430` / `FUN_003c74e0` calls, the greeting `notice` local, the Social Link prompt table |
| fclnodephase | 23 | `FclPanelNodePhase`: `fclPanelStreamStepNode`'s switch and the panel starters' stores |
| comustate | 23 | `ComuEventState` in `comuEventExecStep` |
| aigesstate | 23 | `CalendarAigesState`: 9 case labels, 10 stores, 3 in `func_0017f8d0` / `clndReqStop` |
| fclnode | 18 | `FclCombineNodeKind`: 4 `FUN_003c5240` ids and the 14 `nodes[kind - 1]` indices |
| fclfuse | 17 | `FclCombineFuseResult`: the returns and tests of `fclCombineFuseNormal` / `Triangle` / `Fuse` / `BuildResult` |
| fclmenu | 16 | `FclCombineMenuEntry`: the ROOT result switch, the `choices[]` initialiser |
| calcond | 16 | `CalendarCondition`: `clndIsDateConditionMet`'s switch (10), the six `100` holiday tests |
| fclmain | 15 | `FCL_COMBINE_MAIN_*` |
| sflcardstate | 14 | `SflCardState` (8 tests, 6 stores) |
| sflpanelmode | 13 | `SflPanelMode` |
| fclconfirm | 12 | `FCL_CONFIRM_*` |
| hpad | 12 | `HPAD_BTN_*`: the calendar's debug date browser and the Answer's sequence browser |
| fclsession | 7 | `FCL_SESSION_*` |
| calmonth | 5 | `CALENDAR_MONTH_MARCH` / `_APRIL` in `clndDrawGojituDayParts` |
| fclresult | 4 | `FCL_RESULT_*` |

| module (`src/`) | net new uses |
| --- | ---: |
| Event (Fcl) | 627 |
| datCalendar.c | 160 |
| Main (Social, Battle/Result) | 120 |
| comuEventExec.c | 66 |
| comuTimerSequence.c | 21 |
| Scene (`mt_sceneFunc.c`) | 20 |
| Kernel, Kosaka | 4 + 4 |
| comuSasoi.c, Camp | 3 + 1 |

Readability ratchet (`ninja readability`, then `readability.py --update --write-docs`): `magic_site` **26,138 -> 25,734** (-404), `magic_key` **1,712 -> 1,681** (-31).
Units: `datCalendar.c` 413 -> 295 sites (30 -> 20 keys), `comuTimerSequence.c` 103 -> 86 (3 -> 1), `comuEventExec.c` 46 -> 9, `sfl_ground.c` 115 -> 68,
`sfl_card.c` 146 -> 141, `sfl_panel.c` 42 -> 37, `br_root.c` 183 -> 180, `mt_sceneFunc.c` 59 -> 53, the fusion unit tree (`fclFacility.c`) 3,149 -> 2,991 (245 -> 233 keys).

## Flags named (`g_flags.h`)

| flag | name | confidence | evidence (what shows the meaning) |
| --- | --- | --- | --- |
| 0x98c | `FLG_COMU_MORNING_CLASS_DONE` | high | set after the morning class scene (`comuTimerStepClass`), tested at the afternoon period, cleared by `datSetDaysSinceApr5` at every day change (g_data.c) |
| 0xa00 | `FLG_CLND_SKIP_SOUCHOU_ACTION` | medium | `clndSouchouSeq` returns without an action while it is set; cleared by `clndResetDailyGuards`; writers are scripts |
| 0xa01 | `FLG_CLND_SKIP_EVENING_SEQ` | medium | `clndYoruSeq` skips its Siteibi event / timer process; cleared at the end of the slot and by `clndStartDay` |
| 0xa02 | `FLG_CLND_SKIP_LATE_NIGHT_SEQ` | medium | the same gate in `clndSinyaSeq` |
| 0xa03 | `FLG_CLND_DARK_HOUR_SEQ_ENABLED` | medium | `clnd25Seq` runs only when it is set and clears it first; `kwlnInitGameData` sets it at game start (kwln.c, twice) |
| 0xa14..0xa17 | `FLG_COMU_REQ_REVERSE_LINK` / `_REPAIR_` / `_BREAK_` / `_MEND_LINK` | medium | `comuEventExecStep` clears the four before a step and applies the raised ones after it (`datSetSocialLinkReversedFlag`, `FUN_00172200`); never raised in the recorded routes |
| 0x960 + link | `FLG_COMU_INVITED_BASE` (bank of 30) | medium | set at the end of an invitation record, cleared at the end of a rank-up record, required clear by `comuSasoiCanInvite` (3 sites now spell `FLG_COMU_INVITED_BASE + link`) |
| 0xbd4 | `FLG_CLND_EVENING_IN_ROOM` | medium | `comuTimerStepYoruEnterDorm`: set -> field 7 / 1 (the room), clear -> field 7 / 2 (the lounge); in the daily block 0xbd0..0xbff that `clndStartDay` clears |
| 0xbde | `FLG_CLND_MORNING_EVENT_321_DUE` | medium | `FUN_003c0b30` plays event 0x321 first when it is set; the comuTable flag changes set it on 25 dates (the review's gate-style spelling instead of `_SPECIAL_`) |
| 0x1420 | `FLG_CLND_HIDE_MOON_COUNTDOWN` | medium | `clndDrawDayParts` draws the days-until-full-moon digits only while it is clear; the comuTable flag changes set it once (3/3) |
| 0x1421 | `FLG_NOW_LOADING_HIDDEN` | medium | read by `nowLoadingDrawIcon`'s task; **written by two units**: the date HUD's day / time change animation (`clndUpdateDayPartsDrawTask`) and the Tartarus stratum transition (`k_dungeon.c`, 3 sites) |

## Site classes of this batch and their evidence

Sites = what the rule finds on the base tree (`enum_sites.py --src` over `git archive 5a63df4bae`). The full evidence text of each rule is in `tools/enum_sites.py`
(`python tools/enum_sites.py --rules`); the short form:

| rule | sites | evidence |
| --- | ---: | --- |
| `fclmsg-call` / `fclmsg-notice` | 15 / 1 | the argument of `FUN_003c7430` / `FUN_003c74e0` is a record index of the screen's message file; in the fusion units that file is `msg_combine.bmd`, decoded text and call sites agree (w2rev-fclcomb checked 19 id groups). Only the four fusion units: the same calls in the camp, the battle and the shops (~165 literal sites in 16 other files) open other files |
| `fclspread-call` / `-cmp` / `-bound` / `-assign` | 2 / 17 / 6 / 1 | ingredient count = spread + 2 (`counts[] = {2,3,4,5,6}`, `sFclRecipeSets[spread]`, K_Assert in `fclCombineFuseSpecial`); `>= 2` = the recipe-picker kinds |
| `fclmenu-switch` | 7 | the ROOT node's result is the entry id - 1 (retail labels NORMAL .. EXIT) |
| `fclfuse-ret` / `-cmp` / `-assign` | 12 / 4 / 1 | the three fuse functions' documented results 2 special / 1 ordinary / 0 impossible; `fclCombineBuildResult` tests `== 2` |
| `fclnode-call` | 4 | id of the node created for `gFclCombineContext` (descriptors LOAD / ROOT / SPREAD / HELP read from the ELF); the call on a resource context (`fclCombine.c:448`) is excluded by `argpat` |
| `fclpanel-call` / `-cmp` | 201 / 62 | the phase column of the preset tables (start record / end record) |
| `fclnodephase-cmp` / `-assign` | 7 / 16 | `fclPanelStreamStepNode`'s switch and the starters |
| `fclspreadstate-*` / `fclstate-*` | 39 + 47 / 17 + 21 | the two state machines, read against the code |
| `fcllist-bits` (+ `-deck`) / `fclconfirm-bits` / `fclresult-bits` (+ `-build`) / `fclmain-bits` (+ `-levelup`) / `fclsession-bits` | 47 (+3) / 12 / 2 (+2) / 13 (+2) / 7 | the flag words, scoped by receiver and function (`recv` / `func`) |
| `hpad-debug` | 12 | the SCE pad bits of `h_pad.h`; day -/+ 1 on left / right, week on up / down, time slot on L1 / R1, month on L2 / R2, cross confirms |
| `caltime-draw` / `-draw-sub` / `-work` / `-process` | 43 / 1 / 4 / 8 | the time slot parameters of the HUD draw functions, `work->time` next to `currentTime == CALENDAR_TIME_MORNING`, `comuTimerCreateProcessTask`'s switch (parameter `kind` -> `timeSlot`; its caller passes `datGetTime & 0xff`) |
| `calmonth-draw` | 5 | the Answer's dates 3/31, 4/1, 4/2 in `clndDrawGojituDayParts` |
| `moonphase-cmp` / `-bound` | 35 / 1 | `phase = daysMoonPhases[index]`; `MoonPhases` has exactly these values (full moon 14 on 4/9/2009) |
| `calcond-switch` / `-call` | 10 / 6 | the documented condition codes of `clndIsDateConditionMet` |
| `aiges-cmp` / `-assign` | 9 / 10 | `clndUpdateAigesCalendarTask`'s switch |
| `sflcardtype-cmp` / `-assign` | 28 / 3 | the retail debug strings sfl_root.c prints for `header.type` 0 / 1 / 2 and the three constructors |
| `sflcardstate-*`, `sflpanelmode-*`, `sflgroundmode-*` | 8 + 6, 9 + 4, 55 + 6 | each value is stored by one starter function |
| `comukind-cmp` / `-switch` / `-ret` / `-assign` / `-call` | 35 / 8 / 6 / 6 / 3 | the eight event bodies of `comuEventExecStep` / `FUN_003be2a0`, the ladder of `FUN_003bded0` / `FUN_003be8e0`, the invitation builders |
| `comustate-cmp` / `-assign` | 5 / 18 | the state word of `comuEventExecStep` (in-tree doc: 0 start, 1 choose the next step, 2 run it, 3 done) |
| `flag-call` (the new flags) | 32 | by value, as in enums-2 |

## Differences from the review (and why)

* **`FLG_CLND_HUD_ANIMATING` -> `FLG_NOW_LOADING_HIDDEN`.** The proposal claimed grade A ("both the writers and the reader are in the unit"). `k_dungeon.c` also sets and clears 0x1421
  around the Tartarus stratum transition (three sites), so the flag is not the calendar HUD's own. The name states the gate the reader shows.
* **`FLG_CLND_SPECIAL_MORNING_EVENT` -> `FLG_CLND_MORNING_EVENT_321_DUE`**, the gate-style spelling the review itself suggested ("'SPECIAL' is a story guess").
* **`phase < 15` in `clndDrawMoonPhase`** became `phase < MOON_PHASE_WANING_GIBBOUS_1` (value 15, the waxing half through the full moon). The proposal row said
  `MOON_PHASE_FULL_MOON`, which is 14: replacing 15 by it would change the value. The case labels of the switch (1..28) are all named, not only the four the row listed (same enum, same value).
* **`CLND_AIGES_STATE_PARK` = 3** was added: `func_0017f8d0`'s Answer branch writes it (and the review's note asked for the numbers `func_0017f8d0` / `clndReqStop` write into the Aiges
  task's state word to be named "in both enums or in neither"): both functions now write `CLND_AIGES_STATE_PARK` / `_STOP_DELAY` and compare with `_IDLE_AFTER_LOAD` in their Answer branches.
  The two Journey branches keep `CLNDTASK_STATE_*`. States 6 and 7 of the Aiges task do nothing and stay numbers.
* **`ComuEventState`** (the review's own suggestion, not a batch row) uses the words of the in-tree comment (`START`, `PICK_STEP`, `RUN_STEP`, `DONE`) instead of the suggested `NEXT_STEP` / `AWAIT_ANSWER`.
* **Evidence cells**: the five copy-pasted `FclCombineSpreadState` `_WAIT` rows were rewritten ("wait for the message window / the effect script"); `FCL_COMBINE_STATE_INIT` got its text.
* **Low rows applied with their confidence in the comment** (the reviews ACCEPTed them as proposals): `FCL_COMBINE_MSG_TALK_HEADER` (no site), `CLND_AIGES_STATE_WAIT_FIELD`, `_IDLE_AFTER_LOAD`, `_DEBUG_FADE_IN`,
  `SFL_CARD_STATE_EXIT`, `SFL_PANEL_MODE_GLOW_A` / `_GLOW_B` / `_IDLE`, `SFL_GROUND_MODE_RIBBONS_A` / `_B` / `_BACKDROP`, `COMU_EVENT_RANKUP_RECORD`, `_ROMANCE_STATUS`.
* **Not applied** (as the review said): `FLG_COMU_LUNCH_BLOCK_BASE` (0x990 + link), `FLG_COMU_INVITE_BLOCK_BASE` (0x9d0 + link) and 0x989 (setters not found: names would be guesses); the two
  Shuffle Time flags 0x1411 / 0x1416 the review pointed out are unnamed bare numbers in `sfl_root.c` / `br_root.c`.

## What stays numeric

| class | left | reason |
| --- | ---: | --- |
| panel groups / presets: `fclCombineListStartPanel(.., group, ..)` 71 calls, `fclCombinePlayScreenPanel(.., preset, ..)` 16, `fclCombineListPlayPanelGroup(.., group, ..)` 96 + its 75 case labels | ~250 | the review: the roles of the groups are only medium; no name was proposed |
| `FclCombineSpreadWork::resultPersona.flags` 4 / 8, `FclCombineResult::flags` 0x8 / 0x10, `FclSelection::flags |= 0x10` | 6 | persona flag bits and result bits no unit sets; no proposal |
| the HELP node's `work->flags` state (0..6), the confirm screen's `selection->state`, the list pickers' `state` | ~40 | not in the proposals |
| the greeting records chosen by `FUN_003f0830(7)` (18..20) and the arrival table `sFclCombineArrivalMessageIds` (21..58) | | values come from shop data / are a plain table of ids (the w2 apply decided "as numbers"); `choice == sizeof(FclPanelNode *)` in `fclCombineRootListNodeInit` is a codegen gate and stays |
| `FUN_003c7430` / `FUN_003c74e0` literals outside the fusion units | ~165 | other message files (camp, battle, shops, Shuffle Time, ending) |
| `FclBank*` identifiers (`FCL_BANK_*` macros of the motion table, `FclBankSlot`, ...) | | the review's EXTRA rows (name-only), outside the enum batch |
| `CLNDTASK_STATE_BEGIN_DAY_NN` (numbered states), Aiges states 6 and 7, the debug cursor states | | no meaning shown |
| flags 0xa04, 0x1411, 0x1416, the 0x990 / 0x9d0 banks, 0x989 | | see "Not applied" |
| `datCalendar.c` / `comuTimerSequence.c` magic sites (295 / 86 left of 413 / 103) | 381 | sprite / tile ids of the HUD draw code, frame counts and screen coordinates (no enum), the flag-change table rows, `clndIsDateConditionMet`'s `100 / 10` week arithmetic |
| `DatEquipment.rank` (0..4, 2 = ordinary), `func_00182810`'s result | | the review: no retail names for the five ranks |
| `kind` / `type` words of other units (`mt_evtCustomEvent.c` `FUN_003983e0` / the card effect, battle skill kinds) | | different meaning from `ComuEventKind`; the rule is scoped by file and function |

## Verification

* After every group: `tools/verify.py` on the touched units on epyc against `build/base556.json`: identical status (4 fusion units, then 9 calendar units, then 9 social units).
  One real mistake caught on the way: a `reset` of the epyc checkout is needed after each commit (`en3-ep.sh sync` only sends the diff to HEAD).
* Final gates on the tip `f22aefb611` (the commit after it is the baseline lowering and this note; <worktree> in the container; log
  <worktree>):

| gate | result |
| --- | --- |
| full `tools/verify.py` against the report | 14,049 functions, **0 differences**; 8,238 MATCH + 7 NONMATCHING of 8,245 first-party |
| `reloc_audit.py --gate` | rc 0: 0 functions reference a call target other than retail's |
| `name_audit.py --gate` / `name_dupes.py --gate` / `name_truth.py --gate` | rc 0 / 0 / 0 (77 on the debt list, none new) |
| `return_audit.py --gate`, `defuse_check.py --gate`, `proto_conflicts.py --gate --lint` | rc 0; 0 conflicts, 33 reviewed sites |
| `ninja protos lint literals data reloc defuse` | rc 0 (lint: 551 files, 0 findings) |
| `plausibility_audit.py --gate --callcast --unions --unions2 --puns --launder --pragmas --rwslots --argcast` | rc 0, every findings |
| `ninja readability` | rc 0; totals `magic_key` 1,681 < 1,712, `magic_site` 25,734 < 26,138 (baseline lowered); five unit-level warnings that existed before (`sfl_camera.c`, `sfl_cursor.c`, `sfl_ground.c`, `sfl_script.c` `unit_findings`, `btlEffect.c` `magic_key`) |
| `eol_check.py 5a63df4bae` | 32 changed files, 0 with a wrong line ending |
| `pytest -q tests` | 1,261 passed, 4 skipped (`tests/test_enum_sites.py`: 31 tests, 5 new) |
| `gen_game_ids.py --check` | rc 0 (run on the PC with the disc; no generated header changed) |
| `configure.py --force-split` + `ninja` | rc 0, image SHA-1 `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb` **OK**, loadable image `9203646d9aa48ff24eb4ba4b328b02df468a9483` OK |
| `link_report.py` | identical to: 251 units, 9,396 functions from C, 3,797 from retail bytes, 3 matched functions demoted by the link checks |
| `progress.py --check-dir` | game code 99.79% (8,238 of 8,245), whole executable 74.80% |

## Orpheus references

`git grep` in Orpheus `origin/main` (`cb628c5`, excluding `parked/`, `p4` and the decomp submodule) for the renamed enumerators (`CALENDAR_TIME_NULL`, `CLNDTASK_STATE_SKIP` /
`_DEBUG_WAIT_CLOSE` / `_APPLY_SKIP` / `_RESTART_SKIP`) and the `FclBank*` flag spellings: **0 hits**. `tools/p3/oracle/fields.json` keys flag names by number
(`2432` -> `FLG_COMU_EVENT_SET`, `5122` -> `FLG_CLND_MORNING_ROLL_DONE`, ...): the new flag names are additions, nothing there changes.

## Commits

* `22a4da6fd6` F1: the fusion screen's ids, states and flag bits (`fclCombineIds.h`, 27 rules, 4 units)
* `79089d3510` C1: calendar flags, `SOUCHOU`, `CalendarTaskState` renames, `CalendarAigesState`, `CalendarCondition`, `HPAD_BTN_*` / `CalendarTime` / `MoonPhases` rules
* `f908d20f13` S1: Shuffle Time and social link event enums (`sfl_ids.h`, `comuSasoiData.h`)
* `f22aefb611` tests for the new finders and headers, `naming.md`, `AGENTS.md`
* the readability baseline commit and this note

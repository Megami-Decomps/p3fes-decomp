# Recovery inventory 61: enums-5: the reviewed enum proposals of wave 5 (camp menu, message window and font engine, command lists / memory card / opening and ending)

(from `p3fes-complete` `2468e993c9` =; status reference `build/base566.json`: 14,049 functions, 8,238 MATCH + 7 NONMATCHING of 8,245 first-party). Nothing is merged or
published. Fifth enums batch: `recovery-inventory-41.md` .. `recovery-inventory-57.md` have the method (`tools/enum_sites.py` rule table, replacement by value only where the site really is that kind, evidence per rule).

Inputs (proposals + the reviewers' verdicts, <worktree>): `w5-camp-enums.tsv` (60 rows) + `w5rev-camp.tsv` (all 60 ACCEPT, "review only"); `w5-itf-enums.tsv` (162) + `w5rev-itf.tsv`
(136 ACCEPT, 26 DOWNGRADE: the 26 `FrFontTag` rows whose handler is still medium: an enum name may not be stronger than the function it mirrors); `w5-op-enums.tsv` (143 rows in 21 enums) + `w5rev-op.tsv` (no
per-row verdicts: the pattern-10 notes of the review: one wrong evidence text and three naming alignments). Every row was applied except the items under "Differences from the review". The wave-5 name
batches (`w5-camp`, `w5-op`, `w5-itf`) had already landed in, so the functions the evidence quotes carry their final names (`itfMesMngSetVariable`, `nmCmdListApplyRequests`, ...).

## What exists now

* `include/Camp/h_camp.h`: `CampMenuPage` (17 ids: the `command` of `h_campRequestRootMenuTransition` / `h_campRequestMenuTransition` / `FUN_00122710` and `CampMenuWork::page`). In the Camp unit
  (`src/Camp/_h_camp_system.c`, `_h_camp_fr_status.c`): `CampSystemRow` (6), `CampConfigRow` (the CONFIRM row 7), `CampFrStatusCommand` (-1, 1, 2, 3). `CampItemScreenState` and `CampSystemMenuState` renames (30,
  below). `docs/naming.md` has the paragraph.
* `include/nmCmdListIds.h` (new, included by `nmSequence.h`): the 20 `NMCMD_FLAG_*` / `NMCMD_REQUEST_*` bits of `NmManager::flags`, `NmCmdListFadeState` (6), `NmCmdListUpdateResult` (4). `include/nmMesWindow.h`:
  `NmMesWindowState` (4). `include/mc.h`: `McMessageId` (the 29 rows of `gMcMenuRows`); `src/mc.c`: `McOperation`, `McMessageKind`, `MC_WIN_*`. `src/Main/OpEd/`: `OpRootMode` (19), `OpRootMenuItem` (4),
  `OpRootGameItem` (2) in `op_root.c`; `OPWAIT_*`, `OPMENU_*`, `OpLogoPhase`, `EdScrollCommand` + `EDSCROLL_FLAG_*`, `EdSrMode` in their units; `include/Main/OpEd/op_fade_mid.h`: `BrpSeqState` (7),
  `BRPSEQ_FLAG_*` (9), `BrpSeqReward` (2); `include/Main/Battle/Data/datPersonaTypes.h`: `DatPersonaLearnType` (5).
* `include/itfMesIds.h` (new): `ItfMesWindowType` (8), `ItfPnlKind` (15 + `ITF_PNL_COUNT`), the five phase enums of `ItfMes::flags` with their masks (`ITF_MES_FRAME_PHASE_MASK` 0x300, `_CHOICE_FRAME_` 0xc00, `_LABEL_`
  0x3000, `_ROW_` 0x7, `_CHOICE_` 0x38), the 12 `ITF_MES_*` option bits (`ITF_MES_OUTSIDE_FLAG_MASK` = what outside callers may touch), `ItfMesRowState`, `ItfMesChoiceState`, `ItfMesVariableFormat` (10),
  `ItfMesClubId` (7 + `CLUB_COUNT`), `ItfMesFarewellVariant` (4). `include/frFontIds.h` (new): `FRFONT_STATE_*` (8), `FRFONT_GLYPH_*` (9), `FrFontEffect`, `FRFONT_ALIGN_*` (4), `FRFONT_TAG_TOKEN(units, tag)`,
  `FrFontWaitTag` (5 tokens), `FrFontTag` (the 74 command bytes 0x02 .. 0x4b; the comment of each names the handler of the retail table `0x6a2370` read by w5rev-itf).
* `tools/enum_sites.py`: 73 new rules, 35 new families, the `flagbits` finder reads receivers spelled through an accessor (`callchain`: `nmContextManager(ctx)->flags`) and the long spelling `x = x | BIT`,
  a `compose` option for flag families whose word is the OR of two or three named bits. `tests/test_enum_sites.py`: 2 new tests (35 in the file): the header shapes (`CampMenuPage` 0..16, `McMessageId` = 29 rows, `OpRootMode`
  0..18, the 74 tags contiguous, phase enums inside disjoint masks, option bits above the masks and inside the outside mask, the wait tokens are tags 0x14 / 0x15 / 0x46 / 0x47 / 0x17) and the finders.
* `docs/naming.md`, `AGENTS.md` (the tool row), this note.

## Counts

Uses of a new name in `src/` (every identifier occurrence outside its own definition line; the 30 renamed Camp enumerators are listed apart): **1,416 new uses + 103 renamed occurrences**.

| family | uses | enum / macros |
| --- | ---: | --- |
| campmenupage | 339 | `CampMenuPage`: the `command` of the three request functions (58), their `switch (command)` / `switch (secondary)` / current-page switches (47 + 73 + 160), the page reset (1) |
| frglyph | 140 | `FRFONT_GLYPH_*`: `frFontSetFlagBits` / `ClearFlagBits` arguments (116: the Set(1) / Clear(2) pairs of the battle menus and Shuffle Time), `gFrFontGlyphFlags` tests (8), the begin / end build idiom (8), `NO_VOICE` / `CHOICE_ACTION` pairs (8) |
| itfphase | 115 | the five phase enums and masks of `ItfMes::flags` (hand edits of `itfMesManager.c`: frame / label / choice frame / row / choice phases, the `0x203` / `0x803` composites, the `0x3300` tests of `nmCmdList.c` / `fclMisc.c`) |
| fralign | 102 | `FRFONT_ALIGN_*`: the `alignFlags` argument of `frFontDrawText` / `Spaced` / `WidthScaled` (88: 0x10 and 0x18) and the three functions' own tests (12) |
| nmcmdflag | 77 | `NMCMD_FLAG_*` / `NMCMD_REQUEST_*`: `mgr->flags` (50), `nmContextManager(ctx)->flags` (8), the `flags` locals (14), `nmCmdListAddFlags` (2), the three `flags | REQUEST` forms (hand) |
| itfmesflag | 72 | `ITF_MES_*` option bits: `object->flags` (26 + 4 locals), `itfMesMngSetFlagBits` / `ClearFlagBits` / `nmMesWindow*CurrentMesFlags` arguments (41) |
| itfwindow | 61 | `ItfMesWindowType`: `itfMesMngChangeWindowType` / `ApplyWindowPreset` / `itfMesBoxSetType` arguments (25), `object->type` tests and switches (35), the initial type (1) |
| oproot | 51 | `OpRootMode`: the 19 cases and tests (22) and the stores (25), `OPROOT_ITEM_*` / `OPROOT_GAME_JOURNEY` case labels (5, hand) |
| itfvar | 47 | `ItfMesVariableFormat`: the `format` argument of `itfMesMngSetVariable` / `nmMesWindowSetCurrentValue` (37) and `itfMesMngSetVariable`'s switch (10) |
| mcmsg | 39 | `McMessageId`: `mcShowMessage` (the window itself 28, `datCalendar.c` 6, `h_fileSetup.c` 5) |
| brpflag / brpstate / brpreward | 36 / 23 / 4 | `BRPSEQ_FLAG_*` (36), `BrpSeqState` (`work->state` 15 + `brpSeqNextStage`'s local 8), `BrpSeqReward` |
| mcwin / mcop / mcmsgkind | 22 / 12 / 7 | `MC_WIN_*` (21 + `mcIsSaveCompleted`), `McOperation` (the four `mcStartOperation` calls and the two switches), `McMessageKind` |
| opwait / opmenu / oplogo | 21 / 18 / 12 | `OPWAIT_*`, `OPMENU_*`, `OpLogoPhase` |
| frstate | 20 | `FRFONT_STATE_*`: `gFrFontStateFlags` (9), `frFontMaskFlags` arguments (6), the row and local copies in `itfMesBuildPageText` (2) |
| itfpnl | 19 | `ItfPnlKind`: `itfPnlRegist2` (8 calls, 9 cases, the bound), the assist frame test (1) |
| nmcmdupdate / nmcmdstate / nmmeswin | 18 / 13 / 14 | `NMCMD_UPDATE_*` (the callers' `== 3` / `== 2`, the function's own results), `NMCMD_STATE_*`, `NMMESWIN_*` |
| itfchoicestate / itfrowstate | 16 / 13 | `ItfMesChoiceState`, `ItfMesRowState` (incl. the -1 / -2 forms, hand) |
| campfrcmd / campsystemrow / campconfigrow | 16 / 15 / 10 | `CampFrStatusCommand` (11 + the -1 forms), `CampSystemRow` (the root switch, the wrap-around, the Answer's start row), `CAMP_CONFIG_ROW_CONFIRM` |
| personalearn / edscroll* / edsrmode | 16 / 13 / 7 | `PERSONA_LEARN_*` (brp_seq.c 15 + the result screen 1), `EdScrollCommand` + flags, `EdSrMode` |
| frwait / freffect / frtag / itfclub | 12 / 3 / 7 / 1 | the wait tokens of the line loops, `FrFontEffect` (shake in the intensity step, fade out in `frFontFadeNodes`), `FRFONT_TAG_TOKEN(..)` arguments and the three end tags of `frFontRunTag`, `CLUB_COUNT` |
| renamed | 103 | `CampItemScreenState` (31 occurrences of 10 names, `_h_camp_comu.c`), `CampSystemMenuState` (72 occurrences of 20 names, `_h_camp_system.c`) |

| module (`src/`) | uses |
| --- | ---: |
| Camp: `h_camp.c` 297, `_h_camp_system.c` 148, `_h_camp_comu.c` 109, `_h_camp_status.c` 31, `_h_camp_fr_status.c` 26, `_h_camp_persona.c` 1 | 612 |
| Main/OpEd (`op_root.c`, `op_menu.c`, `op_wait.c`, `op_logo.c`, `brp_seq.c`, `ed_scroll.c`, `ed_sr.c`) | 209 |
| `itfMesManager.c` 273, `itfPanel.c` 20, `_frFont.c` 24, `_frFontEx.c` 24, `frTagTable.c` 8 | 349 |
| `nmCmdList.c` 119, `nmSequence.c` 4, `mc.c` 68 | 191 |
| Main/Battle (`bcm_main.c` 56 and the other menu units: the Set / Clear glyph flag pairs; `br_root.c`, `bpe_main.c`, `br_panel.c`, `br_hero.c`, `brp_param.c`) | 108 |
| Event (`Fcl/fclShopMisc.c`, `fclCombine*.c`, `fclMisc.c`, `fclShop.c`, `mt_evtMessage.c`, `mt_evtCustomEvent.c`) | 70 |
| Main/Social, `datCalendar.c`, `Kernel/h_fileSetup.c`, `Script/*`, `h_permixefc.c` | 40 |

(`tools/enum_sites.py --report 2468e993c9` counts 1,359 net new uses in `src/`: it also counts the definitions of the unit-local enums that live in `.c` files.)

## Site classes of this batch and their evidence

The full evidence text of each rule is in `tools/enum_sites.py` (`python tools/enum_sites.py --rules`); the short form:

| rule | sites | evidence |
| --- | ---: | --- |
| `campmenupage-call` / `-command` / `-current` / `-panel` / `-reset` | 58 / 47 / 73 / 160 / 1 | the argument of the three request functions is the page to open; the (target, current) pairs of exactly these 17 ids select the transition animation files (w5rev-camp checked the dispatch table); `work->page` / the panel word at +0xc hold the current page, each request stores `= command` last |
| `campsystemrow-*` / `campconfigrow-*` | 15 / 10 | the root `switch (work->selectedRow)` maps each row to the state it enters (the evidence of the rename rows); `configRow == 7` is the CONFIRM branch, rows 0..6 index `optionValues[]` and the seven `FLG_OPT_*` flags |
| `campfrcmd-*` | 11 | the pad mapping of `h_campFrStatusUpdatePartyStatusDrawTask` state 3 / `h_campFrStatusUpdatePersonaDrawTask` and the root's case 2 / 3 acting on the same values (the -1 forms and the root's `== -1` by hand) |
| `nmcmdflag-*`, `nmcmdstate-*` | 74 + 13 | each bit's setter and reader is a function of `nmCmdList.c` (the header's per-bit comments); every `nmCmdListCreate` caller passes creation flags 0, so a list is never modal and `NMCMD_FLAG_MODAL` is never set |
| `nmcmdupdate-getcmp` | 10 | the callers of `nmCmdListUpdate` (the Fcl shop, the Velvet Room pickers) test 2 / 3, never a node id: all of them are non-modal lists |
| `nmmeswin-*` | 14 | the switch of `nmMesWindowUpdateCurrent` and the stores of the request / open / close functions |
| `mcmsg-call`, `mcop-*`, `mcmsgkind-*`, `mcwin-bits` | 39, 12, 7, 21 | `gMcMenuRows` (29 rows, read from the executable by w5rev-op) indexes the messages; the window's operations and flag bits are set and read in `mc.c` (scoped by function) |
| `oproot-*`, `opwait-*`, `opmenu-*`, `oplogo-*`, `edscroll*`, `edsrmode-*` | 47, 20, 16, 12, 13, 7 | the machines of the opening / ending units, each state or bit read against the code that stores it (w5rev-op re-read all 19 `OpRootMode` cases; the `title=N` atom of the state logs is `OpRootWork::mode`) |
| `brpstate-*`, `brpflag-bits`, `brpreward-*`, `personalearn-*` | 23, 36, 4, 16 | `brpSeqUpdate` / `brpSeqNextStage` and the walkers of the learn table (types 0 end, 1 skill, 4 birth reward marker; 2 and 3 assert) |
| `itfwindow-*`, `itfpnl-*` | 61, 19 | `itfMesMngApplyWindowPreset` (types 4..7), `itfMesCreateWindowFrame` (type -> frame kind), `itfMesBoxSetType`; `itfPnlRegist2` and its kind tables |
| `itfmesflag-*`, `itfrowstate-*`, `itfchoicestate-*`, `itfvar-*` | 72, 13, 16, 47 | the option bits and states read in `itfMesManager.c`; `itfMesMngSetVariable`'s `switch (format)`; the format column of every caller |
| `frstate-*`, `frglyph-*`, `fralign-*`, `freffect-*`, `frwait-cmp` | 20, 140, 102, 3, 12 | the tag handlers set / test the state bits, the text builders the glyph bits, `_frFontEx.c`'s three draw functions the alignment bits; the line loops switch on the wait tokens |

## Differences from the review (and why)

* **`MC_MSG_BLANK_22 .. _27` -> `MC_MSG_NOTICE_22 .. _27`** (low). The proposal called rows 22..27 "blank rows whose label strings are all empty" and said no code shows one. The retail table (re-read from the executable
  for this batch) has non-empty rows there (3 to 5 lines of Japanese text, kind 0, each mentioning "PlayStation 2"), and `h_fileSetup.c`'s save task shows rows 22, 24, 26 and 27 (`mcShowMessage(work->handle, 0x16 / 0x18 / 0x1a / 0x1b)`).
* **`ItfMesRowState` uses `ITF_MES_ROWSTATE_*`**: the proposal's `ITF_MES_ROW_IDLE` for state 0 is also `ItfMesRowPhase`'s name for phase 0 (two enumerators of one name cannot exist).
* **`ITF_MES_WINDOW_DEFAULT (0, 1)`** is two enumerators (`_DEFAULT` = 0, `_DEFAULT_1` = 1: both low). **Additions** with the same evidence as their enum: `ITF_PNL_COUNT` (15: `itfPnlRegist2`'s assert), `CLUB_COUNT` (7:
  `itfMesCmdInsertClubName`'s assert), the five phase masks and `ITF_MES_OUTSIDE_FLAG_MASK` (the `0xffff0000` of `itfMesMngSetFlagBits`), `FRFONT_TAG_TOKEN`.
* **Review corrections of w5rev-op applied**: `MC_MSG_LOAD_PROMPT` defaults to Yes (its `info` is 0x2, the rows with 0x10002 default to No); `BRPSEQ_FLAG_PANEL_INTRO` -> `BRPSEQ_FLAG_PORTRAIT_PENDING` (medium: it is cleared once the portrait finished loading;
  `brpSeqIsPortraitPending` reads it); `NMCMD_FLAG_DRAW_ITEMS` ("has been opened" would be truer, medium kept) and `NMCMD_FLAG_OWNER_DRAWS` (set for every list, cleared by nobody) carry the review's wording.
  The `OpRootMode` "state line" row is documentation of the `title=N` atom, not an enumerator (it is in the enum comment).
* **The 26 downgraded `FrFontTag` rows are applied at medium** (the comment of each says `medium: handler FUN_...`): the names are the proposals the review accepted; the handler function of each is still unnamed in the tree (the w5-itf batch applied the HIGH names only),
  so the comment gives its address.
* **The kind enums that name a code path keep the evidence of the proposal's frame-kind note**: kinds 0, 3, 4, 6, 8, 9 draw (the proposal report said they draw nothing); only 1, 2, 5, 7 and 14 draw nothing.
* **`h_campFrStatusUpdatePersonaDrawTask`'s header comment** said "switch member (1) or page (2/3)": the root treats 1 as the page swap and 2 / 3 as next / previous member (the review's mechanical check); the comment now says so.
* **Not applied from the camp rows**: `EQUIPMENT_TYPE_*` in the camp lists (the 21-category loops `category < 0x15`: the row proposes a count constant but names none) and the key-item flag base `id - 0x1188` (no name in `g_flags.h`: the row says to replace once it has one);
  `0x1408` (the end of the key item loop is 5128, one before `KEYITEM_END`) stays a number.

## What the code showed on the way

* **No command list is modal.** All 19 `nmCmdListCreate` callers pass creation flags 0 (the flag would open the list itself and make `nmCmdListUpdate` return the confirmed node id), so the `== 2` / `== 3` tests of the shop and the Velvet Room
  are safe to name; `FUN_003c6f50` is the "close and finish" request (`NMCMD_REQUEST_FINISH | NMCMD_REQUEST_CLOSE`).
* **`CampMenuPage` has two "current page" words with other names**: `h_campRequestMenuTransition` reads the page at +0xc through `CampMenuWork::timer`, `FUN_00122710` through `CampPanelTransitionWork::unused_0c` (the tasks have the page word at the same offset;
  the types are the Camp unit's old guesses). Both switches use the page ids.
* **`ItfMes::flags` is five phase fields and the option bits in one word**: the composite stores of `itfMesUpdateFrames` (`phase & 0xfffffcf8 | 0x203`, `| 0x803`) are `& ~(frame mask | row mask) | (frame OPEN | row REVEALING)`.
* **Message tag tokens** are `0xf000 | units << 8 | tag`: `frFontRunTagInText(.., 0xf248)` runs tag 0x48 (`FRFONT_TAG_PLAY_VOICE`), `0xf349` tag 0x49, `0xf340` tag 0x40, `0xf541` tag 0x41; `frFontRunTag`'s end tests `0xf104 / 0xf110 / 0xf131` are tags 0x04, 0x10, 0x31.
  One mistake of the first hand edit (tag 0x4a instead of 0x48) was caught by `verify.py` (`ori $a2, $zero, 0xF24A` against retail's 0xF248).
* **`alignFlags` has a fifth bit**: the callers of `frFontDrawText` pass 0x11 three times and the three functions test `alignFlags & 0xb` (bit 0 included); no proposal names bit 0, so `0x11` and `0xb` stay numeric.
* The `Set(1) / Clear(2)` pairs around the battle menus' text (116 sites) are "proportional on, fixed pitch off": `FRFONT_GLYPH_FIXED_PITCH` has low confidence in the header (no reader of the bit was found).

## What stays numeric

| class | left | reason |
| --- | ---: | --- |
| `CampSystemMenuWork::configRow` 0 (the first option row) | 8 | an index into `optionValues[]`, not a named row |
| key-item flag base `0x1188`, loop end `0x1408`, the 21 equipment category loops | ~6 | no name proposed / no `g_flags.h` name |
| `nmCmdListGetDisplayState` values (1 / 0xc / 0x14 / 2) and the `nmCmdListGetStatus` masks (5, 1, 0x40000000) | 26 call sites | display states of a list, no proposal |
| `nmMesWindowCurrentOpenState == 0` / `!nmMesWindowCurrentOpenState` | 85 | 0 also means "no window" and "printed while paused": it is not `NMMESWIN_CLOSED` alone |
| `nmCmdListCreate`'s creation flags (`flags & 1`: opens modal) | 1 | no proposal |
| `OpRootWork::flags` (1 running, 2 / 4 tasks, 8 key held), `OpWaitWork::mode`, `McNodeWork::flags` | | not in the proposals |
| `OpRootWork::selectedItem` cursor arithmetic (`> 0`, `< 3`, `= 3`) | ~20 | item counts, not item ids; only the two action switches name the rows |
| `ItfMesVariableFormat` 1, 2, 10 .. 15 (the default branch) | 8 | no meaning shown |
| `row->state < 0` / `selection->state < 0` (done or closing) | ~6 | a range test over two names |
| `frFontDrawText` `alignFlags` 0x11 and the `& 0xb` mask | 6 | bit 0 has no name |
| `gFrFontStateFlags &= ~0xff / ~0x3f` | 2 | "all bits": a mask, not a list of names |
| `command` bounds of `frFontBuildText` (`< 2`, `> 0x4c`), `FrFontEffect` arguments of the list builders | | no proposal |
| `ItfMesFarewellVariant` and `ItfMesClubId` values at their users (`func_0016e190`'s results, `FUN_003ae420`'s `< 4` bound) | | the sites compare no literal; only `CLUB_COUNT` is used |
| `BrpSeqWork::flags` bit 2 (`BRPSEQ_FLAG_UNUSED_2`) and `PERSONA_LEARN_UNUSED_2 / _3` | 3 | the names say they are never set / only assert |

## Verification

* After each group: full `tools/verify.py` on epyc against `build/base566.json`, with the epyc checkout reset to the committed tip first (`en5-ep.sh reset`; `sync` only sends the diff to HEAD): C1, O1 and the first ITF pass 14,049 functions, 0 differences; the
  ITF hand edits: one difference (the 0x4a / 0x48 tag above), fixed with `fnalign.py`, then 0 differences.
* Final gates on the tip before the baseline commit (`6240315953`; log <worktree>; <worktree> in the `p3decomp-ci` container, the same list as enums-4):

| gate | result |
| --- | --- |
| full `tools/verify.py` against the report | 14,049 functions, **0 differences**; 8,238 MATCH + 7 NONMATCHING of 8,245 first-party |
| `reloc_audit.py --gate` | rc 0: 0 functions reference a call target other than retail's |
| `name_audit.py --gate` / `name_dupes.py --gate` / `name_truth.py --gate` | rc 0 / 0 / 0 (16 on the truth-gate debt list, none new) |
| `return_audit.py --gate`, `defuse_check.py --gate`, `proto_conflicts.py --gate --lint` | rc 0; return_audit 152 hard findings, 0 new; 0 conflicts, 33 reviewed sites |
| `ninja protos lint literals data reloc defuse` | rc 0 (lint: 565 files, 0 findings) |
| `plausibility_audit.py --gate --callcast --unions --unions2 --puns --launder --pragmas --rwslots --argcast` | rc 0, every findings |
| `ninja readability` | rc 0; totals `magic_key` 1,564 < 1,625, `magic_site` 23,428 < 24,346 (baseline lowered with `readability.py --update --write-docs`: **-918 sites, -61 keys**); see below for the unit-level warnings |
| `eol_check.py 2468e993c9` | 58 changed files, 0 with a wrong line ending |
| `pytest -q tests` | 1,266 passed, 4 skipped (`tests/test_enum_sites.py`: 35 tests, 2 new) |
| `gen_game_ids.py --check` | rc 0 (run on this PC, which has the disc; on epyc it stops at the missing ISO; no generated header changed) |
| `configure.py --force-split` + `ninja` | rc 0, image SHA-1 `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb` **OK**, loadable image `9203646d9aa48ff24eb4ba4b328b02df468a9483` OK |
| `link_report.py` | 258 candidate units, 9,396 functions from C, 3,797 from retail bytes, 3 matched functions demoted by the link checks (as at) |
| `progress.py --check-dir` | game code 99.79% (8,238 of 8,245), whole executable 74.80% |

Readability, per unit (`magic_site`, baseline before -> after; the ratchet only lowers a unit): `Camp/h_camp.c` 4,325 -> 3,954 (keys 155 -> 140), `itfMesManager.c` 214 -> 39 (20 -> 7), `nmCmdList.c` 65 -> 7 (6 -> 1),
`frTagTable.c` 109 -> 63, `mc.c` 231 -> 189, `Event/Fcl/fclFacility.c` 2,989 -> 2,953, `Main/OpEd/brp_seq.c` 97 -> 66, `Main/Battle/Cmd/bcm_main.c` 502 -> 474, `Main/OpEd/op_root.c` 61 -> 37, `itfPanel.c` 161 -> 143,
`op_wait.c` 75 -> 63, `op_menu.c` 76 -> 66, `datCalendar.c` 295 -> 287, `ed_scroll.c` 13 -> 5, `h_fileSetup.c` 37 -> 31, `mt_evtMessage.c` 21 -> 15 and 11 more small units (28 unit entries fell, none rose).
The unit-level warnings the gate lists (31 against the committed baseline: `fclCombineEffect.c`, `btlAction.c`, `bpp_panel.c`, `itfPanel.c fn_addr_named`, ... names, prototype and comment categories this batch does not touch; the one `magic_*` rises
are in `bpp_panel.c`, `fclCombineEffect.c`, `btlAction.c`, `btlEffect.c`, `btlAICommand.c`, none edited here) are not caused by it: the area / total check decides, and it passed.


## Orpheus references

`git grep` in Orpheus `origin/main` (`a72f4e5`, excluding `parked/`, `p4` and the decomp submodule) for the 30 renamed enumerators (`CAMP_ITEM_*_SOCIAL*`, `CAMP_SYSTEM_*_OPTIONS / _UNLOCKED / _PERSONAS / _RECORDS`): **0 hits**. The new names are additions.

## Commits

* `facd8b7b36` C1: camp menu ids (`CampMenuPage`, `CampSystemRow` / `CampConfigRow`, `CampFrStatusCommand`, the 30 enumerator renames, the item range ends), 11 rules
* `744c3599d1` O1: command list, memory card, opening and ending ids (`nmCmdListIds.h`, `McMessageId`, `OpRootMode`, `BrpSeq*`, ...), 35 rules
* `14887b9979` I1: message window, panel and font engine ids (`itfMesIds.h`, `frFontIds.h`), the `ItfMes::flags` phase hand edits, 27 rules
* `6240315953` the glyph flag idiom, 2 tests, `naming.md`, `AGENTS.md`
* the readability baseline commit and this note

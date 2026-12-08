# Recovery inventory 45: enums-2: command, AI, encounter, script command and social link ids, equipment effects and flags named

(from `p3fes-complete` `65d1b7c05` =; status reference `build/base550.json`: 14,049 functions, 8,238 MATCH +
7 NONMATCHING of 8,245 first-party). Nothing is merged or published. Second batch of the enum work: `recovery-inventory-41.md` has the method
(`tools/gen_game_ids.py`, the rule table of `tools/enum_sites.py`, replacement by value only where the site really is that kind).

## What exists now

* `tools/gen_game_ids.py` writes four more headers from the disc and the executable:
  `btlCommandIds.h` (`gBtlCommandNames`, 0x00696dcc), `aiPickIds.h` (the 37-row AI pick table, 0x006975e0), `encountIds.h` (rows of
  `BATTLE/ENCOUNT_F.TBL` named by their enemies in `MSG.TBL`) and `equipEffectIds.h` (the labelled messages `addeffect_NNN` of
  `datAddEffectHelp.bmd` in DATA.CVM `HELP/DATMSG.PAK`). With `--script-funcs FILE` it can also write `scrCommandIds.h` from the community
  library's names of the 502 script commands (Atlus-Script-Tools `Persona3FES/Functions.json`, https://github.com/tge-was-taken/Atlus-Script-Tools),
  **but that header is not committed** (see "Licence" below). Hand-written with evidence in the comments: `aiActionWords.h` (`BtlAiActionWord`), `socialLinkIds.h` (`PlayerSocialLink`,
  moved out of `g_data.h`). `--check` passes (it also caught that the committed `skillIds.h` comment still said `FUN_00308a50`; the
  generator now says `datCalcIsFusionSpell`).
* `tools/enum_sites.py`: 25 new rules (table below), a `selector` kind for the `... | KIND << 24` words of the AI wrappers, a case-label finder
  for `switch (getter)` and `switch (local)` where the local holds a getter's result, and a stricter rule for such locals (a local that
  is also assigned from a cursor or a loop counter is not "the getter's result"; the old rule had named four menu indices of
  `_h_camp_system.c` as weekdays). `tests/test_enum_sites.py`: 13 new tests.
* `docs/naming.md` (GameIds section), `AGENTS.md` (the tool row) and this note. `docs/notes/enums-2-flags.tsv`: the evidence of
  every flag this batch named (id, name, grade, meaning, the FES code that shows it).

## Counts

Net new uses of a name in `src/` against `65d1b7c05` (`tools/enum_sites.py --report p3fes-complete`; added minus removed identifier
occurrences of `git diff -U0`): **1,146**.

| family | net new uses | enum / macros |
| --- | ---: | --- |
| encount | 330 | `BtlEncountId` (encountIds.h): `case 0x1a1:` of the boss hook dispatchers, `encountId == 0x1b4`, `switch (btlGetEncountId)`, the Tartarus tutorial fights |
| flag | 296 | `FLG_*` (g_flags.h): 100 names added (83 grade A, 17 grade B) and the 296 sites of `datGetFlag` / `datSetFlag` / ... that now use a name (the base had 119 named sites) |
| equipeffect | 126 | `EquipEffectId` (equipEffectIds.h): every literal effect id of the damage / hit / ailment code |
| btlcommand | 122 | `BtlCommandId` (btlCommandIds.h): `action->target.commandId = 8`, `switch (action->target.commandId)` |
| aicond | 86 | `BtlAiConditionId` in the packed word of the AI condition wrappers (`\| 0x1000000` -> `\| (BTLAI_COND_MYHP << 24)`) |
| aipick | 81 | `BtlAiPickId` (aiPickIds.h): `gBtlAiPickTable[8]` and the pick wrappers' packed words |
| sociallink | 27 | `PlayerSocialLink` (socialLinkIds.h): the two-timing events' `func_0016dfb0(0xb)`, `SOCIAL_LINK_COUNT` for the `< 30` bounds |
| calday | 23 | `CalendarDays`: case labels of `switch (weekday)`, found by the new switch finder (net of the five wrong ones removed) |
| aiaction | 18 | `BtlAiActionWord` (aiActionWords.h): `func_002c6a00(action, target, 0x8002)` and its switch |
| caltime | 18 | `CalendarTime`: `switch (datGetTime)` case labels |
| arcana | 13 | `ArcanaId`: `switch (gBtlEnemyDataTable[id].arcana)` |
| skill | 5 | `SKILL_SUMMON_155` (3), `SKILL_CHARGE`, `SKILL_DARK_EMBRACE` at `func_002c6a00` / `specificId` |
| calmonth | 1 | `CALENDAR_MONTH_MARCH` (a month index that was named `CALENDAR_DAY_WEDNESDAY`) |

Also: `BtlEnemyData::unk_02` became `arcana`, and the per-link arrays of
`DatSocialLinkBlock` and four work structs use `SOCIAL_LINK_COUNT` (11 + 4 declarations, three local `#define SOCIAL_LINK_COUNT 30` removed).

| module (`src/`) | net new uses |
| --- | ---: |
| Battle | 667 |
| Main | 226 |
| datCalendar.c | 104 |
| Camp | 38 |
| Kosaka | 32 |
| Kernel | 24 |
| Event | 23 |
| itfMesManager.c | 10 |
| comuData.c | 7 |
| comuEventExec.c, h_sfdply.c | 4 + 4 |
| Scene | 3 |
| comuTimerSequence.c | 2 |
| h_dbprt.c, h_pad.c | 1 + 1 |

## Site classes of this batch and their evidence

Sites = what the rule finds on the base tree (`enum_sites.py --src` over `git archive p3fes-complete`).

| rule | sites | evidence |
| --- | ---: | --- |
| `command-assign` / `command-cmp` | 34 / 72 | `BtlTarget::commandId` is the index of `gBtlCommandNames`: `btlEffectCreateCommandNameMessagePacket(unit, action->target.commandId)` (btlAction.c, three callers) shows the retail name. Only the member of a `target` receiver: a plain parameter `commandId` of `btlCommandGetPlacementCategory` / `btlCommandIsMovement` holds a *skill id* (it indexes `gBtlCommandRecords` and is compared with 0x1d0) and stays a number |
| `command-local` | 16 | locals that copy `action->target.commandId` and switch on it (`btlActionUpdateStateMoveTarget`, `btlActionInitStateMoveHome`, the 0x702 packet's cost update) |
| `aipick-index` | 59 | `gBtlAiPickTable[kind]`: the table is indexed by the top byte of the packed AI word (`btlAICommandRunPick`), and the retail rows name every kind |
| `aipick-selector` / `aicond-selector` | 22 / 86 | `selector = (param & 0xffffff) \| 0xNN000000`, then `gBtlAiPickTable[selector >> 24]` / `gBtlAiConditionTable[selector >> 24]`: NN is the kind of the table the function indexes (w1rev-ai verified the wrapper names against the retail words: 31 of 31 pick, 71 of 71 condition wrappers) |
| `aiaction-call` / `-switch` / `-skill-call` | 8 / 10 / 2 | `func_002c6a00(action, target, u16 command)` turns the word into `commandId` / `specificId`: the case labels are the words, a word below 0x1000 is stored as a skill id (`default:`) |
| `skill-specific-assign` | 3 | `BtlTarget::specificId` is documented as the skill id; the summon stores the Summon skill row `SKILL_SUMMON_155` |
| `encount-cmp` / `-getcmp` / `-local` | 168 / 140 / 22 | `DatUnitEc::encountId` and `btlGetEncountId` / `btlBossGetEncounterId` are the index of `gEncountTbl`; the boss hook dispatchers switch on it. `0x1c3` / `0x1c4` (voice cue codes) and `0x1cf` / `0x1d0` (sound commands) are not encounter ids and stay numbers; `0x1af` in a `switch (charId)` too |
| `sociallink-call` / `-cmp` / `-bound` | 10 / 2 / 14 | parameters named `socialLink` of the social link functions and `datSetActiveSocialLink`; `_h_camp_comu.c` special-cases link 0 (SEES) and 0x1d (the Nyx Annihilation Team) for their member lists |
| `equipeffect-call` | 126 | see below |
| `enemy-arcana-switch` | 13 | `BtlEnemyData::arcana` (was `unk_02`): the analyze panel draws its icon (`bsaMain00215830`), and `datCalcCalcDamage` switches on 2..14 with the 13 Strong / Effective / Deadly vs `<arcana>` families, in the order Magician .. Death |
| `flag-call` | 296 | argument 0 of the flag API equal to a flag `g_flags.h` names; the names and their evidence are `enums-2-flags.tsv` |
| `calday-getcmp`, `caltime-getcmp` | 28, 18 | `case` labels of `switch (weekday)` / `switch (datGetTime)`, which the old finder did not handle |

## What the retail data and the FES code showed

* **The add-effect help table is the equipment effect name table.** `datAddEffectHelp.bmd` labels its messages `addeffect_000`..`188` and the
  message index is `DatEquipment::effect`: `+10 HP` is 0x1a (`datCalcGetMaxHp` multiplies by it), `+Strong vs Magician` 0x24 (x1.25 against an
  enemy of arcana 2), `Effective` 0x90 (x1.5), `Deadly` 0x91 (x1.75), `Strengthens Fire attacks` 0xad (the old `EQUIP_EFFECT_FIRE_BOOST`).
  The resist and evade families are in the order of `datCalcCalcDamage`'s element switch (0 Slash -> 0x4c, 1 Strike -> 0x49, 2 Pierce
  -> 0x4f, 3 Fire -> 0x55, 4 Ice -> 0x58, 5 Elec -> 0x5e, 6 Wind -> 0x5b): the text and the code agree on all 126 call sites. Two rows
  print the wrong arcana (`Priestess` twice at 37 / 40 and 146+147 / 152+153: the Hierophant's) and row 56 prints `low odds` for the middle
  tier: the generator takes the arcana from the arcana table and the tier from the position in the triple (both are tested). Rows 70..72
  (ids 0x46..0x48) are Shift-JIS and row 130 (0x82) reads "unknown effect": named by id. The 189 names replace the hand header; the 28 that
  were already named keep their names and values (the skill stand-ins keep the skill's name: `EQUIP_EFFECT_COUNTER` for "Counter phys (low odds)").
* **`BtlEnemyData::unk_02` is the enemy's arcana** (2 Magician .. 14 Death in `ArcanaId` order); the field is renamed.
* **BtlCommandId** has the retail duplicates (Wait x3: 7, 8, 11; Escape x2: 6, 12). `btlSupport.c`'s ailment switch groups them as
  {6, 12} (escape results) and {7, 8, 11} (wait results), and `func_002c6a00` stores 8 / 11 / 12 for the AI words 0x8007 / 0x8006 /
  0x8008, so they are named `_08` / `_0B` / `_0C` after their id, as the generator names every repeated text.
* **Encounter ids.** The 24 rows w1-ai proposed (0x1a0..0x1b4, 0x1c8, 0x1fa) plus 0x1d2..0x1d5: `k_event.c`'s battle start clears the flags
  0xdf6..0xdf9 for exactly these encounters, and the rows are 1, 2, 3 and 4 Cowardly Mayas (the generator asserts it): the Tartarus tutorial
  fights. 0x1b0's only enemy is the unnamed row 0xea (`???`, the community library's `Unknown`): `BTLENCOUNT_UNKNOWN_1B0`. The old
  anonymous enum of `battle.h` (`BTLENCOUNT_REAPER`) is replaced; the name is unchanged.
* **Social link ids.** The community table has blank rows 2, 3, 15 and (unused) 20. The executable's own table `gDatSocialLinkArcana`
  (0x005e3220) gives them an arcana: Priestess, Empress, Justice, Strength, the arcanas Fuuka / Mitsuru / Chihiro / Yuko hold at 7 / 8 / 11 /
  10: `SOCIAL_LINK_UNUSED_PRIESTESS`, `_EMPRESS`, `_JUSTICE`, `SOCIAL_LINK_KOROMARU_UNUSED` (the community's name for 20).
* **Script command ids.** The C never compares or switches on one: `CodeFunc_Comm` indexes `gScrCmdTable.cmds[cmdIdx]` with the id the bytecode
  carries and `gScrCmdTable` itself is retail data, so there is no site to name. `ScrCommandId` would only be a table of the community's names
  (152 named of 502, 350 by id) for a mod API; it is generated on request and not committed.
* **AI action words.** `BtlAiActionWord` names 0x8000 (attack), 0x8001 (escape), 0x8002 (wait), 0x8004 (a random special-item skill), 0x8005 (keep the
  command), 0x8006..0x8008 and the 0x1000 (summon) / 0x2000 (wait with message) prefixes by what `func_002c6a00` stores.
* **Fixes to the base found on the way.** `_h_camp_system.c` named four menu indices and a month `CALENDAR_DAY_*` (a rule heuristic of
  `enums-1`; now `0` / `1` / `2` / `CALENDAR_MONTH_MARCH`); `g_flags.h` said idx 98 for flag 3125 (97); `skillIds.h` carried a stale function
  name in a generated comment; `datPersona.c`, `g_data.c` and `g_data_2.c` each had a private `#define SOCIAL_LINK_COUNT 30`.

## Flags

100 flags named (grade A 83: FES code shows the meaning by itself; grade B 17: FES code shows the gate and the community's Persona 3 Portable
table says the same). The P3P table (Amicitia wiki "Persona 3 Portable/Flags", 5,632 flags, the same size as FES's) is **a different build**:
the member order of the per-character blocks differs from FES (P3P's first-critical-cutin flags run Yukari, Junpei, Akihiko, Mitsuru ... where FES's code
indexes them by pc id: 0x1357 Yukari, 0x1358 Aigis, 0x1359 Mitsuru, 0x135a Junpei ...; the party check block 0x142..0x14a has Fuuka last in FES), P3P calls
0x120c "4 Size Persona Stock" where FES's own `datPersonaGetHeroStockCapacity` gives 6. No name rests on P3P alone; every mapping of a member to a flag is read from the
FES code (`enums-2-flags.tsv`, column "FES evidence"). The meaning families:

* options (`FLG_OPT_*`, the seven flags `0x183..0x189` the options screen stores per panel and `kwln.c` keeps across a new game; `FLG_OPT_FIRST` + `FLG_OPT_COUNT`),
  navigator (`FLG_NAVI_*`), difficulty (`FLG_DIFFICULTY_EASY` / `_HARD`), scenario (`FLG_SCENARIO_ANSWER` / `_JOURNEY`, set by `kwlnInitGameData`);
* party lists: `FLG_PARTY_CHECK_*` (camp party status), `FLG_MENU_MEMBER_*` (equipment shop party list, the SEES social link card);
* battle: `FLG_TACTIC_*` (tactics the command menu lists), `FLG_BATTLE_TUTORIAL_*_SEEN`, `FLG_ORACLE_USED`, `FLG_BTL_FIRST_VOICE_*`, `FLG_PERSONA_STOCK_*`
  (6 / 8 / 9 / 10 / 12, with the hero levels 1 / 10 / 20 / 30 that set them), `FLG_FATIGUE_DOUBLE`, `FLG_ENEMY_EXP_X1_3`;
* calendar: `FLG_CLND_*` once-per-day guards cleared by `func_00180e60`, the hero's condition help messages `FLG_COND_HELP_*` (each is the (previous -> new)
  physical condition transition `func_00180220` detects, and `clndUpdateConditionHelpDrawTask` maps it to a message index), `FLG_HERO_CURED`,
  `FLG_HERO_SICK_RECOVERY_30/60`, the date-window events `FLG_EVENT_APR_21_STARTED` / `_27_`;
* engine: `FLG_SFD_ALLOC_MAY_FAIL`, `FLG_MES_RW_ALLOC`, `FLG_MC_ALT_SAVE_ID`, `FLG_FIELD_ENEMY_SPAWN_OFF`, `FLG_REAPER_SPAWNED`;
* banks addressed as base + index: `FLG_FUSION_SPELL_FIRST` (+ spell), `FLG_SICK_RECOVERY_30_BASE` / `_60_BASE` (- pcId).

### What stays numeric

| class | left | reason |
| --- | ---: | --- |
| `datGetFlag` / `datSetFlag` family with a literal | 154 sites of ~75 flags | no FES code that shows the meaning: the story / event flags the scripts set (0x15, 0x1a, 0x52, 0xdf, 0x14f, 0x170, 0x172, 0x2d8, 0x2f0, 0xbd4, 0xbd8, 0xbdd..0xbdf, 0xc22..0xc65, 0xe00 / 0xe60 / 0xe39 / 0xeef, 0x1001..0x1004, 0x1204 / 0x1206, 0x1301, 0x1310, 0x1360..0x1362), calendar sequencing (0xa00..0xa04, 0x1402 / 0x1404 / 0x1409 / 0x140c / 0x1411..0x1421: only part of them could be read), the social link banks `0x900 / 0x920 / 0x940 / 0x960 / 0x990 / 0x9b0 / 0x9d0 + link` (the retail function that sets each is not named yet, so what the bank *means* is not shown), `0x1588 - id`, `0x1170 + slot`, `0x10ff + slot` |
| options 0x185, 0x188 | 2 | forced off with voice off (0x185), cursor direction (0x188): the option's name is not shown |
| `0xa88` / `0xa89` | 5 | set by `func_001a5cd0` on school days and some holiday ranges, read as the hero outfit variant and a social link row choice: the calendar rule is clear, a name for it is not |
| script command ids | 350 of 502 | the library does not name them |
| `BtlSkillData::flags`, `BtlAction::flags`, `BtlEncountTable::flags` | all | as in enums-1 |
| `char-cmp` 1..10 and the other enums-1 leftovers | | unchanged |

## Licence: the script command names

The brief called Atlus-Script-Tools MIT. It is not: the GitHub licence API reports GPL-3.0 for `tge-was-taken/Atlus-Script-Tools`, `LICENSE.txt` is the
GPLv3 text, the README says "All of the code is written in C# and licensed under the GNU GPL", and `Persona3FES/Modules/Common/Functions.json` (and
`Enums.json`) carry no licence of their own. This tree is CC0. Decision (on the flag raised at 02:00): `include/GameIds/scrCommandIds.h` (152 community names of 502) is **not committed**; the
generator option stays, its output is in `.gitignore`, and `ScrCommandId` **needs a licence decision before it lands**. Corrected in this branch (wording only):
`config/name_sources.txt` (the `brfEvolvePartyPersonaCommand` line said MIT), the generator's docstring and help.

What the tree still carries from that library, individual identifiers only: `config/name_sources.txt` cites one mnemonic each in the lines of
`btlScrCmd_AI_RND` (`AI_RND`), `btlScrCmd_NO_OP` (says the library has none: `FUNCTION_01AD`) and `brfEvolvePartyPersonaCommand` (`BR_FRIEND_FUNCTION_0171`); two functions
named after a community mnemonic by the w1-core convention (`btlScrCmd_AI_RND`, `btlScrCmd_CALL_BATTLE`; the other two `btlScrCmd_*` names, `_CHK_HERO_DIED_TARTAROS` and
`_NO_OP`, are role names the library does not have), in `btlTarget.c`, `battle.c`, their headers and `config/symbol_addrs.txt`; and `docs/notes/recovery-inventory-43.md` line 67 (the convention). No committed file copies a list, a table or descriptions from it.
<worktree>*.json` (the batch's working copies of `Functions.json` / `Enums.json`) are outside the tree.

## Verification

* After every batch: the full `tools/verify.py` on the Linux build host (epyc, the CI-recipe container), compared with the report by address:
  14,049 functions, **0 differences** each time. Every replacement is by value and the enumerators are plain ints; the one structural change
  (`BtlEnemyData::unk_02` -> `arcana`, `PlayerSocialLink` moved to its own header, `battle.h`'s anonymous enum replaced) compiled the first time.
* Final gates on the tip `913811cce` (the commit after it is this note; <worktree> in the container; logs
  <worktree> (the tip before the licence change) and `batch.log` (the tip), both green):

| gate | result |
| --- | --- |
| full `tools/verify.py` against the report | 14,049 functions, **0 differences**; 8,238 MATCH + 7 NONMATCHING of 8,245 first-party |
| `reloc_audit.py --gate` | rc 0: 0 functions reference a call target other than retail's |
| `name_audit.py --gate` / `name_dupes.py --gate` / `name_truth.py --gate` | rc 0 / rc 0 / rc 0: no finding beyond the 82 baseline lines |
| `return_audit.py --gate`, `defuse_check.py --gate`, `proto_conflicts.py --gate --lint` | rc 0: 0 new findings; 0 conflicts, 33 reviewed sites unchanged |
| `ninja protos lint literals data reloc defuse` | rc 0: literal audit 3,508 functions / 8,656 references / 0 mismatches; data audit 367 tables, 0 problems; lint 548 files, 0 findings |
| `plausibility_audit.py --gate --callcast --unions --unions2 --puns --launder --pragmas --rwslots --argcast` | rc 0, every findings |
| `readability.py --gate` / `ninja readability` | rc 0 / rc 0 against the lowered baseline (`magic_site` 27,019 -> 26,138, `magic_key` 1,746 -> 1,713, `field_unk_touched` 543 -> 542, `fn_nocomment` 1,897 -> 1,896); one unit-level warning, `btlEffect.c` `magic_key` 32 -> 33 (the totals fall) |
| `eol_check.py 65d1b7c05` | 78 changed files, 0 with a wrong line ending |
| `pytest -q tests` | 1,256 passed, 4 skipped (`tests/test_enum_sites.py`: 26 tests, 13 new) |
| `configure.py --force-split` + `ninja` | rc 0, image SHA-1 `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb` **OK**, loadable image `9203646d9aa48ff24eb4ba4b328b02df468a9483` OK |
| `link_report.py` | identical to: 251 units, 9,396 functions from C, 3,797 from retail bytes, 3 matched functions demoted by the link checks |
| `progress.py --check-dir` | game code 99.79% (8,238 of 8,245), whole executable 74.80% |
| `gen_game_ids.py --check` (without `--script-funcs`) | rc 0 |

## Commits

The branch history was rewritten once (`git filter-branch`, nothing was published) so that no commit carries the script command header (see "Licence").

* `913811cce` Do not commit the script command id header; MIT wording corrected; licence section
* `8dd9b01cf` Batch notes draft, naming.md rows, readability baseline lowered
* `d4340a633` Two more Velvet Room flags; getcmp: a local assigned from something else is not the getter's result; `switch (getter)` case labels
* `efb81f0ed` `BtlAiActionWord`, summon skill at `specificId`, 6 more flags, tests
* `2f83264e0` `EquipEffectId` from the retail add-effect help table; `BtlEnemyData::arcana`
* `3731ae209` 92 more game flags from FES code evidence, flag banks, menu indices mis-named `CALENDAR_DAY_*` fixed
* `4e80165ea` `PlayerSocialLink` in `GameIds/socialLinkIds.h`, `SOCIAL_LINK_COUNT`, social link sites
* `2ea0f641c` `BtlCommandId`, `BtlAiPickId`, `BtlEncountId` headers and their sites; generator and replacer extensions

Of the 73 rows of `w1-ai-enums.tsv` (<worktree>), 70 are the same name and value; the three that differ are the duplicate command labels, renamed as
`w1rev-ai.tsv` suggested (`BTL_COMMAND_WAIT_B` / `_WAIT_C` / `_ESCAPE_B` -> `_WAIT_08` / `_WAIT_0B` / `_ESCAPE_0C`).

Orpheus: no function or global was renamed; the one field rename (`BtlEnemyData::unk_02` -> `arcana`) is not read by Orpheus `origin/main` (`git grep -E "BtlEnemyData|unk_02"` outside
`parked/` finds prose and `gBtlEnemyDataTable` only); `tools/p3/oracle/fields.json` keys flag names by number, the new `FLG_*` names are additions.

## For the next batch

* Name the social link banks once the event code that sets them is named: `FUN_00171c40` / `FUN_00172200` take (link, enabled) and write the banks
  `0x900 + link` / `0x940 + link` (the field talk icon reads both), `0x920 + link` records `dates[link]`.
* The aux-data slots (`datGetAuxData(0x30)` = the command menu's last command, 0x2f a play counter ... ) read like flags and deserve the same table.
* Flags 0xa88 / 0xa89 and the 0xa14..0xa17 script request flags of `comuEventExec.c` (they call the unnamed `FUN_00171c40` / `FUN_00172200`).

# Recovery inventory 85: r5-e1: battle group, tier A magic numbers (apply batch)

on `p3fes-complete` (`e88769c185`), merged with `r5-e3` up to its header commit `ad8e9f8af6` (the `CharacterPhysicalCondition` rename `e0c6e805ce`, `datBuffIds.h`)
and with `p3fes-complete` gates 588 (`69df558ebd`, batch r5-e4: `h_cdvdFiles.h`, `McMessageAnswer`, `CampResourceSlot`, ...), 589 (`1bed0ab69e`, batch r5-e3) and 590 (`3572291bd9`, batch r5-e2). Inputs: the REVIEWED list <worktree> with `r5erev-e1-rules.txt` (HIGH),
`r5erev-e1-rules-patch.txt` (HIGH part), `r5erev-e1-enum_sites-invert-compose.patch` and the reviewer's sheet `r5erev-e1.tsv` / `.md` (1,159 rows). **HIGH rows only**: the MEDIUM rows and rules
(`r5erev-e1-rules-medium.txt`, the two `-m` rules of the patch file), the accept lines and `FLG_BTL_EREBUS_SCENE_SEEN` (MEDIUM here, LOW in r5-e2: stays numeric) are held for the owner (section 3).
Every build, verify and gate ran on epyc (`~/p3decomp/r5e1`, podman image `localhost/p3decomp-ci`); the status reference is the baseline report (interim runs) and the baseline report (final), both
copied from the PC. Scratch and scripts: <worktree> (`a_battle.py` / `a_part2.py` / `a_part3.py` write the headers, `apply_groups.py` runs the rules in groups, `mkrows.py` writes the HIGH-only
row file `rows-high.tsv` the `--check` ran on, `leftlits.py` lists the literals a rule still sees, `gates.sh`). Nothing is merged or published.

## 1. What was applied (one commit per group)

| group | commit | what | sites |
| --- | --- | --- | --- |
| T1 | `4e8e807d9e` | `tools/enum_sites.py`: rule attribute `invert: 8 / 16 / 32` and family `compose: N` (the reviewer's patch, unchanged) + 1 test; `tests/test_enum_sites.py` 58 passed | - |
| merge | `fb7bddf1fe` | `r5-e3` `ad8e9f8af6` (physical-condition names, `datBuffIds.h`, `skillIds.h`) | - |
| A | `a247426779` | the HIGH constants declared in 20 headers (section 2); `BtlMovePacketFlags` moved out of `btlUnit.c`; new `include/Battle/btlMessageIds.h` | - |
| W1 | `f55ffd1889` | `BTLUNIT_FLAG3_UNK08` -> `BTLUNIT_FLAG3_IN_BATTLE` (by name) | 19 |
| W2 | `5eaf39a214` | `BTLFORMATION_PACKET_UNK03` -> `BTLFORMATION_PACKET_RESET` | 1 |
| W3 | `c9e86712db` | `btlMainInitStateCondition` local `greatCount` -> `sickCount` | 5 |
| W4 | `299ba242ec` | `btlOrder.c` tests `Battle.flags` with `BTL_FLAG_UNK08` (it used the flags2 macro `BTL_FLAG2_UNK08`; `btlCamera.c:966` tests flags2 and keeps it) | 2 |
| W5 | `b9365c15a7` | `btlUnitGetGroupBounds(UNIT_GENUS_PS, ..)` -> `UNIT_GENUS_MASK_EC` (a genus MASK parameter; value 2 = the enemy bit) | 2 |
| W6 | `94563e132a` | `brHeroGetPortraitFrame(u32 personaId)` -> `condition` (the case labels follow by rule) | 3 |
| W7 | `fec01a823a` | `btlAICommandPickAi` local `targetKind` -> `effectKind` | 3 |
| W8 | `8a5b64c36c` | `BtlFormationWork.argument5` -> `flags` (btlFormation.c only; the unused copies in five other files stay) | 6 |
| R0 | `2527666c71` | `config/enum_rules.txt`: 70 families / 100 rules of batch r5-e1 (section 2; the commit message says 67 / 96, written before the later additions) | - |
| S1 | `ad5155d3b5` | party / persona / character / skill / element ids: `PC_*` 361 (charId compares 306, locals 26, camera kinds 18, boss placement 6, calls 4, `PC_MAX` 1), `PERSONA_*` 24, `CHAR_*` 25, `SKILL_*` 100, `ELEMENT_*` 17, camera-state locals 10, `PHYSICAL_CONDITION_*` 6 | 543 |
| S2 | `fea66bbb9f` | `UNIT_BADSTATUS_*` 175 (call masks 93 + 7, switches 44 + 13 + 15, locals 3; the S2 commit message says 215), `UNIT_GENUS_MASK_*` 45, `BTLFORMATION_RESET_*` 49, `BTL_TARGET_SIDE_*` / `_FILTER_*` 18, `BTLAI_SELECT_*` 22, `BTLAI_MATCH_*` 10, `BTL_SKILL_EFFECT_*` 8, `DAT_BUFF_*` / `DAT_BUFFMASK_*` 18, `BTLENEMY_FLAG_POISON_*` 4, `BPP_BADSTATUS_LAYOUT_*` 40, `BTLFORMATION_ENTRY_*` 6, `BTLFORMATION_WORK_*` 2 | 397 |
| S3 | `581aa2c0ec` | packet ids 74 + 20 + `BtlPacketType` 28, `BTLMSG_*` 6, `BTL_SKILL_UNUSABLE_*` 6, `BTL_COMMAND_*` blocked-command 10 + locals 15, `BTLUNIT_LOOKAT_FLAG_*` 11, `MOVE_PACKET_*` 7, `BTLUNIT_ANIM_*` 23, `DATFORMULA_*` 10, `DATCALC_RAND_PERCENT` 47, `BTLSOUND_EVENT_DIRECT_RECORD` 16, `HSND_CHANNEL_VOICE` 2 | 275 |
| S4 | `d24e8926ef` | flag words: `BTLACTION_ACTIVE_*` 178, `BTL_SCRIPT_FLAG_*` 93, `BTL_RESET_*` 30, `BTLUNIT_FLAG3_*` 41, `BTLPACKET_FLAG_*` 36, `BTL_FLAG_*` 45 (rule `btlflag-global` 44 + bp_root 1), `BTLACTION_FLAG_*` 22, `BTLUNIT_FLAG2_*` 28, `BTL_SKILL_FLAG_*` 21, `BTL_RESULT_FLAG_*` 21, `BTL_FLAG2_*` 12, `BTL_END_*` 10, small words 40 | 577 |
| S5 | `1f9aeef854` | complement masks as `~NAME` / `~(A \| B)` by the invert patch: `BtlPacket.flags` 35, `~BTL_FLAG_MULTIENEMY` 22 (the long `x = x & MASK` spelling of the u32 `Battle.flags`), u16 words 4, `shadowFlags` 2, sides / filter locals 6 | 69 |
| H1 | `61521dde30` | `datCalcChkBadStatus(.., 0xffeff)` -> `UNIT_BADSTATUS_STATUS_MASK & ~UNIT_BADSTATUS_ORGIA`, `datCalcGetBadStatusNoDown(..) & 0xffefffff` -> `& ~UNIT_BADSTATUS_DOWN` (2) | 3 |
| S6 | `5b18293884` | census sites no rule of the reviewed file reached (section 2): `PC_*` 13, `BTLACTION_FLAG_ESCAPED` 2, `UNIT_BADSTATUS_*` of the blocked-command message 7, `BTLENCOUNT_FLAG_*` 3, `BTLUNIT_FLAG3_DEAD` 1 (hand); the commit message says 21, the numbers are 25 + 1 | 26 |
| F1 | `04470bd203` | `FLG_BTL_FUSION_SPELL_MESSAGE_SEEN` (0x1301) and `FLG_BR_SHUFFLE_TUTORIAL_SEEN` (0x1416) in `g_flags.h` and at their 4 `datGetFlag` / `datSetFlag` calls | 4 |
| merge | `04afcf0d7e` | `p3fes-complete` `69df558ebd`; conflicts: `config/enum_rules.txt` (kept both sections), three `#include` lines of `btlSupport.c` (kept all) | - |
| merge | `4e36814517` | `p3fes-complete` `1bed0ab69e` (, r5-e3's batch tip incl. the commits after `ad8e9f8af6`); conflicts: `config/enum_rules.txt` (header + this batch's block + e3's block + e4's block), seven `#include` groups, `btlTarget.c` (`case BTL_SKILL_RULE_TRAFURI:` of e3 with `BTL_RESULT_FLAG_TRAFURI` of this batch), `datCalc.c` (`DATFORMULA_HIT_RATE` + `UNIT_FLAG_ENEMY`), `br_root.c` (`SFL_MSG_DOUBLE_TUTORIAL` + `FLG_BR_SHUFFLE_TUTORIAL_SEEN`); every rule re-applied: no change | - |
| S7 | `4ec5d8a933` | `DATCALC_RAND_PERCENT` at the 14 `datCalcRand(100)` sites of `datCalc.c` (rule `r5e1-rand-percent` widened to that file once r5-e3 had landed; the reviewer's note says the sites already use the macro: they spell the decimal 100) | 14 |
| S8 | `4c471af480` | ratchet: the shock recovery roll of `btlSupport.c` keeps its formula number as a literal with the name in a comment (section 3) | -1 |
| merge | `0e62556d1e` / `1d5b205368` | `p3fes-complete` `ae4dcd4796` (batch updates before, clean) and `3572291bd9` ( snapshot) | - |
| B | `0bd0a02916` | `config/readability_baseline.json` + `docs/readability.md` (`readability.py --update --write-docs` on the merged tree) | `magic_key` 1,320 -> 1,227, `magic_site` 17,838 -> 16,041 |

Rule sites: 1,861 (S1..S5) + 26 (S6) + 14 (S7) + 3 (H1) + 4 (F1) - 1 (S8) = 1,907 rewritten numbers in 25 files, plus 52 identifier renames (W1..W8). Object code did not change anywhere: every replacement is by value
(full verify below).

Per-rule counts: S1 `charid-pc-cmp` 306, `pc-locals` 26, `pc-camkind` 18, `pc-boss-place` 6, `pc-call` 4, `pc-bound` 1, `persona-call` 22, `persona-unit-charid` 2, `char-dice` 8, `char-1b1` 12, `char-boss-place` 5,
`skill-resultmsg` 53, `skill-bossanim` 18, `skill-bossselect` 7, `skill-oracle` / `-specific` / `-original` 5 each, `skill-campc` 4, `skill-nomal` 3, `elem-hitblocked` 10, `elem-attackeffect` 7, `camstate-local` 10,
`physcond-switch` 6. S2 `badstatus-call` 93, `-switch` 44, `-nodown` 15, `-nodown-switch` 13, `-call2` 7, `-local` 3, `genusmask-call` 45, `formreset-call` 46, `-local` 3, `targetside` 7, `-call` 6, `targetfilter` 5, `aiselect` 6,
`-call` 16, `aimatch` 4, `-call` 6, `aipickai-effect` 8, `buff-support` 14, `buffmask-call` 4, `enemyflag-poison` 4, `bpp-layout` 40, `formentry-kind` 6, `formwork-flags` 2. S3 `packet-create` 74, `-countbyid` 20, `-register` 28,
`msgid-call` 6, `unusable-reason` 6, `blocked-command` 5, `-call` 5, `cmd-inputresult` 7, `cmd-local` 8, `lookat-call` 11, `movepacket-call` 7, `unitanim` 23, `formula-call` 10, `rand-percent` 47, `soundevent-direct` 16, `hsnd-calls` 2.
S4 `btlaction-active` 178, `btlscript-bits` 93, `pendingreset` 30, `btlunit-flags3` 41, `btlpacket-flags` 36, `btlunit-flags2` 28, `btlskilldata-flags` 21, `btltargetresult` 21, `btlflag2` 12, `endmode` 10, `soundrecord` 6, `unitpc-part` 4,
`btlunit-animflags` 4, `encount-opening` 3, `b64flags` 3, `voiceplayback` 3 + `-id` 2, `effectnode` 6 + `-local` 1, `effecthandle` 2, `curveflags` 2, `btlcommandrecord` 2, `resultbonus` 1, `btlaction-interrupt` 1,
`btlunit-stateflags` 1, `btlflag-misc` 1; the existing Python rules `btlflag-global` 44 and `btlactionflag-bits` 21 (their families are the `BtlFlag` / `BtlActionFlag` enums, so the new enumerators reach them). S5 see the table.

## 2. Headers, rules and where this batch differs from the review

**Headers (commit A).** Enums / macros named in R5-APPLY-e1 group A, HIGH only, in the header style of each file (`typedef enum` with `//` or `/* */` comments after the constants). New enums: `BtlResetFlag`, `BtlScriptFlag`,
`BtlResultBonus`, `BtlSoundRecordFlag`, `BtlEndMode` (NONE 0 / WON 1 / LOST 2 / ESCAPED 3), `BtlVoicePlaybackFlag`, `BtlVoicePlaybackIdFlag` (battle.h), `BtlCommandFlag`, `BtlActionActiveFlag` (btlAction.h), `BtlTargetResultFlag`,
`BtlTargetPacket` (btlTarget.h), `BtlSkillFlag`, `BtlTargetSide`, `BtlTargetFilter` (btlSkillData.h), `BtlEnemyFlag`, `DatUnitPcFlag`, `UNIT_GENUS_MASK_PC / EC / PS` (datUnit.h), `BtlFormationResetFlag`, `BtlFormationWorkFlag`,
`BtlEffectNodeFlag`, `BtlEffectPacket` (btlFormation.h), `BtlAiSelectOption` (btlAICommand.h; the four whole-word selectors are ORs of the bits), `BtlAiMatchOption`, `BtlEffectHandleFlag`, `BtlMessagePacket` (btlEffect.h),
`BtlMainPacket`, `BtlMoviePacket`, `BtlSkillUnusableReason`, `BtlUnitAnimFlag`, `BtlMovePacketFlags` (moved from `btlUnit.c`), `BppBadStatusLayout`, `BtlFormationEntryKind`, `B64CameraFlag`, `BtlCameraCurveFlag`, `DatFormulaId`,
`BtlMessageId` (new `include/Battle/btlMessageIds.h`); extended: `BtlFlag` (+4), `BTL_FLAG_UNK08`, `BTL_FLAG2_LIST_MENU_OPEN`, `BtlEncountFlag` (+6), `BtlActionFlag` (+4), `BtlUnitPacket` (+15), `BtlUnitAnim` (+3), `BtlUnitFlag3`
(`OBSTACLE`), `BtlSoundPacket`, `BtlVoicePacket`, `BtlFormationPacket`, `BtlSoundEvent` (`DIRECT_RECORD`). Packet ids of the modules `BtlPacketModule` names (unit, sound, voice, formation) are `BTLPACKET_MAKE_ID(module, n)`
like their neighbours; the others (effect 3 / 4, message 5, main 6, target 7 / 8, movie 0xc, action procedure 0xd, `BTLSOUND_PACKET_BANKLOAD` 0x803) are the plain numbers of the review with a comment (naming the modules is the held row 78).

**Rules (commit R0): 70 families / 100 rules** = the 88 HIGH rules of `r5erev-e1-rules.txt`, the 7 patch rules, plus these changes (every one tested with `--list` / `--apply` and the full verify):
* `r5e1-soundevent-direct` (new): the 16 sites of the HIGH rows `A:btlSoundArmRecordRequest:0` / `A:btlTargetCreateSimplePacket:0` (`BTLSOUND_EVENT_DIRECT_RECORD`) have no rule in the reviewed file; the existing `btlsoundevent-call` selects other callees.
* `r5e1-btlflag-clear` (new): the HIGH half of the reviewer's `r5e1-btlflag-clear-m` (`~BTL_FLAG_MULTIENEMY` 22; the `0xfbffffff` clears, `BTL_FLAG_COMBO_ATTACKS`, stay numeric).
* four rules for census sites the reviewed file missed (`--check --rows --raw` listed them): `r5e1-charid-pc-cmp` widened to the receivers `actionUnit->` / `chosen->`, `r5e1-btlaction-escaped`, `r5e1-badstatus-blocked-mask`, `r5e1-encount-flags-misc`.
* families: `f-unitanim` += `BTLUNIT_ANIM_IDLE_AILMENT` (the HIGH row `A:btlUnitCreateAnimPacket:1`), `f-endmode` += `BTL_END_NONE / WON`, `f-bpp-layout` += `CHARM / DISTRESS` (the reviewer-add rows; with `zero_ok`, +3 and +6 sites,
  all `case` labels / compares of `endMode` / `badStatusLayout`), `f-msgid-call` / `f-buff-support` got the `include:` of their header (`btlMessageIds.h`, `datBuffIds.h`: with `-` `btlAction.c` had no `datBuffIds.h` and 93 functions failed to compile; fixed in S2), `f-pendingreset` `compose: 4` (the 0xf and 0x1e words), `f-badstatus-compose` without `UNIT_BADSTATUS_ANY_BUT_ORGIA` (no macro: hand edit H1), `f-badstatus-local` as `defines: UNIT_BADSTATUS_` (NO_PERSONA_COMMANDS is the three-name OR
  `UNIT_BADSTATUS_FREEZE | UNIT_BADSTATUS_SHOCK | UNIT_BADSTATUS_DEAD`), `BTLAI_MATCH_ACCEPT_UNKNOWN` (0x8) declared (the HIGH composites `SKIP_UNKNOWN | ACCEPT_UNKNOWN` need it).
* `r5e1-physcond-switch` / `r5e1-aipickai-effect` select the renamed locals (`condition`, `effectKind`).
* `BtlEffectPacket` is declared in `btlFormation.h`, not `btlEffect.h`: `btlFormation.c` cannot include `btlEffect.h` (its file-local `FormationPredicate` typedef clashes) and creates three of the ids.

**Checks.** `enum_sites.py --check --rows build/rows-high.tsv` (589 HIGH rows with a plain constant: the 612 rows of the reviewer's sheet minus the e3-owned `DatBuffIndex` rows of `datCalcClearBuff:1` / `GetBuffLevel:1`, the held
`unitanim-local-m` rows and the existing macro `BTL_FLAG_UNK04`; <worktree> with `final` as the constant, renamed keys): **589 ok**. With the census (`readability.py --raw`, libclang on the PC) 585 ok and 4 `census-left` (before S7, which fixed the `datCalc.c` one; 3 keys left after it), all in
files or rows this batch does not own: `DATUNITPC_PARTICIPATING` 2 sites in `k_event.c` (field code; the rule is restricted to the battle files), `HSND_CHANNEL_VOICE` in `fclMisc.c` /
`itfMesManager.c` (r5-e2's `e2-channel-*` rules; still numeric at), and `BTLACTION_FLAG_ROUNDUP_READY` at `btlVoice.c:6809` (`playing->flags |= 8` in `btlBossVoiceScene1A8Init`: the reading of that scene is not established, left numeric on purpose).
`leftlits.py` (every r5e1 rule over every file): no site a rule could still name.

## 3. Held for the owner (not applied) and rows not applied

* **MEDIUM**: the 32 `-m` rules of `r5erev-e1-rules-medium.txt` + `r5e1-btlflag-clear-m` / `r5e1-formstate-clear-m` of the patch file; the group-A constants marked MEDIUM (rows 2, 6, 8, 11, 13, 14, 16, 18, 20, 23, 31, 33, 41, 43-45, 47, 48, 53,
  54, 60, 61, 68, 70: `BTL_FLAG_COMBO_ATTACKS` .. `BTL_FLAG_FIRST_STRIKE_ROLL`, `BtlAiUnitId`, `BtlUnitAnimMode`, `BtlUnitColorFadeMode`, `BTLUNIT_ANIM_ATTACK_1..3` / `IDLE_DOWN`, `BtlSkillKind`, `BTLENCOUNT_FLAG_NO_DISTRESS`, ...),
  row 73 (`UNIT_BADSTATUS_NO_*` macros: the 7 `badstatus-compose-m` sites and the 42 `0xfff` `BTLFORMATION_RESET_ALL` stay numbers), row 74 (`HSND_CHANNEL_BATTLE_VOICE`, `hsndIds.h`), row 76 (`DatAuxSlot`), row 78
  (`BtlPacketModule` names), hand edits H208 / H209, the renames `BTLUNIT_FLAG3_UNK40 -> KEEP_AFTER_DEATH`, `BTLFORMATION_PACKET_UNK04 -> REFORM`, `HSND_CHANNEL_AMBIENCE` at battle sites, and the 16 MEDIUM / LOW `FLG_*` rows
  (`FLG_BTL_EREBUS_SCENE_SEEN` 0x15ff included: one decision with r5-e2).
* **HIGH constants declared whose sites stay numbers**, because their only rule is a held `-m` rule: `BTLUNIT_ANIM_IDLE_AILMENT` / `IDLE_LOWHP` at `L:btlUnitUpdateAnimation:id` and `L:btlCameraInitStateAnalyze:state` (the `IDLE_AILMENT` of
  `btlUnitCreateAnimPacket` is named), `BTL_RESULT_BONUS_KILLED_REAPER` is declared and used, its `_0C2 .. _0C4` siblings are MEDIUM.
* **Ratchet artifact (S8)**: `readability.py` attributes a magic key to the FIRST file that writes it. `A:datScriptRunFormula:0` was attributed to `btlSupport.c` (7 sites, area `Battle`); with those named, its 4 remaining literals (3 / 2 / 15 / 16: formula numbers the review leaves
  numeric or MEDIUM) sit in `datCalc.c`, so the area `Main/Battle/Data` `magic_key` would rise 5 -> 6 and `--update` refuses (the total falls). The shock recovery roll (`btlSupport.c`, `DATFORMULA_RECOVER_SHOCK`) therefore keeps `14` with the constant's name in
  a comment; the key is flagged either way (4 sites). Once the four `datCalc.c` numbers get names the literal can become `DATFORMULA_RECOVER_SHOCK` again.
* **Accept lines** (`r5erev-e1-accept-lines.txt`, 12 keys): `config/magic_accepted.txt` is untouched.
* **Left numeric on purpose** (MATCH): the long spelling on a u8 / u16 member: `node->flags = flags & 0xfe7f` (`btlEffectDrawAll`, 2) and `packet->flags = packet->flags & 0xef` (`btlFormationCreatePacket` /
  `CreateSelfEffectPacket`, 2): the reviewer measured nd 279 / 74 / 67 with `~NAME`.

## 4. Merge points and cross-batch notes

* `datUnit.h`: this batch's `UNIT_GENUS_MASK_*`, `BtlEnemyFlag`, `DatUnitPcFlag` are placed beside `UnitGenus` and the structs; r5-e3 appends `UNIT_FLAG_*` / `BTL_ENEMY_FLAG_*` at the end of the file. **Prefix mismatch for one field**: `BtlEnemyData.flags` now has
  `BTL_ENEMY_FLAG_NO_KNOCKDOWN / NO_STUMBLE / TREASURE` (r5-e3, macros) and `BTLENEMY_FLAG_POISON_50 .. 200` (this batch, enum, the reviewed spelling): the owner may want one prefix.
* `g_flags.h`: two `FLG_*` lines inserted at their id position (r5-e2 appends at the end).
* `config/enum_rules.txt`: this batch's records are one block (`# Batch r5-e1`) after the r5-e4 block; conflicts with r5-e2 / r5-e3 are pure appends.
* `DAT_BUFF_*` rows of `datCalcClearBuff:1` / `datCalcGetBuffLevel:1` are r5-e3's rule `r5e3-buffidx-call`; this batch's `r5e1-buff-support` (14 sites of `btlActionUpdateStateSupport`) and `r5e1-buffmask-call` (4) use e3's `datBuffIds.h`.
* `config/name_sources.txt` line of `btlOrderActionSkipsStartHome` still says `BTL_FLAG2_UNK08` in its provisional text (the registry text is evidence prose; `btlOrder.c` now spells `BTL_FLAG_UNK08`).

## 5. Gates (epyc, `~/p3decomp/r5e1`, container `p3decomp-ci`, 12/11)

Full run (<worktree>) on the merged tree `0e62556d1e` (gates 588 / 589 and the batch updates before 590 merged, S1..S8); the two later commits change only `progress/metrics.json` (the snapshot merge) and the two readability
files the run itself wrote (B). Reference the baseline report.

| gate | result |
| --- | --- |
| `tools/verify.py` full vs `merged590.json` | **0 differences in any field** (status, normalized diff, object size) over 14,049 functions; first-party 8,238 MATCH / 7 NONMATCHING of 8,245; 0 COMPILE_ERROR. Earlier runs on the pre-merge tips: also status-identical vs `merged587` / `merged588` / `merged589` (a first run caught 149 compile errors: `datBuffIds.h` missing in `btlAction.c`, `btlEffect.h` impossible in `btlFormation.c`; fixed before any later gate) |
| `reloc_audit --gate`, `name_audit --gate` (9 on the debt list, no finding beyond it), `name_dupes --gate`, `return_audit --gate` (0 new), `defuse_check --gate` | rc 0 each |
| `enum_sites.py --check --rows build/rows-high.tsv` (589 HIGH rows) | **589 ok**; `--raw` census: 585 ok + 3 keys census-left after S7 (section 2) |
| `ninja protos lint literals data reloc defuse protonames`, `proto_conflicts --gate --lint`, `eol_check` | rc 0 (`proto_names`: 0 new disagreements), 0 wrong line endings |
| `plausibility_audit --gate --callcast --unions --unions2 --puns --launder --pragmas --rwslots --argcast` | rc 0 |
| `readability.py --gate` / `ninja readability` | rc 1 before the update (area `Main/Battle/Data` `magic_key` 6 > 5: the attribution shift of section 3, removed by S8), then `--update --write-docs`: baseline lowered (`magic_key` 1,320 -> 1,227, `magic_site` 17,838 -> 16,041), gate rc 0, `ninja readability` rc 0 |
| `pytest tests` | 1,546 passed, 4 skipped, 12 subtests (`tests/test_enum_sites.py`: 61 passed incl. the invert / compose test and r5-e2's pair-rule tests) |
| `configure.py --force-split` + `ninja` | `loadable image sha1 9203646d9aa48ff24eb4ba4b328b02df468a9483 OK`, `SLUS_216.21 sha1 3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb OK`, `check config/checksum.sha1` ok |
| `link_report` before / after | 258 candidate units: 258 eligible, 0 not linked; 9,396 functions from C, 3,797 from retail's bytes (3 matched functions demoted by the link checks): unchanged |
| `progress.py --check-dir progress --readme README.md` (tip `0bd0a02916`) | ok: game code 99.79% (8,238 of 8,245), whole executable 74.80% |

## 6. Orpheus references

`git grep -w` in Orpheus `origin/main` (excluding parked / p4) for `BTLUNIT_FLAG3_UNK08`, `BTLFORMATION_PACKET_UNK03`, `BTL_FLAG2_UNK08`, `BTLUNIT_FLAG3_UNK40`, `greatCount`, `argument5`, `UNIT_GENUS_PS`, `btlMainInitStateCondition`,
`btlAICommandPickAi`, `BtlMovePacketFlags`, `MOVE_PACKET_TELEPORT`: no hit. `brHeroGetPortraitFrame` and `BtlFormationWork` appear only as names in `UPSTREAM.md` / `tools/p3/data/twinmap.tsv` (a function and a struct that keep their names; the
parameter `personaId` -> `condition` and the field `argument5` -> `flags` are not referenced). Nothing in Orpheus needs a change.

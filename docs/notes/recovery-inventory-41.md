# Recovery inventory 41: enums-1: the game's ids and flags named from retail data

(from `p3fes-complete` `f91da3a73` =; status reference `build/base545.json`). Nothing is merged or published.
Goal: the magic numbers that name something in the game (skills, items, personas, enemies, elements, ailments, battle and camera states,
calendar slots, field ids, AI conditions) read as names, with the names taken from the retail data and the replacement kept byte-identical.

## What exists now

* `tools/gen_game_ids.py` writes `include/GameIds/{skill,persona,char,arcana,item,aiCondition}Ids.h` from the disc: the four name
  blocks of `BATTLE/MSG.TBL` (BTL.CVM: 32 arcana, 624 skills, 336 characters, 256 personas), the AI condition table of the executable
  (0x006971b0, 72 records) and the item name tables of `g_data.c`. Only identifiers are generated (`SKILL_AGI`, `PERSONA_ORPHEUS`,
  `CHAR_ELIZABETH`, `BTLAI_COND_MYHP`); the first row of a text keeps the plain name, later rows add their id, rows with no usable text
  are named by id (`SKILL_008`). `--check` compares with the tree (it reads the disc through its own ISO9660/CVM reader; no extracted
  data is kept anywhere in the tree).
* Hand-written, evidence in the header comments: `ElementId`, `AFFINITY_*` (elementIds.h), `BTL_HIT_OUTCOME_*` / `BTL_HIT_KIND_*`
  (hitIds.h), `ELEMENT_MASK_*`, `EquipEffectId` (equipEffectIds.h), `BtlSkillCost/Type/DamageClass/Effect` (btlSkillData.h), `UNIT_BADSTATUS_ARMED_READY` / `_STATUS_MASK` / `_FLAG_MASK` / `_ALL` / `_NO_SKILLS` (datUnit.h), more `FLD_MAJOR_*` and the
  school / dorm / mall minor-id enums (k_majorIds.h, k_minorIds.h). `AiTactic`, `EquimentTypes`, `WeaponTypes` moved from `g_data.h` into
  small `GameIds` headers (a unit that named them through `g_data.h` redeclared `func_00170ed0`).
* `tools/enum_sites.py` is the replacer: a table of site classes ("rules"), each with its evidence; `--apply` rewrites by value (line
  endings kept, the `#include` added), `--list RULE`, `--report BASE`, `--rules`, `--src DIR` (inventory of an older tree). Unit
  tests: `tests/test_enum_sites.py`.
* `docs/naming.md` has a section on the GameIds headers; `AGENTS.md` lists both tools.

## Counts

Net new uses of a name in `src/` against `f91da3a73` (`tools/enum_sites.py --report f91da3a73`; added minus removed identifier
occurrences of `git diff -U0`): **3812**. The rules replace **3,647** literals on the base tree (table below, 72 rules); the two figures
differ because some lines carry two names.

Per enum / macro family:

| family | net new uses | enum / macros |
| --- | ---: | --- |
| pc | 786 | `PcId` (pcId.h): party member ids at `datGet*(pcId)` calls, `pcId == N`, genus-guarded `charId` |
| item | 536 | `ItemId` (itemIds.h): item range ladders (`id >= 4000`), `itemId`/`equipmentId` tests, the shop stock tables |
| char | 394 | `CharId` (charIds.h): enemy and boss ids (`unit->charId == 0x10d`, `case 0x105:`), values >= 11 only |
| genus | 312 | `UnitGenus` (datUnit.h): `genus == 1`, `unitLists[1]`, `btlUnitCreate(1)` |
| skill | 305 | `SkillId` (skillIds.h): `datCalcHasSkill(unit, 0x1fb)`, `skillId == 0xea`, bounds `< 0x1d0` / `< 0x270`, fusion range |
| fldmajor | 270 | `FldMajorId` (k_majorIds.h) |
| persona | 259 | `PersonaId` (personaIds.h): fusion recipe tables, `persona->id == 0x4c`, compendium calls, the party persona range |
| badstatus | 179 | `UNIT_BADSTATUS_*` (datUnit.h) and its masks |
| flag | 119 | `FLG_*` (g_flags.h) at the flag API |
| camstate | 84 | `BtlCameraState` (btlCamera.h): `btlCameraCreateSetStatePacket(action, 0x1f)`, `stateHistory[0]` |
| affinity | 58 | `AFFINITY_*` (elementIds.h) |
| equiptype | 58 | `EquimentTypes` (equipTypes.h): `datGetEquipmentIdx(pcId, 3)` |
| caltime | 47 | `CalendarTime` (datCalendar.h) |
| element | 44 | `ElementId` (elementIds.h) |
| skilleffect | 40 | `BtlSkillEffect` (btlSkillData.h): the kinds FUN_00303130 switches on |
| hitoutcome | 36 | `BTL_HIT_OUTCOME_*` (hitIds.h) |
| minor_dorm | 32 | `FldMinorIdDorm` (k_minorIds.h) |
| equipeffect | 28 | `EquipEffectId` (equipEffectIds.h): HP/SP up and the skill stand-ins |
| minor_godaigo | 28 |  |
| minor_school | 26 | `FldMinorIdSchool` |
| weapontype | 23 | `WeaponTypes` (equipTypes.h) |
| aicond | 18 | `BtlAiConditionId` (aiConditionIds.h): `gBtlAiConditionTable[19]` |
| minor_strip | 18 | `FldMinorIdStripMall` |
| elementmask | 15 | `ELEMENT_MASK_*` / `ELEMENT_BIT` (elementIds.h): `FUN_003080c0` results |
| hitkind | 13 | `BTL_HIT_KIND_*` (hitIds.h) |
| skillclass | 12 | `BtlSkillDamageClass` |
| minor_mall | 12 | `FldMinorIdPaulowniaMall` |
| actionstate | 10 | `BtlActionState` (btlAction.h) |
| calday | 10 | `CalendarDays` |
| aitactic | 9 | `AiTactic` (aiTactic.h) |
| skillcost | 8 | `BtlSkillCost` |
| skilltype | 7 | `BtlSkillType` |
| minor_dungeon | 6 | `FldMinorIdDungeon` |
| calmonth | 6 | `CalendarMonths` |
| arcana | 3 | `ArcanaId` (arcanaIds.h) |
| btlstate | 1 | `BtlState` (btlMain.h) |

Per module:

| module (`src/`) | net new uses |
| --- | ---: |
| Battle | 1406 |
| Event | 743 |
| Main | 691 |
| Kosaka | 519 |
| Camp | 139 |
| datCalendar.c | 110 |
| Kernel | 81 |
| Yajima | 51 |
| Graphics | 18 |
| h_permixefc.c | 18 |
| Script | 9 |
| comuTimerSequence.c | 8 |
| frTagTable.c | 6 |
| itfMesManager.c | 5 |
| h_sfdply.c | 3 |
| nmCmdList.c | 3 |
| Scene | 1 |
| comuEventExec.c | 1 |

## Site classes and their evidence

A class replaces a literal only where the value has a *real* name (a placeholder row such as `SKILL_008`, and `0` as "no id", stay
numbers). `sites` = what the rule finds on the base tree.

| rule | kind | family | sites on the base tree | evidence |
| --- | --- | --- | ---: | --- |
| `skill-call` | call | skill | 185 | parameter `u16 skillId` of the prototype (include/Main/datSkill.h, datCalc.h and the defining unit); the value is an index of gSkillNameTable (K_Assert(skillId < 0x270)) |
| `skill-cmp` | cmp | skill | 57 | variable/member named skillId / skill: u16 skill id read from the action, the unit's skill list or a parameter |
| `skill-assign` | assign | skill | 3 | stores to a variable/member named skillId (the u16 skill id of an action) |
| `skill-list-cmp` | cmp | skill | 3 | `skills[skillIndex]` is the skill list of a persona (datPersonaGetSkills): the battle menu looks for a navigator skill in it |
| `skill-bound-ai` | bound | skill | 6 | btlAIScript.c / btlAICommand.c: the entries of a unit's skill list (`*entry`, `command`) are checked against the skill space by the inlined btlCond_MYABLESKIL / K_Assert(skill < 0x270) code |
| `skill-switch-ai` | cmp | skill | 11 | case labels of `switch (command)` over those skill list entries |
| `skill-fusion-range` | bound | skill | 2 | FUN_00308a50(skillId) (is this a fusion spell?) tests 0x110 <= skillId < 0x131, the rows of gDatFusionSpellRecipes (datCalc.h: skill IDs 0x110..0x130) |
| `skill-bound` | bound | skill | 32 | K_Assert(skillId < 0x1d0) guards the 0x2c-byte gBtlSkillTable, < 0x270 the name and attribute tables |
| `badstatus-call` | mask | badstatus | 98 | second argument of datCalc{Chk,Set,Clear}BadStatus / FUN_002d4e10 is a UNIT_BADSTATUS_* word (DatUnit::bad) |
| `badstatus-and` | mask | badstatus | 58 | `DatUnit::bad`, a `badStatus` / `statusMask` parameter (u32 UNIT_BADSTATUS_* words) or the result of datCalcGetBadStatusNoDown masked with a literal |
| `actionstate-call` | call | actionstate | 7 | second argument of btlActionSetState / btlActionSetStateWithDelay: `u16 btlState`, a BtlActionState (btlAction.h) |
| `actionstate-cmp` | cmp | actionstate | 0 | BtlAction::currState / pendingState / oldState / queuedState are documented as BtlActionState (btlAction.h) |
| `actionstate-assign` | assign | actionstate | 3 | same fields, stores |
| `btlstate-call` | call | btlstate | 0 | btlMainSetState(u32 state): a BtlState (btlMain.h) |
| `btlstate-cmp` | cmp | btlstate | 1 | BtlStateWork::currState / stateToSet are documented as BtlState |
| `btlstate-assign` | assign | btlstate | 0 | same fields, stores |
| `camstate-call` | call | camstate | 72 | btlCameraCreateSetStatePacket(action, u16 state) / btlCameraSetState(u16 state): a BtlCameraState (btlCamera.h) |
| `camstate-cmp` | cmp | camstate | 11 | BtlCamera::state and stateHistory[] hold BtlCameraState (btlCamera.h), btlCameraGetState returns it |
| `camstate-cmp2` | cmp | camstate | 1 | BtlCamera::state |
| `badstatus-result` | cmp | badstatus | 1 | BtlActionResult::statusFlags (btlTarget.h) holds UNIT_BADSTATUS bits: the code tests DOWN 0x100000 / DEAD 0x80000 in it and ORs DOWN into it for a knocked-down target |
| `badstatus-result-or` | orassign | badstatus | 1 | `statusFlags /= DOWN` of a knocked-down target |
| `arcana-cmp` | cmp | arcana | 3 | DatPersonaTableEntry::arcana / a local `arcana` that holds it (arcana index, gDatArcanaNames) |
| `hitoutcome-cmp` | cmp | hitoutcome | 25 | BtlAction::hitOutcome (documented in btlAction.h: 1 hit, 4 miss, 0x100 block, 0x200 repel, 0x400 absorb) and the `outcome` parameter of FUN_0030a740 / FUN_00303130 / FUN_00306020 that carries it; FUN_00309490 returns exactly these values |
| `hitoutcome-and` | mask | hitoutcome | 6 | the same values tested as a mask (`& 0x500`, `& 4`) |
| `hitoutcome-assign` | assign | hitoutcome | 2 | stores of the same values |
| `hitkind-cmp` | cmp | hitkind | 3 | BtlAction::hitKind (documented in btlAction.h: 1 plain, 2 critical, 4 on a weakness, 8 weapon double strike, 0x10 repel branch) and the `hitKind` parameters of the damage functions |
| `hitkind-and` | mask | hitkind | 4 | the same values tested as a mask (`& 6`) |
| `hitkind-assign` | assign | hitkind | 2 | stores of the same values |
| `badstatus-switch` | bswitch | badstatus | 9 | case labels of `switch (bad & UNIT_BADSTATUS_STATUS_MASK)`: the low status bits, one at a time |
| `badstatus-element` | call | badstatus | 1 | second argument of FUN_00308120 is the status mask of a skill (its switch maps the UNIT_BADSTATUS bits to element columns) |
| `element-switch` | cmp | element | 26 | FUN_00306e80's `s32 element` (the K_Assert bounds it by 0x13): case labels, the bound |
| `element-bound` | bound | element | 1 | K_Assert(element < 0x13 ...) in FUN_00306e80 |
| `element-result` | assign | element | 13 | FUN_00308120 returns the element column of a status bit (`short` result, the same ids FUN_00306e80 takes) |
| `item-ladder` | ladder | item | 51 | a variable compared against two or more of 1000/2000/3000/4000/5000 in one function: the item id range ladder (func_00171110 picks the name table by exactly these ranges) |
| `item-bound` | bound | item | 9 | variables named itemId / equipmentId: consumables start at 4000 and end at 0x1080 |
| `item-cmp` | cmp | item | 38 | variables named itemId / equipmentId compared with an item id of 1000 or more |
| `persona-id-cmp` | cmp | persona | 11 | DatPersonaWork::id of a `persona` (u16 id, the index of gPersonaTable) |
| `persona-call` | call | persona | 4 | personaId (u16) parameter of the persona-compendium functions FUN_00174b40 / FUN_00174e20 / FUN_00174e70 / FUN_00175130 / FUN_00172ab0: a PersonaId (their callers pass DatPersonaWork::id) |
| `persona-party-sub` | sub | persona | 3 | gDatPersonaPartyLearnTable[persona->id - 0xc0]: one row per party persona id |
| `persona-party-bound` | bound | persona | 0 | K_ASSERT(persona->id >= 0xc0 && persona->id <= 0xdf) in datPersona.c |
| `persona-bound` | bound | persona | 8 | K_Assert(personaId < 0x100) in datPersona.c: the persona table has 0x100 rows |
| `persona-id-bound` | bound | persona | 13 | K_Assert(persona->id < 0x100) |
| `genus-cmp` | cmp | genus | 251 | BtlUnit::genus / DatUnitGenusBase::genus are documented `See enum 'UnitGenus'` (0 party member, 1 enemy, 2 persona) |
| `genus-call` | call | genus | 4 | btlUnitCreate(u8 genus), btlUnitFindByGenusAndCharId(u16 genus, ...), datUnitInit(unit, u8 genus, id): a UnitGenus (func_00280870's `genus` is a mask of genus bits, so it is not in the list) |
| `genus-index` | index | genus | 57 | Battle::unitLists is declared `BtlUnitList unitLists[UNIT_GENUS_MAX]`: indexed by genus |
| `aitactic-cmp` | cmp | aitactic | 5 | DatUnit::aiTactic is documented `See enum 'AiTactic'` |
| `aitactic-assign` | assign | aitactic | 4 | same field, stores |
| `equiptype-call` | call | equiptype | 58 | datGetEquipmentIdx(s16 pcId, s16 equipmentType) / datSetEquipmentIdx: the type of g_data.h's EquimentTypes |
| `weapontype-cmp` | cmp | weapontype | 23 | a `weaponType` holding datCalcGetHeldWeaponType's result (the WeaponTypes enumerators it returns) |
| `caltime-getcmp` | getcmp | caltime | 44 | datGetTime is the time slot (datSetTime takes u8 CalendarTime) |
| `caltime-call` | call | caltime | 3 | datSetTime / datSetTimeSkipTarget take the CalendarTime slot |
| `calmonth-getcmp` | getcmp | calmonth | 6 | clndGetCurrentMonth returns the month 1..12 |
| `calday-getcmp` | getcmp | calday | 10 | clndGetCurrentWeekDay / clndGetWeekDay return CalendarDays |
| `fldmajor-cmp` | cmp | fldmajor | 268 | MtScene::fldMajorId / a `majorId` (u16/s16, the field's major id: k_majorIds.h) compared with a named major id |
| `fldmajor-call` | call | fldmajor | 2 | parameter named `majorId` of the field loaders / request functions |
| `aicond-index` | index | aicond | 18 | gBtlAiConditionTable[kind]: the table is indexed by the condition kind, and the retail table names every record (include/Battle/btlAICommand.h, 0x006971b0) |
| `flag-call` | call | flag | 119 | argument 0 of the global flag API (datGetFlag / datSetFlag / datSetFlagOn / datClearFlag / datIsFlagSet / datCalcFlagClear) equal to a flag include/g_flags.h names (the names and their (index, bit) evidence are that header's) |
| `fldminor-pair` | pairminor | fldminor | 0 | `majorId == FLD_MAJOR_X && minorId == N` in one condition: N is a minor id of that major's field list (k_minorIds.h; the names are the community field table's place names, Amicitia wiki Persona 3/Fields; the dungeon names were there before) |
| `pc-index` | index | pc | 108 | gBtlCharEventFlagIds[] is indexed by the party member's id (btlSupportIsCharEventFlagSet(unitId) reads [unitId] for ids >= 2; the voice code uses [3] inside `case 3:` of the same unit switch) |
| `pc-call` | call | pc | 439 | parameter named `pcId` (s16/u16, a PcId: pcId.h, K_ASSERT(pcId < PC_MAX)) of a dat*/camp/bpp prototype or definition |
| `pc-cmp` | cmp | pc | 71 | variables named pcId / displayPcId compared with a party member id (1..10) |
| `pc-bound` | bound | pc | 11 | pcId compared against the end of the party id space (PC_MAX = 11) |
| `char-cmp` | cmp | char | 393 | BtlUnit::charId of a battle unit with a value no party member has (pcIds are below PC_MAX = 11): the enemy/boss id that indexes gDatCharNames and gBtlEnemyDataTable |
| `char-pc-guard` | cmp | pc | 157 | BtlUnit::charId of a unit tested `genus == UNIT_GENUS_PC && ...charId == N` in the same condition: a party member's charId is its pcId (btlUnitFindByGenusAndCharId, charId - 2 indexes the party timing rows) |
| `char-bound` | bound | char | 1 | K_Assert(unit->id2 < 0x150): the enemy data table has 0x150 rows |
| `skillcost-cmp` | cmp | skillcost | 8 | BtlSkillData::costType of a row of gBtlSkillTable (1 = costs HP, 2 = costs SP in the retail table) |
| `skilltype-cmp` | cmp | skilltype | 7 | BtlSkillData::type of a row of gBtlSkillTable (retail table: 1 for the Bufu/Zio lines and the ailment spells, 2 for Patra/Salvation) |
| `skilleffect-cmp` | cmp | skilleffect | 19 | BtlSkillData::effectKind / spEffectKind of a row of gBtlSkillTable, and the `effect` local FUN_00303130 loads from them: the kinds its switch implements |
| `skilleffect-local` | cmp | skilleffect | 21 | FUN_00303130's `effect` (assigned from effectKind / spEffectKind, then switched on) |
| `skillclass-cmp` | cmp | skillclass | 12 | BtlSkillData::unk_02 in FUN_00303130: 1 reads the physical attack/defence terms and clears Power Charge, 2 the magic ones and Mind Charge |
| `equipeffect-call` | call | equipeffect | 28 | `effect` argument of datCalcCountEquipmentWithEffect / datCalcUnitCountEquipmentWithEffect / datCalcUnitHasEquipmentEffect: the HP/SP pieces carry the amount datCalcGetMaxHp/Sp multiply by, the skill stand-ins sit in `datCalcHasSkill(..) // effect` conditions (equipEffectIds.h) |
| `elementmask-and` | affinity | elementmask | 19 | FUN_003080c0(element) is `1 << (element + 1)` (datCalc.c): its result, or a local assigned from it, tested with & against 0xe (Slash/Strike/Pierce), 0xe0001 (none/heal/support/other: the hit test's `mask & 0xe0001`), 0x1fe (Slash..Almighty) or 0x100 (Almighty) |
| `affinity-and` | affinity | affinity | 39 | the word returned by FUN_00306e80 / FUN_0030b4b0 / FUN_00173460 / FUN_001733b0 (damage rate in the low 16 bits, class flags in the top byte, include/GameIds/elementIds.h) tested with & against a literal: directly or through the local it was assigned to in the same function |

Two classes are guarded on purpose. `char-cmp` takes `charId` only for values >= 11 (a party member's `charId` is its pcId, 1..10, so a
small value is ambiguous); `char-pc-guard` names the small ones only when `genus == UNIT_GENUS_PC` is tested in the same condition or a
`genus != PC` return sits right before the `switch` (btlSupport.c / btlEfficacy.c). `pc-call` is taken from every prototype parameter
named `pcId`; `genus-call` is not taken from every parameter *called* `genus`: `func_00280870`'s `genus` is a mask of genus bits (a `2`
there is the EC bit), so the rule lists its three real callees by hand.

## What the retail data showed

* The old `Arcanas` enum had no Temperance and no Devil, so Tower..Aeon were two too low (retail: Fool 1, Magician 2, ..., Death 14,
  Temperance 15, Devil 16, Tower 17, ..., Aeon 22); nothing used it. `Skills` covered 45 of 624 ids and was used in two files (datCalc.c's passive-skill flags, datPersona.c's empty slot).
* Element order (elementIds.h): the passive skills 0x1d0.. are Resist/Null/Repel/Absorb per element and FUN_00306e80 maps them to columns
  0..6, 8, 9; column 7 is the one Masakados (0x1fb) skips, so 7 is Almighty (not Light). Columns 10..15 are the ailments (Null Charm 0x1f2 -> 10,
  Poison 0x1f9 -> 11, Distress, Panic, Fear, Rage). The skill table's attribute column (SKILL.TBL) holds 16 for the healing skills,
  17 for buffs/debuffs, 18 for the rest, 0xff for the unused rows; FUN_00306e80 answers 100 for those three without a table.
* Affinity word: the AI condition table names the four class bits (MYMUKOU 0x1000000, MYHANSYA 0x2000000, MYKYUSYU 0x4000000, MYWEAK
  0x8000000); 0x10000000 is resist (rate 50); 0x20000000 is set on 25 enemy columns (Nyx Avatar and others) and FUN_00306e80 treats it
  like null/repel/absorb (kept as `AFFINITY_UNK_29`).
* `datCalcSetBadStatus` replaces the low 20 bits and ORs the top 12: a unit holds one ailment/DEAD at a time and DOWN is a flag
  (`UNIT_BADSTATUS_STATUS_MASK` 0xfffff, `_FLAG_MASK` 0xfff00000). Bit 10 (0x400) is the status the skill "Armed&Ready" sets
  (`UNIT_BADSTATUS_ARMED_READY`). 0x80274 is what btlCond_MYABLESKIL refuses (`UNIT_BADSTATUS_NO_SKILLS`).
* `FUN_00309490`'s results are the affinity class bits moved down from bits 24..26 to 8..10 (null 0x100, repel 0x200, absorb 0x400); the fusion tables in
  fclCombineMisc.c are the known special fusions (Messiah = Orpheus + Thanatos, Shiva = Rangda + Barong, Norn = the three Fates, Kohryu =
  the four gods), which also checks the persona table order. Persona 0xc0..0xdf are the party members' own personas (Io, Isis, Palladion,
  Athena, ...): `gDatPersonaPartyLearnTable` has one row each.
* The navigator skills read right where the battle menu looks for them: bcm_main.c tests `SKILL_ANALYZE`, `SKILL_ORACLE`,
  `SKILL_FULL_ANALYSIS`, bpc_main.c `SKILL_SUPPORT_SCAN` and `SKILL_THIRD_EYE`; k_support.c's dark-hour test is dorm minor 6 (Meeting Room),
  mall minor 1 and strip mall minor 1; the `(major, minor)` lists in k_fldrc.c / k_fldFrame.c group places that read as a set once named (the dorm's private rooms: Aegis, Mitsuru, Yukari, Fuuka ...; the Velvet Room as its own field).
* `BtlSkillData::effectKind` 0x10 is the All-Out attack: all six rows with it in the retail skill table are All-Out 2/3/4 and their L
  versions, which is what btlTarget.c's `isKind16` tests. The other kinds are read from FUN_00303130's switch (formula / fixed / 50 /
  percent of current / percent of maximum / drain / split over the hits / random heal); `unk_02` is the damage class (1 weapon skills, 2
  spells: the physical terms clear Power Charge, the magic ones Mind Charge), `costType` 1 = HP and 2 = SP, `type` 1 inflicts the badStatusMask
  (Bufu and Zio lines, the ailment spells), 2 cures (Patra, Salvation), 3 inflicts one bit at random.
* `FUN_003080c0(element)` is `1 << (element + 1)`, so the hit test's `mask & 0xe0001` is "no element / healing / support / other", `& 0xe` is
  physical and `& 0x100` Almighty; the Tetrakarn / Makarakarn buffs (0x11 / 0x12) are tested against exactly those (physical vs magic reflect).
* Equipment effect ids that the battle code gives away: HP up / SP up (10..50 and 100: `datCalcGetMaxHp` multiplies the count by the
  amount) and the effects that stand in for a passive skill (`datCalcHasSkill(unit, SKILL_FIRE_BOOST) || effect 0xad`; Boost, Counter,
  Auto-kaja, Resist ailment rows, in skill order).
* btlTarget.c's `canUseCharmAction` is `gBtlAiConditionTable[BTLAI_COND_MYHREC]`: the local's name is the earlier batch's guess; the table says MYHREC.
* Cross-checks: the Amicitia wiki's skill table (https://amicitia.miraheze.org/wiki/Persona_3/Skills, read through its API) lists the same
  ids (0x000-0x26F, passives from 0x1D0, Summer Dream 0x115, fusion spells 0x110-0x121, "about 150 entries are unused placeholders named
  like 0x008"); its field table (https://amicitia.miraheze.org/wiki/Persona_3/Fields) gave the names of the school / dorm / mall / strip
  mall / station / shrine / mansion / Godaigo / hospital / monorail / forest / Moonlight Bridge / Abyss of Time majors (and "Block N, Boss Room" for 51..56)
  and the minors of school, dorm, the malls and Godaigo (the names are the community's, marked as such in k_majorIds.h / k_minorIds.h; the
  Abyss of Time test `major == 0x27 && minor 1 or 3` sits next to Tartarus' first floor in k_command.c, as the wiki's 039 / 'Desert of Doors' predicts). megatenwiki's "Skills in Persona 3 FES" (https://megatenwiki.com/wiki/Skills_in_Persona_3_FES) sits behind a Cloudflare
  check; its archived copy agrees with the names (Brave Blade, God's Hand, Pralaya, Megidolaon, Black Viper, Morning Star, the Hama/Mudo lines).

## What stays a number (and why)

| class | left | reason |
| --- | ---: | --- |
| global flags at `datGetFlag` / `datSetFlag` / `datSetFlagOn` | 459 | only 23 flags have names (g_flags.h; 119 sites named); a flag name needs the semantics of the script that sets it |
| minor ids of the other majors, and minors outside a `major == X &&` pair | 186 | no names for them (Tartarus block floors 50/51, the shrine, hospital, monorail, the Abyss of Time blocks ...) |
| major ids 4, 5, 41..47, 16, 20 ... | 100 | no evidence for a place name yet (the wiki lists no names for them) |
| `charId` 1..10 without a genus guard | ~400 | a party member's pcId or enemy id 1..10 (the two spaces overlap) |
| composite status masks over more than four bits (0x180375, 0x100261, 0x180271, 0x10037f, 0x80271, 0xffeff, 0xe0001) | 8 | no role name from evidence; a six-term OR is not clearer |
| `datGetAuxData` / `datSetAuxData` slots | 42 | script variables; the slots have no names |
| equipment add-effect ids other than HP/SP up and the skill stand-ins (the race killers 0x24..0x30 / 0x90..0xa9, 0x31..0x42, 0x49..0x63) | 126 call sites | the help text (`datAddEffectHelp.bmd`) describes them, no name table exists |
| `BtlSkillData::flags` bits (`flags & 0x40`), `BtlAction::flags`, command-record flags | all | partly documented in comments, no name evidence |
| social link ids | 8 | the `PlayerSocialLink` enum has gaps (2, 3, 15, 20) and the event code that uses them is not understood |
| skill ranges `>= 0xc0 && < 0x100` (camp), `skillId + 0x2ce` (message offsets) | 5 | ranges and offsets, not ids |
| placeholder rows (SKILL_008 ...) | 24 skill, 74 recipe slots, 26 shop slots | the retail text is a placeholder or the slot is empty |

## Verification

* Every batch: the full `tools/verify.py` on the Linux build host (epyc, the CI-recipe container) compared with the report by
  address: 14,049 functions, **0 differences**, first-party 8,238 MATCH + 7 NONMATCHING, 0 COMPILE_ERROR. A replacement is by value and
  the enumerators are plain ints, so no function can move; the one compile problem found on the way (fclFacility.c redeclared
  `func_00170ed0` once an added include pulled in g_data.h) is why the three enums moved to small headers.
* Final gates (run on the tip below, <worktree> in the container):

Gates were run on `ff64c45` (the last code commit; the commits after it are this note). Evidence logs:
<worktree>{1,2,3,4,5}.log` (runs 1-4 on earlier tips, run 5 on the tip; all green).

| gate | result |
| --- | --- |
| full `tools/verify.py` against the report | 14,049 functions, **0 differences**; 8,238 MATCH + 7 NONMATCHING of 8,245 first-party; 0 COMPILE_ERROR |
| `reloc_audit.py --gate` | rc 0: 0 functions reference a call target other than retail's |
| `name_audit.py --gate` / `name_dupes.py --gate` / `name_truth` | rc 0 / rc 0 / no finding beyond the 86 baseline lines |
| `return_audit.py --gate` | rc 0, 0 new findings |
| `defuse_check.py --gate`, `proto_conflicts.py --gate --lint` | rc 0: 0 conflicts, 33 reviewed sites unchanged |
| `ninja protos lint literals data reloc defuse` | rc 0: literal audit 3,508 functions / 8,656 references / 0 mismatches; data audit **367 tables, 0 problems** (the recipe and shop tables included); lint 543 files, 0 findings |
| `plausibility_audit.py --gate --callcast --unions --unions2 --puns --launder --pragmas --rwslots --argcast` | rc 0, every findings |
| `eol_check.py f91da3a73` | 106 changed files, 0 with a wrong line ending |
| `pytest -q tests` | 1,216 passed, 4 skipped (incl. `tests/test_enum_sites.py`, 13 tests) |
| `configure.py --force-split` + `ninja` | rc 0, image SHA-1 `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb` **OK** |
| `link_report.py` | identical to: 251 units, 9,396 functions from C, 3,797 from retail bytes, 3 matched functions demoted by the link checks |


## Commits

* `ff64c45cd` More field major ids (mansion, Godaigo, hospital, forest, Moonlight Bridge, Abyss of Time, block boss rooms) and the Godaigo minors
* `83036eb2d` gBtlCharEventFlagIds is indexed by the party member id
* `bf3a45a30` enums-1 batch notes: counts per enum and module, site classes with evidence, what stays numeric, gate results
* `a1bfd9e0d` naming.md: GameIds table update
* `7bf72e595` Skill table enums: BtlSkillCost, BtlSkillType, BtlSkillDamageClass, BtlSkillEffect (read from FUN_00303130's switch and the retail skill table)
* `ef2c5c8a4` CONTRIBUTING: name game ids with their enumerators
* `03c637e42` ELEMENT_MASK_* for FUN_003080c0 results, equipment effect ids the battle code gives away (HP/SP up, skill stand-ins); batch notes draft
* `5da13d557` Field minor ids of the school, dorm and malls (community field table) at the (major, minor) pair tests
* `0704cae81` More site classes: persona/skill/status/hit/arcana ids, fusion-spell range; enum_sites report, rule table, tests; docs
* `095a35d88` Name the persona ids of the special fusion tables and the item ids of the shop stock tables (tools/enum_sites.py)
* `7092d98b9` AI skill-list bounds and switches, UNIT_BADSTATUS_NO_SKILLS, named game flags at the flag API (tools/enum_sites.py)
* `d6ed0e366` AI condition ids from the retail table (BTLAI_COND_*), PC ids on genus-guarded charId tests
* `1239db0c1` Move AiTactic, EquimentTypes and WeaponTypes to GameIds headers; fix the includes the sites need
* `9955d981a` Name unit genus, equipment/weapon types, AI tactics, calendar time/month/weekday and field major ids (tools/enum_sites.py)
* `91748703d` Name item ranges, PC ids, boss/enemy char ids, elements, status switches, battle/camera states (tools/enum_sites.py); status-identical
* `0871bb234` Name skill ids, status bits and affinity flags in the battle code (tools/enum_sites.py): skill-call 172, skill-cmp 57, skill-bound 32, badstatus 136, affinity 39; status-identical
* `27304342d` GameIds: skill, persona, character, arcana and item id enums generated from the retail name tables (tools/gen_game_ids.py); ElementId, AFFINITY_* flags, UNIT_BADSTATUS masks


## For the next batch

* Name more flags: start with `0x1319` (read by the hit/damage formulas only: weakness 125% vs 150%, attack multipliers, never set by C
  code), `0x1410`/`0x1421`/`0x1422`/`0x1424` (datCalendar, k_dungeon, h_memcard, itfMesManager) and the 0xa80.. calendar flag block.
* The other minors (`FldMinorId*`) from the retail map list (FIELD/MAP names exist only for majors 51..75 on this disc) and the wiki table.
* `char-cmp` for 1..10 needs the genus of the unit at each site; a typed `PcId`/`CharId` field (`BtlUnit::charId` is a `u16`) would let the
  compiler check it.
* The generated headers are the id lists a mod API can export as is.

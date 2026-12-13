# From a game edit to its retail data

Use the [worked index](data/modder-joins.tsv) to find an input, the script or message that uses it and the other sites an edit could affect. These are static examples from the US disc, Journey unless noted. They do not establish reachability or save compatibility. Test on a separate save.

[Rank prompt](#rank-prompt) · [Gift reaction](#gift-reaction) · [Chest entry](#chest-entry) · [Dialogue audit](#dialogue-audit) · [Block boundary](#block-boundary) · [Guardian floor](#guardian-floor) · [Terminal point](#terminal-point) · [Heal support](#heal-support) · [Request slot](#request-slot) · [Tired recovery](#tired-recovery) · [Shuffle pools](#shuffle-pools) · [Tactic label](#tactic-label) · [Field schedule](#field-schedule) · [Medicine](#medicine) · [Desk study](#desk-study) · [Monorail timer](#monorail-timer) · [Party slots](#party-slots) · [Reproduce](#reproduce)

IDs and floors are decimal unless prefixed. Rows, slots, procedures and pages are zero-based. Offsets are bytes from the named file or member, **not** from the enclosing pack unless marked PAC or PAK. SLUS addresses are guest VAs unless marked file. BF offsets start at the BF header; word PC = (offset − section 2 start) / 4. Resolve COMM IDs in [script commands](data/script-commands.tsv), and tag IDs as decimal rows of `gFrFontTagHandlers` in [bindings](data/bindings.tsv).

## Rank prompt

**1A. Change one answer's base EXP.** [Comu_BuildEventCandidate](../src/comuFunction.c) reads `copy1[6]` for a rank-up on link 6. At level 1 the first prompt in `EVENT/COMUPACK.PAK:comuTable.bin` directory slot 38 is at `0x80a8` (slot base +8). It names event 560 (+2), variant 20 (+4), not an award. [comuEventExec.c](../src/comuEventExec.c) sets the active link and can apply a pending rank-up before starting step 0. The level at payout can differ.

1. **Choice.** In `EVENT/E560/E560_020.PM2`, section 4 starts at `0xb4`, stride `0x3c`. For type 4 inspect frame +2, condition +`0xc`, packed message +`0x14` and selector +`0x19` (direct here). Records 68–69 pair text 4 and choice 5 at frame 113. The choice's high nibble 1 selects cut slot 0, not answer 1. The [message request](../src/Event/mt_evtMessage.c) stores the completed window's zero-based cursor there (`gScrMemory->i[200]`).
2. **Branch.** At frame 119, records 70–73 use [condition source 1](../src/Script/scrComuCommand.c) with key 0. Expected cursors 0/1/2/3 select texts 6/8/10/12. Frame 125 uses the same tests for 7/9/11/13. This describes enabled message processing, not a guarantee that a skipped scene runs the tags.
3. **Award.** In the matching `.PM1`, the section 6 BMD starts at `0x110`. Entry `i` is at `0x130 + 8*i`; unrelocated pointers are relative to `0x130`. The four frame-119 texts carry tag `0x29` on pages 2/1/1/2 at PM1 `0x5c2/0x6b4/0x7a3/0x8b0`. Argument 0 decodes to 15/0/0/0. For the first answer change the biased pair at `0x5c4`, preserving the second argument and token size. [itfMesCmdArg](../include/itfMesCmd.h) subtracts one from each byte, except high `0xff` means zero.

[Tag 0x29](../src/itfPanel.c) calls [datAddSocialLinkExp](../src/Main/g_data.c) even for zero. The active link, level 1–9 gate, matching Persona multiplier and next threshold limit determine the actual change. Nonzero amounts also select a sound; above the final threshold of 1000 the search runs past the three variants. Hangout progress instead selects `copy0` rows. COMM 234 takes an explicit link and amount. [Choice actions](#dialogue-audit) use a different operand.

## Gift reaction

**1B. Change the middle reaction's payout.** The [gift event](../src/Event/mt_evtCustomEvent.c) checks eligibility, filters the owned gifts and maps the menu choice through `work->slots`. In `comuTable.bin` slot 132 supplies the item; slot 116 gives a reaction score at `16*link + slot`. For link 6, slot 0 is item 4080 with score 10 at `0xe850`. On selection the handler takes the item. Only the first two cutoffs in slot 134 matter here: ≤0 gives outcome 1, otherwise ≤10 gives 2, else 3. The outcome also selects a jump frame. The score is not passed to the EXP routine.

`EVENT/SYS/AGERUPRE.PAK:agerupre.bmd` starts at PAK `0x100`. With `lowLines == 0` request `3*link + 7..9`; otherwise `3*link + 97..99`. For link 6, rows 25–27 have [tag 0x29](#rank-prompt) argument 0 at **member** `0xce6/0xdcb/0xf28`, and rows 115–117 at `0x2bfe/0x2d07/0x2e73`. Both triples decode to 0/10/50. Inspect `0xdcb` and `0x2d07` for the middle payout, not `0xe850`. All gifts routed to those messages share the change.

## Chest entry

**2A. Check who shares a pickup.** [The weighted picker](../src/Kosaka/Field/k_encount.c) returns a pointer to a 12-byte [EncounterGroupEntry](../include/Kosaka/Field/k_encount.h). [Placement](../src/Kosaka/Field/k_unit.c) keeps that same pointer as [FldObjectWork](../include/Kosaka/Field/k_fldObject.h) in `FldObject.work`. The group view's `unused` fields are not spare space. Read +0 weight, +2 ID/type (zero skipped), +4 unknown, +5 equipment variant, +6 item count, +7 flags and +8 parameter. Bit 0 selects model 1 instead of 0 and doubles weight under NO_SHADOWS. COMM 361 reads that bit, **not** `FldObject.active`.

[COMM 229/230](../src/Kosaka/k_command.c) expose type/count. COMM 232 gives equipment for IDs below 4000. For cash type 4021 it reports success without a stock change; COMM 416 reads +8. Otherwise it adds count, narrowing to `u16` before capping at 99.

In `BATTLE/ENCOUNT.TBL` only #1 area rows 2 and 8 reference object group 23 at +6; no #2 area rows do. In #4, `0xc3c4 + 180*23 + 12*2 = 0xd408` has weight 200, type 4001 at `0xd40a` and count 1 at `0xd40e`. Changing the type halfword changes one possible result on **both** floors. Keep total eligible weight positive.

## Dialogue audit

**7A. Redirect a reply without adding a persistent write.** Trace BF branches, calls and COMM 7/8/9 (test/set/clear). Also inspect the embedded BMD opening, chosen option and every reply. [Choice confirmation](../src/itfMesManager.c) runs tag `0x41` on the chosen row with the choice-action bit set. For [decoded arguments](../src/frTagTable.c) `(op,index,value,x)`, op 0 writes flag `base[index]+value` with x (bases 0, `0x400`, `0xc00`, `0x1000`, `0x1400`); op 1 sets the active link's reversed flag to x; 2/3 pass x as base EXP. Message tags `0x28/0x29` instead use argument 0 for the active link. Audit other tags too.

COMM 3 normally waits and publishes the cursor to the VM result register, not the C return value. A negative window handle returns success **without** publishing. See [dispatch and retries](engine-script-commands.md).

One bounded example: `FIELD/PACK/F006_002.PAC` has a [Talk A](../src/Kosaka/Field/k_event.c) record at `0x1b2c0` with message −1 and procedure 0 of member 3 (`ns006_002.bf`, PAC `0x1e5c0`). BF `0x148` chooses BMD row 1. Cursor 0 takes reply 2; a false equality test branches to label 0 and reply 3. Both close at COMM 2 (`0x170`). Procedure 0 uses only window commands and no CALL. In the BMD at BF `0x1c0` rows 0–3 use only tags 4, 8 and 63 (end, no-op, reveal speed). No persistent write was identified in this window.

Redirect just the first reply by changing the PUSHS halfword at BF `0x15a` from 2 to 3. For a swap also change `0x166` from 3 to 2. Preserve choice count, waits, close and offsets. Other talk records can reuse this procedure. Compare both paths and repeat after reloading.

## Block boundary

**3A. Follow 16F to 17F.** A single block length would miss these independent decisions:

- **Map and title.** `FIELD/TABLE/DUNGEONAT.BIN` uses absolute floor × `0x10`. Floor 15 at `0xf0` has (major, minor, script) (21,0,1); 16 at `0x100` has (21,50,0); 17 at `0x110` has (22,0,2). The byte at +`0xc` is the **script number** (`dungeonat%02d.bf`, not a block ordinal) and +`0xd` the **EPL pack** (`DNG%02d.EPL`, `0xff` = none): floors 35 and 44 are both major 22, minor 0 yet carry scripts 2 and 3, so a filter on the script number misses part of a block. List a block's floors from the stratum start floors (`sDungeonStratumFloors`, the next title marks the end) with the (major, minor) filter. [Party-ready dispatch](../src/Kosaka/Field/k_field.c) uses generated-floor scripts for minor 0 and requests the numbered script by that script number. Minor 50 instead starts proc 0 (`minor − 50`) from `FIELD/PACK/F021_050.PAC`. In [k_dungeon.c](../src/Kosaka/Field/k_dungeon.c) `sDungeonStratumFloors[1]` = 17 cues a Journey title during creation and reload. `K_FldDungeon_BeginNextFloor` compares the next row's map and increments the floor independently. Also inspect ENCOUNT and area music.
- **Gate.** PAC member 0 is `f021.bf` at `0x100`. Member 1 `h021_050.bin` at `0xbfc0` is the **hit table**, not the HBN. [k_event.c](../src/Kosaka/Field/k_event.c) indexes `hitId & 0x3ff`, stride `0x2c`. All non−1 flags at +0/+4/+8 must be set. After other interaction tests it can start the BF procedure at +`0x10`. Row 2 (PAC `0xc018`) requires 3520 and selects proc 13. Init checks 3520 at BF `0x4808`. In proc 13, COMM 132 (`0x4b84`) checks May 10 through January 31 inclusive in [calendar order](../src/datCalendar.c). If the result is not 1, IF branches to `0x4c10`; otherwise COMM 9 (`0x4bb0`) clears 3520. While clear, row 2 is ineligible. Clearing it does **not** advance the floor.
- **Stairs.** Row 0 selects proc 11. Follow the possible CALLs at `0x4b1c` to proc 36 and `0x7858` to proc 28. After the COMM 489 scenario check, the Journey branch includes a comparison to 16 (`0x6d54`, COMM 138 at `0x6d58`) among the tests for COMM 390 (`0x6d90`, fade out music). COMM 126 (`0x6da0`) requests the next floor. Earlier exits exist.
- **Selection.** In `VILLAGE.BF` the COMM 138 current-floor check at `0x2088` against 17 leads on equality to COMM 367 (`0x20a0`) selecting (1,16). This is not an added destination. See [Terminal point](#terminal-point).

## Guardian floor

**3B. Find the encounter, not just the boss map.** Journey 5F (`DUNGEONAT.BIN +0x50`) selects (51,4), script number 0, EPL pack 6. `FIELD/PACK/F051_004.PAC` member 0 `f051.bf` starts at PAC `0x100`. Offsets below are BF-relative unless marked.

- `minor − 1` selects init proc 3 at `0x57f4`. Phase 1 tests flag 3562 at `0x595c`. Equality to 1 enters setup with COMM 313 `(2,37)`, 314 and 501 at `0x5a00/0x5a14/0x5a28`; false branches to `0x5aa0`. Phase 2 reads the absolute floor with COMM 138 at `0x5b28` into slot 37. Its call to proc 56 can reach CALL 40 at `0xc77c`. Proc 40 tests 3562 **and** slot 37 == 5 (`0x7d14–0x7d30`).
- Follow the [hit table](#block-boundary), not an assumed init CALL. Member 1 `h051_004.bin` starts at PAC `0xfac0`. Row 1 (PAC `0xfaec`) requires 3562 **set** and selects proc 26 (`0x68a4`). [COMM 148](../src/Battle/battle.c) at `0x69fc` requests encounter 490 (`ENCOUNT.TBL` #0, file `0x4 + 28*490 = 0x359c`). COMM 166 at `0x6a00` waits and checks hero death, which has a separate shutdown path.
- Normal continuation sets 3108 (`0x6a20`), clears 3562 (`0x6a40`), then COMM 296 (`0x6a4c`) requests **floor 5, entry 1**. The preceding `490 + 2048 + 1024 + 0` builds flag 3562, not another encounter request. This is not a victory bit. [Save chunk 0x11](../src/Main/g_data_2.c) writes and restores `0x2c0` bytes of flags. Check initialization and other writers on re-entry, plus the separate [terminal](#terminal-point).

## Terminal point

**3C. Change a landing, not a random pad chance.** In `F051_004.PAC`, [hit](#guardian-floor) row 2 (PAC `0xfb18`) selects proc 23 without a required flag in that row. Init reads 3501 at BF `0x5884`. Proc 23 tests 3501 at `0x665c`; if zero, a path sets it at `0x6698`. Like 3562 it is in the saved flags chunk, but it guards a different operation.

1. `FIELD/SCRIPT/VILLAGE.BF` proc 0 tests 3501 (`429+2048+1024+0`) at `0x13a0`; when set, COMM 366 at `0x13b8` adds (block 1, floor 5). [COMM 367](../src/Yajima/y_misc.c) sets selection, not eligibility. The current-floor 5 test at `0x2188` leads to (1,5) at `0x21a0`. The file has 28 additions but 34 selection sites, including the [boundary case](#block-boundary).
2. On confirmation [y_stparts.c](../src/Yajima/y_stparts.c) looks up the visible entry at cursor + scroll by **pair** in `sStratumCfgEntryTable` (`0x6b4650`, 30 rows including two zero rows). (1,5) matches index 1 regardless of how many entries are visible. Start index + 1 = proc 2, not floor 5. A miss (−1) would become proc 0.
3. Proc 2 starts at `0x25e0`; if already on 5F it branches past the transfer. For [COMM 296](../src/Kosaka/Field/k_dungeon.c) at `0x264c`, `0x2644` pushes **entry 5**, then `0x2648` pushes **floor 5** (argument 0 is last pushed). Operand halfwords are `0x2646` and `0x264a`. Compare 10F: entry 4 and floor 10 at instructions `0x26c0/0x26c4`. Check the landing marker, not only the destination. The [battle return](#guardian-floor) uses a different entry.

## Heal support

**8A. Change the first HP test.** [Tactic ID 5](../include/GameIds/aiTactic.h) uses the PC BF in `BATTLE/AICALC.TBL` or `AICALC_F.TBL` #16 at `0xdc84`, not EC weights or #17. Both #16 images are identical. Actor 2 resolves to `AI_PC_002_005` (proc 4, BF `0xe650`). Actors 3/4/5/7/8/9/10 resolve to procs 13/23/32/41/50/59/69. Each wrapper is PROC, CALL 4, END. Searching just those wrappers for COMM misses the shared body. The index's `wrapper` rows give the CALL offsets.

An earlier attack path can end at `0xe76c`. Label 450 at `0xe778` pushes 0, 40, 1. [COMM 343](../src/Battle/btlAIScript.c) at `0xe784` consumes minimum HP 1, maximum percent 40 inclusive, mask 0. For this test the handler filters living PCs, compares `storedHp * 100` against `maxHp * maximumPercent` and uses `datCalcGetHp` for both the minimum and ranking. It picks lowest **absolute** HP, not lowest ratio. This is the first of nine COMM 343 sites here. To consider more candidates, change the signed PUSHS operand at BF `0xe77e` = TBL `0x1c402`, e.g. from 40 to 55. Do not confuse it with the later 80 test at `0x10ee4`. Edit both files if both scenarios are intended.

The result goes to local 39. If not −1, the script tests skill/item availability (251/252, element 16 for healing). One skill path uses COMM 265 (`0xe890` or `0xe8ac`), 113 (`0xe8c0`) then 253 (`0xe8c8`). An item path uses 266, 235 and 253. No candidate jumps via label 461 to `0xe968`, where the next test is (1,100,8). Later priorities and exits remain; the tail at `0x1183c` can CALL proc 3 (`AI_PC_002_004`). This is neither guaranteed healing nor an actor-specific edit.

## Request slot

**W5.3A. Change the hand-in and payout quantities for Elizabeth request 03.** Use the physical [FclShopSlot](../include/Event/Fcl/fclShopTypes.h), not the cursor position. The little-endian SLUS pointer at `0x7cd8f0` gives `0x6ad4c0` (file `0x5ad540`); the count at `0x7cd8f4` covers 100 records of `0x40` bytes. [fclShopFillRequestRows](../src/Event/Fcl/fclShopMisc.c) filters by required flags, availability, a cycle check for slot `0x37` and a nonzero printed number. That number, `reward.stat[5]` (signed halfword at +`0x3a`), is also the sort key. It equals the slot in all 100 US records. Check it again if the table has been edited.

- **Counts.** Slot 3 is at VA `0x6ad580`, file `0x5ad600`. The requirement starts at +`0x10`, the reward at +`0x20`. Their kind bytes (+`0x1a`, +`0x26`) both select items; the low halfword IDs (+`0x1c`, +`0x28`) are 4012 and 4009. To require two and give four, change only the count bytes at file `0x5ad61b` and `0x5ad627`. Keep the packed category and effect fields.
- **Stock.** `fclShopRequestRequirementMet` checks inventory. `req.flags & 1` separately gates consumption. [The shop](../src/Event/Fcl/fclShop.c) calls the consume and reward helpers with 0 to check, then on the payout path gives with 1 before completing the request (consume, set flags, remove). The checks don't reserve space for this payout: [datAddItemCount](../src/Main/g_data.c) clamps at 99. Test one short, exact, near cap and after reload. `datRemoveRequest` clears and sorts accepted slots; don't assume the subsequent `stat[4]` read still uses the original request ID.
- **Messages.** At +`0x30` and +`0x32` the title and description IDs select rows 3 and 103. [Help category 6](../src/nmCmdList.c) uses table slot 8, not necessarily handle 8. The file is `FACILITY/FCL_ELEVATORGIRL.PAK` member 9 (`msg/msg_quest.bmd`). The [camp](../src/Camp/_h_camp_system.c) also loads `FACILITY/MSG_QUEST.BMD`, identical here. At +`0x34` and +`0x36` feedback and reward instead use the current window: member 8 (`msg/msg_elevator_girl.bmd`), rows 168 and 68. These are observed member indices; the shop looks up cached files by path.
- **Substitutions.** Compare `fclShopSetRequestMessageVariables` and `fclShopSetRequestCurrentMessageVariables` with the [tag handlers](../src/itfPanel.c). Both help records use tag 26 with slots 3 then 2 (name variant, item ID), not requirement count slot 1. The reward record uses tag 3 twice, slots 5 and 6 (name, count). Changing a count variable won't rewrite fixed wording. Check both copies and both windows.

## Tired recovery

**W5.4A. Change stamina and recovery independently.** [btlRollPartyFatigue](../src/Battle/battle.c) takes the integer part of `1.2f*level + 0.5f*level`, adds 1–8, then clamps to the unsigned halfword pair in `BATTLE/AICALC.TBL` #9 at `0x374 + 4*pcId`. PC 1 starts at `0x378`. Raising a bound helps only rolls affected by the clamp. Doubling and skill bonuses come later. The result initializes both the current and saved counters. The morning sequence clears the double flag before rolling; COMM 498 also rerolls. Avoid changing the shared camera constant.

[Battle](../src/Battle/btlMain.c) and [field teardown](../src/Kosaka/Field/k_encount.c) have separate Journey drains. Flag 370 skips the battle check; flag 3106 skips the field roll (`RpRandom() % 100 < 50` per eligible unit). Don't assume both ran. At zero, eligible PCs can become TIRED (3). [datSetPhysicalCondition](../src/Main/g_data.c) seeds `aux[pcId+15]` on entering TIRED and restores the saved fatigue counter on leaving it.

[clndUpdatePartyConditions](../src/datCalendar.c) skips scheduled PCs. TIRED can become SICK (`RpRandom() % 100 < 21`, except Aigis); otherwise the code subtracts 25–44 from that aux slot and floors it at zero. The subtraction occurs in two arms. To clear the counter in one such pass, lower just the TIRED seed to 25 (US SLUS VA `0x16d7b0`, low immediate), not the initial stamina or the SICK seed at `0x16d7c8`.

Zero recovery balance or the hero cure selects **NORMAL (0), not GOOD (1)**. This isn't necessarily the final condition. `aux[pcId+25]` at 100 or more can force GREAT except for Aigis. Check the hero force flag and later scheduled setters too. Help flags select messages, not condition values: even a name ending in `TO_GOOD` can describe a transition to NORMAL. On recovery from SICK the bonus flags take priority over the cure for help selection.

## Shuffle pools

**W5.7A. Make more room for suits.** [btlTargetRollShuffleTime](../src/Battle/btlTarget.c) controls the trigger, not the deal. After the tutorial, kill, encounter and head-action checks, the Journey roll uses `BATTLE/AICALC.TBL` #6 (`0x2e4`): byte `min(kills-1,8)` plus, for positive ALL_OUT kills, byte `9+min(allOutKills-1,5)`. This is separate from the animation rates.

1. [sflRootBuildCardList](../src/Main/Battle/Result/sfl_root.c) scans `PERSONA.TBL` #0. For the ordinary pool `flags & 0xdb` must be clear. The base level must be within `[max-limit,max]` and below the hero threshold. `max` is the highest counted enemy level. The limit is 10 when `max < 50`, otherwise 15 (20 on double draw). In Journey, hero levels 1–9 use `sCardLevels[hero-1]+1`, otherwise `hero-5`. Before the five samples with replacement, a separate roll can replace the pool with the lowest qualifying level above the hero (`% 100 < 10`, not on double draw). Example: encounter 1, only enemy 1 at level 2, hero level 2, ordinary first deal → candidate 46. This doesn't guarantee an award.
2. `ENCOUNT.TBL` #0 row 1 +`0x18` (file `0x38`) selects rank 1 **directly** in [sSflCardRankRows](../src/Main/Battle/Panel/sfl_data.c), `0x68d140 + 10*rank`. Lower chance A at VA `0x68d14b` to request the first Persona less often. B requires A. C enables curses subject to gates and Hard doubling; D can curse additional suits. Rank 1 has 423 physical references, 81 with a nonzero enemy slot. These aren't 423 known fights. Audit a different rank before redirecting just one encounter. Fixed tutorials and reserved redraws differ.
3. The shuffle profile comes from `actionRows[slotLimit][rank->shuffleProfileColumn-1]` (`slotLimit` priority: level-eligible Persona 0, curse 1, reserved 2, other 3), which gives `work->shuffleProfileIndex` into `rewardRows[...]` ([sflRootBuildCardList](../src/Main/Battle/Result/sfl_root.c)). That row is a profile (card-count bounds for mode 2, command-rate and speed choices), not a reward. Reserved white cards are type 2. Unfilled positions get type 1 suits. The so-called blank ranges at `0x68dd20 + 8*rangeRow` give **suit ranks**, columns 0/3/1/2 for Sword/Coin/Wand/Cup. Inclusive spans 2–4 use `spanWeights[span-2]` and need a positive weight sum. Check Cup rerolls and the identical-hand adjustment. A roll threshold isn't a final visible share.
4. The extra mode-2 test (`BrCardWork.flags & 0x2000`) compares the first five `SflCardRange` rows to `enemyLevel`. [Battle](../src/Battle/btlMain.c) divides `levelSum` by positive `killCount` before setup. The picker fetches by **match ordinal**, not matching row. With average 35 only Journey row 2 matches, yet ordinal 0 reads row 0. This is a static example: reachability is unverified. Don't edit that table for the ordinary pool.

[Post-pick double draw](../src/Main/Battle/Result/br_root.c) uses a different bit (`0x200`), its own table and disqualifiers. If not doubled, separate last-chance tests use a roll below 3 for level-locked Personas or below 10 for cursed suits and white cards.

## Tactic label

**W5.8A. Shorten a tactics label.** [sBcmTacticNames](../src/Main/Battle/Cmd/bcm_main.c) uses tactic ID minus one. ID 9 means pointer index 8, VA `0x684f20` → `0x684ed8` (file `0x584f58`). The observed string uses eight bytes plus NUL. `Wait` plus NUL fits that extent. Audit shared references before changing a string. For a longer label relocate and repoint rather than assuming spare bytes. Check operation descriptions, list, detail, highlight and redraw.

[frFontCreateTextList](../src/_frFont.c) reads glyphs, not BMD commands. Bytes at or above `0x80` consume a trail byte, even `0xf*` leads. No tag dispatch, UTF-8 conversion or automatic wrapping. Use complete glyphs and avoid controls. Printable ASCII uses byte minus 32 except space (`0x1f7`). For message tags see `frFontBuildText` instead.

Slot 2 initially shares `FONT/FONT0.FNT` with slot 0 but has a separate height byte at `0x7cd4fa`. From the [font header](../include/fr_font_internal.h), the first bearing pair starts at `dataOffset + 64*entryCount + 4`. With proportional metrics, no extra scaling or spacing and no slot-2 kerning, nominal summed advances are 97 pixels originally and 50 for `Wait`. This isn't a box width or a promise of fit. Test actual rendered placements.

## Field schedule

**W5.9A. Allow Monday for the established Tanaka route.** [h_campHasCalendarEntry](../src/Camp/_h_camp_system.c) checks a **calendar date**, not field NPC eligibility. Both US item banks have 91 calendar rows in #12 (`0x88dc`, stride 12). The calendar matches month and day, then displays the label indexed by type if the flag is zero or set. March type 19 bypasses that flag check. A date can also pass via the separate `datGetSocialLinkDate` meeting list.

Neither #12 contains a zero month. The first zero on a full stride scan is probe 94 at `0x8d44`, inside #13 name 0. Don't count the extra probes as events or overwrite them as a sentinel.

1. Use `FIELD/TABLE/COMUTBL.BIN`, not COMUPACK. [K_Data_FindActiveComuRecord](../src/Kosaka/k_data.c) searches a `0xffff`-delimited group backwards for a matching map and date window, no active exclusion and at least one active requirement (−1 entries ignored). On a row's start date it compares current time against `lastTime`, initially Dark Hour. The row's time isn't a recurring hour mask.
2. In group 67, row 137 (`0x4480`, stride `0x80`), change only `excludeFlags[6]` at `0x44bc` from Monday flag 2568 to signed −1. Keep requirement 1792 (`1024+32*24`, rank 1 flag A) and exclusion 1817 (`1040+32*24+9`, rank 10 flag B); see [the flag writers](../src/Main/g_data.c). Preserve time gates 2692/2691/2695, the other weekday exclusions and 444/2803. The [evening sequence](../src/datCalendar.c) clears those three time flags, not necessarily 444/2803. Leave row 135 (a different group for slot 52) alone. Removing one veto neither forces an event nor restricts meetings to evenings.
3. Map (8,1), slot 52 needs an [FBN anchor](engine-field-actors.md). In `FIELD/PACK/F008_001.PAC` member 10 (variant 000), row 29 at PAC `0x39308` has editor model (4,65535) and resource ID `0xc34`. [The loader](../src/Kosaka/Field/k_fldFBN.c) resolves the Talk B model (5,3751) there. Check the active variant before diagnosing a missing NPC.
4. For this row [msgId = −1](../src/Kosaka/Field/k_event.c) selects `FIELD/SCRIPT/NPCCOMU.BF` proc 21 (`0x10e00`). COMM 218 at `0x10e10` reads link 24's level. Nonzero branches to `0x114a4`; COMM 7 at `0x114f8` tests 2691, not Monday. On the choice 425 path, cursor 0 leads to COMM 221, 222 and 234 at `0x11550`, `0x11570`, `0x1157c`. Preserve the other paths. Reload the field after April 16 with rank 1–9 and the required flags. Compare Monday evening with Tuesday and blocked Wednesday, then check time advance and save/reload.

## Medicine

**W6-04a. Find the heal shared by several items.** `ITEM_MEDICINE` (4001) uses skill **400**, not `SKILL_MEDICINE` (401). The [item lookup](../src/Main/g_data.c) subtracts 4000. In `EVENT/ITEMTBL.BIN` block 6, the [skill ID](../include/Main/Battle/Data/datCalc.h) is the word at `0x5a58 + 28*(item-4000) + 8`. For 4001 that's `0x5a7c`. Of the 224 records, items 4001, 4111 and 4194–4204 reference skill 400; 4002 and 4110 reference 401. A reference doesn't establish that the item is obtainable.

In `BATTLE/SKILL.TBL` block 1 the [skill row](../include/Battle/btlSkillData.h) starts at `0x4f4 + 44*skill`. For 400, read the HP effect at `0x49c5` and signed halfword power at `0x49c6`. To experiment with a shared half-max heal, compare the fixed kind (5) with `BTL_SKILL_EFFECT_HEAL_PERCENT_MAX` (11) and check the power in the local details. The [HP calculation](../src/Main/Battle/Data/datCalc.c) then uses max HP × power / 100, with a minimum of one. This isn't an isolated item edit. Check both [battle](../src/Battle/btlEffect.c) and [camp](../src/Camp/_h_camp_comu.c) consumers and review help text separately.

## Desk study

**W6-05a. Change the first Academics award.** Searching only for the direct stat adder (COMM 207) misses this path. `FIELD/PACK/F007_001.PAC` member 0 starts at PAC `0x100`. In the BF, desk proc 112 can CALL proc 122 (`0x1c320`) at `0x1b3d0`, `0x1b598` or `0x1b778`. At `0x1c3bc` [COMM 118](../src/Kosaka/Field/k_dungeon.c) takes event 829, variant 2, subvariant 0, last push first.

In `EVENT/E820/E829_002.PM2`, section 4 starts at `0xa4`, stride `0x3c`. Rows 22 and 23 are type 41, [custom kind 2](../include/Event/mt_evtIds.h), mode 0, stat 0. At frame 42, row 22 (`0x5cc`) supplies four signed amounts at `0x5e8`–`0x5eb` (+`0x1c`). For a uniform first award adjust all four, not the second quartet at `0x624` (row 23, frame 64).

The [parameter task](../src/Event/mt_evtCustomEvent.c) selects a bucket at thresholds 40, 70 and 90. Mode 0 requires a positive amount; stat writes also require `EVT_FLAG_PLAY_MODE`. Don't add the two records to predict a guaranteed payout. At frame 43, row 25 [branches on physical condition](../src/Event/mt_evtMain.c): its six targets at `0x694` lead to frame 52 for sick, slightly sick or tired and 56 for normal, good or great. Check both paths.

## Monorail timer

**W6-09a. Locate the seconds operand and distinguish two battle returns.** The COMM 418 example in the command index points to `F031_001.PAC`. All seven `FIELD/PACK/F031_001.PAC` through `F031_007.PAC` have identical BF member 0 at PAC `0x100`, but their [hit tables](../src/Kosaka/Field/k_event.c) in member 1 at `0x2580` differ. Patching only the first copy misses the following example.

- In 005, hit row 2 (PAC `0x25d8`) requires flag 3636 and selects proc 12 (`eve_151`, BF `0xffc`). The signed short at **BF `0x1166`** (PAC `0x1266`) feeds [COMM 418](../src/Yajima/y_misc.c) at `0x1168`. The [clock task](../src/Yajima/y_stparts.c) takes seconds. COMM 419 checks loading, 420 requests start and 422 requests a freeze.
- In 007, row 1 requires flag 3638 and selects proc 13 (`eve_153`, BF `0x1238`). That isn't the only reference: 006 row 1 also selects 13. Proc 13 requests Priestess (encounter 416) at `0x139c`; proc 12 requests encounter 461 at `0x11d4` after creating the timer.

Both [COMM 148 battle calls](../src/Battle/battle.c) are followed by COMM 166, which can divert to the death script on hero defeat. On continuation, [COMM 487](../src/Kosaka/k_command.c) latches whether the clock reads zero. **Order matters:** proc 13 calls 487, 421 (stop), 488 at `0x13a4`, `0x13a8`, `0x13b0`. Proc 12 calls 487 and 488 at `0x11dc`, `0x11e4`; its stop at `0x11f4` is on the result-2 path only.

COMM 488 returns VM result 1 without expiry. On latched expiry it waits through the 90-tick phase and fade check, starts `FIELD/SCRIPT/FIELD.BF` proc 1 (`0x5c90`) and sets VM result 2. This isn't the native completion return. [IF jumps on false](../src/Script/scrTraceCode.c): the result-2 comparison falls through on equality, otherwise branches to `0x1220` or `0x13e8`, respectively for procs 12 and 13. In the shared death procedure, flag tests 490–492 select variants of event 80 before COMM 396. Don't change that shared procedure for a local timer edit. [Field battle state 15](../src/Kosaka/Field/k_event.c) and [battle end mode](../include/Battle/battle.h) have their own zero-seconds checks.

## Party slots

**Seed companions in slots 0-2 only.** `gGlobalWork.partyIds[4]` holds companions, never the hero; [kwlnInitGameData](../src/Kernel/Kwln/kwln.c) clears all four for a new game. COMM 133 ([datScrCmdAddPartyMember](../src/Main/g_data.c)) fills the first free slot of 0-2 and replaces slot 2 when all three are used; the [field spawn](../src/Kosaka/Field/k_unit.c) and the [battle panels](../src/Main/Battle/Cmd/bp_res.c) read three slots. [CALL_BATTLE](../src/Battle/battle.c) puts the hero at `startInfo.partyUnits[0]` and writes stored slot `i` to `partyUnits[i + 1]` for all four slots, but [BtlStartInfo](../include/Battle/btlStartInfo.h) has four entries: a nonzero slot 3 would write `partyUnits[4]`, one past the array (the slot of `enmUnits`). This is a static edit hazard, not an observed retail overflow. A starting-party seed writes at most three companion ids to slots 0-2 and leaves slot 3 at 0; it must run after that clear, not before it.

## Reproduce

```sh
python tools/gen_modder_joins.py --check
P3_RETAIL_ELF=/path/to/SLUS_216.21 python tools/gen_modder_joins.py --check
python tools/gen_modder_joins.py --iso DISC.iso --check
python tools/gen_modder_joins.py --iso DISC.iso --details
```

`--check` never writes. Offline it checks the public digest, metadata, C tables and registry coordinates. With the US ELF it also checks the executable digest, table bytes and dispatch bindings. Only the US disc can reproduce all joins and the private digest. For tests set `P3_RETAIL_ELF` or `P3_BINDING_ISO` as appropriate. With `--iso` alone the generator refreshes the [index](data/modder-joins.tsv) and [summary](data/modder-joins-summary.tsv). `--details` instead writes the same rows with decoded values to ignored `build/bindings/modder-joins.tsv`. Keep that file private. Summary digests cover the complete TSVs including header and LF terminators.

`ticket` is the example ID. `bank` identifies the occurrence: `#` indicates a pack member or battle block. SHA-256 covers that payload, otherwise the whole file. `offset_or_va` is hex, local to the bank except SLUS guest addresses. `joins` contains decimal `key=value` fields; −1 denotes an absent slot, flag or match. The generator checks selected instructions and straight-line constant expressions, not arbitrary control flow.

- PM2 `branch`: match `frame`, `source`, `key` and `expected` cursor to `row`; `answerSlot` applies to the choice. `message.pages` counts pages or options and `tagN` counts decimal tag N. `award.operand` locates the first biased argument.
- BF `branch`: `id` is a label, `target` a BF byte offset. `pc` always counts section-2 words. For `hit`, `member` gives the PAC byte offset of the hit table and `bf` the procedure start in member 0.
- `terminal` starts at COMM 366: `guard` is the local flag ID, `row` the static pair index, `va` its address, `begin` the destination procedure start, `landing` the COMM 296 site and `entryArg`/`floorArg` the operand offsets. `selection` starts at COMM 367.
- AI `wrapper` identifies a CALL and its target procedure ID. `hp.operand` and `hp.tableOperand` locate the same maximum-percent input relative to BF and TBL respectively.
- W5 `requestTable` gives the pointer cell, `va` the first record and `countOffset` the count cell. `request.operand` gives the printed-number VA. In `requirement` and `reward`, `countOffset` and `idOffset` locate the quantity byte and ID halfword. `messageId.entry` is a PAK member index and `row` is a BMD index. `variable.operand` locates the biased slot argument inside the named BMD.
- `clamp.actor` indexes the PC roll bounds. `encounterRank.rows` counts physical references. `rank.operand` is chance A. `extraMatch` is hypothetical: `row` matched the level test; `slot` is the ordinal and `target` the fetched row VA. `label.row` is the pointer index and `slot` the font slot.
- `calendar.target` is the first zero month probe, not a row address to edit. `schedule.operand` is the Monday exclusion; `flag0` and `flag1` are the preserved link gates. `anchor` uses PAC offsets, `entry` the member index and `member` its start. `talkB` and the command and branch offsets are relative to the loose BF.

# From a game edit to its retail data

Use the [worked index](data/modder-joins.tsv) to find an input, the script or message that uses it and the other sites an edit could affect. These are static examples from the US disc, Journey unless noted. They do not establish reachability or save compatibility. Test on a separate save.

[Rank prompt](#rank-prompt) · [Gift reaction](#gift-reaction) · [Chest entry](#chest-entry) · [Dialogue audit](#dialogue-audit) · [Block boundary](#block-boundary) · [Guardian floor](#guardian-floor) · [Terminal point](#terminal-point) · [Heal support](#heal-support) · [Reproduce](#reproduce)

IDs and floors are decimal unless prefixed. Rows, slots, procedures and pages are zero-based. Offsets are bytes from the named file or member, **not** from the enclosing pack. BF offsets start at the BF header; word PC = (offset − section 2 start) / 4. Resolve COMM IDs in [script commands](data/script-commands.tsv), and tag IDs as decimal rows of `gFrFontTagHandlers` in [bindings](data/bindings.tsv).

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

- **Map and title.** `FIELD/TABLE/DUNGEONAT.BIN` uses absolute floor × `0x10`. Floor 15 at `0xf0` has (major, minor, block) (21,0,1); 16 at `0x100` has (21,50,0); 17 at `0x110` has (22,0,2). [Party-ready dispatch](../src/Kosaka/Field/k_field.c) uses generated-floor scripts for minor 0 and requests the block script by block ID. Minor 50 instead starts proc 0 (`minor − 50`) from `FIELD/PACK/F021_050.PAC`. In [k_dungeon.c](../src/Kosaka/Field/k_dungeon.c) `sDungeonStratumFloors[1]` = 17 cues a Journey title during creation and reload. `K_FldDungeon_BeginNextFloor` compares the next row's map and increments the floor independently. Also inspect ENCOUNT and area music.
- **Gate.** PAC member 0 is `f021.bf` at `0x100`. Member 1 `h021_050.bin` at `0xbfc0` is the **hit table**, not the HBN. [k_event.c](../src/Kosaka/Field/k_event.c) indexes `hitId & 0x3ff`, stride `0x2c`. All non−1 flags at +0/+4/+8 must be set. After other interaction tests it can start the BF procedure at +`0x10`. Row 2 (PAC `0xc018`) requires 3520 and selects proc 13. Init checks 3520 at BF `0x4808`. In proc 13, COMM 132 (`0x4b84`) checks May 10 through January 31 inclusive in [calendar order](../src/datCalendar.c). If the result is not 1, IF branches to `0x4c10`; otherwise COMM 9 (`0x4bb0`) clears 3520. While clear, row 2 is ineligible. Clearing it does **not** advance the floor.
- **Stairs.** Row 0 selects proc 11. Follow the possible CALLs at `0x4b1c` to proc 36 and `0x7858` to proc 28. After the COMM 489 scenario check, the Journey branch includes a comparison to 16 (`0x6d54`, COMM 138 at `0x6d58`) among the tests for COMM 390 (`0x6d90`, fade out music). COMM 126 (`0x6da0`) requests the next floor. Earlier exits exist.
- **Selection.** In `VILLAGE.BF` the COMM 138 current-floor check at `0x2088` against 17 leads on equality to COMM 367 (`0x20a0`) selecting (1,16). This is not an added destination. See [Terminal point](#terminal-point).

## Guardian floor

**3B. Find the encounter, not just the boss map.** Journey 5F (`DUNGEONAT.BIN +0x50`) selects (51,4), block 0, effect 6. `FIELD/PACK/F051_004.PAC` member 0 `f051.bf` starts at PAC `0x100`. Offsets below are BF-relative unless marked.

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

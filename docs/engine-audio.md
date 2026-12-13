# Follow battle music, field music and sound effects

[Engine guide and address key](engine-for-modders.md) · [Script commands](engine-script-commands.md) · [Agi visual effect](engine-skill-effects.md)

**Worked edit:** To request [Master of Shadow](bgm-tracks.md) for the Journey Reaper encounter, change the halfword at **`BATTLE/ENCOUNT.TBL` offset `0x3772`** from `00 00` to `02 00`. Selector **2** → music ID **27** → `27.ADX`. Music ID **2** names `26.ADX`. All users of that row share the choice.

## Encounter music selection

`btlLoadResourceDesc` in [battle.c](../src/Battle/battle.c) uses descriptor 4 of `gBtlResDescs` (VA `0x692fe0`): BTL `BATTLE/ENCOUNT.TBL` for Journey or `BATTLE/ENCOUNT_F.TBL` for Answer. Each block starts with a length word. Source advances by `align16(4 + length)` and the copy by `align16(length)`. Block 0 has `0x7000` data bytes → `gEncountTbl` (pointer slot VA `0x7ce4a8`): 1,024 rows of 28 bytes.

`btlSoundPlayBgm` in [btlSupport.c](../src/Battle/btlSupport.c) reads `startInfo.enmUnits->encountId`. The **file offset** of the `u16` selector is `4 + 28 × encountId + 0x16`. In both files Reaper `0x1fa` at `0x3772` has 0; Priestess `0x1a0` at `0x2d9a` has 2.

| Encounter selector | 2 | 3 | 4 | 5 | 6 | 7 | 8 | Anything else |
|---|---|---|---|---|---|---|---|---|
| `BgmId` | 27 | 28 | 29 | 30 | 31 | 113 | 114 | Journey 2, Answer 106 |

Battle mask `0x40` gates the BGM helpers. Check the INIT fade and UNITCREATE packet wait. `btlMainUpdateStateExit` waits for packets and the support record; `btlSoundStopBattleBgmAndChannels2To4` stops channels 2–4 and BGM when enabled.

**Results are separate.** `brRootUpdateBattleResultTask` requires flag `0x2000` from `brRootRequestIntro` and the corresponding card/archive load in `completedFlags`. With work flag 2 (Shuffle Time result copied from result mask 1), it needs completion mask 1 and requests ID 78. Otherwise it needs completion mask 2 and requests ID 60. `78.ADX` and `60.ADX` are separate files with identical retail SHA-1 `ff31c9d65c919cf44ef02df7e015708cb2b21bee`.

## Field music and party orders

`K_FldFrame_StartFieldBgm` exits if `gFldBgmDisabled` equals 1. Above floor 1, a positive auxiliary word `aux[1]` wins, narrowed to `s16`. Otherwise read each list as **minimum floor → ID**, first qualifying floor wins:

- Journey: `401→70, 400→1, 290→1, 255→75, 215→74, 165→73, 115→72, 65→81, 17→70, 2→1, 1→71`. Floor 17 thus selects `70.ADX` at BGM `0x8262800` absent an override.
- Answer: `161→100, 131→99, 101→98, 71→97, 41→96, 21→95, 2→94, 1→101`.

In DATA `FIELD/SCRIPT/FIELD.BF`, procedure 14 `order_to_change_bgm` is at BF `0x230`, word PC `0x97e` → BF `0x80a8`. Each choice pushes its ID then 1 for COMM 277 (store `aux[1]`), then the ID again for COMM 389 (play now). **Change both ID operands** to keep immediate and resumed music consistent.

| Choice | Original ID | First `PUSHS` operand | COMM 277 | Second `PUSHS` operand | COMM 389 |
|---|---|---|---|---|---|
| 0 | 102 | `0x81fe` | `0x8204` | `0x820a` | `0x820c` |
| 1 | 103 | `0x8226` | `0x822c` | `0x8232` | `0x8234` |
| 2 | 104 | `0x824e` | `0x8254` | `0x825a` | `0x825c` |
| 3 | 105 | `0x8276` | `0x827c` | `0x8282` | `0x8284` |

Offsets are BF-relative. `aux[1]` is **shared script scratch**. `f007.bf` clears it in `call_tartaros` (COMM 277 at `0x18b2c`). In `ns034_001.bf`, procedure 5 `party_tiredness` also reads, modifies and writes it (`0x3534–0x3558`). Overlap with a floor override is unverified.

Outside dungeons, check the Dark Hour exceptions first, then flag `0xe00` → 19, `0xe60` → fade, monorail or `0xeef` → 20, followed by scene, time and date tests. `K_FldEvent_UpdateFldEventTask` uses the hit table's `bgmId` for an **area name**, not this music decision.

[COMM 7, 8 and 9](data/script-commands.tsv) test, set and clear flags (`scrCommand_IS_FLAG_SET`, `scrCommand_SET_FLAG_ON`, `scrCommand_CLEAR_FLAG`). `f033.bf` at BF `0x7c8` can set `0xeef`; `EVERYDAY.BF` at BF `0x1dec`, `0x1e0c`, `0x1e4c` clears `0xe60`, `0xe00`, `0xeef` respectively.

## Music ID → filename

Read the **first pointer only** in `sBgmAdxStrings` at VA `0x5d4014 + 12 × id`. Valid IDs are 0–115 with a non-null pointer. Both `H_Snd_PlayBgm` and `H_Snd_StartChannel` index unchecked. There are 116 three-word rows, 109 non-null first pointers and 83 distinct filenames in BGM.CVM. Row 115's third word is 1, not a file pointer.

| First pointer names | IDs sharing the name or hole |
|---|---|
| `01.ADX` | 0, 1 |
| `26.ADX` | 2, 4, 5, 6, 8, 10, 12, 14, 16, 18, 26, 33, 34 |
| Null | 3, 7, 9, 11, 13, 15, 17 |
| `THEME.ADX` | 41, 42, 47, 48, 49, 57, 58, 59, 64, 65, 66, 67, 68, 69 |

All other valid IDs use decimal `%02d.ADX` (minimum two digits). ID 2 at VA `0x5d402c` → `26.ADX` (BGM `0x4b0f000`); 27 → `27.ADX` (BGM `0x4d3e800`). `HSND_BGM_NONE` (−1) means no active BGM, not a stop request or a table index.

In [h_snd.c](../src/h_snd.c), a repeated active ID need not start anything. On change, the game updates channel 0, saves the prior raw ID in `priorRawBgmId` and records the new name **before** flag `0x141e` can skip file start. COMM 482 observes logical state, not audible playback.

**Flag `0x141e` is a skip, not a queued retry.** No dedicated setter or clear was found in US retail. The search covered C setters and computed IDs, calendar and event tables, message tags and all 628 `FLW0` occurrences. After folding additions, none of the 20,431 COMM 8 calls selects this flag (4,907 sites after deduplicating banks through the end of code). All nonconstant COMM 9 arguments come from VM slot 91 in `equip_transfer`; its script writes select equipment flags. `datApplySaveChunk` can replace the bit from chunk `0x11` (size `0x2c0`, payload `+0x280`, mask `0x40000000`). `datClearFlagAll` in `kwlnInitGameData` and `kwlnResetGameDataForNewCycle` clears it; the new-cycle list does not restore it. These are not evidence of a normal scene setting it.

**To start the same ID after a skip:** clear the flag **and** change the active-ID test. For example, in a mod script use COMM 9 (`0x141e`), 390 (stop BGM with a fade duration), then 389 (the desired valid ID). The stop clears `active` and sets `id = −1` on an active channel. Alternatively, request after poll status 3 clears `active`, or after a different ID becomes current. Clearing the bit alone does nothing: COMM 389 also checks the current ID, and the channel-0 update does not replay `priorRawBgmId` or dispatch a start just because the state is 1 (`HSND_CHANNEL_NO_UPDATE_ACTION`: no action pending). Channel 0 polls playback status. Only channels 2–5 use the `HSND_CHANNEL_START_ON_UPDATE` / `HSND_CHANNEL_STOP_ON_UPDATE` switch.

`H_Snd_StartChannel` rebuilds the `BGM:` path. The retained handle comes from `0054d030` (work size `0054d080`); `0054d1a8` receives −50 when ducking, otherwise −30. ID 61 changes the `0054d220/0054d2b0` pair to 1/10 instead of 30/55. `0054d0a0(handle,"BGM:filename")` is the filename handoff. Preserve the header and loop metadata.

On this channel-0 start path, after the duck argument and path construction:

1. If `0054d130(handle)` is nonzero, call `0054d118(handle, 0)`.
2. Call `0054d238(handle, 1)`, then `0054d220` and `0054d2b0` with the pair above.
3. Hand off the path, issue `0054d208(handle, 1)`, then mark active and set state 1 (`HSND_CHANNEL_NO_UPDATE_ACTION`). The changed-ID request also issues `0054d208` before checking the suppression flag.

This is call order, not a claim about units or success. For the extra clear in `H_Snd_StopChannelNow`, use the [channel map](bindings.md#sound-and-fonts), not the channel-0 start path.

In `H_Snd_Update`, poll 3 clears active; 4 stops then attempts restart. Stopping active channel 0 stores −1 first, so the signed lookup can hit VA `0x5d4008` (word `0x58`). That is not a known successful retry. The countdown calls `0054d118`, not the filename function.

## Voice and ambience are different paths

- **Voice archives:** the return to the field requests DATA `SOUND/V490001.AFS` in partition 2 with a default buffer. The finished check destroys the task. Boot also uses partition 6. `btlVoiceLoadAfs` preloads `v450001`–`v452001` in partitions 3–5. SCENESET registers preload checks, not playback. AFS playback later passes through `0054d0b8`.
- **Support messages:** `btlMainInitStateUnitLoad` and `btlSoundCreateBankLoadPacket` select `gBtlSupportVoiceBankFiles` (VA `0x697b90`): BTL `SND_BENC/BSV401.BVP` (0, Mitsuru), `BSV402.BVP` (1) or `BSV402_AEGIS.BVP` (2, scenario override). Assist slots are 4, 6, 6. `BSV401.BVP` word `+4` → `0x1850`, `MSG1` at `0x1858`: assist messages, not an SPU effect bank.
- **Ambience:** `K_FldFrame_StartFieldAmbience` uses `H_Snd_PlayBgmVolumeFile` on channel 4, also used for voice.

## Skill sound effects

A **bank** holds sound data. A **cue slot** tracks a playback request. `H_Snd_PlaySeCue` forwards `(bank, cue slot, set, sequence)`; its last argument is not pan. The event editor's SPU_SE path maps type 0 (BSE) to bank 1 and type 1 (COMSE) to bank 0. `H_SndCom_PlayCue` consumes four `s16` arguments.

`kwlnRootCreateTask` uses the HD/BD/SQ path triples at VA `0x5d53a0` (stride 12). File index 1 `sound/spu/comse.*` loads into bank 0 and index 2 `sound/spu/bse.*` into bank 1. Boot waits only for slot 0. Index 0 `sound/BSE.*` is not requested here. BSE's three loose files start at DATA `0x2f34a000`, `0x2f29f000`, `0x2f40d000`, not in `BSE.SE`.

**Redirect one loose file.** In a build that compiles and keeps C data, edit the [sSndBankFilePaths initializer](../src/h_sndcom.c): for the battle sequence change only the third string of row 2 (`sound/spu/bse.sq`). `H_SndCom_UpdateBankSlots` uses that same `path[2]` for the request and cache lookup. This changes every user of the bank, not just Agi.

The [matching link](linking.md) deliberately discards C data. `build/obj/asm/data1_005a2000.o` supplies the pointers **and** strings from `image.bin`. Row 2's SQ pointer at VA `0x5d53c0` (SLUS file `0x4d5440`) is `0x5d5380` (string at `0x4d5400`). For a binary mod, change the path in a copy of the executable, retaining the terminator and fitting the existing space, or redirect that word to another valid string VA. Changing only the initializer cannot patch the matching image; the data audit checks it against retail.

The executed skill selects BTL `SKILL/001.SE` for Agi (BTL `0x4bcf000`). `btlSoundInitSkillSEPacket` requests a NORMAL file unless mask 1 defers it to update. `btlSoundUpdateSkillSEPacket` stops bank-2 cue slots 4–9, then splits the archive by ordinal: HD at SE `0x100` (size `0x140`), BD `0x340` (`0x8fe0`), SQ `0x9440` (`0xb0`). Bank 2 borrows these pointers until ready. Only then is the request released. **Loading does not play a cue.**

| Use | Call tuple | When requested |
|---|---|---|
| Cast | `(2,4,0,0)` | State 0 of `btlSoundUpdateDynamicCuePacket`, not throttled here |
| Ordinary hit | `(2,5..8,0,1)` | State 1 only when age is −1; rotates 5 through 8, otherwise drops the request |
| Absorb | `(1,12,2,7)` | Stops a changed pair at registration and suppresses repeats per slot |
| Repel | `(1,13,2,6)` | Same per-slot policy; a first-target repel can also request a hit |

`btlSoundUpdate` expires the hit age and per-slot ages after three updates. On slot reuse the game sends `(1,10)` and `(2,10)` with the **incoming** bank output and prior token before saving the result of `0051df58(output,0,10,set,sequence)`. Capture both handles before interpreting cross-bank replacement.

### Bank upload and byte limits

`kwlnUpdate` runs `H_Cdvd_Read`, `H_SndCom_UpdateBankSlots` (inner), then `H_Snd_Update` (outer). Outer state 2 submits file or memory (file index 999); 3 polls. A pending request can be overwritten. A ready slot can reuse the same file; while loading, the same file can be reissued and a different request can assert. Inner state 1 is idle; states 2–7 request/wait for HD, BD, SQ; 8 takes memory. Playback needs idle **and** installed status.

The six `0x44`-byte bank slots at VA `0x833710` are distinct from the 16 × 12-byte cue table at `0x833650` and SDK work at `0x8338b0`. The initialization clear at `0x833698` touches cue 6's active word.

At the IOP handoff, HD and SQ get fresh allocations. BD transfers in `0x1000` file or `0x10000` memory chunks. Permanent BD capacities: `0x96000`, `0xaf000`, then `0x19000` each for slots 2–5. The last memory chunk rounds up to 128 bytes (Agi `0x9000`); check readable padding and capacity. Calls to `0051dc70` use kinds 3 then 5, `0051ddf0` kinds 0 then 5. File and memory error checks differ. Release frees completion/decode/output/queue handles and HD/SQ; the BD buffer stays.

On the file path, HD staging at EE `0x823650` copies the full signed cache size with no explicit capacity check. The gap of `0x10000` to the cue table is neither a declared extent nor the file BD chunk size. Boot HD lengths are `0x2860` and `0xa7c0`.

`0051ddf0(0, -1, sqAddress, sqSize)` supplies slot `+0x14`. The next call, with kind 5, the output handle and that first result, supplies `+0x40`. The file path checks the first result for a negative value, the memory path neither. Release calls `0051deb0` for kind 5 (`+0x40`) before kind 0 (`+0x14`). Status is a separate word at `+0x18`.

### SQ offsets: a hypothesis, not a decoder

Read little-endian words. `B = SQ start + word(SQ start + 0x28)`. For set `s`, `S = B + word(B + 0x20 + 4 × s)`. Sequence `q` points to `B + word(S + 0x10 + 4 × q)`. Reject out-of-bounds spans and `0xffffffff` holes. Agi SE offsets: `B=0x9470`, set 0 `0x9494`, records `0x94ac` and `0x94c4`. In `SOUND/SPU/BSE.SQ`, set 2 sequence 7 points to SQ `0xeb0`.

The pattern fits the 464 skill SQ blocks and both `SOUND/SPU` files. **`SOUND/BSE.SQ` is different:** `+0x28` holds `0xffffffff`. Treating `B+0xc` and `S+0` as inclusive maxima gives 264 BSE and 105 COMSE in-bounds records beginning with word 16, with 1 and 28 holes respectively. This does not identify events, instruments or samples. Keep the bytes opaque at the SDK handoff.

Reproduce the skill probes with [the binding generator](bindings.md#reproduce-the-indexes). `skill-sq-candidates.tsv` uses [the third archive member](../include/h_cdvdFiles.h) and reports offsets within it. This bounded probe does not accept the separate `SOUND/BSE.SQ` layout or match a candidate to an audible sound.

## Check the edit

Enter battle and return before and after one change. Record selector, auxiliary writes, channel activity and ID, filename, poll status and replaced cue handles. Compare another encounter using the original track.

**Edit** the encounter selector, both party-order pushes or the intended bank/set/sequence. **Do not edit** a shared ADX for one battle or mistake a cue slot for a bank.

# Recovery inventory 112: Run evidence 4: Shuffle, Kyoto, rewards and menus

Base `8173abcd0e` (green 597). a work branch for train 598. Independent review and apply, 12 Dec 2026, 03:53–04:46 EST. No changes to logic, layout or game data.

| Reviewed object | Same spelling, promoted | Corrected at HIGH | Kept / rejected |
| --- | ---: | ---: | ---: |
| Function | 99 | 4 | 0 |
| Field | 25 | 0 | 0 |
| Data | 1 | 0 | 0 |
| **All** | **125** | **4** | **0** |

The 129 proposals cover 119 of the previous 440 requests plus ten adjacent objects. The other 315 open requests and six already retired names are outside this review. No credit for those or for nearby comment updates.

## Independent checks

* Original <worktree> SHA-256 `7d50f043a551d0814d3c603064f2abf1cdbd7027087089b7d715cb61e292cf91`. Findings in <worktree> SHA-256 `02587178ffba8cd57bfb8851e65a81da323de53632483a86b6ec21cb7020d114`: per-row code reading, run, flips, observation and intervention review. Read the implementation, consumers and affected records before judging the observations against the registry doubts. No promotion for a function hit alone.
* Evidence root <worktree>. Checked all 129 observation files against the input rows and registry. Verified 18,176 quoted lines (4,272 unique file/text pairs) against 81 fetched text files. Compared all 113 pictures byte-for-byte to the fetched captures and inspected contact sheets. Checked replay hook and flattened input hashes, explicit input exits 0 and no traps on all 55 cited tags. These are recorded observations from Orpheus `p3pc-6cd31e941cf7`, correlated by retail key, not new replays or a rebuild of that binary from 597. Run names below omit `runev4-` / `runev4p-`. Flip numbers are decimal; raw trace words and offsets are hex.
* `tools/provisional.py promote` in thirteen logical groups. `tools/rename.py` plan and `txn.run_checked` for the corrections, one transaction per defining unit. Rekeyed prior verdicts and appended the individual `right high runev4` verdicts in the same transactions. Unit comparison to `merged597.json` and name, duplicate and def-use gates on each. Retargeted the three enum rule sites and the existing Kyoto prototype parameter disagreement without adding a waiver. The parameter clarification below passed the same transaction checks. Registry and ledger checks confirm 104 final HIGH verdicts and the removal of exactly 25 provisional field rows. Checked all affected headers and sources against the base after accounting for comments, whitespace and the five identifier edits. No old references remain in `src`, `include` or `config`.

## Four corrections

| Address | Provisional → reviewed | Decisive observation and code |
| --- | --- | --- |
| `001f1140` | `brRootStartLearnedSkillMessage` → `brRootStartPersonaLevelUpMessage` | **Changed from confirmation.** `lpic` 3667 takes state 8 to 12 with record 1 (3690: “Something inside of you has changed”). Pixie learns Rakunda later, at 3882. `brRootApplyHeroExperience` queues every passing `datPersonaCanLevelUp`, not every skill. Flag 0x20 dispatches that queue. The existing `learnedSkillIdx` and `learnedPersonaIds` fields now explain their actual use in comments. |
| `001f5810` | `sflRootIsCardSceneIdle` → `sflRootAreCardLoadsIdle` | **Changed from confirmation.** `live` 1889 blocks on sprite 0x10; 1890 clears and returns 1 **before** face-up 2001 and the deal at 2051. This field-prefetch gate checks loading, creation and four pending resources, not completion of Shuffle play. No change here to the pending predicate it calls. |
| `00458920` | `Y_StParts_EndKyotoNpcFoundSequence` → `Y_StParts_RestoreKyotoNpcPatrolPhase` | `flee` 4076 clears 8/8/7/8 to 0 on a failed inspection. Slot 2 resumes at 4352. The path restoration loop releases all the movers and invokes this setter for each. |
| `00459790` | `Y_StParts_CheckKyotoNpcSightWhileHiding` → `Y_StParts_CheckKyotoNpcSightWhileWaiting` | `hug` 3784 in open water: phase-8 slots 1 and 2 return 0 then 1. `khid` also reaches it after hiding. The common test is the observer's wait phase, not a player hiding requirement. |

Orpheus `origin/main` at `e39299a78ca9`: `git grep` of all four old names (excluding `parked/p4`) found **no references**. No Orpheus changes.

At `00250500`, `gcPoseStartLinearTranslation` now takes `target` instead of `acceleration` in both declaration and definition. The sole card caller passes `&position`, and active mode 0 interpolates to that endpoint. `deal` 2111–2121 moves x from −106.33 through −53.09 to 0.15 in ten frames. The shared member still serves as acceleration in other modes and is unchanged.

## Intervention review and scope

79 rows involve at least one staged setup; the other 50 use ordinary inputs. Accepted the former only when the setup could reach a path without supplying the result used to settle the name. No conclusion uses forced returns, a skipped draw, a void return register or a failed exploratory run.

| Review rows | Discriminant and limits |
| --- | --- |
| 1–6 | `discard` stock setup reaches overflow, not a measurement of capacity. Four frame assignments, the ten-tick entry, diagonal movement, continued exit draws and reset after Yes distinguish setup, animation and release. |
| 7–28 | Prepared XP and prior skills do not supply panel pointers, archive contents, layout, order or frame flags. `big` takes the level-10 branch, `lev` skips it. `lpic` separates the two MSG1 banks, skill timer 0x10, replacement cursor 0x20 and NEXT label bit 2. `plain` checks the upcoming count and releases in fusion. |
| 29–43 | `gpic` / `giftfull` stage eligibility only. Count 1, gift table row (8,0), roll 0xbb9 and Power Band agree. Mode 1 separates loading, stable display and teardown in the shared birth scene. Neither eligibility nor mode-0 evolution follows from this. The bit-8 status request is not proof of a visible redisplay. |
| 44–56 | `jun` versus `all` distinguishes one target write from two. `helpp` follows both support choices and close frames. `rush` separates ten initialized marker slots from active markers, item overlays from item stock, and hiding the spinner from stopping combat. |
| 57–69 | `maya` is Magic Hand. Recomputed both rotated and translated Analyze points at 2220/2927, `toxic` 2376/2791 and `fall2` 2220. All five agree within 0.001 with the look-at arguments and first-point camera key. Status was staged for idle 3/9, never the animation, camera or position. At `00697980` `gBtlAnalyzeLinesMitsuru` row 3 supplies c4/c5 in bank 4; `abyss` uses bank 5. `live` and `wand` distinguish a Persona from an EXP reward. |
| 70–73 | Reserve Growth input is not a forced rate: `gr0/1/2` gain 0/1/3 XP. Fuuka thresholds in `intel` and `oracle` yield order and record 3/4. `duo` enters hero setup with a completed archive, unlike `lev`. |
| 74–81 | `khid` separates a waypoint dwell from a general pause. Hero placement in `hug` and `flee` causes proximity, not NPC thresholds, icon timing, phase writes, peer checks or resumed patrol. |
| 82–89 | `spic` adds a reserve partner. `solo` also creates packet 0x50b but finishes immediately; only the available recipe runs HELP then Cadenza. This is an unlock notice, not casting. Separate assist and popup presets, bank-local record 0 and channel-2 stop calls; `on` 4277 independently shows channel 2 gating voice waits. |
| 90–101 | `targ` stages item quantity, not the target class or selection. `wear` changes equipment and marks the member; `script` changes only the script argument/index and does not mark a transfer. `cp` / `bv` show weapon and accessory **store layouts**, each covering all four equipped categories. |
| 102–112 | `cancel` opens support record 9. `pages` shows six initialization prints, not six palette uploads, and 1→5→9 menu movement. `inspector` ties stream operands to Kurosawa and line positions. `spr` matches two SPR0 headers to the arrays and 14/3 raster releases. |
| 113–118 | `seq1` stages browser entry only. Pad movement 1/2/1 drives row 1 and procedure 74. `on/off` only differ by the preference; after input stops, the same f247 tag, channel-2 completion at 4266 and ten-tick wait explain page advance at 4277. Close/END flags are observed; no claim of seeing a nonempty request queue drained. |
| 119–129 | `every` writes ten records versus one in `lib`; `arch` alternates stock and book. `sort` accepts 94 then 93 naturally. `prize` / `pass` stage a report requirement and, in `pass`, full stock. Grant versus skipped-id writes were not staged. `cash` supplies acceptance and prerequisite, not the formatted receipt slots. |

Five adjacent names stay **provisional**. Updated registry evidence and matching doubt tags only: the full scope of `brRootCanPrefetchFieldArchives`, bit 0x400000 in `brRootApplyFuukaLearnedSkills`, the final round script in `Y_StParts_BeginKyotoNpcFoundSequence`, other patrols in `Y_StParts_IsKyotoPauseWaypoint` and the evolution branch of `brpSeqStartBirthPrompt`. Also corrected the inferred registry descriptions of `brRootApplyHeroExperience` and `brRootDispatchPostExp`. No extra promotion or verdict for any of these.

## Field evidence retained after tag removal

| Field and offset | Run evidence | Code |
| --- | --- | --- |
| `BcmWork.operationRows` +`0x2e0` | jun/all 1679 row types 0/1/1/2 line up with All Members, Junpei, Yukari, Mitsuru; only members take Assign Target. | The operation builder brackets the members with All and Support; OPERATION is debug terminology for Tactics. |
| `BcmWork.operationList` +`0x76f4` | jun/all 1679 starts on index 0 of four; moving to 1 opens Junpei instead of All Members. | The operation BpList supplies the selected row to the Tactics sublist and scroll to the panel. |
| `BcmWork.tacticLabels` +`0x3d8` | jun 1817 four handles for visible tactics starting at Act Freely; scrolling at 1998 replaces it with Stand By at the bottom. | Tactics creation stores line pointers here and the refresh path replaces them by visible row. |
| `BcmWork.supportLabels` +`0x414` | helpp 1815 two handles beside a vacant slot match Analyze and Request Help under Mitsuru; handles change on movement. | The support builder puts these lines into overlay entries and refreshes them separately. |
| `BcmWork.supportList` +`0x775c` | helpp 1815-1951 selected goes 0 to 1 of two as Request Help lights, while the member index stays 3. | Support input updates this BpList and uses its selection to dispatch supportTypes. |
| `BcmPanel.overlayCloseState` +`0x4648` | helpp stays -1 through opening, becomes 1 at 1951 through close frames 1-6 and cursor reset. | Open resets the discriminator and CloseOverlay writes 1; draw tests it with the frame. No claim of a writer for 2. |
| `BtlPartyRecord.analyzeDefaultFirst` +`0x4` | maya 2220 idle 0 transforms (-20,176,357) to (242.18,176,226.19), exactly the destination position words before rounding. | The Analyze default branch rotates this offset, adds the unit position and uses it for the eye and last key. |
| `BtlPartyRecord.analyzeDefaultSecond` +`0x10` | maya 2220 transforms (-36,135,267) to the second point (204.83,135,142.76), not the key position. | The default second offset feeds the look-at target after rotation and translation. |
| `BtlPartyRecord.analyzeIdleAnim3First` +`0x1c` | toxic 2376 idle 3 transforms (165,159,287) to the eye (171.90,159,72.69); the key matches. | Analyze selects this first vector for ailment and also the flagged low-HP case, then stores the transformed eye. |
| `BtlPartyRecord.analyzeIdleAnim3Second` +`0x28` | toxic 2376 idle 3 transforms (103,118,220) to the target (90.12,118,113.26), distinct from the key position. | Ailment and flagged low HP take this second offset for the other look-at argument. |
| `BtlPartyRecord.analyzeIdleAnim9First` +`0x34` | fall2 2220 idle 9 transforms (50,169,319) to the eye (300.88,169,172.35); the key matches. | The idle-9 branch supplies this local vector for the first point and camera destination. |
| `BtlPartyRecord.analyzeIdleAnim9Second` +`0x40` | fall2 2220 idle 9 transforms (14,117,241) to the second point (247.03,117,105.41), not the eye. | The idle-9 branch supplies this local vector for the rotated and translated look-at target. |
| `Battle.enemySlots` +`0xa60` | maya 2156 two Magic Hands share slot 11f7760 with word 50001; the other eleven are free through Analyze. | Both affinity callers restrict lookup to enemies and slots are reused by genus and id2, not by instance. |
| `YUnitFxConfig.circleRadius` +`0x0` | khid 3386-3404 full arcs have radii 300/450/300/600 matching config +0, distinct from the sight cones. | Creation passes this radius with 360 degrees and patrol notice also tests the same distance. |
| `YUnitFxWork.waiting` +`0x14` | khid slot 2 waypoint 4 sets +14 and stalls the counter at 5; it clears at 4171 independently of pause +8. | A marked patrol point latches waiting until movement drains and the dwell counter expires. |
| `YUnitFxWork.waitFrames` +`0x16` | khid +16 stays zero during approach then counts 1-60 at 4111-4170, resets at the next pause. | The waiting path increments once per empty-queue update until 0x3c. |
| `YUnitFxConfig.beatFrames` +`0x18` | flee 3908 and 3930 wait 0x14 on either side of icon 2, unlike the 0x3c turn waits. | The turn-complete and show-icon phases both pass config +18 to the wait task. |
| `YUnitFxConfig.postIconWaitFrames` +`0x14` | flee after the 3930 icon and short beat, 3952 requests 0x3c in phase 6 before returning at 4014. | The phase-5 completion uses config +14 for the delay before turning back. |
| `YUnitFxConfig.catchDistance` +`0xc` | hug 3784 first threshold 164 precedes the longer sight test for slot 1; slot 2 goes directly to icon 1 and cue e on the short test. | Both notice variants use config +0xc for the close catch without the cone, not the circle radius. |
| `BpRootWork.tutorialMessage` +`0x32f20` | spic root +32f20 equals 1633790 passed to bpeInit; both views move from HELP through Cadenza to inactive at 2098. | The embedded BpeWork backs the two-stage tutorial and unlock notice. |
| `ItfMesCmdCtx.x` +`0x0` | inspector 1342 dialogue context and line share 0x360 at x=108, versus name 0x290 at x=82. | The layout builders copy the context column into each line's x coordinate in eighth-pixels. |
| `ItfMesCmdCtx.y` +`0x4` | inspector 1342 two rows use b18 and bb8 then context c58: step 0xa0 for 20 pixels. | Builders copy y to the line and newline adds spacing times eight. |
| `FclShopSlotNode.requestId` +`0x4` | rookie row +4 values 5e/5d/5c/57/3d match titles 94/93/92/87/61 even with closed state 2 above 5c; fees uses 37. | Refresh takes this halfword as the slot index and key for the seen flag, separate from state. |
| `FclShopRequirement.acceptedFlagId` +`0x4` | sort accepting 94 and 93 sets flags 11f8 and 11fa; prize completion of 55 clears 1364 separately from done flag 11a7. | Acceptance toggles the optional requirement flag; completion clears it if not 0xffff. |
| `FclShopMain.skippedRequestIds` +`0x8c` | pass 1870 defers 37 into +8c, then the reportability check receives [37,0,0,0]; prize leaves zeroes. | The shop resets four ids and passes the exclusion list to the next reportable-request search. |

## Gates on epyc

One scratch checkout (`~/p3decomp/runevrev4`), p3decomp-ci with pylibs. No baseline waivers. The first data-table check reported stale source anchors after the tag removals; regenerated the four affected pages and rechecked. Refreshed the readability document again against the lowered baseline so its baseline column describes this branch.

| Check | Result |
| --- | --- |
| Full `verify.py` vs `merged597.json` | All 14,049 addresses identical, zero status or `normalized_diff` changes. 10,247 MATCH, 3,800 NONMATCHING, 2 STUB. **103/103** reviewed functions MATCH, including the four corrections and the parameter clarification. |
| Provisional, name audit, truth and duplicates | 844 provisional function/data names and 166 field rows, 0 problems. Unique registered names, no new truth debt (six on debt list; optional P4 checkout absent). |
| Readability gate, update, docs and `ninja readability` | Only three totals fell: `fn_provisional` 864→761, `field_provisional` 205→180, `data_provisional` 85→84. The latter two count declaration sites, not registry rows. Exactly the 129 reviewed identities retired, count one each; none added. Nonblocking unit warnings remain, area and total checks pass. |
| Reloc, return, def-use, plausibility | Zero wrong call targets, zero new return findings, zero def-use conflicts; all plausibility switches including `--argcast` passed. |
| Prototype, syntax, data and docs checks | `protos` and conflict lint passed (85 undeclared calls reported); parameter lint 454 existing disagreements, 0 new. Ninja lint 586 files, 0 findings; literals and data passed. `gen_data_tables_doc.py --check` 5 pages, 1,288 rows; script-command check passed. |
| `configure.py --force-split`, Ninja | Image `9203646d9aa48ff24eb4ba4b328b02df468a9483`, SLUS `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb`, both OK. |
| Link report and progress check | Unchanged: 258 candidates, 258 eligible, 0 dropped; 9,396 functions from C, 3,797 from retail. Progress directory and README agree: game code 99.79%, executable 74.80%. |
| Tests and line endings | `pytest -q tests`: 1,664 passed, 4 skipped, 16 subtests passed. EOL passed. |

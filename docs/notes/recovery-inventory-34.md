# Recovery inventory 34: fields-1: the reviewed struct-field names

(from `p3fes-complete` `d0665006d`, which already holds names-batch3; status reference the baseline report). Input:
<worktree> (63 rows at final confidence `high`, fieldrev1's `review-fields-1.tsv`, 9 one-commit groups G01..G09).
**All 63 fields are renamed**, 9 commits (one per group, G09 alone), 1,961 uses rewritten. Nothing is merged or published.

Struct fields have no provenance file: `config/name_sources.txt` and `docs/naming.md` cover functions and globals only. The evidence for a
field is therefore kept where a reader of the struct looks: the declaration's own comment (offset, what the field holds, the function that
writes it and the one that reads it, the values), and the table below, which quotes those comments.

## Method

- **The rename is done by the compiler's own member resolution, not by text.** `f1_scan.py` (kept outside the tree, see Tools; libclang 18, the same `ARGS` as the
  fieldnamer1 xref tool) parses all 206 first-party translation units twice (with and without `-DNON_MATCHING`, so both preprocessor arms are
  seen) and records the *spelling* location of every `FIELD_DECL` / `MEMBER_REF_EXPR` whose referenced field belongs to the planned struct
  (owner = the nearest named record, anonymous unions climbed). A use inside a macro body or a macro argument is the text position that has
  to change. `f1_apply.py` rewrites exactly those byte offsets after checking that the raw text there is the old name (line endings
  are never touched). Same-named members of other structs (`unk_18`, `unk_20`, `unk_cc`, `radius` ... exist in dozens of structs) are not
  hit, and the one local `menuArg` is not (below).
- **Cross-check against the fieldnamer1 xref DB**: for all 63 fields my use count equals the `refs` column of the apply list (38, 94, 575, 551,
  136, ...); a re-scan with the old names after each group finds 0 member hits (`f1_left.py`), and a search of `docs/`, `config/`,
  `tools/` and `tests/` for the old spellings found the stale references listed under "Outside src and include".
- Every group: the changed `.c` files plus every unit that includes a changed header are verified (`tools/verify.py`, 13 to 50 units) and
  compared function by function (by address) with the full baseline of this tree (`status identical to merged537.json`, 14,049 functions, 0
  differences before the first edit). Result of each group: 0 differences (G01 42 units / 3,062 functions, G02 25 / 2,361, G03 48 / 3,453,
  G04 33 / 3,174, G05 48 / 3,453, G06 50 / 3,565, G07 13 / 1,472, G08 25 / 1,577, G09 25 / 1,577).
- I re-read the writers and readers of every field in the tree (the producer, the consumer, the callee parameter it is passed to) and
  formed the role before comparing with the review; the comments say what I read. No row was skipped. Where my reading differs from the
  review text, the comment says what the code does (list at the end).

## Applied (63)

| group | struct | offset | type | old | new | uses | header comment (evidence) |
| --- | --- | --- | --- | --- | --- | ---: | --- |
| G01 | `Battle` | 0x18 | `u16` | `unk_18` | `pendingResetFlags` | 38 | Resets still to be queued at the start of the next action state (btlAction0028a780 turns each bit into one packet, then clears the word): 1 unit idle pose, 2 formation, 4 camera reset, 8 and 0x10 screen colour, 0x20 look-at off |
| G01 | `Battle` | 0x1a | `u16` | `unk_1a` | `openingSide` | 5 | Side that takes the first turn (btlMainInitStateUnitCreate, from FUN_002d50c0): 0 plain order, 1 party, 2 enemies |
| G01 | `Battle` | 0x9f8 | `BtlTimerSlot[3]` | `unk_9f8` | `turnTimers` | 10 | Elapsed/threshold counters of the three battle timers (FUN_002dae30, in finished unit turns): slot 0 queues the reinforce action, slot 1 the assist action, slot 2 the analyze action |
| G01 | `Battle` | 0xa04 | `u16` | `unk_a04` | `turnTimerMask` | 8 | Bit per timer slot that is running (bit 0 reinforce, 1 assist, 2 analyze) |
| G01 | `Battle` | 0xa10 | `DatUnitPc *` | `unk_a10` | `reinforceUnit` | 5 | Extra unit the reinforce timer (slot 0) picked from startInfo.extraUnits, NULL when none |
| G01 | `Battle` | 0xb84 | `s16` | `unk_b84` | `bossCameraSet` | 4 | Row of gBtlBossCameraStateEntries in use (btlBossGetCameraStateEntry): 0 by default, 1 for encounter 0x1c8, 2 for encounter 0x1ad |
| G01 | `Battle` | 0xb9e | `u16` | `unk_b9e` | `escapeAttempts` | 2 | Escape attempts of the party leader, counted before the escape is decided (btlActionUpdateStateEscape); damage-formula term 34 |
| G01 | `Battle` | 0xba4 | `u8` | `unk_ba4` | `partyCount` | 4 | Party units created by btlMainInitStateUnitCreate (counted up to the first empty startInfo.partyUnits slot) |
| G02 | `BtlAction` | 0x16 | `s16` | `unk_16` | `queuedState` | 5 | State the action is switched to when the order reaches it in STANDBY (btlOrder0029ae40): REINFORCE, ASSIST or ANALYZE queued by the battle timers (FUN_002dae30), ROUNDUP queued by btlActionUpdateStateRoundUpMes |
| G02 | `BtlAction` | 0x20 | `u32` | `unk_20` | `turnCount` | 12 | Turns the unit has finished (btlActionUpdateStateEnd increments it); the AI conditions TURN and TURN_O compare it, SENSEI needs 0 |
| G02 | `BtlAction` | 0xcc | `u16` | `unk_cc` | `hitOutcome` | 25 | Outcome of the hit test (FUN_00309490), stored by func_002d6620: 1 hit, 4 miss, 0x100 block, 0x200 repel, 0x400 absorb (func_002d6620 also tests 2, which FUN_00309490 does not return) |
| G02 | `BtlAction` | 0xce | `u16` | `unk_ce` | `hitKind` | 17 | Kind of the hit (FUN_0030a740), stored by func_002d6620: 1 plain, 2 critical, 4 hit on the target's affinity bit 0x8000000, 8 weapon double strike, 0x10 on the repel branch; 2 and 4 knock the target down (FUN_0030b130) |
| G02 | `BtlAction` | 0xd4 | `s32` | `unk_d4` | `repelled` | 30 | 1 on the TARGET's action when it repelled the hit (outcome 0x200): func_002d6620 then rerolls the hit against the attacker |
| G03 | `BtlPacket` | 0x00 | `u8` | `unk_00` | `waitType` | 575 | Type of the first pre-update wait condition (BtlPacketWaitType), flattened next to parentUID like BtlPacketWaitCondition.type |
| G03 | `BtlPacket` | 0x45 | `u8` | `unk_45` | `state` | 8 | Update phase (BtlPacketState): btlPacketUpdate switches on it, btlPacketRegister resets it |
| G03 | `BtlPacket` | 0x47 | `u8` | `unk_47` | `flags` | 94 | Bit mask of BTLPACKET_FLAG_* |
| G03 | `BtlPacket` | 0x4c | `s32` | `unk_4c` | `frameCount` | 3 | Updates since btlPacketRegister: btlPacketUpdate adds 1 per tick and hands the old value to the wait checks (BTLPACKET_WAIT_FRAME_REACHED) |
| G03 | `BtlPacket` | 0x74 | `BtlPacketConditionFunc` | `unk_74` | `conditionFunc` | 3 | Predicate other packets call through BTLPACKET_WAIT_PACKET_UID_CALLBACK / BTLPACKET_WAIT_ACTION_UID_CALLBACK (set by btlFormationCreatePacket) |
| G04 | `BtlUnit` | 0x54 | `RwV3d` | `unk_54` | `lightPos` | 6 | Position of the battle effect light on this unit: FUN_00352f70 stores the helper-bone or effect position, btlPacketResetUnit clears it, func_0029ee20 aims the light from it |
| G04 | `BtlUnit` | 0x94 | `s16` | `unk_94` | `cellX` | 52 | Grid cell x of the unit (out parameter of btlTargetPositionToCell); world x = cellX * 25 - 1750 |
| G04 | `BtlUnit` | 0x96 | `s16` | `unk_96` | `cellZ` | 52 | Grid cell z of the unit; world z = cellZ * 25 - 1750 |
| G04 | `BtlUnit` | 0xdc | `RwV3d` | `unk_dc` | `moveTargetPos` | 21 | Where the current move packet ends the unit: the target, or the target pulled back by stoppingDistance along the last route segment (btlUnitUpdateMovePacket); the battle camera frames the actor from it |
| G04 | `BtlUnit` | 0x9cc | `u16` | `unk_9cc` | `animFlags` | 9 | Animation flags: 1 set while the resistance-nullified animation packet runs, 2 freeze (speed 0), 4 hold at the end frame btlUnitAnimate sets up for animations 7 and 15 (unk_9da/unk_9dc), 8 skip the automatic move animation this frame |
| G04 | `BtlUnit` | 0x9d0 | `u16` | `unk_9d0` | `animMode` | 2 | Mode of the last btlUnitAnimate call; func_002826d0 switches on it: 0 back to idleAnimId when the animation ends, 3 hold the last frame, 4 to 7 chain to animation 13, 15, 24 or 25 |
| G04 | `BtlUnit` | 0x9d4 | `f32` | `unk_9d4` | `animSpeed` | 8 | Playback speed of the current animation (btlUnitAnimate: speed * the table entry's speedPercent / 100) |
| G04 | `BtlUnit` | 0x9d8 | `u16` | `unk_9d8` | `animCount` | 14 | Entries of the animations table, the bound of every animations[] access (0x1a party leader, 0x17 party, 0x13 enemy, 6 persona; btlUnitInitFromCharId) |
| G04 | `BtlUnit` | 0x9e0 | `s16` | `unk_9e0` | `idleAnimId` | 18 | Animation the unit returns to when a one-shot animation ends; func_002831c0 picks it from the unit's state (0 normal, 3 bad status, 9 down, 0x11 low HP, 0x12 dead) |
| G04 | `BtlUnit` | 0x9e4 | `f32` | `unk_9e4` | `idleAnimSpeed` | 11 | Speed idleAnimId is replayed at (the speed argument of btlUnitAnimate) |
| G04 | `BtlUnit` | 0x9e8 | `s8` | `unk_9e8` | `idleAnimMode` | 11 | Mode idleAnimId is replayed with (the mode argument of btlUnitAnimate) |
| G04 | `BtlUnit` | 0x9f0 | `s8` | `unk_9f0` | `formationSlot` | 52 | Slot of the unit in gBtl->formationOccupancy, -1 when it has none (btlFormationSetSlotOccupancy); the boss camera scenes index cameraKeysParty with it |
| G04 | `BtlUnit` | 0x9fc | `void *` | `unk_9fc` | `effectPool` | 13 | Pool of 0x30 battle effect nodes owned by the unit (btlEffectAllocPool in btlUnitCreate, freed with the unit) |
| G04 | `BtlUnitPacketMove` | 0x1c | `f32` | `unk_1c` | `stoppingDistance` | 14 | Distance to stop short of the target: copied to BtlUnit.stoppingDistance and used as the approach offset |
| G05 | `BtlUnit` | 0x8c | `f32` | `unk_8c` | `height` | 136 | Height of the unit in model units, before 'scale' (150 by default, else the actor record's geometry height): sphereCenter.y starts at half of it, and the camera, ground and target offsets are fractions of it above the centre |
| G05 | `BtlActorGeometry` | 0x06 | `u16` | `radius` | `height` | 3 | Height of the actor (copied to BtlUnit.height) |
| G05 | `BtlActorGeometry` | 0x08 | `u16` | `radius2` | `radius` | 4 | Radius of the bounding sphere (copied to BtlUnit.sphereRadius) |
| G05 | `BtlFormationPlacement` | 0x2c | `f32` | `unk_2c` | `height` | 1 | Height of the unit the placement follows (func_002b99d0 uses half of it, scaled, as the vertical half extent); same retail layout as BtlFormationWork |
| G05 | `BtlFormationPlacement` | 0x30 | `f32` | `unk_30` | `radius` | 1 | Sphere radius of that unit (scaled by the unit's scale in func_002b99d0) |
| G05 | `BtlFormationWork` | 0x2c | `f32` | `offsetRadius` | `height` | 2 | Height of the effect's source unit (or of its actor geometry), copied by func_002ba3a0 |
| G05 | `BtlFormationWork` | 0x30 | `f32` | `offsetExtent` | `radius` | 2 | Sphere radius of the source unit (or of its actor geometry) |
| G06 | `BtlTarget` | 0x38 | `u16` | `unk_38` | `itemId` | 10 | Item id of the item command (the menu stores selectedEntry + 0xfa1, the AI script its parameter); specificId then holds the item's skill. The action's record packet (FUN_002d8110) takes one of this item from the inventory |
| G06 | `BtlTarget` | 0x3c | `u16` | `unk_3c` | `personaId` | 3 | Persona id for the persona command (the command result's value2; passed to btlUnitInitPersona) |
| G06 | `BtlTarget` | 0x3e | `u16[3]` | `unk_3e` | `summonIds` | 14 | Unit ids the summon action creates, up to three, 0 ends the list (btlActionUpdateStateSummon) |
| G06 | `BtlTargetResult` | 0x14 | `s16` | `unk_14` | `drainHp` | 5 | HP the user drains with this hit (abs(hpDelta) for effect kinds 0xc/0xd), healed to the user by the Skill state after the hit. s16: retail reads it with lh (0x00293dac, 0x00293e00) |
| G06 | `BtlTargetResult` | 0x16 | `s16` | `unk_16` | `drainSp` | 4 | SP the user drains with this hit (abs(spDelta) for SP effect kinds 0xc/0xd), healed like drainHp (0x00293dbc, 0x00293e08) |
| G06 | `BtlResult` | 0x20 | `u32` | `unk_20` | `baseExperience` | 2 | Base experience of the enemies defeated so far (FUN_002d7560 adds the enemy's experience times the experience scale); br_root copies it into BrRootWork.baseExperience |
| G06 | `BtlResult` | 0x3c | `u32` | `unk_3c` | `encountId` | 3 | Encounter id of the battle (btlMainUpdateStateAction stores btlGetEncountId); the result screen uses it as reward category and card request code |
| G06 | `BtlCameraStateEntry` | 0x08 | `u32` | `unk_08` | `reenter` | 1 | Nonzero: asking for this state while it is already current enters it again (btlCameraSetState); 0 in the NULL, COMMAND, TARGET, FREE, RESET, CHANGE FORM and NYX FEATHER rows |
| G06 | `BtlCamera` | 0x118 | `BtlAction *` | `unk_118` | `attackShortTarget` | 2 | Target action btlCameraInitStateAttackShort framed (targetedActions[0]); the update state only re-frames while it is still the single target |
| G06 | `BtlCamera` | 0x11c | `BtlAction *` | `unk_11c` | `attackCombTarget` | 2 | Target action btlCameraInitStateAttackComb framed (targetedActions[0]); the update state only re-frames while it is still the first target |
| G07 | `BtlSkillData` | 0x1c | `u32` | `unk_1c` | `badStatusMask` | 5 | Bad-status set as UNIT_BADSTATUS_* bits (low 24 bits): inflicted by type 1 skills (type 3 picks one bit at random), cured by type 2 skills; a type 1 skill with the DEAD bit is an instant-death skill (func_002d6620, FUN_0030af00) |
| G07 | `BtlSkillData` | 0x19 | `u8` | `unk_19` | `statusRate` | 3 | Base chance in percent of the bad status the skill inflicts: 100 or more always lands, otherwise FUN_0030fc40's formula decides (FUN_00305970; damage-formula term 18) |
| G08 | `EvtEventWork` | 0x108 | `s32` | `unk_108` | `listTop` | 21 | index of the first visible row of the list page (selection = listTop + cursorRow, FUN_00366f90); FUN_0036f680 scrolls it only at the page edges (its listTop parameter) |
| G08 | `EvtEventWork` | 0x110 | `s32` | `unk_110` | `cursorRow` | 19 | cursor row inside the visible page, 0 to pageSize - 1 (FUN_0036f680 moves it first and calls it pageTop) |
| G08 | `EvtEventWork` | 0x660 | `s32` | `unk_660` | `listResType` | 15 | resource type of the list the page shows, set when a page opens (3 RESRC_TYPE_MODELNPC, 8, 0xa RESRC_TYPE_MODELFLD, 0xb RESRC_TYPE_11); MT_Scene_GetTotalResInList(listResType) counts the rows |
| G08 | `EvtEventWork` | 0x670 | `u32` | `unk_670` | `quadRequest` | 3 | one-shot request, set to 1 by FUN_00395550; FUN_00395570 draws the 0x200 square outline at (quadX, quadY) and clears it |
| G08 | `EvtEventWork` | 0x674 | `u32` | `unk_674` | `quadX` | 2 | x of the square's top-left corner (FUN_00395550 arg 0) |
| G08 | `EvtEventWork` | 0x678 | `u32` | `unk_678` | `quadY` | 2 | y of the square's top-left corner (FUN_00395550 arg 1) |
| G08 | `EvtEventWork` | 0x694 | `u32` | `unk_694` | `axisRequest` | 3 | one-shot request, set to 1 by FUN_003957d0; FUN_00395810 draws the axes of matrix6a0 and a marker sphere, then clears it |
| G08 | `EvtEventWork` | 0x6e0 | `f32` | `unk_6e0` | `axisLength` | 3 | axis length (the length argument of primAxisLine3D; the marker sphere radius is a sixth of it) |
| G08 | `EvtEventWork` | 0x6e4 | `u32` | `unk_6e4` | `curveRequest` | 3 | one-shot request, set to 1 by FUN_00396250; FUN_00395e20 draws the curve preview of activeFunctionCurve and clears it |
| G08 | `EvtEventWork` | 0x6ec | `u32` | `unk_6ec` | `pathRequest` | 3 | one-shot request, set to 1 by FUN_00395930; FUN_00395950 draws debugPath and clears it |
| G08 | `EvtEventWork` | 0x6fc | `u32` | `unk_6fc` | `pathSelected` | 2 | index of the selected path point (FUN_00395930 selected argument); FUN_00395950 draws it with a larger sphere |
| G09 | `EvtEventWork` | 0xe0 | `u32` | `menuArg` | `layer` | 551 | draw layer of the menu page, the index in the menu stack that FUN_00385860 is called with; FUN_0038a220(layer) = 100 - layer * 10 is the text depth |

Groups: G01 Battle (8), G02 BtlAction (5), G03 BtlPacket (5), G04 BtlUnit animation/position + `BtlUnitPacketMove.stoppingDistance` (14),
G05 height/radius (7, one commit: `BtlActorGeometry` `radius` -> `height` and `radius2` -> `radius` swap the name), G06 target / result /
camera (10), G07 `BtlSkillData` (2), G08 `EvtEventWork` editor debug draw (11), G09 `EvtEventWork.menuArg` -> `layer` (1, 551 uses, own commit).

## Comment-only fixes (no rename)

- `BtlTarget.specificId`: the comment said that for the item command it is the item id. The item id is in the new `itemId` (0x38; the menu
  stores `selectedEntry + 0xfa1`, the AI script its parameter) and `specificId` receives `datCalcGetSkillCardSkillId(itemId)`, the item's skill.
- `Battle.unk_a06` (kept): only bit 0 is used, "a reinforce action queued by timer slot 0 has not started yet" (set by `FUN_002dae30`,
  cleared by `btlActionInitStateReinforce`).
- `Battle.preloadFlags` / `preloadResult` / `preloadSlots` and `BtlPreloadSlot` (kept, the names are not changed): nothing here preloads. The
  bit is "a record of the loaded sound bank is playing" (`FUN_002dad00`), `preloadResult` is that function's request state (0 idle, 1 waiting
  for the delay, 2 start now), slots 0 and 1 are {record index, effect id} of the playing and the pending record, and slot 2 is reused by
  btlEfficacy (`.slot` = last enemy-count selector, `.id` = last voice of the analyze picker, `.unk_06` = the delay counter), so one array
  name cannot describe all three. The replacement names (`soundRecord*`) are medium in the review and are not applied.

## Retype

`BtlUnit.effectPool` (was `void* unk_9fc`) is `struct BtlEffectPool*`. The only callee that took it as something else was
`btlUnitResourceClearFlag(void** units)`, which is the pool's node walk; it is now `btlUnitResourceClearFlag(BtlEffectPool* pool)` with
`pool->node[index]->flags &= ~0x200` instead of `*(u16*)units[index] &= ~0x200`. `btlUnit.c` and `btlEffect.c` stay 343/343 MATCH (checked
before the commit). `btlEffectAllocEntry(int pool)` / `btlEffectFreeEntry(int pool, ...)` still take the pool as an int (their callers
cast `(u32)unit->effectPool`, as before with the `void*`); typing them is the same family of work and is left, the two
`config/argcast_allowlist.txt` lines that spell that cast follow the field name (reason text: `struct BtlEffectPool *` to `int`).

## Not applied (not in the list, medium or low in the review)

`Battle` bossCameraFallback 0xb78, bossCameraOwnActionId 0xb7c (medium), `BtlAction` unitFlags 0x1a, oneMore 0x28, weaponHitCount 0xc9,
resultFlags 0xca, aborted 0xd8, stateStep 0x488 (medium), `BtlPacket` suspended 0x46, updateFrameCount 0x50 (medium), `BtlUnit` idleAnimBlend 0x9e2,
animEndFrame 0x9da, animHoldFrames 0x9dc (medium), `BtlUnitAnimInfo` frameCount 0x0, `EvtEventWork` resourceMode 0x65c, `Battle`
soundRecordFlags / soundRecordState (medium); `Battle` queuedTimerMask 0xa06, bossCamOwnFramed 0xb80, `BtlUnitAnimInfo` moveDistance 0x6 and
`BtlPreloadSlot` delay (downgraded by the review). `FldrcFilterWork` filterIndex/filterType/duration were applied in an earlier gate.

## Where my reading differs from the review text

- `BtlAction.hitOutcome`: the review's description "0x100/0x200/0x400 null/repel/drain, 2/4 are the miss codes". `FUN_00309490` returns 1, 4, 0x100,
  0x200 and 0x400 (never 2); `func_002d6620` and its callees also test 2. The comment says so.
- `BtlAction.hitKind` 4: the datCalc comment above `FUN_0030a740` says "absorbed by the target's affinity (4)"; the consumers (`FUN_0030b130`
  treats 2 and 4 as the knock-down hit, the Attack state masks `& 6`) read it as the hit on the target's affinity bit 0x8000000 that knocks
  down like a critical. The field comment states the bit and the consumers' reading and leaves "weak" unclaimed; the datCalc comment is untouched.
- `BtlCameraStateEntry.reenter` is 0 in seven rows of `sCameraStateEntries` (NULL, COMMAND, TARGET, FREE, RESET, CHANGE FORM, NYX FEATHER),
  not the four the review lists; the comment gives the seven.
- `EvtEventWork.layer` (G09): `src/Event/mt_evtMenu.c` line 35 has a local `EvtMenuState` whose `menuArg` overlays 0xe0. Nothing declares or
  uses an `EvtMenuState` object (the typedef is dead), it is a different struct, and the order was to leave it; it is unchanged. The setter
  `FUN_00385860`'s parameter `menuArg` became `layer` (header and definition), since every call passes the menu stack index.
- The other six `BtlFormationWork` copies (`btlAICommand.c`, `btlAIScript.c`, `btlEffect.c`, `btlEfficacy.c`, `btlSupport.c`, `btlTarget.c`) have unnamed
  padding at 0x20..0x53; only `btlFormation.c` named the two floats.

## Outside src and include

- `config/name_sources.txt`: the evidence text of 19 lines spelled the old field names (18 camera-state lines: `gBtl->unk_b84` -> `gBtl->bossCameraSet`;
  `btlPacketFindWaitingByUid`: `unk_47` -> `flags`).
- `config/argcast_allowlist.txt`: 2 lines (btlFormation.c 002bb050 and 002bb290), the cast text and its reason (see Retype).
- Batch notes that quote an old field spelling about a renamed field (an earlier batch, an earlier batch, an earlier batch) and `docs/recovery_playbook.md`: the
  spelling follows the rename (9 lines); notes that use the same spelling for a different struct are untouched.

## Orpheus references

`git grep -w` of the 59 distinct old spellings (63 fields; `unk_16`, `unk_1c`, `unk_20`, `unk_3c` and `radius` are shared by several structs) over Orpheus `origin/main` (`ddd2891`), `fix/stack-layout` and
`dev/fieldtrace`, excluding `parked/` and the `decomp` submodule:

- `origin/main` and `fix/stack-layout`: **no code, config or tool refers to any old field name.** The only hits are the unrelated word `radius` (the old name of `BtlActorGeometry` 0x06)
  (walk scripts, `overrides/0049b440.c`, `src/render/*`, `tools/scale_diff.py`, ...) and one prose line, `docs/p3/M3-REPORT.md:300`, that names
  functions, not fields. `config/mirror_fixes.txt`, `config/mirror_fixes_late.txt` and `config/mirror_zero_init.txt` (text replacements on the
  decomp's source) contain none of the spellings; `config/port0_views.tsv` / `tools/p3_views.py` are keyed by function and struct *type* names
  (`EvtEventWork*` in prototypes), never by member; `src/platform/pad/input_script.c` and `include/p4pc/input_script.h` read the game's memory by raw
  address and offset (`A_BTL 0x007ce3ec`, "gBtl+0x158"), not by member names. So the submodule bump needs no Orpheus edit for this branch.
- `dev/fieldtrace` (fieldnamer1's branch, not on `origin/main`): `src/platform/diag/fieldtrace.c` snapshots objects by `tag@ADDR/path/SIZE` and logs
  byte offsets (raw offsets, no names). The old spellings occur only as data of the proposal tables `tools/p3/fieldtrace/pilot/entries_battle1.py` (71
  lines), `entries_evt1.py` (18), `entries_wrong1.py` (6), `tools/p3/fntrace/pilot/pilot_entries.py` (5) and in `docs/p3/M3-REPORT.md`; those tables
  list struct, offset, old name and proposal and do not read the decomp.

## Gates

All gates were run on the Linux build host, not on the development PC, in a container built from the CI's own recipe
(`.github/workflows/byte-match.yml`: Debian 13, Python 3.13, ninja 1.12, `binutils-mipsel-linux-gnu`, `libc6:i386`, wibo 1.2.0 with the
pinned `mwccps2.exe` / `mwldps2.exe` b210 and ee-gcc 2.96, all SHA-256 checked; nice 19, 4 CPUs). Tip `022acfe` (this branch merged with
`p3fes-complete` `9a06ceddd` =; the notes commit after it changes no code). First run 14:48..15:00 EST (before the merge),
second run 15:05..15:19 EST on the merged tree; both identical. Quoted numbers are from the second run.

| gate | result |
| --- | --- |
| full `tools/verify.py` vs the baseline report (`build/cmp_units.py`, by address) | 14,049 / 14,049 functions, **differences: []** (status-identical); first-party 8,238 MATCH, 7 NONMATCHING of 8,245; 0 COMPILE_ERROR |
| `reloc_audit.py --report ... --gate` | rc 0, 55,591 R_MIPS_26 relocations compared, 0 wrong call targets |
| `name_audit.py --gate`, `name_dupes.py --gate` | rc 0, rc 0 |
| `return_audit.py --gate` | rc 0, 2,907 findings, 0 new |
| `defuse_check.py --gate` | rc 0, conflicts 0, sites 0, allowed 33, stale 0 |
| `ninja protos lint literals data reloc defuse` | rc 0: literal audit 3,508 functions / 5,850 literals, 0 mismatches; data audit 367 tables, 0 problems; `proto_conflicts --gate --lint` (passes against `config/proto_conflicts_baseline.txt`, which this branch does not touch: 230 functions, 314 sites); `decomp_lint` 532 files, 0 findings |
| `plausibility_audit.py --gate --callcast --unions --unions2 --puns --launder --pragmas --rwslots --argcast` | rc 0, every sub- findings |
| `python tools/eol_check.py d0665006d` (the whole branch) | 43 changed files, 0 with a wrong line ending |
| `python -m pytest -q tests` | 1,162 passed, 4 skipped, 12 subtests passed |
| `configure.py --force-split && ninja` | loadable image `9203646d9aa48ff24eb4ba4b328b02df468a9483` OK, `SLUS_216.21` `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb` OK |
| `link_report.py` | unchanged: 251 units, 9,396 functions from C, 3,797 from retail's bytes, 3 demoted; `linked_report.json` identical to the names-batch3 tree's (`plan_sha1` a5808cb5...) |
| `progress.py --check-dir progress --readme README.md` | passes: game code 99.79% (8,238 of 8,245 functions), whole executable 74.80% |

Before the build moved to the host, each group had its own verify (numbers above) and the plausibility gate passed on the G04 tree (4 min 37 s locally).

## Tools

The rename tool is not in the tree (it needs libclang from pip, which the build does not): `f1_scan.py` (scan), `f1_apply.py` (rewrite),
`f1_group.py` (group apply + verify against a baseline), `f1_hdr.py` (comment rewrite from the scan's declaration lines), `f1_left.py` (re-scan with
the old names + text search outside src/include), `f1_uses.py` (use listing with the enclosing function), with the plan
`all.json`, are kept in <worktree>. Re-use: a plan is `[{"struct", "old", "new"}]`; run the scan on a clean tree, check the
counts against the fieldnamer1 DB, apply, verify the including units.

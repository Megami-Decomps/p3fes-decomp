# Yajima map symbol drawer recoveries

Continues an earlier batch's batch (`docs/notes/notes-02.md`). Base: p3fes-complete `139810af5` (gate-375b) plus the commits below.
`src/Yajima/y_misc.c` went from 203 to **208 MATCH / 228** functions; +15,008 MATCH bytes against `merged375.json`
(FUN_0042c0a0 3,296, FUN_0042cfc0 3,536, FUN_0042dd90 3,280, FUN_0042ea60 2,528, FUN_0042f440 2,368).

## Recoveries

| Address | Reconstruction |
|---|---|
| `0042C0A0` | Party-unit map symbols (slot 1..3). Hero/fixed projection, then the status-pulse sprites (`sinf(rate * timer)`, `-128 * sin + 128` into the alpha byte, wrap at 0x29). `slotTimer` is `s16` (retail `lh`). `opt_lifetimes on` (edit instructions 18 -> 0). |
| `0042CFC0` | Enemy markers (24 rows of `gFldUnitsEc`). Same template with the enemy-slot projections; pulse with `-100 * sin + 100`, timer `unk_9fc` wraps at 0x15; distance test 2000.0f against party slot 0; else-branch recomputes the quarter-scale position and clears `DAT_0095c210[i]`. A real `unit` pointer is set right before the `K_FldEvent_AreUnitsWithinDist` call (keeps the row address in `$s3`); the `resrc` test in the else-if stays on the array element (reuses the cached `&resrc`). `opt_loop_invariants on` (262 -> 0). |
| `0042DD90` | Marker table (`gSmapMarkers[8]`, switch on the kind 1..4). The screen position is one `YajimaVec2 screen` local (two `f32` locals swap `$f21/$f22`: 12 instructions). `opt_loop_invariants on` (263 -> 0). |
| `0042EA60`, `0042F440` | Object markers and the dungeon teleport marker; moved to `gFldObjects[i].active/.spawn.vec100` and `gFldDungeonTeleport.state/.spawn.vec100` (retail copies the position member-wise; the `DAT_` externs gave `ld/sd`). |

## Levers (new)

1. **Scoped `#pragma auto_inline on` at the callee replaces hand-copied `static inline` projections.** `FUN_00429ef0 .. FUN_0042a4a0` sit before the drawers in the unit,
   so the drawers inline them and `FUN_004281f0` (earlier in the unit) still calls them. The six `Y_Smap*` copies are gone (matches/edits unchanged: ea60 26 -> 26).
2. **The projections' shared tail is a nested inline.** `static inline f32 Y_SmapProject(f32 size, f32 delta)` (ratio, half, `half + 0.0f - delta * ratio`) has eight users
   (every projection). With it the CSE'd `2.0f` constant is materialised after `delta` exactly as retail (FUN_0042c0a0 17 -> 9 diff instructions; standalone projections stay 0).
   Statement order and local/propagated shapes of the old tail did not move it (24 forms measured).
3. **`FUN_00433810(s8 x, s8 y)` and `FUN_0042a550(task, slot, s8 column, s8 row)`.** The retail callers narrow the cell arguments themselves; the drawers pass `s16` column/row.
   With the real prototype the narrowing is emitted per call and not hoisted/kept (explicit `(s8)` casts or an `s8 cell, line` local pair were hoisted or held in `$s6`; every
   drawer lost 40-250 edit instructions). `FUN_00433810` stays 0 edits in prototype style (was a K&R `char` definition); `FUN_0042a550` stays 0 edits without its body casts, and
   `FUN_004281f0`'s four `(s8)` argument casts are gone (still 48 edits).
4. **`(active != 0) == 1` through the `Y_UnitRow_IsActive` macro on `&gFldUnitsPc[slot]` / `&gFldUnitsEc[i]` stays unfolded;** the same macro on a local pointer folds it.
5. **A struct-typed float pair (`YajimaVec2 screen`) lets the allocator colour two live floats as retail;** two `f32` locals swap `$f21/$f22` in `FUN_0042dd90`.

## Gates (batch 1, tip `50485a0a1`)

- `verify --json build/full.json`: 7,680 MATCH; only the five targets changed against `merged375.json`.
- `plausibility_audit --gate --callcast --unions`: 0 flagged. `name_audit --gate`, `reloc_audit --gate`, `literal_audit --gate`, `defuse_check --gate`, `protos_lint --gate`: pass.
- `configure.py && ninja`: loadable image and SLUS sha1 OK; `link_report`: 26 demotions.

## Measured residuals

Typed NONMATCHING drafts are unchanged from the an earlier batch notes (FUN_00426590 10 edits, FUN_004281f0 48, FUN_00424b60 33).
`y_stparts.c` still declares `u32 FUN_00433810;` and `void FUN_0042a550(int,u32,u32,u32);` locally (other batch's file; status identical, not touched).

## Batch 2 (tip below) recoveries

| Address | Reconstruction |
|---|---|
| `0042B050`, `0042B540` | Hero-centred arrows for party slots 1..3 / the 24 enemy rows. Rotation about the drawer's own axis copy (`006B44D0` / `006B44E0`; adb0 uses `006B44C0`: three statics), floor entry fields typed (`YSmapFloorEntry.unk_08/unk_0c` added), the offset is scaled twice (`2.25 * v / 100` twice) through one `YajimaVec2 offset`, `opt_loop_invariants on` (106 -> 0), locals `i` before `matrix`. |
| `00424B60` | Row test through `Y_UnitRow_IsActive(&gFldUnitsPc[j])` with the row pointer assigned right before the distance call; block-scoped `RwV3d point = K_FldFrame_CtlGetPos(...)` (call temporary, then lwc1 copy) after `count++` (33 -> 0). |

### Levers (batch 2)
6. **A struct local initialised from a call (`RwV3d p = f;`) makes retail's temporary + `lwc1 x3` copy;** assigning (`p = f;`) writes straight into `p`. This replaces the
   `saved = *(YajimaVec3 *)&pos` steering casts in FUN_00429ef0/00429fe0/0042a230/0042a310 (still 0 edits) and the heroPosition snapshot floats and two pragmas in FUN_0042adb0 (0 edits with
   `opt_loop_invariants on` only).
7. Two `YSmapDrawWork` array bases with the same stride (`tile` and `tileOffset`) share `work + i * 8` in retail (FUN_0042ba50); ours shares `i * 8`. FUN_0042ba50 (448 B) stays INCLUDE_ASM: with `opt_loop_invariants on` the colour byte
   stores are hoisted out of the loop (retail keeps them inside); with it off the floor-table address is base-first (retail index-first). Measured 49 / 24 edit instructions.
8. FUN_004281f0: start position as `{ RwV3d there = FUN_0042fd80(task); ... }` and a random local-order search 48 -> 36 edit instructions; still NONMATCHING (see the Residual comment).

## Batch 3

| Address | Reconstruction |
|---|---|
| `0043C180`, `0043C340` | Skill-owner search (skill 0xCD / 0xCC): active test through the macro on `&gFldUnitsPc[slot]` (unfolded), `other = &gFldUnitsPc[slot]` assigned right before the distance call (test and argument share one address), the owner read through `gFldUnitsPc[slot]` so the hoisted address is rebuilt after the call, locals reordered by a random search. The old `#pragma opt_common_subs off` made the active test fold to two `sltu`; it is gone (75 -> 0). |

Typing: `FUN_00427670(..., s8 variant, s8 flag, ...)` (retail loads the cell direction with `lb`), `YSmapTile.unk_04` is a byte (retail `sb`).

### More measured dead ends
- FUN_0042aa40 (544 B): the typed body needs `(s8)(major - 0x1f)` held as an offset with the index-first address hack as in FUN_0042ac60; first half of the `s8` narrowing is scheduled before the loop. 101 edit instructions, kept as INCLUDE_ASM.
- FUN_0042bd80 (592 B): typed body 42 edits. Retail keeps `work + row * 128` in a register and spills `work`; ours spills the row base because the final `tile[row][column].unk_04 = 0` store is CSE'd with the tile pointer.
- FUN_00435810 (480 B): retail expands `FUN_004353f0` (scoped `auto_inline on` at the callee works) and compares `(active != 0) == 1` unfolded with the row pointer in `$s3`; with a local row pointer the compare folds, with the macro on the array element the address is recomputed. 29 edits.
- FUN_0041abc0: `item = NULL; if (effect) item = effect->data;` fixes the `$s0/$s1` swap (6 edits left: layout of the else arm).

## Batch 4 (merged e666a00f5)

| Address | Reconstruction |
|---|---|
| `0043B980` | Skill-use check for skills 0xCA/0xCB (target unit status 0x80 / any, then FUN_0043bc20 count); `if`-chain with `continue` like FUN_0043bda0, 0xCA arm re-reads `skills[i]`, 0xCB arm `*entry`, `> 1` compare (`slti $at`). `FUN_0017be10` takes the two unit ids as `s16` (the `int` prototype made the unit id get re-narrowed once before the loop). |
| `0043BF50` | Task step of the party AI: aim point 200 units from the hero toward the unit (`RwV3d from = mdlGetMatrix(...)->pos; RwV3d hero = K_FldFrame_CtlGetPos(...)` initialisers in a nested block), `if (func_001b0220(...) != 0) return;` early exit, then an `if/else if` on the follow mode with returns. The old propagation/dead-assignment pragmas are not needed. |

The stale `extern void FUN_0017be10(int, int, ...)` in y_stparts.c (unused) is removed so it no longer clashes with the shared header.

## Batch 5

| Address | Reconstruction |
|---|---|
| `0041C180` (2,800 B) | NONMATCHING, 2 edit instructions (see below). Result-panel pose setter: `switch (kind) {0, 6, 4, 5}` over `side` (0 = start pose, 1 = end pose). Each pose is a 28-byte `FclAnimationResultRecord` copied from a six-pair template at 006B3F60 into a stack table, then `fclCombineList003df100(FUN_003dffc0(work->list, id, extraSize), &record)`. Same shape as `FCL_BANK_APPLY_MOTION` in fclBankManager.c: the macros declare `s32 value = (ID);` and `s16 delay = 0;` as non-constant initialisers so the compiler keeps the runtime table copy (with constant initialisers it folds the table, 456 instrs). `if (side == 0) ... else if (side == 1)` rather than a `switch (side)` (the switch adds a compare). |
| `00434920` (880 B) | Hero-follow target: `YVec3f axis = {0, 1, 0}` is declared in a block after the `mdlGetMatrix` call (retail copies it from 006B4618 after the call); case 1/2 build the side-step point with `radial = 150 * delta`, `result = position + radial`, `delta = position - result`, normalize, cross product into `radial` (`radial.x = delta.y * axis.z - delta.z * axis.y` ...), `radial *= -80 / 80` (separate statement, **not** folded into the next add: a fused `result + (cross) * s` gives `adda/madd` where retail keeps `mul.s` + `add.s`), `result += radial`. The slot table is `gUnitSlotFlag[work->unitIndex]` (same object as `DAT_007ce6e7`). |
| `00194100` kwlnTaskUpdateAll (240 B) | `while (!!prev && KWLNTASK_GET_STATE(prev) == KWLNTASK_STATE_DESTROY)` reproduces retail's materialised pointer test (`sltu / xori / bnez`); the previous note's `((prev != NULL) ^ 1) == 0` spelling is not needed. Used as a real boolean (the test is the loop condition). |

### NONMATCHING drafts added this batch
- `FUN_0041c180` (2,800 B, 2 edit instructions): the kind-5 reset clears the node's first halfword (`sh $zero, 0($v1)` at 0x41cb58 and 0x41cc4c); `FclNodeValueStorage` is an `s32 values[1]` view (the shop code at fclCombineList.c ORs flags into it). The pose payload is two `s16` counters (func_0041eca0 `lh/sh 0x0`, func_0041ff50 `lh/sh 0x2`), but no field of the node says which view applies (the owning list does), so an `s16 halves[2]` member would be an untagged pun and a cast a steering cast. With the member the body is 0 edits (measured, not committed).
  Per-list node struct (pose list vs shop list) considered and rejected: both lists are the same `FclResultStream` and both are filled by the one retail function `FUN_003dffc0` (direct `jal`, prototype in fclCombineTypes.h returning `FclAnimationNode *`); a pose node type would need either a cast of that return value or a conflicting redeclaration of the shared prototype. The per-node callbacks (func_0041ff50/0041eca0/0041ef40, registered by function pointer at 0x41eb90/0x41ebc4) could take their own node type, but the writer in 0041c180 cannot reach it without the cast.
- `FUN_004339d0` (1,040 B, 4 edit instructions): four direction probes. Retail inlines a cell test (`K_Field_Get->dungeonCells[savedY][savedX].patternId == 4`, both arms yield 0) whose compare survives. A plain `if/else`, a ternary, a local assignment, or `switch` with identical arms in an `if` helper are all folded away by the compiler (127 edits); only a `switch` keeps the compare, with `default` first it is 4 edits (retail is `bne`, ours `beq`: the layout of a not-folded if/else).
- `H_Cursor_UpdateTask` (832 B, 3 edit instructions): `opt_loop_invariants on` (84 -> 3) hoists the rwGlobals page; the residual is the load order of `zBufferNear` vs `work->zOffset` in `near - zOffset` (retail near first). Same residual as FUN_00426590. Tried: compound assign, `-zOffset + near`, locals before/in the loop, pointer to `zBufferNear`, `extern f32 D_00960088`, vertex/colour pointers.
- `FUN_00438010` (nd 7): measured form reaching 0 edits, recorded in the Residual so nobody retries it: a non-iterating `do { ... if (unk_100 == 0) { ...; if (arrived == 0) break; unk_1220 = 5; goto waitDone; } } while (unk_100 == 0);` (banned: do-once loop).

### Dead ends (batch 5)
- `FUN_00426590`: the `near`-first load order is the only difference (10 edits); every spelling in the list above is worse.
- `FUN_0038ab00`, `func_002f14a0` (btlVoice): `opt_common_subs off` removal and a 53-combo pragma sweep / random permutation do not improve the register-assignment residuals.

## Batch 6 (merged 72ad85eb1)

| Address | Reconstruction |
|---|---|
| `004178C0` (1,904 B) | Result-effect load step (`FclCmbEffWork`): two `switch (request->kind)` passes over the current request node (`load->requests->list.cursor->data`), phase 0 starts the file/texture requests, phase 1 turns the loaded data into items (effect, textured mesh, model, scene, panel set). The mesh case copies aggregate-initialised locals (`RwV3d positions[4]`, `RwV2d texCoords[4]`, `u8 colors[16]`); the effect case a `s32 endFrames[13]` table; the panel case builds `RwV3d scale = {13,13,13}` and a `depth` float read from the global at 0x7cda6c per panel. Levers: `FclCmbEffLoad.fileSize` is `u32` (an `s32` hoists the size load above the id loads of the `mdlCreateFromRmdMemory` call), `func_003cdba0` / `func_0020c590` take their id as `u32` (a `u16` parameter reorders the `lhu` after the object load), the panel item reloaded as `((FclCmbEffPanelSet *)item->object)` per iteration (a local pointer gives different registers), `if (...) { phase = 0; } else { ...; return 1; } break;` so the tail shares one `return 0`, and `opt_loop_invariants on` (flips the index-first `addu` of the two panel-id loops to base-first). |
| `0038AB00` (1,136 B, mt_evtMisc.c) | `#pragma opt_common_subs off` is not needed: with CSE on, retail keeps the second `total * sizeof(EvtMenuRow)` (the zero-fill length) separate from the allocation size because it is the *signed* product (`(s32)sizeof`) while the first is `size_t`, so the two do not merge; the constant 1 then stays in `$v1` from the `mode == 1` compare and is reused for the mode-3 total. 0 edits with only `opt_propagation off` left. |

Typing: `FclCmbEffLoad` gets `struct HCdvd *file`, `void *fileData`, `struct HSfdAsyncEntry *stream`, `void *model`, `u32 fileSize`; `FclCmbEffRequest.id` is `s16` with its `kind` / `sub` bytes (same convention as `FclCmbEffItem` and `NmlistNode`); `DAT_007cda6c` is the `f32` it is read as.

### Dead ends (batch 6)
- `H_Cursor_UpdateTask`: `z = zOffset; z = near - z` (retail's result register is the `zOffset` register), statement permutations (colour stores first / last / middle) and four more spellings: 3 edits remain.
- `FUN_0041abc0`: `item = NULL` first, declaration-init, `cmd` assigned late: 12 / 6 edits, no change.

## Batch 7

| Address | Reconstruction |
|---|---|
| `00435810` (480 B) | Best party row with skill 0xCA/0xCB by SP: the unit row is spelled `gFldUnitsPc[slot]` at every use (a `row` pointer local either folds the `== 1` active test or recomputes the address in the wrong register); the state byte is the shared expansion `Y_UnitRowMode` (genus 0 -> `unk_01`, genus 1 -> `unk_02`), which retail has standalone as `FUN_004353f0` and expanded in `FUN_00435660` and here (three users). `auto_inline on` on `FUN_004353f0` itself is wrong: it also inlines the call inside `Y_FindNearbyFoe` into `FUN_00435c00` (MISMATCH), so the standalone function wraps the inline instead. Local declaration order found by random search; `opt_loop_invariants on`. |

### Dead ends (batch 7)
- `FUN_0042bd80` (42 edits): a `KwlnTask **` slot pointer instead of the `YSmapTile *` is the same code (propagation). Retail recomputes `col << 4` after the `tile->task` join and keeps `work + row * 128` in `$s6` (ours spills it for the extra saved base); no pragma combination changes that.
- `FUN_0043a9d0` (4,016 B): m2c draft read (skill 0xC0-0xC5 recovery AI with fused `mula/madd` scoring and 7 stack arrays); not started.

## Batch 8

| Address | Reconstruction |
|---|---|
| `0043A9D0` (4,016 B) | Party heal planner: `char user, char target, char mode`. Pass 1 scans the user's skills for 0xC0-0xC5 (`found`, `usable` via `FUN_0017b660`), returns 3 / 4 / 2 for no heal skill / none usable / `FUN_00435440(user) == 0`; then the target check, then a retry loop (`do { ... } while (limit > hp)`) that scores the six skills (0xC0-0xC2 single target, 0xC3-0xC5 party, divided by the party count) and applies the best one (`FUN_0017b860`, HP or SP cost, the party members within 500 units). Score per skill: `heal[i] = (f32)out0 or missing`, `amount = (f32)(FUN_0017b5b0(1, id) [/ groupCount])`, `ratio = (f32)need / heal[i]`, `bonus = (ratio < 1.0f) ? (f32)(s16)(10 * (1 - ratio)) / 10 : 0`, `score = amount * ratio + bonus * amount` (one expression: b210 fuses it to `mula.s` + `madd.s`, the right product first). `heal[6]` is the real stack array at 0x190; the other stack slots are spilled variables (`s16 slot` spills with `sw`, `char` params, `sq` for pointers). Levers: the six per-case blocks use `skills[i]` (a `u16 *skill = skills + i` local merges with `entry` and loses the retail recompute + spill); the target test is a `static inline` helper with returns (retail has the early `return 0` as its own copy and all failing conditions sharing one tail; if/else, ternary and `&&` forms cost 14 words); `slot` is a separate `s16` copy of `target` (an `s32` or `s8` spills with `sq`/`sb`); `i = 0` assigned before `unit`; `FUN_0017b660` etc. see `char` params (an `s8` param makes the call re-extend); `need = (s16)(limit - hp); bestIndex = -1; i = 0; need = need - hp;` (the schedule puts the two inits between the halves); loop test `limit > hp` (the mirrored `hp < limit` picks a different compare register); the group-heal `(u16)bestSkill` argument; the `switch (bestIndex) { case 3: case 4: case 5: }` group loop; declaration order by random search (107 -> 36 edits), then the `usedGroup`/`pcId` swap; `opt_loop_invariants on` + `opt_lifetimes on`. |

## Batch 9

| Address | Reconstruction |
|---|---|
| `003890E0` (1,808 B, mt_evtMisc.c) | Resource backup (counterpart of FUN_003897f0): counts the resources of kinds 1/3/5/6/7/12 over the scene lists 1..0x15 (`switch (kind) { case 1: case 3: ... default: }` into a `supported` flag, a separate list cursor `scan` so the count loop keeps it in a temp register), allocates the pointer array (`size = total * sizeof(void *)` as its own variable: without it the count keeps the wrong saved register), then copies each resource into a fresh block with one `EVT_SAVE_RES(Type)` per kind (`*(Type *)saved = *(Type *)res` after the calloc + assert + pool accounting, the same polymorphic-by-type cast the restore function uses). 0 edits with no pragma; declaration order by random search. |

### Typed NONMATCHING drafts (batch 9)
- `FUN_00389b50` (560 B, 27 register-numbering edits): children snapshot, `EvtRecordTable` gets its `kind` field; `opt_lifetimes on` + `opt_common_subs off`.
- `func_0010c5f0` (480 B, 15 edits): async-queue step with one forward goto into the shared dispatch block (retail enters it from two cases); `opt_loop_invariants on` hoists the state-switch constant; retail keeps two successive NULL tests that ours folds.
- `FUN_004339d0`/`H_Cursor_UpdateTask`/`FUN_0041abc0`: new ideas tried and recorded in the Residuals (inline helper with a parameter returned from one arm; pointer to the device; random declaration order).

Lesson: when a value is genuinely used twice in the source (`size` for the calloc and the pool accounting) or a loop has its own cursor (`scan`), spelling it as its own variable is what the programmer wrote and it moves the allocation; adding a local only to renumber registers is a fake temporary and not allowed. The declaration-order search (build/s15/rpm.py) only helps after the real structure is right.

## Batch 10

| Address | Reconstruction |
|---|---|
| `002E3120` (384 B, btlVoice.c) | Voice-slot lookup: the clear loop reads `gBtl->voiceChars[i]` at each use (a `slot` pointer local in that loop makes the compiler keep one scaled index across the unit walk; retail recomputes it for the id clear), and the second half reads `action->unit` into `unit` before `freeSlot = NULL`. 0 edits with `opt_loop_invariants on`. |

### Typed NONMATCHING drafts (batch 10)
- `FUN_0042bd80` (592 B, 15 edits): no `tile` pointer local (the tile is `work->tile[row][column]` at each use) and `column` declared before `row`; residual is the second `column << 4` retail recomputes after the `tile->task` clear.
- `H_Cursor_UpdateTask`, `FUN_00426590`: Residual notes record the banned no-op `(f32)` cast on the near-Z macro (0 edits) so nobody retries it.

Reminder : deleting single-use locals that were never real is fine; adding a local or re-read only to change register numbering is a fake temporary.

## Batch 11 (batch an earlier batch)

| Address | Reconstruction |
|---|---|
| `002E6A20` (1,680 B, btlVoice.c) | Camera "frame the actor/target pair from the side" (`func_002e6a20(camera, duration)`; `duration == 0` snaps the camera). Drafted from the P4 sibling `btlCameraFrameTarget` (P4 `002250A0`, sibling similarity 0.948, found with `tools/p4_siblings.py` against `build/DecompUpstream2`): 9 edits on the first compile, 0 after two P3 differences. P3 has no `distance = distance + duration` (the P4 one adds the offset; retail goes `div.s` straight into the 100.0 clamp) and the "no cut" pose flag is `0x33` (P4 `0xC3`). Constants are the gp-relative f32 externs `fGpffff8098/8060/8070/80d4` (P4 names differ). |

How the P4 list was produced: `python tools/p4_siblings.py --p4-root <Persona4-Decompilation>/build/DecompUpstream2 --report build/full.json --out build/s15/p4sib.json --min 0.4` (the `build/DecompUpstream2` checkout is the one that has `image.bin`, `tools/slus21782_functions.json` and `progress/metrics.json`). Batch rows still open in that list: `002E58A0` (2,192 B, P4 `00229020`, 0.833), `002E7DB0` (0.745), `002E7890` (0.738), `002C0AC0` (btlEffect, 0.819), `003942F0` (mt_misc, 0.703), `002C59D0` (btlAIScript, 0.515).

Pragma sweeps (`psw.py`, 99 combos over `opt_propagation/loop_invariants/pulloutconstants/lifetimes/common_subs/dead_assignments/strength_reduction`) did not move `FUN_0041abc0` (12 edits) or `func_002f14a0` (14 edits).

## Batch 12 (batch an earlier batch, P4 siblings)

| Address | Reconstruction |
|---|---|
| `002E7890` (1,312 B, btlVoice.c) | Boss-fight camera hook, from P4 `btlCameraTickModeState` (0.738). Boss key tables are now typed in `BtlBossScript` (`cameraKeysParty[4][2]` at 0x04, stride 0x68; `cameraKeyFixed` at 0x3ac). The first loop uses an element pointer (`slot = &camera->action->target.targetedActions[index]`, matching-levers E.6) because every plain subscript compiles `addu idx4, base` and retail adds the base first. `variant = datCalcRand(2)` is its own `u16` (retail calls the RNG before it loads `unit->formationSlot`). `matchesPersona = persona != NULL && FUN_002fdbb0(...) != 0` is a real local (the project accepted it because the P4 twin has the identical `matchesSubordinate` local and retail materialises the 0/1 value; the inlined and nested-if spellings are 4 edits). |
| `002E7DB0` (1,280 B, btlVoice.c) | Actor/target side framing, from P4 `btlCameraFrameActorTarget` (0.745). `opt_scalarize off` (push/pop, measured note) takes it from 131 edits to 3: retail keeps the perpendicular/view vector components as real stack stores. The actor height is written twice as `(actor->unk_8c * actor->scale)` (no local): the two-operand load order then matches. `stepX/Y/Z` must stay scalars (an `RwV3d step` is 122 edits) and `targetZ`, `lateralRadius`/`targetRadius` are needed (11 and 2 edits without). P3 constants differ from P4: no height scale, fit radius `3.5f *`, pull-back `85.0f + distance`, floor 500, final duration 2.0. |
| `003942F0` (2,368 B, mt_misc.c) | Polygon-movie binder, from P4 `evtPolygonMovieBind` (0.703). New `include/Event/mt_evtMovie.h`: `EvtMovieFile` (byte `image[0x10]`, `recordCount`, `version`, `records[]`), `EvtMovieSection`, `EvtMovieRefTable`, `EvtMovieHead`, `EvtMovieWork` (0x130 bytes, offsets from the m2c). Section data pointers are `file->image + section->offset`; the table and head views are single casts of that byte pointer. The record cursor is a `records` local reloaded per iteration (`records = work->primaryRecords; section = &records[index]` is 0 edits, `&work->primaryRecords[index]` is 6), the last loop is a one-case `switch`, `flags` is `s8` (retail `lb`), `printf` calls take exactly the arguments retail passes. Pragmas: `opt_lifetimes on` (223 edits without) and `opt_loop_invariants on` (28 without); `opt_propagation off` from the P4 twin is not needed here. |

### Typed NONMATCHING (batch 12)
- `func_002e58a0` (2,192 B, 36 edits; P4 `btlCameraFramePair`): with a same-type parameter copy (`BtlCamera *cameraWork = camera;`, used for every later access) it is 1 edit. The project ruled that an alias temporary, so the single-name form is installed and the copy is recorded in its Residual. Retail reads `camera->action` through `$a0` and re-reads it from the saved register at two later spots; one name lets MWCC CSE those reads. The last edit is the loop's `addu` operand order; the element pointer (E.6) did not help there because the reloads change the shape. The old `W419` notes and the stray marker were dropped.
- `func_002ecc60` (197 insns, still `INCLUDE_ASM`): 86-edit draft in `build/s15/tc60_j.c` (rows table `BtlVoiceJointRow`, `opt_propagation off`); retail walks the rows through an element pointer and takes `&row->idA` as one pointer, and keeps the `- 0.0f` origin subtractions as real operations.

### Lessons
- `tools/p4_siblings.py --p4-root <Persona4>/build/DecompUpstream2 --report build/full.json --min 0.4` lists the open batch rows with a P4 twin; the C bodies are the fastest way in (three MATCH, one near miss this batch).
- The P4 twin's pragma notes (`opt_scalarize off`, `opt_lifetimes on`, `opt_loop_invariants on`) are good first guesses; measure each one and drop the ones that do not move the bytes (`opt_propagation off` did nothing on `003942F0`).
- Banned in MATCH and found out the hard way this batch: comma expressions in a loop condition (`while ((action = camera->action), index < n)`), same-type alias copies of a parameter, `(u8 *)X + k` on a typed object (declare the file image as a byte member of its struct instead), `(T *)((u8 *)X + k)` double casts.
- A `btlUnit002880e0(unit, u16 value)` prototype belongs in `btlUnit.h`: a `u8` prototype made three `btlCamera.c` functions MISMATCH, the definition is byte-identical with `u16`.

## Batch 13 (batch an earlier batch)

| Address | Reconstruction |
|---|---|
| `002ED360` (4,832 B, btlVoice.c) | Elizabeth's three-model skill action (`func_002ed360(BtlAction*)`, states `gBtl->voiceFadeElapsed` 0/2/3). Drafted from m2c plus the structurally identical summon action in btlAction.c (`btlActionUpdateStateSummon`: `u64 actionUID = action->uid`, `animUid = animPacket->uid` captured before the colour-record calls, `flags &= ~0x20` on the four light packets). Case 0 builds the three model units (charId 0xE2..0xE6 by skill id, 0xE7, 0xE8), the model/anim/sound/camera/formation packet chain and the three formation records; case 2 builds the per-target packet fan (`target->results[j]`) after the first packet queue drains; case 3 frees the units. Levers below. |

### Levers (batch 13)
1. **Scoped `opt_loop_invariants on` + `opt_lifetimes on` (push/pop around the helper and the function): 1001 -> 102 edit instructions.** Lifetimes gives every packet its own register (without it the one scratch `packet` is kept in a saved register and the argument moves are off), loop invariants hoists the `0x10a` compare constant of the unit walk. Measured with `tools/pragma_sweep.py` (baseline, 13 single knobs).
2. **No `result` local for `&target->results[j]`** (102 -> 38): with `BtlTargetResult* result = &target->results[j]` the compiler shares `target + j * 28` between the `callbackResult` read and the pointer and spills it (an extra `sq` and a 0x10 bigger frame). Spelling `&target->results[j]` at both call sites (as the matched btlAction.c fan-out does) recomputes it like retail.
3. **The leader search is a `static inline` with two returns** (`if (datCalcIsDead(...) == 0) return 1; return 0;`), not `func_002ecac0`: retail inlines a branch-chosen result (`bnez / li 1 / b`), while the standalone function's `return ... == 0` compiles to `xor/sltiu` even when inlined with `auto_inline on`.
4. **Callee parameter types decide argument order and extensions** (E.6): `seValue/seCount/seId` are `u32` (callee colours are `u32`; `s32` locals load `$a1/$a2` before the `$a0` move), the skill id passed to `func_0029ea60/ec00/ec50/ec80` and the tint packet must be a `u16` parameter (an `s32`/`s16` parameter adds an `andi`/`dsll32`+`dsra32` copy), `animFrames` is an `s32` assigned from the `s16` result (one extension after the call, none at the `+ 6` use), `delay` is an `s32` (an `s16` re-extends after `delay++`).
5. **`f32 duration = 1.0f` feeds both the camera move and `(s16)(duration * 30.0f) - 4`**: the constant is propagated but the float-to-int conversion stays at run time, exactly retail's `lui 0x41F0 / cvt.w.s / dsll32 / dsra32 / addiu -4`; a literal `(s16)30.0f - 4` is folded to 0x1A.
6. **Declaration order picked the last colours** (10 -> 2 -> 0 edits): `charId` before `skillId`, `delay` before `hpPacket`, and the case-2 formation packet is its own local (`groupPacket`, retail has `$s3` for the case-0 formation packet and `$s6` for this one).
7. **`func_002ecf80` takes `void* data`** (`BtlAction* action = data;`, the pattern of `FUN_00297a50`): it is registered as the update callback of `btlPacketCreateCallbackPacket` and a typed parameter does not convert to `BtlPacketUpdateFunc`.

Header/prototype changes (all status-identical, full verify shows exactly one changed row):
- `include/Battle/btlActorRecord.h` (new): `BtlUnitAnimPair`, `BtlEnemyActorRecord` (0xE8 bytes, `scale` at 0x14) and `iGpffffb728`. The same typedefs still live locally in btlUnit.c (off-limits); btlUnit.c can include the header and drop its copies.
- `btlCalls.h`: `FUN_0029ea60/ec00/ec50/ec80(u16 skillId ...)` (the old unused `FUN_0029ec00/ec50(s32)` were replaced), `btlMainCreateUnitTintPacket(BtlAction*, u16, s32)`, `FUN_00352c50(BtlUnit*, BtlUnit*, BtlUnit*)`; the two local `FUN_00352c50(u32, u32, u32)` externs in btlVoice.c are gone. `btlUnit.h`: `func_002838d0`, `func_002878d0`. `btlTarget.h`: `func_002d6620`. `btlPacketCreators.h`: `btlTargetCreateRecordPacket`.
- `btlEfficacy.c` (standing wrapper approval, retail returns the packet in `$v0`): `btlTargetCreateRecordPacket` now returns `BtlPacket*`; btlEfficacy.c verify unchanged (68 MATCH / 2).
- `btlEffect.h`: `func_002f5320` is `u32` (the MATCH definition in btlVoice.c); btlVoice.c now includes btlEffect.h for `func_002bdbd0`.
- btlMain.c / btlAction.c still declare the same functions locally with `u32`/`s32`/`s16` parameter types (btlMain.c's definitions mask `index & 0xffff`, i.e. the real parameter is `u16`); a prototype unification pass should retype them.

### Gates (batch 13)
- `verify --json build/full.json`: 7,766 MATCH; `cmp.py` against `merged399.json`: one changed row, `func_002ed360` NONMATCHING -> MATCH (+4,832 B).
- `plausibility_audit --gate --callcast --unions`: 0 / 0 / 0. `name_audit`, `reloc_audit` (0 wrong call targets), `literal_audit`, `defuse_check`, `protos_lint` (384), `name_dupes` (+ unit test): pass.
- `configure.py && ninja`: loadable image and SLUS sha1 OK; `link_report`: 26 demotions.

## Batch 14 (batch an earlier batch)

| Address | Reconstruction |
|---|---|
| `002F3A80` (2,336 B, btlVoice.c) | Three-variant boss skill action (`gBtl->bossSlots[1].count` 1 / 2 / default selects skill 0x61 / 0x62 / 0x6C, cast message, two `s32[3]` cue/voice tables and the camera-move table index). Built from the m2c and the packet pattern of `func_002ed360` / btlAction.c: camera move, a parent chain over the cue/voice packets (`chain` keeps the last chain packet, `parentUID` the uid of the previous one), colour/tint/unit-tint packets, formation name + effect packet, per-target formation and per-result packets, light packets, `btlFormationSetPlacement`. `opt_loop_invariants on` + `opt_lifetimes on` (nd 1456 -> 12), then `variant = 2` assigned in the `default` arm instead of before the switch (retail keeps the constant 2 in the register of `variant` for the case-2 compare; a pre-assigned `variant = 2` schedules the `li` before the `lw gBtl`), 12 -> 0. The cast message is an `s32` narrowed at the call (`(s16)castMessage`, the btlAction.c idiom) because retail narrows it once into a spill slot. |

Lever 8: **a default-arm assignment instead of a pre-initialised local moves one `li` across a load** (3 -> 0 edits), no pragma involved.

### Typed NONMATCHING (batch 14)
- `func_002ecc60` (800 B, 3 edit instructions; was 86): boss joint-pair picker (`rows` table by charId 0xE2..0xE6, five `BtlVoiceJointRow` tables `D_00699E60/EB0/F00/F50/F90` read from the retail image, rows of `{jointA, jointB, idA, idB}` terminated by -1). Matching pieces, all measured: (1) `*(idA = &rows[index].idA) != -1` as the loop test gives the retail test block (`addu row; addiu idA = row + 4; lh 4(row)` and the later `lh foundA, 0(idA)`); a plain `rows[index].idA != -1` is 40 edits and `foundA = *idA` 59; (2) the stack layout (`pair` 24 bytes at 0xC0, `dir` 32 bytes at 0xA0, then the 12-byte `center` and 8-byte `origin` above) needs the joint positions and the four normalised directions as two aggregates, aggregates are placed below the scalar structs in declaration order; (3) `origin` is a real `RwV2d` of 0.0f (`x - 0.0f` / `0.0f + x` stay as run-time operations, `mtc1 $0` per block); (4) the three dot products are named locals computed second/centre/first before the first comparison (inline `&&` evaluates the second lazily); (5) `index` declared before `foundA` for `$s2/$s1`. Residual: retail loads `pair.first.z` into `$f2` and `pair.first.x` into `$f0` together at the top of the first direction block; ours loads z after the first store (statement order, named temporaries, `RwV2dDotProduct` and pragma sweeps did not move it).

### Housekeeping (batch 14)
- btlUnit.c now includes `btlActorRecord.h` and drops its copies of `BtlUnitAnimPair` / `BtlEnemyActorRecord` / `iGpffffb728` (project approval; btlUnit.c verify unchanged, 165 MATCH / 7).
- `btlCalls.h`: `func_002db740` and `func_002dd5e0` (identical to the local externs in btlAction.c).

### Gates (batch 14)
- `verify --json build/full.json`: 7,774 MATCH; `cmp.py` against `merged402.json`: two changed rows, `func_002f3a80` NONMATCHING -> MATCH (+2,336 B) and `func_002ecc60` asm-only -> typed NONMATCHING (nd 18).
- `plausibility_audit --gate --callcast --unions`, `name_audit`, `reloc_audit` (0 wrong call targets), `literal_audit`, `defuse_check`, `protos_lint` (381), `name_dupes` (+ unit test): pass. `configure.py && ninja`: both sha1 OK; `link_report`: 26 demotions.

## Batch 15 (batch an earlier batch)

| Address | Reconstruction |
|---|---|
| `002F05F0` (2,112 B, btlVoice.c) | Three-summon action (the boss "call the three units" skill): copies formation record 6, queues the animation / camera / rotate / colour packets, creates the three summoned enemies (`summonUnits[3]`, `datUnitEcAddEnemy(gBtl->startInfo.enmUnits, id)` through `FUN_00289650`), parks them at `y = -1000`, then the formation, callback (`func_002efd20`, now `void*`), camera and light packets with two walks over the action list (`prev` links, `unk_1a & 1`). `(s16)action->target.specificId` into an `s32` (retail `lh`, one re-extension) and `opt_loop_invariants on` + `opt_lifetimes on`; the declaration order came from `build/s16/perm.py` (random permutations of the local declaration block, 60 candidates: three at 0 edits). |
| `002EFE50` (1,840 B) | One-summon variant of the same action. Retail loads the summon id with `lh` into an `s32` and keeps a second copy `summonCode = (s16)summonId` (one `dsll32/dsra32` after the formation call) for the compare with 0x119 and for `btlUnitInitFromCharId`; `animFrames` is an `s32` from `func_002838d0`. The `(s16)` cast has to stay on an `s32` that was loaded unextended (`summonId = action->target.summonIds[0]`): with `(s16)` on the load or an `s16` variable the compiler drops the extension (grid of 32 type/cast combinations, 52 -> 21 -> 0 edits). |
| `002EABF0` (1,632 B) | Two-unit-to-one merge split (the reverse of 002EB2C0): the walk over the action list sorts the 0x105/0x106 units into `units[charId != 0x105]` and the 0x115 action into `merged`, hp is clamped per unit (`maxHp = (maxHp < hp) ? maxHp : hp;`, `u16` locals: retail repeats the 0xFFFF mask and loads the 1 with `daddiu`), then the packet chain from skill 0x166. 29 -> 21 edits with the `u16` locals, 21 -> 0 with a permuted declaration order. |

### Levers (batch 15)
9. **`tools/rareduce.py` + `tools/ra_sim.py` take seconds on a cached unit** (the reduced unit snapshots in 4 s here); they give the colouring order and name the vregs (`dmove rN, r2` after a call is a declared local). Used to read the `002F2B90` / `002EB2C0` residuals, where a group of nodes swaps colours.
10. **`build/s16/perm.py FN MARKER N [seed] [full|local]`** writes N permutations of a function's local declaration block and scores them in one `fn_splice.py score` run (about 1 minute per 60 candidates); for large packet builders the colours are decided by the declaration order and this finds it (`002F05F0`, `002EFE50`, `002EABF0` went from 20-50 register-only edits to 0).
11. **An `if` with an empty arm and a ternary differ**: `if (a < b) {} else { a = b; }` compiles to one inverted branch, `a = (a < b) ? a : b;` keeps retail's `slt / beqz / b / daddu` shape (`002EB2C0`: 66 -> 58 edits and no structural difference).

### Typed NONMATCHING (batch 15)
- `func_002f2b90` (1,536 B, 32 register-only edits, 381/381 instructions): Residual in the body. `ra_sim`: retail colours `action` and the second formation packet `$s2` and the three parent packets (start / animation / effect) `$s4`; ours the other way round.
- `func_002eb2c0` (1,824 B, 11 register-only edits, 454/454): retail keeps the cached `units[1]` in `$s0` and the group parent packet in `$s2`; 400+ declaration orders and local swaps best 11.

### Housekeeping (batch 15)
- New typed table `BtlVoiceBossForm D_0069A1D0[]` (`{charId, skillId}` per boss phase); `func_002f3190` reads `.charId` instead of the raw `DAT_0069a1d0 + count * 4` (status unchanged).
- `btlUnit.h`: `btlUnit00284c90 / 00285e50 / 00285f20` (identical to btlAction.c's local extern for 00284c90); `btlUnit002843e0` stays a file-local extern in btlVoice.c because btlUnit.c defines it with `s16 frame` and btlAction.c declares it `u16 pose`.
- `func_002efd20` takes `void* data` (packet callback, like `func_002ecf80`).

### Gates (batch 15, on p3fes-complete 24c70c063)
- `verify --json build/full.json`: 7,788 MATCH; `cmp.py` against `merged409.json`: five changed rows, three NONMATCHING -> MATCH (002F05F0, 002EFE50, 002EABF0: +5,584 B) and two asm-only -> typed NONMATCHING.
- `plausibility_audit --gate --callcast --unions`, `name_audit`, `reloc_audit` (0 wrong call targets), `literal_audit`, `defuse_check`, `protos_lint` (363), `name_dupes` (+ unit test): pass. `configure.py && ninja`: both sha1 OK; `link_report`: 26 demotions.

## Batch 16 (batch an earlier batch)

| Address | Reconstruction |
|---|---|
| `002F0EA0` (1,536 B, btlVoice.c) | Three-form boss intro: counts the live units of the three forms (0x116-0x118, leader 0x10D) against `gBtl->bossSlots[3].count`, picks the formation record (2/3, 4/5) by `count == 1` and by whether all forms are alive, then the per-slot packet chains (`bossSlots[slot].object` are `BtlAction*`) and the leader callback `func_002efdb0` (now `void*`). The count is a `u16 expected` widened once into an `s32 count` after the unit walk (retail `andi 0xFFFF` there); `gBtl->unk_b60w` (the word at 0xB60) is the flag, not the halfword view. Declaration order by `perm.py` (24 -> 17 -> 0). |
| `002F2550` (752 B) | Short boss intro: formation record 3, the 0x66 sprite packet, camera move through four `RwV3d` constants (`D_0069A250/270/290/2B0`, `fGpffff82e0` duration), SE packet, two formation packets with the 0x45 cast message and the callback `func_002f23d0` (now `void*`). Declaration order by `perm.py` (33 -> 0). |

### Typed NONMATCHING (batch 16)
- `func_002eba50` (1,136 B, 28 register-only edits, 281/281 instructions): the dead-unit revival chooser (`E1A4_97/98/99.ADX` streams `D_00699D80/90/A0` by which of units 0x105 / 0x106 is the target). Two details that did matter: the result of `btlUnitCreateAnimPacket` goes through the `animPacket` variable in the early-return loop too (retail copies it to `$s3`), and the `pair`/`dead` stack arrays are declared `pair` first (retail has the dead units at 0x90 and the pair at 0x98). Residual note in the body.

### Gates (batch 16, on p3fes-complete 24c70c063)
- `verify --json build/full.json`: 7,790 MATCH; against `merged409.json`: the five batch-15 rows plus `002F0EA0` (+1,536 B) and `002F2550` (+752 B), and `002EBA50` asm-only -> typed NONMATCHING.
- `plausibility_audit --gate --callcast --unions`, `name_audit`, `reloc_audit` (0 wrong targets), `literal_audit`, `defuse_check`, `protos_lint`, `name_dupes` (+ unit test): pass. `configure.py && ninja`: both sha1 OK; `link_report`: 26 demotions.

## Batch 17 (batch an earlier batch): camera pair `func_002e4a40` + `func_002e5060` (btlVoice.c)

| Function | What it is / what moved it |
| --- | --- |
| `002E4A40` (1,296 B) | Battle-camera close-view reset (the P3 twin of `btlCameraFrameAction`'s close branch): `canClose` from the file's inline `btlCameraGetCloseView(action)` (retail inlines the two state switches, `0x1c/0x1d` party and `0x12/0x1f` enemy, into one shared `canClose = 1` block); `1.25f * floorY` written twice (a `distance` temporary is CSEd away: 8 -> 0 edits). No pragma needed (the earlier `opt_loop_invariants`/`opt_lifetimes` pair did nothing once the helper was in). `aim.y += ...` adds to an unwritten stack word exactly as retail does (`lwc1 $f1, 0xA4($sp)`). |
| `002E5060` (2,112 B) | Party-actor close-up: `BtlVoiceQuatBlend` (the `FUN_004be310` slerp cache: two quaternions, angle, near-parallel flag), the sine polynomial weights `fGpffff8044..8058`, a random side swing/tilt for the close-up, otherwise the scripted boss key `cameraKeysA[datCalcRand(2)]` and a 2 s `FUN_002a3110`. The two arms of the close-up share `farDistance = 2.75f * h` / `fGpffff80d8 * h`. 136 -> 0 edits through: declaration order (reverse of stack order), `unit->scale * unit->sphereRadius` written as one CSEd product, the charId test as `switch (charId) { case 0x10b: case 0x110: if (btlUnit00282c30(unit) != 4) { closeUp = 1; break; } default: closeUp = 0; }` (one shared `closeUp = 0` block; an `if/else` or `||` condition emits two), and `yaw = (effMiscRand(0) & 1) ? 30.0f : -30.0f;` as a conditional expression (an `if/else` threads its join straight to the outer join; retail keeps a join block). No pragma needed. |

Lesson (cost me about 40 compiles): a `jal` in the first block that looks like "the helper was not inlined" can simply be an implicitly declared helper that does not exist. Check the name against the definition before bisecting inline heuristics. `btlUnit00282c30` (`s16`) is now declared in btlUnit.h.

### Gates (batch 17, on p3fes-complete 488cc2426)
- `verify --json build/full.json`: 7,801 MATCH; against `merged412.json`: `002E5060` asm-only -> MATCH (+2,112 B); `002E4A40` was already merged as MATCH from the work-in-progress commit (+1,296 B).
- `plausibility_audit --gate --callcast --unions`, `name_audit`, `reloc_audit` (0 wrong targets), `literal_audit`, `defuse_check`, `protos_lint` (358), `name_dupes` (+ unit test): pass. `configure.py && ninja`: both sha1 OK; `link_report`: 26 demotions.
- btlVoice.c: 214 MATCH / 6 NONMATCHING of 220 (`func_002e58a0` 36, `func_002eb2c0` 11, `func_002eba50` 28, `func_002ecc60` 3, `func_002f14a0` 14, `func_002f2b90` 32 edits).

## Batch 18 (batch an earlier batch): event path debug view `FUN_00395950` (mt_misc.c)

| Function | What it is / what moved it |
| --- | --- |
| `00395950` (1,232 B) | Debug view of the event camera path (`EvtEventWork::debugPath`, a chain of cubic Bezier segments, `3 * segments + 1` points): the points as spheres (end points, 7.5 radius; the selected one 15 in blue) and axes (handles), then each segment sampled into 20 line pieces through `MT_Scene_EvalCubicBezier` (SoA control arrays initialised from rodata), drawn with `RwIm3DTransform` + `func_004f2150(rwPRIMTYPELINELIST)` + `func_004f1f80`. 204 -> 0 edits through: `opt_loop_invariants on` (hoists `segment * 3` into the extra saved `$s5`: 204 -> 59 and the 0x700 -> 0x710 frame), the arrays and matrix declared in the drawing block (their rodata copy follows the `pathRequest == 1` test), `RwIm3DVertexSetPos/SetRGBA` macros for the vertices (the two `_packed` temporaries), the two highlight colours as one `RwRGBA colors[2]` (separate locals put `point` below them: 40 -> 2) and the segment end as `next = t; next += 0.05f` (a plain `t + 0.05f` argument puts the constant first in `add.s`: 2 -> 0). |

New: `EvtDebugPath` (mt_evtNode.h; `EvtEventWork::debugPath` replaces `unk_6f0`, `FUN_00395930` takes the path pointer), `RwIm3DTransform` returns `void*` as the SDK declares it (include/rw/rwcore.h; retail tests the result), `FUN_00395950(EvtEventWork*)` prototype, the call site passes the work pointer instead of `(int)work`.

Checked and left as residuals this session: `FUN_0041c180` (2 edits: retail clears the pose node's storage with `sh`, an s16 view of the s32 `FclNodeValueStorage`), `FUN_004339d0` (4 edits: `if/else` with both arms returning 0 does not survive as written; every spelling folds the test away or inverts the branch), `H_Cursor_UpdateTask` (3 edits: near-Z load order), `FUN_0038a180` (the retail loop reloads four halfwords each iteration while keeping their `lui` hoisted; the union-member spelling hoists the loads, separate `s16` externs reload but go gp-relative), `func_002f14a0` (register pair: `count` is the highest-index node, so it is coloured first), `func_002eb2c0` (`v52` is pushed one pass earlier than `v35`/`v33`).

### Gates (batch 18, on p3fes-complete 29f7767d3)
- `verify --json build/full.json`: 7,802 MATCH; against `merged413.json`: `00395950` asm-only -> MATCH (+1,232 B); no other row changed.
- `plausibility_audit --gate --callcast --unions`, `name_audit`, `reloc_audit` (0 wrong targets), `literal_audit`, `defuse_check`, `protos_lint` (357), `name_dupes` (+ unit test): pass. `configure.py && ninja`: both sha1 OK; `link_report`: 26 demotions.

## Batch 19 (batch an earlier batch): event menu path editor `FUN_0037cfe0` (mt_evtMenu.c)

| Function | What it is / what moved it |
| --- | --- |
| `0037CFE0` (1,264 B) | The event menu's "add Bezier segment" command on the edited path table `DAT_00958700` (the same `EvtDebugPath` shape the debug view `FUN_00395950` draws: segment count at +1, 25 control points at +4; the 0x4c words `FUN_0037cf50` copies in). Segment 0 leaves the stored position along the matrix built from the stored angles (`MT_Scene_BuildResMatrix`, its `at` vector); later segments continue the end tangent of the last one (end point sampled at 0.95 and 1.0, `printf` of the direction promotes through `fptodp`), handles at 0.33 and 0.66 of 200 units. 265 -> 0 edits through: `opt_loop_invariants on` (table address + `base * 12` hoisted out of the control-point copy), the count-zero arm `return`s after its own increment (retail lays that arm out between the copy loop and the continuing arm's tail), `points[0] = DAT_009585b8` as a struct copy, and a real `f32` prototype for `MT_Scene_EvalCubicBezier` (an implicit declaration promoted the 0.95 argument to a double). |

New/changed: `EvtDebugPath` now holds the full 25-point table; `EvtMenuSoundCurve` became `EvtMenuPath { u32 words[0x4c]; EvtDebugPath path; }` (the table was never a sound curve); `DAT_009585a8/b8` are `RwV3d` objects (`FUN_0037cf50` still exact); `MT_Scene_EvalCubicBezier` is declared in `Scene/mt_sceneFunc.h`; the unused word externs `DAT_00958704..54` and `DAT_009585ac/b0/bc/c0` are gone.

Typed NONMATCHING draft: `FUN_0037b5d0` (1,200 B, 18 edits, was asm-only): the control-camera page handler (`FUN_0037afc0`'s sibling). Everything matches except three unthreaded jumps retail keeps at the end of the right-button arm (Residual note in the body; `pragma_sweep --extra --include-schedule` ties on all knobs).

### Gates (batch 19, on p3fes-complete ddee3a91a)
- `verify --json build/full.json`: 7,810 MATCH; against `merged415.json`: `0037CFE0` (+1,264 B) and `00395950` (+1,232 B, from batch 18, not yet in the report) asm-only -> MATCH, `0037B5D0` asm-only -> typed NONMATCHING.
- `plausibility_audit --gate --callcast --unions`, `name_audit`, `reloc_audit` (0 wrong targets), `literal_audit`, `defuse_check`, `protos_lint` (356), `name_dupes` (+ unit test): pass. `configure.py && ninja`: both sha1 OK; `link_report`: 26 demotions.

## Batch 20 (batch an earlier batch): parameter-up event `FUN_00399c40` (mt_evtCustomEvent.c) + one Bezier path type

| Function | What it is / what moved it |
| --- | --- |
| `00399C40` (2,336 B) | The custom event that raises academics, charm, courage or one of the hero Persona's five stats: rolls 40/30/20/10 % for one of four payload amounts, applies it when the event config says so (clamped to 999 for the three social stats), then shows the old and new level strings through the message window (`paramud.pak/.bmd`). New `EvtPayload00399C40` (command payload view) and the full `EvtCustomWorkA560` (0x5c bytes). 200 -> 0 edits through: the roll bucket and the flag index are two locals (one shared local sits in a saved register, retail keeps the bucket in `$v1`); `s32 point` for the level lookups and `s16 newPoint` for the clamp; the stat test of `mode == 1` as a `switch` with a default arm, cases written ascending (an `||` chain ends on `bne` and falls into the return; descending source gives ascending compares); `> 999` for the clamp (`>= 1000` puts the compare in `$v0`, retail uses `$at`); the empty first arm of the flag chain assigns `index = 0` (retail branches over the chain there); `u16 resourceId`. |

Prototype lesson (it demoted `FUN_0039a5c0` until fixed): giving a callee a prototype that narrows (`void FUN_003bb010(u16, u8)`) changed the call in a neighbouring MATCH function that was written against the implicit declaration (an extra `andi 0xffff`). The file-scope prototype is `int FUN_003bb010(int, int)`, which compiles both call sites as before; check `link_report` after touching any prototype in a unit with several MATCH callers.

### One type for the 0x130-byte Bezier path block (prep)
`EvtBlock130`, `EvtBlurPoints` and my `EvtDebugPath` were the same block: the event menu's edited path (`DAT_00958700`), a child's `ownedBlock40`, the event file's block table (`EvtSceneSource::blocks`) and the debug view's path. One definition, `EvtBezierPath { u8 flag; u8 segments; u8 pad[2]; RwV3d points[25]; }` in mt_evtNode.h. `MtSceneCurve` stays: it is the scene-side format of the same shape with the segment count in byte 0. `evtBlurFilterCopyPoints` (0038d840) was neither about a blur filter nor loosely typed: it is `evtBezierPathToCurve(const EvtBezierPath*, MtSceneCurve*, s32)`, declared once in mt_evtNode.h (registry name updated, the unused K&R copies in scrTraceCode.c / scrComuCommand.c / mt_evtMenu.c and the local extern in mt_evtMain.c removed). Status-identical (full verify unchanged against merged416 apart from the rename row).

### Gates (batch 20, on p3fes-complete 7a127e908)
- `verify --json build/full.json`: 7,814 MATCH; against `merged416.json`: `00399C40` (+2,336 B) and `0037CFE0` (+1,264 B, batch 19) asm-only -> MATCH, `0037B5D0` asm-only -> typed NONMATCHING, `0038D840` renamed.
- `plausibility_audit --gate --callcast --unions`, `name_audit`, `reloc_audit` (0 wrong targets), `literal_audit`, `defuse_check`, `protos_lint` (354), `name_dupes`: pass. `configure.py && ninja`: both sha1 OK; `link_report`: 26 demotions.

## Batch 21 (batch an earlier batch): two-timing event `FUN_0039b950` (mt_evtCustomEvent.c)

| Function | What it is / what moved it |
| --- | --- |
| `0039B950` (1,856 B) | The "caught two-timing" custom event: takes the links from the global pick table (`FUN_00172e40`, now `DatLinkPicks*`: six links, a count, the second link and the days since April 5) or three fixed ones, then per link creates the character model, walks it along the event's Bezier path (`evtBezierPathToCurve` forward, `MT_Scene_BeginResPathAnimById`), plays the reaction lines through the message window, starts the follow-up message task and walks the character back (reverse path). New `EvtCustomWorkC090` (0x6c bytes), `EvtPayload0039B950`. 152 -> 0 edits through: `config` read once at the top into the saved register that retail uses, real prototypes where a call passes a float (`MT_Scene_BeginResPathAnimById`, `FUN_003b9320(.., f32)`, `evtCommandParamF32`), a `u16 resourceId` plus an s16 payload view (`lh` at the load, `lhu` at the calls), a named message `line` (the one-expression sum swaps the `addu` operands), two index locals for the copy and call loops, `s8 MtSceneCurve::segmentCount` (retail reads it with `lb`), and `opt_loop_invariants on` (work pointer first in the `links[i]` address adds). |

Also: `0x10a4e0` was renamed `sdkSndStartStream`'s registry; `FUN_00399c40` calls it under that name (an unresolved name showed up as a wrong call target in `reloc_audit` and a demotion in `link_report` until fixed).

### Gates (batch 21, on p3fes-complete e4d203295)
- `verify --json build/full.json`; against `merged418.json`: `00399C40` (+2,336 B) and `0039B950` (+1,856 B) asm-only -> MATCH, nothing else changed.
- `plausibility_audit --gate --callcast --unions`, `name_audit`, `name_dupes`, `reloc_audit` (0 wrong targets), `literal_audit`, `defuse_check`, `protos_lint` (354), `link_report` (26 demotions); `ninja`: both sha1 OK.

## Batch 22 (batch an earlier batch): gift event `FUN_0039c440` typed draft (mt_evtCustomEvent.c)

`FUN_0039c440` (2,336 B, was asm-only) is now a typed NONMATCHING draft at 4 edit instructions of 582 (Residual note in the body: in phase 10 retail loads the two reaction frames before the float constant and the resource id of the `FUN_003b91c0` / `FUN_003b9320` calls; no spelling or pragma knob moved it). What got it from 171 to 4: `opt_loop_invariants on` (`row * 4` hoisted out of the gift scan), the scan as a `static inline` helper (retail inlines it, assert included, into phases 0 and 6) with its locals declared `gifts`, `column`, `count`, per-arm `work->link * 3 + n` (no shared `line` local), `u16 gift` and a `link` local read before the points lookup, `work->points <= thresholds[n]` (`$at` form), `(giftPoints + link * 16)[slot]`, an own index for the mask loop, `s32 frame`, and a block-scope `f32` prototype for `FUN_003b9320`. New types: `ComuSasoiData::giftPoints` (0x648) and `gifts` (0x67c), the full `EvtCustomWorkCD60` (0x6c), `EvtPayload0039C440` (gift target frames, resource, reaction frames). Status check: full verify against `merged418.json` changes only the three custom-event rows (two MATCH from batch 21, this draft asm-only -> typed NONMATCHING); protos_lint 354, link_report 26 demotions, reloc_audit 0 wrong targets.

# Recovery inventory 20

Batch order: biggest asm-only first, then near misses. Recovered so far: **seven asm-only functions
are now typed C: five MATCH** (`func_0024dc90`, `FUN_001d5220`, `FUN_003a0e90`, `FUN_0039a8a0`,
`FUN_00398530`; 19,392 B) **and two typed NONMATCHING drafts**: `func_001f4a00` (8 edit instructions of 615) and
`func_001f3270` (15 of 1271).

## Recoveries

| Address | Source | Reconstruction |
|---|---|---|
| `func_0024dc90` (5,120 B) | `gc_pose.c`, `gc_pose.h` | Camera-pose queue update. `GcPoseManager`'s `queueCount`/`duration`/`segmentFrames` are `s32` (signed compares and `cvt.s.w`); `vector.values[]` is `GcPoseController*`; the manager comes from a `gcPoseGetManager` helper; `6.2831855f` is a literal. Function-scoped `opt_loop_invariants on` + `opt_lifetimes on`, plus a `motion` pointer in the two rotation case-3 arms. `61f58326c` |
| `FUN_001d5220` (1,984 B) | `k_fldFilter.c` | Field camera controller update. `RwV3d p = K_FldFrame_CtlGetPos(..)` as an initializer; `rwSqrt` for the xz distance but libm `sqrtf` for the segment lengths; `vx/vy/vz` reused for both offsets; `FUN_0048d480(curve, mode, time, dst, aux)` argument order; empty `case 1: case 4:` arms; `upper > 8`; FPR local order `weight` first, `dy` before `dx`. `ab46def35` |
| `FUN_003a0e90` (3,440 B) | `mt_evtCardEffect.c` | Card-effect task state machine. `entry = work->resStates; entry += i;` (a plain index puts the base add in the wrong order); `card->alpha > 0xff`, `tint.g > 20`; `FUN_0039f850` returns `u32`; `EvtMessageCard` grown to 0x4c (`dialogPhase`, `flag34`, `flag3c`, `EvtPMCounter timer`). `aeab6f45e`, protos fix `57936a0e4` |
| `FUN_0039a8a0` (3,984 B) | `mt_evtCustomEvent.c` | HanDenwa 34-phase task. `EvtCustomWorkB830` is the full 0x8dc work (`links[30]`, `activeLink`, `skills`, `EvtPMCounter timer`, window, answer). `opt_lifetimes on` (36 -> 0). Arcana ids go through `s8 arcana = FUN_0016df30((s16)link)`; the two persona voice messages through a `text` local; `FUN_0039f050` takes an `s32` link. `a875b1fcb` |
| `FUN_00398530` (4,864 B) | `mt_evtCustomEvent.c` | Noon invitation ("HiruSasoi") task, 42 phases. `EvtCustomWork9830` is the full 0x9c work (`ComuSasoiCandidate record` at 0x10, `candidates`, `rule`, `EvtPMCounter timer`, `heroResourceId`, `pathLength`). Typed 0x38 `ComuSasoiCandidate` records in `ComuSasoiCandidates.entries[]`, `ComuSasoiRule` message halfwords, `EvtPayload00398530` (s16 `resourceId`). Levers below. `ef6ec2adf`, `5bf3a6bae` |
| `func_001f4a00` (2,460 B) | `sfl_root.c`, `sfl_data.h` | Typed NONMATCHING draft, 8 edit instructions of 615. `SflShuffleRates`/`SflShuffleSpeed` typed tables; `sflScriptQueueSwap/Close/SetCardValueCommand` take `s32`; a `jitterRange` variable divisor for the `% 1`; `opt_lifetimes on`. `c3ae1fc81`, `588d6285e`, `57bfa505c` |

| `func_001f3270` (5,088 B) | `sfl_root.c`, `sfl_data.h/.c`, `battle.h`, `sfl_card.c`, `sfl_result.c` | Result-card picker, typed NONMATCHING draft, 15 edit instructions of 1271 (was asm-only). Typed tables `SflCardRank`/`SflCardRange`/`SflRewardRow`/`SflBlankRanges`/`SflSpanWeights`/`SflActionRow` behind `func_00209dc0/dd0/e10/e20/e60/e70`; `BtlEncountTable.rewardRank`; `SflResultEntryHeader entries[6]` and the check record; `sflCard002536b0/002537f0` return the node; `sflResult001f9680` takes the entry header; `BrCardWork.enemyLevel` is `s32`. `8fec76607` |

## Measured residuals

- `func_001f4a00`: the weight read in the second selection loop is `addiu $v0,$v1,0xC0; lw $v0,0($v0)` in retail and `lw 0xC0($v1)`
  in ours. Many source forms (typed member, local pointer, indexed record, swapped operands) measured the same 8 edit instructions.
  No honest struct spelling reached the two-instruction form.

- `func_001f3270`: 15 edit instructions, all the stack offsets of seven spilled scalars (the slot-loop counter at 0x120 retail / 0x160 ours, the span row pointer and `first`/`last`): the spill slots are numbered in a different order. Two 300-600 iteration declaration-order hill-climbs of the locals (`build/s25/ra_search.py`, ~1 s per candidate with `fnalign --candidate`) took 502 -> 114 edit instructions of the register colouring but never moved those slots; the last 100 came from structure, not order.

## Levers that generalise

- **Spill-slot / saved-register colouring of a 1,200-instruction function is searchable**: with `fnalign --candidate` a candidate costs about a second, so hill-climb the declaration order of the scalar locals (swap / move one line, keep arrays in place) after the structure is right. `opt_loop_invariants on` + `opt_lifetimes on` together took `func_001f3270` 666 -> 502 before any search; separate `s8 level`-style locals and `if (a == b) {} else {...}` (empty then) shapes mattered more than order.
- **Unfolded `addiu 0x380` before `lhu 2($v0)`** in a loop = the element is addressed through a pointer local (`slot = &slots[k]; slot->weight`), a folded `lhu 0x382($v0)` = direct `slots[k].weight`; reading a member of the same pointer after the loop (`slot->id`) keeps the pointer; re-form it with `slot = &slots[k]` to get retail's second `sll/addu/addiu`.
- **`slt $at` vs `slt $v0` at the same compare**: `$at` is the immediate-branch form; the asserts that follow a `printf` call compare `> 6` / `> 4`, a `<=` second operand (`work->x >= min && work->x <= max`) gives `$at`, the `>=` form `$v0`.
- **A float scale into a u16**: `scaled = 2.0f * (f32)chance; chance = (u16)scaled;` (a separate u32 temp) merges the two `cvt` arms before one `andi 0xffff`; `chance = (u16)(2.0f * (f32)chance)` masks in each arm.
- **A retail call with a stale extra argument register is a real 2-parameter function**: `FUN_0039f7c0` forwarded `$a1` to `itfMesMng003a3ba0(handle, hiddenMask)`; the 1-parameter definition only matched because `$a1` passes through.
- **Launder retyping**: a u32 handle that two sites cast to a pointer is the pointer's type (`voiceMovie` is the voice movie task because `FUN_001166a0` creates a task); an out-parameter that stores a global's address is `T**`; `FUN_00394c30(u32 movie)` was the `EvtSceneSource`; a struct-typed copy helper takes the struct (RwV3d) and the callers' locals become that struct instead of cast arrays.

- **Retail callee unprototyped, caller passes an extra register** (`FUN_00398530` cases 13/33): an `addiu $a1,$zero,4` on the second
  compare constant of a `!= 5 && != 4` test (instead of `$v0`) means the constant is the second argument of the next call
  (`FUN_0039f7c0(window, 4)`): the allocator coalesced the compare constant into the argument register. m2c's `func(arg, 4)` was right
  and the 1-parameter definition ignores it; an old-style declaration reproduces it (13 -> 9 edits).
- **One shared s32 temp** (`FUN_00398530` case 0): `datGetSocialLinkLevel` is `s8`, and a separate `s8 level` local lets mwcc CSE `level + 1`
  across the two `FUN_001723a0` calls (`addiu $s1,$v0,1` held, two `daddu $a1,$s1`). Retail keeps the value in `$s1` and recomputes
  `addiu $a1,$s1,1` each time because the one s1 temp (`line`/`value`) is also the message-id temp of the later cases: 9 -> 0 edits.
  When a retail saved register holds a short-lived value that retail recomputes from, look for a wider local shared with the other cases
  instead of a second variable.
- **`switch (x) { case 1: ... break; }` for a one-armed `x == 1` test**: retail's `beq $v0,$v1,.+4; nop; b .+9` (the extra jump over
  the body) is the single-case switch; `if (x == 1 && g)` and nested ifs compile to `bne` straight to the end (-21 edits).
- **A repeated if/else chain with a table search that falls through to a constant is a `static inline` with `return`s** (called with by-value
  parameters): the `return table[i].percent` / `return 10` shape joins at the caller's temp, which matches retail's two inlined copies.
  A `u8 id` chain per case measured 171 vs 124, then 85 with `opt_loop_invariants on` (the table base is hoisted before the loop in retail).
- **Two work structs sharing a `{count, limit}` pair** (`EvtPMCounter`, 8 bytes at 0x88/0x890): the frame wait is one static inline over
  `EvtPMCounter*` (`timer.count = 0; timer.limit = N;` / `if (count >= limit) return 1; count++; return 0;`), inlined in this unit as retail does.
- **Unprototyped narrow-id callee** (`FUN_003c3f40(u8 index)`): retail `slti $at,$v0,0x2a` compares the `lbu` value while the argument gets
  `andi $a0,$v0,0xFF`: a `s32 eventNo = (u8)x; if (eventNo < 0x2a) f(eventNo)` with a `u8` parameter reproduces it.
- **`lhu` at the use, `lh` at the store**: a u16 work field read from an `s16` payload view (`EvtPayload00398530.resourceId`) stores with `sh` and loads with
  `lhu` at every call. A new payload view named after the handler address goes into the tagged `EvtChildPayload` union.
- **A prototype added to a shared header can break a MATCH in an unrelated unit**: `FUN_003b7090` with a `u16` parameter broke
  `evtCustomEventReleaseRes` (its comment says the unit needs the old-style form), and five units declare `MT_Scene_CreateResModelNpc` with
  their own parameter types. Run `tools/verify.py` over the whole includer set (a full verify takes ~15 min) after any header prototype.
- **An opaque record buffer is `void*`**: `FUN_003be8e0(socialLink, void* entry)` only forwards the buffer to the asm `FUN_003be2a0`, and three
  callers pass a typed candidate record, a `u8[64]` and a `u8[]`.
- **mwcc `fnalign --candidate` scoring** (a scratch `sw.py` over a candidate function text with `sub` replacements) found every lever above in
  one to three passes; the decisive moves were `opt_loop_invariants on` (124 -> 85) and the single-case switch (83 -> 62).

## Gates

- Batch 1 (through `588d6285e`, upstream `7dee7ed67`): 10,140 MATCH, link 26.
- Batch 2 (through `5bf3a6bae`, merged on p3fes-complete `1a42e794b`): 10,160 MATCH (merged452 has 10,156; no MATCH lost),
  plausibility/callcast/unions/puns clean, name gate clean, protos_lint exit 0,
  reloc exit 0, literals exit 0 (2,758 functions, 3,659 distinct literals, 0 mismatches), defuse exit 0, both image SHA-1s OK, link 26 demotions,
  NUL-filled files 0.

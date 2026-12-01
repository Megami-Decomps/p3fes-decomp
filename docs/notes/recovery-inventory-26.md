# Recovery inventory 26



## Recovered (verify.py `MATCH`, honest bodies)

| Address | Source | Bytes | Was | Fix |
|---|---|---|---|---|
| `mtMiscAppendEntry` | `mt_misc.c` | 64 | 1 edit, raw-offset Residual | `s32 count = table->count;` then `table->entries[count].field = ...` direct subscripts and `table->count = table->count + 1;` (the reload after the stores is retail's). The element pointer the old body used made the sum base-first (E.5), the direct subscript is scaled-first as retail. |
| `FUN_001FFC60`, `FUN_00204AF0` | `bcm_main.c` | 724, 232 | 4 edits each (an untagged `union { u32; s16 }` was the 0-edit spelling) | `BcmActionEntry.id` is `u16` (`include/Main/Battle/Cmd/bcm_main.h`). With a `u16` id and the `s16` parameter of `datSetAiTactic` both arguments are converting loads and come out id-first, as retail; with an `s16` id only the tactic needs a conversion and mwcc loads the converted argument first (the arguments are evaluated heaviest first). `FUN_00204760`/`FUN_00205000` call `func_00177790(action->id)` directly (the `s16` inline `bcmCharacterName` made them load through a temporary); the wrapper is gone, its four constant callers call `func_00177790(4/6)`. `actionId = (u16)action->id` lost its cast. |
| `FUN_00403800`, `FUN_00403830` | `fclShopMisc.c` | 48, 48 | `long` shift spelling (nd 10) | `availability->end.month` / `->end.day`, the `FclShopDateBits` bitfield members the header already had; mwcc emits the `lh; dsll32; dsra32` extraction itself and the `s32` return adds nothing. |
| `FUN_003f0d60` | `fclShopMisc.c` | 344 | `long amount/socialLink/selected`, `(s64)amount` (nd 23) | the real cause was `func_0016e2b0` being implicitly declared in the Fcl unity: a K&R call takes no argument conversion, which is why the `(s16)`/`(s64)` casts were needed. With `void func_0016e2b0(s16 socialLink, s32 amount);` (the signature the other four files declare) the locals are `s32`, the casts go and the function returns `amount`. |
| `FUN_0040b910` | `fclShopMisc.c` | 2,116 | 16 edits (`long closingSide = 1`, left from the u64 callee) | `if (locked == 1) { FUN_004072d0(owner, 11, 1); ...`: the literal needs no local once the callee takes `s32 side`. |

| `FUN_003d74f0` | `fclCombineMisc.c` | 336 | 8 edits (pick-loop cursor `$s2` / index `$s3` exchanged) | the candidate insertion is written through the function's own `node` (`node = FUN_003c4910(candidates, 0, 0); node->key = skill;`): with `opt_lifetimes on` the pick loops' cursor is then a later web of `node`, numbered after the later web of `i` (F.19). |
| `func_002c0070` | `btlEffect.c` | 515 | 20 edits (two sorts' index/bound registers exchanged) | the bound is `count - 1` in the loop test (no `last` local) and the sorts reuse the quad loop's `i` as their index under `opt_lifetimes` (matching-levers F.32); `selection->count <= 1` is D.8's early-return spelling; the dummy `j` is gone. |

## Improved, still NONMATCHING

| Address | Source | Edits | Fix |
|---|---|---|---|
| `FUN_003d5510` | `fclCombineMisc.c` | 23 -> 2 | the slot bit is `fclCombineSlotBit(u32 slot) { return 1u << slot; }` (matching-levers F.15: the unsigned parameter turns the narrowing of the `s16` slot counter into a conversion of its own, retail's second `dsll32/dsra32`); `FUN_003d8260`/`FUN_003d8370` (`mask |= fclCombineSlotBit(i)`) are the helper's other users and stay MATCH; the dummy `one` local is gone. Left: retail orders narrow, `lhu` of the persona id, shift; ours puts the `lhu` first (the bit before the id load gives the same 2). `FUN_003d5a40`, the third `1 << j` site, breaks with the helper (221) and keeps its own spelling. |
| `FUN_003c9570` | `fclMisc.c` | 4 -> 4 | `s32 window` (itfMesCallees.h's prototype; the Fcl unity declared `u64`). |
| `FUN_003aea50` | `frTagTable.c` | 7 -> 7 | returns `u32` (it returned `u64`, no user). |

## Fresh-draft round (m2c from the retail asm, rewritten with the file's types)

`tools/setup_m2c.py` installs m2c; for functions already carved out of the split asm (the Fcl unity) `tools/retail_asm.py NAME HEXADDR` writes an m2c-readable `.s` from the retail bytes (rabbitizer, R5900) and `m2c_decompile.py - NAME --asm FILE` decompiles it. Per function (edits before -> after):

| Function | Edits | Result |
|---|---|---|
| `btlActionInitStateMoveTarget` | 32 -> 2 | the draft's `var_s3 = 1; spCC = 1;` gave the flag order (`doMove = 1; usesUnit = 1;`: 32 -> 9) and the persona reach written as accumulate statements (9 -> 2); the last two are a load order (`targetedActions[0]` before `unit`) whose swap moves the unit colours (17). F.39 |
| `FUN_003f33d0` | 64 -> 9 | one shared scan cursor (64 -> 19; the draft shows `sp7C` as one memory slot), `opt_loop_invariants` + `opt_lifetimes` on with a measured note (11), the two `if ((other = ...) != NULL)` tests (9); the nine left are the three frame slots (retail has a third memory slot for the catalogue cursor). F.39 |
| `FUN_003f39a0` | 37 -> 37 landed | a struct local `{ date; reserved; index }` gives 14 (frame and count equal retail's); a steering wrapper, recorded in the Residual |
| `func_002e58a0` | 36 -> 36 | the draft has the current flow; a local `action` closes the count (545/545) but takes `$s1` (40); reloaded in the loop condition it takes `$a0` as retail but drops the two arm reloads (544, 36); retail's reloads need a second vreg for `camera` (the banned alias) |
| `FUN_00401de0`, `FUN_00401a00` | 181, 45 | the drafts show the current structure (the open-card list copied into a by-value slot inside the loop); the stack-slot order floor is unchanged |
| `FUN_00403970` | 21 -> 19 | `switch (type = func_00171250(packed))` (earlier this round) |

## Measured with the F.13-F.32 levers (edits before -> after)

| Function | Edits | Result |
|---|---|---|
| `func_002c0070` | 20 -> 0 | MATCH, F.32 (+ D.8) |
| `FUN_003d74f0` | 8 -> 0 | MATCH, F.19 (a later web of `node`) |
| `FUN_003d5510` | 23 -> 2 | F.15 accessor with real second users |
| `btlActionInitStateMoveTarget` | 32 -> 32 | `decl_order` (two more seeds, 300 steps) flat; `reachKind` merged into `mode` 40; `ra_sim`: retail spills `usesUnit` (`v42`, degree 114, pushed late) where ours spills `mode` (`v49`, degree 31) and `v138`; the push order puts low-degree nodes first, so `usesUnit` would have to stall earlier |
| `mdlEffectUpdateParticleTrail` (0032a890) | 21 -> 21 | not MATCH-eligible: VU `volatile` asm and `*(EffectVuVector *)` casts in the body; the first differences are E.5 `addu` orders |
| `func_0031aad0` | 4 -> 4 | narrowed-index spellings: `(u16)narrowed` 68, `(u16)map` 37, `u16 narrowed` 19, `(s16)map` 4 |
| `func_002f2b90` | 32 -> 32 | `ra_want`: v32 (the parameter copy) numbered above v36 and v38 below it: needs the parameter to be a later web; no honest reuse of `action` exists |
| `func_002e58a0` | 36 -> 36 | structure open (544 of 545 instructions, five non-register differences); the 1-edit form is the banned `cameraWork = camera` alias |
| `func_002eba50` | 10 -> 10 | `ra_want` blocked (2 opcode differences); defaults `first = dead[0]; second = dead[1]` before the formation call (to number `second` first): 80 edits, the dead branch stores change the structure |
| `func_002f14a0` | 14 -> 14 | `count` declared first, a second definition (`count = 0; ... = count`): flat; the index would have to be a later web with no earlier use |
| `func_002ecc60` | 3 -> 3 | unchanged (direction-block load order) |
| `func_002ba3a0` | 8 -> 8 | `decl_order` with every declaration movable: flat; `counter` (`v58`) would have to be numbered between the parameter and the first local |
| `FUN_00401a00`, `FUN_00401de0`, `FUN_003f33d0`, `FUN_003f39a0` | 45, 181, 64, 37 | `decl_order` (all declarations movable, 250-300 steps): flat |
| `FUN_0015C520` (Camp) | 7 -> 7 | `opt_common_subs off` 27; the u16 callee parameter closes it but `FUN_0013BE50` in the same unit needs the wide one |
| `func_001cf940` (Kosaka) | 11 -> 11 | `decl_order` flat |
| `func_00271230` (op_wait) | 26 -> 26 | a second definition of `primaryClock` before the third use (a second web, to stop the `-primaryClock` CSE): 35-46, the compiler adds instructions |

## Measured, not landed

- **`FUN_00173040` (`g_data.c`)**: two single-use element pointers (`&record->entryIds[i]`, `&record->entryValues[i]`) give 0 edits, ruled a steering temporary (project): the typed subscripts stay, 2 edits, the Residual records the pointer form.
- **`func_001a9500` (`k_fldFrame.c`)**: the task is read straight from the call result, `K_Field_Get->battleEffectTasks[work->values[0]]`, which is 0 edits for that expression (the call result is a physical `$v0` base, so the field sum is base-first, E.5 trace); a `field` local gives 1. The array shift loop is typed (`work->values[i - 1] = work->values[i]`, four arrays) and stays at 2 edits: the vreg base `work` makes the values/sounds/flags sum and the positions sum scaled-first where retail adds base-first. The flat `(u32 *)work + 4 + i` cursors are 0 edits and banned. 24 statement orders and per-array element pointers: 2 to 26.
- **`FUN_004064e0` (`fclShopMisc.c`)**: the retail `lh` of `reward->value.item.id` comes from an `s16` param on `FUN_003f1ba0`; `item.id` is `u16` and the call passes `(s16)`. Changing the param to `s16` costs `FUN_003f1ba0` its entry narrowing plus `FUN_003f25e0`/`FUN_003f2940` (3 functions, not the 25 an older note says) and does not close the function.
- **`func_002ba3a0` (`btlFormation.c`, 8 edits)**: `ra_want` says `v58` (the single-definition `counter`, a temporary numbered after the declared locals) must be coloured with the declared locals; every declaration order and type gives 8. Unchanged.
- **`H_Chrdsp_UpdateWork` (`h_dbprt.c`, 602 edits)**: not one register exchange. `rareduce` + `ra_sim`: the work pointer (`v32`, a parameter copy, lowest vreg) is pushed before the two hoisted `rwGlobals` slot temporaries (`v196`, `v202`) and takes `$s2`; retail needs it coloured first (`$s0`), so it would have to be a *later web* of the parameter. `ra_want` refuses (620 opcode shifts: the scheduler also moves the float stores). Unchanged.
- **`func_001779a0`, `func_0016ddd0`, `FUN_001729d0`**: unchanged floors (`gPcs[i + 2]`/`DatPc *` forms 19 to 25 edits against 21; the two `gGlobalWork` byte members need a second object at the member address).
- **`func_001f1c90` (`br_root.c`, 1 edit)**: retail `move $v0,$zero; ori $v0,$v0,1` for the `params[0] |= 1` the earlier stored zero feeds; a `setupFlags` local gives 4 to 5.
- **`FUN_003aea50` (`frTagTable.c`)**: the return is now `u32` (it was `u64`; `return 0`, no user, same 7 edits); the fifth decoded halfword inline in the call is 22.
- **`effAfterRunCommands` (`k_vpad.c`, 72 edits)**: the idiom is not a union accident. Retail reads the six-byte record's 32-bit duration three times (case 1 twice, case 0x202 once) with the same sequence each time: `addiu $3,$17,2; srl 1; andi 1` (bit 1 of the field address), halfword arm `lhu 2($17) -> sh 0($sp+0x4c)`, `lhu 4($17) -> sh 2(..)`, word arm `lwr 2($17); lwl 5($17); sw 0x4c($sp)`, then `lw 0x4c($sp)`. A pack(2) struct member (`#pragma pack(2)`, `{ u16 opcode; u32 duration; }`, 6 bytes) compiles to the `lwr/lwl` pair by itself (build/s40d lab); the runtime test and the halfword arm are hand-written in the original, so the spelling is a small unaligned-read helper with a `union { u32 value; u16 halves[2]; }` temp, which `plausibility_audit --unions2` now accepts as a packed word when its opening line carries `/* packed: <evidence> */` with two retail addresses (whole-width `lw 0x1ebbd8`, field-width `sh 0x1ebb50`). Not written: the helper body needs `(u32)&cursor[1] >> 1 & 1` (an address reduced: exempt) and the pack(2) overlay or `*(u32 *)(cursor + 1)` (a cast deref the gates flag); measured once: an inline `RuntimeRecordDuration(const u16 *)` with the packed union, the `(u32)&timed->duration >> 1 & 1` test and the existing `RuntimeDurationCommand` pack(2) member read is 52 edits (174 of 191 instructions): the compiler deletes the first read (a dead assignment in the `flags & 1` arm) that retail keeps, and addresses the halfword arm through a register (`addiu $a0,$sp,0x4c`) rather than the frame offset, so the idiom needs more than the helper.
- **`FUN_0029ea60` / `FUN_0029ec80` / `FUN_0029ec00`**, **`func_0017fd30` / `func_0017fe10`**, **`FUN_00141660`**, **`func_0010cdd0`**: the raw 0-edit spellings are flat cursors or `(u8 *)` sums (retail forms `table + 8` / `pcId * 0x30 - 0x60` as its own `addiu`/displacement); no typed form measured below the recorded counts.

## Floors round (column B of `floors63.txt`)

Landed (all three are plain typed source; each verified MATCH with `tools/verify.py` on the unit):

| function | edits | form |
|---|---|---|
| `func_0017ac60` (`g_data_2.c`) | 22 -> 0 | `DatGlobal* global = &gGlobalWork;` then `global->calendarWork.dates[i]` everywhere except the final erase (`gGlobalWork.calendarWork.dates[255].month`): a pointer to the OWNER object keeps 0x5a7 as the load displacement; a pointer to the dates folds it into the base |
| `func_00273e90`, `func_00272400` (`brp_seq.c`) | 10 -> 0, 6 -> 0 | `#pragma opt_loop_invariants on` with the plain `work->initialSkills[i]` / `work->initialBonus.bonusNaturalStats[i]` / `work->unlockedSkills[i]` subscripts and no element pointer. Retail's "work + i in a register, field at a displacement" is the hoisted base of the subscript, not a pointer or a cast (an element pointer folds the displacement first: 10 at every setting) |
| `FUN_003d6f80` (`fclCombineMisc.c`) | 4 -> 0 | `base->persona.id == (u32)personaId` and `(u32)personaId == 0`: the u16 pick id widened to the unsigned word, field first (the cast is the widening retail's second `andi` performs; ruled acceptable) |
| `func_001779a0` (`datPersona.c`) | 12 -> 2 | `gPcs[i + 2].savedEquipments[j]` direct subscripts (every named `&gPcs[2]` local colours a0/a1 the other way, 10 to 25); the 2 words left are the +2 rows folded into the displacements |

`FUN_003d5510` (`fclCombineMisc.c`) 2 -> 0 after the "copies into a second local" ruling: the one-variable `bit = j; ...; bit = 1u << bit` was refused (two roles), the form that passes is a separate named `u32 slotNumber = j;` (the slot number handed to `fclCombineSlotBit`, `bit` stays the mask) plus `#pragma opt_propagation off` in the function's push/pop block: without the pragma the copy is propagated into the accessor call and the narrowing lands after the persona id load (2 edits); a signed `slotNumber` is 17. The lever: a named copy that the optimizer would propagate away needs `opt_propagation off` to keep its position.

Sweeps to run on any "retail keeps base/offset in a register" residual (`build/s40_psweep.py FILE MARKER FUNC`, `build/s40_ft.py` for whole-file spellings; scratch, not tracked): `opt_loop_invariants on` alone, with `opt_lifetimes on`, with `opt_propagation off`, with `opt_pulloutconstants off`. It converted `brp_seq.c` (two rows) and took `func_0017fd30`/`func_0017fe10` from 13 to 8. Neutral (equal to the base edit count) on: `FUN_00173040`, `FUN_0029ea60`, `FUN_0029ec00`, `FUN_0029ec80`, `FUN_004044c0`, `FUN_003f3fc0`/`4350`/`45e0`, `func_00185980`, `func_002ba3a0`, `func_00271230`; worse on `FUN_00401a00` (54), `FUN_004064e0` (59), `func_002ecc60` (77).

Rows tried and left (the measured spellings are in each function's Residual):

| function | edits | what the retail evidence says |
|---|---|---|
| `FUN_00401a00` / `FUN_00401de0` | 45 / 181 | retail's `fclShopIsOpenCard` has the literal at sp+0x60 and the by-value list copy at sp+0x70; ours the reverse. Passing `cards` directly makes no copy (47 / 172). The compiler temporary is allocated before the declared local; no spelling that keeps the copy reverses that |
| `effAfterRunCommands` (`k_vpad.c`) | 72 | the 32-bit duration is a 4-byte copy from a halfword-aligned field with a runtime bit-1 test (two halfword copies, else `lwr`/`lwl` + `sw`). The pack(2) `RuntimeDurationCommand` read gives the `lwr`/`lwl` alone, `memcpy` a call, a pack(2) 4-byte struct copy two `lh`/`sh` with no test |
| `FUN_004044c0` | 7 | retail narrows the slot at entry and keeps `slot * 0x40` in `$s1` across two calls; an `s16` parameter gives 9 and a row local 9 |
| `FUN_003f3fc0`/`4350`/`45e0` | 3 | retail's `y + tilt` is a spilled compiler temporary (`sq`/`lq` at 0xb0), ours the declared local (`sw`/`lw`); x/y also take `$s5`/`$s6` the other way. The sliderY initialiser in the declaration is 8, no local 25 |
| `func_002ecc60` | 3 | retail loads `first.z` into `$f2` before `first.x`; z-then-x stores 7, locals 3 |
| `func_002f14a0` | 14 | the `$s0`/`$s1` pair; initialiser forms are 14 |
| `func_002ba3a0`, `func_00185980`, `FUN_003f33d0`, `func_00271230` | 8, 7, 9, 26 | unchanged (see above; a local struct of the three cursors in `FUN_003f33d0` is 30) |
| `func_0017fd30` / `func_0017fe10`, `H_Pad_Poll` | 13 -> 8, 11 | handed to an earlier batch after the pragma finding; `H_Pad_Poll` stores the two inverted button bytes in a stack halfword (`sb 0x4c/0x4d`, `lhu 0x4c`), a byte/halfword dual view |
| `FUN_00173040`, `FUN_0029ea60`/`ec00`/`ec80`, `h_campComuUpdateDrawTask` | 2, 10, 4, 10 / n/a | unchanged floors; the sweeps above are neutral |
| `func_002eba50` (`btlVoice.c`) | 4 -> 2 (spelling not landed) | arm 1: `pair[1] = dead[1]; second = pair[1];` puts retail's pair stores before the copy into `second`; arm 3 reads the copy `$s0` where retail reads `$s1` in every order of the three statements (copy propagation of `first = dead[1]` is not stopped by `opt_propagation off`). The `second = pair[1]` read-back is asymmetric, so the 4-edit symmetric form stays |
| `FUN_0036e2f0` (`mt_evtMain.c`) | 11 | five `entry` spellings (`+ i`, after/before `key`, direct subscripts, `!value`) 11, 18 or 24; retail's `poll + i * 12` with kind at +8 and value at +0xc is the sum before the `value == 0` branch, which an `entry` pointer renders as `addiu 8` |
| `func_002c0ac0` (`btlEffect.c`) | 2 | retail forms `(table + 0x1c) + id * 44` and `(table + 0x20) + id * 44` (two consecutive words); only the byte-offset form measures 0, the typed spellings fold the member offset into the load (15-28). No change |
| `bppMain0020edf0` (`bpp_main.c`) | 2 | the order of the `selectedId` and `action->unit->id` loads in the second arm; the 0-edit getter is a single-use steering helper. No change |

### Fresh-eyes swap (an earlier batch's column-A rows, measured again from the original-form question)

Landed: `FUN_00423790` (`y_lmap.c`) 8 -> 0, plain `work->sprite[i]` / `cellFront[i]` / `cellBack[i]` subscripts with no `handle` pointer under `#pragma opt_loop_invariants on` (the F.40 shape: retail shares `work + i * 4`, base first, across the front and back cell tests and forms `&cellBack[i]` for the store after the back test). `y_lmap.c` is 29/29. The handle-pointer form and the unpragma'd form share the index-first `i * 4` instead (8 to 11).

Not landed (what each shows, so the next attempt starts from it):

| function | edits | finding |
|---|---|---|
| `func_0010c5f0` (`h_sfdply.c`) | 1 | the queue loop runs once (`blez`), so retail's state-3 `beqz $s1,epilogue` is mwcc's own jump threading of the first test; the second test and `b top` are the do-while footer duplicated into the `continue` site. `for (;;)`/`while (1)` give 13 (no guard + hoisted `3`); `return` + `if (entry == NULL) break; continue;` and the `else if`/`else` forms stay 1 (`bnez top` where retail has `beqz exit; b top`) |
| `func_00239170` (`sfl_ground.c`) | 10 | retail's later stores use `work + index * 2` (base first) + 0x10000 + displacement, the first store `cellIndex + index * 2`; ours shares `index * 2` first. All-plain `work->cellIndex[index + k]` is 30; `opt_loop_invariants` is 48 |
| `func_001cf940` (`k_unit.c`) | 10 | retail reloads `unit->genusBase` in each iteration of the final level-sum loop and keeps only `count`; ours keeps `genusBase` in a register from the count read. `while`, `count` in the loop head, a `(u16)` cast and reusing `members` are 9 to 15 |
| `FUN_003aea50` (`frTagTable.c`) | 7 | retail's fifth halfword takes `low` in `$t0` and `high` in `$t1`, ours the reverse; every declaration permutation of the three fifth temporaries is 7, reusing `low`/`high`/`rawHigh` 7, the high byte first 11, the expression inline in the call 22 |
| `FUN_001729d0` (`g_data.c`) | 4 | retail's `lui 0x83; addiu 0x6458; lbu 0x24`: the record address is a value, not a member offset; nothing typed in the same object reproduces it (an earlier batch's record pointer / inline accessor) |
| `FUN_003bb620` (`mt_sceneFunc.c`) | 14 | the `lw/lw/sw/sw` copy loop needs a pointer-reached source; `RwMatrixCopy(&dst, &src)` folds to `lq`/`sq`; the 0-edit `RwMatrix *p = &matrix; copy = *p` stays a one-use alias (refused) |
| `func_002ba0f0` (`btlFormation.c`) | 11 | retail forms `mdl + 0x3b8` (`&attachedWpns[0].wpnMdl`) before adding `idx * 12`; direct subscript is 15 and no `opt_*` knob changes it (`opt_dead_code off` shows 4 edit instructions but adds an `andi 0xff` on the type and still differs in 11 words) |
| `FUN_00403970` (`fclShopMisc.c`) | 19 | retail keeps `(u16)packed` in `$s3` across the call and narrows it again for the second call; `(u16)` casts at both calls or one give 19 to 20 |
| `FUN_00389b50` (`mt_evtMisc.c`) | 25 | register numbering only; not re-run |
| `mdlEffectUpdateShakeFrame`, `FUN_0029ec80`, `FUN_00405f70`, `fclCombineList003dd260` | n/a | not re-measured beyond an earlier batch's notes (the first needs the byte-offset spelling, the second is the `FUN_0029ea60` family, the last two have the documented base-load / 32-edit floors) |

## Levers (matching-levers F.30, F.31)

See the two new entries in `docs/matching-levers.md`.

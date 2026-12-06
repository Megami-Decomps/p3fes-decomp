# Recovery inventory 27

Levers are in `docs/matching-levers.md` F.32 to F.37.

## Recovered (verify.py `MATCH`)

| Function | File | Was | Fix |
|---|---|---|---|
| `FUN_0041eb50` | `mc.c` | 5 edits | `if (work->fadeAlpha)` (F.35) |
| `FUN_0041eca0` | `mc.c` | 2 edits | one `NmNode* edge` assigned head then tail, compared as `cursor == edge` (F.35) |
| `H_Chrdsp_UpdateWork` | `h_dbprt.c` | 157 edits | middle layer in an `if` that falls through to the top-layer test, `shiftY` (F.33), `alphaIndex > 5`, vertex/quad declaration order, scoped `opt_lifetimes on` + `opt_pulloutconstants off` (F.32); guard removed, file 28/28 |
| `FUN_0038cc10` | `mt_evtMisc.c` | 214 edits | `npc` arm pointer and `pitch`/`yaw` locals ahead of the matrix helper (F.36) |

## Improved, still `NONMATCHING`

| Function | File | Was | Now | Residual |
|---|---|---|---|---|
| `FUN_0041f370` | `mc.c` | 57 | 1 | retail's `lb` of `ids[selected]` (s8 argument; the shared prototype cannot be s8); MATCH later with `(s8)ids[i]` under the ruling |
| `FUN_00420a20` | `mc.c` | 36 | 6 | four `lb` of the same kind, one `i = 0` placement; MATCH later with `(s8)ids[i]` under the ruling |

`FUN_0040d5e0` now takes `(x, y, depth, ...)` (F.34).

## Floors re-checked

A scoped-pragma sweep (13 single knobs, about 70 pairs) on `campD8SetSprite`, `FUN_00422ce0`, `FUN_00423790`, `FUN_00421770`, `func_0010c5f0`, `func_001f1c90`, `FUN_003aea50`, `func_00185980`, `func_0017fd30`, `func_0017fe10`, `func_0010cdd0`, `FUN_00389b50`, `FUN_003bb620` and `FUN_0036e2f0` moved none of them.
- `FUN_00423790`: 24 spellings of the back-cell test and address (`work->cellBack[i]`, `*(work->cellBack + i)`, `work->cellFront[i + 6]`, `&`/pointer-arithmetic handles, with and without the call argument read through the handle) give 14 to 37; the 8-edit form stays. Retail forms `&cellBack[i]` fresh in the branch after testing through the shared `work + i*4` temporary; every typed spelling either shares the temporary or tests index-first.
- `FUN_00421770`: MATCH under the value-converting-cast ruling (see "Narrowing sweep" below); before it the two `(u16)` casts at the `RwCalloc` and `memcpy` uses were refused (7 -> 3) and the last edit was the `daddu $a0` placement before the `gYScrCmdState` loads.
- `campD8SetSprite`: the alpha-loss product evaluates the factor before the `u8` conversion (8 spellings of the expression, all 8; two statements 13); the raster read forms `blob + 0x104` first (pointer local, table local, `*(base + i)`, `u32` index: all fold).
- `FUN_00422ce0`: `ra_want --search` still names one pair (`v33` above `v110`, `v95` below it); merging `targetY` into `limit`, a separate `cellY` local for the state-3 loop and a 300-step declaration climb leave 15.

## Narrowing sweep (value-converting casts)

The ruling (AGENTS.md, CONTRIBUTING.md): a value-converting integer cast is not a steering cast when retail performs that conversion at that site. All 62 first-party `NONMATCHING` rows of the report were read against it (their diffs for `lb`/`lbu`/`lh`/`lhu`/`andi`/`dsll32`+`dsra32` words, their Residual notes and the batch notes for a refused `(u8)`/`(s8)`/`(u16)`/`(s16)` cast).

| Function | Before | After | Cast and the retail word at the site |
|---|---:|---:|---|
| `FUN_00421770` (`y_lmap.c`) | 7 | 0 MATCH | `(u16)work->scriptRequest->fileSize` for the `RwCalloc` size and the `memcpy` length: retail `lhu $a1,0x118($v0)` at 0x00421834 and `lhu $a2,0x118($v0)` at 0x00421864, while the stored `scriptSize` is a word (`lw`). `YScrCmdState.param` is `s8` (retail reads the six script parameters with `lb`, 0x00421aa0..0x00421ab4), which is a field type, not a cast; it closed the last edit. |

Cast tried and not landed (measured on the same tip):

- `FUN_003d6f80` (4): `(u32)personaId` of the `u16` local in the duplicate-id compare and the zero test, with the compare operands swapped, reaches 0 and reproduces retail's second `andi $v1,$s0,0xFFFF`; but the value of a `u16` is already its zero extension, so the cast converts nothing and the genuine narrowings (`u32`/`s32` local with `(u16)` at the compare and the zero test, 6-7) do not reach it. Left `NONMATCHING` for a ruling on the widening form.
- `FUN_00403970` (19): `(u16)packed` at `func_00171250`, at `func_00170760`, and at the `fclShopOwnsEnoughItems` call: 19, 20, 20, 62 (the structure around the item-count case differs, not only the narrowing).
- `FUN_004044c0` (7): `(s16)slot` at the table index and at the first call: 9.
- `fclCombineList003dd260` (32): `s32 alpha` with `(s16)`/`(u16)` at the zero test: 83-85.
- `campD8SetSprite` (8): retail narrows the alpha in place before the loss factor; `(u8)alpha` is an identity cast on a `u8` local and measured the same 8.
- Retail performs no narrowing at all in `K_FldShadow_CreateRenderTexTask` (bare `sh $s5,0xA($s3)`; ours adds `andi 0xFF`), so the ruling does not reach it.
- No narrowing is involved in the remaining rows: the diffs are register colouring, load order, `$gp` addressing or the stack frame.

## Prototype conflicts (one prototype per function)

- **By-value `RwV3d` callers of `FldEvent_HasLineOfSight`, `func_001afa20`, `func_001b0020` (Yajima, 60 call sites).** The definitions take `const RwV3d*` (a by-value definition copies the struct into the callee frame: `func_001b0020` 40 -> 48 instructions); `y_misc_callees.h` declares them by value under their real names (a pending floor, one `proto_conflicts` site each). Measured with the pointer prototypes and the callers converted: the 39 sites whose argument is an lvalue take `&lvalue` with no change in any of the 349 functions of y_misc.c and y_stparts.c (edit instructions 0); the 21 sites that pass the `RwV3d` returned by `K_FldFrame_CtlGetPos` need a named local for the pointer form (`FUN_0044d600` with `heroPos` at its 4 sites: 130 edit instructions). One translation unit cannot carry both declarations under one name, so nothing is converted until the ruling.
- **`MT_Scene_CreateResModelChar/Npc`, `K_FldShadow_CreateRenderTexTask`:** the shadow parameter is `u16` in all three (retail stores it with a bare `sh`, its callers pass it unmasked); `K_FldShadow_CreateRenderTexTask` is MATCH with it.
- **Model handles in mdlEffect.c:** `mdlEffectResolveRelPtrA/B` return pointers, the model routines (`FUN_0034bd60/bdf0/bef0/bf10/bfc0/c250/c9b0`) and the effect-kind constructors, clones and frees take and return `Model*` (`MdlEffectRandomBlock.model`, `MdlEffectCloneBlock.handle`, `MdlEffectCloneSource.params`), the texture and resource handles the resolvers reach are `const void*` (`GeometryBlockSetTextureFromHandle`, `mdlEffectUploadGeometryTexture`, `FUN_0034bbc0`, the eight `texture` creators) and the `long found` of the animation tests is `u32` (the prototype's `u32` return would otherwise zero-extend). `mdlDestroy`, `mdlAnim003185b0`, `func_00318fc0`, `mdlAnimSet`, `mdlSearch`, `mdlCreateFromRmdMemory`, `mdlCreateAndResolvePath` and `mdlAnimSetSpeed` unify there and `mdlEffectCallees.h` loses its four second spellings. The effect-kind tables are `int (*)(...)` pointers, so they take pointers without a cast.
- **`mdlSetColor`/`mdlGetColor` in mt_evtMenu.c:** the picker walks the resource list of the selected type; the word at 0x104 is the type-10 resource's model or an effect object (`EvtMenuResource.handle`, tagged by the resource type) and the colour it edits is an RGBA for the model and a packed word for the effect object (`EvtMenuColor`, tagged by `EvtEventWork.listResType`).
- **`mdlAnimSet` in fclMisc.c:** retail passes the three words unnarrowed to the `u16/s16` parameters (documented floor).


## Floors round (column A of <worktree>)

Matched (3): `func_001f1c90` (br_root.c), `func_0016ddd0` and `FUN_0017b660` (g_data.c / g_data_2.c).

* `func_001f1c90` 4 -> 0 (propagation off + common_subs off kept): retail builds the bonus word of the setup packet in a scratch
  register (`daddu $v0,$zero,$zero; ori $v0,$v0,1; sw`) after storing the zero word first; the block-scope local
  `u32 bonusFlags = 0; bonusFlags |= 1; params[0] = bonusFlags;` reproduces it (a function-top local lives in $s0; `params[0] |= 1` reloads the
  zero from the stack).
* `func_0016ddd0` 5 -> 0 and `FUN_0017b660` 11 -> 0: the "gGlobalWork region" floors of the an earlier batch note were pointer-FORMING
  spellings. mwcc folds the member address into one `lui`/`addiu` constant when the source READS an element of an array member
  (`gGlobalWork.flags[i]`, `counters[i]` through a local array pointer used at each use) and keeps the index-first shape for a formed
  `member + i` pointer. No cast, no second object. `FUN_001729d0` (`lui/addiu 0x836458; lbu 0x24`) still differs by 4 (direct element,
  record pointer local and inline accessor measured).

Measured, no gain (kept as they were): `bppMain0020edf0` (assignment in either operand order, xor test: 2),
`btlActionInitStateMoveTarget` (a `BtlAction*` for targetedActions[0], declaration/statement order swaps: 2 or 17), `func_0010c5f0`
(state-3 tail: 1), `FUN_00447f90` (needs the unread `row`: stays refused), `FUN_0040d640` (the extra 0x40 frame slot is a dead local),
`FUN_00423790` (back-handle forms: 8), `func_00239170` (pragmas, nextVertex forms: 10), `func_001cf940` (pragmas: 10),
`FUN_003aea50` (inline decoder helper: 14), `FUN_003f45e0` (sliderY type/inline: 3 or 16), `mdlEffectUpdateShakeFrame`,
`campD8SetSprite`.

`func_0010cdd0`: with a block-scope retail view `u8* H_Cdvd_CacheFindFile(const char*, s32*)` and `s32 size` the function goes 29 -> 5
edits (retail's size is signed); the last 5 are the loop-top slot address (retail scales the index before the base: only the raw
`(u8*)slotBase + slotIndex * sizeof` spelling reaches it). Not landed (a view is only valid on a MATCH caller).

Floors round, second batch (column A):

* `func_002eba50` 10 -> 4 (still NONMATCHING; landed): building the pair from the named units in the first arm
  (`first = dead[0]; second = dead[1]; pair[0] = first; pair[1] = second;`) moves the formation and the second unit to retail's `$s5`/`$s6`
  (the old `pair[1] = dead[1]; second = dead[1];` raised `second`'s priority above the formation's). Left: retail stores the pair before the copy
  in that arm and reads `first` ($s1) in the last arm where this compile reads the value register ($s0).
* Measured, no gain: `func_002f2b90` (32 register-renumber edits; `action`/parent packet colours), `FUN_0029ec80` and `func_002ba0f0`
  (retail forms `table + member offset` before adding the scaled index: the typed element read folds the offset into the load, a local array
  pointer gives the base-first form but with the 0x3b4 array offset and one extra instruction, 7 edits; only the banned integer address
  sum reaches 0), `FUN_00405f70` (every form that moves the base load also changes FUN_003760's bytes), `FUN_003bb620` (the lw/lw/sw/sw
  copy loop needs a pointer-reached source; the 0-edit spelling is a one-use pointer alias), `func_001cf940`.

Floors round, third batch (column B rows taken over, then the leftovers handed back):

* `func_0017fd30`, `func_0017fe10` (datCalendar.c) 13 -> 0, MATCH: the default-item rows are read straight off
  `gPcDefaultItemSlots[pcId - 2][index].id/.value` (no `defaults` row local) with `opt_loop_invariants on` + `opt_propagation off`; the hoisted row
  base is `table + pcId * 0x30` and the `- 2` bias folds into the load displacement (`lh -0x60`). The two pragmas separately give 8 and 3.
  `func_0017ac60` and `func_00273e90` had been matched by an earlier batch in parallel with the same bodies (merged, p3fes-complete's comments kept).
* `H_Pad_Poll` (h_pad.c) 11 -> 0, MATCH: retail builds the two inverted button bytes in a 2-byte stack object (`sb 0x4d`/`sb 0x4c`, `lhu 0x4c`);
  that is the project's packed exemption, a one-halfword union of `u16 word` and `u8 bytes[2]` named `HPadButtonPair`
  (`/* packed: sb .bytes[1] at 0x1034d4 and .bytes[0] at 0x1034e4; lhu .word at 0x1034e8 */`), a block-scope local written through the bytes and read
  through the word. `memcpy(&pressed, bytes, 2)` had kept the stack layout but called the library (26 edits).
* `FUN_00403970`: `enough = 0; if (owned >= count) enough = 1;` in the type-4 arm 19 -> 16 edits (the instruction count matches, 308/308) but
  `enough` then gets a saved register where retail keeps it in $v0; a u16 `id` local for retail's `andi $s3,$s5,0xFFFF` copy changes nothing.
  Not landed.
* `fclCombineList003dd260`: pure colouring (retail `selected` $s0 / `yOffset` $s4 / list base $s4, ours the other way round); `yOffset` is read once
  and `selected` is live across the whole switch, so the pairing of long-lived and short-lived locals decides it (the `func_002eba50` lesson: more
  or earlier references to the variable that should get the lower register, built from named units, moved two variables there).
* `FUN_00405f70`: still the base-before-index order of `gFclShopSlots[data->slot]` after the spilled slot temp (4 edits).
* RenderWare names: `RwMatrixRotateOneMinusCosineSine` (004c2fc0) and `RwV3dTransformPoints` (004c6c20) registered with tools/rename.py (10 files,
  rows unchanged); one declaration each in include/rwEngineCalls.h in the SDK parameter order (retail: matrix $a0, axis $a1, oneMinusCosine $f12,
  sine $f13; the register classes count separately on this ABI, so the call sites only reorder their arguments); the local declarations in
  h_cutin.c, datCalendar.c, k_spipe.c, k_vpad.c and k_fldFrame.c are gone. The vendor definition `FUN_004c2fc0` in src/rw/rwplcore.c got the
  typed signature (RwMatrix*, RwV3d*) with its Ghidra body kept behind locals.
* `FUN_00405f70`, new angle checked: retail inlines FUN_00403130 and FUN_00403760 there; the existing `(long)slot` argument is what makes the
  inline arguments spill as `sq`/`lq`; without it (`slot` or `(s32)slot`) the function goes 4 -> 30/29 edits. The remaining 4 edits are the
  base-before-index order of the inlined `gFclShopSlots[slot]` read, unchanged.

Fresh-eyes swap (an earlier batch's measured-floor rows; nothing landed, spellings measured and not adopted):

* `func_002ba3a0` (8): pure `$s3`/`$s5` colouring of the packet counter and the entry index (retail: counter `$s3`, index `$s5`); the counter is
  read at one place in the loop and the index at three, so the allocator ranks the index first. No spelling that keeps the loop moved it.
* `FUN_004064e0` (2): retail sets `$a0` (`&item`) before `lh $a1` for `FUN_003f1ba0`. A block-scope retail view with an `s16` parameter changes
  nothing (2): the field is `u16`. Retyping `FclShopSlotItem.id` to `s16` regresses only `FUN_00403f20` and `FUN_00404120` (retail `lhu` at
  0x8) in the current tree, not 25 functions, but does not reach 0 either without the `s16` parameter view on every caller.
* `FUN_00173040` (2): `itemIndex[record->entryIds]` and the mixed forms measure 2 (the commutation is normalised); only the byte-offset spelling
  is 0.
* `func_002ecc60` (3): a `btlVoiceDirection(out, x, z, origin)` inline for the three direction blocks (either parameter order) is still 3 edits.
* `func_00185980` (7): every `opt_*` knob on/off, direct `position.x` reads, `289.0f + x` operand order and inlining `xFirst` leave 7 (the inline
  of `xFirst` is 31).
* `FUN_003d5510` (2): the bit's narrowing precedes the `lhu` of the persona id in retail and the `sllv` follows it; every spelling with a
  named slot/bit word measured earlier is 2; no other real value found.
* `FUN_00401a00`/`FUN_00401de0`: the literal-before-copy stack order stays (the by-value list helper is what makes the second 16-byte object).

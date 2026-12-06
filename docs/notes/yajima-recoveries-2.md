# Yajima recoveries 2

Batch file: the batch list (92 first-party functions, biggest first), This page records what the
batch recovered, the levers that closed each function, and the residuals measured on the ones that stayed open. an earlier batch's inventory
(`yajima-recoveries-1.md`) still holds the earlier batches and dead ends.

## Recoveries (batch 7)

| Address | Source | Bytes | Reconstruction |
|---|---|---|---|
| `00369A20` | `mt_evtMain.c` | 9,200 | Edit-page opener. The 8-edit residual was three call-shape facts. (1) `FUN_0039f710` is `evtMessageWindowRecordCount(window)`, one parameter; the draft passed the loop index as a fake second argument, which kept `index` live from entry (an uninitialised path) and pushed the first `node` load from `$a1` to `$a3`. It is now declared once in `mt_evtMessage.h` (`s32`: `mt_evtLoadSave.c` compares it signed). (2) `FUN_00385bd0`'s second parameter is `u32` (a Ghidra `u64` made the caller `lwu`; retail `lw`). (3) `FUN_00386430` is called old-style: the payload's `u16` and `s16` fields are loaded as promoted ints in argument order, which a prototyped `(u16, u32)` call reorders (a `u16` parameter plus `u16` argument hoists the other conversion first). |
| `003628F0` | `mt_evtMain.c` | 1,584 | Event debug camera. Stack slots follow declaration order: the 16-byte vectors sit in reverse declaration order above the two matrices, so `forward` is declared first and `positionOut`/`rotationOut` last (21 -> 0 edits). Both scoped pragmas (`opt_propagation off`, `opt_pulloutconstants off`) turned out to be unnecessary. |
| `00363030` | `mt_evtMain.c` | 2,224 | One-shot node player. Block-scoped locals per case (the counter jump's `index`/`value` colouring, and the 12-byte `thresholds[3]` array sharing a 16-byte block with the s16 `outLinkId`, which gives frame `0x60`; the loop's bound of 4 reads one word past the stored three, as retail does). Distinct `eventText`/`linkText` locals (the first is a single-definition temporary in retail). ADX_BGM modes 4 and 5 are empty `break` arms: jump table entries 4/5 point at the epilogue and only out-of-range modes reach the assert; that call-free arm decides the dispatch temporaries (`$v1`/`$a0` instead of `$v0`/`$v1`). Case 41 ends with `break`. Canonical `mtMiscPlayCue(s16)` / `mtMiscStopSoundChannel(s16, int)` signatures (an `int` parameter converts the `s16` payload field, which hoists its load), old-style `FUN_003952d0` call shape. |
| `00298610` | `btlAction.c` | 2,784 | `btlFormationFormatName` takes a `u16` (retail callers pass the command id that the earlier `u16` argument already masked in place, so the call reuses `$s3`): the one-edit residual. The definition loses its `(u16)` cast, the `{ u16 formationSkill = specific; ... }` temporary at the other call site is gone. |
| `00253A40` | `sfl_card.c` | 4,432 | Card game controller. `bpTexBuildPosition` takes the node count as `u32` (the work field's type); with `s32` the call converted the argument and hoisted its load ahead of the panel pointer at all three sites (21 -> 3 edits). The last three were branch polarities: the shuffle wait loop breaks on either flag (`flags & 0x40 \|\| flags & 0x20`) and the rotate step runs when `gcPose00250e70(...) == 0`. |
| `00368F20` | `mt_evtMain.c` | 1,024 | Resource-selection commit of the edit pages (assembly-only before). Typed from the m2c draft with the shared `evtMenuSelectedChild` walk, `MT_Scene_GetResManager` called without the stray argument, the nth resource of the page type (`listTop + cursorRow` counted across the type list), `EvtPositionPageSelection` for field kind 0x17, and per-node-kind payload writes. The edited-value mirrors read the just-stored child field back (`menu->fields.i[n] = child->...half04`), which is what gives retail's store-then-sign-extend order (the store forwards the register and `lh` semantics add the `dsll32/dsra32`). `EvtPayloadKindD3p` bytes at 0x04 became `slot[2]`, plus `half06`; `EvtPayloadKindFieldeff` gained `half02`. |
| `00365F80` | `mt_evtMain.c` | 656 | Message choice dispatch. `FUN_0039f750` takes `u32` (an `s32` parameter hoisted the unsigned id's load ahead of the window pointer; declared once in `mt_evtMessage.h`, stale local declarations removed). The whole result block moves inside the window test; the call result is a local tested twice (retail's second `beqz`); the chosen option is stored into `messageChoice` and read back (halfword forwarding, like `00368F20`). `opt_common_subs on` is no longer needed. |
| `00366660` | `mt_evtMain.c` | 784 | Slot motion playback, restructured after its P4 twin `evtStepLayerByChoice`: the animation loop sits inside the model test (no early `return`), the restart flag is two locals that hold the same value (`resetTime`, `loop`: one is a temporary, the other is spilled), the second request's mode ends in `else continue` (its locals always have a value, so they are not spilled), its loop flag, frame count and speed percent are read into locals before the call (frame count `s32`), `&node->motionChild[index]` is formed as a value, and a declaration-order search (500 orders) fixes which of animation/loop/blend gets `$fp` and which spill. `opt_lifetimes on` dropped. |

Prerequisite prototype fixes (separate commits, each verified across the include closure of the header it touches):

- `FUN_00385bd0(menu, u32 parentWindow)` (mt_evtMenu.c/.h);
- `btlFormationFormatName(u16, char*)` (btlEffect.c, btlFormation.h; 30-unit closure);
- `FUN_003952d0(u32 handle, int id, s16 slot)` and `FUN_003952b0(s32 handle, s32 id)` in `Event/mt_misc.h` (an earlier batch reached the same `s32 id`); `comuTimerSequence.c` and `y_misc_callees.h` lost their stale declarations;
- `evtMessageWindowRecordCount` and `FUN_0039f750(window, u32)` in `Event/mt_evtMessage.h`.

## Levers worth reusing

- **A fake argument keeps a variable live.** A callee declared with an extra parameter (`FUN_0039f710(window, index)`) makes the caller read
  `index` on every path, including the uninitialised one, so that vreg is live from entry and pushes the temporaries around it into other registers
  (`$a1` -> `$a3`). Check a call's arity against the callee's definition and other callers before touching declaration order.
- **A hoisted load is a conversion.** An argument whose type differs from the callee's parameter (`u16` field to `u16` parameter after a
  `u16` -> `s32`, `u32` argument to `s32` parameter, `s16` field to a `u32` parameter) is loaded ahead of the plain moves. Retail's order tells
  the parameter type: loads in argument order with the pointer first mean no conversion (`bpTexBuildPosition`'s `u32 count`, `FUN_0039f750`'s `u32`,
  `FUN_003b9260`'s locals). An old-style call gives the promoted order when the definition cannot change.
- **Struct copies through a stored field.** `a = (store b = c)` and `a = b` after `b = c` forward the register: the store comes first, then the
  `dsll32/dsra32` for an `s16` field (`00368F20`, `00365F80`). A sign extension before the store means a local of the narrow type instead.
- **Stack layout follows declaration order** for same-size aggregates (reverse: the first declared sits highest); `RwV3d` locals take 16-byte slots,
  and a block-scoped array shares its 16-byte block with a halfword declared later (`00363030`). Declaration-order sampling with random shuffles
  can miss the one adjacent swap; reason from the slot map first.
- **A jump table's empty arms are real arms.** Entries pointing at the epilogue (retail table data) mean an explicit empty `case`, and that call-free
  arm changes the dispatch temporaries' colours.
- **`return` versus a block.** A trailing `return` in an early-exit becomes a jump past a local `b`; retail's direct `beqz` to the epilogue means the
  rest of the function sits inside the `if` (`00366660`, `00365F80`).
- **Where a P4 twin exists, copy its local variables too** (two locals with the same value, ternary arguments inline vs staged in locals): the twin's
  spelling decided `00366660` after the allocation was otherwise right.
- **`regalloc_order.py` on a whole unit takes about 1.5-3 minutes** and prints every function's snapshot; the function you want is not selected by
  name (find it by its constants). Useful for the model of F.10, not for quick checks.

## Measured residuals

- `003AEE20` (`frTagTable.c`, 1 edit): the retail copy of the compare constant (`move $s1,$v1`) needs `opt_common_subs` on, the retail cursor reloads
  need it off. Removing the pragma gives 7 edits (the second cursor read reuses `$a2`/`$a1` through the join); inline-helper spellings of the
  second read do not reload either.
- `0020EDF0` (`bpp_main.c`, 2 edits): a nested `if (flags & 1) { actionId = ...; if (actionId != ...) }` form gets the load order right but changes the
  skip target (retail's equal case falls into the third `else if`), so the flat chain stays; `actionId` as `s32`/`s16`/`u16`/cast and `flags`
  without the assignment all measure the same or worse. The retail compare evaluates `work->selectedId` first, the chain second.
- `00296890` (`btlActionUpdateStateEscape`, 20 edits): naming the first move packet of the last loop `packet` (or `voicePacket`) instead of
  `movePacket` brings it to 14 (the packet colours match); the remaining swap (`allDown` vs the scan cursor, `$s0`/`$s2`) did not move with 5,040
  orderings of the initial assignments, 800 declaration orders, variable identity of the cursors, or the type of `allDown`. Not landed (the rename is arbitrary).
- `001E58D0` (`k_vpad.c`, 24 edits): the marker-position copies are three `lwc1` then three `swc1`: that is the struct copy through unknown
  alignment (`*d = *s` through pointers), whereas copies between two plain `RwV3d` locals use `ld/sd` + `lwc1/swc1`; no plausible spelling found.
- `0036E2F0` (`mt_evtMain.c`): retail keeps `work` in `$s4` and `poll = &work->poll` in `$s0`; with a `poll` pointer the explicit
  `if (node != NULL)` around `evtNodeSetResource` duplicates the helper's own test (remove it), which brings the instruction count to 230/230 but
  the `&poll->node[i]` address is still CSE'd into a saved register in case 1 (110 edits).
- `003AEA50` (`frTagTable.c`, 7 edits): temporaries of the fifth decoded halfword (`$t0`/`$t1`, one mask); decl orders, `u32`/`s32`/`u16` types for
  the temporaries, and operand swaps do not move it.
- `001EE2E0` (`eff_afpack.c`, 16 edits) is a byte-cursor parse (`p += 0x38`), which the rules would need rewritten typed before any MATCH claim.
- `00369320`, `003674B0` (mt_evtMain commit handlers): m2c drafts exist (212 lines each); the page-to-node-kind mapping of the payload writes is implicit
  in the page id, so each needs per-page payload members first.
- `K_FldEvent_UpdateFldEventTask` still 945 edits: the first hunk is `fldEventTask`/`work` colouring (`$s2`/`$s3`) and the frame (0x340 vs 0x360).

## Gates (tip `8e6171ffd`, merged with `p3fes-complete` `56fc35a0c`)

9,910 MATCH overall (+4 against `merged389.json`: `00253A40`, `00365F80`, `00366660`, `00368F20`; no MATCH lost), first-party 7,721 (93.8%) with
505 NONMATCHING and the CRI SIZE_MISMATCH. Plausibility/callcast/unions 0, names clean, reloc 0, literals (2,514 functions, 3,025 distinct
literals, 0 mismatches), defuse 0, protos lint 417 calls (gate exit 0), both checksums OK, 247 C objects linked, 26 demotions (none new).

Byte tally (an earlier batch): MATCH bytes gained this batch 22,688 B (9,200 + 1,584 + 2,224 + 2,784 + 4,432 + 1,024 + 656 + 784).

## Recoveries (batch 8, `sfl_card.c`)

| Address | Function | Bytes | Reconstruction |
|---|---|---|---|
| `00255570` | `bpTexQueueNodeRange` | 672 | Retail inlines the earlier-defined `bpTexFindNodeByIndex` (00255440, the 0x47a assert and index scan sit in the caller) and its count loop; `inline` on the two definitions in this unit reproduces that without touching callers above them (`FUN_00253A40` precedes the definitions and still calls them). `SflCardAction` is `{type, duration, SflCardNodeList list}` (`nodes[6]` + `count` at +0x18), which is why retail keeps `action + 8` in a register and addresses the count at `0x18(list)`. `&selected[start]` is a hoisted local, the last two loops have their own counters (`$a2`/`$a3`), and only `opt_pulloutconstants off` is needed (it keeps the `gSflCard` reload and the 0x1265C head offset inside each node loop; 66 edits without). |
| `00255810` | `bpTexRemoveNodeAt` | 784 | Same two inlines (count validation, then one `bpTexFindNodeByIndex(k)` per node), `index < (s32)work->rootCount` as the only range assert, the type-2 action keeps the node in `list.nodes[0]`, and `opt_loop_invariants on` alone shares the `work + i * 4` partial sum between the two accesses of the root-list shift (it had looked like `opt_common_subs off` for two sessions: `pragma_search.py` found the real one in 30 s). The name was `bpTexRemoveNodeAt_y2`; `bp_tex.h` already declared `bpTexRemoveNodeAt`, which is now the definition's name. |

Open drafts in the same unit (typed, NONMATCHING):

- `bpTexShuffleNodes` (`00255B20`, 195 -> 26 edits): `shuffleDelay`/`shuffleDuration` (0x12888/0x1288c) rather than `shuffleOrder[0/1]`, the shared quotient, the swap bound read once, the earlier inlines for the count and the node lookup; `opt_loop_invariants on` + `opt_lifetimes on`. Residual: register colouring of the node-count counter/node pair and the swap pair's `$a2`/`$s4`.
- `bpTexUpdateNode` (`002564C0`, 2,656 B, assembly-only -> 20 edits of 662): typed from the m2c draft. The signed timer fields (`frameCounter`, `animTimer`, `animDuration`, `fadeTimer`, `fadeAlpha`: `cvt.s.w`/`div`), `spreadOffset` as an `RwV3d` (the loop body is a struct copy), `effectHandle` a pointer (the local `FUN_0034fcd0` extern is gone), one counter variable per loop role (`i`/`j`/`k`/`n`: retail allocates `$a0`/`$s2`/`$s3`/`$s4` by role), the stack order from the slot map, and `opt_loop_invariants on` bring it to 6 instructions: after `RwV3dNormalize(&toCamera, &toCamera)` retail copies the vector onto itself member by member (`lwc1/swc1` at `0xE0..0xE8`) and takes the sums from the copied registers.

Prerequisites (separate commits): `bpRoot001fe270`/`bpRoot001fe2e0` take `u32 unitId` (were `void*`; btlAction's casts dropped; btlAction.c 92 and bp_root.c 82 status-identical); `sfl_card.h` closure (5 units) unchanged by the `SflCardNodeList`/signed-field/`effectHandle` changes.

Levers added:

- **Earlier-defined same-unit callees can be inlined in retail.** When a draft is 100+ edits and contains a block that looks like another function of the unit written out in place (asserts and all), mark that function's definition `inline` (the out-of-line body stays, callers above it are unchanged) and call it. A unit-wide `-inline auto` (as `nmCmdList.c` has) cost a MATCH here (`sflCardExpandRootNode` would inline `sflCardDestroyNode`), the keyword does not.
- **Embedded structs hide in repeated `base + k` addressing.** `action->nodes[action->nodeCount]` against `list->nodes[list->count]` differ only by which register holds `action + 8`; if a count sits right after an array and the loop addresses both relative to the array, the pair is a struct.
- **`pragma_search.py` first.** Both `opt_common_subs off` and `opt_pulloutconstants off` had been carried around as measured stand-ins; the pair/triple search over the whole batch (about 20 minutes) found `opt_loop_invariants on` (`00255810`), and cut `FUN_0029A750` 155 -> 71, `FUN_003C5D40` 38 -> 20, `FUN_0036E2F0` 99 -> 87 and `FldFrame_SphereSweepWorld` 80 -> 71 (not applied: the residuals are register colouring, not a closure).
- **A block-scope redeclaration with a different return type compiles** (`extern u32 datGetHp(s16);` inside `func_001D9310`): that is how the three `k_battle` HP-ratio functions can read the unmasked `u32`, but it contradicts the header (`u16`, and retyping it breaks 8 other MATCHes in `g_data.c`, `h_permixefc.c`, `_h_camp_status.c`, ...), so those drafts stay assembly-only.

Further residuals measured this batch:

- `func_001B02C0` (`k_fldFrame.c`): `gPads[(u32)padIndex].lstickX` (a cast on one of three index uses) is EXACT; the cast is steering, so it stays at 17 edits.
- `func_0019AB80` (`k_spipe.c`): raster/fade swap saved registers (`$s6`/`$s7`); 200 declaration orders and every single pragma leave the 56 edits.
- `FUN_0029A690` (`btlOrder.c`, 5 edits): the hoisted `andi 0xFFFF` of `genus` takes `$t1`, the counter `$t3` (retail the reverse); 120 declaration orders, loop forms and compare swaps leave it.
- `FUN_003AEA50`: `itfMesCmdArg` is not the retail spelling (it masks the high byte; the draft's `rawHigh` form is); the fifth value's temporaries remain.
- `btlActionUpdateStateAttack`: slot map from `tools/frameslots.py` (new `tools/mdebug_locals.py` lists each local's frame offset from a `-g` object): 0x2d0 against retail 0x2c0 once `formSlots` becomes four scalars; not closed.

## Gates (tip `a2e296d14`, no new `p3fes-complete` commits since `56fc35a0c`)

First-party 7,723 MATCH (93.9%) of 8,227 with 503 NONMATCHING and the CRI SIZE_MISMATCH; against `merged389.json` the only differences are
the six MATCH gains (`00253A40`, `00255570`, `00255810`, `00365F80`, `00366660`, `00368F20`) and three draft changes (`0038E860`, `00255B20`, `002564C0`).
Plausibility/callcast/unions 0, names clean, reloc 0, literals (2,516 functions, 3,032 distinct literals, 0 mismatches), defuse 0, protos lint 417 calls
(gate exit 0), both checksums OK, 247 C objects linked, 26 demotions (none new).

Byte tally (an earlier batch): batch 8 gains 1,456 B (672 + 784); not yet in `p3fes-complete`: 8,352 B (batch 7's `00253A40`, `00365F80`, `00366660`, `00368F20` plus batch 8).

Later in batch 8 (same gates re-run at `a2e296d14`: first-party 7,723 MATCH, the same six MATCH gains, draft changes `0038E860`, `00255B20`, `002564C0`, `00257130`, `003C5D40`; every gate unchanged):

- `bpTexApplyActions` (`00257130`, 3,024 B, assembly-only -> 116 edits of 754): the leaf-position fill is the earlier-defined `bpTexCollectLeafPos` inlined six times (its local array is `children[7]`: the count sits at +0x1c), the count/node-lookup inlines, a count-owned-nodes helper that stores through `&childCount`, one shared move-sound helper, `list = &action->list` in the swap and create cases (retail re-reads `list->nodes[0]`/`[1]` instead of holding them), `listWork = gSflCard` for the append, and a block-scoped `RwV3d axis = {0, 1, 0}` after the assert (the same pooled constant `00253A40` copies). Frame `0x200` and every call shape match; the 116 remaining edits are register colouring (retail's `$s0` is the first-pass action pointer, `$s1` is `work`). Per `matching-levers.md` F.10 `work` is a single-definition local assigned from an expression, so its temporary is numbered after every declared local and takes `$s0`; retail needs `work` below the pointer, which no declaration order reproduces.
- `FUN_003C5D40` (`nmSequence.c`, 102 -> 8 edits): the forward walk tests the index bound before the `next` pointer, the backward walk is a `while` loop (retail enters at the test), `opt_loop_invariants on` hoists `(visible - offset) - 1`; the `opt_common_subs off` carried by the earlier draft is gone. Residual: the value-form null test (`sltu`/`xori`, as `FUN_003C5FA0`) and `remaining`'s register.
- Two dead ends worth recording: `FUN_0029A750` takes `opt_lifetimes on` + `opt_propagation off` (155 -> 71) but its ordering loops are emitted in a different order than retail's, so the structure, not the colouring, is off; `FUN_003C5490` (720 B) is a 576-byte historical draft that needs rewriting from the assembly.

Byte tally (final for this stretch): MATCH bytes gained since the last report 1,456 B (`00255570`, `00255810`); not yet in `p3fes-complete` 8,352 B.

Follow-up probes (after the 4e95e57e7 merge), none landed:

- `bpTexUpdateNode` self-copy of the normalised vector: `RwV3d` struct assignment through an inline (`*out = *in` with both `&toCamera`) emits the copy at the same slot (`0xE0`) but as `ld/sd` + `lwc1/swc1` (the compiler knows the local's alignment), 24 edits; an inline returning the vector by value or taking it as a by-value parameter makes a second 16-byte slot (frame `0x140`/`0x130` + 0x10, 65-69 edits); `toCamera = toCamera`, `*p = toCamera` with `p = &toCamera` are dropped as no-ops. Retail's three `lwc1/swc1` pairs at one slot with the values forwarded into the adds is the copy through unknown alignment at a known address; no plausible spelling found.
- `FUN_0038E860` (1 edit): an inline `evtOpenWriteFile`, either operand order of the null test, `K_ASSERT` spellings and the three-deep pragma search all leave the compare of the second handle on `$s1` (retail `$v0`).
- `FUN_003C5D40` (8 edits): none of the null-test helpers, operand orders or step orders changes `sltu`/`xori` (a scratch reproduction of both loop shapes, with or without a following `if (walker == NULL)`, never emits it).

## Batch 9 (mt_evtMain edit-page handlers)

| Function | Bytes | Status | Levers |
|---|---|---|---|
| `FUN_00369320` (edit-page value commit) | 1,408 | MATCH | Typed from the m2c draft; new `vb21` payload view; the key-0xf case and the lone `kind == 7` test are one-case switches (retail's beq/b pair); no pragma. |
| `FUN_003674b0` (edit-page commit by page) | 1,392 | MATCH | Switch on the page id with cases in code order; `node = menu->node` read once with the selected-child walk written out; node-kind tests are small switches; per-case block-scoped scratch locals; tagged payload views in `mt_evtNode.h` plus `EvtChildBlock48`. |
| `FUN_0036d5f0` (debug menu update) | 1,056 | MATCH | `EvtMenuStackEntry.cursor/page` are `s16` (retail `lh`), `nodeNameColumn` s16 at 0x20, `opt_loop_invariants on` (pragma_search) makes the stack-entry address base-first. The retail `bne -1, default` with the body behind it is an `if (result == -1)` inside the switch default (cases ordered 2, default, 0), not a `case -1`. |
| `FUN_0036db20` (scene load task) | 1,568 | MATCH | The load state is an `EvtLoadControl` block of the slots; `customData` is the `EvtSceneSource` (files/fileBase/entry words). `task->workData` read directly; returns inside the switch are breaks to one shared exit (only the K_Assert path returns inline); `!call` for the u8 callees (no `andi`); prototypes the call shape needs (`FUN_00397510` s32, `mtMiscAppendEntry`/`evtEffectSequenceReset` take the table pointer, the 4th argument u32: an s32 field into a u32 parameter makes mwcc hoist the load above the argument moves); one-case switch for the kind-4 file test; `opt_loop_invariants on`; a `load` pointer for the two accesses retail makes through the hoisted block address. |

MATCH bytes gained since the last report: 5,424 B (`00369320` 1,408, `003674b0` 1,392, `0036d5f0` 1,056, `0036db20` 1,568). Line-ending note: one commit rewrote `mt_evtMain.c`/`mt_evtMenu.h` to LF (`014ccb279` restores CRLF); check `git diff --stat` for whole-file diffs before committing.

Typing lessons (batch 9): `parentWindow`/`windowTask` are the `KwlnTask*` callers already cast them to (14 casts in mt_evtCustomEvent.c removed); a handler chain's source case order is the reverse of the compare chain (and fallthrough group labels likewise); `lw` of an s32 field into a u32 parameter or a pointer-to-int cast schedules the load before the argument moves, the matching pointer/u32 prototypes put it last. Two commits (e70b60da6, 1fed65603) rewrote mt_evtMain.c to LF; restored in 014ccb279 and d1e4e8c89 (check `git diff --stat` for whole-file diffs, and read/write with bytes).

## Batch 10 (mt_evtMain edit/commit/apply handlers, payload views folded)

| Function | Bytes | Status | Levers |
|---|---|---|---|
| `FUN_0036BE60` (edit-page value commit by field part) | 3,532 | MATCH | Typed against the per-kind payload structs (part switch picks the field, node-kind switch the kind). `done` declared before `child` (saved-register order); `frame` local so the frame is read once; `value = (s16)cursor118` then a switch on the stored byte gives retail's `lh`; shared exit via `break`; no pragma. |
| `FUN_003638E0` (per-frame node apply with blend) | 2,944 | MATCH | `opt_dead_assignments off` keeps the empty kind-11 tests; an inline `evtChildBlock` helper for kind 11 only; `long enabled` (no sign extension into the `long enable` argument); the seven `D_0095xxxx` flag words declared as unsized arrays (absolute, not gp-relative); `paused` value-form test inside the else branch; two separate early returns for the type-3 resource test. The m2c draft's extra register arguments on the callees were leftovers; only FUN_00394070 takes `blend`. |

Payload fold: the 55 offset-named payload views (`vb04_h06`, ...) are gone; reads are `payload.kindX.member`, the kind taken from the enclosing kind switch, the part type (`DAT_0069e1a2` rows) or the page builder (`value16c`). By-layout attributions with no builder/row are marked in the code (pages 1/5 -> KOMA, part 14 -> SLIGHT). `build/hdrparse.py`, `plan.py`, `apply.py` are the tools used.

MATCH bytes gained since the last report: 6,476 B (`0036be60` 3,532 + `003638e0` 2,944), on top of 2,624 B (`0036d5f0`, `0036db20`) already reported.

Later in batch 10: `FUN_00361350` (child builder, 1,248 B) MATCH: per-kind init stores through the kind payload structs, the name block read as `table->shortNames[record->word08]` in each arm (retail recomputes it per case), the kind-24 scratch as an `EvtPayloadCopy` local (word at 0x1c), no pragma. `FUN_0036E2F0` (poll task, 928 B) stays NONMATCHING at 11 edits of 231 (was 99): a `poll` pointer local for every `work->poll` access, `key`/`entry`/`value` locals, `!resId`, `opt_common_subs off` + `opt_loop_invariants on`; residual is retail's entry address `poll + i*12` with the array offset folded into the displacements (ours materialises `addiu $v1, $v0, 8`) and one `addu` operand order. mt_evtMain.c is 116 MATCH of 117.

MATCH bytes gained since the batch-10 report: +1,248 B (`00361350`).

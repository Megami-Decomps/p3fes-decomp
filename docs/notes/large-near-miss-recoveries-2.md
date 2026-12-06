# Large near miss recoveries 2

Read large-near-miss-recoveries-1.md and kfldevent-and-btlaction-recoveries.md first.

## Recovered (MATCH, `tools/verify.py`)

| Function | Bytes | Shape of the fix |
|---|---:|---|
| `FUN_00206740` (bcm_main.c) | 1,792 | Battle-command overlay setup. A mode loop over `types408` with a nested switch for the third mode, then `targetList` setup and per-type label loops. **One counter per loop** (skill scan, aux scan, label loop, overlay copy: 170 -> 34), repeated `panel.overlay.entries[i]` subscripts instead of an entry pointer (retail re-forms the address at each store), `count > 4` (`slti $at`), declaration order mode/count before label (-> 0). `BcmWork::targetTotal` is `s32` (`slt`). |
| `FUN_00207340` (bcm_main.c) | 1,376 | The confirm half. `FUN_00206E40` is expanded inline by b210 with no pragma. **`BcmWork::types408` is `s32[3]`**: with `u32` the `datSetAuxData(0x34, *typeEntry)` argument carries a conversion node and the `lw` is hoisted above the `addiu $a0` (C.3); with `s32` the arguments materialise in order. `func_0021c720` returns `void*` (the message buffer) so `nmMesWindowOpenCurrent` takes it without a cast. |
| `FUN_002057C0` (bcm_main.c) | 1,440 | Tactics list. Jump-table switch over ids 1..10: **explicit empty labels for the always-available ids (1/5/7/9)** make b210 emit the table (six labels over 0..10 gave a compare chain). `if (id == 3 \|\| (datGetScenarioMode != 0 && id == 9)) break; continue;`. The searched tactic id is a real local read inside case 1, so loop-invariant hoisting loads it before the scan (the member read inside the loop stays unhoisted: 12 -> 0). `(u16)action->id` compares (lhu) as the neighbouring MATCH functions do. |
| `FUN_00204000` (bcm_main.c) | 1,152 | Party command rows from three local arrays. **Arrays under 16 bytes stack above arrays of 16 bytes or more, in reverse declaration order**: `[4]` put the word array at the bottom (retail has it on top), `[3]` (three non-hero party members) reproduces retail's 0x70/0x78/0x80 slots at once (10 -> 0 with the register search). Mini-tested: `u32 a[4]` always lands at the bottom, `a[3]`/`a[2]` obey declaration order. |
| `FUN_002441b0` (bpc_main.c) | 1,472 | Unit picker start. Own counter for the two call-free skill scans (`$a1`), `opt_loop_invariants on` (hoisted 0x14f/0x150), a one-case `switch` on `bpMisc001ff740` (`beq; nop; b`), declaration order mode/count before label. The unused local `u32` datPersona aliases were removed; canonical prototypes come from datPersona.h. |

| `func_001f13b0` (br_root.c) | 1,776 | The former 2-instruction floor. `BrRootWork::adjustedExperience` is `u32`: with an `s32` field the argument to `datDidCharacterLevelUp(.., u32 expGain)` carries a conversion node, which hoists the `lw` above the `pcId` constant (matching-levers C.3). Field type = parameter type, 2 -> 0. |
| `FUN_00352f70` (mdlEffect.c) | 2,544 | Unit fade in/out. `opt_pulloutconstants off` (in the function's push block) keeps the 0.0f/1.0f chain in retail's order (33 -> 2 edit instructions); the last residual (retail's `andi $s6` mode byte before the `1.0f - scale` constant) closes by assigning `inv` at the top of each colour case instead of the outer loop: loop-invariant hoisting then discovers the mode switch first (2 -> 0). |

## Typed NONMATCHING bodies landed (were INCLUDE_ASM)

| Function | Edits | Residual |
|---|---|---|
| `func_00249c10` (bpe_main.c, 1,392 B) | 11 of 345 | Retail re-forms the particle address for the x term (4 words) and chains the squares y, x, dz (2 words). **Measured**: typed subscripts, pointer locals, `(f32*)` views, a second base variable and a flat `f32[3]` array all reuse the base; only the old draft's raw `*(f32*)(base + i * 0xc)` forced the recompute (banned form). Float registers close with `dz*dz + y*y + x*x` and the stack slots with declaration order point, origin, transformed, colours, positions. |
| `func_002ba3a0` (btlFormation.c, 1,376 B) | 8 of 344 | The formation effect packet step. `BtlFormationList` now exposes its 31 `BtlFormationResourceEntry` records (with a typed `BtlFormationEffectParams` at +8) and the fade mode byte; `BtlFormationWork` names the counter and the placement block. Residual: retail colours the packet counter `$s3` and the entry index `$s5`, ours the reverse (declaration order, 1500 shuffles, loop spellings and every `opt_*` knob measured flat). |
| `FUN_002b71e0` (btlFormation.c, 1,504 B) | 8 of 372 | Retail narrows the formation index again after `memset` (recompute, 3 words); ours keeps the compare's temporary in a saved register. The enemy slots are read as `(entry->slots + 4)[n]` so the constant folds into the displacement (`lbu 0x60(..)`); a pointer variable or `slots[n + 4]` costs an `addiu`. |
| `func_002ba0f0` (btlFormation.c, 676 B) | 5 of 169 | Effect placement quaternion (kind 0 faces the unit's rotation, 1/8/9 follow a joint matrix of the unit's model or weapon, others the zero vector). New `effectVuStore0` (`sqc2 $vf0`) next to `effectVuStore10` in `effect_vu0_internal.h` (five sites here plus the two identity stores in mdlEffect.c); `BtlFormationEffectParams.jointIndex`. Retail scales `(type == 8) * 3` to bytes before loading `unit->mdl` and adding 0x3B8; ours scales after the add. |
| `FUN_003bd280` (mt_sceneFunc.c, 1,520 B) | 2 of 378 | The comu table loader (see "gComuTable" below). Residual: the directory loop's closing compare is `slti $at` in retail, `slti $v1` here; no `opt_*` knob or loop spelling (while/for/comma) changes it. Separate loop counters per loop plus `entry` declared after `i` fix the register assignment (13 -> 2); `opt_loop_invariants on` keeps `&gComuTable` in a register with displacements 8/0x244/0x480. |
| `FUN_003be2a0` (mt_sceneFunc.c, 1,600 B) | 22 of 398 | The candidate record builder (kinds 0..7). Residual: kind 2's find-or-NULL search (retail keeps the NULL in a branch of the loop exit: an inlined early return), kind 7's `matches`/`i` register swap ($a0/$a1; 700 declaration permutations, loop spellings, `list[matches++]` flat). Pragmas push/on/on measured: both 22, loop alone 40, lifetimes alone 24, neither 42. |

## g_data heroEquip and the trio (MATCH)

`DatHeroEquipment` replaces its `table` union with `u16* itemCounts` (consumable stock for ids 4000+, 300 entries); the eight users are status-identical. `func_00170760/00170860/00170c00` are now MATCH on the real symbols:
`gGlobalWork.heroEquip.itemCounts[index - 4000]`, `u16 D_00831CE0[]` for pc id -1, and `gPartyPcs[pcId - 0x102].equipPairs[i]` (`gPartyPcs` is retail's 0x834010 anchor: the earlier "separate anchors" floor was a symbol-naming artefact; `&gPcs[2]` folds the +0x6C8 into the displacement, `gPartyPcs[...]` keeps it separate). `func_00170860` takes `K_ASSERT(value <= 99, 0x925)` and a separate counter `j` for the second pair scan; each function carries an in-function `opt_loop_invariants on` block. Making them MATCH exposed a bug in tools/build.py's reference_audit (HI16 relocation not wrapped modulo 2**32: a `lui 0xFFFD / addiu` split read back with the lui's rt field changed and the function was demoted to retail bytes); fixed with a one-line mask.

## gComuTable (the social link event table at 0x95b070)

`include/comuTable.h` holds one typed `ComuTable` (0x6bc bytes, offsetof checks): the comuTable.bin and SiteibiEvent.bf pointers, the 0x8f-slot `data[]`/`size[]` directory, three 0x1e-entry copy tables and ~45 (pointer, count) records with real names where a role is known. It replaces `ComuSasoiData`, `ComuPairRow` (= `ComuDayEvent`, key (month, day)), the `SceneComu*` row types and ~40 `DAT_0095bXXX` externs; `sComuOutingAgenda` and `DAT_0095b6a8` are `gComuTable.outings` / `.sasoi`.

- **Not a member of gMtSceneData.** The first typing (c8aedca9d) embedded the table at gMtSceneData + 0xb0, because 0x95b070 lies inside the old "0x6b8-byte" `MtScene`. The loader showed otherwise: the directory and copy loops keep `&0x95b070` in a register and store with displacements 8, 0x244, 0x480, 0x4f8, 0x570. A member of gMtSceneData gives 0xb8, 0x2f4 ... (base 0x95afc0), but as its own global the same loops give retail's displacements (`opt_loop_invariants` hoists the symbol's address and keeps the displacement symbol-relative). `MtScene` is 0xb0 bytes.
- **Off-by-one the loader keeps.** Retail's directory loop runs 0x90 entries (003BD310-003BD370) over 0x8f-slot tables; the 144th entry lands in `size[0]` (never read) and `copy0[0]` (rewritten by the copy loop). Kept with the evidence in a comment.
- **Directory entries are `u8*`.** `file + offset` is a byte address; the readers that walk a raw entry (`data[0x82]`, `[0x89]`, `[0x8a]`, `[0x8c]`) view it as their record type. With `void*` the `[0x8c][i]` read swaps its `addu` operands; `u8*` keeps retail's order.
- **Local pointer for retail's base-first reads.** `FUN_003bdd90` (`table->copy2[index]`) and the loader's array stores reproduce retail only through a pointer local initialised to `&gComuTable`; direct `gComuTable.copy2[index]` folds the offset into the symbol (28 edits).
- **Record types came from the body of `FUN_003be2a0`:** `ComuSasoiPrompt` (3 halfwords; whole-struct assignment copies them as halfwords, and kind 3 clears the byte at +5), `ComuSasoiEntry` (id, two prompts, five values), `ComuSasoiRankBlock` (8-byte header, 90 rows of 14 bytes, closing prompt at 0x4f4), `ComuSasoiLevelBlock`, and `ComuTableEntry` = {id, one byte, a prompt, nine flag ids} (`FUN_003be1c0` reads `flags[fieldIndex - 2]`, still MATCH).

## btlFormation unit boundary and the auto-inline family

`func_002b6de0/6f70/7000` (party counters, formation row search, occupancy store) moved from btlCamera.c to btlFormation.c (splat `Battle/btlFormation` starts at 0x1B6DE0): retail expands the occupancy store into `func_002b71e0` (twice) and `func_002b77c0` while `btlUnit.c` calls it, and MWCC inlines only same-unit definitions. `FUN_002b7000` is defined under function-scoped `auto_inline on` with a `u16 slot` and a plain body (the `slot & 0xffff` masks and three hand-expanded switches are gone). The row search cannot be auto-inlined: retail expands it in `func_002b7060` but calls it in `func_002b71e0`, and with `auto_inline on` both expand (8 -> 57 edits); `inline_max_total_size`, `inline_depth`, `inline_max_auto_size` (threshold sweep: 10 inlines only the store, 15+ both) and a statement-scoped `dont_inline` do not separate the two callers (docs/tu_split.md section 10). The standalone search takes `opt_loop_invariants on` (27 -> 0) and returns `u16` (retail's caller narrows it to s16).

## Item id (FUN_0030bc20)

`u16 FUN_0030bc20(u16 itemId)` with `void* FUN_00170e90(s16 itemId)`: the definition is 0 edits (the u16 -> s16 conversion at the call is the retail dsll32/dsra32) and the callers' argument is the `lhu` retail loads (bcm_main `FUN_002031C0`); the former `u32 func_0030bc20(u16)` view and case-twin `FUN_0030BC20` in bcm_main.c are gone, `bcmIsItemUsable` takes the u32 (retail masks the u16 return per call).

## g_data func_0016dfb0

Taken to 4 edits with `opt_propagation off`, then superseded by batch-1's MATCH (real setter prototypes, `opt_loop_invariants on`); this branch carries theirs.

## Levers measured (new)

- **Field type = callee parameter type.** A narrower/wider/signed field read straight into a call argument adds a conversion node that is evaluated before the plain constants (`FUN_00207340`, `func_001f13b0`). Retype the field before looking for scheduling pragmas.
- **Hoist order decides which loop-invariant lands first.** Where a value computed at the top of an outer loop and a byte narrowed in an inner switch are both hoisted, the order follows the source position of their first use; moving the assignment into the case that uses it flips it (`FUN_00352f70`).
- **`opt_pulloutconstants off`** reorders constant chains (0.0f/1.0f materialisation) without touching anything else; run `probe_subs --pragmas` first on float-heavy residuals.
- **A one-case switch with a `default` arm plus a shared tail** needs the tail call written once after the switch with a result local (`btlFormation func_002ba3a0`: duplicating the call in both arms costs 3 words).
- **`(0.5f * a + b)` forms** are canonicalised by b210 (operand swaps and re-association measured flat); only `b + 0.5f * a` ordering changed the mula/madd pairing.
- **Local arrays under 16 bytes are stacked in reverse declaration order above any array of 16 bytes or more** (see `FUN_00204000`): size 12 versus 16 decides which side of the frame a word array lands on. Check the real element count (party size minus the hero) before blaming declaration order.
- **An `s32` field where the callee takes `s32`** removes the conversion node that hoisted a load above a constant argument (`FUN_00207340`).
- **Empty case labels decide jump-table versus compare chain** (`FUN_002057C0`).
- **A real local assigned inside the case that scans** gets hoisted by `opt_loop_invariants on` where a member read through a pointer does not.
- **`(base + 4)[i]` folds the constant into the displacement; `&base[i + 4]` and a held pointer do not** (`FUN_002b71e0`).
- **Pure typed subscripts compile like pointer locals** when b210 forms its own `addiu` temporaries (`bpe_main` particle update): the pointer variables are not needed.
- **Raw `base + i * 12` is the only spelling measured that defeats base CSE across diamonds** (kept out of the source).
- **Several loop counters, one per call-free loop**, are volatile registers; one shared counter forces a saved one.

## Measured floors

- `FUN_00249c10` and `FUN_002b71e0`: see the table above.
- `FUN_003a5ca0` (itfMesManager.c): the direct-subscript form (like `FUN_003a5ea0`) is worse (81 edits, 141 words) than the pointer-local draft (112 edits, 128 words); with `opt_common_subs` on the draft shrinks to 116 words. Retail mixes both: the first block reads `allocations[slot]` as `shown + 0x80` (CSE) while the later blocks recompute `$20 + $21`.
- `FUN_00252340` (bpo_main.c, 28 edits): operand swaps (`a + b*c`, `cosf*x`), `1.5f - ...` forms and every `opt_*` knob measured flat; the remaining three clusters are scheduling (hoisted 127/61 constants land earlier in retail, `k = 0` after the radians product, corner pointer naming).
- `FUN_003abb10` (itfMesManager.c, 39 edit instructions): register naming only. Retail keeps y1/y0/x0/transparency/x1/first sprite in `$s1..$s6` and shares `$s2` (y0) and `$s0` (alpha) with the later sprite webs; one extra `backdrop` variable for the first sprite changes the instruction count (451 -> 450) instead of the colours.
## Gates

See the final report; each commit was verified with `tools/verify.py` on its unit and every includer of a changed header (bcm_main.h, bp_res.h, bp_misc.h, btlFormation.h, bpe_main.c-local types).

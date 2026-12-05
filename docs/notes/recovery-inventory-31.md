# Recovery inventory 31: retfix1: results the C never returns (and two overrun locals)

Batch a work branch, 2026-12-05. Found by Orpheus (stackbug1, `fix/stack-layout`): the Monorail route hung because `func_00180c40` (the calendar task's
morning update, `datCalendar.c`) ends a branch with `func_0017fe10(clndTask);`, a `void` function whose last statement is
`K_Fldrc_CreateEverydayScriptTask(clndTask);`. Retail hands that call's task back to the scheduler as the successor task. The decomp matches because MWCC leaves `$v0`
alone; as C it is undefined behaviour and the native port lost the task as soon as the build changed (an exit hook between the callee and the `ret`).

## Method

Every instance was written as the plausible source (the callee returns its true type, the caller `return`s it) and verified per function: `tools/verify.py` on the file,
the status of every row compared with the baseline report (14,049 rows, 0 differences), `fnalign.py` for the 0-edit measurements below. Where the plausible
spelling does not match, the function is left and listed in `config/return_audit_allowlist.txt` with the measurement.

## Fixed (each stays MATCH)

| function | file | before | after |
|---|---|---|---|
| `func_0017fe10` 0x0017fe10 | `datCalendar.c` | `void`, ends `K_Fldrc_CreateEverydayScriptTask(clndTask);` | `KwlnTask*`, `return K_Fldrc_CreateEverydayScriptTask(clndTask);` |
| `func_00180c40` 0x00180c40 | `datCalendar.c` | first branch ends `func_0017fe10(clndTask); work->validateSkipTarget = false;` with no `return` | `everydayTask = func_0017fe10(clndTask); work->validateSkipTarget = false; return everydayTask;` |
| `bpRoot001fecc0` 0x001fecc0 | `bp_root.c` | `baiMainIsActive;` | `return baiMainIsActive;` |
| `func_001fb1b0` 0x001fb1b0 | `br_friend.c` | `func_001770d0(persona->id, amount);` | `return func_001770d0(...)` |
| `func_003bdd60` 0x003bdd60 | `mt_sceneFunc.c` | `KwlnTask*` with a bare `return;` | `return scrCreateTaskFromHeader(...)` |
| `btlTargetCreateHitPacket` 0x002d8330 | `btlEfficacy.c` | `void` (two asm callers read the packet) | `BtlPacket*`, `return packet;` |
| `FUN_001733b0` 0x001733b0 | `datPersona.c` | `void` (nine callers in `_h_camp_status.c` read it; the header said `s32`) | `s32`, `return func_00306d90(...)`; the `proto_conflicts` baseline line goes |
| `bpTexResetNodes` 0x00255130 | `sfl_card.c`, `bp_tex.h` | `void`, `(void)bpTexGetNodeCount;` (the `defuse_allowlist.txt` line for `sfl_root.c` said retail reads it) | `s32`, `return bpTexGetNodeCount;`; the allowlist line goes |
| `mdlFileResolvePackPath` 0x0031d530 | `mdlFile.c` | `u32` with a bare `return;` on the early exit | `return func_0031c820(type, id, dst);` |
| `FUN_003a6380` | `itfMesManager.c` | `static int` K&R, bare `return;` | `static void` (retail's caller keeps its own `$v0` across it; the callee never writes it) |
| `func_001a5000` 0x001a5000, `func_0018b380` 0x0018b380 | `k_draw.c`/`k_draw.h`, `h_permixefc.c`/`game_support.h` | `void*` update-style signature, bare `return;` or falling off; callers discard it | `void` |
| `camp_list_base_address` | `_h_camp_system.c` | an empty non-void `static inline` nothing calls | deleted |
| `u16 vals[3]` in `func_002b7060`, `FUN_002b71e0` | `btlFormation.c` | `FUN_002b6de0` memsets 8 bytes into it and `counts[3]++`: the 4th `u16` overran the local (retail's frame has `vals[4]`) | `u16 vals[4]` |
| `transformed` in `sflCardShuffleCards` | `sfl_card.c` | `struct { f32 x; f32 y; }` while `func_0020c400` stores three floats | `struct { f32 x; f32 y; f32 z; }` |

`func_00180c40` needs a real local, not `return func_0017fe10(...)` after the store: retail is `jal func_0017fe10; nop; sw $zero,0x24($s0)` (the store runs AFTER the call; the
delay slot is a nop), so the call's result is held across the store. `store; return call;` is 2 edit instructions off (measured); the local gives 0.
The Orpheus mirror row for `func_00180c40` assumed the store sits in the delay slot and is not byte-equal: it goes when the submodule is bumped.

Vendor units (no plausibility gate, but the same rule): `cri_adx.c` `func_005495d0` returns `s32` (`ADXSJD_GetDefOutVol` is `s32`, as in `re4/adx_sjd.c`; the `u64` declaration made
`return` cost a `dsll32`/`dsra32`; `mw_harvest_compat.h` and the `adx_tlk_52e8.c` caller `func_00549598` follow), `re4/mwstm.c` `func_005667a8` / `func_00565fe8` (`Sint32`),
`rt2d.c` `FUN_004b2bc0` (`int`, its `(code)` call goes), `rpworld.c` `func_00492c30` / `FUN_00492c60` / `FUN_004c61b0_raw` (`s32`; the duplicate prototypes in `rtanim.c`,
`rprandom.c`, `rpusrdat.c`, `rwplcore.c` follow). Every one stays at its previous status (the `-DNON_MATCHING` bodies of the NONMATCHING callers still compile).

## Not fixable without a banned lever (retail itself falls off)

| function | measured |
|---|---|
| `FUN_0038a920` (`mt_evtMisc.c`) | the caller holds `res` in `$v0` and `$a1` and reads `->base.next` through the unchanged `$v0` after the call (5 sites): the original declared a result and never returned it. `return res;` = 76 edit instructions (the allocation shifts) |
| `K_FldEnemy_RequestTable` (`k_enemy.c`) | the false path returns `H_Cdvd_FileExists`' zero still in `$v0` (`beqz $v0` over the call). `return NULL;` = 5 edit instructions (`b`, nop, `daddu $v0,$zero,$zero`) |
| `scrCommand_SQRT` | `// BUG: no return` is the source's own; `return true;` = 2 edit instructions (`addiu $v0,$zero,1`) |
| `fclCombineMisc003d9c90`, `FUN_00405a90`, `FUN_00409f20` | step callbacks ending in the void `FUN_003dff00(list)` whose own result is a callee's `$v0` or its caller's (rsrc `cn`): no defined value |
| `mdlEffectResolveChildOffset`, `...Orientation` | the early exit returns the node's quad (`return value;`), the VU0 path ends in inline asm, nobody reads either; `void` makes both MISMATCH (measured) |
| `main` | `initAndLoop(0)` never returns |

These keep the undefined behaviour in the decomp and need a bridge in the port (Orpheus `mirror_fixes_late.txt` rows `FUN_0038a920`, `K_FldEnemy_RequestTable`,
`scrCommand_SQRT` stay; the rows for the fixed functions above go with the submodule bump).

## The gate: `tools/return_audit.py` (`ninja returns`)

* **FALL-OFF**: `mwccps2 -w on` ("return value expected" at a non-void function's closing brace or bare `return;`; switches with `default`, `for (;;)`, `while (1)` are understood),
  one compile per unit the default compiler builds, cached per unit under `build/`. Classified by retail: a reader (FALL-OFF), a callback (`-CB`), nobody (`-PASSIVE`).
* **VOID**: a `void` definition whose retail result is read. The retail side decodes the ELF with rabbitizer (`R5900`): for every call site the data flow after the call
  finds a read of `$v0`/`$f0`, a kill, or a `jr $ra` that hands the register on (the delay slot of the `jr` included; `$v0` and `$f0` chains kept apart, so a caller that
  leaves `$f0` alone because it returns an integer is no float pass-through), tail `j`s, and callbacks (a data word of a `bin` range of `config/slus21621.yaml` or a
  `lui`/`addiu` pair that forms a function start). 14,050 functions in 16 s, cached by the ELF's SHA-1.
* Soft classes (`--all`): `VOID-CHAIN`, `VOID-CB`, `VOID-N`. `VOID-N` is retail never writing `$v0` in the function: its "readers" see the caller's own value across a same-unit callee the
  compiler knew leaves the register alone (matching-levers C.7). `FUN_0036f680` (`mt_evtMenu.c`) is that case and is not a defect (confirmed by stackbug1).
* Allowlist `config/return_audit_allowlist.txt` (nine first-party functions, each with its measurement), frozen seed `config/return_audit_seed.txt`, stale lines fail.
  Third-party trees (`src/rw`, `src/cri`, `src/sce`, `src/lib`, `src/libc_core.c`, ...) hold 143 hard findings (Ghidra-typed syscall wrappers, plugin thunks whose results retail
  reads: 126 VOID, 17 FALL-OFF classes): `config/return_audit_vendor.txt`, a baseline that `--update` only shrinks.
* Validated on the pre-fix tree (`p3fes-complete` before this batch): it reports `func_00180c40`, `bpRoot001fecc0`, `func_001fb1b0`, `func_003bdd60`, `FUN_0038a920`,
  `K_FldEnemy_RequestTable`, `scrCommand_SQRT` and the ADX/rt2d/rpworld vendor ones, plus `btlTargetCreateHitPacket`, `FUN_001733b0`, `bpTexResetNodes`, `mdlFileResolvePackPath`,
  `FUN_003a6380`, `func_001a5000`, `func_0018b380`, `camp_list_base_address` that stackbug1's list did not have. The retail reader counts agree with stackbug1's
  `retail_sigs.tsv` (rv within 13 of 14,050 functions); its `rvt` is higher because it hands `$f0` on from every integer-returning caller.
* Tests: `tests/test_return_audit.py` (53: hand-assembled R5900 words for the data flow, the source scan, the warning parser, the allowlist/seed/baseline rules).

## Gates (the final tree: this batch merged with p3fes-complete fec640dcc)

Full `tools/verify.py`: 14,049 functions, 10,247 MATCH / 3,800 NONMATCHING / 2 STUB, 0 COMPILE_ERROR, status-identical to the baseline report (0 rows differ; the tree before
the merge, based on 461f128b3, was identical to `merged534.json`). Plausibility with `--gate --callcast --unions --unions2 --puns --launder --pragmas --rwslots --argcast`
clean, `name_audit`, `name_dupes`, `reloc_audit` (0 call targets wrong), `ninja literals` (0 mismatches), `ninja data`, `ninja protos` (baseline loses `func_001733b0`),
`ninja lint`, `defuse_check` (the `00255130` line removed), `eol_check`, `return_audit` (9 first-party allowlisted, 143 third-party baselined, 0 new),
`python configure.py --force-split && ninja`: loadable image `9203646d...` OK, `SLUS_216.21` `3929cd7c...` OK, `link_report` unchanged (251 units, 9,396 from C, 3,797 from
retail bytes, 3 demoted), pytest 1159 passed, 4 skipped.

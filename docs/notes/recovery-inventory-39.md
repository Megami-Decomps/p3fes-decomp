# Recovery inventory 39: bounds-1: array accesses past their declared dimension (census, decisions, three declaration fixes)

(from `p3fes-complete` `677b5a9f5`). Nothing is merged or published. The batch's tooling lives in Orpheus (`tools/p3/audit_bounds.py`,
`config/bounds_ledger.tsv`, `docs/p3/bug-classes.md` class 24); this note is the decomp side: what each site is, what retail says, what changed here.

## Why

MWCC does not treat an out-of-bounds subscript as undefined behaviour; clang -O2 (the port's compiler) does. `mdlFileFindListedCategory` (mdlFile.c) loops `index < 20`
over a local `u16 ids[10]`: retail reads its own stack frame behind the array (see "mdlFile.c" below), clang unrolls the loop, folds the loads past the array
and compiles "a type-5 model always finds a category" - the port attached the party's weapons to every NPC model of every event. The decomp still MATCHes with the wrong
dimension. The brief: find every such access, decide from retail what is true, fix the declarations that are wrong (only where the unit stays MATCH), guard the port.

## Census (what looks at what)

| tool | what it sees | result on the mirror of (403 units) / the decomp source |
| --- | --- | --- |
| clang 19.1.7 `-Warray-bounds -Warray-bounds-pointer-arithmetic` | a constant subscript past an array whose size the declaration gives | **2** warnings in 1 place: `gCampScreenSprites[0x55]` (`extern void *gCampScreenSprites[12]`), `_h_camp_comu.c` twice |
| `tools/p3/audit_bounds_ast.py` (Orpheus; libclang AST scan of `src/**/*.c`, both `-DNON_MATCHING` arms) | loops, guards, masks and constants whose index range reaches the dimension | **103** rows: constant 4, for-loop 24, offset-of-loop 10, guard 4, mask 61; 11 on a local array, 25 on a static, 6 through a pointer. Every loop row was read: sentinel-terminated (`flagIds`, `sHolidays`, `preservedFlagIds`, name tables) or asserted/guarded, except the sites below |
| `tools/p3/audit_bounds.py` (Orpheus; every mirror unit at -O2 with `-fsanitize=array-bounds -fsanitize-trap=array-bounds` as LLVM IR, K_Assert noreturn) | an edge into a bounds trap that no runtime index test guards: an access the optimiser PROVES out of bounds on a path it keeps | **51** rows with K_Assert an ordinary function (every `K_ASSERT(i < N); a[i]` counts), **28** rows in 26 functions + 1 array with it noreturn |
| UBSan runs of `ubhunt1` (10 routes, `tools/p3/diffbuild/ubsan_bounds.py`) | what the game did | **134** distinct locations in 12 units: FieldDungeonCell 82, `u8[16]` file-image idiom 24, HSfdCueEntry[8] 12, EvtEffectEntry[8] 6, DatEquipment[4] 2, DatPc[10] 1, YSmapTile 1, YLmapMenuEntry 1, comuTable 2, `char[24]` 1, `u16[10]` 1, `char[1][32]` 1 |

Which of them clang EXPLOITS (the program differs when the array is declared big enough) was measured per site: compile the unit as it is and with the array padded, compare the
function's assembly (`exp.py` of bounds1, evidence in <worktree>). A **local array** (an alloca that SROA / the unroller folds) is exploited;
an **extern or a heap object behind a pointer** is not (the optimiser does not use a declared size it cannot see through; `inbounds` is not the cause: the same assembly
with every `inbounds` stripped from the IR).

| site | what it is | decision |
| --- | --- | --- |
| mdlFile.c `mdlFileFindListedCategory` `ids[10]`, loop to 20 | **retail overflow of its own frame**, EXPLOITED (104 vs 122 lines of asm with the array padded) | not fixable under MATCH (see below); Orpheus rows |
| mt_evtMain.c `FUN_00363030` `thresholds[3]`, loop to 4 | retail overflow (documented at the function: "reads one word past the three stored thresholds"), exploited (358 vs 369 lines) but only on the path that ends in `K_Assert(0xb21)` | kept |
| h_sndcom.c `sSfdCueTable[8]`, cues 8..15 used (12 UBSan locations) | **wrong dimension**, proven by retail's layout | **fixed** (d6c544bc0): 16 |
| _h_camp_comu.c `gCampScreenSprites[0x55]` | **wrong object**: 0x00833a50 + 4 * 0x55 = 0x00833ba4 = `gCampResources[13]` | **fixed** (d6f20e75f) |
| dtx.c `dtx_clnt[8]`, loops to 16 | **wrong dimension**, proven by retail's loops | **fixed** (6bd548cd2): 16 |
| mt_sceneFunc.c comuTable `data[143]` / `size[143]` | retail overrun, documented in the unit ("the 144th entry stores its resolved offset in size[0]") | kept; same layout in the port |
| mt_misc.c `EvtEffectEntry[8]`, 9th entry (6 UBSan locations) | retail memory bug (`mtMiscAppendEntry` appends a 9th entry to a 400-byte table: its tail overlaps `slots[]` and 12 bytes spill past the block; bug-classes.md 22b) | kept; same layout in the port |
| y_lmap.c `entry[5]` | documented in the struct: the sixth entry's value is at 0x70, its tail overlaps `slotCell[0]` | kept |
| kwlnTask.c `name[24]` | `while ((task->name[i] = name[i]) != '\0' && i < 24)` is retail's loop shape; a 24-character name writes `name[24]` | kept |
| k_dungeon.c / y_stparts.c / y_misc.c `dungeonCells[z - 1][x - 1]` etc. (82 locations) | the visible-cell lists read the neighbouring cells and the `Field` members around the 16 x 16 grid, as retail's load displacements do; a heap object, nothing to exploit | kept |
| mt_misc.c, mt_evtCustomEvent.c, mt_evtPMFileReader.c, mt_evtMain.c `primary->image + offset` (24) | `EvtMovieFile.image[0x10]` is the file's first bytes used as the base of the section offsets; heap object | kept |
| y_misc.c `work->tile[0][row * 0x10 + column]`, `tile[0][i]` | the 16 x 16 grid read as 256 linear slots; changing the spelling to `tile[row][column]` demotes `FUN_004281F0` (measured on the unit: MATCH -> MISMATCH) | kept |
| g_data.c `gPartyPcs + pcValue`, `DatEquipment[4]` at -1 / 4 | the biased party index (retail folds the bias into the load displacement, comment in the function), equipment slot arguments of -1 / 4 from the callers | kept, not examined further |
| `FUN_0036fa80`, `FUN_00386430`, `FUN_0038ca80`, `func_001fb560`, `bpTexSortVisibleNodes`, `FUN_00204480`, `func_00280da0` ... (the rest of the 28) | a count or an assert/guard bounds the loop; the padded-array experiment gives the same code (frame offsets only) where it was run (`func_001fb560`, `bpTexSortVisibleNodes`, `h_fileSetup.c`, `kwln.c`, `FUN_003760a0`) | kept |

## Fixed (three commits, each unit status-identical to the baseline)

1. **h_sndcom.c `sSfdCueTable[8]` -> `[16]`** (d6c544bc0). Retail's cue table is `D_00833650` (`func_0010da70`/`func_0010db60`/the lookups at 0x0010dae0: `sll $3,$4,1; addu $3,$3,$4; sll $2,$3,2`
   = index * 12), and `D_00833710`, where `sSfdDecodeSlots` starts, is exactly 16 entries (0xC0 bytes) later. The index is `sdkSndStartStream`'s stream argument; the port's UBSan runs met 8, 10, 11 and
   15. The twin in h_sfdply.c is a different object: its only use is `FUN_0051d5b0(D_008338B0, 0x20, 0)` (a work area handed to a library), `D_008338B0` is referenced by that one function in the
   executable's code. `config/static_twins_allowlist.txt` loses the `sSfdCueTable` line (the two are no longer one name, type and size: the gate says stale); `sSfdDecodeSlots` keeps its line with the reason.
2. **_h_camp_comu.c `gCampScreenSprites[0x55]` -> `gCampResources[13]`** (d6f20e75f; `case 0x1f` of `h_campDrawSocialEntry`, two uses). Same address (0x00833ba4), named by the object it belongs to
   (`gCampResources` is `MaestroBlobNode *[14]`, h_maestro.h).
3. **dtx.c `dtx_clnt[8]` -> `[16]`** (6bd548cd2). `func_00559d18` (0x00559d18): `addiu $17,$0,0xF` counting down to -1, stride 0x44 from `D_007A1160`; the lookup at 0x005596d4 tests `sltiu $5,$4,0x10`;
   the decomp's own loops (`DTX_Finish`, `func_0053d730`, `func_00559d18`) run `i < 16`.

**Tried and rejected:** `y_misc.c` `tile[0][row * 0x10 + column]` -> `tile[row][column]` (`FUN_004281F0` MATCH -> MISMATCH; the index-first/base-first addressing lever, matching-levers E.5).

## Not fixable under MATCH: mdlFile.c `mdlFileFindListedCategory`

Retail (0x0031bf00..0x0031bfb0): five word copies from `D_0069B190` (the ten ids 46, 96, 146, 196, 246, 346, 396, 446, 497, 998) to `$sp+0x20`, then
`for (i = 0; i < 0x14; i++) { if (id == *(u16 *)($sp + 0x20 + 2*i)) ... }` - the loop reads the frame behind the array: 0x34 (unused), 0x38 (`variant`), 0x3c (`category`), and the caller's frame from 0x40.
It is a retail bug with stack garbage as its data: for an id the list does not hold the result is "not found" unless such a word happens to equal the id. `u16 ids[20] = { ten, ... }` does not match (it
initialises forty bytes), and no plausible spelling places the neighbours. The decl stays, the doc comment of the function now says what the loop reads (comment only); the port needs real words behind
the ten (Orpheus: the row of `config/mirror_fixes_late.txt` that oracle2 wrote, `u16 ids[20]`; it first wrote the data-segment neighbours of the table, six zeros and `1201..1204` (`0069b1a4..0069b1bb`), which retail's frame does not
hold; bounds1 changed it to the ten ids and ten zero words). The id queries of 27 story routes (gdb breakpoint on `func_0031be80`, 1,816 calls, 1,750 of type 5, ids 1..60101) contain no id 0, none of 1201..1204 and none of
the ten listed ids, so the two tables agree on every query the game makes; for an id of 0 retail finds category 11, 12 or 13 (the unwritten pad word at `$sp+0x34`, then the zero `variant` word), the row 11.

## Evidence and tools

<worktree> (census tables, trap-IR lists, the padded-array experiment outputs); Orpheus `tools/p3/audit_bounds.py`, `tools/p3/audit_bounds_ast.py`,
`tools/p3/diffbuild/ubsan_bounds.py`, `config/bounds_ledger.tsv`, build target `p3_check_bounds`.

## Gates

Run on epyc-vps in the CI-recipe container (nice 19, 4 CPUs), the tip `ce0a36911` (+ this note). Baseline: the same container at `p3fes-complete` `677b5a9f5`, `build/base544.json`.

| gate | result |
| --- | --- |
| full `tools/verify.py` vs the baseline (`build/cmp_units.py`, by address) | 14,049 / 14,049 functions, **differences: []**; first-party 8,238 MATCH, 7 NONMATCHING of 8,245; 0 COMPILE_ERROR. Also on the first tip (three declaration commits only): `14049 14049 differences: []`; per unit: `h_sndcom.c` / `h_camp.c` / `dtx.c` / `mdlFile.c` status-identical |
| `reloc_audit.py --report ... --gate` | rc 0, 55,591 R_MIPS_26 relocations compared (2 skipped), 0 wrong call targets |
| `name_audit.py --gate`, `name_dupes.py --gate` | rc 0, rc 0 after the `static_twins_allowlist.txt` edit (the first run, before it, failed both with "1 stale line: sSfdCueTable": the two statics of that name are no longer one name, type and size) |
| `plausibility_audit.py --gate --callcast --unions --unions2 --puns --launder --pragmas --rwslots --argcast` | rc 0, every sub- |
| `return_audit.py`, `defuse_check.py`, `ninja protos lint literals data reloc defuse`, `proto_conflicts.py --gate --lint` | rc 0 each (first run, tip with the three declaration commits; no source of theirs changed afterwards) |
| `eol_check.py 677b5a9f5` | 5 changed files, 0 with a wrong line ending |
| `python -m pytest -q tests` | 1,203 passed, 4 skipped, 12 subtests passed (385.75 s); the first run had 1 failure, `test_the_tree_has_no_unlisted_duplicate_static_and_no_stale_line`, the stale allowlist line above |
| `configure.py --force-split && ninja` | loadable image `9203646d9aa48ff24eb4ba4b328b02df468a9483` OK, `SLUS_216.21` `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb` OK |
| `progress.py --check-dir progress --readme README.md` | passes: game code 99.79% (8,238 of 8,245 functions), whole executable 74.80% |

## Orpheus references

No code, config or tool of Orpheus `origin/main` (`bd4c1c8`) spells `gCampScreenSprites[0x55]`, `sSfdCueTable[8]`'s size or `dtx_clnt[8]` in a row that this branch changes
(`config/mirror_fixes*.txt` is keyed on exact text: none of its rows matches the three changed lines; `config/port_symbols_manual.txt` places `sSfdCueTable` at `0x008338B0` by name for both units
and `dtx_clnt` at `0x007A1160`, neither depends on the dimension). The three changes are declarations: the port's code for them is unchanged (asm of `DTX_Finish` / `func_00559d18` identical, `h_campDrawSocialEntry`
the same instructions with the other symbol), and the 32 routes of the story set run identical to a control (steps, flips, state lines, audio) with the three changes patched into the pinned decomp
(<worktree>). **Port-side finding for whoever bumps the pin:** `sSfdCueTable` is placed at `0x008338B0`, the h_sfdply.c object; h_sndcom.c's table is at
`0x00833650` in retail (see above), so the port's cue indices 8..15 reach `0x00833910..0x00833970`; the repair is a separate name and address for h_sndcom.c's table (not done).

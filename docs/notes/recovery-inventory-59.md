# Recovery inventory 59: w5-op: the reviewed readability-wave-5 names, fields, types and header comments for the opening / title (src/Main/OpEd), the memory card window (mc.c) and the nm list / sequence / command list / message window code (nmlist.c, nmSequence.c, nmCmdList.c)

from `p3fes-complete` `5a93b47022` =; `p3fes-complete` `1859e511a5` =, w5-camp, was merged before the final gates: see "The merge"). Input: <worktree> (w5rev-op's final answer on the batch's proposals: 209 function names in G01-G15, 11 parameter rows, the 4 wrong-existing
`nmMesWindow*` renames W01, 24 field rows + 1 header fix F01, 2 type renames T01, the data notes D01, 62 comments C01) and `w5rev-op.tsv` (reasons). One commit per group, in the list's order; nothing is merged or published. The units were verified, and the gates
ran, on epyc (`~/p3decomp/w5o`, podman image `localhost/p3decomp-ci`; scripts, plans and logs in <worktree>). Local edits happened in the worktree; `rename.py` and the field scanner ran on epyc and their files came back through git / tar.

| kind | rows in the list | applied |
| --- | ---: | ---: |
| function renames G01-G15 (nmlist 18, nmSequence 21, nmCmdList 45, mc 25, op_root 9, op_menu 7, op_logo 4, op_fade 6, op_wait 15, brp_seq 25, brp_persona 5, bp_select 8, ed_res 7, ed_sr 3, ed_scroll 11) | 209 | **209** (one with another spelling, below) |
| W01 wrong-existing `nmMesWindow*` renames (repo-wide) | 4 | **4** |
| parameter rows | 11 | **11** (+ the same names in every prototype line of the function) |
| F01 fields (22 + the 2 `DatSaveHeader` wrong-existing rows) | 24 | **24**, one commit, `McSaveSlot` and `DatSaveHeader` together |
| F01 comment fix (`NmMesWindow.openState`) | 1 | 1 |
| T01 type renames (`OpTailWork` / `OpTailPosition` -> `BpSelectWork` / `BpSelectPosition`, + the local `OpTailFrame` -> `BpSelectFrame`; `OpFadeSceneWork` -> `BrpRootWork`) | 2 | 2 (+ 1 local) |
| D01 data (the five raw views of the message window record, measured) | 1 measured row | applied; the rest stays (below) |
| C01 header comments | 62 | **62** |
| medium / low function rows, enums | 21 / 21 enum sets | not applied, by instruction |

Class of the new `config/name_sources.txt` lines: `inferred` (212: 208 of G01-G15 and the 4 of W01; the review's reason text, the process words dropped, the placeholders respelled with the final names) and one `debug-string` (`fclDestroyMessage`, the retail trace
string `"fclDestroyMessage\n"`, which `name_truth` confirms against the retail binary). No name is `p4-twin` or comes from a community table. `config/name_reviewed.txt` got 212 `right high w5rev-op` lines (all but `brpCreatePersonaGrowTasks`,
below, which the review did not judge in that spelling).

## Commits

| commit | group | what |
| --- | --- | --- |
| `d2e507c076` | G01 | nmlist.c: 18 names (`nmListNoop*Callback`, `nmListFindNodeByKey`, `nmListStepCursorForward` / `Backward`, `nmListSetCursor`, `nmCalcKeyHash`, `nmStepDone`, `nmSeqAllocContext` / `DefaultHandler` / `DestroyContext`, ...) |
| `8bae278ded` | G02 | nmSequence.c: 21 names (`nmSeq*` node sequence, `nmCmdListCreate` and the defaults / cursor helpers) + 3 parameter rows |
| `a79427ce1f` | G03 | nmCmdList.c: 45 names (`nmCmdList*`, `nmMesWindow*Current*`, `nmHelpMessageDraw*`, `nmQuatSlerp`, `fclDestroyMessage`) + 1 parameter row; `sfl_root.c` (below) |
| `0813185454` | G04 | mc.c: 25 names (`mcStartOperation`, `mcStep*Operation`, `mcUpdateWindowSequence`, the slot row draws, the message nodes) + 2 parameter rows |
| `1d6bd08088` .. `b6c4da5063` | G05-G08 | op_root.c 9, op_menu.c 7, op_logo.c 4, op_fade.c 6 |
| `fd103161dd` | G09 | op_wait.c: 15 names + the two mesh callbacks' parameter (`meshArgs`) |
| `7f1cad40c6` | G10 | brp_seq.c: 25 names (`brpSeq*`, `brpCreatePersonaGrowTasks`) |
| `7c32f31670` | G11 | brp_persona.c: 5 names + `brpPersonaOpen`'s two parameters |
| `95155dee3c` | G12 | bp_select.c: 8 names + `bpSelectSetPosition`'s parameter |
| `90c295fbed`, `e603ab21c1` | G13, G14 | ed_res.c 7, ed_sr.c 3 |
| `e0fa933e04` | G15 | ed_scroll.c: 11 names + `edScrollBuildRecord`'s parameters |
| `1a5e256cec` | W01 | `nmMesWindowCurrentAnim` -> `GetCurrentCursor`, `CurrentAnimFlag` -> `GetCurrentChoice`, `LatchAnimAux` -> `LatchChoice`, `SetCurrentFlag` -> `SetCurrentDefaultChoice` (80 occurrences in 18 files: Camp, Fcl, Battle, Yajima, brp_seq.c, `config/cflags.txt`'s measured note) |
| `9a70655194` | F01 | 24 fields (table below) + the header comments of every renamed declaration |
| `002ed504c9` | T01 | the type renames and their two header comments |
| `a063fa17d3` | D01 | `nmMesWindowOpenCurrent` writes `gFclMiscHandles[1].openState / paused / pendingChoiceRecord / defaultChoice / choice` |
| `e242c2d2ac` | C01 | 62 header comments |
| `71beb47668` | - | the 212 `name_reviewed.txt` lines |
| `e05c38c937` | - | readability ratchet fix (`BPE_VALUE_SLOT_RESULT`, below) |
| `c7e8ffaa9c` | - | readability baseline lowered |

## Differences from the list, skips, and what the gates made me do

1. **`brpRootCreatePersonaGrowTasks` is `brpCreatePersonaGrowTasks`** (00275440, G10). The list's name is rejected by the truth gate: `name_truth` finding `outlier 00275440 brpRootCreatePersonaGrowTasks: name claims brproot (brp_root.c) but is one of 1
   such name(s) in brp_seq.c`, and the baseline "may only shrink". The address lies between the two retail units (`retail_units.txt`: brp_seq.c 00272330-002753c0, brp_root.c 00275520-002757e0; the function's own strings are the two task names), so
   the unit prefix is the boundary batch's call; the family prefix `brp` says what is known. When the boundary batch moves the function into brp_root.c, `brpRootCreatePersonaGrowTasks` is the spelling to take (and the `BrpRootWork` comment in
   op_fade.h names the function). The comments of the list that quote the function (T01) were written with the applied spelling.
2. **`nmMesWindowSetCurrentValue` in `sfl_root.c` keeps `func_003c7c20`**. The first G03 run had 17 COMPILE_ERRORs in `src/Main/Battle/Result/sfl_root.c`: it declares `extern u32 func_003c7c20(s32, u32, u32);` next to the nmCmdList.h
   prototype (`void FUN_003c7c20(s32, s32, s32)` under another spelling), and the rename joined the two. Taking the header's prototype (dropping the extern) leaves 001f4750 MISMATCH 8 (retail loads the `u32` `minorId` argument in another order,
   E.6), and making the header `(s32, u32, u32)` instead breaks 001f5b20 in sfl_result.c (the s32 form is the measured one there). So the extern stays as the old spelling with a one-line comment (the same compromise as the Yajima batch's
   btlEffect.c); `bpe_main.c` and `br_root.c` already carried their own typed externs under the final name. `proto_conflicts_baseline.txt`: `nmMesWindowSetCurrentValue | 3` -> 2 (`--update`), `fclDestroyMessage | 5`,
   `nmMesWindowQueueCurrentChoice | 2`, `nmMesWindowRequestCurrentMessage | 1` took over the old `func_003c77a0 | 5`, `func_003c74e0 | 2`, `func_003c7430 | 1` lines (the retail-view declarations of the Fcl units are untouched: `void` /
   unprototyped).
3. **Readability ratchet**: the first `ninja readability` failed (`magic_site` 24,348 > 24,346, area Main/Battle/Cmd 1,221 > 1,219): merging the spellings of the setter made `bpe_main.c`'s two literal `2` slot arguments magic sites of the
   merged key. `#define BPE_VALUE_SLOT_RESULT 2` (the numbered text slot of the result; slots 0 and 1 are the persona names) at both calls; the unit stays status-identical. The baseline was then lowered (`fn_placeholder` 2,753 -> 2,580,
   `fn_ph_refs` 11,200 -> 9,756, `fn_addr_named` 320 -> 284, `fn_nocomment` 993 -> 931, `field_unk_touched` 477 -> 470, `data_placeholder` 353 -> 348, `data_ph_refs` 693 -> 688, `param_ph_def` 56 -> 54, `param_ph_proto` 378 -> 370,
   `magic_key` 1,627 -> 1,626, `prov_upstream_unreviewed` 1,209 -> 1,185).
4. **`fclDestroyMessage` (003c77a0)** is class `debug-string` (the retail trace macro prints `"[%s:%d]", "fclMisc.c", "fclDestroyMessage\n"` in the function); the code stays in nmCmdList.c (the retail unit is fclMisc.c: a boundary-batch
   move, recorded here, nothing moved). Its callers' declarations in the Fcl units keep the retail form `void FUN_...(void)` as `nmMesWindow.h` pins (only the spelling changed).
5. **Module-address names** (`opRoot00265030`, `opMenu0026a280`, `brpSeq00273980`, ...) went through `tools/rename.py` with `"old"` (their registry lines in `symbol_addrs.txt` / `symbols_recovered.txt` follow the new name; their `upstream-map` lines
   were replaced by `inferred` lines with the review's reason, as the list says).
6. **Parameters**: scoped to the function (marker to next marker; member accesses are never renamed) and applied to the prototype lines of the function in headers and local externs (`nmList.h`, the Fcl `FUN_003c5240` / `FUN_003c5a40` / `FUN_003c7c20`
   lines, `mc.h`, `op_fade_mid.h` with the three externs of `func_002769c0`, `ed_scroll.h`). `mcStartMessagePanels`'s `mode` became `leaving` (the list's `exit` would shadow libc). A comment between two markers that used the word `kind`
   was put back by hand (the scope covers the next function's header comment).
7. **Field scan**: the struct-scoped libclang scanner (`f1_scan.py`, 212 units x 2 arms) found 24 declarations and 113 uses in 13 files, and the apply rewrote exactly those (`F01.scan.json` in the scratch dir); the shared `NmMesWindow` reached
   `fclMisc.c` (`FclMiscHandleReset` / `fclMiscUpdateHandle`) and `fclShopMisc.c`. The comment columns of the renamed declarations were restored by hand (`realign.py`) and every declaration got a comment saying what the code does with it (values,
   writers, readers).
   Locals that keep an old word on purpose: `mcDrawSaveSlotRow`'s locals `locationA` / `locationB` (they read `fldMajor` / `fldMinor`), `nmCmdListPageDown`'s local `itemCount` (it reads `visibleRows`).
8. **D01**: measured with `nmCmdList.c`'s 62 rows: still MATCH. Not applied: 006a3e18 (rejected by the review), 006a3e30 / 007cd6f8 (deferred to the boundary move of 003c77a0), the medium data rows (`sNmItemMessageHandles`, `sLine0Fmt`, the dead
   `OP_F8*` macros).
9. **Not applied (by instruction)**: the 20 medium + 1 low function rows (003c4df0, 003c5c50, 003c5d40, 003c6f50, 003c8230, 003c82e0, 003c83b0, 0041eca0, 0041ef40, 0041ff50, 0026dc70, 00273c70, 00274030, 002741f0, 002743e0, 00274e90,
   00275370, 00276a80, 00276b10, 00276ba0, 00276c30), the four medium `brpPersonaSetState*` rows, every enum row (the enums batch; the `McMessageId` rows need the `MC_MSG_LOAD_PROMPT` evidence text fixed), and every itf-owned callee in the
   bodies (`frFont*`, `itfMesMng*`, the `FUN_003a....` spellings: a work branch renames them; the comments quote no itf-owned name). Comments of the medium functions are applied: they describe the body and spell no unapplied name
   (`func_00274030` in `brpSeqApplyReward`'s comment stays as written).
10. **Type slip noted, not fixed**: `mcIsSaveCompleted` (004204f0) reads a `McWindowWork` through a `(FclCombineWork*)` cast; the list asked for a later readability commit.
11. **Stale spellings left in comments outside the list**: `op_fade.h` still says `(func_00272330 initialises it)` / `(func_00276d10 initialises it)` for `brpSeqInit` / the param panel init, which have names the list did not touch (their callers' spelling).
12. **Merge notes**: a work branch renames the callees inside the nmCmdList.c / mc.c / brp_seq.c bodies and a work branch the camp code that calls `nmMesWindow*` / `frFontDrawTextEffect`; expect name-only conflicts in `include/nmCmdList.h`,
   `include/nmMesWindow.h`, `nmCmdList.c`, the Camp `_h_camp_*.c` files (W01 renames their `nmMesWindowCurrentAnimFlag` / `SetCurrentFlag` calls) and the tails of `config/name_sources.txt` / `symbols_recovered.txt` / `name_reviewed.txt`.

## The merge

`4d855dc8ec` merges `1859e511a5` ( = w5-camp). Conflicts: `src/Camp/_h_camp_comu.c`, `_h_camp_status.c`, `_h_camp_system.c` (their code with this batch's names: `nmHelpMessageDraw`, `nmMesWindowRequestCurrentMessage` /
`QueueCurrentChoice` / `SetCurrentDefaultChoice`; the camp batch's `h_camp*` names and `gCampComuRankMessageIds` kept), `config/name_sources.txt` and `name_reviewed.txt` (both tails kept, no duplicate name from the merge), `config/readability_baseline.json` and
`docs/readability.md` (theirs, then regenerated with `--update --write-docs`: `d433763921`). A scan for the old spellings of all 213 addresses and the old names over src / include / config after the merge found only the intended `func_003c7c20` view in
`sfl_root.c`. Final gates ran on `d433763921` against the baseline report (the link_report base is the code tree, `~/p3decomp/w5ib` `linked_report.base564.json`); the numbers in the table below are those of the first run on
`c7e8ffaa9c` against except where the row says.

## F01: the fields

| struct (file) | was | now | evidence in short |
| --- | --- | --- | --- |
| `NmObject` | `argA` / `argB` | `delayFrames` / `lingerFrames` | the delayed list counts `argA` down before a node runs; the finished list counts `argB` down before it is freed (callers pass `(0, 2)`) |
| `NmManager` | `itemCount` | `visibleRows` | the window size, not the node count (`nmCmdListGetVisibleCount`, `nmCmdListDrawItem`) |
| `NmMesWindow` (shared with the Fcl handles) | `string` / `flag` / `animFlag` | `pendingChoiceRecord` / `defaultChoice` / `choice` | the queued choice record opened once in `nmMesWindowUpdateCurrent` state 2 (the callee asserts a choice record); the entry the choice starts on; the latched cursor `nmMesWindowGetCurrentChoice` returns |
| `McSaveSlot` (mc.c) = `DatSaveHeader` (g_data_2.c) | `day`, `unk_02`, `mode`, `flag`, `locationA`, `locationB` / `persona`, `mode` | `days`, `time`, `difficulty`, `cycleCount`, `fldMajor`, `fldMinor` / `cycleCount`, `difficulty` | one 0x34-byte record in two views, one vocabulary: `datBuildSaveImage` writes 2 / 1 / 0 for `FLG_DIFFICULTY_HARD` / `EASY` / neither; the cycle count is `func_0017d7b0`, +1 in the New Game+ reset |
| `OpRootWork` (op_root.c) | `unk_0014` / `unk_001c` / `unk_452c` | `movieTask` / `fileSetupTask` / `dvdCheckTask` | the task each mode stores (`func_0010bc20`, the two file setup creators, `func_001938e0`) and waits on |
| `OpMenuWork` | `unk_91c` | `entranceFrame` | the 0..0x50 counter of the ENTRANCE flag (the 40-frame input lockout is the other counter, `OPMENU_INTRO`) |
| `OpMenuCursorRecord` | `unk_00` | `fadeFrame` | counted to 8, both cursor sprites' alpha = n / 8 |
| `OpLogoWork` | `unk_110` | `holdFrames` | phase 1 counts it, leaves at 0x4b or on a press |
| `BrpSeqWork` (op_fade_mid.h) | `skillTimer` / `exitTimer` / `evolveTimer` / `statTimer` | `skillStep` / `birthStep` / `changeStep` / `statStep` | each is `switch`ed on in its state (3 / 5 / 4 / 2) and set to the next case, nothing counts it per frame |

## Gates

The gates below ran first on the tip `c7e8ffaa9c` against the baseline report; the whole set was repeated after the merge on `d433763921` against the baseline report with the same results (verify `14049 14049 differences: []`, 8,238 MATCH / 7 NONMATCHING, reloc / name_audit / name_dupes / name_truth / return_audit / defuse / proto_conflicts / eol (91 changed files) / plausibility / ninja gates / readability / both checksums OK, link_report 213 name-only differences, progress unchanged, 1263 passed in 409.89s) (epyc, `~/p3decomp/w5o`; the logs are `build/g_*.log`, <worktree>*.sh`).

| gate | result |
| --- | --- |
| full `tools/verify.py` vs the baseline report | `first-party functions scanned: 8245`, `MATCH 8238 (99.9%)`, `NONMATCHING 7`, COMPILE_ERROR 0; `14049 14049 differences: []` (status-identical by address); the per-group runs of the touched units and includers were identical too (G01 3,670 rows / 54 units, G02 3,492 / 48, G03 3,856 / 59, G04 198 / 5, G05-G08 96 / 7, G09 27, G10 1,159 / 22, G11 1,159 / 22, G12 90, G13-G14 27, G15 20, W01 3,787 / 56, F01 4,024 / 72) |
| `reloc_audit --gate` | rc=0, "0 functions reference at least one call target that is not the address retail calls." |
| `name_audit --gate` (truth gate) | rc=0, "name truth gate: no finding beyond the baseline (16 on the debt list)" (the baseline is unchanged: 16 lines, `LSC_Create` is the only `witness`) |
| `name_dupes --gate` / `name_truth --gate` | rc=0 / rc=0, "every registered address has one name" |
| `return_audit --gate` | rc=0, "2907 finding(s): 152 hard (9 first-party, 143 third-party), 0 new, 0 allowlist/baseline problem(s)" |
| `defuse_check --gate` | rc=0, "conflicts: 0 \| sites: 0 \| allowed: 33 \| stale: 0" |
| `ninja protos lint literals data reloc defuse` | rc=0 (`decomp_lint: 562 files, 0 findings`) |
| `proto_conflicts --gate --lint` | rc=0 |
| `eol_check 5a93b47022` | "90 changed file(s); 0 with a wrong line ending" |
| `plausibility_audit --gate --callcast --unions --unions2 --puns --launder --pragmas --rwslots --argcast` | rc=0, every findings |
| `ninja readability` | rc=0, "readability gate: no count above the baseline" (after the `BPE_VALUE_SLOT_RESULT` fix and `--update --write-docs`) |
| `configure.py --force-split` + `ninja` | rc=0, `loadable image sha1: 9203646d9aa48ff24eb4ba4b328b02df468a9483  OK`, `SLUS_216.21 sha1: 3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb  OK`, `check config/checksum.sha1` ran |
| `link_report` vs the base build of `5a93b47022` (`~/p3decomp/w5ib`) | "258 candidate units: 258 eligible, 0 not linked; 9396 from C, 3797 from retail's bytes (3 of them matched functions demoted by the link checks)" on both sides; `linked_functions` 9396 / 9396, same addresses; scalar fields equal except `plan_sha1` (it hashes names); **213 entries differ, all in the `name` field** (209 + 4 renames) |
| `progress.py --check-dir progress` | "game code 99.79% (8,238 of 8,245 functions, 3,525,924 of 3,533,252 bytes), whole executable 74.80%" (unchanged) |
| `pytest -q tests` | 1263 passed, 4 skipped, 12 subtests passed in 394.96s |
| `gen_game_ids.py --check` | not run on epyc (it needs the ISO); the batch touches no game-id header |

## Orpheus references (`git grep -w` in Orpheus `origin/main` `ea37ff0`, excluding parked / p4 / decomp: <worktree>)

732 spellings searched: the old placeholders (`FUN_` / `func_`, both hex cases) of the 209 addresses, the old module-address names, the 4 W01 names, the 24 old field names, `OpTailWork` / `OpTailPosition` / `OpTailFrame` /
`OpFadeSceneWork` and the five `DAT_0095be9x` views. The generic field words (`day`, `flag`, `mode`, `string`, `persona`, `itemCount`, `unk_00`, `unk_02`) match unrelated code and are not counted. Real hits (43 spellings had any hit, 33 of them
specific):

- **text-keyed mirror fixes**: `config/mirror_fixes_late.txt:74` is keyed on the text `void FUN_001FF410(void)\n{\n    func_0027bae0;\n}` of `bp_root.c`; the decomp spells the call `bpSelectSetPosition;` now, so the row needs respelling when
  the submodule pin moves (the hook calls the position setter; `btlVoice.c` passes the position array). Lines `:164-167` (`src/nmSequence.c`, the four `nmNodeObject(node)->params[n]` calls) and `:184` (`src/nmCmdList.c`,
  `nmContextManager(ctx)->exitCallback;`) are keyed on source text this batch did not change; only their reason texts spell `FUN_003c57e0/5810/5840/5870` / `FUN_003c60f0` (now `nmSeqNodeOnCreate` / `OnDestroy` / `RunUpdate` /
  `RunDraw`, `nmCmdListOnDestroyItem`).
- **address- or name-keyed tables**: `config/port0_views.tsv:12` (`nmMesWindowCurrentAnimFlag`, W01), `:36-47` (twelve `FUN_003c5e20` ... `FUN_003c7d60` rows of `fclFacility.c`), `tools/p3/data/twinmap.tsv` (rows 4583-4597: the four W01 names;
  `opMenu0026dc20`, `opRoot00265e30`, `opWait0026ec50`, `brpSeq00273c00`), `tools/p3/data/override_map.tsv:90` (`func_003c7e50`), `tools/mipsdiff/sigs.txt` (`func_004215b0` / `func_00421650` / `func_00421700`, `nmMesWindowSetCurrentFlag`),
  `config/bounds_ledger.tsv:36` (`func_00272810`).
- **code and prose**: `src/platform/pad/input_script.c:1498 / 1504` (comments naming `opRoot00265030`, `opMenu0026dcc0`, `opWait0026ee30` / `ee80`), `tools/p3/routes/ui-title.route:2` and `docs/p3/INPUT-SCRIPTS.md:205` (`opRoot00265bb0`),
  `tools/p3/routes/story-ending.route:3 / 5` (`func_0027b460`, `func_004215b0`), `tools/p3/routes/velvet-fuse.route:3`, `docs/p3/bug-classes.md:142-147`, `docs/decomp_followups.md:633`, `docs/p3/M3-REPORT.md:427`, `docs/asm_worklist.md:126 / 128`.
- the old field names as fields: `tools/p3/oracle/fields.json` (`unk_00` x4, `unk_02` x2: other structs; no `argA` / `argB` / `unk_91c` / `unk_110` / `skillTimer` / `unk_0014` hit), the old type names and the five `DAT_0095be9x` spellings: **0 hits**.

## Appendix: the renames

### G01: nmlist.c (18 names)

| address | was | now |
| --- | --- | --- |
| 003c4400 | `FUN_003c4400` | `nmListNoopCreateCallback` |
| 003c4410 | `FUN_003c4410` | `nmListNoopDestroyCallback` |
| 003c4420 | `FUN_003c4420` | `nmListNoopCheckCallback` |
| 003c4650 | `FUN_003c4650` | `nmListAllocNodeWithId` |
| 003c4bf0 | `FUN_003c4bf0` | `nmListFindNodeByKey` |
| 003c4c80 | `FUN_003c4c80` | `nmListStepCursorForward` |
| 003c4d20 | `FUN_003c4d20` | `nmListStepCursorBackward` |
| 003c4dc0 | `FUN_003c4dc0` | `nmListResetCursorWalk` |
| 003c4de0 | `FUN_003c4de0` | `nmListSetCursor` |
| 003c4e50 | `FUN_003c4e50` | `nmListCursorToHead` |
| 003c4e60 | `FUN_003c4e60` | `nmListCursorToTail` |
| 003c4f30 | `FUN_003c4f30` | `nmListFreeNode` |
| 003c4f80 | `FUN_003c4f80` | `nmCalcKeyHash` |
| 003c50b0 | `FUN_003c50b0` | `nmListRebuildFromArray` |
| 003c5170 | `FUN_003c5170` | `nmStepDone` |
| 003c5180 | `FUN_003c5180` | `nmSeqAllocContext` |
| 003c5210 | `FUN_003c5210` | `nmSeqDefaultHandler` |
| 003c5220 | `FUN_003c5220` | `nmSeqDestroyContext` |

### G02: nmSequence.c (21 names)

| address | was | now |
| --- | --- | --- |
| 003c5240 | `FUN_003c5240` | `nmSeqCreateNode` |
| 003c53e0 | `FUN_003c53e0` | `nmSeqInsertNodeSorted` |
| 003c5460 | `FUN_003c5460` | `nmSeqGetExtra` |
| 003c5470 | `FUN_003c5470` | `nmSeqNodeGetWork` |
| 003c5480 | `FUN_003c5480` | `nmSeqNodeGetWorkSlot` |
| 003c5490 | `FUN_003c5490` | `nmSeqUpdate` |
| 003c5760 | `FUN_003c5760` | `nmSeqDraw` |
| 003c57e0 | `FUN_003c57e0` | `nmSeqNodeOnCreate` |
| 003c5810 | `FUN_003c5810` | `nmSeqNodeOnDestroy` |
| 003c5840 | `FUN_003c5840` | `nmSeqNodeRunUpdate` |
| 003c5870 | `FUN_003c5870` | `nmSeqNodeRunDraw` |
| 003c58a0 | `FUN_003c58a0` | `nmCmdListDefaultUpdateCallback` |
| 003c58b0 | `FUN_003c58b0` | `nmCmdListDefaultInputCallback` |
| 003c58c0 | `FUN_003c58c0` | `nmCmdListDefaultItemCallback` |
| 003c58d0 | `FUN_003c58d0` | `nmCmdListDefaultDrawCallback` |
| 003c58e0 | `FUN_003c58e0` | `nmCmdListDefaultExitCallback` |
| 003c58f0 | `FUN_003c58f0` | `nmCmdListCreate` |
| 003c5a20 | `FUN_003c5a20` | `nmCmdListDestroy` |
| 003c5a40 | `FUN_003c5a40` | `nmCmdListAddItem` |
| 003c5af0 | `FUN_003c5af0` | `nmCmdListCursorUp` |
| 003c5bb0 | `FUN_003c5bb0` | `nmCmdListCursorDown` |

### G03: nmCmdList.c (45 names)

| address | was | now |
| --- | --- | --- |
| 003c5e20 | `FUN_003c5e20` | `nmCmdListSetDrawCallback` |
| 003c5e80 | `FUN_003c5e80` | `nmCmdListSetUpdateCallback` |
| 003c5ee0 | `FUN_003c5ee0` | `nmCmdListSetItemCallback` |
| 003c5f40 | `FUN_003c5f40` | `nmCmdListSetExitCallback` |
| 003c5fa0 | `FUN_003c5fa0` | `nmCmdListRemoveItem` |
| 003c60c0 | `FUN_003c60c0` | `nmCmdListOnCreateItem` |
| 003c60f0 | `FUN_003c60f0` | `nmCmdListOnDestroyItem` |
| 003c6120 | `FUN_003c6120` | `nmCmdListDrawItem` |
| 003c6270 | `FUN_003c6270` | `nmCmdListUpdate` |
| 003c6380 | `FUN_003c6380` | `nmCmdListDraw` |
| 003c63f0 | `FUN_003c63f0` | `nmCmdListUpdateInput` |
| 003c6900 | `FUN_003c6900` | `nmCmdListApplyRequests` |
| 003c69d0 | `FUN_003c69d0` | `nmCmdListUpdateFade` |
| 003c6b70 | `FUN_003c6b70` | `nmCmdListUpdateScroll` |
| 003c6c50 | `FUN_003c6c50` | `nmCmdListGetConfirmed` |
| 003c6c80 | `FUN_003c6c80` | `nmCmdListIsCancelled` |
| 003c6ca0 | `FUN_003c6ca0` | `nmCmdListWasPagedDown` |
| 003c6cc0 | `FUN_003c6cc0` | `nmCmdListWasPagedUp` |
| 003c6ce0 | `FUN_003c6ce0` | `nmCmdListGetMovedDown` |
| 003c6d10 | `FUN_003c6d10` | `nmCmdListGetMovedUp` |
| 003c6d40 | `FUN_003c6d40` | `nmCmdListSetPosition` |
| 003c6d60 | `FUN_003c6d60` | `nmCmdListAddFlags` |
| 003c6d80 | `FUN_003c6d80` | `nmCmdListGetStatus` |
| 003c6e10 | `FUN_003c6e10` | `nmCmdListGetDisplayState` |
| 003c6ea0 | `FUN_003c6ea0` | `nmCmdListLockInput` |
| 003c6ec0 | `FUN_003c6ec0` | `nmCmdListUnlockInput` |
| 003c6ee0 | `FUN_003c6ee0` | `nmCmdListRequestOpen` |
| 003c6f10 | `FUN_003c6f10` | `nmCmdListRequestClose` |
| 003c6f80 | `FUN_003c6f80` | `nmCmdListGetVisibleCount` |
| 003c6fb0 | `FUN_003c6fb0` | `nmCmdListGetCursorRow` |
| 003c7000 | `FUN_003c7000` | `nmCmdListSortItems` |
| 003c7070 | `FUN_003c7070` | `nmQuatSlerp` |
| 003c7270 | `FUN_003c7270` | `nmMesWindowInitCurrent` |
| 003c7390 | `FUN_003c7390` | `nmMesWindowSetCurrentMesFlags` |
| 003c73e0 | `FUN_003c73e0` | `nmMesWindowClearCurrentMesFlags` |
| 003c7430 | `FUN_003c7430` | `nmMesWindowRequestCurrentMessage` |
| 003c74e0 | `FUN_003c74e0` | `nmMesWindowQueueCurrentChoice` |
| 003c77a0 | `FUN_003c77a0` | `fclDestroyMessage` |
| 003c7990 | `func_003c7990` | `nmMesWindowUpdateCurrent` |
| 003c7b90 | `FUN_003c7b90` | `nmMesWindowUpdateCurrentAndRelease` |
| 003c7c20 | `FUN_003c7c20` | `nmMesWindowSetCurrentValue` |
| 003c7d50 | `FUN_003c7d50` | `nmMesWindowGetCurrent` |
| 003c7d60 | `FUN_003c7d60` | `nmMesWindowGetHandle` |
| 003c7e20 | `FUN_003c7e20` | `nmHelpMessageDraw` |
| 003c7e50 | `FUN_003c7e50` | `nmHelpMessageDrawWithFlags` |

### G04: mc.c (25 names)

| address | was | now |
| --- | --- | --- |
| 0041cc70 | `FUN_0041cc70` | `mcStartOperation` |
| 0041cea0 | `FUN_0041cea0` | `mcStepCheckOperation` |
| 0041d120 | `FUN_0041d120` | `mcStepPrepareSlotOperation` |
| 0041d330 | `FUN_0041d330` | `mcStepSaveOperation` |
| 0041db20 | `FUN_0041db20` | `mcStepLoadOperation` |
| 0041e010 | `FUN_0041e010` | `mcUpdateWindowSequence` |
| 0041eb50 | `FUN_0041eb50` | `mcUpdateProcDrawTask` |
| 0041ec30 | `FUN_0041ec30` | `mcListUpdateCallback` |
| 0041ec60 | `FUN_0041ec60` | `mcListDrawNoop` |
| 0041ec70 | `FUN_0041ec70` | `mcIsCurrentSlotUsed` |
| 0041f370 | `FUN_0041f370` | `mcDrawSaveSlotRow` |
| 0041f940 | `FUN_0041f940` | `mcDrawSaveSlotRowCompact` |
| 0041fd90 | `FUN_0041fd90` | `mcDrawListItem` |
| 004202e0 | `FUN_004202e0` | `mcDestroyWindowResources` |
| 00420340 | `FUN_00420340` | `mcCreateProcTask` |
| 004204f0 | `func_004204f0` | `mcIsSaveCompleted` |
| 00420520 | `FUN_00420520` | `mcStartMessagePanels` |
| 00420a20 | `FUN_00420a20` | `mcDrawMessageText` |
| 00420da0 | `FUN_00420da0` | `mcDrawMessagePanel` |
| 00420f60 | `FUN_00420f60` | `mcOnDestroyMessageNode` |
| 00420fe0 | `FUN_00420fe0` | `mcStepMessageNode` |
| 004214e0 | `func_004214e0` | `mcCreateWndProcTask` |
| 004215b0 | `func_004215b0` | `mcShowMessage` |
| 00421650 | `func_00421650` | `mcCloseMessage` |
| 00421700 | `func_00421700` | `mcPollMessageAnswer` |

### G05: Main/OpEd/op_root.c (9 names)

| address | was | now |
| --- | --- | --- |
| 00265030 | `opRoot00265030` | `opRootUpdateMode` |
| 00265b30 | `opRoot00265b30` | `opRootStartLoadGame` |
| 00265bb0 | `opRoot00265bb0` | `opRootStartConfigMenu` |
| 00265dc0 | `opRoot00265dc0` | `opRootUpdateTask` |
| 00265e30 | `opRoot00265e30` | `opRootUpdateDrawTask` |
| 00265ef0 | `opRoot00265ef0` | `opRootDestroyTask` |
| 00265f80 | `opRoot00265f80` | `opRootRestartOpening` |
| 00266060 | `opRoot00266060` | `opRootEnterMainMenu` |
| 002660d0 | `opRoot002660d0` | `opRootEnterGameSelectMenu` |

### G06: Main/OpEd/op_menu.c (7 names)

| address | was | now |
| --- | --- | --- |
| 0026a280 | `opMenu0026a280` | `opMenuShutdown` |
| 0026a2c0 | `opMenu0026a2c0` | `opMenuUpdate` |
| 0026d430 | `opMenu0026d430` | `opMenuStart` |
| 0026da10 | `opMenu0026da10` | `opMenuStop` |
| 0026dbd0 | `opMenu0026dbd0` | `opMenuShowMainList` |
| 0026dc20 | `opMenu0026dc20` | `opMenuShowGameList` |
| 0026dcc0 | `opMenu0026dcc0` | `opMenuIsIntroPlaying` |

### G07: Main/OpEd/op_logo.c (4 names)

| address | was | now |
| --- | --- | --- |
| 00269d10 | `opLogo00269d10` | `opLogoShutdown` |
| 00269d50 | `opLogo00269d50` | `opLogoUpdate` |
| 00269f50 | `opLogo00269f50` | `opLogoDraw` |
| 0026a1e0 | `opLogo0026a1e0` | `opLogoIsRunning` |

### G08: Main/OpEd/op_fade.c (6 names)

| address | was | now |
| --- | --- | --- |
| 00271d70 | `func_00271d70` | `opFadeShutdown` |
| 00271db0 | `func_00271db0` | `opFadeStartIn` |
| 00271e10 | `func_00271e10` | `opFadeStartOut` |
| 00271e70 | `func_00271e70` | `opFadeIsRunning` |
| 00271ec0 | `func_00271ec0` | `opFadeUpdate` |
| 002720c0 | `func_002720c0` | `opFadeDraw` |

### G09: Main/OpEd/op_wait.c (15 names)

| address | was | now |
| --- | --- | --- |
| 0026dd60 | `opWait0026dd60` | `opWaitShutdown` |
| 0026ddc0 | `opWait0026ddc0` | `opWaitUpdate` |
| 0026e000 | `opWait0026e000` | `opWaitDraw` |
| 0026e780 | `opWait0026e780` | `opWaitStart` |
| 0026ebf0 | `opWait0026ebf0` | `opWaitStop` |
| 0026ec50 | `opWait0026ec50` | `opWaitBeginIntroTimer` |
| 0026eca0 | `opWait0026eca0` | `opWaitCreateMeshes` |
| 0026edb0 | `opWait0026edb0` | `opWaitBeginOutro` |
| 0026edd0 | `opWait0026edd0` | `opWaitStartOutroTimer` |
| 0026ee30 | `opWait0026ee30` | `opWaitIsTimerRunning` |
| 0026ee80 | `opWait0026ee80` | `opWaitIsIntroRunning` |
| 0026eed0 | `opWait0026eed0` | `opWaitUpdateQuads` |
| 00271230 | `func_00271230` | `opWaitMeshWarpVertex` |
| 002716d0 | `func_002716d0` | `opWaitMeshShadeVertex` |
| 00271c10 | `func_00271c10` | `opWaitSkipIntro` |

### G10: Main/OpEd/brp_seq.c (25 names)

| address | was | now |
| --- | --- | --- |
| 00272380 | `func_00272380` | `brpSeqShutdown` |
| 00272400 | `func_00272400` | `brpSeqStart` |
| 002727c0 | `func_002727c0` | `brpSeqIsRunning` |
| 00272810 | `func_00272810` | `brpSeqUpdate` |
| 002737a0 | `brpSeq002737a0` | `brpSeqDrawBirthScene` |
| 00273800 | `func_00273800` | `brpSeqNextStage` |
| 00273980 | `brpSeq00273980` | `brpSeqFinish` |
| 00273a10 | `func_00273a10` | `brpSeqApplyReward` |
| 00273b30 | `func_00273b30` | `brpSeqStartStatGains` |
| 00273c00 | `brpSeq00273c00` | `brpSeqStartSkillLearn` |
| 00273d50 | `func_00273d50` | `brpSeqStartSkillChangePrompt` |
| 00273e10 | `brpSeq00273e10` | `brpSeqStartSkillForgetPrompt` |
| 00273e90 | `func_00273e90` | `brpSeqCommitSkillList` |
| 00274100 | `func_00274100` | `brpSeqFinishSkillLearn` |
| 002743a0 | `func_002743a0` | `brpSeqCommitSkillListChecked` |
| 00274590 | `func_00274590` | `brpSeqRollSkillChange` |
| 00274c00 | `func_00274c00` | `brpSeqUpdateParamPanel` |
| 00274d40 | `func_00274d40` | `brpSeqHasUpcomingSkill` |
| 00274d90 | `func_00274d90` | `brpSeqGetUpcomingSkillId` |
| 00274e10 | `func_00274e10` | `brpSeqGetUpcomingSkillLevel` |
| 00274f00 | `func_00274f00` | `brpSeqCountSkillsToLearn` |
| 00275050 | `func_00275050` | `brpSeqGetLearnEntry` |
| 002751e0 | `func_002751e0` | `brpSeqCountUpcomingSkills` |
| 002753c0 | `func_002753c0` | `brpSeqStartLevelUpMessage` |
| 00275440 | `func_00275440` | `brpCreatePersonaGrowTasks` |

### G11: Main/OpEd/brp_persona.c (5 names)

| address | was | now |
| --- | --- | --- |
| 00276910 | `func_00276910` | `brpPersonaInit` |
| 00276920 | `func_00276920` | `brpPersonaShutdown` |
| 00276930 | `func_00276930` | `brpPersonaUpdate` |
| 002769c0 | `func_002769c0` | `brpPersonaOpen` |
| 00276cc0 | `func_00276cc0` | `brpPersonaIsLoading` |

### G12: Main/OpEd/bp_select.c (8 names)

| address | was | now |
| --- | --- | --- |
| 0027b5b0 | `func_0027b5b0` | `bpSelectInit` |
| 0027b5d0 | `func_0027b5d0` | `bpSelectShutdown` |
| 0027b610 | `func_0027b610` | `bpSelectUpdate` |
| 0027b6c0 | `func_0027b6c0` | `bpSelectUpdateQuad` |
| 0027b880 | `func_0027b880` | `bpSelectDraw` |
| 0027b9f0 | `func_0027b9f0` | `bpSelectShow` |
| 0027ba90 | `func_0027ba90` | `bpSelectHide` |
| 0027bae0 | `func_0027bae0` | `bpSelectSetPosition` |

### G13: Main/OpEd/ed_res.c (7 names)

| address | was | now |
| --- | --- | --- |
| 0027ac60 | `func_0027ac60` | `edResInit` |
| 0027ac80 | `func_0027ac80` | `edResShutdown` |
| 0027ace0 | `func_0027ace0` | `edResUpdate` |
| 0027ae90 | `func_0027ae90` | `edResRequest` |
| 0027af80 | `func_0027af80` | `edResCheckRequest` |
| 0027afd0 | `func_0027afd0` | `edResDestroy` |
| 0027b070 | `func_0027b070` | `edResGetStream` |

### G14: Main/OpEd/ed_sr.c (3 names)

| address | was | now |
| --- | --- | --- |
| 0027b0b0 | `func_0027b0b0` | `edSrUpdate` |
| 0027b200 | `func_0027b200` | `edSrStartCredits` |
| 0027b460 | `func_0027b460` | `edSrRunCredits` |

### G15: Main/OpEd/ed_scroll.c (11 names)

| address | was | now |
| --- | --- | --- |
| 00279bf0 | `func_00279bf0` | `edScrollShutdown` |
| 00279c90 | `func_00279c90` | `edScrollStart` |
| 00279d10 | `func_00279d10` | `edScrollIsRunning` |
| 00279d60 | `func_00279d60` | `edScrollUpdate` |
| 0027a3b0 | `func_0027a3b0` | `edScrollDraw` |
| 0027a4a0 | `func_0027a4a0` | `edScrollAllocRecord` |
| 0027a5d0 | `func_0027a5d0` | `edScrollUpdateRecords` |
| 0027a6a0 | `func_0027a6a0` | `edScrollBuildRecord` |
| 0027aaa0 | `func_0027aaa0` | `edScrollPeekCommand` |
| 0027ab10 | `func_0027ab10` | `edScrollPeekCommandArg` |
| 0027ab80 | `func_0027ab80` | `edScrollAdvanceStream` |

### W01: nmMesWindow choice functions (wrong-existing) (4 names)

| address | was | now |
| --- | --- | --- |
| 003c7560 | `nmMesWindowSetCurrentFlag` | `nmMesWindowSetCurrentDefaultChoice` |
| 003c75b0 | `nmMesWindowCurrentAnim` | `nmMesWindowGetCurrentCursor` |
| 003c7610 | `nmMesWindowCurrentAnimFlag` | `nmMesWindowGetCurrentChoice` |
| 003c78d0 | `nmMesWindowLatchAnimAux` | `nmMesWindowLatchChoice` |


# Recovery inventory 52: boundary-1: functions in the wrong source file, and the names that waited for it

(from p3fes-complete `5a63df4bae`). Source moves and cuts, new units, the renames the moves unblocked, the truth baseline
shrunk from 77 to 16 findings. Every code change is status-identical: the full `verify.py` of the final tip against `build/merged556`-equivalent (`build/base556.json`, run
on epyc from the tip) differs in **no row** (14,049 rows; MATCH 8,238, NONMATCHING 7, 0 COMPILE_ERROR), the linked image is byte-identical, the same 9,396
functions are linked from C at the same addresses (compared by address after every batch), 3 matched functions stay demoted. Plan and per-move evidence: <worktree>
(copy: <worktree>).

## What a move can and cannot change (docs/linking.md)

A function's source file only decides which object it is compiled in. Retail's bytes stay in the image and the link places every run by retail address, so the checksum
cannot move; what can move is the compile context (a MATCH can turn into a mismatch or a compile error), the unit list (a new file is a new unit) and the set of functions linked
from C. After every batch: `verify.py` of the touched units against (status-identical), `configure.py` + `ninja` (both checksums OK), `link_report.py` (functions of eligible
units unchanged), and the linked-function lists compared **by address** (`build/linked_report.json`: the same 9,396 addresses; only the file of the moved functions differs).
Inside the `fclFacility.c` unity a move is a text move inside one compile unit.

Evidence order for every row: (1) the function's own assert / `__FILE__` literal, (2) the first and last user of a unit's literal (`python tools/retail_evidence.py --units`; a function
between two users of one literal is in that unit), (3) `tools/tu_pools.py` shared-literal spans, (4) a global only one unit defines that the function stores or reads, (5) retail
address order (the function sits within `0x180` bytes of the next unit's first function): (4)/(5) are marked "convention".

## Commits (in order)

| commit | what |
| --- | --- |
| B1 | 15 unit-start functions move to the file of the unit they initialise (table below) |
| B2 | `H_Malloc_Init`, `K_Clump_AddMaterialNode`, `FUN_003c23f0` |
| B3 | Fcl unity parts: bank-manager head (13) fclMisc.c -> fclBankManager.c, shop entry points (19) fclCombineList.c -> fclShop.c |
| B4 | **new unit `src/nmlist.c`** (30 functions) cut out of `comuData.c` |
| B5 | `btlPacketFindWaitingByUid` -> btlPacket.c, `btlActionCreateWithUnit` -> btlAction.c (convention) |
| B6 | `kwlnRootDestroy3DDrawTask` kwlnRoot.c -> k_spipe.c |
| N1 | names that waited: `bppPanelInit`, `bpRushInit`, `bpRushShutdown`, `comuSasoiIsLinkBlackedOut` (+ `gcPose00251010/30`) |
| N2 | 41 prefix corrections (`bpTex*` -> `sflCard*` ...) + 3 static helpers |
| B7 | `bpDialogInit` sfl_count.c -> bp_dialog.c (exposed by B1) |
| N2c / N2d | the typed per-call aliases the renames merged unified; `PANEL_TILE_MESH_TURNED` |
| N3 / N4 | `K_SPipe_Create/Destroy3DDrwTask`, `fclPanelStreamStartShopPartyListPanel` |
| B8 | **fusion effect player cut out of `y_misc.c`** into `src/Event/Fcl/fclCombineEffect.c` (61 functions) |
| B10 | **new unit `src/comuFunction.c`** (40) cut out of `mt_sceneFunc.c` |
| B11 | **new unit `src/itfPanel.c`** (104) cut out of `itfMesManager.c` |
| B12 | **new unit `src/Graphics/Effect/eff_after.c`** (14) cut out of `k_vpad.c` |
| B13 | **new units `src/h_chkmem.c` (7) and `src/h_chrdsp.c` (11)** cut out of `h_dbprt.c` (+ `H_ChkMem_RwFreeRaw` from h_pad.c) |
| B14 | 22 more unit-start functions (16 moves; 45 functions in all with B1/B2/B5/B6/B7/B15: table below) found by a scan |
| B8b, B11b, B12b/c, B13b | line endings of the replaced stub; the dead extern the cut left; the proto gates kept at or below (below) |
| B15 / B16 | `sflCardInit` typed and moved; the cut units share their common record types in headers (`eff_afterTypes.h`, `itfPanelTypes.h`) |
| B17 | `btlAIScript.c` and `btlAICommand.c` (and their headers) swap names with `git mv`; 3 tail functions move |
| baseline | `config/name_truth_baseline.txt` 77 -> 16 findings; docs |

Candidate units 251 -> 258, all eligible (`link_report`: "258 candidate units: 258 eligible, 0 not linked", 9,396 from C, 3,797 from retail's bytes, 3 demoted: unchanged).

## B1/B2/B5/B6/B7/B14/B15: unit-start functions (45)

A retail unit starts with an init / shutdown pair that has no assert, so the file split put it at the end of the previous unit's file. Each stores the work
global (`gXxxWork`) that only the next unit's functions use. All verified status-identical in the touched files (B1: 408 functions of 20 files).

| address | function | from -> to | evidence |
| --- | --- | --- | --- |
| 0020ed50 | `bppMainInit` | sfl_res.c -> bpp_main.c | stores `gBppMainWork` (bpp_main.h; 32 uses in bpp_main.c); 0x20 before `bppMainEnable` |
| 0020fe20 | `bsaMain0020fe20` | bpp_main.c -> bsa_main.c | `BsaWork` argument; 0x10 before the first bsa_main.c literal user |
| 0022c720 | `bppPanelInit` (was `func_0022c720`) | bcm_panel.c -> bpp_panel.c | `BppPanelWork`; 0x130 before `bppPanelDestroy` (first literal user) |
| 00234820 | `brPanelInit` | br_res.c -> br_panel.c | stores `gBrPanelWork` |
| 0023d7a0 | `sflPanelInit` | sfl_ground.c -> sfl_panel.c | stores `gSflPanelWork`; sfl_panel.c's own comment says it "begins at 0x0023D7A0" |
| 0024da00 | `gcPoseInit` | sfl_camera.c -> gc_pose.c | stores `gGcPoseManager` |
| 00251050 | `bpTutInit` | gc_pose.c -> bp_tut.c | stores `gBpTutWork` |
| 00259610/30 | `sflScriptInit/ClearWork` | sfl_card.c -> sfl_script.c | `gSflScriptWork` (28 uses in sfl_script.c) |
| 0025a110/20 | `sflCursorInit/Shutdown` | sfl_script.c -> sfl_cursor.c | `gSflCursorWork` |
| 0025b4a0 | `sflCountInit` | sfl_cursor.c -> sfl_count.c | `gSflCountWork` |
| 0025bdf0 | `bpDialogInit` | sfl_count.c -> bp_dialog.c | `gBpDialogWork`; 0x10 before `bpDialogShutdown` (B7: the outlier check only counted it after B1 gave sfl_count.c enough named functions) |
| 0025cf00/10 | `bpRushInit/Shutdown` (were `FUN_0025cf00/10`) | bp_dialog.c -> bp_rush.c | `gBpRushWork`; `bpRootCreateTasks` passes `&workData->dialog` |
| 00271cd0 | `opFadeInit` | op_wait.c -> op_fade.c | `gOpFadeWork` (20 uses in op_fade.c) |
| 0021b650/60 | `bseInit/bseShutdown` | gc_res.c -> bse_main.c | (B14) `gBseMainWork` (12 uses in bse_main.c); the pair's neighbour `bseRequestSelection` is in bse_main.c |
| 0021b920 | `bpResInit` | bse_main.c -> bp_res.c | (B14) `gBpResWork` (35 uses in bp_res.c) |
| 00242c40 | `bpcInit` | bi_main.c -> bpc_main.c | (B14) `gBpcWork` (36 uses); `bpcShutdown` is already in bpc_main.c |
| 00248490 | `bpmInit` | bpc_main.c -> bpm_main.c | (B14) `sBpc324` is bpm_main.c's static (20 uses) |
| 00249240 | `bpeInit` | bpm_main.c -> bpe_main.c | (B14) `gBpeWork` |
| 0024a6c0/d0 | `basInit/basShutdown` | bp_list.c -> bas_main.c | (B14) `gBasMainWork` |
| 0024ba30 | `brpRes0024ba30` | brp_birth.c -> brp_res.c | (B14) `gBrpResWork` (18 uses) |
| 0024c100 | `FUN_0024c100` | brp_res.c -> bai_main.c | (B14) `gBaiEffectWork` |
| 00251a70 | `bpTutaInit` | bp_tut.c -> bp_tuta.c | (B14) `gBpTutaWork` |
| 00251f20/30 | `bpoInit/bpoShutdown` | bp_tuta.c -> bpo_main.c | (B14) `gBpoMainWork` |
| 00252e60/80 | `bpdInit/bpdShutdown` | bpo_main.c -> bpd_main.c | (B14) `gBpdMainWork` |
| 00275a70/80 | `brLvpnlInit` + `func_00275a80` | brp_root.c -> br_lvpnl.c | (B14) `gBrLvpnlWork` |
| 00276910/20 | `func_00276910/20` | br_lvpnl.c -> brp_persona.c | (B14) `gBrpPersonaWork` |
| 00276d10 | `func_00276d10` | brp_persona.c -> brp_param.c | (B14) `gBrpParamWork` (42 uses) |
| 0027ac60 | `func_0027ac60` | ed_scroll.c -> ed_res.c | (B14) `gEdResWork` |
| 0027b5b0 | `func_0027b5b0` | ed_sr.c -> bp_select.c | (B14) `gBpSelectWork` |
| 001919c0 | `H_Malloc_Init` | h_memcard.c -> h_malloc.c | stores the four globals h_malloc.c defines; `H_Free`/`H_Malloc` follow |
| 001a8920 | `K_Clump_AddMaterialNode` | k_fldFrame.c -> k_clump.c | `K_Assert("k_clump.c", 0x3eb)` is the first user of that literal |
| 003c23f0 | `comuSasoiIsLinkBlackedOut` (was `FUN_003c23f0`) | comuTimerSequence.c -> comuSasoi.c | 0x180 below comuSasoi.c's first function; only caller `FUN_003c28a0`; with its measured pragma block |
| 00199410 | `K_SPipe_Destroy3DDrwTask` (was `kwlnRootDestroy3DDrawTask`) | kwlnRoot.c -> k_spipe.c | clears `gDraw3DTask` (k_spipe.c's global) and is the destroy callback of k_spipe.c's creator |
| 0027e310 | `btlPacketFindWaitingByUid` | battle.c -> btlPacket.c | convention: same `packetLists`, directly before btlPacket.c's first function |
| 00289650 | `btlActionCreateWithUnit` | btlUnit.c -> btlAction.c | convention; `btlActionEnableUpdate` gets its prototype in btlAction.h |

## Cuts: new units (retail `__FILE__` units that sat inside a merged file)

Method (scratch tools in <worktree>: `mv.py`, `cutunit.py`, `prune_src.py`): the new file gets the source file's include list **in its original order**, the file-scope
declarations/statics/typedefs the moved functions use (found by identifier, transitively), prototypes of the old file's functions the new ones call, then the functions; what only
the moved functions used leaves the old file. What cost a match when forgotten, found by verify: (a) the include order (y_misc.c: five includes that follow its first declarations
matter, with all includes first eight functions stopped matching), (b) a `#pragma opt_loop_invariants on` that stood far above the first moved function and is reset behind it
(itfPanel.c, h_chrdsp.c), (c) `#pragma pack(2)` around a record type (eff_after.c), (d) calls of functions defined earlier in the same merged unit (prototypes), (e) K&R parameter lists
fool a statement splitter (masked), (f) `-inline`/pragma state per file (none needed).

| unit | functions | range | literal evidence | verify | notes |
| --- | ---: | --- | --- | --- | --- |
| `src/nmlist.c` | 30 | 3c4400-3c5220 | `nmlist.c` users 3c4430..3c4bf0; 3 no-op defaults; list operations up to nmSequence.c | 38/38 | `FUN_003c43f0` (text accessor) stays; `fnptr_cast_allowlist` row re-keyed |
| `src/Event/Fcl/fclCombineEffect.c` | 61 | 417160-41c180 | `fclCombineEffect.c` users 417160..41bc90 + its mesh/panel helpers | 228/228 | replaces the declaration-only stub; y_misc.c is one run; argcast rows + 2 evidence comments re-keyed; 68 declarations leave y_misc.c |
| `src/comuFunction.c` | 40 | 3bd280-3bf610 | `comuFunction.c` users 3bdbd0..3bee80; starts at the comuPack loader | 97/97 | the six date helpers 3bf130..3bf610 follow by convention |
| `src/itfPanel.c` | 104 | 3a87d0-3ae360 | `itfPanel.c` users 3a87d0..3ab2a0 | 213/213 | the 57 after it up to frTagTable.c follow by convention |
| `src/Graphics/Effect/eff_after.c` | 14 | 1e7f90-1ecec0 | `eff_after.c` users | 80/80 | only the anchored run; 14 after and 52 before stay; `name_dupes`/`argcast` rows re-keyed |
| `src/h_chkmem.c` | 7 | 103d00-104280 | `h_chkmem.c` first user 103da0; `H_ChkMem_RwFreeRaw` (103d00) was the tail of h_pad.c | 39/39 (h_pad.c, h_dbprt.c and both new units) | `h_dbprt.c` keeps the `H_Dbprt_*` code (no literal of its own) |
| `src/h_chrdsp.c` | 11 | 105800-106ff0 | `h_chrdsp.c` first user 1059b0 (Init/Main before it by name) | 39/39 | `argcast`/`launder` rows re-keyed (h_chkmem.c); the pragma in front of `H_Chrdsp_Init` is written out |

Fcl unity (no compile-context change): `fclBankManagerCreate` (3cf120) .. `fclBankManagerUpdateSlots` (3cfb50), 13 functions with their static helpers, fclMisc.c ->
fclBankManager.c (the `fclBankManager.c` literal is first used at 3cf160, the last `fclMisc.c` user is 3cea50); `fclShopStart` (3e0700) .. `FUN_003e6d70`, 19 functions, fclCombineList.c -> fclShop.c
(`fclShop.c` literal users 3e0950..3ebb90 = 12, plus the 7 `fclShop*` entry points before them). Verified on the whole unity (895 functions).

## Names

* **N1 (waited for the move)**: `bppPanelInit` (0022c720), `bpRushInit` (0025cf00), `bpRushShutdown` (0025cf10) (w1rev-cmd, HIGH, "unit-boundary"), `comuSasoiIsLinkBlackedOut` (003c23f0; w3rev-cal HIGH,
  comuTable.bin section 0x68, 819 rows): applied with `tools/rename.py`, provenance lines in `config/name_sources.txt` (class inferred, reason = what the code does + where it sits).
  `gcPose00251010/30`: the two `bpTut*` names of functions that take a `GcPoseController` and lie in gc_pose.c's range (they were the other two outliers of that boundary).
  **Not applied: `btlAICommandCollectSideUnits` (002c0f40)**: it would still sit in `btlEffect.c` (no retail anchor lets it move, see below) and add a truth-baseline line.
* **N2 (41 prefix corrections of `unit` findings)**: the name claimed the stem of one retail unit, the code is in another. `bpTex*` (25) -> `sflCard*`: the code is inside the retail `sfl_card.c`
  unit (253560..2595c0) and works on `SflCardNode`; **the namerev1 review had already proposed exactly these 25 names** (`wrong -> sflCardX` in `config/name_reviewed.txt`; the ledger rows become `right`).
  `sflRes*` (9) -> `pscModel*` (the family of the unit's other functions, gc_model.c 20b250..20d770); `fclCombine003cf...` (5) -> `fclBankManager003cf...` (address-spelled placeholders keep the
  address, only the module word is corrected); `sflResult001f9d70` -> `brf001f9d70` (its own K_ASSERT carries the br_friend.c literal); `brPersonaGetPortraitFrame` -> `brHeroGetPortraitFrame` (it is the last user of
  the br_hero.c literal); `fclShopPartyListStartPanel` -> `fclPanelStreamStartShopPartyListPanel` (it sits in the panel-stream group before the first fclShop.c literal user, and 11 callers are in the shop);
  `kwlnRootCreate3DDrawTask`/`kwlnRootDestroy3DDrawTask` -> `K_SPipe_Create3DDrwTask`/`K_SPipe_Destroy3DDrwTask` (first literal user of k_spipe.c; the unit's other tasks are `K_SPipe_*3DDrw*`).
  `tools/rename.py` rewrites every spelling of an address: it joined two declarations of one function in two places (an `extern ... sflCardUpdateNode(void*)` beside the definition in sfl_card.c, and an
  `extern pscModelDrawIndexedMesh(PanelTileMesh*, RwMatrix*)` beside the raw `(u32*, const f32*)` definition in gc_model.c): the first is the real prototype now, the second function is typed to its
  call site's view (struct copy of the matrix instead of the word loop, `PANEL_TILE_MESH_TURNED` for the flag bit), both still MATCH. **Lesson**: dry-run a prefix rename in a unit that declares the address with a
  typed alias and look for a second declaration of the new name.
* Truth baseline: 77 -> **16** findings (42 `unit` and 19 `outlier` lines pruned): `unit` 0, `outlier` 11, `role` 1, `p4-weak` 1, `reason` 2, `witness` 1 (the P4 checks are skipped in the container: the P4
  checkout is not there). Two new `outlier` findings that the first gate run printed were fixed, not baselined: `bpDialogInit` (moved, B7) and `fclShopPartyListStartPanel` (renamed).
* `name_reviewed.txt`: the 25 `namerev1 wrong -> <same name>` rows become `right medium namerev1`; the stale honesty-1 `partly` row of `sflCardBuildPosition` goes.

## B17: `btlAIScript.c` and `btlAICommand.c` swap names (owner-approved `git mv`)

Evidence (docs/tu_split.md section 7, which already proved the two halves are not one unit, plus the literals and the compile test):

* the retail `btlAICommand.c` literal (0x696f88) has 62 users, `0x2c2b20..0x2c5fc0`: they were in **`src/Battle/btlAIScript.c`**; the retail `btlAIScript.c` literal (0x697720) is first used by `0x2d0a30`, which sat at the
  end of that same file;
* the file named `btlAICommand.c` (`0x2c6300..0x2d09d0`) has no `btlAICommand.c` literal user, is inside the shared-literal span `0x2c70d0..0x2d0af0` whose top is the `btlAIScript.c` literal, and 218 of its 219 functions are script
  bindings (`scrGetIntPara` / `scrSetIntReturnVal` / `scrGetUnkF0`), like the three `btlAIScript.c` functions; the first file has 2 of 62;
* the two halves do not compile as one unit (one function stops matching).

Done: `git mv` of the two `.c` files and the two headers through a temporary name (header guards swapped, every `#include` of the two headers swapped so each includer pulls the same declarations as before),
the three functions `func_002d0a30`, `func_002d0ac0`, `func_002d0af0` (and their declarations) moved to the end of the new `btlAIScript.c`, `argcast_allowlist` (7 rows) and the `btlAICommandNomalCheck` view in
`retail_view_allowlist` re-keyed by address range, the two `readability_baseline.json` unit rows swapped, the header path in `tools/enum_sites.py` / `gen_game_ids.py` comments, docs. Status-identical (730 functions of the six
units that include the headers), 258 candidate units, all eligible, same 9,396 addresses linked, both checksums OK. **Not done**: the names of the second half's functions (`btlAICommandScriptQuery*`,
`btlAICommandSideIdQuery*`, ... 200+ of them) still say `btlAICommand`; and Orpheus keys rows by these file names (`config/mirror_*`, `function_state.tsv`: rows of the 62 functions and the 222 functions swap files).

## What the cuts cost in the other gates (and how it was kept at or below)

* **`proto_conflicts` (sites may only fall)**: eff_after.c and k_vpad.c need the same three typed declarations (`func_00493210/230/710`, per-unit retail views). Two units each carrying them
  would add a disagreeing site per function, and putting them in a header makes that header the *reference* signature (flips which sites disagree: 3 > 2). They live once in
  `src/Graphics/Effect/eff_after_geometry.inc`, included by both units (a non-header: the reference stays the most common signature, the two units count as the one site the merged unit was).
  The `gcResRequestPersonaCardTexture` retail view follows the fusion code into fclCombineEffect.c (`retail_view_allowlist.txt`).
* **`protos_lint` (calls with no prototype, per unit)**: 117 -> **101**. `func_001eb920` (moved, still called by k_vpad.c) has its prototype in `include/Graphics/Effect/eff_after.h`;
  h_chkmem.c declares its two SDK calls like h_malloc.c / h_pad.c do; itfMesManager.c 4 -> 2 and itfPanel.c 2 (the two undeclared calls travelled with the moved functions: the only baseline
  line that moved up, its counterpart went down); the lines of units that lost their undeclared calls go (sfl_card.c, sfl_script.c, y_misc.c, h_dbprt.c, h_pad.c). Three **dead prototypes** the
  cuts left (`effAfterRunCommands`, `func_001ed0f0`, `func_00520748`) were deleted (the dead-prototype gate), and the dead extern `DAT_006a2080` in itfMesManager.c.
* **`readability` ratchet**: totals did not rise (one `magic_key` did: the typed `pscModelDrawIndexedMesh` tested `flags & 1`, now `PANEL_TILE_MESH_TURNED`). The *area* counts moved with the code:
  `area_of` is the directory of the unit, so a cut into another directory (eff_after.c: Kosaka -> Graphics/Effect, comuFunction.c: Scene -> top, fclCombineEffect.c: Yajima -> Event/Fcl) and the
  moves between Main/Battle/Cmd, Result, Social and OpEd raise the target area and lower the source area by the same amount. `--update` refuses to raise an area, so the baseline was re-based by a
  relocation-aware script (<worktree>: totals only ever lowered; an area may rise only where the same category fell elsewhere by at least as much; it asserts both).
  Creating the new unit in the source file's own directory would have avoided the area moves (a miss of mine: `eff_after.c`, `comuFunction.c` and `fclCombineEffect.c` went where their retail names suggest); by the time the gate showed it the owner's stop order (no moving files) was in force, so they stay.
* `name_dupes_allowlist` (1 row), `argcast_allowlist` (9 rows), `launder_allowlist` (1), `fnptr_cast_allowlist` (1), `wide_sig_allowlist` (1), `retail_view_allowlist` (1): re-keyed to the file the function lives in now.
* `eol_check`: the declaration-only stub `fclCombineEffect.c` was CRLF; the cut file keeps CRLF.

## What the evidence refuses (not moved, why)

| item | finding | needs |
| --- | --- | --- |
| BG manager core / row menu in fclShopMisc.c | inside the `fclShopMisc.c` literal range (3efff0..40c9a0: core 400d60-4015a0 between users, `fclRowMenuDestroy` 40c9a0 is the last user) | nothing: the names `fclShopMiscBgManager*` are right. Open: the 26 draw primitives 40cc30..40ec20 (between the last fclShopMisc.c and the first fclDrawSprite.c user) |
| `psModel*` code in fclMisc.c | `psModelDestroyTask` (3cf080) is the destroy callback `psModelCreateTask` registers, right after `psModelRender` (3cea50, last fclMisc.c user) | only the bank-manager head moved |
| `btlVoice.c`'s retail units | 2dbb00..2f8eb0 has two anchors with one user each (`btlSupport.c` 2dbb00, `btlBossElizabeth.c` 2f8eb0); `tu_pools`: 301 of 302 gaps uncrossed | an anchor: nothing can cut it |
| 6 `btlEffect.c` outliers (+ 002c0f40) | 2bb3a0..2c29e0 lies between `btlFormation.c`'s last literal user (2b71e0) and `btlAICommand.c`'s first (2c2b20); our `btlTarget.c` is at 2d0b90 and a TU is contiguous | an anchor |
| `btlCamera*` curve functions in btlMain.c (3) | tail curve block 2a1e00..2a3160 (btlMainCurve*, btlMainEval*), btlCamera.c from 2a31b0 | an anchor |
| `K_ClumpLookAtBasis`, `effMiscMatrixToQuatVU` | name-vs-file only | a naming decision |
| `nmCmdList.c`'s 17 fclMisc.c-part functions (3c77a0..3c83b0) | same TU as nmCmdList.c: `FUN_003c7990` inlines `nmMesWindowCloseCurrent` (cflags `-inline auto`) | a unit merge (nmCmdList.c as a part of the Fcl unity), not a move |
| **`src/Kosaka/Field/k_fldFrame.c`** is the retail **`k_epl.c`** unit | after B2 moved its first function out, the file (1a89c0..1b0260, 80 functions) holds exactly one anchor, `k_epl.c` (first user 1a9760); no `k_fldFrame.c` literal exists (a name-vs-literal scan of every non-vendor file finds only this file and mt_misc.c's unity) | a rename (`git mv`, the owner allowed it for the AI files only): not done |
| `mt_misc.c`/`mt_evtCutin.c`, `frTagTable`/`frFont`/`frFontEx`, `h_dbprt.c`'s remaining `H_Dbprt_*` | earlier batches tried and reverted (docs/tu_census.md third pass: conflicting declarations) | prototype jobs |
| y_misc.c's cluster | `tu_pools`: 3d2740..41bc90 is one forced cluster (the Fcl unity) but this unit calls `fclDrawPackSprite` with four arguments unprototyped (its six-argument definition is fclShopMisc.c's) | the cut unit matches as its own unit; whether it is a unity part is open |

## Differences from the queue

* The queue's "BG manager core and row menu in fclShopMisc.c" and "psModel code" were **not** boundary errors by the evidence (above).
* The 52 honesty-1 `unit` findings were mostly **right code, wrong prefix**, not wrong file: `bpTex*` sit in sfl_card.c's retail range, `sflRes*` in gc_model.c's, so the fix is a rename
  (N2). Only `fclCombine*` (fclBankManager.c part) and the unit-start functions needed a move.
* More cuts than the queue lists were done because the same recipe applies and the evidence is the same kind (census rows 8, 11, 12, 16, 17, 1).

## Orpheus references

`git grep` of every renamed identifier in Orpheus `origin/main` (excluding `parked/` and the decomp submodule): `tools/p3/data/twinmap.tsv` has rows for `bpTexFindFreeNode`, `sflResSetCameraFrame`, `sflResDrawIndexedMesh`,
`sflResSetSpriteScale`, `sflResSetSpritePosition`, `sflResSetSpriteRotation`, `fclCombine003cf3a0/440/5d0/8f0`, `brPersonaGetPortraitFrame`, `kwlnRootCreate3DDrawTask`; `config/port_symbols_manual.txt`, `docs/p3/M3-REPORT.md`, `docs/p3/bug-classes.md`
spell `bpTexFindFreeNode`; `UPSTREAM.md` spells `sflResSetCameraFrame`. Unit-level (a pin move needs `python tools/p3/gen_config.py`): `config/units.txt` gains `src/nmlist.c`, `src/comuFunction.c`, `src/itfPanel.c`,
`src/Graphics/Effect/eff_after.c`, `src/h_chkmem.c`, `src/h_chrdsp.c` (`fclCombineEffect.c` is listed already; it has code now); rows keyed by the old file for moved functions:
`tools/p3/data/function_state.tsv` (one row per function: 228 for y_misc.c, 80 k_vpad.c, 97 mt_sceneFunc.c, 213 itfMesManager.c, 38 comuData.c ...), `config/mirror_fixes_late.txt` (y_misc.c 7, k_vpad.c 1, mt_sceneFunc.c 1, itfMesManager.c 5),
`config/mirror_zero_init.txt` (y_misc.c 6, k_vpad.c 5), `config/port0_views.tsv` (y_misc.c 2, itfMesManager.c 4), `config/port_symbols_statics.txt` (y_misc.c 2, k_vpad.c 2), `config/abi_ledger.tsv` (k_vpad.c 1). Check which of those rows name a moved function.

## Gates (epyc `~/p3decomp/bd`, `p3decomp-ci` container)

Full gate list of <worktree> at tip `f4ad11b` (run 6, 00:24-00:44 container clock = 19:24-19:44 local), then the commits after it (B17b line endings / baseline, B17c pragma wrap) re-checked with a full
`verify.py`, `ninja` (both checksums), `ninja protos lint literals data reloc defuse readability`, the plausibility gate with every flag, name_audit / name_dupes, eol_check and link_report (log: <worktree>, `final.sh`, `final2.sh`
outputs; `batch-5.out` are the earlier runs that found the issues listed above). The last full `pytest tests` was run 6 (1,256 passed, 4 skipped); after B17b/c only the name_truth / data_audit / name_audit test modules were re-run (74 passed).

| gate | result |
| --- | --- |
| full `verify.py` vs (`build/base556.json`, same container, tip 5a63df4) | `14049 14049 differences: []`; MATCH 8,238, NONMATCHING 7, 0 COMPILE_ERROR (twice: run 6 and after B17c) |
| `reloc_audit --gate` | rc 0, 0 functions with a wrong call target |
| `name_audit --gate` | rc 0; truth gate "no finding beyond the baseline (16 on the debt list)": 15 findings seen (unit 0, outlier 11, role 1, reason 2, witness 1; P4 checks need the P4 checkout, skipped) |
| `name_dupes --gate`, `return_audit --gate`, `defuse_check --gate` | rc 0 each (return_audit: 0 new; defuse: 33 allowed, 0 stale) |
| `ninja protos lint literals data reloc defuse`, `proto_conflicts --gate --lint` | rc 0 (decomp_lint 558 files, 0 findings; protos lint 182 units, 28 with an undeclared call, **101** calls vs 117 at; data audit 367 tables, 0 problems; dead-static / dead-extern / dead-function gates 0) |
| `ninja readability` | rc 0 "no count above the baseline" after the relocation-aware re-base (above); totals not raised |
| `eol_check` | 137 changed files, 0 wrong line endings |
| plausibility `--gate` with every flag (callcast unions unions2 puns launder pragmas rwslots argcast) | rc 0, pragma scope 0 findings |
| `pytest tests` | 1,256 passed, 4 skipped, 12 subtests |
| `configure.py --force-split` + `ninja` | loadable image sha1 9203646d9aa48ff24eb4ba4b328b02df468a9483 OK, SLUS_216.21 sha1 3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb OK |
| `link_report` | **258** candidate units: 258 eligible, 0 not linked (251 at); functions of eligible units: 9,396 from C, 3,797 from retail's bytes, 3 matched functions demoted: unchanged; the same 9,396 addresses linked, **592 functions link from another file** (`build/linked_report.json` compared by address with the one) |
| `progress.py --check-dir progress` | "progress is what this build measures: game code 99.79% (8,238 of 8,245 functions), whole executable 74.80%" (the committed snapshots equal the build: nothing to refresh) |

What was found by the gates and fixed (all in the branch): the dead extern, three dead prototypes, a `P002` lint on h_dbprt.c, two proto/readability ratchets that rose after the cuts (the typed declarations and the record types now shared
once), the line endings of the CRLF stub / the swapped files, two pragma-scope findings of the AI tail, and a new truth outlier (`sflCardInit`). Nothing is baselined that was not already there; the truth baseline lost 61 lines and gained none.

## Merge with (enums-3)

`git merge p3fes-complete` (, `af0b2de633`; enums-3 = the enum / flag names of 100 function chunks, 1,026 net new name uses) into this branch: merge commit `cd7cfecf18`, then the commits below. Conflicts: `src/Scene/mt_sceneFunc.c`
(boundary-1 B10 cut the block 3bd280..3bf610 into `src/comuFunction.c`; the theirs side was that whole block), `config/readability_baseline.json`, `docs/readability.md`. Nothing else conflicted: the files both branches touched (fclBankManager.c, fclCombineList.c, br_root.c, sfl_root.c, sfl_card.c, sfl_ground.c, sfl_panel.c, sfl_result.c, comuSasoi.c, comuTimerSequence.c, tools/enum_sites.py) merged cleanly and pass the checks below.

* **What the move would have lost**: git kept the pre-enums text in the cut file. `FUN_003bded0`, `FUN_003be2a0` and `FUN_003be8e0` (8 hunks, 22 lines: `COMU_EVENT_*` return values, case labels, and the local `rank` renamed `kind` in `FUN_003be8e0`) are the only
  functions enums-3 changed that boundary-1 moved. Resolved by taking the cut side of `mt_sceneFunc.c` and applying enums-3's own diff of the block to `comuFunction.c` (`git apply`, no fuzz). No function is duplicated.
* **Checks** (scratch in <worktree>): (1) every `// FUN_xxxxxxxx` chunk of the four trees base / / boundary tip / merge: 11,223 markers each, none duplicated; the 100 chunks enums-3 changed each exist exactly once in the merge and equal the
  3-way merge of (base, boundary tip) text; the 11,123 others equal the boundary tip's text; 16 file preambles (include lines, tables) merge identically. (2) the multiset of source lines: (merge - boundary tip) equals ( - base) exactly
  (`src/`: +1,036 / -1,016 lines, `include/`: +321 / -20), so no enums edit was dropped or doubled anywhere, including headers. (3) `tools/enum_sites.py` inventory on the merge: 4 sites left (`PC_HERO`, `ACCESSORY_FIRST`, `KEYITEM_FIRST`, `SKILL_COUNT`),
  the same four as's tree, and the same "no real name" counts. (4) `enum_sites.py --report 5a63df4bae` on the merge: **1,026** net new uses, every family equal to the enums-3 table (fclpanel 283 ... fclresult 4); the per-module column differs
  only by the moves (`comuFunction.c` +24 / `Scene` -4, `itfPanel.c` +11 / `itfMesManager.c` -11, `Event` +8 / `Yajima` -8 from the fusion-effect cut, `h_chkmem.c` +1 / `h_dbprt.c` -1).
* **Rules keyed by file** (`tools/enum_sites.py`): the three `comukind-switch / -ret / -assign` rules were scoped to `src/Scene/mt_sceneFunc.c`; they are keyed to `src/comuFunction.c` now (commit `0a9003ef48`). Checked: on the pre-enums text of `comuFunction.c` the
  tool finds the 14 label / return sites; the six `rank = N` stores of `FUN_003be8e0` were a hand rename in enums-3 and are not a rule. The other file scopes (`fclBankManager.c`, `fclCombineList.c`, `sfl_card.c` ...) name files that still hold their functions;
  the 13 bank-manager functions boundary-1 moved into `fclBankManager.c` and the 19 shop functions it moved out of `fclCombineList.c` carry no enums-3 site (the inventory finds none left). The new units (`nmlist.c`, `fclCombineEffect.c`, `itfPanel.c`, `eff_after.c`,
  `h_chkmem.c`, `h_chrdsp.c`) and the swapped `btlAIScript.c` / `btlAICommand.c` hold none of the 100 changed chunks and have no site for any enums-3 rule.
* **Baselines**: `readability_baseline.json` / `docs/readability.md` regenerated with `readability.py --update --write-docs` on the merge (totals `magic_key` 1,712 -> 1,681, `magic_site` 26,138 -> 25,734; no total or area raised; enums-3's unit counts, e.g. `datCalendar.c`
  413 -> 295, `comuFunction.c` 21 -> 15 sites). `name_truth_baseline.txt` stays at boundary-1's 16 lines (enums-3 did not touch it; 15 findings seen), `protos_lint_baseline.json` 101 calls, proto / allowlist rows untouched (enums-3 changed none).
* **Gates** (epyc `~/p3decomp/bd`, container, tip `bee4cd8964`; <worktree>): full `verify.py` against the baseline report: 14,049 / 14,049 rows, **0 differences** (MATCH 8,238, NONMATCHING 7, 0 COMPILE_ERROR); `reloc_audit` 0 wrong call targets;
  `name_audit` / `name_dupes` / `name_truth` / `return_audit` (0 new) / `defuse` rc 0; `ninja protos lint literals data reloc defuse` rc 0 (lint 560 files, 0 findings); `proto_conflicts --gate --lint` rc 0; `ninja readability` rc 0; plausibility with every flag rc 0;
  `eol_check 5a63df4bae` 157 files, 0 wrong; `pytest tests` 1,261 passed, 4 skipped; loadable image sha1 `9203646d...` OK and `SLUS_216.21` sha1 `3929cd7c...` OK; `link_report`: 258 units eligible, 9,396 from C, 3,797 from retail bytes, 3 demoted, the same 9,396
  addresses as (592 of them in another file, as before the merge) and identical to the boundary-1 tip's list; `progress.py --check-dir`: game code 99.79% (8,238 of 8,245), whole executable 74.80%.

## Left for the lead

* Orpheus: the rows listed above (units.txt regeneration, function_state / mirror rows keyed by the old files, the 12 renamed names' twinmap rows).
* Naming: the middle half of `btlAIScript.c` is spelled `btlAICommand*`; `K_ClumpLookAtBasis`, `effMiscMatrixToQuatVU` and the 3 `btlCamera*` curve functions stay on the truth baseline for a naming decision; `baiMainInit` (0024c100), `brLvpnlShutdown` (00275a80),
  `brpPersonaInit/Shutdown` (00276910/20) have reviewed names (w1rev-cmd, medium/low) that are in no apply list: applying them is a names-batch job (the functions are in their units now, so they would not be outliers).
* File names: `src/Kosaka/Field/k_fldFrame.c` is the retail `k_epl.c` unit.
* Not moved for lack of an anchor: see the table above. Cleanup list (nothing deleted by this batch): <worktree>.

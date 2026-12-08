# Recovery inventory 47: w2-fclcomb: readability wave 2, batch fclcomb (fusion / Velvet Room code)

based on `p3fes-complete` at (`1642927ed7`). Applies <worktree>
(the reviewed list of w2rev-fclcomb: HIGH names, HIGH fields, accepted/corrected comments) in the reviewer's groups, one commit per group;
reasons and pattern notes are in <worktree>. Nothing here is merged or published.

Everything that is applied is a rename, a comment, a prototype parameter name, or one of the three type/spelling touches listed under
"Differences from the review"; every full verify row of the tree is status-identical to the baseline report (14,049 rows, 0 differences,
normalized_diff included).

## Commits (apply order)

| commit | group | what |
|---|---|---|
| `2b5b24381b` | G01 | the fusion screen is not the bank: `FclBankWork` -> `FclCombineMain` (+SizeMustBeE0), `FclBankLoaderWork`/`FclBankLoadStep` -> `FclCombineLoadWork`/`FclCombineLoadStep`, five `sFclBank*` statics -> `sFclCombine*`, `gFclBankContext` -> `gFclCombineContext` (007ce684), `sFclBankManagerLoadNodeDesc` -> `sFclCombineLoadNodeDesc` (006a4620); three comments |
| `a85360e477` | G09 | type renames, applied right after G01 (the reviewer's note: `FclCombineMain` and `FclCombineMainListWork` must not coexist): `FclResultStream` -> `FclPanelStream` (repo-wide: mc.c, y_misc.c, y_misc_internal.h, the shop headers and units), `FclAnimationNode` -> `FclPanelNode`, `FclAnimationResultRecord` -> `FclPanelMotion`, `FclNodeListContext` -> `FclCombineArc`, `FclCombineBigWork` -> `FclCombineSpreadWork`, `FclCombineMainListWork` -> `FclCombineRootListWork`, `FclCombineListWork` -> `FclCombineRootWork` |
| `a32a1fc40e` | G02 | fclBankManager.c fusion head: 18 function names, 2 param renames, 4 comments |
| `90cd0eb301` | G03 | fclCombine.c: 27 function names, 2 param rows, 10 comments |
| `b50b475e4e` | G04 | fclCombineMisc.c: 37 function names, 7 param renames, 29 comments |
| `50a6b83d75` | G05 | fclCombineList.c fusion pickers + arc: 33 function names, 14 param rows, 23 comments; the `FUN_003def80` alias fix (below) |
| `145f48cd74` | G07 | fclShop* functions in fclCombineList.c: 14 function names (003e0780 as `fclShopCreateTasks`), 2 param renames, 6 comments. Applied BEFORE G06: the truth gate's outlier check counts the fclShop* names of fclCombineList.c, and `fclShopPartyListStartPanel` alone would be an outlier |
| `4e23e83a0a` | G02b | 003d0310 `fclCombineCreate` -> `fclCombineCreateTasks` (project decision, below) |
| `a9defada8b` | G06 | shared panel stream family: 11 function names (fclPanelStream\*, fclRowMenuStartPanel, fclShopPartyListStartPanel, fclCombineListStartPanel...), 6 param renames, 3 comments, prototype parameter names of the two headers |
| `0a24d84b43` | G12+G13 | data names (006a46e0, 006a5630, 006a53b0, 006a53d0, the heart-item rule table) and the spelled-address declarations `FUN_0017d800` / `FUN_0016dba0` |
| `3ca0230550` | G08 | 50 struct field renames per type (scoped libclang renamer) + `FclNodeData.partnerMask` retyped `FclNodeData*` -> `u32`; the `FclCombineMain.flags` comment |
| `2987221861` | G10 | `DatPersonaTableEntry.accidentRate` -> `heartItemChance`, `unk_0d` -> `arrivalLine` (joint decision with w2rev-data) |
| `8bec1231e5` | G11 | enum false hits: `FLG_FUSION_INTRO_SEEN` -> `FLG_FUSION_HEART_ITEM_EXPLAINED`, the arrival table written as message ids 21..58, the Social Link prompt table as 78, 68..77, 0, `itemId == 6` instead of `ARCANA_HIEROPHANT`; `tools/enum_sites.py` loses its fusion-persona-list rule |

| `06448e9c36` | follow-up | the `FUN_0016dba0` prototype restored in fclCombineTypes.h; the two stale argcast allowlist lines deleted |
| `549ccb095f` | ratchet | readability baseline + docs, proto_conflicts baseline lowered |
| `c48c6cd204`, `a817aa0886` | merges | p3fes-complete after the w2-data batch updates, then at (`da03f2aa3c`); the first had conflicts (below), the second none |
| `096ddc98e9` | ratchet | readability baseline + docs and proto_conflicts baseline re-lowered after the merges |
| (this file's commit) | notes | `docs/notes/recovery-inventory-47.md` |

(G14 was skipped's decision: the shop batch's comments already carry the final names.)

## Differences from the review (every one)

* **003e0780 is `fclShopCreateTasks`, 003d0310 is `fclCombineCreateTasks`** (project decision). The reviewer's `fclShopCreate` fails `name_audit --gate`
  (truth check `p4-body`): Persona 4 already has a function `fclShopCreate` (0x002BDB50, 848 bytes: "registers the main shop task, creates its draw
  task and updates item availability"), ours is the 176-byte forwarder that creates the context and the three tasks (`fclShop`/`fclShopDraw`/
  `fclShopDraw2`), 20% alike; the truth baseline may only shrink. The fusion twin 003d0310 follows the same shape (`fclCombineCreateTasks`; the
  reviewer's `fclCombineStart` for 003d02f0 stays). Both name_sources reasons carry the p4-body argument.
* **Param rows that cannot be applied as written (4, skipped, body unchanged).** `003d2200 contextArg -> context`, `003db5e0 context -> owner`,
  `003df4a0 nodeArg -> link`: each body already has a local of the target name initialised from the `void*` parameter (`NmContext * context =
  contextArg`, `NmContext* owner = context`, `NmNode * link = nodeArg`); the `void*` is the typed slot of `NmHandlerCallback` / the list callbacks,
  retyping the parameter does not compile (redeclared against fclFacility.c:345 and the callback typedef: tried for 003d2200) and the shop twin
  `FUN_003e6e80` has the same `contextArg` form. `003df220 value -> node`: the first parameter of the function is already `FclPanelNode* node`
  (the reviewer's evidence calls `value` "the command list node"); the other two renames of the row (`source_value -> itemId`, `duration -> delay`) are applied.
* **`rankGlyphs`** (function-local static of 003d5dc0): the G04/G11 rows say `socialLinkPromptMessages`, the G12 data row (the reviewer's DATA final) says
  `sFclCombineSocialLinkPromptMessages`; applied under the data row's name (G12) with the numeric initializer (G11).
* **G13 `FUN_00194b20` -> `kwlnTaskCreate` in fclBankManager.c is not applied**: tried, the real prototype rejects the three call sites ("illegal implicit
  conversion": the task callbacks are `s32 (void)`), the same reason `config/name_dupes_allowlist.txt` already gives for that file; the legacy declaration
  in fclMiscTypes.h and the allowlist line stay. `FUN_0017d800` -> `datGetScenarioMode` (fclCombineMisc.c; allowlist line removed) and `FUN_0016dba0` -> `datGetSocialLinkLevel` (the calls in fclCombine.c,
  fclCombineMisc.c and fclCombineList.c; fclCombineList.c is a fusion unit too) are applied. The `s8 FUN_0016dba0(s16)` prototype of fclCombineTypes.h is **kept** (restored in a
  follow-up commit): comuTimerSequence.c, mt_sceneFunc.c and mt_evtMessage.c (other batches' files) call the function by that spelling and take its prototype from the header (protos lint failed without it).
* **`FUN_003def80` alias (G05, needed before the rename):** fclCombine.c called the arc swing through its own `void FUN_003def80(s32)` declaration
  (a `name_dupes_allowlist.txt` line: "the real prototype is `int (struct FclCombineArc *)`"); renaming the definition to `fclCombineArcSwingToSelected`
  would have made the alias and the definition two declarations of one name. The real prototype is now in fclCombineList.h, the two call sites pass
  `item->animation` (no `(s32)` cast), the allowlist line is deleted; status-identical.
* **Third view of the partner mask**: the reviewer's note says to rename `FclTextResourceData.selection_mask` (fclFacility.c) with the other two views; done
  (`partnerMask`, a 50th field row; its `active_record` neighbour at 0x08 is a different view and keeps its name).
* **`FclNodeData.partnerMask` retype** (`FclNodeData*` -> `u32`, "only if MATCH holds"): holds; the two assignments lose their `(FclNodeData*)` cast / `NULL`.
* **New registration**: 006a46e0 was an address-spelled extern (`PTR_FUN_006a46e0`); `sFclCombineRootListNodeDesc` is registered in
  `config/symbols_recovered.txt` (`type:data size:0x24`, like its four siblings) and has a `name_sources.txt` line (`inferred`: the ELF descriptor, 0x24 bytes copied by fclCombineRootListStart).
* **Order**: G07 before G06 (outlier check, above); G09 right after G01 (reviewer's note); G12/G13 in one commit; G02b as its own commit.
* Header comment placement: `FclCombineMain`'s "Work area of the fusion screen task" comment sat above `FclCombineSlot`; moved above the struct it describes.
  Header prototypes of the renamed functions carry the new parameter names. The comments "Retail bank-load schedule" and "fclBankManager.c creates it" are rewritten (G01).
* Not renamed although they carry the old word: the file-local `FCL_BANK_*` macros of the panel motion table (006A43E0), the local `bank` variables, and
  `FclBankWorkView` (the reviewer's medium row); the real bank manager (`gFclBankManager`, `FclBankSlot`, `FclBankTable`, `fclBankManagerUpdateTask`) keeps its names.
* Parallel batches: `fclCombineListItemExit` (003d9c90) is applied as listed and is the agreed twin of the shop batch's `fclRowMenuNodeExit` (their rename, low,
  not applied by them); `fclRowMenuPlayPanel`/`fclRowMenuStartPanel` (003d9820/003e0330) applied as listed (the shop reviewer keeps the fclRowMenu* family high).
  The shop batch's fclshop G12 comments must be applied after this batch's G02/G06/G07/G09 (their note). The w2-data batch renames `dat0017d790` after
  `fclCombineGetArrivalMessage` (003d74b0), which is done here; g_data_2.c and brp_seq.c are among the touched files (call sites of renamed fusion functions).

### Function renames (140: 138 as listed, 2 renamed differently on the project ruling)

| group | address | old name | new name |
|---|---|---|---|
| G02 | 003d02e0 | fclCombine003d02e0 | fclCombineGetContext |
| G02 | 003d02f0 | fclCombine003d02f0 | fclCombineStart |
| G02 | 003d0310 | fclCombine003d0310 | fclCombineCreateTasks (list: fclCombineCreate) |
| G02 | 003d03c0 | fclCombine003d03c0 | fclCombineUpdateTask |
| G02 | 003d0400 | fclCombine003d0400 | fclCombineUpdateDrawTask |
| G02 | 003d0470 | fclCombine003d0470 | fclCombineUpdateDraw2Task |
| G02 | 003d04d0 | fclCombine003d04d0 | fclCombineCreateContext |
| G02 | 003d0560 | fclCombine003d0560 | fclCombineDestroy |
| G02 | 003d0600 | fclCombine003d0600 | fclCombineIsActive |
| G02 | 003d0610 | fclCombine003d0610 | fclCombineUpdateContext |
| G02 | 003d06d0 | FUN_003d06d0 | fclCombinePlayScreenPanel |
| G02 | 003d1df0 | FUN_003d1df0 | fclCombineDrawScreenPanel |
| G02 | 003d21d0 | fclCombine003d21d0 | fclCombineDrawContext |
| G02 | 003d2200 | FUN_003d2200 | fclCombineUpdateSequence |
| G02 | 003d25c0 | FUN_003d25c0 | fclCombineLoadNodeStart |
| G02 | 003d2640 | fclCombine003d2640 | fclCombineLoadNodeTakeResult |
| G02 | 003d26c0 | fclCombine003d26c0 | fclCombineLoadNodeInit |
| G02 | 003d2710 | fclCombine003d2710 | fclCombineLoadNodeDestroy |
| G03 | 003d2740 | FUN_003d2740 | fclCombineLoadNodeUpdate |
| G03 | 003d2c00 | FUN_003d2c00 | fclCombineLoadNodeDraw |
| G03 | 003d2c10 | FUN_003d2c10 | fclCombineRootNodeStart |
| G03 | 003d2ce0 | fclCombine003d2ce0 | fclCombineRootNodeTakeResult |
| G03 | 003d2d80 | fclCombine003d2d80 | fclCombineRootNodeInit |
| G03 | 003d2dd0 | fclCombine003d2dd0 | fclCombineRootNodeDestroy |
| G03 | 003d2e00 | fclCombine003d2e00 | fclCombineRootNodeUpdate |
| G03 | 003d2ef0 | fclCombine003d2ef0 | fclCombineRootNodeDraw |
| G03 | 003d3050 | fclCombine003d3050 | fclCombineRootListPollConfirm |
| G03 | 003d3170 | fclCombine003d3170 | fclCombineRootListPollCancel |
| G03 | 003d32e0 | FUN_003d32e0 | fclCombineRootListNodeInit |
| G03 | 003d35c0 | fclCombine003d35c0 | fclCombineRootListNodeDestroy |
| G03 | 003d3620 | fclCombine003d3620 | fclCombineRootListNodeUpdate |
| G03 | 003d3b00 | fclCombine003d3b00 | fclCombineRootListNodeDraw |
| G03 | 003d3b70 | FUN_003d3b70 | fclCombineSpreadNodeStart |
| G03 | 003d3c20 | fclCombine003d3c20 | fclCombineSpreadNodeTakeResult |
| G03 | 003d3ca0 | fclCombine003d3ca0 | fclCombineSpreadNodeInit |
| G03 | 003d3cd0 | fclCombine003d3cd0 | fclCombineSpreadNodeDestroy |
| G03 | 003d3d20 | FUN_003d3d20 | fclCombineSpreadNodeUpdate |
| G03 | 003d4c80 | fclCombine003d4c80 | fclCombineSpreadNodeDraw |
| G03 | 003d4cd0 | fclCombine003d4cd0 | fclCombineBuildEffectSummary |
| G03 | 003d4de0 | FUN_003d4de0 | fclCombineHelpNodeStart |
| G03 | 003d4e90 | fclCombine003d4e90 | fclCombineHelpNodeTakeResult |
| G03 | 003d4f30 | fclCombine003d4f30 | fclCombineHelpNodeInit |
| G03 | 003d4f90 | fclCombine003d4f90 | fclCombineHelpNodeDestroy |
| G03 | 003d4ff0 | FUN_003d4ff0 | fclCombineHelpNodeUpdate |
| G03 | 003d53e0 | fclCombine003d53e0 | fclCombineHelpNodeDraw |
| G04 | 003d5510 | FUN_003d5510 | fclCombineMatchRecipe |
| G04 | 003d5730 | FUN_003d5730 | fclCombineMatchRecipeByIndex |
| G04 | 003d5850 | fclCombineMisc003d5850 | fclCombineGetSpreadName |
| G04 | 003d58a0 | fclCombineMisc003d58a0 | fclCombineGetSocialLinkName |
| G04 | 003d58c0 | FUN_003d58c0 | fclCombineCalcSocialLinkBonusExp |
| G04 | 003d5a40 | FUN_003d5a40 | fclCombineMatchMaterials |
| G04 | 003d5bb0 | FUN_003d5bb0 | fclCombineIsResultAllowed |
| G04 | 003d5c90 | fclCombineMisc003d5c90 | fclCombineGetSkillRankMap |
| G04 | 003d5cd0 | FUN_003d5cd0 | fclCombineFillStockSlots |
| G04 | 003d5dc0 | FUN_003d5dc0 | fclCombineGetSocialLinkPromptMessage |
| G04 | 003d5e60 | FUN_003d5e60 | fclCombineGetTriangleArcana |
| G04 | 003d6200 | FUN_003d6200 | fclCombineFuseSpecial |
| G04 | 003d64a0 | FUN_003d64a0 | fclCombineFuseNormal |
| G04 | 003d6740 | FUN_003d6740 | fclCombineFuseTriangle |
| G04 | 003d6910 | FUN_003d6910 | fclCombineFuse |
| G04 | 003d6ae0 | FUN_003d6ae0 | fclCombineBuildResult |
| G04 | 003d6c90 | FUN_003d6c90 | fclCombineRollAccident |
| G04 | 003d6f80 | FUN_003d6f80 | fclCombineMakeAccidentPersona |
| G04 | 003d7180 | fclCombineMisc003d7180 | fclCombineRollWildCard |
| G04 | 003d71d0 | FUN_003d71d0 | fclCombineMakeWildCard |
| G04 | 003d72f0 | FUN_003d72f0 | fclCombineRollHeartItem |
| G04 | 003d74b0 | fclCombineMisc003d74b0 | fclCombineGetArrivalMessage |
| G04 | 003d74f0 | FUN_003d74f0 | fclCombineInheritSkills |
| G04 | 003d7ac0 | FUN_003d7ac0 | fclCombinePickResultAbove |
| G04 | 003d7da0 | FUN_003d7da0 | fclCombinePickResultBelow |
| G04 | 003d8080 | FUN_003d8080 | fclCombineCommitResult |
| G04 | 003d8230 | fclCombineMisc003d8230 | fclCombineIsResultOwned |
| G04 | 003d8260 | FUN_003d8260 | fclCombineGetNormalPartnerMask |
| G04 | 003d8370 | FUN_003d8370 | fclCombineGetTrianglePartnerMask |
| G04 | 003d84c0 | FUN_003d84c0 | fclCombineHasUnlockedRecipe |
| G04 | 003d8630 | FUN_003d8630 | fclCombineHasCompleteRecipe |
| G04 | 003d8830 | fclCombineMisc003d8830 | fclCombineGetRecipeCount |
| G04 | 003d8850 | FUN_003d8850 | fclCombineListPlayPanelGroup |
| G04 | 003d9820 | FUN_003d9820 | fclRowMenuPlayPanel |
| G04 | 003d9c90 | fclCombineMisc003d9c90 | fclCombineListItemExit |
| G04 | 003d9cc0 | FUN_003d9cc0 | fclCombineListBuildIngredientRows |
| G04 | 003d9ea0 | FUN_003d9ea0 | fclCombineListBuildRecipeRows |
| G05 | 003da0c0 | fclCombineList003da0c0 | fclCombineListCreateIngredientList |
| G05 | 003da2a0 | fclCombineList003da2a0 | fclCombineListSetPartnerMasks |
| G05 | 003da3a0 | fclCombineList003da3a0 | fclCombineListDestroy |
| G05 | 003da3e0 | fclCombineList003da3e0 | fclCombineListGetPicked |
| G05 | 003da470 | fclCombineList003da470 | fclCombineListFindPicked |
| G05 | 003da570 | fclCombineList003da570 | fclCombineListPreviewResults |
| G05 | 003da700 | fclCombineList003da700 | fclCombineListUpdateIngredientList |
| G05 | 003db5e0 | fclCombineList003db5e0 | fclCombineListUpdateCallback |
| G05 | 003db650 | fclCombineList003db650 | fclCombineListDrawPanel |
| G05 | 003dc210 | fclCombineList003dc210 | fclCombineListDrawCallback |
| G05 | 003dc2d0 | fclCombineList003dc2d0 | fclCombineListDrawStockRow |
| G05 | 003dc700 | fclCombineList003dc700 | fclCombineListDrawRecipeRow |
| G05 | 003dca10 | fclCombineList003dca10 | fclCombineListDrawSlotMask |
| G05 | 003dcc90 | fclCombineList003dcc90 | fclCombineListDrawResult |
| G05 | 003dd260 | fclCombineList003dd260 | fclCombineListDrawRowPanel |
| G05 | 003dd800 | fclCombineList003dd800 | fclCombineListItemCallback |
| G05 | 003dd9e0 | fclCombineList003dd9e0 | fclCombineListShowDetail |
| G05 | 003dda80 | fclCombineList003dda80 | fclCombineListPollDetailClose |
| G05 | 003ddb00 | fclCombineList003ddb00 | fclCombineListRefreshDetail |
| G05 | 003ddb90 | fclCombineList003ddb90 | fclCombineConfirmInit |
| G05 | 003ddd20 | fclCombineList003ddd20 | fclCombineConfirmUpdate |
| G05 | 003de160 | fclCombineList003de160 | fclCombineConfirmRefresh |
| G05 | 003de290 | fclCombineList003de290 | fclCombineListCreateRecipeList |
| G05 | 003de470 | fclCombineList003de470 | fclCombineListUpdateRecipeList |
| G05 | 003deb20 | fclCombineList003deb20 | fclCombineListCopyRecipeIngredients |
| G05 | 003deb80 | fclCombineList003deb80 | fclCombineListRecipeDrawCallback |
| G05 | 003dec00 | fclCombineList003dec00 | fclCombineListRecipeItemCallback |
| G05 | 003deda0 | fclCombineList003deda0 | fclCombineArcDraw |
| G05 | 003def80 | fclCombineList003def80 | fclCombineArcSwingToSelected |
| G05 | 003df220 | fclCombineList003df220 | fclCombineArcStartItemMotion |
| G05 | 003dfae0 | FUN_003dfae0 | fclCombineArcDrawItem |
| G05 | 003e0080 | FUN_003e0080 | fclCombineListGetPanelPreset |
| G05 | 003e0260 | FUN_003e0260 | fclCombineListStartPanel |
| G06 | 003df100 | fclCombineList003df100 | fclPanelStreamApplyRecord |
| G06 | 003df4a0 | FUN_003df4a0 | fclPanelStreamStepNode |
| G06 | 003dfeb0 | FUN_003dfeb0 | fclPanelStreamCreate |
| G06 | 003dff00 | FUN_003dff00 | fclPanelStreamDestroy |
| G06 | 003dff30 | FUN_003dff30 | fclPanelStreamIsSettled |
| G06 | 003dff80 | FUN_003dff80 | fclPanelStreamFind |
| G06 | 003dffc0 | FUN_003dffc0 | fclPanelStreamStartPanel |
| G06 | 003e0330 | FUN_003e0330 | fclRowMenuStartPanel |
| G06 | 003e04e0 | FUN_003e04e0 | fclShopPartyListStartPanel |
| G06 | 003e0650 | FUN_003e0650 | fclPanelStreamUpdate |
| G06 | 003e0680 | FUN_003e0680 | fclPanelStreamForEach |
| G07 | 003e0700 | FUN_003e0700 | fclShopStart |
| G07 | 003e0780 | FUN_003e0780 | fclShopCreateTasks (list: fclShopCreate) |
| G07 | 003e0830 | FUN_003e0830 | fclShopUpdateTask |
| G07 | 003e0870 | fclCombineListUpdateShopDrawTask | fclShopUpdateDrawTask |
| G07 | 003e08e0 | fclCombineListUpdateShopDraw2Task | fclShopUpdateDraw2Task |
| G07 | 003e0940 | FUN_003e0940 | fclShopGetContext |
| G07 | 003e0950 | FUN_003e0950 | fclShopCreateContext |
| G07 | 003e0a10 | FUN_003e0a10 | fclShopReleaseResources |
| G07 | 003e0b70 | FUN_003e0b70 | fclShopDestroy |
| G07 | 003e0bb0 | FUN_003e0bb0 | fclShopIsActive |
| G07 | 003e0bc0 | FUN_003e0bc0 | fclShopUpdateContext |
| G07 | 003e0c20 | FUN_003e0c20 | fclShopPlayScreenPanel |
| G07 | 003e6400 | FUN_003e6400 | fclShopDrawScreenPanel |
| G07 | 003e6d40 | FUN_003e6d40 | fclShopDrawContext |

### Parameter and local renames (36 rows)

| group | address | row | status |
|---|---|---|---|
| G02 | 003d1df0 | draw -> panel | applied |
| G02 | 003d2200 | contextArg -> context | SKIPPED: the void* param is the NmHandlerCallback slot and the body has a local `NmContext * context = contextArg` |
| G02 | 003d2710 | unused -> context; trackId -> node; unusedChannel -> unused | applied |
| G03 | 003d2dd0 | unused -> context; trackId -> node; unusedChannel -> unused | applied |
| G03 | 003d3d20 | locals: shade -> levelUpShade; levelUp -> levelUpScene | applied |
| G05 | 003da0c0 | input -> stock; kind -> spread | applied |
| G05 | 003db5e0 | context -> owner | SKIPPED: the body has a local `NmContext* owner = context` (void* callback slot) |
| G05 | 003db650 | result -> panel (FclDb650Result is a view of FclAnimationNode) | applied |
| G05 | 003dc210 | unused0..2 -> x, y, alpha | applied |
| G05 | 003dc2d0 | alternate -> unavailable | applied |
| G05 | 003dc700 | alternate -> unavailable | applied |
| G05 | 003dd260 | callback_target -> stream; selected -> highlighted; alternate -> unavailable | applied |
| G05 | 003de290 | input -> stock; state -> spread | applied |
| G05 | 003deb80 | unused0..2 -> x, y, alpha | applied |
| G05 | 003dec00 | arg0..2 -> x, y, alpha | applied |
| G05 | 003deda0 | context -> arc | applied |
| G05 | 003def80 | context -> arc | applied |
| G06 | 003df100 | result -> record | applied |
| G05 | 003df220 | value -> node; source_value -> itemId; duration -> delay | PARTLY: `source_value -> itemId`, `duration -> delay` applied; `value -> node` skipped (the first parameter is already the node) |
| G06 | 003df4a0 | context/nodeArg -> context/link | SKIPPED: the body has a local `NmNode * link = nodeArg` (callback slot); `context` already is the name |
| G06 | 003dfeb0 | work -> owner | applied |
| G06 | 003dff80 | value -> panelId | applied |
| G06 | 003dffc0 | value -> panelId | applied |
| G05 | 003e0080 | flags -> delay | applied |
| G05 | 003e0260 | row -> panel; column -> phase; flags -> delay | applied |
| G06 | 003e0330 | row -> panel; column -> phase; duration -> delay | applied |
| G06 | 003e04e0 | row -> panel; column -> phase; flags -> delay | applied |
| G07 | 003e0c20 | slot -> panel | applied |
| G07 | 003e6400 | draw -> panel | applied |
| G04 | 003d5850 | spreadCount -> spread | applied |
| G04 | 003d5a40 | requiredMaterials: unused by the body; materials -> materialIds | applied |
| G04 | 003d5dc0 | static rankGlyphs -> socialLinkPromptMessages (values are message ids, not characters) | applied in G12 under the data row's name sFclCombineSocialLinkPromptMessages (the function-local static) |
| G04 | 003d6c90 | spread -> accidentMode (0 normal, 1 triangle, 2 special) | applied |
| G04 | 003d8850 | command -> group; mode -> phase (0 in, 1 out) | applied |
| G04 | 003d9820 | arg0 -> menu; arg1 -> panel; arg2 -> phase (0 in, 1 out, 3 = exit variant used when a row was chosen: the chosen row keeps end alpha 255) | applied |
| G04 | 003d9c90 | unused -> context | applied |
| G13 | 0x00194b20 | FUN_00194b20 -> kwlnTaskCreate | NOT applied for FUN_00194b20 (see skips) |
| G13 | 0x0017d800 / 0x0016dba0 | FUN_0017d800 / FUN_0016dba0 -> datGetScenarioMode / datGetSocialLinkLevel | applied (FUN_0017d800/FUN_0016dba0) |

### Field renames (G08: 49 rows + the third view FclTextResourceData.selection_mask; G10: 2 rows)

| struct (post-type-rename) | offset | old | new |
|---|---|---|---|
| FclCombineMain | 0xcc | listTask | mainTask |
| FclCombineMain | 0xd4 | list | panelStream |
| FclCombineMain | 0xd8 | resultRequest | brpBaseRequest |
| FclCombineMain | 0xdc | resultData | brpBaseData |
| FclCombineRootListWork | 0x10 | animation | arc |
| FclListItem | 0x10 | animation | arc |
| FclCombineSpreadWork | 0x3a0 | persona | resultPersona |
| FclCombineSpreadWork | 0x3d4 | resultRequest | brpBaseRequest |
| FclCombineSpreadWork | 0x3d8 | resultData | brpBaseData |
| FclList | 0x004 | mode | spread |
| FclList | 0x00c | capacity | ingredientCount |
| FclList | 0x010 | used | pickedCount |
| FclList | 0x070 | ui | statusPanel |
| FclList | 0x1ac | result | panels |
| FclSelection | 0x0a0 | ui | statusPanel |
| FclCombineItemWork | 0x04 | state | partnerMask |
| FclCombineItemWork | 0x08 | record | persona |
| FclCombineItemWork | 0x60 | list | panels |
| FclNodeData | 0x004 | record | partnerMask |
| FclNodeData | 0x008 | selection_detail | persona |
| FclNodeData | 0x060 | callback_target | panels |
| FclPanelNode | 0x00c | field_0c | phase |
| FclPanelNode | 0x010 | source_value | panelId |
| FclPanelNode | 0x018 | target_x | startX |
| FclPanelNode | 0x01a | target_y | startY |
| FclPanelNode | 0x01c | interpolated_x | endX |
| FclPanelNode | 0x01e | interpolated_y | endY |
| FclPanelNode | 0x020 | current_z | angle |
| FclPanelNode | 0x022 | target_z | startAngle |
| FclPanelNode | 0x024 | requested_z | endAngle |
| FclPanelNode | 0x026 | current_w | alpha |
| FclPanelNode | 0x028 | target_w | startAlpha |
| FclPanelNode | 0x02a | endpoint_w | endAlpha |
| FclPanelNode | 0x02c | duration | delay |
| FclPanelNode | 0x030 | divisor | moveFrames |
| FclPanelMotion | 0x000 | value | panelId |
| FclPanelMotion | 0x008 | field08 | x |
| FclPanelMotion | 0x00a | field0a | y |
| FclPanelMotion | 0x00c | field0c | endX |
| FclPanelMotion | 0x00e | field0e | endY |
| FclPanelMotion | 0x010 | field10 | angle |
| FclPanelMotion | 0x012 | field12 | endAngle |
| FclPanelMotion | 0x014 | field14 | alpha |
| FclPanelMotion | 0x016 | field16 | endAlpha |
| FclPanelMotion | 0x018 | field18 | delay |
| FclPanelMotion | 0x01a | field1a | moveFrames |
| FclCombineRule | 0x04 | id | personaId |
| FclCombineSummary | 0x06 | fusionId | resultPersonaId |
| FclCombineSummary | 0x08 | ids | ingredientIds |
| FclTextResourceData | 0x004 | selection_mask | partnerMask |
| DatPersonaTableEntry | 0x0c | accidentRate | heartItemChance |
| DatPersonaTableEntry | 0x0d | unk_0d | arrivalLine |

### Types, globals, data, flag (G01, G09, G11, G12)

| group | kind | old | new |
|---|---|---|---|
| G01 | identifier | FclBankWork | FclCombineMain |
| G01 | identifier | FclBankWorkSizeMustBeE0 | FclCombineMainSizeMustBeE0 |
| G01 | identifier | FclBankLoaderWork | FclCombineLoadWork |
| G01 | identifier | FclBankLoadStep | FclCombineLoadStep |
| G01 | identifier | sFclBankLoadSteps | sFclCombineLoadSteps |
| G01 | identifier | sFclBankLoadPathFormat | sFclCombineLoadPathFormat |
| G01 | identifier | sFclBankEpisodeMessage | sFclCombineEpisodeMessage |
| G01 | identifier | sFclBankEpisodePackage | sFclCombineEpisodePackage |
| G01 | identifier | sFclBankPackage | sFclCombinePackage |
| G09 | identifier | FclCombineBigWork | FclCombineSpreadWork |
| G09 | identifier | FclCombineBigWorkSizeCheck | FclCombineSpreadWorkSizeCheck |
| G09 | identifier | FclCombineMainListWork | FclCombineRootListWork |
| G09 | identifier | FclCombineListWork | FclCombineRootWork |
| G09 | identifier | FclNodeListContext | FclCombineArc |
| G09 | identifier | FclResultStream | FclPanelStream |
| G09 | identifier | FclAnimationNode | FclPanelNode |
| G09 | identifier | FclAnimationResultRecord | FclPanelMotion |
| G09 | identifier | FclAnimationResultRecordSizeCheck | FclPanelMotionSizeCheck |
| G12 | identifier | sFclCombinePersonaIds | sFclCombineArrivalMessageIds |
| G12 | identifier | sFclCombineMoonAccidentScale | sFclCombineMoonHeartItemScale |
| G12 | identifier | sFclAccidentRules | sFclHeartItemRules |
| G12 | identifier | FclAccidentRule | FclHeartItemRule |
| G12 | identifier | fclCombineFindAccidentRate | fclCombineFindHeartItemRate |
| G12 | identifier | PTR_FUN_006a46e0 | sFclCombineRootListNodeDesc |
| G01 | global 007ce684 | gFclBankContext | gFclCombineContext |
| G01 | data 006a4620 | sFclBankManagerLoadNodeDesc | sFclCombineLoadNodeDesc |
| G12 | local static 006a53b0 | rankGlyphs | sFclCombineSocialLinkPromptMessages |
| G11 | flag 4622 | FLG_FUSION_INTRO_SEEN | FLG_FUSION_HEART_ITEM_EXPLAINED |

### Comments (76 rows: 75 function header comments + 1 field comment; G14's 3 rows skipped)

| group | addresses |
|---|---|
| G02 | 4: 003cfe50, 003d06d0, 003d1df0, 003d2200 |
| G03 | 10: 003d2740, 003d2f00, 003d3050, 003d3170, 003d32e0, 003d3620, 003d3760, 003d38b0, 003d3d20, 003d4ff0 |
| G04 | 29: 003d5510, 003d5a40, 003d5bb0, 003d5dc0, 003d5e60, 003d6200, 003d64a0, 003d6740, 003d6910, 003d6ae0, 003d6c90, 003d6e60, 003d6f80, 003d71d0, 003d72f0, 003d74b0, 003d74f0, 003d7a30, 003d7ac0, 003d7da0, 003d8080, 003d8260, 003d8370, 003d84c0, 003d8630, 003d8850, 003d9820, 003d9cc0, 003d9ea0 |
| G05 | 23: 003da0c0, 003da2a0, 003da470, 003da570, 003da700, 003db650, 003dc2d0, 003dc700, 003dca10, 003dcc90, 003dcfb0, 003dd260, 003dd800, 003ddb90, 003ddd20, 003de160, 003de290, 003de470, 003deda0, 003df220, 003dfae0, 003e0080, 003e0260 |
| G06 | 3: 003df4a0, 003e0330, 003e04e0 |
| G07 | 6: 003e0a10, 003e0c20, 003e5b00, 003e5e20, 003e6130, 003e6400 |
| G08 | 1: FclBankWork.flags (now FclCombineMain.flags) |


## Gate results (epyc-vps, `~/p3decomp/w2c`, podman `localhost/p3decomp-ci`, nice 19, -j4; tip = the branch after the merge; script <worktree>, 11:46-12:06 UTC on 12/8)

| gate | result |
|---|---|
| full `tools/verify.py` vs the baseline report | 14,049 rows, same keys, **0 status or normalized_diff differences**; 8,238 MATCH of 8,245 first-party functions (10,247 MATCH / 3,800 NONMATCHING / 2 STUB rows), COMPILE_ERROR=0. The same comparison at the G08 tip and at the first merge tip (vs merged551): 0 differences |
| `reloc_audit --report --gate` | rc 0; "0 functions reference at least one call target that is not the address retail calls" |
| `name_audit --gate` (with the truth gate) | rc 0 on epyc (the p4-* checks need the Persona 4 checkout, absent there) and rc 0 locally with `P3_P4_ROOT` + `P3_RETAIL_ELF`: "name truth: 82 finding(s) ... no finding beyond the baseline (82 on the debt list)"; `p4-body 0`; `config/name_truth_baseline.txt` unchanged (nothing new, nothing stale) |
| `name_dupes --gate` | rc 0 |
| `return_audit --gate` | rc 0: 2907 finding(s): 152 hard (9 first-party, 143 third-party), 0 new, 0 allowlist/baseline problem(s) |
| `defuse_check --gate` | rc 0: conflicts 0 / sites 0 / allowed 33 / stale 0 |
| `ninja protos lint literals data reloc defuse` | rc 0 after the baselines were ratcheted (see below); decomp_lint: 548 files, 0 findings |
| `proto_conflicts --gate --lint` | rc 0 (229 functions, 312 sites after `--update`: `datGetScenarioMode` 2 -> 1, `fclCombineArcSwingToSelected` / `fclCombineList003def80` line gone) |
| `ninja readability` | rc 0 before and after `readability.py --update --write-docs` (10 totals fell: fn_addr_named 459 -> 387, fn_placeholder 3,915 -> 3,849, fn_nocomment 1,839 -> 1,797, fn_ph_refs 16,661 -> 15,969, prov_upstream_unreviewed 1,350 -> 1,279, param_ph_def 77 -> 71, param_ph_proto 400 -> 399, data_placeholder 382 -> 381, data_ph_refs 776 -> 775, field_unk_touched 537 -> 536); the standing `warn: unit src/Battle/btlEffect.c magic_key: 33 > baseline 32` is not from this batch |
| `eol_check da03f2aa3c` | 37 changed file(s); 0 with a wrong line ending |
| `plausibility_audit --gate --callcast --unions --unions2 --puns --launder --pragmas --rwslots --argcast` | rc 0, every sub- findings; two stale `argcast_allowlist` lines (the `(s32)item->animation` casts of 003d3050 / 003d3170) were deleted after the `fclCombineArcSwingToSelected` prototype made the casts unnecessary |
| `pytest -q tests` | 1,256 passed, 4 skipped, 12 subtests passed (324 s) |
| `configure.py --force-split` + `ninja` | rc 0: `loadable image sha1: 9203646d9aa48ff24eb4ba4b328b02df468a9483  OK`, `SLUS_216.21 sha1: 3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb  OK` (both checksums) |
| `progress.py --check-dir progress --readme README.md` | "progress is what this build measures: game code 99.79% (8,238 of 8,245 functions, 3,525,924 of 3,533,252 bytes), whole executable 74.80%, 8,241 essential functions linked from C" |
| `link_report` unchanged vs the report | scalar fields equal (251 candidate units, 9,396 functions from C, 3,797 from retail's bytes, 3 demoted, image_sha1 and retail_sha1 identical); the same 9,396 addresses and files linked; the only differing field is `name`: **140 functions** = exactly the 140 function renames of this batch (plan_sha1 changes with the names: 120cf5ea.. -> 455690a4..) |

First gate run (before the readability/proto baselines were ratcheted and before the argcast lines went) found three things that this batch fixed in the tree, not in
the gate: the `FUN_0016dba0` prototype of fclCombineTypes.h is still needed by comuTimerSequence.c / mt_sceneFunc.c / mt_evtMessage.c (protos lint: "1 call(s) with no
prototype, baseline allows 0" when it was renamed in the header: restored); the two stale argcast lines; the stale proto_conflicts lines.


## Orpheus references (`git grep -w` in Orpheus `origin/main` 7692575, excluding parked/p4 and the decomp submodule)

Script <worktree>; raw hits in <worktree>. Types (`FclBankWork`,
`FclResultStream`, `FclAnimationNode`, `FclAnimationResultRecord`, `FclNodeListContext`, `FclCombine*Work`), `gFclBankContext`, `FLG_FUSION_INTRO_SEEN`
and the data statics other than the four below have **no** hit. Function/static names and placeholders that Orpheus still quotes (all in tables,
ledgers, docs, never in C code; none of them is a build input of this tree):

| Orpheus file | old names quoted (hits) |
|---|---|
| `config/bounds_ledger.tsv` | fclCombineList003dc2d0 (1) |
| `config/mirror_fixes_late.txt` | fclCombine003d26c0 (4), fclCombineMisc003d9c90 (1) |
| `config/printf_formats.tsv` | sFclBankEpisodeMessage (1), sFclBankEpisodePackage (1), sFclBankLoadPathFormat (1), sFclBankPackage (1) |
| `config/return_ledger.tsv` | FUN_003dff00 (1), fclCombineMisc003d9c90 (3) |
| `docs/decomp_followups.md` | fclCombineMisc003d9c90 (1) |
| `docs/p3/bug-classes.md` | FUN_003dff00 (1), fclCombine003d26c0 (1), fclCombineList003da3a0 (1), fclCombineMisc003d9c90 (2) |
| `docs/p3/override-worklist.md` | func_003d7ac0 (1) |
| `docs/porting.md` | func_003e0870 (1) |
| `overrides/004c2fc0.c` | func_003e0680 (1) |
| `tools/mipsdiff/cases.py` | func_003d7ac0 (1) |
| `tools/mipsdiff/sigs.txt` | func_003d7ac0 (1), func_003e0680 (1) |
| `tools/p3/data/override_map.tsv` | func_003d5bb0 (1), func_003d5e60 (1), func_003d6200 (1), func_003d74f0 (1), func_003d7ac0 (2), func_003d7da0 (1), func_003e0680 (1) |
| `tools/p3/data/twinmap.tsv` | fclCombine003d0310 (1), fclCombine003d03c0 (1), fclCombine003d0400 (1), fclCombine003d0560 (1), fclCombine003d0610 (1), fclCombine003d26c0 (1), fclCombine003d2710 (1), fclCombine003d2d80 (1), fclCombineList003da3e0 (1), fclCombineList003da470 (1), fclCombineList003dc210 (1), fclCombineList003dd9e0 (1), fclCombineList003ddb00 (1), fclCombineListUpdateShopDraw2Task (1), fclCombineListUpdateShopDrawTask (1), fclCombineMisc003d5c90 (1), fclCombineMisc003d7180 (1), fclCombineMisc003d8230 (1), fclCombineMisc003d8830 (1) |

The struct field names are generic words (`list`, `mode`, `state`, `result`, `value`, `id`, `used`, ...): the free-text hits (4,000+ lines) are other code and
prose. No Orpheus C source reads these fields by name (`rg` for the Fcl units: only `config/mirror_zero_init.txt` / `port0_views.tsv` rows that quote
fclFacility.c declaration text such as `s32 capacity;`, `s16 *ids;` which are locals, not the renamed members). The Orpheus text rules
(`config/mirror_fixes_late.txt`, `mirror_zero_init.txt` and the other `<unit>TAB<old>TAB<new>` files) were checked against the decomp files this batch
changed (<worktree>: 84 rules in changed files, **0** whose `old` text this batch removed). The names the pin bump has to
follow in Orpheus: `tools/p3/data/twinmap.tsv` (19 fusion names), `override_map.tsv`/`mipsdiff` (func_003d5bb0, 003d5e60, 003d6200, 003d74f0, 003d7ac0,
003d7da0, 003e0680 spellings), `config/return_ledger.tsv` / `mirror_fixes_late.txt` (fclCombineMisc003d9c90, fclCombine003d26c0, FUN_003dff00),
`config/printf_formats.tsv` (the four `sFclBank*` statics), `bounds_ledger.tsv`, `docs/p3/bug-classes.md`.


## For the merge and for the other batches

* Landing order set: w2-data, this batch (553), w2-fclshop (554). This branch merged p3fes-complete twice (after the w2-data batch updates, with
  conflicts in fclCombine.c, fclCombineList.c, fclCombineMisc.c, fclShopMisc.c, fclCombineTypes.h, name_sources.txt, enum_sites.py and the readability/proto baselines;
  then the tip, no conflicts). The data batch's renames at the conflict sites (`datFindSocialLinkByArcana`, `datPersonaGetExp`, `datPersonaGetExpForNextLevel`,
  `datGetCompendiumCompletionPercent`) were applied on top of this batch's names; the data batch's `datGetPersonaArrivalMessage` reason in name_sources.txt (it quoted
  `fclCombineMisc003d74b0` / `sFclCombinePersonaIds` / `unk_0d`) is respelled with the final names. The shop batch merges after this batch: expect conflicts in the same units.
* The shop batch edits the same units (fclShop.c, fclShopMisc.c, fclShopBGManager.c): this batch renamed `FclResultStream` / `FclAnimationNode` /
  `FclAnimationResultRecord`, the FclPanelNode / FclPanelMotion fields (including the two macro bodies `FCL_SHOP_MISC_BUILD` / `FCL_SHOP_DISPATCH`: `.value` -> `.panelId`,
  `.field18` -> `.delay`) and the call sites of the fclPanelStream\* / fclShop\* (003e0700-003e6d40) / fclCombine\* functions there. Its comments (G12 of the shop list) quote
  the final names (`fclShopStart`, `fclCombineStart`, `fclPanelStreamForEach`, 'panel stream'); `003e0780` is `fclShopCreateTasks` here (their text must not say `fclShopCreate`).
* `fclCombineListItemExit` (003d9c90) is this batch's name for the exit callback slot; the shop reviewer's `fclRowMenuNodeExit` (0040c460) is the same slot in the shop list.
* Debt that shrank: `config/readability_baseline.json` (10 totals fell, see the commit), `config/proto_conflicts_baseline.txt` (`fclCombineArcSwingToSelected` gone, `datGetScenarioMode` 2 -> 1),
  `config/name_dupes_allowlist.txt` (2 lines gone: `FUN_003def80`, `FUN_0017d800`), `config/argcast_allowlist.txt` (2 lines gone: the two `(s32)item->animation` casts).
  `config/name_truth_baseline.txt` is unchanged (82 findings, none new, none stale).
* Left as they were on purpose: `fclCombineList003db580` (alias of the same kind as `FUN_003def80`, not in this batch's list), the `FCL_BANK_*` macros, `FUN_00194b20` in fclBankManager.c.

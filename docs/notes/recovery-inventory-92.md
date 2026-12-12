# Recovery inventory 92: A6: reviewed parameter names

a work branch (`a6params`), from, `00bb3aec7f0e129ece80047a4a7de0cf3eaf1f87`. Review: <worktree> and `.tsv` (SHA-256 `40185bbd6894a938a38751934020169b287ff248808b3d5e5aaa9917b17d32b6`), joined by ID to `a6-params.tsv` (`d1f5fb8b5534760cefed6d268d11ff4f0b70548c05c60dd198cd6b5606972cf7`). Work began Dec 11 at 22:13 EST. Builds and audits ran on `epyc-vps` in `~/p3decomp/a6params` and `~/p3decomp/a6params594`, not on the gaming PC. No integration or public release by this batch.

## Applied and held

| Review population | Applied rows | Held | Already settled |
| --- | ---: | ---: | ---: |
| Placeholder | 88 | 2 | 0 |
| Unnamed | 66 | 4 | 0 |
| Misleading | 137 | 5 | 2 |
| Synonym sample | 122 | 1 | 0 |
| Total | 413 | 12 | 2 |

On the frozen review base, all 406 ACCEPT and 7 RENAME rows marked EDIT were HIGH. They cover **404 distinct (USR, arity, position) keys**, 280 function spellings at 278 guest addresses, in 147 commits through `25258e4c43`. Changed 520 declaration formals (66 insertions), 66 definition formals in 50 definitions and 109 bound uses. Source footprint: 102 `.c`, 50 `.h`, one `.inc`. No changed types, casts, arguments, member names, vendor files, function names or symbol registrations.

- Used the reviewer's spellings: P007 `cutInCharId` (mapped character, not voice cue); P111/P112 `panel` (`&node->panel`); D044 `angle` (the game alias, not `tanf`'s `x`); D306 `animationId` (input, not the resolved `animId`); D407 `npc` (model owner); D578 `directoryData` (`*command`, not the cursor).
- Deduplicated P024/050, P052–054/061–063, P090/102, P152–154/159–161 and P078/D142. P051 and P079 close D023 and D143 respectively. No extension of the synonym sample beyond those two necessary companions.
- **HOLD includes the two DOWNGRADE rows**, P027/P099: no demonstrated consumer of stream slot 3, so G115 leaves `arg3` alone. P139–142: no established meaning for the four map sequence bytes. D031–033 and D304–305: incompatible ordinal views of mixed float/integer arguments. D418: fixed vendor disagreement. S0/S1 were already settled by `7b03597d42`. No other skips or name deviations.

## Scope and proof

1. Recomputed all 427 original typed site hashes against the review base. Ran a fresh `proto_names.py report` over both arms of 186 first-party units; matched the complete `closure` and `changes` lists before editing, including block externs, the included part and the file-scoped P087. The mechanical copier alone cannot choose between real names or edit definitions.
2. Applied byte ranges at Clang parameter extents with `proto_names.insertion` and `apply_file`, resolving references by `DECL_REF_EXPR` to the actual parameter, not by text. Checked token sequences against the expected identifiers, duplicate and blocked names, overlaps and per-file hashes. Reparsed all 372 unit/arm combinations with unsaved edits: 2,408 existing Clang error diagnostics both before and after, no new errors (paths normalized), no shifted reference counts by formal and line. Each group used `txn.Tree` and `Transaction` with an explicit path list. In particular, `work->argN` fields stayed put, P017 became `u8 (*right)[16]`, D132–134 retained Y/X/Z operation order, and D574–575 label the operands `y, x` without moving them.
3. Synchronized stale parameter quotations in the camera, persona display, skill targeting, model ID, social-link and font comments. G135 changes `out[0]` to `links[0]` in both the provisional tag and its matching `config/name_sources.txt` quotation; no confidence, evidence or verdict change. G050 now describes nonzero `swapSides`: swap exclusive sides, preserve mixed sides and change self-only to exclude-self.
4. `pending_views` on the original text found **two lines**, not 39 views: `config/retail_view_allowlist.txt:39` (`mdlFile.c:137`, `void *effect, s32 layer`) and `:66` (`btlAIScript.c:105`, `s16 element`). Regenerated just their view columns from `declaration_text` in G089 and G051. No new exceptions; caller, callee, evidence and seed unchanged.
5. `plausibility_audit --argcast` initially flagged two stale text keys. `3ee3a2ba6f` updates only the operand name in `config/argcast_allowlist.txt` for D407 `0038d910` (`(int)npc`) and D699 `001fc720` (`(PbPersonaEvent*)unit`). Same addresses, casts and reasons, no additional exemptions. The repeat passed.

## Reconciliation with green

At 23:02 EST I merged `a24935d3aa` into this batch (`13fee9c211`). **Net over: 378 positions** in 264 spellings at 262 addresses; 493 declaration and 53 definition formals plus 97 bound uses in 42 definitions, across 100 `.c`, 47 `.h` and one `.inc`. This accounts for every position in the original index below:

| Positions | Treatment |
| ---: | --- |
| 378 | Live changes, including P007 `cutInVoice` → `cutInCharId` and P010 `arg1` → `bgmNo`. No change to the new R5-S field spellings or adjacent parameters. |
| 13 | Already at the reviewed names: P002–006, P009, P011 (`H_NoopOneArg`), P012–013, P025, P087, P090/P102 (one `fieldVariant`), D029 (`MT_Scene_HasFieldModelFile`). |
| 12 | P110, P114–121 and P125–127 belonged to seven retired pose aliases in `sfl_card.c`. Did not restore the declarations or rename unrelated implementations. |
| 1 | P029: the review's `cameraData` avoided shadowing a local `camera` after a cast from `void *`. removed the local and cast and made both formals `BtlCamera* camera`. Kept the typed, already named view. |

Rechecked each net changed code line against the reviewed identifier edits, not merely a count. Retained the upstream `pscModelSetAxisScale` re-key and removed only the 260 still-live disagreement keys (258 D positions plus P051/P079 companions). All 491 surviving baseline lines are identical to. No approval was inferred for an extra position.

## Gates

**Original run, 22:20–22:58 EST.** `25258e4c43`, then the baseline and two literal cast keys through `3ee3a2ba6f` (worktree compared byte-for-byte with that commit before resuming). 14,049 status and normalized-diff pairs identical to `merged593.a4.json`, both image checksums OK, linked report identical, progress OK. `ninja protos protonames lint literals data`, `proto_conflicts --gate --lint`, reloc, all-flags plausibility after the key correction, name audit, dupes, truth, provisional, returns, defuse and EOL passed. The optional P4 body/weak checks were unavailable in the container. 1,617 tests passed, four skipped, 12 subtests passed. The original pre-merge ratchet ran gate → update/write-docs → gate on epyc: `param_ph_def` 32 → 12, `param_ph_proto` 90 → 2, `param_unnamed_proto` 70 → 4. The two generated files from that run were not imported over.

**Final run, `13fee9c211` vs `merged594.json`.** Fresh base census at 23:02, re-:05–23:29 EST. At 23:22 the parent moved landing to an owner-approved train. After the full verify, checksums and progress, the redundant generic rerun was stopped during the combined Ninja target. The parent will run the full suite, including Ninja and pytest, and regenerate readability baselines, identities and documentation once on the assembled train. No separate pytest result or dashboard update is claimed here.

| Check | Result |
| --- | --- |
| Fresh two-arm reparse | 18,021 declaration/definition records; no changed types, linkage or arity; exactly the expected 546 formal name deltas |
| `proto_names.py lint --gate`, then `--update` | 751 → 491 disagreements, 0 new, 0 copyable; 133 → 6 missing/placeholder prototype names. Update reproduced the reconciled baseline exactly. |
| `proto_conflicts.py --gate --lint` | Passed. 186 units, 0 parse errors; existing 211 functions / 291 sites. |
| `verify.py` full | 14,049 rows; **0 status and 0 normalized_diff changes**; 0 compile errors. First-party 8,238 MATCH / 7 NONMATCHING. |
| `configure.py --force-split`, `ninja -j4` | Loadable image `9203646d9aa48ff24eb4ba4b328b02df468a9483` OK; `SLUS_216.21` `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb` OK. |
| `link_report`, progress | Linked JSON identical, 258/258 eligible; 9,396 from C, 3,797 from retail (three demoted); `--check-dir` and README passed, game 99.79%, whole executable 74.80%. |
| EOL and whitespace | 152 changed files, 0 wrong line endings; `git -c core.whitespace=cr-at-eol diff --check` passed. |
| `plausibility_audit.py --gate --argcast` | 0 new flagged MATCH claims; argument-cast gate clean. |
| `readability.py --gate` | Passed: `param_ph_def` 13 → 7, `param_ph_proto` 75 → 2, `param_unnamed_proto` 58 → 4. No count above the baseline. |

## Orpheus repin references

Read-only `git grep` against Orpheus `origin/main` `79c3f3b9ee8db2c497729a9242a24e202ec58eb8`, excluding `parked/p4/**`. Of the original 180 distinct old parameter tokens, 137 occur there; 116 of the 280 function spellings occur there. Ordinary C calls do not depend on formal names. The **literal mirror edits do**. Checked old text against the changed files, including unity parts. These are repin follow-ups, not edits to Orpheus or a host build claim:

| Config row at that pin | Source text to track |
| --- | --- |
| `config/port0_views.tsv:5` | `mcDrawSlotNumberGlyph` now calls `fclDrawPackSprite(x, y, alpha, ids[index]);`. `tools/p3_views.py` expects exactly one old call or the already-rewritten call. Update both ends of the call fix. |
| `config/mirror_fixes_late.txt:47–49` | Same callback definition (`fclCombineEffect.c`), the call **after** the port0 rewrite (48), and the `mc.c` declaration. Keep the host callback argument mapping; synchronize `x, y, alpha` in the matched text and replacement. |
| `:12`, `:83` | `FUN_005136f8(socketNo, infoBuffer)` and `K_FldDungeon_GetCellMarkerPos(x, y)`; retain the host width and aggregate-return fixes. |
| `:91–93`, `:98`, `:104`, `:181` | Float-first declarations of `FUN_00129b30`, `FUN_0012a560`, `FUN_0012ac60`, `FUN_00358a30`, `FUN_004bdde0`, `FUN_004c31b0`. The last is in `fclMisc.c`, flattened into `fclFacility.c` by `tools/gen_port.py` before late fixes. Preserve the host operand orders. |

The ten late declaration keys and port0 call key each lost their original raw-text match in the target source or included part. Row 48 is a downstream dependency, not an eleventh raw declaration. No changed literal source key found in `config/mirror_fixes.txt`.

## Original commit index (, before reconciliation)

Each group is one commit. Slots are zero-based within the C declaration, not hardware argument numbers. D / F / R counts changed declaration formals, definition formals and bound references. Commit bodies give the review IDs and evidence.

| Group | Commit | D / F / R | Function and revised slots |
| --- | --- | ---: | --- |
| G001 | `9b8d8a4f7d` | 3 / 3 / 3 | `btlFormationDispatchPacketNew` `#0 first`, `#1 second`, `#2 third` |
| G002 | `6b1e235fba` | 2 / 0 / 0 | `btlFormationCopyRecord` `#0 destination`<br>`btlFormationCreatePacket` `#1 sourceUnit` |
| G003 | `5bece91c6e` | 2 / 1 / 1 | `btlUnitGetAnimHoldFrames` `#1 animationId` |
| G004 | `a79c31560f` | 4 / 4 / 4 | `btlVoiceCreatePerEfect0Packet` `#0 cutInCharId`, `#1 personaId`<br>`btlVoiceCreateRequestPacket` `#2 selectorArg0`, `#3 selectorArg1` |
| G005 | `07c6792ee5` | 2 / 0 / 0 | `h_campStatusDrawPersonaLevel` `#2 personaData` |
| G006 | `cc4ee6d54b` | 4 / 0 / 0 | `h_campStatusDrawBadStatus` `#1 depth`<br>`h_campStatusDrawHp` `#1 depth`<br>`h_campStatusDrawSp` `#1 depth` |
| G007 | `7577a4c7e8` | 5 / 0 / 0 | `h_campTradeDrawEquipmentRows` `#3 alpha`<br>`h_campUpdateRootMenuEntryEffect` `#1 depth`<br>`h_campUpdateRootMenuEntryFadeOut` `#1 depth`<br>`h_campUpdateRootMenuEntryTransition` `#1 depth`<br>`h_campUpdateRootMenuSelectionEffect` `#1 depth` |
| G008 | `c91ceefbdd` | 1 / 1 / 1 | `fclCombineArcAddItem` `#3 itemId` |
| G009 | `63787b4e23` | 4 / 0 / 0 | `FUN_0016dba0` `#0 socialLink`<br>`fclCombineGetSpreadName` `#0 spread`<br>`fclCombineListPlayPanelGroup` `#1 group` |
| G010 | `9d9ddb00f6` | 8 / 2 / 2 | `fclMiscShowMessage` `#0 recordIndex`<br>`fclShopGetRequestSortKey` `#0 requestId` |
| G011 | `d2b6a79ef4` | 10 / 1 / 1 | `sdkSndStartStream` `#1 cueSlot` |
| G012 | `0a77e86196` | 11 / 0 / 0 | `H_Maestro_IsAnimationFinished` `#0 hmaestroTask`<br>`fclRowMenuPlayEnterPanels` `#0 work`<br>`fclRowMenuPlayHelpLeavePanels` `#0 work`<br>`fclRowMenuPlayLeavePanels` `#0 work`<br>`fclRowMenuPlayPanel` `#0 menu`<br>`fclRowMenuPlayTopicDonePanels` `#0 work`<br>`fclRowMenuPlayTopicSelectedPanels` `#0 work`<br>`fclShopBookRegistListUpdate` `#0 owner`<br>`fclShopRefreshOfferRows` `#0 owner`<br>`fclShopRequestListDestroy` `#0 owner`<br>`fclShopRequestRequirementMet` `#0 requestId` |
| G013 | `4dfbe8892c` | 5 / 0 / 0 | `evtMenuControlCameraCommit` `#0 pageResult`<br>`evtMenuDebugCommit` `#0 pageResult`<br>`evtMenuEditWindowCommit` `#0 pageResult`, `#1 prevPageId`<br>`evtMenuSpriteCommit` `#0 pageResult` |
| G014 | `383064765d` | 3 / 0 / 0 | `evtMenuGetUnitPickState` `#2 outSelected`<br>`evtRequestLoad` `#5 nextState` |
| G015 | `24da8e2962` | 2 / 0 / 0 | `evtPMFileReaderGetEventField` `#2 outFieldMinor`, `#3 outFieldArg2` |
| G016 | `5a975f96af` | 2 / 2 / 0 | `mtMiscAdxBgmMode3Noop` `#0 majorNo`, `#1 bgmNo` |
| G017 | `5be6ee9ff2` | 1 / 0 / 0 | `effAfterQueuePush` `#2 pointB` |
| G018 | `07d8b38e91` | 3 / 1 / 1 | `mdlEffectSetChildRotations` `#0 effectData`<br>`mdlEffectSetSelectedUnitsPair` `#1 target` |
| G019 | `fd011920af` | 6 / 0 / 0 | `func_00493710` `#1 triangleCount`, `#2 format` |
| G020 | `841ea40e5b` | 1 / 0 / 0 | `mdlAttachmentSetColor` `#1 color` |
| G021 | `edc9a3d70e` | 2 / 0 / 0 | `mdlCreateAttachedWpn` `#1 slotIndex`<br>`mdlSetEffectLayer` `#1 layer` |
| G022 | `7d4a9879e7` | 1 / 1 / 0 | `FUN_0035ac80` `#0 unused` |
| G023 | `4ae0574a18` | 3 / 3 / 6 | `K_Encount_GetFloorObjectCount` `#1 minor`<br>`K_Encount_PickWeightedObjectEntry` `#1 minor`, `#2 area` |
| G024 | `50df01e55e` | 3 / 1 / 2 | `K_FldCamera_CreateRotationToPlayerHeadingTask` `#1 duration`, `#2 headingOffset` |
| G025 | `c2409eeaa4` | 2 / 1 / 1 | `K_FldFrame_SetMoveTurnMode` `#1 turnFrames` |
| G026 | `827dfe3a0d` | 1 / 1 / 1 | `K_Fldrc_RequestEnv` `#0 altMinorId` |
| G027 | `2fb4251a23` | 1 / 1 / 0 | `K_Abort` `#0 message` |
| G028 | `077cb90296` | 1 / 0 / 0 | `K_SceneDraw_ProjectScreenQuad` `#1 depth` |
| G029 | `fb9ea4a197` | 1 / 1 / 2 | `bppPanelInit` `#1 pcId` |
| G030 | `1b94aca85e` | 2 / 1 / 1 | `opTitleSinf` `#0 angle` |
| G031 | `84e4805ce1` | 8 / 0 / 0 | `bootupCheckMemcardCreateTask` `#0 parentTask`<br>`h_permixefcDrawPartyPnlFightStart` `#0 subPanel`<br>`h_permixefcDrawPartyPnlFighting` `#0 subPanel`<br>`h_permixefcEvalTransitionPosition` `#1 outPosition`<br>`h_permixefcGetBtlEscEfectEndFrame` `#0 voiceMovie`<br>`h_permixefcIsPerEfcMixraidReady` `#0 mixraidTask` |
| G032 | `44b66c69f1` | 2 / 2 / 3 | `brpRootSetupPersonaDisplay` `#0 statusTask`, `#1 personaId` |
| G033 | `16b404bfff` | 1 / 1 / 6 | `pbTryAutoHeal` `#0 unit` |
| G034 | `d4a77e2e5a` | 1 / 0 / 0 | `sflPselSetDigitFrames` `#0 sprites` |
| G035 | `3a7d14c6f9` | 2 / 0 / 0 | `datGetFootwearRecord` `#0 bootsId`<br>`datSaveWornEquipment` `#2 srcIndex` |
| G036 | `9b457a6161` | 2 / 3 / 3 | `MT_Scene_OffsetPointByRotation` `#2 angleX`, `#3 angleY`, `#4 angleZ` |
| G037 | `a31871401c` | 1 / 0 / 0 | `Comu_StartFieldEventSeq` `#1 variantId` |
| G038 | `ff21e1bd93` | 5 / 0 / 0 | `Y_Misc_GetStaireDispBox` `#0 outBox`<br>`Y_Misc_GetThinkModeBySlot` `#0 unitSlot`<br>`Y_Misc_MoveFollowerToFormation` `#3 catchUpRadius`<br>`Y_Misc_RequestFollowerEndGatherReport` `#1 unused`<br>`Y_Misc_RequestFollowerSoloBattle` `#1 enemyRow` |
| G039 | `020a1947b2` | 32 / 1 / 1 | `FUN_001acc30` `#0 line`, `#1 hitPointDst`<br>`FUN_00269a10` `#0 mesh`, `#1 callback`<br>`FUN_00524388` `#0 string`<br>`FUN_00524670` `#0 left`, `#1 right`, `#2 size`<br>`FUN_00524828` `#0 dst`, `#1 src`, `#2 size`<br>`K_FldFrame_StartEplSlot` `#0 eplTask`<br>`Y_Misc_GetCenteredOffset` `#1 areaWidth`, `#2 areaHeight`<br>`Y_StParts_ReplanRouteChase` `#0 enemyRow`, `#1 partySlot`<br>`Y_StParts_UpdateEneChaseStates` `#0 enemyRow`<br>`nmListAllocContext` `#2 onDestroy`, `#3 onCheck`<br>`nmListAppendNewNode` `#0 ctx`, `#1 id`<br>`nmListClear` `#0 ctx`<br>`nmListDestroyContext` `#0 ctx`<br>`nmListFindNodeById` `#0 ctx`, `#2 id`<br>`nmListRemoveAndFreeNode` `#0 ctx` |
| G040 | `0770d4b3ad` | 7 / 1 / 1 | `Y_StParts_BuildEneRoute` `#0 enemyRow`<br>`Y_StParts_CreateSmapSymbolDirpTask` `#5 depth`<br>`Y_StParts_DrawBlockTabFadeIn` `#2 fadeFrames`<br>`Y_StParts_DrawFloorListRowFading` `#3 block`<br>`Y_StParts_GetEntryScriptIndex` `#1 entryIndex`<br>`Y_StParts_IsWithinRadiusOfSpawn` `#1 spawnRadius`<br>`Y_StParts_SlideSprite1` `#2 endX` |
| G041 | `9f039322ec` | 1 / 4 / 8 | `Comu_DateMatchesOrCondition` `#0 month`, `#1 day`, `#2 targetMonth`, `#3 targetDayOrCondition` |
| G042 | `6ae0ce15f6` | 1 / 2 / 2 | `frFontRasterDrawGlyph` `#0 xFixed`, `#2 depthBias`, `#7 color` |
| G043 | `65d4443bcd` | 2 / 0 / 0 | `H_Cdvd_FileContextSlot` `#0 contextData`<br>`H_Cdvd_StreamSeek` `#1 slotData` |
| G044 | `c5887103f9` | 1 / 1 / 1 | `H_Maestro_CreatePerEfect0DrawTask` `#2 personaId` |
| G045 | `684bec0674` | 1 / 0 / 0 | `h_permixefcSetPartyPanelVisible` `#0 partyPanelTask` |
| G046 | `d3e51887d3` | 4 / 1 / 1 | `frFontSetListMode` `#1 revealSpeed`<br>`frFontSetListPalette` `#0 line`, `#1 palette` |
| G047 | `d6d8cef025` | 2 / 0 / 0 | `frFontLayoutSlotText` `#0 slotIndex` |
| G048 | `04e639ca15` | 1 / 0 / 0 | `fmGslContScaleColors` `#4 alpha` |
| G049 | `1b14e29794` | 4 / 0 / 0 | `func_00566b08` `#0 volumeName`, `#1 directoryData` |
| G050 | `751d55f518` | 7 / 1 / 1 | `btlTargetSelectionCollectForSkill` `#2 skillId`, `#3 swapSides` |
| G051 | `8582a9d692` | 2 / 0 / 0 | `btlAICommandNomalCheck` `#1 element`<br>`func_0029a210` `#0 id` |
| G052 | `a4f8bce8ff` | 2 / 1 / 0 | `btlSkillGetUnusableReasonCommand` `#2 unusedItemMode` |
| G053 | `ef28e2e82f` | 3 / 1 / 1 | `FUN_0052e930` `#0 angle`<br>`btlCameraAdvanceKeyframes` `#0 curve`<br>`btlCameraInitStateAttackSlip` `#0 cameraData` |
| G054 | `3cde6a6d90` | 2 / 0 / 0 | `tanf` `#0 x` |
| G055 | `2692a74ede` | 2 / 0 / 0 | `FUN_004be310` `#2 cache`<br>`btlTimeLimitSetFrozen` `#0 frozen` |
| G056 | `4e1eebde11` | 1 / 0 / 0 | `datCalcGetTotalStat` `#1 statId` |
| G057 | `11fc1bdfcd` | 3 / 0 / 0 | `func_0053c268` `#0 partitionId` |
| G058 | `fa102135b1` | 1 / 0 / 0 | `FUN_004c6af0` `#0 vector` |
| G059 | `8770b87f87` | 1 / 0 / 0 | `effMiscDrawScreenColor` `#1 saveAndRestoreRenderState` |
| G060 | `52636438b3` | 6 / 0 / 0 | `func_0052ea18` `#0 y`, `#1 x` |
| G061 | `e4321f58d1` | 2 / 0 / 0 | `btlCameraBuildTargetOnlyFrames` `#2 secondScale`<br>`btlCameraUpdateStateAttackDownP` `#0 camera` |
| G062 | `e80a055d46` | 6 / 0 / 0 | `h_campComuDrawLinkListSteady` `#1 depth`, `#6 alpha`<br>`h_campComuDrawLinkListWithAlpha` `#1 depth`, `#6 alpha`<br>`h_campComuDrawLinkRow` `#1 depth`, `#4 fade` |
| G063 | `788aa3b3d6` | 15 / 0 / 0 | `FUN_00129b30` `#0 depth`, `#1 position`, `#2 persona`, `#3 frame`<br>`FUN_0012a560` `#0 depth`, `#1 position`, `#2 personaData`, `#3 frame`<br>`FUN_0012ac60` `#0 depth`, `#1 position`, `#2 personaData`, `#3 alpha`<br>`h_campStatusDrawSkillValues` `#1 depth`<br>`h_campStatusDrawStatValues` `#1 depth`<br>`h_campStatusDrawSteady` `#2 personaData` |
| G064 | `1d0da5fe84` | 1 / 0 / 0 | `H_Chrdsp_Release` `#0 index` |
| G065 | `9161777ce8` | 1 / 0 / 0 | `psModelIsReady` `#0 task` |
| G066 | `65fa04b608` | 4 / 0 / 0 | `psModelStartAnim` `#1 animId`, `#2 blendFrames` |
| G067 | `6b680bfc94` | 3 / 3 / 3 | `mcDrawSlotNumberGlyph` `#0 x`, `#1 y`, `#2 alpha` |
| G068 | `c452b3a0cf` | 3 / 2 / 0 | `fclCombineListDrawRecipeRow` `#4 link`, `#6 unused`<br>`fclCombineListDrawRowFrame` `#0 stream` |
| G069 | `6d920b1960` | 12 / 0 / 0 | `datGetEquipmentDefense` `#1 equipmentIdx`<br>`datGetEquipmentEffect` `#1 equipmentIdx`<br>`fclCombineArcStartItemMotion` `#5 delay`<br>`fclCombineFuseSpecial` `#3 materialCount`<br>`fclCombineListDrawCallback` `#2 alpha`<br>`fclCombineListDrawRowPanel` `#0 stream`<br>`fclCombineListDrawStockRow` `#6 unavailable`<br>`fclCombineListGetPanelPreset` `#3 delay`<br>`fclCombineListRecipeDrawCallback` `#1 y`<br>`fclCombineRollAccident` `#0 accidentMode`<br>`fclShopAddEntryListItems` `#1 stockEntries`<br>`fclShopAddStockRowItems` `#1 stock` |
| G070 | `ae2a74101d` | 4 / 0 / 0 | `FUN_004c31b0` `#0 angle`, `#1 matrix`, `#2 axis`, `#3 combineOp` |
| G071 | `4bbfd0c974` | 1 / 0 / 0 | `datFindRequestSlot` `#0 requestId` |
| G072 | `244ede59c0` | 3 / 0 / 0 | `evtMessageWindowSetLinkRankTitleArg` `#1 slot`, `#2 socialLink`, `#3 rank` |
| G073 | `3c4026c3a3` | 4 / 0 / 0 | `Comu_FindHidukeMessage` `#0 month`, `#1 day`, `#2 eventMajor`, `#3 eventMinor` |
| G074 | `9b8c04ae8a` | 2 / 0 / 0 | `FUN_0038d560` `#0 slotIndex`<br>`FUN_003b5620` `#1 minorId` |
| G075 | `44309c32ab` | 1 / 0 / 0 | `sdkLboxGetFloatValuePtr` `#1 id` |
| G076 | `d8a1ee4708` | 6 / 0 / 0 | `itfMesMngClearFlagBits` `#0 windowIndex`<br>`itfMesMngCloseWindow` `#0 windowIndex`<br>`itfMesMngReleaseRowText` `#0 windowIndex`, `#1 releaseLabel`<br>`itfMesMngSetRowState` `#0 windowIndex`, `#1 state` |
| G077 | `7580efb3aa` | 1 / 1 / 2 | `MT_Scene_SetResActive` `#0 res`<br>`evtNpcDeactivateIfHidden` `#0 npc` |
| G078 | `bef894d413` | 6 / 0 / 0 | `FUN_00359380` `#0 length`, `#1 mat`, `#2 saveAndRestoreRenderState` |
| G079 | `b1854a1360` | 6 / 2 / 8 | `mdlFileDecodePcModelId` `#2 outPcId`, `#3 outVariant` |
| G080 | `2e30e7c304` | 1 / 0 / 0 | `Comu_FindEventFlag` `#1 variantId` |
| G081 | `73c9955565` | 1 / 1 / 1 | `MT_Scene_CreateResType06` `#1 effectSrc`<br>`mtMiscLerpMotionMatrix` `#0 enabled` |
| G082 | `50e3132045` | 4 / 0 / 0 | `func_00494cc0` `#0 material` |
| G083 | `5b81ec8809` | 4 / 0 / 0 | `func_00491a80` `#0 atomic` |
| G084 | `4eded00d3f` | 6 / 0 / 0 | `func_004919b0` `#0 atomic`, `#2 flags` |
| G085 | `3fd12f3ba0` | 5 / 0 / 0 | `func_00492d10` `#0 atomic`, `#1 frame` |
| G086 | `43fc5917ab` | 2 / 0 / 0 | `effAfterRunCommands` `#1 unused` |
| G087 | `c6e7eb9826` | 10 / 0 / 0 | `func_00493210` `#1 triangle`, `#2 vertex1`, `#3 vertex2`, `#4 vertex3` |
| G088 | `d72535ff80` | 10 / 0 / 0 | `FUN_003295c0` `#0 clampValue`<br>`FUN_00358a30` `#0 size`, `#1 pos`, `#2 col`, `#3 saveAndRestoreRenderState`<br>`FUN_004d59d0` `#0 packetFlags`, `#1 quadwordCount`<br>`FUN_004d81b0` `#0 state`, `#1 outValue`<br>`ParticleDrawBillboards` `#0 particle` |
| G089 | `c8e3000d1e` | 12 / 1 / 1 | `mdlEffectFlushInLayer` `#0 effect`, `#1 layer` |
| G090 | `a72c552028` | 1 / 0 / 0 | `AfPackCreate` `#0 resource` |
| G091 | `d8f9c2311c` | 13 / 0 / 0 | `FUN_004932c0` `#1 callback`, `#2 data`<br>`func_00320380` `#0 track`, `#1 sampleTime`<br>`func_00320770` `#0 track`<br>`func_00469510` `#0 material`, `#1 envMapValue`<br>`func_004b74c0` `#1 time`<br>`mdlMatAnimBlendLists` `#0 oldTrack`, `#1 oldTime`, `#2 otherTime`, `#3 blendFactor`, `#4 currentTrack` |
| G092 | `3c7d624ad5` | 2 / 0 / 0 | `FUN_004cb7f0` `#2 combineOp` |
| G093 | `d53e3fa33c` | 4 / 0 / 0 | `RpClumpForAllAtomics` `#0 clump`, `#2 data` |
| G094 | `5f0dc4ccc9` | 2 / 0 / 0 | `func_004912b0` `#0 atomic` |
| G095 | `43f9bec9cb` | 2 / 0 / 0 | `func_004b79d0` `#0 dictionaryDescriptor` |
| G096 | `f33ea423c3` | 2 / 0 / 0 | `FUN_004c2f30` `#1 left`, `#2 right` |
| G097 | `3bf45a2452` | 4 / 0 / 0 | `func_00569f60` `#0 unused`, `#1 option`, `#2 enabled`<br>`kwlnCameraCreate` `#2 createZBuffer` |
| G098 | `b9142a3c36` | 2 / 0 / 0 | `func_004c9ed0` `#1 dev`, `#2 flags` |
| G099 | `8a2b8d3469` | 1 / 0 / 0 | `kwlnTaskDetachAllChildren` `#0 parentTask` |
| G100 | `aa1ba4a089` | 1 / 2 / 4 | `H_Malloc_Init` `#0 memory`<br>`gsBuildTextureUploadFixedStride` `#3 destinationX` |
| G101 | `4c39543739` | 2 / 0 / 0 | `FUN_005136f8` `#0 socketNo`, `#1 infoBuffer` |
| G102 | `81fe5b6d53` | 2 / 1 / 1 | `K_Field_CreateRootTask` `#4 fieldVariant` |
| G103 | `ac50c04b60` | 3 / 0 / 0 | `K_FldFrame_SetEplSlotStatus` `#1 index` |
| G104 | `4c953230fa` | 2 / 1 / 1 | `K_Data_SelectNpcTalkMessage` `#1 conditions`, `#2 byteSize`<br>`K_FldEvent_RequestTableData` `#1 minorId` |
| G105 | `4db0901a24` | 2 / 0 / 0 | `K_FldDungeon_CreateTransWallCtlTask` `#0 parentTask` |
| G106 | `a68956be1d` | 2 / 0 / 0 | `K_VPad_SetControlMode` `#1 controlMode` |
| G107 | `3010f56bf9` | 1 / 1 / 2 | `K_Draw_SetPositionColor` `#0 positionTask`<br>`K_FldFrame_SetEplSlotPosition` `#2 pos` |
| G108 | `e0aab027c1` | 12 / 0 / 0 | `FUN_0017e480` `#0 startMonth`, `#1 startDay`, `#2 endMonth`, `#3 endDay` |
| G109 | `8ceea834a4` | 3 / 0 / 0 | `func_00464120` `#1 intersection`, `#3 context` |
| G110 | `25d8f324c4` | 6 / 0 / 0 | `FUN_0048efa0` `#0 userData`, `#1 index`, `#2 value`<br>`FUN_0048efc0` `#0 userData`, `#1 index`, `#2 value` |
| G111 | `860b8a06ce` | 1 / 0 / 0 | `K_SceneDraw_CreateScreenQuads` `#0 quadCount` |
| G112 | `e05c7529cc` | 3 / 0 / 0 | `MT_Scene_DestroyRes` `#0 resTypeId` |
| G113 | `a8eceda237` | 2 / 0 / 0 | `datUnitUpdatePcFatigue` `#0 genusBase` |
| G114 | `e2f39cac66` | 1 / 0 / 0 | `datHasSavedEquipment` `#0 pcId` |
| G115 | `cfce3d2e05` | 5 / 0 / 0 | `FUN_0010a770` `#0 parent`, `#1 partitionId`, `#4 namePart0`, `#5 namePart1`<br>`H_Snd_StreamTaskIsFinished` `#0 task` |
| G116 | `f770a4be5f` | 3 / 0 / 0 | `func_00492e20` `#0 morphTarget`<br>`func_00493230` `#2 material`<br>`sdkLboxGetValuePtr` `#1 id` |
| G117 | `b56cde082b` | 2 / 0 / 0 | `AfPackBindResource` `#0 resourceData`<br>`K_FldCamera_CreateRotationToHeadingTask` `#1 duration` |
| G118 | `7fa74f6a56` | 2 / 0 / 0 | `nmMesWindowUpdateCurrent` `#0 release` |
| G119 | `9c475b501c` | 1 / 0 / 0 | `datIsCharIdBitSet` `#0 charId` |
| G120 | `4c908fd837` | 3 / 0 / 0 | `bpTexSetQuadFrame` `#1 frameData` |
| G121 | `d3c96f5bad` | 1 / 0 / 0 | `func_00474640` `#1 lock` |
| G122 | `599ae0e153` | 0 / 1 / 1 | `datCalcGetUnitElementAffinity` `#0 unit` |
| G123 | `db9c4841c0` | 2 / 0 / 0 | `FUN_00266eb0` `#0 work`<br>`func_002453d0` `#0 skillId` |
| G124 | `ba83a4ca7a` | 4 / 0 / 0 | `bpTexSetQuadColor` `#0 destination`<br>`bpTexSetQuadRect` `#0 destination` |
| G125 | `496a06a4e7` | 1 / 0 / 0 | `func_0024fd10` `#0 pose` |
| G126 | `4b76decfef` | 3 / 0 / 0 | `datPersonaGetHeroPersonaById` `#0 personaId` |
| G127 | `5bd2674284` | 3 / 0 / 0 | `func_003c7c20` `#0 slot`, `#1 value`, `#2 format` |
| G128 | `d874aeb2bc` | 1 / 0 / 0 | `func_00272330` `#0 work` |
| G129 | `f4155508d5` | 24 / 0 / 0 | `FUN_004bdde0` `#0 angle`, `#1 quat`, `#2 axis`, `#3 combineOp`<br>`func_0020a800` `#0 panel`<br>`func_0020ab30` `#0 panel`<br>`func_0020e710` `#0 index`<br>`func_0024f210` `#0 pose`, `#1 randomExtent`, `#2 segmentFrames`, `#3 offsetScale`<br>`func_0024f410` `#0 pose`<br>`func_0024fd20` `#0 pose`<br>`func_0024fd40` `#0 pose`<br>`func_0024fdc0` `#0 pose`<br>`func_0024fe20` `#0 pose`<br>`func_0024ff10` `#0 pose`<br>`func_002503f0` `#0 pose`, `#1 index`, `#2 value`<br>`func_00250be0` `#0 pose`, `#1 element`, `#2 value`<br>`gcPoseGetPosition` `#0 pose` |
| G130 | `d413eae19d` | 4 / 0 / 0 | `func_0034fe30` `#0 angleX`, `#1 effect`, `#2 angleY`, `#3 angleZ` |
| G131 | `a492737791` | 0 / 1 / 8 | `datIsComuEventRecordValid` `#0 prompt` |
| G132 | `802108f55f` | 2 / 0 / 0 | `fclShopFillStockSnapshot` `#0 shopIndex`<br>`fclShopRequestWantsEnemyDefeat` `#1 charId` |
| G133 | `ef25c2f772` | 2 / 0 / 0 | `MT_Scene_GetCameraResPosition` `#1 cameraRes`, `#2 distance` |
| G134 | `033530a97e` | 4 / 0 / 0 | `Comu_GetDayEvent` `#0 index`<br>`itfMesMngSetVariable` `#0 windowIndex`<br>`itfMesMngSetVariableText` `#0 windowIndex`<br>`itfMesMngSetVariableValue` `#0 windowIndex` |
| G135 | `27f10c65c3` | 1 / 1 / 1 | `Comu_CollectCallLinks` `#0 links` |
| G136 | `9e491e922d` | 4 / 0 / 0 | `Y_Misc_GetSmapEnemyCellOffsetX` `#0 cellSize`, `#1 enemySlot`<br>`Y_Misc_GetSmapEnemyCellOffsetZ` `#0 cellSize`<br>`Y_Misc_GetSmapPartyCellOffsetX` `#0 cellSize` |
| G137 | `87ae712236` | 2 / 0 / 0 | `K_FldDungeon_GetCellMarkerPos` `#0 x`, `#1 y` |
| G138 | `dbeb02eea7` | 1 / 1 / 1 | `frFontAppendList` `#2 moveAfter` |
| G139 | `f69da0ee3e` | 2 / 1 / 1 | `frFontMaskFlags` `#0 mask` |
| G140 | `6968105a42` | 1 / 0 / 0 | `datSetSocialLinkReversedFlag` `#1 enabled` |
| G141 | `28109725fe` | 1 / 0 / 0 | `campD8DrawSpriteTintedKeepStates` `#2 outputIndex` |
| G142 | `bfbcaae580` | 7 / 2 / 20 | `campD8GetSpriteHeight` `#0 sprite`<br>`campD8GetSpriteWidth` `#0 sprite`<br>`func_004a9d80` `#0 outXStep`, `#1 outYStep`, `#2 outOrigin`<br>`func_004ae070` `#1 scaleX`, `#2 scaleY`<br>`func_004ae0c0` `#1 offsetX`, `#2 offsetY` |
| G143 | `e8383f9933` | 3 / 0 / 0 | `uttmxFitUvToBounds` `#0 work` |
| G144 | `6545b1acfc` | 6 / 0 / 0 | `RwStreamOpen` `#0 type`, `#2 data` |
| G145 | `9bb9471270` | 6 / 0 / 0 | `func_004c1600` `#1 type`, `#2 lengthOut`, `#3 versionOut` |
| G146 | `02413922bb` | 1 / 0 / 0 | `FUN_004b7630` `#0 dictionaryDescriptor` |
| G147 | `25258e4c43` | 2 / 0 / 0 | `itfMesApplyRelocs` `#1 base`, `#2 relocs` |

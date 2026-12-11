# Recovery inventory 70: r2-btla: the reviewed round-2 names, fields, data, types and comments of the battle batch

from `p3fes-complete` `aed118bad3`, merged with `p3fes-complete` `fecb869d6e` (, enums-7: the enum constants of every r2 unit; status reference the baseline report in the main worktree) and then with `p3fes-complete` `1a32e445ef` (the batch updates before: r2-fcl, r2-calgd, r2-field; status reference the baseline report) and finally with `p3fes-complete` `015753fe53` (: r2-field and r2-calgd landed; status reference the baseline report) before the final gates (merge commits `b4e7c22a88`, `4f0fc2b3f9`, `aec93ae51a`).
Inputs: <worktree> (the reviewed list: 275 HIGH + 5 weak-replacement function names, 131 + 4 provisional, 1 local rename, 15 fields, 30 data rows, 12 type rows, 128 comments) and the
reasons in `r2rev-btla.tsv` / `r2-btla-*.tsv`. Nothing is merged or published. every build, verify and gate ran on epyc (`~/p3decomp/r2bt`, podman image `localhost/p3decomp-ci`; a
first clone `r2b` was overlaid by another batch's mistaken checkout and replaced, nothing of this batch was only there).

| kind | rows in the list | applied |
| --- | ---: | ---: |
| function names, HIGH (H1-H18 + H-W) | 280 | **280** (3 under another name than the list gives: see "Differences") |
| function names, PROVISIONAL (P1-P18 + P-W) | 135 | **134** (`btlTargetClearWork` -> `btlActionClearMessageId` is not applied: its signature change breaks MATCH) |
| local rename (L1) | 1 | **1** (`noFlee` -> `escapeSucceeded`, 5 uses) |
| fields (F1) | 15 | **15** |
| data (D1) | 30 | **29** (`DAT_006935c0` is the list's inline-literal row: inlining breaks MATCH) |
| types (T1) | 12 | **11 of 12** (the pool row is not applied) + the `BtlEffectNode.effect` row of T-BF3 |
| comments (C1) | 128 | **128** (3 completed where the list cuts them at `...`) |

## Commits

| commit | what |
| --- | --- |
| `596af5b32c` | r2-btla: the file-local inline btlOrderFinishAction of btlOrder.c becomes btlOrderFinishActionBody (frees the name for the public body 0x29abe0) |
| `50645b38b0` | r2-btla H1: btlFormation.c: 13 names (btlFormationPlaceNewUnit, Init/DestroyTurnPacket, the placement routines PlaceAround*/PlaceAt*, GetEntryRotation, UpdateEntryEffects, DrawEntries) |
| `f4bd0f549c` | r2-btla P1: btlFormation.c: 6 PROVISIONAL names (rename.py provisional entries: registry line, ledger row, tag) |
| `8dc8e7f7db` | r2-btla H2: btlUnit.c: 12 HIGH names |
| `7b799b77b6` | r2-btla P2: btlUnit.c: 2 PROVISIONAL names (rename.py provisional entries: registry line, ledger row, tag) |
| `067a51db2f` | r2-btla H3: btlAICommand.c: 8 HIGH names |
| `073bbabd94` | r2-btla P4: btlAIScript.c: 11 PROVISIONAL names (rename.py provisional entries: registry line, ledger row, tag) |
| `3a3545755f` | r2-btla H5: btlOrder.c: 8 HIGH names |
| `920b7f9120` | r2-btla P5: btlOrder.c: 2 PROVISIONAL names (rename.py provisional entries: registry line, ledger row, tag) |
| `cb6e21c9a5` | r2-btla H4: btlAIScript.c: 38 HIGH names |
| `2ddab7785b` | r2-btla H6: btlMain.c: 6 HIGH names |
| `f6a1f255c3` | r2-btla P6: btlMain.c: 1 PROVISIONAL names (rename.py provisional entries: registry line, ledger row, tag) |
| `b26f52f68a` | r2-btla H7: btlCamera.c: 11 HIGH names |
| `25b8838749` | r2-btla P7: btlCamera.c: 11 PROVISIONAL names (rename.py provisional entries: registry line, ledger row, tag) |
| `2987b91fab` | r2-btla H8: btlEffect.c: 24 HIGH names |
| `9aa6021d67` | r2-btla P8: btlEffect.c: 25 PROVISIONAL names (rename.py provisional entries: registry line, ledger row, tag) |
| `67cc8bc107` | r2-btla H9: btlTarget.c: 20 HIGH names |
| `60f53ca852` | r2-btla P9: btlTarget.c: 8 PROVISIONAL names (rename.py provisional entries: registry line, ledger row, tag) |
| `1257851020` | r2-btla H10: btlEfficacy.c: 19 HIGH names |
| `61239dc017` | r2-btla P10: btlEfficacy.c: 3 PROVISIONAL names (rename.py provisional entries: registry line, ledger row, tag) |
| `9c78f2f02a` | r2-btla H11: btlSupport.c: 15 HIGH names |
| `4caa7649ee` | r2-btla P11: btlSupport.c: 13 PROVISIONAL names (rename.py provisional entries: registry line, ledger row, tag) |
| `a8ee7393b3` | r2-btla H12: btlBossElizabeth.c: 16 HIGH names |
| `c4322ffc49` | r2-btla P12: btlBossElizabeth.c: 13 PROVISIONAL names (rename.py provisional entries: registry line, ledger row, tag) |
| `58a3cd37b8` | r2-btla H13: btlVoice.c: 73 HIGH names |
| `fefc84f8b5` | r2-btla P13: btlVoice.c: 30 PROVISIONAL names (rename.py provisional entries: registry line, ledger row, tag) |
| `6fd0e5db5b` | r2-btla H14: k_battle.c: 6 HIGH names |
| `5dbdbe3d78` | r2-btla P14: k_battle.c: 1 PROVISIONAL names (rename.py provisional entries: registry line, ledger row, tag) |
| `1031a38cca` | r2-btla H15: battle.c: 3 HIGH names |
| `f6b570216e` | r2-btla H16: btlAction.c: 1 HIGH names |
| `d34d53a3da` | r2-btla P16: btlAction.c: 1 PROVISIONAL names (rename.py provisional entries: registry line, ledger row, tag) |
| `acab938ae9` | r2-btla P17: btlBoss.c: 3 PROVISIONAL names (rename.py provisional entries: registry line, ledger row, tag) |
| `282a11ac8b` | r2-btla H18: btlPacket.c: 2 HIGH names |
| `10fd275612` | r2-btla P18: btlPacket.c: 1 PROVISIONAL names (rename.py provisional entries: registry line, ledger row, tag) |
| `a5a26b9df8` | r2-btla H-W: btlEffect.c, btlTarget.c, btlUnit.c: 5 HIGH names |
| `f75c77a5f7` | r2-btla P-W: btlEfficacy.c: 3 PROVISIONAL names (rename.py provisional entries: registry line, ledger row, tag) |
| `ff5e7a2be9` | r2-btla L1: btlActionUpdateStateEscape local noFlee -> escapeSucceeded (5 uses; cross-batch with r2-calgd's datCalcRollEscape reading) |
| `e642c9e036` | r2-btla P12 fix: btlAction.c drops its two typed aliases (func_0027f410 / btlBossSelectActionPacket(s16) -> s32): the rename joined the alias with the header's BtlPacketUpdateFunc btlBossSelectActionPacket and the call uses btlPacketCreateCallbackPacket; btlAction.c 93/93 MATCH, 0 differences |
| `6312323054` | r2-btla F1: 15 HIGH struct fields (Battle.reinforceQueued, BtlAction.oneMoreCount / resultFlags / voiceEventId, BtlCommandRecord.lightColor / charTint / hitSpacing, BtlUnit.personaDrawFlag / holdStartFrame / holdFramesLeft, BtlUnitAnimInfo.holdFrames, BtlCharRecord.personaAlpha, BtlSkillData.damageClass, BtlPacket.elapsed, BtlCa |
| `56805692bf` | r2-btla D1: 29 HIGH data names (gBtlAiDefaultCommand, gBtlBossAnimRecords, the attack-down / assist / boss camera tables, gBtlSoundEventSelectors, gBtlVoiceSelectors, gBtlSupportVoiceBankFiles, gBtlUnitAnimIndexTable, gBtlOrderPartyLotWeights (gp-relative, registered at 0x7cc608), sBtlUnitLookAtBlendRot) |
| `647b31f571` | r2-btla T1 (1/2): MATCH-gated types: btlActionCreateWithUnit takes DatUnit*, btlBossCreateModePacket's work is BtlAction*, FUN_002a32f0 / btlBossIsErebusSingleTargetSpecial take BtlCamera*, btlEffectCreateFadeOutPacket's packet is BtlPacket*, btlFormationEntryCopySelected takes BtlTargetSelection*, BtlTarget.procedureTask is Kwl |
| `48b97a05d7` | r2-btla T1 (2/2): btlFormation effect-handle typing (prerequisite of r2-engui's five mdl names): BtlFormationResourceEntry.resource is a union { offset, reference, effect } (the packed kind-FF reference is the third meaning), BtlFormationWork.items and the item-table locals are MdlEffectRoot**, BtlEffectNode.effect is MdlEffectR |
| `f6b1f75c52` | r2-btla: name_twins_allowlist / proto_conflicts_baseline lowered (func_003252a0, FUN_00325500 twin lines; btlBossSelectActionPacket, btlCameraSetCurveDuration, btlTargetQuatAngle / func_002d1f30, func_00324bd0, func_003252a0, mdlEffectApplyPackedColor, mdlEffectSetChildScales: the declarations agree now, 8 lines gone) |
| `e073fbc306` | r2-btla C1: 126 header comments (the accepted / corrected rows of the review: 124 added above the function (above its provisional tag), 2 replace the old one-liners of the voice selector 13 and btlVoiceIsFirstPersonaSummonVoicePending) |
| `27f3e7f29d` | r2-btla R01: name_reviewed ledger rows (309: the 275 + 5 HIGH function names, the 29 data names; right, high, r2rev-btla) and the truth-gate baseline pruned of the outlier lines the new btlEffect / btlTarget names resolve |
| `5d20495e93` | r2-btla: defuse_allowlist loses the btlFormation.c / mdlEffectSetChildScales line (the call has the callee's two arguments now) |
| `13405370c1` | r2-btla: the comment of the fusion spell message packet update (0x2bdcd0) says what it does (was 'command panel hide/show'); one for its creator |
| `05ad139fbb` | r2-btla: docs respelled for the renamed addresses (docs/matching-levers.md, naming.md, recovery_playbook.md, tu_split.md; lines about Persona 4 symbols untouched; not batch notes, CONTRIBUTING, AGENTS.md) |
| `2c7fd14805` | r2-btla: gate fixes after the first gate run: FUN_003252a0 takes void* (like FUN_003257e0 / FUN_00325d60: no argument casts at the u8* callers of mdlEffect.c, which the argcast gate refuses), the BtlFormationResourceEntry.resource union is tagged by kind, argcast_allowlist drops the casts the typing removed and follows gBtlAiDef |
| `5cffb8fb20` | r2-btla C1: btlCameraFrameActionTargeting's comment replaced by the r3 reviewer's corrected text (the persona becomes the camera animUnit in both framings; the side-view pair only selects the raised framing), quoting the names the r3 apply gives FUN_002a3420 / FUN_002a3380 |
| `b4e7c22a88` | Merge p3fes-complete fecb869d6e (: enums-7) into a work branch |
| `4a2b9af48d` | r2-btla: readability ratchet (Graphics/Model untyped_decl): three void* parameters every caller passes one struct pointer to are typed (mdlEffectQueueGeometryBlock -> EffGeometryBlock*, mdlEffectCopyRecord destination -> MdlEffectNode*, mdlEffectResolveChildOrientation target -> EffectVuVector*) against the three that the btlFor |
| `ce742ffc1e` | r2-btla: gate fixes after the merge: BTL_CROSSFADE_SLOT names the slot 8 that every battle crossfade caller passes (readability ratchet: the weak rename btlEffectCreateCrossfadePacket unified two spellings of the key; 5 + 3 sites named), btlAction.h line endings, BtlFormationState's outer union tagged, func_00324bd0's local decl |
| `4f0fc2b3f9` | Merge p3fes-complete 1a32e445ef (batch updates before: r2-fcl, r2-calgd, r2-field...) into a work branch |
| `2ae42e0c7f` | r2-btla: btlFormationCopyRecord takes the record as void* (no const): the call of the effect builder needs no argument cast, func_00324bd0's declaration agrees with the header again |
| `3605384e78` | r2-btla: btlFormationCopyRecord's record is a u8* (the formation file image; its callers hold void*): the offset arithmetic needs no cast |
| `6e52db8c29` | r2-btla: readability baseline lowered on the merged tree (python tools/readability.py --update --write-docs: fn_placeholder 1,635 -> 1,250, fn_ph_refs 6,893 -> 6,317, fn_nocomment 520 -> 409, fn_addr_named 242 -> 221, untyped_decl 604 -> 592, magic_site 19,973 -> 19,967, unit_findings 11 -> 5, ...; fn_provisional 134 of this lan |
| `dd2fd52946` | Merge branch 'p3fes-complete' into a work branch |
| `512cc56599` | r2-btla: batch notes (docs/notes/recovery-inventory-70.md) |
| `9e06b58ebf` | r2-btla: batch notes: the commit table lists the batch's own first-parent history |
| `aec93ae51a` | Merge p3fes-complete 015753fe53 (: r2-field, r2-calgd) into a work branch |
| `7833ae847e` | r2-btla: readability baseline lowered on the merge (python tools/readability.py --update --write-docs; the gate passed first: no count above the baseline) |

## Method

- **Function names**: `tools/rename.py` with `--no-unit-check` (this PC does not build; epyc verified after every few groups), one plan per group and defining file (<worktree>, plans in <worktree>). HIGH rows: class `inferred`,
  reason = the proposer's one-line description (`r2-btla-functions.tsv`) with placeholders respelled with their final names; the weak-replacement rows use the reviewer's note. PROVISIONAL rows: `"source": "provisional"`, `"batch": "r2btla"`, `why` / `unsure` /
  `missing` from the list (>= 8 characters each, no placeholder names): the tool wrote the registry line, the ledger row (`config/name_reviewed.txt`, `provisional medium r2btla`) and the `// Provisional name:` tag above each marker. `old` is set when the current
  name is not a `FUN_` / `func_` spelling (`LAB_*`, `btlUnit0027f7c0`-style module-address names, the weak names), so every spelling of it, comments included, follows. The repo-wide rewrite also touched files outside the batch's units (`include/effect_vu0_internal.h`,
  `src/Kernel/h_fileSetup.c`: the two `btlCreateAnswerTableReloadTask` sites the list names, `src/Main/Battle/*` callers).
- **Fields**: the scoped libclang renamer of fields-2 (<worktree> / `f1_apply.py`, struct-owned members only): 79 uses + 14 declarations in 18 files, scanned on epyc at the committed tip right before the apply (212 units, 0 failures). The
  `BtlCommandRecord.pad_00[0]` row (an array element, not a member the renamer sees) and the four `(&action->unk_28)[1]` sites of `unk_29` by hand.
- **Data**: `tools/rename_data.py` (unit check on epyc) for the 27 `DAT_` / `D_` rows; the gp-spelled `gp0xffff9918` (`gBtlOrderPartyLotWeights`, registered at 0x007cc608 = `_gp - 0x66e8`, `type:data size:0x8`) and the file-static `gUnk_007cad7c` by hand.
- **Types**: by hand with the compile / verify loop of epyc (full verify against `merged571.json` after each step); a retype that moved a byte was dropped.
- **Comments**: <worktree> (adapted from the w4 / w5 / w6 batches'): above the function, above its `// Provisional name:` tag (the tag must stay directly above the marker), `/* */` wrapped at 118 columns, the file's own line ending; a function that
  already has a description is skipped and reported (none was); placeholders of renamed addresses respelled.
- **Verification after every step**: a full `tools/verify.py` against `merged571.json` (14,049 rows, status, `normalized_diff`, object size and window compared): 0 differences after the names (`ck3`), the fields (`ck4`), the data (`ck5`), the types (`ck6`, `ck7`).

## Differences from the list (and why)

| item | list | here | why |
| --- | --- | --- | --- |
| 0x2d0a30 | `btlAICommandScriptSetAttackSkill` | `btlAIScriptSetAttackSkill` | the truth gate's `unit` check: the body references its own `"btlAIScript.c"` assert literal, so a name that claims the `btlAICommand` module (the stem of another literal) is a finding; the rest of the family stays `btlAICommandScript*` (no literal in their bodies) |
| 0x2c0f40 | `btlAICommandCollectSideUnits` | `btlCondCollectSideUnits` | the truth gate's `outlier` check: the second `btlAICommand*` name in `btlEffect.c` (beside the debt-listed `btlAICommandAnySideUnitMatches`); the function counts / lists the units a `btlCond_*` predicate accepts |
| 0x1d8b00 | `K_Encount_CreateBattleTask` | `K_Battle_CreateBattleTask` | the truth gate's `unit` check: the body references its own `"k_battle.c"` literal and the name claimed `k_encount.c`; the siblings (`K_Encount_UpdateBattleTask`, ...) carry no literal and keep their names |
| 0x2fe0b0 / 0x2fe780 | `btlFadeDrawScreenQuad` / `btlFadeDrawFan` | `btlScreenFadeDrawQuad` / `btlScreenFadeDrawFan` | the truth gate's `outlier` check (two `btlFade*` names in `btlBossElizabeth.c`); the provisional `unsure` / `missing` texts say 'screen fade' instead of the module word |
| 0x2bdcd0 / 0x2bddd0 | `btlEffect{Update,Create}CommandResumePacket`, why / unsure / missing speak of a 'first-time unit command tutorial' | `btlEffect{Update,Create}FusionSpellMessagePacket`, texts rewritten | the parent's cross-batch note (r2rev-btlb): the packet shows the FUSION SPELL message after a persona change. Read from the code: `btlEffect.c` `FUN_002bdcd0` polls `bpRootIsCurrentUnitTutorialPending` -> `bcmIsCurrentUnitTutorialPending` -> `datCalcGetAvailableFusionSpell` recipe row -> `func_00249650(row[0])` (the unlock-flag pending check), case 0 opens the message (`FUN_001FEAB0` -> `func_00249420(recipe row)`, panel flag 0x1000) with Rush suspended, case 1 waits for flag 0x1000 to clear. The old why / unsure / missing quoted the tutorial reading: replaced, and the in-tree comment of the update ('command panel hide/show packet') rewritten. r2apply-btlb renames the two callees (`...CurrentUnitTutorialPending` -> `...FusionSpellMessagePending`, call site `btlEffect.c:1520`, which this batch does not touch): expect a name-only conflict there |
| 0x2d5e00 | provisional `btlActionClearMessageId` with the `BtlAction*` signature | **not applied** | the signature change is not MATCH: the retail body stores at `0x14(a0)` of a pointer into the action (`&action->resultCount`), the `BtlAction*` form stores at `0xdc(a0)` (`btlActionClearMessageId` nd 1, `btlActionInitStateStart` MISMATCH nd 1436, measured). The row's own condition ("do not rename alone") holds: the name `btlTargetClearWork` stays |
| DAT_006935c0 | inline literal `"\007"` | **not applied** | `tools/lit_accept.py`: `btlMainInitStateRevivalMes` MATCH -> MISMATCH (the pooled literal does not land where retail's copy is); the object keeps its extern and its placeholder name |
| pool row (T1) | `btlEffectAllocEntry` / `btlEffectFreeEntry` `int pool` -> `BtlEffectNodePool*` | not applied | the type exists in six duplicate `*TwinTypes.h` definitions beside `BtlEffectPool`: a types job; `BtlEffectNode.formation` stays `u8*` too (`BtlFormationWork` is local to `btlFormation.c`) |
| C1 texts cut at `...` | `btlAICommandPickSkillClosestToKill`, `btlMainUpdateUnitLight`, `btlOrderUpdate` | completed from the bodies / the proposer's description | the list's text stops at `and...` / `for...` / `,...` |
| btlAction.c aliases | - | `func_0027f410(s32, BtlAction*)` and `extern s32 btlBossSelectActionPacket(s16)` removed | renaming 0x2fded0 joined the local typed alias with the header's `BtlPacketUpdateFunc btlBossSelectActionPacket(s16)` (93 COMPILE_ERRORs in `btlAction.c`): the call uses the header prototype and `btlPacketCreateCallbackPacket` |
| btlTargetQuatAngle | - | `func_002d1f30` aliases of `btlCamera.c` / `btlVoice.c` and the `const void*` declaration fold into one `btlTargetQuatAngle(const RtQuat*, const RtQuat*)` (btlTarget.h) | the T1 row's retype exposed the three spellings |
| 0x2a79f0 comment | C1 row 518 ('when the persona gate functions allow it the unit's persona becomes the camera's animUnit') | the r3 reviewer's corrected text (`R3-APPLY-low.tsv`, C-group row for 0x2a79f0) | the persona becomes the animUnit in both framings; the gate pair (`btlCameraPrefersSkillSideView` / `btlCameraAllowsSkillSideView`, the names r3's apply gives `FUN_002a3420` / `FUN_002a3380`) only selects the raised framing. The comment quotes those final names; the two functions keep their placeholder names here (LOW rows of this batch) |
| FUN_003252a0 | `MdlEffectRoot*` parameter | `void*` | see the btlFormation typing section |
| btlOrderActionSkipsStartHome | provisional tag text quoted `unk_28/unk_29` | tag and registry `unsure` / `why` / `missing` respelled (`oneMoreCount`, `unk_29`) | the F1 rename made the text stale; the tag must equal the registry's `unsure` part |

## Merge with (enums-7)

37 conflict hunks in 9 files, every one a line where this batch's rename met enums-7's constant (`FUN_00287b20(unit, BTLUNIT_MODEL_CUE_HOLD)` against `btlUnitApplyModelMode(unit, 4)`, `FUN_002d6130(action)` + `BTLVOICE_SELECT_HIT_LANDED` against `btlActionDamagesUnblocked(action)` + `0xe`, ...): resolved as theirs (the constants), then a token pass respelled every placeholder / old spelling of
this batch's addresses that the merge had brought back (10 spellings, 38 sites in `btlAction.c`, `btlMain.c`, `btlUnit.c`, `btlVoice.c`, `mdlEffect.c`, `bcm_main.c`) and the four `action->unk_ca` of lines enums-7 touched became `resultFlags`. `include/Battle/btlAction.h`: `voiceEventId` keeps enums-7's `BtlSoundEvent` comment, `queuedState`'s comment says `btlOrderUpdate`;
`btlFormationState.h` keeps both the `struct MdlEffectRoot;` forward declaration and the placement enum. Verify after the merge: 14,049 rows, 0 differences vs `merged572.json`.

The second merge (`1a32e445ef`) had one textual conflict class: the three append-only registries (`config/name_reviewed.txt`, `name_sources.txt`, `symbols_recovered.txt`) that every batch appends to: both sides' lines kept (`git merge-file --union`); `name_audit --gate`, `name_dupes`, `provisional.py check` (282 provisional names: 134 of this batch) and `defuse_check` pass on the result; `btlEfficacy.c` merged automatically.

The third merge (`015753fe53`) had 13 conflicting files: the three append-only registries (both sides kept), `config/readability_baseline.json` / `docs/readability.md` (theirs, lowered again afterwards), `name_twins_allowlist.txt` (both lines dropped: the pairs are gone) and `retail_view_allowlist.txt` (theirs with this batch's names respelled), and six source files where r2-calgd / r2-field's renames met this batch's:
`datCalc.h` (`datCalcGetFusionSpellRecipe`, `datCalcCanKnockDown`), `y_misc_internal.h`, `btlCamera.c` (`btlTargetIsAnswerLeader` over their `datCalcGetWeaponAttackVariant`; `FUN_002a32f0(camera)`), `datCalc.c` (`gBtlSkillTable[..].damageClass`), `y_stparts.c` (`K_Encount_FindTaskOfUnit` beside their `gYEngagingEnemyRow`), `btlOrder.c` (`gBtlOrderPartyLotWeights` beside their `DatUnit*` prototype). A token pass respelled the three placeholders of this batch's addresses the merge brought back; verify after the merge: 14,049 rows, 0 differences vs `merged575.json`.

## The btlFormation typing (prerequisite of r2-engui's five mdl names)

T-BF1 / T-BF2 / T-BF3 and the `BtlEffectNode.effect` row, one MATCH-gated commit (`T1 (2/2)`): `BtlFormationResourceEntry.resource` is `union { u32 offset; u32 reference; struct MdlEffectRoot* effect; }` (the packed kind-0xff reference is the third meaning,
as the review found); `BtlFormationWork.items` and the locals of `btlFormationCopyRecord`, `btlFormationResetState`, `btlFormationUpdateEntryEffects`, `btlFormationDrawEntries` are `MdlEffectRoot` handles; `BtlEffectNode.effect` is `struct MdlEffectRoot*`; `FUN_003252a0` takes
`void*` like its siblings `FUN_003257e0` / `FUN_00325d60` (the list says `MdlEffectRoot*`: the four `u8*` call sites of `mdlEffect.c` then need pointer casts, which the argcast gate refused in the first gate run); `FUN_00325500`, `mdlEffectApplyPackedColor` and `mdlEffectSetChildScales` are declared once in `mdlEffect.h` (the call in `btlFormationUpdateEntryEffects`
lost the ignored `mode` argument; `defuse_allowlist` line gone); the old-style externs of `btlEffect.c` / `btlFormation.c` are gone. **Left for r2-engui's run (c)**: the five functions 0x324bd0 / 3257e0 / 325920 / 325c10 / 325d60 keep their local `func_`
declarations in `btlFormation.c`, now typed with `struct MdlEffectRoot*` handles (the header declares them under their `FUN_` spelling with `void*` / `f32*` parameters); engui's prototype change + renames replace them, and their `name_twins_allowlist` lines are still
there for that run (`proto_conflicts_baseline` lines of `func_00324bd0` / `func_003252a0` are gone: the declarations agree). Verified MATCH: `btlFormationCopyRecord` (0x2b90d0), `btlFormationSetState`, `btlFormationResetState`, `btlFormationUpdateEntryEffects`, `btlFormationDrawEntries`,
the five `FUN_003257e0` sites of `btlEffect.c`.

## What was applied

### By group

| group | file | names | provisional |
| --- | --- | ---: | ---: |
| H1-btlFormation | btlFormation.c | 13 | 0 |
| P1-btlFormation | btlFormation.c | 6 | 6 |
| H2-btlUnit | btlUnit.c | 12 | 0 |
| P2-btlUnit | btlUnit.c | 2 | 2 |
| H3-btlAICommand | btlAICommand.c | 8 | 0 |
| H4-btlAIScript | btlAIScript.c | 38 | 0 |
| P4-btlAIScript | btlAIScript.c | 11 | 11 |
| H5-btlOrder | btlOrder.c | 8 | 0 |
| P5-btlOrder | btlOrder.c | 2 | 2 |
| H6-btlMain | btlMain.c | 6 | 0 |
| P6-btlMain | btlMain.c | 1 | 1 |
| H7-btlCamera | btlCamera.c | 11 | 0 |
| P7-btlCamera | btlCamera.c | 11 | 11 |
| H8-btlEffect | btlEffect.c | 24 | 0 |
| P8-btlEffect | btlEffect.c | 25 | 25 |
| H9-btlTarget | btlTarget.c | 20 | 0 |
| P9-btlTarget | btlTarget.c | 8 | 8 |
| H10-btlEfficacy | btlEfficacy.c | 19 | 0 |
| P10-btlEfficacy | btlEfficacy.c | 3 | 3 |
| H11-btlSupport | btlSupport.c | 15 | 0 |
| P11-btlSupport | btlSupport.c | 13 | 13 |
| H12-btlBossElizabeth | btlBossElizabeth.c | 16 | 0 |
| P12-btlBossElizabeth | btlBossElizabeth.c | 13 | 13 |
| H13-btlVoice | btlVoice.c | 73 | 0 |
| P13-btlVoice | btlVoice.c | 30 | 30 |
| H14-k_battle | k_battle.c | 6 | 0 |
| P14-k_battle | k_battle.c | 1 | 1 |
| H15-battle | battle.c | 3 | 0 |
| H16-btlAction | btlAction.c | 1 | 0 |
| P16-btlAction | btlAction.c | 1 | 1 |
| P17-btlBoss | btlBoss.c | 3 | 3 |
| H18-btlPacket | btlPacket.c | 2 | 0 |
| P18-btlPacket | btlPacket.c | 1 | 1 |
| H-W-btlEffect | btlEffect.c | 1 | 0 |
| H-W-btlTarget | btlTarget.c | 1 | 0 |
| H-W-btlUnit | btlUnit.c | 3 | 0 |
| P-W-btlEfficacy | btlEfficacy.c | 3 | 3 |

### Function names

### H1-btlFormation (btlFormation.c): 13 names

| address | was | now |
| --- | --- | --- |
| 002b77c0 | `func_002b77c0` | `btlFormationPlaceNewUnit` |
| 002b8970 | `LAB_002b8970` | `btlFormationInitTurnPacket` |
| 002b8b50 | `LAB_002b8b50` | `btlFormationDestroyTurnPacket` |
| 002b99d0 | `func_002b99d0` | `btlFormationPlaceAroundUnit` |
| 002b9b00 | `func_002b9b00` | `btlFormationPlaceAtHelper` |
| 002b9c00 | `func_002b9c00` | `btlFormationPlaceAtWeaponHelper1` |
| 002b9d40 | `func_002b9d40` | `btlFormationPlaceAtWeaponHelper0` |
| 002b9e80 | `func_002b9e80` | `btlFormationPlaceAroundAllUnits` |
| 002b9f30 | `func_002b9f30` | `btlFormationPlaceAroundOwnSide` |
| 002ba000 | `func_002ba000` | `btlFormationPlaceAroundOpposingSide` |
| 002ba0f0 | `func_002ba0f0` | `btlFormationGetEntryRotation` |
| 002ba3a0 | `func_002ba3a0` | `btlFormationUpdateEntryEffects` |
| 002ba900 | `func_002ba900` | `btlFormationDrawEntries` |

### P1-btlFormation (btlFormation.c): 6 names

| address | was | now |
| --- | --- | --- |
| 002b8dc0 | `func_002b8dc0` | `btlFormationUpdateReformPacket` |
| 002b8f40 | `btlFormation002b8f40` | `btlFormationCreateReformPacket` |
| 002bb050 | `func_002bb050` | `btlFormationInitSelfEffectPacket` |
| 002bb0b0 | `func_002bb0b0` | `btlFormationUpdateSelfEffectPacket` |
| 002bb290 | `func_002bb290` | `btlFormationDestroySelfEffectPacket` |
| 002bb2f0 | `func_002bb2f0` | `btlFormationCreateSelfEffectPacket` |

### H2-btlUnit (btlUnit.c): 12 names

| address | was | now |
| --- | --- | --- |
| 0027f7c0 | `btlUnit0027f7c0` | `btlUnitGetHomeAndFocus` |
| 00283750 | `func_00283750` | `btlUnitGetAnimHoldFrames` |
| 00283c00 | `btlUnit00283c00` | `btlUnitSetAnimFrame` |
| 00283c70 | `func_00283c70` | `btlUnitGetAttackPartCount` |
| 00283e40 | `func_00283e40` | `btlUnitGetAttackPartInterval` |
| 00284f50 | `btlUnit00284f50` | `btlUnitCreateAnimBlendPacket` |
| 00286380 | `func_00286380` | `btlUnitInitCueLoadPacket` |
| 002863f0 | `func_002863f0` | `btlUnitUpdateCueLoadPacket` |
| 00287860 | `func_00287860` | `btlUnitReleaseResources` |
| 00287b20 | `FUN_00287b20` | `btlUnitApplyModelMode` |
| 00287cf0 | `FUN_00287cf0` | `btlUnitRestoreModelMode` |
| 002880e0 | `btlUnit002880e0` | `btlUnitSetPersonaDrawFlag` |

### P2-btlUnit (btlUnit.c): 2 names

| address | was | now |
| --- | --- | --- |
| 00280390 | `func_00280390` | `btlUnitGetGeometry9CenterTowardTarget` |
| 00283fe0 | `func_00283fe0` | `btlUnitGetAttackPartHitFrames` |

### H3-btlAICommand (btlAICommand.c): 8 names

| address | was | now |
| --- | --- | --- |
| 002c48a0 | `func_002c48a0` | `btlAICommandPickSkillClosestToKill` |
| 002c4a90 | `func_002c4a90` | `btlAICommandPickItemClosestToKill` |
| 002c4c80 | `func_002c4c80` | `btlAICommandPickSkillClosestToFullHeal` |
| 002c4e50 | `func_002c4e50` | `btlAICommandPickItemClosestToFullHeal` |
| 002c5030 | `func_002c5030` | `btlAICommandPickAttackSkill` |
| 002c5380 | `func_002c5380` | `btlAICommandPickRecoverySkill` |
| 002c59d0 | `func_002c59d0` | `btlAICommandPickRecoveryItem` |
| 002c5fc0 | `func_002c5fc0` | `btlAICommandPickSkillOfElement` |

### H4-btlAIScript (btlAIScript.c): 38 names

| address | was | now |
| --- | --- | --- |
| 002c6300 | `func_002c6300` | `btlAICommandPickItemOfElement` |
| 002c65d0 | `func_002c65d0` | `btlAICommandPickTargetByInjury` |
| 002c6a00 | `func_002c6a00` | `btlAICommandSetCommandFromWord` |
| 002c7250 | `func_002c7250` | `btlAICommandHasProcedure` |
| 002c74e0 | `func_002c74e0` | `btlAICommandScriptSetWaitMessage` |
| 002c7540 | `func_002c7540` | `btlAICommandScriptSetSummonAction` |
| 002c75d0 | `func_002c75d0` | `btlAICommandScriptSetSummonAction2` |
| 002c9ce0 | `func_002c9ce0` | `btlAICommandSideIdQueryMyHojo` |
| 002ca900 | `func_002ca900` | `btlAICommandOppSideIdQueryMyHojo` |
| 002cc330 | `func_002cc330` | `btlAICommandScriptQueryIsInTurnOrder` |
| 002cd4e0 | `func_002cd4e0` | `btlAICommandScriptPickAppointFromHead` |
| 002cd7f0 | `func_002cd7f0` | `btlAICommandScriptSwitchAffinity` |
| 002ce010 | `func_002ce010` | `btlAICommandActorQueryMyHojo` |
| 002ce090 | `func_002ce090` | `btlAICommandScriptWeaponWouldKill` |
| 002ce170 | `func_002ce170` | `btlAICommandScriptHasSkillOfElement` |
| 002ce5c0 | `func_002ce5c0` | `btlAICommandScriptFindWeakUnitId` |
| 002ceb20 | `func_002ceb20` | `btlAICommandScriptFindAllyWithoutHojoUnitId` |
| 002cec30 | `func_002cec30` | `btlAICommandScriptFindOppWithoutHojoUnitId` |
| 002ced60 | `func_002ced60` | `btlAICommandScriptFindHighestLevelOppUnitId` |
| 002cef10 | `func_002cef10` | `btlAICommandScriptFindHighestLevelNomalUnitId` |
| 002cf070 | `func_002cf070` | `btlAICommandScriptFindRandomHealthyNomalUnitId` |
| 002cf1d0 | `func_002cf1d0` | `btlAICommandScriptFindHighestLevelImmuneUnitId` |
| 002cf340 | `func_002cf340` | `btlAICommandScriptCountHealthyNomalUnits` |
| 002cf450 | `func_002cf450` | `btlAICommandScriptFindLowestHpWeakUnitId` |
| 002cf580 | `func_002cf580` | `btlAICommandScriptFindLowestHpWeakStUnitId` |
| 002cf6b0 | `func_002cf6b0` | `btlAICommandScriptFindLowestHpWeakDwUnitId` |
| 002cfb20 | `func_002cfb20` | `btlAICommandScriptFindLowestHpNomalUnitId` |
| 002cfc50 | `func_002cfc50` | `btlAICommandScriptFindLowestHpNomalStUnitId` |
| 002cfd80 | `func_002cfd80` | `btlAICommandScriptFindLowestHpNomalDwUnitId` |
| 002cffc0 | `func_002cffc0` | `btlAICommandScriptFindElementTargetIsWeakTo` |
| 002d0150 | `func_002d0150` | `btlAICommandScriptFindHeadSelectedOrRandomEcUnitId` |
| 002d0270 | `func_002d0270` | `btlAICommandScriptFindLowestHpEcWithAttackUnitId` |
| 002d05c0 | `func_002d05c0` | `btlAICommandScriptSetSummonSkillAction` |
| 002d0720 | `func_002d0720` | `btlAICommandScriptQueueBoss1A4SceneB` |
| 002d0860 | `func_002d0860` | `btlAICommandScriptQueryBossActionReady` |
| 002d0a30 | `func_002d0a30` | `btlAIScriptSetAttackSkill` |
| 002d0ac0 | `func_002d0ac0` | `btlAICommandScriptQueryBossFlag` |
| 002d0af0 | `func_002d0af0` | `btlAICommandScriptSetBossSkillAction` |

### P4-btlAIScript (btlAIScript.c): 11 names

| address | was | now |
| --- | --- | --- |
| 002cd8c0 | `func_002cd8c0` | `btlAICommandScriptSetUnitFlag10` |
| 002cd940 | `func_002cd940` | `btlAICommandScriptSetUnitFlag20` |
| 002cda10 | `func_002cda10` | `btlAICommandScriptGetAffinityId` |
| 002cded0 | `func_002cded0` | `btlAICommandScriptGetSkillElement` |
| 002ce440 | `func_002ce440` | `btlAICommandScriptGetUnitIdBySide` |
| 002cfeb0 | `func_002cfeb0` | `btlAICommandScriptFindSelectedOrRandomEcUnitId` |
| 002d03e0 | `func_002d03e0` | `btlAICommandScriptFindLowestHpPcInRangeUnitId` |
| 002d06e0 | `func_002d06e0` | `btlAICommandScriptQueueBoss1A4Char115Scene` |
| 002d0760 | `func_002d0760` | `btlAICommandScriptSetBossSpecialAction` |
| 002d0970 | `func_002d0970` | `btlAICommandScriptGetBossVoiceCueId` |
| 002d09d0 | `func_002d09d0` | `btlAICommandScriptSetBossPersonaChangeAction` |

### H5-btlOrder (btlOrder.c): 8 names

| address | was | now |
| --- | --- | --- |
| 0029a4f0 | `FUN_0029a4f0` | `btlOrderMoveActionToBack` |
| 0029a750 | `FUN_0029a750` | `btlOrderRebuild` |
| 0029abe0 | `FUN_0029abe0` | `btlOrderFinishAction` |
| 0029adf0 | `FUN_0029adf0` | `btlOrderContainsAction2` |
| 0029ae40 | `btlOrder0029ae40` | `btlOrderUpdate` |
| 0029b040 | `FUN_0029b040` | `btlOrderStart` |
| 0029b070 | `FUN_0029b070` | `btlOrderStop` |
| 0029b0c0 | `func_0029b0c0` | `btlOrderIsRegularTurn` |

### P5-btlOrder (btlOrder.c): 2 names

| address | was | now |
| --- | --- | --- |
| 0029a3e0 | `FUN_0029a3e0` | `btlOrderActionSkipsStartHome` |
| 0029ac70 | `FUN_0029ac70` | `btlOrderFinishInterruptAction` |

### H6-btlMain (btlMain.c): 6 names

| address | was | now |
| --- | --- | --- |
| 0029e370 | `btlMain0029e370` | `btlMainDestroyScene` |
| 0029e3c0 | `FUN_0029e3c0` | `btlMainDestroySceneAndDisableLights` |
| 0029ec00 | `FUN_0029ec00` | `btlMainGetCommandLightColor` |
| 0029ec50 | `FUN_0029ec50` | `btlMainGetCommandCharTint` |
| 0029ee20 | `func_0029ee20` | `btlMainUpdateUnitLight` |
| 002a3160 | `FUN_002a3160` | `btlCameraSetCurveDurationLinear` |

### P6-btlMain (btlMain.c): 1 names

| address | was | now |
| --- | --- | --- |
| 0029f760 | `FUN_0029f760` | `btlMainUpdateFieldLightBlendPacket` |

### H7-btlCamera (btlCamera.c): 11 names

| address | was | now |
| --- | --- | --- |
| 002a3550 | `FUN_002a3550` | `btlCameraIsFusionSpell` |
| 002a3820 | `FUN_002a3820` | `btlCameraCommandHasFlag4000` |
| 002a4470 | `FUN_002a4470` | `btlCameraKeyFrameCopy` |
| 002a44b0 | `FUN_002a44b0` | `btlCameraKeyFrameCopy2` |
| 002a44f0 | `FUN_002a44f0` | `btlCameraKeyFrameCopy3` |
| 002add10 | `func_002add10` | `btlCameraBuildCommandFramePair` |
| 002b0280 | `FUN_002b0280` | `btlCameraAttackLongBuildFrames` |
| 002b21f0 | `FUN_002b21f0` | `btlCameraAttackDownEBuildFrames` |
| 002b4db0 | `FUN_002b4db0` | `btlCameraRoundupUpdateFrame` |
| 002b6070 | `FUN_002b6070` | `btlCameraBuildTargetOnlyFrames` |
| 002b6490 | `func_002b6490` | `btlCameraRestoreSeqTable` |

### P7-btlCamera (btlCamera.c): 11 names

| address | was | now |
| --- | --- | --- |
| 002a42a0 | `FUN_002a42a0` | `btlCameraClearUnitFadeFlags` |
| 002aa2b0 | `func_002aa2b0` | `btlCameraSkillExecPcBuildFrames` |
| 002ab2a0 | `func_002ab2a0` | `btlCameraSkillExecPcUpdateAnim` |
| 002ab330 | `func_002ab330` | `btlCameraSkillExecPcBuildFramesAlt` |
| 002ac920 | `func_002ac920` | `btlCameraSkillExecEcBuildFrames` |
| 002acf90 | `func_002acf90` | `btlCameraSkillExecEcBuildFramesAlt` |
| 002ae740 | `func_002ae740` | `btlCameraTargetBuildFramesA` |
| 002aef80 | `func_002aef80` | `btlCameraTargetBuildFramesB` |
| 002b64d0 | `FUN_002b64d0` | `btlCameraAttackDownPApplyEntry` |
| 002b6bf0 | `FUN_002b6bf0` | `btlCameraB64InitWork` |
| 002b6cd0 | `FUN_002b6cd0` | `btlCameraB64GetCurrentEntry` |

### H8-btlEffect (btlEffect.c): 24 names

| address | was | now |
| --- | --- | --- |
| 002bbe00 | `func_002bbe00` | `btlEffectHandleRefresh` |
| 002bc0e0 | `func_002bc0e0` | `btlEffectBadStatusToColor` |
| 002bc7b0 | `func_002bc7b0` | `btlEffectUpdateCrossfadePacket` |
| 002bd060 | `LAB_002bd060` | `btlPacketInitUnitCounter` |
| 002bd080 | `func_002bd080` | `btlPacketUpdateUnitCounter` |
| 002bd210 | `LAB_002bd210` | `btlPacketDestroyUnitCounter` |
| 002bd2e0 | `func_002bd2e0` | `btlPacketUpdateHpRatio` |
| 002bed10 | `func_002bed10` | `btlEffectReturnToCommandInput` |
| 002bf690 | `func_002bf690` | `btlEffectShowBlockedMessage` |
| 002bf850 | `func_002bf850` | `btlEffectShowBlockedMessageAttack` |
| 002bf880 | `func_002bf880` | `btlEffectShowBlockedMessageEscape` |
| 002bf8b0 | `func_002bf8b0` | `btlEffectShowBlockedMessageSkill` |
| 002bf8e0 | `func_002bf8e0` | `btlEffectShowBlockedMessageItem` |
| 002bf910 | `func_002bf910` | `btlEffectShowBlockedMessagePersona` |
| 002bf940 | `func_002bf940` | `btlEffectShowBlockedMessageWait` |
| 002bfb90 | `func_002bfb90` | `btlEffectUpdateBattlePanelLoadPacket` |
| 002bfc50 | `func_002bfc50` | `btlTimeLimitSetFrozen` |
| 002bfc70 | `func_002bfc70` | `btlTimeLimitSetPaused` |
| 002bfc90 | `func_002bfc90` | `btlTimeLimitGetSeconds` |
| 002c0070 | `func_002c0070` | `btlTargetSelectionStepWithDpad` |
| 002c08c0 | `func_002c08c0` | `btlTargetSelectionFindActionByUid` |
| 002c0a50 | `func_002c0a50` | `btlTargetSelectionSetTargetByUnitId` |
| 002c0f40 | `func_002c0f40` | `btlCondCollectSideUnits` |
| 002c1360 | `func_002c1360` | `btlCondUnitHpAtLeastPercent` |

### P8-btlEffect (btlEffect.c): 25 names

| address | was | now |
| --- | --- | --- |
| 002bb760 | `btlFormation002bb760` | `btlEffectCreateNoop` |
| 002bd5f0 | `func_002bd5f0` | `btlEffectUpdateTextMessagePacket` |
| 002bdcd0 | `func_002bdcd0` | `btlEffectUpdateFusionSpellMessagePacket` |
| 002bddd0 | `func_002bddd0` | `btlEffectCreateFusionSpellMessagePacket` |
| 002bde10 | `func_002bde10` | `btlEffectListMenuCollectSkills` |
| 002bdfb0 | `func_002bdfb0` | `btlEffectListMenuHandleInput` |
| 002be2f0 | `func_002be2f0` | `btlEffectListMenuRootOnInput` |
| 002be390 | `func_002be390` | `btlEffectListMenuRootOnDraw` |
| 002be580 | `func_002be580` | `btlEffectListMenuAttackOnInput` |
| 002be5d0 | `func_002BE5D0` | `btlEffectListMenuEscapeOnInput` |
| 002be5f0 | `func_002BE5F0` | `btlEffectListMenuWaitOnInput` |
| 002be610 | `func_002BE610` | `btlEffectListMenuSkillOnOpen` |
| 002be620 | `func_002be620` | `btlEffectListMenuSkillOnInput` |
| 002be720 | `func_002be720` | `btlEffectListMenuSkillOnDraw` |
| 002be9e0 | `func_002be9e0` | `btlEffectListMenuItemOnInput` |
| 002bea80 | `func_002bea80` | `btlEffectListMenuItemOnDraw` |
| 002bedd0 | `func_002bedd0` | `btlEffectReturnToCommandInputFromTarget` |
| 002bf970 | `btlFormation002bf970` | `btlEffectInitNoop` |
| 002bf980 | `func_002bf980` | `btlEffectDestroyNoop` |
| 002bf990 | `btlFormation002bf990` | `btlEffectUpdateNoop` |
| 002bf9a0 | `btlFormation002bf9a0` | `btlEffectDrawNoop` |
| 002bfab0 | `func_002bfab0` | `btlEffectUpdateFinishEffectPacket` |
| 002bfae0 | `func_002bfae0` | `btlEffectCreateFinishEffectPacket` |
| 002bfb20 | `func_002bfb20` | `btlEffectUpdateDefaultPacket` |
| 002c0ac0 | `func_002c0ac0` | `btlTargetSelectionChooseDefault` |

### H9-btlTarget (btlTarget.c): 20 names

| address | was | now |
| --- | --- | --- |
| 002d0c50 | `func_002d0c50` | `btlScrCmdFirstEnemyHasBuff` |
| 002d0cb0 | `func_002d0cb0` | `btlScrCmdGetEncounterFlag20` |
| 002d0d00 | `func_002d0d00` | `btlScrCmdSetCameraStateCommand` |
| 002d0d70 | `func_002d0d70` | `btlScrCmdSetCameraStateAll` |
| 002d0de0 | `func_002d0de0` | `btlScrCmdMoveCameraToPoints` |
| 002d0ef0 | `func_002d0ef0` | `btlScrCmdSetCameraPointsFirst` |
| 002d0f90 | `func_002d0f90` | `btlScrCmdSetCameraPointsSecond` |
| 002d1030 | `func_002d1030` | `btlScrCmdMoveCameraToStoredPoints` |
| 002d14d0 | `func_002d14d0` | `btlScrCmdGetScriptVar` |
| 002d1510 | `func_002d1510` | `btlScrCmdSetScriptVar` |
| 002d1d00 | `FUN_002d1d00` | `btlTargetCreateSpawnActionProcPacket` |
| 002d32b0 | `FUN_002d32b0` | `btlTargetBuildRouteGraph` |
| 002d41c0 | `FUN_002d41c0` | `btlTargetBuildSmoothedRoute` |
| 002d4cc0 | `FUN_002d4cc0` | `btlCommandGetHitSpacing` |
| 002d5bf0 | `FUN_002d5bf0` | `btlTargetIsAnswerLeader` |
| 002d5c70 | `FUN_002d5c70` | `btlTargetIsAnswerMetis` |
| 002d5fb0 | `FUN_002d5fb0` | `btlActionHealsOtherSameSide` |
| 002d6090 | `FUN_002d6090` | `btlActionAnyTargetRevived` |
| 002d6130 | `FUN_002d6130` | `btlActionDamagesUnblocked` |
| 002d62d0 | `FUN_002d62d0` | `btlActionTargetsMultipleOwnSide` |

### P9-btlTarget (btlTarget.c): 8 names

| address | was | now |
| --- | --- | --- |
| 002d11d0 | `func_002d11d0` | `btlScrCmdEnableRushToggle` |
| 002d1210 | `func_002d1210` | `btlScrCmdDisableRushToggle` |
| 002d12e0 | `func_002d12e0` | `btlScrCmdIsPlayingActionUnit` |
| 002d1a70 | `FUN_002d1a70` | `btlTargetCanToggleRush` |
| 002d2340 | `FUN_002d2340` | `btlTargetSetUnitObstacleCorners` |
| 002d25c0 | `FUN_002d25c0` | `btlTargetIsLinkBlocked` |
| 002d2c10 | `FUN_002d2c10` | `btlTargetIsCornerLinkBlocked` |
| 002d56a0 | `FUN_002d56a0` | `btlSkillGetResultMessageId` |

### H10-btlEfficacy (btlEfficacy.c): 19 names

| address | was | now |
| --- | --- | --- |
| 002d8110 | `FUN_002d8110` | `btlTargetUpdateCommandCostPacket` |
| 002d8390 | `FUN_002d8390` | `btlEfficacyGetResultIndexOnBattleStart` |
| 002d8610 | `FUN_002d8610` | `btlEfficacyGetResultIndexOnAuto` |
| 002d8850 | `FUN_002d8850` | `btlEfficacyGetResultIndexOnReinforce` |
| 002d89e0 | `func_002d89e0` | `btlEfficacyGetResultIndexOnReinforcePick` |
| 002d8b00 | `func_002d8b00` | `btlEfficacyGetResultIndexOnAnalyze` |
| 002d8b10 | `func_002d8b10` | `btlEfficacyGetResultIndexOnAssist` |
| 002d8b20 | `func_002d8b20` | `btlEfficacyGetResultIndexOnOracleA` |
| 002d8b30 | `func_002d8b30` | `btlEfficacyGetResultIndexOnOracleB` |
| 002d8b40 | `FUN_002d8b40` | `btlEfficacyGetResultIndexOnWin` |
| 002d8f40 | `FUN_002d8f40` | `btlEfficacyGetResultIndexOnBadLeader` |
| 002d8f70 | `FUN_002d8f70` | `btlEfficacyGetResultIndexOnEnemiesLeft` |
| 002d9aa0 | `FUN_002d9aa0` | `btlEfficacyGetResultIndexOnKnockDown` |
| 002d9b20 | `FUN_002d9b20` | `btlEfficacyGetResultIndexOnMiss` |
| 002d9be0 | `FUN_002d9be0` | `btlEfficacyGetResultIndexOnLowHp` |
| 002d9ca0 | `FUN_002d9ca0` | `btlEfficacyGetResultIndexOnPartyDeath` |
| 002d9d60 | `FUN_002d9d60` | `btlEfficacyGetResultIndexOnOverheat` |
| 002db9f0 | `FUN_002db9f0` | `btlSoundArmRecordRequest` |
| 002dba60 | `FUN_002dba60` | `btlSoundIsRecordPlaying` |

### P10-btlEfficacy (btlEfficacy.c): 3 names

| address | was | now |
| --- | --- | --- |
| 002d8680 | `func_002D8680` | `btlEfficacyGetResultIndexOnEscapeFailed` |
| 002d9d70 | `FUN_002d9d70` | `btlEfficacyGetResultIndexOnCommandIdle` |
| 002db860 | `FUN_002db860` | `btlTargetUpdateEmptyPacket` |

### H11-btlSupport (btlSupport.c): 15 names

| address | was | now |
| --- | --- | --- |
| 002dc070 | `FUN_002dc070` | `btlActionRollEntersBadState` |
| 002dcf80 | `btlSound002dcf80` | `btlSoundFadeOutChannel` |
| 002dd510 | `func_002dd510` | `btlSoundUpdateCueQueuePacket` |
| 002ddc80 | `func_002ddc80` | `btlVoiceIsFirstPersonaSummonVoicePending` |
| 002de030 | `FUN_002de030` | `btlVoiceSelectEscapeCancel` |
| 002de3c0 | `FUN_002de3c0` | `btlVoiceSelectRoundUpCancel` |
| 002defe0 | `FUN_002defe0` | `btlVoiceSelectOneMore` |
| 002e0350 | `FUN_002e0350` | `btlVoiceSelectAttackStart` |
| 002e0620 | `FUN_002e0620` | `btlVoiceSelectPersonaSummon` |
| 002e0f70 | `FUN_002e0f70` | `btlVoiceSelectEnemiesLeft` |
| 002e12d0 | `FUN_002e12d0` | `btlVoiceSelectHitLanded` |
| 002e1500 | `FUN_002e1500` | `btlVoiceSelectHitBlocked` |
| 002e1bf0 | `FUN_002e1bf0` | `btlVoiceSelectHealOther` |
| 002e1cd0 | `FUN_002e1cd0` | `btlVoiceSelectHealed` |
| 002e2030 | `FUN_002e2030` | `btlVoiceSelectReinforce` |

### P11-btlSupport (btlSupport.c): 13 names

| address | was | now |
| --- | --- | --- |
| 002dbb00 | `FUN_002dbb00` | `btlVoiceSelectAnalyzeLine` |
| 002dd720 | `func_002dd720` | `btlSoundUpdateStreamCuePacket` |
| 002dd760 | `func_002dd760` | `btlSoundCreateStreamCuePacket` |
| 002dd7d0 | `func_002dd7d0` | `btlSoundUpdateUnitCuePacket` |
| 002dd830 | `func_002dd830` | `btlSoundCreateUnitCuePacket` |
| 002dd8b0 | `func_002dd8b0` | `btlSoundUpdateSetCueFlag20Packet` |
| 002dd930 | `func_002dd930` | `btlSoundUpdateClearCueFlag20Packet` |
| 002de2a0 | `FUN_002de2a0` | `btlVoiceSelectRoundUpGo` |
| 002e0540 | `FUN_002e0540` | `btlVoiceSelectTacticLost` |
| 002e1df0 | `FUN_002e1df0` | `btlVoiceSelectConditionSick` |
| 002e1f10 | `FUN_002e1f10` | `btlVoiceSelectConditionTired` |
| 002e2110 | `FUN_002e2110` | `btlVoiceSelectStartCast` |
| 002e22a0 | `FUN_002e22a0` | `btlVoiceSelectBadOverheat` |

### H12-btlBossElizabeth (btlBossElizabeth.c): 16 names

| address | was | now |
| --- | --- | --- |
| 002f8eb0 | `func_002f8eb0` | `btlBossGetAttackAnimationByElement` |
| 002faa50 | `func_002faa50` | `btlBossAdjustResult` |
| 002fc410 | `func_002fc410` | `btlBossGetUnitGeometryOverride` |
| 002fc520 | `func_002fc520` | `btlBossGetAnimRecordBounds` |
| 002fcf50 | `FUN_002fcf50` | `btlBossGetPersonaFormation` |
| 002fd060 | `func_002fd060` | `btlBossGetSkillFormation` |
| 002fd160 | `func_002fd160` | `btlBossGetAttackFormation` |
| 002fd520 | `FUN_002fd520` | `btlBossUpdateUnit` |
| 002fd660 | `FUN_002fd660` | `btlBossCheckDefeat` |
| 002fd820 | `FUN_002fd820` | `btlBossDisablePanelCommands` |
| 002fdb70 | `FUN_002fdb70` | `btlBossIsNotBossBattle` |
| 002fdb90 | `FUN_002fdb90` | `btlBossIsNotBossBattle2` |
| 002fdbb0 | `FUN_002fdbb0` | `btlBossActionIsStationary` |
| 002fdcb0 | `FUN_002fdcb0` | `btlBossIsBossBattleEnemy` |
| 002fde40 | `FUN_002fde40` | `btlBossGetMovePosition` |
| 002fdfa0 | `FUN_002fdfa0` | `btlBossIsNotErebusBattle` |

### P12-btlBossElizabeth (btlBossElizabeth.c): 13 names

| address | was | now |
| --- | --- | --- |
| 002f8fd0 | `func_002f8fd0` | `btlBossGetCommandAnimation` |
| 002f9560 | `func_002f9560` | `btlBossGetStateAnimation` |
| 002fac80 | `func_002fac80` | `btlBossReorderTurnOrder` |
| 002fc5d0 | `func_002fc5d0` | `btlBossGetCameraMargin` |
| 002fcaa0 | `func_002fcaa0` | `btlBossGetSkillFormationSlots` |
| 002fd220 | `FUN_002fd220` | `btlBossOverrideHitResult` |
| 002fd7c0 | `FUN_002fd7c0` | `btlBossAllowsRush` |
| 002fd8a0 | `FUN_002fd8a0` | `btlBossOnActionIdle` |
| 002fddb0 | `FUN_002fddb0` | `btlBossGetFrontPosition` |
| 002fded0 | `FUN_002fded0` | `btlBossSelectActionPacket` |
| 002fdfe0 | `FUN_002fdfe0` | `btlBossIsErebusSingleTargetSpecial` |
| 002fe0b0 | `FUN_002fe0b0` | `btlScreenFadeDrawQuad` |
| 002fe780 | `FUN_002fe780` | `btlScreenFadeDrawFan` |

### H13-btlVoice (btlVoice.c): 73 names

| address | was | now |
| --- | --- | --- |
| 002e3120 | `func_002e3120` | `btlAnalyzeFindOrAddCharSlot` |
| 002e33f0 | `func_002e33f0` | `btlVoiceGetVoiceCharId` |
| 002e3d50 | `func_002e3d50` | `btlVoiceInitMixRaidPacket` |
| 002e3db0 | `func_002e3db0` | `btlVoiceUpdateMixRaidPacket` |
| 002e3de0 | `func_002e3de0` | `btlVoiceCreateMixRaidPacket` |
| 002e3e60 | `func_002e3e60` | `btlVoiceUpdateMixRaidPlayPacket` |
| 002e3f20 | `func_002e3f20` | `btlVoiceCreateMixRaidPlayPacket` |
| 002e3f70 | `func_002e3f70` | `btlVoiceInitEscEfectPacket` |
| 002e3fb0 | `func_002e3fb0` | `btlVoiceUpdateEscEfectPacket` |
| 002e3fe0 | `func_002e3fe0` | `btlVoiceCreateEscEfectPacket` |
| 002e4040 | `func_002e4040` | `btlVoiceUpdateEscEfectPlayPacket` |
| 002e40d0 | `func_002e40d0` | `btlVoiceCreateEscEfectPlayPacket` |
| 002e4120 | `func_002e4120` | `btlVoiceUpdateEscEfectEndPacket` |
| 002e41d0 | `func_002e41d0` | `btlVoiceCreateEscEfectEndPacket` |
| 002e4240 | `func_002e4240` | `btlVoiceSetSceneAction` |
| 002e42c0 | `func_002e42c0` | `btlVoiceIsBattleStartEventRunning` |
| 002e4310 | `func_002e4310` | `btlVoiceIsActionStartEventRunning` |
| 002eab70 | `func_002eab70` | `btlBoss1A4QueueChar115Scene` |
| 002eabb0 | `func_002eabb0` | `btlBoss1A4QueueSceneB` |
| 002eabf0 | `func_002eabf0` | `btlBossVoiceScene1A4Char115Init` |
| 002eb250 | `func_002eb250` | `btlBossVoiceScene1A4Char115Update` |
| 002eb2c0 | `func_002eb2c0` | `btlBossVoiceScene1A4BInit` |
| 002eb9e0 | `func_002eb9e0` | `btlBossVoiceScene1A4BUpdate` |
| 002eba50 | `func_002eba50` | `btlBossVoiceScene1A4ChariotJusticeInit` |
| 002ebec0 | `func_002ebec0` | `btlBossVoiceScene1A4ChariotJusticeUpdate` |
| 002ec190 | `func_002ec190` | `btlBossAdjustResult1A5` |
| 002ec4b0 | `func_002ec4b0` | `btlBossUpdateUnit1A5` |
| 002ec560 | `func_002ec560` | `btlBoss1A5SetSpecialState` |
| 002ec590 | `func_002ec590` | `btlBoss1A5GetSpecialState` |
| 002ec990 | `func_002ec990` | `btlBossUpdateUnit1A6` |
| 002ecb30 | `func_002ecb30` | `btlBoss1A6QueueAttackScene` |
| 002ecbe0 | `func_002ecbe0` | `btlBoss1A6UpdateRemoveFromTargetsPacket` |
| 002ecc20 | `func_002ecc20` | `btlBoss1A6UpdateAddToTargetsPacket` |
| 002ecc60 | `func_002ecc60` | `btlBossFindJointPairFacingTarget` |
| 002ecf80 | `func_002ecf80` | `btlBossVoiceScene1A6AttackStep` |
| 002ed360 | `func_002ed360` | `btlBossVoiceScene1A6AttackUpdate` |
| 002ee640 | `func_002ee640` | `btlBossVoiceScene1A6Init` |
| 002eea10 | `func_002eea10` | `btlBossVoiceScene1A6Update` |
| 002eee20 | `func_002eee20` | `btlBossGetMovePosition1A7` |
| 002ef000 | `func_002ef000` | `btlBossVoiceScene1A7Init` |
| 002ef250 | `func_002ef250` | `btlBossVoiceScene1A7Update` |
| 002ef9d0 | `func_002ef9d0` | `btlBossCheck1A8` |
| 002efb40 | `func_002efb40` | `btlBossUpdateUnit1A8` |
| 002efdb0 | `func_002efdb0` | `btlBoss1A8UpdateStatueOnPacket` |
| 002f0ea0 | `func_002f0ea0` | `btlBossVoiceScene1A8Init` |
| 002f14a0 | `func_002f14a0` | `btlBossVoiceScene1A8Update` |
| 002f1b60 | `func_002f1b60` | `btlBossGetMovePosition1AA` |
| 002f2450 | `func_002f2450` | `btlBoss1ACQueueSceneA` |
| 002f2490 | `func_002f2490` | `btlBoss1ACQueueSceneB` |
| 002f24d0 | `func_002f24d0` | `btlBoss1ACFirstEnemyHasBuff0B` |
| 002f2510 | `func_002f2510` | `btlBoss1ACGetTurnsSinceMark` |
| 002f2550 | `func_002f2550` | `btlBossVoiceScene1ACAInit` |
| 002f2840 | `func_002f2840` | `btlBossVoiceScene1ACAUpdate` |
| 002f2890 | `func_002f2890` | `btlBossVoiceScene1ACBInit` |
| 002f2b40 | `func_002f2b40` | `btlBossVoiceScene1ACBUpdate` |
| 002f2b90 | `func_002f2b90` | `btlBossVoiceScene1ACFormInit` |
| 002f3190 | `func_002f3190` | `btlBossVoiceScene1ACFormUpdate` |
| 002f3320 | `func_002f3320` | `btlBossVoiceScene1ACNoFormInit` |
| 002f3520 | `func_002f3520` | `btlBossVoiceScene1ACNoFormUpdate` |
| 002f39b0 | `func_002f39b0` | `btlBoss1ADQueueScene` |
| 002f3a80 | `func_002f3a80` | `btlBossVoiceScene1ADInit` |
| 002f43a0 | `func_002f43a0` | `btlBossVoiceScene1ADUpdate` |
| 002f4410 | `func_002f4410` | `btlBossVoiceScene1ADSkill157Init` |
| 002f4480 | `func_002f4480` | `btlBossVoiceScene1ADSkill157Update` |
| 002f5660 | `func_002f5660` | `btlBossVoiceScene1B1To1B3Init` |
| 002f5870 | `func_002f5870` | `btlBossVoiceScene1B1To1B3Update` |
| 002f5bf0 | `func_002f5bf0` | `btlBossAdjustResult1B4` |
| 002f5d80 | `func_002f5d80` | `btlBossUpdateUnit1B4` |
| 002f6840 | `func_002f6840` | `btlBossVoiceScene1B4Init` |
| 002f6ab0 | `func_002f6ab0` | `btlBossVoiceScene1B4Update` |
| 002f6bf0 | `func_002f6bf0` | `btlBoss1B4SetSpecialState` |
| 002f6c20 | `func_002f6c20` | `btlBoss1B4GetSpecialState` |
| 002f6c50 | `func_002f6c50` | `btlBossGetAnimRecordIndex` |

### P13-btlVoice (btlVoice.c): 30 names

| address | was | now |
| --- | --- | --- |
| 002e2c70 | `func_002e2c70` | `btlVoiceUpdatePlayPacket` |
| 002e2cb0 | `func_002e2cb0` | `btlVoiceCreatePlayPacket` |
| 002e2d00 | `func_002e2d00` | `btlVoiceStartAnalyzeVoice` |
| 002e2d40 | `func_002e2d40` | `btlVoiceStopAnalyzeVoice` |
| 002e2f20 | `btlVoice002e2f20` | `btlVoiceUpdateNoop` |
| 002e3010 | `func_002e3010` | `btlVoiceUpdatePlayChannelPacket` |
| 002e30a0 | `func_002e30a0` | `btlVoiceCreatePlayChannelPacket` |
| 002e3cd0 | `func_002e3cd0` | `btlVoiceUpdateEndMovie2Packet` |
| 002e3d10 | `func_002e3d10` | `btlVoiceCreateEndMovie2Packet` |
| 002e4430 | `func_002e4430` | `btlSkillGetUnusableReasonCommand` |
| 002e4520 | `func_002e4520` | `btlSkillGetUnusableReasonTargets` |
| 002e47a0 | `func_002e47a0` | `btlSkillGetUnusableReasonTargetsBuffed` |
| 002e4910 | `func_002e4910` | `btlSkillGetUnusableReasonSelfBuffed` |
| 002e6130 | `func_002e6130` | `btlBossCameraGetAttackPoses` |
| 002e6a20 | `func_002e6a20` | `btlBossCameraBuildAttackFrames` |
| 002e7db0 | `func_002e7db0` | `btlBossCameraBuildSkillExecEcFrames` |
| 002efc90 | `func_002efc90` | `btlBoss1A8QueueSummonSceneA` |
| 002efcd0 | `func_002efcd0` | `btlBoss1A8QueueSummonSceneB` |
| 002efd20 | `func_002efd20` | `btlBoss1A8UpdateStatueOffPacket` |
| 002efe50 | `func_002efe50` | `btlBoss1A8SummonSceneAInit` |
| 002f0580 | `func_002f0580` | `btlBoss1A8SummonSceneAUpdate` |
| 002f05f0 | `func_002f05f0` | `btlBoss1A8SummonSceneBInit` |
| 002f0e30 | `func_002f0e30` | `btlBoss1A8SummonSceneBUpdate` |
| 002f23d0 | `func_002f23d0` | `btlBoss1ACUpdateStartBuffPacket` |
| 002f2410 | `func_002f2410` | `btlBoss1ACUpdateEndBuffPacket` |
| 002f5030 | `func_002f5030` | `btlBoss1B0PickLeastUsedPc` |
| 002f5320 | `func_002f5320` | `btlBoss1B0GetVoiceCueId` |
| 002f6330 | `func_002f6330` | `btlBossCameraTryOwnFramesErebus` |
| 002f6510 | `func_002f6510` | `btlBossCameraTryReciteFramesErebus` |
| 002f6bc0 | `func_002f6bc0` | `btlBossUpdateResetFadePacket1B4` |

### H14-k_battle (k_battle.c): 6 names

| address | was | now |
| --- | --- | --- |
| 001d8b00 | `func_001d8b00` | `K_Battle_CreateBattleTask` |
| 001d8cb0 | `func_001d8cb0` | `K_Encount_ClearTasksAndFollowerState` |
| 001d8d50 | `func_001d8d50` | `K_Encount_GetPartyCount` |
| 001d8d60 | `func_001d8d60` | `K_Encount_GetPartyUnit` |
| 001d8d80 | `func_001d8d80` | `K_Encount_FindTaskOfUnit` |
| 001d94d0 | `func_001d94d0` | `K_Encount_ListPoisonedPartyAbove30PercentHp` |

### P14-k_battle (k_battle.c): 1 names

| address | was | now |
| --- | --- | --- |
| 001d8e60 | `func_001d8e60` | `K_Encount_JoinBattleTask` |

### H15-battle (battle.c): 3 names

| address | was | now |
| --- | --- | --- |
| 0027ce50 | `func_0027ce50` | `btlClearDatFlagBlock` |
| 0027e2c0 | `func_0027e2c0` | `btlCreateAnswerTableReloadTask` |
| 0027d8b0 | `btl0027d8b0` | `btlSetOwnsStartInfoUnits` |

### H16-btlAction (btlAction.c): 1 names

| address | was | now |
| --- | --- | --- |
| 002899e0 | `FUN_002899e0` | `btlActionLookAtIdleUnits` |

### P16-btlAction (btlAction.c): 1 names

| address | was | now |
| --- | --- | --- |
| 00289b50 | `FUN_00289b50` | `btlActionUpdateIdlePartyMovement` |

### P17-btlBoss (btlBoss.c): 3 names

| address | was | now |
| --- | --- | --- |
| 002f8810 | `func_002f8810` | `btlBossGetFirstPakFile` |
| 002f88c0 | `func_002f88c0` | `btlBossHasPartnerUnit` |
| 002f8ea0 | `func_002f8ea0` | `btlBossGetUnitPositionOverride` |

### H18-btlPacket (btlPacket.c): 2 names

| address | was | now |
| --- | --- | --- |
| 0027e4d0 | `btlPacket0027e4d0` | `btlPacketRequestDestroyAutoDestroy` |
| 0027f2e0 | `btlPacket0027f2e0` | `btlPacketUpdatePostUpdatePacket` |

### P18-btlPacket (btlPacket.c): 1 names

| address | was | now |
| --- | --- | --- |
| 0027edf0 | `btlPacket0027edf0` | `btlPacketInitNoop` |

### H-W-btlEffect (btlEffect.c): 1 names

| address | was | now |
| --- | --- | --- |
| 002bc7e0 | `btlEffectCreateReleasePacket` | `btlEffectCreateCrossfadePacket` |

### H-W-btlTarget (btlTarget.c): 1 names

| address | was | now |
| --- | --- | --- |
| 002d5dc0 | `btlActionResolutionReset` | `btlTargetResultReset` |

### H-W-btlUnit (btlUnit.c): 3 names

| address | was | now |
| --- | --- | --- |
| 00284e10 | `btlUnitUpdate00284f50Packet` | `btlUnitUpdateAnimBlendPacket` |
| 002864a0 | `btlUnitCreateResourceLoadPacket` | `btlUnitCreateCueLoadPacket` |
| 00286480 | `btlUnitDestroyResourcePacket` | `btlUnitDestroyCueLoadPacket` |

### P-W-btlEfficacy (btlEfficacy.c): 3 names

| address | was | now |
| --- | --- | --- |
| 002d8330 | `btlTargetCreateHitPacket` | `btlTargetCreateCommandCostPacket` |
| 002d80f0 | `btlTargetHitPacketAddUnitRef` | `btlTargetCommandCostPacketAddUnitRef` |
| 002d8310 | `btlTargetHitPacketReleaseUnitRef` | `btlTargetCommandCostPacketReleaseUnitRef` |


### Fields (F1)

| struct.field | was | now |
| --- | --- | --- |
| Battle @0xa06 | `unk_a06` | `reinforceQueued` |
| BtlAction @0x28 | `unk_28` | `oneMoreCount` (30 uses; the four `(&action->unk_28)[1]` sites read `unk_29` directly) |
| BtlAction @0xca | `unk_ca` | `resultFlags` |
| BtlAction @0xde | `unk_de` | `voiceEventId` |
| BtlCommandRecord @0x04 / @0x18 / @0x00 | `tint` / `unk_18` / `pad_00[2]` | `lightColor` / `charTint` / `hitSpacing` + `pad_01` |
| BtlUnit @0xac / @0x9da / @0x9dc | `childValue` / `unk_9da` / `unk_9dc` | `personaDrawFlag` / `holdStartFrame` / `holdFramesLeft` |
| BtlUnitAnimInfo @0x04 | `unk_4` | `holdFrames` |
| BtlCharRecord @0x56 | `unk_56` | `personaAlpha` |
| BtlSkillData @0x02 | `unk_02` | `damageClass` |
| BtlPacket @0x50 | `unk_50` | `elapsed` |
| BtlCamera @0x114 | `unk_114` | `stationaryCast` |

### Data (D1)

27 `DAT_` / `D_` objects through `rename_data.py` (`gBtlAiDefaultCommand`, `gBtlBossAnimRecords`, the `gBtlAttackDownCameraScript*` tables, `gBtlAssistCameraPhase{1,2}{Start,End}{Pos,Look}`, `gBtlBossCameraAttackSet2*`, `gBtlSoundEventSelectors`, `gBtlVoiceSelectors`,
`gBtlSupportVoiceBankFiles`, `gBtlUnitAnimIndexTable`), `gBtlOrderPartyLotWeights` (was `gp0xffff9918`) and `sBtlUnitLookAtBlendRot` (was `gUnk_007cad7c`) by hand.

### Types (T1)

`btlActionCreateWithUnit(.., DatUnit*)`; `btlBossCreateModePacket`'s `work` is `BtlAction*`; `FUN_002a32f0` / `btlBossIsErebusSingleTargetSpecial` take `BtlCamera*` (and `btlCameraUpdateStateAssist`'s `cameraData` local);
`btlEffectCreateFadeOutPacket`'s `packet` is `BtlPacket*`; `btlFormationEntryCopySelected(BtlTargetSelection*, const BtlTargetSelection*)`; `BtlTarget.procedureTask` is `struct KwlnTask*`; `btlTargetQuatAngle(const RtQuat*, const RtQuat*)`;
`btlCameraSetCurveDuration` / `...Linear` declared in `btlCamera.h`; the btlFormation typing above.

## Gate results

Final gates on epyc (`~/p3decomp/r2m`, p3decomp-ci container; epyc logs are UTC, the batch's clock is EST = UTC-5), tree = a work branch merged with `p3fes-complete` `015753fe53` (: r2-field and r2-calgd; the run of the same batch before them
had the same results), 20:18-20:47 EST; status reference the baseline report:

| gate | result |
| --- | --- |
| `verify.py` full | 14,049 rows, MATCH 8,238 / NONMATCHING 7 of 8,245 first-party; **0 differences vs `merged575.json`** (status, `normalized_diff`, object size, window); 0 COMPILE_ERROR |
| `reloc_audit --gate` | rc 0, 0 functions with a wrong call target |
| `name_audit --gate` | rc 0: every name has a line; `provisional gate: 525 provisional name(s)` (134 of this batch) registry line, ledger row and tag agree; name truth: no finding beyond the baseline (9 on the debt list, was 15) |
| `name_dupes`, `return_audit`, `defuse_check` | rc 0 (defuse: 0 conflicts, 32 allowed, 0 stale) |
| `ninja protos lint literals data reloc defuse`, `proto_conflicts --gate --lint` | rc 0 (decomp_lint 572 files, 0 findings) |
| `eol_check 015753fe53` | 80 changed files, 0 wrong line endings |
| `plausibility_audit --gate` (all flags incl. `--argcast`, `--unions`) | rc 0, 0 new flagged MATCH claims |
| `pytest tests` | 1,339 passed, 4 skipped |
| `progress.py --check-dir progress --readme README.md` | consistent: game code 99.79% (8,238 of 8,245), whole executable 74.80% |
| `ninja readability` | rc 0: no count above the baseline; `readability.py --update --write-docs` lowered it (15 totals fell on the merge, 15 on the one before it); `fn_provisional` 134 (this batch's, every one replaces a placeholder or a module-address name; the unit-level warning of `btlPacket.c` is the address-named `btlPacket0027edf0`) |
| `configure.py --force-split` + `ninja` | rc 0, `SLUS_216.21 sha1 3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb OK`, loadable image sha1 `9203646d...a9483` OK (`r2m`, then again in a second clone at the tip `7833ae847e`) |
| `link_report` | 258 candidates, 0 not linked; 9,396 from C / 3,797 from retail's bytes (unchanged) |

What the first gate runs (before the merge) caught and this batch fixed: 93 COMPILE_ERRORs in `btlAction.c` (the 0x2fded0 rename joined a typed alias, see "Differences"), the plausibility gate's argcast and union findings of the btlFormation
typing (`FUN_003252a0` takes `void*`, `resource` union tagged by `kind`, the outer `BtlFormationState` union tagged by `flags`, `btlFormationCopyRecord` takes the record as `u8*`), a stale `proto_conflicts` cache on the build host (line numbers of a unit
that gained comments: the cache directory was cleared) and the readability ratchet (Graphics/Model `untyped_decl` +3: three `void*` parameters typed; Battle `magic_site` +2: `BTL_CROSSFADE_SLOT`).


## Orpheus references

`git grep` in Orpheus `origin/main` (`dad603721`), excluding `parked/p4` and the `decomp` submodule (<worktree>, counts in `orpheus_hits_origin_main.json`): the old real names that this batch replaced appear only in
**docs and data tables**, never in Orpheus source: `btlTargetCreateHitPacket` (9: `UPSTREAM.md`, `docs/decomp_followups.md`, `docs/p3/M3-REPORT.md`), `btlPacket0027f2e0` (5, `tools/p3/data/twinmap.tsv` rows of the always-true packet callbacks), `btlUnit0027f7c0`,
`btlUnit00283c00`, `btlUnit00284f50`, `btlUnitUpdate00284f50Packet`, `btlUnitCreateResourceLoadPacket`, `btlUnitDestroyResourcePacket`, `btlEffectCreateReleasePacket`, `btlOrder0029ae40`, `btlVoice002e2f20`, `btlFormation002b8f40`, `btlFormation002bb760`, `btlSound002dcf80`,
`btlPacket0027e4d0`, `btlPacket0027edf0`, `btl0027d8b0`, `LAB_002b8970`, `LAB_002b8b50`, `LAB_002bd210`, `btlUnit002880e0` (1-2 hits each: `tools/p3/data/twinmap.tsv`, `tools/p3/data/override_map.tsv`, `tools/mipsdiff/sigs.txt`, which key by address and carry the decomp's
name as a label), `btlTargetClearWork` (2, unchanged name). Placeholder spellings of renamed addresses: 17 hits at 13 addresses in `tools/p3/data` tables. No Orpheus source line spells a field this batch renamed with a member access; no data placeholder is spelled.
The data tables regenerate from the decomp pin; none needs a hand edit for this batch.

## Cross-batch notes

- **r2-engui** (five mdl names): the typing above is landed; its run (c) replaces the five local `func_` declarations of `btlFormation.c` by the header prototypes (`mdlEffect.h` still declares them with `void*` / `f32*`).
- **r2apply-btlb**: `bpRootIsCurrentUnitTutorialPending` is renamed there; `btlEffect.c:1520` (the call in `btlEffectUpdateFusionSpellMessagePacket`) is theirs, this batch's rename of the function around it touches lines 1513 / 1549 / 1554.
- **r2apply-calgd**: L1 (`noFlee` -> `escapeSucceeded`, `btlActionUpdateStateEscape`) is in; the `datCalcRollEscape` comment is theirs.
- `src/Kernel/h_fileSetup.c` (outside the batch): the comment at line 132 and the callback list at 137 now say `btlCreateAnswerTableReloadTask` (`0x27e2c0`; `btlCreateTableReloadTask` stays 0x27e270).
- Truth gate: six `outlier` lines of `config/name_truth_baseline.txt` stopped firing (the new `btlCamera*` / `btlTargetSelection*` names bring those families above the three-name threshold in `btlMain.c` / `btlEffect.c`) and were pruned (15 -> 9 on the debt list).

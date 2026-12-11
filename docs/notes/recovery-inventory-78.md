# Recovery inventory 78: r4-battle: the reviewed round-4 struct fields and data of the battle group

from `p3fes-complete` `5930906c10` (: the provisional fields / data tooling), merged with `p3fes-complete` `3ad50077b0` (batch updates before: r4-uicalpers), `a1923c42ed` (before 582: r4-field), `2e0da5451a` (before 583: r4-engine) and `76cd0a1062` before
the final gates. Inputs: <worktree> (the reviewed list: 28 FH, 14 FP, 173 FU, 42 RT, 12 DH + 3 DP, 5 C rows), its review `r4rev-battle.tsv`, and the reviewed MEDIUM rows of the earlier rounds of group battle
in `R4-inventory.tsv` (51 fields + 20 pending renames of existing names + 7 data = 78 rows). Every build, verify and gate ran on epyc (`~/p3decomp/r4bt`, podman image `localhost/p3decomp-ci`); status reference
`build/base583.json` (a full verify of `2e0da5451a`, status-identical to the published `merged583.json`; earlier references: `merged580.json` / `base581` / `base582`). Nothing is merged or published.

## What was applied

| group | rows in the list | applied |
| --- | ---: | --- |
| RT01-RT14 (MATCH-gated retypes / splits) | 42 | 14 groups, each re-verified on its units (0 differences): RT13's `BrpBirthFrame` -> `SflResultPanel` half NOT applied (below) |
| FH01-FH09 (HIGH fields) | 28 | 27 (FH02's `BtlEffectResultRecord.unk_00` went in with RT03; `voiceUsesHero` is not applied, below) |
| FP01-FP07 (provisional fields, the list) | 14 | 11 (the 3 alias rows of FP04 were applied and reverted, below) |
| FP01-FP14 (provisional fields, the earlier MEDIUM rows + the list) | 61 | 58 provisional field registrations (`config/field_sources.txt`, a tag on every declaration) |
| FU01-FU43 + FU44 (pad_ / unused) | 173 + 24 | 194 members: 178 by the tool, 16 by hand (the anonymous / local structs, the `Runtime*` copies of `br_root.c`, `SflRewardPaymentOption.pad_0002`, `BrpBirthFrame.pad_0008`); 4 rows not applied (below) |
| DH01 (HIGH data) | 12 | 12 (one `rename_data.py` run on epyc, unit-verified there) |
| DP01 + DP02 (provisional data) | 3 + 7 | 10: the three of the list and the 7 MEDIUM data rows of the earlier rounds |
| C01 (comments) | 5 | 5 (+ C02: the stale spellings of the renamed members in comments and registry reasons) |

Provisional totals of this batch: fields +58 (all converted from unknowns), data names +10 (1,021 -> 1,031 before the other r4 batches' merges); census effect of the batch on the final tree: `field_unk_touched` 97 -> 26, `field_unk_untouched` 326 -> 65, `data_placeholder` 68 -> 47.

## Commits

| commit | what |
| --- | --- |
| `d56f502204` | RT01: BtlFormationList.unk_0a splits into pad_000a + unk_000c, BtlFormationState head is magic[8] (BED400), BtlMotionRate frameCount / holdFrames / blendFrames (six twin  |
| `cbb770f99b` | RT02: BtlBossScreenVertex is RwIm2DVertex (btlScreenFadeDrawQuad uses u.els members like its sibling btlScreenFadeDrawFan) |
| `417c70fadc` | RT03: BtlPreloadEntry is the 12-byte BVP directory entry (skipInBossFight / skipInDuoFight under the u16 flags view, pad_0002, offset, size); BtlEffectResultRecord merges |
| `94fc8f58e4` | RT04: BtlFormationEntry.unk_de[2] is u16 enemyCount (retail table: the sum of minimums, never read) |
| `3fbc460c12` | RT05: BaiEffectFrame (no use) is dropped: the atlas frame is BpTexFrameData |
| `0bd245c46a` | RT07: BpRushFrame is BpTexFrameData (texture / id / rasterIndex / width / height; bpTexGetFrame results) |
| `b4e23e64ef` | RT08: BpdFrameInfo is BpTexFrameData |
| `4c9a726568` | RT10: BausFrame is BpTexFrameData |
| `410553370c` | RT12: BrPanelFrame is BpTexFrameData (br_panel.c, brp_param.c) |
| `4aeed8e995` | RT06: bcmInitCommandPanelEntries takes the BpListWork cursor (BcmCommandPanel / BcmCommandPanelEntry are BpListWork / BpListSound: bank, cue, variant, pan) |
| `2f11e573c7` | RT09: BpeCamera / BpeIconObject head is RwObject (project = the RwFrame); SflGroundViewport is RwRaster (sfl_ground.c; the unused copy in bpe_main.c is dropped) |
| `f533ff7ed9` | RT11: BpTexVertex is RwIm2DVertex (bp_tex.c u.els accesses); BpTexSprHeader splits into unused0000 / unused0004 / magic / headerSize / payloadSize; BpTexSprFrame splits i |
| `e2496ef62a` | RT13: BrpBirthFrame is SflResultPanel (mode / axisScale become type / scale); unk_61c + cameraPos + unk_fbc are one PanelTileMesh tileMesh (cameraPos is its lightPosition |
| `650a658b4d` | RT14: BtlSkillData.unk_26[2] splits into unk_26 + pad_0027 (second byte 0 in all 464 SKILL.TBL / SKILL_F.TBL rows; unk_26 is renamed in the provisional group FP05) |
| `653c21c146` | FH01: btlCamera.c function-local structs: unkB8 -> bottom (btlUnitGetGroupBounds outBottom), pkt.unk -> endRot (rotation of the end key frame) |
| `bbcad1b8c7` | FH02: BtlTargetNeighborNode.unk10 is nextCornerWord (the f32 view of BtlTargetNode.nextCorner) |
| `1258dce8b3` | FH03: BtlFormationDescriptor.unk0C is repelled (BtlAction.repelled of the +0xc8 window) |
| `9b9f9ad38c` | FH04: btlPacket.c copies of the BtlUnitPacket* structs: frame, duration, counter, startFrame, amplitude (names of the btlUnit.c copies) |
| `53d5906685` | FH05: BtlUnit.unk_70 is lightColorQuat, unk_e8 is stoppingDistanceBits (alias views of lightColor / stoppingDistance) |
| `4ea147d9b0` | FH06: Battle boss voice scene flags: voiceUsesHero, boss1A8NaviLinePlayed, bossSceneNaviLineFirstPlayed / 171Played / 172Played, bossCameraOwnActionId (retail navigator l |
| `d915a00e72` | FH07: BcmWork.unk_77B0 is requestHelpBlockedReason (BSV402 records 0xbc-0xbe) |
| `f153e42072` | FH08: BpeIconNode: maxCount / activeCount / srcBlend / dstBlend / vertexAlphaBlend (RpPTank plugin data, EffectPTankPrivate) |
| `30b63aed98` | FH09: BrDataSkillLottery.skillId holds ITEM ids (PERSONA.TBL block 15): itemId |
| `a4afc26719` | FH09: brDataRollGiftItem's local skillId is itemId too |
| `56caac0f50` | FP01: provisional struct fields (8): FP01 |
| `d880f3ae01` | FP02: provisional struct fields (2): FP02 |
| `6b70f7da3a` | FP03: provisional struct fields (1): FP03 |
| `961af03d24` | FP04: provisional struct fields (9): FP04 |
| `2741b2c18d` | FP05: provisional struct fields (1): FP05 |
| `77782209fa` | FP06: provisional struct fields (3): FP06 |
| `df1c4f1ef1` | FP07: provisional struct fields (3): FP07 |
| `3bf0a7ae61` | FP08: provisional struct fields (6): FP08 |
| `1224602c30` | FP09: provisional struct fields (1): FP09 |
| `5594e40242` | FP10: provisional struct fields (3): FP10 |
| `88fdb3286d` | FP11: provisional struct fields (4): FP11 |
| `62828fb60f` | FP12: provisional struct fields (8): FP12 |
| `35ec331ac0` | FP13: provisional struct fields (9): FP13 |
| `d09f13ab66` | FP14: provisional struct fields (3): FP14 |
| `bb184ba09b` | FU01: never-read members become pad_XXXX (7): (11 units) |
| `b67e52971c` | FU05: never-read members become pad_XXXX (2): - |
| `d6bc65e51a` | FU08: never-read members become pad_XXXX (2): src/Battle/btlBossElizabeth.c |
| `0e0e1d7858` | FU09: never-read members become pad_XXXX (12): src/Battle/btlCamera.c |
| `9fe14ccf34` | FU11: never-read members become pad_XXXX (1): src/Battle/btlFade.c |
| `eb22d80f66` | FU13: never-read members become pad_XXXX (1): src/Battle/btlMain.c |
| `4fb5c48b29` | FU15: never-read members become pad_XXXX (1): src/Battle/btlSupport.c |
| `c0feae6e4b` | FU16: never-read members become pad_XXXX (2): src/Battle/btlTarget.c |
| `6eeaa11d33` | FU20: never-read members become pad_XXXX (4): src/Main/Battle/Cmd/bcm_main.c |
| `865b3d0163` | FU21: never-read members become pad_XXXX (3): src/Main/Battle/Cmd/bp_dialog.c |
| `48d6304dbb` | FU23: never-read members become pad_XXXX (1): src/Main/Battle/Cmd/bp_rush.c |
| `dba7133173` | FU24: never-read members become pad_XXXX (1): src/Main/Battle/Cmd/bp_tuta.c |
| `a0df218046` | FU25: never-read members become pad_XXXX (4): src/Main/Battle/Cmd/bpc_main.c |
| `661056f9a6` | FU27: never-read members become pad_XXXX (1): src/Main/Battle/Cmd/bpe_main.c |
| `afdde0d582` | FU28: never-read members become pad_XXXX (1): src/Main/Battle/Cmd/bpo_main.c |
| `775e69de7f` | FU29: never-read members become pad_XXXX (2): src/Main/Battle/Cmd/bpp_main.c |
| `98adddc1b9` | FU30: never-read members become pad_XXXX (6): src/Main/Battle/Cmd/bsa_main.c |
| `f279b059d5` | FU31: never-read members become pad_XXXX (4): src/Main/Battle/Data/datCalc.c |
| `36fa6804db` | FU32: never-read members become pad_XXXX (3): src/Main/Battle/Panel/baus_main.c |
| `ae436530e7` | FU35: never-read members become pad_XXXX (6): src/Main/Battle/Panel/bpp_panel.c |
| `8484826a4c` | FU37: never-read members become pad_XXXX (3): src/Main/Battle/Result/br_data.c |
| `b06c36777c` | FU38: never-read members become pad_XXXX (5): src/Main/Battle/Result/br_hero.c |
| `2d5185d091` | FU39: never-read members become pad_XXXX (3): src/Main/Battle/Result/br_panel.c |
| `a76f573f47` | FU40: never-read members become pad_XXXX (1): src/Main/Battle/Result/br_persona.c |
| `decfa4e1e2` | FU43: never-read members become pad_XXXX (3): src/Main/Battle/Result/brp_birth.c |
| `253a7983d7` | FU02: never-read members become pad_XXXX / unusedXXXX (17): the btl*TwinTypes.h twin structs, BtlFormationList.pad_0011 / unused02fc |
| `e8a3f297f0` | FU04: BtlEnemyActorRecord.unk_16 is unused0016 (MODEL.TBL block 2 column, table data nothing reads) |
| `ca3e2f901d` | FU06: never-read members become pad_XXXX / unusedXXXX (battle.c's structs): BtlPlayerActorRecord.unused0016 (copy target), BtlBossScript.unused03e0 |
| `172f6c34f2` | FU07: never-read members become pad_XXXX / unusedXXXX with their writers named: src/Battle/btlAction.c |
| `6edb42f0ca` | FU10: never-read members become pad_XXXX / unusedXXXX with their writers named: src/Battle/btlEffect.c |
| `171b623bd5` | FU12: never-read members become pad_XXXX / unusedXXXX with their writers named: src/Battle/btlFormation.c |
| `e579f8e038` | FU14: never-read members become pad_XXXX / unusedXXXX with their writers named: src/Battle/btlPacket.c |
| `429dad529f` | FU17: never-read members become pad_XXXX / unusedXXXX with their writers named: src/Battle/btlUnit.c |
| `a6780b19d8` | FU18: never-read members become pad_XXXX / unusedXXXX with their writers named: src/Battle/btlVoice.c |
| `1f16c10ca3` | FU19: never-read members become pad_XXXX / unusedXXXX with their writers named: src/Main/Battle/Cmd/bai_main.c |
| `305bbf74b1` | FU22: never-read members become pad_XXXX / unusedXXXX with their writers named: src/Main/Battle/Cmd/bp_res.c |
| `2aa35b1494` | FU33: never-read members become pad_XXXX / unusedXXXX with their writers named: src/Main/Battle/Panel/bp_root.c |
| `8f89829a68` | FU34: never-read members become pad_XXXX / unusedXXXX with their writers named: src/Main/Battle/Panel/bp_tex.c |
| `c0185e2e79` | FU36: never-read members become pad_XXXX / unusedXXXX with their writers named: src/Main/Battle/Panel/sfl_data.c |
| `150f256283` | FU41: never-read members become pad_XXXX / unusedXXXX with their writers named: src/Main/Battle/Result/br_res.c |
| `1bf33faf39` | FU34: the comments of BpTexSprEntry.unused0000 / BpTexSprFrame.unused001c (SPR file data nothing reads) |
| `b446b3a5b5` | FU42: BrCardWork pad_2a54 / unused0018 / pad_2a214 and the Runtime* work structs of br_root.c (their reserved members) become pad_XXXX |
| `06da6b4d35` | FU03: BtlAiCommandWork pad_0050 / pad_0054 / pad_0058 and SflRewardPaymentOption.pad_0002 (the outer member by hand: item.reserved at 0x6 has a row of its own: not in the |
| `7daf837518` | FU26: bpd_main.c: BpdPanelEntry / BpdPanelWork gaps and the function-local layout struct's gaps become pad_XXXX |
| `05512e3450` | FU44: the earlier rounds' MEDIUM alignment gaps (BcmPanel, BcmWork, BpRootWork, BppMainWork, BrCardWork, BrRootWork: 24 members) become pad_XXXX |
| `c78923ed4f` | C01: comments: BtlFormationEffectParams.placeHalfChance (0 = every frame), Battle.voiceUses / voiceUsesHero (PC_HERO), the btlBoss1B0GetVoiceCueId tag (a navigator record |
| `574da003d1` | DH01 prep: btlSupport.c declares the object at 0x7ce4fc once (it was spelled DAT_007CE4FC and iGpffffb80c) |
| `6fa164bcc2` | DH01: 12 HIGH data names (ELF / TBL re-read): gBtlObstacleCornerDirs, gBtlVoiceFirstAfsLoaded, the AICALC / PERSONA table pointers, gBtlWeaponHitCues, gBtlMoveSpeeds, gBt |
| `e3f9aec3e4` | DP01 prep: the btlVoiceSelectAnalyzeLine tag / registry text no longer spells the two table placeholders |
| `6f3f547e55` | DP01: 3 provisional data names (gBtlBoss1B0PartySlots, gBtlAnalyzeLinesMitsuru / Fuuka): registry line, ledger row, tag |
| `1cafea16d7` | DH01: gBrExpRateByLevelDiff is a const f32* (the code cast it to that: iGpffffb7ac's u8* was the block's type), ledger rows of the 12 HIGH data names (right, high, r4rev- |
| `93ff73641b` | DP02: btlUnit: 2 provisional data names (the earlier rounds' MEDIUM rows) |
| `fec268aa2f` | DP02: btlCamera: 3 provisional data names (the earlier rounds' MEDIUM rows) |
| `12c4243627` | DP02: btlVoice: 1 provisional data names (the earlier rounds' MEDIUM rows) |
| `29f4eb8c79` | DP02: btlEffect: 1 provisional data names (the earlier rounds' MEDIUM rows) |
| `a218533f2d` | C02: comments and name_sources reasons respelled for the renamed members (introEffect, tutorialMessage, soundRecordFlags / State, roundUpPromptDone, enemySlots, operation |
| `004e3b27d5` | FU22: bpResRequestPanelArchive clears unused002c[j] directly (the address-of local made the write-only member a read: MATCH kept) |
| `7e7d9cb3e1` | gate fixes: (1) FP04 / FH06 aliases voiceSceneWord0, bossSceneCastMessageIdU, bossSceneCueProgressBits, voiceUsesHero go back to unk_b5cw / unk_b62u / unk_b64w / unk_b5e  |
| `8f2e3af0b7` | Merge p3fes-complete 3ad50077b0 (batch updates before: r4-uicalpers) into a work branch |
| `6234d9b201` | r4-battle: argcast_allowlist loses the (RwIm2DVertex*)work.vertices cast of btlScreenFadeDrawQuad (the retype removed it) |
| `e53f1a6027` | Merge commit 'df3401d0a2' into a work branch |
| `7c243d2f4a` | Merge p3fes-complete a1923c42ed (batch updates before: r4-field) into a work branch |
| `686f56d58e` | Merge commit '6bf7ba4d31' into a work branch |
| `9a787d9a9d` | Merge p3fes-complete 2e0da5451a (batch updates before: r4-engine) into a work branch |
| `5217964fae` | Merge commit '76cd0a1062' into a work branch |
| `f5cab0ebc5` | r4-battle: readability baseline lowered on the merge (field_unk_touched 97 -> 26, field_unk_untouched 326 -> 65, data_placeholder 68 -> 47, data_ph_refs 146 -> 1 |

## Method

- **Fields**: `tools/rename_fields.py` with one plan per group (<worktree>*.json`, built by `mk_fp.py` / `gen_plans.py`; libclang scan of the whole tree in about 17 s, run locally, `--commit`): every plain entry carries the
  list's offset, and I checked each offset of the plain rows against libclang's (the tool only checks provisional ones): all agree except the two rows named below. Provisional entries: `source: provisional`, batch `r4battle`, why / unsure / missing >= 8 characters
  each, drafted from the list (FP rows, respelled with the final names) or from the proposer's evidence of the earlier rounds (inventory rows: `mk_fp.py`). `unusedXXXX` members carry a comment naming the writer (or the table / file data they are).
- **Retypes**: by hand, each verified on epyc against `base580.json` (`rows 14049 N differences(any field): 0`), then one full verify per phase (RT / fields / data).
- **Data**: `tools/rename_data.py` on epyc for the DH01 / DP01 rows (unit-verified, gp-spelled placeholders handled by address), `tools/rename.py ... --no-unit-check` per defining file for the 7 earlier-round MEDIUM rows (their placeholders are
  `PTR_s_...` / `gp0x..` spellings), verified afterwards on epyc.
- **Verification**: the full `tools/verify.py` of the tree after the RT groups, after the fields, after the data and the final one: 14,049 rows, every status and normalized_diff identical to the reference.

## Differences from the list (and why)

| item | list | here | why |
| --- | --- | --- | --- |
| RT13 `BrpBirthFrame` | retype to `SflResultPanel` (MEDIUM) | **not applied** (`BrpBirthFrame` kept, `unk_008` -> `pad_0008`, `unk_038` stays); the `PanelTileMesh tileMesh` retype is applied | MATCH held, but the readability ratchet failed: `untyped_decl` +9 (`sflDataSetupFramePanel`, `sflDataSetupLayoutPanel`, `sflDataUpdatePanelModel`, `pscModelDraw`, `pscModelSetPersonaSpriteId`, `pscModelSetSuitSpriteId`, `pscPanelSetColor`, `pscModelSetSpriteMesh`: their `void*` panel parameters then have one caller type). Typing them means one prototype per header and the local `extern` copies of `sfl_result.c`, `sfl_card.c`, `br_friend.c`, `brp_birth.c`, `fclCombineEffect.c` (other domains): a types job. `pscModelSetSpriteMesh`'s mesh parameter is typed `PanelTileMesh*` |
| `Battle.voiceSceneWord0` (FP04), `bossSceneCastMessageIdU` (FP04), `bossSceneCueProgressBits` (FP04), `voiceUsesHero` (FH06) | alias names | **not applied** (applied, then reverted: `unk_b5cw` / `unk_b62u` / `unk_b64w` / `unk_b5e`) | `plausibility_audit --unions2`: a named member in another arm of the tagged union `voiceUpdateFunc` turns the three boss scene functions into dual-access users that never read the tag (`tag_unread`; `unk_`-prefixed names are exempt). `btlBossOnActionCreate1B0` now clears and sets the table directly (`memset(gBtl->voiceUses, 0, sizeof(..))`, `gBtl->voiceUses[PC_HERO] = 1`: the clean form the row asked for, MATCH, 220/220 of btlVoice.c) |
| `BtlPartyActorRecord.unk_16` -> `unused0016` (FU06) | pad / unused | stays `unk_16` | `battle.c:828` copies it member by member (`player.unused0016 = party.unk_16`): that is a READ of the member, `unused` would raise `field_unused_touched`; its twin `BtlPlayerActorRecord.unused0016` (the copy target) and `BtlEnemyActorRecord.unused0016` are converted |
| `BpResWork.unused002c` (FU22) | write-only | converted, and `bpResRequestPanelArchive` writes `work->unused002c[j] = 0` directly | the list's local `unk_2c = &work->unused002c[j]; *unk_2c = 0;` takes the address (a read for the census): `field_unused_touched` 2 -> 3 until rewritten (MATCH kept, bp_res.c 20/20) |
| `BrRootWork.unk_a684` / `unk_a794` (inventory MEDIUM pads) | `pad_a684` / `pad_a794` | `pad_a670` / `pad_a780` | libclang's offsets of the two gaps (the old names and comments said 0xa684 / 0xa794; the comments of `nextMode` / `drawQuad` / `waitTimer` around them are 0x10 off too, left) |
| FU42 / FU26 anonymous structs, the `Runtime*` structs of `br_root.c` | plan rows | by hand (declarations only) | the tool scans by owner struct name; the `Runtime*` structs of `br_root.c` are file-local copies of different-layout structs of `eff_afterTypes.h` / `eff_afpack.c` / `k_vpad.c` (engine / field domains: `RuntimeListNode.reserved` is at 0x10 here, 0x14 there; `RuntimePathWork.reserved`: engine `unused001c`, here `pad_001c`): a struct-wide run would have renamed the other batches' copies. The same-offset names agree with the engine batch's |
| `SflRewardPaymentOption.reserved` (FU03) | `pad_0002` | by hand, the outer member only | the struct has a second `reserved` (`item.reserved`, 0x6): the tool renames both |
| `BpTexVertex.unk_1C`, `BtlBossScreenVertex.unk1C` (FU rows) | pad rows | superseded | the two structs became `RwIm2DVertex` (RT02 / RT11) |
| `BaiEffectFrame`, `BpRushFrame`, `BpdFrameInfo`, `BausFrame`, `BrPanelFrame` (RT05-RT12) | retype to `BpTexFrameData` | struct deleted, the pointers are `BpTexFrameData*` | all have only pointer uses of `bpTexGetFrame` results (`BaiEffectFrame` none); `bpTexGetFrameRaster` takes `const BpTexFrameData*` now (every typed caller passes it: `untyped_decl`) and the local prototype of `bpd_main.c` is gone |
| `SflGroundViewport` (RT09) | `sfl_ground.c` + `bpe_main.c` retype to `RwRaster` | applied (the `bpe_main.c` copy had no user: dropped) | r4-uicalpers had renamed its members (`parent` / `cpPixels` / `palette`) in the same batch window: the merge took the retype (the struct is gone) |
| `PanelTransform.unknown00` (FU32) | `pad_0000` | `pad_00` | the merge with r4-uicalpers (same struct renamed struct-wide there, two hex digits are as good): theirs taken in `baus_main.c`, `sfl_data.c`, `gc_model.c` |
| BpeIconNode retype to `EffectPTankPrivate` (FH08, optional) | optional | not done | the member renames are applied; the optional retype touches the mdlEffect.c type |
| `BtlFormationList.unk_000c` | (the split of RT01) | kept `unk_000c` | touched through `BtlFormationResourceBlock.unk14` (a LOW row) |
| `BcmWork`, `BpRootWork`, `BppPanelWork`, `Battle` existing-name corrections (S2027-S2048) | reviewed MEDIUM | applied as provisional (FP12 - FP14) | they replace misleading names (`actionList` for the Tactics list, `preloadFlags` for sound-record flags ...): one registry line each; the old names in comments / registry reasons were respelled (C02) |
| `include/Battle/btlFormationState.h` `BtlFormationList` | `unk_0a[6]` | `u16 pad_000a` + `u32 unk_000c` | RT01 |
| `btlTargetResultReset` | constraint note (2) | the local `record` is `BtlTargetResult*` (`damageType = -1`), `BtlActionResolution` stays for `btlTargetClearWork` | MATCH, btlTarget.c 88/88 |
| `iGpffffb80c` / `DAT_007CE4FC` | rename both declarations | one declaration left | the name gate refuses an object declared twice in a unit (the second extern and its use were folded before the rename) |

## Skipped rows

None of the list's rows was skipped silently. Not applied: the rows above that say so (BrpBirthFrame retype, the four alias names, `BtlPartyActorRecord.unk_16`, FH08's optional retype), the DOWNGRADE-LOW / REJECT / keep rows of the list's header, and the earlier-round
rows that are stale in the tree (S2039 / S2047 have no MEDIUM row; the stale and moved inventory rows of group battle were not part of the MEDIUM set).

## Gate results (epyc, `~/p3decomp/r4bt`, podman `localhost/p3decomp-ci`; epyc logs are UTC, the batch's clock is EST = UTC-5; final run 07:34-08:05 EST)

Tree = a work branch merged with `p3fes-complete` `2e0da5451a` (the batch updates before: r4-uicalpers, r4-field, r4-engine), then `76cd0a1062` ('s progress snapshot: `progress/metrics.json` only).
Status reference `build/base583.json` = a full verify of `2e0da5451a`; it is status-identical to the published `merged583.json` (14,049 rows, 0 differences). Earlier full runs of this batch against `merged580.json` / `base581` / `base582` all gave 0 differences too.

| gate | result |
| --- | --- |
| `verify.py` full | 14,049 rows, MATCH 8,238 / NONMATCHING 7 of 8,245 first-party; **0 differences (status and normalized_diff) vs `base583.json`** |
| `reloc_audit --gate` | rc 0, 0 functions with a wrong call target |
| `name_audit --gate` | rc 0 (name truth: no finding beyond the baseline of 9); `provisional.py check`: 1,099 provisional function / data names and **245 provisional fields** (58 of this batch), 0 problems |
| `name_dupes`, `name_truth`, `return_audit` (0 new), `defuse_check` | rc 0 |
| `ninja protos lint literals data reloc defuse`, `proto_conflicts --gate --lint` | rc 0 (`decomp_lint` 573 files, 0 findings) |
| `eol_check` vs the base | 98 changed files, 0 wrong line endings |
| `plausibility_audit --gate` (callcast, unions, unions2, puns, launder, pragmas, rwslots, argcast) | rc 0 after two fixes found by the first run: the union2 findings of the named aliases (below) and the `argcast_allowlist` line of the removed `(RwIm2DVertex*)work.vertices` cast |
| `ninja readability` | rc 0: no count above the baseline; `python tools/readability.py --update --write-docs` then lowered 7 totals: `field_unk_touched` 97 -> 26, `field_unk_untouched` 326 -> 65, `data_placeholder` 68 -> 47, `data_ph_refs` 146 -> 114, `fn_nocomment` 196 -> 195, `magic_site` 19,950 -> 19,949, `untyped_decl` 480 -> 479 (the provisional counts rise by converted unknowns only: `field_provisional` +58, `data_provisional` +10) |
| `pytest tests` | 1,441 passed, 4 skipped |
| `configure.py --force-split` + `ninja` | rc 0, `SLUS_216.21 sha1 3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb OK`, loadable image sha1 OK |
| `link_report` | 258 candidates, 0 not linked; 9,396 from C / 3,797 from retail's bytes (unchanged) |
| `progress.py --check-dir progress --readme README.md` | consistent: game code 99.79% (8,238 of 8,245), whole executable 74.80% |
| `gen_game_ids.py --check` | rc 1 on epyc only: it needs the game ISO (as in every batch since provisional-1) |

Ratchet findings of the first gate runs, and what they changed (all fixed before the final run): `field_unused_touched` 2 -> 3 (`BpResWork.unused002c`: an address-of local read it: written directly now); `magic_site` +1 (`BpListWork.flags |= 4` of the
retyped `bcmInitCommandPanelEntries`: `BPLIST_FLAG_SOUND` names the three sites); `untyped_decl` +10 (the `SflResultPanel` half of RT13 and the single caller type of `bpTexGetFrameRaster`: RT13's `SflResultPanel` retype dropped, `bpTexGetFrameRaster` /
`pscModelSetSpriteMesh` typed); union2 findings (the named aliases of the boss scratch union, and `BppParameterLayout`'s `tagged: BppPanelWork.layout` after the member became `badStatusLayout`).


## Orpheus references (`git grep` in Orpheus `origin/main` `728528ff3`, excluding parked/p4 and the decomp)

The Orpheus port still spells these OLD names (follow-up for the port, not part of this branch): `tools/p3/oracle/fields.json` (`Battle` `preloadFlags` / `preloadResult` -> `soundRecordFlags` / `soundRecordState`; `BtlAction` `unk_488` / `unk_48c` / `unk_498` /
`unk_4ac` -> `stateStep` / `roundUpPromptDone` / `roundUpNoSurvivors` / `pad_04ac`; `BtlUnit` `unk_4f8` -> `unused04f8`, `unk_9e2` -> `pendingBlendFrames`) and `docs/p3/ORACLE.md:271` (`preloadResult`). No data placeholder spelling of the 22 renamed data addresses
(`DAT_` / `D_` / gp) occurs in Orpheus; no other old member name of this batch does (generic ones such as `operation`, `actionCount`, `vertexCount` are unrelated words there). Provisional field names are not stable: the oracle should key on offsets.

## Left for others / notes

- `readability` doc: `field_unused_touched` stays 2 (`CampPanelTransitionWork.unused_0c`, `MaestroRenderNode.unused4`: not mine).
- Stale comment offsets of `BrRootWork` (`nextMode`, `drawQuad`, `waitTimer`: 0x10 off) remain.
- The 12 HIGH data names have ledger rows (`right high r4rev-battle`); the provisional ones have theirs from the tool.

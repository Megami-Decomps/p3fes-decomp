# Recovery inventory 130: s14-engine: reviewed provisional names, constants and established-name renames (engine domain)

Dec 12, 2026. a work branch from green (`634a5dcf2a`); one epyc checkout `~/p3decomp/s14-engine` (`prun_pl.sh`). Inputs `s13-provrev.tsv` (+ addendum), `s13-enumrev.tsv` + `s13-enumrev-pass2.tsv` (pass 2 overrides), `s13-runqrev.tsv`, and the extra `s14-hirev.tsv`; scripts, row lists and logs are in <worktree> and `build/s14/` of the checkout.

Domain (definition file decides): `src/Graphics/**`, `include/Graphics/**`, `src/Kernel/**`, `include/Kernel/**`, `h_*`, `uttmx`, `dds3Process`, `fmGslCont`, `nm*`, `eff_*`, `hsnd*`, rw glue. Rows of other domains (Camp, mc.c, ed_*, gc_pose, Battle, Event, Yajima, Kosaka) were left to their batches. A row defined here but used elsewhere was renamed at every use (this touches files owned by other batches: e.g. `HSND_BANK_BATTLE_SE` -> `HSND_BANK_SPU_BSE` in 28 files, `H_MEMCARD_RESULT_CARD_ERROR` in `src/mc.c`).

## Counts

| Sheet | Rows in domain | Promoted (name kept, tag dropped) | Renamed to the reviewer final | Kept provisional (text refreshed) | Skipped |
|---|---:|---:|---:|---:|---:|
| functions / data (`s13-provrev`) | 179 | 126 | 52 | 1 | 0 |
| struct fields (`s13-provrev`) | 35 | 16 | 12 | 7 | 0 |
| constants (`s13-enumrev` + pass 2) | 104 | 81 | 22 | 1 | 0 |
| established names (`s14-hirev`) | 71 | - | 34 functions + 30 members + 7 constants | - | 3 REJECT (B143, B151, B168) |

Provisional registry after the batch: 666 names (was 844: -178 promoted or renamed), 140 fields (was 166), 433 constants (was 536). No row was skipped as stale: every key still had its reviewed current name and class at (checked by `build/s14/apply_names.py precheck`, the field registry and the enum registry). The runq sheet (`s13-runqrev`): every row has an exact `peer_key` in `s13-provrev` (and the constant rows in `s13-enumrev`), so the name decisions come from those sheets; the ~13 runq rows of this domain that only add a comment (`add battle guard`, `note no span clamp`, `annotate ambiguous zero`, ...) were **not applied**: they give no exact comment text and would overclaim without a per-function re-read (ids 3-6, 8, 35, 301, 317, 366-369).

## Method

* Same-name ACCEPT-HIGH: `provisional.promote` / `promote_field` / enum `promote` with `inferred: <reviewer own_evidence>` (batch `s14-engine`).
* Renamed function/data rows: promoted under the old name first (this appends the `right high` ledger row; a direct `rename.py` of a provisional name leaves a `provisional medium` row on the new name and `name_audit` refuses it), then `tools/rename.py` with `old`/`new`, class `inferred`, `--no-unit-check` (the full verify below covers every unit).
* Fields: `tools/rename_fields.py` (libclang scan, struct-scoped) for renames; `promote_field` for same-name; the eight ACCEPT-MEDIUM rows keep their registry line and tag, with the reviewer's evidence as `why` and the reviewer's `unsure:` / `missing:` text (`build/s14/apply_medium.py`).
* Constants: `promote` under the old name, then a whole-identifier rewrite of src/, include/, `config/enum_rules.txt`, `config/enum_sources.txt`; `docs/provisional-enums.md` regenerated. The one MEDIUM constant (`MDL_TRACK_SELECT_OUTPUT_MODE_3`) keeps its tag and registry line with the reviewer's text. No literal was replaced by a name (HIGH concerns the identifier at its existing sites only).
* After the renames, names spelled in tools/config that the renamers do not know were followed by hand: `tools/enum_sites.py` rule keys (`sdkSndStartStream`, `H_Snd_Stream*`, `H_Snd_IsChannelPlaying`), `tools/gen_binding_index.py` (`gMdlSeasonalNpcModelIds`), `config/argcast_allowlist.txt` (3 lines keyed on renamed members), `config/symbols_recovered.txt` (one comment), then `gen_binding_index.py` and `gen_data_tables_doc.py` regenerated their pages.

## Function and data renames (provrev)

| Address | Old | New | Verdict |
|---|---|---|---|
| 007ce570 | `sEffectModelUniqueId` | `sEffectModelIdCounter` | ACCEPT-HIGH |
| 00319770 | `mdlAttachedWpnIsLoaded` | `mdlPollAttachedWpnReady` | ACCEPT-HIGH |
| 003243d0 | `mdlEffectQueueGeometryBlockAlt` | `mdlEffectQueueMultipartBlock` | ACCEPT-HIGH |
| 0034fd10 | `mdlEffectStart` | `mdlEffectReset` | ACCEPT-HIGH |
| 00325b80 | `mdlEffectStartChildren` | `mdlEffectResetChildren` | ACCEPT-HIGH |
| 0034bf10 | `EffModelFindOrCreate` | `EffModelCreateFromSource` | EDIT |
| 003225d0 | `mdlEffectShareTrackInstance` | `mdlEffectCreateSharedResourceTrackInstance` | ACCEPT-HIGH |
| 0031be80 | `mdlFileAttachWeaponsForPcModel` | `mdlFileTryAttachPcNpcWeapons` | ACCEPT-HIGH |
| 0031dc80 | `mdlEffectListDrawInLayer` | `mdlEffectListFlushInLayer` | ACCEPT-HIGH |
| 00324870 | `mdlEffectPrimitiveCreateChildRecord` | `mdlEffectPrimitiveCloneRecord` | ACCEPT-HIGH |
| 00324990 | `mdlEffectCommitChild` | `mdlEffectAdvanceChild` | ACCEPT-HIGH |
| 0034bbc0 | `effBlurFilterCreateRefObj` | `effBlurFilterCreateTextureRef` | ACCEPT-HIGH |
| 0034bcf0 | `effBlurFilterRetainRefObj` | `effBlurFilterRetainTextureRef` | ACCEPT-HIGH |
| 00311610 | `mdlAtomicSetSkinHierarchy` | `mdlAtomicBindHierarchy` | ACCEPT-HIGH |
| 007cc134 | `gKwlnTimerReprogramPending` | `gKwlnTimerInitPending` | ACCEPT-HIGH |
| 0010cac0 | `H_SndCom_InitBankSlots` | `H_SndCom_Init` | ACCEPT-HIGH |
| 001e88f0 | `effAfterFrameNormal` | `effAfterSectionReferenceAxis` | EDIT |
| 00326f60 | `ParticleRebuildSubtypeChain` | `ParticleRebuildChildRecords` | ACCEPT-HIGH |
| 00327090 | `ParticleRebuildSubtypeChainAlt` | `ParticleRebuildChildTrees` | ACCEPT-HIGH |
| 0034bc80 | `effBlurFilterReleaseRefObj` | `effBlurFilterReleaseTextureRef` | ACCEPT-HIGH |
| 0031ef80 | `mdlCueOwnerStartAnimCue` | `mdlCueOwnerScheduleAnimCue` | ACCEPT-HIGH |
| 00115350 | `H_Maestro_DrawGradientQuad` | `H_Maestro_DrawAlphaGradientQuad` | ACCEPT-HIGH |
| 003c82e0 | `nmMesWindowSetCurrentTypeByMode` | `nmMesWindowApplyCurrentPresetByMode` | ACCEPT-HIGH |
| 00326490 | `mdlEffectCreateEntryHeader` | `mdlEffectCreateParticleEntry` | ACCEPT-HIGH |
| 007cdf38 | `gHCdvdArchiveFsReady` | `gHCdvdArchiveFsSetupFlag` | WRONG-CONFIRMED |
| 0069af00 | `gMdlNpcModelIds` | `gMdlSeasonalNpcModelIds` | ACCEPT-HIGH |
| 00324930 | `mdlEffectStartChild` | `mdlEffectResetChild` | ACCEPT-HIGH |
| 003249e0 | `mdlEffectFlushChild` | `mdlEffectUpdateChild` | ACCEPT-HIGH |
| 0034bd60 | `EffModelInit` | `EffModelInitRenderState` | ACCEPT-HIGH |
| 0034c5d0 | `EffModelRollAndUpdate` | `EffModelAdvanceAndQueue` | ACCEPT-HIGH |
| 0031e210 | `mdlAttachmentOnLoop` | `mdlAttachmentOnLoopHook` | ACCEPT-HIGH |
| 0031f6d0 | `mdlCueOwnerStartStream` | `mdlCueOwnerPlayBankCue` | EDIT |
| 003204a0 | `mdlMatAnimBlendLists` | `mdlMatAnimBlendListByTable` | WRONG-CONFIRMED |
| 001193c0 | `h_perefect2GetPerEfect2WaitFrames` | `h_perefect2GetPerEfect2EndFrame` | ACCEPT-HIGH |
| 0035ae50 | `dds3NoopHook1` | `dds3EventReleaseNoop1` | ACCEPT-HIGH |
| 0035ae60 | `dds3NoopHook2` | `dds3EventReleaseNoop2` | ACCEPT-HIGH |
| 0035ae70 | `dds3NoopHook3` | `dds3EventReleaseNoop3` | ACCEPT-HIGH |
| 0035ae80 | `dds3NoopHook4` | `dds3EventReleaseNoop4` | ACCEPT-HIGH |
| 0035ae90 | `dds3ShouldKeepPendingFontMark` | `dds3ShouldKeepPendingFontMarkStub` | ACCEPT-HIGH |
| 0035aea0 | `dds3GetFontReleaseListIndex` | `dds3GetFontReleaseListIndexStub` | ACCEPT-HIGH |
| 00109170 | `H_SndFieldTeardownNoop` | `H_SndFieldTeardownReturnFalse` | ACCEPT-HIGH |
| 007e39f0 | `gSndAfsDefaultLoadBuffer` | `gSndAfsDefaultPartitionWork` | ACCEPT-HIGH |
| 0069ae80 | `gMdlPathTables` | `gMdlRelativePathTables` | ACCEPT-HIGH |
| 00957a80 | `gEffectZeroOrigin` | `gEffectEmitterZeroOrigin` | ACCEPT-HIGH |
| 00957aa0 | `gFlashStripDefaults` | `gFlashStripEditorSavedParams` | ACCEPT-HIGH |
| 003482f0 | `mdlEffectSequenceFlushNoop` | `mdlEffectShakeUpdateNoop` | ACCEPT-HIGH |
| 00348300 | `mdlEffectStepSequenceCallback` | `mdlEffectShakeCombinedStep` | ACCEPT-HIGH |
| 00349a30 | `effBlurFilterDrawSlotPass` | `effBlurFilterDrawCapturedQuad` | ACCEPT-HIGH |
| 0034c5a0 | `EffModelUpdate` | `EffModelQueueForDraw` | ACCEPT-HIGH |
| 00357540 | `btlEplDarkEffectDestroyNoop` | `btlEplCameraSetupReleaseNoop` | ACCEPT-HIGH |
| 00357550 | `btlEplStepDarkEffect` | `btlEplAdvanceCameraSetup` | ACCEPT-HIGH |
| 00357ba0 | `mdlEffectInstanceReset` | `mdlEffectResetBattleKindBlock` | ACCEPT-HIGH |

## Field renames (provrev)

| Struct.field | New | Verdict |
|---|---|---|
| HmallocLoadWork.secondRequest | `scenarioSeqRequest` | ACCEPT-HIGH |
| MdlAnimKeyState.scaleYZRatio | `scaleYZFactor` | ACCEPT-HIGH |
| MdlHierarchyScaleState.scaleYZRatio | `scaleYZFactor` | ACCEPT-HIGH |
| BlurFilterParamsA4.angle | `angleRadians` | ACCEPT-HIGH |
| BlurFilterParamsA5.angle | `offsetAngleDegrees` | ACCEPT-HIGH |
| BlurFilterParamsA7.angle | `angleRadians` | ACCEPT-HIGH |
| BlurFilterParamsA3.angle | `angleRadians` | ACCEPT-HIGH |
| BlurFilterParamsA5.scale | `offsetPixels` | WRONG-CONFIRMED |
| BlurFilterParamsA4.spacing | `progressSpacing` | ACCEPT-HIGH |
| HSfdAsyncEntry.animation | `uvAnimDictionary` | ACCEPT-HIGH |
| MdlEffectFrameResult.alpha | `widthScale` | WRONG-CONFIRMED |
| MdlEffectFrameResult.scale | `heightScale` | ACCEPT-HIGH |

`MdlEffectFrameResult.alpha/scale` were never provisional (addendum rows): plain HIGH renames to `widthScale` / `heightScale`. ACCEPT-MEDIUM fields kept provisional: `BlurFilterParamsA3/A4/A7.resourceId`, `KwlnVideoMode.x04/x0c`, `HsndInitParams.x04/x0c`; function `fmGslContDrawTexturedPieceNoop` (003b4e90).

## Constant renames (enumrev, WRONG-CONFIRMED)

| Old | New |
|---|---|
| `HSND_BANK_BATTLE_SE` | `HSND_BANK_SPU_BSE` |
| `EFF_GEOMETRY_KIND_DYNAMIC` | `EFF_GEOMETRY_KIND_MARK_MESH_DIRTY` |
| `EFF_GEOMETRY_KIND_VISIBLE` | `EFF_GEOMETRY_KIND_ZTEST_ENABLE` |
| `H_MEMCARD_RESULT_CARD_ERROR` | `H_MEMCARD_RESULT_CARD_INFO_OR_LOOKUP_ERROR` |
| `MDLLOOKAT_FLAG_SNAP` | `MDLLOOKAT_FLAG_SNAP_TO_ANIMATED_POSE` |
| `MDL_SHADOW_FLAG_COLOR_SCALE` | `MDL_SHADOW_FLAG_OVERRIDE_MATERIAL_ALPHA` |
| `EFF_GEOMETRY_KIND_FROM_SOURCE` | `EFF_GEOMETRY_KIND_PTANK` |
| `MDL_SHADOW_FLAG_DIRECTIONAL_LIGHT` | `MDL_SHADOW_FLAG_PRIMARY_LIGHT` |
| `MIXRAID_STARTING_MOVIES` | `MIXRAID_LOADING_CUT_INS` |
| `AFTER_CMD_MODEL_SPACE` | `AFTER_CMD_DIRECT_ENDPOINTS` |
| `AFTER_CMD_SET_FADE_DELAY` | `AFTER_CMD_SET_FADE_GATE` |
| `MDL_CUE_ROW_USE_BATTLE_BANK` | `MDL_CUE_ROW_USE_SPU_BSE_BANK` |
| `NM_HANDLE_SHOP_9` | `NM_HANDLE_PERSONA_MYTH` |
| `NM_HELP_CATEGORY_4` | `NM_HELP_CATEGORY_PERSONA_MYTH` |
| `TLP_FLAG_DOUBLE_SIZE` | `TLP_FLAG_DOUBLE_HEIGHT` |
| `BTL_EPL_KIND_DARK_EFFECT` | `BTL_EPL_KIND_CAMERA_AND_UNIT_SETUP` |
| `FLASH_KIND_AGED_BOX` | `FLASH_KIND_TEXTURED_INCLINED_QUAD` |
| `FLASH_KIND_BOX` | `FLASH_KIND_DUAL_WIDTH_STRIP` |
| `FLASH_KIND_DIRECTIONAL` | `FLASH_KIND_TEXTURED_ROTATING` |
| `FLASH_KIND_TEXTURED` | `FLASH_KIND_TEXTURED_RADIAL` |
| `MDL_EFFECT_SLOT_COPY_REFERENCES` | `MDL_EFFECT_SLOT_REBIND_RESOURCES` |
| `RING_KIND_SCALED_CIRCLE` | `RING_KIND_CENTER_ANCHORED_CIRCLE` |

EDIT rows with an unchanged name (`MDL_SHADOW_FLAG_STRAIGHT_DOWN`, `EFF_PTANK_UPDATE_BLEND/CONSTANT_COLOR/CONSTANT_SIZE`) were promoted with the edited evidence. `HSND_BANK_BATTLE_SE` also appears in `config/enum_rules.txt` argpat/evidence entries (rewritten), a rule family left to its owner batch to re-verify for sites.

## s14-hirev (established names)

One commit (`ab32ca64`), applied after the provisional and constant batches. Scope = keys in the engine domain; REJECT B143/B151/B168 (obsolete owners) not applied; no COMMENT-ONLY group touches this domain. Members/finals aligned positionally, applied once per key by function address or struct owner.

| Group | Kind | Old | New |
|---|---|---|---|
| B1 | function 0010a4e0 | `sdkSndStartStream` | `H_Snd_PlaySeCue` |
| B2 | function 00109040 | `hsndQueueSound` | `H_Snd_RequestBgm` |
| B11 | function 0010a500 | `H_Snd_IsChannelPlaying` | `H_Snd_IsAuxStreamActive` |
| B12-15 | function 0010a720 | `H_Snd_StreamTaskIsFinished` | `H_Snd_PollAndDestroyCompletedAfsLoad` |
| B12-15 | function 0010a5a0 | `H_Snd_StreamTaskUpdate` | `H_Snd_AfsLoadTaskUpdate` |
| B12-15 | function 0010a770 | `H_Snd_CreateStreamTask` | `H_Snd_CreateAfsLoadTask` |
| B12-15 | function 0010a6d0 | `H_Snd_StreamTaskDestroy` | `H_Snd_AfsLoadTaskDestroy` |
| B16 | function 001028d0 | `H_Cdvd_HddFileIsEof` | `H_Cdvd_HddFileIsEofStub` |
| B121-125 | function 00319150 | `mdlLookAtSetTargetPosXY` | `mdlLookAtSetAnglesXY` |
| B121-125 | function 00319100 | `mdlLookAtSetTargetPosXYZCS` | `mdlLookAtSetDirection` |
| B126 | function 00319190 | `mdlLookAtDisableTarget` | `mdlLookAtRequestReturnToPose` |
| B127-129 | function 0031d700 | `mdlEffectListCopy` | `mdlEffectListCopyReversedShared` |
| B127-129 | function 0031d7d0 | `mdlFileEffectListClear` | `mdlEffectListInitHead` |
| B127-129 | function 0031d900 | `mdlEffectListAddSharedNode` | `mdlEffectListPrependSharedData` |
| B130-131 | function 0031e310 | `mdlFileSelectCacheSlot` | `mdlCueSelectBankSlot` |
| B144-147 | function 00347f80 | `mdlEffectResetSequenceFrame` | `mdlEffectResetShakeTranslation` |
| B144-147 | function 003500a0 | `mdlEffectSeqStart` | `mdlEffectStartShakeSequence` |
| B144-147 | function 003500e0 | `mdlEffectSeqStop` | `mdlEffectStopShakeSequence` |
| B144-147 | function 00350110 | `mdlEffectSeqStep` | `mdlEffectStepShakeSequence` |
| B148,B160-161 | function 003482b0 | `mdlEffectAdvanceSequenceCallback` | `mdlEffectAdvanceShakeCallback` |
| B148,B160-161 | function 00348100 | `mdlEffectListClear` | `mdlEffectResetShakeFrameCounter` |
| B148,B160-161 | function 00348030 | `mdlEffectReleaseSequenceFrame` | `mdlEffectDestroyShakeRecord` |
| B152 | function 00332b30 | `TrackReleaseSubobject` | `TrackResetPathTicks` |
| B153 | function 00332e10 | `TrackApplyWidth` | `TrackQueueRibbonGeometry` |
| B154-155 | function 003341c0 | `mdlEffectCopyOriginAndLockGeometry` | `mdlEffectCopyCameraAtAndLockGeometry` |
| B156-159 | function 00337c40 | `ThunderInstanceStop` | `ThunderInstanceReset` |
| B156-159 | function 003395d0 | `RingInstanceStop` | `RingInstanceReset` |
| B156-159 | function 00342280 | `FlashQuadStop` | `FlashQuadReset` |
| B156-159 | function 00352a80 | `LineNovaInstanceStop` | `LineNovaInstanceReset` |
| B162-164 | function 003505a0 | `mdlEffectResetHelperAge` | `mdlEffectResetScreenSpriteAge` |
| B162-164 | function 003505b0 | `mdlEffectIncrementHelperAge` | `mdlEffectIncrementScreenSpriteAge` |
| B162-164 | function 00351250 | `mdlEffectAdvanceHelper` | `mdlEffectAdvanceAndUpdateScreenSprite` |
| B165 | function 0034cb60 | `EffModelDrawableReset` | `EffHelperReset` |
| B171-173 | function 0034c350 | `EffModelRollCycle` | `EffModelAdvanceAge` |
| B3 | member `HsndChannel` | `restartCountdown` | `pauseCountdown` |
| B4-5 | member `HsndChannel` | `previousId` | `initZero0A` |
| B4-5 | member `HsndChannel` | `resetId` | `priorRawBgmId` |
| B17-19 | member `HSfdDecodeSlot` | `inputSize` | `hdSize` |
| B17-19 | member `HSfdDecodeSlot` | `intermediateSize` | `bdSize` |
| B17-19 | member `HSfdDecodeSlot` | `outputSize` | `sqSize` |
| B20-21 | member `HSfdDecodeSlot` | `completion` | `synthSqLinkHandle` |
| B20-21 | member `HSfdDecodeSlot` | `queueHandle` | `hdBdHandle` |
| B121-125 | member `MdlLookAt` | `targetPos` | `targetInput` |
| B130-131 | member `MdlCacheSlot` | `lastUse` | `insertionStamp` |
| B132 | member `MdlCue` | `channel` | `fileDataOrBankSlot` |
| B133 | member `MdlCueOwner` | `slot` | `lastCueAnimId` |
| B134 | member `MdlCueOwner` | `startType` | `streamChannel` |
| B135-142 | member `MdlCueOwner` | `rampFrom` | `seBankSlot` |
| B135-142 | member `MdlCueOwner` | `rampTo` | `seCueSlot` |
| B135-142 | member `MdlCueOwner` | `rampTime` | `seSetNumber` |
| B135-142 | member `MdlCueOwner` | `rampFlags` | `seSequenceNumber` |
| B135-142 | member `MdlCueOwner` | `rampDelay` | `seCueDelay` |
| B135-142 | member `MdlCueOwner` | `rampActive` | `lastSeBankSlot` |
| B135-142 | member `MdlCueRow` | `rampDelay` | `seCueDelay` |
| B135-142 | member `MdlCueRow` | `flags` | `packedSeCue` |
| B149 | member `MdlEffectManager` | `timeScale` | `cameraFovRad` |
| B150 | member `MdlEffectKindBlock40` | `state` | `elapsedFrames` |
| B154-155 | member `EffTrackRibbons` | `origin` | `cameraAt` |
| B166-167 | member `EffHlpWork` | `alpha` | `scale` |
| B166-167 | member `EffHlpWork` | `lastTex` | `packedColor` |
| B169 | member `EffHlpData` | `mode` | `duration` |
| B170 | member `MdlEffectSpriteInstance` | `drawable` | `childListAlloc` |
| B171-173 | member `MdlEffectInstance` | `layerWeight` | `animSpeed` |
| B171-173 | member `MdlEffectModelParameters` | `drawFlags` | `enableDepthTestAndWrite` |
| B6-7 | constant | `HSND_CHANNEL_PLAYING` | `HSND_CHANNEL_STOP_ON_UPDATE` |
| B6-7 | constant | `HSND_CHANNEL_RELEASING` | `HSND_CHANNEL_START_ON_UPDATE` |
| B8-9 | constant | `HSND_START_BGM` | `HSND_START_FILE` |
| B8-9 | constant | `HSND_START_CDVD` | `HSND_START_AFS_TRACK` |
| B10 | constant | `HSND_START_STREAM_FADE` | `HSND_START_MEM_VOICE_COUNT_2` |
| B121-125 | constant | `MDLLOOKAT_FLAG_XYZCS` | `MDLLOOKAT_FLAG_DIRECTION` |
| B121-125 | constant | `MDLLOOKAT_FLAG_XY` | `MDLLOOKAT_FLAG_ANGLES_XY` |

Not done (prose/comments the groups ask for alongside the identifiers): the stale-prose refreshes named in the apply notes (e.g. B3-B9 `modeArg` comment, B17-B21 decode prose, B131 cache provenance, B135-B142 ramp locals/prose, B154 `polygon_track_internal.h:17-19` origin wording, B166-B173 parameter-block prose). Mirrors of `HSfdDecodeSlot` in `h_sfdply.c`, `h_perefect2.c`, `h_uttmx_types.h` that share the struct name were renamed with it (same members, pointer-shaped +0x40 left alone). Local variables and parameters named by the groups (`sequenceId` -> `amplitude`, `list` parameter, `slot` parameter) were not changed.

## Rows left to other batches (definition file outside this domain)

`CampPersonaDispCtlWork.slideX`, `CampEquipmentPanelWork.equipmentList`, `CampPanelTransitionWork.page`, `GsTransition.fade` (Camp/draw transition, s14-ui), `McSaveSlot.secondName` (mc.c, s14-ui), `McPosePayload.headFadeFrames/tailFadeFrames` (gc_pose, s14-battle), `EdResTailWork.frame` (OpEd, s14-ui), the `h_camp.c` functions. `H_MEMCARD_RESULT_*` are declared in `include/Kernel/h_memcard.h` and were therefore renamed here, with their uses in `src/mc.c`.

## Gates (epyc, tip `da0c4da2`; verify on `ab32ca64`, later commits touch config/docs/tools only)

* Full `verify.py` vs `merged607.json`: 14,049 results, **zero status or normalized-diff differences** (MATCH 10,247 / NONMATCHING 3,800 / STUB 2; first-party 8,238 MATCH, 7 NONMATCHING), no compile errors (also identical at the intermediate tip `082cbc9f`).
* `reloc_audit --gate`: 55,591 R_MIPS_26 relocations, 0 wrong call targets. `configure --force-split` + ninja: SLUS sha1 `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb` OK, link report unchanged (same three external-symbol notes), progress check passes (8,238 of 8,245).
* `plausibility_audit.py --gate` with all flags incl. `--argcast`: 0 findings (first run found 3 stale argcast allowlist keys on renamed members; fixed). `name_audit --gate`, `name_dupes --gate`, `name_truth --gate` (6 on the debt list, unchanged), `provisional.py check` (0 problems) and `enums --check`, `enum_sites.py --check`, `readability.py --gate` (no count above the baseline; no baseline commit), `eol_check` (0 wrong endings), ninja `lint literals data protos protonames returns defuse`: pass.
* `pytest -q tests`: first run 1,728 passed / 3 failed (generated binding index and data-table pages still spelled `gMdlNpcModelIds`, `H_Snd_*` names); after regenerating those pages the three tests pass (10 passed, 1 skipped); the rest of the suite ran before that change and is unaffected by it.

## Orpheus references

`git grep -w -F` of every identifier renamed in this batch (functions, data, members, constants; 150 distinct old names) on the private Orpheus `origin/main` (`d0a3ddbb3`), excluding `parked/p4`, `third_party` and `*.md`. The generic member names (`alpha`, `angle`, `animation`, `channel`, `completion`, `drawable`, `flags`, `mode`, `origin`, `scale`, `slot`, `spacing`, `state`) are not attributable by text and were not searched; specific ones follow (old name | files x hits). Orpheus must follow these names in its next decomp bump (the files are address/ABI tables, overrides and the port mirror fixes):

* EffModelDrawableReset | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x2
* EffModelFindOrCreate | tools/p3/data/twinmap.tsv x1
* EffModelInit | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x1
* EffModelRollAndUpdate | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x1
* EffModelRollCycle | tools/lockstep_battle.py x1, tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x2
* EffModelUpdate | tools/mipsdiff/sigs.txt x1, tools/p3/data/override_map.tsv x1, tools/p3/data/twinmap.tsv x1
* FlashQuadStop | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x1
* H_SndCom_InitBankSlots | config/abi_ledger.tsv x1, config/port_symbols_manual.txt x3
* H_Snd_StreamTaskIsFinished | tools/p3/data/twinmap.tsv x1
* H_Snd_StreamTaskUpdate | tools/p3/data/twinmap.tsv x1
* LineNovaInstanceStop | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x2
* ParticleRebuildSubtypeChain | docs/platform/crt_callers.tsv x1, tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x1
* ParticleRebuildSubtypeChainAlt | docs/platform/crt_callers.tsv x1, tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x1
* RingInstanceStop | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x2
* ThunderInstanceStop | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x2
* TrackApplyWidth | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x2
* TrackReleaseSubobject | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x2
* effAfterFrameNormal | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x1
* effBlurFilterCreateRefObj | docs/platform/crt_callers.tsv x2, tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x1
* effBlurFilterDrawSlotPass | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x1
* effBlurFilterReleaseRefObj | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x1
* effBlurFilterRetainRefObj | tools/p3/data/twinmap.tsv x1
* gKwlnTimerReprogramPending | config/mirror_fixes.txt x2
* hsndQueueSound | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x2
* mdlAtomicSetSkinHierarchy | tools/p3/data/twinmap.tsv x1
* mdlAttachedWpnIsLoaded | tools/p3/data/twinmap.tsv x1
* mdlEffectAdvanceHelper | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x2
* mdlEffectAdvanceSequenceCallback | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x2
* mdlEffectCommitChild | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x1
* mdlEffectCopyOriginAndLockGeometry | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x2
* mdlEffectFlushChild | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x1
* mdlEffectIncrementHelperAge | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x2
* mdlEffectListClear | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x2
* mdlEffectListCopy | docs/platform/crt_callers.tsv x2, tools/p3/data/twinmap.tsv x1
* mdlEffectReleaseSequenceFrame | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x2
* mdlEffectResetHelperAge | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x2
* mdlEffectResetSequenceFrame | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x1
* mdlEffectSeqStart | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x2
* mdlEffectSeqStep | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x2
* mdlEffectSeqStop | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x1
* mdlEffectSequenceFlushNoop | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x1
* mdlEffectShareTrackInstance | docs/platform/crt_callers.tsv x1, tools/p3/data/twinmap.tsv x1
* mdlEffectStart | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x1
* mdlEffectStartChild | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x1
* mdlEffectStartChildren | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x1
* mdlEffectStepSequenceCallback | tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x1
* mdlFileAttachWeaponsForPcModel | config/mirror_fixes_late.txt x2
* mdlFileSelectCacheSlot | tools/p3/data/twinmap.tsv x1
* mdlLookAtDisableTarget | tools/p3/data/twinmap.tsv x1
* mdlLookAtSetTargetPosXY | config/mirror_fixes.txt x2, tools/p3/data/twinmap.tsv x1
* mdlLookAtSetTargetPosXYZCS | tools/p3/data/twinmap.tsv x1
* rampActive | tools/p3/oracle/fields.json x1
* rampDelay | tools/p3/oracle/fields.json x1
* rampFlags | tools/p3/oracle/fields.json x1
* rampFrom | tools/p3/oracle/fields.json x1
* rampTime | tools/p3/oracle/fields.json x1
* rampTo | tools/p3/oracle/fields.json x1
* sdkSndStartStream | config/mirror_fixes_late.txt x1, include/p4pc/cfgmenu.h x1, overrides/00155830.c x7, tools/mipsdiff/sigs.txt x1, tools/p3/data/twinmap.tsv x1
* startType | tools/p3/oracle/fields.json x1
* targetPos | config/port0_views.tsv x2, tools/p3/oracle/fields.json x1

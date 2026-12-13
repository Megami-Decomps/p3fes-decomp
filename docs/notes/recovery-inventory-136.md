# Recovery inventory 136: s16-engine: the s15 established-name audit (engine domain)

Dec 12-13, 2026. a work branch from a work branch (`2b3035a83f`) merged with the green `p3fes-complete` (`4c73ff43b3`); one epyc checkout `~/p3decomp/s16-engine`. Input: <worktree> (the reviewer's verdicts; auditor detail in `s15-audit-engine.tsv/.md`). Scripts, row lists and logs: <worktree> and `build/s16/` of the checkout.

## Counts

| Verdict | Rows | Result |
|---|---:|---|
| ACCEPT-HIGH | 151 | 150 applied as one commit per family (row) (`s16-engine rN: <key> -> <final>`); one row (the late field lead `K_FldUnit_RestorePcAttachmentEffectLayers` / `FldUnit.savedWpnEffectLayer`) belongs to s16-field and was not touched |
| EDIT | 10 | applied with the reviewer's edited final name |
| COMMENT-ONLY | 83 | comment / registry prose corrected in 8 batch commits (`s16-engine comments 1..8`), grouped by area |
| REJECT | 0 | - |

160 row commits (`s16-engine rN: <key> -> <final>`): 158 mechanical plus the two hand rows (r28 `HCDVD_ADXF_POLL_*`, r97 `cueAndEffectState` / `effectLayer`), one per family, every ACCEPT-HIGH/EDIT row except the s16-field row. Renamed identifiers: 87 functions/data (address keyed, plus the four inline/static ones below), 158 struct members, 49 constants/types.

## Method

* Functions and data keyed by address: `tools/rename.py` (`old`/`new`, class `inferred`, evidence = the reviewer's `own_evidence`), run without its per-run gates (a wrapper that only drops the post-write checks: `build/s16/rn_fast.py`; the gates ran once on the final tree, see below), then a `name NAME ADDR right high s16-engine` row appended to `config/name_reviewed.txt` (the known tool gap).
* Struct members: `tools/rename_fields.py` (libclang, struct-scoped). One scan of the base tree (`--save-scan`) served every row: each row's plan was built in memory against the pristine base (`RF.build`), written as a zero-context unified diff and applied with `git apply --unidiff-zero` on top of the previous commits; a row whose patch did not apply (adjacent lines changed by an earlier row, or a header without a trailing newline: 5 rows) was re-run live with a fresh scan. Swaps and permutations inside one struct (FlashEvolvingRadialParticle, FlashEvolvingRadialConfig) are one plan.
* Constants, types, static data and inline functions with no marker address: whole-identifier substitution with a collision check (`build/s16/rename_ident.py`, every tracked file outside `docs/notes/`, `build/`, `progress/`).
* Tool fix (commit `tools/rename_fields: ...`): `duplicate_members` flagged `signedValue` of the nested unions of `BlurFilterNode` / `DistortParticleHeader` as a collision made by the run; it now only reports duplicates the files did not already have.

## Function and data renames

| Row | Address | Old | New | Verdict |
|---:|---|---|---|---|
| 3 | 001941f0 | `kwlnTaskDestroyHierarchy` | `kwlnTaskDestroySiblingChainAndDescendants` | ACCEPT-HIGH |
| 4 | 007ce044 | `gHeapAllocCount` | `gHeapAllocSlotCount` | ACCEPT-HIGH |
| 5 | 007ce040 | `gHeapCursor` | `gHeapInitZero` | ACCEPT-HIGH |
| 7 | 007ce018 | `gMcSlotScanDone` | `gMcAllowBootCheckShortcuts` | EDIT |
| 11 | 003b4740 | `fmGslContFreeNode` | `fmGslContFreeNodePool` | ACCEPT-HIGH |
| 12 | 003c7070 | `nmQuatSlerp` | `nmQuatSlerpRetailVariant` | ACCEPT-HIGH |
| 13 | 003c83b0 | `nmMesWindowCurrentHasOpenFrame` | `nmMesWindowCurrentHasActiveMainOrLabelFrame` | ACCEPT-HIGH |
| 14 | 003c7700 | `nmMesWindowReleaseCurrent` | `nmMesWindowCloseCurrentAndReleaseRowText` | ACCEPT-HIGH |
| 14 | 003c7b90 | `nmMesWindowUpdateCurrentAndRelease` | `nmMesWindowUpdateCurrentWithFrameClose` | ACCEPT-HIGH |
| 16 | 006a3e50 | `sNmItemMessageHandles` | `sNmHelpAndMessageHandles` | ACCEPT-HIGH |
| 17 | 003c5f40 | `nmCmdListSetExitCallback` | `nmCmdListSetItemExitCallback` | ACCEPT-HIGH |
| 22 | 003c6ce0 | `nmCmdListGetMovedDown` | `nmCmdListGetMovedForward` | ACCEPT-HIGH |
| 22 | 003c6d10 | `nmCmdListGetMovedUp` | `nmCmdListGetMovedBackward` | ACCEPT-HIGH |
| 32 | 0010e5f0 | `tmxImageWriteCallback` | `tmxImageWriteCallbackStub` | ACCEPT-HIGH |
| 49 | 008338b0 | `sSfdCueTable` | `sSndAllocatorRecords` | ACCEPT-HIGH |
| 50 | 00833698 | `gSfdUnusedWord` | `gSndCue6ActiveAlias` | ACCEPT-HIGH |
| 52 | 00833710 | `sSfdDecodeSlots` | `sSndBankSlots` | ACCEPT-HIGH |
| 74 | 0031e270 | `mdlSetWrapperValue` | `mdlCreateAttachmentAfPack` | ACCEPT-HIGH |
| 77 | 00320380 | `mdlMatAnimApplyScaled` | `mdlMatAnimSampleAndApply` | ACCEPT-HIGH |
| 78 | 00320640 | `mdlMatAnimApplyWithPivot` | `mdlMatAnimBlendTowardBaseColor` | ACCEPT-HIGH |
| 81 | 00320de0 | `mdlMatAnimCountAtomicMatch` | `mdlMatAnimCountNameArrayMatchesInAtomic` | ACCEPT-HIGH |
| 81 | 00320f70 | `mdlMatAnimCountClumpMatches` | `mdlMatAnimCountNameArrayMatchesInClump` | ACCEPT-HIGH |
| 82 | 00320cf0 | `mdlMatAnimFlagMatchedAtomic` | `mdlMatAnimCollectFirstAndFlagGeometry` | ACCEPT-HIGH |
| 85 | 00313be0 | `mdlReleaseAnimEntryTable` | `mdlReleaseMaterialTrackTable` | ACCEPT-HIGH |
| 86 | 003140c0 | `mdlAnimLoopRewind` | `mdlUvAnimFinishNonLooping` | ACCEPT-HIGH |
| 87 | 003165e0 | `mdlDoubleAtomicEntryW` | `mdlDoubleAtomicMorphBoundsRadii` | ACCEPT-HIGH |
| 88 | 00312f90 | `mdlSetupAtomicMatFX` | `mdlSetupLargeSkinAtomicAndMaterialPipelines` | ACCEPT-HIGH |
| 88 | 00314650 | `mdlSetupMatFXMaterials` | `mdlSetupLargeSkinMaterialPipelines` | ACCEPT-HIGH |
| 93 | 00313e60 | `mdlReleaseBlendTrack` | `mdlReleaseUvAnimResources` | ACCEPT-HIGH |
| 110 | 00322d10 | `mdlEffectEvalSubPose` | `mdlEffectAdvanceFirstTrackQuad` | ACCEPT-HIGH |
| 115 | 00324b50 | `mdlEffectInitParticleState` | `mdlEffectInitState` | EDIT |
| 116 | 00326190 | `mdlEffectCopyRecord` | `mdlEffectCopyNodePrefix` | ACCEPT-HIGH |
| 117 | 003261c0 | `mdlEffectFindNodeById` | `mdlEffectFindNodeByPrimitive` | ACCEPT-HIGH |
| 127 | 00326cf0 | `ParticleSetMaterialSlot` | `ParticlePreparePTankGeometry` | EDIT |
| 128 | 00326f00 | `ParticleSetLinkedGroup` | `ParticleReplaceTrackAnimation` | ACCEPT-HIGH |
| 129 | 00323b90 | `GeometryBlockSetTextureFromHandle` | `GeometryBlockSetTextureFromTmx` | ACCEPT-HIGH |
| 129 | 00326e50 | `ParticleSetTextureFromHandle` | `ParticleSetTextureFromTmx` | ACCEPT-HIGH |
| 141 | 00335180 | `ThunderBoltWriteRows` | `ThunderBoltTintAndQueue` | ACCEPT-HIGH |
| 141 | 00336630 | `ThunderOrbitBoltWriteRows` | `ThunderOrbitBoltTintAndQueue` | ACCEPT-HIGH |
| 141 | 003377f0 | `ThunderPairedWriteRows` | `ThunderPairedTintAndQueue` | ACCEPT-HIGH |
| 142 | 003359e0 | `ThunderPaddedGeometryDestroy` | `ThunderOrbitGeometryDestroy` | ACCEPT-HIGH |
| 145 | 00338530 | `RingWriteLineColour` | `RingResetLineTintAndSource` | ACCEPT-HIGH |
| 146 | 00338ac0 | `RingUpdateLineSegment` | `RingUpdateLineTintAndQueue` | ACCEPT-HIGH |
| 147 | 00338ce0 | `RingScaledCircleResetTint` | `RingCenterAnchoredCircleResetTint` | ACCEPT-HIGH |
| 147 | 00338d60 | `RingScaledCircleCreateBlock` | `RingCenterAnchoredCircleCreateBlock` | ACCEPT-HIGH |
| 147 | 00338e50 | `RingScaledCircleFreeBlock` | `RingCenterAnchoredCircleFreeBlock` | ACCEPT-HIGH |
| 147 | 00338ea0 | `RingRebuildCircleScaled` | `RingRebuildCenterAnchoredCircle` | ACCEPT-HIGH |
| 147 | 00339200 | `RingScaledCircleUpdateColor` | `RingCenterAnchoredCircleUpdateColor` | ACCEPT-HIGH |
| 156 | 00342550 | `FunnelWindInitEntries` | `FunnelWindInitStripColorsAndUCoords` | EDIT |
| 156 | 00343860 | `FallingFunnelWindInitEntries` | `FallingFunnelWindInitStripColorsAndUCoords` | EDIT |
| 156 | 00344b70 | `SpiralWindInitEntries` | `SpiralWindInitStripColorsAndUCoords` | EDIT |
| 158 | 0033a5b0 | `FlashRadialEmitQuads` | `FlashRadialEmitFans` | ACCEPT-HIGH |
| 158 | 0033b2a0 | `FlashEvolvingRadialEmitQuads` | `FlashEvolvingRadialEmitFans` | ACCEPT-HIGH |
| 170 | 00957b44 | `gFlashStripDebugUnusedTopU` | `gFlashStripEditorSavedTopV` | ACCEPT-HIGH |
| 170 | 00957b48 | `gFlashStripDebugUnusedBottomU` | `gFlashStripEditorSavedBottomV` | ACCEPT-HIGH |
| 170 | 00957b64 | `gFlashStripDebugUnusedFlip` | `gFlashStripEditorSavedFullWidth` | ACCEPT-HIGH |
| 171 | 007cad78 | `gSflPanelGlowPulse` | `gFloat0p4` | ACCEPT-HIGH |
| 172 | 007cad60 | `gBtlCameraFovDefault` | `gFloat1p2` | ACCEPT-HIGH |
| 173 | 007cad6c | `gBtlCameraWideRadiusScale` | `gFloat0p9` | ACCEPT-HIGH |
| 174 | 007cadb0 | `gFldShadowViewScale` | `gFloat1p1` | ACCEPT-HIGH |
| 175 | 007cae0c | `gSflPanelSecondaryScale` | `gFloat1p6` | ACCEPT-HIGH |
| 176 | 007caea4 | `gBtlUnitArcScaleLimit` | `gFloat0p99` | ACCEPT-HIGH |
| 177 | 007cad3c | `sBtlCameraSinC9A` | `gSinPolyC9A` | ACCEPT-HIGH |
| 177 | 007cae08 | `sBtlCameraSinC9B` | `gSinPolyC9B` | ACCEPT-HIGH |
| 179 | 00347380 | `mdlEffectResetEmitterTicks` | `mdlEffectResetFlareAge` | ACCEPT-HIGH |
| 186 | 0034a280 | `effBlurFilterAllocSlotsSmall` | `effBlurFilterAllocRingSlots` | ACCEPT-HIGH |
| 186 | 0034a340 | `effBlurFilterFreeSlotsSmall` | `effBlurFilterFreeRingSlots` | ACCEPT-HIGH |
| 187 | 0034abc0 | `effBlurFilterSubmitZeroTimerSlotsChecked` | `effBlurFilterSubmitSpawnSlots` | ACCEPT-HIGH |
| 190 | 0034d0d0 | `mdlEffectSetAllColors` | `mdlEffectSetAtomicMaterialColors` | ACCEPT-HIGH |
| 192 | 0034d810 | `ObjectParticleShareClump` | `ObjectParticleCloneClumpBinding` | EDIT |
| 200 | 00350450 | `mdlEffectCloneHelperInstance` | `mdlEffectCloneScreenSprite` | ACCEPT-HIGH |
| 207 | 00329490 | `mdlSetObjectHeaderValue` | `ParticleSetPackedColor` | ACCEPT-HIGH |
| 212 | 00352e10 | `btlEplNewIdHandle` | `btlEplCreateUnitLightModelWork` | ACCEPT-HIGH |
| 212 | 00352f20 | `btlEplFreeIdHandle` | `btlEplFreeUnitLightModelWork` | ACCEPT-HIGH |
| 212 | 00355dd0 | `btlEplNewWideIdHandle` | `btlEplCreateLightModelWork` | ACCEPT-HIGH |
| 212 | 00355ee0 | `btlEplFreeWideIdHandle` | `btlEplFreeLightModelWork` | ACCEPT-HIGH |
| 212 | 00356b00 | `btlEplNewZeroedIdHandle` | `btlEplCreatePlacementModelWork` | ACCEPT-HIGH |
| 212 | 00356c20 | `btlEplFreeZeroedIdHandle` | `btlEplFreePlacementModelWork` | ACCEPT-HIGH |
| 213 | 00352eb0 | `btlEplNewIdHandleFromUnit` | `btlEplCloneUnitLightModelWork` | ACCEPT-HIGH |
| 213 | 00355e70 | `btlEplNewWideIdHandleFromUnit` | `btlEplCloneLightModelWork` | ACCEPT-HIGH |
| 213 | 00356ba0 | `btlEplNewZeroedIdHandleFromUnit` | `btlEplClonePlacementModelWork` | ACCEPT-HIGH |
| 213 | 003570b0 | `btlEplNewCameraModelFromUnit` | `btlEplCloneCameraModelWork` | ACCEPT-HIGH |
| 217 | 00354b20 | `btlEplAllocColorValueTarget` | `btlEplAllocFieldLightPair` | ACCEPT-HIGH |
| 217 | 00354b50 | `btlEplFreeColorValueTarget` | `btlEplFreeFieldLightPair` | ACCEPT-HIGH |
| 217 | 00354b80 | `btlEplStepColorValueTargetFade` | `btlEplStepFieldLightPairFade` | ACCEPT-HIGH |
| 233 | 003271c0 | `ParticleSetAuxResource` | `ParticleReplaceTlpAnimation` | ACCEPT-HIGH |
| 242 | 007ce528 | `gMdlCueCacheUseCounter` | `gMdlCueCacheInsertionCounter` | ACCEPT-HIGH |

Identifier renames without an address (inline helpers, statics): `kwlnDegreesWithinHalfTurn` -> `kwlnDegreesNotOver180` (r0), `mdlCueIsStreamedOnly` -> `mdlSkipsEnemyCueLoad` (r72), `sSfdCueTable` -> `sSndAllocatorRecords` (r49), `sSfdDecodeSlots` -> `sSndBankSlots` (r52); `mdlAllocBlendTrack` / `nmCmdListDefaultExitCallback` went through `tools/rename.py` where the registry had them.

## Struct members

| Row | Struct | Old | New |
|---:|---|---|---|
| 8 | `MemcardSlotTable` | `valid` | `used` |
| 10 | `GslCacheState` | `available` | `freeCountIncludingHead` |
| 17 | `NmManager` | `exitCallback` | `itemExitCallback` |
| 26 | `HCdvdCache` | `requestData` | `ownerKey` |
| 27 | `HCdvdRequest` | `archiveFileCount` | `cacheCandidateCount` |
| 34 | `MaestroResourceWork` | `completedRecords` | `frameEndMarkersPassed` |
| 35 | `HSfd` | `streamDescriptor` | `decoderWorkAlias` |
| 37 | `HSfd` | `quads` | `quadVertices` |
| 38 | `HSfd` | `isStart` | `autoStartAndStopTask` |
| 39 | `HSfd` | `ownsCamera` | `rendererReinitPending` |
| 41 | `HSfdMovieDef` | `fadeEnabled` | `timedFadeOutEnabled` |
| 42 | `HSfdAsyncEntry` | `resultH` | `dictionaryDescriptor` |
| 42 | `HSfdAsyncEntry` | `result3` | `clumpSetupArg` |
| 46 | `HsndBackendControl` | `timeout` | `bufferSizingRate` |
| 46 | `HsndBackendControl` | `pending` | `fileBufferMultiplier` |
| 47 | `HsndStreamTaskWork` | `completedFrames` | `loadWaitTicks` |
| 51 | `HSfdDecodeSlot` | `outputHandle` | `synthBankHandle` |
| 51 | `HSfdDecodeSlot` | `decodeHandle` | `sqHandle` |
| 54 | `AfPack` | `timing` | `endpointKeys` |
| 54 | `AfPackTiming` | `start` | `firstHelperKey` |
| 54 | `AfPackTiming` | `end` | `secondHelperKey` |
| 55 | `AfPackSectionRecord` | `start` | `firstHelperKey` |
| 55 | `AfPackSectionRecord` | `end` | `secondHelperKey` |
| 56 | `RuntimeWork` | `requestFlags` | `packInput` |
| 58 | `RuntimeRenderVectors` | `position` | `firstEndpoint` |
| 58 | `RuntimeRenderVectors` | `normal` | `secondEndpoint` |
| 60 | `RuntimeRibbonParam` | `alpha` | `turnWeight` |
| 61 | `RuntimeInterpolation` | `from` | `fadeStartTime` |
| 61 | `RuntimeInterpolation` | `to` | `fadeDuration` |
| 62 | `RuntimeResetEntry` | `delay` | `fadeGate` |
| 70 | `PrimDesc` | `hash` | `typeId` |
| 79 | `MdlFrameDispatch` | `begin` | `sample` |
| 79 | `MdlFrameDispatch` | `create` | `sampleTowardBaseColor` |
| 83 | `MdlAnimEntry` | `identityMat` | `clipMatrix` |
| 83 | `Model` | `identityMat` | `clipMatrix` |
| 91 | `MdlStream` | `blendRequest` | `baseUvDictionaryRequest` |
| 91 | `MdlStream` | `trackRequests` | `clipUvDictionaryRequests` |
| 92 | `MdlTrackAnim` | `blendTrack` | `uvResources` |
| 92 | `Model` | `trackAnim` | `uvAnim` |
| 92 | `MdlTrackAnim` | `timeCopy` | `secondaryTime` |
| 96 | `MdlRuntimeData` | `motionData` | `modelEffects` |
| 98 | `Model` | `shadowLightMaxAngle` | `shadowLightAngleThreshold` |
| 98 | `Model` | `shadowLightBlend` | `shadowLightBaseBlend` |
| 105 | `MdlEffectLightState` | `frameMatrix` | `customCameraMatrix` |
| 106 | `MdlEffectTrack` | `active` | `frameDelayRemaining` |
| 107 | `MdlEffectTrackResource` | `trackCount` | `trackSlotCapacity` |
| 108 | `MdlEffectTrackOutput` | `left` | `centerOffsetX` |
| 108 | `MdlEffectTrackOutput` | `top` | `centerOffsetY` |
| 108 | `MdlEffectTrackOutput` | `right` | `halfWidth` |
| 108 | `MdlEffectTrackOutput` | `bottom` | `halfHeight` |
| 109 | `MdlEffectSpriteQuad` | `left` | `centerOffsetX` |
| 109 | `MdlEffectSpriteQuad` | `top` | `centerOffsetY` |
| 109 | `MdlEffectSpriteQuad` | `right` | `halfWidth` |
| 109 | `MdlEffectSpriteQuad` | `bottom` | `halfHeight` |
| 112 | `MdlEffectSingleClone` | `id` | `kind` |
| 113 | `EffMultipartBlock` | `vertexCount` | `verticesPerPart` |
| 113 | `EffMultipartBlock` | `indexCount` | `totalVertexCount` |
| 124 | `MdlEffectBezierState` | `opacity` | `sizeScale` |
| 124 | `MdlEffectBezierState` | `spin` | `angleOffset` |
| 124 | `MdlEffectBezierState` | `scale` | `angleScale` |
| 125 | `MdlEffectBezierState` | `control2` | `spinAxisPoint` |
| 126 | `EffectPackedOpacityKeys` | `resourceId` | `drawSlotWord` |
| 135 | `EffTrackRecord` | `drawStart` | `particleUpdateStartTick` |
| 136 | `EffTrackRecord` | `width` | `particleScaleTenths` |
| 139 | `EffThunderParameters` | `lengthScale` | `bendAngle` |
| 139 | `EffThunderParameters` | `lengthSpread` | `bendAngleVariation` |
| 140 | `EffThunderParameters` | `visible` | `zTestEnabled` |
| 148 | `MdlRuntimeState` | `duration` | `segments` |
| 148 | `MdlRuntimeState` | `width` | `uSpan` |
| 149 | `MdlEffectWindParameters` | `duration` | `segments` |
| 150 | `MdlEffectWindParameters` | `width` | `uSpan` |
| 150 | `MdlEffectFunnelParameters` | `width` | `uSpan` |
| 150 | `MdlEffectFallingFunnelParameters` | `width` | `uSpan` |
| 150 | `MdlEffectSpiralParameters` | `width` | `uSpan` |
| 151 | `MdlEffectFunnelParameters` | `vSpanVariation` | `initialVOffsetVariation` |
| 151 | `MdlEffectFallingFunnelParameters` | `vSpanVariation` | `initialVOffsetVariation` |
| 151 | `MdlEffectSpiralParameters` | `vSpanVariation` | `initialVOffsetVariation` |
| 152 | `MdlEffectFunnelParameters` | `angleStep` | `angleSpan` |
| 152 | `MdlEffectFunnelParameters` | `angleStepVariation` | `angleSpanVariation` |
| 152 | `MdlEffectFunnelParticle` | `angleStep` | `angleSpan` |
| 152 | `MdlEffectSpiralParameters` | `angleStep` | `angleSpan` |
| 152 | `MdlEffectSpiralParameters` | `angleStepVariation` | `angleSpanVariation` |
| 152 | `MdlEffectSpiralParticle` | `angleStep` | `angleSpan` |
| 153 | `MdlEffectFallingFunnelParameters` | `stepLength` | `stripLength` |
| 153 | `MdlEffectFallingFunnelParameters` | `stepLengthVariation` | `stripLengthVariation` |
| 153 | `MdlEffectFallingFunnelParticle` | `stepLength` | `stripLength` |
| 155 | `MdlEffectEntry30` | `mark` | `age` |
| 155 | `MdlEffectEntry2C` | `mark` | `age` |
| 159 | `FlashEvolvingRadialParticle` | `angularVelocity` | `verticalVelocity` |
| 159 | `FlashEvolvingRadialParticle` | `verticalVelocity` | `angularVelocity` |
| 160 | `FlashEvolvingRadialConfig` | `verticalVelocity` | `angularVelocity` |
| 160 | `FlashEvolvingRadialConfig` | `verticalRandomness` | `angularRandomness` |
| 160 | `FlashEvolvingRadialConfig` | `angularAcceleration` | `sharedAcceleration` |
| 160 | `FlashEvolvingRadialConfig` | `angularVelocity` | `verticalVelocity` |
| 160 | `FlashEvolvingRadialConfig` | `angularRandomness` | `verticalRandomness` |
| 161 | `FlashTexturedMotion` | `angularOffset` | `radialOffset` |
| 161 | `FlashTexturedMotion` | `angularOffsetRandomness` | `radialOffsetRandomness` |
| 161 | `FlashTexturedMotion` | `angularVelocity` | `radialVelocity` |
| 161 | `FlashTexturedMotion` | `angularRandomness` | `radialVelocityRandomness` |
| 161 | `FlashTexturedMotion` | `angularAcceleration` | `radialAcceleration` |
| 162 | `FlashTexturedDirectionalParticle` | `angularVelocity` | `radialVelocity` |
| 162 | `FlashTexturedDirectionalParticle` | `angularOffset` | `radialOffset` |
| 163 | `FlashAgedBoxMotion` | `angularVelocity` | `travelVelocity` |
| 163 | `FlashAgedBoxMotion` | `angularVelocityRandomness` | `travelVelocityRandomness` |
| 163 | `FlashAgedBoxMotion` | `angularAcceleration` | `travelAcceleration` |
| 164 | `FlashAgedBoxParticle` | `angularVelocity` | `travelVelocity` |
| 165 | `MdlEffectBillboardParams` | `minimum` | `lengthGrowthFrames` |
| 167 | `FlashTexturedStripMotion` | `topU` | `topV` |
| 168 | `FlashStripParameters` | `bottomU` | `bottomV` |
| 168 | `FlashQuadParameters` | `topU` | `topV` |
| 168 | `FlashQuadParameters` | `bottomU` | `bottomV` |
| 169 | `FlashStripParameters` | `flip` | `useFullTextureWidth` |
| 178 | `MdlEffectBeamWork` | `matrix` | `flareParameters` |
| 182 | `BlurFilterNode` | `nodePrevious` | `configColorPrefix` |
| 182 | `BlurFilterNode` | `tag` | `configColorHalf14` |
| 182 | `BlurFilterNode` | `owner` | `configColorWord18` |
| 183 | `BlurFilterConfiguration` | `spread` | `angleTrack` |
| 184 | `MdlEffectKindBlock` | `mark` | `packedColor` |
| 185 | `MdlPoolSprite` | `count` | `elapsed` |
| 188 | `MdlEffectSource` | `count` | `parameterBytes` |
| 189 | `EffSourceDescriptor` | `clumpInput` | `clumpBytes` |
| 191 | `ObjectParticleRecord` | `rotationMode` | `paletteStartIndex` |
| 191 | `ObjectParticleSettings` | `faceMode` | `paletteSelectionMode` |
| 196 | `DistortParticleSettings` | `fadeVariation` | `pass1SizeVariation` |
| 198 | `DistortParticleSourceList` | `active` | `ticks` |
| 198 | `DistortParticleSourceRecord` | `state` | `age` |
| 202 | `MdlEffectKindBlock20` | `mark` | `packedColor` |
| 203 | `FlashRandomParticle` | `angle` | `edgeFractionU16` |
| 204 | `FlashRandomParticle` | `alpha` | `widthFactorU8` |
| 204 | `FlashRandomParams` | `opacity` | `widthVariation` |
| 208 | `EffHlpWork` | `zero` | `positionAndRotation` |
| 210 | `BtlEplSelect` | `kind` | `anchorMatchMode` |
| 211 | `MdlEffectCloneSource` | `params` | `modelWork` |
| 214 | `BtlEplEffect` | `count` | `elapsedFrames` |
| 220 | `BtlEplLightParam` | `rotate` | `animationSpeed` |
| 221 | `MdlEffectMotionRequest` | `suppressMotion` | `elapsedFrames` |
| 223 | `MdlEffectRandomBlock` | `frame` | `cameraHelperIndex` |
| 224 | `BtlEplCameraParameters` | `preservePose` | `skipInitialPoseReset` |
| 225 | `MdlEffectDarkParameters` | `enabled` | `restoreUnitHomePoses` |
| 231 | `ObjectParticleInstance` | `recordCount` | `primaryCount` |
| 231 | `EffParticleInstance` | `recordCount` | `primaryCount` |
| 231 | `DistortParticleHeader` | `recordCount` | `primaryCount` |
| 232 | `EffParticleInstance` | `models` | `childTrees` |
| 232 | `EffParticleInstance` | `modelAllocation` | `childTreeAllocation` |
| 234 | `MdlEffectFrameDuration` | `duration` | `ticksMinusOne` |
| 235 | `MdlEffectRecordBlock` | `count` | `parameterBytes` |
| 235 | `MdlEffectRecordBuffers` | `count` | `parameterBytes` |
| 236 | `MdlEffectRecordBlock` | `secondaryCount` | `secondaryBytes` |
| 236 | `MdlEffectRecordBuffers` | `secondaryCount` | `secondaryBytes` |
| 236 | `MdlEffectBinaryPrimitive` | `secondaryCount` | `secondaryBytes` |
| 236 | `MdlEffectSpawnSource` | `extra` | `secondaryBytes` |
| 237 | `MdlEffectSource` | `secondaryCount` | `secondaryBytes` |
| 239 | `MdlEffectWindParameters` | `drawFlag` | `zTestEnabled` |
| 239 | `MdlEffectFunnelParameters` | `drawFlag` | `zTestEnabled` |
| 239 | `MdlEffectFallingFunnelParameters` | `drawFlag` | `zTestEnabled` |
| 239 | `MdlEffectSpiralParameters` | `drawFlag` | `zTestEnabled` |
| 97 | `MdlRuntimeData` | `cueState` | `cueAndEffectState` (hand row: the anonymous struct's `mode` -> `effectLayer`, every use, `config/enum_rules.txt` receivers and the `tools/enum_sites.py` rule names) |

## Constants, types and other identifiers

| Row | Old | New |
|---:|---|---|
| 0 | `kwlnDegreesWithinHalfTurn` | `kwlnDegreesNotOver180` |
| 17 | `nmCmdListDefaultExitCallback` | `nmCmdListDefaultItemExitCallback` |
| 22 | `NMCMD_FLAG_MOVED_DOWN` | `NMCMD_FLAG_MOVED_FORWARD` |
| 22 | `NMCMD_FLAG_MOVED_UP` | `NMCMD_FLAG_MOVED_BACKWARD` |
| 40 | `HSFD_STATE_FADE_IN` | `HSFD_STATE_INITIAL_PLAYBACK` |
| 44 | `HSND_CHANNEL_STARTING` | `HSND_CHANNEL_NO_UPDATE_ACTION` |
| 45 | `HSND_START_SE` | `HSND_START_FILE_ALT` |
| 45 | `HSND_START_SE_WITH_PARAM` | `HSND_START_MEM_VOICE_COUNT_1` |
| 45 | `HSND_START_STREAM` | `HSND_START_MEM_INDEX` |
| 63 | `AFTER_INTERP_REQUESTED` | `AFTER_INTERP_FADE_ACTIVE` |
| 72 | `mdlCueIsStreamedOnly` | `mdlSkipsEnemyCueLoad` |
| 93 | `mdlAllocBlendTrack` | `mdlAllocUvAnimResources` |
| 100 | `MDL_FLAG_SPECIAL_TRANS_VISIBLE_ATOMICS` | `MDL_FLAG_SPECIAL_TRANS_SECOND_PASS_VISIBLE_ATOMICS` |
| 218 | `BTL_EPL_KIND_COLOR_VALUE_TARGET_FADE` | `BTL_EPL_KIND_FIELD_LIGHT_PAIR_FADE` |
| 43 | `HSND_BGM_UNK_34` | `HSND_BGM_ADX_61` |
| 43 | `HSND_BGM_UNK_48` | `HSND_BGM_ADX_82` |
| 43 | `HSND_BGM_UNK_49` | `HSND_BGM_ADX_83` |
| 43 | `HSND_BGM_UNK_50` | `HSND_BGM_ADX_84` |
| 43 | `HSND_BGM_UNK_56` | `HSND_BGM_ADX_90` |
| 43 | `HSND_BGM_UNK_58` | `HSND_BGM_ADX_92` |
| 48 | `HSND_STREAM_TASK_START` | `HSND_AFS_LOAD_TASK_START` |
| 48 | `HSND_STREAM_TASK_WAIT` | `HSND_AFS_LOAD_TASK_WAIT` |
| 48 | `HSND_STREAM_TASK_DONE` | `HSND_AFS_LOAD_TASK_DONE` |
| 53 | `HSFD_DECODE_REQUEST_HD` | `HSND_BANK_REQUEST_HD` |
| 53 | `HSFD_DECODE_WAIT_HD` | `HSND_BANK_WAIT_HD` |
| 53 | `HSFD_DECODE_REQUEST_BD` | `HSND_BANK_REQUEST_BD` |
| 53 | `HSFD_DECODE_WAIT_BD` | `HSND_BANK_WAIT_BD` |
| 53 | `HSFD_DECODE_REQUEST_SQ` | `HSND_BANK_REQUEST_SQ` |
| 53 | `HSFD_DECODE_WAIT_SQ` | `HSND_BANK_WAIT_SQ` |
| 53 | `HSFD_DECODE_UPLOAD_MEMORY_BANK` | `HSND_BANK_UPLOAD_MEMORY` |
| 53 | `HSFD_DECODE_SLOTS` | `HSND_BANK_SLOT_COUNT` |
| 54 | `AfPackTiming` | `AfPackEndpointKeys` |
| 43 | `HSND_BGM_UNK_34` | `HSND_BGM_ADX_61` |
| 43 | `HSND_BGM_UNK_48` | `HSND_BGM_ADX_82` |
| 43 | `HSND_BGM_UNK_49` | `HSND_BGM_ADX_83` |
| 43 | `HSND_BGM_UNK_50` | `HSND_BGM_ADX_84` |
| 43 | `HSND_BGM_UNK_56` | `HSND_BGM_ADX_90` |
| 43 | `HSND_BGM_UNK_58` | `HSND_BGM_ADX_92` |
| 48 | `HSND_STREAM_TASK_START` | `HSND_AFS_LOAD_TASK_START` |
| 48 | `HSND_STREAM_TASK_WAIT` | `HSND_AFS_LOAD_TASK_WAIT` |
| 48 | `HSND_STREAM_TASK_DONE` | `HSND_AFS_LOAD_TASK_DONE` |
| 53 | `HSFD_DECODE_REQUEST_HD` | `HSND_BANK_REQUEST_HD` |
| 53 | `HSFD_DECODE_WAIT_HD` | `HSND_BANK_WAIT_HD` |
| 53 | `HSFD_DECODE_REQUEST_BD` | `HSND_BANK_REQUEST_BD` |
| 53 | `HSFD_DECODE_WAIT_BD` | `HSND_BANK_WAIT_BD` |
| 53 | `HSFD_DECODE_REQUEST_SQ` | `HSND_BANK_REQUEST_SQ` |
| 53 | `HSFD_DECODE_WAIT_SQ` | `HSND_BANK_WAIT_SQ` |
| 53 | `HSFD_DECODE_UPLOAD_MEMORY_BANK` | `HSND_BANK_UPLOAD_MEMORY` |
| 53 | `HSFD_DECODE_SLOTS` | `HSND_BANK_SLOT_COUNT` |
| 54 | `AfPackTiming` | `AfPackEndpointKeys` (typedef; with its `AfPack.timing` / `start` / `end` members) |
| 28 | `HCDVD_READ_FINALIZING` / `HCDVD_READ_COMPLETE` at the two poll comparisons of `H_Cdvd_Read` | new enum `HCdvdAdxfPollResult`: `HCDVD_ADXF_POLL_FINISH` (3), `HCDVD_ADXF_POLL_REQUEUE` (4); every `HCDVD_READ_*` request state kept |

## Comment-only rows

All 83 COMMENT-ONLY rows were corrected (text only; `s16-engine comments 1..8`). The comment batches also carry the glosses the ACCEPT rows asked for next to their renames (rows 3 7 8 10 11 12 14 17 26 32 34 35-41 44-47 53 56 60 63 98 and the registry prose of `gMdlVoiceCueRows`). Where the registry (`config/name_sources.txt`) already carried the reviewer's evidence because `tools/rename.py` rewrote the line, no further prose edit was needed.

## Not applied, or only partly (listed, not hidden)

* Row 243 (`001ce880` / `FldUnit.wpnAnimId`): belongs to s16-field per the batch brief.
* Local-variable renames that rows mention in their notes and no tool covers (not needed for MATCH): the swapped misleading locals of the multipart block constructor (row 113: `vertexCount` / `indexCount` locals), the local `alphas` of the ribbon helper (row 60), and "update local ... if appropriate" suggestions. The members, functions, constants and the parameters `sampleTime` (`mdlMatAnimSampleAndApply`), `time` / `baseWeight` (`mdlMatAnimBlendTowardBaseColor`), `owner` (`mdlCreateAttachmentAfPack`), `dictionaryDescriptor` / `clumpSetupArg` (`hsfdAsyncRequest`) are done.
* Per-row prose in the generated docs: `docs/data/bindings.tsv`, `docs/engine-effect-tables.md` and the other generated pages were regenerated by their generators (see gates), not edited by hand. Historical prose under `docs/notes/` and `docs/matching-levers.md` / `docs/tu_split.md` still spells old names (they describe the state at the time).


## Differences from the review, found by the gates

* **Two renames joined spellings of one function.** `tools/rename.py` rewrites every spelling of an address, and `mdlManager.c` had spelled the same function twice with two prototypes (`func_00320640(u32, f32, f32)` and `mdlMatAnimApplyWithPivot(u8 **, f32, f32)`; r78) and called `func_0031e270` with no prototype at all (r74: the header prototype `(MdlFileAttachment *, u32)` now applied to `(resources->pendingAttachment, mdl)`). The first full verify showed it: 116 COMPILE_ERROR rows, all of `mdlManager.c`. Fix (commit `one prototype where a rename joined two typed spellings`): one `u8 **` prototype for `mdlMatAnimBlendTowardBaseColor` (the call sites pass `(u8 **)mdl->trackCurrent` and `player->current`), the parameter of `mdlCreateAttachmentAfPack` is named `owner` as the review asks (type `u32` kept: no pointer-width or ABI change) and the call passes `(u32)mdl`. Both new casts are on the argcast allowlist (`config/argcast_allowlist.txt`), the stale `(u32)player->current` line is gone. After it the unit is 116/116 MATCH. The same joins made `tests/test_proto_conflicts.py` and `proto_conflicts --gate` flag `mdlMatAnimSampleAndApply` (mdlManager.c declared `int *`, the definition takes `MdlMatAnimNode **`): both functions now have their real prototype in `mdlFile.h`, the mdlManager.c externs are gone, the u8 ** cast became `(MdlMatAnimNode **)mdl->trackCurrent` (argcast allowlist line updated) and `config/proto_conflicts_baseline.txt` lost the `mdlMatAnimBlendTowardBaseColor` entry (a fall).
* Gate keys that follow member and function renames: `config/argcast_allowlist.txt` (`trackAnim` -> `uvAnim`, `resultH` -> `dictionaryDescriptor`, the decode-slot handles), one `config/enum_rules.txt` receiver (`blendTrack` -> `uvResources`), the accepted magic key `F:MdlRuntimeState.duration` -> `segments` (`config/magic_accepted.txt`; the readability ratchet otherwise counted its six sites as new debt), the `enum_sites` rules of r97 (`names=["effectLayer"]`), and registry prose naming renamed members (`config/name_sources.txt`, `config/enum_sources.txt`).
* The generated pages (`docs/data/bindings.tsv`, `docs/data/binding-summary.tsv`, `docs/data-tables*.md`, `docs/provisional-enums.md`) were regenerated by their generators; `docs/engine-effect-tables.md` and `docs/tu_split.md` (current-state tables) follow the renames by hand.

## Gates (epyc, a work branch tip; base: train608 + `p3fes-complete` 4c73ff43b3)

* Full `verify.py` vs the baseline report: 14,049 results, **zero status or normalized-diff differences** (MATCH 10,247 / NONMATCHING 3,800 / STUB 2; first-party 8,238 MATCH, 7 NONMATCHING), 0 COMPILE_ERROR on the final tree.
* Final tip: `ninja` (SLUS_216.21 sha1 `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb` OK, `config/checksum.sha1`), `ninja lint literals data protos protonames returns defuse`, `link_report` (the same three external-symbol notes), `proto_conflicts --gate --lint` (baseline lost one entry), `progress --check-dir` (8,238 of 8,245 functions): pass. The generated pages are regenerated and their `--check` runs pass.
* `reloc_audit --gate`: 0 wrong call targets. `plausibility_audit.py --gate --callcast --unions --unions2 --puns --launder --pragmas --rwslots --argcast`: 0 findings. `name_audit --gate`, `name_dupes --gate`, `name_truth --gate` (6 on the debt list, unchanged), `provisional.py check` and `enums --check` (0 problems), `enum_sites.py --check`, `defuse_check --gate`: pass. `readability.py --gate`: no count above the baseline (no baseline commit). `eol_check`: 0 wrong line endings in 121 changed files. `pytest -q tests`: 1,733 passed, 4 skipped, 31 subtests passed (9 min); the first run on the intermediate tip failed `tests/test_proto_conflicts.py` on the joined `mdlMatAnimSampleAndApply` prototype (fixed above)

## Orpheus references

`git grep -w -F` of the specific old identifiers on the private Orpheus `origin/main` (`d0a3ddbb3`), excluding `parked/p4`, `third_party` and `*.md`; generic member names (`count`, `width`, `mode`, `left`, ...) are not attributable by text and were not searched. Orpheus must follow these names in its next decomp bump (old name | files x hits; mostly `tools/mipsdiff/sigs.txt`, `tools/p3/data/twinmap.tsv`, `config/mirror_fixes*.txt`, `config/port_symbols_manual.txt`):

* FallingFunnelWindInitEntries | docs/platform/crt_callers.tsv x1, tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* FlashEvolvingRadialEmitQuads | docs/platform/crt_callers.tsv x2, tools/mipsdiff/sigs.txt x2, tools/p3/data/override_map.tsv x2, tools/p3/data/twinmap.tsv x2
* FlashRadialEmitQuads | docs/platform/crt_callers.tsv x2, tools/gen_port.py x1, tools/mipsdiff/sigs.txt x2, tools/p3/data/override_map.tsv x2, tools/p3/data/twinmap.tsv x2
* GeometryBlockSetTextureFromHandle | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* ObjectParticleShareClump | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* ParticleSetAuxResource | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* ParticleSetLinkedGroup | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* ParticleSetMaterialSlot | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* ParticleSetTextureFromHandle | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* RingRebuildCircleScaled | docs/platform/crt_callers.tsv x3, tools/mipsdiff/sigs.txt x2, tools/p3/data/override_map.tsv x2, tools/p3/data/twinmap.tsv x2
* RingScaledCircleUpdateColor | tools/p3/data/override_map.tsv x2
* RingUpdateLineSegment | tools/mipsdiff/sigs.txt x2, tools/p3/data/override_map.tsv x2, tools/p3/data/twinmap.tsv x2
* RingWriteLineColour | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* SpiralWindInitEntries | docs/platform/crt_callers.tsv x1, tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* ThunderBoltWriteRows | docs/platform/crt_callers.tsv x1, tools/mipsdiff/sigs.txt x2, tools/p3/data/override_map.tsv x2, tools/p3/data/twinmap.tsv x2
* ThunderOrbitBoltWriteRows | docs/platform/crt_callers.tsv x1, tools/mipsdiff/sigs.txt x2, tools/p3/data/override_map.tsv x2, tools/p3/data/twinmap.tsv x2
* ThunderPaddedGeometryDestroy | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* ThunderPairedWriteRows | docs/platform/crt_callers.tsv x1, tools/mipsdiff/sigs.txt x2, tools/p3/data/override_map.tsv x2, tools/p3/data/twinmap.tsv x2
* angleStep | config/mirror_fixes.txt x2
* blendTrack | tools/p3/oracle/fields.json x2
* btlEplAllocColorValueTarget | docs/platform/crt_callers.tsv x1, tools/p3/data/twinmap.tsv x2
* btlEplFreeColorValueTarget | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* btlEplFreeIdHandle | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* btlEplFreeWideIdHandle | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* btlEplFreeZeroedIdHandle | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* btlEplNewIdHandle | docs/platform/crt_callers.tsv x1, tools/p3/data/twinmap.tsv x2
* btlEplNewIdHandleFromUnit | docs/platform/crt_callers.tsv x1, tools/p3/data/twinmap.tsv x2
* btlEplNewWideIdHandle | docs/platform/crt_callers.tsv x1, tools/p3/data/twinmap.tsv x2
* btlEplNewWideIdHandleFromUnit | docs/platform/crt_callers.tsv x1, tools/p3/data/twinmap.tsv x2
* btlEplNewZeroedIdHandle | docs/platform/crt_callers.tsv x1, tools/p3/data/twinmap.tsv x2
* btlEplNewZeroedIdHandleFromUnit | docs/platform/crt_callers.tsv x1, tools/p3/data/twinmap.tsv x2
* btlEplStepColorValueTargetFade | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* cueState | config/mirror_fixes.txt x1
* effBlurFilterAllocSlotsSmall | config/mirror_fixes_late.txt x1, docs/platform/crt_callers.tsv x1, tools/p3/data/twinmap.tsv x2
* effBlurFilterFreeSlotsSmall | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* effBlurFilterSubmitZeroTimerSlotsChecked | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* exitCallback | config/mirror_fixes_late.txt x1, tools/p3/audit_indirect.py x2, tools/p3/callshape.py x8, tools/p3/check_abi.py x2
* fmGslContFreeNode | tools/p3/data/twinmap.tsv x2
* gHeapAllocCount | src/platform/kernel_heap.c x2
* identityMat | tools/p3/oracle/fields.json x2
* indexCount | config/mirror_zero_init.txt x1
* mdlAnimLoopRewind | tools/p3/data/twinmap.tsv x2
* mdlDoubleAtomicEntryW | tools/p3/data/twinmap.tsv x2
* mdlEffectCloneHelperInstance | docs/platform/crt_callers.tsv x1, tools/p3/data/twinmap.tsv x2
* mdlEffectCopyRecord | docs/platform/crt_callers.tsv x1, tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* mdlEffectEvalSubPose | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* mdlEffectFindNodeById | tools/p3/data/twinmap.tsv x2
* mdlEffectInitParticleState | docs/p3/override-failed.tsv x1, docs/platform/crt_callers.tsv x1, tools/mipsdiff/sigs.txt x2, tools/p3/data/override_map.tsv x2, tools/p3/data/twinmap.tsv x2
* mdlEffectResetEmitterTicks | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x4
* mdlEffectSetAllColors | tools/p3/data/twinmap.tsv x2
* mdlMatAnimApplyScaled | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* mdlMatAnimApplyWithPivot | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* mdlMatAnimCountAtomicMatch | docs/platform/crt_callers.tsv x1, tools/p3/data/twinmap.tsv x2
* mdlMatAnimCountClumpMatches | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* mdlMatAnimFlagMatchedAtomic | tools/p3/data/twinmap.tsv x2
* mdlReleaseAnimEntryTable | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* mdlReleaseBlendTrack | overrides/004b78b0.c x1, tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* mdlSetObjectHeaderValue | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* mdlSetWrapperValue | tools/mipsdiff/sigs.txt x2, tools/p3/data/twinmap.tsv x2
* mdlSetupAtomicMatFX | tools/p3/data/twinmap.tsv x2
* mdlSetupMatFXMaterials | tools/p3/data/twinmap.tsv x2
* motionData | config/mirror_fixes.txt x1, tools/p3/oracle/fields.json x2
* nmCmdListSetExitCallback | config/port0_views.tsv x1
* nmMesWindowReleaseCurrent | config/port0_views.tsv x1, tools/p3/data/twinmap.tsv x2
* sSfdCueTable | config/bounds_ledger.tsv x2, config/port_symbols_manual.txt x3, tools/p3/audit_statics_xunit.py x2
* sSfdDecodeSlots | config/port_symbols_manual.txt x2
* shadowLightBlend | tools/p3/oracle/fields.json x2
* shadowLightMaxAngle | tools/p3/oracle/fields.json x2
* timeCopy | tools/p3/oracle/fields.json x2
* tmxImageWriteCallback | tools/p3/data/twinmap.tsv x2
* trackAnim | config/mirror_fixes.txt x1, tools/p3/oracle/fields.json x2
* vertexCount | config/mirror_zero_init.txt x1, src/render/p4gl.h x1, src/render/p4gl_im2d.c x4

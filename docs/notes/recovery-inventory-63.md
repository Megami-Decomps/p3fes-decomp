# Recovery inventory 63: w6-gfx: the reviewed readability-wave-6 names, fields, types and comments for the engine graphics batch

started from `p3fes-complete` `2468e993c9`, merged with `p3fes-complete` `91e06b6d5a` (, enums-5) and with `f41cb07d66` (, w6-sys: the HPad button split, `HPAD_BTN_*`, `H_Snd*` / `H_Cdvd*` names; status reference the baseline report).
Inputs: <worktree> (200 function names, 14 + 4 field rows, 151 comments, the types) and `W6-APPLY-eff.tsv` (149 function names, 96 field rows, 3 data names, 51 comments,
the types) with the reasons in `w6rev-mdl.tsv` / `w6rev-eff.tsv`. Nothing is merged to `p3fes-complete` or published. every build, verify and gate ran on epyc
(`~/p3decomp/w6g`, podman image `localhost/p3decomp-ci`).

| kind | rows in the lists | applied |
| --- | ---: | ---: |
| function names (eff G01-G07 + G04x, mdl G01-G08) | 349 (200 + 149) | **343** (6 not applied: G04x `effAfterGetSegmentLength` and the five mdl G03 names that conflict with `btlFormation.c`, see below); 14 of them replace an existing real name |
| data names (eff G08) | 3 | **3** |
| field rows (eff 96, mdl 14) + the 4 Model shadow-light rows the project asked for (medium in the review) | 114 | **114** |
| parameter / local renames of the function rows | 167 | **147** applied (the five skipped functions keep their parameter renames), 20 not (table below) |
| header comments (mdl G10 151, eff G11 51) | 202 | **196** (6 functions already carry a description), + 1 caller comment the review asks for |
| types (eff T01-T16, mdl merges + 54 high retypes, all MATCH-gated) | see "Types" | T04, T08, T10, T12, T13, T14, T15, T16 and 6 of the 54 retypes; the rest not applied |
| enums, medium / low rows, the slot-vocabulary choices | - | not applied, by instruction |

## Commits

| commit | what |
| --- | --- |
| `2a3b214d9d` | w6-sys D01: 8 data names (sMemcardFileKind / sMemcardSlot, sFieldBaseClearColor, sSndBankFilePaths, sSndCueTable, sAsyncWorkerStack, sNewCycleCarryOverFlagIds, sInitialPersonaIdsJourney) |
| `e5d13ff31e` | w6-gfx eff G01: h_permixefc.c: 27 names (the transition record family, party panel, area panel, escape cut-in and fusion-spell cut-in helpers) with the mass call-site rewrite (h_permixefcStartTransition 665, StepTransition 85, AllocTransitions 24), parameters renamed |
| `58a914063b` | w6-sys F01: HPad btn[2] -> btn (HPadButtons) + virtualBtn (HPadVirtualButtons); released -> previousPressed, justReleased -> justPressedRepeat (985 readers in 49 files) |
| `bb592c9001` | w6-gfx eff G01: the six local extern re-declarations of the transition helpers go (game_support.h declares them; h_cutin.c already included it) |
| `1e3604819a` | w6-sys F02: KwlnVideoMode.aspect / HsndInitParams.outputLevel -> vfreq (MWSFD_INIT_PRM.vfreq: 59.94 / 29.97) |
| `3425ee9975` | w6-sys F03: sound bank slot fields (HsndSlotWork bankSlot / fileIndex / fromMemory / hdData ... sqSize; HSfdDecodeSlot hdAddress / bdAddress / sqAddress / hdSource / bdSource / sqSource in all four definitions) |
| `2e317e6362` | w6-sys F04: HSfdAsyncEntry texture / clump / textureDictionary (four definitions), source retyped RwStream* (+ the prototype and the h_sfdply.c stream reader externs), HmallocLoadWork resourceA / resourceB retyped HCdvd* |
| `c8b235a64c` | w6-sys F05: HCdvdFileContext / HCdvdStreamContext callback slots take the RtFileSystem names (fsGetObject, fsClose, open, close, read, write, setPosition, isEOF, fExists) |
| `aa701ba5b5` | w6-sys G01 h_cdvd.c: 8 names (H_Cdvd_Noop, H_Cdvd_CreateArchiveFileSystem / InitFileSystems / CacheAddArchiveEntries / HddFile* / CreateHddFileSystem) + 3 parameter rows |
| `aa853ed1d5` | w6-gfx mdl G01: mdlManager.c: 23 names (animation slots / resource sets, UV animations, planar shadow, special transparency, stream parser, mdlUpdate / mdlDraw) with parameters renamed; mdlGetFrameNameUserData -> mdlGetMaterialNameUserData, mdlSetupNamedFrameAnims -> mdlSetupUvAnims |
| `b8855be5fb` | w6-gfx mdl G02: mdlFile.c: 15 names (PC model id decode, weapon attach for the NPC-form and BTLCHAR party models, effect list nodes, attachment / cue owner, material animation lists) with parameters renamed |
| `5471f41938` | w6-gfx mdl G03: mdlEffect.c core (effect layers, geometry blocks, tree build / destroy / clone, child position / rotation / scale / colour): 12 names, parameters renamed |
| `ebc8fffd8a` | w6-gfx mdl G04: mdlEffect.c particle emitters (Particle*, EffConeAngleApplyScale, EffSwayParticle*, mdlEffectAdvanceRibbon): 13 names, 3 wrong existing names fixed (ParticleReleaseRecords -> ParticleResetEmitterTicks, mdlEffectSetUnitWeight -> ParticleProjectVerticesUnitScale), parameters renamed |
| `f3a76c496a` | w6-gfx mdl G05: mdlEffect.c wind kinds (Funnel / FallingFunnel / Spiral reset, init, alloc, free, pack colours; WindCreateKindEntry and the instance slots): 26 names, parameters renamed |
| `7b149287d2` | w6-gfx mdl G06: mdlEffect.c sprite and blur filter kinds (mdlEffectCreateInstance / GridForRecord / shake records, effBlurFilter* slot, copied and direct families): 42 names, parameters renamed |
| `b5e09e3328` | w6-gfx mdl G07: mdlEffect.c model, object-particle and distort-particle kinds (EffModel*, EffHelperRebindModel, ObjectParticle*, DistortParticle*): 26 names, 2 wrong existing names fixed (ObjectParticleReleaseSource -> ObjectParticleResetEmitterTicks, DistortParticleReleaseSource -> DistortParticleResetEmitterTicks), parameters  |
| `b70d1860b3` | w6-gfx mdl G08: mdlEffect.c API and EPL kinds (script shake commands, screen sprite, camera fade, btlEpl* handle / colour / unit placement / camera model / camera fov, EffBattle*, mdlEffectInstance*): 44 names incl. the ThunderSetFirstQuad swap (0x352c10 -> LineNovaInstanceStorePosition, then 0x337dd0 -> ThunderSetFirstQuad), pa |
| `bb1821ff71` | w6-sys G02 h_chrdsp.c: 2 names (H_Chrdsp_SetDrawMiddleLayer / SetDrawTopLayer) + 2 parameter rows |
| `4796f26aa8` | w6-gfx eff G02: h_perefect2.c: 5 names (PerEfect2 task ready / start, camp sprite resource table accessors) with parameters renamed |
| `830c561f61` | w6-sys G03 h_snd.c: 11 names (H_Snd_Init / Update / StopChannel / StartChannel / LoadBankFromMemory / LoadBankFile / IsBankSlotReady / StopSeCue / StopChannelFade / PlayFile / IsChannelPlaying) + 9 parameter rows |
| `56bed9affc` | w6-gfx eff G03: uttmx.c: 6 names (TMX raster create, Maestro cut-in frame draw / loaded / start / advance / colour offset) with parameters renamed |
| `c3a1598152` | w6-sys G04 h_sfdply.c: 8 names (H_SfdPlay_CreateTask, hsfdAsync* family) + 3 parameter rows |
| `e31a552946` | w6-gfx eff G04 (1/2): eff_after.c: 10 names (trail queue push / section offsets / side axis / segment length / fraction / turn factor, ribbon creation, trail init / destroy / rebuild) with parameters renamed; the AfPack parameters of the same group |
| `6f919e703e` | w6-sys G05 h_sndcom.c: 9 names (H_SndCom_TransferToIop / UpdateBankSlots / RequestBankFile / RequestBankMemory / IsBankSlotReady / ReleaseBankSlot / StopCue / PlayCue, tmxImageReadCallback) + 6 parameter rows |
| `9ef4ce3d02` | w6-sys G06 h_memcard.c: 9 names (H_Memcard_BeginSave / PollCommand / StepSave / BeginLoad / StepLoad / BeginSlotScan / StepSlotScan / StepBootAreaCheck / StepSlotAreaCheck) + 9 parameter rows |
| `229bd60d15` | w6-gfx eff G04 prep: brRootCreateBattleResultTask (0x1ef500) moves from eff_afpack.c into br_root.c, where the retail unit boundary puts it (br_root.c starts at 0x1ef500; eff_afpack.c ends at 0x1ef340): MATCH, link plan unchanged. Without it the truth gate's outlier check starts to flag it as soon as eff_afpack.c has 8 named fun |
| `de2a3ab46e` | w6-sys G07 h_malloc.c: 9 names (gsUploadRasterTiles and the eight static gs* GS packet helpers with the P4 spellings) + 7 parameter rows |
| `4577641ef9` | w6-gfx eff G04 (2/2): eff_afpack.c: 4 names (AfPackBindResource, AfPackCreateInstance, AfPackStartSections, AfPackReleaseByOwner) |
| `2609d2bf17` | w6-sys G08 h_fileSetup.c: 3 names (hmallocApplyCarryOverImport, hmallocCmdStartCarryOverImport / hmallocCmdPollCarryOverImport) + 2 locals |
| `b2ead237b6` | w6-sys G09 kwln.c: 6 names (kwlnResetGameDataForNewCycle, kwlnVblankHandler, kwlnInitSubsystems, kwlnGetSecondaryLight, kwlnGet / SetFieldBaseClearColor) + 2 locals |
| `194ce7101e` | w6-sys G10 fmGslCont.c: 7 names (fmGslContCache* , fmGslContAllocNodes, fmGslContScaleColors, fmGslContDrawGouraudQuad) + 5 parameter rows |
| `f103dd7b4d` | w6-gfx eff G07: effMisc.c: effMiscDrawScreenColor (the full-screen colour overlay) |
| `3e028ef052` | w6-gfx eff G05: mdlEffect.c track / thunder / ring kinds: 26 names (TrackCreateFromScript / CopyFromRecord, Thunder bolt / paired / instance, RingCircle / RingLine / RingScaledCircle, Ring slots) with parameters renamed; ThunderBoltInitFade -> ThunderOrbitBoltInit, ThunderTextureForRecord -> ThunderCreateInstanceForRecord (0x337 |
| `6de6ec0673` | w6-gfx eff G06: mdlEffect.c flash quad and LineNova kinds: 68 names (the nine Flash kind families: ResetGeometry / CreateBlock / CloneBlock / FreeBlock / EmitQuads / QueueDraw, FlashQuad instance slots, FlashRandom*, LineNova create / destroy / instance) with parameters renamed; 3 wrong existing Flash names fixed (FlashRotatingU |
| `2f8bb7dfb3` | w6-sys T01: sSlotScanTable typed MemcardSlotTable* (five casts gone), hsfdAsyncRequest's ninth parameter named animationParam (definition + prototype) |
| `bc757b6df3` | w6-sys T01: HsndInitParams extended to the retail record's 0x20 bytes (zero tail, MATCH unchanged): the CRI init call reads eight words |
| `883bf8c8b7` | Merge p3fes-complete into a work branch |
| `b6c04e6043` | Merge p3fes-complete (: enums-5) into a work branch: conflicts in _frFont.c, mc.c, nmCmdList.c, _h_camp_fr_status.c, _h_camp_system.c respelled with this batch's names (btn / virtualBtn, H_Snd_IsChannelPlaying, H_Memcard_BeginSlotScan) |
| `724f962d05` | w6-sys C01: 73 header comments (h_cdvd.c, h_pad.c, h_chkmem.c, h_chrdsp.c, h_snd.c, h_sfdply.c, h_sndcom.c, h_memcard.c, h_malloc.c, h_fileSetup.c, kwlnTask.c, kwln.c, kwlnRoot.c, fmGslCont.c) |
| `aaed3241f9` | w6-sys R01: 175 name_reviewed.txt lines (99 review rows, the 72 new function names, 4 data names) |
| `a9830b9cc7` | w6-gfx fields G09 (1/2): Model shadow-light fields (unk_360 -> trackCurrent, unk_388 -> shadowFlags, unk_39c / 3a0 / 3a4 -> shadowMinDirY / Target / Blend, lookAtRotation / ParamA / ParamB -> shadowLightRotation / Blend / MaxAngle), MdlAttachedWpn.helperId, MdlAnimResource.uvMaterials, MdlEffectRoot / MdlEffectObject frameCount, |
| `408e4de0fd` | w6-gfx fields G09 (2/2): MaestroStreamArchiveHeader.colorOffset (the h_cutin.c copy of the archive header); field comments of the renamed members respelled (Model shadow-light block, GsResourceWork.poisonParticleFrame, the colour offset tables) |
| `5afd52af7f` | w6-gfx eff G08 data: gAfPackRenderTask (007ce2d0), gAfPackTexture (007ce2d4), gCampSystemMessageBmd (005d7ae0); the two AfPack globals registered in config/symbols_recovered.txt |
| `a46f87cfec` | w6-gfx comments (G10 mdl + G11 eff): 196 header comments (accepted / corrected rows of both reviews; the 5 eff_after / k_vpad marker-line descriptions are replaced by the new block; h_perefect2StartPerEfect2 mentions its caller btlVoiceUpdatePerEfect2EndPacket as the review asks), mdlFileAttachPcNpcWeapons's old 'battle characte |
| `671a70f09f` | w6-gfx: name_reviewed ledger lines for the 348 applied function names and 3 data names (right, high, w6rev-mdl / w6rev-eff); the truth-gate debt line of ParticleProjectVerticesUnitScale (its old name had no reason) is pruned |
| `807589456d` | w6-gfx types (eff G10, MATCH-gated 1/n): T12 h_perefect2IsPerEfect2Ready / StartPerEfect2 cast the task work to MaestroPerEffectWork (was MaestroMarkSpriteWork); T13 PerEfcMixraidWork (GsB270Work + GsB380Work merged, header / entry renamed, the stray GsArchiveTaskWork cast of IsReady fixed); T14 AreaPanelWork (GsE8Work + GsAnima |
| `d0eb68cf85` | w6-gfx types (eff G10 2/n): T04 RuntimePack -> AfPack (the 0x24-byte afterimage pack); docs respelled for the renamed addresses (docs/*.md, not batch notes) |
| `725a15829f` | w6-gfx types (mdl G11, MATCH-gated): 6 of the 54 high retypes: MdlEffectParticleInstance.entry, MdlPoolKind1 / 3 / 6 / MdlPoolSprite .next (self-typed), MdlRuntimeBlock.memory -> MdlAnimEntry*. The 44 parameter retypes, 3 local retypes and MdlEffectClumpOwner.clump are not applied: each one needs forward declarations, call-site  |
| `63ad5ba809` | w6-gfx fields G09 (3/3): MdlEffectRecordBuffers members (unk10 -> parameters, unk14 -> count, bufferA -> allocation, unk20 -> secondaryParameters, unk24 -> secondaryCount, bufferB -> secondaryAllocation): the six rows the review gives instead of the MdlEffectPrimitiveRecord merge (the merge is not applied) |
| `c6140bd0f3` | w6-gfx types (eff G10 T08): FlashParameters motion payload typed per flash kind (FlashDirectional / Textured / CenteredStrip / Box / AgedBox / TexturedStripMotion in a FlashMotion union at +0x60, same offsets and sizes); the 95 unkNN sites of the six EmitQuads functions respelled with the 85 named fields of the list (width, leng |
| `524925bb98` | w6-gfx fields G09 (4/4): FlashStripParameters.unkA8 -> bottomU (the strip kind's second texture coordinate bound, FlashQuadParameters.bottomU's word) and the comments that name it |
| `3df5cc671c` | w6-gfx fields G09 (5/5): RuntimeInterpolation.unk_28 split into firstPath / secondPath / matrix (the 0x4c-byte trail record; same offsets effAfterInitTrail's local view names) |
| `bc5205738c` | w6-gfx types: size checks for FlashMotion (0x48) and FlashParameters (0xa8) |
| `bbced488ec` | w6-gfx: proto_conflicts baseline lowered (H_Snd_PlayBgm, func_0010a370, effMiscDrawScreenColor, mdlEffectBuildFromResource / CloneWithNodes / DestroyWithNodes / SetChildPositions / SetChildRotations: the declarations agree now, 8 lines gone) |
| `cac86678c5` | w6-sys: proto conflicts and readability after the merge: gsUploadRasterTiles declared once with the P4 types (RwRaster*, u32), the retail_view_allowlist line follows H_SndCom_PlayCue's parameter names, HsndInitParams.pad10, the literal pad masks of the virtualBtn readers named (HPAD_BTN_*, HPAD_BTN_DIRECTIONS) |
| `c3c91af226` | w6-sys: the literal pad masks of the HPad readers named with HPAD_BTN_* (110 sites in 12 more files: the F01 split moved two magic-number keys of HPadButtons into the Event area; with the 30 virtualBtn sites no HPad key stays above the ratchet) |
| `4c0a6d7839` | w6-gfx: the five mdl G03 names that conflict with btlFormation.c's u32-handle views are not applied (FUN_00324bd0 / 003257e0 / 00325920 / 00325c10 / 00325d60 keep their placeholder spellings and their name_twins_allowlist / proto_conflicts_baseline lines): folding the spellings needs casts in btlFormation.c that the argcast gate |
| `fd5e63aac4` | w6-sys: readability baseline lowered (fn_placeholder 2,298 -> 2,245, fn_ph_refs 8,922 -> 8,621, magic_key 1,564 -> 1,560, magic_site 23,428 -> 23,254, param_ph_def 54 -> 45, fn_nocomment 828 -> 755, prov_upstream_unreviewed 1,175 -> 1,069) |
| `5ee4ddf6d5` | w6-gfx: argcast_allowlist lines follow the renamed parameters (particleAddress -> particle, data -> queue) |
| `04270ff5a2` | w6-gfx: PerEfcMixraidState constants for the two compares the typed work exposed (readability ratchet: PER_EFC_MIXRAID_LOADED / PLAYING); header comment of the moved brRootCreateBattleResultTask |
| `b757267d32` | w6-gfx: dead prototype func_00272330 leaves eff_afpack.c (its only caller moved with brRootCreateBattleResultTask) |
| `04209dc9d2` | w6-sys: plausibility after the parameter renames: argcast_allowlist lines follow the new parameter names (packetOut -> chain, archive -> archiveData, cardCode -> result, slot -> queueSlot, index -> bankSlot); gsUploadRasterTiles takes the image as void* (no cast at the call, the one integer use is a statement cast in gsBuildText |
| `335670eace` | w6-gfx: readability baseline lowered and re-based for the relocated function (fn_placeholder 2,298 -> 1,972, fn_ph_refs 8,922 -> 7,816, fn_nocomment 828 -> 637, field_unk_touched 464 -> 433, field_unk_untouched 1,491 -> 1,484, data_placeholder 338 -> 335, data_ph_refs 665 -> 661, fn_addr_named 276 -> 272, local_ph_def 80 -> 68,  |
| `3b16415fbc` | w6-sys: batch notes (docs/notes/recovery-inventory-62.md) |
| `6aab1d8d1b` | Merge 3b16415fbc (batch updates before) |
| `972bbda9d9` | w6-gfx: batch notes (docs/notes/recovery-inventory-63.md) |
| `c6d6941fd2` | Merge p3fes-complete ( content, 6aab1d8d1b) into a work branch |
| `f41cb07d66` | Progress snapshots and README figures at: game code 99.79% (8,238 of 8,245 functions), whole executable 74.80% |
| `fa77e43438` | Merge p3fes-complete (, f41cb07d66) into a work branch |
| `b725ed4284` | w6-gfx: readability baseline re-based on the merge (fn_placeholder 2,245 -> 1,919, fn_ph_refs 8,621 -> 7,515, fn_nocomment 755 -> 564, field_unk_touched 464 -> 433, ...) |


## Method

- **Functions**: `tools/rename.py` with `--no-unit-check` (this PC does not build; the units are verified on epyc), one plan per group and defining file (<worktree>
  from the two TSVs; reasons = the proposer's description + the review's reason, placeholders respelled with their final names or a bare `0xADDR`; class `inferred`). The rename is repo-wide
  (definition, declarations, call sites, comments, `#define` bodies, other config lines). Order as asked: eff G01 first (665 `StartTransition` + 85 `StepTransition` + 24 `AllocTransitions`
  sites in 23 files, 3 headers), mdl G01-G08, then eff G02-G07. THE SWAP ran as one plan in mdl G08: `0x352c10` `ThunderSetFirstQuad` -> `LineNovaInstanceStorePosition` (`old` entry) and
  `0x337dd0` `FUN_00337dd0` -> `ThunderSetFirstQuad` (one pass over the tokens; `name_sources` lines `ThunderSetFirstQuad 00352c10` replaced, the new one at `00337dd0`).
- **Parameters / locals**: <worktree> (renames inside the function extent, signature + brace-matched body, member accesses excluded, the new name must not exist in the
  extent; K&R definitions handled; the list's chains are applied in the listed order).
- **Fields**: the scoped libclang renamer of fields-2 (`f1_scan.py` / `f1_apply.py`: struct-owned members only), scanned on epyc at the committed tip right before each apply (212 units, 0 failures).
- **Types**: by hand with the compile / verify loop of epyc (`tools/verify.py`, status-identical vs `merged567.json`): a retype that does not compile or moves a byte is dropped.
- **Comments**: <worktree> (adapted from the w4 / w5 batches'): above the `// FUN_` marker (below pragma lines), `/* */` wrapped at 118 columns, the file's own line ending;
  a function with a description (above, on the marker line, between marker and brace, inside) is skipped and reported; placeholders, renamed names and renamed parameters (`` `name` ``) respelled.
- **Docs**: the renamed addresses are respelled in `docs/*.md` (not batch notes, not CONTRIBUTING).
- **Verification after every step**: a full `tools/verify.py` against `merged566` / `merged567` after the mdl G08, eff G06, the merge, the comments and the fields: 14,049 / 14,049 rows, 0 status,
  `normalized_diff`, `object_size`, `window` or relocation differences each time; units touched by a type edit were verified on their own.
- Environment: `P3_P4_ROOT` pointed at a non-existing path on this PC (the gate host has no Persona 4 checkout either).

## What was applied

### eff G01 `h_permixefc.c` (the sprite transition record family, party / area panels, escape and fusion-spell cut-ins): 27 names

| address | was | now | defined in |
| --- | --- | --- | --- |
| 0018b360 | `FUN_0018b360` / `func_0018b360` | `h_permixefcIsPerEfcMixraidReady` | h_permixefc.c |
| 0018b380 | `FUN_0018b380` / `func_0018b380` | `h_permixefcStartPerEfcMixraid` | h_permixefc.c |
| 0018b5f0 | `FUN_0018b5f0` / `func_0018b5f0` | `h_permixefcGetPerEfcMixraidFrame` | h_permixefc.c |
| 0018b6d0 | `FUN_0018b6d0` / `func_0018b6d0` | `h_permixefcAllocTransitions` | h_permixefc.c |
| 0018b700 | `FUN_0018b700` / `func_0018b700` | `h_permixefcStepTransition` | h_permixefc.c |
| 0018b7b0 | `FUN_0018b7b0` / `func_0018b7b0` | `h_permixefcEvalTransitionPosition` | h_permixefc.c |
| 0018ba60 | `FUN_0018ba60` / `func_0018ba60` | `h_permixefcEvalTransitionAlpha` | h_permixefc.c |
| 0018bb20 | `FUN_0018bb20` / `func_0018bb20` | `h_permixefcUpdateTransition` | h_permixefc.c |
| 0018bb80 | `FUN_0018bb80` / `func_0018bb80` | `h_permixefcUpdateTransitionAndDraw` | h_permixefc.c |
| 0018bc10 | `FUN_0018bc10` / `func_0018bc10` | `h_permixefcStartTransition` | h_permixefc.c |
| 0018bee0 | `FUN_0018bee0` / `func_0018bee0` | `h_permixefcSetPartyPanelMode` | h_permixefc.c |
| 0018c0a0 | `FUN_0018c0a0` / `func_0018c0a0` | `h_permixefcIsPartyPanelReady` | h_permixefc.c |
| 0018c0c0 | `FUN_0018c0c0` / `func_0018c0c0` | `h_permixefcSetPartyPanelVisible` | h_permixefc.c |
| 0018c150 | `FUN_0018c150` / `func_0018c150` | `h_permixefcDrawPartyPnlNormal` | h_permixefc.c |
| 0018c780 | `FUN_0018c780` / `func_0018c780` | `h_permixefcDrawPartyPnlFightStart` | h_permixefc.c |
| 0018ce50 | `FUN_0018ce50` / `func_0018ce50` | `h_permixefcDrawPartyPnlFighting` | h_permixefc.c |
| 0018db20 | `FUN_0018db20` / `func_0018db20` | `h_permixefcDrawPartyPnlSub` | h_permixefc.c |
| 0018dde0 | `FUN_0018dde0` / `func_0018dde0` | `h_permixefcSetPartyPnlSubMode` | h_permixefc.c |
| 0018e490 | `FUN_0018e490` / `func_0018e490` | `h_permixefcSetPartyPnlSubVisible` | h_permixefc.c |
| 0018e5c0 | `FUN_0018e5c0` / `func_0018e5c0` | `h_permixefcSetAreaPanelLabel` | h_permixefc.c |
| 0018e8e0 | `FUN_0018e8e0` / `func_0018e8e0` | `h_permixefcDrawAreaPanel` | h_permixefc.c |
| 0018eb30 | `FUN_0018eb30` / `func_0018eb30` | `h_permixefcSetAreaPanelVisible` | h_permixefc.c |
| 0018f060 | `FUN_0018f060` / `func_0018f060` | `h_permixefcIsBtlEscEfectReady` | h_permixefc.c |
| 0018f080 | `FUN_0018f080` / `func_0018f080` | `h_permixefcStartBtlEscEfect` | h_permixefc.c |
| 0018f0b0 | `FUN_0018f0b0` / `func_0018f0b0` | `h_permixefcGetBtlEscEfectFrame` | h_permixefc.c |
| 0018f0c0 | `FUN_0018f0c0` / `func_0018f0c0` | `h_permixefcIsBtlEscEfectHeld` | h_permixefc.c |
| 0018f0e0 | `FUN_0018f0e0` / `func_0018f0e0` | `h_permixefcReleaseBtlEscEfect` | h_permixefc.c |

### mdl G01 `mdlManager.c`: 23 names

| address | was | now | defined in |
| --- | --- | --- | --- |
| 00311480 | `FUN_00311480` / `func_00311480` | `mdlAnimResourceSetUpdate` | mdlManager.c |
| 00312d40 | `FUN_00312d40` / `func_00312d40` | `mdlHierarchyUpdateWithScaleKey` | mdlManager.c |
| 00313230 | `FUN_00313230` / `func_00313230` | `mdlAnimSlotInit` | mdlManager.c |
| 00313ca0 | `FUN_00313ca0` / `func_00313ca0` | `mdlTrackPlayerUpdate` | mdlManager.c |
| 003142b0 | `mdlGetFrameNameUserData` | `mdlGetMaterialNameUserData` | mdlManager.c |
| 003143c0 | `mdlSetupNamedFrameAnims` | `mdlSetupUvAnims` | mdlManager.c |
| 00314850 | `FUN_00314850` / `func_00314850` | `mdlUvAnimSet` | mdlManager.c |
| 003151d0 | `FUN_003151d0` / `func_003151d0` | `mdlDrawPlanarShadow` | mdlManager.c |
| 00315c20 | `FUN_00315c20` / `func_00315c20` | `mdlDrawSpecialTransparent` | mdlManager.c |
| 003164f0 | `FUN_003164f0` / `func_003164f0` | `mdlApplyScaleChunk` | mdlManager.c |
| 00316c70 | `FUN_00316c70` / `func_00316c70` | `mdlCreateFromArchive` | mdlManager.c |
| 00317730 | `mdl00317730` | `mdlUpdate` | mdlManager.c |
| 00317a20 | `FUN_00317a20` / `func_00317a20` | `mdlDraw` | mdlManager.c |
| 00318620 | `FUN_00318620` / `func_00318620` | `mdlAnimHasEntry` | mdlManager.c |
| 003186e0 | `FUN_003186e0` / `func_003186e0` | `mdlAnimEntryIsPlaceholder` | mdlManager.c |
| 00318a70 | `mdl00318a70` | `mdlTransform` | mdlManager.c |
| 00319050 | `mdl00319050` | `mdlSetSpecialTransparency` | mdlManager.c |
| 00319070 | `mdl00319070` | `mdlClearSpecialTransparency` | mdlManager.c |
| 00319230 | `FUN_00319230` / `func_00319230` | `mdlSetEffectLayer` | mdlManager.c |
| 003197c0 | `FUN_003197c0` / `func_003197c0` | `mdlSetAttachedWpnParentMatrix` | mdlManager.c |
| 00319970 | `FUN_00319970` / `func_00319970` | `mdlStreamParseChunks` | mdlManager.c |
| 0031aad0 | `FUN_0031aad0` / `func_0031aad0` | `mdlStreamPollRequests` | mdlManager.c |
| 0031b220 | `FUN_0031b220` / `func_0031b220` | `mdlStreamAdvance` | mdlManager.c |

### mdl G02 `mdlFile.c`: 15 names

| address | was | now | defined in |
| --- | --- | --- | --- |
| 0031b680 | `FUN_0031b680` / `func_0031b680` | `mdlFileDecodePcModelId` | mdlFile.c |
| 0031b820 | `FUN_0031b820` / `func_0031b820` | `mdlFileAttachPcNpcWeapons` | mdlFile.c |
| 0031c000 | `FUN_0031c000` / `func_0031c000` | `mdlFileResolveNpcModelPath` | mdlFile.c |
| 0031c1d0 | `FUN_0031c1d0` / `func_0031c1d0` | `mdlFileAttachBtlCharWeapons` | mdlFile.c |
| 0031c820 | `FUN_0031c820` / `func_0031c820` | `mdlFileFormatModelPath` | mdlFile.c |
| 0031d7e0 | `FUN_0031d7e0` / `func_0031d7e0` | `mdlEffectListAddData` | mdlFile.c |
| 0031d900 | `FUN_0031d900` / `func_0031d900` | `mdlEffectListAddSharedNode` | mdlFile.c |
| 0031d9c0 | `FUN_0031d9c0` / `func_0031d9c0` | `mdlEffectListUpdatePoses` | mdlFile.c |
| 0031e1e0 | `FUN_0031e1e0` / `func_0031e1e0` | `mdlAttachmentMarkDirty` | mdlFile.c |
| 0031e240 | `FUN_0031e240` / `func_0031e240` | `mdlAttachmentSetColor` | mdlFile.c |
| 0031ebe0 | `FUN_0031ebe0` / `func_0031ebe0` | `mdlCueOwnerPoll` | mdlFile.c |
| 00320080 | `FUN_00320080` / `func_00320080` | `mdlMatAnimBlendNode` | mdlFile.c |
| 00320230 | `FUN_00320230` / `func_00320230` | `mdlMatAnimListCreate` | mdlFile.c |
| 00320880 | `FUN_00320880` / `func_00320880` | `mdlMatAnimReadChunk` | mdlFile.c |
| 00320fb0 | `FUN_00320fb0` / `func_00320fb0` | `mdlMatAnimCollectorCreate` | mdlFile.c |

### mdl G03 `mdlEffect.c` core (effect layers, geometry, tree): 7 names

| address | was | now | defined in |
| --- | --- | --- | --- |
| 00321140 | `FUN_00321140` / `func_00321140` | `mdlEffectQueueCallback` | mdlEffect.c |
| 00321360 | `FUN_00321360` / `func_00321360` | `mdlEffectDrawLayer` | mdlEffect.c |
| 00322880 | `FUN_00322880` / `func_00322880` | `mdlEffectLoadTrackResource` | mdlEffect.c |
| 003230f0 | `FUN_003230f0` / `func_003230f0` | `GeometryBlockCreate` | mdlEffect.c |
| 00323c20 | `FUN_00323c20` / `func_00323c20` | `GeometryCreateMultiPart` | mdlEffect.c |
| 00325e40 | `FUN_00325e40` / `func_00325e40` | `mdlEffectSetChildScales` | mdlEffect.c |
| 00326030 | `FUN_00326030` / `func_00326030` | `mdlEffectApplyPackedColor` | mdlEffect.c |

### mdl G04 `mdlEffect.c` particle emitters: 13 names

| address | was | now | defined in |
| --- | --- | --- | --- |
| 00326510 | `FUN_00326510` / `func_00326510` | `ParticleCreateFromSource` | mdlEffect.c |
| 00326740 | `FUN_00326740` / `func_00326740` | `ParticleFree` | mdlEffect.c |
| 003268c0 | `FUN_003268c0` / `func_003268c0` | `ParticleCreateFromParent` | mdlEffect.c |
| 003269e0 | `FUN_003269e0` / `func_003269e0` | `ParticleCopyModeFromSource` | mdlEffect.c |
| 00327220 | `ParticleReleaseRecords` | `ParticleResetEmitterTicks` | mdlEffect.c |
| 003275d0 | `FUN_003275d0` / `func_003275d0` | `ParticleProjectVertices` | mdlEffect.c |
| 003282e0 | `FUN_003282e0` / `func_003282e0` | `ParticleDrawBillboards` | mdlEffect.c |
| 003293a0 | `mdlEffectSetUnitWeight` | `ParticleProjectVerticesUnitScale` | mdlEffect.c |
| 00329460 | `FUN_00329460` / `func_00329460` | `ParticleSetEmitterRotation` | mdlEffect.c |
| 0032eab0 | `FUN_0032eab0` / `func_0032eab0` | `EffConeAngleApplyScale` | mdlEffect.c |
| 00331650 | `FUN_00331650` / `func_00331650` | `EffSwayParticleUpdate` | mdlEffect.c |
| 00331fd0 | `FUN_00331fd0` / `func_00331fd0` | `EffSwayParticleApplyScale` | mdlEffect.c |
| 00333970 | `FUN_00333970` / `func_00333970` | `mdlEffectAdvanceRibbon` | mdlEffect.c |

### mdl G05 `mdlEffect.c` wind kinds: 26 names

| address | was | now | defined in |
| --- | --- | --- | --- |
| 00342480 | `FUN_00342480` / `func_00342480` | `FunnelWindResetEntries` | mdlEffect.c |
| 00342550 | `FUN_00342550` / `func_00342550` | `FunnelWindInitEntries` | mdlEffect.c |
| 00342890 | `FUN_00342890` / `func_00342890` | `FunnelWindAllocBlock` | mdlEffect.c |
| 00342990 | `FUN_00342990` / `func_00342990` | `FunnelWindAllocFromParent` | mdlEffect.c |
| 00342a40 | `FUN_00342a40` / `func_00342a40` | `FunnelWindFreeBlock` | mdlEffect.c |
| 00343410 | `FUN_00343410` / `func_00343410` | `FunnelWindPackColors` | mdlEffect.c |
| 00343790 | `FUN_00343790` / `func_00343790` | `FallingFunnelWindResetEntries` | mdlEffect.c |
| 00343b60 | `FUN_00343b60` / `func_00343b60` | `FallingFunnelWindAllocBlock` | mdlEffect.c |
| 00343c60 | `FUN_00343c60` / `func_00343c60` | `FallingFunnelWindAllocFromParent` | mdlEffect.c |
| 00343d10 | `FUN_00343d10` / `func_00343d10` | `FallingFunnelWindFreeBlock` | mdlEffect.c |
| 00344720 | `FUN_00344720` / `func_00344720` | `FallingFunnelWindPackColors` | mdlEffect.c |
| 00344aa0 | `FUN_00344aa0` / `func_00344aa0` | `SpiralWindResetEntries` | mdlEffect.c |
| 00344b70 | `FUN_00344b70` / `func_00344b70` | `SpiralWindInitEntries` | mdlEffect.c |
| 00344eb0 | `FUN_00344eb0` / `func_00344eb0` | `SpiralWindAllocBlock` | mdlEffect.c |
| 00344fc0 | `FUN_00344fc0` / `func_00344fc0` | `SpiralWindAllocFromParent` | mdlEffect.c |
| 00345080 | `FUN_00345080` / `func_00345080` | `SpiralWindFreeBlock` | mdlEffect.c |
| 00345970 | `FUN_00345970` / `func_00345970` | `SpiralWindPackColors` | mdlEffect.c |
| 00345db0 | `FUN_00345db0` / `func_00345db0` | `WindCreateKindEntry` | mdlEffect.c |
| 00345ff0 | `FUN_00345ff0` / `func_00345ff0` | `WindInstanceAdvance` | mdlEffect.c |
| 00346050 | `FUN_00346050` / `func_00346050` | `WindInstanceUpdateIfActive` | mdlEffect.c |
| 003460a0 | `FUN_003460a0` / `func_003460a0` | `WindInstanceAdvanceAndUpdate` | mdlEffect.c |
| 00346130 | `FUN_00346130` / `func_00346130` | `WindSetFirstQuad` | mdlEffect.c |
| 00346140 | `FUN_00346140` / `func_00346140` | `WindSetSecondQuad` | mdlEffect.c |
| 00346150 | `FUN_00346150` / `func_00346150` | `WindSetPackedColor` | mdlEffect.c |
| 00346160 | `FUN_00346160` / `func_00346160` | `WindSetUniformScale` | mdlEffect.c |
| 00346180 | `FUN_00346180` / `func_00346180` | `WindSetVec3` | mdlEffect.c |

### mdl G06 `mdlEffect.c` sprite / blur filter kinds: 42 names

| address | was | now | defined in |
| --- | --- | --- | --- |
| 003461a0 | `FUN_003461a0` / `func_003461a0` | `mdlEffectCreateInstance` | mdlEffect.c |
| 00347130 | `FUN_00347130` / `func_00347130` | `EffSpriteSetFirstQuad` | mdlEffect.c |
| 00347140 | `FUN_00347140` / `func_00347140` | `EffSpriteSetSecondQuad` | mdlEffect.c |
| 00347150 | `FUN_00347150` / `func_00347150` | `mdlEffectInstanceSetPackedColor` | mdlEffect.c |
| 00347160 | `FUN_00347160` / `func_00347160` | `mdlEffectInstanceSetScale` | mdlEffect.c |
| 00347170 | `FUN_00347170` / `func_00347170` | `mdlEffectCreateGridForRecord` | mdlEffect.c |
| 00347ce0 | `FUN_00347ce0` / `func_00347ce0` | `mdlEffectStoreQuad` | mdlEffect.c |
| 00347f80 | `FUN_00347f80` / `func_00347f80` | `mdlEffectResetSequenceFrame` | mdlEffect.c |
| 00347fc0 | `FUN_00347fc0` / `func_00347fc0` | `mdlEffectCreateShakeRecord` | mdlEffect.c |
| 00348090 | `FUN_00348090` / `func_00348090` | `mdlEffectCloneShakeRecord` | mdlEffect.c |
| 00349090 | `FUN_00349090` / `func_00349090` | `effBlurFilterTickSlotsA` | mdlEffect.c |
| 00349450 | `FUN_00349450` / `func_00349450` | `effBlurFilterTickSlotsB` | mdlEffect.c |
| 00349d30 | `FUN_00349d30` / `func_00349d30` | `effBlurFilterDrawRefPass` | mdlEffect.c |
| 00349ed0 | `FUN_00349ed0` / `func_00349ed0` | `effBlurFilterAllocSlots` | mdlEffect.c |
| 00349fa0 | `FUN_00349fa0` / `func_00349fa0` | `effBlurFilterFreeSlots` | mdlEffect.c |
| 00349fd0 | `FUN_00349fd0` / `func_00349fd0` | `effBlurFilterStepSlotsA` | mdlEffect.c |
| 0034a1d0 | `FUN_0034a1d0` / `func_0034a1d0` | `effBlurFilterSubmitZeroTimerSlots` | mdlEffect.c |
| 0034a280 | `FUN_0034a280` / `func_0034a280` | `effBlurFilterAllocSlotsSmall` | mdlEffect.c |
| 0034a340 | `FUN_0034a340` / `func_0034a340` | `effBlurFilterFreeSlotsSmall` | mdlEffect.c |
| 0034a800 | `FUN_0034a800` / `func_0034a800` | `effBlurFilterDrawOverlay` | mdlEffect.c |
| 0034a8c0 | `FUN_0034a8c0` / `func_0034a8c0` | `effBlurFilterAllocSpawnSlots` | mdlEffect.c |
| 0034a990 | `FUN_0034a990` / `func_0034a990` | `effBlurFilterFreeSpawnSlots` | mdlEffect.c |
| 0034a9c0 | `FUN_0034a9c0` / `func_0034a9c0` | `effBlurFilterStepSlotsB` | mdlEffect.c |
| 0034abc0 | `FUN_0034abc0` / `func_0034abc0` | `effBlurFilterSubmitZeroTimerSlotsChecked` | mdlEffect.c |
| 0034ada0 | `FUN_0034ada0` / `func_0034ada0` | `effBlurFilterDrawAux` | mdlEffect.c |
| 0034b010 | `FUN_0034b010` / `func_0034b010` | `effBlurFilterDrawPassB` | mdlEffect.c |
| 0034b320 | `FUN_0034b320` / `func_0034b320` | `effBlurFilterCopiedDestroy` | mdlEffect.c |
| 0034b3a0 | `FUN_0034b3a0` / `func_0034b3a0` | `effBlurFilterCopiedDuplicate` | mdlEffect.c |
| 0034b520 | `FUN_0034b520` / `func_0034b520` | `effBlurFilterCopiedAdvance` | mdlEffect.c |
| 0034b5c0 | `FUN_0034b5c0` / `func_0034b5c0` | `effBlurFilterCopiedSync` | mdlEffect.c |
| 0034b600 | `FUN_0034b600` / `func_0034b600` | `effBlurFilterCopiedAdvanceAndSync` | mdlEffect.c |
| 0034b680 | `FUN_0034b680` / `func_0034b680` | `effBlurFilterCopiedStoreVector` | mdlEffect.c |
| 0034b830 | `FUN_0034b830` / `func_0034b830` | `effBlurFilterDirectDestroy` | mdlEffect.c |
| 0034b8b0 | `FUN_0034b8b0` / `func_0034b8b0` | `effBlurFilterDirectDuplicate` | mdlEffect.c |
| 0034ba20 | `FUN_0034ba20` / `func_0034ba20` | `effBlurFilterDirectResetCounter` | mdlEffect.c |
| 0034ba30 | `FUN_0034ba30` / `func_0034ba30` | `effBlurFilterDirectAdvance` | mdlEffect.c |
| 0034ba90 | `FUN_0034ba90` / `func_0034ba90` | `effBlurFilterDirectDispatch` | mdlEffect.c |
| 0034bad0 | `FUN_0034bad0` / `func_0034bad0` | `effBlurFilterDirectSync` | mdlEffect.c |
| 0034bb10 | `FUN_0034bb10` / `func_0034bb10` | `effBlurFilterDirectAdvanceAndSync` | mdlEffect.c |
| 0034bb90 | `FUN_0034bb90` / `func_0034bb90` | `effBlurFilterDirectStoreVector` | mdlEffect.c |
| 0034bba0 | `FUN_0034bba0` / `func_0034bba0` | `effBlurFilterDirectSetColor` | mdlEffect.c |
| 0034bbb0 | `FUN_0034bbb0` / `func_0034bbb0` | `effBlurFilterDirectSetScale` | mdlEffect.c |

### mdl G07 `mdlEffect.c` model / object / distort particle kinds: 26 names

| address | was | now | defined in |
| --- | --- | --- | --- |
| 0034bdf0 | `FUN_0034bdf0` / `func_0034bdf0` | `mdlEffectCreateUniqueModel` | mdlEffect.c |
| 0034bfc0 | `FUN_0034bfc0` / `func_0034bfc0` | `EffModelCreate` | mdlEffect.c |
| 0034c1b0 | `FUN_0034c1b0` / `func_0034c1b0` | `EffModelClone` | mdlEffect.c |
| 0034c250 | `FUN_0034c250` / `func_0034c250` | `EffModelRebindModel` | mdlEffect.c |
| 0034c630 | `FUN_0034c630` / `func_0034c630` | `EffModelCopyQuad` | mdlEffect.c |
| 0034c640 | `FUN_0034c640` / `func_0034c640` | `EffModelCopyQuadSecond` | mdlEffect.c |
| 0034c660 | `FUN_0034c660` / `func_0034c660` | `EffModelSetScale` | mdlEffect.c |
| 0034c9b0 | `FUN_0034c9b0` / `func_0034c9b0` | `EffHelperRebindModel` | mdlEffect.c |
| 0034d3a0 | `FUN_0034d3a0` / `func_0034d3a0` | `mdlEffectMultiplyPaletteColorVU` | mdlEffect.c |
| 0034d510 | `FUN_0034d510` / `func_0034d510` | `ObjectParticleCreateFromSource` | mdlEffect.c |
| 0034d6f0 | `FUN_0034d6f0` / `func_0034d6f0` | `ObjectParticleCreateFromParent` | mdlEffect.c |
| 0034d810 | `FUN_0034d810` / `func_0034d810` | `ObjectParticleShareClump` | mdlEffect.c |
| 0034db00 | `ObjectParticleReleaseSource` | `ObjectParticleResetEmitterTicks` | mdlEffect.c |
| 0034db30 | `FUN_0034db30` / `func_0034db30` | `ObjectParticleUpdateRecords` | mdlEffect.c |
| 0034e390 | `FUN_0034e390` / `func_0034e390` | `ObjectParticleAppendNode` | mdlEffect.c |
| 0034e3d0 | `FUN_0034e3d0` / `func_0034e3d0` | `ObjectParticleUpdateAndAppendNode` | mdlEffect.c |
| 0034e450 | `FUN_0034e450` / `func_0034e450` | `ObjectParticleStoreRotation` | mdlEffect.c |
| 0034e480 | `FUN_0034e480` / `func_0034e480` | `ObjectParticleSetPackedColor` | mdlEffect.c |
| 0034e4c0 | `FUN_0034e4c0` / `func_0034e4c0` | `DistortParticleCreateFromSource` | mdlEffect.c |
| 0034e690 | `FUN_0034e690` / `func_0034e690` | `DistortParticleCreateFromParent` | mdlEffect.c |
| 0034e800 | `FUN_0034e800` / `func_0034e800` | `DistortParticleShareTexture` | mdlEffect.c |
| 0034e910 | `DistortParticleReleaseSource` | `DistortParticleResetEmitterTicks` | mdlEffect.c |
| 0034fba0 | `FUN_0034fba0` / `func_0034fba0` | `DistortParticleAppendNode` | mdlEffect.c |
| 0034fbe0 | `FUN_0034fbe0` / `func_0034fbe0` | `DistortParticleUpdateAndAppendNode` | mdlEffect.c |
| 0034fc60 | `FUN_0034fc60` / `func_0034fc60` | `DistortParticleStoreRotation` | mdlEffect.c |
| 0034fc90 | `FUN_0034fc90` / `func_0034fc90` | `DistortParticleSetPackedColor` | mdlEffect.c |

### mdl G08 `mdlEffect.c` API / EPL kinds (+ the ThunderSetFirstQuad swap): 44 names

| address | was | now | defined in |
| --- | --- | --- | --- |
| 00337dd0 | `FUN_00337dd0` / `func_00337dd0` | `ThunderSetFirstQuad` | mdlEffect.c |
| 00350070 | `mdlEffectGetWord84` | `mdlEffectGetFrameCount` | mdlEffect.c |
| 003500e0 | `FUN_003500e0` / `func_003500e0` | `mdlEffectSeqStop` | mdlEffect.c |
| 00350190 | `FUN_00350190` / `func_00350190` | `mdlEffectCmdShakeStart` | mdlEffect.c |
| 00350200 | `FUN_00350200` / `func_00350200` | `mdlEffectCmdShakeStop` | mdlEffect.c |
| 00350230 | `FUN_00350230` / `func_00350230` | `mdlEffectCreateScreenSprite` | mdlEffect.c |
| 00351510 | `FUN_00351510` / `func_00351510` | `mdlEffectDrawCameraFade` | mdlEffect.c |
| 00352c10 | `ThunderSetFirstQuad` | `LineNovaInstanceStorePosition` | mdlEffect.c |
| 00352c20 | `FUN_00352c20` / `func_00352c20` | `LineNovaInstanceSetPackedColor` | mdlEffect.c |
| 00352e10 | `FUN_00352e10` / `func_00352e10` | `btlEplNewIdHandle` | mdlEffect.c |
| 00352eb0 | `FUN_00352eb0` / `func_00352eb0` | `btlEplNewIdHandleFromUnit` | mdlEffect.c |
| 00352f20 | `FUN_00352f20` / `func_00352f20` | `btlEplFreeIdHandle` | mdlEffect.c |
| 00352f70 | `FUN_00352f70` / `func_00352f70` | `btlEplStepUnitFadeInOut` | mdlEffect.c |
| 00353960 | `FUN_00353960` / `func_00353960` | `btlEplAllocColorPair` | mdlEffect.c |
| 00353990 | `FUN_00353990` / `func_00353990` | `btlEplFreeColorPair` | mdlEffect.c |
| 00354290 | `FUN_00354290` / `func_00354290` | `btlEplUnitRgbaDestroyNoop` | mdlEffect.c |
| 003542a0 | `FUN_003542a0` / `func_003542a0` | `btlEplStepUnitRgbaFade` | mdlEffect.c |
| 00354b20 | `FUN_00354b20` / `func_00354b20` | `btlEplAllocColorValueTarget` | mdlEffect.c |
| 00354b50 | `FUN_00354b50` / `func_00354b50` | `btlEplFreeColorValueTarget` | mdlEffect.c |
| 00355670 | `FUN_00355670` / `func_00355670` | `btlEplAllocColor` | mdlEffect.c |
| 003556a0 | `FUN_003556a0` / `func_003556a0` | `btlEplFreeColor` | mdlEffect.c |
| 00355dd0 | `FUN_00355dd0` / `func_00355dd0` | `btlEplNewWideIdHandle` | mdlEffect.c |
| 00355e70 | `FUN_00355e70` / `func_00355e70` | `btlEplNewWideIdHandleFromUnit` | mdlEffect.c |
| 00355ee0 | `FUN_00355ee0` / `func_00355ee0` | `btlEplFreeWideIdHandle` | mdlEffect.c |
| 00356b00 | `FUN_00356b00` / `func_00356b00` | `btlEplNewZeroedIdHandle` | mdlEffect.c |
| 00356ba0 | `FUN_00356ba0` / `func_00356ba0` | `btlEplNewZeroedIdHandleFromUnit` | mdlEffect.c |
| 00356c20 | `FUN_00356c20` / `func_00356c20` | `btlEplFreeZeroedIdHandle` | mdlEffect.c |
| 00356c70 | `FUN_00356c70` / `func_00356c70` | `btlEplStepUnitPlacement` | mdlEffect.c |
| 00356fd0 | `FUN_00356fd0` / `func_00356fd0` | `btlEplNewCameraModel` | mdlEffect.c |
| 003570b0 | `FUN_003570b0` / `func_003570b0` | `btlEplNewCameraModelFromUnit` | mdlEffect.c |
| 00357170 | `FUN_00357170` / `func_00357170` | `btlEplFreeCameraModel` | mdlEffect.c |
| 003571c0 | `FUN_003571c0` / `func_003571c0` | `btlEplStepCameraModel` | mdlEffect.c |
| 00357450 | `FUN_00357450` / `func_00357450` | `btlEplResetCameraFov` | mdlEffect.c |
| 00357470 | `FUN_00357470` / `func_00357470` | `btlEplStepCameraFov` | mdlEffect.c |
| 00357710 | `FUN_00357710` / `func_00357710` | `mdlEffectStopRumble` | mdlEffect.c |
| 00357830 | `FUN_00357830` / `func_00357830` | `EffBattleCreate` | mdlEffect.c |
| 00357930 | `FUN_00357930` / `func_00357930` | `EffBattleDestroy` | mdlEffect.c |
| 00357c10 | `FUN_00357c10` / `func_00357c10` | `mdlEffectInstanceAdvance` | mdlEffect.c |
| 00357c80 | `FUN_00357c80` / `func_00357c80` | `mdlEffectInstanceUpdate` | mdlEffect.c |
| 00357ce0 | `FUN_00357ce0` / `func_00357ce0` | `mdlEffectInstanceAdvanceAndUpdate` | mdlEffect.c |
| 00357d90 | `FUN_00357d90` / `func_00357d90` | `EffBattleStorePosition` | mdlEffect.c |
| 00357da0 | `FUN_00357da0` / `func_00357da0` | `EffBattleStoreRotation` | mdlEffect.c |
| 00357db0 | `FUN_00357db0` / `func_00357db0` | `EffBattleSetPackedColor` | mdlEffect.c |
| 00357dc0 | `FUN_00357dc0` / `func_00357dc0` | `EffBattleSetScale` | mdlEffect.c |

### eff G02 `h_perefect2.c`: 5 names

| address | was | now | defined in |
| --- | --- | --- | --- |
| 00119380 | `FUN_00119380` / `func_00119380` | `h_perefect2IsPerEfect2Ready` | h_perefect2.c |
| 001193a0 | `FUN_001193a0` / `func_001193a0` | `h_perefect2StartPerEfect2` | h_perefect2.c |
| 00119a20 | `FUN_00119a20` / `func_00119a20` | `h_perefect2ClearCampResources` | h_perefect2.c |
| 00119a60 | `FUN_00119a60` / `func_00119a60` | `h_perefect2GetCampResource` | h_perefect2.c |
| 00119a80 | `FUN_00119a80` / `func_00119a80` | `h_perefect2SetCampResource` | h_perefect2.c |

### eff G03 `uttmx.c`: 6 names

| address | was | now | defined in |
| --- | --- | --- | --- |
| 0010e880 | `FUN_0010e880` / `func_0010e880` | `uttmxCreateRasterFromTmx` | uttmx.c |
| 0010ec50 | `FUN_0010ec50` / `func_0010ec50` | `uttmxDrawCutInFrame` | uttmx.c |
| 001104b0 | `FUN_001104b0` / `func_001104b0` | `uttmxIsCutInLoaded` | uttmx.c |
| 001104d0 | `FUN_001104d0` / `func_001104d0` | `uttmxStartCutIn` | uttmx.c |
| 00110510 | `FUN_00110510` / `func_00110510` | `uttmxAdvanceCutInFrame` | uttmx.c |
| 00110620 | `FUN_00110620` / `func_00110620` | `uttmxSetCutInColorOffset` | uttmx.c |

### eff G04 `eff_after.c` + `eff_afpack.c`: 14 names

| address | was | now | defined in |
| --- | --- | --- | --- |
| 001e7f90 | `FUN_001e7f90` / `func_001e7f90` | `effAfterSectionFraction` | eff_after.c |
| 001e8360 | `FUN_001e8360` / `func_001e8360` | `effAfterSideAxis` | eff_after.c |
| 001e8e80 | `FUN_001e8e80` / `func_001e8e80` | `effAfterCreateRibbon` | eff_after.c |
| 001e9920 | `FUN_001e9920` / `func_001e9920` | `effAfterInitTrail` | eff_after.c |
| 001e9a90 | `FUN_001e9a90` / `func_001e9a90` | `effAfterDestroyTrail` | eff_after.c |
| 001e9af0 | `FUN_001e9af0` / `func_001e9af0` | `effAfterRebuildTrailMesh` | eff_after.c |
| 001eb920 | `FUN_001eb920` / `func_001eb920` | `effAfterQueuePush` | eff_after.c |
| 001ebd80 | `FUN_001ebd80` / `func_001ebd80` | `effAfterQueueSectionOffsets` | eff_after.c |
| 001ecd90 | `FUN_001ecd90` / `func_001ecd90` | `effAfterSideSegmentLength` | eff_after.c |
| 001ecec0 | `FUN_001ecec0` / `func_001ecec0` | `effAfterSectionTurnFactor` | eff_after.c |
| 001ee2e0 | `FUN_001ee2e0` / `func_001ee2e0` | `AfPackBindResource` | eff_afpack.c |
| 001eeb90 | `FUN_001eeb90` / `func_001eeb90` | `AfPackCreateInstance` | eff_afpack.c |
| 001eee40 | `FUN_001eee40` / `func_001eee40` | `AfPackStartSections` | eff_afpack.c |
| 001ef340 | `FUN_001ef340` / `func_001ef340` | `AfPackReleaseByOwner` | eff_afpack.c |

### eff G05 `mdlEffect.c` track / thunder / ring kinds: 26 names

| address | was | now | defined in |
| --- | --- | --- | --- |
| 00332370 | `FUN_00332370` / `func_00332370` | `TrackCreateFromScript` | mdlEffect.c |
| 003325d0 | `FUN_003325d0` / `func_003325d0` | `TrackCreateFromScriptWithResource` | mdlEffect.c |
| 00332780 | `FUN_00332780` / `func_00332780` | `TrackCopyFromRecord` | mdlEffect.c |
| 00332880 | `FUN_00332880` / `func_00332880` | `TrackCopyFromRecordWithResource` | mdlEffect.c |
| 00333050 | `FUN_00333050` / `func_00333050` | `TrackSetSecondQuad` | mdlEffect.c |
| 00334390 | `FUN_00334390` / `func_00334390` | `ThunderBoltCreate` | mdlEffect.c |
| 003353f0 | `ThunderBoltInitFade` | `ThunderOrbitBoltInit` | mdlEffect.c |
| 00335540 | `FUN_00335540` / `func_00335540` | `ThunderOrbitBoltCreate` | mdlEffect.c |
| 00336920 | `FUN_00336920` / `func_00336920` | `ThunderPairedCreate` | mdlEffect.c |
| 00337a60 | `FUN_00337a60` / `func_00337a60` | `ThunderInstanceCreate` | mdlEffect.c |
| 00337b70 | `FUN_00337b70` / `func_00337b70` | `ThunderCreateFromScript` | mdlEffect.c |
| 00337c10 | `ThunderTextureForRecord` | `ThunderCreateInstanceForRecord` | mdlEffect.c |
| 00337d40 | `FUN_00337d40` / `func_00337d40` | `ThunderInstanceAdvanceAndUpdate` | mdlEffect.c |
| 00337e10 | `FUN_00337e10` / `func_00337e10` | `RingCircleResetTint` | mdlEffect.c |
| 00337e90 | `FUN_00337e90` / `func_00337e90` | `RingCircleCreateBlock` | mdlEffect.c |
| 00337f80 | `FUN_00337f80` / `func_00337f80` | `RingCircleFreeBlock` | mdlEffect.c |
| 00338360 | `FUN_00338360` / `func_00338360` | `RingCircleUpdateColor` | mdlEffect.c |
| 003385d0 | `FUN_003385d0` / `func_003385d0` | `RingLineCreateBlock` | mdlEffect.c |
| 00338ce0 | `FUN_00338ce0` / `func_00338ce0` | `RingScaledCircleResetTint` | mdlEffect.c |
| 00338d60 | `FUN_00338d60` / `func_00338d60` | `RingScaledCircleCreateBlock` | mdlEffect.c |
| 00338e50 | `FUN_00338e50` / `func_00338e50` | `RingScaledCircleFreeBlock` | mdlEffect.c |
| 00339200 | `FUN_00339200` / `func_00339200` | `RingScaledCircleUpdateColor` | mdlEffect.c |
| 003393d0 | `FUN_003393d0` / `func_003393d0` | `RingCreateInstance` | mdlEffect.c |
| 003394f0 | `FUN_003394f0` / `func_003394f0` | `RingCreateFromScript` | mdlEffect.c |
| 00339760 | `FUN_00339760` / `func_00339760` | `RingSetFirstQuad` | mdlEffect.c |
| 00339770 | `FUN_00339770` / `func_00339770` | `RingSetSecondQuad` | mdlEffect.c |

### eff G06 `mdlEffect.c` flash quad / LineNova kinds: 68 names

| address | was | now | defined in |
| --- | --- | --- | --- |
| 003397d0 | `FUN_003397d0` / `func_003397d0` | `FlashRotatingResetGeometry` | mdlEffect.c |
| 003398c0 | `FUN_003398c0` / `func_003398c0` | `FlashRotatingCreateBlock` | mdlEffect.c |
| 00339950 | `FUN_00339950` / `func_00339950` | `FlashRotatingFreeBlock` | mdlEffect.c |
| 0033a220 | `FUN_0033a220` / `func_0033a220` | `FlashRotatingQueueDraw` | mdlEffect.c |
| 0033a3e0 | `FlashRotatingUpdateGeometry` | `FlashRadialResetGeometry` | mdlEffect.c |
| 0033a4d0 | `FUN_0033a4d0` / `func_0033a4d0` | `FlashRadialCreateBlock` | mdlEffect.c |
| 0033a560 | `FUN_0033a560` / `func_0033a560` | `FlashRadialFreeBlock` | mdlEffect.c |
| 0033a5b0 | `FUN_0033a5b0` / `func_0033a5b0` | `FlashRadialEmitQuads` | mdlEffect.c |
| 0033af10 | `FUN_0033af10` / `func_0033af10` | `FlashRadialQueueDraw` | mdlEffect.c |
| 0033b0d0 | `FUN_0033b0d0` / `func_0033b0d0` | `FlashEvolvingRadialResetGeometry` | mdlEffect.c |
| 0033b1c0 | `FUN_0033b1c0` / `func_0033b1c0` | `FlashEvolvingRadialCreateBlock` | mdlEffect.c |
| 0033b250 | `FUN_0033b250` / `func_0033b250` | `FlashEvolvingRadialFreeBlock` | mdlEffect.c |
| 0033b2a0 | `FUN_0033b2a0` / `func_0033b2a0` | `FlashEvolvingRadialEmitQuads` | mdlEffect.c |
| 0033bbe0 | `FUN_0033bbe0` / `func_0033bbe0` | `FlashEvolvingRadialQueueDraw` | mdlEffect.c |
| 0033bda0 | `FUN_0033bda0` / `func_0033bda0` | `FlashDirectionalResetGeometry` | mdlEffect.c |
| 0033be90 | `FUN_0033be90` / `func_0033be90` | `FlashDirectionalInitQuadUvs` | mdlEffect.c |
| 0033bfa0 | `FUN_0033bfa0` / `func_0033bfa0` | `FlashDirectionalCreateBlock` | mdlEffect.c |
| 0033c0a0 | `FUN_0033c0a0` / `func_0033c0a0` | `FlashDirectionalCloneBlock` | mdlEffect.c |
| 0033c150 | `FUN_0033c150` / `func_0033c150` | `FlashDirectionalFreeBlock` | mdlEffect.c |
| 0033c1a0 | `FlashEvolvingRadialEmitDirectionalQuads` | `FlashDirectionalEmitQuads` | mdlEffect.c |
| 0033c960 | `FUN_0033c960` / `func_0033c960` | `FlashDirectionalQueueDraw` | mdlEffect.c |
| 0033cb20 | `FUN_0033cb20` / `func_0033cb20` | `FlashTexturedResetGeometry` | mdlEffect.c |
| 0033cc10 | `FUN_0033cc10` / `func_0033cc10` | `FlashTexturedInitQuadUvs` | mdlEffect.c |
| 0033cd20 | `FUN_0033cd20` / `func_0033cd20` | `FlashTexturedCreateBlock` | mdlEffect.c |
| 0033ce10 | `FUN_0033ce10` / `func_0033ce10` | `FlashTexturedCloneBlock` | mdlEffect.c |
| 0033ceb0 | `FUN_0033ceb0` / `func_0033ceb0` | `FlashTexturedFreeBlock` | mdlEffect.c |
| 0033d6d0 | `FUN_0033d6d0` / `func_0033d6d0` | `FlashTexturedQueueDraw` | mdlEffect.c |
| 0033d890 | `FUN_0033d890` / `func_0033d890` | `FlashCenteredStripResetGeometry` | mdlEffect.c |
| 0033d980 | `FUN_0033d980` / `func_0033d980` | `FlashCenteredStripInitQuadUvs` | mdlEffect.c |
| 0033da90 | `FUN_0033da90` / `func_0033da90` | `FlashCenteredStripCreateBlock` | mdlEffect.c |
| 0033db80 | `FUN_0033db80` / `func_0033db80` | `FlashCenteredStripCloneBlock` | mdlEffect.c |
| 0033dc20 | `FUN_0033dc20` / `func_0033dc20` | `FlashCenteredStripFreeBlock` | mdlEffect.c |
| 0033e540 | `FUN_0033e540` / `func_0033e540` | `FlashCenteredStripQueueDraw` | mdlEffect.c |
| 0033e700 | `FUN_0033e700` / `func_0033e700` | `FlashBoxResetGeometry` | mdlEffect.c |
| 0033e7f0 | `FUN_0033e7f0` / `func_0033e7f0` | `FlashBoxCreateBlock` | mdlEffect.c |
| 0033e890 | `FUN_0033e890` / `func_0033e890` | `FlashBoxFreeBlock` | mdlEffect.c |
| 0033f2e0 | `FUN_0033f2e0` / `func_0033f2e0` | `FlashBoxQueueDraw` | mdlEffect.c |
| 0033f4a0 | `FlashAgedBoxUpdateGeometry` | `FlashAgedBoxResetGeometry` | mdlEffect.c |
| 0033f590 | `FUN_0033f590` / `func_0033f590` | `FlashAgedBoxInitQuadUvs` | mdlEffect.c |
| 0033f6a0 | `FUN_0033f6a0` / `func_0033f6a0` | `FlashAgedBoxCreateBlock` | mdlEffect.c |
| 0033f780 | `FUN_0033f780` / `func_0033f780` | `FlashAgedBoxCloneBlock` | mdlEffect.c |
| 0033f810 | `FUN_0033f810` / `func_0033f810` | `FlashAgedBoxFreeBlock` | mdlEffect.c |
| 00340100 | `FUN_00340100` / `func_00340100` | `FlashAgedBoxQueueDraw` | mdlEffect.c |
| 003402c0 | `FUN_003402c0` / `func_003402c0` | `FlashTexturedStripResetGeometry` | mdlEffect.c |
| 003403b0 | `FUN_003403b0` / `func_003403b0` | `FlashTexturedStripInitQuadUvs` | mdlEffect.c |
| 00340600 | `FUN_00340600` / `func_00340600` | `FlashTexturedStripCreateBlock` | mdlEffect.c |
| 003406f0 | `FUN_003406f0` / `func_003406f0` | `FlashTexturedStripCloneBlock` | mdlEffect.c |
| 00340790 | `FUN_00340790` / `func_00340790` | `FlashTexturedStripFreeBlock` | mdlEffect.c |
| 003407e0 | `FUN_003407e0` / `func_003407e0` | `FlashTexturedStripEmitQuads` | mdlEffect.c |
| 00341ba0 | `FUN_00341ba0` / `func_00341ba0` | `FlashTexturedStripQueueDraw` | mdlEffect.c |
| 00341f10 | `FUN_00341f10` / `func_00341f10` | `FlashQuadAllocInstance` | mdlEffect.c |
| 00341fd0 | `FUN_00341fd0` / `func_00341fd0` | `FlashQuadCreateFromScript` | mdlEffect.c |
| 00342280 | `FUN_00342280` / `func_00342280` | `FlashQuadStop` | mdlEffect.c |
| 003422d0 | `FUN_003422d0` / `func_003422d0` | `FlashQuadAdvance` | mdlEffect.c |
| 00342330 | `FUN_00342330` / `func_00342330` | `FlashQuadUpdateIfActive` | mdlEffect.c |
| 00342380 | `FUN_00342380` / `func_00342380` | `FlashQuadAdvanceAndUpdate` | mdlEffect.c |
| 00342410 | `FUN_00342410` / `func_00342410` | `FlashQuadSetFirstQuad` | mdlEffect.c |
| 00342420 | `FUN_00342420` / `func_00342420` | `FlashQuadSetSecondQuad` | mdlEffect.c |
| 00342430 | `FUN_00342430` / `func_00342430` | `FlashQuadSetPackedColor` | mdlEffect.c |
| 00342440 | `FUN_00342440` / `func_00342440` | `FlashQuadSetUniformScale` | mdlEffect.c |
| 00342460 | `FUN_00342460` / `func_00342460` | `FlashQuadSetScaleVec3` | mdlEffect.c |
| 00351ca0 | `FUN_00351ca0` / `func_00351ca0` | `FlashRandomResetTint` | mdlEffect.c |
| 00351d20 | `FUN_00351d20` / `func_00351d20` | `FlashRandomCreateBlock` | mdlEffect.c |
| 00351e20 | `FUN_00351e20` / `func_00351e20` | `FlashRandomFreeBlock` | mdlEffect.c |
| 003520a0 | `FUN_003520a0` / `func_003520a0` | `FlashRandomQueueDraw` | mdlEffect.c |
| 00352800 | `FUN_00352800` / `func_00352800` | `LineNovaCreateFromScript` | mdlEffect.c |
| 00352910 | `FUN_00352910` / `func_00352910` | `LineNovaInstanceDestroy` | mdlEffect.c |
| 00352980 | `FUN_00352980` / `func_00352980` | `LineNovaCreateInstanceForRecord` | mdlEffect.c |

### eff G07 `effMisc.c`: 1 names

| address | was | now | defined in |
| --- | --- | --- | --- |
| 00358460 | `FUN_00358460` / `func_00358460` | `effMiscDrawScreenColor` | effMisc.c |

### eff G08 data: 3 names

| address | was | now | defined in |
| --- | --- | --- | --- |
| 005d7ae0 | `D_005D7AE0` | `gCampSystemMessageBmd` | h_perefect2.c |
| 007ce2d0 | `D_007CE2D0` | `gAfPackRenderTask` | eff_afpack.c |
| 007ce2d4 | `D_007CE2D4` | `gAfPackTexture` | eff_afpack.c |

### Parameter / local renames

147 renames of the list were applied inside the function extents; 20 were not (table):

| address | function | rename (list) | why not |
| --- | --- | --- | --- |
| 001e8e80 | `effAfterCreateRibbon` | `work` -> `queue` | new name already in function |
| 001e9af0 | `effAfterRebuildTrailMesh` | `work` -> `queue` | new name already in function |
| 001eb920 | `effAfterQueuePush` | `data` -> `queue` | new name already in function |
| 001eeb90 | `AfPackCreateInstance` | `input` -> `pack` | new name already in function |
| 00337e90 | `RingCircleCreateBlock` | `object` -> `params` | new name already in function |
| 00338d60 | `RingScaledCircleCreateBlock` | `object` -> `params` | new name already in function |
| 003142b0 | `mdlGetMaterialNameUserData` | `param_1` -> `frame` | old name not found (definition already uses the final name) |
| 0031b680 | `mdlFileDecodePcModelId` | `param_1` -> `kind` | old name not found (definition already uses the final name) |
| 00325c10 | `mdlEffectSetChildPositions` | `effect` -> `root` | new name already in function |
| 00325e40 | `mdlEffectSetChildScales` | `object` -> `root` | new name already in function |
| 00331650 | `EffSwayParticleUpdate` | `emitterBytes` -> `emitter` | new name already in function |
| 00345db0 | `WindCreateKindEntry` | `params` -> `source` | new name already in function |
| 00349ed0 | `effBlurFilterAllocSlots` | `object` -> `params` | new name already in function |
| 0034a280 | `effBlurFilterAllocSlotsSmall` | `params` -> `chain` | new name already in function |
| 0034a8c0 | `effBlurFilterAllocSpawnSlots` | `object` -> `params` | new name already in function |
| 0034bfc0 | `EffModelCreate` | `source` -> `descriptor` | old name not found (definition already uses the final name) |
| 0034d510 | `ObjectParticleCreateFromSource` | `descriptor` -> `source` | new name already in function |
| 0034e4c0 | `DistortParticleCreateFromSource` | `descriptor` -> `source` | new name already in function |
| 00350070 | `mdlEffectGetFrameCount` | `value` -> `effect` | old name not found (definition already uses the final name) |
| 00357830 | `EffBattleCreate` | `object` -> `source` | new name already in function |

## Differences from the lists, skips and overclaims

### The merge with (w6-sys)

13 files conflicted, all by the two batches' renames of neighbouring lines; resolved by keeping both sets of names: `mt_evtMenu.c` / `y_misc.c` / `mdlEffect.c` (w6-sys's `gPads[..].btn.pressed` + this batch's `mdlAnimHasEntry`, `mdlDraw`, `FlashTexturedStripInitQuadUvs`,
`flash.motion.texturedStrip.topU`, `bottomU`), `kwln.c` (`H_SndCom_UpdateBankSlots` + `h_perefect2ClearCampResources`), `h_perefect2.c` (`H_Cdvd_CacheAddArchiveEntries` + `gCampSystemMessageBmd`, no transition externs),
`br_root.c` (this batch's include of `h_snd.h` instead of local externs: w6-sys's `H_Snd_PlayFile` declaration is the header's), `name_sources.txt` / `name_reviewed.txt` (both appended blocks; the two reasons both batches respelled merged by hand),
`symbols_recovered.txt` (neither batch's removed placeholder lines), `argcast_allowlist.txt`, `proto_conflicts_baseline.txt` (the two `H_Snd_*` lines stay out: `br_root.c` no longer re-declares them), `readability_baseline.json` / `docs/readability.md` (regenerated).
No old spelling of a renamed address is left in the merged tree (<worktree>).

### Functions

- **Five mdl G03 names are NOT applied: `mdlEffectBuildFromResource` (0x324bd0), `mdlEffectDestroyWithNodes` (0x3257e0), `mdlEffectCloneWithNodes` (0x325920), `mdlEffectSetChildPositions` (0x325c10), `mdlEffectSetChildRotations` (0x325d60).**
  `btlFormation.c` keeps the effect root as a `u32` item handle and declared the five functions itself under their `func_` spelling with `u32` parameters, while `mdlEffect.h` / `mdlEffect.c` declared them as `FUN_`
  with pointers: the unit compiled only because the two spellings hid the conflict. They are `name_twins_allowlist.txt` groups ("a unit declares one spelling with other types than the header's other spelling, so folding
  the group breaks compile") and `proto_conflicts_baseline.txt` lines (1 each). The rename folds the group; the unit then needs `(u32)` / `(void*)` casts on 8 call arguments, which the plausibility `--argcast` gate flags (7 new MATCH
  claims) and `config/argcast_allowlist.txt` "may only shrink"; `retail_view_allowlist.txt` is closed the same way. So the names stay `FUN_00324bd0` / ... in `mdlEffect.c`, `mdlEffect.h`, `btlEffect.c`, `effect_vu0_internal.h`
  and `func_...` in `btlFormation.c` (the twin lines and the five baseline lines are back, the five `name_sources` / `name_reviewed` lines are not there). The row texts stay valid; the fix is to type
  the handles in `btlFormation.c` first (`BtlFormationEffectEntry.resource` is an offset until the effect is built: a union or a second field), then these five names are a plain `rename.py` run.
- **G04x `effAfterGetSegmentLength` (0x1e7e30) skipped.** The list allows it only together with moving `0x1e7ce0` / `0x1e7de0` / `0x1e7e30` from `k_vpad.c` into `eff_after.c` in the same commit
  (MATCH + link plan identical). Those three need `RuntimePathWork`'s definition and `FIELD_RUNTIME_PRIMARY_ALLOCATOR` in `eff_after.c` and the `argcast_allowlist` line goes with them: not attempted. The
  name `Vpad_GetSegmentLength` (class `p4-twin`) and its `name_reviewed` line stay.
- **`brRootCreateBattleResultTask` (0x1ef500) moved from `eff_afpack.c` into `br_root.c`** (commit "G04 prep"). The four `AfPack*` renames give `eff_afpack.c` 8 named functions, which is the
  truth gate's `outlier` threshold, and the check then flags `brRootCreateBattleResultTask` ("name claims br_root.c but is one of 1 such name in eff_afpack.c"; the review simulated only
  `effAfterGetSegmentLength`). The retail unit boundary agrees (`br_root.c` starts at 0x1ef500, `eff_afpack.c` ends at 0x1ef340; the boundary batch's note): the function now sits before
  `brRootUpdateBattleResultTask`, its prototype moved from `eff_afpack.h` to `br_root.h`, `br_root.c` gets `h_snd.h` / `bp_tex.h` and drops its local `extern` re-declarations of `H_Snd_PlayBgm`,
  `func_0010a370`, `sdkSndStartStream` (the extern-owner gate forbids declaring a header-owned name in a `.c`; constant arguments, no codegen change). MATCH 248 / 248 rows in the five units, `link_report`
  `plan_sha1` unchanged.
- **`effMiscDrawScreenColor`'s one call in `mdlEffectUpdateBackTask`** (the `extern u64 effMiscDrawScreenColor;` K&R view merged with `effMisc.h`'s prototype): its colour local is an `RwRGBA` now (was `u8 color[4]`), no cast.
- **The six local `extern` re-declarations of the transition helpers** (h_camp.c x2, _h_camp_system.c, h_cutin.c, h_perefect2.c, uttmx.c) were replaced by includes of `Main/Game/game_support.h` (h_cutin.c already had it); MATCH.
- **Prototype conflicts exposed by the rename** (the old placeholder spellings carried two declarations; rename.py's note): `btlFormation.c` (the five above);
  `mdlManager.c` declared `mdlSetupUvAnims(MdlTrackAnim*, ...)` and defined it with `u8*`: the definition takes `MdlTrackAnim*`.
  All still MATCH.
- **`h_permixefcSetPartyPnlSubMode`**: the list says `transitionTask->subPanelTask`; the definition's parameter was `panelTask`, renamed `subPanelTask` (and the `game_support.h` prototype). Other list rows whose definition already carried
  the final name (`mdlDraw` / `mdlStreamParseChunks` `param_1 -> mdl`, ...): the prototypes keep their `param_N`.
- **`mdlFileDecodePcModelId`**: the chain `kind->type, param_1->kind, ...` is inconsistent for one first parameter; `kind` -> `type` applied (the model's `type`), the other four already carried the names.
- **`effMiscDrawScreenColor` is `inferred`**, not `p4-twin`: `00358460` is not in `build/grandfathered_twins.json` (the list's twin simulation); the reason says "P4 twin 0x45C870 effMiscDrawScreenColor, byte-similar 1.00".
- **Provenance**: every new name has a `config/name_sources.txt` line (`inferred`, reason = description + the review's evidence; the `effAfter*` / `AfPack*` reasons end with "P4 source name, bodies compared (identical / same shape)");
  `config/name_reviewed.txt` got `right high w6rev-mdl` / `w6rev-eff` lines for the 343 names and 3 data names; the truth-gate debt line `reason ParticleProjectVerticesUnitScale` (its old name had no reason) was pruned.
- **Config lists that follow the code** (all "may only shrink" lists shrank or kept their size): `proto_conflicts_baseline.txt` (-3 lines: `H_Snd_PlayBgm`, `func_0010a370`, `effMiscDrawScreenColor`; the renamed keys follow),
  `name_twins_allowlist.txt` (-3 groups: the other renamed addresses `mdlDraw`, ...; the five kept), `argcast_allowlist.txt` (the cast texts of `001e7f90` / `00327220` follow the renamed parameters),
  `name_truth_baseline.txt` (-1), `readability_baseline.json` (lowered, see the gates; the area counts of `Main/Battle/Result` rise by what `Graphics/Effect` falls: the relocation of `brRootCreateBattleResultTask`, re-based with the
  boundary-1 batch's relocation-aware script, totals only fall), `goto_allowlist` / `retail_view_allowlist` / `name_dupes_allowlist` / `defuse_allowlist` (re-keyed by rename.py).
- **`PerEfcMixraidState`**: the typed `PerEfcMixraidHeader.state` made two compares (`== 4`, `== 5`) visible to the readability census as magic sites (total +2, a ratchet failure): `PER_EFC_MIXRAID_LOADED` / `PER_EFC_MIXRAID_PLAYING`
  name them (unit-local enum, the update task's own `case` labels are not touched).
- **Dead prototype**: `func_00272330` left `eff_afpack.c` with its only caller.
- **Commit messages**: "mdl G04" says 3 wrong existing names fixed, it is 2 (`ParticleReleaseRecords`, `mdlEffectSetUnitWeight`); "mdl G03" says 12 names, 5 of them are taken back by the later "five mdl G03 names are not applied" commit (the net tip has 7).

### Fields

- All 96 eff rows and the 14 mdl rows are applied. Eff T08 (85 rows, the per-kind motion words of `FlashParameters`) is realised as **a union `FlashMotion` of six per-kind structs at +0x60** (`FlashDirectionalMotion` ..
  `FlashTexturedStripMotion`, the field names of the list, same offsets and sizes: `FlashParameters` keeps size 0xa8) instead of six whole-block `FlashXConfig` overlays: the common prefix keeps its names and
  the 95 sites in the six `EmitQuads` functions read `((FlashParameters *)config)->motion.<kind>.<name>`. `unkA4` of kind 9 is `topU`, `FlashStripParameters.unkA8` is `bottomU` (the same words as `FlashQuadParameters.topU / bottomU`).
- The MdlEffectRecordBuffers rows (6) are applied instead of the `MdlEffectPrimitiveRecord` merge (the list: "apply either").
- **The four Model shadow-light rows (`lookAtRotation` -> `shadowLightRotation`, `lookAtParamA` -> `shadowLightBlend`, `lookAtParamB` -> `shadowLightMaxAngle`, `unk_388` -> `shadowFlags`) are medium in the review**; applied on the parent's
  instruction (6 units: mdlManager.c, mdlEffect.c, btlMain.c, btlUnit.c, btlVoice.c, btlBossElizabeth.c). The `shadowFlags` comment lists only the bits the code of `mdlDrawPlanarShadow` / `mdlDraw` shows.
- `MdlTrackEntry.track` (downgraded) and `MdlBlendTrack.sequence` (medium) are not renamed.

### Types

| row | result |
| --- | --- |
| eff T04 `RuntimePack` -> `AfPack` | applied (header + eff_afpack.c) |
| eff T08 `FlashParameters` split | applied as the `FlashMotion` union (above) |
| eff T10 `MaestroResourceWork` fields | applied with the fields |
| eff T12 `h_perefect2IsPerEfect2Ready` / `StartPerEfect2` cast `MaestroPerEffectWork` | applied |
| eff T13 `PerEfcMixraidWork` (`GsB270Work` + `GsB380Work`, header / entry renamed, the stray `GsArchiveTaskWork` cast of IsReady fixed) | applied; the Start function's `payload38` / `payload3c` are `entries[0].header.resources[2 / 3]` (the m_word01 / m_word02 textures) |
| eff T14 `AreaPanelWork` (`GsE8Work` + `GsAnimationWork`, `transitionTask` -> `transitions`) | applied |
| eff T15 `BtlEscEfectWork` (`GsEb40Work` + `GsEb40WorkView` + `GsLargeCdvdWork`; the cdvd word at +0x20 only the destroy callback reads) | applied |
| eff T16 `PartyPnlSubWork` (0x74) / `PartyPanelWork` (0x64, size check added) | applied (also the typedef and prototypes in `game_support.h`) |
| eff T01 `EffAfterQueue` (eight local views), T02 prototypes, T06 `AfPackNode` (three node typedefs), T11 accessors | **not applied**: each is a refactor over several functions with local typedefs and casts (`eff_after.c` / `k_vpad.c` / `eff_afpack.c` / `br_root.c`), more than this pass. The three `RuntimeInterpolation` fields of T01 are applied (`firstPath`, `secondPath`, `matrix`) |
| mdl `MdlEffectPrimitiveRecord` merge (six declarations), `MdlUvAnimControl` merge | **not applied** (the second needs a union for the word at 0x18, `MdlBlendTrack*` vs `MdlAnimResource*`, and ~40 respellings in the twin-typed bodies) |
| mdl 54 high retypes | **6 applied** (the fields `MdlEffectParticleInstance.entry`, `MdlPoolKind1/3/6.next`, `MdlPoolSprite.next` as `struct X *`, `MdlRuntimeBlock.memory`); **48 not applied**: tried all 54, the declaration edits do not compile as they stand: the types are defined after the prototypes that use them (forward declarations needed), callers pass `u32` / other struct pointers (`GeometryMatrixBuild(&matrix, effect, ...)` passes an `EffThunderInstance*` as the `RwV3d*`), function-pointer assignments break (`mdlKeyFrameBlendCopy` / `func_00314060` into `void (*)(void *, ...)` slots), `MdlMatrixEntry*` meets `FUN_004c2f30(.., RwMatrix*)`, `MdlEffectCamera*` is assigned from an `int` call, `raw` is returned as `u32`, `clump` is assigned from a `u32`. Each of those needs casts or a caller-side retype, which is the opposite of the intent; the review's "every use site agrees" was a census of the census's own sites |

### Comments

- 196 of the 202 rows are applied (`cmt2.py`: 195 inserted above the marker, 1 replaced by hand). Six functions already carry a description and keep it: `00316910` (marker line), `00319970`, `0031ef80`, `00348950`, `00355f30`, `003539c0` (comment above).
- **`mdlFileAttachPcNpcWeapons` (0x31b820)**: the corrected row replaces the old "battle character" comment (it described the other function).
- Five eff rows replace the one-line description on the marker line (`001e7f90`, `001e8360`, `001e88f0`, `001ecec0`, `001e7ce0`).
- Row texts that the lists cut at a clause ("... ") are closed at the last whole clause (12 rows: `003132c0`, `0031e4d0`, `0031ebe0`, `00320880`, `00325500`, `00325920`, `00325c10`, `00325e40`, `00342550`, `00343410`, `00344b70`, `00345970`);
  names that exist nowhere in the tree are dropped (`gEffectSavedClamp1Reg` / `gEffectSavedFrame1Reg`, `gMdlNpcModelRemaps` / `gMdlNpcSeasonalIds`, `mdlCueOwnerUpdate`, `mdlEffectCommitTreeFrame`, `mdlEffectScaleChild`,
  `mdlFileAttachWeaponsForPcModel`, `WindAllocKindEntry`: the callee of 0x345970 is quoted as "the wind kind allocation helper at 0x345cf0"). `` `name` `` parameters follow the renamed parameters (`vectorSet` -> `side`, ...).
- **Extra comment** on `h_perefect2StartPerEfect2` (the review's pattern 9; not a list row): it sets state 4 and is called once by `btlVoiceUpdatePerEfect2EndPacket`, which then waits for the cut-in's end frame.

### Left alone

- `datCalendar.c` still carries dead copies of `GsB380Work`, `GsE8Work`, `GsEb40Work` (unused typedefs from the unit split, mislabeled "Calendar"); `h_permixefc.c` no longer has them.
- `config/symbol_addrs.txt` keeps the `func_xxxxxxxx` lines of the renamed addresses (the upstream map).
- Orpheus' `tools/p3/data/twinmap.tsv`, `override_map.tsv`, `config/mirror_fixes_late.txt` and a few docs spell old names / placeholders (table at the end).

## Gates (epyc, `~/p3decomp/w6g`, podman image `localhost/p3decomp-ci`)

Run twice with <worktree>: first on `335670eace` on top of (log `gates_w6g_final.log`, vs `merged567.json`), then on the merge with `fa77e43438` (`f41cb07d66`, log `~/p3decomp/w6g/build/gates_w6g_568.log`, vs `merged568.json`); the table is the second run, its numbers equal the first's except where said. The code did not change between the two (only the merge); the later commits are the readability baseline and these notes. Earlier runs of the same script on earlier tips found what is listed under
"Differences" (the outlier finding of the truth gate, the stale / dead proto baselines and prototype, the readability rises) and were re-run after the fixes.

| gate | result |
| --- | --- |
| link_report at the base (`f41cb07d66`) | 258 candidate units: 258 eligible, 0 not linked; 9,396 functions from C, 3,797 from retail's bytes (3 matched functions demoted by the link checks) |
| full `verify.py` vs the baseline report | first-party 8,245 scanned: MATCH 8,238 (99.9%), NONMATCHING 7; COMPILE_ERROR=0; **14,049 / 14,049 rows, 0 status differences, 0 normalized_diff / object_size / window differences** (the same 7 NONMATCHING as) |
| `reloc_audit.py --gate` | rc=0: 0 functions reference a call target that is not the address retail calls |
| `name_audit.py --gate` (provenance + truth gate) | rc=0: no finding beyond the baseline (15 on the debt list; was 16: `ParticleProjectVerticesUnitScale`'s reason finding is gone) |
| `name_dupes.py --gate`, `name_truth.py --gate` | rc=0, rc=0 |
| `return_audit.py --gate` | rc=0: 2,907 findings, 152 hard (9 first-party, 143 third-party), 0 new |
| `defuse_check.py --gate` | rc=0: conflicts 0, sites 0, allowed 33, stale 0 |
| `ninja protos lint literals data reloc defuse` | rc=0; decomp_lint 565 files, 0 findings; protos lint 182 units, 28 with an undeclared call, 101 calls (unchanged) |
| `proto_conflicts.py --gate --lint` | rc=0 (baseline lowered by 3 lines, 226 functions / 307 sites) |
| `eol_check.py` | 95 changed files (first run; 0 wrong in both), 0 with a wrong line ending |
| `plausibility_audit.py --gate --callcast --unions --unions2 --puns --launder --pragmas --rwslots --argcast` | rc=0, every findings |
| `ninja readability` | rc=0 "no count above the baseline" after the baseline was lowered and re-based (the merged tree first showed the 3 relocation rises of `Main/Battle/Result`, which the relocation-aware re-base absorbs against the falls of `Graphics/Effect`): vs the baseline fn_placeholder 2,245 -> 1,919, fn_ph_refs 8,621 -> 7,515, fn_nocomment 755 -> 564, field_unk_touched 464 -> 433, field_unk_untouched 1,491 -> 1,484, data_placeholder 334 -> 331, data_ph_refs 654 -> 650, fn_addr_named 269 -> 265, local_ph_def 80 -> 68, param_ph_proto 359 -> 355, untyped_decl 624 -> 617, param_unnamed_proto 347 -> 346, prov_upstream_unreviewed 1,069 -> 1,065 |
| `pytest -q tests` | rc=0: 1,266 passed, 4 skipped, 12 subtests |
| `gen_game_ids.py --check` | rc=1 on epyc (no ISO in the container), **rc=0 on this PC** |
| link_report vs the base | asm_fallback 3,797, demoted 3, function_total 14,050, image_sha1, linked_function_count 9,396, linked_object_count 258, linked_tu_count 206, plan_sha1, retail_sha1: all same, no scalar field differs (the `brRootCreateBattleResultTask` move changes no link plan) |
| `configure.py --force-split` + `ninja` | loadable image sha1 `9203646d...` OK, SLUS_216.21 sha1 `3929cd7c...` OK |
| `progress.py --check-dir progress --readme README.md` | game code 99.79% (8,238 of 8,245 functions, 3,525,924 of 3,533,252 bytes), whole executable 74.80%: unchanged |

Intermediate full verifies, all `differences: []` over 14,049 rows: after mdl G08 (`b70d186`), after eff G06, after the merges of (`883bf8c8b7`) and of the content (`c6d6941fd2`), after the comments, after the fields; per-unit verifies after every type edit.


## Orpheus references (`git grep` in Orpheus `origin/main` a72f4e563, excluding parked/p4 and the decomp submodule; read only, nothing changed there)

Searched: the 20 old names (14 renamed existing functions + the swap's `ThunderSetFirstQuad` + `mdl00317730`-style names + 3 data names), the 18 old field spellings (`->x` / `.x`; generic words excluded) and
the placeholder spellings (`FUN_` / `func_`, any hex case) of the 351 renamed addresses (<worktree>, output <worktree>).

| where (Orpheus `origin/main`) | what |
| --- | --- |
| `config/mirror_fixes_late.txt` (lines 33-44 ...) and `docs/p3/M3-REPORT.md:404`, `docs/p3/ORACLE.md:273`, `docs/p3/override-worklist.md:325`, `tools/p3/data/override_map.tsv:586` | `FlashEvolvingRadialEmitDirectionalQuads` (now `FlashDirectionalEmitQuads`): the mirror-fix list and the override map key on the name |
| `config/mirror_fixes_late.txt` (15 hits), `docs/p3/M3-REPORT.md`, `docs/p3/bug-classes.md`, `tools/p3_mirror.py:` , `tools/p3/data/override_map.tsv` (39 hits) | placeholder spellings of renamed addresses (`FUN_00337a60`, `FUN_00337b70`, `FUN_003393d0`, `FUN_003394f0`, `FUN_0034a280`, `FUN_0034b320`, `FUN_003275d0`, `FUN_00322880`, `func_00319970`, `func_00324bd0`, `func_00325920` ...) |
| `src/render/p4gl_im2d.c:1531,1534`, `config/port0_views.tsv:91`, `docs/platform/crt_callers.tsv` (6), `tools/mipsdiff/sigs.txt` (9), `tools/p3/data/twinmap.tsv` (many) | the old names `mdlGetFrameNameUserData` (now `mdlGetMaterialNameUserData`), `mdlSetupNamedFrameAnims` (`mdlSetupUvAnims`), `mdlEffectGetWord84`, `ParticleReleaseRecords`, `ObjectParticleReleaseSource`, `DistortParticleReleaseSource`, `mdlEffectSetUnitWeight`, `ThunderBoltInitFade`, `ThunderTextureForRecord`, `FlashRotatingUpdateGeometry`, `FlashAgedBoxUpdateGeometry`, `mdl00317730` ...; `ThunderSetFirstQuad` (twinmap) now names a different address (0x337dd0, the old holder 0x352c10 is `LineNovaInstanceStorePosition`) |
| `UPSTREAM.md`, `docs/decomp_followups.md`, `config/return_ledger.tsv`, `docs/p3/ORACLE.md` | `func_0018b380`, `func_0031c820`, `func_0031b820` (now `h_permixefcStartPerEfcMixraid`, `mdlFileFormatModelPath`, `mdlFileAttachPcNpcWeapons`) |
| `tools/local_zig_origin_rows.py`, `tools/p3/p4rw_bind.py`, `tools/phone_units.py` | `.objects` (Orpheus' own structs; `MdlAnimResource.objects` -> `uvMaterials` is not used there) |

`src/render/p4gl_im2d.c` is the only code (not table / doc) hit: it spells `mdlGetFrameNameUserData` in a comment or a name; the override / mirror-fix tables key on function names and must follow the rename at the next
submodule bump (the swap of `ThunderSetFirstQuad` is the one that silently re-points a name). I did not check how Orpheus uses each name.

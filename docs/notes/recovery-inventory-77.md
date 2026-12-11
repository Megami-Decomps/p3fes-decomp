# Recovery inventory 77: r4-engine apply: R4-APPLY-engine.tsv + the earlier reviewed MEDIUM rows of the engine group

Batch `r4apply-engine` (contributor, Sonnet), id `r4engine`, base `p3fes-complete` c14b4c318e (the tree of), merged with
(`5930906c10`, `a23b8885ec`, progress files only) (`df3401d0a2`, r4-uicalpers, `66a040efd4`, see "The merge") and (`6bf7ba4d31`, r4-field, `3e7c347510`, see "The merge").
Final gates compare with the baseline report.
Inputs: <worktree> (530 rows: 1 retype, 162 FH, 29 FP, 303 FU, 13 DH, 5 DP, 8 C), the review `r4rev-engine.tsv` (reasons, notes), and the 48 `reviewed-MEDIUM` rows of the engine
group in `R4-inventory.tsv` (14 fields, 25 data, 7 renames of existing names, 1 renamed-since, the HPad/KwlnTask pad rows).
Method (r4apply-common.md, r2apply-common.md, w1apply-common.md): every group verified on epyc (`~/p3decomp/r4engine`, a copy of `r3low`, container `p3decomp-ci`, `tools/verify.py` of the whole tree after each
group: MATCH 8,238 / NONMATCHING 7, **status and normalized_diff identical to the gate base for every one of the 14,049 rows**), then one commit per group. Fields through `tools/rename_fields.py` (libclang
scan, struct-scoped, provisional entries with why / unsure / missing), data through `tools/rename_data.py` (run through `rd2.py`: the same tool with its local unit check skipped, the units verified on epyc) and
`tools/rename.py --no-unit-check` (for the one non-placeholder old name). No code byte changed.

Result: **38 provisional field names** (17 blur-view + 7 single + 14 earlier-round), **19 provisional data names** (5 + 13 + 1), **16 HIGH data names** (11 + `gFloat0p7` + 4 write-only objects spelled `Unused`),
**~270 field conversions to `pad_XXXX` / `unusedXXXX`** (262 FU members in 42 files, 5 `KwlnTask`, `KwlnVideoMode.unused0010`, `MdlEffectDrawStateA.unused0000`, `unused00bc`), **29 other HIGH field renames** (24 + 3 + 2), one retype group (the blur filter's views) and one type clean-up of the scale
appliers, 8 comment rows. Readability against the baseline: `field_unk_touched` 190 -> 97 (-93), `field_unk_untouched` 630 -> 326 (-304), `field_pad_touched` 1 -> 0, `data_placeholder` 100 -> 68 (-32), `data_ph_refs`
199 -> 146, `data_addr_named` 2 -> 0, `untyped_decl` 482 -> 480; `field_provisional` 149 -> 196 (+47) and `data_provisional` 49 -> 68 (+19), both by converted unknowns (the baseline lower the ratchet accepted;
against the baseline the same batch numbers were -93 / -307 / -32 / +47 / +19).

## Commits (`git log --first-parent 5930906c10..a work branch, oldest first)

| commit | group | content |
| --- | --- | --- |
| `b496e52128` | T1 | the blur filter's per-kind parameter views `BlurFilterParamsA1/A2/A3/A4/A5/A7/B1/B2` (union in `BlurFilterConfiguration.params`), the slot views `BlurFilterRandomSlot` / `BlurFilterRingSlot` over `MdlEffectChainBody`; 17 provisional names (tool), HIGH + `unusedXXXX` names written in the views; the 25 kind functions retyped; the 9 stale `argcast_allowlist.txt` lines deleted |
| `a23b8885ec` | merge | (`progress/metrics.json` only) |
| `cc9cf48c22` | T2 | the 11 `Eff*ApplyScale` functions read the kind's own parameter struct for the tail and the small `MdlEffectScaleParameters` prefix view (`sizeStart`, `sizeEnd`, `middles[3]`); `MdlEffectScalePair.fraction` |
| `173edee88a` | FH + FP | 24 + 3 HIGH renames (+ the `McSaveSlot` / `DatSaveHeader` retype of the name words), 7 provisional names (the two `MWSFD_INIT_PRM` views, `McSaveSlot.secondName`, the `McPosePayload` fade counters) |
| `940fd6a0f7` | FU | 262 `pad_XXXX` / `unusedXXXX` members (+ 2 FH `unused0000` / `unused0010`), 82 declaration comments, the `MdlEffectSwirlParameters` tail, typed `originalParameters` of the kind emitters; restores six leading comments the T1 rewrite had dropped |
| `a6fc08d050` | DH + DP | 11 HIGH data names, 5 provisional data names, the dead `D_005CEAE0_sda` declaration deleted, `gFloat0p7` through `rename.py` |
| `55af0b1966` | M1 | earlier-round MEDIUM fields: 14 provisional names + 5 write-only `KwlnTask` words |
| `5b76930f47` | M2 | earlier-round MEDIUM data: 13 provisional data names + 4 write-only objects |
| `31567d0253` | C | the 8 comment rows |
| `5d8a133f40` | T2b | `WaveSpawnParameters` / `SwayParticleParameters`: `tint`, `size`, `angle` instead of `unknown2c` / `unknown70` / `unknown9d` |
| `063927a90e` | M3 | `gCvmDirectoryDataAfs` (provisional); its block-scope extern moves to the file preamble |
| `66a040efd4` | merge | (see below) |
| baseline commit | | `config/readability_baseline.json` lowered, `docs/readability.md` regenerated; this file |

(The FH + FP commit message says "8 provisional names": it is 7, the count above is right.)

## T1: the blur filter views (`mdlEffectInstanceTypes.h`, `mdlEffect.c`)

`BlurFilterParameters` (13 touched unknown words, every kind function read it through a different meaning) is replaced by one struct per kind table row, sizes from the kind tables (`0xC0 + view size`):
A1 0x28, A2 0x2C, A3 0x2C, A4 0x2C, A5 0x28, A7 0x74, B1 0x18, B2 0x24; `BlurFilterConfiguration.params` is their union and every `base` / `params` local is retyped (the update, step, tick, spawn, advance and
alloc / submit functions: 25 functions). `BlurFilterSlot` / `BlurFilterQuad` / `MdlEffectQuadState` / `MdlEffectQuadEntry` / `MdlEffectChainLink` / `MdlEffectChainParams` / `MdlEffectQuadParameters` /
`MdlEffectChainEntry` are gone (folded into the two slot views and the config); `mdlEffectInitRandomQuad`, `effBlurFilterSpawnSlot`, `AdvanceSlots`, `TickSlotsA/B` take typed pointers (their `(int)` / `(float *)` call
casts and the 9 allowlist lines for them are deleted). Differences from the review (N1/N1a):

* **No union hazard measured.** The review expected the integer-literal stores of A1 / A5 / B1 (`0x43A00000`, `0x43600000`, ...) to need `union { f32; s32 }` fields. Plain `f32` fields with `320.0f` / `224.0f` / `0.0f` /
  `640.0f` / `448.0f` compile to the same bytes (MATCH, nd 0), so the views are plain `f32` (only the colour word keeps its union: `PackedRgba color`, whose `word` and `rgba.a` carry the `sw` / `sb` / `lbu` evidence).
* `MdlEffectBillboardParameters.color` is a `PackedRgba` (was `u8 color[4]`, the four colour readers use `color.rgba.r/g/b/a`) and `pad4` is `s32 unused0004` (the resource id copy the slot writes), so the slot is
  `{delay | progress; phase; MdlEffectChainBody body}` with the billboard at +0xC exactly as in the review. The body stays between them (`&slot->body` is what the draw code gets: `addiu 8` in the caller, `addiu 4` in the callee, as retail).
* Types the union gate forced (no `/* tagged: */` field exists in `BlurFilterConfiguration`): the words at +0 / +4 are `u32` in A3 / A4 / A7 (the review said s32 / u32); all loops take them into `s32` locals, same bytes.
  `unusedXXXX` words that overlay a `u32` word are `u32` for the same reason.
* `mdlEffectInitRandomQuad` / `effBlurFilterSpawnSlot` address the slot through `MdlEffectChainBody *body = &slot->body` (retail forms slot + 8 and stores relative to it; `&slot->body.billboard` was nd 7).
* 17 provisional names (A3: phaseStep, resourceId, angle, spread; A7: phaseStep, resourceId, angle, minSpanY, minSpanX; A4: progressStep, spacing, resourceId, angle, scaleAmplitude, phaseStep; A5: angle, scale), why texts
  written from the code (the review's `note` column is cut at 200 characters). The FP rows of the folded structs (`MdlEffectQuadParameters` x3, `MdlEffectQuadState`, `MdlEffectChainParams`) are the same words and are covered by the A3 / A4 names.

## T2 / T2b: the scale appliers and the Wave / Sway prefix

`EffWaveApplyScale` ... `EffSwayParticleApplyScale` (11) take the kind's emitter struct (`WaveSpawnEmitter`, `MdlEffectMotionEmitter`, ...), scale the tail through its parameter struct (`spread`, `speed`, `gravity`, ...: the 41
FH rows of the review are these accesses, they were never fields to rename) and the common part through `MdlEffectScaleParameters`, now only `{pad_0000[0x64]; sizeStart; sizeEnd; pad_006c[8]; middles[3]}` (the
third pair overlays `EffectScalarTrack.pad24`, N3). The two element pointers (`&scaled->middles[i]`, `&original->middles[i]`) are the E.5 spelling retail's base-first `addu` needs (the plain subscript was nd 2 in 10 of 11).
The `originalParameters` of the kind emitters are typed with their parameter struct (readability counted `void *` viewed as it). Each applier has a one-line header comment (`fn_nocomment`).
T2b replaces the `unknown2c` / `unknown70` / `unknown9d` blobs of `WaveSpawnParameters` / `SwayParticleParameters` by `EffectTintKeys tint; EffectScalarTrack size, angle;` (offsets checked: `tint.opacity.alpha` = the
distort draw's alpha divisor, `tint.opacity.resourceId.half[0]` = the geometry resource id, `size.keys.variation`, `angle.keys.variation`, `angle.keys.option` = the old `angleMode`); the key structs moved from
`mdl_effect_emitter_internal.h` to `particle_spawn_internal.h` (included by it). Not `MdlEffectEmitterParameters common`: its `position` / `rotation` are `u8[0x10]` while the Wave code reads `EffectVuVector`.
Sway's `localSpace` (an authored 0 / 1 byte nobody reads: N5 e) is `unused00bc`.

## Other type edits

* `MdlEffectSwirlParameters`: `u8 unused00e5[0x13]` after `alternateDirection` (sizeof 0xE8 -> 0xF8 = the kind table's `parameterBytes`; MATCH unchanged).
* `McSaveSlot`: `reserved0b[0x13]` -> `unused000b` + `firstName[0x12]`, `reserved32[2]` -> `s16 checksum` (the DatSaveHeader view); `DatSaveHeader`: `firstName`, `secondName`, `unused000b`.
* `EffGeometryBlock.source.sourceId` -> `capacity`; `MdlTrackAnim.unk_1e` / `unk_20` -> `unused001e` / `unused0020`; `Model` and `MdlEffectChainBody` otherwise unchanged.
* `include/eff_geometry_block_internal.h`: the C row comment and `FROM_SOURCE` wording follow `capacity`.
* `config/argcast_allowlist.txt`: the nine blur lines of the removed casts deleted. `config/symbol_addrs.txt`: the upstream `D_007CE9F4` line deleted (the same address is `gSkyDmaPacketCursor` now: the dupes gate refuses two names at one address).

## Names

### Provisional fields (38; registry `config/field_sources.txt`, batch `r4engine`)

Blur views (17): `BlurFilterParamsA5.angle/scale`, `A3.phaseStep/resourceId/angle/spread`, `A7.phaseStep/resourceId/angle/minSpanY/minSpanX`, `A4.progressStep/spacing/resourceId/angle/scaleAmplitude/phaseStep`.
Single fields (7): `HsndInitParams.x04` (was `enabled`) / `x0c` (was `reserved`), `KwlnVideoMode.x04` / `x0c`, `McSaveSlot.secondName` (was `name`), `McPosePayload.headFadeFrames` / `tailFadeFrames`.
Earlier rounds (14): `KwlnTask.prevCopy`, `MdlAnim.scaleChunkX/Y`, `MdlAnimKeyState.scaleX/scaleYZRatio`, `MdlHierarchyScaleState.scaleX/scaleYZRatio`, `MdlAnimResource.dictionary`,
`HSfdAsyncEntry.world` (was `resultD`) / `animation` (was `result2`) / `waitFrames` (was `age`), `HmallocLoadWork.secondRequest` (was `resourceB`), `MdlBlendTrack.uvMaterials` (was `sequence`),
`DatSocialLinkBlock.eventCounters` (was `extraCounters`). The `why` is written from the code each time, `unsure` / `missing` from the review.

### Data

| addr | was | now | class |
| --- | --- | --- | --- |
| 006a2a28 / 2c / 30 | `DAT_006a2a28` ... | `sFadeBarLeft/Middle/RightColorIndices` | inferred |
| 007cd52c | `DAT_007cd52c` | `sGouraudQuadPositionIndices` | inferred |
| 007cad94 | `DAT_007cad94` | `gFloat0p85` (the asm operand of `mdlEffectAdvanceRibbon` sits in a string with a raw newline: the tool does not see it, renamed by hand, N4) | inferred |
| 007cadd0 | `gUnk_007cadd0` | `gFloat0p7` | inferred |
| 007cca30 | `cGpffff9d40` | `gEffectSkyBucketOrder` | inferred |
| 007ce0c4, 007ce114, 007ce12c, 007ce550, 00833698 | `DAT_...` | `gKwlnUnusedRwGlobals`, `gKwlnRootUnused114`, `gKwlnRootUnused12c`, `gEffectShakeUnused`, `gSfdUnusedWord` (write-only, writer named in a comment) | inferred |
| 007ce650, 00957b44 / 48 / 64 | `DAT_...` | `gFmGslContUnusedDecodedLength`, `gFlashStripDebugUnusedTopU/BottomU/Flip`: write-only rows of the earlier rounds, **spelled by the data ruling** (the reviewed names `gFmGslContLastDecodedLength`, `gFlashStripDebugSaved*` claim a use no code shows) | inferred |
| 007ce9f4, 007e39f0, 00846f00, 0095f57c, 0095f580 | `puGpffffbd04`, `D_007E39F0`, `D_00846F00`, `DAT_0095f57c/80` | `gSkyDmaPacketCursor`, `gSndAfsDefaultLoadBuffer`, `gMovieUploadDmaChain`, `gTriangulationIndexScratch`, `gTriangulationIndexScratchWords` | provisional |
| 0069ae80, 0069af00, 0069b0d0 | `DAT_...` | `gMdlPathTables`, `gMdlNpcModelIds`, `gMdlNpcCategoryModelIds` | provisional |
| 007cc134, 005e4f40, 006784d0 / e0, 00957a80, 00957aa0, 007cca3c, 007ce570, 007cdf24, 007cca40, 00638320 | | `gKwlnTimerReprogramPending`, `sInitialPersonaIdsScenario`, `gRotationAxisX/Y`, `gEffectZeroOrigin`, `gFlashStripDefaults`, `gFlashStripDebugHidden`, `sEffectModelUniqueId`, `sHsfdAsyncInitialized`, `gFlashTexturedStripInfoPos`, `gCvmDirectoryDataAfs` | provisional |

### pad_ / unused (FU, 262 + 10)

Plain `rename_fields.py` entries from the review's spelling (`pad_XXXX` layout gap / alignment, `unusedXXXX` write-only or copied with the struct); the struct-scoped scan renamed every copy of a struct (`Runtime*` in `eff_afterTypes.h`,
`eff_afpack.c`, `k_vpad.c`; `HSfdQueueEntry` / `HSfdCueEntry` / `EeThreadStatus` in four h_*.c copies; `MdlFileResource` / `MdlRuntimeState` in `mdlEffect.c` / `mdlFile.c`). Every `unused` member carries a comment: the review's writer text
(`comment:` in the row) where it gave one, else `part of a whole-struct copy; no code reads it` where the declaration had no comment of its own (82). Offsets of all 262 entries were compared with the compiler's (`Type.get_offset` of
the first definition): no mismatch. The readability census confirms no `pad_` / `unused` member is read except the two pre-existing ones (`CampPanelTransitionWork.unused_0c`, `MaestroRenderNode.unused4`; `field_unused_touched` 2 -> 1 since).

## Skips and differences from the lists (all of them)

| row | what | why |
| --- | --- | --- |
| FH `Model.unk_35c` (union alias of `trackTable`) | not applied | `mdlReleaseAnimEntryTable(MdlAnimEntryTable *)` takes the same word as `MdlTrackTable *`: dropping the alias passes the wrong struct pointer, i.e. an argument cast (argcast gate) or a `void *` parameter; the four uses stay on the alias. Needs one real type for the table header |
| FU `MdlTrackAnim.unk_1c` -> `unused001c` | reverted | `memset(&mdl->trackAnim.unk_1c, 0, 8)` takes the member's address: a read (`field_unused_touched` rose); stays `unk_1c`, `unused001e` / `unused0020` are converted |
| FU `RuntimeListNode.reserved` (0x14 here, 0x10 in `br_root.c`), `RuntimePathWork.reserved` | `br_root.c`'s copies left as `reserved` | parent's cross-batch ruling: the battle batch spells them (`pad_0010`, `pad_001c`); I filtered those two hits out of the scan. The other `Runtime*` copies in `br_root.c` got my spelling (identical to the battle batch's) |
| FH / FP rows of `BlurFilterSlot`, `BlurFilterQuad`, `MdlEffectQuadState/Entry/Parameters`, `MdlEffectChainParams/Link` (28 rows) | folded | the structs no longer exist; the same words are named in the views |
| FP `HsndInitParams.initialized -> nfrmPool` (inventory S2060) | superseded | `nfrm_pool` (FH row, MWSFD_INIT_PRM name) |
| earlier HPad.unknown06, RuntimeInterpolation.unk_30 | superseded | the FU rows `pad_0006` / `pad_0030` replace the `reserved06` / `extraData` proposals; `KwlnTask` `reserved24/58/5c/60/64` became `unused00XX` (stored 0, never read: the ruling) |
| `MdlTrackAnim.pad14` -> `ticks (u16) + unknown16` | not applied | `pad14` is a named pad, not an unknown: a provisional name there is not a conversion of an unknown (ratchet) and the field is untouched |
| `gHSfdResourceList` (`DAT_0077e4e0`) | not applied | declared in three units (`h_sfdply.c` as `HSfdResourceList`, `mdlManager.c` as `u8[]`, `rw/rt2d.c`): needs one owner header first |
| `gPTankPluginOffset` (`DAT_007ce770`) | not applied | REPORT-d in the review (vendor-owned plugin offset, readers in `src/rw`) |
| `sMdlSavedGsFrame1`, `sMdlSavedGsClamp1` (`uGpffffbd48` / `bd68`) | tried, reverted | the rw sky code declares them with conflicting types (`u32` / `u64`) in `rwcore.c`, `rtanim.c`, `rpworld.c`: the rename produced a redeclaration (COMPILE_ERROR); needs the vendor declarations reconciled |
| `sKwlnAmbientLightColor`, `sKwlnPrimaryDirectionalLightColor`, `sKwlnSecondaryDirectionalLightColor` (D_006784C0 / F0 / 00678500) | not applied | one reader each: literal inlines (`tools/lit_inline.py` / `float_inline.py`), not renames |
| DH `D_005CEAE0_sda` | deleted | one `extern` in `h_pad.c`, nothing else names it |

Other differences: the `why` of every provisional row was rewritten from the code (the review's notes are cut at 200 characters); write-only data and the `KwlnTask` / `KwlnVideoMode` words follow the "unused" rulings; `McSaveSlot.reserved0b` is `unused000b`
(non-zero in 1 of 24 retail saves, N5 i) although the uicalpers batch spelled the same `DatSaveHeader` byte `pad_0b` (see the merge). The T1 rewrite dropped six leading comments (found by comparing every marker's comment block with,
restored in the FU commit).

## The merge (`66a040efd4`)

Conflicts: `config/field_sources.txt`, `name_reviewed.txt`, `name_sources.txt`, `symbols_recovered.txt` (both sides appended: kept both, `field_sources.txt` re-sorted, 73 lines, no repeated struct.name),
`src/Main/g_data_2.c` (`DatSaveHeader`: kept `unused000b` / `firstName` / `secondName` over uicalpers' `pad_0b` / `name1` / `name2`), `src/datCalendar.c` and `src/h_permixefc.c` (`GsCommandWork`: their `pad_00` over my `pad_0000`),
`src/mc.c` (they deleted `McTaskWork`; taken). Same-spelling edits (`Runtime*` copies in `br_root.c`) merged without conflict. `readability_baseline.json` / `docs/readability.md` had no conflict (my branch held the files until the final `--update`).

## The merge (`3e7c347510`)

Conflicts only in the registries (`field_sources.txt` re-sorted: 187 lines, no repeated struct.name; `name_reviewed.txt`, `name_sources.txt`, `symbols_recovered.txt` unioned) and the readability baseline / doc ('s taken, lowered
again after the gates). The r4-field edits of `h_cdvd.h`, `k_vpad.h`, `eff_afpack.c`, `k_vpad.c`, `br_root.c`, `h_cdvd.c` and four `src/rw` files merged without conflict (`br_root.c` keeps the battle batch's `Runtime*` spellings).

## Gates (epyc `~/p3decomp/r4engine`, container `p3decomp-ci`, tree = a work branch at the merge, compared with the baseline report; times UTC; the same table was green on the merge before)

| gate | result |
| --- | --- |
| `verify.py` full vs the baseline report (status AND normalized_diff, every address) | 14,049 rows, first-party 8,245: MATCH 8,238 / NONMATCHING 7; **0 differences**, 0 COMPILE_ERROR (11:53-11:55). Every group alone was also status-identical to the base (`base580.json`) |
| `reloc_audit --gate` | rc 0, 0 functions with a wrong call target |
| `name_audit --gate`, `name_dupes --gate`, `name_truth --gate`, `provisional.py check` | rc 0: `1,089 provisional function/data names, 187 provisional fields; registry line, ledger row and tag agree` (r4engine: 38 fields, 19 data), name truth no finding beyond the baseline (9) |
| `return_audit --gate`, `defuse_check --gate` | rc 0 (0 new; conflicts 0, allowed 31, stale 0) |
| `ninja protos lint literals data reloc defuse`, `proto_conflicts --gate --lint` | rc 0 (`decomp_lint` 573 files, 0 findings; protos lint 182 units, 28 with an undeclared call, unchanged) |
| `eol_check 6bf7ba4d31` | 67 changed files, 0 wrong line endings |
| `plausibility_audit --gate` (callcast unions unions2 puns launder pragmas rwslots argcast) | rc 0, every flag 0 findings (no stale allowlist line) |
| `ninja readability` | rc 0: no count above the baseline (unit-level warnings are the unchanged ones); `--update --write-docs` lowered it (numbers above); the unit-level warnings are those of the unchanged tree |
| `pytest tests` | 1,441 passed, 4 skipped, 12 subtests |
| `configure.py --force-split` + `ninja` | rc 0, `SLUS_216.21 sha1 3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb OK`, loadable image `9203646d9aa48ff24eb4ba4b328b02df468a9483` OK |
| `link_report` | 258 candidates, 0 not linked; 9,396 from C / 3,797 from retail's bytes / 3 demoted: unchanged |
| `progress.py --check-dir progress --readme README.md` | consistent: game code 99.79% (8,238 of 8,245 functions, 3,525,924 of 3,533,252 bytes), whole executable 74.80% |
| `gen_game_ids.py --check` | not run (needs the game ISO; no `include/GameIds` file changed) |

## Orpheus references (`git grep` in Orpheus `origin/main` 728528ff3, excluding parked/p4 and the decomp submodule)

Old names the port still spells: `DAT_00833698` (UPSTREAM.md:32, docs/p3/bug-classes.md:509: now `gSfdUnusedWord`), `DAT_007cc134` (config/mirror_fixes.txt:4: now `gKwlnTimerReprogramPending`), `extraCounters` (tools/p3/oracle/fields.json:5963,
7738: `DatSocialLinkBlock.eventCounters`; the second hit is the `unk_35c` alias, unchanged), `name1` / `name2` (tools/p3/saveimport.py:725,740: the port's own save header reader; `DatSaveHeader.firstName` / `secondName` here),
`DatSaveHeader` only as a type name (UPSTREAM.md:178, docs/p3/SAVE-IMPORT.md:32). No hit for the other data placeholders, the removed blur structs or the other renamed fields (the generic `unk` / `reserved` spellings are not greppable by name).

Scripts (scratch, <worktree>): `ed.py` (byte-exact edits), `blur1_hdr.py` / `blur1_src.py` / `scale2.py` / `variant.py` (the retypes), `plans/*.json` (every plan), `rd2.py` (rename_data without the local unit check), `unused_comments.py`,
`ep.sh` (sync / verify on epyc), `cc.py` (a compile with the errors), `gates.sh`, `batch.log` / `batch.log`.

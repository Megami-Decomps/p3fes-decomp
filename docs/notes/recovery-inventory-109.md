# Recovery inventory 109: Train 597 integration

Green 596 `677f38ec62`, then the nine merges below, in order. The batch tips are the second parents, not squashes. See each batch's notes for review evidence, exceptions, holds and Orpheus references. No new name, value, approval or exemption was introduced by the integration.

| Batch | Input | Merge |
| --- | --- | --- |
| a6-aliases | `f6d7d1eff8` | `921e18a85b` |
| a7-smallnames-aliases | `90226373ed` | `7d5faea605` |
| a7-smallnames | `1688981f46` | `f44a915402` |
| vsfix | `f24c8ca0d4` | `435cc55b21` |
| a6-walkfix-engine | `f9d9103829` | `2a657ff109` |
| a7-untyped2 | `bb293b4f6a` | `8526a62a43` |
| a7-raise-uiengine | `7389283140` | `cc5d7da37b` |
| a7-raise-gameplay | `ba90360e36` | `0f472de818` |
| runev-3 | `67a2ecda8a` | `f21b06a021` |

## Source conflicts

All 36 conflict instances in 32 C/header files. **L/R** count each parent's nonblank line additions still present verbatim at that merge, not after later edits. Reproduce per file: count lines by exact text with trailing whitespace removed. Subtract the multiset at `git merge-base M^1 M^2` from each parent's and the merge's, keeping positive counts. Report the size of each parent's intersection with the merge, divided by its positive count. The paths below are relative to `src/` unless prefixed with `include/`. Changing an operand and a callee on one line requires a combined spelling; obsolete declarations, even those with new parameter names, must not compete with the owner header.

### a6-aliases (base `74ba9f95f7`)

| File | L | R | Resolution |
| --- | ---: | ---: | --- |
| `include/Main/OpEd/op_root.h` | 15/15 | 3/3 | Both `OpRootMenuItem` and `OpRootFlags` plus the three logo/menu prototypes. |
| `include/Yajima/y_misc_callees.h` | 14/16 | 0/0 | Retained named parameters of `FUN_00524670` and `FUN_00524828`. The other side removed declarations, not added lines: `K_FldFrame_Raycast(line, hitPointDst)`, `strlen(string)` and `atan2f` now use the owners. |
| `Battle/btlAIScript.c` | 81/82 | 6/6 | Typed `gBtlAiDefaultCommand` and 8-byte check; `btlActionFindById(u32 id)` replaces the local `func_0029a210`. |
| `Battle/btlCamera.c` | 64/66 | 82/82 | Keep `swapSides` and `BTLUNIT_ANIM_IDLE_AILMENT`, direct `scratch.sourceFirst`/`sourceSecond` assignment. `btlTargetBlendVectors`, `RwV2dNormalize` and libm's `tanf` replace the forwards. |
| `Battle/btlSupport.c` | 69/70 | 18/18 | Integer AFS loads with `BTLVOICE_AFS_SLOT_V450` through `_V452` polls. `h_cdvd.h` owns the signed `func_0053c268(s32 partitionId)`; no local unsigned return view. |
| `Battle/btlTarget.c` | 34/35 | 29/29 | `skillId, swapSides` retained; `RwV2dLength` and math headers instead of local vector/trig aliases. |
| `Battle/btlUnit.c` | 56/57 | 4/4 | Correct `atan2f(y, x)` owner, no `func_0052ea18`. |
| `Battle/btlVoice.c` | 108/120 | 25/37 | All 14 ADX calls use `btlSoundCreateStreamPacket` and `HSND_CHANNEL_EVENT_ADX`; two were split over two lines. |
| `Camp/_h_camp_fr_status.c` | 63/63 | 6/6 | `h_campStatusDrawSteady(origin, 100.0f, …)` before `CAMP_MEMBER_PERSONA_START_SLIDE_OUT`. |
| `Camp/h_camp.c` | 241/245 | 4/4 | Status calls use the shared position/scale/persona contract in `_h_camp_status.h`, including `personaData` for Steady and Entering. Removed the three numeric aliases and duplicate prototypes. |
| `Event/mt_evtMain.c` | 81/82 | 28/28 | `sceneLightSlotSet` takes `slotIndex` via `mt_evtMisc.h`, not a second `FUN_0038d560` declaration. |
| `Event/mt_evtMenu.c` | 208/209 | 10/10 | Library `strlen(const char* string)` and `sprintf`, no anonymous variadic view. |
| `Event/mt_evtMisc.c` | 24/25 | 12/12 | Keep `outPcId, outVariant` and `res, enabled`; use the typed `primAxisLine3D(mat, length, saveAndRestoreRenderState)`. |
| `Graphics/Model/mdlEffect.c` | 313/325 | 50/59 | Five `kwlnTaskDisableFlags` calls with `KWLNTASK_FLAG_DISABLE_PAD` and hierarchy/all scopes, four `mdlFileEmitClamp1Packet(MDL_GS_CLAMP_1_SCREEN_640X448)` calls. Clamp and two primitive declarations supplied by owners. |
| `Kosaka/Field/k_event.c` | 51/53 | 3/5 | `kwlnTaskDisableFlags` on transWall and cameraCtl tasks, both `KWLNTASK_FLAG_SUSPENDED, KWLNTASK_SCOPE_HIERARCHY`. |
| `Kosaka/Field/k_fldFrame.c` | 49/50 | 7/7 | `positionTask`, `effect, layer` retained; `KDraw_MatrixYawDeg` and `clndIsDateInRange` take over, the latter declaring all four month/day names. |
| `Kosaka/Field/k_unit.c` | 23/24 | 2/2 | Keep `resTypeId` and the same shared calendar prototype. |
| `Kosaka/k_command.c` | 7/7 | 3/4 | Keep 596's corrected state-2 contract and measured pragma note, not the old “resumes encounters” description. The actual call is `datCalcInitializeCharacters`. |
| `Kosaka/k_data.c` | 4/8 | 6/6 | `H_Snd_StreamTaskIsFinished(task)`, typed `H_Snd_CreateStreamTask` with parent, partition and filename components, and the named calendar range via headers. |
| `Kosaka/k_draw.c` | 23/24 | 3/3 | Shared `atan2f(y, x)` replaces the numeric forward. |
| `Kosaka/k_spipe.c` | 25/25 | 2/2 | `material`, `atomic` retained next to shared `mdlUpdateModelMatrix`. |
| `Main/Battle/Cmd/bp_rush.c` | 10/10 | 5/5 | Both `bp_rootIds.h` and `libm.h`, `bpRushUpdateGeometry` followed by `BP_RUSH_FLAG_ACTIVE`. |
| `Main/Battle/Cmd/bpc_main.c` | 82/82 | 1/1 | `datIsCharIdBitSet(u16 charId)` with the `btlActionFindByUnit` binding, not the integer alias. |
| `Main/Battle/Panel/bp_root.c` | 36/38 | 3/3 | `bpcSetSkillId(u16 skillId)` and `bpPersonaInit(BpPersonaWork* work)` replace untyped forwards. |
| `Main/Battle/Panel/bp_tex.c` | 17/18 | 5/5 | `atan2f(y, x)` through the math owner. |
| `Main/OpEd/brp_seq.c` | 49/50 | 4/4 | `brpSeqInit(BrpSeqWork *work)` and the fixed-format `printf` declaration via headers. |
| `Main/Social/sfl_card.c` | 103/103 | 7/7 | Keep `gcPoseGetPosition(void* pose, RwV3d* output)`, use `gcPoseStartRotation` alongside the named card group and long move cue. |
| `Main/Social/sfl_result.c` | 133/134 | 1/1 | `mdlEffectSetEulerRotation(effect, angleX, angleY, angleZ)` supersedes the interleaved alias. |
| `h_snd.c` | 8/10 | 8/8 | Both duplicate pointer poll views removed; `h_cdvd.h` retains the `partitionId` name on the actual integer argument. |

### Later merges

| Batch and file | L | R | Resolution |
| --- | ---: | ---: | --- |
| smallnames-aliases · `Battle/btlSupport.c` | 69/69 | 7/7 | Six starts/retries use `HSND_AFS_PARTITION_V450001` through `_V452001`; keep all three `BTLVOICE_AFS_SLOT_…` polls. |
| walkfix-engine · `Kosaka/Field/k_event.c` | 4/5 | 11/12 | Keep the load comment and `voiceAfsLoadTask` with `HSND_AFS_PARTITION_EVENT_FIELD, NULL, 2, HSND_AFS_MAJOR_FIELD, 1`. No pointer carriers. |
| untyped2 · `Graphics/Effect/eff_after.c` | 0/26 | 209/210 | The newer shared `RuntimeInterpolation`/`RuntimeRibbonConfig` types supersede the temporary `RuntimePathObject`/`RuntimePathConfig` views. `git diff bb293b4f6a 8526a62a43 -- src/Graphics/Effect/eff_after.c` is exactly removal of the numeric matrix forward and `func_004c3880(queue->matrix)` → `RwMatrixDestroy(queue->matrix)`. Typed first/second path and vector cleanup retained. |
| untyped2 · `Main/Battle/Panel/bp_root.c` | 3/3 | 1/1 | No numeric skill setter or local void slot forwards. Typed `biSlotSetFirstValue`/`SecondValue` use `bi_main.h`. |
| untyped2 · `_frFont.c` | 20/20 | 7/7 | Direct `slot->font_data->glyphCount`, compare and fall back using `glyphIndex`. |
| raise-uiengine · `Camp/h_camp.c` | 4/4 | 16/16 | Both `kwlnTaskMoveBefore` calls immediately precede `NMUI_SOUND_CLOSE` requests. |
| raise-uiengine · `itfPanel.c` | 0/2 | 3/5 | Both `H_Snd_StartAfsTrack(HSND_AFS_BANK_MESSAGE_DEFAULT, HSND_CHANNEL_VOICE, packed)` calls name both operands, not just one `2`. |

## Configuration, tools and regeneration

- Checked each merge's `config/enum_rules.txt` by `(family or rule, name)` and all noncomment attributes against both parents' changes since their merge base. 1,684 → 1,989 records. Included the smallnames `BrpCursorRow` → `BrpSkillCursorColumn` migration and runev's Arcana selector. Six existing `calls:` selectors were retargeted to the merged callees: four `kwlnTaskDisableFlags`, one `mdlFileEmitClamp1Packet`, one `btlSoundCreateStreamPacket`. No scope or argument position changed. All other records equal the parent union. `tools/enum_sites.py` has both the vsfix `selector_candidates`/`_edits` split and `09a0820e`'s `CampConfigRow` owner and two legacy skips. `640ba26574` and its `rename_fields` CLI regression test are ancestors.
- Kept both provenance additions and verdict blocks, including runev-3's 101 reviewed rows after the five smallnames and three command entries. Combined exception retirements rather than admitting either side's stale entries. From 596, 46 argument-cast and five def-use exceptions retired. `printf` parameter spellings narrow to `fmt/format`, `strncpy` to one conflict site. The protos lint baseline retains the aliases reductions and drops `btlAction.c` per untyped2.
- Readability started at 596. In `921e18a85b` applied `ddbbfda2`'s `y_misc_internal.h` rekeys 301 → 303 and 295 → 297 (4 and 9 sites). `FclCmbEffKey` 346 → 348 was already retired by 596, not resurrected. Applied `375cbc63f6`'s numeric deltas to totals, areas and units, not its 595-based snapshot: +22 magic sites and +1 untyped declaration, unchanged key total. The `btlCallsCommon.h` unit debit was already retired. Carried the five exposed keys, two changed counts and removed preview `:2` identity. `2a657ff109` rekeys `L:@00290be0:rowCount` to `L:@00290be0:formationFlags` with the same `btlAction.c` owner and three sites. No intermediate batch's lowering substituted for this base.
- One `readability.py --update --write-docs` at the end. `979936c52a` also regenerates all five data-table pages and the script-command index (TSV changed, Markdown stable). Eleven totals fell from the corrected starting point: magic keys/sites 720/10,861 → 648/10,262 (596 sites 10,839); untyped 394 → 274 (596: 393); placeholder function references 1,712 → 1,396; provisional functions/data/fields 954/98/226 → 864/85/205; untouched unknown fields 65 → 64; touched unused fields 1 → 0; placeholder prototype parameters 2 → 1; raw byte offsets 158 → 156.

## Exact site checks

Replayed `tools/manifest_sites.py` from the assembled tree on the saved batch census pairs and source revisions. A paired check must see only its own transaction: independent edits by other batches would be reported as unapproved. Separately checked every approved position against the **assembled** source with the same `Index.select`, `Projection.point` and spelling/mirror checks. All **618 distinct** planned locations survived. Counts with no named census record are included in converted counts.

| Manifest | Before → after | Converted | No named record | Problems | Final spelling |
| --- | --- | ---: | ---: | ---: | ---: |
| smallnames-aliases approved | `f6d7d1eff8` with preparatory A16 NOP → `90226373ed` | 15 | 12 | 0 | 15/15 |
| smallnames approved | `ea0bf96ce5` → `fd3866a9` | 5 | 3 | 0 | 5/5 |
| walkfix placement | `e6fb34b5` → `72a19e15` | 1 | 0 | 0 | 1/1 |
| raise-uiengine reviewed | `677f38ec62` → `7389283140` | 341 | 44 | 0 | 341/341 |
| raise-gameplay apply and review separately | `677f38ec62` → `ba90360e36` | 256 each | 68 each | 0 | 256/256 each |

The walkfix manual batch (`d916df57` → `e9580bcf`) is not a literal-manifest pass: the exact checker reports eight new named sites with no corresponding before literal. Compared the 25 approved old/new spellings and their multiplicities per function against both the batch and assembled source. All 25 present. Exactly eight named additions fall on those lines: four archive arguments, two stream cases, one stream comparison and one color case. Checking every remaining record with those eight additions isolated gave zero problems. The separate A16 NOP is also present. Neither check adds a waiver.

## Integration checks

12 Dec 2026 EST, start 02:08; checks on `979936c52a` finished 02:39. Epyc private CI checkout, four CPUs. `configure.py --force-split` succeeded. Full `verify.py` rc 0, fresh output, against `merged596.json` SHA-256 `b6b5413c718314ce8fd288c4ce0841dc2164d79a88ea9cfd8d2252a56d78c669`:

- 14,049 unique addresses on both sides; identical address sets, status, normalized diff, object size, window, first differences and compiler. 11 changed function names. 10,247 MATCH / 3,800 NONMATCHING / 2 STUB, no compile errors. First party 8,238 MATCH / 7 NONMATCHING. Relocation audit 55,591 compared, zero wrong, two unresolved skips.
- `enum_sites --check`: 887 families, 1,102 file rules, 488 Python rules, zero problems or warnings. `ninja protonames`: 454 baseline disagreements, zero new. `proto_conflicts --gate --lint`: 186 units, zero parse errors, 179 functions / 249 existing sites. Informational lint: 85 undeclared calls in 22 units.
- `readability --gate`: passed, unit warnings only. All-flags plausibility including `--argcast`: zero new or grandfathered findings. Name/truth within baseline, ledger and tags agree for 948 provisional function/data names and 191 fields. Optional P4 body/weak checks unavailable. Def-use: zero conflicts or stale allowances.
- EOL: 296 files checked, zero wrong. Data tables `--check`: 1,288 rows, zero stale pages. Script-command `--check` clean. Pytest: 1,664 passed, four skipped, 16 subtests passed.

The linked-image checks, release gate, snapshots and publication remain.

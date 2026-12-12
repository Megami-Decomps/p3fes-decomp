# Recovery inventory 101: A6 aliases — one owner contract per guest entry

a work branch, 11 Dec 2026 EST. Started 22:43 on green 593 (`00bb3aec7f`), merged green 595 (`74ba9f95f7`) at `5263db21b7`. No change to vendor code, measured retail views, or matching flags. This is a source migration, not new decompilation credit.

**51 groups passed** (92 targets, 320 legacy calls and 124 forwards in the review). **5 groups reverted** (141 calls). **10 coordination groups deferred** (33 calls) and **20 review holds** (164 calls). These are the input counts, not a claim that another batch left every old spelling in place. In particular already resolved four POSEr calls.

## Proof and boundaries

* Checked all 879 legacy call/declaration tokens and stripped physical-line hashes against the review base, and the 174 sorted site-set SHA-256 receipts. Rechecked the contexts and captured the collateral source hashes/diffs for the serial trials. Per group, ran `tools/verify.py --json` twice on exactly the review's explicit translation-unit list in the isolated epyc checkout, before and after. Header reachability included unity parts. No additional roots were found. The 51 passing trials covered 1,167 group/root pairs and 89,082 result rows with repetition. Compared file, part and address, compiler, status, normalized differences, first differences, sizes, windows and call offsets/retail targets. Also resolved the new names by address and audited direct and callback relocations. Vendor nonmatches are witnesses, not MATCH claims.
* Each retained trial has its own commit. Failed transactions were restored whole. No compatibility alias, added exception, cast to steer codegen or partial retention. P01 kept the two UnitPick lookups and task handles together in the attempted change; it failed in the main caller, so none of those changes remain. C02 did not land; in particular the measured cue view stays. C06 failed for the two message commands, not just a hypothetical signedness concern.
* C04: `001a07f0` is `K_Scene_GetResDirLightColor` (inferred). The returned MODELCHAR/MODELNPC/MODELUNK members at +0x190/+0x190/+0x180 feed directional `RpLightSetColor`. The battle writes a color object or its components; it writes the separate matrix through `001a08e0`. No change to ambient, matrix or null handling.
* SOUND: `0010a770` takes a partition **ID**, not a bank pointer. Load and poll use the same first word; CRI checks `< 0x100`, indexes its table and diagnoses an out-of-range partition ID. `partitionInfo` is opaque caller storage. The fourth word is only stored at +8; no guessed channel meaning. Both sync and async paths retain their retries and completion checks. DARK: the taken branch to `003575e4` retains a2=1 at `003575ec`; the state 0x26 call passes `NULL, 1`. The two packet callbacks forward their data, the third lookup forwards the last traversed node.
* P04 uses C double conversions rather than declaring the compiler helpers; narrowing precedes multiplication. FMT keeps the fixed format argument. C19b uses the task-pointer persona record and target compile-time checks for size 0xc, enclosing size 0x35030 and offsets +0x34f00/+0x34f10, not host padding. C27b uses the real position/quaternion pairs and preserves in-place transforms. SETUP exports the three task creators. C31 exposes just the initializer through `datCalcInit.h`.
* Merge resolution: keep the newer cut-in name and KSK provenance, and the typed event and gate-B calls. Keep green's `gcPoseSetCompositeRotationMode`, `gcPoseSetRandomRotationMode` and `gcPoseSetCompositeRotationSource` and discard the superseded prototype spellings. Keep green's Fcl trace header, source-file name and message literal; use `printf("[%s:%d]", gFclMiscSourceFile, 0x158)` rather than treating a word as a format pointer. No Fcl source edits. Do not apply the Fcl follow-up until both UI and walkfix land.

## Trials in review order

Rows include every function in the given units. `nd` is the measured normalized diff in the failed trial. Names are the reviewed bindings at trial time; the merge adjustments above take precedence.

|Group|Calls|Roots / rows|Binding(s)|Commit or full rollback|
|---|---:|---:|---|---|
|P01|110|54 / 4097|`sdkLboxGetValuePtr`, `sdkLboxCreate`, `sdkLboxAddDescriptors`, `H_Cursor_CreateTask`, `H_Cursor_SetPos`, `H_Cursor_SetRect`, `H_Cursor_SetZOffset`, `H_Cursor_SetColor`|Reverted: 00369a20 evtMenuChildListCommit nd11|
|C20|1|1 / 12|`bpRushUpdateGeometry`|`6af1f698fd`|
|MEMCARD|2|7 / 566|`H_Memcard_SetSeqMode9`, `H_Memcard_SetSeqMode4`|`b792dc8746`|
|OP|7|4 / 36|`opLogoStartRaster`, `opMenuSelectItem`, `opMenuSelectSecondItem`|`aea59b32d9`|
|C24|6|2 / 315|`btlActionFindById`|`342fbed111`|
|C07|1|7 / 1437|`datSocialLinkLevelIsNotZero`|`6e7fb4d4c5`|
|C08|7|22 / 2184|`datPersonaGetRow`|`41cc5db9bf`|
|C10|8|10 / 1185|`clndIsDateInRange`|`14658df6b0`|
|C11|2|9 / 364|`K_Abort`|`1b9fc7a16a`|
|C12|2|7 / 603|`SceneDraw_SetResVisibleChecked`|`2409a5cec7`|
|C13|5|20 / 1239|`KDraw_MatrixYawDeg`|`a9ab0e39b8`|
|C16|6|2 / 183|`bcmInitCommandPanelEntries`|`7b4bbbb11a`|
|C18|5|17 / 781|`sflResGetBaseDataFile`, `sflCardStartReturnAnim`, `RtQuatRotate`|Reverted: 00258630 sflCardInitNodePose nd666|
|C21|2|10 / 306|`brPersonaGetResource`|`65cfcef6ee`|
|C22|2|3 / 83|`brpSeqInit`|`c6490a87c4`|
|C28|4|5 / 660|`btlTargetBlendVectors`|`4d96fab4b3`|
|C29|8|8 / 970|`btlTargetCreateEmptyPacket`, `RwV2dLength`|`011ce387d0`|
|C30|2|7 / 553|`datCalcHasSkill`|`0e7ac4da19`|
|C31|2|52 / 4782|`datCalcInitializeCharacters`|`e3ed0abf06`|
|C33|2|3 / 189|`mdlUpdateModelMatrix`|`2d7c36448e`|
|C35|1|5 / 812|`mdlEffectSetEulerRotation`|`cf8c60033b`|
|C38|1|2 / 61|`resrcMngCreateRes`|`7b92e742f3`|
|C39|2|9 / 1073|`MT_Scene_Destroy`|`ce20b38771`|
|C41|1|10 / 450|`MT_Scene_SetResPlacement`|`04df5c228b`|
|C45|1|19 / 1187|`RwMatrixDestroy`|`8e7e609b6f`|
|C50|3|30 / 2233|`cosf`|`5cf58a3139`|
|C51|4|53 / 3592|`sinf`|`7f8edfdf3f`|
|C52|3|12 / 1087|`acosf`|`329b2417de`|
|C53|13|23 / 2071|`atan2f`|`aec7773428`|
|C01|1|2 / 71|`H_Dbprt_FmtZOff3D`|`974d21de14`|
|C02|6|77 / 5391|`H_Snd_PlayBgm`, `MT_Scene_GetScene`|Reverted: 00395270 mtMiscPlayCue nd23|
|C03|2|36 / 2805|`datGetLevel`, `smapCellToWorld`|`734ac09369`|
|C04|3|40 / 3640|`datGetUnit`, `K_Scene_GetResDirLightColor`|`1181b5e854`|
|C06|11|7 / 731|`datGetActiveSocialLink`|Reverted: 003adf70 itfMesCmdAddSocialLinkExp nd33; 003ae000 itfMesCmdAddSocialLinkExpWithSound nd107|
|CAMP|5|15 / 1399|`h_campStatusDrawTransition`, `h_campStatusDrawEntering`, `h_campStatusDrawSteady`|`6ee869b510`|
|SETUP|3|3 / 52|`hmallocCreateHonpenFileSetupTask`, `hmallocCreateGojitudanFileSetupTask`, `hmallocCreateTstDvdChkDrawTask`|`b1d94648ec`|
|ITF|2|5 / 196|`kwlnTaskInit`, `dds3InitProcess`|`88e2854cb9`|
|KWLN|14|162 / 7688|`kwlnTaskDisableFlags`, `kwlnTaskSetPriorityGateB`, `kwlnTaskIsPriorityGateBOpen`, `kwlnTaskMoveAfter`, `kwlnTaskMoveBefore`|`e5ea88a011`|
|C26|2|2 / 345|`btlCameraSelectMode`|`c044fb669e`|
|RESET|3|28 / 1673|`evtMessageWindowReset`, `evtMessageWindowResetTyped`|`cd35828428`|
|C36|7|28 / 2119|`sceneLightSlotSet`, `evtCustomEventReleaseRes`, `evtMessageWindowIsOpen`, `MT_Scene_StartShake`, `MT_Scene_StopShake`|`eda4e29da6`|
|DARK|26|41 / 3138|`btlActionFindByUnit`, `btlCameraSetState`, `btlCameraFrameAction`, `btlSoundCreateStreamPacket`|`36238cfd75`|
|GIZMO|3|6 / 921|`primQuad3D`, `primAxisLine3D`|`0a6a924e7a`|
|CLAMP|8|29 / 2491|`mdlFileEmitClamp1Packet`, `mdlFileRestoreClamp1Packet`|`90f3d4979a`|
|P04|14|12 / 3407|`fptodp`, `evtMenuDrawText`, `acos`, `dptofp`|`399f1eb6d6`|
|FMT|41|99 / 6301|`sprintf`, `strlen`, `printf`, `strcat`|`2450626db8`|
|C14a|1|15 / 1134|`K_FldFrame_Raycast`|`b07c3174cd`|
|C19a|2|17 / 1122|`bpcSetSkillId`|`bb760cb46d`|
|C19b|1|15 / 1084|`bpPersonaInit`|`25b684741a`|
|POSEr|8|13 / 494|`gcPose0024fdc0`, `gcPose0024fe20`, `gcPoseSetRotationVectorElement`, `gcPoseStartRotation`|`3452bc29d6`|
|C23a|9|16 / 1845|`btlUnitComputePlacement`, `btlFormationGetScale`, `btlFormationDispatchPacketNew`, `btlFormationCreateDefaultPacket`, `btlCommandIsMovement`, `btlSoundCreateCuePacket`|Reverted: 0028df00 btlActionInitStateMoveTarget nd1092|
|C27a|30|13 / 1619|`btlEffectCollectGenusMask`, `RwV2dNormalize`, `tanf`|`fcdf6c2c8f`|
|C27b|9|7 / 784|`RtQuatTransformVectors`|`1ebc6a4b25`|
|TRACKa|2|53 / 4559|`mdlBlendAnimInterpolators`, `RpClumpClone`|`b2e634119c`|
|C34a|30|54 / 4202|`mdlInitIdentityMatrix`, `effMiscBuildRotationVU`, `effMiscEulerToQuatVU`, `asinf`|`9cc8d2e109`|
|SOUND|5|130 / 9605|`H_Snd_StreamTaskIsFinished`, `H_Snd_CreateStreamTask`|`e10f40943c`|

## Not attempted

|Group|Calls|Reason|
|---|---:|---|
|C05|3|Fcl coordination: fclCombineTypes.h|
|C17|2|Fcl coordination: fclCombineEffect.c|
|PANEL|4|Fcl coordination: fclCombineEffect.c|
|C09a|1|Fcl coordination: fclFacility.c, fclShopMisc.c|
|EVENTa|4|Fcl coordination: fclFacility.c|
|C37|4|Fcl coordination: fclFacility.c, fclMisc.c|
|C09b|1|Fcl coordination: fclCombine.c, fclCombineMisc.c, fclFacility.c, fclMisc.c, fclShop.c, fclShopMisc.c|
|C09c|1|Fcl coordination: fclFacility.c, fclMisc.c|
|C09d|9|Fcl coordination: fclBankManager.c, fclFacility.c, fclMisc.c, fclMiscTypes.h|
|EVENTb|4|Fcl coordination: fclFacility.c, fclMisc.c, fclMisc.h|
|CAMERA|26|Camera/frame and four-batch scratch share integer carriers. Prove device, camera parent, matrix +20, near/far and fourth-batch lifetime first; preserve repeated getter calls and scale. No integer pointer detour.|
|MATERIAL|8|k_fldrc.c:2171–2305 must establish full material vs prefix, index vs array pointer, float property path and true K_Misc_FindMaterialUserDataByName result. Preserve packed color and count. No u32 pointer carriers.|
|C14h|1|Mesh/particle callback needs real function type, argument payload and pointer-to-vertices proof, not descriptor size alone. Recheck op_title.h:22–36 and y_misc_internal.h:947–53.|
|C15|1|Real s16 formal vs unsigned charId: 002d7ad0 lhu a0 then jal, no sign extension. Do not invent a signed field or use K&R workarounds. Need an exact ordinary caller.|
|C19h|1|Prove the neighboring shutdown contract before changing the destroy work pointer: +119b0 and +1c08c are both formed. Existing bp_root.c:290 passes an extra arg despite bp_res.h:35 void(void).|
|POSEh|16|Resolve 0x64 position vs 0x70 generic records and vector links, camera setters and two static exports. gc_pose.c:554,627,640 still feeds a wide record. Require size/offset, call-edge and liveness proof.|
|C23h|2|No overlapping alias for &resultCount. Establish a shared +c8 subrecord through every BtlAction reader/writer and twin, especially signedness at +d0. Recompute closure after layout work.|
|TRACKh|7|Retype current/material list paths only after resolving blend and creation boundaries. mdlManager.c:98,1340 sends five operands to four-formal mdlFile.c:2657; see defuse:20. Keep shared table payloads opaque meanwhile.|
|ATTACH|9|Require one list representation, handle/resource indirection and owner flow through AfPackCreate and header-word read. int*/u32* and opaque attachment prefixes are not interchangeable proof. Serialize with TRACK.|
|C34h|13|Thirteen memset destinations: prove four allocation results remain typed through escapes and nine vertex clears keep original count times 12. No u32 casts or field-size changes.|
|C40|1|Use Resrc* and one shared u16 id; require one andi at 0039ebb8 and moves to lookup and destroy, no additional masks. Existing measured narrowing problem is not solved by a Clang pass.|
|C42|1|Prove minorId range, compare 001f4834–40 (zero, lw a1, zero, jal); signed prototype has recorded order drift. Resolve bpe_main and br_root unsigned named forwards too.|
|TIME|2|Wrappers forward live a0 unmodified at 002bfc58/78. Prove char/u8 end-to-end through btlMain suppliers and no inserted extension; btlEffect.c:98–103 measured nd19 for paused.|
|RWABI|30|Reconcile callbacks and every named declaration before sharing a header. RpAtomic tag/type must be visible in eff_afpack and bpe_main. Preserve both thunk PCs, do not adopt their generic vendor stub signatures.|
|C43|1|An 8-byte material prefix does not prove the full allocation. Trace resource lifetime/owner and texture pointer, preserve array stride. Coordinate with RWABI.|
|C44|4|No binding. Keep both forwards including h_cutin part. Verify thunk, underlying image/brush ownership and success/failure return semantics, not just a jump.|
|MATRIX|7|Unresolved name collision. Keep scale and multiply together; aligned RwMatrix and three-float scale must survive the common primitive buffer. Resolve both guest entries before any rename.|
|C46|18|Prove vertex stride 0x24 and full position/color/normal/UV layout for all three producers. Keep u16 count narrowing and nullable pointer result. Both Fcl and panel owner review needed.|
|C47|6|Recover glyph pointer producer and scan base/cursor first. Keep byte counts 0x20/54/20, unsigned size outside five signed views, and all three caller roots together.|
|C49|10|After FMT. Two-byte glyph copy into aligned storage, preserve zero-fill and char[18] buffers through insertion. Do not turn numeric u16 into a string pointer or alter alignment.|

## Orpheus references

`git grep -w -n -I` against Orpheus `origin/main` at `79c3f3b9ee8d`, excluding parked, p4 and the decomp mirror. Searched 179 old FUN_/func_ spellings plus the old light getter. 48 had hits; all unlisted spellings had none. Only rows marked **applied** need review for this repin. A text replacement keyed on a removed spelling can stop firing; do not reintroduce the old ABI. Overrides, reports and docs can be historical references rather than live dependencies. No Orpheus files changed.

|Group|Status|Old spelling|File:line|
|---|---|---|---|
|P01|not applied|`FUN_001005b0`|`config/mirror_fixes_late.txt:8`; `docs/p3/M3-REPORT.md:379`|
|SOUND|applied|`FUN_0010a720`|`config/port0_views.tsv:14`|
|SOUND|applied|`FUN_0010a770`|`config/port0_views.tsv:15`|
|CAMP|applied|`FUN_00129b30`|`config/mirror_fixes_late.txt:91,94`; `docs/p3/bug-classes.md:82`|
|CAMP|applied|`FUN_0012a560`|`config/mirror_fixes_late.txt:92,95`|
|CAMP|applied|`FUN_0012ac60`|`config/mirror_fixes_late.txt:93,96,97`|
|C03|applied|`FUN_0016c470`|`docs/p3/bug-classes.md:873`|
|C06|not applied|`FUN_0016dd40`|`config/port0_views.tsv:94,98`|
|ITF|applied|`FUN_00194c50`|`config/port0_views.tsv:99`|
|C11|applied|`FUN_0019d400`|`config/port0_views.tsv:95`|
|C14a|applied|`FUN_001acc30`|`config/mirror_fixes_late.txt:121`|
|C15|not applied|`FUN_001feea0`|`config/port0_views.tsv:7`|
|DARK|applied|`FUN_0029a1d0`|`config/mirror_fixes_late.txt:65,66,67`|
|DARK|applied|`FUN_002a38f0`|`config/mirror_fixes_late.txt:72`|
|C26|applied|`FUN_002a7830`|`config/mirror_fixes_late.txt:68`; `docs/p3/bug-classes.md:88`|
|C34a|applied|`FUN_00318b10`|`config/mirror_fixes_late.txt:71`|
|GIZMO|applied|`FUN_00358a30`|`config/mirror_fixes_late.txt:98,99`|
|ITF|applied|`FUN_0035ad80`|`config/port0_views.tsv:100`|
|P04|applied|`FUN_0038a260`|`config/mirror_fixes_late.txt:183,184,185,186`; `docs/decomp_followups.md:645`; `docs/p3/bug-classes.md:170,175,178`|
|RESET|applied|`FUN_0039f2a0`|`config/mirror_fixes_late.txt:10,11`|
|RESET|applied|`FUN_0039f350`|`config/mirror_fixes_late.txt:9,11`; `docs/p3/M3-REPORT.md:435`; `tools/p3/audit_arity.py:5`; `tools/p3/call_arity_audit.py:5`|
|C37|not applied|`FUN_003a3060`|`config/port0_views.tsv:26,108`|
|C03|applied|`FUN_004311f0`|`config/mirror_fixes_late.txt:60`; `docs/p3/M3-REPORT.md:410`|
|C18|not applied|`FUN_004bdde0`|`UPSTREAM.md:26`; `config/mirror_fixes_late.txt:104,105,106`|
|C09c|not applied|`FUN_004c31b0`|`config/mirror_fixes_late.txt:181,182`; `docs/decomp_followups.md:637,650`; `docs/p3/bug-classes.md:151,152,153,171,178`; `tools/p3/audit_callview.py:146`; `tools/p3/callshape.py:9,532,540,559`; `tools/p3/check_abi.py:14`|
|C27a|applied|`FUN_004c6b20`|`config/mirror_fixes_late.txt:174`; `docs/p3/RWCLEAN.md:237`; `docs/p3/bug-classes.md:845`|
|C47|not applied|`FUN_00521250`|`config/port0_views.tsv:93,96`; `overrides/003b3f90.c:23`; `tools/p3/audit_bounds.py:344`|
|FMT|applied|`FUN_005225a8`|`config/port0_views.tsv:118`; `tools/p3/check_abi.py:120`|
|FMT|applied|`FUN_00523ac8`|`tools/p3/audit_arity.py:50`; `tools/p3/check_abi.py:120`|
|FMT|applied|`FUN_00524388`|`config/vendor_decls.txt:12`|
|C49|not applied|`FUN_00524828`|`config/vendor_decls.txt:10`|
|P04|applied|`FUN_0052e9a0`|`config/mirror_fixes_late.txt:114`|
|C34a|applied|`FUN_0052ea00`|`docs/p3/M3-REPORT.md:428`; `docs/p3/bug-classes.md:290,592`|
|P04|applied|`FUN_00530da0`|`config/mirror_fixes_late.txt:115,117,118,123,125,127`; `docs/p3/M3-REPORT.md:504`; `docs/p3/bug-classes.md:86,100`|
|P04|applied|`FUN_005318a0`|`config/mirror_fixes_late.txt:116`|
|C04|applied|`SceneDraw_GetLightMatrixA`|`tools/mipsdiff/sigs.txt:2029`; `tools/p3/data/twinmap.tsv:810`|
|ATTACH|not applied|`func_0031dda0`|`config/mirror_fixes.txt:19`|
|C42|not applied|`func_003c7c20`|`UPSTREAM.md:32`|
|TIME|not applied|`func_0045a430`|`UPSTREAM.md:31`; `config/mirror_fixes_late.txt:69`|
|TIME|not applied|`func_0045af70`|`UPSTREAM.md:31`|
|RWABI|not applied|`func_00492d10`|`overrides/004af940.c:8`; `overrides/004affe0.c:9`|
|C43|not applied|`func_00494d50`|`overrides/00474260.c:19`; `overrides/00490050.c:11`; `overrides/00494cc0.c:4,8`; `overrides/004a6630.c:11`; `overrides/004ace80.c:11`|
|C44|not applied|`func_004ace70`|`overrides/004a6ce0.c:11`; `overrides/004af9d0.c:14`|
|RWABI|not applied|`func_004c2fb0`|`overrides/0046b060.c:9,12`; `overrides/004c19f0.c:10`|
|C45|applied|`func_004c3880`|`overrides/004aa620.c:7`; `overrides/004b8920.c:4,9`; `overrides/004b8b10.c:7,9`|
|C46|not applied|`func_004f1ed0`|`overrides/004a6eb0.c:14`; `tools/p3/data/override_map.tsv:468`|
|FMT|applied|`func_00524388`|`config/mirror_fixes.txt:3`; `include/p4pc/libc_rename.h:25`; `include/p4pc/ps2_libc.h:42`; `overrides/004bf880.c:5,7`; `src/cri/adx_init.c:52,88,89`; `src/cri/ahx.c:24,816`; `src/cri/aixp.c:36,391`; `src/platform/ee_bytes.c:123`|
|C53|applied|`func_0052ea18`|`docs/p3/bug-classes.md:292`; `include/p4pc/libc_rename.h:86`; `overrides/0052ea18.c:10`|

## Gates

Full epyc verification versus green 595: **14,049 rows, zero status, size, window, compiler, normalized-diff, first-difference or relocation-field changes**. 69,219 direct relocation slots, first-party 8,238 MATCH / 7 NONMATCHING. The only definition-name change was `001a07f0`.

Final checks on the merged batch, 23:41–00:05 EST, 11–12 Dec 2026:

| Gate | Result |
|---|---|
| `configure.py --force-split`, `ninja -j4`, link report, progress check | Both SHA-1 checks OK: loadable `9203646d9aa48ff24eb4ba4b328b02df468a9483`, executable `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb`. 258/258 objects, 9,396 C / 3,797 retail, same 3 vendor demotions; progress consistent. |
| Relocations, literals, data | 55,591 resolved, zero wrong targets, two unresolved skips also present on clean 595. No literal mismatches or unmarked strings; 367 tables checked, zero problems. |
| `ninja protos protonames lint defuse returns` | Passed. 190 conflicting functions / 262 sites after lowering; undeclared calls 100 → 86. Zero new parameter disagreements or return findings, no def-use conflict or stale entry; 581 files linted clean. |
| `ninja plausibility` (all flags including `--argcast`) | Zero new findings or grandfathered claims. First pass exposed six stale argument-cast exceptions; retired in `3027fe6a`, then clean. Relative to 595: 12 argument-cast, 3 laundering, 4 def-use, 6 duplicate-name and 4 twin allowances removed. No retail-view change. |
| Name, truth, provisional, enum rules | No unsourced names or new truth findings. P4 checkout absent on epyc, so P4 body/weak checks skipped. All ledger/tag checks pass. `enum_sites.py --check` clean. |
| Readability, EOL, pytest | Fresh two-arm `--gate` passed after the isolated corrections below (`ddbbfda2`, `375cbc63f6`). 108 files, zero EOL problems. 1,629 tests passed, 4 skipped, 12 subtests passed. |

For train 597: preserve the three rekeyed anonymous member identities and apply the visibility deltas below before lowering with `--update --write-docs`. Do not replace the merged baseline wholesale with this batch's copy. The unit deltas are in `375cbc63f6`; the corresponding area deltas are:

* `magic_site`: (top) +2, Battle +9, Event +2, Graphics/Model +3, Kosaka +3, Kosaka/Field +3.
* `magic_key`: (top) +4, Event −2, Kosaka/Field −2. Battle nets to zero (packet −1, camera +1).
* `untyped_decl`: Battle +1, Camp +2, Graphics/Effect −2.

## Census visibility correction (not a source edit)

Fresh two-arm censuses: clean archive of green 595 vs the batch merged with that exact commit. Only `magic_site` (16,038 → 16,060), `magic_key` (1,227 → 1,227, distribution changed) and `untyped_decl` (479 → 480) are adjusted here, using the measured deltas, not replacing unrelated counts. No new exemption or unreviewed constant. Other ratcheted totals and areas did not rise. `fn_ph_refs` fell **1,712 → 1,396** (316 net); placeholder/unnamed prototype parameters fell 75 → 57 and 58 → 35. General lowering and generated docs belong to the integration train.

* P04: `A:@0038a260:0` 14 → 17. The preview's old (depth,x,y) becomes (x,y,depth). The three x sites came from :1; the y sites move from :2 (3 → 0) to :1 (17 → 17). No new coordinate or magic site. The text panel begins at 36.0f. The remaining numeric values are for review, not accepted as exceptions.
* SOUND: the first six loads below are `A:@001024a0:0` (6). The five stream starts now expose `A:@0010a770:1` (3), `:3` (5) and `:4` (3). Dropping pointer carriers and joining named calls makes the integer slots reach the three-site threshold. C11: two assert line numbers join `A:@0019d400:2` (4 → 6). DARK: `A:@002a38f0:0` exposes the three state IDs, not the restored resetPose operand. These account for all +22 sites. Five newly counted keys are offset by dropping preview :2 and consolidating four separate spelling-based keys (`FUN_0017e480:1/:3`, `FUN_002dd690:0`, `FUN_0038a260:1`) into named calls. No other magic identity changed after the separate anonymous-field rekey: `y_misc_internal.h` 346/301/295 → 348/303/297, unchanged owners and 10/4/9 sites; `--rekey` proved the same multiset of 2,569 rows.

Compared the ASCII literal tokens byte-for-byte, with multiplicity, in the following physical LF lines. Argument order or casts changed, not these tokens. The MATCH and relocation checks above separately cover their compiled values.

|File|595 → batch|Literal tokens|
|---|---|---|
|`src/Event/mt_misc.c`|1074 → 1071|`0x24,0x48,7.0f`|
|`src/Event/mt_misc.c`|1079 → 1076|`0x24,0x54,7.0f`|
|`src/Event/mt_misc.c`|1081 → 1078|`0x24,0x60,7.0f`|
|`src/Battle/btlSupport.c`|1235 → 1232|`3`|
|`src/Battle/btlSupport.c`|1240 → 1237|`3`|
|`src/Battle/btlSupport.c`|1246 → 1243|`4`|
|`src/Battle/btlSupport.c`|1251 → 1248|`4`|
|`src/Battle/btlSupport.c`|1256 → 1253|`5`|
|`src/Battle/btlSupport.c`|1261 → 1258|`5`|
|`src/Battle/btlSupport.c`|3931 → 3928|`4,0x1c2`|
|`src/Battle/btlVoice.c`|438 → 431|`2`|
|`src/Event/mt_evtMain.c`|7001 → 6997|`2,2`|
|`src/Kosaka/Field/k_event.c`|2505 → 2502|`2,2,0x1ea`|
|`src/Kosaka/k_data.c`|139 → 136|`6,2,0x1ea`|
|`src/_frFont.c`|452 → 452|`0x63f`|
|`src/_frFont.c`|542 → 542|`0x743`|
|`src/Graphics/Model/mdlEffect.c`|27717 → 27702|`0x25`|
|`src/Graphics/Model/mdlEffect.c`|27720 → 27705|`0x26`|
|`src/Graphics/Model/mdlEffect.c`|27724 → 27709|`0x27`|

Three already counted `P:` body views acquired a second `P*:` (all typed callers agree). Those parameters remain opaque under the review. The bodies including signatures through the closing brace are byte-identical; SHA-256 prefixes below. The new findings cover 116, 2 and 4 calls respectively. Two untyped trail-field findings in `include/Graphics/Effect/eff_afterTypes.h` disappeared under C45, so the net total is +1. No other `untyped_decl` unit changed.

|File and line|Additional caller finding|Body SHA-256 prefix|
|---|---|---|
|`src/Battle/btlCamera.c` 902 → 900|`P*:btlCameraLookAtQuat:0`|`03dea015046d713b`|
|`src/Camp/_h_camp_status.c` 2373 → 2373|`P*:h_campStatusDrawEntering:2`|`72cae6b57056be1b`|
|`src/Camp/_h_camp_status.c` 2492 → 2492|`P*:h_campStatusDrawSteady:2`|`9f07065f5126694a`|

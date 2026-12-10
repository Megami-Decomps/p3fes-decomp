# Recovery inventory 62: w6-sys: the reviewed readability-wave-6 names, fields, types and header comments for the platform layer (CDVD cache / pad / sound / Sofdec loader / memory card / heap / kwln / fmGslCont)

from `p3fes-complete` `2468e993c9` =; `p3fes-complete` `91e06b6d5a` =, enums-5, was merged before the final gates: see "The merge"). Input: <worktree>
(w6rev-sys's final answer on the batch's proposals: 8 data rows D01, F01-F05 = 47 field / type rows, 72 function names in G01-G10 with 46 parameter rows, T01 4 type rows, C01 90 comments, R01 99 ledger rows) and `w6rev-sys.tsv` (reasons),
`W6REV-sys-HSNDINIT-NOTE.md`. One commit per group in the list's order (D01, F01-F05, G01-G10, T01, the merge, C01, R01); nothing is merged into `p3fes-complete` or published. The units were verified, and the gates ran, on epyc (`~/p3decomp/w6s`,
podman image `localhost/p3decomp-ci`; scripts, plans and logs in <worktree>). Edits happened in the worktree; the field scanner and every verify ran on epyc.

| kind | rows in the list | applied |
| --- | ---: | ---: |
| D01 data names | 8 | **8** (7 as listed + `sSfdCueTable` in h_sndcom.c only: see "Differences") |
| F01 `HPad` split + 2 renames (`released` -> `previousPressed`, `justReleased` -> `justPressedRepeat`) | 3 | **3**: 985 readers in 49 files, one commit |
| F02 `vfreq` (`KwlnVideoMode.aspect`, `HsndInitParams.outputLevel`) | 2 | **2** |
| F03 `HsndSlotWork` (9) + `HSfdDecodeSlot` (6, in all four definitions) | 15 | **15** |
| F04 `HSfdAsyncEntry` `texture` / `clump` / `textureDictionary` (4 definitions) + 2 type rows (`source` -> `RwStream*`, `HmallocLoadWork.resourceA / resourceB` -> `HCdvd*`) | 3 + 2 | **3 + 2** |
| F05 `HCdvdFileContext` / `HCdvdStreamContext` callback slots (9 each, both structs) | 9 | **9** (18 member renames) |
| G01-G10 function names (h_cdvd 8, h_chrdsp 2, h_snd 11, h_sfdply 8, h_sndcom 9, h_memcard 9, h_malloc 9, h_fileSetup 3, kwln 6, fmGslCont 7) | 72 | **72** |
| parameter / local rows | 46 | **46** (107 pairs; identity pairs are no-ops) |
| T01 type rows | 4 | **3 applied, 1 not as written** (see "Differences") |
| C01 header comments | 90 | **73 added**, 17 skipped (a description already there; below) |
| R01 ledger rows | 99 | **99** (+ 72 new function names + 4 data names: 175 lines) |
| medium / low rows, enums, `H_SfdPlay_CreateTaskNoCamera` | - | not applied, by instruction |

Class of the new `config/name_sources.txt` lines: `inferred` (72 functions + 4 registered data names; the review's reason text, the process words dropped, the placeholders respelled with the final names). None is `p4-twin` (the gs* helpers carry P4 spellings, but
the class rule wants a twin pair in `grandfathered_twins.json`, and there is none). `config/name_reviewed.txt` got 175 `right ... w6rev-sys` lines.

## Commits

| commit | group | what |
| --- | --- | --- |
| `2a3b214d9d` | D01 | 8 data names; the four externs (`sSndBankFilePaths`, `sAsyncWorkerStack`, `sNewCycleCarryOverFlagIds`, `sInitialPersonaIdsJourney`) registered in `config/symbols_recovered.txt` and `name_sources.txt`, the four statics renamed in place |
| `58a914063b` | F01 | `HPad.btn[2]` -> `HPadButtons btn` + `HPadVirtualButtons virtualBtn`, 985 reader sites rewritten mechanically, `HPAD_CHKBTN_RELEASED` -> `HPAD_CHKBTN_PREVPRESSED` (no users), sizeof checks for the three structs, `docs/matching-levers.md`, the three `name_sources` reasons and `tools/enum_sites.py`'s `ands` list follow |
| `1e3604819a` | F02 | `vfreq` in `KwlnVideoMode` and `HsndInitParams` |
| `3425ee9975` | F03 | bank slot fields |
| `2e317e6362` | F04 | async entry fields and types |
| `c8b235a64c` | F05 | RtFileSystem slot names |
| `aa701ba5b5` .. `194ce7101e` | G01-G10 | one commit per unit file |
| `2f8bb7dfb3`, `bc757b6df3` | T01 | `MemcardSlotTable*` + `animationParam`; `HsndInitParams` 0x20 (its own commit, as the review note asked) |
| `b6c04e6043` | merge | (enums-5) |
| `724f962d05` | C01 | 73 header comments |
| `aaed3241f9` | R01 | 175 ledger lines |
| `cac86678c5`, `c3c91af226`, `fd5e63aac4`, `04209dc9d2` | gate fixes | `proto_conflicts` / `readability` / `plausibility --argcast` after the merge (below): `gsUploadRasterTiles` declared once, 140 literal pad masks named, the readability baseline lowered, the argcast allowlist respelled |
| (this commit) | notes | `docs/notes/recovery-inventory-62.md` |

## Differences from the list, skips, and what the checks made me do

1. **`sSfdCueTable` (D01) is renamed in h_sndcom.c only; h_sfdply.c keeps `sSfdCueTable[8]`.** The row keys the name to 0x833650 and says the h_sfdply.c copy "declares [8]" and should be 16. The two statics are different objects:
   h_sndcom.c's table (already `[16]` since bounds-1, `d6c544bc0`) is at 0x833650 (<worktree> 833600 833a00`: the lookups at 0x10dae0 / 0x10dbf4, then `sSfdDecodeSlots` at 0x833710), the h_sfdply.c copy is the buffer at 0x8338b0
   that the function at 0x10cac0 (the sound-bank init) hands to `func_0051d5b0((u32)sSfdCueTable, 0x20, 0)` (referenced by that one function only; the bounds-1 notes call it "a different object"). 0x8338b0 + 16 * 12 would run into 0x8339b0, where
   other units' code references 0x83394e.., so `[16]` there would claim bytes the retail layout gives to other objects. Renaming it `sSndCueTable` would claim it is the cue table: not done. `config/argcast_allowlist.txt` keeps its `(u32)sSfdCueTable`
   line for 0010cac0. (Orpheus `config/port_symbols_statics.txt` is keyed by name: nothing to change there for this one.)
2. **T01 `HsndInitParams / KwlnVideoMode -> MWSFD_INIT_PRM` is not applied as the vendor type.** `src/cri/re4/mwsfd.h` is a vendor-tree header (it includes the re4 `cri_xpt.h` / `sj.h` / `sfx.h`) and no game unit includes anything from `src/cri/`; I did not try it. Instead `HsndInitParams`
   was **extended to the retail record's 0x20 bytes with a zero tail** (`u8 unk_10[0x10]`) in its own commit (`bc757b6df3`): `h_snd.c` stays MATCH (29 functions, no difference to, `reloc_audit` clean). `KwlnVideoMode` already was 0x20. Both comments name
   `MWSFD_INIT_PRM`. The W6REV-sys-HSNDINIT-NOTE finding (16-byte struct, the CRI call reads 32) is therefore closed on the decomp side.
3. **T01 `hsfdAsyncRequest` prototype**: applied as `source` -> `RwStream*` (F04, in the four `HSfdAsyncEntry` copies, `include/h_sfd_async.h`, the definition) and the ninth parameter named `animationParam` (T01 commit). Not applied: `HSfdAsyncKind kind` (the
   enum is the enums batch's, not in the tree yet: `kind` stays `s32`) and `u32 requestFlags` (the field and the parameter are `s32` in four copies: a width / signedness change in a MATCH argument list is E.6 territory and was not measured). The parameter names
   in the prototype are the G04 row's (`resourceName`, `sourceStream`), not the T01 text's (`name`, `source`): the two rows disagree and the G04 pair is the one the list says to apply.
4. **F04 `source` -> `RwStream*` needed four extern fixes in h_sfdply.c**: `func_00490050`, `RpClumpStreamRead`, `func_00464540`, `RwTexDictionaryStreamRead` were declared `(const char* path)` locally although every call passes `entry->source`; they now take `RwStream*`
   (the vendor prototype of `RpClumpStreamRead` in `rwResourceStream.h` already does). Without it the unit does not compile. MATCH unchanged in all four copies.
5. **F04 `HmallocLoadWork.resourceA / resourceB` retype** also removed the eight `(HCdvd*)work->resourceX` casts in h_malloc.c and added `#include "h_cdvd.h"` to `include/Kernel/h_malloc.h`.
6. **The F01 mechanics** (one commit, scripted: <worktree>): every `btn[0].X` / `btn[1].X` of `src/` and `include/` by regex (all 985 occurrences have a constant index and the member access directly behind it; no `btn[i]`, no `&btn[1]`, no `btn` as a value), checked by
   epyc: 59 units / 4,899 functions, no status, `normalized_diff`, object size or window difference. `HPadVirtualButtons` is `{u16 unused; u16 pressed; u16 justPressed; u16 justPressedRepeat}` at 0x14, `virtualPreviousPressed` (0x1c) keeps its name, the three structs have `sizeof` checks (8, 8, 0x36).
   `HPAD_CHKBTN_RELEASED` (0 users) became `HPAD_CHKBTN_PREVPRESSED` instead of being deleted. The 7 mentions in `docs/notes/` are history and stay.
7. **`HSfdDecodeSlot` / `HSfdAsyncEntry` are still four copies** each (h_sfdply.c, h_sndcom.c, h_perefect2.c, `h_uttmx_types.h` resp. uttmx.c): all four were renamed in one scan. I did not unify them into one header: the four are not identical (`h_sfdply.c`'s `HSfdAsyncEntry` types `clump` as `RpClump*` and has no `padding1D8`; the other three have it and type `clump` `void*`), so a unification is a layout / MATCH job of its own, not a naming one.
8. **`HSfdDecodeSlot.inputSize / intermediateSize / outputSize` keep their names** next to `hdAddress / bdAddress / sqAddress` (the list renames the addresses only), and `H_Snd_LoadBankFromMemory`'s `data0Size / data1Size / data2Size` stay (the pairs of the row are `data0 = hdData` ... only).
9. **Parameter rows**: renamed in the definition's extent (marker to the next marker, code tokens only, never a member access) and in every prototype of the function (declaration lines ending in `;`, <worktree>). The rows `cardMode / cardCode / cardError` of the memory card step
   functions are locals, not parameters (the functions take `void`); `hmallocApplyCarryOverImport`'s `stats / personas` and `kwlnResetGameDataForNewCycle`'s `initialPersona / initialAuxValue` are locals too. No collision with an existing name in any extent. The
   prototype in `include/itfMesFrame.h` spells `fmGslContScaleColors`'s source pointer `table`; only `out` -> `dst` could be applied there (the definition's `in` -> `src` has no counterpart in that prototype).
10. **Reasons**: the review's note column with the process words dropped ("own read:", "Raised medium -> high ...", "My parse of the call text ...", reviewer-of-reviewer remarks), `func_` / `FUN_` placeholders respelled with their final names or a bare `0xADDR`
    (<worktree>). Two reasons were shortened by hand-written replacements (the `SaveStep` P4 remarks of `H_Memcard_StepSave` / `StepLoad`).
11. **C01**: added above the `// FUN_` marker (below pragma lines) by <worktree> (118 columns, the file's own EOL, placeholders and renamed names respelled). A function that already has a description is skipped: 15 with text on the marker line
    (`H_Cdvd_ArchiveGetFile`, `H_Memcard_PollCommand` / `StepLoad` / `StepBootAreaCheck` / `StepSlotAreaCheck`, nine `kwlnTask.c` functions, `kwlnInitSubsystems`), 2 under a longer note (`H_Cdvd_CreateHddFileSystem`: the rtFSInitError pool note; 0x10e630, still `func_0010e630`: its measured notes). 13
    functions sit under a measured / lever note and got the comment below it. The reviewer's CORRECTED text of `H_Cdvd_StreamSeek` (modes 1 / 2 / 3 = begin / current / end) is the one applied.
12. **Statics**: `hmallocApplyCarryOverImport`, `hmallocCmdStartCarryOverImport` / `PollCarryOverImport` and the eight `gs*` packet helpers are `static` (definition + forward declaration only; `statics.py` found no other file spelling the new name); `gsUploadRasterTiles` is external
    (its only caller is the movie task in h_sfdply.c, spelled through the extern, which was renamed with it).

## The merge

`p3fes-complete` `91e06b6d5a` (enums-5) conflicted in `src/_frFont.c`, `src/mc.c`, `src/nmCmdList.c`, `src/Camp/_h_camp_fr_status.c`, `src/Camp/_h_camp_system.c`: every hunk was a line that enums-5 changed to an enum constant and this batch changed to a new
name (`func_0010a500` -> `H_Snd_IsChannelPlaying`, `func_00190cb0` -> `H_Memcard_BeginSlotScan`, the `btn[0]` / `btn[1]` split on the same line). Resolution: the enums side with this batch's names re-applied (<worktree>); a sweep for leftover
`btn[N].x` and placeholder spellings of the 72 renamed addresses found one more (a comment in `include/itfMesIds.h` quoting `FUN_003b4b40`, now `fmGslContDrawGouraudQuad`). The merge was verified before anything else was added: full verify at the merge commit vs
`merged567.json`: 14,049 rows, status differences 0, `normalized_diff` / `object_size` / `window` differences 0, COMPILE_ERROR 0.

## What the first gate run made me do (more commits after the merge)

The first full gate run on the merged tip (`aaed3241f9`) failed four gates (`proto_conflicts`, `readability`, `plausibility --argcast` and its pytest twin; `gen_game_ids` needs the ISO); everything else passed. The fixes are in their own commits.

1. **`proto_conflicts --gate` (and `tests/test_proto_conflicts.py`)**: two findings, both a side effect of renaming. (a) `config/retail_view_allowlist.txt:38` is keyed on the declaration *text* of `H_SndCom_PlayCue` in h_snd.c; the G05 parameter rows
   (`bank` / `cue` -> `bankSlot` / `cueSlot`) changed that text, so the line went stale and the gate saw the two h_snd.c declarations as disagreeing with the definition: the line now carries the new parameter names. (b) `gsUploadRasterTiles`: the rename joined the
   `extern void func_00191d70(void* raster, void* pixels, ...)` of h_sfdply.c with the definition `hmallocPrepareTilePacket(u32 source, u32 owner, ...)`, two spellings that had never met; `proto_conflicts_baseline.txt` may only shrink, so a line cannot be added. The
   declarations now agree: `gsUploadRasterTiles(RwRaster* raster, void* pixels, s32 columns, s32 rows)` (the raster type of the P4 twin, `RpSkyTexGetTex0` takes the `RwRaster*` too; the image stays a pointer through `gsBuildTextureUploadFixedStride` and
   `gsBuildTextureUploadPacket`, whose one integer use, `source = (u32)pixels + ...`, is a statement cast). My first form had `u32 pixels` (the P4 spelling) and a `(u32)sSfdFrameImage` cast at the call: `plausibility_audit --argcast` flags that cast, and
   `argcast_allowlist.txt` may only shrink, so the pointer form won. MATCH unchanged (h_malloc.c and h_sfdply.c, no difference).
2. **`ninja readability`**: `field_unk_untouched` 1,492 > 1,491 (the `unk_10` tail of the extended `HsndInitParams`: renamed `pad10`, padding is reported, not ratcheted) and `magic_key` 1,566 > 1,564, `area Battle` and `area Main/Battle/Cmd`. The second one is
   inherent to F01: splitting `HPadButtons.released / justReleased` into a real and a virtual view turns the 30 literal-mask readers of the virtual set (`virtualBtn.justPressedRepeat & 0x2000` ...) into three new magic-number keys (`HPadVirtualButtons.pressed /
   justPressed / justPressedRepeat`). The fix is to name the masks: first the 30 virtual sites in 8 files (`HPAD_BTN_*`, new `HPAD_BTN_DIRECTIONS` = 0xf000 in h_pad.h), which moved two *real-set* keys from the Battle area to the Event area (a key is attributed to the first
   file that writes it: `btlEffect.c` lost its last literal sites), so the Event area rose by 2; then the remaining 110 single-bit literal masks of `btn.pressed / justPressed / justPressedRepeat` in 12 more files (`mt_evtMain.c`, `mt_evtMenu.c`, `k_event.c`,
   `k_sceneDraw.c`, ...). `0xF0` in h_pad.c and `0x9FF` in h_sfdply.c have no name and stay. `HPAD_BTN_*` are the h_pad.h macros (`SCE_PAD*`, constant-folded): 716 functions of the touched units verified, no difference. Then `readability.py --update --write-docs`
   lowered the baseline (12 totals fell: `fn_placeholder` 2,298 -> 2,245, `fn_ph_refs` 8,922 -> 8,621, `magic_key` 1,564 -> 1,560, `magic_site` 23,428 -> 23,254, `param_ph_def` 54 -> 45, `fn_nocomment` 828 -> 755, `prov_upstream_unreviewed` 1,175 -> 1,069, ...).
   The enums batch owns constant tables: a later `hpad` mask pass will find these sites already named.
3. **`plausibility_audit --argcast`**: six functions flagged as new MATCH claims because `config/argcast_allowlist.txt` is keyed on the cast text as written (`(u32*)(packetOut+0x10)`, `(void*)archive`, `(u32*)&cardCode`, `(u32)slot->entry->resultH`,
   `(void*)sSfdDecodeSlots[index].completion` ...) and the G01 / G05 / G06 / G07 parameter rows changed those spellings: 13 lines respelled with the new parameter names (no cast added, none removed). `rename.py` rewrites the config lists for function names, not for parameter names.
4. `gen_game_ids.py --check` stops at the missing ISO inside the epyc container (`FileNotFoundError ... Persona 3 FES (USA).iso`, as in the other batches); **rc 0 on this PC**, which has the disc.

## Orpheus references

`git grep` of every old name in Orpheus `origin/main` (`a72f4e5`, `parked/p4` and the decomp submodule excluded; <worktree>, output in <worktree>): the 26 old spellings (module-address names, the `hmalloc*` helpers,
the seven statics / externs) and the `func_` / `FUN_` placeholder spellings of the 72 renamed addresses.

| where | what |
| --- | --- |
| `config/port_symbols_statics.txt:28,106,109` | **the statics are placed by name**: `sClearColorAlt` (now `sFieldBaseClearColor`), `sMemcardFile` (`sMemcardSlot`), `sMemcardMode` (`sMemcardFileKind`): the rows must follow at the next pin bump |
| `config/bounds_ledger.tsv:53`, `docs/p3/bug-classes.md:318` | `D_005D53A0` (now `sSndBankFilePaths`) |
| `config/mirror_fixes_late.txt:191,192`; `overrides/00197fe0.c:2` | `kwln00198010` (now `kwlnInitSubsystems`); the override file's name is the address, its comment spells the old name |
| `tools/p3/data/twinmap.tsv` (121 rows), `tools/p3/data/override_map.tsv:29` | module-address / `hmalloc*` spellings of the renamed functions (`H_Cdvd_001007f0`, `H_Snd_00109180`, `H_Snd_FUN_*`, `hmallocPrepareTilePacket` .. `hmallocWriteSolid`, `hmallocStartController`); `overrides/00191d70.c` already carries `gsUploadRasterTiles` |
| `docs/p3/bug-classes.md:482,557` | `H_Snd_FUN_00109ae0`, `hmallocApplyInputTable` |
| placeholder spellings (32 hits in 14 files): `UPSTREAM.md`, `config/abi_ledger.tsv`, `config/bounds_ledger.tsv`, `config/mirror_fixes_late.txt`, `config/port_symbols_manual.txt` (`func_0010cdd0`, `func_0010da70`, `func_0010db60`), `docs/` (`decomp_followups.md`, `p3/M2-REPORT.md`, `M3-REPORT.md`, `ORACLE.md`, `bug-classes.md`), `src/render/p4gl_atomic.c` (`func_00198580`), `tools/p3/data/override_map.tsv`, `tools/p3/saveimport.py` (`func_00190cd0`) | a refresh of those tables and docs at the pin bump would have to follow |

No old field spelling (`->btn[`, `.btn[`, `justReleased`, `callbackNN`, `param1` / `param2` / `callbackMode`, `outputLevel`, `result0 / resultC / result4`) occurs in Orpheus code, so the F01 split and the HPad renames need nothing on the port side. I did not check how
Orpheus uses the names (labels or keys); the hits above are what a refresh would touch.

## Open items for the next batches

* `HSfdAsyncKind` (enums batch): the `kind` argument of `hsfdAsyncRequest` and `HSfdAsyncEntry.kind` are still `s32`.
* The four copies of `HSfdDecodeSlot` / `HSfdAsyncEntry` are one record: unify them in one header (a layout / MATCH job: the copies differ in `clump`'s type and in a trailing `padding1D8`).
* `sSfdDecodePaths` (h_sndcom.c) is a dead static copy of the `sSndBankFilePaths` data (same retail address, never referenced); the code reaches the data through the extern.
* The h_sfdply.c `sSfdCueTable[8]` (0x8338b0, a 0x20-byte-stride work buffer for `func_0051d5b0`) is not a cue table: its name and size want a measured look when the sound-bank init (0x10cac0) moves to its unit.
* `src/cri/re4/mwsfd.h`'s `MWSFD_INIT_PRM` could replace `HsndInitParams` and `KwlnVideoMode` once a game-side include of that vendor header is possible.

## Gates (epyc, `~/p3decomp/w6s`, container `localhost/p3decomp-ci`, tip `04209dc9d2` before this notes commit; baseline `merged567.json` =)

| gate | result |
| --- | --- |
| full `tools/verify.py` vs the baseline report (by address) | 14,049 rows both sides; first-party 8,245: MATCH 8,238, NONMATCHING 7; COMPILE_ERROR 0; **status differences 0, `normalized_diff` / `object_size` / `window` differences 0** (also run on the bare merge commit `b6c04e6043`: the same) |
| `reloc_audit --gate` | rc 0, "0 functions reference at least one call target that is not the address retail calls" |
| `name_audit --gate`, `name_truth --gate`, `name_dupes --gate` | rc 0 each; "no finding beyond the baseline (16 on the debt list)", "every registered address has one name" |
| `return_audit --gate`, `defuse_check --gate` | rc 0 ("2,907 finding(s) ... 0 new"; "conflicts: 0 / sites: 0 / allowed: 33 / stale: 0") |
| `ninja protos lint literals data reloc defuse` | rc 0 (`decomp_lint`: 565 files, 0 findings) |
| `proto_conflicts --gate --lint` | rc 0 |
| `eol_check` vs `91e06b6d5a` | 108 changed files, 0 with a wrong line ending |
| `plausibility_audit --gate` with `--callcast --unions --unions2 --puns --launder --pragmas --rwslots --argcast` | rc 0: 0 new flagged MATCH claims, 0 grandfathered, argument-cast |
| `ninja readability` | rc 0 "no count above the baseline" (after the baseline was lowered once, `readability.py --update --write-docs`) |
| `pytest tests` | 1,266 passed, 4 skipped, 12 subtests passed |
| `gen_game_ids.py --check` | rc 1 on epyc (no ISO in the container, as in the other batches); **rc 0 on this PC** |
| `configure.py --force-split` + `ninja` | rc 0; loadable image sha1 `9203646d9aa48ff24eb4ba4b328b02df468a9483` OK, `SLUS_216.21` sha1 `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb` OK (both checksums) |
| `link_report` (base vs tip) | unchanged: 258 eligible units, 9,396 functions from C, 3,797 from retail's bytes, 3 demoted; image_sha1, plan_sha1 and retail_sha1 identical, no scalar field differs |
| `progress.py --check-dir progress --readme README.md` | progress is what this build measures: game code 99.79% (8,238 of 8,245 functions), whole executable 74.80%, 8,241 essential functions linked from C |

Per-step verification during the batch (each group verified on epyc against the merged566 report before it was committed; the units were those the group's files and headers reach): D01 4 units / 72 functions, F01 59 units / 4,899, F02 52, F03 3,735, F04 1,565, F05 45, G01 6,925, G02 713,
G03 3,963, G04 3,052, G05 70, G06 566, G07 34, G08 17, G09 5,653, G10 2,919, T01 1,224 + 29: **no difference in any of them**. One lesson worth keeping: `ep.sh sync` copies only the files that differ from the *local* HEAD, so after a commit the epyc tree must be reset to
the commit (`ep.sh reset`) before the next verify, or earlier commits are not in the tree that is verified (it showed once, as a COMPILE_ERROR in `h_snd.c`; the groups before it were re-verified from the committed tree: F05 .. G05, 6,956 functions, no difference).
Another one: `tools/rename.py` restores `config/` when a gate inside it fails, which also discards hand-added registry lines (the first D01 run).

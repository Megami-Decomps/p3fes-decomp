# Recovery inventory 107: A7 | Untyped declarations, second review and application

 (`677f38ec62`) to a work branch, for train 597. **111 of 116 HIGH declarations applied in 35 batches; five held before applying.** Six unsuccessful batch trials were restored, corrected and reverified. No final reversion or demotion. No MEDIUM/LOW candidate was applied.

## Review and result

The source census has 393 observations of 376 declarations. The HIGH slice is 125 observations of 116 declarations. Nine second observations share the verdict of the first: U015/014, U209/208, U213/212, U216/215, U218/217, U220/219, U247/246, U250/249 and U397/396. The table below gives canonical IDs. The review checked readers, writes, call sites (including inline and unity roots), signed and unsigned argument handling, storage sizes and alignment. The retail cross-check decoded 247 distinct instruction/data witnesses, 88 targets, 133 jump sites and 16 pointer sites. A table entry alone was not considered a prototype.

* `untyped_decl`: **393 â†’ 271**. 122 keys disappeared, 120 directly and 2 incidentally, no new keys. Matching keys ignores only the trailing source line on local and parameter IDs, not field owners, names, callback identities or argument positions. `untyped_callback_param`: **302 â†’ 302**, no keys added or lost. `magic_key`/`magic_site`: 720/10,839 â†’ 719/10,828. Both removed raw byte-offset expressions were 0x50-stride matrix lookups in `mdlManager.c` (158 â†’ 156). U195/196 disappear because U212 now frees the queue’s actual two paths. The generic `RuntimeWork.renderData` and `.childTask` declarations are untouched. The 11 removed magic sites use the existing two-sample threshold as a named minimum.
* The ten reversions from the first round now pass. U097/098 use a read-only header in the inline creator; U156â€“160 take descriptor words as unsigned and interpret signed values inside the two setters. U183 keeps a byte base for variable file offsets, U093 indexes the real slot array, and U226 keeps two distinct typed owners with the existing generic free base. Neither a steering cast nor a new allowance was needed.
* No ABI claim for unrelated table slots. U014 types the reset, not the two copy APIs. U094 uses a by-value `RwV3d` with two halfword inputs, so the hidden result explains the apparent extra argument. U150 loads and updates one packed byte in each nibble arm. U385 keeps the unaligned matrix inside the 0x5c beam allocation. The 0x30 blur header, texture reference, model queue node and 0x2c live child record are distinct. U396 types the rectangle input only; U398's float scratch output remains erased.
* U181 uses `SflGroundWork` for the complete 0x8da0 storage, including the 0x618 icon at +0x8780 and eight bytes of padding. Both result work areas embed it. No one-past pointer or changed particle initialization. U191/192/207 reuse `RuntimeListNode` (0x24): +8 interpolation entries, +0xc atomic/material pairs, +0x10 command resets. The 0x4c queues and 0x20 resets are not interchangeable. U119 and U121 read through const parameters. The original opaque pack APIs remain opaque.

### Holds

| IDs | Why not applied |
|---|---|
| U012, U013 | The 0x1c `BtlTargetResult` copy is plausible, but the earlier combination lost Skill/RoundUp caller matches and individual changes also disturbed Attack. No new creator prototype here. |
| U039 | Exposing the command result produces four new flag sites. Resolve the selection and tactics masks first, with their own evidence. |
| U078 | The frame view moves debt into geometry and callback context. The traversal has to close as a whole. |
| U099 | The local atomic view moves an erased observation to `DungeonNode.atomic`; the upstream producers are not closed. |

### Failed trials and corrections

Each failed tree was restored to the preceding commit before further work. `archive` and `pack` initially split the `h_cutin.h` prototype into the wrong batch (196 and 83 compile-error rows); the prototype now travels with the sprite-pack users. `pool` exposed a conflicting unused local `FormationPredicate` typedef (56 rows); the shared header now owns it. `ground` collided with unused local ground types in `bpe_main.c` (12 rows); the shared declaration replaces them.

Two actual MATCH losses were isolated and restored. `FlashDirectionalCreateBlock` (0033bfa0) had normalized difference 8 with an integer-word input and a second params view; the creator itself now takes the mutable billboard params and passes them to the read-only UV helper. `effAfterCreateRibbon` (001e8e80) fell from 2,720 to 2,708 bytes, normalized difference 1,973, when two live roles were collapsed. As in `yajima-recoveries-1.md` the incoming work supplies material flags and color samples; a read-only layout view drives topology and section loops. Both use the same queue type, no cast. Both functions again report MATCH, normalized difference 0.

The interim census caught an anonymous `PscModel` member whose location moved by one line and a new erased material-search context. The include now fits without shifting the member; the directly called material helper receives the typed search record, while the actual RenderWare callback keeps its required payload ABI. Both batch closures were retested. Only stale debt entries were removed: 32 argcast, two retail views, one defuse, six prototype conflicts, 16 parameter disagreements and one missing-prototype count. No gate code, pragmas or readability baseline changed. No exemptions were added.

## Verification on epyc

`tools/verify.py` first reproduced the report. For each batch, the reverse include graph, unity parents and proposal seeds determined compilation roots. Accepted rows agree on file, address, name, status, object size, window and normalized difference. Root/row counts overlap. The per-batch union covered 170 roots and 7,997 rows. A separate include walk of both arms of 186 first-party units found no missing root. Scratch MWCC builds passed 116 size and offset assertions in 11 units. Full final comparison: **14,049/14,049 identical** (10,247 MATCH, 3,800 NONMATCHING, two STUB; first-party 8,238 MATCH / 8,245). The existing `sflGroundInit` residual at 00239170 stays NONMATCHING, 268 bytes in a 272-byte window, normalized difference 16. No residual is counted as a match. A diff scan of changed lines inside marked definitions identified 201 MATCH functions and this one existing residual. All other rows, including the other six first-party residuals, keep their previous status.

A supplementary libclang comparison of both arms found no new errors. Newly reached SDK headers produced four instances each of the existing nested-comment and pack-state warnings in `rw/rpworldTypes.h` (the collision header uses MWCC `push`/`pop` around `pack(4)`). No warning was suppressed. The target compiler checked both ground embeddings (+0xf0 and +0x37c0), the icon and the shared trail fields in their actual units.

Plausibility (`--gate --callcast --unions --unions2 --puns --launder --argcast --pragmas --rwslots`): zero new flagged MATCH claims, zero grandfathered, zero argument-cast findings. `proto_conflicts.py --gate --lint` passed (202 functions / 281 disagreeing sites, no parse errors). `proto_names.py lint --gate` passed (466 existing, zero new). `readability.py --gate` passed; the queue push comment describes the two-sample boundary after removal of local layout declarations. `python3 -m pytest -q tests`: 1642 passed, 4 skipped, 12 subtests passed in 515.56s (0:08:35). `tools/eol_check.py` and `git diff --check` with CR-at-EOL handling passed. Combined readability refresh, checksums, link and progress belong to the train integrator.

The first pytest run identified stale generated source links. `tools/gen_data_tables_doc.py` refreshed the five `docs/data-tables*.md` pages in a separate commit. Only line references changed; `--check` passed. Regenerate them again after the train combines source changes.

| Batch | Canonical IDs | Roots | Rows | Commit |
|---|---|---:|---:|---|
| wait | U003 | 4 | 164 | `97d54dbeb8` |
| hit | U014 | 47 | 3,564 | `2ea312e562` |
| event | U093 | 20 | 1,266 | `0e4e910b1f` |
| fbn | U079, U097, U098 | 23 | 1,017 | `791a17d5de` |
| sret | U094 | 3 | 334 | `53eedf836d` |
| wall | U100, U105, U106 | 14 | 845 | `6a61086770` |
| env | U108 | 1 | 51 | `335597d19b` |
| font | U133 | 60 | 3,405 | `d4fd754a89` |
| buff | U150 | 50 | 4,672 | `63e735137f` |
| bi | U156, U157, U158, U159, U160 | 2 | 100 | `fd429e09dc` |
| raster | U183 | 21 | 340 | `177f87fd57` |
| anim | U226 | 1 | 116 | `c478e3121e` |
| transition | U257, U258 | 112 | 6,634 | `d661fec76e` |
| records | U289, U290, U291, U292, U293, U294 | 1 | 614 | `bc3bcf8c66` |
| ref | U409, U413, U414, U416, U420, U421, U422, U423, U424 | 1 | 614 | `a8320d450d` |
| beam | U385 | 1 | 614 | `375f33b6b5` |
| archive | U246 | 53 | 3,726 | `f5b1d8a356` |
| pack | U249 | 16 | 2,125 | `f17367d387` |
| texture | U261 | 53 | 3,726 | `caae077486` |
| paths | U267, U268, U269, U270, U452 | 1 | 614 | `64d8c82b80` |
| queues | U274, U275, U276, U430, U443, U454 | 1 | 614 | `9edcdb8eae` |
| blur | U272, U273, U410, U411, U417, U418 | 1 | 614 | `f92ed69d36` |
| seed | U400, U402, U405 | 1 | 614 | `942ceae523` |
| battleclone | U472 | 1 | 614 | `d098f41be0` |
| rect | U396 | 1 | 614 | `689abdc0e9` |
| billboard | U390, U391, U392, U393, U394, U395 | 1 | 614 | `f1d7116f4e` |
| quad | U051, U052, U053, U054, U055 | 48 | 1,317 | `ecb13d0ef9` |
| tile | U168 | 61 | 1,801 | `af9a174bce` |
| gsl | U201, U202, U203, U204, U238, U239 | 62 | 3,460 | `5e9d179162` |
| materials | U221, U223, U224 | 9 | 1,294 | `93e641e291` |
| matrix | U227, U229 | 52 | 4,178 | `f909564b3b` |
| ground | U018, U019, U020, U021, U022, U181 | 10 | 180 | `94c83dcdb1` |
| flash | U355, U359, U363, U368 | 1 | 614 | `16357ea05e` |
| pool | U010, U011 | 41 | 3,343 | `4cb7235491` |
| af | U119, U121, U191, U192, U207, U208, U210, U211, U212, U214, U215, U217, U219 | 17 | 840 | `e2132761b2` |

## Orpheus notes

Read-only `git grep` against Orpheus `origin/main` at `e39299a78ca907aada58d3cfa3f5a1959f7be8e3`, excluding `parked/p4` and the decomp submodule. Checked old symbols, enclosing types/functions, address spellings and removed member uses. In particular:

* `config/mirror_fixes_late.txt:58â€“59` matches the old `effBlurFilterAllocSlotsSmall(int params)` and `chain->params.a4.spacing`. The port's return repair must be rebased to `const BlurA4Config *chain` and `chain->params.spacing`; this batch does not change the return convention.
* `config/mirror_fixes_late.txt:83â€“90` and `docs/p3/bug-classes.md:87` describe the former cell-position struct-return mismatch. Re-evaluate the explicit destination workaround now that declarations agree. `config/port0_views.tsv:6` records the old implicit `datCalcAdvanceBuffTurns` call; `datCalc.h` now supplies `DatUnit*`.
* `docs/p3/ORACLE.md:291` and `tools/p3/routes/heap-zero-shuffle.route` discuss untouched particle flags. The embedded ground owner changes the source path, not heap initialization. `tools/p3/oracle/fields.json` and twin/signature indexes also reference the affected types; refresh generated inventories at port sync. No Orpheus changes made.

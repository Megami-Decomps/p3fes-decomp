# Recovery inventory 60: w5-itf: the reviewed readability-wave-5 names, fields, data and header comments of the message / font / panel units (itfMesManager.c, itfPanel.c, frTagTable.c, frFont.c, frFontEx.c, frFontRaster.c)

from `p3fes-complete` `5a93b47022` =; merged with (w5-camp) and with the gates that land after, see "The merges"; the final gates run against the latest `build/mergedNNN.json`). Input: <worktree> (w5rev-itf's final answer on the
batch's proposals: 202 function renames in G01-G04, 19 field rows in G05, 7 data names + 1 string literal in G06, 41 comments in G07; the group notes in its header) and `w5rev-itf.tsv` (reasons, pattern notes). Nothing is merged
or published. The units were verified, and the gates ran, on epyc (`~/p3decomp/w5i`, podman image `localhost/p3decomp-ci`, scripts and logs in <worktree>). Class of every new `config/name_sources.txt` line: `inferred`
(the 28 names that equal the Persona 4 function's name are not `p4-twin` rows: the review records them as inferred / FAMILY with the skeleton similarity as a hint, 26 of them at 0.61-1.00, two below the 0.60 floor).

| kind | rows in the list | applied |
| --- | ---: | ---: |
| function renames (G01 36, G02 82, G03 43, G04 41) | 202 | **202** (16 of them replace an existing name: 5 wrong-existing, 5 address-spelled `itfMesMng003a3ba0` style, `itfMesCmdWindowSetParam`, 5 `thunk_FUN_*`) |
| parameter renames (the `params:` notes of 63 function rows) | 63 rows | **62 rows whole or partly** (3 not as written, below) |
| field rows (G05) | 19 | **19** (24 field identifiers in 8 structs, the `ItfMesCmdCtx.slot[4]` split into four named bytes, 3 comment-only rows, the `ItfMesFrameTask.rgba` array + the `itfPnlSetColor` parameters) |
| data names (G06) | 7 | **7** (+ the `gItfPnlColorFuncs` retype) |
| string literal inlined (G06) | 1 | **1** (`tools/lit_accept.py` on epyc: "all 1 strings accepted") |
| header comments (G07) | 41 | **41** (15 with a changed text, below) |
| the `FrTagReader` / `FrTagState` merge (the review's medium "separate step") | - | **done**, separate commit |
| enums, the medium / low names and fields | - | not applied, by instruction |

Rules of the review that this batch carries: the font renames are ONE commit and come first; the tag handlers and the `ItfMesCmdCtx` field renames are one commit; `ItfMesCmdCtx` / `FrFontDrawParams` / the tag readers are one object with
one vocabulary (`newLinePending` / `newPositionPending`, `fontSlot` / `palette` / `effect` / `revealSpeed`, `text` / `cursor`); `FrFontLineLayout` 0x14 stays a union `{f32 depth; u32 depthBits}`; no comment says that frame kinds 0-5 / 8
draw nothing (below), none says that no disc message uses a tag.

**REPORT correction (list note 8), carried into the comments and the notes**: the frame kinds 0, 3, 4, 6, 8 and 9 DO draw, through `FUN_003b4b40` (a TRIFAN quad) / `FUN_003b4d10` (three quads); only kinds 1, 2, 5, 7 and 14 draw nothing
(their hooks call only the empty `FUN_003b4e90` .. `FUN_003b4ed0`, or nothing). Nothing registers kinds 0-5 and 8 (`itfPnlRegist2` is called with 6, 7, 9, 10, 11, 12, 13 and 14), so no visible behaviour follows. The three draw-hook
comments say what each hook calls and which callee is empty; the `w5-itf-REPORT.md` sentence "kinds 0-5 and 8 draw nothing" is wrong and is not quoted anywhere in the tree.

## Commits

| commit | group | what |
| --- | --- | --- |
| `62bc1c1d73` | G01 | the font system, ONE commit: 36 names in `_frFont.c` (25), `_frFontEx.c` (4), `frFontRaster.c` (5), `frTagTable.c` (2), 45 files with their callers (35 in `src/`: Camp, Battle, Event, Yajima, Kosaka, Social, OpEd, `mc.c`, `fmGslCont.c`, `nmCmdList.c`, ...; 8 headers; 2 config lists; +666 / -641 lines), the 5 existing names (`frFontSetTextScale` -> `frFontSetListDepth`, `frFontDrawTextEffect` -> `frFontDrawTextWidthScaled`, the two `thunk_FUN_*` -> `frFontSetListPalette` / `frFontSetListColor`) and the 20 parameter renames; prototypes in `frFont.h`, `fr_font_internal.h`, `frTagTable.h`, `frFontRaster.h` |
| `a09861226f` | G04 + G05 | the 41 tag handlers (`itfMesCmd*`) TOGETHER with the `ItfMesCmdCtx` / `FrFontDrawParams` / `FrFontLineLayout` field renames: `slot[0..3]` -> `fontSlot` / `palette` / `effect` / `revealSpeed` (42 uses in 3 files), `pos` / `stream` -> `text` / `cursor` (29 + 29 uses), `layout_dirty` / `position_dirty` and `unk1c` / `unk1d` -> `newLinePending` / `newPositionPending`, `FrFontDrawParams` `slot` / `unk0d` / `unk0e` / `alpha`, `FrFontLineLayout.mode` -> `revealSpeed`, `{scale, scaleFixed}` -> `{depth, depthBits}`; the locals of the three layout functions follow (`fontMode` / `glyphStyle` -> `palette` / `effect`) |
| `f5ed32a217` | tool | `tools/name_dupes.py --definitions` (the "one global, one definition" gate) treated only the FIRST declaration line of a K&R definition as a parameter: `static void itfMesPaintChoiceRow(choiceList,row,rowCount,palette)` made `row` / `rowCount` "globals defined in two units" once the parameters were named. Every declaration line up to the `{` is a parameter now; a unit test for it |
| `a0dfea6932` | G02 | `itfMesManager.c`: 82 names (`itfMesCmdWindow*` script commands, `itfMesMng*` window API, `itfMesObject*` / `itfMes*` helpers) + 38 parameter renames (`index` / `handle` / `mesHandleIdx` -> `windowIndex`, ...) + the prototypes |
| `91abee0c00` | G03 | `itfPanel.c`: 43 names (`itfPnlDialog*` / `Choice*` / `Assist*` / `Popup*` / `Run*` steps, `itfPnlSetGeom*` / `SetColor*` / `Draw*` hooks of the 15 frame kinds, `itfPnlDrawTriangleStrip`, `itfPnlNoop003ac590`) + 3 parameter renames |
| `4f318ee35a` | G05 | the message window structs: `ItfMes.fontData`, `ItfMesRow.pageIndex` / `pageCount`, `ItfMesChoiceEntry.button` / `choiceRow`, `ItfMesPlacement.pageWaitFrames`, `ItfMesFrameTask.inner` -> `rgba` (+ `itfPnlSetColor(frame, r, g, b, a)`), the stray `ItfMesFrame` view of `itfPanelTypes.h` replaced by `ItfMesFrameAnim` in `itfPnlDrawDialog`, the comments of `ItfMesBox.frame[3]` / `ItfMesFrameTask.step[4]` / `ItfMesFrameAnim.slide` |
| `04f5f169ff` | G06 | 7 data names; `gItfPnlColorFuncs` retyped from the rectangle callback to a new `ItfMesFrameColorFunc` (`void (*)(void*, s32 r, s32 g, s32 b, s32 a)`) |
| `1a5bb3a4d3` | G06 | the string literal "FONT SYS : Text buffer overflow error.\n" inlined in `frFontCreateGlyphNode` |
| `3e134c8e6a` | G07 | the 41 header comments (above the `// FUN_` marker, 118 columns, line endings kept) |
| `bd04e643a6` | - | 209 `config/name_reviewed.txt` lines (`right high w5rev-itf`: 202 functions + 7 data) |
| `14de8b641a` | merge | `FrTagReader` / `FrTagState` of `frTagTable.c` merged into `ItfMesCmdCtx` / `FrFontLineLayout` |
| `511661ad7c` | boundary | `frFontInitManager` + `frFontTaskDestroy` (+ `frFontLog2`) move from the tail of `frTagTable.c` to the head of its `_frFont.c` part (below) |
| `a10627fb1a` | ratchet | readability baseline lowered; the dead `FrFontState` typedef of `frTagTable.c` takes the one vocabulary |
| `be9bd03079` | docs | the comment of `frFontRasterUploadGlyph` keeps "PS2 swizzled order" |
| `66cebd718e` | docs | these notes (rewritten with the final gates in the last commit) |
| `0733424bb8` .. `ecaeb0c6d1` | merges | the and merges and the readability baselines after them ("The merges") |

Every group tip of the batch's own commits was verified on epyc against the baseline report (all 14,049 functions by address): `first-party functions scanned: 8245, MATCH 8238, NONMATCHING 7, COMPILE_ERROR 0`, `14049 14049 differences: []` for G01,
G04 + G05, G02 (checked with G03: the G02 commit was verified through the G03 tip), G03, G05b, G06 and the final tip.

## Differences from the list, skips, and what the gates made me do

1. **`ItfMesCmdCtx.text` / `.cursor` keep the swapped declared types.** The list says `pos` / `stream` were swapped (`FrFontDrawParams` has `u8* text` at 0x10 and a read position at 0x18) and `itfMesCmdData` "adds them so the sum is
   unchanged". The names are applied (`text` at 0x10, `cursor` at 0x18); the *types* stay `s32 text` / `u8* cursor`: the role types (`u8* text`, `s32 cursor`) were measured and mismatch **37 handlers** on the `addu` operand order
   (retail loads 0x18 first; MWCC loads the pointer-typed operand of a sum first). `include/itfMesCmd.h` says so at both fields; `itfMesCmdData` is `(u8*)((s32)ctx->text + ctx->cursor)`. A retype needs the sum written the other way in
   all 24 sites, which is a matching job, not a naming one.
2. **Parameter rows not applied as written (3 of the 63)**: `003b0620` `slotId -> slot` is `slotId -> fontSlot` (the body has a local `FrFontSlot *slot`); `003b1360` `mode -> instant` is not applied (the body has a
   local `s8 instant = mode`), `unusedColor -> unused` is; `003b2a30` `requestedTag -> tag` is not applied (the loop has a local `u32 tag`). `003af7a0` keeps `poolCount` and takes `width -> cacheWidth`, as the review says.
   `003ab2a0`'s `slide -> assistSlot` leaves the field `ItfMesFrameAnim.slide` alone (kind 12 stores the assist slot there: said in the field's comment, the review's "comment only" row).
3. **The truth gate's outlier check** (`name_audit --gate`) found `frFontInitManager` / `frFontTaskDestroy`: names that claim the `frFont` family (`_frFont.c`) but sit in `frTagTable.c`, in front of the `#include "../src/_frFont.c"`. The
   first fix was two baseline lines; `ninja readability` refuses them (`unit_findings` 11 -> 13 is a rise, `readability.py --update` refuses). So the two functions and `frFontLog2` (their static inline helper) moved to the head of
   `_frFont.c`: the unit includes it right after, so the code order is unchanged, 92 rows of the unit MATCH, no baseline line is added. It is the only code that moved; `func_003af770` (a font function with a placeholder name) stays.
4. **Header comments with a changed text (15)** - the rows are in the table below; what changed: `003aa370` says *seven* `FUN_003b4e90` calls (the row said six: counted in the body); `003ac350` / `003ac240` / `003aa370` spell the callees
   `FUN_003b4xxx` (the spelling the tree uses; the rows said `func_`); `003a2260` drops the name `itfMesCmdWindowShowPopup` (a medium name, not applied) and says what the body does with the row's font list; `003a2440` drops "no script
   of the disc calls it" and says that the frame of window type 7 is kind 14 (an empty draw hook); `003a4360` moves the "moves the label and the row" claim to types 4 and 5 (6 and 7 do not); `003a4b90` measures `textIndex`, not "the
   first text"; `003a53b0` says the palette is set only when bit 0 of `flags` is set; `003a6e30` waits while `fclBankManagerIsBusy` (the row said "bust manager"); `003a8b00` installs steps for kinds 10..13 (kind 14 installs NULLs) and
   stores `param` only when it is not 0; `003ada00` says "the item icon glyph 0x83d5 (the icon `itfMesInsertItemWithIcon` uses for item category 4)" instead of "consumable-item icon" (no body says what category 4 is); `003afad0` / `003b1b00` /
   `003a5980` use the final parameter and field names (`slotId`, `row`, `pageIndex`). `003b3f90` keeps "PS2 swizzled order": Orpheus' `docs/p3/M2-REPORT.md` row 33 measured it (the port's rasters are linear, written swizzled it is noise).
5. **Names the list does not carry, applied with their field**: `FrFontDrawParams.slot` -> `fontSlot` (5 uses: the same byte as `ItfMesCmdCtx.fontSlot`, the one vocabulary; `frFontBuildTextEx`'s parameter is `fontSlot` in the list) and the locals that held the renamed fields
   (`fontMode` / `glyphStyle` / `mode` -> `palette` / `effect` / `revealSpeed` in `frFontLayoutSlotText`, `frFontLayoutText`, `frFontFlushPendingLayout`; `scale` -> `depth` in `frFontDrawListEx`).
6. **Thunk rows**: the five `thunk_FUN_*` names are `old` names of the rename tool; their `config/name_sources.txt` lines were replaced, the `symbol_addrs.txt` / `symbols_recovered.txt` registrations follow, and the placeholder spelling `func_003b0e20`
   in `sfl_psel.c` became `frFontSetListColor`. The `#undef thunk_FUN_003b0e04` leftover line in `itfMesManager.c` became `#undef frFontSetListPalette` (harmless, as before).
7. **Data registration**: `config/symbols_recovered.txt` got the 7 data lines by hand (`type:data`; the tool registers functions only), `config/name_sources.txt` got them from `tools/rename.py` with the `old` placeholder (the `PTR_*` /
   `FUN_` spellings were identifiers `rename_data.py` does not parse).
8. **Not applied, kept as the review says**: `ItfMesCmdCtx` `text_x` / `text_position` / `pad_08` / `target` / `extra` (medium), `FrFontLineLayout` `commandOwner` .. `enabled` (medium / low), `FrFontSlot.flags` / `object`, `ItfMesRow.flags` / `style` /
   `intensity`, `ItfMesSelection.unk_1c` / `unk_20` / `unk_24`, `ItfMesPlacement.enabled`, `ItfMesManager.frameBase` / `flushCount` / `flags`, `ItfMes.value`, the three medium data names (`sItfPnlQuadShadeStep`, `sItfPnlQuadEdgeSteps`,
   `sItfPnlChoiceFrameCorners`) and the font tables, the medium / low function names (`itfMesCmdWindowShowPopup` and the like). The `FrFontDrawParams` view therefore still says `x` / `y` / `width` / `layout` / `flags` where
   `ItfMesCmdCtx` says `text_x` / `text_position` / `pad_08` / `target` / `extra`: the vocabulary is one for the HIGH fields only.
9. **Docs**: the prose docs that quote the old spellings (`docs/tu_census.md`, `docs/recovery_playbook.md`, `docs/naming.md`, the batch notes) are history and are not rewritten (the rename tool only touches `src/`, `include/` and the
   config lists).

## Gates

Quoted from the final run on the merge tip `1c4491ce96` (epyc UTC clock 18:34:45 - 19:05, `batch.out`; the merge of `p3fes-complete` `7bb2cdadf7` after it, `55af9d01bc`, changes `progress/metrics.json` only (one line), and the
readability files regenerated by that run are `ecaeb0c6d1`). The base for the status comparison is the baseline report; the link_report baseline is a fresh build of `e3afa51467` (`~/p3decomp/w5ib`,
`linked_report.base565.json`). Earlier full runs of this batch: the pre-camp-merge tip `a10627fb1a` against `merged563.json` (`batch.out`, 17:11 - 17:37) and the merge tip `0733424bb8` against `merged564.json` (`batch.out`,
17:56 - 18:27): both passed every gate (their first run, `batch.out`, failed the truth gate and the unit tests, see item 3 above and the pytest note below).

| gate | result |
| --- | --- |
| full `tools/verify.py` vs the baseline report | `first-party functions scanned: 8245`, `MATCH 8238 (99.9%)`, `NONMATCHING 7`, `COMPILE_ERROR` 0; `14049 14049 differences: []` (status-identical) |
| `reloc_audit --gate` | rc=0, "0 functions reference at least one call target that is not the address retail calls." |
| `name_audit --gate` (truth gate, retail ELF mounted) | rc=0, "name truth gate: no finding beyond the baseline (16 on the debt list)"; p4-body / p4-weak skipped (no Persona 4 checkout in the container) |
| `name_dupes --gate` / `name_truth --gate` | rc=0 / rc=0, "every registered address has one name" |
| `return_audit --gate` | rc=0, "2907 finding(s): 152 hard (9 first-party, 143 third-party), 0 new, 0 allowlist/baseline problem(s)" |
| `defuse_check --gate` | rc=0, "conflicts: 0 \| sites: 0 \| allowed: 33 \| stale: 0" |
| `ninja protos lint literals data reloc defuse` | rc=0: "data audit: 367 table(s) compared with retail, 0 problem(s)", dead-static / extern / function gates 0, `decomp_lint: 562 files, 0 findings` |
| `proto_conflicts --gate --lint` | rc=0 |
| `eol_check e3afa51467` | "65 changed file(s); 0 with a wrong line ending" |
| `plausibility_audit --gate --callcast --unions --unions2 --puns --launder --pragmas --rwslots --argcast` | rc=0, every findings |
| `ninja readability` | rc=0, "readability gate: no count above the baseline"; then `python tools/readability.py --update --write-docs`: "baseline lowered (10 totals fell)" and the gate again rc=0 (the unit-level warnings, e.g. `fclCombineEffect.c`, `btlAction.c`, are area warnings that exist at the base) |
| `configure.py --force-split` + `ninja` | rc=0, `loadable image sha1: 9203646d9aa48ff24eb4ba4b328b02df468a9483  OK`, `SLUS_216.21 sha1: 3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb  OK`, `check config/checksum.sha1` ran |
| `link_report` vs a fresh base build of `e3afa51467` | "258 candidate units: 258 eligible, 0 not linked; 9396 from C, 3797 from retail's bytes (3 of them matched functions demoted by the link checks)" on both sides; scalar fields equal except `plan_sha1` (it hashes names); `linked_functions` 9396 / 9396, same addresses, **202 entries differ, all in the `name` field** (the 202 renames) |
| `progress.py --check-dir progress` | "game code 99.79% (8,238 of 8,245 functions, 3,525,924 of 3,533,252 bytes), whole executable 74.80%, 8,241 essential functions linked from C" (unchanged) |
| `pytest -q tests` | `1264 passed, 4 skipped, 12 subtests passed in 396.97s` (the first run of the batch, `batch.out`, had one failure: the truth baseline test above) |

Failures of the earlier runs, for the record: `batch.out` (tip `14de8b641a`): the truth gate ("outlier frFontInitManager / frFontTaskDestroy", `name_audit` + `name_truth` + the one failing test `test_name_truth.py::TreeTests::test_the_baseline_covers_every_finding`)
-> the two functions moved into `_frFont.c` (item 3); the interim baseline lines made `readability.py --update` refuse (`unit_findings` 11 -> 13) and were dropped before they were committed. In the `name_dupes` definition scan, `row` / `rowCount` of the K&R
`itfMesPaintChoiceRow` came out as globals defined in two units (`mt_evtMenu.c`, `itfMesManager.c`) at the G03 rename: fixed in the tool (the `f5ed32a217` commit).

## The merges

`p3fes-complete` was `5a93b47022` at the start; a work branch landed as and a work branch as meanwhile.

| merge | what | conflicts and how they were resolved |
| --- | --- | --- |
| `0733424bb8` | `e041b089da` (w5-camp, batch updates before) | 7 files: `config/name_sources.txt` / `config/name_reviewed.txt` (both sides kept), `config/readability_baseline.json` / `docs/readability.md` (theirs, regenerated after), `src/Camp/_h_camp_comu.c` / `_h_camp_status.c` / `_h_camp_system.c` (the camp side, then this batch's names over every old spelling in `src/` + `include/`: `frFontDrawTextEffect` -> `frFontDrawTextWidthScaled` 35 occurrences, `FUN_003b2cb0` -> `frFontDrawText` 29, `FUN_003b2f90` -> `frFontDrawTextSpaced` 3; 0 old spellings left, not even in the config lists). <worktree> does the resolution mechanically |
| `fcb5268460` | `1859e511a5` | `progress/metrics.json` only, no conflict |
| `c3f428fbd8` | - | readability baseline lowered after the camp merge (the camp batch's baseline was the base) |
| `584ca0a5f9` | `1ef7589ef8` (w5-op, merged with; the branch, merged before the parent's publish commit existed) | 5 files: `src/nmCmdList.c` (the op side, then this batch's names: 38 occurrences of 17 `FUN_` names: `itfMesMngApplyWindowPreset` 9, `itfMesMngSetFlagBits` 4, `itfMesMngGetRecordCount` 5, ...), `config/name_sources.txt` / `name_reviewed.txt` (both sides kept, **except** a name both batches had rewritten: `gFrFontDefaultSpacing`, `gFrFontLineSpacing`, `gItfMesInlineText`, `gBrpCursorSkillId` came out twice from "both kept"; the op line wins, and the three that quote this batch's placeholders are respelled), `config/readability_baseline.json` / `docs/readability.md` (the op side, regenerated after). Everything else (`mc.c`, `ed_scroll.c`, `sfl_psel.c`, `k_event.c`, `bcm_main.c`, ...) merged without a conflict and has no old spelling left; the op batch's `nm*` names and this batch's names do not collide (`name_dupes` rc=0) |
| `1c4491ce96` | `e3afa51467` (p3fes-complete, batch updates before) | no conflict, no change of the tree (the branch merge already had it) |
| `55af9d01bc` | `7bb2cdadf7` | `progress/metrics.json` only, no conflict |
| `ecaeb0c6d1` | - | readability baseline lowered after the op merge |


## Orpheus references (`git grep` in Orpheus `origin/main` `ea37ff08a7`, excluding parked / p4 / the decomp submodule: <worktree>)

The old spellings of the 202 renamed addresses (`FUN_` / `func_` / `thunk_FUN_`, and the 16 replaced names) and of the 8 data objects: **144 hits (100 distinct lines) in 21 files**, none of it code that compiles the decomp's text except:

- **`config/mirror_fixes_late.txt`** (text-keyed fixes of decomp source): the row of `src/itfMesManager.c` that rewrites `p = ((ItfMesHandleSlot*)sItfMesHandleSystem.bytes)[mesHandleIdx].object;` (the parameter is `windowIndex` now) and the three rows of
  `src/itfPanel.c` keyed on `s32 FUN_003ac820(u32 arg, ItfMesCmdCtx* ctx)\n{\n    char text[8];` / `FUN_003ac890` / the `char text[16];` of `FUN_003ac900`: after the submodule pin moves to this batch they read
  `itfMesCmdInsertHeroFamilyName` / `itfMesCmdInsertHeroGivenName` / `itfMesCmdInsertHeroFullName` and **stop matching**; respell the four rows (and `tools/p3/audit_smallbuf.py`, `docs/p3/bug-classes.md` class 29, the route comment) when the pin moves.
- **`overrides/003b3f90.c`**: defines `void FUN_003b3f90(FrFontRasterEntry*, u8*, int paletteIndex)` (the glyph raster loader): the override is keyed by address through `tools/p3/data/override_map.tsv`; the name is now `frFontRasterUploadGlyph`.
- **`config/port0_views.tsv`** (37 lines, generated: `FUN_003a2580` etc. with prototypes), **`tools/p3/data/twinmap.tsv`** (13 lines: `itfMesCmdWindowSetHandle`, `itfMesCmdWindowSetParam`, `itfMesMng003a3ba0` / `da0` / `e10` ..), `tools/mipsdiff/sigs.txt` (3, one is
  `itfMesFlushPending`), `config/bounds_ledger.tsv` (`FUN_003ae650`), `config/return_ledger.tsv` / `UPSTREAM.md` / `docs/p3/*` / `docs/decomp_followups.md` / `docs/asm_worklist*.md` / `tools/gen_port.py` (prose, comments): generated tables or
  prose naming the old spellings; regenerate / respell with the pin bump.
- the old FIELD names (`layout_dirty`, `position_dirty`, `scaleFixed`, `unk1c`, `unk1d`, `unk0d`, `unk0e`, `ctx->slot`, `FrTagReader`, `FrTagState`): **0 hits** (the one `pad_layout_dirty` is an Android pad flag).

## Appendix: the renames

### G01: the font system (_frFont.c, _frFontEx.c, frFontRaster.c, frTagTable.c): 36 names

| address | was | now | parameters (list note) |
| --- | --- | --- | --- |
| 003af7a0 | `FUN_003af7a0` | `frFontInitManager` | width->cacheWidth; poolCount kept |
| 003afa40 | `FUN_003afa40` | `frFontTaskDestroy` |  |
| 003afad0 | `FUN_003afad0` | `frFontSlotLoad` | slot_id->slotId, font_data->fontData |
| 003afc70 | `FUN_003afc70` | `frFontLoadDefaultFont` |  |
| 003afe30 | `FUN_003afe30` | `frFontReleaseSlots` |  |
| 003b01d0 | `FUN_003b01d0` | `frFontComputeGlyphMetrics` | index->glyphIndex |
| 003b0430 | `FUN_003b0430` | `frFontGetGlyphRaster` |  |
| 003b05c0 | `FUN_003b05c0` | `frFontInitLine` |  |
| 003b0620 | `FUN_003b0620` | `frFontCreateGlyphNode` | slotId->fontSlot (the list says slot: the body has a local `slot`) |
| 003b0840 | `FUN_003b0840` | `frFontKerningOffset` |  |
| 003b0970 | `FUN_003b0970` | `frFontCreateTextList` | style->effect |
| 003b0dd0 | `thunk_FUN_003b0e04` | `frFontSetListPalette` |  |
| 003b0e20 | `thunk_FUN_003b0e54` | `frFontSetListColor` | REVIEW RENAME (differs from the batch proposal) |
| 003b0f50 | `FUN_003b0f50` | `frFontStepNodeIntensity` |  |
| 003b1360 | `FUN_003b1360` | `frFontDrawListEx` | unusedColor->unused (mode->instant not applied: the body has a local `instant`) |
| 003b1a90 | `FUN_003b1a90` | `frFontCountRuns` |  |
| 003b1b00 | `FUN_003b1b00` | `frFontListRowWidth` | targetRow->row |
| 003b1bc0 | `FUN_003b1bc0` | `frFontListRowPosition` | outPos->outPosition, targetRow->row |
| 003b1c90 | `FUN_003b1c90` | `frFontListCenterRows` |  |
| 003b1d90 | `FUN_003b1d90` | `frFontLayoutSlotText` | glyphId->slotIndex |
| 003b2020 | `FUN_003b2020` | `frFontLayoutText` |  |
| 003b22a0 | `FUN_003b22a0` | `frFontFlushPendingLayout` |  |
| 003b2400 | `FUN_003b2400` | `frFontContextNewLine` |  |
| 003b2430 | `FUN_003b2430` | `frFontBuildText` |  |
| 003b2990 | `FUN_003b2990` | `frFontBuildTextEx` | slot->fontSlot, unk0d->palette, unk0e->effect, alpha->revealSpeed |
| 003b2a30 | `FUN_003b2a30` | `frFontRunTag` | (requestedTag->tag not applied: the loop has a local `tag`) |
| 003b2bf0 | `FUN_003b2bf0` | `frFontRunTagInText` | slotId->tag, layout->unusedLayout |
| 003b2c60 | `frFontSetTextScale` | `frFontSetListDepth` | wrong-existing name |
| 003b2cb0 | `FUN_003b2cb0` | `frFontDrawText` | scale->depth, character->palette, fontId->fontSlot, flags->alignFlags |
| 003b2f90 | `FUN_003b2f90` | `frFontDrawTextSpaced` | scale->depth, character->palette, fontId->fontSlot, flags->alignFlags |
| 003b32d0 | `frFontDrawTextEffect` | `frFontDrawTextWidthScaled` | wrong-existing name |
| 003b35e0 | `FUN_003b35e0` | `frFontRasterCreateCache` | count->entryCount |
| 003b3740 | `FUN_003b3740` | `frFontRasterDestroyCache` |  |
| 003b38f0 | `FUN_003b38f0` | `frFontRasterDrawGlyph` | rgba->color |
| 003b3e60 | `FUN_003b3e60` | `frFontRasterAllocEntry` | key->glyphIndex, paletteIndex->palette |
| 003b3f90 | `FUN_003b3f90` | `frFontRasterUploadGlyph` | paletteIndex->palette |

### G02: the message window manager (itfMesManager.c): 82 names

| address | was | now | parameters (list note) |
| --- | --- | --- | --- |
| 003a2150 | `FUN_003a2150` | `itfMesCmdWindowShowMessage` | index->windowIndex, handle->recordIndex |
| 003a2580 | `FUN_003a2580` | `itfMesMngGetRowState` | index->windowIndex |
| 003a25f0 | `FUN_003a25f0` | `itfMesMngSetRowState` | index->windowIndex |
| 003a2660 | `FUN_003a2660` | `itfMesCmdWindowChoose` | index->windowIndex, handle->choiceRecordIndex |
| 003a2750 | `FUN_003a2750` | `itfMesMngGetChoiceState` | index->windowIndex |
| 003a27c0 | `FUN_003a27c0` | `itfMesMngSetChoiceState` | index->windowIndex |
| 003a2830 | `FUN_003a2830` | `itfMesMngGetChoiceCursor` | index->windowIndex |
| 003a28a0 | `itfMesCmdWindowSetHandle` | `itfMesCmdWindowSetHiddenMask` | wrong-existing name |
| 003a2900 | `FUN_003a2900` | `itfMesCmdWindowOpen` |  |
| 003a2970 | `FUN_003a2970` | `itfMesCmdWindowClose` |  |
| 003a2a30 | `FUN_003a2a30` | `itfMesMngCloseWindow` | index->windowIndex |
| 003a2c10 | `itfMesCmdWindowSetParam` | `itfMesCmdWindowBindChoiceButton` | entryIndex->choiceRow |
| 003a2ef0 | `FUN_003a2ef0` | `itfMesObjectCreate` |  |
| 003a3010 | `FUN_003a3010` | `itfMesRecordCount` |  |
| 003a3420 | `FUN_003a3420` | `itfMesMngReleaseRowText` | index->windowIndex, clearLabel->releaseLabel |
| 003a3470 | `FUN_003a3470` | `itfMesReleaseRowText` | clearLabel->releaseLabel |
| 003a3680 | `FUN_003a3680` | `itfMesCreateChoiceFrameType4` |  |
| 003a37c0 | `FUN_003a37c0` | `itfMesMngOpenChoice` | handle->windowIndex, choiceIndex->recordIndex |
| 003a3ab0 | `FUN_003a3ab0` | `itfMesMngClearChoice` | index->windowIndex |
| 003a3b00 | `FUN_003a3b00` | `itfMesClearChoice` |  |
| 003a3ba0 | `itfMesMng003a3ba0` | `itfMesMngSetChoiceHiddenMask` | mesHandleIdx->windowIndex |
| 003a3c10 | `FUN_003a3c10` | `itfMesMngSetChoiceCursor` | index->windowIndex |
| 003a3ce0 | `FUN_003a3ce0` | `itfMesMngSetRowPosition` | index->windowIndex |
| 003a3da0 | `itfMesMng003a3da0` | `itfMesMngGetFlags` | mesHandleIdx->windowIndex |
| 003a3e10 | `itfMesMng003a3e10` | `itfMesMngSetFlagBits` | mesHandleIdx->windowIndex |
| 003a3e90 | `itfMesMng003a3e90` | `itfMesMngClearFlagBits` | mesHandleIdx->windowIndex |
| 003a3f20 | `itfMesMng003a3f20` | `itfMesMngGetChoiceCursorAlt` | mesHandleIdx->windowIndex |
| 003a3f90 | `FUN_003a3f90` | `itfMesMngGetVariableText` | index->windowIndex |
| 003a4010 | `FUN_003a4010` | `itfMesMngSetVariable` | index->windowIndex |
| 003a4220 | `FUN_003a4220` | `itfMesMngSetVariableText` | index->windowIndex |
| 003a4270 | `FUN_003a4270` | `itfMesMngSetVariableValue` | index->windowIndex |
| 003a42c0 | `FUN_003a42c0` | `itfMesObjectSetRecord` |  |
| 003a4360 | `FUN_003a4360` | `itfMesMngApplyWindowPreset` | index->windowIndex |
| 003a4a70 | `FUN_003a4a70` | `itfMesMngBindChoiceButton` | index->windowIndex, entryIndex->choiceRow, found->binding, count->bindingCount |
| 003a4b90 | `FUN_003a4b90` | `itfMesMngMeasureText` | index->windowIndex |
| 003a4ce0 | `FUN_003a4ce0` | `itfMesMngSetup` |  |
| 003a4dd0 | `FUN_003a4dd0` | `itfMesMngFreeHandle` | handleIndex->windowIndex |
| 003a4ef0 | `FUN_003a4ef0` | `itfMesObjectFree` |  |
| 003a5030 | `FUN_003a5030` | `itfMesRecordFixup` |  |
| 003a5120 | `FUN_003a5120` | `itfMesMngGetRecordKind` | index->windowIndex |
| 003a51a0 | `FUN_003a51a0` | `itfMesMngGetRecordCount` | index->windowIndex |
| 003a53b0 | `FUN_003a53b0` | `itfMesMngBuildRecordText` | style->fontSlot, effect->palette, handle->windowIndex |
| 003a5980 | `FUN_003a5980` | `itfMesBuildPageText` |  |
| 003a5ca0 | `FUN_003a5ca0` | `itfMesObjectSetString` |  |
| 003a5ea0 | `FUN_003a5ea0` | `itfMesObjectSetNumber` |  |
| 003a6030 | `FUN_003a6030` | `itfMesGetLabelText` |  |
| 003a6060 | `FUN_003a6060` | `itfMesSetInlineLabel` |  |
| 003a6140 | `FUN_003a6140` | `itfMesBuildChoiceList` | style->fontSlot, skipMask->hiddenMask, step->rowStep |
| 003a6280 | `thunk_FUN_003a628c` | `itfMesListFirst` |  |
| 003a62b0 | `FUN_003a62b0` | `itfMesRowCaptureStyle` |  |
| 003a62e0 | `FUN_003a62e0` | `itfMesListLineCount` |  |
| 003a6310 | `thunk_FUN_003a6334` | `itfMesListMove` |  |
| 003a6380 | `FUN_003a6380` | `itfMesPaintChoiceRow` | list->choiceList, firstLine->row, lastLine->rowCount |
| 003a6520 | `FUN_003a6520` | `itfMesCreateWindowFrame` |  |
| 003a67e0 | `FUN_003a67e0` | `itfMesUpdateLabelFrame` |  |
| 003a6900 | `FUN_003a6900` | `itfMesLabelReset` |  |
| 003a6930 | `FUN_003a6930` | `itfMesRowReset` |  |
| 003a6980 | `FUN_003a6980` | `itfMesChoiceReset` |  |
| 003a69d0 | `FUN_003a69d0` | `itfMesBoxInit` |  |
| 003a6a40 | `FUN_003a6a40` | `itfMesPlacementReset` |  |
| 003a6a80 | `FUN_003a6a80` | `itfMesMngSetMarkerPosition` | index->windowIndex |
| 003a6b00 | `FUN_003a6b00` | `itfMesReleaseFrames` |  |
| 003a6b90 | `FUN_003a6b90` | `itfMesFreeSlots` |  |
| 003a6ca0 | `FUN_003a6ca0` | `itfMesBoxSetType` |  |
| 003a6e30 | `FUN_003a6e30` | `itfMesUpdateFrames` |  |
| 003a7120 | `FUN_003a7120` | `itfMesUpdateRow` |  |
| 003a7490 | `FUN_003a7490` | `itfMesUpdateChoice` |  |
| 003a7940 | `FUN_003a7940` | `itfMesScrollWindow` |  |
| 003a7a40 | `FUN_003a7a40` | `itfMesUpdateChoiceInput` |  |
| 003a7cb0 | `FUN_003a7cb0` | `itfMesMoveChoiceCursor` |  |
| 003a7d60 | `FUN_003a7d60` | `itfMesFindBoundChoice` |  |
| 003a7dd0 | `FUN_003a7dd0` | `itfMesUpdateMarker` |  |
| 003a7e90 | `FUN_003a7e90` | `itfMesDraw` |  |
| 003a8080 | `FUN_003a8080` | `itfMesDrawFrames` |  |
| 003a8170 | `FUN_003a8170` | `itfMesDrawChoiceCursor` |  |
| 003a8350 | `FUN_003a8350` | `itfMesDrawMarker` |  |
| 003a8440 | `FUN_003a8440` | `itfMesMngCalcTask` | REVIEW RENAME (differs from the batch proposal) |
| 003a84c0 | `itfMesFlushPending` | `itfMesMngDrawTask` | wrong-existing name |
| 003a8530 | `FUN_003a8530` | `itfMesMngShutdown` |  |
| 003a8600 | `FUN_003a8600` | `itfMesMngSetAssistSlot` | index->windowIndex, slide->assistSlot |
| 003a8650 | `FUN_003a8650` | `itfMesMngSetFramePosition` | index->windowIndex |
| 003a8710 | `FUN_003a8710` | `itfMesDrawWindowSprite` | frame->spriteFrame |

### G03: the panel frames (itfPanel.c): 43 names

| address | was | now | parameters (list note) |
| --- | --- | --- | --- |
| 003a87d0 | `FUN_003a87d0` | `itfPnlDrawTriangleStrip` | REVIEW RENAME (differs from the batch proposal) |
| 003a90c0 | `FUN_003a90c0` | `itfPnlDispatchDraw` | arg->mode |
| 003a9140 | `FUN_003a9140` | `itfPnlDialogReset` |  |
| 003a9170 | `FUN_003a9170` | `itfPnlDialogOpenStep` |  |
| 003a9230 | `FUN_003a9230` | `itfPnlDialogCloseStep` |  |
| 003a92a0 | `FUN_003a92a0` | `itfPnlDialogChoiceReset` |  |
| 003a92d0 | `FUN_003a92d0` | `itfPnlDialogChoiceOpenStep` |  |
| 003a93a0 | `FUN_003a93a0` | `itfPnlDialogChoiceCloseStep` |  |
| 003a9400 | `FUN_003a9400` | `itfPnlAssistOpenStep` |  |
| 003a9470 | `FUN_003a9470` | `itfPnlAssistCloseStep` |  |
| 003a94e0 | `FUN_003a94e0` | `itfPnlPopupReset` |  |
| 003a9510 | `FUN_003a9510` | `itfPnlPopupOpenStep` |  |
| 003a9580 | `FUN_003a9580` | `itfPnlPopupCloseStep` |  |
| 003a95f0 | `FUN_003a95f0` | `itfPnlRunResetStep` |  |
| 003a9630 | `FUN_003a9630` | `itfPnlRunOpenStep` |  |
| 003a9670 | `FUN_003a9670` | `itfPnlRunCloseStep` |  |
| 003a96b0 | `FUN_003a96b0` | `itfPnlRunIdleStep` |  |
| 003a96f0 | `FUN_003a96f0` | `itfPnlSetGeomStrips` |  |
| 003a9780 | `FUN_003a9780` | `itfPnlSetGeomGradient1` |  |
| 003a9930 | `FUN_003a9930` | `itfPnlSetGeomGradient2` |  |
| 003a9ac0 | `FUN_003a9ac0` | `itfPnlSetGeomQuad` |  |
| 003a9af0 | `FUN_003a9af0` | `itfPnlSetGeomBand` |  |
| 003a9b80 | `FUN_003a9b80` | `itfPnlSetGeomTextured` |  |
| 003a9c00 | `FUN_003a9c00` | `itfPnlSetColorStrips` |  |
| 003a9c30 | `FUN_003a9c30` | `itfPnlSetColorGradient1` |  |
| 003a9c90 | `FUN_003a9c90` | `itfPnlSetColorGradient2` |  |
| 003a9cf0 | `FUN_003a9cf0` | `itfPnlSetColorQuadEdges` |  |
| 003a9d90 | `FUN_003a9d90` | `itfPnlSetColorQuad` |  |
| 003a9db0 | `FUN_003a9db0` | `itfPnlSetColorBand` |  |
| 003a9de0 | `FUN_003a9de0` | `itfPnlSetColorTextured` |  |
| 003a9e20 | `FUN_003a9e20` | `itfPnlDrawStrips` |  |
| 003a9ed0 | `FUN_003a9ed0` | `itfPnlDrawGradient1` |  |
| 003aa000 | `FUN_003aa000` | `itfPnlDrawGradient2` |  |
| 003aa130 | `FUN_003aa130` | `itfPnlDrawQuadEdges` |  |
| 003aa280 | `FUN_003aa280` | `itfPnlDrawQuad` |  |
| 003aa2d0 | `FUN_003aa2d0` | `itfPnlDrawBand` |  |
| 003aa720 | `FUN_003aa720` | `itfPnlDrawDialog` |  |
| 003aaae0 | `FUN_003aaae0` | `itfPnlDrawDialogChoice` |  |
| 003ab2a0 | `FUN_003ab2a0` | `itfPnlSetAssistSlot` | slide->assistSlot |
| 003ab320 | `FUN_003ab320` | `itfPnlDrawAssist` |  |
| 003abb10 | `FUN_003abb10` | `itfPnlDrawPopup` |  |
| 003ac230 | `FUN_003ac230` | `itfPnlDrawNone` |  |
| 003ac590 | `FUN_003ac590` | `itfPnlNoop003ac590` | REVIEW RENAME (differs from the batch proposal) |

### G04: the message tag handlers (frTagTable.c, itfPanel.c): 41 names

| address | was | now | parameters (list note) |
| --- | --- | --- | --- |
| 003ac5a0 | `FUN_003ac5a0` | `itfMesCmdSetPalette` |  |
| 003ac600 | `FUN_003ac600` | `itfMesCmdInsertVariable` |  |
| 003ac6c0 | `FUN_003ac6c0` | `itfMesCmdEndMessage` |  |
| 003ac6e0 | `FUN_003ac6e0` | `itfMesCmdNoop05` |  |
| 003ac6f0 | `FUN_003ac6f0` | `itfMesCmdSetFontSlot` |  |
| 003ac750 | `FUN_003ac750` | `itfMesCmdSetRevealSpeed` |  |
| 003ac7b0 | `FUN_003ac7b0` | `itfMesCmdNoop08` |  |
| 003ac7c0 | `FUN_003ac7c0` | `itfMesCmdSetGlyphEffect` |  |
| 003ac820 | `FUN_003ac820` | `itfMesCmdInsertHeroFamilyName` |  |
| 003ac890 | `FUN_003ac890` | `itfMesCmdInsertHeroGivenName` |  |
| 003ac900 | `FUN_003ac900` | `itfMesCmdInsertHeroFullName` |  |
| 003aca30 | `FUN_003aca30` | `itfMesCmdNoop0d` |  |
| 003aca40 | `FUN_003aca40` | `itfMesCmdNoop0e` |  |
| 003aca90 | `FUN_003aca90` | `itfMesCmdHideLabel` |  |
| 003acda0 | `FUN_003acda0` | `itfMesCmdPlayVoice` |  |
| 003ace60 | `FUN_003ace60` | `itfMesCmdPlayVoiceBank` |  |
| 003ad130 | `FUN_003ad130` | `itfMesCmdWaitFrames` |  |
| 003ad400 | `FUN_003ad400` | `itfMesInsertItemWithIcon` | nameId->itemId, variant->rank |
| 003add30 | `FUN_003add30` | `itfMesCmdNoop21` |  |
| 003ade60 | `FUN_003ade60` | `itfMesCmdNoop23` |  |
| 003ade70 | `FUN_003ade70` | `itfMesCmdSetNpcModelIcon` |  |
| 003adf40 | `FUN_003adf40` | `itfMesCmdNoop25` |  |
| 003adf50 | `FUN_003adf50` | `itfMesCmdNoop26` |  |
| 003adf60 | `FUN_003adf60` | `itfMesCmdNoop27` |  |
| 003ae000 | `itfPanelSelectThresholdTableValue` | `itfMesCmdAddSocialLinkExpWithSound` | wrong-existing name |
| 003ae140 | `FUN_003ae140` | `itfMesCmdNoop2a` |  |
| 003ae150 | `FUN_003ae150` | `itfMesCmdNoop2b` |  |
| 003ae160 | `FUN_003ae160` | `itfMesCmdSetFlag` |  |
| 003ae260 | `FUN_003ae260` | `itfMesCmdClearFlag` |  |
| 003ae560 | `FUN_003ae560` | `itfMesCmdInsertClubName` |  |
| 003ae650 | `FUN_003ae650` | `itfMesCmdSetLabelText` |  |
| 003ae820 | `FUN_003ae820` | `itfMesCmdEndMessageHideLabel` |  |
| 003ae840 | `FUN_003ae840` | `itfMesCmdNoop34` |  |
| 003ae850 | `FUN_003ae850` | `itfMesCmdNoop35` |  |
| 003ae860 | `FUN_003ae860` | `itfMesCmdNoop36` |  |
| 003ae9b0 | `FUN_003ae9b0` | `itfMesCmdInsertWeekday` |  |
| 003aea50 | `FUN_003aea50` | `itfMesCmdSetResourceMotion` |  |
| 003aed10 | `FUN_003aed10` | `itfMesCmdInsertLinkTitle` |  |
| 003aee00 | `FUN_003aee00` | `itfMesCmdSetDefaultRevealSpeed` |  |
| 003aee20 | `FUN_003aee20` | `itfMesCmdHideChoiceIf` |  |
| 003af110 | `FUN_003af110` | `itfMesCmdChoiceAction` |  |

### G05: fields (19 rows)

| struct @offset | was | now | applied |
| --- | --- | --- | --- |
| ItfMesCmdCtx @0x0c | `slot[0]` | `fontSlot` | `fontSlot` (the four named bytes replace 42 `slot[n]` uses in `_frFont.c`, `frTagTable.c`, `itfPanel.c`) |
| ItfMesCmdCtx @0x0d | `slot[1]` | `palette` | `palette` |
| ItfMesCmdCtx @0x0e | `slot[2]` | `effect` | `effect` |
| ItfMesCmdCtx @0x0f | `slot[3]` | `revealSpeed` | `revealSpeed` |
| ItfMesCmdCtx @0x10 | `pos` | `text` | `text`, type kept `s32` (finding 1) |
| ItfMesCmdCtx @0x18 | `stream` | `cursor` | `cursor`, type kept `u8*` (finding 1) |
| FrFontDrawParams @0x0d / 0x0e / 0x0f | `unk0d / unk0e / alpha` | `palette / effect / revealSpeed` | `palette` / `effect` / `revealSpeed` (+ `slot` -> `fontSlot`, finding 5) |
| FrFontDrawParams @0x1c / 0x1d | `unk1c / unk1d` | `newLinePending / newPositionPending` | `newLinePending` / `newPositionPending`, and `ItfMesCmdCtx.layout_dirty` / `position_dirty` (and the dead `FrFontState` view) the same |
| FrFontLineLayout @0x02 | `mode` | `revealSpeed` | `revealSpeed` |
| FrFontLineLayout @0x14 | `scale / scaleFixed` | `depth` | `{f32 depth; u32 depthBits}` |
| ItfMes @0x08 | `font` | `fontData` | `fontData` |
| ItfMesRow @0x18 | `index` | `pageIndex` | `pageIndex` |
| ItfMesRow @0x1a | `count` | `pageCount` | `pageCount` |
| ItfMesChoiceEntry @0x00 / 0x02 | `type / value` | `button / choiceRow` | `button` / `choiceRow` |
| ItfMesPlacement @0x08 | `unk_08` | `pageWaitFrames` | `pageWaitFrames` |
| ItfMesBox @0x00 | `frame[3]` | `frame[3] comment only` | comment: 0 label (kind 7), 1 main window frame, 2 choice frame; only [1] and [2] are drawn |
| ItfMesFrameTask @0x2c | `inner[4]` | `rgba[4]` | `rgba[4]` (33 uses) + `itfPnlSetColor(frame, r, g, b, a)` |
| ItfMesFrameTask @0x40 | `step[4]` | `step[4] comment only` | comment: reset, open, close, idle |
| ItfMesFrameAnim @0x04 | `slide` | `slide comment only` | comment: kind 12 stores the assist slot |

### G06: data

| address | was | now |
| --- | --- | --- |
| 006a1c10 | `PTR_FUN_006a1c10` | `gItfPnlGeomFuncs` |
| 006a1c50 | `PTR_LAB_006a1c50` | `gItfPnlColorFuncs` |
| 006a1c90 | `PTR_FUN_006a1c90` | `gItfPnlDrawFuncs` |
| 006a1e00 | `FUN_006a1e00` | `sItfPnlGradient1Steps` |
| 006a1e60 | `FUN_006a1e60` | `sItfPnlGradient2Steps` |
| 006a24d0 | `PTR_s_Sayonara_006a24d0` | `sItfMesFarewellPhrases` |
| 006a25c0 | `PTR_s_Go_home_006a25c0` | `sItfMesClubNames` |
| 006a2860 | `DAT_006a2860` | (the string literal inlined in frFontCreateGlyphNode) |

### G07: header comments (41)

| address | function | text changed against the list |
| --- | --- | --- |
| 003a2260 | `FUN_003a2260` | yes |
| 003a2440 | `FUN_003a2440` | yes |
| 003a3530 | `FUN_003a3530` | no |
| 003a3680 | `FUN_003a3680` | no |
| 003a4010 | `FUN_003a4010` | no |
| 003a4360 | `FUN_003a4360` | yes |
| 003a4b90 | `FUN_003a4b90` | yes |
| 003a4dd0 | `FUN_003a4dd0` | no |
| 003a4ef0 | `FUN_003a4ef0` | no |
| 003a53b0 | `FUN_003a53b0` | yes |
| 003a5980 | `FUN_003a5980` | yes |
| 003a6380 | `FUN_003a6380` | no |
| 003a6520 | `FUN_003a6520` | no |
| 003a67e0 | `FUN_003a67e0` | no |
| 003a6e30 | `FUN_003a6e30` | yes |
| 003a7120 | `FUN_003a7120` | no |
| 003a7490 | `FUN_003a7490` | no |
| 003a7e90 | `FUN_003a7e90` | no |
| 003a8080 | `FUN_003a8080` | no |
| 003a8b00 | `itfPnlRegist2` | yes |
| 003aa370 | `FUN_003aa370` | yes |
| 003aaae0 | `FUN_003aaae0` | no |
| 003ac240 | `FUN_003ac240` | yes |
| 003ac350 | `FUN_003ac350` | yes |
| 003ac900 | `FUN_003ac900` | no |
| 003ada00 | `FUN_003ada00` | yes |
| 003aec20 | `FUN_003aec20` | no |
| 003af3a0 | `frTagTableReadArguments01` | no |
| 003af460 | `frTagTableReadArguments23` | no |
| 003af5a0 | `FUN_003af5a0` | no |
| 003afad0 | `FUN_003afad0` | yes |
| 003b0030 | `frFontListRelease` | no |
| 003b0620 | `FUN_003b0620` | no |
| 003b0840 | `FUN_003b0840` | no |
| 003b0f50 | `FUN_003b0f50` | no |
| 003b1710 | `FUN_003b1710` | no |
| 003b1920 | `frFontAppendList` | no |
| 003b1b00 | `FUN_003b1b00` | yes |
| 003b22a0 | `FUN_003b22a0` | no |
| 003b3e60 | `FUN_003b3e60` | no |
| 003b3f90 | `FUN_003b3f90` | yes |

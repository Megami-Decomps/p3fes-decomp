# Recovery inventory 132: s14-fixspecs: the verified correctness specs of s13 (items 1, 2, 3, 4, 6, 7, 9) and the s13-aliases APPLY rows

base (`p3fes-complete` 634a5dcf2a, report `merged607.json`), epyc scratch checkout `~/p3decomp/s14-fixspecs`.
Specs: <worktree> + `.tsv` (written against; every `-` line was found again on 607, line numbers shifted by
a few lines in `mdlEffect.c`, `btlAction.c`, `sfl_card.c`, `kwln.c`), aliases: <worktree> (APPLY rows and the ten KWLN-DATA DROP rows).

Every transaction below was built and verified before its commit: full `tools/verify.py` against `merged607.json` (every
`(file, address)` tuple of status, normalized_diff and object_size identical: **0 of 14,049 differ**), `linked_report.json`
(9,396 linked function addresses identical, `demoted_function_count` 3, `asm_fallback_function_count` 3,797, `build_succeeded`),
image SHA-1 `9203646d9aa48ff24eb4ba4b328b02df468a9483`, SLUS SHA-1 `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb`, `reloc_audit --gate` (0 functions
with a wrong call target). `build/cmp.py` (in the checkout, not committed) prints that comparison.

## Commits (in order)

| item | commit subject | result |
|---|---|---|
| 1 | h_sndcom: sSfdCueTable is the 33-record sound allocator work area | MATCH `0010cac0` (532); owner `.o` symbol size 0x60 -> **0x18c** (396, measured with pyelftools); `FUN_0051d5b0(base, count, mode)`; allowlist text updated |
| 2A | promote sHsfdAsyncInitialized to inferred | tag removed, registry inferred, ledger `right high s13fixspecs` |
| 2B (trial) | suspend/resume use sHsfdAsyncInitialized and sSfdThreadIds[0] | **KEPT**: `0010bf70`, `0010bff0`, `0010c050` MATCH; relocations now `sHsfdAsyncInitialized`/`sSfdThreadIds` (`relq.py`); `0010c5f0` stays NONMATCHING nd2 (not a new demotion); image sha unchanged. `src/uttmx.c` / `src/h_cutin.c` copies untouched as specified |
| 3 | gComuLinkPairNames -> gComuUwakiPairTextBase, gSharedItemCounts -> gSharedItemCountsByIdBase | MATCH `003c4040`, `00170760`, `00170860`, `00170c00`; linked symbols stay `0x6a38e8` / `0x831ce0` |
| 4 | heldItemAmount -> heldItemFlags (+ `Y_Misc_ScrCmd_GET_OPENED_BOX_KIND` promoted); btlVoiceSelectBadOverheat -> btlVoiceSelectOrgiaOverheat (+ enum `BTLVOICE_SELECT_BAD_OVERHEAT` promoted, name kept) | MATCH `00424f10`, `00438010`, `0028d5a0`, `002e22a0`; `docs/data/script-commands.tsv` row 417 now `inferred / right` (regenerated with `gen_script_commands.py`, `--check` clean) |
| 6 | kwln: the seven `D_00847Fxx` data refs become `gKwlnRofsInitParams` (0x10), `gKwlnAdxInitParams` (0x14), `gKwlnRofsWork` | MATCH `00198010` (912); all ten HI16/LO16 pairs (LO offsets 3c 58 60 68 cc d8 e4 ec f4 fc) at the same VAs; owner `.o` has OBJECT symbols of size 16 and 20; interior labels 00847f04/08/0c/14 stay as unused address labels in `symbols_recovered.txt`; `fn_ph_refs` -10 |
| 7 | seven provisional constants promoted, four renamed (`MDL_SHADOW_FLAG_PRIMARY_LIGHT`, `_OVERRIDE_MATERIAL_ALPHA`, `PERSONA_FLAG_HEART_ITEM_GIFT`, `SKILL_CAMP_SORT_PRIORITY_FIRST/END`) + four exact literal sites | MATCH `00287cf0` (0xe2), `002a0440` (0xeb), `00272810` (0xfff7), `0015c840` (`SKILL_CAMP_SORT_PRIORITY_END - 1`); `enum_sites.py --check` ok |
| 9 (trial) | DatPc `altEquipments[20]` replaces `altEquipments[4]` + `unused1d0[0x140]` | **KEPT**: whole-tree verify identical, `sizeof(DatPc)==0x364`, five new compile-time offset/size checks; linked image identical |
| aliases | C05, C17, C09a, C09b, C09c, C09d, C37, EVENTa, EVENTb, C18 (2 calls), C23a (4 calls), C02 (scene) | 12 transactions = 40 of the 44 refs; each MATCH. See table below |
| docs | generated docs and readability baseline | `provisional-enums.md` regenerated; baseline lowered |

Expected ratchet movement (spec): `data_provisional` 84 -> **81** (-3), `fn_provisional` 761 -> **759** (-2), `enum_provisional_defs` 536 -> **528** (-8),
`enum_provisional` 2058 -> **2033** (-25), `fn_ph_refs` 1,267 -> **1,217** (-10 kwln, -40 aliases); no count rose.

## Alias APPLY rows (s13-aliases.tsv, 19 rows / 44 refs)

| group | target | refs | outcome |
|---|---|---:|---|
| C05 | datGetSocialLinkLevel (0016dba0) | 3 | applied; `fclpan.py` anchors updated: `fclCombineTypes.h:133` and `mt_evtMessage.c:34` both read `s16 socialLink` now |
| C09a | datPersonaGetHeroPersona (00174a90) | 1 | applied, plan unchanged |
| C09b | datGetScenarioMode (0017d800) | 1 | applied, plan unchanged (`include/Main/datScenario.h` new) |
| C09c | RwMatrixRotate (004c31b0) | 1 | applied; anchor updated to `FUN_004c31b0(f32 angle, void *matrix, void *axis, s32 combineOp)` |
| C09d | kwlnTaskCreate (00194b20) | 9 | applied with two corrections. (1) `fclCombineUpdateTask` (003d03c0) is compiled at `#pragma optimization_level 0`: a named, unused `KwlnTask* task` formal grows the -O0 frame from 0x10 to 0x20 (**MISMATCH nd2**, measured with `fnalign`). It stays `void* fclCombineUpdateTask` (unprototyped, comment says why) in definition and `fclFacility.c` declaration; all other callbacks take `KwlnTask*`. (2) The first run of the gates failed the readability ratchet: the renamed call exposed five literal priorities (`10`, `0x1070`, `0x18aa`, `0x147c` x2) as a new magic key `A:@00194b20:2`. They are spelled `KWLN_PRIO_GAME_ROOT_BASE`, and three new value-checked names in `kwlnTask.h` (`KWLN_PRIO_2D_DRAW_BEGIN_PLUS_12` 4208, `KWLN_PRIO_ETC_DRAW_MINUS_21` 6314, `KWLN_PRIO_3D_ON_2D_DRAW_BEGIN_MINUS_1` 5244), in the same arithmetic style as their neighbours (no retail task names are claimed) |
| C17 | pscPanelSetColor (0020cc80) | 2 | applied; the plan's signature became `PscModel*` (`gc_model.h`) between 603 and 607, plan edited accordingly (`leafColor` is `RwRGBA`, alpha expression kept) |
| PANEL | sflDataSetup{Layout,Frame,Quad}Panel | 4 | **skipped: already done by gates 604-607** (`sfl_card.c:2301-2317`, `fclCombineEffect.c:545` use the names, `sfl_result.h:117-119` publishes all three) |
| C37 | itfMesMngDestroyHandle (003a3060) | 4 | applied; the collateral anchor now reads `void itfMesMngSetRowState(s32 windowIndex, s32 state);` (guard only, not edited) |
| EVENTa | nmMesWindowOpenCurrent / ReleaseCurrent / CurrentOpenState | 4 | applied, plan unchanged (`include/nmMesWindowCurrent.h` new) |
| EVENTb | fclMiscSetDoneFlag (003c8f20) | 4 | applied, plan unchanged (`include/Event/Fcl/fclMisc.h` new) |
| C18 | sflCardStartReturnAnim (00258140) | 2 | applied by hand: the same-unit forward and the two empty calls only (the resource/rotation calls of the reverted transaction, 00258630 nd666, untouched) |
| C23a | btlFormationGetScale, btlFormationDispatchPacketNew x2, btlSoundCreateCuePacket | 4 | applied by hand: the three visible prototypes replace three local extern views; `0028df00` untouched |
| C02 | MT_Scene_GetScene (003b5cf0) | 5 | applied by hand, scene only: `mt_misc.c` includes `Scene/mt_scene.h`, the word `GetRes` forward goes, `sceneObject` is `MtScene*`. The header's `MT_Scene_WrapAngles(float*)` made the one call `MT_Scene_WrapAngles(&angles)` an illegal conversion; it passes `&angles.x` now (same address, the spelling of every other caller). BGM part (`00395270` nd23) not touched |
| KWLN-DATA | D_00847F00..F50 | 10 | item 6 above |

## Not done (held, as instructed)

* **Item 5 (P01)**: no diagnostic edit, nothing committed; the spec says no standalone commit.
* **Item 8 (nmCmdList / fclMisc TU boundary)**: nothing done, including the optional annotation.
* Aliases outside the 19 APPLY rows (HOLD/TRIAL/V-*) are untouched; `PANEL` skipped as above.

## Overlap with other s14 batches (merge awareness)

The spec sites sit in files other batches rename in; I touched only the cited lines. Same-site risk: `007cdf24` (2A), `006a38e8`, `00831ce0`
(3), `00424f10` (4A) and `002e22a0` (4B) are also `s13-provrev` ACCEPT rows, the seven constants of item 7 are `s13-enumrev` rows. Whichever batch lands second
has to treat them as already done (the registry lines here say `inferred` + `right high s13fixspecs`; the renamed identifiers are the final
spellings of the specs). Files touched outside the spec's own paths: `kwlnTask.h` (three priority names), `mt_misc.c`/`mt_evtCutin.c` (C02, `src/Event`), `btlAction.c`, `sfl_card.c`.

## Gate results

Run on epyc (`podman` p3decomp-ci) at the tip, after the last source change:

| gate | result |
|---|---|
| full `verify.py` vs `merged607.json` | 14,049 rows, **0 differ** in (status, normalized_diff, object_size); MATCH 10,247 / NONMATCHING 3,800 / STUB 2; first-party 8,238 MATCH / 7 NONMATCHING; 0 COMPILE_ERROR |
| `linked_report.json` | build_succeeded, 9,396 linked functions, identical address set, demoted 3, asm fallback 3,797; image SHA-1 9203646d.. and SLUS SHA-1 3929cd7c.. unchanged (`ninja` checksum OK) |
| `reloc_audit --gate` | 0 functions with a wrong call target |
| `provisional.py check`, `enums` | 839 names, 166 fields, 528 constants, 0 problems; `docs/provisional-enums.md` regenerated |
| `readability --gate` (+ `--update`, `--write-docs`) | no count above the baseline; lowered: data_provisional 84->81, fn_provisional 761->759, enum_provisional_defs 536->528, enum_provisional 2058->2033, fn_ph_refs 1,267->1,217 |
| `name_audit --gate` (name truth), `name_dupes --gate`, `defuse_check`, `return_audit`, `plausibility_audit` (all flags incl. `--argcast`) | pass; 4 stale `name_dupes_allowlist.txt` lines deleted |
| `ninja protos lint literals data reloc defuse readability protonames` | pass after `proto_conflicts --update` (six baseline lines whose declarations now agree), `protos_lint --write-baseline` (3 units below baseline, CRLF kept), `proto_names lint --update` (1 line); no baseline line added |
| `enum_sites --check`, `gen_script_commands`, `gen_data_tables_doc`, `gen_binding_index`, `gen_modder_joins --check` | ok (one data-tables selector adjusted, see below) |
| `eol_check.py` | 75 changed files, 0 wrong line endings |
| `pytest -q tests` | 1,732 passed, 4 skipped; the one failure (`test_enum_sites.py::test_wave6_header_shapes`, pins the KWLN_PRIO value set) was fixed with the three new values (4208, 5244, 6314) and re-run: 69 passed |
| `progress --check-dir` | consistent (99.79 % game code, 8,238 of 8,245) |

Gate fallout worth knowing: (1) `config/data_tables/data-tables.md.in:64` selected `fclFacility.c#fclMisc`; `EVENTb` adds `#include "Event/Fcl/fclMisc.h"` to `fclFacility.c`, which the selector sees as a second `fclMisc` line, so it is `#fclMisc~2/2` now. (2) C09d: see the table (frame size at -O0, priority literals). (3) `docs/readability.md` regenerated.

## Orpheus references (`git grep -w NAME origin/main`, Orpheus `d0a3ddbb3`, `parked/` excluded)

Searched: every old identifier and its `FUN_`/`func_` spelling of the 44 alias refs, `sSfdResumePending`, `sSfdResumeThreadId`,
`sHsfdAsyncInitialized`, `gComuLinkPairNames`, `gSharedItemCounts`, `heldItemAmount`, `btlVoiceSelectBadOverheat`, `D_00847F00..F50`,
the old constants, `unused1d0`, `altEquipments`. No hit: `sSfdResumePending`, `sSfdResumeThreadId`, `sHsfdAsyncInitialized`, `gComuLinkPairNames`,
`gSharedItemCounts`, `btlVoiceSelectBadOverheat`, `MDL_SHADOW_FLAG_*`, `PERSONA_FLAG_HEART_ITEM_ROLLED`, `SKILL_SUPPORT_*`, and every alias address except the three below.
The hits, and what each needs on the repin (none is a decomp edit):

| Orpheus place | identifier | what to do |
|---|---|---|
| `config/port_symbols_manual.txt:65` (+ comment :60-62), `docs/p3/bug-classes.md`, `UPSTREAM.md`, `tools/p3/audit_statics_xunit.py:315` | `sSfdCueTable` (name kept) | line :65 -> `sSfdCueTable 0x008338B0 data  # h_sndcom.c: 33 x 12 bytes of allocator work for FUN_0051d5b0`; `src/platform/sound/ps2_sndcom.c:144-154` uses a port-owned heap, not evidence of a host overwrite. The local type is now `HSndAllocBlock[33]` (the `HSfdCueEntry` copies elsewhere are unchanged) |
| `tools/p3/oracle/fields.json:6569` | `heldItemAmount` | regenerate with `gen_fields.py` (field is `heldItemFlags`, same offset 0x1ac, u16) |
| `tools/p3/oracle/fields.json:5499-5517` | `altEquipments` count 4 + `unused1d0` | regenerate: one `DatEquipment[20]` count=20 esize=20 size=400 at decimal 384; the next field starts at 784 |
| **`tools/p3/oracle/state_diff.py:47`** | `"gPcs[0].unused1d0": "inputs: the hero's name (second copy)"` | **HAZARD (item 9)**: the key stops existing. **Do not** rename it to `gPcs[0].altEquipments`: `state_diff.py:184-192` normalizes indices to `[*]`, so a blanket exception would hide genuine party equipment changes. Restrict the exception to the proven bytes of the nominal pcId-0 alias (`datApplySaveImage`, `g_data_2.c:400-405`, retail 00179118..ac clears/copies `[00833bb0,00833bc2)` and `[00833bd0,00833be2)`, clears `[00833bf0,00833c14)`) or leave the difference visible. Verify that a real pcId 2 equipment mismatch still reports DIFF |
| `config/port0_views.tsv:23,102` | `FUN_003a3060` (fclFacility.c, nmCmdList.c rows) | the exact-text rows no longer match (C37 uses `itfMesMngDestroyHandle(s32 mesHandleIdx)`); retire the rows, check the `windowIndex` vs `mesHandleIdx` header spelling |
| `config/mirror_fixes_late.txt:129-130`, `tools/p3/callshape.py`, `docs/decomp_followups.md:637` | `FUN_004c31b0` (float-first spelling) | the decomp now calls `RwMatrixRotate(&work->matrix40, &translation, 180.0f, rwCOMBINEREPLACE)` (C09c): the two late rows that make the mirror spell it matrix-first are stale (retire, prove with `mirrorequiv.py`); the `rt2d.c` float-first callers in `docs/decomp_followups.md:650` are not touched |
| `tools/port64/gptr_rewrite.py:1323`, `docs/p3/WINDOWS.md:99` | `D_00847F00` (`extern void D_00847F00(void)` used as an address) | **HAZARD (item 6)**: the decomp now declares `KwlnRofsInitParams` / `KwlnAdxInitParams` structs with target-sized pointer members (`void* work`, `const char* root`) and `sizeof == 0x10 / 0x14` guards. On a 64-bit mirror the guards fail unless the pointer rewrite maps those members to 32-bit EE words; check the mirror's pointer conversion and its manual symbol generation (`gKwlnRofsInitParams`, `gKwlnAdxInitParams`, `gKwlnRofsWork` at 00847f00/10/50). `src/platform/files/sce_rofs.c:7-11` documents `{6, 4, 0x3D2, work buffer}`, which is not the retail tuple `{6, 3, 0x344, 00847f50}`: fix separately |
| (no hit, but the item-3B hazard) | `gSharedItemCountsByIdBase` (00831ce0) | **HAZARD**: the name is a *biased base*: element `itemId` for pcId -1 lands at 0x00831ce0 + 2*itemId, so item IDs 4000..4299 start at **0x00833c20 = `gDatNameWork.saveBlock`** (the 0x258-byte save chunk 0x1001). Never allocate a second array under this name or rebase it: on the repin verify that the shared counts round-trip through the save chunk (`datBuildSaveImage` 00177db0, `datApplySaveChunk` 00179360) |
| (no hit, item-3A) | `gComuUwakiPairTextBase` (006a38e8) | biased base = `gComuLinkTitles + 2 pointers`; the (6,6) entry is 0x006a3990. A mirror that sizes the symbol from its name would misplace it |
| (port behaviour, item 2B) | `sHsfdAsyncInitialized`, `sSfdThreadIds[0]` | source-built mirrors previously saw two separate zero-initialised statics, so the contributor suspend/resume never ran; now it runs. Run the port threading regression check on repin |

Also on the repin: `src/platform/sound/ps2_sndcom.c` and the `HSfdCueEntry` rows in `tools/p3/diffbuild/ubsan_bounds.py` are unaffected (name and bounds of the 16-entry `sSndCueTable` unchanged).

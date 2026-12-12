# Recovery inventory 96: a6engine: reviewed engine magic numbers, tier B

a work branch, started 2026-12-11 22:23 EST at green 593 (`00bb3aec7f`). Input: <worktree> (SHA-256 `e2f3158a1b96536a349af5df3f5670631eacb545a28278e20057dd1865f68bba`) and the corresponding review note. Numbers below are `input_row`, not physical JSONL lines. Scope is the reviewed **literal**, not other uses of its value, including adjacent state assignments. No change to the accepted-numeric list or any name/provisional ledger.

## Reconciliation

| Input disposition | Rows | Sites | Result |
| --- | ---: | ---: | --- |
| HIGH single identifiers | 399 | 807 | scoped `enum_sites` edits |
| HIGH expressions | 6 | 11 | by hand, no placeholder aliases |
| HIGH manual TMX split | 2 | 3 | by hand, see below |
| MEDIUM held | 46 | 100 | not applied |
| LOW held | 50 | 99 | not applied |
| Numeric candidates | 20 | 184 | not applied |
| Cross-owner manual notes | 14 | 73 | no parallel conversion |
| **Total** | **537** | **1,277** | **407 rows / 821 sites applied, 130 / 456 explained** |

- Held MEDIUM: 51, 73–74, 97, 100, 106–107, 110, 114, 120–125, 213–215, 241–242, 253–255, 268, 270–273, 275, 277–279, 284–285, 364, 366–368, 370–372, 418, 445, 447, 449–450. No provisional approval assumed. In particular, neither the conflicting channel-4 roles nor the provisional scheduler band marker at 2070 is a general selector.
- Held LOW: 231 (spawn argument 4 mixes texture use and discarded pointers), 301–349 (backend commands, portraits, typed assets and other unconfirmed values). Numeric 1–20 remain candidates only. Cross-owner 522–528 belong to battle and 529–535 to field; their `owner_id` is in the review.
- Outside the manifest, the review explicitly calls six keys / 20 literals **follow-ups, not approvals**. No substitutions: `H_Snd_StopChannelFade:0` (1; active source unresolved), `:2` (2; fade frames), `H_Snd_StopSeCue:1` (1; slot ordinal), `kwlnTaskInitEx:3` (12; destruction delay), `H_Snd_StartAfsTrack:0` (2; bank, not channel), `C:H_Snd_GetCurrentBgmId` (2; candidate `HSND_BGM_ARIA_OF_THE_SOUL`, not a reviewed getter rule).

## Definitions and selectors

258 new names in 17 owner headers (257 for the automatic rows and `TMX_VERSION_2`). The 405 approved enum rows include 105 resolving to existing identifiers and 300 missing definitions: 294 now resolve to new definitions, the remaining six are expressions. The dry run and the write used `tools/manifest_render.py` after the header blocks, with the six expression rows marked manual in the execution copy. 102 family + 161 rule records appended; row 486 reuses `pssstatuspakfile-call` on `psStatusSpriteInit`. The 800-row execution manifest reconciles to 662 automatic entries (399 enum + 263 records) and 138 explained (the 130 above plus 8 by hand); no render errors or warnings. The `a6e-NNN` suffix starts with the first input row in that scope. A family may be a reviewed subset of a header's values. No automatic access to sibling values or 0/1 conventions.

| Rows (HIGH subset) | Sites | Basis and guard |
| --- | ---: | --- |
| 21–54 | 143 | Trail interpreter, ribbon queue, node, emitter and track path flags are different words. Check PTank stream selector separately from write access and UV instance dirtiness. Keep `lockedSinceLastInst` writes. The number layout callback centres the run after counting separators; share `FCL_NUMBER_ALIGN_CENTER` in `fclRound2Ids.h`. |
| 55–77 | 40 | Answer bust remap, SLPM filenames, movie dimensions and HD/BD/SQ load order. Slot steps 2/3 are not the save sequence. `H_MEMCARD_RESULT_PROBE_9003` is a CheckCard role, outside the broad step enum. |
| 78–119 | 82 | Match the SQ directory and game trigger with original bank and group; argument 1 is a replacement slot. Group 6 and 8 selectors and their sequences are read from the same unedited call. Names are not audio-content claims. |
| 126–136 | 29 | Root lifecycle, separate task flags and scope, setter mask `0x0ffffff0` reserves both nibbles. |
| 137–199 | 83 | Signed Maestro frame separator `-2`; scene voice selectors distinct from actors. Message node, operation step, result, window phase and state are separate switches, not nested card errors. |
| 200–276 | 121 | Cue/bank readiness, borrowed entries, attachment, binding and MatFX selection. 222/228/239 use reviewed `MDL_EFFECT_BIND_CHILD_TREES`: build/clone/destroy `MdlEffectRoot`, not primitives. Retain `0x80000000U` and unsuffixed `0x6fc009fc00a` (64-bit CLAMP_1, U 0–639/V 0–447). |
| 280–300 | 24 | COMSE group 0 trigger names outside the unrestricted cue family; field editor's outer switch only (`k_vpad.h`). Reuse SCE open flags from `cri/ps2/sifdev.h`; raster bits below. |
| 350–369 | 25 | Model guards, retail movie table and file-backed event ADX role, not generic channel 3. |
| 373–443 | 164 | Priorities identify scheduler slots by retail task label or explicit offset, not the role of every occupant. Match only the reviewed priority argument, files and literals, not delays or auto-priority. |
| 444–488 | 66 | Model/attachment flags, party model and cut-in selectors; repeated comparisons preserved. Fifth PSS archive sprite is an additional sheet, not specific artwork. |
| 489–521 | 41 | Fusion skills from the skill table; separate TMX palette and pixel formats. |
| 536–537 | 3 | Manual TMX split. |

The first compile trial exposed duplicate `HSfdImage`/slot views when including `h_uttmx_types.h` in `h_sndcom.c`. `HSfdDecodeState` lives in the already included `hsndIds.h` instead; no struct change. The corrected trial on the 80 edited source files: 4,484 functions, 4,478 MATCH / 6 NONMATCHING, no status or normalized-diff change against `merged593.a4.json`. Independent definition scan and constant evaluation: 336 referenced names, one definition each, all 407 values correct. No vendor source changes. A parameter-name-only fix to a project-written SDK declaration is described below.

## Exact sites

`tools/enum_sites.py` commit `1e27552923` adds two opt-in `flagbits` options. The draft without them would also edit 12 unreviewed complemented tests/clears, and miss the mesh write through `(*geometry)->`. `positive_only: yes` excludes `~receiver & bit` and `&=` clears; `indirect: yes` retains the dereference for receiver matching and the long-OR backreference. Tests cover defaults, guard rejection, different receivers and round trip. On the same headers before/after the tool patch, `--check` clean and `--unnamed --json` identical by `cmp` (JSON SHA-256 `466a980f1464fc507516a08cbb0ba23a6786e1b8cc95969383cfd82fa8eaf0ef`, stdout `7565b4fd8e5711b06a33d091fd4a6e7e6394396d9df3d004148c395ca40801c9`). 63 targeted tests passed.

The selected rules produced exactly 807 matching `(file, line, column, literal, final, rule)` edits before writing. Independent byte replay from the original `site_refs` and `site_tokens` (including same-line multi-argument replacements) reproduced all 821 changes on 90 keys in 80 files, allowing only 38 added includes. Manual proofs:

- 212: `owner->cue->flags &= (0xffff & ~MDL_CUE_REQUESTED)`; 274: OR the existing ZTEST/ZWRITE bits; 276: five long assignments retain `& (0xffff & ~MDL_FLAG_NODRAW)`. No widening or unrelated clear changes.
- 293–295: `RwRasterCreate` argument 3, camera texture + external + 1555 (`0x185`), texture + PAL4 + 8888 (`0x4504`), texture + external + 8888 (`0x584`, twice).
- 536: `h_sndcom.c` 797 and 886, both `switch (stream[0x16])`, decode 16-bit depth / RGB555 with `TMX_PSMCT16`. 537: 783 compares `stream[0]` with `TMX_VERSION_2`. The same array key, file and literal 2 cannot distinguish those offsets. No array-wide rule.

### Reconcile `verify-sites` (593 before → all 821 changes)

`verify-sites` on the original review reports 818 conversions and 13 differences. Three are 536/537 above: it ignores `kind: manual`. The other ten are ordinal shifts. A new macro can have **no** `named` record. When the next site has an enum record, the verifier consumes it at the earlier approved position. This happens after row 280 in `_h_camp_status.c` and `fclShop.c`, 282 in `fclCombine.c`, and 77 in `mc.c`. Keeping these specific roles out of the broader legacy enums also prevents `memres` and `r5e3-uisound` from selecting other, unapproved sites.

All ten lines checked before and after, byte-identical (the two +1 file shifts are includes). For `sdkSndStartStream:3` the table quotes the last argument. These are **not** missing conversions or additional edits.

| File | Before → after line | Before = after |
| --- | ---: | --- |
| `src/Camp/_h_camp_status.c` | 4627 → 4628 | `NMUI_SOUND_CURSOR` |
| same | 4728 → 4729 | `4` (battle SE group 2) |
| `src/Event/Fcl/fclCombine.c` | 1380 → 1380 | `NMUI_SOUND_CANCEL` |
| `src/Event/Fcl/fclShop.c` | 4728 → 4729 | `NMUI_SOUND_CUE_3` |
| same | 4768 → 4769 | `4` |
| same | 5066 → 5067 | `NMUI_SOUND_CANCEL` |
| same | 5107 → 5108 | `6` |
| same | 6368 → 6369 | `NMUI_SOUND_CANCEL` |
| same | 6547 → 6548 | `6` |
| `src/mc.c` | 723 → 723 | `case H_MEMCARD_RESULT_UNFORMATTED:` |

Independent AST proof (<worktree>): translate all positions by the exact inserted includes and literal length changes, then compare multisets of (file, line, column, key, context, value, annotation) rather than group ordinal. The 18,590 original literals less exactly the 821 authorized positions give all 17,769 final literals. All 17,275 original named records survive; all 386 additions lie at the reviewed positions. No extra or missing edits. The 435 sites without a new record include macros as well as composite expressions.

### Merged-tree site proof (594 → `827933ae07`)

Merged `a24935d3aa` before final gates. All 405 reviewed site hashes still match on unedited 594. Replaying the exact edits over 594, with line numbers translated over unrelated changes to 38 of the 80 source files, produces the merged source byte-for-byte. The census now goes from **18,589 to 17,768** literals, **17,276 to 17,662** named: exactly the same 821 conversions, no other changes. The two inserted `mdlManager.h` flag definitions move the anonymous record in `MdlRuntimeData` from `277:5` to `279:5`; the entire declaration is otherwise identical. This single declaration location was translated for the key comparison.

`verify-sites` reports 818 conversions and 15 diagnostics on that comparison. They are the same 13 above plus the old/new halves of that one key change (`src/Graphics/Model/mdlManager.c:3378:61`, still `mdl->runtimeData.cueState.mode == MDL_EFFECT_LAYER_IMMEDIATE`). All ten unchanged lines checked again: for `fclShop.c` add 3 to both columns in the table (4731, 4771, 5069, 5110, 6371, 6550 before); other files unchanged. The three manual TMX positions are now 849, 938 and 835, respectively. The stock verifier's 430 “gone” count is ordinal-based, not a count of expression sites.

## Gates

On epyc (`~/p3decomp/a6egate`, `p3decomp-ci`, inputs `827933ae07` and `cd25b8bdde` vs green 594 the baseline report): full `tools/verify.py` status and normalized-diff identical for all **14,049** functions: 10,247 MATCH, 3,800 NONMATCHING, 2 STUB, zero compile errors; first-party 8,238 MATCH / 7 NONMATCHING. **Zero MATCH skips.**

Before the declaration fix: force-split, build and both checksums OK (image `9203646d9aa48ff24eb4ba4b328b02df468a9483`, SLUS `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb`); link report identical including all three existing demotions; progress unchanged. Literal and data audits passed, as did the prototype-conflicts gate. Reusing `cri/ps2/sifdev.h` for `h_cdvd.c` exposed three `proto_names` disagreements for `sceSifLoadModule`. With project approval, `cd25b8bdde` aligns just the parameter names in that project-written shim (`filename, args, argp`) with `sce/sifdev.h`, unchanged signature. Rerun `proto_names.py lint --gate`: 751 existing disagreements, 0 new, 0 copyable. Full verify and `enum_sites.py --check --rows` repeated clean (399/399, no errors/warnings).

Repeated the 594 site proof after the shim fix: same exact 821 conversions; all 405 approved enum site sets unchanged before application. `readability.py --gate` passed: `magic_site` **16,038 → 15,208** (−830), `magic_key` **1,227 → 1,146** (−81). This debt measure counts keys at or above three literals; the raw reduction is exactly 821. Per the parent's train instructions, all remaining generic gates, full pytest, and the shared readability ratchet/docs update run on the integrated tree, not committed here.

## Orpheus references

No identifier was renamed. `git grep -w -F` for all 258 new identifiers at Orpheus `origin/main` (`79c3f3b9e`, excluding `parked/p4`) found no collisions. No Orpheus edits.

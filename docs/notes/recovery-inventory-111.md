# Recovery inventory 111: A8: reviewed names and follower queue boundary

a work branch (`8173abcd0e1a54580d7cbb4d6defe1de8c36808e`), 12 Dec 2026 EST. One epyc checkout, `~/p3decomp/a8apply-names`, in the CI image. This is an apply batch, not a merge. Inputs: `names/a8rev-names.{md,tsv,jsonl}`. The TSV and JSONL SHA-256s were `ed76a85e27412d40c8935d96bd256d052e96c70aa1e0f7337b592593eeeb298e` and `f9a5c103c4c5f256a69cb113fac2f9293ec175d4340396c6bbfe84fd3200adba`.

## Scope and receipts

| Reviewed disposition | Applied | Boundary |
| --- | ---: | --- |
| Approved (161) | 9 fields and 152 existing-name rows | 840 literal sites. T08 is **only** the six memory streams in `mdlManager.c`. |
| Manual (91) | 66 defines, 8 parameter/local rows, 16 composites and one split | 70 expressions plus 10 split sites. A definition is not permission to convert a held consumer. |
| Held (117) | No original held row rendered | 115 conversions (480 sites) remain held; the old T45 definition and dependent row were replaced as instructed below. |
| D01 (TSV only) | 1 boundary correction | 9 biased expressions; no new object. |
| X01–25 (TSV only) | 0 | No alias, prototype type, call target or carrier changes. |

`456f7f40` installs 67 definitions in 21 owner headers, including T45. The replacement ID is `const:include/Kosaka/Field/k_fldrc.h#HBN_HIT_OLD_VERSION_CUTOFF`; the consumer's header and dependency change with it. `k_dungeon.h` was not touched. Only `k_vpad.c:2294:31` names the HIT warning cutoff (`0x10003`), not the ENV warning or any layout test. The execution manifest keeps all other dispositions and receipts. No MATCH skips.

`2162f364` converts **921 literals in 64 files**. `fclFacility.c` includes the resource packing owner for the unity parts; `y_stparts.c` includes the field-character packing owner. The existing macro operands stay in order. T40 covers eleven operation tests. T42's ten 40s are nine script minima and only `k_field.c:658:29` as the exclusive effect bound. No selector in `enum_rules.txt` can express the reviewed byte coordinates. We used the coordinates themselves, not a file/value scan, a new broad rule, or `--check --rows` as an edit guard. No numeric waiver.

The fresh full stamped before census reproduced all 85 keys, their address identities and all 1,664 positions, including the 153 withheld and 110 numeric sites. `manifest_sites.Index.select` checked the tokens, key/value/context and per-row hashes for all 285 conversion receipts. Full coordinate SHA-256 `e1c8159704ae7b0d56657fe7196f2802314325d0b9a3483a4aa3ca0a27d1ef8b`; selected SHA-256 `0b638bf6aa55a80820fea0ed89358873f3963e4eca9d6a49fdf0f007e3c6f9a9`. The renderer dry run accepted all 152 enum rows. Hand definitions were checked for collisions and value, not submitted as tagged enumerators. A libclang in-memory array-bound probe checked every distinct applied expression/value/reference group per root (532 checks in 56 roots across both arms, zero probe errors). The pre-existing TU error diagnostics under this non-retail parser were identical as multisets (1,608 before and after); the real MWCC verify is the compile gate. A separate probe of still-held consumers found no `CAMP_FONT_I_FONT02B` route in `br_hero.c` (T10–12/52); no speculative include there. The three T08 filename calls still have incompatible forwards. Other existing-name visibility holds: T03, T30, T32, T35–36 and T55 mode 2. None of the 68 remaining definition-dependent rows was released.

**Guard check.** Comparing all family value maps against the original headers found two expansions, no displaced names. `kwlnprio` gained 4184 (T48: `K_Support_CreateFieldIconDrawTask` argument 2, also selects mode 1 in `k_support.c:946–964`) and 7378 (T46: `H_Maestro_CreateTask` argument 1, forwarded in `h_cutin.c:1217–1233`, one below ETC_DRAW_END). `mdlefftex` gained indices 18 and 19, for `be_0019` and `be_0020`. Scanning the 47 existing rules for those families found no new priority candidate and exactly **five held T76** matches in `mdlEffect.c` at lines 15400, 15820, 16237, 17050 and 17560, all at column 46. The tokens and names match the held receipts. Do not run a blanket apply; the five fallbacks remain numeric.

Exact proof on the literal-only step, before changes to the keys themselves:

```text
python3 tools/manifest_render.py verify-sites build/execute.jsonl --before build/before.json --after build/converted.json --before-ref 8173abcd0e --after-ref 2162f364 --status approved manual
site-set check: 921 approved site(s) converted (170 without a named census record), 0 problem(s)
```

The 170 are checked by replacement spelling, not counted as missing. From this step to the final tree the raw multisets stay at 11,961 literal and 22,613 named points. We projected each token through the edits and compared both multisets including file, line, byte column, key, context, value and hint (or naming kind), with only the key remappings below. No other change. The thresholded dashboard differs: 648 keys / 10,262 sites at 597, 618 / 9,338 after literals, 618 / 9,340 after D01. The next train regenerates the baseline and dashboard.

## Spelling changes

The libclang scan of 212 source files in both arms found 76 typed spellings. All 74 field coordinates in the review matched. `btlPacket.c:126–127` also declares the identical 20-byte `BtlUnitPacketColorFade` from `btlUnit.c:216–226`; both definitions follow the typed plan. With 25 hand spellings, that is 99 reviewed tokens plus two duplicate declarations. All nine offsets checked, including the two facility offsets via the actual `fclFacility.c` root, not the incomplete standalone part. Both packet groups edit `btlUnit.c`: the joint renderer correctly refused the overlap. Dry-rendering separately by struct and using one `rename_fields.build` for both views gave the exact expected byte edits, applied together with the formals.

| Rows | Evidence and limits |
| --- | --- |
| N01–04 | `psStatusStart` and `FclMisc9850Work` +0xc/e: `fadeInFrames`, `fadeOutFrames`. The signed clamp and the two rise/fall divisors in `fclMisc.c` agree. Both forwards updated. |
| N05 | `fclDrawNumberColor` forwards `flags` separately from glyph spacing and returns the measured width; the glyph code tests grouping and centering. |
| N06–11 | `btlUnitCreateColorFadePacket` stores `alphaDuration`, `rgbDuration` at +0xc/e. The update divides and masks the channels separately. Both packet views, the header and the argument summary agree. |
| N12–13 | `BppParamLayout6.shockFrame` is randomized and wraps at 20. `BrpParamWork.statGainFadeFrame` controls the hold/fade while `frame` advances independently. `--rekey` kept 25 and 3 literal events respectively, same owners and counts (`fa7f051e`). |
| N14 | Only the lower-case `func_004f1ed0` forward's fourth parameter: `flags`. The callee ORs `0x18`; stride `0x24` is separate. No ABI conclusion. |
| N15–17 | `btlAction.c:4443` passes `skillId`. Erebus checks the encounter separately and latches that skill or -1 in `Battle.erebusReciteSkillId` (+0xb5c). The camera reads `reciteSkillId`. T79 had already named all four switch labels on the old key. Seven selector and four recitation **named** points follow the local renames. The four-case literal identity retires at baseline regeneration. Source case order, unsigned reset view, other union members and provisional function verdict unchanged. |

## D01: one three-byte formation queue

`gSmapMiniMapSprites` at `0x7ce6e4` is a word (`4302f0`), so `e7` is not a second object. The follower constructors exclude slot zero and stop before four. Assignment, clears and place searches use `s8 gYFollowerQueue[3]` at `0x7ce6e8..ea`. The nine one-based consumers now index the same array at the original slot minus one. No pointer before the array, no change to the destroy-task dereference, casts or storage, and no claim on `eb`. Retired the false `gUnitSlotFlag` binding and source row, synchronized the three dependent evidence texts, kept the e8 registration and its runev3 promotion. There was no e7 ledger row.

`y_misc.c`: 167/167 MATCH. The nine `R_MIPS_GPREL16` addends `0xffff` resolve at GP `0x7d2cf0` to immediate `0xb9f7` (`431640 4317a8 434644 4349e0 436640 43671c 4369dc 436b2c 436e44`). Eight zero addends give `0xb9f8` (`434c98 434cfc 434e18 434f84 436fe8 437090 43721c 4372c4`). All 17 instructions checked in the linked ELF, all eight containing functions linked from C.

`d27c1606` makes the boundary correction. The separately authorized **identity migration (data boundary fix)** (`2dbd6b42`) accounts for two previously subthreshold comparisons. The six `G:@007ce6e7[]` switch cases (`y_misc.c:4955,4976,5709,5729,5781,5825`) and two already present `G:@007ce6e8[]` comparisons (`:5837,5846`, below the three-event threshold) now have one owner, `G:@007ce6e8[]`, count 8. All eight move up one line with the redundant extern gone; the six change key, the two do not. After this projection the SHA-256s of the sorted raw tuples before and after are identical: literals `24c964d0b43498b7a7a397f7aea06ea691a423309db092e0884cf2790f5e463b`, named `cffe697b31a7dcfca599aa822bbb6f72a4de383cf426533e3492f756307f89f7`. No new literal, no baseline JSON change.

## Five follow-ups, not converted (597 coordinates)

* T28 `k_fldFBN.c:116:69` and `k_vpad.c:1583:56`: `FLDFBN_EDITOR_MODEL_ID` for `field/editor.RMD`, not the equal-valued FOBJ sentinel.
* T75 `k_event.c:1523:54` and `:2269:50`: `FLD_ANIM_ENEMY_STRIKE`; `:1998:55`: `FLD_ANIM_PC_ATTACK`. Separate receipts required.

## Orpheus references

`git grep -w` at `origin/main` `e39299a78`, excluding `parked/p4` and the decomp submodule: no `gUnitSlotFlag`, `gYFollowerQueue` or `startFrame` hit. Generic `width`, `height`, `duration`, `phase`, `state`, `stride`, `param` and `encounter` hits are not references to these bindings. The owner/function search found `BrpParamWork` in `docs/p3/M3-REPORT.md:414` and `tools/p3/commented_statics.py:14` (static placement), `func_004f1ed0` in `overrides/004a6eb0.c:14` and `tools/p3/data/override_map.tsv:468`, and `btlUnitCreateColorFadePacket` in `tools/p3/data/twinmap.tsv:1612`. Their symbols and layouts did not change. No port edits.

## Gates

Evidence: <worktree> retains the execution manifest, censuses and proof logs. `before.json` = 597; `converted.json` = `2162f364`; `prequeue.json` = `fa7f051e` source; `named.json` = D01 source. `9509eeed` subsequently clarified only the panel archive comment; verify, build and the readability gate ran again on that tree.

* Full `verify.py` vs `merged597.json` at `9509eeed`: 14,049 rows, 0 changes to status, normalized diff, object size or window. 10,247 MATCH / 3,800 NONMATCHING / 2 STUB; first-party 8,238 MATCH / 7 NONMATCHING. Of 134,468 relocation records only compiler-local label numbering (1,170 in `fclFacility.c`, 107 in `y_stparts.c`) and the nine documented GP bindings differed in the offset/type/symbol/immediate/addend comparison.
* `configure.py --force-split`, `ninja`, `ninja data`, `link_report.py`, `progress.py --check-dir`: passed. All 367 tables compared, none skipped. Linked report equal to: 258/258 units, 9,396 functions from C, 3,797 retail, same three demotions. Loadable image SHA-1 `9203646d9aa48ff24eb4ba4b328b02df468a9483`; all 9,096,860 ELF bytes equal to retail, SHA-1 `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb`.
* `enum_sites.py --check`: 887 families, 1,102 file rules and 488 Python rules, no problems or warnings. Exact replay above passed again. Name duplicates, truth and provisional checks passed (epyc lacks a P4 checkout, so `p4-body` / `p4-weak` skipped).
* `ninja` audits: lint clean; literals 5,875 distinct, no unresolved, stale or mismatched literals; reloc 55,591 calls checked, two unresolved symbols skipped, no incorrect targets. Names, returns (0 new), defuse (0 conflicts), protos (85 undeclared calls in 22 units), protonames (454 baseline disagreements, 0 new, 0 copyable), plausibility including `--argcast` (0) and readability passed. No baseline or allowlist edits.
* Initial pytest identified the old task-priority inventory and stale generated links. `02b901ce` pins both additions in the exact list and asserts both names; `3ef19b39` regenerates the five `docs/data-tables*.md` pages. All 43 changed lines compare equal after normalizing source link line numbers and displayed ranges; `gen_data_tables_doc.py --check` passes. Regenerate these links again after integration.
* Final `python3 -m pytest -q tests`: 1,664 passed, 4 skipped, 16 subtests passed. EOL and `git -c core.whitespace=cr-at-eol diff --check` passed.

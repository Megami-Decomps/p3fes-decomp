# Recovery inventory 102: Engine walkthrough: reviewed fixes and lookup guides

`a6walkeng`, 12 December 2026, EST. Started 00:06:58 on green 595 (`74ba9f95f7`); final comparison against green 596 (`677f38ec62`, `merged596.json`). All builds, compiler trials and gates ran in the dedicated epyc checkout. These are static traces and binary comparisons, not observed game behavior.

## Scope

Of 118 Stops in `a6rev-walkfix-engine.tsv` (17 ACCEPT, 98 EDIT, 3 DOWNGRADE), used the 103 HIGH decisions plus N01. Counts below are by primary Stop, not sites. A comment at a shared reader covers multiple Stops; documentation-only work is not a new initializer. No MEDIUM proposal was adopted as a source change. The one separately requested correction inside W3.13 is identified below.

| Primary group | HIGH | Held | Result |
|---|---:|---:|---|
| Comments | 72 | 11 | Field/model ownership and retries, effect consumers, script and assist dispatch, sound, shop and UI. Removed the false descriptions of BF length, blob size, stack enum, f006 procedure bank, supporter IDs, assist slots and unsupported TMX returns. |
| Names | 14 | 0 | Seven scoped fields, one skill-SE flag, two parameter groups and six local groups. N01 is additional. |
| Constants | 6 | 2 | 24 sites, plus one W3.05 sentinel and one W2.11 case. |
| Types | 2 | 1 | Two primary and four secondary HIGH trials retained; four MEDIUM trials restored. |
| Documentation | 9 | 1 | [Index](../engine-for-modders.md), five routes, [77 dispatch rows](../engine-effect-tables.md), [COMM data](../data/script-commands.md). All 23 table proposals stay indexes or reader comments: **zero** typed definitions. |

N01: `0035aeb0` / `0035aef0` / `0035af50` now read `scrCommand_IS_FLAG_SET`, `scrCommand_SET_FLAG_ON`, `scrCommand_CLEAR_FLAG`. `datIsFlagSet`, `datSetFlagOn`, `datClearFlag` and field usage support those labels. They remain inferred, not original symbols; registry and review ledger updated. No external command catalog was imported. The command generator checks the US ELF digest and derives handlers from source markers; it reads provenance and verdicts separately. The live US census reproduced all 502 reviewed dispatch and usage rows: 490 packed + 36 loose copies, 122 distinct banks, 60,160 instructions across 204 IDs, no calls to the 14 holes. See the [refresh instructions](../data/script-commands.md). The 488 bound rows have 420 inferred, 45 upstream-map and 23 provisional labels. Of these, 153 have `right` and 23 have `provisional` verdicts. The offline test also checks the companion data-tables inventory.

W2.01, W2.17, W4.04, W4.17 and W5.17 are confined to `BtlSkillData.targetStatusExclusionMask`, three emitter prefixes' `positionMode`, `Field.voiceAfsLoadTask`, `BtlSoundState.nextHitCueSlot` and `MaestroRenderNode.prev`. Kept the train's U206 self-pointer. W4.18 names the four `sdkSndStartStream` parameters in all 11 typed signatures without changing their per-declaration widths; the unprototyped Camp declaration has no parameters to rename. W2.08 rekeyed `L:@00290be0:rowCount` to `formationFlags`: three sites, same owner, identical category/owner/count multiset across 2,569 pre-merge identities. No baseline allowance was added.

Used `rename.py`, `rename_fields.py` and `txn` with bounded local substitutions. On 595, `rename_fields.py`'s main routine referred to the removed `files` variable in two places. The scratch launcher substituted the `texts` keys for those two iterations/counts in memory; it kept the field scan, transaction and checks, and did not change the repository tool.

## Constant reconciliation

| Stop | Sites | Guard or proof |
|---|---:|---|
| W1.03, W3.05 | 2 | Only the PAC sentinel returns in `K_FldFBN_RequestFbn` and `K_VPad_RequestFieldScript`: `HCDVD_REQUEST_ARCHIVE` is `(HCdvd*)1`. |
| W1.15 | 4 | Only the RMD (0) and cue (1) ordinals in `mdlCreateFromArchive` and `mdlStreamAdvance`. |
| W1.16 | 4 | Only `mdlStreamAdvance` cases 0/1, the retry comparison and assignment. Extended the train's `MdlStreamState`; states 2–5 remain the tier-B batch's. |
| W2.04 | 13 | Only UID waits in `btlActionUpdateStateSkill`: eight cast-tail and five hit sites. Verified each following UID against the same packet, including the two pre-update and one post-update slots. Nine absent (4), four updating-or-absent (5); no flags or non-UID waits. |
| W2.18 | 1 | Only `mdlEffectSamplePackedColor` case 1. Storage order differs from time order. |
| W5.03 | 1 | Only the package request in `fclShopLoadNodeUpdate`: `HCDVD_FILEARCHIVE` = 1. |
| W2.11 | 1 | Placement table slot 12 selects `btlFormationClearAttachVector`. Rule limited to the `params->type` switch in `btlFormationGetEntryRotation`; packet allocation size `0xc` and the yaw array length are unrelated. |

The manual manifest reconciled seven HIGH rows and two held. The ordinary census omits non-mask 0/1 literals and these assignments. Consequently raw `verify-sites` on the manual batch reported nine diagnostics: four new archive arguments, two stream cases, one stream comparison and one color case are new *named* records with no prior literal record; these insertions shift ordinals. Checked all 25 changed lines against the function/old/new plan, including multiplicities, then checked the eight named additions at those exact lines and compared every other AST record in order. No other record changed. Rechecked all 25 spellings after merge. W2.11 is census-visible: manifest dry run and transaction 4/4 records, `enum_sites` one replacement, `verify-sites` 1/1 and zero problems, 56/56 formation functions MATCH. No broad literal rule, acceptance entry, tier-B site or sitesfix site was added to this batch.

## Ten compiler trials

Header trials include their translation-unit closure. Compared address, status and normalized diff, not just MATCH totals. Counts overlap between trials.

| Stop | Trial | Rows | Decision |
|---|---|---:|---|
| W1.01 | `MT_Scene_TryLoadFinish(void)` | 3,799 | keep, identical |
| W1.05 | `ResrcNpcTalkA*` getter and traversal by `id` | 548 | keep, identical |
| W1.07 | `Model*` load and `(void)` free-slot getter | 830 | keep, identical |
| W3.05 | `HCdvd*` request, both owner fields and caller declarations | 1,517 | keep, identical |
| W3.13 | `const EncounterRecord*` in the two readers | 100 | identical, MEDIUM restored |
| W3.17 | `void* (KwlnTask*)` assist update callback | 702 | identical, MEDIUM restored |
| W4.03 | BGM and record `(void)` prototypes | 543 | keep, identical |
| W4.23 | `s16` callee declaration at the sound wrapper | 48 | restored: `sdkSndStartStream` at `0010a4e0` became MISMATCH, normalized diff 49 |
| W5.02 | `nmList.h` instead of loose `nmSeqGetExtra` declarations | 702 | restored: facility TU compile error, unsigned integer to `NmContext*` at the shop call |
| W5.05 | `void* file`, `u32 fileSize` in `fclSpritePackLoadSets` | 702 | keep, identical |

W3.05 and W4.03 were held pending the trial; the parent confirmed retention on unchanged results. No composite battle-flag rewrite. W3.13 only corrects the false `2..7` assertion in the existing comment: `support_dead` compares 2, 3, 4, 5, 7, 8, 9, 10. No new claim for arbitrary script user data.

Other MEDIUM holds: W1.02 install sequence, W1.14 packed timing, W1.18 SDK roles, W1.23 material callback, W2.10 FD semantics, W4.11 channel-map discrepancy, W4.14 environment caller, W4.24 SQ interpretation. The three downgrades remain out: W4.05 auxiliary enumerator, W5.18 font interpretation and W5.24 window/PAK split. W3.17 did not change priority. No provisional names, cue enums or ABI workarounds.

Guide corrections beyond the review: the `ns034_001.bf` scratch-word pair at `0x3534`–`0x3558` is in procedure 5 `party_tiredness`, not procedure 21 `dungeon_comment`. Font `+0x10/+0x12` **are read** (`lhu` at `003b1a28`/`003b1a58`); `frFontAllocRasterRef` ignores both arguments and draw heights come from `gFrFontSlotHeights`. In the shop the fading cursor and fully shown cursor differ; the row's selected look still requires list mask 1 clear.

## Integration and verification

Merged 596 at `7748ca5e2b`. Resolved 25 conflicted paths, retaining both the train's constants and the reviewed labels, the typed `prev`, the integer/float stack tags and the instruction-index correction. Retired the three resolved prototype disagreements on the two field-script functions and the obsolete `request/value` parameter-name disagreement relative to 596. The typed cue-slot disagreement was already gone in 596. Regenerated all five data-table pages after updating the three handler anchors. Both index checks and all 55 local guide links passed.

- Full `verify.py`: **14,049 / 14,049 identical** by file and address, zero differences in status **or** normalized diff against `merged596.json`. 10,247 MATCH, 3,800 NONMATCHING, 2 STUB. Game code 8,238 MATCH / 7 NONMATCHING.
- `configure.py --force-split`, `ninja`, `link_report.py` and progress/README check: 258/258 eligible units linked, 9,396 functions from C, 3,797 from retail with the same three vendor demotions. 8,241 essential functions linked from C; game bytes 99.79%, executable 74.80%. Loadable image SHA-1 `9203646d9aa48ff24eb4ba4b328b02df468a9483` and executable SHA-1 `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb` both OK.
- First pass caught stale ARGCAST exemptions for `(u32*)fileSize` and `(void*)file` in `0040e4f0`, and the `mdlStreamParseChunks` comment separated from its marker by three pragmas. Retired only those two exemptions and placed the comment after the pragmas, then restarted the full gates on `4b40e812`.
- Relocation, all plausibility switches (including argument casts, pragmas and rwslots), name audit, duplicates, truth and provisional gates passed. Optional P4-body/weak checks were unavailable in the container. No new allowlisting.
- Returns, def-use, prototypes, parameter names and Ninja lint/literals/data/protos passed. 585 files with no lint findings, 5,874 distinct literals checked and 367 data tables compared, no mismatches. `enum_sites --check --rows` with the final raw census: 1/1, no problems.
- `ninja readability` and the fresh `--gate` passed before `--update --write-docs`; rechecked and rendered against the lowered baseline. `field_unused_touched` 1 → 0, functions with comments 3,829 → 3,848, named integer sites 21,345 → 21,354. `fn_nocomment` stayed zero. The 720 magic keys / 10,839 sites are unchanged: the small constants and assignments above are not counted literals, and the placement case is below the three-site threshold.
- Final sweep 01:19:47–01:50:57 EST: zero failed steps. Pytest: 1,647 passed, 4 skipped, 12 subtests passed. EOL clean against 596, including the refreshed census and this note.

## Orpheus references

`git grep` on Orpheus `origin/main` (`79c3f3b9ee`), excluding `parked/p4`, for the old identifiers. `tools/p3/data/twinmap.tsv` rows 4217, 4218 and 4225 carry the old COMM labels, and `tools/p3/flw_dis.py` line 14 already calls out the incorrect labels. Use the FES addresses, not the tentative twin pairings, for a future refresh. `tools/p3/oracle/fields.json` line 2696 records `BtlSoundState.bank` at offset 0; spelling changes, layout does not. No other scoped consumer found; common local, parameter and member spellings have unrelated hits. No Orpheus edits.

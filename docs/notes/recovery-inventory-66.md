# Recovery inventory 66: enums-7: reviewed readability round 2 enums

started at (`aed118bad3`). Inputs: the `enum` rows of
<worktree>{btla,btlb,fcl,calgd,field,engui}.tsv` and the corresponding
`r2-*-enums.tsv` proposals. Where a cited function had a pending rename, the
comments use `R2-APPLY-*.tsv`'s final name; scanner rules that need a spelling
accept the old name as well. No function, symbol table, field ABI or code owner
was renamed by this batch. Script IDs are independently named from the retail
`gScrCmdTable` address/slot and the reviewed wrappers; nothing is copied from
Atlus-Script-Tools, and `tools/gen_game_ids.py` and its output are unchanged.

HIGH names are plain; MEDIUM names have `Provisional name:` on the declaration;
LOW roles are either numbered or represented by a neutral identifier with the
missing evidence stated. `tools/enum_sites.py --rules` records each class's
selector, receiver, function or file guard, and evidence. The 119 new rules
leave no eligible literals when rescanned across all 430 C files. The same number
in another domain is not a replacement. Unusual typed complements, packed fields,
and a few exact table initializers were checked and edited directly.

## Reviewed decisions

| Batch | Applied and evidence | Exclusions and corrections |
| --- | --- | --- |
| BTLA | Battle, action, encounter and order flag words; formation placement, battle sound and voice selectors, unit-model mode, and 64 battle script command IDs. The flag writers/readers, placement handlers at `0x00696490`, cue tables and wrapper addresses provide the evidence. | The Rush bit is `0x2000`; keep the existing unsigned complement expressions wide. `BtlScrCmdId` is declaration-only because the C command table is a placeholder for retail data. Formation 5/6 and sound events 8/9/16/17/18/31 still need placement or cue traces. |
| BTLB | `BcmMenuState`, wheel entries, operation/support rows, command/panel/result flags, panel list bits, `BrCardState` and `BrRootState`; state writes are tied to the respective window producers, readers and route captures. Use existing `AiTactic` and `BtlCommandId` where the field carries those IDs. | State 9 is the fusion-spell message; 10 tactics tutorial; 11 basic tutorial. Wheel 3 is `BCM_WHEEL_OPERATION` (retail debug vocabulary). Name literal command 13 `BTL_COMMAND_RUSH` in the battle command site class, not in arbitrary `command` or skill selectors. |
| FCL | Fusion effect item kinds and script handlers, item/pool/work flags, row menu, shop modes/node kinds/item categories, packed attributes, row and bank flags, display/status bits and common facility UI cues. Reviewed against the actual dispatch, schedules and flag words. | `FCLCMBEFF_CMD_TILT_PANEL_RING = 19`; commands 10/14/28 are absent from decoded retail scripts. Separate combine and shop asset selectors: 4/5/6 are scene/title/BRP in combine and message-window/scene/shop-BG in shop. Cue 3 is neutral pending audio comparison; cues 4/6/7 stay numeric. The separate Company-to-SchoolStore function/data symbol sweep is out of scope; mode 3 is `FCL_SHOP_SCHOOL_STORE`. |
| CALGD | 34 `DatScriptTerm` values, 12 `ComuEventNo` values (11 source writes; class IDs are data-driven), six flag-bank bases, five individual flags, reviewed `AdminiSeqId` sites, Shuffle Time mode renames and confidence upgrades. `datScriptEvalTerm` itself identifies the formulas' terms; the comuTable resources and retail scene files identify the event IDs. | Terms 29/30/31/32 are source evasion/defense and target evasion/defense, respectively. `datCalcGetDefenseEquipmentStat` selector 0 reads boots evasion; selector 1 reads armor defense. This tree has 279 compiled literal term-call sites, not the proposal's combined census. `0x989` remains neutral until a script reader is found. Easy/Hard formula function renames belong to `r2-calgd` H6, not this enum batch. |
| FIELD | Packed `EvtMovieFormat`, camera resources and modes, field enemy modes, follower formation; both writers and scoped readers are named. Document the clump category-to-list and draw-pass mapping, without guessing the category roles. | Leave the format-6 cutoff numeric: it is a threshold, not a named format. Leave the rejected `SndBank` row alone. Full camera resource IDs are not the low IDs 600/601 passed to `MT_Scene_CreateResType07`. |
| ENGUI | Reuse the existing RenderWare state selector and `KWLNTASK_STATE_DESTROY`; name matched GS blend/test values, common Maestro Camp priority, geometry flag word, three distinct loader/state words, choice condition selectors and equipment category indices. | The four stale declarations are position mode, fade mode, model type and task state. They stay under the in-tree spellings; task-state comparisons get the existing name. Atlas frame IDs, untraced priorities and unnamed category roles are not inferred. `MdlEffectKindBlock.kind` indexes a separate effect-kind table; the geometry flags never name it. |

The Shuffle Time picture and runtime review confirms the old `GLOW_A/B` and
`RIBBONS_A/B` branches as Double Up and Last Chance. The `pic17` capture
(frame 2104) shows Double Up; `phurtE6` (frame 17035) shows Last Chance.
`BANNERS`, `FLASH` and `OPENING` now cite their observed screens, and
`SFL_CURSOR_CHANGE_SELECTION` is confirmed by the non-sliding selection wrap.
The rank/hangout/invitation and romance-status upgrade evidence is the comuTable
resources `0x00..0x3d`, `0x72` and `0x79` and events 840/850/823.

## Counts

Net new name occurrences in `src/` (`tools/enum_sites.py --report aed118bad3`).
These are token counts, not the number of changed lines; they include
same-value replacements of the old mode names. The report does not count
lowercase vendor selector tokens or handmade replacements outside its families.

| Enums / flags, by batch | Net uses by family |
| --- | --- |
| BTLA | `Battle.flags` 100; action flags 13; encounter flags 5; order flags 17; formation 15; sound events 26; voice selectors 30; model modes 38. |
| BTLB | Command flags 140; command states 37; wheel 27; action/support rows 51/21; panel root 38; panel list 11; party panel 9; card flags/states 20/19; result states 14; existing tactics/commands 15/10. |
| FCL | Effect item kind 89; effect command 3; item/pool/work flags 17/9/11; row menu 22; shop mode 77; node IDs 69; item category 63; attributes 37; row flags 41; bank flags 71; display/status 52/4; UI cues 104; combine/shop loaders 20/51. |
| CALGD | Script terms 314 (279 calls + 35 dispatch/reference sites); sequence selectors 20; comu event numbers 11; flag banks 21; flags 9; ground/panel mode renames 36/8. |
| FIELD | Movie format 153; camera resources/modes 18/15; enemy modes 64; follower formation 7. |
| ENGUI | Equipment categories 174; geometry flags 95; task destroy 26; Camp priority 25; scene/stream/pack states 30/29/19; draw-child states 3; choice conditions 29. Additionally 92 RenderWare state selectors and 23 scoped GS payloads. |

| Module | Net uses |
| --- | ---: |
| `src/Event` | 919 |
| `src/Main` | 791 |
| `src/Battle` | 241 |
| `src/Camp` | 213 |
| `src/Graphics` | 97 |
| `src/h_cutin.c` | 81 |
| `src/Yajima` | 67 |
| `src/frTagTable.c` | 29 |
| `src/comuTimerSequence.c` | 28 |
| `src/Kosaka` | 11 |
| `src/comuFunction.c`, `src/nmCmdList.c` | 7 each |
| `src/Kernel`, `src/h_permixefc.c`, `src/comuEventExec.c`, `src/h_fade.c` | 5, 4, 1, 1 |
| Total | **2,502** |

Unreviewed flags in each word, unknown sprite atlas frames (about 575 in ENGUI),
nonselector masks and counts, distinct asset/state domains, and the untraced
bank and sound values listed above remain numeric. Resolving them requires a
named retail table, script caller, or trace of the state and visible result.

## Verification

Final gated code, tests and ratchet: `e5bacd8888` in `~/p3decomp/e7` on epyc.
`p3fes-complete` was still at final verification; merging it into
this batch was a no-op. Evidence under <worktree>:
`gates-final.log`, `en7-ninja_audits.log`, `verify-final.json.gz`,
`linked_report.json`, `ratchet.log` and `rule-residuals-all.tsv`.

| Gate | Final result |
| --- | --- |
| Full verify vs | **14,049 functions; 0 status changes or compile errors**. First-party 8,238 MATCH, 7 NONMATCHING. |
| Relocations | 55,591 resolved call relocations compared; 0 changed call targets. |
| Name audit, duplicates and truth | Pass; no new truth-gate findings. The optional Persona 4 checkout is not present on epyc. |
| return audit, defuse, protos, proto conflicts | Pass; 0 new hard return findings, 0 defuse conflicts (33 reviewed), no new prototype findings. |
| Plausibility, all flags including `--argcast` | Pass, no new findings. |
| Ninja lint, literals, data | Pass; 572 files linted without findings, 8,661 data references with no literal mismatches, 367 tables compared without problems. |
| Readability | Pass; baseline lowered: **21,743 → 19,973** magic sites, **1,516 → 1,441** magic keys, 564 → 563 uncommented definitions. These are changes against the committed baseline, including inherited drift. |
| Configure `--force-split`, ninja and SHA-1 | **Both exact**: `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb` (ELF) and `9203646d9aa48ff24eb4ba4b328b02df468a9483` (loadable image). |
| Link report | 258 eligible units; 9,396 functions linked from C, 3,797 retail fallbacks (3 demotions); linked address set unchanged. |
| EOL and progress | 91 files checked, no wrong endings; game code 99.79%, whole executable 74.80%, progress snapshots unchanged. |
| Pytest | 1,339 passed, 4 skipped, 12 subtests passed; three new enum-site tests. The earlier run exposed a stale test that counted the new Maestro priority among the kernel skeleton priorities; the final run scopes that assertion to the skeleton family. |

Orpheus `origin/main` (`dad603721`, outside `parked/`, `p4` and the decomp)
has no reference to the retired `SFL_GROUND_MODE_RIBBONS_A/B` or
`SFL_PANEL_MODE_GLOW_A/B` spellings.

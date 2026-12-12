# Recovery inventory 100: Train 596 integration

 `74ba9f95f7`, then nine non-squashed merges. Inputs were pinned to the second parents below. The group receipts, review dispositions, unresolved cases and Orpheus references are in the respective batch notes. No new name or constant was proposed here.

| Batch | Input | Merge |
| --- | --- | --- |
| sitesfix | `e2bf1cc6b1` | `d8a5899e08` |
| comments | `1df5b46cfd` | `eee3541fbc` |
| params | `eabe931419` | `6ad01aa5e7` |
| untyped | `9c16f48554` | `3d94ebfe83` |
| tier B engine | `6cc7cd414f` | `a9642f4cff` |
| tier B field | `c0fa58d5ba` | `5fe9cbcbac` |
| tier B battle | `9287d95451` | `5780077468` |
| walkfix | `27a6f7ee98` | `e5f0b5a6dc` |
| tier B UI | `bec6a39ecc` | `d544560f67` |

## Source conflict receipts

For each file below, L/R are counts of **nonblank added lines** from the first/second parent still present in the merge. Reproduction: for each parent and the merge, count lines by exact text after trimming trailing whitespace, subtract the same file's counts at the common (`a24935d3aa`), discard nonpositive entries. Compare each parent's positive multiset with the merge's by multiset intersection. This counts shared additions on both sides, not as two copies. Combined lines, where literal copies would reintroduce an old cast, signature or numeric operand, are spelled out. Paths are relative to `src/` except where noted.

| File | L | R | How both edits survive |
| --- | ---: | ---: | --- |
| `Battle/btlBossElizabeth.c` | 3/3 | 10/10 | Slot-copy and tinted-quad contracts above the runev2 tags at `002fcaa0` and `002fe0b0`; tags immediately above markers. |
| `Battle/btlSupport.c` | 7/7 | 40/40 | Speaker/unsupported-speaker contract above runev2's still-uncertain “Go” tag at `002de2a0`. |
| `Main/Social/pb_main.c` | 7/7 | 7/7 | Contract/marker followed directly by `pbTryAutoHeal(u8* unit)`. |
| `comuFunction.c` | 12/12 | 9/9 | Same spacing with `month, day, targetMonth, targetDayOrCondition` and the `links[0]` spelling. |
| `Kernel/h_malloc.c` | 1/4 | 0/4 | `H_Malloc_Init(HHeapAlloc* memory, u32 size)`; assign `gHeapAllocs = memory`, end `(u32)memory + size`, clear `memory[i].memory` and `.size` directly. No old casts or `entries` alias. `include/Kernel/h_malloc.h` agrees. |
| `Main/Social/sfl_card.c` | 7/8 | 4/4 | `gcPoseGetPosition(void* pose, RwV3d* output)` retains `pose` and replaces untyped `value`. |
| `h_cutin.c` | 19/20 | 1/2 | `uttmxFitUvToBounds(struct MaestroResourceWork* work, s32 from, s32 to)` combines type and reviewed name. |
| `h_perefect2.c` | 0/1 | 2/3 | Same typed `work` declaration. |
| `h_sndcom.c` | 3/4 | 0/1 | Same declaration. `include/h_maestro.h` and `uttmx.c` agree; the definition uses the typedef and directly accesses `work->parsedResources` and `work->effectResources` without the `view` alias. |
| `Event/mt_evtMain.c` | 11/11 | 73/74 | Both operands named: `EVT_ADXSE_PLAY_CH0` or `EVT_ADXSE_PLAY_CH1`, not the intermediate `0` or CH1. |
| `Script/scrComuCommand.c` | 6/6 | 2/2 | `EVT_COND_SOURCE_GLOBAL_FLAG` with `bank >= EVT_FLAG_BANK_COUNT`. |
| `Yajima/y_timeLimit.c` | 14/14 | 25/25 | `Y_NAME_LAUNCH_WAIT_PACK_AND_CREATE_SCREEN` and `campD8IsSpritePackLoaded(&work->maestro->state)`. |
| `Battle/btlAction.c` | 26/26 | 85/85 | Includes `Event/Fcl/fclRound2Ids.h` and `hsndIds.h`. |
| `Battle/btlEffect.c` | 20/20 | 50/50 | Includes `Kernel/Kwln/kwlnTask.h` and `Main/Battle/Panel/bp_rootIds.h`. |
| `Battle/btlEfficacy.c` | 14/14 | 21/21 | `CHAR_THE_REAPER` and the following three `BTL_RESULT_BONUS_KILLED_0C2` through `_0C4` bits. |
| `Battle/btlUnit.c` | 19/19 | 42/42 | `BTL_ENEMY_MODEL_FLAG_SECOND_PASS_VISIBLE_ATOMICS` tests setup and `MDL_FLAG_SPECIAL_TRANS_VISIBLE_ATOMICS` sets the model bit. |
| `Graphics/Model/mdlFile.c` | 69/70 | 4/5 | One `mdlCueTypes.h`, plus `charIds.h` and `g_flags.h`. The same conditional now tests both `MDL_CUE_OWNER_ENABLE_ANIM_CUES` and `MDL_CUE_READY`. |
| `Main/Battle/Cmd/bcm_main.c` | 5/5 | 155/155 | Includes `hsndIds.h` and `Main/Battle/Cmd/bp_list.h`. |
| `Main/Battle/Cmd/bp_res.c` | 2/2 | 17/17 | Includes `g_flags.h` and `Main/Battle/Panel/bp_rootIds.h`. |
| `Main/Battle/Cmd/bpe_main.c` | 13/13 | 6/6 | One `Graphics/Model/mdlEffectIds.h` plus `Main/Battle/Panel/bp_rootIds.h`. |
| `Main/Battle/Cmd/bsa_main.c` | 2/2 | 29/29 | Includes `hsndIds.h` and `GameIds/arcanaIds.h`. |
| `Main/Battle/Result/brp_root.c` | 4/4 | 5/5 | `HSND_CHANNEL_EVENT_ADX` followed by `BRP_ROOT_LEVEL_MESSAGE_PENDING` and `BRP_ROOT_RUNNING`. |
| `include/Battle/btlEffect.h` | 20/20 | 10/10 | `BtlDpadDir` plus one identical shared `BtlMenuState`. |
| `Battle/btlAIScript.c` | 48/48 | 34/34 | `func_0029a210(u32 id)` beside the command size check and typed `gBtlAiDefaultCommand`. |
| `Battle/btlVoice.c` | 116/116 | 9/9 | `int camera` beside the `BtlVoiceSelectionLayout` size and member-offset assertion. |
| `Main/Battle/Panel/bp_root.c` | 34/34 | 4/4 | Typed `recipe->result, recipe->first, recipe->second` and `BP_ROOT_FLAG_FUSION_SPELL_MESSAGE`. |
| `Main/Social/sfl_psel.c` | 3/3 | 30/30 | `BPLIST_FLAG_SELECTION_CHANGED` with `SFL_PSEL_REFRESH_TEXT_AND_ROWS`. |

Additional check against the **assembled** tree, same method across `src/` and `include/`: 105/105 sitesfix lines, 100/100 lines, 503/503 comment lines, 292/292 walkfix lines. The three identical battle conversions were kept once each: `DATFORMULA_RECOVER_SHOCK` in `btlSupport.c` and `BTLUNIT_ANIM_IDLE_AILMENT` / `BTLUNIT_ANIM_IDLE_LOWHP` in `btlUnit.c`. Field also shares the two CH1 cases in `mt_evtMenu.c`. Other than the merged lines and related prototypes above, the only nonliteral matches across the batches were the aligned `FCL_NUMBER_ALIGN_CENTER 0x2` and revised layout comment, the expanded `HSND_CHANNEL_EVENT_ADX` scope comment, and the single `HSfdDecodeState` now in `hsndIds.h`, not duplicated in `h_uttmx_types.h`. No duplicate include introduced.

## Tools, configuration and generated files

- `tools/enum_sites.py`: the battle merge combines `after` with `block_guard` in the scalar, order and regex lists and applies both checks before resolving competing rules. `positive_only`, `indirect`, `bitexpr`, `indexed`, `numeric_ids` and guarded bounds coexist. The UI copy already matched this code except for the extra `after` and legacy battle-store guards on the train, which remain. `tests/test_enum_sites.py` keeps both suites once (battle 70/70 and 76/76, UI 109/109 and 90/90). The union by `(family|rule, name)` of all changed `config/enum_rules.txt` records equals the assembled records including their attribute lines: 376 → 1,684, no conflicting record or missing change.
- `config/name_sources.txt`: preserved the runev2 evidence and promotions beside `links[0]` and the corrected `gBtlAiDefaultCommand` layout. Four UI `Reward`/`Feedback` inferred names replace provisional `Complete`/`Report` entries at `004030b0`, `004030f0`, `004037a0`, `004037c0`; the obsolete “not reached” annotations describe the old provisional readings, not a veto of the reviewed static evidence. `config/name_reviewed.txt` retains both runs of appended verdicts and the UI rekeys. `config/proto_names_baseline.txt` retires the union of resolved rows (260 + 12 − 3 shared = 269), with no new exception.
- The separate `303cf1ad5e` correction remains in history, raising only the three documented battle identities before lowering. The `Battle` baseline row kept's 31 field and 122 function provisional counts. One `readability.py --update --write-docs` on the assembled train, plus `gen_data_tables_doc.py` for five pages, committed at `96b21ab584`. Eight totals fell: magic keys/sites 1,228/16,044 → 720/10,839 (595 before correction: 1,227/16,038), undocumented 195 → 0, provisional functions 958 → 954, untyped 479 → 393, placeholder definition/prototype parameters 13/75 → 7/2, unnamed prototype parameters 58 → 4.
- First prototype-conflict check detected stale `datCalcGetLevel` view text. `1b51c8a3d7` refreshed only the excerpt of the preceding walkfix comment in `config/retail_view_allowlist.txt:16` to include “These local return views are not a shared ABI prescription.” Same declaration, evidence and exception set. Recheck passed.

## Integration checks

11–12 Dec 2026 EST, began 23:39; full verify 23:54–23:56, final pytest ended 00:14. Epyc private CI container, four CPUs. `96b21ab584` for full verify, enum check and protonames; only the excerpt correction above before remaining checks on `1b51c8a3d7`.

- Full verify rc 0. `merged595.json` SHA-256 `72c698367e1bef1956af5c48239751e63f58cb7c680b67e87f5ea15277e8cda9`: both reports 14,049 distinct identical addresses; zero changes to status, normalized diff, object size or window. MATCH 10,247 / NONMATCHING 3,800 / STUB 2, no compile errors, first party 8,238 MATCH / 7 NONMATCHING. Only the four UI function names changed.
- `enum_sites --check`: 744 families, 940 file and 488 Python rules, 0 problems/warnings. `ninja protonames`: 482 disagreements, zero new. `proto_conflicts --gate --lint`: 186 units, 0 parse errors, 208 functions / 288 existing sites. Prototype lint still reports 100 undeclared calls in 27 units.
- `readability --gate`: passed (unit warnings only). `name_audit --gate`: registry/ledger/tag agreement for 1,051 function/data names and 212 fields; truth within baseline, optional P4 body/weak unavailable. All-flags plausibility including `--argcast`: passed, zero grandfathered. EOL: 361 files checked, 0 wrong. Data-table `--check`: 1,288 rows, 0 stale pages. Pytest: 1,642 passed, 4 skipped, 12 subtests passed.

These are integration checks; the release gate, linked-image checks, progress snapshot and publication remain.

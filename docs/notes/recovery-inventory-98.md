# Recovery inventory 98: a6ui: reviewed tier-B UI constants and four request-message names

a work branch, 2026-12-11. Input `a6rev-tierb-ui.jsonl` and its review note (review base `00bb3aec7f`). The pre-application tree `7dfa27f09f` includes green 594 `a24935d3aa`, engine `827933ae07` and walkfix `72094ac028`. The only merge conflict was the append-only tail of `config/enum_rules.txt`; keep both. Gates compare against 594, but **site counts below are UI alone**, not the prerequisite changes.

## Reconciliation

| Reviewed input | Rows | Sites | Result |
| --- | ---: | ---: | --- |
| HIGH enum | 1,025 | 1,729 | 1,005 accepted + 20 corrected spellings. 1,726 by the new rules; three by hand. |
| HIGH manual | 43 | 144 | 143 named, one explicitly required to stay numeric. Only `manual` + `ACCEPT-HIGH` instructions. |
| Group W | 4 | - | Four `inferred` function names and four new `right high` verdicts. |
| Held | 82 + 72 | 132 + 103 | MEDIUM enum and LOW manual rows, respectively. No provisional enums. |
| Numeric candidates | 51 | 385 | No acceptance or new allowlist lines. |
| External ownership | 197 | - | 193 delegated; four claims unconfirmed, unchanged. |

All 1,474 input rows accounted for. The 1,872 literal changes span 204 keys in 54 files: Camp 388, Fcl 948, Social 398, OpEd 74, other consumers 64. By operand: 858 cases, 708 masks, 177 arguments, 123 equality tests and six ordering tests. No authorization to name unlisted stores, sibling cases, 0/1 literals, or assertions. No MATCH skips.

- `af496493b6`: 856 new identifiers in 20 owner headers, including `Camp/campIds.h`, `Event/Fcl/fclShopIds.h`, `fclShopBgIds.h` and `fclStatusIds.h`. Hoisted the existing quantity bits and `OpRootMenuItem`. The engine's `FCL_NUMBER_ALIGN_CENTER` is reused at 21 sites. No second scheduler, sound, flag or aux ID definitions. The 906 declaration checks include existing names (not one declaration per row).
- `0c33d6ebb7`, rerendered in `1726989fe7`: 240 selectors use 213 families; subsets with explicit values do not import unapproved siblings. The stamped dry render on epyc reconciled 2,833 records = 2,388 applied (1,025 enum + 906 definitions + 213 families + 240 rules + 4 functions) + 445 individually explained, including manual work. The rules-only transaction and W were written separately. The first rules file compared byte-identical with the epyc preview. The early tool patch `6f91e5b901` was retired in favor of the shared battle/field `a2d457d8f9`, `29767cd2b2`, `81dc6c56a4` changes: `bitexpr` for OR expressions, `block_guard` for cast receivers, fixed `text[0]` and assertion exclusions, `guard` on relational bounds. This also fixes `--check` not recognizing 107 local flag operands. Replayed the dry render, individual scans and application on a scratch copy of `7dfa27f09f` with those selectors: identical edits in all 54 files after normalizing the scratch clone's CRLF.
- The renderer has one `rule` reference per enum row. Its 10 orphan warnings are alternate selectors on the same reviewed rows: #61 cursor bound, #72/#75 portrait bounds, #220 texture task, #247 setup task and secondary receivers, #272 cast resource flags, #293 antique comparison, #313 cast request flags, #1023 overlay and #1034–1038 resource getter casts. Each rule was scanned independently, then the union was checked for exact file, line, column, old token and replacement. An earlier draft would have confused seven Camp states through a shared `work` identifier and changed three `K_ASSERT` operands; the final guards exclude all ten.
- `42372e2685`: completed #541/#550 `FCL_PICKER_PANEL_ROW_COUNT` (a panel ID, not a `_COUNT` terminator) and #893 `PS_MODEL_STATE_STREAM` (a switch label inside `else`, deeper than the scanner's top-level cases). Ten `U`/`u` masks keep explicit `u32` operands. Signed list selectors -2 through -5 and modes -8/-9 stay signed. Wallet display, not the price message; buy states are dispatch selectors, not list bits; default/alternate trades and stat masks use the corrected spellings.
- `a001a2f221`: manual edits by the reviewed per-coordinate split, not a rule on the overloaded value. `CampMenuWork.animationState` cases 2/3/4 split by callback at 48 locations (timed, animation end, entry, blend); the 56 common `999` tests/cases are `CAMP_ANIM_DONE`. The same operation number means different things on discs, beads, kanji and the antique backdrop. **Keep `fclDrawSprite.c:502:14` case 8 numeric**: no-op, unlike antique preview. The result and subtitle flag views, trade/request/cancellation phases and nested scene subkeys are separate too. 19 clear-mask rows use `~(u32)BIT` at the existing 32-bit operands only. Preserve `|=` and define `SFL_PSEL_REFRESH_TEXT_AND_ROWS` as text OR rows. The misleading `sflCardIsReady` name (returns the streams-pending test) needs separate review, not an additional rename here.
- External: 18 battle, 151 engine (including the corrected `kwlnTaskGetState` owner), 24 field. Unresolved at review coordinates: #1405/#1408 `itfPanel.c:1875:25,1912:25`, `H_Snd_StartAfsTrack` argument **0** = 2; #1419/#1420 `op_root.c:724:36,753:36`, `H_Snd_GetCurrentBgmId` compared with 54 (`0x36`). All four stay literals.

## Group W (`6329782d13`)

| Address | Before | After |
| --- | --- | --- |
| `004030b0` | `fclShopPrepareRequestCompleteMessage` | `fclShopPrepareRequestRewardMessage` |
| `004030f0` | `fclShopPrepareRequestReportMessage` | `fclShopPrepareRequestFeedbackMessage` |
| `004037a0` | `fclShopGetRequestCompleteMessageId` | `fclShopGetRequestRewardMessageId` |
| `004037c0` | `fclShopGetRequestReportMessageId` | `fclShopGetRequestFeedbackMessageId` |

The 100 retail slots at `0x6ad4c0` (stride 64) have feedback `165+i` at +0x34 and reward `65+i` at +0x36, matching the reviewed `quest_COMPLETE` and `quest_HELPREWARD` labels. In `fclShop.c`, case 20 prepares feedback before capacity checks, 26 prepares the receipt, 28 commits. The helpers do not themselves grant items. The manifest's transactional `rename.py` group changed declarations, callers, definitions and the two registries, removed the four stale tags and re-keyed the historical `r2fcl` rows. Appended the four `right high a6rev-tierb-ui` rows in the same transaction. Each new name appears three times in C.

## Site proof and gates

Before `7dfa27f09f`, after `6329782d13` (same `src/` and `include/` through `1726989fe7`). All 1,068 literal-row site counts and hashes agree with the reviewed base. Replayed the precise byte replacements at matching source lines, compared the entire file contents, accounted separately for W's three affected sources, and evaluated 1,827 direct names + 29 inverted masks + 13 ORs + 3 menu offsets against 910 unique definitions. For `verify-sites`, projected the 43 manual rows as **check-only** key/scope/value records (not renderable enum approvals), restricting #1170 to the antique TU part. No new rule for any of the manual rows.

The stock ordinal alignment reported 1,872 converted, 106 without a named record and six spurious differences. Each named operand it reported is unchanged at its source position:

| Report (pre-application lines) | Preserved operands | Earlier clears that shift the ordinal |
| --- | --- | --- |
| `fclShopMisc.c:6530,6532,6541,6544` | `FCL_QUANTITY_BUYING`, `SELLING`, `AT_MAX`, `AT_MIN` respectively | #1203/1204, `quantity->flags` clears at 6249, 6266, 6331, 6337, 6398 |
| `sfl_panel.c:403` | `K_ASSERT(work->flags & 1, 0x29b)` | #1223/1224, lines 55, 75, 82, 89 |
| `sfl_res.c:566` | `K_ASSERT(work->loadedFlags & 0x10, 0x232)` | #1206, line 523 (the other clear #1205 is at 568) |

Independent coordinate check: raw literals 17,760 → 15,888, exactly the 1,872 approved positions removed, **zero other changes**, zero previous named sites lost. Account for in-line token length deltas and four deleted provisional comments, then refine the census context with that aligned coordinate and repeat the unmodified `verify_sites` check: **1,872 converted, 111 without named AST records, 0 problems**. Those 111 are the 45 manual expressions, ten unsigned casts and 56 macro references (24 number flags, 32 weapon categories). The ratchet drops more sites than the raw diff because keys with fewer than three remaining sites drop out.

- 22:45–23:23 EST, epyc CI: full `verify.py` vs `merged594.json` **14,049 rows, zero status or normalized-diff changes**; first-party 8,238 MATCH, 7 NONMATCHING. `configure.py --force-split` passed. EOL check: 180 changed files, zero wrong endings. `gen_game_ids.py --check` passed on the PC.
- Final shared toolset `enum_sites.py --check --rows ... --raw ...`: 1,025/1,025 OK, zero rule problems/warnings. `readability.py --gate` passed: UI alone 15,208 → 13,292 `magic_site`, 1,146 → 961 `magic_key`, 983 → 979 `fn_provisional`. A clean scratch checkout also accepted the stamped raw file and trial baseline reduction. No generated baseline included: the parent regenerates once on the assembled train.
- By parent instruction under host load, stopped the remaining generic build and deferred final link, checksums, generic audits and pytest to the landing train. No branch-specific claim for those gates.

## Orpheus references

`git grep` on Orpheus `origin/main` `79c3f3b9e`, excluding `parked/p4` and the decomp submodule: no reference to any old spelling. Address searches hit only `tools/p3/data/{callee_arity,function_state,retail_sigs,twinmap}.tsv` (4/4/4/1). No calling convention or address changes.

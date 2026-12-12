# Recovery inventory 95: a6battle: reviewed tier-B battle literals

Input: `a6rev-tierb-battle.jsonl` and its independent review (<worktree>).
`#` numbers below are proposal lines, not source lines. Review base `00bb3aec7f` (593);
gate base `a24935d3aa` (594). Includes engine prerequisites through `2837a28b4c`.
This batch's before/after source comparison is `29767cd2b2` to `ffe410edaf`.

## Reconciliation

| Disposition | Rows | Sites |
|---|---:|---:|
| Guarded HIGH | 528 | 1,177 |
| Hand-only HIGH | 45 | 77 |
| MEDIUM held | 227 | 621 |
| LOW held | 78 | 248 |
| Numeric candidates, no acceptance change | 22 | 233 |
| Other owners, evidence only | 28 | 170 |
| Total | 928 | 2,526 |

**573 rows / 1,254 sites applied; 355 / 1,272 explained; no MATCH skips.** Of 27
reviewer corrections, applied the 13 HIGH (#220, 445, 477, 487, 554–555, 613–614,
679–680, 682, 696, 698), not the 14 MEDIUM. In particular #446's 32 tagged
returns remain numeric. No claim on other owners' sites, including the twelve
unguarded engine cases (#905, 906, 908, 911). None of the twelve WRONG sites
reserved for sitesfix in `btlAction.c`, `btlUnit.c` and `gc_res.c` was edited.
A second independent scan against sitesfix `52feda4082` found 1,174 hits and no
extras. The other three (#654–655 idle animations and #731 shock formula) are
already identical there. Do not count these three twice at landing.

* The 573 sets matched the review hashes and individual coordinates on 594.
  The executable manifest adds 154 family and 180 rule records. `manifest_render.py`
  dry run and write agreed (only `config/enum_rules.txt`); 1,262 = 862 rendered +
  400 not rendered (355 held/evidence + 45 by hand), zero errors or warnings.
* Applied only these 180 selectors. Tested both in combination and individually:
  1,177 literal spans, no additional hits, overlaps or omissions. Rescanning all
  45 files after application with those selectors yielded zero edits. Guards include
  function, receiver, file and value restrictions, notably shadowed translation
  vs rotation `data->flags` in `gcPoseUpdate` and excluded assertion arguments.
  `enum_sites.py`'s opt-ins cover guarded positive flag expressions, block-local
  scope, indexed switches and explicitly enumerated numeric IDs. Existing card
  and result store rules keep their original domains.
* Compared the entire automatic source diff to those substitutions plus 25 new
  includes. Applied the manual ledger separately; checked all 427 referenced
  identifiers and recomposed all 573 values. Expression count: 39 rows / 68 sites;
  anonymous keys: #447–451 and #578, six rows / nine sites. Used bounded complements
  `(u8)~`, `(u16)~`, `~(u32)` as appropriate; kept assignment forms, parentheses
  in `bp_list.c`, the shuffle ternary and compare-both semantics. Wrapped long
  expressions in four files after checking that the token streams were identical.

## Ownership and evidence

* #445 is exactly 20 `scrSetIntReturnVal` arguments: 19 failed unit searches
  and one weak-element search. Bank 16 COMM 256/269 consumers compare with -1;
  `BTLAI_SEARCH_NOT_FOUND` keeps the original unsigned `0xffffffffU` spelling.
* Rotate uses the opposing focus from `btlUnitGetHomeAndFocus`; RotateTowardUnit
  uses target home. They share SNAP, not the meaning of 0x20. #698 recomposes
  0x22. #554–555 double walk **animation** speed only. #613 requests animation
  when clearing DOWN; #614 copies a skill property, not a new HP test. #477 delays
  repel packets, not damage computation. The review links `EFFECT.TBL` to packet
  consumers and distinguishes support voice record IDs by BVP bank.
* Shared the existing hit bits through `Battle/btlActionHitFlags.h` without importing
  incompatible action views. Reused the engine particle UV and event ADX constants;
  #751 adds `HSND_AFS_STATUS_RETRY` in the owning header for the voice archive retry,
  not a playback state. #728–732 follow all three retail formula tables; removed
  the obsolete keep-numeric comment next to #731 `DATFORMULA_RECOVER_SHOCK`.
* Lead-approved shared names for #545–549: `BTL_CMD_CALC_TARGET` (3),
  `BTL_CMD_CALC_READY` (5), `BTL_MENU_RESUME_LIST` (6), `BTL_CMD_CALC_ANALYZE` (7),
  `BTL_CMD_CALC_AUTO` (8). In addition to the census sites, propagated these to
  the 13 matching `work->state` stores in `btlEffect.c` (review lines 2002, 2030,
  2117, 2120, 2134, 2138, 2143, 2148, 2150, 2155, 2159, 2163, 2166). Stores of 2
  stay numeric. The getter fallback and outer action switch belong to walkfix.
  Also mirrored the two non-census RHS literals in #481–482 so `(x & MASK) == MASK`
  uses identical expressions on both sides. These 15 authorized literals do not
  inflate coverage.

## Exact site proof

`manifest_render.py verify-sites --status approved manual` recognized all 1,254
conversions but reported **42 false positives**. Its greedy ordinal match consumes
an unrelated following named point when a converted expression drops out of the
census. This also understates the number that disappeared (288 vs 315).

<worktree> reconstructs the approved substitutions from the original
manifest and `manual.py`, then maps the complete token streams across include and
whitespace changes in all 45 files. It checks every non-review point at its new
file, line and column with the same key, context, value, enum hint or naming kind.
It then matches new points exclusively at reviewed coordinates. Reproduce in the
batch worktree with `python -B <worktree> 29767cd2b2 final.json`;
`proof.py`, `single.py`, `battle.jsonl`, `rows.tsv` and both raw censuses are
in the same scratch directory. No verifier or baseline exception was added.

Raw literals 18,589 → 17,335. Named points 17,276 → 18,215 (+934 guarded, +5 hand).
315 leave the census (68 composite, 247 single-name replacements). All **34,611**
other records preserved, zero missing, zero extras. The table accounts for each
diagnostic; the actual records on both sides are identical. Coordinates are
`line:column` on the before and after trees; `enum` and `macro` denote named points.

| File stem | Key | Before | After | Preserved | Ordinal reported |
|---|---|---:|---:|---|---|
| btlAction | BtlAction.flags | 3448:51 | 3454:51 | enum | 0x40 |
| btlAction | BtlAction.flags | 3809:38 | 3815:38 | 0x40 | enum |
| btlAction | BtlAction.flags | 4701:75 | 4707:75 | enum | 0x2 |
| btlAction | BtlAction.flags | 5454:22 | 5460:22 | 0x2 | 0x8000 |
| btlAction | BtlAction.flags | 5945:44 | 5951:44 | 0x8000 | enum |
| btlAction | BtlAction.flags | 6992:25 | 6998:25 | enum | gone |
| btlAction | BtlAction.flags | 7026:30 | 7032:30 | enum | gone |
| btlAction | BtlAction.flags | 7086:34 | 7092:34 | enum | gone |
| btlAction | BtlAction.flags | 7320:33 | 7326:33 | enum | gone |
| btlAction | Battle.flags | 4088:45 | 4094:45 | enum | 0x4000 |
| btlAction | Battle.flags | 5834:28 | 5840:28 | 0x4000 | enum |
| btlAction | Battle.flags | 6244:20 | 6250:20 | enum | 0x4000 |
| btlAction | Battle.flags | 6635:36 | 6641:36 | 0x4000 | enum |
| btlAction | Battle.flags | 7101:36 | 7107:36 | enum | gone |
| btlAction | Battle.flags | 7136:28 | 7142:28 | enum | gone |
| btlAction | Battle.flags | 7147:24 | 7153:24 | enum | gone |
| btlCamera | B64CameraWork.flags | 8371:29 | 8371:29 | enum | 0xfffd |
| btlCamera | B64CameraWork.flags | 8372:29 | 8372:29 | 0xfffd | 0x2 |
| btlCamera | B64CameraWork.flags | 8374:31 | 8374:31 | 0x2 | 0x4 |
| btlCamera | B64CameraWork.flags | 8377:31 | 8377:31 | 0x4 | 0x8 |
| btlCamera | B64CameraWork.flags | 8380:31 | 8380:31 | 0x8 | enum |
| btlCamera | B64CameraWork.flags | 8395:22 | 8395:22 | enum | gone |
| btlEfficacy | BtlAction.activeFlags | 427:32 | 428:32 | enum | 0x40 |
| btlEfficacy | BtlAction.activeFlags | 1300:28 | 1301:28 | 0x40 | gone |
| btlEfficacy | BtlAction.flags | 2319:60 | 2320:60 | enum | gone |
| btlFormation | BtlEffectNode.flags | 3124:51 | 3128:51 | enum | gone |
| btlMain | Battle.flags | 1675:26 | 1675:26 | enum | gone |
| btlMain | Battle.flags | 1875:25 | 1875:25 | enum | gone |
| btlMain | Battle.flags | 2842:25 | 2842:25 | enum | gone |
| btlVoice | Battle.flags | 9518:33 | 9518:33 | enum | gone |
| btlVoice | Battle.flags | 9529:33 | 9529:33 | enum | gone |
| btlVoice | Battle.flags | 9539:33 | 9539:33 | enum | gone |
| btlVoice | Battle.flags | 9552:33 | 9552:33 | enum | gone |
| btlVoice | Battle.flags | 9563:33 | 9563:33 | enum | gone |
| btlVoice | Battle.flags | 9574:33 | 9574:33 | enum | gone |
| btlVoice | Battle.flags | 9585:33 | 9585:33 | enum | gone |
| btlVoice | Battle.flags | 9595:33 | 9595:33 | enum | gone |
| btlVoice | Battle.flags | 9605:33 | 9605:33 | enum | gone |
| btlVoice | Battle.flags | 9615:33 | 9615:33 | enum | gone |
| btlVoice | Battle.flags | 9626:33 | 9626:33 | enum | gone |
| bcm_main | BcmWork.supportKind | 3761:13 | 3762:13 | macro | gone |
| bcm_main | BcmWork.supportKind | 3956:13 | 3957:13 | macro | gone |

## Gate evidence (594, epyc)

* Fresh split, full verify: 14,049 unique addresses. Identical status and
  `normalized_diff` for every file/address vs `merged594.json`: 10,247 MATCH,
  3,800 NONMATCHING, two STUB. First party 8,238 MATCH / seven NONMATCHING.
* Full verify and build were on `b8e08763d0`. The only later source delta replaces a
  blank line with a comment: expanding the mask had put `btlActionRollEntersBadState`
  beyond the 25-line documentation threshold. Documented DOWN vs FEAR and reverified
  `btlSupport.c`: all 74 functions MATCH, identical address set and normalized diffs.
* Ninja build passed. Loadable image SHA-1 `9203646d9aa48ff24eb4ba4b328b02df468a9483`;
  SLUS_216.21 `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb`. Entire linked report
  identical (9,396 functions linked, same three demotions); progress check passed.
* `enum_sites.py --check --rows` accepted 528/528, no problems or warnings.
  Readability `--gate` passed: `magic_key` 1,227 → 1,105 and `magic_site`
  16,038 → 14,759. The key threshold also removes residual sites from the
  reported totals; raw conversion counts above do not take credit for those.
* Per the train cutover, interrupted the generic ninja audit batch after checksum
  and progress checks. The integration train owns the remaining generic audits,
  full pytest and the single post-merge `--update --write-docs` pass. No baseline
  files were changed in this batch.

## Orpheus references

Read-only `git grep -wF` of all 427 referenced spellings at Orpheus `origin/main`
`79c3f3b9ee8d` outside parked, p4, third_party and decomp: no references. No existing
identifier was renamed or removed; the shared hit bits are still visible through the
owning header. No port changes.

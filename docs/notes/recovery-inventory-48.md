# Recovery inventory 48: w2-fclshop: the reviewed readability-wave-2 names, params, fields, types and header comments for the facility shop (Event/Fcl)

(from `p3fes-complete` `1642927ed7` =; status reference the baseline report; the branch then merged `p3fes-complete` at, `0ad47856dc`, status reference the baseline report: see "The merge of"; the first gate table and the readability counts below are those of the first run at; the merge's own gates are in the merge section). Input: <worktree> (w2rev-fclshop's final answer
on w2-fclshop's proposals: 523 rows in G01-G12 + X01) and `w2rev-fclshop.tsv` (reasons) with the proposer's `w2-fclshop-functions.tsv` / `-comments.tsv` (evidence, comment texts). One commit per
group (G01..G12), then two housekeeping commits. Nothing is merged or published. the gates ran on epyc (`~/p3decomp/w2s`, podman image `localhost/p3decomp-ci`).
Run output cited below: <worktree> (the full gate run at `5f7064085a`; the last commit only changes the readability / truth baselines, re-checked: see Gates) and
`orpheus_refs.txt` (same folder).

| kind | rows in the list | applied |
| --- | ---: | ---: |
| function renames (G01 40, G03 91, G05 91, G06 12, G07 12) | 246 | **246** |
| inline rename `FclMiscRequestSlot` -> `FclMiscMarkSlotForRelease` (G01) | 1 | 1 |
| static data rename `sFclShopLevelRows` -> `sFclShopFirstVisitRows` (G05) | 1 | 1 |
| parameter rows (G01 16, G03 30, G05 27, G06 1, G07 4) | 78 | **51 renamed**, 6 no-op rows (old == new), **21 skipped** (G03: below) |
| field rows (G02 14, G04 8, G08 2, G10 3) | 27 | 27 (G02's through the merge of the two partial views of the psStatus work) |
| type rows (G02 1 merge/delete, G08 1, G09 2, G10 2, G11 1) | 7 | 7 (one family per commit) |
| header comments (G12) | 156 | **156** (7 texts completed or corrected, below) |
| X01 (6 function rows + 1 field row for the data batch) | 7 | not applied here, by instruction |

Class of the 246 new `config/name_sources.txt` lines: `inferred` 246. Of the 246: 8 replaced module-address names (`fclMisc003c9ab0/9b00/9ba0`, `fclCombine003cf080/120/630/fac0`, `fclShopMisc003fb290`),
3 replaced wrong real names (`fclMesWindowSetUserData` -> `psStatusSetPersonaTint`, `sdkSpritePackDestroy` -> `fclSpritePackFree`, `fclShopTitleNoDraw` -> `fclShopBgDrawNone`), 235 were `FUN_` / `func_` placeholders.

## Commits

| commit | group | what |
| --- | --- | --- |
| `79b915e840` | G01 | fclMisc.c: 40 names (MsgAssist, psStatus, psModel, bank manager) + the inline rename + 16 param rows |
| `c7de9b5e8e` | G02 | fclMiscTypes.h: `FclMesWindowWork` deleted, `FclMiscMenuWork` merged into `FclMiscScreenWork` (facility, personaTint, drawLow/HighCallback), `FclMiscEffectWork.personaId/pendingPersonaId`, `FclMiscRequest.messageIndex` |
| `e1263b0ec3` | G03 | fclShop.c: 91 names (15 node families, sequence entry points, money node) + 9 param rows |
| `160f86a06c` | G04 | fclShop.h / fclShopTypes.h: `FclShopMain.messageFiles[4]/statusTask/selectedRequestId`, `FclShopListWork.shopMode/listKind`, mode/nodes/NEW-badge/requirement-kind comments |
| `18bffe83d4` | G05 | fclShopMisc.c: 91 names + `sFclShopFirstVisitRows` + 22 param renames + the social-link enum names |
| `025648fc8c` | G06 | BG manager: 12 names (3 files) + 1 param |
| `ef82ab89a8` | G07 | shared primitives: 12 names, call sites in mc.c / Camp status / fclCombine* / fclBankManager + 3 params + the `name_reviewed` line |
| `97e4359239` | G08 | `FclShopPersonaRef` -> `FclShopRequestRecord` {requestId, progress}, `fclShopContainsRequest` |
| `124a5356a2` | G09 | `FclShopResultTask` -> `FclRowMenu` |
| `9fce8bcbf0` | G10 | `FclShopTitle*` -> `FclShopBg*` (Manager / LayerDef / Layer / Layout / Event / Track, 56 identifiers incl. the 50 `sFclShopTitle*` statics of the fclCombine.c tables), `FclShopBgLayerDef.draw/setup/drawPhase` |
| `cfadda020a` | G11 | `FclShopHandles` -> `FclShopMenu` |
| `c2f0c0eb0a` | G12 | 156 header comments |
| `5f7064085a` | - | `name_sources`: 18 reasons reworded to evidence (the review-speak of the G07 / top menu rows) |
| `d32a6995b0` | - | readability baseline lowered + docs/readability.md; `name_truth_baseline.txt` 3 resolved findings pruned |

## What I skipped, and what I changed against the list

1. **21 G03 parameter rows are not applied** (the 20 `owner->shop` rows of 003e8ff0, 003e97f0, 003e98b0, 003ea600, 003ea6b0, 003ead10, 003eadd0, 003eba10, 003ebad0, 003ec090, 003ec150,
   003ec6f0, 003ec7b0, 003ecd30, 003ecdf0, 003ed420, 003eddd0, 003ede80, 003ee310, 003ee3d0, and `contextArg->context, context->context` of 003e6e80/`fclShopUpdateSequence`). In those 20
   functions the parameter `owner` is the `FclShopMain` that was passed in and the function already has a **local `shop`** (`shop = FUN_003c5460(gFclShopContext)`, the same type): renaming
   `owner` to `shop` redeclares it (my param tool refused: "new name already used"). The 9 rows that do not collide (the Start / TakeResult pairs without that local, `fclShopMoneyNodeFade
   type -> fadeType`, `fclShopMoneyNodeSetPrice value -> price`) are applied. `fclShopUpdateSequence(void *contextArg)` keeps the `void *` callback parameter and its typed alias
   `NmContext *context = contextArg;` (the row would need a prototype change in `fclFacility.c` and the callback registration).
2. **6 parameter rows are no-ops** in the list itself (`003f04f0 mode->mode`, `003f1ba0 itemId->itemId`, `003fb0c0 selling->selling`, `003fe850 title->title`, `003fef30 title->title`,
   `0040e610 entryIndex->entryIndex`); the `slotIndex->slotIndex` half of 003c8de0 is also a no-op (its `argA->messageIndex` half is applied). Rows whose old name is a **local** (003cda00
   `context->model`) rename the local; the parameter tool reports it.
3. **Social-link enum names (the list's rule (i) said "follow-up")**: the parent's brief says use the GameIds names where a site uses the ids, so `fclShopGetSocialLinkLevel` (003f03e0) now assigns
   `SOCIAL_LINK_UNUSED_JUSTICE` / `_EMPRESS` / `_PRIESTESS` (15 / 3 / 2) and `fclShopMisc.c` includes `GameIds/socialLinkIds.h`; unit status identical. The G12 comment of that function names them too.
4. **G08**: `FclShopRequestRecord` stays its own 4-byte struct, not a retype to the identical `DatCalendarSlot` (g_data.h): when I applied G08 the data batch (X01) still proposed the field names of `DatCalendarSlot`
   (value/counter -> requestId/progress, medium) and `FUN_0017c610/c670` were its functions; retyping would have coupled the two batches. After the merge the data batch's `DatRequestSlot` (g_data.h: `requestId`, `progress`, the same
   4 bytes and the same member names) and its accessors `datFindRequestSlot` / `datGetRequestSlotValue` (return `s16 *`) exist; I kept `FclShopRequestRecord` (the shop unit declares `FclShopRequestRecord *datFindRequestSlot(s16)` as its own typed view, `fclShopMisc.c:64`,
   and does not include g_data.h): a retype to `DatRequestSlot` is now a clean one-line follow-up if the lead wants a single type. Also done with the type row: the inline
   `fclShopContainsPersona` -> `fclShopContainsRequest` and two locals (`personaId` in 00403e40, `persona` in 004044c0 -> `requestId`, `record`). The `slot` words inside the measured-residual
   comments of `fclShopCompleteRequest` (a NONMATCHING function) are left as they were: they describe the table slot of the experiments.
5. **G02 details**: the merge replaced `FclMiscMenuWork.paramA/paramB/unk_1c/callbackE0/E4/valueC/valueE/step/total/unk_ea` by `preview.persona`, `alternatePreview.persona`, `preview`,
   `drawLowCallback/drawHighCallback`, `fadeInFrames`, `fadeOutFrames`, `slideFrames`, `slideFrame`, `labelMode`; `paramA.active` (+0x22) is `preview.persona.id` (0x20 + 2). The two callbacks are
   `void (*)(FclMiscScreenWork *)` like the existing `update` (the old `FclMiscCallback` was an unprototyped `int (*)`). `FclMiscParam` and `FclMiscCallback` are deleted: nothing uses them any
   more. `FclMiscScreenWork.flags/state/facility` got their bit/state comments from `psStatusUpdateTask`. The local `FclMisc9850Work` view in fclMisc.c is untouched (not in the list).
6. **G10 touches fclCombine.c** (the 50 `sFclShopTitle*` statics became `sFclShopBg*`, plus the type names): the statics follow the type family by prefix (`Title` -> `Bg`, e.g.
   `sFclShopBgDefsWeapon`, `sFclShopBgEventsAntiqueTrack12`), as the list says ("statics sFclShopTitle* -> sFclShopBg* with them").
7. **G12**: 156 of 156 comments inserted above the marker (below any `#pragma` / measured-note block, as w1 did). Several functions carry only matching notes (retail quirks, residuals) in or
   above their body (003ce2a0, 003cea50, 003eee80, 003f9e30, 003fea10, 003ffe60, 004064e0, 0040d640; the others have a `measured:` line above): the list defines those as "no descriptive comment"
   and the description is added anyway. Seven texts were **completed or corrected from the code**: 003cf6c0, 003f03e0, 003f04f0, 003ffe60 and 004045d0 are cut off in the list (the proposer's
   TSV cell ends mid-sentence, open parentheses); 00403410's "Days (or a bucket) left" now says what the code returns (3 no end date, 2 last day, 1 before the end, 0 past it); 003c8400 and
   003ca780 name the renamed parameters (`slotIndex`, `color`). Every text is respelled to the final names (placeholders of the 246 renames, the old type / static names of G05-G11).
8. **Names quoted in comments that were only on a work branch**: `fclShopStart`, `fclCombineStart`, `fclPanelStreamForEach`, `fclShopGetContext` and the words "panel stream" (the list asks for them: its rule (j)). They were dangling on this branch alone; since the merge of they exist (`cmt_apply.py` finds no unknown identifier in any G12 text).
9. **A process slip, repaired**: the G05 parameter rows were first only dry-run (the commit message said 22 names, the first G05 tree had none). Found when the G08 pass saw `slot` still in
   `fclShopCompleteRequest`; I applied them, verified the unit status-identical, and folded them into the G05 commit with `git commit --fixup` + `rebase -i --autosquash` over G06/G07
   (no conflict; the tree after the rebase is byte-identical to the verified fix-up tree: `git diff ORIG_HEAD HEAD` empty). The branch history above is the rebased one.
10. **Reasons**: the `name_sources` reason of each new line is the list's evidence column (`RE-DERIVED (code first):` / `compared with the proposal` / `raised from` prefixes removed, placeholders
    respelled to the final names), clipped at 400 characters; 4 were written by hand (003c8400, 003c8770, 003c9cd0, 003cf080: the list's text was a collision note) and 18 were reworded afterwards
    (the sprite-pack family said "the proposed fclShop* prefix", the top menu said "the proposal splits one object over two prefixes").
11. **`config/name_reviewed.txt`**: `sdkSpritePackDestroy 0040e580 right high honesty-1` followed the rename (`rename.py` rewrites the line); it now reads `fclSpritePackFree 0040e580 right high w2rev-fclshop`
    (the honesty-1 verdict was about the old name; the new name was judged by this review).
12. **Truth baseline** (`config/name_truth_baseline.txt`): the tool re-keyed `unit fclCombine003cf630` / `003cfac0` to the new `fclBankManager*` names, and the full gate said "3 baseline line(s) no longer fire":
    `outlier fclBankManager003cf160` (the module now has enough names in fclMisc.c to stop being an outlier) and the two re-keyed `unit` lines (the functions are inside the fclBankManager.c literal range
    that starts at 003cf160). Pruned with `name_truth.py --prune-stale`: 86 -> 83 lines (the gate: 82 -> 79 on the debt list).
13. **Not applied by design** (the list's rule (f)): every medium/low row (the AntiqueLayerN / CompanyLayer1 BG names, the six `...PollInput` clones, the Resume/Query clones, `FclShopMain.links`,
    `FclAssistManager.stateFlags`, the `FclShopReward/Requirement/Item/Entry` rows, the medium siblings of the shared primitives); X01 (data batch).

## Method

- **Functions**: `tools/rename.py` with `--no-unit-check` from plans made by <worktree> (one JSON per group and defining file; entries with `old` for the
  module-address / wrong names), then the full unit verify on epyc before each commit (`ep.sh v`: sync the worktree to `~/p3decomp/w2s`, `tools/verify.py` of the touched units, status compared
  with `merged551.json`: every group status-identical, `cmp_nv.py`).
- **Parameters**: `param_apply.py` (the rows' `old->new` pairs, token rename inside the function extent: not strings, comments or members; refuses a new name the function already uses; the same parameter
  position in every prototype of the function).
- **Fields**: the libclang scoped renamer of the other w2 batches (`f1_scan.py` / `f1_apply.py`, struct-scoped, spelling locations, both `NON_MATCHING` arms): G02 5 members, G04 5, G08 2, G10 3.
  Struct deletions / the merge, the array retype `requests[2]` -> `messageFiles[4]` (the `unk_70` pad is gone: `sizeof(FclShopMain)` check still 0x9c) and the callbacks retype were edited by hand.
- **Types / statics / the inline**: `tokren.py` (identifier tokens in src/include code and comments, `--config` for the reasons of `name_sources.txt` and the other lists, `--docs` for docs/*.md):
  G01 inline (4 uses), G05 static (3), G08 (13), G09 (40), G10 (56 identifiers, 312 uses), G11 (20).
- **Comments**: `cmt_apply.py` (insertion above the marker, `/* summary` + ` * detail */` wrapped at 118 columns, line endings kept).
- Epyc loop: after each commit `ep.sh reset` (push to the bare repo, check out a work branch in `w2s`): the sync only carries the diff against HEAD, so a stale checkout silently compiles the
  wrong tree (it cost me two bad runs: a `COMPILE_ERROR` of 702 functions and a scoped scan against old files, both caught by the result).

## Gates (epyc, `~/p3decomp/w2s`, tip `5f7064085a` for the full run; `d32a6995b0` adds baselines only)

Quoted from `gates.out` (clock times are epyc UTC; started 10:45:46, done 11:08:21):

| gate | result |
| --- | --- |
| full `tools/verify.py` vs the baseline report | `first-party functions scanned: 8245`, `MATCH 8238 (99.9%)`, `NONMATCHING 7`, `COMPILE_ERROR=0`; `14049 14049 differences: []` (status-identical) |
| `reloc_audit --gate` | rc=0, "0 functions reference at least one call target that is not the address retail calls" |
| `name_audit --gate` (truth gate) | rc=0, "name truth gate: no finding beyond the baseline (82 on the debt list)"; after the prune 79 (re-run at the tip: rc=0). The Persona 4 checkout is not mounted in the container: p4-body / p4-weak are skipped (as in the other batches' epyc runs) |
| `name_dupes --gate` | rc=0, "every registered address has one name" |
| `return_audit --gate` | rc=0, "2907 finding(s): 152 hard (9 first-party, 143 third-party), 0 new, 0 allowlist/baseline problem(s)" |
| `defuse_check --gate` | rc=0, "conflicts: 0 \| sites: 0 \| allowed: 33 \| stale: 0" |
| `ninja protos lint literals data reloc defuse` | rc=0 (`decomp_lint: 548 files, 0 findings`) |
| `proto_conflicts --gate --lint` | rc=0 |
| `eol_check` | "48 changed file(s); 0 with a wrong line ending" (the tip: 50 changed, 0 wrong) |
| `plausibility_audit --gate --callcast --unions --unions2 --puns --launder --pragmas --rwslots --argcast` | rc=0, every findings |
| `ninja readability` / `readability.py --gate` | rc=0, "no count above the baseline" (`btlEffect.c magic_key 33 > 32` is an area warning that exists without this batch); the baseline was lowered with `--update --write-docs` (commit `d32a6995b0`) |
| `pytest -q tests` | 1256 passed, 4 skipped, 12 subtests passed in 338.68s |
| `configure.py --force-split` + `ninja` | rc=0, `SLUS_216.21 sha1: 3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb  OK`, `check config/checksum.sha1` ran |
| `link_report` vs the same tree at `1642927ed7` (built separately: `linked_report.base551.json`) | scalar fields equal: True; `linked_functions 9396 9396`; same addresses and files linked: True; name fields that differ: 245 (the renamed functions that are linked); `plan_sha1` differs, as in the other batches (it hashes names) |
| `progress.py --check-dir progress` | "game code 99.79% (8,238 of 8,245 functions ...), whole executable 74.80%" (unchanged) |

Readability counts (baseline 551 -> now): `fn_placeholder` 4,021 -> 3,786, `fn_addr_named` 466 -> 458, `fn_ph_refs` 17,460 -> 16,140, `fn_nocomment` 1,896 -> 1,767, `field_unk_touched` 542 -> 539,
`field_unk_untouched` 1,541 -> 1,531, `param_ph_def` 77 -> 74, `param_ph_proto` 400 -> 397, `magic_key` 1,713 -> 1,712, `prov_upstream_unreviewed` 1,360 -> 1,352.

## The merge of (the fusion batch, which carries the data batch's)

`p3fes-complete` moved from `1642927ed7` to `0ad47856dc` (: 40 commits, `w2-data` G01-G05/F01-F06/X01 at, `w2-fclcomb` G01-G13 at). `git merge` conflicted in **21 files, 78 hunks**
(source and headers: 51 hunks in 15 files; config and docs: 27 hunks in 6 files). Every hunk was the same kind: a line both batches changed, one by respelling a call (`FUN_0040e3c0` -> `fclDrawPackSprite` here,
`FUN_0017c610` -> `datFindRequestSlot` there), plus a few places where the other batch also renamed a local or a field (`*arcana` -> `*itemId`, `selection_mask` -> `partnerMask`, `owner` kept). No logic differed.

- **Source hunks (51)**: `resolve_hunks.py` replaces each hunk by the `p3fes-complete` side with this batch's identifier map applied (`merge_map.json`: 1,029 spellings = the 246 placeholders in both hex cases, the 11 `old`
  names, the type / static / inline maps of G01, G05, G08-G11). That keeps their renames and adds mine. What a token map cannot know was then re-run with the group tools on the merged tree:
  `param_apply.py --merge` (the parameter rows whose old name came back from their side of a hunk: `owner` in `fclShopRootNodeStart`, `slot` in `fclShopCancelRequest` / `fclShopGetRequestState` /
  `fclShopRequestRequirementMet` / `fclShopCompleteRequest`; the 21 G03 rows I skipped in the first run are excluded by a list so they stay skipped), `lrename.py --merge` (the two G08 locals), and the field scan of G02 /
  G04 / G08 / G10 (the libclang scan cannot find a member that the header already renamed: it found `FclShopRequestRecord.id/level` in the hunk text; the six `work->effectId` uses in `fclMisc.c` came back from their side and
  the first full verify found them as a `COMPILE_ERROR` of `fclFacility.c`'s unit (`'effectId' is not a member`), fixed by hand).
- **Config (21 hunks)**: `config/name_sources.txt`, `symbols_recovered.txt`, `fnptr_cast_allowlist.txt`, `retail_view_allowlist.txt` by `cfgmerge.py`: a keyed three-way merge from the three index stages (their lines in their order, minus
  the keys this branch deleted, with this branch's replaced lines and its 246 additions; a key changed on both sides takes their line). The two baselines (`readability_baseline.json`, `docs/readability.md`) are theirs, regenerated
  by the ratchet (`--update --write-docs`). Then `tokren.py --config --docs` over the merged tree respelled the placeholders in config reasons and in `docs/matching-levers.md` / `docs/tu_census.md`
  (as w2-data did for its own names); `tools/branch_census.py` and `tools/call_census.py` also spell renamed placeholders but in prose about the census tools (`FUN_0040e3c0_u32` ...): left alone.
- **Comments and reasons that quote callees the other two batches named** (15 placeholders in my G12 texts, 3 `name_sources` reasons): `FUN_003c8ea0` -> `fclMiscGetRecordCount`, `func_00170ed0` -> `datGetItemRecord`,
  `func_00171110` -> `datGetItemName`, `FUN_0017c590/c610/c700/c750` -> `datRemoveRequest` / `datFindRequestSlot` / `datCountRequests` / `datRequestCountEnemyDefeat`, `FUN_0016bc80/bdb0/bf80` -> `datPsModelGet*`, `init.fusionId`
  -> `init.resultPersonaId`, ... (`respell_added.py`: only lines this branch added). The fusion batch's `fclShopCreateTasks` (003e0780) and `fclCombineCreateTasks` (003d0310) are not quoted in any text of this batch
  (`rg` finds no `fclShopCreate` / `fclCombineCreate` word in src, include, config or docs): nothing had to follow. `sFclShopTitleDefs{Accessory,...}` in one reason (a brace form the token map cannot see) is `sFclShopBgDefs{...}`.
- **Differences against the first run**: none in what is applied: the merged tree differs from `p3fes-complete` in the same 51 files as the pre-merge branch differed from (the two baselines included: the merge takes theirs, the commit after the merge regenerates them). `FclMiscRequest.argA` (`messageIndex`), `FclMiscEffectWork.effectId` (`personaId`) and the rest of the field plan are intact.

Merge gates (epyc `~/p3decomp/w2s`, merge commit `617f790f41`; clock = epyc time, 12:36:29-12:58:28, `gates-merge553.out` in the evidence folder): full verify `8245 / MATCH 8238 / NONMATCHING 7 / COMPILE_ERROR=0`, compared with
the baseline report `14049 14049 differences: []`; reloc rc=0; `name_audit --gate` rc=0 (79 on the debt list, none stale); `name_dupes` rc=0; `return_audit` "2907 finding(s) ... 0 new"; `defuse` rc=0 (conflicts 0, allowed 33);
`ninja protos lint literals data reloc defuse` rc=0 (`decomp_lint: 548 files, 0 findings`); `proto_conflicts` rc=0; `eol_check` "49 changed file(s); 0 with a wrong line ending"; `plausibility_audit` (all flags) rc=0;
`readability.py --update --write-docs` (11 totals fell) then `--gate` rc=0, `ninja readability` rc=0; `pytest` 1256 passed, 4 skipped, 12 subtests passed in 329.99s; `configure.py --force-split` + `ninja` rc=0 with **both** checksums:
`loadable image sha1: 9203646d9aa48ff24eb4ba4b328b02df468a9483  OK` and `SLUS_216.21 sha1: 3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb  OK`; `link_report` against a **fresh base build of `0ad47856dc`**
(`~/p3decomp/w2sb`, `linked_report.base553.json`): scalar fields equal: True, `linked_functions 9396 9396`, same addresses and files linked: True, name fields that differ 245 (the renamed linked functions), `plan_sha1` differs (it hashes names);
`progress.py --check-dir progress`: "game code 99.79% (8,238 of 8,245 functions ...), whole executable 74.80%" (unchanged).
Readability baseline after the merge ( baseline -> now): `fn_placeholder` 3,849 -> 3,614, `fn_addr_named` 387 -> 379, `fn_ph_refs` 15,969 -> 14,649, `fn_nocomment` 1,797 -> 1,668, `field_unk_touched` 536 -> 533,
`field_unk_untouched` 1,538 -> 1,528, `param_ph_def` 71 -> 68, `param_ph_proto` 399 -> 396, `magic_key` 1,713 -> 1,712, `prov_upstream_unreviewed` 1,279 -> 1,271, `unit_findings` 77 -> 74. (The commit after the merge changed one reason
text and the two baseline files; `name_audit`, `name_dupes`, `readability --gate`, `eol_check` and the name tests were re-run on it: see the end of this section.)

## Orpheus references (`origin/main` `339c476` at the merge; `7692575` at the first run; excluding `parked/p4` and the decomp submodule; `orpheus_refs.txt`, `orpheus_refs-merge553.txt`)

Old names still spelled there (all outside the decomp's source tree: the C code does not use them): `config/mirror_zero_init.txt:83` (`FclShopTitleRow`), `tools/p3/callshape.py:383` (`FclShopTitleDef`),
`tools/mipsdiff/sigs.txt:3379,3586` (`fclMesWindowSetUserData`, `sdkSpritePackDestroy`), `tools/p3/data/twinmap.tsv` (9 rows: `fclCombine003cf080/120/630/fac0`, `fclMesWindowSetUserData`,
`fclMisc003c9ab0/9ba0`, `fclShopMisc003fb290`), `tools/p3/ziprange.py:29,51,69` (`.requests`: another struct, not `FclShopMain`). Placeholder spellings of 26 renamed addresses:
`config/mirror_fixes_late.txt` (8 rows: `fun_003c8b50`, `003cda60`, `003cdf40`, `003ce060`, `0040e3c0`, `0040e610`, `0040ec50`), `config/port0_views.tsv:5`, `config/port_symbols_manual.txt:80,87`
(`fun_00403920`), `docs/decomp_followups.md:637`, `docs/p3/M2-REPORT.md`, `M3-REPORT.md`, `SAVE-IMPORT.md`, `bug-classes.md`, `docs/platform/crt_callers.tsv:329`, `tools/mipsdiff/cases.py:6104`,
`tools/p3/routes/velvet-fuse.route:3`. Those are address-keyed or documentation spellings; none needs an edit for the decomp to build.

## Left behind

epyc `~/p3decomp/w2s` (the gate checkout, 1.2 GB) and, until the push is done, `~/p3decomp/w2sb` (the base build for the link report); the temporary ref `tmp/gate553` in epyc's bare repo (deleted at the end); the (branch not merged into `p3fes-complete` or published beyond `history`). Scratch scripts in <worktree> (plans, tools, the notes' inputs).

## Appendix: the 246 renames

### G01: fclMisc.c (MsgAssist, psStatus, psModel, bank manager) (40 names)

| address | was | now |
| --- | --- | --- |
| 003c8400 | placeholder | `fclMiscRequestSlotLoad` |
| 003c8550 | placeholder | `fclMiscUpdateSlotLoads` |
| 003c8770 | placeholder | `fclMiscMarkSlotForRelease` |
| 003c88d0 | placeholder | `fclMiscCreateMsgAssistTask` |
| 003c89a0 | placeholder | `fclMiscUpdateMsgAssistTask` |
| 003c8b50 | placeholder | `fclMiscUpdateRequest` |
| 003c8de0 | placeholder | `fclMiscQueueRequest` |
| 003c9840 | placeholder | `psStatusUpdateNop` |
| 003c9ab0 | `fclMisc003c9ab0` | `psStatusIsLoaded` |
| 003c9b00 | `fclMisc003c9b00` | `psStatusSetPreview` |
| 003c9ba0 | `fclMisc003c9ba0` | `psStatusSetPreviewPersona` |
| 003c9cd0 | `fclMesWindowSetUserData` | `psStatusSetPersonaTint` |
| 003c9e00 | placeholder | `psStatusSetLabelMode` |
| 003c9f10 | placeholder | `psStatusSetFadeInFrames` |
| 003c9f60 | placeholder | `psStatusSetFadeOutFrames` |
| 003ca780 | placeholder | `psStatusDrawSprite` |
| 003cb100 | placeholder | `psStatusDrawLowCombine` |
| 003cb1f0 | placeholder | `psStatusDrawHighCombine` |
| 003cb960 | placeholder | `psStatusDrawLowBook` |
| 003cba50 | placeholder | `psStatusDrawHighBook` |
| 003ccc30 | placeholder | `psStatusDrawLowAntique` |
| 003ccc40 | placeholder | `psStatusDrawHighAntique` |
| 003cd0a0 | placeholder | `psStatusDrawLowBattle` |
| 003cd0b0 | placeholder | `psStatusDrawHighBattle` |
| 003cd590 | placeholder | `psStatusDrawLowShuffle` |
| 003cd5a0 | placeholder | `psStatusDrawHighShuffle` |
| 003cda00 | placeholder | `psModelDummyUpdateTask` |
| 003cda60 | placeholder | `psModelCreateTask` |
| 003cdba0 | placeholder | `psModelSetPersona` |
| 003cdf40 | placeholder | `psModelFadeColor` |
| 003ce060 | placeholder | `psModelFadeAmbientLight` |
| 003ce180 | placeholder | `psModelFadeDirectionalLight` |
| 003ce2a0 | placeholder | `psModelUpdateTask` |
| 003cea50 | placeholder | `psModelRender` |
| 003cf080 | `fclCombine003cf080` | `psModelDestroyTask` |
| 003cf120 | `fclCombine003cf120` | `fclBankManagerCreate` |
| 003cf630 | `fclCombine003cf630` | `fclBankManagerIsBusy` |
| 003cf6c0 | placeholder | `fclBankManagerAllocBank` |
| 003cfac0 | `fclCombine003cfac0` | `fclBankManagerCloseSameSide` |
| 003cfb50 | placeholder | `fclBankManagerUpdateSlots` |

### G03: fclShop.c (node families, sequence, money node) (91 names)

| address | was | now |
| --- | --- | --- |
| 003e6dc0 | placeholder | `fclShopGetMode` |
| 003e6e80 | placeholder | `fclShopUpdateSequence` |
| 003e86c0 | placeholder | `fclShopLoadNodeStart` |
| 003e8740 | placeholder | `fclShopLoadNodeTakeResult` |
| 003e87c0 | placeholder | `fclShopLoadNodeInit` |
| 003e8830 | placeholder | `fclShopLoadNodeDestroy` |
| 003e8860 | placeholder | `fclShopLoadNodeUpdate` |
| 003e8e10 | placeholder | `fclShopLoadNodeDraw` |
| 003e8e20 | placeholder | `fclShopRootNodeStart` |
| 003e8ff0 | placeholder | `fclShopRootNodeTakeResult` |
| 003e90b0 | placeholder | `fclShopRootNodeInit` |
| 003e9160 | placeholder | `fclShopRootNodeDestroy` |
| 003e94f0 | placeholder | `fclShopRootNodeUpdate` |
| 003e96f0 | placeholder | `fclShopRootNodeDraw` |
| 003e97f0 | placeholder | `fclShopBuyNodeStart` |
| 003e98b0 | placeholder | `fclShopBuyNodeTakeResult` |
| 003e9970 | placeholder | `fclShopBuyNodeInit` |
| 003e9a90 | placeholder | `fclShopBuyNodeDestroy` |
| 003e9af0 | placeholder | `fclShopBuyNodeUpdate` |
| 003ea4d0 | placeholder | `fclShopBuyNodeDraw` |
| 003ea600 | placeholder | `fclShopSellNodeStart` |
| 003ea6b0 | placeholder | `fclShopSellNodeTakeResult` |
| 003ea770 | placeholder | `fclShopSellNodeInit` |
| 003ea7e0 | placeholder | `fclShopSellNodeDestroy` |
| 003ea820 | placeholder | `fclShopSellNodeUpdate` |
| 003eac40 | placeholder | `fclShopSellNodeDraw` |
| 003ead10 | placeholder | `fclShopArmsCombineNodeStart` |
| 003eadd0 | placeholder | `fclShopArmsCombineNodeTakeResult` |
| 003eaeb0 | placeholder | `fclShopArmsCombineNodeInit` |
| 003eaf30 | placeholder | `fclShopArmsCombineNodeDestroy` |
| 003eaf90 | placeholder | `fclShopArmsCombineNodeUpdate` |
| 003eb940 | placeholder | `fclShopArmsCombineNodeDraw` |
| 003eba10 | placeholder | `fclShopTradeNodeStart` |
| 003ebad0 | placeholder | `fclShopTradeNodeTakeResult` |
| 003ebb90 | placeholder | `fclShopTradeNodeInit` |
| 003ebc70 | placeholder | `fclShopTradeNodeDestroy` |
| 003ebcb0 | placeholder | `fclShopTradeNodeUpdate` |
| 003ebfe0 | placeholder | `fclShopTradeNodeDraw` |
| 003ec090 | placeholder | `fclShopQuestNodeStart` |
| 003ec150 | placeholder | `fclShopQuestNodeTakeResult` |
| 003ec210 | placeholder | `fclShopQuestNodeInit` |
| 003ec280 | placeholder | `fclShopQuestNodeDestroy` |
| 003ec2c0 | placeholder | `fclShopQuestNodeUpdate` |
| 003ec6a0 | placeholder | `fclShopQuestNodeDraw` |
| 003ec6f0 | placeholder | `fclShopQuestCancelNodeStart` |
| 003ec7b0 | placeholder | `fclShopQuestCancelNodeTakeResult` |
| 003ec870 | placeholder | `fclShopQuestCancelNodeInit` |
| 003ec8e0 | placeholder | `fclShopQuestCancelNodeDestroy` |
| 003ec920 | placeholder | `fclShopQuestCancelNodeUpdate` |
| 003ecce0 | placeholder | `fclShopQuestCancelNodeDraw` |
| 003ecd30 | placeholder | `fclShopBookNodeStart` |
| 003ecdf0 | placeholder | `fclShopBookNodeTakeResult` |
| 003eceb0 | placeholder | `fclShopBookNodeInit` |
| 003ecf80 | placeholder | `fclShopBookNodeDestroy` |
| 003ecfe0 | placeholder | `fclShopBookNodeUpdate` |
| 003ed310 | placeholder | `fclShopBookNodeDraw` |
| 003ed380 | placeholder | `fclShopBookRegistNodeStart` |
| 003ed420 | placeholder | `fclShopBookRegistNodeTakeResult` |
| 003ed4e0 | placeholder | `fclShopBookRegistNodeInit` |
| 003ed5a0 | placeholder | `fclShopBookRegistNodeDestroy` |
| 003ed5e0 | placeholder | `fclShopBookRegistNodeUpdate` |
| 003edd80 | placeholder | `fclShopBookRegistNodeDraw` |
| 003eddd0 | placeholder | `fclShopHelpNodeStart` |
| 003ede80 | placeholder | `fclShopHelpNodeTakeResult` |
| 003edf20 | placeholder | `fclShopHelpNodeInit` |
| 003edf80 | placeholder | `fclShopHelpNodeDestroy` |
| 003edfc0 | placeholder | `fclShopHelpNodeUpdate` |
| 003ee2d0 | placeholder | `fclShopHelpNodeDraw` |
| 003ee310 | placeholder | `fclShopTalkNodeStart` |
| 003ee3d0 | placeholder | `fclShopTalkNodeTakeResult` |
| 003ee480 | placeholder | `fclShopTalkNodeInit` |
| 003ee4e0 | placeholder | `fclShopTalkNodeDestroy` |
| 003ee510 | placeholder | `fclShopTalkNodeUpdate` |
| 003ee560 | placeholder | `fclShopTalkNodeDraw` |
| 003ee570 | placeholder | `fclShopMoneyNodeStart` |
| 003ee5f0 | placeholder | `fclShopMoneyNodeInit` |
| 003ee640 | placeholder | `fclShopMoneyNodeDestroy` |
| 003ee670 | placeholder | `fclShopMoneyNodeUpdate` |
| 003ee920 | placeholder | `fclShopMoneyNodeDraw` |
| 003eec60 | placeholder | `fclShopMoneyNodeFade` |
| 003eed10 | placeholder | `fclShopMoneyNodeSetPrice` |
| 003eed90 | placeholder | `fclShopSubtitleNodeStart` |
| 003eee10 | placeholder | `fclShopSubtitleNodeInit` |
| 003eee50 | placeholder | `fclShopSubtitleNodeDestroy` |
| 003eee80 | placeholder | `fclShopSubtitleNodeUpdate` |
| 003ef2b0 | placeholder | `fclShopSubtitleNodeDraw` |
| 003efb40 | placeholder | `fclShopBgNodeStart` |
| 003efbc0 | placeholder | `fclShopBgNodeInit` |
| 003efc20 | placeholder | `fclShopBgNodeDestroy` |
| 003efc60 | placeholder | `fclShopBgNodeUpdate` |
| 003efca0 | placeholder | `fclShopBgNodeDraw` |

### G05: fclShopMisc.c (shop logic) (91 names)

| address | was | now |
| --- | --- | --- |
| 003f0090 | placeholder | `fclShopGetFirstVisitMessageId` |
| 003f00b0 | placeholder | `fclShopGetFirstVisitFlagId` |
| 003f0350 | placeholder | `fclShopNextCatalogRow` |
| 003f03e0 | placeholder | `fclShopGetSocialLinkLevel` |
| 003f04f0 | placeholder | `fclShopCheckAvailability` |
| 003f06e0 | placeholder | `fclShopPickLine` |
| 003f15d0 | placeholder | `fclShopAddMoney` |
| 003f1720 | placeholder | `fclShopAddItem` |
| 003f1830 | placeholder | `fclShopRemoveItem` |
| 003f1910 | placeholder | `fclShopCountOwned` |
| 003f1ba0 | placeholder | `fclShopMakeItemFromId` |
| 003f1dc0 | placeholder | `fclShopMakeItemFromEquipSlot` |
| 003f25e0 | placeholder | `fclShopAddStockRowItems` |
| 003f2940 | placeholder | `fclShopAddEntryListItems` |
| 003f2d60 | placeholder | `fclShopRefreshRowStates` |
| 003f2dc0 | placeholder | `fclShopRefreshRowState` |
| 003f3280 | placeholder | `fclShopCompareListRows` |
| 003f33d0 | placeholder | `fclShopCreateBuyList` |
| 003f3fc0 | placeholder | `fclShopListDrawPanelWeapon` |
| 003f4350 | placeholder | `fclShopListDrawPanelAccessory` |
| 003f45e0 | placeholder | `fclShopListDrawPanelDrugstore` |
| 003f4870 | placeholder | `fclShopListDrawPanelCompany` |
| 003f4de0 | placeholder | `fclShopListDrawPanelAntique` |
| 003f55b0 | placeholder | `fclShopDrawListRow` |
| 003f86a0 | placeholder | `fclShopListDrawRowWeapon` |
| 003f8a00 | placeholder | `fclShopListDrawRowAccessory` |
| 003f8e10 | placeholder | `fclShopListDrawRowDrugstore` |
| 003f9220 | placeholder | `fclShopListDrawRowCompany` |
| 003f9510 | placeholder | `fclShopListDrawRowAntique` |
| 003f99d0 | placeholder | `fclShopAddOwnedEquipRows` |
| 003f9b20 | placeholder | `fclShopRefreshSellRow` |
| 003f9e30 | placeholder | `fclShopCreateSellList` |
| 003fa210 | placeholder | `fclShopListUpdateWeapon` |
| 003fa520 | placeholder | `fclShopListUpdateAccessory` |
| 003fa800 | placeholder | `fclShopListUpdateDrugstore` |
| 003faae0 | placeholder | `fclShopListUpdateCompany` |
| 003fadc0 | placeholder | `fclShopListUpdateAntique` |
| 003fb0c0 | placeholder | `fclShopQuantityOpen` |
| 003fb290 | `fclShopMisc003fb290` | `fclShopQuantitySetItem` |
| 003fb2f0 | placeholder | `fclShopQuantityReadBuyInput` |
| 003fb530 | placeholder | `fclShopQuantityReadSellInput` |
| 003fb6b0 | placeholder | `fclShopQuantityPanelUpdate` |
| 003fbc00 | placeholder | `fclShopQuantityPanelDraw` |
| 003fbe70 | placeholder | `fclShopComparisonStart` |
| 003fbf20 | placeholder | `fclShopComparisonUpdate` |
| 003fc060 | placeholder | `fclShopComparisonDrawWeapon` |
| 003fc980 | placeholder | `fclShopComparisonDraw` |
| 003fd820 | placeholder | `fclShopPartyListCreate` |
| 003fd8a0 | placeholder | `fclShopPartyListDestroy` |
| 003fe020 | placeholder | `fclShopCreateEquipList` |
| 003fe850 | placeholder | `fclShopCreateFusionPersonaList` |
| 003fea10 | placeholder | `fclShopAddOfferRows` |
| 003feb30 | placeholder | `fclShopRefreshOfferRow` |
| 003fee40 | placeholder | `fclShopRefreshOfferRows` |
| 003fef30 | placeholder | `fclShopCreateTradeList` |
| 003ffe60 | placeholder | `fclShopMenuCreate` |
| 004003a0 | placeholder | `fclShopMenuDestroy` |
| 004003f0 | placeholder | `fclShopMenuUpdate` |
| 004006c0 | placeholder | `fclShopMenuDrawPanelDefault` |
| 00400740 | placeholder | `fclShopMenuDrawPanelDrugstore` |
| 004008f0 | placeholder | `fclShopMenuDrawPanelAntique` |
| 00400b90 | placeholder | `fclShopMenuDrawRow` |
| 00402400 | placeholder | `fclShopMakeItemFromSource` |
| 004032f0 | placeholder | `fclShopAcceptRequest` |
| 00403340 | placeholder | `fclShopCancelRequest` |
| 00403380 | placeholder | `fclShopGetRequestState` |
| 00403520 | placeholder | `fclShopHasExpiredRequest` |
| 00403610 | placeholder | `fclShopRemoveExpiredRequests` |
| 004037e0 | placeholder | `fclShopGetRequestAvailability` |
| 00403800 | placeholder | `fclShopGetRequestEndMonth` |
| 00403830 | placeholder | `fclShopGetRequestEndDay` |
| 00403860 | placeholder | `fclShopGetRequestRequirement` |
| 00403880 | placeholder | `fclShopGetRequestReward` |
| 004038a0 | placeholder | `fclShopGetRequestRewardMoney` |
| 00403920 | placeholder | `fclShopRequestWantsEnemyDefeat` |
| 00403970 | placeholder | `fclShopRequestRequirementMet` |
| 00403f20 | placeholder | `fclShopRequestGiveReward` |
| 00404120 | placeholder | `fclShopRequestConsumeRequirement` |
| 004044c0 | placeholder | `fclShopCompleteRequest` |
| 004045d0 | placeholder | `fclShopFillRequestRows` |
| 00405ac0 | placeholder | `fclShopCreateRequestList` |
| 00405d60 | placeholder | `fclShopRequestListDestroy` |
| 00409c80 | placeholder | `fclShopFillBookRows` |
| 00409f50 | placeholder | `fclShopCreateBookList` |
| 0040a6d0 | placeholder | `fclShopBookListSetSortMode` |
| 0040c6f0 | placeholder | `fclRowMenuCreate` |
| 0040c9a0 | placeholder | `fclRowMenuDestroy` |
| 0040ca00 | placeholder | `fclRowMenuUpdate` |
| 0040cad0 | placeholder | `fclRowMenuDraw` |
| 0040d410 | placeholder | `fclShopScriptOpen` |
| 0040d490 | placeholder | `fclShopScriptWait` |

### G06: BG manager (fclShopMisc.c, fclShopBGManager.c, fclDrawSprite.c) (12 names)

| address | was | now |
| --- | --- | --- |
| 0040ec50 | placeholder | `fclDrawSpriteDrawNumberText` |
| 0040eef0 | placeholder | `fclDrawSpriteDrawNumberGlyph` |
| 00410d30 | placeholder | `fclShopBgSetupMaestroRow` |
| 00410e70 | placeholder | `fclShopBgAdvanceMaestroRow` |
| 004110e0 | `fclShopTitleNoDraw` | `fclShopBgDrawNone` |
| 004110f0 | placeholder | `fclShopBgAdvanceMoneySync` |
| 00411190 | placeholder | `fclShopBgAdvanceSubtitleSync` |
| 00400d60 | placeholder | `fclShopMiscBgManagerCreate` |
| 00400e30 | placeholder | `fclShopMiscBgManagerDestroy` |
| 00400e90 | placeholder | `fclShopMiscBgManagerUpdate` |
| 00401420 | placeholder | `fclShopMiscBgManagerSetLayout` |
| 004015a0 | placeholder | `fclShopMiscBgManagerSetTarget` |

### G07: shared Fcl UI primitives (fclShopMisc.c definitions, callers elsewhere) (12 names)

| address | was | now |
| --- | --- | --- |
| 0040d5e0 | placeholder | `fclDrawRect` |
| 0040dcc0 | placeholder | `fclDrawTriangle` |
| 0040e300 | placeholder | `fclSpritePackInit` |
| 0040e360 | placeholder | `fclSpritePackDestroy` |
| 0040e3c0 | placeholder | `fclDrawPackSprite` |
| 0040e3f0 | placeholder | `fclDrawPackSpriteEx` |
| 0040e450 | placeholder | `fclSpritePackCreate` |
| 0040e4f0 | placeholder | `fclSpritePackLoadSets` |
| 0040e580 | `sdkSpritePackDestroy` | `fclSpritePackFree` |
| 0040e610 | placeholder | `fclSpritePackDrawSprite` |
| 0040e710 | placeholder | `fclSpritePackDrawSpriteEx` |
| 0040eb50 | placeholder | `fclDrawNumber` |


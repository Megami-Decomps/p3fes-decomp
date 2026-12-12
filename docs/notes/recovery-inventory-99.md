# Recovery inventory 99: sitesfix: apply batch of the sitesaudit (round-5 magic-number rules: the wrong rewrites, the rule guards, the unconverted approved sites)

epyc scratch `~/p3decomp/sitesfix`) from `p3fes-complete` (`a24935d3aa`, report `merged594.json`), merged with the newest green tip (see section 6) before the final gates. Inputs: <worktree> / `.md`, `SITESAUDIT-APPLY.tsv` (groups R, X, A, C), `sitesaudit-fixes.patch` (the audit's verified patch; re-derived here as scripts so it re-runs on any tree). Scratch and scripts: <worktree> (`sitesfix_edit.py` respell / revert / convert, `edit_rules.py`, `ratchet_correct.py`, `mkmanifest.py`, `gates.sh`). Nothing is merged or published by this batch.

The audit found no mass of unreviewed rewrites (4,315 census literals + 905 text-only sites rewritten by the four batches, 12 wrong); this batch applies its fixes.

## 1. Commits

| group | commit | what | sites |
| --- | --- | --- | --- |
| R1 | `839559dab7` | `btlFormationCreateResetPacket` flag argument: `UNIT_GENUS_MASK_PC` -> `BTLFORMATION_RESET_POSITION` (btlAction.c:1413, :1484) | 2 |
| X | `bcfe7e6a23` | `config/enum_rules.txt`: `f-formreset-call` split by argument (`f-formreset-genus` + new rule `r5e1-formreset-genus`), `r5e1-btlpacket-flags` files guard, `r5e3-personaflags` file list; `tests/test_enum_rules_guards.py` (5 tests) | 3 records |
| R2 | `303cf1ad5e` | **RATCHET CORRECTION**: ten reviewed-WRONG conversions back to the literals + `config/readability_baseline.json` / `readability_identities.txt` raised by exactly those sites (own commit) | 10 |
| docs | `4afba28853` | `docs/naming.md`: the ratchet-correction rule (one paragraph under "Ratchet identity") | - |
| C | `52feda4082` | the 79 approved sites no rule reached + 15 sibling-value sites = 94 edits in 22 files, three `#include`s | 94 |
| A | `3107b9a44e` | the approve rows: `docs/notes/sitesfix-approved-rows.tsv` (78 groups); executable form <worktree> | 145 sites |
| notes | (this file) | batch notes | - |

Not committed by this batch (by the train's rule): `readability.py --update --write-docs` (regenerated once after the merges).

## 2. What changed

**R1 respell** (`src/Battle/btlAction.c:1413`, `:1484`): the flag argument of `btlFormationCreateResetPacket(genusMask, flags)` read `UNIT_GENUS_MASK_PC` (family `f-formreset-call` listed value 1 twice, first name wins); it is `BTLFORMATION_RESET_POSITION` (`... | BTLFORMATION_RESET_SKIP_MOVING` at :1484, reviewed row r5erev-e1.tsv#338).

**X rule guards** (`config/enum_rules.txt`, `tests/test_enum_rules_guards.py`):
* `f-formreset-call` split by argument: `f-formreset-genus` {UNIT_GENUS_MASK_PC=1, UNIT_GENUS_MASK_EC=2} for rule `r5e1-formreset-genus` (`btlFormationCreateResetPacket:0`), `f-formreset-call` {BTLFORMATION_RESET_POSITION=1, BTLFORMATION_RESET_SKIP_MOVING=0x8000} (now `include: Battle/btlFormation.h`) for `r5e1-formreset-call` (`:1`). Proof on the original literals (`btlFormationCreateResetPacket(2, 1)` / `(3, 0x8001)` put back in a scratch tree): `--list` gives `2 -> UNIT_GENUS_MASK_EC`, `3 -> UNIT_GENUS_MASK_PC | UNIT_GENUS_MASK_EC`, `1 -> BTLFORMATION_RESET_POSITION`, `0x8001 -> BTLFORMATION_RESET_POSITION | BTLFORMATION_RESET_SKIP_MOVING`.
* `r5e1-btlpacket-flags`: `files: ^src/Battle/(?!btlUnit\.c$)`: the receiver regex `^\w*[pP]acket\w*->$` matches every pointer called *packet*, and btlUnit.c's payload structs (BtlUnitPacketModel, BtlUnitColorWork, BtlUnitPacketResource, BtlUnitPacketRotateTowardUnit) have their own `flags` words. A type-aware scan of every `->flags` + `BTLPACKET_FLAG_*` use found no other non-BtlPacket receiver.
* `r5e3-personaflags`: `Social/gc_res\.c$` removed from `files:` (`persona` there is a `GcResPersona`, the card-texture slot word: 1 slot in use, 2 loaded).
* `tests/test_enum_rules_guards.py` (5 tests): the file parses, no `values:` family lists one value under two names (fails on the old `f-formreset-call`), the reset-packet arguments have their own families, the two file guards exclude btlUnit.c / gc_res.c and keep the files they were reviewed for.

**R2 ratchet correction** (own commit, section 3): ten wrong conversions back to the literals: btlUnit.c:1650 / 1682 `BTLPACKET_FLAG_WAIT_TARGET` -> `0x20` (the bit selects the target's HOME position, `BtlUnitPacketRotateTowardUnit.flags`), :3192 `~BTLPACKET_FLAG_AUTO_DESTROY` -> `~1`, :3214 `BTLPACKET_FLAG_AUTO_DESTROY` -> `1` (`BtlUnitPacketModel.flags`: special transparency), :3228 `BTLPACKET_FLAG_WAIT_TARGET` -> `0x20` (idle animation), :3441 `BTLPACKET_FLAG_AUTO_DESTROY` -> `1` (`BtlUnitColorWork.flags`: colour fade from alpha 0), :3841 `BTLPACKET_FLAG_10` -> `0x10` (`BtlUnitPacketResource.flags`); gc_res.c:297 / 411 / 530 `PERSONA_FLAG_VALID` -> `1` / `~1u` / `1` (`GcResPersona.flags`).

**A approve rows** (right sites no reviewed row named exactly): 145 sites in 78 (key, value, constant) groups, recorded as a manifest <worktree> (70 `enum` rows approved, scope = the files of the sites, evidence = the code reading; 8 `manual` rows for composite spellings such as `DAT_BUFF_BIT(..)` or keys that are not plain census keys). The tree has no registry for magic-number approvals (the in-tree record of a name is its rule + evidence in `config/enum_rules.txt`; verify-sites / `--check` read manifests), so nothing in the tree changes for A; the 78 groups are listed in `docs/notes/sitesfix-approved-rows.tsv` (key, value, constant, scope, sites, evidence).

**C convert** (the 79 approved sites no rule reached, + 15 sibling-value sites of the same keys = 94 edits in 22 files, MATCH-gated by the per-unit verify and the full verify below; three `#include`s the new constants need: `btlEfficacy.c` GameIds/charIds.h, `itfPanel.c` Event/Fcl/fclRound2Ids.h, `k_vpad.c` Kosaka/Field/k_majorIds.h). By group: 

| group | edits | what | constant |
| --- | --- | --- | --- |
| physcond | 37 | `datCalcUnitPhysicalCondition(..)` compares and the `datCalcCalcDamage` local `condition` (datCalc.c), `switch (datGetPhysicalCondition(..))` case labels (btlEfficacy.c, _h_camp_status.c, _h_camp_comu.c) | `PHYSICAL_CONDITION_NORMAL .. SICK` (0..5) |
| itemcat | 17 | `switch (datGetItemCategory(..))` case labels (brp_seq.c, itfPanel.c, _h_camp_system.c, fclShopMisc.c) | `FCL_SHOP_CAT_WEAPON .. ITEM` (0..4) |
| datunit-id | 10 | `F:DatUnit.id` compares / cases in datCalc.c, btlAction.c, btlTarget.c, btlEfficacy.c (the e1 charid rule is scoped to the battle files) | `PC_YUKARI` 2, `PC_AIGIS` 3, `PC_SHINJIRO_OR_METIS` 9, `PC_MAX`, `CHAR_THE_REAPER`, `CHAR_COUNT` |
| adxse / bup / adxbgm | 13 | mode bytes of the ADX_SE / BUSTUP / ADX_BGM nodes: `==` forms of mt_evtMain.c, editor pages of mt_evtMenu.c (the switchexpr rules cover mt_evtMain.c switches only) | `EVT_ADXSE_*`, `EVT_BUP_*`, `EVT_ADXBGM_TRANS` |
| klbox0 | 4 | `entry->type == 0` in k_lbox.c | `KLBOX_ENTRY_LABEL` |
| idle-anim | 4 | `case 3` / `case 0x11` of btlCameraInitStateAnalyze / btlUnitUpdateAnimation (HIGH rows, left behind a held `-m` rule) | `BTLUNIT_ANIM_IDLE_AILMENT` / `_LOWHP` |
| majornone | 3 | `fldMajorId == -1` (rule family value is 0xffffffff) | `FLD_MAJOR_NONE` |
| unitpc-part | 2 | k_event.c (rule restricted to battle files) | `DATUNITPC_PARTICIPATING` |
| single sites | 4 | `FUN_0016dba0(..) == 0x0a` (placeholder alias of datGetSocialLinkLevel); `area.bank >= 3`; `status == 3` of kwlnTaskGetState; `datScriptRunFormula(14 /* ... */)` (the comment existed only for the old first-site ratchet owner rule) | `SOCIAL_LINK_MAX_LEVEL`, `EVT_FLAG_BANK_COUNT`, `KWLNTASK_STATE_DESTROY`, `DATFORMULA_RECOVER_SHOCK` |

The audit lists 79 sites as CONVERT; this batch converts 78 of them (+ the 16 siblings: 94 edits). `mdlEffect.c:27638` (`battle->flags & 4` -> `BTL_FLAG_UNK04`, an id-name: no claim, file outside the btlflag rule's scope) is listed by the audit as optional and is **not** converted. Kept numeric on purpose (audit KEEP-NUMERIC, 104 sites): u8 / u16 complement masks (MATCH: `& ~NAME` is nd 31 / 279 / 80 / 34 in btlEffect.c and 74 / 67 in btlFormation.c), the RESRC_TYPE_nn id-names, per-file message / archive / sound families (51 sites the manifest rows' scope `*` reports falsely), held MEDIUM constants (HSND_CHANNEL_VOICE outside battle code, PSS_PAK_EXTRA_SHEET, CLND_DAYPARTS_STATE_*), btlVoice.c:6809.

## 3. The ratchet correction

`readability.py --gate` refuses the ten reverts: three identities rise above `config/readability_identities.txt` (`F:BtlUnitColorWork.flags` 3 -> 4, `F:BtlUnitPacketModel.flags` 5 -> 7, `F:BtlUnitPacketRotateTowardUnit.flags` new, 3 sites = the two reverted `0x20` + the existing `& 2`). A wrong name had hidden debt that was never paid; there is no HIGH replacement (BTLUNIT_ROTATE_FLAG_TOWARD_HOME is MEDIUM, the other payload words have no reviewed names). Owner/project ruling (12/11): the revert lands as a documented RATCHET CORRECTION in a commit of its own, raising exactly those identities by exactly the reverted sites; never folded into another commit.

Proof (<worktree>, run on the tree with the ten reverts, before any lowering): it refuses unless only `magic_key` / `magic_site` rows rose and the identities that rose are exactly the three below, then raises exactly those rows:

| row | before | after | why |
| --- | --- | --- | --- |
| total `magic_key` | 1,227 | 1,228 | `F:BtlUnitPacketRotateTowardUnit.flags` is a flagged key again |
| total `magic_site` | 16,038 | 16,044 | +1 (`btlUnit.c:3441`) +2 (`:3214`, `:3228`) +3 (`:1650`, `:1682` and the existing `& 2` at `:1648`) |
| area `Battle` | `magic_key` 123, `magic_site` 1,657 | 124, 1,663 | the same +1 / +6 |
| unit `include/Battle/btlUnit.h` `magic_key` | 5 | 6 | the new key's owner |
| unit `src/Battle/btlUnit.c` `magic_site` | 81 | 87 | the six sites are written there |
| identity `F:BtlUnitColorWork.flags` (include/Battle/btlUnitTwinTypes.h) | 3 | 4 | btlUnit.c:3441 |
| identity `F:BtlUnitPacketModel.flags` (src/Battle/btlPacket.c) | 5 | 7 | btlUnit.c:3214, :3228 (:3192 `~1` is not a census site) |
| identity `F:BtlUnitPacketRotateTowardUnit.flags` (include/Battle/btlUnit.h) | - | 3 | btlUnit.c:1650, :1682, :1648 |

`git diff` of the commit: `config/readability_baseline.json` 5 lines, `config/readability_identities.txt` 3 lines (+1 new), btlUnit.c 7 lines, gc_res.c 3 lines; nothing else. The gc_res.c reverts and btlUnit.c:3192 / :3841 raise nothing (their keys stay under three literal sites). Before the commit `readability.py --gate` rc 1 (7 counts: 4 rows + 3 identities), after rc 0. Overall the batch still lowers the ratchet: with the C commit the census is `magic_key` 1,221 / `magic_site` 15,982 against the baseline 1,227 / 16,038 (**-6 keys, -56 sites**) and against the corrected baseline 1,228 / 16,044; the final `--update` (the train) lowers the baseline to those numbers.

Rule (added to docs/naming.md, "Ratchet identity"): a baseline may rise only in a separate "ratchet correction" commit that reverts a reviewed-WRONG conversion, site for site.

## 4. Differences from the audit

* **R split in two commits.** The audit's group R mixes the two respells (no ratchet effect) and the ten reverts (ratchet effect); the respells are R1, the reverts are the ratchet-correction commit.
* **Group X: only the three guards the batch brief named** (`r5e1-btlpacket-flags`, `f-formreset-call`, `r5e3-personaflags`). The audit's other X rows (physcond getter list, `switch (getter)` forms, the ADX / BUP editor files, DatUnit.id scope, manifest scope) stay tooling / rule follow-ups: the sites are converted by hand in C, so a re-apply of those rules finds nothing to do (`enum_sites.py --check --rows` over every approved enum row of `r5-all.manifest.jsonl`: 1,438 ok / 12 no-constant / 31 no-rule-for-key at and unchanged here; the 12 + 31 are cross-batch / hand rows the audit already explained). The new rule record `r5e1-formreset-genus` is named after its argument; `r5e1-formreset-call` keeps its name and covers argument 1.
* **Group A in the tree = a table**, not a registry: the decomp has no in-tree record of approved magic-number sites (a name's record is its rule + evidence in `config/enum_rules.txt`; approvals live in manifests under <worktree>). `docs/notes/sitesfix-approved-rows.tsv` carries the 78 groups; `sitesfix.manifest.jsonl` is the executable form (70 `enum` rows approved with scope = the files, 8 `manual` rows for composite spellings, `manifest.py` validation: 0 problems).
* **C re-derived on**: the audit's patch was re-made by `sitesfix_edit.py convert` from a fresh census of the 594 tree (value filter lowered so 0 / 1 sites carry keys); it reproduces the audit's 94 edits (22 files) site for site, the audit's verified patch byte for byte on.
* **W (BTL_COMMAND_FLAG_CAMERA_SIDE_VIEW_ALLOWED)** was added and withdrawn: the constant is a held row, never in the tree: nothing to do.
* **Group Q** (what-if of the held MEDIUM rows): nothing applied; for the owner's MEDIUM decision the audit's finding stands: the what-if rewrites 379 literals, 367 of them matched by held rows.

## 5. rtools3 tooling follow-up list (findings of the audit, for the next tools batch)

1. **verify-sites aligns by ordinal inside (file, key, context)**: one converted or composite site shifts every later site of its group, which prints as `M 0x40 -> M 0x80` (21 of the 40 flags3 lines, 26 of 122 UNAPPROVED lines of the e1 what-if, about 185 of the landed-gate lines). Align by source position (line / column through the diff) or by a stable site id, not by ordinal.
2. **Composite spellings** (`~NAME`, `A | B`, `DAT_BUFF_BIT(x)`) have no census record, so they always print as UNAPPROVED / `gone`. Compare the composite's constituent names with approved rows of the same key (the audit's token diff does), or give `readability.py` a record for them.
3. **The e2 converter drops 297 of the 344 reviewed rows** (47 `enum` rows; 131 `manual`, 106 `numeric-candidate`): rows whose `final` is prose (`existing RESRC_TYPE_*`), whose value cell is `~`-truncated or lists several values, or whose verdict is `REJECT` with replacement text, never become an `enum` row, so verify-sites on `r5e-e2.manifest.jsonl` reports 831 unapproved sites that have approved rows. Read prose / truncated cells or hold the rows, never `manual`.
4. **A row's rule guard must be its `scope`** (files, `argpat`, `func`, `recv`): NMUI_SOUND_* (guard `HSND_BANK_COMMON_SE, 0, 0`), nmMesWindowRequestCurrentMessage message banks, H_Cdvd_ArchiveGetFile paks and `F:BtlPacket.flags` are keys shared by several families / structs; with scope `*` every other call is 'approved site not converted' (51 false positives at) and nothing notices a rule rewriting a differently-typed receiver.
5. **Check by key, not only by value**: add `verify-sites --by-key` (every rewritten site's KEY has a row with this constant): this is what separated the three payload-struct cases.
6. **Duplicate values in one family** (`f-formreset-call`): `manifest_render` preflight and `enum_sites.py --check` should error on one value under two names in a `values:` family (enum-based families were not scanned by the audit).
7. The census records values > 1 only: 0 / 1 sites (PC_HERO, NMUI_SOUND_CURSOR / CONFIRM, ELEMENT_SLASH / STRIKE) are rewritten by `zero_ok` families without ever being in a reviewed row or an expected site set.
8. A ratchet correction should be a tool step (`ratchet_correct.py` of this batch is the prototype: refuses unless only `magic_key` / `magic_site` rows and exactly the expected identities rose, prints the proof table).

## 6. Gates

Run on epyc (`~/p3decomp/sitesfix`, container `localhost/p3decomp-ci`) on branch tip `3107b9a44e` ( + the six commits above); <worktree>. Per the parent's train ruling (12/12: landing switches to trains, every generic gate is re-run on the train) the generic steps were cut once the batch-specific proofs and the full verify were green.

| gate | result |
| --- | --- |
| `tools/verify.py` full vs `merged594.json` (14,049 functions; first-party MATCH 8,238 / NONMATCHING 7) | **0 status differences, 0 `normalized_diff` differences, 0 size differences** |
| per-unit verify of the 21 touched units (2,527 functions) at the C commit, before the full run | 0 differences |
| `enum_sites.py --check` | ok (160 families, 218 rules, 0 problems, 0 warnings) |
| `enum_sites.py --check --rows` over the 1,481 approved enum rows of `r5-all.manifest.jsonl` | 1,438 ok / 12 no-constant / 31 no-rule-for-key = the numbers (no regression; the 43 are cross-batch / hand rows) |
| rule proofs | `--list` of the four edited rules: nothing pending; the original literals put back at btlAction.c:1413 / 1484: `r5e1-formreset-genus` gives `2 -> UNIT_GENUS_MASK_EC`, `3 -> UNIT_GENUS_MASK_PC \| UNIT_GENUS_MASK_EC`, `r5e1-formreset-call` gives `1 -> BTLFORMATION_RESET_POSITION`, `0x8001 -> BTLFORMATION_RESET_POSITION \| BTLFORMATION_RESET_SKIP_MOVING` |
| `readability.py --gate` | rc 0, no count above the baseline (`magic_key` 1,221, `magic_site` 15,982: below the baseline 1,227 / 16,038 by 6 / 56); at the ratchet-correction commit alone: rc 1 before the baseline rows, rc 0 after |
| `reloc_audit --gate` | rc 0 |
| `name_audit` / `name_dupes` / `name_truth` / `return_audit` / `defuse_check` `--gate` | rc 0 each (0 new) |
| `proto_conflicts --gate --lint`, `eol_check a24935d3aa`, `plausibility_audit --gate` (all flags), `proto_names lint --gate` | rc 0; 29 changed files, 0 with a wrong line ending; 0 new |
| `pytest tests` | 1,613 passed, 18 skipped, 12 subtests (incl. the 5 new tests); the four enum / readability / owner test files again after the notes: 169 passed |
| not run here (the train re-runs them): `ninja protos lint literals data reloc defuse` and `ninja readability` (this fresh clone has no `build.ninja`; `readability.py --gate` was run directly), `gen_game_ids.py --check` (rc 1 on epyc: needs the game ISO), force-split + checksums, link_report, progress, `readability.py --update --write-docs` | - |

Merge before landing: this branch is on (`a24935d3aa`); `p3fes-complete` moved on to a batch merge before (`81a1d9d627`): the edits are content-anchored (every site asserts its literal), the train merges 595 first.

## 7. Orpheus references

`git grep -w` in Orpheus `origin/main` (`79c3f3b9e`, excluding parked / third_party) for `BTLPACKET_FLAG_WAIT_TARGET`, `BTLPACKET_FLAG_AUTO_DESTROY`, `BTLPACKET_FLAG_10`, `PERSONA_FLAG_VALID`, `f-formreset-call`, `r5e1-btlpacket-flags`, `r5e3-personaflags`: no hit. No name is added, removed or renamed (the constants stay defined, only literals take names or names go back to literals), so no `config/port_symbols_manual.txt` row is affected. The port rewrites decomp text through `config/mirror_fixes.txt` / `mirror_fixes_late.txt` / `mirror_zero_init.txt` (file, old text, new text): of the 75 rows whose file this branch touches, 74 still find their old text in the changed sources; the one that does not (`mirror_fixes_late.txt:170`, `src/Kosaka/Field/k_unit.c`, the `// Retail falls through with H_Cdvd_FileExists' false (zero) result ...` text) does not find it on either: not caused by this batch.

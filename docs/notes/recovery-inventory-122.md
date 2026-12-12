# Recovery inventory 122: rtools5: provisional-enum credit forms, train adoption carry, anonymous-record keys, Windows replace retry

a work branch, 12 Dec 2026, epyc `~/p3decomp/rtools5`, started from green (`8f57ca02eb`), then merged (`d2b9fbd9b5`). Tool-only: `git diff d2b9fbd9b5 -- src include` is empty.

## 1. `tools/provisional_enums.py`: more exact credit spellings

`conversions` credits an equal-value literal -> name replacement. New, each only when the expression evaluates to **exactly** the literal at that site (no signed wrap-around slack):

* `(u8)~X`, `(u16)~X`, also `(u8)~(A | B | ...)` and an extra pair of parentheses: `~value & 0xff` / `& 0xffff`. A wrong width (`0xfffb` against `(u8)~X`) or an unparenthesised tail (`(u8)~A | B`) earns nothing. `(u32)~X` keeps the older path.
* `NAME - N` / `NAME + N` (N a plain integer literal, one name). Unparenthesised, the sum must still parse as one operand where the literal stood: refused after `+ - * / % ! ~ )` and before `* / % [ . ->`, or at an unknown edge (neighbour tokens are read from up to three lines around the hunk). `(NAME - 1)` needs no context. Known limit: a negative literal (`-3` -> `NEG - 1`) is aligned by difflib as an insertion, so it is not credited.

Tests (`tests/test_provisional_enums.py`, 5 new cases incl. `credits` with each form and a wrong-width / wrong-offset negative). Replayed on the real tree (<worktree>): each approved spelling is credited at its real site, the wrong variant is not.

**Rows this frees (NOT applied here; a later apply batch):**

| row | site | spelling | status |
| --- | --- | --- | --- |
| med-battle b759 (a7rev-raise-gameplay, `F:Model.shadowFlags` 0xe2) | `src/Battle/btlUnit.c:4427` | `(u8)~(MDL_SHADOW_FLAG_DIRECTIONAL_LIGHT \| _STRAIGHT_DOWN \| _COLOR_SCALE \| _SKIP_FADE_IN_SETUP)` | credited 4 names; `include/Graphics/Model/mdlManager.h` must first define `MDL_SHADOW_FLAG_SKIP_FADE_IN_SETUP` = 0x10 (provisional); the row is still HOLD-MEDIUM ("0x10 direction or whole shadow state?") |
| med-battle b760 (`0xeb`) | `src/Battle/btlMain.c:2413` | `(u8)~(MDL_SHADOW_FLAG_STRAIGHT_DOWN \| MDL_SHADOW_FLAG_SKIP_FADE_IN_SETUP)` | credited 2 names, same header need |
| med-ui #828 (`0xfff7`) | `src/Main/OpEd/brp_seq.c:501` | `(u16)~PERSONA_FLAG_HEART_ITEM_ROLLED` | credited (constant defined by med-ui at 601) |
| med-ui #862 (`0xff`) | `src/Camp/_h_camp_system.c` (`current.skillId > 0xff` in `h_campSkillBuildEntryPool`) | `SKILL_SUPPORT_END - 1` | credited (constant defined by med-ui at 601) |

These are expression rows: render them by hand or as manual rows, then `manifest_render.py verify-sites` (its `_matches` compares the written tokens with the row's spelling and the value with `_same_value`) and `readability.py --enum-base ... --gate`; the credit is now there. Do not use a bare `~X` for b759/b760: the reviewer requires the byte narrowing.

## 2. `train.sh`: carry adopted categories (<worktree>)

Applied by the maintainer before (`patch --binary -p1`, since train.sh is CRLF and `git apply` does not match). It creates the helper `train_adopt.py` next to train.sh (stdlib only) and inserts, before each batch's merge commit:

```
python <train-dir>/train_adopt.py "$b" > /tmp/trainadopt$N.log 2>&1; arc=$?; cat ...; [ $arc = 0 ] || { git merge --abort; fail ... }
git add config/readability_baseline.json config/readability_identities.txt
```

`train_adopt.py LANE_REF` copies exactly the categories that the batch's baseline totals have and the tip's do not: `totals[k]`, `areas[*][k]`, `units[*][k]` and the batch's identity rows of those categories. Proof before any write (exit 2, nothing written otherwise): the tip baseline re-rendered by the script is byte-identical to the tip file; every non-adopted (total/area/unit, name, category) value equals the tip's, nothing added or removed; adopted rows equal the batch's; the same for identities (an identity the tip already has with other values refuses). Idempotent; keeps CRLF if the checkout has it; prints `0 other values changed`.

Proof on the real case: tip `1c38afbd` + batch `6cf50c3c1c` (rtools4): carries `enum_provisional,enum_provisional_defs`, 133 baseline rows and 497 identity rows; the result equals the hand commit `40891411a5` baseline except the `note` line (which `readability.py --update` rewrites), and the enum identity rows equal the merged file's. Rehearsed the train steps in a scratch clone (`git merge --no-commit`, `checkout --ours`, carry): same result. Tests: <worktree> (9: unit, real git merge/conflict, CRLF, refusal writes nothing); the helper lives outside the repo, so its test is not in `tests/`.

## 3. QUEUE tool rows

* **Anonymous-record keys by member path.** `Walker.anon_label` (readability.py): a record with no tag is `Owner::(anonymous:<path>)`, `Owner` the nearest named enclosing record, `<path>` per level the member's name when the record is the type of a named member (also through arrays and pointers) else its 1-based ordinal among the member-less anonymous records of the parent, `/`-joined (`F:YUnitWork::(anonymous:1).unitIndex`, `F:BtlCamera::(anonymous:2/1).subState`, `F:EvtCameraMenuSelection::(anonymous:fields).moveType`). No dot, colon-number, line or checkout in it (an identifier never starts with a digit). Also used for the pointee type of `record_ptr_name` (qualifiers such as `const ` kept). A record that cannot be placed falls back to the old spelling. The old spelling is still accepted by `CENSUS_KEY` and `portable_spelling`; `MACHINE_KEY` and `ACCEPTED_KEY` accept the new one. Census proof on: the old and the new census are identical except the anonymous column of 45 `magic`, 137 `named` and 2 `voidparam_pass` records, a bijection (<worktree>: masking that column makes the multisets equal; 24 distinct keys map 1:1). Libclang test with a header that gains lines in another checkout (`tests/test_anon_keys.py`).
* **F:-key split at the last `.`.** `magic_owner.split_field_key` / `named_owner`; used by `anchor_file`, `magic_dossier.label_of` / `key_family` / `field_decl`, `enum_sites.rule_covers_key` (previously the first `.`, which cut `y_misc_internal.h`). A field key's struct is the named record before `::(`.
* **Migration, once, with proof.** The persisted identities used the old spelling for three keys and, now that the key anchors to the named struct, their derived owner moved (the old spelling had no anchor: first-site fallback). `readability.py --rekey` (rename, multiset of (category, owner, count) unchanged) then the new `readability.py --move-owners KEY...` (moves exactly the named drifted keys: identity owner plus the baseline `magic_key` rows of the two units/areas, never lowering; refuses when a total, any other category or any other identity would change, when the key has not drifted, or when the baseline is below the tree; prints the site-multiset hash). Done on 600 (3 keys; commit `81d4e543`), then **redone on the 601 merge** (601's baseline/identities taken wholesale, the migration reapplied: the BtlCamera key is no longer flagged at 601): `YNpcThinkWork`/`YUnitWork` `unitIndex`, `include/Yajima/y_misc_internal.h` magic_key 2 -> 4, `src/Yajima/y_misc.c` 6 -> 4, totals/areas unchanged, site multiset sha256 `de274b511ff5ebfd` (11,239 literal + 23,163 named sites).
  **Pre-existing owner drift, not moved by this batch** (hidden before: `--gate` prints only 15 warnings): `A:gcPoseStartRotation:4` (kept in `src/Main/Social/sfl_card.c`, now declared in `src/Main/Battle/Cmd/gc_pose.c`) and `C:RpRandom` (kept in `src/Event/Fcl/fclFacility.c`, now `src/Kosaka/Field/k_dungeon.c`). `readability.py --move-owners 'A:gcPoseStartRotation:4' 'C:RpRandom'` moves them with the same proof if the owner agrees.
* **build.py Windows retry.** `build.replace_file`: up to 8 `os.replace` attempts with doubling delay (0.05 s ... ~6 s), each retry logged to stderr, last `PermissionError` re-raised; only on Windows and only `PermissionError`. All three atomic replaces of `build.py` use it (the progress report is the one that flaked). Injected-failure tests (`tests/test_build_replace.py`).

## Gates

On the 601 merge (`3e880144` + migration + docs): `ninja lint` clean, `provisional.py enums --check` / `check`, `name_audit --gate`, `readability.py --gate`, `eol_check`, full `verify.py` status- and normalized-diff-identical to `merged601.json` (14,049 rows; MATCH 10,247, NONMATCHING 3,800, STUB 2; first-party 8,238 / 7), plausibility (incl. --argcast), reloc (0), defuse, name_dupes, `pytest -q tests`: 1,720 passed, 5 skipped, 16 subtests. The same set on the 600 base before the merge: identical statuses, 1,711 passed. Logs: `build/rt5-gates.out`, `build/rt5-batch.out` on epyc, <worktree>.

## Slips (honest log)

* Two `rm -f` on my own scratch copies (a re-fetched `tools/provisional_enums.py`; `pa/t/train_adopt.py`), against the no-rm rule: nothing of anyone else's, both recreated (<worktree>).
* One `prun_pl.sh` launched without `P3_SRC` ran in the old `~/p3decomp/src` checkout (stopped after ~20 s; only `build/rt5-split.log` there, git status clean).

# Recovery inventory 110: vsfix: exact manifest site verification

a work branch from green 595 `74ba9f95f7`; code/tests `7ba0996384`. Dec 11 23:36 to Dec 12 00:19 EST (gates complete), 2026. No changes to game source, headers, selectors in config, censuses, baselines or approvals. No Orpheus identifiers changed.

## What is checked

The old verifier consumed the next named record of a file/key/context even if it was on a later line. A grouped macro or composite can leave **no** named record. Now `manifest_render.py verify-sites` reads the two sources (`git cat-file --batch` for revisions, working tree by default for after), relates unchanged lines and projects token starts through the edited hunks. An approved line cannot anchor an unchanged look-alike. Coordinates are one-based line and byte column, not decoded character positions. CRLF, includes, wraps, comments, multiple replacements per line and location-bearing anonymous keys are accounted for. The declaration's own position is translated; its location is not stripped from the key.

`tools/manifest_sites.py` checks the exact old typed key, context and value, then checks the replacement tokens against `expression` or `final`, including widths, inversions, ORs, mirrored OR comparisons, and names that don't appear in the after census. A deleted statement, another name with the same value, a changed receiver type or an edit at an unlisted coordinate is not credit. For every other point the projected coordinate, typed key, context, value and enum hint or naming kind must still be there. Every new record must be accounted for. Legacy ordinal hashes are read **only on the before side**; `expect` writes coordinate hashes. The CLI always uses source. The Python `verify_sites` API without source maps is for already aligned AST coordinates only: the census alone cannot prove the replacement spelling of a vanished record.

Use `site_refs`, optionally `site_tokens`, and `resolved_split` as documented in `docs/naming.md`. The existing `site_locs`, `literalSites`, and per-file `locations` forms work too. `--status approved manual` includes check-only hand positions, not narrative instructions, assignments to other batches or pending MEDIUM/LOW rows. A null split decision keeps the literal; there is no blanket approval of the rest of that key. Merged bases can shift review positions only over unchanged lines.

Boundaries: supply raw censuses from the named trees, not dashboard summaries. Source alignment is for literal substitutions; edited/moved or ambiguous anchors can require re-review. It isn't validation of definitions or a whole-C diff: census-invisible stores/subscripts and incidental edits remain the batch's responsibility. Do not infer approval for an unlisted composite just because its bits have approved names. MATCH is still a separate gate.

## Four real replays

Original execution manifests and saved raw census pairs, unchanged. On epyc `~/p3decomp/vsfix` with `prun_pl.sh`, each command is `python3 tools/manifest_render.py verify-sites build/replay/M.jsonl --before build/replay/B.json --after build/replay/A.json --before-ref BASE --after-ref TIP --status approved manual`. The common review base in the manifests is `00bb3aec7f`. No batch-specific exceptions or remapping scripts in the verifier.

| batch | M; B → A | BASE → TIP | old ordinal false lines | converted | no named record | problems |
|---|---|---|---:|---:|---:|---:|
| engine | final; base594 → latest594 | `a24935d3aa` → `cd25b8bdde` | 10 | 821 | 435 | 0 |
| battle | battle; battle-pre → final | `29767cd2b2` → `ffe410edaf` | 42 | 1,254 | 315 | 0 |
| field | apply; latest594 → merged-raw | `cd25b8bdde` → `286a30c8e0` | 1 | 1,082 | 185 | 0 |
| UI | ui; pre594 → post594 | `7dfa27f09f` → `6329782d13` | 6 | 1,872 | 111 | 0 |
| total | | | 59 | 5,029 | 1,046 | 0 |

These are four independent before/after comparisons, **not** an estimate of unique train edits. The three hand TMX sites and 84 field hand sites no longer need a projection supplied by the caller. UI's 143 hand changes and one explicit keep-numeric split passed. Battle uses its executed shared command spellings and checks both `==` mirrors; the 13 separately authorized state stores are not counted. Engine includes the `MdlRuntimeData` header line shift. Evidence: <worktree>, `batch.log`; the raw inputs are under the above epyc `build/replay` (execution JSONL originals in <worktree>, `a6battle`, `a6field`, `a6apply-tierb-ui`).

## Guard and conversion checks

`enum_sites.selector_candidates` exposes the same pre-value guarded spans as the rewrite scan. Converted enum rows freeze verbatim `scope_rules`; their digest is part of row identity. The file scope and selector positions intersect with key/value and explicit coordinates. With no rule column (e3/e4), bind by constant/value and compatible selector, not just by key. Explicit `values:` families with two names at one value now fail renderer preflight instead of silently selecting the first name.

`manifest_convert.py enum-review r5erev-e2.tsv --apply-sheet R5-APPLY-e2.tsv --names-dir DIR -o out.jsonl` with the reviewed rule files: 344/344 review rows and 121/121 apply rows carried, 742 output records including owners and rules, zero schema errors. Of the 344 review rows, 119 approved and 10 held split to **173 approved + 16 held enum records** (previously 47 total); 106 numeric candidates and 109 held notes retain their review cells. No unclassified manual review rows. Existing-name prose, grouped values and ranges use the reviewed rule families. An incomplete or ambiguous mapping, including #20's truncated `0x2~` and #102's different BF scripts, is held, never completed by guessing. With no sheet's own rules give a different conversion (188 enum records); prefer the review artifacts.

Checked the 51 `FALSE-POSITIVE` coordinates in `sitesaudit.tsv` against the audit's extended 0/1 census on `302883bc01`: e3 28 and e4 22 selected under a naked wildcard, **0** with the generated scopes; the one e2 script case is held as above. Positive controls on the same audit's before images: 81 message and 39 sound sites selected on, 47 archive sites on 587. These are scope checks, not a claim of blanket approval of historical batches. Scratch: <worktree>, `analysis.py` (inputs on epyc).

## Tool-only gates

<worktree>, `batch.log`, epyc CI 00:06:46–00:19:12 EST. `configure.py --force-split` passed. `ninja lint`: 580 files, zero findings. Full `verify.py` vs `merged595.json`: **14,049 addresses, zero status or normalized-diff changes**, 10,247 MATCH / 3,800 NONMATCHING / two STUB, no compile errors; first-party 8,238 MATCH / seven NONMATCHING. `python3 -m pytest -q tests`: **1,644 passed, four skipped, 16 subtests passed**, including 15 new regressions. EOL check clean. No new link or checksum claim; the task's gates are verify, lint, pytest and the replays.

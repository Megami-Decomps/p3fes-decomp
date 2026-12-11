# Recovery inventory 65: provisional-1: the PROVISIONAL name class

Owner decision (12/10): for full readability the reviewed MEDIUM-confidence names are applied too, marked provisional. HIGH stays the normal class,
LOW is still not applied. This batch builds the marking (registry class, ledger verdict, source tag, gate checks, census column and ratchet rule,
the promotion path, the apply tool) before any apply batch uses it. No provisional name is applied here and no code byte changes: the gates are
status-identical to the base.

**Superseded in part (12/10): the class now also covers data objects and struct fields: `docs/notes/recovery-inventory-74.md`. The "not covered" decision and the
"no provisional form" limit below describe this batch's state only.**

(base, `96a7611c8b`, merged with `p3fes-complete` after before the final gates). Rules: `docs/naming.md`
"Provisional names"; code: `tools/provisional.py`.

## The format (what an apply batch writes)

A provisional name is a **function** name: an ordinary identifier (no `Maybe` / `Prov` marker: it would have to be edited out of every caller on
promotion and readers skip it) whose doubt lives in three places that `name_audit.py --gate` checks against each other.

```
config/name_sources.txt   hSndComCopyChunks 0010e630 provisional provisional: <why the name fits>; unsure: <what is unsure about the NAME>; missing: <the evidence that would settle it>
config/name_reviewed.txt  hSndComCopyChunks 0010e630 provisional medium <batch>
src/h_sndcom.c            // Provisional name: <the unsure text, exactly>        <- the line directly above
                          // FUN_0010E630                                           the `// FUN_` marker
                          void hSndComCopyChunks(...)
```

* Registry: class `provisional`, evidence `provisional: <why>; unsure: <what>; missing: <evidence>`. Each part is one statement of at least 8
  characters (not `forwards to X`, not "no function-level reason recorded"); `why` holds no `; unsure:`, `unsure` no `; missing:`.
* Ledger: verdict `provisional`, confidence `medium`, the reviewing batch, the registry's address. The last row of a name is its verdict now.
* Tag: exactly `// Provisional name: <text>` (capital P, one space each side of the colon), text equal to the registry's `unsure:` part (whitespace
  aside), on the line **directly above** the `// FUN_XXXXXXXX` marker. Not between the marker and the definition: AGENTS.md says the marker is
  immediately above the definition with no intervening comment. The file's own line ending is used.
* Apply with `tools/rename.py` (it writes all three, verifies the touched units status-identical and runs the gates):

  ```json
  {"addr": "0010e630", "new": "hSndComCopyChunks", "file": "src/h_sndcom.c", "source": "provisional", "batch": "names-apply5",
   "why": "<why>", "unsure": "<what is unsure>", "missing": "<evidence that would settle it>"}
  ```

  (`"reason": "provisional: <why>; unsure: <..>; missing: <..>"` may replace the three parts; `batch` is one word). `rename_data.py` refuses the class.
  `python tools/provisional.py line --name N --addr A --why .. --unsure .. --missing .. --batch L` prints the three lines of one name.
* A MEDIUM row of a review file supplies the parts: its note says which fact is missing (`unsure` = the doubtful word or role, `missing` = what would
  raise it).

## Decisions

| question | decision | why |
| --- | --- | --- |
| mark the identifier? | no | a marker is churn on promotion and noise in every caller; the registry + tag carry the doubt |
| registry class position | last in `name_audit.CLASSES` (weakest) | `name_dupes` ranks classes by this order; `--write` never seeds it, `--refresh-class` never moves a line into or out of it |
| tag position | directly above the `// FUN_` marker | the marker stays immediately above the definition (AGENTS.md rule); 68 files already have comments between marker and body, but the rule says none |
| tag text | exactly the registry's `unsure:` | machine-checkable, cannot drift; the apply tool generates both from one field |
| data / field names | not covered | a data object has no single definition to carry a tag; a MEDIUM data/field name stays a placeholder / `unk_` until HIGH (a decision for the owner if he wants them applied too) |
| enumerators / `#define` constants | same words, no registry (enums-6 convention) | enums-6 marks MEDIUM enumerators with a trailing comment starting `Provisional name: <what is unsure>`; those are *declaration tags*: not function tags, not checked, counted by the census (`provisional_decl_tags`: 87 on the merged tree). A function tag is a line of its own directly above a marker, so the two never collide |
| banned words in the tag | no restriction | measured on epyc: a tag whose text holds `goto volatile param_1 iVar1 asm` does not trip `plausibility_audit.py --gate` (all flags) or `decomp_lint` |
| ratchet | `fn_placeholder` only falls; `fn_provisional` may rise only by converting placeholders, falls on promotion | owner's rule, implemented as a cap: `fn_provisional <= baseline + (placeholders that left fn_placeholder)` per total, area and unit (unit: warning, as everywhere) |
| tag is documentation? | no | `readability._documented` skips it, else every provisional function would count as commented |

## What the tools do

* `tools/provisional.py` (new): the format (`parse_evidence`, `format_evidence`, `format_tag`), tag scan (`scan_tags`, `scan_decl_tags`,
  `collect_tags`, `collect_decl_tags`), `set_tag` (insert / replace / remove, line-ending preserving), `check` (the gate), `promote`, CLI
  `list | check | promote | line`.
* `tools/name_audit.py`: class `provisional`; `--gate` runs the provisional checks (both directions: registry line without tag / ledger row / well-formed
  evidence / function; tag without a provisional line; tag below its marker; a `provisional` ledger row for a name the registry calls something else);
  `--list provisional`; a "N provisional name(s) now classify stronger than inferred" hint when a P4 twin / retail string / map entry appears; the
  committed `config/name_sources.txt` header lists the class.
* `tools/name_truth.py`: provisional names are checked like inferred ones (`unit`, `outlier`, `role`, p4 checks are class-agnostic; the `reason`
  check reads the `why` part and flags a line that is not `provisional: ..; unsure: ..; missing: ..`); the report counts them.
* `tools/readability.py`: new ratcheted category `fn_provisional` (subset of `fn_named`, never `fn_placeholder`; weight 2.2 min each), `CONVERTS`
  rule in `compare` / `lowered` (so `--update` carries converted names into the baseline and a promotion lowers it), the tag is not documentation,
  `provisional_decl_tags` informational, `prov` columns and a row in `docs/readability.md`.
* `tools/rename.py`: provisional plan entries (validated; tag inserted, registry line and ledger row written); renaming a provisional name away
  (`old`) to a normal class removes its tag.

## Promotion (documented in `docs/naming.md`)

New evidence (what `missing:` asked for) -> a reviewer re-judges -> `python tools/provisional.py promote NAME --to inferred --evidence "inferred:
<reason citing the new evidence>" --batch <review batch>` (registry class + evidence replaced, tag removed, ledger `right high <batch>` appended; `--to
p4-twin|debug-string|file-literal|upstream-map|sdk` when the evidence is of that class) -> `name_audit.py --gate`, `readability.py --update`
(`fn_provisional` falls). A better name instead: a rename.py entry with `"old": "<provisional name>"`. A wrong name is never put back to `FUN_`.
For an enumerator the batch deletes the `Provisional name:` sentence from the comment.

## Measured on a scratch checkout (epyc `pv1`, reverted, nothing committed)

`func_0010e630` (src/h_sndcom.c, MATCH) renamed with a provisional plan entry through `tools/rename.py` with the unit check on:

* `rows unchanged in 2 units`; `name_audit`, `name_dupes`, `defuse_check` rc 0; the tag was inserted above the marker keeping the file's CRLF;
  `verify.py src/h_sndcom.c` 18/18 MATCH; `decomp_lint` 0 findings; `plausibility_audit --gate` (all flags) rc 0; `eol_check` 0 wrong.
* readability: `fn_placeholder` 1,919 -> 1,918, `fn_provisional` 0 -> 1, gate passes; `--update` wrote the baseline (total, `(top)` area and
  `src/h_sndcom.c` unit rows carry `fn_provisional: 1`) and the gate passes against it.
* `python tools/provisional.py promote hSndComCopyChunks --to inferred ...`: registry class `inferred`, tag removed, ledger `right high`;
  `name_audit --gate` passes; `--update` brought `fn_provisional` back to 0.

## Tests

`tests/test_provisional.py` (new, 40): evidence round trip and refusals, weak parts, the three lines, tag scan (function tag directly above a marker;
misplaced below; declaration tags of the enums batches are not function tags), `set_tag` (insert / replace / idempotent / remove, CRLF, marker count),
the ledger (last row wins, append keeps endings), `check` (every failure kind and the consistent case), promotion on a scratch repo (all three
files, dry run, refusals), enum-tag compatibility on real enums-6 lines, a tree test. `test_name_audit.py` (class order, never computed, refresh and
render leave it alone, header lists every class), `test_name_truth.py` (reason on provisional lines, unit check, exemptions, report), `test_readability.py`
(cap arithmetic: converted placeholders allowed, one more refused, per area, promotion, `--update` carrying and lowering, either side of a baseline
conflict, no-op update; tag is not documentation; census counts with libclang; every table of the generated doc has uniform columns),
`test_rename.py` (plan validation, data refusal, tag set / removal with CRLF, registry + ledger).

## Gates and commits

Final gates on epyc (`~/p3decomp/pv1`, p3decomp-ci container; epyc logs are UTC, the batch's clock is EST = UTC-5), tree = a work branch merged with
`p3fes-complete` `a9cb08d80f`, 12:47-13:12 EST:

| gate | result |
| --- | --- |
| `verify.py` full | 14,049 rows, MATCH 8,238 / NONMATCHING 7 of 8,245 first-party; **0 status differences vs `merged570.json`** (no code byte changes) |
| `reloc_audit --gate` | rc 0, 0 functions with a wrong call target |
| `name_audit --gate` | rc 0: every name has a line; `provisional gate: 0 provisional name(s), registry line, ledger row and tag agree`; name_dupes ok; name truth: no finding beyond the baseline (15 on the debt list) |
| `name_dupes`, `name_truth`, `return_audit`, `defuse_check` | rc 0 (return_audit: 0 new) |
| `ninja protos lint literals data reloc defuse`, `proto_conflicts --gate --lint` | rc 0 (decomp_lint 568 files, 0 findings) |
| `eol_check a9cb08d80f` | 19 changed files, 0 wrong line endings |
| `plausibility_audit --gate` (all flags) | rc 0 |
| `ninja readability` | rc 0: no count above the baseline (`fn_placeholder` 1,919, `fn_provisional` 0; the unit-level warnings are the ones the unchanged tree has) |
| `pytest tests` | 1,336 passed, 4 skipped |
| `configure.py --force-split` + `ninja` | rc 0, `SLUS_216.21 sha1 3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb OK`, loadable image sha1 OK |
| `link_report` | 258 candidates, 0 not linked; 9,396 from C / 3,797 from retail's bytes (unchanged) |
| `progress.py --check-dir progress --readme README.md` | consistent: game code 99.79% (8,238 of 8,245), whole executable 74.80% |
| `gen_game_ids.py --check` | rc 1 on the epyc container only: it needs the game ISO (`D:\Shin Megami ... .iso`), which the host does not have; the enums-6 batch's gate script has the same step; no `include/GameIds` file is touched here |

Compatibility with (enums-6): measured on the merged tree, `collect_decl_tags` finds 87 enumerator / constant tags (e.g.
`src/h_permixefc.c:21`), 0 function tags; `name_audit --gate` and `readability --gate` pass with them present.

Commits (a work branch, pushed to `history` and epyc's bare repo, not merged, not published): `c00c57f913` the class (registry, ledger, tag, gate checks,
census column, ratchet rule, rename.py, tests), `338de13fb5` tag directly above the marker, `9535f95ac4` docs (naming.md, AGENTS.md, CONTRIBUTING),
`bbc4848da4` readability.md, `c17e05b3e7` enumerator / constant tags are declaration tags, `f155a6f8ba` merge of, `396e2b31f4` readability.md
regenerated on the merge + this note; the tip is the commit that carries the final form of this file.

## Known limits

* The ratchet is count-based: a batch that converts placeholders to HIGH names and, in the same merge, downgrades the same number of `inferred` names
  to provisional passes the gate; the review of a downgrade is manual.
* Data objects and struct fields have no provisional form (see the decision table).
* The baseline gets a `fn_provisional` line next to `fn_placeholder`: a batch branched before this batch that lowers `fn_placeholder` may conflict on
  the adjacent lines; resolve as CONTRIBUTING says (take either side, `readability.py --update` on the merged tree: `fn_provisional` comes out right).

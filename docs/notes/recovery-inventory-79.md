# Recovery inventory 79: r5-tools1: magic-number tooling (R5 inventory section 4: T1, T2 and the T5 groundwork)

on `p3fes-complete` (`1184e4ec1b`). Tools, tests, docs and two config files; **no `src/` or `include/` change**
(so every function's status is that of: the verify run is in "Verification"). The tools decide nothing: the HIGH bar, MEDIUM as
`Provisional name:` and the reviewers are those of rounds 2 to 4. The phase 2 batches (E1 to E4 of <worktree> section 4) are
meant to use them; the three pieces fit as one loop:

```
python tools/magic_dossier.py --list --tier A --group battle          pick keys            (T1)
python tools/magic_dossier.py F:BtlAction.activeFlags --rule \
        --skeleton r5-btl-enums.tsv --callers                          dossier + rows + draft records
  ... proposer fills the `todo` rows (constant, confidence, evidence); a reviewer judges them as in round 2 ...
python tools/enum_sites.py --rule-file draft.txt --list RULE          try a rule before committing it     (T2)
  ... apply batch: add the constants to the header, the records to config/enum_rules.txt ...
python tools/enum_sites.py --check --rows reviewed.tsv --raw raw.json  every row has a constant, a rule, and no literal left
python tools/enum_sites.py --apply RULE ...                            rewrite by value (object code cannot change)
python tools/readability.py --accepted                                 what the owner accepted as numeric   (T5)
```

## T1: `tools/magic_dossier.py` (tests/test_magic_dossier.py, 29 tests)

Input: the census records `python tools/readability.py --raw FILE` writes (`magic`, `named`, `fn_def`, `field`), `--raw FILE` or the cache
`build/readability_raw.json` (made on first use, `--refresh`). Per key (`F:Struct.field`, `A:callee:position`, `L:function:local`, `G:name`,
`C:callee`; 3+ sites):

| section | content |
| --- | --- |
| class, tier | the 24 name-based classes and tiers A / B / C of R5-INVENTORY 2.1 (`--classes` prints the table; a B class is A in gameplay units: Battle, Main/Battle/Data, g_data, datCalc, datCalendar, Event/mt_evt, Script, Kosaka, Scene, Yajima misc/lmap, comu). Heuristic: it orders and sizes the work |
| values | histogram (value, sites, contexts, top files) |
| peers | the identifier written at each of the key's `named` sites (resolved to its value through an index of every enumerator and `#define` of include/ and src/), the enums / macro groups that name most of the key's values (ranked by the share of values named plus the words shared with the key; flag words only against power-of-two groups, ids and states only against dense ones; the first-word family `FLG_` too) |
| field / callee | the member's declaration with its trailing comment and the comment lines above it; the prototype's parameter names and the definition site |
| sites | `--sites N` per value, +-3 lines, enclosing function (from the census function extents); `--callers` adds who calls the functions the sites sit in |
| skeleton | rows `enum, key, constant, value, confidence, evidence, provisional_tag` (the `r2-*-enums.tsv` format): `existing` where the value already has a name at another site, `todo` for the proposer; a flag word gets one row per bit (a `& 0xfff7` / `&= 0xfffeffff` clear mask counts its cleared bit) |
| `--rule` | draft `family` + `rule` records for `config/enum_rules.txt`: kind from the contexts (call / cmp + assign / flagbits / bound / getcmp), the selector from the key, `recv` from the receiver chains actually written at the sites, `files` / `func` guards, evidence `TODO` (the check refuses a TODO) |

`--list` filters by `--tier --class --group --unit --family --min-sites --top`, marks keys that have named peers and keys the owner accepted;
`--list --accept-lines REASON --reviewer WHO` prints ready lines for `config/magic_accepted.txt`.

Reproduction of the inventory's key table (, <worktree>): 1,437 keys / 19,949 sites; tier A 515 keys / 7,320 sites
(inventory 516 / 7,325), B 556 / 5,107, C 366 / 7,522 (365 / 7,517). The five-site difference is three keys of `FUN_0017e480` whose parameter
names come from a different one of its declarations (tie between two declarations with equally many names); class counts: flag-mask 359,
state-enum 285, sprite-index 68, game-id 47, message-id 38, sound-id 22, save-chunk-id 7, packet-kind 14 (the table of 2.1).

## T2: the declarative rule file (`config/enum_rules.txt`, `tools/enum_sites.py`, 15 new tests)

* **Format** (described in the header of `config/enum_rules.txt` and above `RULE_FILE` in the tool): `family NAME` + `rule NAME` header lines
  and indented `attribute: value` lines; a value is the rest of the line verbatim (regexes need no quoting). Families: `enum: PATH TAG` /
  `defines: PATH PREFIX` / `values: A=1, B=2`, `include:`, `zero_ok`, `compose`, `skip`, `bounds`, `declaration_only`. Rules: every attribute a
  Python `rule` takes (`kind family evidence names calls param ands andcalls getters marks not_funcs member table arglit recv not_recv files
  func guard switch_guard min_value signed usuffix callchain switchexpr argpat bounds`).
* **Loaded after the 488 Python rules**, same engine (`scan`, `find_*`, `replacement`): `--rules`, `--list`, `--apply`, `--report`, the inventory
  all include them. `--rule-file FILE` loads a draft without committing it. The Python rules are untouched.
* **Both forms kept; the existing 488 rules were not migrated.** Migration would be cheap and provable, but it would drop the shared constants
  and the explanatory comments of the Python source (`CAL_FILE`, `FCL_FILES`, the "applied manually" notes) and gain nothing for the batches, which add
  rules rather than move old ones. What is proven instead: `--export-rules FILE` writes all 488 rules in the file format, and
  `test_every_python_rule_round_trips_through_the_file_format` parses that text back to identical rule dicts (same rules, same order, same
  values) and checks the text is a fixed point. A mechanical migration is `--export-rules`, delete the Python calls, keep the order.
* **Output identity.** `python tools/enum_sites.py --unnamed --json` before and after the change (empty rule file): byte-identical, 85,676 bytes of
  UNNAMED lines (1,484 sites in 97 rules) and the 17 applicable sites (<worktree>*` / `es_new_*`).
* **Validation on every run** (`rule_file_problems`, and `--check`): syntax with line numbers, unknown attribute / kind, a kind without its selector
  (`call` needs `calls` or `param`, `cmp` needs `names`, ...), bad regexes, duplicate names, a family the rule does not have, a name that is already
  a Python rule, evidence under 20 characters or a `TODO`, an unreadable enum or missing include header; an unguarded cmp / assign / flagbits rule
  is a warning. A broken file stops `--apply` / `--list` (exit 2) rather than silently dropping rules.
* **`--check [--rows TSV ...] [--raw census.json] [--limit N] [--json FILE]`** over reviewed rows (`enum, key, constant, value, confidence ...`,
  header-mapped for the older batch files, blank enum cell = the one above, `1 << n` and `0x4 (bit 2)` values; only high / medium rows, a
  `reject` / `wrong` verdict skips): `no-constant` (not in any family's header), `value-differs`, `no-rule` (the family has none),
  `no-rule-for-key` (a row whose key is a census key `F:S.f` / `A:callee:N` / `L:fn:local` / `G:g` / `C:fn` needs a rule that selects THAT member or
  argument, not just one of the same family; a rule whose selector is an expression or table is assumed to cover it), `literal-left` (a rule would
  still rewrite a site of that value: `--apply`), `census-left` (the row's own census key still has a site of that value that no rule selects). Exit 1
  until every row is `ok`.
* **Tried on real data**: `--check --rows <worktree> (the round 2 proposals; enums-7 applied most of them): 147 rows, 68 ok,
  17 skipped (low), 62 `no-constant`: the `BtlScrCmdId` script command rows (the enum is declaration-only, as the enums-7 notes say: no C site
  writes a command id; a `declaration_only: yes` family now says so), and rows whose reviewed constant was renamed after the proposal
  (`BTLSOUND_EVENT_ESCAPE_2`, `BTLFORMATION_PLACE_*`). The batches should pass the *reviewed* final rows.

## T5 groundwork: `config/magic_accepted.txt` (tests/test_readability.py, 9 new tests)

`KEY | reason | reviewer` per line (` | ` or tabs; `*` globs: `A:bpTexGetFrame:*`; a trailing `[]` for an element; reason >= 8 characters; reviewer
required; duplicates and malformed lines are problems and `--gate` fails on them). A listed key (of 3+ sites) leaves the ratcheted `magic_site` /
`magic_key`; its sites count in the **informational** `magic_accepted_site` / `magic_accepted_key` (new categories, not in the baseline, weight 0)
and in `--list magic_accepted_site`. `readability.py --accepted` prints each line with its live key / site count and marks STALE lines (no key of
3+ sites matches). `tree["magic_accepted_stale"]` carries the same list in `--json`. **The file ships empty**: totals, rows and the baseline are
unchanged (checked on the census: every total and every per-unit row identical; only the two new informational totals, 0 / 0). If the
owner accepts keys, `--update` lowers the baseline; if a line is deleted later its sites count as debt again and the ratchet refuses until they
are named. docs/readability.md gained the two Totals rows and a "Accepting a key as numeric" bullet (hand-inserted with the exact `render`
lines: a full `--write-docs` needs the retail ELF for its "Unit boundaries" section).

Candidates for the owner's decision (R5 section 2.1, tier C = leave): 366 keys / 7,522 sites, led by `A:h_permixefcStartTransition:10` (650, frame
counts), `A:bpTexGetFrame:1` (602), `A:fclDrawPackSprite:4` (562), `A:campD8DrawSprite:2` (534; sprite indices), `A:RpSkyRenderStateSet:0` (296),
`A:H_Maestro_GetCampFontSpritePack:0` (131), `A:evtMenuPushPage:2` / `:1` (121 / 120, menu layout), `A:campD8MakeSprite:2`, `A:Y_StParts_DrawSprite:1`.
`magic_dossier.py --list --tier C --accept-lines "layout, colour, timing or sprite index: no name adds meaning" --reviewer owner` prints the lines.
The classes are heuristics (75-80% right on the inventory's hand sample): the owner or a reviewer should read the list before pasting it.

## Known limits

* The class / tier rules are the inventory's name-based ones; the candidate enums for a flag word are noisy (small power-of-two values overlap
  every flag group): the proposer judges them, the dossier only lists what exists.
* `recv` suggestions are the receiver identifiers written at the key's sites (`unit->`, `action->`): the scanner is textual and cannot type them, so
  a rule is as narrow as its `recv` / `files` / `func` guards. Narrow them as far as the evidence goes.
* The census sees literals in comparisons, switches, masks and call arguments, not stores (`x->state = 3`): the drafts add an `assign` rule beside
  the `cmp` rule for member keys, and `--check --raw` only knows the census' own sites.
* Prototype parameter names come from a textual scan of include/ and src/ (the declaration with most named parameters).

## Tried on the first real key

`F:BtlUnit.charId` (348 sites, 22 values, 9 of them already `PC_*` peers): one declarative record, no Python edit (`--rule-file draft.txt`, scratch
<worktree>, not committed):

```
rule demo-charid-pc-cmp
  kind: cmp
  family: pc
  names: charId
  recv: (?:actor|iter|personaUnit|target|unit)->$
  files: ^src/Battle/(btlSupport|btlVoice|btlBoss|btlBossElizabeth|btlAction|btlEfficacy)\.c$
  evidence: BtlUnit.charId of a party unit is a PcId 1..10 ...
```

`python tools/enum_sites.py --rule-file draft.txt --list demo-charid-pc-cmp`: **234 sites** would become `PC_*` and 42 stay numbers (boss / enemy ids that
`PcId` does not name), in 1.9 s (a run of one rule scans only that rule). This is the "party-id switch ~300 sites" of R5-INVENTORY 2.1 as one rule;
the E1 batch still has to read the guards (which receivers and files) and write the evidence.

## Verification (12/11, `date` clock; epyc `~/p3decomp/r5t1`, container `p3decomp-ci`; )

No `src/` / `include/` change (`git diff --stat 1184e4ec1b HEAD -- src include` is empty; the diff is `tools/{enum_sites,magic_dossier,readability}.py`,
`tests/test_{enum_sites,magic_dossier,readability}.py`, `config/{enum_rules,magic_accepted}.txt`, `docs/{naming,readability}.md`, this file).

| gate | result |
| --- | --- |
| `tools/verify.py`, tip vs the base `1184e4ec1b` (two full runs, same checkout) | **status-identical**: 14,049 functions, every `(file, addr)` has the same status, normalized diff and object size; 10,247 MATCH, 3,800 NONMATCHING, 2 STUB, 0 compile errors; first-party 8,238 MATCH / 7 NONMATCHING of 8,245 |
| `pytest tests` (container, final tip `ef942907`) | 1,477 passed, 21 skipped (the container has no libclang: the walker tests skip), 12 subtests; 53 new tests (enum_sites +15, readability +9, magic_dossier +29). On the Windows PC (libclang 18.1.1): the three touched files, 144 passed, 0 skipped |
| `ninja lint` (final tip) | 573 files, 0 findings |
| `readability.py --gate` (libclang 18.1.1 on the Windows PC; the container lacks it) | no count above the baseline; the totals of the census are identical to `config/readability_baseline.json` (and to <worktree>: every total, every per-unit row, every site list; the new informational totals are 0); unit-level warnings are the 20-odd pre-existing ones of the tree |
| `enum_sites.py --unnamed --json` before / after (empty rule file) | byte-identical (85,676 bytes; 17 applicable sites), re-run at the final tip |
| `enum_sites.py --check` | rule file clean: 0 families, 0 rules, 488 Python rules, 0 problems |

No gate that reads names / headers / the build (name_audit, reloc, ninja checksum) was needed: nothing they read changed; the baseline file
`config/readability_baseline.json` is untouched.

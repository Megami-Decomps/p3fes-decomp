# Reading progress

The [README](../README.md) badges and the snapshots in `progress/` answer three different
questions: how many of the bytes match, how many functions match, and how many functions the
linked image takes from C. All are generated; the committed JSON is the source of the badge
text, and the numbers below are copied from it, not maintained by hand.

## Bytes

The headline is byte-weighted. Each function weighs its retail window
(`tools/slus21621_functions.json`); it counts as matching when its `verify.py` row says
`MATCH`. The badge `game code (bytes)` is that share over the first-party C and
`executable (bytes)` is the share over every function, vendor code included; the vendor
code is the RenderWare block, the CRI ADX middleware, the SDK and the compiler runtime
archives (`VENDOR_PREFIXES` in `tools/progress.py`, the files under `src/rw`, `src/cri`,
`src/sce`, `src/lib/` and the runtime objects). The three groups are in `bytes` of
`progress/metrics.json`. These are function bytes: data, strings and padding between functions
are not counted, and the total is 4,750 KiB of the 9,096,860-byte ELF.

The "first-party" counts `tools/verify.py` prints (and the `first-party functions scanned` line the gates quote) use the same
split: the files under `src/rw`, `src/cri`, `src/sce` and `src/lib/`, the C runtime (`crt0.c`, `libc_core.c`, `libcdvd.c`) and the libgcc 64-bit
division routines `src/_divdi3.c` and `src/_moddi3.c` are vendor/runtime code, not the game's own. The last two are ee-gcc's `libgcc2.c`
(`__divdi3`, `__moddi3` and the `__udivmoddi4` copies they carry: `sd` register saves, DImode values handled as word pairs), so reproducing them
means writing the compiler runtime's own source; they stay `INCLUDE_ASM`/`NONMATCHING` and no longer count against the game code.

## Matching

`tools/verify.py` compiles each marked function with its unit's compiler and flags, compares
the bytes with retail and reports one of `MATCH`, `NONMATCHING`, `STALE_NONMATCHING`,
`SIZE_MISMATCH`, `STUB`, `WRONG_SYMBOL` or, for a unit whose compiler is not configured on the machine
that made the report, `SKIPPED`. Relocation fields are masked in the comparison, so
the reloc gate covers what the byte comparison cannot (see [Building](building.md)). Only
`MATCH` counts as matching; a `NONMATCHING` body is a useful draft, not a match.

The badge `matching` is the share of the essential scope that reports `MATCH`. The scope is
the explicit essential-function policy in `config/function_scope.json`: it keeps
Persona-specific game and engine functions and excludes replaceable vendor, runtime and
generic machinery. Whole-executable verifier totals are reported separately under
`whole_executable` in `progress/metrics.json`.

## Linked from C

A unit links as one C object only when its compiled functions sit on the retail addresses, its
symbols resolve and the data it uses lands at retail's addresses. A function in such a unit
that is `NONMATCHING` or `STUB`, or that the link checks demoted, keeps retail's own bytes
inside the object. The badge `linked` counts the functions whose bytes in the linked image come
from the repository's C: a marked `MATCH` function of a unit that links as C, not demoted.

A matched function is therefore linked unless its unit does not link or the link checks demoted
it; the gap between the two badges is the work list. `python tools/link_report.py --explain
UNIT` and `build/elig/<unit>.c.json` say why a unit or a function is not linked
([Linking](linking.md)).

## Snapshot

From the committed [`progress/metrics.json`](../progress/metrics.json):

| Group | Function bytes matched | Functions matched |
|---|---:|---:|
| Game code | 98.29% (3,392 of 3,450 KiB) | 8,182 of 8,245 |
| Vendor code | 8.45% (110 of 1,300 KiB) | 2,009 of 5,804 |
| Whole executable | 73.71% (3,501 of 4,750 KiB) | 10,191 of 14,049 |

| Scope | Known functions | Matching (`verify.py`) | Linked from C |
|---|---:|---:|---:|
| Essential (`config/function_scope.json`) | 8,291 | 8,186 (98.734%) | 8,185 (98.722%) |
| Whole executable | 14,050 (14,049 with a verifier row) | 10,191 (72.534%) | 9,340 (66.477%) |

Essential statuses: 8,186 `MATCH` and 105 `NONMATCHING`. Whole-executable statuses: 10,191
`MATCH`, 3,856 `NONMATCHING` and 2 `STUB`. Matched body bytes (the compiled object sizes, not
the retail windows) are 3,425,336 in the essential scope and 3,533,940 executable-wide.

## Regenerating the snapshots

```sh
ninja                                               # builds and checks the image; rewrites build/linked_report.json
python tools/verify.py --json build/verify_report.json
python tools/progress.py --report build/verify_report.json --linked-report build/linked_report.json \
    --write-dir progress --write-readme README.md
```

`--write-dir` writes the snapshots and badges; `--write-readme` rewrites every figure that README.md
and this page quote from the same metrics, so nothing is typed by hand (the sentences and table rows
it rewrites are `README_SPOTS` and `PROGRESS_DOC_SPOTS` in `tools/progress.py`; a spot that has
gone from the page is an error, not a silent skip). Run both from a green gate: the verifier report
and the linked report must come from the same tree, and `tools/progress.py` refuses a linked report
written before the build plan (`build/plan.json`) last changed, which is what a report left over
from an older build looks like (`ninja` and `ninja report` rewrite it; the image hash cannot tell,
because the image is retail's whatever the sources are).

Pass the report paths explicitly: `tools/progress.py` runs the verifier itself when `--report`
is omitted, but then records the absolute temporary path in `metrics.json`. Keep the recorded
paths repository-relative. `python tools/progress.py --validate-dir progress --readme README.md`
checks the committed snapshots and every figure README.md and this page quote; CI runs it on a
clean checkout. Treat the numbers as a snapshot and rerun the commands rather than trusting a
table or a badge's cached text.

## Checking the snapshots against a build

`progress/` is written from a build on one machine, so a second machine with the retail
executable and the compiler can check it. `tools/progress.py --check-dir` measures the two reports
exactly as `--write-dir` does and compares what it measured with the committed snapshot instead of
writing it:

```sh
python tools/progress.py --report build/verify_report.json --linked-report build/linked_report.json \
    --check-dir progress --readme README.md
```

It compares every file of the directory (the matched and linked address lists, the byte totals, the
status counts, both image hashes, the four badge files) and, with `--readme`, the figures this page
and README.md quote; only the two report paths recorded in `metrics.json` are not compared. A
difference names the addresses: `matching.addresses: 1 only in the committed snapshot (00123456)`
is a function the snapshot claims and the build does not reproduce. Exit status 2 on any
difference. `.github/workflows/byte-match.yml` runs it after a from-scratch build on every push to
`main` once it is enabled ([ci-byte-match.md](ci-byte-match.md)).

## The progress site

`.github/workflows/progress-pages.yml` publishes <https://megami-decomps.github.io/p3fes-decomp/>
on every push to `main` (and on demand). CI has no compiler and no retail image, so the page is
built from the committed `progress/` snapshots, never from a build: refresh `progress/` with the
commands above, commit it, and the page follows.

```sh
python tools/progress_site.py --out build/site     # then open build/site/index.html
```

`tools/progress_site.py` validates the snapshots first, then writes `index.html` (the headline
figures, the history chart, the vendor categories and a table by directory and file),
`badges/{game_code,executable,matching,linked}.json` (the shields.io endpoints the README
badges read, copied from `progress/`), `metrics.json` and `history.json`. The per-file rows
read each function's file from its `// FUN_` marker and its weight from
`tools/slus21621_functions.json`; whether it matches or links comes from the address lists in
`metrics.json`. The totals equal the snapshot's, and the page says so when the sources have moved
on since `progress/` was last regenerated. `--history FILE` takes the `history.json` of the
previous deployment: the workflow fetches it from the live site, adds the current commit (replacing
an entry for the same commit) and starts a new history when the site answers 404.

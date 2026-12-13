# Building

Run the commands in the [quick start](../README.md#quickstart) from the
repository root: `python configure.py`, then `ninja`. The last step of `ninja`
checks the rebuilt executable against the retail SHA-1.

## Setup

You need, besides the tools the README lists:

- `tools/verify_config.local.json` (ignored) naming `mwcc` (`mwccps2.exe`) and
  `retail_elf` (your `SLUS_216.21`), or the `P3_MWCC` / `P3_RETAIL_ELF`
  environment variables. The paths are JSON strings: write them with forward slashes
  (`C:/tools/mwcps2-3.0.1b210-060308/mwccps2.exe`) or double the backslashes. `mwldps2.exe` is looked up beside
  `mwccps2.exe`.
- The CodeWarrior package is third-party and is not distributed with or linked from this repository. Use
  it from its own folder, which holds the FLEXlm DLLs `LMGR326B.DLL` and `LMGR8C.DLL` the Windows
  executables load; keep them together (`.gitignore` lists the same two DLLs at the repository root, the one
  other place a copy has been kept).
- `retail_elf` is the game's executable itself (9,096,860 bytes, SHA-1 `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb`),
  the `SLUS_216.21` file in the root of the disc, not a disc image. Anywhere on disk works; the repository never
  copies or commits it (`image.bin` is extracted from it into the working tree and is gitignored).
- `mipsel-linux-gnu-as` and `mipsel-linux-gnu-objcopy`. If they are not on
  `PATH`, the Debian WSL distribution is used (the distribution must be named `Debian`, or set
  `P3_WSL_DISTRO`, and must have the tools: `sudo apt install binutils-mipsel-linux-gnu` inside it);
  `P3_AS`, `P3_OBJCOPY` and
  `P3_WSL_DISTRO` override that, as do `p3_as` / `p3_objcopy` keys in
  `tools/verify_config.local.json`. Through WSL a first `ninja -j2` took about 13 minutes. A native Windows build avoids WSL's per-call start-up
  (a full from-scratch build takes about 5 minutes): build GNU binutils 2.44 under MSYS2
  MINGW64 with `configure --target=mipsel-linux-gnu --disable-nls --disable-werror
  --disable-gdb --disable-sim --disable-gprofng MAKEINFO=true` and
  `make all-gas all-binutils install-gas install-binutils`, then point those keys at the
  installed `mipsel-linux-gnu-as.exe` / `-objcopy.exe` (copy `libwinpthread-1.dll` beside them).
  It produces byte-identical objects (both checksums verified).
- `ninja` and the Python packages in `requirements.txt`.

`python configure.py` then:

1. extracts `image.bin` (the loadable segment) from the retail ELF if it is
   missing, and checks its SHA-1;
2. runs `python -m splat split config/slus21621.yaml` when `asm/code1.s` and
   `asm/code2.s` are missing or when `config/slus21621.yaml`,
   `config/symbol_addrs.txt`, `image.bin` or the splat release changed since the
   last split (`asm/.splat_stamp` records that; it takes a couple of minutes);
3. scans `src/**/*.c` and writes `build.ninja`. A `.c` that another source includes with `#include "../src/.../x.c"` is a *part* of that unit
   (one translation unit built from several files, docs/tu_split.md): it gets no edge of its own, and the unit's object depends on it.

Options: `--no-split` skips splat, `--force-split` runs it regardless and
`--split-only` stops after it. Re-run `configure.py` after adding
or removing a `.c` file, or after changing a marker's `NONMATCHING` tag: those
decide which files are candidates for linking as C. `ninja` also re-runs it by
itself when `configure.py`, the tools it imports, the splat inputs or a `.c`
file changed, so editing `config/symbol_addrs.txt` makes the next `ninja` re-split
(with splat's progress on the terminal) before it builds.

### Hosts

Windows (Git Bash or MSYS2) is the development host. Linux, or WSL2 with a Linux
`python3`, is the CI host. The generated file is identical on both apart from
the interpreter name and the toolchain path, because every path in it is
repository-relative with forward slashes and every command runs from the
repository root.

On Linux the CodeWarrior tools run under [wibo](https://github.com/decompals/wibo).
`mwcc` must be directly executable, so save one-line wrappers next to each other,
for example `mwps2/mwccps2.exe` containing
`#!/bin/sh` / `exec wibo "$(dirname "$0")/real/mwccps2.exe" "$@"`, the same for
`mwldps2.exe`, and point `mwcc` at the wrapper. The recipe builds the whole image on Linux: the
steps of `.github/workflows/byte-match.yml` (wibo, the b210 package that decomp.me ships, apt's
`binutils-mipsel-linux-gnu`) were run on Debian 13 from a clean export and produced both
checksums, the verifier report and the progress snapshot of the Windows host. See
[ci-byte-match.md](ci-byte-match.md) for the pinned downloads and what was measured.

Paths with spaces work: the repository path never appears in `build.ninja`, `$in`
and `$out` are shell-quoted by ninja, and the tools receive argument lists rather
than command strings. The Windows build of this repository is tested from a
directory like `C:/some dir/Persona 3 Decomp`.

## Targets

| Target | What it runs |
| --- | --- |
| `ninja` | everything below `build/SLUS_216.21`, ending with the checksum check |
| `ninja build/SLUS_216.21` | up to the splice, without the checksum check |
| `ninja objs` | compile every `src/**/*.c`, including files that are not link candidates |
| `ninja verify` | `python tools/verify.py`, the per-function match report |
| `ninja objdiff` | `python tools/gen_objdiff.py` (objdiff inputs and `objdiff.json`) |
| `ninja progress` | `python tools/progress.py` |
| `ninja report` | writes `build/linked_report.json`, then `python tools/progress.py --linked-report ...` |
| `ninja plausibility` | `python tools/plausibility_audit.py --gate --callcast --unions --unions2 --puns --launder --argcast --pragmas --rwslots` |
| `ninja names` | `python tools/name_audit.py --gate` — every first-party name has provenance in `config/name_sources.txt`, and no address is registered under two names (`tools/name_dupes.py --gate`, `config/name_dupes_allowlist.txt`) ([naming](naming.md)) |
| `ninja reloc` | `python tools/reloc_audit.py --report build/verify.json --gate` |
| `ninja literals` | `python tools/literal_audit.py --report build/verify.json --gate` |
| `ninja data` | `python tools/data_audit.py --gate` (after the objects of the image are built) |
| `ninja protos` | `python tools/proto_conflicts.py --gate --lint` (that is `protos_lint.py --gate` and the conflict gate): no call without a prototype, and every declaration of a function agrees (baseline `config/proto_conflicts_baseline.txt`, may only shrink) |
| `ninja returns` | `python tools/return_audit.py --gate`: no non-void definition has a path to its closing brace and no `void` definition has a result that a retail caller reads, and no `u8`/`s8`/`u16`/`s16`/`bool` definition is a retail function-pointer-table entry or callback (reviewed exceptions `config/return_audit_allowlist.txt`, third-party baseline `config/return_audit_vendor.txt`; both may only shrink) ([CONTRIBUTING](CONTRIBUTING.md#merge-gates)) |
| `ninja lint` | `python tools/decomp_lint.py --severity error`; the source-honesty gate, any error-tier finding fails it |
| `ninja readability` | `python tools/readability.py --gate`: no readability count (placeholder names, untouched or unnamed fields, untyped pointers, magic numbers, raw offsets, uncommented long functions, weak name provenance) above `config/readability_baseline.json`, in total or in one module directory; needs `libclang==18.1.1` (`requirements.txt`) ([readability](readability.md)) |
| `ninja stalenames` | `python tools/stale_names.py --check`: no identifier that was renamed away (`config/rename_history.tsv`, plus every rename since its `mined-through` revision, found from git) is written in `docs/**/*.md` (not `docs/notes/`), the data-table templates, tool docstrings or the comments of `src/` and `include/`, unless the line says it is history (formerly, renamed, the old name ...) or `config/stale_names_allow.txt` lists it |
| `ninja test` | `python -m unittest discover -s tests` |

The `--gate` flags are the acceptance checks, and each covers something the byte
comparison cannot see:

- `tools/plausibility_audit.py --gate --unions --puns --launder --argcast`: no MATCH-claimed function may read like
  decompiler output (raw offsets, flat cursors, Ghidra names, steering casts,
  goto, volatile, asm barriers, comma operators), and every unmarked helper defined before a file's
  first marker is audited too, keyed `inline:<file>:<name>`. Pre-existing offenders
  live in `config/plausibility_grandfathered.txt`, which only shrinks (a comma operator is never
  grandfathered). `--unions` adds the repo-level union check: no first-party union may overlay one field
  as an integer and a pointer, a 64/128-bit integer and narrower members, or a signed and an unsigned
  twin, unless its opening line says `/* tagged: <field> */`; there is no list for it.
  `--puns` rejects `*(T *)&lvalue` views of an object as another type and byte-stride indexing of a byte table,
  `--launder` rejects pointers carried through integers (`(uintptr_t)x`, `(int)&a[i]`, `(u32)&x`) in a claimed-MATCH body,
  and `--argcast` rejects a pointer cast (or a pointer/integer cast) on a call argument or a returned value
  (`f((DatUnit*)unit)` with a `u32 unit`, `return (NmContext*)task;`, `g((void*)0x44)`; a value-converting integer cast, NULL and a `void *`
  viewed as a struct pointer are exempt); all three are never grandfathered and take reviewed exceptions only from `config/pun_allowlist.txt`,
  `config/launder_allowlist.txt` and `config/argcast_allowlist.txt` (details in `docs/CONTRIBUTING.md`). `--pragmas` (`tools/pragma_scope.py`) rejects an optimisation
  pragma that acts on functions it is not written around: a stale `reset` re-exposing a dead `on` (b210's `#pragma pop` restores knob
  values, not the `on`/`off` reset stacks), a bare `opt_X on` that nobody closes, an unbalanced push/pop; reviewed exceptions only in
  `config/pragma_scope_allowlist.txt`.
- `tools/reloc_audit.py --report <verify.json> --gate`: `verify.py` masks
  relocation fields, so a function can be byte-identical and still call the wrong
  function. The gate also audits **function addresses built with `lui`/`addiu`**
  (callbacks, table slots): `--gate` implies `--pointers`, so a source that names
  the wrong callback, or a symbol that does not exist and resolves to address 0,
  fails the gate instead of hiding behind the masked bytes. Third-party library
  findings are printed but do not fail it; pass `--first-party` to report only the
  first-party ones, or `--pointers` without `--gate` to list them for inspection.
- `tools/literal_audit.py --report <verify.json> --gate`: the same masking hides the *data* a
  function reads. A function whose own object defines a string, a float or a `static` table
  compares equal whatever its bytes are, because the `lui`/`addiu` and gp-relative fields that name
  the literal are masked, and the checksum takes data from retail. The audit recompiles each unit
  with a matched function, resolves every reference to such a literal to the address retail's
  instruction reaches (`_gp` plus the immediate, or the high and low halves), and compares the
  literal's bytes with retail's there (words with a relocation of their own are skipped; pointer
  tables are followed to the strings they name). Both it and the reloc gate read a current
  `build/verify.json` (`python tools/verify.py --json build/verify.json`); a function that no longer
  matches in a fresh compile reports `STALE`, which fails the gate until the report is regenerated.
- `ninja` (the checksum check): the spliced image must match retail's SHA-1.

### Gates on a clone without the extra compilers

The default build needs only the b210 compiler: only mwcc units link as C, and the units that name another
compiler (the 120 CRI ADX units under `src/cri/libadxe`, `src/cri/re4` and `src/cri/p4`, built with ee-gcc 2.96,
[toolchain.md](toolchain.md)) come from retail's bytes, so `ninja` never runs it. `tools/verify.py` and the gates
that read its report would compile every unit, so they treat a unit whose compiler is not configured as skipped:

- `python tools/verify.py` reports the functions of such a unit as `SKIPPED` ("is built with ee-gcc2.96 ... which
  is not configured"). They stay rows of the report (the totals do not change), are never counted as matches, and
  do not fail the run: the exit status is 0 while every other row is `MATCH`, `STUB` or `NONMATCHING`. A real
  compile failure is still `COMPILE_ERROR`. `--skip-nondefault-units` leaves those units out of the report instead.
- `ninja reloc` and `ninja literals` read `build/verify.json` (they do not regenerate it, so write it first:
  `python tools/verify.py --json build/verify.json`). The literal audit leaves out the units whose compiler is
  not configured and prints how many it left out; it audits the rest.
- `ninja lint`, `ninja plausibility`, `ninja names`, `ninja defuse`, `ninja data`, `ninja protos`, `ninja returns`, `ninja test` and `ninja` itself
  need no other compiler (all of them passed on a clean clone with only b210 configured).
- `tools/progress.py` counts the skipped rows as rows and never as matches, and warns when a report has any:
  the published figures come from a machine that has every compiler.

The tool targets always run; they are not cached. `ninja -t clean` removes the
build outputs but keeps `build.ninja`. `python tools/build.py --help` lists the
direct stages (`--progress-report PATH`, `--setup-only`).

## The build graph

Every edge runs a stage of `tools/build.py` (`python tools/build.py --stage NAME`).
`--compile SRC OBJ` is the single entry point for compiling a unit, so the
compiler, its flags and any per-unit selection live in `compile_argv` and the
per-unit tables, never in the graph.

```text
src/**/*.c ──cc──▶ build/obj/src/**/<unit>.c.o  (+ header depfile)
   candidates: <unit>.c + .o ──eligibility──▶ build/elig/**/<unit>.c.json
   all verdicts ──plan──▶ build/plan.json        ◀── build.ninja re-runs configure.py once
plan.json + asm/code1.s, code2.s ──carve──▶ build/asm/<segment>_<address>.s
build/asm/*.s, asm/code2.s ──as──▶ build/obj/asm/<segment>_<address>.o
eligible .c ──eligibility (analysis object + retail bytes, elfstrip)──▶ build/elig/<unit>.c.linked.o
build/elig/<unit>.linked.o ──c-object──▶ build/obj/link/<unit>.c.o
all of those ──link (LCF + mwldps2)──▶ build/slus21621.elf
elf + image.bin ──splice──▶ build/SLUS_216.21 ──check──▶ build/SLUS_216.21.ok
```

- **cc.** One edge per `src/**/*.c`, compiled for analysis with `-DNON_MATCHING`
  (see [linking.md](linking.md)). A candidate is a file with marked functions; only
  candidates are reachable from the default target, so a work-in-progress file with a
  compile error does not break `ninja` until it has a marker. Header dependencies come from `mwcc -make`
  (the unit's own compiler and flags), with a scan of the `#include` lines as the
  fallback for units that are not compiled by mwcc. Under wibo `mwcc -make` names the repository's headers on
  drive `Z:` (`Z:\home\u\p3\include\x.h`, wibo's spelling of `/`); `parse_make_rule` maps that form, and only
  that, back to the Linux path, so the depfile names files ninja can find and a second `ninja` has no work.
- **eligibility.** Builds the object the linker would take (the analysis object with
  `NONMATCHING` code replaced by retail's, then `tools/elfstrip.py`), compares each function
  in it with retail, requires its code runs laid out on the retail addresses, resolvable
  symbols, retail addresses for the data the code refers to, and code that relocates to
  retail's words; a function that fails alone is demoted to retail's bytes (`tu_eligibility` in `tools/build.py`; see [linking.md](linking.md)). The
  verdict, with the reason if it is not eligible, is `build/elig/<unit>.c.json`;
  for an eligible unit the edge also writes `build/elig/<unit>.linked.o`, the object
  that links (its data sections turned into absolute symbols).
- **plan.** Collects the eligible units and their functions and cuts the splat asm
  and the data into chunks around them. `build/plan.json` is the only file whose
  contents shape the rest of the graph.
- **regeneration.** Which units link as C is only known after compiling them, so
  `build.ninja` first holds the compile, eligibility and plan edges. When the plan
  changes, ninja re-runs `configure.py` (a generator edge) and reloads; the new
  file adds the carve, assemble, link, splice and check edges for that plan. A
  clean `ninja` therefore prints a `configure` step after `plan`, and running
  `ninja -n` on a stale manifest only shows that step.
- **carve / as.** Chunks are named by their first address, so a unit joining or
  leaving the C set only reassembles the chunks beside it. Code chunks are
  compared with retail words; words GNU `as` would encode differently are written
  as `.word`. Data chunks `.incbin` the bytes from `image.bin`.
- **c-object.** Publishes the eligibility edge's `build/elig/<unit>.linked.o` as
  `build/obj/link/<unit>.o`; the eligibility edge writes an empty placeholder for a unit that
  does not link, so `ninja` quiesces. [linking.md](linking.md) has the whole model.
- **link / splice.** The linker command file is generated from the plan and
  `config/symbols_recovered.txt`; the splice puts the linked loadable segment into
  the retail ELF wrapper.
- **check.** `python tools/build.py --stage checksum` is `sha1sum -c` without the
  dependency on `sha1sum`: silent on a match, `build/SLUS_216.21: FAILED` and exit
  status 1 otherwise. `config/checksum.sha1` is in `sha1sum` format, so
  `sha1sum -c config/checksum.sha1` works too.

Outputs that did not change are not rewritten (the cc, eligibility, plan, carve
and c-object edges use `restat`), so touching a file without changing its object
stops the rebuild at that object, and editing a function body that still matches
rebuilds one object plus the link, splice and check.

## Per-unit compilers

The command that compiles a unit is `compile_argv` in `tools/build.py`. When
`config/compilers.txt` and `config/cflags.txt` exist (per-unit compiler and flag
tables with evidence comments), `tools/toolchain.py` reads them and
`compile_argv` calls it; `configure.py` lists those files, `tools/toolchain.py` and
`tools/verify_config*.json` as inputs of the compile edges, so editing a table
rebuilds the affected objects (the content-addressed object cache in
`build/cache` makes the unchanged ones cheap).

## Generated files

| Path | Written by | Notes |
| --- | --- | --- |
| `image.bin` | `configure.py` | loadable segment of the retail ELF; retail data, ignored |
| `asm/code1.s`, `asm/code2.s`, `assets/`, `undefined_*_auto.txt`, `build/slus21621.ld` | splat | `asm/.splat_stamp` records the inputs; all ignored |
| `build.ninja`, `.ninja_log`, `.ninja_deps` | `configure.py`, ninja | ignored |
| `build/.marker_cache.json` | `configure.py` | candidate scan cache, keyed by file content |
| `build/obj/src/**/*.o`, `*.o.d` | cc | per-unit objects and depfiles |
| `build/elig/**/*.json` | eligibility | per-unit verdicts |
| `build/plan.json` | plan | linked C objects and chunk layout |
| `build/asm/*.s` | carve | carved code and `.incbin` data chunks |
| `build/obj/asm/*.o`, `build/obj/link/*.o` | as, c-object | what the linker places |
| `build/slus21621.lcf`, `.rsp`, `.elf` | link | linker command file, response file, linked image |
| `build/SLUS_216.21`, `build/SLUS_216.21.ok` | splice, check | the executable and its checksum stamp |
| `build/linked_report.json` | `ninja`, `ninja report` | input of `tools/progress.py --linked-report`; carries the hash of `build/plan.json` it was made from |
| `build/cache/` | cc, c-object | content-addressed object cache shared by every build |
| `config/checksum.sha1` | committed | the retail SHA-1 the last edge checks |

`ninja -t clean` removes the graph outputs. To start over, delete the ignored `build/`
directory; to redo the extraction and the split as well, delete `image.bin`, `build.ninja`
and the generated split (`asm/code1.s`, `asm/code2.s`, `asm/.splat_stamp`, `asm/data/`),
then run `python configure.py` again. `asm/macro.inc` is committed.

## Checksum troubleshooting

A failing build ends with

```text
build/SLUS_216.21: FAILED
```

Work from the cause outward:

1. **Read the splice output above it.** `loadable image sha1 ... MISMATCH` with
   `first diff at vram 0x...` says where the linked image first differs from
   `image.bin`. If the image matches but the whole file does not, the retail ELF
   wrapper you configured is not the NTSC-U one.
2. **Check the inputs.** `sha1sum` of your `retail_elf` must be
   `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb`; `configure.py` already refuses an
   `image.bin` that is not `9203646d9aa48ff24eb4ba4b328b02df468a9483`.
3. **Suspect a stale split.** After pulling changes to `config/symbol_addrs.txt`
   or the splat config, `python configure.py` re-splits on its own; if you copied
   `asm/` from elsewhere, run `python configure.py --force-split`.
4. **Find the unit.** `build/plan.json` lists the units linked as C and the
   functions each owns; `build/elig/<unit>.c.json` says why any other candidate
   fell back to assembly. A unit that links as C but should not has a marked
   function that compares equal under the verifier's relocation masking while
   the linked bytes differ: run `python tools/verify.py <file.c>`, or add
   `NONMATCHING` to one marker, run `python configure.py` and `ninja` to see whether
   the checksum recovers.
5. **Rule out the toolchain.** The compiler must be `mwcps2-3.0.1b210-060308`
   (check `compilers.txt` entries for units that name another one) and the
   assembler GNU binutils with R5900 support. `build/cache` is keyed on the
   tools, flags and sources, but deleting it is a safe way to rule it out.
6. **Rebuild from scratch.** `ninja -t clean && ninja` keeps the cache; remove
   `build/` as well to rebuild every object.

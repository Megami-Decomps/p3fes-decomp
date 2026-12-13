# AGENTS.md — project notes for automated contributors

Matching decompilation of Persona 3 FES (USA), PlayStation 2, retail executable
`SLUS_216.21` (SHA-1 `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb`, 9,096,860 bytes).

**Read [`docs/CONTRIBUTING.md`](docs/CONTRIBUTING.md) first.** It is the single contributor
guide: setup, matching rules, the plausibility gate and grandfathered policy, the merge
gates, the recovery workflow, linking and translation units. This file does not repeat it; it
holds the working rules that only matter when an agent is driving the repository.

## Verification is per function

- `python tools/verify.py <file.c>` is the acceptance check for a function.
- A green `ninja` proves the final image is byte-identical. It does **not** prove that a
  particular function's C produced those bytes.
- Only claim `MATCH` when `tools/verify.py` reports `MATCH` for that function. Cite
  `tools/verify.py`, never `ninja`, as the evidence for a match.
- After every merge or batch of edits, run all ten gates: `python tools/verify.py`,
  `python tools/plausibility_audit.py --gate --callcast --unions --unions2 --puns --launder --argcast --pragmas --rwslots`, `python tools/decomp_lint.py --severity error` (`ninja lint`), `ninja reloc`, `ninja literals`, `ninja defuse`, `ninja protos` (`python tools/proto_conflicts.py --gate --lint`: no call without a prototype, and one signature per function across the units, baseline may only shrink), `ninja data` (`python tools/data_audit.py --gate`: the
  tables the C defines equal retail's bytes, after the objects are built; it also fails a file `static`, an `extern` or a `static` function nothing in its unit reads or calls, unless it names a retail address or carries a retail marker), `ninja returns` (`python tools/return_audit.py --gate`: no non-void function with a path off the end of its body, no `void` function whose result a retail caller reads; `return` the value and type the callee, reviewed exceptions in `config/return_audit_allowlist.txt` and third-party debt in `config/return_audit_vendor.txt`, both may only shrink), and
  `python configure.py && ninja` for the checksum. `python tools/name_audit.py --gate` (`ninja names`) includes
  `name_dupes --gate`, which also fails on one retail object declared as a file-local `static` in two files, and on a static of one name, type and size declared in two translation units that both use it (reviewed twin units: `config/static_twins_allowlist.txt`), on an extern object declared twice in one translation unit, on a named extern declared in the `.c` files of two units (declare it once in the owner's header; reviewed exceptions: `config/extern_owner_allowlist.txt`), and on a global defined in two units. `verify.py` compiles with
  `-DNON_MATCHING`; only the full `ninja` build proves the link compile, so run it after any
  prototype change.
- `ninja protonames` (`python tools/proto_names.py lint --gate`) is part of the gates too: a prototype parameter has the name another declaration or the definition of the same function already gives it (`python tools/proto_names.py apply --write` copies them; it never touches a definition), and no function gains a second real name at one position (baseline `config/proto_names_baseline.txt`, may only shrink). Needs python `clang` like `ninja readability`.
- `ninja stalenames` (`python tools/stale_names.py --check`) is part of the gates too: a name renamed away (`config/rename_history.tsv`, extended from git for every rename since its `mined-through` revision) is not written in the docs, the data-table templates, the tool docstrings or the comments of `src/` / `include/`. After a rename, respell the prose; `python tools/stale_names.py --mine <mined-through> --write` records a lane's renames. A deliberate mention (a dated history doc, an example of a name class) is a reviewed row of `config/stale_names_allow.txt`, never a deleted history row.
- `ninja readability` (`python tools/readability.py --gate`) is part of the gates: no readability count may rise (placeholder `FUN_`/`func_`/`D_`
  names, `unk_` fields, untyped pointers, magic numbers, raw offsets, long functions with no comment, weak name provenance; baseline
  `config/readability_baseline.json`, may only shrink; the exceptions are provisional names (`fn_provisional`, `data_provisional`, `field_provisional`),
  which may rise only by converting placeholders / `unk_` fields, and `enum_provisional` / `enum_provisional_defs`, only by converting literals). New code is named, typed and commented as it is written (docs/CONTRIBUTING.md, "The readability ratchet").

## Source edits

- Never edit a function that already reports `MATCH`, except to make it more plausible without
  changing a byte.
- Never use inline assembly to force a match on ordinary computation.
- Every participating function needs exactly one marker, immediately above the definition, with
  no intervening comment:

  ```c
  // FUN_XXXXXXXX
  ReturnType functionName(...)
  ```

  Add `NONMATCHING` on that same line only for a useful implementation whose bytes still
  differ, and remove it only when `tools/verify.py` reports `MATCH`. A `NONMATCHING` function links
  from retail's bytes whatever its body is; no guard is needed (`docs/linking.md`).
- A **provisional** function name (class `provisional` in `config/name_sources.txt`: a reviewed MEDIUM name applied for readability,
  `docs/naming.md` "Provisional names") is an ordinary identifier with its doubt written in three places that must agree
  (`python tools/name_audit.py --gate` fails otherwise): the registry line `name addr provisional provisional: <why>; unsure: <what is unsure>;
  missing: <evidence that would settle it>`, the ledger row `name addr provisional medium <lane>` in `config/name_reviewed.txt`, and a one-line
  comment on the line directly above the `// FUN_XXXXXXXX` marker (the marker stays immediately above the definition), whose text is the
  registry's `unsure:` part:

  ```c
  // Provisional name: <what is unsure>
  // FUN_XXXXXXXX
  ReturnType functionName(...)
  ```

  Do not write the three by hand: a `tools/rename.py` plan entry with `"source": "provisional"` writes them, and
  `python tools/provisional.py promote NAME --to inferred --evidence "inferred: <reason>" --lane <lane>` removes them once new, reviewed
  evidence makes the name HIGH. Never put a marker (`Maybe`, `Prov`) in the name and never give a doubtful function back its `FUN_` name.
  A **data object** (a global or static object, registered in `config/symbols_recovered.txt`) is provisional the same way, with the registry line,
  the ledger row and a `// Provisional name: <unsure>` line directly above ONE declaration of it (the definition, else the owner header's
  declaration); `tools/rename_data.py` / `tools/rename.py` (a plan entry with `"old"`) write them. A **struct field** is provisional through a line
  `Struct 0xOFFSET name provisional provisional: <why>; unsure: <what>; missing: <what>` in `config/field_sources.txt` and a trailing
  `// Provisional name: <unsure>` comment on its declaration in every copy of the struct (`/* Provisional name: .. */` before the backslash in a
  `#define` field list); `tools/rename_fields.py` writes both. `name_audit.py --gate` checks all of them. A MEDIUM enumerator or `#define` constant
  carries the same trailing tag and a `config/enum_sources.txt` line; use `manifest_render.py --provisional-held` on the reviewed subset,
  `verify-sites` for the exact typed sites and `python tools/provisional.py enums` to refresh `docs/provisional-enums.md` after line shifts.
  A struct field that no code READS is not named: it becomes `pad_XXXX` (a layout gap), `raw_XXXX` (the raw view of a union slot whose typed views are named) or `unusedXXXX` (only written, with a comment naming the writer, or only
  copied with its struct), XXXX its hex byte offset (two or more digits, no forced four); the census counts that as resolved (not unknown, not provisional; only a read
  of a `pad_` / `unused` member is flagged; `docs/naming.md`).

## Banned constructs

`tools/plausibility_audit.py --gate` enforces these on any `MATCH` claim. Do not reach for them
even in a `NONMATCHING` body unless the residual note explains why the honest form was not
available:

- raw-offset member access — `*(u32*)((u8*)p + 0x18)`, `*(T*)(p + 0x18)`, an offset used as an
  address; declare the struct member instead;
- flat byte cursors and stride arithmetic over a record array, and the byte index of a typed object, `((u8*)panel)[0x17]` (`byte_index`);
- a shared work pointer typed as a word pointer, `extern u32* gBpResWork;`: declare the module's struct (`word_work`);
- Ghidra names — `iVar1`, `uVar2`, `param_1`, `fVar3`, `DAT_`/`D_` where a real name is
  recoverable;
- per-call steering casts (a call through a cast function pointer, `((void (*)(s32, void *))cb)(x, y)`: `fnptr_call`; a function cast to a callback type, `(KwlnTaskUpdateFunc)func_00183410`: `fnptr_cast`) and typed aliases, including `#pragma alias X_fn Y` names: mwcc
  ignores the pragma, so the alias is a second declaration of the same symbol used to change
  addressing or argument width. A second declaration of a function is banned, with ONE exception: a MATCH caller whose retail translation unit
  visibly saw another declaration of the callee keeps that **retail view** as a per-file prototype in its own `.c`, listed in
  `config/retail_view_allowlist.txt` (`function | caller file | view | evidence`). The owner header carries the TRUE type; the view uses the
  function's one real name and is never in a header; the evidence names BOTH `true:` (the true type and what proves it, the callee's own body)
  and `retail:` (the instruction(s) in that caller that show the other view: an `andi 0xffff` on a result the callee already narrowed,
  float-register arguments to an integer callee, a size loaded before the pointer moves, no sign-extension). The gate fails an unlisted
  disagreeing declaration, a malformed or evidence-less line, and a stale one (the declaration is gone or the caller agrees now); the list
  only shrinks (`python tools/proto_conflicts.py --seed-views` is for the initial conversion, `--close-views` freezes it);
  a *value-converting* integer cast is not a steering cast: narrowing (or sign/zero-changing) an integer where
  retail's code visibly performs that conversion at that site (`lb`/`lh`/`lbu`/`lhu` of a wider object, an
  `andi 0xff`/`0xffff`, an `sll`+`sra` pair) is the operation retail performs, e.g. mc.c `FUN_0041f370`'s
  `(s8)ids[selected]` (retail `lb` from an `s32` table built with word stores). Identity casts, pointer casts
  and casts that convert nothing (same width and signedness) stay banned;
- `goto` where a loop, `switch` or early `return` expresses the same flow (exceptions: one forward `/* shared exit: ... */` label,
  and a reviewed `/* direct jump: ... */` site listed in `config/goto_allowlist.txt`, one site per entry);
- a `union` that overlays one field under two types (integer and pointer, `u64`/`u_long128` over
  narrower or float members, signed and unsigned twins): give the field its one real type or pass a
  real struct by value; only a union selected by a discriminant field is allowed, and its opening line
  carries `/* tagged: <field> */`;
- type puns: `*(T *)&lvalue` views of an object as another type and byte-stride indexing `table[i * 0x2c]` of a byte-typed table (`--puns`; exempt: the
  RwRGBA packed-word idiom, `u_long128`/`long128` qword transfers, element-typed arrays and the reviewed sites in `config/pun_allowlist.txt`); retype the
  field or copy a struct of the same type instead; never grandfathered;
- a pointer cast, or a pointer/integer cast, on a call ARGUMENT or a returned value (`f((DatUnit*)unit)` with a `u32 unit`, `return (NmContext*)task;`,
  `g((void*)0x44)`, `g((A*)b)` with a `B* b`; `--argcast`; exempt: a value-converting integer cast, NULL, and a `void *` viewed as a struct pointer):
  type the parameter, the local, the field or the callee; never grandfathered; a cast that stays has a measured reason in
  `config/argcast_allowlist.txt` (file | function | cast | reason), a stale line fails the gate and the list only shrinks;
- pointer/integer laundering: `(uintptr_t)x`, `(int)(uintptr_t)&arr[i]`, `(u32)&x` (`--launder`; exempt: an address only masked or reduced, and the
  reviewed address-as-integer sites in `config/launder_allowlist.txt`): retype the local or field to the pointer, fix the prototype, use a
  pointer-typed local; never grandfathered;
- comma operators in a body (`(a = x, b = y)`, `(t = p->a, t < n)`, `return a, b;`); write statements;
- copies into a second local (ruling, user-approved): a copy of a value into another NAMED local that has a role of its own is ordinary
  source and allowed even when it is a plain copy read once: a per-loop bound (`cleanupCount = count;` in btlVoice `func_002f14a0`), a
  "previous" value, a working copy of a parameter or global (`modelId = id;`, `work = gWork;`), an out-parameter copied into a working
  local, a value kept for a later phase (`scaled = amount; amount = scaled * f();` in g_data `datAddSocialLinkExp`). Still banned: self-assignments,
  stores never read, a temporary with no role of its own (`t = x; f(t);` named like `tmp`/`v`/`copy`), and one local reused for two unrelated
  roles purely to order code;
- `volatile` added to pin codegen, dummy variables, self-cancelling statements, masks like
  `x & 0xffff`, and asm barriers naming GPRs;
- one-off wrappers or helpers that exist only to steer codegen.

`config/plausibility_grandfathered.txt` may only shrink: delete a line when its function is
cleaned or demoted, never add one.

## Contributor hygiene (Windows / Git Bash / MSYS)

- Do **not** use `git stash`. It has lost work in this repository; park changes in a commit or
  a patch file under `build/` instead.
- The tree mixes CRLF and LF. Edit at byte level: read with
  `Path(f).read_bytes().decode('latin-1')`, normalise `\r\n` to `\n` for matching, and restore
  the file's original line ending on write. A plain text-mode rewrite silently converts the
  whole file.
- Always pass a path to `rg` (`rg -n PATTERN src/`, `rg -n PATTERN .`); a bare `rg` can scan the
  git objects and stall or return junk.
- The build is `python configure.py && ninja`; verify with `python tools/verify.py` and the direct
  tool commands. `ninja verify`, `ninja plausibility`, `ninja lint` and the other tool targets
  (`docs/building.md`) run the same Python. m2c is installed with `python tools/setup_m2c.py`.
- Set `MSYS_NO_PATHCONV=1` when an argument looks like a Unix path and must reach a Windows
  binary unchanged (for example `-I/include`), or the shell rewrites it.
- Keep scratch work under `build/` (gitignored): probe scripts, alternate copies of a file,
  JSON reports, candidate objects. Never test an edit in place when the file has mixed line
  endings — copy it, test the copy, then write the verified bytes back.
- `ninja` is frequently stale in this worktree and only links a handful of C objects. The
  per-file check (`tools/verify.py <file.c>`) is the real gate for a peripheral file; use
  `ninja` for the final image and checksum only.

## Tools

| Tool | Use |
|---|---|
| `tools/verify.py` | per-function acceptance check; `--json` for a machine-readable report |
| `tools/fndiff.py` | single-function instruction diff (`differing words (reloc-masked): 0`) |
| `tools/link_report.py` | why a unit or a matched function is not linked from C; `--explain UNIT`, `--splat-edges`, `--retail ADDR` |
| `tools/diagnose.py` | classify a residual and suggest a probe spec |
| `tools/probe_subs.py` | score scoped alternatives against retail; `--pragmas` for `opt_*` knobs, `--apply WINNER` to land one |
| `tools/fnalign.py` | instruction-level alignment of one function; `edit instructions: 0` is the goal |
| `tools/plausibility_audit.py` | the plausibility gate and the grandfathered list |
| `tools/reloc_audit.py` | relocation and `lui`/`addiu` pointer gate (`ninja reloc`) |
| `tools/literal_audit.py` | strings, floats, tables and statics a MATCH function reads equal retail's bytes (`ninja literals`) |
| `tools/guard_nonmatching.py` | optional: write/remove the old `#ifdef NON_MATCHING` + `INCLUDE_ASM` guard (ignored by the link) |
| `tools/eol_check.py` | line-ending check of a change set (`python tools/eol_check.py [BASE]`): added lines must end like the file did; run before every commit |
| `tools/permute.py`, `tools/permute_ast.py` | permuter, as a hint generator |
| `tools/m2ctx.py`, `tools/m2c_decompile.py` | decomp.me context and an m2c first draft; `m2c_decompile.py - FUNC` skips the C context, and jump tables (`switch` bodies) are read from the retail executable |
| `tools/gen_game_ids.py` | generate `include/GameIds/*.h` (skill, persona, character, arcana, item, AI-condition, command, AI-pick, boss-encounter, equipment-effect and script-command ids) from the retail name tables on the disc; identifiers only, `--check` compares with the committed headers |
| `tools/enum_sites.py` | replace game-id literals by the `GameIds` enumerators / `UNIT_BADSTATUS_*` / `AFFINITY_*` names, rule by rule (each rule is a site class with its evidence); inventory, `--list RULE`, `--apply`, `--report BASE`; the replacement is by value, `tools/verify.py` stays the authority; site kinds also cover flag-word bits (`flagbits`), negative literals (a rule's `signed` option: `return -3;`, `case -1:`), `return N` of a named function (`ret`), `switch (EXPR)` over an expression the name finder cannot spell (`switchexpr`: `*part`, `gEvtFieldKinds[kind][col]`) and the first `count` entries of the editor's label-row tables; `flagbits` also reads receivers spelled through an accessor (`callchain`: `nmContextManager(ctx)->flags`), `x = x | BIT`, and a word that is the OR of two or three named bits (`compose` families) |
| `tools/fn_splice.py` | `put` / `score`: replace or score a whole function definition (signature and body) in place, line endings kept |
| `tools/provisional.py` | the provisional name class (functions, data objects, struct fields, constants): `list`, `check`, `promote NAME --to CLASS --evidence .. --lane ..` (registry class change + tag removal + ledger row; a function or a data object), `promote STRUCT.NAME --lane ..` / `promote-field STRUCT NAME --lane ..` (a field: registry line and tags go), `line` / `field-line` (print the lines of one name); `rename.py` / `rename_data.py` write them for a plan entry with `"source": "provisional"` |
| `tools/rename_fields.py`, `tools/field_scan.py` | rename struct members by their owner struct (libclang scan, byte-exact edit; a plan entry with `"source": "provisional"` also writes `config/field_sources.txt` and the trailing tags); `field_scan.py` is the compiler-free struct-body scanner the gate uses |
| `tools/port_p4.py` | port a Persona 4 twin into its per-toolchain unit |
| `tools/tu_pools.py` | translation-unit boundary evidence |
| `tools/proto_unify.py` | apply one-prototype-per-function unifications (owner-header prototype, local declarations gone), each kept only when every touched unit stays object-identical; `base` records the pristine objects of a committed tree (`base --stale` re-takes the units a merge changed), `apply NAME... --owner PREFIX`, `apply --proto "RET NAME(...);" --header H` for functions with no C definition, `check` (compiles every edited unit and every includer of an edited header); `--variants` retypes a definition to a caller's view. It never says identical on no evidence (no/stale/modified-tree baseline, compile errors); `tools/verify.py` stays the authority |

## Reporting

When you report a change, state per function whether it is `MATCH`, demoted with a residual, or
untouched, and give the gate results (verify counts, plausibility count, reloc and literal exits, checksum).
A demotion with a measured, documented floor is a good outcome; a grandfathered raw body is not.

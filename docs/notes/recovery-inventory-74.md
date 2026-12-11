# Recovery inventory 74: provisional-2: the PROVISIONAL class for struct fields and data objects

Owner decision (12/10): reviewed MEDIUM-confidence **struct field** names and **data (global / static object)** names are applied too, marked provisional, like function names
(provisional-1, `docs/notes/recovery-inventory-65.md`). This batch builds the marking for both (registries, tags, gate checks, census columns, ratchet, promotion, apply
tools, tests, docs) before any apply batch uses it. No provisional field or data name is applied here and no code byte changes: the gates are status-identical to the base.

(base, `573c67baa9`; Rules: `docs/naming.md` "Provisional names" (sections "Provisional data objects",
"Provisional struct fields", "Fields nothing reads"); code: `tools/provisional.py`, `tools/field_scan.py`, `tools/rename_fields.py`.
Parent's rulings (round 4, 12/11), all implemented: fields nothing READS become `pad_XXXX` / `unusedXXXX` / `raw_XXXX` and count as resolved (below); only a READ of such a field is flagged
(a write-only field never raises `field_unused_touched`); the hex offset in the spelling has any width of at least two digits. Base, merged with (`19d9774ac8`) before the final gates.

## The formats an apply batch writes

### Data objects (same three places as a function; the tag position differs)

```
config/name_sources.txt       gItemRecords 007ce290 provisional provisional: <why>; unsure: <what is unsure>; missing: <evidence that would settle it>
config/name_reviewed.txt      gItemRecords 007ce290 provisional medium <batch>
config/symbols_recovered.txt  gItemRecords = 0x007ce290; // type:data size:0x400     (the object must be registered; the tools write it)
include/item.h                // Provisional name: <the unsure text, exactly>        <- the line directly above ONE declaration
                              extern u32 gItemRecords[256];
```

* Registry parts, ledger row and the one tag are checked exactly like a function's. The tag goes above the **definition** in a `.c` file; without one, above the **owner header's**
  declaration; without one, above the first `extern` in a `.c` file (`"file"` in a plan entry chooses). Block-scope `extern`s inside a function are not file-scope declarations: an
  object with no file-scope declaration cannot be provisional (the tool refuses; declare it in a header first).
* Apply with `tools/rename_data.py` (a `DAT_` / `D_` / gp placeholder) or `tools/rename.py` (plan entry with `"old"` and an address without `// FUN_` marker or `"kind": "data"`):

  ```json
  {"addr": "007ce290", "new": "gItemRecords", "source": "provisional", "batch": "names-apply6", "size": 1024,
   "why": "<why>", "unsure": "<what is unsure>", "missing": "<evidence>"}
  ```

  (`rename.py`: add `"old": "DAT_007ce290"` and optionally `"file"`; `"reason": "provisional: <why>; unsure: ..; missing: .."` may replace the three parts.) Both write the three
  places, the tag, and verify the touched units status-identical and run the gates. A plan entry of a normal class that renames a provisional `old` name removes its tag.
* **rename.py's data gap fixed**: the tool never wrote a data object's `config/symbols_recovered.txt` line (r2-engui note 7: 17 lines added by hand; the build and `name_audit`
  resolve a named object through that line). Now an `old` registration is renamed in place, a placeholder's `type:data` line is replaced (its `size:` kept), an object with no line gets
  `name = 0xADDR; // type:data[ size:0xN]`. `kind` follows the address (>= 0x5a0000 with no `// FUN_` marker is data) unless the entry says `"kind"`; a data entry needs `"old"`.

### Struct fields

```
config/field_sources.txt   Battle 0x1c resetCause provisional provisional: <why>; unsure: <what is unsure>; missing: <evidence that would settle it>
include/battle.h           s32 resetCause; // 0x1c // Provisional name: <the unsure text, exactly>      (the LAST comment of the declaration line)
```

* Registry line `Struct 0xOFFSET name provisional <evidence>`: `Struct` is the tag (else the first typedef name: the owner libclang / readability gives the record; a member of an anonymous
  nested record belongs to the nearest named one), offset in hex, evidence in the function form. The file holds provisional lines only (a settled field has none), sorted by struct, offset.
* The tag is on **every definition of the struct** (a struct that exists as several views under different names takes one registry line per struct name and a tag on each declaration).
  A field written in a `#define` field list (`Y_UNIT_WORK_FIELDS`) carries one tag, in the macro body, as `/* Provisional name: .. */` before the line's backslash, and one registry line
  for every struct that includes the list. A field written inside a macro **invocation's arguments** (`YNpcThinkWork.heroModel`, `YUnitWork.pad_0008` / `pad_0009`) cannot carry a tag: apply at HIGH.
* Apply with `tools/rename_fields.py` (libclang scan by owner struct like `names/_fields_apply2/f1_scan.py` + a byte-exact rewrite like `f1_apply.py`; `--scan SCAN.json` takes the old scan JSON):

  ```json
  {"struct": "Battle", "old": "unk_1c", "new": "resetCause", "source": "provisional", "offset": "0x1c", "batch": "fields-apply3",
   "why": "<why>", "unsure": "<what is unsure>", "missing": "<evidence>"}
  ```

  An entry without `"source"` is a plain HIGH rename. `python tools/rename_fields.py PLAN.json --dry-run`, then run it (add `--commit "..."`). The compiler's offset is checked against `"offset"`;
  a member declared in a `#define` field list has no declaration hit in the macro body (libclang spells it at the invocation), the text scan finds it, edits it, and refuses the run unless every struct
  that includes the list has its own entry with the same old / new name; any other declaration hit that is not the old name is an error (`--allow-decl-mismatch` skips it: edit by hand).
  Renaming a provisional field away (`old` has a registry line) removes the line and the tags (to another provisional name: replaces them).
* **Fields nothing READS** are not named: `pad_XXXX` (layout gap), `unusedXXXX` (written only, the comment names the writer, or copied only as part of a whole-struct / save-image copy) or
  `raw_XXXX` (the raw view of a union slot whose typed views are named), XXXX the hex byte offset, any width of two or more digits (`pad_0d`, `raw_1d0`, `unused0020`): plain HIGH entries, no tag, no registry line.

### Promotion

* function or data object: `python tools/provisional.py promote NAME --to inferred --evidence "inferred: <reason>" --batch <review batch>` (registry class, tag removed, ledger `right high`);
  data tag found by the same scan.
* field: `python tools/provisional.py promote STRUCT.NAME --batch <review batch> [--evidence ".."]` (= `promote-field STRUCT NAME`): the registry line and every tag go; structs that share a macro field
  list are named together (`A,B.name`; one alone is refused). A settled field has no line, so record the evidence in the batch notes.

## Decisions

| question | decision | why |
| --- | --- | --- |
| field registry file | `config/field_sources.txt`, provisional lines only, no ledger row | fields have no address and no verdict ledger; a settled field is an ordinary field (16k of them have no line) |
| field tag form | trailing comment, the LAST comment of the declaration line, `// Provisional name: <unsure>` | the task's form; an earlier `// description` or `/* 0x04 */` stays and the tag is appended (`LINE_TAG` finds the tag anywhere in a `//` comment) |
| tag in a macro field list | block comment before the backslash | a `//` comment would swallow the line continuation; one tag serves every struct that includes the list |
| data tag position | full line directly above ONE declaration (definition, else owner header, else first extern) | an object can be declared in many files; exactly one tag keeps the check unambiguous, and it matches the function tag's "directly above" rule |
| data registry | the function registry (`config/name_sources.txt`) + ledger + `symbols_recovered.txt` | "exactly like functions"; `check` takes the kind from the registry's `type:data` |
| how the gate reads fields | text scan (`tools/field_scan.py`), no libclang | `name_audit --gate` runs where libclang is absent; measured against libclang's 16,126 field records: identical (owner, name, file) set and multiplicities except the 3 macro-argument fields and function-local anonymous structs (3.2 s for the whole tree) |
| registry offset | checked by `readability.py --gate` (libclang `Type.get_offset`) and by `rename_fields.py` at apply time, not by the text gate | the text scan has no layout engine; `readability` already walks every field |
| data declarations | `field_scan.file_scope_declarations`, cross-checked with libclang's `data_decl` records | identical except two block-scope `extern`s inside functions (`D_00638320`, `sComuArcanaPersonaList`), which are not tag sites |
| ratchet | `CONVERTS`: `data_provisional` <- `data_placeholder`, `data_addr_named`; `field_provisional` <- `field_unk_touched`, `field_unk_untouched`, `field_pad_touched` | the same rule as `fn_provisional`: per total, area and unit (unit: warning) |
| resolved fields | `FIELD_UNUSED` (`unused`, `unusedXX..` 1-8 hex digits, `unused_XX..`, `unused_<word>`): `field_unused_touched` ratcheted, `field_unused_untouched` informational; `pad_*` and `raw_XX..` keep `field_pad_*` | parent's rulings: not unknown, not provisional, not "named"; `field_unk_*` may only fall and the conversion lowers it; any hex width |
| a READ vs a write | `field_read` records every member reference except the target of a plain assignment (`p->f = v`; `p->f[i] = v` when f is an array; `p->f.x = v`); `pad_` / `raw_` / `unused` fields are "touched" only when read; `unk_` keeps "any member reference" | parent's ruling: a write-only `unusedXXXX` (written by a save-image filler, say) must not raise `field_unused_touched` however many writers it has. Reads that look like writes: `*p->f = v` (dereferences the pointer f), `|=` / `++`, address-of, `memset(p->f, ..)`, a write inside a macro expansion (the census cannot see the assignment); on the tree this moved `field_pad_touched` 5 -> 1 and left `field_unused_touched` at 2 (`CampPanelTransitionWork.unused_0c`, `MaestroRenderNode.unused4`) |
| new ratcheted category in an old baseline | `readability.py --adopt CATEGORY` | `--update` never extends the baseline; `field_unused_touched` (2 fields the code reads that are called `unused*` today: `h_camp.h`, `h_maestro.h`) had to enter at its current counts |
| enumerator tags | unchanged; a trailing comment inside a struct is a field tag, a full-line tag above a provisional data declaration is a data tag, neither is an enumerator tag | `provisional_decl_tags` is 204 on the tree before and after |
| banned words in a tag | no restriction | measured on epyc with a tag text of `goto volatile param_1 iVar1 asm` on a field, a macro field and a data object: `decomp_lint`, `plausibility_audit --gate` (all flags), `protos_lint`, `eol_check` rc 0 |

## What the tools do

* `tools/field_scan.py` (new): comment / string blanking, preprocessor lines set aside, brace / paren / semicolon structure; records (struct / union, tagged / anonymous / typedef, nested),
  members of every shape the headers use (arrays, bitfields, function pointers, pointer-to-array, `__attribute__`, multiple declarators), `#define` field lists as records of kind `macro`, trailing tags
  (`tag_of_line`), file-scope declarations of data objects (K&R parameters, prototype parameters, block-scope externs excluded). Line numbers count `\n` only (`split_keepends`): `str.splitlines`
  splits at 0x85 / 0x0c, bytes that occur in the Shift-JIS strings.
* `tools/provisional.py`: data tags (`scan_data_tags`, `collect_data_tags`, `set_decl_tag`, `pick_declaration`), field registry (`read_field_registry`, `field_registry_line`), field tags
  (`set_field_tag_line`), `check` (functions + data), `check_fields`, `check_all`, `promote` (functions, data, `STRUCT.NAME`), `promote_field`, CLI `list | check | promote | promote-field | line | field-line`;
  `collect_decl_tags` no longer counts field / data tags as enumerator tags.
* `tools/name_audit.py --gate`: runs `check_all`; prints `N provisional function/data name(s), M provisional field(s); registry line, ledger row and tag agree`.
* `tools/rename.py`, `tools/rename_data.py`: data entries (`kind`, `data_tag_edits`, `data_registrations`), provisional data allowed (the old refusal is gone), ledger rows, `name_reviewed.txt` restored on a failed run.
* `tools/rename_fields.py` (new): above. `tools/readability.py`: `data_provisional`, `field_provisional`, `field_unused_touched` (ratcheted), `field_unused_untouched` (info), `--adopt`, the registry-offset check in
  `--gate`, columns `D prov` / `F prov` and a `provisional (fn / data / field)` cell in `docs/readability.md`, the modder sentence.

## Measured on epyc scratch checkouts (`~/p3decomp/pv2`, reverted, nothing committed)

* `rename_data.py` on `D_00958440` (`src/Event/mt_evtMain.c`, a `extern EvtMotionMatrix` with 8 uses, no registry line) as a provisional entry: tag above the extern, `symbols_recovered` line with `size:0x30`,
  `name_sources` + ledger rows, `rows unchanged in 1 units`, `name_audit` / `name_dupes` / `defuse_check` rc 0; `readability` of the unit: `data_provisional` 1, `data_placeholder` 8; `promote` to `inferred`: tag gone, ledger `right high`.
  The same entry through `rename.py` with `"old": "D_00958440"` writes the same registration (the gap).
* `rename_fields.py` (full libclang scan, 35 s, 206 units x 2 arms): `FldReaperWork.unk_08`, `YUnitWork.unk_02` + `YNpcThinkWork.unk_02` (the macro twin: one tag in `Y_UNIT_WORK_FIELDS`, two registry lines) provisional;
  `name_audit` rc 0; `readability --gate`: no count above the baseline (`field_unk_touched` -2, `field_unk_untouched` -1); a second run renamed one to a HIGH name (line and tag gone) and another to another provisional name
  (line and tag replaced); `promote-field` of one macro twin alone is refused, `YUnitWork,YNpcThinkWork` together removes both lines and the tag.
* `BtlSoundSlot.unk_05` -> `pad_0005` and `FclShopDrawWork.unk_14` -> `unused0014` (plain entries): `name_audit` / `decomp_lint` / `plausibility_audit` rc 0; `field_unk_untouched` 1461 -> 1459, `field_pad_untouched` and
  `field_unused_untouched` rise, the readability gate passes.

## Tests

`tests/test_field_scan.py` (new, 19), `tests/test_provisional.py` (82: data tags / checks / promotion, field registry, tag lines, `check_fields` for every failure kind, macro lists, promotion, `check_all`, the committed tree),
`tests/test_rename_fields.py` (new, 18: plan, byte-exact edit, tags, registry text, macro lists, libclang scan on a scratch tree, `pad_` / `unused` plain renames), `tests/test_rename.py` (data entries, tag placement,
registrations, `retarget_config`), `tests/test_readability.py` (the three CONVERTS rules, `--adopt`, the libclang census of data / field provisional counts and of `pad_` / `unused`, registry offsets, the generated doc's tables),
`tests/test_name_audit.py` (header, `--refresh-class` leaves a data line alone).

## Known limits

* The ratchet is count-based, like function names': a batch that converts `unk_` fields to `pad_XXXX` / `unusedXXXX` / `raw_XXXX` lowers `field_unk_*`, and the cap of `field_provisional` counts that fall as
  "converted", so a merge could rename already-named fields to provisional ones for that many without the gate noticing. Review of a downgrade is manual.
* Fields written inside a macro invocation's arguments cannot be tagged (3 today). Block-scope `extern`s cannot carry a data tag. A struct that is only defined with declarators (`struct { .. } sX;`) is read as a data
  declaration of `sX`, a member list with a function pointer after a comma (`u32 a, (*b)[3];`) reads only the pointer.
* The text scan cannot see through other macros that declare members; none exists besides `Y_UNIT_WORK_FIELDS`.
* `name_audit --gate` adds about 3 s (the scan of 1,400 files).

## Gates and commits

Final gates on epyc (`~/p3decomp/pv2`, p3decomp-ci container; epyc logs are UTC, the batch's clock is EST = UTC-5), tree = a work branch merged with `p3fes-complete` `19d9774ac8` (, r3-low;
no `src/` or `include/` byte differs from it), 02:46-03:17 EST. The status reference is a full verify of `19d9774ac8` on a second checkout (`base579.json`;'s `573c67baa9` gave 0 differences earlier too):

| gate | result |
| --- | --- |
| `verify.py` full | 14,049 rows, MATCH 8,238 / NONMATCHING 7 of 8,245 first-party; **0 status differences vs `base579.json`** (no code byte changes) |
| `reloc_audit --gate` | rc 0, 0 functions with a wrong call target |
| `name_audit --gate` | rc 0: every name has a line; `provisional gate: 1,021 provisional function/data name(s), 0 provisional field(s); registry line, ledger row and tag agree`; name_dupes ok; name truth: no finding beyond the baseline (9) |
| `provisional.py check`, `name_dupes`, `name_truth`, `return_audit`, `defuse_check` | rc 0 (return_audit: 0 new) |
| `ninja protos lint literals data reloc defuse`, `proto_conflicts --gate --lint` | rc 0 (`decomp_lint` 573 files, 0 findings) |
| `eol_check 19d9774ac8` | 21 changed files, 0 wrong line endings |
| `plausibility_audit --gate` (callcast, unions, unions2, puns, launder, pragmas, rwslots, argcast) | rc 0 |
| `ninja readability` | rc 0: no count above the baseline (unit-level warnings are those of the unchanged tree); `--update` lowered `field_pad_touched` 5 -> 1 only |
| `pytest tests` | 1,441 passed, 4 skipped |
| `configure.py --force-split` + `ninja` | rc 0, `SLUS_216.21 sha1 3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb OK`, loadable image sha1 OK |
| `link_report` | 258 candidates, 0 not linked; 9,396 from C / 3,797 from retail's bytes (unchanged) |
| `progress.py --check-dir progress --readme README.md` | consistent: game code 99.79% (8,238 of 8,245), whole executable 74.80% |
| `gen_game_ids.py --check` | rc 1 on the epyc container only: it needs the game ISO, which the host does not have (as in every batch since provisional-1) |

Merge of: `config/readability_baseline.json` and `docs/readability.md` conflicted (theirs taken); `readability.py --adopt data_provisional,field_provisional,field_unused_touched` and `--update` re-applied the batch's keys on the merged tree and
`--write-docs` regenerated the doc (commit after the merge); every other file merged cleanly.

Commits (a work branch, pushed to `history` and epyc's bare repo, not merged, not published): `11b44bde94` the class for fields and data (registries, tags, gate, rename tools, readability, tests), then the macro field lists, promotion,
docs, `pad_` / `unused` / `raw_` handling, `--adopt`, the libclang cross-checks of the scanners, the read / write census, the merge `ad9f0cbc8e`, the baseline and doc regenerated on the merge; the tip carries this file.

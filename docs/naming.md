# Name provenance

`config/name_sources.txt` records where every first-party function and global name
came from. One line per name:

```
name addr source evidence
```

`source` is one of seven classes, strongest first (the seventh, `provisional`, is the weakest and is
written by a review lane, never computed: see [Provisional names](#provisional-names), which also covers struct fields). The evidence
note is short and mechanical: an address, a string, a file name or a vendor table. Read the class as a
statement about the *witness*, not about the name: only `debug-string` and `file-literal`
are text the retail binary itself contains, and they must name the whole identifier.

```sh
python tools/name_audit.py                 # counts per class, unsourced names, stale lines
python tools/name_audit.py --gate          # exit 1 when a name has no line
python tools/name_audit.py --write         # add lines for new names (reason left blank)
python tools/name_audit.py --list sdk      # one class, addr-ordered
```

The gate is the point of the file: a function or global added without a line is a
new *unsourced* name and fails the build gate. `--write` seeds the mechanical
classes and leaves the rest `inferred` with an empty reason, which the gate accepts
until someone reviews it. Renaming is a separate step — this file does not rename
anything.

## The classes

| source | what it means | evidence it records |
| --- | --- | --- |
| `debug-string` | a string the function itself references contains the **whole** identifier, e.g. a panic message with its own name | `string:"scrScriptProcess(..) error script!\n"` |
| `file-literal` | the function's own `__FILE__` assert literal **is** the identifier (`H_Malloc` / `h_malloc.c`), or the data object is that literal. An assert file that is only the unit prefix of a longer name (`br_res.c` on `brRes00233970`) is not this class: it is a *unit witnessed* note on the name's real class | `file:h_malloc.c` |
| `upstream-map` | the name is in `config/symbol_addrs.txt`, which is a copy of the upstream Persona 3 decomp's map (a Ghidra export plus its authors' own names). **Persona 3 retail has no symbols**: this is somebody else's naming of this address, not a retail witness. It was called `retail-symbol` until the honesty pass, which misled | `upstream:config/symbol_addrs.txt:0x00100570` |
| `sdk` | a RenderWare, CRI, Sony or C-runtime symbol (vendor libraries linked beside the game) | `vendor symbol (P4 vendor tables)` / `family prefix` |
| `p4-twin` | the Persona 4 twin at the paired address carries the name; P3 and P4 share the engine and the build flags, so the twin's name is the original one (identical bytes prove the *code* is shared, not that P4's name is right) | `P4 0x0015F720 vpadBuildRotatedQuad` |
| `inferred` | our own description, chosen from the body, callers and callees | **must say why**: `inferred: <behaviour>` |
| `provisional` | a **reviewed MEDIUM** function or data-object name applied for readability while one fact is still missing; weaker than `inferred`, written by a lane, never computed (struct fields have their own registry, `config/field_sources.txt`) | **must say why, what is unsure and what would settle it**: `provisional: <why>; unsure: <..>; missing: <..>` (below) |

Strength order matters because only one class is recorded per name: a function whose
own string contains its name is `debug-string` even if a P4 twin exists. The order in
`tools/name_audit.py` is the same as the table. `upstream-map` ranks above `sdk` and
`p4-twin` only because the map was the first source; it is a claim by someone else, and
it is the class the truth check (below) and the error-rate audit are most about.

### Where each class comes from

* **debug-string / file-literal** — scan the function's own string literals, in the C body
  (`verify.scan_markers` gives the definition) **and** in the retail binary: `tools/retail_evidence.py`
  reads the retail ELF and lists, per function window, the strings whose address the code forms
  (`lui`/`addiu`; 1 s for all 14,050 functions; needs `P3_RETAIL_ELF`). A `*.c` literal whose stem
  equals the name is `file-literal`; any other literal containing the whole name is `debug-string`.
  A `*.c` literal is never a debug message, so it is classified first. A literal that only starts
  the name (`sfl_card.c` for `sflCardFindFreeNode`) fixes which translation unit the code is in and
  nothing about the rest of the name: it is recorded as `unit witnessed: assert sfl_card.c (retail
  0x006a...)` in the evidence of the name's own class and the truth check compares it with the name.
* **upstream-map** — `config/symbol_addrs.txt`. That file is byte-identical in names
  and addresses to the upstream Persona 3 decomp's map, so the evidence points at
  `upstream:` when the two agree; a name that only our map has is recorded without the
  prefix. The map's names are not retail symbols: Persona 3's retail executable has none. They
  come from the upstream authors' Ghidra work and their own inference, so a name here can be as
  wrong as an `inferred` one (the error-rate audit below measures how often). The evidence may
  carry two notes: `unit witnessed: assert <file>` (the function's own assert literal starts the
  name: the unit is right, the rest is the map's) and `SDK-named, binding from the map` (the
  name is spelled like a vendor symbol; that this address is that function is the map's claim).
* **sdk** — a name whose every reference lies in a vendor tree (`src/rw/`, `src/sce/`,
  `src/cri/`, `src/lib/`) is a vendor symbol whatever its spelling, with the file as
  evidence (`vendor source tree (rw/b119/core/batextur.c)`); and the CRI ADX/Sofdec
  block in `src/cri/` (its own families: `ACSSND_`,
  `adxb_`/`adxf_`/`adxpd`, `AIXP_`, `cvFs*`, `SJMEM_`/`SJRBF_`/`SJRMT_`/`SJ_`, `SVM_`,
  `MPV_`, `SFHDS_`/`SFMPS_`/`SFNM_`/`SFTIM_`/`SFTST_`, `sfply_`, `ps2rna`, `DTR_`, the Sofdec sub-libraries `SF[A-Z]+_`, `ACSS*`, `adxs*`,
  `SJUNI_`/`SJX_`, `MPVLIB_`, `LSC_`/`lsc_`, `MWSST_`/`mwsst_`, `sf[a-z]+_` (the
  sfcre/sfmps/sfmpv/sfset/sftim/sftst/sfhds/sfh_ modules), `dvCi`, `dtx_`/`DTX_`,
  `adxt_`, `htCi`, `MPS_`/`MPSLIB_`/`mpvhdec_`, `UTY_`, `MWSTM_`, `mwsfd_`,
  `mwPly`, `pl2enc_`, `svm_`, `SUD_`, `sif_`/`RFU`/`iop_`),
  the P4 checkout's `config/symbol_names.vendor.txt`, `.libc.txt`, `.cri.txt`,
  `.tge.txt`, `.sky2.txt` name lists, plus the vendor family prefixes (`Rw*`, `Rp*`,
  `sce*`, `Sif*`, `MWSF*`, `ADXT*`, `sfadxt_*`, libc and libgcc entries).
* **p4-twin** — `build/grandfathered_twins.json` (address pairs whose reloc-masked
  bytes are identical to a P4 function) crossed with the P4 checkout's
  `config/symbol_addrs.txt`. A twin whose P4 side is still `func_<addr>` is not
  evidence, so it is skipped, and so is a twin whose P4 name shares no distinctive
  word with ours (`share_token`): the twin map pairs addresses, not names, so an
  unrelated P4 name is a mapping to check rather than provenance for our name.
  `--refresh-class` demotes such a line to `inferred`.

The two checkout paths can be overridden with `P3_UPSTREAM_ROOT` and `P3_P4_ROOT`;
when a checkout is missing the corresponding class simply finds nothing.

## Provisional names

*Provisional names (functions, data objects, struct fields and enum constants) are the project's best reading, not settled names: a modder should read the
`// Provisional name:` comment (or run `python tools/provisional.py list`) and see what is unsure before building on one.*

The source has to read like source before every name is settled, so a reviewer's confidence decides what is done with a proposed name
(owner decision, 12/10; extended to enum constants on 12/12):

| review confidence | what the project does |
| --- | --- |
| HIGH | applied as a normal name: `inferred` with its reason, or the stronger class the evidence gives it |
| MEDIUM | applied as a **provisional** name: a reviewed reading with one named fact still missing |
| LOW | not applied: the function keeps its placeholder |

The name is an ordinary identifier. It carries no `Maybe`/`Prov`/`Guess` marker, because a marker would have to be edited out of every caller when
the name is promoted and would make the identifier something a reader skips. For functions and data the doubt lives in three places, and `python tools/name_audit.py --gate`
(`ninja names`, so every gate) fails when they disagree ([tools/provisional.py](../tools/provisional.py) is the shared module):

1. **the registry line** in `config/name_sources.txt`, class `provisional`:

   ```
   hSndComCopyChunks 0010e630 provisional provisional: <why the name fits>; unsure: <what is unsure about the NAME>; missing: <the evidence that would settle it>
   ```

   The three parts are one line, each a statement of at least eight characters (not `forwards to X`, not "no function-level reason recorded"), and
   `why` holds no `; unsure:` / `; missing:`, `unsure` no `; missing:`. `why` is read like an `inferred` reason (behaviour of the body, callers,
   strings); `unsure` is what a reader should doubt (another module, the other of two readings, a callback role); `missing` is concrete enough that
   the next reviewer knows what to look for (a retail trace of the call, a string, a P4 twin, a caller in another unit).
2. **the ledger row** in `config/name_reviewed.txt`: `name addr provisional medium <lane>` (verdict `provisional`, confidence `medium`, the
   review lane that judged it, the registry's address). The last row of a name is its verdict now.
3. **the tag**, a one-line comment on the line directly above the `// FUN_xxxxxxxx` marker, so the marker stays immediately above the
   definition (AGENTS.md); the text is exactly the registry's `unsure:` part (whitespace aside), which keeps the two from drifting:

   ```c
   // Provisional name: it may be the memcpy the sound code inlines elsewhere, not a sound-specific helper
   // FUN_0010E630
   void hSndComCopyChunks(void* destination, const void* source, u32 size)
   ```

What the gate checks, both directions: the line parses and its parts are statements; the name is a function defined in `src/` with exactly one
well-formed tag directly above its marker whose text equals `unsure:`; the ledger row exists with `provisional medium <lane>` and the registry's
address. Conversely: a tag on a function whose registry class is not `provisional`, a tag that is not directly above a marker (inside a body, under
the marker, in a header), and a `provisional` ledger row for a name the registry calls something else all fail. The registry class is for
**functions and data objects** (the next sections). Struct fields have `config/field_sources.txt`, [constants](#provisional-enum-constants)
have `config/enum_sources.txt`; neither has an address or a ledger row.

How the other tools read it:

* `tools/name_truth.py` treats a provisional name like an `inferred` one: the `unit`, `outlier`, `role` and P4 checks look at the name and the code, not
  the class, and the `reason` check reads the `why` part as the reason. Its report counts them.
* `tools/readability.py` counts provisional constants separately (see below) and a provisional function in `fn_provisional` (a subset of `fn_named`: it is a real name, no longer a placeholder, not yet
  a settled one; `docs/readability.md` shows the column) and never as `fn_placeholder`; the tag is not a comment about the function (it does not make a
  function "documented"). A provisional data object is counted in `data_provisional` (a subset of `data_named`) and a provisional struct field in
  `field_provisional` (a subset of `fields_named`), each per declaration site. The ratchet, one rule for the three kinds: **the unknown counts may only
  fall and a provisional count may rise only by converting unknowns**: `fn_provisional` by converting `fn_placeholder` / `fn_addr_named` functions, `data_provisional`
  by converting `data_placeholder` / `data_addr_named` objects, `field_provisional` by converting `field_unk_touched` / `field_unk_untouched` / `field_pad_touched`
  fields (a provisional count may not exceed its baseline plus the unknowns that left its source categories in the same total, directory or unit), and each
  **falls when a later lane promotes a name**.
  `python tools/readability.py --update` lowers `fn_placeholder` and lets `fn_provisional` follow the placeholders / address-named functions it replaced. An `inferred` name cannot
  be turned into a provisional one through the ratchet; a reviewer who doubts one records `partly`/`wrong` in the ledger as before.
* `tools/name_audit.py --list provisional` lists them; `python tools/provisional.py list` prints why / unsure / missing; `name_audit.py` also reports a
  provisional name that now classifies stronger than `inferred` (a P4 twin pair, a retail string or the map has appeared): a hint for review, never
  an automatic promotion. `--write` and `--refresh-class` never touch a provisional line, and `name_dupes` ranks the class last.

**Names of stubs (empty, constant or forwarding bodies).** A name for a function whose body does almost nothing states the body (`Noop`,
`Return0`, a store to member X) and the CALL ORDER anyone can check at the call site (`BeforeDelete`, `BeforeDraw`), never the role the caller's
context suggests (`IsStartBlocked`, `OnLoop`, `FreeWorkMemory`, `IntroMode`): a role claimed from the caller is a guess about what the original code
did, and a provisional name's `unsure:` is where such a guess belongs, not the identifier. Round 5 examples: `bpRootReturn0` / `bpResReturn0`
(the constant the callee returns, not "is start blocked"), `bpResSetUnused006c` (the member written, not "intro mode"), `H_NoopOneArg`,
`evtMenuBeforeDeleteChildNoop`, `itfPnlNoopBeforeDraw`, `AfPackNoop`.

### Provisional enum constants

Seen a constant at a use site? Search [the provisional index](provisional-enums.md) for the identifier. Each entry links to the declaration and **every written use**, with the reason, the remaining doubt and the evidence needed to settle it. The source spelling is deliberately clean. A declaration without C users can still be a script ID.

A reviewed MEDIUM enumerator or object-like integer macro has exactly one declaration, with a trailing `// Provisional name: <unsure>` (legacy trailing `/* Provisional name: ... */` also accepted), and one UTF-8 registry line:

```
NAME 0xVALUE Family provisional provisional: <why>; unsure: <the entire tag text after the colon>; missing: <what would settle it>
```

Use the enum tag (or anonymous typedef name) or a stable macro family prefix. Integers may be negative. The same three statement rules apply as for functions. `python tools/provisional.py check` checks declarations, values, evidence, orphan tags and the index. `name_audit.py --gate` checks registry ↔ source, and `readability.py --gate` also checks the index. After line shifts run `python tools/provisional.py enums` and commit `docs/provisional-enums.md`; `enums --check` never writes.

`enum_provisional` counts identifier uses per constant and file, excluding its declaration, comments and strings. Both preprocessing arms and macro bodies count once as written, not once per expansion. `enum_provisional_defs` counts definitions. The baseline keys include family, name and value. A new use needs an equal-value literal converted to **that name in that file**, not a fall in `magic_site` (which excludes many stores, 0/1 and keys with fewer than three literals). A new definition needs a conversion to it, even when the header and use are in different areas. Neither the disappearance of another name nor a fresh statement earns credit. Run `python tools/readability.py --update` before committing the conversion, or specify `--enum-base REF` for the before revision carrying the same enum identities. The proof uses source-token changes, not review by value: ambiguous edits must be split from the conversion. `--update` refreshes the index too.

After independent review settles the name, `python tools/provisional.py promote NAME --to inferred --evidence "inferred: <new evidence>"` (optional `--lane` or `--dry-run`) records the evidence, removes the tag and regenerates the index in one transaction. Run the checks and `readability.py --update` to lower both counts. Keep ordinary explanatory material from older block tags in the new evidence or a separate comment.

### Provisional data objects

A MEDIUM name for a global or static object (a `DAT_` / `D_` / gp placeholder, or an address-named object) is applied the same way as a function
name, with the same three places; only the tag's position differs, because an object has no `// FUN_` marker and can be declared in several files:

```
config/name_sources.txt   gItemRecords 007ce290 provisional provisional: <why>; unsure: <what is unsure>; missing: <evidence that would settle it>
config/name_reviewed.txt  gItemRecords 007ce290 provisional medium <lane>
config/symbols_recovered.txt  gItemRecords = 0x007ce290; // type:data size:0x400        <- the object must be registered (the linker resolves it through this line)
include/item.h            // Provisional name: <the unsure text, exactly>               <- the line directly above ONE declaration
                          extern u32 gItemRecords[256];
```

* **One tag per object**, on the line directly above one declaration of it: the definition in a `.c` file, else the owner header's declaration, else
  the single unit's `extern` (`"file"` in a plan entry chooses). Copies of an `extern` in other units carry no tag. A doc comment of the declaration
  goes above the tag.
* The registry line, ledger row and tag are checked exactly like a function's: registry parts that are statements, one well-formed tag whose text is
  the `unsure:` part, a `provisional medium <lane>` ledger row with the registry's address, a `type:data` registration in `config/symbols_recovered.txt`
  (a name with no registration is "not in the tree"), and the reverse direction (a data tag above an object whose class is not `provisional`).
* Apply with `tools/rename_data.py` (a `DAT_` / `D_` / gp placeholder) or `tools/rename.py` (a plan entry with `"old"`: the object's current name, and
  an address without a `// FUN_` marker or `"kind": "data"`): both take `"source": "provisional"`, `"lane"`, `"why"`, `"unsure"`, `"missing"` (or the
  registry form in `"reason"`) and optional `"file"` and `"size"`, and write the registry line, the ledger row, the `symbols_recovered.txt` line
  (`rename.py` did not write a data object's registration before this: an `old` registration is renamed in place, a placeholder's line is replaced, an
  object with none gets one) and the tag.
* Counted in `data_provisional` (declaration sites, a subset of `data_named`), never in `data_placeholder`.

```json
{"addr": "007ce290", "new": "gItemRecords", "source": "provisional", "lane": "names-apply6", "size": 1024,
 "why": "<why the name fits>", "unsure": "<what is unsure>", "missing": "<evidence that would settle it>"}
```

### Provisional struct fields

A MEDIUM name for a struct member (an `unk_` / `pad_` member renamed from a reading with one fact missing) keeps its clean identifier. A field has
no address and no ledger row, so its registry is `config/field_sources.txt` and its tag trails the declaration:

```
config/field_sources.txt  Battle 0x1c resetCause provisional provisional: <why>; unsure: <what is unsure>; missing: <evidence that would settle it>
include/battle.h          s32 resetCause; // 0x1c // Provisional name: <the unsure text, exactly>
```

* **Registry line**: `Struct 0xOFFSET name provisional <evidence>`: the struct is the tag name (else the first typedef name: the name `tools/readability.py`
  and libclang give the record, a member of an anonymous nested record belongs to the nearest named one), the offset the member's byte offset in it, the
  evidence the same `provisional: <why>; unsure: <what>; missing: <what>` as a function's. The file is sorted by struct, offset and holds provisional
  lines only: a settled field is an ordinary named field with no line.
* **Tag**: the LAST comment of the member's declaration line, `// Provisional name: <unsure>` (a trailing `// description` stays: the tag comes
  after it, so `s32 x; // 0x1c the cause // Provisional name: ..` is fine), text equal to the registry's `unsure:` (whitespace aside). A field written in a
  `#define` field list (`Y_UNIT_WORK_FIELDS`) takes the block form before the line's backslash, `/* Provisional name: .. */ \`, because a `//` comment
  would swallow the continuation.
* **Every copy carries the tag**: each definition of the struct in `src/` and `include/` (a struct that exists as two or three identical views under
  different names takes one registry line per struct name and a tag on each declaration; a field of a macro field list carries one tag, in the macro,
  and one registry line for every struct that includes the list).
* **The gate** (`name_audit.py --gate`, text scan of `tools/field_scan.py`, no compiler needed): every registry line has the struct, the member in every
  definition of it and a well-formed tag with the registry's text on each declaration; every tag on a member has a `provisional` registry line for its
  struct; no repeated line, no line whose evidence is not three statements, no field whose struct is gone. `readability.py --gate` also compares each
  registry offset with libclang's.
* Apply with `tools/rename_fields.py` (below), counted in `field_provisional` (declaration sites, a subset of `fields_named`), never in `field_unk_*`.
* A field written inside a macro invocation's arguments (`M(u8 a;)`) cannot carry a tag: apply those at HIGH, or name them in the macro's field list.

The plan of `tools/rename_fields.py` (the libclang scan finds every spelling of the member by its OWNER struct: `unk_18` of `Battle` is renamed, the
`unk_18` of every other struct is not; the older scratch scripts of the fields lanes, `f1_scan.py` / `f1_apply.py`, did the same rename without the
provisional part, and `--scan` accepts their scan JSON):

```json
{"struct": "Battle", "old": "unk_1c", "new": "resetCause", "source": "provisional", "offset": "0x1c", "lane": "fields-apply3",
 "why": "<why the name fits>", "unsure": "<what is unsure>", "missing": "<evidence that would settle it>"}
```

`python tools/rename_fields.py PLAN.json --dry-run`, then without `--dry-run` (add `--commit`); entries without `"source"` are plain HIGH renames. The run
checks every hit byte for byte, the offset against the compiler's, that the new name is not already a member, writes the files, the registry and the tags,
and runs `name_audit --gate`; it changes no code byte (verify the touched units and the units that include a touched header, as for any rename).

### Fields nothing reads: `pad_XXXX` and `unusedXXXX` (resolved, not provisional)

A field that no first-party code **reads** has no reading to name: nothing in the C says what it holds, so it is not a MEDIUM name and gets no tag or
registry line. The apply lanes convert such an `unk_` field to one of these spellings, `XXXX` being the member's byte offset in hex. The width is the tree's
existing convention, **at least two hex digits and no forced four** (`pad_0d`, `raw_1d0`, `unused1d0`, `unused0020`, `pad_0003` are all fine; `unused4` and a bare
`unused` are tolerated where they already exist):

| spelling | what it says | example |
| --- | --- | --- |
| `pad_XXXX` (`u8 pad_XXXX[N]` for a run) | a **layout gap**: bytes that keep the following members at their retail offsets | `u8 pad_0014[4];` |
| `raw_XXXX` | the **raw view of a union slot** whose typed views are named: the slot is read through the typed members, and the untyped member only keeps the union's size and layout (counted like padding) | `u32 raw_0c;` beside `f32 speed; s32 mode;` in the same union |
| `unusedXXXX` | **no code reads it**: it is only **written** (by code that fills the struct or a save image; the comment on the declaration names the writer) or only **copied as part of a whole-struct / save-image copy** (the struct is assigned or memcpy'd as one value; the member exists because the copy carries it) | `u32 unused0018; // written by hSaveFill, copied with the save image` |

A write-only field is `unusedXXXX` with a comment naming the writer (`p->unused0018 = 0;` in `hSaveFill`): writing is not reading, and the name says nothing about the
written value that a reader could rely on. A field that some code READS as a named member is none of these spellings: it has a reading, so it gets a name
(provisional if one fact is missing). The raw view of a union slot (`raw_XXXX`) is not read by member either: when code does read `p->raw_0c`, the slot's typed
views are the names that should be read, or the raw read is the finding.

How the tools treat them, all by name shape (`tools/readability.py`; nothing in `name_audit.py` or the lints looks at member names, and `rename_fields.py`
renames to either spelling like to any identifier, with no `source` / registry line / tag):

* they are **not unknown**: a renamed field leaves `field_unk_untouched` (or `field_unk_touched`, for a write-only one: for an unknown, any member
  reference is a touch), which may only fall, so the ratchet lets it fall and `--update` lowers the baseline;
* they are **not provisional**: `field_provisional` counts names of fields that are read, converted from unknowns, and nothing here is converted into it
  (a lane that converts fields to `pad_XXXX` / `unusedXXXX` must not also claim `field_provisional` rises for them: the cap counts every
  `unk_` field that left the unknown categories, which is a known limit of a count-based ratchet and a manual review point);
* they are **not counted as named** (`fields_named`), like padding: they are counted in `field_pad_untouched` (`pad_`, `raw_`) and `field_unused_untouched`
  (`unused`), informational categories that may rise (`docs/readability.md` reports them as "resolved as fields nothing reads");
* **only a READ flags them**: `field_pad_touched` (`pad_`, `raw_`) and `field_unused_touched` are ratcheted and count a `pad_*` / `raw_*` / `unused*` member that
  some code reads as a named member (`p->unused0018 + 1`, `if (p->pad_04)`, `x |= ...` and `p->f++` read it too, so does an address-of or a dereference of a
  pointer member, `*p->f = v` or `p->f[i] = v`, which read the pointer). A plain assignment target (`p->unused0018 = 0;`, `p->unused0024[1] = 5;` of an array
  member, `p->unused0018.x = 0;` of a struct-valued member) is a **write** and does not count, so a write-only field never raises `field_unused_touched` however
  many writers it has; a struct copy (`*dst = *src;`, a save-image `memcpy`) is no member reference at all. A write inside a macro expansion is counted as a
  read (the census cannot see the assignment there): write it outside the macro or name the field. (A `memset` / `memcpy` that takes the member's address or an
  array member as an argument is also a read: that is the shape to avoid, or to review.)

Shapes the census reads: `pad`, `pad_XX..`, `padding`, `_pad`, `raw_XX..` (case-insensitive) as padding, and `unused`, `unusedXX..` (1 to 8 hex digits, optional underscore),
`unused_<word>` as unused; a name like `unusedFlags` or `usedByCopy` is an ordinary name (a name made only of hex letters after `unused`, like `unusedBad`, reads as a
hex offset).

### Applying provisional names (what an apply lane writes)

`tools/rename.py` writes all three from one plan entry (functions; data objects with `"old"`, above), `tools/rename_data.py` does the same for data
placeholders and `tools/rename_fields.py` writes a field's registry line and tags (above):

```json
{"addr": "0010e630", "new": "hSndComCopyChunks", "file": "src/h_sndcom.c", "source": "provisional", "lane": "names-apply5",
 "why": "<why the name fits>", "unsure": "<what is unsure>", "missing": "<evidence that would settle it>"}
```

(`"reason": "provisional: <why>; unsure: <..>; missing: <..>"` may replace the three parts.) The run renames the placeholder as usual, inserts the tag above
the marker (keeping the file's line ending), appends the registry line and the ledger row, verifies the touched units (status-identical) and runs the
gates. A MEDIUM row of a review file gives the parts directly: its note names the fact that is missing. Never edit the three places by hand.

### Promoting a provisional name

New evidence turns a provisional name into a normal one; nobody promotes a name on a hunch:

1. **New evidence**: what `missing:` asked for appears (a retail trace, a string or a caller found, a P4 twin pair, a runtime log).
2. **Review**: a reviewer re-judges the name against the recorded `unsure:` and `missing:`. HIGH promotes; still MEDIUM leaves it provisional; contradicted
   means the better name replaces it (below). The review is a ledger verdict, not an edit of the tag.
3. **Apply**: `python tools/provisional.py promote NAME --to inferred --evidence "inferred: <reason that cites the new evidence>" --lane <review lane>`
   (`--to p4-twin|debug-string|file-literal|upstream-map|sdk` with that class's evidence when the new evidence is of that kind). It replaces the
   registry line, removes the tag and appends `name addr right high <lane>` to the ledger. Then `python tools/name_audit.py --gate`,
   `python tools/readability.py --update` (`fn_provisional` falls) and a commit; no code byte changes.
4. **A better name** instead: a `rename.py` plan entry with `"old": "<the provisional name>"` and the new class (or `provisional` again, with the new
   parts) replaces the registry line and the tag; the lane appends the ledger row as for any rename. A wrong name is never put back to `FUN_`: the
   placeholder count may only fall.

A **data object** is promoted by the same command (`python tools/provisional.py promote gItemRecords --to inferred --evidence ".." --lane ..`: the tag above
its declaration goes too). A **struct field** is promoted with `python tools/provisional.py promote STRUCT.NAME --lane <review lane> [--evidence ".."]` (the same as
`promote-field STRUCT NAME ...`; no `--to`):
the registry line leaves `config/field_sources.txt` and the tag leaves every definition of the struct (structs that share a `#define` field list are named
together, `A,B`; a promotion of one of them alone is refused). A settled field is an ordinary named field, so there is no new class line and no ledger row:
record the reviewed evidence in the lane notes (the command prints what to cite). A better name for a field is a `rename_fields.py` entry with the field's
current name as `old` (to a normal name: the line and the tags go; to another provisional name: they are replaced). Then `name_audit.py --gate` and
`readability.py --update`; no code byte changes.

## One name per address

No address is registered under two names, in `config/symbol_addrs.txt` or `config/symbols_recovered.txt`
or across them (`tools/name_dupes.py --gate`, part of `name_audit.py --gate`; `_gp` / `_mips_gp0_value` is the
one allowed pair). Before the gate, 763 addresses had a real name beside `func_XXXXXXXX` / `FUN_XXXXXXXX` /
`DAT_XXXXXXXX` / `D_XXXXXXXX` lines, a module-address spelling (`btlFade002ff310` beside
`btlFadeAllowsBattleTransition`), a second real name (`kwlnTaskAddChild` / `kwlnAddTaskChild`), or two placeholder
spellings of one address. The gate also fails on a *twin*: two address-spelled identifiers of the code that differ only in
the case of their hex digits (`FUN_00171B50` / `FUN_00171b50`) or in the placeholder prefix of one kind (`FUN_001a7020` /
`func_001a7020`, `D_0068f0f0` / `DAT_0068f0f0`), which resolve to one address through their digits and are therefore two
declarations of it that no registry line shows (52 case twins were found first, then 1,903 prefix twins: 1,698 were folded,
205 stay in `config/name_twins_allowlist.txt` because a unit declares one spelling with other types than the header's
other one and folding stops it compiling; that list may only shrink, `--prune-stale` deletes a line once its group is
one spelling; `--twins` lists, `--fold-twins` renames to the most used spelling). `tools/defuse_check.py` compares calls with MATCH
definitions by address too, so a differently spelled call can no longer dodge the arity check
(`config/defuse_allowlist.txt` lists the reviewed sites).

One retail object is one C object. A file-local `static` is an object of that translation unit only, so two files that each declare
`static X* sWork; // 007ce2f4` give one retail address two C objects (the second one is usually the file that physically holds the
module's init or destroy function). `python tools/name_dupes.py --statics` reports every address that two or more files declare as a
`static` (the declaration's trailing comment names it: `007ce2f4`, `DAT_007ce2f4`, `uGpffffb59c`, `GP -0x49D4`); `name_dupes.py --gate`
(so `ninja names`) fails on it. A *dead* copy (one file uses it, the others only declare it) is deleted; a *shared* object (two files use it) becomes one
registered global named by its owner module (`gBppMainWork`), declared once in the owner's header with the owner's type, and the other
file's init/destroy uses it. It also reports a `static+extern` object: a static in one file and an address-spelled placeholder (`D_007ce304`, `iGpffffb614`) used in the code of another, which reaches the same retail object by address (the second file's declaration does not count as a use). The first scan found 38 dead copies and 14 shared objects, and the extern form six more (the frame counters, the ShowRaster state of k_spipe and kwlnRoot, two resource work pointers), all fixed; the tree is at zero.

The comment is optional in the source, so a second check ignores it: every file-scope `static` is grouped by name, type and array size, and a group declared in two or more translation units that both use it fails the gate (a unit and the `.c` parts it includes count once; two comments naming different addresses mean two objects). It found the work pointers of bp_tut/bp_tuta, bp_rush/bp_dialog/sfl_count, bpe/bpm/bpc, br_root/br_friend/sfl_result and brp_seq, and a unit boundary in the wrong place: `h_fade.c` carried a copy of the head of `h_snd.c` (the statics and the BGM string table) only to compile two functions that start the sound unit (`func_00108740`, `func_00108bc0`), which now live in `h_snd.c`. Twin units that each link their own copy are listed one name per line in `config/static_twins_allowlist.txt`; the list may only shrink.

The same holds for externs: a translation unit (a `.c`, the `.c` parts it includes and their first-party headers) that declares one extern object twice names one retail object twice. `name_dupes.py --externs` (part of the gate, no allowlist) lists them. The first scan found 49 objects, 56 redundant lines, in 28 files: `gHalfPi`/`gPI2`/`gFogEnabled` repeated beside `kwln.h`, the frFont unity head and its `_frFont.c` part, the y_misc and y_stparts prelude blocks, three copies of `gSpecialStatusMessage` across the g_data unit. The later declaration was deleted (the header's is always the one kept); status-identical.

Two neighbouring checks cover the cross-unit form. **One owner header**: a named extern declared in the `.c` files of two or more units (or in a `.c` while a header declares it) has no owner, and the copies drift (`gFldPadCameraTurnStep` was a `u32` in `k_field.c` and an `f32` in `k_vpad.c`; `gUnitRadiusTable` had five declarations with four types, `gBtl` eight with five; `gDatFusionSpellRecipes` was a `BtlVoiceEntry*` in one unit and a `DatCalcRecipeRow*` in another). The scan found 61 such objects; every one is declared once now, in `kwln.h`'s float pool, `k_vpad.h`, `k_sceneDraw.h`, `k_shadow.h`, `k_encount.h`, `k_fldFilter.h`, `mt_scene.h`, `y_misc_internal.h`, `battle.h`, `btlActorRecord.h`, `datCalc.h`, `datCalendar.h`, `k_clump.h` and others; three `.c` declarations of header-declared objects stay in `config/extern_owner_allowlist.txt` with their reason (a vendor-compat header no unit includes; two files whose local prototypes conflict with the header they would include). Several had a second private model of the same object that fell out with the retype: `BrDataCategoryEntry` (a partial `BtlEncountTable`), `BpMiscWork` (a partial `Battle`) with its `sBpMisc` static, `BtlScenarioBackupBlock`/`BtlPlayerActorRecord` (the player record table), `BtlVoiceEntry`, `BpeMessageWork` (the `BpeWork` fields), the `FilterQuad` and `DatPsModel*` types (three and two identical local copies). **One definition**: a non-static global defined in two translation units (`gHeapCursor` and three siblings in three files, `gPads`/`gWorkPads`, `gFldUnitsPcMdl`, `gFrameDuration`, tentative `float gPI;` lines beside `kwln.c`'s definition, `gNumOfDaysInMonths`) is one retail object with several C definitions; `name_dupes.py --definitions` fails on it. Where one unit really reads it as another type the retype is measured: `gItemTblFile` and `gDatFusionSpellRecipes` keep the type retail's code needs (a `u8[]` / const pointee costs edit words), and the declaration says so.


What the census found and what was done (`python tools/name_dupes.py`):

| class | addresses |
| --- | ---: |
| a real name beside Ghidra/splat spellings | 386 |
| a module-address name (`bpRoot001ff350`) beside placeholders | 76 |
| placeholders only (`func_` in the splat map, `FUN_` in the recovered file) | 291 |
| several real names | 10 |

The canonical name of an address is the real name with the strongest provenance class (debug string, assert
file name, upstream map, SDK, twin, inferred), then the one splat's map names, then the one a definition in
`src/` uses, then the most used; among placeholders the one a definition uses. The ten addresses with several
real names were decided by hand: `datGetSocialLinkLevel`, `clndGetCurrentWeekDay`, `kwlnTaskCreate`,
`kwlnTaskCreateWithAutoPriority`, `kwlnTaskInitEx`, `kwlnTaskAddChild`, `MT_Scene_GetResListHead`, `vsprintf`,
`ADXSTM_Stop` (the CRI public API name beats the lowercase internal spelling) and `gEffectTint` (`OVERRIDES` in
the tool). The other spellings became the canonical name in `src/` and `include/` and their registration lines went.

Facts the work relied on:

* An address-spelled name (`FUN_00100ec0`, `func_00100ec0`, `DAT_007ce290`, `D_0083AB30`, `iGpffffb668`) resolves
  through its own digits (`tools/symnames.py`, rule 4), so a registration line for it adds nothing; deleting it
  changes no link. The `type:data` lines of `symbols_recovered.txt` are what the linker command file defines
  (`tools/build.py load_lcf_symbols`), but a deleted placeholder is defined again from the undefined names of the
  objects (`link_symbols`).
* A splat-map extra may go. With the 360 splat-map extras of the first census deleted, splat re-split to the same
  line counts in `asm/code1.s` and `asm/code2.s`, the only differences being label spellings (`func_001b7900` ->
  `K_Seq_CallField2` at the 15 `allow_duplicated` alias addresses, and the hex-digit case of auto-named labels). The
  `upstream-map` provenance class reads `symbol_addrs.txt`, so a first-party name is never added there.
* `name_audit.py` collected only the first name per address from `symbols_recovered.txt`, so a second real name never
  had a provenance line. With one name per address every real name is collected; the names a placeholder used to hide
  got their `name_sources.txt` lines.

A unit that cannot take the canonical name keeps its legacy spelling and is listed in
`config/name_dupes_allowlist.txt` (file, legacy spelling, canonical name, reason). The reasons are the same four:
the unit includes the real declaration and spells the function with another shape (raw-int arguments, a K&R
return type), the real prototype rejects the unit's call sites once its own declaration is dropped, dropping it
changes a MATCH function, or the unit is in `src/Event/Fcl`. The list may only shrink; the prototype debt per unit is
in [notes/one-name-per-address.md](notes/one-name-per-address.md).

`tools/name_dupes.py --spellings` lists the broader class this work did not touch: address-spelled names that were
never registered (`FUN_001005b0` beside `H_Cursor_CreateTask`) and the `_typed`, `_abs`, `_y2` suffixed per-call
aliases.

## Data: string literals are not globals

An `extern const char D_005D5898[];` whose retail bytes are one NUL-terminated string in `.rodata` (0x5a0000-0x700000)
is a C string literal of the original source: the compiler pooled it, and the placeholder only exists because we
reference retail's copy by address. The truthful source writes the literal at the use site and has no global at all
(`kwlnTaskCreate(parent, "H_CutInDraw", ...)`, `printf("!!! RELEASE CHAR %d
", i)`): nothing to name, nothing to register.

```sh
python tools/verify.py --json build/verify.json     # baseline rows for the current tree
python tools/lit_inline.py src/h_dbprt.c             # the plan: names that qualify and their text
python tools/lit_accept.py src/h_dbprt.c             # apply, then keep only what the checks accept
```

`tools/lit_accept.py` rewrites the file and accepts a name only when every row of the unit keeps its `verify.py` status,
`link_report.py --explain` says "nothing to explain" (this is what catches two retail copies of one text that mwcc would pool
into one literal), and `literal_audit.py --gate` and `reloc_audit.py --gate` stay clean; otherwise it bisects and the
offending placeholders keep their extern. Commit one file per commit and run the full `configure.py --force-split` + `ninja`.

A unit built from parts (a unity such as `src/Camp/h_camp.c` with its `_h_camp_*.c`, docs/tu_split.md) is planned and rewritten
as a whole: FILE may be the unit or any of its parts, because the declaration usually sits in the unit's file and the uses in
the parts; the plan is made on the combined text and `--apply` / `lit_accept.py` rewrite (and restore) every file of the unit
together. `--file-only` plans one file alone.

What stays a global: a string that **two or more translation units** read (a literal is local to its unit, so a shared
address is a real `const char[]` object: name it once by its role, register it in `config/symbols_recovered.txt` with a
`name_sources.txt` line, declare it once in its owner's header), a string used through `&D_x`, `D_x[i]` or `D_x + n` (but
see below: an offset use of a *pool base* is not that), a table of string pointers (`const char* D_x[]`, a real object whose element type is known), and text outside `.rodata`.
Bytes >= 0x80 (Shift-JIS) and control characters are written as 3-digit octal escapes.

**Pool bases.** `(const char *)(DAT_006a0000 - 0x1410)`, `(const char *)&DAT_006a0000[0x10]` and `DAT_006a0000 + 0x1a58`
are not one string with an offset: the placeholder is only the anchor of a pool the decompiler saw, and every offset is a
separate literal of the original source. `python tools/lit_pool.py FILE DAT_xxxxxxxx [--accept]` plans (and with `--accept`
applies and bisects through `lit_accept.py`) the replacement; a target another unit's code reads (checked against retail's
code with `data_access_map.py`) keeps its spelling, because it is a real shared `const char[]`. An empty string `""` that
only a static table refers to cannot be placed (no code reference fixes it: `link_report` says `.sdata: no address`), so a
table with such a row stays an `extern` of retail's bytes (`mt_evtMenu.c`'s four `KWindowEntryDescriptor` tables).

## Multi-declaration aliases

An address-spelling name survives in `config/symbols_recovered.txt` when the units that
call it declare it with different shapes (`extern u64 f();`, `extern void* f(u32);`,
`extern u32 f();`). Renaming such a name is a **per-unit** job, because pointing one unit
at the real prototype exposes both of the things that kept the loose declaration alive:

* a self-referential cast macro — `#define f(file, line) f((const char*)(file), line)`.
  Rename the name and the macro becomes `#define g(...) g((const char*)(...))`, which
  recurses; the macro has to go and the call sites need typed arguments, not casts.
* a pointer stored through an integer — `state = (char*)f();` against an `s32` return.
  No typed local fixes that without a cast, so either the callee's return type or the
  struct field is wrong, or the call sites are demoted with a residual saying so.

The recipe that works, measured on `func_00100ec0` -> `H_Cdvd_Destroy` (20 of 23 units
landed): unify the declaration to the real prototype, add the forward typedef the
prototype needs (`typedef struct HCdvd HCdvd;`), and call the real name. The units that
resist are the ones where a *field* or a *parameter* holds the object as `u32`
(`FormationLoadWork.request`) or as another struct view (`FieldArchiveRequest*`): the
field type is the thing to fix, and its producer (`H_Cdvd_Request` returning `HCdvd*`,
`H_Cdvd_CacheFindFile` taking `const char*`) tells you what it should be. Demote only
where a call site genuinely passes a value of another type and the source value cannot be
retyped.

`build/alias_step.py <name> [--apply]` measures one name: it unifies every declaration in
the calling units to the real prototype, renames the references, verifies the units and
prints the MATCH delta per unit, reverting nothing on its own. `build/alias_sweep.py`
does the same for all of them and keeps only the names whose every unit survives with no
compile error and no lost MATCH. A unit that drifts is demoted with a residual naming the
exact difference; the alias line only goes when every caller has moved.

### Unknown-base aliases: the (a)/(b)/(c) triage

An *unknown-base* alias is a `#pragma alias A B` where `B` has no declaration in the file that
uses it (`build/left_classes.py` counts them: 98 used function aliases on `p3fes-complete`,
**35 unknown-base** after the `btlUnitFabs` and `bpRoot_0021c720_ret` folds). The alias exists so
its call sites can be typed locally. Before folding it, ask these in order and stop at the first
answer:

**(a) Does the file already declare the base?** Then the alias's own declaration is the
duplicate: delete it and the `#pragma alias` line, and rename the uses. Measured, 0 status
changes each: `src/Main/Battle/Cmd/bcm_main.c` `bpRoot_0021c720_ret` -> `func_0021c720` (3 call
sites, the file's own text kept), `src/Battle/btlUnit.c` `btlUnitFabs` -> `FUN_0052e118` (the
header's `u32 FUN_0052e118(u32 value);`, 1 site).

**(b) Does an included header declare the base with a *different* text type?** Then the alias is
a per-call view and the call shape is the measurement, not a naming problem. `FUN_003b2cb0` is
the example: `src/Yajima/y_timeLimit.c`'s own view takes the text argument as `void*`, while
`include/Event/Fcl/fclShopDraw.h` takes `const void*`. The call sites pass `(void*)DAT_007ce6fc`;
under the header's prototype the `-DNON_MATCHING` compile rejects it (*illegal implicit
conversion from 'void *' to 'unsigned int'*). Do not fold it blind.

**(c) Neither?** Pull the base's signature from its definition with
`lever_lib.find_function(unit, fn).region` (the marker may live in `src/rw`, in `src/Scene`, or
in another first-party unit), declare that one prototype in the file, rename the uses. `splice()` on the `Site` keeps the edit inside the function, so no line arithmetic.

Two open retail decisions. Both are `NONMATCHING`-only today: the plausibility gate proves none
of the remaining alias views sits in a MATCH body, so this is cleanup, not a gate item.

* **`FUN_003b2cb0`'s text parameter.** `src/Yajima/y_timeLimit.c` declares
  `s32 FUN_003b2cb0(s32 x, s32 y, f32 scale, s32 color, s32 font, s32 align, void* text,
  s32 width, s32 shadow);` and `include/Event/Fcl/fclShopDraw.h` says `const void *text`. The
  call sites pass `(void*)DAT_007ce6fc` or `0`. `tools/argsetup.py FUN_003b2cb0 <enclosing>` at
  the two calls shows whether retail leaves the text register as an untouched pointer (then the
  file's `void*` is right and the header should say so) or truncates it (`u32`).
* **`FUN_001acc30`'s header prototype.** `include/Yajima/y_misc_callees.h` has
  `u32 FUN_001acc30(void *, void *);`, and `src/Event/mt_evtMenu.c` calls it with **both**
  `(&EvtRay, &EvtVec3)` (line 4384) and `(&RwV3d, &RwV3d)` (line 10558). Renaming the alias's
  `EvtRay*`/`EvtVec3*` declaration to the base makes the second call fail (*illegal implicit
  conversion from 'struct RwV3d *'*); the header's `void*` form is the one single prototype that
  covers both shapes, so the fold is "replace the alias declaration with the header text", once
  the header's own text is checked against retail.

Also: alias lines with **no use at all** were 31 on `p3fes-complete` and every one is in
`src/Camp/**` (ds5) or `src/Event/Fcl/**` (ds3b); there are none elsewhere. Those are pure
deletions and cheapest after those lanes are free.

## Giving placeholders names

`tools/rename.py` applies a reviewed plan, one defining file per run: every `FUN_`/`func_` spelling of the address
becomes the new name in `src/` and `include/` (markers and strings stay), the touched units are verified against a
baseline `verify.json` (a MATCH row must not move), the `name_sources.txt` line is appended (with its class and
reason), `name_audit`, `name_dupes` and `defuse_check --gate` must pass, and the result is committed. An entry whose
placeholder is spelled in a file listed in `config/rename_exclude.txt` (a lane is editing it) is skipped and
reported in `build/rename_skipped.json`. A rename that joins two spellings can expose a prototype conflict
between their two declarations; that is a prototype job (the defuse gate and the unit check find it).

A plan entry may also carry `"old"`, the real name the function, object or type has now: the same run renames every spelling of it
(a name whose body or table says otherwise, `K_Scene_GetCharAmbLightColor` -> `K_Scene_GetCharDirLightColor` with the ambient getter taking the
old name in the same run: the rewrite is one pass, so a swap or a chain is fine), moves its registration in `config/symbols_recovered.txt` and
`config/symbol_addrs.txt`, replaces its `config/name_sources.txt` line, and rewrites the allowlists and baselines that spell it
(`config/proto_conflicts_baseline.txt`, `config/retail_view_allowlist.txt`, ...). The registrations of a renamed address that are placeholders
leave `config/symbols_recovered.txt` (CONTRIBUTING: drop the placeholder line), and its twin-group line leaves `config/name_twins_allowlist.txt`.

`tools/rename_tasks.py` plans the names the task-name strings give: `kwlnTaskCreate(parent, "name", priority,
update, destroy, work)` names its task in the binary (a literal, or a `D_` string read from `image.bin`), the
argument position gives the callback its role, and a callback used by one task, or a creator that makes one task,
is named `<module prefix><Create|Update|Destroy><task words>Task` (class `inferred`: the reason cites the string).
The Persona 4 twins are the other planned class: a name is taken only when the twin pair is one-to-one, the P4
name shares a word with the P3 module and the P3 body agrees with it.

## Giving data placeholders names

`tools/rename_data.py` is the data half of `tools/rename.py`: a plan entry names one object by its start address
(`{"addr": "006787e8", "new": "s2dDrawBeginTaskName", "source": "file-literal", "size": 14, "reason": ...}`); every
`DAT_`/`D_` spelling and every gp placeholder spelling (`fGpffff81f8`: `_gp` plus the offset, `tools/symnames.py`) of that
address becomes the name in `src/` and `include/`, the placeholder's `type:data` line in `config/symbols_recovered.txt` is
replaced by the name's line (with `size:`), the `name_sources.txt` line is appended, the touched units are verified like a
function rename, and the result is committed. An already registered name still spelled as a placeholder is the cheapest
case: the plan carries the registered name and no new evidence (a census under `build/`: `name_dupes.py --spellings`).

An object two or more units declare in their own `.c` (`extern s32 DAT_007CE500;` in one, `extern u32 iGpffffb810;` in another) cannot be renamed by the tool any more: the
rename leaves the name declared in two units and the owner-header check (`name_dupes --gate`) refuses it. Declare the object once in the owner's header first (with the type
the readers measured), delete the local externs, rename by hand and register it with its evidence, then verify the touched units.

Evidence classes that gave data names (each cites it in the `name_sources.txt` line):

* **strings** (`file-literal` for a `__FILE__` assert literal, `debug-string` for the rest): the object *is* its text, named
  `s<Module><Words><Role>` where the role is read from the call that takes it (`TaskName` of `kwlnTaskCreate`, `SourceFile` of
  `K_Assert`, `Path`, `Fmt`, `TexName`); a string only one unit reads is a literal instead (`tools/lit_inline.py`);
* **descriptors with a key**: `NmNodeDesc` records carry their node key (`"LOAD"`, `"BUY"`) at +0x14, which names them;
* **a pointer into a loaded blob**: `datParseItemTblFile` parses the table blob and stores one pointer per table; each pointer is
  named by the records its readers index (`gDatWeaponRecords` for ids 0..999, ...), typed by the record struct, and every reader
  subscripts it. The row size the parser steps by is the struct's size;
* **a global every user treats as one field**: the four field fog base colour bytes are separate objects 4 bytes apart (like the
  registered `gFogRed`..), not one struct.

`tools/dead_decls.py` drops the declarations a unit never uses (`extern u32 DAT_007ce5d8;`, tentative definitions): they name
nothing. `tools/float_inline.py` and `tools/lit_inline.py` turn pooled floats and strings into literals.

### Raw views of a typed object are not a second name

Several placeholders were views of an object the headers already model: `D_007FD6C8 + pcId * 0x364 + equipmentIdx * 0x14` is
`gPcs[pcId - 0x100].altEquipments[equipmentIdx].id` (the constants fold to the same address; `D_008339A4` is
`gPcs[pcId].equipments`), `DAT_00836212 + 0x57a` is `gGlobalWork.heroEquip.equipmentsIdx`, `DAT_00836200[0x4528 + i]` is
`gGlobalWork.unk_4528[i]`. Rewrite each as the member, keep every access width, and verify: most stay MATCH. The cases that do
not are demoted with a `Residual:` comment that says what retail does (a folded address constant, a struct overlay whose first
member is 0x5a7 bytes) and why the honest form cannot reach it; the raw spelling is never the committed body.

A negative addend (`gPcs[pcId - 0x100]` folds to base - 0x36280) made the data-base vote of `tools/build.py` and
`tools/link_report.py` read a second base for the section: the vote wraps modulo 2**32 now.

## Truth check: names the retail binary contradicts

`python tools/name_truth.py` (also run by `python tools/name_audit.py --gate`, so by `ninja names` and every gate)
asks the question the provenance classes do not: does anything in the retail executable say the name is wrong? It
reads the retail ELF (`P3_RETAIL_ELF`, the file `verify.py` compares against) through `tools/retail_evidence.py`,
which lists for each of the 14,050 function windows the strings it takes the address of, the functions it calls and
the function addresses it passes as arguments (a task's update/destroy callback is the 4th/5th argument of
`kwlnTaskCreate`). Nothing is renamed; findings are listed per check:

| check | finds | count |
| --- | --- | ---: |
| `unit` | the name starts with the stem of one retail assert-file literal (`bpTex...` = `bp_tex.c`) but the function sits in the code of another unit (its own `__FILE__` literal, or the range between two functions of the same literal): `bpTexIsReady` inside the `sfl_card.c` code, `fclCombine003cf160` inside `fclBankManager.c` | 0 |
| `outlier` | the name claims the module of another source file and is one of at most three such names in a file of an unrelated module (`frFontDrawListDefault`, `btlCameraResetToDefault` inside `mdlEffect.c`); our source files are our own split, so this is a pointer to look at | 11 |
| `role` | a `...Create/Update/Destroy...Task` name the way retail registers it contradicts (an Update registered as the destroy callback, a `Create...Task` that creates no task) | 1 |
| `p4-body` | a name equal to a Persona 4 map name whose P3 body is below 60% instruction-skeleton similarity to the P4 function | 0 |
| `p4-weak` | a `p4-twin` line whose twin is 24 bytes of code or less | 1 |
| `reason` | an `inferred` line with no reason, a `forwards to X` / `calls X` reason, or the explicit "no function-level reason recorded" | 2 |
| `witness` | a `debug-string` / `file-literal` function line whose cited text the function does not reference | 1 |

(The counts are those of the baseline after the boundary-1 lane (docs/notes/recovery-inventory-52.md): 132 findings when the check was added, 77 at gate 556, 16 now. A `unit` finding is resolved by renaming the function to the prefix of the unit its code lies in, or by moving the code into the source file of that unit; both were done for all 42 that stood at gate 556. The 11 `outlier` lines left have no retail anchor that could place the code elsewhere: see the notes.)

The findings that existed when the check was added are in `config/name_truth_baseline.txt` (`check name addr`). It is
a debt list, not an approval: a finding that is not on it fails the gate (so a new bad name, or a rename that keeps the
contradiction, cannot land), and a line whose finding is gone is reported and removed with `name_truth.py --prune-stale`.
A `provisional` name (above) is read like an `inferred` one by every check. The Persona 4 checks (`p4-*`) need the P4 checkout and are skipped, with a note, when it is absent. Measured against
the 62 names of namerev1's wrong-name list that still exist, the checks flag 31 (30 of them the one `bpTex` cluster):
they find prefix-versus-unit contradictions, not wrong verbs or inverted flags (`Vpad_*`, `H_Pad_Rw*`, the camera
state names, `btlFormationGetIndex` are not caught).

Findings accepted in writing (round 5, r5srev) keep their baseline line: the module word of a name that follows its source file's own family is a
boundary decision, not a per-name fix. `btlVoice.c` holds the voice selectors AND the PerEfect0 / PerEfect1 / PerEfect2, MixRaid and EscEfect movie
packets under one module word (173 marked functions, the file's own split; no retail literal names it): `btlVoiceUpdatePerEfect2Packet` has the
ledger row `right medium` and would be one of about 30 packet names if the owner wants another module word. Likewise `btlActionFindByCharIdAndStatus` /
`btlAICommandAnySideUnitMatches` (the `btlCond_*` block `002c0e30..002c2b20` has no retail anchor in `btlAICommand.c`) and `effMiscMatrixToQuatVU`
(the family name of the `effMisc*VU` helpers; `mdlEffect.c` is a unity of several retail units) are kept.

## What is not evidence

* A *look-alike* name ("the body looks like the P4 function") is not `p4-twin`;
  the twin pair must exist in `build/grandfathered_twins.json`.
* A P4 twin whose own name is a placeholder names nothing. A twin is identical *code*; it does not prove that the P4
  name is right, nor that P3 calls it the same (`mtSceneSetResourcePaused` is our `MT_Scene_SetResPaused`, and the
  P3 callers read like the P4 name).
* A shared file name is not a name: `file-literal` only applies when the literal's stem **is** the identifier
  (`H_Malloc` in `h_malloc.c`). The assert literal that starts a longer name (`sfl_card.c` for `sflCardFindFreeNode`)
  is a `unit witnessed` note, not a class: it fixes the unit the code is in, and says nothing about the rest of the
  name (the unit check above is the reverse test of it).
* A name's *spelling* is not a witness: `RwMatrixTranslate` is a RenderWare name, but that this address is that
  function is the upstream map's claim (recorded `SDK-named, binding from the map`), unless a retail string or the
  vendor source tree says it.
* The `FUN_<addr>` / `func_<addr>` / `DAT_<addr>` / `PTR_…_<addr>` shapes and their
  derived spellings (`_abs`, `_f32`, `_y3`, `_reordered`, `_typed`) are placeholders;
  they are not listed, and renaming one to a placeholder is not a name.
* A module-plus-address name (`brRes00233970`) claims a module and nothing else.
* A `provisional` name is not a finding of anything: it is a reviewer's best reading with its doubt written down. Its `why` is a reason like an
  `inferred` one; what is doubtful and what is missing are the other two parts, and nothing else (a count of callers, a look-alike) turns it into a
  normal name: only a promotion does.
* `inferred` does not mean "unknown": the name is real C, it just has no external
  witness. Each one needs a one-line reason (`inferred: <behaviour>`) before it is
  treated as settled; a blank reason is a review item, not a claim. "Forwards to X" and
  "no function-level reason recorded" are not reasons.

## Reviewed names: `config/name_reviewed.txt`

`config/name_reviewed.txt` (`name addr verdict confidence lane`) is the ledger of names a reviewer judged against the code, the callers and
the retail evidence (verdict `right` / `partly` / `wrong` / `unverifiable`). `tools/readability.py` counts an `upstream-map` name as
unreviewed until the ledger says `right`, and counts a name the ledger calls `wrong` or `partly` until it is renamed (`prov_known_wrong`); the verdict
`provisional` (confidence `medium`) marks a reviewed MEDIUM name applied as a provisional one (above), and a promotion appends `right high`;
[readability.md](readability.md) has the totals. The honesty-1 audit seeded it (140 sampled names) with namerev1's contradicted names
that are still in the tree (39); a review lane appends its verdicts.

## Review tools

Two helpers exist for the `inferred` block, because a reason has to come from the
body and reading whole files is slow:

```sh
python tools/name_digest.py src/h_cdvd.c               # every inferred name in a file
python tools/name_digest.py --prefix H_Cdvd_           # by name prefix
python tools/name_digest.py src/Event/mt_evtMenu.c --matched build/verify.json
python tools/name_reasons.py build/reasons.json        # write `inferred: <reason>`
python tools/name_reasons.py build/reasons.json --check
```

`name_digest` prints the address, signature, callees, string literals and the first
body lines of each name. `--matched` keeps only the functions a `verify.py` report
says are MATCH, which is where a review should start: their behaviour is confirmed
by the bytes.

`name_reasons` takes `{name: "reason"}` and rewrites the line to
`name <addr> inferred inferred: <reason>`, but only when the source is `inferred`
**and** the evidence column is empty — a written reason is never overwritten, and a
name that is missing or no longer `inferred` is reported instead of guessed at.
`--check` prints what would change. `--refresh-class` upgrades an existing
`inferred` line when the name has a stronger class now (for example once a vendor
family is recognised), keeping every hand-written reason for names that stay
`inferred`.

Write one file's reasons per commit so a reviewer can diff the module.

### Review dossiers and verdict rows (`tools/review_dossier.py`)

The upstream-map names nobody has reviewed (`prov_upstream_unreviewed`) and the names a review found wrong (`prov_known_wrong`) are settled by
a reviewer's verdict row in `config/name_reviewed.txt`. `tools/review_dossier.py` collects what the verdict rests on and writes the rows:

```sh
python tools/review_dossier.py list    --set upstream-unreviewed                      # counts per group and file
python tools/review_dossier.py list    --set upstream-unreviewed --group field --template --lane r5u1 > verdicts.tsv
python tools/review_dossier.py show    --set known-wrong                              # the dossiers (add --body 30, --format md|json)
python tools/review_dossier.py show    --set upstream-unreviewed --group battle --split 2/3 --no-prior
python tools/review_dossier.py verdict verdicts.tsv --dry-run                         # validate, print the rows
python tools/review_dossier.py verdict verdicts.tsv --plan-out plan.json              # append the rows, write rename.py entries
```

A dossier per name: registry class and evidence, every ledger row, the signature and header comment, callees and callers with their class and
verdict (source references; with the retail ELF also the callers the retail bytes show and the task callbacks it registers), the C and
retail strings, the struct fields and globals the body names, the first lines of the body, the Persona 4 twin pair(s) of
`build/grandfathered_twins.json` (P4 name in the map and in the definition, whether the pair is one-to-one, whether the P4 name shares a
word with ours, the P4 C body), the function-run profiles of every `profile.tsv` under <worktree> (routes, flips, calls, class,
best context; a name in none of them "never ran", a lower bound because a static helper inlined into its caller has no counter), a table of
where each word of the name is witnessed (unit file, callee, caller, string, field, P4 name; `NOT WITNESSED` is a prompt, not a finding),
the neighbouring names of the same file and, last, the rows of the earlier proposals and reviews that cite the address (`--no-prior` hides
them so the reviewer forms his own reading first). Everything is a lookup: the dossier lists what a reviewer can cite and never says right
or wrong. The P4 checkout is `P3_P4_ROOT`, the retail ELF `P3_RETAIL_ELF`, the twin map `--twins`; a missing one shows as "not available".

`verdict` reads a TSV (`name verdict confidence lane [new] [evidence] [why] [unsure] [missing]`, header optional) and appends
`name addr verdict confidence lane [-> new (evidence)]` rows. It refuses an unknown or placeholder name, a verdict outside
`right/partly/wrong/unverifiable`, a confidence outside `high/medium/low`, `right` with `low` (that is `unverifiable`), a verdict on a
`provisional` name (promote or rename it with tools/provisional.py / tools/rename.py), a missing or short evidence statement, and a repeated
name; a row that repeats the last ledger row is skipped. `--plan-out` turns a `wrong`/`partly` row with a `new` name into a `tools/rename.py`
plan entry (HIGH: class inferred, reason = the evidence; MEDIUM: class provisional with the `why` / `unsure` / `missing` columns) and checks it
with `rename.load_plan`. A `wrong` row keeps its name in `prov_known_wrong` until the rename lands; a `right` row takes an upstream-map name
off `prov_upstream_unreviewed`. Parallel reviewers each keep their own verdict TSV: one run of `verdict` per TSV on the merged tree (or the
ledger tails merged by hand) avoids a conflict in the append-only ledger.

## Workflow

1. `python tools/name_audit.py --write` after adding or renaming functions, so the new
   names get a line (mechanically classified, otherwise `inferred` with a blank reason).
2. Fill in the blank reasons for the `inferred` entries you touched:
   `name addr inferred inferred: <behaviour that supports the name>`.
3. `python tools/name_audit.py --gate` — must pass.
3a. After a rename, `python tools/stale_names.py --check` (`ninja stalenames`): it fails while the old spelling is still written in a
   doc, a data-table template, a tool docstring or a comment. Respell the prose; `--mine <mined-through> --write` records the lane's
   renames in `config/rename_history.tsv`.
4. If a better witness appears later (a P4 twin is found, the upstream map gains the
   name), edit that line's `source` and `evidence` by hand; `--write` never overwrites
   an existing line, so hand edits survive.

## Current state

At gate-541 (5,431 lines of `config/name_sources.txt`, after the honesty pass; the first version of this file
had 3,453 names, 1,844 externally sourced):

| class | names | what the witness is |
| --- | ---: | --- |
| `inferred` | 2908 | our description; 45 reasons are not evidence (truth check `reason`) |
| `provisional` | 0 at gate 569 (the class is new) | a reviewed MEDIUM function or data name applied for readability: why / unsure / missing, a `// Provisional name:` tag, a ledger row (fields: `config/field_sources.txt`) |
| `upstream-map` | 1536 | the upstream decomp's map; 361 carry `unit witnessed: assert <file>`, 74 `SDK-named, binding from the map` |
| `sdk` | 729 | vendor symbol (family prefix, vendor tables, the vendor source tree) |
| `p4-twin` | 93 | the P4 twin with identical masked bytes carries the name |
| `debug-string` | 110 | a retail string holds the whole name (data objects that are such a string included) |
| `file-literal` | 55 | the assert file is the name (2 functions) or the object is the literal (53 data lines) |

Only `debug-string` and `file-literal` (165 lines, 3% of the names) are retail witnesses of the whole identifier.
The upstream map was called `retail-symbol` before; 1,506 lines moved: 1,503 stay `upstream-map`, 2 became
`debug-string` (`itfMesMngInitialize`, `itfMesMngChangeWindowType`) and 1 `file-literal` (`scrTraceCode`), and 55
`file-literal` function lines whose assert file only started the name moved to the class they really have.

### How often a recorded name is wrong

A stratified random sample of the function names that carry a function-level claim (module-plus-address names,
placeholders, data and aliases are outside the frame: 2058 `inferred`, 1050 `upstream-map`, 92 `p4-twin`), 60 / 60 / 20
names, seed 20261206, each judged against the C body, callers and callees, the retail strings, the runtime profile and
the P4 twin (<worktree>, the lane notes `docs/notes/recovery-inventory-37.md`):

| class | sample | right | partly | wrong | unverifiable | wrong rate (95% Wilson) | wrong or partly |
| --- | ---: | ---: | ---: | ---: | ---: | --- | --- |
| `inferred` | 60 | 55 | 3 | 1 | 1 | 1/59 = 1.7% (0.3-9.0%) | 4/59 = 6.8% (2.7-16.2%) |
| `upstream-map` | 60 | 60 | 0 | 0 | 0 | 0/60 = 0% (0-6.0%) | 0/60 (0-6.0%) |
| `p4-twin` | 20 | 16 | 2 | 1 | 1 | 1/19 = 5.3% (0.9-24.6%) | 3/19 = 15.8% (5.5-37.6%) |

Weighted by the three populations: about 1.2% of the claim-bearing function names are wrong and about 4.8% wrong or
partly wrong. "Right" means no evidence contradicts it, not that it is proven (see the audit's confidence column).
These are floors for the unreviewed regions: namerev1's targeted review found 92 wrong rows (9 from the upstream map,
50 `inferred`, 5 P4 twins, 28 unclassified camera names) in the modules it read, 62 of them still unfixed.

## Game ids: the enums of `include/GameIds/`

Functions and globals have provenance lines (above); the *values* the game passes around (skill, persona, item, enemy, element,
status, state, calendar and field ids) are named by enumerators and `#define` sets instead of bare numbers. The names come
from the retail data, and the generated headers hold identifiers only:

| header | enum / macros | what names it |
| --- | --- | --- |
| `skillIds.h` | `SkillId` (`SKILL_AGI`, `SKILL_FIRE_BOOST`, ..., `SKILL_ACTIVE_COUNT` = 0x1d0, `SKILL_COUNT` = 0x270) | 624 rows of the skill name block of `BATTLE/MSG.TBL` (BTL.CVM): the table `gSkillNameTable` points into |
| `personaIds.h` | `PersonaId` (`PERSONA_ORPHEUS`, ..., `PERSONA_PARTY_FIRST`) | the persona name block (256 rows, `gDatPersonaNames`) |
| `charIds.h` | `CharId` (`CHAR_ELIZABETH`, `CHAR_CHARIOT`, ...) | the character name block (336 rows, `gDatCharNames`): enemy and boss ids, the index of `gBtlEnemyDataTable` |
| `arcanaIds.h` | `ArcanaId` | the arcana block (32 rows); replaces a hand enum that skipped Temperance and Devil |
| `itemIds.h` | `ItemId` (`WEAPON_*` 0.., `ARMOR_*` 1000.., `BOOTS_*` 2000.., `ACCESSORY_*` 3000.., `ITEM_*` 4000.., `KEYITEM_*` 5000..) | the six item name tables of `g_data.c`; `*_FIRST` / `*_END` / `*_COUNT` mark the ranges |
| `aiConditionIds.h` | `BtlAiConditionId` (`BTLAI_COND_MYHP`, ...) | the 72-record AI condition table of the executable (0x006971b0), the record's own name |
| `elementIds.h` | `ElementId`, `ELEMENT_MASK_*`, `AFFINITY_*` | read from retail code and data: the passive-skill order (Resist/Null/Repel/Absorb per element), Masakados' exception (Almighty), the skill table's attribute column; the affinity flags take the AI condition names (MYMUKOU, MYHANSYA, MYKYUSYU, MYWEAK) |
| `hitIds.h` | `BTL_HIT_OUTCOME_*`, `BTL_HIT_KIND_*` | the values `FUN_00309490` / `FUN_0030a740` return (btlAction.h documents them) |
| `equipEffectIds.h` | `EquipEffectId` | the equipment effects the battle code gives away: HP/SP up (`datCalcGetMaxHp` multiplies the count by the amount) and the skill stand-ins (`datCalcHasSkill(..) || effect`) |
| `btlSkillData.h` | `BtlSkillCost`, `BtlSkillType`, `BtlSkillDamageClass`, `BtlSkillEffect` | the retail skill table's columns and the switch of `FUN_00303130` (All-Out = effect kind 0x10) |
| `btlCommandIds.h` | `BtlCommandId` (`BTL_COMMAND_ATTACK`, `_SKILL`, `_ITEM`, `_WAIT_08`, ...) | `gBtlCommandNames` (0x00696dcc), the table `btlEffectUpdateCommandNameMessagePacket` indexes with `BtlTarget::commandId`; the three "Wait" and two "Escape" rows keep the plain name on the first and carry their id after |
| `aiPickIds.h` | `BtlAiPickId` (`BTLAI_PICK_HPMIN`, `_MYAI`, ...) | the 37 rows of the AI pick table (0x006975e0, `gBtlAiPickTable`): the packed AI word is `pick << 24 \| value` |
| `aiActionWords.h` | `BtlAiActionWord` (`BTLAI_ACTION_ATTACK` 0x8000, `_ESCAPE`, `_WAIT`, `_SUMMON` 0x1000 \| id ...) | what `btlAICommandSetCommandFromWord` does with each AI action word (it stores the `BtlCommandId` of the suffix); hand-written from that function |
| `encountIds.h` | `BtlEncountId` (`BTLENCOUNT_PRIESTESS` .. `_EREBUS`, `_TARTARUS_TUTORIAL_1..4`, `_REAPER`) | rows of `BATTLE/ENCOUNT_F.TBL` named by their enemies (`MSG.TBL`); only the encounters the code tests by id; the four tutorial fights by `k_event.c` (flags 0xdf6..0xdf9) |
| (`scrCommandIds.h`) | `ScrCommandId` (`SCR_CMD_MSG`, ..., `SCR_CMD_COUNT` = 502) | **not committed.** `gen_game_ids.py --script-funcs FILE` writes it from the community's names for the 502 rows of `gScrCmdTable` (Atlus-Script-Tools, `Persona3FES/Functions.json`; the repository is GPL-3.0 and this tree is CC0, so the header is in `.gitignore` until the licence is decided). The C code only indexes the table with the id the bytecode carries, so there is no site to name |
| `socialLinkIds.h` | `PlayerSocialLink` (`SOCIAL_LINK_SEES` .. `_NYX_TEAM`, `SOCIAL_LINK_COUNT` = 30) | the community id table (Amicitia wiki `Persona_3/Social_Links`); the blank rows 2, 3, 15 and 20 named by the executable's own arcana table (`gDatSocialLinkArcana`: Priestess, Empress, Justice, Strength) |
| `equipEffectIds.h` | `EquipEffectId` (`EQUIP_EFFECT_HP_UP_10`, `_STRONG_VS_MAGICIAN`, `_RESIST_FIRE_LOW`, ... 189 ids) | the labelled messages `addeffect_NNN` of `datAddEffectHelp.bmd` (DATA.CVM `HELP/DATMSG.PAK`): the message index is the effect id, and the battle code's families (x1.25 / 1.5 / 1.75 against an enemy arcana, the resist and evade tiers by element) match the text row for row |

Game flags are not an enum: `include/g_flags.h` carries one `FLG_*` macro per named flag with its (word, bit) in `gGlobalWork.flags`.
A flag is named only when FES's own code shows what it means (the code that sets or tests it, what it gates, the transition that
sets it, its date window); the community's Persona 3 Portable flag table (Amicitia wiki) is a different build and counts only as a
hint beside that evidence. The evidence of every name added by `enums-2` is `notes/enums-2-flags.tsv`.

`python tools/gen_game_ids.py` regenerates the generated headers (skill, persona, character, arcana, item, AI condition, command, AI pick,
encounter, equipment effect, and with `--script-funcs FILE` the script command ids) (`--iso`, `P3_ISO`, or `--msg-tbl` / `--elf` / `--encount-tbl` / `--datmsg-pak`
for files already extracted; `--check` compares with the tree). A row with no text of its own (`0x008`, `0C2`, `blank`, Shift-JIS) is named by its id (`SKILL_008`); the first row of a
repeated text keeps the plain name and later rows add their id (`SKILL_MARAGIDYNE` = 6, `SKILL_MARAGIDYNE_050`). Names are
checked against the community tables (Amicitia wiki `Persona_3/Skills`: ids 0x000-0x26F, passives from 0x1D0, Summer Dream 0x115).

`python tools/enum_sites.py` replaces literals by these names. A *site class* is a rule with its evidence (a callee parameter
named `skillId`, a member documented `See enum 'UnitGenus'`, a ladder of comparisons against 1000/2000/3000/4000/5000, the
rows of a table whose fields the struct names): the context authorizes the site, **never the value alone**. The substitution must preserve the value and
`tools/verify.py` over every function stays the check. A value with no real name (a placeholder row, `0` as "no id") stays a
number. What is *not* replaced is listed in the lane notes (`notes/recovery-inventory-41.md`, `notes/recovery-inventory-45.md`, `notes/recovery-inventory-51.md`).

### Unit-local ids (`enums-3`)

Some id spaces belong to one subsystem and have no retail name table to generate from; their headers are hand-written next to the code that
uses them, with the evidence in the comment of each name (and `notes/recovery-inventory-51.md` for the review): `include/Event/Fcl/fclCombineIds.h`
(the Velvet Room fusion screen: `FclCombineMessage` = record indices of `msg_combine.bmd`, `FclCombineSpread`, `FclCombineMenuEntry`,
`FclCombineNodeKind`, `FclPanelPhase`, the state words `FclCombineSpreadState` / `FclCombineState` and the `FCL_*` flag bits),
`include/datCalendar.h` (`CalendarTaskState`, `CalendarAigesState`), `include/datCalendarCondition.h` (`CalendarCondition`),
`include/Main/Social/sfl_ids.h` (Shuffle Time: `SflCardType`, `SflCardState`, `SflPanelMode`, `SflGroundMode`) and `include/comuSasoiData.h`
(`ComuEventKind`, `ComuEventState`). A state name says what the code does in that state; a state no path enters keeps a name that says so. Flag
macros of these units (`FLG_CLND_*`, `FLG_COMU_*`) follow the flag rule above (the code that sets or tests the flag shows the gate).

The fourth enums lane (`enums-4`, `notes/recovery-inventory-57.md`) added the same kind of header for the event player and the field: `include/Event/mt_evtIds.h`
(the event scene's `EvtNodeKind` = the 51 rows of the retail label table, `EvtUnitMode`, `EvtCustomEventKind`, the `EVT_FLAG_*` bits of `EvtEventWork::flags`,
`EvtPool`, the PM1 / PM2 / PM3 section codes, `EVT_CUT_FLAG_*`), `include/Event/mt_evtMenuIds.h` (the debug editor: `EvtMenuPage`, `EvtFieldKind` = the retail
column labels, `EvtEditWindow`, `EvtOffsetPart`), and next to the field code `FldDungeonFloorEffect` (`k_dungeon.h`), `FldEnemyKind` (`k_unit.h`),
`FldEncountKind` (`k_encount.h`), `FldScriptPhase` / `FldBattleEffect` / the `DUNGEON_CELL_*` bits (`k_field.h`), `FldEventType` (`k_event.h`), `FldCameraType`
(`k_fldCamera.h`), the `FLD_MAJOR_*_FIRST` / `_LAST` range ends (`k_majorIds.h`), the follower enums of `Yajima/y_misc_internal.h` (`YFollowerMode`,
`YFollowerReportProc`, `YFollowerAidKind`, `YFollowerDirection`, `FldPartySpread`, `FldPartyCombat`) and `MtSceneEaseMode` (`Scene/mt_scene.h`). Where a
retail table indexes the value (node kind labels, column labels, page tables, the EPL file names of the battle effects) the enumerator is that table's own
label; where only the code shows the meaning the name says what the code does with it and the confidence stays in the comment.

The fifth enums lane (`enums-5`, `notes/recovery-inventory-61.md`) covers the UI units of readability wave 5: the camp menu (`CampMenuPage` in `Camp/h_camp.h`: the 17 page ids of the
(target, current) transition table; `CampSystemRow`, `CampConfigRow`, `CampFrStatusCommand` next to their code, and the renamed states of `CampItemScreenState` /
`CampSystemMenuState`: the third Item tab is the Key Items, the System rows are Calendar / Quest / Fusion Spells / Old Documents / Config), the command-list manager and the
memory card window (`nmCmdListIds.h`: `NMCMD_FLAG_*` / `NMCMD_REQUEST_*`, `NmCmdListFadeState`, `NmCmdListUpdateResult`; `NmMesWindowState` in `nmMesWindow.h`; `McMessageId` in `mc.h` =
the 29 rows of `gMcMenuRows`, `McOperation` / `McMessageKind` / `MC_WIN_*` in `mc.c`), the opening and ending units (`OpRootMode` = the 19 modes of `opRootUpdateMode`,
`OpRootMenuItem`, `OPWAIT_*`, `OPMENU_*`, `OpLogoPhase`, `EdScroll*`, `EdSrMode`, `BrpSeqState` / `BRPSEQ_FLAG_*` / `BrpSeqReward` in `Main/OpEd/op_fade_mid.h`,
`DatPersonaLearnType` in `datPersonaTypes.h`) and the message window and font engine (`include/itfMesIds.h`: window types, the 15 `ItfPnlKind` frame kinds, the phase fields of
`ItfMes::flags` with their masks, the `ITF_MES_*` option bits, row / choice states, SET_MSG_VAR formats, club ids, farewell variants; `include/frFontIds.h`: the font state /
glyph / align flags, `FrFontEffect`, `FRFONT_TAG_TOKEN`, the wait tokens and the 74 message tag commands, named after the handlers the tree has or proposes for them: no list of
tag names from outside the tree was used). A flag word that is the OR of a few named bits is spelled as the OR (`FRFONT_STATE_END | FRFONT_STATE_NO_LABEL`); `&= ~0xff` over every bit
stays a mask.

The sixth enums lane (`enums-6`, `notes/recovery-inventory-64.md`) covers the engine units of readability wave 6: the memory card (`H_MemcardResult`, `H_MemcardIoResult`, `HMemcardSaveStep`,
`HMemcardFileKind` in `Kernel/h_memcard.h`; the step results are negative for errors, so `enum_sites.py` reads signed literals: a rule's `signed` option), the sound code
(`hsndIds.h`: `HsndBank` = the bank slot of the SE calls, `HsndChannelIndex`, `HsndBankSlotState`, `HsndStreamTaskState`), the async loader (`HSfdAsyncKind` / `HSfdAsyncState` in
`h_sfd_async.h`), the 44 movie ids (`HSfdId` in `h_sfdply.h`: the stem of each row's retail file name), the kernel task scheduler (`KwlnTaskScope`, `KWLN_PRIO_*`, the hold / gate
ranges in `kwlnTask.h`, `KWLN_FLAG_HOLD_DRAW_TASKS` in `kwln.h`), `HPadMainMode`, the unit-local GS / DMA ids of `h_malloc.c`, `RTFS_OPEN_*`, the model effect system
(`Graphics/Model/mdlEffectIds.h`: draw layers, the kinds and dispatch slots of `gEffectRecordCallbacks`, the battle EPL kinds, fade phases; `mdlManager.h`: the `MDL_FLAG_*` /
`MDLANIM_FLAG_*` / `MDLLOOKAT_FLAG_*` / `MDL_SHADOW_FLAG_*` bits, `MdlRmdChunk` = the chunk ids of `mdlStreamParseChunks`, `MdlWpnSlot`, `MdlHelperId`; `rw/rpmatfx.h`: the
RenderWare material effects) and the effect units (`GsTransition*` modes of the 664 `h_permixefcStartTransition` calls in `Camp/DrawTransition.h`, the party panel, Maestro cut-in and
PerEfect2 states, `Graphics/Effect/effAfterIds.h`: the after-image opcodes, pack kinds and ribbon layouts; `TmxPixelFormat` in `tmx.h`). The two effect lanes of wave 6 named the dispatch
slots of `gEffectRecordCallbacks` differently: the enum uses what the dispatchers do with each column (`SET_POSITION` / `SET_ORIENTATION`, `ADVANCE` / `UPDATE`, `RESET` for slot 7), and
the per-kind store functions keep their `...SetFirstQuad` / `...SetSecondQuad` names (they say where the value is stored, the slot says what the dispatcher hands over).

The seventh lane applies the reviewed round 2 selectors and flag words (see
[lane notes](notes/recovery-inventory-66.md)). Battle script command IDs in
`Script/scrCommonCommand.h` identify a reviewed subset independently from the
retail dispatch slots and their C wrappers, not from the uncommitted community
mnemonic table. A scanner rule for an indexed flag bank certifies both the flag
API argument and its bank-index expression (`arglit`), not the literal elsewhere
in the function. Fusion and shop loader phases deliberately use separate enums:
the values 4–6 are different assets in their respective schedules.

### Naming the magic numbers: dossier, rules without Python, accepted keys (round 5)

`python tools/readability.py` counts a literal where a name belongs per KEY (`F:Struct.field`, `A:callee:position`, `L:function:local`,
`G:global`, `C:callee`; at least 3 sites). Three tools turn those keys into names without hand-written Python:

1. **`python tools/magic_dossier.py`** (read only; `--help`) writes the dossier a proposer works from: the value histogram, the class and
   tier of the round 5 inventory (A = a modder needs it to read gameplay, B = a subsystem's internal states and flags, A again where the unit is
   gameplay code, C = layout / colour / timing / sprite indices: leave; both are heuristics that order the work), the peers (names already
   written at the key's other sites, and the existing enums or macro groups that name most of its values), the struct member's declaration with
   its comment or the callee's prototype, the sites with +-3 lines and the enclosing function, the callers, and a proposal skeleton in the
   `r2-*-enums.tsv` row format (`enum, key, constant, value, confidence, evidence, provisional_tag`: one row per value, per bit for a flag word;
   `todo` rows for the proposer, `existing` rows where the value already has a name). `--rule` adds a draft of the records below.
   `--list --tier A --class flag-mask --group battle` finds the keys of a lane; `--family BtlAction` selects every key of one struct, callee or function.
2. **`config/enum_rules.txt`** holds `family` and `rule` records that `tools/enum_sites.py` runs after its Python rules: a reviewed row
   becomes a family (the enum or macro group that now names the value: `enum: include/X.h Tag`, `defines: include/X.h PREFIX_`, or `values:`)
   and a rule (kind, selector, receiver / file / function guard, one line of evidence) with no Python edit. The format is described at the top of
   that file; every Python rule can be exported in it (`enum_sites.py --export-rules`, a test proves the round trip), so a rule is the same
   thing in either form. Try a draft before committing it with `--rule-file draft.txt --list RULE`. `--rules` lists both kinds.
3. **`python tools/enum_sites.py --check --rows reviewed.tsv [--raw census.json]`** says what is still unfinished: a reviewed (high / medium)
   row whose constant is not in a family's header, whose header value differs, whose family has no rule, or none that selects the row's own key (a family can be `declaration_only: yes`:
   script command ids no C site writes), or for which a rule would still rewrite a literal (`--apply RULE`); with the census file also a site of
   the row's own key that no rule selects. Exit status 1 until every row is done, so an apply lane's last step is a clean `--check` over its rows.
   The file itself is checked on every run (unknown attributes, bad regexes, unknown families, a TODO evidence, an unguarded rule: a warning).

The tools never decide a name: the HIGH bar (two independent kinds of evidence), MEDIUM as `Provisional name:` in the enumerator's comment and
the reviewer stay as in rounds 2 to 4. Whether a key's numbers need names at all is the owner's call: `config/magic_accepted.txt` (one
`KEY | reason | reviewer` line per key, shipped empty; `python tools/readability.py --accepted`) moves the listed keys' sites from the ratcheted `magic_site` / `magic_key`
to the informational `magic_accepted_site` / `magic_accepted_key` (docs/readability.md). The tier C keys are the candidates
(`magic_dossier.py --list --tier C --accept-lines REASON --reviewer WHO` prints ready lines). Lane notes: `notes/recovery-inventory-79.md`.

### The manifest: the reviewed artifact is executable (round 5 tooling, `tools/manifest*.py`)

Every lane used to write its own TSV dialect plus header prose and rule patches, and every apply lane re-typed them into plan JSONs, registry lines, ledger rows,
header edits and rule records. The MANIFEST (`*.manifest.jsonl`, one JSON row per line, versioned, sorted by id) is the reviewed artifact itself:

* **Row** (`tools/manifest.py` docstring is the spec): a stable identity per kind (`fn:<addr>`, `data:<addr>`, `field:<Struct>+0x<off>.<member>[@view]`,
  `enum:<family>|<key>|<value>|w<width>|<scope>`, `const:<header>#<NAME>`, `rule:` / `family:` / `accept:` / `verdict:`), `status`
  (`approved` | `held` | `numeric-candidate` | `blocked-MATCH` | `manual` | `superseded`), `action`, `confidence`, `base`, `token` (what the tree spells now),
  `final`, `evidence` (kind + location + text), `prov`, `why` / `unsure` / `missing`, `deps`, `sites` (the expected site set: count + SHA-256) and a `hold` reason for
  every status but `approved` (no silent skips).
* **Converters** (`tools/manifest_convert.py`): `r5erev-e1..e4.tsv` (four layouts), `R5-APPLY-e1/e2` (rule and family records copied verbatim from the rules
  files), `R5-APPLY-e3/e4` and the rules files, `R5-APPLY-s`, `R4-APPLY-*`, `runev-1` + `runevrev`, and the plan JSONs of the renamers. An unknown layout is an
  error naming its header. Every conversion prints a coverage line (each sheet row is the provenance of at least one manifest row). Ready manifests of the held
  rows: <worktree> (`r5-all.manifest.jsonl` = e1..e4 + s; `r4-*`, `runev1`).
* **Renderer** (`tools/manifest_render.py render M --root TREE [--census raw.json]`): builds in memory, from the FINAL `approved` rows, the header blocks (a new
  enumerator before a `_COUNT` terminator is refused when it would move a value; every existing value is proved unchanged), the rule / family blocks of
  `config/enum_rules.txt`, `magic_accepted.txt` and ledger lines, and the rename groups (one defining file per `rename.py` run, the data rows, one struct per
  `rename_fields.py` plan, rendered by the renamers' own `build()` on the same overlay: registries, tags, ledger, config re-keys). Preflight: identifier / macro
  collisions, duplicate owners, stale keys, orphan selectors, widths, encodings, changed site sets, missing evidence. The reconciliation proves `input rows =
  applied + individually explained non-applied`; `--what-if-held` previews MEDIUM policy holds (never writable); `--write --allow PATH...` writes everything in one transaction.
* **MEDIUM enum apply**: pass `--provisional-held` to `expect`, `render`, `check-rows` and `verify-sites` on the same reviewed subset. This includes the converter's MEDIUM policy holds, not LOW, manual notes or owner conflicts. The converter carries the reason as `why` or `evidence[].text`. A declaration uses its `const` row (or the typed row's family and optional `header` if no owner row exists). For a macro supply `macro: true`, the owning header and an existing macro prefix as the tag. An existing untagged name is not silently demoted. Use an existing enum or establish the reviewed header anchor first. Writes require a fresh `--census`, frozen nonempty coordinate hashes and explicit `site_refs` or reviewed selector records. Do not use `--allow-stale`. Review even a zero-result row before setting it aside. Re-run the exact before/after check after replacing the authorized literals; never infer that all matches of a rule are approved. See [rtools4 notes](notes/recovery-inventory-114.md).
* **Site sets** (`expect`, `verify-sites`): run `python tools/manifest_render.py expect M --census before.json --write` on the before tree, review the sets,
  then after application run `python tools/manifest_render.py verify-sites M --before before.json --after after.json --before-ref BASE --status approved manual`.
  Use raw censuses (`readability.py --raw`), not the thresholded dashboard. `BASE` defaults to the manifest base or HEAD. After source defaults to the working
  tree; use `--after-ref TIP` to replay committed trees. Supply the revisions that produced the two censuses. `--review-ref` (default: manifest base) is where
  explicit coordinates were recorded. A merge may shift an unchanged review line; a changed line requires review. No checkout is needed. `check-rows` writes
  `enum_sites.py --check --rows` input for simple identifiers; an `expression` is check-only, not an identifier to define.
* **Scope and hand edits**: `scope` is a file regex or `*`; converted rows also carry `scope_rules` (union of verbatim guarded selectors, replayed on the before
  source, including function, argument and receiver checks). Convert with the reviewed apply sheet or `--rule-file FILE`; the fallback is this tree's
  `config/enum_rules.txt`. e2 prose with no unique complete mapping is held with the original fields, not guessed. `site_refs: ["src/a.c:42:13", ...]` restricts
  a row to listed one-based byte coordinates of its typed key and value. A manual conversion needs them; `--status approved manual` checks it but does not make it
  renderable. Use `resolved_split: {"src/a.c:42:13": {"final": "NAME"}, ...}` for a per-position split; an explicit null final keeps that site numeric.
* **Proof boundary**: new hashes use positions (`sites.format: coordinates`). Existing ordinal hashes remain readable as before-tree checksums only. The verifier
  projects source tokens, checks the approved spelling even when the after AST has no record, and compares the other raw points including naming kind and enum hint.
  This is not a whole-source audit: edits outside both census sets (for example stores) still need separate review. It proves spelling, not definitions, C semantics
  or MATCH. See `notes/recovery-inventory-110.md` for replay commands and coverage.

**Transactional renamers.** `rename.py`, `rename_data.py` and `rename_fields.py` build every output in memory (`tools/txn.py` overlay), `--dry-run` writes nothing (not
even the skip report), characters a file's encoding cannot hold are refused before the first write, the write is one transaction limited to an explicit path
allowlist, and a failed gate restores EXACTLY the files the run wrote from the bytes it read (no `git checkout`, no directory-wide restore: unrelated edits and the
lane's uncommitted work survive). `config/proto_names_baseline.txt` is re-keyed in its function column and re-sorted by a rename.

**Ratchet identity** (`tools/magic_owner.py`, `config/readability_identities.txt`, docs/readability.md): one key-owner rule shared by `readability.py` and
`magic_dossier.py`, persisted, with per-object conversion credits. Lane notes: `notes/recovery-inventory-87.md`. A key never carries the path of the host that made it:
the fields of a record with no tag are keyed by where the record sits in its NAMED struct, never by a line: `F:YUnitWork::(anonymous:1).unitIndex` is the
first member-less anonymous record of `YUnitWork`, `F:EvtCameraMenuSelection::(anonymous:fields).moveType` the record that is the type of member `fields`,
`F:BtlCamera::(anonymous:2/1).subState` the first one inside the second (`readability.Walker.anon_label`; an ordinal changes only when an anonymous member is
inserted before it, a line shift no longer renames anything). The older line spelling `(anonymous at include/Yajima/y_misc_internal.h:295:5)` (repo-relative,
forward slashes; `magic_owner.portable_spelling`) is still read from old manifests and census files. A field key is split at its LAST dot
(`magic_owner.split_field_key`), its struct is the named record before `::(` (`named_owner`), and a persisted identity that names a host fails
`readability.py --gate` (`notes/recovery-inventory-88.md`, `notes/recovery-inventory-122.md`). When a derivation change moves a key's declared owner the gate warns
"owner drift"; `readability.py --move-owners KEY...` moves exactly the named keys with a proof (identity row and the baseline `magic_key` rows of the two units and areas).

**Ratchet correction** (the only way a baseline count may rise): a baseline may rise only in a separate "ratchet correction" commit that reverts a reviewed-WRONG conversion to its literal, site for site: it raises exactly the `magic_key` / `magic_site` rows and identities those sites carry (each site listed in the commit message, nothing else rising, the lane's totals still falling) and carries no other change (`notes/recovery-inventory-99.md`).


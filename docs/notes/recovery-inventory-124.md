# Recovery inventory 124: Walk 4: follow the operand across files

Base:, `3006ec7f87`. [Guide](../modder-joins.md) · [Generated index](../data/modder-joins.tsv) · [Checksums](../data/modder-joins-summary.tsv). `80819859` adds the guide, generator, tests and generated metadata; `ea3756b7` connects the readers and data-table templates. Review and apply on Dec 12, 2026, 10:37–11:21 EST.

Read the eight source slices before the proposed fixes. Cross-checked against the US disc using separate ISO/CVM, BF and record readers, then exercised the repository generator against the disc. **4 accepted, 4 edited, none held.** These are static worked examples, not playthroughs. No run observations, forced states or assumptions about visit frequency. No script or asset patches.

| Example | Review | What to follow | Generated rows |
|---|---|---|---:|
| 1A | Accept | COMU rank prompt → PM2 choice → cut slot → specific PM1 pages and award tag; progress and COMM 234 are separate | 26 |
| 1B | Accept | Gift slot → reaction and jump, then two possible message banks; not a direct award | 14 |
| 2A | Edit | Two views of one pickup row. COMM 361 reads the model bit, not the object's active word. COMM 232 reports success even in the special non-stock branch | 5 |
| 3A | Edit | Separate Journey title, date gate, stairs and terminal selection. Include the absolute-floor check on the music fade path | 24 |
| 3B | Accept | Map initialization is not the hit procedure. Follow the positive prerequisite, encounter, death wait, flag writes, save chunk and return | 22 |
| 3C | Accept | Add versus select; the static pair index, not the visible row, determines the destination procedure. Compare two landings | 72 |
| 7A | Edit | Chosen-row actions run before the normal cursor publication. An invalid handle can finish without publishing. Limit the negative finding to the audited replies | 13 |
| 8A | Edit | Both #16 occurrences, wrapper CALLs, first threshold and fallback. Separate the stored-HP comparison from absolute HP ranking | 64 |

`tools/gen_modder_joins.py --check` checks the committed metadata offline. `P3_RETAIL_ELF` adds the executable checks. With `--iso` it recomputes all 240 rows and both TSV digests, including the private one. Only `--iso ... --details` writes decoded values to ignored `build/bindings/modder-joins.tsv`. The public output admits identifiers, coordinates, record counts and digests only. No message text, raw asset dumps or hand-edited index rows. The data-tables generator now validates links to the guide's headings. C/header edits were line-for-line comments only; no marker or source link moved.

## Gates

- Full `verify.py` versus the baseline report: **14,049 identical (file, address, status) tuples** after normalizing separators. 10,247 MATCH, 3,800 NONMATCHING, 2 STUB; first-party 8,238 MATCH and 7 NONMATCHING. Relocations: zero wrong call targets.
- `configure.py --force-split` and `ninja -j4`: loadable `9203646d9aa48ff24eb4ba4b328b02df468a9483` and SLUS `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb` both OK. Link report unchanged: 258 eligible units, 9,396 functions from C, 3,797 from retail, same three library link demotions. Progress snapshot and README check passed.
- Readability gate passed at area/total level with existing unit warnings. No ratchet change. Name audit and duplicate gate passed; optional P4 checkout comparisons unavailable on this host. Protonames: 451 baseline disagreements, 0 new, 0 copyable. Plausibility including argument casts, defuse, returns, protos and lint passed. Literal audit: 0 mismatches; 367 data tables compared, 0 problems.
- Existing data-page and binding checks passed. New tests: 8 passed with disc and ELF; 6 passed, 2 retail-only skips without. Full pytest with retail inputs: 1,729 passed, 4 skipped, 16 subtests passed. EOL check passed.

## Orpheus references and limitations

No C identifier, prototype, layout, alias, enum, name registry or provisional status changed. No old names to migrate. The guide describes paths and operands, not guarantees about interaction availability, successful awards, victory or save compatibility. A runtime test should compare alternate answers, previously visited versus new floors, re-entry after saving and both sides of the AI threshold on equivalent saves.

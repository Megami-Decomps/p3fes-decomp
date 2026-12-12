# Recovery inventory 88: rtools3fix: readability key identities independent of the host ( stopped)

epyc scratch `~/p3decomp/rt3fix`), from `p3fes-complete` `59629cf09a` ( + the merge of a work branch). No `src/` or `include/` line changes. Nothing is merged or published by this batch.

## The defect

`ninja readability` stopped on the PC: 4 magic keys (26 sites) were "not in the baseline". The keys are fields of anonymous / unnamed records, which libclang spells by WHERE they are written, with the absolute path of the header as the host opened it:

| host | spelling of one record |
| --- | --- |
| PC (Windows) | `F:YUnitWork::(anonymous at <local checkout>:295:5).unitIndex` |
| CI image on epyc (`podman -v tree:/work`), where rtools3 ran its migration | `F:YUnitWork::(anonymous at /work/include/Yajima/y_misc_internal.h:295:5).unitIndex` |

`config/readability_identities.txt` (the persisted key owners, written by rtools3's `--migrate-owners` on epyc) therefore held the `/work/...` spelling of 8 keys; on the PC every one of them was a "new key" (the gate log showed 4 of them; run on a clean checkout of `59629cf09a` the gate lists all 8: BtlAction 5 sites, BtlCamera 20, EvtNode 3, EvtPayloadKindUnit 3, FclCmbEffKey 10, PscModel 3, YNpcThinkWork 4, YUnitWork 9). `config/readability_baseline.json` holds only counts per area / unit (no key text): nothing to convert there.

## The fix

* `tools/magic_owner.py`: `portable_spelling(text, root=None)` rewrites every `(anonymous at <path>:L:C)` / `(unnamed at ...)` (also the `anonymous struct|union|enum` kind words of newer libclang, and nested ones) with a repo-relative, forward-slash path; `portable_path` strips, in order, the checkout root (drive letter without case, either slash), the image's `/work`, and for a path of another checkout the leftmost `include/` or `src/` component from which a file of this tree starts (a vendor header keeps its own inner `include/`). `host_problem(text)` names an absolute path, a backslash, a drive letter in an identity. `parse` reports a persisted identity or owner that names a host (so `--gate` fails on it, with the repo-relative spelling to use). `portable_ids` is the conversion of a persisted file.
* `tools/readability.py`: `portable_spelling` is applied where a key or type name is BUILT (`ekey` F: owner, `record_ptr_name`, the untyped-view declaration type) and, as a catch-all, to every census that is read (`portable_raw` in `load_raw`) or aggregated (`aggregate`), so a census cache made by the old tool, on another host, or by hand reads like one made now.
* `tools/magic_dossier.py`: `build_keys` normalises its census the same way (it takes the census from `load_census`, which already does; the call covers a caller that passes records).
* `config/readability_identities.txt`: the 8 keys converted once (<worktree>, proof below).
* The census cache stamp does not embed a path (sources are hashed as repo-relative POSIX paths and their bytes; `clang_args` are fixed options). It does include the libclang library SIZE, which differs between the Windows and the Linux binaries: a census cache still does not cross hosts without `--allow-stale`. That is deliberate (a swapped library) and unchanged; the CENSUS ITSELF is now identical on both hosts (below).
* Scan of the other persisted text: `config/*` (registries, `field_sources.txt`, `name_sources.txt`, `magic_accepted.txt`, `enum_rules.txt`, the baseline) holds no host path in any key, owner or identity; the only hits are prose in comment lines and in `name_sources.txt` evidence text citing the batch's own evidence files (<worktree>, <worktree>), which key nothing. `test_no_persisted_key_file_names_a_host` keeps it so.

## Proof

**The conversion changes only the spelling** (<worktree>): the file parses to 2,638 identity lines in canonical form (re-dumping gives the committed bytes); 8 lines convert (`/work/include/...` -> `include/...`); 2,638 lines after; per-category line counts equal; per-category count sums equal; the multiset of (category, identity with the host path removed, owner, count) equal; 8 lines differ in the file (`git diff`: 8 + / 8 -), counts and owners untouched, no two identities merged (that would raise). Baseline JSON: untouched (no key text).

**The census is the same census**, host-independent. Site multiset (`site_multiset_hash`: 18,590 literal + 17,275 named sites, file / line / column / key / context / value), all 98,171 records of the 25 categories:

| census | sha256 as saved | after `portable_raw` |
| --- | --- | --- |
| old tool, PC, clean `59629cf09a` (`raw_old_win.json`) | `17b6f7da0cefd52c` | `d4ed080bcb54b8bf` |
| old tool, epyc image (`raw_old_lx.json`) | `da6c5adcb346243c` (= the migration proof of rtools3) | `d4ed080bcb54b8bf` |
| new tool, PC (`raw_new_win.json`) | `d4ed080bcb54b8bf` | `d4ed080bcb54b8bf` |
| new tool, epyc image (`raw_new_lx.json`) | `d4ed080bcb54b8bf` | `d4ed080bcb54b8bf` |

All four are identical in every category after normalising, and the two new ones are identical as saved. The aggregates of old (PC) and new (PC) agree in totals, tree stats, sites (65 site lines carry a key with the path) and identities after normalising the old one; the new PC and new epyc aggregates are equal in totals, sites, identities and tree stats. Totals: magic_key 1,227 (1,222 persisted identities), magic_site 16,041, unchanged.

**Gates** (tip `1678f6ae00`; `verify.py` ran at `a23930373f`, which has the same `src/` and `include/`):

| gate | PC (Windows, libclang 18.1.1) | epyc (Linux, p3decomp-ci image) |
| --- | --- | --- |
| `python tools/readability.py --gate` (before: 8 keys not in the baseline) | rc 0, "no count above the baseline" | rc 0, "no count above the baseline" |
| `verify.py` full vs's `merged593.json` | not run (no toolchain on the PC) | 14,049 functions, **0 status differences, 0 `normalized_diff` differences**; first-party MATCH 8,238 of 8,245 |
| `reloc_audit --gate`, `name_audit --gate`, `name_dupes --gate`, `name_truth --gate` | - | rc 0 each |
| `ninja readability` (the gate's own command) | - | rc 0 (tip `1678f6ae00`) |
| `pytest tests` (tip) | 1,591 passed, 24 skipped, 12 subtests (3 min 41 s) | 1,617 passed, 4 skipped, 12 subtests (8 min 19 s); at `a23930373f`: 1,615 passed, 4 skipped |

The batch changes no `src/` / `include/` line (`git diff 59629cf09a -- src include` is empty; `eol_check`: 0 wrong line endings).

## Tests (`tests/test_magic_owner.py`, `HostIndependentKeyTests`, `HostIndependentCensusTests`)

Windows spelling, `c:/...` lower-case forward-slash spelling, the image's `/work/...`, this checkout's own root, another checkout (`/home/p4pc/p3decomp/rt3fix/...`) all give the one key `F:YUnitWork::(anonymous at include/Yajima/y_misc_internal.h:295:5).unitIndex`; `unnamed`, kind words, nested records; a vendor header keeps its inner `include/`; an explicit root; idempotence and untouched ordinary keys; `host_problem` verdicts; `parse` fails a legacy identity; the conversion changes only the spelling and refuses to merge two identities; an old census reads like a new one; `aggregate` + `build_keys` give identical identities / keys / site lines for the three spellings; the real libclang walker on two synthetic checkouts with different absolute paths (one with spaces, one deeper) yields identical `magic` records, none containing either root; no persisted key file names a host.

## For the next batch / the parent

* After merging this branch the persisted file already reads portable; a batch that merges an older `readability_identities.txt` (with `/work/` lines) now fails `--gate` with "names the host it was made on" and the spelling to use, instead of "new debt".
* `F:` keys of anonymous records are split by several consumers at the FIRST `.` (`magic_owner.anchor_file`, `magic_dossier.label_of` / `key_family` / `field_decl`, `enum_sites.rule_covers_key`): the `.h` of the header name in `(anonymous at include/Yajima/y_misc_internal.h:295:5)` makes the struct part wrong, exactly as it did with the absolute path. The owner of these 8 keys is therefore the persisted one (first-site fallback otherwise), and the dossier shows a cut-off label for them. Not changed here (it would move derived owners: drift warnings); a follow-up could split at the LAST `.` and look the struct up by its named parent.
* `magic_accepted.txt` cannot list such a key (`ACCEPTED_KEY` allows `\w` only in the struct part): unchanged.

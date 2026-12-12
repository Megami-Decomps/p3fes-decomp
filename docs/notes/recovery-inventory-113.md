# Recovery inventory 113: Tier C: numeric literals accepted by the owner

 (`148e2de019`), a work branch, 2026-12-12. This changes the readability measurement, not the C, the compiler inputs or any name used by Orpheus.

| Census | Charged keys | Charged sites | Accepted keys | Accepted sites |
| --- | ---: | ---: | ---: | ---: |
| 598, before | 618 | 9,340 | 0 | 0 |
| After | 344 | 3,542 | 274 | 5,798 |

## Scope and omissions

The owner approved the 281 `ACCEPT-NUMERIC` **exact keys** in the `a7-tierc.tsv` review (SHA-256 `2ba9df1954dc470ba84205ffdd447016e47d966e4f95706b6ac0d5a64ff9aa44`). `config/magic_accepted.txt` uses column 6 in sheet order with reviewer `owner-20261212 (via a7-tierc)`. No globs, no `SPLIT` or `SHOULD-BE-NAMED` rows, no transfer to an unapproved spelling. Seven keys no longer had any literal under the reviewed spelling:

| Omitted key | 595 sites | What happened by 598 |
| --- | ---: | --- |
| `A:FUN_0017e480:1` | 5 | Alias unified into the already approved `A:clndIsDateInRange:1` (start day). |
| `A:FUN_0038a260:1` | 3 | Preview X moved from `(depth,x,y)` to `A:evtMenuDrawText:0`. |
| `A:FUN_0038a260:2` | 3 | Preview Y moved to `A:evtMenuDrawText:1`, **not** the depth slot. Both coordinate keys were already approved. |
| `A:func_00250cf0:4` | 4 | Now `A:gcPoseStartRotation:4`; four sites remain charged. |
| `F:BppParamLayout6.phase` | 25 | Now `F:BppParamLayout6.shockFrame`; 25 sites remain charged. |
| `F:BrpParamWork.state` | 3 | Now `F:BrpParamWork.statGainFadeFrame`; three sites remain charged. |
| `F:RuntimeSurfaceQueue.count` | 11 | View unified into `RuntimeInterpolation.count`; `AFTER_MIN_TRAIL_SAMPLES` names the two-sample threshold. One literal remains, below the three-site cutoff. |

Of 5,834 approved 595 sites, 5,780 were on the surviving spellings. The only growth was four keys: calendar start/end days (+5/+7; `datCalendar.c:677` converts both dates), and preview X/Y (+3/+3; `mt_evtMisc.c:1158-1159` assigns both coordinates). The seven additional end days came from the non-C alias `FUN_0017e480:3`, not a new acceptance. The preview uses X=36 and Y=72/84/96 in addition to the reviewed editor grid. See also [alias migration](recovery-inventory-101.md) and [timer rekeys](recovery-inventory-111.md).

## Recheck

Recomputed the libclang census (186 units, both arms) and `magic_dossier.build_keys` with current prototypes. Compared each surviving key's identity, per-file literal context/value counts and named peers with the 595 dossier, sampled current source for every key and checked changed lines. All 274 identities still match and none lost literals to a partial conversion. Eight parameter labels changed, not their meanings; notably `psStatusStart` takes two fade durations, `btlUnitCreateColorFadePacket` takes alpha and RGB durations. The file preserves the reviewed reasons and annotates the changed spellings and grid.

Seven keys already had named or macro peers in 595. Their 70 peers did not grow. Checked the 847 remaining literal arguments at their source coordinates and traced what the callees do with the values:

| Key | Literal / peer | Numeric use |
| --- | ---: | --- |
| `A:bpTexGetDepth:0` | 78 / 1 | Near/far depth calculation, not a mode (`bp_tex.c:709-728`); the named fade slot is a local depth. |
| `A:bpTexGetFrame:1` | 602 / 43 | `texture->frames[index]` in an already selected atlas (`bp_tex.c:174`). |
| `A:campD8MakeSprite:2` | 107 / 7 | Blob-local `outputIndex` copied to the node (`h_cutin.c:2763`). |
| `A:maestroBlobGetEntryRaster:1` | 6 / 7 | Index into `sprite->output`, not the resource ID inside that record (`br_item.c:1051`). |
| `A:psStatusDrawSprite:1` / `:4` | 25 / 4; 21 / 4 | Y coordinate and frame passed to `campD8MakeSprite` (`fclMisc.c:1176`). |
| `A:sflResGetEffectRaster:0` | 8 / 4 | Direct `effectRasters[index]` access (`sfl_res.c:417`). |

## Checks on epyc

- `readability.py --gate` before and after, `--accepted` (274 lines, zero problems, no `STALE`), `--update` then `--update --write-docs` (without the optional retail appendix, as on 598), `ninja readability`: passed. Checked staleness separately: the CLI marks stale entries but does not fail the gate for them. A fresh census after configure generated `include/macro.inc` reproduced both the aggregate JSON and `--accepted` listing byte for byte.
- Charged plus accepted sites reproduce the exact pre-change site multiset. Only the two magic totals and their rows fell. Area reductions sum to 274 keys / 5,798 sites. Unit caps fell by 5,793 sites because `fclCombineEffect.c` already had a zero cap (existing unit warning 10 → 5). Exactly the 274 accepted identities left the ratchet; every other identity is unchanged.
- Full `verify.py` vs `merged598.json`: 14,049 rows, zero differences in address, status, file, name, object size or window. 10,247 MATCH / 3,800 NONMATCHING / 2 STUB, no compile errors; first-party 8,238 MATCH / 7 NONMATCHING.
- `configure.py --force-split`, `ninja -j4`: loadable image SHA-1 `9203646d9aa48ff24eb4ba4b328b02df468a9483` and ELF SHA-1 `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb` OK. Link report equal to 598 (258 units, 9,396 functions from C, 3,797 from retail); progress snapshot and README check passed.
- Relocation, plausibility (all flags), name and duplicate, return, def-use, protos and conflict gates passed; lint, literals and data passed. `pytest -q tests`: 1,664 passed, 4 skipped, 16 subtests passed.

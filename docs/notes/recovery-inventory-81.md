# Recovery inventory 81: r5-uapply: the R5-U upstream-review verdicts applied (ledger rows + renames)

from a work branch `f353629f3c` ( `1184e4ec1b` + `tools/review_dossier.py`; r5tools2's branch keeps moving: whoever lands later merges, see the
merge notes at the end). Inputs: the three reviewers' sheets <worktree>{field,battle,uicalpers}-verdicts.tsv` with their `.md` (reasons, follow-ups). Every build, verify and gate ran on epyc
(`~/p3decomp/r5ua`, podman `localhost/p3decomp-ci`, reference `build/base584.json` = the published `merged584.json`, same SHA-1). Scratch: <worktree> (the scripts, plans, `changes.txt`, `orpheus_refs.txt`).
Nothing is merged or published.

## 1. The P4 erratum re-check (before any ledger row)

The rule (r5u-common.md ERRATUM): "same name in P4 / P4 twin shares a word" is not an evidence kind (P4's `symbol_names.p3.txt` was ported FROM this decomp); keep HIGH only if two OTHER kinds remain
(body semantics, callers / registrations, retail strings / tables / bytes, trace), else re-confirm a second kind from the dossier or lower to medium. I selected every HIGH row whose evidence or why text
cites P4 (`p4rows.txt`; JSON dossiers `p4rows.json`): **field 16, uicalpers 53, battle 5** (the counts of the brief; the battle five are the `sceCd*` rows whose P4 mention is the archive-backed
`sdk_symbol_provenance.txt`, which the reviewer already marked "not counted as a kind": left as written). The corrected sheets are <worktree>{field,uicalpers,battle}-verdicts.applied.tsv`
(`make_applied.py`; only the verdict / confidence / evidence / unsure / missing columns differ from the originals, checked); the ledger was written from them.

| sheet | rows citing P4 | stay HIGH, P4 clause dropped | stay HIGH, a kind added to the text | lowered to right medium |
| --- | ---: | ---: | ---: | ---: |
| field | 16 | 14 | 0 | **2** |
| uicalpers | 53 | 50 | 3 | 0 |
| battle (the 5 sceCd rows) | 5 | 5 (note kept) | 0 | 0 |

* **Lowered (field)**: `scrCommand_SCR_KILL_SYNC` and `scrCommand_SCR_EXISTS` (HIGH -> `right medium`, unsure + missing >= 8 chars written): their evidence was the body plus "same name in P4 map"; the dossier's other
  kinds are the callee names (part of the body) and, for KILL_SYNC, a trace count that does not witness the id (the words KILL / SYNC are witnessed nowhere in P3: `words` says `[p4]`); EXISTS never ran. Same
  treatment as the reviewer's own `scrCommand_SYNC` (id spelling is a convention: the retail data has no id-to-name table).
* **Field rows that stay HIGH** (P4 clause dropped; two other kinds): `K_FldShadow_Draw` (callers: only the shadow-map task, five band calls; body), `resrcMngCreate` / `resrcMngDestroy` (body + sole callers MT_Scene_Load /
  MT_Scene_Destroy), the eleven `CodeFunc_Add/Sub/Div/Or/And/Eq/Neq/S/L/SE/LE` (body: `scrOperation(scr, SCR_OPERATION_x)`, the core's semantics; retail table: I decoded `sCodeFuncTable` at 0x0069d3e0 myself and every
  slot holds the right handler: 14 Add 0035dfe0, 15 Sub, 17 Div, 20 Or, 21 And, 22 Eq, 23 Neq, 24 S 0035e750, 25 L, 26 SE, 27 LE; the S / L / SE / LE letters are the community mnemonic order, nothing else witnesses them).
* **uicalpers rows that stay HIGH**: all have body + callers (or body + retail string / trace); three needed a kind written into the text: `datCalcGetSp` (callers datGetSp, btlPacketUpdateUnitCounter /
  HpRatio, btlMainInitStateRevival, btlActionUpdateStateSupport; trace 1.9M calls), `H_Dbprt_FmtAt` (callers clndUpdateTask, hmallocUpdateChoiceDataFileSetupTask, FlashTexturedStripQueueDraw, retail caller H_SfdPlay_UpdateTask),
  `adminiSeqExitTest` (the Exit column of `gAdminiSeqTable` at the ADMINI_SEQ_TEST row, retail table 0x0068f020). The dtoa / libc / libm rows rest on body (the published algorithm of the helper) + callers; I kept them.
* **Spot-check of 20 trivial setter / forwarder HIGH rows of r5u-battle** (read body, callers, retail table): btlUnitSetPos, btlUnitSetScale, btlUnitSetFlags, btlUnitIsMoving, btlUnitStopMoving, btlUnitGetAnimFrame, btlGetTask,
  btlDestroyTask, btlOrderGetPrevActionPlaying, btlOrderGetActionByIdx, btlOrderInit, btlActionSetUnit, btlActionUpdateStateTest, btlMainUpdateStateTest, btlMainLoadScene, btlMainTryLoadFinishScene, btlCameraFreeze,
  btlTargetReset, btlFadeStart, btlFadeStartImmediate. All 20 keep HIGH (each has body + callers / callback registration / retail state-table slot); five had only one clause in the sheet text and got the second written in
  (btlUnitSetPos: retail 0027f650 + 35 callers; btlUnitSetFlags; btlUnitIsMoving; btlFadeStart / StartImmediate: the case-1 white-out state of `btlFadeUpdate`).
* The full list of the 74 changed rows with BEFORE / AFTER text is <worktree> (62 clause-only, 5 evidence rewritten, 5 spot-check additions, 2 lowered).

## 2. Ledger and renames

`python tools/review_dossier.py verdict <applied sheet> --plan-out <plan>` once per sheet on this tree: **field 250 rows** (partly high 2, right high 238, right medium 10), **uicalpers 234** (partly high 6, right high 206, right medium 16,
wrong high 5, wrong medium 1), **battle 238** (right high 220, right medium 10, partly high 1, partly medium 2, wrong high 3, wrong medium 2) = 722 rows (`0e0c9434a5`), 0 refusals. Plans: 2 + 12 + 8 entries.
Then, in per-file commits with `tools/rename.py PLAN FILE --no-unit-check --commit` (the units were verified on epyc afterwards, below):

| commit | file | old -> new | class |
| --- | --- | --- | --- |
| `5eaa98e571` | k_sceneDraw.c | `K_SceneDraw_UpdateDrwTrnsFldObjPCTask` -> `...PreCharTask` (retail task string "draw trans field obj preChar", prio 2095; `PC` = player character everywhere else) | HIGH |
| `73f4aa28bd` | k_event.c | `K_FldEvent_IsUnitNearFldHit` -> `K_FldEvent_IsUnitInsideFldHit` (containment test, no radius) | HIGH |
| `dcbf469aa4` | h_camp.c | `h_campDrawRootMenuEntries` / `...Alternate` / `...Closing` / `...FadeOut` -> `h_campStartRootMenuEntryTransitions` / `...FadeIn` / `...FadeOut` / `...FadeOutTwin` (retail 0x11c550 / 0x11cc80 / 0x11d3a0 / 0x11da80: six `jal 0x18bc10` = `h_permixefcStartTransition`, whose bytes only store the record; I re-read all four) | HIGH x4 |
| `2320f23b64` | g_data.c | `datDidCharacterLevelUp` -> `datAddExpAndCheckLevelUp` (adds the exp, then compares levels; the caller discards the result) | HIGH |
| `4be435327c` | _h_camp_comu.c | **not in the sheets** (uicalpers follow-up): `h_campDrawItemFrame` (a baseline `prov_known_wrong`: `partly medium honesty-1`) / `h_campDrawItemFrameSelected` -> `h_campStartItemFrameTransitions` / `h_campStartItemFrameFadeOut` (retail 0x14ef60 / 0x14f320: eight `jal 0x18bc10` each, nothing else; callers = the system-menu page setups) | HIGH x2 |
| `004c4c4dcc` | scrComuCommand.c | `scrComu00360640` -> `scrComuSetLinkReversed` | HIGH |
| `44a988749f` | brp_seq.c | `brpSeq00273c70` -> `brpSeqStartBirthPrompt` | provisional (batch r5u-uicalpers) |
| `f4d31a0692` | libc_core.c | the Newlib stdio batch, ONE `rename.py` run: `__flush_buffer` -> `__srefill`, `__stream_write_callback` -> `__sread`, `__stream_read_callback` -> `__sseek`, `__write` -> `_read_r`, `__pool_realloc` -> `_realloc_r` | HIGH x5 |
| `d7773f1321` | bpp_panel.c | `bppPanelRequestHide` -> `bppPanelStartDamageFlash` | HIGH |
| `075aa677af` | bpp_main.c | **follow-up**: `bppMainRequestHide` -> `bppMainStartDamageFlash` | HIGH |
| `5ec7c8845b` | bp_root.c | `bpRoot001feea0` -> `bpRootStartPanelDamageFlash` (HIGH); `bpRoot001fec30` -> `bpRootIsStartBlocked` | HIGH + provisional (r5u-battle) |
| `09aaf6c11d` | registries | `brPersona00264f90` -> `brPersonaDestroy` = **alias unification** (below) | HIGH |
| `a5626cb61f` | bp_res.c | `bpRes0021bb00` -> `bpResSetIntroMode` | provisional (r5u-battle) |
| `6746caa593` | battle.c | `btlScrCommand_ENCOUNT_FADE` -> `btlScrCmd_ENCOUNT_FADE` (the family's spelling) | HIGH |
| `897cec60e5` / `a24f3d1a38` | bpp_panel.h / .c | **follow-up**: field `BppPanelWork.transitionTimer` -> `damageFlashTimer` (`rename_fields.py`, struct-scoped: 14 occurrences, the other `transitionTimer` members untouched), enumerator `BPP_PANEL_FLAG_SECONDARY_LAYOUT` -> `BPP_PANEL_FLAG_DAMAGE_FLASH` (14 uses, one bounded text replace) | HIGH |

Counts: 18 HIGH function renames from the sheets + 2 camp item-frame follow-ups + `bppMainStartDamageFlash` + 1 field + 1 enumerator, **3 provisional functions** (`bpRootIsStartBlocked`, `bpResSetIntroMode`,
`brpSeqStartBirthPrompt`: all three replace address-named functions, so `fn_provisional` rises 1,021 -> 1,024 against `fn_addr_named` 23 -> 18).

* **The Newlib batch.** The five spellings are the canonical Newlib 1.x ones (the libc is Newlib / ee-gcc, not MSL: `sprintf` builds a string FILE with flags 0x208, `printf` reads stdout from the impure pointer and stores the reent
  at FILE+0x54, `__smakebuf` allocates BUFSIZ 0x400). No name collided with another and no old name equals a new name (the four read / write / seek names swap MEANINGS, not spellings), so one `rename.py` pass was safe
  (`old` of one entry may be `new` of another there anyway). Re-verified by me in the bytes: `std` (0x51f838) stores 0x523c60 / 0x523cc0 / 0x523d40 / 0x523da8 at FILE +0x20 / +0x24 / +0x28 / +0x2c and the reent at +0x54;
  0x523c60 calls 0x522f38 with `lw a0,0x54(file)`, then `_offset += n` or clears 0x1000 = `__sread`; 0x522f38 only reaches 0x5037a8, which serves descriptor 0 and copies console characters (`sb` into the buffer until `\n` / `\r`)
  through 0x504a30 = a READ; 0x523580 refills (`_p = _bf._base`, calls slot +0x20, EOF 0x20 / ERR 0x40). The real write callback (0x523cc0) and `_lseek_r` (func_00520580), `_malloc_r` / `_free_r` stay unnamed.
  Doc comments with the Newlib counterpart were added to each; the parameters `pool` / `error` / locals `written`, `read` got honest names (`reent`, `reentErrno`, `bytesRead`, `newOffset`).
* **Alias unification (`brPersona00264f90`).** `brPersonaDestroy` (the name the source and the header use) and the stale upstream hybrid `brPersona00264f90` were both registered at 0x00264f90 (`name_sources.txt` had two lines); no source
  line used the hybrid, so `rename.py` refused (new name in use). The three lines (`config/symbol_addrs.txt`, `config/symbols_recovered.txt`, `config/name_sources.txt`) of the hybrid are deleted
  (`09aaf6c11d`); `name_audit --gate` ok, force-split + checksum unchanged (below).
* **Ledger consequences of the renames.** `rename.py` moves the old name's ledger row onto the new name, so a `partly` / `wrong` row would have kept the NEW name in `prov_known_wrong` (27 > 9 on the first gate). I appended
  `right high r5uapply` rows for the 20 HIGH replacement names (`verdict` on `newname-right*.tsv`, evidence = the plan's reason; `e32df58267`, `bdd923f9d7`); the provisional ones got their `provisional medium` row from the tool.

## 3. The reviewers' follow-ups

| follow-up | done? |
| --- | --- |
| `bppMainRequestHide` -> `bppMainStartDamageFlash` | yes (HIGH: the only caller chain is the PC hp / sp loss path of `btlTargetUpdateResultPacket`; body of the flash; retail pop-offset tables) |
| `BPP_PANEL_FLAG_SECONDARY_LAYOUT` (0x20) -> damage flash flag, `transitionTimer` | yes: `BPP_PANEL_FLAG_DAMAGE_FLASH`, `damageFlashTimer`, doc comments on the flag / field / `bppPanelStartDamageFlash`; the stale words of `gBppPanelPopOffsetHead/Tail` (registry reason, `symbols_recovered` comment) respelled |
| the call-site comment in `btlTargetUpdateResultPacket` | yes (and the call keeps its legacy spelling, see 4) |
| `brPersona00264f90` alias | yes (above) |
| `h_camp*Draw*` that only call `h_permixefcStartTransition` (uicalpers pattern 2) | the scan of `src/Camp` finds two more with a bare transition-arming body: `h_campDrawItemFrame` / `...Selected`: renamed (above). The remaining ones that call `h_permixefcStartTransition` also do other work (the Item / Skill list open / close / switch records, the pack loaders) and have their own accurate names |
| **`btlUnitCreate/UpdateResNullifiedAnimPacket` -> `...StatusShakeAnimPacket` (MEDIUM, provisional) + the siblings `btlUnitInit/DestroyResNullifiedAnimPacket`, enumerator `BTLUNIT_ANIM_RESNULLIFIED`, `sBtlUnitNullifyScale`** | **NOT applied** (below). The enumerator got a review note in its comment |
| `func_0021bb50` (the constant-0 stub behind `bpRootIsStartBlocked`) | not named: not in the reviewed set, the only proposal (`bpResIsStartBlocked`) was LOW |
| `bpRootSetIntroMode` / `bpRootStartIntroEffect` / `bpRootIsIntroEffectActive` / `bpResSetIntroMode` promote or demote together | nothing to do now (all provisional) |
| `bppPanelCancelStatusRefresh` + `bppPanelRequestStatusRefresh` / `bppMain*StatusRefresh` revisit together | open: needs the orange-state meaning (reviewer's open question) |
| uicalpers: `FUN_0051f838` is `std`, `FUN_00527b48` the scanf core, `func_005209c0` / `func_0051fbb0` are `_malloc_r` / `_free_r` | open: vendor-callee names are a pending OWNER decision (documented in the doc comments only) |
| uicalpers: the NONMATCHING `__sread` passes `file + 0x54` as an address (retail loads the reent value) | noted in its doc comment, body untouched (NONMATCHING) |
| uicalpers: the opposite fade conventions (`H_Fade_*` screen-referenced, `opFade*` cover-referenced) | open: the `op_fade` definitions are not under those names in `src/`; a comment belongs to a batch that edits `op_fade` |

**Not applied: the ResNullified pair and its family.** The rename of the two reviewed MEDIUM names (and the four siblings / enumerator) is a provisional rename of EXISTING real names; `tools/readability.py`'s ratchet
(docs/naming.md: "an inferred name cannot be turned into a provisional one through the ratchet") lets `fn_provisional` rise only by as many `fn_placeholder` + `fn_addr_named` as left in the same total / area / unit: I measured it
(rename applied, gate run, reverted): `area Battle fn_provisional: 143 > baseline 141 + 0 converted` fails. The alternative, entering their `partly medium` ledger rows without a rename, raises `prov_known_wrong` 9 -> 11 (the
precedent of r2-engui / r2-btlb: the rows are left out until the rename can land). So **the two `partly medium` ledger rows are not in `config/name_reviewed.txt`** (`a1f5ad1f28`; the two names stay `prov_upstream_unreviewed` = the 2 left
in the census), and the verdict is kept here: `btlUnitCreateResNullifiedAnimPacket` (00284600) -> `btlUnitCreateStatusShakeAnimPacket`, `btlUnitUpdateResNullifiedAnimPacket` (00284470) -> `btlUnitUpdateStatusShakeAnimPacket`
(plan entries with their why / unsure / missing: <worktree>, together with the Init / Destroy siblings `00284450` / `002845e0`; the packet is anim id -2, built for status / buff changes and the
poison tick, never a nullified hit). It can land when the Battle area has two address-named functions to convert or when the ratchet learns that a provisional name may replace a name a review found wrong.

## 4. Differences from the sheets, and why

* **Call sites keep a legacy spelling where the typed prototype changes the code** (found by the first full verify: `rename.py --no-unit-check` skipped the check that would have caught it):
  `btlTargetUpdateResultPacket` called `FUN_001feea0(unit->charId)` with no declaration in its unit (retail's TU saw none: the u16 goes as loaded); `bp_root.h` declares `bpRootStartPanelDamageFlash(s16)` and the renamed call added a
  sign extension (MATCH -> MISMATCH, 1 instruction, no `retail_view_allowlist` row can be added: the seed is closed), so the call is `FUN_001feea0(...)` again with a comment; in `libc_core.c` the raw Ghidra bodies called
  `FUN_00522fc0` / `FUN_00523580` with 64-bit K&R arguments (97 COMPILE_ERROR rows: the typed `_realloc_r` / `__srefill` reject them): five sites got their old spelling back. Both are documented on the definitions (`f865a21a85`).
  The second full verify is 14,049 rows, **0 differences in any field** against `merged584.json`.
* Three provisional functions take the reviewer's `batch` (`r5u-battle`, `r5u-uicalpers`); my own new rows are `r5uapply`.
* The two lowered field rows and the rewritten evidence texts are in section 1; the evidence column is the only thing that changed in the sheets.

## 5. Gates (epyc `~/p3decomp/r5ua`, container `localhost/p3decomp-ci`, 12/11)

Final run (`build/ua_batch.log`) on the tree merged with `p3fes-complete` `8c3b3f8729`; the earlier runs found the two problems of section 4 and the `proto_names` baseline below.

| gate | result |
| --- | --- |
| full `tools/verify.py` (14,049 rows, 8,245 first-party functions) vs `base584.json` (= `merged584.json`; gates 585 / 586 changed no status) | MATCH 8,238 / NONMATCHING 7 (first-party), `cmp_r4.py`: **0 differences in any field**, 0 status differences; 0 COMPILE_ERROR |
| `reloc_audit --gate`, `name_audit --gate` (registry / ledger / tags; the truth gate on the retail ELF: no finding beyond the baseline, 9 on the debt list), `name_dupes --gate`, `return_audit --gate`, `defuse_check --gate` | rc 0 each |
| `ninja protos lint literals data reloc defuse protonames`, `proto_conflicts --gate --lint` | rc 0 (`proto_names gate: ok`: see below) |
| `eol_check`, `plausibility_audit --gate` (all flags incl. `--argcast`) | 0 findings, rc 0 |
| `readability.py --gate`, `ninja readability` | rc 0, no count above the baseline (after `--update --write-docs` on the merged tree: `prov_upstream_unreviewed` 722 -> 2, `prov_known_wrong` 9 -> 8, `fn_addr_named` 23 -> 18, `fn_provisional` 1,021 -> 1,024, `fn_ph_refs` unchanged 1,773) |
| `pytest -q tests` | 1,542 passed, 4 skipped, 12 subtests |
| `configure.py --force-split` + `ninja` | `loadable image sha1 9203646d9a...  OK`, `SLUS_216.21 sha1 3929cd7c02...  OK`, `check config/checksum.sha1` ok; `link_report` 258 / 258 eligible, 0 not linked, 9,396 functions from C (unchanged) |

Things the gates caught and how they were settled:
* first full verify: 97 COMPILE_ERROR + 1 MISMATCH, both from `rename.py --no-unit-check` joining a raw call spelling with a typed prototype (section 4); the units had to be verified, and now the second run is 0 differences.
* `readability`: the renames first raised `prov_known_wrong` 9 -> 27 (the moved ledger rows, fixed by the 20 `right high` rows); then, after restoring `FUN_001feea0`, `fn_ph_refs` 1,773 > 1,772 because my first `--update` had already counted that
  reference as gone: the baseline was re-generated from's file and re-lowered on the final tree.
* `proto_names lint --gate` (r5tools2's new gate): its baseline `config/proto_names_baseline.txt` is keyed by function name and `rename.py` does not rewrite it (the 4 lines `h_campDrawRootMenuEntries* #1 alpha/depth` stopped firing, the 4 new
  names fired as "new"). I made the four prototypes in `h_camp.h` use the definitions' name `depth` and let `proto_names.py lint --update` drop the 4 stale lines (a tooling gap for r5tools2: `rename.py` should rewrite that file like the
  other name-keyed baselines).

## 6. Orpheus references (`git grep` in Orpheus `origin/main` `728528ff3`, excluding parked/p4, the decomp and third_party; <worktree>)

The Orpheus port still spells the OLD names in these places (follow-up for the port, not part of this branch):
* `tools/p3/data/twinmap.tsv` (the twin-map rows P3-name column): `K_FldEvent_IsUnitNearFldHit` (:1190), `btlScrCommand_ENCOUNT_FADE` (:1474), `__write` (:7856), `__pool_realloc` (:7858), `__flush_buffer` / `__stream_write_callback` /
  `__stream_read_callback` (:7859 / :7871 / :7872), and the rows of the unchanged names that the review lowered (`scrCommand_SCR_KILL_SYNC` :4238, `scrCommand_SCR_EXISTS` :4239) and deferred (`btlUnitUpdateResNullifiedAnimPacket` :1578,
  `btlUnitCreateResNullifiedAnimPacket` :1580; `tools/mipsdiff/sigs.txt:2415`).
* `config/port0_views.tsv:7` (three hits): `bpRoot001feea0`; the row says "include bp_root.h before the first use of FUN_001feea0": the decomp keeps the call as `FUN_001feea0` (section 4), the port's view row can stay.
* `docs/p3/M2-REPORT.md:55`: `bpRes0021bb00` (prose, a past report).
No hit in Orpheus for the other 19 renamed names, `bppMainRequestHide`, `BPP_PANEL_FLAG_SECONDARY_LAYOUT`, the `h_campDrawRootMenuEntries*` / `h_campDrawItemFrame*` pair or `datDidCharacterLevelUp`.

## 7. Merge notes

* Merged: `p3fes-complete` `1bca120e31` (batch updates before: r5tools2) and then `8c3b3f8729` (, only the progress snapshot on top): no source conflict, only `config/readability_baseline.json` / `docs/readability.md`
  (taken from the gate, then `readability.py --update --write-docs`).
* The ledger rows are appended at the tail of `config/name_reviewed.txt` (722 - 2 + 20 + 3 provisional); `rename.py` rewrote the old names' rows in place: a later merge with other batches' ledger appends conflicts only at the tail.
* `config/readability_baseline.json` + `docs/readability.md`: lowered on the merge (numbers in section 5); a later batch that merges this branch re-runs `python tools/readability.py --update --write-docs`.
* Two names are still unreviewed in the census on purpose (`btlUnitCreate/UpdateResNullifiedAnimPacket`, section 3).

# Recovery inventory 108: Run evidence 3: field, battle, editor and menu names

Base **677f38ec62** (green 596); prepared for train 597. Independent review and apply, 12 Dec 2026, 01:06–02:10 EST. No game code or data values changed.

| Object | Reviewed | Promote | Rename at HIGH | Keep provisional |
|---|---:|---:|---:|---:|
| Functions | 90 | 85 | 3 | 2 |
| Fields | 21 | 20 | 1 | 0 |
| Data | 13 | 13 | 0 | 0 |
| Total | 124 | 118 | 4 | 2 |

The review sheet <worktree> is keyed like `runev-3.tsv` and gives a separate code reading, observation and intervention ruling for every row. Evidence under <worktree>: `obs/<name>.txt` (fields: `Struct.name`), `replay.tsv`, `runs.tsv`, `fetched/remote-<tag>.out` and `.fieldtrace.tsv`, `shots/`. Short tags below and in the registry use `runev3-` or `runev3p-` for pictures. These are the earlier Orpheus tracer build's observations, **not** a claim that the tracer was built from 596. Matched the 124 registry lines against 596; independently checked all 7,609 quoted lines (1,517 distinct path/line pairs) in 98 raw outputs, 82 cited successful tags, and reviewed contact sheets of 45 pictures. No additional game runs. Code evidence is from definitions, callers, use sites and selected retail data, not a second vote from the registry.

## Corrections

| Key | Old → new | Why |
|---|---|---|
| `00215830` | `bsaMainGetTypeIconFrame` → `bsaMainGetArcanaIconFrame` | a4/a4pic: argument 2 matches Magician on Magic Hand STATUS; aG uses 0xc. Not an affinity index. Analyze passes enemy-table arcana to this texture-2 frame lookup; the frame numbering wraps at Hanged Man. |
| `Battle.0xb58` | `bossNaviLineId` → `boss1B0PersonaId` | vm3 1613/5845/5903: +b58 e1 to e3 selects the JUNPEI branch and Persona child d7c480 changes charId e1 to e3. The picker pairs this id with a distinct DatUnit.id2 for each PC; the getter exposes it to script, whose child command uses btlUnitInitPersona. |
| `002f5320` | `btlBoss1B0GetVoiceCueId` → `btlBoss1B0GetPersonaId` | vm3 1613/5903: returns e1 then e3; matching branch literals initialize the same Persona child to e1 then e3. Returns the +b58 form value written alongside id2 and consumed through the 1B0 AI script getter. |
| `002d0970` | `btlAICommandScriptGetBossVoiceCueId` → `btlAICommandScriptGetBossPersonaId` | vm3/vm2 5903: command 1ec yields e3, BF selects AI_Shadow_hero_JUNPEI and 177 passes e3 with skill 90. Writes the 1B0 getter result into the VM return slot (fallback 7 elsewhere, meaning unknown); SpawnChild installs the Persona operand. |

`BTLSCR_CMD_GET_BOSS_PERSONA_ID` replaces `BTLSCR_CMD_GET_BOSS_VOICE_CUE_ID` at 492 (0x1ec) in the same commit as the getters. The BF script compares the returned value and the chosen procedure uses a matching **literal**, not a direct forward of the VM return register. `DatUnit.id2` is separate. No meaning assigned to fallback 7. The neighboring `voiceUses` comment now describes form counts, not speech; no speculative rename of that identifier or the other union views. The Arcana correction also changes parameter `type` to `arcana`, updates its enum rule and removes the incorrect linear-atlas comment. The AI table template and generated links are refreshed. If the new script-command index is present at integration, regenerate it for 492.

## Review boundaries

* **Kept** `evtEaseClipboardCopy` (0038a140) and `evtEaseClipboardPaste` (0038a180). `cg1` at 1825/1927 proves Select saved a child and Start restored CTL CAM settings after editing. The payload includes mode, position and FOV. Neither the source union spelling nor that restoration proves **Ease** rather than general camera settings. Updated both tags and registry doubts. A retail label or an interpolation consumer separate from the transform would settle it.
* 86 proposals flagged FORCED. Counted only downstream outcomes that setup could not supply. Status deficits, script entry, encounter parameters and clearing seen/PLAY_MODE bits do not write the AI work, timer, UI requests, copied settings or VM branch being judged. Route movement only provides access. In `ex1`/`ex3` competitors pause, not the active collector; count the actual inventory and report changes, not who won. `tq`/`dq`/`aq4` EVQ is a read-only accessor call on live state, **not** a naturally occurring caller.
* `detload` + `elpic`: LOAD NEW PROJ builds empty PMD2 and PMD3, ready at 1794; the blank scene accepts menu input. Removed stale black-screen hints from eight remaining registry entries, without promoting them. PM1 absent-file handling untested. `sv`/`sv2`/`wsnd`/`bz` compare buffers before the null-handle sink simulates successful writes; no persistence or reload claim. `lv12`/`lv22` show a lighting preview list, not proof of restoration of all global NPC colors. `evtMenuNodeOffsetCommit` names a **table slot**, not an effect: retail 0x69de40[15] = 0x366ea0 paired with 0x6a0270[15] = 0x36fda0, and Cross invokes the zero-return stub on page 15.
* `sst` shows return slide versus stationary close fade. `swap2`, `drop2`, `antps` and `shop3` supply normal rendering. Omission controls isolate pixels, not selection or return values: void subdraws or the identical constant zero for the shop draws; Advance never patched. Overflow is an inventory precondition only. Distinct Answer layout-3 objects feed the glyph and spinning-tile draws. No assignment of a particular shadow sprite.
* `bot0` shows single-file mode 1 at 0x7ce6c0 during slot assignment in state 10. The 0x7ce6e8 queue aliases `gUnitSlotFlag[1..3]`; no new storage or reordered-party claim. `walk7` shows the 3→2 phase flip, while the exact left/right priority comes from dispatch. Stairs coordinates are derived directly from outside-marker calls and the placed-cell grid, not inferred from the hero standing somewhere in the block. For `rc4` use the real turn callee, not an invalid stack decode at the register-ABI shim. `halt2` separates the live halt word from post-destruction reuse.

## Field evidence

No settled field registry or ledger rows exist. Shared Y work declarations have one physical tag per macro field but separate identity credit, not two trials. Columns and offsets below are relative to the named structure.

| Key | Final field | Runtime observation and source reading |
|---|---|---|
| `YUnitWork.0x1226` | `targetSlot` | toxn/deadn: +1226 holds recipient slot 2 (PC 10), not PC id, then -1. StartFollowerAid writes the slot; ReviveApproach indexes gFldUnitsPc with it. Shared work macro; also used outside aid. |
| `YUnitWork.0x1237` | `aidStep` | toxn/deadn: +1237 reads 0,1,2 after either aid cast, followed by cleanup. StartFollowerAid zeroes the same macro byte that drives the cleanup switch. |
| `YUnitWork.0x123b` | `cureWaitFrames` | toxn 1402-51: +123b counts 1..49, returns to zero after 0xca on cure call 50; no such wait on revival. The shared member increments in both cure paths and resets at 0x32. |
| `YNpcThinkWork.0x1226` | `targetSlot` | toxn/deadn: +1226 holds recipient slot 2 (PC 10), not PC id, then -1. StartFollowerAid writes the slot; ReviveApproach indexes gFldUnitsPc with it. Shared work macro; also used outside aid. |
| `YNpcThinkWork.0x1237` | `aidStep` | toxn/deadn: +1237 reads 0,1,2 after either aid cast, followed by cleanup. StartFollowerAid zeroes the same macro byte that drives the cleanup switch. |
| `YNpcThinkWork.0x123b` | `cureWaitFrames` | toxn 1402-51: +123b counts 1..49, returns to zero after 0xca on cure call 50; no such wait on revival. The shared member increments in both cure paths and resets at 0x32. |
| `Battle.0xb58` | `boss1B0PersonaId` | vm3 1613/5845/5903: +b58 e1 to e3 selects the JUNPEI branch and Persona child d7c480 changes charId e1 to e3. The picker pairs this id with a distinct DatUnit.id2 for each PC; the getter exposes it to script, whose child command uses btlUnitInitPersona. |
| `Battle.0xb80` | `bossCameraOwnGeometryApplied` | xs4 4549/4611: zero at setup then 1 and another mode-8 call on d9e100. Ordinary OWN path only. OWN sets this latch after mode 8 (BTLCAMERA_GEOMETRY_REVEAL_SAME_GENUS), reuses on same action, else resets. Second writer is TryOwnFramesErebus, not TryRecite. |
| `EvtEventWork.0x20` | `pageColumnShift` | cp21/detcp: +20 changes 0 to fffa for CTL CAM vs UNIT; page columns 6 vs 12. UpdateState stores the shift here and adds it to stack columns and both child and offset page origins. |
| `EvtEventWork.0x22` | `pageRowBase` | cp21/detcp: +22 stays 3 while column changes, yielding child row 6 and offset row 31. UpdateState initializes 3 here and adds it to page rows. Node-list name drawing also uses base plus 2. |
| `YUnitWork.0x100` | `exploreDirection` | bot0: +100 changes from 3 (+Z) to 4 (+X) or 2 (-X) on different followers during spread. Explore mode stores picker results here and switches on the direction; phase is a separate byte in the shared macro. |
| `YNpcThinkWork.0x100` | `exploreDirection` | bot0: +100 changes from 3 (+Z) to 4 (+X) or 2 (-X) on different followers during spread. Explore mode stores picker results here and switches on the direction; phase is a separate byte in the shared macro. |
| `YUnitWork.0x1222` | `chestSighted` | walk2: slot 2 +1222 rises on approach to 86be80 and clears after OpenBox and treasure task at 2256. CheckFollowerChestSight sets the shared byte, checked during regroup/dispersal and cleared in explore mode. |
| `YNpcThinkWork.0x1222` | `chestSighted` | walk2: slot 2 +1222 rises on approach to 86be80 and clears after OpenBox and treasure task at 2256. CheckFollowerChestSight sets the shared byte, checked during regroup/dispersal and cleared in explore mode. |
| `YSmapDrawWork.0xb0b` | `stairsEntranceColumn` | map: +b0b is 7 then 9 matching the outside cells (7,6) and (9,6), not a copy of block origin. Stores the world-to-column conversion of the outside marker and tests it against unit X grids. |
| `YSmapDrawWork.0xb0c` | `stairsEntranceRow` | map: +b0c is 6 on both floors while the block rows at +bb1 are 4 and 7. Stores the world-to-row conversion of the outside marker and tests it against unit Z grids. |
| `YSmapDrawWork.0xb08` | `teleportColumn` | map: +b08 is 1 on 6F for the pad near (802,3,5601), zero with absent vector on 5F. Converts the teleport spawn vector to column for X-grid comparison and marked-cell indexing. |
| `YSmapDrawWork.0xb09` | `teleportRow` | map: +b09 is 7 on 6F for the pad near (802,3,5601), zero with absent vector on 5F. Converts the teleport spawn vector to row for Z-grid comparison and marked-cell indexing. |
| `YUnitCtlWork.0x34` | `stairsBlockCellPosition` | rp: +34 holds (5,8), not outside (5,9); rc4 12008: actual callee receives that vector and 5 before state 17 hex. FindStairsEntrancePos stores the inside marker here; pursuit passes the member to AddTurnPoint for 5 frames. |
| `FldReaperWork.0x8` | `halted` | halt2 2941-3110: live 165b1c0 +8 goes 0 to 1 to 0 with elapsed freeze/resume. Odd 20015 seen in earlier work after destruction. Scheduler tests +8 separately from paused before advancing; report setter writes the live work via reaperTask. |
| `YUnitCtlWork.0x50` | `goalPosition` | rc2 11417/11432: +50 matches both successive plan goal arguments at cell (10,12), not trackedPosition. PlanEneRoute stores the search goal vector with goal X/Y; it can also hold the wander anchor. Search runs back toward the enemy. |

## Apply groups

`tools/provisional.py promote` for all unchanged spellings (including paired macro owners); `tools/rename.py` with unit baselines for the three functions. Gave each old name its reviewed `right high runev3` ledger row immediately before its transaction, so the tool rekeys the latest verdict as well as the earlier provisional one.'s `rename_fields.py` CLI failed in the summary (`files` undefined) before writing; reused its saved full libclang scan via `rename_fields.build` and `txn.run_checked` with the name gate (one Battle declaration and ten uses). No tooling change here. No collisions or excluded files. Function and data evidence is recorded individually in `config/name_sources.txt`.

| Commit | Scope | Objects settled |
|---|---|---:|
| `82a21437` | follower aid and healing | 12 |
| `1e5ffbf7` | tutorial and Analyze | 20 |
| `1500e51d` | Answer bosses | 6 |
| `b0a9f7e0` | viewer, project reader and scene serialization | 14 |
| `ea2d7fef` | editor movement and lighting | 22 |
| `136aab84` | camp, transfer and store displays | 17 |
| `59e97eb4` | formation, exploration and collection | 14 |
| `fb690537` | map, scheduler and chase | 13 |
| `2c4bfa3f` | Arcana lookup | 1 |
| `b6fdf09c` | Persona field and two getters; associated command spelling not counted again | 3 |
| `c614a2b6` | remaining doubts, stale hints and clarifying comments | 0 |
| `9ba0c72d` | lower ratchet, refresh tables (second docs pass reflects lowered baseline) | 0 |

Orpheus `origin/main` e39299a78c, `git grep` excluding parked/p4: no occurrences of the four old spellings or old command identifier. No port edits.

## Gates

Epyc `~/p3decomp/runevrev3`, p3decomp-ci + pylibs. Only generated baseline-column refresh and batch notes after code gates. Initial split regeneration hit a scratch rename plan at the build plan path; Ninja regenerated its plan, then a clean `configure.py --force-split` and Ninja rerun both passed.

| Gate | Result |
|---|---|
| Full `verify.py` vs `merged596.json` | Same 14,049 addresses, **0 status and 0 normalized_diff changes**, no compile errors; first party 8,238 MATCH / 7 NONMATCHING. |
| `provisional.py check`, `name_audit --gate`, `name_dupes`, `name_truth` | 950 provisional function/data names, 191 fields, 0 inconsistencies; no new truth finding (6 baseline; P4 checkout unavailable for optional twin checks). |
| Readability gate, update, second gate and docs | Functions 954→866, field sites 226→205, data sites 98→85. Only these three totals fell. Verified exact set of 122 removed identities, no additions, and 101 new HIGH ledger rows. |
| Plausibility (all flags), reloc, return, defuse | Pass; 0 wrong call targets, 0 new return findings, 0 defuse conflicts. |
| Protos, conflict and parameter lint; Ninja lint/literals/data; EOL; `gen_data_tables_doc.py --check` | Pass; no new disagreements. Data table generator: 5 pages, 1,288 rows. |
| `python3 -m pytest -q tests` | 1,642 passed, 4 skipped, 12 subtests passed. |
| Rebuild | SLUS SHA1 `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb` OK, loadable image `9203646d9aa48ff24eb4ba4b328b02df468a9483` OK. |
| `link_report`, progress directory / README | Unchanged 258 eligible, 0 not linked, 9,396 functions from C / 3,797 retail; progress consistent, 99.79% game code, 74.80% executable. |

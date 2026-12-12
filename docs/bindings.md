# Follow a retail binding

Start with a loader in [Data tables](data-tables.md), then search [bindings.tsv](data/bindings.tsv) for the receiving table or function. Each line is **one physical slot** in the US executable: row, word slot, role, cell VA, target VA, name provenance, source file and actual C definition. A zero target is distinct from a callable no-op. A C signature describes the implementation, not necessarily all the registers the dispatcher supplies. The single COMM registry remains [script-commands.tsv](data/script-commands.tsv).

For [worked edits](modder-joins.md), trace a rank prompt, gift reaction, pickup, dialogue branch, dungeon trigger, terminal or PC tactic to its consumers. For an item, check the skill ID rather than matching names: [Medicine](modder-joins.md#medicine) shares its heal with other rows.

## Reproduce the indexes

From the repository root:

```sh
python tools/gen_binding_index.py --check
P3_RETAIL_ELF=/path/to/SLUS_216.21 python tools/gen_binding_index.py --check
python tools/gen_binding_index.py --iso /path/to/p3fes-usa.iso --check
python tools/gen_binding_index.py --iso /path/to/p3fes-usa.iso --details
```

- `--check` never writes. Without a retail image it reconstructs cell coordinates from the registry, resolves committed targets against function markers, signatures and provenance, checks node creators and formula publication, and recomputes the source-only joins. It **cannot** authenticate the pointer values or re-read private payloads.
- With the checksum-matched ELF it also extracts the pointers and ELF joins. `--iso` uses the executable on the US disc and adds the disc joins. The test suite runs the source check unconditionally, the ELF check with `P3_RETAIL_ELF`, and the disc check with `P3_BINDING_ISO`.
- Without `--check` the generator refreshes the two public TSVs. An ELF-only refresh retains disc digests. For a full refresh, supply the ISO. [binding-summary.tsv](data/binding-summary.tsv) records row counts and SHA-256 of each generated TSV including header and LF terminators. The `callbacks` digest covers `bindings.tsv`.
- `--details` also emits the local reports below in ignored `build/bindings/`. Use them locally; do not commit extracted tables, messages or assets. Names below omit `.tsv`. Offsets refer to the named file unless stated otherwise; VAs are EE addresses. Scenario 0 is Journey, 1 is Answer. Slots and blocks are zero-based.

## From battle input to a handler

1. Find `path` and `block` in `blocks`. Each `gBtlResDescs` row has two paths followed by destination/metadata pairs. Follow **destination_va**, not metadata, to the pointer slot. A zero metadata word is not an empty destination. The size word precedes each payload, and the next size word is 16-byte aligned. Shared files appear under both scenarios.
2. For SKILL #1 use `skills` by scenario and skill ID. List inclusion (flags2 mask 2) is not usability. The +0x26 column supplies term 21. In the three `gDatFormulaTable*` groups, slot 6 publishes the converted term, slot 1 serves physical damage and healing, and slot 0 does not publish a result. These facts do not identify a particular slot-6 caller.
3. `factors` gives AICALC input, index, offset and raw float bits or signed halfword. Term 23 clamps source minus target level to ±31 and uses the second slice outside battle. Term 33 always uses the first. For #1 adjust the difference by −1 when the source is higher, +1 otherwise, divide by 3 toward zero and clamp to ±6. For #3 and #4 divide stat 1's low byte by 10 or 5 and cap at 9 or 20. **#4 has only 20 entries**: index 20 is not a recovered extra value.
4. Join #15 `conditions` and `weighted` on scenario and character ID. The packed selector's top byte indexes the test or pick table; `cell_va` joins the actual hook and `arg` retains the low 24 bits. Interpret them in that hook. A positive enemy procedure selects #17, not #16. A procedure and nonzero weights can coexist; COMM 117 can re-enter the table. The 72 predicate and 37 pick slots describe the table, not observed execution. `rank` gives inclusive cumulative roll intervals and distinguishes bypass and unused cells. A nonzero skill-selection kind can return before filtering; no eligible survivors can trigger fallback before ranking.
5. For ENCOUNT #0 join `encounters` to `music-requests` on scenario and selector (or default). These are requests **if** the battle BGM gate passes, not playback observations. For effects use `bed` by packed member ordinal, not skill ID. Cast slots `0x1c..0x1e` can select packed members or loose paths when the boss selector declines. This is independent of `skill/%03X.BED`.

## From a BF occurrence to COMM

`banks` maps a path plus member ordinal or AICALC block to a content digest. Join `procedures` and `sites` by that digest and procedure index. For a field PAC the member ordinal in `occurrence` identifies the BF; its local base is zero. For a battle table add `offset` to the BF-relative byte offset. Descriptor 0 starts are **word PCs** in descriptor 2. The scan skips PUSH literal words. A procedure interval is not proof of reachability; a site before any start is `unresolved`.

A COMM example is a site, not a list of triggers. [Desk study](modder-joins.md#desk-study) reaches a parameter change via COMM 118, not the direct stat adder 207. The [monorail timer](modder-joins.md#monorail-timer) has one COMM 418 site in a BF shared across seven field packs with different hit tables.

For example, Answer #17 procedure 197 starts at PC `0xc596`. At `0xc5a2` COMM 113 sets the action parameter; COMM 95 follows at `0xc5a3`. Use the command ID to look up the handler and VM pop count. A zero field census does not mean a command is dead in battle. A null handler is not a safe spare command. For Talk B the generator also checks the GP-relative memory and size stores and loads for `FIELD/SCRIPT/NPCCOMU.BF`, not merely similar C names.

**Checking retries externally.** The script trace logs an operand, not script identity. At `0x35cfcc` record the task generation, frame, attempt, script (`s2`), its `+0xbc/+0x18/+0x1c` words and `s3`. Correlate the loaded BF and section-2 base with the word PC. Capture the native result (`v0`) at `0x35cfd4`, then PC, SP and dispatch result at `0x35d01c`. Check the next execution of that instance: two equal operands alone do not establish a retry.

## Fusion and UI

- Search `sFclCombine` or `sFclShop` in the callback index. The row identifies the creator's node ID, not a globally unique ID. Join `nodes` by template symbol for work size. Spread stores session flags, state and spread at +0, +4 and +8. Init runs before Start writes the spread. A finished session need not have committed a fusion.
- `personas` joins PERSONA #0 definitions to `learn` (#1, all 16 physical slots). Type 0 ends a normal learn walk. Rule and recipe references are not eligibility decisions. Keep zero and outlying arcana separate. `pairs` evaluates each sorted 1..22 pair at the biased address `origin + 22*min + max` for all three passes. The last column flags the second-subscript boundary; this is a byte probe, not a replacement C array declaration.
- For a frame kind, join `panel-sizes` to the three `gItfPnl*Funcs` groups. Dialog kinds 10 and 11 have draw hooks but no rectangle or color setters. `corners` contains signed pairs; choice sprites `0x14..0x1b` add (5,5), sprites `8..0xf` use the unshifted coordinates.

## Models and effects

- Follow `aliases` to category and variant, resolve any party slot, then apply `alias-exceptions` or `categories`. The empty-model branch returns early. Otherwise apply the first enabled `remaps` match before testing `seasonal`. The day probes show both sides of each boundary; they do not force re-resolution of an already loaded model. See [field actors](engine-field-actors.md).
- In `gMdlMatAnimChannelDispatch`, channel 0 can change stored alpha without replacing RGB. Channel 1 writes RGB. Channel 2 has a non-null apply no-op despite null blend/create; channel 3 is empty. Do not infer one guard for all four paths.
- `gEffectRecordCallbacks` has 13 slots per kind. Slot 0 receives the spawn record; slot 5 clones from a payload. The returned word becomes the new payload. For size fields join `track`, `wind` or `battle-effects` by row. Track work stride is per primary, distinct from the two parameter copies. Wind can copy the parameter block before clamping the source segment count. `flares` describes two observed 13-entry windows, not a checked selector bound.
- `rw-states` preserves request order. `sky` is in draw order and labels words by the GS state they feed. Object bucket 0 substitutes `0x70003` for ATEST and enables Z writes. The fixed row-0 Sky reset is different from restoring the saved RenderWare states. See [effect tables](engine-effect-tables.md).

## Sound and fonts

- `channels` probes 43 observed eight-byte steps beginning at `0x5d4585`, **not** a proven standalone array extent. The extra clear in `H_Snd_StopChannelNow` maps index 0 to record 6, not channel 0. The six backend controls are separate from the 16 initialized records.
- Join `bank-files` to `bank-members` by file index and member. These triples are not live bank slots. See [audio](engine-audio.md) for upload ordering, memory versus file paths and the limits of `skill-sq-candidates`. Its set and candidate offsets are SQ-relative; the member offset is SE-relative. The inclusive maxima remain a hypothesis.
- `hit-cues` uses equipment ID, skipping negative sequences. For `motion`, use held weapon type, voice row or boss animation row instead. `voice-gates` is indexed by character ID. For the ordinary voice rows a gate of −1 forces closed; otherwise Answer or an enabled flag selects the alternate row. The final three columns give the original source of an Answer row **after ordered copies**; rejoin `motion` on that key. Stream candidates and the delayed set/sequence are independent. A selected bank alone does not prove that the cue ran.
- `swizzle` checks that all 32×32 destination nibble positions form a permutation. Low nibble first. `palettes` preserves the storage bytes as well as the little-endian word. The 64-byte palette copy is not a color transform. The ninth window ends at `gFrFontTagHandlers`; an operand of `0x4c` is already past the last handler.

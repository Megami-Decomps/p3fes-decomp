# Recovery inventory 30: names-battle1: namer1's high-confidence Battle names

(from `p3fes-complete` at `461f128b3`). Input: <worktree>
(57 rows by namer1: 34 high, 18 medium, 5 low; runtime traces of the native port through Orpheus `dev/fntrace`, plus code
facts). Only the 34 `high` rows were considered; the medium and low rows are not applied.

Every high row was re-read in the decomp C and at its callers before it was applied. **33 applied, 1 downgraded.**
The runtime part of the evidence is the Orpheus native port (which functions run at which flips of which situation), not the
PS2 binary; the code facts are what this decomp's C says, so every line is class `inferred` with `inferred: runtime: Orpheus
fntrace (...); code: ...` in `config/name_sources.txt`.

## Applied (33)

Renamed with `tools/rename.py` one defining file per commit (every `FUN_`/`func_` spelling in `src/` and `include/`,
code, prototypes, callers and comments; the `// FUN_XXXXXXXX` markers are the address and stay). No name collided with an
existing symbol (`rg -w` over src/include/config/tools/tests/docs/asm for each new name: no hit before).

| address | name | file | what the code does (checked) |
| --- | --- | --- | --- |
| 00201730 | `bcmInit` | `src/Main/Battle/Cmd/bcm_main.c` | zeroes BcmWork flags, inits the panel, stores `gBcmWork`; only caller `bpRootCreateTasks` |
| 00201780 | `bcmDestroy` | same | frees open lists, `bcmPanelDestroy`, `gBcmWork = NULL`; only caller `bpRootDestroy` |
| 001ff890 | `bcmBeginCommandInput` | same | ATTACK/SKILL/... ON/OFF prints, message archives, availability, starts wheel or tutorial |
| 001ffc60 | `bcmEndCommandInput` | same | undoes AI-tactic entries, frees lists/panels/archives |
| 001fff40 | `bcmUpdate` | same | per-flip fade, pad input, cursor, list scrolling, decision |
| 002016b0 | `bcmDraw` | same | returns in states 9/10/11, else `bcmPanelDraw` |
| 002053c0 | `bcmIsCommandDecided` | same | `flags & 0x20` |
| 002054c0 | `bcmGetSelectedCommand` | same | `commandMessageIndex`, the wheel position `bcmUpdate` moves and remembers (aux data 0x30) |
| 00205500 | `bcmGetSelectedSkillId` | same | `rows[rowList.selected].id` |
| 00205550 | `bcmGetSelectedItemId` | same | `itemIds[itemList.selected]` |
| 002055a0 | `bcmGetSelectedPersonaId` | same | `personaRows[personaList.selected].id` |
| 00202010 | `bcmCreateSkillList` | same | rows from the hero persona's skills, restores the last skill, opens the list |
| 002024b0 | `bcmCreateSkillRowTexts` | same | creates the row texts, sets flag 2 |
| 00202830 | `bcmConfirmSkill` | same | flag 0x20, confirmed-skill panel, aux data 0x31 |
| 00203630 | `bcmConfirmItem` | same | item twin of `bcmConfirmSkill`, aux data 0x32 |
| 00202bc0 | `bcmDestroySkillList` | same | frees the row texts, clears flag 2 |
| 0021f0c0 | `bcmPanelInit` | `src/Main/Battle/Panel/bcm_panel.c` | `sBcmPanel = work` after the NULL assert; caller `bcmInit` |
| 0021f140 | `bcmPanelDestroy` | same | `sBcmPanel = NULL`; caller `bcmDestroy` |
| 0021f410 | `bcmPanelDraw` | same | draws the wheel/panel; caller `bcmDraw` |
| 001fdf10 | `bpRootGetCommandResult` | `src/Main/Battle/Panel/bp_root.c` | fills a `BpRootCommandResult` from the panel; caller `btlEffectUpdateBattleCommandCalcTask` |
| 002bf3f0 | `btlEffectCreateBattleCommandCalcTask` | `src/Battle/btlEffect.c` | creates the `battle_command_calc` task and its `battle_command_draw` child (the Update/Destroy callbacks already carry the name) |
| 0021c3f0 | `bpResGetTexture` | `src/Main/Battle/Cmd/bp_res.c` | `gBpResWork->textures[index]` |
| 0029ea20 | `btlMainGetFieldLightSet` | `src/Battle/btlMain.c` | `&gBtl->lightSets[0]`, the set loaded from and faded back into the scene's field ambient/directional light |
| 002a3110 | `btlCameraSetCurveDuration` | same | `curve.speed = duration * 2 * 60 / 2`, `easeT = 0.5`, eased-travel flag; callers forward a duration |
| 0029ea60 | `btlMainGetCommandFieldColors` | same | record's `fieldColorA/B` or `lightSets[0]` packed to RGBA8 |
| 0029ec80 | `btlMainGetCommandCharColors` | same | the same with `charColorA/B` and `lightSets[2]` |
| 0027fc80 | `btlUnitGetPersonaAlphaColor` | `src/Battle/btlUnit.c` | white with the char record's alpha for a Persona unit; passed as `targetColor` of `btlUnit00285d30` |
| 0029a320 | `btlOrderRemoveActionAll` | `src/Battle/btlOrder.c` | repeats `btlOrderRemoveAction` until it fails |
| 002d15e0 | `btlTargetSavePair` | `src/Battle/btlTarget.c` | `old{Command,Specific}Id = {command,specific}Id` |
| 001f07a0 | `brRootUpdateBattleResultDraw0Task` | `src/Main/Battle/Result/br_root.c` | first of the four `"battle result draw"` tasks (full-screen quad, hero panel, sequence) |
| 001f08c0 | `brRootUpdateBattleResultDraw1Task` | same | second, `brPanel002350f0` when flags & 0x400000 |
| 001f0900 | `brRootUpdateBattleResultDraw2Task` | same | third, the same call when that flag is clear |
| 001f0940 | `brRootUpdateBattleResultDraw3Task` | same | fourth |

Notes from the re-read:

- `btlCameraSetCurveDuration`: the argument is a duration (`btlCameraCreateMoveToPacket` runs `packet->duration` through the same formula;
  `btlCameraFrameSweep` and `btlCameraFrameFourPoseCurve` forward theirs). The sibling `002a3160` is the non-eased variant and stays unnamed.
  Its two disagreeing declarations (`btlCamera.c`, `btlVoice.c`: `void*` camera) are the old proto-conflict debt, unchanged; the
  `config/proto_conflicts_baseline.txt` key moved from `func_002a3110` to the new name (same 2 sites).
- `bcmGetSelectedCommand` returns `BcmWork.commandMessageIndex`; the field is the wheel position (0..6, moved by the d-pad in `bcmUpdate`,
  remembered with `datSetAuxData(0x30)`), not only a message index. The name follows what `bpRootGetCommandResult` switches on.
- `bcmCreateSkillList` does more than collect skills: it restores the last chosen skill, builds the panel rows, starts a stream sound
  (`sdkSndStartStream`) and sets state 1. "Create ... list" is the part that is true of all of it.
- The four draw tasks share one task name, so the number is the creation order (`childTasks[0..3]`), like the existing
  `brRootUpdateShuffleRootDraw0Task` / `Draw1Task`.
- The marker comment of `001f07a0` ("Apply field render channels and update runtime subsystems") predates this name and is the
  old description; the body draws (quad, `brHero00263db0`, `brpSeq002737a0`).

## Downgraded (1 of the 34 high rows, not applied)

- **0029ea40 `btlMainGetCharLightSet`** (`lightSets[2]`). `lightSets[1]` is the live character light set: the scene-load function at 0029dfc0 fills it
  from `func_001a09d0` / `K_Scene_GetCharAmbLightColor`, `btlMain0029e420` writes it back to the scene's character light, and
  the fades modify it in place. `lightSets[2]` is only its `memcpy` copy (made there) that the fades restore from
  (`lightSets[1] = lightSets[2]`). Calling `[2]` "the character light set" names the saved copy as if `[1]` were something else, and the
  matching medium row (`btlMainGetLightSet1` for `[1]`) is not applied either, so the pair would read backwards. `[0]` is the live
  field set (loaded from, and faded back into, `K_Scene_GetFldAmbLightColor` / `func_0019fd70`), so `btlMainGetFieldLightSet` stands.
  A name for `[2]` wants the base-copy role in it; left to a later pass with both neighbours.
  `btlMainGetCommandCharColors` (which defaults to `lightSets[2]`) is about the colours of a command record and stays.

## Not applied (scope)

18 medium rows (`bcmUpdateSkillListPanel`, `bcmRefreshSkillListTexts`, `bcmCheckSkillCommandUsable`, `bcmRefreshCommandDescription`,
`bpResGetItemMessage`, `bpResGetCommandMessage`, `bpResGetActionMessage`, `btlMainGetLightSet1`, `btlMainGetCurrentTint`,
`btlMainGetCommandTint`, `btlUnitGetAnimBlendFrames`, `btlTargetActionPacketAddUnitRef`, `btlTargetActionPacketReleaseUnitRef`,
`btlTargetRecordPacketAddUnitRef`, `btlTargetRecordPacketClearFlaggedBuffs`, `brRootCalcExperienceReward`, `brRootAddRewardItems`,
`brRootShutdownSubsystems`) and 5 low rows were left as they are, as asked.

## Registry

- `config/name_sources.txt`: 33 lines appended by `tools/rename.py` (class `inferred`, evidence `inferred: runtime: Orpheus fntrace (...); code: ...`,
  no placeholder name in any reason). 14 older lines of the `gBcm*On/Off` strings that said "used by FUN_001ff890" now say `bcmBeginCommandInput`.
- `config/symbols_recovered.txt`: the three placeholder registrations of renamed functions (`func_0021c3f0`, `func_0021f0c0`,
  `FUN_002a3110`) are deleted, as CONTRIBUTING's "Rules for a change" says; the names resolve through the `// FUN_` markers
  (`tools/symnames.py` rule 2) and no first-party name is added to the retail map `config/symbol_addrs.txt`, which keeps its
  `func_` lines (they are splat's retail map, one name per address). Measured: `configure.py` + `ninja` both checksums OK,
  `link_report` identical.
- `config/proto_conflicts_baseline.txt`: one key renamed (above).

## Gates (all in this worktree, tip of a work branch)

| gate | result |
| --- | --- |
| full `verify.py` vs the baseline report | 14049 rows, 0 status / normalized_diff / size changes (8238 MATCH, 7 NONMATCHING first-party as before); 184 rows differ only in a relocation's symbol *name* (33 renamed callees, same target address, offset and type) |
| plausibility `--gate --callcast --unions --unions2 --puns --launder --argcast --pragmas --rwslots` | rc 0, no PLAUSIBILITY line |
| `name_audit --gate` (includes `name_dupes --gate`, one name per address) | rc 0: every first-party name has a provenance line, every registered address has one name |
| `reloc_audit --gate` | rc 0, 0 functions reference a wrong call target |
| `ninja literals` / `ninja data` / `ninja lint` | rc 0 each (0 mismatches, 0 findings) |
| `defuse_check --gate`, `ninja protos`, `proto_conflicts --gate` | rc 0 |
| `configure.py && ninja` | loadable image sha1 `9203646d...` OK, `SLUS_216.21` sha1 `3929cd7c...` OK |
| `link_report.py` | identical to the baseline at `461f128b3` (251 units, 9396 from C, 3797 from retail bytes, 3 demoted); `linked_report.json` differs only in the 33 function names |
| `pytest tests` | 1106 passed, 4 skipped |

## Orpheus (read-only `git grep` at <local checkout>, submodule `decomp` pinned at `8bbffd94`)

No Orpheus file spells a renamed function by its placeholder (`FUN_`/`func_`) in code or config, and none uses a new name for the P3
function, so a submodule bump is safe for these 33 renames. Files that carry one of the addresses or a new name, all as data or prose:

- address-keyed data (`tools/p3/data/function_state.tsv`, `retail_sigs.tsv`, `callee_arity.tsv`, `addrmap.tsv`): no names, source paths unchanged.
- `tools/p3/data/twinmap.tsv`, `tools/mipsdiff/sigs.txt`: P4 names and P4 addresses (`btlTargetSavePair`, `btlOrderRemoveActionAll`,
  `btlUnitGetPersonaAlphaColor`, `btlCameraSetDuration`, ...) paired with a P3 address in a separate column; the names are P4's, not the decomp's.
- `docs/sif_rpc.md` lines 52 and 117 name `func_001fff40` (now `bcmUpdate`) in a trace table; prose only, not a build input.
- `parked/p4/overrides/001a4800.c` declares `extern void btlTargetSavePair(u8 *target);` (P4's function at P4 `001eb420`, called as
  `btlTargetSavePair(actionBytes + 0x38)`). It is parked; the P3 decomp's `btlTargetSavePair(BtlTarget*)` now has the same spelling, so a
  P4 build that ever links both would see two functions of one name.
- `parked/p4/config/retail_fnptr_words.txt`, `parked/p4/docs/golden_mode/specs/re/*.json`, `parked/p4/tests/tests/item_use_extract.py`,
  `docs/p3/M3-REPORT.md`: addresses only (or a P4 name in an assertion).

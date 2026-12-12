# Recovery inventory 123: Three walkthrough questions: two flag producers and a sound table

US FES, base `d2b9fbd9b5` (601). Static retail data plus matched readers and writers; no playthrough, forced state, or imported script compiler. One positive progression event, one bounded negative search, one repaired C binding. No new names or promotions. See [Fusion](../data-tables.md#fusion) and [Audio](../engine-audio.md) for the edits.

## T-F.N01 — Adamah's fixed room sets the Messiah bit

`FIELD/TABLE/DUNGEONAT.BIN` row 254 at `0xfe0` starts with halfwords 26, 50. `K_FldDungeon_UpdateTask` reads `floorsData[currFloor]` for `K_Field_CreateRootTask`. `K_VPad_InstallFieldScript` copies the PAC member, and `K_Field_UpdateRootTask` in `FLDROOT_STATE_START_FIELD_SCRIPT` runs minor minus 50 for this fixed floor. Use DATA `FIELD/PACK/F026_050.PAC`, first member `f026.bf` at `+0x100` (size `0xd6cc`). Identical member bytes occur in 14 PACs (minors 000–008, 018, 050–053); that does not mean the procedure runs on all those floors. Generated floors use a separate block script.

| Word PC in procedure 0, `f026_050_init` | Control/data flow (BF code starts at `0x4d10`) |
|---|---|
| `0x02`, `0x56` | COMM 215, `K_Cmd_GET_FIELD_SCRIPT_PHASE`. Phase 1 takes another arm and exits. Require phase 2, then return from the two calls at `0x61–62`. COMM 138 earlier supplies the floor to a variable, not a rank test. |
| `0x6b–6e` | COMM 7 on `88+2048+1024+0 = 0xc58`; compare to zero; false branches to `0x89`. |
| `0x6f–78` | Five short pushes, four ADDs: `738+1024+2048+1024+0`. COMM 8 at BF `0x4ef0` calls `scrCommand_SET_FLAG_ON` → `datSetFlagOn` → `datSetFlag(4834,1)`. |
| `0x80–87` | Set `0xc58` too, then COMM 285(29), 294(29,1), 38(25). `scrComuRaiseSocialLinkLevel` increments only ranks 1–9. `gDatSocialLinkArcana[29]` is 21 (Judgment); the BF's message 25 label at `0xd4f0` is `COMU_LV_MAX_MES`, announcing Judgment and Messiah. Neither a successful increment nor message display is a precondition for the earlier write. |

`fclCombineIsResultAllowed` and its inline counterpart accept the unlock for Persona `0x8a` at either rule (VA `0x6a54b0` or `0x6a55c0`). `hmallocApplyCarryOverImport` copies the other save's `0x12e2` bit, including clear, via flagIds[20] (VA `0x5e4dd0`); now it uses the existing name. `kwlnResetGameDataForNewCycle` restores that ID from `sNewCycleCarryOverFlagIds[2]` (`0x5e4f68`). These paths don't consult link rank either.

## T-W4.07 — what was searched for both IDs

No dedicated retail producer located for `0x141e`. This is not a proof of unreachability. The script commands can set arbitrary valid IDs in modified scripts, and a saved flags block can supply either value. There is no evidence here for a particular cinematic toggling the bit.

- **Native.** Followed `datSetFlag`, `datSetFlagOn`, `datClearFlag`, `datClearFlagAll` and array writes, including computed and table-fed arguments. Cross-check: scanning aligned J/JAL targets in SLUS VA `0x100000–0x5a1fff` gives 331, 24, 25, 2 references respectively. The only instruction word there ending in `141e` is `addiu a0,zero,0x141e` at `0x109a98` in the **reader**, none ends in `12e2`. The aligned `0x141e` halfword at data VA `0x60a040` is part of the disc directory entry for `E519_100.PM1`, not a flag. The three aligned `0x12e2` data hits are the two copy lists and fusion rule above.
- **Computed IDs.** Checked the option, link/rank, invitation, condition, key-item and stock ranges and the calendar (`0xbd0–0xbff`) and battle (`0x1540–0x15ff`) clear loops. Shop line, subtype, first-visit and requirement tables don't supply these IDs. The 100 request rows (`0x7cd8f0` → `0x6ad4c0`, count at `0x7cd8f4`) index bases `0x10ff`/`0x1170`; the skill lookup adds 0–23 to `0x1280`. `bpeStartFusionSpellMessage` adds `0x12c0` to **result**, not row index: both SKILL banks' block 2 contains only `0x110–0x121` or zero. The direct skill writes use `sDatPcSkillFlagIndices` at `0x5e3840`, also neither ID.
- **Events and text.** No target halfword in `EVENT/COMUPACK.PAK` (including comuTable.bin #96 scheduled events, #107 date changes and #136 `Comu_FindEventFlag` rows used by PM reader set/destroy), `EVENT/AEGIS_SEQ.BIN` (scenario on/off lists), either item bank or `FIELD/TABLE/COMUTBL.BIN`. The loose `EVENT/COMUTABLE.BIN` has only unaligned `1e 14` in `32 1e 14 0a 05` byte runs; it is not the packed table. Checked ITF tags `0x32`, `0x33` and choice action `0x41` for all bank bases 0/1024/3072/4096/5120, subtracting one from each encoded byte and treating high `ff` as zero. No matching tag: even allowing any length nibble the sole byte candidate was `f0 32` inside voice `SOUND/V278001.AFS`, not a two-argument command.
- **Scripts.** Searched the US disc (SHA-1 `0c596450c0fd021bde3120748ba448a25ffe5fa7`) for `FLW0` at bank start +8, not just files named BF. 628 parsed: 490 PAC, 92 FPC, 40 loose BF, 4 TBL, one PAK and one embedded in SLUS. Read section 2 as little-endian opcode/operand pairs, skipping the extra word of PUSHI/PUSHF. At each COMM 7/8/9 walk back from argument 0 with one value needed: ADD increases demand by one, PUSHS or PUSHI adds its value and decreases demand by one. No label or procedure enters the middle of a recovered expression. No direct literal 4834 or 5150. This catches the assembled bank-plus-index ID above.

| Sites | Test 7 | Set 8 | Clear 9 |
|---|---:|---:|---:|
| Physical | 28,965 | 20,431 | 12,216 |
| Deduplicate by SHA-256 of BF start through end of code (135 distinct prefixes) | 5,731 | 4,907 | 2,668 |
| Of these, not folded | 62 | 0 | 62 |

Only F026's 14 copies set `0x12e2`; no folded site names `0x141e`. Every nonconstant test/clear is `equip_transfer` reading IX[91]. All 99 physical POPIX 91 sites fold to equipment flags `4625–4628` or `4630–4633`. This analysis assumes valid retail indices, unmodified script memory and visible bytecode; it does not exclude unknown aliases or arbitrary save contents.

Both bits are in `SAVE_CHUNK_FLAGS` (tag `0x11`, size `0x2c0`): `datApplySaveChunk` restores word 151 at payload `+0x25c` (mask 4) and word 160 at `+0x280` (mask `0x40000000`). Both initialization paths clear all words. Neither import nor new-cycle list restores `0x141e`. To disprove the negative, watch VA `0x83a49c` bit 30 for a non-restore transition; don't force that bit as proof of a producer.

`H_Snd_PlayBgm` remembers a skipped ID as active. Clearing the flag does not call `H_Snd_StartChannel` or invalidate that ID. `H_Snd_Update` status 3 clears active; an explicit stop also resets the ID. A fresh request then passes, as does switching away and back with the gate clear. The status-4 path resets to −1 before lookup, not a reliable restart. The **intended lifetime** remains unknown; the provisional tag and index now say so.

## T-W4.19 — one path table, two build models

`readelf -sWr build/obj/src/h_sndcom.c.o`: previously the local 36-byte `sSfdDecodePaths` had no caller and six HI16/LO16 pairs targeted undefined `sSndBankFilePaths`. Now they target the initialized 36-byte local `sSndBankFilePaths` (three `HSfdFileEntry`s), covering both request and cache lookup for all three components. `data_audit.py src/h_sndcom.c --gate` checked one table, zero skipped. The original reviewed name fits both the retail path strings and indexed loader.

`readelf -sW build/obj/link/h_sndcom.c.o` now shows LOCAL ABS `005d53a0`. `build/slus21621.lcf` keeps only the unit's text and puts `data1_005a2000.o` in `.data1`; `build/asm/data1_005a2000.s` includes `image.bin` offset `0x4a2000`, length `0x1dd710`. Both before and after, this retained range supplies all nine words and their strings. A normal source build keeping C data uses the edited initializer; the matching link cannot be used to ship that edit.

Orpheus `origin/main` (`e39299a78`, excluding parked/p4): references to `sSndBankFilePaths`/`D_005D53A0` in `UPSTREAM.md`, `config/bounds_ledger.tsv:53`, `docs/p3/bug-classes.md:560`; no old static or flag names used by port code. No port changes made.

## Gates

- `verify.py` vs `merged601.json`: all 14,049 file/address/status rows identical (10,247 MATCH, 3,800 NONMATCHING, 2 STUB, no compile errors). All 19 `h_sndcom.c`, 29 `h_snd.c` and 17 `h_fileSetup.c` functions MATCH.
- Force-split build: loadable SHA-1 `9203646d9aa48ff24eb4ba4b328b02df468a9483`, SLUS `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb`, both OK; rebuilt SLUS also compared byte-for-byte. `link_report` identical (258 kept, 9,396 from C, 3,797 from retail, same three demotions); progress check passed.
- Readability gate passed, zero ratchet totals fell. Named declarations 1,952 → 1,951 (one table instead of two). Provisional/enum checks, name audit/truth/dupes (P4 checkout unavailable), protonames, plausibility including argcast, return, defuse, reloc and prototype/conflict gates passed. No new exemptions. Ninja auxiliary checks passed after supplying the same full report under `build/verify.json` for literals: 367 tables checked, zero skipped. Binding and script checks also passed with the US ISO. Pytest: 1,699 passed, 5 skipped, 16 subtests passed.

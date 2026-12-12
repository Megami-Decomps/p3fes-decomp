# Change one Agi smoke tint

[Engine guide and address key](engine-for-modders.md) · [Effect dispatch tables](engine-effect-tables.md) · [Skill audio](engine-audio.md#skill-sound-effects)

**Worked edit:** In BTL `SKILL/001.BED`, follow side 1, entry 0, child 8. For a tint change, edit just the three RGB bytes at each of these **BED offsets**. Their time order differs from their file order.

| Key in time order | Offset | Original RGB |
|---|---|---|
| Start | `0x443c` | `ff b4 3c` |
| Middle | `0x4444` | `dc 46 00` |
| End | `0x4440` | `24 00 00` |

`mdlEffectSamplePackedColor` sees mode 1 at `0x4438`: the file stores **start, end, middle**. It truncates the fraction at `0x4448` (about 0.452) times the lifetime (25), putting the split at age 11. Leave the fourth byte of each key, fraction, opacity (`0x445c` = 255), fades, texture and timing intact. Opacity is not taken from the RGB words.

## Why this file?

`btlLoadResourceDescs` in [battle.c](../src/Battle/battle.c) walks `gBtlResDescs` (VA `0x692d40`, stride `0xa8`). `btlLoadResourceDesc` copies the [length-prefixed blocks](engine-audio.md#encounter-music-selection) of one file. Several unrelated lookups use the skill ID. For Agi it is 1.

| Lookup | What it controls |
|---|---|
| BTL `BATTLE/SKILL.TBL` or `SKILL_F.TBL`, block 1 at file `0x4f4` → `gBtlSkillTable` (VA `0x7ce3f8`) | Row `0x4f4 + 44 × skill`. Agi `0x520` has zero at `+0xc`. This halfword is a status exclusion mask, not an effect ID. In the relevant targeting path a nonzero mask requires a non-DOWN bad status and rejects units with any masked status. Only 14 of 464 masks are nonzero in each file. Posumudi's mask at file `0x27b8` is `0xff7f`, leaving poison clear. `+0x11` selects HP math. Neither names a graphic. |
| BTL `BATTLE/EFFECT.TBL`, descriptor VA `0x693088`, block 0 → `gBtlCommandRecords` (VA `0x7ce400`) | 464 rows of 28 bytes, indexed by **skill**, not BED entry. Agi at file `4 + 28 × 1 = 0x20` has flags 8 and light `0x01808080`. Even the local called `effectId` in `btlActionUpdateStateRoundUp` receives `btlMainGetCommandLightColor`, not a file ID. |
| Shared cast formations | `btlEffectUpdateLoadPacket` reads BTL `SND_BENC/BTLEFF.BIN` by ordinal, or loose `BATTLE/EFFECT/*.BED` with `flags2` mask `0x4000000`. `gBtlEffectBedPaths` starts at VA `0x696c80`; slots 28–30 start at `0x696cf0` and name `HATUDO_S.BED`, `HATUDO_H.BED` and `HATUDO_P.BED`, also members 28–30 of the archive. Check `btlBossGetSkillFormationSlots` for overrides. |
| Executed skill | `btlTargetCalcActionResults` can replace inputs `0x112` and `0x115`; the original ID still classifies fusion spells. `btlActionUpdateStateSkill` supplies the **executed `specificId`** to `btlEffectFormatSkillBedPath`. Hex `%03X` selects `SKILL/001.BED` (Agi) versus `002.BED` (Agilao). `resourceFlags` bit 0 redirects to `BATTLE/BTL_TEST.BED`. The SE is separate. |

## Walk from formation to particle

The retail `001.BED` at BTL `0x4bb9000` is a `0x15b70`-byte **NORMAL file**, not an archive member. [btlFormation.c](../src/Battle/btlFormation.c) assumes a successful cache lookup in `btlFormationUpdateNamedPacket`. It ignores the returned size. `btlFormationCopyRecord` copies the first `0x630` bytes and resolves references before `H_Cdvd_Destroy` releases the request. Validate each offset externally, using the unmodified file rather than relocated memory.

1. **List.** Two `0x314`-byte blocks start at `side × 0x314`; each list starts eight bytes into its block. Set `L = 8 + side × 0x314`. Read the `u16` count at `L+8`; entry `i` is at `E = L + 0x14 + 0x18 × i`. Check the 31-entry capacity. Agi side 0 is empty; side 1 at `0x31c` begins `30,3,3,30`, with three entries.
2. **Entry.** Kind `0xfe` skips the entry. For `0xff`, word `E+4` packs a previously resolved block and entry: `word >> 5`, `word & 31`. Neither range nor build order is checked. Otherwise `E+4` is a BED-relative root offset, replaced by a pointer in memory. In 512 `BED400` skill files, counts range from 0 to 4 per list and all 879 counted entries have kind **7**. That is unrelated to texture mode 7. [Placement](engine-effect-tables.md#placement) uses a separate byte at `E+8`.
3. **Root.** Entry 0 at `0x330` gives `R = 0x630`. `mdlEffectBuildFromResource` takes a live-pointer branch if `R+0x8c` is nonzero. Here it is zero. The count at `R+0x80` is 15; `R+0x88` gives table offset `0x90`. Choose **child 8**, not the first `P-SMOKE`: `R + 0x90 + 8 × 0xc0 = 0xcc0`.
4. **Child.** Flags at child `+0x98` are zero. Mask 1 would make `+0x90` a previous-child index instead of an offset; mask 2 on a direct child can borrow secondary data during construction. Here the primitive lies at `R + 0x3db0 = 0x43e0`.
5. **Primitive.** With null allocations, nonzero offsets at primitive `+0x10` and `+0x20` are **primitive-relative**, giving `0x440c` and `0x4500`. At `+4`, `+0xc`, `+0x1c` the selectors are **1, 1, 7**: particle, wave emitter, TLP animation. The first color key is `0x440c + 0x30 = 0x443c`. See the [primitive](engine-effect-tables.md#primitive) and [emitter](engine-effect-tables.md#emitter) tables for the two dispatches.

A loose DATA `FIELD/EFFECT/DNG00.EPL` starts directly at the root. In BTL `BATTLE/CUTIN/PER_EFC0_03_00.BIN`, members 3 and 4 are roots at archive `0x37600` and `0x37940`. Do not apply the BED list offsets to them.

## If the change is hard to see

**Check the packet waits.** `btlPacketRegister` runs initialization: named mode 0 requests immediately, mode 1 on update. Wait 4 passes when the parent UID is absent from the wait-target set; 5 also passes while it is updating. Neither proves destruction. The cast waits on BED and SE. An ordinary hit can follow a camera packet; without one it waits on the loads or, under command mask `0x2000`, `waitUID`. A replacement path needs space for its terminator; `btlFormationCreateNamedPacket` requests only `strlen` extra bytes before copying the string.

**Separate the clocks.** `btlFormationGetSideLifetime` uses list 0 `+0` or list 1 `+0xc`. Unfrozen elapsed time steps by two; the fade threshold `2 × lifetime − 13` is 47, first reached at 48. `btlFormationIsDurationElapsed` instead doubles the duration at list `+4` (6 here; substitute 2 if the doubled value is below 1). Entry work requires a counter **greater than** its start frame. With both `0xc00` bits set, packet timing can run without creating formation work.

**Check the emitter.** `ParticleCreateFromSource` caps primary count at 300. Here `2 × 11 = 22` primaries yield `22 × (2 × 2 + 1) = 110` samples. Parameter `+0xbc` is zero (direct position path), `+0xbd` is 1 (preroll changes tick-zero emission). With primaries and a secondary block, modes 1/2/4/5/6/7 bind a texture handle, linked group, texture ID, child chain, alternate chain or TLP respectively. Mode 7 shares a reference on clone.

**Check the image sequence.** `TlpCreate` reads `TLP0` at `0x4500`: a 16-byte header (count `+4`, flags `+8`), 13 rows of 16 bytes, then 13 TMXs starting at `0x45e0`, each `0x1440` bytes. Advance by size. Frames last duration + 1 ticks (here one). Mask 1 loops; mask 4 doubles returned scale, applied to billboard height. The flags here are `0x1b`: looping, no doubling. Validate count, dimensions, lengths and tick sums before repacking.

Here each 64×64 PSMT8 image has a `0x40` header, `0x400` palette and `0x1000` pixels. `uttmxCreateRasterFromTmx` requests flags `0x2000 + 0x504`, locks pixels `(0,1)` at `004ce200`, unlocks at `004cde00`, then locks the palette `(1)` at `004cdf30` and unlocks at `004cde40`. Pixels follow all declared palettes; only `256 × 4` bytes of the first palette are copied. `K_Assert` does not reject malformed files.

The alternate transformed path in `ParticleDrawBillboards` uses rotation in `vf10`, basis `vf28..30` and translation `vf31` before projection (640×448, ±2 clip bounds) and four-vertex strip submission. The [draw bucket](engine-effect-tables.md#draw-buckets), camera, inherited tint and blending can all change the final result.

## Check the edit

Cast Agi normally before and after the change. Record the executed ID, packet wait targets, child 8, counter and freeze state, particle age, bucket, inherited tint and final quad. Compare the start, middle and end of the particle's lifetime.

**Edit** the RGB triplets at BED `0x443c`, `0x4444`, `0x4440`. **Do not edit** the skill's status mask, the shared cast formation or the light color to retint this particle.

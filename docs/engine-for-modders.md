# Five engine edits, from selector to consumer

Most of the files below have many users. To change one encounter, actor or command, start with the **selector**: the value that tells the game which record to use. Follow it to the file and the function that consumes the bytes before editing a shared asset.

| I want to change… | Follow this selector | Avoid this shortcut |
|---|---|---|
| [One field actor](engine-field-actors.md) | Room variant → placement or talk row → model type and ID | Replacing a model for every room that uses it |
| [One Agi smoke tint](engine-skill-effects.md) | Executed skill → side → effect entry → child → RGB keys | Editing the skill's status mask |
| [One supporter report](engine-script-commands.md) | Script bank → procedure → instruction → message index | Changing the native handler for every caller |
| [Battle music or a sound effect](engine-audio.md) | Encounter selector → music ID → file, or bank → cue slot → set and sequence | Treating music ID 2 as `02.ADX`, or a cue slot as a bank |
| [The pharmacy BUY list](engine-pharmacy-ui.md) | Shop mode → list callbacks → row → sprite output or glyph | Changing shared pixels to recolor just the selected icon |

References: [effect dispatch tables](engine-effect-tables.md) · [script command index](data/script-commands.tsv) ([column guide](data/script-commands.md)) · [BGM tracks](bgm-tracks.md).

> **What you need:** Your own US Persona 3 FES disc image, a reader for the volumes and archives below, a hex editor and a way to repack or override files for testing. This project does not supply a repacker or game data. Keep a clean copy. Extract the named file, check the original value at the given offset, then change one field at the same width. Reopen the resulting container and compare it with the original before testing.

These are static traces, not tested patches or reports of playback. The source reference is `74ba9f95f7ee978eda89826f710a4547269757e2`. Names are [checkout labels](naming.md), including inferred and provisional names; search by function or address rather than line number. The command index reflects the current checkout. Eight-digit call addresses at [vendor boundaries](vendor-code.md) are hexadecimal guest VAs. They identify calls made by the game, not SDK specifications.

## Reading addresses

- **VA** means a PS2 virtual address in `SLUS_216.21` (SHA-1 `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb`). For the file-backed addresses here, subtract `0xfff80` to get an executable file offset. Runtime work and zero-initialized memory need not have file bytes. Do not serialize live pointers.
- **ISO** is an absolute disc byte offset. **DATA**, **BTL** or **BGM** before a number means a byte offset *inside* that CVM: `0x1800 + 0x800 × inner LBA`, where LBA counts sectors. Add the CVM's ISO start to reach the disc byte.
- **PAC**, **PAK**, **BF**, **BED**, etc. before an offset refer to the named file, starting at zero. A member starts at its payload, not its archive header. `+` denotes a displacement from the stated base. Indices, including member numbers, start at zero. Multibyte fields here are little-endian; `u16` and `s16` are unsigned and signed halfwords, a word is 32 bits. VA columns are hexadecimal.

| Volume | ISO start | Example file | Within CVM | Absolute ISO |
|---|---|---|---|---|
| DATA | `0x47555800` | `FIELD/SCRIPT/FUKA.BF` | `0x471fc000` | `0x8e751800` |
| DATA | `0x47555800` | `FIELD/PACK/F007_001.PAC` | `0x35394000` | `0x7c8e9800` |
| BTL | `0x13c800` | `SKILL/001.SE` | `0x4bcf000` | `0x4d0b800` |
| BGM | `0x37e6d800` | `70.ADX` | `0x8262800` | `0x400d0000` |

## File and command glossary

| Term | What to look for |
|---|---|
| CVM · PAC/PAK | Disc volume containing files · archive inside a volume, with named members in a fixed order |
| FBN · RMD | Field placement records · model stream with chunks such as a texture dictionary and a clump of renderable objects |
| BED · EPL · TLP | Battle formation and its effect trees · standalone effect tree · timed sequence of TMX texture images |
| BF · COMM · BMD | Script bank · instruction that calls a native handler by ID · message records, sometimes embedded in a BF |
| SPR | Sprite pack with texture resources and output records describing crops, offsets and colors |
| ADX · SE · HD/BD/SQ | Streamed audio file · sound-effect archive · header, body and sequence data supplied to a sound bank |

## Who owns the bytes?

`kwlnInitSubsystems` mounts `VOL:` → DATA, `BTL:` → BTL and `BGM:` → BGM. In [h_cdvd.c](../src/h_cdvd.c), the loader normalizes separators and case and matches directories after the four-character prefix. A `VOL:` existence probe does not establish which volume a request will use.

1. `H_Cdvd_BuildVolumePaths` checks up to 200 `sCdvdBtlDirectories` entries to choose the basename's `BTL:` rather than `VOL:` prefix.
2. `H_Cdvd_SelectDirectory` separately searches `sBtlModelDirNames`, then `sGameDirNames`, stopping at a sentinel or 300 entries in each. The corresponding arrays contain **pointers to binary commands**, not strings. At VA `0x5cddf0`, `gBtlModelDirCommands[16]` (`MODEL/NPC`) points to `0x64d110`, `[21]` (`SKILL`) to `0x66c5f0`. At VA `0x5ce780`, `gGameDirCommands[99]` (`FIELD/PACK`) points to `0x621c60`, `[101]` (`FIELD/SCRIPT`) to `0x635230`.
3. `H_Cdvd_Read` selects the directory (volume and command to `00566b08`), opens the basename (`0053c910`), gets a sector count (`0053d968`), requests it (`0053d380`), polls (`0053db90`) and closes (`0053cdd0`). An open failure ends the pass and can leave the request queued. A short read or poll 4 can retry; poll 3 finalizes. **Request state 4 means complete**, not retry. Neither numbering scheme describes the audio poller.

### Path lookup or member number?

**By path:** `H_Cdvd_Request` can reuse the first matching prefixed path regardless of mode. NORMAL registers the whole file; ARCHIVE registers directory + member name until an empty name (the reader supplies a zero tail). `H_Cdvd_CacheFindFile` returns the first normalized hit, not necessarily a member of the pack you just opened. The cache has 256 slots and a 128-byte path copy; a full cache can skip insertion.

**By number:** `H_Cdvd_ArchiveGetFile` can split a NORMAL buffer. Start at header 0, read the byte count at `+0xfc`, take the payload at `+0x100` and advance to `payload + align64(count)` for the next header. Repeat to the desired ordinal. The function returns the **payload address** and writes the **unpadded size** through `*fileSize`. Check the index, every extent and the actual file length yourself, not just the rounded sector count.

Both paths borrow the owner's memory. Keep it alive until consumption finishes. `H_Cdvd_Destroy` defers release to the read pump in every state except QUEUED, even after completion. In the field loaders, `HCDVD_REQUEST_ARCHIVE` (pointer value 1) means use the archive path, **not** a request to poll or free. The archive parser's request view starts at request `+8`, not at the head.

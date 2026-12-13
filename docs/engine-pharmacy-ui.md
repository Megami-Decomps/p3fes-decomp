# Move pharmacy BUY or retint the selected icon

[Engine guide and address key](engine-for-modders.md) · [Script commands](engine-script-commands.md) · [Texture upload example](engine-skill-effects.md#if-the-change-is-hard-to-see)

The list position, icon tint and caption palette have different owners.

| Goal | Edit point | Scope |
|---|---|---|
| Move the pharmacy BUY list | `positions[2] = (42,80)` at VA **`0x6aee70`** in `fclShopCreateBuyListOrCheckNewRows` | Pharmacy BUY, not every matching pair of coordinates |
| Retint the selected icon | Four color words at **PAK `0xaf174`** in DATA `FACILITY/FCL_DRUGSTORE.PAK` | All users of packed `i_shop_icon01.spr` output 27, if that copy supplies the cache hit |
| Change only Medicine in pharmacy BUY | In a mod, guard the row decision in `fclShopDrawListRow` by shop mode, BUY list kind and item ID 4001 | One item without changing its classification, other rows or shared pixels |

## Find the owner and wait for the right layer

`fclShopScriptOpen` parameter 0 = 2 selects the pharmacy. In [fclShop.c](../src/Event/Fcl/fclShop.c), each `NmNodeDesc` begins with four callbacks, work size and inline name. Look up by key; the gaps between templates are not a stride.

| Node | Key | Template VA | Create VA | Destroy VA | Update VA | Draw VA | Work bytes |
|---|---|---|---|---|---|---|---|
| LOAD | 16 | `0x6a6fc0` | 3e87c0 | 3e8830 | 3e8860 | 3e8e10 | `0x60` |
| ROOT | 1 | `0x6a7040` | 3e90b0 | 3e9160 | 3e94f0 | 3e96f0 | `0x14` |
| BG | 13 | `0x6a75e0` | 3efbc0 | 3efc20 | 3efc60 | 3efca0 | `0xc` |
| BUY | 2 | `0x6a7070` | 3e9970 | 3e9a90 | 3e9af0 | 3ea4d0 | `0xe8` |

ROOT reserves `0x14` bytes. Distinguish screen work, node work and command-list item data.

1. **Load.** `fclShopLoadNodeUpdate` follows schedule 2 (VA `0x6a6a90` → `0x6a68b0`): scene `(8,4)`, package, sprite sets, message file in slot 0, BG layout. A nonzero scenario prefixes package and message basenames with `AGS_`. In the Journey PAK, members 8–12 are SPRs at PAK `0x63d00`, `0xa4d40`, `0xa9140`, `0xad740`, `0xae180`; member 13 starts at `0xb43c0`.
2. **Wait for the sprites.** The game looks up normalized **paths**, not those ordinals. `fclSpritePackLoadSets` counts enqueues, not completed rasters. `kwlnRootUpdate2DDrawBeginTask` runs the sprite pack update at 2D draw begin. Keep the source alive; `fclShopReleaseResources` frees the packs before releasing the archive.
3. **Select BUY.** `fclShopUpdateSequence` interprets ROOT result 1 as state `0x2c`, BG target 2. `fclShopBuyNodeInit` sees `0x2c` synchronously and chooses option 0 **before** the sequence sets poll state `0x2f`. This result is not a BMD index.
4. **Resume the node.** BG events are `(frame,row,operation)`. Track 0 `(1,4,5)` resumes ROOT. Pharmacy track 2 (VA `0x6b09e0` → `0x6b0890`) event 8 `(0,4,6)` goes to layer row 4, node 5 (`0x6b0740` → `0x411340`). Operation `+6` doubles as message type. `fclShopBgResumeNodeByMessage` calls `fclShopBuyNodeResume(0)`, clearing BUY mask 2 for update and draw. On a null tick, layer result 0 continues animation, 1 clears the layer's own mask 2, 2 deactivates it.

## Find Medicine after sorting

In [fclShopMisc.c](../src/Event/Fcl/fclShopMisc.c), `fclShopCreateBuyListOrCheckNewRows` requests `0x58` extra work bytes and five visible rows at pitch 26. Check `firstIndex` at the first stock scan: only the fallback visibly seeds it with zero. Catalog and secondary stock use generation tags `0x100` and `0x200`; `0x2000` suppresses duplicates. Social-link tiers do not run for mode 2. Check stock, level, date, funds, owned count and discounts before predicting a row.

Medicine (4001) starts the first Journey catalog group at VA `0x6aa790`. `fclShopMakeItemFromId` uses category 4 → DATA `EVENT/ITEMTBL.BIN` block 6, file offset `0x5a58 + 28 = 0x5a74`. Word 0 (`0x80000`) gives attributes `0x440d`; word 3 is the price (300). The low three bytes of word 0 are not padding for this reader. With just this group and no discount, `fclShopCompareListRows` breaks the tie by descending ID: 4032 precedes Medicine, which is **second**.

`nmCmdListSortItems` reindexes from 1. An item's index is at `+0xc`, its custom data at `+0x1c`. Visible row = item index minus top index. `nmCmdListDraw` draws the panel first and walks rows through `onCheck`; returning zero keeps the node.

## Position, animation and selection

The mode-2 callback cells at VAs `0x6aee08`, `0x6aee28`, `0x6aee48` select `fclShopListUpdateDrugstore` (`0x3fa800`), `fclShopListDrawPanelDrugstore` (`0x3f45e0`) and `fclShopListDrawRowDrugstore` (`0x3f8e10`). Entry lasts 20 frames, exit 10. For frames `f = 1..4`, panel X offset is `−160 + 40 × f`. Rows stagger separately; measure the final position with the list fully shown.

| Pack entry | Set 0 output | Position before the output's own displacement |
|---|---|---|
| `0x26` | 121 | Backdrop follows the panel with pack offset `(−22,−34)` |
| `0x27` | 122 | Cursor offset `(+373,+1)` from its row; 12×30 with left extension 383 |
| `0x28` | 123 | Track `(−21,−11)` from the tilted slider origin |
| `0x29` | 124 | Knob `(−19,4 + 104 × topPos / 65535)` from that origin; 104 = four row pitches |

`fclShopDrawListRow` requires row mode mask 1 set **and** list mask 1 clear for the selected look, even during fades. In `fclShopDrawSlidingStock`, list mask 1 also hides the fully shown cursor sprite. Only the fading cursor sprite ignores it.

## Resolve the icon output

The mode-2 descriptor at VA `0x6a9930 + 16 × 2 = 0x6a9950` points to five set names (`0x6a78a0`) and 90 eight-byte entries (`0x6a82c0`). Entry 0 uses set 2, frame 0. Add `2 × (attrs & 255) + selected`: for Medicine, `2 × 13` gives output 26 or 27. Validate the entry, signed set index and final frame independently.

Member 12 at PAK `0xae180` matches loose DATA `FACILITY/I_SHOP_ICON01.SPR` byte for byte. Check which copy owns the cache hit. Within the SPR, the counts at `0x14` and `0x16` are 1 resource and 61 outputs. Directory rows start at `0x20`, stride 8, with an SPR-relative offset at `+4`. TMX resources come first (32 runtime slots), then outputs pointing at `0x80`-byte records.

| State | Directory word → output record | Crop at `+0x54` | Four equal colors at `+0x64` |
|---|---|---|---|
| Ordinary | SPR `0xfc` → `0xf10` | `(160,32,192,64)` | `0x0a1e2880` |
| Selected | SPR `0x104` → `0xf90` | `(160,32,192,64)` | `0xbed2ff80` |

The selected tint starts at `0xae180 + 0xf90 + 0x64 = 0xaf174` in the PAK. **Both states sample the same pixels.** TMX0 at SPR `0x20a0` (256×128 PSMT4) has its palette at `0x20e0` and pixels at `0x2120`. Upload reverses that order. Validate magic, format, spans and quadword alignment yourself; the scratchpad copy drops a partial quadword.

`campD8MakeSprite` links the node; `campD8DrawSpriteNode` draws it; `campD8FreeSpriteNode` unlinks and frees it. Check texture `+0x14`, flip masks 1/2, displacement `+0x44/+0x48`, overrides and nonzero scale divided by 4096. UVs use right/bottom minus one; geometry uses differences. Only the first nonzero extension (top, bottom, left, right) wins. Textured channels scale by `255/128` and cap at 255; mask 8 selects raw untextured colors.

## Caption, price, help and confirmation

**Caption.** At `(x+32,y+1)`, `datGetItemName` follows VA `0x5e2704` → `0x5e1a20`; the rank argument `kind=2` is ignored here. The font slot is **1**. Palette 5 is ordinary, 6 selected, 1 selected and highlighted. `frFontLoadDefaultFont` initially copies slot 0 (DATA `FONT/FONT0.FNT`) to slots 1–5.

- `frFontSlotLoad` skips `dataOffset + 64 × entryCount`, two optional length-prefixed blocks, then `4 × glyphCount` bytes. FONT0–3 counts at `+0xe`: 506/454/454/340. Halfwords `+0x10/+0x12` are 32/32 in FONT0–2 and 24/24 in FONT3. [frFontGetFileGlyphWidth and frFontGetFileGlyphHeight](../src/_frFont.c) read them (VAs `0x3b1a28`, `0x3b1a58`), but `frFontAllocRasterRef` ignores those arguments. **Draw heights** come from `gFrFontSlotHeights` at VA `0x7cd4f8`: `32,28,26,24,22,12,32,32` for slots 0–7. Slots 1 and 2 thus use 28 and 26, not 32.
- `frFontCreateGlyphNode` maps space to `0x1f7`, ordinary printable ASCII to code minus 32, higher codes via `t = ch − 0x8080`, `((t & 0xff00) >> 1) + (t & 0x7f)`. An index at or above count falls back to `0x147`. M is index 45, bearings 6 and 26 at FONT0 `0xbe`. With bearings enabled, advance truncates `(26−6+2) × 28/32` to 19 pixels. For the shown second row with the first item at top, anchor `(74,107)` puts the first quad at X `74 − 6 × 28/32 = 68.75`. Glyph X uses sixteenths and Y eighths, not menu-origin units.
- `frFontGetGlyphRaster` keys by glyph and palette, not slot. On a miss, `fmGslContDecodeRun` uses FONT0's compressed block at `0xc44`, six-byte tree nodes at `0xc64`, offsets at `0x1618` and bits at `0x1e04`. The pair at `0x16cc` gives `[39929,40918)`, low bit first. M decodes to 512 bytes; bound the output externally.
- [frFontRasterUploadGlyph](../src/frFontRaster.c) uses `sFrFontRasterNibbleSwizzle` at VA `0x6a28f0` (128 `u16`s, `0x100` bytes). Destination nibble = `T[(y%8)×16 + x%16] + 128×(y/4) + 32×(x/16)` with integer division. The 32×32 coordinates cover 0–1023 exactly once. Pixel lock `(0,9)`, palette lock 1. `sFrFontRasterPalettes` at VA `0x6a2130` has nine `0x40`-byte rows (`0x240` bytes), indexed unchecked. The upload copies one row; palette 6 starts at `0x6a22b0`. Dropping the last reference does not evict the entry; `frFontRasterEvictExpired` ages it out.

**Price.** `fclDrawNumber` uses sprites, not caption glyphs. Selected 300 at `(x+364,y+11) = (406,117)` starts at X 367. Flags 9 mean right alignment and thousands grouping. Style 1 spacing is 13 pixels; digit 3 uses `CAMP/FONT/I_FONT02A.SPR` output 3 at SPR `0x258`, crop `(47,2,61,17)`.

**Help.** `datLoadHelpAndItemTables` installs by path. `nmHelpMessageDrawWithFlags` maps item category 4 to handle-table **slot 5**, record 1. DATA `HELP/DATMSG.PAK` member **4** starts at PAK `0xcf00`; BMD `0x20 + 0x74c` → `item_4001`. Require index below count, relocate only once and retain the backing BMD.

**Confirmation.** Quantity phases 3/4 hide the cursor. `fclShopQuantityPanelUpdate` puts the total in string slot 0, then requests BUY message 4 and choice 0. Dialog type 4 uses frame kinds 10/11, VAs `0x6a1cb8/0x6a1cbc` → `itfPnlDrawDialog`/`itfPnlDrawDialogChoice`. `FACILITY/I_MES_WIN01.SPR` supplies the pieces. Choice corners at VA `0x6a2080` begin `(200,225)`; output 20 adds `(5,5)`. These are not list positions.

## Check the edit

Open BUY before and after one change. Record cache owner and readiness, first stock cursor, sorted IDs, top and cursor indices, masks, fade frame and final vertices. Compare both selection states, then enter and cancel quantity selection.

**Edit** `positions[2]` for the list or output 27's colors for its selected tint. **Do not edit** shared pixels for a one-state change or use the caption's first quad as the list origin.

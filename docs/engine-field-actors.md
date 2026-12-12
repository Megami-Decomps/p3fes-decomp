# Redirect one field actor or find its texture

[Engine guide and address key](engine-for-modders.md) · [Script commands](engine-script-commands.md) · [Audio](engine-audio.md)

**Worked edit:** In DATA `FIELD/PACK/F007_001.PAC`, variant 002, the first actor's model ID is the little-endian `u16` at **PAC `0x46e1e`**. Its original bytes are `33 00` (51 decimal). This is a placement choice, not a texture index. Check that the destination model works with the actor's animation and that this variant is the one the game loads.

## Find the active placement

`K_Field_UpdateRootTask` calls `K_Fldrc_RequestFldPac` for `FIELD/PACK/FMMM_NNN.PAC`, keyed by major and minor field ID. `MT_Scene_Load` can reuse a matching scene outside majors 20–28. On a cache hit, a changed variant starts FBN reload (state 30); a changed alternative minor schedules environment reload (40), via state 32 when both change. Those numbers are states, not frame delays.

`K_Fldrc_Init` uses states 5, 6 and 7 to request the FBN, start models and place them. On a boss floor the first two steps use slot 0 and the scene IDs; placement still walks the resources. In [k_fldFBN.c](../src/Kosaka/Field/k_fldFBN.c), `K_FldFBN_RequestFbn` and `K_FldFBN_StartNpcModels` distinguish two cases:

- **With a PAC:** look up `field/pack/fMMM_NNN_VVV.FBN` in the path cache. A miss can finish without a spawn or loose-file retry.
- **Without a PAC:** probe `field/data/` and poll the loose request if present.

`F007_001.PAC` starts at ISO `0x7c8e9800`. Member 15 (variant 000) has no NPCs. Member **17** (`f007_001_002.FBN`) starts at PAC `0x46e00` and spans `0xf8` bytes. Its six header words in hex are `12345678 10001 2 70 0 60`: a `0x18`-byte header, two `0x70` nodes and no `0x60` markers. `FbnCreateModels` steps by the compiled struct sizes; `K_FldFBN_PlaceNpcModels` uses the recorded node size. Make sure they agree.

| First node at PAC `0x46e18` | Value | Role |
|---|---|---|
| `+4` | `5` | Model type: NPC |
| `+6` | `51` | Model ID within that type |
| `+8` | `0xc02` | Packed scene resource: kind 3 shifted left 10, local ID 2 |

Leave saved editor pointers and the scene resource ID alone. Across 433 field PACs, 907 FBNs use these strides; 62 of 5,303 nodes directly request `(5,51)`. A replacement RMD can affect those and other users.

## If there is no direct model ID

**Talk-table anchors.** In game mode `(4,0xffff)` is a placeholder. Match the **packed** resource ID. Both talk tables can supply `(areaId,roomId)` as model type and ID unless both are zero. Metadata source 1 or 2 tags the borrowed A or B record. Check the total number of models appended against `recordCount`; the loops do not visibly enforce capacity.

- **A:** `K_Data_FindCurrentPackRecord` checks the date, time and pack flag (−1 or **set**). `K_Data_GetNpcTalkGroup` walks `0x20`-byte rows after the pack rows; first halfword `0xffff` separates groups. The A flag must be −1 or **clear**. In `F006_001.PAC`, member 11 row 9 at PAC `0x1e1c8` is an anchor. Member 1 `n006_001.bin` starts at `0x1ac00`; the second pack row at `0x1ac40` selects group 1. After 21 pack rows, the delimiter at `0x1aee0` leads to `0x1af00`, which can select `(5,4751)` → `N04751.RMD`.
- **B:** In DATA `FIELD/TABLE/COMUTBL.BIN`, skip the specified number of delimiters. `K_Data_FindActiveComuRecord` searches backwards within the group, testing map, date and `lastTime`, rejecting exclusions and requiring a set flag. One anchor need not have a permanent model.

**Party members.** `K_FldUnit_LoadPcModel` caches the model in slot 0 or party index + 1. `K_FldUnit_CreatePcUnits` leaves ownership with that cache. If spawned, PC 2 at school or in the dorm uses `(9,0x0200)` → BTL `MODEL/FIELD/FC_02_00.RMD`. `(1,2)` uses the battle pack instead.

**Scripted spawns.** In `F051_002.PAC`, member 0 `f051.bf` starts at PAC `0x100`. At **BF** `0x5380–0x53b0` the script pushes 6 then 2; COMM 313 starts model `(2,6)` and returns a guest pointer. It pushes 3 then the pointer; 314 polls and returns a scene resource ID. Finally 100 then that ID go to 501: **100 is a shadow radius**. The model comes from BTL `MODEL/PACK/EM006.PAC` (RMD at PAC `0x100`, SE at `0x41a80`).

For a separate 5F example, [follow the guardian from spawn to hit, encounter and return](modder-joins.md#guardian-floor).

## Resolve the actual filename

`mdlCreateAndResolvePath` searches the type list backwards by **original ID** first. A match can still be loading. `mdlStreamRead` later looks for a completed source; `mdlCopy` clones the clump and shares animation and track references. A hit bypasses the date, outfit and flag decisions below. Use a cold load to test filename changes.

On a new type-5 request, follow [mdlFile.c](../src/Graphics/Model/mdlFile.c) in order:

1. `mdlFileDecodePcModelId` decodes placeholders 60000–60399: hero, then three party slots, in groups of 100; variant = ID modulo 100. `mdlFileResolveNpcModelPath` handles category 0, weapon and scenario exceptions before the ordinary category lookup. `gMdlNpcCategoryModelIds` at VA `0x69b0d0` contains 11 `u16`s: `0,46,96,146,196,246,0,346,396,446,497`.
2. `mdlNpcRemapModel` applies four six-byte `(flag,from,to)` rows at VA `0x69aee0`. Flags `0xb00` through `0xb03` remap `1→2`, `37→43`, `33→34`, `36→35` respectively.
3. `mdlFileFormatNpcModelPath` searches 190 seasonal `u16` IDs at VA `0x69af00`. Row 17 is 51. Days 57–178 since April 5 select BTL `MODEL/NPC/N00051A.RMD`, otherwise `N00051B.RMD`. Nonseasonal IDs use `N%05d.RMD`. There is no missing-file fallback here: even seasonal row 81 (ID 2157) lacks both files.

## From model stream to draw

Type 5 normally reads a whole RMD. Types 1 and 2 can split a pack by ordinal. In BTL `MODEL/PACK/BC002.PAC`, member 0 is the RMD (PAC `0x100`, length `0x7c57d`), member 1 the ACX (`0x7c780`). `BC002A.PAC` shares the model but not the cue. In `mdlCreateAndResolvePath`, `mdlStreamRead` precedes `mdlStreamSetPacked`: a request already complete at its first poll would be read as one whole RMD. No trace establishes that a type-1 or type-2 load reaches that condition.

`mdlStreamAdvance` waits, opens memory, parses (with a retry-poll state), waits for asynchronous results when needed, then releases the list, stream and request. Cue polling and installation still follow. Three checks help distinguish a bad asset from a different draw path:

1. **Stream boundaries.** In `N00051B.RMD` (ISO `0x127bd800`), walk a 12-byte `type,size,version` header plus payload **without PAC rounding**. Capacity 20 is at RMD `0xc`; dictionary `0x16` at `0xe`, UV `0x2b` at `0xc91e`, clump `0x10` at `0xc9de`, with four atomics and 20 later animations. In `mdlStreamParseChunks` asynchronous substreams run from just after the header through EOF. Texture/UV jobs 8/7 finish before clump job 2. A later `0x2b` may be track data; `0x23` is read directly. [hsfdAsyncWorkerMain](../src/h_sfdply.c) passes streams to `RwTexDictionaryStreamRead` and `RpClumpStreamRead`. Worker wakeup is not completion: retain the source through `mdlStreamPollRequests`.
2. **Texture identity.** Native child `0x7dda` names `c_yukari_t03` at RMD `0x7e06`; material `0xf866` → texture `0xf89a` → name `0xf8c2`. Keep the names paired. Season A instead uses `fc_yuknatufuku_t03` at RMD `0x7e0e` and `0xf8ce`. `K_Scene_AppendTextureToList` gets the texture manager (`004d11f0`), looks up names (`004d1170`) and adds absent ones (`004d1110`). Only new names enter cleanup tracking. `K_Scene_DestroyTextureList` looks them up again. Dictionary destruction alone does not identify the retained texture.
3. **Visibility.** `mdlSetupLoadedClump` handles hierarchy, skins, animations, UV tracks and material color backups. Placement waits for the models and base; the low ten resource bits identify the NPC. Versions above `0x10000` take the record's shadow byte, otherwise 3. `mdlDraw` needs STREAMDONE, NODRAW clear and positive alpha. Priority 2084 splits opaque NPCs by lighting; 4183 draws translucent NPCs, sorting only on request. Check the base model and helper effects separately.

`K_Clump_CollectMaterialFlags` promotes wall kinds below 2 before ranking `0,1,7,8,5,6,9,2,4,3` low to high. Categories 0–9 map to lists `0,0,3,7,8,1,2,4,5,6`. `K_Clump_CreateBuckets` can return null when only list 0 is used and no atomic disables fog. On the plain path `K_Clump_RenderAtomicIfVisibleCb` can call `atomic->renderCallBack` after the `0x04`, geometry and frustum checks.

### What crosses the RenderWare boundary

On the asynchronous ready path, the game visits textures, destroys the source dictionary and closes the texture substream. An existing name (ASCII case-insensitive) skips transfer and list insertion. Otherwise transfer moves the texture to the current dictionary without taking an extra reference. The game records its **name**. Destruction visits the entries still in the source dictionary.

With lookup initialized and the dictionary unchanged, a successful material lookup takes a reference to the first matching texture. Release returns if the decremented count is positive. Main teardown looks up each listed name again and releases that result, then closes the main stream later. A saved name does not pin texture identity. Follow `mdlManager.c` and `K_Scene_AppendTextureToList` in `k_sceneDraw.c` for this path.

For category 5 (list 1) and 6 (list 2), the corresponding draw gate and frustum test still precede the callback. Nine gate words at `0x7cc1e4..0x7cc204` start at one in the executable; they can change. Both lists request GS ALPHA `0x44`. List 1 requests TEST `0x715fb` (alpha ≥ `0x5f`, framebuffer only on failure). List 2 requests `0x707fd` in field-shadow mode (> `0x7f`, keep on failure), otherwise `0x735fb` (≥ `0x5f`, RGB only on failure). These are requested states, not a prediction of the final pixels.

## Check the edit

Cold-load the same room before and after the change. Record the variant, each successful setup, clone source or resolved path, texture-manager hit, selected material, alpha pass and actual callback target. Revisit a second room that uses model 51 as a control.

**Edit** the chosen placement's model ID (or the eligible talk row for an anchor). **Do not edit** a shared RMD to redirect one placement.

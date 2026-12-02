# Prototype unification 2

Batch goal as in `prototype-unification-1.md`: one name and one truthful prototype per function, repo-wide, every function's status and nd
unchanged. Numbers are as of the batch tip (see the last section); every family below was verified against the full
report of the head it started from (`tools/report_cmp.py`: 0 differences, 0 COMPILE_ERROR).

## New and changed tools

| Tool | Use |
|---|---|
| `tools/unify_retype.py` | `unify_retype.py UNIT...`: compiles the unit, and for each `illegal implicit conversion` between an integer and a pointer retypes the integer scalar local (or file-scope static) the statement names to the pointer type the compiler printed; keeps an edit only when the error is gone; restores the unit if it still fails. Parameters, struct fields and `extern` data are never touched (reported, not edited). Measured on the bp_tex family: 8 of the 20 hard units compile after it, with `void*` locals |
| `tools/auto_unify.py --retype --keep-status` | group mode: try the retyper before keeping a unit on its own declarations; let a unit whose status moves keep its own text (never the definition's unit). **Known gap**: in the 30-address bp_tex group run the retype step printed nothing and every failing unit was kept, while the same units retyped fine standalone after `unify_prep rename`: run `unify_retype.py` per unit (see `build/fam_rename.py` / `fam_run.py` pattern: rename every family spelling in the unit, then retype) until that is found |

Scratch helpers that proved useful (not committed, easy to recreate): an EOL-preserving replace (`sub`/`delete_line` that match `\r?\n`, so a mixed
CRLF/LF file keeps every line's own ending) and a per-line EOL restorer (`difflib` against `git show HEAD:file`, copying the old ending for every
unchanged line). `unify_prep rename` and `unify_retype` both write a single ending for the whole file: run the restorer after them on a mixed file
(`bp_root.c`, `k_field.c`).

## SDK names registered (one name per address, provenance line, prototype in the shim header)

| Address | Name | Prototype | Header |
|---|---|---|---|
| 004D1260 | `RwTextureRead` | `RwTexture* (const RwChar* name, const RwChar* maskName)` | `rw/rwcore.h` (forward `typedef struct RwTexture RwTexture`; the compact body in `rw/rwTextureInternal.h` is `struct RwTexture {...}`) |
| 004CB270 | `RwFrameUpdateObjects` | `RwFrame* (RwFrame*)` | `rw/rwcore.h` |
| 00494D50 | `RpMaterialSetTexture` | `RpMaterial* (RpMaterial*, RwTexture*)` | `rw/rpworld.h` (b119 definition renamed, still MATCH) |
| 004D0E40 | `RwTextureCreate` | `RwTexture* (RwRaster*)` | `rw/rwcore.h` |
| 004D0F00 | `RwTextureDestroy` | `RwBool (RwTexture*)` | `rw/rwcore.h` (b119 definition renamed, still MATCH) |
| 00493370 / 004933D0 | `RpGeometryLock` / `RpGeometryUnlock` | `RpGeometry* (RpGeometry*, RwInt32 lockMode)` / `RpGeometry* (RpGeometry*)` | **`rw/rpgeometry.h`** (narrow header, see below) |

Recipe that worked each time: rename in `config/symbol_addrs.txt` (or the b119 definition when the vendor body is a MATCH), one `name_sources.txt` line
with the SDK header as provenance, the prototype in the shim header, the raw Ghidra body in `src/rw/rwcore.c` / `rpworld.c` replaced by
`INCLUDE_ASM("rw/rwcore", Name);` (the unit needs `include_asm.h`), the b119 `#define RwXxx func_...` aliases deleted, dead declarations deleted, live
callers moved. `FUN_`/`func_` spellings stay in the raw Ghidra bodies of `rpworld.c`, `rtanim.c`, `rprandom.c`, `rpusrdat.c`, `rwplcore.c`: renaming a name with
live calls inside a NONMATCHING dump moves that dump's nd (measured: `FUN_004a7820` 1822 -> 1842), and nd must not move.

### Callers that stay on their own text, and why (each is an owner-type job)

- `RpMaterialSetTexture`: `Graphics/Effect/eff_afpack.c` (the material is a `RuntimeRenderMaterial*`, a flags/colour mirror of `RpMaterial`), `Main/Battle/Cmd/bpe_main.c`
  (the texture is held as `BpeIconTexture**`, the handle as `void**`), `Graphics/Model/mdlEffect.c` (u32 handles and casts; an earlier batch's file). `RpMaterial` has three competing
  first-party definitions (`effect_mesh_internal.h`, `k_fldrcTwinTypes.h`, `Kosaka/k_clump.c`): fold them before moving those callers.
- `RwTextureDestroy`: `mdlEffect.c`, `Event/mt_evtCardEffect.c` (`EvtMessageWork::loads[]` is `s32` and documented as sound handles but is passed to the destroy as an int),
  `Yajima/y_stparts.c` (`u32 *` texture fields feed `FUN_0041bc90` and `func_001140d0`, whose `u32 *texture` parameters read the raster word through the pointer).
- `RpGeometryLock/Unlock`: `mdlEffect.c` (untyped declarations, `MdlEffectGeometryView*`/`u8*` arguments), `Kosaka/k_draw.c` and `Kosaka/Field/k_sceneDraw.c` (their own mirror
  structs `KDrawRenderObject*`, `KWindowRenderLayout*`). A typed prototype in `rw/rpworld.h` stopped `mdlEffect.c` compiling (identical identifier), so the pair lives in
  `rw/rpgeometry.h`; when those three hold real `RpGeometry*`, move the two lines into `rpworld.h`.

## Other families

- **bp_tex / bp_res** (`func_0021cca0` and the 29 members of `bp_tex.h` / `bp_res.h`): one prototype each; about 30 units moved, the handle locals (`texture`, `frame`, `table`, `resource`,
  `descriptor`, `tex1`...) are `void*` where they held a pointer. 21 units are still on their own declarations (`bai_main`, `bcm_main`, `bp_rush`, `bp_tut`, `bpc_main`, `bpd_main`,
  `bsa_main`, `baus_main`, `bcm_panel`, `bp_root`, `bpp_panel`, `br_lvpnl`, `br_panel`, `br_res`, `brp_param`, `bp_select`, `sfl_ground`, `sfl_psel`, `sfl_psel2` at the group run; eight of
  them moved in the follow-up `868cf3a6d`); what stops the rest is a parameter or field holding the handle (`bp_rush`, `bsa_main`, `baus_main`, `br_lvpnl`, `br_panel`, `brp_param`,
  `sfl_psel*` all fail after the retyper has done the locals).
- **func_0010c3a0** (SFD async dequeue): all first-party declarations moved onto an earlier batch's `include/h_sfd_async.h` (uttmx, h_cutin, h_sndcom, datCalendar, h_fade, h_dbprt, Camp).
- **clndIsDateInRangeFromStart** (0017e5d0): measured. The definition is MATCH as `int` and as `u8`; the only retail caller (Fcl `FUN_00402480`, which passes the s8 calendar fields)
  matches with `int (s8, s8, u32)` and `int (u32, u32, u32)` and moves to MISMATCH nd 35 with the header's `u8` return (the u8 makes the caller mask the result, retail does not). So
  the callers disagree on nothing but the return width, and `int (u32 month, u32 day, u32 range)` is the one prototype (header, definition, both Fcl declarations; the dead
  `_long` pragma alias is gone). The parameter width is immaterial there: the s8 field is already a sign-extended `lb`.

## Measured facts worth keeping

- A typed prototype in a shim header stops compiling any unit that still declares the same identifier untyped (`extern u64 RpGeometryLock;` against a visible prototype is a redeclaration
  error). Where a unit cannot move yet, put the prototype in a narrow header that unit does not include, and say so in the header.
- `RwTexture`, `RpMaterial`, `RpGeometry` forward typedefs repeated in several first-party headers are harmless (mwcc accepts identical typedef redeclarations); `typedef struct X {...} X;`
  after `typedef struct X X;` was avoided (the compact `RwTexture` body is a plain `struct`).
- An `int`-returning callee read by a caller that does not mask the result is `int`, not `u8`: a `u8` return in the prototype adds an `andi`/extension at every call site. The callee still
  matches either way (it returns constants), so the caller is the evidence.
- `h_cutin.c` is a part file of the `uttmx.c` unity (and `src/Event/Fcl/*` of the `fclFacility.c` unity): verify through the root unit; a part file's standalone compile errors are expected.

## Open

- The rest of the bp_tex family (units above) and the `u32` handle fields: `HCdvd` request/file handles in 13 units (`work[0x30]`-style offset arrays in Camp are owner-type work),
  the `003b0970` text-pointer tables, `RpClumpForAllAtomics` callbacks, the packed colour word (no union).
- `nmMesWindowCurrentOpenState` (003C7850, definition `s8`, 625 Fcl matches depend on `s32`): see the measurement note once it lands.
- The census's next families by conflicting units: `func_0010a4e0` (`scrClearTextBox`/H_Snd name clash on one address), `datPersonaGetRow` (u16 narrowing), `kwlnTask*`, `FUN_003b0170`
  (`_frFont.c` has no paired header), `K_Field_Get`.

## Numbers (batch tip `8a2c53ba3` + this note, merged with p3fes-complete `a298bb2b8`)

- Full verify (14047 functions): 9625 MATCH, 4419 NONMATCHING, 1 SIZE_MISMATCH, 2 STUB; first party 7436 MATCH, 0 COMPILE_ERROR; against the previous full report
  the only differences are functions other batches matched in the merges (and the INCLUDE_ASM stubs of the registered SDK names).
- Gates: plausibility `--gate --callcast --unions` 0 new flagged, 0 grandfathered, 0 union findings; `ninja reloc` / `literals` / `defuse` exit 0 (2391 functions in 206 units, 0 mismatches);
  `protos_lint --gate` exit 0 (461 undeclared calls in 70 units; the baseline already matched, nothing to ratchet); `python configure.py && ninja`: loadable image and `SLUS_216.21` SHA-1 both OK;
  `link_report`: 26 matched functions demoted (unchanged).
- Census (first party, addresses with a conflict / conflicting unit-sites): 2563 / 7737 at the start of the batch, 2570 / 7592 at this tip (the address count carries conflicts that merged batches
  introduced; the unit-sites fell by 145).

## Later batches (after the first inventory)

SDK names registered the same way (name, provenance line, shim-header prototype, raw body -> INCLUDE_ASM, aliases retired): `RpLightSetColor` (004944B0, `rw/rpworld.h`),
`RpWorldAddCamera` / `RpWorldRemoveCamera` / `RpWorldAddLight` / `RpWorldRemoveLight` (0049C160 / 0049C1B0 / 0049C3D0 / 0049C480, `rw/rpworld.h`; each returns the world).

Other families, all verified status-identical against the previous full report:

- **001FF430 / bpMisc001ff500** (unit-list lookups): `struct BtlUnit* (u32)` in `Main/Battle/Panel/bp_misc.h`; bp_misc.c's private `BpMiscNode` (a partial BtlUnit mirror) is gone, the five list scans walk
  real `BtlUnit*` lists (`flags3`, `charId`, `id`, `datUnit->id`, `next`).
- **frFont** (`003b0170`, `003b0e20`, `003b0e70`, `003b0d70`, `003b0e90`, `003b1360`, `003b0970`, `003b2c60`): one prototype each in `include/frFont.h` (the `_frFont.c` / `_frFontEx.c` parts
  of the frTagTable.c unity have no paired header, so the owner header is new); 22 units moved, 12 keep their own text. `itfMesManager.c` keeps its two declarations in `itfMesCallees.h` (it passes
  `u32` list handles where frFont.h has `FrFontLineLayout*`/`FrFontGlyphData*`): the owner-type job is to type the three `u32 list` fields of `itfMesManager.h`, the u32 locals and the `u32` list
  parameters of `itfMesCallees.h`, then make `FUN_003b0170` take the pointer.
- **render-state setter pointers (0x00960090/94/9c)**: 62 dead `extern`s removed in three sub-batches. The live users (19 units, 1-8 uses each) call through a pointer loaded once via a private
  cast typedef (`(BpcRenderState*)D_00960090`, `(void (**)(s32, u32))&DAT_00960090`, `u32 D_00960090[]`) or with one argument (`(*DAT_00960090)(0x0e)` in k_sequence/k_fldrc): the SDK macro
  `RwRenderStateSet` reloads the field per call, the honest retype is `RwRenderStateSetFunc` plus `(void*)` on the value at every call. That per-unit work is what keeps `func_0021cce0` returning `u32`
  instead of `RwRaster*` (44 errors in 8 units: every consumer feeds the raster into a u32-parameter setter).
- **nmMesWindow subheader** (`include/nmMesWindow.h`, 12 prototypes, Utils.h types only) shared by nmCmdList.h and Fcl's fclRetailCalls.h; **FUN_003c7e20**: one prototype
  `void (s32 x, s32 y, f32 scale, u32 color, s32 style, s32 effect, s32 category, s32 item)` (it forwards to `FUN_003c7e50`). The Fcl-vs-nmCmdList split that stays, with measurements: `nmMesWindowCurrentAnimFlag`
  (callee only matches as s8, nd 1 as s32; Fcl reads a word), `FUN_003c77a0`/`FUN_003c74e0` (Fcl declares void), `FUN_003c7430` (Fcl calls it unprototyped: `(u64)` demotes five Fcl functions).
- **Return/parameter widths decided by the callers**: `clndIsDateInRangeFromStart` and `nmMesWindowCurrentOpenState` are `int`/`s32` (a u8/s8 return adds a mask/extension at every call site and
  retail's callers do not have it); `FUN_002d6370` is `u32 (s16 commandId)` (the body sign-extends; btlUnit.c's one `u64` call stays on its own text: the typed form moves that NONMATCHING
  function's nd 140 -> 141).
- **Scene transform builders**: `MT_Scene_BuildResMatrix`, `FUN_003b7460`, `MT_Scene_WrapAngles` declared once in `Scene/mt_scene.h`. Superseded for the matrix builder (astra62b): the eight word-pair stores copy a local `RwMatrix` to the hidden result pointer; the function returns the matrix by value, `MT_Scene_WrapAngles` is `float *` (callers pass `float delta[3]` and `(float *)(object + 0x10)`).
- **evtMessageWindowIsOpen** (0039EEE0): `u32 (EvtMessageWindow*)` in `Event/mt_evtMessage.h`; `FUN_00394c30`'s `u32 window` parameter is an `EvtMessageWindow*` now.

## Still open

- The itfMes owner-type job above; the live render-state setter units, then `func_0021cce0` -> `RwRaster*` (an earlier batch's BAUS `002095A0` / `00209C00` wait on it); the remaining bp_tex units (a parameter or
  field holds the handle); `datPersonaGetRow`, `kwlnTask*`, `K_Field_Get`, `func_0010a4e0` (an `scrClearTextBox` name clash on one address).
- Known tooling gap: `auto_unify.py --group ... --retype` did not retype anything in the 30-address bp_tex group run, while `unify_retype.py` run per unit after a family rename did (8 units).

### FUN_00269690 and 003083f0 (last two measurements)

- **opTitle00269690** (op_title mesh allocation): returns `OpTitleMesh*`; `include/Main/Battle/Panel/op_title.h` (new) declares it with the three op_title.c definitions beside it. op_wait.c lost its
  `(void*)` casts, y_stparts's 0x47c field is `void *effect`. The three draw hooks stay on `y_misc_callees.h`'s `(void *)` spellings: `opTitle002699d0` takes `u32 *vertex` and `opTitle00269a10` `u32 *callback`
  while y_stparts passes the mesh and a callback struct, so moving those calls needs the two definitions' parameter types (and bodies) revisited.
- **003083f0** (`u32 FUN_003083f0(DatUnit* unit, u32 skillId)`, datCalc.c): NOT unified, the callers genuinely disagree. Measured with the typed prototype against the full report (bcm_main's three calls and
  btlEfficacy's one passing `unit->datUnit` without the `(u32)` cast):

  | caller | legacy integer argument | typed `DatUnit*` |
  |---|---|---|
  | bcm_main `FUN_00202010` | MATCH | MISMATCH nd 13 |
  | bcm_main `FUN_002025E0` | MATCH | MISMATCH nd 6 |
  | bcm_main `FUN_00202830` (an earlier batch's near-miss) | NONMATCHING nd 16 | NONMATCHING nd 6 |
  | g_data_2.c `FUN_0017b5b0`-style calls (`u8 *record`, `u64 value`) | MATCH | cannot compile (raw record pointer) |

  The approved split (owner `DatUnit*` in a narrow header, the disagreeing callers old-style) needs 00202830 in a unit of its own: an earlier batch's decision. Nothing committed for it.

## Final numbers (tip `a125d6e59` plus this note, merged with p3fes-complete up to the batch before it)

- Full verify: 9712 MATCH of 14047 (first party 7523 MATCH, 91.4%), 0 COMPILE_ERROR; the only differences against each previous report were functions other batches matched and the INCLUDE_ASM stubs of the registered SDK names.
- Gates: plausibility `--gate --callcast --unions` 0 flagged / 0 union findings; `ninja reloc`, `literals` (2425 functions in 206 units, 0 mismatches) and `defuse` exit 0; `protos_lint --gate` exit 0
  (453 undeclared calls in 70 units, baseline ratcheted); `ninja`: loadable image and `SLUS_216.21` SHA-1 both OK; `link_report`: 26 matched functions demoted (unchanged).
- Census (first party, addresses with a conflict / conflicting unit-sites): 2563 / 7737 at the start, 2585 / 7485 now (the address count carries conflicts merged batches introduced; the unit-sites fell by 252).

# Recovery inventory 64: enums-6: the reviewed enum proposals of wave 6 (engine: model / effect system, effects, sys)

(from `p3fes-complete` `96a7611c8b` =; status reference `build/base569.json`: 14,049 functions, 8,238 MATCH + 7 NONMATCHING of 8,245 first-party). Nothing is merged or
published. Sixth enums batch: `recovery-inventory-41.md` .. `recovery-inventory-61.md` have the method (`tools/enum_sites.py` rule table, replacement by value only where the site really is that kind, evidence
per rule).

Inputs (proposals + the reviewers' verdicts, <worktree>): `w6-mdl-enums.tsv` (153 rows: effect draw layers, primitive kinds and slots, RMD chunk ids, flag bits, EPL kinds, the `ARMOR_*` costume
switch, ...) + `w6rev-mdl.tsv` (all enum rows ACCEPT except four RENAMEs: `MDL_EFFECT_SLOT_STOP` and the three `BTL_EPL_KIND_*` names that copy P4 module prefixes); `w6-eff-enums.tsv` (89) +
`w6rev-eff.tsv` (every enum row "review only", names accepted, one duplicate of the mdl batch's slot enum); `w6-sys-enums.tsv` (155 rows in 24 enums) + `w6rev-sys.tsv` (one RENAME,
`H_MEMCARD_RESULT_SAVE_VERIFY_FAILED` -> `_SAVE_ERROR`; the memory card IO results, the pad modes and the GS ids are "review only: read against the code"). The pad masks (`HPAD_BTN_*`, 140 sites)
were named by `w6apply-sys` and are not touched. Every row was applied except the items under "Differences from the review". The wave-6 name batches had landed in for most functions the
evidence quotes, but not for all (the effect dispatchers are still `FUN_003249xx`): the header comments cite retail addresses where the tree has no final name yet.

## What exists now

* `include/Kernel/h_memcard.h`: `H_MemcardResult` (15 values: 0 busy, 100 done, 1 / 2 / 4 / 5 progress and questions, -1 .. -9 the error classes), `H_MemcardIoResult` (the raw libmc2 results the step
  functions switch on), `HMemcardSaveStep` (the 14 states of `H_Memcard_StepSave`), `HMemcardFileKind`, `H_MEMCARD_REQUIRED_FREE_KB`.
* `include/hsndIds.h` (new, included by `h_snd.h` and by units that declare the `H_Snd_*` functions themselves): `HsndBank`, `HsndChannelIndex`, `HsndBankSlotState`, `HsndStreamTaskState`,
  `HSND_BANK_FROM_MEMORY_FILE_INDEX`. `include/h_sfd_async.h`: `HSfdAsyncKind` (10), `HSfdAsyncState` (4). `include/h_sfdply.h`: `HSfdId` = the 44 rows of `gSfdMovieTable` (the stem of each retail file name; the
  existing `HSFD_ORPHEUSAWAKENING` stays as the alias of id 7). `include/Kernel/Kwln/kwlnTask.h`: `KwlnTaskScope`, the 11 `KWLN_PRIO_*` draw skeleton priorities and the three skip ranges of `kwlnTaskUpdate`
  (`KWLN_PRIO_DRAW_FIRST` / `_END`, `_GATE_A_*`, `_GATE_B_*`); `kwln.h`: `KWLN_FLAG_HOLD_DRAW_TASKS`. `include/h_pad.h`: `HPadMainMode`. `src/Kernel/h_malloc.c`: `GsRegisterAddress`, `DmaTagId`.
  `include/h_cdvd.h`: `RTFS_OPEN_*`. `HCHRDP_STATE_UNAVAILABLE` -> `HCHRDP_STATE_LOADED` (`h_chrdsp.h`).
* `include/Graphics/Model/mdlEffectIds.h` (new): `MdlEffectLayer` (9) with `MDL_EFFECT_LAYER_COUNT` / `_BUCKET_COUNT`, `MdlEffectPrimitiveKind` (the 20 populated rows of `gEffectRecordCallbacks`),
  `MdlEffectPrimitiveSlot` (the 13 columns), `BtlEplKind` (13 rows of `gEffKindBlockKinds`), `BtlEplFadePhase`, `TLP_FLAG_*`, `MDL_EFFECT_TEX_*`, the particle caps, `FlashQuadKind` / `ThunderKind` / `RingKind`.
  `include/Graphics/Model/mdlManager.h`: the `MDL_FLAG_*` additions (and `MDL_FLAG_UNK20` -> `_SPECIAL_TRANS`), `MDLANIM_FLAG_*`, `MDLLOOKAT_FLAG_*` (`_UNK200` -> `_SNAP`, the
  mode mask; `_UNK1000` and the low bits keep neutral `UNK` names), `MDL_SHADOW_FLAG_*` (the bits of `Model::shadowFlags`), `MdlRmdChunk` (19), `MdlWpnSlot`, `MdlHelperId`, `MODEL_TYPE_EFFECT`, `MDL_ANIM_SLOT_COUNT` / `MDL_ATTACHED_WPN_COUNT`.
  `include/rw/rpmatfx.h` (new): `RpMatFXMaterialFlags` (the vendor enum the tree's rw headers did not carry).
* `include/Camp/DrawTransition.h`: `GsTransitionDrawMode` / `PositionMode` / `FadeMode`. `include/h_permixefc.h`: `PartyPanelMode`; `src/h_permixefc.c`: `PartyPnlDrawMode`, `PerEfcMixraidState` (replaces the unit's old
  two-value enum), `BtlEscEfectMode`; `include/h_maestro.h`: `MaestroCutInState`; `src/h_perefect2.c`: `PerEfect2State`. `include/Graphics/Effect/effAfterIds.h` (new): `AfterImageCommand`, `AfPackKind`,
  `AfterRibbonLayout`. `include/tmx.h`: `TmxPixelFormat`.
* `tools/enum_sites.py`: 50 new families, 79 new rules; the finders read **signed literals** (a rule's `signed` option: `return -3;`, `case -1:`, `x == -1`; the memory card results are negative). `tests/test_enum_sites.py`:
  4 new tests (39 in the file): the header shapes of all three batches (value sets, the slot vocabulary, the three rejected EPL names, the single-bit flags) and the signed finders.
* `docs/naming.md`, `AGENTS.md` (the tool row), this note.

## Confidence policy (owner decision 12/10) and the confidence table

Every name of this batch is HIGH, MEDIUM or LOW. **HIGH** names are plain. **MEDIUM** names are applied and marked provisional: the header comment of each starts with `Provisional name: <what is unsure>` (the doubtful
word or role, short enough to be the registry tag). **LOW** names are not applied: the enumerator keeps a neutral name (`H_MEMCARD_IO_UNK_13`, `MDL_FLAG_UNK200`, `MDLLOOKAT_FLAG_UNK1000` (its old name), `MDL_EFFECT_KIND_15`,
`AFTER_RIBBON_LAYOUT_2`, `H_MEMCARD_RESULT_ERROR_NEG4` / `_NEG7` / `_NEG9`, `HSFD_ASYNC_KIND_n`) so the literal still goes, and its comment names the proposed word and what would make it medium; two low rows have no name at all and
their sites keep the number again (`HSND_CHANNEL_EVENT_ADX`, channel 3: 5 sites; `FLG_BGM_START_HOLD`, flag 0x141E: 1 site, an earlier commit of this batch had applied both; the four `MC_MSG_DISC_*` roles were never applied).
`docs/notes/enums-6-confidence.tsv` lists every row that is not plainly high: **88 medium** (the last column is the tag phrase), **25 low** (the last column is what would make it medium), **13 raised to HIGH** by this batch
with their evidence (`BTL_EPL_KIND_UNIT_PLACEMENT` / `_CAMERA_MODEL` / `_CAMERA_FOV` / `_RUMBLE` from the w6rev-mdl final-high functions, `RTFS_OPEN_*` from the PS2 fio flag values the function maps them to, `HCHRDP_STATE_LOADED` from
the one place that sets it, three memory card save states from the code (the mkdir print, the two answer waits), the two kernel gate range names from the statics that guard them). The three proposal files
(`w6-*-enums.tsv`) are the proposers' and are not edited: the table is this batch's evidence column.

## Counts

Net new uses of a name in `src/` (`tools/enum_sites.py --report 96a7611c8b`: added minus removed identifier occurrences; it also counts the definition lines of the unit-local enums that live in `.c` files):
**3,543 net new uses** over 112 files (the renamed `MDL_FLAG_UNK20` / `MDLLOOKAT_FLAG_UNK200` / `HCHRDP_STATE_UNAVAILABLE` and the old `PER_EFC_MIXRAID_*` are included as uses of the new names).

| enum / family | uses | where |
| --- | ---: | --- |
| `GsTransitionDrawMode` / `PositionMode` / `FadeMode` | 666 / 668 / 667 | the three mode arguments of the 664 `h_permixefcStartTransition` calls (`_h_camp_comu.c` 315, `_h_camp_system.c` 194, `_h_camp_status.c` 82, `_h_camp_fr_status.c` 39, `h_camp.c` 24, `h_permixefc.c`, `h_perefect2.c`, `h_cutin.c`) and the three switches of `h_permixefc.c` (2 + 4 + 3) |
| `HsndBank` | 475 | `sdkSndStartStream` argument 0 (464 calls; the two in `mdlFile.c` pass variables), `H_Snd_LoadBankFile` / `LoadBankFromMemory` / `IsBankSlotReady` / `StopSeCue` (11) |
| `H_MemcardResult` | 161 | `return N` of the six step functions (107), the callers' `switch` / `case` / stores in `mc.c` (27 + 17 + 5 + 2), `datCalendar.c` (3, hand) |
| `HSfdAsyncKind` / `HSfdAsyncState` | 86 / 16 | `hsfdAsyncRequest` argument 0 (63 calls), the `kind` / `state` tests of `h_sfdply.c` |
| `H_MemcardIoResult` / `HMemcardSaveStep` / `HMemcardFileKind` | 67 / 38 / 8 | `switch (result)` of the step functions (63 + 4 `cardCode`), `StepSave`'s state machine (14 cases + 24 stores), its three files |
| `ModelType` (`MODEL_TYPE_*` incl. `_EFFECT`, `_WEAPON`, `_WEAPONH`) | 63 | `mdlSearch` / `mdlCreateFromRmdMemory` / the weapon creators' `type` argument in `mdlFile.c` (56), `mdlEffect.c` (4), `mt_evtCustomEvent.c`, `fclCombineEffect.c` |
| `MDL_FLAG_*` / `MDLANIM_FLAG_*` / `MDLLOOKAT_FLAG_*` / `MDL_SHADOW_FLAG_*` (the low bits through their neutral `UNK` names) | 47 / 13 / 29 / 14 | `Model::flags` (mdlManager.c 36, btlUnit.c 6, k_spipe.c 2), `slot->anim.flags`, the look-at controller (22 + 4 mask uses), `shadowFlags` (btlMain.c, btlVoice.c, btlBossElizabeth.c, btlUnit.c, mdlManager.c, mdlEffect.c) |
| `MdlWpnSlot` / `MdlHelperId` | 46 / 4 | the weapon attachers of `mdlFile.c` (`func_00319490`, `func_003192a0`, `mdl003196d0`) |
| `ARMOR_*` (existing `ItemId` names) | 38 | `mdlFileFormatModelPath`'s `switch (equipment)` (30 distinct armor ids) |
| `MdlEffectLayer` | 36 | the `kwlnSetDrawLayer` / `mdlEffectDrawLayer` (the nine task bodies) / `mdlSetEffectLayer` calls (29), `cueState.mode` (2), the blur filters' `row < 5` clamp and `row >= 5` draw gate (5 tokens, hand) |
| `BtlEplFadePhase` | 36 | the `mode` local of the six `btlEplStep*Fade` steps (18 stores, 18 cases) |
| `KWLN_FLAG_HOLD_DRAW_TASKS` (+ the existing bits in `kwlnSetFlags` calls) | 21 | `kwlnSetFlags` argument 0 (the boot / root hold bit, `fclCombineEffect.c`'s `0x40000002`) and `kwlnTaskUpdate`'s hold test |
| `MdlEffectPrimitiveSlot` | 27 | the `callbacks[N]` hooks of `gEffectRecordCallbacks` rows (8 distinct columns) |
| `AfPackKind` / `AfterRibbonLayout` / `AfterImageCommand` | 24 / 22 / 9 | `AfPackBindResource`'s 12 switches, the 7 ribbon layout switches, `effAfterRunCommands` |
| `MdlRmdChunk` | 23 | `mdlStreamParseChunks`' 19 labels + `mdlMatAnimReadChunk`'s 4 |
| `PersonaId`-style `PcId` names in `BtlEscEfectWork::arg` switches | 20 | `h_permixefcUpdateBtlEscEfectDrawTask` (10 cases twice) |
| `PerEfcMixraidState` / `BtlEscEfectMode` / `PartyPnlDrawMode` / `PartyPanelMode` | 19 / 18 / 16 / 16 | the state machines of `h_permixefc.c`, the `h_permixefcSetPartyPanelMode` calls of `k_encount.c` / `k_battle.c` / `y_stparts.c` and the five `SupportSetPcPanel` calls of `k_support.c` |
| `HsndBankSlotState` / `HsndChannelIndex` / `HsndStreamTaskState` | 17 / 10 / 7 | `h_snd.c` (slot machine, the stream task), `h_sndcom.c`, `_frFont.c`, `itfPanel.c`, `k_command.c`, the result screens |
| `KwlnTaskScope` / `KWLN_PRIO_*` | 16 / 17 | `kwlnTaskEnableFlags` / `DisableFlags` argument 2 (k_event.c, mdlEffect.c, ...), `kwlnTaskSetFlags`' switch; the 11 `kwlnTaskInit` priorities of `kwlnRoot.c` and the 6 range bounds of `kwlnTaskUpdate` |
| `TmxPixelFormat` / `MaestroCutInState` / `PerEfect2State` | 12 / 11 / 10 | `uttmxCreateRasterFromTmx`'s two switches, `uttmx.c`'s cut-in machine, `h_perefect2.c` |
| `RpMatFXMaterialFlags` | 13 | `mdlSetupMatFXMaterial`'s switch (6), the UV animation switches (6), `& 2` (1) |
| `RTFS_OPEN_*` / `HPadMainMode` / `GsRegisterAddress` / `DmaTagId` | 7 / 6 / 8 / 7 | `H_Cdvd_HddFileOpen`, `h_pad.c`, `h_malloc.c` |
| `MDL_EFFECT_TEX_*`, `TLP_FLAG_*`, `MdlHelperId`, `HSND_BANK_FROM_MEMORY_FILE_INDEX`, `H_MEMCARD_REQUIRED_FREE_KB`, `HSfdId` | 5, 2, 4, 2, 2, 2 | |
| counts / caps | | `MDL_ANIM_SLOT_COUNT` (18 loop bounds and the array), `MDL_ATTACHED_WPN_COUNT`, `MDL_EFFECT_BUCKET_COUNT` (2 loops + the pool), `MDL_EFFECT_PARTICLE_MAX` (4), `MDL_EFFECT_OBJECT_PARTICLE_MAX` (8) |
| no literal site yet | | `MdlEffectPrimitiveKind` (the kind is a table index set by script data), `BtlEplKind`, `FlashQuadKind`, `ThunderKind`, `RingKind`, slots 1 / 6 / 10 .. 12 (named fields) |

| module (`src/`) | uses |
| --- | ---: |
| Camp (`_h_camp_comu.c` 975, `_h_camp_system.c` 653, `_h_camp_status.c` 274, `_h_camp_fr_status.c` 141, `h_camp.c` 116): the transition modes, the `sdkSndStartStream` bank | 2,159 |
| Graphics/Model (`mdlFile.c`, `mdlManager.c`, `mdlEffect.c`) and Graphics/Effect (`eff_after.c`, `eff_afpack.c`) | 451 |
| Kernel (`h_memcard.c` 222, `Kwln/*` 44, `h_malloc.c` 8) | 274 |
| Event (`Fcl/fclCombine*.c`, `fclMisc.c`, `fclFacility.c`, `mt_evtCustomEvent.c`, `mt_evtCardEffect.c`) | 135 |
| `h_permixefc.c` 68, `h_perefect2.c` 40, `uttmx.c` 23, `mc.c` 61, `h_sfdply.c` 36, `h_snd.c` 23, `h_cdvd.c` 7, `h_pad.c` 6, `h_sndcom.c` 4, `datCalendar.c` 4 | 272 |
| Main (`Battle/Cmd/bcm_main.c`, `Battle/Result/*`, `OpEd/*`, `Social/*`) | 89 |
| Kosaka (`Field/k_event.c`, `k_unit.c`, `k_fldrc.c`, `k_sceneDraw.c`, `k_command.c`, `k_spipe.c`, `k_encount.c`, `k_battle.c`) | 60 |
| Battle (`btlUnit.c`, `btlSupport.c`, `btlMain.c`, `btlVoice.c`, `btlTarget.c`, `btlBossElizabeth.c`, `battle.c`) | 43 |
| Yajima (`y_stparts.c`, `y_timeLimit.c`) | 36 |

## The slot vocabulary of `gEffectRecordCallbacks` (the two effect batches disagreed)

The mdl batch named the 13 columns `CREATE / ADVANCE_AND_UPDATE / ADVANCE / UPDATE / DESTROY / CLONE / COPY_REFERENCES / STOP / SET_POSITION / SET_ROTATION / SET_SCALE / SET_VECTOR_SCALE / SET_COLOR`
and its tree-level dispatchers `Commit` / `Flush` / `Start`; the eff batch `CREATE_FROM_SCRIPT / ADVANCE_AND_UPDATE / ADVANCE / UPDATE_IF_ACTIVE / DESTROY / CREATE_FROM_RECORD / (empty) / STOP / SET_FIRST_QUAD /
SET_SECOND_QUAD / SET_UNIFORM_SCALE / SET_VEC3_SCALE / SET_PACKED_COLOR`. The numbering agrees; `mdlEffectIds.h` has one vocabulary, chosen from what the code does with each column:

| slot | name | what decided it |
| --- | --- | --- |
| 0 / 5 | `CREATE` / `CLONE` | `FUN_00324680` / `FUN_00324870` call `callbacks[0](record)` and `callbacks[5](source->payload)` and store the returned payload: one builds from a spawn record, the other from another payload; the eff names describe the argument |
| 2 / 3 | `ADVANCE` / `UPDATE` | the rows' own functions are `advance(instance); age += 1` (`ThunderInstanceAdvance`, `RingInstanceAdvance`, `LineNovaInstanceAdvance`, the wind and blur rows) and `if (age > 0) update(instance)` (the `*UpdateIfActive` functions); `Commit` / `Flush` are the dispatchers' spelling of the same two calls and keep their names |
| 7 | `RESET` (both proposals said `STOP`: wrong) | `ThunderInstanceStop` / `RingInstanceStop` / `LineNovaInstanceStop` run the kind's `setup` hook and set `age = 0`; the blur rows zero `elapsed`, the particle rows restart the emitter ticks; nothing stops, the instance is re-armed. The tree's `...InstanceStop` function names are the name batches' business |
| 8 / 9 | `SET_POSITION` / `SET_ORIENTATION` | the tree walker passes the child's world offset vector to `callbacks[8]` and its orientation quaternion to `callbacks[9]` (`w6rev-eff` checked both); `FirstQuad` / `SecondQuad` name the destination (`dst[0]` / `dst[1]` of an instance whose first two vectors are position and rotation) and stay as the names of the per-kind store functions: a function says where it stores, the slot says what is handed over. `ROTATION` (mdl) is ambiguous in a tree full of quaternions called rotation, so `ORIENTATION` (the eff reviewer's word) |
| 1 / 6 | `ADVANCE_AND_UPDATE` (medium) / `COPY_REFERENCES` (medium) | no C call site dispatches either (only the table does): the names rest on the rows' functions |
| 10 .. 12 | `SET_SCALE` / `SET_VECTOR_SCALE` / `SET_COLOR` | the three named fields of `MdlDispatch13` (`setScalarScale`, `setVectorScale`, `setColor`) |

## Site classes of this batch and their evidence

The full evidence text of each rule is in `tools/enum_sites.py` (`python tools/enum_sites.py --rules`); the short form:

| rule | sites | evidence |
| --- | ---: | --- |
| `memres-ret` / `-switch` / `-cmp` / `-cmp-seq` / `-assign` | 107 / 27 / 17 / 5 / 2 | the six step functions return the values the callers' switches name (0 while the command runs, 100 done, the negatives the error classes); `mc.c`'s four operation steppers switch on exactly these values (their messages: no card, no space, save failed) |
| `memio-cmp` | 67 | `result` / `cardCode` is the raw libmc2 result of the finished command; the case labels are the POSIX-like codes (0x2 ENOENT, 0x11 EEXIST, 0x1c ENOSPC, 0x13 ENODEV, 0x16 EINVAL) and the card states 0x2f / 0x9001 / 0x9003 |
| `memsave-*`, `memfile-*`, `memfree-bound` | 38, 8, 2 | `H_Memcard_StepSave`'s switch over 14 states (the other steps number their own states: not touched), the three files of a save folder, `sMemcardInfo[2] >= 78` |
| `hsndbank-call`, `hsndchannel-call` | 475, 10 | the bank slot of the SE API (slot 0 holds the common SE bank `kwlnRootCreateTask` loads, 1 the battle SE bank, 2 the in-memory skill SE banks); the channel of the file player (0 BGM, 2 event voice, 4 field ambience; channel 3 is not named) |
| `hsndslot-*`, `hsndstream-*`, `hsndfile-assign` | 10, 7, 2 | `hsndSlotUpdate` and the two load requests; `H_Snd_StreamTaskUpdate`; `0x3E7` stored by `H_Snd_LoadBankFromMemory` |
| `hsfdkind-*`, `hsfdstate-*` | 86, 16 | `hsfdAsyncRequest`'s first argument and the reader switches of `h_sfdply.c`; the entry's state machine (the queue slots' own states are not touched) |
| `hsfdid-call` | 2 | `op_root.c` alternates movies 0x23 (`P3CTOP2`) and 1 (`P3CTOP`) |
| `kwlnscope-*`, `kwlnprio-*`, `kwlnflag-call` | 16, 17, 21 | `kwlnTaskSetFlags`' `switch (scope)`; the retail task-name strings of `kwlnRoot.c`; `kwlnTaskUpdate`'s three skip ranges |
| `hpadmode-*`, `gsreg-assign`, `dmatag-call`, `rtfs-bits` | 6, 4, 4, 7 | `H_Pad_Poll`'s switch over the four `scePadSetMainMode` configurations; `gsPack*`'s register addresses and `gsPackDmaTag`'s id; `H_Cdvd_HddFileOpen`'s flag mapping |
| `mdlefflayer-*` | 36 | each layer is the argument of one task body (`mdlEffectDrawLayer(0..8)`), `kwlnSetDrawLayer` selects the pool row, `mdlSetEffectLayer` the model's layer |
| `mdleffslot-index` | 27 | the dispatcher's `callbacks[N]` (see the vocabulary table) |
| `btleplfade-*`, `tlpflag-bits`, `mdlefftex-call` | 36, 2, 5 | the `mode` local of the fade steps; `TlpSelectFrame`'s tests; the textures the wind / distortion creators fetch |
| `mdlflag-bits` / `mdlanimflag-bits` / `mdllookflag-bits` / `mdlshadowflag-bits` | 47 / 13 / 30 / 14 | receivers restricted to the Model / MdlAnim / MdlLookAt objects of `mdlManager.c`, `btlUnit.c`, `k_spipe.c` and the `shadowFlags` field: `mdlAnim.c`-style flag words of other structs (`MdlAttachedWpn`, the RenderWare `flags`) are not named |
| `mdlchunk-*`, `mdlwpnslot-call`, `mdlhelper-call`, `mdltype-call`, `mdlfile-armor` | 23, 46, 4, 63, 38 | `mdlStreamParseChunks` / `mdlMatAnimReadChunk` case labels; the weapon attachers' slot / helper / type arguments; `switch (equipment)` of `mdlFileFormatModelPath` (the equipped armor id: each case picks `player/bcNNN_cK.RMD`) |
| `pc-cmp` (an existing rule, `PcId` names) | 9 | `mdlFileAttachPcNpcWeapons`' `switch (pcId)` over the party members (the unit had not been through the PcId pass) |
| `rpmatfx-*` | 13 | `RpMatFXMaterialGetEffects` (`func_00469030`): the switches of the pipeline selection and the UV animation, `& 2` |
| `gst*-call` / `-cmp` | 1,992 / 9 | `h_permixefcStartTransition(transition, drawMode, positionMode, alphaMode, ...)` and the readers `h_permixefcStepTransition` / `EvalTransitionPosition` / `EvalTransitionAlpha` |
| `partypanel-*`, `partypnldraw-*`, `mixraid-*`, `btlesc-*`, `btlescarg-cmp`, `maestrocutin-*`, `perefect2-*` | 10, 11, 10, 10, 20, 10, 5 | the state machines read function by function; `BtlEscEfectWork::arg` is a `PcId` (the cases pick the `c41_4b0N` movie by character: 2 Yukari .. 10 Koromaru) |
| `aftercmd-switch`, `afpackkind-cmp`, `afterribbon-*`, `tmxformat-cmp` | 9, 24, 22, 12 | `effAfterRunCommands`, `AfPackBindResource`, the ribbon builders, `uttmxCreateRasterFromTmx` |

## Differences from the review (and why)

* **The slot enum has one vocabulary** (table above); `MDL_EFFECT_SLOT_STOP` is `RESET`, `SET_ROTATION` is `SET_ORIENTATION`, w6-eff's `MdlEffectDispatchSlot` is not a second enum.
* **`BTL_EPL_KIND_SCALE_EFFECT` / `MODEL_CURVE` / `OVERLAY_SCALE` are `UNIT_PLACEMENT` / `CAMERA_MODEL` / `CAMERA_FOV`** (w6rev-mdl P1: the P4 module prefixes the P3 bodies contradict: row 8 places the selected units at the effect model's helper 0, row 9
  is the EPL camera effect, row 10 writes `BtlCamera::fovRad`). The step functions are cited by address in the header because their tree names are the name batches' business.
* **`MC_MSG_DISC_CHECK_*` (w6-sys, low) not applied.** The review of w6-sys says rows 22 / 24 / 26 / 27 of `gMcMenuRows` are blank in this build; the retail table (re-read for this batch) has non-empty rows there (3 to 5 lines of
  Japanese text mentioning "PlayStation 2", kind 0), as `enums-5` found. The names stay `MC_MSG_NOTICE_n`; the proposed disc-check roles (the debug disc check shows these rows) are in their comments.
* **`HSND_CHANNEL_AMBIENCE` only where the evidence is** (`_EVENT_ADX`, low, is not applied at all). Channel 4 carries the field ambience (`k_command.c`) but also the battle voice streams (`btlSupport.c`: `func_0010a2e0(bank, 4, id)`,
  `btlVoiceFadeOutStream`) and channels 3 / 4 are tested by the model cue code of `mdlFile.c`: those units keep the numbers (the rule excludes them).
* **`HSND_BANK_SLOT_*` in `h_sndcom.c` only names the idle state** (`READY`): its decode slot machine has more states than the four of `HsndSlotWork`. In `h_snd.c` the three comparisons that used the unrelated
  `HSND_CHANNEL_RELEASING` / `_STARTING` enumerators (same numbers, wrong enum) now use `HSND_BANK_SLOT_LOADING` / `_READY`.
* **`MDL_BLUR_FILTER_SLOT_MAX` not defined**: the cap rests on P4's asserts only (the P3 bodies carry none), and nothing in the tree compares against it. The 100 of the track creators is a different cap and stays numeric.
* **The count macros only where the array is**: `MDL_EFFECT_LAYER_COUNT` is the `heads[9]` row count of `MdlEffectPool`; the nine-iteration loops over `gEffectRenderSettings` coincide with it and are not layers. The 4 / 5 loop bounds are named only
  where the body indexes `animSlots` / `attachedWpns`.
* **`PerEfcMixraidState` existed**: the unit's two-value enum (`PER_EFC_MIXRAID_LOADED = 4`, `_PLAYING = 5`) is replaced by the proposal's six states (`MIXRAID_READY`, `MIXRAID_PLAYING`).
* **`MdlRmdChunk` has enumerators above `INT_MAX`** (`0xf0f00001` ..): MWCC accepts them and the switches still match.
* **A unit that is included by another `.c` file** (`fclMisc.c` is part of `fclFacility.c`) gets its header in the parent: the tool's include anchor would put it after code.

## What the code showed on the way

* **Slot 7 re-arms, nothing stops** (above); **slots 1 and 6 are never dispatched from C** (only through the table).
* **The memory card's `CheckCard` returns 3 for the raw result 0x9003** (card not ready): the callers test `case 3:` next to the named results; neither proposal names it, so it and `0x6f` (a raw result tested next to the
  named ones, 16 sites) stay numeric.
* **A model's default effect layer is 2 (the 3D layer)** (`mdlInit`), field models use 3 (`FRONT`), the battle weapons the animation id (`btlUnit.c`'s `wpnIdx`), the Persona model task and `btlUnit.c` 8 (`IMMEDIATE`).
* **Blur filters draw from the 2D layer on**: `FUN_003211xx` clamp the queue row to `>= MDL_EFFECT_LAYER_2D` and `mdlEffectDrawLayer` draws the filter pools only for `row >= MDL_EFFECT_LAYER_2D`.
* **The title movies alternate `P3CTOP2` and `P3CTOP`** (`op_root.c`); the 44 ids were re-derived from the retail table by this batch too (44 of 44).
* **`HsndBankSlotState` was already compared through the wrong enum** in `h_snd.c` (see above).
* **`GsTransitionPositionMode` 3 is odd retail math** (it starts at `2 * end - start`, the review's remark): the hedged name stays.

## What stays numeric

| class | left | reason |
| --- | ---: | --- |
| `H_MemcardIoResult` 0x6f (16) and `CheckCard`'s result 3 (`return 3` 1, `case 3:` 15 in `mc.c`) | 32 | no proposal names them |
| `sMemcardSeqMode` of `StepLoad` / `StepSlotScan` / the area checks (19 stores, 4 switches), `sMemcardFileKind = 0` of the other `Begin*` functions (4) | ~35 | their own numbering; the proposals cover `StepSave` |
| `sdkSndStartStream` bank values > 2 / variables, `H_Snd_LoadBankFile`'s file index (1, 2) | few | no proposal |
| other units' task priorities (`kwlnTaskCreate("name", 0x1234, ..)`) | 106 | only the eleven `kwlnRoot.c` skeleton priorities have retail names |
| `MdlAttachedWpn::flags & 1`, `MDL_FLAG` 0x800 (3), `MdlLookAt` 0x2000 (1), the u16 inverse masks (`& 0xbfff`, `& 0xff7f`: 3) | ~25 | no proposal / an inverse mask is not a bit list |
| loops over 4 / 5 / 9 that do not index the named arrays | many | by-value replacement would assert a meaning the loop does not show |
| the `100` caps of the track creators, `mdlEffectGetTexture(0x12 / 0x13 / 1)` | ~12 | no proposal |
| `HSfdId` through variables (`mt_evtMain.c`'s `kindMovie.half00`, `H_SfdPlayCmd_CALL_MOVIE`'s script argument) | | the id comes from data |
| `MdlEffectPrimitiveKind`, `BtlEplKind`, `FlashQuadKind`, `ThunderKind`, `RingKind` | | table indices set by script data; no literal in C names them |

## Verification

* After each group: `tools/verify.py` on epyc of every changed unit against `build/base569.json` (`en6-ep.sh v`, with the epyc checkout reset to the committed tip first): S1 (162 functions), S2 (4,493), M1 (2,550) and E1 (700) pass with 0 differences.

Final gates on the tip `5cbae19` (the confidence-policy commit; logs <worktree>; earlier runs of the same list: `batch.log` on `b14bf06`, `batch.log` on `a95bd8f`, `batch-c9820b7.log`;
<worktree> in the `p3decomp-ci` container, the same list as enums-5). The baseline commit after it only restores and re-lowers `config/readability_baseline.json`.

| gate | result |
| --- | --- |
| full `tools/verify.py` against the report | 14,049 functions, **0 differences** (every run); 8,238 MATCH + 7 NONMATCHING of 8,245 first-party |
| `reloc_audit.py --gate` | rc 0: 0 functions reference a call target other than retail's |
| `name_audit.py --gate` / `name_dupes.py --gate` / `name_truth.py --gate` | rc 0 / 0 / 0 (15 on the truth-gate debt list, none new) |
| `return_audit.py --gate`, `defuse_check.py --gate`, `proto_conflicts.py --gate --lint` | rc 0; return_audit 152 hard findings, 0 new; 0 conflicts, 33 reviewed sites |
| `ninja protos lint literals data reloc defuse` | rc 0 (lint: 568 files, 0 findings) |
| `plausibility_audit.py --gate --callcast --unions --unions2 --puns --launder --pragmas --rwslots --argcast` | rc 0, every findings |
| `ninja readability` | rc 1 on the tip against the baseline lowered in the earlier commit (21,738: the two low rows that went back to numbers raised 5 sites), then rc 0 after restoring the baseline and re-lowering it with `readability.py --update --write-docs`: totals `magic_key` 1,560 -> 1,516 (**-44**), `magic_site` 23,254 -> 21,743 (**-1,511**) |
| `eol_check.py 96a7611c8b` | 112 changed files, 0 with a wrong line ending |
| `pytest -q tests` | 1,270 passed, 4 skipped (`tests/test_enum_sites.py`: 39 tests, 4 new) |
| `gen_game_ids.py --check` | rc 0 (run on this PC, which has the disc; on epyc it stops at the missing ISO; no generated header changed) |
| `configure.py --force-split` + `ninja` | rc 0, image SHA-1 `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb` **OK**, loadable image `9203646d9aa48ff24eb4ba4b328b02df468a9483` OK |
| `link_report.py` | 258 candidate units, 9,396 functions from C, 3,797 from retail bytes, 3 matched functions demoted by the link checks (as at) |
| `progress.py --check-dir` | game code 99.79% (8,238 of 8,245), whole executable 74.80% |

Readability, per unit (`magic_site`, baseline before -> after; the ratchet only lowers a unit): `Camp/h_camp.c` 3,954 -> 3,002 (the Camp units are one translation unit), `Graphics/Model/mdlFile.c` 203 -> 72,
`mdlManager.c` 155 -> 60, `Kernel/h_memcard.c` 112 -> 25, `h_permixefc.c` 153 -> 117, `mc.c` 189 -> 165, `mdlEffect.c` 543 -> 519, `Graphics/Effect/eff_afpack.c` 32 -> 8, `h_sfdply.c` 71 -> 52, `uttmx.c` 163 -> 145,
`Kernel/Kwln/kwlnRoot.c` 20 -> 7, `k_fldrc.c` 125 -> 115, `kwlnTask.c` 17 -> 8, `h_perefect2.c` 87 -> 79, `btlUnit.c` 157 -> 149, `h_cdvd.c` 12 -> 5 and 17 more small units (33 unit entries fell, none rose). The unit-level
warnings the gate lists (30: `fclCombineEffect.c` ... names, prototype and comment categories this batch does not touch) are not caused by it: the area / total check decides, and it passed.

## Orpheus references

`git grep` in Orpheus `origin/main` (`f49a736ec`, excluding `parked/` and `p4`) for the renamed identifiers (`HCHRDP_STATE_UNAVAILABLE`, `MDL_FLAG_UNK20`, `MDLLOOKAT_FLAG_UNK200`, `MDLLOOKAT_FLAG_UNK1000`,
`PER_EFC_MIXRAID_LOADED`, `PER_EFC_MIXRAID_PLAYING`, `H_MEMCARD_RESULT_SAVE_VERIFY_FAILED`): **0 hits** (`MDLLOOKAT_FLAG_UNK1000` keeps its name, `MDLLOOKAT_FLAG_UNK200` -> `_SNAP`). The new names are additions.

## Commits

* `90827fb7e5` S1: memory card ids (`H_MemcardResult`, `H_MemcardIoResult`, `HMemcardSaveStep`, `HMemcardFileKind`), signed literals in `enum_sites.py`, 11 rules
* `118b242fd5` S2: sound / async loader / kernel task / pad / GS ids (`hsndIds.h`, `HSfdAsyncKind` / `State`, `HSfdId`, `KwlnTaskScope`, `KWLN_PRIO_*`, `HPadMainMode`, `RTFS_OPEN_*`, ...), 23 rules
* `df5ac9d72b` M1: model effect ids (`mdlEffectIds.h`, the `MDL_FLAG_*` family, `MdlRmdChunk`, `MdlWpnSlot`, `MdlHelperId`), 18 rules
* `6d5c1a0255` E1: effect ids (`GsTransition*` modes, the Maestro / party panel / PerEfect2 states, `effAfterIds.h`, `TmxPixelFormat`, `rpmatfx.h` and its three rules), 27 rules
* `b14bf06b2e` the blur-filter layer clamp, the battle voice channel exclusion, `MDLLOOKAT_FLAG_MODE_MASK`, 4 tests
* `a95bd8fb12` `TlpSelectFrame` flag bits, the `FLG_BGM_START_HOLD` site (later reverted), `naming.md`, `AGENTS.md`
* `64f50c5304` `PcId` names in `mdlFileAttachPcNpcWeapons`
* `8e64c7f89b` `PartyPanelMode` names at the five `SupportSetPcPanel` calls of `k_support.c`
* `5cbae19a68` the confidence policy: `Provisional name` tags on the medium rows, neutral names for the low rows (and `HSND_CHANNEL_EVENT_ADX` / `FLG_BGM_START_HOLD` back to numbers), 13 rows raised to high,
  `docs/notes/enums-6-confidence.tsv`
* the baseline restore + re-lowering commit and this note (earlier baseline commits `378513e3a8` / `b8d54b607a` were superseded by it)

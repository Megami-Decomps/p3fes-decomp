# Recovery inventory 28: Prototype conflicts: the Battle / Event / Main/Social share (one prototype per function)

Method. A definition's type is the starting point, not the answer: a MATCH definition proves a type only where its body uses the value at that
width. Each unification is applied in memory, every unit that mentions the function is compiled, each function's `.text` bytes and relocation
offsets are compared with the pristine build's object, `protos_lint` runs on the unit and a retyped header is compiled alone; any difference rolls the
attempt back. Then the DEFINITION is retyped to each disagreeing caller's view and checked the same way, and a view that satisfies the definition
and every other caller is the answer (no demotion). Where the definition's bytes change under the caller's view, the body proves its type; where other
callers change, two views of one callee coexist in retail's translation units.

Landed: 399 unused disagreeing local declarations deleted; 64 functions with one prototype (owner header, local copies gone); definitions retyped to
what retail's callers pass and the missing `return` added where callers consume v0 (packets, task handles, tail-call results); the camera-record
callees (`FUN_0029ea60/ec00/ec50/ec80`, `btlMainCreateUnitTintPacket`) take `u16` ids and drop their `& 0xffff` masks (retail's callers `lhu` the id and
hand it over; the callees mask it themselves); `pscPanelSetColor` takes a `const RwRGBA*` and its callers hold `RwRGBA` colours.

## Callees where retail's callers and the definition's body disagree (each caller: function size in bytes, normalized diff in instructions)

### btlTargetGetUnitIndex
  true type (the definition): btlTargetGetUnitIndex unsigned short (struct BtlTarget*); the callers' view: unsigned int (struct BtlTarget*)
  regress with the true type: func_002acf90 1776B nd 1312
  variant {'ret': 'u32'}: other callers change -> btlActionUpdateStateSkill 16688B nd 4; FUN_002da810 288B nd 95; btlTargetGetUnitIndex 96B nd 34
### btlUnit00284f50
  true type (the definition): btlUnit00284f50 struct BtlPacket* (struct BtlUnit*, unsigned short, float, unsigned short); the callers' view: struct BtlPacket* (struct BtlUnit*, int, int, float)
  regress with the true type: btlActionUpdateStateSkill 16688B nd 4818
  variant {'ptypes': {1: 's32', 2: 's32', 3: 'f32'}}: definition bytes change -> btlUnit00284f50 144B nd 122
### btlUnitFindFromId
  true type (the definition): btlUnitFindFromId struct BtlUnit* (unsigned short); the callers' view: struct BtlUnit* (unsigned int) / void* (unsigned short)
  regress with the true type: func_002c0a50 112B nd 4
  variant {'ret': 'void*'}: other callers change -> func_002c0a50 112B nd 4
  variant {'ptypes': {0: 'u32'}}: other callers change -> btlActionUpdateStateAnalyze 928B nd 8; btlUnitFindFromId 112B nd 69; FUN_001FE650 416B nd 1; func_0023f540 9168B nd 2
### datGetEquipmentId
  true type (the definition): datGetEquipmentId unsigned short (short, int); the callers' view: int (?)
  regress with the true type: FUN_003f9b20 400B nd 68
### datGetEquipmentIdx
  true type (the definition): datGetEquipmentIdx short (short, short); the callers' view: unsigned int (?)
  regress with the true type: FUN_00300750 288B nd 100; FUN_00309250 336B nd 87
  variant {'ret': 'u32'}: other callers change -> func_0012e3b0 4896B nd 3554; func_0012f6d0 6000B nd 4295; FUN_0013c240 1120B nd 594; FUN_0013c780 1296B nd 295
### datGetHp
  true type (the definition): datGetHp unsigned short (short); the callers' view: unsigned int (?)
  regress with the true type: FUN_0043c910 288B nd 173
  variant {'ret': 'u32'}: other callers change -> h_campStatusDrawHp 1232B nd 4; h_campStatusDrawStatusTransition 1984B nd 604; h_campStatusDrawStatus 720B nd 193
### func_0010db60
  true type (the definition): func_0010db60 void (short, short, short, short); the callers' view: void (int, int, int, int)
  regress with the true type: sdkSndStartStream 32B nd 49
  variant {'ptypes': {0: 's32', 1: 's32', 2: 's32', 3: 's32'}}: definition bytes change -> func_0010db60 432B nd 232
### func_00170760
  true type (the definition): func_00170760 unsigned short (short, short); the callers' view: unsigned int (?)
  regress with the true type: func_00300700 80B nd 25
  variant {'ret': 'u32'}: other callers change -> btlActionUpdateStateEndure 880B nd 373; FUN_0016A030 1648B nd 1074; K_Cmd_ADD_FIELD_OBJECT 320B nd 74; FUN_00202D70 704B nd 418
### func_0020c590
  true type (the definition): func_0020c590 void (void*, int); the callers' view: void (void*, unsigned short) / void (void*, unsigned int)
  regress with the true type: func_0024a870 544B nd 8; sflCardInitNodePose 1056B nd 6; func_001f6630 1072B nd 6
  variant {'ptypes': {1: 'u16'}}: other callers change -> FUN_004178c0 1904B nd 6
  variant {'ptypes': {1: 'u32'}}: other callers change -> func_0024a870 544B nd 8; sflCardInitNodePose 1056B nd 6; func_001f6630 1072B nd 6
### func_0021a760
  true type (the definition): func_0021a760 void (short); the callers' view: void (unsigned short)
  regress with the true type: sflCardReleaseStreams 240B nd 1; sflResult001f98d0 288B nd 1
  variant {'ptypes': {0: 'u16'}}: definition bytes change -> func_0021a760 224B nd 117
### func_0021ab80
  true type (the definition): func_0021ab80 void (short); the callers' view: void (int) / void (unsigned short)
  regress with the true type: func_0024ab10 192B nd 35; bpTexFinishNodeStreams 272B nd 1; func_001f59b0 368B nd 1; FUN_004178c0 1904B nd 1
  variant {'ptypes': {0: 's32'}}: definition bytes change -> func_0021ab80 272B nd 139
  variant {'ptypes': {0: 'u16'}}: other callers change -> func_0024ab10 192B nd 4; func_0021ab80 272B nd 196
### func_00242600
  true type (the definition): func_00242600 void (void*, int); the callers' view: void (void*, unsigned int)
  regress with the true type: FUN_001FE650 416B nd 8
  variant {'ret': 'void'}: other callers change -> FUN_001FE650 416B nd 8
  variant {'ptypes': {1: 'u32'}}: definition bytes change -> func_00242600 288B nd 137
  variant {'ptypes': {1: 'u32'}, 'ret': 'void'}: definition bytes change -> func_00242600 288B nd 137
### func_00242720
  true type (the definition): func_00242720 void (void*, int); the callers' view: void (void*, unsigned int)
  regress with the true type: FUN_001FE650 416B nd 8
  variant {'ptypes': {1: 'u32'}}: definition bytes change -> func_00242720 288B nd 136
### func_002c2ed0
  true type (the definition): func_002c2ed0 unsigned int (struct BtlAction*, int, int); the callers' view: int (struct BtlAction*, short, int)
  regress with the true type: func_002c6300 720B nd 387
  variant {'ret': 's32'}: other callers change -> func_002c6300 720B nd 387
  variant {'ptypes': {1: 's16'}}: other callers change -> btlCond_MYNOMAL 48B nd 23; btlAICommandNomalCheckNoGate 48B nd 21; func_002c5030 848B nd 560; func_002c5fc0 832B nd 504
  variant {'ptypes': {1: 's16'}, 'ret': 's32'}: other callers change -> btlCond_MYNOMAL 48B nd 23; btlAICommandNomalCheckNoGate 48B nd 21; func_002c5030 848B nd 560; func_002c5fc0 832B nd 504
### func_002dc670
  true type (the definition): func_002dc670 int (struct BtlAction*); the callers' view: short (struct BtlAction*)
  regress with the true type: btlActionUpdateStateBadDamage 752B nd 396
  variant {'ret': 's16'}: other callers change -> FUN_002dc670 448B nd 23
### func_002f88c0
  true type (the definition): func_002f88c0 unsigned char (void); the callers' view: unsigned int (?)
  regress with the true type: func_002e8820 544B nd 1; func_002e8a40 576B nd 1
  variant {'ret': 'u32'}: definition bytes change -> func_002f88c0 384B nd 158
### func_003952d0
  true type (the definition): func_003952d0 unsigned int (unsigned int, int, short); the callers' view: void (int, int, int)
  regress with the true type: scrComuPlayCue 160B nd 53
  variant {'ret': 'void'}: does not compile -> 
  variant {'ptypes': {0: 's32', 2: 's32'}}: other callers change -> FUN_003952d0 128B nd 61
  variant {'ptypes': {0: 's32', 2: 's32'}, 'ret': 'void'}: does not compile -> 
  variant {'ptypes': {0: 'int', 2: 'int'}}: other callers change -> FUN_003952d0 128B nd 61
  variant {'ptypes': {0: 'int', 2: 'int'}, 'ret': 'void'}: does not compile -> 
### mtMiscPlayCue
  true type (the definition): mtMiscPlayCue unsigned int (short); the callers' view: unsigned int (int)
  regress with the true type: FUN_0036db20 1568B nd 140
  variant {'ptypes': {0: 's32'}}: definition bytes change -> mtMiscPlayCue 48B nd 23
### mtMiscStopSoundChannel
  true type (the definition): mtMiscStopSoundChannel unsigned int (short, int); the callers' view: void (int, int)
  regress with the true type: scrComuPlayCue 160B nd 63
  variant {'ret': 'void'}: does not compile -> 
  variant {'ptypes': {0: 'int'}}: definition bytes change -> mtMiscStopSoundChannel 96B nd 32; scrComuPlayCue 160B nd 53
  variant {'ptypes': {0: 'int'}, 'ret': 'void'}: does not compile -> 
### datGetMaxHp
  true type (the definition): datGetMaxHp unsigned short (short); the callers' view: unsigned int (?) / unsigned int (short)
  regress with the true type: FUN_0043c910 288B nd 173
  variant {'ret': 'u32'}: other callers change -> FUN_002d9d70 2720B nd 1023; h_campStatusDrawHp 1232B nd 4; h_campStatusDrawStatusTransition 1984B nd 578; h_campStatusDrawStatus 720B nd 166

## Remaining in the share (proto_conflicts, after b6f9b79cb)

Event 145 sites, Battle 105, Main/Social 30, frTagTable 8, include/rw 7 (vendor RW stream functions without a definition), itfMesCallees.h 6 (callee
views of fmGslCont/_frFont/h_malloc functions: other shares' definitions), the 20 callees above, and ~100 pointer-typed callers: the caller passes `u32`
or a sibling struct where the callee's parameter is a pointer (`EvtEventWork*` against `EvtCutin*`/`MtEvtMiscObj*`, `BtlFormationState*` read from the
`BtlBossSlot` union's `value`, `KwlnTask*` kept in `u32` statics). Those need the caller's variable or the shared struct member retyped, not a
prototype edit; the applier lists each with the compiler's conversion error.

The applier is scratch (`build/s40_auto.py`, `s40_unify.py`, `s40_objsig.py base` for the pristine signatures, `s40_chk.py` to compare units, `s40_try.py`
to try one definition retype); nothing in `tools/` depends on it.

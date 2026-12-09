# y_misc.c: call prototypes that differ between address ranges

Alias groups (several `#pragma alias`ed typed names for one retail symbol) whose typed prototypes differ.
Addresses are the retail functions whose body calls the symbol with that prototype (the C file is one merged unit; differing prototypes for one callee are evidence of separate retail translation units).

## FUN_001159f0
- `void @(f32 x, f32 y, f32 depth);` : no body call (declaration only)
- `void @(f32 x, f32 y, f32 depth, ...);` : no body call (declaration only)
- `void @(f32 first, ...);` : no body call (declaration only)

## FUN_00115bc0
- `void @(f32 x, f32 y, f32 depth);` : no body call (declaration only)
- `void @(f32 x, f32 y, f32 depth, ...);` : no body call (declaration only)
- `void @(f32 first, ...);` : no body call (declaration only)

## FUN_0016c570
- `u32 @(s16);` : 0043c180, 0043c340
- `u32 @(u16 id);` : 00435810, 0043a9d0, 00456670, 00456a90, 00456ea0

## FUN_0016c5f0
- `u16 @(s16 pcId);` : 00435440, 0043a9d0
- `u32 @(s16 pcId);` : 0043c910

## datGetPcSkillUsability
- `long @(u16);` : 0043a9d0, 0043bda0
- `long @(u16, u16);` : 0043b980
- `long @(u16, int);` : no body call (declaration only)
- `long @(s16, int);` : 0043c180, 0043c340
- `s32 @(s16);` : no body call (declaration only)

## FUN_00195020
- `void @(u32);` : 00458bb0, 00459d60
- `void @(void);` : 00447ad0

## FUN_001a57a0
- `void @(u32,float,float);` : 00458630
- `void @(u32, u32, u32);` : no body call (declaration only)

## FUN_001a91b0
- `void @(u32, void *);` : 004541f0
- `u64 @(u32, void *);` : 0044beb0, 0044d600

## FUN_001c7160
- `long @(f32, void *, void *);` : no body call (declaration only)
- `u32 @(f32, void *, void *);` : 00435440, 00435c00, 0043c180, 0043c340
- `int @(u32, void *, void *);` : 00435660

## Y_Misc_EaseVec2
- `void @(float *, char, int, int, int, int, s16, short);` : 00449fe0, 0044a110
- `void @(float *,char,int,int,int,int, int,short);` : 0043ca30

## FUN_0045afd0
- `u32 @(float,int,int,int,int, int,u8,u8,short);` : no body call (declaration only)
- `u32 @(int,int,int,int,int, u8,u8,short,float);` : no body call (declaration only)
- `u32 @(int,int,int,int,int, float,u8,u8,short);` : no body call (declaration only)

## FUN_004c31b0
- `void @(f32 angle, void *matrix, const void *axis, u32 mode);` : 004561f0
- `void @(void *matrix,const void *axis,f32 angle,s32 mode);` : 0042adb0, 0042b050, 0042b540

## FUN_004c6be0
- `void @(float *out, const float *basis, void *source);` : 004561f0
- `void @(float *out,const float *in,u32 matrix);` : 0042adb0, 0042b050, 0042b540

## FUN_004d0f00
- `void @(u32);` : 00447ad0
- `void @(void *);` : no body call (declaration only)

## Prototype splits between defining and calling ranges (collapsed in the source)

These were separate typed aliases of one symbol; the definition and the call sites need different parameter orders to reproduce retail,
so they cannot share one prototype in a single translation unit. Defining side first, calling side second.

- `FUN_00427670`, `Y_Misc_CreateTmxDispExProcTaskAutoPriority`, `Y_Misc_CreateTmxDispExProcTask` (sprite task creators, 0x427670-0x427bf0): the definitions keep the float
  parameter after the integer parameters (prologue copy order); the callers in the map update proc (0x4281f0, 0x43ca30 range) pass
  the float first. `Y_Misc_CreateTmxDispExProcTaskAutoPriority` / `Y_Misc_CreateTmxDispExProcTask` take the position as an 8-byte struct in the definition and a packed 64-bit load at the callers.
- `FUN_004560d0` (icon task creator, defined at 0x4560d0): defined `(parent, x, y, handle, texture, unk128)`; called from 0x42bc10 and
  0x42bfd0 as `(parent, x, y, unk128, handle, texture)`.
- `FUN_001159f0`, `FUN_00115bc0` (immediate sprite draw, h_maestro 0x1159f0/0x115bc0): defined `(unused, blob, index, x, y, ..., depth)`;
  callers in 0x43xxxx-0x45xxxx call it variadically, float-first.

## Additions from the unit-row / map-task pass

- `FUN_00100d80` (file open): the map texture loader `FUN_004302b0` passes string addresses; the other callers (0x4xxxxx unit
  code) pass integer constants for the same register. The typed prototype was unified as `(const char *, int)` here with casts at
  the integer callers, so the integer call sites are the odd ones out.
- `FUN_0016c5f0`: `0043c910` calls it with an `u32` result (no halfword mask after the call); `00435440` and `0043a9d0` call it with
  a `u16` result.
- Row-active flag: twelve functions compile `row->unk_048 && row->unk_054` to a 0/1 flag that is later compared with 1
  (`sltu`); one shared inline predicate, `Y_UnitRow_IsActive`, written as `(a && b) ? 1 : 0`, reproduces all of them
  (0x435060-0x435370, 0x43a230, 0x43c7f0, 0x4532d0, 0x4533e0). The same predicate is absent in 0x43c180/0x43c340/0x43c910/0x458bb0,
  which call their other callees through the u16/u32/long typed prototypes listed above.

## Additions from the map-member / effect pass

- `FUN_001a91b0` (effect spawn): `004541f0` ignores the result, the NONMATCHING raw callers keep the value (`u64`). One prototype
  `u64 FUN_001a91b0(KwlnTask *, void *)` covers both because ignoring a result emits no code.
- `FUN_00195020` (task destroy): `00459d60` and `00458bb0` pass the task, `00447ad0` calls it with no argument at all
  (`FUN_00195020_y2` is kept as the one remaining alias for that NONMATCHING caller).
- Unit table fields in `0044ad20`: retail forms a fresh `lui/addiu` base for each field read (`+0x18c`, `+0x198`, `+0x199`,
  `+0x19a`, `+0x19c` of the 0x86eda0 table), so those reads cannot come from one row pointer; the same table read through one
  row pointer (loops in `004532d0`, `004533e0`) shares a single base. Two different source shapes over the same table.
- `startPos` of `YSmapDrawWork`: only `0042fd80` writes it (x at +0, row at +4); readers use +0 and +8 (`RwV3d`), so +8 stays zero.

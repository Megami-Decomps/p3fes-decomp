# Recovery inventory 36: narrow-1: narrow-return declarations and function-pointer table types agree

(from `p3fes-complete` `a3f9fd732` =; status reference the baseline report). Input: bugs3 class 20 (Orpheus `docs/p3/bug-classes.md`) and
<worktree> (47 rows). Nothing is merged or published (the branch is pushed to epyc's bare repo for building and to the
`history` remote as a backup only).

The problem: `u8 btlCond_MYMP(...)` sits in `gBtlAiConditionTable`, whose slot is `s32 (*)(BtlAction*, u32)`. Retail's code returns a full-register 0/1 (`sltu`/`xori`), so for
MWCC the narrow declaration is harmless, but as C it says something retail does not do, and a port that reads the register through the slot gets the stale upper bits (the
party AI's SP test took another branch on the i386 builds). A function-pointer slot, a retail table and the callbacks behind them must agree on a full-width result.

## Result

* **The candidate list has 23 first-party functions held by retail tables; 21 were narrow and changed, 0 remain** (the other two, `FUN_001681d0` and `FUN_00169420`, are `bool` in
  `h_camp.c`, where `typedef int bool;`: they were never narrow). Plus the narrow function-pointer *types* (`u8 (*adminiCheckFunc)` with its local copy, `u16 (*onInput)(...)`) and 16
  third-party callbacks (13 CRI ADX, 3 RenderWare).
* **Every change stays MATCH.** Full `tools/verify.py`: `14049 14049 differences: []` against the baseline report (first-party 8,238 MATCH + 7 NONMATCHING of 8,245, 0 COMPILE_ERROR), for
  every state of the tree I measured (also with the third-party edits).
* **A decomp-side check** (`tools/return_audit.py`, `ninja returns`): `NARROW-CB` (a narrow-result definition whose address retail takes) and `NARROW-SLOT` (a narrow-result
  function-pointer type). Before the changes it reported 21 `NARROW-CB` + 3 `NARROW-SLOT` first-party findings (the admini field and its local, `onInput`) and the 16 third-party callbacks as info; now none, no allowlist line.
* **Orpheus impact** (below): the widen pass of `tools/p3_narrow.py` run on copies of the decomp finds 56 first-party functions to widen before, 35 after; the "table" reason goes from 23 to
  the two `bool`-is-`int` false hits; the 32 "declared wider elsewhere" are retail views that cannot be made one type (measured below).

## Method

For each candidate: the callee's return sequence from the retail ELF (the last write of `$v0` before each `jr $ra`, rabbitizer R5900), every `jal` to it and how the caller then
touches `$v0` (`andi 0xFF` / `dsll32`+`dsra32` 16 = the caller extends a narrow result itself; a `beqz`/`bltz`/store/move on the unextended register = the caller reads a
whole register; discarded = nobody reads it), whether retail takes its address (a data word of the splat `bin` ranges, a `lui`/`addiu` pair), and, for slots, the retail call site
(`jalr` then what happens to `$v0`). Then the plausible spelling was written and verified (`tools/verify.py` on the unit, then the full run on epyc, nice 19, 4 CPUs, 1 min 40 s);
anything that was not MATCH was reverted and is listed under "What stayed" with the measurement.

Retail evidence that settles the slot types:

* `gBtlAiConditionTable` callers, e.g. `btlAICommandScriptQueryMyMp` (0x2c7760): `jalr $v0` at 0x2c77d8, then `sltu $a0,$zero,$v0` at 0x2c77e0, no `andi`/`dsll32`: the slot
  returns a whole register (the `s32` of `BtlAiConditionTest`). None of the 13 narrow tests has a `jal` caller, they are only ever called through the table.
* The admini sequence-check table: `adminiUpdateTask_Check` (0x27c650) calls the slot with `jalr $v0` at 0x27c6c8 and tests `beqz $v0` at 0x27c6d0.
* The script-command table at 0x7b9840 holds `{handler, argc}` pairs; the handler type is `ScrCmdFunc = u32 (*)` (`scrCommonCommand.h`).
* `FormationMenuState.onInput` (0x14 of the menu records at 0x696e10..): the caller `btlEffectUpdateBattleCommandCalcTask` extends it, `jalr $v0` at 0x2bf044 then `andi $v0,$v0,0xFFFF`
  at 0x2bf04c, but the six callees held in the records (`func_002be2f0`, `func_002be580`, `func_002be5d0`, `func_002be5f0`, `func_002be620`, `func_002be9e0`) are `u32` in the decomp
  and cannot be `u16` (`u16` returns: `func_002be620` / `func_002be9e0` MISMATCH; with a `u16 result` local `fnalign` still shows 5 edit instructions in `func_002be620`: an extra
  `andi $v0,$v0,0xFFFF` at one return and `daddiu` for `addiu`, measured).

## What changed

| change | files | evidence / measurement |
|---|---|---|
| the 13 AI condition tests return `s32` (they were `u8`: MYMP, MYLV_O, FRCNT, ENBAD_ALL, FRALLHP, MYABLESKIL, ANALYZE; `bool`: FRLV_O, ENLV_O, ENCNT, TURN, TURN_O, ENALLHP) | `btlEffect.c`, `btlAIScript.c`, `btlEffect.h`, `btlAIScript.h` | retail: every one ends in `sltu`/`xori`/`sltiu` or constants 0/1; the table slot is `s32`; `btlEffect.c` + `btlAIScript.c` 236 functions MATCH |
| the admini sequence-check table: slot `u8 (*adminiCheckFunc)` and local `checkFunc` become `s32 (*)`; the seven checks `adminiSeqCheckTest/Btl/Facility`, `K_Seq_CheckField/Field2/Dungeon`, `Y_Misc_SeqCheckMap` return `s32` | `admini.c`, `k_sequence.c/.h`, `y_misc.c/.h`, `y_stparts.c` (its dead prototype of `Y_Misc_SeqCheckMap`) | each ends in a constant or `sltiu`; full verify identical |
| script command `FUN_003973e0` returns `u32` (it was `u8`) like every `ScrCmdFunc` | `mt_evtCutin.c` | table word 0x7b9868, returns constants 0/1 |
| `FormationMenuState.onInput` is `u32 (*)(FormationMenuState*, BtlAction*)` (it was `u16 (*)`), the caller keeps the width retail's `andi 0xFFFF` shows in a typed local `u16 inputResult = menu->onInput(...); switch (inputResult)` | `btlEffect.h`, `btlEffect.c` | the callees are `u32` and cannot be `u16` (above); the slot and the callees now agree, the narrowing is the one retail does at the call site; `btlEffect.c` 171 functions MATCH |
| third-party function-pointer entries return `s32`: 13 CRI ADX callbacks (`FUN_005351c0`, `FUN_0055a720`, `FUN_0055c338`, `FUN_00574e60`, `FUN_0059d898`, `FUN_0059d8e8`, `FUN_0059d938`, `func_0059dac0`, `func_0059db10`, `FUN_0059db60`, `FUN_0059dc18`, `FUN_0059dc68`, `func_0059dcb8`; `u8`) and 3 RenderWare (`FUN_004bcb20`, `FUN_004df870`, `FUN_004f8690`; `bool`) | `cri_adx.c`, `mw_harvest_compat.h`, `rt2d.c`, `rwcore.c` | Ghidra-typed; retail's indirect callers read the whole register; every status unchanged |
| `NARROW-CB` and `NARROW-SLOT` in `tools/return_audit.py`, tests, `docs/CONTRIBUTING.md`, `docs/building.md` | | below |

## The 47 candidates

"retail callers" counts `jal` sites and how they read `$v0` ("u8:andi" = the caller zero-extends, "s16:dsll32" = it sign-extends, "wide" = it reads the register unextended, "unused" /
"dead" = the result is dropped). 21 of the 47 were changed (bold), the other 26 are unchanged with the reason.

| function | address | definition (file) | was | reached by | retail return | retail callers | now / why |
|---|---|---|---|---|---|---|---|
| `datGetActiveSocialLink` | 0016dd40 | Main/g_data.c | `s16` | "address taken in C" | `lh $v0, 0x6274($v0)` | 24 jal (s16:dsll32 21, wide 3) | unchanged: already one type: g_data.c, datSocialLink.h, comuEventExec.c and frTagTable.c all say `s16`; 21 of 24 retail callers sign-extend it (`dsll32/dsra32 16`); retail takes no address of it (no data word, no `lui`/`addiu`): the candidate's "address taken in C" was a false hit |
| `datGetLevel` | 0016c470 | Main/g_data.c | `u8` | "address taken in C" | the nested getter's result, left in `$v0` | 41 jal (u8:andi 37, wide 4) | unchanged: retail view of battle.c in `config/retail_view_allowlist.txt` (`bltz $v0` right after the `jal` at 0x27d8fc); 37 of 41 callers `andi 0xFF`; no address taken (the "c" hit is battle.c's `#define datGetLevel datGetLevel_u8`) |
| `FUN_001791d0` | 001791d0 | Main/g_data.c | `bool` | declared s32 in g_data.h | `addiu $v0, $zero, 0x1` | 1 jal (wide 1) | unchanged: `bool` is `typedef int bool` in g_data_2.c: the def and the s32 header declaration are one type |
| `FUN_0017b3d0` | 0017b3d0 | Main/g_data.c | `bool` | declared int in g_data.h | `sltu $v0, $zero, $v0` | 1 jal (unused(branch) 1) | unchanged: `bool` is `typedef int bool` in g_data_2.c: the def and the s32 header declaration are one type |
| `FUN_0017c4e0` | 0017c4e0 | Main/g_data.c | `bool` | declared s32 in fclFacility.c | `addiu $v0, $zero, 0x1` | 1 jal (unused(branch) 1) | unchanged: `bool` is `typedef int bool` in g_data_2.c: the def and the s32 header declaration are one type |
| `FUN_00301750` | 00301750 | Main/Battle/Data/datCalc.c | `s8` | declared s32 in btlBossElizabeth.c | `dsra32 $v0, $v0, 24` | 11 jal (s8:dsll32 10, wide 1) | unchanged: documented retail view in btlBossElizabeth.c (the s8 prototype adds two instructions at 0x2fbfcc, measured by an earlier batch); 10 of 11 callers sign-extend |
| `FUN_005351b0` | 005351b0 | cri/cri_adx.c | `u8` | declared int32_t in acs.c | `slt $v0, $zero, $v0` | 5 jal (wide 5) | unchanged: third-party (CRI, Ghidra `u8`, called through `((code)FUN_005351b0)` casts); the `acs.c`/`aixp.c` declarations are Orpheus files, not in this tree |
| `FUN_00535350` | 00535350 | cri/cri_adx.c | `s8` | declared int32_t in acs.c | `lb $v0, 0x50($a0)` | 1 jal (wide 1) | unchanged: third-party (CRI, Ghidra `u8`, called through `((code)FUN_005351b0)` casts); the `acs.c`/`aixp.c` declarations are Orpheus files, not in this tree |
| `FUN_00554968` | 00554968 | cri/cri_adx.c | `s8` | declared int32_t in aixp.c | `lb $v0, 0xAC($a0)` | 5 jal (unused(branch) 2, wide 3) | unchanged: third-party (CRI, Ghidra `u8`, called through `((code)FUN_005351b0)` casts); the `acs.c`/`aixp.c` declarations are Orpheus files, not in this tree |
| `H_Snd_FUN_00109ae0` | 00109ae0 | h_snd.c | `u8` | declared int in mdlFile.c | unused | 3 jal (dead(overwritten) 2, unused? 1) | unchanged: every retail caller drops the result; "declared int" is a unit with no prototype (implicit int) or a K&R `extern` (mdlFile.c `u64`, br_root.c `void`); `#include "h_snd.h"` in k_field.c = 16 COMPILE_ERROR (measured) |
| `comuDataGetLinkResourceId` | 003c4110 | comuData.c | `u16` | declared int in mt_evtCustomEvent.c | `lhu $v0, 0x0($v0)` | 2 jal (u16:andi 2) | unchanged: mt_evtCustomEvent.c `extern int`: `u16` view = 2 MISMATCH (evtCustomEventUpdateHiruSasoiTask, evtCustomEventUpdateUwakiHakkakuTask), measured |
| `comuDataGetLinkType` | 003c40f0 | comuData.c | `s8` | declared s32 in comuSasoi.h | `lb $v0, 0x0($v0)` | 3 jal (wide 3) | unchanged: comuSasoi.h `s32` ("retail callers use the result as a plain int"): `s8` view = 2 MISMATCH (FUN_003c28a0, FUN_003c15d0), measured |
| `datCalcGetHp` | 002ffd70 | Main/Battle/Data/datCalc.c | `u16` | declared u32 in datScript.c | `lhu $v0, 0x8($a0)` | 44 jal (s16:dsll32 1, u16:andi 38, unused(branch) 2, wide 3) | unchanged: documented retail view (`config/retail_view_allowlist.txt`, with the retail instruction and the measured cost; the proto_conflicts gate fails the line if the caller agrees) |
| `datCalcGetLevel` | 002ffcc0 | Main/Battle/Data/datCalc.c | `u8` | declared u32 in datScript.c | `daddu $v0, $s0, $zero` | 28 jal (u8:andi 21, unused(branch) 5, wide 2) | unchanged: documented retail view (`config/retail_view_allowlist.txt`, with the retail instruction and the measured cost; the proto_conflicts gate fails the line if the caller agrees) |
| `datCalcGetMaxHp` | 002ffdf0 | Main/Battle/Data/datCalc.c | `u16` | declared u32 in datScript.c | `andi $v0, $v1, 0xFFFF` | 42 jal (s16:dsll32 1, u16:andi 33, unused(branch) 2, wide 6) | unchanged: documented retail view (`config/retail_view_allowlist.txt`, with the retail instruction and the measured cost; the proto_conflicts gate fails the line if the caller agrees) |
| `datCalcGetMaxSp` | 00300100 | Main/Battle/Data/datCalc.c | `u16` | declared u32 in datScript.c | `andi $v0, $v1, 0xFFFF` | 17 jal (dead(overwritten) 1, s16:dsll32 1, u16:andi 7, unused(branch) 2, wide 6) | unchanged: documented retail view (`config/retail_view_allowlist.txt`, with the retail instruction and the measured cost; the proto_conflicts gate fails the line if the caller agrees) |
| `datGetHp` | 0016c4f0 | Main/g_data.c | `u16` | declared u32 in k_battle.c | the nested getter's result, left in `$v0` | 40 jal (s16:dsll32 2, u16:andi 35, wide 3) | unchanged: documented retail view (`config/retail_view_allowlist.txt`, with the retail instruction and the measured cost; the proto_conflicts gate fails the line if the caller agrees) |
| `datGetMaxHp` | 0016c5f0 | Main/g_data.c | `u16` | declared u32 in k_battle.c | the nested getter's result, left in `$v0` | 41 jal (s16:dsll32 5, u16:andi 31, unused(branch) 1, wide 4) | unchanged: documented retail view (`config/retail_view_allowlist.txt`, with the retail instruction and the measured cost; the proto_conflicts gate fails the line if the caller agrees) |
| `fclCombine003cf160` | 003cf160 | Event/Fcl/fclFacility.c | `s16` | declared int in mt_misc.c | `dsra32 $v0, $v0, 16` | 4 jal (dead(overwritten) 2, unused(branch) 2) | unchanged: every retail caller drops the result; mt_misc.c has no prototype (implicit int) |
| `func_00109170` | 00109170 | h_snd.c | `u8` | declared int in k_field.c | `daddu $v0, $zero, $zero` | 1 jal (unused(branch) 1) | unchanged: every retail caller drops the result; "declared int" is a unit with no prototype (implicit int) or a K&R `extern` (mdlFile.c `u64`, br_root.c `void`); `#include "h_snd.h"` in k_field.c = 16 COMPILE_ERROR (measured) |
| `func_0010a240` | 0010a240 | h_snd.c | `u8` | declared int in mdlFile.c | `addiu $v0, $zero, 0x1` | 2 jal (dead(overwritten) 1, unused(branch) 1) | unchanged: every retail caller drops the result; "declared int" is a unit with no prototype (implicit int) or a K&R `extern` (mdlFile.c `u64`, br_root.c `void`); `#include "h_snd.h"` in k_field.c = 16 COMPILE_ERROR (measured) |
| `func_0010a370` | 0010a370 | h_snd.c | `u8` | declared int in datCalendar.c | `addiu $v0, $zero, 0x1` | 9 jal (dead(overwritten) 6, unused(branch) 2, unused? 1) | unchanged: every retail caller drops the result; "declared int" is a unit with no prototype (implicit int) or a K&R `extern` (mdlFile.c `u64`, br_root.c `void`); `#include "h_snd.h"` in k_field.c = 16 COMPILE_ERROR (measured) |
| `func_001712d0` | 001712d0 | Main/g_data.c | `u16` | declared u32 in _h_camp_imports.h | `daddu $v0, $zero, $zero` | 4 jal (wide 4) | unchanged: _h_camp_imports.h `u32`: `u16` view = 2 MISMATCH (h_camp.c FUN_00131090, FUN_0013c240), measured; 4 retail callers read the register unextended |
| `func_003082f0` | 003082f0 | Main/Battle/Data/datCalc.c | `s16` | declared s32 in datScript.c | `lb $v0, 0x0($v0)` | 29 jal (s16:dsll32 28, s8:dsll32 1) | unchanged: documented retail view (`config/retail_view_allowlist.txt`, with the retail instruction and the measured cost; the proto_conflicts gate fails the line if the caller agrees) |
| `FUN_001681d0` | 001681d0 | Camp/h_camp.c | `bool` | table word 007b9000[007b9c60] | `daddu $v0, $zero, $zero` | no `jal` (table word only) | unchanged: `bool` is `typedef int bool` in h_camp.c: already an int result (false hit of the textual `bool`) |
| `FUN_00169420` | 00169420 | Camp/h_camp.c | `bool` | table word 007b9000[007b9cc0] | `daddu $v0, $zero, $zero` | no `jal` (table word only) | unchanged: `bool` is `typedef int bool` in h_camp.c: already an int result (false hit of the textual `bool`) |
| `FUN_003973e0` | 003973e0 | Event/mt_misc.c | `u8` | table word 007b9000[007b9868] | `daddu $v0, $zero, $zero` | no `jal` (table word only) | **u32**: script command table word 0x7b9868; ScrCmdFunc is `u32 (*)` (scrCommonCommand.h); returns constant 0/1 (`daddu $v0,$zero,$zero` / `addiu $v0,$zero,1`) |
| `K_Seq_CheckDungeon` | 001b7ac0 | Kosaka/k_sequence.c | `u8` | table word DAT_0068EED0[0068f064] | `daddu $v0, $v1, $zero` | no `jal` (table word only) | **s32**: admini table slot `u8 (*adminiCheckFunc)` -> `s32 (*)` (admini.c, 2 spellings); retail caller adminiUpdateTask_Check `jalr $v0; beqz $v0` (0x27c6c8) reads the whole register; every callee ends in a full 0/1 (constant, sltiu) |
| `K_Seq_CheckField` | 001b78a0 | Kosaka/k_sequence.c | `u8` | table word DAT_0068EED0[0068f040] | `addiu $v0, $zero, 0x1` | no `jal` (table word only) | **s32**: admini table slot `u8 (*adminiCheckFunc)` -> `s32 (*)` (admini.c, 2 spellings); retail caller adminiUpdateTask_Check `jalr $v0; beqz $v0` (0x27c6c8) reads the whole register; every callee ends in a full 0/1 (constant, sltiu) |
| `K_Seq_CheckField2` | 001b79f0 | Kosaka/k_sequence.c | `u8` | table word DAT_0068EED0[0068f04c] | `addiu $v0, $zero, 0x1` | no `jal` (table word only) | **s32**: admini table slot `u8 (*adminiCheckFunc)` -> `s32 (*)` (admini.c, 2 spellings); retail caller adminiUpdateTask_Check `jalr $v0; beqz $v0` (0x27c6c8) reads the whole register; every callee ends in a full 0/1 (constant, sltiu) |
| `Y_Misc_SeqCheckMap` | 004242b0 | Yajima/y_misc.c | `u8` | table word DAT_0068EED0[0068f058] | `addiu $v0, $zero, 0x1` | no `jal` (table word only) | **s32**: admini table slot `u8 (*adminiCheckFunc)` -> `s32 (*)` (admini.c, 2 spellings); retail caller adminiUpdateTask_Check `jalr $v0; beqz $v0` (0x27c6c8) reads the whole register; every callee ends in a full 0/1 (constant, sltiu) |
| `adminiSeqCheckBtl` | 0027cae0 | Main/admini.c | `u8` | table word DAT_0068EED0[0068f070] | `sltiu $v0, $v0, 0x1` | no `jal` (table word only) | **s32**: admini table slot `u8 (*adminiCheckFunc)` -> `s32 (*)` (admini.c, 2 spellings); retail caller adminiUpdateTask_Check `jalr $v0; beqz $v0` (0x27c6c8) reads the whole register; every callee ends in a full 0/1 (constant, sltiu) |
| `adminiSeqCheckFacility` | 0027cb50 | Main/admini.c | `u8` | table word DAT_0068EED0[0068f07c] | `sltiu $v0, $v0, 0x1` | no `jal` (table word only) | **s32**: admini table slot `u8 (*adminiCheckFunc)` -> `s32 (*)` (admini.c, 2 spellings); retail caller adminiUpdateTask_Check `jalr $v0; beqz $v0` (0x27c6c8) reads the whole register; every callee ends in a full 0/1 (constant, sltiu) |
| `adminiSeqCheckTest` | 0027ca40 | Main/admini.c | `u8` | table word DAT_0068EED0[0068f034] | `addiu $v0, $zero, 0x1` | no `jal` (table word only) | **s32**: admini table slot `u8 (*adminiCheckFunc)` -> `s32 (*)` (admini.c, 2 spellings); retail caller adminiUpdateTask_Check `jalr $v0; beqz $v0` (0x27c6c8) reads the whole register; every callee ends in a full 0/1 (constant, sltiu) |
| `btlCond_ANALYZE` | 002c3270 | Battle/btlAIScript.c | `u8` | table word gBtlAiConditionTable[006974d4] | `sltu $v0, $zero, $v0` | no `jal` (table word only) | **s32**: gBtlAiConditionTable slot is `s32 (*)(BtlAction*, u32)`; retail callers (btlAICommand `jalr` then `sltu $a0,$zero,$v0`, 0x2c77d8) test the whole register; the callee ends in a full 0/1 |
| `btlCond_ENALLHP` | 002c29e0 | Battle/btlEffect.c | `bool` | table word gBtlAiConditionTable[0069745c] | `xori $v0, $v0, 0x1` | no `jal` (table word only) | **s32**: gBtlAiConditionTable slot is `s32 (*)(BtlAction*, u32)`; retail callers (btlAICommand `jalr` then `sltu $a0,$zero,$v0`, 0x2c77d8) test the whole register; the callee ends in a full 0/1 |
| `btlCond_ENBAD_ALL` | 002c1850 | Battle/btlEffect.c | `u8` | table word gBtlAiConditionTable[00697258] | `daddu $v0, $zero, $zero` | no `jal` (table word only) | **s32**: gBtlAiConditionTable slot is `s32 (*)(BtlAction*, u32)`; retail callers (btlAICommand `jalr` then `sltu $a0,$zero,$v0`, 0x2c77d8) test the whole register; the callee ends in a full 0/1 |
| `btlCond_ENCNT` | 002c16a0 | Battle/btlEffect.c | `bool` | table word gBtlAiConditionTable[00697228] | `xori $v0, $v0, 0x1` | no `jal` (table word only) | **s32**: gBtlAiConditionTable slot is `s32 (*)(BtlAction*, u32)`; retail callers (btlAICommand `jalr` then `sltu $a0,$zero,$v0`, 0x2c77d8) test the whole register; the callee ends in a full 0/1 |
| `btlCond_ENLV_O` | 002c15e0 | Battle/btlEffect.c | `bool` | table word gBtlAiConditionTable[00697210] | `xori $v0, $v0, 0x1` | no `jal` (table word only) | **s32**: gBtlAiConditionTable slot is `s32 (*)(BtlAction*, u32)`; retail callers (btlAICommand `jalr` then `sltu $a0,$zero,$v0`, 0x2c77d8) test the whole register; the callee ends in a full 0/1 |
| `btlCond_FRALLHP` | 002c28c0 | Battle/btlEffect.c | `u8` | table word gBtlAiConditionTable[00697450] | `xori $v0, $v0, 0x1` | no `jal` (table word only) | **s32**: gBtlAiConditionTable slot is `s32 (*)(BtlAction*, u32)`; retail callers (btlAICommand `jalr` then `sltu $a0,$zero,$v0`, 0x2c77d8) test the whole register; the callee ends in a full 0/1 |
| `btlCond_FRCNT` | 002c1650 | Battle/btlEffect.c | `u8` | table word gBtlAiConditionTable[0069721c] | `xori $v0, $v0, 0x1` | no `jal` (table word only) | **s32**: gBtlAiConditionTable slot is `s32 (*)(BtlAction*, u32)`; retail callers (btlAICommand `jalr` then `sltu $a0,$zero,$v0`, 0x2c77d8) test the whole register; the callee ends in a full 0/1 |
| `btlCond_FRLV_O` | 002c1590 | Battle/btlEffect.c | `bool` | table word gBtlAiConditionTable[00697204] | `xori $v0, $v0, 0x1` | no `jal` (table word only) | **s32**: gBtlAiConditionTable slot is `s32 (*)(BtlAction*, u32)`; retail callers (btlAICommand `jalr` then `sltu $a0,$zero,$v0`, 0x2c77d8) test the whole register; the callee ends in a full 0/1 |
| `btlCond_MYABLESKIL` | 002c2b20 | Battle/btlAIScript.c | `u8` | table word gBtlAiConditionTable[00697468] | `sltiu $v0, $v0, 0x1` | no `jal` (table word only) | **s32**: gBtlAiConditionTable slot is `s32 (*)(BtlAction*, u32)`; retail callers (btlAICommand `jalr` then `sltu $a0,$zero,$v0`, 0x2c77d8) test the whole register; the callee ends in a full 0/1 |
| `btlCond_MYLV_O` | 002c1550 | Battle/btlEffect.c | `u8` | table word gBtlAiConditionTable[006971f8] | `xori $v0, $v0, 0x1` | no `jal` (table word only) | **s32**: gBtlAiConditionTable slot is `s32 (*)(BtlAction*, u32)`; retail callers (btlAICommand `jalr` then `sltu $a0,$zero,$v0`, 0x2c77d8) test the whole register; the callee ends in a full 0/1 |
| `btlCond_MYMP` | 002c13d0 | Battle/btlEffect.c | `u8` | table word gBtlAiConditionTable[006971c8] | `xori $v0, $v0, 0x1` | no `jal` (table word only) | **s32**: gBtlAiConditionTable slot is `s32 (*)(BtlAction*, u32)`; retail callers (btlAICommand `jalr` then `sltu $a0,$zero,$v0`, 0x2c77d8) test the whole register; the callee ends in a full 0/1 |
| `btlCond_TURN` | 002c24d0 | Battle/btlEffect.c | `bool` | table word gBtlAiConditionTable[006973b4] | `xori $v0, $v0, 0x1` | no `jal` (table word only) | **s32**: gBtlAiConditionTable slot is `s32 (*)(BtlAction*, u32)`; retail callers (btlAICommand `jalr` then `sltu $a0,$zero,$v0`, 0x2c77d8) test the whole register; the callee ends in a full 0/1 |
| `btlCond_TURN_O` | 002c24f0 | Battle/btlEffect.c | `bool` | table word gBtlAiConditionTable[006973c0] | `xori $v0, $v0, 0x1` | no `jal` (table word only) | **s32**: gBtlAiConditionTable slot is `s32 (*)(BtlAction*, u32)`; retail callers (btlAICommand `jalr` then `sltu $a0,$zero,$v0`, 0x2c77d8) test the whole register; the callee ends in a full 0/1 |

## What stayed (measured)

Where the "declared wider elsewhere" declaration is a retail view (the unit's retail translation unit visibly saw another declaration: its callers read the unextended register),
making the declaration narrow adds the extension and the unit stops matching; making the definition wide removes the extension from the other callers. The evidence is in
`config/retail_view_allowlist.txt` (the `proto_conflicts` gate fails a line whose caller agrees now: `stale: 0` in the gate run below) and in comments next to the declaration. The
ones that were not documented I measured here:

| declaration | tried | result |
|---|---|---|
| `comuDataGetLinkType` in `comuSasoi.h` (`s32`, comment: retail callers use the result as a plain int) | `s8` | MISMATCH `FUN_003c28a0` (`comuSasoi.c`), `FUN_003c15d0` (`comuTimerSequence.c`) |
| `extern int comuDataGetLinkResourceId` in `mt_evtCustomEvent.c` | `u16` | MISMATCH `evtCustomEventUpdateHiruSasoiTask`, `evtCustomEventUpdateUwakiHakkakuTask` |
| `func_001712d0` in `_h_camp_imports.h` (`u32`) | `u16` | MISMATCH `FUN_00131090`, `FUN_0013c240` (`h_camp.c`): the callers test `& 0x20` on the unextended register |
| `k_field.c`: `func_00109170` has no prototype (implicit `int`, result dropped) | `#include "h_snd.h"` | 16 COMPILE_ERROR (the header conflicts with the unit's own declarations); nobody reads the result, left |
| `FormationMenuState.onInput` callees | `u16` definitions | MISMATCH `func_002be620`, `func_002be9e0` (above); the slot was widened instead |

Also left: the 24 `btlCond_*` tests that are `u32` while the table slot is `s32` (MYHP, MYBAD, FRID, ENID, FRHOJO, ENHOJO, ESCAPE, SUMMON, MYHANSYA, ... DOWN, SLIP, ENOVERLV,
MYHOJO): signedness only, no narrowing; the same functions are passed as `FormationPredicate = u32 (*)(BtlAction*, u32)` to `func_002c1080` / `btlAICommandSelectCandidates`, so
one type for both uses would need `BtlAiConditionTest` and `FormationPredicate` to agree first (not a port defect: the register is the same). Not touched.

## The gate

`python tools/return_audit.py` (`ninja returns`) gets two classes next to `FALL-OFF` and `VOID`:

* **`NARROW-CB`**: a first-party definition returning `u8`/`s8`/`u16`/`s16`/`char`/`short`/`bool`-as-a-byte whose address a retail data word or a `lui`/`addiu` pair takes (the tool already
  derives that set for its callback classes: the splat `bin` ranges of `config/slus21621.yaml`). `bool` resolves through the unit's own `typedef` (`h_camp.c` and `g_data_2.c` say `int`
  and are not findings; a unit with none gets `mw_harvest_compat.h`'s `u8`). Third-party trees are soft (listed with `--all`, never fail).
* **`NARROW-SLOT`**: a function-pointer type with a narrow result in first-party code (struct field, typedef, parameter, local; comments and strings blanked). Third-party headers
  (`include/cri`, `rw`, `sce`, `lib`) count as vendor like their sources.

Both fail the gate unless a line of `config/return_audit_allowlist.txt` (with a reason and the frozen-seed rule) covers them: the line would record the retail caller that extends the
result. Run on `p3fes-complete` the tool reports 21 `NARROW-CB` + 3 `NARROW-SLOT` first-party findings (and the 16 third-party callbacks as info); after it, none, and the allowlist did not grow.
`tests/test_return_audit.py` has 15 new tests (53 -> 68 in that file) (the classes, the bool typedef resolution, headers, comments, vendor paths, judging).

## Orpheus impact (read only)

I ran Orpheus' own pass (`tools/p3_narrow.py` of <worktree>, `reasons` with `config/retail_fnptr_words.txt`) on copies of `src`/`include` of `p3fes-complete` and of this branch:

| | all trees | first-party | table | "c" | "decl" |
|---|---:|---:|---:|---:|---:|
| `p3fes-complete` | 128 | 56 | 23 | 1 | 32 |
| a work branch | 99 | 35 | 2 (`FUN_001681d0`, `FUN_00169420`: `bool` is `int` there) | 1 (`datGetLevel`: battle.c's `#define datGetLevel datGetLevel_u8`) | 32 |

So after the bump the widen pass has no retail-table function left to widen; what it still lists are the 32 retail views (every one in `config/retail_view_allowlist.txt`, measured
above, or documented next to the declaration) plus the three false hits. (Orpheus' 52 counts only the units its mirror compiles; the "~5 more" of the port count are its own `overrides/`
/ `src/` declarations, which this tree cannot see.) What the parent needs to change when the submodule is bumped (git grep on `origin/main` and `fix/stack-layout`, names unchanged, only types):

* `tools/gen_port.py:2486` `BOOL_U8_RETURNS = {"btlCond_ANALYZE", "btlFormationHasEntry"}`: `widen_narrow_returns` requires exactly one `u8` definition of each (`die(...)`), and
  `btlCond_ANALYZE` is `s32` now (`btlFormationHasEntry` is already `u32` in the decomp at). Remove both entries or the pass dies at the bump.
* `docs/p3/bug-classes.md` (class 20, "For the decomp"): this batch is that item; `docs/porting.md:97` ("the readability pin also spells ... `btlCond_ANALYZE` as `u8`").
* `tools/p3_narrow.py` / `tools/p3/check_abi.py`: no change needed; they should simply find fewer functions.
* `config/vendor_decls.txt:7` names `src/rw/rwcore.c FUN_004f8690` (now `s32`, was `bool`): re-check that row if the vendor-decls tool reads return types.
* No `config/mirror_fixes*`, `overrides/*`, `tools/p3/data/*.tsv` (the twinmap rows name the functions, not their types) or `src/` line spells an old type of the changed functions.

## Left for others

* The 16 third-party NARROW-CB callbacks are fixed here only as far as the types go (Ghidra output); `re4/mwsfdfrm_query_af58.c` declares `extern Uint32 func_0059dac0;` etc. (signedness only).
* The u32/s32 split of the `btlCond_*` family (above) and the `FormationMenuState.onInput` callees' first parameter (`u32 unused` in `func_002be580`/`5d0`/`5f0`, the slot says
  `FormationMenuState*`) are type disagreements without a width: no port defect, not changed.
* The retail views of the "decl" class stay: each one is one retail unit that saw a wider declaration than the callee's body returns. The port has to give those callers the narrow type
  (Orpheus `align_narrow_returns`) or widen the callee; the decomp keeps both because both spellings are what retail's units compiled.

## Gates

Run on epyc-vps (`localhost/p3decomp-ci`, `nice -n 19`, 4 CPUs; the host clock is UTC = local EST + 5 h) on the code tip `f0d6f30bb` (the notes commit adds only this file), 15:29:44 to
15:50:16 (20 min 32 s). An earlier run on `10219260b` (before `NARROW-SLOT`) passed the same gates, 15:08:58 to 15:27:21.

| gate | result |
|---|---|
| full `tools/verify.py` against the baseline report | `14049 14049 differences: []`: first-party 8,238 MATCH + 7 NONMATCHING of 8,245, 0 COMPILE_ERROR, every row status-identical |
| `reloc_audit.py --gate` | rc 0, 0 functions reference a call target that is not the address retail calls |
| `name_audit.py --gate`, `name_dupes.py --gate` | rc 0 |
| `return_audit.py --gate` | rc 0: 2,907 findings, 152 hard (9 first-party allowlisted as before, 143 third-party baselined), 0 new, 0 allowlist/baseline problems; `--all` lists 0 `NARROW-CB` and 0 `NARROW-SLOT` (the p3fes-complete tree: 21 + 3 first-party, 16 third-party) |
| `defuse_check.py --gate` | rc 0, conflicts 0, allowed 33, stale 0 |
| `ninja protos lint literals data reloc defuse` | rc 0 (`decomp_lint: 532 files, 0 findings`; call sites agree: conflicts 0, allowed 33, stale 0) |
| `proto_conflicts.py --gate --lint` | rc 0 (the retail-view lines of `config/retail_view_allowlist.txt` are all still needed) |
| `eol_check.py a3f9fd732` | 19 changed files, 0 with a wrong line ending (the notes file is checked again after its commit) |
| `link_report` | unchanged: 251 candidate units, 9,396 functions from C, 3,797 from retail's bytes, 3 demoted; `image_sha1` `9203646d9aa4...`, `plan_sha1` `a5808cb568fd...`, both equal to's `build/linked_report.json` |
| `plausibility_audit.py --gate --callcast --unions --unions2 --puns --launder --pragmas --rwslots --argcast` | rc 0, every findings |
| `python -m pytest -q tests` | 1,177 passed, 4 skipped, 12 subtests (1,170 before the 7 `NARROW-SLOT` tests; the file went 53 to 68 tests) |
| `configure.py --force-split` then `ninja` | rc 0, loadable image `9203646d9aa48ff24eb4ba4b328b02df468a9483` OK, `SLUS_216.21` `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb` OK |
| `progress.py --check-dir progress --readme README.md` | "progress is what this build measures: game code 99.79% (8,238 of 8,245 functions, 3,525,924 of 3,533,252 bytes), whole executable 74.80%, 8,241 essential functions linked from C" |

## Commits

| commit | content |
|---|---|
| `919bce0cb` | the 21 first-party functions and the two narrow slot types (13 AI condition tests, 7 admini checks, `FUN_003973e0`, `onInput`) |
| `24f45130d` | the 13 CRI ADX and 3 RenderWare callbacks (`s32`) |
| `10219260b` | `NARROW-CB` in `tools/return_audit.py`, tests, `CONTRIBUTING.md`, `building.md` |
| `f0d6f30bb` | `NARROW-SLOT`, vendor headers in `is_vendor`, tests |
| (this file) | `docs/notes/recovery-inventory-36.md` |


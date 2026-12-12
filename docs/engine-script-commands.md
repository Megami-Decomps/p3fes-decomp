# Change one field script call

[Engine guide and address key](engine-for-modders.md) · [502-row command index](data/script-commands.tsv) · [Columns and regeneration](data/script-commands.md)

**Worked edit:** For the Aigis branch of `support_dead`, change the signed halfword at **BF `0xd02`** in DATA `FIELD/SCRIPT/FUKA.BF`. It is `04 00`, the message index in `PUSHS 4`. Choose another compatible record in the same message bank. This changes what the branch queues **and** what it can wait on, without changing the queue handler for every script.

## Choose the right bank

`K_Data_LoadFldMainScript` loads global interactions from `FIELD/SCRIPT/FIELD.BF`. `K_Data_LoadFukaScript` loads `FUKA.BF` for the supporter. Room initialization normally uses a third bank: `K_VPad_RequestFieldScript` and `K_VPad_InstallFieldScript` copy the BF bytes from `field/pack/fMMM.bf` in the current PAC, or request a loose `field/script/fMMM.bf` without a PAC. A missing packed member is not retried loose.

For example, `F007_001.PAC` and `F007_002.PAC` have identical member 0 at PAC `0x100` (length `0x44158`); there is no loose F007 bank here. `f006_001_init` and `f006_003_init` are procedures 0 and 2 of `f006.bf`, **not** `FIELD.BF`.

`K_Field_UpdateRootTask` can start a **new** task at each of these states. With a field buffer present, the ordinary procedure index is `minor − 1`. For majors 20–28 or 40–48 in states 3, 5, 8 and 11, use `minor − 50` for minors 50 and up, skip 1–49 and handle zero as shown.

| State | Published phase | Script storage | Special path |
|---|---|---|---|
| 3 | 0 | Private field-buffer copy | No event scene; skip special minor 0 |
| 5 | 3 | Private field-buffer copy | Skip special minor 0 |
| 8 | 1 | Field buffer in place | No event scene; for special minor 0 copy the dungeon floor script if present |
| 11 | 2 | Private field-buffer copy | For special minor 0 instead run the block script in place |
| 15 | 1 | Field buffer in place | Keyfree event path, `minor − 1` |

`scrCreateTaskFromScriptMemory` copies; `scrCreateTaskFromHeader` borrows. Retain the backing bytes while borrowed or relocated pointers survive. In `f007.bf`, procedure 0 starts at BF `0xbe70`. COMM 215 at `0xbe78`, `0xbf40` and `0xbff4` supplies the phase for comparisons with 1, 2 and 3 via `PUSHREG`.

## Locate the instruction

`FUKA.BF` starts at DATA `0x471fc000` (ISO `0x8e751800`) and spans `0x2e81` bytes. Check `FLW0` at `+8`. Starting at `+0x20`, each descriptor has four words: type, element width, count, BF offset. All 122 distinct field banks checked use this order and these widths. **Header `+4` is the strings offset in this sample, not EOF.** Bound every span against the actual container length.

| Type | Width | FUKA count @ BF offset | How to use it |
|---|---:|---|---|
| 0 procedures | 32 | 11 @ `0x70` | `support_dead` is procedure 0, word PC 0 |
| 1 labels | 32 | 83 @ `0x1d0` | Row 15 at `0x3b0`: PC `0xa4` → BF `0xec0` |
| 2 instructions | 4 | 791 @ `0xc30` | BF offset = `0xc30 + 4 × PC`; `PUSHI` and `PUSHF` also consume the next word |
| 3 MSG | 1 | `0x1505` @ `0x188c` | Record 4 entry at `0x18cc` → `0x188c + 0x20 + 0x328 = 0x1bd4` |
| 4 strings | 1 | `0xf0` @ `0x2d91` | These trailing bytes are still part of the BF |

`scrStartScript2` locates sections by type; `scrStartScript` checks the procedure index against descriptor 0 by position. Require a terminated name within 24 bytes. The embedded BMD is relocated in place; read the offsets from a fresh file and do not relocate twice.

## Follow one report through its wait

On an eligible floor `K_Support_UpdateSupporterProcTask` scans in state 1 when enabled and **`gFrameCount − timestamp > 900`**, not at equality. State 0, every `K_Support_SetPeriodicDisabled` call (disable or enable), each scan and the return from state 3 reset the timestamp. The stage-2 Reaper check has a separate once-only condition ahead of the timer.

One scan can start several priority-10 tasks. `PeriodicListDown` tests defeat (DEAD or HP ≤ 0), not the DOWN status. Each task borrows its slot's record as user data. Suppose one qualifying member is Aigis, character ID 3. The list index, character ID, assist slot and message index are four different numbers.

| BF offset | Instruction or handler | Stack and result |
|---|---|---|
| `0xc3c` | COMM 304 → `K_Cmd_GET_SUPPORT_MEMBER_COUNT` | No arguments. `PUSHREG` copies the count published from the task record. |
| `0xc5c` | COMM 305 → `K_Cmd_GET_SUPPORT_MEMBER_ID` | Index on top. For this list require `0 ≤ index < count ≤ 3`. The script tests IDs 2, 3, 4, 5, 7, 8, 9, 10. |
| `0xcf8`, `0xd00` | `PUSHS 6`, `PUSHS 4` | ID 3 chooses assist slot 6 and message 4 (`HUKA_SUPPORT_AEGIS_DEAD`). The operand at `0xd02` feeds message local 4. |
| `0xec0–0xec8` | Push message then slot → COMM 284 | `K_Cmd_QUEUE_REPORT_MESSAGE` reads `(slot,message)` top first, captures this script's BMD and enqueues. No script result. |
| `0xee0–0xee8` | Push final pair → COMM 315 | `K_Cmd_REPORT_MESSAGE_DONE` retries while **that pair** is present, across owners. It does not wait for every pair. Cancellation can also remove a pair. |
| `0xeec` | `END` | With a CALL address on top, return to saved PC + 1. Empty stack: stop and schedule destruction. |

`fclMiscUpdateMsgAssistTask` processes the queue. Request mask 1 waits for both sprites, 2 means started (not necessarily open), 4 waits for closing to finish. Use slots **0–10** even though an assertion admits 11. `fclMiscRequestSlotLoad` queues the slot. `fclMiscUpdateSlotLoads` selects `facility/i_jmes01.spr` for slot 0 and `facility/i_jmes_b06.spr` for 6 in both scenarios; 1 and 9 have scenario exceptions. Releasing the window handle does not transfer BMD ownership. `kwlnTaskExists` still sees destroying tasks: the supporter waits for all 16 task slots to clear. Destroy delay 2 need not mean two rendered frames.

## Redirecting a COMM rather than its argument

Opcode 8 at VA `0x69d400` dispatches to [CodeFunc_Comm](../src/Script/scrTraceCode.c) (`0x35cf20`). The **signed** halfword at instruction `+2` indexes `gScrCmdTable` at `0x7b92b0 + 8 × id`: handler VA and `paramCount`. The C initializer is a stub. The assertions evaluate the handler assignment but do not prevent a bad call. Check bounds, non-null target and stack depth yourself.

- Match **what the script pushes** to the new row's pop count, not just what the handler reads. Parameters are read without popping; index 0 is last pushed. Check tags, owner data (`scrGetUserData`), retry behavior and any expected result. Handlers receive no explicit C arguments here.
- Ordinary slots are 0–26. Tags 0/1 hold integer/float values; 2/3 index globals. Unary minus writes back through 2/3, though no producer was found in the code or field banks. Tag 4 holds a CALL PC, 5 a string pointer.
- A zero C return yields without dispatcher pop or PC advance. `scrTraceCode` increments `cmdTimer` and `timer`; retry can repeat side effects, so make retries idempotent. Nonzero pops `paramCount` words and advances PC only if unchanged. `pop_words` is not a prototype: COMM 486 even has a `void` declaration.
- `scrSetIntReturnVal` or `scrSetFloatReturnVal` publishes to tagged slot 27. `PUSHREG` can copy an old result. A yielding handler can also publish (500). The script result is not the C return.

The [index](data/script-commands.tsv) has 488 bound rows and 14 nulls: `4,5,17,29,30,31,32,34,35,36,37,41,45,47`. Row 29 still has pop count 2. A new native command needs a validated row and revised count/layout, **not a new opcode**. There is no registration API here; row 502 would overwrite the count at VA `0x7ba260`. Do not assume holes are spare or grow the matching table in place. Length changes in a BF also require revisiting word PCs, section offsets and container lengths.

The field scan covers 490 packed and 36 loose copies, 122 SHA-256-distinct banks, 60,160 stored COMM sites and 204 IDs. No site hits a null handler. ID 215 has 595 sites in 47 banks; 305 has three, all in FUKA; 501 has 34 in nine banks. These are not execution counts or a census of non-field scripts.

Before redirecting a reply, [audit the selected row and both messages](modder-joins.md#dialogue-audit), not just the BF.

## Check the edit

Let the supporter scan naturally before and after the change. Capture bank, procedure, word PC, opcode, owner, stack pointer, operands, queue pair, command timer, PC after dispatch and destruction. `gTraceCode` logs only the operand, so it cannot distinguish retries from different sites with the same value.

**Edit** the message operand at BF `0xd02` for this branch. **Do not edit** the shared COMM handler or confuse the message index with its assist slot.

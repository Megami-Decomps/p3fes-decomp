# GGlobalWork: one object or several?

`DatGlobal` (`gGlobalWork`, 0x836200, 0x4898 bytes) is one struct in our headers. Five functions only match when a sub-region
is reached through a placeholder of its own (`D_0083a21c`, `D_00836773`, `D_00836458`, ...) or through a struct overlay, which
raised the question whether the original had several adjacent globals that our struct merges. The test, and its answer:
**no split**; `DatGlobal` stays one object, and the five functions stay demoted with this analysis in their `Residual:`.

## Method

`python tools/data_base_map.py 0x836200 0x83aa98 --big 0x836200 --region NAME:ADDR:SIZE ...` (tests/test_data_base_map.py)
decodes retail's text with constant propagation and reports, for every access that reaches the range, the base the code
materialised:

* **OWN**: a register built by `lui`+`addiu` holds the sub-region's own address (`lui 0x83; addiu 0x6458; lbu 0x24`), or the
  address is taken (`addiu` result inside the region);
* **BIG**: a register holding the large object's start plus an unknown index (`addu`) is used with a displacement that is the
  member offset (`lb 0x5a7($a2)` with `$a2 = 0x836200 + i * 4`).

OWN does **not** discriminate: `gGlobalWork.x.arr[i]` also materialises the member's full address (symbol + offset) in one
`lui`/`addiu` pair. BIG is the evidence: code that reaches a region as the object's start plus its member offset treats the
region as a member of that object.

## Region table (approximate: functions are found by their prologue)

| region | address | BIG fns | OWN fns | both ways |
|---|---|---:|---:|---|
| heroName | 0x836200 | 2 | many | 177410, 177db0 |
| heroUnit / heroEquip / unk_4528 / shopStockHistory | 0x836224 / 0x83678c / 0x83a728 / 0x83a834 | 0 | 21 / 4 / 4 / 2 | no |
| socialLinkStat | 0x836276 | 2 | 7 | no |
| social block | 0x836274 | 3 | 34 | 16de50 |
| calendarWork dates | 0x8367a7 | 1 | 3 | 17ac60 |
| heroPersona | 0x836ba8 | 9 | 14 | 1748c0 174c10 174e70 174fb0 175820 |
| compendium | 0x836e1c | 2 | 6 | 17ca10 |
| flags | 0x83a21c | 1 | 14 | 16f1f0 |
| auxData / partyIds / calendarSlots / charIdBits | 0x83a4dc / 0x83a6dc / 0x83a718 / 0x83a8c4 | 1 / 7 / 5 / 1 | 4 / 21 / 4 / 3 | 16f3e0; 16ea80 17c350 17c590; 17c350 17c590; 17b100 |
| personaSlotBits / pairCounters | 0x83a8f0 / 0x83a730 | 1 / 3 | 4 / 3 | no |
| meetMonth/Day | 0x836734 | 1 (172d70, the old `heroName + 0x534` cursor) | 1 (172cc0) | no |
| pending event, linkPicks, event_248, event slots, extraCounters | 0x836458.. 0x836773 | 0 | 3 / 1 / 4 / 3 / 2 | never |

Reading: nearly every region is reached from the object's start with a member displacement somewhere, so `gGlobalWork` is a
real single object for them. The social-event runtime region (0x836458..0x83677c, meetMonth/Day aside) is only ever reached
from its own addresses, which is consistent with separate globals **and** with members whose address was taken as a pointer
first. Splitting the block (save chunk 3 copies 0x508 bytes from its start as one span) to reproduce two functions' address
shapes would be a codegen-motivated restructure, not recovered truth, so it was not done.

## What the shapes are

* An array member plus a variable index, written as `member + i`, makes mwcc add the index to the object base and the member
  offset last (`lui; addu; addiu 0x401c`). Retail has the constant first (`lui; addiu; addu`): a pointer rvalue, not a member
  access. An identity cast reaches it: `(u32*)gGlobalWork.flags + index / 32` matches `FUN_0017b660` (0 edits) and
  `(u8*)SOCIAL_LINK_BLOCK->extraCounters + index` matches `func_0016ddd0` (0 edits). Both are steering casts, so neither is
  committed.
* `FUN_001729d0` reads `lui/addiu 0x836458` then `lbu 0x24`: a pointer to the event record, then a field. A local
  `ComuSasoiCandidate* record = &SOCIAL_LINK_BLOCK->event_1e4;` is folded back into one load by mwcc (4 to 5 edits); no member
  form reaches retail's shape.
* `func_0017ac60` is BIG (`0x836200` plus 0x5a7..0x5ae): one struct, and the dates folded into the base register by
  `opt_loop_invariants` are what differ; the overlay that matches is a pun (`struct { u8 unused[0x5a7]; ... }`).
  **Update (floors round): MATCH, no overlay.** `DatGlobal* global = &gGlobalWork;` then `global->calendarWork.dates[i]`
  (the way `func_0017adf0` reaches the same array) keeps 0x5a7 as the load displacement: the walk is `gGlobalWork + i * 4`, base
  first. Reading through a pointer to the dates folds the 0x5a7 into the base. The same shape (a pointer to the OWNER object, the
  member then the element in the access) is what to try on the other three.

The four demoted functions keep the honest member form and a `Residual:` that cites this note: `func_0017ac60`,
`FUN_0017b660`, `func_0016ddd0`, `FUN_001729d0` (812 + 180 bytes).

## Addendum (floors round): two of the four closed with typed forms

The "pointer rvalue" shape needs no cast. mwcc folds the member address into one `lui`/`addiu` constant when the source READS an
element of the array member, and keeps the index-first shape when the source FORMS a pointer `member + i`:

* `FUN_0017b660` (11 -> 0): `return (gGlobalWork.flags[index / 32] & (1u << (index % 32))) != 0 ? 4 : 0;` in both arms (the old
  `word = gGlobalWork.flags + index / 32; ... *word & mask` was the pointer-forming spelling). Same shape as `datGetFlag`.
* `func_0016ddd0` (5 -> 0): a local `u8* counters = SOCIAL_LINK_BLOCK->extraCounters;` indexed at each use
  (`counters[index]`), not a single `counters + index` pointer.

`FUN_001729d0` still differs by 4 (direct element, a local record pointer and an inline accessor were measured: all fold the
whole offset into the load); `func_0017ac60` is an earlier batch's row.

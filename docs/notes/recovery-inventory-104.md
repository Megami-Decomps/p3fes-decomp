# Recovery inventory 104: A7: reviewed UI, calendar, Persona and engine operands

a work branch, December 12, 2026. Base: green 596 `677f38ec629d50c4cf654851a387538e65f92b21`. Counts below are for this batch, not the combined train. Input <worktree>; independent decisions and per-origin evidence in <worktree>{jsonl,md}`. Replay files in <worktree>.

## Reconciliation

| Decision | Rows | Literal sites | Application |
| --- | ---: | ---: | --- |
| Approved HIGH enum | 177 | 289 | 98 scoped selectors, 87 explicit value lists |
| Approved HIGH manual | 26 | 52 | 19 callback/receiver splits (40 sites), seven other rows (12 sites) |
| HIGH held by policy | 4 | 8 | No contextual aliases on shared channels 3 and 4 |
| MEDIUM held | 18 | 32 | Missing proof recorded per row |
| LOW held | 53 | 85 | No inferred meaning or numeric allowlist |
| Total | 278 | 466 | 203 approved, 75 explained holds, zero MATCH skips |

183 approvals as proposed and 20 with corrected spellings. The 341 conversions cover 79 keys in 52 C files: 121 case labels, 113 masks, 76 arguments, 30 comparisons and one bound. No additional stores, calls, sibling selectors or macro arguments were authorized. No existing function, data or field names changed.

- `f4cf78ed`: 163 new constants in 23 headers and 37 existing names checked by value. `a9b5293c` fixes the initial Camp compile failure: the local `CampConfigRow` and its existing `CAMP_CONFIG_ROW_CONFIRM = 7` belong in the same header as the two configuration rows. No changes to the confirm operands.
- `561cd43b`: `manifest_render.py` preview and transaction agreed byte-for-byte, with zero errors or warnings. `exec.jsonl` reconciles 663 records = 562 rendered (177 enum + 200 constants + 87 families + 98 rules) + 26 manual instructions + 75 holds. Each selector independently and their union matched the 289 reviewed coordinates, old tokens and replacements. The numeric character identities E2–E7 use a six-value explicit list, not the entire character namespace.
- `4b72bb83`: apply those 289 sites with five includes. Shop choices use the same byte for link ID and node kind (`fclShopMisc.c:8123–26`). Reuse `FclShopAction`, requiring the result of `fclShopRootNodeTakeResult` immediately before the switch. No other `messageId` use. The shop BMD, weapon and antique rows corroborate what the tier and rank consumers do, not whether a purchase can trigger a link.
- `e2f84838`: 52 hand operands. Separate Book and RowMenu, picker, fusion and party panels, Request and MC windows, Wand and Cup. Modes 2/3 are panels within fusion preset 10; 7/8 reuse HELP/DETAIL. The sprite texture binding excludes the flash/wind discard arms. The two 16-bit clear forms keep `(0xffff & ~NAME)`; the 32-bit panel clear keeps `~(u32)NAME`. No inverse-mask rule on the entire field.

## Evidence boundaries and holds

- MSG1 speaker and bust-up operands agree with the corresponding portrait archives. The PM2 selector high nibble minus one maps E519_070 `a01f` to slot 9 and E570_010 `8009`/`800f` to slot 7; PM1 contains the corresponding choices. No inferred slot 8. The six camp messages at `0x5d7ae0` were distinguished by body, not truncated label. The three battle atlases distinguish BLOCK from MISS. Existing shuffle captures corroborate transitions, not injected state or an instantaneous orientation. No new runs.
- Sound names describe triggers, not timbre. The SQ directories and IOP selector logic identify a record independent of the replacement slot. e277 reuses `NMUI_SOUND_CUE_3`; e279 names the noncash reward, barter and balance-delta triggers rather than treating every change as a purchase. e418 reuses `KWLN_PRIO_DRAW_FIRST`. e302/e303 (`mdlFile.c`), e364/e367 (`btlSupport.c`, `btlVoice.c`) stay numeric: contextual busy checks and starts do not establish exclusive channel identity. The unambiguous ENV fallback is not the shutdown sweep; the voice defaults do not include the parameter path.
- The skin threshold is on total bone count, not the used palette. Track kind 2 selects output mode 2; the matched BED comparison covers `+0x8a0..8ff`, not the entire files. The pair mask does not assign individual meanings to 0x40 and 0x80. `MODEL.TBL` bit 8 requests the battle environment-map pass, not a character identity. Bit 2 also affects the alpha test. Both Persona rosters mark 192–223 at 0x10. The instant-kill guard's zero return still sets ENDURE; it does not grant blanket immunity.
- The retail disc-type SCMD loads 3 at `0x510e64`, not the nonmatching C's 1. Compare [SCMD](https://github.com/ps2dev/ps2sdk/blob/master/ee/rpc/cdvd/src/scmd.c), [media codes](https://github.com/ps2dev/ps2sdk/blob/master/common/include/libcdvd-common.h) and [card attributes](https://github.com/ps2dev/ps2sdk/blob/master/common/include/libmc-common.h). No SDK import. MC low-word 13 has permission/hidden-file failure paths; 111 is not uniquely an absent card.

## Exact proof and gates

Replayed all 278 site hashes on both 595 and 596 against each revision's own sources and census. The 16 changes cover 36 operands: e51 held; e100, e270, e314, e279, e336–340, u936, u1221, e449–450, u1222 and e253 approved. The old ordinal is meaningful on its own before side only. The full-text check against 596 accounted for each substitution, the five includes and the Camp declaration relocation separately from the AST proof.

- `09a0820e` follows the relocated `CampConfigRow` in `tools/enum_sites.py` and excludes options 2/5 from the legacy field rules. The regression test checks that only CONFIRM is eligible there. All 35 pre-existing rules whose families now contain new names were also scanned on the final tree: zero remaining hits for those names. `enum_sites.py --check --rows build/rows.tsv`: **177/177 OK**, zero rule problems or warnings. In a separate diagnostic, adding `--raw` also checks the entire key/value without the bank guard: 175 OK, two `census-left` (e120/e121). All 11 reported operands are **exactly** held BSE arguments e107 (10) and e312 (1), not COMSE omissions. The sets of file, line and byte column match, and the BSE arguments must remain numeric.
- Exact `verify-sites` using a work branch f24c8ca0d4, explicit reviewed coordinates, 596 before source and final C/header tree: **341 converted, 44 without named AST records, 0 problems**. Raw literals 13,497 → 13,156; named records 21,345 → 21,642. The unmodified 596 selector engine handled the rule scan and apply. No site exceptions or projected substitute census.
- Epyc full verification against `merged596.json` after the Camp fix (01:23:25–01:26:07 EST): **14,049 addresses, zero status or normalized-diff changes**, 10,247 MATCH / 3,800 NONMATCHING / two STUB, first party 8,238 MATCH / seven NONMATCHING. No compile errors on the rerun. `configure.py --force-split` passed. `readability.py --gate` passed: `magic_key` 720 → 675, `magic_site` 10,839 → 10,522. The dashboard counts keys with at least three sites, not every raw literal. No baseline/docs ratchet commit by project decision: train 597 regenerates once after merging. `gen_game_ids.py --check` passed on the read-only PC reference with identical generator, inputs and headers.
- `ninja -j4`: both SHA-1 checks OK, loadable `9203646d9aa48ff24eb4ba4b328b02df468a9483` and SLUS `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb`. Linked report identical to 596, including the three pre-existing external-symbol demotions. Progress/README check passed (game code 99.79%, whole executable 74.80%).
- Audit run through 01:46:21 EST: protos/conflicts, lint, literals, data, protonames, relocation, plausibility (all requested switches), name audit/dupes/truth, provisional, returns and def-use passed their gates. No new baseline findings; P4 body/weak checks unavailable on epyc. The existing prototype and return debt was not changed.
- The first pytest run found the old memory-card enum inventory and stale generated source links. `6128487c` extends the exact expected set and asserts ACCESS_DENIED = 0x0d. `f2cda59b` regenerates four data-table pages, changing only source line links and labels. Both focused tests and `gen_data_tables_doc.py --check` passed.
- Full pytest rerun: **1643 passed, 4 skipped, 12 subtests passed in 500.16s (0:08:20)**. `ninja readability` passed as well as the raw gate. Checks finished by 02:06:19 EST.

## Orpheus references

No renamed existing symbol, address or calling convention. As a precaution, `git grep -wF` on Orpheus `origin/main` e39299a78c (excluding `parked/p4`) found no references to the 20 discarded proposal spellings or the 163 new names. `CAMP_CONFIG_ROW_CONFIRM` retains its name and value.

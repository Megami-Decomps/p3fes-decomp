# Recovery inventory 103: Gameplay literal review and application

Base `677f38ec629d50c4cf654851a387538e65f92b21`, for train 597. One staged proposal, two separate decisions: is the meaning independently supported, and does the selector write exactly those literals? The input SHA-256 is `3db8cc8dd33b42764dea325f6ebcd5694b329da1a15b299105d166a652d217f2` (JSONL). `b` and `f` refer to lines of the earlier battle and field review sheets, `e1:` to the earlier e1 TSV. The two views of b740 count separately.

| Input | HIGH rows / sites | MEDIUM held | LOW held |
|---|---:|---:|---:|
| Battle, including the three e1 packet rows | 82 / 190 | 149 / 434 | 78 / 248 |
| Field, options and progress | 52 / 66 | 136 / 157 | 20 / 26 |
| Total | 134 / 256 | 285 / 591 | 98 / 274 |

All 1,121 coordinates are distinct. The reviewed pair `names/a7rev-raise-gameplay.{jsonl,md}` in the review workspace gives each verdict, prior ID, evidence and coordinate list. The 383 holds retain individual reasons, routes and logging instructions. In particular, mixed UV/color modes (including 6), other model packet masks, channel/cue choices, story flag guesses, unobserved transition meanings and numeric candidates are **not** approvals. No provisional additions, no changes to the acceptance list or existing identifiers.

## Evidence and boundaries

Read the literals and enclosing operations on the 596 image before judging the raises. Checked the actual USA disc (SLUS SHA-1 `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb`), original traces and previously established data and API meanings. The traces below are prior measurements, not new runs. Forced encounters, rewards and time of day give access only: no forced value is evidence for its own meaning. No P4-name argument.

| Rows | Independent checks and limits |
|---|---|
| b47–52, b221/223 | Both local X offsets change sign before layout. Replaying the same shot records at 0x693d10 with 5 vs 7 reverses handedness; the init permission is not the live flag. In hshf0 the panel word goes 0/4000/c000/4000 around intro begin and the activity poll. |
| b58–146, b740 | Tactic confirmation feeds the final assignment, and two changed rows coincide with the changed tactics at flip 1909. BP_ALL Skill/Item UVs identify slots A/B, not always current/previous. The fusion recipe result leads both layouts (hfl10 flip 3853, mask 0x2 with mask 0x1 clear); corrected the two conflicting member comments. The two pose controllers share a dirty bit, not the nested motion type. |
| b158–193, b248–294 | Matched actual BP_ALL/AGS/AGS2 SPR0 labels, including MISS, BLOCK, REFLECT and modifier decrease, to the draw frame selectors. Skill target kinds 1/2 copy all candidates, not necessarily all hits (SKILL_F plus DATMSG.PAK descriptions). The party trace distinguishes enabled, entries created, selected unit and PC detail. |
| b339–356, b389–418 | f1b-birth 11015–22: status load, five portrait polls, creation, message and sequence. BRP_BASE message 0 is the level-up message. At 11252 the card timing starts; 31+41+21 reaches 11345, followed by child position changes at 11376/11407 and polling from 11437. Do not infer success from the model start attempt or the stalled combine poll. Matched gain, label and hide paths against the separate growth-panel ablations. |
| b469–508, b566, b609–611, e1:1093/1109/1113 | EFFECT and SKILL_F separate 18 single from 10 group physical entries; the names describe placement and a logical animation choice. BSV401/402, request/handle trace and readiness at 1560 distinguish the bank stages. The light bit changes independently of override (b1a4); Rush permission changes independently of auto battle. MODEL entry 0x3e cancels the special transparency request. RGBA high byte and the fade timeline isolate start alpha. The upstream duration and RNG calls choose an idle frame, not the animation ID. |
| f42–53, f225–228, f437 | Save-header copy and two slot-time displays establish 30 Hz; F032 distinguishes CHECK_COMMENT_LEVEL from CHECK_REACH_LEVEL. Retail SLIGHT strings at 0x69e6c8 plus the +0x22 loads and calls at 0x363cd0/0x36b830 distinguish all units from one resource. gbath ends at 999 after PAC cleanup. |
| f634–664 | hordx13 script/config/pack/request at 928/929/932/937, 7+6 TMX tasks at 951. Compared code with probe-tp1 delays, VILLAGE commands and STRATUM_DAT block graphics (SPR0 +0x91c8, frames 15–20). New-block states describe presentation, not the unlock. Fade wait can be bypassed; resets can fall through. |
| f684–751 | F051 command 415 arguments 2/3/4 select SMAP frames 11/12/5 (enemy, chest, transfer point). Follower traces gbath, gblocks and habyss separate the check from movement. hreaper passes through 19 between sampled 18 and 20; gE2 shows direct/radius retries. Case and range checks share values 2 and 12; no change to empty cases. |
| f823–874 | New-cycle restoration and script checks, F007 at 0xf590 plus E129 invitation messages, CAMP_SYS option labels and the actual wheel direction, party eligibility predicate and script toggles. 1A4 roster and executed scene initialization do not prove successful playback. |

Eleven spelling refinements: local X (b47/50/52), `objects[]` slot rather than archive index (b389/390/394), clear special transparency (b566), random idle frame (e1:1113), match the FILE peers (f690), check route end rather than guarantee arrival (f739), invitation trigger rather than completion (f833). The other 123 rows retain the proposed spelling.

## Scope and reconciliation

* Added 114 definitions in the owning headers. The application manifest adds 114 constant, 50 value-family and 57 rule records to the 517 input rows. Dry run with the definition census and allowlisted write of `config/enum_rules.txt` agreed: **738 = 349 applied + 383 held + 6 check-only expressions**, no preflight errors or warnings. The 349 include the 128 automatic conversion rows. The new rules are the `a7rg-` records.
* Checked file, enclosing function, receiver or switch expression, value and byte location against the 596 source before applying. The exact guard replay proposed 250 edits. Compared all 32 resulting source files byte-for-byte to the reviewed replacements and five required includes. A first header spelling as macros would have expanded the old party hide selector to 11 extra writes. Used `BppMainFlag` enumerators instead: the assertions, inverse tests and unsigned clears are unchanged. Other unlisted sites, including `bp_root.c:196,866,868` and `btlUnit.c:3193`, stay as they were.
* Six hand replacements: b50 narrows `~BTLCAMERA_B64_FLAG_MIRROR_LOCAL_X` to `u16` before the long AND. b177/178/340/507/508 complement a `u32` operand. No changes to operation order or comparison direction. No approved site skipped for MATCH.
* Replayed `manifest_sites.py` from a work branch (`f24c8ca0`, selector support overlaid on the 596 tool, not shipped in this branch) on the full before and after censuses. The spelling check includes the casts and the source projection checks all unapproved records, not just counts.

## Gates

* `configure.py --force-split`, full verify against `merged596.json`: same 14,049 records, zero status or normalized-diff changes. First party: 8,238 MATCH, seven NONMATCHING. No compile errors.
* SHA-1: loadable image `9203646d9aa48ff24eb4ba4b328b02df468a9483`, SLUS `3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb`, both OK. Complete linked report identical (9,396 C functions, same three demotions); progress and README unchanged.
* `enum_sites.py --check --rows`: 128/128, zero rule errors or warnings. Full selector inventory still has exactly the original seven would-rewrite entries. `verify-sites` on both manifests: 256 conversions, zero problems. The 68 without a named AST record are 62 macro uses and the six hand masks. `magic_key` 720 to 697; `magic_site` 10,839 to 10,583. No numeric acceptances.
* Prototypes, parameter names, lint, literals, data, relocations, plausibility (including argument casts), names, duplicates, truth, provisional, return and def-use gates passed. Readability passed before and after the update and generated docs; only magic counts changed in the ratchet. EOL check clean.
* The first pytest run caught stale line references in the battle and executable data tables. Regenerated the two pages and checked all 1,288 rows; full rerun: 1,642 passed, four skipped, 12 subtests passed.

## Orpheus references

No old symbolic names were removed. `git grep -IwnF` with all 114 new identifiers on Orpheus `origin/main` (`e39299a78ca907aada58d3cfa3f5a1959f7be8e3`), excluding `parked/p4/**`, found no references. No port changes needed.

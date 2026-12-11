# Recovery inventory 69: r2-calgd: the reviewed readability-round-2 list of the calendar / social link / Shuffle Time / data units

(from `p3fes-complete` `aed118bad3` =, merged with `p3fes-complete` `fecb869d6e` = (enums-7) and again with `a1aa9dac65` = (r2-fcl 573, r2-field 574) before the final gates; it lands as 575). Input:
<worktree> (r2rev-calgd's final answer on the batch's proposals: 280 HIGH function names H1-H7, 103 PROVISIONAL names P1-P5, 36 field rows F1-F5, 20 data rows D1-D2, 28 type rows T1,
31 comments C1) with `r2rev-calgd.tsv`. One commit per group (the groups of the list, in the list's order: H6 and H3 first, P per unit after its H, C1 last). Nothing is merged to `p3fes-complete` or
published. every build, verify and gate ran on epyc (`~/p3decomp/r2c`, podman image `localhost/p3decomp-ci`), `tools/rename.py` / `rename_data.py`-style edits ran here with
`--no-unit-check` and every group was verified on epyc before its commit.

| kind | rows in the list | applied |
| --- | ---: | ---: |
| HIGH function names (H1 54 + H7 1, H2 12, H3 59, H4 107, H5 11, H6 36) | 280 | **280** (8 with another spelling than the list: see "Differences") |
| PROVISIONAL function names (P1 48, P2 5, P3 21, P4 12, P5 17) | 103 | **102** (1 withdrawn: the ratchet) |
| field rows (F1 14, F2 7, F3 6, F4 8, F5 1) | 36 | **36** (F4 with the extra `pad_` names, the accessory split corrected) |
| data rows (D1 13 incl. the deleted `DAT_0095841e`, D2 7) | 20 | **20** |
| type rows (T1) | 28 | **18 applied or part-applied**, 10 not applied (see the T1 table) |
| header comments (C1) | 31 | **31** (3 replace an older one-line description) |

## Commits (`p3fes-complete` `aed118bad3` .. tip, in order)

| commit | what |
| --- | --- |
| `d5f1307cbb` | H6: the `datCalcFormula*` family (30 existing `Flag1311` / `Flag1319` names -> `Easy` / `Hard`, the five slot rows `datCalcFormulaTerm21` / `NoOpEasy` / `Term21Easy` / `NoOpHard` / `Term21Hard`, `datCalcNoOp` -> `datCalcFormulaNoOp`); header comments of the family, `datScriptRunFormula`'s comment and the 30 registry reasons now say Easy / Hard difficulty table (`FLG_DIFFICULTY_EASY` 0x1311 / `_HARD` 0x1319; the old reasons are kept with the new wording) |
| `9f10097c03` | H3: 59 social link event names (`Comu_*`, `comuTimerStep*`, `comuSasoi*`, `scrComu*`, `evtChildNodeCompFlagHolds`) |
| `1a56249850` | H1 + H7: 54 data-unit names (`datGetSocialLinkProgress` .. `datSetNewGameCycle`) and `datGetActiveSocialLinkPtr` -> `datGetSocialLinkBlock` |
| `32b9646a2a` | H2: 12 calendar names (`clnd*`) |
| `8f0d509b56` | H5: 11 battle data names (`datCalc*`, `datScript*`, `datUnitUpdatePcFatigue`) |
| `96f91a8a04` | H4: 107 Shuffle Time / social names (`brReward*`, `pb*`, `sflPsel*`, `gcRes*`, `sflGround*`, `sflPanel*`, `bi*`, `sflCamera*`, `sflCard*`, ...) |
| `21d50a1510` `ab74daa01f` `5c7a6459be` `034839465d` `217d58849e` | P1 48 / P2 5 / P3 21 / P4 12 / P5 17 provisional names (`tools/rename.py` plan entries with `"source": "provisional"`, `"batch": "r2calgd"`: registry line, ledger row `provisional medium r2calgd`, `// Provisional name:` tag above the marker) |
| `660d682356` `a1e8688848` `048f9bf456` `86776d4f94` `9a82307dfd` | F1 `comuTable.h` 14 / F2 `comuSasoiData.h` 7 / F3 `DatSocialLinkBlock` + `DatGlobal` + `ComuFieldSeqReq` + `CalendarFieldSequenceData` 6 / F4 item records 8 / F5 `SflCardWork.speed` 1 |
| `d0ccaa1724` `0d97d5099d` | D1 13 comu data tables (+ the raw view deleted, 8 -> 1 array) / D2 7 battle data tables |
| `2b0c2741ba` | T1 types |
| `dc0fa16956` | C1 31 header comments |
| `76f05794ed` | name_reviewed ledger: `right high r2rev-calgd` for the 272 HIGH function names and 19 data names |
| `d633ff6072` | docs/*.md respelled (46 spellings; not batch notes) |
| `03c96ad920` `00e42e23ba` `18723c4229` | ratchet fixes: F4b (`pad_` gaps), T1 row 4 reverted, P3 row `scrComuSetLinkReversed` withdrawn |
| `4c24cba71f` .. merge `01295d937b` .. `83442864fd` | readability baseline; merge of (8 conflicts, see below); baseline regenerated on the merge |
| merge `532c9ad3f8` + `4f4d3fb5e2` | merge of (18 conflicted files, see "Method") + readability baseline regenerated |
| tip | this file |

## Method

- **Names** (H*, P*): `tools/rename.py` plans built from the TSV by <worktree> (`reason` = `inferred: ` + the list's text; the provisional parts `why` / `unsure` / `missing` as the list gives
  them, `batch` `r2calgd`), one run (and commit) per defining file, then the per-file commits squashed into the group's one commit after a status check of every touched `.c` on epyc (`differences: []` for every group).
  `old` entries for the 89 rows whose current name is not a `FUN_` / `func_` placeholder (the 30 formula names, `datCalcNoOp`, `datGetActiveSocialLinkPtr`, and 57 unit-prefixed names like `scrComu0035f680`, `sflCard00255170`, `dat0017d6d0`).
  A callee placeholder inside a reason / why / unsure / missing text is replaced by its final name from the r2 lists (fcl's names for FUN_00403130 / FUN_00403220 / FUN_00403740 / FUN_003f7a80 / FUN_004016d0, as
  the brief asks) or by `0x<addr>` for an address nobody names (`func_001fa4f0`, `func_002f23d0`, `FUN_002fd220`, `FUN_001720c0`).
- **Fields** (F*): exact-text edits of the headers and every use (compile-driven: a missed use is a compile error; full verify after each group, 14,049 rows, 0 differences).
- **Data** (D*): the `PTR_*` / `D_*` / `DAT_*` spellings were renamed repo-wide with `tools/rename.rewrite` (the `rename_data.py` plan regex does not match `PTR_` spellings), `config/symbols_recovered.txt` (`type:data`, sizes
  from the list's extents) and `config/name_sources.txt` (inferred, reasons rewritten from the list's evidence because the list's reason column is cut at 300 characters) updated by hand; the static `sScrComuDueDayEventSlot`
  gets no registry line (statics have none).
- **Types** (T1), **comments** (C1): see below. C1 placed above the provisional tag / marker (below pragma notes), `/* */` wrapped at 118 columns, the file's own line ending.
- **Merge of** (r2-fcl, r2-field landed first): 18 conflicted files. Source hunks (11 files, 22 hunks, all of the same kind: the other batches' renames / constants on the lines this batch's renames
  touch): theirs taken, then every placeholder / old spelling of this batch's addresses respelled repo-wide (24 spellings; r2-fcl's `fclShopDrawRequestTitle` / `...Description` for 00403130 / 00403220 are in
  and the quotes of the provisional texts match). Registry / ledger / baseline lists (`name_sources.txt`, `name_reviewed.txt`, `symbols_recovered.txt`, `proto_conflicts_baseline.txt`,
  `retail_view_allowlist.txt`) merged as line sets against the base (a line either side removed is removed, lines either side added are kept; `scripts: <worktree>), 7 other-batch reason
  lines respelled; `config/readability_baseline.json` / `docs/readability.md` taken from and regenerated. Gates and status are against `merged574.json`.
- **Merge of**: 8 content conflicts (enum constants and named flags of enums-7 on the same lines as this batch's renames): the enum constants / `ADMINI_SEQ_FIELD2` / `FLG_COMU_UNK_0989` of kept with this
  batch's function names; the leftover placeholder spellings of the renamed addresses that the other side's hunks brought in (15 spellings) respelled; `config/readability_baseline.json` / `docs/readability.md` taken from
  and regenerated.

## Differences from the list (all deliberate, each says why)

| row | list | applied | why |
| --- | --- | --- | --- |
| H3 `003bdd60` | `Comu_CreateSiteibiEventTask` | `Comu_StartSiteibiEventProcedure` | `name_truth` role check: "named Create...Task but it (and its callees) creates no task" (the script task is created two calls deep in `scrCreateTaskFromHeader`); the baseline may only shrink. The tree's own word for a function that starts a script procedure as a task is `...StartScriptProcedure` |
| H4 `0020c590` `0020c5f0` `0020c7b0` `0020cd50` `0020cda0` `0020d6c0` `0020d770` | `sflResSetPersonaSpriteId` `sflResSetSuitSpriteId` `sflDataInitQuadVertices` `sflResSetSpriteMesh` `sflResInitTileMesh` `sflResSetPersonaSpriteLocked` `sflResSetSuitSpriteScale` | `pscModelSetPersonaSpriteId` `pscModelSetSuitSpriteId` `pscModelInitQuadVertices` `pscModelSetSpriteMesh` `pscModelInitTileMesh` `pscModelSetPersonaSpriteLocked` `pscModelSetSuitSpriteScale` | `name_truth` unit / outlier: the code sits in the `gc_model.c` retail unit, `sflRes*` / `sflData*` claim `sfl_res.c` / `sfl_data.c`; the unit's own family is `pscModel*` (its sibling `0020d710` is already `pscModel0020d710`). These 8 names get no `right` ledger row |
| H4 `0020cd50` | reason `= 8)` (the list's column is cut) | reason rewritten from the proposer's text and the body | the registry line must be evidence |
| P3 `00360640` | `scrComuSetLinkReversed` | **not applied** (`scrComu00360640` stays, registry line `upstream-map` restored, tag / ledger row removed) | readability ratchet: area Script `fn_provisional` 3 > 0 baseline + 2 converted placeholders (`scrComu00360300` / `scrComu00360640` are module-plus-address names, not placeholders, so renaming them to provisional names converts nothing); one of the two had to go; `scrComu00360300` -> `scrComuIsLinkReversedOrPending` stays |
| F4 | `unk_16[2]` / `unk_0e[2]` before the `u32 price`, accessory `unk_0e[2] + price + unk_14[2]` | `pad_16` / `pad_0e` for the two-byte gaps (0 in every row of ITEMTBL.BIN re-read: 255 weapons, 128 armor, 97 footwear, 150 accessories); the accessory has no `unk_14[2]` (`price` fills 0x0e..0x13, `upgradeRating` is at 0x14) | `field_unk_untouched` of area Main would rise by 3 (the splits); `pad_` fields weigh 0 in the census. `unk_1c[4]` (weapon) and `unk_14[2]` (armor, footwear) stay `unk_` (unnamed rank columns) |
| F3 | (rows only) | `datSetLastRomanceLink`'s parameter `personaId` -> `socialLink` (the writer passes a link id 6..11; the list says so in the field note) | the old parameter name contradicted the new field |
| D1 `DAT_0095841e` | read `sScrComuEventCandidate.prompts[0].placeId` | `(u8)DAT_00958400.prompts[0].placeId` (the cast keeps the retail byte load) | MATCH-gated: identical |
| D2 gDatFormulaTable* | owner header "first" | declared once in `datScript.h` (both units include it); datCalc.c's three declarations were unused and are deleted | one owner header (naming.md) |
| C1 `func_003c2570` | "... through FUN_001720c0" | "... through the status getter at 0x001720c0" | a comment names no placeholder (that function is LOW, not applied) |

## T1 (types, MATCH-gated)

| row | result |
| --- | --- |
| 0 `ComuSpotPos` -> `ComuSasoiPrompt`, 1 `SceneComuSpot` -> `ComuSasoiCandidate` (`Comu_FillSpotLink(…, ComuSasoiCandidate*, …)`: `candidate->prompts[2] = *pos`) | applied, MATCH |
| 2 `SceneSoundRequest`, 3 the anonymous packet of `Comu_StartFieldEventSeq` -> `ComuTimerSeqReq` | applied, MATCH |
| 4 `SceneBootState` -> `ComuTimerWork` | **reverted**: status-identical, but the key `ComuTimerWork.state` reaches the three-site threshold of the `magic_site` census (the case labels of `comuTimerStepRunSecondEvent` / `...Field2`): total `magic_site` +2, the ratchet fails. `SceneBootState` stays (its comment names `ComuTimerWork`) |
| 5 `GcResRequest.cdvd` `HCdvd*` | applied (4 casts gone), MATCH |
| 6 `gDatPersonaPartyLearnTable` `DatPersonaPartyLearnTable*` (conditional) | applied: `BrDataPartyLearnTable` is a typedef of it (`br_data.h` includes `datPersona.h`), the two casts of `datPersona.c` / `br_root.c` gone; every caller already assigned a table pointer; MATCH |
| 7 `datCalcAdvanceBuffTurns(DatUnit*)` (conditional) | **not applied**: `00302d40` MATCH -> MISMATCH (the `(DatUnit*)` casts of the `u32` parameter shape the loop's registers) |
| 8 `datCalcGetTotalStat` param 0 | applied to the prototype that said `void*` (`btlOrder.c`), MATCH |
| 9 `pbAddFriendExpFromEnemy(…, DatUnit*)` (conditional), 10 `datRegisterInCompendium(DatPersonaWork*)` (also the return), 11 / 12 `Comu_BuildEventCandidate` / `Comu_BuildLinkEventCandidate` (`ComuSasoiCandidate*`) | applied, MATCH |
| 13 `datGetShopStockPrevious(…, FclShopDateStamp*)`, 14 `datPsModelGetAmbientColor` / `DirectionalColor` (`RwRGBAReal*`) | **not applied**: the callers' prototypes live in the fcl-owned `fclShopMisc.c:1969` / `fclMisc.c:147-148` and `FclShopDateStamp` is private to `fclShopMisc.c` (r2-fcl owns them: retype after the merge) |
| 15 `clndDrawTimeChgLabelUpper` / `Lower` (`MaestroBlobNode*`) | applied, MATCH |
| 16 the `pscModel*` panel row | **not applied**: the list's signatures (a third `SflResultPanel*` parameter) do not match the tree (`pscModelScreenPosHalfPixel(void*, const f32*, f32, void*)`, `pscModelPanelScale(const f32*, f32)`) |
| 17 `sflPselSetDigitFrames` / `LayoutActiveCount` / `LayoutTotalCount` (`SflPselSprite*`, conditional), 18 `sflPselBuildPanel` / `PlacePanel` (`SflPselPanel*`) | applied (the callers pass the typed arrays / `&work->panels[i]`), MATCH |
| 19 `sflGroundInitBanner` / `SetBannerColor` / `DrawBanner` (`SflGroundBanner*`, conditional) | applied (callers all in `sfl_ground.c`; the header says `struct SflGroundBanner*`), MATCH |
| 20 `bi*` (conditional) | only the file-local `biSetDigitFrames` / `biSetDigitFrame` (`BiGlyph*`) applied; `biSlotSet*` stay `void*`: `bp_root.c` (btlb's file) calls them with `void*` and its own local prototypes |
| 21 `gcResInit`, 22 `pscModelBuildTileVertices`, 23 `pscPanelSetColor`, 26 `sflCursorInit` / `sflGroundInit` / `sflPanelInit` (conditional) | **not applied**: the callers (`br_root.c`, `bas_main.c`, `fclCombineEffect.c`, `sfl_data.c`, ...) pass `void*` fields: the conditional rule leaves them |
| 24 `sflCardCollectLeaves(SflCardNode*, SflCardNode**, s32*)` | applied: one prototype (`bp_tex.h`), the local extern of `sfl_card.c` and the dead one of `bp_tex.c` (btlb's file, one line) deleted; MATCH |
| 25 `sflCardSetNodePos(…, RwV3d*)` | applied **without `const`**: the parameter is written (`gcPoseGetPosition(&node->posSum, outPos)`), the list's `const` is wrong |
| 27 keep `datGetItemEquipMask`'s `void* resource` | kept (a tagged union by `category`); no edit |

## Skips and cross-batch notes

- No row was skipped for overclaiming; the skips and changes are the ones above. `datGetItemPrice` / `datGetFixedRank` / `datHasItemForGift` / `datArmPersonaEvent` / `datGetEventPointsCounter` (the older w2-data proposals the list says not to
  apply) were not applied (no hits).
- Cross-batch files touched: the repo-wide renames reach callers in `fclShop.c`, `fclShopMisc.c`, `fclCombineEffect.c`, `fclMisc.c`, `mt_evt*.c`, `Battle/*.c`, `bp_root.c`, `br_root.c`, `sfl_root.c`, ... (identifier spelling only);
  hand edits outside this batch's units: `bp_tex.h` line 87 / `bp_tex.c` line 23 (T1 row 24), `btlOrder.c` line 8 (row 8), `br_root.c` one cast (row 6). `FUN_00403130` / `FUN_00403220` (r2-fcl's, the camp-quest forwarders
  `datDrawRequestHelpText` / `...NoAlloc` quote them) are spelled in this batch's provisional texts with r2-fcl's final names (`fclShopDrawRequestTitle` / `fclShopDrawRequestDescription`), so they must land together
  with fcl's rename of those two addresses (a name that does not exist would otherwise sit in two registry lines and two tags).
- `btlActionUpdateStateEscape`'s `noFlee` / `retreat` locals (look inverted: non-zero `datCalcRollEscape` = escape succeeded) are r2-btl*'s; `DatScriptTerm` 29..32 are the enums batch's.
- `scrComuGetPersonaSkills` etc. keep their `comu` prefix; nothing was moved between units.
- The r3 reviewer's rename of the sibling `0020d710` (`pscModelSetPersonaSpriteRange`) and of the C1 quote `FUN_001720c0` (left as an address here) are theirs.

## Orpheus references (`git grep` in Orpheus `origin/main` `dad603721`, excluding parked/p4 and the decomp submodule; read only, nothing changed there)

Searched: the placeholder spellings (`FUN_` / `func_`, any hex case) of the 382 renamed addresses, the old names of the 89 renamed existing names, the 19 old data spellings, and the old field spellings
(`eventPersonaId`, `eventDays`, `scriptDuration`, `unk_4528`, `messageId`, `SceneComuSpot` ...). Hits (the old spelling, now the name in brackets):

| where | what |
| --- | --- |
| `config/port_symbols_statics.txt` | `sDat007ce5d4` (now `sScrComuDueDayEventSlot`) |
| `tools/p3/data/twinmap.tsv` | `datGetActiveSocialLinkPtr` (now `datGetSocialLinkBlock`), `datCalcNoOp` (`datCalcFormulaNoOp`), `dat0017d6d0` (`datGetShopStockPrevious`), `datCalc00308ba0` (`datCalcGetUnitSkillSlotCount`), `datScript00311250` (`datScriptIsWeaponSkill`), `scrComu0035fc70` / `scrComu0035fd00`, `sflCamera0024d3b0` / `0024d430`, `sflPsel00260bd0`, `sflCard00258a50` / `00258af0` / `002595c0`, `sflPanel0023d870`, `sflCursor0025b3b0` (the new names are in the lists above) |
| `tools/p3/data/override_map.tsv` | the four `datCalcFormula*Flag1319` names (now `...Hard`), `func_0016dd20` `func_00177270` `func_00301880` `func_0030af00` `func_0030cec0` `func_003bec50` `func_003bee80` `func_003c2630` |
| `tools/p3/oracle/fields.json` | `eventPersonaId` / `eventDays` (now `lastRomanceLink` / `lastRomanceDay`), `unk_4528` (`farewellVariants`), `messageId` (generic: check the ComuSasoiPrompt entries, now `placeId`) |
| `config/port0_views.tsv` | `FUN_00173a00` `FUN_0017ca10` `FUN_0017d700` `func_001712d0` `func_001714f0` `FUN_001729d0` `FUN_003bebd0` `func_0016e190` |
| `config/mirror_fixes_late.txt`, `config/bounds_ledger.tsv`, `config/uninit_expected.txt`, `config/printf_formats.tsv`, `config/port_symbols_manual.txt` | `func_00188640` `func_00301ca0` `func_00218250` `func_00217610` `func_001f6630` `func_00186a40` / `func_00186bd0` `D_007cc424` `D_007cc078` `FUN_0017a430` |
| `tools/p3/routes/*` (`story-ending.route`, `probe-transfer.route`, `lib/w3_pick_L.route`, `README.md`), `tools/p3/saveimport.py`, `tools/p3/slscan.py`, `tools/p3/audit_nofmt.py`, `tools/p3/check_abi.py`, `tools/mipsdiff/cases.py` / `sigs.txt`, `overrides/00490980.c` / `00493710.c` | `func_00188900` `func_00188b50` `func_00188be0` `FUN_0017a430` `func_001885a0` `FUN_001723a0` `FUN_00172200` `func_003bee80` `func_003bf200` `func_003c2630` `sflCursor0025b3b0` ... |
| `UPSTREAM.md`, `docs/p3/*.md`, `docs/decomp_followups.md`, `docs/porting.md`, `docs/platform/crt_callers.tsv` | `func_003bdd60` (now `Comu_StartSiteibiEventProcedure`), `func_0020d6c0` / `func_0020d770`, `D_007cc424`, `func_00217610` / `func_00218250` / `func_00218370` / `func_00218570`, `func_0020c400`, `func_0023c8c0`, `func_003c2630`, ... |

I did not check how Orpheus uses these names (labels, keys, hooks); `config/port_symbols_statics.txt` (a static keyed by name) and the twin / override maps are the ones a submodule bump has to refresh.

## Gates

Final gates on epyc (`~/p3decomp/r2c`, p3decomp-ci container; epyc logs are UTC, the batch's clock is EST = UTC-5), tree = a work branch merged with `p3fes-complete` `a1aa9dac65`, 19:13-19:38 EST
(`build/rc_batch.log`; the same gates passed on the merge at 16:45-17:24, `build/rc_gates.log`):

| gate | result |
| --- | --- |
| `verify.py` full | 14,049 rows, MATCH 8,238 / NONMATCHING 7 of 8,245 first-party; **0 status differences vs `merged574.json`** (and vs `base571.json`, the batch's own base): the three code-touching groups are status-identical, no byte changed |
| every group, before its commit | `verify.py` of every touched `.c` (and, from F1 on, a full verify): `differences: []` (the one MISMATCH in the batch, `datCalcAdvanceBuffTurns` of T1 row 7, was reverted) |
| `reloc_audit --gate` | rc 0, 0 functions with a wrong call target |
| `name_audit --gate` | rc 0: every name has a line; `provisional gate: 391 provisional name(s) (this batch's 102 + the other batches'), registry line, ledger row and tag agree`; name truth: no finding beyond the baseline (15 on the debt list; the baseline did not grow) |
| `provisional.py check`, `name_dupes --gate`, `name_truth --gate`, `return_audit --gate`, `defuse_check --gate` | rc 0 each (defuse: 0 conflicts, 33 allowed, 0 stale) |
| `ninja protos lint literals data reloc defuse`, `proto_conflicts --gate --lint` | rc 0 (decomp_lint 572 files, 0 findings) |
| `eol_check a1aa9dac65` | 146 changed files, 0 with a wrong line ending |
| `plausibility_audit --gate` (all flags incl. `--argcast`) | rc 0 |
| `ninja readability` | rc 0 ("no count above the baseline"): on the merge `fn_placeholder` 1,371 -> 1,077 and `fn_provisional` 289 -> 391 (this batch's 102 replace placeholders per area: the ratchet is the proof; one row was withdrawn for it), `data_placeholder` 287 -> 258, `fn_nocomment` 496 -> 474; on the batch's own base 571 it was `fn_placeholder` 1,919 -> 1,625, `fn_provisional` 0 -> 102; the unit-level warnings are the ones the unchanged tree has |
| `pytest tests` | 1,339 passed, 4 skipped, 12 subtests (434 s) |
| `configure.py --force-split` + `ninja` | rc 0: `SLUS_216.21 sha1 3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb OK`, loadable image sha1 `9203646d...a483 OK` |
| `link_report` | 258 candidates, 0 not linked; 9,396 from C / 3,797 from retail's bytes (unchanged, before and after) |
| `progress.py --check-dir progress --readme README.md` | consistent: game code 99.79% (8,238 of 8,245), whole executable 74.80% |
| `gen_game_ids.py --check` | rc 1 on the epyc container only: it needs the game ISO (`D:\Shin Megami ... .iso`), which the host does not have (same note as provisional-1 / enums batches); no `include/GameIds` file was touched by this batch |

## Leftovers

Nothing was deleted on this PC. <worktree> lists the scratch (plans, scripts, logs) and the epyc checkout `~/p3decomp/r2c` (a copy of r2-fcl's `r2f` checkout, 1.6 GB).

# Recovery inventory 58: w5-camp: the reviewed readability-wave-5 names, fields, data and header comments for the Camp menu unit

(from `p3fes-complete` `5a93b47022` =; status reference the baseline report). Input: <worktree> (w5rev-camp's final answer on the
batch's proposals: 112 function names G01-G06, 13 field rows, 3 data rows G07, 96 comments G09 = 232 rows) with `w5rev-camp.tsv` (reasons, pattern notes, 10 note rows). One commit per
group. Nothing is merged to `p3fes-complete` or published. every build, verify and gate ran on epyc (`~/p3decomp/w5c`, podman image
`localhost/p3decomp-ci`).

| kind | rows in the list | applied |
| --- | ---: | ---: |
| function names (G01-G06) | 112 | **112** (2 with another spelling than the list, see "Differences from the review") |
| field rows (13: 3 `CampPersonaDispCtlWork`, 1 `CampMenuWork`, 3 `CampEquipmentPanelWork`, 6 `CampSystemMenuWork`) | 13 | **13** |
| data names (G07) | 3 | **3** |
| header comments (G09) | 96 | **92** (4 functions already carry a description on their marker line) |
| `CAMP_ITEM_*` / `CAMP_SYSTEM_*` enum renames, medium function names, DOWNGRADEd rows | - | not applied, by instruction |

Class of the 112 new `config/name_sources.txt` lines: `inferred` (as the list says), each with the batch's description plus the review's evidence, placeholders spelled as the final names (this batch)
or `0xADDR` (rows nobody named). The 3 data names got lines too; the old lines of renamed existing names (17 functions, `gCampLinkLevelNames`) were replaced.

## Commits

| commit | what |
| --- | --- |
| `b5b8a3943a` | w5-camp G01: Camp task callbacks and script commands: 22 names (task triples h_campStatus/PersonaDispCtlFree/ComuFileSetup/ComuDraw/SystemMenuDraw/SkillDraw/FrStatusDisp/Trade*, script commands 308-310 / 321-322 / 324-325), the stale h_campUpdateSystemMenuTask alias removed, campCreateTargetLoadTask(pcId) |
| `2ad1d6f7b6` | w5-camp G02: persona card family (11 names: status page persona draws, stat panels, persona card, CampPersonaDispCtl draw / set) + CampPersonaDispCtlWork fields (mode -> tint, alpha -> depth, depth -> y), depth / animationFrame / pcId parameters |
| `9d73341055` | w5-camp G03: equip page: 9 names (category / item record draws and settle loops, banner, equipment type icon, sprite number, equipment list build) + depth / recordIndex parameters |
| `06352a7ad1` | w5-camp G04: Persona page records + S.Link page: 18 names (persona list / detail records, portrait and arcana card requests, link list / row / detail draws, h_campGetSocialLinkTitle) + depth / recordIndex / animationFrame / entranceFrame / socialLink / rank parameters |
| `42304e93df` | w5-camp G05: Item page: 28 names (record draws, tab open / close / switch, list draws, target list, banner, equipment list build; the six root-menu tab animations and eight tab functions named by direction) + CampEquipmentPanelWork fields (socialList -> keyItemList, items -> keyItemRecords, statusBuffer -> equipmentRecords) + itemList / record / recordIndex parameters |
| `ae1db940ff` | w5-camp G06: System / Skill / FR-status page draws and settle loops: 24 names (System root / Old Documents / Config / Fusion Spells / Quest / Calendar record draws and settle loops, Skill page functions, FR status record draws) + CampSystemMenuWork fields (selectedPanel -> configRow, panelFlags -> optionValues, personaListScroll / Cursor -> fusionSpellScroll / Cursor, recordsPage -> selectedQuest, unlockedItems -> unlockedDocuments) + recordIndex / questSlot / calendarMonth / skillPool parameters |
| `5135657fbf` | w5-camp G07: Camp data names: gCampItemBannerScrollX (the gp-relative Item page banner scroll, registered at 007cdf90), gCampComuRankMessageIds (005d6ff0), gCampLinkLevelNames -> gCampLinkTitles (the table repeats one title per link) |
| `f9930ba617` | w5-camp G08: CampMenuWork.command -> page (the current menu page: 16 reads in h_campRequestRootMenuTransition, its final write and the creation reset; compile-driven with the scoped field renamer, the other structs' command members untouched) |
| `54e3c0b73c` | w5-camp G09: header comments for 92 Camp functions (accepted / corrected rows of the review; 4 already carry a description on their marker line), placeholders and renamed names respelled |
| `e46dc2c7f5` | w5-camp docs: respell the placeholder and old spellings of the renamed addresses in docs/*.md (not batch notes) |
| `f10a20f9a4` | w5-camp: readability baseline lowered (fn_placeholder 2,753 -> 2,658, fn_ph_refs 11,200 -> 10,871, data_placeholder 353 -> 351, data_ph_refs 693 -> 682, fn_nocomment 993 -> 928, param_ph_proto 378 -> 376, prov_upstream_unreviewed 1,209 -> 1,204) |
| `38fc851c97` | w5-camp: name_reviewed ledger lines for the 112 reviewed function names and 3 data names (right, high, w5rev-camp); the honesty-1 line of the ordinal name h_campUpdateItemThirdAnimation, which the rename had carried to h_campUpdateItemsToEquipmentAnimation, goes |
| `452816bc78` | w5-camp: batch notes (docs/notes/recovery-inventory-58.md) |

## Method

- **Functions**: `tools/rename.py` with `--no-unit-check` (this PC does not build; the units are verified on epyc), one plan per group and defining file (<worktree> from the
  TSV; reasons = the apply row's description + the review's evidence with the review's process words removed). The rename is repo-wide (definition, every declaration, every call site,
  comments, `#define` bodies, the reasons of other `name_sources` lines): the hand declarations of the Camp unity (`h_camp.c` head and 4171-4180 / 4397, `_h_camp_status.c` 21 and 2907-2917,
  `_h_camp_system.c` 58-66, `_h_camp_comu.c` 23-24 / 62-71 / 816-817 / 5595-5599, the `include/Camp/*.h` prototypes), `fclMisc.c` lines 99-119 and the call sites, and `mt_evtMessage.c:35` all
  follow it. The 17 existing names are `old` entries (the ordinal names `h_campUpdateItem{Third,...}Animation` and `h_campDraw*` swaps are one pass over the tokens). After every group:
  `rename.py`'s own `name_audit --gate` / `name_dupes --gate` / `defuse_check --gate`, the static/inline check, and `tools/verify.py` of `h_camp.c`, `fclFacility.c` (the Fcl unity that
  includes `fclMisc.c`) and `mt_evtMessage.c`, compared with `merged563.json` by address (`ep.sh v`: status, normalized_diff, object_size, window and relocation offsets / types / targets):
  `differences: []` for every group (1,014 first-party rows, 3 pre-existing NONMATCHING).
- **Parameters / locals**: renamed inside the function extent (signature + brace-matched body, member accesses `->x` / `.x` excluded, the new name must not exist in the extent:
  <worktree>) and in the hand declarations / prototypes (line-ranged, `renl.py`). Only the names the list gives.
- **Fields**: the scoped libclang renamer of fields-2 (<worktree> / `f1_apply.py`: struct-owned members only, spelling locations, line endings untouched), scanned on
  epyc at the committed tip right before each apply (212 units, each parsed with and without `-DNON_MATCHING`, 0 failures), applied here. `CampPersonaDispCtlWork` in one pass (`depth` -> `y` and
  `alpha` -> `depth` are simultaneous: the member names are replaced at the scanned offsets, so the `depth` clash of the review's note does not arise). The struct comments were edited by hand
  (`CampEquipmentPanelWork` no longer claims Social Link records; `CampSystemMenuWork`, `CampMenuWork.page`).
- **Data**: `rename.py` with `old` entries (`iGpffffb2a0`, `D_005D6FF0`, `gCampLinkLevelNames`); the two new registrations (`gCampItemBannerScrollX = 0x007cdf90`, `gCampComuRankMessageIds =
  0x005d6ff0`) were added to `config/symbols_recovered.txt` by hand (the gp-relative name resolved by its spelling before; `_gp` = 0x007d2cf0, `-0x4d60` -> 0x007cdf90, next to the System page's static
  twin `sCampSystemScroll` at 007cdf8c).
- **Comments** (<worktree>, adapted from the w4 batches'): above the `// FUN_` marker (below pragma lines), `/* */` wrapped at 118 columns, the file's own line ending; placeholders,
  renamed names and `work->command` (-> `work->page`) respelled with the final names; a function with a description on its marker line, between the marker and the brace, above it or inside is skipped
  (measured / lever notes do not count): 4 skips, 92 added. No comment quotes a font / message callee of w5-itf (checked: the texts quote none), so the by-address rule did not come up.
- **Docs**: `docs/matching-levers.md` and `docs/tu_census.md` respelled for the renamed addresses (29 lines; `docs/CONTRIBUTING.md` and `tools/proto_conflicts.py` only use an address as an example of a
  placeholder and keep it).
- Environment: `P3_P4_ROOT` pointed at a non-existing path on this PC (epyc has no Persona 4 checkout either, so `name_truth`'s p4 checks are skipped there too; the local P4 tree produced four
  `p4-body` findings that the gate host never sees).
- Lesson worth keeping: `tools/rename.py` restores every file it touched when a check fails, which also discards uncommitted edits in those files (a failed G06 run reverted my field edits in
  `_h_camp_system.c`; they were redone from a fresh scan after the functions were committed). Commit before a rename run, or run the field scan after it.

## What was applied

### G01: task callbacks and script commands (22 functions)

| address | was | now | defined in | parameters / locals renamed |
| --- | --- | --- | --- | --- |
| 00125d70 | `FUN_00125d70` | `h_campStatusUpdatePcStatusPartsTask` | _h_camp_status.c |  |
| 00133c40 | `FUN_00133c40` | `h_campPersonaUpdateDispCtlFreeTask` | _h_camp_persona.c |  |
| 00133d00 | `FUN_00133d00` | `h_campPersonaDestroyDispCtlFreeTask` | _h_camp_persona.c |  |
| 00134a10 | `FUN_00134a10` | `h_campComuUpdateFileSetupTask` | _h_camp_comu.c |  |
| 00134d80 | `FUN_00134d80` | `h_campComuDestroyFileSetupTask` | _h_camp_comu.c |  |
| 001365b0 | `FUN_001365b0` | `h_campComuDestroyDrawTask` | _h_camp_comu.c |  |
| 0014f7d0 | `h_campUpdateSystemMenuTask_148` | `h_campSystemUpdateMenuDrawTask` | _h_camp_system.c |  |
| 00160800 | `h_campSystemUpdateNewCampSkillDrawTask` | `h_campSkillUpdateSkillDrawTask` | _h_camp_system.c |  |
| 001617d0 | `h_campSystemCreateNewCampSkillDrawTask` | `h_campSkillCreateSkillDrawTask` | _h_camp_system.c |  |
| 001675e0 | `FUN_001675e0` | `h_campFrStatusUpdateFrStatusDispTask` | _h_camp_fr_status.c |  |
| 001678e0 | `FUN_001678e0` | `h_campFrStatusDestroyFrStatusDispTask` | _h_camp_fr_status.c |  |
| 00168810 | `FUN_00168810` | `h_campTradeUpdateEquipmentSwapDrawTask` | _h_camp_fr_status.c |  |
| 00169040 | `FUN_00169040` | `h_campTradeDestroyEquipmentSwapDrawTask` | _h_camp_fr_status.c |  |
| 00169470 | `FUN_00169470` | `h_campTradeUpdateItemDiscardDrawTask` | _h_camp_fr_status.c |  |
| 00169ae0 | `FUN_00169AE0` | `h_campTradeDestroyItemDiscardDrawTask` | _h_camp_fr_status.c |  |
| 00168040 | `FUN_00168040` | `h_campFrStatusScrCmd_OPEN_MEMBER_STATUS` | _h_camp_fr_status.c |  |
| 00168100 | `FUN_00168100` | `h_campFrStatusScrCmd_OPEN_PARTY_STATUS` | _h_camp_fr_status.c |  |
| 001681d0 | `FUN_001681d0` | `h_campFrStatusScrCmd_WAIT_STATUS_CLOSED` | _h_camp_fr_status.c |  |
| 00169330 | `FUN_00169330` | `h_campTradeScrCmd_START_EQUIPMENT_SWAP` | _h_camp_fr_status.c | language=pcId (and campCreateTargetLoadTask(pcId)) |
| 00169420 | `FUN_00169420` | `h_campTradeScrCmd_WAIT_EQUIPMENT_SWAP` | _h_camp_fr_status.c |  |
| 0016a030 | `FUN_0016A030` | `h_campScrCmd_TRANSFER_MEMBER_COLLECTED_ITEMS` | _h_camp_fr_status.c |  |
| 0016a6a0 | `FUN_0016A6A0` | `h_campScrCmd_WAIT_ITEM_TRANSFER` | _h_camp_fr_status.c |  |

### G02: persona card family + CampPersonaDispCtlWork fields (11 functions)

| address | was | now | defined in | parameters / locals renamed |
| --- | --- | --- | --- | --- |
| 00124e00 | `FUN_00124e00` | `h_campStatusDrawPersona` | _h_camp_status.c | alpha=depth |
| 00124e60 | `FUN_00124e60` | `h_campStatusDrawPersonaLevel` | _h_camp_status.c | alpha=depth |
| 00124fd0 | `FUN_00124fd0` | `h_campStatusDrawPersonaNameAndRing` | _h_camp_status.c | alpha=depth |
| 00125740 | `FUN_00125740` | `h_campStatusDrawPersonaTransition` | _h_camp_status.c | alpha=depth, frame=animationFrame |
| 00125b40 | `FUN_00125b40` | `h_campStatusDrawPersonaSteady` | _h_camp_status.c | alpha=depth |
| 0012b860 | `FUN_0012b860` | `h_campStatusDrawPersonaStatPanel` | _h_camp_status.c | scale=depth |
| 0012bce0 | `FUN_0012bce0` | `h_campStatusDrawPersonaStatPanelNoValues` | _h_camp_status.c | scale=depth |
| 00133180 | `FUN_00133180` | `h_campStatusDrawPersonaCard` | _h_camp_status.c | alpha=depth, currentStats=persona |
| 001332f0 | `FUN_001332f0` | `h_campStatusDrawPersonaCardNoValues` | _h_camp_status.c | alpha=depth |
| 00133a80 | `FUN_00133a80` | `h_campPersonaDispCtlDraw` | _h_camp_persona.c |  |
| 00133b80 | `FUN_00133b80` | `h_campPersonaDispCtlSetPersona` | _h_camp_persona.c | mode=tint |

### G03: equip page (9 functions)

| address | was | now | defined in | parameters / locals renamed |
| --- | --- | --- | --- | --- |
| 0012dc20 | `FUN_0012dc20` | `h_campEquipUpdateCategoryRecords` | _h_camp_status.c |  |
| 0012dcf0 | `FUN_0012dcf0` | `h_campEquipUpdateItemRecords` | _h_camp_status.c |  |
| 0012ddc0 | `FUN_0012ddc0` | `h_campEquipDrawBanner` | _h_camp_status.c |  |
| 0012df50 | `FUN_0012df50` | `h_campGetEquipmentTypeIconIndex` | _h_camp_status.c |  |
| 0012e170 | `FUN_0012e170` | `h_campDrawSpriteNumber` | _h_camp_status.c | scale=depth |
| 0012e3b0 | `func_0012e3b0` | `h_campEquipDrawCategoryRecord` | _h_camp_status.c | index=recordIndex |
| 0012f6d0 | `func_0012f6d0` | `h_campEquipDrawItemRecord` | _h_camp_status.c | index=recordIndex |
| 00131000 | `FUN_00131000` | `h_campCompareEquipmentIds` | _h_camp_status.c |  |
| 00131090 | `FUN_00131090` | `h_campBuildEquipCategoryList` | _h_camp_status.c |  |

### G04: Persona-page records + S.Link page (18 functions)

| address | was | now | defined in | parameters / locals renamed |
| --- | --- | --- | --- | --- |
| 00133e10 | `func_00133e10` | `h_campStatusDrawPersonaListRecord` | _h_camp_persona.c | mode=recordIndex |
| 001344b0 | `FUN_001344b0` | `h_campStatusUpdatePersonaListRecords` | _h_camp_persona.c |  |
| 001345b0 | `FUN_001345b0` | `h_campStatusDrawPersonaDetailRecord` | _h_camp_persona.c | mode=recordIndex |
| 00134900 | `FUN_00134900` | `h_campStatusUpdatePersonaDetailRecords` | _h_camp_persona.c |  |
| 00135120 | `FUN_00135120` | `h_campComuRequestPortraitTexture` | _h_camp_comu.c |  |
| 00135460 | `FUN_00135460` | `h_campComuRequestArcanaCardTexture` | _h_camp_comu.c |  |
| 00136820 | `FUN_00136820` | `h_campComuDrawLinkList` | _h_camp_comu.c | alpha=depth |
| 001368a0 | `FUN_001368a0` | `h_campComuDrawScrollingBackdrop` | _h_camp_comu.c | alpha=depth |
| 00136a10 | `FUN_00136a10` | `h_campComuDrawLinkRow` | _h_camp_comu.c |  |
| 00137300 | `FUN_00137300` | `h_campComuDrawLinkRowPortrait` | _h_camp_comu.c |  |
| 00137580 | `FUN_00137580` | `h_campComuDrawLinkListEntrance` | _h_camp_comu.c | frame=animationFrame |
| 001380e0 | `FUN_001380e0` | `h_campComuDrawLinkListSteady` | _h_camp_comu.c |  |
| 00138e80 | `FUN_00138E80` | `h_campComuDrawLinkDetail` | _h_camp_comu.c | alpha=depth |
| 00138ee0 | `FUN_00138EE0` | `h_campComuDrawCardFrame` | _h_camp_comu.c |  |
| 001392d0 | `FUN_001392D0` | `h_campComuDrawArcanaCard` | _h_camp_comu.c |  |
| 00139660 | `FUN_00139660` | `h_campComuDrawDetailPersonaNames` | _h_camp_comu.c |  |
| 00139fc0 | `FUN_00139FC0` | `h_campComuDrawDetailEntrance` | _h_camp_comu.c | alpha=depth, frame=entranceFrame |
| 0013bcb0 | `func_0013bcb0` | `h_campGetSocialLinkTitle` | _h_camp_comu.c | row=socialLink, column=rank |

### G05: Item page + CampEquipmentPanelWork fields (28 functions)

| address | was | now | defined in | parameters / locals renamed |
| --- | --- | --- | --- | --- |
| 0013bce0 | `FUN_0013BCE0` | `h_campItemDrawBanner` | _h_camp_comu.c |  |
| 0013be50 | `FUN_0013BE50` | `h_campItemUseSelectedOnTarget` | _h_camp_comu.c | work=itemList |
| 0013cc90 | `FUN_0013cc90` | `h_campBuildEquipmentList` | _h_camp_comu.c |  |
| 0013e710 | `FUN_0013e710` | `h_campItemDrawEquipmentList` | _h_camp_comu.c |  |
| 001406d0 | `FUN_001406d0` | `h_campItemDrawItemList` | _h_camp_comu.c |  |
| 00140e30 | `FUN_00140e30` | `h_campItemDrawKeyItemList` | _h_camp_comu.c |  |
| 00141660 | `FUN_00141660` | `h_campItemOpenItemsTab` | _h_camp_comu.c |  |
| 00141fb0 | `FUN_00141fb0` | `h_campItemOpenTargetList` | _h_camp_comu.c |  |
| 00142930 | `FUN_00142930` | `h_campItemCloseTargetList` | _h_camp_comu.c |  |
| 001432f0 | `FUN_001432f0` | `h_campItemCloseItemsTab` | _h_camp_comu.c |  |
| 00143a00 | `FUN_00143a00` | `h_campItemMoveTargetHighlight` | _h_camp_comu.c |  |
| 00145520 | `func_00145520` | `h_campItemDrawRecord` | _h_camp_comu.c | entry=record, row=recordIndex |
| 00146710 | `FUN_00146710` | `h_campItemSwitchItemsToEquipment` | _h_camp_comu.c |  |
| 001474f0 | `FUN_001474f0` | `h_campItemSwitchEquipmentToItems` | _h_camp_comu.c |  |
| 00120150 | `h_campUpdateItemThirdAnimation` | `h_campUpdateItemsToEquipmentAnimation` | h_camp.c |  |
| 001202b0 | `h_campUpdateItemEighthAnimation` | `h_campUpdateEquipmentToItemsAnimation` | h_camp.c |  |
| 00120410 | `h_campUpdateItemSixthAnimation` | `h_campUpdateItemsToKeyItemsAnimation` | h_camp.c |  |
| 00120570 | `h_campUpdateItemFifthAnimation` | `h_campUpdateKeyItemsToItemsAnimation` | h_camp.c |  |
| 001206d0 | `h_campUpdateItemFourthAnimation` | `h_campUpdateEquipmentToKeyItemsAnimation` | h_camp.c |  |
| 00120830 | `h_campUpdateItemSeventhAnimation` | `h_campUpdateKeyItemsToEquipmentAnimation` | h_camp.c |  |
| 001482f0 | `h_campDrawStatusOverview` | `h_campItemCloseEquipmentTab` | _h_camp_comu.c |  |
| 00148880 | `h_campDrawListEntry` | `h_campItemDrawEquipmentRecord` | _h_camp_comu.c |  |
| 00148c10 | `h_campDrawStatusComparison` | `h_campItemSwitchEquipmentToKeyItems` | _h_camp_comu.c |  |
| 001496f0 | `h_campDrawPersonaOverview` | `h_campItemSwitchKeyItemsToItems` | _h_camp_comu.c |  |
| 0014a490 | `h_campDrawPersonaEquipment` | `h_campItemSwitchItemsToKeyItems` | _h_camp_comu.c |  |
| 0014b210 | `h_campDrawPersonaList` | `h_campItemSwitchKeyItemsToEquipment` | _h_camp_comu.c |  |
| 0014bce0 | `h_campDrawSocialList` | `h_campItemCloseKeyItemsTab` | _h_camp_comu.c |  |
| 0014c290 | `h_campDrawSocialEntry` | `h_campItemDrawKeyItemRecord` | _h_camp_comu.c |  |

### G06: System / Skill / FR-status draws + settle loops + CampSystemMenuWork fields (24 functions)

| address | was | now | defined in | parameters / locals renamed |
| --- | --- | --- | --- | --- |
| 00154970 | `FUN_00154970` | `h_campSystemDrawMenuRecord` | _h_camp_system.c | mode=recordIndex |
| 00154f70 | `FUN_00154F70` | `h_campSystemUpdateMenuRecords` | _h_camp_system.c |  |
| 00155070 | `FUN_00155070` | `h_campSystemDrawOldDocumentRecord` | _h_camp_system.c | mode=recordIndex, page=scroll, unlockedItems=unlockedDocuments |
| 00155710 | `FUN_00155710` | `h_campSystemUpdateOldDocumentRecords` | _h_camp_system.c | unlockedItems=unlockedDocuments (the parameter follows the field) |
| 00155830 | `func_00155830` | `h_campSystemDrawConfigRecord` | _h_camp_system.c | mode=recordIndex, selected=configRow (the list's `row` collides with the loop locals), enabled=optionValues |
| 00156140 | `FUN_00156140` | `h_campSystemUpdateConfigRecords` | _h_camp_system.c |  |
| 00156240 | `FUN_00156240` | `h_campSystemDrawFusionSpellRecord` | _h_camp_system.c | mode=recordIndex |
| 00156e80 | `FUN_00156E80` | `h_campSystemUpdateFusionSpellRecords` | _h_camp_system.c |  |
| 00156f80 | `FUN_00156F80` | `h_campSystemDrawQuestRecord` | _h_camp_system.c | mode=recordIndex, selected=questSlot |
| 00159900 | `FUN_00159900` | `h_campSystemUpdateQuestRecords` | _h_camp_system.c |  |
| 001599f0 | `func_001599f0` | `h_campSystemDrawCalendarRecord` | _h_camp_system.c | mode=recordIndex, month=calendarMonth, day=calendarDay |
| 0015b330 | `FUN_0015B330` | `h_campSystemUpdateCalendarRecords` | _h_camp_system.c |  |
| 0015c520 | `FUN_0015C520` | `h_campSkillUseSelectedOnTarget` | _h_camp_system.c | pool=skillPool |
| 0015c840 | `FUN_0015C840` | `h_campSkillBuildEntryPool` | _h_camp_system.c |  |
| 0015ce50 | `FUN_0015CE50` | `h_campSkillDrawList` | _h_camp_system.c |  |
| 0015d8e0 | `FUN_0015D8E0` | `h_campSkillDrawBanner` | _h_camp_system.c |  |
| 0015da70 | `FUN_0015DA70` | `h_campSkillOpenListRecords` | _h_camp_system.c |  |
| 0015e150 | `FUN_0015E150` | `h_campSkillCloseListRecords` | _h_camp_system.c |  |
| 0015e6e0 | `FUN_0015E6E0` | `h_campSkillOpenTargetList` | _h_camp_system.c |  |
| 0015ee40 | `FUN_0015EE40` | `h_campSkillMoveTargetHighlight` | _h_camp_system.c |  |
| 0015f320 | `FUN_0015F320` | `h_campSkillCloseTargetList` | _h_camp_system.c |  |
| 0015fa90 | `FUN_0015FA90` | `h_campSkillDrawRecord` | _h_camp_system.c | index=recordIndex |
| 00161d90 | `FUN_00161d90` | `h_campDrawFrStatusEquipmentRecord` | _h_camp_system.c | index=recordIndex |
| 00163330 | `FUN_00163330` | `h_campDrawFrStatusChangeListRecord` | _h_camp_system.c | index=recordIndex |

### Fields (13 rows; applied with the scoped libclang renamer, struct-owned members only)

| struct (file) | offset | was | now | sites (decl + uses) |
| --- | --- | --- | --- | --- |
| `CampPersonaDispCtlWork` (src/Camp/_h_camp_persona.c) | 0x10 | `alpha` | `depth` | 1 + 2 |
| `CampPersonaDispCtlWork` (src/Camp/_h_camp_persona.c) | 0x0c | `mode` | `tint` | 1 + 7 |
| `CampPersonaDispCtlWork` (src/Camp/_h_camp_persona.c) | 0x1c | `depth` | `y` | 1 + 2 |
| `CampMenuWork` (include/Camp/h_camp.h) | 0x08 | `command` | `page` | 1 + 18 |
| `CampEquipmentPanelWork` (src/Camp/_h_camp_comu.c) | 0xac | `socialList` | `keyItemList` | 1 + 6 |
| `CampEquipmentPanelWork` (src/Camp/_h_camp_comu.c) | 0xc4 | `items` | `keyItemRecords` | 1 + 89 |
| `CampEquipmentPanelWork` (src/Camp/_h_camp_comu.c) | 0xc0 | `statusBuffer` | `equipmentRecords` | 1 + 93 |
| `CampSystemMenuWork` (include/Camp/_h_camp_item.h) | 0x154 | `selectedPanel` | `configRow` | 1 + 40 |
| `CampSystemMenuWork` (include/Camp/_h_camp_item.h) | 0x158 | `panelFlags[7]` | `optionValues[7]` | 1 + 26 |
| `CampSystemMenuWork` (include/Camp/_h_camp_item.h) | 0x140 | `personaListScroll` | `fusionSpellScroll` | 1 + 12 |
| `CampSystemMenuWork` (include/Camp/_h_camp_item.h) | 0x144 | `personaListCursor` | `fusionSpellCursor` | 1 + 14 |
| `CampSystemMenuWork` (include/Camp/_h_camp_item.h) | 0x148 | `recordsPage` | `selectedQuest` | 1 + 11 |
| `CampSystemMenuWork` (include/Camp/_h_camp_item.h) | 0x34 | `unlockedItems[64]` | `unlockedDocuments` | 1 + 5 |

### Data (3 rows)

| address | was | now | where |
| --- | --- | --- | --- |
| 007cdf90 | `iGpffffb2a0` | `gCampItemBannerScrollX` | extern in `_h_camp_comu.c`; the gp-relative placeholder spelled `_gp - 0x4d60` (`_gp` = 0x007d2cf0), now registered in `config/symbols_recovered.txt` (`type:data size:0x4`) |
| 005d6ff0 | `D_005D6FF0` | `gCampComuRankMessageIds` | `const s16 [][12]` in `_h_camp_comu.c`, registered in `config/symbols_recovered.txt` |
| 005d80e4 | `gCampLinkLevelNames` | `gCampLinkTitles` | the reviewer's finding: all ten columns of a row are the same title string; registry and `name_sources` line moved |

## Differences from the review

- **`00161d90` / `00163330` are `h_campDrawFrStatusEquipmentRecord` / `h_campDrawFrStatusChangeListRecord`, not `h_campFrStatusDraw...`.** They are defined in `_h_camp_system.c` (the retail code
  interleaves them with the System part; the file split is fixed by link order) and the truth gate's `outlier` check flags a `h_campFrStatus*` name (the stem of `_h_camp_fr_status.c`) that sits in
  another file (2 findings, not in `config/name_truth_baseline.txt`, which "may only shrink"). The neutral `h_campDraw` prefix claims no file; the name still says what the record belongs to.
  A boundary batch that moves them into `_h_camp_fr_status.c` could take the `h_campFrStatus` spelling.
- **`00155830` `selected` -> `configRow`, not `row`.** Every case block of the function declares its own `row` loop variable (`s32 row; for (row = 0; ...)`) and compares it with `selected`: the
  review's `row` would merge the two. `configRow` is the same value as `CampSystemMenuWork.configRow`. `enabled` -> `optionValues` and `mode` -> `recordIndex` as listed.
- **Not renamed although the family has them** (not in the list, no row): `FUN_00133460` (medium) keeps its `alpha` parameter and its hand declaration in `fclMisc.c`; `FUN_00133b40`'s `mode`
  (the low byte of the tint, medium) stays; the inline `campDrawPersonaCard(position, scale, ...)` in `_h_camp_persona.c` keeps `scale`; the parameters `count` / `enabled` of
  `h_campSystemUpdateConfigRecords` stay; `FUN_0013AFD0`'s `alpha`; `h_campStatusDrawPersona`'s `frame`; the `secondary` locals of `h_campRequestRootMenuTransition` (they are the current page now).
  `001392d0`'s `unusedArcana` and `00139dc0`'s `mode` keep their names, as the review says.
- **`FUN_0039f120` (mt_evtCardEffect.c / mt_evtMessage.c)**: only the hand declaration of `h_campGetSocialLinkTitle` in `mt_evtMessage.c:35` got real parameter names (`socialLink`, `rank`, were
  `param_1` / `param_2`). `FUN_0039f120`'s own parameters `eventNo` / `arcana` are really (link, rank) (`mt_evtCardEffect.c:457-460` passes `(link, level - 1)` and `(link, level)`); that function is
  not in this list, so it is left for its batch.
- **The `CampPanelTransitionWork` / `CampMenuWork` alias at `h_campRequestMenuTransition`** (the second view of the word at +0x0c) is untouched, as the list says; `CampPanelTransitionWork.unused_0c`
  (medium) stays unnamed.
- **Comments**: the four skipped functions are `00130e40`, `001335d0`, `00133900`, `00154770` (each has `// FUN_xxxx. Destroy callback of the "..." task` on its marker line already; the row texts
  are longer). `00122710`, `00133460`, `00141590`, `001685e0` get their comment while keeping the placeholder name, as the list says.
- **Stale aliases**: `#define h_campUpdateSystemMenuTask ...` in `_h_camp_system.c` and `_h_camp_comu.c` went with G01 together with their two `#undef` lines and the `extern` of the alias name in
  `_h_camp_comu.c` (nothing used the macro: `rg` over `src/` and `include/`).

- **Ledger**: `config/name_reviewed.txt` got `right high w5rev-camp` lines for the 112 function names and the 3 data names (the w4rev-yaj precedent). The rename of `h_campUpdateItemThirdAnimation`
  had carried the honesty-1 verdict (`right medium`) of the ordinal name to `h_campUpdateItemsToEquipmentAnimation`; that line is dropped, the new name has the w5rev-camp verdict.
- **Parameters renamed with the field rows** (the field notes list them): `h_campPersonaCreateDispCtlDrawTask(.., f32 alpha, .., u32 mode)` -> `(.., f32 depth, .., u32 tint)` and its local
  `savedAlpha` -> `savedDepth`, `h_campPersonaDispCtlSetPersona(.., u32 mode)` -> `tint` (both also in `_h_camp_imports.h`, `h_camp.c` and `fclMisc.c`), `campCreateTargetLoadTask(s16 pcId)`,
  `unlockedItems` -> `unlockedDocuments` in `h_campSystemUpdateOldDocumentRecords` / `h_campSystemDrawOldDocumentRecord`.

## Skips and overclaims

- No row was skipped. What I did to "re-read each function before applying": I read the definitions of every function whose parameters / locals the list renames (signatures and bodies, to see
  collisions and what the names stand for), the field sites of the scanner output (counts match the list's: 16 reads + 1 write + the creation reset for `CampMenuWork.page`, the 6 `socialList`
  sites), and spot-checked the review's non-trivial claims against the tree (`func_00114450` / `func_001159f0` prototypes name `depth`; `mt_evtCardEffect.c` passes `(link, level - 1)` /
  `(link, level)`; `FLG_OPT_FIRST` / `FLG_FUSION_SPELL_FIRST` exist). I did not independently re-derive the semantic claims of all 112 names (task triples, script command rows, tab directions,
  settle loops): those rest on the review's evidence; the apply only checked that every rename keeps the unit byte-identical.
- The reasons in `config/name_sources.txt` for the 112 names are written from the apply row's description and the review's evidence (hand-written for 62 rows whose review text carried process
  notes, README corrections or a placeholder list (the rest use the review's first evidence sentence)).

## Leftovers and observations

- `config/symbol_addrs.txt` keeps the `func_xxxxxxxx` lines of the renamed addresses (the registry convention of the earlier batches; the placeholder rows there are the upstream map).
- `config/symbols_recovered.txt:1252-1254` still say `inferred from src/Camp/h_camp.c:FUN_0015D8E0` for three `campD8*` helpers (generated provenance text of the registry).
- The `CAMP_ITEM_*` state names still use `OPEN_SOCIAL*` for the Key Items tab (the enums batch's rows; `h_campUpdateNewItemTask`'s comments and the new names say Key Items).
- w5rev-camp's note N10 (`h_campUpdateRootMenuEntryFinish` vs w5-op's suggestion `h_campDrawRootRibbonAndUi`, medium) is not applied.

## Gates (epyc, `~/p3decomp/w5c`, podman image `localhost/p3decomp-ci`)

Run on the tip of the code commits (`f10a20f9a4`) with `gates.sh` (log: `~/p3decomp/w5c/build/gates_w5c.log`); the later commits are the ledger lines and these notes (delta gates below).

| gate | result |
| --- | --- |
| link_report at the base (`5a93b47022`) | 258 candidate units: 258 eligible, 0 not linked; 9,396 functions from C, 3,797 from retail's bytes (3 matched functions demoted by the link checks) |
| full `verify.py` vs the baseline report | first-party 8,245 scanned: MATCH 8,238 (99.9%), NONMATCHING 7; COMPILE_ERROR=0; **14,049 / 14,049 rows, 0 status differences, 0 normalized_diff / object_size / window differences** (the same 7 NONMATCHING as) |
| `reloc_audit.py --gate` | rc=0: 0 functions reference a call target that is not the address retail calls |
| `name_audit.py --gate` (provenance + truth gate) | rc=0: every first-party name has a line, every registered address one name; name truth: no finding beyond the baseline (16 on the debt list, unchanged) |
| `name_dupes.py --gate`, `name_truth.py --gate` | rc=0, rc=0 |
| `return_audit.py --gate` | rc=0: 2,907 findings, 152 hard (9 first-party, 143 third-party), 0 new |
| `defuse_check.py --gate` | rc=0: conflicts 0, sites 0, allowed 33, stale 0 |
| `ninja protos lint literals data reloc defuse` | rc=0; decomp_lint 562 files, 0 findings; protos lint 182 units, 28 with an undeclared call, 101 calls (unchanged) |
| `proto_conflicts.py --gate --lint` | rc=0 |
| `eol_check.py` | 30 changed files, 0 with a wrong line ending |
| `plausibility_audit.py --gate --callcast --unions --unions2 --puns --launder --pragmas --rwslots --argcast` | rc=0, every findings |
| `ninja readability` | rc=0, "no count above the baseline" (the 21 unit-level warnings are other units'); the baseline was lowered first (commit `f10a20f9a4`): fn_placeholder 2,753 -> 2,658, fn_ph_refs 11,200 -> 10,871, data_placeholder 353 -> 351, data_ph_refs 693 -> 682, fn_nocomment 993 -> 928, param_ph_proto 378 -> 376, prov_upstream_unreviewed 1,209 -> 1,204; Camp area: fn_placeholder 128 -> 33, fn_nocomment 108 -> 43, data_placeholder 3 -> 1 |
| `pytest -q tests` | rc=0: 1,263 passed, 4 skipped, 12 subtests |
| `gen_game_ids.py --check` | rc=1 on epyc (the container has no ISO: `FileNotFoundError ... Persona 3 FES (USA).iso`), **rc=0 on this PC** |
| link_report vs the base | asm_fallback 3,797, demoted 3, function_total 14,050, image_sha1, linked_function_count 9,396, linked_object_count 258, linked_tu_count 206, plan_sha1, retail_sha1: all same; no scalar field differs |
| `configure.py --force-split` + `ninja` | loadable image sha1 `9203646d...` OK, SLUS_216.21 sha1 `3929cd7c...` OK |
| `progress.py --check-dir progress --readme README.md` | game code 99.79% (8,238 of 8,245 functions, 3,525,924 of 3,533,252 bytes), whole executable 74.80%: unchanged |

Delta gates on the tip with the ledger lines and the notes (`452816bc78`, log `build/gates_delta.log`): `name_audit --gate` rc=0 (no truth finding beyond the baseline), `name_dupes --gate` rc=0, `name_truth --gate` rc=0,
`eol_check` 31 changed files / 0 wrong, `ninja readability` rc=0 ("no count above the baseline"), `defuse_check --gate` rc=0, `pytest -q tests` 1,263 passed / 4 skipped / 12 subtests, `progress.py --check-dir` unchanged
(game code 99.79%, whole executable 74.80%). The code did not change between the two runs; the only later commit is this file.

## Orpheus references (`git grep` in Orpheus `origin/main` ea37ff0, excluding parked/p4 and the decomp submodule; read only, nothing changed there)

Searched: the 20 old names (17 renamed functions + the 3 data names), the 8 old field spellings (`->x` / `.x`; the generic `alpha`, `mode`, `depth`, `items`, `command` excluded) and the placeholder
spellings (`FUN_` / `func_`, any hex case) of the 115 renamed addresses.

| where (Orpheus `origin/main`) | what |
| --- | --- |
| `UPSTREAM.md:25`, `docs/p3/bug-classes.md:501` | `h_campDrawSocialEntry` (now `h_campItemDrawKeyItemRecord`: nothing social is drawn) |
| `tools/p3/data/twinmap.tsv:593` | `h_campSystemCreateNewCampSkillDrawTask` (now `h_campSkillCreateSkillDrawTask`) |
| `tools/p3/data/twinmap.tsv:8286` | `h_campUpdateItemEighthAnimation` (now `h_campUpdateEquipmentToItemsAnimation`) |
| `config/mirror_fixes_late.txt` | `FUN_0012e170` (now `h_campDrawSpriteNumber`) |
| `config/port_symbols_manual.txt`, `docs/p3/M3-REPORT.md`, `docs/p3/bug-classes.md` (4 hits) | `FUN_001675e0`, `FUN_001681d0`, `FUN_00169420`, `FUN_0016A030` (now `h_campFrStatusUpdateFrStatusDispTask`, `h_campFrStatusScrCmd_WAIT_STATUS_CLOSED`, `h_campTradeScrCmd_WAIT_EQUIPMENT_SWAP`, `h_campScrCmd_TRANSFER_MEMBER_COLLECTED_ITEMS`) |

No old field spelling and no old data name occurs in Orpheus. I did not check how Orpheus uses these names (labels or keys); the hits above are what a refresh of its tables and docs at the
next submodule bump would have to touch.

# Translation-unit census

A whole-image census of which retail translation unit each source file under `src/` really
belongs to. It applies the evidence rules of [tu_split.md](tu_split.md) to every function in the
image and reports, per file, whether it is **one** retail TU, **several** TUs concatenated, a
**part** of a larger TU, or a **unity build** with `__FILE__` parts like `src/Camp/h_camp.c`.

Analysis only: nothing here moves code. It exists so that the split phase can start from measured
facts instead of assumptions, and so that a file which is *already* the wrong shape (or already
several source files) is known before anyone spends a session matching inside it.

Reproduce with:

```
python tools/tu_census.py                  # whole image, writes build/tu_census.json
python tools/tu_census.py --lo 0x11a050 --hi 0x16ba00
```

It needs `asm/code1.s` (`python configure.py`) and the retail ELF from
`tools/verify_config.local.json`, and runs in a few seconds. The classification tables in this
page come from that JSON plus `build/verify.json`.

## 1. What the tool measures

The rules are [tu_split.md §1](tu_split.md#1-what-decides-same-unit); in one sentence each:

- **Pooled string literal.** mwcc emits one copy of a literal per TU and the linker does not
  merge copies, so two functions that use the same literal address are in one TU. The interval
  union of such sharers gives *forced clusters*: the whole stretch of text is one TU.
- **`__FILE__` anchor.** An assert or log macro that prints `__FILE__` leaves a `"name.c"`
  literal; its first user is at or after the start of that source file's text, so it names the
  source file whose text contains that function.
- **First-use order.** A TU emits its literals in order of first use; a literal first used
  earlier but sitting at a higher address inside one file is a `static const char[]`
  initialiser, not a boundary.

Two caveats decide how the numbers are read:

1. **The literal rule is mwcc-specific.** The 120 ee-gcc 2.96 units (`src/cri/**`, see
   `config/compilers.txt`) place strings in `.rodata.str1.1`, a mergeable section the linker
   **does** coalesce across objects, so a shared literal there does not prove a shared unit.
   The 48-file CRI component in §3 is that artifact, not a finding.
2. **Float constants are merged by the linker** (`.lit4`) across every object, and switch tables
   are packed in function order across boundaries: neither is used, per tu_split.md.

Whole-image numbers (range `0x100000`..`0x5a2000`): **14,705 functions**, **3,118 pooled
literals**, **346 shared by two or more functions**, forming **191 forced clusters**; **184
file-name literals** (181 `.c`, 3 `.h`). Of the 402 source files the report knows, 14,055
functions are mapped.

## 2. Every `__FILE__` anchor, mapped to our files

184 file-name literals exist. Each row is one literal, the source-file name it carries (this is
the *retail* source name, not ours), the address range of its users, how many functions use it,
and the `src/` file that currently holds its first user.

The 172 first-party anchors, in retail address order:

| literal | source file in `__FILE__` | first user | last user | users | our file |
|---|---|---|---|---|---|
| `0x5ceb30` | `h_chkmem.c` | 0x103da0 | 0x103da0 | 1 | `h_dbprt.c` |
| `0x5d3c98` | `h_chrdsp.c` | 0x1059b0 | 0x1059b0 | 1 | `h_dbprt.c` |
| `0x5d3ff0` | `h_fade.c` | 0x107b20 | 0x107b20 | 1 | `h_fade.c` |
| `0x7cb548` | `h_snd.c` | 0x109ae0 | 0x109ca0 | 2 | `h_snd.c` |
| `0x5d5250` | `h_sfdply.c` | 0x10a860 | 0x10a860 | 1 | `h_sfdply.c` |
| `0x5d53c8` | `h_sndcom.c` | 0x10cce0 | 0x10cdd0 | 2 | `h_maestro.c` |
| `0x7cb560` | `uttmx.c` | 0x10e880 | 0x10e880 | 1 | `h_maestro.c` |
| `0x5d58a8` | `h_cutin.c` | 0x1107d0 | 0x1107d0 | 1 | `h_maestro.c` |
| `0x5d6f80` | `h_perefect2.c` | 0x117540 | 0x117540 | 1 | `h_maestro.c` |
| `0x5dacd0` | `h_camp.c` | 0x11b0b0 | 0x11b0b0 | 1 | `Camp/h_camp.c` |
| `0x5db080` | `_h_camp_status.c` | 0x1269a0 | 0x1269a0 | 1 | `Camp/_h_camp_status.c` |
| `0x5db170` | `_h_camp_persona.c` | 0x133780 | 0x133780 | 1 | `Camp/_h_camp_persona.c` |
| `0x5dba38` | `_h_camp_comu.c` | 0x134a10 | 0x1355c0 | 2 | `Camp/_h_camp_comu.c` |
| `0x5dbc80` | `_h_camp_system.c` | 0x14f7d0 | 0x15b430 | 2 | `Camp/_h_camp_system.c` |
| `0x5dbe30` | `_h_camp_fr_status.c` | 0x164920 | 0x164920 | 1 | `Camp/_h_camp_fr_status.c` |
| `0x5e3098` | `g_data.c` | 0x16ba00 | 0x17d700 | 85 | `Main/g_data.c` |
| `0x5e3278` | `datPersona.c` | 0x173220 | 0x17ca10 | 43 | `Main/Battle/Data/datPersona.c` |
| `0x5e4418` | `h_permixefc.c` | 0x18a9f0 | 0x18a9f0 | 1 | `datCalendar.c` |
| `0x5e4c48` | `h_malloc.c` | 0x191af0 | 0x191af0 | 1 | `Kernel/h_malloc.c` |
| `0x7b69e8` | `h_malloc.c` | 0x191af0 | 0x191af0 | 1 | `Kernel/h_malloc.c` |
| `0x5e4e98` | `kwlnTask.c` | 0x1939d0 | 0x1955f0 | 9 | `Kernel/Kwln/kwlnTask.c` |
| `0x7cc118` | `kwln.c` | 0x197350 | 0x197350 | 1 | `Kernel/Kwln/kwln.c` |
| `0x6787d8` | `kwlnRoot.c` | 0x1989e0 | 0x198e90 | 3 | `Kernel/Kwln/kwlnRoot.c` |
| `0x6788c8` | `k_spipe.c` | 0x199440 | 0x199520 | 2 | `Kosaka/k_spipe.c` |
| `0x678948` | `k_shadow.c` | 0x19beb0 | 0x19c4b0 | 2 | `Kosaka/Field/k_shadow.c` |
| `0x678988` | `k_sceneDraw.c` | 0x19d780 | 0x19f470 | 6 | `Kosaka/Field/k_sceneDraw.c` |
| `0x678b08` | `k_lbox.c` | 0x1a3f20 | 0x1a3f20 | 1 | `Kosaka/k_view.c` |
| `0x678c78` | `k_clump.c` | 0x1a8920 | 0x1a8920 | 1 | `Kosaka/Field/k_fldFrame.c` |
| `0x7cc210` | `k_epl.c` | 0x1a9760 | 0x1a9760 | 1 | `Kosaka/Field/k_fldFrame.c` |
| `0x678df8` | `k_fldrc.c` | 0x1b10f0 | 0x1b4720 | 7 | `Kosaka/Field/k_fldrc.c` |
| `0x679060` | `k_sequence.c` | 0x1b77b0 | 0x1b7900 | 2 | `Kosaka/k_sequence.c` |
| `0x67f440` | `k_data.c` | 0x1b7c40 | 0x1b7e60 | 2 | `Kosaka/k_data.c` |
| `0x67f578` | `k_field.c` | 0x1b9480 | 0x1b9480 | 1 | `Kosaka/Field/k_field.c` |
| `0x6833a0` | `k_dungeon.c` | 0x1bb090 | 0x1bb300 | 2 | `Kosaka/Field/k_dungeon.c` |
| `0x683660` | `k_command.c` | 0x1c2900 | 0x1c5180 | 9 | `Kosaka/k_command.c` |
| `0x683730` | `k_event.c` | 0x1c8120 | 0x1c8620 | 2 | `Kosaka/Field/k_event.c` |
| `0x683940` | `k_unit.c` | 0x1cf940 | 0x1d2a10 | 5 | `Kosaka/Field/k_unit.c` |
| `0x683a78` | `k_fldCamera.c` | 0x1d5a90 | 0x1d6270 | 2 | `Kosaka/Field/k_fldCamera.c` |
| `0x683b28` | `k_encount.c` | 0x1d78c0 | 0x1d78c0 | 1 | `Kosaka/Field/k_fldCamera.c` |
| `0x683b68` | `k_battle.c` | 0x1d8b00 | 0x1d8b00 | 1 | `Kosaka/k_battle.c` |
| `0x683b98` | `k_support.c` | 0x1d9860 | 0x1d9860 | 1 | `Kosaka/k_footstep.c` |
| `0x6844f8` | `eff_after.c` | 0x1e7f90 | 0x1ecec0 | 9 | `Kosaka/k_vpad.c` |
| `0x684508` | `eff_afpack.c` | 0x1ee2e0 | 0x1ef340 | 3 | `Graphics/Effect/eff_afpack.c` |
| `0x684578` | `br_root.c` | 0x1ef7f0 | 0x1f1f40 | 11 | `Main/Battle/Result/br_root.c` |
| `0x684620` | `sfl_root.c` | 0x1f3270 | 0x1f5810 | 10 | `Main/Battle/Result/sfl_root.c` |
| `0x684a28` | `sfl_result.c` | 0x1f58f0 | 0x1f9c60 | 24 | `Main/Social/sfl_result.c` |
| `0x684ba8` | `br_friend.c` | 0x1f9d70 | 0x1faea0 | 5 | `Main/Battle/Result/br_friend.c` |
| `0x684c28` | `br_data.c` | 0x1fb1f0 | 0x1fbfa0 | 6 | `Main/Battle/Result/br_data.c` |
| `0x684d60` | `pb_main.c` | 0x1fc720 | 0x1fd350 | 4 | `Main/Social/pb_main.c` |
| `0x684e38` | `bp_root.c` | 0x1fdc00 | 0x1ff160 | 13 | `Main/Battle/Panel/bp_root.c` |
| `0x684e48` | `bp_misc.c` | 0x1ff430 | 0x1ff7f0 | 6 | `Main/Battle/Panel/bp_misc.c` |
| `0x684f48` | `bcm_main.c` | 0x1ff890 | 0x208860 | 92 | `Main/Battle/Cmd/bcm_main.c` |
| `0x6850a8` | `baus_main.c` | 0x208ad0 | 0x209a00 | 8 | `Main/Battle/Panel/baus_main.c` |
| `0x68e080` | `sfl_data.c` | 0x209d40 | 0x209d40 | 1 | `Main/Battle/Panel/sfl_data.c` |
| `0x68e0a0` | `gc_model.c` | 0x20b250 | 0x20d770 | 9 | `Main/Social/gc_model.c` |
| `0x68e118` | `sfl_res.c` | 0x20d7d0 | 0x20ecc0 | 24 | `Main/Social/sfl_res.c` |
| `0x68e208` | `bpp_main.c` | 0x20ed70 | 0x20fdd0 | 18 | `Main/Battle/Cmd/bpp_main.c` |
| `0x68e218` | `bsa_main.c` | 0x20fe30 | 0x215830 | 2 | `Main/Battle/Cmd/bsa_main.c` |
| `0x68e228` | `sfl_psel.c` | 0x215a50 | 0x219b90 | 27 | `Main/Social/sfl_psel.c` |
| `0x68e238` | `gc_res.c` | 0x219c90 | 0x21b4a0 | 25 | `Main/Social/gc_res.c` |
| `0x68e2d0` | `bse_main.c` | 0x21b670 | 0x21b8b0 | 6 | `Main/Battle/Cmd/bse_main.c` |
| `0x68e2e0` | `bp_res.c` | 0x21b940 | 0x21c930 | 17 | `Main/Battle/Cmd/bp_res.c` |
| `0x68e370` | `bp_tex.c` | 0x21ec40 | 0x21ec40 | 1 | `Main/Battle/Panel/bp_tex.c` |
| `0x68e380` | `bcm_panel.c` | 0x21f0c0 | 0x22c5a0 | 48 | `Main/Battle/Panel/bp_tex.c` |
| `0x68e690` | `bpp_panel.c` | 0x22c850 | 0x233850 | 9 | `Main/Battle/Panel/bpp_panel.c` |
| `0x68e6a0` | `br_res.c` | 0x233970 | 0x2347e0 | 17 | `Main/Battle/Result/br_res.c` |
| `0x68e790` | `br_panel.c` | 0x234960 | 0x236390 | 10 | `Main/Battle/Result/br_panel.c` |
| `0x68e7a0` | `bp_ifont.c` | 0x238980 | 0x238dc0 | 4 | `Main/Battle/Result/bp_ifont.c` |
| `0x68e7b0` | `sfl_ground.c` | 0x239170 | 0x23d650 | 15 | `Main/Social/sfl_ground.c` |
| `0x68e860` | `sfl_panel.c` | 0x23d7b0 | 0x23f430 | 12 | `Main/Social/sfl_panel.c` |
| `0x68e870` | `bi_main.c` | 0x23f480 | 0x242ae0 | 11 | `Main/Social/bi_main.c` |
| `0x68e880` | `bpc_main.c` | 0x242c60 | 0x245ea0 | 17 | `Main/Battle/Cmd/bpc_main.c` |
| `0x68e890` | `bpm_main.c` | 0x2484a0 | 0x2491f0 | 9 | `Main/Battle/Cmd/bpm_main.c` |
| `0x68e8a0` | `bpe_main.c` | 0x249250 | 0x249600 | 4 | `Main/Battle/Cmd/bpe_main.c` |
| `0x68e8c8` | `bp_list.c` | 0x24a260 | 0x24a260 | 1 | `Main/Battle/Cmd/bp_list.c` |
| `0x68e8d8` | `bas_main.c` | 0x24a6e0 | 0x24a7a0 | 3 | `Main/Battle/Cmd/bas_main.c` |
| `0x68e8e8` | `brp_birth.c` | 0x24a870 | 0x24b9e0 | 9 | `Main/Battle/Result/brp_birth.c` |
| `0x68e928` | `brp_res.c` | 0x24ba50 | 0x24c090 | 8 | `Main/Battle/Result/brp_res.c` |
| `0x68e980` | `bai_main.c` | 0x24c110 | 0x24d0c0 | 4 | `Main/Battle/Cmd/bai_main.c` |
| `0x68e990` | `sfl_camera.c` | 0x24d110 | 0x24d9a0 | 11 | `Main/Social/sfl_camera.c` |
| `0x68e9a0` | `gc_pose.c` | 0x24da20 | 0x250ef0 | 32 | `Main/Battle/Cmd/gc_pose.c` |
| `0x68e9c0` | `bp_tut.c` | 0x251060 | 0x251a20 | 5 | `Main/Battle/Cmd/bp_tut.c` |
| `0x68e9d0` | `bp_tuta.c` | 0x251a80 | 0x251ed0 | 4 | `Main/Battle/Cmd/bp_tuta.c` |
| `0x68e9e0` | `bpo_main.c` | 0x251f40 | 0x252340 | 4 | `Main/Battle/Cmd/bpo_main.c` |
| `0x68e9f0` | `bpd_main.c` | 0x252e90 | 0x253410 | 5 | `Main/Battle/Cmd/bpd_main.c` |
| `0x68ea00` | `sfl_card.c` | 0x253560 | 0x2595c0 | 50 | `Main/Social/sfl_card.c` |
| `0x68eb18` | `sfl_script.c` | 0x259640 | 0x25a030 | 20 | `Main/Social/sfl_script.c` |
| `0x68ebb8` | `sfl_cursor.c` | 0x25a130 | 0x25b3b0 | 7 | `Main/Social/sfl_cursor.c` |
| `0x68ebc8` | `sfl_count.c` | 0x25b4b0 | 0x25bbf0 | 6 | `Main/Social/sfl_count.c` |
| `0x68ebd8` | `bp_dialog.c` | 0x25be00 | 0x25cd30 | 8 | `Main/Battle/Cmd/bp_dialog.c` |
| `0x68ebe8` | `bp_rush.c` | 0x25cf20 | 0x25d850 | 10 | `Main/Battle/Cmd/bp_rush.c` |
| `0x68ebf8` | `br_item.c` | 0x25d8a0 | 0x25f570 | 7 | `Main/Battle/Result/br_item.c` |
| `0x68ec18` | `sfl_psel2.c` | 0x260a10 | 0x261480 | 9 | `Main/Social/sfl_psel2.c` |
| `0x68ec28` | `br_hero.c` | 0x2626e0 | 0x264ca0 | 7 | `Main/Battle/Result/br_hero.c` |
| `0x68ec38` | `br_persona.c` | 0x264d80 | 0x264ff0 | 6 | `Main/Battle/Result/br_persona.c` |
| `0x68ec48` | `op_root.c` | 0x265030 | 0x2660d0 | 10 | `Main/OpEd/op_root.c` |
| `0x68ec58` | `gm_root.c` | 0x266140 | 0x266600 | 6 | `Main/Game/gm_root.c` |
| `0x68ec78` | `op_res.c` | 0x266690 | 0x266e50 | 11 | `Main/OpEd/op_res.c` |
| `0x68ecc8` | `bp_persona.c` | 0x266eb0 | 0x267210 | 7 | `Main/Battle/Panel/bs_root.c` |
| `0x68ed00` | `op_title.c` | 0x2673a0 | 0x269640 | 10 | `Main/Battle/Panel/bs_root.c` |
| `0x68ed10` | `op_logo.c` | 0x269cc0 | 0x26a1e0 | 6 | `Main/OpEd/op_logo.c` |
| `0x68ed20` | `op_menu.c` | 0x26a230 | 0x26dcc0 | 13 | `Main/OpEd/op_menu.c` |
| `0x68ed30` | `op_wait.c` | 0x26dd10 | 0x271c10 | 14 | `Main/OpEd/op_wait.c` |
| `0x68ed40` | `op_fade.c` | 0x271d70 | 0x2722e0 | 10 | `Main/OpEd/op_fade.c` |
| `0x68ed88` | `brp_seq.c` | 0x272330 | 0x2753c0 | 31 | `Main/OpEd/op_fade.c` |
| `0x68eea8` | `brp_root.c` | 0x275520 | 0x2757e0 | 5 | `Main/Battle/Result/brp_root.c` |
| `0x68ef10` | `br_lvpnl.c` | 0x275a90 | 0x2768c0 | 7 | `Main/Battle/Result/br_lvpnl.c` |
| `0x68ef20` | `brp_persona.c` | 0x276930 | 0x276cc0 | 7 | `Main/OpEd/brp_persona.c` |
| `0x68ef30` | `brp_param.c` | 0x276d30 | 0x2798f0 | 24 | `Main/Battle/Result/brp_param.c` |
| `0x68ef40` | `ed_scroll.c` | 0x279bf0 | 0x27ab80 | 10 | `Main/OpEd/ed_scroll.c` |
| `0x68ef80` | `ed_res.c` | 0x27ac80 | 0x27b070 | 6 | `Main/OpEd/ed_res.c` |
| `0x7cc4f0` | `ed_sr.c` | 0x27b0b0 | 0x27b460 | 6 | `Main/OpEd/ed_res.c` |
| `0x68efc8` | `bp_select.c` | 0x27b5d0 | 0x27bae0 | 7 | `Main/OpEd/bp_select.c` |
| `0x68efd8` | `sfl_persona.c` | 0x27bb50 | 0x27c020 | 9 | `Main/Social/sfl_persona.c` |
| `0x68efe8` | `admini.c` | 0x27c080 | 0x27c8f0 | 8 | `Main/admini.c` |
| `0x693318` | `btlAction.c` | 0x28dbf0 | 0x296320 | 2 | `Battle/btlAction.c` |
| `0x696430` | `btlFormation.c` | 0x2b7060 | 0x2b71e0 | 2 | `Battle/btlFormation.c` |
| `0x696f88` | `btlAICommand.c` | 0x2c2b20 | 0x2c5fc0 | 5 | `Battle/btlEffect.c` |
| `0x697720` | `btlAIScript.c` | 0x2d0a30 | 0x2d0a30 | 1 | `Battle/btlTarget.c` |
| `0x6978e0` | `btlEfficacy.c` | 0x2d7560 | 0x2d7560 | 1 | `Battle/btlTarget.c` |
| `0x697b18` | `btlSupport.c` | 0x2dbb00 | 0x2dbb00 | 1 | `Battle/btlSound.c` |
| `0x69a4b0` | `btlBossElizabeth.c` | 0x2f8eb0 | 0x2f8eb0 | 1 | `Battle/btlBoss.c` |
| `0x69aa70` | `datUnit.c` | 0x2ff540 | 0x2ff890 | 4 | `Main/Battle/Data/datUnit.c` |
| `0x69aa80` | `datCalc.c` | 0x2ffbc0 | 0x30c3a0 | 53 | `Main/Battle/Data/datCalc.c` |
| `0x69ab78` | `datScript.c` | 0x30fc40 | 0x311250 | 4 | `Main/Battle/Data/datScript.c` |
| `0x69abc8` | `mdlManager.c` | 0x319970 | 0x31aad0 | 2 | `Graphics/Model/mdlManager.c` |
| `0x69b1c0` | `mdlFile.c` | 0x31c000 | 0x31c000 | 1 | `Graphics/Model/mdlFile.c` |
| `0x69cee0` | `scrCommonCommand.c` | 0x35aef0 | 0x35b280 | 4 | `Script/scrCommonCommand.c` |
| `0x69cfb0` | `scrScriptProcess.c` | 0x35b570 | 0x35c270 | 7 | `Script/scrScriptProcess.c` |
| `0x69d1e8` | `scrTraceCode.c` | 0x35c300 | 0x35f0a0 | 26 | `Script/scrTraceCode.c` |
| `0x69d530` | `scrComuCommand.c` | 0x35f5b0 | 0x360d40 | 22 | `Script/scrComuCommand.c` |
| `0x69d580` | `mt_evtMain.c` | 0x361350 | 0x36f3b0 | 15 | `Event/mt_evtMain.c` |
| `0x69e408` | `mt_evtMenu.c` | 0x36f500 | 0x385990 | 4 | `Event/mt_evtMenu.c` |
| `0x6a0a10` | `mt_evtMisc.c` | 0x386ae0 | 0x38d980 | 8 | `Event/mt_evtMisc.c` |
| `0x6a0b00` | `mt_evtLoadSave.c` | 0x38dad0 | 0x3912f0 | 6 | `Event/mt_evtLoadSave.c` |
| `0x6a0c40` | `mt_evtPolygonMovie.c` | 0x394070 | 0x395000 | 5 | `Event/mt_misc.c` |
| `0x6a0f70` | `mt_evtEffect.c` | 0x3964c0 | 0x3964c0 | 1 | `Event/mt_misc.c` |
| `0x6a1040` | `mt_evtCutin.c` | 0x3971a0 | 0x3971a0 | 1 | `Event/mt_evtCutin.c` |
| `0x6a1090` | `mt_evtPMFileReader.c` | 0x397950 | 0x3982d0 | 5 | `Event/mt_evtPMFileReader.c` |
| `0x6a1200` | `mt_evtCustomEvent.c` | 0x3983e0 | 0x39e1b0 | 9 | `Event/mt_evtCustomEvent.c` |
| `0x6a1840` | `mt_evtMessage.c` | 0x39ec70 | 0x39f800 | 5 | `Event/mt_evtMessage.c` |
| `0x6a1900` | `mt_evtCardEffect.c` | 0x3a0e90 | 0x3a0e90 | 1 | `Event/mt_evtMessage.c` |
| `0x6a1a70` | `itfMesManager.c` | 0x3a2150 | 0x3a8650 | 43 | `itfMesManager.c` |
| `0x6a1bf8` | `itfPanel.c` | 0x3a87d0 | 0x3ab2a0 | 7 | `itfMesManager.c` |
| `0x6a2698` | `frTagTable.c` | 0x3ae420 | 0x3aed10 | 3 | `frTagTable.c` |
| `0x6a2730` | `frFont.c` | 0x3af7a0 | 0x3b32d0 | 20 | `frTagTable.c` |
| `0x6a2888` | `frFontEx.c` | 0x3b2c60 | 0x3b32d0 | 4 | `frFontEx.c` |
| `0x6a2898` | `frFontRaster.c` | 0x3b35e0 | 0x3b3f90 | 4 | `frFontRaster.c` |
| `0x6a2a18` | `fmGslCont.c` | 0x3b41a0 | 0x3b4580 | 2 | `fmGslCont.c` |
| `0x6a2ab0` | `resrcManager.c` | 0x3b50d0 | 0x3b50d0 | 1 | `Scene/resrcManager.c` |
| `0x6a2be8` | `mt_scene.c` | 0x3b5e90 | 0x3b7ac0 | 2 | `Scene/mt_scene.c` |
| `0x6a2dd8` | `mt_sceneFunc.c` | 0x3b88c0 | 0x3bbed0 | 3 | `Scene/mt_sceneFunc.c` |
| `0x6a3280` | `comuFunction.c` | 0x3bdbd0 | 0x3bee80 | 10 | `Scene/mt_sceneFunc.c` |
| `0x6a3290` | `comuTimerSequence.c` | 0x3bf720 | 0x3c1ab0 | 3 | `comuTimerSequence.c` |
| `0x6a3318` | `comuSasoi.c` | 0x3c2570 | 0x3c3190 | 5 | `comuSasoi.c` |
| `0x6a3330` | `comuEventExec.c` | 0x3c33c0 | 0x3c33c0 | 1 | `comuEventExec.c` |
| `0x6a3d58` | `comuData.c` | 0x3c4040 | 0x3c4390 | 5 | `comuData.c` |
| `0x6a3de8` | `nmlist.c` | 0x3c4430 | 0x3c4bf0 | 8 | `comuData.c` |
| `0x6a3df8` | `nmSequence.c` | 0x3c5240 | 0x3c5760 | 2 | `nmSequence.c` |
| `0x6a3e08` | `nmCmdList.c` | 0x3c5e20 | 0x3c5f40 | 4 | `nmCmdList.c` |
| `0x6a3e18` | `fclMisc.c` | 0x3c77a0 | 0x3cea50 | 25 | `nmCmdList.c` |
| `0x6a4270` | `fclBankManager.c` | 0x3cf160 | 0x3cfe50 | 5 | `Event/Fcl/fclMisc.c` |
| `0x6a4648` | `fclCombine.c` | 0x3d2740 | 0x3d4cd0 | 3 | `Event/Fcl/fclCombine.c` |
| `0x6a5f70` | `fclCombineMisc.c` | 0x3d5510 | 0x3d8370 | 15 | `Event/Fcl/fclCombineMisc.c` |
| `0x6a6020` | `fclCombineList.c` | 0x3da0c0 | 0x3df220 | 10 | `Event/Fcl/fclCombineList.c` |
| `0x6a6af8` | `fclShop.c` | 0x3e0950 | 0x3ebb90 | 6 | `Event/Fcl/fclCombineList.c` |
| `0x6aede8` | `fclShopMisc.c` | 0x3efff0 | 0x40c9a0 | 34 | `Event/Fcl/fclShopMisc.c` |
| `0x6af950` | `fclDrawSprite.c` | 0x40ec50 | 0x40ec50 | 1 | `Event/Fcl/fclDrawSprite.c` |
| `0x6afbe0` | `fclShopBGManager.c` | 0x410e70 | 0x410e70 | 1 | `Event/Fcl/fclShopBGManager.c` |
| `0x6b2ad0` | `fclCombineEffect.c` | 0x417160 | 0x41bc90 | 5 | `Yajima/y_misc.c` |
| `0x7cdaf0` | `mc.c` | 0x41cc70 | 0x420fe0 | 8 | `mc.c` |
| `0x6b4878` | `y_stparts.c` | 0x43ca30 | 0x43ca30 | 1 | `Yajima/y_misc.c` |

The three header anchors are `nmlist.h` (`0x7bb4d8`, first user `0x3c8400` in
`Event/Fcl/fclMisc.c`) and two copies of `fclCombine.h` (`0x7bb720`, `0x7bb780`, first user
`0x3d3d20` in `Event/Fcl/fclCombine.c`, last user `0x41ae20` in `Yajima/y_misc.c`). They are
`__FILE__` from inline functions in those headers, and the second one is further evidence that the
Fcl shelf and `y_misc.c` are one TU.

The 9 vendored anchors are RenderWare and CRI internal file names (`G3_2D*_Node.c`,
`../../rofs_*.c`, `../../pfs_cvfs.c`); they confirm the vendored units' shape and nothing else:

| literal | source file in `__FILE__` | first user | last user | users | our file |
|---|---|---|---|---|---|
| `0x6b5770` | `G3_2DStroke_Node.c` | 0x46f400 | 0x46f400 | 1 | `rw/rtanim.c` |
| `0x6b58c0` | `G3_2DFont_Node.c` | 0x470200 | 0x470200 | 1 | `rw/rtanim.c` |
| `0x6b5a10` | `G3_2DFill_Node.c` | 0x470e10 | 0x470e10 | 1 | `rw/rtanim.c` |
| `0x7c6fc0` | `../../pfs_cvfs.c` | 0x565730 | 0x565730 | 1 | `cri/cri_adx.c` |
| `0x7c6fe8` | `../../rofs_hn.c` | 0x565c10 | 0x566180 | 7 | `cri/cri_adx.c` |
| `0x7c7068` | `../../rofs_if.c` | 0x566368 | 0x566e98 | 21 | `cri/cri_adx.c` |
| `0x7c72a8` | `../../rofs_mai.c` | 0x567be0 | 0x569ec0 | 22 | `cri/cri_adx.c` |
| `0x7c7608` | `../../rofs_pfs.c` | 0x56a540 | 0x56ab90 | 11 | `cri/cri_adx.c` |
| `0x7c7718` | `../../rofs_dir.c` | 0x56bdc0 | 0x56c5f0 | 2 | `cri/cri_adx.c` |

**`scrComuCommand.c` / `mt_evtMain.c` boundary (measured).** The two rows above give the
first and last *user of each file-name literal*, not the cut between the two units: the retail text between
`0x360d40` and `0x361350` uses neither literal. Three functions at the end of `scrComuCommand.c`
(`evtNodeInsertChildSorted`, `evtNodeDetachChild`, `evtNodeSortChildren`, `0x361140-0x361350`) belong to the `mt_evtMain.c` TU and now
live at its top:

- `evtMenuFrameValueCommit` (`0x3698a0`) keeps its work pointer in `$t0` across `jal evtNodeSortChildren` (`0x369968`). mwcc
  only does that for a callee it has already compiled in the same TU. The function is exact (nd 0) with
  `evtNodeSortChildren` as a same-TU `static` and 17 edit instructions off with a non-static definition.
- `evtNodeInsertChildSorted` is called only from `evtNodeSortChildren` and `evtNodeCreateChild`; `evtNodeDetachChild` only from
  `evtMenuDeleteSelectedChild`; `evtNodeSortChildren` only from `evtMenuFrameValueCommit`; so all three are file-local. Retail also expands
  the unlink of `evtNodeDetachChild` into the sort loop of `evtNodeSortChildren` while keeping the out-of-line copy for
  `evtMenuDeleteSelectedChild`, which needs both in one TU (`evtNodeUnlinkChild` is the shared inline).
- `evtChildNodeCompFlagHolds` stays in `scrComuCommand.c`: it uses the `0x69d550` literal of that unit's pool and is also
  called from battle code (`0x28c4fc`). `evtWorkSetJumpFrame` (called at `0x29c228`, `0x29cd00`) is external too.
  `evtWorkReset` has a single caller (`0x36db80`, which keeps its work in `$s0` and shows no `$t` evidence), so
  it was not moved.


## 3. Per-file structure

Of the 402 files in the report:

| class | files | meaning |
|---|---|---|
| one TU | 299 | no evidence of a second source file inside the file's span (186 of them carry no anchor at all, which is normal for a file with no asserts) |
| several TUs | 28 | a `__FILE__` anchor of a *different* source file has its first user inside this file's span: the file holds text of more than one retail TU |
| part of a larger TU | 69 | the file shares a forced cluster with another file and no anchor separates them: our split cut one retail TU into pieces |
| unity build | 1 | `src/Camp/h_camp.c`, whose text continues into five `_h_camp_*.c` parts |
| unity part | 5 | the `_h_camp_*.c` parts themselves |

By directory:

| directory | unity build | unity part | several TUs | part of a larger TU | one TU | total |
|---|---|---|---|---|---|---|
| `src` | 0 | 0 | 7 | 3 | 17 | 27 |
| `src/Battle` | 0 | 0 | 4 | 0 | 10 | 14 |
| `src/Camp` | 1 | 5 | 0 | 0 | 0 | 6 |
| `src/Event` | 0 | 0 | 4 | 8 | 6 | 18 |
| `src/Graphics` | 0 | 0 | 0 | 2 | 4 | 6 |
| `src/Kernel` | 0 | 0 | 0 | 0 | 6 | 6 |
| `src/Kosaka` | 0 | 0 | 5 | 2 | 16 | 23 |
| `src/Main` | 0 | 0 | 4 | 3 | 68 | 75 |
| `src/Scene` | 0 | 0 | 1 | 0 | 2 | 3 |
| `src/Script` | 0 | 0 | 0 | 0 | 4 | 4 |
| `src/Yajima` | 0 | 0 | 1 | 0 | 1 | 2 |
| `src/cri` | 0 | 0 | 1 | 47 | 103 | 151 |
| `src/lib` | 0 | 0 | 0 | 0 | 13 | 13 |
| `src/rw` | 0 | 0 | 1 | 0 | 48 | 49 |
| `src/sce` | 0 | 0 | 0 | 4 | 1 | 5 |
| **all** | 1 | 5 | 28 | 69 | 299 | 402 |


### Files carrying more than one retail TU

"functions below the foreign anchor" is how far into the file the foreign text starts: `0` means
the file *begins* inside that other source file, so the boundary above it is misplaced too.

| our file | span | funcs | retail source names inside it (first user) | functions below the foreign anchor |
|---|---|---|---|---|
| `Battle/btlBoss.c` | 0x2f7dc0..0x2fed10 | 55 | `btlBossElizabeth.c`@0x2f8eb0 | 9 |
| `Battle/btlEffect.c` | 0x2bb3a0..0x2d09d0 | 452 | `btlAICommand.c`@0x2c2b20 | 171 |
| `Battle/btlSound.c` | 0x2dbb00..0x2e2a60 | 74 | `btlSupport.c`@0x2dbb00 | 0 |
| `Battle/btlTarget.c` | 0x2d0a30..0x2dbac0 | 161 | `btlAIScript.c`@0x2d0a30, `btlEfficacy.c`@0x2d7560 | 0, 91 |
| `Event/Fcl/fclCombineList.c` | 0x3da0c0..0x3e6d70 | 74 | `fclShop.c`@0x3e0950 | 62 |
| `Event/Fcl/fclMisc.c` | 0x3c8400..0x3cfb50 | 91 | `fclBankManager.c`@0x3cf160 | 79 |
| `Event/mt_evtMessage.c` | 0x39ec70..0x3a2090 | 35 | `mt_evtCardEffect.c`@0x3a0e90 | 31 |
| `Event/mt_misc.c` | 0x394070..0x3970d0 | 56 | `mt_evtPolygonMovie.c`@0x394070, `mt_evtEffect.c`@0x3964c0 | 0, 39 |
| `Kosaka/Field/k_fldCamera.c` | 0x1d5a90..0x1d89b0 | 25 | `k_encount.c`@0x1d78c0 | 20 |
| `Kosaka/Field/k_fldFrame.c` | 0x1a8920..0x1b02c0 | 81 | `k_clump.c`@0x1a8920, `k_epl.c`@0x1a9760 | 0, 17 |
| `Kosaka/k_footstep.c` | 0x1d9860..0x1e0510 | 28 | `k_support.c`@0x1d9860 | 0 |
| `Kosaka/k_view.c` | 0x1a3f20..0x1a4600 | 15 | `k_lbox.c`@0x1a3f20 | 0 |
| `Kosaka/k_vpad.c` | 0x1e05b0..0x1ee230 | 89 | `eff_after.c`@0x1e7f90 | 61 |
| `Main/Battle/Panel/bp_tex.c` | 0x21c9f0..0x22c720 | 68 | `bcm_panel.c`@0x21f0c0 | 18 |
| `Main/Battle/Panel/bs_root.c` | 0x266eb0..0x269ca0 | 26 | `bp_persona.c`@0x266eb0, `op_title.c`@0x2673a0 | 0, 10 |
| `Main/OpEd/ed_res.c` | 0x27ac80..0x27b5b0 | 13 | `ed_sr.c`@0x27b0b0 | 6 |
| `Main/OpEd/op_fade.c` | 0x271d70..0x275440 | 42 | `brp_seq.c`@0x272330 | 10 |
| `Scene/mt_sceneFunc.c` | 0x3b88c0..0x3bf610 | 97 | `comuFunction.c`@0x3bdbd0 | 68 |
| `Yajima/y_misc.c` | 0x417160..0x45a3e0 | 349 | `fclCombineEffect.c`@0x417160, `y_stparts.c`@0x43ca30 | 0, 228 |
| `comuData.c` | 0x3c4040..0x3c5220 | 38 | `nmlist.c`@0x3c4430 | 11 |
| `cri/cri_adx.c` | 0x530578..0x5a1d10 | 2635 | `../../pfs_cvfs.c`@0x565730, `../../rofs_hn.c`@0x565c10, `../../rofs_if.c`@0x566368, `../../rofs_mai.c`@0x567be0, `../../rofs_pfs.c`@0x56a540, `../../rofs_dir.c`@0x56bdc0 | 1179, 1191, 1201, 1240, 1285, 1324 |
| `datCalendar.c` | 0x17d830..0x18f0e0 | 159 | `h_permixefc.c`@0x18a9f0 | 113 |
| `frTagTable.c` | 0x3ae420..0x3afa40 | 32 | `frFont.c`@0x3af7a0 | 30 |
| `h_dbprt.c` | 0x103da0..0x106ff0 | 28 | `h_chkmem.c`@0x103da0, `h_chrdsp.c`@0x1059b0 | 0, 19 |
| `h_maestro.c` | 0x10cce0..0x119f10 | 116 | `h_sndcom.c`@0x10cce0, `h_cutin.c`@0x1107d0, `h_perefect2.c`@0x117540, `uttmx.c`@0x10e880 | 0, 29, 101, 18 |
| `itfMesManager.c` | 0x3a2150..0x3ae360 | 215 | `itfPanel.c`@0x3a87d0 | 112 |
| `nmCmdList.c` | 0x3c5e20..0x3c83b0 | 62 | `fclMisc.c`@0x3c77a0 | 45 |
| `rw/rtanim.c` | 0x464850..0x48de50 | 224 | `G3_2DStroke_Node.c`@0x46f400, `G3_2DFont_Node.c`@0x470200, `G3_2DFill_Node.c`@0x470e10 | 107, 109, 111 |


### Multi-file groups forced into one TU

A shared literal (or a chain of them) joins these files into one retail TU. Groups of two or
more files, largest first:

### Multi-file groups forced into one TU by a shared literal

- 48 files: `cri/cri_adx.c`, `cri/libadxe/adx_fsvr.c`, `cri/libadxe/adx_inis.c`, `cri/libadxe/adx_rnap.c`, `cri/libadxe/adx_sjd.c`, `cri/libadxe/adx_stmc.c`, `cri/libadxe/adx_tlk.c`, `cri/libadxe/adx_tlk2.c`, `cri/libadxe/adx_xpnd.c`, `cri/libadxe/dvci.c`, `cri/p4/code1_004f.c`, `cri/p4/gcc_ee_004460f0.c`, `cri/p4/gcc_ee_004c3410.c`, `cri/re4/acssbadx_be298.c`, `cri/re4/adx_bau_callbacks.c`, `cri/re4/adx_cs_8c78.c`, `cri/re4/adx_gc.c`, `cri/re4/adx_rnaa.c`, `cri/re4/adx_sjd.c`, `cri/re4/adx_sjd_dcf0.c`, `cri/re4/adx_sje.c`, `cri/re4/adx_stmc.c`, `cri/re4/adx_tlk.c`, `cri/re4/adx_tlk_52e8.c`, `cri/re4/adx_tlk_6228.c`, `cri/re4/adx_tlk_6388.c`, `cri/re4/adx_tlk_6510.c`, `cri/re4/adx_tlk_6670.c`, `cri/re4/adx_tlk_6710.c`, `cri/re4/adx_tlk_6808.c`, `cri/re4/adx_tlk_6910.c`, `cri/re4/adx_tsvr.c`, `cri/re4/adx_xpnd.c`, `cri/re4/ahx_bsr_forward_9008.c`, `cri/re4/forward_004de168.c`, `cri/re4/mwstm.c`, `cri/re4/sfd_adxt.c`, `cri/re4/sfd_hds.c`, `cri/re4/sfd_mem.c`, `cri/re4/sfd_mps.c`, `cri/re4/sfd_mpv.c`, `cri/re4/sfd_mpv_1a378.c`, `cri/re4/sfd_mpv_1a810.c`, `cri/re4/sfd_mpv_1ac48.c`, `cri/re4/sfd_mpv_1b870.c`, `cri/re4/sj_rbf.c`, `cri/re4/sud_lib.c`, `cri/re4/uty_tmr_callbacks_b190.c`
- 8 files: `Event/Fcl/fclCombine.c`, `Event/Fcl/fclCombineList.c`, `Event/Fcl/fclCombineMisc.c`, `Event/Fcl/fclDrawSprite.c`, `Event/Fcl/fclShop.c`, `Event/Fcl/fclShopBGManager.c`, `Event/Fcl/fclShopMisc.c`, `Yajima/y_misc.c`
- 3 files: `Event/Fcl/fclBankManager.c`, `Event/Fcl/fclMisc.c`, `nmCmdList.c`
- 3 files: `Main/Battle/Data/datPersona.c`, `Main/g_data.c`, `Main/g_data_2.c`
- 3 files: `frFont.c`, `frFontEx.c`, `frTagTable.c`
- 3 files: `sce/iopheap.c`, `sce/loadfile.c`, `sce/sifrpc.c`
- 2 files: `Battle/btlEffect.c`, `Battle/btlTarget.c`
- 2 files: `Kosaka/Field/k_enemy.c`, `Kosaka/Field/k_unit.c`
- 2 files: `libc_core.c`, `sce/libmc2.c`

The two largest are also the two most reliable: `h_camp`'s 0x4f650-byte cluster is the documented
unity build, and the 0x3d2740..0x41bc90 cluster joins the whole `Event/Fcl` shelf and
`Yajima/y_misc.c` — 34.5 KB of text in one TU spread over nine of our files.

### The `g_data` family, as a worked confirmation

Three anchors show the same unit from three angles:

- `g_data.c`'s anchor (`0x5e3098`) has 85 users from `0x16ba00` to `0x17d700`;
- our `src/Main/g_data.c` ends at `0x173040`, `src/Main/Battle/Data/datPersona.c` starts at
  `0x173220`, `src/Main/g_data_2.c` starts at `0x177a90`;
- so one source file (`g_data.c`) covers all three of our files, and `datPersona.c`'s own anchor
  (`0x5e3278`, 43 users, `0x173220`..`0x17ca10`) sits *inside* that span as a second source
  file of the same unit — i.e. `datPersona.c` is a part of the `g_data.c` unit, not a sibling of
  it.

## 4. Priority list: files whose TU structure is wrong

Ranked by how much text is misplaced and how clearly the evidence reads. "starts foreign" means
the file's first function belongs to the previous source file, so the cut above it is too late.

| # | file | evidence | suggested action |
|---|---|---|---|
| 1 | `src/Yajima/y_misc.c` | 349 functions; starts inside `fclCombineEffect.c` (55 functions), then `y_stparts.c` at `0x43ca30`; shares the big Fcl cluster | split three ways: `fclCombineEffect.c`, the `y_*` body, `y_stparts.c`; the Fcl part moves to the Fcl unit |
| 2 | `src/Battle/btlEffect.c` | 452 functions; `btlAICommand.c` at `0x2c2b20` has 62 functions mid-file; shares a cluster with `btlTarget.c` | cut `btlAICommand.c` out; then re-check the `btlEffect`/`btlTarget` cluster — one of the two is a part of the other |
| 3 | `src/Battle/btlTarget.c` | starts inside `btlAIScript.c` (`0x2d0a30`), `btlEfficacy.c` at `0x2d7560` (1 function) | boundary above is 1 function late; `btlEfficacy.c` is a 1-function TU today |
| 4 | `src/h_maestro.c` | 116 functions; four names inside: `h_sndcom.c` (`0x10cce0`, 29 f), `uttmx.c` (`0x10e880`), `h_cutin.c` (`0x1107d0`), `h_perefect2.c` (`0x117540`, 101 f) | four TUs; also the camp evidence says its tail belongs to `h_camp.c` ([tu_split.md §2](tu_split.md#2-the-h_campc-result)) |
| 5 | `src/Kosaka/Field/k_fldFrame.c` | starts inside `k_clump.c`; `k_epl.c` at `0x1a9760` | two cuts; the first function belongs to `k_clump.c` |
| 6 | `src/Main/Battle/Panel/bs_root.c` | 26 functions, *entirely* two other TUs: `bp_persona.c` (7 f from `0x266eb0`), `op_title.c` (10 f from `0x2673a0`) | the file is misnamed and mis-split; `bs_root`'s own text is elsewhere |
| 7 | `src/Main/Battle/Panel/bp_tex.c` | 68 functions; `bcm_panel.c` at `0x21f0c0` has 49 functions | the file is mostly `bcm_panel.c`; find `bp_tex`'s own text |
| 8 | `src/itfMesManager.c` | 215 functions; `itfPanel.c` at `0x3a87d0` has 46 | cut `itfPanel.c` out |
| 9 | `src/Event/mt_misc.c` | starts inside `mt_evtPolygonMovie.c` (9 f), `mt_evtEffect.c` at `0x3964c0`; shares a cluster with `mt_evtCutin.c` | three units; boundary above is late |
| 10 | `src/Main/OpEd/op_fade.c` | `brp_seq.c` at `0x272330` has 31 functions | cut `brp_seq.c` out |
| 11 | `src/Kosaka/k_vpad.c` | `eff_after.c` at `0x1e7f90` has 14 functions | cut `eff_after.c` out |
| 12 | `src/Scene/mt_sceneFunc.c` | `comuFunction.c` at `0x3bdbd0` has 22 functions | cut `comuFunction.c` out |
| 13 | `src/nmCmdList.c` | `fclMisc.c` at `0x3c77a0` has 17 functions | cut, and re-test the `fclMisc`/`fclBankManager` group |
| 14 | `src/Event/Fcl/fclCombineList.c` | `fclShop.c` at `0x3e0950` has 12 functions | tail belongs to `fclShop.c` |
| 15 | `src/Event/Fcl/fclMisc.c` | `fclBankManager.c` at `0x3cf160` has 12 functions | tail belongs to `fclBankManager.c` |
| 16 | `src/comuData.c` | `nmlist.c` at `0x3c4430` has 11 functions | cut `nmlist.c` out |
| 17 | `src/h_dbprt.c` | starts inside `h_chkmem.c`, `h_chrdsp.c` at `0x1059b0` (19 f) | two cuts; likely three TUs |
| 18 | `src/Kosaka/Field/k_fldCamera.c` | `k_encount.c` at `0x1d78c0` (1 function) | 1-function TU at the tail |
| 19 | `src/Main/OpEd/ed_res.c` | `ed_sr.c` at `0x27b0b0` (6 functions) | tail belongs to `ed_sr.c` |
| 20 | `src/frTagTable.c` | 32 functions; `frFont.c`'s anchor lands inside it at `0x3af7a0` | its tail is `frFont.c`'s start; `frFont.c` and `frFontEx.c` are one TU |
| 21 | `src/datCalendar.c` | `h_permixefc.c` at `0x18a9f0` (1 function) | 1-function TU inside a 159-function file |
| 22 | `src/Event/mt_evtMessage.c` | `mt_evtCardEffect.c` at `0x3a0e90` (1 function) | 1-function TU at the tail |
| 23 | `src/Battle/btlBoss.c` | `btlBossElizabeth.c` at `0x2f8eb0` (1 function) | 1-function TU inside the file |
| 24 | `src/Battle/btlSound.c`, `src/Kosaka/k_footstep.c`, `src/Kosaka/k_view.c` | each starts exactly at a foreign anchor (`btlSupport.c`, `k_support.c`, `k_lbox.c`) with 1 function below | the cut above the file is one function late; the first function belongs to the previous unit |
| 25 | `src/sce/iopheap.c` + `loadfile.c` + `sifrpc.c`, `src/libc_core.c` + `src/sce/libmc2.c` | shared clusters, no anchor between them | these are pieces of one SDK TU each, not separate units |
| — | `src/cri/cri_adx.c`, `src/rw/rtanim.c` | vendored: `../../rofs_*.c` and `G3_2D*_Node.c` anchors, and CRI's mergeable string section | expected; leave to the vendored units |

Anything not listed is either one TU by the evidence, or has no anchor and no shared literal —
which means "no evidence of a second source file", not "proven to be one TU". A file in
`src/Main` with 68 of its 75 files in that class is the normal case: most files have no asserts
and their pool is sparse.

## 4a. Corrections landed (this census's first pass)

The ten cheap single-cut corrections from §4 have been done: each mis-housed block now lives in a
file named by its `__FILE__` anchor, and `tools/tu_census.py` reports every one of them as
`one TU`. Nothing was retyped, so all statuses are unchanged (14,055 markers before and after)
and the image still checksums to retail.

| new unit | functions moved | from | evidence |
|---|---|---|---|
| `src/Battle/btlSupport.c` | 74 (whole file) | `btlSound.c` | `btlSupport.c`@`0x2dbb00`, the file's first function; no `btlSound.c` literal exists |
| `src/Kosaka/k_lbox.c` | 15 (whole file) | `k_view.c` | `k_lbox.c`@`0x1a3f20`, the file's first function |
| `src/Kosaka/k_support.c` | 28 (whole file) | `k_footstep.c` | `k_support.c`@`0x1d9860`, the file's first function |
| `src/Event/mt_evtCardEffect.c` | 4 | `mt_evtMessage.c` | `mt_evtCardEffect.c`@`0x3a0e90`..`0x3a2090`, up to `itfMesManager.c` |
| `src/Kosaka/Field/k_encount.c` | 5 | `k_fldCamera.c` | `k_encount.c`@`0x1d78c0`..`0x1d89b0`, up to `k_battle.c` |
| `src/Main/OpEd/ed_sr.c` | 7 | `ed_res.c` | `ed_sr.c`@`0x27b0b0`..`0x27b5b0`, up to `bp_select.c` (both halves link as C) |
| `src/Battle/btlBossElizabeth.c` | 46 | `btlBoss.c` | `btlBossElizabeth.c`@`0x2f8eb0`..`0x2fed10`, up to `datUnit.c` |
| `src/h_permixefc.c` | 46 | `datCalendar.c` | `h_permixefc.c`@`0x18a9f0`..`0x18f0e0` |
| `src/Battle/btlEfficacy.c` | 70 | `btlTarget.c` | `btlEfficacy.c`@`0x2d7560`..`0x2dbac0`, up to `btlSupport.c` |
| `src/Yajima/y_stparts.c` | 121 | `y_misc.c` | `y_stparts.c`@`0x43ca30`..`0x45a3e0`, the tail of the Yajima range |

Two practical notes from the moves: a split unit needs the declarations its holder gave it
implicitly (a `u16` callee declared without a prototype narrowed nothing until the declaration
was copied, which cost one function its match — `btlEfficacyGetResultIndexOnCharm`), and `#pragma push`/`pop` pairs
that straddle the cut leave orphaned `pop`s in both halves. Splitting with "both files keep all
non-function text, and lose the other half's function bodies" handles the declarations; the
pragmas need a lint pass (`tools/decomp_lint.py` P001-P003).

After the corrections the census reads: **314 one TU**, **20 several TUs** (from 28), 69 parts of
a larger TU, 1 unity build with 5 parts.

### Second pass: `bs_root.c`, `bp_tex.c`, `btlEffect.c`, and the `uttmx` part model

- **`bs_root.c` was wholly two other units** and is gone: `bp_persona.c` (10 functions,
  `0x266eb0`..`0x267370`) and `op_title.c` (16, `0x2673a0`..`0x269ca0`). Both verify as one TU;
  `bp_persona.c` links as C (9 functions) with its range unchanged at the block edges.
- **`bp_tex.c` was mostly `bcm_panel.c`**: 50 functions moved to
  `src/Main/Battle/Panel/bcm_panel.c` (`0x21f0c0`..`0x22c720`), leaving 18 in `bp_tex.c`
  (`0x21c9f0`..`0x21ec40`). Both verify as one TU. Note `src/Main/Battle/Cmd/bcm_panel.c` is a
  dead stub (declarations only, no markers) from an earlier session; it shares the name and wants
  deleting.
- **`btlEffect.c`'s mid-file `btlAICommand.c`** (281 functions, `0x2c2b20`..`0x2d09d0`) is its own
  file now, leaving 171 in `btlEffect.c`. The census then reports `btlAICommand.c` as *part of a
  larger TU* with `btlTarget.c` (the `0x2c70d0`..`0x2d1660` cluster), so the next cut there pairs
  the two.
- **`uttmx.c` + `h_cutin.c` are one unity unit**, as the shared literal said: the nine types both
  halves declared (`MaestroRuntimeResource`, `MaestroResourceWork`, `MaestroRenderNode`,
  `HSfdImage/DecodeSlot/QueueEntry/CueEntry/DmaDescriptor`, `EeThreadStatus`) now live once in
  `include/h_uttmx_types.h`, and `h_cutin.c` is a part of `uttmx.c`
  (`#include "../src/h_cutin.c"` at the end of the unit). The census reports `uttmx.c` as a unity
  build with two anchors and `h_cutin.c` as its part; the unit verifies all 83 functions with no
  status change.

Post-pass census: **321 one TU**, 16 several TUs, 70 parts of a larger TU, 2 unity builds with 6
parts.

### Third pass: the multi-file groups

- The dead `src/Main/Battle/Cmd/bcm_panel.c` stub (declarations only, no markers) is deleted; the
  real unit is `src/Main/Battle/Panel/bcm_panel.c`.
- **`k_enemy.c` is now a part of `k_unit.c`**: the two files share a literal, so they are one TU.
  The part keeps its two functions and loses the declarations the unit already has (112 externs,
  the four `FldUnit_*` static helpers, `sFldUnitsEcCount` and the `FldUnitNode` typedef); the unit
  gained `k_enemy.h` and `temporary.h` at the top so its prototypes precede every use. The unit
  verifies all 60 functions with no status change and stays a link candidate (169 units, 3,776
  functions from C in the plan).
- **`mt_misc.c` + `mt_evtCutin.c`, `frTagTable`/`frFont`/`frFontEx` and
  `btlAICommand.c` + `btlTarget.c` were attempted and reverted.** The blocker is the same in all
  three: the two files declare the same symbols with *different types*
  (`func_00318b00` as `RwRGBA*` in `k_unit.c` and `void*` in `k_enemy.c`; `FUN_00397500` and
  friends as `int`-parameter prototypes in `mt_misc.c` and typed `EvtCutinWork*` prototypes in
  `mt_evtCutin.c`). A part model needs one prototype per symbol, and choosing one changes the
  codegen of the other side, so each group needs its own per-call-shape measurement before it can
  merge — the same problem as `docs/tu_split.md` §4 ("a block-scope extern per call shape").
  The working sequence, once those prototypes are reconciled, is scripted:
  `build/partify.py UNIT PART...` (hoists the part's includes, appends the `#include`, drops the
  part's duplicate declarations) then `build/dedup_loop.py UNIT PART` (compiles and deletes the
  part's remaining prototypes that the unit already declares, refusing to touch a line whose next
  line opens a body).

Census after the pass: **323 one TU**, 16 several TUs, 68 parts of a larger TU, 2 unity builds with
6 parts.

### Fourth pass: `op_fade.c` / `brp_seq.c`

`src/Main/OpEd/op_fade.c` carried `#line 1 "brp_seq.c"` because it held a second source file whose
`K_ASSERT` strings had to read `brp_seq.c`. The file is now split at the anchor (`0x272330`):
`op_fade.c` keeps 10 functions (`0x271d70`..`0x2722e0`) and `brp_seq.c` has 32
(`0x272330`..`0x2753c0`), the `#line` is gone from both and the declarations each half no longer
uses are pruned. No `#line` remains anywhere under `src/`.

The `__FILE__` question is settled empirically: compiling a probe with `-c build\probe_file.c`
puts the literal **`probe_file.c`** in the object, so mwcc reports the *basename* and a file that
has its own name needs no `#line` for its asserts. Census: both files are one TU each; the unit
count is 419 and the image still checksums to retail.

### Fifth pass: the two big groups (blocked, with the numbers)

Both big groups were attempted and reverted. The blocker is not the part model itself but the
number of *shared definitions*, and it is worth recording exactly what is shared so the next
attempt starts with the list instead of discovering it.

**`g_data.c` + `datPersona.c` + `g_data_2.c`** (354 functions, one retail TU, anchors `g_data.c`
and `datPersona.c`). The three files define the same 15 symbols:

- static tables: `sPlayerExpThreshold`, `academicLevelThreshold`, `charmLevelThreshold`,
  `courageLevelThreshold`, `physicalConditionsString` — all three files carry an identical copy,
  so two of them must go and the survivor must be the *first* file's (retail has one copy at
  `0x5dc110`.. and one `005e3068`.. block);
- types: `CampBridgeBlendWork`, `CampBridgePersonaDispWork`, `CampBridgeScreenWork`, plus
  `CampHelpPaths` between `datPersona.c` and `g_data_2.c`.

The compiler-driven dedupe (`build/dedup_parts.py`) removes them one pass at a time, but it also
matches struct *fields* (`s16 natural;` inside a duplicated `DatPersonaStat`), so it needs to
delete whole blocks by tag and never a field line. That is the specific fix the next attempt needs;
the 15 symbols above are the target list.

**The Fcl shelf + `y_misc.c` head** (nine files: `fclCombine`, `fclCombineMisc`, `fclCombineList`,
`fclShop` (still inside `fclCombineList.c`'s tail), `fclShopMisc`, `fclDrawSprite`,
`fclShopBGManager`, and `fclCombineEffect` inside `y_misc.c`, all joined by the
`0x3d2740`..`0x41bc90` cluster). Not started: it needs `fclShop` cut out of `fclCombineList.c`
first, then seven partifications in address order, each with its own shared-declaration pass. At
roughly 15-20 minutes per file with the current tooling that is a full session on its own.

### Nineteenth pass: `btlFadeUpdate` (`0x2fed10`) joins `btlFade.c`

`FUN_002fed10`, the battle encounter fade's task update (`btlFadeUpdate`, handed to `kwlnTaskCreate`
by `btlFadeCreateTask` at `0x2ff2a4`), sat at the tail of `src/Battle/btlBossElizabeth.c` as an
assembly-only function while `src/Battle/btlFade.c` already held `0x2ff260`..`0x2ff330`. It is now
defined at the top of `btlFade.c`, in address order, and recovered as C (`tools/verify.py`: `MATCH`,
nd 0). `btlBossElizabeth.c` now ends at `0x2fe780`; its remaining 45 statuses, `btlBoss.c`'s nine and the six
older `btlFade.c` rows are unchanged, the image checksums to retail, and `tools/link_report.py` still shows 26
demotions (8,829 functions from C, one more than before).

Evidence that the update and `btlFadeCreateTask` are one unit (all from `asm/code1.s`):

- **One object only this code can name.** `sBtlFadeWork` (8 bytes, `0x7ce508`, gp offsets `-0x47e8`..
  `-0x47e1`) is touched by exactly five functions: `btlFadeCreateTask`, `btlFadeStart`,
  `btlFadeStartImmediate`, `btlFadeIsActive` and `0x2fed10` (state byte at `-0x47e8`, timer `-0x47e6`,
  delay `-0x47e4`); there is no `lui`/`addiu` reference and no other gp-relative reference to
  `0x7ce508..0x7ce50f`, so it is not a global another unit uses. The update also reaches the same object
  through `task->workData` (`state`, `fadeType`), which is the pointer `btlFadeCreateTask` passes in.
- **A table in the unit's own pool.** The seven render-state ids the update saves and restores
  (`14,12,7,20,9,6,8` = fog, vertex alpha, shade mode, cull mode, texture filter, z test, z write) are
  a `static const` array at `0x69aa50`, read only by the update (`0x2fed44`, `0x2ff1c4`). It sits directly
  after `"battle_encount_fade"` (`0x69aa30`, used only by `btlFadeCreateTask`) and ends at `0x69aa6c`,
  where the next unit's pool starts (`"datUnit.c"` at `0x69aa70`). It is a static initialiser first
  used by an earlier function than the literal in front of it, the pattern the first-use rule
  (section 1) says is not a boundary.
- **Contiguous text.** `0x2fed10` ends with the `jr $ra` at `0x2ff258` and its delay slot at `0x2ff25c`;
  `btlFadeCreateTask` starts at `0x2ff260`.

What the evidence does not prove: where the unit *starts*. The fade source starts at or before `0x2fed10`.
`0x2fe0b0` (full-screen texture quad) and `0x2fe780` (fade fan) are called only from the update (four and
one `jal` sites, no function-pointer reference, no literal of their own, and the update is their only
caller), which fits fade-only helpers; but nothing ties them to the fade unit rather than to
`btlBossElizabeth.c`'s, so they stay in `btlBossElizabeth.c` (still `MATCH`, now taking the same
`const RwRGBA*` colour as the fan) and `btlFade.c` declares both. The boss and fade units could also be
one translation unit: the `__FILE__` anchor `btlBossElizabeth.c` (`0x69a4b0`, first user `0x2f8eb0`)
only says that source starts at or before `0x2f8eb0`, string pools of this region are 16-aligned
with no padding at a unit boundary, and no literal is shared across `0x2fed10`. The split between the two
files is therefore a convention, not a proven boundary.

### Eighteenth pass: the pipeline is fixed; the unit stops at call-site ABI types

The Fcl unity build now runs the whole pipeline (`build/partify.py`, `build/hoist_includes.py`,
`tools/protos.py`) without a single declaration error in the block, and the compiler's first
non-warning error is a real type question, not a mangled declaration. Three kinds of problem were
fixed on the way, and each has a test or a verified status list:

- **Same-named records.** `fclShop.h` and `fclShopTypes.h` both typedef `FclShopItem` and
  `FclShopListWork`, with *different layouts*, and each file's functions match with its own
  layout: `fclShop.c`'s item record is the flags word followed by the item (`id` at `0x04`,
  `flags2` at `0x08`, `count` at `0x0e`), while `fclShopTypes.h`'s is the item database record
  (`id`/`slot`/`attrs`/`kind`/`effect`/`price`/`stat[5]`). They are two different retail records
  that our naming conflated, so `fclShop.h` now calls them `FclShopListRow` and
  `FclShopListNodeWork` (fclShop.c: 101 MATCH / 6 NONMATCHING before and after). The same
  happens with `FclShopMenu`: `fclShop.h`'s is the kind 1 node's object (`0x0c` bytes +
  `NmContext*`), `fclShopMisc.c`'s is `0x14` bytes + `FclShopMenuData*`, now `FclShopStatusMenu`
  (fclShopMisc.c: 185 MATCH / 88 NONMATCHING before and after).
- **`tools/protos.py`** (five bugs, `tests/test_protos.py` now 7 tests): a `typedef struct X {...} X;`
  is one *block* item, so the duplicate-typedef pass and the hoist missed every struct type;
  `item_keys()` covers tags and body typedefs; a type the block names but a part defines is hoisted
  with its body in dependency order (a forward declaration never satisfies a by-value use, and a
  definition carrying the typedef name subsumes the forward declaration); a function definition is
  not a typedef candidate (its body's local `struct _m2c_stack_...` is not a unit type); the hoisted
  text is normalised to the unit's line ending (the CRLF and LF copies of one 1662-line m2c stack
  struct were both hoisted); and dropping prototypes and hoisting typedefs now happens in one
  pass, because the second write used stale offsets and cut a prototype down to `5b00(...)` - which
  is the `undefined identifier 'param_8'` cascade the seventeenth pass was chasing.
- **The unit's own stray prototypes** below the block (`/* FUSION_PROTOS */` in `fclMisc.c`) are
  dropped like a part's; they carried the P4/m2c signatures and reported "redeclared" against the
  canonical block.

What stops it now is one class, measured with the analysis compile (`-DNON_MATCHING`): **2539
errors, nearly all call sites whose argument types disagree with the definition the block now
declares**. The offenders with more than a handful of sites are `FUN_003c5470` (95, every caller
passes `NmNode*` where the definition says `int task`), `FUN_003e0c20` (57), `sprintf` (35, a
`u32*` or `int*` where the format is), `FUN_003d9820` (17), `FUN_003c9d00` (12), `FUN_003e0680`
(12), `FUN_003c6f50` (6). Retyping one definition fixes all of its call sites at once, and only
then does each function it belongs to need re-verification.

Related: the 70 self-aliasing call-cast macros left in `fclMisc.c` (and 1 in `fclBankManager.c`)
must go for the unity TU - in one unit they rewrite the later *declarations* as well as the calls.
Deleting them on their own does not land, because the call sites they steered then meet the real
prototype (`psModelSetPersona(param_1, ...)` passes a `u64` where the definition takes `KwlnTask*`), so
the macro removal and the call-site typing are one change.

**Landed separately, per callee, on the separate-file build** (each verified against the pre-change
baseline with zero status change):

- `FUN_003c5470`: `void* FUN_003c5470(NmNode* node)` (the definition in `nmSequence.c` and
  `include/nmList.h` already said so; the Fcl files carried `int(int task)`, `int()` and `void*()`).
  The six MATCH node callbacks that called the node `s32 trackId` / `u32 nodeHandle`
  (`fclCombine003d2710`, `fclCombine003d2dd0`, `fclShopLoadNodeDestroy`, `fclShopTalkNodeDestroy`, `fclShopMoneyNodeDestroy`,
  `fclShopSubtitleNodeDestroy`, plus `fclShopMoneyNodeUpdate`, `fclShopSubtitleNodeUpdate`, `fclShopBookRegistNodeUpdate`) are retyped; the
  NON_MATCHING m2c bodies cast where they kept an integer.
- `FUN_003e0c20`: the definition (`fclCombineList.c`) takes a work pointer; 50 integer call sites in
  `fclShop.c`/`fclShopMisc.c` pass the pointer they hold.
- `sprintf`: 98 format arguments were a bare address or `&gp0x...` where the global is declared
  `u32`. Retyping those globals as `const char[]` is *worse*, measured: it moved 7 MATCH functions
  off (`FUN_003f5830`, `FUN_00406aa0`, `fclShopSellNodeUpdate`, `fclShopTradeNodeUpdate`, `fclShopQuestNodeUpdate`,
  `fclShopQuestCancelNodeUpdate`, `fclShopMoneyNodeDraw`; nd 144..341), so the declaration stays and only the argument is
  typed.
- the 71 self-aliasing call-cast macros are gone (`#define NAME(...) ((cast)NAME)(__VA_ARGS__)`
  plus its `#undef`), and **no callee drifted**: 71 ABI casts could be removed with zero status
  change, one call site needed the `KwlnTask*` it really passes (`psModelSetPersona`).

**The unity retry on top of those** (a work branch) compiles further but not through: 2325
errors (2539 before), and the class changed again. What is left is *shared declarations of
functions the unit does not define*: `FUN_003c5460` is `s32 (...)` in `fclMisc.c`'s own preamble,
`void*()` in `fclBankManager.c` and `void*(NmContext*)` in `nmList.h`, and the first redeclaration
is followed by a parser desync ("illegal function definition" at every following prototype, then
`undefined identifier 'var_5'` inside the m2c body of `FUN_003d06d0`). Fixing one of the three
declarations made it worse (2464), so this family has to be unified in one step: the parts that
declare nm-list/nm-sequence functions locally should take `nmList.h` and drop their copies. The
other measured offenders are unchanged: `FUN_003d9820` (17), `FUN_003c9d00` (12),
`FUN_003e0680` (9), `FUN_003c6f50` (6), and `DAT_007ce680` (`int` vs `FclBankManager*`, the W419
case that is expected to demote `FUN_003cf960`).

**The strict-prototype rows, per callee** (ds-test's `proto_strict.txt`; each committed with a
per-file verify and no status change unless noted):

- `FUN_003c5220` - retail is `addiu sp,-0x10 / sd ra / jal 0x3c45f0` with **a0 untouched**, and the
  MATCH Fcl callers load `DAT_007ce684` into a0 first, so the parameter is real and forwarded.
  `nmList.h` and `comuData.c` now say `void FUN_003c5220(NmContext* ctx)` and the body is
  `nmListDestroyContext(ctx)`; four Fcl call sites pass the context.
- `FUN_003c6c50` / `003c6c80` / `003c6f50` - `nmCmdList.h`'s `u32/void(NmContext*)`; the four Fcl
  files' `s32(s32)`/`void(s32)`/`s32()` copies are replaced and the call sites cast the context they
  hold.
- `nmListRemoveAndFreeNode` / `003c4de0` / `003c4df0` / `003c4e60` - `nmList.h`'s shapes. `fclCombineList.c`'s
  two-argument `FUN_003c4df0` calls were missing the context: retail is `lw a0,0x14(s0) /
  addiu a1,a0,4 / addiu a2,zero,-1`, so the call passes `(NmContext*)list, (NmList*)&list->links,
  index`.
- `kwlnTaskGetWorkData`, `memcpy`, `FUN_00316f70`, `FUN_003174e0` - the local `()` copies now match
  `kwlnTask.h`, `rw/std/string.h` and `y_misc_callees.h`; the one m2c body that tested
  `*(u32*)(iVar9+0x18)` and passed nothing now passes it.
- `fclDrawPackSprite` - `fclCombineEffect.c` and `y_stparts.c` declared it with four parameters and never
  called it (declarations deleted). `y_misc.c`'s `FUN_0041c140` is the only four-argument caller and
  retail leaves **a4/a5 untouched** at that call, so the four-argument view stays with a comment;
  passing two zeroes moved it from MATCH to nd87/obj124 against a 64-byte window, measured and
  reverted.
- `fclDrawNumber` in `g_data.c` - declaration without a call, removed.
- `FUN_003b32d0` from `h_camp` - **done**: the nine calls in `_h_camp_system.c` now use the MATCH
  definition's order `(s32 x, s32 y, f32 scale, ...)`. On the EE EABI the float travels in `f12`
  whatever its position among the integers, so the physical registers are unchanged (`a0`, `a1`,
  `f12`); `h_camp.c`'s `(f32 first, ...)` declaration is replaced by the real prototype. Verified on
  the `h_camp` unit: 160 MATCH / 121 NONMATCHING before and after, 0 status changes (the two
  NONMATCHING bodies holding the calls shift nd by +29/+15).
- `fclDrawPackSprite` at `y_misc.c` - **the unprototyped call is what reproduces retail.** Retail sets
  a0-a3 and leaves a4/a5 untouched, which is exactly what a call to the six-parameter definition
  *without* a prototype produces (default promotion keeps the fourth argument a word, so the raw
  float bits of `YFloatPair` travel in a3). With `void fclDrawPackSprite();` and the word view of the
  pair, `FUN_0041c140` is MATCH nd0, object 64 / window 64. The narrower four-parameter TU-local
  prototype (banned in a MATCH) is gone; `FUN_0041c140`'s own third parameter is `u8`, which is
  where retail's `andi a2,a2,0xff` comes from. Measured: passing the float itself promotes to double
  (nd98/obj120), and the narrow `(u32,u32,u8,u32)` prototype was only matching because it supplied
  that `andi`.
- `DAT_007ce680` - one typed `FclBankManager*` (fclBankManager.c). The unused `extern s32
  DAT_007ce680;` in fclMisc.c/fclCombine.c and the `#pragma alias DAT_007ce680_y2` + `extern u32
  DAT_007ce680_y2` view are gone; its eight uses (all in NONMATCHING fclBankManagerAllocBank/FUN_003CF960/
  fclBankManagerUpdateSlots) go through the typed `gFclBankManager` singleton at the same address, with
  `table->slots` for the `0x24 + 4` addresses and `&->nodes` for the `0x04` list. The W419 drift is
  inside NONMATCHING bodies, so nothing demotes.


**The five remaining callees, typed standalone** (each verified status-neutral, one commit each):

- `FUN_003d9820` - `void (Fcm982Root*, u32, u32)`; the forward typedef of `Fcm982Root` and the
  prototype moved to `fclCombineTypes.h` (fclCombineMisc.c's local copies dropped), fclShopMisc.c
  includes it and its 21 call sites pass `(Fcm982Root *)`.
- `FUN_003c9d00` - `void (KwlnTask*, u32)`; `fclMiscTypes.h` already forward-declares `KwlnTask`, so
  the prototype lives there and the four calling files include it; fclCombineList.c's
  `(FclListUi*, s32)` copy is gone and the 16 call sites pass `(KwlnTask *)`.
- `FUN_003c6c50` / `FUN_003c6f50` - `u32/void (NmContext*)`; fclShop.c and fclShopMisc.c had no
  declaration at all. Taking `nmCmdList.h` pulls ~50 prototypes that conflict with these files'
  local ones (measured: 218 errors), so they declare the two prototypes with the header's exact text
  and cast their 20 call sites.
- `FUN_003e0680` - the definition (MATCH) is `void (FclPanelStream*, code, void*)` where `code` is a
  *function* type (`int code(...)`, adjusted to `int (*)(...)`), and retail calls it with a bare
  `jalr` - so `code*` plus `(*callback)(...)` was an equivalent spelling, not the truth.
  `fclCombineTypes.h` now carries `typedef struct FclPanelStream FclPanelStream;`, a
  `FclResultCallback` typedef (`int (*)(...)`, because the files' local `code` typedefs disagree with
  `int (*)()` and mwcc rejects the mix) and the prototype; the four local prototypes are gone.

**Declaration campaign finished** (a work branch): `H_Dbprt_FmtLog` (FUN_001052b0), `DAT_007ce420` as
the one 0x0e-byte `FclPersonaDefinition` record (its union byte 2 carries the four names the code
uses), `DAT_007ce4e4` and `FclGlyphSet` moved to `fclCombineTypes.h` and declared as the pointer slot
they are, and `piGpffffb98c` folded into the typed `iGpffffb98c` (same gp slot, 0x007ce67c). The
redeclaration count that this campaign started with was 613; it is now **0**.

What the Fcl unity retry reports (a work branch, 331 errors) is body-level call typing, **not** a
part problem and - measured properly - not the unit's own text either. mwcc prints its `File:`
header once and then translation-unit line numbers, and the pipeline moves text, so the reliable
attribution is the *source line*: `build/fcl/attribute.py` matches each diagnostic's line verbatim
in the Fcl sources and gives `fclShop` **116**, `fclShopMisc` 83, `fclCombine` 44, `fclCombineList`
26, `fclBankManager` 11, `fclCombineMisc` 5, `fclDrawSprite` 2, `fclShopBGManager` 2, and 41 that
are warning-block artefacts or lines that no longer exist verbatim. (The earlier "261 in the unit"
figure came from `build/fcl/maperr.py` assuming TU-global line numbers when it could not map one -
that mapper is only correct for the part ranges and must not be trusted for attribution.) All of them are m2c call sites whose
argument types disagree with the canonical prototypes the block now makes visible - e.g.
`fclMiscPruneLists((int *)uGpffffb98c)`, `fclMiscCloseHandle(&request->handle)`,
`memset(param_1,0,0x54)`, `nmListAllocContext(0,0,0,0)` - because in a single-file build those files see
m2c declarations instead of the real prototypes.

**`fclDrawPackSprite` is not a contradiction** (confirmed on the EABI): a float parameter travels in
`$f12` whatever its position among the integers, so `(f32, s32, s32, ...)` and
`(s32 x, s32 y, f32 depth, ...)` are the same ABI. The definition's order is the truth; the 18 calls
in fclBankManager.c/fclCombine.c/fclMisc.c/fclDrawSprite.c are reordered to `(x, y, depth, ...)` and
their integer depth literals became `0.0f`, with every file's statuses unchanged - the same
treatment an earlier batch and ds4 gave h_permixefcStartTransition and FUN_00284200. `FUN_003dfeb0`'s twelve fclShopMisc
calls cast their work pointers to the `FclList*` its definition takes.

**Call-site typing started** (each a typed declaration rather than per-call casts, all
status-neutral): `fclMiscCloseHandle`/`fclMiscHandleState`/`fclMiscReleaseHandle` take
`FclAssistHandle*` (their bodies already cast to it, and `FclMiscRequest.handle` is that record by
value, so `&request->handle` fits without a cast); `fclMiscPruneLists` takes the typed manager slot
`iGpffffb98c`; and `uGpffffb998` is `NmContext*` in fclShop.c (47 uses) and fclCombineList.c (one
`s32` callee casts). The unity went 340 -> 331.

**How to work the rest** (measured this session): each site is an m2c call whose argument is a
pointer held as `u32` (`fclRowMenuDestroy(work->unk_08)` where the callee takes `FclRowMenu*`,
`FUN_003d2c10((u32)puVar1)` where it takes `FclCombineOwner*`). The productive units are *families*:
one typed struct field or one local (`FclShopWork.unk_08/unk_0c/unk_10`, the `u32 *puVar1` owner
local) fixes six to fifteen sites at once, while a per-call cast fixes one. `build/fcl/cast_sites.py`
lists the sites with the target type the compiler asks for, but its caret placement is only a hint:
about a third of the carets sit on a whole statement (return-type mismatches, the callee's decision)
and must be skipped by hand.

Two of these are worth doing first because they are single declarations, not call sites:
`uGpffffb98c` (declared `u32`, used as the manager slot the typed `iGpffffb98c` already names) and
`fclMiscCloseHandle`'s `unsigned int *` argument (the file stores `FclAssistHandle` pointers in
`u32` locals). `build/fcl/autocast.py` maps every conversion diagnostic to `(file, line, column,
target type)` and can insert the cast - it is a *hint generator*: a third of the carets sit on a
whole statement (a return-type mismatch), where a cast is not the fix.

**Field and local families landed on a work branch** (unity a work branch re-measured each time
with `build/fcl/pipeline.sh` + `build/fcl/unity.py` + `build/fcl/attribute.py`; the parts are
restored from git after every measurement): **331 -> 318 -> 310**. Three status-neutral changes:

- the shop context has one name. `fclShop.c` defined `NmContext *uGpffffb998` and also declared
  `extern u32 DAT_007ce688`, the same slot (`0x007ce688`, both in `config/symbols_recovered.txt`);
  the 77 uses now read the typed name, which fixes the thirteen `FUN_003c5240(ctx, ...)` sites
  (fclShop 116 -> 102 errors).
- `FclShopEffect.unk_08` and `FclShopMain.unk_84` are `KwlnTask*` (the same word is already cast to
  `KwlnTask*` where `FUN_003c9d00` gets it); five `psStatusSetLabelMode/9e30/9f10/9f60/9fb0` arguments lose
  their conversion. `FclShopEffect.unk_0c` stays a word: its only writer is `psModelCreateTask`'s value
  and that MATCH definition is `void (u32)`, so the C-level value is not a typed pointer -
  `kwlnTaskDestroyWithHierarchy(effect->unk_0c)` is still an error, and the same `void` definition
  makes `FUN_003c9fb0(effect->task, 8, 8)` an arity error against its one-parameter prototype.
- `fclCombine.c`'s two `sprintf` buffers are `char` arrays, not `u8` (fclCombine 44 -> 36).

What the take-down says about the next family: the largest block is **one object with several
views**, and no single field retype fixes it. `FclShopListOwner` is byte-for-byte `NmContext`
(`0x04` list head, `0x0c` cursor, `0x10` count, `0x24` manager) and `FclShopContainer` is
`NmManager` (`0x00`, `0x04`, `0x08`, `0x1c`, `0x20`, `0x2c`, `0x44`), so the 28
`FclShopListOwner* -> int` sites in `fclShopMisc.c` and the 24 `u32 -> FclShopListOwner*` sites in
`fclShop.c` are the *same* mismatch in two directions. Fixing them means picking one type per
object (`NmContext`/`NmManager`) and giving the ~159 `FclShopListOwner *` parameters of
fclShopMisc.c a view local (`FclShopListOwner *owner = (FclShopListOwner *)ctx;`, the idiom
`fclShopMiscBgManagerCreate` already uses) - a unit-wide rename, not a field. Same shape: `FclShopUiWork.result`
(5 sites in `fclShopBookRegistNodeUpdate` want `KwlnTask*`, the 8 `FUN_003dfeb0` sites in fclShopMisc want
`FclPanelStream*`). Independent and still unexplained: the 37 `undefined identifier 'stack'`
lines (no source line matches; they follow the same body in the TU) and the `iVar16/iVar17/iVar19`
parse desync in `fclCombineList.c` (20 lines, `expression syntax error` at the declarations), which
may be a `FclShopStack`-style type the block does not carry - `undefined identifier 'FclShopStack'`
is in the same block.

**The unification landed** (a work branch, status- and nd-neutral): `FclShopListOwner` is now
`typedef NmContext` and `FclShopContainer` is `typedef NmManager` in `fclShopTypes.h`. The first
form carried the shop-side names in anonymous unions and was rejected (one field with two names of
different signedness is a type pun); the landed form gives **every field one name and one type** and
renames the shop's uses instead:

| offset | NmManager (one name) | shop uses renamed from |
|---|---|---|
| 0x00 | `flags` | `head` (1) |
| 0x04 | `frame` | `counter` (8, nmCmdList) |
| 0x06 | `fadeInFrames` | `style` (7) |
| 0x08 | `fadeOutFrames` | `columns` (7) |
| 0x1c | `alpha` (u32) | `cursorX` (s32, 2) |
| 0x20 | `itemCount` (s32) | `visibleCount` (1) |
| 0x2c | `topNode` | `top` (2) |
| 0x44 | `work` | `unk_44` (7) |

`NmContext` keeps `id`, `list`, its three callbacks, `workSize` and `mgr`; the shop's
`container`/`link`/`selected`/`linkCount` become `mgr`/`list.head`/`list.cursor`/`list.count`
(76/25/21/12 uses). `FclShopListLink` is now `typedef NmNode` - the row really is a node (0x04
`value` is `key`, 0x10 `next`, 0x14 `meta` is `obj`) - so the shop reads `obj` and names its
payload through its own view type, `((FclShopListMeta *)link->obj)->data` (a cast binds looser
than `->`, so the existing `(T *)link->meta->data` casts keep working with no parenthesis
juggling). No `void*` member is left.
Measured: every Fcl file's status *and* nd unchanged (509 MATCH / 192 NONMATCHING over the nine
part files), `nmCmdList.c` + `nmSequence.c` + `comuData.c` + `y_misc.c` 284/67 unchanged - 0 of
1052 rows - and the unity stays at **306** (this was a declaration fix, not an error-count one).

Why only four sites: the remaining 28 `NmContext* -> int` rows are not a type relation, they are
the **block's own declarations**. `protos.py` hoists the parts' m2c copies into the block, and the
block currently says `void FUN_003c5a20(int param_1);` and `s32 FUN_003c6ce0/6d10/6ca0/6cc0(int
param_1);`, while the canonical text is `nmList.h`'s `void FUN_003c5a20(NmContext* ctx);` and
`nmCmdList.h`'s `u32 FUN_003c6ce0(NmContext* ctx);` (and the same for 6d10/6ca0/6cc0). Swapping the
declaration text is one edit per part, but it moves the burden to the call sites: `FclShopWork`
still hands 0x0c to `FclShopMenu*` in `fclShopRootNodeInit/E9160/E94F0/E96F0` and to `NmContext*` in
`fclShopSellNodeDestroy/EAF30/EBC70`, and 0x10 to `FclRowMenu*` in `fclShopRootNodeDestroy` and to
`FclShopBgManager*` in `fclShopRootNodeDraw` (and `NmContext*` in `fclShopArmsCombineNodeDestroy`). So the next unit is
one change with two halves: **split `FclShopWork` by node kind** (the state/handles/result-task
root node, the effect node that owns a sub sequence, the money-box node that holds a
`FclShopBgManager*`), then type the five nm predicates' declarations. Doing the declarations alone
measured as a wash (28 fixed, ~20 new at the word-holding call sites).

The three clusters, read off the store and the consumer of each field (fclShop.c, all MATCH) -
this saves re-deriving them:

- **root work** (`result`, `flags`, `phase` 0x08, `FclShopMenu *handles` 0x0c,
  `FclRowMenu *task` 0x10): `fclShopLoadNodeTakeResult`, `E8FF0`, `E90B0` (0x10 = `fclRowMenuCreate`,
  0x0c = `fclShopMenuCreate`), `E9160` (`fclRowMenuDestroy`/`fclShopMenuDestroy`), `E94F0` (`fclShopMenuUpdate`),
  `E96F0` (`fclRowMenuDraw`/`FUN_00400690`), `E9790`, `E98B0`, `EA6B0`. `fclShopRootNodeDraw` is the one
  conflict: it passes 0x10 to `fclRowMenuDraw`, which is declared `FclShopBgManager*` but only reads
  `work->task` (0x0c) - retyping that one parameter to `FclRowMenu*` leaves its body and
  bytes untouched.
- **sequence work** (`phase` 0x08, `NmContext *seq` 0x0c, `NmContext *extra` 0x10): `EA770`
  (0x0c = `fclShopCreateSellList`), `EA7E0`, `EAC40` (also `&unk_14` to `fclShopQuantityPanelDraw`), `EAEB0`
  (0x0c = `FUN_003fe3e0`), `EAF30`, `EB940`, `EBB90` (0x0c = `fclShopCreateTradeList`), `EBC70`, `EBFE0`,
  `EC210`, `EC280`/`EC8E0` (`fclShopRequestListDestroy`), `EC6A0`, `EC870`, `ECCE0`, `ED310`, `ED5A0`, `EDD80`.
- **box work** (`FclShopBgManager *title` 0x08): `EFBC0` (0x08 = `fclShopMiscBgManagerCreate`), `EFC20`,
  `EFC60`, `EFCA0`, `EFCE0`, `EFD70`, `EFDE0`, `EFE60`; `EE2D0` (`fclRowMenuDraw`) and `EDF80`
  (`fclRowMenuDestroy`) are 0x08 consumers of the same word, so they belong here unless the value is
  a result task. `EDF20`/`EE5F0`/`EED10`/`EED50` (`unk_0c`/`unk_14`, the last two read the word
  back) still need their producer read.

**Shop work split follow-up** (a work branch): the standalone snapshot had three MATCH regressions
in `fclShop.c` and three files with compile errors. `bb9ebcf8c` restores all **701** address statuses
(509 MATCH, 192 NONMATCHING, compared with `build/merged273.json`). Retail passes the shop mode as a
whole signed word to `003FE3E0`, where it is stored with `sh`, and to `00405AC0`, where the first
argument is unused. Their earlier halfword and unsigned-wide declarations introduced argument
conversion instructions in `003EAEB0`, `003EC210` and `003EC870`. The result menu's 0x10-byte
record holds an `NmContext*` at 0x0c; the separate title record holds a KwlnTask at that offset.
The amount display uses one type in its init, update and draw callbacks.

The original scratch scripts were not kept. `python tools/fcl_unity.py` now
reproduces the parts/header-hoist and canonical definition-prototype pass in copies under
`build/fcl-unity/`, with the full MWCC log and attribution by printed source line. The first
run after the work split reports **473 errors** (including 13 redeclaration diagnostics and
one duplicate macro warning outside the count); this is a new measurement baseline, not a
like-for-like comparison with the previous tool's 306. Most remaining diagnostics are pointer
or arity disagreements; in particular one wrongly typed result-stream lookup accounts for
20 calls in `fclBankManager.c` alone.

**First declaration batch (a work branch): 473 -> 463 errors.** Removed an unused copy of the old
shop dispatch macros, unified the `003E6400` callback declaration and definition, and removed
unused conflicting data and font declarations. Fcl uses the real `sprintf` symbol for both
message text and file names. The extra input in the raw `003E6E80` call comes from the
`addiu a0, zero, 0xf` at `003E73DC`; where retail forwards a word result to `003C7430`, the Fcl
callers remain unprototyped (using the wide declaration introduced an extra extension in
`003EC920` and `003EE480`). All 701 standalone statuses are unchanged. The remaining
`0016DEB0` migration is deferred: imposing its s16 result on `003D7A30` introduced a redundant
sign extension before `0016DBA0` and moved that MATCH to nd41, even with an s16 local.

**Fusion selection work (a work branch): 463 -> 358 errors.** The two selection constructors and
both dispatchers act on the same `FclList`: mode at 0x04, list owner at 0x14, twelve persona slots
at 0x11c, and the result stream at 0x1ac. The old `FclCombineSelectWork` and `FcmDispatchWork`
views are gone. The dispatcher's call to `003E0260` passes a word in a3; `003E0260` forwards it
unchanged to `003E0080`, which narrows it only with `sh`. A halfword parameter introduced an
extra `andi` at four sites in `003D8850`; both signatures now describe the incoming word.
All 701 standalone verification statuses are unchanged.

**Animation preset family (a work branch): 358 -> 273 errors.** `003DFFC0` accepts a result stream,
returns an animation node, and adds the preset's extra byte count to the fixed 0x38-byte header
before calling the nm node allocator. The bank callback's twenty stack copies, the pair of
fusion templates, and the two shop dispatchers now pass one `FclPanelMotion`. The
shop draw work and persona rows store the streams as pointers, rather than integer handles.
`003D3760` needs only a staged size local; for the two shop dispatchers the same spelling needs
scoped `opt_propagation off` to retain retail's load order (measured nd 181 -> 0 and 358 -> 0).
All 701 standalone statuses are unchanged, including the typed `003DFFC0` draft (nd 15).

**Title box family (a work branch): 273 -> 266 errors.** The shop and fusion box consumers now
share `FclTitleNodeWork` and `FclShopBgManager`, including the draw task and the pending title
phase at 0x18. Fusion's address `0x6b1fa0` is the seventh indexed entry (index 7) of the same
0x10-byte layout table at `0x6b1f30`. The pending phase travels as a signed word through
`003EFDE0` and `004015A0`, and `004015E0` returns a word-sized flag test. All 701 standalone
statuses are unchanged, including the typed `00401170` draft (nd 89).

**Fusion list owner (a work branch): 266 -> 253 errors.** `FclOwner` and its private manager were
aliases for `NmContext` and `NmManager`. Use `list.head`, `list.cursor`, `list.count` and
`mgr->work` directly. The context constructor (`003C58F0`) and command list update (`003C6270`)
now have the same declarations in all Fcl parts. Retail keeps a0 live through `003FA1E0`; the
wrapper and the four update calls explicitly pass the context. All 701 statuses are unchanged.

**Result stream owners (a work branch): 253 -> 212 errors.** The stream constructor stores opaque
owner work, not necessarily an `FclList`. Bank, shop main, slot-menu and gated-menu records
now hold `FclPanelStream*` where they own streams. Shop's two main-work views are unified
as the 0x9c-byte `FclShopMain` (size passed to `003C5180` by `003E0950`). The persona-detail
UI's task field is distinct from the slot and gated menus' stream fields. All 701 standalone
verification statuses are unchanged.

**Fusion bank owner (a work branch): 212 -> 194 errors.** The 0xe0-byte `FclCombineMain` includes the
same flags, phase, selected spread and node slots that the old `FclCombineOwner` viewed (the
node array stops at 0x2c, where the persona slots start). Type the bank callback against that
record and pass real `FclCombineSlot` arrays to the fusion helpers and constructors. The two
list constructors' drafts no longer pass a third argument; their definitions consume the slot
array and spread only. All 701 statuses are unchanged.

**Shop picker types (a work branch): 194 -> 175 errors.** Trade, buy and choice work now hold typed
list and selection pointers. The buy node embeds the complete quantity picker and the item
it copies at picker offset 0x0c. The store lookup reads the ID as `u16` (retail uses `lhu`),
while the quantity limit uses a signed field (`lh`). `004032F0` returns the value already
left by the calendar insert: its caller branches on v0 at `003EC4F8`. All 701 standalone
statuses are unchanged.

**Persona panel tasks (a work branch): 175 -> 137 errors.** Fusion and shop panel handles are
`KwlnTask*`; the shop persona draw work owns the panel task at 0x08 and the effect task at
0x0c. The constructor and the three poll wrappers return the values their retail callers
consume. The panel count and index are signed bytes: the fusion call sign-extends the count
and loads the index with `lb`. This also resolves the load-order residual in `0040B840`.
Standalone verification: 510 MATCH, 191 NONMATCHING; the sole status change is `0040B840`
from NONMATCHING to MATCH.

**Nm command-list contexts (a work branch): 137 -> 92 errors.** Use the context parameter
and return types recovered in `nmCmdList` for `003C6C80`, `003C6D80`, `003C6EC0`, `003C6EE0`
and `003C6F10`. The item trade loop now carries both child contexts and the selected node
in its own layout, with inspection data at 0x18 and the item at 0x34. The skill menu returns
its context pointer, and the stock menu uses one stock configuration definition. All 701
standalone statuses remain at 510 MATCH and 191 NONMATCHING.

**Sprite packs and runtime handles (a work branch): 92 -> 71 errors.** The facility tables
are arrays of 0x10-byte sprite pack file descriptors. The text drawing wrapper forwards
the original depth from the float argument register; its final argument is the zero
stack word in retail. Shop CDVD handles and facility task pointers use their actual
pointer types. Standalone verification retains 510 MATCH and 191 NONMATCHING.

**Nm node operations (a work branch): 71 -> 59 errors.** Share the actual list allocator,
lookup, removal, cursor and destruction declarations. The shop's two stock filters now
take `NmContext*`; `003FF460` passes the found node as the third removal argument, as
retail does in a2. The fusion skill pool likewise carries the context returned from its
allocator. Standalone verification retains 510 MATCH and 191 NONMATCHING.

**Fusion records and preset dispatch (a work branch): 59 -> 39 errors.** The fusion detail is
`DatPersonaWork`, and the resolver and lists share `FclCombineResult`. The larger fusion
work uses the actual `FclList` returned by its constructor. `003D9820` uses the shared
animation-node layout, and the preset duration stays a word at its call site and narrows
only at the store in `003E0330`. The social-link string wrapper returns its callee's pointer.
Standalone verification retains 510 MATCH and 191 NONMATCHING.

**Shop compound work (a work branch): 39 -> 22 errors.** Party equipment selection stores
its signed mode at 0x04 rather than treating that word as a context; the row metadata,
not the parent work, supplies each character's list. The purchase flow embeds the
quantity panel and the comparison panel, including its fade state. Calendar work and
rank-up tasks are typed; retail leaves the candidate's ID in a0 before `00403970`.
Standalone verification retains 510 MATCH and 191 NONMATCHING.

**Final declaration conflicts (a work branch): 22 -> 0 errors.** The nine-part probe now
compiles. The selection proxy carries two real lists, the preset dispatcher takes the
same result task as its callers, and the draw helper uses `UiSprite`. `003D7A30` forwards
the short arcana lookup directly to the next call; a short temporary caused a redundant
sign extension (nd 41). Standalone verification retains 510 MATCH and 191 NONMATCHING.
This is the scratch unity compile, not yet the linked unit or a unity match report.

**Unity verification (a work branch): 4 -> 0 status regressions.** The first clean unity
object exposed four declaration-width differences. Use the already sign-extended
social-link result as a word in the bonus experience caller (`003DDB90`), word-sized
availability state and message returns (`003EC2C0`, `003EE480`), and a signed word at
`00403340`'s call boundary (`003EC920`, retail `lh`), narrowing at the internal call.
`tools/verify.py` reports 510 MATCH and 191 NONMATCHING on both the separate objects and
the scratch unity object, with an identical address/status map; relative to the inherited
baseline, `0040B840` is the only status change (promotion).

**Facility build wiring (a work branch).** `src/Event/Fcl/fclFacility.c` now includes the nine
marked parts in retail address order, with shared declarations before them. `srcunits.py`
recognizes the existing quoted C includes, so configure and verify both select the one
unit rather than the parts independently. `fclCombineEffect.c` has no marked definitions;
it is not a part. The real unit compiles with zero errors and `tools/verify.py` reports
510 MATCH, 191 NONMATCHING. The staged eligibility check accepts one run from `003C8400`
through `00417160` (exclusive) with no facility demotions. The configured image accepted
that same run and passed the retail checksum.

**Facility assembly fallbacks (a work branch).** Converted 170 raw NONMATCHING bodies to
`INCLUDE_ASM` one part at a time, retaining 21 typed guarded drafts. An address-keyed
`tools/verify.py` run after each part showed no status change. The final facility unit
still has 510 MATCH / 191 NONMATCHING and zero compile errors. The part-by-part inventory
is in [facility-recoveries-4.md](notes/facility-recoveries-4.md).

**Unity retry after that** (a work branch, not merged): **512 errors, down from 576**. The
dominant remaining class is no longer a callee arity but *redeclarations of globals and helper
prototypes across the parts*: the compiler's first errors in fclBankManager.c's preamble are
`uGpffffb994` (`unsigned int` in fclMisc.c vs `NmContext*`), `iGpffffb730` (`int` vs ...),
`FUN_003c5460` (`s32(...)` vs `void*()`), `nmListAllocContext`, `FUN_003c5490`, `FUN_003c5240`,
`FUN_00521408`, `FUN_003174e0`, and the parse desync that produces the 20 `undefined identifier
'stack'` lines at FUN_003E6400_y2 is a *consequence* of those redeclaration errors, not of the
m2c body itself (the `#define uStack_*`/`#undef` pairs around it are balanced - counted). Probed and
rejected: making fclBankManager.c's `FUN_003c5460` declaration `s32` like the other two changed the
error count by zero, so the fix is the whole global-redeclaration family at once, not one symbol.
**Unity retry after all of the above** (a work branch, not merged): **587 errors, down from
2325** (2539 at the start of the Fcl work). The pipeline still runs clean to the type stage; what is
left is the call-site typing of the remaining callees (`FUN_003d9820` 18, `FUN_003e0680` 11,
`FUN_003c9d00` 12, `FUN_003c6f50` 12, `FUN_003c6c50` 9, ...) plus two smaller items: the repeated
`typedef int (*code)();` (11 "identifier 'code' redeclared", which `protos.py` does not recognise as
a typedef because the declarator ends in `)`), and one more parser desync at `FUN_003D06D0`'s m2c
body ("undefined identifier 'stack'", 20 lines) that the same duplicate-declaration cleanup should
remove.

### Seventeenth pass: the block now follows the includes; the cascade is in a twin body

`tools/protos.py` places the block at `max(first definition, last header include + 1)` - a part
include (`#include "x.c"`) is not a header and stays at the bottom - so a unit's shape is: includes,
block (with the hoisted typedefs), code, parts. With that, the Fcl compile advances past every
declaration error of the block itself; the warning list (`FclParticle`, `FclShopDrawObject`, ...) is
now empty because those headers are above the block.

The remaining cascade is **inside one part's body**, not in the block: mwcc reports `undefined
identifier 'param_8'` (and `param_1`, `param_6`, ...) from line ~16500 of the translation unit, i.e.
in a harvested twin function whose parameter names the compiler no longer sees. That is the shape of
a definition whose own signature line was consumed, or a twin body sitting outside its function
(its brace pair unbalanced by an earlier removal). The tool's bracket-balance guard does not catch
it because the removal itself is balance-neutral - the *source* has a body that starts mid-function.

Next: locate that function (the compiler names the file in the `In:` line, which `build/errs.py`
truncates) and fix its signature; then the rest of the cascade should collapse.

### Sixteenth pass: the hoist works; the block still sits inside header-dependent prototypes

Two bugs in `tools/protos.py` were found by the Fcl run and fixed:

- **the name regexes were corrupted** - a heredoc round-trip had turned every `` into a literal
  backspace, so `needed` was empty and the typedef hoist never ran. After the repair the hoist does
  what it should: `typedef struct FcmDispatchWork FcmDispatchWork;` and
  `typedef struct Fcm982Root Fcm982Root;` are moved from `fclCombineMisc.c` into the block, which is
  exactly the Fcl case the previous pass could not explain;
- **the declared-type check was too permissive** (it fed the whole block through `typedef_keys`,
  which is a single-statement matcher, so any tail word counted as declared). It is now computed per
  typedef line.

The tool now reports, for the Fcl unit, the prototypes whose types are neither declared above the
block nor defined in the sources: `FclParticle`, `FclParticleDraw`, `FclParticleSet`,
`FclShopDrawObject`, `FclShopMenu`, `FclShopSpritePack` - i.e. types that come from an `#include`
the tool cannot see. It prints them as a **warning** rather than refusing, because a header type is
indistinguishable from a missing one without parsing the include graph.

So the Fcl landing is one decision away: either place the block after the includes that carry those
types (they are at the top of the unit, so the block is already after them - the warning is about
*ordering within the block*, since the prototypes referencing them come before the includes that
declare them only if the includes were hoisted below the block), or teach the tool the small set of
headers. Verified separately: with the two part-local types hoisted, the compile advances past
`Fcm982Root`/`FcmDispatchWork`, so this is the last type-order issue in the unit.

### Fifteenth pass: the brace macros were a CRLF bug in the tokenizer

There is no `#define BEGIN {` in the tree. The brace-opening directives are the multi-line
initializer macros `FCL_SHOP_DISPATCH_DEFAULTS { \` and `FCL_SHOP_MISC_DEFAULTS { \` in
`fclShopMisc.c` (plus the `..._BUILD(...) do { \` families in `fclShop.c`). The tokenizer blanked a
directive only until the first bare `
`, so on a **CRLF** file a `\` + `

` continuation ended the
blanking at the first line: the macro body's braces were counted as code and the depth went negative
inside `fclShop.c` (`} while (0)` at top level). Fixed: a continuation is `\` + CR? + LF, and the LF
after the CR is skipped too. All nine Fcl files now tokenize with **0 unbalanced items**.

`tools/protos.py` also keeps ds4's two fixes (a dropped statement keeps its leading comments and
`#include` lines; the text after the last item is appended), with tests. Five tests pass:
tokenizer, multi-line `#define`, CRLF continuations, placement, prefix/trailing text.

What still blocks the Fcl landing is one step in `protos.py`: for this unit the block's prototypes
name types (`FcmDispatchWork`, `Fcm982Root`) that live in a *part*, and the hoist of those typedefs
into the block did not trigger in the real run (it works standalone), so the block is placed before
the first definition with types it cannot see. Next attempt: debug that hoist with a real run and a
print, or simply forbid placing the block before a definition when a named type is not declared at
that point.

### Fourteenth pass: the Fcl item boundary is broken by brace-opening macros

After the 150 self-aliasing call macros were removed from `fclMisc.c` (a plain
`#define NAME(...) ((cast)NAME)(...)` deletion - the calls already pass their arguments and the
canonical prototypes type them), the remaining obstacle is the **tokenizer**, not the sources:
`fclShop.c` contains macros that *open a brace*

    #define BEGIN {

so `protos.py`'s brace depth leaves top level inside a function body. It then reports items like
`'} while (0 < iVar7); ... groups[0].entries = auStack_30;'` as prototypes, and removing one would
cut a body in half. That is exactly the corruption seen as "illegal function definition" at header
lines much later in the unit.

`protos.py` now **refuses to write** a file whose removal would change the `{}`, `()` or `[]`
balance (`raise SystemExit`), so the failure mode is loud and the tree stays intact. The real fix is
to teach `strip_trivia` about macros that expand to braces (blank the whole `#define`, which it does,
but the *uses* of the macro in the body must then also be blanked, or the depth tracker must treat a
`BEGIN`/`END` token as a brace pair). Until then the Fcl shelf stops here, with
`#define BEGIN {` in `fclShop.c` the specific thing to handle.

### Fourteenth pass: `mdlFile.c` + `mdlManager.c` was a misplaced boundary (split)

The census paired `src/Graphics/Model/mdlManager.c` with `mdlFile.c` because forced cluster 121
(`0x31b4a0..0x31e4d0`) crosses the repo join at `0x31be80`/`0x31c000`. It is **not** a unity build;
the repo had four retail-`mdlFile.c` functions at the tail of `mdlManager.c`. The evidence, in the
order `docs/tu_split.md` §7 asks for it:

- **Order and pools.** The two repo ranges are contiguous and never interleave (`mdlManager`
  0x311310..0x31be80, `mdlFile` 0x31c000..0x3210c0). The cluster's forcing literals are *strings*:
  `0x69b080` `"%snpc/n%05db.RMD"`, `0x69b0a0`/`0x69b0c0` and the five `"%sweapon/wp%03X_*.RMD"` at
  `0x69b0f0..0x69b170`, used by `0x31b4a0` and `0x31b820` (repo `mdlManager.c`) and again by
  `0x31c1d0` (repo `mdlFile.c`). Strings are not linker-merged, so those three are one TU.
- **`__FILE__` anchors.** `mdlManager.c` (`0x69abc8`) is used last at `0x31aad0`; `mdlFile.c`
  (`0x69b1c0`) is used at `0x31c000` and sits *inside* the same pool block as the weapon strings
  (`0x69b080..0x69b1e0`, which also holds `0x69b1e0` `"60002 = buki model yomikae modelno=%d"`).
  So the `mdlFile.c` TU starts at or before the weapon strings' first user, `0x31b4a0` - exactly
  the cluster's low end - and the repo boundary was 0xB60 bytes too low.
- **Which side the ambiguous functions take.** `0x31b220` (the `MdlStream` state machine) calls
  `mdlStreamParseChunks`/`mdlStreamPollRequests`, both `mdlManager`'s; `0x31b470` memsets `sMdlListTails`, a
  file-scope static only `mdlManager.c` uses; `0x31be80` reads `DAT_0069b190`, which lives in the
  `mdlFile` pool block. So the cut is between `0x31b470` and `0x31b4a0`.

Landed as a split: `func_0031b4a0`, `mdlFileDecodePcModelId`, `mdlFileAttachPcNpcWeapons` and `func_0031be80` moved to
`mdlFile.c` in address order, with the five rodata objects and the `DatUnit*` return of
`datGetUnit` that the moved bodies need; `mdlFile.c`'s second `sMdlListTails` declaration (it
claimed the same `0x009571f0` static as `mdlManager.c` and never used it) is gone. Result:
`mdlManager.c` 120 -> 116 functions (0x311310..0x31b470), `mdlFile.c` 72 -> 76
(0x31b4a0..0x3210c0), **192 functions, 150 MATCH / 42 NONMATCHING, no status change**, registry
413 units, image checksum unchanged, and the census no longer pairs the two files.

### Fourteenth pass, addendum: `mdlFile.c` addresses `D_007CCA10` two ways (second boundary candidate at `0x31e4d0`)

The `%s` path prefix `D_007CCA10` (an sdata string, `gp-0x62e0`) is reached through `$gp` at **89 sites between
`0x0031b5c8` and `0x0031d678`** (`addiu $6,$28,-0x62e0`, the `mdlFileFormatModelPath` path switch and the functions before it),
and **absolutely** (`lui $6,%hi(D_007CCA10); addiu $6,$6,%lo(...)`) at **six sites between `0x0031e650` and `0x0031e878`**,
all inside `FUN_0031e4d0` (`0x0031e4d0..0x0031e8d0`). One translation unit declares a symbol once, so one `extern char X[1]`
(small data, `gp`-relative) and one `extern char X[]` (absolute) cannot both be in the unit that compiled these bytes:
the file is more than one retail TU, with a cut between `0x0031d678` and `0x0031e650`. `FUN_0031e4d0` also inlines the
earlier `FUN_0031e420` (`-inline auto` as a unit flag does it but loses `mdlBlendTrackSamples`/`mdlBlendTrackWithAlpha` in
the same file, measured), which fits the same boundary (the callee and its caller sit in the later unit, the blend functions in
the earlier one). Evidence for the next cut pass: with the unsized alias `DAT_007cca10_y2` and `opt_lifetimes on`,
`FUN_0031e4d0` is byte-exact (nd 0); with the unit's sized declaration it is nd 415 only because six `lui/addiu` pairs become
one `addiu` each. Not cut here: `mdlFile.c` still builds as one unit and `FUN_0031e4d0` stays `NONMATCHING`.

### Thirteenth pass: Fcl is down to one cause - the self-aliasing call macros

With `tools/protos.py` scanning the unit as well as the parts, and `fclShop.h` no longer redefining
what `fclShopTypes.h` owns (`FclShopItem`, `FclShopListWork`), the nine Fcl files compile **without a
single declaration error**. The unity build still fails, for one reason:

**`#define NAME(...) ((cast)NAME)(...)` self-aliasing call macros.** `fclMisc.c` carries 150 of them
and `fcl_misc.c` 151, and there are more in the other parts. In a separate-file build they are
harmless (the macro and any other declaration of the same name live in different files); in one
translation unit the macro rewrites every later *declaration* of that name too, so mwcc reports
"illegal function definition" at each remaining prototype and the file aborts at end of input.

That is the next thing to do, and it is a real cleanup rather than a mechanical pass: each macro is
a per-call ABI cast (the banned `_y2`-style pattern in macro form), so the honest fix is to delete
the macro and give the call site the real argument types, then re-verify the function and demote any
that drift.

### Twelfth pass: `mt_misc.c` + `mt_evtCutin.c` is one unit (landed)

The group the third pass left blocked is done: `src/Event/mt_misc.c` is the unit and
`src/Event/mt_evtCutin.c` is its part (`#include "../src/Event/mt_evtCutin.c"` at the end), 67
functions in one TU, **all 67 statuses unchanged** (62 MATCH, 5 NONMATCHING, same names), and the
image still checksums to retail (414 units, one fewer than before).

What the conflict actually was, in four parts:

- **11 prototypes** the unit declared for functions the part defines (`evtCutinPlayKomaCommand`..`evtCutinGetSequenceQuad`)
  in the Ghidra shape (`int param_1`) against the part's typed `EvtCutinWork*`. `tools/protos.py`
  dropped the part's copies and wrote the definitions' own prototypes into the unit's preamble;
  the unit's 11 old declarations were deleted (nothing in the unit called them).
- **`mtMiscStartKoma`** was `u32 f(int,int,int,u16,u16,u16,u16)` in the unit and
  `s32 f(s32 x7)` in the part. The part's calls are the ones that must not move, so the unit's
  prototype and its `#ifdef NON_MATCHING` definition took the `s32` shape (`u32`/`u16` there
  truncated the arguments and would have drifted the part); it is NONMATCHING either way.
- **`FUN_003b5d10` / `MT_Scene_DestroyRes`** were *implicitly* declared in the unit (`int f()`) and typed
  `u16` in the part, so one prototype had to be chosen: `u16` is the retail shape -- with `u32`
  the part's `FUN_00397450` gains an `andi` retail does not have, with `u16`
  `mtMiscClearAllSlotRes` shifted one saved-register colour (s0/s1 swapped, no instruction
  change) and recovered by declaring the loop counter before the two pointers (F.2). Measured,
  not guessed: both shapes were compiled and the drifting function named each time.
- **`DAT_006a1050` / `DAT_006a1070`**: `char[]` in the unit, `const char[]` in the part; the unit
  only reads them, so both are `const` now.

Two fixes to `tools/protos.py` came out of the run: a dropped statement kept the text *before* it
(the first item of a part carries its `#include` lines, and dropping the prototype there deleted
them), and the rewrite kept the file's trailing newline. The tool still rewrites parts only; the
unit's own duplicate prototypes were removed by hand here, and teaching it to canonicalise the
unit as well is the same "run the pass over the unit" item the eleventh pass recorded.

### Eleventh pass: the statement-aware pass is written and tested on g_data

`tools/protos.py` (from `build/protos.py`) parses each part with a tokenizer that knows comments,
string/char literals, preprocessor lines *and macro continuation lines*, and tracks brace/paren/
bracket depth, so a declaration is taken as a whole statement (a line-based pass corrupts
multi-line prototypes and leaves brace imbalance - that is what went wrong in the tenth pass).
It then

1. removes from every part each top-level prototype whose name any part defines;
2. writes one prototype per such name into the unit's shared block, copied from the definition;
3. moves a typedef that appears in more than one part into the unit (the first copy), because
   leaving it in its own part makes it invisible to whichever part comes first in the unit.

**Test on the g_data trio's history** (the three files as they were before the unity, `8099c1177^`,
partified and with the 15 shared definitions removed): the compile goes from **25 errors to 2**.
The two that remain are not prototype problems: `extern u8 D_00836458[]` (`DatSocialEvent`, which the
real tree declares once as the typed object) and the `PairCounter`/`func_00176210` pair, which the
real tree resolves by keeping the unit's type. That is the expected result, so the tool is sound.

**Fcl with the tool**: the prototype class is gone, but the unit still does not compile, and the
remaining errors are in the *unit's own* typedef handling rather than the parts' prototypes:

- `fclShop.c` carries **192 typedef blocks** of its own (`FclShopFloatPair`,
  `FclShopDispatchSource`, ...) and the first of them is reported "illegal function definition" -
  i.e. the unit's own text is where the duplicate tags and the `code` typedef have to be unified
  next, not only the parts';
- `FclShopItem` is still typedef'd twice (a header and a part);
- then the two real ABI questions, `DAT_007ce680` (`W419`: `FUN_003cf960` 26 -> 210 when typed) and
  `fclCombine003d2dd0`.

So the next attempt should run the same pass over the **unit** as well (the unit is just another
file that may declare what a part defines), which is a small change at the two call sites.

### Twelfth pass: the frTagTable/frFont/frFontEx group, and where the canonical block goes

Attempted with `tools/protos.py` (parts) plus a statement-aware pass over the **unit**'s own
text (`build/unit_protos.py`: same rules, applied in place so the includes and banners stay).
The prototype class does go away - 48 + 6 prototypes dropped from the parts, 127 from the
unit, and the two duplicated typedef blocks hoisted - but two things then block it:

1. **Where the canonical block sits.** `protos.py` writes it after the last `#` line before
   the first part include, which in this unit is *inside* the code and after the unit's first
   calls into the parts. A call with no visible prototype is an implicit `int f()` in mwcc, so
   the canonical `void FUN_003afad0(int,int,int)` then reports "redeclared: was `int (...)`
   now `void (int,int,int)`" and the definition cannot follow it. The block belongs after the
   unit's own typedefs and *before* its first use - for a unit whose includes are at the end,
   that is the top of the unit, not next to the includes. Moving it there by hand leaves the
   next class (2) and no longer the prototypes.
2. **Typed-alias definitions.** The canonical block is built from definitions, so it reproduces
   whatever a part defines - and these parts define `FUN_003b0970_typed` and
   `FUN_003b0bb0_typed`, the banned `_typed` alias family, which the block then declares at the
   top of the unit. Those definitions have to be renamed to their real symbols (and the callers
   moved with them) before the group can unify at all.

Both are mechanical and neither is a codegen question, but they are bigger than the group: the
`_typed` rename touches the same call sites the plausibility rules ban. Reverted cleanly; the
three files verify 73 MATCH / 19 NONMATCHING before and after, and the image is unchanged.

**Retried after the `_typed` pairs were removed** (`FUN_003b0970_typed` and
`FUN_003b0bb0_typed` were *declarations* - `#pragma alias` plus an extern, not definitions - and
deleting them changed no function's status). With the block moved to just after the unit's last
typedef, the prototype class is gone and the compile is down to **two classes**:

- `FUN_003afad0` is still redeclared: the part defines its own call-cast macro
  (`#define FUN_003afad0(...) ((void (*)(...))FUN_003afad0)(__VA_ARGS__)`) ahead of the
  definition, so the canonical prototype and the macro disagree.
- **the data side, not the prototypes**: the unit declares the group's globals as byte views
  (`extern u8 DAT_0095ae60[];`) while the parts declare the same symbol as a scalar or a typed
  pointer plus an `_abs` alias (`extern u32 DAT_007cd4f8;` with
  `#pragma alias DAT_007cd4f8_abs DAT_007cd4f8` and `extern u8 DAT_007cd4f8_abs[];`). One typed
  declaration per symbol across the three files, with the `_abs` aliases removed, is the next
  pass; that is the data twin of the prototype problem and the same class of work.

**The data-conflict list** (15 symbols; the unit holds a byte view, the parts a typed one, and
one declaration has to win - which is decided by retail's addressing for each, `lui`/`addiu`
absolute vs `$gp`-relative):

| symbol | `frTagTable.c` | `frFont.c` / `frFontEx.c` |
| --- | --- | --- |
| `DAT_007cd4f8` | `u8 []` | `u32` |
| `DAT_0095ac70`, `DAT_0095ad0c` | `u8 []` | `u32` |
| `DAT_0095ae10`, `DAT_0095ae14`, `DAT_0095ae18` | `u8 []` | `u32 []` |
| `DAT_0095ae1c`, `DAT_0095ae20` | `u8 []` | `FmGslContPool *[]` |
| `DAT_0095ae24`, `DAT_0095ae28`, `DAT_0095ae64` | `u8 []` | `u32` |
| `DAT_0095ae60` | `u8 []` | `FrFontLineLayout *[]` |
| `DAT_00960090`, `DAT_0096017c` | `code []` | `code` |
| `gp0xffffa808` | `u32` | `u32` / `s8` (frFontEx) |

The dead `_abs` pairs in frFont.c are gone; the five that remain are used and go with the
unification.

**Which shape retail uses, per symbol**: a MATCH function's access *is* retail's addressing, so
the matched uses vote. Measured with `build/data_votes.py` (uses / matched uses):

| symbol | uses | matched | matched in |
| --- | ---: | ---: | --- |
| `DAT_0095ae14` | 3 | 2 | `frFont.c` (`003b0030`, `003b0620`) |
| `DAT_0095ae1c` | 4 | 3 | `frTagTable.c` (`003afa40`), `frFont.c` (`003b0030`, `003b0620`) |
| `DAT_0095ae10`, `0095ae18` | 3 | 1 | `frFont.c` (`003b0030`) |
| `DAT_0095ae20` | 4 | 2 | `frTagTable.c` (`003afa40`), `frFont.c` (`003b0030`) |
| `DAT_0095ae60` | 3 | 2 | `frTagTable.c` (`003afa40`), `frFont.c` (`003b18c0`) |
| `DAT_0095ae24`, `0095ae28`, `0095ae64` | 1 | 1 | `frTagTable.c` (`003afa40`) |
| `DAT_007cd4f8`, `0095ac70`, `0095ad0c`, `00960090`, `0096017c`, `gp0xffffa808` | 1-5 | **0** | — |

Two consequences. Symbols with matched uses in *both* files (`0095ae1c`, `ae20`, `ae60`) cannot
both be right unless the two accesses address differently — those are the ones to read out of
the retail words directly. And the unification has to happen **with the parts in place**: a part
cannot see the unit's declaration block until the part is `#include`d, so removing a part's own
`extern` before partifying leaves the part with no declaration (that is what the first attempt
hit). Order: partify, then unify the data, then the prototypes.

**Attempt with the fixed `protos.py`** (ds3's insertion-point fix in place): partified, the unit
compiles with 224 errors; one declaration per data symbol (`build/unify_data.py`, the votes from
the table above plus the two facts that settle the doubly-voted ones - a byte view and a typed
pointer array are *both* absolute, so `0095ae1c`/`ae20`/`ae60` are a type question, not an
addressing one, and the unit's `(u32 *)X` uses are compatible with either once the declaration
is a pointer array), then `protos.py`: 86 errors. Two classes remain, both tooling:

1. **duplicate typedefs between the unit and a part.** `protos.py` dedupes duplicated typedef
   blocks among the **parts** (`texts = {p: ... for p in parts}`), so `FrFontGlyph`,
   `FrFontNode`, `FrFontState` (unit lines 14-39 versus `_frFont.c` 14-39) are hoisted twice
   and the part still redeclares them. The unit belongs in that comparison.
2. **ordering.** The canonical block must sit after the last typedef *and* the data declarations
   before their first use; a unit whose uses precede its typedefs needs the data block split
   (simple declarations early, the pointer-array ones after the typedefs) or forward typedefs.

The data choices that worked far enough to be worth keeping for the next attempt:
`DAT_007cd4f8`, `0095ac70`, `0095ad0c`, `0095ae24`, `0095ae28`, `0095ae64` as `u32` scalars (the
parts use them as values; the unit's address uses become `&X`), `0095ae10`/`ae14`/`ae18` as
`u8 []`, `0095ae1c`/`ae20` as `FmGslContPool *[]`, `0095ae60` as `FrFontLineLayout *[]`, and
`00960090`/`0096017c` as `code` scalars.

**Attempt with ds3's unit-aware `protos.py`** (block typedefs hoisted, insertion point by type
completeness): partified + data block with forward typedefs at the top + `protos.py` leaves
**9 errors**, and all nine are one case:

    src/frTagTable.c:171  void FUN_003b1d90(u32 param_1, int param_2);
    Error: identifier 'FUN_003b1d90(unsigned int, struct ItfMesCmdCtx *)' redeclared
           was declared as: 'void (unsigned int, struct ItfMesCmdCtx *)'
           now declared as: 'void (unsigned int, int)'

`FUN_003b1d90` is defined in the part (`_frFont.c:2309`, `(u32, int)`) and the **unit declares
it earlier as `(u32, ItfMesCmdCtx*)`**; the block writes the definition's signature at the top,
and the unit's own declaration survives the drop pass because the pass only removes unit
prototypes whose definition it located - the declaration and the block both end up in the unit.
Same shape for `003b2020`, `003b22a0`, `003b2400`. So `protos.py` needs to drop a unit prototype
whenever any part *defines* that name (not only when it can attribute the definition), or to
refuse to emit a block entry whose signature disagrees with a surviving declaration.

That is the exact case to send ds3. Everything else is in place: 224 -> 9 errors with the data
block early, forward typedefs carrying the five struct types, and the canonical block placed
after the unit's includes.

**The nine are a source disagreement, and the header already settles it.** `include/itfMesCmd.h`
declares all four with the real types:

    void FUN_003b22a0(ItfMesCmdCtx* ctx);
    void FUN_003b2020(const char* text, ItfMesCmdCtx* ctx);
    void FUN_003b2400(ItfMesCmdCtx* ctx);
    void FUN_003b1d90(u32 glyph, ItfMesCmdCtx* ctx);

`frFont.c` defines them as `(int, int)`, `(u32*)` and `(int)` because the Ghidra bodies took the
pointer as an int, and `frTagTable.c` calls them through `_y2` aliases and call-cast macros. The
settled shape for the next pass, per function:

* `FUN_003b2020(const char* text, ItfMesCmdCtx* ctx)` - the body treats the first argument as a
  string (`FUN_00524388(text)` is its length, `text[i]` its bytes), so the `int` was the
  decompiler's guess;
* `FUN_003b1d90(u32 glyph, ItfMesCmdCtx* ctx)`, `FUN_003b22a0(ItfMesCmdCtx* ctx)`,
  `FUN_003b2400(ItfMesCmdCtx* ctx)`;
* in the bodies, the ctx offsets are fields: `+0x0c..0x0f` are `ctx->slot[0..3]`, `+0x14` is
  `ctx->target`, `+0x1c`/`+0x1e` are `pad_1c`/`extra`. (A line-based rename of `param_1`/`param_2`
  in these bodies is unsafe: the declarations repeat the same prefix at the top of the file, so
  the edit has to be scoped to each definition's extent.)
* then delete the `_y2` aliases in `frTagTable.c` (lines 34-35, 1158-1159) and the call-cast
  macros, and `protos.py`'s drop pass has one signature per name to work with.

**Attempt after the four prototypes were settled** (`d52b53862`): partified, the unit compiles
with 224 errors; `build/unify_data.py` plus `tools/protos.py` brings it to 17, and the rest is
two placement problems, both mechanical:

1. the data block has to sit **after the forward typedefs and before the unit's first use**;
   `unify_data.py` places it after the last typedef, which in this unit is *after* the code
   that uses the symbols (`DAT_0095ad0c` at line 1064). The forward typedefs themselves must be
   the very first thing in the file (they are `typedef struct FrFontNode FrFontNode;` and five
   more), because the canonical block at line ~103 already names those types.
2. **block-form typedefs are not deduped**: `typedef struct FrFontGlyph { ... } FrFontGlyph;`
   is a `block` item, so `protos.py`'s `typedef_keys` pass (which walks `stmt` items) never sees
   it, and the unit and the part both keep their copy - "struct tag 'FrFontGlyph' redefined".
   That is the one remaining `protos.py` gap to report: the typedef comparison needs the tag of
   a block-form typedef too (`typedef struct X {...} X;` duplicates on the tag `X`).

**The region call-cast macros**: frFont.c carries 93 and frFontEx.c 8
(`#define F(...) ((T (*)(...))F)(__VA_ARGS__)`). Deleting them is free for **79 of the 101**:
their declaration already has the type the macro casts to, so the calls compile unchanged. The
remaining **14 sites** fail on argument or return types, and they need a *block* rewrite rather
than a macro delete because their receivers are reused Ghidra locals:

    lVar8 = FUN_003b0970(&gp0xffffa838, 0, ctx->slot[1], ctx->slot[2], 0);   /* long */
    FUN_003b05c0((u16*)param_5);      /* the parameter is the FrFontLineLayout* */
    lVar4 = FUN_003b0840(iVar3);      /* iVar3 is the FrFontGlyphData* */

`FUN_003b0970` has eleven of them, and its chain is longer than one local: the callers hold the
result in a `long` and pass it to `frFontAppendList(int,int,int)`, whose own body casts both
ints to `FrFontLineLayout*`. So the real types are `FrFontLineLayout *FUN_003b0970(...)`,
`FrFontLineLayout *frFontAppendList(FrFontLineLayout *, FrFontLineLayout *, int)` and
`FrFontLineLayout *line` at the call sites - three declarations moving together, then the
remaining uses of the receiver in each function (`*(int *)(line + 0x24)` and friends) become
field accesses. Started, measured and reverted: the two one-off sites (`(u16*)param_5` to
`FrFontLineLayout*`, `iVar3` to `FrFontGlyphData*`) are single-local changes; the eleven
`FUN_003b0970` sites are the chain above. The locals that move with it, per function, are:

| function | receivers | the *other* appendList argument |
| --- | --- | --- |
| `FUN_003b1d90` | `lVar8` (7 uses) | `iVar6` (20 uses, from `(s32)ctx->target`) |
| `FUN_003b2020` | `lVar7` (10 uses, incl. `iVar5 = (int)lVar7`) | `iVar5` |
| `FUN_003b22a0` | `lVar7` (4 uses) | `iVar6` (14 uses) |
| `FUN_003b2430` | `lVar9` (6 uses) | `uVar8` (14 uses, `puVar12[5]`) |

so it is six locals plus the two declarations, and in `FUN_003b2430` the line pointer is stored
through `puVar12[5]` (a `u32` Ghidra view of the field), which has to become a typed field of
whatever `puVar12` really points at.

**The two structs were one**: `FrFontState` (text_position at 0x04, layout_dirty/position_dirty
at 0x1c/0x1d) and `ItfMesCmdCtx` (slot/pos/target/stream from 0x0c, padding at 0x1c) describe
the same 0x20-byte command context with every field at its own offset. They are merged into
`ItfMesCmdCtx` (`9a3bb7b52`): text_position 0x04, slot 0x0c, pos 0x10, target 0x14, stream 0x18,
layout_dirty 0x1c, position_dirty 0x1d, extra 0x1e - and FUN_003b2400 writes the fields
directly, with `FrFontState` gone.

**For `tools/protos.py`** (ds3 owns it): the canonical block is written after the last `#` line
before the first part include, which for a unit whose includes sit at the end is *inside the
unit's code and after its first calls into the parts*. mwcc turns a call with no visible
prototype into an implicit `int f()`, so the canonical prototype then reports "redeclared" and
the definition cannot follow it. The block wants to go after the unit's own typedefs and before
its first use (a `--block-at top|before-parts` option, or just "after the last typedef").

### The frFont group landed: one unit, one line type, two addressing traps

**Landed** (`b7662c852`): `src/frTagTable.c` is the unit, `src/_frFont.c` (55 functions) and
`src/_frFontEx.c` (5) are its parts, included at the end; the old `frFont.c`/`frFontEx.c` are gone
(the part is the only copy, as in `h_camp`). 92 functions, 73 MATCH / 19 NONMATCHING, every status
unchanged; 8077 functions still linked from C (255 C objects, was 257).

The three homes, in the order `protos.py` now produces them: the canonical block (96 declarations,
44 unit + 49 + 6 part prototypes dropped, duplicate block typedefs hoisted), then the group's data,
then forward typedefs at the very top if a block type needs them. Two placement facts that cost
attempts earlier: a unit's own prototype is *kept* (only a part's is dropped), so a unit prototype
whose definition it also edits must be edited too or the canonical block redeclares it (that was
`FUN_003af770`); and the data block has to precede the unit's first use, which for this unit is
line 114.

The data shapes, decided by retail's addressing rather than by which file had the declaration:
`u32` scalars `DAT_007cd4f8`, `DAT_0095ac70`; `u32[]` `DAT_0095ad0c`, `DAT_0095ae10/14/18`;
`FmGslContPool*[]` `0095ae1c/ae20`; `FrFontLineLayout*[]` `0095ae60`; `code` scalars
`00960090/0096017c`; `u8[]` for the unit-only `0095ae24/28/64`. The census's earlier suggestion of
`u8[]` for `0095ae10/14/18` would have turned the matched `DAT_0095ae10[0] += 1` into a byte
increment - those symbols are `u32[]`.

**One line type, one link pair.** `FrFontNode` is folded into `FrFontLineLayout` (the line object
had four views: `FrFontNode`/`FrFontGlyph`, `FrFontLineLayout`, `ItfMesFontLine`). Retail settles
which link each walker follows, and both are *forward* walks from different ends:

| walker | retail | direction |
| --- | --- | --- |
| `FUN_003b0bb0` mode | `lw 0x24` @`0x3b0bf0` | from the newest line back to the head |
| `FUN_003b0c70` enabled/mode | `lw 0x24` @`0x3b0cb4` | idem |
| `FUN_003b0ce0` glyph slot | `lw 0x1c` then `lw 0x28` | glyph chain, not the line chain |
| `frFontNodeWidth` | `lw 0x1c` then `lw 0x28` | glyph chain |
| `frFontListRelease` | `lw 0x24` @`0x3b0114` | frees back to the head |
| `FUN_003b1a90/1b00/1bc0/1c40/1c90` | `lw 0x2c` then `lw 0x28` | layout walk from the anchor |

So `FrFontLineLayout.prev` (0x24) / `next` (0x28) were right and `FrFontNode.next` at 0x24 was the
misnomer: 0x24 is `prev`. `FUN_003b0bb0` never walked "next": it walks backwards, and it only
reported MATCH with `FrFontNode` because that type put `next` at 0x24. Typing it `FrFontLineLayout*`
without renaming the field flipped it to MISMATCH nd 1 (`lw 0x28` vs `lw 0x24`) - the one-instruction
proof of the fold. All four node functions stay MATCH after the fold.

**The two structs at 0x14 are one union.** `frFontSetTextScale` (retail `swc1` in
`0x003b2c60`) stores the scale as a float; `FUN_003b2430` (retail `sw` at `0x003b2894`) stores
`width >> 4` as an integer. Both are retail, so the field is a `union { f32 scale; u32 scaleFixed; }`.

**Two addresses that only retail could settle:**

1. **A scalar declaration gets `$gp`-relative addressing even when its address is taken.** Array
   declarations do not. `DAT_0095ad0c` as `u32` made `puVar6 = &DAT_0095ad0c` compile to
   `addiu $v1, $gp, 0` where retail has `lui $v1, 0x96; addiu $v1, $v1, -0x5310`
   (`FUN_003af7a0`, nd 407 -> 321 once declared `u32[]`). Same for `DAT_0095ae24/28/64`:
   `FUN_003afa40`'s loads are absolute (`lui $v0, 0x96; lw $a0, -0x51DC($v0)`), so those stay
   `u8[]` and the body keeps `*(u32 *)DAT_0095ae24`.
2. **Callee parameter width decides the caller's masks.** `FUN_003b0970`'s slot arguments are
   32-bit: retail's callers (`FUN_003b2cb0`, `FUN_003b32d0`) pass `fontId`/`character` with
   `daddu` and no mask, and the callee hoists the two `andi 0xFF` before `FUN_003b0620`. With
   `u8` parameters those two callers went MISMATCH nd 11 each; with `int` they are MATCH and
   `FUN_003b0970`'s own floor moved 41 -> 51 (12 words, see its `// Residual:`). `FUN_003af770`
   is the same lever: it forwards its arguments to `FUN_003afad0(int,...)` with `daddu`, so its
   parameters are 32-bit, not `u64` (`dsll32/dsra32` otherwise).

**The alias remainder, measured.** The frFont/frTagTable aliases are gone (5, all nd-neutral;
`DAT_00960090_abs` needed the array shape every other user has, `void (*DAT_00960090[])(...)`, or
`&DAT_00960090` goes `$gp`-relative). `itfMesManager.c` still carries **94**: 28 data views
(`DAT_007e094c_abs`, `DAT_00959ec0_abs`, `DAT_006a1ae0_abs`, `DAT_00959eec_abs`/`itfMesEntries`,
`DAT_006a1bd0_signed`, ...) and 66 function aliases (`_typed`, `_direct`, `_u8`, `_f32`, `_s32`,
`_buffer`, `_three`). Every use sits in a NONMATCHING body, so deleting them cannot cost a MATCH -
but it is not a rename: replacing all 94 names with their real symbols and dropping the pragmas
and their `extern`s leaves **113 compile errors** (the alias's own prototype is what accepted the
call's argument types), so each alias is a per-call typing decision against the real prototype.

### Tenth pass: the Fcl cascade is 613 prototypes, not nine

`stats3` is settled the natural way: the field is `u8` like `naturalStats` and `bonusStats`, and
`datPersonaGetStat3` returning `s8` makes MWCC fold the conversion into `lb` — all three functions
(`0x00173c00`, `0x00176ac0`, `0x00176c80`) are MATCH with `normalized_diff` 0 and there is no dual
view. The union is gone.

The Fcl unity build is **not** a nine-error job. Measured with
`build/unify_protos.py`-style scanning: the nine files define **701** top-level functions and carry
**613 prototypes of those same functions that differ from their definitions** — the per-file
twin-cleanup blocks declare every neighbour with the P4 signature (`u64 param_1, int param_2`)
while the definition in another part has the real one (`u64, FclShopBgObject*`). Fixing the nine
the compiler reports first simply reveals the next nine; the include-ordering fix
(`build/hoist_includes.py`, 11 -> 9) and the seven `fclShopBGManager` prototypes are the only
errors that are not part of that 613.

So the next attempt needs a **statement-aware** pass over all nine parts, not per-error edits:

1. drop every prototype (statement, not line) whose name is defined by any part;
2. emit one prototype per such name into the unit's shared block, taken from the definition;
3. delete the repeated `typedef int (*code)();`, `FclShopItem`, `FclShopBgCallbackPair` blocks the
   same way (one copy in the unit);
4. then the remaining errors are the genuine ABI questions (`DAT_007ce680`, which `W419` in
   fclMisc.c says costs `FUN_003cf960` 26 -> 210 when typed, and `fclCombine003d2dd0`).

A line-based attempt (what I tried) corrupts multi-line prototypes and leaves brace imbalance, so
the pass must match complete statements.

### Ninth pass: stats3 answered; the Fcl cascade is one shared-prototype problem

**`stats3` is signed.** Retail settles it: `datPersonaGetStat3` (`0x00173c00`, MATCH) reads
`0x26` with `lb`, while every accumulating read - `datPersonaInheritStats` at `0x00176b70` and
`0x00176c04`, `datPersonaCopyBonusStats` at `0x00176cd8` - is `lbu`. So the field keeps `s8` and
`DatPersonaWork.statModifiers` is a union of the signed and unsigned views; both functions are
MATCH with the `(u8)` index cast that reproduces retail's `andi`. `datPersona.c` is now 0
raw-address findings.

**Fcl**: partifying the nine files leaves 11 errors, and two of them
(`kwlnTaskDestroyWithHierarchy`, `fclDrawPackSprite`) were only *include ordering*: `partify` inserted
each part's hoisted includes at the part-include position, so a part included earlier could not
see a prototype declared by a part included later. With the includes moved to the unit's top
block (`build/hoist_includes.py`) 11 -> 9. The remaining nine are **one class**: a symbol whose
first mention in the unit is a call with no visible prototype (mwcc calls that `(...)`), so the
real prototype then reports "redeclared". The exact list, the next thing to work:

`fclShopItem` (typedef'd twice, `fclShopTypes.h:19`), `DAT_007ce680` (`FclBankManager*` in
fclBankManager vs `s32`/`u32` elsewhere; note `W419` in fclMisc.c records that typing this one
moved `FUN_003cf960` from nd26 to nd210, so it needs care), `fclCombine003d2dd0`,
`datGetSocialLinkLevel`, `FUN_003dfac0`, `datSocialLinkLevelIsNotZero`,
`FUN_00412af0`/`FUN_00413010`/`FUN_00413b10`/`FUN_00414770`/`FUN_00415b30`/`FUN_004166d0`/
`FUN_00416b90` (seven already unified to their `FclShopBgObject*` definitions in the three twin
blocks).

### Eighth pass: the g_data trio is one unit

`src/Main/g_data.c` now includes `datPersona.c` and `g_data_2.c` as parts, with the unit owning the
15 shared definitions the fifth pass listed (the five tables + `CampHelpPaths` + the Camp Bridge
types). **354 functions, 329 MATCH / 25 NONMATCHING — the exact sum of the three baselines.**
`configure.py` sees 417 units (2 fewer than before), `ninja` links, the image checksum is unchanged.

The `_abs` route was the actual blocker, as suspected: `D_00960184` is now declared once as
`u32[]` (the form `h_snd.c`, `h_cdvd.c`, `h_malloc.c` already use) and every user indexes it —
`D_00960184[0x61]` is the allocator slot at byte `0x184`, `[0]` is the `ALLOCATE_SMALL`/header word.
The `_sda` view is gone, the dead `_abs` declarations in `datPersona.c` (10) and the 36 `#pragma
alias` lines in `g_data_2.c` are gone. `FUN_0019d3f0` is `(const char* file, s32 line)` in the unit
and its 41 call sites pass the string instead of `(u32)D_005e3098`.

### The Fcl shelf: the blocker is a prototype cascade, not six independent clashes

`fclMisc.c` + the other eight Fcl files partify cleanly (the `typedef int (*code)();` boilerplate
is repeated in every part and was the "identifier 'code' redeclared" cluster — one copy in the unit
fixes it). What remains is a **cascade from five function prototypes**: `fclShopBGManager.c`'s
functions (`FUN_00412af0`, `FUN_00413010`, `FUN_00413b10`, `FUN_00414770`, `FUN_00415b30`,
`FUN_004166d0`, `FUN_00416b90`) are declared with an `FclShopBgObject*` second parameter in one
place and `(u64, int)` in another, and once mwcc rejects the definition every line of that body
reports "expression syntax error". Fixing the prototypes is the whole job; the file bodies are fine.

### Seventh pass: g_data prototypes landed, the type question answered

The four `g_data` prototype conflicts are **reconciled and committed** with zero status change:
`FUN_00173280` is `u8(s32)`, `datPersonaSetStockCapacityTier` is `void(u16)`, `FUN_00523ac8` is `sprintf`
(`0x00523ac8`, defined in `src/libc_core.c`) and now named as such at both call sites, and
`datCalcIsSkillUsableInCamp` is declared **without a prototype** — not a shortcut: retail's `datIsSkillUsableInCamp` at
`0x0017b4e0` is `addiu sp,-16 / sw ra / jal 0x300af0 / nop` with `a0` untouched, so the original
called an unprototyped `datCalcIsSkillUsableInCamp()`. The definition in `src/Main/Battle/Data/datCalc.c` keeps its
real `s32 datCalcIsSkillUsableInCamp(s32 skillId)`.

`DateRecord` is answered: the two copies are **not** rivals. `g_data_2.c` declares
`ResourceEntry` / `PairCounter` / `DateRecord` verbatim, and so does **`src/Main/datCalendarPrelude.c`**
(a prelude file, not in the build plan), which is where the "illegal name overloading" came from.

`partify` had a real bug that made every earlier attempt look worse than it was: the typedef branch
matched a block, checked whether its name was already declared by the unit, and then `continue`d
**without emitting the block** in either case — so every typedef in every part was silently deleted.
It now keeps non-duplicate blocks (`build/partify.py`, fixed). With that fix the unity compile of
the trio gets to a single unexplained error: `D_00960184_abs` (declared at `g_data_2.c:200`) is
*visible* in a probe function inserted at line 206 and *undefined* at line 412; something between
those lines hides the declaration and that is the one thing left to find before the partify lands.

### Sixth pass: the two shelf groups, with their exact conflicts

Both groups are now measured to the declaration. The blocker in each is *the same*: several source
files declare one symbol with different types, or two headers typedef the same type name, and a
unity build allows one declaration per symbol. These are the exact conflicts, so the next attempt
can reconcile them (make the definition's signature canonical, demote a caller that truly needs a
different ABI) instead of rediscovering them.

**`g_data.c` + `datPersona.c` + `g_data_2.c`** (354 functions, one retail TU, unit `g_data.c`).
After `partify` (108/112 duplicate declarations dropped) and removing the 15 shared definitions from
the parts (the unit's copies win), the unit still does not compile on **five** symbols:

| symbol | `g_data.c` (unit) | `datPersona.c` / `g_data_2.c` |
|---|---|---|
| `FUN_00173280` | `extern u32(u16)` | defined `u8 FUN_00173280(s32 personaId)` |
| `datPersonaSetStockCapacityTier` | `extern void(u32 value)` | defined `void datPersonaSetStockCapacityTier(u16 mode)` |
| `datCalcIsSkillUsableInCamp` | `s32 datCalcIsSkillUsableInCamp(s32)` | `extern s32 datCalcIsSkillUsableInCamp(void)` (g_data_2) |
| `FUN_00523ac8` | declared in the unit | `extern void FUN_00523ac8(void* dst, const void* format, ...)` (g_data_2) |
| `DateRecord` | — | `typedef struct DateRecord {u8 month; u8 day; s16 year; s32 serial;} DateRecord;` in g_data_2's statics — "illegal name overloading", so a same-named type already reaches the unit through a header |

The four prototypes are one-line fixes in the *unit* (the definitions are the matched truth), but
`DateRecord` is a real type clash that has to be resolved by hand. `partify` + `build/cut_blocks.py`
(`PART "opener" ...`, whole-block removals only, anchored on the exact opening line) do the rest.

**The Fcl shelf** (`fclMisc.c` 91f `0x3c8400`, `fclBankManager.c` 20f, `fclCombine.c` 34f,
`fclCombineMisc.c` 39f, `fclCombineList.c` 74f, `fclShop.c` 107f `0x3e6dc0`, `fclShopMisc.c` 273f,
`fclDrawSprite.c` 11f, `fclShopBGManager.c` 52f `0x417030` — contiguous, one retail TU, unit
`fclMisc.c`). `fclShop.c` is **already cut** out of `fclCombineList.c` and is its own unit with 107
markers; `fclCombineEffect.c` has no markers and is not in the plan. Partification leaves 17 errors,
of which the blocking six:

- `fclBankManager.c`: `extern FclBankManager* DAT_007ce680;` clashes with the unit's declaration;
- `fclCombine.c`: `s32 fclCombine003d2dd0(...)` — "illegal function definition", the prototype above
  it is a different shape;
- `fclCombineMisc.c`: `extern s8 datGetSocialLinkLevel(s16);` vs the definition;
- `fclShopDraw.h`: `void fclDrawPackSprite(s32 x, s32 y, f32 depth, u8 alpha, ...)` vs the unit's;
- `fclCombineList.c`: `typedef int code(...)` — the name `code` is already a type in the unit;
- `fclShop.h` / `fclShopFlowTypes.h` / `fclShopStock.h` / `pcId.h`: `} FclShopMain;`,
  `} FclShopFlowWork;`, `} FclShopDateBits;`, `} PcId;` all report "illegal function definition",
  i.e. the same four type names are typedef'd again through a second header.

Both groups are therefore *ready to reconcile* rather than unexplored. The mechanical half is in
place (`build/partify.py` now dedupes includes by resolved path, `build/cut_blocks.py` removes whole
top-level blocks and never a field, `build/errs.py UNIT N` prints the error list).

### The `h_maestro.c` quartet

`src/h_maestro.c` held four retail units and has been cut into them:
`h_sndcom.c` (18 functions, `0x10cce0`..`0x10e630`), `uttmx.c` (11, `0x10e880`..`0x110650`),
`h_cutin.c` (72, `0x1107d0`..`0x117490`) and `h_perefect2.c` (15, `0x117540`..`0x119f10`), with
`h_maestro.c` removed. Statuses are unchanged and the image still checksums to retail.

One open finding from that cut: **`uttmx.c` and `h_cutin.c` are one unity TU**, not two. The pooled
literal at cluster `0x1103e0..0x1107d0` is used by the last `uttmx.c` function and the first
`h_cutin.c` one, and the rule is that a shared pooled literal means one TU — exactly the `h_camp`
pattern, with `h_cutin.c` as a *part* of the `uttmx.c` unit. The cut is therefore one literal too
early. Making `h_cutin.c` a part (`#include "../src/h_cutin.c"` at the end of `uttmx.c`) fails today
because both halves declare the same types (`MaestroRuntimeResource`, `MaestroResourceWork`,
`Rt2dMaestro*`): the part model needs those declarations hoisted to a single place first, which is a
separate small refactor.

The tail of `h_perefect2.c` (`0x119a20`..`0x119f10`, `campDataCreateTask` and neighbours) is
separately documented as belonging to the `h_camp` unit in
[tu_split.md §2](tu_split.md#2-the-h_campc-result); it stays where it is until that move is made.

### Fourth pass (boundary-1, on gate 556): cuts, moves, and what the evidence refuses

Details, per-function tables and the gate results: `docs/notes/recovery-inventory-52.md`. Every change is status-identical (full `verify.py` vs gate 556:
no difference), the same 9,396 functions stay linked from C at the same addresses, both checksums stay OK; candidate units 251 -> 256.

| new unit / target | functions | from | evidence |
|---|---|---|---|
| `src/nmlist.c` (census row 16) | 30, `0x3c4400`-`0x3c5220` | `comuData.c` | `nmlist.c` literal `0x3c4430`..`0x3c4bf0`; the three no-op defaults `nmListAllocContext` installs; the list operations up to `nmSequence.c` |
| `src/Event/Fcl/fclCombineEffect.c` (row 1, third of three cuts; replaces the declaration-only stub) | 61, `0x417160`-`0x41c180` | `y_misc.c` | `fclCombineEffect.c` literal `0x417160`..`0x41bc90`, then its mesh and panel helpers; `y_misc.c` is one run now |
| `src/comuFunction.c` (row 12) | 40, `0x3bd280`-`0x3bf610` | `mt_sceneFunc.c` | `comuFunction.c` literal `0x3bdbd0`..`0x3bee80`; the cut starts at the comuPack loader (first function that fills `gComuTable`) |
| `src/itfPanel.c` (row 8) | 104, `0x3a87d0`-`0x3ae360` | `itfMesManager.c` | `itfPanel.c` literal `0x3a87d0`..`0x3ab2a0`; the 57 functions after it up to `frTagTable.c` follow by convention |
| `src/Graphics/Effect/eff_after.c` (row 11) | 14, `0x1e7f90`-`0x1ecec0` | `k_vpad.c` | `eff_after.c` literal range; the 14 after it and the 52 before it have no anchor and stay |
| bank manager part (row 15) | 13 | `fclMisc.c` -> `fclBankManager.c` | `fclBankManager.c` literal first used at `0x3cf160`; text move inside the `fclFacility.c` unity |
| shop part (row 14) | 19 | `fclCombineList.c` -> `fclShop.c` | `fclShop.c` literal `0x3e0950`..`0x3ebb90` (12) + the 7 `fclShop*` entry points before it |
| unit-start functions | 45 (`bppMainInit` ... `opFadeInit` 15, 22 more found by a scan (`bseInit`, `bpResInit`, `bpcInit` ... `func_0027b5b0`), `bpDialogInit`, `sflCardInit`, `H_Malloc_Init`, `K_Clump_AddMaterialNode`, `FUN_003c23f0`, `kwlnRootDestroy3DDrawTask`, and by convention `btlPacketFindWaitingByUid`, `btlActionCreateWithUnit`) | the file of the previous unit | the work global they store is the next unit's; a literal user or the first function of the next unit follows within `0x180` bytes |

The two AI files were **swapped by name** (`git mv`, headers too): `src/Battle/btlAICommand.c` is `0x2c2b20..0x2c5fc0` (the retail `btlAICommand.c` literal's 62 users) and `src/Battle/btlAIScript.c` is `0x2c6300..0x2d0af0` (the script bindings plus the three functions that use the `btlAIScript.c` literal): docs/tu_split.md section 7.

Where the evidence stops: `btlVoice.c`/`btlSupport.c`/`btlBoss.c` (`0x2dbb00`..`0x2f8eb0`: two anchors with one user each, 301 of 302 gaps uncrossed), the `btlEffect.c` range
(`0x2bb3a0`..`0x2c29e0`), the `btlMain.c`/`btlCamera.c` curve block, `nmCmdList.c`'s 17 `fclMisc.c`-part functions (same TU as `nmCmdList.c`: `FUN_003c7990` inlines
`nmMesWindowCloseCurrent`; needs a unit merge, not a move), and the 26 draw primitives between `fclShopMisc.c`'s last and `fclDrawSprite.c`'s first literal user.

## 5. What this census does not prove

- **It does not cut anything.** Only the anchors are exact positions; a boundary is *at or above*
  its anchor's first user, and the interval between the anchor and the previous file's last
  function can be wide. Every cut still needs its own pass of
  [tu_split.md §6](tu_split.md#6-checklist-for-the-next-unit).
- **A cluster is a lower bound.** Two files that share no literal can still be one TU (a small
  file with its own strings); the census only proves the joins it reports.
- **Verified byte identity does not validate a split.** `tools/verify.py` compares each function's
  own relocations, so a split through a shared pool still reports `MATCH`; the pool rule above is
  the check, per tu_split.md §3.

## Appendix A: `h_camp.c` unit shape and per-callee prototypes

Evidence recorded while the `h_camp` range (`0x0011a050`..`0x0016af90`) was settled. The
document began as a multi-unit reading; the correction at its top is the final result: the
range is **one** compile unit, `h_camp.c` plus five `#include`d `_h_camp_*.c` parts
([tu_split.md §5](tu_split.md#5-unity-builds-parts-of-a-unit-implemented)). The per-callee
prototypes below are therefore call-shape evidence inside one unit, not unit boundaries.

> **Correction (supersedes the multi-unit reading in this page).** `src/Camp/h_camp.c` is **one** retail translation unit, built from `h_camp.c` plus
> `#include`d `_h_camp_*.c` source files. Retail's pooled literals are shared across the whole range (sdata `"%s"` `0x7cb66c` is used by 24 functions from
> `0x1236a0` to `0x16a700` and by nothing else; rodata strings `0x5dafd0`, `0x5db050`, `0x5dacb0` span `0x11b0b0`..`0x16a700`), the linker does not merge
> literals across objects, and the pool holds six `__FILE__` literals (`h_camp.c`, `_h_camp_status.c`, `_h_camp_persona.c`, `_h_camp_comu.c`,
> `_h_camp_system.c`, `_h_camp_fr_status.c`). Differing prototypes are therefore *not* evidence of separate units; below they record call shapes, which one
> unit can reproduce with per-callee prototypes or block-scope declarations. See `docs/tu_split.md` for the method, the anchors and the neighbours, and
> `tools/tu_pools.py` to reproduce it. The file is not to be split into separately compiled objects; it is now `h_camp.c` plus five `#include`d parts
> (`_h_camp_status.c`, `_h_camp_persona.c`, `_h_camp_comu.c`, `_h_camp_system.c`, `_h_camp_fr_status.c`), still one compile unit with one pool (docs/tu_split.md, section 5).

`src/Camp/h_camp.c` (with its parts) covers the retail functions `0x0011a050` to `0x0016af90`. The sections below were written while the file was thought to span several units that did not share one header, so the same callee is declared with a different prototype in each of them. Where one declaration can serve every caller without changing a byte of any function, this file declares the callee once (62 of the 97 callee names with variants were merged this way). The names below could not be merged; each section lists the prototype each group of callers needs, keyed by the retail address of the calling function.

How a merge was judged: the variants were collapsed into one declaration, the file recompiled, and `tools/verify.py` compared with the previous run. A merge was kept only when every `MATCH` stayed `MATCH` and every non-`MATCH` kept its normalized diff (for the two huge `NONMATCHING` functions `0014c5c0` and `0014f7d0` a drift below 2% of a diff above 1000 was accepted). Merged names use either the typed prototype (when all callers agree) or a K&R declaration `extern T name();` (when callers pass different pointer types for the same slot, which is how the retail objects were built).

Why the remaining names cannot be merged:

- **Float parameters.** A K&R declaration promotes `f32` to `double`, so a callee with `f32` parameters (`FUN_00113a30`, `FUN_00114450`, `FUN_001159f0`, `FUN_00115bc0`, `FUN_003b2cb0`) needs its typed prototype, while the other sections call it with integers or pointers where the typed prototype expects `f32` (`FUN_001159f0`: `illegal implicit conversion from 'void *' to 'float'`). The typed prototype fails to compile at those call sites and the K&R one changes the argument registers at the typed ones (`FUN_00114450`: `00133a80` goes `MATCH` -> `MISMATCH 186`).
- **Struct versus packed integer.** `h_campStatusDrawPersonaStatPanel`, `h_campStatusDrawPersonaStatPanelNoValues` and `h_campComuDrawDetailEntrance` take a two-float position that one unit passes as `CampVec2` and another as `u64`; both travel in one 64-bit register, but a single parameter type cannot accept both at the call sites without a cast that changes the generated code.
- **Defined in this file.** A callee defined inside the file (`h_campStatusDrawPersonaSteady`, `FUN_0013c240`, `h_campBuildEquipmentList`, `FUN_0013cf80`, `FUN_0013d1a0`, `FUN_00141590`, `h_campItemSwitchEquipmentToItems`, `h_permixefcStartTransition`, ...) is declared by its own definition for everything after it, so earlier retail units that call it implicitly (`int @()`) see a different prototype from the later ones; the split falls on the unit boundary.
- **Return type read both ways.** The typed callers assign the result to a pointer or struct, other callers keep it in `s32`/`u32`; one return type changes the extension instructions around the call in one of the groups (`FUN_00177790`: `001236a0` goes nd 792 -> 850).

Merged this round (declaration kept, statuses unchanged): `FUN_001158b0`, `FUN_0010c1a0`, `FUN_0010c3a0`, `FUN_00112420`, `FUN_00102100`, `FUN_00173220`, `FUN_00174a90` (K&R), `h_campDrawSpriteNumber` (typed; the skill unit's private `CampSkillVec2` was the same two-float struct as `CampVec2`).

### FUN_00113a30
- `void @(f32 depth, f32 x, f32 y, u32 color, s32 width, s32 height);` : 0014f7d0, 0015b430, 0015fa90
- call without declaration (implicit `int @()`): 00169110, 001691f0

### FUN_00114450
- `s32 @();` : 00125d70
- `s32 @(f32 x, f32 y, f32 z, s32 a, u32 b, u32 c, u32 d);` : 0014c5c0
- `u32 @();` : no body call (declaration only)
- call without declaration (implicit `int @()`): 00133a80, 00160800
- defined at: 00121ff0

### FUN_001159f0
- `s32 @();` : 00121ff0, 0012e170, 0012e3b0
- `s32 @(f32 x, f32 y, f32 alpha, ...);` : 00123000
- `u32 @();` : no body call (declaration only)
- `void @(f32 first, ...);` : no body call (declaration only)
- `void @(f32 x, f32 y, ...);` : no body call (declaration only)
- `void @(f32 x, f32 y, u32 drawContext);` : 00121ff0, 0012e170, 0012e3b0
- call without declaration (implicit `int @()`): 00133d30, 00133e10, 001345b0, 00137580, 001380e0, 001387b0, 001616d0, 001618a0, 00161d90, 00163330, 00166c70, 00169b90, 0016af90
- defined at: 00160800, 001616d0

### FUN_00115bc0
- `s32 @();` : 0012e170
- `u32 @();` : no body call (declaration only)
- `void @(f32 first, ...);` : no body call (declaration only)
- `void @(f32 x, f32 y, u32 drawContext);` : 0012e170
- call without declaration (implicit `int @()`): 001616d0, 00161d90, 00163330, 00169b90
- defined at: 00160800, 001616d0

### h_campStatusDrawPersonaSteady
- `s32 @();` : 00124e00, 001344b0, 001345b0
- defined at: 00125b40, 00133d30

### h_campStatusDrawPersonaStatPanel
- call without declaration (implicit `int @()`): 001344b0, 001345b0
- defined at: 00121ff0, 0012b860, 00133d30

### h_campStatusDrawPersonaStatPanelNoValues
- defined at: 00121ff0, 0012bce0

### h_campComuDrawDetailEntrance
- call without declaration (implicit `int @()`): 00138e80
- defined at: 00139fc0

### FUN_0013c240
- `u32 @();` : 00168810
- `void @(void* data, s16 pcId, s16 category);` : 00163330
- defined at: 0013c240

### FUN_0013c780
- `u32 @();` : 00169470
- defined at: 0013c780

### h_campBuildEquipmentList
- `u32 @();` : no body call (declaration only)
- call without declaration (implicit `int @()`): 00141590, 0014c5c0
- defined at: 0013cc90

### FUN_0013cf80
- `u32 @();` : 00168810
- defined at: 0013cf80

### FUN_0013d1a0
- `u32 @();` : no body call (declaration only)
- defined at: 0013d1a0

### h_campItemDrawEquipmentList
- `void @(CampPair position, f32 alpha, void* work, s32 fade);` : 00148880
- defined at: 0013e710

### FUN_0013fca0
- `u32 @();` : no body call (declaration only)
- defined at: 0013fca0

### FUN_00141590
- `u32 @();` : 0014c5c0
- defined at: 00141590

### h_campItemOpenItemsTab
- `u32 @();` : 0014c5c0
- defined at: 00141660

### h_campItemOpenTargetList
- `u32 @();` : 0014c5c0
- defined at: 00141fb0

### h_campItemCloseTargetList
- `u32 @();` : 0014c5c0
- defined at: 00142930

### h_campItemCloseItemsTab
- `u32 @();` : 0014c5c0
- defined at: 001432f0

### h_campItemMoveTargetHighlight
- `u32 @();` : 0014c5c0
- defined at: 00143a00

### FUN_00143ee0
- `u32 @();` : 0014c5c0
- defined at: 00143ee0

### FUN_00144910
- `u32 @();` : 0014c5c0
- defined at: 00144910

### FUN_00145350
- `u32 @();` : 0014c5c0
- defined at: 00145350

### h_campItemDrawRecord
- `u32 @();` : 0014c5c0
- defined at: 00145520

### h_campItemSwitchItemsToEquipment
- `u32 @();` : 0014c5c0
- defined at: 00146710

### h_campItemSwitchEquipmentToItems
- `u32 @();` : 0014c5c0
- defined at: 001474f0

### h_campSystemDrawConfigRecord
- `void @(void *record, void *blobPair, s32 index, u32 selectedPanel, const u32 *panelFlags);` : 00156140, 0015b430
- defined at: 00155830

### FUN_00177790
- `const char * @(s16 id);` : 00145520
- `s32 @();` : no body call (declaration only)
- `u32 @(u16 arg0);` : 0015fa90
- `void * @(s16 pcId);` : 001236a0

### FUN_00177c10
- `u32 @();` : 00168810
- `void @(s16 pcId, s16 equipment);` : 00163330

### datGetStatBoostAmount
- `s8 @(u16 id, u8 field);` : 00145520
- `u32 @();` : 0014c5c0

### FUN_003b2cb0
- `s32 @();` : 0012e3b0, 00156240, 00156e80
- `u32 @();` : no body call (declaration only)
- `void @(f32 first, ...);` : no body call (declaration only)
- call without declaration (implicit `int @()`): 00133e10, 00139660, 00156f80, 001599f0, 001616d0, 00163330
- defined at: 00133d30, 001548a0, 001616d0

### FUN_003c7e20
- `s32 @();` : 00156240
- `u32 @();` : no body call (declaration only)
- `void @();` : no body call (declaration only)
- `void @(f32 first, ...);` : no body call (declaration only)
- `void @(u32 drawContext, s32 x, s32 y, u32 color, s32 arg4, s32 arg5, s32 arg6);` : no body call (declaration only)
- call without declaration (implicit `int @()`): 00163330
- defined at: 0013be50

### fclDrawNumber
- `s32 @();` : 00156e80
- `u32 @();` : no body call (declaration only)
- call without declaration (implicit `int @()`): 00121ff0, 00129b30, 0012a560, 0012ac60, 0012b300, 0012b860, 0012bce0, 0012bfb0, 00156f80

### h_permixefcStartTransition
- call without declaration (implicit `int @()`): 0011c550, 0011cc80, 0011d3a0, 0011da80, 0012bfb0, 0012c430, 00141590, 00141660, 00141fb0, 00142930, 001432f0, 00143a00, 00143ee0, 00144910, 00145350, 00146710, 001474f0, 001482f0, 00148c10, 001496f0, 0014c5c0, 0014ef60, 0014f320, 0014f7d0
- defined at: 0013be50

### How the grandfathered functions were cleared (plausible-source lane, final state)

All of `00133780`, `00133a80`, `00141590`, `00141660`, `00145350` and `001548a0` are out of `config/plausibility_grandfathered.txt`, without splitting the file:

| function | what cleared it |
| --- | --- |
| `00133a80` | `FUN_00114450` declared once with its full shape `(f32 depth, u32 mode, u32 color, f32 x, f32 y, u32 width, u32 height, void *resource)`; the call is made by that name (a variadic `...` prototype was tried and fails: mwcc passes every float of a variadic call as a double in integer registers). The 7-argument callers are NONMATCHING bodies that keep their own names |
| `00141590`, `00141660`, `00145350` | one `h_permixefcStartTransition (void *transition, f32 depth, ...)` prototype for the whole file, every call re-spelled to it (about 440 sites), the three `#define h_permixefcStartTransition(...)` blocks and the `_buffirst`/`_buffirst_subb` second names deleted, and the mid-file `#include "Main/Game/game_support.h"` dropped (it declared the callee depth-first, which mwcc reports as a redeclaration). The four root-menu functions that had preferred depth after `tile` went from 10 to 22 edits (residual noted in their bodies) |
| `00133780`, `001548a0` | already out of the list when the split phase began (cleared by other lanes' typed-draw and alias work) |

Earlier text of this section, kept for the record: the gate scans from a function's marker to the next marker, and per-unit scaffolding that belonged to the *next* retail
function sat in those windows; moving it broke `tools/verify.py` (it only skips `#` lines for twelve lines after a marker). `00123000`, `00133d30` and `001616d0` became clean
once the unreferenced helpers in their windows were deleted and the stray `extern` declarations hoisted to the preamble.

Cleaned in the same pass (typed, no `volatile`, raw offsets or aliases; each now `NONMATCHING` with its residual in the body): `0013cf80` (retail forms
`work + recordCount * 0x24` once), `001344b0` and `0015b330` (retail adds the base first for the element address re-formed after a call), `00136820` and `00138e80`
(retail homes the packed position, a by-value struct parameter, in the frame), `00169110` and `001691f0` (`mtc1 $zero,$f13` scheduled before the colour argument).

## Appendix B: `mt_evt` call prototypes that differ between address ranges

Evidence recorded while the `mt_evt` files were separated. The C sources are merged units,
so two prototypes for one callee in different files are evidence of separate retail
translation units; the notes say why each declaration reproduces the retail instruction
order and which one `tools/verify.py` accepts.

Alias groups whose typed prototypes differ per caller. Addresses are the retail functions
whose body calls the symbol with that prototype. The C sources are merged units, so two
prototypes for one callee in different files are evidence of separate retail translation
units (the linker resolves both to the same address, and the EABI passes the arguments in
the same registers when only the float's position in the declaration differs).

### FUN_003189f0 (model animation step: model handle, slot, speed)

- `void @(u32 model, u16 slot, f32 speed);` : `src/Scene/mt_sceneFunc.c` (declaration of the
  `_typed` alias used by the scene animation helpers; 003b9610, 003bb7a0 through it)
- `void @(f32 speed, u32 model, int slot);` : `src/Event/mt_evtMessage.c` (0039fb10)

Why the second order: retail at 0039fb10 materialises the speed before the model handle.

```
   44  lw   $s0, 0x7c($s0)       ; list walk
   48  lui  $a0, 0               ; model handle argument prepared second
   52  ...
   ...
        mtc1 $zero, $f12         ; speed = 0.0f, materialised BEFORE the model load
        lw   $a0, 0x128($s0)     ; res->mdl into the first argument register
        jal  0x3189f0
```

Both call sites end up as `f12 = speed`, `a0 = model`, `a1 = slot`, so the two declarations
are ABI-identical; the declared order only decides which operand the caller's scheduler
materialises first. Declaring the float first in `mt_evtMessage.c` (and only there) is what
reproduces the retail instruction order at 0039fb10; declaring it model-first makes that
function emit the model load first and no longer match. No other call site of
FUN_003189f0 changes.

### Notes on verification

- `tools/verify.py` for `src/Event/mt_evtMessage.c` reports `MATCH` for 0039fb10 with the
  float-first declaration and `MISMATCH` (5 words, the two swapped pairs at +0x30/+0x34 of
  each loop body) with the model-first one.
- `tools/reloc_audit.py --gate` resolves both declarations to 0x003189f0, so the two units
  call the same retail function.

Note on `mt_evtEffect.c`: the retail part at `0x3964c0` (its `__FILE__` literal is at `0x6a0f70`) has no source file of its own.
Its functions are defined in `src/Event/mt_misc.c` (the first of them is `evtEffectSequenceReset`, `0x003965d0`); the file
`src/Event/mt_evtEffect.c` that used to sit beside it was a Ghidra dump with no function definition and was deleted.

Note on `mc.c` (0x41cc70..0x421700): it is the game's memory-card window module ("mcWNDProc", "mcWNDProcDraw", "MEMCARD_*" log lines,
"facility/mc.pak"), first-party code that used to sit in `src/sce/mc.c`, a path `verify.py` treats as third party. It is now `src/mc.c`.
The functions after it up to 0x423fe0 (the "y_lmap proc" loader, the boxfill sprite setters and the lmap menu state) are Yajima's lmap
code and moved to `src/Yajima/y_lmap.c`. `tools/tu_pools.py 0x41bc00 0x424400` finds no shared literal across 0x41cc70 or 0x420fe0, so
both stay their own units; neither is a part of `Yajima/y_misc.c`, whose two runs (0x417160..0x41c180 and 0x4241d0..) surround them.

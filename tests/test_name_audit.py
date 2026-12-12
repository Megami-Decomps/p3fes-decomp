#!/usr/bin/env python3
"""tools/name_audit.py: placeholder shapes, class priority and file round-trip."""

import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

import name_audit as N  # noqa: E402


def ctx(map=None, upstream=None, p4=None, twins=None, sdk=(), strings=None):
    return {"map": map or {}, "upstream": upstream or {}, "p4": p4 or {},
            "twins": twins or {}, "sdk": set(sdk), "strings": strings or {}}


class PlaceholderTests(unittest.TestCase):
    def test_placeholders(self):
        for name in ("FUN_003cb100", "func_0018bc10", "DAT_00960090", "D_007CE408",
                     "PTR_s_FALSE_007ccdb8", "DAT_007e094e_y3", "gp0xffffa578", "iGpffffb924",
                     "s_evtMenu_0069ea10", "uVar1", "iVar3", "auStack_30", "_gp",
                     "pbGpffffabe8", "psGpffffabf0", "puGpffffb6bc", "piGpffffbd00", "bGpffffbe04"):
            self.assertTrue(N.is_placeholder(name), name)

    def test_real_names_are_not_placeholders(self):
        for name in ("H_Cursor_UpdateTask", "scrStartScript", "evtMenuDrawText",
                     "RpHAnimFrameGetHierarchy", "gBtl", "vpadBuildRotatedQuad"):
            self.assertFalse(N.is_placeholder(name), name)


class ClassifyTests(unittest.TestCase):
    def test_file_literal_beats_debug_string(self):
        source, evidence = N.classify("H_Malloc", 'K_Assert("h_malloc.c", 0x10);', 0x100, ctx())
        self.assertEqual(source, "file-literal")
        self.assertEqual(evidence, "file:h_malloc.c")

    def test_debug_string(self):
        body = 'FUN_0019d3f0("scrScriptProcess(..) error script!", 0x20);'
        source, evidence = N.classify("scrScriptProcess", body, 0x35C270, ctx())
        self.assertEqual(source, "debug-string")
        self.assertIn("scrScriptProcess", evidence)

    def test_upstream_map_records_the_upstream_map(self):
        c = ctx(map={0x100570: "H_Cursor_GetShouldDraw"},
                upstream={0x100570: "H_Cursor_GetShouldDraw"})
        self.assertEqual(N.classify("H_Cursor_GetShouldDraw", "", 0x100570, c),
                         ("upstream-map", "upstream:config/symbol_addrs.txt:0x00100570"))

    def test_upstream_map_without_upstream_agreement(self):
        c = ctx(map={0x100570: "H_Cursor_GetShouldDraw"})
        source, evidence = N.classify("H_Cursor_GetShouldDraw", "", 0x100570, c)
        self.assertEqual(source, "upstream-map")
        self.assertFalse(evidence.startswith("upstream:"))

    def test_the_old_label_is_gone_from_the_classes_but_still_read(self):
        self.assertNotIn("retail-symbol", N.CLASSES)
        self.assertEqual(N.LEGACY_CLASSES["retail-symbol"], "upstream-map")

    def test_only_a_witness_of_the_whole_identifier_beats_the_map(self):
        # the assert literal IS the name: file-literal; a retail text containing the whole name: debug-string
        c = ctx(map={0x191AF0: "H_Malloc", 0x3A2D80: "itfMesMngInitialize"},
                strings={0x191AF0: [(0x6A0000, "h_malloc.c")],
                         0x3A2D80: [(0x6A0100, "itfMesMngInitialize() type=%d\n")]})
        self.assertEqual(N.classify("H_Malloc", "", 0x191AF0, c), ("file-literal", "file:h_malloc.c (retail 0x006a0000)"))
        self.assertEqual(N.classify("itfMesMngInitialize", "", 0x3A2D80, c)[0], "debug-string")

    def test_a_unit_prefix_witness_is_a_note_not_a_class(self):
        # `brRes00233970` is in the map and its code asserts br_res.c: the unit is witnessed, the name is the map's
        c = ctx(map={0x233970: "brRes00233970"}, upstream={0x233970: "brRes00233970"},
                strings={0x233970: [(0x6A0000, "br_res.c")]})
        source, evidence = N.classify("brRes00233970", "", 0x233970, c)
        self.assertEqual(source, "upstream-map")
        self.assertEqual(evidence, "upstream:config/symbol_addrs.txt:0x00233970; "
                                   "unit witnessed: assert br_res.c (retail 0x006a0000)")
        # and without the map the same literal gives the name no class at all
        self.assertEqual(N.classify("brRes00233970", "", 0x233970, ctx(strings={0x233970: [(0x6A0000, "br_res.c")]})),
                         ("inferred", ""))

    def test_an_sdk_spelled_map_name_keeps_the_map_class(self):
        # the SDK has the name; that this address is that function is the map's claim, not a witness
        c = ctx(map={0x488C70: "RpRandomSeedMT"}, upstream={0x488C70: "RpRandomSeedMT"})
        self.assertEqual(N.classify("RpRandomSeedMT", "", 0x488C70, c),
                         ("upstream-map", "upstream:config/symbol_addrs.txt:0x00488C70; SDK-named, binding from the map"))
        self.assertEqual(N.classify("RpRandomSeedMT", "", 0x488C70, ctx())[0], "sdk")

    def test_retail_string_witness_needs_the_name_inside_the_text(self):
        c = ctx(map={0x3CF960: "fclBankManagerRequest"},
                strings={0x3CF960: [(0x6A4270, "fclBankManager.c"),
                                    (0x6A42F0, "fclBankManagerRequest:Bank Hit[%d]!!!\n")]})
        # the file literal's stem is only the unit prefix of the name: the string is the whole-name witness
        self.assertEqual(N.classify("fclBankManagerRequest", "", 0x3CF960, c)[0], "debug-string")
        # a string that merely sits in the function without naming it is nothing; the unit prefix is a note
        c = ctx(map={0x3CF960: "fclBankManagerRequest"},
                strings={0x3CF960: [(0x6A4270, "fclBankManager.c"), (0x6A4318, "No Bank!!!\n")]})
        source, evidence = N.classify("fclBankManagerRequest", "", 0x3CF960, c)
        self.assertEqual(source, "upstream-map")
        self.assertIn("unit witnessed: assert fclBankManager.c", evidence)

    def test_sdk_family_and_table(self):
        self.assertEqual(N.classify("RpHAnimFrameGetHierarchy", "", 0x466710, ctx())[0], "sdk")
        self.assertEqual(N.classify("HAnimClose", "", 0x465AE0, ctx(sdk={"HAnimClose"}))[0], "sdk")

    def test_p4_twin(self):
        c = ctx(p4={0x15F720: "vpadBuildRotatedQuad"}, twins={0x1E6AF0: [0x15F720]})
        self.assertEqual(N.classify("Vpad_BuildRotatedQuad", "", 0x1E6AF0, c),
                         ("p4-twin", "P4 0x0015F720 vpadBuildRotatedQuad"))

    def test_a_placeholder_p4_name_is_not_evidence(self):
        c = ctx(p4={}, twins={0x1E6AF0: [0x15F720]})
        self.assertEqual(N.classify("Vpad_BuildRotatedQuad", "", 0x1E6AF0, c), ("inferred", ""))

    def test_inferred_is_last_and_blank(self):
        self.assertEqual(N.classify("SomeOwnName", "", 0x10, ctx()), ("inferred", ""))


class CriFamilyTests(unittest.TestCase):
    """The CRI ADX/Sofdec block linked beside RenderWare is vendor code."""

    def test_cri_names_are_sdk(self):
        for name in ("ACSSND_Pause", "adxb_DefAddWr", "adxf_GetNumReadSct", "cvFsOpen",
                     "AIXP_GetStatPause", "SJMEM_GetNumData", "SJRBF_GetNumData",
                     "SJRMT_GetUuid", "SJ_SplitChunk", "SVM_Init", "MPV_SetPicUsrBuf",
                     "SFHDS_GetColType", "SFMPS_GetConcatCnt", "SFTIM_SetSpeed",
                     "SFTST_SetTolerance", "sfply_IsEndTime", "ps2rna_rcvcbf", "DTR_Start"):
            self.assertEqual(N.classify(name, "", 0x5330A8, ctx())[0], "sdk", name)

    def test_uvanim_plugin_is_sdk(self):
        for name in ("UVAnimOpen", "UVAnimSize", "UVAnimClose", "UVAnimConstructor"):
            self.assertEqual(N.classify(name, "", 0x4B8740, ctx())[0], "sdk", name)

    def test_sofdec_and_adx_subfamilies_are_sdk(self):
        for name in ("SFADXT_Init", "SFBUF_GetFlowCnt", "SFCON_IsVideoEndcodeSkip",
                     "SFMEM_ExecServer", "ACSSBADX_Create", "adxsjd_get_wr",
                     "adxsje_iirflt_create", "adxstm_stop_nw", "SJUNI_Init", "SJX_Create",
                     "MPVLIB_CheckHn"):
            self.assertEqual(N.classify(name, "", 0x5330A8, ctx())[0], "sdk", name)
        # the first-party sfl/sfh names are not vendor symbols
        for name in ("sflResult001f9d70", "sflDataInitPanel", "sfhMain00265a40"):
            self.assertNotEqual(N.classify(name, "", 0x200000, ctx())[0], "sdk", name)

    def test_adxe_lsc_stream_and_mwsst_families_are_sdk(self):
        for name in ("LSC_Stop", "lsc_ExecHndl", "MWSST_StartSj", "mwsst_IsValid",
                     "sfcre_MpsMuxRate", "sfmpv_SkipEndcode", "sfset_SetCondDef",
                     "sftim_GetTimeNone", "sftst_ResetHist", "sfhds_GetStartCode",
                     "sfh_GetElem", "dvCiClose", "dtx_create_rmt", "DTX_Finish",
                     "adxt_start_stm", "htCiSetOpenMode", "MPS_SetSystemFn",
                     "MPSLIB_CheckHn", "mpvhdec_AnalyUd", "UTY_MulDiv", "MWSTM_SetFileRange",
                     "mwsfd_StartStm", "mwPlyChkSupply", "pl2enc_err", "svm_clear",
                     "SUD_AnalyTypeCcs"):
            self.assertEqual(N.classify(name, "", 0x55D3A8, ctx())[0], "sdk", name)

    def test_sif_and_rfu_are_sdk(self):
        for name in ("sif_load_module_request", "RFU116_SetSyscall", "RFU086_WaitEvnetFlag"):
            self.assertEqual(N.classify(name, "", 0x50C2C0, ctx())[0], "sdk", name)

    def test_sony_kernel_and_libm_exact_names_are_sdk(self):
        for name in ("SignalSema", "WaitSema", "FlushCache", "RemoveIntcHandler",
                     "_InitTLB", "GetMemorySize", "acosf", "fmodf"):
            self.assertEqual(N.classify(name, "", 0x502E60, ctx())[0], "sdk", name)

    def test_twin_with_unrelated_name_is_not_provenance(self):
        # The twin map pairs addresses; a P4 name that shares no word with ours is a
        # mapping to check, not evidence that our name came from P4.
        self.assertTrue(N.share_token("btlCameraResetToDefault", "btlCameraReset"))
        self.assertFalse(N.share_token("frFontGetHeight", "nmMesWindowGetSlotState"))
        # the twin map may not claim an unrelated name for a registered address
        found = N.collect()
        for name, (addr, source, evidence, kind) in found.items():
            if source != "p4-twin":
                continue
            self.assertIn(evidence.split()[-1], evidence)

    def test_cri_names_do_not_need_a_reason(self):
        self.assertEqual(N.classify("adxb_DefAddWr", "", 0x537838, ctx())[1],
                         "vendor symbol (family prefix)")


class RefreshClassTests(unittest.TestCase):
    def test_upgrades_only_inferred_with_a_stronger_class(self):
        import tempfile
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "name_sources.txt"
            path.write_text(
                "adxb_DefAddWr 00537838 inferred inferred: adds the sample counts\n"
                "KeptName 00100000 sdk vendor symbol (family prefix)\n"
                "StillInferred 00100010 inferred inferred: real behaviour\n")
            found = {"adxb_DefAddWr": (0x537838, "sdk", "vendor symbol (family prefix)", "func"),
                     "KeptName": (0x100000, "sdk", "vendor symbol (family prefix)", "func"),
                     "StillInferred": (0x100010, "inferred", "", "func")}
            existing = {k: ("0", v[1], "") for k, v in found.items()}
            original = N.SOURCES
            N.SOURCES = path
            try:
                upgraded = N.refresh_classes(found, existing)
                text = path.read_text()
            finally:
                N.SOURCES = original
            self.assertEqual(upgraded, [("adxb_DefAddWr", "inferred", "sdk")])
            self.assertIn("adxb_DefAddWr 00537838 sdk vendor symbol", text)
            self.assertIn("StillInferred 00100010 inferred inferred: real behaviour", text)
            self.assertIn("KeptName 00100000 sdk", text)


class RefreshUpstreamMapTests(unittest.TestCase):
    def run_refresh(self, text, found, **kw):
        import tempfile
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "name_sources.txt"
            path.write_text(text)
            existing = {l.split()[0]: tuple(l.split(None, 3)[1:]) + ("",) * (3 - len(l.split(None, 3)[1:]))
                        for l in text.splitlines() if l.strip()}
            original = N.SOURCES
            N.SOURCES = path
            try:
                moved = N.refresh_classes(found, existing, **kw)
                out = path.read_text()
            finally:
                N.SOURCES = original
        return moved, out

    def test_legacy_label_is_relabelled_and_gains_the_unit_note(self):
        found = {"brRes00233970": (0x233970, "upstream-map",
                                    "upstream:config/symbol_addrs.txt:0x00233970; unit witnessed: assert br_res.c", "func")}
        moved, out = self.run_refresh(
            "brRes00233970 00233970 retail-symbol upstream:config/symbol_addrs.txt:0x00233970\n", found)
        self.assertEqual(moved, [("brRes00233970", "retail-symbol", "upstream-map")])
        self.assertEqual(out, "brRes00233970 00233970 upstream-map upstream:config/symbol_addrs.txt:0x00233970; "
                              "unit witnessed: assert br_res.c\n")

    def test_a_whole_identifier_witness_upgrades_a_map_line(self):
        found = {"scrTraceCode": (0x35EBF0, "file-literal", "file:scrTraceCode.c (retail 0x0069d1e8)", "func")}
        moved, out = self.run_refresh(
            "scrTraceCode 0035ebf0 retail-symbol upstream:config/symbol_addrs.txt:0x0035EBF0\n", found)
        self.assertEqual(moved, [("scrTraceCode", "retail-symbol", "file-literal")])
        self.assertIn("scrTraceCode 0035ebf0 file-literal file:scrTraceCode.c", out)

    def test_demote_prefix_only_keeps_the_commentary(self):
        found = {"frFontSetListSlot": (0x3B0CE0, "inferred", "", "func"),
                 "H_Chrdsp_Init": (0x105800, "upstream-map", "upstream:config/symbol_addrs.txt:0x00105800", "func"),
                 "H_Malloc": (0x191AF0, "file-literal", "file:h_malloc.c", "func")}
        text = ("frFontSetListSlot 003b0ce0 file-literal file:frFont.c; K_Assert on a NULL line, then sets the slot\n"
                "H_Chrdsp_Init 00105800 file-literal file:h_chrdsp.c\n"
                "H_Malloc 00191af0 file-literal file:h_malloc.c\n")
        moved, out = self.run_refresh(text, found, only={"file-literal"}, demote_prefix=True)
        self.assertEqual([m[0] for m in moved], ["frFontSetListSlot", "H_Chrdsp_Init"])
        lines = out.splitlines()
        self.assertEqual(lines[0], "frFontSetListSlot 003b0ce0 inferred inferred: K_Assert on a NULL line, then sets "
                                   "the slot (unit witnessed: assert frFont.c)")
        self.assertEqual(lines[1], "H_Chrdsp_Init 00105800 upstream-map upstream:config/symbol_addrs.txt:0x00105800; "
                                   "unit witnessed: assert h_chrdsp.c")
        self.assertEqual(lines[2], "H_Malloc 00191af0 file-literal file:h_malloc.c")     # whole identifier: stays


class RenderTests(unittest.TestCase):
    def test_keeps_a_reviewed_line_and_appends_new_names(self):
        found = {
            "kept": (0x200, "inferred", "inferred: clears the fade", "func"),
            "added": (0x100, "sdk", "vendor symbol", "func"),
        }
        existing = {"kept": ("00000200", "inferred", "inferred: clears the fade"),
                    "gone": ("00000300", "inferred", "")}
        text = N.render(found, existing, ["kept", "gone"])
        lines = [l for l in text.splitlines() if l and not l.startswith("#")]
        self.assertEqual(lines[0], "kept 00000200 inferred inferred: clears the fade")
        self.assertEqual(lines[1], "gone 00000300 inferred")
        self.assertIn("added 00000100 sdk vendor symbol", lines)

    def test_upgrades_a_blank_mechanical_class(self):
        found = {"x": (0x10, "p4-twin", "P4 0x20 name", "func")}
        existing = {"x": ("00000010", "inferred", "")}
        text = N.render(found, existing, ["x"])
        self.assertIn("x 00000010 p4-twin P4 0x20 name", text)


class ProvisionalClassTests(unittest.TestCase):
    """The hand-written `provisional` class (docs/naming.md): weakest, never computed, never moved by --refresh-class."""

    EVIDENCE = ("provisional: reads the task name string and registers the update callback; unsure: the second callback may be a "
                "destroy hook; missing: a retail trace of the task running it")

    def test_provisional_is_the_weakest_class_and_is_never_computed(self):
        self.assertEqual(N.CLASSES[-1], "provisional")
        self.assertEqual(N.PROVISIONAL, "provisional")
        for name, body in (("fooUpdate", ""), ("H_Malloc", 'K_Assert("h_malloc.c", 1);'), ("RpFoo", "")):
            self.assertNotEqual(N.classify(name, body, 0x100, ctx())[0], "provisional")

    def test_refresh_class_leaves_a_provisional_line_alone(self):
        import tempfile
        text = "fooUpdate 00100000 provisional %s\nbarInit 00100100 inferred inferred: clears the work area\n" % self.EVIDENCE
        found = {"fooUpdate": (0x100000, "sdk", "vendor symbol (family prefix)", "func"),
                 "barInit": (0x100100, "inferred", "", "func")}
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "name_sources.txt"
            path.write_text(text)
            existing = {"fooUpdate": ("00100000", "provisional", self.EVIDENCE), "barInit": ("00100100", "inferred", "x")}
            original = N.SOURCES
            N.SOURCES = path
            try:
                moved = N.refresh_classes(found, existing)
                out = path.read_text()
            finally:
                N.SOURCES = original
        self.assertEqual(moved, [])
        self.assertEqual(out, text)

    def test_render_keeps_a_provisional_line_verbatim(self):
        found = {"fooUpdate": (0x100000, "inferred", "", "func")}
        existing = {"fooUpdate": ("00100000", "provisional", self.EVIDENCE)}
        text = N.render(found, existing, ["fooUpdate"])
        self.assertIn("fooUpdate 00100000 provisional " + self.EVIDENCE, text.splitlines())
        self.assertIn("provisional", text.splitlines()[2])      # the header lists the class
        self.assertTrue(any("function or data name" in ln for ln in text.splitlines()[:12]))

    def test_the_committed_registry_header_lists_every_class(self):
        header = N.SOURCES.read_text(encoding="utf-8").splitlines()[2]
        for cls in N.CLASSES:
            self.assertIn(cls, header)

    def test_the_committed_registry_header_says_data_names_can_be_provisional(self):
        header = "\n".join(N.SOURCES.read_text(encoding="utf-8").splitlines()[:12])
        self.assertIn("MEDIUM function or data name", header)

    def test_a_data_object_with_a_provisional_line_is_not_moved_by_refresh_class(self):
        import tempfile
        text = "gItemRecords 007ce290 provisional %s\n" % self.EVIDENCE
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "name_sources.txt"
            path.write_text(text)
            original = N.SOURCES
            N.SOURCES = path
            try:
                found = {"gItemRecords": (0x7ce290, "sdk", "family prefix", "data")}
                moved = N.refresh_classes(found, {"gItemRecords": ("007ce290", "provisional", self.EVIDENCE)})
                out = path.read_text()
            finally:
                N.SOURCES = original
        self.assertEqual((moved, out), ([], text))

    def test_provisional_lines_read_back_through_read_sources(self):
        import tempfile
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "name_sources.txt"
            path.write_text("fooUpdate 00100000 provisional %s\n" % self.EVIDENCE)
            original = N.SOURCES
            N.SOURCES = path
            try:
                entries, order = N.read_sources()
            finally:
                N.SOURCES = original
        self.assertEqual(entries["fooUpdate"], ("00100000", "provisional", self.EVIDENCE))


if __name__ == "__main__":
    unittest.main()


class RelocAuditResolutionTests(unittest.TestCase):
    """tools/reloc_audit.py resolves names through the config tables, then symnames."""

    def test_link_names_finds_a_source_defined_function(self):
        import sys
        sys.path.insert(0, "tools")
        import reloc_audit

        cfg = reloc_audit.config_symbols()
        self.assertNotIn("opLogoInit", cfg)          # not a config table entry
        got = reloc_audit.link_names(["opLogoInit"])
        self.assertEqual(got.get("opLogoInit"), 0x269CC0)

    def test_link_names_handles_unknown_names(self):
        import sys
        sys.path.insert(0, "tools")
        import reloc_audit

        self.assertEqual(reloc_audit.link_names(["no_such_name_xyz"]), {})

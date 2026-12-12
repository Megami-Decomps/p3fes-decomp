#!/usr/bin/env python3
"""tools/lit_inline.py: gp-relative placeholder names and scalar char objects whose address is a string."""
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))

if not (Path(__file__).resolve().parents[1] / "image.bin").is_file():
    raise unittest.SkipTest("needs image.bin, which configure.py extracts from your own retail SLUS_216.21")

import lit_inline as L  # noqa: E402


class GpNameTests(unittest.TestCase):
    def test_a_gp_relative_name_is_the_gp_plus_its_signed_offset(self):
        self.assertEqual(L.name_address("gp0xffff9484"), 0x7CC174)
        self.assertEqual(L.name_address("uGpffffb59c"), 0x7CE28C)
        self.assertEqual(L.name_address("D_007CC174"), 0x7CC174)

    def test_a_scalar_char_whose_address_is_taken_becomes_the_literal(self):
        text = "extern u8 gp0xffff9484;\nvoid f(void) { puts(&gp0xffff9484); }\n"
        names = L.plan(text, "src/not_a_real_unit.c")
        self.assertEqual(names, [("gp0xffff9484", b"%s")])
        out = L.apply(text, names)
        self.assertIn('puts("%s")', out)
        self.assertNotIn("gp0x", out)

    def test_a_scalar_read_by_value_is_a_variable_and_stays(self):
        text = "extern u8 gp0xffff9484;\nvoid f(void) { x = gp0xffff9484; }\n"
        self.assertEqual(L.plan(text, "src/not_a_real_unit.c"), [])


class BinaryObjectTests(unittest.TestCase):
    def test_an_object_that_starts_with_a_control_byte_is_not_a_string(self):
        # 0x6935c0 is a 0x127-byte BMD message file (07 00 00 00 | size | "MSG1" ...): its first bytes read as the one-byte text "\007"
        text = "extern char DAT_006935c0[];\nvoid f(void) { nmMesWindowOpenCurrent(DAT_006935c0); }\n"
        self.assertEqual(L.read_string(0x6935C0), b"\x07")
        self.assertEqual(L.plan(text, "src/not_a_real_unit.c"), [])


class UnityTests(unittest.TestCase):
    """A unity declares a string in the unit's file and uses it in a part (docs/tu_split.md)."""

    MAIN = "extern const char D_005DBCA0[];\n"
    PART = "void f(void) { H_Cdvd_Request(D_005DBCA0, 0); }\n"

    def test_the_plan_needs_the_declaration_and_the_uses_together(self):
        self.assertEqual(L.plan(self.MAIN, "src/not_a_real_unit.c"), [])
        self.assertEqual(L.plan(self.PART, "src/not_a_real_unit.c"), [])
        names = L.plan(self.MAIN + self.PART, "src/not_a_real_unit.c")
        self.assertEqual(names, [("D_005DBCA0", b"camp/datMixraidHelp.bmd")])
        self.assertEqual(L.apply(self.MAIN, names).strip(), "")
        self.assertIn('H_Cdvd_Request("camp/datMixraidHelp.bmd", 0)', L.apply(self.PART, names))

    def test_a_file_outside_the_sources_is_its_own_unit(self):
        self.assertEqual(L.unit_files_of(Path("not_a_source.c")), [Path("not_a_source.c").resolve()])

    def test_a_unit_lists_its_parts(self):
        part = Path(__file__).resolve().parents[1] / "src" / "Camp" / "_h_camp_status.c"
        names = [p.name for p in L.unit_files_of(part)]
        self.assertEqual(names[0], "h_camp.c")
        self.assertIn("_h_camp_status.c", names)

    def test_apply_rewrites_every_file_of_the_unit_and_keeps_each_line_ending(self):
        import io
        import tempfile
        from contextlib import redirect_stdout
        from unittest import mock

        with tempfile.TemporaryDirectory() as d:
            main, part = Path(d) / "main.c", Path(d) / "_part.c"
            main.write_bytes(self.MAIN.replace("\n", "\r\n").encode("latin-1"))
            part.write_bytes(self.PART.encode("latin-1"))
            with mock.patch.object(L, "unit_files_of", return_value=[main, part]):
                with redirect_stdout(io.StringIO()) as out:
                    self.assertEqual(L.main([str(part), "--apply"]), 0)
            self.assertIn("1 names", out.getvalue())
            self.assertEqual(main.read_bytes(), b"")
            self.assertEqual(part.read_bytes(), b'void f(void) { H_Cdvd_Request("camp/datMixraidHelp.bmd", 0); }\n')


if __name__ == "__main__":
    unittest.main()

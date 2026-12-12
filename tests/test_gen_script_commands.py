"""COMM index checks; only the checkout integration test needs the retail executable."""
import os
import re
import struct
import sys
import unittest
from pathlib import Path
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import gen_script_commands as commands  # noqa: E402


class ScriptCommandTests(unittest.TestCase):
    @unittest.skipUnless(os.environ.get("P3_RETAIL_ELF"), "set P3_RETAIL_ELF to check the committed COMM index")
    def test_committed_index_is_current(self):
        self.assertEqual(commands.main(["--check"]), 0,
                         "check P3_RETAIL_ELF and rerun python tools/gen_script_commands.py")

    def test_index_matches_documented_dispatch_without_elf(self):
        # The data-tables generator separately checks the C links in this inventory.
        # Use its reviewed addresses and pop counts, but resolve names and provenance
        # from source as usual so even a checkout without retail detects stale rows.
        inventory = commands.ROOT / "config/data_tables/data-tables-ai.md.in"
        slots = re.findall(r"^\| COMM (\d+) \| (\d+) \| ([0-9a-fA-F]{8}) \|", inventory.read_text(encoding="utf-8"), re.M)
        self.assertEqual([int(slot) for slot, _, _ in slots], list(range(502)))
        rows = [(int(target, 16), int(pop)) for _, pop, target in slots]
        with patch.object(commands, "dispatch_rows", return_value=rows):
            self.assertEqual(commands.main(["--check"]), 0)

    def test_literal_words_are_not_commands(self):
        bf = bytearray(0x64)
        bf[8:12] = b"FLW0"
        struct.pack_into("<4I", bf, 0x40, 2, 4, 5, 0x50)
        for i, pair in enumerate([(0, 0), (8, 29), (1, 0), (8, 30), (8, 305)]):
            struct.pack_into("<Hh", bf, 0x50 + i * 4, *pair)
        self.assertEqual(list(commands.comm_sites("fixture", bf)), [(305, 0x60)])

    def test_check_catches_rename_and_review_without_writing(self):
        target = 0x123450
        rows = [(target, 1)] * 502
        rows[29] = (0, 2)
        names = {target: ("oldName", "inferred", "-")}
        with patch.object(commands, "dispatch_rows", return_value=rows), \
                patch.object(commands, "handler_names", return_value=names), \
                patch.object(commands, "OUTPUT") as output, patch("sys.stderr"):
            output.is_file.return_value = True
            data = commands.generate()[output]
            self.assertIn(b"\n29\t0x7b9398\t0x0\t-\t-\t-\t2\t0\t0\t-\n", data)
            output.read_bytes.return_value = data
            self.assertEqual(commands.main(["--check"]), 0)
            for change in [("newName", "inferred", "-"), ("oldName", "inferred", "right"),
                           ("oldName", "upstream-map", "-")]:
                names[target] = change
                self.assertEqual(commands.main(["--check"]), 1)
            output.write_bytes.assert_not_called()

    def test_field_site_needs_a_handler(self):
        rows = [(0x123450, 1)] * 502
        rows[305] = (0, 0)
        with self.assertRaisesRegex(ValueError, "null COMM 305"):
            commands.field_usage(rows, {"fixture": [[305, 1, 1, 0x60]]})

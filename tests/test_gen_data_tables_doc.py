"""Check the committed data-table pages with the generator's read-only gate."""
import subprocess
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


class DataTablesDocTests(unittest.TestCase):
    def test_generated_pages_are_current(self):
        result = subprocess.run(
            [sys.executable, str(ROOT / "tools" / "gen_data_tables_doc.py"), "--check"],
            cwd=ROOT, capture_output=True, text=True,
        )
        self.assertEqual(result.returncode, 0, result.stdout + result.stderr)

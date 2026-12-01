"""tools/eol_check.py: lines a change adds must end like the file did; a file that only lost lines is never reported."""
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

TOOL = Path(__file__).resolve().parents[1] / 'tools' / 'eol_check.py'


def git(cwd, *args):
    subprocess.run(['git', *args], cwd=cwd, check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


class EolCheck(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.dir = Path(self.tmp.name)
        git(self.dir, 'init', '-q')
        git(self.dir, 'config', 'user.email', 't@t')
        git(self.dir, 'config', 'user.name', 't')
        git(self.dir, 'config', 'core.autocrlf', 'false')
        (self.dir / 'lf.h').write_bytes(b'a\nb\nc\nd\n' * 20)
        (self.dir / 'crlf.c').write_bytes(b'a\r\nb\r\nc\r\nd\r\n' * 20)
        (self.dir / 'mixed.c').write_bytes(b'a\r\nb\nc\r\nd\n' * 10)
        git(self.dir, 'add', '.')
        git(self.dir, 'commit', '-q', '-m', 'base')

    def tearDown(self):
        self.tmp.cleanup()

    def run_tool(self):
        p = subprocess.run([sys.executable, str(TOOL), 'HEAD'], cwd=self.dir, stdout=subprocess.PIPE, universal_newlines=True)
        return p.returncode, p.stdout

    def test_clean(self):
        (self.dir / 'lf.h').write_bytes(b'a\nb\nc\nd\n' * 20 + b'e\n')
        (self.dir / 'crlf.c').write_bytes(b'a\r\nb\r\nc\r\nd\r\n' * 20 + b'e\r\n')
        rc, out = self.run_tool()
        self.assertEqual(rc, 0, out)

    def test_lf_file_gains_crlf(self):
        (self.dir / 'lf.h').write_bytes(b'a\nb\nc\nd\n' * 20 + b'e\r\n')
        rc, out = self.run_tool()
        self.assertEqual(rc, 1)
        self.assertIn('lf.h', out)

    def test_crlf_file_gains_lf(self):
        (self.dir / 'crlf.c').write_bytes(b'a\r\nb\r\nc\r\nd\r\n' * 20 + b'e\n')
        rc, out = self.run_tool()
        self.assertEqual(rc, 1)
        self.assertIn('crlf.c', out)

    def test_shrinking_file_is_not_reported(self):
        (self.dir / 'lf.h').write_bytes(b'a\nb\n')
        (self.dir / 'crlf.c').write_bytes(b'a\r\n')
        rc, out = self.run_tool()
        self.assertEqual(rc, 0, out)

    def test_wholesale_conversion_of_a_mixed_file(self):
        (self.dir / 'mixed.c').write_bytes(b'a\nb\nc\nd\n' * 10)
        rc, out = self.run_tool()
        self.assertEqual(rc, 1)
        self.assertIn('mixed.c', out)


if __name__ == '__main__':
    unittest.main()

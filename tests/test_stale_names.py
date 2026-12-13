"""tools/stale_names.py: a renamed identifier must not survive in prose, templates, tool docstrings or comments."""
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import stale_names as sn  # noqa: E402


def make_tree(files):
    """A throwaway repository tree: {relative path: text}."""
    tmp = tempfile.TemporaryDirectory()
    root = Path(tmp.name)
    for rel, text in files.items():
        path = root / rel
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding='utf-8', newline='\n')
    return tmp, root


BASE = {
    'src/a.c': '// FUN_00100000\nvoid newName(void) { }\n',
    'include/a.h': 'void newName(void);\n',
    'config/rename_history.tsv': '# header\noldName\tnewName\tgate-1\ngoneField\t-\tgate-1\n',
}


class StaleNames(unittest.TestCase):
    def check(self, extra, drop=()):
        files = {k: v for k, v in BASE.items() if k not in drop}
        files.update(extra)
        tmp, root = make_tree(files)
        self.addCleanup(tmp.cleanup)
        return sn.check(root)

    def test_clean_tree(self):
        self.assertEqual(self.check({'docs/guide.md': 'Call `newName` first.\n'}), [])

    def test_doc_mentions_old_name(self):
        found = self.check({'docs/guide.md': 'intro\nCall `oldName` first.\n'})
        self.assertEqual([(f[0], f[1], f[2], f[3]) for f in found], [('docs/guide.md', 2, 'oldName', 'newName')])

    def test_old_name_without_replacement(self):
        found = self.check({'docs/guide.md': 'The field goneField holds it.\n'})
        self.assertEqual([(f[2], f[3]) for f in found], [('goneField', '-')])

    def test_template_and_readme_are_scanned(self):
        found = self.check({'config/data_tables/page.md.in': '| `oldName` |\n', 'README.md': 'see oldName\n'})
        self.assertEqual(sorted(f[0] for f in found), ['README.md', 'config/data_tables/page.md.in'])

    def test_lane_notes_stay_as_written(self):
        self.assertEqual(self.check({'docs/notes/x-notes.md': 'renamed oldName here\nand oldName again\n'}), [])

    def test_c_comments_are_scanned_code_is_not(self):
        found = self.check({'src/b.c': '/* the callee oldName\n * continues */\nint x; // see oldName\nchar* s = "oldName";\n'})
        self.assertEqual([(f[0], f[1]) for f in found], [('src/b.c', 1), ('src/b.c', 3)])

    def test_python_comments_and_docstrings_are_scanned(self):
        found = self.check({'tools/t.py': '"""Docstring with oldName."""\n# comment oldName\nx = "oldName"\n'})
        self.assertEqual([(f[0], f[1]) for f in found], [('tools/t.py', 1), ('tools/t.py', 2)])

    def test_name_still_spelled_by_code_is_not_stale(self):
        self.assertEqual(self.check({'src/b.c': 'void oldName(void) { }\n', 'docs/guide.md': 'Call oldName.\n'}), [])

    def test_name_registered_as_symbol_or_file_is_not_stale(self):
        self.assertEqual(self.check({'config/symbol_addrs.txt': 'oldName = 0x00100000; // type:func\n',
                                     'docs/guide.md': 'Call oldName.\n'}), [])
        self.assertEqual(self.check({'src/oldName.c': '', 'docs/guide.md': 'See oldName.c.\n'}), [])

    def test_history_wording_is_exempt(self):
        text = 'oldName is now newName (formerly oldName).\nThe old name oldName was removed.\nthe proposed oldName is not applied\n'
        self.assertEqual(self.check({'docs/guide.md': text}), [])

    def test_allow_list(self):
        allow = 'docs/dated.md | * | dated log\ndocs/guide.md | oldName | example\n'
        found = self.check({'config/stale_names_allow.txt': allow, 'docs/dated.md': 'oldName goneField\n',
                            'docs/guide.md': 'oldName and goneField\n'})
        self.assertEqual([(f[0], f[2]) for f in found], [('docs/guide.md', 'goneField')])

    def test_malformed_files_fail_loudly(self):
        tmp, root = make_tree({'config/rename_history.tsv': 'not an identifier!\tx\n'})
        self.addCleanup(tmp.cleanup)
        with self.assertRaises(ValueError):
            sn.load_history(root)
        tmp, root = make_tree({'config/stale_names_allow.txt': 'only | two\n'})
        self.addCleanup(tmp.cleanup)
        with self.assertRaises(ValueError):
            sn.load_allow(root)

    def test_specific_names_only(self):
        for name in ('lastTickFrame', 'BTL_FLAG_X', 'func_0010d950', 'brRes00233970'):
            self.assertTrue(sn.specific(name), name)
        for name in ('pointer', 'Panel', 'ok', 'x8000000', 'param4', 'FUN_00100000', 'abc'):
            self.assertFalse(sn.specific(name), name)

    def test_word_diff_pairs(self):
        diff = ('diff --git a/src/a.c b/src/a.c\n@@ -1 +1 @@\n void\n-oldName\n+newName\n (\n-first\n-second\n+one\n~\n'
                '@@ -5 +5 @@\n-lonely\n~\n+two\n+three\n')
        self.assertEqual(sn.parse_word_diff(diff), {('oldName', 'newName'): 1})

    def test_write_history_keeps_existing_rows(self):
        tmp, root = make_tree({'config/rename_history.tsv': '# h\noldName\tkept\tg1\n'})
        self.addCleanup(tmp.cleanup)
        self.assertEqual(sn.write_history(root, {'oldName': 'other', 'secondName': 'third'}, 'g2'), 1)
        history = sn.load_history(root)
        self.assertEqual(history['oldName'], ('kept', 'g1'))
        self.assertEqual(history['secondName'], ('third', 'g2'))

    @unittest.skipUnless(shutil.which('git'), 'needs git')
    def test_pending_rename_is_mined_from_git(self):
        tmp, root = make_tree({'src/a.c': '// the helper oldHelperName is documented\nvoid oldHelperName(void) { }\nint commentOnlyWord;\n',
                               'docs/guide.md': 'Call oldHelperName and commentOnlyWord.\n'})
        self.addCleanup(tmp.cleanup)
        git = ['git', '-c', 'user.email=t@example.com', '-c', 'user.name=t', '-C', str(root)]
        subprocess.run(git + ['init', '-q'], check=True)
        subprocess.run(git + ['add', '-A'], check=True)
        subprocess.run(git + ['commit', '-q', '-m', 'base'], check=True)
        rev = subprocess.run(git + ['rev-parse', 'HEAD'], stdout=subprocess.PIPE, check=True).stdout.decode().strip()
        (root / 'config').mkdir()
        (root / 'config/rename_history.tsv').write_text(f'# mined-through: {rev}\n', encoding='utf-8')
        self.assertEqual(sn.mined_through(root), rev)
        self.assertEqual(sn.check(root, pending=True), [])
        # the lane renames the function (uncommitted) and rewords a comment: only the code identifier counts
        (root / 'src/a.c').write_text('// the helper newHelperName is documented\nvoid newHelperName(void) { }\nint commentOnlyWord;\n',
                                      encoding='utf-8', newline='\n')
        self.assertEqual(sn.check(root), [])
        found = sn.check(root, pending=True)
        self.assertEqual([(f[0], f[2], f[3], f[4]) for f in found], [('docs/guide.md', 'oldHelperName', 'newHelperName', 'pending')])
        # --mine --write records it and moves the marker
        self.assertEqual(sn.write_history(root, {o: n for o, (n, _) in sn.mine(rev, root, None).items()}, 'lane', 'abcdef1234'), 1)
        self.assertEqual(sn.mined_through(root), 'abcdef1234')
        self.assertEqual([f[2] for f in sn.check(root)], ['oldHelperName'])

    def test_missing_revision_skips_pending(self):
        tmp, root = make_tree({'config/rename_history.tsv': '# mined-through: 0123456789abcdef\n', 'src/a.c': 'int x;\n'})
        self.addCleanup(tmp.cleanup)
        self.assertEqual(sn.pending_renames(root), {})

    def test_repository_has_no_stale_names(self):
        """The gate itself: docs, templates, tool docstrings and comments of this tree spell no renamed-away identifier."""
        findings = sn.check(sn.ROOT)
        self.assertEqual(findings, [], '\n'.join(f'{f[0]}:{f[1]}: {f[2]} -> {f[3]}' for f in findings[:20]))

    def test_history_rows_are_identifiers_with_replacements_that_exist(self):
        history = sn.load_history(sn.ROOT)
        self.assertGreater(len(history), 1000)
        alive = sn.current_names(sn.ROOT)
        missing = [(old, new) for old, (new, _) in history.items() if new != '-' and new not in alive]
        # a replacement that was itself renamed later is fine; most must still exist
        self.assertLess(len(missing), len(history) // 4, missing[:10])


if __name__ == '__main__':
    unittest.main()

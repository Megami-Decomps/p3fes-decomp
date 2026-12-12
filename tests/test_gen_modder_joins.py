"""Public checks run even on CI without retail inputs."""
import os
from pathlib import Path
import re
import sys
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import gen_modder_joins as joins  # noqa: E402


class ModderJoins(unittest.TestCase):
    def test_offline(self):
        with patch.dict(os.environ, P3_RETAIL_ELF=''):
            self.assertEqual(joins.main(['--check']), 0)

    @unittest.skipUnless(os.environ.get('P3_RETAIL_ELF'), 'requires the retail ELF')
    def test_elf(self):
        self.assertEqual(joins.main(['--check']), 0)

    @unittest.skipUnless(os.environ.get('P3_BINDING_ISO'), 'requires the US disc')
    def test_disc(self):
        with patch.object(joins, 'DETAILS') as private:
            self.assertEqual(joins.main(['--iso', os.environ['P3_BINDING_ISO'], '--check']), 0)
            private.write_bytes.assert_not_called()

    def test_stale_disc_site_fails_offline_without_writing(self):
        data = joins.OUTPUT.read_bytes()
        with patch.dict(os.environ, P3_RETAIL_ELF=''), patch.object(joins, 'OUTPUT') as public:
            public.read_bytes.return_value = data.replace(b'\taward\t0x5c2\t', b'\taward\t0x5c3\t', 1)
            self.assertNotEqual(data, public.read_bytes.return_value)
            self.assertEqual(joins.main(['--check']), 1)
            public.write_bytes.assert_not_called()

    def test_pair_lookup_checked_against_source(self):
        index = joins.Index(None)
        index.entries[1], index.entries[2] = index.entries[2], index.entries[1]
        with self.assertRaisesRegex(ValueError, 'stratum row'):
            joins.validate(index, joins.OUTPUT.read_bytes())

    def test_private_values_are_opt_in(self):
        index = joins.Index(None)
        put = index.bank('test', 'synthetic', b'')
        put('example', 0, row=1, operand=2, baseExp=3, weight=4, maximum=5, arg0=6, newField=7)
        self.assertEqual(index.lines[-1].split('\t')[-1], 'row=1;operand=2')
        self.assertIn('newField=7', index.details[-1])
        with self.assertRaisesRegex(ValueError, 'only numeric'):
            put('example', 0, row='text')
        data = joins.OUTPUT.read_text(encoding='ascii')
        self.assertNotRegex(data, r'(?:baseExp|minimum|maximum|status|weight|pickupCount|objectCount|reactionScore|cutoff\d|arg\d)=')

    def test_counts_and_operand_coordinates(self):
        rows = list(joins.tsv('modder-joins'))
        self.assertEqual(len(rows), 240)
        for kind, count in [('wrapper', 14), ('hp', 18), ('terminal', 28), ('selection', 34), ('award', 10)]:
            self.assertEqual(sum(row['kind'] == kind for row in rows), count)
        for row in rows:
            if row['kind'] == 'hp':
                fields = dict(item.split('=') for item in row['joins'].split(';'))
                self.assertEqual(int(fields['operand']), int(row['offset_or_va'], 16) - 6)
                self.assertEqual(int(fields['tableOperand']), int(fields['operand']) + 0xdc84)

    def test_guide_links(self):
        guide = joins.ROOT / 'docs/modder-joins.md'
        text = guide.read_text(encoding='utf-8')
        headings = {s.lower().replace(' ', '-') for s in re.findall(r'^## (.+)$', text, re.M)}
        for target in re.findall(r'\]\(([^)]+)\)', text):
            if target.startswith('#'):
                self.assertIn(target[1:], headings)
            else:
                self.assertTrue((guide.parent / target).is_file(), target)

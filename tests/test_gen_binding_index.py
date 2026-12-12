"""The source check is mandatory even without private retail inputs."""
import csv
import io
import os
from pathlib import Path
import re
import struct
import sys
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
import binding_disc as disc  # noqa: E402
import gen_binding_index as index  # noqa: E402


class BindingIndex(unittest.TestCase):
    def test_source_only_check(self):
        with patch.dict(os.environ, P3_RETAIL_ELF=''):
            self.assertEqual(index.main(['--check']), 0)

    @unittest.skipUnless(os.environ.get('P3_RETAIL_ELF'), 'requires the retail ELF')
    def test_retail_cells_and_values(self):
        self.assertEqual(index.main(['--check']), 0)

    @unittest.skipUnless(os.environ.get('P3_BINDING_ISO'), 'requires the US disc')
    def test_retail_disc_joins(self):
        self.assertEqual(index.main(['--iso', os.environ['P3_BINDING_ISO'], '--check']), 0)

    def test_source_drift_fails_without_writing(self):
        actual = index.OUTPUT.read_bytes()
        with patch.dict(os.environ, P3_RETAIL_ELF=''), patch.object(index, 'OUTPUT') as output:
            output.read_bytes.return_value = actual.replace(b'fclCombineLoadNodeInit', b'staleName')
            self.assertNotEqual(output.read_bytes.return_value, actual)
            self.assertEqual(index.main(['--check']), 1)
            output.write_bytes.assert_not_called()

    def test_census_and_null_slots(self):
        with index.OUTPUT.open(encoding='utf-8') as stream:
            rows = list(csv.DictReader(stream, delimiter='\t'))
        self.assertEqual(len({r['cell_va'] for r in rows}), 919)
        effects = [r for r in rows if r['table'] == 'gEffectRecordCallbacks']
        self.assertEqual(len(effects), 32 * 13)
        live = [r for r in effects if r['symbol'] != 'NULL']
        self.assertEqual((len(live), len({r['target_va'] for r in live})), (375, 202))
        with index.SUMMARY.open() as stream:
            counts = {r['join']: int(r['rows']) for r in csv.DictReader(stream, delimiter='\t')}
        self.assertEqual(len(counts), 39)
        self.assertEqual(counts['pairs'], 3 * (22 * 23 // 2))
        self.assertEqual(counts['weighted'], 2 * 336 * 3 * 5)
        self.assertEqual(counts['learn'], 2 * 256 * 16)

    def test_rank_is_inclusive(self):
        self.assertEqual(list(index.rank_ranges([40, 30, 20, 10])), [(0, 40), (41, 70), (71, 90), (91, 99)])
        with self.assertRaises(ValueError):
            list(index.rank_ranges([45, 54]))

    def test_answer_copy_order(self):
        self.assertEqual(index.answer_source('Weapon', 7, 20), ('Voice', 10, 22))
        self.assertEqual(index.answer_source('Voice', 7, 20), ('Weapon', 5, 22))
        self.assertEqual(index.answer_source('Weapon', 7, 23), ('Weapon', 7, 23))

    def test_member_bounds_and_alignment(self):
        data = struct.pack('<I3s9xI4s8x', 3, b'abc', 4, b'defg')
        self.assertEqual(list(disc.blocks(data, 2)), [(4, b'abc'), (20, b'defg')])
        with self.assertRaises(ValueError):
            list(disc.blocks(data[:21], 2))
        # An alternate layout cannot silently produce SQ candidates.
        with self.assertRaises(ValueError):
            list(disc.sq_candidates(b'\0' * 40 + b'\xff' * 4))

    def test_procedure_start_is_a_word_pc(self):
        data = bytearray(120)
        struct.pack_into('<4I', data, 32, 0, 32, 1, 80)
        struct.pack_into('<4I', data, 64, 2, 4, 2, 112)
        struct.pack_into('<24sI', data, 80, b'sample', 1)
        self.assertEqual(disc.procedures(data), (112, [(1, 0, 'sample')]))
        struct.pack_into('<I', data, 104, 2)
        with self.assertRaises(ValueError):
            disc.procedures(data)

    def test_name_chunk_wire_fixture(self):
        # Model the normal copy sites, not the other-game skip. Check source bindings before
        # round-tripping a nonzero fixture with embedded zeros and an independent name prefix.
        source = index.read('src/Main/g_data_2.c')
        tag = int(re.search(r'SAVE_CHUNK_NAME_WORK\s*=\s*(\w+)', index.read('include/Main/g_dataSaveIds.h'))[1], 0)
        writer = re.search(r'SAVE_CHUNK\(SAVE_CHUNK_NAME_WORK, gDatNameWork.saveBlock, (\w+)\);', source)
        reader = re.search(r'case SAVE_CHUNK_NAME_WORK:\s*if \(size == (\d+)\) '
                           r'memcpy\(gDatNameWork.saveBlock, data, size\);', source)
        size, required = int(writer[1], 0), int(reader[1])
        self.assertEqual((tag, size, required), (0x1001, 600, 600))
        prefix = bytes([0xa5]) * 0x70
        payload = bytes((i * 7) % 256 for i in range(size))
        for length in (size, size - 1, size + 1):
            chunk = io.BytesIO(struct.pack('<II', tag, length) + (payload + b'\0')[:length])
            result = bytearray(prefix + bytes(required))
            key, n = struct.unpack('<II', chunk.read(8))
            if key == tag and n == required:
                result[0x70:] = chunk.read(n)
            self.assertEqual(result, prefix + (payload if length == required else bytes(required)))

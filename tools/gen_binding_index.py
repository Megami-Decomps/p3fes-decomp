#!/usr/bin/env python3
"""Check US executable bindings and optionally walk the disc (see docs/bindings.md).

Offline --check re-resolves the committed target coordinates against current
source. Set P3_RETAIL_ELF or use --iso to verify the coordinates themselves.
Large numeric joins are private: --details writes only under ignored build/.
"""
from __future__ import annotations

import argparse
import csv
import hashlib
import io
import os
from pathlib import Path
import re
import struct
import sys

import name_audit
import srcunits
import verify
from gen_game_ids import Elf, read_root_file
import binding_disc

ROOT = Path(__file__).resolve().parents[1]
OUTPUT = ROOT / 'docs/data/bindings.tsv'
SUMMARY = ROOT / 'docs/data/binding-summary.tsv'
DETAILS = ROOT / 'build/bindings'


def require(ok, message):
    if not ok:
        raise ValueError(message)


def read(path):
    return (ROOT / path).read_text(encoding='utf-8')


def tsv(header, rows):
    stream = io.StringIO()
    writer = csv.writer(stream, delimiter='\t', lineterminator='\n')
    writer.writerow(header.split())
    writer.writerows(rows)
    return stream.getvalue().encode('utf-8')


class Image(Elf):
    def get(self, address, fmt):
        size = struct.calcsize('<' + fmt)
        offset = self.off(address)
        require(self.off(address + size - 1) == offset + size - 1, f'unmapped span {address:#x}')
        return struct.unpack_from('<' + fmt, self.d, offset)

    def string(self, address):
        start = self.off(address)
        length = self.d.index(b'\0', start, start + 256) - start
        return self.get(address, f'{length + 1}s')[0][:-1].decode('ascii')


def read_image(iso):
    path = os.environ.get('P3_RETAIL_ELF')
    if not (path or iso):
        return None
    data = read_root_file(iso, 'SLUS_216.21') if iso else Path(path).read_bytes()
    require(hashlib.sha1(data).hexdigest() == read('config/checksum.sha1').split()[0], 'wrong US ELF')
    return Image(data)


def enum_values(path, prefix):
    """Only the simple explicit or consecutive decimal members used here."""
    values = {}
    value = -1
    for name, raw in re.findall(r'^\s*(' + prefix + r'\w+)\s*(?:=\s*(\d+))?\s*(?:,|/|$)', read(path), re.M):
        value = int(raw) if raw else value + 1
        require(name not in values, f'duplicate {name}')
        values[name] = value
    return values


def node_creators():
    ids = enum_values('include/Event/Fcl/fclCombineIds.h', 'FCL_NODE_')
    ids.update(enum_values('include/Event/Fcl/fclRound2Ids.h', 'FCL_SHOP_NODE_'))
    nodes = {}
    for file in ('fclBankManager', 'fclCombine', 'fclShop'):
        code = '\n'.join(verify.sanitize_c_lines(read(f'src/Event/Fcl/{file}.c').splitlines()))
        # Match the stack copy and following call in the same body.
        pattern = (r'\b(sFcl(?:Combine|Shop)\w+NodeDesc)\s*;[^;{}]*?'
                   r'nmSeqCreateNode\([^,]+,\s*(FCL_\w+)\s*,\s*&desc,')
        for name, token in re.findall(pattern, code):
            require(name not in nodes, f'ambiguous creator for {name}')
            nodes[name] = f'{token}={ids[token]}'
        if file == 'fclCombine':
            # RootList takes two stack copies and reuses a numeric ID.
            require('sFclCombineRootListNodeDesc;' in code and 'nmSeqCreateNode(resource, 1,' in code,
                    'review RootList creator')
            nodes['sFclCombineRootListNodeDesc'] = '1'
    require(len(nodes) == 20, 'expected 5 fusion and 15 shop templates')
    return nodes


def cells(sources):
    """Yield one key per physical callback slot. Strides include any metadata words."""
    nodes = node_creators()
    tables = [(name, 1, 9, 'init destroy update draw') for name in nodes]
    for mode in ('Normal', 'Easy', 'Hard'):
        tables.append(('gDatFormulaTable' + mode, 17, 1, 'formula'))
    tables.extend([
        ('gBtlAiConditionTable', 72, 3, 'test'), ('gBtlAiPickTable', 37, 2, 'pick'),
        ('gMdlMatAnimChannelDispatch', 4, 4, 'begin blend create apply'),
        ('gEffectRecordCallbacks', 32, 13, 'create slot1 advance update destroy clone slot6 reset position orientation scale vector tint'),
        ('gEffTrackKinds', 12, 4, 'advance scale'),
        ('gEffWindKinds', 4, 7, 'setup create release clone advance update'),
        ('gEffKindBlockKinds', 13, 7, 'setup create release clone advance update'),
        ('gItfPnlGeomFuncs', 15, 1, 'rect'), ('gItfPnlColorFuncs', 15, 1, 'color'),
        ('gItfPnlDrawFuncs', 15, 1, 'draw'), ('gFrFontTagHandlers', 76, 1, 'tag'),
    ])
    for name, count, stride, roles in tables:
        base = int(sources[name][0], 16)
        for row in range(count):
            for col, role in enumerate(roles.split()):
                address = base + 4 * (row * stride + col)
                yield address, name, nodes.get(name, str(row)), col, role


def definitions(targets, sources):
    """Resolve a definition, not just a nearby function or an address alias."""
    found = {}
    for path in srcunits.all_sources():
        lines = path.read_text(encoding='utf-8', errors='replace').splitlines()
        hits = []
        for i, line in enumerate(lines):
            marker = verify.MARKER_RE.match(line)
            if marker and int(marker[2], 16) in targets:
                hits.append((int(marker[2], 16), i))
        if not hits:
            continue
        code = verify.sanitize_c_lines(lines)
        for address, i in hits:
            text = ' '.join(s.strip() for s in code[i+1:i+13] if not s.lstrip().startswith('#'))
            signature, brace, _ = text.partition('{')
            signature = ' '.join(signature.split())
            match = verify.NAME_RE.search(signature)
            require(brace and match and address not in found, f'bad or duplicate definition at {address:#x}')
            name = match[1]
            registered, status, _ = sources[name]
            require(int(registered, 16) == address and status in name_audit.CLASSES, f'wrong name source: {name}')
            body = ''
            if 'Formula' in name:
                end = next((n for n in range(i+1, len(lines)) if verify.MARKER_RE.match(lines[n])), len(lines))
                body = '\n'.join(code[i+1:end])
            found[address] = (name, status, path.resolve().relative_to(ROOT).as_posix(), signature, body)
    missing = targets - found.keys()
    require(not missing, f'unresolved targets: {sorted(missing)[:4]}')
    return found


def callback_index(image, sources, previous):
    rows = list(cells(sources))
    addresses = {a for a, *_ in rows}
    require(len(addresses) == len(rows), 'overlapping cells')
    if image:
        pointers = {a: image.get(a, 'I')[0] for a in addresses}
    else:
        pointers = {}
        for item in csv.DictReader(io.StringIO(previous.decode()), delimiter='\t'):
            cell = int(item['cell_va'], 16)
            require(cell not in pointers, f'duplicate cell {cell:#x}')
            pointers[cell] = int(item['target_va'], 16)
        require(pointers.keys() == addresses, 'missing or extra callback cell')
    handlers = definitions(set(pointers.values()) - {0}, sources)
    output = []
    for address, table, row, col, role in rows:
        target = pointers[address]
        name, status, file, signature, body = handlers.get(target, ('NULL', '-', '-', '-', ''))
        if role == 'formula':
            publishes = 'datScriptSetCalculationResult(' in body
            require(target and publishes == (row != '0'), f'review publication: {table}[{row}]')
            role = 'publishes' if publishes else 'no-result'
        output.append((table, row, col, role, hex(address), hex(target), name, status, file, signature))
    return tsv('table row slot role cell_va target_va symbol class file C_definition', output)


def rank_ranges(weights):
    """The loop uses >=, so even roll zero belongs to rank zero. Singleton bypasses it."""
    require(sum(weights) == 100, 'unexpected rank row')
    start = total = 0
    for weight in weights:
        total += weight
        yield (start, min(total, 99))
        start = total + 1


def check_swizzle(offsets):
    destinations = [offsets[16 * (y % 8) + x % 16] + 32 * (x // 16) + 128 * (y // 4)
                    for y in range(32) for x in range(32)]
    require(sorted(destinations) == list(range(1024)), 'invalid font nibble permutation')


def source_joins(add):
    """Resolve branch-dependent inputs even when the private disc is unavailable."""
    mapping, defaults = binding_disc.encounter_map(enum_values)
    add('music-requests', 'scenario selector request',
        ((s, k, v) for s, default in enumerate(defaults) for k, v in [*sorted(mapping.items()), ('default', default)]))
    model = read('src/Graphics/Model/mdlFile.c')
    aliases = re.findall(r'\(id >= (\w+)\) && \(id < (\w+)\)\)\s*\{\s*'
                         r'(?:partyId = datGetPartyId\((\d+)\);\s*)?\*outPcId = (1|partyId);\s*'
                         r'\*outVariant = id % (\d+);', model)
    require(len(aliases) == 4, 'review NPC alias ranges')
    add('aliases', 'model category variant',
        ((i, f'party[{slot}]' if slot else direct, i % int(modulus))
         for low, high, slot, direct, modulus in aliases for i in range(int(low, 0), int(high, 0))))
    table = re.search(r'weaponModels\[8\]\s*=\s*\{([^}]+)\}', model)
    overrides = re.findall(r'modelId = (0x[0-9a-fA-F]+);', model)
    require(table and len(overrides) == 2, 'review special NPC models')
    weapons = [int(value) for value in table[1].split(',')]
    require(len(weapons) == 8, 'weapon variants')
    add('alias-exceptions', 'category variant scenario held_type before_remap',
        [(0, '*', '*', '*', 'kara.RMD'), *((1, 2, 0, i, value) for i, value in enumerate(weapons)),
         (1, 2, 1, '*', int(overrides[0], 16)), (9, '*', 1, '*', int(overrides[1], 16))])


def executable(image, base, add):
    """The value joins below are local reports, not linked definitions or public payloads."""
    get = image.get
    ranks = []
    for count in range(1, 5):
        va = base('gBtlAiCandidateRankWeights') + 4 * (count - 1)
        weights = get(va, '4B')
        ranges = list(rank_ranges(weights[:count]))
        for rank, weight in enumerate(weights):
            lo, hi = ranges[rank] if rank < count else ('-', '-')
            path = 'padding' if rank >= count else 'bypass' if count == 1 else 'ranked'
            ranks.append((count, rank, hex(va + rank), weight, lo, hi, path))
    add('rank', 'count rank va weight first last path', ranks)
    for name, table, count, stride, offset, width in (
            ('nodes', None, 20, 0, 16, 1), ('track', 'gEffTrackKinds', 12, 16, 8, 2),
            ('wind', 'gEffWindKinds', 4, 28, 24, 1), ('battle-effects', 'gEffKindBlockKinds', 13, 28, 24, 1)):
        sizes = []
        for i in (range(count) if table else node_creators()):
            va = base(table) + i * stride if table else base(i)
            sizes.append((i, hex(va), *get(va + offset, f'{width}I')))
        add(name, 'row va ' + ('work_bytes copy_bytes' if width == 2 else 'bytes'), sizes)
    add('panel-sizes', 'kind va bytes', ((i, hex(0x6a1d10 + 4*i), n) for i, n in enumerate(get(0x6a1d10, '15I'))))
    corners = base('sItfPnlChoiceFrameSpriteOrigins')
    add('corners', 'row va x y', ((i, hex(corners + 4*i), *get(corners + 4*i, 'hh')) for i in range(8)))
    pairs = []
    for suffix in ('Normal', 'ThreeWayFirst', 'ThreeWaySecond'):
        origin = base('sFclCombineArcana' + suffix)
        for low in range(1, 23):
            for high in range(low, 23):
                va = origin + 22 * low + high
                pairs.append((suffix, hex(origin), low, high, hex(va), get(va, 'B')[0], high == 22))
    add('pairs', 'pass biased_va min max va result outside_dimension', pairs)
    for name, table, count, size, fmt, header in (
            ('remaps', 'gMdlNpcModelRemaps', 4, 6, '3H', 'flag from to'),
            ('categories', 'gMdlNpcCategoryModelIds', 11, 2, 'H', 'model'),
            ('rw-states', 'gEffectRenderSettings', 9, 8, 'II', 'state value'),
            ('channels', None, 43, 8, 'B', 'record'),
            ('hit-cues', 'gBtlWeaponHitCues', 255, 2, 'h', 'sequence'),
            ('voice-gates', 'gMdlVoiceUnlockFlags', 11, 4, 'i', 'flag'),
            ('swizzle', 'sFrFontRasterNibbleSwizzle', 128, 2, 'H', 'offset')):
        origin = base(table) if table else 0x5d4585
        add(name, 'row va ' + header, ((i, hex(origin + size*i), *get(origin + size*i, fmt)) for i in range(count)))
    ids = get(base('gMdlSeasonalNpcModelIds'), '190H')
    require(list(ids) == sorted(set(ids)), 'unsorted seasonal model IDs')
    add('seasonal', 'slot model day56 day57 day178 day179',
        ((i, model, *(f'n{model:05d}{"a" if 57 <= day <= 178 else "b"}.RMD' for day in (56, 57, 178, 179)))
         for i, model in enumerate(ids)))
    order = get(base('gEffectSkyBucketOrder'), '7B')
    require(sorted(order) == list(range(7)), 'bad sky order')
    sky = base('gEffectSkySettings')
    add('sky', 'order bucket va ATEST_1 ALPHA_1', ((i, k, hex(sky + 8*k), *map(hex, get(sky + 8*k, 'II')))
                                                   for i, k in enumerate(order)))
    flare = base('gEffectFlareEntries')
    add('flares', 'preset slot va factor_bits size_bits texture color',
        ((i // 13, i % 13, hex(flare + 16*i), *map(hex, get(flare + 16*i, '4I'))) for i in range(26)))
    check_swizzle(get(base('sFrFontRasterNibbleSwizzle'), '128H'))
    palettes = base('sFrFontRasterPalettes')
    require(palettes + 9 * 64 == base('gFrFontTagHandlers'), 'palette extent')
    add('palettes', 'palette word va le32 b0 b1 b2 b3',
        ((i // 16, i % 16, hex(va), hex(get(va, 'I')[0]), *get(va, '4B'))
         for i in range(144) for va in [palettes + i*4]))
    banks = base('sSndBankFilePaths')
    add('bank-files', 'file_index member cell_va path_va path',
        ((i // 3, i % 3, hex(banks + 4*i), hex(p), image.string(p)) for i, p in enumerate(get(banks, '9I'))))
    # Check the EE loads as well as the two static stores, not C object identity.
    for store, load, expected in [(0x1b8cb0, 0x1c9b78, 0x7ce23c), (0x1b8cb8, 0x1c9b70, 0x7ce238)]:
        for pc, opcode in [(store, 0x2b), (load, 0x23)]:
            word, = get(pc, 'I')
            require(word >> 21 == ((opcode << 5) | 28) and 0x7d2cf0 + get(pc, 'h')[0] == expected,
                    f'review NPCComu GP reference at {pc:#x}')
    motion = []
    for group, n, slots in (('Weapon', 8, 26), ('Voice', 18, 23), ('Enemy', 31, 19)):
        origin = base(f'gMdl{group}CueRows')
        for row in range(n):
            for slot in range(slots):
                va = origin + 12 * (slots * row + slot)
                a, b, c, delay, flags, after = get(va, '4bIb')
                source = answer_source(group, row, slot)
                mode = 2 if group == 'Enemy' else 1
                bank = ('cancel' if flags == 0xffffffff else 0 if flags & 0x20000000 else
                        1 if mode == 1 or flags & 0x40000000 else 'cache' if flags & 0x2000 else 'unchanged')
                cue = 11 if mode == 1 else 'cache-dependent'
                spu = ('-', '-', '-') if bank == 'cancel' else (cue, flags >> 16 & 0xfff, get(va + 4, 'h')[0])
                motion.append((group, row, slot, hex(va), a, b, c, delay, hex(flags), after, mode, bank, *spu, *source))
    add('motion', 'group row slot va a b c delay flags delay2 mode bank cue set sequence '
        'answer_group answer_row answer_slot', motion)


def answer_source(group, row, slot):
    """Resolve Answer's ordered copies (battle.c) back to original ELF coordinates."""
    if group == 'Voice' and slot == 20:
        slot = 22
    if group == 'Weapon' and row == 7 and slot < 23:
        return 'Voice', 10, 22 if slot == 20 else slot
    if group == 'Voice' and row == 7:
        return 'Weapon', 5, slot
    return group, row, slot


def generate(image, iso):
    sources, _ = name_audit.read_sources()

    def base(name):
        return int(sources[name][0], 16)

    summary = {}
    if not iso:
        for row in csv.DictReader(io.StringIO(SUMMARY.read_text()), delimiter='\t'):
            if row['source'] == 'disc' or (not image and row['source'] == 'elf'):
                key = row['source'], row['join']
                require(re.fullmatch(r'[0-9a-f]{64}', row['sha256']) and int(row['rows']) > 0, 'bad summary')
                require(key not in summary, 'duplicate join')
                summary[key] = int(row['rows']), row['sha256']
    details = {}

    def record(source, name, data):
        summary[source, name] = data.count(b'\n') - 1, hashlib.sha256(data).hexdigest()

    def add(name, header, rows):
        require(name not in details, f'duplicate report {name}')
        data = tsv(header, rows)
        record(source, name, data)
        details[name] = data

    index = callback_index(image, sources, None if image else OUTPUT.read_bytes().replace(b'\r\n', b'\n'))
    record('elf', 'callbacks', index)
    source = 'source'
    source_joins(add)
    if image:
        source = 'elf'
        executable(image, base, add)
    if iso:
        source = 'disc'
        binding_disc.scan(iso, image, base, enum_values, add)
    digest = tsv('source join rows sha256', ((*key, *values) for key, values in sorted(summary.items())))
    return {OUTPUT: index, SUMMARY: digest}, details


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check', action='store_true', help='compare, never write')
    parser.add_argument('--iso', type=Path, help='also scan US BTL.CVM and DATA.CVM')
    parser.add_argument('--details', action='store_true', help='write private joins under build/bindings')
    args = parser.parse_args(argv)
    if args.details and args.check:
        parser.error('--details writes files; --check never does')
    try:
        image = read_image(args.iso)
        require(image or args.check, 'set P3_RETAIL_ELF or supply --iso')
        if not image:
            print('No retail image: checking committed callback coordinates against source only.')
        if not args.iso:
            print('No --iso: disc joins not re-extracted.')
        outputs, details = generate(image, args.iso)
        for path, data in outputs.items():
            if args.check:
                require(path.read_bytes().replace(b'\r\n', b'\n') == data,
                        f'stale {path}; regenerate with tools/gen_binding_index.py')
            else:
                path.write_bytes(data)
        if args.details:
            DETAILS.mkdir(parents=True, exist_ok=True)
            for name, data in details.items():
                (DETAILS / f'{name}.tsv').write_bytes(data)
        print(f'Bindings: {len(outputs[OUTPUT].splitlines())-1} slots, {len(details)} value joins extracted.')
        return 0
    except (KeyError, OSError, ValueError, struct.error, verify.MarkerError) as exc:
        print(f'gen_binding_index: {exc}', file=sys.stderr)
        return 1


if __name__ == '__main__':
    sys.exit(main())

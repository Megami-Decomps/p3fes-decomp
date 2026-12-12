"""Disc joins for gen_binding_index. Offsets are relative to the named file or BF."""
from bisect import bisect_right
from collections import Counter, defaultdict
import csv
import hashlib
from pathlib import Path
import re
import struct

import gen_script_commands as commands
from gen_game_ids import Cvm, read_btl_file

ROOT = Path(__file__).resolve().parents[1]


def check(ok, what):
    if not ok:
        raise ValueError(what)


def span(data, start, size):
    check(0 <= start <= len(data) and 0 <= size <= len(data) - start,
          f'truncated member: {start:#x}+{size:#x} of {len(data):#x}')
    return data[start:start + size]


def u32(data, pos):
    return struct.unpack('<I', span(data, pos, 4))[0]


def blocks(data, count):
    pos = 0
    for _ in range(count):
        size = u32(data, pos)
        yield pos + 4, span(data, pos + 4, size)
        pos = (pos + 4 + size + 15) & ~15
    check(pos == len(data), 'battle descriptor count does not cover file')


def members(data):
    pos = 0
    while pos < len(data) and data[pos]:
        raw, size = struct.unpack('<252sI', span(data, pos, 256))
        pos += 256
        yield raw.split(b'\0')[0].decode('ascii'), pos, span(data, pos, size)
        pos += (size + 63) & ~63


def procedures(data):
    """Section 0 labels refer to section 2 word PCs, never bytes."""
    kind, stride, count, pos = struct.unpack('<4I', span(data, 32, 16))
    code, width, words, start = struct.unpack('<4I', span(data, 64, 16))
    check((kind, stride, code, width) == (0, 32, 2, 4), 'unexpected BF sections')
    span(data, start, 4 * words)
    span(data, pos, stride * count)
    labels = []
    for i in range(count):
        name, pc = struct.unpack_from('<24sI', data, pos + stride * i)
        check(pc < words, 'procedure outside code')
        labels.append((pc, i, name.split(b'\0')[0].decode('ascii', 'backslashreplace')))
    labels.sort()
    check(len(set(pc for pc, _, _ in labels)) == count, 'ambiguous BF procedure start')
    return start, labels


def bf_joins(ai, image, add):
    # Keep one source of truth for COMM. Validate even the slots with no observed sites.
    with commands.OUTPUT.open(encoding='utf-8') as f:
        dispatch = list(csv.DictReader(f, delimiter='\t'))
    check(len(dispatch) == image.get(commands.COUNT, 'I')[0] == 502, 'COMM count')
    for i, row in enumerate(dispatch):
        cell = commands.TABLE + 8 * i
        expected = int(row['target_va'], 16), int(row['pop_words'])
        check(int(row['id']) == i and int(row['row_va'], 16) == cell and image.get(cell, 'II') == expected,
              f'wrong COMM binding {i}')
    files, procs, sites = [], [], []
    seen = {}
    counts, banks = Counter(), Counter()
    physical = 0
    for path, offset, data in ai:
        digest = hashlib.sha256(data).hexdigest()
        files.append((path, hex(offset), len(data), digest))
        if digest in seen:
            if path.startswith('FIELD/'):
                physical += seen[digest]
            continue
        start, labels = procedures(data)
        starts = [p for p, _, _ in labels]
        for pc, i, name in labels:
            procs.append((digest, i, name, hex(pc), hex(start + pc * 4)))
        observed = Counter()
        for cmd, pos in commands.comm_sites(path, data):
            check(0 <= cmd < len(dispatch), f'invalid COMM id {cmd}')
            row = dispatch[cmd]
            check(int(row['target_va'], 16), f'null COMM {cmd} at {path}+{pos:#x}')
            pc = (pos - start) // 4
            index = bisect_right(starts, pc) - 1
            proc = labels[index][1] if index >= 0 else 'unresolved'
            sites.append((digest, proc, hex(pc), hex(pos), cmd, row['row_va'], row['decomp_label'], row['pop_words']))
            observed[cmd] += 1
        seen[digest] = sum(observed.values())
        if path.startswith('FIELD/'):
            counts.update(observed)
            banks.update(observed.keys())
            physical += seen[digest]
    check(len(files) == 530 and physical == 330425, 'unexpected BF occurrence counts')
    check(any(path == 'FIELD/SCRIPT/NPCCOMU.BF' for path, *_ in files), 'missing NPCComu bank')
    for i, row in enumerate(dispatch):
        check((counts[i], banks[i]) == (int(row['field_sites']), int(row['distinct_field_banks'])),
              f'field census disagrees for COMM {i}')
    add('banks', 'occurrence offset bytes sha256', files)
    add('procedures', 'sha256 procedure name pc bf_offset', procs)
    add('sites', 'sha256 procedure pc bf_offset COMM cell_va handler pop_words', sites)


def formula_inputs(scenario, parts):
    for block, count in ((0, 126), (1, 13), (3, 10), (4, 20)):
        off, data = parts[block]
        stride = 4 if block < 2 else 2
        check(len(data) == count * stride, 'unexpected AICALC factor count')
        for i in range(count):
            if block == 0:
                key = ('nonbattle23:' if i >= 63 else 'battle23/any33:') + str(i % 63 - 31)
            elif block == 1:
                key = f'step:{i - 6}'
            else:
                step = 10 if block == 3 else 5
                end = 255 if block == 3 and i == 9 else (i + 1) * step - 1
                key = f'stat1:{i * step}..{end}'
            value = hex(u32(data, i * stride)) if stride == 4 else struct.unpack_from('<h', data, i * stride)[0]
            yield scenario, block, key, i, hex(off + stride * i), value


def ai_joins(scenario, parts, image, base, rows):
    origin, data = parts[15]
    check(len(data) == 336 * 164, 'AI records')
    labels = {i: name for _, i, name in procedures(parts[17][1])[1]}
    for char_id in range(336):
        at = char_id * 164
        procedure = struct.unpack_from('<H', data, at + 2)[0]
        prefix = scenario, char_id, procedure, labels[procedure] if procedure else '-'
        for j in range(2):
            pos = at + 4 + 20 * j
            tests = struct.unpack_from('<3I', data, pos)
            groups = data[pos+12:pos+20]
            for k, test in enumerate(tests):
                kind = test >> 24
                check(kind < 72, 'predicate selector')
                slot = base('gBtlAiConditionTable') + 12 * kind
                _, name, flag = image.get(slot, '3I')
                rows['tests'].append((*prefix, j, k, hex(origin + pos + 4*k), kind, hex(test & 0xffffff),
                                      hex(slot), hex(name), flag, *groups))
        for group in range(3):
            pos = at + 0x2c + 40 * group
            total = sum(data[pos:pos+40:8])
            for k in range(5):
                entry = pos + k * 8
                weight, command, target = struct.unpack_from('<BxHI', data, entry)
                pick = target >> 24
                check(pick < 37, 'pick selector')
                slot = base('gBtlAiPickTable') + 8 * pick
                rows['commands'].append((*prefix, group, total, k, hex(origin + entry), weight, hex(command),
                                         pick, hex(target & 0xffffff), hex(slot), hex(image.get(slot + 4, 'I')[0])))


def encounter_map(enums):
    selectors = enums('include/Battle/battle.h', 'BTLENCOUNT_BGM_')
    songs = enums('include/h_snd.h', 'HSND_BGM_')
    text = (ROOT / 'src/Battle/btlSupport.c').read_text(encoding='utf-8')
    cases = re.findall(r'case (BTLENCOUNT_BGM_\w+):\s*H_Snd_PlayBgm\((HSND_BGM_\w+), 1\)', text)
    mapping = {selectors[k]: songs[v] for k, v in cases}
    check(len(mapping) == 7, 'review encounter selector cases')
    return mapping, (songs['HSND_BGM_MASS_DESTRUCTION'], songs['HSND_BGM_MASS_DESTRUCTION_FES'])


def fusion_refs(image):
    # The static definitions carry these addresses, not name_sources.txt externs.
    refs = defaultdict(list)
    for i in range(67):
        addr = 0x6a5410 + i * 8
        flag, persona, bits = image.get(addr, 'Ihh')
        refs[persona].append(f'rule{i}:{flag:#x}/{bits}')
    for spread in range(5):
        recipes, count = image.get(0x6a5f40 + 8*spread, 'Ii')
        check(0 <= count <= 8, 'recipe count')
        for i in range(count):
            addr = recipes + i * 32
            result, = image.get(addr, 'H')
            if result:
                refs[result].append(f'recipe{spread}:{addr:#x}')
    return refs


def sq_candidates(data):
    """Exploratory inclusive-max interpretation for skill SQ, not an event decoder."""
    def offsets(at, maximum):
        check(maximum < len(data) // 4, 'unsupported SQ maximum')
        span(data, at, 4 * (maximum + 1))
        for i in range(maximum + 1):
            rel = u32(data, at + 4*i)
            if rel != 0xffffffff:
                span(data, base + rel, 4)
                yield i, base + rel

    base = u32(data, 0x28)
    check(base == 0x30, 'unsupported SQ layout')
    for bank, start in offsets(base + 0x20, u32(data, base + 12)):
        for sequence, candidate in offsets(start + 16, u32(data, start)):
            yield bank, sequence, hex(start), hex(candidate)


def bank_members(iso, image, base):
    """Keep file index and member separate from the run-time bank slot."""
    with iso.open('rb') as stream:
        root = commands.volume_files(Cvm(stream, 0))
        volume = Cvm(stream, root['DATA.CVM'][0] * 2048)
        for i, pointer in enumerate(image.get(base('sSndBankFilePaths'), '9I')):
            path = image.string(pointer)
            *dirs, name = path.upper().split('/')
            lba, size = commands.volume_files(volume, *dirs)[name]
            yield i // 3, i % 3, path, hex(volume.off + 2048 * lba), size


def scan(iso, image, base, enums, add):
    """Record separate paths for shared banks. No modified disc is trusted as a baseline."""
    digest = hashlib.sha1()
    with iso.open('rb') as stream:
        for data in iter(lambda: stream.read(4 << 20), b''):
            digest.update(data)
    check(digest.hexdigest() == '0c596450c0fd021bde3120748ba448a25ffe5fa7', 'wrong US disc')
    outputs, ai, values, encounters, personas = [], [], [], [], []
    rows = defaultdict(list)
    mapping, defaults = encounter_map(enums)
    refs = fusion_refs(image)
    for i in range(8):
        desc = base('gBtlResDescs') + 0xa8*i
        slots = []
        for k in range(20):
            cell = desc + 8 + 8*k
            dest, metadata = image.get(cell, 'II')
            if not dest:
                break
            slots.append((hex(cell), hex(dest), hex(metadata)))
        for scenario, p in enumerate(image.get(desc, 'II')):
            path = image.string(p)
            blob = read_btl_file(iso, path)
            parts = list(blocks(blob, len(slots)))
            for k, (offset, data) in enumerate(parts):
                outputs.append((scenario, path, hex(desc), k, *slots[k], hex(offset), len(data), hashlib.sha256(data).hexdigest()))
            if i == 0:
                start, data = parts[1]
                check(len(data) == 464 * 44, 'SKILL #1 extent')
                for skill in range(464):
                    row = 44 * skill
                    rows['skills'].append((scenario, skill, hex(start + row), bool(data[row+1] & 2), data[row+2],
                                           data[row+8], hex(start + row + 0x26)))
            if i == 3:
                defs, learns = parts[:2]
                check(len(defs[1]) == 256*14 and len(learns[1]) == 256*70, 'persona extent')
                for pid in range(256):
                    flags, arcana, level = struct.unpack_from('<HBB', defs[1], 14*pid)
                    learn = 70*pid + 6
                    domain = 'zero' if not arcana else 'pair' if arcana <= 22 else 'outlier'
                    personas.append((scenario, pid, hex(defs[0] + 14*pid), hex(flags), arcana, domain,
                                     level, hex(learns[0] + learn), ','.join(refs[pid]) or '-'))
                    for slot in range(16):
                        pos = learn + 4 * slot
                        rows['learn'].append((scenario, pid, slot, hex(learns[0] + pos),
                                              *struct.unpack_from('<BbH', learns[1], pos)))
            if i == 4:
                start, data = parts[0]
                check(len(data) == 1024*28, 'encounter extent')
                for ident in range(1024):
                    pos = ident * 28 + 22
                    selector, = struct.unpack_from('<H', data, pos)
                    encounters.append((scenario, ident, hex(start + pos), selector, mapping.get(selector, defaults[scenario])))
            if i == 7:
                for k in (16, 17):
                    ai.append((f'{path}#{k}', *parts[k]))
                values.extend(formula_inputs(scenario, parts))
                ai_joins(scenario, parts, image, base, rows)
    check(len(outputs) == 122, 'descriptor count')
    add('blocks', 'scenario path desc_va block cell_va destination_va metadata payload_offset bytes sha256', outputs)
    add('factors', 'scenario block input index file_offset bits_or_s16', values)
    add('skills', 'scenario id row_offset list_bit damage_class kind term21_offset', rows['skills'])
    add('personas', 'scenario id definition flags arcana domain level learn0 references', personas)
    add('learn', 'scenario id slot offset level type skill', rows['learn'])
    add('bank-members', 'file_index member path cvm_offset bytes', bank_members(iso, image, base))
    add('encounters', 'scenario id offset selector request', encounters)
    add('conditions', 'scenario id procedure ec_if_positive row test offset predicate arg cell_va name_va flag ABC AB AC BC A B C always', rows['tests'])
    add('weighted', 'scenario id procedure ec_if_positive group total entry offset weight command pick arg cell_va name_va', rows['commands'])
    ai.extend((path, 0, data) for path, data in commands.field_banks(iso))
    bf_joins(ai, image, add)
    beds = []
    for i, (name, offset, data) in enumerate(members(read_btl_file(iso, 'SND_BENC/BTLEFF.BIN'))):
        cell = base('gBtlEffectBedPaths') + 4*i
        path = image.string(image.get(cell, 'I')[0])
        check(path.rsplit('/', 1)[-1].lower() == name.lower(), f'BED mismatch {i}')
        beds.append((i, hex(cell), path, hex(offset), len(data)))
    check(len(beds) == 60, 'BED count')
    add('bed', 'ordinal cell_va path member_offset bytes', beds)
    sq = []
    for ident in range(464):
        archive = read_btl_file(iso, f'SKILL/{ident:03X}.SE')
        chunks = list(members(archive))
        check(len(chunks) == 3 and chunks[-1][0].lower().endswith('.sq'), 'skill archive')
        _, offset, data = chunks[2]
        sq.extend((ident, hex(offset), *row) for row in sq_candidates(data))
    add('skill-sq-candidates', 'skill member_offset set sequence set_offset candidate_offset', sq)

#!/usr/bin/env python3
"""Check worked examples from docs/modder-joins.md. No message text or asset export.

--check works offline. With P3_RETAIL_ELF it also verifies executable bindings;
--iso DISC.iso recomputes the disc joins. Only --details writes the decoded
values, under ignored build/. This is not a general script interpreter.
"""

import argparse
from bisect import bisect_right
import csv
from hashlib import sha256
from pathlib import Path
import re
from struct import error as StructError, unpack_from as unpack
import sys

from binding_disc import blocks, check, members, procedures, span, u32
from gen_binding_index import read_image
from gen_game_ids import Cvm
from gen_script_commands import TABLE, COUNT, comm_sites, volume_files

ROOT = Path(__file__).resolve().parents[1]
OUTPUT = ROOT / 'docs/data/modder-joins.tsv'
SUMMARY = ROOT / 'docs/data/modder-joins-summary.tsv'
DETAILS = ROOT / 'build/bindings/modder-joins.tsv'
HEADER = 'ticket\tbank\tsha256\tkind\toffset_or_va\tjoins'
# Positive list: do not publish game values, even when a new decoder adds fields.
PUBLIC = set(
    """member slot link event variant kindId part record frame source key expected row answerSlot
    page tag operand pages tags item rows block group idOffset variantOffset countOffset paramOffset
    floor major minor effect script eplPack proc flag0 flag1 flag2 bf pc comm flag encounter entry opcode id target
    guard va begin landing entryArg floorArg talkPac bmd origin tactic actor tableOperand""".split()
)


def public_field(key):
    return key in PUBLIC or re.fullmatch(r'tag[0-9]+', key)


def source_tables():
    source = (
        read('src/Kosaka/Field/k_dungeon.c')
        .split('sDungeonStratumFloors[6] =', 1)[1]
        .split('{', 1)[1]
        .split('}', 1)[0]
    )
    titles = tuple(int(s, 0) for s in source.split(',') if s.strip())
    source = read('src/Yajima/y_stparts.c').split('sStratumCfgEntryTable[30] = {', 1)[1].split('};', 1)[0]
    rows = [tuple(map(int, vals)) for vals in re.findall(r'\{(\d+),\s*0,\s*(\d+)\}', source)]
    check(len(titles) == 6 and len(rows) == 30, 'C table extents')
    return titles, rows


def read(path):
    return (ROOT / path).read_text(encoding='utf-8')


def tsv(name):
    return csv.DictReader(read('docs/data/' + name + '.tsv').splitlines(), delimiter='\t')


def section(b, kind, width):
    count = u32(b, 16)
    rows = [unpack('<4I', b, 32 + 16 * i) for i in range(count)]
    (row,) = [r for r in rows if r[0] == kind]
    _, stride, n, pos = row
    check(stride == width, 'unexpected section width')
    span(b, pos, n * stride)
    return pos, n


class Index:
    def __init__(self, elf):
        self.lines = [HEADER]
        self.details = [HEADER]
        self.elf = elf
        self.titles, self.entries = source_tables()
        check('#define EVT_CUT_FLAG_FIRST_SCR_INT 200' in read('include/Event/mt_evtIds.h'), 'cut flag base')
        check('EVT_FIELD_MESSAGE, EVT_FIELD_FLAG' in read('src/Event/mt_evtMenu.c'), 'condition column')
        check('AI_PC_%03X_%03X' in read('src/Battle/btlAIScript.c'), 'PC lookup')
        self.tags = {int(r['row']): r for r in tsv('bindings') if r['table'] == 'gFrFontTagHandlers'}
        for tag in (2, 3, 4, 8, 26, 40, 41, 63, 65):
            row = self.tags[tag]
            cell = int(row['cell_va'], 16)
            check(cell == 0x6A2370 + tag * 4, 'tag cell')
            if elf:
                check(elf.get(cell, 'I')[0] == int(row['target_va'], 16), 'tag binding')
            check(row['symbol'] in read(row['file']), 'tag source')
        dispatch = list(tsv('script-commands'))
        check(len(dispatch) == 502, 'COMM extent')
        for i, row in enumerate(dispatch):
            cell = TABLE + 8 * i
            check((int(row['id']), int(row['row_va'], 16)) == (i, cell), 'COMM id')
            if elf:
                check(
                    elf.get(cell, 'II') == (int(row['target_va'], 16), int(row['pop_words'])), 'COMM binding'
                )
        if elf:
            check(elf.get(COUNT, 'I')[0] == len(dispatch), 'retail COMM extent')
            check(elf.get(0x69D3E0 + 11 * 4, 'I')[0] == 0x35D210, 'CALL handler')
            check(elf.get(0x6833C0, '6I') == self.titles, 'title C/ELF table')
            check(
                [elf.get(0x6B4650 + 4 * i, 'BxH') for i in range(30)] == self.entries, 'stratum C/ELF table'
            )
            (n,) = elf.get(0x69E1D0, 'H')
            check(0 < n <= 10 and 18 in elf.get(0x69E1D2, f'{n}B'), 'condition column')
        check(
            'CodeFunc_Jmp, CodeFunc_Call, CodeFunc_Run' in read('src/Script/scrTraceCode.c'), 'opcode order'
        )

        walk5_check(self)
        walk6_check(dispatch)

    def bank(self, ticket, name, data):
        prefix = f'{ticket}\t{name}\t{sha256(data).hexdigest()}'

        def put(kind, offset, **fields):
            check(all(isinstance(v, int) for v in fields.values()), 'only numeric joins')
            for lines in (self.lines, self.details):
                values = ';'.join(
                    f'{k}={v}' for k, v in fields.items() if lines is self.details or public_field(k)
                )
                check(values, f'no index coordinates for {kind}')
                lines.append(f'{prefix}\t{kind}\t{offset:#x}\t{values}')

        return put

    def exe(self, ticket):
        return self.bank(ticket, 'SLUS_216.21', self.elf.d)


def bmd(data, base, i, put, slots=None):
    """Unrelocated MSG1, just the text/choice layouts used in these examples."""
    check(span(data, base + 8, 4) == b'MSG1' and not data[base + 28], 'BMD header')
    count = u32(data, base + 24)
    check(0 <= i < count, 'BMD row')
    entries = base + 32
    kind, rel = unpack('<II', data, entries + 8 * i)
    check(kind in (0, 1), 'BMD kind')
    row = entries + rel
    n = unpack('<H', data, row + 24 + 2 * kind)[0]
    ptr = row + 28 + 4 * kind
    start = ptr + 4 * n + 4
    stop = start + u32(data, start - 4)
    check(
        n and stop <= base + u32(data, base + 16) <= base + u32(data, base + 4) <= len(data),
        'BMD text bounds',
    )
    starts = [entries + u32(data, ptr + 4 * j) for j in range(n)]
    check(starts[0] == start and sorted(set(starts)) == starts and starts[-1] < stop, 'BMD pointers')
    tags = []
    for j, (pos, end) in enumerate(zip(starts, starts[1:] + [stop])):
        while pos < end and data[pos]:
            token = data[pos]
            if token < 0xF0:
                pos += 1 if token < 0x80 else 2
            else:
                size = 2 * (token & 15)
                check(size >= 2 and pos + size <= end, 'short tag')
                tag = data[pos + 1]
                check(2 <= tag <= 76, 'tag range')
                tags.append(tag)
                # Only the audited request messages use this short biased-slot decoder.
                if slots is not None and tag in (3, 26):
                    check(size == (4 if tag == 3 else 6), 'variable tag size')
                    for q in range(pos + 2, pos + size, 2):
                        check(data[q + 1] == 1 and 1 <= data[q] <= 13, 'simple request slot')
                        slots.append(data[q] - 1)
                        put('variable', pos, row=i, page=j, tag=tag, operand=q, slot=slots[-1])
                if tag == 41:
                    check(size == 6, 'tag 41 size')
                    lo, hi = data[pos + 2 : pos + 4]
                    points = ((lo - 1) & 255) | (0 if hi == 255 else ((hi - 1) & 255) << 8)
                    put('award', pos, row=i, page=j, tag=tag, operand=pos + 2, baseExp=points)
                pos += size
        check(pos <= end, 'truncated glyph')
    put(
        'message',
        row,
        row=i,
        kindId=kind,
        pages=n,
        tags=len(tags),
        **{f'tag{k}': tags.count(k) for k in sorted(set(tags))},
    )
    return set(tags)


def social(index, data):
    name, off, comu = next(members(data.get('EVENT/COMUPACK.PAK')))
    check(name == 'comuTable.bin' and unpack('<HH', comu, 0) == (1, 143), 'COMU directory')

    def table(i, size):
        at, n = unpack('<II', comu, 4 + 8 * i)
        check(size == n, 'COMU size')
        span(comu, at, n)
        return at

    bank = 'EVENT/COMUPACK.PAK#0'
    prompt = table(38, 224) + 8
    eid, variant = unpack('<HB', comu, prompt + 2)
    index.bank('1A', bank, comu)('prompt', prompt, member=off, slot=38, link=6, event=eid, variant=variant)
    stem = f'EVENT/E{eid // 10 * 10:03}/E{eid:03}_{variant:03}.PM'
    pm1, pm2 = data.get(stem + '1'), data.get(stem + '2')
    msg = index.bank('1A', stem + '1', pm1)
    rec = index.bank('1A', stem + '2', pm2)
    origin, _ = section(pm1, 6, 4544)
    check(unpack('<II', pm1, origin + 32 + 8 * 5)[0] == 1, 'choice row')
    first, count = section(pm2, 4, 60)
    check(u32(pm2, 20) == 12, 'PM2 format')
    va = 0x69E1A0 + 4 * 12
    index.exe('1A')('condition', va, kindId=4, part=18)
    answers = []
    for i in range(count):
        pos = first + 60 * i
        node, frame = unpack('<HH', pm2, pos)
        if node != 4 or frame not in (113, 119, 125):
            continue
        key, expected, source, packed, selector = unpack('<hhB3xH3xb', pm2, pos + 12)
        check(not selector and source in (0, 1), 'indirect message')
        row, slot = packed & 4095, (packed >> 12) - 1
        rec(
            'branch',
            pos,
            record=i,
            frame=frame,
            source=source,
            key=key,
            expected=expected,
            row=row,
            answerSlot=slot,
        )
        tags = bmd(pm1, origin, row, msg)
        answers.append((frame, source, key, expected, row, slot, 41 in tags))
    check(
        answers
        == [(113, 0, 0, 0, 4, -1, False), (113, 0, 0, 0, 5, 0, False)]
        + [
            (frame, 1, 0, i, start + 2 * i, -1, frame == 119)
            for frame, start in [(119, 6), (125, 7)]
            for i in range(4)
        ],
        'event path',
    )
    put = index.bank('1B', bank, comu)
    gift, score, thresholds = table(132, 32), table(116, 480) + 6 * 16, table(134, 3)
    a, b = comu[thresholds : thresholds + 2]
    outcome = 1 if comu[score] <= a else 2 if comu[score] <= b else 3
    put(
        'gift',
        score,
        link=6,
        slot=0,
        item=unpack('<H', comu, gift)[0],
        reactionScore=comu[score],
        cutoff0=a,
        cutoff1=b,
        outcome=outcome,
    )
    name, off, giftbank = next(members(data.get('EVENT/SYS/AGERUPRE.PAK')))
    check(name == 'agerupre.bmd', 'gift member')
    put = index.bank('1B', 'EVENT/SYS/AGERUPRE.PAK#0', giftbank)
    put('directory', 0, member=off, rows=u32(giftbank, 24))
    for base in (7, 97):
        for i in range(3):
            check(41 in bmd(giftbank, 0, 6 * 3 + base + i, put), 'gift award')


class BF:
    def __init__(self, index, ticket, path, blob):
        self.put = index.bank(ticket, path, blob)
        self.b = blob
        self.start, procs = procedures(blob)
        self.names = {i: name for pc, i, name in procs}
        self.procs = {i: self.start + 4 * pc for pc, i, name in procs}
        self.begins = sorted(self.procs.values())
        self.owners = [i for pc, i, name in procs]
        code, count = section(blob, 2, 4)
        pos, n = section(blob, 1, 32)
        self.labels = [code + 4 * u32(blob, pos + 32 * i + 24) for i in range(n)]
        self.ops = {}
        self.prev = {}
        last = None
        while code < self.start + count * 4:
            op, arg = unpack('<Hh', blob, code)
            check(0 <= op <= 34, 'unsupported opcode')
            self.ops[code] = (op, arg)
            self.prev[code], last = last, code
            code += 8 if op < 2 else 4
        check(
            code == self.start + count * 4 and self.find(8) == [(at, i) for i, at in comm_sites(path, blob)],
            'BF span',
        )
        check(all(self.ops[p] == (7, i) for i, p in self.procs.items()), 'procedure map')

    def find(self, opcode, operand=None):
        return [(p, n) for p, (o, n) in self.ops.items() if o == opcode and (operand is None or n == operand)]

    def where(self, p):
        j = bisect_right(self.begins, p) - 1
        check(j >= 0 and p in self.ops, 'BF site')
        return dict(proc=self.owners[j], pc=(p - self.start) // 4)

    def args(self, pos, count):
        # This deliberately accepts only straight-line constants or nested ADDs.
        def pop():
            nonlocal pos
            pos = self.prev[pos]
            op, arg = self.ops[pos]
            if op == 14:
                return pop() + pop()
            if op == 0:
                return unpack('<i', self.b, pos + 4)[0]
            check(op == 29, f'nonconstant argument at {pos:#x}')
            return arg

        return [pop() for _ in range(count)]

    def site(self, p, comm, *expected):
        check(self.ops[p] == (8, comm), f'COMM {comm} expected at {p:#x}')
        args = self.args(p, len(expected))
        check(tuple(args) == expected, f'COMM {comm} arguments')
        # Only clearly identified IDs, never generic immediates, are public.
        keys = {
            0: ('row',),
            3: ('row',),
            7: ('flag',),
            8: ('flag',),
            9: ('flag',),
            148: ('encounter',),
            296: ('floor', 'entry'),
        }.get(comm)
        values = dict(zip(keys, args)) if keys else {f'arg{i}': n for i, n in enumerate(args)}
        self.put('command', p, **self.where(p), comm=comm, **values)

    def edge(self, p, op, target):
        actual, i = self.ops[p]
        dest = (self.procs if op == 11 else self.labels)[i]
        check(actual == op and dest == target and dest in self.ops, 'BF edge')
        self.put('call' if op == 11 else 'branch', p, **self.where(p), opcode=op, id=i, target=dest)


def dialogue(index, data):
    path = 'FIELD/PACK/F006_002.PAC'
    pack = data.get(path)
    name, off, b = list(members(pack))[3]
    check(name == 'ns006_002.bf' and unpack('<ii', pack, 0x1B2C8) == (-1, 0), 'Talk A')
    bf = BF(index, '7A', path + '#3', b)
    first, n = section(b, 3, 1)
    bf.put('talk', bf.procs[0], member=off, talkPac=0x1B2C0, proc=0, bmd=first)
    a, z = bf.procs[0], bf.procs[1]
    check([n for p, n in bf.find(8) if a <= p < z] == [1, 0, 3, 0, 0, 2], 'window commands')
    check(not any(a <= p < z for op in (10, 11, 12) for p, n in bf.find(op)), 'procedure transfer')
    for p, c, row in [(0x13C, 0, 0), (0x148, 3, 1), (0x15C, 0, 2), (0x168, 0, 3)]:
        bf.site(p, c, row)
        check(bmd(b, first, row, bf.put) <= {4, 8, 63}, 'audit new tag')
    check(
        [bf.ops[p][0] for p in (0x140, 0x14C, 0x150)] == [29, 4, 22] and bf.ops[0x140][1] == 0, 'cursor test'
    )
    bf.edge(0x154, 28, 0x164)
    for p in (0x160, 0x16C):
        bf.edge(p, 13, 0x170)
    bf.site(0x170, 2)


def chest(index, btl):
    path = 'BATTLE/ENCOUNT.TBL'
    tbl = btl.get(path)
    parts = list(blocks(tbl, 5))
    put = index.bank('2A', path, tbl)
    groups, entries = parts[4]
    check(len(entries) == 69 * 180, 'group shape')
    group = 23
    refs = []
    for block in (1, 2):
        origin, areas = parts[block]
        for pos in range(0, len(areas), 10):
            if unpack('<H', areas, pos + 6)[0] == group:
                put('area', origin + pos, block=block, row=pos // 10, group=group, objectCount=areas[pos + 4])
                refs.append((block, pos // 10))
    check(refs == [(1, 2), (1, 8)], 'new shared area')
    pos = groups + group * 180 + 2 * 12
    weight, item, count = unpack('<HH2xB', tbl, pos)
    put(
        'pickup',
        pos,
        group=group,
        row=2,
        item=item,
        weight=weight,
        pickupCount=count,
        idOffset=pos + 2,
        variantOffset=pos + 5,
        countOffset=pos + 6,
        paramOffset=pos + 8,
    )
    start, encounters = parts[0]
    check(len(encounters) == 1024 * 28, 'encounter extent')
    index.bank('3B', path, tbl)('encounter', start + 490 * 28, block=0, row=490)


def dungeon(index, data):
    path = 'FIELD/TABLE/DUNGEONAT.BIN'
    floors = data.get(path)
    check(len(floors) == 500 * 16, 'floor count')
    for i in (2, 5, 8, 15, 16, 17):
        major, minor, script, eplPack = unpack('<HH8xBB', floors, 16 * i)
        ticket = '2A' if i in (2, 8) else '3B' if i == 5 else '3A'
        index.bank(ticket, path, floors)(
            'floor', 16 * i, floor=i, major=major, minor=minor, script=script, eplPack=eplPack
        )
    put = index.exe('3A')
    for i, f in enumerate(index.titles):
        put('title', 0x6833C0 + 4 * i, row=i, floor=f)
    for i, ticket in [(16, '3A'), (5, '3B')]:
        major, minor = unpack('<HH', floors, 16 * i)
        stem = f'{major:03}_{minor:03}'
        path = f'FIELD/PACK/F{stem}.PAC'
        (name, base, b), (table, off, hits) = list(members(data.get(path)))[:2]
        check(name == f'f{major:03}.bf' and table == f'h{stem}.bin', 'fixed PAC')
        bf = BF(index, ticket, path + '#0', b)
        proc = minor - 50 if i == 16 else minor - 1
        check(bf.names[proc] == f'f{stem}_init', 'init procedure')
        bf.put('init', bf.procs[proc], member=base, proc=proc, floor=i)
        for j in range(len(hits) // 44):
            f0, f1, f2, proc = unpack('<iii4xH', hits, 44 * j)
            check(proc in bf.procs, 'hit procedure')
            hit = index.bank('3C' if i == 5 and proc == 23 else ticket, path + '#1', hits)
            hit('hit', 44 * j, member=off, row=j, flag0=f0, flag1=f1, flag2=f2, proc=proc, bf=bf.procs[proc])
        if i == 16:
            bf.site(0x4808, 7, 3520)
            bf.site(0x4B84, 132, 5, 10, 1, 31)
            check([bf.ops[x] for x in (0x4B70, 0x4B88, 0x4B8C)] == [(29, 1), (4, 0), (22, 0)], 'date test')
            bf.edge(0x4B90, 28, 0x4C10)
            bf.site(0x4BB0, 9, 3520)
            bf.edge(0x4B1C, 11, bf.procs[36])
            bf.edge(0x7858, 11, bf.procs[28])
            bf.site(0x6CA0, 489)
            bf.site(0x6D58, 138)
            check(
                [bf.ops[p] for p in (0x6D54, 0x6D5C, 0x6D60)] == [(29, 16), (4, 0), (22, 0)], '16F music test'
            )
            bf.site(0x6D90, 390)
            bf.site(0x6DA0, 126)
        else:
            bf.site(0x595C, 7, 3562)
            check(
                [bf.ops[x] for x in (0x593C, 0x5960, 0x5964)] == [(29, 1), (4, 0), (22, 0)], 'guardian gate'
            )
            bf.edge(0x5968, 28, 0x5AA0)
            bf.site(0x5A00, 313, 2, 37)
            bf.site(0x5A14, 314)
            bf.site(0x5A28, 501)
            bf.site(0x5B28, 138)
            check(bf.ops[0x5B30] == (5, 37), 'floor slot')
            bf.edge(0x5B44, 11, bf.procs[56])
            bf.edge(0xC77C, 11, bf.procs[40])
            bf.site(0x7D14, 7, 3562)
            check([bf.ops[p] for p in (0x7D20, 0x7D24, 0x7D28)] == [(29, 5), (2, 37), (22, 0)], 'floor test')
            bf.put('floorTest', 0x7D20, slot=37, floor=bf.ops[0x7D20][1])
            bf.site(0x69FC, 148, 490)
            bf.site(0x6A00, 166)
            bf.site(0x6A20, 8, 3108)
            bf.site(0x6A40, 9, 3562)
            bf.site(0x6A4C, 296, 5, 1)
            bf.put = index.bank('3C', path + '#0', b)
            bf.site(0x5884, 7, 3501)
            bf.site(0x665C, 7, 3501)
            check(
                [bf.ops[x] for x in (0x663C, 0x6660, 0x6664)] == [(29, 0), (4, 0), (22, 0)], 'terminal test'
            )
            bf.edge(0x6668, 28, 0x66E8)
            bf.site(0x6698, 8, 3501)


def village(index, data):
    path = 'FIELD/SCRIPT/VILLAGE.BF'
    bf = BF(index, '3C', path, data.get(path))
    rows = index.entries
    va = 0x6B4650
    active = [r for r in rows if r != (0, 0)]
    check(
        len(active) == len(set(active)) == len(bf.find(8, 366)) == len(bf.find(8, 296)) == 28,
        'terminal count',
    )
    check(len(bf.find(8, 367)) == 34, 'selection count')
    added = set()
    for p, _ in bf.find(8, 366):
        pair = tuple(bf.args(p, 2))
        i = rows.index(pair)
        check(i not in added, 'duplicate terminal')
        added.add(i)
        guard = -1
        if i:
            (guard,) = bf.args(p - 24, 1)
            check(
                [bf.ops[x] for x in (p - 56, p - 24, p - 20, p - 16)] == [(29, 1), (8, 7), (4, 0), (22, 0)]
                and bf.ops[p - 12][0] == 28
                and bf.labels[bf.ops[p - 12][1]] == p + 8,
                'guard',
            )
        (dest,) = [q for q, _ in bf.find(8, 296) if bf.where(q)['proc'] == i + 1]
        floor, entry = bf.args(dest, 2)
        check(
            floor == pair[1] and bf.ops[dest - 4] == (29, floor) and bf.ops[dest - 8] == (29, entry),
            'destination operands',
        )
        bf.put(
            'terminal',
            p,
            block=pair[0],
            floor=floor,
            guard=guard,
            row=i,
            va=va + 4 * i,
            proc=i + 1,
            begin=bf.procs[i + 1],
            landing=dest,
            entry=entry,
            entryArg=dest - 6,
            floorArg=dest - 2,
        )
    for p, _ in bf.find(8, 367):
        pair = tuple(bf.args(p, 2))
        bf.put('selection', p, block=pair[0], floor=pair[1], row=rows.index(pair) if pair in rows else -1)
    bf.site(0x13A0, 7, 3501)
    for p, floor in ((0x2088, 17), (0x2188, 5), (0x25E8, 5)):
        check(
            bf.ops[p - 4] == (29, floor)
            and bf.ops[p + 4][0] == 4
            and bf.ops[p + 8][0] == (23 if p == 0x25E8 else 22),
            'current floor',
        )
    bf.site(0x2088, 138)
    bf.site(0x2188, 138)
    bf.site(0x25E8, 138)
    bf.edge(0x25F4, 28, 0x2654)


def tactic(index, btl):
    body_digest = None
    for path in ('BATTLE/AICALC.TBL', 'BATTLE/AICALC_F.TBL'):
        origin, b = list(blocks(btl.get(path), 18))[16]
        if body_digest is None:
            body_digest = sha256(b).digest()
        check(body_digest == sha256(b).digest(), 'different PC AI images')
        bf = BF(index, '8A', path + '#16', b)
        (target,) = [i for i, n in bf.names.items() if n == 'AI_PC_002_005']
        check(target == 4 and len(bf.find(11, target)) == 7, 'Heal/Support fan-in')
        bf.put('body', bf.procs[target], proc=target, origin=origin, tactic=5, actor=2)
        for p, i in bf.find(11, target):
            caller = bf.where(p)['proc']
            match = re.fullmatch(r'AI_PC_([0-9A-F]{3})_005', bf.names[caller])
            check(match and bf.procs[caller] == p - 4 and bf.ops[p + 4][0] == 9, 'wrapper')
            bf.put(
                'wrapper', p, **bf.where(p), actor=int(match[1], 16), tactic=5, target=i, begin=bf.procs[i]
            )
        hp = [p for p, _ in bf.find(8, 343) if bf.where(p)['proc'] == target]
        check(len(hp) == 9, 'HP test count')
        for p in hp:
            minimum, maximum, status = bf.args(p, 3)
            check(bf.ops[p - 8] == (29, maximum), 'percent operand')
            bf.put(
                'hp',
                p,
                **bf.where(p),
                minimum=minimum,
                maximum=maximum,
                status=status,
                operand=p - 6,
                tableOperand=origin + p - 6,
            )
        bf.edge(0xE668, 28, 0xE778)
        bf.edge(0xE7A0, 28, 0xE968)
        for p, c in [
            (0xE760, 112),
            (0xE768, 253),
            (0xE7B0, 251),
            (0xE890, 265),
            (0xE8AC, 265),
            (0xE8C0, 113),
            (0xE8C8, 253),
            (0xE8E4, 252),
            (0xE920, 266),
            (0xE93C, 266),
            (0xE950, 235),
            (0xE958, 253),
        ]:
            bf.site(p, c)
        bf.edge(0x1183C, 11, bf.procs[3])


def walk5_check(index):
    """Source/ELF anchors, also for runs without a disc."""
    for path, token in (
        ('src/Event/Fcl/fclShopMisc.c', 'gFclShopSlots[data->slot].reward.stat[5]'),
        ('src/Event/Fcl/fclShopMisc.c', 'count = gFclShopSlotCount;'),
        ('src/Main/g_data.c', 'datSetAuxData(pcId + 15, 50);'),
        ('src/datCalendar.c', 'pcId == PC_HERO && datGetFlag(FLG_HERO_CURED) != 0'),
        ('src/Main/Battle/Result/sfl_root.c', 'range = &cardRanges[picked];'),
        ('src/_frFont.c', 'if (character >= 0x80)'),
        ('src/Main/Battle/Cmd/bcm_main.c', 'sBcmTacticNames[work->tacticIds[i] - 1]'),
        ('src/Camp/_h_camp_system.c', '(entry->first == 3) && (entry->type == 0x13)'),
        ('src/Camp/_h_camp_system.c', 'gDatCalendarEventNames[event->type]'),
        ('src/Kosaka/k_data.c', 'candidate->excludeFlags[slot]'),
    ):
        check(token in read(path), f'walk 5 anchor: {path}')
    e = index.elf
    if e:
        check(e.get(0x7CD8F0, 'II') == (0x6AD4C0, 100), 'request pointer/count')
        # The two GP-relative loads in fclShopFillRequestRows refer to the descriptor.
        pointer, count = (0x7D2CF0 + e.get(site, 'h')[0] for site in (0x4045F4, 0x4045F8))
        check((pointer, count) == (0x7CD8F0, 0x7CD8F4), 'request gp loads')
        offsets = [e.get(site, 'h')[0] for site in (0x403874, 0x403894, 0x403754)]
        check(offsets == [0x10, 0x20, 0x3A], 'requirement, reward and sort key')
        # The slot accessor and extra-card path scale indices by 64 and 4 respectively.
        check(((e.get(0x40374C, 'I')[0] >> 6) & 31) == 6, 'slot stride')
        (ordinal,) = e.get(0x1F3B6C, 'I')
        check((ordinal >> 16, (ordinal >> 6) & 31) == (22, 2), 'ordinal s6 scaled by 4')
        check(round(e.get(0x7CAD60, 'f')[0], 6) == 1.2, 'fatigue level coefficient')
        check(e.get(0x16D7B0, 'h')[0] == 50 and e.get(0x16D7C8, 'h')[0] == 60, 'tired/sick seeds')
        for site, target in ((0x16D7B4, 0x16F3E0), (0x180630, 0x16D6B0), (0x3B0AB0, 0x3B0620)):
            check(e.get(site, 'I')[0] == ((3 << 26) | (target >> 2)), 'setter or glyph call')
        # SICK and TIRED both read FLG_HERO_CURED and clear s3 before the GREAT overrides.
        for site in (0x180470, 0x1805A4):
            check(e.get(site, 'H')[0] == 2718, 'hero cure flag')
            check(e.get(site + 4, 'I')[0] == ((3 << 26) | (0x16F190 >> 2)), 'cure flag read')
            check(e.get(site + 20, 'I')[0] == ((19 << 11) | 0x2D), 'hero cure selects NORMAL')
        check(e.get(0x684F20, 'I') == (0x684ED8,), 'tactic label pointer')


def walk5_coordinates(ticket, bank, kind, offset, f):
    """Cross-check coordinates independent of digests; offset is the hex column."""
    pos = int(offset, 16)
    if ticket == 'W5.3A' and bank == 'SLUS_216.21':
        if kind == 'requestTable':
            check(
                (pos, f['va'], f['rows'], f['countOffset']) == (0x7CD8F0, 0x6AD4C0, 100, pos + 4),
                'slot descriptor',
            )
        else:
            base = 0x6AD4C0 + 64 * f['slot']
            check(f['slot'] == 3, 'slot index')
            if kind == 'request':
                check(pos == base and f['operand'] == base + 58, 'slot sort key')
            elif kind in ('requirement', 'reward'):
                delta = 26 if kind == 'requirement' else 38
                check(
                    (pos, f['countOffset'], f['idOffset']) == (base + delta, pos + 1, pos + 2),
                    'slot item coordinates',
                )
            else:
                check(
                    kind == 'messageId'
                    and pos in range(base + 48, base + 56, 2)
                    and f['entry'] == (9 if pos < base + 52 else 8),
                    'slot message bank',
                )
    if ticket == 'W5.3A' and kind == 'variable':
        args = {3: (5, 6), 26: (3, 2)}[f['tag']]
        check(f['slot'] in args, 'substitution slot')
        delta = 2 if f['tag'] == 3 else 2 + 2 * args.index(f['slot'])
        check(f['operand'] == pos + delta, 'substitution operand')
    if ticket == 'W5.4A' and kind == 'clamp':
        check(f['actor'] == 1 and f['rows'] == 11 and pos == 0x374 + 4 * f['actor'], 'clamp position')
    if ticket == 'W5.7A' and kind == 'rank':
        check(pos == 0x68D140 + 10 * f['row'] and f['operand'] == pos + 1, 'rank position')
    if ticket == 'W5.8A' and kind == 'label':
        check(pos == 0x684F00 + 4 * f['row'] and f['row'] == f['tactic'] - 1, 'label position')
    if ticket == 'W5.9A' and kind == 'calendar':
        check(pos == 0x88DC and f['target'] == pos + 12 * (f['rows'] + 3), 'calendar probe')
    if ticket == 'W5.9A' and kind == 'anchor':
        check(pos == f['member'] + 24 + 112 * f['row'], 'FBN position')
    if ticket == 'W5.9A' and kind == 'schedule':
        check(pos == 128 * f['row'] and f['operand'] == pos + 36 + 4 * 6, 'Monday gate')


def request_slot(index, data):
    """Resolve the printed number first, then follow both message windows and the loose camp copy."""
    e = index.elf
    ticket = 'W5.3A'
    emit = index.exe(ticket)
    base, n = e.get(0x7CD8F0, 'II')
    check((base, n) == (0x6AD4C0, 100) and e.off(base) == 0x5AD540, 'slot extent')
    printed = [e.get(base + 64 * i + 58, 'h')[0] for i in range(n)]
    check(printed == list(range(n)), 'printed numbers')
    slot = printed.index(3)
    va = base + 64 * slot
    emit('requestTable', 0x7CD8F0, va=base, rows=n, countOffset=0x7CD8F4)
    emit('request', va, slot=slot, operand=va + 58, number=printed[slot])
    check(e.get(va + 16, 'I')[0] & 1, 'consumed item')
    for kind, delta, item, qty in [('requirement', 26, 4012, 1), ('reward', 38, 4009, 3)]:
        tag, count, ident = e.get(va + delta, 'BBH')
        check((tag, count, ident) == (0, qty, item), kind)
        emit(
            kind,
            va + delta,
            slot=slot,
            kindId=tag,
            countOffset=va + delta + 1,
            idOffset=va + delta + 2,
            item=ident,
            quantity=count,
        )
    files = list(members(data.get('FACILITY/FCL_ELEVATORGIRL.PAK')))
    loose = 'FACILITY/MSG_QUEST.BMD'
    camp = data.get(loose)
    check(camp == files[9][2], 'loose quest messages differ')
    rows = e.get(va + 48, '4h')
    check(rows == (3, 103, 168, 68), 'request message rows')
    for i, row in enumerate(rows):
        j = 9 if i < 2 else 8
        name, off, b = files[j]
        check(name == ('msg/msg_quest.bmd' if j == 9 else 'msg/msg_elevator_girl.bmd'), 'shop BMD')
        emit('messageId', va + 48 + 2 * i, slot=slot, entry=j, row=row)
        put = index.bank(ticket, f'FACILITY/FCL_ELEVATORGIRL.PAK#{j}', b)
        put('bank', 0, entry=j, member=off, row=row, rows=u32(b, 24))
        seen = []
        tags = bmd(b, 0, row, put, seen)
        check(tags == [{8, 63, 26}, {8, 63, 26}, {4, 8, 63}, {2, 3, 4, 8, 63}][i], 'request tags')
        check(seen == [[3, 2], [3, 2], [], [5, 6]][i], 'request substitutions')
        if j == 9:
            bmd(camp, 0, row, index.bank(ticket, loose, camp))


def tired_recovery(index, btl):
    ticket = 'W5.4A'
    emit = index.exe(ticket)
    for site in (0x180470, 0x1805A4):
        emit('cure', site, flag=index.elf.get(site, 'H')[0], target=0x16F190)
    emit('tired', 0x16D7B0, target=0x16F3E0, seed=index.elf.get(0x16D7B0, 'H')[0])
    path = 'BATTLE/AICALC.TBL'
    tbl = btl.get(path)
    start, b = list(blocks(tbl, 18))[9]
    lo, hi = unpack('<HH', b, 4)
    check((start, len(b), lo, hi) == (0x374, 44, 10, 48), 'fatigue PC 1')
    index.bank(ticket, path, tbl)('clamp', start + 4, block=9, actor=1, rows=11, lower=lo, upper=hi)


def shuffle_pools(index, btl):
    """Journey encounter 1 and a separate hypothetical test of the 0x2000 arm."""
    ticket = 'W5.7A'
    e = index.elf
    emit = index.exe(ticket)

    def table(name):
        path = 'BATTLE/' + name + '.TBL'
        tbl = btl.get(path)
        return tbl, index.bank(ticket, path, tbl)

    tbl, put = table('AICALC')
    start, b = list(blocks(tbl, 18))[6]
    check(len(b) == 15 and start == 0x2E4, 'shuffle trigger')
    put('trigger', start, block=6, rows=len(b), operand=start + 9, first=b[0])
    tbl, put = table('ENCOUNT')
    start, b = list(blocks(tbl, 5))[0]
    check(start == 4 and len(b) == 1024 * 28, 'encounter rows')
    rank = u32(b, 28 + 24)
    refs = [i for i in range(1024) if u32(b, 28 * i + 24) == rank]
    populated = [i for i in refs if any(unpack('<5H', b, 28 * i + 8))]
    check((rank, len(refs), len(populated)) == (1, 423, 81), 'rank fan-in')
    enemies = [enemy for enemy in unpack('<5H', b, 28 + 8) if enemy]
    check(enemies == [1], 'encounter 1')
    put(
        'encounterRank',
        start + 28,
        encounter=1,
        row=rank,
        operand=start + 52,
        rows=len(refs),
        populated=len(populated),
    )
    tbl, put = table('UNIT')
    enemy = 4 + 62 * enemies[0]
    check(u32(tbl, 0) == 336 * 62 and tbl[enemy + 3] == 2, 'enemy 1 level')
    level = tbl[enemy + 3]
    put('enemy', enemy, block=0, row=enemies[0], level=level)
    tbl, put = table('PERSONA')
    check(u32(tbl, 0) == 256 * 14, 'Persona definition rows')
    threshold = e.get(0x6846E0 + 2, 'h')[0] + 1  # Journey hero level 2
    pool = []
    for i in range(256):
        flags, base = unpack('<HxB', tbl, 4 + 14 * i)
        if not flags & 0xDB and level - 10 <= base <= level and base < threshold:
            pool.append(i)
    check(threshold == 3 and pool == [46], 'ordinary pool example')
    put('candidate', 4 + 14 * pool[0], block=0, row=pool[0], threshold=threshold)
    pos = 0x68D140 + 10 * rank
    a, b, c, d, action, ranges = e.get(pos + 1, '4BxHH')
    check(0 < a <= 100 and 1 <= action <= 10 and ranges < 32, 'rank 1')
    emit('rank', pos, row=rank, operand=pos + 1, chanceA=a, chanceB=b, chanceC=c, chanceD=d)
    emit('suitRange', 0x68DD20 + 8 * ranges, row=ranges)
    test = [e.get(0x68D8F0 + 4 * i, 'BBH') for i in range(5)]
    matches = [i for i, (lo, hi, _) in enumerate(test) if lo <= 35 <= hi]
    check(matches == [2] and test[0][2] == 7 and test[2][2] == 119, 'hypothetical ordinal')
    emit('extraMatch', 0x68D8F0 + 4 * matches[0], row=matches[0], target=0x68D8F0, slot=0, average=35)


def tactic_label(index, data):
    ticket = 'W5.8A'
    e = index.elf
    emit = index.exe(ticket)
    ptr = 0x684F00 + 8 * 4
    (va,) = e.get(ptr, 'I')
    label = e.string(va).encode('ascii')
    (height,) = e.get(0x7CD4FA, 'b')
    check((e.off(va), len(label), height) == (0x584F58, 8, 26), 'tactic label')
    path = 'FONT/FONT0.FNT'
    font = data.get(path)
    block = u32(font, 0) + 64 * font[10]
    count = unpack('<H', font, 14)[0]
    check(font[22] and count == 506 and block == 0x60 and u32(font, block) == count * 2, 'font block')
    bearings = span(font, block + 4, 2 * count)

    def width(text):
        # frFontCreateGlyphNode + frFontComputeGlyphMetrics, printable ASCII in slot 2 only.
        total = 0
        for ch in text:
            check(32 <= ch < 127, 'example needs printable ASCII')
            i = 0x1F7 if ch == 32 else ch - 32
            left, right = unpack('<bb', bearings, i * 2)
            w = right - left + (4 if ch in (33, 49) else 0) + (3 if i >= 0x1C6 else 2)
            check(w >= 0, 'unsupported signed metric')
            total += w * height // 32 if right else height
        return total

    before, after = width(label), width(b'Wait')
    check((before, after) == (97, 50), 'nominal advance')
    emit('label', ptr, slot=2, tactic=9, row=8, va=va, before=before, after=after)
    emit('height', 0x7CD4FA, slot=2, height=height)
    index.bank(ticket, path, font)('bearings', block + 4, block=0, rows=count)


def field_schedule(index, data):
    """Compare the two calendar sections; join Talk B to the scene resource and loose script."""
    ticket = 'W5.9A'
    for path in ('EVENT/ITEMTBL.BIN', 'EVENT/AEGIS_ITEMTBL.BIN'):
        tbl = data.get(path)
        start = 0x88DC
        rows = u32(tbl, start - 16)
        check(rows == 91 and u32(tbl, start + 12 * rows) == 35, 'calendar sections')
        march = unpack('<hhih', tbl, start + 82 * 12)
        check(march[:2] == (3, 5) and march[2] != 0 and march[3] == 19, 'March bypass')
        # Deliberately bound the probe to #12, the next header and a single #13 name.
        probe = next((i for i in range(rows + 4) if not unpack('<h', tbl, start + 12 * i)[0]), -1)
        check(probe == 94, 'calendar first zero month')
        index.bank(ticket, path, tbl)('calendar', start, block=12, rows=rows, target=start + 12 * probe)
    path = 'FIELD/TABLE/COMUTBL.BIN'
    records = data.get(path)
    check(len(records) == 219 * 128, 'Talk B size')
    stop = [i for i in range(219) if unpack('<H', records, 128 * i)[0] == 65535]
    check(stop[66:68] == [136, 138], 'group 67')
    at = (stop[66] + 1) * 128
    slot = unpack('<H', records, at)[0]
    required = unpack('<7i', records, at + 8)
    excluded = unpack('<15i', records, at + 36)
    check(required[0] == 1792 and all(f == -1 for f in required[1:]) and excluded[2] == 1817, 'link gates')
    check(excluded.count(2568) == 1 and excluded.index(2568) == 6, 'Monday veto')
    check({2692, 2691, 2695, 444, 2803, 2570}.issubset(excluded) and 2569 not in excluded, 'other vetoes')
    major, minor, area, room, msg, proc = unpack('<4H4xii', records, at + 96)
    check(unpack('<HH', records, at + 2) == (4, 16), 'start date')
    check((slot, major, minor, area, room, msg, proc) == (52, 8, 1, 5, 3751, -1, 21), 'Tanaka row')
    index.bank(ticket, path, records)(
        'schedule',
        at,
        group=67,
        row=137,
        slot=slot,
        major=major,
        minor=minor,
        proc=proc,
        flag=excluded[6],
        operand=at + 36 + 4 * 6,
        flag0=required[0],
        flag1=excluded[2],
    )
    path = f'FIELD/PACK/F{major:03}_{minor:03}.PAC'
    pack = data.get(path)
    anchors = []
    for j, (name, off, fbn) in enumerate(members(pack)):
        if not name.lower().endswith('.fbn'):
            continue
        magic, version, n, size = unpack('<4I', fbn)
        check((magic, version, size) == (0x12345678, 0x10001, 112), 'FBN shape')
        span(fbn, 24, n * size)
        for i in range(n):
            pos = 24 + i * size
            if unpack('<3H', fbn, pos + 4) == (4, 65535, (3 << 10) | slot):
                anchors.append((j, name, off, i, off + pos))
    check(anchors == [(10, 'f008_001_000.FBN', 0x38640, 29, 0x39308)], 'field anchor')
    entry, _, off, row, coord = anchors[0]
    index.bank(ticket, path, pack)('anchor', coord, slot=slot, entry=entry, member=off, row=row, variant=0)
    path = 'FIELD/SCRIPT/NPCCOMU.BF'
    bf = BF(index, ticket, path, data.get(path))
    check(bf.procs[proc] == 0x10E00 and bf.names[proc] == 'NPC_TANAKA_01', 'Tanaka procedure')
    bf.put('talkB', bf.procs[proc], proc=proc, link=24, slot=slot)
    for p, comm, args in (
        (0x10E10, 218, (24,)),
        (0x114F8, 7, (2691,)),
        (0x11530, 3, (425,)),
        (0x11550, 221, (24,)),
        (0x11570, 222, ()),
        (0x1157C, 234, (24, 1000)),
    ):
        check(bf.where(p)['proc'] == proc, 'wrong owner')
        bf.site(p, comm, *args)
    check([bf.ops[p] for p in (0x10E08, 0x10E14, 0x10E18)] == [(29, 0), (4, 0), (22, 0)], 'level == 0')
    check(
        [bf.ops[p] for p in range(0x11534, 0x11548, 4)] == [(4, 0), (32, 79), (29, 0), (30, 79), (22, 0)],
        'cursor == 0',
    )
    bf.edge(0x10E1C, 28, 0x114A4)
    bf.edge(0x11548, 28, 0x1158C)


def walk6_check(dispatch):
    """Check the C consumers and VM bindings even without the retail disc."""
    for path, token in (
        ('include/GameIds/itemIds.h', 'ITEM_MEDICINE = 4001,'),
        ('include/GameIds/skillIds.h', 'SKILL_MEDICINE = 0x191,'),
        ('src/Main/g_data.c', 'return &gDatConsumableTable[itemId - 4000];'),
        ('src/Main/Battle/Data/datCalc.c', 'effect = gBtlSkillTable[skillId].effectKind;'),
        ('src/Kosaka/Field/k_dungeon.c', 'data.variantId = (u32)scrGetIntPara(1);'),
        ('src/Event/mt_evtCustomEvent.c', 'work->command->payload.h00399c40.amounts[bucket]'),
        ('src/Event/mt_evtMain.c', 'value = child->payload.kindCondJump.half06;'),
        ('src/Kosaka/Field/k_event.c', 'datGetFlag(flagIds[flagIndex])'),
        ('include/Kosaka/k_data.h', 'FLDSCR_DIED_IN_TARTAROS = 1,'),
        ('src/Kosaka/k_command.c', 'if (sCmdTimeLimitStage == 1)'),
    ):
        check(token in read(path), f'walk 6 anchor: {path}')
    for cmd, handler, arity in (
        (118, 'K_Cmd_CALL_EVENT', 3),
        (148, 'btlScrCmd_CALL_BATTLE', 1),
        (166, 'btlScrCmd_CHK_HERO_DIED_TARTAROS', 0),
        (418, 'Y_Misc_ScrCmd_CREATE_TIME_LIMIT', 1),
        (419, 'Y_Misc_ScrCmd_IS_TIME_LIMIT_LOADED', 0),
        (420, 'Y_Misc_ScrCmd_START_TIME_LIMIT', 0),
        (421, 'Y_Misc_ScrCmd_STOP_TIME_LIMIT', 0),
        (422, 'Y_Misc_ScrCmd_FREEZE_TIME_LIMIT', 1),
        (487, 'K_Cmd_START_TIME_LIMIT_CHECK', 0),
        (488, 'K_Cmd_WAIT_TIME_LIMIT_GAME_OVER', 0),
    ):
        row = dispatch[cmd]
        check((row['decomp_label'], int(row['pop_words'])) == (handler, arity), f'walk 6 COMM {cmd}')


def medicine(index, data, btl):
    ticket = 'W6-04a'
    path = 'EVENT/ITEMTBL.BIN'
    items = data.get(path)
    start = 0
    for stride in (40, 16, 32, 32, 36, 28):
        start += 16 + stride * u32(items, start)
    count = u32(items, start)
    start += 16
    check((start, count) == (0x5A58, 224), 'Journey item block 6')
    span(items, start, 28 * count)
    put = index.bank(ticket, path, items)
    refs = {400: [], 401: []}
    for i in range(count):
        pos = start + 28 * i + 8
        skill = u32(items, pos)
        if skill in refs:
            refs[skill].append(4000 + i)
            put('item-skill', pos, block=6, row=i, item=4000 + i, id=skill)
    check(refs == {400: [4001, 4111, *range(4194, 4205)], 401: [4002, 4110]}, 'item references')
    path = 'BATTLE/SKILL.TBL'
    skills = btl.get(path)
    start, body = list(blocks(skills, 3))[1]
    check((start, len(body)) == (0x4F4, 464 * 44), 'Journey skill block 1')
    put = index.bank(ticket, path, skills)
    for skill in refs:
        pos = start + 44 * skill + 17
        kind, power = unpack('<Bh', skills, pos)
        check(kind == 5, 'fixed HP recovery')
        put('hp-effect', pos, block=1, row=skill, kindId=kind, paramOffset=pos + 1, power=power)


def desk_study(index, data):
    ticket = 'W6-05a'
    path = 'FIELD/PACK/F007_001.PAC'
    name, base, b = next(members(data.get(path)))
    check((name, base) == ('f007.bf', 0x100), 'desk member')
    bf = BF(index, ticket, path + '#0', b)
    check(bf.names[112] == 'comu_check_desk' and bf.names[122] == 'call_study_seq', 'desk procedures')
    calls = [p for p, _ in bf.find(11, 122) if bf.where(p)['proc'] == 112]
    check(calls == [0x1B3D0, 0x1B598, 0x1B778], 'study calls')
    for p in calls:
        bf.edge(p, 11, bf.procs[122])
    p = 0x1C3BC
    check(bf.where(p)['proc'] == 122, 'study handler')
    bf.site(p, 118, 829, 2, 0)
    event, variant, _ = bf.args(p, 3)
    bf.put('study-event', p, member=base, **bf.where(p), event=event, variant=variant)
    path = f'EVENT/E{event // 10 * 10:03}/E{event:03}_{variant:03}.PM2'
    pm2 = data.get(path)
    start, count = section(pm2, 4, 60)
    check(u32(pm2, 20) == 12 and (start, count) == (0xA4, 26), 'study PM2 section')
    put = index.bank(ticket, path, pm2)
    for i, frame in [(22, 42), (23, 64)]:
        pos = start + i * 60
        check(unpack('<HH', pm2, pos) == (41, frame), 'C-EVENT type/frame')
        sub, mode, stat = unpack('<Ibb', pm2, pos + 20)
        check((sub, mode, stat) == (2, 0, 0), 'study parameter')
        amounts = unpack('<4b', pm2, pos + 28)
        put(
            'param-ud', pos, record=i, frame=frame, kindId=sub, id=stat, paramOffset=pos + 28,
            **{f'amount{n}': v for n, v in enumerate(amounts)},
        )
    pos = start + 25 * 60
    check(unpack('<HH', pm2, pos) == (42, 43), 'study condition node')
    jumps = unpack('<6h', pm2, pos + 20)
    check(jumps == (52, 52, 52, 56, 56, 56), 'condition destinations')
    for slot, frame in enumerate(jumps):
        put('condition-frame', pos + 20 + 2 * slot, record=25, slot=slot, frame=frame)


def monorail(index, data):
    ticket = 'W6-09a'
    common = None
    hit_digests = set()
    for minor in range(1, 8):
        stem = f'031_{minor:03}'
        path = f'FIELD/PACK/F{stem}.PAC'
        (name, base, b), (hname, off, hits) = list(members(data.get(path)))[:2]
        check(name == 'f031.bf' and hname == f'h{stem}.bin', 'monorail members')
        if common is None:
            common = b
        check(b == common and base == 0x100 and off == 0x2580, 'monorail BF occurrence')
        hit_digests.add(sha256(hits).digest())
        index.bank(ticket, path + '#0', b)('field-bank', 0, member=base, major=31, minor=minor)
        if minor == 6:
            check(unpack('<iii4xH', hits, 44) == (-1, -1, -1, 13), 'alternate Priestess hit')
        if minor not in (5, 7):
            continue
        bf = BF(index, ticket, path + '#0', b)
        row, flag, proc = (2, 3636, 12) if minor == 5 else (1, 3638, 13)
        pos = row * 44
        check(unpack('<iii4xH', hits, pos) == (flag, -1, -1, proc), 'operation hit')
        check(bf.names[proc] == ('eve_151' if minor == 5 else 'eve_153'), 'operation procedure')
        index.bank(ticket, path + '#1', hits)(
            'hit', pos, member=off, row=row, flag0=flag, flag1=-1, flag2=-1, proc=proc, bf=bf.procs[proc]
        )
        if minor == 5:
            p = 0x1168
            check(bf.find(8, 418) == [(p, 418)] and bf.where(p)['proc'] == proc, 'timer owner')
            check(bf.ops[p - 4][0] == 29, 'timer PUSHS')
            (seconds,) = bf.args(p, 1)
            bf.put('seconds', p - 2, member=base, proc=proc, comm=418, seconds=seconds)
            for at, cmd in [(p, 418), (0x116C, 419), (0x1170, 420)]:
                bf.site(at, cmd)
            bf.site(0x1178, 422, 1)
            battle, encounter, wait, target = 0x11D4, 461, 0x11E4, 0x1220
            bf.site(0x11F4, 421)
            bf.site(0x1230, 33, 31, 5, 2, 0)
        else:
            battle, encounter, wait, target = 0x139C, 416, 0x13B0, 0x13E8
            bf.site(0x13A8, 421)
            bf.site(0x13F4, 118, 154, 1, 0)
        check(all(bf.where(at)['proc'] == proc for at in (battle, wait, target)), 'operation scope')
        bf.site(battle, 148, encounter)
        bf.site(battle + 4, 166)
        bf.site(battle + 8, 487)
        bf.site(wait, 488)
        # The comparison is against the VM return register; IF jumps on false.
        check([bf.ops[wait + i] for i in (-4, 4, 8)] == [(29, 2), (4, 0), (22, 0)], 'return == 2')
        bf.edge(wait + 12, 28, target)
    check(len(hit_digests) == 7, 'distinct monorail hit banks')
    path = 'FIELD/SCRIPT/FIELD.BF'
    bf = BF(index, ticket, path, data.get(path))
    check(bf.names[1] == 'died_in_tartaros' and bf.procs[1] == 0x5C90, 'death procedure')
    bf.put('death-script', bf.procs[1], proc=1)
    for i in range(3):
        p = 0x5CA0 + 60 * i
        bf.site(p, 7, 490 + i)
        check(bf.ops[p + 4] == (4, 0), 'death flag result')
        bf.edge(p + 8, 28, p + 48)
        bf.site(p + 24, 118, 80, 2 + i, 0)
        bf.site(p + 40, 118, 80, 5, 0)
        bf.edge(p + 44, 13, 0x5D5C)
    bf.site(0x5D54, 118, 80, 1, 0)
    bf.site(0x5D5C, 396)


def walk6_coordinates(bank, kind, pos, f):
    """Validate joins between the ID, row and byte-offset domains offline."""
    if kind == 'item-skill':
        check(f['item'] == 4000 + f['row'] and pos == 0x5A58 + 28 * f['row'] + 8, 'item key')
    elif kind == 'hp-effect':
        check(pos == 0x4F4 + 44 * f['row'] + 17 and f['paramOffset'] == pos + 1, 'HP coordinates')
    elif kind == 'param-ud':
        check(pos == 0xA4 + 60 * f['record'] and f['paramOffset'] == pos + 28, 'study amounts')
    elif kind == 'condition-frame':
        check(pos == 0xA4 + 60 * f['record'] + 20 + 2 * f['slot'], 'physical condition slot')
    elif kind == 'hit':
        check(pos == 44 * f['row'] and f['member'] == 0x2580, 'monorail hit row')
    elif kind == 'seconds':
        check(pos + 2 == 0x1168 and f['comm'] == 418 and f['proc'] == 12, 'seconds operand')
    elif 'pc' in f:
        start = {
            'FIELD/PACK/F007_001.PAC#0': 0xBE70,
            'FIELD/PACK/F031_005.PAC#0': 0x770,
            'FIELD/PACK/F031_007.PAC#0': 0x770,
            'FIELD/SCRIPT/FIELD.BF': 0x5AB0,
        }[bank]
        check(pos == start + 4 * f['pc'], 'BF word PC')


def generate(index, iso):
    with iso.open('rb') as disc:
        root = volume_files(Cvm(disc, 0))
        data, btl = [Cvm(disc, root[k + '.CVM'][0] * 2048) for k in ('DATA', 'BTL')]
        social(index, data)
        chest(index, btl)
        dungeon(index, data)
        village(index, data)
        dialogue(index, data)
        tactic(index, btl)
        request_slot(index, data)
        tired_recovery(index, btl)
        shuffle_pools(index, btl)
        tactic_label(index, data)
        field_schedule(index, data)
        medicine(index, data, btl)
        desk_study(index, data)
        monorail(index, data)
    return tuple(('\n'.join(lines) + '\n').encode('ascii') for lines in (index.lines, index.details))


def validate(index, public):
    """Verify metadata and C joins even without the retail files."""
    lines = public.decode('ascii').splitlines()
    check(lines and lines[0] == HEADER, 'index header')
    titles, terminals, tickets = set(), set(), set()
    for ticket, bank, digest, kind, offset, values in csv.reader(lines[1:], delimiter='\t'):
        tickets.add(ticket)
        check(re.fullmatch(r'[0-9a-f]{64}', digest), 'bank digest')
        if bank == 'SLUS_216.21' and index.elf:
            check(digest == sha256(index.elf.d).hexdigest(), 'ELF digest')
        fields = {k: int(v) for k, v in (item.split('=') for item in values.split(';'))}
        check(all(public_field(k) for k in fields), 'private index field')
        if ticket.startswith('W5.'):
            walk5_coordinates(ticket, bank, kind, offset, fields)
        if ticket.startswith('W6-'):
            walk6_coordinates(bank, kind, int(offset, 16), fields)
        if kind == 'title':
            i = fields['row']
            check(int(offset, 16) == 0x6833C0 + 4 * i and index.titles[i] == fields['floor'], 'title row')
            titles.add(i)
        if kind in ('terminal', 'selection'):
            pair = fields['block'], fields['floor']
            i = index.entries.index(pair) if pair in index.entries else -1
            check(i == fields['row'], 'stratum row')
            if kind == 'terminal':
                check(
                    i >= 0 and fields['va'] == 0x6B4650 + 4 * i and fields['proc'] == i + 1,
                    'terminal procedure',
                )
                terminals.add(i)
    check(titles == set(range(6)) and terminals == set(range(28)), 'table coverage')
    expected = '1A 1B 2A 3A 3B 3C 7A 8A W5.3A W5.4A W5.7A W5.8A W5.9A W6-04a W6-05a W6-09a'
    check(tickets == set(expected.split()), 'example coverage')


def summary(public, details_digest):
    check(re.fullmatch(r'[0-9a-f]{64}', details_digest), 'details digest')
    rows = public.count(b'\n') - 1
    return (
        f'index\trows\tsha256\npublic\t{rows}\t{sha256(public).hexdigest()}\n'
        f'details\t{rows}\t{details_digest}\n'
    ).encode('ascii')


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--iso', type=Path)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--check', action='store_true')
    mode.add_argument('--details', action='store_true')
    args = parser.parse_args(argv)
    if not args.iso and not args.check:
        parser.error('regeneration and --details require --iso')
    try:
        index = Index(read_image(args.iso))
        if args.iso:
            public, details = generate(index, args.iso)
            digest = sha256(details).hexdigest()
        else:
            public = OUTPUT.read_bytes()
            # The private digest can only be recomputed with the disc.
            digest = SUMMARY.read_text(encoding='ascii').splitlines()[-1].split('\t')[-1]
        validate(index, public)
        totals = summary(public, digest)
        if args.check:
            check(OUTPUT.read_bytes() == public and SUMMARY.read_bytes() == totals, 'stale modder joins')
        elif args.details:
            DETAILS.parent.mkdir(parents=True, exist_ok=True)
            DETAILS.write_bytes(details)
        else:
            OUTPUT.write_bytes(public)
            SUMMARY.write_bytes(totals)
    except (ValueError, OSError, StructError, KeyError, IndexError) as error:
        print(f'modder joins: {error}', file=sys.stderr)
        return 1
    scope = 'disc' if args.iso else 'ELF' if index.elf else 'source'
    print('Modder joins:', scope, public.count(b'\n') - 1, 'rows')
    return 0


if __name__ == '__main__':
    sys.exit(main())

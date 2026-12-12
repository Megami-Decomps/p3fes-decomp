#!/usr/bin/env python3
"""Generate docs/data/script-commands.tsv from the US retail ELF and this checkout.

Set P3_RETAIL_ELF to SLUS_216.21 for an offline refresh. --iso DISC.iso also
rebuilds the field census from DATA.CVM and can supply the ELF. --check compares
all generated outputs instead of writing them.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import struct
import sys
from collections import Counter
from pathlib import Path

import name_audit
import provisional
import srcunits
import verify
from gen_game_ids import Cvm, Elf, read_root_file

ROOT = Path(__file__).resolve().parents[1]
OUTPUT = ROOT / "docs/data/script-commands.tsv"
FIELD_FILE = ROOT / "config/script_command_field_usage.json"
TABLE = 0x7B92B0
COUNT = 0x7BA260
HEADER = ("id\trow_va\ttarget_va\tdecomp_label\tname_status\tname_review\tpop_words\t"
          "field_sites\tdistinct_field_banks\texample_bf_offset")


def volume_files(volume, *folders):
    """Return files in ISO9660 directory order, which determines the first example."""
    lba, size = struct.unpack_from("<I4xI", volume.rd(16), 158)
    for folder in folders:
        for name, child, length, is_dir in volume._dir(lba, size):
            if is_dir and name.split(";")[0].upper() == folder:
                lba, size = child, length
                break
        else:
            raise ValueError(f"missing directory {'/'.join(folders)}")
    return {name.split(";")[0].upper(): (sector, length)
            for name, sector, length, is_dir in volume._dir(lba, size) if not is_dir}


def field_banks(iso):
    """Yield packed BF payloads in member order, then loose BFs; never extract to disk."""
    with iso.open("rb") as disc:
        root = volume_files(Cvm(disc, 0))
        if "DATA.CVM" not in root:
            raise ValueError("no DATA.CVM on disc")
        data = Cvm(disc, root["DATA.CVM"][0] * 2048)
        for folder, suffix in (("PACK", ".PAC"), ("SCRIPT", ".BF")):
            for name, (lba, size) in volume_files(data, "FIELD", folder).items():
                if not name.endswith(suffix):
                    continue
                path = f"FIELD/{folder}/{name}"
                blob = data.rd(lba, (size + 2047) // 2048)[:size]
                if suffix == ".BF":
                    yield path, blob
                    continue
                pos = member = 0
                while pos + 0x100 <= len(blob) and blob[pos]:
                    raw, length = struct.unpack_from("<252sI", blob, pos)
                    label = raw.split(b"\0")[0].decode("latin1")
                    pos += 0x100
                    if pos + length > len(blob):
                        raise ValueError(f"truncated {path}#{member}")
                    if label.lower().endswith(".bf"):
                        yield f"{path}#{member}:{label}", blob[pos:pos + length]
                    pos += (length + 63) & ~63
                    member += 1


def comm_sites(path, bf):
    """Walk descriptor 2 in the unrelocated BF. PUSHI and PUSHF own the next word."""
    if len(bf) < 0x50 or bf[8:12] != b"FLW0":
        raise ValueError(f"invalid BF header: {path}")
    kind, width, count, pos = struct.unpack_from("<4I", bf, 0x40)
    end = pos + 4 * count
    if (kind, width) != (2, 4) or end > len(bf):
        raise ValueError(f"invalid BF instruction span: {path}")
    while pos < end:
        op, operand = struct.unpack_from("<Hh", bf, pos)
        if op == 8:
            yield operand, pos
        pos += 8 if op in (0, 1) else 4
    if pos != end:
        raise ValueError(f"missing BF literal: {path}")


def scan_field_census(iso):
    seen = set()
    sites, banks, copies = Counter(), Counter(), Counter()
    first = {}
    for path, bf in field_banks(iso):
        copies["packed" if "#" in path else "loose"] += 1
        digest = hashlib.sha256(bf).digest()
        if digest in seen:
            continue
        seen.add(digest)
        present = set()
        for cmd, offset in comm_sites(path, bf):
            sites[cmd] += 1
            present.add(cmd)
            first.setdefault(cmd, (path, offset))
        banks.update(present)
    if (copies["packed"], copies["loose"], len(seen)) != (490, 36, 122):
        raise ValueError("expected 490 packed and 36 loose field BFs, 122 distinct banks")
    # Omit unused commands. Group [id, sites, banks, BF byte offset] by first example.
    census = {}
    for cmd in sorted(sites):
        path, offset = first[cmd]
        census.setdefault(path, []).append([cmd, sites[cmd], banks[cmd], offset])
    return census


def field_usage(rows, census):
    usage = {}
    for path, entries in census.items():
        for cmd, sites, banks, offset in entries:
            if cmd in usage or not 0 <= cmd < len(rows) or not rows[cmd][0]:
                raise ValueError(f"duplicate, out-of-range or null COMM {cmd} in field census")
            if not (1 <= banks <= min(sites, 122)) or offset < 0 or offset % 4:
                raise ValueError(f"invalid counts or example offset for COMM {cmd}")
            usage[cmd] = sites, banks, f"{path}+{offset:#x}"
    if len(usage) != 204 or sum(v[0] for v in usage.values()) != 60160:
        raise ValueError("expected 60,160 sites for 204 COMM ids in field census")
    return usage


def handler_names(targets):
    """Resolve the actual function definition, not an alias at the same VA."""
    sources, order = name_audit.read_sources()
    occurrences = Counter(order)
    ledger = provisional.read_ledger()
    names = {}
    for path in srcunits.all_sources():
        for marker in verify.scan_markers(path, follow_parts=False):
            addr, name = marker["addr"], marker["name"]
            if addr not in targets:
                continue
            if addr in names:
                raise ValueError(f"multiple handler definitions at {addr:#x}")
            if occurrences[name] != 1:
                raise ValueError(f"expected one name_sources.txt entry for {name} at {addr:#x}")
            source_addr, status, _ = sources[name]
            if int(source_addr, 16) != addr or status not in name_audit.CLASSES:
                raise ValueError(f"invalid name_sources.txt entry for {name} at {addr:#x}")
            review = "-"
            if name in ledger:
                review_addr, review, _, _ = ledger[name]
                if int(review_addr, 16) != addr:
                    raise ValueError(f"name_reviewed.txt address mismatch for {name} at {addr:#x}")
            if (status == "provisional") != (review == "provisional"):
                raise ValueError(f"provisional status mismatch for {name} at {addr:#x}")
            names[addr] = name, status, review
    missing = targets - names.keys()
    if missing:
        raise ValueError(f"no handler definition at {min(missing):#x}")
    return names


def dispatch_rows(iso):
    path = os.environ.get("P3_RETAIL_ELF")
    if path:
        data = Path(path).read_bytes()
    elif iso:
        data = read_root_file(iso, "SLUS_216.21")
    else:
        raise ValueError("set P3_RETAIL_ELF to SLUS_216.21 or supply --iso DISC.iso")
    sha1 = (ROOT / "config/checksum.sha1").read_text(encoding="ascii").split()[0]
    if hashlib.sha1(data).hexdigest() != sha1:
        raise ValueError("SLUS_216.21 does not match config/checksum.sha1")
    elf = Elf(data)
    count, = elf.words(COUNT, 1)
    if count != 502 or TABLE + count * 8 != COUNT:
        raise ValueError(f"unexpected COMM table size: {count}")
    return [elf.words(TABLE + cmd * 8, 2) for cmd in range(count)]


def generate(iso=None):
    rows = dispatch_rows(iso)
    files = {}
    if iso:
        census = scan_field_census(iso)
        groups = [f"  {json.dumps(k)}: {json.dumps(v)}" for k, v in sorted(census.items())]
        files[FIELD_FILE] = ("{\n" + ",\n".join(groups) + "\n}\n").encode("utf-8")
    else:
        census = json.loads(FIELD_FILE.read_text(encoding="utf-8"))
    usage = field_usage(rows, census)
    names = handler_names({target for target, _ in rows if target})
    lines = [HEADER]
    for cmd, (target, pop) in enumerate(rows):
        label, status, review = names[target] if target else ("-", "-", "-")
        sites, banks, example = usage.get(cmd, (0, 0, "-"))
        lines.append(f"{cmd}\t{TABLE + cmd * 8:#x}\t{target:#x}\t{label}\t{status}\t{review}\t"
                     f"{pop}\t{sites}\t{banks}\t{example}")
    files[OUTPUT] = ("\n".join(lines) + "\n").encode("utf-8")
    return files


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--iso", type=Path, help="rescan DATA.CVM on the US disc and regenerate the census too")
    parser.add_argument("--check", action="store_true", help="fail on missing or stale outputs; write nothing")
    args = parser.parse_args(argv)
    try:
        files = generate(args.iso)
        if args.check:
            stale = [str(path) for path, data in files.items() if not path.is_file() or path.read_bytes() != data]
            if stale:
                flag = " --iso DISC.iso" if args.iso else ""
                print(f"missing or stale: {', '.join(stale)}; run python tools/gen_script_commands.py{flag}", file=sys.stderr)
                return 1
        else:
            for path, data in files.items():
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(data)
    except (OSError, ValueError, struct.error, verify.MarkerError) as exc:
        print(f"gen_script_commands: {exc}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())

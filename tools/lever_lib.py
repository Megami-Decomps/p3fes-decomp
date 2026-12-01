#!/usr/bin/env python3
"""Shared plumbing for the lever tools.

Used by tools/fnalign.py, probe_variants.py, pragma_sweep.py, regsave_scan.py,
frameslots.py and missing_prototypes.py.  It imports from tools/verify.py and
never modifies it.  It provides:

* Env            - config, retail ELF, function windows and a cached repo-wide
                   boundary table (the marker scan that dominates the start-up
                   of fndiff is cached under build/lever_cache/).
* find_function  - locate one function's marker and source region.
* splice / compile_text / Scratch - replace a function definition in a scratch
                   copy of the real translation unit (written beside the source
                   as .permute_lever_*.c so quoted includes resolve and
                   verify.py ignores it) and compile it with the project flags.
* score_symbol   - verify.py's own comparison (reloc mask, literal-pool check,
                   owned jump-table check, zero-padding tail) for one symbol,
                   plus an instruction-aligned edit count.
* decode / align - EE-aware disassembly (rabbitizer R5900 when installed, so
                   sq/lq/MMI/COP1 accumulator ops decode; capstone fallback)
                   and a difflib alignment of two instruction streams.

The compile is the same command verify.py runs: `mwccps2 -O2 -Iinclude -c`.
"""
from __future__ import annotations

import bisect
import difflib
import itertools
import json
import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import verify  # noqa: E402
import srcunits as SU  # noqa: E402  units and their `#include "x.c"` parts
from verify import REPO, TOOLS, ObjectFile, RetailElf  # noqa: E402

try:
    import rabbitizer
    _R5900 = rabbitizer.InstrCategory.R5900
except Exception:  # pragma: no cover
    rabbitizer = None
try:
    from capstone import Cs, CS_ARCH_MIPS, CS_MODE_LITTLE_ENDIAN, CS_MODE_MIPS64
    _CS = Cs(CS_ARCH_MIPS, CS_MODE_MIPS64 | CS_MODE_LITTLE_ENDIAN)
except Exception:  # pragma: no cover
    _CS = None

CACHE_DIR = REPO / "build" / "lever_cache"


def die(message):
    sys.exit(message)


# ---------------------------------------------------------------- environment

def is_generated(path):
    return path.name.endswith(".match.c") or path.name.startswith(".permute_")


def repo_marker_addrs():
    """Every // FUN_ marker address under src/, cached per file by mtime and size."""
    cache_path = CACHE_DIR / "markers.json"
    try:
        cache = json.loads(cache_path.read_text())
    except (OSError, ValueError):
        cache = {}
    live, out, changed = {}, set(), False
    for path in SU.all_sources():  # units and parts; each file's own markers, so every marker once
        key = path.relative_to(REPO).as_posix()
        st = path.stat()
        entry = cache.get(key)
        if entry and entry[0] == st.st_mtime_ns and entry[1] == st.st_size:
            addrs = entry[2]
        else:
            addrs = [m["addr"] for m in verify.scan_markers(path, follow_parts=False)]
            entry = [st.st_mtime_ns, st.st_size, addrs]
            changed = True
        live[key] = entry
        out.update(addrs)
    if changed or set(live) != set(cache):
        CACHE_DIR.mkdir(parents=True, exist_ok=True)
        cache_path.write_text(json.dumps(live))
    return out


class Env:
    """Configuration, retail ELF and window table, built once per process."""

    _instance = None

    def __init__(self):
        self.cfg = verify.load_config()
        self.sizes = json.loads((TOOLS / "slus21621_functions.json").read_text())
        self.retail = RetailElf(self.cfg["retail_elf"], expect_sha1=self.sizes.get("sha1"))
        bounds = {int(a, 16) for a in self.sizes["windows"]}
        for address, window in self.sizes["windows"].items():
            if window:
                bounds.add(int(address, 16) + window)
        bounds.update(repo_marker_addrs())
        self.boundaries = sorted(bounds)

    @classmethod
    def get(cls):
        if cls._instance is None:
            cls._instance = cls()
        return cls._instance

    def window(self, addr):
        w = verify.window_for(addr, self.boundaries)
        if w is None or w > 0x10000:
            die(f"no plausible function window at {addr:#010x}")
        return w


# ---------------------------------------------------------------- source regions

class Site:
    """One function in a source file: marker, definition region, file text."""

    def __init__(self, path, marker, text, newline, lines, start, end, unit=None):
        # `path` is the file that holds the function: the unit, or the part of the unit
        # that includes it (text/lines/start/end all refer to that file); `unit` is the
        # file the compiler is run on.
        self.path, self.marker, self.text, self.newline = path, marker, text, newline
        self.lines, self.start, self.end = lines, start, end
        self.name, self.addr = marker["name"], marker["addr"]
        self.unit = unit or path

    @property
    def region(self):
        """The definition text (header line through closing brace), LF-joined."""
        return "\n".join(self.lines[self.start:self.end + 1])

    def splice(self, replacement):
        """Whole-file text with the definition replaced by `replacement`."""
        lines = self.lines[:self.start] + replacement.split("\n") + self.lines[self.end + 1:]
        return self.newline.join(lines)

    def markers(self):
        """Every marker of the compile unit (its parts included)."""
        return verify.scan_markers(self.unit)


def read_source(path):
    raw = Path(path).read_bytes().decode("latin-1")
    newline = "\r\n" if "\r\n" in raw else "\n"
    return raw.replace("\r\n", "\n"), newline


_FILE_INDEX = {}


def file_index(path):
    """(markers, text, newline, lines, sanitized lines) for PATH, cached by mtime.

    The markers are PATH's own (a part's are in no one else's list), so their `line`
    indexes `lines`."""
    path = Path(path).resolve()
    key = (str(path), path.stat().st_mtime_ns)
    if key not in _FILE_INDEX:
        text, newline = read_source(path)
        lines = text.split("\n")
        _FILE_INDEX[key] = (verify.scan_markers(path, follow_parts=False), text, newline, lines,
                            verify.sanitize_c_lines(lines))
    return _FILE_INDEX[key]


def find_function(path, function=None, addr=None):
    """Locate FUNCTION (marker name) or ADDR in PATH and its definition region."""
    path = Path(path).resolve()
    unit = SU.unit_of(path)  # a part is looked up through its unit
    marker = None
    for m in verify.scan_markers(unit):
        if (function and m["name"] == function) or (addr is not None and m["addr"] == addr):
            marker = m
            break
    if marker is None:
        die(f"no // FUN_ marker for {function or hex(addr)} in {path}")
    # the file that holds the function: the unit itself, or the part that includes it
    path = (REPO / marker["source"]).resolve() if marker.get("source") else unit
    if marker.get("asm_only"):
        die(f"{marker['name']} in {path} has no C body; restore or draft it first (docs/linking.md)")
    markers, text, newline, lines, code = file_index(path)
    i = marker["line"]  # 0-based index of the line after the marker
    while i < len(lines) and (not code[i].strip() or code[i].lstrip().startswith("#")):
        i += 1
    start, depth, seen = i, 0, False
    end = None
    for k in range(start, len(lines)):
        depth += code[k].count("{") - code[k].count("}")
        seen = seen or "{" in code[k]
        if seen and depth <= 0:
            end = k
            break
    if end is None:
        die(f"could not find the end of {marker['name']} in {path}")
    return Site(path, marker, text, newline, lines, start, end, unit)


# ---------------------------------------------------------------- compiling

_counter = itertools.count()


def compile_text(source, text, cfg, objdir):
    """Compile TEXT as if it were `source` (scratch file beside it). -> (ObjectFile|None, log).

    When `source` is a part of a unit (`#include "x.c"`, tools/srcunits.py), the scratch copy
    is the part and the compile is of its includer, with the include pointed at the scratch
    part; the same goes up the chain until a unit is reached."""
    source = Path(source).resolve()
    if source in SU.parts():
        includer = next(p for p in SU.all_sources() if any(pt == source for _l, pt in SU.include_parts(p)))
        scratch = source.with_name(f".permute_lever_{os.getpid()}_{next(_counter)}_{source.name}")
        scratch.write_bytes(text.encode("latin-1"))
        try:
            itext, newline = read_source(includer)
            name = SU.include_name(scratch)  # the compiler only searches -Iinclude for quoted includes
            for m in reversed(list(SU.PART_INCLUDE.finditer(itext))):
                if SU._resolve(m.group(1), includer) == source:
                    itext = itext[:m.start(1)] + name + itext[m.end(1):]
            return compile_text(includer, itext.replace("\n", newline) if newline != "\n" else itext, cfg, objdir)
        finally:
            try:
                scratch.unlink()
            except OSError:
                pass
    scratch = source.with_name(f".permute_lever_{os.getpid()}_{next(_counter)}{source.suffix}")
    out = Path(objdir) / (scratch.stem + ".o")
    scratch.write_bytes(text.encode("latin-1"))
    try:
        # The unit's own compiler and flags, plus the analysis define (-DNON_MATCHING), so a
        # guarded NONMATCHING body is the code that is probed -- the same command verify.py runs.
        import toolchain
        cmd = toolchain.compile_command(scratch, cfg, out, unit=source)
        proc = subprocess.run(
            cmd, cwd=str(REPO), stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        if proc.returncode or not out.is_file():
            return None, proc.stdout
        return ObjectFile(out), proc.stdout
    finally:
        for p in (scratch, out):
            try:
                p.unlink()
            except OSError:
                pass


# ---------------------------------------------------------------- disassembly

_BRANCH_FIX = re.compile(r"\s+")


def _clean(text):
    return _BRANCH_FIX.sub(" ", text.split("#")[0].strip())


def disasm_word(word, pc):
    """Normalised text for one instruction word.

    Branch targets become instruction-relative (`.+7`); jump targets are dropped
    (they are relocated in the object and absolute in retail).
    """
    if rabbitizer is not None:
        ins = rabbitizer.Instruction(word, vram=pc, category=_R5900)
        if not ins.isValid():
            return f".word 0x{word:08x}"
        if ins.isJumpWithAddress():
            return _clean(ins.disassemble(immOverride="X")).split(" ")[0]
        if ins.isBranch():
            imm = word & 0xFFFF
            if imm & 0x8000:
                imm -= 0x10000
            return _clean(ins.disassemble(immOverride=f".{imm + 1:+d}"))
        return _clean(ins.disassemble())
    if _CS is not None:
        raw = word.to_bytes(4, "little")
        for ins in _CS.disasm(raw, pc):
            return f"{ins.mnemonic} {ins.op_str}".strip()
    return f".word 0x{word:08x}"


def decode(data, base=0):
    n = len(data) - len(data) % 4
    return [disasm_word(int.from_bytes(data[o:o + 4], "little"), base + o) for o in range(0, n, 4)]


def strip_immediates(text):
    """Instruction text without numeric operands (relocated fields are linker-owned)."""
    mnemonic, _, operands = text.partition(" ")
    kept = []
    for part in operands.split(","):
        part = part.strip()
        if not part or re.fullmatch(r"-?(0x[0-9a-fA-F]+|\d+)", part):
            continue
        kept.append(re.sub(r"^-?(0x[0-9a-fA-F]+|\d+)\(", "(", part))
    return f"{mnemonic} {','.join(kept)}"


def align(retail, candidate, relocated):
    """Edit script between two instruction streams.

    -> (script, edits, reloc_only).  `relocated` holds candidate instruction
    indices whose operand the linker owns; a one-for-one replacement that
    differs only there is counted separately, not as an edit.
    """
    matcher = difflib.SequenceMatcher(None, retail, candidate, autojunk=False)
    script, edits, reloc_only = [], 0, 0
    for tag, i1, i2, j1, j2 in matcher.get_opcodes():
        if tag == "equal":
            continue
        if tag == "replace" and (i2 - i1) == (j2 - j1) and all(
                j in relocated and strip_immediates(retail[i1 + s]) == strip_immediates(candidate[j])
                for s, j in enumerate(range(j1, j2))):
            reloc_only += i2 - i1
            script.append(("reloc", i1, i2, j1, j2))
            continue
        edits += max(i2 - i1, j2 - j1)
        script.append((tag, i1, i2, j1, j2))
    return script, edits, reloc_only


def trim_zero_tail(data, floor=0):
    """Drop trailing all-zero words (alignment padding) but keep at least `floor` bytes."""
    while len(data) >= 4 and len(data) > floor and not any(data[-4:]):
        data = data[:-4]
    return data


# ---------------------------------------------------------------- scoring

class Score(dict):
    """nd, edits, first (byte offset of first diff), size, window, obj_insns,
    retail_insns, exact (verify.py would report MATCH), error."""


def retail_stream(env, addr, window, obj_len=0):
    return trim_zero_tail(env.retail.bytes_at(addr, window), obj_len)


def score_symbol(env, obj, symbol, addr, window, marker_map=None):
    """Score one compiled symbol against retail exactly as verify.py does."""
    try:
        body, rels = obj.function(symbol)
    except KeyError:
        return Score(error=f"symbol {symbol} not in object")
    win = env.retail.bytes_at(addr, window)
    verify.check_literal_relocs(obj, body, rels, win, env.retail)
    nd, first = verify.compare(body, rels, win)
    try:
        owned, _ = verify.compare_owned_data_relocations(obj, symbol, addr, env.retail, marker_map or {})
    except (KeyError, IndexError, ValueError):
        owned = 0
    nd += owned
    tail = win[len(body):]
    size_bad = len(body) > window or any(tail)
    retail_bytes = trim_zero_tail(win, len(body))
    r_text, o_text = decode(retail_bytes, addr), decode(body, 0)
    _, edits, reloc_only = align(r_text, o_text, {r["offset"] // 4 for r in rels})
    return Score(nd=nd, edits=edits, first=(first[0] if first else None), size=len(body),
                 window=window, obj_insns=len(o_text), retail_insns=len(r_text),
                 exact=(nd == 0 and not size_bad), size_bad=size_bad, error=None)


def file_marker_map(site, drop=None):
    """{symbol: retail addr} for the file's markers (verify.py passes the same map)."""
    return {m["name"]: m["addr"] for m in site.markers() if m["name"] and m["name"] != drop}


# ---------------------------------------------------------------- batch scoring

def rename_symbol(text, name, suffix):
    return re.sub(rf"\b{re.escape(name)}\b", name + suffix, text)


def score_candidates(site, candidates, jobs=1, batch=0, log=None):
    """Score {label: replacement definition text} against retail.

    Isolated mode (batch == 0): one compile of the real unit per candidate, exact
    verify.py fidelity.  Batch mode: up to `batch` renamed copies of the
    candidates in one translation unit (function symbol `NAME__vK`); a chunk that
    fails to compile is bisected down to the offending candidates.  Returns
    {label: Score} (Score.error set when the candidate did not compile).
    """
    from concurrent.futures import ThreadPoolExecutor
    env = Env.get()
    window = env.window(site.addr)
    base_map = file_marker_map(site, drop=site.name)
    results = {}
    objdir = tempfile.mkdtemp(prefix="p3lever_")
    import atexit, shutil
    atexit.register(shutil.rmtree, objdir, ignore_errors=True)

    def one(label, text):
        obj, out = compile_text(site.path, site.splice(text), env.cfg, objdir)
        if obj is None:
            return label, Score(error=_first_error(out))
        mm = dict(base_map)
        mm[site.name] = site.addr
        return label, score_symbol(env, obj, site.name, site.addr, window, mm)

    def chunk(items):
        names = [f"__v{i}" for i in range(len(items))]
        # keep the original definition first: other functions in the unit may call it before any prototype
        body = site.region + "\n\n" + "\n\n".join(rename_symbol(t, site.name, n) for (_, t), n in zip(items, names))
        obj, out = compile_text(site.path, site.splice(body), env.cfg, objdir)
        if obj is None:
            if len(items) == 1:
                return {items[0][0]: Score(error=_first_error(out))}
            mid = len(items) // 2
            res = chunk(items[:mid])
            res.update(chunk(items[mid:]))
            return res
        res = {}
        for (label, _), n in zip(items, names):
            sym = site.name + n
            mm = dict(base_map)
            mm[sym] = site.addr
            res[label] = score_symbol(env, obj, sym, site.addr, window, mm)
        return res

    items = list(candidates.items())
    try:
        with ThreadPoolExecutor(max_workers=max(1, jobs)) as pool:
            if batch and batch > 1:
                parts = [items[i:i + batch] for i in range(0, len(items), batch)]
                for res in pool.map(chunk, parts):
                    results.update(res)
            else:
                for label, sc in pool.map(lambda it: one(*it), items):
                    results[label] = sc
    finally:
        import shutil
        shutil.rmtree(objdir, ignore_errors=True)
    return results


def _first_error(output):
    """One-line summary of the compiler's first error (MWCC puts the message on the line after `Error:`)."""
    lines = [ln.strip().lstrip("#").strip() for ln in output.splitlines()]
    for i, line in enumerate(lines):
        if line.startswith("Error:") or "Error:" in line:
            msg = next((x for x in lines[i + 1:i + 4] if x and not set(x) <= set("^ -")), "")
            return (msg or line)[:160]
    return (next((x for x in reversed(lines) if x), "compile failed"))[:160]


def format_table(results, order=None, sort="nd"):
    """Text table of {label: Score}, best first."""
    def key(item):
        s = item[1]
        if s.get("error"):
            return (2, 0, 0, item[0])
        if sort == "edits":
            return (0, s["edits"], s["nd"], item[0])
        return (0 if s["exact"] else 1, s["nd"], s["edits"], item[0])
    rows = sorted(results.items(), key=key)
    out = [f"{'candidate':<28} {'nd':>5} {'edits':>5} {'first':>6} {'obj/retail insns':>17}  note"]
    for label, s in rows:
        if s.get("error"):
            out.append(f"{label:<28} {'-':>5} {'-':>5} {'-':>6} {'-':>17}  {s['error']}")
            continue
        note = "EXACT (verify would report MATCH)" if s["exact"] else (
            "bytes match but object size/tail differs" if s["nd"] == 0 and s["size_bad"] else "")
        first = "-" if s["first"] is None else f"+{s['first']}"
        out.append(f"{label:<28} {s['nd']:>5} {s['edits']:>5} {first:>6} "
                   f"{str(s['obj_insns']) + '/' + str(s['retail_insns']):>17}  {note}")
    return "\n".join(out)

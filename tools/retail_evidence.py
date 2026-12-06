#!/usr/bin/env python3
"""Retail-binary witnesses for first-party names: what each function of the retail ELF itself references.

The names in config/name_sources.txt are only as good as their witness. This module reads the retail
executable (the same file `tools/verify.py` compares against: `P3_RETAIL_ELF`) and, per function window of
`tools/slus21621_functions.json`, extracts with a small linear register tracker (lui/addiu/ori/move, the way
the compiler materialises addresses):

  strings   the NUL-terminated .rodata texts the function takes the address of (assert file literals,
            debug messages, task names);
  calls     the functions it calls (jal, and a `j` out of its own window);
  fnargs    function addresses passed in the argument registers of a call: (callee, argument index, address),
            which is how a task callback is registered (`kwlnTaskCreate(parent, "name", prio, update,
            destroy, work)`: update = argument 3, destroy = argument 4).

Nothing here proves a name right; it finds text and edges the retail binary contains, which a name can be
checked against (tools/name_audit.py --truth, docs/naming.md).

    python tools/retail_evidence.py 003cf960            # one function
    python tools/retail_evidence.py --units             # the retail assert-literal units (address ranges)
"""
from __future__ import annotations

import json
import os
import re
import struct
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]
WINDOWS = REPO / "tools" / "slus21621_functions.json"
GP = 0x007D2CF0                      # _gp (config/symbols_recovered.txt, type:gp)
TEXT = (0x00100000, 0x005A0000)      # game and vendor code
ROSTR = (0x005A0000, 0x008AC000)     # read-only and initialised data: where string literals live (CRI texts sit past 0x7c0000)
FILE_RE = re.compile(r"^[\w./\\-]+\.(?:c|cpp|h)$")

# destination register writers (op -> field); anything not listed writes no GPR
_I_RT = {0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x18, 0x19, 0x1A, 0x1B, 0x1E,
         0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x37, 0x30}
_R_NOWRITE = {0x08, 0x0C, 0x0D, 0x0F, 0x11, 0x13}   # jr, syscall, break, sync, mthi, mtlo


class Retail:
    """The retail ELF: byte access by virtual address, string reading, function windows."""

    def __init__(self, path=None, windows=None):
        path = path or os.environ.get("P3_RETAIL_ELF")
        if not path or not Path(path).is_file():
            raise FileNotFoundError("retail ELF not found (set P3_RETAIL_ELF)")
        self.data = Path(path).read_bytes()
        d = self.data
        phoff = struct.unpack_from("<I", d, 0x1C)[0]
        phentsize, phnum = struct.unpack_from("<HH", d, 0x2A)
        self.segs = []
        for i in range(phnum):
            p_type, p_off, p_vaddr, _pa, p_filesz, _ms, _fl, _al = struct.unpack_from(
                "<8I", d, phoff + i * phentsize)
            if p_type == 1 and p_filesz:
                self.segs.append((p_vaddr, p_off, p_filesz))
        wins = json.loads(Path(windows or WINDOWS).read_text())["windows"]
        self.windows = {int(a, 16): n for a, n in wins.items()}
        self.starts = sorted(self.windows)
        self.startset = set(self.starts)
        self._str = {}

    def off(self, v):
        for va, o, n in self.segs:
            if va <= v < va + n:
                return o + v - va
        return None

    def words(self, addr, size):
        o = self.off(addr)
        return struct.unpack_from("<%dI" % (size // 4), self.data, o)

    def cstr(self, v):
        """The printable text at v ('' when v does not start a string)."""
        if v in self._str:
            return self._str[v]
        out = ""
        o = self.off(v)
        if o is not None and ROSTR[0] <= v < ROSTR[1]:
            end = self.data.find(b"\0", o, o + 400)
            if end > o:
                raw = self.data[o:end]
                if all(c in (9, 10, 13) or 32 <= c < 127 or c >= 0x81 for c in raw) and len(raw) >= 2:
                    out = raw.decode("shift_jis", "replace")
        self._str[v] = out
        return out


def _writes(w):
    """The GPR an instruction writes (or None)."""
    op = w >> 26
    rs, rt, rd = (w >> 21) & 31, (w >> 16) & 31, (w >> 11) & 31
    if op == 0:
        f = w & 63
        return None if f in _R_NOWRITE or (f in (0x18, 0x19, 0x1A, 0x1B) and rd == 0) else rd
    if op in _I_RT:
        return rt
    if op == 0x03:
        return 31
    if op == 0x11 and rs in (0, 2):         # mfc1 / cfc1
        return rt
    if op == 0x10 and rs == 0:              # mfc0
        return rt
    if op == 0x12 and rs in (1, 2):         # qmfc2 / cfc2
        return rt
    if op == 0x1C:                          # MMI
        return rd
    return None


def _step(regs, w):
    """Apply one instruction to the register tracker (in place)."""
    op = w >> 26
    rs, rt, rd = (w >> 21) & 31, (w >> 16) & 31, (w >> 11) & 31
    imm = w & 0xFFFF
    simm = imm - 0x10000 if imm & 0x8000 else imm
    dst = _writes(w)
    if dst is None or dst == 0:
        return
    val = None
    if op == 0x0F:                                           # lui
        val = imm << 16
    elif op in (0x08, 0x09, 0x18, 0x19):                     # addi/addiu/daddi/daddiu
        base = 0 if rs == 0 else regs[rs]
        if base is not None:
            val = (base + simm) & 0xFFFFFFFF
    elif op == 0x0D:                                         # ori
        base = 0 if rs == 0 else regs[rs]
        if base is not None:
            val = base | imm
    elif op == 0 and (w & 63) in (0x21, 0x2D, 0x25, 0x20, 0x2C):   # addu/daddu/or/add/dadd
        a = 0 if rs == 0 else regs[rs]
        b = 0 if rt == 0 else regs[rt]
        if (w & 63) == 0x25:
            if rt == 0:
                val = a
            elif rs == 0:
                val = b
        elif rt == 0:
            val = a
        elif rs == 0:
            val = b
    regs[dst] = val


def scan(rt: Retail, addr: int, size: int | None = None):
    """-> {"strings": [(addr, text)], "calls": [addr], "fnargs": [(callee, argindex, fn)]}."""
    size = size or rt.windows.get(addr, 0)
    words = rt.words(addr, size) if size else ()
    regs = [None] * 32
    regs[0] = 0
    regs[28] = GP
    strings, calls, fnargs = [], [], []
    end = addr + size
    n = len(words)
    clear_at = -1
    for i, w in enumerate(words):
        pc = addr + 4 * i
        op = w >> 26
        _step(regs, w)
        dst = _writes(w)
        # an address formed by this instruction?
        if dst and regs[dst] is not None and op in (0x09, 0x0D, 0x19):
            v = regs[dst]
            if ROSTR[0] <= v < ROSTR[1]:
                s = rt.cstr(v)
                if s:
                    strings.append((v, s))
        if i == clear_at:                 # the delay slot of a call has run: caller-saved registers are gone
            for r in list(range(1, 16)) + [24, 25, 31]:
                regs[r] = None
        # a call: jal, or `j` leaving the window (tail call); arguments as the delay slot leaves them
        tgt = None
        if op == 0x03:
            tgt = (w & 0x3FFFFFF) << 2 | (pc & 0xF0000000)
        elif op == 0x02:
            t = (w & 0x3FFFFFF) << 2 | (pc & 0xF0000000)
            if not (addr <= t < end):
                tgt = t
        if tgt is not None:
            calls.append(tgt)
            snap = list(regs)
            if i + 1 < n:
                _step(snap, words[i + 1])
            for a in range(4, 12):
                v = snap[a]
                if v is not None and v in rt.startset and v != addr:
                    fnargs.append((tgt, a - 4, v))
                elif v is not None and ROSTR[0] <= v < ROSTR[1] and a - 4 < 4:
                    s = rt.cstr(v)
                    if s:
                        strings.append((v, s))
            clear_at = i + 1
    # de-duplicate, keep order
    seen = set()
    uniq = []
    for v, s in strings:
        if (v, s) not in seen:
            seen.add((v, s))
            uniq.append((v, s))
    return {"strings": uniq, "calls": calls, "fnargs": fnargs}


def scan_all(rt: Retail):
    """{addr: scan(...)} for every function window."""
    return {a: scan(rt, a) for a in rt.starts}


def units(rt: Retail, ev):
    """Retail assert-literal units: [(first_addr, last_addr, literal)] by the file literals in function
    bodies. A function with no literal between two functions with the same one belongs to that unit."""
    lit = {}
    for a in rt.starts:
        files = [s for _v, s in ev[a]["strings"] if FILE_RE.match(s)]
        if files:
            lit[a] = files[0]
    out = []
    cur = None
    for a in rt.starts:
        f = lit.get(a)
        if f is None:
            continue
        if cur and cur[2] == f:
            cur[1] = a
        else:
            cur = [a, a, f]
            out.append(cur)
    return [tuple(x) for x in out]


def main(argv=None):
    argv = list(sys.argv[1:] if argv is None else argv)
    rt = Retail()
    if argv and argv[0] == "--units":
        ev = scan_all(rt)
        for a, b, f in units(rt, ev):
            print("%08x-%08x %s" % (a, b, f))
        return 0
    for a in argv:
        addr = int(a, 16)
        r = scan(rt, addr)
        print("%08x size %d" % (addr, rt.windows.get(addr, 0)))
        for v, s in r["strings"]:
            print("  string %08x %r" % (v, s))
        print("  calls", " ".join("%08x" % c for c in r["calls"]))
        for c, k, f in r["fnargs"]:
            print("  fnarg  call %08x arg%d = %08x" % (c, k, f))
    return 0


if __name__ == "__main__":
    sys.exit(main())

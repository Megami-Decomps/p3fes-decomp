#!/usr/bin/env python3
"""Results the C never returns but retail's callers read ("the result passed through by accident").

MWCC leaves `$v0` (`$f0`) as the last call or computation left it, so a matching C function may end a path without a `return`, or be declared `void` although
its last statement is a call whose value retail hands on. The bytes match because the register is simply left alone; as C it is undefined behaviour, and a port
that compiles the same source for another target (another register allocation, an instrumented build, another optimiser) returns whatever happens to be in the
return register. `func_00180c40` (datCalendar.c, the calendar task's morning update) ended a branch with `func_0017fe10(clndTask);`, a `void` function whose last
statement is `K_Fldrc_CreateEverydayScriptTask(clndTask);`: retail hands that call's task back to the scheduler as the successor task, and the Orpheus port
lost it (docs/notes/recovery-inventory-31.md). The original source returned the value; the plausible source does too.

Two sources, nothing else: the compiler's own flow analysis and retail's instructions (the retail ELF, decoded with rabbitizer).

  FALL-OFF  a function that is not `void` and has a path to its closing brace or a bare `return;`: `mwccps2 -w on` says "return value expected" (switches
            with a `default`, `for (;;)` and `while (1)` are understood; a call that never returns is not). Every unit the default compiler builds is compiled
            once with its own flags (the units' warnings are cached under build/). Classified by retail: FALL-OFF (a retail caller reads the result, directly or
            behind a chain of pass-throughs, or the function has no address), FALL-OFF-CB (a callback: its indirect callers read it), FALL-OFF-PASSIVE (nobody
            reads it: the function is mistyped, or lacks a `return`).
  VOID      a function defined `void` whose retail result is read: some retail caller reads `$v0` or `$f0` after the call (an operand, an argument, a store)
            before overwriting it. A `void` function has no result to read, so the C is typed wrongly or ends in a call whose value it hands on:
            `return callee(...)` and the callee's true type are the fix.

  NARROW-CB a function whose retail address is held in a data word (a function-pointer table) or formed by a `lui`/`addiu` pair (a callback) but whose C return type is
            narrow (`u8`, `s8`, `u16`, `s16`, `char`, `short`, `bool` as a byte). Retail's callers of a table slot read a whole register (the slot is typed `int` in the
            original source, or the indirect call site would extend the result), so the definition, the slot type and the callers must agree on a full-width result:
            a narrow definition behind a wide slot is a wrong declaration (a port that reads the register through the slot gets the stale upper bits). The fix is the
            definition returning `s32`/`u32` (when retail's return is a full 0/1 or full-width value and the function still matches) or a narrow slot with a narrow
            result the callers extend; a line in the allowlist is for a function that measurably cannot be widened.
  NARROW-SLOT a function-pointer type (a struct field, a typedef, a parameter, a local) whose result is narrow: `u8 (*check)()`. The functions behind such a slot are held
            by retail tables and return a whole register, so the slot is wide unless every caller measurably extends the result (`andi $v0,$v0,0xFFFF` after the `jalr`),
            which is a line in the allowlist with that instruction.

The soft classes are listed with `--all` and never fail: VOID-CHAIN (a result read only behind a chain of pass-throughs: `jal f; ...; jr ra` with `$v0` untouched, or a
tail `j f`; the chain ends at a FALL-OFF or VOID root, and `return callee(...)` against a void callee does not compile, so fixing the roots types the chain), VOID-CB
(a callback: the readers are indirect) and VOID-N (retail never writes `$v0` in the function, so a "reader" sees the caller's own value, which the compiler kept in
`$v0` across a call to a same-unit function it knew leaves the register alone, docs/matching-levers.md C.7).

A finding is fixed in the source or listed in `config/return_audit_allowlist.txt` (`function | class | reason`): a function whose retail code itself falls off (the
original source has no `return`, and `return x;` measurably costs bytes). The list may only shrink: a line must also be in the frozen seed
`config/return_audit_seed.txt`, a line whose finding is gone is stale, and a line without a reason fails. The third-party trees (RenderWare, CRI ADX, SCE, the C
runtime: `src/rw`, `src/cri`, `src/sce`, `src/lib`, `src/libc_core.c`, ...) hold Ghidra-typed stubs whose results retail's callers read; their hard findings are a
baseline, `config/return_audit_vendor.txt` (`function | class`): a new one fails the gate, a line whose finding is gone fails it too, and `--update` removes such lines
and never adds one (it creates the file when it is absent).

    python tools/return_audit.py [--gate] [--all] [--update] [--no-compile] [-j N]

`--no-compile` runs only the VOID check (no compiler). The retail table is cached in build/return_audit_retail.json (keyed by the ELF's SHA-1 and this tool's version);
`--refresh` rebuilds it, `--dump-retail ADDR...` prints a function's row. Tests: tests/test_return_audit.py.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(REPO / "tools"))

ALLOWLIST = REPO / "config" / "return_audit_allowlist.txt"
SEED = REPO / "config" / "return_audit_seed.txt"
VENDOR = REPO / "config" / "return_audit_vendor.txt"
VENDOR_DIRS = ("src/rw/", "src/cri/", "src/sce/", "src/lib/", "include/cri/", "include/rw/", "include/sce/", "include/lib/")
VENDOR_FILES = ("src/crt0.c", "src/libc_core.c", "src/libcdvd.c", "src/_divdi3.c", "src/_moddi3.c")
CACHE = REPO / "build" / "return_audit_retail.json"
WARN_CACHE = REPO / "build" / "return_audit_warnings.json"
VERSION = 4
V0, RA = 2, 31


# ============================================================ retail side

class Ins:
    """One decoded retail instruction: the registers it reads and writes, and what it does to the control flow."""
    __slots__ = ("pc", "word", "mn", "gr", "gw", "fr", "fw", "cond_write", "call", "ret", "jr_other", "branch", "likely", "uncond", "jump", "tgt", "delay")

    def __init__(self, pc):
        self.pc = pc
        self.word = 0
        self.mn = "unk"
        self.gr = frozenset()          # general registers read
        self.gw = frozenset()          # general registers written (unconditionally)
        self.fr = frozenset()          # float registers read
        self.fw = frozenset()          # float registers written
        self.cond_write = False        # movn/movz: writes only when the condition holds
        self.call = False              # jal / jalr
        self.ret = False               # jr $ra
        self.jr_other = False          # jr through another register (a jump table)
        self.branch = False            # conditional branch
        self.likely = False            # branch-likely: the delay slot runs only when taken
        self.uncond = False            # `b`: a branch that is always taken
        self.jump = False              # j (unconditional, with a target)
        self.tgt = None                # branch / j / jal target
        self.delay = False


_RAB = None


def _rabbitizer():
    global _RAB
    if _RAB is None:
        import rabbitizer
        _RAB = (rabbitizer, rabbitizer.InstrCategory.R5900)
    return _RAB


def decode(word: int, pc: int) -> Ins:
    """Decode one little-endian word of the R5900 text into an Ins; an unimplemented word is opaque (reads and writes nothing)."""
    rab, cat = _rabbitizer()
    out = Ins(pc)
    out.word = word
    i = rab.Instruction(word, pc, category=cat)
    if not i.isValid():
        return out
    out.mn = i.getOpcodeName()
    gr, fr, fw = set(), set(), set()
    if i.readsRs():
        gr.add(i.rs.value)
    if i.readsRt():
        gr.add(i.rt.value)
    if i.readsRd():
        gr.add(i.rd.value)
    if i.readsFs():
        fr.add(i.fs.value)
    if i.readsFt():
        fr.add(i.ft.value)
    if i.readsFd():
        fr.add(i.fd.value)
    if i.modifiesFs():
        fw.add(i.fs.value)
    if i.modifiesFt():
        fw.add(i.ft.value)
    if i.modifiesFd():
        fw.add(i.fd.value)
    dest = i.getDestinationGpr()
    out.cond_write = out.mn in ("movn", "movz")
    gw = set()
    if dest is not None and dest.value != 0:
        gw.add(dest.value)
    out.gr = frozenset(gr - {0})
    out.gw = frozenset(gw)
    out.fr = frozenset(fr)
    out.fw = frozenset(fw)
    out.delay = i.hasDelaySlot()
    out.call = i.isFunctionCall()
    out.ret = i.isJrRa()
    out.jr_other = i.isJrNotRa() if hasattr(i, "isJrNotRa") else False
    out.branch = i.isBranch()
    out.likely = i.isBranchLikely()
    out.uncond = i.isUnconditionalBranch()
    if out.branch:
        out.tgt = i.getBranchVramGeneric()
    elif i.isJumpWithAddress():
        out.tgt = i.getInstrIndexAsVram()
        out.jump = not out.call
    return out


class Fn:
    """A retail function: its decoded instructions and the control-flow queries the analysis needs."""

    def __init__(self, addr: int, ins: list):
        self.addr = addr
        self.ins = ins
        self.end = addr + 4 * len(ins)

    def index(self, pc):
        if pc is None or pc < self.addr or pc >= self.end or (pc - self.addr) % 4:
            return None
        return (pc - self.addr) // 4

    def succs(self, j):
        """Execution successors of instruction j. A branch, jump or call continues into its delay slot; the delay slot continues to the targets (a call
        and a jump through a register are left to the callers of this method: a call is where a result is replaced, a `jr` ends the function)."""
        ins = self.ins
        n = len(ins)
        if j >= 1 and ins[j - 1].delay:
            b = ins[j - 1]
            if b.ret or b.jr_other:
                return []
            if b.call:
                return [j + 1] if j + 1 < n else []
            out = []
            t = self.index(b.tgt)
            if t is not None:
                out.append(t)
            if b.branch and not b.uncond and j + 1 < n:
                out.append(j + 1)
            return out
        return [j + 1] if j + 1 < n else []


def result_use(fn: Fn, k: int):
    """For the call at instruction k: (v0 read, f0 read, v0 returned on, f0 returned on) -- what the instructions after the call do with the callee's result.

    The delay slot (k + 1) runs before the callee, so the first instruction that sees the result is k + 2. A read in the arguments or delay slot of a LATER
    call counts (`jal g` with `$v0` in its delay slot), a write kills the value, and a `jr $ra` reached with the register still alive hands it on."""
    n = len(fn.ins)
    start = k + 2
    if start >= n:
        return False, False, False, False
    seen = set()
    stack = [(start, True, True)]
    read_i = read_f = through_i = through_f = False
    while stack:
        j, va, fa = stack.pop()
        if not (va or fa) or (j, va, fa) in seen or j >= n:
            continue
        seen.add((j, va, fa))
        i = fn.ins[j]
        if i.call:
            for x in ([i, fn.ins[j + 1]] if j + 1 < n else [i]):
                read_f = read_f or (fa and 0 in x.fr)
                read_i = read_i or (va and V0 in x.gr)
            continue
        if fa and 0 in i.fr:
            read_f = True
        if va and V0 in i.gr:
            read_i = True
        if V0 in i.gw and not i.cond_write:
            va = False
        if 0 in i.fw:
            fa = False
        if i.ret:
            # the delay slot runs before the return lands: it may still write or read the result register
            d = fn.ins[j + 1] if j + 1 < n else None
            if d is not None:
                read_f = read_f or (fa and 0 in d.fr)
                read_i = read_i or (va and V0 in d.gr)
                if V0 in d.gw and not d.cond_write:
                    va = False
                if 0 in d.fw:
                    fa = False
            through_i = through_i or va
            through_f = through_f or fa
            continue
        for t in fn.succs(j):
            stack.append((t, va, fa))
    return read_i, read_f, through_i, through_f


def ret_sources(fn: Fn) -> str:
    """Where `$v0`/`$f0` come from at each return of fn: n (untouched: the caller's own value), v (written here), f ($f0 written), c (a call's result handed on)."""
    ins = fn.ins
    n = len(ins)
    if not n:
        return "-"
    before = [None] * n
    before[0] = frozenset("n")
    work = [0]
    exits = set()
    while work:
        j = work.pop()
        st = before[j]
        i = ins[j]
        if j >= 1 and ins[j - 1].call:
            out = frozenset("c")
        elif V0 in i.gw and not i.cond_write:
            out = frozenset("v")
        elif 0 in i.fw:
            out = frozenset("f")
        else:
            out = st
        if j >= 1 and ins[j - 1].ret:
            exits |= out
        if j >= 1 and ins[j - 1].jump and fn.index(ins[j - 1].tgt) is None:
            exits |= frozenset("c")        # a tail call hands the callee's result on
        for t in fn.succs(j):
            cur = before[t]
            if cur is None or not out <= cur:
                before[t] = out if cur is None else cur | out
                work.append(t)
    return "".join(sorted(exits)) or "-"


def analyze(fns: dict, fnptr: set = frozenset()) -> dict:
    """{addr: {rv, rf, nc, rvt, fp, fpt, rsrc, thby}} for every function of FNS ({addr: Fn}); FNPTR holds the function starts a data word or a `lui`/`addiu` pair names.

    rv / rf: callers that read $v0 / $f0 after the call. rvt: the readers counting those behind a chain of pass-throughs: a caller that returns the register on
    (`jal f` ... `jr $ra` with it untouched, a tail `j f`) hands f's result to ITS callers, and only that register's readers count (`$v0` through a `$v0` chain, `$f0`
    through a `$f0` chain: a caller that leaves `$f0` alone because it returns an integer is no float pass-through). fp / fpt: the function, or a function it hands its
    result on to, is a callback (its indirect callers read it). thby: the callers that hand the result on."""
    rv, rf, nc = {}, {}, {}
    hand_i, hand_f = {}, {}
    for addr, fn in fns.items():
        for k, i in enumerate(fn.ins):
            tgt = i.tgt
            if i.jump and fn.index(tgt) is None and tgt in fns:        # a tail call hands both registers on
                nc[tgt] = nc.get(tgt, 0) + 1
                hand_i.setdefault(tgt, set()).add(addr)
                hand_f.setdefault(tgt, set()).add(addr)
                continue
            if not (i.call and i.tgt is not None) or tgt not in fns:
                continue
            nc[tgt] = nc.get(tgt, 0) + 1
            ri, rfl, ti, tf = result_use(fn, k)
            if rfl:
                rf[tgt] = rf.get(tgt, 0) + 1
            if ri:
                rv[tgt] = rv.get(tgt, 0) + 1
            if ti and not ri:
                hand_i.setdefault(tgt, set()).add(addr)
            if tf and not rfl:
                hand_f.setdefault(tgt, set()).add(addr)

    def reach(f, hand, readers, visiting=()):
        n = readers.get(f, 0)
        for g in sorted(hand.get(f, ())):
            if g != f and g not in visiting:
                n += reach(g, hand, readers, visiting + (f,))
        return n

    def callback(f, visiting=()):
        if f in fnptr:
            return True
        for g in sorted(hand_i.get(f, set()) | hand_f.get(f, set())):
            if g != f and g not in visiting and callback(g, visiting + (f,)):
                return True
        return False

    out = {}
    for addr, fn in fns.items():
        out[addr] = dict(rv=rv.get(addr, 0), rf=rf.get(addr, 0), nc=nc.get(addr, 0),
                         rvt=reach(addr, hand_i, rv) + reach(addr, hand_f, rf), fp=1 if addr in fnptr else 0, fpt=1 if callback(addr) else 0,
                         rsrc=ret_sources(fn), thby=sorted(hand_i.get(addr, set()) | hand_f.get(addr, set())))
    return out


def data_ranges(yaml_path=None, vram=0x100000):
    """The (low, high) address ranges of retail's data, from the splat map's `bin` subsegments (`- [0x4a2000, bin, data1]`): the words there are tables, not code."""
    path = Path(yaml_path) if yaml_path else REPO / "config" / "slus21621.yaml"
    text = path.read_text()
    subs = [(int(m.group(1), 16), m.group(2)) for m in re.finditer(r"-\s*\[(0x[0-9a-fA-F]+),\s*(\w+),", text)]
    end = re.search(r"-\s*\[(0x[0-9a-fA-F]+),\s*bss,", text)
    last = int(end.group(1), 16) if end else None
    out = []
    for k, (off, kind) in enumerate(subs):
        nxt = subs[k + 1][0] if k + 1 < len(subs) else last
        if kind == "bin" and nxt is not None:
            out.append((vram + off, vram + nxt))
    return out


def function_pointers(elf, starts: set, ranges, fns: dict) -> set:
    """Function starts that retail takes the address of: a word of a data range that equals a start, or a `lui` + `addiu`/`ori` pair that forms one."""
    taken = set()
    for lo, hi in ranges:
        lo += (-lo) % 4
        data = elf.bytes_at(lo, ((hi - lo) // 4) * 4)
        for p in range(0, len(data), 4):
            w = int.from_bytes(data[p:p + 4], "little")
            if w in starts:
                taken.add(w)
    for fn in fns.values():
        ins = fn.ins
        for k, i in enumerate(ins):
            if i.mn != "lui" or len(i.gw) != 1:
                continue
            reg = next(iter(i.gw))
            high = (i.word & 0xffff) << 16
            for j in range(k + 1, min(k + 8, len(ins))):
                x = ins[j]
                if reg in x.gw:
                    if x.mn in ("addiu", "daddiu", "ori") and reg in x.gr:
                        lo = x.word & 0xffff
                        if x.mn != "ori" and lo & 0x8000:
                            lo -= 0x10000
                        v = (high + lo) & 0xffffffff
                        if v in starts:
                            taken.add(v)
                    break
    return taken


# ---- the loader: the ELF, the function windows

def load_retail(refresh=False):
    """{addr: row} for every retail function (the cached analysis, rebuilt when the ELF or this tool changed)."""
    import verify
    cfg = verify.load_config()
    elf_path = cfg["retail_elf"]
    sha = hashlib.sha1(Path(elf_path).read_bytes()).hexdigest()
    if not refresh and CACHE.is_file():
        try:
            blob = json.loads(CACHE.read_text())
            if blob.get("sha1") == sha and blob.get("version") == VERSION:
                return {int(a, 16): r for a, r in blob["rows"].items()}
        except (ValueError, KeyError):
            pass
    fns, fnptr = build_functions(elf_path)
    rows = analyze(fns, fnptr)
    CACHE.parent.mkdir(parents=True, exist_ok=True)
    CACHE.write_text(json.dumps({"sha1": sha, "version": VERSION, "rows": {"%08x" % a: r for a, r in rows.items()}}, separators=(",", ":")))
    return rows


def build_functions(elf_path):
    import verify
    import lever_lib
    env = lever_lib.Env.get()
    starts = sorted({int(a, 16) for a in env.sizes["windows"]} | set(lever_lib.repo_marker_addrs()))
    elf = env.retail
    fns = {}
    for k, addr in enumerate(starts):
        end = starts[k + 1] if k + 1 < len(starts) else addr + 4
        w = env.sizes["windows"].get("%08x" % addr)
        if w:
            end = min(end, addr + w) if end > addr + w else end
        if end <= addr or end - addr > 0x20000:
            continue
        try:
            data = elf.bytes_at(addr, end - addr)
        except ValueError:
            continue
        ins = []
        for p in range(0, len(data) - 3, 4):
            word = int.from_bytes(data[p:p + 4], "little")
            ins.append(decode(word, addr + p))
        fns[addr] = Fn(addr, ins)
    return fns, function_pointers(elf, set(fns), data_ranges(), fns)


# ============================================================ source side

def _blank(text):
    import c_items
    return c_items.blank_out(text)


def is_vendor(rel: str) -> bool:
    """A file of a third-party tree (RenderWare, CRI ADX, the SCE libraries, the C runtime): Ghidra-typed stubs, judged against a baseline instead of reasons."""
    return rel.startswith(VENDOR_DIRS) or rel in VENDOR_FILES


STORAGE = {"static", "inline", "__inline", "extern", "__inline__", "register"}


def return_type(item_text: str, name: str):
    """The return type of the function an item defines, as a token string (storage classes dropped), or None when the head cannot be read."""
    code = _blank(item_text)
    m = re.search(r"(?<![\w$])" + re.escape(name) + r"\s*\(", code)
    if not m:
        return None
    toks = [t for t in re.findall(r"[A-Za-z_]\w*|\*", code[:m.start()]) if t not in STORAGE]
    return " ".join(toks)


class Def:
    __slots__ = ("name", "addr", "ret", "file", "start", "end", "nonmatching")

    def __init__(self, name, addr, ret, file, start, end, nonmatching=False):
        self.name, self.addr, self.ret, self.file, self.start, self.end, self.nonmatching = name, addr, ret, file, start, end, nonmatching

    @property
    def void(self):
        return self.ret == "void"


def split_file(path: Path):
    """The function items of one source file: [(name, marker address or None, return type, first line, last line)] (1-based lines)."""
    import c_items
    text = path.read_bytes().decode("latin-1").replace("\r\n", "\n")
    out = []
    for it in c_items.split_items(text):
        if it.kind != "func":
            continue
        for name in it.defines:
            out.append((name, it.marker, return_type(it.text, name), it.start + 1, it.end + 1))
    return out


def name_address(name, marker):
    if marker is not None:
        return marker
    import symnames
    return symnames.name_address(name)


def definitions(root: Path = REPO):
    """{path: [Def]} of every function with a body in src/**/*.c (units and parts)."""
    import srcunits
    out = {}
    headers = sorted((root / "include").rglob("*.h"))
    for path in [*srcunits.all_sources(), *headers]:
        rel = path.relative_to(root).as_posix()
        defs = []
        for name, marker, ret, a, b in split_file(path):
            defs.append(Def(name, name_address(name, marker), ret, rel, a, b))
        out[rel] = defs
    return out


# ---- the compile: `-w on` and the diagnostic "return value expected"

WARN = re.compile(r"^(?P<file>.+?):(?P<line>\d+): warning: return value expected\s*$")
FLAGS = ("-w", "on", "-msgstyle", "gcc")


def parse_warnings(log: str, root: Path = REPO):
    """[(repo-relative file, line)] of every "return value expected" in a compile log."""
    out = []
    for ln in log.splitlines():
        m = WARN.match(ln.strip())
        if not m:
            continue
        f = m.group("file").replace("\\", "/")
        p = Path(f)
        cands = [p] if p.is_absolute() else [root / p, root / "include" / p, root / "src" / p]
        for c in cands:
            c = Path(os.path.normpath(c))
            if c.is_file():
                try:
                    out.append((c.relative_to(root).as_posix(), int(m.group("line"))))
                except ValueError:
                    out.append((c.as_posix(), int(m.group("line"))))
                break
        else:
            out.append((f, int(m.group("line"))))
    return out


def unit_digest(path: Path, cfg, TC):
    import build_cache
    deps = build_cache.project_dependencies(path, [REPO / "include"], REPO)
    h = hashlib.sha1()
    h.update(json.dumps(TC.unit_flags(path)).encode())
    for d in sorted(deps):
        h.update(d.as_posix().encode())
        h.update(d.read_bytes())
    return h.hexdigest()


def compile_warnings(units, jobs=2, cache=True, log=None):
    """{unit: [(file, line)]}: every unit the default compiler builds, compiled once with `-w on`; a unit whose source and headers did not change is not recompiled."""
    import tempfile
    import toolchain as TC
    import verify
    cfg = verify.load_config()
    store = {}
    if cache and WARN_CACHE.is_file():
        try:
            store = json.loads(WARN_CACHE.read_text())
        except ValueError:
            store = {}
    base = tuple(TC.DEFAULT_FLAGS) + FLAGS
    tmp = Path(tempfile.mkdtemp(prefix="p3returns_"))
    results, failed = {}, []

    def one(unit):
        rel = unit.relative_to(REPO).as_posix()
        key = unit_digest(unit, cfg, TC)
        hit = store.get(rel)
        if hit and hit["key"] == key:
            return rel, [tuple(x) for x in hit["warnings"]], key, False
        obj = tmp / (rel.replace("/", "_") + ".o")
        ok, text = TC.compile_unit(unit, cfg, obj, cwd=REPO, base=base)
        return rel, parse_warnings(text), key, (not ok)

    todo = [u for u in units if TC.unit_compiler_id(u) == TC.DEFAULT_COMPILER]
    with ThreadPoolExecutor(max_workers=max(1, jobs)) as ex:
        for rel, warns, key, bad in ex.map(one, todo):
            if bad:
                failed.append(rel)
                continue
            results[rel] = warns
            store[rel] = {"key": key, "warnings": [list(w) for w in warns]}
    if cache:
        WARN_CACHE.parent.mkdir(parents=True, exist_ok=True)
        WARN_CACHE.write_text(json.dumps(store, separators=(",", ":")))
    import shutil
    shutil.rmtree(tmp, ignore_errors=True)
    return results, failed


# ============================================================ findings

class Finding:
    __slots__ = ("cls", "name", "addr", "file", "line", "detail", "hard")

    def __init__(self, cls, name, addr, file, line, detail, hard):
        self.cls, self.name, self.addr, self.file, self.line, self.detail, self.hard = cls, name, addr, file, line, detail, hard

    def row(self):
        return "%-14s %-34s %-9s %-44s %s" % (self.cls, self.name, "%08x" % self.addr if self.addr is not None else "-", "%s:%d" % (self.file, self.line), self.detail)


def readers_text(r):
    parts = []
    direct = r["rv"] + r["rf"]
    if direct:
        parts.append("read by %d retail caller(s)" % direct)
    if r["rvt"] > direct:
        parts.append("%d more behind a chain of pass-throughs" % (r["rvt"] - direct))
    if r["fpt"]:
        parts.append("a callback (its indirect callers read it)")
    return ", ".join(parts) or "no retail caller reads it"


def void_findings(defs_by_file, retail):
    """VOID: a `void` definition whose retail result is read."""
    out = []
    for f, defs in sorted(defs_by_file.items()):
        for d in defs:
            if not d.void or d.addr is None:
                continue
            r = retail.get(d.addr)
            if not r:
                continue
            direct = r["rv"] + r["rf"]
            if direct and not r["rf"] and not ({"v", "c"} & set(r["rsrc"])):
                # retail never writes $v0 here: a "reader" sees the caller's own value, which the compiler kept in $v0 across a call to a same-unit
                # function it knew leaves the register alone (docs/matching-levers.md C.7), not a result
                cls, hard = "VOID-N", False
            elif direct:
                cls, hard = "VOID", True
            elif r["rvt"]:
                cls, hard = "VOID-CHAIN", False
            elif r["fpt"]:
                cls, hard = "VOID-CB", False
            else:
                continue
            out.append(Finding(cls, d.name, d.addr, f, d.start, "retail rsrc=%s: %s" % (r["rsrc"], readers_text(r)), hard))
    return out


def falloff_findings(warnings, defs_by_file, retail):
    """FALL-OFF: a non-void definition that has a path to its closing brace. `warnings` is {unit: [(file, line)]}."""
    out, seen = [], set()
    for unit, ws in sorted(warnings.items()):
        for f, line in ws:
            d = next((x for x in defs_by_file.get(f, ()) if x.start <= line <= x.end), None)
            if d is None:
                key = (f, line)
                if key not in seen:
                    seen.add(key)
                    out.append(Finding("FALL-OFF", "?", None, f, line, "no function definition found around the diagnostic", True))
                continue
            if d.void or (f, d.name) in seen:
                continue
            seen.add((f, d.name))
            r = retail.get(d.addr) if d.addr is not None else None
            if r is None:
                out.append(Finding("FALL-OFF", d.name, d.addr, f, d.start, "no retail row (an unmarked helper or an unnamed address)", True))
            elif r["rv"] + r["rf"] or r["rvt"]:
                out.append(Finding("FALL-OFF", d.name, d.addr, f, d.start, "retail rsrc=%s: %s" % (r["rsrc"], readers_text(r)), True))
            elif r["fpt"]:
                out.append(Finding("FALL-OFF-CB", d.name, d.addr, f, d.start, "retail rsrc=%s: %s" % (r["rsrc"], readers_text(r)), True))
            else:
                out.append(Finding("FALL-OFF-PASSIVE", d.name, d.addr, f, d.start, "retail rsrc=%s: %s" % (r["rsrc"], readers_text(r)), True))
    return out


# ---- NARROW-CB: a narrow-returning function whose address retail takes

NARROW_TYPES = {"u8", "s8", "u16", "s16", "char", "short", "unsigned char", "signed char", "unsigned short", "signed short", "short int", "unsigned short int",
                "uint8_t", "int8_t", "uint16_t", "int16_t", "Uint8", "Sint8", "Uint16", "Sint16"}
BOOL_NAMES = {"bool", "_Bool"}
_BOOL_TYPEDEF = re.compile(r"typedef\s+([A-Za-z_][\w ]*?)\s+bool\s*;")


def file_bool_type(path: Path) -> str:
    """The type a unit's own `typedef <type> bool;` gives bool: the file's, else its unit's (a part is textually included into the unit file, as h_camp.c's
    `typedef int bool;` for _h_camp_*.c); mw_harvest_compat.h makes it `u8` where there is none."""
    import srcunits
    for p in (path, srcunits.unit_of(path)):
        m = _BOOL_TYPEDEF.search(p.read_bytes().decode("latin-1"))
        if m:
            return m.group(1).strip()
    return "u8"


def narrow_findings(defs_by_file, retail, root: Path = REPO):
    """NARROW-CB: a non-void definition with a narrow result type (a byte or halfword, `bool` as the unit's typedef says) whose retail address is a callback."""
    out = []
    for f, defs in sorted(defs_by_file.items()):
        if not f.endswith(".c"):
            continue
        boolt = None
        for d in defs:
            if d.addr is None or d.ret is None:
                continue
            ret = d.ret
            if ret in BOOL_NAMES:
                if boolt is None:
                    boolt = file_bool_type(root / f)
                ret = boolt
            if ret not in NARROW_TYPES:
                continue
            r = retail.get(d.addr)
            if not r or not r["fp"]:
                continue
            out.append(Finding("NARROW-CB", d.name, d.addr, f, d.start, "returns %s but retail takes its address (a function-pointer table or a callback): %s" % (d.ret, readers_text(r)),
                               not is_vendor(f)))
    return out


_SLOT_TYPES = (r"unsigned\s+char|signed\s+char|unsigned\s+short|short|char|u8|s8|u16|s16|bool|_Bool|Uint8|Sint8|Uint16|Sint16|uint8_t|int8_t|uint16_t|int16_t")
_SLOT = re.compile(r"(?<![\w$])(?P<ret>" + _SLOT_TYPES + r")\s*\(\s*\*\s*(?P<name>\w*)\s*\)\s*\(")


def slot_findings(root: Path = REPO, paths=None):
    """NARROW-SLOT: a function-pointer type with a narrow result in first-party code (`u8 (*adminiCheckFunc)();`, `u16 (*onInput)(...)`)."""
    if paths is None:
        import srcunits
        paths = [*srcunits.all_sources(), *sorted((root / "include").rglob("*.h"))]
    out = []
    for path in paths:
        rel = Path(path).resolve().relative_to(Path(root).resolve()).as_posix()
        if is_vendor(rel):
            continue
        text = _blank(path.read_bytes().decode("latin-1").replace("\r\n", "\n"))
        boolt = None
        for m in _SLOT.finditer(text):
            ret = m.group("ret")
            if ret in BOOL_NAMES:
                boolt = boolt or file_bool_type(path)
                if boolt not in NARROW_TYPES:
                    continue
            line = text.count("\n", 0, m.start()) + 1
            out.append(Finding("NARROW-SLOT", m.group("name") or "(unnamed)", None, rel, line,
                               "a function-pointer type returning %s: the functions behind a slot return a whole register" % ret, True))
    return out


# ============================================================ the allowlist and the vendor baseline

SOFT = ("VOID-CHAIN", "VOID-CB", "VOID-N")
ALL_CLASSES = ("FALL-OFF", "VOID", "NARROW-CB", "NARROW-SLOT", "FALL-OFF-CB", "FALL-OFF-PASSIVE") + SOFT


def base_class(c):
    """FALL-OFF-CB and the soft classes are covered by a line of their parent class too (`FALL-OFF`, `VOID`)."""
    return re.sub(r"-(PASSIVE|CB|CHAIN|N)$", "", c)


def read_table(path: Path):
    """[(function, class, reason, line number)] of a `function | class | reason` file."""
    rows = []
    if not path.is_file():
        return rows
    for n, raw in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
        if not raw.strip() or raw.lstrip().startswith("#"):
            continue
        parts = [p.strip() for p in raw.split("|")]
        rows.append((parts[0], parts[1] if len(parts) > 1 else "", " | ".join(parts[2:]) if len(parts) > 2 else "", n))
    return rows


def covers(rows, x):
    """True when a (function, class) row names the finding (its own class, or its parent's)."""
    return (x.name, x.cls) in rows or (x.name, base_class(x.cls)) in rows


def judge(findings, allow, seed, allow_name="config/return_audit_allowlist.txt"):
    """The first-party findings against the reasoned allowlist -> (problems, new): the lines that fail (malformed, no reason, not in the frozen seed, stale)
    and the hard findings no line covers."""
    problems = []
    seeded = {(f, c) for f, c, _r, _n in seed}
    mine = [x for x in findings if not is_vendor(x.file)]
    keys = {(x.name, x.cls) for x in mine} | {(x.name, base_class(x.cls)) for x in mine}
    for f, c, reason, n in allow:
        where = "%s:%d" % (allow_name, n)
        if not f or c not in ALL_CLASSES:
            problems.append("%s: malformed line (`function | FALL-OFF or VOID | reason`)" % where)
        elif len(reason) < 12:
            problems.append("%s: %s %s has no reason" % (where, f, c))
        elif (f, c) not in seeded:
            problems.append("%s: %s %s is not in the frozen seed (config/return_audit_seed.txt): the list may only shrink" % (where, f, c))
        elif (f, c) not in keys:
            problems.append("%s: stale: %s no longer has a %s finding (delete the line)" % (where, f, c))
    rows = {(f, c) for f, c, _r, _n in allow}
    new = [x for x in mine if x.hard and not covers(rows, x)]
    return problems, new


def judge_vendor(findings, baseline, name="config/return_audit_vendor.txt"):
    """The third-party findings against the baseline (`function | class`, one line per finding, no reasons: Ghidra-typed stubs whose retail callers read a result) ->
    (problems, new). A hard finding the baseline does not list is new; a line whose finding is gone is stale."""
    problems = []
    mine = [x for x in findings if is_vendor(x.file)]
    keys = {(x.name, x.cls) for x in mine}
    for f, c, _r, n in baseline:
        if not f or c not in ALL_CLASSES:
            problems.append("%s:%d: malformed line (`function | class`)" % (name, n))
        elif (f, c) not in keys:
            problems.append("%s:%d: stale: %s no longer has a %s finding (delete the line)" % (name, n, f, c))
    rows = {(f, c) for f, c, _r, _n in baseline}
    new = [x for x in mine if x.hard and (x.name, x.cls) not in rows]
    return problems, new


def write_vendor_baseline(findings, path: Path, existing):
    """Ratchet: rewrite the baseline to the hard third-party findings that are still there. Refuses to add one (returns the ones it would have added)."""
    have = {(f, c) for f, c, _r, _n in existing}
    now = {(x.name, x.cls) for x in findings if is_vendor(x.file) and x.hard}
    added = sorted(now - have) if existing else []
    if added:
        return added
    keep = sorted(now if not existing else now & have)
    head = ("# Third-party (RenderWare, CRI ADX, SCE, C runtime) functions that tools/return_audit.py finds hard: a `void` definition whose retail result a caller reads, or a non-void\n"
            "# definition with a path to its closing brace. One `function | class` per line. They are Ghidra-typed stubs (syscall wrappers, plugin thunks); typing them is the vendor work.\n"
            "# The list may only shrink: a new finding fails the gate, a line whose finding is gone fails it too (`python tools/return_audit.py --update` removes them).\n")
    path.write_text(head + "".join("%s | %s\n" % k for k in keep), encoding="utf-8", newline="\n")
    return []


# ============================================================ main

def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--gate", action="store_true", help="exit 1 on a finding the allowlist or the baseline does not cover, or on a bad line")
    ap.add_argument("--all", action="store_true", help="also list the soft findings (VOID-CHAIN, VOID-CB, VOID-N, FALL-OFF-PASSIVE) and the third-party ones")
    ap.add_argument("--update", action="store_true", help="ratchet config/return_audit_vendor.txt down (creates it when absent; never adds a line once it exists)")
    ap.add_argument("--no-compile", action="store_true", help="the VOID check only")
    ap.add_argument("--refresh", action="store_true", help="rebuild the retail table")
    ap.add_argument("--no-cache", action="store_true", help="recompile every unit")
    ap.add_argument("--dump-retail", nargs="*", metavar="ADDR")
    ap.add_argument("-j", type=int, default=2)
    ap.add_argument("--tsv", default="")
    a = ap.parse_args()
    retail = load_retail(a.refresh)
    if a.dump_retail is not None:
        for x in a.dump_retail:
            print(x, retail.get(int(x, 16)))
        return 0
    defs = definitions()
    findings = void_findings(defs, retail) + narrow_findings(defs, retail) + slot_findings()
    nfail = 0
    if not a.no_compile:
        import srcunits
        warnings, failed = compile_warnings(srcunits.unit_sources(), a.j, cache=not a.no_cache)
        nfail = len(failed)
        findings += falloff_findings(warnings, defs, retail)
        for f in failed:
            print("return_audit: %s did not compile for the audit (its findings are missing)" % f, file=sys.stderr)
    allow, seed, vendor = read_table(ALLOWLIST), read_table(SEED), read_table(VENDOR)
    if a.update:
        added = write_vendor_baseline(findings, VENDOR, vendor)
        if added:
            print("return_audit: --update refuses to add third-party findings (fix them): " + ", ".join("%s %s" % k for k in added))
            return 1
        vendor = read_table(VENDOR)
    problems, new = judge(findings, allow, seed)
    vproblems, vnew = judge_vendor(findings, vendor)
    problems += vproblems
    new += vnew
    rows = {(f, c) for f, c, _r, _n in allow}
    vrows = {(f, c) for f, c, _r, _n in vendor}
    for x in sorted(findings, key=lambda x: (is_vendor(x.file), x.cls, x.file, x.line)):
        if is_vendor(x.file):
            status = "baseline" if (x.name, x.cls) in vrows else ("NEW" if x.hard else "info")
            if status == "baseline" and not a.all:
                continue
        else:
            status = "listed" if covers(rows, x) else ("NEW" if x.hard else "info")
        if status == "info" and not a.all:
            continue
        print("%-8s %s" % (status, x.row()))
    for p in problems:
        print("PROBLEM", p)
    if a.tsv:
        Path(a.tsv).write_text("".join("%s\t%s\t%s\t%s:%d\t%s\n" % (x.cls, x.name, "%08x" % x.addr if x.addr is not None else "-", x.file, x.line, x.detail) for x in findings))
    hard = [x for x in findings if x.hard]
    nv = sum(1 for x in hard if is_vendor(x.file))
    print("return_audit: %d finding(s): %d hard (%d first-party, %d third-party), %d new, %d allowlist/baseline problem(s)" % (len(findings), len(hard), len(hard) - nv, nv, len(new), len(problems)))
    if a.gate and (new or problems or nfail):
        print("return_audit: FAILED: fix the source (return the value, type the callee) or, for a function whose retail code itself falls off, list it with its reason in %s" % ALLOWLIST.relative_to(REPO).as_posix())
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())

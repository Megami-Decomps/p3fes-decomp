#!/usr/bin/env python3
"""Truth check for first-party names: flag names that retail evidence contradicts.

`tools/name_audit.py` records where a name came from. This tool asks the opposite question: does anything the
retail binary itself shows say the name is wrong? Every check is mechanical, reads only the retail ELF (and the
Persona 4 checkout when present), and reports; it never renames. Findings are listed per check:

  unit     the name starts with the stem of one retail assert-file literal (`bp_tex.c` -> `bpTex...`) but the
           function sits in the code of another unit (its own `__FILE__` literal, or the unit range between two
           functions of the same literal). `bpTexSortVisibleNodes` inside the `sfl_card.c` code is the model.
  outlier  the name claims the module of another source file (`frFont...` = frFont.c) while it is one of at most
           OUTLIER_MAX names of that module in a file of an unrelated module (`frFontDrawListDefault` and
           `btlCameraResetToDefault` inside mdlEffect.c). Our source files are our own split, so this is a
           pointer to look, not a contradiction by itself.
  role     a `...Create/Update/Destroy...Task` name whose role retail contradicts: registered as the other callback
           of kwlnTaskCreate/WithAutoPriority/Init/InitEx, or a `Create...Task` that creates no task.
  p4-body  a name equal to a Persona 4 map name whose P3 body is materially different from the P4 function
           (instruction-skeleton similarity below SIM_MIN): the name was copied, the function was not the same.
  p4-weak  a `p4-twin` line whose twin evidence is too small to carry a name (<= TINY_BYTES of code).
  reason   an `inferred` line whose reason is not evidence: empty, only `forwards to X` / `calls X`, or the
           explicit "no function-level reason recorded" a demoted file-literal line carries. A `provisional`
           line is read the same way: its `why` part is the reason, and a line that is not
           `provisional: <why>; unsure: ..; missing: ..` is a finding.
  witness  a `debug-string` / `file-literal` function line whose cited text the function does not reference.

A `provisional` name (docs/naming.md) is checked like an `inferred` one by every check: `unit`, `outlier`, `role` and
the P4 comparison look at the name and the code, not at the recorded class, and only the vendor and retail-text
classes (sdk, debug-string, file-literal) are exempt from `outlier` / `p4-*`.

    python tools/name_truth.py                    # counts per check and per recorded class
    python tools/name_truth.py --list unit        # one check's findings
    python tools/name_truth.py --gate             # exit 1 on a finding that config/name_truth_baseline.txt lacks
    python tools/name_truth.py --update           # rewrite the baseline from the current findings

The baseline lists the findings that existed when the check was added (`check name addr`): it is a debt list,
not an approval, and it may only shrink. A line whose finding is gone is reported (`--prune-stale` deletes it).
Needs the retail ELF (P3_RETAIL_ELF); the p4-* checks also need the Persona 4 checkout (P3_P4_ROOT) and are
skipped, with a note, when it is absent.
"""
from __future__ import annotations

import argparse
import difflib
import os
import re
import sys
from collections import Counter, defaultdict
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import name_audit as NA  # noqa: E402
import provisional as PV  # noqa: E402
import retail_evidence as RE  # noqa: E402

REPO = Path(__file__).resolve().parents[1]
BASELINE = REPO / "config" / "name_truth_baseline.txt"
CHECKS = ("unit", "outlier", "role", "p4-body", "p4-weak", "reason", "witness")
SIM_MIN = 0.60            # P3-vs-P4 body similarity below which a copied P4 name is a finding
TINY_BYTES = 24           # a twin of <= 6 instructions says nothing about a name
SIM_MAX_INSNS = 800       # bodies longer than this are compared on the first SIM_MAX_INSNS instructions
MIN_STEM = 4
OUTLIER_MAX = 3           # a module claimed by this many names or fewer in a file of another module is an outlier
OUTLIER_MIN_FILE = 8      # ... in a file with at least this many named functions

#: task creators: address -> (index of the update callback, index of the destroy callback) among the arguments
CREATORS = {0x00194B20: (3, 4),     # kwlnTaskCreate(parent, name, priority, update, destroy, work)
            0x00194B80: (3, 4),     # kwlnTaskCreateWithAutoPriority(parent, priority, name, update, destroy, work)
            0x00194C50: (2, 3),     # kwlnTaskInit(name, priority, update, destroy, work)
            0x00194E10: (4, 5)}     # kwlnTaskInitEx(name, priority, runDelay, destroyDelay, update, destroy, work)

FORWARD_REASON = re.compile(
    r"^(?:inferred:\s*)?(?:(?:just |simply |only )?(?:forwards?|calls|delegates|jumps|tail-calls|wraps)\b(?: to)?\s+"
    r"[\w:+.\-]+|(?:thin |trivial )?wrapper (?:for|of|around)\s+[\w:+.\-]+)\s*\.?\s*$", re.I)
TOKEN = re.compile(r"[A-Z]?[a-z]+|[A-Z]+(?![a-z])|\d+")
#: the text an evidence column cites: `file:x.c ...` or `string:"text" ...` (the rest is the author's commentary)
CITED = re.compile(r'^(?:file:\s*(?P<f>[\w./\\-]+?)(?=[;,\s]|$)|string:\s*"(?P<s>(?:[^"\\]|\\.)*)")')


def stem_of(literal):
    base = literal.replace("\\", "/").split("/")[-1]
    base = re.sub(r"\.(?:c|cpp|h)$", "", base)
    return NA.alnum(base.lstrip("_"))


class Context:
    """Everything the checks read, built once."""

    def __init__(self, with_p4=True):
        self.rt = RE.Retail()
        self.ev = RE.scan_all(self.rt)
        self.found = NA.collect()
        self.existing, _ = NA.read_sources()
        self.funcs = {n: v[0] for n, v in self.found.items()
                      if v[3] == "func" and v[0] in self.rt.windows}
        self.addr_name = {}
        for n, a in self.funcs.items():
            self.addr_name.setdefault(a, n)
        # the retail units: segments of functions carrying one assert file literal
        self.unit_segments = RE.units(self.rt, self.ev)
        self.stems = {}
        for a in self.rt.starts:
            for _v, s in self.ev[a]["strings"]:
                if RE.FILE_RE.match(s) and not s.endswith(".h"):
                    st = stem_of(s)
                    if len(st) >= MIN_STEM:
                        self.stems.setdefault(st, s)
        self._src = None
        self.p4 = None
        if with_p4:
            self.p4 = load_p4()

    def src_body(self, addr):
        """The C text of the definition at addr (cached: scanning src/ is slow)."""
        if self._src is None:
            self._src = NA.src_functions()
        func = self._src.get(addr)
        return func[2] if func else ""

    def own_literals(self, addr):
        return [s for _v, s in self.ev[addr]["strings"] if RE.FILE_RE.match(s) and not s.endswith(".h")]

    def unit_of(self, addr):
        """-> (literal, how) of the unit a function sits in, or (None, '')."""
        own = self.own_literals(addr)
        if own:
            return own, "own"
        for first, last, lit in self.unit_segments:
            if first <= addr <= last:
                return [lit], "range"
        return None, ""


def load_p4():
    root = NA.P4_ROOT
    elf, win = root / "orig" / "SLUS_217.82", root / "tools" / "slus21782_functions.json"
    if not (elf.is_file() and win.is_file()):
        return None
    try:
        rt = RE.Retail(str(elf), str(win))
    except (OSError, FileNotFoundError):
        return None
    names = NA.p4_names()
    by_name = defaultdict(list)
    for a, n in names.items():
        by_name[NA.alnum(n)].append(a)
    return {"rt": rt, "names": names, "by_name": by_name}


# ---------------------------------------------------------------- checks

def claimed_stem(ctx, name):
    """The longest retail unit stem the name starts with (the module the name claims)."""
    key = NA.alnum(name)
    best = None
    for st in ctx.stems:
        if key.startswith(st) and (best is None or len(st) > len(best)):
            best = st
    return best


def check_unit(ctx):
    out = []
    for name, addr in sorted(ctx.funcs.items(), key=lambda kv: kv[1]):
        if NA.is_placeholder(name):
            continue
        claim = claimed_stem(ctx, name)
        if not claim:
            continue
        lits, how = ctx.unit_of(addr)
        if not lits:
            continue
        stems = [stem_of(l) for l in lits]
        if any(s.startswith(claim) or claim.startswith(s) for s in stems):
            continue
        out.append(("unit", name, addr,
                    "name says %s (%s) but the code is in %s (%s literal)" % (
                        claim, ctx.stems[claim], "/".join(lits), how)))
    return out


def check_outlier(ctx):
    src = NA.src_functions()
    stems = {}
    for p in sorted((REPO / "src").rglob("*.c")):
        rel = str(p).replace("\\", "/")
        if re.search(r"/src/(?:rw|sce|cri|lib)/", rel) or p.name.endswith(".match.c") or p.name.startswith(".permute_"):
            continue
        st = stem_of(p.name)
        if len(st) >= MIN_STEM + 1:
            stems.setdefault(st, p.name)
    rows = []
    for addr, (name, path, _body, _line) in src.items():
        if NA.is_placeholder(name):
            continue
        fs = stem_of(Path(path).name)
        key = NA.alnum(name)
        claim = max((st for st in stems if key.startswith(st)), key=len, default=None)
        rows.append((addr, name, fs, claim, Path(path).name))
    per_file = Counter(r[4] for r in rows)
    per_claim = Counter((r[3], r[4]) for r in rows if r[3])
    out = []
    for addr, name, fs, claim, fname in sorted(rows):
        if not claim or per_file[fname] < OUTLIER_MIN_FILE:
            continue
        if fs.startswith(claim) or claim.startswith(fs):
            continue
        if ctx.existing.get(name, ("", "", ""))[1] in ("debug-string", "file-literal", "sdk"):
            continue                      # the retail text (or the vendor) names it: where our file puts it is not the question
        if per_claim[(claim, fname)] <= OUTLIER_MAX and name in ctx.funcs:
            out.append(("outlier", name, addr, "name claims %s (%s) but is one of %d such name(s) in %s" % (
                claim, stems[claim], per_claim[(claim, fname)], fname)))
    return out


def _roles(ctx):
    """({fn addr: {'update','destroy'}} as registered, {fn addr} that call a creator directly)."""
    reg, creates = defaultdict(set), set()
    for caller, e in ctx.ev.items():
        for callee, idx, fn in e["fnargs"]:
            if callee in CREATORS:
                up, de = CREATORS[callee]
                if idx == up:
                    reg[fn].add("update")
                elif idx == de:
                    reg[fn].add("destroy")
        if any(c in CREATORS for c in e["calls"]):
            creates.add(caller)
    return reg, creates


def check_role(ctx):
    reg, creates = _roles(ctx)
    callers = defaultdict(set)
    for caller, e in ctx.ev.items():
        for c in e["calls"]:
            callers[c].add(caller)
    out = []
    for name, addr in sorted(ctx.funcs.items(), key=lambda kv: kv[1]):
        toks = [t.lower() for t in TOKEN.findall(name)]
        if not toks or toks[-1] != "task":
            continue
        verbs = [t for t in toks if t in ("create", "update", "destroy")]
        if len(verbs) != 1:
            continue
        verb = verbs[0]
        roles = reg.get(addr, set())
        if verb in ("update", "destroy"):
            other = "destroy" if verb == "update" else "update"
            if roles and verb not in roles:
                out.append(("role", name, addr, "named %s but retail registers it only as the task's %s callback" % (verb, other)))
        elif verb == "create":
            # creates a task itself, directly or through a helper it calls
            if addr in creates or any(c in creates for c in ctx.ev[addr]["calls"]):
                continue
            if roles:
                out.append(("role", name, addr, "named Create but retail registers it as the task's %s callback" % "/".join(sorted(roles))))
            else:
                out.append(("role", name, addr, "named Create...Task but it (and its callees) creates no task"))
    return out


def _skeleton(words):
    """Instruction skeleton: immediates and jump targets dropped, registers and opcodes kept."""
    out = []
    for w in words[:SIM_MAX_INSNS]:
        op = w >> 26
        if op == 0:
            out.append(w)
        elif op in (2, 3):
            out.append(op)
        else:
            out.append(w & 0xFFFF0000)
    return out


def similarity(rt3, a3, rt4, a4):
    s3 = _skeleton(rt3.words(a3, rt3.windows[a3]))
    s4 = _skeleton(rt4.words(a4, rt4.windows[a4]))
    if not s3 or not s4:
        return 0.0
    sm = difflib.SequenceMatcher(None, s3, s4, autojunk=False)
    if sm.real_quick_ratio() < SIM_MIN or sm.quick_ratio() < SIM_MIN:
        return min(sm.real_quick_ratio(), sm.quick_ratio())     # an upper bound already below the threshold
    return sm.ratio()


def p4_pairs(ctx, name, addr):
    """P4 addresses a name could have been copied from: the P4 map entries of the same (alnum) name."""
    return [a for a in ctx.p4["by_name"].get(NA.alnum(name), ()) if a in ctx.p4["rt"].windows]


def check_p4(ctx):
    if not ctx.p4:
        return [], []
    body, weak = [], []
    for name, addr in sorted(ctx.funcs.items(), key=lambda kv: kv[1]):
        if NA.is_placeholder(name):
            continue
        src = ctx.existing.get(name, ("", "", ""))[1]
        if src in ("sdk", "debug-string", "file-literal"):
            continue
        pairs = p4_pairs(ctx, name, addr)
        if not pairs:
            continue
        best = max(((similarity(ctx.rt, addr, ctx.p4["rt"], p), p) for p in pairs))
        size = ctx.rt.windows[addr]
        if src == "p4-twin" and size <= TINY_BYTES:
            weak.append(("p4-weak", name, addr, "twin evidence is %d bytes of code (P4 0x%08X)" % (size, best[1])))
        if best[0] < SIM_MIN and size > TINY_BYTES:
            body.append(("p4-body", name, addr, "name equals P4 %s (0x%08X) but the bodies are %.0f%% alike (%d vs %d bytes)" % (
                ctx.p4["names"][best[1]], best[1], 100 * best[0], size, ctx.p4["rt"].windows[best[1]])))
    return body, weak


def reason_text(evidence):
    return re.sub(r"^inferred:\s*", "", (evidence or "").strip(), flags=re.I).strip()


def check_reason(ctx):
    out = []
    for name, (addr, src, evidence) in sorted(ctx.existing.items(), key=lambda kv: kv[1][0]):
        if src not in ("inferred", PV.CLASS) or name not in ctx.found:
            continue
        if src == PV.CLASS:
            parts = PV.parse_evidence(evidence)
            if parts is None:
                out.append(("reason", name, int(addr, 16), "provisional line is not `provisional: <why>; unsure: <..>; missing: <..>`"))
            elif PV.weak_text(parts["why"]):
                out.append(("reason", name, int(addr, 16), "provisional reason is not evidence: %r" % parts["why"][:80]))
            continue
        text = reason_text(evidence)
        if not text:
            out.append(("reason", name, int(addr, 16), "no reason"))
        elif len(text) < 8 or FORWARD_REASON.match(evidence.strip()) or "no function-level reason" in text:
            out.append(("reason", name, int(addr, 16), "reason is not evidence: %r" % evidence.strip()[:80]))
    return out


def check_witness(ctx):
    out = []
    for name, (addr, src, evidence) in sorted(ctx.existing.items(), key=lambda kv: kv[1][0]):
        if src not in ("file-literal", "debug-string") or name not in ctx.funcs:
            continue
        a = ctx.funcs[name]
        m = CITED.match(evidence.strip())
        if not m:
            continue
        raw = m.group("f") or m.group("s")
        cited = raw.replace("\\n", "\n").replace("\\t", "\t").replace('\\"', '"')
        texts = [s for _v, s in ctx.ev[a]["strings"]]
        if not any(cited.lower() in t.lower() for t in texts):
            # a literal pooled into another function's data can live in the C text only; read the body too
            if raw not in ctx.src_body(a):
                out.append(("witness", name, a, "cites %s %r, not referenced by the function" % (src, cited[:50])))
    return out


def findings(ctx):
    res = []
    res += check_unit(ctx)
    res += check_outlier(ctx)
    res += check_role(ctx)
    body, weak = check_p4(ctx)
    res += body + weak
    res += check_reason(ctx)
    res += check_witness(ctx)
    return res


# ---------------------------------------------------------------- baseline

def read_baseline():
    out = set()
    if BASELINE.is_file():
        for line in BASELINE.read_text(encoding="utf-8").splitlines():
            line = line.strip()
            if line and not line.startswith("#"):
                p = line.split()
                if len(p) >= 3:
                    out.add((p[0], p[1], p[2]))
    return out


def key(f):
    return (f[0], f[1], "%08x" % f[2])


def write_baseline(res):
    lines = ["# Name truth baseline: findings of tools/name_truth.py that existed when the check was added.",
             "# `check name addr`. A debt list, not an approval: it may only shrink (a finding that is not here fails",
             "# the gate; a line whose finding is gone is reported, `name_truth.py --prune-stale` deletes it).",
             "# The p4-* checks need the Persona 4 checkout; the gate skips them when it is absent."]
    for f in sorted(res, key=lambda f: (f[0], f[2], f[1])):
        lines.append("%s %s %s" % key(f))
    BASELINE.write_text("\n".join(lines) + "\n", encoding="utf-8", newline="")


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0],
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--list", metavar="CHECK", help="print the findings of one check (or `all`)")
    ap.add_argument("--gate", action="store_true", help="exit 1 on a finding the baseline lacks")
    ap.add_argument("--update", action="store_true", help="rewrite the baseline from the current findings")
    ap.add_argument("--prune-stale", action="store_true", help="delete baseline lines whose finding is gone")
    ap.add_argument("--no-p4", action="store_true", help="skip the Persona 4 checks")
    args = ap.parse_args(argv)
    try:
        ctx = Context(with_p4=not args.no_p4)
    except FileNotFoundError as exc:
        print("name truth: skipped (%s)" % exc)
        return 0
    res = findings(ctx)
    return report(ctx, res, args)


def report(ctx, res, args):
    by = Counter(f[0] for f in res)
    if args.list:
        for f in sorted(res, key=lambda f: (f[0], f[2])):
            if args.list in ("all", f[0]):
                print("%s %08x %s  [%s] %s" % (f[0], f[2], f[1], ctx.existing.get(f[1], ("", "?", ""))[1], f[3]))
        return 0
    cls = Counter((f[0], ctx.existing.get(f[1], ("", "?", ""))[1]) for f in res)
    print("name truth: %d finding(s) over %d function names" % (len(res), len(ctx.funcs)))
    nprov = sum(1 for n, v in ctx.existing.items() if v[1] == PV.CLASS and n in ctx.funcs)
    if nprov:
        print("  (%d provisional name(s) are checked like inferred ones)" % nprov)
    for c in CHECKS:
        parts = ", ".join("%s %d" % (k[1], v) for k, v in sorted(cls.items()) if k[0] == c)
        print("  %-8s %4d   %s" % (c, by.get(c, 0), parts))
    if not ctx.p4:
        print("  (Persona 4 checkout not found: p4-body / p4-weak skipped)")
    base = read_baseline()
    cur = {key(f) for f in res}
    # a check that could not run (no P4 checkout) must not be counted stale
    ran = {c for c in CHECKS if c not in ("p4-body", "p4-weak") or ctx.p4}
    stale = sorted(k for k in base if k not in cur and k[0] in ran)
    new = [f for f in res if key(f) not in base]
    if args.update:
        keep = [f for f in res]
        write_baseline(keep)
        print("wrote %s: %d line(s)" % (BASELINE.relative_to(REPO), len(keep)))
        return 0
    if args.prune_stale and stale:
        lines = [l for l in BASELINE.read_text(encoding="utf-8").splitlines()
                 if not (l.split() and tuple(l.split()[:3]) in set(stale))]
        BASELINE.write_text("\n".join(lines) + "\n", encoding="utf-8", newline="")
        print("pruned %d stale line(s)" % len(stale))
        stale = []
    if stale:
        print("name truth: %d baseline line(s) no longer fire (--prune-stale deletes them)" % len(stale))
    if args.gate:
        if new:
            print("\nname truth gate: %d finding(s) not in config/name_truth_baseline.txt" % len(new))
            for f in new[:30]:
                print("  %s %08x %s: %s" % (f[0], f[2], f[1], f[3]))
            return 1
        print("\nname truth gate: no finding beyond the baseline (%d on the debt list)" % len(base))
    return 0


def gate():
    """Entry for name_audit --gate."""
    class A:
        list = None
        gate = True
        update = False
        prune_stale = False
        no_p4 = False
    try:
        ctx = Context()
    except FileNotFoundError as exc:
        print("name truth gate: skipped (%s)" % exc)
        return 0
    return report(ctx, findings(ctx), A)


if __name__ == "__main__":
    sys.exit(main())

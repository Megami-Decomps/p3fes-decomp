#!/usr/bin/env python3
"""Review dossiers for first-party names, and the ledger-row writer for their verdicts.

A name review (docs/naming.md, "Reviewed names") says, per name, `right | partly | wrong | unverifiable` and how
sure the reviewer is. The evidence for it is spread over the C body, the callers and callees, the retail binary's own
strings, the Persona 4 twin, the runtime profiles of the traced routes and the earlier proposals; this tool puts them in
front of the reviewer in one place and writes the verdict rows in the form the gates read.

    python tools/review_dossier.py list    --set upstream-unreviewed            # counts per group / unit
    python tools/review_dossier.py list    --set upstream-unreviewed --group field --template > verdicts.tsv
    python tools/review_dossier.py show    --set known-wrong                     # the 9 prov_known_wrong names
    python tools/review_dossier.py show    --set upstream-unreviewed --group battle --split 2/3 --body 25
    python tools/review_dossier.py show    btlUnitGetBuff 002a1c80 --format json
    python tools/review_dossier.py verdict verdicts.tsv --dry-run                # validate
    python tools/review_dossier.py verdict verdicts.tsv --plan-out plan.json     # append to config/name_reviewed.txt

Sets (`--set`; the numbers tools/readability.py counts as `prov_upstream_unreviewed` / `prov_known_wrong`):

    upstream-unreviewed   class `upstream-map` (somebody else's naming) and no `right` as the last ledger row
    known-wrong           the last ledger row is `wrong` or `partly` and the name is still in the tree
    provisional           class `provisional` (reviewed MEDIUM names: promotion is tools/provisional.py, not a verdict row)
    upstream              every `upstream-map` name;  all  every registry name

Groups (`--group`, the round-4/5 lane groups; the first match of tools/readability.py DOMAINS): battle, field, engine,
uicalpers, and `nounit` (a registry name with no definition in src/: SDK names carried by the map). `--file` takes a path
or a substring of one, `--split K/N` the K-th of N address-ordered slices (the three R5-U reviewers).

What a dossier shows (everything is a lookup, nothing is a verdict; `--no-prior` hides the last block so a reviewer can
form his own reading first):

    identity     name, address, file:line, size, verify status (with --report), group, the set(s) it is in
    registry     class and evidence of config/name_sources.txt, every row of config/name_reviewed.txt
    code         signature, header comment, callees and callers with their class and verdict, the C strings, the
                 retail binary's strings, struct fields and globals the body names, the first `--body` lines
    retail       callers by the retail bytes (they include the ones in NONMATCHING code), callback registrations
                 (`kwlnTaskCreate` argument 3 ...); needs P3_RETAIL_ELF (`--retail no` skips)
    P4 twin      the twin address(es) of build/grandfathered_twins.json, the P4 name there (map and definition), whether
                 the pair is one-to-one and shares a word with ours, the P4 C body; other P4 functions with our name
    trace        the function-run profile of every profile.tsv under <worktree> (`--trace-dir`): routes, flips,
                 calls, class and best context, or "never ran" (a lower bound: an inlined helper has no counter)
    truth        with `--truth`: the findings of tools/name_truth.py for the name (unit / outlier / role / p4-body / reason ...)
    words        each word of the name and where it is witnessed (unit file, callee, caller, string, field, P4 name)
    neighbours   the registry names of the two functions before / after in the same file, with class and verdict
    prior        rows of <worktree>*.tsv (earlier proposals, reviews, apply lists) that cite the address

Paths: the P4 checkout is `--p4-root`, else P3_P4_ROOT; the twin map `--twins`, else P3_TWINS, else build/grandfathered_twins.json;
the retail ELF P3_RETAIL_ELF, else orig/SLUS_216.21; the verify report `--report` (any build/*.json of tools/verify.py). A lane worktree
has none of the untracked inputs: on the owner's PC the main worktree's twin map, the Persona 4 checkout and the main worktree's linked
image (only when its SHA-1 is retail's) are the last fallbacks. A missing input shows as "not available" in the dossier, nothing fails.

`verdict` reads a TSV (`name verdict confidence lane [new] [evidence] [why] [unsure] [missing]`, header optional, `#`
comments) and appends `name addr verdict confidence lane [-> new (evidence)]` rows to the ledger. It refuses: an unknown
or placeholder name, an address that disagrees with the registry, a verdict outside right/partly/wrong/unverifiable, a
confidence outside high/medium/low, `right` with `low` (that is `unverifiable`; `--allow-right-low` overrides), a
verdict on a `provisional` name (its ledger row is provisional.py's), an empty or too short evidence column for
right/partly/wrong, a repeated name. A name whose last row already says the same is skipped. With `--plan-out`, a
`wrong`/`partly` row that carries `new` also writes a tools/rename.py plan entry (HIGH: class inferred with the evidence;
MEDIUM: class provisional with why = evidence and the `unsure` / `missing` columns), validated by rename.load_plan.
Nothing is written when any row is refused, unless `--skip-bad`.
"""
from __future__ import annotations

import argparse
import collections
import json
import os
import re
import sys
from pathlib import Path

TOOLS = Path(__file__).resolve().parent
REPO = TOOLS.parent
sys.path.insert(0, str(TOOLS))
import name_audit as N  # noqa: E402
import provisional as PV  # noqa: E402

LEDGER = REPO / "config" / "name_reviewed.txt"
WINDOWS = TOOLS / "slus21621_functions.json"
DEFAULT_TRACE = Path(os.environ.get("P3_TRACE_DIR") or "<worktree>")
DEFAULT_PRIOR = Path(os.environ.get("P3_PRIOR_NOTES_DIR") or "<worktree>")
#: The owner's PC keeps the untracked inputs in the main worktree and the Persona 4 checkout; a lane worktree has none of them.
#: Each is used only when nothing else is configured (an option, then the environment, then the tree's own default).
MAIN_TREE = Path("<local checkout>")
FALLBACK_TWINS = MAIN_TREE / "build" / "grandfathered_twins.json"
FALLBACK_P4 = Path("<local checkout>")
FALLBACK_ELF = MAIN_TREE / "build" / "SLUS_216.21"        # the linked image: byte-identical to retail when the checksum gate is green
RETAIL_SHA1 = "3929cd7c02be944f25ec6b924e5f1eab9bc5e9cb"

VERDICTS = ("right", "partly", "wrong", "unverifiable")
CONFIDENCES = ("high", "medium", "low")
SETS = ("upstream-unreviewed", "known-wrong", "provisional", "upstream", "all")
GROUPS = ("battle", "field", "engine", "uicalpers", "nounit")
#: tools/readability.py DOMAINS -> the lane groups of round 4 / 5
DOMAIN_GROUP = {"battle": "battle", "field-event-script": "field", "engine": "engine", "ui-menu": "uicalpers",
                "calendar-social": "uicalpers", "persona-skill-item-data": "uicalpers"}
MIN_EVIDENCE = 8
LANE_RE = re.compile(r"^[A-Za-z0-9][A-Za-z0-9_.\-]*$")
MARKER = re.compile(r"^\s*//\s*(?:FUN|func)_([0-9A-Fa-f]{8})\b")
IDENT = re.compile(r"[A-Za-z_]\w*")
STRLIT = re.compile(r'"((?:[^"\\]|\\.)*)"')
FIELD_RE = re.compile(r"(?:->|\.)([A-Za-z_]\w*)")
GLOBAL_RE = re.compile(r"\b(g[A-Z]\w*|s[A-Z]\w*|D_[0-9A-Fa-f]{8}|DAT_[0-9A-Fa-f]{8})\b")
HEX8 = re.compile(r"(?<![0-9A-Fa-f])(?:0x)?([0-9A-Fa-f]{8})(?![0-9A-Fa-f])")
CALLBACK_CREATORS = {0x00194B20: "kwlnTaskCreate", 0x00194B80: "kwlnTaskCreateWithAutoPriority",
                     0x00194C50: "kwlnTaskInit", 0x00194E10: "kwlnTaskInitEx"}


# ---------------------------------------------------------------------------------------------- small readers
def parse_addr(text):
    """`0x00100570`, `100570`, `00100570` -> int, else None."""
    t = text.strip().lower().removeprefix("0x")
    if re.fullmatch(r"[0-9a-f]{1,8}", t):
        return int(t, 16)
    return None


def read_ledger_rows(path=None):
    """config/name_reviewed.txt -> {name: [{addr, verdict, confidence, lane, note}]} in file order (the LAST row is the verdict now)."""
    rows = collections.defaultdict(list)
    path = Path(path) if path else LEDGER
    if not path.is_file():
        return rows
    for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
        s = line.strip()
        if not s or s.startswith("#"):
            continue
        p = s.split(None, 5)
        if len(p) < 3:
            continue
        p += [""] * (6 - len(p))
        rows[p[0]].append({"addr": p[1].lower(), "verdict": p[2].lower(), "confidence": p[3], "lane": p[4], "note": p[5]})
    return rows


def last_verdict(rows):
    return rows[-1]["verdict"] if rows else ""


def read_twins(path):
    """build/grandfathered_twins.json -> {p3 addr: [(p4 addr, matched)]}; {} when the file is missing."""
    out = {}
    path = Path(path) if path else None
    if not path or not path.is_file():
        return out
    for addr, pairs in json.loads(path.read_text()).items():
        out[int(addr, 16)] = [(int(p[0], 16), bool(p[1]) if len(p) > 1 else False) for p in pairs]
    return out


def read_windows(path=WINDOWS):
    if not Path(path).is_file():
        return {}
    return {int(a, 16): n for a, n in json.loads(Path(path).read_text())["windows"].items()}


def read_report(path):
    """A tools/verify.py JSON report -> {addr: status}."""
    if not path or not Path(path).is_file():
        return {}
    data = json.loads(Path(path).read_text())
    return {int(r["addr"], 16): r["status"] for r in data.get("results", [])}


# ---------------------------------------------------------------------------------------------- the runtime profiles
def read_trace(trace_dir):
    """Every `profile.tsv` under TRACE_DIR (two levels) -> ({addr: [row]}, [(label, total flips)]).
    row = {set, routes, flips, calls, first_flip, contexts, klass, best}."""
    out = collections.defaultdict(list)
    sets = []
    root = Path(trace_dir) if trace_dir else None
    if not root or not root.is_dir():
        return out, sets
    files = sorted(root.glob("profile.tsv")) + sorted(root.glob("*/profile.tsv")) + sorted(root.glob("*/*/profile.tsv"))
    for f in files:
        label = f.parent.relative_to(root).as_posix()
        label = "top" if label == "." else label
        total = None
        for line in f.read_text(encoding="utf-8", errors="replace").splitlines():
            if line.startswith("#"):
                m = re.search(r"all flips of the routes:\s*(\d+)", line)
                if m:
                    total = int(m.group(1))
                continue
            t = line.split("\t")
            if len(t) < 9 or not re.fullmatch(r"[0-9a-fA-F]{8}", t[0]):
                continue
            out[int(t[0], 16)].append({"set": label, "routes": t[4], "flips": t[5], "calls": t[6], "first_flip": t[7],
                                       "contexts": t[8], "klass": t[9] if len(t) > 9 else "", "best": t[10] if len(t) > 10 else ""})
        sets.append((label, total))
    return out, sets


def trace_summary(rows, sets):
    """-> one line: how many profile sets the function ran in, calls in total."""
    if not sets:
        return "no trace profiles found"
    if not rows:
        return "never ran in any of the %d profile sets (%s flips traced); a small static helper inlined into its caller has no counter" % (
            len(sets), format(sum(t or 0 for _l, t in sets), ","))
    calls = sum(int(r["calls"]) for r in rows if r["calls"].isdigit())
    return "ran in %d of %d profile sets, %s calls in all" % (len(rows), len(sets), format(calls, ","))


# ---------------------------------------------------------------------------------------------- prior notes
def scan_prior(prior_dir, addrs, per_name=6, width=260):
    """Rows of the names/*.tsv (and .md) files that cite one of ADDRS (ints) -> {addr: [(file, text)]}."""
    out = collections.defaultdict(list)
    counts = collections.Counter()
    root = Path(prior_dir) if prior_dir else None
    if not root or not root.is_dir() or not addrs:
        return out, counts
    wanted = {"%08x" % a for a in addrs}
    for f in sorted(root.glob("*.tsv")):
        try:
            text = f.read_text(encoding="utf-8", errors="replace")
        except OSError:
            continue
        for line in text.splitlines():
            if len(line) < 8:
                continue
            seen = set()
            for m in HEX8.finditer(line):
                h = m.group(1).lower()
                if h in wanted and h not in seen:
                    seen.add(h)
                    a = int(h, 16)
                    counts[a] += 1
                    if len(out[a]) < per_name:
                        out[a].append((f.name, " ".join(line.split())[:width]))
    return out, counts


# ---------------------------------------------------------------------------------------------- the source index
class SourceIndex:
    """The marker-backed definitions of src/: bounded bodies, docs, who references whom."""

    def __init__(self, root=REPO):
        self.root = Path(root)
        self.funcs = {}          # addr -> dict(name, path, rel, line, sig, body(list), doc(list), nonmatching)
        self.by_name = {}
        self._build()

    def _build(self):
        texts = {}
        for addr, (name, path, body, line) in sorted(N.src_functions().items()):
            path = Path(path)
            lines = texts.get(path)
            if lines is None:
                lines = texts[path] = path.read_text(encoding="utf-8", errors="replace").splitlines()
            marker_at = None
            i = line
            while i > 0:
                i -= 1
                if MARKER.match(lines[i]):
                    marker_at = i
                    break
                if i < line - 40:
                    break
            nonmatching = marker_at is not None and "NONMATCHING" in lines[marker_at]
            doc = []
            if marker_at is not None:
                j = marker_at
                while j > 0 and lines[j - 1].strip().startswith(("//", "/*", "*")):
                    j -= 1
                doc = [l.rstrip() for l in lines[j:marker_at]]
            body_lines = []
            for l in body.splitlines():
                if body_lines and MARKER.match(l):
                    break
                body_lines.append(l.rstrip())
            last = max((k for k, l in enumerate(body_lines) if l.strip() == "}"), default=len(body_lines) - 1)
            body_lines = body_lines[:last + 1]
            try:
                rel = path.resolve().relative_to(self.root.resolve()).as_posix()
            except ValueError:
                rel = path.as_posix()
            self.funcs[addr] = {"name": name, "path": path, "rel": rel, "line": (marker_at or line) + 1,
                                "sig": signature(body_lines), "body": body_lines, "doc": doc,
                                "nonmatching": nonmatching}
            self.by_name.setdefault(name, addr)


def signature(body_lines):
    """The definition's head up to its `{`, on one line."""
    head = []
    for l in body_lines[:8]:
        if l.strip() == "{" or l.strip().startswith("{"):
            break
        head.append(l.strip())
        if "{" in l:
            break
    return " ".join(" ".join(head).split()).split("{")[0].strip()


def strip_comments(text):
    text = re.sub(r"/\*.*?\*/", lambda m: "\n" * m.group(0).count("\n"), text, flags=re.S)
    return re.sub(r"//[^\n]*", "", text)


def build_refs(funcs, name_addr, windows):
    """-> ({addr: set of callee addrs}, {addr: set of caller addrs}): every identifier of a body that names a function."""
    refs = collections.defaultdict(set)
    callers = collections.defaultdict(set)
    for addr, f in funcs.items():
        body = strip_comments("\n".join(f["body"][1:]))
        for tok in set(IDENT.findall(body)):
            tgt = name_addr.get(tok)
            if tgt is None:
                m = re.fullmatch(r"(?:FUN|func)_([0-9A-Fa-f]{8})", tok)
                tgt = int(m.group(1), 16) if m else None
            if tgt is not None and tgt != addr and tgt in windows:
                refs[addr].add(tgt)
                callers[tgt].add(addr)
    return refs, callers


# ---------------------------------------------------------------------------------------------- the Persona 4 side
def p4_marker_index(p4_root):
    """{p4 addr: (path, marker line index)} of the P4 checkout's `// FUN_` markers."""
    out = {}
    root = Path(p4_root) if p4_root else None
    if not root or not (root / "src").is_dir():
        return out
    for path in sorted((root / "src").rglob("*.c")):
        try:
            lines = path.read_text(encoding="utf-8", errors="replace").splitlines()
        except OSError:
            continue
        for i, line in enumerate(lines):
            m = MARKER.match(line)
            if m:
                out.setdefault(int(m.group(1), 16), (path, i))
    return out


def p4_body(entry, limit):
    """-> (definition name, relative-ish path, [first LIMIT body lines]) of a P4 marker entry."""
    path, at = entry
    lines = path.read_text(encoding="utf-8", errors="replace").splitlines()
    i = at + 1
    while i < len(lines) and (not lines[i].strip() or lines[i].strip().startswith(("#", "//"))):
        i += 1
    body = []
    while i < len(lines):
        if body and MARKER.match(lines[i]):
            break
        body.append(lines[i].rstrip())
        i += 1
    last = max((k for k, l in enumerate(body) if l.strip() == "}"), default=len(body) - 1)
    body = body[:last + 1]
    m = re.search(r"([A-Za-z_]\w*)\s*\(", body[0]) if body else None
    return (m.group(1) if m else ""), path, body[:limit] if limit else []


def tokens(name):
    """Words of a camelCase / snake name (>= 3 letters, lower-cased), for the witness table."""
    out = []
    name = re.sub(r"(?<=[A-Za-z_])[0-9A-Fa-f]{6,8}(?=_|$)", "", name)      # a module-plus-address name: the address is no word
    for t in re.findall(r"[A-Z]?[a-z]+|[A-Z]+(?![a-z])|\d+", name):
        t = t.lower()
        if len(t) >= 3 and not t.isdigit() and t not in N.COMMON_WORDS:
            out.append(t)
    return out


# ---------------------------------------------------------------------------------------------- context
class Context:
    """Everything a dossier reads, built once. Every part is optional: a missing checkout, ELF or profile directory
    shows as `not available` in the dossier and nothing else changes."""

    def __init__(self, registry, ledger, index, windows, twins=None, p4_names=None, p4_markers=None, trace=None,
                 trace_sets=None, status=None, retail=None, prior=None, prior_counts=None, root=REPO, name_addr=None,
                 notes=None):
        self.registry = registry            # {name: (addr text, source, evidence)}
        self.ledger = ledger                # {name: [rows]}
        self.index = index                  # SourceIndex (or None)
        self.windows = windows
        self.twins = twins or {}
        self.p4_names = p4_names or {}
        self.p4_markers = p4_markers or {}
        self.trace = trace or {}
        self.trace_sets = trace_sets or []
        self.status = status or {}
        self.retail = retail                # {"strings": {addr: [..]}, "callers": {addr: [..]}, "regs": {addr: [..]}} or None
        self.prior = prior or {}
        self.prior_counts = prior_counts or {}
        self.root = Path(root)
        self.notes = notes or []
        self.truth = {}                      # {name: [(check, text)]}: tools/name_truth.py findings (`--truth`)
        self.addr_name = {}
        for name, (addr, _src, _ev) in registry.items():
            a = parse_addr(addr)
            if a is not None:
                self.addr_name.setdefault(a, name)
        self.name_addr = name_addr if name_addr is not None else {n: parse_addr(v[0]) for n, v in registry.items()}
        if index:
            self.refs, self.callers = build_refs(index.funcs, self.name_addr, windows)
        else:
            self.refs, self.callers = {}, {}
        self._group_cache = {}
        self._by_file = None

    # ---- names
    def entry(self, name):
        return self.registry.get(name)

    def label(self, addr):
        """`name [class verdict]` of the registry name at ADDR, or the placeholder spelling."""
        name = self.addr_name.get(addr)
        if not name and self.index and addr in self.index.funcs:
            name = self.index.funcs[addr]["name"]
        if not name:
            return "func_%08x" % addr
        return "%s%s" % (name, self.tag(name))

    def tag(self, name):
        e = self.registry.get(name)
        if not e:
            return ""
        v = last_verdict(self.ledger.get(name, []))
        return " [%s%s]" % (e[1], (" " + v) if v else "")

    def file_of(self, name, addr):
        if self.index and addr in self.index.funcs:
            return self.index.funcs[addr]["rel"]
        return ""

    def group_of(self, rel):
        if not rel:
            return "nounit"
        if rel in self._group_cache:
            return self._group_cache[rel]
        try:
            import readability as R
            g = DOMAIN_GROUP.get(R.domain_of(R.entity_of(rel)), "engine")
        except Exception:                                   # readability needs only srcunits to import; any failure -> by path
            g = "engine"
        self._group_cache[rel] = g
        return g

    # ---- sets
    def set_of(self, which):
        """-> sorted [(addr, name)] of one set."""
        out = []
        for name, (addr_text, source, _ev) in self.registry.items():
            addr = parse_addr(addr_text)
            if addr is None:
                continue
            last = last_verdict(self.ledger.get(name, []))
            if which == "all":
                keep = True
            elif which == "upstream":
                keep = source == "upstream-map"
            elif which == "upstream-unreviewed":
                keep = source == "upstream-map" and last != "right"
            elif which == "known-wrong":
                keep = last in ("wrong", "partly")
            elif which == "provisional":
                keep = source == PV.CLASS
            else:
                raise ValueError("unknown set %r (one of %s)" % (which, ", ".join(SETS)))
            if keep:
                out.append((addr, name))
        return sorted(out)


def select(ctx, names=(), which=None, group=None, file=None, split=None):
    """The (addr, name) pairs a command works on: explicit NAMES / addresses, or a set with filters."""
    picked = []
    if names:
        by_addr = ctx.addr_name
        for tok in names:
            a = parse_addr(tok)
            if tok in ctx.registry:
                picked.append((parse_addr(ctx.registry[tok][0]), tok))
            elif a is not None and a in by_addr:
                picked.append((a, by_addr[a]))
            elif a is not None and ctx.index and a in ctx.index.funcs:
                picked.append((a, ctx.index.funcs[a]["name"]))
            else:
                raise SystemExit("review_dossier: %r is neither a registered name nor a known address" % tok)
    else:
        picked = ctx.set_of(which or "upstream-unreviewed")
    if group or file:
        keep = []
        for addr, name in picked:
            rel = ctx.file_of(name, addr)
            if group and ctx.group_of(rel) != group:
                continue
            if file and file.replace("\\", "/") not in rel:
                continue
            keep.append((addr, name))
        picked = keep
    if split:
        k, n = split
        picked = picked[(k - 1) * len(picked) // n:k * len(picked) // n]
    return picked


def parse_split(text):
    m = re.fullmatch(r"(\d+)/(\d+)", text or "")
    if not m or not 1 <= int(m.group(1)) <= int(m.group(2)):
        raise SystemExit("review_dossier: --split is K/N with 1 <= K <= N, got %r" % text)
    return int(m.group(1)), int(m.group(2))


# ---------------------------------------------------------------------------------------------- the dossier
def short_list(items, n):
    items = list(items)
    return items[:n], max(0, len(items) - n)


def p4_block(ctx, addr, name, body_lines):
    """The Persona 4 part of the dossier: the pair(s) of the twin map and same-named functions."""
    out = {"pairs": [], "same_name": []}
    for p4a, matched in ctx.twins.get(addr, []):
        pname = ctx.p4_names.get(p4a, "")
        placeholder = (not pname) or N.is_placeholder(pname)
        row = {"p4addr": "%08x" % p4a, "matched_c": matched, "p4_map_name": pname, "placeholder": placeholder,
               "shares_word": bool(pname) and not placeholder and N.share_token(name, pname)}
        entry = ctx.p4_markers.get(p4a)
        if entry and body_lines:
            dname, path, body = p4_body(entry, body_lines)
            row.update({"p4_def_name": dname, "p4_file": path.as_posix().split("/src/")[-1], "p4_body": body})
        out["pairs"].append(row)
    out["pair_count"] = len(out["pairs"])
    if ctx.p4_names:
        key = N.alnum(name)
        paired = {p4a for p4a, _m in ctx.twins.get(addr, [])}
        for a, n in ctx.p4_names.items():
            if N.alnum(n) == key and a not in paired:
                out["same_name"].append("%08x %s" % (a, n))
                if len(out["same_name"]) >= 4:
                    break
    return out


def dossier(ctx, addr, name, body=14, p4_lines=12, with_prior=True):
    """-> the dossier of one name as a dict (see render_text for the fields)."""
    reg = ctx.registry.get(name, ("", "", ""))
    f = ctx.index.funcs.get(addr) if ctx.index else None
    rel = f["rel"] if f else ""
    rows = ctx.ledger.get(name, [])
    d = {"name": name, "addr": "%08x" % addr, "file": rel, "line": f["line"] if f else None,
         "group": ctx.group_of(rel), "class": reg[1], "evidence": reg[2], "ledger": rows,
         "size_bytes": ctx.windows.get(addr), "status": ctx.status.get(addr, ""),
         "nonmatching": bool(f and f["nonmatching"]), "sets": []}
    for s in ("upstream-unreviewed", "known-wrong", "provisional"):
        last = last_verdict(rows)
        if (s == "upstream-unreviewed" and reg[1] == "upstream-map" and last != "right") or \
           (s == "known-wrong" and last in ("wrong", "partly")) or (s == "provisional" and reg[1] == PV.CLASS):
            d["sets"].append(s)
    # ---- the code
    d["signature"] = f["sig"] if f else ""
    d["doc"] = f["doc"] if f else []
    d["body_lines"] = len(f["body"]) if f else 0
    code_names = set()
    strings, fields, globals_ = [], [], []
    if f:
        text = strip_comments("\n".join(f["body"][1:]))
        strings = [m.group(1) for m in STRLIT.finditer(text)]
        fields = [k for k, _ in collections.Counter(FIELD_RE.findall(text)).most_common(24)]
        globals_ = sorted(set(GLOBAL_RE.findall(text)))[:24]
        d["body"] = f["body"][:body] if body else []
    else:
        d["body"] = []
    d["strings"] = strings[:12]
    d["fields"] = fields
    d["globals"] = globals_
    callees = sorted(ctx.refs.get(addr, ()))
    callers = sorted(ctx.callers.get(addr, ()))
    d["callees"] = [ctx.label(a) for a in callees]
    d["callers"] = ["%s (%s)" % (ctx.label(a), Path(ctx.index.funcs[a]["rel"]).name) if ctx.index and a in ctx.index.funcs else ctx.label(a)
                    for a in callers]
    # ---- retail bytes
    r = ctx.retail
    d["retail"] = None
    if r is not None:
        d["retail"] = {"strings": [s for _v, s in r["strings"].get(addr, [])][:10],
                       "callers": ["%s" % ctx.label(a) for a in sorted(r["callers"].get(addr, ())) if a not in callers],
                       "registered": ["%s(arg %d) in %s" % (CALLBACK_CREATORS.get(c, "func_%08x" % c), i, ctx.label(src))
                                      for (c, i, src) in sorted(r["regs"].get(addr, ()))]}
    # ---- P4
    d["p4"] = p4_block(ctx, addr, name, p4_lines if body else 0)
    # ---- trace
    d["trace"] = ctx.trace.get(addr, [])
    d["trace_summary"] = trace_summary(d["trace"], ctx.trace_sets)
    # ---- words and neighbours
    d["words"] = witness_table(ctx, name, rel, d)
    d["neighbours"] = neighbours(ctx, addr, rel)
    # ---- evidence kinds a reviewer can cite (availability, not a verdict)
    kinds = []
    if f:
        kinds.append("body")
    if callers or (d["retail"] and d["retail"]["callers"]):
        kinds.append("callers")
    if callees:
        kinds.append("callees")
    if strings or (d["retail"] and d["retail"]["strings"]):
        kinds.append("strings")
    if any(p["shares_word"] for p in d["p4"]["pairs"]):
        kinds.append("p4-twin")
    if d["trace"]:
        kinds.append("trace")
    if "unit witnessed" in reg[2]:
        kinds.append("unit-assert")
    d["kinds"] = kinds
    d["truth"] = ctx.truth.get(name, [])
    d["prior"] = ctx.prior.get(addr, []) if with_prior else []
    d["prior_total"] = ctx.prior_counts.get(addr, 0) if with_prior else 0
    return d


def witness_table(ctx, name, rel, d):
    """word -> the places it appears (unit file name, callee / caller names, strings, fields, globals, P4 names)."""
    pools = {"file": [Path(rel).stem] if rel else [],
             "callee": [re.sub(r" \[.*", "", c) for c in d["callees"]],
             "caller": [re.sub(r" [\[(].*", "", c) for c in d["callers"]],
             "string": d["strings"] + (d["retail"]["strings"] if d["retail"] else []),
             "field": d["fields"] + d["globals"],
             "p4": [p["p4_map_name"] for p in d["p4"]["pairs"] if p["p4_map_name"]] + [p.get("p4_def_name", "") for p in d["p4"]["pairs"]]
                   + [s.split(" ", 1)[1] for s in d["p4"]["same_name"]]}
    out = {}
    for w in dict.fromkeys(tokens(name)):
        hit = []
        for kind, texts in pools.items():
            if any(w in t.lower() or w in " ".join(tokens(t)) for t in texts if t):
                hit.append(kind)
        out[w] = hit
    return out


def neighbours(ctx, addr, rel):
    """The two registry names before / after ADDR among the definitions of the same file."""
    if not ctx.index or not rel:
        return []
    if ctx._by_file is None:
        ctx._by_file = collections.defaultdict(list)
        for a, f in ctx.index.funcs.items():
            ctx._by_file[f["rel"]].append(a)
        for v in ctx._by_file.values():
            v.sort()
    seq = ctx._by_file.get(rel, [])
    if addr not in seq:
        return []
    i = seq.index(addr)
    return ["%08x %s" % (a, ctx.label(a)) for a in seq[max(0, i - 2):i] + seq[i + 1:i + 3]]


# ---------------------------------------------------------------------------------------------- rendering
def render_text(d, md=False):
    h = "#### " if md else "=" * 100 + "\n"
    out = []
    ledger = d["ledger"]
    last = "%s %s (%s)" % (ledger[-1]["verdict"], ledger[-1]["confidence"], ledger[-1]["lane"]) if ledger else "no row"
    out.append("%s%s  0x%s  [%s; ledger: %s]" % (h, d["name"], d["addr"], d["class"] or "not in the registry", last))
    loc = ("%s:%s" % (d["file"], d["line"])) if d["file"] else "no src definition (carried by the map)"
    size = ("%d bytes" % d["size_bytes"]) if d["size_bytes"] else "size unknown"
    out.append("where   : %s; %s; group %s; %s%s" % (loc, size, d["group"], d["status"] or "status n/a",
                                                    " (NONMATCHING marker)" if d["nonmatching"] else ""))
    out.append("in sets : %s" % (", ".join(d["sets"]) or "-"))
    out.append("registry: %s %s" % (d["class"], d["evidence"]))
    if ledger:
        out.append("ledger  : " + " | ".join("%s %s %s%s" % (r["verdict"], r["confidence"], r["lane"], (" " + r["note"]) if r["note"] else "")
                                             for r in ledger))
    if d["sets"] and d["neighbours"]:
        out.append("near    : " + "; ".join(d["neighbours"]))
    elif d["neighbours"]:
        out.append("near    : " + "; ".join(d["neighbours"]))
    out.append("sig     : %s" % (d["signature"][:140] or "-"))
    for line in d["doc"][:6]:
        out.append("doc     : %s" % line.strip()[:140])
    shown, more = short_list(d["callees"], 30)
    out.append("callees (%d): %s%s" % (len(d["callees"]), ", ".join(shown) or "-", " ... +%d" % more if more else ""))
    shown, more = short_list(d["callers"], 25)
    out.append("callers (%d): %s%s" % (len(d["callers"]), ", ".join(shown) or "-", " ... +%d" % more if more else ""))
    if d["strings"]:
        out.append("strings : " + " | ".join('"%s"' % s[:50] for s in d["strings"]))
    if d["fields"]:
        out.append("fields  : " + " ".join(d["fields"]))
    if d["globals"]:
        out.append("globals : " + " ".join(d["globals"]))
    r = d["retail"]
    if r is None:
        out.append("retail  : not available (set P3_RETAIL_ELF)")
    else:
        extra = r["callers"][:12]
        out.append("retail  : strings %s; callers by the bytes not in source: %s; registered as callback: %s" % (
            " | ".join('"%s"' % s[:50] for s in r["strings"]) or "-", ", ".join(extra) or "-", "; ".join(r["registered"][:6]) or "-"))
    p4 = d["p4"]
    if not p4["pairs"]:
        out.append("P4 twin : none in the twin map%s" % ("; same name in P4: " + ", ".join(p4["same_name"]) if p4["same_name"] else ""))
    for p in p4["pairs"]:
        out.append("P4 twin : 0x%s %s%s; %s; %s; pairs of this P3 address: %d%s" % (
            p["p4addr"], p["p4_map_name"] or "(unnamed in the P4 map)", " [def %s]" % p["p4_def_name"] if p.get("p4_def_name") else "",
            "matched C in P4" if p["matched_c"] else "no matched C in P4", "shares a word with our name" if p["shares_word"] else
            "shares NO word with our name (a mapping to check, not evidence)" if p["p4_map_name"] and not p["placeholder"] else "P4 name is a placeholder",
            p4["pair_count"], "" if p4["pair_count"] == 1 else " (not one-to-one: weak)"))
        for line in p.get("p4_body", [])[:12]:
            out.append("    P4| %s" % line[:130])
    if p4["same_name"] and p4["pairs"]:
        out.append("          same name elsewhere in P4: " + ", ".join(p4["same_name"]))
    out.append("trace   : " + d["trace_summary"])
    for t in d["trace"]:
        out.append("    %-8s routes %s; %s flips, %s calls, first flip %s; %s; best %s" % (
            t["set"], (t["routes"][:48] + "...") if len(t["routes"]) > 48 else t["routes"], t["flips"], t["calls"],
            t["first_flip"], t["klass"], " ".join(t["best"].split()[:2])[:96]))
    wt = "  ".join("%s[%s]" % (w, ",".join(k) if k else "NOT WITNESSED") for w, k in d["words"].items())
    out.append("words   : " + (wt or "-"))
    for check, text in d.get("truth", []):
        out.append("truth   : name_truth `%s`: %s" % (check, text[:200]))
    out.append("kinds   : " + ", ".join(d["kinds"]) + "  (what a reviewer can cite; the verdict is yours)")
    if d["body"]:
        out.append("body (first %d of %d lines):" % (len(d["body"]), d["body_lines"]))
        out.extend("  | " + l[:130] for l in d["body"])
    if d["prior"]:
        out.append("prior   : (%d row(s) in <worktree>; read after forming your own reading)" % d["prior_total"])
        for fn, text in d["prior"]:
            out.append("    %s: %s" % (fn, text))
    return "\n".join(out)


# ---------------------------------------------------------------------------------------------- the verdict writer
class VerdictError(ValueError):
    pass


VERDICT_COLUMNS = ("name", "verdict", "confidence", "lane", "new", "evidence", "why", "unsure", "missing", "addr")


def read_verdict_rows(path):
    """TSV -> [dict]; the header is optional (positional: name verdict confidence lane new evidence why unsure missing)."""
    rows = []
    cols = None
    for n, raw in enumerate(Path(path).read_text(encoding="utf-8").splitlines(), 1):
        if not raw.strip() or raw.lstrip().startswith("#"):
            continue
        t = raw.split("\t")
        if cols is None and t[0].strip().lower() == "name":
            cols = [c.strip().lower() for c in t]
            bad = [c for c in cols if c not in VERDICT_COLUMNS]
            if bad:
                raise VerdictError("%s: unknown column(s) %s (known: %s)" % (path, ", ".join(bad), ", ".join(VERDICT_COLUMNS)))
            continue
        use = cols or list(VERDICT_COLUMNS[:9])
        row = {c: (t[i].strip() if i < len(t) else "") for i, c in enumerate(use)}
        row["_line"] = n
        rows.append(row)
    return rows


def check_rows(rows, registry, ledger, allow_right_low=False):
    """-> (good rows with `addr_text`, [(line, name, problem)], [(line, name, note)] skipped as already recorded)."""
    good, bad, skipped = [], [], []
    seen = {}
    for r in rows:
        name, line = r.get("name", ""), r["_line"]
        problems = []
        if name in seen:
            problems.append("repeated (first at line %d)" % seen[name])
        seen.setdefault(name, line)
        e = registry.get(name)
        if not e:
            problems.append("not a name of config/name_sources.txt")
        elif N.is_placeholder(name):
            problems.append("a placeholder is not a name")
        else:
            if r.get("addr") and parse_addr(r["addr"]) != parse_addr(e[0]):
                problems.append("address %s disagrees with the registry's %s" % (r["addr"], e[0]))
            if e[1] == PV.CLASS:
                problems.append("a provisional name: its ledger row is provisional.py's (promote or rename it)")
        v, c, lane = r.get("verdict", "").lower(), r.get("confidence", "").lower(), r.get("lane", "")
        if v not in VERDICTS:
            problems.append("verdict %r is not one of %s" % (v, "/".join(VERDICTS)))
        if c not in CONFIDENCES:
            problems.append("confidence %r is not one of %s" % (c, "/".join(CONFIDENCES)))
        if not LANE_RE.match(lane):
            problems.append("lane %r is not a word (letters, digits, - _ .)" % lane)
        if v == "right" and c == "low" and not allow_right_low:
            problems.append("`right` with low confidence is `unverifiable` (--allow-right-low to keep it)")
        ev = " ".join(r.get("evidence", "").split())
        if v in ("right", "partly", "wrong") and len(ev) < MIN_EVIDENCE:
            problems.append("the evidence column needs a statement of >= %d characters" % MIN_EVIDENCE)
        new = r.get("new", "")
        if new:
            if v not in ("wrong", "partly"):
                problems.append("`new` only goes with wrong/partly")
            elif not re.fullmatch(r"[A-Za-z_]\w*", new) or new == name:
                problems.append("`new` %r is not a different identifier" % new)
        if problems:
            bad.append((line, name, "; ".join(problems)))
            continue
        rows_of = ledger.get(name, [])
        if rows_of and rows_of[-1]["verdict"] == v and rows_of[-1]["confidence"] == c and not new:
            skipped.append((line, name, "the last ledger row already says %s %s (%s)" % (v, c, rows_of[-1]["lane"])))
            continue
        good.append(dict(r, addr_text=e[0].lower(), verdict=v, confidence=c, ev=ev, source=e[1]))
    return good, bad, skipped


def ledger_row(r):
    text = "%s %s %s %s %s" % (r["name"], r["addr_text"], r["verdict"], r["confidence"], r["lane"])
    if r.get("new"):
        text += " -> %s (%s)" % (r["new"], r["ev"][:160])
    return text


def plan_entries(good, index=None):
    """tools/rename.py plan entries for the rows with a replacement name."""
    plan = []
    for r in good:
        if not r.get("new"):
            continue
        f = index.funcs.get(int(r["addr_text"], 16)) if index else None
        entry = {"addr": r["addr_text"], "old": r["name"], "new": r["new"]}
        if f:
            entry["file"] = f["rel"]
        if r["confidence"] == "high":
            entry.update(source="inferred", reason="inferred: " + r["ev"])
        else:
            for k in ("unsure", "missing"):
                if PV.weak_text(r.get(k, "")):
                    raise VerdictError("line %d %s: a MEDIUM replacement is provisional and needs a `%s` statement" % (r["_line"], r["name"], k))
            entry.update(source="provisional", lane=r["lane"], why=r.get("why") or r["ev"], unsure=r["unsure"], missing=r["missing"])
        plan.append(entry)
    return plan


# ---------------------------------------------------------------------------------------------- building the context
def build_context(args, need_index=True):
    registry, _order = N.read_sources()
    ledger = read_ledger_rows(getattr(args, "ledger", None))
    notes = []
    index = SourceIndex(REPO) if need_index else None
    windows = read_windows()
    twins_path = Path(args.twins) if getattr(args, "twins", None) else Path(os.environ.get("P3_TWINS") or N.TWINS)
    if not twins_path.is_file() and not getattr(args, "twins", None) and FALLBACK_TWINS.is_file():
        twins_path = FALLBACK_TWINS
    twins = read_twins(twins_path)
    if not twins:
        notes.append("twin map not found (%s): no P4 twin pairs" % twins_path)
    p4_root = Path(args.p4_root) if getattr(args, "p4_root", None) else N.P4_ROOT
    if not (p4_root / "config" / "symbol_addrs.txt").is_file() and not getattr(args, "p4_root", None) and FALLBACK_P4.is_dir():
        p4_root = FALLBACK_P4
    N.P4_ROOT = p4_root
    p4_names = N.p4_names()
    p4_markers = p4_marker_index(p4_root) if (need_index and p4_names) else {}
    if not p4_names:
        notes.append("P4 checkout not found (%s): no P4 names or bodies" % p4_root)
    trace, trace_sets = read_trace(getattr(args, "trace_dir", None) or DEFAULT_TRACE)
    if not trace_sets:
        notes.append("no trace profiles under %s" % (getattr(args, "trace_dir", None) or DEFAULT_TRACE))
    status = read_report(getattr(args, "report", None))
    name_addr = {n: parse_addr(v[0]) for n, v in registry.items()}
    if index:
        for a, f in index.funcs.items():
            name_addr.setdefault(f["name"], a)
    return Context(registry, ledger, index, windows, twins, p4_names, p4_markers, trace, trace_sets, status,
                   retail=load_retail(getattr(args, "retail", "auto"), notes), root=REPO, name_addr=name_addr, notes=notes)


def retail_elf_path():
    """P3_RETAIL_ELF, else the tree's orig/SLUS_216.21, else the main worktree's linked image when its SHA-1 is retail's."""
    import hashlib
    env = os.environ.get("P3_RETAIL_ELF")
    if env and Path(env).is_file():
        return env
    for cand in (REPO / "orig" / "SLUS_216.21", FALLBACK_ELF):
        if cand.is_file() and hashlib.sha1(cand.read_bytes()).hexdigest() == RETAIL_SHA1:
            return str(cand)
    return None


def load_truth(ctx):
    """tools/name_truth.py findings by name (unit / outlier / role / p4-body / p4-weak / reason / witness). Needs the retail ELF."""
    import name_truth as NT
    elf = retail_elf_path()
    if elf:
        os.environ.setdefault("P3_RETAIL_ELF", elf)
    try:
        tctx = NT.Context(with_p4=bool(ctx.p4_names))
    except FileNotFoundError as exc:
        ctx.notes.append("name_truth skipped: %s" % exc)
        return
    for check, name, _addr, text in NT.findings(tctx):
        ctx.truth.setdefault(name, []).append((check, text))


def load_retail(mode, notes):
    if mode == "no":
        return None
    try:
        import retail_evidence as RE
        rt = RE.Retail(retail_elf_path())
    except (FileNotFoundError, ImportError, OSError) as exc:
        if mode == "yes":
            raise SystemExit("review_dossier: --retail yes but the retail ELF is missing (%s)" % exc)
        notes.append("retail ELF not configured (P3_RETAIL_ELF): no retail strings or callers")
        return None
    ev = RE.scan_all(rt)
    callers, regs = collections.defaultdict(set), collections.defaultdict(set)
    for a, e in ev.items():
        for c in e["calls"]:
            callers[c].add(a)
        for callee, idx, fn in e["fnargs"]:
            regs[fn].add((callee, idx, a))
    return {"strings": {a: e["strings"] for a, e in ev.items()}, "callers": callers, "regs": regs}


# ---------------------------------------------------------------------------------------------- commands
def cmd_list(args):
    ctx = build_context(args)
    picked = select(ctx, args.names, args.set, args.group, args.file, parse_split(args.split) if args.split else None)
    if args.template:
        print("name\tverdict\tconfidence\tlane\tnew\tevidence\twhy\tunsure\tmissing")
        for addr, name in picked:
            print("%s\t\t\t%s\t\t\t\t\t" % (name, args.lane or ""))
        return 0
    print("%d name(s) in set %s%s%s" % (len(picked), args.set if not args.names else "(named)",
                                        " group " + args.group if args.group else "", " file ~" + args.file if args.file else ""))
    by_group = collections.Counter(ctx.group_of(ctx.file_of(n, a)) for a, n in picked)
    by_file = collections.Counter(ctx.file_of(n, a) or "(no src definition)" for a, n in picked)
    print("by group: " + ", ".join("%s %d" % kv for kv in sorted(by_group.items())))
    for f, n in by_file.most_common(args.top):
        print("  %4d  %s" % (n, f))
    if args.names or args.verbose:
        for addr, name in picked:
            print("%08x %s%s" % (addr, name, ctx.tag(name)))
    for note in ctx.notes:
        print("note: " + note, file=sys.stderr)
    return 0


def cmd_show(args):
    ctx = build_context(args)
    split = parse_split(args.split) if args.split else None
    picked = select(ctx, args.names, args.set, args.group, args.file, split)
    if args.skip:
        picked = picked[args.skip:]
    if args.limit:
        picked = picked[:args.limit]
    prior, counts = ({}, {}) if args.no_prior else scan_prior(args.prior_dir or DEFAULT_PRIOR, [a for a, _n in picked])
    ctx.prior, ctx.prior_counts = prior, counts
    if args.truth:
        load_truth(ctx)
    dossiers = [dossier(ctx, a, n, body=args.body, with_prior=not args.no_prior) for a, n in picked]
    if args.format == "json":
        print(json.dumps(dossiers, indent=1, default=str))
    else:
        for d in dossiers:
            print(render_text(d, md=args.format == "md"))
            print()
    for note in ctx.notes:
        print("note: " + note, file=sys.stderr)
    return 0


def cmd_verdict(args):
    registry, _order = N.read_sources()
    ledger_path = Path(args.ledger) if args.ledger else LEDGER
    ledger = read_ledger_rows(ledger_path)
    try:
        rows = read_verdict_rows(args.file)
    except VerdictError as exc:
        print("review_dossier: %s" % exc, file=sys.stderr)
        return 2
    good, bad, skipped = check_rows(rows, registry, ledger, args.allow_right_low)
    for line, name, problem in bad:
        print("REFUSED line %d %s: %s" % (line, name or "?", problem))
    for line, name, note in skipped:
        print("skipped line %d %s: %s" % (line, name, note))
    if bad and not args.skip_bad:
        print("review_dossier: %d row(s) refused, nothing written (--skip-bad writes the others)" % len(bad))
        return 1
    plan = []
    if args.plan_out:
        index = SourceIndex(REPO)
        try:
            plan = plan_entries(good, index)
        except VerdictError as exc:
            print("review_dossier: %s" % exc, file=sys.stderr)
            return 1
    out_rows = [ledger_row(r) for r in good]
    counts = collections.Counter((r["verdict"], r["confidence"]) for r in good)
    print("%d row(s) to write: %s%s" % (len(out_rows), ", ".join("%s %s %d" % (v, c, n) for (v, c), n in sorted(counts.items())) or "-",
                                         "; %d plan entr%s" % (len(plan), "y" if len(plan) == 1 else "ies") if args.plan_out else ""))
    if args.dry_run:
        for r in out_rows:
            print("  " + r)
        return 0
    if out_rows:
        PV.append_ledger(out_rows, ledger_path)
    if args.plan_out and plan:
        Path(args.plan_out).write_text(json.dumps(plan, indent=1) + "\n", encoding="utf-8")
        import rename as RN
        try:
            RN.load_plan(args.plan_out)
        except Exception as exc:                       # the plan is the reviewer's file: say what rename.py dislikes
            print("review_dossier: %s does not pass tools/rename.py: %s" % (args.plan_out, exc), file=sys.stderr)
            return 1
    if args.log:
        with open(args.log, "a", encoding="utf-8", newline="") as fh:
            for r in good:
                fh.write("\t".join([r["name"], r["addr_text"], r["verdict"], r["confidence"], r["lane"], r.get("new", ""), r["ev"]]) + "\n")
    print("appended %d row(s) to %s" % (len(out_rows), ledger_path))
    return 0


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0], formatter_class=argparse.RawDescriptionHelpFormatter,
                                 epilog="see the module docstring (python tools/review_dossier.py --help-long) for the sets and what a dossier shows")
    ap.add_argument("--help-long", action="store_true", help="print the full documentation")
    sub = ap.add_subparsers(dest="cmd")

    def common(p):
        p.add_argument("names", nargs="*", help="registered names or addresses (default: the --set)")
        p.add_argument("--set", choices=SETS, default="upstream-unreviewed")
        p.add_argument("--group", choices=GROUPS)
        p.add_argument("--file", help="path (or a part of it) of the definition")
        p.add_argument("--split", metavar="K/N", help="the K-th of N address-ordered slices")
        p.add_argument("--ledger", help="a ledger file (default config/name_reviewed.txt)")
        p.add_argument("--twins", help="build/grandfathered_twins.json")
        p.add_argument("--p4-root", help="the Persona 4 checkout (default P3_P4_ROOT)")
        p.add_argument("--trace-dir", help="the profile.tsv directory (default %s)" % DEFAULT_TRACE)
        p.add_argument("--report", help="a tools/verify.py JSON report (status per function)")
        p.add_argument("--retail", choices=("auto", "yes", "no"), default="auto")

    p = sub.add_parser("list", help="count a set per group / file, or write a verdict template")
    common(p)
    p.add_argument("--template", action="store_true", help="print an empty verdict TSV of the selection")
    p.add_argument("--lane", help="the lane word the template rows carry")
    p.add_argument("--top", type=int, default=25)
    p.add_argument("-v", "--verbose", action="store_true")
    p.set_defaults(func=cmd_list)
    p = sub.add_parser("show", help="print the dossiers")
    common(p)
    p.add_argument("--body", type=int, default=14, help="body lines to show (0: none)")
    p.add_argument("--limit", type=int, default=0)
    p.add_argument("--skip", type=int, default=0)
    p.add_argument("--format", choices=("text", "md", "json"), default="text")
    p.add_argument("--no-prior", action="store_true", help="do not look up the earlier proposals / reviews")
    p.add_argument("--truth", action="store_true", help="add the tools/name_truth.py findings of each name (needs the retail ELF; ~1 min)")
    p.add_argument("--prior-dir", help="the directory of the earlier TSVs (default %s)" % DEFAULT_PRIOR)
    p.set_defaults(func=cmd_show)
    p = sub.add_parser("verdict", help="validate verdict rows and append them to the ledger")
    p.add_argument("file", help="the verdict TSV")
    p.add_argument("--ledger", help="a ledger file (default config/name_reviewed.txt)")
    p.add_argument("--dry-run", action="store_true")
    p.add_argument("--skip-bad", action="store_true")
    p.add_argument("--allow-right-low", action="store_true")
    p.add_argument("--plan-out", help="write tools/rename.py plan entries for the rows with a replacement name")
    p.add_argument("--log", help="append the full rows (with the evidence) to this TSV")
    p.set_defaults(func=cmd_verdict)
    args = ap.parse_args(argv)
    for stream in (sys.stdout, sys.stderr):                  # retail strings are Shift-JIS text: never die on a console code page
        try:
            stream.reconfigure(encoding="utf-8", errors="replace")
        except (AttributeError, ValueError):
            pass
    if args.help_long:
        print(__doc__)
        return 0
    if not getattr(args, "func", None):
        ap.print_help()
        return 2
    return args.func(args)


if __name__ == "__main__":
    sys.exit(main())

#!/usr/bin/env python3
"""The readability MANIFEST: one versioned, executable row format for everything a reviewed readability change needs (speedrev 3A.2 / 3A.3).

Until now every lane wrote its own TSV dialect (`R5-APPLY-e1.tsv`, `R4-APPLY-field.tsv`, `r5erev-e3.tsv`, `runev-1.tsv` ...), header prose and
rule patches, and every apply lane re-typed them into plan JSONs, registry lines, ledger rows, header edits and rule records, then merged
forward over every snapshot. The manifest is the reviewed artifact itself: a reviewer approves ROWS, the renderer (`tools/manifest_render.py`)
turns the FINAL rows of one status into every output in memory (registries, ledger, header blocks, rule blocks, per-file rename groups), runs the
preflight, proves `input rows = applied + individually explained non-applied`, and an apply lane writes the outputs in one transaction
(`tools/txn.py`). Converters of the existing sheets are in `tools/manifest_convert.py`.

File format (`*.manifest.jsonl`, UTF-8, LF, one JSON object per line, rows sorted by id, keys sorted: a diff is a line diff):

    {"manifest": 1, "base": "a2f805bf98", "sheets": ["R5-APPLY-e1.tsv", ...], "note": "..."}      <- line 1: the header
    {"id": "...", "kind": "...", "status": "...", ...}                                           <- one row per line

Row fields (every row): `id` (the stable identity, below), `kind`, `status`, `action`, `confidence` (high | medium | low), `base` (the tree the
row was reviewed against), `token` (what the tree spells NOW: the old name, the literal), `final` (the spelling to write), `where` (the file the edit
is made in), `evidence` (a list of `{"kind": code|callers|strings|twin|trace|retail|unit|run|..., "loc": "file:line", "text": ".."}`), `prov` (who
proposed and reviewed it, which sheet and line), `why` / `unsure` / `missing` (the three parts of a provisional name's doubt, each a statement of
>= 8 characters), `deps` (ids that must be applied first), `owner` (the lane / file that owns the row), `sites` (`{"n": 38, "hash": ".."}`: the
expected site set, below), `hold` (REQUIRED for every status but `approved`: the individual reason the row is not applied now).

Identity (`id`, recomputed from the row by `identity()`; a row whose id differs is refused, so an id never drifts):

    func     fn:<addr8>                                        the function's guest address (its `// FUN_` marker)
    data     data:<addr8>                                      the object's start address
    field    field:<Struct>+0x<offset>.<member>[@<view>]       struct + byte offset + CURRENT member + view (a second struct name for one record)
    enum     enum:<family>|<key>|<value>|w<width>|<scope>      a constant for one census key's value: family, typed key (F:/A:/L:/G:/C:), value,
                                                               integer width in bits (0 = not recorded), scope (`*` or files regex, plus a digest of `scope_rules` if present)
    const    const:<header>#<NAME>                             a constant of a header (an enumerator or a `#define`)
    family   family:<name>      rule   rule:<name>             records of config/enum_rules.txt
    accept   accept:<key>                                      a line of config/magic_accepted.txt (the owner's "numeric on purpose")
    verdict  verdict:<addr8>                                   a ledger verdict (right / wrong / partly / unverifiable) or a promotion
    manual   manual:<n>                                        a row nothing renders: an instruction or a case for a person

Status (the renderer writes approvals, including MEDIUM policy holds with `--provisional-held`):

    approved           reviewed, the bar met (HIGH: two independent kinds of evidence; MEDIUM only where the owner allowed provisional names)
    held               reviewed but waits for something outside the row (an owner decision, another lane's header, a missing observation)
    numeric-candidate  the reviewers agree the number should stay a number (the owner may accept the key: `accept` row)
    blocked-MATCH      the edit changes a MATCH function (status / normalized diff / link): it stays out until a byte-identical spelling is found
    manual             needs hands: not renderable by a tool (a struct split, a retype, a comment, a unit move)
    superseded         replaced by another row (`hold` names it) or by a later gate; kept for the history

Expected site sets: `expect` hashes the sorted lines rel|key|context|line:byte-column|value (`sites.format`: `coordinates`); old hashes without
`format` use the ordinal ONLY on the before tree. `scope_rules` is a list of verbatim rule records: union their guarded positions, intersect with
scope, typed key, value and optional `site_refs` (list of `rel:line:byte-column`). `manual` conversions require explicit coordinates. `resolved_split`
maps each ref to {"final": spelling or null to keep numeric}. `expression` overrides `final` for check-only composite spellings. `verify-sites`
projects exact source positions and checks the reviewed spellings and both raw censuses (tools/manifest_sites.py).
"""
from __future__ import annotations

import argparse
import collections
import hashlib
import json
import re
import sys
from pathlib import Path

VERSION = 1
KINDS = ("func", "data", "field", "enum", "const", "family", "rule", "accept", "verdict", "manual")
STATUSES = ("approved", "held", "numeric-candidate", "blocked-MATCH", "manual", "superseded")
ACTIONS = {
    "func": ("rename", "provisional"),
    "data": ("rename", "provisional"),
    "field": ("rename", "provisional"),
    "enum": ("convert",),
    "const": ("define",),
    "family": ("define",),
    "rule": ("define",),
    "accept": ("accept",),
    "verdict": ("verdict", "promote"),
    "manual": ("note", "comment", "retype", "split", "move"),
}
CONFIDENCE = ("high", "medium", "low", "")
IDENT = re.compile(r"^[A-Za-z_]\w*$")
ADDR8 = re.compile(r"^[0-9a-f]{8}$")
CENSUS_KEY = re.compile(r"^(?:F:\w+(?:::\((?:(?:anonymous|unnamed) at (?:include|src)/[^()\n]+:\d+:\d+|anonymous:(?:\w+/)*\w+)\))?\.\w+|"
                        r"G:\w+|L:\w+:\w+|C:\w+|A:\w+:\d+)(?:\[\])?$")
#: the resolved field spellings (docs/naming.md, "Fields nothing reads"): a layout gap / unread member is not a name, so it carries no doubt
RESOLVED_SPELLING = re.compile(r"^(?:pad_[0-9a-fA-F]{2,}|unused[0-9a-fA-F]{2,}|raw_[0-9a-fA-F]{2,})$")
EVIDENCE_KINDS = ("code", "callers", "callees", "strings", "twin", "trace", "retail", "unit", "run", "header", "census", "sheet", "none")


class ManifestError(ValueError):
    """The manifest file or a row is malformed."""


def addr8(value) -> str:
    s = str(value).strip().lower().removeprefix("0x")
    if not re.fullmatch(r"[0-9a-f]{1,8}", s):
        raise ManifestError("not an address: %r" % (value,))
    return s.zfill(8)


def parse_int(value, what="number") -> int:
    if isinstance(value, int):
        return value
    try:
        return int(str(value).strip().rstrip("uUlL"), 0)
    except ValueError:
        raise ManifestError("%s: %r is not an integer" % (what, value)) from None


# ------------------------------------------------------------------------------------------------------------- identity
def scope_key(row):
    """The file regex plus the exact reviewed selectors (same file, different banks/receivers)."""
    scope = row.get("scope") or "*"
    if row.get("scope_rules"):
        scope += "@" + site_hash(row["scope_rules"])[:16]
    return scope


def identity(row: dict) -> str:
    """The stable id of a row, from its identity fields (raises ManifestError when one is missing)."""
    k = row.get("kind")

    def need(*names):
        miss = [n for n in names if row.get(n) in (None, "")]
        if miss:
            raise ManifestError("%s row needs %s" % (k, ", ".join(miss)))

    if k == "func":
        need("addr")
        return "fn:" + addr8(row["addr"])
    if k == "data":
        need("addr")
        return "data:" + addr8(row["addr"])
    if k == "field":
        need("struct", "offset", "token")
        off = parse_int(row["offset"], "offset")
        view = row.get("view") or ""
        return "field:%s+0x%x.%s%s" % (row["struct"], off, row["token"], "@" + view if view else "")
    if k == "enum":
        need("family", "key", "value")
        scope = scope_key(row)
        return "enum:%s|%s|%s|w%d|%s" % (row["family"], row["key"], hex(parse_int(row["value"], "value")), int(row.get("width") or 0), scope)
    if k == "const":
        need("header", "name")
        return "const:%s#%s" % (row["header"], row["name"])
    if k in ("family", "rule"):
        need("name")
        return "%s:%s" % (k, row["name"])
    if k == "accept":
        need("key")
        return "accept:" + row["key"]
    if k == "verdict":
        need("addr")
        return "verdict:" + addr8(row["addr"])
    if k == "manual":
        need("n")
        return "manual:%s" % row["n"]
    raise ManifestError("unknown kind %r" % (k,))


def site_hash(lines) -> str:
    """SHA-256 of sorted `rel|key|ctx|line:column|value` lines (v1 also reads pre-coordinate hashes)."""
    h = hashlib.sha256()
    for ln in sorted(lines):
        h.update(ln.encode("utf-8") + b"\n")
    return h.hexdigest()


# ------------------------------------------------------------------------------------------------------------- validation
def reason(row):
    """MEDIUM constants in v1 review sheets store their why as evidence text."""
    return row.get("why") or " | ".join(e["text"] for e in row.get("evidence", []) if e.get("kind") != "none")


def _statement(row, key, problems, required=False):
    text = (row.get(key) or "").strip()
    if required and len(text) < 8:
        problems.append("`%s` must be a statement of >= 8 characters (got %r)" % (key, text[:30]))
    return text


def validate_row(row: dict) -> list[str]:
    """Every problem of one row (empty list: well formed). Checks the schema and the identity, not the tree."""
    p: list[str] = []
    k = row.get("kind")
    if k not in KINDS:
        return ["kind %r is not one of %s" % (k, ", ".join(KINDS))]
    if row.get("status") not in STATUSES:
        p.append("status %r is not one of %s" % (row.get("status"), ", ".join(STATUSES)))
    if row.get("action") not in ACTIONS[k]:
        p.append("action %r is not one of %s for a %s row" % (row.get("action"), ", ".join(ACTIONS[k]), k))
    if row.get("confidence", "") not in CONFIDENCE:
        p.append("confidence %r is not high / medium / low" % row.get("confidence"))
    try:
        want = identity(row)
        if row.get("id") != want:
            p.append("id %r differs from the identity of its fields %r" % (row.get("id"), want))
    except ManifestError as exc:
        p.append(str(exc))
    if row.get("status") != "approved" and len((row.get("hold") or "").strip()) < 8:
        p.append("a %s row needs a `hold` reason of >= 8 characters (no silent skips)" % row.get("status"))
    for ev in row.get("evidence") or []:
        if not isinstance(ev, dict) or ev.get("kind") not in EVIDENCE_KINDS or not str(ev.get("text", "")).strip():
            p.append("evidence entry %r needs a kind of %s and a text" % (ev, ", ".join(EVIDENCE_KINDS)))
            break
    sites = row.get("sites")
    if sites is not None and not (isinstance(sites, dict) and isinstance(sites.get("n"), int) and re.fullmatch(r"[0-9a-f]{64}", str(sites.get("hash", "")))):
        p.append("sites must be {\"n\": int, \"hash\": sha256}")
    elif sites and sites.get("format") not in (None, "coordinates"):
        p.append("unknown site hash format")
    if row.get("status") == "approved":
        if k in ("func", "data", "field"):
            final = row.get("final", "")
            if not IDENT.match(final):
                p.append("final %r is not an identifier" % final)
            if row.get("action") == "provisional":
                for part in ("why", "unsure", "missing"):
                    _statement(row, part, p, required=True)
                if not str(row.get("lane", "")).strip() or len(str(row.get("lane")).split()) != 1:
                    p.append("a provisional row needs a one-word `lane`")
            elif row.get("confidence") == "medium" and row.get("action") == "rename" and not RESOLVED_SPELLING.match(final):
                p.append("a MEDIUM name is applied as `provisional` (action), not as a plain rename")
            if row.get("confidence") == "low":
                p.append("a LOW row is never approved")
            if k in ("func", "data") and not row.get("where") and row.get("status") == "approved" and k == "func":
                p.append("a function row needs `where` (the defining file: one rename run per file)")
        if k == "enum":
            if not CENSUS_KEY.match(row.get("key", "")):
                p.append("key %r is not a census key (F:Struct.field, A:callee:N, L:fn:local, G:name, C:callee)" % row.get("key"))
            if not row.get("final") or (not IDENT.match(row["final"]) and not row.get("expression")):
                p.append("final %r is not an identifier (the constant)" % row.get("final"))
            if row.get("confidence") == "low":
                p.append("a LOW row is never approved")
            if row.get("confidence") == "medium":
                for part in ("unsure", "missing"):
                    _statement(row, part, p, required=True)
        if k == "const":
            if not IDENT.match(row.get("name", "")):
                p.append("name %r is not an identifier" % row.get("name"))
            try:
                parse_int(row.get("value"), "value")
            except ManifestError as exc:
                p.append(str(exc))
            if row.get("confidence") == "medium":
                _statement(row, "unsure", p, required=True)
                _statement(row, "missing", p, required=True)
            if row.get("confidence") == "low":
                p.append("a LOW row is never approved")
        if k in ("family", "rule") and not str(row.get("text", "")).strip():
            p.append("a %s row carries the record text" % k)
        if k == "accept":
            if len((row.get("reason") or "").strip()) < 8 or len((row.get("reviewer") or "").strip()) < 2:
                p.append("an accept row needs a reason (>= 8 characters) and a reviewer")
            if row.get("key", "").count("*") and "*" in row.get("key", "") and not re.match(r"^[FGLCA]:", row.get("key", "")):
                p.append("accept key %r is not a census key pattern" % row.get("key"))
        if k == "verdict":
            if row.get("verdict") not in ("right", "wrong", "partly", "unverifiable", "promote"):
                p.append("verdict %r is not right / wrong / partly / unverifiable / promote" % row.get("verdict"))
    return p


class Manifest:
    """A manifest in memory: header + rows by id."""

    def __init__(self, header=None, rows=None):
        self.header = header or {"manifest": VERSION}
        self.rows: dict[str, dict] = {}
        for r in rows or ():
            self.add(r)

    def add(self, row: dict, replace=False):
        rid = row.get("id")
        if rid in self.rows and not replace:
            raise ManifestError("duplicate id %s" % rid)
        self.rows[rid] = row

    def sorted_rows(self):
        return [self.rows[i] for i in sorted(self.rows)]

    def by_status(self, status):
        return [r for r in self.sorted_rows() if r["status"] == status]

    def counts(self):
        return collections.Counter((r["kind"], r["status"]) for r in self.rows.values())

    def problems(self):
        """-> [(id, problem)] over every row (schema, identity) and the cross-row identity checks."""
        out = []
        for r in self.sorted_rows():
            out += [(r.get("id"), m) for m in validate_row(r)]
        return out

    def dumps(self) -> str:
        head = dict(self.header)
        head["manifest"] = VERSION
        lines = [json.dumps(head, sort_keys=True, ensure_ascii=False, separators=(",", ":"))]
        for r in self.sorted_rows():
            lines.append(json.dumps(r, sort_keys=True, ensure_ascii=False, separators=(",", ":")))
        return "\n".join(lines) + "\n"

    @classmethod
    def loads(cls, text: str, source="manifest"):
        lines = [ln for ln in text.splitlines() if ln.strip()]
        if not lines:
            raise ManifestError("%s: empty" % source)
        try:
            head = json.loads(lines[0])
        except json.JSONDecodeError as exc:
            raise ManifestError("%s:1: %s" % (source, exc)) from None
        if head.get("manifest") != VERSION:
            raise ManifestError("%s: manifest version %r, this tool reads %d" % (source, head.get("manifest"), VERSION))
        m = cls(head)
        for n, ln in enumerate(lines[1:], 2):
            try:
                row = json.loads(ln)
            except json.JSONDecodeError as exc:
                raise ManifestError("%s:%d: %s" % (source, n, exc)) from None
            if not isinstance(row, dict) or "id" not in row:
                raise ManifestError("%s:%d: a row is an object with an id" % (source, n))
            m.add(row)
        return m

    @classmethod
    def load(cls, path):
        return cls.loads(Path(path).read_text(encoding="utf-8"), str(path))

    def save(self, path):
        data = self.dumps().encode("utf-8")
        Path(path).parent.mkdir(parents=True, exist_ok=True)
        Path(path).write_bytes(data)


def new_row(kind, status, action, **fields) -> dict:
    """A row with its id computed; unset optional fields are not stored."""
    row = {"kind": kind, "status": status, "action": action}
    row.update({k: v for k, v in fields.items() if v not in (None, "", [], {})})
    if kind == "enum":
        row.setdefault("width", 0)
        row.setdefault("scope", "*")
    row["id"] = identity(row)
    return row


def merge(base: Manifest, other: Manifest, prefer="other") -> list[str]:
    """Add the rows of `other` to `base`. A row with an id both have: the one of `prefer` stays, unless the statuses differ in a way that loses an
    approval (an `approved` row is never replaced by a held one silently: reported). -> notes."""
    notes = []
    for rid, row in other.rows.items():
        have = base.rows.get(rid)
        if have is None:
            base.add(row)
        elif have != row:
            if have["status"] == "approved" and row["status"] != "approved":
                notes.append("%s: kept the approved row, ignored the %s one" % (rid, row["status"]))
            else:
                base.rows[rid] = row if prefer == "other" else have
                notes.append("%s: replaced (%s -> %s)" % (rid, have["status"], row["status"]))
    return notes


# ------------------------------------------------------------------------------------------------------------- reconciliation
class Reconciliation:
    """input rows = applied + individually explained non-applied. `applied` {id: [artifacts]}, `explained` {id: reason}."""

    def __init__(self, rows):
        self.rows = {r["id"]: r for r in rows}
        self.applied: dict[str, list[str]] = {}
        self.explained: dict[str, str] = {}

    def apply(self, rid, artifact):
        self.applied.setdefault(rid, []).append(artifact)

    def skip(self, rid, reason):
        if len(reason.strip()) < 8:
            raise ManifestError("%s: the reason a row is not applied must be a statement" % rid)
        self.explained[rid] = reason

    def unaccounted(self):
        return sorted(set(self.rows) - set(self.applied) - set(self.explained))

    def both(self):
        return sorted(set(self.applied) & set(self.explained))

    def check(self):
        """-> problems ([] when every input row is applied XOR explained)."""
        out = ["%s: neither applied nor explained" % r for r in self.unaccounted()]
        out += ["%s: counted as applied AND as not applied" % r for r in self.both()]
        return out

    def report(self) -> str:
        n, a, e = len(self.rows), len(self.applied), len(self.explained)
        lines = ["reconciliation: %d input row(s) = %d applied + %d not applied%s" % (
            n, a, e, "" if n == a + e and not self.both() else "  (MISMATCH: %d unaccounted, %d double)" % (len(self.unaccounted()), len(self.both())))]
        by_reason = collections.Counter()
        for rid, why in self.explained.items():
            by_reason[(self.rows[rid]["status"], why[:90])] += 1
        for (status, why), c in sorted(by_reason.items(), key=lambda kv: (-kv[1], kv[0])):
            lines.append("  %5d  %-17s %s" % (c, status, why))
        return "\n".join(lines)


# ------------------------------------------------------------------------------------------------------------- cli
def cmd_validate(args):
    m = Manifest.load(args.manifest)
    probs = m.problems()
    for rid, msg in probs[:args.limit]:
        print("  %s: %s" % (rid, msg))
    if len(probs) > args.limit:
        print("  ... %d more" % (len(probs) - args.limit))
    c = m.counts()
    print("manifest %s: %d row(s): %s; %d problem(s)" % (args.manifest, len(m.rows), ", ".join("%s/%s %d" % (k, s, n) for (k, s), n in sorted(c.items())), len(probs)))
    return 1 if probs else 0


def cmd_show(args):
    m = Manifest.load(args.manifest)
    for r in m.sorted_rows():
        if args.status and r["status"] != args.status:
            continue
        if args.kind and r["kind"] != args.kind:
            continue
        print("%-18s %-9s %-10s %-6s %-28s -> %-34s %s" % (r["status"], r["kind"], r["action"], r.get("confidence", ""), (r.get("token") or "")[:28],
                                                           (r.get("final") or r.get("name") or "")[:34], r["id"][:90]))
    return 0


def cmd_merge(args):
    m = Manifest.load(args.manifests[0])
    m.header["sheets"] = sorted(set(m.header.get("sheets", [])))
    for path in args.manifests[1:]:
        other = Manifest.load(path)
        m.header["sheets"] = sorted(set(m.header.get("sheets", [])) | set(other.header.get("sheets", [])))
        for note in merge(m, other, prefer="base"):
            print("  " + note)
    m.save(args.out)
    print("merged %d manifest(s) into %s: %d row(s)" % (len(args.manifests), args.out, len(m.rows)))
    return 1 if m.problems() else 0


def cmd_stats(args):
    m = Manifest.load(args.manifest)
    c = m.counts()
    kinds = sorted({k for k, _s in c})
    print("%-8s %s" % ("kind", "  ".join("%-17s" % s for s in STATUSES)))
    for k in kinds:
        print("%-8s %s" % (k, "  ".join("%-17d" % c.get((k, s), 0) for s in STATUSES)))
    print("%-8s %s" % ("total", "  ".join("%-17d" % sum(n for (_k, st), n in c.items() if st == s) for s in STATUSES)))
    return 0


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    sub = ap.add_subparsers(dest="cmd", required=True)
    g = sub.add_parser("merge", help="union of manifests (an id in several keeps the first; an approval is never replaced by a held row silently)")
    g.add_argument("manifests", nargs="+")
    g.add_argument("-o", "--out", required=True)
    g.set_defaults(fn=cmd_merge)
    t = sub.add_parser("stats", help="rows per kind and status")
    t.add_argument("manifest")
    t.set_defaults(fn=cmd_stats)
    v = sub.add_parser("validate", help="schema and identity of every row")
    v.add_argument("manifest")
    v.add_argument("--limit", type=int, default=40)
    v.set_defaults(fn=cmd_validate)
    s = sub.add_parser("show", help="one line per row")
    s.add_argument("manifest")
    s.add_argument("--status")
    s.add_argument("--kind")
    s.set_defaults(fn=cmd_show)
    args = ap.parse_args(argv)
    try:
        return args.fn(args)
    except ManifestError as exc:
        print("manifest: %s" % exc, file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())

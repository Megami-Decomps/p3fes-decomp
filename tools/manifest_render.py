#!/usr/bin/env python3
"""Render a manifest (tools/manifest.py) into every output of an apply lane, IN MEMORY, with a preflight and a reconciliation.

    python tools/manifest_render.py render M.manifest.jsonl [--root TREE] [--census raw.json] [--dry-run | --write --allow PATH ...] [--provisional-held | --what-if-held]
    python tools/manifest_render.py expect M.manifest.jsonl --census before.json [--write]     # the expected site set of every enum row
    python tools/manifest_render.py verify-sites M.manifest.jsonl --before before.json --after after.json [--before-ref BASE] [--after-ref TIP] [--status approved manual]
    python tools/manifest_render.py check-rows M.manifest.jsonl -o rows.tsv                    # the normalized `enum_sites.py --check --rows` input

`--provisional-held` includes reviewed MEDIUM constants, their typed enum rows and associated selectors on render, expect, check-rows and verify-sites.
The writable path needs frozen coordinates and a fresh before census. `--what-if-held` is still a non-writable preview.

`render` reads the FINAL rows of status `approved` and produces, without touching the tree (`tools/txn.Tree` overlay):

  * header blocks: the new enumerators of `const` rows, inserted into the enum named by the row (before a `_COUNT` terminator; a provisional
    constant carries `// Provisional name: <unsure>`), proved not to change any existing enumerator value;
  * rule blocks: the `family` / `rule` records of the rows appended to config/enum_rules.txt (sorted, with the row id as a comment), parsed by
    tools/enum_sites.py's own reader;
  * `config/magic_accepted.txt` lines of `accept` rows, ledger rows of `verdict` rows (config/name_reviewed.txt), and
  * per-file rename groups: the plan entries of `func` / `data` rows grouped by defining file (the unit of one tools/rename.py run), of `field` rows
    grouped by struct (tools/rename_fields.py), each group also RENDERED in memory by the renamers' own builders (registries, tags, ledger, config
    re-keys) when `--root` is a checkout and nothing blocks it.

Preflight (every finding names its row; an `error` row is NOT applied and is explained in the reconciliation; the render exits 1 on any error):
identifier / macro collisions of the new names with the whole tree, `_COUNT` terminators and auto-numbered followers that an insertion would move,
duplicate owners (one constant for two rows, one name in two headers, one key / value claimed by two families, one rule name twice), constants whose
value does not fit the key's width, stale keys (a key the census does not have any more), rows whose rule is missing and rules whose family or rows
are missing (orphan selectors), unrepresentable characters (encodings), evidence missing from an approved row, and a changed site set.

The reconciliation proves `input rows = applied + individually explained non-applied`; a row that is neither fails the render.
"""
from __future__ import annotations

import argparse
import collections
import json
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import manifest as MF  # noqa: E402
import manifest_sites as MS  # noqa: E402
import provisional_enums as PE  # noqa: E402
import txn  # noqa: E402

CLOSERS = re.compile(r"(?:COUNT|NUM|MAX|END|LAST|SIZE)$")


class Problem:
    def __init__(self, level, row_id, msg):
        self.level, self.row_id, self.msg = level, row_id, msg

    def __str__(self):
        return "%s %s: %s" % (self.level.upper(), self.row_id or "-", self.msg)


class Rendered:
    def __init__(self, tree, manifest):
        self.tree = tree
        self.manifest = manifest
        self.problems: list[Problem] = []
        self.recon = MF.Reconciliation(manifest.rows.values())
        self.groups: list[dict] = []
        self.what_if = False
        self.check_rows = ""

    def error(self, rid, msg):
        self.problems.append(Problem("error", rid, msg))

    def warn(self, rid, msg):
        self.problems.append(Problem("warn", rid, msg))

    def errors(self):
        return [p for p in self.problems if p.level == "error"]

    def files(self):
        return self.tree.changed()

    def ok(self):
        return not self.errors() and not self.recon.check()

    def report(self) -> str:
        lines = [self.recon.report()]
        errs, warns = self.errors(), [p for p in self.problems if p.level == "warn"]
        lines.append("preflight: %d error(s), %d warning(s)" % (len(errs), len(warns)))
        for p in errs[:60]:
            lines.append("  " + str(p))
        for p in warns[:20]:
            lines.append("  " + str(p))
        ch = self.files()
        lines.append("outputs (in memory, nothing written): %d file(s): %s" % (len(ch), ", ".join(ch)[:300]))
        if self.groups:
            lines.append("rename groups: %d (%s)" % (len(self.groups), ", ".join("%s %s x%d" % (g["tool"], g["unit"], len(g["entries"])) for g in self.groups[:6])))
        if self.what_if:
            lines.append("WHAT-IF render: held MEDIUM rows were treated as provisional approvals; this output can never be written")
        return "\n".join(lines)


# ------------------------------------------------------------------------------------------------------------- enums in headers
def _mask(text):
    """`text` with comment bodies and strings blanked (offsets kept)."""
    import enum_sites as E
    return E.mask_text(text)


def find_enum(text, tag):
    """-> (body_start, body_end) of the braces of enum `tag` (`typedef enum Tag {..} Tag;`, `enum Tag {..};`, `typedef enum {..} Tag;`), or None."""
    m = _mask(text)
    for rx in (r"enum\s+%s\s*\{" % re.escape(tag),):
        mm = re.search(rx, m)
        if mm:
            end = m.find("}", mm.end())
            return mm.end(), end
    mm = re.search(r"\}\s*%s\s*;" % re.escape(tag), m)
    if mm:
        start = m.rfind("{", 0, mm.start())
        if start >= 0 and "typedef" in m[max(0, start - 40):start] or start >= 0:
            return start + 1, mm.start()
    return None


def enum_entries(text, body):
    """The entries of an enum body: [{name, expr|None, start, end}] with offsets into `text` (end = after the entry's comma / last token)."""
    start, end = body
    m = _mask(text)
    out, i = [], start
    n = end
    while i < n:
        while i < n and m[i] in " \t\r\n,":
            i += 1
        if i >= n:
            break
        j = i
        depth = 0
        while j < n and not (m[j] == "," and depth == 0):
            if m[j] in "([":
                depth += 1
            elif m[j] in ")]":
                depth -= 1
            j += 1
        raw = m[i:j].strip()
        if raw:
            mm = re.match(r"([A-Za-z_]\w*)\s*(?:=\s*(.*))?$", raw, re.S)
            if mm:
                out.append({"name": mm.group(1), "expr": mm.group(2).strip() if mm.group(2) else None, "start": i, "end": j})
        i = j + 1
    return out


def enum_values(entries):
    """[(name, value|None)] by C rules: an explicit integer expression, else previous + 1 (None once an expression cannot be evaluated)."""
    import magic_dossier as MD
    env, out, nxt = {}, [], 0
    for e in entries:
        if e["expr"] is not None:
            v = MD.eval_const(e["expr"], env)
        else:
            v = nxt
        out.append((e["name"], v))
        if v is not None:
            env[e["name"]] = v
            nxt = v + 1
        else:
            nxt = None
    return out


def _eol(text):
    return "\r\n" if "\r\n" in text else "\n"


def insert_constants(text, tag, consts, rid_of):
    """`text` with the new enumerators (consts: [(name, value, comment)]) inserted in enum `tag`. -> (new text, [problem]) ; every existing value is
    proved unchanged. A constant already there with the same value is skipped (reported through `present`)."""
    body = find_enum(text, tag)
    if body is None:
        return None, ["no `enum %s` in this header" % tag], []
    entries = enum_entries(text, body)
    before = enum_values(entries)
    have = dict(before)
    problems, present, add = [], [], []
    for name, value, comment in consts:
        if name in have:
            if have[name] == value:
                present.append(name)
            elif have[name] is None:
                problems.append("%s is already an enumerator of %s with a value the renderer cannot evaluate" % (name, tag))
            else:
                problems.append("%s is already an enumerator of %s with value %#x, the row says %#x" % (name, tag, have[name], value))
            continue
        add.append((name, value, comment))
    if problems or not add:
        return text, problems, present
    eol = _eol(text)
    # insertion point: before a COUNT-style terminator (last entry, no explicit value), else after the last entry
    last = entries[-1] if entries else None
    at_closer = bool(last and CLOSERS.search(last["name"]))
    anchor = last["start"] if at_closer else None
    # the line indentation of the last entry
    ref = last or None
    indent = "    "
    if ref:
        ls = text.rfind("\n", 0, ref["start"]) + 1
        indent = text[ls:ref["start"]] if not text[ls:ref["start"]].strip() else "    "
    lines = []
    for name, value, comment in sorted(add, key=lambda t: (t[1], t[0])):
        lines.append("%s%s = %#x,%s" % (indent, name, value, (" // " + comment) if comment else ""))
    block = eol.join(lines) + eol
    end = anchor if at_closer else body[1]
    ls = text.rfind("\n", 0, end) + 1
    if text[ls:end].strip():  # single-line body or terminator sharing a line
        head, tail = text[:end].rstrip() + eol, (indent if at_closer else "") + text[end:]
    else:
        head, tail = text[:ls], text[ls:]
    if last and not at_closer:
        code = _mask(head).rstrip()
        if not code.endswith(","):
            # A trailing provisional tag belongs to the old last entry. Put
            # the comma *before* that comment, not on the next line.
            head = head[:len(code)] + "," + head[len(code):]
    new = head + block + tail
    # proof: every pre-existing enumerator keeps its value
    nbody = find_enum(new, tag)
    after = enum_values(enum_entries(new, nbody))
    adict = dict(after)
    for name, v in before:
        if adict.get(name) != v:
            return text, ["inserting %s would change %s from %s to %s (auto-numbered follower / `%s` terminator): skipped" % (
                ", ".join(a[0] for a in add), name, v, adict.get(name), name)], present
    for name, value, _c in add:
        if adict.get(name) != value:
            return text, ["%s does not evaluate to %#x after the insertion (got %s)" % (name, value, adict.get(name))], present
    return new, [], present


def insert_macros(text, tag, consts):
    """An explicit macro family, after its last object-like definition in the named header."""
    prefix = tag.removesuffix("*")
    if not MF.IDENT.fullmatch(prefix) or not all(name.startswith(prefix) for name, _, _ in consts):
        return text, [f"not a macro family prefix: {tag}"], []
    anchors = list(re.finditer(r"(?m)^[ \t]*#[ \t]*define[ \t]+" + re.escape(prefix) + r"\w*[ \t]+.+$", _mask(text)))
    if not anchors or anchors[-1][0].rstrip().endswith("\\"):
        return text, [f"need a single-line #define {prefix}... anchor"], []
    at = anchors[-1].end()
    if text[at-1] == "\r":
        at -= 1
    block = "".join(f"{_eol(text)}#define {name} {v:#x} // {comment}" for name, v, comment in sorted(consts))
    return text[:at] + block + text[at:], [], []


def scan_definitions(tree, names):
    """{name: [(file, kind, value|None, text)]}: where a constant is DEFINED in include/ and src/ (`#define NAME expr`, an enumerator `NAME = expr` / `NAME,`)."""
    import magic_dossier as MD
    names = set(names)
    out = collections.defaultdict(list)
    if not names:
        return out
    alt = "|".join(sorted(map(re.escape, names)))
    rx_def = re.compile(r"(?m)^[ \t]*#[ \t]*define[ \t]+(" + alt + r")(?![A-Za-z0-9_])[ \t]*(.*)$")
    rx_enum = re.compile(r"(?<![A-Za-z0-9_])(" + alt + r")(?![A-Za-z0-9_])[ \t]*(?:=[ \t]*([^,}\n]*))?[,}\n]")
    for sub in ("include", "src"):
        for rel in tree.walk(sub):
            text = tree.text(rel)
            if not any(n in text for n in names):
                continue
            m = _mask(text)
            for mm in rx_def.finditer(m):
                expr = mm.group(2).strip()
                out[mm.group(1)].append((rel, "define", MD.eval_const(expr, {}) if expr else None, expr))
            for mm in re.finditer(r"enum\b[^;{}]*\{([^{}]*)\}", m, re.S):
                body = (mm.start(1), mm.end(1))
                ents = enum_entries(text, body)
                vals = dict(enum_values(ents))
                for e in ents:
                    if e["name"] in names:
                        out[e["name"]].append((rel, "enumerator", vals.get(e["name"]), e["expr"] or ""))
            for mm in re.finditer(r"\}\s*\w+\s*;", m):
                pass
    return out


def tag_headers(tree, tag):
    """The files that define enum `tag` (`typedef enum Tag {..} Tag;` / `enum Tag {..}` / `typedef enum {..} Tag;`)."""
    if not tag or not MF.IDENT.match(tag):
        return []
    out = []
    for sub in ("include", "src"):
        for rel in tree.walk(sub):
            text = tree.text(rel)
            if tag in text and find_enum(text, tag) is not None:
                out.append(rel)
    return out


# ------------------------------------------------------------------------------------------------------------- tree scans
_ident_cache = {}


def tree_identifier_hits(tree, names, skip=()):
    """{name: [file]} for the identifiers of `names` that occur in any .c / .h of src/ and include/ (comments and strings masked)."""
    names = set(names)
    if not names:
        return {}
    rx = re.compile(r"(?<![A-Za-z0-9_])(" + "|".join(sorted(map(re.escape, names))) + r")(?![A-Za-z0-9_])")
    out = collections.defaultdict(list)
    for sub in ("include", "src"):
        for rel in tree.walk(sub):
            if rel in skip:
                continue
            text = tree.text(rel)
            if not any(n in text for n in names):
                continue
            for m in rx.finditer(_mask(text)):
                if rel not in out[m.group(1)]:
                    out[m.group(1)].append(rel)
    return out


# ------------------------------------------------------------------------------------------------------------- the renderer
def _selected(m, include, provisional_held):
    """Release only the policy hold, never a conflicting owner, LOW or a manual decision."""
    chosen = {}
    held = [r for r in m.sorted_rows() if r["status"] == "held"]
    for r in m.sorted_rows():
        if r["status"] in include and r["status"] != "held":
            chosen[r["id"]] = r
    if provisional_held or "held" in include:
        def policy(r):
            reason = (r.get("hold") or "").removeprefix("its enum rows are held: ")
            return r.get("confidence") == "medium" and (
                reason.startswith(("MEDIUM constant:", "MEDIUM: held until the owner")) or
                reason in ("MEDIUM", "waiting for the owner's decision on MEDIUM constants"))

        for r in held:
            if r["kind"] in ("enum", "const") and policy(r):
                chosen[r["id"]] = dict(r, status="approved")
        rules = {r.get("rule") for r in chosen.values() if r["kind"] == "enum"}
        for r in held:
            if r["kind"] == "rule" and r["name"] in rules and policy(r):
                chosen[r["id"]] = dict(r, status="approved")
        families = {x[1] for r in chosen.values() if r["kind"] == "rule"
                    if (x := re.search(r"^\s+family:\s*(\S+)", r["text"], re.M))}
        for r in held:
            if r["kind"] == "family" and r["name"] in families and (policy(r) or r.get("hold") == "every rule of this family is held"):
                chosen[r["id"]] = dict(r, status="approved")
    return [chosen[k] for k in sorted(chosen)]


def render(manifest, root, include=("approved",), census=None, what_if_held=False, renamers=True, field_scan=None, provisional_held=False):
    """-> Rendered. Nothing is written to `root`."""
    tree = txn.Tree(root)
    rd = Rendered(tree, manifest)
    rd.what_if = what_if_held
    rd.field_scan = field_scan
    chosen = {r["id"]: r for r in _selected(manifest, include, what_if_held or provisional_held)}
    for rid, r in manifest.rows.items():
        if rid not in chosen:
            rd.recon.skip(rid, "%s: %s" % (r["status"], r.get("hold") or "no reason recorded"))
    rows = list(chosen.values())
    # schema and expected-site preflight
    good = []
    for r in rows:
        probs = MF.validate_row(r)
        if probs:
            rd.error(r["id"], "; ".join(probs))
            rd.recon.skip(r["id"], "preflight error: " + probs[0])
            continue
        if r["status"] == "approved" and r["kind"] in ("enum", "const") and not (r.get("evidence") or r.get("sites") or r.get("prov") or r.get("why")):
            rd.error(r["id"], "an approved row carries no evidence and no provenance")
            rd.recon.skip(r["id"], "preflight error: no evidence")
            continue
        good.append(r)
    _check_duplicates(rd, good)
    good = [r for r in good if r["id"] not in rd.recon.explained]
    _render_enums(rd, good, census)
    _render_accept(rd, good)
    _render_verdicts(rd, good)
    if renamers:
        _render_renames(rd, good)
    for r in good:
        if r["id"] not in rd.recon.applied and r["id"] not in rd.recon.explained:
            if r["kind"] == "manual":
                rd.recon.skip(r["id"], "manual row: nothing to render (%s)" % (r.get("hold") or "an instruction for a person"))
            else:
                rd.recon.skip(r["id"], "no renderer wrote this %s row" % r["kind"])
                rd.error(r["id"], "a %s row had no renderer: not applied" % r["kind"])
    for p in rd.recon.check():
        rd.error(None, p)
    return rd


def _check_duplicates(rd, rows):
    owner = {}
    for r in rows:
        if r["kind"] == "const":
            k = r["name"]
            if k in owner and owner[k]["header"] != r["header"]:
                rd.error(r["id"], "constant %s is owned by two headers: %s and %s" % (k, owner[k]["header"], r["header"]))
                rd.recon.skip(r["id"], "preflight error: duplicate owner of %s" % k)
            owner.setdefault(k, r)
    vals = collections.defaultdict(list)
    for r in rows:
        if r["kind"] == "enum":
            vals[(r["key"], r["value"], MF.scope_key(r))].append(r)
    for k, rs in vals.items():
        fam = {(r["family"], r["final"]) for r in rs}
        if len(fam) > 1:
            for r in rs[1:]:
                rd.error(r["id"], "key %s value %#x is claimed by %s" % (k[0], k[1], ", ".join("%s/%s" % f for f in sorted(fam))))
                rd.recon.skip(r["id"], "preflight error: duplicate owner of the key/value")
    names = collections.Counter(r["name"] for r in rows if r["kind"] in ("rule", "family") for _ in [0])
    seen = {}
    for r in rows:
        if r["kind"] == "family":
            # Family.by_value keeps the first spelling silently. Two different
            # meanings of 1 (genus mask vs. reset flags) need distinct families.
            import enum_sites as E
            for family in E.parse_rule_text(r["text"])[0]:
                values = {}
                for name, value in family.get("values", {}).items():
                    if value in values:
                        rd.error(r["id"], f"duplicate value {value:#x}: {values[value]} and {name} in one family")
                        rd.recon.skip(r["id"], "preflight error: duplicate family value")
                        break
                    values[value] = name
        if r["kind"] in ("rule", "family"):
            k = (r["kind"], r["name"])
            if k in seen and seen[k]["text"] != r["text"]:
                rd.error(r["id"], "%s %s is defined twice with different records" % k)
                rd.recon.skip(r["id"], "preflight error: duplicate %s name" % r["kind"])
            seen.setdefault(k, r)
    del names


def _width_fits(value, width):
    if not width:
        return True
    return -(1 << (width - 1)) <= value < (1 << width)


def _provisional_constants(rd, consts, enums):
    """Older sheets put the reason only on the typed site, or have no const rows at all."""
    owners = {r["name"]: r for r in consts}
    reserved = {r["name"] for r in rd.manifest.rows.values() if r["kind"] == "const"}
    for r in enums:
        if r.get("confidence") != "medium" or r.get("expression"):
            continue
        name = r["final"]
        c = owners.get(name)
        if c is None and name not in reserved:
            # This is a second output of the enum row, not an extra input row.
            c = owners[name] = dict(r, kind="const", name=name, header=r.get("header", "auto"), tag=r["family"])
            consts.append(c)
        if not c or c.get("confidence") != "medium" or c.get("tag") != r["family"]:
            rd.error(r["id"], f"{name} needs a provisional const owner of family {r['family']}; review the conflict")


def _stage_registry(rd, consts, enums):
    pending = [r for r in consts if r.get("confidence") == "medium" and r["id"] in rd.recon.applied]
    if not pending:
        return
    tree = rd.tree
    have, _ = PE.registry(tree)
    old = tree.text_or(PE.REGISTRY, PE.HEADER)
    add = []
    for r in pending:
        name = r["name"]
        linked = [e for e in enums if e["final"] == name and e.get("confidence") == "medium"]
        why = next((s for e in [r, *linked] if (s := MF.reason(e))), "")
        try:
            family = r.get("tag", "").removesuffix("*")
            line = PE.registry_line(name, MF.parse_int(r["value"]), family, why, r["unsure"], r.get("missing", ""))
            if name in have:
                if old.splitlines()[have[name].lineno-1] != line:
                    raise ValueError(f"{name} already has different evidence or status in {PE.REGISTRY}")
            else:
                add.append(line)
            rd.recon.apply(r["id"], PE.REGISTRY)
        except ValueError as exc:
            rd.error(r["id"], f"{PE.REGISTRY}: {exc}")
    if add:
        eol = _eol(old)
        tree.set_text(PE.REGISTRY, old.rstrip("\r\n") + eol + eol.join(sorted(add)) + eol)
    # Never silently reclassify an existing, untagged name as provisional.
    _, problems = PE.scan(tree)
    for name, msg in problems:
        rd.error(next((r["id"] for r in pending if r["name"] == name), None), f"{name}: {msg}")


def _render_enums(rd, rows, census):
    tree = rd.tree
    consts = [r for r in rows if r["kind"] == "const"]
    enums = [r for r in rows if r["kind"] == "enum"]
    fams = [r for r in rows if r["kind"] in ("family", "rule")]
    _provisional_constants(rd, consts, enums)
    cs_by_name = {r["name"]: r for r in consts}
    # ---- header blocks
    new_names = {r["name"] for r in consts}
    defs = scan_definitions(tree, new_names) if new_names else {}
    hits = tree_identifier_hits(tree, new_names) if new_names else {}
    by_header = collections.defaultdict(lambda: collections.defaultdict(list))
    for r in consts:
        v = MF.parse_int(r["value"])
        found = defs.get(r["name"], [])
        same = [d for d in found if d[2] == v]
        if same:
            rd.recon.apply(r["id"], "%s (already present, value %#x)" % (same[0][0], v))
            continue
        unknown = [d for d in found if d[2] is None]
        if unknown and len(unknown) == len(found):
            rd.warn(r["id"], "%s is already defined in %s as `%s`: the value is an expression the renderer does not evaluate (not compared with %#x)" % (r["name"], unknown[0][0], unknown[0][3][:60], v))
            rd.recon.apply(r["id"], "%s (already defined; value not evaluated)" % unknown[0][0])
            continue
        if found:
            rd.error(r["id"], "%s is already defined as %s in %s" % (r["name"], ", ".join("%s" % (hex(d[2]) if d[2] is not None else d[3]) for d in found[:3]), found[0][0]))
            rd.recon.skip(r["id"], "preflight error: the constant exists with another value")
            continue
        other = hits.get(r["name"], [])
        if other:
            rd.error(r["id"], "%s already occurs in %s: a new constant of that name would collide" % (r["name"], ", ".join(other[:3])))
            rd.recon.skip(r["id"], "preflight error: name collision")
            continue
        header = r["header"]
        if header == "auto":
            cands = tag_headers(tree, r.get("tag", ""))
            if len(cands) != 1:
                rd.error(r["id"], "cannot place %s: %s" % (r["name"], ("no enum %s in include/ or src/" % r.get("tag")) if not cands else "enum %s is defined in %d files: %s" % (r.get("tag"), len(cands), ", ".join(cands[:3]))))
                rd.recon.skip(r["id"], "preflight error: no unique header for enum %s" % r.get("tag"))
                continue
            header = cands[0]
        elif not tree.exists(header):
            rd.error(r["id"], "header %s is missing in this tree" % header)
            rd.recon.skip(r["id"], "preflight error: header missing")
            continue
        by_header[header][r.get("tag", "")].append(r)
    for header, tags in sorted(by_header.items()):
        text = tree.text(header)
        for tag, rs in sorted(tags.items()):
            todo = []
            for r in rs:
                v = MF.parse_int(r["value"])
                comment = ("Provisional name: " + r["unsure"]) if r.get("confidence") == "medium" else (r.get("comment") or "")
                comment = re.sub(r"\s+", " ", comment).strip()
                todo.append((r["name"], v, comment, r))
            values = [(n, v, c) for n, v, c, _r in todo]
            if all(r.get("macro") and r.get("confidence") == "medium" for r in rs):
                new, problems, present = insert_macros(text, tag, values)
            else:
                new, problems, present = insert_constants(text, tag, values, lambda n: None)
            if problems:
                for _n, _v, _c, r in todo:
                    rd.error(r["id"], "%s: %s" % (header, "; ".join(problems)[:300]))
                    rd.recon.skip(r["id"], "preflight error: " + problems[0][:120])
                continue
            text = new
            for _n, _v, _c, r in todo:
                rd.recon.apply(r["id"], "%s:%s" % (header, tag))
        try:
            if text != tree.text(header):
                tree.set_text(header, text)
        except txn.EncodeError as exc:
            for tags2 in tags.values():
                for r in tags2:
                    if r["id"] in rd.recon.applied:
                        rd.error(r["id"], str(exc))
                        rd.recon.applied.pop(r["id"])
                        rd.recon.skip(r["id"], "preflight error: encoding")
    _stage_registry(rd, consts, enums)
    # ---- enum rows: constant exists (header / this manifest) with the row's value, rule exists, key not stale, width fits
    rule_names = {r["name"] for r in fams if r["kind"] == "rule"}
    existing_rules = set()
    try:
        import enum_sites as E
        rf = tree.text_or("config/enum_rules.txt", "", "utf-8")
        _f, _r, _p = E.parse_rule_text(rf)
        existing_rules = {x["name"] for x in _r} | {x["name"] for x in E.RULES}
    except Exception:  # noqa: BLE001
        pass
    census_keys = None
    if census:
        census_keys = {s[3] for s in census["magic"]} | {s[3] for s in census["named"]}
        index = MS.Index(census, root=tree.root, rows=rows)
    for r in enums:
        if r["id"] in rd.recon.explained:
            continue
        v = MF.parse_int(r["value"])
        problems = []
        if r.get("sites") and census:
            want = r["sites"]
            try:
                got, _ = index.select(r, want.get("format") == "coordinates")
                if want["hash"] != MF.site_hash(got) or want["n"] != len(got):
                    problems.append("the site set changed: reviewed %d site(s) %s, the census has %d %s: back to the reviewer" % (
                        want["n"], want["hash"][:10], len(got), MF.site_hash(got)[:10]))
            except MF.ManifestError as exc:
                problems.append(str(exc))
        if r.get("expression"):
            if problems:
                rd.error(r["id"], "; ".join(problems))
            rd.recon.skip(r["id"], "check-only expression: verify-sites checks the spelling; no identifier to declare or render")
            continue
        c = cs_by_name.get(r["final"])
        if c is not None and MF.parse_int(c["value"]) != v:
            problems.append("its constant %s is defined as %#x by row %s" % (r["final"], MF.parse_int(c["value"]), c["id"]))
        if not _width_fits(v, int(r.get("width") or 0)):
            problems.append("value %#x does not fit the key's %d-bit width" % (v, int(r["width"])))
        gone_applied = False
        if census_keys is not None and r["key"] not in census_keys:
            if c is None and _constant_in_tree(tree, r["final"], v):
                gone_applied = True        # the key has no site at all any more and its constant exists: this row has been applied (a no-op, not a stale key)
            else:
                problems.append("stale key: %s is not in the census and %s is not defined: the row names a key that does not exist (renamed member, merged alias?)" % (r["key"], r["final"]))
        rname = r.get("rule")
        if rname and rname not in rule_names and rname not in existing_rules:
            problems.append("its rule %s is neither a rule row of this manifest nor in config/enum_rules.txt (orphan row)" % rname)
        if c is None and not _constant_in_tree(tree, r["final"], v):
            problems.append("constant %s = %#x is neither defined by a const row nor present in the tree" % (r["final"], v))
        if problems:
            rd.error(r["id"], "; ".join(problems))
            rd.recon.applied.pop(r["id"], None)
            rd.recon.skip(r["id"], "preflight error: " + problems[0][:140])
        else:
            rd.recon.apply(r["id"], "enum_sites rows (already converted: the key has no site left)" if gone_applied else "enum_sites rows")
    # ---- rule / family blocks
    used_families = {r["family"] for r in enums}
    block, applied = [], []
    for r in sorted(fams, key=lambda x: (0 if x["kind"] == "family" else 1, x["name"])):
        if r["id"] in rd.recon.explained:
            continue
        txt = r["text"].strip("\n")
        block.append("# manifest %s (%s)\n%s" % (r["id"], (r.get("prov") or {}).get("lane", ""), txt))
        applied.append(r)
    if applied:
        old = tree.text_or("config/enum_rules.txt", "", "utf-8")
        if applied:
            import enum_sites as E
            _f0, _r0, _p0 = E.parse_rule_text(old)
            taken_r, taken_f = {x["name"] for x in _r0}, {x["name"] for x in _f0}
            import manifest_convert as MC
            have_text = MC.split_rule_records(old)
            keep = []
            for r in applied:
                nm = r["name"]
                if (r["kind"] == "rule" and nm in taken_r) or (r["kind"] == "family" and nm in taken_f):
                    cur = have_text.get((r["kind"], nm), "")
                    norm = lambda t: "\n".join(x.rstrip() for x in t.strip().splitlines())      # noqa: E731
                    if norm(cur) == norm(r["text"]):
                        rd.recon.apply(r["id"], "config/enum_rules.txt (already present, identical record)")
                    else:
                        rd.error(r["id"], "%s %s is already defined in config/enum_rules.txt with a DIFFERENT record: a changed rule goes back to the reviewer" % (r["kind"], nm))
                        rd.recon.skip(r["id"], "preflight error: %s %s exists with another record" % (r["kind"], nm))
                else:
                    keep.append(r)
            applied = keep
            block = ["# manifest %s (%s)\n%s" % (r["id"], (r.get("prov") or {}).get("lane", ""), r["text"].strip("\n")) for r in applied]
        if applied:
            eol = "\r\n" if "\r\n" in old else "\n"
            new = old.rstrip("\r\n") + eol + eol + (eol + eol).join(b.replace("\n", eol) for b in block) + eol
            f_new, r_new, p_new = E.parse_rule_text(new)
            errs = [p for p in p_new if "WARNING" not in p]
            if errs:
                for r in applied:
                    rd.error(r["id"], "config/enum_rules.txt would not parse: %s" % errs[0][:200])
                    rd.recon.skip(r["id"], "preflight error: rule file problem")
            else:
                try:
                    tree.set_text("config/enum_rules.txt", new)
                    for r in applied:
                        rd.recon.apply(r["id"], "config/enum_rules.txt")
                except txn.EncodeError as exc:
                    for r in applied:
                        rd.error(r["id"], str(exc))
                        rd.recon.skip(r["id"], "preflight error: encoding")
            fam_have = {x["name"] for x in f_new}
            for r in applied:
                if r["kind"] == "rule":
                    fam = re.search(r"^\s+family:\s*(\S+)", r["text"], re.M)
                    if fam and fam.group(1) not in fam_have and fam.group(1) not in _tree_families(tree):
                        rd.warn(r["id"], "family %s is not declared in config/enum_rules.txt (it may be a Python family of tools/enum_sites.py)" % fam.group(1))
    # orphan selectors: a rule row whose family no enum row of the manifest uses
    for r in fams:
        if r["kind"] == "rule" and r["id"] in rd.recon.applied:
            fam = re.search(r"^\s+family:\s*(\S+)", r["text"], re.M)
            if fam and not any(e.get("rule") == r["name"] for e in enums):
                rd.warn(r["id"], "orphan selector: no enum row of this manifest names the rule %s (its sites have no reviewed row here)" % r["name"])
    rd.check_rows = check_rows_tsv([r for r in enums if r["id"] in rd.recon.applied])


def _tree_families(tree):
    try:
        import enum_sites as E
        return set(E.FAMILIES or E.load_families())
    except Exception:  # noqa: BLE001
        return set()


def _constant_in_tree(tree, name, value):
    hits = tree_identifier_hits(tree, [name])
    return bool(hits.get(name))


def check_rows_tsv(rows):
    """The `enum_sites.py --check --rows` input: enum, key, constant, value, confidence, verdict."""
    out = ["# rendered from the manifest: enum\tkey\tconstant\tvalue\tconfidence\tverdict", "enum\tkey\tconstant\tvalue\tconfidence\tverdict"]
    for r in sorted(rows, key=lambda x: (x["family"], x["key"], x["value"])):
        if r.get("expression"):
            continue
        out.append("\t".join((r["family"], r["key"], r["final"], hex(MF.parse_int(r["value"])), r.get("confidence", "high") or "high", "accepted")))
    return "\n".join(out) + "\n"


def _render_accept(rd, rows):
    acc = [r for r in rows if r["kind"] == "accept" and r["id"] not in rd.recon.explained]
    if not acc:
        return
    import readability as R
    old = rd.tree.text_or(R.MAGIC_ACCEPTED, "", "utf-8")
    have = {ln.split(" | ")[0].strip() for ln in old.splitlines() if ln.strip() and not ln.startswith("#")}
    eol = "\r\n" if "\r\n" in old else "\n"
    lines = []
    for r in acc:
        if r["key"] in have:
            rd.recon.apply(r["id"], "%s (already listed)" % R.MAGIC_ACCEPTED)
            continue
        if not R.ACCEPTED_KEY.match(r["key"]):
            rd.error(r["id"], "%s is not an accepted-key pattern" % r["key"])
            rd.recon.skip(r["id"], "preflight error: bad accept key")
            continue
        lines.append("%s | %s | %s" % (r["key"], r["reason"].strip(), r["reviewer"].strip()))
        rd.recon.apply(r["id"], R.MAGIC_ACCEPTED)
    if lines:
        try:
            rd.tree.set_text(R.MAGIC_ACCEPTED, old.rstrip("\r\n") + (eol if old.strip() else "") + eol.join(sorted(lines)) + eol)
        except txn.EncodeError as exc:
            rd.error(None, str(exc))


def _render_verdicts(rd, rows):
    vs = [r for r in rows if r["kind"] == "verdict" and r["id"] not in rd.recon.explained]
    if not vs:
        return
    sources = {}
    for ln in rd.tree.text_or("config/name_sources.txt", "", "latin-1").splitlines():
        p = ln.split(None, 3)
        if len(p) >= 3 and not ln.startswith("#"):
            sources[p[1].lower()] = p[0]
    old = rd.tree.text_or("config/name_reviewed.txt", "", "latin-1")
    eol = "\r\n" if "\r\n" in old else "\n"
    lines = []
    for r in vs:
        name = sources.get(r["addr"].lower())
        if r["action"] == "promote":
            rd.recon.skip(r["id"], "promotion: written by `tools/provisional.py promote` (registry class change + tag removal + ledger row), which the renderer does not replace")
            continue
        if not name:
            rd.error(r["id"], "address %s is not a name of config/name_sources.txt" % r["addr"])
            rd.recon.skip(r["id"], "preflight error: unknown address")
            continue
        if r["verdict"] not in ("right", "wrong", "partly"):
            rd.recon.skip(r["id"], "verdict %r is not a ledger row" % r["verdict"])
            continue
        lines.append("%s %s %s %s %s" % (name, r["addr"], r["verdict"], r.get("confidence") or "medium", r.get("lane", "")))
        rd.recon.apply(r["id"], "config/name_reviewed.txt")
    if lines:
        have = set(old.splitlines())
        lines = [ln for ln in lines if ln not in have]
        if lines:
            rd.tree.set_text("config/name_reviewed.txt", old.rstrip("\r\n") + eol + eol.join(lines) + eol)


def _render_renames(rd, rows):
    """func / data / field rows: per-file rename groups (plan entries), rendered by the transactional renamers when they are importable."""
    fn = [r for r in rows if r["kind"] in ("func", "data") and r["id"] not in rd.recon.explained]
    fl = [r for r in rows if r["kind"] == "field" and r["id"] not in rd.recon.explained]
    groups = collections.defaultdict(list)
    for r in fn:
        groups[(r["kind"], r.get("where") or "")].append(r)
    for (kind, where), rs in sorted(groups.items()):
        entries = [plan_entry(r) for r in rs]
        rd.groups.append({"tool": "rename.py" if kind == "func" else "rename_data.py", "unit": where or "(any)", "entries": entries, "rows": [r["id"] for r in rs]})
    fgroups = collections.defaultdict(list)
    for r in fl:
        fgroups[r["struct"]].append(r)
    for struct, rs in sorted(fgroups.items()):
        rd.groups.append({"tool": "rename_fields.py", "unit": struct, "entries": [plan_entry(r) for r in rs], "rows": [r["id"] for r in rs]})
    try:
        import manifest_renames as MR
    except ImportError:
        MR = None
    if MR is None:
        for g in rd.groups:
            for rid in g["rows"]:
                rd.recon.skip(rid, "rename group %s %s is emitted as plan entries; the in-memory renamer is not available here" % (g["tool"], g["unit"]))
        return
    MR.render_groups(rd)


def plan_entry(r):
    """The plan JSON entry (tools/rename.py / rename_data.py / rename_fields.py) of a func / data / field row."""
    if r["kind"] == "field":
        e = {"struct": r["struct"], "old": r["token"], "new": r["final"]}
        if r["action"] == "provisional":
            e.update({"source": "provisional", "offset": hex(MF.parse_int(r["offset"])), "lane": r.get("lane", ""), "why": r["why"], "unsure": r["unsure"], "missing": r["missing"]})
        return e
    e = {"addr": r["addr"], "new": r["final"], "source": "provisional" if r["action"] == "provisional" else r.get("source") or "inferred"}
    if r.get("token"):
        e["old"] = r["token"]
    if r.get("where"):
        e["file"] = r["where"]
    if r["action"] == "provisional":
        e.update({"lane": r.get("lane", ""), "why": r["why"], "unsure": r["unsure"], "missing": r["missing"]})
    else:
        e["reason"] = r.get("evidence_text") or "inferred: reviewed (manifest row %s)" % r["id"]
    if r.get("size"):
        e["size"] = r["size"]
    if r["kind"] == "data":
        e["kind"] = "data"
    return e


# ------------------------------------------------------------------------------------------------------------- site sets
_RECORDS_CACHE = {}


def _records(census):
    """{(rel, key, ctx): [(line, col, 'M', value) | (line, col, 'N', how)]} sorted by position: the census' literal and named sites together."""
    hit = _RECORDS_CACHE.get(id(census))
    if hit is not None and hit[0] is census:
        return hit[1]
    grp = collections.defaultdict(list)
    for rel, line, col, key, ctx, val, _en in census["magic"]:
        grp[(rel, key, ctx)].append((line, col, "M", val))
    for rel, line, col, key, ctx, how in census["named"]:
        grp[(rel, key, ctx)].append((line, col, "N", how))
    for k in grp:
        grp[k].sort(key=lambda t: (t[0], t[1], t[2]))
    _RECORDS_CACHE.clear()
    _RECORDS_CACHE[id(census)] = (census, grp)
    return grp


_INDEX = {}


def expected_sites(row, census, root=None):
    """Read v1 ordinal hashes on the before tree only. `expect` writes coordinate hashes."""
    root = root or Path(__file__).resolve().parents[1]
    hit = _INDEX.get(root)
    if hit is None or hit[0] is not census:
        _INDEX.clear()
        hit = _INDEX[root] = (census, MS.Index(census, root=root))
    return hit[1].select(row, (row.get("sites") or {}).get("format") == "coordinates")[0]


def cmd_expect(args):
    from readability import load_raw
    m = MF.Manifest.load(args.manifest)
    census, _u = load_raw(args.census, check=not args.allow_stale, allow_stale=args.allow_stale)
    rows = _selected(m, ("approved", "manual"), True) if args.provisional_held else m.sorted_rows()
    index = MS.Index(census, root=Path(__file__).resolve().parents[1], rows=rows)
    n = 0
    for r in rows:
        if r["kind"] != "enum" and not (r["kind"] == "manual" and MS.references(r) and (r.get("final") or r.get("resolved_split"))):
            continue
        lines, _ = index.select(r, coordinates=True)
        print("%-90s %4d site(s) %s" % (r["id"][:90], len(lines), MF.site_hash(lines)[:10]))
        if args.write:
            m.rows[r["id"]]["sites"] = {"format": "coordinates", "n": len(lines), "hash": MF.site_hash(lines)}
        n += 1
    if args.write:
        m.save(args.manifest)
    print("%d site row(s)%s" % (n, "; site sets written" if args.write else ""))
    return 0


def verify_sites(rows, before, after, statuses=("approved",), *, old=None, new=None, review=None):
    """Check exact AST positions; pass source mappings for position translation and spelling proof (always done by the CLI)."""
    converted, verify_sites.vanished, problems = MS.verify(rows, before, after, statuses, old, new, review)
    return converted, problems


def cmd_verify_sites(args):
    from readability import load_raw
    m = MF.Manifest.load(args.manifest)
    before, _ = load_raw(args.before, check=False)
    try:
        after, _ = load_raw(args.after, check=not (args.after_ref or args.allow_stale))
    except ValueError as exc:
        raise MF.ManifestError(str(exc)) from exc
    rows = _selected(m, args.status, args.provisional_held)
    review_ref = args.review_ref or m.header.get("base")
    if args.provisional_held or "held" in args.status:
        _require_frozen(rows)
    old, new, review = MS.sources(Path(__file__).resolve().parents[1], rows, before,
                                  args.before_ref or review_ref or "HEAD", args.after_ref, review_ref)
    converted, problems = verify_sites(rows, before, after, tuple(args.status) + ("approved",), old=old, new=new, review=review)
    for p in problems[:args.limit]:
        print("  " + p)
    print("site-set check: %d approved site(s) converted (%d without a named census record), %d problem(s)" % (
        converted, getattr(verify_sites, "vanished", 0), len(problems)))
    return 1 if problems else 0


def cmd_check_rows(args):
    m = MF.Manifest.load(args.manifest)
    rows = _selected(m, ("approved",), args.provisional_held)
    text = check_rows_tsv([r for r in rows if r["kind"] == "enum"])
    Path(args.out).write_text(text, encoding="utf-8", newline="")
    print("wrote %s: %d row(s)" % (args.out, text.count("\n") - 2))
    return 0


def _require_frozen(rows, args=None):
    """A policy release is not permission to select all occurrences of a number."""
    medium = [r for r in rows if r["kind"] in ("enum", "const") and r.get("confidence") == "medium"]
    if not medium:
        return
    if args and (not args.census or args.allow_stale or Path(args.root).resolve() != Path(__file__).resolve().parents[1]):
        raise MF.ManifestError("provisional writes require --census from this checkout without --allow-stale")
    rules = {r["name"] for r in rows if r["kind"] == "rule"}
    names = set()
    for r in medium:
        if r["kind"] != "enum":
            continue
        sites = r.get("sites") or {}
        if sites.get("format") != "coordinates" or not sites.get("n"):
            raise MF.ManifestError(f"{r['id']}: need a nonempty frozen site set (expect --write, then review)")
        if not (MS.references(r) or r.get("scope_rules") or r.get("rule") in rules):
            raise MF.ManifestError(f"{r['id']}: need site_refs or a reviewed selector for the typed key")
        names.update(PE.ID.findall(r.get("expression") or r["final"]))
    for r in medium:
        if r["kind"] == "const" and r["name"] not in names:
            raise MF.ManifestError(f"{r['id']}: no reviewed MEDIUM conversion to this constant")


def cmd_render(args):
    m = MF.Manifest.load(args.manifest)
    census = None
    if args.census:
        from readability import load_raw
        census, _u = load_raw(args.census, check=not args.allow_stale, allow_stale=args.allow_stale)
    if args.write and set(args.status) - {"approved", "held"}:
        raise MF.ManifestError("only approvals and provisional policy holds can be written")
    if args.write and not args.what_if_held:
        _require_frozen(_selected(m, args.status, args.provisional_held), args)
    rd = render(m, args.root, include=tuple(args.status), census=census, what_if_held=args.what_if_held, renamers=not args.no_renamers,
                field_scan=args.field_scan, provisional_held=args.provisional_held)
    print(rd.report())
    if args.out_dir:
        out = Path(args.out_dir)
        out.mkdir(parents=True, exist_ok=True)
        for rel, data in rd.files().items():
            p = out / rel
            p.parent.mkdir(parents=True, exist_ok=True)
            p.write_bytes(data)
        (out / "_check_rows.tsv").write_text(rd.check_rows, encoding="utf-8", newline="")
        (out / "_reconciliation.txt").write_text(rd.recon.report() + "\n", encoding="utf-8")
        (out / "_groups.json").write_text(json.dumps(rd.groups, indent=1), encoding="utf-8")
        print("wrote the rendered files to %s (a copy: the tree was not touched)" % out)
    if args.write:
        if rd.what_if:
            print("refusing --write: a what-if render is never written", file=sys.stderr)
            return 2
        if not rd.ok():
            print("refusing --write: the render has errors", file=sys.stderr)
            return 1
        if not args.allow:
            print("refusing --write without --allow PATH (an explicit allowlist of the files it may change)", file=sys.stderr)
            return 2
        tx = txn.Transaction(rd.tree, args.allow)
        try:
            written = tx.commit()
        except (txn.Conflict, txn.EncodeError) as exc:
            print("manifest_render: nothing written: %s" % exc, file=sys.stderr)
            return 1
        print("wrote %d file(s): %s" % (len(written), ", ".join(written)))
        return 0
    return 0 if rd.ok() else 1


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    sub = ap.add_subparsers(dest="cmd", required=True)
    r = sub.add_parser("render")
    r.add_argument("manifest")
    r.add_argument("--root", default=str(Path(__file__).resolve().parents[1]))
    r.add_argument("--census")
    r.add_argument("--allow-stale", action="store_true")
    r.add_argument("--status", nargs="+", default=["approved"])
    r.add_argument("--what-if-held", action="store_true", help="treat held MEDIUM rows as provisional approvals (a what-if: never written)")
    r.add_argument("--no-renamers", action="store_true", help="do not run the in-memory renamers for func / data / field rows")
    r.add_argument("--field-scan", help="a rename_fields.py --save-scan file: field rows are then rendered in memory (else listed as plan groups)")
    r.add_argument("--out-dir", help="write a COPY of the rendered files (and the reconciliation) here")
    r.add_argument("--write", action="store_true", help="write the rendered files to --root in one transaction")
    r.add_argument("--allow", nargs="*", default=[], help="the paths (or `dir/` prefixes) --write may change")
    r.add_argument("--dry-run", action="store_true", help="the default: nothing is written without --write")
    r.set_defaults(fn=cmd_render)
    e = sub.add_parser("expect")
    e.add_argument("manifest")
    e.add_argument("--census", required=True)
    e.add_argument("--write", action="store_true")
    e.add_argument("--allow-stale", action="store_true")
    e.set_defaults(fn=cmd_expect)
    v = sub.add_parser("verify-sites")
    v.add_argument("manifest")
    v.add_argument("--before", required=True)
    v.add_argument("--after", required=True)
    v.add_argument("--before-ref", help="git revision of --before (default: manifest base or HEAD)")
    v.add_argument("--after-ref", help="git revision of --after (default: current working tree)")
    v.add_argument("--review-ref", help="git revision of explicit coordinates (default: manifest base)")
    v.add_argument("--allow-stale", action="store_true")
    v.add_argument("--status", nargs="+", default=["approved"], help="the row statuses whose sites are expected to convert (held, for a what-if apply)")
    v.add_argument("--limit", type=int, default=40)
    v.set_defaults(fn=cmd_verify_sites)
    c = sub.add_parser("check-rows")
    c.add_argument("manifest")
    c.add_argument("-o", "--out", required=True)
    c.set_defaults(fn=cmd_check_rows)
    for parser in (r, e, v, c):
        parser.add_argument("--provisional-held", action="store_true", help="include reviewed MEDIUM enum policy holds as provisional")
    args = ap.parse_args(argv)
    try:
        return args.fn(args)
    except (MF.ManifestError, OSError) as exc:
        print("manifest_render: %s" % exc, file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.exit(main())

"""Exact source positions for the manifest's before/after census check.

The census names a site by a clang byte coordinate but doesn't retain its C
spelling (and a macro or an OR may have no after record at all). Read both
sources. Translate unchanged lines, then tokens within each edited hunk. Never
consume a record simply because it was next in the same key or on the same line.
"""
from __future__ import annotations

import collections
import difflib
import io
import re
import subprocess
from pathlib import Path

import manifest as MF


_ANON = re.compile(r"(\bat )((?:include|src)/[^()\n]+?):(\d+):(\d+)(?=\))")
_TOKEN = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|\w+|==|!=|&&|\|\||\S', re.S)
_NUMBER = re.compile(r"(?:0[xX][\da-fA-F]+|\d+)[uUlL]*$")


def _tokens(text):
    for match in _TOKEN.finditer(text):
        if not match[0].startswith(("//", "/*")):
            yield match


def _source_files(root, ref, paths):
    """One batch of git reads, including on Windows. latin-1 gives one index per byte."""
    paths = sorted(paths)
    for p in paths:
        if not re.fullmatch(r"(?:src|include)/[\w./+ -]+", p) or ".." in p.split("/"):
            raise MF.ManifestError("invalid source path: %r" % p)
    if not ref:
        return {p: (Path(root) / p).read_bytes().decode("latin-1") for p in paths}
    try:
        sha = subprocess.check_output(["git", "rev-parse", "--verify", "--end-of-options", ref + "^{commit}"], cwd=root).strip()
        query = b"".join(sha + b":" + p.encode() + b"\n" for p in paths)
        data = io.BytesIO(subprocess.check_output(["git", "cat-file", "--batch"], input=query, cwd=root))
    except subprocess.CalledProcessError as exc:
        raise MF.ManifestError("cannot read revision %s" % ref) from exc
    out = {}
    for p in paths:
        header = data.readline().split()
        if len(header) != 3 or header[1] != b"blob":
            raise MF.ManifestError("missing %s:%s (check the source revisions)" % (ref, p))
        out[p] = data.read(int(header[2])).decode("latin-1")
        data.read(1)
    return out


def references(row):
    """The canonical site_refs and the other three review-sheet coordinate layouts."""
    for name in ("site_refs", "site_locs", "literalSites"):
        if name in row:
            return row[name]
    if "locations" in row:
        if isinstance(row["locations"], list):
            return row["locations"]
        return [f"{p}:{lc}" for p, locs in row["locations"].items() for lc in locs]
    if "resolved_split" in row:
        return list(row["resolved_split"])
    return None


def loc(ref):
    try:
        path, line, col = ref.rsplit(":", 2)
        if int(line) > 0 and int(col) > 0:
            return path, int(line), int(col)
    except (ValueError, AttributeError):
        pass
    raise MF.ManifestError("expected file:line:byte-column, got %r" % ref)


def _paths(census):
    paths = set()
    for tag in ("magic", "named"):
        for p, _, _, key, *_ in census[tag]:
            paths.add(p)
            paths.update(m[2] for m in _ANON.finditer(key))
    return paths


def sources(root, rows, before, before_ref, after_ref, review_ref):
    paths = _paths(before)
    old = _source_files(root, before_ref, paths)
    new = _source_files(root, after_ref, paths)
    review = {}
    if review_ref and review_ref != before_ref:
        files = {loc(s)[0] for r in rows if r["kind"] in ("enum", "manual") for s in references(r) or ()} & paths
        if files:
            review = _source_files(root, review_ref, files)
    return old, new, review


def _same_value(a, b):
    # clang can report -1 where the spelling or sheet has 0xffffffff.
    return a == b or (-2**31 <= min(a, b) < 0 and max(a, b) < 2**32 and abs(a - b) == 2**32)


def _diff(a, b):
    return difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes()


def _lines(text):
    return text.replace("\r\n", "\n").split("\n")


class Index:
    """The reviewer approves before coordinates. Keep v1 hashes readable, not as an alignment method."""

    def __init__(self, census, old=None, review=None, root=None, rows=()):
        self.root = root
        self.check_tokens = old is not None
        self.old = old if old is not None else {}
        self.review = review or {}
        self.lines = {}
        self.guards = {}
        self.masked = {}
        self.source_lines = {}
        self.rules = {r["name"]: r["text"] for r in rows if r["kind"] == "rule"}
        self.keys = collections.defaultdict(list)
        groups = collections.defaultdict(list)
        for p, n, c, key, ctx, v, hint in census["magic"]:
            groups[p, key, ctx].append((n, c, "M", v, hint))
        for p, n, c, key, ctx, how in census["named"]:
            groups[p, key, ctx].append((n, c, "N", how, None))
        for (p, key, ctx), points in groups.items():
            for i, (n, c, kind, v, hint) in enumerate(sorted(points)):
                if kind == "M":
                    self.keys[key].append(((p, n, c), ctx, v, hint, i))

    def _source_lines(self, p):
        if p not in self.source_lines:
            self.source_lines[p] = _lines(self.old[p])
        return self.source_lines[p]

    def _review_location(self, ref):
        p, n, c = loc(ref)
        if p in self.review and p not in self.old:
            raise MF.ManifestError("reviewed file absent from the before census: %s" % p)
        if p in self.review and self.review[p] != self.old[p]:
            if p not in self.lines:
                self.lines[p] = {i + 1: i + 1 + k - a for op, a, b, k, _ in _diff(_lines(self.review[p]), self._source_lines(p))
                                 if op == "equal" for i in range(a, b)}
            if n not in self.lines[p]:
                raise MF.ManifestError("reviewed source line changed: %s" % ref)
            n = self.lines[p][n]
        return p, n, c

    def _guarded(self, p, text):
        """Replay the *reviewed* guard, not a possibly edited rule or the after source."""
        if (p, text) not in self.guards:
            import enum_sites as E
            _, rules, problems = E.parse_rule_text(text)
            if len(rules) != 1 or problems:
                raise MF.ManifestError("bad scope rule: %s" % (problems or text))
            rule = rules[0]
            sites = set()
            if not rule.get("files") or re.search(rule["files"], p):
                if p not in self.old:
                    if not self.root:
                        raise MF.ManifestError("rule scope needs the before source")
                    self.old.update(_source_files(self.root, None, [p]))
                t = self.old[p]
                if p not in self.masked:
                    self.masked[p] = E.mask_text(t)
                for _, a, _, _ in E.selector_candidates(p, t, self.masked[p], rules):
                    sites.add((p, t.count("\n", 0, a) + 1, a - t.rfind("\n", 0, a)))
            self.guards[p, text] = sites
        return self.guards[p, text]

    def select(self, row, coordinates=False):
        """Return hash lines and {typed before point: approved spelling}; null in a split means keep numeric."""
        refs = references(row)
        selected = {self._review_location(s): s for s in refs} if refs is not None else None
        if selected is not None and len(selected) != len(refs):
            raise MF.ManifestError("duplicate reviewed position")
        tokens = row.get("site_tokens")
        if refs is not None and tokens is not None and self.check_tokens:
            if isinstance(tokens, list):
                if len(tokens) != len(refs):
                    raise MF.ManifestError("site_tokens and coordinates disagree")
                tokens = dict(zip(refs, tokens))
            for (p, n, c), ref in selected.items():
                if p not in self.old or ref not in tokens:
                    raise MF.ManifestError("no source token for %s" % ref)
                lines = self._source_lines(p)
                if n > len(lines) or not re.match(re.escape(tokens[ref]) + r"(?!\w)", lines[n-1][c-1:]):
                    raise MF.ManifestError("reviewed token changed: %s" % ref)
        split = row.get("resolved_split")
        if split is not None and set(split) != set(refs):
            raise MF.ManifestError("split needs a decision at every listed coordinate")
        if split is not None and not all(isinstance(v, dict) and "final" in v for v in split.values()):
            raise MF.ManifestError("split needs a final spelling (or explicit null) for each position")
        rx = row.get("scope") or "*"
        guards = row.get("scope_rules", ())
        # Older manifests store the selector separately. An explicit coordinate
        # list takes precedence over this fallback (a hand row may have no rule).
        if not guards and refs is None and row.get("rule") in self.rules:
            guards = [self.rules[row["rule"]]]
        if "key" not in row or "value" not in row:
            raise MF.ManifestError("conversion needs key and value")
        key, value = row["key"], MF.parse_int(row["value"])
        lines, approved = [], {}
        for pos, ctx, v, hint, i in self.keys[key]:
            p, n, c = pos
            if not _same_value(v, value):
                continue
            if selected is not None and pos not in selected:
                continue
            if rx != "*" and not re.search(rx, p):
                continue
            if guards and not any(pos in self._guarded(p, text) for text in guards):
                continue
            ref = selected.pop(pos) if selected is not None else None
            spelling = row.get("expression") or row.get("final")
            if split is not None:
                spelling = split[ref]["final"]
            where = f"{n}:{c}" if coordinates else str(i)
            lines.append(f"{p}|{key}|{ctx}|{where}|{v}")
            if spelling is not None:
                approved[(*pos, key, ctx, v, hint)] = spelling
            elif split is None:
                raise MF.ManifestError("no final spelling or coordinate split")
        if selected:
            raise MF.ManifestError("reviewed position not in scope or wrong key/value: %s" % next(iter(selected.values())))
        return lines, approved


class Projection:
    """Map old token starts to new token starts; a changed token owns its whole replacement, not only the first word."""

    def __init__(self, old, new, expected):
        self.old, self.new = old, new
        self.edited = {(p, n) for p, n, *_ in expected}
        self.lines = {}
        self.tokens = {}
        self.done = set()
        self.mirrors = {}

    def _file(self, p):
        a, b = _lines(self.old[p]), _lines(self.new[p])
        # Never anchor an unchanged look-alike at a line expected to change:
        # f(2); f(2); on consecutive lines can have just the first approved.
        anchors = [None if (p, n) in self.edited else s for n, s in enumerate(a, 1)]
        for op, i, j, k, l in _diff(anchors, b):
            if op == "equal":
                for n in range(i + 1, j + 1):
                    self.lines[p, n] = n + k - i
            elif op == "replace":
                src, left = self._tokens(a, i, j)
                dst, right = self._tokens(b, k, l)
                for tag, x, y, u, v in _diff(left, right):
                    if tag == "equal":
                        for (n, c), q in zip(src[x:y], dst[u:v]):
                            self.tokens[p, n, c] = ((p, *q), None, None)
                    elif tag == "replace":
                        start = x + int(left[x] == "-")
                        if y != start + 1 or not _NUMBER.fullmatch(left[start]):
                            continue
                        old = "".join(left[x:y])
                        pos = (p, *src[x])
                        self.tokens[pos] = ((p, *dst[u]), old, right[u:v])
                        # clang reports the '(' for an operand written as (1).
                        if x and left[x-1] == "(" and left[y:y+1] == [")"] and u and right[u-1] == "(" and right[v:v+1] == [")"]:
                            self.tokens[p, *src[x-1]] = ((p, *dst[u-1]), old, right[u:v])
                        # (word & mask) == mask: the second mask isn't in the census.
                        if x and left[x-1] == "&" and left[y:y+3] == [")", "==", old]:
                            self.mirrors[pos] = (p, *src[y+2])

    @staticmethod
    def _tokens(lines, start, end):
        text = "\n".join(lines[start:end])
        positions, tokens = [], []
        prev, line = 0, start + 1
        for t in _tokens(text):
            line += text.count("\n", prev, t.start())
            prev = t.start()
            positions.append((line, prev - text.rfind("\n", 0, prev)))
            tokens.append(t[0])
        return positions, tokens

    def point(self, pos):
        p, n, c = pos
        if self.old is None or self.old[p] == self.new[p]:
            return pos, None, None
        if p not in self.done:
            self._file(p)
            self.done.add(p)
        if (p, n) in self.lines:
            return (p, self.lines[p, n], c), None, None
        return self.tokens.get(pos, (None, None, None))

    def key(self, key):
        def moved(m):
            q, _, change = self.point((m[2], int(m[3]), int(m[4])))
            return f"at {q[0]}:{q[1]}:{q[2]}" if q and not change else m[0]
        return _ANON.sub(moved, key)


def _matches(old, actual, spelling, value):
    if not actual or not spelling:
        return False
    v = MF.parse_int(old)
    if not _same_value(v, value):
        return False
    expected = [t[0] for t in _tokens(spelling)]
    if not any(MF.IDENT.fullmatch(x) for x in expected):
        return False
    # enum_sites groups ORs under &, but writes the bare OR as a call argument.
    if "|" in expected and actual == ["(", *expected, ")"]:
        return True
    # Preserve unsigned arguments when a grouped macro/enum itself is signed.
    return actual == expected or (old.endswith(("u", "U")) and actual == ["(", "u32", ")", *expected])


def verify(rows, before, after, statuses, old=None, new=None, review=None):
    rows = list(rows)
    index = Index(before, old, review, rows=rows)
    expected, problems = {}, []
    for r in rows:
        if r["status"] not in statuses or r["kind"] not in ("enum", "manual"):
            continue
        if r["kind"] == "manual" and (not r.get("key") or "value" not in r or not (r.get("final") or r.get("resolved_split") or r.get("expression"))):
            continue  # narrative notes and other owners are never approvals
        try:
            if (r["kind"] == "manual" or r["status"] == "manual") and not references(r):
                raise MF.ManifestError("hand conversion needs explicit coordinates")
            want = r.get("sites") or {}
            lines, points = index.select(r, want.get("format") == "coordinates")
            if want and (want["n"] != len(lines) or want["hash"] != MF.site_hash(lines)):
                raise MF.ManifestError("reviewed site set changed")
            for point, name in points.items():
                if expected.setdefault(point, name) != name:
                    raise MF.ManifestError(f"conflicting spellings at {point[:3]}")
        except MF.ManifestError as exc:
            problems.append(f"{r['id']}: {exc}")
    projection = Projection(old, new, expected)
    remaining = {k: set(map(tuple, after[k])) for k in ("magic", "named")}
    named = collections.defaultdict(set)
    for point in remaining["named"]:
        named[point[:5]].add(point)
    converted = vanished = 0
    for kind in ("named", "magic"):
        for point in sorted(map(tuple, before[kind])):
            p, n, c, key, ctx, *tail = point
            q, token, change = projection.point(point[:3])
            prefix = (*q, projection.key(key), ctx) if q else None
            here = f"{p}:{n}:{c} {key}"
            if kind == "magic" and point in expected:
                if not prefix or (old is not None and not _matches(token, change, expected[point], tail[0])) or (*prefix, *tail) in remaining[kind]:
                    problems.append(f"approved site not converted: {here}: expected {expected[point]}, got {change or 'unchanged or missing'}")
                    continue
                mirror = projection.mirrors.get(point[:3])
                if mirror and "|" in change and projection.point(mirror)[2] != change:
                    problems.append(f"mask comparison has different spellings at {here}")
                    continue
                additions = named[prefix] & remaining["named"]
                if additions:
                    remaining["named"].remove(next(iter(additions)))
                else:
                    vanished += 1
                converted += 1
            elif prefix and not change and (*prefix, *tail) in remaining[kind]:
                remaining[kind].remove((*prefix, *tail))
            else:
                problems.append(f"UNAPPROVED change: {here} ({ctx}, {tail[0]}) -> {change or 'missing or changed record'}")
    for points in remaining.values():
        for p, n, c, key, ctx, *_ in sorted(points):
            problems.append(f"{p}:{n}:{c} {key} ({ctx}): site appeared that no row approved")
    return converted, vanished, problems
